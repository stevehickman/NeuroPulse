## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}: §6.12 and REQ-FWHUB-140: the SHDR fleet record's upload order is kept on the hub (OI-PRIV-123 (1)): the sequence state lives in Config as a replicated record that a factory reset zeroes, is committed before a record leaves the hub, and a state that cannot be read builds no record.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§6.12 and REQ-FWHUB-140: the fleet record's sequence state is kept (np_shdr_seq_store.c; NP_CFG_FILE_SHDR_SEQ, shdrseq.rec, REPLICATED, 97 B, in Config so a factory reset zeroes it). np_shdr_seq_build_persisted() commits the advanced state before it hands the record over and hands over nothing when the commit fails; a state the store cannot read, or refuses by its form, builds nothing, and only a state never written starts at 1 (OI-PRIV-123 (1)). Tests in np_shdr_record_tests.**
