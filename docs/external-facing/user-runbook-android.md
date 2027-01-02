# Running the NeurOne app on an Android phone

**Status:** DRAFT, working text for end users.

**Audience:** [warranty owners](../GLOSSARY.md#warranty-owner) and users of an Android phone (Android 10 or later). Installing the app is `install-guide.md`; this is what to do after it is on the phone.

**Where things stand.** The app is a **test build** that has not been signed by [NeurOne](../GLOSSARY.md#neurone) and has not been run on every device it is meant for.
Any step below written as "expected" is general knowledge about an Android phone, not something checked on a real one. If a step does not work as
written, that is useful news: tell the person who gave you the build, in words, and never send health data.

## Before you start

- Install the app first (`install-guide.md`, Android). Allow installs from your browser or Files **for this once** only.
- You need a phone with Android 10 or later. A hub is not needed to open the app.

## First start

Open NeurOne. It does not ask for any permission at launch. [Bluetooth](../GLOSSARY.md#bluetooth) is asked only when you first connect a hub, and notifications
(Android 13 and later) only when a reminder first needs them. If you say no, the app explains what stops working and carries on; you can
grant it later in **Settings → Apps → NeurOne → Permissions**.

## Using the app

1. **Age gate.** The app asks first. Failing it blocks the rest.
2. **Biometric release.** A screen says what NeurOne will never do. You can **decline**, and the app stays usable without it.
3. **Research consent.** Two screens. Nothing is switched on for you: choosing every research area is **not** [blanket consent](../GLOSSARY.md#blanket-consent),
   and you can say no to all of it. Withdrawing later stops only what you withdraw; withdrawing blanket consent stops all research.
4. **The five tabs:** Session, History, Consumables, Privacy and Settings.
5. **Connecting your hub** (needs a hub; the app works without one): Settings, device setup, **Connect Hub**. On Android 12 and later the phone asks to allow **Nearby devices** once; allow it. **On Android 10 and 11 the app cannot scan for a hub, by design** (a scan there needs a location permission, which the app does not ask for), and says so; use the app without a hub on those versions.
   If the app says **Pair your hub**, follow it. If your hub is switched off or out of reach, the app says so and reconnects when it
   is back.
6. **Programming the helmet to run on its own** (Autonomous): in device setup choose **Choose Protocol**, pick a stored protocol and
   upload it. The app tells you whether the hub stored it or refused it, and why. A protocol that breaks a safety limit is refused
   before anything is sent. The hub's own limits cannot be turned off from the app.
7. **Language.** The app follows the phone's language (Settings → System → Languages). Eleven languages are provided; Arabic reads right to left.

No person should wear the helmet to try the app: the app is still a test build (see the status above), and this runbook is about the
software, not a treatment.

**Phone behaviours to know.**
- Back from the first screen leaves the app; the age gate and release screens cannot be skipped with back.
- Rotating the phone keeps your place.
- The phone's own "back up my phone" does **not** carry NeurOne's data (the app turns that off on purpose). Use the app's backup.
- A battery saver may stop the app in the background and a reminder may then not arrive. If you rely on reminders, exempt NeurOne in the phone's battery settings.

## Your data, your backup and your erase

Your health data stays on this phone under your key. NeurOne cannot read it, and installing or using the app does not send it anywhere.
The data that describes the helmet itself is kept apart from yours, and goes to NeurOne only if the helmet's warranty owner has agreed.

- **Make a backup** (Settings, backup): choose **Make me a recovery code** or **Use my own passphrase**. **Write the code on paper.**
  Do not photograph it, type it into a chat or send it to anyone. Without it a backup cannot be opened, and nobody at NeurOne can
  recover it for you.
- The backup file is saved where you choose in the phone's file picker. Its name is random and its date shows as 1 January 1970 on purpose, so the file says nothing about you.
- **Automatic backup** can be switched on in the same place. If your data cannot be read at that moment, no backup is made and the app asks again.
- **Restore** on a clean install: **Restore from a backup**, choose the file and enter the code. A wrong code is refused and changes nothing.
- **Erase:** Settings, **Erase this phone's data**. You tick a box first, and it **cannot be undone**, so back up first if you want to keep
  anything. It erases everything NeurOne keeps on this phone, for everyone who uses the app on it. Backups you made are kept, and so is
  anything on your helmet. Afterwards the app starts again by itself, at the age gate, and says that its data is erased.

## Taking it off

Erase first (above), while the phone is online, then **Settings → Apps → NeurOne → Uninstall**. Uninstalling alone also removes the app's data from the phone, but any usage statistics you shared stay until they expire, and the app's access to a cloud account is not ended. To remove the hub's pairing as well, forget it in **Settings → Connected devices**. A test build made on a different computer cannot be installed over this one: uninstall first (back up first).

## If something goes wrong

Write down what you did, what you expected and what you saw, and the app's version and your phone model and Android version. **Do not send screenshots or text from
any screen that shows your health data, consent choices, recovery code or passphrase.** Send it to the person who gave you the build.
Testers who hold hardware use the device-run runbooks listed in `README.md`; this file is for people who just want to use the app.
