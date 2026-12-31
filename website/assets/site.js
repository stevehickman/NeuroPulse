// Page switching, the menu, the sign-up mock-up, and loading each interactive part the first time its page is opened.
import { widgets } from './widgets.js';

const pages = [...document.querySelectorAll('main.page')], menu = document.getElementById('menu'), nav = document.getElementById('nav');
const base = document.title;

function show(first) {
  const id = location.hash.slice(1), target = id ? document.getElementById(id) : null;
  const page = target?.closest('main.page') ?? pages[0];
  for (const p of pages) p.hidden = p !== page;
  for (const a of nav.querySelectorAll('a')) a.hash === '#' + page.id ? a.setAttribute('aria-current', 'page') : a.removeAttribute('aria-current');
  menu.setAttribute('aria-expanded', 'false'); nav.classList.remove('open');
  document.title = page === pages[0] ? base : `${page.dataset.title} – NeurOne`;
  for (const el of page.querySelectorAll('[data-widget]:not([data-on])')) {
    el.dataset.on = '';
    Promise.resolve().then(() => widgets[el.dataset.widget](el)).catch(e => { console.error(e); el.textContent = 'This part couldn’t load. Try reloading the page.'; });
  }
  dispatchEvent(new CustomEvent('page', { detail: page.id }));
  if (target && target !== page) target.scrollIntoView(); else if (!first || id) scrollTo(0, 0);
}
addEventListener('hashchange', () => show(false));
// Pressing a link to the page already open should still go there.
document.addEventListener('click', e => { const a = e.target.closest('a[href^="#"]'); if (a && !a.dataset.skip && a.hash === location.hash) show(false); });
menu.onclick = () => menu.setAttribute('aria-expanded', nav.classList.toggle('open'));
document.querySelector('[data-skip]').onclick = e => { e.preventDefault(); const m = pages.find(p => !p.hidden); m.tabIndex = -1; m.focus(); };

const form = document.getElementById('signup');
form?.addEventListener('submit', e => {
  e.preventDefault(); form.reset();
  document.getElementById('f-msg').textContent = 'This is a draft, so nothing was sent or stored. When the site is live, this will add you to the list.';
});
show(true);
