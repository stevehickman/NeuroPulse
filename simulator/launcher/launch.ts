#!/usr/bin/env bun
/**
 * The host-side launcher for the simulator's container (NP-SIM-FW-001 §37; REQ-SIMFW-21 parts (m) and (o); D-2).
 *
 * What it does, and only this, because what else a launcher does is not decided (OI-SIMFW-05):
 *   - it maps a host directory for saved copies at the container's fixed path every time it creates the container, whether or not a save
 *     is ever asked for (part (m)), so a copy a person keeps is on the host and not lost with the container (part (h));
 *   - when the person names no host directory it makes a default one, owner-only, before the container starts (part (o));
 *   - it tells the twin it runs in a container (NP_SIM_CONTAINER=1), so the twin checks the mapping and stops if it is missing (part (o));
 *   - it passes a save asked for at launch (--save-id) and a retention period (--retention) to the twin as the launch settings they are
 *     (parts (f), (j)); neither reaches the twin as a client command;
 *   - it publishes the server's port on the host's loopback address only (REQ-SIMFW-28 (c)), never on every interface.
 *
 * The container image is not built (D-2), so the image is an argument and nothing here names one.
 *
 * Usage: bun simulator/launcher/launch.ts --image <ref> [--save-dir <host dir>] [--save-id <id>] [--retention <n><s|m|h|d|w>] [--port <n>]
 *        [--dry-run]
 */
import { mkdirSync, statSync } from "node:fs";
import { homedir } from "node:os";
import { isAbsolute, join, resolve } from "node:path";

/** The fixed save path inside the container: NP_SIM_CONTAINER_SAVE_DIR in np_sim_save.h, which the test checks this against. PROVISIONAL:
 * the path's name is open (OI-SIMFW-05). */
export const CONTAINER_SAVE_DIR = "/neurone/saved";

/** The host directory made when the person names none. PROVISIONAL: where the launcher's default directory is is open (OI-SIMFW-05). */
export function defaultHostSaveDir(home: string = homedir()): string {
  return join(home, "NeurOneSim", "saved");
}

/** The server's port (simulator/server/index.js, NP_SIM_PORT's default). */
export const SERVER_PORT = 9000;

/** The characters and length the twin takes for an id (np_sim_save.h NP_SIM_SAVE_ID_MAX: 255 - 6 ".npsim" - 1 "-" - 20 the time, accepted by
 * the principal 2026-12-13; valid_id); refused here first so a bad one never starts a container. */
const SAVE_ID = /^[A-Za-z0-9_-]{1,228}$/;
/** The form the twin takes for a period (np_sim_save.c, parse_retention). */
const RETENTION = /^[1-9][0-9]*[smhdw]$/;

export interface LaunchOptions {
  image: string;
  hostSaveDir: string;
  saveId?: string;
  retention?: string;
  port: number;
}

export class LaunchError extends Error {}

/** The arguments to `docker`, from options already checked.  The save mapping is always there (part (m)). */
export function dockerArgs(o: LaunchOptions): string[] {
  const args = [
    "run", "--rm",
    "-e", "NP_SIM_CONTAINER=1",
    "-v", `${o.hostSaveDir}:${CONTAINER_SAVE_DIR}`,
    "-p", `127.0.0.1:${o.port}:${o.port}`,
  ];
  if (o.saveId !== undefined) args.push("-e", `NP_SIM_SAVE_ID=${o.saveId}`);
  if (o.retention !== undefined) args.push("-e", `NP_SIM_SAVE_RETENTION=${o.retention}`);
  args.push(o.image);
  return args;
}

/** Reads the command line into checked options.  The host directory is made absolute: docker takes a relative one as a volume name. */
export function parseArgs(argv: string[], home: string = homedir(), cwd: string = process.cwd()): LaunchOptions & { dryRun: boolean; named: boolean } {
  const take = (i: number, flag: string): string => {
    const v = argv[i + 1];
    if (v === undefined || v.startsWith("--")) throw new LaunchError(`${flag} needs a value`);
    return v;
  };
  let image: string | undefined, dir: string | undefined, saveId: string | undefined, retention: string | undefined;
  let port = SERVER_PORT, dryRun = false;
  for (let i = 0; i < argv.length; i++) {
    switch (argv[i]) {
      case "--image": image = take(i, "--image"); i++; break;
      case "--save-dir": dir = take(i, "--save-dir"); i++; break;
      case "--save-id": saveId = take(i, "--save-id"); i++; break;
      case "--retention": retention = take(i, "--retention"); i++; break;
      case "--port": {
        const v = take(i, "--port");
        i++;
        if (!/^[0-9]+$/.test(v) || Number(v) < 1 || Number(v) > 65535) throw new LaunchError("--port must be an integer 1-65535");
        port = Number(v);
        break;
      }
      case "--dry-run": dryRun = true; break;
      default: throw new LaunchError(`unknown argument ${JSON.stringify(argv[i])}`);
    }
  }
  if (image === undefined || image === "") throw new LaunchError("--image is required: the container image is not built yet (D-2)");
  if (saveId !== undefined && !SAVE_ID.test(saveId)) throw new LaunchError("--save-id must be 1 to 228 of A-Z a-z 0-9 _ -");
  if (retention !== undefined && !RETENTION.test(retention)) throw new LaunchError("--retention must be a whole number, at least one, then s, m, h, d or w");
  const named = dir !== undefined;
  const hostSaveDir = named ? (isAbsolute(dir!) ? dir! : resolve(cwd, dir!)) : defaultHostSaveDir(home);
  if (hostSaveDir.includes(":")) throw new LaunchError("the save directory's path may not hold a colon: docker reads it as a separator");
  return { image, hostSaveDir, saveId, retention, port, dryRun, named };
}

/** Part (o): the host directory exists before the container does.  A default one is made owner-only; a named one must already exist, so a
 * mistyped path is refused and not made. */
export function ensureHostSaveDir(dir: string, named: boolean): void {
  if (!named) mkdirSync(dir, { recursive: true, mode: 0o700 });
  let isDir = false;
  try { isDir = statSync(dir).isDirectory(); } catch { isDir = false; }
  if (!isDir) throw new LaunchError(`the save directory ${dir} does not exist or is not a directory`);
}

export async function main(argv: string[], run: (cmd: string[]) => Promise<number> = runDocker, home: string = homedir()): Promise<number> {
  let o: ReturnType<typeof parseArgs>;
  try {
    o = parseArgs(argv, home);
    ensureHostSaveDir(o.hostSaveDir, o.named);
  } catch (e) {
    if (!(e instanceof LaunchError)) throw e;
    console.error(`launch: ${e.message}`);
    return 2;
  }
  const cmd = ["docker", ...dockerArgs(o)];
  console.error(`launch: saved copies go to ${o.hostSaveDir} (in the container: ${CONTAINER_SAVE_DIR})`);
  if (o.dryRun) { console.log(cmd.join(" ")); return 0; }
  return run(cmd);
}

async function runDocker(cmd: string[]): Promise<number> {
  const p = Bun.spawn(cmd, { stdio: ["inherit", "inherit", "inherit"] });
  return p.exited;
}

if (import.meta.main) {
  process.exit(await main(process.argv.slice(2)));
}
