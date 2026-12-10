## DHF
author: NeurOne Software Engineering
text: **{NP-FW-EMMC-002 from → to}, {NP-INFRA-001 from → to}, {NP-SOUP-RUST-001 from → to}: the warranty registry service, its edge and its live-token list built and tested (`OI-PRIV-109`, from the user's ruling on `OI-PRIV-104`): register and end with their refusals, the owner key and the signed end, the email-recovery link, no answer to a token alone, the no-log edge, and the signed list of live tokens the fleet ingest admits by, with the phone dropping a record on its 410; requirements `REQ-WARR-12` to `REQ-WARR-17` and `REQ-SHDR-16`. The Privacy Lead's sign-off on the export is owed.**
## NP-FW-EMMC-002
author: NeurOne Software Engineering
text: **§A.4a: the registry service, its edge and its live-token list built (`OI-PRIV-109`; `REQ-WARR-12` to `REQ-WARR-17`): the owner's public key stored and removed with the identity, an end refused unless its signature verifies, a receipt so a resent end is recognised, the email link kept as a digest and live to the end of the next day (`UC-273`). Not built: the mail sender, the carriage of the list between the projects, the Privacy Lead's sign-off.**
## NP-INFRA-001
author: NeurOne Software Engineering
text: **§3.3: the ingest answers `410` for a token not on the registry's live-token list, and the app drops its staged record on it; §3.3e: built (`OI-PRIV-109`) and item (3), the list as built (`NP-LIVE-TOKENS-V1`, written after every change and hourly, stale after 24 hours, `UC-274`); §3.4 item 4: the mechanism is built (`REQ-SHDR-16`). Not deployed; the carriage of the list and the Privacy Lead's sign-off are owed.**
## NP-SOUP-RUST-001
author: NeurOne Software Engineering
text: **§2 (server crates): the warranty registry service (`infra/warranty/registry`) is a third server crate with its own lock file, adding `serde_json` only; the PostgreSQL client moves out of the ingest into `infra/pg`, NeurOne's own code with no dependency, shared by the ingest and the registry. No third-party crate added.**
