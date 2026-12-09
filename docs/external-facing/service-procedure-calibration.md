# Procedures: calibration (tiers A and B, and the Depot)

**Status:** DRAFT, written on 2026-12-09 from the service network design and the documents named below, and **not yet reviewed by the service owner** (the principal, CEO). No partner has run it and no helmet hardware is committed, so every step describes the design, not a tested procedure. Where a figure, a tool or an acceptance limit is not defined anywhere, this document says so and sends the helmet on; it never supplies one. Until the service owner issues it, the *interim* routing in the tier document still applies.

**For:** optical centers (secondary calibration), electronics repair technicians (magnetometer calibration), and owners who want to know what calibration the helmet does by itself. Read `service-network-overview.md` first.

## C1. What the helmet calibrates by itself (no visit, no tool)

*Source: `docs/reference/durability-maintenance.md` §7.3.*

| Sensor | What the helmet does | What you do |
|--------|----------------------|-------------|
| EEG amplifier | Corrects gain and offset at the start of each session | Nothing |
| Light-dose photodiodes | Separates a fouled window from an ageing LED | Clean the window when the app says to; nothing else |
| Temperature sensors | The hub compares them with its own at rest and flags a difference of 1.5 °C | Nothing |
| Lens contacts | The app prompts a cleaning when the lens takes more than 3 seconds to change | Clean the contacts |
| Audio mesh | The app detects fouling | Replace the snap-in mesh frame yourself |
| Magnetometers (fluxgate) | Zeroes at the start of each session and compares the field it reads with the local geomagnetic field | **See C2** |

A partner never "calibrates" anything in this table. A prompt in the app comes from a measurement, never from the calendar.

## C2. Magnetometer (fluxgate) calibration (tier B, or the Depot)

*Source: the same table (§7.3: scale-factor drift needs a Helmholtz test coil), `docs/reference/service-network.md` §8.1.*

**Why it exists.** The magnetometers' zero is renewed every session, but their **scale factor** drifts, and only a test coil of known field can correct it. A drifting scale factor degrades the helmet's active magnetic cancellation. The passive shield is unaffected. The expected need is once every three to five years. That interval is an expectation, not a trigger: the app flags the need from a measurement, and the fleet's device-condition records predict it months ahead.

**Who.** The Depot does the precision calibration. A tier B shop does it only with the test coil and only when NeurOne has issued the procedure to it. **Today it is not issued, so every magnetometer calibration goes to the Depot.**

When the procedure is issued, it follows this shape, which this document cannot fill in:

1. Confirm the request comes from the app's own prompt or from the Depot, and note the helmet's serial number and firmware version.
2. Place the helmet in the test coil as NeurOne specifies. **Not defined yet:** the coil, its field levels, the positioning and the ambient field limits.
3. Run the calibration with NeurOne's tool and let it write the new scale factors. **Not defined yet:** the tool and the acceptance limits.
4. Confirm the helmet reports the new calibration and that the app's magnetometer prompt has cleared.
5. Record the date, serial, tool version and result. A failed or out-of-limit result goes to the Depot.

**You never:** write or edit a calibration value by hand, calibrate against a field you have not measured, or sign off a result the tool did not accept.

## C3. Secondary calibration (tier A, with the loaned reference unit)

*Source: `service-tier-a-optical-centers.md`, `docs/reference/service-network.md` §8.1.*

The reference unit is on loan from NeurOne and stays its property. **What the reference measurement measures, how it is taken and what result is acceptable are not defined anywhere in the design documents.** Until NeurOne issues them, **do not take a measurement.** Send the helmet to the Depot, as `service-tier-a-optical-centers.md` already says, and tell the owner why.

## Records

Date, serial, task, tool version if any, result, and any deviation. Nothing about the person's health, sessions or settings.
