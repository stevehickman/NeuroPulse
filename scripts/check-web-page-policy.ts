#!/usr/bin/env bun
/**
 * check-web-page-policy.ts — the browser app's pages limit what can run in them (REQ-SW03-39 (a), (b)).
 *
 * NP-SW-001 `REQ-SW03-39`: (a) the built page carries a Content-Security-Policy that allows only same-origin script,
 * style and connections, compiling WebAssembly ('wasm-unsafe-eval'), no inline script or style, no eval, no plug-in
 * object and no base URL; (b) the page sends no referrer. The only test of either read the React page (app/web), which
 * OI-UI-KMP-05 deleted on 2026-12-06, and the Compose page (app/NeurOneUI/web) had lost the referrer rule with it, so
 * (b) went unmet with nothing to say so. This reads every HTML page the Compose web app serves; android-ci runs it on
 * the built distribution, which is what a browser is given.
 *
 * Each page is read with an HTML tokenizer (Bun's HTMLRewriter), so a tag inside a comment is not a tag.
 *   P1  Exactly one <meta http-equiv="Content-Security-Policy">, ahead of every element other than <html>, <head>, a
 *       <meta> or the <title>: a meta policy governs only what the parser meets after it, and only in the head.
 *   P2  The policy names default-src, so a fetch directive it leaves out is not unrestricted.
 *   P3  Script (script-src, script-src-elem, script-src-attr) allows at most 'self', 'wasm-unsafe-eval' and 'none';
 *       style (style-src, style-src-elem, style-src-attr) and connect-src allow at most 'self' and 'none'.
 *   P4  object-src is 'none' (default-src is, when object-src is absent), and base-uri is 'none' (it has no fallback).
 *   P5  default-src allows at most 'self' and 'none', and every other directive at most 'self', 'none', data: and
 *       blob:. So no directive names another origin (a host, a scheme, *) or allows inline code ('unsafe-inline',
 *       'unsafe-hashes', a nonce or a hash) or eval ('unsafe-eval'), and 'wasm-unsafe-eval' is for script alone. The
 *       directives that take no source list and can only restrict (upgrade-insecure-requests, trusted types) pass.
 *       A directive named twice is refused: a browser ignores the second, so the page says two things.
 *   R1  Exactly one <meta name="referrer">, whose content is no-referrer, placed as P1 places the policy.
 *   R2  No element overrides it: a referrerpolicy attribute is no-referrer, or absent.
 *   I1  index.html, the browser app's page, is among the pages read: a scan that misses it has checked nothing that
 *       matters.
 *
 * Reach, stated narrowly. This reads the policy the page carries, not what a browser does with it: whether the built
 * page still loads under the policy was checked by loading it in Chromium (the comment in index.html), which a gate
 * cannot do. Headers a host adds when it serves the page (frame-ancestors, which a meta policy cannot set) are outside
 * the page and outside this gate.
 *
 * Usage:
 *   bun scripts/check-web-page-policy.ts                every page in app/NeurOneUI/web/src/wasmJsMain/resources
 *   bun scripts/check-web-page-policy.ts --dist <dir>   every page of a built distribution; android-ci runs it on
 *                                                       app/NeurOneUI/web/build/dist/wasmJs/productionExecutable
 *   bun scripts/check-web-page-policy.ts --self-test
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-web-page-policy.ts --self-test
 * CI-Scans: every HTML page the Compose web app serves: its resource pages, or with --dist every page of the built distribution
 * CI-Scan-Paths: app/NeurOneUI/web/src/wasmJsMain/resources/** scripts/check-web-page-policy.ts
 */
import { existsSync, mkdirSync, mkdtempSync, readdirSync, readFileSync, rmSync, statSync, writeFileSync } from "fs";
import { tmpdir } from "os";
import { dirname, join, relative, resolve, sep } from "path";

/** The pages the Compose web app ships, as source: copied unchanged into the distribution. */
export const SOURCE_PAGES = "app/NeurOneUI/web/src/wasmJsMain/resources";

const SCRIPT_SOURCES = new Set(["'self'", "'wasm-unsafe-eval'", "'none'"]);
const SAME_ORIGIN = new Set(["'self'", "'none'"]);
const OTHER_SOURCES = new Set(["'self'", "'none'", "data:", "blob:"]);
const SCRIPT_DIRECTIVES = ["script-src", "script-src-elem", "script-src-attr"];
const SAME_ORIGIN_DIRECTIVES = ["style-src", "style-src-elem", "style-src-attr", "connect-src"];
/** Directives whose value is not a source list and which can only take something away. */
const RESTRICT_ONLY = new Set(["upgrade-insecure-requests", "block-all-mixed-content", "require-trusted-types-for", "trusted-types"]);
/** Elements a policy may follow: it governs only what comes after it, and these load and run nothing. */
const INERT_HEAD = new Set(["html", "head", "meta", "title"]);

export interface Finding {
  page: string;
  rule: string;
  message: string;
}

interface Element {
  tag: string;
  attrs: Map<string, string>;
}

/** The elements of a page in document order. Comments, text and end tags are not elements. */
function elements(html: string): Element[] {
  const out: Element[] = [];
  new HTMLRewriter()
    .on("*", {
      element(el) {
        out.push({ tag: el.tagName.toLowerCase(), attrs: new Map([...el.attributes].map(([k, v]) => [k.toLowerCase(), v])) });
      },
    })
    .transform(html);
  return out;
}

/** A policy's directives by name, the first of each as a browser keeps it, and the names given twice. */
export function directives(policy: string): { byName: Map<string, string[]>; repeated: string[] } {
  const byName = new Map<string, string[]>();
  const repeated: string[] = [];
  for (const raw of policy.split(";")) {
    const [name, ...sources] = raw.trim().toLowerCase().split(/\s+/).filter(Boolean);
    if (!name) continue;
    if (byName.has(name)) repeated.push(name);
    else byName.set(name, sources);
  }
  return { byName, repeated };
}

/** P2 to P5 on one policy. */
export function policyFindings(page: string, policy: string): Finding[] {
  const out: Finding[] = [];
  const f = (rule: string, message: string) => out.push({ page, rule, message });
  const { byName, repeated } = directives(policy);
  for (const name of repeated) f("P5", `${name} is named twice; a browser keeps the first and ignores the second`);
  const outside = (name: string, allowed: Set<string>) => (byName.get(name) ?? []).filter((s) => !allowed.has(s));

  const fallback = byName.get("default-src");
  if (!fallback) f("P2", "the policy names no default-src, so every fetch directive it leaves out is unrestricted");
  else if (fallback.length === 0) f("P2", "default-src lists no source");
  for (const name of SCRIPT_DIRECTIVES) {
    const bad = outside(name, SCRIPT_SOURCES);
    if (bad.length) f("P3", `${name} allows ${bad.join(" ")}: script may come only from this origin, with 'wasm-unsafe-eval' to compile WebAssembly`);
  }
  for (const name of SAME_ORIGIN_DIRECTIVES) {
    const bad = outside(name, SAME_ORIGIN);
    if (bad.length) f("P3", `${name} allows ${bad.join(" ")}: it may allow only 'self' or 'none'`);
  }
  const object = byName.get("object-src") ?? fallback;
  if (!object || object.join(" ") !== "'none'") {
    f("P4", `object-src is ${object ? object.join(" ") : "unrestricted"}${byName.has("object-src") ? "" : " (default-src, as object-src is absent)"}: it must be 'none'`);
  }
  const base = byName.get("base-uri");
  if (!base || base.join(" ") !== "'none'") f("P4", `base-uri is ${base ? base.join(" ") : "absent"}: it must be 'none' (it does not fall back to default-src)`);
  const bad = outside("default-src", SAME_ORIGIN);
  if (bad.length) f("P5", `default-src allows ${bad.join(" ")}: it may allow only 'self' or 'none'`);
  for (const name of byName.keys()) {
    if (name === "default-src" || name === "object-src" || name === "base-uri") continue;
    if (SCRIPT_DIRECTIVES.includes(name) || SAME_ORIGIN_DIRECTIVES.includes(name) || RESTRICT_ONLY.has(name)) continue;
    const other = outside(name, OTHER_SOURCES);
    if (other.length) f("P5", `${name} allows ${other.join(" ")}: it may allow only 'self', 'none', data: or blob:`);
  }
  return out;
}

/** Every rule but I1, on one page. */
export function pageFindings(page: string, html: string): Finding[] {
  const out: Finding[] = [];
  const f = (rule: string, message: string) => out.push({ page, rule, message });
  const els = elements(html);
  const firstActive = els.findIndex((e) => !INERT_HEAD.has(e.tag));
  const placed = (i: number) => firstActive === -1 || i < firstActive;
  const metaIndexes = (attr: string, value: string) =>
    els.flatMap((e, i) => (e.tag === "meta" && (e.attrs.get(attr) ?? "").trim().toLowerCase() === value ? [i] : []));
  const before = firstActive === -1 ? "" : `<${els[firstActive]!.tag}>`;

  const csp = metaIndexes("http-equiv", "content-security-policy");
  if (csp.length === 0) f("P1", "the page carries no Content-Security-Policy meta element");
  else if (csp.length > 1) f("P1", `the page carries ${csp.length} Content-Security-Policy meta elements; keep one, so the policy read here is the policy in force`);
  else {
    if (!placed(csp[0]!)) f("P1", `the Content-Security-Policy comes after ${before}, which it therefore does not govern`);
    const policy = els[csp[0]!]!.attrs.get("content") ?? "";
    if (!policy.trim()) f("P1", "the Content-Security-Policy meta element has no content");
    else out.push(...policyFindings(page, policy));
  }

  const referrer = metaIndexes("name", "referrer");
  if (referrer.length === 0) f("R1", 'the page carries no <meta name="referrer" content="no-referrer">, so a site it links to learns which page the person came from');
  else if (referrer.length > 1) f("R1", `the page carries ${referrer.length} referrer meta elements; the last one parsed wins, so keep one`);
  else {
    const value = (els[referrer[0]!]!.attrs.get("content") ?? "").trim().toLowerCase();
    if (value !== "no-referrer") f("R1", `the referrer policy is '${value}': it must be no-referrer`);
    if (!placed(referrer[0]!)) f("R1", `the referrer policy comes after ${before}, whose requests it therefore does not cover`);
  }
  for (const e of els) {
    const value = e.attrs.get("referrerpolicy");
    if (value !== undefined && value.trim().toLowerCase() !== "no-referrer") {
      f("R2", `<${e.tag} referrerpolicy="${value}"> overrides the page's no-referrer rule`);
    }
  }
  return out;
}

/** The HTML pages under a directory, as paths relative to it with forward slashes. */
function pagesUnder(dir: string): string[] {
  const out: string[] = [];
  const walk = (d: string) => {
    for (const e of readdirSync(d, { withFileTypes: true })) {
      const p = join(d, e.name);
      if (e.isDirectory()) walk(p);
      else if (/\.html?$/i.test(e.name)) out.push(relative(dir, p).split(sep).join("/"));
    }
  };
  walk(dir);
  return out.sort();
}

/** Every rule, on every page under a directory. */
export function audit(dir: string): { pages: string[]; findings: Finding[] } {
  const pages = pagesUnder(dir);
  const findings = pages.flatMap((p) => pageFindings(p, readFileSync(join(dir, p), "utf8")));
  if (!pages.includes("index.html")) {
    findings.push({ page: dir, rule: "I1", message: "no index.html: the browser app's page is not among the pages read" });
  }
  return { pages, findings };
}

function main(argv: string[]): number {
  const at = argv.indexOf("--dist");
  const root = resolve(dirname(new URL(import.meta.url).pathname), "..");
  const dir = at === -1 ? join(root, SOURCE_PAGES) : resolve(argv[at + 1] ?? "");
  if (at !== -1 && !argv[at + 1]) {
    console.error("--dist needs the distribution directory");
    return 2;
  }
  if (!existsSync(dir) || !statSync(dir).isDirectory()) {
    console.error(`FAIL: ${dir} is not a directory${at === -1 ? "" : " (build it with gradle :web:wasmJsBrowserDistribution)"}`);
    return 1;
  }
  const { pages, findings } = audit(dir);
  for (const p of pages) if (!findings.some((x) => x.page === p)) console.log(`ok: ${p}`);
  for (const x of findings) console.error(`FAIL ${x.rule} ${x.page}: ${x.message}`);
  console.log(`scanned: ${pages.length}`);
  if (findings.length) {
    console.error(`${findings.length} finding(s) against REQ-SW03-39 (NP-SW-001 §5.3.1) in ${dir}`);
    return 1;
  }
  console.log(`PASS: every page carries the policy of REQ-SW03-39 (a) and the no-referrer rule of (b) (${dir})`);
  return 0;
}

// ── Self-test ────────────────────────────────────────────────────────────────
// Hermetic: every page is written here, so it runs outside the repository.

/** A page in the shape of index.html: the policy, the referrer rule, then what the page loads. */
const page = (policy: string | null, extraHead = "", referrer = '<meta name="referrer" content="no-referrer">', body = "") =>
  `<!doctype html>\n<html lang="en">\n<head>\n  <meta charset="UTF-8">\n  <!-- <meta http-equiv="Content-Security-Policy" content="script-src *"> -->\n` +
  (policy === null ? "" : `  <meta http-equiv="Content-Security-Policy" content="${policy}">\n`) + `  ${referrer}\n  <title>NeurOne</title>\n${extraHead}` +
  `  <link rel="stylesheet" href="neurone-web.css">\n  <script type="application/javascript" src="neurone-web.js"></script>\n</head>\n<body>${body}</body>\n</html>\n`;

/** The Compose web app's policy, as index.html carries it on 2026-12-10. */
const GOOD =
  "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; style-src 'self'; img-src 'self' data: blob:; font-src 'self' data:; connect-src 'self'; worker-src 'self' blob:; object-src 'none'; base-uri 'none'; form-action 'none'";
/** The sign-in return page's policy (oauth-callback.html). */
const CALLBACK = "default-src 'none'; script-src 'self'; base-uri 'none'; form-action 'none'";

function selfTest(): number {
  let failures = 0;
  const expect = (name: string, html: string, rules: string[]) => {
    const got = [...new Set(pageFindings("index.html", html).map((x) => x.rule))].sort();
    const want = [...new Set(rules)].sort();
    const ok = JSON.stringify(got) === JSON.stringify(want);
    if (!ok) failures++;
    console.log(`${ok ? "ok  " : "FAIL"} ${name}: expected [${want.join(", ")}], got [${got.join(", ")}]`);
  };

  expect("the Compose page passes", page(GOOD), []);
  expect("the sign-in return page passes", page(CALLBACK), []);
  expect("upper-case tags, single quotes and an unquoted value read the same",
    `<HTML><HEAD><META HTTP-EQUIV="content-security-policy" CONTENT="${GOOD}"><META NAME=referrer CONTENT='No-Referrer'><SCRIPT SRC="a.js"></SCRIPT></HEAD></HTML>`, []);
  expect("no policy, only a commented-out one", page(null), ["P1"]);
  expect("two policies", page(GOOD, `  <meta http-equiv="Content-Security-Policy" content="${GOOD}">\n`), ["P1"]);
  expect("a policy after the script it should govern",
    `<html><head><meta name="referrer" content="no-referrer"><script src="a.js"></script><meta http-equiv="Content-Security-Policy" content="${GOOD}"></head></html>`, ["P1"]);
  expect("a policy in the body", `<html><head><meta name="referrer" content="no-referrer"></head><body><meta http-equiv="Content-Security-Policy" content="${GOOD}"></body></html>`, ["P1"]);
  expect("an empty policy", page(""), ["P1"]);
  expect("no default-src", page(GOOD.replace("default-src 'self'; ", "")), ["P2"]);
  expect("'unsafe-inline' script", page(GOOD.replace("script-src 'self'", "script-src 'self' 'unsafe-inline'")), ["P3"]);
  expect("'unsafe-eval' script", page(GOOD.replace("script-src 'self'", "script-src 'self' 'unsafe-eval'")), ["P3"]);
  expect("a nonce for inline script", page(GOOD.replace("script-src 'self'", "script-src 'self' 'nonce-abc'")), ["P3"]);
  expect("a hash for inline script", page(GOOD.replace("script-src 'self'", "script-src 'self' 'sha256-abc='")), ["P3"]);
  expect("script from another origin", page(GOOD.replace("script-src 'self'", "script-src 'self' https://cdn.example")), ["P3"]);
  expect("script-src-elem from data:", page(`${GOOD}; script-src-elem 'self' data:`), ["P3"]);
  expect("inline style", page(GOOD.replace("style-src 'self'", "style-src 'self' 'unsafe-inline'")), ["P3"]);
  expect("'wasm-unsafe-eval' outside script", page(GOOD.replace("style-src 'self'", "style-src 'self' 'wasm-unsafe-eval'")), ["P3"]);
  expect("connections to any host", page(GOOD.replace("connect-src 'self'", "connect-src 'self' *")), ["P3"]);
  expect("connections over wss:", page(GOOD.replace("connect-src 'self'", "connect-src 'self' wss:")), ["P3"]);
  expect("a plug-in object allowed", page(GOOD.replace("object-src 'none'", "object-src 'self'")), ["P4"]);
  expect("object-src left to default-src 'self'", page(GOOD.replace("; object-src 'none'", "")), ["P4"]);
  expect("no base-uri", page(GOOD.replace("; base-uri 'none'", "")), ["P4"]);
  expect("base-uri 'self'", page(GOOD.replace("base-uri 'none'", "base-uri 'self'")), ["P4"]);
  expect("default-src allows data:", page(GOOD.replace("default-src 'self'", "default-src 'self' data:")), ["P5"]);
  expect("images from another origin", page(GOOD.replace("img-src 'self' data: blob:", "img-src 'self' data: blob: https:")), ["P5"]);
  expect("a report address", page(`${GOOD}; report-uri /csp`), ["P5"]);
  expect("a directive named twice", page(`${GOOD}; script-src 'self'`), ["P5"]);
  expect("a restrict-only directive passes", page(`${GOOD}; upgrade-insecure-requests; require-trusted-types-for 'script'`), []);
  expect("upper-case keywords read the same", page(GOOD.replace("object-src 'none'", "OBJECT-SRC 'NONE'")), []);
  expect("no referrer rule", page(GOOD, "", ""), ["R1"]);
  expect("a referrer rule that sends the origin", page(GOOD, "", '<meta name="referrer" content="origin">'), ["R1"]);
  expect("two referrer rules", page(GOOD, '  <meta name="referrer" content="unsafe-url">\n'), ["R1"]);
  expect("a referrer rule after the stylesheet",
    `<html><head><meta http-equiv="Content-Security-Policy" content="${GOOD}"><link rel="stylesheet" href="a.css"><meta name="referrer" content="no-referrer"></head></html>`, ["R1"]);
  expect("an element that overrides the rule", page(GOOD, "", undefined, '<a href="https://example.org" referrerpolicy="unsafe-url">x</a>'), ["R2"]);
  expect("an element that repeats the rule passes", page(GOOD, "", undefined, '<a href="https://example.org" referrerpolicy="no-referrer">x</a>'), []);

  const box = mkdtempSync(join(tmpdir(), "np-webpolicy-"));
  try {
    const dist = join(box, "dist");
    mkdirSync(join(dist, "user-docs"), { recursive: true });
    writeFileSync(join(dist, "index.html"), page(GOOD));
    writeFileSync(join(dist, "oauth-callback.html"), page(CALLBACK));
    writeFileSync(join(dist, "neurone-web.js"), "// not a page\n");
    const clean = audit(dist);
    const set = (name: string, ok: boolean) => {
      if (!ok) failures++;
      console.log(`${ok ? "ok  " : "FAIL"} ${name}`);
    };
    set("a clean distribution: both pages read, nothing found", clean.pages.join(",") === "index.html,oauth-callback.html" && clean.findings.length === 0);
    writeFileSync(join(dist, "user-docs", "notes.html"), "<html><head><title>x</title></head></html>");
    const nested = audit(dist);
    set("a page in a subfolder is read and fails", nested.pages.includes("user-docs/notes.html") && nested.findings.some((x) => x.page === "user-docs/notes.html" && x.rule === "P1"));
    rmSync(join(dist, "index.html"));
    set("a distribution without index.html fails I1", audit(dist).findings.some((x) => x.rule === "I1"));
  } finally {
    rmSync(box, { recursive: true, force: true });
  }

  console.log(failures ? `self-test FAILED: ${failures} case(s)` : "self-test passed: every rule can fail, and both shipped policies pass");
  return failures ? 1 : 0;
}

if (import.meta.main) process.exit(process.argv.includes("--self-test") ? selfTest() : main(process.argv.slice(2)));
