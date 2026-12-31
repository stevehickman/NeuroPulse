# NeurOne website (draft)

A first design for the public website. It is deliberately over-full, so that you can take things out rather than ask for them. Nothing here is a controlled document, and nothing here has been approved for publication.

## Look at it

```bash
scripts/build-npps-wasm.sh
```

```bash
bun website/build.ts && python3 -m http.server 8099 --directory website/dist
```

Then open <http://localhost:8099>. The first command builds the simulator's protocol parser. Without it the site still builds, but leaves the simulator out.

## Take something out

`site.json` lists every page and the sections on it, in order. Delete a line and rebuild. Navigation, the footer and any links to the removed part go with it. To hide one protocol, add it to `hiddenProtocols` with the reason.

**Review sections**, at the bottom right of the page, labels each section with its file name and what needs checking, and lets you remove sections in the browser to see how the site reads without them. It copies a list of what you removed. `bun website/build.ts --release` builds without it.

Some preview hosts refuse `.npps` files. `bun website/build.ts --preview` sends the same protocols to the simulator as one JSON file instead.

## Change something

| To change | Edit |
|---|---|
| Words on a page | `sections/<page>/<section>.html`. The comment at the top holds its title, background and review note |
| Home protocol descriptions | `data/home-protocols.json`. Settings come from `protocols/predefined/` at build time |
| Studies | `data/papers.json` |
| Techniques, glossary | `data/techniques.json`, `data/glossary.json` |
| Colours, type, layout | `assets/site.css`. Red marks what the helmet sends, blue what it reads |
| Pictures of the helmet | `tools/render-art.html`, drawn from the 31-socket, 45 mm hexagon design |
| Which protocols the simulator refuses | Run `node website/tools/check-sim-protocols.mjs` after the library or the limits change |

The build stops if copy quotes a price or a shielding figure, claims proof or a regulatory status, offers Home as upgradeable to Pro, names a condition outside a section marked `clinical: true`, repeats an element ID, or links to something that doesn't exist. It is a safety net, not a review.

## Before this goes live

- **Languages.** CLAUDE.md §17 wants user-facing text as keys in all eleven locales. This draft is English only and its text lives in the section and data files, so that it is easy to cut. Moving it to keys comes after the content is settled.
- **Counsel and Regulatory.** The whole site, and first of all the clinical protocol library, which lists condition names on the same site as a wellness product; the simulator's own protocol descriptions; and the draft list of who shouldn't use Home, which also needs a clinician.
- **Evidence.** Each paper was matched to its publisher record by DOI. The one-line findings were written from abstracts where the publisher shares one, and otherwise from the title and general knowledge of the paper. A scientist should check them all.
- **Missing content.** Team, press contact, security and accessibility contacts, privacy notice, terms, company details.
- **The sign-up form** is a mock-up and sends nothing.
- **The simulator** still shows the earlier layout of about 80 sockets, and says so on the page.

Fonts are Funnel Display and Funnel Sans (SIL Open Font License, `assets/fonts/OFL.txt`), served from the site itself. The pages make no request to any other company.
