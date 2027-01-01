/**
 * Tests for the simulator container's host-side launcher (NP-SIM-FW-001 §37; REQ-SIMFW-21 parts (m) and (o)).  Run: bun test simulator/launcher
 * No container is started: the runner is injected, and the image (D-2) is not built.
 */
import { describe, expect, test } from "bun:test";
import { mkdtempSync, readFileSync, rmSync, statSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { CONTAINER_SAVE_DIR, LaunchError, defaultHostSaveDir, dockerArgs, ensureHostSaveDir, main, parseArgs } from "./launch";

const HEADER = join(import.meta.dir, "../../firmware/platform_sim/include/np_sim_save.h");

describe("the launcher", () => {
  // @verifies REQ-SIMFW-21#m
  test("maps a host directory at the container's fixed path every time, and the path is the one the twin checks", () => {
    const fixed = /#define\s+NP_SIM_CONTAINER_SAVE_DIR\s+"([^"]+)"/.exec(readFileSync(HEADER, "utf8"));
    expect(fixed?.[1]).toBe(CONTAINER_SAVE_DIR);
    const args = dockerArgs({ image: "np-sim:test", hostSaveDir: "/home/a/saved", port: 9000 });
    expect(args).toContain(`/home/a/saved:${CONTAINER_SAVE_DIR}`);
    expect(args[args.indexOf("-v") + 1]).toBe(`/home/a/saved:${CONTAINER_SAVE_DIR}`);
    expect(args).toContain("NP_SIM_CONTAINER=1");
    expect(args.at(-1)).toBe("np-sim:test");
    expect(args.some((a) => a.startsWith("NP_SIM_SAVE_DIR="))).toBe(false);   // the directory inside is fixed, never named
  });

  // @verifies REQ-SIMFW-21#o
  test("makes an owner-only default host directory when none is named, before the container starts", async () => {
    const home = mkdtempSync(join(tmpdir(), "np-launch-"));
    try {
      const o = parseArgs(["--image", "np-sim:test"], home);
      expect(o.named).toBe(false);
      expect(o.hostSaveDir).toBe(defaultHostSaveDir(home));
      let existedAtRun = false;
      const rc = await main(["--image", "np-sim:test", "--save-dir", join(home, "elsewhere")], async () => 0, home);
      expect(rc).toBe(2);   // a named directory that does not exist is refused, not made
      const rc2 = await main(["--image", "np-sim:test"], async (cmd) => {
        existedAtRun = statSync(defaultHostSaveDir(home)).isDirectory();
        expect(cmd).toContain(`${defaultHostSaveDir(home)}:${CONTAINER_SAVE_DIR}`);
        return 0;
      }, home);
      expect(rc2).toBe(0);
      expect(existedAtRun).toBe(true);
      expect(statSync(defaultHostSaveDir(home)).mode & 0o777).toBe(0o700);
    } finally {
      rmSync(home, { recursive: true, force: true });
    }
  });

  // @verifies REQ-SIMFW-21#o
  test("a named directory must exist; a relative one is made absolute, and one docker would misread is refused", () => {
    const base = mkdtempSync(join(tmpdir(), "np-launch-"));
    try {
      const o = parseArgs(["--image", "x", "--save-dir", "saved"], base, base);
      expect(o.hostSaveDir).toBe(join(base, "saved"));
      expect(() => ensureHostSaveDir(o.hostSaveDir, true)).toThrow(LaunchError);
      expect(() => parseArgs(["--image", "x", "--save-dir", "/a:b"], base)).toThrow(LaunchError);
      expect(() => parseArgs(["--save-dir", base], base)).toThrow(LaunchError);   // no image: none is built (D-2)
    } finally {
      rmSync(base, { recursive: true, force: true });
    }
  });

  // @verifies REQ-SIMFW-21#f,j
  test("passes a save asked for at launch and a period as launch settings, checked first, and publishes on loopback only", () => {
    const o = parseArgs(["--image", "x", "--save-id", "bench-7", "--retention", "3d", "--port", "9100"], "/h");
    const args = dockerArgs(o);
    expect(args).toContain("NP_SIM_SAVE_ID=bench-7");
    expect(args).toContain("NP_SIM_SAVE_RETENTION=3d");
    expect(args[args.indexOf("-p") + 1]).toBe("127.0.0.1:9100:9100");
    expect(parseArgs(["--image", "x", "--save-id", "x".repeat(228)], "/h").saveId).toBe("x".repeat(228));
    for (const bad of [["--save-id", "a/b"], ["--save-id", "x".repeat(229)], ["--retention", "0d"], ["--retention", "3x"], ["--port", "0"], ["--bogus"]]) {
      expect(() => parseArgs(["--image", "x", ...bad], "/h")).toThrow(LaunchError);
    }
  });
});
