# OI-UI-KMP-06 — browser run (the shared `:web` build, Web Bluetooth)

**Status:** DRAFT, not sent.

**From:** Software (Claude Code session, 2026-11-30).

**To:** whoever holds a Chromium browser, and for the hub boxes a hub; unnamed.

**GitHub issue:** [#726](https://github.com/stevehickman/NeuroPulse/issues/726).

Read `oi-ui-kmp-06-device-run-common.md` first (rules and boxes C1 to C9 apply, with the browser's differences below).

**What is under test.** The shared Compose build compiled to [WebAssembly](../GLOSSARY.md#webassembly) (`app/NeurOneUI/web`), **not** the React app that `app/web` held (deleted 2026-12-06, `OI-UI-KMP-05`). It has
been exercised in headless browsers and against a **mocked** `navigator.bluetooth`; `WebBleCentral` has never talked to a real hub (`OI-UI-KMP-03`).

## B1. Get the build and serve it

- [ ] **CI artifact:** the latest green `Android CI (Gradle)` run, artifact **`neurone-web-wasm-dist`** (a static folder). The build step is strict, so a green
      run that reached it has the artifact; a run whose job was skipped (nothing relevant changed) has none, so take an earlier one.
- [ ] **Or build:** `cd app/android && gradle :web:wasmJsBrowserDistribution`; the folder is `app/NeurOneUI/web/build/dist/wasmJs/productionExecutable/`
      (`index.html`, `neurone-web.js`, `.wasm` files, `neurone-web.css`). Gradle downloads Node and yarn on first use. Build id = the commit (C0).
- [ ] **Serve on the same computer:** in that folder run `python3 -m http.server 8080` (or `bunx serve .`) and open **`http://localhost:8080`**.
      `localhost` is a secure context, so Web [Bluetooth](../GLOSSARY.md#bluetooth) is available. **Opening `index.html` from `file://` is expected not to work**; do not try to get around it.
- [ ] **Serve to a phone or another computer** (optional): this needs a real **`https://`** address with a certificate that device trusts
      (**human supplies** the host and certificate; no certificate or tunnel credential goes in the repository). `http://<lan-ip>:8080` is **not** a
      secure context: confirm the app then says Bluetooth is unavailable and does not crash. That is the expected result.
- [ ] **A supported browser:** Chrome or Edge on desktop, or Chrome on Android. Record the exact version in C0. **Safari, Firefox and any
      browser on iOS have no Web Bluetooth**: open the page in one of them: C1 to C3 must run, the hub boxes must show a plain message that the
      browser cannot talk to the hub, and the page must not break.
- [ ] **Headers (if you used a real host):** `.wasm` is served as `application/wasm`; the page's own [Content-Security-Policy](../GLOSSARY.md#csp) (a `<meta>`) is
      not weakened by the host; the host sends `frame-ancestors 'none'` (the meta cannot). Open the console: **no CSP violation, no failed
      module load**, only the page's own origin in the network tab. Any request to another origin is a finding.

## B2. Browser differences from the common boxes

- [ ] **C1:** after a reload the app starts over at the age gate: **by design** (`holdsStateInMemoryOnly`, `OI-PRES-08`), and the page
      says the state is not kept. Pass if both are true. Pass the age gate, release (including decline) and consent screens again.
- [ ] **C2:** switch the **browser's** language (not the OS's) to es-419 and zh-Hans; the app follows it. **ar** mirrors the layout.
- [ ] **C3:** no gate is offered (ruling `OI-PRES-08`): Settings has no "Lock my health data"; nothing asks for a passphrase on reload.
- [ ] **C7 backup:** because nothing is kept, a **backup file** is the only way to keep anything. **Download the backup**: the browser saves a
      file; its name is random. Open **Restore from a backup** in a fresh tab and choose it with the code: state returns. Whether the file is
      sealed under a code or passphrase is `OI-PRIV-79` (open): record what the app tells the person about it.
- [ ] **C8 erase:** **Erase this browser's data** clears what the page stored (site data in the browser's developer tools → Application:
      list store names only). Reload: new install.
- [ ] **Tab and window:** open the app in two tabs at once: what happens? Record it (state is per tab since nothing is shared at rest).
      Close the tab: nothing is kept; the next open is a fresh start.
- [ ] **Window size:** from a narrow phone width to a wide monitor, nothing is clipped; **zoom** to 200% and 50%.
- [ ] **Keyboard and screen reader:** tab through the age gate and the five tabs; the focus order is sensible; with a screen reader on, the gate's text is read. (Compose for web draws on a canvas, so record what the reader actually announces.)
- [ ] **Cloud sign-in** (the backup place, if you have an account to try): the sign-in window opens, returns to `oauth-callback.html`, and closes; no token is shown. Use a throwaway account. Optional.

## B3. Bluetooth with a real hub (Web Bluetooth; C4 to C6)

- [ ] **Connect Hub** is a **button**, and the browser's own device chooser opens when it is clicked (a scan cannot start without a click). Pick the hub.
      Cancel the chooser once: the app returns to disconnected and the button is usable again.
- [ ] After a device is picked, the app connects. Record whether the browser or the OS asked for anything else.
- [ ] **Disconnect:** switch the hub off, then on: the app reconnects **without another click** (about two seconds after the drop) until the tab is
      closed. Record what you saw. After a **reload**, the chooser is needed again (nothing is remembered).
- [ ] Bluetooth switched off in the OS: the app says so in plain words.
- [ ] **A site permission blocked** (Chrome's site settings → Bluetooth → Block): the app says the browser blocked it and does not crash.
- [ ] Then C4 live values, C5 and C6. **Autonomous upload** from the browser: record exactly what the hub answered. **Session download**
      comes over this link only (no [USB-C](../GLOSSARY.md#usb-c) from a page): record the transport the app names.
- [ ] Web Bluetooth does not give the page a way to confirm the link is encrypted. Record what the app shows about it, if anything: that is the `CLAUDE.md` §23 question for this transport, to be answered by the owner, not by you.

## B4. Record

C0 with the browser and version, OS, **how the page was served** (localhost, or a named [HTTPS](../GLOSSARY.md#https) host by kind only), the build id, and the findings table. For a console error, paste the message
text after reading it for health data (there should be none), never a screenshot of the app's screens.

**Where the user documents are (box C1):** Served beside the page: open `/user-docs/MANIFEST.txt` and `/user-docs/docs/external-facing/install-guide.md` on the same origin.
