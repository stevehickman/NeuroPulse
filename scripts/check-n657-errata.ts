#!/usr/bin/env bun
/**
 * check-n657-errata.ts — no main-processor source sets a clock field that ST's errata sheet says breaks the part.
 *
 * NP-SW-CI-001 §4.22, OI-FWHUB-72. Source: ST ES0620 Rev 5 (STM32N6xxxx device errata), read 2026-12-23.
 *
 * ── The three faults ────────────────────────────────────────────────────────────────────────────────────────────
 *
 *   ROM-CLOCK  §2.2.22, p. 12. After a software reset the boot ROM can fail if one of its clock selectors was not at
 *              its default value before the reset. ST's workaround is to restore the selectors first. A fault or a
 *              watchdog resets the part with no chance to do that, so the rule here is stronger: never move them.
 *   VSWRST     §2.2.15, p. 9. With the internal converter feeding the core, resetting the backup domain drops the core
 *              voltage, and it does not come back. No workaround.
 *   APB        §2.2.1, p. 7. The APB prescalers do nothing: every APB clock equals AHB. Code that divides one computes
 *              a wrong frequency. ST: keep the fields at 0.
 *
 * ── How ─────────────────────────────────────────────────────────────────────────────────────────────────────────
 *
 * Comments and strings are blanked. A line that names one of the fields, or its register, fails unless the same line of
 * the same file is in ALLOWED with the reason it is safe. Naming is what is checked, not writing: telling a write from
 * a read in C text is guesswork, and there are few enough lines to list. An ALLOWED line that no longer exists fails
 * too, so the list cannot outlive the code it was judged on.
 *
 * It cannot see a register written by a bare address, a field reached through a new alias, or what the boot ROM and
 * ST's vendored files do. New code that needs a selector moved is a design question for OI-FWHUB-72, not a new line here.
 *
 * CI-Kind: gate
 * CI-Self-Test: bun scripts/check-n657-errata.ts --self-test
 * CI-Self-Test-Reads-Tree: it imports the comment stripper of scripts/check-finite-volatile.ts, which a lone copy of this file does not have; every fixture is a string
 * CI-Scans: every .c and .h of the main processor's firmware, tests excluded, for the clock fields of ES0620 §2.2.1, §2.2.15 and §2.2.22
 * CI-Scan-Paths: firmware/application/include/** firmware/application/src/** firmware/bootloader/include/** firmware/bootloader/src/** firmware/cervical_vns/include/** firmware/cervical_vns/src/** firmware/common/include/** firmware/crypto/include/** firmware/crypto/src/** firmware/edf/include/** firmware/edf/src/** firmware/factory_reset/include/** firmware/factory_reset/src/** firmware/hrv_biofeedback/include/** firmware/hrv_biofeedback/src/** firmware/hub_control/include/** firmware/hub_control/modules/** firmware/hub_control/src/** firmware/ota/include/** firmware/ota/src/** firmware/pbm/include/** firmware/pbm/src/** firmware/platform/include/** firmware/platform/src/** firmware/shdr/include/** firmware/shdr/src/** firmware/sloreta_hdtdcs/include/** firmware/sloreta_hdtdcs/src/** firmware/uhdr_key/include/** firmware/uhdr_key/src/** firmware/zone_announce/include/** firmware/zone_announce/src/** scripts/check-n657-errata.ts
 */
import { readdirSync, readFileSync, existsSync } from "fs";
import { join } from "path";
import { stripComments } from "./check-finite-volatile";

/** The directories whose files are compiled for the main processor. NP_SCOPE_N657ERRATA in tooling-ci.yml lists the same. */
const DIRS = [
  "firmware/application/include",
  "firmware/application/src",
  "firmware/bootloader/include",
  "firmware/bootloader/src",
  "firmware/cervical_vns/include",
  "firmware/cervical_vns/src",
  "firmware/common/include",
  "firmware/crypto/include",
  "firmware/crypto/src",
  "firmware/edf/include",
  "firmware/edf/src",
  "firmware/factory_reset/include",
  "firmware/factory_reset/src",
  "firmware/hrv_biofeedback/include",
  "firmware/hrv_biofeedback/src",
  "firmware/hub_control/include",
  "firmware/hub_control/modules",
  "firmware/hub_control/src",
  "firmware/ota/include",
  "firmware/ota/src",
  "firmware/pbm/include",
  "firmware/pbm/src",
  "firmware/platform/include",
  "firmware/platform/src",
  "firmware/shdr/include",
  "firmware/shdr/src",
  "firmware/sloreta_hdtdcs/include",
  "firmware/sloreta_hdtdcs/src",
  "firmware/uhdr_key/include",
  "firmware/uhdr_key/src",
  "firmware/zone_announce/include",
  "firmware/zone_announce/src",
];
/** Not the main processor's own code: another chip, the host simulator, host tests, third-party source. */
const NOT_SCANNED = [
  /^firmware\/safety_mcu\//,
  /^firmware\/eeg_kit\//, // the demonstrator's EEG kit: another chip, an STM32WBA55 (NP-FW-HUB-001 §8.2a)
  /^firmware\/platform_sim\//,
  /^firmware\/[^/]+\/tests\//,
  /^firmware\/vendor\//,
  /^firmware\/crypto\/vendor\//,
];

const RULES: { id: string; re: RegExp; why: string }[] = [
  {
    id: "ROM-CLOCK",
    re: /CCIPR(?:6|7|8|13)(?!\d)|(?:XSPI1|OTGPHY1CKREF|PER|RTC|SDMMC[12]|USART[12]|UART[45])SEL(?![A-Za-z])|__HAL_RCC_(?:XSPI1|USBPHY1|CLKP|RTC|SDMMC[12]|USART[12]|UART[45])_CONFIG/,
    why: "the boot ROM can fail after a software reset if this selector is not at its default (ES0620 §2.2.22)",
  },
  {
    id: "VSWRST",
    re: /VSWRST|__HAL_RCC_BACKUPRESET_FORCE/,
    why: "this reset drops the core voltage for good when the internal converter feeds the core (ES0620 §2.2.15)",
  },
  {
    id: "APB",
    re: /(?<![A-Za-z])PPRE[1245]?(?![A-Za-z0-9])|__HAL_RCC_PCLK[1245]_CONFIG/,
    why: "the APB prescalers do nothing, so a divided APB clock is a wrong figure (ES0620 §2.2.1)",
  },
];

/** One reviewed line, whitespace collapsed, and why it is safe. */
type Allowed = { file: string; line: string; why: string };
const ALLOWED: Allowed[] = [
  {
    file: "firmware/platform/include/np_clock_n657.h",
    line: "#define NP_RCC_PPRE_FIELDS ((7UL << 0) | (7UL << 4) | (7UL << 12) | (7UL << 16))",
    why: "the mask, used only to clear the fields",
  },
  {
    file: "firmware/platform/include/np_clock_n657.h",
    line: "np_clk_modify(o, NP_RCC_CFGR2, NP_RCC_HPRE_FIELD | NP_RCC_PPRE_FIELDS, NP_RCC_HPRE_DIV2);",
    why: "clears all four APB prescalers and sets only AHB's",
  },
  {
    file: "firmware/platform/src/np_platform_clock.c",
    line: "NP_CHECK_BITS(NP_RCC_PPRE_FIELDS, RCC_CFGR2_PPRE1 | RCC_CFGR2_PPRE2 | RCC_CFGR2_PPRE4 | RCC_CFGR2_PPRE5);",
    why: "a compile-time comparison with ST's header",
  },
  {
    file: "firmware/platform/include/np_sdmmc_n657.h",
    line: "#define NP_RCC_CCIPR8 0x0160U",
    why: "the register's offset",
  },
  {
    file: "firmware/platform/include/np_sdmmc_n657.h",
    line: "#define NP_RCC_SDMMC1SEL (3UL << 0)",
    why: "the mask, used only to clear the field",
  },
  {
    file: "firmware/platform/include/np_sdmmc_n657.h",
    line: "#define NP_RCC_SDMMC2SEL (3UL << 4)",
    why: "the mask, used only to clear the field",
  },
  {
    file: "firmware/platform/src/np_emmc_sdmmc.c",
    line: "RCC_REG(CCIPR8); RCC_REG(AHB4ENR); RCC_REG(AHB5ENR); RCC_REG(AHB5RSTR); RCC_REG(AHB5RSTSR);",
    why: "a compile-time comparison with ST's header",
  },
  {
    file: "firmware/platform/src/np_emmc_sdmmc.c",
    line: "SAME(NP_RCC_SDMMC1SEL, RCC_CCIPR8_SDMMC1SEL); SAME(NP_RCC_SDMMC2SEL, RCC_CCIPR8_SDMMC2SEL);",
    why: "a compile-time comparison with ST's header",
  },
  {
    file: "firmware/platform/src/np_emmc_sdmmc.c",
    line: "const uint32_t sel = first ? NP_RCC_SDMMC1SEL : NP_RCC_SDMMC2SEL;",
    why: "picks the mask for the write below",
  },
  {
    file: "firmware/platform/src/np_emmc_sdmmc.c",
    line: "modify(NP_N6_RCC + NP_RCC_CCIPR8, sel, 0U);",
    why: "writes 0, the default",
  },
  {
    file: "firmware/platform/src/np_emmc_sdmmc.c",
    line: "if ((rd(NP_N6_RCC + NP_RCC_CCIPR8) & sel) != 0U ||",
    why: "reads the default back",
  },
];

const squash = (s: string): string => s.replace(/\s+/g, " ").trim();

/** Findings in a set of files, given the reviewed lines. */
export function audit(files: { path: string; text: string }[], allowed: Allowed[]): string[] {
  const out: string[] = [];
  const used = new Set<Allowed>();
  for (const f of files) {
    stripComments(f.text).split("\n").forEach((raw, i) => {
      const hits = RULES.filter((r) => r.re.test(raw));
      if (hits.length === 0) return;
      const line = squash(raw);
      const ok = allowed.find((a) => a.file === f.path && a.line === line);
      if (ok) {
        used.add(ok);
        return;
      }
      for (const r of hits) out.push(`${f.path}:${i + 1}: ${r.id}: \`${line}\` — ${r.why}`);
    });
  }
  for (const a of allowed) {
    if (!used.has(a)) out.push(`${a.file}: ALLOWED names a line that is not there: \`${a.line}\`. Remove it, or judge the new line`);
  }
  return out;
}

const isSource = (p: string): boolean => /\.(?:c|h|S|s|inc)$/.test(p);

/** Main-processor sources outside every scanned directory: a new directory must be added, not silently skipped. */
export function uncovered(paths: string[]): string[] {
  return paths.filter((p) => isSource(p) && !DIRS.some((d) => p.startsWith(`${d}/`)) && !NOT_SCANNED.some((re) => re.test(p)));
}

function walk(root: string, rel: string): string[] {
  const out: string[] = [];
  for (const e of readdirSync(join(root, rel), { withFileTypes: true })) {
    const p = `${rel}/${e.name}`;
    if (e.isDirectory()) out.push(...walk(root, p));
    else out.push(p);
  }
  return out;
}

// ── Self-test ──────────────────────────────────────────────────────────────────────────────────────────────────────

function selfTest(): void {
  const P = "firmware/platform/src/x.c";
  const one = (text: string, allowed: Allowed[] = []): string[] => audit([{ path: P, text }], allowed);
  const cases: { name: string; got: string[]; want: number; says?: string }[] = [
    { name: "a boot ROM selector written through ST's register name fails", got: one("RCC->CCIPR7 = 1U;"), want: 1, says: "ROM-CLOCK" },
    { name: "each boot ROM selector fails by its field name", got: one(["XSPI1SEL", "OTGPHY1CKREFSEL", "PERSEL", "RTCSEL", "SDMMC1SEL", "SDMMC2SEL", "USART1SEL", "USART2SEL", "UART4SEL", "UART5SEL"].map((f) => `x |= RCC_CCIPRx_${f}_0;`).join("\n")), want: 10, says: "ROM-CLOCK" },
    { name: "all four of the registers fail by number", got: one("a(CCIPR6);\na(CCIPR7);\na(CCIPR8);\na(CCIPR13);"), want: 4 },
    { name: "a register the ROM does not use passes", got: one("RCC->CCIPR1 = 1U;\nRCC->CCIPR12 = 1U;\nx = RCC_CCIPR9_SPI1SEL;"), want: 0 },
    { name: "ST's selector macro fails", got: one("__HAL_RCC_USART1_CONFIG(RCC_USART1CLKSOURCE_HSI);"), want: 1, says: "ROM-CLOCK" },
    { name: "a backup-domain reset fails", got: one("RCC->BDCR |= RCC_BDCR_VSWRST;"), want: 1, says: "VSWRST" },
    { name: "ST's macro for that reset fails", got: one("__HAL_RCC_BACKUPRESET_FORCE();"), want: 1, says: "VSWRST" },
    { name: "an APB prescaler fails", got: one("RCC->CFGR2 |= RCC_CFGR2_PPRE1_2;"), want: 1, says: "APB" },
    { name: "the AHB prescaler passes, and so does an unrelated word", got: one("RCC->CFGR2 |= RCC_CFGR2_HPRE_0;\nr = NP_SUPPRESSED;"), want: 0 },
    { name: "a comment and a string pass", got: one('/* VSWRST */ // PERSEL\nputs("CCIPR7");'), want: 0 },
    { name: "a reviewed line passes, whatever its spacing", got: one("  wr(CCIPR8,   0U);", [{ file: P, line: "wr(CCIPR8, 0U);", why: "t" }]), want: 0 },
    { name: "the same line with another value fails, and the stale entry is reported", got: one("wr(CCIPR8, 1U);", [{ file: P, line: "wr(CCIPR8, 0U);", why: "t" }]), want: 2 },
    { name: "a line reviewed in another file fails", got: one("wr(CCIPR8, 0U);", [{ file: "firmware/platform/src/y.c", line: "wr(CCIPR8, 0U);", why: "t" }]), want: 2 },
    { name: "a source directory nobody listed is reported", got: uncovered(["firmware/newmod/src/a.c", "firmware/hub_control/extra/b.h"]), want: 2 },
    { name: "tests, the safety MCU, the simulator, vendored code and build files are not", got: uncovered(["firmware/pbm/tests/a.c", "firmware/safety_mcu/src/a.c", "firmware/platform_sim/src/a.c", "firmware/vendor/x/a.h", "firmware/crypto/vendor/a.c", "firmware/pbm/CMakeLists.txt"]), want: 0 },
  ];
  let wrong = 0;
  for (const c of cases) {
    const ok = c.got.length === c.want && (c.says === undefined || c.got.every((g) => g.includes(c.says!)));
    if (!ok) wrong++;
    console.log(`  ${ok ? "ok  " : "FAIL"} ${c.name}${ok ? "" : ` — got ${JSON.stringify(c.got)}`}`);
  }
  if (wrong > 0) {
    console.error(`check-n657-errata self-test: ${wrong} of ${cases.length} case(s) wrong`);
    process.exit(1);
  }
  console.log(`check-n657-errata self-test: ${cases.length} cases, all correct.`);
}

// ── Entry ──────────────────────────────────────────────────────────────────────────────────────────────────────────

if (import.meta.main) {
  if (process.argv.includes("--self-test")) {
    selfTest();
  } else {
    const root = join(import.meta.dir, "..");
    const problems = DIRS.filter((d) => !existsSync(join(root, d))).map((d) => `${d}: listed in DIRS and does not exist`);
    problems.push(...uncovered(walk(root, "firmware")).map((p) => `${p}: main-processor source outside every directory in DIRS. Add its directory there and to NP_SCOPE_N657ERRATA`));
    const files = DIRS.filter((d) => existsSync(join(root, d)))
      .flatMap((d) => walk(root, d))
      .filter(isSource)
      .map((path) => ({ path, text: readFileSync(join(root, path), "utf8") }));
    problems.push(...audit(files, ALLOWED));
    console.log(`scanned: ${files.length} main-processor source file(s) in ${DIRS.length} directories, ${ALLOWED.length} reviewed line(s)`);
    if (files.length === 0) problems.push("no source file found");
    if (problems.length > 0) {
      for (const p of problems) console.error(`::error::${p}`);
      console.error("See this script's header, NP-SW-CI-001 §4.22 and OI-FWHUB-72. FAIL");
      process.exit(1);
    }
    console.log("No source moves a boot ROM clock selector, resets the backup domain or divides an APB clock. PASS");
  }
}
