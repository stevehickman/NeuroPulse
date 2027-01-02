// Renders the website's pictures from render-art.html. Needs Playwright with Chromium and a static server at the repository root:
//   python3 -m http.server 8099   then   node website/tools/render-art.mjs
import { createRequire } from 'node:module';
const { chromium } = createRequire(import.meta.url)('playwright');
const out = new URL('../assets/img/', import.meta.url).pathname, base = process.env.BASE ?? 'http://localhost:8099';
const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
await Promise.all([['inside', 1500, 1300], ['module', 1200, 860]].map(async ([view, w, h]) => {
  const p = await b.newPage({ viewport: { width: w, height: h } });
  p.on('pageerror', e => console.error(view, e.message));
  await p.goto(`${base}/website/tools/render-art.html?view=${view}&w=${w}&h=${h}`);
  await p.waitForFunction(() => document.title === 'ready', null, { timeout: 60000 });
  const url = await p.evaluate(() => document.querySelector('canvas').toDataURL('image/webp', .86));
  (await import('node:fs')).writeFileSync(`${out}helmet-${view}.webp`, Buffer.from(url.split(',')[1], 'base64'));
}));
await b.close();
