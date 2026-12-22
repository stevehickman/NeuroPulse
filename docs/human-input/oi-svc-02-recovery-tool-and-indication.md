# OI-SVC-02: what the recovery tool, its steps, the helmet's indication and the time are, as built

**Status:** ANSWERED 2026-12-22 (Q1 to Q5, section 8; [the principal](../GLOSSARY.md#the-principal) accepted the recommendations). Findings from reading the tree, plus the decisions they left open. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`. Sections 1 to 7 are findings and questions, not decisions; the rulings are in section 8.

**GitHub issue:** #1326 (the three draft service procedures).

**From:** the agent working `OI-SVC-02`.

**To:** Firmware + Software (owners of the item); [the principal](../GLOSSARY.md#the-principal) for anything that touches `CLAUDE.md` §23.

Read: `docs/external-facing/service-procedure-repair.md` R2, `docs/np_fw_hub_001.md` §2.5, `firmware/bootloader/src/np_dfu.c`, `np_main.c`, `np_boot_selector.c`, `include/np_dfu.h`, `np_config.h`, `OI-SW02-01` and `OI-PRIV-32`. Nothing below is from a build or a bench run.

## 1. What exists

| Item | What the tree shows | Source |
|---|---|---|
| The device build refuses every image | True. The floor store is built ([RPMB](../GLOSSARY.md#rpmb)) but its [HMAC](../GLOSSARY.md#hmac) primitive is a stub that fails (`OI-SW02-01`) and its key source is unbuilt, so the floor is unreadable and every image is refused. The nonce entropy seam is closed (`OI-SW02-03`). | `pending-decisions.md` `OI-PRIV-32`, `OI-SW02-01` |
| [DFU](../GLOSSARY.md#dfu) protocol | USB DFU 1.1. Download only: no handler for `DFU_UPLOAD`; detach, download, get-status, clear-status, get-state, abort are handled; anything else is stalled. | `np_dfu.c` `dfu_handle_setup` |
| Transfer block | 4096 bytes (`NP_DFU_TRANSFER_SIZE`); a longer block is refused with a stall. | `np_config.h`, `np_dfu.c` |
| Verification | Blocks go to the Scratch partition in plaintext. At the manifest step the whole image is checked by `np_ota_verify_scratch()` ([SHA-256](../GLOSSARY.md#sha-256), [Ed25519](../GLOSSARY.md#ed25519), rollback floor) before `np_ota_write_bank()`. Failure returns status `errFIRMWARE` (0x09) and state error; a write failure returns `errWRITE` (0x03). | `np_dfu.c` lines 294-318 |
| After success | The image is written to the bank **other than the selected one**, the swap flag is armed and the helmet resets itself after the final status reply. | `np_dfu.c` lines 302-313, 378-386 |
| Recording the §23 exception | Recorded (`CLAUDE.md` §23, `NP-FW-HUB-001` §2.5). The code meets its conditions as far as read: no upload handler, verify before any bank write. | as above |

## 2. What the documents name that the code does not have

1. **The tool.** `np_dfu.h` says "the host DFU tool (neurone-dfu) authenticates via vendor command before the device accepts any DFU_DNLOAD transfers", and `NP-FW-EMMC-001` EMMC-DFU-02 says "the [NeurOne](../GLOSSARY.md#neurone) recovery tool (macOS, Windows, Linux)". **No such tool is in the repository** (searched all `.md`, `.rs`, `.ts`, `.py`, `.json`, `.toml`; `scripts/` and `tools/` hold none). The name `neurone-dfu` appears in one header comment only. **`np_dfu.c` has no vendor-command handler**: a vendor request falls to the default case and is stalled, and a `DFU_DNLOAD` is accepted with no prior authentication. So the header's description of the authentication step is not what the code does. This procedure must not name the tool or an authentication step until one exists.
2. **How the helmet gets into recovery.** `NP-FW-EMMC-001` EMMC-DFU-01 lists three entries: both banks fail, a 10-second physical reset button hold at power-on, and an authenticated app command. Built: only the first (and the rollback-failure case in `np_main.c`) plus the `DFU_FORCED` flag. **Nothing in `firmware/`, `common/` or `app/` sets `DFU_FORCED`** (the flag is read and cleared in `np_boot_selector.c` and defined in `np_config.h`; no setter exists), and no reset-button or app-command entry exists. So a helmet that still boots a signed bank cannot be put into recovery by a technician at all. R2 step 1 ("an update will not finish") can only reach DFU if both banks fail verification or the rollback bank also fails.
3. **Target bank.** EMMC-DFU-02 says Bank A is the writable bank. The code writes the bank other than the selected one.
4. **[USB](../GLOSSARY.md#usb) enumeration.** `np_dfu.c` says enumeration is "handled by the on-chip ROM USB stack (simplified mode)", but `dfu_handle_setup` ignores every request that is not a class request to an interface, and the file contains no device, configuration or interface descriptor and no `GET_DESCRIPTOR` handling. Whether the helmet enumerates as a DFU device (the vendor id `0x3A9B` is defined, no product id was found) depends on code I did not find. **Unconfirmed; to be checked on silicon, not assumed.**

## 3. The helmet's indication during recovery

**Nothing in the bootloader drives an indicator.** `np_main.c` contains one comment: if DFU times out the device halts and "the status [LED](../GLOSSARY.md#led) will be red-blink (set by [safety MCU](../GLOSSARY.md#safety-mcu) when heartbeat from [main processor](../GLOSSARY.md#main-processor) stops)". That is a comment about the timeout case only, not a statement about the DFU-waiting case, and I found no LED code in `firmware/safety_mcu/src/` to support it. `CLAUDE.md` §4.7 (green power, amber in-use, red blink on fault) says nothing about recovery. So **the indication is undefined.** A technician's only evidence today would be the host seeing a USB device, if it enumerates.

## 4. Time

The only figures in the code:

- **5 minutes** (`NP_DFU_TIMEOUT_MS` = 300000): the window to get a USB bus reset, counted by SysTick from entry. If none arrives the function returns and the bootloader halts (it does not retry; a power cycle re-enters recovery only if the entry condition still holds).
- The window starts **after** `np_dfu_enter()` erases the Scratch partition; the erase's duration is not stated anywhere.
- **No transfer, verify, bank-write or reset time is stated or measured.** The image size is not stated in the files read. The 5-minute window is a driver timeout (it has no derivation; check it against `docs/status/unjustified-choices.md` before anyone quotes it as an expected time). It is not an expected duration of recovery.

## 5. What R2 may say today

Supported by the code: the recovery path accepts only a signed image, refuses an older one, and on the device build today refuses all of them. Not supported: any tool name, command, authentication step, button or app entry, indication or duration. **Recommended change to R2 (for the service owner to accept): remove "Today the device build ... follow it as far as step 3" in favour of "this procedure cannot be run on a real helmet and has no tool"; keep step 1's cause list honest (recovery is only reachable when no bank verifies).** I have not edited `service-procedure-repair.md`: it is a draft awaiting the service owner (`OI-SVC-09`) and `docs/external-facing/` documents are issued by that owner.

## 6. Decisions owed

Owner: Firmware + Software for 1 to 4; the principal for 5.

1. **The tool.** Build one (name, platforms, distribution to tier B shops), or specify an existing generic DFU host tool. If a generic one is chosen, a signed-image-only guarantee must hold on the device side whatever the host sends; it already does in the code (verification at manifest). Cost of "generic": any technician's PC can talk to the bootloader, so the host side gives no protection, only the signature does.
2. **The authentication step in `np_dfu.h`.** Build it, or delete the sentence. Either is a change to a recovery path under §23: **adding authentication only raises protection**; removing the stated one lowers nothing that exists (the code never had it), but the principal should confirm that reading.
3. **Entry for a helmet that still boots.** Whether recovery has a technician entry at all (the reset-button hold, an app command, or neither). Each is a new way into a path that rewrites firmware; a reset-button hold needs a hardware input that no document names a part for.
4. **The indication and the expected time.** Define the indication (needs the safety MCU or a bootloader LED driver and a hardware owner) and measure the time on silicon; no figure is to be written from this reading.
5. **The 5-minute window and the halt.** Whether a halted helmet should retry, and where the figure comes from (§18, §19).

## 7. What I need back

For each of 1 to 5: the ruling, a short rationale, conditions that would reopen it, and the reviewer's name, role and date.

## 8. Rulings recorded

**2026-12-22, [the principal](../GLOSSARY.md#the-principal):** accepted the recommendation on each of Q1 to Q5. No separate reason or reopening condition was given beyond those below; the reasons are the recommendations' own. Nothing is built.

| Question | Ruling | Reason | Reopens when |
|---|---|---|---|
| **Q1** the tool | **Specify the requirement, not a product:** USB DFU 1.1, download only, signed image only. NeurOne supplies a small tool for shops, written in [Rust](../GLOSSARY.md#rust) under `CLAUDE.md` §22 and built on no copyleft library | The signature on the helmet is the protection; the host tool gives convenience, not safety | A shop needs a platform the tool does not cover, or the `OI-SIMFW-71` secure channel exists (`CLAUDE.md` §23) |
| **Q2** the authentication step | **Delete the sentence in `np_dfu.h`.** The code never had that step, so deleting it lowers no protection that exists; a shared secret on a technician's PC would add little over the signature | §23: protection only goes up, and nothing is removed here | A requirement for host-side authentication is raised |
| **Q3** entry for a helmet that still boots | **Neither a reset-button hold nor an app command, for now.** Recovery stays reachable only when no bank verifies | Each is a new way into a path that rewrites firmware, and no document names a part for the button. A failed update is the both-banks-fail case, which already reaches recovery | A real field need appears that the existing entry does not cover |
| **Q4** indication and time | **R2 states neither.** The indication is defined when a hardware owner exists; the time is measured on silicon | No indication is driven and no time is measured; no figure is written from a reading of the code | A hardware owner is named, or a measurement exists |
| **Q5** the 5-minute window and the halt | **Keep the halt** (a power cycle re-enters recovery if the entry condition holds). **A register row is added for the 5-minute figure** (`docs/status/unjustified-choices.md`, UC-424) | Halting fails closed. The figure has no derivation (`CLAUDE.md` §18, §19) | An owner derives or measures the window, or decides a halted helmet should retry |

**What changed with this ruling:** `service-procedure-repair.md` R2 now says the procedure cannot be run on a real helmet and that no tool, entry or indication exists, as recommended in section 5; the `neurone-dfu` sentence is deleted from `firmware/bootloader/include/np_dfu.h` (a comment, no code). **Still open:** the tool itself, the RPMB key source (`OI-PRIV-32`) and the measurements. `OI-SVC-02` stays open until they exist.
