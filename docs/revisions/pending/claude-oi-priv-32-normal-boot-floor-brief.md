## INPUT OI-PRIV-32
after: a02e4eafd095633e 1
before: dc2919398ccedc43 1
text: | `OI-PRIV-32` (NP-PRIV-ANALYSIS-004) (normal boot) | `oi-priv-32-normal-boot-floor.md` | Principal, with Firmware and Risk (GitHub #960): the normal boot of an installed bank does not read the rollback floor, so an older signed bank runs after a corrupt newer bank, a lost or forged commit marker, or a failed marker write (`OI-NVRAM-32`, PRs #1495 and #1500). Q1: keep it (A), refuse below the floor and enter DFU (B), prefer a bank at or above the floor and report a boot below it (C, recommended now), or keep the confirmed image's hash in the RPMB (D, recommended once the key source is built). Q2: an unreadable floor, and what the application does on a boot below the floor. | DRAFT, not sent |
