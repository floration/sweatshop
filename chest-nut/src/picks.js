// The Items tab of the dev panel: every art/l_<group>_<name>.png (tools/loot.py, tools/wear.py) on bag cells,
// to pick favorites from. Chests don't drop these yet, but they can be dragged into the bag (gear.js, game.js). Group, title, bag cells across and down.
const PICKS_KEY = 'chestnut.picks', PICK_GROUPS = [
  ['dagger', 'Daggers', 1, 2], ['sword', 'Swords', 1, 3], ['bigsword', 'Big swords', 2, 3], ['leather', 'Leather armor', 2, 3], ['metal', 'Metal armor', 2, 3], ['robe', 'Robes', 2, 3],
  ['helmet', 'Helmets', 2, 2], ['ring', 'Rings', 1, 1], ['amulet', 'Amulets', 1, 1], ['belt', 'Belts', 2, 1], ['shoes', 'Shoes', 2, 2], ['smallshield', 'Small shields', 2, 2], ['largeshield', 'Large shields', 2, 3],
  ['gem', 'Gems', 1, 1], ['jewel', 'Jewels', 1, 1], ['card', 'Playing cards', 1, 1], ['scroll', 'Scrolls', 1, 1], ['book', 'Books', 2, 2], ['cube', 'Cubes and boxes', 2, 2], ['doll', 'Dolls', 1, 2], ['skull', 'Skulls', 1, 1], ['coin', 'Coins', 1, 1], ['vial', 'Vials', 1, 1], ['mat', 'Materials', 1, 1],
  ['food', 'Food', 1, 1], ['spice', 'Spices', 1, 1], ['dust', 'Dust', 1, 1], ['ingot', 'Metals', 1, 1], ['scrap', 'Scrap', 1, 1], ['mech', 'Mechanical parts', 1, 1], ['organic', 'Organic', 1, 1], ['craft', 'Craft goods', 1, 1], ['body', 'Body parts', 1, 1], ['monster', 'Monster parts', 1, 1]];
const pickable = Object.keys(FILES).filter(k => k.startsWith('l_')), pickName = k => k.split('_').slice(2).join(' ');
let picks = new Set(), pickBig = 2, pickOnly = '';     // pickOnly: the one group on show, or all
try { const o = JSON.parse(localStorage.getItem(PICKS_KEY)); if (o) { picks = new Set([].concat(o.picks).filter(k => pickable.includes(k))); if (o.big === 1 || o.big === 3) pickBig = o.big; } } catch {}
const pickPage = devEl.querySelector('[data-page=items]');
pickPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="kinds"><button data-only="">All</button>${PICK_GROUPS.map(([g, name]) => `<button data-only="${g}">${name}</button>`).join('')}</div>
  <div class="list">${PICK_GROUPS.map(([g, name, w, h]) => { const of = pickable.filter(k => k.startsWith(`l_${g}_`)); return `<h4 data-group="${g}">${name} (${of.length})</h4><div class="cells" data-group="${g}" style="--w:${w};--h:${h}">${of.map(k => `<button data-pick="${k}" data-note="${k}" title="${pickName(k)}" aria-label="${pickName(k)}"><img alt=""></button>`).join('')}</div>`; }).join('')}</div>
  <p></p><div class="caps"><button data-pickcopy>Copy my picks</button><button data-pickclear>Clear picks</button></div>${NOTE_FOOT}`;
function loadPicks() { for (const i of pickPage.querySelectorAll('img:not([src])')) i.src = url(i.parentNode.dataset.pick); }     // hundreds of pictures, so not before the tab is opened
function drawPicks(over) {
  pickPage.style.setProperty('--big', pickBig); pickPage.classList.toggle('real', pickBig === 1);      // real: exactly the bag's cells
  for (const b of pickPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === pickBig);
  for (const b of pickPage.querySelectorAll('[data-only]')) b.setAttribute('aria-pressed', b.dataset.only === pickOnly);
  for (const e of pickPage.querySelectorAll('[data-group]')) e.hidden = pickOnly !== '' && e.dataset.group !== pickOnly;
  for (const b of pickPage.querySelectorAll('[data-pick]')) b.setAttribute('aria-pressed', picks.has(b.dataset.pick));
  pickPage.querySelector('p').textContent = over ? pickName(over) : picks.size ? `${picks.size} of ${pickable.length} picked` : 'Right click one to write down a change. Drag one into your bag. Click to mark the ones you like.';
}
pickPage.addEventListener('pointerover', e => drawPicks(e.target.closest('[data-pick]')?.dataset.pick));
pickPage.addEventListener('pointerleave', () => drawPicks());
pickPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d) return;
  if (d.pick) { if (!picks.delete(d.pick)) picks.add(d.pick); }
  if (d.big) pickBig = +d.big;
  if ('only' in d) { pickOnly = d.only; pickPage.querySelector('.list').scrollTop = 0; }
  if ('pickclear' in d) picks.clear();
  if ('pickcopy' in d) {
    const t = 'Chest Nut picks: ' + (PICK_GROUPS.map(([g, name]) => [name, pickable.filter(k => picks.has(k) && k.startsWith(`l_${g}_`)).map(pickName)]).filter(x => x[1].length).map(([n, l]) => `${n}: ${l.join(', ')}`).join('. ') || 'none');
    navigator.clipboard.writeText(t).then(() => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy my picks'; }, 1500); }, () => prompt('Copy this:', t));
  }
  try { localStorage.setItem(PICKS_KEY, JSON.stringify({ picks: [...picks], big: pickBig })); } catch {}
  drawPicks(d.pick);
  if (d.big && noteFor) placeNote();      // the rows are different now
});
drawPicks();
