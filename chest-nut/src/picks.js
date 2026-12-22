// The Items tab of the dev panel: every art/l_<group>_<name>.png (tools/loot.py) on bag cells, to pick
// favorites from. None of these are in the game yet.
const PICKS_KEY = 'chestnut.picks', PICK_GROUPS = [['gem', 'Gems'], ['skull', 'Skulls'], ['coin', 'Coins'], ['vial', 'Vials'], ['mat', 'Materials']];
const pickable = Object.keys(FILES).filter(k => k.startsWith('l_')), pickName = k => k.split('_').slice(2).join(' ');
let picks = new Set(), pickBig = 2;
try { const o = JSON.parse(localStorage.getItem(PICKS_KEY)); if (o) { picks = new Set([].concat(o.picks).filter(k => pickable.includes(k))); if (o.big === 1 || o.big === 3) pickBig = o.big; } } catch {}
const pickPage = devEl.querySelector('[data-page=items]');
pickPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="list">${PICK_GROUPS.map(([g, name]) => { const of = pickable.filter(k => k.startsWith(`l_${g}_`)); return `<h4>${name} (${of.length})</h4><div class="cells">${of.map(k => `<button data-pick="${k}" title="${pickName(k)}" aria-label="${pickName(k)}"><img src="${url(k)}" alt=""></button>`).join('')}</div>`; }).join('')}</div>
  <p></p><div class="caps"><button data-pickcopy>Copy my picks</button><button data-pickclear>Clear picks</button></div>`;
function drawPicks(over) {
  pickPage.style.setProperty('--big', pickBig);
  for (const b of pickPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === pickBig);
  for (const b of pickPage.querySelectorAll('[data-pick]')) b.setAttribute('aria-pressed', picks.has(b.dataset.pick));
  pickPage.querySelector('p').textContent = over ? pickName(over) : picks.size ? `${picks.size} of ${pickable.length} picked` : 'Click the ones you like.';
}
pickPage.addEventListener('pointerover', e => drawPicks(e.target.closest('[data-pick]')?.dataset.pick));
pickPage.addEventListener('pointerleave', () => drawPicks());
pickPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d) return;
  if (d.pick) { if (!picks.delete(d.pick)) picks.add(d.pick); }
  if (d.big) pickBig = +d.big;
  if ('pickclear' in d) picks.clear();
  if ('pickcopy' in d) {
    const t = 'Chest Nut picks: ' + (PICK_GROUPS.map(([g, name]) => [name, pickable.filter(k => picks.has(k) && k.startsWith(`l_${g}_`)).map(pickName)]).filter(x => x[1].length).map(([n, l]) => `${n}: ${l.join(', ')}`).join('. ') || 'none');
    navigator.clipboard.writeText(t).then(() => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy my picks'; }, 1500); }, () => prompt('Copy this:', t));
  }
  try { localStorage.setItem(PICKS_KEY, JSON.stringify({ picks: [...picks], big: pickBig })); } catch {}
  drawPicks(d.pick);
});
drawPicks();
