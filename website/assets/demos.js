// Small teaching demos that need no data: the feedback loop, the safety chain, the fit checker, the setup guide and "who can see what".
const calm = matchMedia('(prefers-reduced-motion: reduce)');
const pressed = (box, b) => box.querySelectorAll('button').forEach(x => x.setAttribute('aria-pressed', x === b));

export function loop(el) {
  el.innerHTML = `<div class="loop"><svg role="img" aria-label="Two lines over time: how settled the reading is, in blue, and how much light is sent, in red."></svg>
<div class="panel"><button type="button" class="btn" id="loop-hit">Distract the wearer</button>
<label for="loop-on" style="display:flex;gap:10px;align-items:center;min-height:44px"><input type="checkbox" id="loop-on" checked> Let the helmet respond</label>
<div><label for="loop-goal">Goal: <output id="loop-g">70</output>%</label><input type="range" id="loop-goal" min="50" max="85" value="70"></div>
<p class="say" role="status"></p></div></div>
<p class="small" style="margin-top:14px">A simplified model with made-up numbers, to show the idea. No study has yet shown that light which adapts to brainwaves works better than light that doesn’t.</p>`;
  const svg = el.querySelector('svg'), say = el.querySelector('.say'), N = 260, CAP = .85, trace = [];
  let c = .6, light = .4, hit = 0, on = true, goal = .7, last = '';
  const step = () => {
    hit *= .982;
    const want = on ? Math.max(0, Math.min(CAP, light + (goal - c) * .045)) : light + (.4 - light) * .05;
    light = want; c += (.38 + light * .55 - hit - c) * .05 + (Math.random() - .5) * .02; c = Math.max(.04, Math.min(.98, c));
    trace.push([c, light]); if (trace.length > N) trace.shift();
  };
  const draw = () => {
    const w = svg.clientWidth || 600, h = svg.clientHeight || 340, L = 14, R = 14, y = v => h - 26 - v * (h - 62), x = i => L + i / (N - 1) * (w - L - R);
    const line = k => trace.map((t, i) => `${i ? 'L' : 'M'}${x(i).toFixed(1)} ${y(t[k]).toFixed(1)}`).join('');
    svg.setAttribute('viewBox', `0 0 ${w} ${h}`);
    svg.innerHTML = `<path d="M${L} ${y(CAP)}H${w - R}" stroke="var(--send)" stroke-dasharray="3 6"/><text x="${w - R}" y="${y(CAP) - 8}" text-anchor="end" fill="var(--send)">Light limit</text>
<path d="M${L} ${y(goal)}H${w - R}" stroke="var(--read)" stroke-dasharray="3 6"/><text x="${L}" y="${y(goal) - 8}" fill="var(--read)">Goal</text>
<path d="${line(0)}" fill="none" stroke="var(--read)" stroke-width="3" stroke-linejoin="round"/><path d="${line(1)}" fill="none" stroke="var(--send)" stroke-width="4"/>
<text x="${L}" y="${h - 9}" fill="var(--read)">Reading: how settled</text><text x="${w - R}" y="${h - 9}" text-anchor="end" fill="var(--send)">Light sent</text>`;
    const m = !on ? 'The helmet is playing a fixed programme. It can’t tell that anything has changed.' : light > CAP - .02 ? 'The reading is still below the goal, but the light has reached its limit. It won’t go higher.' : c < goal - .1 ? 'The reading has dropped, so the helmet sends more light.' : c > goal + .07 ? 'The reading is above the goal, so the helmet eases off.' : 'Close to the goal. The helmet holds steady.';
    if (m !== last) say.textContent = last = m;
  };
  const run = n => { while (n--) step(); draw(); };
  run(N);
  el.querySelector('#loop-hit').onclick = () => { hit = Math.min(.75, hit + .5); if (calm.matches) run(130); };
  el.querySelector('#loop-on').onchange = e => { on = e.target.checked; if (calm.matches) run(130); };
  el.querySelector('#loop-goal').oninput = e => { goal = e.target.value / 100; el.querySelector('#loop-g').textContent = e.target.value; calm.matches ? run(130) : draw(); };
  new ResizeObserver(draw).observe(svg);
  setInterval(() => { if (!calm.matches && !document.hidden && svg.offsetParent !== null) run(1); }, 60);
}

const FAULTS = [
  ['The main software crashes', ['bad', 'Stopped. No check-in signal.'], ['good', 'No check-in for 1.5 seconds. Cuts power.'], 'The main processor has to check in every 200 milliseconds. After 1.5 seconds of silence the safety processor switches all stimulation off, in under a twentieth of a second.'],
  ['The ear clip slips off', ['', 'Session running.'], ['good', 'Contact lost. Holds the ear channel off.'], 'Ear stimulation needs confirmed contact. Without it, that channel stays off.'],
  ['Someone sends a tampered protocol', ['good', 'Signature doesn’t match. Refuses it.'], ['good', 'Nothing was approved, so everything stays off.'], 'Every protocol is signed by the app. If one byte has changed, the helmet won’t load it.'],
  ['A protocol asks for too much light', ['good', 'Over the limit. Refuses the whole protocol.'], ['good', 'Holds the limits itself, too.'], 'The helmet doesn’t turn the light down to fit, because that would be a different protocol from the one you chose. It refuses and tells you why.'],
  ['A light module gets hot', ['', 'Session running.'], ['good', 'Temperature sensor trips. Dims that module.'], 'Each module has its own sensor, and the hardware cuts its current before skin reaches 42 °C.'],
  ['The room is 32 °C', ['good', 'Too warm. Light won’t start.'], ['good', 'Light stays off.'], 'Above 30 °C the modules can’t shed heat well enough, so there is no light at all.'],
  ['A protocol asks for 10 Hz flicker', ['good', 'Refuses the goggles.'], ['good', 'Goggles stay off.'], 'Flicker between 1 and 65 times a second can trigger seizures in some people. Until we’ve built a detector for that, the goggles won’t do it.'],
];
function broke(el) {
  el.innerHTML = `<div class="chips" role="group" aria-label="Faults">${FAULTS.map((f, i) => `<button type="button" data-i="${i}" aria-pressed="false">${f[0]}</button>`).join('')}</div><ol class="chain"></ol><p class="says" role="status"></p><p class="small">This is how the helmet is designed to behave. It will be tested on real hardware before anyone wears one.</p>`;
  const draw = i => {
    const f = FAULTS[i], off = i !== 1 && i !== 4;
    el.querySelector('.chain').innerHTML = `<li class="${f[1][0]}"><b>Main processor</b><span>${f[1][1]}</span></li><li class="${f[2][0]}"><b>Safety processor</b><span>${f[2][1]}</span></li><li class="off"><b>Stimulation</b><span>${off ? 'Off' : i === 1 ? 'Ear channel off, the rest continues' : 'That module dimmed'}</span></li>`;
    el.querySelector('.says').textContent = f[3];
  };
  el.onclick = e => { const b = e.target.closest('button'); if (b) pressed(el, b), draw(+b.dataset.i); };
  pressed(el, el.querySelector('button')); draw(0);
}

function fit(el) {
  el.innerHTML = `<div class="panel fit"><label for="fit-n">Distance around your head</label><div class="unit"><input id="fit-n" type="number" inputmode="decimal" value="57" step="0.5"><select id="fit-u" aria-label="Unit"><option value="1">cm</option><option value="2.54">inches</option></select></div><output role="status" for="fit-n fit-u"></output><div class="track"><i></i></div><div class="ends"><span>52 cm</span><span>62 cm</span></div><p class="small" style="margin-top:14px">Measure just above your eyebrows and ears, around the widest part at the back.</p></div>`;
  const n = el.querySelector('input'), u = el.querySelector('select');
  const draw = () => {
    const cm = n.value * u.value, t = !(cm >= 40 && cm <= 80) ? 'Enter a size between 40 and 80 cm (16 to 31 inches).' : cm < 52 ? 'Smaller than the design range. A snug fit is unlikely.' : cm > 62 ? 'Larger than the design range. It probably won’t fit.' : cm < 53 || cm > 61 ? 'Inside the design range, but near the edge.' : 'Inside the design range.';
    el.querySelector('output').textContent = t; el.querySelector('i').style.left = Math.max(2, Math.min(98, 25 + (cm - 52) * 5)) + '%';
  };
  n.oninput = draw; u.onchange = () => { n.value = u.value === '1' ? Math.round(n.value * 2.54 * 2) / 2 : Math.round(n.value / 2.54 * 4) / 4; draw(); };
  draw();
}

const WANT = [
  ['See my own brainwaves and train with them', 'Core', 'Brainwave sensing and neurofeedback only. It listens and sends nothing.'],
  ['Add light and guided breathing', 'Home Lite', 'Light modules, brainwave sensing and the ear clip.'],
  ['Use everything Home can do', 'Home Standard', 'All eight techniques. This is the setup most of the library is written for.'],
  ['Everything, plus lenses that darken by themselves', 'Home Premium', 'Home Standard with electronic lenses and a longer warranty.'],
  ['Use it with patients or in a study', 'NeurOne Pro', 'A separate prescription device, still in development and not for sale.'],
];
function chooser(el) {
  el.innerHTML = `<div class="pick"><div class="list">${WANT.map((w, i) => `<button type="button" data-i="${i}" aria-pressed="false">${w[0]}</button>`).join('')}</div><div class="panel sheet" aria-live="polite"></div></div>`;
  const draw = i => { el.querySelector('.sheet').innerHTML = `<p class="small">Look at</p><h3 style="font-size:32px">${WANT[i][1]}</h3><p class="lead">${WANT[i][2]}</p>`; };
  el.onclick = e => { const b = e.target.closest('button'); if (b) pressed(el, b), draw(+b.dataset.i); };
  pressed(el, el.querySelectorAll('button')[2]); draw(2);
}

const WHO = { you: 'You', doc: 'A clinician you approve', study: 'A study you join', us: 'NeurOne' };
const SEE = [ // y = yes, n = never, else the condition
  ['Brainwave recordings', 'y', 'If you approve a plan that includes them', 'n', 'n'],
  ['Heart rhythm', 'y', 'Only with the fullest plan', 'n', 'n'],
  ['When you used it', 'y', 'If you approve', 'Rounded to a week or more', 'n'],
  ['Which protocols you ran', 'y', 'If you approve', 'Only the type', 'n'],
  ['Neurofeedback scores', 'y', 'If you approve a plan that includes them', 'If the study asks and you agree', 'n'],
  ['Your name', 'y', 'They already know you', 'n', 'Only if you register a warranty'],
  ['Module temperatures and faults', 'If you own the helmet', 'If the clinic owns the helmet', 'n', 'Only if the helmet is registered'],
];
function who(el) {
  el.innerHTML = `<div class="chips" role="group" aria-label="Who is looking">${Object.entries(WHO).map(([k, t]) => `<button type="button" data-k="${k}" aria-pressed="false">${t}</button>`).join('')}</div><table class="whos"><tbody></tbody></table>`;
  const draw = k => { const i = Object.keys(WHO).indexOf(k) + 1; el.querySelector('tbody').innerHTML = SEE.map(r => `<tr><td>${r[0]}</td><td>${r[i] === 'y' ? '<mark class="yes">Yes</mark>' : r[i] === 'n' ? '<mark class="no">Never</mark>' : `<span class="tag mixed" style="font-weight:400">${r[i]}</span>`}</td></tr>`).join(''); };
  el.onclick = e => { const b = e.target.closest('button'); if (b) pressed(el, b), draw(b.dataset.k); };
  pressed(el, el.querySelector('[data-k=us]')); draw('us');
}
export { broke as break, fit, chooser, who };
