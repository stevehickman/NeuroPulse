# Finding and placing zone modules without sight

**For:** everyone who fits modules into a [NeurOne](../GLOSSARY.md#neurone) helmet: wearers, clinicians and their staff, researchers who prepare helmets for a
study, and maintenance workers who swap a module. It is written so that **no step needs vision**.

**Status:** DRAFT, written from the accessible-placement design on 2026-12-01 and awaiting review by the human-factors reviewer, who is [the principal](../GLOSSARY.md#the-principal) (CEO). It describes a design that is not all built.

**Read this first: what exists today.** This guide describes the placement method NeurOne is built around. Not all of it is built, and
no helmet hardware is committed yet. Each part below says which it is.

| Part | What it does | Status today |
|------|--------------|--------------|
| **Module inventory and placement check** | The helmet knows which module sits in which socket, and refuses to start a protocol whose required modules are not where it needs them | **Built and tested** |
| **Setup step "Zone Modules"** | The app lists the sockets, shows how many are filled, and says when a seated module could not be identified | **Built** (it reports; it does not yet speak you through a placement) |
| **Spoken, step-by-step placement in the app** | The app tells you where each module goes and tells you how to correct a mistake | **Designed, not built** |
| **Raised landmarks inside the helmet** | Ribs and ridges your fingers can find, so a spoken position can be located by touch | **Designed, not built** (not in tooling) |
| **Module type marks** | A raised figure on each module that says what type it is | **Designed, not built** (not in tooling) |
| **Raised placement card** | A raised-line map of the helmet in the box, for the standard module layouts | **Designed, not built** |

**The helmet's design changed on 2026-12-30, and this guide follows it.** Sockets: 31, where the earlier design had about 80. Each
module is held by its own catch: you press it in by hand, and a tool releases it. The clamps that held modules in groups are gone.
None of this is built. The app and its software still work with the earlier layout of about 80 sockets. The landmarks and the counts under
"Finding a socket by touch" were worked out for that layout and are to be redone for the new one. If Clinical
agrees, electrodes will sit in a soft net instead of in modules; this guide still describes them as modules.

Nothing in the designed parts is a safety function. **The only thing that stops a wrongly fitted helmet from running is the placement
check**, and that is built. The rest exists so that you can get it right without help.

## The idea in one paragraph

A helmet has 31 identical hexagonal sockets, and every module fits any socket. So there are two separate questions: **what is this
module** (a small, fixed set of types) and **which socket am I touching** (one of 31). The type is told to you by a mark on the
module. The position is told to you by the app, in words, using landmarks you can feel inside the helmet. Most protocols care about only
a few positions; everywhere else any module of the right kind is correct.

## What a protocol asks for

Each protocol carries a **required module map**: for every socket, either *any module* (called "don't care") or one or more allowed
types. In practice almost every socket is "any module". A typical [neurofeedback](../GLOSSARY.md#neurofeedback) build needs about nine electrode modules at named sites
and base modules everywhere else. So the job is **"fill every socket with a base module, then place these few specific ones"**, not
"check every socket".

If the map is not met, **the protocol does not start**, and the app says so. Nothing is delivered. A blocked start costs you time; it
is not a hazard.

## Step by step

1. **Fill the helmet with base modules.** Every socket that the protocol does not name takes a base module. Order does not matter.
2. **Take the placements the protocol names, one at a time.** The app gives the count ("place 3 of 9") and what type to pick up.
3. **Pick up the module and identify it by touch** (see "Telling modules apart" below).
4. **Find the socket from the spoken position** (see "Finding a socket by touch").
5. **Turn it the right way.** A module fits one way round: one corner is cut. A wrongly turned module does not seat; turn it until it goes in.
6. **Press it in by hand until its catch holds it**, then listen for the read-back. A module that has not caught is not seated.
7. **Act on the read-back.** The app reports what it found and says how to fix any mistake as a movement, such as "move it one
   socket toward the midline", never as a socket number.
8. **When the last placement is confirmed, start the protocol.** If the helmet still refuses, the app names what is missing.

**What you can do today:** steps 1, 5 and 6 and the check in step 8. The helmet reports each module it can identify, the app shows how many
sockets are filled, and the app says when a module is seated but cannot be identified (**re-seat it and wait for the app to confirm**).
Steps 2, 3, 4 and 7 are the designed parts above. Until they are built, get the target zones and sockets from whoever wrote the
protocol, and rely on the helmet's check to tell you whether you got it right.

## Telling modules apart (module type marks)

Each module carries a raised figure on its outward face, the face that does not touch the head or the socket. The figure is built up
one raised bar at a time, so you identify it by shape, not by counting small dots:

| What you feel | Module type |
|---------------|-------------|
| one straight bar | base light module ([T1-A](../GLOSSARY.md#t1-a-t1-b-t1-c-t2-d)) |
| two bars meeting at a corner | [EEG](../GLOSSARY.md#eeg) / electrode module (T1-B) |
| three bars forming an open "U" | 1064 nm smart light module (T1-C), on hold since 2026-12-30 and not offered for now |
| four bars forming a closed square | 1170 nm deep light module (Pro only); no longer a module since 2026-12-30, a separate applicator delivers it |

Two points that make this reliable. **The gap in the open "U" is always on the same side**, the side that lines up with the module's
orientation feature, so the difference between the "U" and the closed square is a single point check, not a trace of the whole outline.
**The figure is never a key**: it does not decide which socket a module can enter. Braille may also be present, but you never need to read it.

## Finding a socket by touch (raised landmarks)

Position is spoken in this order: **landmark, then band, then row, then side, then count.** For example: *"Find the midline spine and run
back to the two-bump ridge. One row in front of it, left side, third socket out from the midline. You should feel a dimple there."*

- **The midline spine.** A raised line down the centre of the helmet's inside, front to back. It is **dashed**: a raised rib in some rows
  and a gap in others. A gap means a socket sits on the midline in that row, so the spine runs **through** the socket you are touching;
  a rib means the midline falls between two sockets, so it runs **beside** it. This tells you which kind of row you are in, which is a check
  on any count you make.
- **Three cross ridges**, told apart by the number of bumps where each meets the spine: **one bump** is the front ridge (the boundary of the
  frontal band), **two bumps** is the **central ridge** (the central sulcus, over the top of the head), **three bumps** is the **rear
  ridge** (the parieto-occipital sulcus, toward the back). You never count more than **two rows** from the nearest ridge or rim.
- **Counting out from the midline.** At most **four sockets** from the midline, or four in from the edge of the lit area above the ears.
  Both routes should agree; if they do not, you have miscounted.
- **The site dimple.** One identical dimple, at each of the standard electrode sites (about nine), means "an electrode module goes here".
  So in the usual build the rule is: electrode modules where you feel a dimple, base modules everywhere else. The dimple marks the site
  only; the spoken position says which site it is.
- If the counts from the two routes do not agree, start again from the spine.

(Socket numbers are available in the app on request, but you should never need one. The lattice is provisional, so a number printed in a
document today may move.)

## The raised placement card

Each box includes a raised-line map of the helmet for **the standard module layouts only**. You trace it with a finger, then find the same
place inside the helmet. It cannot show a layout you made yourself or one delivered later; for those, use the app. It is a fallback for a
person with no second device, not a replacement for the app.

## Who needs what

**Wearers.** Place modules while the helmet is off your head; the confirmation sounds from the app, not from the helmet. If you
cannot do a step, ask a clinician or a maintenance worker; every step can be done by someone else, and no step needs vision.

**Clinicians and clinic staff.** You choose the protocol; the protocol carries its required map. Know which sockets your protocol names
and which module types they need. A refusal to start means the module map is not met, not that the helmet is faulty. For a patient who
cannot see, plan to do the placement with them, using the spoken wording above.

**Researchers.** A study's protocol should state the module type at every socket where the type changes what is delivered (for
example a 660/808 nm base module versus a 1064 nm [smart module](../GLOSSARY.md#smart-module)), so that every participant receives the same light. Record, in your
own study notes, the layout used. Do not rely on "any module" at such a socket.

**Maintenance workers.** After you swap or reseat a module: press it in until its catch holds it (one way round only), then confirm in the
app that it is **identified** and that the sockets-filled count is right. A module that will not seat is turned the wrong way; do not force it. If a module is
seated but still not identified after re-seating, treat it as faulty and follow your service tier's document (`README.md` lists them).

## If something goes wrong

| What you see or hear | What to do |
|----------------------|------------|
| "A module is seated but could not be identified" | Re-seat it, press it in until its catch holds it, wait for the app to confirm |
| The protocol will not start and names missing modules | Fit the named types at the named sockets; the app lists each shortfall |
| "No compatible module" at a socket | The module there is the wrong type for this protocol; swap it |
| The protocol is for another helmet version | Nothing was sent; use a protocol written for this helmet |
| A count never agrees between the two routes | Start again from the midline spine; if it still disagrees, ask for help |

## What this guide does not cover

Taking a module out (releasing its catch with the tool), cleaning the helmet, and the spoken read-back while the helmet is worn are
described in the maintenance and service documents. This guide is about placing a module correctly.
