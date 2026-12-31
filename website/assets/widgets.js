// Everything drawn from data: protocols, studies, techniques, glossary. The self-contained demos are in demos.js.
import * as demos from './demos.js';
import { simulator, open as openInSimulator } from './sim.js';

export const esc = s => String(s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]);
const cache = {}, get = f => cache[f] ??= fetch(`data/${f}`).then(r => { if (!r.ok) throw new Error(`${f}: ${r.status}`); return f.endsWith('.json') ? r.json() : r.text(); });
const has = id => !!document.getElementById(id);
const chips = (label, items, on) => `<div class="chips" role="group" aria-label="${label}">${items.map(([v, t]) => `<button type="button" data-v="${v}" aria-pressed="${v === on}">${esc(t)}</button>`).join('')}</div>`;
const press = (box, v) => box.querySelectorAll('[data-v]').forEach(b => b.setAttribute('aria-pressed', b.dataset.v === v));

const BLOCK = { pbm_transcranial: 'Light on the scalp', pbm_intranasal: 'Light through the nose', eeg_neurofeedback: 'Brainwave feedback', bes_tacs: 'Brainwave Entrainment', clinical_tacs: 'Alternating current (Pro)', tdcs: 'Cortical Priming', vns_hrv: 'Ear clip and heart rhythm', cervical_vns: 'Neck vagus nerve (Pro)', audio_entrainment: 'Sound', visual_stimulation: 'Goggles', tms: 'Magnetic (Pro)' };
const TECH = { light: 'Light', forty: '40 Hz light and sound', eyes: 'Light for the eyes', neurofeedback: 'Neurofeedback', tacs: 'Alternating current', tdcs: 'Direct current', vns: 'Vagus nerve', hrv: 'Heart-rhythm breathing', sound: 'Sound', tms: 'Magnetic', emdr: 'Eye movement' };
const USES = { pbm_transcranial: 'light', pbm_intranasal: 'light', eeg_neurofeedback: 'neurofeedback', bes_tacs: 'tacs', clinical_tacs: 'tacs', tdcs: 'tdcs', vns_hrv: 'vns', cervical_vns: 'vns', audio_entrainment: 'sound', visual_stimulation: 'eyes', tms: 'tms' };
const RESULT = { positive: 'Found an effect', mixed: 'Mixed', null: 'No clear effect', safety: 'Guidelines' };
const KIND = { rct: 'Controlled trial', review: 'Review of studies', pilot: 'Small or open study', animal: 'Animal or lab study' };

// "302.2mW_cm2" → "302 mW/cm²"; true/false and lists read as words.
const value = v => v.replace(/^\[+|\]+$/g, '').replace(/\], \[/g, '; ').replace(/mW_cm2/g, ' mW/cm²').replace(/uC_cm2/g, ' µC/cm²').replace(/_/g, ' ').replace(/(\d)(nm|Hz|kHz|mA|dB|Nm)\b/g, '$1 $2').replace(/(\d+)m\b/g, '$1 min').replace(/(\d+)s\b/g, '$1 s').replace(/(\d+\.\d) mW/, (_, n) => `${Math.round(n)} mW`);
const say = {
  wavelength: v => v, irradiance: v => v, intensity: v => v, pulse_shape: v => v,
  frequency: (v, b) => v === '0 Hz' ? 'steady' : v, duty_cycle: v => v === '100%' ? '' : `on ${v} of the time`,
  zones: v => v === 'All' ? 'whole head' : v.toLowerCase(), band: v => `${v} rhythm`, channels: v => v === 'all' ? 'all sensors' : `${v} sensors`,
  closed_loop: v => v === 'true' && 'the session adapts to it', eeg_adaptive: v => v === 'true' && 'adapts to your brainwaves',
  binaural_hz: v => `${v} binaural beat`, isochronic_hz: v => `${v} pulsed tone`, noise: v => v !== 'none' && `${v} noise`, volume: v => v, bone_conduction_pacer: v => v === 'true' && 'breathing cue by bone conduction',
  hrv_protocol: v => ({ standalone: 'breathing practice', 'tavns sync': 'timed to your breathing', 'eeg biofeedback': 'with brainwave feedback' })[v] ?? v, breathing_rate: v => `${parseFloat(v)} breaths a minute`,
  electrode_pairs: v => `pads at ${v.replace(/, /g, ' and ')}`, ramp: v => `${v} ramp`, start: v => `starts at ${v}`,
  target: v => `aimed at ${v}`, tms_protocol: v => v, intensity_percent_mt: v => `${v}% of motor threshold`, pulse_count: v => `${v} pulses`, channel_count: v => `${v} pads`,
  mode: v => ({ irlt: 'invisible near-infrared', emdr: 'side-to-side movement' })[v] ?? v, emdr_cadence: v => `${v} side to side`,
};
const settings = s => Object.entries(s).map(([k, v]) => say[k]?.(value(v))).concat(s.interval_on && !/^0/.test(s.interval_off) ? `${value(s.interval_on)} on, ${value(s.interval_off)} off` : '').filter(Boolean).join(', ');

const sheet = p => `<div><h2>${esc(p.name)}</h2><p class="small">${p.minutes} minutes</p></div>${p.about ? `<p class="lead">${esc(p.about)}</p>` : ''}
<ul class="blocks">${p.blocks.map(b => `<li><b>${BLOCK[b.type] ?? esc(b.type)}</b><span>${esc(settings(b.settings))}</span></li>`).join('')}</ul>
${p.refused ? `<p class="notice"><b>The helmet would refuse this today.</b> It asks for a setting that is outside a current limit, or that is waiting on a safety review.</p>` : ''}
${p.dois.length ? `<p>Settings re-created from: ${p.dois.map(d => `<a href="https://doi.org/${esc(d)}">${esc(d)}</a>`).join(', ')}</p>` : ''}
<p>${p.goal ? 'No trial has tested this protocol as a whole.' : 'Re-created from published settings. Nobody has tested it on a NeurOne helmet.'}</p>
<p class="row">${p.simulator && has('simulator') ? `<a class="btn" href="#simulator" data-sim="${esc(p.id)}">Run in the simulator</a>` : ''}${has('research') ? `<a class="btn ghost" href="#research" data-tech="${esc([...new Set(p.blocks.map(b => USES[b.type]))][0] ?? '')}">Studies of these techniques</a>` : ''}</p>`;

function browser(el, all, groups, groupOf, first) {
  let group = 'all', q = '', at = first ?? all[0].id;
  const uid = el.dataset.widget;
  el.innerHTML = `<div class="filters"><div><label for="${uid}-q" class="small">Search by name, technique or setting</label><input id="${uid}-q" type="search" placeholder="Try “40 Hz” or “breath”"></div><div><span class="small">Show</span>${chips('Filter', [['all', 'All'], ...groups], 'all')}</div></div><p class="small" role="status"></p><div class="pick"><div class="list"></div><div class="panel sheet"></div></div>`;
  const list = el.querySelector('.list'), side = el.querySelector('.sheet'), note = el.querySelector('[role=status]');
  const text = p => [p.name, p.about, p.goal, ...p.blocks.flatMap(b => [BLOCK[b.type], settings(b.settings)])].join(' ').toLowerCase();
  const draw = () => {
    const hits = all.filter(p => (group === 'all' || groupOf(p).includes(group)) && q.toLowerCase().split(/\s+/).every(w => text(p).includes(w)));
    if (hits.length && !hits.some(p => p.id === at)) at = hits[0].id;
    note.textContent = hits.length ? `${hits.length} of ${all.length} protocols` : 'Nothing matches. Try a shorter word or show all.';
    list.innerHTML = hits.map(p => `<button type="button" data-v="${esc(p.id)}" aria-pressed="${p.id === at}">${esc(p.name)}<small>${p.minutes} min</small></button>`).join('');
    side.hidden = !hits.length; side.innerHTML = hits.length ? sheet(all.find(p => p.id === at)) : '';
  };
  el.querySelector('input').oninput = e => { q = e.target.value.trim(); draw(); };
  el.querySelector('.chips').onclick = e => { const b = e.target.closest('button'); if (b) { group = b.dataset.v; press(el.querySelector('.chips'), group); draw(); } };
  list.onclick = e => { const b = e.target.closest('button'); if (!b) return; at = b.dataset.v; press(list, at); side.innerHTML = sheet(all.find(p => p.id === at)); if (innerWidth <= 900) side.scrollIntoView({ block: 'start' }); };
  side.onclick = e => { const a = e.target.closest('a'); if (a?.dataset.sim) openInSimulator(a.dataset.sim, all.find(p => p.id === at).name); if (a?.dataset.tech) wanted = a.dataset.tech, dispatchEvent(new Event('tech')); };
  draw();
}

let wanted = '';
const conditions = { pbm: 'Light', tms: 'Magnetic', vns: 'Vagus nerve', tdcs: 'Direct current', tacs: 'Alternating current' };

async function papers(el) {
  const all = await get('papers.json'); let tech = wanted || 'all', res = 'all', more = false; const FEW = 10;
  const inUse = Object.entries(TECH).filter(([k]) => all.some(p => p.technique === k));
  el.innerHTML = `<span class="small">Technique</span>${chips('Technique', [['all', 'All'], ...inUse], tech)}<span class="small">Result</span>${chips('Result', [['all', 'All'], ...Object.entries(RESULT)], res)}<p class="small" role="status"></p><ul class="papers"></ul><button type="button" class="copy"></button>`;
  const [a, b] = el.querySelectorAll('.chips'), ul = el.querySelector('ul'), note = el.querySelector('[role=status]');
  const draw = () => {
    press(a, tech); press(b, res);
    const hits = all.filter(p => (tech === 'all' || p.technique === tech) && (res === 'all' || p.result === res)).sort((x, y) => y.year - x.year);
    note.textContent = hits.length ? `${hits.length} of ${all.length} studies, newest first` : 'No study in our list matches both choices.';
    const btn = el.querySelector('.copy'); btn.hidden = more || hits.length <= FEW; btn.textContent = `Show all ${hits.length} studies`;
    ul.innerHTML = hits.slice(0, more ? 99 : FEW).map(p => `<li><div><span class="tag ${p.result}">${RESULT[p.result]}</span><small>${KIND[p.kind]}<br>${TECH[p.technique]}</small></div><div><p>${esc(p.finding)}</p><small>${esc(p.author)} and others, ${p.year}. <a href="https://doi.org/${esc(p.doi)}">${esc(p.title)}</a>. ${esc(p.journal)}.</small></div></li>`).join('');
  };
  el.querySelector('.copy').onclick = () => { more = true; draw(); };
  a.onclick = e => { const x = e.target.closest('button'); if (x) tech = x.dataset.v, draw(); };
  b.onclick = e => { const x = e.target.closest('button'); if (x) res = x.dataset.v, draw(); };
  addEventListener('tech', () => { tech = wanted || 'all'; res = 'all'; draw(); });
  draw();
}

async function tally(el) {
  const all = await get('papers.json');
  el.innerHTML = `<ul class="tally">${['positive', 'mixed', 'null'].map(r => { const n = all.filter(p => p.result === r).length; return `<li><span><b>${n}</b>${RESULT[r].toLowerCase()}</span><div class="bar ${r}" style="width:${n / all.length * 100 * 1.6}%"></div></li>`; }).join('')}</ul><p class="small" style="margin-top:14px">${all.length} studies in our list, including ${all.filter(p => p.result === 'safety').length} sets of guidelines. We chose them, so this is not a count of the whole field.</p>`;
}

async function verdicts(el) {
  const t = await get('techniques.json');
  el.innerHTML = `<ul class="verdicts">${Object.values(t).filter(x => x.verdict).map(x => `<li><h3>${esc(x.name)}</h3><b>${esc(x.verdict)}</b><p>${esc(x.say)}</p></li>`).join('')}<li><h3>Magnetic stimulation (Pro only)</h3><b>Best supported</b><p>Large controlled trials back it for depression, using clinic machines. NeurOne Pro has not been tested.</p></li></ul>`;
}

// A head in profile with each part of the helmet as its own group.
const head = `<svg viewBox="0 0 400 420" role="img" aria-label="A head in profile wearing the helmet. The part you choose is highlighted.">
<path d="M118 400c4-34 2-54-10-74-24-10-40-20-42-40-1-12 6-18 2-26-6-8-22-10-22-20 0-9 18-26 22-44C70 110 120 60 200 60c86 0 140 56 140 134 0 62-34 92-42 128-6 28-4 52 2 78z" fill="light-dark(#e9c9c0,#6d4540)"/>
<path d="M58 176C62 88 122 34 202 34c96 0 160 66 160 158 0 34-8 60-20 82l-34-16c10-20 16-40 16-64 0-70-52-116-122-116-62 0-104 34-112 98z" fill="light-dark(#fff,#efe5e2)" stroke="light-dark(#a37a77,#150709)" stroke-width="2"/>
<g data-p="modules" fill="#ff3b2e">${[[98, 128, -50], [130, 95, -32], [170, 76, -13], [213, 73, 5], [256, 84, 25], [291, 111, 47], [314, 148, 68], [325, 192, 88]].map(([x, y, r]) => `<rect x="${x - 17}" y="${y - 7}" width="34" height="13" rx="3" transform="rotate(${r} ${x} ${y})"/>`).join('')}</g>
<g data-p="sensors"><path d="M96 160Q150 96 215 98T312 210" fill="none" stroke="#3a9ff0" stroke-width="3"/>${[[96, 160], [130, 122], [172, 102], [216, 98], [259, 112], [290, 143], [306, 177], [312, 210]].map(([x, y]) => `<circle cx="${x}" cy="${y}" r="8" fill="#3a9ff0"/>`).join('')}</g>
<g data-p="pads" fill="#c9261c"><rect x="104" y="136" width="36" height="17" rx="8" transform="rotate(-42 122 144)"/><rect x="276" y="158" width="36" height="17" rx="8" transform="rotate(62 294 166)"/></g>
<g data-p="goggles"><path d="M52 186q-8 22 2 46 10 12 40 6 16-4 18-26t-10-30q-30-8-50 4z" fill="#26080c" stroke="#ff3b2e" stroke-width="3"/><path d="M112 206 206 214" stroke="#26080c" stroke-width="9"/><g fill="#ff7568">${[64, 76, 88, 100].map(x => `<circle cx="${x}" cy="201" r="3"/><circle cx="${x}" cy="215" r="3"/>`).join('')}</g></g>
<g data-p="audio"><path d="M206 92V196" stroke="#26080c" stroke-width="7" opacity=".5"/><ellipse cx="214" cy="236" rx="31" ry="40" fill="#26080c"/><ellipse cx="214" cy="236" rx="18" ry="26" fill="none" stroke="#ff7568" stroke-width="3"/></g>
<g data-p="ear"><path d="M196 276q20 16 36 0" fill="none" stroke="#3a9ff0" stroke-width="9" stroke-linecap="round"/><path d="M214 285q4 60 52 104" fill="none" stroke="#26080c" stroke-width="4"/><circle cx="214" cy="284" r="7" fill="#ff3b2e"/></g>
<g data-p="nose"><path d="M56 252q-26 8-24 40 4 48 60 100" fill="none" stroke="#26080c" stroke-width="5"/><circle cx="57" cy="251" r="8" fill="#ff3b2e"/></g></svg>`;

async function techniques(el) {
  const t = await get('techniques.json'); let at = 'light';
  el.innerHTML = `<div class="tech"><div class="list">${Object.entries(t).map(([k, x]) => `<button type="button" data-v="${k}" aria-pressed="false">${esc(x.name)}</button>`).join('')}</div><div>${head}</div><div class="sheet" aria-live="polite"></div></div>`;
  const draw = () => {
    const x = t[at]; press(el, at);
    el.querySelectorAll('[data-p]').forEach(g => g.classList.toggle('off', g.dataset.p !== x.part));
    el.querySelector('.sheet').innerHTML = `<h3 style="font-size:26px">${esc(x.name)}</h3><p>${x.dir === 'read' ? '<b class="read">Reads</b>' : x.dir === 'send' ? '<b class="send">Sends</b>' : '<b class="read">Reads</b> and <b class="send">sends</b>'}</p><p>${esc(x.does)}</p><p><b>What you’d feel.</b> ${esc(x.feel)}</p><p><b>Built-in limit.</b> ${esc(x.limit)}</p>${has('research') ? '<p><a href="#research">See the studies</a></p>' : ''}`;
  };
  el.onclick = e => { const b = e.target.closest('button'), a = e.target.closest('a'); if (b) at = b.dataset.v, draw(); if (a) wanted = t[at].evidence, dispatchEvent(new Event('tech')); };
  draw();
}

export const widgets = {
  ...demos, simulator, papers, tally, verdicts, techniques,
  protocols: async el => browser(el, (await get('protocols.json')).filter(p => p.goal), [['focus', 'Focus'], ['calm', 'Relaxation'], ['sleep', 'Sleep'], ['eyes', 'Eyes'], ['everything', 'Everything']], p => [p.goal], '02-alpha-calm'),
  clinical: async el => browser(el, (await get('protocols.json')).filter(p => !p.goal), Object.entries(conditions), p => [p.id.split('-')[2] in conditions ? p.id.split('-')[2] : p.id.includes('tcvns') ? 'vns' : '']),
  sample: async el => {
    const t = await get('sample.txt'); el.innerHTML = '<pre tabindex="0"><code></code></pre><button type="button" class="copy">Copy</button>'; el.querySelector('code').textContent = t;
    el.querySelector('button').onclick = async e => { try { await navigator.clipboard.writeText(t); e.target.textContent = 'Copied'; } catch { e.target.textContent = 'Select the text to copy it'; } };
  },
  glossary: async el => { const g = await get('glossary.json'); el.innerHTML = `<dl class="gloss">${Object.entries(g).map(([k, v]) => `<div><dt>${esc(k)}</dt><dd>${esc(v)}</dd></div>`).join('')}</dl>`; },
};
