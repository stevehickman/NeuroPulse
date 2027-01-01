// The repo-root test runner for the shared TypeScript: common/lib and common/types (the code the simulator bundle and
// the Compose browser app's tooling share), the hub-descriptor compiler wrapper, and the simulator's runtime library
// (OI-UI-KMP-05: the React app that used to host this runner is retired; app/NeurOneUI/web is the browser app).
// `bun run vitest run` from the repository root runs everything below.
import { defineConfig } from 'vitest/config';
import { execFileSync } from 'node:child_process';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

const REPO_ROOT = fileURLToPath(new URL('.', import.meta.url));

/**
 * Regenerates common/generated/locales/*.json from the canonical locales/*.json (CLAUDE.md §17) before any test
 * module is resolved: common/lib/i18n.ts imports them as ordinary modules, and they are git-ignored build output.
 * `buildStart` fires under vitest; once per process is enough because canonical cannot change mid-run. The generator
 * is a Bun script, so it is spawned rather than imported. Failing loudly is the point: a silent skip would give a
 * run whose every string is the raw key.
 */
function canonicalLocales() {
  let done = false;
  return {
    name: 'neurone-canonical-locales',
    buildStart() {
      if (done) return;
      done = true;
      try {
        execFileSync('bun', [join(REPO_ROOT, 'scripts', 'sync-locales.ts')], { cwd: REPO_ROOT, stdio: 'inherit' });
      } catch (err) {
        throw new Error(
          `sync-locales failed: locale files could not be generated from locales/*.json. Is bun on PATH? (${(err as Error).message})`,
        );
      }
    },
  };
}

export default defineConfig({
  plugins: [canonicalLocales()],
  test: {
    environment: 'node',
    // common/ and simulator/src hold the tests; neither has a package.json of its own.
    include: ['common/**/*.test.ts', 'simulator/src/**/*.test.ts'],
  },
});
