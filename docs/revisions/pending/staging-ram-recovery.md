## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}, {NP-FW-NVRAM-001 from → to}, {NP-SIM-FW-001 from → to}: 30,784 B of static RAM recovered from the SW-02 STAGING region (336,436 → 305,652 B, 74.67 % → 67.84 % of 440 KiB): one protocol copy, not two (task_protocol_rx verifies in the transport mailbox under a lease), and one Config envelope buffer, not three.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§2.2, §2.3, §6.10, REQ-FWHUB-84 (traced-to): task_protocol_rx verifies the blob where it lies, under the mailbox lease (np_transport_take / np_transport_release); the mailbox stays occupied until the verdict, so the single-slot rule holds and a client sending during verification is told busy; the release zeroes the blob; g_proto_buf (6,187 B) is removed and its §6.10 row retired in place; the Config store's envelope buffers go from three to one (12,304 B each).**
## NP-FW-NVRAM-001
author: NeurOne Firmware Engineering
text: **§3.3.1.6, §3.3.1.7: the Config store's static RAM is one 12,304 B envelope buffer (each replica read in turn, the write built in place), not two read buffers and a write envelope; the figures that stated three are corrected.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **REQ-SIMFW-17 (b), §26 commands table: the twin takes the blob out as the hub's protocol task now does, np_transport_take then np_transport_release after the verdict, instead of np_hal_proto_queue_receive into a copy.**
