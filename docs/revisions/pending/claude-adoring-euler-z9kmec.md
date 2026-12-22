## INPUT OI-FWHUB-28
was: dcc208bde33d2e7b 1
text: | `OI-FWHUB-28` | `oi-fwhub-28-app-stop-latency.md` | Risk (with Clinical/HFE and the safety MCU's owner): does the app's stop or pause need a latency bound, and from which hazard? The timing is about 200 ms plus the MCU's loop (set by the heartbeat period); the cable pull is the accepted safety stop. Options A (no bound, record the timing), B (a bound from a named hazard), C (an out-of-cycle heartbeat). | SENT 2026-12-22 to Risk, with Clinical/HFE and the safety MCU owner (GitHub #848); not named yet |
