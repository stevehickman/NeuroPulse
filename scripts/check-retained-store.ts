#!/usr/bin/env bun
/**
 * check-retained-store.ts — nothing outlives a factory reset unless it was admitted by name.
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-retained-store.ts --self-test
 * CI-Scans: the retained store's record list, every caller of its API in firmware/, and what each record's owner includes
 * CI-Scan-Paths: firmware/** scripts/check-retained-store.ts
 *
 * WHY. The retained store (firmware/hub_control/src/np_retained_store.c, NP-FW-NVRAM-001 §3.6, REQ-FWHUB-148,
 * OI-PRIV-127) is the one place on the hub that a factory reset leaves alone and firmware can write. Two things would
 * break it without breaking a test: a record added because it was convenient, so that a reset no longer resets; and a
 * record that says something about a person, which the next owner of the helmet would then hold (CLAUDE.md §5.1). A
 * program cannot read what a byte means, so this does not try. It makes each of those an edit to ADMITTED below, where
 * the reason has to be written and a reviewer sees it.
 *
 * THE RULES. Population: every .c and .h under firmware/ except firmware/vendor/ and tests/.
 *   R1  The records of np_retained_id_t, the rows of RECORD_LEN[] and the keys of ADMITTED are the same set, and each
 *       row's length is the one admitted.
 *   R2  np_retained_read(), _write() and _discard() are named only by the store, its header, and an admitted record's
 *       owner; np_xfer_hal_store_read(), _write() and _discard(), the transfer secret's way in, only by the store and
 *       that owner.
 *   R3  The medium and the key (np_retained_hal_*, np_app_key_retained(), np_retained_seal(), np_retained_open()) and the
 *       partition itself (NP_RETAINED_LBA_START, NP_RETAINED_SIZE_LBA) are named only by the store, its header and SEAMS,
 *       so no code writes a slot past the list and no reset step can be given the partition.
 *   R4  An owner's .c and .h include exactly the headers admitted for it. A new include is how something about a person
 *       would reach the record, so it is read before it is admitted.
 *
 * WHAT IT CANNOT SEE. A value handed to an owner through a header already admitted, or by a caller through the owner's
 * own API. That is review's, at the owner's header.
 *
 *   bun scripts/check-retained-store.ts [--root <dir>]
 *   bun scripts/check-retained-store.ts --self-test
 * Exits 1 listing each violation; exits 2 rather than pass when the store, its enum or its table cannot be found.
 */
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from "fs";
import { dirname, join, resolve } from "path";
import { tmpdir } from "os";

const HUB = "firmware/hub_control";
const STORE_C = `${HUB}/src/np_retained_store.c`;
const STORE_H = `${HUB}/include/np_retained_store.h`;

interface Admitted {
  /** The row's length, as written in RECORD_LEN[]. */
  length: string;
  /** The files that own the record, and exactly the project headers they include. */
  owner: Record<string, string[]>;
  /** Other names by which the owner reaches the store. */
  aliases: string[];
  /** What the record is about, and why that is not a person. Written for the reviewer. */
  about: string;
}

const ADMITTED: Record<string, Admitted> = {
  NP_RETAINED_TRANSFER_SECRET: {
    length: "NP_XFER_RECORD_LEN",
    owner: {
      [`${HUB}/src/np_transfer_secret.c`]: ["np_transfer_secret.h", "np_modref_book.h", "np_warranty_token.h"],
      [`${HUB}/include/np_transfer_secret.h`]: ["np_hub_types.h"],
    },
    aliases: ["np_xfer_hal_store_read", "np_xfer_hal_store_write", "np_xfer_hal_store_discard"],
    about:
      "two random secrets and three flags about the helmet's registration (NP-FW-HUB-001 §6.13 (c)). They name no owner and no wearer, and are drawn by the helmet's TRNG. Kept across a reset by the user's ruling of 2026-12-29 (OI-PRIV-119 Q1 K).",
  },
};

/** R3: the files that stand between the store and the hardware, and why each may name it. */
const SEAMS: Record<string, string> = {
  "firmware/platform/src/np_platform_retained.c": "the device's seams: the partition, and the seal under this helmet's key",
  "firmware/platform_sim/src/np_sim_storage.c": "the twin's seams, which keep nothing",
  "firmware/bootloader/include/np_config.h": "the partition map",
  "firmware/bootloader/include/np_app_key.h": "declares the key",
  "firmware/bootloader/src/np_rpmb_key_saes.c": "defines the key",
};

const stripComments = (s: string): string =>
  s.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*/g, (m) => m.replace(/[^\n]/g, " "));

function sources(root: string, dir = "firmware"): string[] {
  const out: string[] = [];
  for (const e of readdirSync(join(root, dir), { withFileTypes: true })) {
    const p = `${dir}/${e.name}`;
    if (e.isDirectory()) {
      if (p !== "firmware/vendor" && e.name !== "tests" && e.name !== "build") out.push(...sources(root, p));
    } else if (/\.[ch]$/.test(e.name)) out.push(p);
  }
  return out;
}

const sameSet = (a: string[], b: string[]): boolean =>
  a.length === b.length && [...a].sort().join() === [...b].sort().join();

/** Throws when what it must read is missing. */
export function check(root: string, admitted = ADMITTED, definers = Object.keys(SEAMS)): string[] {
  for (const f of [STORE_C, STORE_H]) if (!existsSync(join(root, f))) throw new Error(`${f} not found`);
  const read = (f: string) => stripComments(readFileSync(join(root, f), "utf8"));
  const bad: string[] = [];

  const enumBody = /typedef\s+enum\s*\{([^}]*)\}\s*np_retained_id_t\s*;/.exec(read(STORE_H))?.[1];
  const table = /RECORD_LEN\s*\[\s*NP_RETAINED_COUNT\s*\]\s*=\s*\{([^}]*)\}/.exec(read(STORE_C))?.[1];
  if (enumBody === undefined || table === undefined) throw new Error("the record enum or RECORD_LEN[] was not found");
  const ids = [...enumBody.matchAll(/\b(NP_RETAINED_\w+)/g)].map((m) => m[1]!).filter((n) => n !== "NP_RETAINED_COUNT");
  const rows = new Map([...table.matchAll(/\[\s*(\w+)\s*\]\s*=\s*([^,\n]+)/g)].map((m) => [m[1]!, m[2]!.trim()]));
  if (ids.length === 0 || rows.size === 0) throw new Error("the record list is empty");

  const names = Object.keys(admitted);
  for (const id of new Set([...ids, ...rows.keys()]))
    if (!admitted[id]) bad.push(`R1 ${id}: a record that outlives a factory reset and is not in ADMITTED`);
  for (const id of names) {
    if (!ids.includes(id)) bad.push(`R1 ${id}: admitted, but not in np_retained_id_t`);
    if (rows.get(id) !== admitted[id]!.length)
      bad.push(`R1 ${id}: its row is ${rows.get(id) ?? "missing"}, admitted as ${admitted[id]!.length}`);
  }

  const owners = names.flatMap((n) => Object.keys(admitted[n]!.owner));
  const rules: [RegExp, string[], string][] = [
    [/\bnp_retained_(?:read|write|discard)\b/, owners, "R2"],
    ...names.flatMap((n): [RegExp, string[], string][] =>
      admitted[n]!.aliases.map((a) => [new RegExp(`\\b${a}\\b`), Object.keys(admitted[n]!.owner), "R2"])),
    [/\bnp_retained_hal_\w+|\bnp_app_key_retained\b|\bnp_retained_(?:seal|open)\b|\bNP_RETAINED_(?:LBA_START|SIZE_LBA)\b/, definers, "R3"],
  ];
  for (const f of sources(root)) {
    if (f === STORE_C || f === STORE_H) continue;
    const text = read(f);
    for (const [re, allowed, rule] of rules) {
      const m = re.exec(text);
      if (m && !allowed.includes(f)) bad.push(`${rule} ${f}: names ${m[0]}, which only the retained store and an admitted file may`);
    }
  }

  for (const n of names)
    for (const [f, want] of Object.entries(admitted[n]!.owner)) {
      if (!existsSync(join(root, f))) { bad.push(`R4 ${f}: the owner of ${n} is missing`); continue; }
      const got = [...read(f).matchAll(/^[ \t]*#[ \t]*include[ \t]*(?:"([^"]+)"|<(np_[^>]+)>)/gm)].map((m) => (m[1] ?? m[2])!);
      if (!sameSet([...new Set(got)], want))
        bad.push(`R4 ${f}: includes ${[...new Set(got)].join(", ") || "nothing"}; admitted for ${n}: ${want.join(", ")}`);
    }
  return bad;
}

/** A tree of its own, so the self-test does not depend on this repository: the store, the admitted owners, nothing else. */
function fixture(): Record<string, string> {
  const ids = Object.keys(ADMITTED);
  const out: Record<string, string> = {
    [STORE_H]: `typedef enum {\n${ids.map((n) => `    ${n},\n`).join("")}    NP_RETAINED_COUNT\n} np_retained_id_t;\n`,
    [STORE_C]: `static const uint16_t RECORD_LEN[NP_RETAINED_COUNT] = {\n${ids.map((n) => `    [${n}] = ${ADMITTED[n]!.length},\n`).join("")}};\n`,
  };
  for (const n of ids)
    for (const [f, inc] of Object.entries(ADMITTED[n]!.owner)) out[f] = inc.map((h) => `#include "${h}"\n`).join("");
  return out;
}

function selfTest(): number {
  type Edit = [file: string, from: string | null, to: string];
  const run = (edits: Edit[]): string[] | "threw" => {
    const root = mkdtempSync(join(tmpdir(), "np-retained-"));
    try {
      const tree = fixture();
      for (const [f, from, to] of edits) {
        if (from !== null && !tree[f]?.includes(from)) throw new Error(`self-test fixture: ${JSON.stringify(from)} is not in ${f}`);
        tree[f] = from === null ? to : tree[f]!.replace(from, () => to);
      }
      for (const [f, text] of Object.entries(tree)) {
        mkdirSync(dirname(join(root, f)), { recursive: true });
        writeFileSync(join(root, f), text);
      }
      try { return check(root); } catch { return "threw"; }
    } finally {
      rmSync(root, { recursive: true, force: true });
    }
  };
  const row = "[NP_RETAINED_TRANSFER_SECRET] = NP_XFER_RECORD_LEN,";
  const other = `${HUB}/src/np_other.c`;
  const cases: [string, Edit[], string | null][] = [
    ["a store holding only what was admitted", [], null],
    ["a record added to the enum", [[STORE_H, "    NP_RETAINED_COUNT", "    NP_RETAINED_LAST_USER,\n    NP_RETAINED_COUNT"]], "R1"],
    ["a record added to the table", [[STORE_C, row, `${row}\n    [NP_RETAINED_LAST_USER] = 32,`]], "R1"],
    ["a record that grew", [[STORE_C, row, "[NP_RETAINED_TRANSFER_SECRET] = NP_XFER_RECORD_LEN + 8u,"]], "R1"],
    ["a writer nobody admitted", [[other, null, "void f(void) { (void)np_retained_write(0, 0, 0); }\n"]], "R2"],
    ["the store reached through the transfer secret's seam", [[other, null, "void f(void) { (void)np_xfer_hal_store_write(0, 0); }\n"]], "R2"],
    ["a slot written past the list", [[other, null, "void f(void) { (void)np_retained_hal_slot_write(0, 0, 0); }\n"]], "R3"],
    ["a reset step given the partition", [[other, null, "void f(void) { np_emmc_zero(NP_RETAINED_LBA_START, NP_RETAINED_SIZE_LBA); }\n"]], "R3"],
    ["the seal's key used elsewhere", [[other, null, "void f(uint8_t *k) { (void)np_app_key_retained(k); }\n"]], "R3"],
    ["a record cleared by someone else", [[other, null, "void f(void) { (void)np_retained_discard(0); }\n"]], "R2"],
    ["an owner that includes a person's record", [[`${HUB}/src/np_transfer_secret.c`, '#include "np_modref_book.h"', '#include "np_modref_book.h"\n#include "np_uhdr_profile.h"']], "R4"],
    ["the same through the owner's header", [[`${HUB}/include/np_transfer_secret.h`, '#include "np_hub_types.h"', '#include "np_hub_types.h"\n#include "np_session_log.h"']], "R4"],
    ["a name in a comment only", [[other, null, "/* np_retained_write() is the store's */\n"]], null],
    ["a test that drives the store", [[`${HUB}/tests/np_x_tests.c`, null, "void f(void) { (void)np_retained_hal_slot_write(0, 0, 0); }\n"]], null],
    ["no table to read", [[STORE_C, "RECORD_LEN[NP_RETAINED_COUNT] =", "s_rows[NP_RETAINED_COUNT] ="]], "threw"],
  ];
  let failed = 0;
  for (const [name, edits, want] of cases) {
    const got = run(edits);
    const ok = want === "threw" ? got === "threw"
      : want === null ? got !== "threw" && got.length === 0
      : got !== "threw" && got.length > 0 && got.every((v) => v.startsWith(want));
    if (!ok) failed++;
    console.log(`${ok ? "ok  " : "FAIL"} ${name}${ok ? "" : `: ${JSON.stringify(got)}`}`);
  }
  console.log(failed === 0 ? `self-test: ${cases.length} case(s) passed` : `self-test: ${failed} case(s) FAILED`);
  return failed === 0 ? 0 : 1;
}

if (import.meta.main) {
  if (process.argv.includes("--self-test")) process.exit(selfTest());
  const i = process.argv.indexOf("--root");
  if (i >= 0 && !process.argv[i + 1]) { console.error("--root needs a value"); process.exit(2); }
  const root = resolve(i >= 0 ? process.argv[i + 1]! : join(import.meta.dir, ".."));
  try {
    const bad = check(root);
    for (const b of bad) console.error(b);
    console.log(`scanned: ${sources(root).length} firmware file(s) for ${Object.keys(ADMITTED).length} admitted record(s)`);
    if (bad.length > 0) {
      console.error(`\n${bad.length} violation(s). What outlives a factory reset is a recorded decision: NP-FW-NVRAM-001 §3.6 first, then ADMITTED in scripts/check-retained-store.ts.`);
      process.exit(1);
    }
    console.log(`ok: ${Object.keys(ADMITTED).length} record(s) outlive a factory reset, each admitted by name`);
  } catch (e) {
    console.error(`check-retained-store: ${(e as Error).message}; refusing to pass`);
    process.exit(2);
  }
}
