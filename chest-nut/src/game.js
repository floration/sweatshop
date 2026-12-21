const $ = id => document.getElementById(id);
const KEY = 'chestnut.save', OWNER = 'chestnut.owner';
const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
const rnd = n => Math.random() * n, pick = a => a[Math.floor(rnd(a.length))];
const fmt = n => Math.floor(n).toLocaleString('en-US');
const store = {
  get(k) { try { return localStorage.getItem(k); } catch { return null; } },
  set(k, v) { try { localStorage.setItem(k, v); return true; } catch { return false; } },
};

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
  v: 1, wait: START_CHESTS, gold: 2, acc: 0, last: Date.now(), openMs: 0, bestOpen: 0, maxWait: START_CHESTS,
  inv: {}, found: {}, shiny: {}, made: {}, tower: [], cm: 0,
  popped: 0, goldPopped: 0, smushed: 0, bestHaul: 0, brags: {}, mute: false, since: Date.now(),
});
let S = fresh(), missed = 0, active = true;

function parse(txt) {
  const o = JSON.parse(txt), f = fresh();
  if (!o || typeof o !== 'object' || !Array.isArray(o.tower)) throw new Error('not a save');
  for (const k in f) {
    if (typeof o[k] !== typeof f[k] || o[k] === null) continue;
    if (typeof f[k] === 'number' && !(o[k] >= 0 && Number.isFinite(o[k]))) continue;
    f[k] = o[k];
  }
  f.tower = f.tower.filter(id => PIECE[id]);
  for (const k in f.inv) if (!ITEM[k] || !(f.inv[k] >= 0)) delete f.inv[k];
  f.wait = Math.floor(f.wait);
  f.gold = Math.min(f.gold, f.wait);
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
let saveOk = true;
function save() { if (active) saveOk = store.set(KEY, JSON.stringify(S)); }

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
    S.wait += n;
    for (let i = 0; i < Math.min(n, 1e5); i++) if (Math.random() < GOLD_CHANCE) S.gold++;
    S.maxWait = Math.max(S.maxWait, S.wait);
    if (document.hidden) awayGain += n;
    checkBrags();
    save();
  }
  showTab();
  if (!document.hidden) showClock();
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
    g.drawImage(CHESTS[lvl === 'gold' ? 4 : 0].small, 1, 4, 30, 24);
    $('icon').href = c.toDataURL();
  }
}
function showClock() {
  const left = Math.ceil((CHEST_MS - S.acc) / 1000);
  $('nextText').textContent = `Next chest ${Math.floor(left / 60)}:${String(left % 60).padStart(2, '0')}`;
  $('nextBar').style.width = S.acc / CHEST_MS * 100 + '%';
  $('open').textContent = 'Tab open ' + span(S.openMs);
}
let awayGain = 0, awayTimer = 0;
function banner(html, ms = 6000) {
  $('away').innerHTML = html;
  $('away').classList.add('on');
  clearTimeout(awayTimer);
  awayTimer = setTimeout(() => $('away').classList.remove('on'), ms);
}
document.addEventListener('visibilitychange', () => {
  if (document.hidden) { chain.on = false; awayGain = 0; save(); return; }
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

// ---------------------------------------------------------------- loot
function roll(weights) {
  let t = rnd(weights.reduce((a, b) => a + b, 0));
  for (let i = 0; i < weights.length; i++) if ((t -= weights[i]) < 0) return i;
  return 0;
}
const WEIGHTS = RARITY.map(r => r.weight);
function gain(it) {
  const isNew = !S.found[it.id], shiny = Math.random() < SHINY_CHANCE && !S.shiny[it.id];
  S.inv[it.id] = (S.inv[it.id] || 0) + 1;
  S.found[it.id] = (S.found[it.id] || 0) + 1;
  if (shiny) S.shiny[it.id] = 1;
  dirty = true;
  return { it, isNew, shiny };
}
function loot(gold) {
  S.wait--; S.popped++;
  if (gold) { S.gold--; S.goldPopped++; }
  const got = gain(pick(BY_RAR[roll(gold ? GOLD_WEIGHTS : WEIGHTS)]));
  haul.n++;
  haul.rar[got.it.rar]++;
  haul.items[got.it.id] = (haul.items[got.it.id] || 0) + 1;
  haul.at = performance.now();
  S.bestHaul = Math.max(S.bestHaul, haul.n);
  if (got.it.rar >= 4 || got.shiny) toast((got.shiny ? 'Shiny! ' : '') + got.it.name, got.it.rar, got.it.url);
  return got;
}
const newHaul = () => ({ n: 0, rar: RARITY.map(() => 0), items: {}, at: 0 });
let haul = newHaul();
function showHaul() {
  const h = haul;
  haul = newHaul();
  checkBrags(); save();
  if (h.n < 10) return;
  const best = Object.keys(h.items).map(k => ITEM[k]).sort((a, b) => b.rar - a.rar || b.i - a.i).slice(0, 7);
  $('haul').innerHTML = `<h2>Popped ${fmt(h.n)}</h2>` +
    RARITY.map((r, i) => h.rar[i] ? `<p style="color:${r.color}"><span>${r.name}</span><span>${fmt(h.rar[i])}</span></p>` : '').join('') +
    `<div class="best">${best.map(b => `<img src="${b.url}" alt="${b.name}" title="${b.name}">`).join('')}</div>`;
  $('haul').hidden = false;
}
$('haul').onclick = () => { $('haul').hidden = true; };

function toast(text, rar, url) {
  const d = document.createElement('div');
  if (url) { const i = new Image(); i.src = url; i.alt = ''; d.append(i); }
  const s = document.createElement('span');
  s.textContent = text; s.style.color = RARITY[rar].color;
  d.append(s);
  $('toasts').append(d);
  while ($('toasts').children.length > 4) $('toasts').firstChild.remove();
  setTimeout(() => d.remove(), 5000);
}
function checkBrags() {
  for (const b of BRAGS) if (!S.brags[b.id] && b.test(S)) {
    S.brags[b.id] = Date.now();
    toast('Brag: ' + b.name, 1);
    if (tab !== 'brags') document.querySelector('[data-tab=brags]').classList.add('new');
    dirty = true;
  }
}

// ---------------------------------------------------------------- the yard
const PX = 2, FLOOR = 14;
const cv = $('field'), cx = cv.getContext('2d');
let W = 0, H = 0, back = null, cols = [], mode = 0, flash = 0, shake = 0, small = 0;
const MODES = [{ w: 40, h: 30, s: 2, a: 'big' }, { w: 20, h: 15, s: 1, a: 'big' }, { w: 10, h: 8, s: 1, a: 'small' }];
const bits = [], flyers = [], chain = { on: false, t: 0, n: 0 };
const mouse = { x: -99, y: -99, down: false };

const colsFor = m => Math.max(1, Math.floor((W - 8) / (MODES[m].w + 1)));
const rowsFor = m => Math.max(1, Math.floor((H - FLOOR - 58) / MODES[m].h));
const room = m => colsFor(m) * rowsFor(m);
const onField = () => cols.reduce((n, c) => n + c.length, 0);

function resize() {
  const r = cv.getBoundingClientRect();
  const w = Math.max(60, Math.ceil(r.width / PX)), h = Math.max(100, Math.ceil(r.height / PX));
  if (w === W && h === H) return;
  W = cv.width = w; H = cv.height = h;
  drawBack();
  rebuild(bestMode());
}
function bestMode() { for (let m = 0; m < 3; m++) if (room(m) >= S.wait) return m; return 2; }
function rebuild(m) {
  mode = m;
  cols = Array.from({ length: colsFor(m) }, () => []);
}
function drawBack() {
  back = document.createElement('canvas'); back.width = W; back.height = H;
  const g = back.getContext('2d'), sky = ['#f7dca6', '#f5d59a', '#f3cd8d', '#f0c380', '#edb873'];
  sky.forEach((c, i) => { g.fillStyle = c; g.fillRect(0, Math.floor(H * i / 5), W, H); });
  let seed = 7;
  const r = n => (seed = (seed * 16807) % 2147483647) % n;
  const blob = (x, y, rad, c) => {
    g.fillStyle = c;
    for (let dy = -rad; dy <= rad; dy++) { const w = Math.floor(Math.sqrt(rad * rad - dy * dy)); g.fillRect(x - w, y + dy, w * 2, 1); }
  };
  for (const [col, trunk, base, size, gap] of [['#e2a35f', '#d3924f', 0.80, 26, 62], ['#cf8445', '#b06b37', 0.93, 36, 96]]) {
    const by = Math.floor(H * base);
    for (let x = -10; x < W + 40; x += gap + r(30)) {
      const s = size + r(14), top = by - s * 2;
      g.fillStyle = trunk; g.fillRect(x - 3, top, 6, H);
      blob(x, top, s, col); blob(x - s * 0.7 | 0, top + s * 0.4 | 0, s * 0.7 | 0, col); blob(x + s * 0.7 | 0, top + s * 0.4 | 0, s * 0.7 | 0, col);
    }
    g.fillStyle = trunk; g.fillRect(0, by, W, H);
  }
  g.fillStyle = '#6d3f22'; g.fillRect(0, H - FLOOR, W, FLOOR);
  g.fillStyle = '#8c5a2e'; g.fillRect(0, H - FLOOR, W, 3);
  for (let i = 0; i < W / 6; i++) { g.fillStyle = r(2) ? '#d98a34' : '#b4562a'; g.fillRect(r(W), H - FLOOR + r(11), 3, 1); }
}

function fill(dt) {
  if (room(mode) < S.wait && mode < 2) rebuild(bestMode());
  if (S.wait && !chain.on && !mouse.down && performance.now() - haul.at > 1500 && bestMode() < mode) {
    small += dt;
    if (small > 0.4) { small = 0; rebuild(bestMode()); }
  } else small = 0;
  let have = onField();
  const want = Math.min(S.wait, room(mode));
  let gold = S.gold - cols.reduce((n, c) => n + c.filter(b => b.pal === 4).length, 0);
  const M = MODES[mode], rows = rowsFor(mode);
  let add = Math.min(want - have, Math.ceil((want - have) * dt * 5));
  while (add-- > 0) {
    let c = pick(cols);
    for (let i = 0; i < 2; i++) { const o = pick(cols); if (o.length < c.length) c = o; }
    if (c.length >= rows) c = cols.reduce((a, b) => b.length < a.length ? b : a);
    const isGold = gold > 0 && Math.random() < gold / (S.wait - have);
    if (isGold) gold--;
    const top = c.length ? c[c.length - 1].y : H;
    c.push({ y: Math.min(-M.h - rnd(40), top - M.h), vy: 0, pal: isGold ? 4 : roll([60, 25, 9, 6]), jig: 0, land: false });
    have++;
  }
}
const colX = i => Math.floor((W - cols.length * (MODES[mode].w + 1)) / 2) + i * (MODES[mode].w + 1);

function pop(ci, bi) {
  const M = MODES[mode], b = cols[ci][bi];
  if (!b || S.wait <= 0) return;
  cols[ci].splice(bi, 1);
  for (const o of cols[ci].slice(bi)) o.land = false;
  $('haul').hidden = true;
  const got = loot(b.pal === 4), r = got.it.rar;
  popSound();
  const x = colX(ci) + M.w / 2, y = b.y + M.h / 2, pal = CHEST_PALS[b.pal];
  for (let i = 0; i < (mode === 2 ? 4 : 8) && bits.length < 700; i++)
    bits.push({ x, y, vx: rnd(200) - 100, vy: -rnd(170) - 20, s: 1 + Math.floor(rnd(3)), c: pick(pal), t: 0.4 + rnd(0.5) });
  if (r >= 2) for (let i = 0; i < r * 7 && bits.length < 800; i++)
    bits.push({ x, y, vx: rnd(260) - 130, vy: -rnd(260), s: 2, c: RARITY[r].color, t: 0.6 + rnd(0.6) });
  if (flyers.length > 160) flyers.splice(flyers.findIndex(f => f.r < 3), 1);
  flyers.push({ x, y, vx: rnd(60) - 30, vy: -110 - rnd(60) - r * 8, it: got.it, r, t: 0, life: 0.8 + r * 0.35, shiny: got.shiny, isNew: got.isNew });
  if (r >= 2) fanfare(r);
  if (r >= 4 && !calm) { flash = 0.35; shake = 0.5; }
}
function sweep(x0, y0, x1, y1) {
  const M = MODES[mode], n = Math.max(1, Math.ceil(Math.hypot(x1 - x0, y1 - y0) / (M.h / 2)));
  for (let i = 1; i <= n; i++) {
    const h = hit(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n);
    if (h) pop(h[0], h[1]);
  }
}
function hit(x, y) {
  const M = MODES[mode], ci = Math.floor((x - colX(0)) / (M.w + 1));
  if (!cols[ci]) return null;
  const bi = cols[ci].findIndex(b => y >= b.y && y < b.y + M.h);
  return bi < 0 ? null : [ci, bi];
}
function popAny() {
  const full = cols.map((c, i) => i).filter(i => cols[i].length && cols[i][cols[i].length - 1].y > -MODES[mode].h);
  if (!full.length) return false;
  const c = pick(full);
  // usually off the top, sometimes from inside the pile so it caves in
  pop(c, Math.random() < 0.7 ? cols[c].length - 1 : Math.floor(rnd(cols[c].length)));
  return true;
}

function frame(dt) {
  fill(dt);
  if (chain.on) {
    chain.n += dt * Math.min(400, 10 + 26 * chain.t + 34 * chain.t * chain.t);
    chain.t += dt;
    while (chain.n >= 1 && S.wait) { chain.n--; if (!popAny()) { chain.n = 0; break; } }
    if (!S.wait) chain.on = false;
  }
  if (haul.n && !chain.on && performance.now() - haul.at > 1100) showHaul();

  const M = MODES[mode];
  cx.setTransform(1, 0, 0, 1, 0, 0);
  cx.imageSmoothingEnabled = false;
  if (shake > 0) { shake -= dt; cx.translate(Math.round(rnd(6) - 3), Math.round(rnd(6) - 3)); }
  cx.drawImage(back, 0, 0);

  const over = mouse.x >= 0 && !chain.on ? hit(mouse.x, mouse.y) : null;
  for (let i = 0; i < cols.length; i++) {
    const c = cols[i], x = colX(i);
    let floor = H - FLOOR + 2;
    for (let j = 0; j < c.length; j++) {
      const b = c[j], rest = floor - M.h;
      if (b.y < rest) { b.vy += 1500 * dt; b.y += b.vy * dt; }
      if (b.y >= rest) {
        b.y = rest;
        if (!b.land) { b.land = true; b.jig = Math.min(1, b.vy / 500); }
        b.vy = 0;
      }
      b.jig = Math.max(0, b.jig - dt * 6);
      floor = b.y;
      const q = Math.round(b.jig * 3 * M.s), lift = over && over[0] === i && over[1] === j ? 2 * M.s : 0;
      cx.drawImage(CHESTS[b.pal][M.a], x - (q >> 1), Math.round(b.y) + q - lift, M.w + q, M.h - q);
    }
  }

  for (let i = bits.length - 1; i >= 0; i--) {
    const b = bits[i];
    b.t -= dt; b.vy += 520 * dt; b.x += b.vx * dt; b.y += b.vy * dt;
    if (b.t <= 0) { bits[i] = bits[bits.length - 1]; bits.pop(); continue; }
    cx.fillStyle = b.c; cx.fillRect(b.x | 0, b.y | 0, b.s, b.s);
  }
  cx.textAlign = 'center';
  cx.font = '12px Conker';
  for (let i = flyers.length - 1; i >= 0; i--) {
    const f = flyers[i];
    f.t += dt;
    if (f.t > f.life) { flyers.splice(i, 1); continue; }
    f.vy *= Math.exp(-2.6 * dt); f.x += f.vx * dt; f.y = Math.max(20, f.y + f.vy * dt);
    const z = f.r >= 3 ? 2 : 1, x = Math.round(f.x), y = Math.round(f.y);
    if (f.r >= 3) {
      cx.fillStyle = RARITY[f.r].color;
      cx.globalAlpha = 0.5 * (1 - f.t / f.life);
      for (let k = 0; k < 8; k++) {
        const a = k * Math.PI / 4 + f.t * 2;
        for (let d = 16; d < 34; d += 3) cx.fillRect(x + Math.cos(a) * d | 0, y + Math.sin(a) * d | 0, 3, 3);
      }
      cx.globalAlpha = 1;
    }
    if (f.life - f.t > 0.15 || (f.t * 30 & 1)) cx.drawImage(f.it.img, x - 7 * z, y - 7 * z, 14 * z, 14 * z);
    if (f.r >= 2 || f.shiny) {
      const s = ((f.shiny ? '\u2605 ' : '') + f.it.name).toUpperCase(), ty = y - 7 * z - 4;
      const w = Math.ceil(cx.measureText(s).width), tx = Math.max(w / 2 + 4, Math.min(W - w / 2 - 4, x));
      const left = Math.round(tx - w / 2);
      cx.fillStyle = '#2b130e'; cx.fillRect(left - 3, ty - 10, w + 5, 13);
      cx.fillStyle = RARITY[f.r].color; cx.textAlign = 'left'; cx.fillText(s, left, ty);
    }
  }
  if (flash > 0) { flash -= dt; cx.fillStyle = `rgba(255,240,200,${Math.max(0, flash) * 1.6})`; cx.fillRect(0, 0, W, H); }
}

const spot = e => { const r = cv.getBoundingClientRect(); return [(e.clientX - r.left) / PX, (e.clientY - r.top) / PX]; };
cv.addEventListener('pointerdown', e => {
  if (e.button) return;
  [mouse.x, mouse.y] = spot(e);
  mouse.down = true;
  try { cv.setPointerCapture(e.pointerId); } catch {}
  $('haul').hidden = true;
  sweep(mouse.x, mouse.y, mouse.x, mouse.y);
});
cv.addEventListener('pointermove', e => {
  const [x, y] = spot(e);
  if (mouse.down) sweep(mouse.x, mouse.y, x, y);
  mouse.x = x; mouse.y = y;
});
const lift = () => { mouse.down = false; };
cv.addEventListener('pointerup', lift);
cv.addEventListener('pointercancel', lift);
cv.addEventListener('pointerleave', () => { mouse.x = -99; });
$('pop1').onclick = () => popAny();
$('popAll').onclick = () => { if (chain.on) chain.on = false; else { chain.on = true; chain.t = chain.n = 0; } dirty = true; };

// ---------------------------------------------------------------- crafting
const priceOf = p => Object.entries(p.cost).map(([k, n]) => [ITEM[k], Math.round(n * GROWTH ** (S.made[p.id] || 0))]);
const glow = () => 1 + 0.05 * Object.keys(S.shiny).length;
const heightOf = p => p.cm * GROWTH ** (S.made[p.id] || 0) * glow();
const canMake = p => S.cm >= p.need && priceOf(p).every(([it, n]) => (S.inv[it.id] || 0) >= n);
const rankAt = cm => RANKS.reduce((b, r, i) => cm >= r[0] ? i : b, 0);

function make(p) {
  if (!canMake(p)) return false;
  for (const [it, n] of priceOf(p)) S.inv[it.id] -= n;
  const before = rankAt(S.cm);
  S.cm += heightOf(p);
  S.made[p.id] = (S.made[p.id] || 0) + 1;
  S.tower.push(p.id);
  drop = 1; scroll = 0;
  note(150, 60, 0.18, 0.5, 'square'); crack(0.4);
  if (rankAt(S.cm) > before) {
    const r = RANKS[rankAt(S.cm)];
    toast(`${r[1]}: taller than ${r[2]}`, 4);
    fanfare(4);
  }
  checkBrags(); dirty = true; save();
  return true;
}
function smush(it, times) {
  if (it.rar >= 5) return;
  const n = Math.min(times, Math.floor((S.inv[it.id] || 0) / SMUSH));
  if (!n) return;
  const got = {};
  for (let i = 0; i < n; i++) {
    S.inv[it.id] -= SMUSH;
    S.smushed++;
    const g = gain(pick(BY_RAR[it.rar + 1]));
    got[g.it.id] = (got[g.it.id] || 0) + 1;
    if (g.shiny) toast('Shiny! ' + g.it.name, g.it.rar, g.it.url);
  }
  for (const k of Object.keys(got).slice(0, 4)) toast(`+${got[k]} ${ITEM[k].name}`, ITEM[k].rar, ITEM[k].url);
  note(300, 80, 0.16, 0.35, 'sawtooth'); crack(0.3);
  if (it.rar >= 1) fanfare(it.rar + 1);
  checkBrags(); save();
}

// the monument, one drawn block per piece, newest on top
const tw = $('tower'), tx = tw.getContext('2d');
let drop = 0, scroll = 0;
const SEG = 20, SHADE = ['#8d6a4a', '#5f8f33', '#357fae', '#8f4bb0', '#c98a1c', '#b53c34'];
const segCache = {};
function segment(id) {
  if (segCache[id]) return segCache[id];
  const p = PIECE[id], c = document.createElement('canvas'); c.width = 54; c.height = SEG;
  const g = c.getContext('2d'), its = Object.keys(p.cost).map(k => ITEM[k]);
  const three = its.length === 1 ? [0, 0, 0] : its.length === 2 ? [0, 1, 0] : [1, 0, 2];
  g.fillStyle = '#2a1510'; g.fillRect(0, 13, 54, 7);
  g.fillStyle = SHADE[p.rar]; g.fillRect(1, 14, 52, 5);
  g.fillStyle = 'rgba(255,255,255,.35)'; g.fillRect(1, 14, 52, 1);
  g.fillStyle = 'rgba(0,0,0,.25)'; g.fillRect(1, 18, 52, 1);
  three.forEach((k, i) => g.drawImage(its[k].img, 3 + i * 17, 0));
  return segCache[id] = c;
}
const mix = (a, b, t) => `rgb(${a.map((v, i) => Math.round(v + (b[i] - v) * t)).join()})`;
function drawTower(dt) {
  const w = 66, h = Math.max(60, Math.round(tw.clientHeight / PX));
  if (tw.width !== w || tw.height !== h) { tw.width = w; tw.height = h; }
  drop = Math.max(0, drop - dt * 3.5);
  const n = S.tower.length, over = Math.max(0, n * SEG + 40 - h);
  scroll = Math.max(0, Math.min(over, scroll));
  const cam = over - scroll;                       // pixels of ground scrolled out of view
  const up = n ? S.cm * (cam / Math.max(1, n * SEG)) : 0;
  const t = Math.min(1, Math.log10(1 + up / 1000) / 4);   // goes dark on the way to space
  for (let i = 0; i < 6; i++) {
    const k = Math.min(1, t + (5 - i) * 0.03);
    tx.fillStyle = mix([243, 205, 141], [22, 16, 48], k);
    tx.fillRect(0, Math.floor(h * i / 6), w, h);
  }
  if (t > 0.5) { tx.fillStyle = '#ffeccb'; for (let i = 0; i < 30; i++) tx.fillRect((i * 37) % w, ((i * 53 + cam * 0.3) | 0) % h, 1, 1); }
  const g = h - 10 + cam;
  tx.fillStyle = '#6d3f22'; tx.fillRect(0, g, w, 20);
  tx.fillStyle = '#8c5a2e'; tx.fillRect(0, g, w, 2);
  for (let i = 0; i < n; i++) {
    let y = g - (i + 1) * SEG;
    if (y > h || y < -SEG * 4) continue;
    if (i === n - 1) y -= Math.round(drop * drop * 80);
    const lean = Math.round(Math.sin(i * 1.7) * 2);
    tx.drawImage(segment(S.tower[i]), 6 + lean, Math.round(y));
  }
}
tw.addEventListener('wheel', e => { scroll -= e.deltaY / 4; e.preventDefault(); }, { passive: false });
let tdrag = null;
tw.addEventListener('pointerdown', e => { tdrag = e.clientY; tw.setPointerCapture(e.pointerId); });
tw.addEventListener('pointermove', e => { if (tdrag !== null) { scroll += (e.clientY - tdrag) / PX; tdrag = e.clientY; } });
tw.addEventListener('pointerup', () => { tdrag = null; });

// ---------------------------------------------------------------- side panel
let tab = 'stash', sel = ITEMS[0], dirty = true;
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

const cells = ITEMS.map(it => {
  const b = document.createElement('button');
  b.innerHTML = `<s></s><img src="${it.url}" alt=""><em></em>`;
  b.style.setProperty('--rc', RARITY[it.rar].color);
  b.onclick = () => { sel = it; dirty = true; };
  $('grid').append(b);
  return b;
});
$('info').innerHTML = '<h3></h3><p></p><div class="row"><button></button><button></button></div>';
const [iName, iText] = $('info').children, [sm1, smA] = $('info').querySelectorAll('button');
sm1.onclick = () => smush(sel, 1);
smA.onclick = () => smush(sel, Infinity);

function showStash() {
  ITEMS.forEach((it, i) => {
    const n = S.inv[it.id] || 0, seen = S.found[it.id], b = cells[i];
    put(b, 'className', seen ? (n ? '' : 'none') : 'no');
    put(b.children[0], 'textContent', S.shiny[it.id] ? '\u2605' : '');
    put(b.children[2], 'textContent', seen ? (n > 9999 ? Math.floor(n / 1000) + 'k' : String(n)) : '');
    b.setAttribute('aria-pressed', it === sel);
    b.setAttribute('aria-label', seen ? `${it.name}, ${n}` : 'Not found yet');
  });
  const seen = S.found[sel.id], n = S.inv[sel.id] || 0, next = RARITY[sel.rar + 1];
  put(iName, 'textContent', seen ? sel.name : '???');
  iName.style.color = RARITY[sel.rar].color;
  put(iText, 'textContent', seen ? `${RARITY[sel.rar].name}. ${sel.flavor}` : `A ${RARITY[sel.rar].name} thing you haven't found.`);
  sm1.hidden = smA.hidden = !next;
  if (next) {
    put(sm1, 'textContent', `Smush 5 into 1 ${next.name}`);
    put(smA, 'textContent', `Smush all ${Math.floor(n / SMUSH) * SMUSH || ''}`.trim());
  }
  sm1.disabled = smA.disabled = n < SMUSH;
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
  const r = rankAt(S.cm), nx = RANKS[r + 1], [big, title, bar, small] = $('rank').children;
  put(big, 'textContent', tall(S.cm));
  put(title, 'textContent', `${RANKS[r][1]}: taller than ${RANKS[r][2]}`);
  bar.firstChild.style.width = nx ? (S.cm - RANKS[r][0]) / (nx[0] - RANKS[r][0]) * 100 + '%' : '100%';
  put(small, 'textContent', nx ? `Next: ${nx[2]}, ${tall(nx[0])}` : 'There is nothing left to be taller than.');
  let teased = false;
  PIECES.forEach((p, i) => {
    const d = pieceEls[i], open = S.cm >= p.need, btn = d.querySelector('button');
    const [h, cost] = d.children;
    d.hidden = !open && teased;                    // show just the next locked one
    if (!open) teased = true;
    cost.hidden = btn.hidden = !open;
    if (!open) { put(d, 'className', 'piece lock'); put(h, 'textContent', `Next piece at ${tall(p.need)}`); return; }
    const ok = canMake(p);
    put(d, 'className', ok ? 'piece ok' : 'piece');
    put(h, 'textContent', p.name);
    priceOf(p).forEach(([it, n], k) => {
      const s = cost.children[k], have = S.inv[it.id] || 0;
      put(s, 'className', have >= n ? 'ok' : '');
      put(s, 'title', S.found[it.id] ? it.name : 'Not found yet');
      put(s.children[1], 'textContent', `${fmt(have)}/${fmt(n)}`);
    });
    btn.disabled = !ok;
    btn.classList.toggle('go', ok);
    put(btn, 'textContent', `Build +${tall(heightOf(p))}`);
  });
}

const bragEls = BRAGS.map(b => {
  const d = document.createElement('div');
  d.innerHTML = `<span></span><span>${b.name}</span><small>${b.how}</small>`;
  $('bragList').append(d);
  return d;
});
function showBrags() {
  const rows = [['Chests popped', fmt(S.popped)], ['Golden ones', fmt(S.goldPopped)], ['Most waiting', `(${fmt(S.maxWait)})`],
    ['Biggest pop', fmt(S.bestHaul)], ['Longest tab', span(S.bestOpen)], ['Items found', `${ITEMS.filter(i => S.found[i.id]).length}/${ITEMS.length}`],
    ['Shinies', `${Object.keys(S.shiny).length} (+${Math.round((glow() - 1) * 100)}% height)`], ['E-peen', tall(S.cm)]];
  $('stats').innerHTML = rows.map(([a, b]) => `<span>${a}</span><b>${b}</b>`).join('');
  BRAGS.forEach((b, i) => {
    put(bragEls[i], 'className', S.brags[b.id] ? 'got' : '');
    put(bragEls[i].children[0], 'textContent', S.brags[b.id] ? '\u2713' : '-');
  });
}

function bragText() {
  const r = RANKS[rankAt(S.cm)];
  return `My Chest Nut e-peen is ${tall(S.cm)}. That's taller than ${r[2]}. ${fmt(S.popped)} chests popped, (${S.maxWait}) at once.`;
}
async function copy(text, btn) {
  const old = btn.dataset.t || (btn.dataset.t = btn.textContent);
  try { await navigator.clipboard.writeText(text); btn.textContent = 'Copied'; } catch { prompt('Copy this:', text); }
  setTimeout(() => { btn.textContent = old; }, 1500);
}
function drawCard() {
  const c = document.createElement('canvas'); c.width = 800; c.height = 450;
  const g = c.getContext('2d'), r = RANKS[rankAt(S.cm)];
  g.imageSmoothingEnabled = false;
  g.fillStyle = '#3d1d14'; g.fillRect(0, 0, 800, 450);
  g.fillStyle = '#f3cd8d'; g.fillRect(560, 0, 240, 450);
  g.fillStyle = '#6d3f22'; g.fillRect(560, 420, 240, 30);
  const top = S.tower.slice(-7);
  top.forEach((id, i) => g.drawImage(segment(id), 599, 420 - (i + 1) * 60, 162, 60));
  const line = (s, x, y, size, col) => { g.font = `${size}px Conker`; g.fillStyle = col; g.fillText(s.toUpperCase(), x, y); };
  g.drawImage(ITEM.gnut.img, 30, 26, 56, 56);
  line('Chest Nut', 100, 68, 36, '#ffeccb');
  line(tall(S.cm), 32, 180, 84, '#ffc63d');
  line(r[1], 32, 232, 36, '#ffeccb');
  line('Taller than', 32, 272, 24, '#d3ae88');
  line(r[2], 32, 300, 24, '#d3ae88');
  line(`${fmt(S.popped)} chests popped`, 32, 356, 24, '#b4cf45');
  line(`(${S.maxWait}) at once`, 32, 384, 24, '#b4cf45');
  line(`Tab open ${span(S.bestOpen)}`, 32, 412, 24, '#b4cf45');
  return c;
}
$('card').onclick = () => drawCard().toBlob(b => {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(b); a.download = 'chest-nut-brag.png'; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 5000);
});
$('copy').onclick = e => copy(bragText(), e.currentTarget);
$('exp').onclick = e => { save(); copy(btoa(JSON.stringify(S)), e.currentTarget); };
$('imp').onclick = () => {
  const t = prompt('Paste a save code. It replaces what you have now.');
  if (!t) return;
  try { S = parse(atob(t.trim())); } catch { toast('That is not a save code', 5); return; }
  S.last = Date.now(); S.openMs = 0;
  restart();
};
$('wipe').onclick = () => { if (confirm('Throw away every item and your whole e-peen?')) { S = fresh(); restart(); } };
function restart() { chain.on = false; haul = newHaul(); $('haul').hidden = true; rebuild(bestMode()); save(); dirty = true; showMute(); tick(); }

function showMute() { $('mute').textContent = S.mute ? 'Sound off' : 'Sound on'; $('mute').setAttribute('aria-pressed', S.mute); }
$('mute').onclick = () => { S.mute = !S.mute; showMute(); save(); if (!S.mute) note(440, 880, 0.1, 0.25); };

let shownWait = -1, drawnAt = 0;
function showUI(now) {
  if (S.wait !== shownWait) {
    shownWait = S.wait;
    $('num').textContent = `(${S.wait})`;
    $('numText').textContent = S.wait === 1 ? 'chest waiting' : S.wait ? 'chests waiting' : 'All popped. Go browse.';
    $('pop1').disabled = $('popAll').disabled = !S.wait;
    showTab();
  }
  const label = chain.on ? 'Stop' : 'Pop them all';
  put($('popAll'), 'textContent', label);
  if (dirty && now - drawnAt > 120) {
    dirty = false; drawnAt = now;
    if (tab === 'stash') showStash(); else if (tab === 'peen') showPeen(); else showBrags();
    const peen = document.querySelector('[data-tab=peen]');
    peen.classList.toggle('new', tab !== 'peen' && PIECES.some(canMake));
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
  load();
  $('logo').src = ITEM.mold.url;
  showMute();
  tick();
  save();
  if (missed >= 1) banner(`You closed the tab for ${span(missed * CHEST_MS)}.<br>That's ${fmt(missed)} chest${missed > 1 ? 's' : ''} you didn't get.`, 9000);
  else if (!saveOk) banner('This browser won\'t let the game save. Closing the tab loses everything.', 12000);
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
fontReady.then(start);
