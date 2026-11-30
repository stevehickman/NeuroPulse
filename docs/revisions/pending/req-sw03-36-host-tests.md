## DHF
author: NeurOne Software Engineering
text: **{NP-SW-001 from → to}, {NP-PRIV-ANALYSIS-006 from → to}: `REQ-SW03-36` (c) and (d) gain automated tests: the Android `FLAG_SECURE` decision in the `:app` JVM unit tests and the iOS app-switcher cover's decision in a new XCTest bundle run on the simulator in CI; neither has been run on a device.**
## NP-SW-001
author: NeurOne Software Engineering
text: **§5.3.1 `REQ-SW03-36`: (c) is tested by `SecureWindowsTest` (`:app` JVM unit tests) and (d) by `AppSwitcherCoverTests` (the iosApp XCTest bundle, simulator, CI); the row says what neither test reaches (the platform's capture behaviour on a device).**
## NP-PRIV-ANALYSIS-006
author: NeurOne Software Engineering
text: **§8 F-12: the Android flag and the iOS cover now have automated tests (CI only); device behaviour is still unverified.**
