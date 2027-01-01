# Running the NeurOne helmet simulator

**For:** trainers and sales staff who demonstrate the helmet, clinicians and researchers who want to try a protocol before hardware, and
app developers who need something to connect to instead of a helmet. The full manual is `simulator/HOWTO.md`; this is the short
procedure, with what to observe and what to write down.

**Status:** DRAFT, awaiting review by [the principal](../GLOSSARY.md#the-principal) (CEO); written from the simulator manual on 2026-12-01.

## What the simulator is, and is not

It is a browser 3D model of the helmet that runs protocols and shows lights, a timeline and live numbers.

- **It is not a medical device and not a measurement.** The [EEG](../GLOSSARY.md#eeg), heart-rate and dose numbers it shows are **placeholders**. Do not quote
  them, and do not use a simulator run as evidence that a protocol is safe or effective. The simulator says on screen that its timing is
  indicative; its results are never verification evidence for the device.
- **It uses no real data.** Nothing about a person goes into it, and you must not paste any into it or into a report about it.
- The helmet shape is a stand-in until the final shell is drawn, and the socket positions are a provisional layout.

## What you need

| You need | Notes |
|----------|-------|
| A current browser | Chrome or Edge 112 or later, Safari 17 or later, Firefox 115 or later. WebGL 2 must work |
| A web server for the project folder | Python 3 or Node.js is enough. **Opening the file directly (`file://`) does not work**, by design |
| The project folder | The simulator reads the protocol library from the folder above its own, so serve the **project's top folder**, not the `simulator` folder |
| One built file | `simulator/js/generated/neurone_npps.wasm`, made once with `scripts/build-npps-wasm.sh` (the protocol parser). If it is missing, protocols cannot be parsed and the device [API](../GLOSSARY.md#api) refuses every session start |
| No internet | The simulator asks no other site for anything and works offline |

## Procedure 1: start it

1. In the project's top folder run `python3 -m http.server 8080` (or `npx serve . --listen 8080`).
2. Open `http://localhost:8080/simulator/` in your browser.
3. **Pass:** a 3D helmet appears with no zones lit and the session clock at 0:00. **Finding:** a blank page, or a message about the parser file
   (record the browser, its version, and the message).

## Procedure 2: run a protocol

1. In the right panel open **Protocol** and choose one. For a first run, choose **[[T1](../GLOSSARY.md#t1)] Alpha Calm** or **[T1] Gamma Focus**.
2. **Check the left panel.** The protocol's zones should now be on, with their wavelengths and frequency set.
3. Optionally turn on **Visual Goggles** and the **[VNS](../GLOSSARY.md#vns) + [HRV](../GLOSSARY.md#hrv) Clip** to see the full configuration.
4. Press **Start**. **Observe:** the timer runs, the progress bar fills, the lit sockets pulse at the set frequency, the side indicator
   pulses, and the numbers update.
5. Orbit, zoom and use **Front, Side, Top** to look from other angles.
6. **Pause** stops the clock and freezes the lights. **Stop** ends the session at once, with no confirmation, and resets to 0:00.
   Stop before you change protocol.

**Pass:** each of the above happens. **Finding:** the lights do not pulse at the stated frequency, a zone shows the wrong wavelength, or the
page slows to an unusable rate (note the frame rate and the graphics hardware).

## Procedure 3: build a configuration by hand

1. With nothing running, turn a zone on in the **Zone Modules** list. Its sockets light on the helmet.
2. Pick one or more wavelengths (660, 808, 1064 nm; 1064 needs the [smart module](../GLOSSARY.md#smart-module)) and a pulse frequency for that zone.
   **On hold since 2026-12-30:** the 1064 nm module is not offered for now. The simulator still shows 1064 nm.
3. Different zones may have different frequencies.
4. Where two zones share a socket, a zone contained entirely in another keeps its own settings on its sockets; otherwise the zone you chose last wins.
5. Start the session as in Procedure 2.

## Procedure 4: connect an app to the simulator (developers)

1. `cd simulator/server`, then `npm install` (first time only), then `node index.js`.
2. The server listens on `ws://localhost:9000`, **on your own machine only**. The page's **API** badge turns green: **API: Connected**.
3. Point your app at `ws://localhost:9000` instead of a helmet.
4. **Know the limits.** The link is plain, unencrypted `ws://`: it is for your own machine and development data only. The server refuses a
   session start whose signature it cannot check, and refuses every session start if the parser file is missing.
5. If the server is not running, the badge stays grey (**API: Offline**) and the page works as before.

## Procedure 5: firmware in the loop (advanced, experimental)

The simulator can run the helmet's own firmware with each tile simulated, so you can remove a tile or make one fail and watch the result.
It covers base light tiles only, and a tile is shown "driven" when the firmware commanded it, not when a safety processor would have
allowed it. Build and start steps are in `simulator/HOWTO.md` section 18. Nothing from this mode is verification evidence.

## If something is wrong

| Symptom | Likely cause and fix |
|---------|---------------------|
| Blank page | The file was opened directly; use the web server. Or the browser is too old (Safari earlier than 16.4 shows nothing) |
| "Parser file missing" | Run `scripts/build-npps-wasm.sh` once |
| **API: Offline** | Start the server (Procedure 4); the badge retries every few seconds |
| Choppy lights | Close other tabs, lower browser zoom; integrated graphics may run at about 30 frames per second |
| A protocol lists zones that are not lit | A socket in another zone that is still on keeps its own settings; stop, then choose the protocol again |

## What to write down

The browser and version, the machine's graphics, the protocol, what you did, what you expected and what you saw, in words. Never any
health data. The simulator's numbers are placeholders and should not appear in a report as results.
