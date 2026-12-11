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
const ctxObj = {
  window, document, console, Math, JSON, Date, Map, Set, Array, Object, String, Number, Float32Array, Int8Array, Uint8Array, Int32Array, RegExp,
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
  console.log(`[${label}] ended at ${(s.t / 60).toFixed(2)} min, mode=${s.mode}, level=${s.level}, kills=${s.kills}, maxEnemies=${maxEnemies}, bosses=${s.bossCount}`);
}
const t0 = Date.now();
run(40 * 60, true, 'god 40min');
for (let i = 0; i < 3; i++) run(30 * 60, false, 'mortal ' + (i + 1));
console.log('smoke ok in ' + ((Date.now() - t0) / 1000).toFixed(1) + 's');
