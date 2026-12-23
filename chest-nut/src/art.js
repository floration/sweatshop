// Every picture is rendered by tools/render.py (3D models in Blender, dithered onto
// tools/palette.txt) into art/. The build embeds them here by file name.
const PALETTE = /*PALETTE*/[];
const FILES = /*ART*/{};
const RGB = PALETTE.map(c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)));

function blank(w, h) { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; }
const pics = {};
const url = name => 'data:image/png;base64,' + FILES[name];
for (const name in FILES) if (!name.startsWith('l_')) { pics[name] = new Image(); pics[name].src = url(name); }
const artReady = Promise.all(Object.values(pics).map(p => p.decode()));   // nothing is drawn before this. l_ is only for the dev panel (picks.js), the game doesn't wait for it
const pic = name => {
  if (!pics[name] && name.startsWith('l_') && FILES[name]) { const p = pics[name] = new Image(); p.onload = () => { bagDirty = dirty = true; }; p.src = url(name); }     // pulled out of the dev panel: drawn once it is there
  if (!pics[name]) throw new Error('no art called ' + name);
  return pics[name];
};
for (const name of ['frame', 'rim', 'rimhot', 'rimoff', 'rope', 't_slab', 't_plate', 't_plateoff', 't_ember', 't_cell40', 't_bag16', 't_bag20', 'crest', 'gargoyle', 'gargsmall', 'skull', 'skullfull', 'vial', 'vialfull'])
  document.documentElement.style.setProperty('--' + name, `url(${url(name)})`);

function nearest(r, g, b) {
  let best = 0, low = 1e9;
  RGB.forEach((p, i) => { const d = 2 * (p[0] - r) ** 2 + 4 * (p[1] - g) ** 2 + 3 * (p[2] - b) ** 2; if (d < low) { low = d; best = i; } });
  return best;
}
const bits32 = i => (0xff000000 | RGB[i][2] << 16 | RGB[i][1] << 8 | RGB[i][0]) >>> 0;
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
function trim(src) {
  const c = blank(src.width, src.height), g = c.getContext('2d');
  g.drawImage(src, 0, 0);
  const d = g.getImageData(0, 0, c.width, c.height).data;
  let a = 999, b = 999, x1 = 0, y1 = 0;
  for (let y = 0; y < c.height; y++) for (let x = 0; x < c.width; x++) if (d[(y * c.width + x) * 4 + 3]) { a = Math.min(a, x); b = Math.min(b, y); x1 = Math.max(x1, x); y1 = Math.max(y1, y); }
  const out = blank(x1 - a + 1, y1 - b + 1);
  out.getContext('2d').drawImage(src, -a, -b);
  return out;
}
function tile(g, src, x, y, w, h) {
  g.save(); g.beginPath(); g.rect(x, y, w, h); g.clip();
  for (let v = y; v < y + h; v += src.height) for (let u = x; u < x + w; u += src.width) g.drawImage(src, u, v);
  g.restore();
}
// A frame around a box: s is its thickness, the pieces between the corners repeat.
function border(g, src, x, y, w, h, s) {
  const m = src.width - s * 2;
  g.save(); g.beginPath(); g.rect(x, y, w, h); g.clip();
  for (let u = s; u < w - s; u += m) { const n = Math.min(m, w - s - u); g.drawImage(src, s, 0, n, s, x + u, y, n, s); g.drawImage(src, s, s + m, n, s, x + u, y + h - s, n, s); }
  for (let v = s; v < h - s; v += m) { const n = Math.min(m, h - s - v); g.drawImage(src, 0, s, s, n, x, y + v, s, n); g.drawImage(src, s + m, s, s, n, x + w - s, y + v, s, n); }
  for (const [a, u] of [[0, 0], [s + m, w - s]]) for (const [b, v] of [[0, 0], [s + m, h - s]]) g.drawImage(src, a, b, s, s, x + u, y + v, s, s);
  g.restore();
}

// The page behind the character: drawn in one piece at the size of its panel, so its burnt edge never repeats and has no joins.
// The fire ate rounded bites out of it from all sides. From the hole inward: a thin black crust, dark brown, then a scorch that
// fades out, wide in some places and narrow in others. The clean middle of art/t_page.png is the paper itself.
const CHAR = ['#000000', '#161314', '#161314', '#2b2223', '#382a21', '#453624', '#5a402f', '#6f4b2b', '#7c573c', '#8b6d4c'].map(c => bits32(PALETTE.indexOf(c)));
const hash2 = (x, y) => { let h = Math.imul(x, 374761393) + Math.imul(y, 668265263) | 0; h = Math.imul(h ^ h >>> 13, 1274126177); return ((h ^ h >>> 16) >>> 0) / 4294967296; };
function lumps(x, y, s) {          // smooth noise, 0 to 1, one lump is s pixels
  x /= s; y /= s;
  const i = Math.floor(x), j = Math.floor(y), u = x - i, v = y - j, a = u * u * (3 - 2 * u), b = v * v * (3 - 2 * v);
  return (hash2(i, j) * (1 - a) + hash2(i + 1, j) * a) * (1 - b) + (hash2(i, j + 1) * (1 - a) + hash2(i + 1, j + 1) * a) * b;
}
function drawPage(c, w, h) {
  c.width = w; c.height = h;
  const g = c.getContext('2d'), t = pic('t_page'), m = t.width - 64, bites = [];
  for (let y = 0; y < h; y += m) for (let x = 0; x < w; x += m) g.drawImage(t, 32, 32, m, m, x, y, m, m);
  let k = 0; const r01 = () => hash2(++k, 77);
  for (const [len, put] of [[w, p => [p, 0, 0, -1]], [h, p => [w, p, 1, 0]], [w, p => [p, h, 0, 1]], [h, p => [0, p, -1, 0]]])
    for (let p = r01() * 20; p < len; p += 13 + r01() * 34) {
      const [x, y, ox, oy] = put(p), r = 9 + r01() ** 2 * 34, deep = 2 + r01() ** 2.5 * (ox ? 7 : 12);      // less at the sides, the writing starts close to them
      bites.push([x + ox * (r - deep), y + oy * (r - deep), r]);
    }
  for (const [x, y] of [[0, 0], [w, 0], [w, h], [0, h]]) bites.push([x, y, 11 + r01() * 9]);
  const img = g.getImageData(0, 0, w, h), px = new Uint32Array(img.data.buffer), rim = 46;
  const near = [];          // bites sorted into strips, so a pixel only looks at those around it
  for (const b of bites) for (let q = Math.floor((b[1] - b[2] - rim) / 32); q <= Math.floor((b[1] + b[2] + rim) / 32); q++) (near[q + 9] ||= []).push(b);
  for (let y = 0; y < h; y++) {
    const row = near[(y >> 5) + 9] || [], ey = Math.min(y, h - 1 - y);
    for (let x = 0; x < w; x++) {
      if (ey > rim && x === rim) x = Math.max(x, w - rim);
      let e = Math.min(x, w - 1 - x, ey) - 1;
      for (const [bx, by, r] of row) { const dx = x - bx, dy = y - by, far = r + e; if (far > 0 && dx * dx + dy * dy < far * far) e = Math.sqrt(dx * dx + dy * dy) - r; }
      e += (lumps(x, y, 9) - 0.5) * 3 + (lumps(x, y, 3) - 0.5) * 2;
      const i = y * w + x;
      if (e < 0) { px[i] = 0; continue; }
      const crust = 1.5 + lumps(x + 500, y, 15) * 3, wide = 7 + lumps(x, y + 900, 38) ** 2 * (13 + 17 * Math.max(0, 1 - ey / 70)), s =(e - crust) / wide;
      const at = s < 0 ? (e < 1 ? 0 : 1) : 2 + Math.sqrt(s) * (CHAR.length - 2) + (BAYER[(y & 3) * 4 + (x & 3)] / 16 - 0.5) * 1.3 + (lumps(x, y, 5) - 0.5) * 1.2;
      if (at < CHAR.length) px[i] = CHAR[Math.max(0, Math.floor(at))];
    }
  }
  g.putImageData(img, 0, 0);
}
function layPage() {               // follows the panel's size
  const c = document.getElementById('sheetPaper');
  new ResizeObserver(() => { const w = c.clientWidth, h = c.clientHeight; if (w && h && (w !== c.width || h !== c.height)) drawPage(c, w, h); }).observe(c);
}

// Chests: every art/chest<look>.png, with a smaller one for narrow screens. Looks 0 to 3 are plain wood, 4 is the
// golden one, the rest have names (tools/chests_more.py). They only look different, what drops is the same.
const GOLDEN = '4', CHEST_LOOKS = Object.keys(FILES).filter(k => /^chest(\d|_[a-z]+)$/.test(k)).map(k => k.slice(5)).sort();
const chestName = look => ['Oak', 'Ash', 'Moss', 'Blue', 'Golden'][look] || look[1].toUpperCase() + look.slice(2);
const chestOff = new Set();      // looks kept out of the tower, see the Chests tab (racks.js)
const chestBits = {};
function bitsOf(look, kind = 'chest') {          // what flies off when one pops: colors from all over its picture, minus the darkest
  if (!chestBits[kind + look]) {
    const p = pic(kind + look), c = blank(p.width, p.height), g = c.getContext('2d'); g.drawImage(p, 0, 0);
    const d = g.getImageData(0, 0, c.width, c.height).data, all = [];
    for (let i = 0; i < d.length; i += 4 * 37) if (d[i + 3] && d[i] + d[i + 1] + d[i + 2] > 150) all.push('#' + [d[i], d[i + 1], d[i + 2]].map(v => v.toString(16).padStart(2, '0')).join(''));
    chestBits[kind + look] = all;
  }
  return chestBits[kind + look];
}
// Monsters: art/mob_<name>.png, and wee_<name> for windows with less room (tools/mobs.py). They stand in the left column.
const MOB_LOOKS = Object.keys(FILES).filter(k => k.startsWith('mob_')).map(k => k.slice(3)).sort(), mobOff = new Set(), MOBS_ON = { on: true };      // both set in the Monsters tab (racks.js)
const BOSS = '_colossus', BOSS_HITS = 12;      // tools/boss.py. Takes that many hits, after half of them its picture is mobhurt_colossus. When it comes is up to fillDen
// The categories, for the Monsters tab and for a fair mix. A new picture that isn't listed here ends up in Others.
const MOB_KINDS = Object.entries({
  Skeletons: 'skeleton bruiser pikeman legionary halberdier crossbowman archer bannerman assassin samurai berserker executioner corsair gladiator crusader headless wizard pyromancer cryomancer necromancer king',
  Undead: 'ghoul lich mummy wraith',
  Beasts: 'hellhound rat spider werewolf worm',
  Insects: 'mantis stag scarab moth wasp fly locust centipede roach termite caterpillar mosquito cicada phasmid dragonfly ladybug firefly antlion corpsebug cordyceps',
  Plants: 'flytrap pitcher rafflesia mandrake cactus sunflower briar rose belladonna ivy maize sundew lotus snapdragon bloodroot thistle agave fern dandelion arum',
  Brutes: 'butcher golem minotaur troll',
  Horrors: 'angler beholder demon slime',
  Forest: 'mushroom treant',
  Bosses: 'colossus',
}).map(([name, list]) => ({ name, looks: list.split(' ').map(n => '_' + n).filter(l => MOB_LOOKS.includes(l)) }));
{ const rest = MOB_LOOKS.filter(l => !MOB_KINDS.some(k => k.looks.includes(l))); if (rest.length) MOB_KINDS.push({ name: 'Others', looks: rest }); }
const kindOfMob = l => MOB_KINDS.find(k => k.looks.includes(l));
// First a category, then one of it, so a big category doesn't crowd out the rest.
function newMob(near) {
  const all = MOB_LOOKS.filter(l => !mobOff.has(l)), on = all.length > 1 ? all.filter(l => l !== BOSS) : all, free = on.filter(l => !near.includes(l)), from = free.length ? free : on.length > 1 ? on.filter(l => l !== near[near.length - 1]) : on.length ? on : MOB_LOOKS;
  const kinds = MOB_KINDS.map(k => k.looks.filter(l => from.includes(l))).filter(k => k.length), kind = kinds[Math.floor(Math.random() * kinds.length)];
  return kind[Math.floor(Math.random() * kind.length)];
}
// Any look that is switched on, but not one of the last few in the stack again.
function newLook(near) {
  const on = CHEST_LOOKS.filter(l => l !== GOLDEN && !chestOff.has(l)), free = on.filter(l => !near.includes(l)), from = free.length ? free : on.length ? on : ['0'];
  return from[Math.floor(Math.random() * from.length)];
}
