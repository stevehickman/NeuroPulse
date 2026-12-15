# Running the NeurOne app on a Windows PC

**Status:** DRAFT, working text for end users.

**Audience:** [warranty owners](../GLOSSARY.md#warranty-owner) and users of a Windows 10 or 11 (64-bit) PC with [Bluetooth LE](../GLOSSARY.md#ble) for the hub. Installing the app is `install-guide.md`; this is what to do after it is on the PC.

**Where things stand.** The app is a **test build** that has not been signed by [NeurOne](../GLOSSARY.md#neurone) and has not been run on every device it is meant for.
Any step below written as "expected" is general knowledge about a Windows PC, not something checked on a real one. If a step does not work as
written, that is useful news: tell the person who gave you the build, in words, and never send health data.

## Before you start

- Install the app first (`install-guide.md`, Windows). SmartScreen is **expected** to say **Windows protected your PC**, because the installer is not signed:
  choose **More info → Run anyway**. A PC managed by an employer or school may refuse it; use a personal computer. These are the usual steps for any unsigned Windows installer and have not yet been checked on this one.
- A hub is not needed to open the app.

## First start

Open NeurOne from the Start menu. If Windows asks about [Bluetooth](../GLOSSARY.md#bluetooth) or firewall access, allow it for private networks; the hub link needs Bluetooth, not the network.

## Using the app

1. **Age gate.** The app asks first. Failing it blocks the rest.
2. **Biometric release.** A screen says what NeurOne will never do. You can **decline**, and the app stays usable without it.
3. **Research consent.** Two screens. Nothing is switched on for you: choosing every research area is **not** [blanket consent](../GLOSSARY.md#blanket-consent),
   and you can say no to all of it. Withdrawing later stops only what you withdraw; withdrawing blanket consent stops all research.
4. **The five tabs:** Session, History, Consumables, Privacy and Settings.
5. **Connecting your hub** (needs a hub; the app works without one): Settings, device setup, **Connect Hub**. The app remembers the last hub and offers it again after a restart. If Windows has not paired the hub, open **Settings → Bluetooth & devices** and pair it, then try again.
   If the app says **Pair your hub**, follow it. If your hub is switched off or out of reach, the app says so and reconnects when it
   is back.
6. **Programming the helmet to run on its own** (Autonomous): in device setup choose **Choose Protocol**, pick a stored protocol and
   upload it. The app tells you whether the hub stored it or refused it, and why. A protocol that breaks a safety limit is refused
   before anything is sent. The hub's own limits cannot be turned off from the app.
7. **Language.** The app follows the PC's display language (Settings → Time & language); restart the app after changing it. Eleven languages are provided; Arabic reads right to left.

No person should wear the helmet to try the app: the app is still a test build (see the status above), and this runbook is about the
software, not a treatment.

**Windows behaviours to know.**
- With **automatic backup** on, closing the window keeps the app running in the system tray so the backup carries on. **Quit NeurOne** from the tray menu to end it.
- The option **Start NeurOne when I sign in, so the backup keeps running** is in Settings and is off until you turn it on.
- A Windows PC has no fingerprint or face sign-in for the app's passphrase lock. If your build offers **Lock my health data**, it uses a passphrase and says
  so. It cannot be switched off once on. Test builds do not offer it.

## Your data, your backup and your erase

Your health data stays on this PC, in `%LOCALAPPDATA%\NeurOne` under your key. NeurOne cannot read it, and installing or using the app does not send it anywhere.
The data that describes the helmet itself is kept apart from yours, and goes to NeurOne only if the helmet's warranty owner has agreed.

- **Make a backup** (Settings, backup): choose **Make me a recovery code** or **Use my own passphrase**. **Write the code on paper.**
  Do not photograph it, type it into a chat or send it to anyone. Without it a backup cannot be opened, and nobody at NeurOne can
  recover it for you.
- The backup file is saved where you choose in the Windows save dialog, which you can cancel without changing anything. Its name is random and its date shows as 1 January 1970 on purpose; paths with spaces and accents are fine.
- **Automatic backup** can be switched on in the same place. If your data cannot be read at that moment, no backup is made and the app asks again.
- **Restore** on a clean install: **Restore from a backup**, choose the file and enter the code. A wrong code is refused and changes nothing.
- **Erase:** Settings, **Erase this computer's data**. It asks once and **cannot be undone**; afterwards the app starts like a new install.

## Taking it off

Erase first if you want your data gone (above). Then **Settings → Apps → NeurOne → Uninstall**. **`%LOCALAPPDATA%\NeurOne` stays unless you erased**, and the hub's pairing is separate: remove it in **Settings → Bluetooth & devices**.

## If something goes wrong

Write down what you did, what you expected and what you saw, and the app's version and your PC model and Windows version. **Do not send screenshots or text from
any screen that shows your health data, consent choices, recovery code or passphrase.** Send it to the person who gave you the build.
Testers who hold hardware use the device-run runbooks listed in `README.md`; this file is for people who just want to use the app.
