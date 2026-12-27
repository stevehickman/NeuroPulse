# Hiring the checking engineer

**Status:** Draft, 2026-12-27. Nothing is posted and nobody has been contacted. Not a controlled document.

**Scope:** The posting, the questions, and how to judge the answers, for the engineer who checks the EEG circuit. The safety reviewer is a second, separate person (§6).

## 1. Before you post

- **Post only §2.** It leaves out the project's name and how the design works. Keep it that way: public details can weaken a patent.
- **Send no design file until the confidentiality agreement is signed.** A lawyer should supply it. It should also say who owns the work.
- **Post when you can pay.** Purchases are on hold, and this is a purchase.

## 2. The posting (copy from here)

> **Electronics engineer to review a small battery-powered EEG amplifier (contract, remote)**
>
> We need an experienced engineer to check the circuit of a one-off EEG demonstrator before its board is laid out. It reads brain signals from the scalp and sends them to a laptop by radio. It gives no stimulation. It is a demonstrator, not a product for sale.
>
> The circuit is drawn, simulated and documented. **It was prepared with AI tools and no engineer has checked it yet.** We want you to look for what is wrong, not to confirm that it is right.
>
> **Part 1: design review, about 20 hours, before layout**
> - Read the full circuit diagram (KiCad, five pages) and run the electrical rules check
> - Check the battery supply, its fuse and its over-voltage cut-off, with a breadboard test of both
> - Check the converters (TI ADS1299 family), electrode inputs, grounding and expected noise
> - Check our table of electrical failures: is one missing, is a current wrong?
> - Give a written result for each point: pass, fail or not checked
>
> **Part 2: about 24 hours, later, and only if Part 1 goes well**
> - Check the finished board layout before it is made
> - Help judge the first noise measurements, and tell mains hum and movement from real signal
>
> **You need**
> - Low-noise analogue design for body signals: EEG, ECG or EMG
> - At least one circuit with electrodes on people that you took from drawing to working board
> - Working knowledge of IEC 60601-1 leakage and patient current limits
> - KiCad, or the ability to review KiCad files
> - A bench with a supply, a scope and a good meter
> - Clear written English
>
> **Helpful:** the ADS1299, wet electrodes, battery-powered wearables, Bluetooth boards, IEC 80601-2-26 (the EEG equipment standard).
>
> **Terms:** contract, by the hour, with a cap agreed for each part. A confidentiality agreement comes before any files.
>
> **To apply, send:** a short note on the most similar circuit you have worked on and what went wrong with it, your hourly rate, your hours for Part 1, and when you could start.

## 3. What it should cost

| | Low | Likely | High |
|---|---|---|---|
| Rate, an hour | $100 | $165 | $250 |
| Hours, both parts | 20 | 44 | 90 |
| **Total** | **$2,000** | **$7,260** | **$22,500** |

- **Source:** the budget's line H2-1 and its specialist rate ([outside-costs.md](../../purchasing/outside-costs.md) §4). The rates come from search extracts. **The hours are our guess**, and so is the 20 and 24 split. The applicants' own estimates are better evidence.
- **The breadboard tests are not in that line by name.** Ask for them to be quoted apart.
- **Do not name our figures first.** Ask for theirs.

## 4. Questions for candidates

You do not need to know electronics to use these. Read the question aloud, then compare the answer with the last two columns.

| No. | Ask | A good answer | A warning sign |
|---|---|---|---|
| 1 | Tell me about a circuit you built with electrodes on a person. What went wrong first? | A real story, with a cause and a fix | Nothing went wrong, or only simulations |
| 2 | How do you make sure a battery-powered EEG box cannot hurt the wearer? | Speaks of limiting current **after a part has failed**, and of what happens when a USB cable or charger is connected | "It is only a battery, so it is safe" |
| 3 | Which current limits would you use, and where do you read them? | Names IEC 60601-1, separates normal use from one failure, and direct from alternating current. Would check the standard itself | One number from memory, sure of it |
| 4 | We put large resistors in every electrode wire. What does that cost us? | More noise and more mains hum. Asks how large, and what the signal is for | Says it costs nothing, or that it is wrong without asking why |
| 5 | How would you tell brain signal from mains hum or a moving cable? | Joins the inputs together first, then a known test signal, then a person. Eyes open against eyes closed | "You can see it on the screen" |
| 6 | A battery cut-off works in simulation. What would make you doubt it? | Part spread, temperature, leakage below the threshold. Would build it and try it | Trusts the simulation |
| 7 | How would you review a design that an AI tool made? | Checks against the data sheets, not our summary. Expects errors that look convincing | Refuses to look, or would skim it because it was already checked |
| 8 | What would make you tell us not to build this? | Gives an actual reason, and would say it plainly | Avoids the question |
| 9 | What would you **not** be able to check? | Names something, such as skin materials, sealing or medical rules | "Nothing" |
| 10 | Do you have access to the current IEC 60601-1? | Yes, or says what a copy would cost | Has not needed it |
| 11 | What will I have in my hand at the end of Part 1? | A written list with pass, fail or not checked, and what to change | "I'll let you know if I see anything" |
| 12 | May I speak to someone you did similar work for? Do you carry professional liability insurance? | A name, and a clear yes or no | Will not say |

**The three that matter most are 2, 7 and 8.** A weak answer to number 2 rules a candidate out.

## 5. Choosing

1. **Shortlist three** from the written notes. Look for a real circuit and a real mistake.
2. **Talk for 30 minutes each,** with the questions above. Note the answers.
3. **Pay the best one for a two-hour trial** after the agreement is signed: the two supply and input pages of the diagram, with the question "what worries you?"
4. **Judge the trial by its reasons.** Send the notes to Claude to compare with the known open points in [engineer-brief.md](engineer-brief.md) §4. Do not give the candidate that list before the trial.
5. **Then agree Part 1,** with a cap on hours, and send the full brief.

**Where to look:** freelance sites with an EEG or biomedical filter, KiCad's and OpenBCI's communities, a university biomedical engineering department, and small medical-device design firms. A firm costs more but may offer insurance and a second reader.

## 6. The safety reviewer is someone else

- **This engineer does not decide whether a person may wear the kit.** An independent reviewer does, who had no part in the design. The checks are in [safety.md](safety.md) §7.
- **Ask the engineer not to recommend a close colleague.** The second person is there to disagree.
- **It is a separate hire.** The budget's rate for one is $150, $225 or $400 an hour.
