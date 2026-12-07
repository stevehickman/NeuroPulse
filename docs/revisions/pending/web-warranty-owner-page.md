date: 2026-12-07
## DHF
author: NeurOne Software Engineering
text: **{NP-NPPS-REF-001 from → to}: the web app gains a helmet-owner page that collects the owner's protocol and pulse-shape offering (`REQ-NPPS-45`, `OI-PRIV-20`).**
## NP-NPPS-REF-001
author: NeurOne Software Engineering
text: **§15, `REQ-NPPS-45`: the web app has one helmet-owner page for the owner's offering (protocol families and pulse shapes); the offering is not in a person's backup.**
## LOG
text: **{date} — `OI-PRIV-20` (part): the web app has a helmet-owner page (`REQ-NPPS-45`).** Built: a "Helmet owner" view in the web app's navigation, listing the protocol families with an offered switch (a family is archived, never deleted) and every pulse shape with an offered switch; the shape switch moved off the shape's own row so the owner's choice lives on the owner's page only. The page says what it holds and that helmet health reports, stealth mode and the pause limit are set from the phone app. Reused the existing `WARRANTY_OWNER_*` strings and added `WARRANTY_OWNER_WEB_NOTE` (English in all 11 locales). Not built, and still open under `OI-PRIV-20`: the owner's consents and helmet health reports (the web has no consent store, helmet registration or SHDR upload), the owner's backup, restore and transfer, and the page at registration. The web keeps its lists in the page's memory (`REQ-SW03-18` (b)), so the offering lasts until the page is closed. The page was not run in a browser.
