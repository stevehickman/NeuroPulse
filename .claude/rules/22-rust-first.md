---
paths:
  - "common/**"
  - "app/**"
  - "firmware/**"
  - "simulator/**"
  - "infra/**"
  - "**/*.rs"
  - "**/Cargo.toml"
  - "docs/np_soup_*"
---

# CLAUDE.md §22. RUST FIRST — REAL-TIME AND CRYPTOGRAPHIC CODE (locked) → `docs/np_soup_kotlin_001.md` §2a

> Path-scoped: Claude Code loads this file when a file matching the globs above is read. CLAUDE.md keeps the
> §22 heading and a one-line summary, so the section number and its citations stay valid
> (`scripts/check-section-refs.ts`). The text below is the full rule, moved verbatim from CLAUDE.md.

**Real-time and cryptographic work is written in Rust, once, in `common/npps-core`, and every
platform reaches it** (JNI on Android, the C ABI on iOS and Windows, WebAssembly on the web). It is not
written again in Kotlin, Swift, C# or TypeScript, and not taken from a platform or third-party library.

- **No JVM code runs on the helmet.** The hub firmware is C (§4.1, §4.2), and the main processor's may also include
  `no_std` Rust (the principal, 2026-11-11), never the safety MCU's; Kotlin, Java and any other
  managed-runtime code is companion-app code and is never moved onto the headset.
- **A library whose licence would oblige NeurOne's own code to be copyleft (GPL, AGPL) is not added**
  (the principal, 2026-10-17).
- **A Kotlin, Swift, C# or TypeScript implementation of a primitive** is a design decision, recorded as
  an open item first (`OI-SOUPKT-01`). **Every new crate** joins `docs/np_soup_rust_001.md` in the change
  that adds it.

What "cryptographic" covers and the library-selection rules: `docs/reference/engineering-rules.md`.
