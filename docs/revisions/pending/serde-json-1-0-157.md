## DHF
author: NeurOne Software Engineering
text: **{NP-SOUP-RUST-001 from → to}: `serde_json` moves from 1.0.151 to 1.0.157 in `common/Cargo.lock`, to clear the two advisories OSV-Scanner reports against 1.0.151 (RUSTSEC-2026-0649 and RUSTSEC-2026-0650).**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2 and §5: `serde_json` is 1.0.157, not 1.0.151, in both tables. A patch-level move inside the declared `"1"` range, made by `cargo update -p serde_json` with no other crate changed and no change to the licence or to how the crate is used.**
## LOG
text: **{date} — `serde_json` moves to 1.0.157 to clear RUSTSEC-2026-0649 and RUSTSEC-2026-0650 (the principal, "do it as a separate PR from main").** The OSV-Scanner check on `common/Cargo.lock` began failing on `main` on 2026-12-07 when the two advisories were published against 1.0.151, which blocked every open pull request on a check none of them caused. The move is the lock file alone (`cargo update -p serde_json`, 1.0.151 to 1.0.157; the declared range `"1"` is unchanged), and `NP-SOUP-RUST-001` records the new version. It is a fix by upgrade, not a suppression, so `common/osv-scanner.toml` is unchanged. The two server crates' own locks (`infra/fleet/gateway`, `infra/fleet/ingest`, 1.0.154) are not scanned by that check and are not changed here.
