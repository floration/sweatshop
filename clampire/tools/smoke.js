// Headless smoke test: runs the game script from index.html with a stubbed DOM/canvas
// and simulates long runs with a bot that moves, builds, upgrades and picks level-ups.
'use strict';
const fs = require('fs'), path = require('path'), vm = require('vm');
const html = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8');
const m = /<script>([\s\S]*)<\/script>/.exec(html);
if (!m) { console.error('no script'); process.exit(1); }

function makeStub() {
  const fn = function () {};
  const p = new Proxy(fn, {
    get(t, k) {
      if (k === Symbol.toPrimitive) return () => 0;
      if (k === 'length') return 0;
      if (k === Symbol.iterator) return undefined;
      if (k === 'then') return undefined;
      if (!(k in t)) t[k] = makeStub();
      return t[k];
    },
    set(t, k, v) { t[k] = v; return true; },
    apply() { return makeStub(); },
    construct() { return makeStub(); },
  });
  return p;
}
const els = {};
const document = {
  getElementById(id) { return els[id] || (els[id] = makeStub()); },
  createElement() { return makeStub(); },
  addEventListener() {},
};
let rafCb = null;
const store = {};
const window = {
  innerWidth: 1280, innerHeight: 720, devicePixelRatio: 1,
  addEventListener() {},
};
const fakePad = { connected: false, axes: [0, 0], buttons: Array.from({ length: 16 }, () => ({ pressed: false })) };
const navigator = { getGamepads: () => [fakePad.connected ? fakePad : null], maxTouchPoints: 0 };
const ctxObj = {
  window, document, navigator, console, Math, JSON, Date, Map, Set, Array, Object, String, Number, Float32Array, Int8Array, Uint8Array, Int32Array, RegExp,
  performance: { now: () => Date.now() },
  requestAnimationFrame(cb) { rafCb = cb; },
  setTimeout() {}, setInterval() {},
  localStorage: { getItem: k => (k in store ? store[k] : null), setItem: (k, v) => { store[k] = String(v); } },
};
vm.createContext(ctxObj);
vm.runInContext(m[1], ctxObj, { filename: 'index.html' });
const G = window.CLAMPIRE;
if (!G) { console.error('no CLAMPIRE hook'); process.exit(1); }

function run(seconds, god, label) {
  G.start();
  const S = () => G.S;
  if (god) S().god = true;
  const dt = 1 / 30;
  let t = 0, frames = 0, maxEnemies = 0, lastPrint = 0;
  const dirs = ['KeyW', 'KeyA', 'KeyS', 'KeyD'];
  while (t < seconds) {
    const s = S();
    if (s.mode === 'over') break;
    if (s.mode === 'levelup') { if (Math.random() < 0.1 && s.rerolls > 0) G.reroll(); G.choose(Math.floor(Math.random() * s.choices.length)); continue; }
    if (frames % 3 === 0) {
      // kiting bot: flee from nearby enemies, orbit a bit
      let fx = 0, fy = 0; const p = s.player;
      for (const e of s.enemies) { const dx = p.x - e.x, dy = p.y - e.y, d2 = dx * dx + dy * dy; if (d2 < 85 * 85) { const w = (e.boss ? 6 : 1) / Math.max(400, d2); fx += dx * w; fy += dy * w; } }
      // drift toward the crowd's edge to keep feeding
      const ne = s.enemies.length ? s.enemies.reduce((b, e) => ((e.x - p.x) ** 2 + (e.y - p.y) ** 2 < (b.x - p.x) ** 2 + (b.y - p.y) ** 2 ? e : b)) : null;
      if (ne) { const dx = ne.x - p.x, dy = ne.y - p.y, d = Math.hypot(dx, dy) || 1; if (d > 70) { fx += dx / d * 0.004; fy += dy / d * 0.004; } }
      // steer around rocks: push away from rock tiles within ~2 tiles
      const pgx = Math.floor(p.x / 32), pgy = Math.floor(p.y / 32);
      for (let ox = -2; ox <= 2; ox++) for (let oy = -2; oy <= 2; oy++) if (G.isRock(pgx + ox, pgy + oy)) {
        const dx = p.x - ((pgx + ox) * 32 + 16), dy = p.y - ((pgy + oy) * 32 + 16), d2 = dx * dx + dy * dy; fx += dx / Math.max(300, d2) * 0.6; fy += dy / Math.max(300, d2) * 0.6; }
      for (const k of dirs) G.keys[k] = false;
      const l = Math.hypot(fx, fy);
      if (l > 1e-5) { fx /= l; fy /= l; if (fx > 0.38) G.keys.KeyD = true; if (fx < -0.38) G.keys.KeyA = true; if (fy > 0.38) G.keys.KeyS = true; if (fy < -0.38) G.keys.KeyW = true; }
    }
    if (frames % 97 === 0) G.tryDash();
    if (frames % 20 === 0) {
      const types = ['wall', 'turret', 'spikes', 'anemone', 'mortar', 'coil', 'polyp', 'altar'].filter(x => s.unlocked[x]);
      const ty = types[Math.floor(Math.random() * types.length)];
      const gx = Math.floor(s.player.x / 32) + Math.floor(Math.random() * 14 - 7), gy = Math.floor(s.player.y / 32) + Math.floor(Math.random() * 14 - 7);
      G.placeStruct(ty, gx, gy);
      if (s.structList.length && Math.random() < 0.3) G.upgradeStruct(s.structList[Math.floor(Math.random() * s.structList.length)]);
      if (s.structList.length > 120) G.sellStruct(s.structList[0]);
    }
    G.mouse.sx = 640 + Math.random() * 200 - 100; G.mouse.sy = 360 + Math.random() * 200 - 100;
    if (frames % 45 === 0) { G.mouse.clicked = true; }
    G.update(dt);
    if (frames % 15 === 0) G.render();
    for (const e of s.enemies) if (!isFinite(e.x) || !isFinite(e.y) || !isFinite(e.hp)) throw new Error('non-finite enemy ' + e.type);
    if (!isFinite(s.player.x) || !isFinite(s.player.hp)) throw new Error('non-finite player');
    maxEnemies = Math.max(maxEnemies, s.enemies.length);
    t += dt; frames++;
    if (t - lastPrint >= 300) { lastPrint = t; console.log(`  [${label}] t=${(t / 60).toFixed(1)}m lv=${s.level} kills=${s.kills} enemies=${s.enemies.length} structs=${s.structList.length} nacre=${s.nacre} hp=${s.player.hp.toFixed(0)} weapons=${s.weapons.map(w => w.id + w.lvl + (w.evo ? '*' : '')).join(',')} boss=${s.boss ? s.boss.boss : '-'}`); }
  }
  const s = S();
  if (s.mode === 'over') assert(document.getElementById('overDmg').innerHTML.length > 0, 'damage table rendered');
  console.log(`[${label}] ended at ${(s.t / 60).toFixed(2)} min, mode=${s.mode}, level=${s.level}, kills=${s.kills}, maxEnemies=${maxEnemies}, bosses=${s.bossKills}/${s.bossCount}, zone=${s.zone}, relics=${Object.keys(s.relics).join('+') || '-'}, maxFrenzy=${Math.floor(s.maxFrenzy)}, killer=${s.mode === 'over' ? s.lastHit : '-'}, ichor=+${s.ichorGained || 0}, weapons=${s.weapons.map(w => w.id + w.lvl + (w.evo ? '*' : '')).join(',')}`);
  return s;
}
function assert(c, m) { if (!c) { console.error('ASSERT FAILED: ' + m); process.exit(1); } }
function touchTest() {
  G.resizeTo(390, 844); // phone portrait
  G.start();
  const s = G.S, ev = (id, x, y) => ({ changedTouches: [{ identifier: id, clientX: x, clientY: y }] });
  G.update(1 / 60); G.render();
  // joystick drag to the right
  const x0 = s.player.x;
  G.tStart(ev(1, 100, 500)); G.tMove(ev(1, 130, 500)); G.tMove(ev(1, 160, 500));
  assert(G.stick.active, 'stick should be active after drag');
  for (let i = 0; i < 30; i++) G.update(1 / 60);
  assert(s.player.x > x0 + 40, 'player should move right with joystick (moved ' + (s.player.x - x0).toFixed(1) + ')');
  G.tEnd(ev(1, 160, 500));
  assert(!G.stick.active, 'stick released');
  assert(s.structList.length === 0, 'drag must not build');
  // tap to build a wall
  s.buildSel = 0; G.render();
  const sx = 195 + 64 * 0.55, sy = 422;
  G.tStart(ev(2, sx, sy)); G.tEnd(ev(2, sx, sy)); G.update(1 / 60);
  assert(s.structList.length === 1, 'tap should build a wall, got ' + s.structList.length);
  // tap the wall to inspect it
  s.buildSel = -1;
  G.tStart(ev(3, sx, sy)); G.tEnd(ev(3, sx, sy)); G.update(1 / 60); G.render();
  assert(s.inspect === s.structList[0], 'tap on structure should inspect it');
  // multitouch: stick + tap with second finger
  G.tStart(ev(4, 80, 600)); G.tMove(ev(4, 80, 650));
  G.tStart(ev(5, sx, sy)); G.tEnd(ev(5, sx, sy)); G.update(1 / 60);
  assert(G.stick.active, 'stick survives a second-finger tap');
  G.tEnd(ev(4, 80, 650));
  for (let i = 0; i < 600; i++) { G.update(1 / 30); if (s.mode === 'levelup') G.choose(0); if (i % 10 === 0) G.render(); }
  console.log('[touch] ok: joystick, tap-build, inspect, multitouch, 20s portrait run');
  G.resizeTo(1280, 720);
}
function padTest() {
  G.start(); const s = G.S;
  fakePad.connected = true; const btn = (i, v) => { fakePad.buttons[i].pressed = v; };
  fakePad.axes = [1, 0]; const x0 = s.player.x;
  for (let i = 0; i < 30; i++) G.update(1 / 60);
  assert(s.player.x > x0 + 50, 'gamepad stick moves player');
  fakePad.axes = [0, 0]; G.update(1 / 60);
  btn(5, true); G.update(1 / 60); btn(5, false); G.update(1 / 60);
  assert(s.buildSel >= 0, 'RB selects a blueprint');
  s.buildSel = 0; btn(2, true); G.update(1 / 60); btn(2, false); G.update(1 / 60);
  assert(s.structList.length === 1, 'X builds ahead (' + s.structList.length + ')');
  btn(3, true); G.update(1 / 60); btn(3, false); G.update(1 / 60);
  assert(s.structList.length === 0, 'Y sells ahead');
  s.pendingLevels = 1; G.update(1 / 60); assert(s.mode === 'levelup', 'levelup opened');
  btn(15, true); G.update(1 / 60); btn(15, false); btn(0, true); G.update(1 / 60); btn(0, false); G.update(1 / 60);
  assert(s.mode === 'play', 'A picks a card');
  fakePad.connected = false;
  console.log('[pad] ok: move, blueprint, build, sell, level-up pick');
}
const t0 = Date.now();
touchTest();
padTest();
// meta: shrine + character unlocks
const M = G.META;
M.ichor = 5000;
assert(G.buyShrine('hp') && M.up.hp === 1, 'shrine purchase');
assert(G.buyChar('harpo') && M.chars.harpo, 'char unlock');
G.renderChars(); G.renderShrine(); G.showTitle();
for (const c of ['nautila', 'urchula', 'leech', 'sepia']) G.buyChar(c);
M.up = {}; M.ichor = 0;
// terrain sanity: rocks exist but not at spawn
let rocks = 0; for (let x = -100; x < 100; x++) for (let y = -100; y < 100; y++) if (G.isRock(x, y)) rocks++;
assert(!G.isRock(0, 0) && rocks > 400, 'rocks present (' + rocks + ' in 200x200 tiles)');
console.log('[meta] ok, rocks=' + rocks + '/40000 tiles');
M.sel = 'clampire';
const god = run(40 * 60, true, 'god 40min');
assert(god.zone >= 7 && god.bossKills >= 1, 'god run reached deep zones and killed a boss');
const nf = Object.keys(M.feats).length;
assert(nf >= 8, 'feats unlocked during god run: ' + nf);
console.log('[feats] ' + nf + ' unlocked: ' + Object.keys(M.feats).join(','));
for (const c of ['clampire', 'nautila', 'urchula', 'leech', 'sepia', 'harpo']) { M.sel = c; run(30 * 60, false, 'mortal ' + c); }
M.pacts = { swarm: true, iron: true, fangs: true, haste: true, famine: true, titans: true }; M.sel = 'nautila';
run(30 * 60, false, 'all pacts'); M.pacts = {};
console.log('ichor banked: ' + M.ichor);
console.log('smoke ok in ' + ((Date.now() - t0) / 1000).toFixed(1) + 's');
