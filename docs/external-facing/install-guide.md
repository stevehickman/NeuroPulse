# Installing the NeurOne app

**Audience: [warranty owners](../GLOSSARY.md#warranty-owner) and users.** How to put the [NeurOne](../GLOSSARY.md#neurone) app on your phone, computer or browser, and how to take it off.
Building the app is a different job, done by software developers (`app/NeurOneUI/BUILDING.md`); you do not need it.

**Where things stand.** The app is not in any app store and there is no download page yet. The only builds are **test builds** that
come from the person who gives them to you. They are **not signed by NeurOne**, so your computer or phone will warn you, and the
steps below say what to expect. If a step does not work as written, tell the person who gave you the build what you saw (in
words; never send health data). Do not install a copy from anywhere else.

**The documents are in the app.** The documents listed in `README.md` (this guide, the [NPPS](../GLOSSARY.md#npps) language reference, the privacy notice
and the others) come inside every installation package, in a folder called `user-docs`: in the Android app's files, in the Mac and
Windows app's resources, beside the page in the browser and in the iPhone app. A `MANIFEST.txt` beside them says what is there.

**Before you start.**
- Make a **backup** if you already use NeurOne, and keep its recovery code or passphrase (Settings, backup). Some steps
  below remove the app, and removing it can remove its data.
- Your health data stays on your device and under your key; NeurOne cannot read it (`CLAUDE.md` §5). Installing does not send it anywhere.
- A hub is **not** needed to install or open the app. It is only needed to connect to your helmet.

## Android phone

You need Android 10 or later.

1. Get the file `app-debug.apk` from the person giving you the build, onto the phone.
2. Open it. Android asks you to allow installs from the app you opened it with (your browser or Files). Allow it **for this
   once**; you can switch it off again afterwards in Settings.
3. If Play Protect warns that the app is from outside the store, choose **Install anyway**.
4. Open NeurOne. When it first needs [Bluetooth](../GLOSSARY.md#bluetooth), Android asks for **Nearby devices**: allow it to connect to your hub. On Android 10
   and 11 the hub cannot be scanned for, by design; the app tells you.

A test build cannot be updated by a build made on a different computer: to move to a newer one, **uninstall first** (back up first).

## iPhone

**You cannot install the app on an iPhone yet.** A signed build needs an Apple developer identity for NeurOne that is not in place,
and there is no TestFlight. This is a known blocker, not something you can fix. If you have a Mac with Xcode and want to try the
**simulator** version, the person who gave you the build will give you its file; it runs only inside the Mac's iPhone simulator, with
no real Face ID and no Bluetooth, so it is for looking at the screens only.

## Mac (Apple Silicon)

You need a Mac with an Apple chip (not Intel) and macOS 14 or later.

1. Open `NeurOne-1.0.0.dmg` and drag **NeurOne** into **Applications**.
2. The first time you open it, macOS is expected to refuse ("cannot check it for malicious software", or "is damaged"), because
   the app is not signed or notarised. Then **either**:
   - open **System Settings → Privacy & Security**, scroll to *Security* and choose **Open Anyway** for NeurOne; **or**
   - in Terminal: `xattr -dr com.apple.quarantine /Applications/NeurOne.app`.
3. Open NeurOne. The first time it looks for your hub, macOS asks to allow **Bluetooth**: allow it.

These are the usual steps for any unsigned Mac app and **have not yet been checked on this one**. If the app still will not open, report it.

## Windows PC

You need Windows 10 or 11 (64-bit) with [Bluetooth LE](../GLOSSARY.md#ble) for the hub.

1. Double-click `NeurOne-1.0.0.msi`.
2. Windows SmartScreen is expected to say **Windows protected your PC**, because the installer is not signed. Choose
   **More info → Run anyway**. If the file is blocked outright, right-click it, **Properties → Unblock**, then try again.
3. A PC managed by an employer or school may refuse unsigned installers; use a personal computer.
4. Open NeurOne from the Start menu.

These are the usual steps for any unsigned Windows installer and **have not yet been checked on this one**.

## In a browser

There is nothing to install. Someone opens the app's address in a browser; for a hub you need all of these:

- **Chrome or Edge** on a computer, or **Chrome on Android**. Safari, Firefox and every browser on an iPhone cannot talk to the hub
  (the app says so); you can still look at the screens.
- An address that starts with **`https://`**, or `http://localhost` on the same computer. The browser refuses Bluetooth on any other address.
- **The browser keeps nothing**. If you reload or close the tab, you start again. To keep anything, **make a backup file** and
  restore from it next time. This is by design.
- Connecting a hub starts with a button, and the browser shows its own list of devices. Choose your hub there.

## Taking it off

Removing the app is not the same as erasing your data. **To erase your data first, use the app's own erase** (Settings): it asks
once and cannot be undone. Then remove the app:

- **Android:** Settings → Apps → NeurOne → Uninstall.
- **Mac:** drag NeurOne from Applications to the Bin. Your data is in `~/Library/Application Support/NeurOne`; the erase removes it, and
  otherwise it stays.
- **Windows:** Settings → Apps → NeurOne → Uninstall. Your data is in `%LOCALAPPDATA%\NeurOne` and stays unless you erase it first.
- **Browser:** the app's erase clears what the page stored; closing the tab removes the rest.

Your hub's pairing with a phone or computer is separate: remove it in the system's Bluetooth settings if you want it gone.

## If something goes wrong

Write down what you did, what you expected and what you saw, and the app's version and your device model. **Do not send
screenshots or text from any screen that shows your health data, consent choices, recovery code or passphrase.** Testers use the
runbooks in this directory (`README.md`), which record the same details in a table.
