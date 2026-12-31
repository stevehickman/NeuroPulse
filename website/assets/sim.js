// The embedded simulator. The simulator itself is a copy of /simulator and is not changed; the buttons press its own controls.
let frame, box, asked = null;
const PRESETS = [['02-alpha-calm', 'Alpha Calm'], ['01-gamma-focus', 'Gamma Focus'], ['03-deep-sleep', 'Deep Sleep'], ['11-hrv-coherence-training', 'Breathing practice']];

/** Its document once it has loaded the protocol list, or null (also where the browser keeps the frame closed to this page). */
const ready = () => { try { const d = frame.contentDocument; return d?.querySelectorAll('#protocol-select option').length > 5 ? d : null; } catch { return null; } };
const tell = t => { box.querySelector('[role=status]').textContent = t; };

async function start(id, name) {
  tell('Loading…');
  for (let i = 0; i < 80 && !ready(); i++) await new Promise(r => setTimeout(r, 250));
  const d = ready();
  if (!d) return tell(`Choose “${name}” in the Protocol list on the right, then press Start.`);
  const list = d.getElementById('protocol-select'), stop = d.getElementById('btn-stop');
  if (![...list.options].some(o => o.value === id)) return tell('The simulator doesn’t have that protocol.');
  if (!stop.disabled) stop.click();
  list.value = id; list.dispatchEvent(new frame.contentWindow.Event('change', { bubbles: true }));
  d.querySelector('[data-view=inside]').click(); d.getElementById('btn-play').click();
  tell(`Running ${name}. This is the view from inside the helmet.`);
}
export function open(id, name) { asked = [id, name]; }

export function simulator(el) {
  box = el;
  el.innerHTML = `<div class="chips presets" role="group" aria-label="Start a session">${PRESETS.map(([i, n]) => `<button type="button" data-id="${i}">Run ${n}</button>`).join('')}<a class="btn ghost" href="simulator/index.html" target="_blank" rel="noopener">Open full size</a></div><p role="status" class="small">Pick a session, or use the controls inside.</p>
<p class="notice narrow">The simulator needs a wide screen. On a phone, turn it sideways or open it full size on a computer.</p><div class="simbox"><iframe title="NeurOne helmet simulator" src="simulator/index.html" allow="fullscreen"></iframe></div>`;
  frame = el.querySelector('iframe');
  el.querySelector('.presets').onclick = e => { const b = e.target.closest('button'); if (b) start(b.dataset.id, b.textContent.slice(4)); };
  const go = () => { if (asked) { const a = asked; asked = null; start(...a); } };
  addEventListener('page', e => { if (e.detail === 'simulator') go(); }); go();
}
