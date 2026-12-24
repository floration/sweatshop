// The Hover tab of the dev panel: how an item in the inventory is marked while the mouse is on it.
// The looks themselves are in style.css under "hover markers", one block per name in HOVERS. Copy gives the line for HOVER_START.
const HOVER_KEY = 'chestnut.hover3', hoverPage = devEl.querySelector('[data-page=hover]');
const HOVERS = [['claws', 'Claws'], ['frame', 'Gold frame'], ['outline', 'Outline'], ['torch', 'Torchlight'], ['lift', 'Lifted'], ['glint', 'Glint'], ['ember', 'Embers'], ['press', 'Pressed in'], ['blood', 'Blood'], ['rune', 'Rune circle']];
const HOVER_COLORS = [['own', 'Its own'], ['rarity', 'Item type'], ['gold', 'Gold'], ['bone', 'Bone'], ['red', 'Blood'], ['ice', 'Ice']];
const HOVER_START = { look: 'torch', color: 'rarity', strength: 0.7, speed: 0.75 }, HV = { ...HOVER_START };
const HOVER_RANGE = { strength: [0.2, 1], speed: [0.25, 3] };
try {
  // hover2 is from before the glow had the item's color: everything but the color still counts
  const o = JSON.parse(localStorage.getItem(HOVER_KEY)) || { ...JSON.parse(localStorage.getItem('chestnut.hover2')), color: HOVER_START.color };
  if (o.look === 'none' || HOVERS.some(h => h[0] === o.look)) HV.look = o.look;
  if (HOVER_COLORS.some(c => c[0] === o.color)) HV.color = o.color;
  for (const [k, [lo, hi]] of Object.entries(HOVER_RANGE)) if (o[k] >= lo && o[k] <= hi) HV[k] = +o[k];
} catch {}
hoverPage.innerHTML = `<p>Pick how items in the inventory light up under the mouse. Right click a setting to put it back.</p>
  <div class="hovers">${HOVERS.map(([k, name]) => `<button data-look="${k}" data-hover="${k}"><span class="show"><span class="cell" data-it="gem"></span><span class="cell big" data-it="hat"></span></span><small>${name}</small></button>`).join('')}</div>
  <div class="caps"><button data-look="none">No marker</button></div>
  <h4>Color</h4>
  <div class="caps">${HOVER_COLORS.map(([k, name]) => `<button data-color="${k}">${name}</button>`).join('')}</div>
  <label>Strength <input type="range" min="0.2" max="1" step="0.05" data-k="strength"><output></output></label>
  <label>Speed <input type="range" min="0.25" max="3" step="0.25" data-k="speed"><output></output></label>
  <div class="caps"><button data-hovercopy>Copy settings</button></div>`;
const hoverText = () => `Chest Nut hover: ${HV.look}, color ${HV.color}, strength ${HV.strength}, speed ${HV.speed}`;
function applyHover() {
  $('right').dataset.hover = HV.look;
  for (const el of [$('right'), hoverPage]) { el.dataset.hcolor = HV.color; el.style.setProperty('--hs', HV.strength); el.style.setProperty('--hv', HV.speed); }
  for (const b of hoverPage.querySelectorAll('[data-look]')) b.setAttribute('aria-pressed', b.dataset.look === HV.look);
  for (const b of hoverPage.querySelectorAll('[data-color]')) b.setAttribute('aria-pressed', b.dataset.color === HV.color);
  for (const i of hoverPage.querySelectorAll('input')) { i.value = HV[i.dataset.k]; i.nextElementSibling.textContent = Math.round(HV[i.dataset.k] * 100) + '%'; }
}
function setHover(change) { Object.assign(HV, change); applyHover(); try { localStorage.setItem(HOVER_KEY, JSON.stringify(HV)); } catch {} }
function drawHover() {                                   // the examples, made when the tab is first opened
  for (const c of hoverPage.querySelectorAll('.cell:empty')) {
    const it = c.dataset.it === 'gem' ? { t: 'm', id: 'lava', n: 1 } : { t: 'g', id: 'cone', n: 1, r: 4, a: [] };
    const im = document.createElement('img'); im.alt = ''; im.src = artOf(it).url; c.append(im); dressHover(c, it);
  }
  for (const c of hoverPage.querySelectorAll('.cell')) {      // as big as in the bag, again when that changes. The tab may not be on the screen yet, so it can't be measured
    const n = c.dataset.it === 'gem' ? 1 : 2; c.style.removeProperty('--ring'); c.style.setProperty('--picw', n * 32 * (cell === 24 ? 0.75 : 1) + 'px');
  }
}
hoverPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset; if (!b) return;
  if (d.look) setHover({ look: d.look });
  if (d.color) setHover({ color: d.color });
  if ('hovercopy' in d) {
    const t = hoverText(), done = () => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy settings'; }, 1500); };
    navigator.clipboard ? navigator.clipboard.writeText(t).then(done, () => prompt('Copy this:', t)) : prompt('Copy this:', t);
  }
});
hoverPage.addEventListener('input', e => { if (e.target.dataset.k) setHover({ [e.target.dataset.k]: +e.target.value }); });
hoverPage.addEventListener('contextmenu', e => {
  const k = e.target.closest('label')?.querySelector('input').dataset.k || (e.target.closest('[data-color]') && 'color') || (e.target.closest('[data-look]') && 'look');
  if (k) setHover({ [k]: HOVER_START[k] });
});
applyHover();
