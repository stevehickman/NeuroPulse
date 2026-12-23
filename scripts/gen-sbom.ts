#!/usr/bin/env bun
/**
 * gen-sbom.ts — the software bill of materials, as CycloneDX 1.6 JSON carrying the NTIA minimum elements, from what the tree
 * records. Nothing is downloaded and no other tool is run: every input is a tracked file, read as text.
 *
 *   bun scripts/gen-sbom.ts --out <file>     writes the SBOM and prints what it found
 *   bun scripts/gen-sbom.ts                  prints what it found and writes nothing
 *   bun scripts/gen-sbom.ts --self-test      runs the parsers and the assembly against fixtures
 *
 *   --timestamp <ISO 8601>   the assembly time to record (default: now, or SOURCE_DATE_EPOCH when it is set)
 *   --serial <urn:uuid:…>    the BOM's serial number (default: a new random one, as CycloneDX asks of every BOM)
 *
 * ── What it reads ─────────────────────────────────────────────────────────────────────────────────────────────────────────
 *   every Cargo.lock ........... Rust: the shared NPPS core and the btleplug link (common/), and the cloud services (infra/)
 *   every gradle.lockfile ...... the Kotlin libraries of the classpaths that ship (OI-SOUPKT-01 item 3, app/android/build.gradle.kts)
 *   every bun.lock, yarn.lock .. npm packages: the repository's own tooling, the simulator server, the Kotlin/JS build
 *   every *requirements*.txt ... Python packages pinned with `==` (the PostHog read-log forwarder)
 *   the vendored libraries' own SOUP records (IEC 62304 §8.1.2): firmware/**\/vendor/<lib>/VERSION and
 *     simulator/vendor/VENDOR.md, which name the component, its version, where it came from and its licence
 *   docs/np_soup_*.md .......... the SOUP inventories: the declared licence of a crate or Kotlin library that a lock file names
 *
 * ── The NTIA minimum elements (NTIA, "The Minimum Elements For a Software Bill of Materials", 2021-07-12) ───────────────
 *   supplier name ............. components[].supplier where a record names one; every component without one is listed as
 *                               unknown in an annotation, because no lock file records a supplier
 *   component name ............ components[].name (with group for a Maven library)
 *   version ................... components[].version
 *   other unique identifiers .. components[].purl, and hashes[] where the lock file records one
 *   dependency relationship ... dependencies[]: the product → each subsystem → what its lock file resolves, and between
 *                               packages where the lock file records it (Cargo, bun, Yarn). Each lock file's packages are its
 *                               own components (bom-ref `<lock file's subsystem>#<purl>`), so an edge is one that lock file
 *                               records and never one another lock file does. A component whose dependencies no file records
 *                               (a Gradle library, a pip package, a vendored library) has no entry: compositions[] names it
 *                               unknown, because CycloneDX reads an empty entry as "depends on nothing"
 *   author of SBOM data ....... metadata.authors and metadata.tools
 *   timestamp ................. metadata.timestamp
 * Known unknowns are stated in the BOM itself: compositions[] says which dependency graphs are complete, and annotations[]
 * name what is not known (the suppliers, the inventories this script cannot read).
 *
 * It refuses to write a BOM that misses an element: a component with no name, version or identifier, a dependency on a
 * component that is not listed, a component nothing includes, or a component whose dependencies are neither stated nor
 * named unknown. Those exit 1. A licence a record states differently from a lock file, or a library a record names that
 * no lock file has, is printed as a note for the record's owner.
 */
import { execFileSync } from "node:child_process";
import { randomUUID } from "node:crypto";
import { readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";

const ROOT = resolve(dirname(new URL(import.meta.url).pathname), "..");

// ── Arguments ─────────────────────────────────────────────────────────────────────────────────────────────────────────────

/** Refuses any argument this script does not take (exit 2): an ignored flag is a silent wrong run. */
function parseArgs(argv: string[]): { out?: string; timestamp?: string; serial?: string; selfTest: boolean } {
  const opts: { out?: string; timestamp?: string; serial?: string; selfTest: boolean } = { selfTest: false };
  const valued: Record<string, "out" | "timestamp" | "serial"> = { "--out": "out", "--timestamp": "timestamp", "--serial": "serial" };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i]!;
    if (a === "--self-test") { opts.selfTest = true; continue; }
    const key = valued[a];
    if (key && i + 1 < argv.length) { opts[key] = argv[++i]!; continue; }
    console.error(`unknown argument ${a}; this script takes --out <file>, --timestamp <ISO 8601>, --serial <urn:uuid:…> and --self-test`);
    process.exit(2);
  }
  return opts;
}

// ── CycloneDX shapes (the subset this script writes) ──────────────────────────────────────────────────────────────────────

type HashAlg = "SHA-1" | "SHA-256" | "SHA-512";
interface Hash { alg: HashAlg; content: string }
type Licence = { expression: string } | { license: { name: string } };
interface Property { name: string; value: string }
interface Supplier { name: string; url?: string[] }
export interface Component {
  "bom-ref": string;
  type: "application" | "library" | "firmware" | "device" | "file";
  supplier?: Supplier;
  group?: string;
  name: string;
  version: string;
  description?: string;
  scope?: "required" | "optional" | "excluded";
  hashes?: Hash[];
  licenses?: Licence[];
  purl?: string;
  properties?: Property[];
}
interface Dependency { ref: string; dependsOn: string[] }
interface Composition { aggregate: "complete" | "incomplete" | "unknown"; dependencies: string[] }
interface Annotation {
  "bom-ref": string;
  subjects: string[];
  annotator: { organization: { name: string } };
  timestamp: string;
  text: string;
}
export interface Bom {
  bomFormat: "CycloneDX";
  specVersion: "1.6";
  serialNumber: string;
  version: 1;
  metadata: {
    timestamp: string;
    lifecycles: { phase: "pre-build" }[];
    tools: { components: Component[] };
    authors: { name: string }[];
    supplier: Supplier;
    component: Component;
  };
  components: Component[];
  dependencies: Dependency[];
  compositions: Composition[];
  annotations: Annotation[];
}

// NeurOne is the supplier of the product and of every first-party part, and the author of this data. The author is the role
// that signs the software documents' history rows (docs/revisions/README.md).
const NEURONE: Supplier = { name: "NeurOne" };
const AUTHOR = "NeurOne Software Engineering";

// ── Package URLs (github.com/package-url/purl-spec) ───────────────────────────────────────────────────────────────────────

const enc = (s: string) => encodeURIComponent(s);
function purl(type: string, namespace: string | null, name: string, version: string, qualifiers: Record<string, string> = {}): string {
  const ns = namespace ? namespace.split("/").map(enc).join("/") + "/" : "";
  const q = Object.keys(qualifiers).sort().map((k) => `${k}=${enc(qualifiers[k]!)}`).join("&");
  return `pkg:${type}/${ns}${enc(name)}@${enc(version)}${q ? "?" + q : ""}`;
}

/** An npm name, scoped or not, as the package URL spells it. */
function npmPurl(name: string, version: string): string {
  return name.startsWith("@") ? purl("npm", name.slice(0, name.indexOf("/")), name.slice(name.indexOf("/") + 1), version) : purl("npm", null, name, version);
}

/** An SRI integrity string (`sha512-<base64>`, `sha1-…`) as a CycloneDX hash, or null for an algorithm CycloneDX has no name for here. */
function sriHash(integrity: string | undefined): Hash | null {
  const m = /^(sha1|sha256|sha512)-([A-Za-z0-9+/=]+)$/.exec(integrity ?? "");
  if (!m) return null;
  const alg = ({ sha1: "SHA-1", sha256: "SHA-256", sha512: "SHA-512" } as const)[m[1] as "sha1" | "sha256" | "sha512"];
  return { alg, content: Buffer.from(m[2]!, "base64").toString("hex") };
}

// ── Licences ──────────────────────────────────────────────────────────────────────────────────────────────────────────────

// An SPDX licence expression (SPDX 2.3, Annex D): identifiers joined by AND, OR and WITH, grouped by balanced parentheses.
// Anything else is kept as the record's own words in license.name, never mapped to an identifier the record did not write.
const SPDX_ID = /^(?:DocumentRef-[A-Za-z0-9.-]+:)?(?:LicenseRef-[A-Za-z0-9.-]+|[A-Za-z0-9][A-Za-z0-9.+-]*)$/;
function isSpdxExpression(text: string): boolean {
  const tokens = text.replace(/[()]/g, " $& ").trim().split(/\s+/);
  let depth = 0;
  let operand = true; // an identifier or "(" comes next
  for (let i = 0; i < tokens.length; i++) {
    const t = tokens[i]!;
    if (t === "(") { if (!operand) return false; depth++; }
    else if (t === ")") { if (operand || depth === 0) return false; depth--; }
    else if (t === "AND" || t === "OR") { if (operand) return false; operand = true; }
    else if (t === "WITH") { if (operand || !SPDX_ID.test(tokens[++i] ?? "")) return false; }
    else { if (!operand || !SPDX_ID.test(t)) return false; operand = false; }
  }
  return depth === 0 && !operand;
}

/** A licence as a record states it: the whole text when it is an SPDX expression, else the text before a remark (a double
 *  space, or a parenthesis that leaves an expression before it), else the record's own words up to the first remark. A
 *  remark is cut only when what is left is an expression, so `Unicode-3.0 AND (MIT OR Apache-2.0)` stays whole. */
function licence(text: string): Licence | null {
  const raw = text.trim();
  const t = raw.replace(/\s+/g, " ");
  if (!t || /^(none|—|-|n\/a|unknown)/i.test(t)) return null;
  const cuts = [t, raw.split(/\s{2,}/)[0]!.replace(/\s+/g, " ")];
  for (let i = t.lastIndexOf(" ("); i > 0; i = t.lastIndexOf(" (", i - 1)) cuts.push(t.slice(0, i));
  const expression = cuts.find((c) => c && isSpdxExpression(c));
  return expression ? { expression } : { license: { name: raw.split(/\s{2,}|\s+\(/)[0]!.replace(/\s+/g, " ") || t } };
}

// ── Lock file parsers (exported for the self-test) ────────────────────────────────────────────────────────────────────────

export interface CargoPackage { name: string; version: string; source?: string; checksum?: string; dependencies: string[] }

/** Cargo.lock (any version): its `[[package]]` tables. Other tables (`[metadata]`, `[[patch.unused]]`) end a package. */
export function parseCargoLock(text: string): CargoPackage[] {
  const out: CargoPackage[] = [];
  let cur: CargoPackage | null = null;
  let inDeps = false;
  for (const raw of text.split("\n")) {
    const line = raw.trim();
    if (inDeps && cur) {
      if (line.startsWith("]")) { inDeps = false; continue; }
      const m = /^"([^"]+)",?$/.exec(line);
      if (m) cur.dependencies.push(m[1]!);
      continue;
    }
    if (line.startsWith("[")) {
      if (cur) out.push(cur);
      cur = line === "[[package]]" ? { name: "", version: "", dependencies: [] } : null;
      continue;
    }
    if (!cur) continue;
    const kv = /^(\w+)\s*=\s*(.*)$/.exec(line);
    if (!kv) continue;
    const [, key, value] = kv as unknown as [string, string, string];
    const str = /^"(.*)"$/.exec(value)?.[1];
    if (key === "name" && str !== undefined) cur.name = str;
    else if (key === "version" && str !== undefined) cur.version = str;
    else if (key === "source" && str !== undefined) cur.source = str;
    else if (key === "checksum" && str !== undefined) cur.checksum = str;
    else if (key === "dependencies") {
      if (value.startsWith("[") && value.endsWith("]")) cur.dependencies.push(...[...value.matchAll(/"([^"]+)"/g)].map((x) => x[1]!));
      else inDeps = true;
    }
  }
  if (cur) out.push(cur);
  return out.filter((p) => p.name && p.version);
}

export interface GradleCoordinate { group: string; artifact: string; version: string; configurations: string[] }

/** gradle.lockfile: `group:artifact:version=configuration,…`, one per line; `empty=` and comments carry no library. */
export function parseGradleLock(text: string): GradleCoordinate[] {
  const out: GradleCoordinate[] = [];
  for (const line of text.split("\n")) {
    const m = /^([^#=\s:]+):([^=\s:]+):([^=\s:]+)=(.*)$/.exec(line.trim());
    if (m) out.push({ group: m[1]!, artifact: m[2]!, version: m[3]!, configurations: m[4]!.split(",").filter(Boolean) });
  }
  return out;
}

/** JSON with trailing commas (bun.lock's text format) as JSON: a comma before `}` or `]` outside a string is dropped. */
export function relaxedJson(text: string): unknown {
  let out = "";
  let inString = false;
  for (let i = 0; i < text.length; i++) {
    const c = text[i]!;
    if (inString) {
      out += c;
      if (c === "\\") { out += text[++i] ?? ""; continue; }
      if (c === '"') inString = false;
      continue;
    }
    if (c === '"') { inString = true; out += c; continue; }
    if (c === ",") {
      let j = i + 1;
      while (j < text.length && /\s/.test(text[j]!)) j++;
      if (text[j] === "}" || text[j] === "]") continue;
    }
    out += c;
  }
  return JSON.parse(out);
}

export interface BunWorkspace { path: string; name?: string; dependencies: string[]; devDependencies: string[]; optionalDependencies: string[] }
export interface BunPackage {
  key: string;
  name: string;
  version: string;
  integrity?: string;
  dependencies: string[];
  optionalDependencies: string[];
  /** The peers it requires: provided by the install beside it, and used. An optional peer (`optionalPeers`) is left out. */
  peerDependencies: string[];
  local: boolean;
}
export interface BunLock { workspaces: BunWorkspace[]; packages: Map<string, BunPackage> }

/** bun.lock (text, lockfileVersion 1): the workspaces' declared dependencies and every resolved package, keyed as bun keys them
 *  (`name`, or `parent/name` for a copy a parent needs at another version). */
export function parseBunLock(text: string): BunLock {
  const doc = relaxedJson(text) as {
    workspaces?: Record<string, { name?: string; dependencies?: Record<string, string>; devDependencies?: Record<string, string>; optionalDependencies?: Record<string, string> }>;
    packages?: Record<string, unknown[]>;
  };
  const workspaces: BunWorkspace[] = Object.entries(doc.workspaces ?? {}).map(([path, w]) => ({
    path,
    name: w.name,
    dependencies: Object.keys(w.dependencies ?? {}),
    devDependencies: Object.keys(w.devDependencies ?? {}),
    optionalDependencies: Object.keys(w.optionalDependencies ?? {}),
  }));
  const packages = new Map<string, BunPackage>();
  for (const [key, entry] of Object.entries(doc.packages ?? {})) {
    const ident = String(entry[0] ?? "");
    const at = ident.lastIndexOf("@");
    if (at <= 0) continue;
    const name = ident.slice(0, at);
    const version = ident.slice(at + 1);
    // A workspace, file or link entry is NeurOne's own code, not a package from a registry.
    const local = /^(workspace|file|link):/.test(version);
    const meta = (entry.find((x) => x !== null && typeof x === "object" && !Array.isArray(x)) ?? {}) as {
      dependencies?: Record<string, string>;
      optionalDependencies?: Record<string, string>;
      peerDependencies?: Record<string, string>;
      optionalPeers?: string[];
    };
    const integrity = entry.find((x) => typeof x === "string" && /^sha(1|256|512)-/.test(x)) as string | undefined;
    const optionalPeers = new Set(meta.optionalPeers ?? []);
    packages.set(key, {
      key,
      name,
      version,
      integrity,
      dependencies: Object.keys(meta.dependencies ?? {}),
      optionalDependencies: Object.keys(meta.optionalDependencies ?? {}),
      peerDependencies: Object.keys(meta.peerDependencies ?? {}).filter((n) => !optionalPeers.has(n)),
      local,
    });
  }
  return { workspaces, packages };
}

/** The package a dependency of the package at `fromKey` resolves to, by bun's nesting: `fromKey/name`, then each parent's, then `name`. */
export function resolveBun(packages: Map<string, BunPackage>, fromKey: string, name: string): BunPackage | undefined {
  const parts = fromKey ? fromKey.split("/") : [];
  // A scoped name is two key segments (`@scope/name`), so walk back by whole package names, not by segment.
  const names: string[] = [];
  for (let i = 0; i < parts.length; i++) names.push(parts[i]!.startsWith("@") && i + 1 < parts.length ? `${parts[i]}/${parts[++i]}` : parts[i]!);
  for (let n = names.length; n >= 0; n--) {
    const hit = packages.get([...names.slice(0, n), name].join("/"));
    if (hit) return hit;
  }
  return undefined;
}

export interface YarnEntry { specs: string[]; name: string; version: string; resolved?: string; integrity?: string; dependencies: [string, string][] }

/** yarn.lock v1: one entry per resolved version, headed by every `name@range` it satisfies. */
export function parseYarnLock(text: string): YarnEntry[] {
  const out: YarnEntry[] = [];
  let cur: YarnEntry | null = null;
  let inDeps = false;
  const unquote = (s: string) => s.trim().replace(/^"(.*)"$/, "$1");
  const nameOf = (spec: string) => spec.slice(0, spec.lastIndexOf("@") > 0 ? spec.lastIndexOf("@") : spec.length);
  for (const line of text.split("\n")) {
    if (!line.trim() || line.startsWith("#")) continue;
    if (!line.startsWith(" ") && line.endsWith(":")) {
      if (cur) out.push(cur);
      const specs = line.slice(0, -1).split(/,\s*/).map(unquote);
      cur = { specs, name: nameOf(specs[0]!), version: "", dependencies: [] };
      inDeps = false;
      continue;
    }
    if (!cur) continue;
    if (/^ {4}\S/.test(line) && inDeps) {
      const m = /^\s+("[^"]+"|\S+)\s+("[^"]*"|\S+)$/.exec(line);
      if (m) cur.dependencies.push([unquote(m[1]!), unquote(m[2]!)]);
      continue;
    }
    const m = /^ {2}(\w+):?\s*(.*)$/.exec(line);
    if (!m) continue;
    const [, key, value] = m as unknown as [string, string, string];
    inDeps = key === "dependencies" || key === "optionalDependencies";
    if (key === "version") cur.version = unquote(value);
    else if (key === "resolved") cur.resolved = unquote(value);
    else if (key === "integrity") cur.integrity = unquote(value);
  }
  if (cur) out.push(cur);
  return out.filter((e) => e.version);
}

export interface PythonPin { name: string; version: string; sha256: string[] }

/** A pip requirements file (a `\` continues a line): its exact pins (`name==version`, with extras or spaces around `==`, and
 *  `===`) with their `--hash=sha256:` values, and every other requirement, which pins no version this BOM can name: a
 *  range, a URL, an editable install or an included file (`-r`, `-c`, `-e`). Other options (`--index-url`) name nothing. */
export function parseRequirements(text: string): { pins: PythonPin[]; unpinned: string[] } {
  const pins: PythonPin[] = [];
  const unpinned: string[] = [];
  for (const line of text.replace(/\\\r?\n/g, " ").split("\n")) {
    const body = line.replace(/(^|\s)#.*$/, "").trim();
    if (!body) continue;
    if (body.startsWith("-")) {
      if (/^(-r|--requirement|-c|--constraint|-e|--editable)\b/.test(body)) unpinned.push(body);
      continue;
    }
    const m = /^([A-Za-z0-9][A-Za-z0-9._-]*)\s*(?:\[[^\]]*\])?\s*===?\s*([^\s;\\]+)/.exec(body);
    if (m) pins.push({ name: m[1]!, version: m[2]!, sha256: [...body.matchAll(/--hash=sha256:([0-9a-f]{64})/g)].map((x) => x[1]!) });
    else unpinned.push(body);
  }
  return { pins, unpinned };
}

/** A vendored library's VERSION record: `Key:   value` lines, a value continued on the indented lines after it. */
export function parseVendorRecord(text: string): Record<string, string> {
  const fields: Record<string, string> = {};
  let last: string | null = null;
  for (const line of text.split("\n")) {
    const m = /^([A-Z][A-Za-z0-9 ()§.]*?):\s+(\S.*)$/.exec(line);
    if (m && !line.startsWith(" ")) { last = m[1]!; fields[last] = m[2]!.trim(); continue; }
    if (last && /^\s{4,}\S/.test(line)) { fields[last] += " " + line.trim(); continue; }
    last = null;
  }
  return fields;
}

export interface MdTable { header: string[]; rows: string[][] }

/** Every Markdown table in a document, its cells split on the pipes outside backticks. */
export function parseMarkdownTables(text: string): MdTable[] {
  const cells = (line: string): string[] => {
    const out: string[] = [];
    let cell = "";
    let tick = false;
    for (let i = 1; i < line.length; i++) {
      const c = line[i]!;
      if (c === "`") tick = !tick;
      if (c === "\\" && line[i + 1] === "|") { cell += "|"; i++; continue; }
      if (c === "|" && !tick) { out.push(cell.trim()); cell = ""; continue; }
      cell += c;
    }
    return out;
  };
  const tables: MdTable[] = [];
  const lines = text.split("\n");
  for (let i = 0; i + 1 < lines.length; i++) {
    if (!lines[i]!.startsWith("|") || !/^\|\s*:?-{3,}/.test(lines[i + 1]!)) continue;
    const t: MdTable = { header: cells(lines[i]!), rows: [] };
    let j = i + 2;
    for (; j < lines.length && lines[j]!.startsWith("|"); j++) t.rows.push(cells(lines[j]!));
    tables.push(t);
    i = j - 1;
  }
  return tables;
}

const plain = (s: string) => s.replace(/\*\*|~~|`/g, "").replace(/\s+/g, " ").trim();
const VERSION_TOKEN = /\d+(?:\.\d+)+(?:[-.][0-9A-Za-z]+)*/g;
const firstVersion = (s: string): string | undefined => plain(s).match(VERSION_TOKEN)?.[0];

// ── The inventory ─────────────────────────────────────────────────────────────────────────────────────────────────────────

/** Everything the inventory sources say, before it is written out as a BOM. */
class Inventory {
  readonly components = new Map<string, Component>();
  readonly edges = new Map<string, Set<string>>();
  readonly sources = new Map<string, Set<string>>();
  /** The components whose dependency list a file records, so an empty one means "depends on nothing". */
  readonly knownDeps = new Set<string>();
  readonly completeGraphs: string[] = [];
  readonly incompleteGraphs: string[] = [];
  readonly notRead: string[] = [];
  readonly notes: string[] = [];
  licensed = 0;

  add(c: Component, source: string): Component {
    const have = this.components.get(c["bom-ref"]);
    const kept = have ?? c;
    if (!have) this.components.set(c["bom-ref"], c);
    else {
      // The same component added twice (a lock file listing one package under two keys): keep the first, add what the
      // second knows that the first did not.
      if (!have.hashes && c.hashes) have.hashes = c.hashes;
      if (have.scope === "excluded" && c.scope !== "excluded") have.scope = c.scope;
    }
    (this.sources.get(kept["bom-ref"]) ?? this.sources.set(kept["bom-ref"], new Set()).get(kept["bom-ref"])!).add(source);
    return kept;
  }

  edge(from: string, to: string): void {
    if (from === to) return;
    (this.edges.get(from) ?? this.edges.set(from, new Set()).get(from)!).add(to);
  }
}

/** A first-party part of NeurOne: the product a lock file or record describes, which the root component includes. */
function firstParty(inv: Inventory, ref: string, type: Component["type"], name: string, version: string, description: string, source: string): string {
  inv.add({ "bom-ref": ref, type, supplier: NEURONE, name, version, description }, source);
  inv.knownDeps.add(ref);
  inv.edge("neurone", ref);
  return ref;
}

/** A package's bom-ref within the lock file that resolves it. Each lock file's packages are its own components, so an edge
 *  says what that lock file records: two lock files can resolve one crate version against different dependency versions. */
const inLock = (subsystem: string, id: string) => `${subsystem}#${id}`;

const CRATES_IO = "registry+https://github.com/rust-lang/crates.io-index";

function addCargo(inv: Inventory, path: string, text: string, commit: string): void {
  const pkgs = parseCargoLock(text);
  const dir = dirname(path);
  const subsystem = firstParty(inv, `neurone:lock:${path}`, dir.startsWith("infra/") ? "application" : "library",
    `${dir} (Rust workspace)`, commit, `The crates ${path} resolves for the Rust workspace in ${dir}/.`, path);
  const idOf = (p: CargoPackage): string => {
    if (!p.source) return `neurone:cargo:${p.name}@${p.version}`;
    if (p.source === CRATES_IO) return purl("cargo", null, p.name, p.version);
    if (p.source.startsWith("registry+")) return purl("cargo", null, p.name, p.version, { repository_url: p.source.slice("registry+".length) });
    return purl("cargo", null, p.name, p.version, { vcs_url: p.source });
  };
  const refOf = (p: CargoPackage) => inLock(subsystem, idOf(p));
  for (const p of pkgs) {
    const ref = refOf(p);
    inv.add(p.source
      ? { "bom-ref": ref, type: "library", name: p.name, version: p.version, purl: idOf(p), ...(p.checksum ? { hashes: [{ alg: "SHA-256" as const, content: p.checksum }] } : {}) }
      : { "bom-ref": ref, type: "library", supplier: NEURONE, name: p.name, version: p.version, description: `NeurOne's own crate, built from ${dir}/.` }, path);
    // Cargo.lock lists every package's dependencies, so an empty list is a crate that depends on nothing.
    inv.knownDeps.add(ref);
    // The workspace's own crates are what the subsystem is; the rest are reached through their dependency lists.
    if (!p.source) inv.edge(subsystem, ref);
  }
  let lost = 0;
  for (const p of pkgs) {
    for (const d of p.dependencies) {
      const m = /^(\S+)(?:\s+(\S+))?(?:\s+\((.+)\))?$/.exec(d);
      const cands = m ? pkgs.filter((q) => q.name === m[1] && (!m[2] || q.version === m[2]) && (!m[3] || q.source === m[3])) : [];
      if (cands.length === 1) inv.edge(refOf(p), refOf(cands[0]!));
      else { lost++; inv.notes.push(`${path}: the dependency "${d}" of ${p.name} ${p.version} names ${cands.length} packages; no edge drawn`); }
    }
  }
  // A dependency the lock file names that this script could not place leaves the graph short of what the lock file says.
  (lost ? inv.incompleteGraphs : inv.completeGraphs).push(subsystem);
}

function addGradle(inv: Inventory, path: string, text: string, commit: string): void {
  const module = dirname(path).split("/").pop()!;
  const subsystem = firstParty(inv, `neurone:lock:${path}`, ["desktop", "web"].includes(module) ? "application" : "library",
    `${dirname(path)} (Gradle module)`, commit,
    `The libraries ${path} locks: the runtime classpaths and the native compile libraries that ship, never a test classpath (app/android/build.gradle.kts).`, path);
  for (const c of parseGradleLock(text)) {
    const id = purl("maven", c.group, c.artifact, c.version);
    // The lock file names the library and the configurations that resolve it, never what it depends on, so the library's
    // dependencies are unknown: it gets no entry in dependencies[], and compositions[] names it unknown.
    inv.add({ "bom-ref": inLock(subsystem, id), type: "library", group: c.group, name: c.artifact, version: c.version, purl: id, scope: "required",
      properties: [{ name: "neurone:gradle-configurations", value: c.configurations.join(",") }] }, path);
    inv.edge(subsystem, inLock(subsystem, id));
  }
  inv.incompleteGraphs.push(subsystem);
}

function addBun(inv: Inventory, path: string, text: string, commit: string): void {
  const lock = parseBunLock(text);
  const ws = lock.workspaces.find((w) => w.path === "") ?? lock.workspaces[0];
  const name = ws?.name ?? `${dirname(path) === "." ? "the repository root" : dirname(path)} package`;
  const subsystem = firstParty(inv, `neurone:lock:${path}`, "application", `${name} (bun)`, commit,
    `The npm packages ${path} resolves for ${dirname(path) === "." ? "package.json at the repository root" : dirname(path) + "/package.json"}.`, path);
  const refOf = (p: BunPackage) => inLock(subsystem, npmPurl(p.name, p.version));
  // What a package needs installed beside it: its dependencies, its optional ones, and the peers it requires.
  const needs = (p: BunPackage) => [...p.dependencies, ...p.optionalDependencies, ...p.peerDependencies];
  // A package reached only from devDependencies is not part of what the package runs: CycloneDX scope "excluded".
  const reach = (roots: string[]): Set<string> => {
    const seen = new Set<string>();
    const queue = roots.map((r) => resolveBun(lock.packages, "", r)).filter((p): p is BunPackage => !!p);
    while (queue.length) {
      const p = queue.pop()!;
      if (seen.has(p.key)) continue;
      seen.add(p.key);
      for (const d of needs(p)) { const q = resolveBun(lock.packages, p.key, d); if (q) queue.push(q); }
    }
    return seen;
  };
  const runtime = reach([...(ws?.dependencies ?? []), ...(ws?.optionalDependencies ?? [])]);
  for (const p of lock.packages.values()) {
    if (p.local) continue;
    const hash = sriHash(p.integrity);
    inv.add({ "bom-ref": refOf(p), type: "library", name: p.name, version: p.version, purl: npmPurl(p.name, p.version),
      scope: runtime.has(p.key) ? "required" : "excluded", ...(hash ? { hashes: [hash] } : {}) }, path);
    // bun.lock lists every package's dependencies, optional ones and peers, so an empty list is a package that needs nothing.
    inv.knownDeps.add(refOf(p));
  }
  for (const d of [...(ws?.dependencies ?? []), ...(ws?.optionalDependencies ?? []), ...(ws?.devDependencies ?? [])]) {
    const p = resolveBun(lock.packages, "", d);
    if (p && !p.local) inv.edge(subsystem, refOf(p));
  }
  const reached = new Set<string>(inv.edges.get(subsystem) ?? []);
  let lost = 0;
  for (const p of lock.packages.values()) {
    if (p.local) continue;
    for (const d of needs(p)) {
      const q = resolveBun(lock.packages, p.key, d);
      if (q && !q.local) { inv.edge(refOf(p), refOf(q)); reached.add(refOf(q)); }
      // An optional dependency built for another platform may be absent from the install, and so may a peer the package
      // manager left to the project; a dependency the package requires may not.
      else if (!q && p.dependencies.includes(d)) { lost++; inv.notes.push(`${path}: the dependency ${d} of ${p.name} ${p.version} resolves to no package; no edge drawn`); }
    }
  }
  // A package the lock resolves that no dependency list leads to (a copy the nesting made unreachable) is still in what the
  // lock installs for this workspace, so it hangs under the subsystem rather than nowhere.
  for (const p of lock.packages.values()) if (!p.local && !reached.has(refOf(p))) inv.edge(subsystem, refOf(p));
  (lost ? inv.incompleteGraphs : inv.completeGraphs).push(subsystem);
}

function addYarn(inv: Inventory, path: string, text: string, commit: string): void {
  const entries = parseYarnLock(text);
  const subsystem = firstParty(inv, `neurone:lock:${path}`, "application", `${dirname(path)} (Kotlin/JS npm packages)`, commit,
    `The npm packages ${path} resolves for the Kotlin/JS and Kotlin/Wasm builds: the build's own tools and what the browser bundle carries.`, path);
  const bySpec = new Map<string, YarnEntry>();
  for (const e of entries) for (const s of e.specs) bySpec.set(s, e);
  const refOf = (e: YarnEntry) => inLock(subsystem, npmPurl(e.name, e.version));
  const depended = new Set<YarnEntry>();
  for (const e of entries) {
    const hash = sriHash(e.integrity);
    inv.add({ "bom-ref": refOf(e), type: "library", name: e.name, version: e.version, purl: npmPurl(e.name, e.version),
      ...(hash ? { hashes: [hash] } : {}) }, path);
    // yarn.lock lists an entry's dependencies and optional ones, but not its peers: the entry is stated, and incomplete.
    inv.knownDeps.add(refOf(e));
    inv.incompleteGraphs.push(refOf(e));
    for (const [n, range] of e.dependencies) {
      const q = bySpec.get(`${n}@${range}`);
      if (q) { inv.edge(refOf(e), refOf(q)); depended.add(q); }
    }
  }
  // The lock file names no roots: the package.json files that do are written by the Kotlin Gradle plugin at build time. What
  // nothing else depends on stands for them.
  for (const e of entries) if (!depended.has(e)) inv.edge(subsystem, refOf(e));
  inv.incompleteGraphs.push(subsystem);
}

function addRequirements(inv: Inventory, path: string, text: string, commit: string): void {
  const { pins, unpinned } = parseRequirements(text);
  // A requirement that pins no exact version names nothing this BOM can list, so the BOM says so rather than drop it.
  for (const u of unpinned) inv.notRead.push(`${path}: "${u.length > 100 ? u.slice(0, 99) + "…" : u}", which pins no exact version`);
  if (!pins.length) return;
  const subsystem = firstParty(inv, `neurone:lock:${path}`, "application", `${path} (pip)`, commit,
    `The Python packages ${path} pins, every one with its hashes.`, path);
  for (const p of pins) {
    const name = p.name.toLowerCase().replace(/[._]+/g, "-");
    const id = purl("pypi", null, name, p.version);
    // A requirements file names what to install, never what each package depends on: unknown, as for a Gradle library.
    inv.add({ "bom-ref": inLock(subsystem, id), type: "library", name: p.name, version: p.version, purl: id,
      ...(p.sha256.length ? { hashes: p.sha256.map((h) => ({ alg: "SHA-256" as const, content: h })) } : {}) }, path);
    inv.edge(subsystem, inLock(subsystem, id));
  }
  inv.incompleteGraphs.push(subsystem);
}

/** A vendored firmware library, from the VERSION record beside its files. */
function addVendorRecord(inv: Inventory, path: string, text: string, commit: string): void {
  const f = parseVendorRecord(text);
  const nameField = f["Library"] ?? f["Component"];
  const version = firstVersion(f["Version"] ?? "");
  if (!nameField || !version) { inv.notRead.push(`${path}: no Library or Component and Version line`); return; }
  const name = nameField.split(/\s+—\s+|\s{2,}|\s+\(/)[0]!.trim();
  const where = `${f["Source"] ?? ""} ${f["Upstream"] ?? ""}`;
  const sub = /submodule\s+([\w.-]+)\/([\w.-]+)\s*@\s*([^\s)]+)/.exec(where);
  const tree = /github\.com\/([\w.-]+)\/([\w.-]+)\/tree\/([^\s)]+)/.exec(where);
  const repo = /github\.com\/([\w.-]+)\/([\w.-]+)/.exec(where);
  const tag = f["Tag"]?.split(/\s/)[0];
  const gh = sub ? { owner: sub[1]!, repo: sub[2]!, ref: sub[3]! } : tree ? { owner: tree[1]!, repo: tree[2]!, ref: tree[3]! }
    : repo && tag ? { owner: repo[1]!, repo: repo[2]!, ref: tag } : null;
  const ref = gh ? purl("github", gh.owner.toLowerCase(), gh.repo.toLowerCase(), gh.ref) : purl("generic", null, name, version);
  const lic = licence(f["License"] ?? "");
  const c = inv.add({ "bom-ref": ref, type: "library", name, version, purl: ref,
    // The supplier is the account the source was taken from, which the record names in its Source or Upstream line.
    ...(gh ? { supplier: { name: gh.owner, url: [`https://github.com/${gh.owner}`] } } : {}),
    ...(lic ? { licenses: [lic] } : {}),
    properties: [{ name: "neurone:soup-record", value: path }] }, path);
  // The SW item a record names says which firmware ships the library; a record that names none hangs under its directory.
  const swItem = (f["SW item"] ?? "").replace(/\s+/g, " ");
  const items = [...new Set([...swItem.matchAll(/SW-0\d/g)].map((m) => m[0]))];
  const parents = items.length
    ? items.map((id) => {
        const label = new RegExp(`${id}\\s*\\(([^)]*)\\)`).exec(swItem)?.[1];
        return firstParty(inv, `neurone:firmware:${id}`, "firmware", `${id} firmware${label ? ` (${label})` : ""}`, commit,
          `The ${id} firmware: the SW item its vendored libraries' VERSION records name.`, path);
      })
    : [firstParty(inv, `neurone:firmware:${dirname(dirname(dirname(path)))}`, "firmware", `${dirname(dirname(dirname(path)))}`, commit,
        `The firmware code in ${dirname(dirname(dirname(path)))}/, which vendors this library.`, path)];
  for (const p of parents) inv.edge(p, c["bom-ref"]);
}

/** The simulator page's vendored files, from the Sources table of simulator/vendor/VENDOR.md. */
function addSimulatorVendor(inv: Inventory, path: string, text: string, commit: string): void {
  const table = parseMarkdownTables(text).find((t) => /^item$/i.test(plain(t.header[0] ?? "")) && t.header.some((h) => /^version$/i.test(plain(h))));
  if (!table) { inv.notRead.push(`${path}: no Item | Version table`); return; }
  const col = (re: RegExp) => table.header.findIndex((h) => re.test(plain(h)));
  const [iv, isrc, ilic] = [col(/^version$/i), col(/^source$/i), col(/^licen/i)];
  const subsystem = firstParty(inv, `neurone:vendor:${dirname(path)}`, "application", "simulator page (simulator/)", commit,
    "The helmet simulator page, which serves these files itself and fetches nothing (simulator/vendor/VENDOR.md).", path);
  for (const row of table.rows) {
    const item = plain(row[0] ?? "");
    const version = firstVersion(row[iv] ?? "");
    if (!item || !version) continue;
    const npm = /\(`?([a-z0-9@/._-]+)`?\)/.exec(row[0] ?? "")?.[1];
    const source = plain(row[isrc] ?? "");
    const name = npm ?? item.split(" (")[0]!;
    const ref = npm ? npmPurl(npm, version) : purl("generic", null, name, version);
    const sha1 = /sha1\s+([0-9a-f]{40})/.exec(source)?.[1];
    const lic = licence(plain(row[ilic] ?? ""));
    const c = inv.add({ "bom-ref": ref, type: npm ? "library" : "file", name, version, purl: ref,
      ...(sha1 ? { hashes: [{ alg: "SHA-1" as const, content: sha1 }] } : {}),
      ...(lic ? { licenses: [lic] } : {}),
      properties: [{ name: "neurone:soup-record", value: path }] }, path);
    inv.edge(subsystem, c["bom-ref"]);
  }
}

/**
 * The SOUP inventories' declared licences, put on the crates and Kotlin libraries the lock files name (a table whose first
 * column is a crate or a `group:artifact` library, with a version and a licence column). A record that names a version no
 * lock file has, or a library no lock file has, is a note for the record's owner: the lock files say what resolves.
 */
function applySoupRecord(inv: Inventory, path: string, text: string): void {
  const serial = /\*\*Document:\*\*\s*(\S+)/.exec(text)?.[1] ?? path;
  for (const t of parseMarkdownTables(text)) {
    const head = t.header.map((h) => plain(h).toLowerCase());
    const iName = head.findIndex((h) => h === "crate" || h === "library");
    const iVer = head.findIndex((h) => h.includes("version"));
    const iLic = head.findIndex((h) => h.startsWith("licen"));
    if (iName < 0 || iVer < 0 || iLic < 0) continue;
    for (const row of t.rows) {
      const name = plain(row[iName] ?? "").split(" (")[0]!.trim();
      const versions = plain(row[iVer] ?? "").match(VERSION_TOKEN) ?? [];
      const lic = licence(plain(row[iLic] ?? ""));
      const maven = /^([\w.-]+):([\w.-]+)$/.exec(name);
      if (!maven && !/^[a-z0-9_-]+$/.test(name)) continue;
      // A version that differs only in build metadata (`0.11.1+wasi-snapshot-preview1`) is the same version (SemVer 2.0.0 §10).
      const same = (c: Component, v: string) => c.version === v || c.version.split("+")[0] === v;
      const named = [...inv.components.values()].filter((c) => (maven ? c.group === maven[1] && c.name === maven[2] : c.purl?.startsWith(`pkg:cargo/${enc(name)}@`)));
      // Every lock file's copy of the library takes the record's licence: each is its own component.
      const hits = named.filter((c) => versions.some((v) => same(c, v)));
      for (const c of hits) {
        if (lic && !c.licenses) { c.licenses = [lic]; inv.licensed++; }
        (c.properties ??= []).push({ name: "neurone:soup-record", value: serial });
      }
      if (hits.length || !versions.length) continue;
      inv.notes.push(named.length
        ? `${serial} names ${name} ${versions.join(", ")}; the lock files have ${[...new Set(named.map((c) => c.version))].join(", ")}`
        : `${serial} names ${name} ${versions.join(", ")}, which no lock file has`);
    }
  }
}

// Lock files and manifests this script does not read. Finding one in the tree is said in the BOM, never skipped quietly.
const UNREAD = /(^|\/)(package-lock\.json|npm-shrinkwrap\.json|pnpm-lock\.yaml|Package\.resolved|packages\.lock\.json|libs\.versions\.toml|poetry\.lock|Pipfile\.lock|go\.sum|Gemfile\.lock|composer\.lock|[^/]+\.csproj|Podfile\.lock)$/;

export interface BuildOptions { commit: string; timestamp: string; serial: string }

/** The BOM for a set of tracked files (path → text). Pure: main() reads the files, the self-test passes fixtures. */
export function buildSbom(files: Map<string, string>, opts: BuildOptions): { bom: Bom; inv: Inventory } {
  const inv = new Inventory();
  const paths = [...files.keys()].sort();
  for (const p of paths) {
    const text = files.get(p)!;
    if (/(^|\/)Cargo\.lock$/.test(p)) addCargo(inv, p, text, opts.commit);
    else if (/(^|\/)gradle\.lockfile$/.test(p)) addGradle(inv, p, text, opts.commit);
    else if (/(^|\/)bun\.lock$/.test(p)) addBun(inv, p, text, opts.commit);
    else if (/(^|\/)yarn\.lock$/.test(p)) addYarn(inv, p, text, opts.commit);
    else if (/(^|\/)[^/]*requirements[^/]*\.txt$/.test(p)) addRequirements(inv, p, text, opts.commit);
    else if (/^firmware\/(.+\/)?vendor\/[^/]+\/VERSION$/.test(p)) addVendorRecord(inv, p, text, opts.commit);
    else if (p === "simulator/vendor/VENDOR.md") addSimulatorVendor(inv, p, text, opts.commit);
    else if (UNREAD.test(p)) inv.notRead.push(`${p}: a lock file or manifest this script does not read`);
  }
  // The SOUP inventories only add to what a lock file already named, so they go after every lock file.
  for (const p of paths) if (/^docs\/np_soup_[a-z0-9_]+\.md$/.test(p)) applySoupRecord(inv, p, files.get(p)!);

  const tool: Component = { "bom-ref": "neurone:tool:gen-sbom", type: "application", supplier: NEURONE, name: "scripts/gen-sbom.ts", version: opts.commit };
  const root: Component = { "bom-ref": "neurone", type: "device", supplier: NEURONE, name: "NeurOne", version: opts.commit,
    description: "The NeurOne platform: the helmet's firmware, the companion apps, the cloud services and the tools this repository builds. " +
      "Each lock file's packages are listed under that lock file, so a package two lock files resolve appears once for each, with the dependencies that lock file records." };
  for (const [ref, srcs] of inv.sources) {
    const c = inv.components.get(ref)!;
    c.properties = [...(c.properties ?? []), { name: "neurone:source", value: [...srcs].sort().join(", ") }];
  }
  const components = [...inv.components.values()].sort((a, b) => a["bom-ref"].localeCompare(b["bom-ref"]));
  // A component has an entry in dependencies[] only when a file records its dependencies: CycloneDX reads an empty entry as
  // "depends on nothing", and one with no entry as not stated, which compositions[] then names unknown.
  const stated = (ref: string) => inv.knownDeps.has(ref) || inv.edges.has(ref);
  const dependencies: Dependency[] = [root["bom-ref"], ...components.map((c) => c["bom-ref"]).filter(stated)].map((ref) => ({
    ref, dependsOn: [...(inv.edges.get(ref) ?? [])].sort(),
  }));
  const unstated = components.map((c) => c["bom-ref"]).filter((ref) => !stated(ref));
  const unknownSupplier = components.filter((c) => !c.supplier).map((c) => c["bom-ref"]);
  const annotation = (n: number, subjects: string[], text: string): Annotation => ({
    "bom-ref": `neurone:annotation:${n}`, subjects, annotator: { organization: { name: NEURONE.name } }, timestamp: opts.timestamp, text,
  });
  const annotations: Annotation[] = [];
  if (unknownSupplier.length) annotations.push(annotation(1, unknownSupplier,
    "Supplier unknown. No lock file records who supplies a package, and no SOUP record in the tree names one for these components. " +
    "The supplier is stated only where a vendored library's record names the account its source was taken from, and for NeurOne's own parts."));
  annotations.push(annotation(2, [root["bom-ref"]], [
    "Not known from the tree, because no file records it in a form this script reads without another tool:",
    "the libraries of the Android host app (:app), which has no committed gradle.lockfile (the dependency scan resolves it in CI with the Android SDK and does not commit it), so they are not in this BOM;",
    "which crates a Cargo workspace uses only for tests or builds, because Cargo.lock lists them with the rest and does not mark them, so every crate is listed with no scope;",
    "which npm packages the browser bundle carries, because the Kotlin Gradle plugin writes the package.json files that say so at build time, so the Kotlin/JS build's packages are listed with no scope;",
    "what a Gradle library, a pip package or a vendored library depends on, because its lock file or record names only the library, so it has no entry in dependencies[] and the composition whose aggregate is unknown names it;",
    "the peers of a Kotlin/JS npm package, because yarn.lock does not record them.",
    "A component with no scope is one this BOM cannot place: CycloneDX reads a missing scope as required, which may overstate what ships.",
    ...inv.notRead.map((n) => `Not read: ${n}.`),
  ].join(" ")));
  const bom: Bom = {
    bomFormat: "CycloneDX",
    specVersion: "1.6",
    serialNumber: opts.serial,
    version: 1,
    // Read from lock files and records before any build: CycloneDX's "pre-build" lifecycle phase.
    metadata: { timestamp: opts.timestamp, lifecycles: [{ phase: "pre-build" }], tools: { components: [tool] }, authors: [{ name: AUTHOR }], supplier: NEURONE, component: root },
    components,
    dependencies,
    compositions: [
      ...(inv.completeGraphs.length ? [{ aggregate: "complete" as const, dependencies: [...inv.completeGraphs].sort() }] : []),
      ...(inv.incompleteGraphs.length ? [{ aggregate: "incomplete" as const, dependencies: [...inv.incompleteGraphs].sort() }] : []),
      ...(unstated.length ? [{ aggregate: "unknown" as const, dependencies: unstated }] : []),
      { aggregate: "incomplete", dependencies: [root["bom-ref"]] },
    ],
    annotations,
  };
  return { bom, inv };
}

/** The NTIA minimum elements and the BOM's own integrity, as a list of what is wrong (empty when nothing is). */
export function ntiaProblems(bom: Bom): string[] {
  const problems: string[] = [];
  if (!bom.metadata.timestamp || Number.isNaN(Date.parse(bom.metadata.timestamp))) problems.push("metadata.timestamp is not a time");
  if (!bom.metadata.authors.length || !bom.metadata.tools.components.length) problems.push("metadata names no author or tool");
  const refs = new Set<string>([bom.metadata.component["bom-ref"]]);
  for (const c of bom.components) {
    if (refs.has(c["bom-ref"])) problems.push(`bom-ref ${c["bom-ref"]} is used twice`);
    refs.add(c["bom-ref"]);
    if (!c.name || !c.version) problems.push(`${c["bom-ref"]} has no name or version`);
    // A third-party component is identified by its package URL; NeurOne's own parts by supplier, name and version.
    if (!c.purl && c.supplier?.name !== NEURONE.name) problems.push(`${c["bom-ref"]} has no package URL`);
  }
  const unknown = new Set(bom.annotations.flatMap((a) => (a.text.startsWith("Supplier unknown") ? a.subjects : [])));
  for (const c of bom.components) if (!c.supplier && !unknown.has(c["bom-ref"])) problems.push(`${c["bom-ref"]} has no supplier and is not listed as unknown`);
  const included = new Set<string>();
  for (const d of bom.dependencies) {
    if (!refs.has(d.ref)) problems.push(`dependencies names ${d.ref}, which is not a component`);
    for (const t of d.dependsOn) { if (!refs.has(t)) problems.push(`${d.ref} depends on ${t}, which is not a component`); included.add(t); }
  }
  // Every component is included by something, so the relationship to the product can be followed down from the root.
  for (const c of bom.components) if (!included.has(c["bom-ref"])) problems.push(`nothing includes ${c["bom-ref"]}`);
  // A component whose dependencies are not stated is named unknown, so its silence never reads as "depends on nothing".
  const hasEntry = new Set(bom.dependencies.map((d) => d.ref));
  const unknownDeps = new Set(bom.compositions.filter((c) => c.aggregate === "unknown").flatMap((c) => c.dependencies));
  for (const c of bom.components) if (!hasEntry.has(c["bom-ref"]) && !unknownDeps.has(c["bom-ref"])) problems.push(`${c["bom-ref"]} has no dependency entry and is not named unknown`);
  return problems;
}

// ── Self-test ─────────────────────────────────────────────────────────────────────────────────────────────────────────────

function selfTest(): void {
  let failed = 0;
  const check = (what: string, ok: boolean, detail = "") => {
    if (!ok) { failed++; console.error(`FAIL  ${what}${detail ? `: ${detail}` : ""}`); } else console.log(`ok    ${what}`);
  };
  const eq = (a: unknown, b: unknown) => JSON.stringify(a) === JSON.stringify(b);

  const cargo = `version = 4

[[package]]
name = "core-thing"
version = "0.1.0"
dependencies = [
 "serde",
 "rand 0.8.5",
 "wasi",
]

[[package]]
name = "rand"
version = "0.8.5"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "aa"

[[package]]
name = "rand"
version = "0.9.0"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "bb"

[[package]]
name = "serde"
version = "1.0.200"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "cc"
dependencies = ["rand 0.9.0"]

[[package]]
name = "wasi"
version = "0.11.1+wasi-snapshot-preview1"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "dd"
`;
  const pk = parseCargoLock(cargo);
  check("Cargo.lock: five packages, the last one kept though no blank line follows it", pk.length === 5 && pk[4]!.name === "wasi");
  check("Cargo.lock: an inline dependency array is read", eq(pk[3]!.dependencies, ["rand 0.9.0"]));
  check("Cargo.lock: a multi-line dependency array is read", eq(pk[0]!.dependencies, ["serde", "rand 0.8.5", "wasi"]));

  const gradle = "# comment\norg.jetbrains.kotlin:kotlin-stdlib:2.0.21=jvmRuntimeClasspath,wasmJsRuntimeClasspath\nempty=\n";
  check("gradle.lockfile: one coordinate with its configurations",
    eq(parseGradleLock(gradle), [{ group: "org.jetbrains.kotlin", artifact: "kotlin-stdlib", version: "2.0.21", configurations: ["jvmRuntimeClasspath", "wasmJsRuntimeClasspath"] }]));

  const bun = `{
  "lockfileVersion": 1,
  "workspaces": {
    "": {
      "name": "tool, with a comma, in its name",
      "dependencies": { "ws": "^8", "react-dom": "^19", },
      "devDependencies": { "@types/node": "^22", },
    },
  },
  "packages": {
    "@types/node": ["@types/node@22.1.0", "", { "dependencies": { "undici-types": "~6" } }, "sha512-AAAA"],
    "undici-types": ["undici-types@6.0.0", "", {}, "sha512-AAAB"],
    "@types/node/undici-types": ["undici-types@5.0.0", "", {}, "sha512-AAAC"],
    "ws": ["ws@8.21.0", "", {}, "sha512-AAAD"],
    "react-dom": ["react-dom@19.0.0", "", { "peerDependencies": { "react": "^19", "react-native": "*" }, "optionalPeers": ["react-native"] }, "sha512-AAAE"],
    "react": ["react@19.0.0", "", {}, "sha512-AAAF"],
  }
}`;
  const bl = parseBunLock(bun);
  check("bun.lock: trailing commas are read, a comma inside a string is kept", bl.workspaces[0]!.name === "tool, with a comma, in its name");
  check("bun.lock: a nested copy wins over the top-level one", resolveBun(bl.packages, "@types/node", "undici-types")?.version === "5.0.0");
  check("bun.lock: a scoped package resolves at the top level", resolveBun(bl.packages, "", "@types/node")?.version === "22.1.0");

  const yarn = `# yarn lockfile v1

"@scope/a@^1.0.0", "@scope/a@^1.1.0":
  version "1.2.0"
  resolved "https://registry.yarnpkg.com/@scope/a/-/a-1.2.0.tgz#0000"
  integrity sha512-AAAA
  dependencies:
    b "^2.0.0"

b@^2.0.0:
  version "2.3.0"
  integrity sha1-AAAA
`;
  const ye = parseYarnLock(yarn);
  check("yarn.lock: two entries, a scoped name read from its spec", ye.length === 2 && ye[0]!.name === "@scope/a" && ye[1]!.name === "b");
  check("yarn.lock: a dependency is read with its range", eq(ye[0]!.dependencies, [["b", "^2.0.0"]]));

  const req = "# pinned\nboto3==1.43.120 --hash=sha256:" + "a".repeat(64) + "\npython-dateutil==2.9.0.post0 \\\n  --hash=sha256:" + "b".repeat(64) + "\n";
  check("requirements: pins with hashes, a continued line included",
    eq(parseRequirements(req).pins.map((p) => [p.name, p.version, p.sha256.length]), [["boto3", "1.43.120", 1], ["python-dateutil", "2.9.0.post0", 1]]));
  const loose = parseRequirements("requests[socks]==2.31.0 --hash=sha256:" + "c".repeat(64) +
    "\nfoo == 1.0 ; python_version >= \"3.9\"\nbar>=2\n--index-url https://example.invalid/simple\n-r base.txt\n");
  check("requirements: a pin with extras or spaces is read; a range and an included file are unpinned; an option is neither",
    eq(loose.pins.map((p) => [p.name, p.version, p.sha256.length]), [["requests", "2.31.0", 1], ["foo", "1.0", 0]]) &&
    eq(loose.unpinned, ["bar>=2", "-r base.txt"]));

  const vendor = `# A SOUP Record — IEC 62304 §8.1.2

Component:   littlefs — a power-loss-resilient filesystem
Version:     littlefs v2.11.3   (LFS_VERSION 0x0002000b)
Source:      https://github.com/littlefs-project/littlefs/tree/v2.11.3
License:     BSD-3-Clause  (SPDX-License-Identifier in every vendored file;
                            full text in LICENSE.md)
SW item:     SW-02 (i.MX RT1062 main processor, Cortex-M7)
`;
  const vf = parseVendorRecord(vendor);
  const rtos = "Component:   FreeRTOS-Kernel\nVersion:     V11.3.0\nUpstream:    https://github.com/FreeRTOS/FreeRTOS-LTS  (submodule FreeRTOS/FreeRTOS-Kernel @ V11.3.0)\nLicense:     MIT (see LICENSE.md)\nSW item:     SW-02 (i.MX RT1062 main processor) — IEC 62304 Class B\n";
  check("VERSION record: fields, and a value continued on the next line", vf["Version"]!.startsWith("littlefs v2.11.3") && vf["License"]!.includes("full text in LICENSE.md"));

  const soup = `**Document:** NP-SOUP-TEST-001

| Crate | Version | Licence |
|-------|---------|---------|
| serde | 1.0.200 | MIT OR Apache-2.0 |
| rand | 0.7.0 | MIT OR Apache-2.0 |
| gone | 1.0.0 | MIT |
| wasi | 0.11.1 | Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT |

| Library | Resolved version(s) | Targets | Licence (as declared) |
|---------|---------------------|---------|-----------------------|
| org.jetbrains.kotlin:kotlin-stdlib | 2.0.21 | jvm | Apache-2.0 (the POM) |
`;
  const cargo2 = `version = 4

[[package]]
name = "gateway"
version = "0.2.0"
dependencies = [
 "serde",
 "ghost 9.9.9",
]

[[package]]
name = "rand"
version = "0.8.5"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "aa"

[[package]]
name = "serde"
version = "1.0.200"
source = "registry+https://github.com/rust-lang/crates.io-index"
checksum = "cc"
dependencies = ["rand"]
`;
  const files = new Map<string, string>([
    ["common/Cargo.lock", cargo],
    ["infra/y/Cargo.lock", cargo2],
    ["common/core/gradle.lockfile", gradle],
    ["app/NeurOneUI/desktop/gradle.lockfile", "org.jetbrains.kotlin:kotlin-stdlib:2.0.21=runtimeClasspath\nempty=\n"],
    ["infra/z/requirements.txt", "bar>=2\n"],
    ["tool/bun.lock", bun],
    ["app/android/kotlin-js-store/yarn.lock", yarn],
    ["infra/x/requirements.txt", req],
    ["firmware/vendor/littlefs/VERSION", vendor],
    ["firmware/vendor/freertos/VERSION", rtos],
    ["docs/np_soup_test_001.md", soup],
    ["app/ios/Package.resolved", "{}"],
  ]);
  const { bom, inv } = buildSbom(files, { commit: "0123456789ab", timestamp: "2026-12-10T00:00:00Z", serial: "urn:uuid:00000000-0000-4000-8000-000000000000" });
  const byRef = new Map(bom.components.map((c) => [c["bom-ref"], c]));
  const deps = new Map(bom.dependencies.map((d) => [d.ref, d.dependsOn]));
  const composed = (aggregate: string) => new Set(bom.compositions.filter((c) => c.aggregate === aggregate).flatMap((c) => c.dependencies));
  // A package's bom-ref inside the lock file that resolves it.
  const C = (r: string) => `neurone:lock:common/Cargo.lock#${r}`;
  const I = (r: string) => `neurone:lock:infra/y/Cargo.lock#${r}`;
  const G = (r: string) => `neurone:lock:common/core/gradle.lockfile#${r}`;
  const D = (r: string) => `neurone:lock:app/NeurOneUI/desktop/gradle.lockfile#${r}`;
  const B = (r: string) => `neurone:lock:tool/bun.lock#${r}`;
  const Y = (r: string) => `neurone:lock:app/android/kotlin-js-store/yarn.lock#${r}`;
  const STDLIB = "pkg:maven/org.jetbrains.kotlin/kotlin-stdlib@2.0.21";
  check("the BOM meets the NTIA minimum elements", ntiaProblems(bom).length === 0, ntiaProblems(bom).join("; "));
  check("purl: a crate, a scoped npm package, a Maven library, a PyPI package and a GitHub source",
    ["pkg:cargo/serde@1.0.200", "pkg:npm/%40types/node@22.1.0", STDLIB,
      "pkg:pypi/python-dateutil@2.9.0.post0", "pkg:github/littlefs-project/littlefs@v2.11.3"].every((r) => bom.components.some((c) => c.purl === r)));
  check("lifecycle: read from lock files before any build, so pre-build", bom.metadata.lifecycles[0]?.phase === "pre-build");
  check("Cargo: the lock's checksum is the crate's SHA-256", byRef.get(C("pkg:cargo/rand@0.8.5"))?.hashes?.[0]?.content === "aa");
  check("Cargo: a dependency naming a version picks that version",
    eq(deps.get(C("neurone:cargo:core-thing@0.1.0")), [C("pkg:cargo/rand@0.8.5"), C("pkg:cargo/serde@1.0.200"), C("pkg:cargo/wasi@0.11.1%2Bwasi-snapshot-preview1")]) &&
    eq(deps.get(C("pkg:cargo/serde@1.0.200")), [C("pkg:cargo/rand@0.9.0")]));
  check("two lock files: each copy of a crate has only the edges its own lock file records",
    eq(deps.get(I("pkg:cargo/serde@1.0.200")), [I("pkg:cargo/rand@0.8.5")]) && eq(deps.get(C("pkg:cargo/serde@1.0.200")), [C("pkg:cargo/rand@0.9.0")]));
  check("Cargo: a dependency the script cannot place makes that lock file's graph incomplete, and only that one",
    composed("incomplete").has("neurone:lock:infra/y/Cargo.lock") && !composed("complete").has("neurone:lock:infra/y/Cargo.lock") &&
    composed("complete").has("neurone:lock:common/Cargo.lock"));
  const configurations = (ref: string) => byRef.get(ref)?.properties?.find((x) => x.name === "neurone:gradle-configurations")?.value;
  check("Gradle: each lock file's copy of a library carries that lock file's configurations",
    configurations(G(STDLIB)) === "jvmRuntimeClasspath,wasmJsRuntimeClasspath" && configurations(D(STDLIB)) === "runtimeClasspath");
  check("dependencies: a lock file that records them states a leaf as one; a library whose dependencies nothing records is named unknown",
    eq(deps.get(C("pkg:cargo/rand@0.9.0")), []) && !deps.has(G(STDLIB)) && composed("unknown").has(G(STDLIB)) &&
    composed("unknown").has("pkg:github/littlefs-project/littlefs@v2.11.3") && !composed("unknown").has(C("pkg:cargo/rand@0.9.0")));
  check("bun: a package reached only from devDependencies is excluded, one reached from dependencies is required",
    byRef.get(B("pkg:npm/%40types/node@22.1.0"))?.scope === "excluded" && byRef.get(B("pkg:npm/ws@8.21.0"))?.scope === "required");
  check("bun: a required peer is a dependency, and a runtime package's peer is required; an absent optional peer is no gap",
    eq(deps.get(B("pkg:npm/react-dom@19.0.0")), [B("pkg:npm/react@19.0.0")]) && byRef.get(B("pkg:npm/react@19.0.0"))?.scope === "required" &&
    composed("complete").has("neurone:lock:tool/bun.lock"));
  check("bun: an SRI integrity becomes a hex SHA-512", byRef.get(B("pkg:npm/ws@8.21.0"))?.hashes?.[0]?.alg === "SHA-512");
  check("yarn: a root nothing depends on hangs under the lock file's subsystem, and an entry's peers are unknown",
    eq(deps.get("neurone:lock:app/android/kotlin-js-store/yarn.lock"), [Y("pkg:npm/%40scope/a@1.2.0")]) && composed("incomplete").has(Y("pkg:npm/b@2.3.0")));
  check("vendored: the supplier is the account the source came from, the licence the record's",
    byRef.get("pkg:github/littlefs-project/littlefs@v2.11.3")?.supplier?.name === "littlefs-project" &&
    eq(byRef.get("pkg:github/littlefs-project/littlefs@v2.11.3")?.licenses, [{ expression: "BSD-3-Clause" }]));
  check("vendored: the SW item names the firmware that includes it, and its label names the firmware",
    (deps.get("neurone:firmware:SW-02") ?? []).includes("pkg:github/littlefs-project/littlefs@v2.11.3") &&
    byRef.get("neurone:firmware:SW-02")?.name === "SW-02 firmware (i.MX RT1062 main processor)");
  check("vendored: a submodule upstream gives the submodule's repository and tag",
    byRef.get("pkg:github/freertos/freertos-kernel@V11.3.0")?.version === "11.3.0" &&
    eq(byRef.get("pkg:github/freertos/freertos-kernel@V11.3.0")?.licenses, [{ expression: "MIT" }]));
  check("SOUP record: a declared licence goes on every lock file's copy of the crate and the library it names",
    [C("pkg:cargo/serde@1.0.200"), I("pkg:cargo/serde@1.0.200")].every((r) => eq(byRef.get(r)?.licenses, [{ expression: "MIT OR Apache-2.0" }])) &&
    [G(STDLIB), D(STDLIB)].every((r) => eq(byRef.get(r)?.licenses, [{ expression: "Apache-2.0" }])));
  check("SOUP record: a version that differs only in build metadata is the same version",
    eq(byRef.get(C("pkg:cargo/wasi@0.11.1%2Bwasi-snapshot-preview1"))?.licenses, [{ expression: "Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT" }]));
  check("SOUP record: a version and a library the lock files do not have are notes, not components",
    inv.notes.some((n) => n.includes("rand 0.7.0") && n.includes("0.8.5, 0.9.0")) && inv.notes.some((n) => n.includes("gone 1.0.0, which no lock file has")) &&
    !bom.components.some((c) => c.purl === "pkg:cargo/gone@1.0.0"));
  check("a lock file this script does not read is named in the BOM", bom.annotations.some((a) => a.text.includes("app/ios/Package.resolved")));
  check("a requirement that pins no exact version is named in the BOM",
    bom.annotations.some((a) => a.text.includes('infra/z/requirements.txt: "bar>=2", which pins no exact version')));
  check("a component with no supplier is listed as unknown, NeurOne's parts are not",
    bom.annotations[0]!.subjects.includes(C("pkg:cargo/serde@1.0.200")) && !bom.annotations[0]!.subjects.includes(C("neurone:cargo:core-thing@0.1.0")));
  check("licence: an SPDX expression is kept as one, other words as a name",
    eq(licence("MIT OR Apache-2.0"), { expression: "MIT OR Apache-2.0" }) && eq(licence("MIT"), { expression: "MIT" }) &&
    eq(licence("SIL OFL 1.1"), { license: { name: "SIL OFL 1.1" } }) && licence("none declared") === null);
  check("licence: a parenthesised expression stays whole; a remark after it, or after a double space, is cut; unbalanced is a name",
    eq(licence("Unicode-3.0 AND (MIT OR Apache-2.0)"), { expression: "Unicode-3.0 AND (MIT OR Apache-2.0)" }) &&
    eq(licence("Unicode-3.0 AND (MIT OR Apache-2.0) (see the crate)"), { expression: "Unicode-3.0 AND (MIT OR Apache-2.0)" }) &&
    eq(licence("Apache-2.0  (SPDX-License-Identifier in every file)"), { expression: "Apache-2.0" }) &&
    eq(licence("(MIT OR Apache-2.0"), { license: { name: "(MIT OR Apache-2.0" } }));

  // The refusals: each must be found.
  const broken = structuredClone(bom);
  broken.components.push({ "bom-ref": "pkg:npm/orphan@1.0.0", type: "library", name: "orphan", version: "", purl: "pkg:npm/orphan@1.0.0" });
  broken.dependencies[0]!.dependsOn.push("pkg:npm/missing@1.0.0");
  const found = ntiaProblems(broken);
  check("refused: a component with no version, one nothing includes, one with no supplier, a dependency on a missing component, one whose dependencies are not stated",
    ["has no name or version", "nothing includes pkg:npm/orphan", "no supplier and is not listed", "which is not a component",
      "pkg:npm/orphan@1.0.0 has no dependency entry and is not named unknown"].every((s) => found.some((p) => p.includes(s))),
    found.join("; "));

  if (failed) { console.error(`${failed} self-test check(s) failed`); process.exit(1); }
  console.log("gen-sbom self-test: PASS");
}

// ── Main ──────────────────────────────────────────────────────────────────────────────────────────────────────────────────

function main(): void {
  const opts = parseArgs(process.argv.slice(2));
  if (opts.selfTest) return selfTest();
  const git = (...args: string[]) => execFileSync("git", args, { cwd: ROOT, encoding: "utf8" });
  const tracked = git("ls-files", "-z").split("\0").filter(Boolean);
  const wanted = tracked.filter((p) =>
    /(^|\/)(Cargo\.lock|gradle\.lockfile|bun\.lock|yarn\.lock|[^/]*requirements[^/]*\.txt)$/.test(p) ||
    /^firmware\/(.+\/)?vendor\/[^/]+\/VERSION$/.test(p) || p === "simulator/vendor/VENDOR.md" ||
    /^docs\/np_soup_[a-z0-9_]+\.md$/.test(p) || UNREAD.test(p));
  const files = new Map(wanted.map((p) => [p, readFileSync(join(ROOT, p), "utf8")]));
  // A vendored firmware directory with no VERSION record is a library this BOM would miss without a word.
  for (const dir of new Set(tracked.map((p) => /^(firmware\/(?:.+\/)?vendor\/[^/]+)\//.exec(p)?.[1]).filter((d): d is string => !!d))) {
    if (!files.has(`${dir}/VERSION`)) files.set(`${dir}/VERSION`, "");
  }
  const epoch = process.env.SOURCE_DATE_EPOCH;
  const timestamp = opts.timestamp ?? (epoch ? new Date(Number(epoch) * 1000).toISOString() : new Date().toISOString());
  if (Number.isNaN(Date.parse(timestamp))) { console.error(`--timestamp ${timestamp} is not a time`); process.exit(2); }
  const { bom, inv } = buildSbom(files, { commit: git("rev-parse", "HEAD").trim(), timestamp, serial: opts.serial ?? `urn:uuid:${randomUUID()}` });

  const problems = ntiaProblems(bom);
  const sources = new Set([...inv.sources.values()].flatMap((s) => [...s]));
  console.log(`gen-sbom: ${bom.components.length} components from ${sources.size} files; ${bom.annotations[0]?.subjects.length ?? 0} with no known supplier; ` +
    `${inv.licensed} licences from the SOUP records`);
  for (const n of inv.notRead) console.log(`  not read: ${n}`);
  if (inv.notes.length) {
    console.log(`  notes (${inv.notes.length}):`);
    for (const n of inv.notes) console.log(`    ${n}`);
  }
  if (problems.length) {
    console.error(`gen-sbom: the BOM misses an NTIA minimum element or is inconsistent (${problems.length}):`);
    for (const p of problems.slice(0, 50)) console.error(`  ${p}`);
    process.exit(1);
  }
  if (opts.out) {
    writeFileSync(opts.out, JSON.stringify(bom, null, 2) + "\n");
    console.log(`gen-sbom: wrote ${opts.out}`);
  }
}

if (import.meta.main) main();
