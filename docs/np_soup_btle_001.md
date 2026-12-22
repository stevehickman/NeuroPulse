# btleplug SOUP Inventory — Desktop Hub Link (Companion App)

**Project:** NeurOne

**Document:** NP-SOUP-BTLE-001

**Revision:** 6

**Date:** 2026-12-15

**Status:** DRAFT

**Effective Date:** —

**Author:** NeurOne Software Engineering

**Approved By:** — (DRAFT, not approved)

**References:** [`common/Cargo.lock`](../common/Cargo.lock) (the pin), [`common/btle-jni/Cargo.toml`](../common/btle-jni/Cargo.toml) (the direct dependencies), [`NP-SOUP-LFS-001`](np_soup_lfs_001.md) and [`NP-SOUP-CMSIS-001`](np_soup_cmsis_001.md) (method precedent), [`NP-SW-001`](np_sw_001.md) §9.4 (the firmware SOUP register, which this record does not extend)

**Related Issues:** `OI-UI-KMP-03` item (4) (`docs/status/pending-decisions.md`)

**Gate:** G2

**IEC 62304 Class:** Not assigned. See §3.

**Supersedes:** None

**Change Summary:** Rev 5 (2026-12-11) — the three crates btleplug 0.13.5 brought are scanned (§5.2.2): the OSV-Scanner job of `dependency-scan.yml` read `common/Cargo.lock` with `btleplug` 0.13.5, `bluez-async` 0.9.0 and `itertools` 0.15.0 in it on `main` on 2026-12-09 and reported no advisory against any of them, and none of the three is yanked. Rev 4 (2026-12-09) — btleplug's open issue tracker read (§5.2.2), which was not reachable before: three open defects bear on this app (#413 macOS notifications lost after a reconnect, #325 Windows GATT calls stalling, #500 a macOS thread per adapter), each with a device-run box. **btleplug is moved to 0.13.5** (§5.2.1), which fixes unbounded memory growth while scanning on macOS (#494); `bluez-async` 0.9.0 and `itertools` 0.15.0 come with it, and `objc2-core-bluetooth`, already in the tree, becomes a direct dependency on macOS (§2). Rev 2 (2026-10-08) — the anomaly evaluation (§5) for the parts that could be done without a hub: a RustSec scan of the lock file (0 advisories) and a reading of btleplug's changelog from the pinned 0.12.0 to 0.13.4, which found hang and deadlock fixes on the macOS and Windows paths this app uses. **btleplug is moved to 0.13.4** and the inventory regenerated. Rev 1 (2026-10-08) — initial inventory.

**Review Cadence:** On any change to `common/Cargo.lock` that touches the tree below, and at G2

---

## 1. What this record is, and is not

`neurone-btle-jni` (`common/btle-jni`) is the desktop [Bluetooth LE](GLOSSARY.md#ble) central of the shared app (macOS, Windows, Linux). It
is btleplug behind [JNI](GLOSSARY.md#jni). Everything it links that [NeurOne](GLOSSARY.md#neurone) did not write is [SOUP](GLOSSARY.md#soup). This record **lists** that SOUP. It is the
inventory half of the work and no more.

**Done and not done:** §5 records what the anomaly evaluation covered and what it did not. The coverage is partial and the record says so, so it does not read as "no known hazardous anomaly".

## 2. Direct dependencies

| Crate | Version | Role | Licence |
|-------|---------|------|---------|
| btleplug | 0.13.5 (0.13.4 in Rev 2, 0.12.0 in Rev 1) | The BLE central. Reaches CoreBluetooth (macOS), [WinRT](GLOSSARY.md#winrt) (Windows) and [BlueZ](GLOSSARY.md#bluez) over D-Bus (Linux). | MIT / Apache-2.0 / BSD-3-Clause |
| jni | 0.21.1 | The JNI surface. | MIT OR Apache-2.0 |
| tokio | 1.54.1 | The runtime that carries the command queue. | MIT |
| futures | 0.3.34 | Stream handling over btleplug's event stream. | MIT OR Apache-2.0 |
| uuid | 1.27.0 | Characteristic identifiers. | MIT OR Apache-2.0 |
| objc2-core-bluetooth | 0.3.2 (macOS only) | Reads CoreBluetooth's authorisation, so a refused [Bluetooth](GLOSSARY.md#bluetooth) permission is told apart from an unknown adapter state (`REQ-SW03-46` (a)). The same version btleplug already links; its `CBManager` feature only. | Zlib OR Apache-2.0 OR MIT |

The first-party crate links no other dependency. The platform libraries each backend reaches (CoreBluetooth, WinRT,
`libdbus-1`) belong to the operating system and are not SOUP of this record.

## 3. Class

No [IEC 62304](GLOSSARY.md#iec-62304) class is assigned. The crate is on the companion-app link, not on the hub, and the hub's [safety MCU](GLOSSARY.md#safety-mcu) owns
every stimulation enable line (CLAUDE.md §4.2), so a fault here cannot enable stimulation. What a fault *can* do is deliver
a protocol upload out of order or truncated, which the hub rejects by signature, or show wrong session state. Assigning a
class is a software-safety-classification decision for the companion app and is left to that decision.

## 4. Transitive inventory

Every crate in `common/Cargo.lock` reachable from `neurone-btle-jni` through normal (non-dev, non-build) dependencies, over
all targets: 100 crates. Generated with `cargo metadata --locked`. A crate appears once even where several
platforms need it, so the Linux build links fewer than the list.

| Crate | Version | Licence (as declared) |
|-------|---------|-----------------------|
| async-trait | 0.1.92 | MIT OR Apache-2.0 |
| bitflags | 2.13.2 | MIT OR Apache-2.0 |
| block2 | 0.6.2 | MIT |
| bluez-async | 0.9.0 | MIT OR Apache-2.0 |
| bluez-generated | 0.4.0 | MIT OR Apache-2.0 |
| btleplug | 0.13.5 | MIT/Apache-2.0/BSD-3-Clause |
| bumpalo | 3.20.3 | MIT OR Apache-2.0 |
| bytes | 1.12.1 | MIT |
| cesu8 | 1.1.0 | Apache-2.0/MIT |
| cfg-if | 1.0.5 | MIT OR Apache-2.0 |
| combine | 4.6.8 | MIT |
| crossbeam-utils | 0.8.23 | MIT OR Apache-2.0 |
| dashmap | 6.2.1 | MIT |
| dbus | 0.9.12 | Apache-2.0/MIT |
| dbus-tokio | 0.7.6 | Apache-2.0/MIT |
| either | 1.19.0 | MIT OR Apache-2.0 |
| futures | 0.3.34 | MIT OR Apache-2.0 |
| futures-channel | 0.3.34 | MIT OR Apache-2.0 |
| futures-core | 0.3.34 | MIT OR Apache-2.0 |
| futures-executor | 0.3.34 | MIT OR Apache-2.0 |
| futures-io | 0.3.34 | MIT OR Apache-2.0 |
| futures-macro | 0.3.34 | MIT OR Apache-2.0 |
| futures-sink | 0.3.34 | MIT OR Apache-2.0 |
| futures-task | 0.3.34 | MIT OR Apache-2.0 |
| futures-util | 0.3.34 | MIT OR Apache-2.0 |
| hashbrown | 0.14.5 | MIT OR Apache-2.0 |
| itertools | 0.15.0 | MIT OR Apache-2.0 |
| jni | 0.21.1 | MIT/Apache-2.0 |
| jni | 0.22.4 | MIT OR Apache-2.0 |
| jni-macros | 0.22.4 | MIT OR Apache-2.0 |
| jni-sys | 0.3.1 | MIT OR Apache-2.0 |
| jni-sys | 0.4.1 | MIT OR Apache-2.0 |
| jni-sys-macros | 0.4.1 | MIT OR Apache-2.0 |
| js-sys | 0.3.106 | MIT OR Apache-2.0 |
| libc | 0.2.190 | MIT OR Apache-2.0 |
| libdbus-sys | 0.2.7 | Apache-2.0/MIT |
| lock_api | 0.4.14 | MIT OR Apache-2.0 |
| log | 0.4.34 | MIT OR Apache-2.0 |
| memchr | 2.8.3 | Unlicense OR MIT |
| mio | 1.2.4 | MIT |
| objc2 | 0.6.5 | MIT |
| objc2-core-bluetooth | 0.3.2 | Zlib OR Apache-2.0 OR MIT |
| objc2-encode | 4.1.0 | MIT |
| objc2-foundation | 0.3.2 | MIT |
| once_cell | 1.21.4 | MIT OR Apache-2.0 |
| parking_lot_core | 0.9.12 | MIT OR Apache-2.0 |
| pin-project-lite | 0.2.17 | Apache-2.0 OR MIT |
| proc-macro2 | 1.0.107 | MIT OR Apache-2.0 |
| quote | 1.0.47 | MIT OR Apache-2.0 |
| redox_syscall | 0.5.18 | MIT |
| scopeguard | 1.2.0 | MIT OR Apache-2.0 |
| serde | 1.0.229 | MIT OR Apache-2.0 |
| serde-xml-rs | 0.8.2 | MIT |
| serde_core | 1.0.229 | MIT OR Apache-2.0 |
| serde_derive | 1.0.229 | MIT OR Apache-2.0 |
| simd_cesu8 | 1.2.0 | Apache-2.0 OR MIT |
| simdutf8 | 0.1.5 | MIT OR Apache-2.0 |
| slab | 0.4.12 | MIT |
| smallvec | 1.16.2 | MIT OR Apache-2.0 |
| socket2 | 0.6.5 | MIT OR Apache-2.0 |
| static_assertions | 1.1.0 | MIT OR Apache-2.0 |
| syn | 2.0.119 | MIT OR Apache-2.0 |
| syn | 3.0.6 | MIT OR Apache-2.0 |
| thiserror | 1.0.69 | MIT OR Apache-2.0 |
| thiserror | 2.0.21 | MIT OR Apache-2.0 |
| thiserror-impl | 1.0.69 | MIT OR Apache-2.0 |
| thiserror-impl | 2.0.21 | MIT OR Apache-2.0 |
| tokio | 1.54.1 | MIT |
| tokio-macros | 2.7.2 | MIT |
| tokio-stream | 0.1.19 | MIT |
| tokio-util | 0.7.19 | MIT |
| unicode-ident | 1.0.26 | (MIT OR Apache-2.0) AND Unicode-3.0 |
| uuid | 1.27.0 | Apache-2.0 OR MIT |
| wasi | 0.11.1+wasi-snapshot-preview1 | Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT |
| wasm-bindgen | 0.2.129 | MIT OR Apache-2.0 |
| wasm-bindgen-macro | 0.2.129 | MIT OR Apache-2.0 |
| wasm-bindgen-macro-support | 0.2.129 | MIT OR Apache-2.0 |
| wasm-bindgen-shared | 0.2.129 | MIT OR Apache-2.0 |
| windows | 0.62.2 | MIT OR Apache-2.0 |
| windows-collections | 0.3.2 | MIT OR Apache-2.0 |
| windows-core | 0.62.2 | MIT OR Apache-2.0 |
| windows-future | 0.3.2 | MIT OR Apache-2.0 |
| windows-implement | 0.60.2 | MIT OR Apache-2.0 |
| windows-interface | 0.59.3 | MIT OR Apache-2.0 |
| windows-link | 0.2.1 | MIT OR Apache-2.0 |
| windows-numerics | 0.3.1 | MIT OR Apache-2.0 |
| windows-result | 0.4.1 | MIT OR Apache-2.0 |
| windows-strings | 0.5.1 | MIT OR Apache-2.0 |
| windows-sys | 0.45.0 | MIT OR Apache-2.0 |
| windows-sys | 0.61.2 | MIT OR Apache-2.0 |
| windows-targets | 0.42.2 | MIT OR Apache-2.0 |
| windows-threading | 0.2.1 | MIT OR Apache-2.0 |
| windows_aarch64_gnullvm | 0.42.2 | MIT OR Apache-2.0 |
| windows_aarch64_msvc | 0.42.2 | MIT OR Apache-2.0 |
| windows_i686_gnu | 0.42.2 | MIT OR Apache-2.0 |
| windows_i686_msvc | 0.42.2 | MIT OR Apache-2.0 |
| windows_x86_64_gnu | 0.42.2 | MIT OR Apache-2.0 |
| windows_x86_64_gnullvm | 0.42.2 | MIT OR Apache-2.0 |
| windows_x86_64_msvc | 0.42.2 | MIT OR Apache-2.0 |
| xml | 1.4.0 | MIT |

**Licences.** Every declared licence is permissive (MIT, Apache-2.0, BSD-3-Clause, Unlicense, Unicode-3.0). None is
copyleft. A declared
licence is a crate's own claim and is not checked against its source here.

## 5. Anomaly evaluation

IEC 62304 asks for the published anomaly list of each SOUP version in use to be evaluated for anomalies that could lead
to a hazardous situation. Two sources were read on 2026-10-08. A third, the open issue tracker, could not be then and was
read on 2026-12-08 (§5.2.2).

### 5.1 RustSec advisory database

`cargo audit` 0.22.2 against the RustSec database (commit `550efd3d`, 1,295 advisories) scanned `common/Cargo.lock`
(110 packages, a superset of the 100 in §4). **Result: 0 vulnerabilities and 0 warnings** (none unmaintained, unsound
or yanked). This covers every crate in §4, but only for what RustSec has published: it is an absence of reports.

### 5.2 btleplug's own changelog, 0.12.0 → 0.13.4

Read from the project's `CHANGELOG.md`. Entries on the backends and calls this app uses, none of which Rev 1's pin
(0.12.0) carried the fix for:

| Fixed in | Backend | Defect | Effect on this app |
|----------|---------|--------|--------------------|
| 0.13.3 (#487) | macOS | A panic on a late or unexpected discovery callback killed the CoreBluetooth event thread, so every later operation hung | The link stops answering until the app restarts |
| 0.13.3 (#486, #488, #489) | macOS | `discover_services()`, concurrent connect/disconnect/discover, and reads/writes/subscribes could never resolve | A hub that is linked but reads nothing; a write that never returns |
| 0.13.1 (#471) | macOS | `subscribe()` never resolved when the device refused it | Notifications silently missing |
| 0.13.0 (#464) | macOS | Operations not queued FIFO; write-without-response order not kept under backpressure | **A protocol upload's chunks could arrive out of order** (the hub rejects it by signature, so the failure is a refused upload) |
| 0.13.3 (#484) | Windows | After a dropped connection every GATT operation failed until an explicit `disconnect()` | The shared manager's 2 s reconnect would not recover the link |
| 0.13.3 (#481) | Windows | Deadlock on concurrent GATT operations on one service | Mitigated here, because the worker runs one operation at a time |
| 0.13.2 (#476) | Windows | Callback memory leak as adapters are allocated and freed | Slow growth over a long session |
| 0.13.3 (#482) | Windows | Scanner crash on a truncated service-data section | A nearby device's advertisement could end the process |
| 0.13.3 (#485) | Linux | `mtu()` panic on BlueZ < 5.62, poisoning the service cache | Link dead after the panic |
| 0.13.0 (#326) | Windows | Duplicate subscription handlers, non-retryable failed CCCD writes | Duplicate or missing notifications |

0.13.0–0.13.3 also made Coded PHY scanning on by default on Windows, which stopped some adapters delivering ordinary
advertisements; **0.13.4 (#493) makes it opt-in again**, and this app does not opt in. That is the reason the pin is
0.13.4 and not the first 0.13.

**Disposition.** The pin moves from 0.12.0 to **0.13.4** (`common/btle-jni/Cargo.toml`). The Rust encoding tests build and
pass on Linux against it. No hub, macOS or Windows run has exercised either version. 0.13.4 is five days old at this
record's date and has less field time than 0.12.0; the changelog's fixes are the reason to take it, and a radio run is
still owed.

### 5.2.1 0.13.4 → 0.13.5 (2026-12-08)

0.13.5 (published 2026-10-10, read from `CHANGELOG.md` and the crates.io record) fixes, on the backends this app uses:

| Fixed in | Backend | Defect | Effect on this app |
|----------|---------|--------|--------------------|
| 0.13.5 (#494) | macOS | Memory grows without bound while scanning: CoreBluetooth's autorelease pool was never drained | The app scans whenever Bluetooth is on and no hub is linked, possibly for hours, so the app's memory grew for as long as no hub was in range |
| 0.13.5 (#496) | Linux | `connect()` failed with "Service discovery timed out" for a slow, unpaired peripheral (timeout 5 s → 30 s) | A first connection to an unpaired hub could fail and retry |
| 0.13.5 (no issue number) | Linux | Adapters whose modalias is `bluetooth` were missing from `Manager::adapters()` | Some Linux machines found no adapter and read as Bluetooth off |

Its other fixes are Android only (#495, #497). It takes `bluez-async` 0.9 (Linux only). `bluez-async` 0.9.1 exists but was
published 2026-11-30, under two weeks before this reading, so the lock takes **0.9.0** (2026-09-21); `itertools` moves to
0.15.0 with it. **Disposition:** the pin moves to **0.13.5**. The [Rust](GLOSSARY.md#rust) tests build and pass on Linux, and the crate
type-checks for macOS (`aarch64-apple-darwin`) and Windows (`x86_64-pc-windows-msvc`). No radio has run it.

### 5.2.2 The open issue tracker (2026-12-08)

All 37 open issues on `github.com/deviceplug/btleplug` were read by title and label, and the six bearing most on this app
in full. No GitHub release is published; the changelog is the release record. Open defects on the calls this app makes
(scan, connect, discover, subscribe, ordered reads and writes) on macOS, Windows and Linux:

| Issue | Backend | Open defect | Effect on this app | Disposition |
|-------|---------|-------------|--------------------|-------------|
| #413 (2024-12-10) | macOS | After a disconnect and a reconnect, the peripheral's `notifications()` stream never yields again | **After the hub drops and the manager reconnects, live session values stop updating while the app shows connected.** Reads and writes still go, so a stop still reaches the hub | Device-run box (macOS M3); no maintainer fix |
| #325 (2023-07-26) | Windows | [GATT](GLOSSARY.md#gatt) operations and `discover_services` hang in uncached mode; a 5 s fallback was added upstream, and a report against 0.13.4 (2026-11-22) says calls still wedge after pairing | A paired hub whose reads and uploads stall | Device-run box (Windows runbook, after the pairing box); acknowledged, partly fixed |
| #500 (2026-10-16) | macOS | Every `Adapter` created spawns a CoreBluetooth thread that never ends | None today: this app opens one adapter and keeps it; a refused permission fails before the thread starts | A fix (#508) is proposed upstream; keep opening one adapter |
| #412 (2024-12-10) | Linux | Connects fail with "software caused connection abort" on some machines | Linux is not a shipped target; a developer host may not link | Triaged upstream |
| #426, #393 | macOS, Linux | No bonding call; numeric-comparison pairing unsupported on Linux | Pairing stays the operating system's, as `OI-UI-KMP-03` (1) records | None needed |

Read by title only, so their acknowledgement is unknown: #452 (peripherals still listed after power-off), #429 and #260
(Windows connect and disconnect), #405 (Windows lists devices no longer advertising), #378 (re-use of a dropped peripheral,
macOS), #341 (notification values cut at 20 bytes), #332 (`adapter.events()` stops after a while), #335 (an authorisation error on
macOS older than 12), #250 (WinRT exceptions), #255 (`start_scan` while scanning). #341 and
#332 would show as missing live values or a missed disconnect, which the device run's C4 boxes would see. No open issue
reports Windows pairing automatically, or not, when an encrypted characteristic is read, so `OI-UI-KMP-03` (1) stays
a device-run question.

**RustSec.** Not reachable from the 2026-12-08 evaluation environment, and covered since by CI. `dependency-scan.yml` runs
OSV-Scanner 1.9.2 over `common/Cargo.lock` on every change to it and weekly. Its run on `main` at the commit that moved the pin
(run 48209259590, 2026-12-09, commit `8543a83b`) read 170 packages, `btleplug` 0.13.5, `bluez-async` 0.9.0 and `itertools`
0.15.0 among them, and reported **no issue**. The one advisory it filtered, RUSTSEC-2026-0620, is against `curve25519-dalek`
and accepted in `common/osv-scanner.toml` (`NP-SOUP-RUST-001` §6.1b); that crate is not in §4's tree. The [OSV](GLOSSARY.md#osv) database carries
RustSec's advisories (that filtered ID is one), so for these three crates it stands in for the RustSec scan of §5.1; the
run's log was read on 2026-12-10 (`OI-UI-KMP-03` (4)). Unlike `cargo audit` it does not read the crates.io index, so
whether a version is yanked was checked separately against crates.io the same day: none of the three is. It is an absence
of reports, as §5.1 was.

### 5.3 Hazard reading

The link carries commands and status between the companion app and the hub. It does not carry an enable: the safety MCU
owns every stimulation enable line (CLAUDE.md §4.2) and a session runs from the hub's own signed protocol. A hung or
dead link therefore cannot start or sustain stimulation. What it can do:

- stop a protocol upload (refused by signature or never completed), leaving no session started;
- stop the app learning session state, impedance or cervical fault records, which are display and acknowledgement paths;
- **leave a stop request unsent.** `requestSessionStop` is a link write. Whether the hub offers a stop that does not
  depend on the link was raised as `OI-UI-KMP-09`. **Decided 2026-10-28 (principal):** pulling the [USB-C](GLOSSARY.md#usb-c) cable is the
  accepted link-independent stop for now, and no hub or headset stop control or timeout is required (`NP-SW-001`
  `SWR-SS-08`). That acceptance holds only as far as the loss of power is itself a controlled end of stimulation, which
  `RISK-PWRSRC-01` and `OI-PWRSRC-11` say is not established yet. Until it is, a link hang during a session is an
  inconvenience only as far as the cable is a safe stop.

### 5.4 Not done

1. ~~**btleplug's open issue tracker.**~~ Done 2026-12-08 (§5.2.2): every open issue read by title, six in full. The
   RustSec scan of the three crates 0.13.5 brought is done too, by CI's OSV-Scanner run on `main` (§5.2.2).
2. **Per-crate review** of the 99 other crates beyond RustSec. Most are `tokio`, `futures`, `windows` and `objc2`
   family crates whose defect history is wide; RustSec reports none.
3. **The [software safety class](GLOSSARY.md#software-safety-class)** (§3).
4. ~~**Whether the hub has a link-independent stop**~~ Decided 2026-10-28 (§5.3, `SWR-SS-08`); what it rests on is
   `OI-PWRSRC-11`.
5. Build-script and procedural-macro crates are outside the normal-dependency tree of §4.
6. Registering this record in a companion-app SOUP list, which does not exist yet.

## Revision history

Revisions before the first row below were not recorded in a table in this document.

| Rev | Date | Author | Description |
|---|---|---|---|
| 3 | 2026-12-06 | NeurOne Quality | **Front matter reformatted: each field on its own line, with a blank line between fields (`docs/FRONT_MATTER_TEMPLATES.md` rule 6).** Formatting only; no field value or content changed. |
| 4 | 2026-12-09 | NeurOne Software Engineering | **§5.2.1, §5.2.2: btleplug moved to 0.13.5 (fixes unbounded memory growth while scanning on macOS, #494; `bluez-async` 0.9.0, `itertools` 0.15.0), and its open issue tracker read: #413 (macOS notifications lost after a reconnect), #325 (Windows GATT stalls) and #500 (macOS thread per adapter) bear on this app, each with a device-run box or a disposition. §2: `objc2-core-bluetooth` 0.3.2, already in the tree, becomes a direct dependency on macOS; tokio corrected to 1.54.1. RustSec not re-run for the changed crates. §5.3, §5.4: the link-independent stop is no longer an open question here; it was decided 2026-10-28 (`OI-UI-KMP-09`, `SWR-SS-08`) and rests on `OI-PWRSRC-11`.** |
| 5 | 2026-12-11 | NeurOne Software Engineering | **§5.2.2, §5.4: the RustSec scan of btleplug 0.13.5, bluez-async 0.9.0 and itertools 0.15.0 is recorded: dependency-scan.yml's OSV-Scanner job read common/Cargo.lock with them in it on main (run 48209259590, 2026-12-09) and reported no issue, and none of the three is yanked (OI-UI-KMP-03 (4)).** |
| 6 | 2026-12-15 | NeurOne Quality | **Links only (NP-CONV-001 §4.5): the first use of each glossary term now links its entry in `docs/GLOSSARY.md`, and each reference the References field lists links its document or official page. No requirement, figure or decision changed.** |
