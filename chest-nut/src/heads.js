// How each helmet sits on the skull in the portrait, and the dev panel's Head tab to change it.
// One line per helmet, just as the tab's Copy button writes them, so its text can be pasted in here:
//   item x,y    moves the helmet from its usual place, in pixels
//   skull x,y   moves the skull from its usual place
//   behind      the skull is under the helmet; "opening": only seen in the helmet's black openings; "front": over it
//   mask        what is hidden of the 48 x 64 skull: - nothing, * everything, else runs of shown, hidden, shown ...
//               pixels row by row, in base 36; a z is 35 and goes on with the next digit
const HEADS = {}, HEAD_LAYERS = ['behind', 'opening', 'front'], HEAD_W = 48, HEAD_H = 64, HEAD_X = 68, HEAD_Y = 62;
function readHead(line) {
  const m = /^(\w+) item (-?\d+),(-?\d+) skull (-?\d+),(-?\d+) (behind|opening|front) mask (\*|-|[0-9a-z]+)$/.exec(line.trim());
  return m && [m[1], { ix: clampHead(m[2]), iy: clampHead(m[3]), x: clampHead(m[4]), y: clampHead(m[5]), lay: m[6], mask: m[7] }];
}
const clampHead = v => Math.max(-99, Math.min(99, Math.round(+v)));
const headLine = (id, h) => `${id} item ${h.ix},${h.iy} skull ${h.x},${h.y} ${h.lay} mask ${h.mask}`;
function packMask(a) {           // a: 1 = hidden
  if (a.every(v => !v)) return '-';
  if (a.every(v => v)) return '*';
  let s = '', now = 0, n = 0;
  const put = () => { for (; n >= 35; n -= 35) s += 'z'; s += n.toString(36); n = 0; };
  for (const v of a) { if (v !== now) { put(); now = v; } n++; }
  if (now) put();                // what is left over is shown
  return s;
}
function openMask(s, size = HEAD_W * HEAD_H) {
  const a = new Uint8Array(size);
  if (s === '*') return a.fill(1);
  if (s === '-') return a;
  let i = 0, v = 0;
  for (const c of s) { const n = parseInt(c, 36); if (v) a.fill(1, i, i + n); i += n; if (c !== 'z') v ^= 1; }
  return a;
}
for (const l of `
l_helmet_bandit_hood item 0,0 skull 0,5 behind mask *
l_helmet_barbute item 0,0 skull 0,8 opening mask *
l_helmet_bishop item 0,-24 skull 0,4 behind mask -
l_helmet_black_sallet item 0,0 skull 0,0 behind mask *
l_helmet_bucket_of_spikes item 0,0 skull 0,0 behind mask *
l_helmet_burgonet item 0,0 skull 0,9 opening mask -
l_helmet_caged_head item 0,-7 skull 0,0 behind mask *
l_helmet_chain_coif item 0,0 skull 0,4 opening mask -
l_helmet_conquistador item 0,-21 skull 0,4 behind mask -
l_helmet_crown item 0,-24 skull 0,4 behind mask -
l_helmet_demon_mask item 0,0 skull 0,0 behind mask *
l_helmet_dragon item 0,0 skull 0,0 behind mask *
l_helmet_dragon_bone item 0,0 skull 0,0 behind mask *
l_helmet_executioner_hood item 0,0 skull 0,0 behind mask *
l_helmet_frog_mouth item 0,0 skull 0,0 behind mask *
l_helmet_gold_circlet item 0,-21 skull 0,4 behind mask -
l_helmet_gold_wings item 0,0 skull 0,0 behind mask *
l_helmet_great_helm item 0,0 skull 0,0 behind mask *
l_helmet_green_hood item 0,0 skull 0,8 opening mask -
l_helmet_horned_great_helm item 0,0 skull 0,0 behind mask *
l_helmet_horned_skull item 0,-3 skull 0,0 behind mask *
l_helmet_iron_mask item 0,0 skull 0,0 behind mask *
l_helmet_iron_warlord item 0,0 skull 0,0 behind mask *
l_helmet_kettle_hat item 0,-3 skull 0,8 opening mask -
l_helmet_laurel_wreath item 0,-13 skull 0,4 front mask -
l_helmet_leather_cap item 0,-17 skull 0,4 behind mask -
l_helmet_lich_crown item 0,-10 skull 0,0 behind mask *
l_helmet_mail_veil item 0,0 skull 0,0 behind mask *
l_helmet_nose_guard item 0,0 skull 0,8 opening mask -
l_helmet_pharaoh item 0,0 skull 0,5 opening mask -
l_helmet_pig_snout item 0,0 skull 0,0 behind mask *
l_helmet_plague_doctor item 0,0 skull 0,0 behind mask *
l_helmet_pointed_officer item 0,-20 skull 0,4 behind mask -
l_helmet_raider_goggles item 0,0 skull 0,0 behind mask *
l_helmet_ram_horns item 0,0 skull 0,0 behind mask *
l_helmet_raven_beak item 0,0 skull 0,0 behind mask *
l_helmet_samurai item 0,0 skull 0,0 behind mask *
l_helmet_silver_wings item 0,-21 skull 0,4 behind mask -
l_helmet_spartan item 0,0 skull 0,5 opening mask *
l_helmet_stag_antlers item 0,0 skull 0,0 behind mask *
l_helmet_steel_skull item 0,0 skull 0,0 behind mask *
l_helmet_thorn_crown item 0,-21 skull 0,4 behind mask -
l_helmet_tricorn item 0,-24 skull 0,4 behind mask -
l_helmet_turban item 0,-24 skull 0,4 behind mask -
l_helmet_visored_knight item 0,-3 skull 0,0 behind mask *
l_helmet_witch_hat item 0,-27 skull 0,7 behind mask -
l_helmet_wizard_hat item 0,-27 skull 0,7 behind mask -
l_helmet_wolf_pelt item 0,0 skull 0,0 behind mask *
cone item 0,0 skull 0,0 behind mask *
buck item 0,0 skull 0,0 behind mask *
prop item 0,0 skull 0,0 behind mask *
gogg item 0,0 skull 0,0 behind mask *
`.split('\n')) { const r = readHead(l); if (r) HEADS[r[0]] = r[1]; }

const HEADS_KEY = 'chestnut.heads3', headEdits = {};      // what was changed in the Head tab, stays in this browser
function biggerHead(line) {      // changes from when the picture showed the whole body, for a skull of 36 x 48
  const r = readHead(line); if (!r) return '';
  const h = r[1], small = openMask(h.mask, 36 * 48), m = Array.from({ length: HEAD_W * HEAD_H }, (_, i) => small[Math.floor((Math.floor(i / HEAD_W) + 0.5) * 0.75) * 36 + Math.floor((i % HEAD_W + 0.5) * 0.75)]);
  for (const k of ['ix', 'iy', 'x', 'y']) h[k] = Math.round(h[k] / 0.75);
  return headLine(r[0], { ...h, mask: packMask(m) });
}
try { for (const l of JSON.parse(localStorage.getItem(HEADS_KEY)) || JSON.parse(localStorage.getItem('chestnut.heads2'))?.map(biggerHead) || JSON.parse(localStorage.getItem('chestnut.heads')) || []) { const r = readHead(l); if (r) headEdits[r[0]] = r[1]; } } catch {}
const HEAD_REST = { ix: 0, iy: 0, x: 0, y: 0, lay: 'behind', mask: '-' }, headOf = id => headEdits[id] || HEADS[id] || HEAD_REST;

// The black openings of a helmet, without the odd black pixel in its shading
function openings(im) {
  const w = im.width, h = im.height, g = blank(w, h).getContext('2d'); g.drawImage(im, 0, 0);
  const d = g.getImageData(0, 0, w, h).data, hole = new Uint8Array(w * h), seen = new Uint8Array(w * h);
  const black = i => d[i * 4 + 3] && !d[i * 4] && !d[i * 4 + 1] && !d[i * 4 + 2];
  for (let s = 0; s < w * h; s++) {
    if (seen[s] || !black(s)) continue;
    const all = [s]; seen[s] = 1;
    for (let k = 0; k < all.length; k++) { const i = all[k], x = i % w; for (const j of [x && i - 1, x < w - 1 && i + 1, i - w, i + w]) if (j > 0 && j < w * h && !seen[j] && black(j)) { seen[j] = 1; all.push(j); } }
    if (all.length >= 40) for (const i of all) hole[i] = 1;
  }
  return hole;
}
const headPics = {};
function headPic(id, h, im) {    // the skull with everything hidden cut away
  const key = headLine(id, h), old = headPics[id];
  if (old && old.key === key && old.im === im && im.complete) return old.c;
  const c = blank(HEAD_W, HEAD_H), g = c.getContext('2d'), mask = openMask(h.mask);
  g.drawImage(pic('meskull'), 0, 0);
  const px = g.getImageData(0, 0, HEAD_W, HEAD_H);
  const hole = h.lay === 'opening' && im.complete && im.width ? openings(im) : null, at = headSpots(h, im);
  for (let y = 0, i = 0; y < HEAD_H; y++) for (let x = 0; x < HEAD_W; x++, i++) {
    let off = mask[i];
    if (h.lay === 'opening') { const u = at.sx + x - at.ix, v = at.sy + y - at.iy; off = off || !hole || u < 0 || v < 0 || u >= im.width || v >= im.height || !hole[v * im.width + u]; }
    if (off) px.data[i * 4 + 3] = 0;
  }
  g.putImageData(px, 0, 0);
  if (im.complete) headPics[id] = { key, im, c };
  return c;
}
const headSpots = (h, im) => ({ ix: Math.round(68 - im.width / 2) + h.ix, iy: Math.round(66 - im.height / 2) + h.iy, sx: HEAD_X - HEAD_W / 2 + h.x, sy: HEAD_Y - HEAD_H / 2 + h.y });
function drawHead(g, it) {       // skull and helmet, in the portrait's 136 x 168
  const im = pic(wornName(it.id)), h = headOf(it.id), at = headSpots(h, im), skull = () => g.drawImage(headPic(it.id, h, im), at.sx, at.sy);
  if (h.lay === 'behind') skull();
  g.drawImage(im, at.ix, at.iy);
  if (h.lay !== 'behind') skull();
}

// ---------------------------------------------------------------- the Head tab
const headPage = devEl.querySelector('[data-page=head]'), ED = { id: '', mode: 'skull', size: 3, undo: [], worn: '' };
const ZOOM = 4, VIEW_X = 8, VIEW = 120;                 // the part of the portrait to work on, four times its size
headPage.innerHTML = `<div class="caps headPick"><button data-step="-1" aria-label="Previous helmet">&lt;</button><select aria-label="Helmet"></select><button data-step="1" aria-label="Next helmet">&gt;</button></div>
  <div class="caps"><button data-mode="skull">Move skull</button><button data-mode="item">Move helmet</button><button data-mode="hide">Hide brush</button><button data-mode="show">Show brush</button></div>
  <canvas width="${VIEW * ZOOM}" height="${VIEW * ZOOM}"></canvas>
  <label>Brush <input type="range" min="1" max="16" step="1"><output></output></label>
  <div class="caps"><button data-lay="behind">Skull behind</button><button data-lay="opening">In the openings</button><button data-lay="front">In front</button></div>
  <div class="caps"><button data-all="*">Hide whole skull</button><button data-all="-">Show whole skull</button><button data-undo>Undo</button><button data-fresh>Reset helmet</button></div>
  <div class="caps"><button data-one>Copy</button><button data-every>Copy all changed</button></div>
  <p></p>`;
const headView = headPage.querySelector('canvas'), headSel = headPage.querySelector('select'), headSay = headPage.querySelector('p');
const headOpen = () => !devEl.hidden && !headPage.hidden;
const headIds = () => Object.keys(BASE).filter(id => BASE[id].kind === 'head');
const headGear = gear => headOpen() && ED.id ? { ...gear, head: { t: 'g', id: ED.id } } : gear;      // the portrait shows the helmet being worked on
function openHead() {
  if (!headSel.options.length) for (const id of headIds()) headSel.add(new Option(BASE[id].name, id));
  ED.worn = S.gear.head?.id || ''; ED.id = ED.worn || ED.id || headIds()[0]; ED.undo = [];
  showHero();
}
function toggleHead() {
  if (headOpen()) { toggleDev(false); headAway(); return; }
  devGo('head'); toggleDev(true); ED.put = true;
  const r = $('me').getBoundingClientRect(), w = devEl.offsetWidth;
  devEl.style.left = Math.max(0, Math.min(innerWidth - w, r.right + 60)) + 'px'; devEl.style.top = '8px';
}
function setHead(change, keep = true) {
  const old = headOf(ED.id), now = { ...old, ...change };
  if (keep) ED.undo.push(headEdits[ED.id]);
  for (const k of ['ix', 'iy', 'x', 'y']) now[k] = clampHead(now[k]);
  headEdits[ED.id] = now; saveHeads(); showHero();
}
function saveHeads() { try { localStorage.setItem(HEADS_KEY, JSON.stringify(Object.entries(headEdits).map(([id, h]) => headLine(id, h)))); } catch {} }
function drawHeadTab() {         // called by showHero
  const worn = S.gear.head?.id || '';
  if (!headOpen()) return;
  if (worn !== ED.worn) { ED.worn = worn; if (worn) { ED.id = worn; ED.undo = []; } }      // put on another one and the tab follows
  if (!ED.id) return;
  const g = headView.getContext('2d'), h = headOf(ED.id), at = headSpots(h, pic(wornName(ED.id))), c = blank(136, 168), p = c.getContext('2d');
  drawHero(p, { head: { t: 'g', id: ED.id } });
  g.imageSmoothingEnabled = false; g.setTransform(ZOOM, 0, 0, ZOOM, -VIEW_X * ZOOM, 0);
  g.drawImage(c, 0, 0);
  if (ED.mode === 'hide' || ED.mode === 'show') {      // a ghost of what is hidden, so it can be found again
    const mask = openMask(h.mask), s = blank(HEAD_W, HEAD_H), q = s.getContext('2d'); q.drawImage(pic('meskull'), 0, 0);
    const d = q.getImageData(0, 0, HEAD_W, HEAD_H); for (let i = 0; i < mask.length; i++) if (!mask[i]) d.data[i * 4 + 3] = 0; q.putImageData(d, 0, 0);
    q.globalCompositeOperation = 'source-atop'; q.globalAlpha = 0.6; q.fillStyle = '#c23457'; q.fillRect(0, 0, HEAD_W, HEAD_H);
    g.globalAlpha = 0.45; g.drawImage(s, at.sx, at.sy); g.globalAlpha = 1;
    g.strokeStyle = '#d3b56a'; g.lineWidth = 1 / ZOOM; g.strokeRect(at.sx, at.sy, HEAD_W, HEAD_H);
    if (ED.at) { const k = ED.size; g.strokeStyle = '#ffffff'; g.strokeRect(at.sx + Math.floor(ED.at[0] - k / 2 + 0.5), at.sy + Math.floor(ED.at[1] - k / 2 + 0.5), k, k); }
  }
  g.setTransform(1, 0, 0, 1, 0, 0);
  headSel.value = ED.id;
  for (const b of headPage.querySelectorAll('[data-mode]')) b.setAttribute('aria-pressed', b.dataset.mode === ED.mode);
  for (const b of headPage.querySelectorAll('[data-lay]')) b.setAttribute('aria-pressed', b.dataset.lay === h.lay);
  headPage.querySelector('input').value = ED.size; headPage.querySelector('output').textContent = ED.size + ' px';
  headPage.querySelector('[data-undo]').disabled = !ED.undo.length; headPage.querySelector('[data-fresh]').disabled = !headEdits[ED.id];
  const n = Object.keys(headEdits).length, every = headPage.querySelector('[data-every]'); every.disabled = !n; if (!every.dataset.busy) every.textContent = `Copy all changed (${n})`;
  headSay.textContent = `Skull ${h.x}, ${h.y}. Helmet ${h.ix}, ${h.iy}. Drag or use the arrow keys (Shift for 5). Right click a button, or the picture while moving, to put that back to the default. With a brush the right button does the opposite.`;
}
function headAt(e) {             // the skull's own pixels
  const r = headView.getBoundingClientRect(), h = headOf(ED.id), k = VIEW / r.width;
  return [(e.clientX - r.left) * k + VIEW_X - (HEAD_X - HEAD_W / 2 + h.x), (e.clientY - r.top) * k - (HEAD_Y - HEAD_H / 2 + h.y)];
}
function brushHead(a, b) {       // everything between two points of a stroke
  const mask = openMask(headOf(ED.id).mask), k = ED.size, n = Math.max(1, Math.ceil(Math.hypot(b[0] - a[0], b[1] - a[1])));
  for (let i = 0; i <= n; i++) {
    const x0 = Math.floor(a[0] + (b[0] - a[0]) * i / n - k / 2 + 0.5), y0 = Math.floor(a[1] + (b[1] - a[1]) * i / n - k / 2 + 0.5);
    for (let y = Math.max(0, y0); y < Math.min(HEAD_H, y0 + k); y++) for (let x = Math.max(0, x0); x < Math.min(HEAD_W, x0 + k); x++) mask[y * HEAD_W + x] = ED.drag.hide;
  }
  setHead({ mask: packMask(mask) }, false);
}
headView.addEventListener('pointerdown', e => {
  if (!ED.id || ED.drag || (e.button && (ED.mode === 'skull' || ED.mode === 'item'))) return;
  e.preventDefault(); headView.setPointerCapture(e.pointerId);
  const h = headOf(ED.id), at = headAt(e); ED.undo.push(headEdits[ED.id]);
  if (ED.mode === 'skull' || ED.mode === 'item') ED.drag = { x: e.clientX, y: e.clientY, h };
  else { ED.drag = { last: at, hide: (ED.mode === 'hide') !== (e.button === 2) ? 1 : 0 }; brushHead(at, at); }
});
headView.addEventListener('pointermove', e => {
  const d = ED.drag; ED.at = headAt(e);
  if (d && d.last) { brushHead(d.last, ED.at); d.last = ED.at; }
  else if (d) {
    const k = VIEW / headView.getBoundingClientRect().width, dx = Math.round((e.clientX - d.x) * k), dy = Math.round((e.clientY - d.y) * k);
    setHead(ED.mode === 'skull' ? { x: d.h.x + dx, y: d.h.y + dy } : { ix: d.h.ix + dx, iy: d.h.iy + dy }, false);
  } else drawHeadTab();
});
for (const n of ['pointerup', 'pointercancel']) headView.addEventListener(n, () => { ED.drag = null; });
headView.addEventListener('pointerleave', () => { ED.at = null; drawHeadTab(); });
const HEAD_PARTS = { skull: ['x', 'y'], item: ['ix', 'iy'], hide: ['mask'], show: ['mask'], lay: ['lay'] };
function resetHead(part) {       // one thing back to how it is in the list up there, the rest stays
  const old = headOf(ED.id), now = HEADS[ED.id] || HEAD_REST, change = Object.fromEntries(HEAD_PARTS[part].map(k => [k, now[k]]));
  if (HEAD_PARTS[part].some(k => old[k] !== now[k])) setHead(change);
}
headPage.addEventListener('contextmenu', e => {
  const b = e.target.closest('button'), d = b ? b.dataset : {};
  if (e.target === headView) { if (ED.mode === 'skull' || ED.mode === 'item') resetHead(ED.mode); return; }      // with a brush the right button paints
  if (d.mode) resetHead(d.mode);
  if (d.lay) resetHead('lay');
  if (d.all) resetHead('hide');
  if (e.target.closest('label')) { ED.size = 3; drawHeadTab(); }
});
headSel.onchange = () => { ED.id = headSel.value; ED.undo = []; showHero(); };
headPage.addEventListener('input', e => { if (e.target.type === 'range') { ED.size = +e.target.value; drawHeadTab(); } });
function copyHeads(ids, b) {
  const t = 'Chest Nut heads\n' + ids.map(id => headLine(id, headOf(id))).join('\n'), was = b.textContent;
  const done = () => { b.dataset.busy = 1; b.textContent = 'Copied'; setTimeout(() => { delete b.dataset.busy; b.textContent = was; drawHeadTab(); }, 1500); };
  navigator.clipboard ? navigator.clipboard.writeText(t).then(done, () => prompt('Copy this:', t)) : prompt('Copy this:', t);
}
headPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset; if (!b) return;
  if (d.step) { const all = headIds(); ED.id = all[(all.indexOf(ED.id) + +d.step + all.length) % all.length]; ED.undo = []; showHero(); }
  if (d.mode) { ED.mode = d.mode; drawHeadTab(); }
  if (d.lay) setHead({ lay: d.lay });
  if (d.all) setHead({ mask: d.all });
  if ('undo' in d || 'fresh' in d) {
    if ('fresh' in d) ED.undo.push(headEdits[ED.id]);
    const old = 'undo' in d ? ED.undo.pop() : null;
    if (old) headEdits[ED.id] = old; else delete headEdits[ED.id];
    saveHeads(); showHero();
  }
  if ('one' in d) copyHeads([ED.id], b);
  if ('every' in d) copyHeads(Object.keys(headEdits), b);
});
addEventListener('keydown', e => {
  const way = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] }[e.key];
  if (!way || !headOpen() || /INPUT|SELECT/.test(e.target.tagName)) return;
  e.preventDefault();
  const h = headOf(ED.id), k = e.shiftKey ? 5 : 1;
  setHead(ED.mode === 'item' ? { ix: h.ix + way[0] * k, iy: h.iy + way[1] * k } : { x: h.x + way[0] * k, y: h.y + way[1] * k });
});
const headAway = () => { if (ED.put) devEl.style.left = devEl.style.top = ''; ED.put = false; };      // the panel goes back to its own place
devEl.addEventListener('click', e => { const d = e.target.dataset; if (!('x' in d) && !d.go) return; if (d.go !== 'head') headAway(); showHero(); });      // and the portrait to what you wear
$('headBtn').onclick = toggleHead;
