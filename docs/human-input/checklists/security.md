# Checklist: Security

**Who:** Security. No name is assigned in any file.

**Snapshot:** 2026-12-06, `main` at `27cb4ecd`, from each request's status line and the rulings recorded in it. Not a
controlled document; see [`../README.md`](../README.md). How the lists were built: [README.md](README.md).

**Tick a box** when the answer is recorded in the request and in its owning file (README rule 8), not when it is sent.

## Not yet answered (1)

- [ ] **`OI-UPG-08`**, scoping the factory step: [oi-upg-08-factory-step-scoping.md](../oi-upg-08-factory-step-scoping.md). *DRAFT, ready to send.*
  - **Asked of you:** with the principal, Manufacturing, Safety (the safety firmware) and Quality, the seven decisions. The file does not split them by owner; the ones closest to Security are Q1 (key custody and the signing service), Q2 (one public key or a short list in the image) and Q7 (whether the placeholder key may be replaced before a silicon run of the lock).

## Noted, not counted

- **`OI-PRIV-32`** (key) ([oi-priv-32-rpmb-key-source.md](../oi-priv-32-rpmb-key-source.md)): Security is named as needing to see it; the questions are the principal's.
