// Review mode, for deciding what to keep. Left out of a --release build and off until someone turns it on.
const KEY = 'neurone-site-review', sections = [...document.querySelectorAll('section[data-file]')];
let state = { on: false, gone: [] };
try { state = { ...state, ...JSON.parse(localStorage.getItem(KEY) ?? '{}') }; } catch { /* storage is optional */ }
const save = () => { try { localStorage.setItem(KEY, JSON.stringify(state)); } catch { /* storage is optional */ } };

document.head.insertAdjacentHTML('beforeend', `<style>
#rv{position:fixed;z-index:8;inset:auto 16px 16px auto;background:#fff;color:#260a0e;border-radius:12px;box-shadow:0 6px 28px #0006;max-width:min(400px,calc(100vw - 32px));font-size:15px}
#rv button,.rv button{background:#0b62a4;color:#fff;border:0;border-radius:8px;padding:10px 16px;font-size:15px}#rv>button{border-radius:12px}
#rv div{padding:16px;border-top:1px solid #ddd}#rv ul{max-height:30vh;overflow:auto;margin:8px 0}#rv li{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:3px 0}#rv li button{padding:6px 12px;background:#eee;color:#260a0e}
.rv{max-width:1240px;margin:0 auto 26px;background:#ffe45c;color:#260a0e;border-radius:10px;padding:14px 18px;display:grid;grid-template-columns:minmax(0,1fr) auto;gap:4px 18px;align-items:center;font-size:15px}.rv p{margin:0;max-width:none}.rv code{font-size:14px;overflow-wrap:anywhere}
</style>`);
const box = document.createElement('aside'); box.id = 'rv'; box.setAttribute('aria-label', 'Review mode'); document.body.append(box);

function draw() {
  document.querySelectorAll('.rv').forEach(x => x.remove());
  for (const s of sections) {
    s.hidden = state.gone.includes(s.dataset.file); if (!state.on) continue;
    const bar = document.createElement('div'); bar.className = 'rv';
    bar.innerHTML = '<div><b></b> <code></code><p></p></div><button type="button">Remove</button>';
    bar.querySelector('b').textContent = s.dataset.name; bar.querySelector('code').textContent = s.dataset.file; bar.querySelector('p').textContent = s.dataset.note;
    bar.querySelector('button').onclick = () => { state.gone.push(s.dataset.file); save(); draw(); };
    s.prepend(bar);
  }
  box.innerHTML = `<button type="button" id="rv-t" aria-expanded="${state.on}">${state.on ? 'Close review' : 'Review sections'}</button>` + (state.on ? `<div>${state.gone.length ? `<b>Removed (${state.gone.length})</b><ul>${state.gone.map((f, i) => `<li><span>${f.replace(/sections\/|\.html/g, '')}</span><button type="button" data-i="${i}">Put back</button></li>`).join('')}</ul><button type="button" id="rv-c">Copy list</button> <span role="status"></span>` : 'Each section shows its file name and what to check. Remove any you don’t want, then copy the list and send it back.'}</div>` : '');
}
box.onclick = async e => {
  const b = e.target.closest('button'); if (!b) return;
  if (b.id === 'rv-t') state.on = !state.on;
  else if (b.id === 'rv-c') { const t = `Remove these website sections:\n${state.gone.join('\n')}`; try { await navigator.clipboard.writeText(t); box.querySelector('[role=status]').textContent = 'Copied'; } catch { box.querySelector('[role=status]').textContent = state.gone.join(', '); } return; }
  else state.gone.splice(+b.dataset.i, 1);
  save(); draw();
};
draw();
