// Records which library protocols the simulator lists, and which its validator refuses and why, in data/sim-protocols.json. Same server as render-art.mjs.
import { createRequire } from 'node:module';
import { writeFileSync } from 'node:fs';
const { chromium } = createRequire(import.meta.url)('playwright');
const b = await chromium.launch({ args: ['--use-gl=swiftshader', '--enable-unsafe-swiftshader'] });
const p = await b.newPage({ viewport: { width: 1400, height: 820 } });
let refused = [];
p.on('console', async m => { if (m.text().includes('validator refuses')) refused = await m.args()[1].jsonValue(); });
await p.goto(`${process.env.BASE ?? 'http://localhost:8099'}/simulator/`);
await p.waitForFunction(() => document.querySelectorAll('#protocol-select option').length > 5, null, { timeout: 60000 });
await p.waitForTimeout(3000);
const ids = await p.evaluate(() => [...document.querySelectorAll('#protocol-select option')].map(o => o.value).filter(Boolean));
const why = Object.fromEntries(refused.map(r => [r.protocol, r.messageKey]));
writeFileSync(new URL('../data/sim-protocols.json', import.meta.url), JSON.stringify({ loads: ids.sort(), refused: why }, null, 1) + '\n');
console.log(ids.length, 'listed,', refused.length, 'refused');
await b.close();
