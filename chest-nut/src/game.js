const $ = id => document.getElementById(id);
const KEY = 'chestnut.save', OWNER = 'chestnut.owner';
const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
const rnd = n => Math.random() * n, pick = a => a[Math.floor(rnd(a.length))];
const fmt = n => Math.floor(n).toLocaleString('en-US');
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const store = {
  get(k) { try { return localStorage.getItem(k); } catch { return null; } },
  set(k, v) { try { localStorage.setItem(k, v); return true; } catch { return false; } },
};
const COLS = 12, ROWS = 10, FLOOR_MAX = 600, POINTS = 3;
const ATTRS = [['girth', 'Girth', '1% e-peen'], ['luck', 'Luck', '1% better drops'], ['grip', 'Grip', '2% faster popping'], ['greed', 'Greed', '2% more gold']];

function tall(cm) {
  if (cm < 100) return `${Math.round(cm)} cm`;
  if (cm < 100000) return `${(cm / 100).toFixed(cm < 1000 ? 2 : 1)} m`;
  return `${(cm / 100000).toLocaleString('en-US', { maximumFractionDigits: cm < 1e7 ? 2 : 0 })} km`;
}
function span(ms) {
  const m = Math.floor(ms / 60000), h = Math.floor(m / 60), d = Math.floor(h / 24);
  return d ? `${d}d ${h % 24}h` : h ? `${h}h ${m % 60}m` : `${m}m`;
}

// ---------------------------------------------------------------- state
const fresh = () => ({
  v: 2, wait: START_CHESTS, gold: 2, acc: 0, last: Date.now(), openMs: 0, bestOpen: 0, maxWait: START_CHESTS,
  bag: [], gear: {}, ground: [], coins: 0, lvl: 1, xp: 0, pts: 0, attr: { girth: 0, luck: 0, grip: 0, greed: 0 }, filter: 0, bare: 0, tab: 'gear',
  found: {}, shiny: {}, made: {}, tower: [], cm: 0, top: 0,
  popped: 0, goldPopped: 0, smushed: 0, bestHaul: 0, brags: {}, mute: false, since: Date.now(),
  zone: '', been: {}, left: {},      // where you are, where you have been, and what you left on the ground there (atlas.js)
});
let S = fresh(), missed = 0, active = true;
let held = null;          // the item on the cursor
let G = [];               // things on the ground: { it, x, y, t flight, sx, sy, lab }

function parse(txt) {
  const o = JSON.parse(txt), f = fresh();
  if (!o || typeof o !== 'object' || !Array.isArray(o.tower)) throw new Error('not a save');
  for (const k in f) {
    if (typeof o[k] !== typeof f[k] || o[k] === null || Array.isArray(o[k]) !== Array.isArray(f[k])) continue;
    if (typeof f[k] === 'number' && !(o[k] >= 0 && Number.isFinite(o[k]))) continue;
    f[k] = o[k];
  }
  f.v = 2;
  f.tower = f.tower.filter(id => Object.hasOwn(PIECE, id));
  f.wait = Math.floor(f.wait);
  f.gold = Math.min(Math.floor(f.gold), f.wait);
  f.lvl = clamp(Math.floor(f.lvl), 1, 9999); f.filter = Math.floor(f.filter) % 3; f.bare = f.bare ? 1 : 0;
  const at = f.attr; f.attr = {};
  for (const [k] of ATTRS) f.attr[k] = at[k] > 0 && Number.isFinite(at[k]) ? Math.floor(at[k]) : 0;
  f.ground = f.ground.map(cleanItem).filter(Boolean).slice(0, FLOOR_MAX);
  const left = f.left; f.left = {};      // a zone that is gone by now gives back what was lying in it
  for (const [z, all] of Object.entries(left)) { const its = (Array.isArray(all) ? all : []).map(cleanItem).filter(Boolean).slice(0, FLOOR_MAX); if (!its.length) continue; if (nodeOf(z) && z !== f.zone) f.left[z] = its; else f.ground.push(...its); }
  const loose = [], bag = f.bag.map(cleanItem).filter(Boolean), gear = f.gear;
  f.bag = []; f.gear = {};
  for (const s in SLOTS) { const it = cleanItem(gear[s]); if (it && goesIn(it, s)) f.gear[s] = it; }
  { const it = cleanItem(gear.neck); if (it && it.t === 'g') loose.push(it); }      // there used to be a neck slot
  if (!TABS.some(t => t[0] === o.tab)) { f.tab = 'gear'; loose.push(...bag.splice(0).sort(bagOrder)); }      // and one bag for everything: pack it neatly into the tabs
  for (const it of bag) if (it.t !== 'c' && blockers(f.bag, it, it.x, it.y)?.length === 0) f.bag.push(it); else loose.push(it);
  // saves from before the bag was a grid only had a number per item
  if (o.inv && !o.bag) for (const m of ITEMS) if (o.inv[m.id] >= 1) loose.push({ t: 'm', id: m.id, n: Math.floor(o.inv[m.id]) });
  for (const it of loose) if (it.t === 'c') f.coins += it.n; else if (!stow(f.bag, it)) f.ground.push(it);
  f.top = Math.max(f.top, f.cm);
  return f;
}
function load() {
  const txt = store.get(KEY);
  if (!txt) return;
  try { S = parse(txt); } catch { store.set(KEY + '.broken', txt); return; }
  const gone = Math.max(0, Date.now() - S.last);
  // A refresh, or the browser putting a sleeping tab away by itself, still counts as open.
  if (gone > 15000 && !document.wasDiscarded) {
    missed = Math.floor(gone / CHEST_MS);
    S.last = Date.now();
    S.openMs = 0;
  }
}
function unpackGround() { held = null; G = []; for (const it of S.ground) lay(it, 0, 0, true); }
let saveOk = true;
function packed() {
  const ground = G.map(g => ({ ...g.it, gx: +g.x.toFixed(3), gy: +g.y.toFixed(3) }));
  if (held) ground.push({ ...held, gx: 0.5, gy: 0.5 });
  return JSON.stringify({ ...S, ground });
}
function save() { if (active) saveOk = store.set(KEY, packed()); }

// ---------------------------------------------------------------- the clock
// Real time decides everything, so throttled background timers can't lose a chest.
function tick() {
  if (!active) return;
  const now = Date.now(), dt = Math.max(0, now - S.last);
  S.last = now;
  S.acc += dt; S.openMs += dt;
  S.bestOpen = Math.max(S.bestOpen, S.openMs);
  const n = Math.floor(S.acc / CHEST_MS);
  if (n) {
    S.acc -= n * CHEST_MS;
    if (document.hidden) awayGain += n;
    addChests(n);
  }
  showTab();
}
function addChests(n) {
  const chance = GOLD_CHANCE * (1 + stats().gc / 100);
  S.wait += n;
  for (let i = 0; i < Math.min(n, 1e5); i++) if (Math.random() < chance) S.gold++;
  S.maxWait = Math.max(S.maxWait, S.wait);
  checkBrags();
  save();
}
let shownTitle = '', shownIcon = '';
function showTab() {
  const t = S.wait ? `(${S.wait}) chest nut` : 'chest nut';
  if (t !== shownTitle) document.title = shownTitle = t;
  const lvl = S.wait ? (S.gold ? 'gold' : 'wood') : 'none';
  if (lvl !== shownIcon) {
    shownIcon = lvl;
    const c = document.createElement('canvas'); c.width = c.height = 32;
    const g = c.getContext('2d'); g.imageSmoothingEnabled = false;
    if (lvl === 'none') g.globalAlpha = 0.45;
    g.drawImage(pic(lvl === 'gold' ? 'small4' : 'small0'), 0, 4, 32, 25);
    $('icon').href = c.toDataURL();
  }
}
let awayGain = 0, awayTimer = 0;
function banner(html, ms = 6000) {
  $('away').innerHTML = html;
  $('away').classList.add('on');
  clearTimeout(awayTimer);
  awayTimer = setTimeout(() => { $('away').classList.remove('on'); nextToast(); }, ms);
  $('toasts').innerHTML = '';                          // they share one place
}
document.addEventListener('visibilitychange', () => {
  if (document.hidden) { chain.on = false; letGo(); awayGain = 0; save(); return; }
  tick();
  if (awayGain) banner(`+${fmt(awayGain)} chest${awayGain > 1 ? 's' : ''} while you were busy`);
  awayGain = 0;
  dirty = true;
});

// ---------------------------------------------------------------- sound
let ac = null, bus = null, lastPop = 0, combo = 0, comboAt = 0;
function audio() {
  if (S.mute) return null;
  if (!ac) {
    try { ac = new AudioContext(); } catch { return null; }
    bus = ac.createDynamicsCompressor();
    const v = ac.createGain(); v.gain.value = 0.5;
    bus.connect(v).connect(ac.destination);
  }
  if (ac.state === 'suspended') ac.resume();
  return ac;
}
function note(f0, f1, len, vol, type = 'triangle', delay = 0) {
  if (!audio()) return;
  const t = ac.currentTime + delay, o = ac.createOscillator(), g = ac.createGain();
  o.type = type;
  o.frequency.setValueAtTime(f0, t);
  o.frequency.exponentialRampToValueAtTime(f1, t + len);
  g.gain.setValueAtTime(vol, t);
  g.gain.exponentialRampToValueAtTime(0.001, t + len);
  o.connect(g).connect(bus);
  o.start(t); o.stop(t + len);
}
function crack(vol) {
  if (!audio()) return;
  const n = ac.sampleRate * 0.05 | 0, b = ac.createBuffer(1, n, ac.sampleRate), d = b.getChannelData(0);
  for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * (1 - i / n) ** 3;
  const s = ac.createBufferSource(), g = ac.createGain();
  s.buffer = b; g.gain.value = vol; s.connect(g).connect(bus); s.start();
}
const SCALE = [0, 2, 4, 7, 9];
const step = i => 2 ** ((SCALE[i % 5] + 12 * Math.floor(i / 5)) / 12);
function popSound() {
  const now = performance.now();
  if (now - comboAt > 600) combo = 0;
  comboAt = now;
  combo++;
  if (now - lastPop < 28) return;
  lastPop = now;
  const f = 220 * step(Math.min(14, Math.floor(combo / 6)) + Math.floor(rnd(2)));
  note(f, f * 2.2, 0.08, 0.22);
  crack(0.16);
}
function fanfare(r) {
  const n = [0, 0, 2, 4, 6, 9][r];
  for (let i = 0; i < n; i++) note(440 * step(i), 440 * step(i), 0.28, 0.16, r >= 4 ? 'square' : 'triangle', i * 0.07);
}
let clinkAt = 0;
function clink(it) {      // each kind of thing sounds different going into the bag
  const now = performance.now();
  if (now - clinkAt < 30) return;
  clinkAt = now;
  if (it.t === 'c') { note(1500, 1900, 0.07, 0.12, 'square'); note(2000, 2400, 0.09, 0.1, 'square', 0.05); }
  else if (it.t === 'o') { note(900, 1500, 0.18, 0.16); }
  else if (it.t === 'm') { note(420, 300, 0.06, 0.22); crack(0.08); }
  else { note(180, 90, 0.1, 0.35); crack(0.2); }
}

// ---------------------------------------------------------------- the character
let cachedStats = null;
function stats() {
  if (cachedStats) return cachedStats;
  const t = {};
  for (const a of AFFIX) t[a.k] = 0;
  for (const s in S.gear) for (const [i, v] of S.gear[s].a) t[AFFIX[i].k] += v;
  for (const [k] of ATTRS) t[k] += S.attr[k];
  return cachedStats = t;
}
function peen() { const t = stats(); return (S.cm + t.cm) * (1 + (t.pct + t.girth) / 100); }
const xpNeed = l => Math.round(90 * 1.14 ** (l - 1));
function gainXp(n) {
  S.xp += n * (1 + stats().xp / 100);
  let up = 0;
  while (S.xp >= xpNeed(S.lvl)) { S.xp -= xpNeed(S.lvl); S.lvl++; S.pts += POINTS; up++; }
  if (up) { toast(`Level ${S.lvl}`, 4); for (let i = 0; i < 5; i++) note(330 * step(i), 330 * step(i), 0.3, 0.16, 'square', i * 0.08); checkBrags(); }
}
// after anything that can change the e-peen
function grown() {
  cachedStats = null;
  const before = rankAt(S.top), now = peen();
  if (now > S.top) {
    S.top = now;
    if (rankAt(now) > before) { const r = RANKS[rankAt(now)]; toast(`${r[1]}: taller than ${r[2]}`, 4); fanfare(4); }
  }
  checkBrags(); dirty = bagDirty = true;
}

// ---------------------------------------------------------------- the bag
// S.bag is one list of everything in it; which tab (gear.js) an item is in follows from what it is, and x, y are its place in that tab.
const onTab = () => S.bag.filter(it => tabOf(it) === S.tab);
function openTab(id) { if (S.tab !== id) { S.tab = id; hideTip(); showBag(); } }
// What is in the way at x, y. null means it doesn't fit on the board at all.
function blockers(bag, it, x, y) {
  const [w, h] = sizeOf(it);
  if (x < 0 || y < 0 || x + w > COLS || y + h > ROWS) return null;
  return bag.filter(o => { const [a, b] = sizeOf(o); return o !== it && tabOf(o) === tabOf(it) && x < o.x + a && x + w > o.x && y < o.y + b && y + h > o.y; });
}
const stacks = (a, b) => a.t !== 'g' && a.t === b.t && a.id === b.id;
function stow(bag, it) {
  const same = bag.find(o => stacks(o, it));
  if (same) { same.n += it.n; return true; }
  const [w, h] = sizeOf(it);
  for (let x = 0; x <= COLS - w; x++) for (let y = 0; y <= ROWS - h; y++)
    if (!blockers(bag, it, x, y).length) { it.x = x; it.y = y; bag.push(it); return true; }
  return false;
}
function take(it) { S.bag.splice(S.bag.indexOf(it), 1); bagDirty = true; }
function have(id) { return S.bag.reduce((n, it) => n + (it.t === 'm' && it.id === id ? it.n : 0), 0); }
function spend(it, n) { it.n -= n; if (it.n <= 0) { if (S.bag.includes(it)) take(it); else if (held === it) held = null; } bagDirty = dirty = true; }
function pay(id, n) { for (const it of [...S.bag]) if (n > 0 && it.t === 'm' && it.id === id) { const k = Math.min(n, it.n); spend(it, k); n -= k; } }

// pick something up off the ground; false when the bag is full
function collect(it) {
  if (it.t === 'c') { S.coins += it.n; clink(it); bagDirty = true; return true; }
  if (!stow(S.bag, it)) return false;
  clink(it); bagDirty = dirty = true;
  return true;
}
const keep = it => { if (it && !stow(S.bag, it)) drop(it); bagDirty = dirty = true; };
const priceTag = it => Math.max(1, Math.round((it.t === 'c' ? it.n : [1, 3, 10, 40, 200, 1000][rarOf(it)] * (it.t === 'g' ? 2 : 1) * it.n) * (it.t === 'c' ? 1 : 1 + stats().greed * 0.02)));
function sellItem(it) {
  S.coins += priceTag(it);
  clink({ t: 'c' }); bagDirty = dirty = true;
}
function bagOrder(a, b) {
  const [w, h] = sizeOf(a), [u, v] = sizeOf(b);
  return v * u - w * h || v - h || (a.t > b.t ? -1 : a.t < b.t ? 1 : 0) || rarOf(b) - rarOf(a) || (a.id > b.id ? 1 : -1);
}

function slotFor(it) {
  const fit = Object.keys(SLOTS).filter(s => goesIn(it, s));
  return fit.find(s => !S.gear[s]) || fit.reduce((a, b) => S.gear[b].r < S.gear[a].r ? b : a);      // all ten rings on: the most common one goes
}
function wear(it, slot) {    // returns what was worn there before
  const old = S.gear[slot] || null;
  S.gear[slot] = it;
  clink(it); grown(); save();
  return old;
}
function smush(it) {
  const m = ITEM[it.id];
  if (m.rar >= 5) return say('Nothing is better than mythic');
  if (it.n < SMUSH) return say(`Smushing takes ${SMUSH} of them`);
  spend(it, SMUSH); S.smushed++;
  const got = trinket(m.rar + 1);
  toast('+1 ' + nameOf(got), rarOf(got), bagArt(got).url);
  keep(got);
  note(300, 80, 0.16, 0.35, 'sawtooth'); crack(0.3);
  if (m.rar) fanfare(m.rar + 1);
  checkBrags(); save();
}
let arm = null;
function applyOrb(orb, g) {
  if (g.t !== 'g') return say('Orbs only work on gear');
  if (orb.id === 'redo') { if (!g.r) return say('It has no bonuses to reroll'); g.a = rollAffixes(g.r, S.lvl); }
  if (orb.id === 'more') { if (g.r >= 4) return say('Already as extra as it gets'); g.a = [...g.a]; g.r++; while (g.a.length < g.r) { const a = rollAffixes(1, S.lvl)[0]; if (!g.a.some(o => o[0] === a[0])) g.a.push(a); } }
  if (orb.id === 'yolo') {
    if (g.r >= 5) return say('Even you know better');
    if (Math.random() < 0.5) { g.r = Math.min(5, g.r + 2); g.a = rollAffixes(g.r, S.lvl); }
    else {
      const slot = Object.keys(S.gear).find(s => S.gear[s] === g);
      if (slot) delete S.gear[slot]; else if (S.bag.includes(g)) take(g);
      spend(orb, 1); keep({ t: 'm', id: 'pebb', n: 1 });
      note(200, 40, 0.5, 0.4, 'sawtooth'); crack(0.5); toast('It is a toadstool now', 5, bagArt({ t: 'm', id: 'pebb' }).url);
      if (!S.bag.includes(orb)) setArm(null);
      grown(); save(); return true;
    }
  }
  spend(orb, 1);
  if (!S.bag.includes(orb)) setArm(null);
  note(500, 1600, 0.25, 0.2); fanfare(Math.max(2, g.r));
  grown(); save();
  return true;
}
function setArm(orb) { arm = orb; document.body.classList.toggle('arm', !!orb); bagDirty = true; }
function quickUse(it) {
  if (it.t === 'm') smush(it);
  else if (it.t === 'o') { setArm(arm === it ? null : it); if (arm) { openTab('gear'); toast(`Click the gear to use ${nameOf(it)} on. Esc to cancel.`, 0, bagArt(it).url); } }
  else if (it.t === 'g') { if (S.bag.includes(it)) take(it); keep(wear(it, slotFor(it))); }
}

// ---------------------------------------------------------------- loot
function roll(weights) {
  let t = rnd(weights.reduce((a, b) => a + b, 0));
  for (let i = 0; i < weights.length; i++) if ((t -= weights[i]) < 0) return i;
  return 0;
}
const WEIGHTS = RARITY.map(r => r.weight);
const rollRar = (gold, extra = 1) => roll((gold ? GOLD_WEIGHTS : WEIGHTS).map((w, i) => w * ((1 + stats().luck / 100) * extra) ** (i * 0.5)));
function trinket(r, m = pick(BY_RAR[r])) {
  S.found[m.id] = (S.found[m.id] || 0) + 1;
  if (!S.shiny[m.id] && Math.random() < SHINY_CHANCE) { S.shiny[m.id] = 1; toast('Shiny! ' + m.name, m.rar, bagArt({ t: 'm', id: m.id }).url); }
  return { t: 'm', id: m.id, n: 1 };
}
// One entry of a loot set (the keys are explained in world.js) becomes a real item.
function lootItem(key, gold) {
  const id = key.slice(2), gear = id => makeGear(rollRar(gold), S.lvl, id);
  if (key === 'c') return { t: 'c', id: 'coin', n: Math.ceil((5 + rnd(20)) * (1 + S.lvl * 0.15) * (gold ? 8 : 1) * (1 + stats().greed * 0.02)) };
  if (key === 'm*') return trinket(rollRar(gold));
  if (key === 'g*') return gear();
  if (key === 'o*') return { t: 'o', id: ORBS[roll(ORBS.map(o => o.weight))].id, n: 1 };
  if (key.startsWith('g*')) return gear(pick(BASES.filter(b => b.kind === id)).id);
  if (key.startsWith('m:')) return trinket(ITEM[id].rar, ITEM[id]);
  if (key.startsWith('g:')) return gear(id);
  if (key.startsWith('o:')) return { t: 'o', id, n: 1 };
  const one = key.startsWith('l*') ? pick(pickable.filter(k => k.startsWith(`l_${id}_`))) : key;
  return BASE[one] ? gear(one) : { t: 'm', id: one, n: 1 };
}
const rollLoot = look => openKeys(look).map(k => lootItem(k, look === GOLDEN));
function loot(gold, x, y, look) {
  S.wait--; S.popped++;
  if (gold) { S.gold--; S.goldPopped++; }
  for (let n = Math.random() * 100 < stats().dbl ? 2 : 1; n--;) for (const it of rollLoot(look)) {
    lay(it, x, y);
    if (!haul.best || rarOf(it) > rarOf(haul.best)) haul.best = it;
  }
  gainXp(gold ? 40 : 10);
  haul.n++; haul.at = performance.now();
  S.bestHaul = Math.max(S.bestHaul, haul.n);
  dirty = true;
}
const newHaul = () => ({ n: 0, best: null, at: 0 });
let haul = newHaul();
function showHaul() {
  const h = haul;
  haul = newHaul();
  checkBrags(); save();
  if (h.n >= 10) banner(`Popped ${fmt(h.n)}<br>` + (h.best ? `Best: <span style="color:${RARITY[rarOf(h.best)].color}">${nameOf(h.best)}</span>` : 'All empty'));
}

function toast(text, rar, url) {
  const d = document.createElement('div');
  if (url) { const i = new Image(); i.src = url; i.alt = ''; d.append(i); }
  const s = document.createElement('span');
  s.textContent = text; s.style.color = RARITY[rar].color;
  d.append(s);
  toastLine.push(d); if (toastLine.length > 4) toastLine.shift();
  nextToast();
}
// One message at a time, in the strip between the labels and the buttons under them. The next one has to wait a moment.
const toastLine = []; let toastAt = 0, toastTimer = 0;
function nextToast() {
  clearTimeout(toastTimer);
  if ($('away').classList.contains('on')) return;      // comes back here when that is over
  const now = performance.now(), on = $('toasts').firstChild, left = on ? toastAt + (toastLine.length ? 1500 : 4500) - now : 0;
  if (left > 0) { toastTimer = setTimeout(nextToast, left + 5); return; }
  if (on) on.remove();
  if (!toastLine.length) return;
  $('toasts').append(toastLine.shift()); toastAt = now;
  toastTimer = setTimeout(nextToast, toastLine.length ? 1500 : 4500);
}
let saidAt = 0, said = '';
function say(t) {
  const now = performance.now();
  if (t === said && now - saidAt < 1500) return false;
  said = t; saidAt = now; toastLine.length = 0; $('toasts').innerHTML = ''; $('away').classList.remove('on'); toast(t, 0);      // the answer to a click doesn't wait in line
 note(160, 120, 0.12, 0.2, 'square');
  return false;
}
function checkBrags() {
  for (const b of BRAGS) if (!S.brags[b.id] && b.test(S)) {
    S.brags[b.id] = Date.now();
    toast('Brag: ' + b.name, 1);
    if (tab !== 'brags') document.querySelector('[data-tab=brags]').classList.add('new');
    dirty = true;
  }
}

// ---------------------------------------------------------------- the ground and the chest tower
// Two canvases: the scenery, and over it the items and labels. All sizes and places on them are in pixels of art, R of those are a unit of the layout (art.js).
const cv = $('field'), cx = cv.getContext('2d'), uv = $('ground'), ux = uv.getContext('2d');
let W = 0, H = 0, dpr = 0, FW = 0, back = null, box = 'chest', CW = 60, CH = 45, flash = 0;
let LIFT = 0;                                          // how far the skull reaches up over the top bar
let SPINE = 30, FOOT = 94;                            // width of the backbone on either side of the chests, height of the ornament they stand on
let FL = 0, TX = 0;                                   // the ground is FW wide and starts at FL, right of the monsters; the chest tower starts at TX
let den = null, dens = [];                            // the monster column (null: no room or switched off) and who stands in it, bottom one first
const big = name => pic(box === 'chest' ? name : name + 'small');
const boxPic = c => pic(box + c.pal);
let stack = [];                                        // chests you can see, bottom one first
const bits = [], chain = { on: false, t: 0, n: 0 };
const mouse = { x: -99, y: -99, mode: '', t: 0, n: 0 };
let TOP = 92, FLOOR_BAR = 114;                         // no labels up there next to the counter, nor down where the messages and the buttons are

// A skull on a canvas of its own: it rises out of the yard and over the top bar. The left one looks the other way.
const flipped = im => { const c = blank(im.width, im.height), g = c.getContext('2d'); g.scale(-1, 1); g.drawImage(im, -im.width, 0); return c; };
function crown(mc, m, mid) {
  const lift = Math.min(Math.round(m.height * 0.3), $('yard').parentElement.offsetTop * R), left = Math.round(mid - m.width / 2), g = mc.getContext('2d');
  mc.width = m.width + 5; mc.height = m.height;
  g.drawImage(m, 5, 4); g.globalCompositeOperation = 'source-in'; g.fillStyle = '#000000'; g.fillRect(0, 0, mc.width, lift);      // its shadow on the bar, the one on the ground is in drawBack
  g.clearRect(0, lift, mc.width, m.height);
  const s = blank(mc.width, mc.height); s.getContext('2d').drawImage(mc, 0, 0);
  g.globalCompositeOperation = 'source-over'; g.clearRect(0, 0, mc.width, mc.height); g.globalAlpha = 0.6; g.drawImage(s, 0, 0); g.globalAlpha = 1; g.drawImage(m, 0, 0);
  mc.style.left = $('yard').offsetLeft + left / R + 'px'; mc.style.top = $('yard').offsetTop - lift / R + 'px'; mc.style.width = mc.width / R + 'px';
  // the bottom of its teeth: nothing in the column shows above this line
  const mx = Math.round(m.width * 0.4), mw = Math.round(m.width * 0.2), t = blank(m.width, m.height).getContext('2d'); t.drawImage(m, 0, 0);
  const a = t.getImageData(mx, 0, mw, m.height).data; let low = 0;
  for (let i = 3; i < a.length; i += 4) if (a[i]) low = Math.floor((i >> 2) / mw) + 1 - lift;
  return [lift, low];
}
// The 720p button: the page gets a 1280 x 720 box in the middle of the window.
const FRAME = { on: false, w: 1280, h: 720 }, FRAME_KEY = 'chestnut.frame';
function setFrame(on) {
  FRAME.on = on;
  document.documentElement.classList.toggle('framed', on);
  $('frame720').setAttribute('aria-pressed', on);
  try { localStorage.setItem(FRAME_KEY, on ? 1 : 0); } catch {}
}
try { if (localStorage.getItem(FRAME_KEY) === '1') setFrame(true); } catch {}
$('frame720').onclick = () => { setFrame(!FRAME.on); hideTip(); resize(); scrollTo(0, 0); };
const ROOM = 290;                                     // the least the ground keeps between the two columns, in units
// One layout for every screen: how many pixels of the screen a unit gets, for a window of w x h of them. It needs 1280 x 600
// units: 720p is 1, 1080p 1.5, 1440p 2 and 4K 3, also with the browser's own bars. Those steps are sharp, so they win unless
// they would leave a lot of the window unused, then it is something in between. Windows' own scaling makes no difference.
const STEPS = [1, 1.5, 2, 3, 4, 4.5, 6, 8];
function fitScale(w, h) {
  const step = STEPS.filter(s => w >= 1280 * s - s && h >= 600 * s - s).pop() || 1, free = Math.min(w / 1280, h / 680);
  return free > step * 1.1 ? free : step;
}
let fitted = '';
function fit() {
  const d = devicePixelRatio || 1, w = (FRAME.on ? FRAME.w : innerWidth) * d, h = (FRAME.on ? FRAME.h : document.documentElement.clientHeight) * d, key = [w, h, d, FRAME.on].join();
  if (key === fitted) return;
  const first = !fitted, was = R, s = FRAME.on ? d : fitScale(w, h);
  fitted = key; U = s / d; R = s === 1 || s === 2 || s === 4 || s === 8 ? 1 : 1.5; K = s / R;
  const root = document.documentElement, vw = w / s, vh = h / s, set = (k, v) => root.style.setProperty(k, v + 'px');
  document.body.style.zoom = U; root.classList.toggle('sharp', Number.isInteger(K));
  set('--vw', vw); set('--vh', vh); set('--least', vw < 1278 ? 1280 : 0);      // a window too small for all of it scrolls sideways
  // The bag's cells are always the same size, whole pixels of the art. The slots of the worn gear take what height is left
  // (besides the bag: top bar and frame 72, margins 43, the bag's frame 9, around the tabs 8), and air between the parts the rest.
  cell = R > 1 ? 80 / 3 : 26;
  const left = vh - 132 - cell * (ROWS + 1);
  unit = Math.floor(clamp(left / 6, cell + 2, 32.7) * R + 0.01) / R; slotGap = unit - cell > 5.5 ? 4 : R > 1 ? 8 / 3 : 2;
  set('--c', cell); set('--u', unit); set('--gap', slotGap); set('--air', Math.max(0, left - unit * 6));
  set('--ph', clamp(168 - (632 - vh), 136, 168));       // the portrait gives a little in low windows, so that every line under it fits
  bagDirty = dirty = true;
  if (first || R !== was) { dressPage(); drawTabs(); portrait = ''; fitPage($('sheetPaper')); }
  drawAtlas();
}
function resize() {
  fit(); fit();                                        // again in case a scroll bar just came or went, else it does nothing
  const r = $('yard').getBoundingClientRect(), even = v => Math.max(200, Math.ceil(v / U * R / 2 - 0.05) * 2), w = even(r.width), h = even(r.height);
  if (w === W && h === H && K === dpr && box === (R > 1 ? 'chest' : 'small')) return;
  const first = !W, same = w === W && h === H && box === (R > 1 ? 'chest' : 'small');
  W = w; H = h; dpr = K;
  for (const c of [cv, uv]) { c.width = Math.round(w * K); c.height = Math.round(h * K); c.style.width = w / R + 'px'; c.style.height = h / R + 'px'; }
  if (same) return;
  TOP = 92 * R; FLOOR_BAR = 114 * R;
  // Both columns always have the same size, the big set of art is one and a half times the small one.
  const two = MOBS_ON.on;
  box = R > 1 ? 'chest' : 'small'; CW = pic(box + 0).width; CH = pic(box + 0).height + 1;      // one pixel of air above each chest
  [SPINE, FOOT] = box === 'chest' ? [30, 94] : [20, 62];
  TX = W - CW - SPINE * 2 - 2;
  den = two ? { kind: box === 'chest' ? 'mob' : 'wee', w: CW, sp: SPINE, foot: FOOT, mid: SPINE + 2 + CW / 2, big: name => flipped(big(name)) } : null;
  FL = den ? den.w + den.sp * 2 + 2 : 0; FW = TX - FL;
  $('yard').style.setProperty('--shaft', (W - TX) / R + 'px'); $('yard').style.setProperty('--den', FL / R + 'px');
  [LIFT, mouth] = crown($('maw'), big('maw'), MID());
  $('maw2').hidden = !den; if (den) [den.lift, den.mouth] = crown($('maw2'), den.big('maw'), den.mid);
  drawBack();
  stack = []; dens = []; denCount = denShake = 0;
  fill(); fillDen();
  if (!first) { stack.forEach((c, i) => { c.y = H - FOOT - (i + 1) * CH; }); if (den) { let y = H - den.foot; for (const m of dens) m.y = y -= tallOf(m); } }
  relabel(); bagDirty = true;
}
// What stands around on the ground, from the map's list in art.js. Every size of window gets its own scatter, but always the same one.
let props = [];                                        // x = its middle, r = half its width; fx, y = the middle of its foot, fr = half the foot's width
function scatter() {
  let seed = 11; const rand = () => (seed = (seed * 48271) % 2147483647) / 2147483647;
  props = [];
  const add = (solid, x, y) => {
    const of = MAP.now.props.filter(p => p.solid === solid && !propOff.has(p.name) && !props.some(o => o.name === p.name && Math.hypot(o.x - x, o.y - y) < 330));      // no twins in sight of each other
    if (!of.length) return;
    let k = rand() * of.reduce((n, p) => n + p.often, 0); const { name, foot, mid } = of.find(p => (k -= p.often) < 0), im = pic(name), r = im.width / 2;
    x = clamp(x, FL + r * (FL ? 0.8 : 0.55), TX - r * 0.8);
    if (props.some(p => Math.hypot(p.x - x, (p.y - y) * 2) < (p.r + r) * 0.95)) return;
    props.push({ name, im, x, y, r, solid, fx: x + (mid * 2 - 1) * r, fr: r * foot });
  };
  for (let i = 0; i < 400; i++) {                      // the sides are cluttered, the middle is where loot lands
    const x = rand() * FW, y = 60 + rand() * (H - 90), mid = Math.hypot((x - FW / 2) / (FW * 0.42), (y - H * 0.62) / (H * 0.33));
    if (i % 3 ? props.length < FW * H / 21000 && mid > 1 : i < 60) add(i % 3 ? 1 : 0, FL + x, y);
  }
  props.sort((a, b) => a.y - b.y);
}
const inProp = (x, y) => props.some(p => p.solid && Math.abs(x - p.x) < p.r + 10 && y < p.y + p.fr / 2 + 12 && y > p.y + p.fr / 2 - p.im.height - 12);
function drawBack() {
  back = blank(W, H);
  const g = back.getContext('2d', { willReadFrequently: true });
  tile(g, pic(MAP.now.floor), 0, 0, W, H);
  scatter();
  const shade = new Float32Array(W * H).fill(1);       // each prop darkens the ground around its foot and to the right, away from the light
  for (const p of props) {
    const x0 = Math.round(p.x - p.r), y0 = Math.round(p.y + p.fr / 2 - p.im.height), sx = p.fx + p.fr * 0.22, rx = p.fr * 1.25, ry = p.fr * 0.68;
    for (let y = Math.max(0, Math.ceil(p.y - ry)); y < Math.min(H, p.y + ry); y++) for (let x = Math.max(0, Math.ceil(sx - rx)); x < Math.min(W, sx + rx); x++) {
      const d = Math.hypot((x - sx) / rx, (y - p.y) / ry); if (d < 1) shade[y * W + x] *= 1 - (p.solid ? 0.75 : 0.4) * Math.min(1, (1 - d) * 1.7);
    }
    const s = blank(p.im.width, p.im.height).getContext('2d'); s.drawImage(p.im, 0, 0);
    const a = s.getImageData(0, 0, p.im.width, p.im.height).data;
    for (let y = 0; y < p.im.height; y++) for (let x = 0; x < p.im.width; x++) { const u = x0 + x, v = y0 + y; if (a[(y * p.im.width + x) * 4 + 3] && u >= 0 && u < W && v >= 0 && v < H) shade[v * W + u] = 1; }
    g.drawImage(p.im, x0, y0);
  }
  // Two spines, from neck to loin: the vertebrae grow on the way down and are spread to meet the skull above and the tailbones below.
  const cols = [{ mid: MID(), w: CW, sp: SPINE, big, lift: LIFT, k: box === 'chest' ? 1 : 0.66 }];
  if (den) cols.push({ ...den, k: den.kind === 'mob' ? 1 : 0.66 });
  const spines = (g, dx, dy) => {
    for (const { mid, w, sp, big, lift, k } of cols) {
      const y0 = big('maw').height - lift, room = H - big('pelvis').height - y0, n = Math.max(1, Math.round(room / (17.5 * k)));
      const size = i => Math.min(5, Math.floor(i / n * 6)); let sum = 0, y = y0;
      for (let i = 0; i < n; i++) sum += 15 + size(i);
      for (let i = 0; i < n; i++) {
        const v = big('vert' + size(i)), step = (15 + size(i)) * room / sum;
        for (const x of [-1, 1]) g.drawImage(v, Math.round(mid + x * (w + sp) / 2 - v.width / 2) + dx, Math.round(y + step / 2 - v.height / 2) + dy);
        y += step;
      }
    }
  };
  {                                                    // the columns lie on the same ground and throw a shadow in their own shape
    const s = blank(W, H).getContext('2d'); spines(s, 5, 4);
    for (const { mid, big, lift } of cols) { const a = big('maw'), b = big('pelvis'); s.drawImage(a, Math.round(mid - a.width / 2) + 5, 4 - lift); s.drawImage(b, Math.round(mid - b.width / 2) + 5, H - b.height + 4); }
    const d = s.getImageData(0, 0, W, H).data; for (let i = 0; i < shade.length; i++) if (d[i * 4 + 3]) shade[i] *= 0.4;
  }
  // torchlight: every palette color at every brightness is looked up once, steps are dithered
  const [lr, lg, lb] = MAP.now.light, STEPS = 24, at = new Map(RGB.map((_, i) => [bits32(i), i])), dim = [];
  for (let s = 0; s <= STEPS; s++) { const k = s / STEPS * 1.1; dim.push(RGB.map(c => bits32(nearest(c[0] * k * lr, c[1] * k * lg, c[2] * k * lb)))); }
  const im = g.getImageData(0, 0, W, H), px = new Uint32Array(im.data.buffer);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    const d = Math.hypot((x - W / 2) / (W * 0.62), (y - H * 0.55) / (H * 0.62)), i = y * W + x;
    const k = Math.max(0.34, 0.98 - d * d * 0.5) * shade[i];
    px[i] = dim[Math.max(0, Math.min(STEPS, Math.floor(k * STEPS + BAYER[(y & 3) * 4 + (x & 3)] / 16)))][at.get(px[i])];
  }
  bare = new Uint8Array(W * H); for (let i = 0; i < bare.length; i++) bare[i] = at.get(px[i]);
  bones = blank(W, H); spines(bones.getContext('2d'), 0, 0);
  graded = ''; gradeWorld();
}
// The world sliders of the Post tab: they only touch the bare ground and what stands on it. The spines go on
// after that, loot, shadows and chests are drawn on top every frame.
let bare = null, bones = null, graded = '';            // bare: the ground as palette numbers
function gradeWorld() {
  const on = FX.on, key = on ? FX_WKEYS.map(k => FX[k]).join() : '';
  if (!bare || graded === key + '/' + on) return;
  graded = key + '/' + on;
  const g = back.getContext('2d'), im = g.createImageData(W, H), px = new Uint32Array(im.data.buffer), LV = 64, lut = new Uint32Array((LV + 1) * 256);
  const colors = on ? RGB.map(fxWorldColor) : RGB, vig = on ? FX.wvig : 0, from = FX.wvigsize;
  for (let s = 0; s <= LV; s++) colors.forEach((c, i) => { const [r, gr, b] = c.map(v => Math.round(v * s / LV)); lut[s * 256 + i] = (0xff000000 | b << 16 | gr << 8 | r) >>> 0; });
  for (let y = 0, i = 0; y < H; y++) for (let x = 0; x < W; x++, i++) {
    let s = LV;
    if (vig) {                                         // light stays where the loot lands
      const u = (x - FL - FW / 2) / (FW * 0.62), v = (y - H * 0.55) / (H * 0.68), t = Math.min(1, Math.max(0, (Math.sqrt(u * u + v * v) - from) / (1 - from)));
      s = Math.min(LV, Math.floor((1 - vig * t * t * (3 - 2 * t)) * LV + BAYER[(y & 3) * 4 + (x & 3)] / 16));
    }
    px[i] = lut[s * 256 + bare[i]];
  }
  g.putImageData(im, 0, 0); g.drawImage(bones, 0, 0);
}
fxWorldChanged = gradeWorld;
// Fog on the maps that have it: two banks of soft noise that wrap around and drift past each other. They cover the ground and
// what stands on it, never the loot, its labels or the spines. Made again only when the world sliders change its color.
let fogs = null, fogKey = '';
function fogBank(cells, seed, thick) {
  const w = 768, h = 384, c = blank(w, h), g = c.getContext('2d'), im = g.createImageData(w, h), sum = new Float32Array(w * h), smooth = t => t * t * (3 - 2 * t);
  const rand = () => (seed = (seed * 48271) % 2147483647) / 2147483647;
  for (let n = cells, amp = 0.5; n <= cells * 8; n *= 2, amp /= 2) {
    const grid = Array.from({ length: n * n }, rand);
    for (let y = 0; y < h; y++) {
      const v = y / h * n, y0 = Math.floor(v), ty = smooth(v - y0), a = y0 * n, b = (y0 + 1) % n * n;
      for (let x = 0; x < w; x++) {
        const u = x / w * n, x0 = Math.floor(u), x1 = (x0 + 1) % n, tx = smooth(u - x0), p = grid[a + x0], q = grid[b + x0];
        sum[y * w + x] += amp * ((p + (grid[a + x1] - p) * tx) * (1 - ty) + (q + (grid[b + x1] - q) * tx) * ty);
      }
    }
  }
  const color = RGB[nearest(168, 176, 184)], [r, gr, b] = FX.on ? fxWorldColor(color) : color, STEPS = 14;
  for (let i = 0; i < sum.length; i++) {
    const t = smooth(clamp((sum[i] - 0.33) / 0.34, 0, 1)), s = Math.floor(t * STEPS + BAYER[((i / w | 0) & 3) * 4 + (i & 3)] / 16) / STEPS;
    im.data.set([r, gr, b, Math.min(1, s) * thick * 255], i * 4);
  }
  g.putImageData(im, 0, 0);
  return c;
}
function drawFog() {
  if (!MAP.now.fog) return;
  if (!fogs || fogKey !== graded) { fogs = [fogBank(3, 77, 0.5), fogBank(5, 1234, 0.42)]; fogKey = graded; }
  const t = calm ? 0 : performance.now() / 1000;
  fogs.forEach((f, i) => {
    const dx = Math.floor(i ? -t * 7 : t * 12) % f.width, dy = Math.floor(Math.sin(t / 17 + i * 2) * 14) - 20;
    for (let y = dy; y < H; y += f.height) for (let x = dx > 0 ? dx - f.width : dx; x < W; x += f.width) ux.drawImage(f, x, y);
  });
  ux.drawImage(bones, 0, 0);
}
const MID = () => TX + SPINE + CW / 2;                 // the middle of the chest tower
let rush = 0;                                          // chests popped per second lately, sets how fast the tower falls
let mouth = 0;                                       // where the chests come out, set by resize

// The monsters on the left stand on each other just like the chests, each on its own slab. They are only there to look at:
// hit one and it bursts, nothing drops, the next one comes down. Which ones there are is in art.js, the Monsters tab picks.
// The boss is the third one and then every twelfth, never two at once. It takes BOSS_HITS, and the whole column feels them.
let denCount = 0, denShake = 0;
const mobPic = m => pic(den.kind + (m.pal === BOSS && m.hp <= BOSS_HITS / 2 ? 'hurt' : '') + m.pal);
const tallOf = m => pic(den.kind + m.pal).height + 2;
function fillDen() {
  if (!den) return;
  let tall = dens.reduce((n, m) => n + tallOf(m), 0);
  while (tall < H + 130) {
    const top = dens[dens.length - 1], m = { y: 0, vy: top ? top.vy : 0, pal: newMob(dens.map(m => m.pal)), jig: 0, hp: BOSS_HITS };
    if (denCount++ % 12 === 2 && !mobOff.has(BOSS) && (!ZONE.now.mobs.length || ZONE.now.mobs.includes(BOSS)) && !dens.some(o => o.pal === BOSS)) m.pal = BOSS;
    m.y = Math.min(0, top ? top.y : 0) - tallOf(m); dens.push(m); tall += tallOf(m);
  }
}
const mobAt = (x, y) => den && x >= 0 && x < FL && y > den.mouth ? dens.findIndex(m => y >= m.y && y < m.y + tallOf(m)) : -1;
function squash(i) {
  const m = dens[i], y = clamp(m.y + tallOf(m) / 2, den.mouth, H), boss = m.pal === BOSS, k1 = den.w / 90;
  if (boss && --m.hp > 0) {                                 // a stone chips off where it was hit
    denShake = Math.max(denShake, 0.5); note(95, 38, 0.16, 0.5); crack(0.3);
    if (m.hp === BOSS_HITS / 2) { denShake = 1; note(70, 24, 0.7, 0.6, 'sawtooth'); crack(0.5); }
    for (let k = 0; k < (m.hp === BOSS_HITS / 2 ? 30 : 7) && bits.length < 500; k++) bits.push({ x: mouse.x + rnd(16) - 8, y: mouse.y + rnd(16) - 8, vx: rnd(420) - 210, vy: -rnd(320) - 40, s: 3 + Math.floor(rnd(4)), c: pick(bitsOf(m.pal, 'mob')), t: 0.4 + rnd(0.4) });
    return;
  }
  dens.splice(i, 1); popSound();
  if (boss) {                                               // and then the whole mountain comes down
    denShake = 1.6; note(80, 20, 1.1, 0.7, 'sawtooth'); note(55, 24, 0.9, 0.7, 'triangle', 0.08); crack(0.6);
    for (let k = 0; k < 110 && bits.length < 500; k++) bits.push({ x: den.mid + rnd(den.w * 0.9) - den.w * 0.45, y: clamp(m.y + rnd(tallOf(m)), den.mouth, H), vx: rnd(560) - 280, vy: -rnd(420) - 20, s: Math.round((4 + rnd(9)) * k1), c: pick(bitsOf(m.pal, k % 5 ? 'mob' : 'mobhurt')), t: 0.6 + rnd(0.9) });
  }
  for (let k = 0; k < 16 && bits.length < 500; k++) bits.push({ x: den.mid + rnd(den.w * 0.6) - den.w * 0.3, y: y + rnd(40) - 20, vx: rnd(480) - 200, vy: -rnd(300) - 30, s: 3 + Math.floor(rnd(5)), c: pick(bitsOf(m.pal, 'mob')), t: 0.4 + rnd(0.5) });
  fillDen();
}
function drawDen(dt) {
  if (!den) return;
  fillDen();
  const over = mouse.mode ? -1 : mobAt(mouse.x, mouse.y); let floor = H - den.foot;
  ux.save(); ux.beginPath(); ux.rect(den.sp, den.mouth, den.w + 4, H - den.mouth); ux.clip();
  denShake = Math.max(0, denShake - dt * 2.2); if (denShake && !calm) ux.translate(Math.round((rnd(2) - 1) * 4 * denShake), Math.round((rnd(2) - 1) * 3 * denShake));
  dens.forEach((m, i) => {
    const p = mobPic(m), h = p.height, rest = floor - h - 2;
    if (m.y < rest) { m.vy += 5200 * dt; m.y += m.vy * dt; }
    if (m.y >= rest) { if (m.vy > 60) { if (m.pal === BOSS) denShake = Math.max(denShake, Math.min(0.8, m.vy / 1200)); else m.jig = Math.min(1, m.vy / 900); } m.y = rest; m.vy = 0; }      // clay gives, stone thuds
    m.jig = Math.max(0, m.jig - dt * 6); floor = m.y;
    const q = Math.round(m.jig * 9);                         // clay gives a little when it lands
    if (m.y > -h) ux.drawImage(p, Math.round(den.mid - p.width / 2) - (q >> 1), Math.round(m.y) + 2 + q, p.width + q, h - q);
    if (m.pal === BOSS && m.hp < BOSS_HITS) {               // what is left of it, cut into the front of its slab
      const w = den.w - 16, x = Math.round(den.mid - w / 2), y = Math.round(m.y) + h - 6;
      ux.fillStyle = '#161314'; ux.fillRect(x - 1, y - 1, w + 2, 5); ux.fillStyle = '#bc4042'; ux.fillRect(x, y, Math.round(w * m.hp / BOSS_HITS), 3);
    }
    if (i === over) { ux.strokeStyle = '#c27638'; ux.lineWidth = 2; ux.strokeRect(den.sp + 1, Math.round(m.y) + 1, den.w + 2, h + 1); }
  });
  ux.fillStyle = '#000000'; ux.globalAlpha = 0.3;
  for (const h of [3, 6, 10, 15]) ux.fillRect(den.sp + 2, den.mouth, den.w, h);
  ux.restore();
  if (!den.tail) den.tail = den.big('pelvis');
  ux.drawImage(den.tail, Math.round(den.mid - den.tail.width / 2), H - den.tail.height);
}

// the tower always reaches out of the top of the screen if there are enough chests
function fill() {
  const want = Math.min(S.wait, Math.ceil(H / CH) + 3);
  let gold = S.gold - stack.filter(c => c.pal === GOLDEN).length;
  while (stack.length > want) stack.pop();
  while (stack.length < want) {
    const top = stack[stack.length - 1], isGold = gold > 0 && Math.random() < gold / (S.wait - stack.length);
    if (isGold) gold--;
    stack.push({ y: Math.min(-CH, top ? top.y - CH : 0), vy: top ? top.vy : 0, pal: isGold ? GOLDEN : newLook(stack.slice(-6).map(c => c.pal)), jig: 0 });
  }
}
function pop(i) {
  const c = stack[i];
  if (!c || S.wait <= 0) return false;
  stack.splice(i, 1);
  popSound();
  const x = MID(), y = clamp(c.y + CH / 2, mouth, H);
  for (let k = 0; k < 9 && bits.length < 500; k++)
    bits.push({ x, y, vx: -rnd(420) + 120, vy: -rnd(340) - 40, s: 3 + Math.floor(rnd(5)), c: pick(bitsOf(c.pal)), t: 0.4 + rnd(0.5) });
  loot(c.pal === GOLDEN, x, y, c.pal);
  fill();
  return true;
}
const chestAt = y => { const i = stack.findIndex(c => y >= c.y && y < c.y + CH); return i >= 0 ? i : stack.length ? 0 : -1; };
const popAny = () => { const n = stack.filter(c => c.y > -CH).length; return n ? pop(Math.random() < 0.6 ? 0 : Math.floor(rnd(n))) : false; };
const popRate = t => Math.min(45, 5 + 9 * t) * (1 + stats().grip * 0.02);            // Pop them all, t seconds in
const holdRate = t => Math.min(100, 3 + 1.5 * t * t) * (1 + stats().grip * 0.02);    // holding the button: creeps at first, flat out after 8 seconds

// Put an item on the ground. It flies there from sx, sy.
function lay(it, sx, sy, now) {
  let x, y, n = 0;
  do { const a = rnd(Math.PI * 2), d = Math.sqrt(Math.random()); x = 0.5 + Math.cos(a) * d * 0.36; y = 0.62 + Math.sin(a) * d * 0.28; } while (++n < 20 && inProp(FL + x * FW, y * H));
  const g = { it, x: now && it.gx ? clamp(it.gx, 0.05, 0.95) : x, y: now && it.gy ? clamp(it.gy, 0.1, 0.95) : y, sx, sy, t: now ? 1 : 0, lab: null, spin: rnd(9) };
  delete it.gx; delete it.gy; delete it.x; delete it.y;
  G.push(g);
  if (now) refill = true;
  if (G.length > FLOOR_MAX) {
    let low = G[0];
    for (const o of G) if (rarOf(o.it) < rarOf(low.it)) low = o;
    S.coins += priceTag(low.it); lift(low); bagDirty = true;
    say('Floor is full, selling the worst bits');
  }
}
function drop(it, x = FL + FW * 0.5, y = H * 0.4) { lay(it, x, y); }
function lift(g) { unlabel(g); const i = G.indexOf(g); if (i >= 0) G.splice(i, 1); refill = true; settleIn = settleIn || SETTLE; }
function pickUp(g) {
  if (collect(g.it)) { lift(g); return true; }
  return say('Your bag is full');
}

// Loot labels. Each one wants to sit on its item; if that spot is taken it moves to the
// nearest free one, upwards first, so a big haul piles up. What doesn't fit stays buried
// until there is room, best things on top.
let rows = [], refill = false, shown = 0;
const SETTLE = 0.25;                                    // seconds between a pickup and the pile closing up
let settleIn = 0;
const hideAt = [0, 1, 2];
const visible = it => S.filter === 0 || (it.t === 'c' ? S.filter < 2 : rarOf(it) >= hideAt[S.filter]);
const BIG = 24;                                         // nominal label text size, the same however much lies around
const rowOf = px => Math.round((px * textSize() + 5) * R);
const rowH = () => rowOf(BIG);
const labelFont = () => { cx.font = gameFont(BIG * R); cx.letterSpacing = DEV.space * R + 'px'; };
// the dev panel changed how text looks: measure and lay out every label again
function restyle() { if (W) { relabel(); bagDirty = dirty = true; } }
function labelText(it) { return (it.n > 1 && it.t !== 'c' ? it.n + 'x ' : '') + nameOf(it); }
function relabel() {
  rows = Array.from({ length: Math.max(1, Math.floor((H - TOP - FLOOR_BAR) / rowH())) }, () => []);
  for (const g of G) g.lab = null;
  shown = 0; refill = true; settleIn = 0;
}
function unlabel(g) {
  if (!g.lab) return;
  const row = rows[g.lab.row]; row.splice(row.indexOf(g), 1);
  g.lab = null; shown--;
}
function place(g) {
  labelFont();
  let text = cased(labelText(g.it)), w = Math.ceil(cx.measureText(text).width + 14 * R);
  while (w > FW - 12 && text.length > 6) { text = text.replace(/\.*$/, '').slice(0, -1).trim() + '...'; w = Math.ceil(cx.measureText(text).width + 14 * R); }      // too long for a narrow ground
  if (w > FW - 12) return false;
  const px = FL + g.x * FW, want = clamp(Math.floor((g.y * H - TOP) / rowH()), 0, rows.length - 1);
  let best = null, cost = 1e9;
  for (let r = 0; r < rows.length; r++) {
    const dr = r - want, base = Math.abs(dr) * rowH() * (dr > 0 ? 2.2 : 1.3);
    if (base >= cost) continue;
    let from = FL + 6;
    const row = rows[r];
    for (let i = 0; i <= row.length; i++) {
      const to = i < row.length ? row[i].lab.x - 3 : TX - 6;
      if (to - from >= w) {
        const x = clamp(px - w / 2, from, to - w), c = base + Math.abs(x + w / 2 - px);
        if (c < cost) { cost = c; best = { row: r, i, x: Math.round(x), y: TOP + r * rowH(), w, text }; }
      }
      if (i < row.length) from = row[i].lab.x + row[i].lab.w + 3;
    }
  }
  if (!best) return false;
  g.lab = best; rows[best.row].splice(best.i, 0, g); shown++;
  return true;
}
function landed(g) {
  const r = rarOf(g.it);
  if (g.it.t !== 'c' && r >= 2) fanfare(r);
  if (r >= 4 && !calm) flash = 0.3;
  if (!visible(g.it) || place(g)) return;
  // no room: a better item may bury a worse one
  let low = null;
  for (const o of G) if (o.lab && rarOf(o.it) < r && (!low || rarOf(o.it) < rarOf(low.it))) low = o;
  for (let k = 0; low && k < 6; k++) {
    unlabel(low);
    if (place(g)) break;
    low = G.find(o => o.lab && rarOf(o.it) < r) || null;
  }
}
// Something left the pile: labels that had to sit away from their item look for a closer spot,
// farthest first, until nobody can improve. The one under the mouse stays put.
const strayed = g => Math.abs(g.lab.y + rowH() / 2 - g.y * H) + Math.abs(g.lab.x + g.lab.w / 2 - FL - g.x * FW);
function settle() {
  const hot = mouse.mode === 'pop' ? null : labelAt(mouse.x, mouse.y);
  for (let pass = 0, moved = true; moved && pass < 6; pass++) {
    moved = false;
    const all = rows.flat().filter(g => g !== hot).map(g => [strayed(g), g]).sort((a, b) => b[0] - a[0]);
    for (const [, g] of all) {
      const old = g.lab;
      unlabel(g); place(g);                                 // its old spot is free again, so this never ends up worse
      if (g.lab.x === old.x && g.lab.y === old.y) { g.lab = Object.assign(old, { row: g.lab.row }); continue; }
      moved = true;
      if (!calm) { g.lab.dx = old.x + (old.dx || 0) - g.lab.x; g.lab.dy = old.y + (old.dy || 0) - g.lab.y; }
    }
  }
}
function unbury(dt) {
  if (settleIn > 0) { settleIn -= dt; if (settleIn > 0) return; settleIn = 0; settle(); }
  if (!refill) return;
  refill = false;
  const wait = G.filter(g => g.t >= 1 && !g.lab && visible(g.it)).sort((a, b) => rarOf(b.it) - rarOf(a.it));
  let miss = 0;
  for (const g of wait) if (!place(g) && ++miss > 12) break;
}

// Loot is drawn from the back to the front: whatever touches the ground further down the screen is nearer and covers the rest.
// Crates and other solid props take part in that. They are already in the picture below, so one that stands in front of an item
// just cuts its own shape out of the loot. Things on their way up fly over everything and take their place once they come down.
const feet = new Map();
function footOf(im) {                                    // the lowest row of a picture that has something in it, from its middle
  if (im.complete === false) return im.height / 2;       // a dev panel picture that is still loading
  if (!feet.has(im)) {
    const s = blank(im.width, im.height).getContext('2d'); s.drawImage(im, 0, 0);
    const a = s.getImageData(0, 0, im.width, im.height).data; let i = a.length - 1;
    while (i > 0 && a[i] < 128) i -= 4;
    feet.set(im, Math.floor(i / 4 / im.width) + 1 - im.height / 2);
  }
  return feet.get(im);
}
function lootOrder() {
  const all = G.filter(g => g.t < 1 || (S.bare ? visible(g.it) : g.lab)).map(g => ({ g, at: g.t < 0.5 ? 1e9 : g.y * H + footOf(bagArt(g.it).img) }));
  for (const p of props) if (p.solid) all.push({ p, at: p.y });
  return all.sort((a, b) => a.at - b.at);
}
function flightOf(g) {                                   // where it is right now, and how high up (0 to 1)
  const gx = FL + g.x * FW, gy = g.y * H, t = g.t, lift = t < 1 ? Math.sin(t * Math.PI) : 0;
  return t < 1 ? [g.sx + (gx - g.sx) * t, g.sy + (gy - g.sy) * t - lift * 170, lift] : [gx, gy, 0];
}
function drawDrops() {
  const all = lootOrder();
  // the shadows first: they lie on the bare ground, under all loot, and the props cut them away as well
  cx.save(); cx.beginPath(); cx.rect(FL, 0, FW, H); cx.clip(); cx.fillStyle = '#000000';
  for (const { g } of all) if (g) {                       // small and faint while it is up in the air
    const a = bagArt(g.it).img, [x, y, lift] = flightOf(g);
    cx.globalAlpha = 0.6 - 0.45 * lift; cx.beginPath();
    cx.ellipse(x + 4, y + lift * 170 + a.height * 0.36, a.width * (0.5 - 0.2 * lift), a.width * (0.25 - 0.1 * lift), 0, 0, 7); cx.fill();
  }
  cx.restore();
  for (const { g, p } of all) {
    if (p) {
      cx.globalCompositeOperation = 'destination-out'; cx.drawImage(p.im, Math.round(p.x - p.r), Math.round(p.y + p.fr / 2 - p.im.height)); cx.globalCompositeOperation = 'source-over';
      continue;
    }
    const a = bagArt(g.it).img, gx = FL + g.x * FW, gy = g.y * H, [x, y] = flightOf(g), r = rarOf(g.it);
    if (g.t >= 1 && r >= 4) {                                   // light beam on the really good stuff
      const w = 9 + Math.sin(performance.now() / 200 + g.spin) * 3;
      for (const [k, c] of [[1, RARITY[r].back], [0.45, RARITY[r].color]]) {
        cx.fillStyle = c; cx.beginPath(); cx.moveTo(gx, gy - 260 * (0.4 + 0.6 * k)); cx.lineTo(gx + w * k, gy); cx.lineTo(gx - w * k, gy); cx.fill();
      }
    }
    cx.drawImage(a, Math.round(x - a.width / 2), Math.round(y - a.height / 2));
  }
}

function frame(dt) {
  fill();
  if (chain.on) {
    chain.t += dt; chain.n += dt * popRate(chain.t);
    while (chain.n >= 1) { chain.n--; if (!popAny()) { chain.n = 0; break; } }
    if (!S.wait) { chain.on = false; dirty = true; }
  }
  if (mouse.mode === 'pop') {
    mouse.t += dt; mouse.n += dt * holdRate(mouse.t);
    while (mouse.n >= 1) { mouse.n--; pop(chestAt(mouse.y)); }
  }
  if (haul.n && !chain.on && mouse.mode !== 'pop' && performance.now() - haul.at > 1300) showHaul();
  unbury(dt);

  for (const g of [ux, cx]) { g.setTransform(dpr, 0, 0, dpr, 0, 0); g.imageSmoothingEnabled = false; }
  cx.clearRect(0, 0, W, H);
  ux.drawImage(back, 0, 0);
  drawFog();

  for (const g of [...G]) if (g.t < 1) {
    g.t = Math.min(1, g.t + dt / 0.55);
    if (g.t >= 1) landed(g);
  }
  drawDrops();
  drawDen(dt);
  // chests
  const over = mouse.x >= TX && !chain.on ? chestAt(mouse.y) : -1;
  // Chests fall by gravity, but while popping goes on they also catch up with the popping speed,
  // so the tower never lags more than about half a chest behind however fast that gets.
  const pace = chain.on ? popRate(chain.t) : mouse.mode === 'pop' ? holdRate(mouse.t) : 0;
  rush = Math.max(pace, rush * Math.exp(-dt * 5));
  const catchUp = 1 - Math.exp(-dt * rush * 2);
  let floor = H - FOOT;
  ux.save(); ux.beginPath(); ux.rect(TX, mouth, W - TX, H - mouth); ux.clip();
  stack.forEach((c, i) => {
    const rest = floor - CH;
    if (c.y < rest) { c.vy += 5200 * dt; c.y += Math.max(c.vy * dt, (H - FOOT - (i + 1) * CH - c.y) * catchUp); }
    if (c.y >= rest) { if (c.vy > 60) c.jig = Math.min(1, c.vy / 900); c.y = rest; c.vy = 0; }
    c.jig = Math.max(0, c.jig - dt * 7);
    floor = c.y;
    const q = Math.round(c.jig * 7);
    if (c.y > -CH) { const p = boxPic(c), w = Math.min(p.width, CW), h = Math.min(p.height, CH - 1); ux.drawImage(p, TX + SPINE + (CW - w >> 1) - (q >> 1), Math.round(c.y) + CH - h + q, w + q, h - q); }      // some are a little narrower
    if (i === over && mouse.x < W) { ux.strokeStyle = '#c27638'; ux.lineWidth = 2; ux.strokeRect(TX + SPINE - 1, Math.round(c.y) + 1, CW + 2, CH - 2); }
  });
  ux.fillStyle = '#000000'; ux.globalAlpha = 0.3;               // the skull's shadow on whatever is coming out
  const above = stack.length ? Math.max(mouth, stack[stack.length - 1].y) : H;      // only on chests, never on the bare ground
  for (const h of [3, 6, 10, 15]) if (above < mouth + h) ux.fillRect(TX + SPINE, above, CW, mouth + h - above);
  ux.restore();
  const tail = big('pelvis');                          // the other end of the thing that spits them out (#maw, see resize)
  ux.drawImage(tail, Math.round(MID() - tail.width / 2), H - tail.height);

  for (let i = bits.length - 1; i >= 0; i--) {
    const b = bits[i];
    b.t -= dt; b.vy += 1100 * dt; b.x += b.vx * dt; b.y += b.vy * dt;
    if (b.t <= 0) { bits[i] = bits[bits.length - 1]; bits.pop(); continue; }
    ux.fillStyle = b.c; ux.fillRect(b.x | 0, b.y | 0, b.s, b.s);
  }

  // labels
  const hot = mouse.mode !== 'pop' ? labelAt(mouse.x, mouse.y) : null;
  labelFont(); cx.textAlign = 'left'; cx.textBaseline = 'alphabetic';
  const h = rowH() - 2, base = Math.round((h + capPx(BIG * R)) / 2);
  if (!S.bare) for (const row of rows) for (const g of row) {
    const l = g.lab, r = rarOf(g.it), col = colorOf(g.it);
    let x = l.x, y = l.y;
    if (l.dx || l.dy) {                                       // sliding over to a closer spot
      const k = Math.exp(-dt * 18);
      l.dx *= k; l.dy *= k;
      if (Math.abs(l.dx) + Math.abs(l.dy) < 1) l.dx = l.dy = 0;
      x += Math.round(l.dx); y += Math.round(l.dy);
    }
    if (r >= 4) { cx.fillStyle = col; cx.fillRect(x - 2, y - 2, l.w + 4, h + 4); }
    else if (g === hot) { cx.fillStyle = '#9a7d2d'; cx.fillRect(x - 1, y - 1, l.w + 2, h + 2); }      // under the mouse: a thin gold rim and lit from below, like the buttons
    cx.fillStyle = INK; cx.fillRect(x, y, l.w, h);
    if (g === hot) { const lit = cx.createLinearGradient(0, y, 0, y + h); lit.addColorStop(0, '#161314'); lit.addColorStop(1, '#453624'); cx.fillStyle = lit; cx.fillRect(x, y, l.w, h); }
    cx.fillStyle = col; cx.fillText(l.text, x + 8 * R, y + base);
  }
  cv.style.cursor = held ? 'grabbing' : hot || mouse.x >= TX || mobAt(mouse.x, mouse.y) >= 0 ? 'pointer' : 'default';
  if (flash > 0) { flash -= dt; ux.strokeStyle = COIN_COLOR; ux.lineWidth = Math.max(0, flash) * 80 + 1; ux.strokeRect(FL, 0, FW, H); }   // a gold frame that thins out

  const hid = S.bare ? 0 : G.reduce((n, g) => n + (g.t >= 1 && !g.lab ? 1 : 0), 0);
  put($('numText'), 'textContent', (S.wait === 1 ? 'chest waiting' : S.wait ? 'chests waiting' : 'All popped. Go browse.') + (hid ? ` / ${hid} drops buried` : ''));
}
function itemAt(x, y) {                                  // the nearest item under the mouse, small ones are a bit easier to hit than they look
  let best = null, low = -1e9;
  for (const g of G) {
    if (g.t < 1 || !visible(g.it)) continue;
    const a = bagArt(g.it).img, dx = Math.abs(x - FL - g.x * FW), dy = Math.abs(y - g.y * H);
    if (dx > Math.max(14, a.width / 2) || dy > Math.max(14, a.height / 2)) continue;
    const at = g.y * H + footOf(a); if (at >= low) { low = at; best = g; }
  }
  return best;
}
function labelAt(x, y) {
  if (S.bare) return itemAt(x, y);
  const row = rows[Math.floor((y - TOP) / rowH())];
  return row && y >= TOP ? row.find(g => x >= g.lab.x && x < g.lab.x + g.lab.w) || null : null;
}

const spot = e => { const r = rect(cv); return [(ex(e) - r.left) * R, (ey(e) - r.top) * R]; };
const letGo = () => { mouse.mode = ''; };
cv.addEventListener('pointerdown', e => {
  if (e.button) return;
  [mouse.x, mouse.y] = spot(e);
  if (held) { drop(held, mouse.x, mouse.y); G[G.length - 1].x = clamp((mouse.x - FL) / FW, 0.05, 0.95); G[G.length - 1].y = clamp(mouse.y / H, 0.1, 0.95); held = null; bagDirty = true; return; }
  try { cv.setPointerCapture(e.pointerId); } catch {}
  { const i = mobAt(mouse.x, mouse.y); if (i >= 0) { squash(i); return; } }
  if (mouse.x >= TX) { mouse.mode = 'pop'; mouse.t = mouse.n = 0; pop(chestAt(mouse.y)); return; }
  mouse.mode = 'loot';
  const g = labelAt(mouse.x, mouse.y);
  if (g) pickUp(g);
});
cv.addEventListener('pointermove', e => {
  const [x, y] = spot(e);
  if (mouse.mode === 'loot') {                                // hold and sweep to grab a row of labels
    const n = Math.max(1, Math.ceil(Math.hypot(x - mouse.x, y - mouse.y) / 8));
    for (let i = 1; i <= n; i++) { const g = labelAt(mouse.x + (x - mouse.x) * i / n, mouse.y + (y - mouse.y) * i / n); if (g && !pickUp(g)) break; }
  }
  mouse.x = x; mouse.y = y;
  const g = mouse.mode || held ? null : labelAt(x, y);
  if (g) showTip(g.it, ex(e), ey(e), 'Click to pick up'); else hideTip();
});
cv.addEventListener('pointerup', letGo);
cv.addEventListener('pointercancel', letGo);
cv.addEventListener('pointerleave', () => { mouse.x = -99; hideTip(); });
addEventListener('blur', letGo);
$('popAll').onclick = () => { if (chain.on) chain.on = false; else { chain.on = true; chain.t = chain.n = 0; } dirty = true; };
$('names').onclick = () => { S.bare = S.bare ? 0 : 1; hideTip(); dirty = true; save(); };
$('filter').onclick =() => { S.filter = (S.filter + 1) % 3; relabel(); dirty = true; };
$('grab').onclick = () => {
  let full = false;
  for (const g of [...G].sort((a, b) => (a.it.t === 'g') - (b.it.t === 'g') || rarOf(b.it) - rarOf(a.it))) {
    if (g.t < 1 || (g.it.t === 'g' && g.it.r < 2)) continue;
    if (collect(g.it)) lift(g); else full = true;
  }
  if (full) say('Your bag is full');
  save();
};
$('sellFloor').onclick = () => {
  const all = G.filter(g => g.t >= 1), good = all.filter(g => rarOf(g.it) >= 3 && g.it.t !== 'c').length;
  if (!all.length) return;
  if (good && !confirm(`${good} of those are epic or better. Sell them too?`)) return;
  const sum = all.reduce((n, g) => n + priceTag(g.it), 0);
  G = G.filter(g => g.t < 1); relabel();
  S.coins += sum; clink({ t: 'c' }); toast(`Sold ${all.length} for ${fmt(sum)} gold`, 4);
  bagDirty = dirty = true; save();
};

// ---------------------------------------------------------------- right panel: moving things around
let cell = 30, unit = 36, slotGap = 4, bagDirty = true, dragFrom = null;
const slotEls = {};
for (const s in SLOTS) {
  const [name, , x, y, w, h] = SLOTS[s], d = document.createElement('div');
  d.className = 'slot'; d.dataset.slot = s;
  d.style.cssText = `width:calc(var(--u)*${w} - 8px - var(--gap));height:calc(var(--u)*${h} - 8px - var(--gap))`;
  d.setAttribute('aria-label', name); $('doll').append(d); slotEls[s] = d; placeSlot(s, x, y);
}
// The worn gear has a grid of its own, a bit wider than the bag's: one step (unit, --u) is a ring slot with its frame (4px on
// each side) and the gap to the next (slotGap, --gap). So 2 x 3 rings take exactly as much room as a body slot.
function placeSlot(s, x, y) { slotEls[s].style.left = `calc(var(--u)*${x} + 4px + var(--gap)/2)`; slotEls[s].style.top = `calc(var(--u)*${y} + 4px + var(--gap)/2)`; }      // slots.js moves them
const bagSpot = (e, it) => {                                  // cell under the cursor, or the item's corner when carrying one
  const r = rect($('bag')), [w, h] = it ? sizeOf(it) : [1, 1];
  return [Math.round((ex(e) - r.left) / cell - w / 2), Math.round((ey(e) - r.top) / cell - h / 2)];
};
const bagAt = e => { const [x, y] = bagSpot(e); return onTab().find(o => { const [w, h] = sizeOf(o); return x >= o.x && x < o.x + w && y >= o.y && y < o.y + h; }) || null; };
const inside = (e, el) => { const r = el.getBoundingClientRect(); return e.clientX >= r.left && e.clientX < r.right && e.clientY >= r.top && e.clientY < r.bottom; };
const slotAt = e => Object.keys(SLOTS).find(s => inside(e, slotEls[s]));

function putDown(e) {       // drop the carried item wherever the cursor is
  if (inside(e, $('tabs')) || (inside(e, $('bag')) && S.tab !== tabOf(held))) {      // wherever there is room, in the tab it belongs to
    if (!stow(S.bag, held)) return say('That tab is full');
    clink(held); openTab(tabOf(held)); held = null;
  } else if (inside(e, $('bag'))) {
    let [x, y] = bagSpot(e, held);
    const [w, h] = sizeOf(held);
    x = clamp(x, 0, COLS - w); y = clamp(y, 0, ROWS - h);
    const hit = blockers(S.bag, held, x, y);
    if (hit.length === 1 && stacks(hit[0], held)) { hit[0].n += held.n; clink(held); held = null; }
    else if (hit.length <= 1) {
      held.x = x; held.y = y; S.bag.push(held); clink(held);
      held = null;
      if (hit.length) { take(hit[0]); held = hit[0]; }
    } else return say('Too many things in the way');
  } else {
    const s = slotAt(e);
    if (s) {
      if (!goesIn(held, s)) return say('That does not go there');
      held = wear(held, s);
    } else if (inside(e, cv) && !inside(e, $('right'))) { const [x, y] = spot(e); drop(held, x, y); held = null; }
    else return false;
  }
  bagDirty = dirty = true; save();
  return true;
}
function onItems(e) {
  if (e.button) return;
  e.preventDefault();
  hideTip();
  if (held) { putDown(e); moveHeld(e); return; }
  const s = slotAt(e), it = s ? S.gear[s] : inside(e, $('bag')) ? bagAt(e) : null;
  if (arm) { if (it && it !== arm) applyOrb(arm, it); else setArm(null); return; }
  if (!it) return;
  if (e.ctrlKey || e.metaKey) { if (s) return say('Take it off first'); take(it); sellItem(it); save(); return; }
  if (e.shiftKey) { if (!s) quickUse(it); return; }
  if (s) { delete S.gear[s]; grown(); } else take(it);
  held = it; pulled = null; dragFrom = [e.clientX, e.clientY]; clink(it); bagDirty = true; openTab(tabOf(it));
  moveHeld(e);
}
$('bag').addEventListener('pointerdown', onItems);
$('doll').addEventListener('pointerdown', onItems);
// Dev panel, Items tab: drag a picture out and it is a real item, let go over the panel and it is gone again.
let pull = null, pulled = null, pickStill = false;            // the picture being pressed, the item that came out of it
const overDev = e => !devEl.hidden && inside(e, devEl);
pickPage.addEventListener('pointerdown', e => {
  const b = e.target.closest('[data-pick]');
  if (b && !e.button && !held && e.pointerType !== 'touch') pull = { id: b.dataset.pick, x: e.clientX, y: e.clientY };      // a finger scrolls the list, it can press and hold instead
});
function bagPick(id) {                                        // straight into the bag, from the note box (notes.js)
  const it = fromPick(id);
  if (collect(it)) { toast('+1 ' + nameOf(it), 0, bagArt(it).url); save(); } else say('Your bag is full');
}
pickPage.addEventListener('click', e => { if (pickStill) e.stopImmediatePropagation(); }, true);     // the end of a drag is not a click
function pullOut(e) {
  if (!pull) return;
  if (!(e.buttons & 1)) { pull = null; return; }
  if (Math.hypot(e.clientX - pull.x, e.clientY - pull.y) < 6) return;
  setArm(null);
  held = pulled = fromPick(pull.id); dragFrom = [pull.x, pull.y]; pull = null; clink(held); bagDirty = true; openTab(tabOf(held));
}
addEventListener('pointerup', e => {                          // dragging works as well as click, click
  pull = null;
  if (held && overDev(e)) {
    if (held === pulled) { held = null; bagDirty = true; moveHeld(e); pickStill = true; setTimeout(() => { pickStill = false; }); }
  } else if (held && dragFrom && Math.hypot(e.clientX - dragFrom[0], e.clientY - dragFrom[1]) > cell * U / 2) {
    putDown(e);
  }
  dragFrom = null;
});
for (const el of [$('bag'), $('doll')]) {
  el.addEventListener('contextmenu', e => {
    e.preventDefault();
    if (held) return;
    const s = slotAt(e), it = s ? S.gear[s] : bagAt(e);
    if (!it) { setArm(null); return; }
    hideTip();
    if (s) { delete S.gear[s]; clink(it); keep(it); grown(); save(); } else quickUse(it);
  });
  el.addEventListener('pointermove', e => {
    if (held) return hideTip();
    const s = slotAt(e), it = s ? S.gear[s] : el === $('bag') ? bagAt(e) : null;
    if (!it) return hideTip();
    if (it === hov) return;                                   // it stays where it is while the mouse moves around on the item
    const act = it.t === 'g' ? (s ? 'Right click: take off' : 'Right click: wear') : it.t === 'm' ? (ITEM[it.id].rar < 5 ? `Right click: smush ${SMUSH} into 1 ${RARITY[ITEM[it.id].rar + 1].name}` : '') : 'Right click, then click gear';
    hideTip(); hov = it;
    const on = markHover(); if (!on) return;
    showTip(it, 0, 0, act + (s ? '' : `${act ? '<br>' : ''}Ctrl click: sell for ${fmt(priceTag(it))}`), !s);
    stickTip(rect(on));
  });
  el.addEventListener('pointerleave', hideTip);
}
function moveHeld(e) {
  const h = $('held');
  if (!held) { h.hidden = true; const g = $('ghost'); if (g) g.remove(); return; }
  const a = bagArt(held);
  if (h.src !== a.url) h.src = a.url;
  h.style.left = ex(e) * R + 'px'; h.style.top = ey(e) * R + 'px'; h.hidden = false; h.classList.toggle('over', overDev(e));
  let g = $('ghost');
  if (!g) { g = document.createElement('div'); g.id = 'ghost'; $('bag').append(g); }
  if (inside(e, $('bag'))) {
    const [w, hh] = sizeOf(held); let [x, y] = bagSpot(e, held);
    x = clamp(x, 0, COLS - w); y = clamp(y, 0, ROWS - hh);
    g.hidden = false;
    g.style.cssText = `left:${x * cell}px;top:${y * cell}px;width:${w * cell}px;height:${hh * cell}px;box-shadow:inset 0 0 0 4px ${blockers(S.bag, held, x, y).length < 2 ? '#8ab350' : '#bc4042'}`;
  } else g.hidden = true;
}
addEventListener('pointermove', e => { lastMove = e; pullOut(e); moveHeld(e); });
let lastMove = null;
addEventListener('keydown', e => {
  if (e.key === 'Escape') { setArm(null); if (held) { if (held !== pulled) keep(held); held = null; $('held').hidden = true; bagDirty = true; } }
  if (e.code === 'Space' && !e.target.closest('button, textarea, select, input:not([type=range])') && (!ATLAS.open || ATLAS.edit)) { e.preventDefault(); if (!e.repeat) popAny(); }
});
function drawTabs() {                                         // the small pictures that aren't items, again whenever the size of the art changes
  $('tabs').innerHTML = TABS.map(([id, name, art]) => `<button role="tab" data-bag="${id}" title="${name}" aria-label="${name}"><img src="${fitArt(art).url}" alt=""></button>`).join('');
  attrEls.forEach((d, i) => { d.querySelector('img').src = fitArt('v_' + ATTRS[i][0]).url; });
  $('coinPic').src = fitArt('o_coin').url;
}
$('tabs').onclick = e => {
  const b = e.target.closest('[data-bag]'); if (!b) return;
  if (held) { putDown(e); moveHeld(e); } else if (S.tab !== b.dataset.bag) { openTab(b.dataset.bag); note(260, 180, 0.05, 0.16); save(); }
  if (e.detail) b.blur();
};

function showBag() {
  bagDirty = false;
  const rc = it => RARITY[rarOf(it)].color;
  for (const b of $('tabs').children) b.setAttribute('aria-selected', b.dataset.bag === S.tab);
  $('bag').innerHTML = onTab().map(it => {
    const [w, h] = sizeOf(it), n = it.n > 9999 ? Math.floor(it.n / 1000) + 'k' : it.n;
    return `<div class="it" style="--rc:${it === arm ? '#ffffff' : rc(it)};--rb:${RARITY[rarOf(it)].back};left:${it.x * cell}px;top:${it.y * cell}px;width:${w * cell}px;height:${h * cell}px"><img src="${bagArt(it).url}" alt="">${it.t !== 'g' ? `<em>${n}</em>` : ''}</div>`;
  }).join('');
  for (const s in SLOTS) {
    const it = S.gear[s], d = slotEls[s];
    d.innerHTML = (it ? `<img src="${bagArt(it).url}" alt="${nameOf(it)}">` : '') + `<span>${SLOTS[s][0]}</span>`;
    d.style.setProperty('--rb', it ? RARITY[rarOf(it)].back : 'transparent');
    d.classList.toggle('fits', !!held && goesIn(held, s));
  }
  put($('coinText'), 'textContent', `${fmt(S.coins)} gold`);
  if (lastMove) moveHeld(lastMove);
  if (hov) { const on = markHover(); if (on) stickTip(rect(on)); else hideTip(); }
}

function tipBody(it, worn, keys) {
  const r = rarOf(it), out = [`<h3 style="color:${colorOf(it)}">${nameOf(it)}</h3>`];
  if (worn) out.unshift('<p class="d">Wearing</p>');
  if (it.t === 'g') {
    const b = BASE[it.id];
    out.push(`<p class="d">${RARITY[r].name} ${it.r >= 3 ? b.name : b.kind}</p><hr>`);
    for (const [i, v] of it.a) out.push(`<p>${AFFIX[i].txt.replace('#', AFFIX[i].k === 'cm' ? fmt(v) : v)}</p>`);
    if (it.r >= 5) out.push(`<p class="d">${UNIQUE[b.kind][1]}</p>`);
    if (!it.r) out.push('<p class="d">Does nothing. Looks great.</p>');
  } else if (it.t !== 'c') out.push(`<hr><p class="d">${(it.t === 'm' ? ITEM : ORB)[it.id].flavor}</p>`);
  if (keys) out.push(`<p class="k">${keys}</p>`);
  return `<div style="--rb:${RARITY[r].back}">${out.join('')}</div>`;
}
// The item under the mouse in the bag or on the doll. How it is marked is up to style.css (.hov) and the Hover tab (hover.js).
let hov = null;
const DOTS = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5], dotted = {};
function torchDots(w, h) {                               // light from below as a 4 x 4 Bayer dither of 2 px dots, a mask for style.css
  return dotted[w + 'x' + h] ??= (() => {
    const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = w; c.height = h;
    for (let y = 0; y < h; y += 2) for (let x = 0; x < w; x += 2) {
      const light = 1 - Math.hypot((x + 1 - w / 2) / (w * 0.75), (y + 1 - h * 1.05) / (h * 0.95));
      if (light > (DOTS[(y / 2 % 4) * 4 + x / 2 % 4] + 0.5) / 16) g.fillRect(x, y, 2, 2);
    }
    return `url(${c.toDataURL()})`;
  })();
}
function dressHover(el, it) {                           // what the markers need to know about an item
  const dev = el.closest('#dev'), art = dev ? artOf(it) : bagArt(it);      // the examples in the Hover tab are always full size
  el.classList.add('hov'); el.style.setProperty('--rc', RARITY[rarOf(it)].color);
  el.style.setProperty('--pic', `url(${art.url})`); el.style.setProperty('--picw', art.img.width / (dev ? 1 : R) + 'px');
  if (el.offsetWidth) { el.style.setProperty('--ring', Math.round(Math.min(el.offsetWidth, el.offsetHeight) * 1.2) + 'px'); el.style.setProperty('--glow', torchDots(el.offsetWidth, el.offsetHeight)); }
  const m = document.createElement('i'); m.className = 'mark'; el.prepend(m);
}
function markHover() {
  for (const e of $('right').querySelectorAll('.hov')) { e.classList.remove('hov'); e.querySelector('.mark')?.remove(); e.style.removeProperty('--pic'); }
  const i = onTab().indexOf(hov), s = hov && Object.keys(SLOTS).find(k => S.gear[k] === hov), el = i >= 0 ? $('bag').children[i] : s ? slotEls[s] : null;
  if (!hov || !el) return null;
  dressHover(el, hov);
  return el;
}
function tipRoom() {                                     // stays inside the 720p frame too
  const b = rect(document.body);
  return [Math.max(0, b.left) + 4, Math.max(0, b.top) + 4, Math.min(innerWidth / U, b.right) - 4, Math.min(innerHeight / U, b.bottom) - 4];
}
function stickTip(r) {                                   // over the item, else under it, else beside it: never on top of it
  const t = $('tip'); t.style.flexDirection = 'row-reverse';      // what you are wearing goes to the left of it
  const w = t.offsetWidth, h = t.offsetHeight, [L, T, R, B] = tipRoom(), gap = 8;
  let x = r.left + r.width / 2 + t.firstChild.offsetWidth / 2 - w, y = r.top - h - gap;
  if (y < T) y = r.bottom + gap;
  if (y + h > B) { y = r.top + r.height / 2 - h / 2; x = r.left - w - gap; if (x < L) x = r.right + gap; }
  t.style.left = Math.round(clamp(x, L, Math.max(L, R - w))) + 'px'; t.style.top = Math.round(clamp(y, T, Math.max(T, B - h))) + 'px';
}
function showTip(it, x, y, keys, compare = true) {
  const t = $('tip'), worn = compare && it.t === 'g' && !Object.values(S.gear).includes(it) && S.gear[slotFor(it)];
  t.innerHTML = tipBody(it, false, keys) + (worn ? tipBody(worn, true) : '');
  t.hidden = false; t.style.flexDirection = '';
  const w = t.offsetWidth, h = t.offsetHeight, [L, T, R, B] = tipRoom();
  t.style.left = clamp(x + 18 + w > R + 4 ? x - w - 14 : x + 18, L, Math.max(L, R - w)) + 'px';
  t.style.top = clamp(y - h / 2, T, Math.max(T, B - h)) + 'px';
}
function hideTip() { $('tip').hidden = true; if (hov) { hov = null; markHover(); } }

// ---------------------------------------------------------------- e-peen monument
const priceOf = p => Object.entries(p.cost).map(([k, n]) => [ITEM[k], Math.round(n * GROWTH ** (S.made[p.id] || 0))]);
const glow = () => 1 + 0.05 * Object.keys(S.shiny).length;
const heightOf = p => p.cm * GROWTH ** (S.made[p.id] || 0) * glow();
const canMake = p => S.top >= p.need && priceOf(p).every(([it, n]) => have(it.id) >= n);
const rankAt = cm => RANKS.reduce((b, r, i) => cm >= r[0] ? i : b, 0);

function make(p) {
  if (!canMake(p)) return false;
  for (const [it, n] of priceOf(p)) pay(it.id, n);
  S.cm += heightOf(p);
  S.made[p.id] = (S.made[p.id] || 0) + 1;
  S.tower.push(p.id);
  fall = 1; scroll = 0;
  note(150, 60, 0.18, 0.5, 'square'); crack(0.4);
  grown(); save();
  return true;
}

// the monument, one drawn block per piece, newest on top
const tw = $('tower'), ix = tw.getContext('2d'), sky = $('sky'), tx = sky.getContext('2d');      // items on tower, everything else on sky
let fall = 0, scroll = 0;
const SEG = 44;
// what is behind the monument, from the ground up to space
const SKY = ['#8c3638', '#672240', '#61234a', '#3a1935', '#3a2a53', '#231f42', '#1a1f3d', '#010b12', '#010b12'];
const segCache = {};
function segment(id, part) {                        // part: 'shelf' or 'items'
  if (segCache[id + part]) return segCache[id + part];
  const p = PIECE[id], c = blank(108, SEG), g = c.getContext('2d'), its = Object.keys(p.cost).map(k => ITEM[k]);
  const three = its.length === 1 ? [0, 0, 0] : its.length === 2 ? [0, 1, 0] : [1, 0, 2];
  if (part === 'shelf') {
    g.drawImage(pic('shelf'), 0, SEG - 14);
    g.fillStyle = INK; g.fillRect(50, SEG - 10, 8, 6); g.fillStyle = RARITY[p.rar].color; g.fillRect(51, SEG - 9, 6, 4);
  } else three.forEach((k, i) => { const t = trim(its[k].img); g.drawImage(t, 19 + i * 35 - (t.width >> 1), SEG - 12 - t.height); });   // standing on the shelf
  return segCache[id + part] = c;
}
function drawTower(dt) {
  const w = 132, h = Math.max(60, Math.round(tw.clientHeight));
  if (tw.width !== w || tw.height !== h) { tw.width = sky.width = w; tw.height = sky.height = h; }
  ix.clearRect(0, 0, w, h);
  fall = Math.max(0, fall - dt * 3.5);
  const n = S.tower.length, over = Math.max(0, n * SEG + 60 - h);
  scroll = clamp(scroll, 0, over);
  const cam = over - scroll;                       // pixels of ground scrolled out of view
  const up = n ? S.cm * (cam / Math.max(1, n * SEG)) : 0;
  const t = Math.min(1, Math.log10(1 + up / 1000) / 4);   // goes dark on the way to space
  for (let i = 0; i < 6; i++) {
    tx.fillStyle = SKY[Math.min(SKY.length - 1, Math.round(t * (SKY.length - 1) + (5 - i) * 0.35))];
    const y = Math.floor(h * i / 6);
    tx.fillRect(0, y, w, h);
    if (i) for (const [up, gap] of [[2, 2], [4, 2], [6, 4], [10, 8]]) for (let x = up % 4; x < w; x += gap) tx.fillRect(x, y - up, 1, 1);   // bands melt into each other
  }
  if (t > 0.5) { tx.fillStyle = PAPER; for (let i = 0; i < 40; i++) tx.fillRect((i * 37) % w, ((i * 53 + cam * 0.3) | 0) % h, 2, 2); }
  const g = h - 18 + cam;
  tx.drawImage(pic('graves'), 0, g - 20);
  for (let i = 0; i < n; i++) {
    let y = g - (i + 1) * SEG;
    if (y > h || y < -SEG * 4) continue;
    if (i === n - 1) y -= Math.round(fall * fall * 160);
    const lean = Math.round(Math.sin(i * 1.7) * 4);
    tx.drawImage(segment(S.tower[i], 'shelf'), 12 + lean, Math.round(y)); ix.drawImage(segment(S.tower[i], 'items'), 12 + lean, Math.round(y));
  }
}
tw.addEventListener('wheel', e => { scroll -= e.deltaY / 2; e.preventDefault(); }, { passive: false });
let tdrag = null;
tw.addEventListener('pointerdown', e => { tdrag = e.clientY; tw.setPointerCapture(e.pointerId); });
tw.addEventListener('pointermove', e => { if (tdrag !== null) { scroll += e.clientY - tdrag; tdrag = e.clientY; } });
tw.addEventListener('pointerup', () => { tdrag = null; });

// ---------------------------------------------------------------- left panel
let tab = 'hero', dirty = true;
for (const b of document.querySelectorAll('[data-tab]')) b.onclick = () => {
  tab = b.dataset.tab;
  b.classList.remove('new');
  for (const o of document.querySelectorAll('[data-tab]')) {
    o.setAttribute('aria-selected', o === b);
    $(o.dataset.tab).hidden = o !== b;
  }
  dirty = true;
};
const put = (el, k, v) => { if (el[k] !== v) el[k] = v; };

const attrEls = ATTRS.map(([k, name, what]) => {
  const d = document.createElement('div');
  d.className = 'attr';
  d.innerHTML = `<img alt=""><span>${name}</span><b></b><button aria-label="Add a point to ${name}">+</button><small>${what}</small>`;
  d.querySelector('button').onclick = e => {
    const n = Math.min(S.pts, e.shiftKey ? S.pts : 1);
    if (!n) return;
    S.pts -= n; S.attr[k] += n; note(500, 700, 0.08, 0.2); grown(); save();
  };
  $('attrs').append(d);
  return d;
});
function showHero() {
  const t = stats(), need = xpNeed(S.lvl);
  drawHeadTab(); drawSlots(); const seen = headGear(S.gear);
  drawMe(seen);
  put($('lvl'), 'textContent', `Level ${S.lvl}`);
  put($('title'), 'textContent', RANKS[rankAt(peen())][1]);
  $('xpBlood').style.clipPath = `inset(${(97 - 95 * S.xp / need).toFixed(1)}px 0 0)`;    // blood rises up the skull
  put($('xp'), 'textContent', S.pts ? `${S.pts} point${S.pts > 1 ? 's' : ''}` : `${fmt(S.xp)} / ${fmt(need)} XP`);
  $('xp').style.color = S.pts ? 'var(--husk)' : '';
  ATTRS.forEach(([k], i) => {
    const b = attrEls[i].querySelector('button'), num = attrEls[i].querySelector('b');
    put(num, 'textContent', String(t[k]));
    num.style.color = t[k] > S.attr[k] ? '#231f42' : '';
 b.disabled = !S.pts; b.classList.toggle('go', S.pts > 0);
  });
  const lines = [['E-peen bonus', `+${t.pct + t.girth}%`], ['Second drop', `${t.dbl}%`], ['Golden chests', `${(GOLD_CHANCE * 100 * (1 + t.gc / 100)).toFixed(1)}%`], ['XP bonus', `+${t.xp}%`],
    ...AFFIX.slice(REAL_AFFIXES).map(a => [a.txt.replace('+# ', ''), t[a.k]])];
  $('sheet').innerHTML = lines.map(([a, b]) => `<span>${a}</span><b>${b}</b>`).join('');
}

const pieceEls = PIECES.map(p => {
  const d = document.createElement('div');
  d.innerHTML = `<h3></h3><div class="cost">${Object.keys(p.cost).map(k => `<span><img src="${ITEM[k].url}" alt=""><i style="font-style:normal"></i></span>`).join('')}</div><button>Build</button>`;
  d.querySelector('button').onclick = () => make(p);
  $('pieces').append(d);
  return d;
});
$('rank').innerHTML = '<b></b><span></span><i><u></u></i><small></small>';
function showPeen() {
  const cm = peen(), r = rankAt(cm), nx = RANKS[r + 1], [big, title, bar, sm] = $('rank').children;
  put(big, 'textContent', tall(cm));
  put(title, 'textContent', `${RANKS[r][1]}: taller than ${RANKS[r][2]}`);
  bar.firstChild.style.width = nx ? (cm - RANKS[r][0]) / (nx[0] - RANKS[r][0]) * 100 + '%' : '100%';
  put(sm, 'textContent', nx ? `Next: ${nx[2]}, ${tall(nx[0])}` : 'There is nothing left to be taller than.');
  let teased = false;
  PIECES.forEach((p, i) => {
    const d = pieceEls[i], open = S.top >= p.need, btn = d.querySelector('button');
    const [h, cost] = d.children;
    d.hidden = !open && teased;                    // show just the next locked one
    if (!open) teased = true;
    cost.hidden = btn.hidden = !open;
    if (!open) { put(d, 'className', 'piece lock'); put(h, 'textContent', `Next piece at ${tall(p.need)}`); return; }
    const ok = canMake(p);
    put(d, 'className', ok ? 'piece ok' : 'piece');
    put(h, 'textContent', p.name);
    priceOf(p).forEach(([it, n], k) => {
      const s = cost.children[k], got = have(it.id);
      put(s, 'className', got >= n ? 'ok' : '');
      put(s, 'title', S.found[it.id] ? it.name : 'Not found yet');
      put(s.children[1], 'textContent', `${fmt(got)}/${fmt(n)}`);
    });
    btn.disabled = !ok;
    btn.classList.toggle('go', ok);
    put(btn, 'textContent', `+${tall(heightOf(p))}`);
    btn.setAttribute('aria-label', `Build ${p.name}`);
  });
}

const GOT = url('brag_on'), LOCKED = url('brag_off');
const bragEls = BRAGS.map(b => {
  const d = document.createElement('div');
  d.innerHTML = `<img alt=""><span>${b.name}</span><small>${b.how}</small>`;
  $('bragList').append(d);
  return d;
});
function showBrags() {
  const lines = [['Chests popped', fmt(S.popped)], ['Golden ones', fmt(S.goldPopped)], ['Most waiting', `(${fmt(S.maxWait)})`],
    ['Biggest pop', fmt(S.bestHaul)], ['Longest tab', span(S.bestOpen)], ['Trinkets found', `${ITEMS.filter(i => S.found[i.id]).length}/${ITEMS.length}`],
    ['Shinies', `${Object.keys(S.shiny).length} (+${Math.round((glow() - 1) * 100)}%)`], ['Best e-peen', tall(S.top)]];
  $('stats').innerHTML = lines.map(([a, b]) => `<span>${a}</span><b>${b}</b>`).join('');
  BRAGS.forEach((b, i) => {
    put(bragEls[i], 'className', S.brags[b.id] ? 'got' : '');
    put(bragEls[i].children[0], 'src', S.brags[b.id] ? GOT : LOCKED);
    put(bragEls[i].children[0], 'alt', S.brags[b.id] ? 'Done' : 'Not yet');
  });
}

function bragText() {
  const r = RANKS[rankAt(peen())];
  return `My Chest Nut e-peen is ${tall(peen())}. That's taller than ${r[2]}. Level ${S.lvl}, ${fmt(S.popped)} chests popped, (${S.maxWait}) at once.`;
}
async function copy(text, btn) {
  const old = btn.dataset.t || (btn.dataset.t = btn.textContent);
  try { await navigator.clipboard.writeText(text); btn.textContent = 'Copied'; } catch { prompt('Copy this:', text); }
  setTimeout(() => { btn.textContent = old; }, 1500);
}
function drawCard() {
  const c = document.createElement('canvas'); c.width = 800; c.height = 450;
  const g = c.getContext('2d'), r = RANKS[rankAt(peen())];
  g.imageSmoothingEnabled = false;
  tile(g, pic('t_slab'), 0, 0, 800, 450);
  const hero = blank(136, 168);
  drawHero(hero.getContext('2d'), S.gear);
  g.drawImage(hero, 500, 57, 272, 336);
  border(g, pic('rope'), 492, 49, 288, 352, 8);
  border(g, pic('frame'), 0, 0, 800, 450, 22);
  const line = (s, x, y, size, col) => { g.font = gameFont(size / textSize()); g.fillStyle = col; g.fillText(cased(s), x, y, 460); };
  g.drawImage(pic('small0'), 34, 34);
  line('Chest Nut', 106, 68, 36, PAPER);
  line(tall(peen()), 40, 180, 84, '#d3b56a');
  line(r[1], 40, 232, 36, PAPER);
  line('Taller than', 40, 272, 24, '#cbad91');
  line(r[2], 40, 300, 24, '#cbad91');
  line(`Level ${S.lvl}`, 40, 350, 24, '#c77158');
  line(`${fmt(S.popped)} chests popped`, 40, 378, 24, '#c77158');
  line(`(${S.maxWait}) at once`, 40, 406, 24, '#c77158');
  return c;
}
$('card').onclick = () => drawCard().toBlob(b => {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(b); a.download = 'chest-nut-brag.png'; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 5000);
});
$('copy').onclick = e => copy(bragText(), e.currentTarget);
$('exp').onclick = e => { save(); copy(btoa(packed()), e.currentTarget); };
$('imp').onclick = () => {
  const t = prompt('Paste a save code. It replaces what you have now.');
  if (!t) return;
  try { S = parse(atob(t.trim())); } catch { toast('That is not a save code', 5); return; }
  S.last = Date.now(); S.openMs = 0;
  restart();
};
$('wipe').onclick = () => { if (confirm('Throw away every item and your whole e-peen?')) { S = fresh(); restart(); } };
function restart() {
  chain.on = false; haul = newHaul(); setArm(null); cachedStats = null;
  arrive(); drawBack(); drawMaps(); crowd(); drawAtlas();
  unpackGround(); relabel(); save(); dirty = bagDirty = true; showMute(); tick();
}

function showMute() { $('mute').textContent = S.mute ? 'Muted' : 'Sound'; $('mute').title = S.mute ? 'Turn the sound on' : 'Turn the sound off'; $('mute').setAttribute('aria-pressed', S.mute); }
$('mute').onclick = () => { S.mute = !S.mute; showMute(); save(); if (!S.mute) note(440, 880, 0.1, 0.25); };
$('more').onclick = e => {
  if (!active) return;
  addChests(100); showTab(); dirty = true;
  if (!S.mute) note(110, 55, 0.2, 0.3);
  if (e.detail) e.target.blur();                       // clicked, not pressed by key: Space goes back to popping chests
};

let shownWait = -1, drawnAt = 0;
function showUI(now) {
  if (S.wait !== shownWait) {
    shownWait = S.wait;
    $('num').textContent = `(${S.wait})`;
    $('popAll').disabled = !S.wait;
    showTab();
  }
  put($('popAll'), 'textContent', chain.on ? 'Stop' : 'Pop them all');
  put($('names'), 'textContent', S.bare ? 'Show labels' : 'Hide labels');
  put($('filter'), 'textContent',['Showing all', 'Hiding junk', 'Rare and up'][S.filter]);
  $('grab').disabled = $('sellFloor').disabled = !G.length;
  if (bagDirty) { showBag(); dirty = true; }
  if (dirty && now - drawnAt > 120) {
    dirty = false; drawnAt = now;
    if (tab === 'hero') showHero(); else if (tab === 'peen') showPeen(); else showBrags();
    document.querySelector('[data-tab=peen]').classList.toggle('new', tab !== 'peen' && PIECES.some(canMake));
    document.querySelector('[data-tab=hero]').classList.toggle('new', tab !== 'hero' && S.pts > 0);
  }
}

// ---------------------------------------------------------------- one tab at a time
const me = String(Math.random());
addEventListener('storage', e => {
  if (e.key !== OWNER || !e.newValue || e.newValue === me || !active) return;
  active = false; chain.on = false;
  document.title = shownTitle = 'chest nut (other tab)';
  $('asleep').hidden = false;
});
$('wake').onclick = () => location.reload();

// ---------------------------------------------------------------- go
let then = 0;
function loop(now) {
  requestAnimationFrame(loop);
  const dt = Math.min(0.05, (now - then) / 1000 || 0);
  then = now;
  if (!active) return;
  resize();
  frame(dt);
  showUI(now);
  if (tab === 'peen') drawTower(dt);
}
function start() {
  store.set(OWNER, me);
  load(); arrive();
  resize();
  unpackGround(); relabel();
  showMute();
  tick();
  save();
  if (missed >= 1) banner(`You closed the tab for ${span(missed * CHEST_MS)}.<br>That's ${fmt(missed)} chest${missed > 1 ? 's' : ''} you didn't get.`, 9000);
  else if (!saveOk) banner('This browser won\'t let the game save. Closing the tab loses everything.', 12000);
  else if (!S.popped) banner('Hold down on the chest tower', 9000);
  // A worker's timer keeps ticking on time in a background tab; page timers get slowed down.
  try {
    const w = new Worker(URL.createObjectURL(new Blob(['setInterval(()=>postMessage(0),1000)'])));
    w.onmessage = tick;
  } catch {}
  setInterval(tick, 1000);
  setInterval(save, 5000);
  addEventListener('pagehide', () => { if (active) { tick(); save(); } });
  // Holding a lock asks the browser not to freeze the tab.
  try { navigator.locks.request('chestnut.' + me, () => new Promise(() => {})).catch(() => {}); } catch {}
  requestAnimationFrame(loop);
}
const ready = Promise.all([devReady, artReady]).then(([ok]) => { layPage(); start(); return ok; });
