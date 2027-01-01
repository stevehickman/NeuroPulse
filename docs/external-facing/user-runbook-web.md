# Running the NeurOne app on a browser

**Status:** DRAFT, working text for end users.

**Audience:** [warranty owners](../GLOSSARY.md#warranty-owner) and users of anyone opening the app in a web browser. Installing the app is `install-guide.md`; this is what to do after it is on a computer or phone.

**Where things stand.** The app is a **test build** that has not been signed by [NeurOne](../GLOSSARY.md#neurone) and has not been run on every device it is meant for.
Any step below written as "expected" is general knowledge about a browser, not something checked on a real one. If a step does not work as
written, that is useful news: tell the person who gave you the build, in words, and never send health data.

## Before you start

There is nothing to install: someone gives you the app's address.

- **To connect a hub you need** Chrome or Edge on a computer, or Chrome on Android, **and** an address that starts with **`https://`** (or
  `http://localhost` on the same computer). Safari, Firefox and every browser on an iPhone cannot talk to the hub, and the app says so; you
  can still look at the screens. On an `http://` address that is not localhost the browser refuses [Bluetooth](../GLOSSARY.md#bluetooth).
- **The browser keeps nothing.** If you reload or close the tab, you start again at the age gate. This is by design, and the page says so. To keep anything, make a backup file and restore it next time. There is no lock for your health data in the browser for the same reason.
- Two tabs of the app do not share anything.

## Using the app

1. **Age gate.** The app asks first. Failing it blocks the rest.
2. **Biometric release.** A screen says what NeurOne will never do. You can **decline**, and the app stays usable without it.
3. **Research consent.** Two screens. Nothing is switched on for you: choosing every research area is **not** [blanket consent](../GLOSSARY.md#blanket-consent),
   and you can say no to all of it. Withdrawing later stops only what you withdraw; withdrawing blanket consent stops all research.
4. **The five tabs:** Session, History, Consumables, Privacy and Settings.
5. **Connecting your hub** (needs a hub; the app works without one): Settings, device setup, **Connect Hub**. In the browser, connecting starts with a **button**, and the browser shows its own device list: pick your hub there. Cancelling the list changes nothing. After a drop the app reconnects by itself until you close the tab; after a reload you pick the hub again.
   If the app says **Pair your hub**, follow it. If your hub is switched off or out of reach, the app says so and reconnects when it
   is back.
6. **Programming the helmet to run on its own** (Autonomous): in device setup choose **Choose Protocol**, pick a stored protocol and
   upload it. The app tells you whether the hub stored it or refused it, and why. A protocol that breaks a safety limit is refused
   before anything is sent. The hub's own limits cannot be turned off from the app.
7. **Language.** The app follows the **browser's** language, not the computer's (Chrome: Settings → Languages). Eleven languages are provided; Arabic reads right to left.

No person should wear the helmet to try the app: the app is still a test build (see the status above), and this runbook is about the
software, not a treatment.

**If the hub will not connect.** Bluetooth switched off on the computer, or the browser's site setting for Bluetooth set to Block, are the usual causes; the app says which in plain words.

## Your data, your backup and your erase

Your health data stays only in this browser tab, and only until you close or reload it under your key. NeurOne cannot read it, and installing or using the app does not send it anywhere.
The data that describes the helmet itself is kept apart from yours, and goes to NeurOne only if the helmet's warranty owner has agreed.

- **Make a backup** (Settings, backup): choose **Make me a recovery code** or **Use my own passphrase**. **Write the code on paper.**
  Do not photograph it, type it into a chat or send it to anyone. Without it a backup cannot be opened, and nobody at NeurOne can
  recover it for you.
- **Download the backup**: the browser saves a file whose name is random. **This is the only way to keep anything.** To come back, open the app and choose **Restore from a backup**, pick the file and enter the code. Whether the file is itself sealed under your code or passphrase is not yet settled (`OI-PRIV-79`), so keep it where only you can read it, as you would any health record.
- **Restore** on a clean install: **Restore from a backup**, choose the file and enter the code. A wrong code is refused and changes nothing.
- **Erase:** **Erase this browser's data** clears what the page stored. Closing the tab removes the rest.

## Taking it off

Nothing was installed. Erase (above), then close the tab. To remove a hub's pairing, use the operating system's Bluetooth settings.

## If something goes wrong

Write down what you did, what you expected and what you saw, and the app's version and your browser and its version. **Do not send screenshots or text from
any screen that shows your health data, consent choices, recovery code or passphrase.** Send it to the person who gave you the build.
Testers who hold hardware use the device-run runbooks listed in `README.md`; this file is for people who just want to use the app.
