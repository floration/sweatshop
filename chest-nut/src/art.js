// Every picture is rendered by tools/render.py (3D models in Blender, dithered onto
// tools/palette.txt) into art/. The build embeds them here by file name.
const PALETTE = /*PALETTE*/[];
const FILES = /*ART*/{};
const RGB = PALETTE.map(c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)));

function blank(w, h) { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; }
const pics = {};
const url = name => 'data:image/png;base64,' + FILES[name];
for (const name in FILES) if (!/^[lx]_/.test(name)) { pics[name] = new Image(); pics[name].src = url(name); }
const artReady = Promise.all(Object.values(pics).map(p => p.decode()));   // nothing is drawn before this. l_ is only for the dev panel (picks.js), the game doesn't wait for it
const pic = name => {
  if (!pics[name] && name.startsWith('l_') && FILES[name]) { const p = pics[name] = new Image(); p.onload = () => { bagDirty = dirty = true; }; p.src = url(name); }     // pulled out of the dev panel: drawn once it is there
  if (!pics[name]) throw new Error('no art called ' + name);
  return pics[name];
};
// The whole layout is made in units, for a window of 1280 x 720 of them, and shown U css pixels a unit (fit() in game.js picks
// it so that everything fits). R is how many pixels of art go into a unit: 1, or 1.5 with the bigger set of pictures. K is how
// many pixels of the screen every pixel of art gets; whole numbers of those stay sharp. 720p is R 1 K 1, 1080p R 1.5 K 1,
// 1440p R 1 K 2, 4K R 1.5 K 2. The two canvases of the ground count in pixels of art, all the rest of the page in units.
let U = 1, R = 1, K = 1;
const rect = el => { const r = el.getBoundingClientRect(); return new DOMRect(r.x / U, r.y / U, r.width / U, r.height / U); };      // in units, like ex and ey
const ex = e => e.clientX / U, ey = e => e.clientY / U;
function dressPage() {             // the pictures in style.css. x_<name> is the same thing one and a half times as big
  const set = (name, v) => document.documentElement.style.setProperty('--' + name, v), big = R > 1;
  for (const name of ['frame', 'rim', 'rimhot', 'rimoff', 'wee', 'weehot', 'weeoff', 'rope', 'slot', 'slim', 'slimhot', 'board']) set(name, `url(${url((big ? 'x_' : '') + name)})`);
  for (const name of ['t_slab', 't_board', 't_plate', 't_plateoff', 't_ember', 'crest', 'skull', 'skullfull', 'node', 'nodeoff', 'nodehome', 'nodehere', 'nodeway', 'nodewaynext', 'nodewayoff'])
    set(name, big ? `image-set(url("${url(FILES['x_' + name] ? 'x_' + name : name)}") 1.5x)` : `url(${url(name)})`);
  set('t_bag', `url(${url(big ? 't_bag20' : 't_bag13')})`);
  set('n', R); set('sn', big ? 8 : 5); set('sb', big ? '5.334px' : '5px'); set('iz', 1 / R);
}
document.documentElement.style.setProperty('--t_cell40', `url(${url('t_cell40')})`);
// A picture in another size, with its edges and colors put back on the grid and the palette.
const snapped = new Map();
function snap(r, g, b) { const k = (r >> 2) << 12 | (g >> 2) << 6 | b >> 2; let v = snapped.get(k); if (v === undefined) snapped.set(k, v = bits32(nearest(r, g, b))); return v; }
function resized(im, by) {
  const w = Math.round(im.width * by), h = Math.round(im.height * by), c = blank(w, h), g = c.getContext('2d', { willReadFrequently: true });
  g.imageSmoothingQuality = 'high'; g.drawImage(im, 0, 0, w, h);
  const d = g.getImageData(0, 0, w, h), p = d.data, px = new Uint32Array(p.buffer);
  for (let i = 0; i < px.length; i++) px[i] = p[i * 4 + 3] < 128 ? 0 : snap(p[i * 4], p[i * 4 + 1], p[i * 4 + 2]);
  g.putImageData(d, 0, 0);
  return c;
}
// Items in the bag, on the ground and in messages: 32 pixels a cell with the bigger set of art, 24 with the small one.
const smaller = {};
function fitArt(name) {
  const im = pic(name);
  if (R > 1 || !im.complete || !im.naturalWidth) return { img: im, url: url(name) };
  return smaller[name] ||= (c => ({ img: c, url: c.toDataURL() }))(resized(im, 0.75));
}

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
function fitPage(c) { const w = Math.round(c.clientWidth * R), h = Math.round(c.clientHeight * R); if (w && h && (w !== c.width || h !== c.height)) drawPage(c, w, h); }
function layPage() {               // follows the panel's size
  const c = document.getElementById('sheetPaper');
  new ResizeObserver(() => fitPage(c)).observe(c);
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
// Only what the zone has (world.js). If all of that is switched off, anything that isn't. Where there are few of them they come back sooner.
function newMob(near) {
  const here = hereOf(ZONE.now.mobs, mobOff), all = here.length ? here : hereOf(MOB_LOOKS, mobOff), on = all.length > 1 ? all.filter(l => l !== BOSS) : all;
  near = near.slice(-Math.max(1, Math.ceil(on.length * 0.6)));
  const free = on.filter(l => !near.includes(l)), from = free.length ? free : on.length > 1 ? on.filter(l => l !== near[near.length - 1]) : on.length ? on : MOB_LOOKS;
  const kinds = MOB_KINDS.map(k => k.looks.filter(l => from.includes(l))).filter(k => k.length), kind = kinds[Math.floor(Math.random() * kinds.length)];
  return kind[Math.floor(Math.random() * kind.length)];
}
// Maps: the ground (tools/maps.py), what stands around on it (tools/scenery.py, scenery2.py), fog drifting over it (drawFog in game.js) and the light, red green blue: brighter where the ground is dark, so all maps are about as bright as the dungeon. The Maps tab picks (maps.js).
// A prop: name of its picture without p_ and the map's own prefix, how often, solid (loot lands beside it and it keeps to the sides).
// Where the part that stands on the ground is much narrower than the picture, like under a tree: how wide that is (1 = all of it) and where its middle is (.5 = the middle).
const MAPS = [
  { id: 'dungeon', name: 'Dungeon', floor: 't_floor', light: [1.06, 0.98, 0.9], props: [['crates', 3, 1], ['crate', 3, 1], ['smash', 2, 1], ['barrels', 2, 1], ['barrel', 2, 1], ['rocks', 3, 1], ['pillar', 1, 1], ['rock', 3, 1], ['dirt', 4, 0], ['dirt2', 4, 0], ['bones', 2, 0], ['stones', 5, 0]] },
  { id: 'snow', name: 'Snow field', light: [0.95, 0.99, 1.05], props: [['pine', 3, 1, 0.75], ['pines', 3, 1], ['dead', 2, 1, 0.66, 0.52], ['rocks', 3, 1], ['ice', 2, 1], ['grave', 1, 1], ['cairn', 1, 1], ['fence', 2, 1], ['drift', 3, 0], ['grass', 5, 0], ['ribs', 1, 0]] },
  { id: 'forest', name: 'Forest', light: [1.6, 1.55, 1.42], props: [['oak', 9, 1, 0.45, 0.51], ['tree', 9, 1, 0.5], ['dead', 1, 1, 0.6, 0.6], ['stump', 2, 1], ['log', 2, 1], ['shrooms', 2, 1], ['bush', 3, 1], ['rocks', 2, 1], ['totem', 1, 1], ['fern', 5, 0], ['litter', 3, 0]] },
  { id: 'jungle', name: 'Jungle', light: [1.52, 1.5, 1.36], props: [['tree', 6, 1, 0.68, 0.48], ['palm', 6,1, 0.28, 0.2], ['banana', 3, 1, 0.5], ['bamboo', 2, 1, 0.75], ['idol', 1, 1], ['column', 2, 1], ['altar', 1, 1], ['flower', 2, 1], ['fern', 5, 0], ['leaves', 4, 0], ['slab', 2, 0]] },
  { id: 'swamp', name: 'Swamp', light: [1.42, 1.46, 1.34], props: [['cypress', 6,1, 0.7, 0.46], ['dead', 3, 1, 0.9, 0.46], ['reeds', 4, 1], ['boat', 1, 1], ['lantern', 1, 1, 0.95, 0.48], ['planks', 2, 1], ['shrooms', 2, 1], ['stake', 1, 1], ['log', 2, 1], ['lilies', 3, 0], ['grass', 5, 0]] },
  { id: 'lava', name: 'Lava dungeon', light: [1.3, 1.15, 1.04], props: [['basalt', 3, 1], ['pool', 2, 1], ['vent', 2, 1], ['glass', 2, 1], ['rock', 2, 1], ['pillar', 2, 1], ['brazier', 1, 1, 0.8], ['demon', 1, 1, 0.88, 0.55], ['ash', 3, 0], ['stones', 5, 0], ['bones', 2, 0]] },
  { id: 'desert', name: 'Desert', light: [1.06, 0.99, 0.88], props: [['cactus', 3, 1, 0.8, 0.53], ['cacti', 3, 1], ['rocks', 3, 1], ['obelisk', 1, 1], ['ruin', 2, 1], ['skull', 1, 1, 0.92, 0.46], ['ribs', 1, 1], ['pots', 2, 1], ['tree', 2, 1, 0.82, 0.45], ['dune', 3, 0], ['bush', 5, 0]] },
  { id: 'prison', name: 'Prison', light: [1.45, 1.39, 1.33], props: [['cage', 2, 1], ['stocks', 2, 1], ['guillotine', 1, 1], ['maiden', 1, 1], ['rack', 1, 1], ['wall', 2, 1], ['block', 1, 1], ['bucket', 2, 1], ['straw', 3, 0], ['bones', 3, 0], ['ball', 3, 0]] },
  { id: 'spider', name: 'Spider\'s lair', light: [1.62, 1.56, 1.5], props: [['web', 3, 1], ['stalagmites', 3, 1], ['cocoon', 3, 1], ['mother', 2, 1, 0.9], ['eggs', 3, 1], ['burrow', 2, 1], ['shrooms', 2, 1], ['rocks', 3, 1], ['silk', 4, 0], ['bones', 3, 0], ['babies', 4, 0]] },
  { id: 'blood', name: 'Blood river', light: [1.66, 1.55, 1.44], props: [['tree', 4, 1], ['stakes', 2, 1], ['eyes', 2, 1, 0.7, 0.53], ['font', 1, 1, 0.9], ['heart', 1, 1], ['ferry', 2, 1], ['fangs', 2, 1], ['rocks', 3, 1], ['pool', 3, 0], ['skulls', 4, 0], ['guts', 3, 0]] },
  { id: 'pyramid', name: 'Pyramid', light: [1.12, 1.04, 0.92], props: [['pillar', 3, 1], ['sarcophagus', 2, 1], ['jackal', 2, 1], ['brazier', 2, 1], ['stele', 2, 1], ['jars', 2, 1], ['treasure', 2, 1], ['scarab', 1, 1], ['blocks', 3, 1], ['sand', 3, 0], ['coins', 4, 0]] },
  { id: 'temple', name: 'Temple', light: [1.02, 0.97, 0.92], props: [['column', 4, 1], ['fallen', 3, 1], ['arch', 2, 1], ['statue', 2, 1], ['gong', 1, 1], ['altar', 1, 1], ['candles', 2, 1, 0.45], ['basin', 2, 1, 0.62], ['wax', 4, 0], ['rubble', 4, 0], ['offerings', 2, 0]] },
  { id: 'oasis', name: 'Oasis', light: [1.36, 1.3, 1.16], props: [['palm', 5, 1, 0.72, 0.41], ['palms', 4, 1, 0.56, 0.54], ['tent', 1, 1, 0.8], ['well', 1, 1], ['camp', 1, 1], ['reeds', 3, 1], ['agave', 2, 1, 0.8], ['rocks', 3, 1], ['flowers', 4, 0], ['grass', 5, 0], ['melons', 2, 0]] },
  { id: 'mist', name: 'Misty graveyard', fog: 1, light: [1.5, 1.5, 1.48], props: [['tree', 5, 1, 0.5, 0.37], ['graves', 4, 1], ['cross', 3, 1], ['angel', 1, 1, 0.6, 0.54], ['crypt', 1, 1], ['fence', 2, 1], ['lamp', 2, 1], ['coffin', 1, 1], ['raven', 2, 1], ['mound', 3, 0], ['grass', 5, 0]] },
].map(m => ({ ...m, floor: m.floor || 't_floor_' + m.id, props: m.props.map(([name, often, solid, foot = 1, mid = 0.5]) => ({ name: (m.id === 'dungeon' ? 'p_' : `p_${m.id}_`) + name, often, solid, foot, mid })) }));
const MAP = { now: MAPS[0] }, propOff = new Set();      // where we are, and the props that are switched off
const mapOf = k => MAPS.find(m => m.floor === k || m.props.some(p => p.name === k));
// Any look that is switched on, but not one of the last few in the stack again.
function newLook(near) {
  const here = hereOf(ZONE.now.chests, chestOff), on = here.length ? here : hereOf(CHEST_LOOKS, chestOff).filter(l => l !== GOLDEN), last = near.slice(-Math.floor(on.length / 2) || near.length);
  const free = on.filter(l => !last.includes(l)), from = free.length ? free : on.length ? on : ['0'];
  return from[Math.floor(Math.random() * from.length)];
}
