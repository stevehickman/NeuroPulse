//! The RPMB key derivation's software construction (`REQ-RPMBK-07`, `OI-PRIV-32` (NP-PRIV-ANALYSIS-004), key-source
//! brief `docs/human-input/oi-priv-32-rpmb-key-source.md` §3 option A and §8).
//!
//! WHAT IT COMPUTES.
//! `K = KDF(DHUK; "NeurOne.RPMB.1" ‖ CID with PRV and CRC masked)`, the 32-byte RPMB key, where:
//! - **the KDF** is NIST SP 800-108r1 (August 2022, with updates of 2024-02-02, DOI 10.6028/NIST.SP.800-108r1-upd1)
//!   §4.1, *KDF in Counter Mode*: `K(i) := PRF(K_IN, [i]_2 ‖ Label ‖ 0x00 ‖ Context ‖ [L]_2)` for `i = 1 … n`,
//!   `n = ⌈L/h⌉`, and the output is the leftmost `L` bits of `K(1) ‖ … ‖ K(n)`;
//! - **the PRF** is CMAC (NIST SP 800-38B; RFC 4493 for AES-128) over AES-128 keyed with `K_IN`, which SP 800-108r1
//!   §3 names as an approved PRF. `h = 128`. AES-128 was the only
//!   cipher of the RT1062's DCP, for which this was written; the STM32N657's SAES runs it too, so the construction and
//!   its vectors were kept when the processor changed (2026-12-22);
//! - **`K_IN`** is the STM32N657's derived hardware unique key (DHUK), used only inside its secure AES engine (SAES).
//!   This crate never sees it: the caller supplies the AES-128 block operation ([`Aes128Block`]), and on the device that
//!   is one SAES block, in C (`firmware/bootloader/src/np_rpmb_key_n6.c`);
//! - **`[i]_2`** is the counter as 32 bits (`r = 32`), most significant byte first, the first field: the
//!   `CTRLOCATION=BEFORE_FIXED, RLEN=32_BITS` layout that NIST's CAVP KBKDF vectors test, so the construction is checked
//!   against them (`tests/rpmb_kdf.rs`);
//! - **Label** is the 14 ASCII bytes `NeurOne.RPMB.1` ([`RPMB_KDF_LABEL`]), from the brief; the `.1` lets a later
//!   construction derive a different key from the same hidden key;
//! - **Context** is the eMMC's 16-byte CID with its PRV and CRC bytes zeroed ([`mask_cid`]);
//! - **`[L]_2`** is `L = 256` as 32 bits, most significant byte first. Label and Context are fixed-length, so the
//!   0x00 separator is kept for the standard's layout, not needed for parsing.
//!
//! WHY COUNTER MODE AND NOT THE KEY-CONTROL VARIANT. SP 800-108r1 §4.1 and §6.7 note that with CMAC as the PRF, a party
//! that knows `K_IN` and can choose much of the fixed input may steer some `K(i)`, and offer appending `K(0)` as a
//! mitigation. The Context here is the eMMC's CID, which an interposer on the eMMC bus can choose, but `K_IN` never
//! leaves SAES, so no party both knows `K_IN` and chooses the input. The plain §4.1 form is kept, which is also the
//! form NIST publishes vectors for.
//!
//! THE CID LAYOUT. The CID is the 128-bit card identification register, held here as 16 bytes, most significant first
//! (byte 0 is CID[127:120], byte 15 is CID[7:0]). Per JESD84-B51 §7.2 (cited from secondary sources and not read,
//! `OI-SW02-02`): MID [127:120], reserved [119:114], CBX [113:112], OID [111:104], PNM [103:56], **PRV [55:48]** (byte
//! 9), PSN [47:16], MDT [15:8], **CRC [7:1]** and a constant 1 [0] (byte 15). PRV and CRC change when the eMMC's own
//! firmware is updated (field firmware update, FFU), so a key bound to them would be lost with the update. OP-TEE
//! masks the same two bytes for the same reason (`optee_os` `core/tee/tee_rpmb_fs.c`, `tee_rpmb_key_gen()`:
//! `RPMB_CID_PRV_OFFSET` 9 and `RPMB_CID_CRC_OFFSET` 15, whole bytes zeroed; read 2026-11-23 for the brief).

use cipher::{
    consts::{U1, U16},
    inout::InOut,
    Block, BlockBackend, BlockCipher, BlockClosure, BlockEncrypt, BlockSizeUser, ParBlocksSizeUser,
};
use cmac::{
    digest::{core_api::CoreWrapper, InnerInit},
    CmacCore, Mac,
};
use core::cell::Cell;
use zeroize::Zeroize;

/// Bytes in an AES block and in one CMAC output (`h = 128` bits).
pub const BLOCK_LEN: usize = 16;
/// Bytes in the RPMB authentication key (`L = 256` bits).
pub const RPMB_KEY_LEN: usize = 32;
/// Bytes in the eMMC CID register.
pub const CID_LEN: usize = 16;
/// The CID byte holding PRV, CID[55:48] (module header).
pub const CID_PRV_BYTE: usize = 9;
/// The CID byte holding CRC, CID[7:1], and the constant bit 0 (module header).
pub const CID_CRC_BYTE: usize = 15;
/// The SP 800-108r1 Label of the RPMB key, from the key-source brief (§3 option A). A choice, not a derivation: it only
/// has to differ from every other label this hidden key is ever used with (`docs/status/unjustified-choices.md`).
pub const RPMB_KDF_LABEL: &[u8; 14] = b"NeurOne.RPMB.1";
/// Bytes in the RPMB key's fixed input: Label ‖ 0x00 ‖ Context ‖ [L]_2.
pub const RPMB_FIXED_INPUT_LEN: usize = RPMB_KDF_LABEL.len() + 1 + CID_LEN + 4;

/// One AES-128 encryption of one block, under a key this crate never sees. On the device, SAES with the
/// DHUK selected; in the tests, a software AES.
pub trait Aes128Block {
    /// Encrypt `block` in place. An error means the block is not to be used: the derivation then fails.
    fn encrypt_block(&self, block: &mut [u8; BLOCK_LEN]) -> Result<(), BlockFailed>;
}

/// The caller's block operation failed.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BlockFailed;

/// Why a derivation produced no key. The output buffer is wiped in every case.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum KdfError {
    /// The caller's AES-128 block operation reported a failure.
    BlockFailed,
    /// More PRF iterations than a 32-bit counter can number (SP 800-108r1 §4.1 step 2), or an empty output.
    BadLength,
    /// The CID is all zero or all one bits outside its PRV and CRC bytes, which is what a failed register read returns, not a part's identity.
    BlankCid,
}

/// The CID with its PRV and CRC bytes zeroed (module header).
pub fn mask_cid(cid: &[u8; CID_LEN]) -> [u8; CID_LEN] {
    let mut m = *cid;
    m[CID_PRV_BYTE] = 0;
    m[CID_CRC_BYTE] = 0;
    m
}

/// No identity: every byte the key depends on is zero, or every one is 0xFF. The two masked bytes do not count,
/// because a failed read can leave a value there (the register's last bit is always 1).
fn cid_is_blank(cid: &[u8; CID_LEN]) -> bool {
    let filled = |v: u8| cid.iter().enumerate().all(|(i, &b)| i == CID_PRV_BYTE || i == CID_CRC_BYTE || b == v);
    filled(0x00) || filled(0xFF)
}

/// The fixed input of the RPMB key: `"NeurOne.RPMB.1" ‖ 0x00 ‖ mask_cid(cid) ‖ [256]_32`.
pub fn rpmb_fixed_input(cid: &[u8; CID_LEN]) -> [u8; RPMB_FIXED_INPUT_LEN] {
    let mut f = [0u8; RPMB_FIXED_INPUT_LEN];
    let (label, rest) = f.split_at_mut(RPMB_KDF_LABEL.len());
    label.copy_from_slice(RPMB_KDF_LABEL);
    let (sep, rest) = rest.split_at_mut(1);
    sep[0] = 0x00;
    let (ctx, len) = rest.split_at_mut(CID_LEN);
    ctx.copy_from_slice(&mask_cid(cid));
    len.copy_from_slice(&((RPMB_KEY_LEN as u32) * 8).to_be_bytes());
    f
}

/// NIST SP 800-108r1 §4.1 with CMAC-AES-128 as the PRF and a 32-bit counter before the fixed input: fills `out`
/// (`L = 8 × out.len()` bits) from `fixed_input`. On any error `out` is wiped.
pub fn kbkdf_ctr_cmac<B: Aes128Block>(aes: &B, fixed_input: &[u8], out: &mut [u8]) -> Result<(), KdfError> {
    let r = derive(aes, fixed_input, out);
    if r.is_err() {
        out.zeroize();
    }
    r
}

fn derive<B: Aes128Block>(aes: &B, fixed_input: &[u8], out: &mut [u8]) -> Result<(), KdfError> {
    // Step 1, n := ⌈L/h⌉, and step 2, n ≤ 2^r − 1 with r = 32.
    let n = out.len().div_ceil(BLOCK_LEN);
    if n == 0 || u32::try_from(n).is_err() {
        return Err(KdfError::BadLength);
    }
    // Steps 3 to 5: K(i) := PRF(K_IN, [i]_2 ‖ fixed input), concatenated, leftmost L bits kept.
    for (i, chunk) in (1u32..).zip(out.chunks_mut(BLOCK_LEN)) {
        let mut k_i = cmac_aes128(aes, &[&i.to_be_bytes(), fixed_input])?;
        chunk.copy_from_slice(&k_i[..chunk.len()]);
        k_i.zeroize();
    }
    Ok(())
}

/// CMAC (NIST SP 800-38B; RFC 4493 for AES-128) over the concatenation of `parts`, with the caller's AES-128 as the
/// block cipher: the PRF of [`kbkdf_ctr_cmac`]. An error if any block operation failed; no tag is returned then.
pub fn cmac_aes128<B: Aes128Block>(aes: &B, parts: &[&[u8]]) -> Result<[u8; BLOCK_LEN], KdfError> {
    let failed = Cell::new(false);
    let mut prf = CoreWrapper::from_core(CmacCore::inner_init(CallerAes { aes, failed: &failed }));
    for p in parts {
        prf.update(p);
    }
    let mut tag: [u8; BLOCK_LEN] = prf.finalize().into_bytes().into();
    if failed.get() {
        tag.zeroize();
        return Err(KdfError::BlockFailed);
    }
    Ok(tag)
}

/// The 32-byte RPMB key from the eMMC's CID and the caller's hidden-key AES-128 (module header). On any error `key` is
/// wiped and holds no key material (`REQ-RPMBK-01` (a)).
pub fn rpmb_key_derive<B: Aes128Block>(aes: &B, cid: &[u8; CID_LEN], key: &mut [u8; RPMB_KEY_LEN]) -> Result<(), KdfError> {
    if cid_is_blank(cid) {
        key.zeroize();
        return Err(KdfError::BlankCid);
    }
    let mut fixed = rpmb_fixed_input(cid);
    let r = kbkdf_ctr_cmac(aes, &fixed, key);
    fixed.zeroize();
    r
}

/// The caller's AES-128 as a RustCrypto block cipher, so the `cmac` crate computes CMAC over it. The block traits are
/// infallible, so a failure is recorded in `failed` and the block is replaced by zeros; the derivation checks `failed`
/// before it returns anything.
struct CallerAes<'a, B: Aes128Block> {
    aes: &'a B,
    failed: &'a Cell<bool>,
}

impl<B: Aes128Block> Clone for CallerAes<'_, B> {
    fn clone(&self) -> Self {
        CallerAes { aes: self.aes, failed: self.failed }
    }
}

impl<B: Aes128Block> BlockSizeUser for CallerAes<'_, B> {
    type BlockSize = U16;
}

impl<B: Aes128Block> BlockCipher for CallerAes<'_, B> {}

impl<B: Aes128Block> BlockEncrypt for CallerAes<'_, B> {
    fn encrypt_with_backend(&self, f: impl BlockClosure<BlockSize = U16>) {
        f.call(&mut CallerAesBackend(self))
    }
}

struct CallerAesBackend<'b, 'a, B: Aes128Block>(&'b CallerAes<'a, B>);

impl<B: Aes128Block> BlockSizeUser for CallerAesBackend<'_, '_, B> {
    type BlockSize = U16;
}

impl<B: Aes128Block> ParBlocksSizeUser for CallerAesBackend<'_, '_, B> {
    type ParBlocksSize = U1;
}

impl<B: Aes128Block> BlockBackend for CallerAesBackend<'_, '_, B> {
    fn proc_block(&mut self, mut block: InOut<'_, '_, Block<Self>>) {
        let mut b: [u8; BLOCK_LEN] = (*block.get_in()).into();
        if self.0.aes.encrypt_block(&mut b).is_err() {
            self.0.failed.set(true);
            b = [0u8; BLOCK_LEN];
        }
        block.get_out().copy_from_slice(&b);
        b.zeroize();
    }
}
