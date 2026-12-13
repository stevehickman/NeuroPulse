## DHF
author: NeurOne Firmware Engineering
text: **{NP-SIM-FW-001 from → to}, {NP-FW-CVNS-001 from → to}: the simulator's stimulation pads carry current only while their enable line is on. The DC model ignored the line, so after a stop it showed the pads carrying the 30 s ramp to zero the tDCS driver asks for, with the line already cut. With the safety MCU in the loop the line is the MCU's own, released at its next heartbeat; without it the hub's request stands in (UC-399). REQ-SIMFW-07 says so, and two scenarios show it. The cervical VNS stop comment and NP-FW-CVNS-001 §7.2 said a stop ramps down; it cuts, and only a block's own end ramps.**
## NP-SIM-FW-001
author: NeurOne Firmware Engineering
text: **REQ-SIMFW-07, §13, §24: a stimulation pair's modelled current and charge flow only while its enable line is on (the safety MCU's line in the loop, else the hub's request as a stand-in, UC-399); the clock watches the line before it moves and after every millisecond the MCU runs. §13's model, test count (22 scenarios, 87 checks) and gaps (the stale "granted enables are therefore 0" row; what the DC output does behind a cut line), and §24's new tDCS-stop scenario.**
## NP-FW-CVNS-001
author: NeurOne Firmware Engineering
text: **§7.2: RAMP_DOWN is started only by the block's own timer. An external stop does not ramp: np_cvns_stim_stop() turns every output off and zeroes the current at once, and the module withdraws its enable request. The line had said an external stop started the ramp-down.**
