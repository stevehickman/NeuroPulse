## DHF
author: NeurOne Firmware Engineering
text: **{NP-FW-HUB-001 from → to}: §5.1, §5.5, §8.3.1 and REQ-FWHUB-63 say what a stop does to tDCS: it cuts, it does not ramp. The driver asks the hardware for a 30 s ramp to zero but withdraws the enable request in the same call, and the runner withdraws every request before the modules stop, so the safety MCU takes the line away at the next heartbeat. Only a pause ramps tDCS down. Text only; no behaviour changed.**
## NP-FW-HUB-001
author: NeurOne Firmware Engineering
text: **§5.1, §5.5, §8.3.1, REQ-FWHUB-63: a stop is a cut, tDCS included. The enable requests go first, so the next heartbeat takes every line away whatever a module's stop asks of its hardware; the tDCS stop's 30 s ramp request and its 30 s cross-check hold are described as what they are; the shutdown wait is NP_RUNNER_SHUTDOWN_MS with no line left enabled to ramp down; what a stop should do is left to NP-DT-001 DI-SAFE-07 and OI-FMEA-08. Text only; no behaviour changed.**
