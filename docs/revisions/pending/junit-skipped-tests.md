date: 2026-12-28
## DHF
author: NeurOne Software Engineering
text: **{NP-SOUP-KOTLIN-001 from → to}: the test-only library JUnit 5 goes from 5.10.2 to 5.14.5, so that a Kotlin test JUnit would skip fails the build. Two tests had never run. Nothing that ships changes.**
## NP-SOUP-KOTLIN-001
author: NeurOne Software Engineering
text: **§2: junit-jupiter 5.10.2 becomes 5.14.5 (junit-platform 1.14.5), test only and not shipped, set once for every module in `app/android/build.gradle.kts`. From 5.13 JUnit reports a test function it will not run (one that returns a value, is private or is a suspend function), and the build now fails on that report. Two tests had never run: one of `REQ-PRES-01` and one of `SWR-MG-11`; both pass. Not JUnit 6, which needs Kotlin 2.2.**
