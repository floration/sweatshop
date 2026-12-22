// The Chests tab of the dev panel: every chest that can stand in the tower. Click one to keep it out of the tower
// or let it back in, right click to stand only that one in there (again for all of them).
const RACK_KEY = 'chestnut.chests', rackPage = devEl.querySelector('[data-page=chests]');
let rackBig = 2;
try { const o = JSON.parse(localStorage.getItem(RACK_KEY)); if (o) { for (const l of [].concat(o.off)) if (CHEST_LOOKS.includes(l) && l !== GOLDEN) chestOff.add(l); if (o.big === 1 || o.big === 3) rackBig = o.big; } } catch {}
rackPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="list"><div class="racks">${CHEST_LOOKS.map(l => `<button data-look="${l}" aria-label="${chestName(l)}"><img alt="" src="${url('chest' + l)}"><small>${chestName(l)}</small></button>`).join('')}</div></div>
  <p></p><div class="caps"><button data-rackcopy>Copy what's off</button><button data-rackall>All on</button></div>`;
function drawRacks() {
  rackPage.style.setProperty('--big', rackBig);
  for (const b of rackPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === rackBig);
  for (const b of rackPage.querySelectorAll('[data-look]')) b.classList.toggle('off', chestOff.has(b.dataset.look));
  rackPage.querySelector('p').textContent = `${CHEST_LOOKS.length} chests, ${chestOff.size ? chestOff.size + ' off' : 'all in the tower'}. Click one to switch it off or on, right click to see only that one. Golden always stays.`;
}
function rackChange(only) {      // the tower follows right away
  try { localStorage.setItem(RACK_KEY, JSON.stringify({ off: [...chestOff], big: rackBig })); } catch {}
  stack.forEach((c, i) => { if (c.pal !== GOLDEN && (only || chestOff.has(c.pal))) c.pal = newLook(stack.slice(Math.max(0, i - 6), i).map(c => c.pal)); });
  drawRacks();
}
rackPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d) return;
  if (d.big) rackBig = +d.big;
  if (d.look && d.look !== GOLDEN && !chestOff.delete(d.look)) chestOff.add(d.look);
  if ('rackall' in d) chestOff.clear();
  if ('rackcopy' in d) {
    const t = 'Chest Nut chests to drop: ' + ([...chestOff].map(chestName).join(', ') || 'none');
    navigator.clipboard.writeText(t).then(() => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy what\'s off'; }, 1500); }, () => prompt('Copy this:', t));
  }
  rackChange('rackall' in d || d.look && !chestOff.has(d.look));
});
rackPage.addEventListener('contextmenu', e => {
  const l = e.target.closest('[data-look]')?.dataset.look;
  if (!l || l === GOLDEN) return;
  const others = CHEST_LOOKS.filter(k => k !== l && k !== GOLDEN), alone = !chestOff.has(l) && others.every(k => chestOff.has(k));
  chestOff.clear(); if (!alone) others.forEach(k => chestOff.add(k));
  rackChange(true);
});
drawRacks();
