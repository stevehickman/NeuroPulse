#!/usr/bin/env bun
/**
 * sync-constants.ts — common/npps/constants.json → the constants every runtime reads.
 *
 * One source (OI-NPPS-CORE-01). A constant is UPPER_SNAKE_CASE and is spelled the same in every language, so
 * `PBM_DEEP_MAX_MW_CM2` is recognisably one thing on the web, in Kotlin and in Rust. The Rust core takes them at
 * build time (common/npps-core/build.rs) and has no output to go stale; the rest are written here:
 *
 *   - common/lib/constants.generated.ts                                          (web app, simulator bundle)
 *   - common/core/src/commonMain/kotlin/life/neurone/core/protocol/NppsConstants.generated.kt
 *   - common/npps-ffi/include/neurone_npps_status.h                              (the C ABI's return codes)
 *   - firmware/common/include/np_app_wire_constants.h                            (the hub firmware: GATT ids and sizes, and the
 *                                                                                constants marked `firmware`, such as the photic zone)
 *   - firmware/common/include/np_safety_mcu_constants.h                          (the firmware constants marked `safetyMcu` too,
 *                                                                                and only those: the one generated header the
 *                                                                                safety MCU, IEC 62304 Class C, compiles)
 *
 * and, from hardware/profiles/hw-v<N>.json (the hardware design constants of each helmet hardware version, which no
 * protocol states and the compiler looks up by the target helmet's version):
 *
 *   - common/lib/hardwareProfiles.generated.ts                                   (web app, simulator bundle)
 *   - firmware/common/include/np_hw_profiles.h                                   (the hub firmware: each version's electrode
 *                                                                                areas, which it declares to the safety MCU)
 *
 * A profile constant that a version-blind target must also read (an array size, a wire frame, a slider's maximum) is
 * named in constants.json with "fromProfile": true and no value; its value is taken from the profiles, and only while
 * every profile agrees on it (OI-HWPROF-01 (3)). The versions with a profile must be exactly those with a socket map,
 * hardware/np_socket_map_v<N>.json.
 *
 * It also writes the control bounds, from common/npps/bounds.json: every range the web and Compose apps apply
 * to a parameter, a clinician limit or a timing field, in one file (the principal, 2026-11-15):
 *
 *   - common/lib/bounds.generated.ts                                             (web app)
 *   - common/core/src/commonMain/kotlin/life/neurone/core/protocol/NppsBounds.generated.kt   (Compose, Android)
 *
 *   bun scripts/sync-constants.ts           # rewrite the outputs
 *   bun scripts/sync-constants.ts --check   # fail, writing nothing, if any is stale (CI)
 *   bun scripts/sync-constants.ts --self-test   # prove the profile rules refuse what they should, on fixture trees
 *   bun scripts/sync-constants.ts --root <dir> --check   # read and check another tree (the self-test's fixtures)
 *
 * The outputs are committed, as SocketLattice.generated.* are: Xcode, Gradle and MSBuild build from the tree. Edit the JSON,
 * never an output.
 */
import { readFileSync, writeFileSync, existsSync, readdirSync, mkdtempSync, mkdirSync, cpSync, rmSync } from 'node:fs';
import { join } from 'node:path';
import { tmpdir } from 'node:os';

/** Refuses any argument this script does not take (exit 2): an ignored flag is a silent wrong run (`--chek` would
 *  regenerate the outputs where a check was meant). A `valued` flag takes the next argument as its value; a `prefixed` one is `--name=<dir>`. */
function refuseUnknownArgs(flags: readonly string[], valued: readonly string[] = [], prefixed: readonly string[] = []): void {
  const args = process.argv.slice(2);
  for (let i = 0; i < args.length; i++) {
    const a = args[i]!;
    if (valued.includes(a)) { i++; continue; }
    if (flags.includes(a) || prefixed.some((p) => a.startsWith(p))) continue;
    const takes = [...flags, ...valued.map((v) => `${v} <value>`), ...prefixed.map((p) => `${p}<dir>`)];
    console.error(`unknown argument ${a}; this script takes ${takes.length ? takes.join(", ") : "no arguments"}`);
    process.exit(2);
  }
}
refuseUnknownArgs(["--check", "--self-test"], ["--root"]);

/** The value after `flag`, or undefined when `flag` is absent. A flag with no value, or followed by another flag, is a
 *  usage error (exit 2): a flag is never taken as a value, so `--root --check` cannot read a tree named `--check`. */
function flagValue(args: readonly string[], flag: string): string | undefined {
  const i = args.indexOf(flag);
  if (i < 0) return undefined;
  const v = args[i + 1];
  if (v === undefined || v.startsWith("-")) {
    console.error(`${flag} needs a value${v === undefined ? "" : `, not the flag ${v}`}`);
    process.exit(2);
  }
  return v;
}

const ROOT = flagValue(process.argv, '--root') ?? join(import.meta.dir, '..');
const SOURCE = 'common/npps/constants.json';

// ─── Self-test ─────────────────────────────────────────────────────────────────
//
// Each fixture is a copy of this tree's inputs with one change, run with --check. A clean copy gets as far as the
// outputs (which a fixture lacks, so it reports them stale); each broken one must stop at its rule, with its message.
if (import.meta.main && process.argv.includes('--self-test')) {
  const real = join(import.meta.dir, '..');
  const box = mkdtempSync(join(tmpdir(), 'sync-constants-'));
  type Edit = (root: string) => void;
  const json = (root: string, rel: string, change: (j: any) => void) => {
    const p = join(root, rel); const j = JSON.parse(readFileSync(p, 'utf8')); change(j); writeFileSync(p, JSON.stringify(j, null, 2));
  };
  const profileOf = (j: any, name: string) => j.constants.find((c: any) => c.name === name);
  const entryOf = (j: any, name: string) => j.groups.flatMap((g: any) => g.constants).find((c: any) => c.name === name);
  const fixture = (edit: Edit): string => {
    const root = mkdtempSync(join(box, 't-'));
    for (const rel of ['common/npps/constants.json', 'common/npps/bounds.json']) { mkdirSync(join(root, rel, '..'), { recursive: true }); cpSync(join(real, rel), join(root, rel)); }
    cpSync(join(real, 'hardware/profiles'), join(root, 'hardware/profiles'), { recursive: true });
    for (const n of readdirSync(join(real, 'hardware'))) if (/^np_socket_map_v\d+\.json$/.test(n)) writeFileSync(join(root, 'hardware', n), '{}');
    edit(root);
    return root;
  };
  /** A second version: version 1's profile and socket map copied as version 2, with `change` applied to the profile. */
  const v2 = (change: (j: any) => void = () => {}, socketMap = true): Edit => root => {
    const p = JSON.parse(readFileSync(join(root, 'hardware/profiles/hw-v1.json'), 'utf8'));
    p.hardwareVersion = 2; change(p);
    writeFileSync(join(root, 'hardware/profiles/hw-v2.json'), JSON.stringify(p, null, 2));
    if (socketMap) writeFileSync(join(root, 'hardware/np_socket_map_v2.json'), '{}');
  };
  const cases: Array<[string, Edit, string]> = [
    ['an unchanged copy passes every rule', () => {}, 'stale'],
    ['a second version that agrees passes every rule', v2(), 'stale'],
    ['a fromProfile constant two versions disagree on is refused', v2(p => { profileOf(p, 'CVNS_ELECTRODE_COUNT').value = 3; }), 'CVNS_ELECTRODE_COUNT differs between hardware versions'],
    ['a fromProfile entry that states a value is refused', r => json(r, SOURCE, j => { entryOf(j, 'CVNS_ELECTRODE_COUNT').value = 2; }), 'a fromProfile entry states no value'],
    ['a fromProfile entry no profile defines is refused', r => json(r, SOURCE, j => { entryOf(j, 'CVNS_ELECTRODE_COUNT').name = 'CVNS_PAD_COUNT'; }), 'no profile in hardware/profiles defines it'],
    ['a profile constant given a value in constants.json is refused', r => json(r, SOURCE, j => { const c = entryOf(j, 'CVNS_ELECTRODE_COUNT'); delete c.fromProfile; c.value = 2; }), 'both a profile constant and a value'],
    ['a profile with no socket map is refused', v2(() => {}, false), 'are not those with a socket map'],
    ['a socket map with no profile is refused', r => writeFileSync(join(r, 'hardware/np_socket_map_v3.json'), '{}'), 'are not those with a socket map'],
    // A site list: its code is a place in the list, so two versions that order it differently are two wires.
    ['a site list two versions disagree on is refused', v2(p => { profileOf(p, 'TES_SITES').value.reverse(); }), 'TES_SITES differs between hardware versions'],
    ['a site list naming one label twice, in any case, is refused', r => json(r, 'hardware/profiles/hw-v1.json', j => { profileOf(j, 'TES_SITES').value.push(['FZ']); }), 'TES_SITES names FZ twice'],
    ['a site list entry with no name is refused', r => json(r, 'hardware/profiles/hw-v1.json', j => { profileOf(j, 'TES_SITES').value.push([]); }), "TES_SITES has an entry that is not a list of a site's names"],
    // The safety MCU's header holds firmware constants only: one marked safetyMcu and not firmware would have no C name.
    ['a safetyMcu constant not marked firmware is refused', r => json(r, SOURCE, j => { delete entryOf(j, 'TDCS_MAX_SESSION_CHARGE_DENSITY_MC_CM2').firmware; }), 'mark it firmware too'],
  ];
  const failures: string[] = [];
  for (const [label, edit, needle] of cases) {
    const run = Bun.spawnSync(['bun', import.meta.path, '--root', fixture(edit), '--check']);
    const out = run.stderr.toString() + run.stdout.toString();
    const ruleFired = /differs between|states no value|no profile in|both a profile constant|not those with a socket map|names .* twice|not a list of a site|mark it firmware too/.test(out);
    const ok = out.includes(needle) && (needle !== 'stale' || !ruleFired);
    if (!ok) failures.push(`${label}: expected "${needle}", got: ${out.trim().split('\n')[0]}`);
  }
  rmSync(box, { recursive: true, force: true });
  if (failures.length) { console.error(`sync-constants self-test FAIL\n  ${failures.join('\n  ')}`); process.exit(1); }
  console.log(`sync-constants self-test PASS (${cases.length} fixtures)`);
  process.exit(0);
}

type Target = 'ts' | 'kotlin' | 'c' | 'rust';
interface Constant { name: string; value: number | string | SiteList; fromProfile?: boolean; int?: boolean; hex?: number; types?: Partial<Record<Target, string>>; cName?: string; firmware?: boolean; safetyMcu?: boolean; hub?: boolean; required?: boolean; note?: string }
interface Group { name: string; rust?: string; cPrefix?: string; uuidBase?: string; hexWidth?: number; firmwareHeader?: boolean; targets: Target[]; intTypes?: Partial<Record<Target, string>>; note?: string; constants: Constant[] }
const groups = (JSON.parse(readFileSync(join(ROOT, SOURCE), 'utf8')) as { groups: Group[] }).groups;

const UPPER_SNAKE = /^[A-Z][A-Z0-9]*(_[A-Z0-9]+)*$/;

// ─── Hardware profiles ─────────────────────────────────────────────────────────
//
// One file per helmet hardware version. Every profile defines the same constants in the same order, so a new version
// cannot leave one out; common/npps-core/build.rs holds the Rust side to the same rule.
const PROFILE_DIR = 'hardware/profiles';
/** A site list (TES_SITES): one entry per site, each the site's names, the first the one the record uses. A site's code is its
 *  place in the list, so a list is checked here as the wire needs it: at least one site and at most 255 (a code is one byte),
 *  each with at least one name, and no name twice whatever its case (the compiler matches a label to a site without regard to
 *  case, so two names that differ only in case would be one label for two sites). common/npps-core/build.rs checks the same. */
type SiteList = string[][];
interface ProfileConstant { name: string; value: number | SiteList; part?: string; modalities?: string[]; note?: string }
const isSiteList = (v: unknown): v is SiteList => Array.isArray(v);
function siteListProblem(v: unknown): string | null {
  if (!Array.isArray(v) || v.length < 1 || v.length > 255) return 'must list 1 to 255 sites';
  const seen = new Set<string>();
  for (const site of v) {
    if (!Array.isArray(site) || site.length < 1) return 'has an entry that is not a list of a site\'s names';
    for (const n of site) {
      if (typeof n !== 'string' || n.trim() === '' || n.trim() !== n) return `has an empty, padded or non-string name ${JSON.stringify(n)}`;
      if (seen.has(n.toUpperCase())) return `names ${n} twice`;
      seen.add(n.toUpperCase());
    }
  }
  return null;
}
interface Profile { hardwareVersion: number; status?: string; constants: ProfileConstant[] }
const profiles: Profile[] = readdirSync(join(ROOT, PROFILE_DIR)).filter(n => n.endsWith('.json')).sort().map(n => {
  const p = JSON.parse(readFileSync(join(ROOT, PROFILE_DIR, n), 'utf8')) as Profile;
  const v = p.hardwareVersion;
  if (!Number.isInteger(v) || v < 1 || v > 15) fail(`${PROFILE_DIR}/${n}: hardwareVersion ${v} is not 1 to 15 (SWR-HV-08)`);
  if (n !== `hw-v${v}.json`) fail(`${PROFILE_DIR}/${n}: a profile is named for its version (hw-v${v}.json)`);
  for (const c of p.constants) {
    if (!UPPER_SNAKE.test(c.name)) fail(`${n}: ${c.name} is not UPPER_SNAKE_CASE`);
    if (isSiteList(c.value)) {
      const problem = siteListProblem(c.value);
      if (problem) fail(`${n}: ${c.name} ${problem}`);
      continue;
    }
    if (typeof c.value !== 'number' || !Number.isFinite(c.value) || c.value <= 0) fail(`${n}: ${c.name} must be a positive number or a site list`);
  }
  return p;
}).sort((a, b) => a.hardwareVersion - b.hardwareVersion);
if (!profiles.length) fail(`${PROFILE_DIR} holds no profile`);
{
  const names = profiles[0].constants.map(c => c.name).join(',');
  for (const p of profiles) {
    if (p.constants.map(c => c.name).join(',') !== names) fail(`hw-v${p.hardwareVersion}.json: every profile defines the same constants, in the same order, as hw-v${profiles[0].hardwareVersion}.json`);
    p.constants.forEach((c, i) => {
      if (isSiteList(c.value) !== isSiteList(profiles[0].constants[i].value)) fail(`hw-v${p.hardwareVersion}.json: ${c.name} is a site list in one profile and a number in another`);
    });
  }
  for (let i = 1; i < profiles.length; i++) if (profiles[i].hardwareVersion === profiles[i - 1].hardwareVersion) fail(`hardware version ${profiles[i].hardwareVersion} has two profiles`);
  // A hardware design constant lives in the profile only. A target that cannot ask which version it is for (an array
  // size, a wire frame, a slider's maximum, a Kotlin decoder) reads it through a `fromProfile` entry in constants.json,
  // which names it and states no value: the value is filled in here, and only while every profile agrees on it, because
  // one value cannot speak for two versions that differ (OI-HWPROF-01 (3)). build.rs applies the same rule.
  const profileNames = new Set(profiles[0].constants.map(c => c.name));
  for (const g of groups) for (const c of g.constants) {
    if (!c.fromProfile) {
      if (profileNames.has(c.name)) fail(`${c.name} is both a profile constant and a value in ${SOURCE}: a hardware design constant lives in the profile only (name it there with "fromProfile": true and no value)`);
      continue;
    }
    if ((c as { value?: unknown }).value !== undefined) fail(`${g.name}.${c.name}: a fromProfile entry states no value; the profiles do`);
    if (!profileNames.has(c.name)) fail(`${g.name}.${c.name}: fromProfile, but no profile in ${PROFILE_DIR} defines it`);
    const values = profiles.map(p => p.constants.find(k => k.name === c.name)!.value);
    if (new Set(values.map(v => JSON.stringify(v))).size > 1) {
      fail(`${c.name} differs between hardware versions (${profiles.map((p, i) => `v${p.hardwareVersion}: ${values[i]}`).join(', ')}), but ${SOURCE} gives its ${g.targets.join(', ')} targets one value. Make the code that reads it take the helmet's version first, then drop the fromProfile entry.`);
    }
    c.value = values[0];
  }
}

// Every version with a profile has a socket map, and every socket map a profile: hardware/np_socket_map_v<N>.json is
// version N's socket geometry (the principal, 2026-11-02), and a helmet needs both to run (np_layout_admit,
// np_chan_decl_admit). One set of versions, so a version cannot gain one without the other (OI-HWPROF-01 (3)).
{
  const maps = readdirSync(join(ROOT, 'hardware')).map(n => /^np_socket_map_v(\d+)\.json$/.exec(n)).filter(m => m).map(m => Number(m![1])).sort((a, b) => a - b);
  const withProfile = profiles.map(p => p.hardwareVersion);
  if (maps.join(',') !== withProfile.join(',')) {
    fail(`the hardware versions with a profile (${withProfile.join(', ') || 'none'}, ${PROFILE_DIR}/hw-v<N>.json) are not those with a socket map (${maps.join(', ') || 'none'}, hardware/np_socket_map_v<N>.json): add the missing file`);
  }
}



{
  const seen = new Map<string, string>();
  for (const g of groups) for (const c of g.constants) {
    if (!UPPER_SNAKE.test(c.name)) fail(`${g.name}.${c.name} is not UPPER_SNAKE_CASE`);
    const prior = seen.get(c.name);
    if (prior) fail(`${c.name} is in both ${prior} and ${g.name}: one name, one meaning`);
    seen.set(c.name, g.name);
    if (c.int && !Number.isInteger(c.value)) fail(`${g.name}.${c.name} is marked int and is ${c.value}`);
    // `firmware` sends one constant of a group the firmware does not otherwise read into np_app_wire_constants.h, so
    // the hub has no hand-written copy to drift (OI-FWHUB-38). The firmware compares it as an unsigned whole number.
    if (c.firmware) {
      if (g.targets.includes('c')) fail(`${g.name}.${c.name}: firmware is for a constant whose group has no c target`);
      if (!c.cName || !UPPER_SNAKE.test(c.cName)) fail(`${g.name}.${c.name}: a firmware constant names its C macro in an UPPER_SNAKE_CASE cName`);
      if (typeof c.value !== 'number' || !Number.isInteger(c.value) || c.value < 0) fail(`${g.name}.${c.name}: a firmware constant is a non-negative whole number, and is ${c.value}`);
    }
    // `safetyMcu` puts a firmware constant in np_safety_mcu_constants.h instead: the one generated header the safety MCU
    // (IEC 62304 Class C) compiles, which holds what that build reads and nothing else, so a change to any other constant
    // changes nothing it compiles (the principal, 2026-12-12).
    if (c.safetyMcu && !c.firmware) fail(`${g.name}.${c.name}: safetyMcu names the header of a firmware constant; mark it firmware too`);
  }
}

function fail(msg: string): never {
  console.error(`sync-constants: ${msg}`);
  process.exit(1);
}

/** A numeric literal every target accepts: a whole-number Double keeps its `.0`. A site list is TypeScript's nested array
 *  literal; Kotlin writes its own (kotlinLiteral). */
function literal(c: Constant, g?: Group): string {
  if (typeof c.value === 'string' || isSiteList(c.value)) return JSON.stringify(c.value);
  const width = c.hex ?? g?.hexWidth;
  if (c.int && width) return `0x${(c.value as number).toString(16).toUpperCase().padStart(width, '0')}`;
  if (c.int) return String(c.value);
  return Number.isInteger(c.value) ? `${c.value}.0` : String(c.value);
}

/** The language's type for a constant: its whole numbers default to the usual integer, the rest to a double. */
function type(g: Group, target: Target, c: Constant): string {
  const defaults: Partial<Record<Target, [string, string]>> = { kotlin: ['Int', 'Double'] };
  if (typeof c.value === 'string') return { kotlin: 'String' }[target as 'kotlin'];
  if (isSiteList(c.value)) return { kotlin: 'List<List<String>>' }[target as 'kotlin'];
  const [whole, fraction] = defaults[target]!;
  return c.int ? (c.types?.[target] ?? g.intTypes?.[target] ?? whole) : fraction;
}

/** Wrap prose to a width, keeping the author's own line breaks. */
function wrap(text: string, width: number): string[] {
  const out: string[] = [];
  for (const para of text.split('\n')) {
    let line = '';
    for (const word of para.split(/\s+/).filter(Boolean)) {
      if (line && line.length + 1 + word.length > width) { out.push(line); line = word; }
      else line = line ? `${line} ${word}` : word;
    }
    out.push(line);
  }
  return out;
}

const BANNER = `GENERATED by scripts/sync-constants.ts from ${SOURCE}. DO NOT EDIT: change the JSON and re-run it.`;
const forTarget = (t: Target) => groups.filter(g => g.targets.includes(t));
const comment = (text: string | undefined, prefix: string, indent: string, width: number) =>
  text ? wrap(text, width).map(l => `${indent}${prefix} ${l}`).join('\n') + '\n' : '';

/** The 128-bit UUID of a 16-bit id: the base with its second group replaced (4E455550-XXXX-1000-8000-00805F9B34FB). */
function uuidOf(g: Group, c: Constant): string {
  const [first, , ...rest] = g.uuidBase!.split('-');
  return [first, (c.value as number).toString(16).toUpperCase().padStart(4, '0'), ...rest].join('-');
}

/** A group with a `uuidBase` also gets its UUID strings, in a sibling container (GattIds -> GattUuidStrings). The web strings are
 *  lower case, as Web Bluetooth requires; the others keep the base's case, which their UUID parsers ignore. */
function uuidTable(g: Group, target: 'ts' | 'kotlin'): string {
  if (!g.uuidBase) return '';
  const name = g.name.replace(/Ids$/, 'UuidStrings');
  const slashes = '//';
  const rows = g.constants.map(c => {
    const uuid = target === 'ts' ? uuidOf(g, c).toLowerCase() : uuidOf(g, c);
    const indent = target === 'ts' ? '  ' : '    ';
    const decl = {
      ts: `${c.name}: "${uuid}",`,
      kotlin: `const val ${c.name}: String = "${uuid}"`,
    }[target];
    return `${comment(c.note, slashes, indent, 100)}${indent}${decl}`;
  }).join('\n');
  const intro = `\n${slashes} The 128-bit UUID of each id above: ${g.uuidBase} with its second group replaced.\n`;
  const open = {
    ts: `export const ${name} = {`,
    kotlin: `object ${name} {`,
  }[target];
  // The characteristics an app must find: one list, built from the names above, for the apps that read it.
  const required = g.constants.filter(c => c.required).map(c => c.name);
  const list = { kotlin: `\n    val REQUIRED_IDS: List<String> = listOf(\n${required.map(n => `        ${n},`).join('\n')}\n    )` }[target as 'kotlin'] ?? '';
  return `${intro}${open}\n${rows}${required.length ? list : ''}\n${target === 'ts' ? '} as const;' : '}'}\n`;
}

function ts(): string {
  const body = forTarget('ts').map(g => {
    const rows = g.constants.map(c => `${comment(c.note, '//', '  ', 110)}  ${c.name}: ${literal(c, g)},`).join('\n');
    return `${comment(g.note, '//', '', 118)}export const ${g.name} = {\n${rows}\n} as const;\n${uuidTable(g, 'ts')}`;
  }).join('\n');
  return `// ${BANNER}\n\n${body}`;
}

function kotlin(): string {
  const body = forTarget('kotlin').map(g => {
    // A site list is not a compile-time constant in Kotlin, so it is a `val` of nested lists.
    const kotlinLiteral = (c: Constant) => isSiteList(c.value)
      ? `listOf(${c.value.map(site => `listOf(${site.map(n => JSON.stringify(n)).join(', ')})`).join(', ')})` : literal(c, g);
    const rows = g.constants.map(c => `${comment(c.note, '//', '    ', 100)}    ${isSiteList(c.value) ? 'val' : 'const val'} ${c.name}: ${type(g, 'kotlin', c)} = ${kotlinLiteral(c)}`).join('\n');
    return `${comment(g.note, '//', '', 118)}object ${g.name} {\n${rows}\n}\n${uuidTable(g, 'kotlin')}`;
  }).join('\n');
  return `package life.neurone.core.protocol\n\n// ${BANNER}\n\n${body}`;
}

// A C block comment: an opener, one ` * ` line per wrapped line of text, then a closer. Empty when there is no text.
function cComment(text: string | undefined): string {
  if (!text) return '';
  return `/*\n${wrap(text, 100).map(l => ` * ${l}`).join('\n')}\n */\n`;
}

/** C has no namespaces, so a macro carries its group's prefix. */
function c(): string {
  const body = forTarget('c').filter(g => !g.uuidBase && !g.firmwareHeader).map(g =>
    g.constants.map(k => `${cComment(k.note)}#define ${g.cPrefix ?? ''}${k.name} ${literal(k)}\n`).join('')
  ).join('\n');
  return `/* ${BANNER} */\n#ifndef NEURONE_NPPS_STATUS_H\n#define NEURONE_NPPS_STATUS_H\n\n${body}\n#endif /* NEURONE_NPPS_STATUS_H */\n`;
}

/** The hub firmware's view of the constants it shares with the apps: GATT ids, the characteristics marked `hub`, and the base UUID in the order the ATT wire uses (least-
 *  significant byte first), so the firmware writes neither; and the single constants marked `firmware` from groups C does not otherwise get (the goggles'
 *  photic refusal zone, OI-FWHUB-38), as unsigned whole numbers. */
function cGatt(): string {
  const g = groups.find(x => x.uuidBase && x.targets.includes('c'))!;
  const bytes = g.uuidBase!.replace(/-/g, '').match(/../g)!.reverse().map(b => `0x${b}u`);
  const ids = g.constants.filter(k => k.hub).map(k => `${cComment(k.note)}#define ${g.cPrefix}${k.name} ${literal(k, g)}u\n`).join('');
  const sizes = forTarget('c').filter(x => x.firmwareHeader).map(x => x.constants.map(k => `${cComment(k.note)}#define ${k.cName ?? `${x.cPrefix}${k.name}`} ${literal(k, x)}U\n`).join('')).join('');
  const single = groups.filter(x => !x.targets.includes('c')).flatMap(x => x.constants.filter(k => k.firmware && !k.safetyMcu))
    .map(k => `${cComment(`${k.name} in ${SOURCE}: ${k.note ?? ''}`)}#define ${k.cName} ${k.value}U\n`).join('');
  const base = `${cComment(`${g.uuidBase}, least-significant byte first. The id of a characteristic replaces the two bytes at NP_GATT_UUID_ID_OFFSET.`)}#define NP_GATT_UUID_BASE_INIT { ${bytes.join(', ')} }\n#define NP_GATT_UUID_ID_OFFSET 10\n`;
  return `/* ${BANNER} */\n#ifndef NP_APP_WIRE_CONSTANTS_H\n#define NP_APP_WIRE_CONSTANTS_H\n\n${base}\n${ids}\n${sizes}${single ? `\n${single}` : ''}\n#endif /* NP_APP_WIRE_CONSTANTS_H */\n`;
}

/** The firmware constants marked `safetyMcu`, and nothing else. The safety MCU (IEC 62304 Class C) compiles this header,
 *  so a change to any other constant changes nothing its build reads; the main processor includes it where it holds a
 *  figure the safety MCU also holds, so the two processors compile one number. A macro's comment names its constant and
 *  copies no note, so rewording a note is not a change to the Class C build either. */
function cSafety(): string {
  const defs = groups.filter(x => !x.targets.includes('c')).flatMap(x => x.constants.filter(k => k.firmware && k.safetyMcu))
    .map(k => `/* ${k.name} in ${SOURCE}. */\n#define ${k.cName} ${k.value}U\n`).join('');
  const intro = cComment(`The constants ${SOURCE} marks safetyMcu, and only those. The safety MCU (IEC 62304 Class C) compiles this header, so a change to any other constant changes nothing its build reads, and the main processor includes it where it holds a figure the safety MCU also holds. The notes are in the JSON and are not copied here.`);
  return `/* ${BANNER} */\n#ifndef NP_SAFETY_MCU_CONSTANTS_H\n#define NP_SAFETY_MCU_CONSTANTS_H\n\n${intro}\n${defs}\n#endif /* NP_SAFETY_MCU_CONSTANTS_H */\n`;
}

// ─── Control bounds (common/npps/bounds.json) ────────────────────────────────

const BOUNDS_SOURCE = 'common/npps/bounds.json';
const BASES = ['natural', 'hardware', 'practical', 'safety', 'unestablished'] as const;
interface RawEdge { value?: number; ref?: string; basis: string; source: string }
interface RawBound { id: string; min?: RawEdge; max?: RawEdge; step: number; unbounded?: string }
interface Edge { value: number; ref?: string; basis: string; source: string }
interface Bound { id: string; min?: Edge; max?: Edge; step: number; unbounded?: string }

/** The namespace of an id, as the name every language gives it. `protocol` is `ProtocolFields` because `Protocol` is a Swift keyword. */
const NAMESPACES: Record<string, { display: string; depth: number; ts: string }> = {
  interval: { display: 'Interval', depth: 2, ts: 'INTERVAL_BOUNDS' },
  param: { display: 'Param', depth: 3, ts: 'PARAM_BOUNDS' },
  protocol: { display: 'ProtocolFields', depth: 2, ts: 'PROTOCOL_BOUNDS' },
  limit: { display: 'Limit', depth: 3, ts: 'LIMIT_BOUNDS' },
};

const constantValue = new Map<string, number>();
for (const g of groups) for (const k of g.constants) if (typeof k.value === 'number') constantValue.set(k.name, k.value);

function readBounds(): Bound[] {
  const raw = (JSON.parse(readFileSync(join(ROOT, BOUNDS_SOURCE), 'utf8')) as { bounds: RawBound[] }).bounds;
  const seen = new Set<string>();
  const resolve = (id: string, side: string, e: RawEdge | undefined): Edge | undefined => {
    if (e === undefined) return undefined;
    if (!(BASES as readonly string[]).includes(e.basis)) fail(`${id}.${side}: basis "${e.basis}" is not one of ${BASES.join(', ')}`);
    if (!e.source || !e.source.trim()) fail(`${id}.${side}: an edge states its source`);
    if ((e.value === undefined) === (e.ref === undefined)) fail(`${id}.${side}: an edge has exactly one of value and ref`);
    if (e.ref !== undefined) {
      const v = constantValue.get(e.ref);
      if (v === undefined) fail(`${id}.${side}: ref ${e.ref} is not a numeric constant in ${SOURCE}`);
      return { value: v, ref: e.ref, basis: e.basis, source: e.source };
    }
    if (!Number.isFinite(e.value)) fail(`${id}.${side}: value is not a finite number`);
    return { value: e.value as number, basis: e.basis, source: e.source };
  };
  return raw.map(b => {
    if (seen.has(b.id)) fail(`${BOUNDS_SOURCE}: ${b.id} is listed twice`);
    seen.add(b.id);
    const parts = b.id.split('.');
    const ns = NAMESPACES[parts[0]];
    if (!ns || parts.length !== ns.depth) fail(`${BOUNDS_SOURCE}: ${b.id} is not <namespace>.${ns && ns.depth === 3 ? '<group>.' : ''}<field> in interval, param, protocol or limit`);
    if (parts.some(x => !/^[a-z][A-Za-z0-9]*$/.test(x))) fail(`${BOUNDS_SOURCE}: ${b.id} has a segment that is not a camelCase identifier`);
    if (!(b.step > 0)) fail(`${b.id}: step must be above 0`);
    const min = resolve(b.id, 'min', b.min);
    const max = resolve(b.id, 'max', b.max);
    if (min && max && !(min.value < max.value)) fail(`${b.id}: min ${min.value} is not below max ${max.value}`);
    if ((!min || !max) && !(b.unbounded && b.unbounded.trim())) fail(`${b.id}: a side left open says why in "unbounded"`);
    return { id: b.id, min, max, step: b.step, unbounded: b.unbounded };
  });
}

const BOUNDS = readBounds();
const upperFirst = (x: string) => x[0].toUpperCase() + x.slice(1);
const num = (v: number) => (Number.isInteger(v) ? `${v}.0` : String(v));
const kt = (text: string) => JSON.stringify(text).replace(/\$/g, '\\$');

/** The bounds of one namespace as a tree: group -> field -> bound for a three-part id, field -> bound for a two-part one. */
function tree(ns: string): Array<{ group?: string; fields: Bound[] }> {
  const rows = BOUNDS.filter(b => b.id.startsWith(`${ns}.`));
  if (NAMESPACES[ns].depth === 2) return [{ fields: rows }];
  const groups: Array<{ group?: string; fields: Bound[] }> = [];
  for (const b of rows) {
    const group = b.id.split('.')[1];
    let g = groups.find(x => x.group === group);
    if (!g) { g = { group, fields: [] }; groups.push(g); }
    g.fields.push(b);
  }
  return groups;
}
const fieldOf = (b: Bound) => b.id.split('.').pop()!;

function boundsTs(): string {
  const edge = (e: Edge | undefined, key: string, indent: string) =>
    e ? `${indent}${key}: { value: ${e.value}${e.ref ? ` /* ${e.ref} */` : ''}, basis: '${e.basis}', source: ${JSON.stringify(e.source)} },\n` : '';
  const one = (b: Bound, indent: string) =>
    `${indent}${fieldOf(b)}: {\n${edge(b.min, 'min', indent + '  ')}${edge(b.max, 'max', indent + '  ')}${indent}  step: ${b.step},\n${b.unbounded ? `${indent}  unbounded: ${JSON.stringify(b.unbounded)},\n` : ''}${indent}},\n`;
  const body = Object.keys(NAMESPACES).map(ns => {
    const t = tree(ns);
    const rows = NAMESPACES[ns].depth === 2
      ? t[0].fields.map(b => one(b, '  ')).join('')
      : t.map(g => `  ${g.group}: {\n${g.fields.map(b => one(b, '    ')).join('')}  },\n`).join('');
    const shape = NAMESPACES[ns].depth === 2 ? 'NPBound' : 'Record<string, NPBound>';
    return `export const ${NAMESPACES[ns].ts} = {\n${rows}} as const satisfies Record<string, ${shape}>;\n`;
  }).join('\n');
  return `// ${BOUNDS_BANNER}

export type NPBoundBasis = 'natural' | 'hardware' | 'practical' | 'safety' | 'unestablished';

export interface NPBoundEdge {
  readonly value: number;
  readonly basis: NPBoundBasis;
  /** Where the figure comes from, or why it is carried without one. */
  readonly source: string;
}

export interface NPBound {
  readonly min?: NPBoundEdge;
  readonly max?: NPBoundEdge;
  /** The smallest change a person can make with the control, in the control's own unit. */
  readonly step: number;
  /** For a side left open on purpose: why it is open. */
  readonly unbounded?: string;
}

${body}`;
}

function boundsKotlin(): string {
  const edge = (e: Edge | undefined) => (e ? `NPBoundEdge(${num(e.value)}, "${e.basis}", ${kt(e.source)})` : 'null');
  const one = (b: Bound, indent: string) =>
    `${indent}val ${fieldOf(b)} = NPBound(\n${indent}    min = ${edge(b.min)},\n${indent}    max = ${edge(b.max)},\n${indent}    step = ${num(b.step)},\n${b.unbounded ? `${indent}    unbounded = ${kt(b.unbounded)},\n` : ''}${indent})\n`;
  const body = Object.keys(NAMESPACES).map(ns => {
    const t = tree(ns);
    const rows = NAMESPACES[ns].depth === 2
      ? t[0].fields.map(b => one(b, '        ')).join('')
      : t.map(g => `        object ${upperFirst(g.group!)} {\n${g.fields.map(b => one(b, '            ')).join('')}        }\n`).join('');
    return `    object ${NAMESPACES[ns].display} {\n${rows}    }\n`;
  }).join('');
  return `package life.neurone.core.protocol

// ${BOUNDS_BANNER}

class NPBoundEdge(val value: Double, val basis: String, val source: String)

/** One range a control applies. A side with no edge is open on purpose and \`unbounded\` says why. */
class NPBound(val min: NPBoundEdge?, val max: NPBoundEdge?, val step: Double, val unbounded: String? = null) {
    /** Both sides as a range; an open side is infinite, so a typed field can hold it and a slider cannot. */
    val range: ClosedFloatingPointRange<Double>
        get() = (min?.value ?: Double.NEGATIVE_INFINITY)..(max?.value ?: Double.POSITIVE_INFINITY)

    /** The range of a whole-number field. Needs both sides. */
    val intRange: IntRange
        get() {
            val lo = requireNotNull(min) { "intRange needs both sides of the range" }
            val hi = requireNotNull(max) { "intRange needs both sides of the range" }
            return lo.value.toInt()..hi.value.toInt()
        }
}

object NPBounds {
${body}}
`;
}

const BOUNDS_BANNER = `GENERATED by scripts/sync-constants.ts from ${BOUNDS_SOURCE}. DO NOT EDIT: change the JSON and re-run it.`;

/** The profiles as a table keyed by hardware version, and the one lookup that refuses a version with none. */
function profilesTs(): string {
  const first = profiles[0];
  const fields = first.constants.map(c => `${comment(c.note, '//', '  ', 110)}  readonly ${c.name}: ${isSiteList(c.value) ? 'readonly (readonly string[])[]' : 'number'};`).join('\n');
  const rows = profiles.map(p => `  ${p.hardwareVersion}: {\n    hardwareVersion: ${p.hardwareVersion},\n${p.constants.map(c => `    ${c.name}: ${literal({ name: c.name, value: c.value })},`).join('\n')}\n  },`).join('\n');
  return `// GENERATED by scripts/sync-constants.ts from ${PROFILE_DIR}/hw-v<N>.json. DO NOT EDIT: change the JSON and re-run it.

// The hardware design constants of one helmet hardware version: figures that change only when the hardware does. A
// protocol states none of them; the compiler looks the profile up by the target helmet's hardware version.
export interface NPHardwareProfile {
  // The version the helmet reports and the descriptor header carries (SWR-HV-08), 1 to 15.
  readonly hardwareVersion: number;
${fields}
}

export const NPHardwareProfiles: Readonly<Record<number, NPHardwareProfile>> = {
${rows}
};

/** The profile of one hardware version. A version no profile defines is an error, never a fallback to another's figures. */
export function hardwareProfile(version: number): NPHardwareProfile {
  const p = NPHardwareProfiles[version];
  if (!p) throw new Error(\`There is no hardware profile for hardware version \${version} (${PROFILE_DIR}/hw-v\${version}.json).\`);
  return p;
}
`;
}

/**
 * The firmware's view of the profiles: each version's electrode areas, the figures the hub declares to the safety MCU and
 * its charge ceilings divide by (OI-HWPROF-01 (1)). A profile constant named *_AREA_CM2 is an electrode area; the firmware
 * reads no other, so no other is written. Each area is given in milli-cm², FLOORED, because a smaller declared area is a
 * smaller charge budget and the floor never lets the derived limit exceed the ceiling (np_hub_config.h, OI-CHARGE-02); and
 * exactly, in cm², for the HD-tDCS module, which computes in float.
 */
function profilesC(): string {
  const areas = profiles[0].constants.filter(k => k.name.endsWith('_AREA_CM2'));
  if (!areas.length) fail(`${PROFILE_DIR}: no *_AREA_CM2 constant, so the firmware has no electrode area to declare`);
  // A site list (TES_SITES) reaches the firmware as its length, the first code past the end, and one macro per site naming
  // its code, for the hub's tests and the simulator; the hub stores and renders no name (CLAUDE.md §17).
  const siteLists = profiles[0].constants.filter(k => isSiteList(k.value));
  const sitePrefix = (k: ProfileConstant) => k.name.replace(/_SITES$/, '_SITE');
  const mcm2 = (k: ProfileConstant, v: number): number => {
    const m = Math.floor(v * 1000 + 1e-9);
    if (m < 1 || m > 0xFFFF) fail(`${k.name} = ${v} cm² is ${m} milli-cm², outside the safety MCU's u16 area field (1 to 65535; 0 means "not declared")`);
    return m;
  };
  const field = (k: ProfileConstant) => k.name.replace(/_CM2$/, '_MCM2').toLowerCase();
  const siteMacros = (version: number, k: ProfileConstant): string => {
    const sites = k.value as SiteList;
    const seen = new Set<string>();
    const lines = sites.map((names, code) => {
      const macro = `NP_HW_V${version}_${sitePrefix(k)}_${names[0].toUpperCase().replace(/[^A-Z0-9]/g, '_')}`;
      if (seen.has(macro)) fail(`hw-v${version}.json: ${k.name} gives two sites the macro ${macro}`);
      seen.add(macro);
      return `#define ${macro} ${code}U   /* ${names.join(', ')} */\n`;
    }).join('');
    return `#define NP_HW_V${version}_${sitePrefix(k)}_COUNT ${sites.length}U\n${lines}`;
  };
  const macros = profiles.map(p => {
    const lines = p.constants.filter(k => areas.some(a => a.name === k.name)).map(k =>
      `#define NP_HW_V${p.hardwareVersion}_${k.name} ${Number.isInteger(k.value) ? (k.value as number).toFixed(1) : String(k.value)}f\n` +
      `#define NP_HW_V${p.hardwareVersion}_${k.name.replace(/_CM2$/, '_MCM2')} ${mcm2(k, k.value as number)}U\n`).join('');
    const sites = p.constants.filter(k => siteLists.some(l => l.name === k.name)).map(k => siteMacros(p.hardwareVersion, k)).join('');
    return `/* Hardware version ${p.hardwareVersion} (${PROFILE_DIR}/hw-v${p.hardwareVersion}.json${p.status ? `, ${p.status}` : ''}). */\n${lines}${sites}`;
  }).join('\n');
  const fields = areas.map(k => `${cComment(k.note).replace(/^/gm, '    ').replace(/^    $/gm, '')}    uint16_t ${field(k)};\n`).join('') +
    siteLists.map(k => `${cComment(`The number of sites in ${k.name}: a site code is valid below it. ${k.note ?? ''}`).replace(/^/gm, '    ').replace(/^    $/gm, '')}    uint8_t  ${sitePrefix(k).toLowerCase()}_count;\n`).join('');
  const rows = profiles.map(p => `        { ${p.hardwareVersion}U, ${[...areas.map(a => `NP_HW_V${p.hardwareVersion}_${a.name.replace(/_CM2$/, '_MCM2')}`), ...siteLists.map(k => `NP_HW_V${p.hardwareVersion}_${sitePrefix(k)}_COUNT`)].join(', ')} },\n`).join('');
  return `/* GENERATED by scripts/sync-constants.ts from ${PROFILE_DIR}/hw-v<N>.json. DO NOT EDIT: change the JSON and re-run it. */
#ifndef NP_HW_PROFILES_H
#define NP_HW_PROFILES_H

/*
 * The electrode areas and the tES pad sites of each helmet hardware version (OI-HWPROF-01 (1)). A hardware design constant
 * changes only when the hardware does, so it lives in the version's profile and nowhere else: the apps compile against the
 * same file, and this header is written from it, so the area the hub declares to the safety MCU for a fixed pad is the area
 * the app validated against, and a site code the hub reads is a site the app compiled. The hub looks a profile up by the
 * version a descriptor was compiled for, which load has already held equal to the helmet's (SWR-HV-08); a version with no
 * profile is refused at load and runs nothing.
 *
 * Milli-cm² figures are FLOORED: a smaller declared area is a smaller charge budget, so the floor is the strict direction.
 */

#include <stddef.h>
#include <stdint.h>

${macros}
typedef struct {
    uint8_t  hardware_version;   /* 1 to 15 (SWR-HV-08) */
${fields}} np_hw_profile_t;

/*
 * np_hw_profile_find — the profile of one hardware version, or NULL when no profile defines it. NULL is never answered with
 * another version's figures.
 */
static inline const np_hw_profile_t *np_hw_profile_find(uint8_t hardware_version)
{
    static const np_hw_profile_t NP_HW_PROFILES[] = {
${rows}    };
    for (size_t i = 0U; i < (sizeof NP_HW_PROFILES / sizeof NP_HW_PROFILES[0]); i++) {
        if (NP_HW_PROFILES[i].hardware_version == hardware_version) {
            return &NP_HW_PROFILES[i];
        }
    }
    return NULL;
}

#endif /* NP_HW_PROFILES_H */
`;
}

const OUTPUTS: Array<[string, string]> = [
  ['common/lib/hardwareProfiles.generated.ts', profilesTs()],
  ['firmware/common/include/np_hw_profiles.h', profilesC()],
  ['common/lib/constants.generated.ts', ts()],
  ['common/core/src/commonMain/kotlin/life/neurone/core/protocol/NppsConstants.generated.kt', kotlin()],
  ['common/npps-ffi/include/neurone_npps_status.h', c()],
  ['firmware/common/include/np_app_wire_constants.h', cGatt()],
  ['firmware/common/include/np_safety_mcu_constants.h', cSafety()],
  ['common/lib/bounds.generated.ts', boundsTs()],
  ['common/core/src/commonMain/kotlin/life/neurone/core/protocol/NppsBounds.generated.kt', boundsKotlin()],
];

if (process.argv.includes('--check')) {
  const stale = OUTPUTS.filter(([p, text]) => !existsSync(join(ROOT, p)) || readFileSync(join(ROOT, p), 'utf8') !== text).map(([p]) => p);
  if (stale.length) fail(`stale (run: bun scripts/sync-constants.ts)\n  ${stale.join('\n  ')}`);
  console.log(`sync-constants: ${groups.reduce((n, g) => n + g.constants.length, 0)} constants in ${groups.length} groups and ${BOUNDS.length} bounds, ${OUTPUTS.length} outputs up to date`);
} else {
  for (const [p, text] of OUTPUTS) writeFileSync(join(ROOT, p), text);
  console.log(`sync-constants: wrote ${OUTPUTS.length} files from ${groups.length} groups and ${BOUNDS.length} bounds`);
}
