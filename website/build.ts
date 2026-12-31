// Builds the website into website/dist/ (git-ignored).  Run from the repository root:  bun website/build.ts
//   --preview   for a host that refuses .npps files, such as a Claude preview page: the same protocol files travel as one JSON
//               file, and one small script added to the copy of the simulator hands them over
//   --release   leaves out review mode (the section labels, notes and Remove buttons)
// What it does: joins sections/<page>/<section>.html in the order site.json gives, turns protocols/predefined/*.npps into data
// for the protocol browser, copies the simulator beside the page unchanged, and checks links and wording. A section or page
// deleted from site.json takes its navigation entries and the links that point at it with it.
import { cpSync, existsSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';

const here = import.meta.dir, root = join(here, '..'), out = join(here, 'dist'), release = process.argv.includes('--release'), preview = process.argv.includes('--preview');
const read = (f: string) => readFileSync(join(here, f), 'utf8'), json = (f: string) => JSON.parse(read(f));
const esc = (s: string) => s.replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' })[c]!);
type Page = { id: string; title: string; sections: string[] };
const site = json('site.json') as { name: string; reviewMode: boolean; nav: string[]; action: string; pages: Page[]; footer: { title: string; pages: string[] }[]; hiddenProtocols: Record<string, string> };
const review = site.reviewMode && !release, problems: string[] = [];

// ── Sections ────────────────────────────────────────────────────────────────
const pages = new Map(site.pages.map(p => [p.id, p])), targets = new Set<string>(pages.keys());
for (const p of site.pages) for (const s of p.sections) targets.add(`${p.id}-${s}`);

/** A link to something that was removed becomes plain text; a link to a removed section falls back to its page. */
const links = (html: string) => html.replace(/<a ([^>]*?)href="#([a-z0-9-]+)"([^>]*)>([\s\S]*?)<\/a>/g, (all, before, id, after, text) => {
  if (targets.has(id)) return all;
  const page = id.split('-')[0];
  if (pages.has(page)) return `<a ${before}href="#${page}"${after}>${text}</a>`;
  return /class="btn/.test(before + after) ? '' : text;
}).replace(/<p[^>]*>\s*<\/p>/g, '');

// Wording the project has ruled out. "clinical: true" in a section's header allows condition names there, nothing else.
const never: [RegExp, string][] = [
  [/clinically proven|scientifically proven|guaranteed/i, 'claims proof'], [/upgrade (it |a home |your home )?to (neurone )?pro/i, 'presents Home as upgradeable to Pro'],
  [/\d\s?dB\b/, 'quotes a shielding figure'], [/[$€£]\s?\d/, 'quotes a price'], [/FDA[- ](approved|cleared|exempt)/i, 'claims a regulatory status'],
  [/(?<!User |System )Health Data Record/, 'names a record without saying whose'], [/\bHDR\b/, 'names a record without saying whose'],
];
const conditions = /alzheimer|dementia|depress|epilep|parkinson|\bADHD\b|\bPTSD\b|autis|schizo|stroke|migraine|insomnia|tinnitus|anxiety|fibromyalgia/i;
const lint = (where: string, text: string, clinical: boolean) => {
  for (const [re, why] of never) if (re.test(text)) problems.push(`${where}: ${why} (“${text.match(re)![0]}”)`);
  if (!clinical && conditions.test(text)) problems.push(`${where}: names a condition (“${text.match(conditions)![0]}”) outside a clinical section`);
};

const used = new Set<string>(), body = site.pages.map(p => `<main class="page" id="${p.id}" data-title="${esc(p.title)}"${p.id === 'home' ? '' : ' hidden'}>\n` + p.sections.map(s => {
  const file = `sections/${p.id}/${s}.html`; used.add(file);
  const raw = read(file), head = raw.match(/^<!--\n([\s\S]*?)\n-->\n/);
  if (!head) throw new Error(`${file}: no header comment`);
  const meta = Object.fromEntries(head[1].split('\n').map(l => { const i = l.indexOf(':'); return [l.slice(0, i), l.slice(i + 1).trim()]; }));
  const html = links(raw.slice(head[0].length));
  lint(file, html.replace(/<[^>]+>/g, ' '), meta.clinical === 'true');
  return `<section class="band ${meta.tone}" id="${p.id}-${s}"${review ? ` data-file="${file}" data-name="${esc(meta.title)}" data-note="${esc(meta.note ?? '')}"` : ''}>\n<div class="in">\n${html}</div>\n</section>`;
}).join('\n') + '\n</main>').join('\n');
for (const d of readdirSync(join(here, 'sections'))) for (const f of readdirSync(join(here, 'sections', d))) if (!used.has(`sections/${d}/${f}`)) console.log(`note: sections/${d}/${f} is not in site.json, so it is left out`);

// ── Protocols ───────────────────────────────────────────────────────────────
const lib = join(root, 'protocols/predefined'), manifest = JSON.parse(readFileSync(join(lib, 'manifest.json'), 'utf8')) as { protocols: string[] };
const own = json('data/home-protocols.json') as Record<string, [string, string, string]>, sim = json('data/sim-protocols.json') as { loads: string[]; refused: Record<string, string> };
const messages = JSON.parse(readFileSync(join(root, 'locales/en.json'), 'utf8')) as Record<string, string>;
const field = (s: string, k: string) => s.match(new RegExp(`^\\s*${k}:\\s*(.+?)\\s*(?:#.*)?$`, 'm'))?.[1].replace(/^"|"$/g, '');
const protocols = manifest.protocols.map(f => {
  const id = f.replace(/\.npps$/, ''), text = readFileSync(join(lib, f), 'utf8').replace(/^\s*#.*$/gm, ''), name = text.match(/^protocol "((?:[^"\\]|\\.)*)"/m)?.[1];
  if (!name) throw new Error(`${f}: no protocol name`);
  const blocks = [...text.matchAll(/^ {4}(\w+) \{\n([\s\S]*?)^ {4}\}/gm)].map(m => ({ type: m[1], settings: Object.fromEntries([...m[2].matchAll(/^\s+(\w+):\s*(.+?)\s*(?:#.*)?$/gm)].map(x => [x[1], x[2].replace(/"/g, '')])) }));
  if (!blocks.length) problems.push(`${f}: no blocks were read`);
  const home = own[id], refs = [...(text.match(/^ {4}references:\s*(\[[\s\S]*?\]\s*\])\s*$/m)?.[1] ?? '').matchAll(/\["((?:[^"\\]|\\.)*)"/g)].map(m => m[1].replace(/\\'/g, '’'));
  const dois = [...new Set(refs.join(' ').match(/10\.\d{4,}\/[^\s,;"\])]+/g) ?? [])];
  return { id, name: home?.[0] ?? name, goal: home?.[1], about: home?.[2], minutes: parseInt(field(text, 'duration') ?? '0'), blocks, dois, simulator: sim.loads.includes(id), refused: sim.refused[id] };
}).filter(p => !(p.id in site.hiddenProtocols));
for (const id of [...Object.keys(own), ...Object.keys(site.hiddenProtocols)]) if (!manifest.protocols.includes(`${id}.npps`)) problems.push(`no protocol named ${id} in protocols/predefined`);
for (const id of new Set(Object.values(sim.refused))) if (!messages[id]) problems.push(`data/sim-protocols.json is out of date: ${id}`);
for (const p of protocols) if (p.goal) lint(`data/home-protocols.json ${p.id}`, `${p.name} ${p.about}`, false);

const papers = json('data/papers.json') as { doi: string; technique: string; result: string }[], techniques = json('data/techniques.json') as Record<string, { does: string; feel: string; limit: string }>;
for (const [k, t] of Object.entries(techniques)) lint(`data/techniques.json ${k}`, `${t.does} ${t.feel} ${t.limit}`, false);
if (new Set(papers.map(p => p.doi)).size !== papers.length) problems.push('data/papers.json lists a paper twice');

// ── Page ────────────────────────────────────────────────────────────────────
const a = (id: string) => pages.has(id) ? `<a href="#${id}">${esc(pages.get(id)!.title)}</a>` : '';
const page = read('template.html')
  .replace('{{nav}}', site.nav.map(a).join('\n')).replace('{{action}}', pages.has(site.action) ? `<a class="btn" href="#${site.action}">${esc(pages.get(site.action)!.title)}</a>` : '')
  .replace('{{footer}}', site.footer.map(g => `<nav aria-label="${esc(g.title)}"><h2>${esc(g.title)}</h2>${g.pages.map(a).join('')}</nav>`).join('\n'))
  .replace('{{review}}', review ? '<script type="module" src="assets/review.js"></script>' : '').replace('{{body}}', () => body);
const ids = [...page.matchAll(/\sid="([^"]+)"/g)].map(m => m[1]);
for (const id of new Set(ids.filter((x, i) => ids.indexOf(x) !== i))) problems.push(`two elements have the id “${id}”`);
for (const m of page.matchAll(/href="#([^"]+)"/g)) if (!ids.includes(m[1])) problems.push(`a link points at #${m[1]}, which does not exist`);
if (/\{\{\w+\}\}/.test(page)) problems.push('template.html has a slot nothing filled');

if (problems.length) { console.error(problems.join('\n')); process.exit(1); }
rmSync(out, { recursive: true, force: true }); mkdirSync(join(out, 'data'), { recursive: true });
writeFileSync(join(out, 'index.html'), page);
cpSync(join(here, 'assets'), join(out, 'assets'), { recursive: true });
for (const f of ['papers', 'techniques', 'glossary']) cpSync(join(here, `data/${f}.json`), join(out, `data/${f}.json`));
writeFileSync(join(out, 'data/protocols.json'), JSON.stringify(protocols));
writeFileSync(join(out, 'data/sample.txt'), readFileSync(join(lib, '11-hrv-coherence-training.npps'), 'utf8').replace(/^ {4}(id|family_id|description|conditions|references|tags):.*\n/gm, '').replace(/\s*#.*$/gm, '').replace(/\n{3,}/g, '\n\n'));
// The simulator is copied, never edited. It reads the protocol library at ../protocols/predefined/.
if (existsSync(join(root, 'simulator/js/generated/neurone_npps.wasm'))) {
  cpSync(join(root, 'simulator'), join(out, 'simulator'), { recursive: true, filter: s => !/\/simulator\/(launcher|server|src)(\/|$)|\.(md|test\.mjs)$/.test(s) });
  renameSync(join(out, 'simulator/vendor/three/LICENSE'), join(out, 'simulator/vendor/three/LICENSE.txt'));
  if (preview) {
    const files = Object.fromEntries(readdirSync(lib).filter(f => f.endsWith('.npps')).map(f => [f, readFileSync(join(lib, f), 'utf8')]));
    mkdirSync(join(out, 'protocols/predefined'), { recursive: true });
    writeFileSync(join(out, 'protocols/predefined/library.json'), JSON.stringify(files));
    cpSync(join(lib, 'manifest.json'), join(out, 'protocols/predefined/manifest.json'));
    cpSync(join(here, 'tools/preview-library.js'), join(out, 'simulator/js/preview-library.js'));
    const f = join(out, 'simulator/index.html'), html = readFileSync(f, 'utf8'), at = html.indexOf('<link rel="stylesheet"');
    if (at < 0) throw new Error('simulator/index.html: no place found for the preview script');
    writeFileSync(f, html.slice(0, at) + '<script src="js/preview-library.js"></script>\n  ' + html.slice(at));
  } else cpSync(lib, join(out, 'protocols/predefined'), { recursive: true });
} else console.log('note: the simulator is left out. Build its parser first: scripts/build-npps-wasm.sh');
console.log(`website/dist: ${site.pages.length} pages, ${used.size} sections, ${protocols.length} protocols, ${papers.length} studies${review ? ', review mode on' : ''}`);
