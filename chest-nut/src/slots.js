// The Slots tab of the dev panel: while it is open the equipment slots in the inventory can be dragged around.
// Copy writes one line per slot, "ring3 6,1", which are the x and y in SLOTS (gear.js), in cells of the doll (placeSlot in game.js).
const SLOTS_KEY = 'chestnut.slots2', SLOTS_OLD = 'chestnut.slots',slotPage = devEl.querySelector('[data-page=slots]'), slotEdits = {};
const SL = { sel: '', snap: 0.25, undo: [], drag: null }, DOLL_W = 10, DOLL_H = 6;
const slotHome = s => [SLOTS[s][2], SLOTS[s][3]], slotNow = s => slotEdits[s] || slotHome(s);
const slotName = s => SLOTS[s][0] + (/\d+$/.exec(s) || [''])[0].replace(/^/, ' ').trimEnd();
// Saved with the place the slot had back then: once that changes in gear.js the old edit is worth nothing.
try { for (const [s, x, y, hx, hy] of JSON.parse(localStorage.getItem(SLOTS_KEY)) || []) if (SLOTS[s] && slotHome(s).join() === [hx, hy].join() && Number.isFinite(x) && Number.isFinite(y)) slotEdits[s] = [x, y]; } catch {}
// The grid used to be 12 x 6.8 bag cells. What was moved back then goes to the closest cell of the new one, once.
function oldSlots() {
  try {
    const old = JSON.parse(localStorage.getItem(SLOTS_OLD)); localStorage.removeItem(SLOTS_OLD);
    if (!old || localStorage.getItem(SLOTS_KEY)) return;
    for (const [s, x, y] of old) if (SLOTS[s] && Number.isFinite(x) && Number.isFinite(y)) moveSlot(s, clamp(Math.round(x * 32 / 38), 0, DOLL_W - SLOTS[s][4]), clamp(Math.round(y * 32 / 38), 0, DOLL_H - SLOTS[s][5]));
  } catch {}
}
slotPage.innerHTML = `<p>Drag the slots in the inventory. The arrow keys move the last one a step (Shift for more), right click puts one back. It stays like this in your browser.</p>
  <div class="caps"><button data-snap="0.05">Free</button><button data-snap="0.25">Snap to 1/4 cell</button><button data-snap="0.5">1/2 cell</button><button data-snap="1">Whole cell</button></div>
  <div class="caps"><button data-undo>Undo</button><button data-fresh>Reset all</button><button data-every>Copy positions</button></div>
  <p data-say></p>`;
const slotsOpen = () => !devEl.hidden && !slotPage.hidden;
const slotText = () => 'Chest Nut slots\n' + Object.keys(SLOTS).map(s => `${s} ${slotNow(s).join()}`).join('\n');
function slotClash() {           // pairs that cover each other. Side by side is fine, the gap is part of the step
  const all = Object.keys(SLOTS), gap = -0.001, out = [];
  all.forEach((a, i) => all.slice(i + 1).forEach(b => {
    const [ax, ay] = slotNow(a), [bx, by] = slotNow(b), [, , , , aw, ah] = SLOTS[a], [, , , , bw, bh] = SLOTS[b];
    if (ax < bx + bw + gap && bx < ax + aw + gap && ay < by + bh + gap && by < ay + ah + gap) out.push([a, b]);
  }));
  return out;
}
function drawSlots() {           // called by showHero too, so it follows the panel opening and closing
  const on = slotsOpen();
  $('doll').classList.toggle('moving', on);
  for (const s in SLOTS) { placeSlot(s, ...slotNow(s)); slotEls[s].classList.toggle('chosen', on && s === SL.sel); }
  if (!on) return;
  for (const b of slotPage.querySelectorAll('[data-snap]')) b.setAttribute('aria-pressed', +b.dataset.snap === SL.snap);
  slotPage.querySelector('[data-undo]').disabled = !SL.undo.length; slotPage.querySelector('[data-fresh]').disabled = !Object.keys(slotEdits).length;
  const bad = slotClash();
  slotPage.querySelector('[data-say]').textContent = (SL.sel ? `${slotName(SL.sel)}: ${slotNow(SL.sel).join(', ')}. ` : '') + (bad.length ? 'Overlapping: ' + bad.map(p => p.map(slotName).join(' and ')).join(', ') + '.' : 'Nothing overlaps.');
}
function saveSlots() { try { localStorage.setItem(SLOTS_KEY, JSON.stringify(Object.entries(slotEdits).map(([s, p]) => [s, ...p, ...slotHome(s)]))); } catch {} }
const keepSlots = () => { SL.undo.push(JSON.stringify(slotEdits)); };
function moveSlot(s, x, y) {     // stays on the doll
  const tidy = (v, most) => +clamp(v, 0, most).toFixed(2), to = [tidy(x, DOLL_W - SLOTS[s][4]), tidy(y, DOLL_H - SLOTS[s][5])];
  if (to.join() === slotHome(s).join()) delete slotEdits[s]; else slotEdits[s] = to;
  saveSlots(); drawSlots();
}
// The closest grid line, wherever it was before, and never past the edge.
const onGrid = (v, most) => clamp(Math.round(v / SL.snap), 0, Math.floor(most / SL.snap + 1e-6)) * SL.snap;
const slotUnder = e => SL.sel && inside(e, slotEls[SL.sel]) ? SL.sel : slotAt(e);
// These come before the game's own handlers. An item in the hand can still be put on.
$('doll').addEventListener('pointerdown', e => {
  if (!slotsOpen() || held) return;
  e.stopImmediatePropagation(); e.preventDefault();
  if (e.button) return;
  const s = SL.sel = slotUnder(e) || '';
  if (s) { SL.drag = { s, x: e.clientX, y: e.clientY, from: slotNow(s), kept: false }; hideTip(); }
  drawSlots();
}, true);
$('doll').addEventListener('pointermove', e => { if (slotsOpen() && !held) { e.stopImmediatePropagation(); dragSlot(e); } }, true);
$('doll').addEventListener('contextmenu', e => {
  if (!slotsOpen() || held) return;
  e.stopImmediatePropagation(); e.preventDefault();
  const s = slotUnder(e);
  if (s && !SL.drag) { SL.sel = s; if (slotEdits[s]) keepSlots(); moveSlot(s, ...slotHome(s)); }
}, true);
function dragSlot(e) {
  const d = SL.drag; if (!d) return;
  if (!(e.buttons & 1)) { SL.drag = null; return; }
  const dx = (e.clientX - d.x) / U, dy = (e.clientY - d.y) / U;
  if (!d.kept) { if (Math.hypot(dx, dy) < 3) return; d.kept = true; keepSlots(); }
  moveSlot(d.s, onGrid(d.from[0] + dx / unit, DOLL_W - SLOTS[d.s][4]), onGrid(d.from[1] + dy / unit, DOLL_H - SLOTS[d.s][5]));
}
addEventListener('pointermove', dragSlot);
for (const n of ['pointerup', 'pointercancel']) addEventListener(n, () => { SL.drag = null; });
slotPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset; if (!b) return;
  if (d.snap) SL.snap = +d.snap;
  if ('undo' in d || 'fresh' in d) {
    let old = {};
    if ('undo' in d) old = JSON.parse(SL.undo.pop() || '{}'); else keepSlots();
    for (const s in slotEdits) delete slotEdits[s];
    Object.assign(slotEdits, old); saveSlots();
  }
  if ('every' in d) {
    const t = slotText(), done = () => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = 'Copy positions'; }, 1500); };
    navigator.clipboard ? navigator.clipboard.writeText(t).then(done, () => prompt('Copy this:', t)) : prompt('Copy this:', t);
  }
  drawSlots();
});
addEventListener('keydown', e => {
  const way = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[e.key];
  if (!way || !slotsOpen() || !SL.sel || /INPUT|SELECT|TEXTAREA/.test(e.target.tagName)) return;
  e.preventDefault();
  const k = e.shiftKey ? Math.max(0.5, SL.snap) : SL.snap, size = [DOLL_W - SLOTS[SL.sel][4], DOLL_H - SLOTS[SL.sel][5]];
  // to the next grid line that way, so one that starts between two lines lands on one
  const to = slotNow(SL.sel).map((v, i) => !way[i] ? v : onGrid(way[i] > 0 ? Math.floor(v / SL.snap + 1e-6) * SL.snap + k : Math.ceil(v / SL.snap - 1e-6) * SL.snap - k, size[i]));
  if (!e.repeat) keepSlots();
  moveSlot(SL.sel, ...to);
});
oldSlots(); drawSlots();
