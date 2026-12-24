// The Chests tab of the dev panel: every chest that can stand in the tower. Click one to keep it out of the tower
// or let it back in, right click to write a note (notes.js).
const RACK_KEY = 'chestnut.chests', rackPage = devEl.querySelector('[data-page=chests]');
let rackBig = 2;
try { const o = JSON.parse(localStorage.getItem(RACK_KEY)); if (o) { for (const l of [].concat(o.off)) if (CHEST_LOOKS.includes(l) && l !== GOLDEN) chestOff.add(l); if (o.big === 1 || o.big === 3) rackBig = o.big; } } catch {}
rackPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="list"><div class="racks">${CHEST_LOOKS.map(l => `<button data-look="${l}" data-note="chest${l}" aria-label="${chestName(l)}"><img alt="" src="${url('chest' + l)}"><small>${chestName(l)}</small></button>`).join('')}</div></div>
  <p></p><div class="caps"><button data-rackall>All on</button></div>${NOTE_FOOT}`;
// Real size shows the picture that is on the screen right now, small windows have small ones. Enlarged is always from the big one.
function rackPic(img, name, by) { const p = pic(name); if (img.dataset.is !== name) { img.src = url(name); img.dataset.is = name; } img.style.width = p.width * by + 'px'; img.style.height = p.height * by + 'px'; }
function drawRacks() {            // before the game is up the pictures have no size yet, resize() calls this again
  rackPage.style.setProperty('--big', rackBig);
  for (const b of rackPage.querySelectorAll('[data-look]')) rackPic(b.firstChild, (rackBig === 1 ? box : 'chest') + b.dataset.look, rackBig);
  for (const b of rackPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === rackBig);
  for (const b of rackPage.querySelectorAll('[data-look]')) b.classList.toggle('off', chestOff.has(b.dataset.look));
  rackPage.querySelector('p').textContent = `${CHEST_LOOKS.length} chests, ${chestOff.size ? chestOff.size + ' off' : 'all in the tower'}. Right click one to write down a change, click to switch it off or on. Golden always stays.`;
}
function rackChange(only) {      // the tower follows right away
  try { localStorage.setItem(RACK_KEY, JSON.stringify({ off: [...chestOff], big: rackBig })); } catch {}
  stack.forEach((c, i) => { if (c.pal !== GOLDEN && (only || chestOff.has(c.pal))) c.pal = newLook(stack.slice(Math.max(0, i - 6), i).map(c => c.pal)); });
  drawRacks();
}
rackPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d || !(d.big || d.look || 'rackall' in d)) return;
  if (d.big) rackBig = +d.big;
  if (d.look && d.look !== GOLDEN && !chestOff.delete(d.look)) chestOff.add(d.look);
  if ('rackall' in d) chestOff.clear();
  rackChange('rackall' in d || d.look && !chestOff.has(d.look));
});
const aloneChest = l => !chestOff.has(l) && CHEST_LOOKS.every(k => k === l || k === GOLDEN || chestOff.has(k));
function soloChest(l) {          // only this one in the tower, or all of them again
  const back = aloneChest(l);
  chestOff.clear(); if (!back) for (const k of CHEST_LOOKS) if (k !== l && k !== GOLDEN) chestOff.add(k);
  rackChange(true);
}
drawRacks();

// The Monsters tab: the same for the column on the left, which can also be put away altogether.
const DEN_KEY = 'chestnut.mobs', denPage = devEl.querySelector('[data-page=mobs]'), mobName = l => l[1].toUpperCase() + l.slice(2);
let denBig = 2, denKind = '';      // denKind: the category on show, '' for all of them
try { const o = JSON.parse(localStorage.getItem(DEN_KEY)); if (o) { if (MOB_KINDS.some(k => k.name === o.kind)) denKind = o.kind; for (const l of [].concat(o.off)) if (MOB_LOOKS.includes(l)) mobOff.add(l); MOBS_ON.on = o.on !== false; if (o.big === 1 || o.big === 3) denBig = o.big; } } catch {}
denPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="kinds"><button data-kind="">All ${MOB_LOOKS.length}</button>${MOB_KINDS.map(k => `<button data-kind="${k.name}">${k.name} ${k.looks.length}</button>`).join('')}</div>
  <div class="list">${MOB_KINDS.map(k => `<section data-of="${k.name}"><h4>${k.name}<button data-flip="${k.name}"></button></h4><div class="racks mobs">${k.looks.map(l => `<button data-look="${l}" data-note="mob${l}" aria-label="${mobName(l)}"><img alt="" src="${url('mob' + l)}"><small>${mobName(l)}</small></button>`).join('')}</div></section>`).join('')}</div>
  <p></p><div class="caps"><button data-column></button><button data-rackall>All on</button></div>${NOTE_FOOT}`;
const looksOf = name => MOB_KINDS.find(k => k.name === name).looks;
const aloneMob = only => only.every(k => !mobOff.has(k)) && MOB_LOOKS.every(k => only.includes(k) || mobOff.has(k));
function soloMobs(only) {        // only these in the column, or everybody again
  const back = aloneMob(only);
  mobOff.clear(); if (!back) for (const k of MOB_LOOKS) if (!only.includes(k)) mobOff.add(k);
  mobChange(true);
}
function drawMobs() {            // not before the game is up
  denPage.style.setProperty('--big', denBig);
  for (const b of denPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === denBig);
  for (const b of denPage.querySelectorAll('[data-look]')) { b.classList.toggle('off', mobOff.has(b.dataset.look)); rackPic(b.firstChild, (denBig === 1 && box === 'small' ? 'wee' : 'mob') + b.dataset.look, denBig); }
  for (const b of denPage.querySelectorAll('[data-kind]')) b.setAttribute('aria-pressed', b.dataset.kind === denKind);
  for (const s of denPage.querySelectorAll('[data-of]')) s.hidden = denKind && s.dataset.of !== denKind;
  for (const b of denPage.querySelectorAll('[data-flip]')) b.textContent = looksOf(b.dataset.flip).every(l => mobOff.has(l)) ? 'Switch on' : 'Switch off';
  denPage.querySelector('[data-column]').textContent = MOBS_ON.on ? 'Hide the column' : 'Show the column';
  denPage.querySelector('p').textContent = `${MOB_LOOKS.length} monsters, ${mobOff.size ? mobOff.size + ' off' : 'all in the column'}. Right click one to write down a change, click to switch it off or on. Right click a category to see only that.${MOBS_ON.on && !den ? ' This window is too narrow for the column.' : ''}`;
}
function mobChange(fresh) {      // fresh: everybody in the column is drawn again
  try { localStorage.setItem(DEN_KEY, JSON.stringify({ off: [...mobOff], on: MOBS_ON.on, big: denBig, kind: denKind })); } catch {}
  dens.forEach((m, i) => { if (fresh || mobOff.has(m.pal)) m.pal = newMob(fresh ? dens.slice(0, i).map(o => o.pal) : dens.filter(o => o !== m).map(o => o.pal)); });
  drawMobs();
}
denPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d || !(d.big || d.look || d.flip || 'kind' in d || 'column' in d || 'rackall' in d)) return;
  if (d.big) denBig = +d.big;
  if (d.look && !mobOff.delete(d.look)) mobOff.add(d.look);
  if ('kind' in d) { denKind = d.kind; denPage.querySelector('.list').scrollTop = 0; }
  const flip = d.flip && looksOf(d.flip), back = flip && flip.every(l => mobOff.has(l));
  if (flip) for (const l of flip) back ? mobOff.delete(l) : mobOff.add(l);
  if ('column' in d) { MOBS_ON.on = !MOBS_ON.on; W = -1; resize(); }      // everything on the ground makes room or spreads out again
  if ('rackall' in d) mobOff.clear();
  mobChange('rackall' in d || back || d.look && !mobOff.has(d.look));
});
denPage.addEventListener('contextmenu', e => {
  const d = e.target.closest('[data-kind]')?.dataset;
  if (d) soloMobs(d.kind ? looksOf(d.kind) : MOB_LOOKS);
});
