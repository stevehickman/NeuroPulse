## DHF
author: NeurOne Software Engineering
text: **{NP-SW-CI-001 from → to}: new §6.20.6, no main-health alert email was ever sent (49 attempts, 2026-11-25 to 2026-12-21, all `curl: (67) Login denied`); main-health.ts now quotes the netrc login and password, so an app password with spaces reaches the server whole.**
## NP-SW-CI-001
author: NeurOne Software Engineering
text: **New §6.20.6: every main-health alert from 2026-11-25 to 2026-12-21 (49) failed with `curl: (67) Login denied` and none was sent; the likely cause is the unquoted netrc line, which sends a password pasted with spaces only up to its first space (measured with curl 8.5.0). `scripts/main-health.ts` now quotes and escapes each netrc token (three self-test cases). §6.20.3 step 2 says to enter the app password without its spaces; §6.20.5 step 6 notes that no email has been sent. Open until a change of colour on `main` ends `sent:`.**
