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
for (const name of ['frame', 'rim', 'rimhot', 'rimoff', 'rope', 't_slab', 't_plate', 't_plateoff', 't_ember', 't_cell40', 't_bag16', 't_bag20', 't_page', 'crest', 'gargoyle', 'gargsmall', 'skull', 'skullfull', 'vial', 'vialfull'])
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

// Chests: every art/chest<look>.png, with a smaller one for narrow screens. Looks 0 to 3 are plain wood, 4 is the
// golden one, the rest have names (tools/chests_more.py). They only look different, what drops is the same.
const GOLDEN = '4', CHEST_LOOKS = Object.keys(FILES).filter(k => /^chest(\d|_[a-z]+)$/.test(k)).map(k => k.slice(5)).sort();
const chestName = look => ['Oak', 'Ash', 'Moss', 'Blue', 'Golden'][look] || look[1].toUpperCase() + look.slice(2);
const chestOff = new Set();      // looks kept out of the tower, see the Chests tab (racks.js)
const chestBits = {};
function bitsOf(look, kind = 'chest') {          // what flies off when one pops: colors from all over its picture, minus the darkest
  if (!chestBits[look]) {
    const p = pic(kind + look), c = blank(p.width, p.height), g = c.getContext('2d'); g.drawImage(p, 0, 0);
    const d = g.getImageData(0, 0, c.width, c.height).data, all = [];
    for (let i = 0; i < d.length; i += 4 * 37) if (d[i + 3] && d[i] + d[i + 1] + d[i + 2] > 150) all.push('#' + [d[i], d[i + 1], d[i + 2]].map(v => v.toString(16).padStart(2, '0')).join(''));
    chestBits[look] = all;
  }
  return chestBits[look];
}
// Monsters: art/mob_<name>.png, and wee_<name> for windows with less room (tools/mobs.py). They stand in the left column.
const MOB_LOOKS = Object.keys(FILES).filter(k => k.startsWith('mob_')).map(k => k.slice(3)).sort(), mobOff = new Set(), MOBS_ON = { on: true };      // both set in the Monsters tab (racks.js)
function newMob(near) {
  const on = MOB_LOOKS.filter(l => !mobOff.has(l)), free = on.filter(l => !near.includes(l)), from = free.length ? free : on.length > 1 ? on.filter(l => l !== near[near.length - 1]) : on.length ? on : MOB_LOOKS;
  return from[Math.floor(Math.random() * from.length)];
}
// Any look that is switched on, but not one of the last few in the stack again.
function newLook(near) {
  const on = CHEST_LOOKS.filter(l => l !== GOLDEN && !chestOff.has(l)), free = on.filter(l => !near.includes(l)), from = free.length ? free : on.length ? on : ['0'];
  return from[Math.floor(Math.random() * from.length)];
}
