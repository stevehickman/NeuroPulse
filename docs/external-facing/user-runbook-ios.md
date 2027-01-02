# Running the NeurOne app on an iPhone

**Status:** DRAFT, working text for end users.

**Audience:** [warranty owners](../GLOSSARY.md#warranty-owner) and users of an iPhone. Installing the app is `install-guide.md`; this is what to do after it is on your iPhone.

**Where things stand.** The app is a **test build** that has not been signed by [NeurOne](../GLOSSARY.md#neurone) and has not been run on every device it is meant for.
Any step below written as "expected" is general knowledge about an iPhone, not something checked on a real one. If a step does not work as
written, that is useful news: tell the person who gave you the build, in words, and never send health data.

## What you can do today

**You cannot install the app on an iPhone yet.** A signed build needs an Apple developer identity for NeurOne that is not in place, and
there is no TestFlight (`install-guide.md`). This is a known blocker you cannot fix, so do not look for a copy elsewhere: an app that says it
is NeurOne and comes from anywhere but the person who gave you the build is not ours.

Until that changes, the options are:

- **Use another platform.** The same app runs on Android (`user-runbook-android.md`), on a Mac (`user-runbook-macos.md`), on Windows
  (`user-runbook-windows.md`) and in Chrome or Edge (`user-runbook-web.md`). Your backup file moves between them, because every
  platform is the same app. A backup made on one platform restoring on another is expected, not yet checked.
- **A browser on the iPhone is for looking only.** Every iPhone browser is built on Safari's engine, which cannot talk to the hub, so
  you can open the screens but not connect a helmet.
- **A Mac with Xcode can run the simulator version.** It runs only inside the Mac's iPhone simulator, with no Face ID, no passcode lock
  and no [Bluetooth](../GLOSSARY.md#bluetooth), so it is for looking at screens. The person who gave you the build will give you its file.

## When an iPhone build exists

This section describes what the app is meant to do on an iPhone, so you know what to expect. It is **not yet checked on a real
iPhone**, and nothing below should be treated as a result.

## Using the app

1. **Age gate.** The app asks first. Failing it blocks the rest.
2. **Biometric release.** A screen says what NeurOne will never do. You can **decline**, and the app stays usable without it.
3. **Research consent.** Two screens. Nothing is switched on for you: choosing every research area is **not** [blanket consent](../GLOSSARY.md#blanket-consent),
   and you can say no to all of it. Withdrawing later stops only what you withdraw; withdrawing blanket consent stops all research.
4. **The five tabs:** Session, History, Consumables, Privacy and Settings.
5. **Connecting your hub** (needs a hub; the app works without one): Settings, device setup, **Connect Hub**. The iPhone asks to allow **Bluetooth** the first time; allow it.
   If the app says **Pair your hub**, follow it. If your hub is switched off or out of reach, the app says so and reconnects when it
   is back.
6. **Programming the helmet to run on its own** (Autonomous): in device setup choose **Choose Protocol**, pick a stored protocol and
   upload it. The app tells you whether the hub stored it or refused it, and why. A protocol that breaks a safety limit is refused
   before anything is sent. The hub's own limits cannot be turned off from the app.
7. **Language.** The app follows the iPhone's language (Settings → General → Language & Region). Eleven languages are provided; Arabic reads right to left.

No person should wear the helmet to try the app: the app is still a test build (see the status above), and this runbook is about the
software, not a treatment.

**iPhone behaviours to expect.**
- Rotating the phone or using an iPad in any orientation keeps your place; on an iPad the screen uses a side rail.
- The backup file appears in the app's folder in the **Files** app (file sharing is on). Its name is random, so it says nothing about you. Your recordings are not in that folder: the app keeps them sealed where the Files app does not show them, and a plain copy leaves the app only when you export one. Not yet checked on an iPhone.
- Your data is protected by the phone's own passcode and Face ID or Touch ID once the [presence gate](../GLOSSARY.md#presence-gate) is on. The gate is off in test builds.

## Your data, your backup and your erase

Your health data stays on your iPhone under your key. NeurOne cannot read it, and installing or using the app does not send it anywhere.
The data that describes the helmet itself is kept apart from yours, and goes to NeurOne only if the helmet's warranty owner has agreed.

- **Make a backup** (Settings, backup): choose **Make me a recovery code** or **Use my own passphrase**. **Write the code on paper.**
  Do not photograph it, type it into a chat or send it to anyone. Without it a backup cannot be opened, and nobody at NeurOne can
  recover it for you.
- The backup file is saved where you choose.
- **Restore** on a clean install: **Restore from a backup**, choose the file and enter the code. A wrong code is refused and changes nothing.
- **Erase:** Settings, **Erase this phone's data**. You tick a box first, and it **cannot be undone**, so back up first if you want to keep
  anything. It erases everything NeurOne keeps on this iPhone, for everyone who uses the app on it. Backups you made are kept, and so is
  anything on your helmet. Afterwards the app starts again by itself, at the age gate, and says that its data is erased.
- **To remove the app, erase first**, while the phone is online, then delete the app from the Home Screen. Deleting alone does less: the
  phone may keep a small key that holds nothing readable, any usage statistics you shared stay until they expire, and the app's access to
  a cloud account is not ended. A backup in the app's own folder goes with the app, so copy it somewhere else first. The hub's pairing is
  separate: remove it in **Settings → Bluetooth** if you want it gone.

## If something goes wrong

Write down what you did, what you expected and what you saw, and the app's version and your iPhone model and iOS version. **Do not send screenshots or text from
any screen that shows your health data, consent choices, recovery code or passphrase.** Send it to the person who gave you the build.
Testers who hold hardware use the device-run runbooks listed in `README.md`; this file is for people who just want to use the app.
