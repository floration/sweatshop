// Wearable loot: bases with a size in bag cells, affixes, names, orbs, and their art.
// Art is drawn on 15 pixels per bag cell from a few shapes:
//   r x y w h c   box      e cx cy rx ry c   ellipse     h cx cy rx ry c   top half of one
//   p c x y x y.. polygon  l x y x y w c     line        a colour of '.' erases
// A, a and z are the item's own colour, its shade and its highlight.
const CELL = 15;
const TINTS = [['#bc4042', '#8c3638', '#c77158'], ['#5279af', '#314780', '#7cb6cb'], ['#68a53c', '#497d2d', '#adc165'], ['#9e6192', '#5b3568', '#c181a6'],
  ['#d3b56a', '#986131', '#dcd483'], ['#dd90a7', '#c05b8c', '#ebbecf'], ['#cbad91', '#927870', '#edf5f4'], ['#46917d', '#205856', '#7bb293']];

const SLOTS = {   // slot id: name, kind of gear, place on the doll in cells (x y w h)
  weapon: ['Weapon', 'weapon', 0, 1.5, 2, 3], off: ['Off hand', 'off', 10, 1.5, 2, 3],
  head: ['Head', 'head', 5, 0, 2, 2], neck: ['Neck', 'neck', 8, 0.5, 1, 1], body: ['Body', 'body', 5, 2.15, 2, 3],
  ring1: ['Ring', 'ring', 3, 0.5, 1, 1], ring2: ['Ring', 'ring', 3, 1.75, 1, 1],
  hands: ['Hands', 'hands', 2.5, 3.15, 2, 2], feet: ['Feet', 'feet', 7.5, 3.15, 2, 2], belt: ['Belt', 'belt', 5, 5.3, 2, 1],
};
const BASES = [
  ['plng', 'Plunger', 'weapon', 1, 3, 'r 6 3 3 29 t;r 8 3 1 29 n;e 7.5 34 6 6 r;r 1 34 13 6 r;r 1 38 13 3 R;r 3 31 2 5 q'],
  ['self', 'Selfie Stick', 'weapon', 1, 3, 'r 3 2 9 13 G;r 4 3 7 10 c;r 5 4 2 4 w;r 6 15 3 18 g;r 5 32 5 11 A;r 8 32 2 11 a'],
  ['foam', 'Foam Sword', 'weapon', 1, 3, 'r 5 2 5 28 A;r 5 2 2 28 z;r 9 2 1 28 a;r 2 29 11 4 a;r 6 33 3 8 G;r 5 40 5 3 A'],
  ['bagu', 'Baguette', 'weapon', 1, 3, 'e 7.5 22 5 20 Y;e 6.5 21 4 18 t;l 4 9 10 12 1 n;l 4 16 10 19 1 n;l 4 23 10 26 1 n;l 4 30 10 33 1 n'],
  ['lid', 'Pot Lid', 'off', 2, 2, 'e 15 15 13 13 G;e 14 14 11 11 g;e 11 10 4 3 w;e 15 15 4 4 G;e 15 15 2 2 k'],
  ['pizz', 'Pizza Box', 'off', 2, 2, 'r 2 3 26 24 t;r 4 5 22 20 w;e 15 15 9 9 Y;e 15 15 7 7 y;e 12 12 1.6 1.6 r;e 18 13 1.6 1.6 r;e 14 18 1.6 1.6 r;e 19 18 1.6 1.6 r'],
  ['lapt', 'Warm Laptop', 'off', 2, 2, 'r 4 3 22 16 G;r 6 5 18 12 A;r 8 7 10 1 z;r 8 9 7 1 z;r 8 11 12 1 z;p g 4 19 26 19 29 26 1 26;r 7 21 16 1 G;r 6 23 18 1 G'],
  ['cone', 'Traffic Cone', 'head', 2, 2, 'p o 13 2 17 2 24 24 6 24;p w 11 10 19 10 21 16 9 16;r 2 24 26 4 o;r 2 26 26 2 n'],
  ['buck', 'Bucket', 'head', 2, 2, 'p g 7 4 23 4 27 25 3 25;p G 19 4 23 4 27 25 21 25;p w 9 6 11 6 9 22 7 22;r 2 24 26 3 G'],
  ['prop', 'Propeller Cap', 'head', 2, 2, 'h 15 22 12 13 A;p z 12 10 15 9 15 22 9 22;r 2 21 26 4 a;r 14 5 2 5 G;r 4 4 10 2 r;r 16 4 10 2 b'],
  ['robe', 'Bathrobe', 'body', 2, 3, 'p A 9 3 21 3 28 13 24 18 23 42 7 42 6 18 2 13;p t 11 3 19 3 15 14;l 10 3 15 15 2 z;l 20 3 15 15 2 z;l 15 15 15 42 1 a;r 7 23 16 3 a;r 16 25 2 8 a'],
  ['vest', 'Hi-Vis Vest', 'body', 2, 3, 'p o 6 3 11 3 15 11 19 3 24 3 26 41 4 41;r 5 20 20 4 y;r 5 21 20 1 w;r 5 30 20 4 y;r 5 31 20 1 w;l 15 11 15 41 1 N'],
  ['cbox', 'Cardboard Box', 'body', 2, 3, 'r 7 3 3 9 n;r 20 3 3 9 n;r 2 11 26 28 t;r 2 11 26 3 Y;r 13 14 4 25 Y;r 5 28 6 1 n;r 5 30 6 1 n;r 5 32 4 1 n;l 21 33 21 28 1 n;l 24 33 24 28 1 n'],
  ['mitt', 'Oven Mitts', 'hands', 2, 2, 'e 9 12 6 9 A;e 3.5 15 2.5 4 A;r 4 19 10 7 w;e 21 13 6 9 a;e 26.5 16 2 4 a;r 16 20 10 7 w;e 8 9 2 3 z'],
  ['fing', 'Foam Finger', 'hands', 2, 2, 'r 12 2 6 14 A;r 5 12 20 11 A;r 8 23 14 5 a;r 12 2 2 12 z;r 14 14 2 7 w;r 13 20 4 1 w'],
  ['fann', 'Fanny Pack', 'belt', 2, 1, 'r 1 5 28 3 G;r 7 3 16 10 A;r 7 11 16 2 a;r 9 6 12 1 y;r 19 7 1 3 y'],
  ['cord', 'Extension Cord', 'belt', 2, 1, 'r 1 6 28 3 o;r 10 2 10 11 w;r 12 5 1 3 k;r 17 5 1 3 k;r 14 9 2 2 k'],
  ['clog', 'Foam Clogs', 'feet', 2, 2, 'e 8 16 6 10 A;e 22 16 6 10 A;e 8 21 4 5 a;e 22 21 4 5 a;r 5 10 2 2 a;r 9 10 2 2 a;r 7 13 2 2 a;r 19 10 2 2 a;r 23 10 2 2 a;r 21 13 2 2 a'],
  ['sand', 'Socks and Sandals', 'feet', 2, 2, 'r 5 2 7 18 w;r 18 2 7 18 w;r 5 4 7 2 r;r 18 4 7 2 r;r 3 18 11 7 w;r 16 18 11 7 w;r 3 20 11 2 n;r 16 20 11 2 n;r 2 25 12 3 N;r 16 25 12 3 N'],
  ['cand', 'Candy Ring', 'ring', 1, 1, 'e 7.5 10.5 4 3.5 y;e 7.5 10.5 2.2 1.8 .;p A 3 4 5 1 10 1 12 4 7.5 8;r 5 2 2 2 z'],
  ['zipt', 'Zip Tie', 'ring', 1, 1, 'e 7.5 8.5 5 5 A;e 7.5 8.5 3.2 3.2 .;r 9 1 4 4 a;r 11 1 1 2 z'],
  ['lany', 'Conference Lanyard', 'neck', 1, 1, 'l 2 1 7 8 1 A;l 12 1 7 8 1 A;r 4 7 7 7 w;r 5 8 2 2 b;r 5 11 5 1 g;r 8 8 2 1 g'],
  ['cloc', 'Wall Clock on a Chain', 'neck', 1, 1, 'l 2 0 6 5 1 Y;l 12 0 8 5 1 Y;e 7.5 9 5.4 5.4 y;e 7.5 9 3.8 3.8 w;r 7 6 1 4 k;r 7 9 3 1 k'],
].map(([id, name, kind, w, h, art]) => ({ id, name, kind, w, h, art }));
const BASE = Object.fromEntries(BASES.map(b => [b.id, b]));

// key, front name, back name, text (# is the number), size at level 1, biggest allowed value
const AFFIX = [
  ['cm', 'Long', 'of Length', '+# cm e-peen', 5, 1e9],
  ['pct', 'Swollen', 'of Compensation', '+#% e-peen', 4, 400],
  ['girth', 'Stout', 'of Girth', '+# Girth', 2, 200],
  ['luck', 'Lucky', 'of the Found Penny', '+# Luck', 2, 200],
  ['grip', 'Sticky', 'of the Claw Machine', '+# Grip', 2, 200],
  ['greed', 'Greedy', 'of Coupons', '+# Greed', 2, 200],
  ['dbl', 'Double', 'of Seconds', '#% chance of a second drop', 1.5, 12],
  ['gc', 'Gilded', 'of Midas', '#% more golden chests', 8, 100],
  ['xp', 'Nerdy', 'of Homework', '+#% XP', 5, 100],
  // these do exactly nothing
  ['smug', 'Smug', 'of Smugness', '+# Smugness', 3, 9999],
  ['damp', 'Damp', 'of Moisture', '+# Moisture', 3, 9999],
  ['stare', 'Staring', 'of Eye Contact', '+# Eye contact', 3, 9999],
  ['tabs', 'Cluttered', 'of Open Tabs', '+# Open tabs', 3, 9999],
  ['bus', 'Punctual', 'of the Early Bus', '+# Arriving early', 3, 9999],
].map(([k, pre, suf, txt, base, max]) => ({ k, pre, suf, txt, base, max }));
const REAL_AFFIXES = 9;
const NAME_A = ['Doom', 'Beef', 'Gloom', 'Grudge', 'Wet', 'Storm', 'Goblin', 'Bone', 'Regret', 'Thunder', 'Crumb', 'Dread', 'Uncle', 'Onion', 'Rapture', 'Lint'];
const NAME_B = ['Wiggle', 'Bane', 'Slap', 'Whisper', 'Song', 'Gasp', 'Muncher', 'Hug', 'Knuckle', 'Lord', 'Veil', 'Nibbler', 'Spire', 'Honk', 'Grin', 'Cradle'];
const UNIQUE = {
  weapon: ['The Final Plunge', 'It has seen what you flushed.'], off: ['Lid of Lids', 'Blocks 100% of steam.'], head: ['Crown of the Unread Email', 'Heavy is the head.'],
  neck: ['Employee of the Millennium', 'You do not work here.'], body: ['The Emperor\'s New Hoodie', 'Everyone can see it. Probably.'], ring: ['One Ring to Ignore Them', 'Straight to voicemail.'],
  hands: ['Hands of the Snack God', 'Permanently orange.'], feet: ['Boots of Not Going Outside', 'Zero miles on them.'], belt: ['The Load Bearer', 'Do not remove.'],
};
const ORBS = [
  ['redo', 'Orb of Do-Over', 2, 'Rerolls every bonus on a piece of gear.', 'e 7.5 7.5 6 6 b;e 6 6 3 3 c;r 5 4 2 2 w', 58],
  ['more', 'Shard of Extra', 3, 'Raises gear one rarity and adds a bonus. Stops at legendary.', 'p p 7 1 12 6 9 14 5 14 2 7;p q 7 1 8 7 5 14 2 7;r 5 5 2 2 w', 30],
  ['yolo', 'Orb of Bad Ideas', 4, 'Two rarities up, or it turns into a pebble. Coin flip.', 'e 7.5 7.5 6 6 R;e 7.5 7.5 4 4 r;r 4 6 2 2 y;r 9 6 2 2 y;r 5 10 5 1 y', 12],
].map(([id, name, rar, flavor, art, weight]) => ({ id, name, rar, flavor, art, weight }));
const ORB = Object.fromEntries(ORBS.map(o => [o.id, o]));
const COIN_ART = 'e 5 9 4 4 Y;e 5 8 4 4 y;e 10 11 4 3 Y;e 10 10 4 3 y;e 9 5 3.5 3 Y;e 9 4 3.5 3 y;r 4 7 1 2 w';

function shapes(art, w, h, tint) {
  const c = document.createElement('canvas'); c.width = w * CELL; c.height = h * CELL;
  const W = c.width, H = c.height, g = c.getContext('2d'), px = new Array(W * H).fill(null);
  const pal = { ...PAL, A: tint[0], a: tint[1], z: tint[2] };
  const fill = (col, inside) => { for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) if (inside(x + 0.5, y + 0.5)) px[y * W + x] = col === '.' ? null : pal[col]; };
  for (const op of art.split(';')) {
    const [k, ...a] = op.split(' '), n = a.map(Number);
    if (k === 'r') fill(a[4], (x, y) => x > n[0] && x < n[0] + n[2] && y > n[1] && y < n[1] + n[3]);
    if (k === 'e' || k === 'h') fill(a[4], (x, y) => ((x - n[0]) / n[2]) ** 2 + ((y - n[1]) / n[3]) ** 2 <= 1 && (k === 'e' || y < n[1]));
    if (k === 'l') fill(a[5], (x, y) => {
      const dx = n[2] - n[0], dy = n[3] - n[1], t = Math.max(0, Math.min(1, ((x - n[0]) * dx + (y - n[1]) * dy) / (dx * dx + dy * dy)));
      return Math.hypot(x - n[0] - dx * t, y - n[1] - dy * t) <= n[4] * 0.5 + 0.25;
    });
    if (k === 'p') fill(a[0], (x, y) => {
      let s = false;
      for (let i = 1, j = n.length - 2; i < n.length; j = i, i += 2)
        if ((n[i + 1] > y) !== (n[j + 1] > y) && x < (n[j] - n[i]) * (y - n[i + 1]) / (n[j + 1] - n[i + 1]) + n[i]) s = !s;
      return s;
    });
  }
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
    let col = px[y * W + x];
    if (!col && ((x && px[y * W + x - 1]) || (x < W - 1 && px[y * W + x + 1]) || (y && px[(y - 1) * W + x]) || (y < H - 1 && px[(y + 1) * W + x]))) col = INK;
    if (col) { g.fillStyle = col; g.fillRect(x, y, 1, 1); }
  }
  return c;
}

// ---- an item: { t: g gear, m trinket, o orb, c coins;  id;  n stack;  r rarity;  a [[affix, value]];  s seed;  l level }
const artCache = {};
function artOf(it) {
  const tint = it.t === 'g' ? it.s % TINTS.length : 0, key = it.t + it.id + tint;
  if (!artCache[key]) {
    const img = it.t === 'm' ? ITEM[it.id].img : it.t === 'c' ? shapes(COIN_ART, 1, 1, TINTS[4]) : it.t === 'o' ? shapes(ORB[it.id].art, 1, 1, TINTS[0])
      : shapes(BASE[it.id].art, BASE[it.id].w, BASE[it.id].h, TINTS[tint]);
    artCache[key] = { img, url: img.toDataURL() };
  }
  return artCache[key];
}
const sizeOf = it => it.t === 'g' ? [BASE[it.id].w, BASE[it.id].h] : [1, 1];
const rarOf = it => it.t === 'g' ? it.r : it.t === 'm' ? ITEM[it.id].rar : it.t === 'o' ? ORB[it.id].rar : 0;
const colorOf = it => it.t === 'c' ? COIN_COLOR : it.t === 'o' ? ORB_COLOR : RARITY[rarOf(it)].color;
function nameOf(it) {
  if (it.t === 'c') return `${it.n} gold`;
  if (it.t === 'm') return ITEM[it.id].name;
  if (it.t === 'o') return ORB[it.id].name;
  const b = BASE[it.id], a = it.a.map(x => AFFIX[x[0]]);
  if (it.r >= 5) return UNIQUE[b.kind][0];
  if (it.r >= 3) return `${NAME_A[it.s % 16]} ${NAME_B[(it.s >> 4) % 16]}`;
  return (a[0] ? a[0].pre + ' ' : '') + b.name + (a[1] ? ' ' + a[1].suf : '');
}
function rollAffixes(r, lvl) {
  const out = [], used = {};
  while (out.length < r) {
    // the first one always does something, after that a third are jokes
    const real = !out.length || Math.random() < 0.67;
    const i = real ? Math.floor(Math.random() * REAL_AFFIXES) : REAL_AFFIXES + Math.floor(Math.random() * (AFFIX.length - REAL_AFFIXES));
    if (used[i]) continue;
    used[i] = 1;
    const f = AFFIX[i], grow = f.k === 'cm' ? 1.09 ** lvl : 1 + lvl * 0.05;
    out.push([i, Math.max(1, Math.min(f.max, Math.round(f.base * grow * (0.6 + Math.random() * 0.8) * (0.85 + r * 0.15))))]);
  }
  return out;
}
const makeGear = (r, lvl, id) => ({ t: 'g', id: id || BASES[Math.floor(Math.random() * BASES.length)].id, n: 1, r, a: rollAffixes(r, lvl), s: Math.floor(Math.random() * 65536), l: lvl });

// Items out of a save file: anything odd is thrown away.
function cleanItem(o) {
  if (!o || typeof o !== 'object') return null;
  const n = Math.floor(o.n), pos = v => Number.isFinite(v) ? v : 0;
  if (!(n >= 1 && n < 1e12)) return null;
  const it = { t: o.t, id: o.id, n, x: Math.floor(pos(o.x)), y: Math.floor(pos(o.y)), gx: pos(o.gx), gy: pos(o.gy) };
  if (o.t === 'c') { it.id = 'coin'; return it; }
  if (o.t === 'm') return Object.hasOwn(ITEM, o.id) ? it : null;
  if (o.t === 'o') return Object.hasOwn(ORB, o.id) ? it : null;
  if (o.t !== 'g' || !Object.hasOwn(BASE, o.id) || !Array.isArray(o.a)) return null;
  it.n = 1; it.r = Math.max(0, Math.min(5, Math.floor(pos(o.r)))); it.s = Math.abs(Math.floor(pos(o.s))) % 65536; it.l = Math.max(1, Math.floor(pos(o.l)));
  it.a = o.a.filter(x => Array.isArray(x) && AFFIX[x[0]] && x[1] > 0 && Number.isFinite(x[1])).slice(0, 6).map(x => [x[0], Math.min(AFFIX[x[0]].max, Math.round(x[1]))]);
  return it;
}

// the character: a squirrel, wearing whatever you put on it
const SQUIRREL = 'e 60 46 12 20 o;e 62 40 7 12 t;e 57 66 12 12 o;p n 25 24 27 8 34 20;p n 41 20 48 8 50 24;e 37 30 14 12 n;e 37 62 13 20 n;e 37 65 8 14 t;' +
  'e 37 34 8 6 t;e 31 28 2 3 k;e 43 28 2 3 k;r 30 26 1 1 w;r 42 26 1 1 w;r 36 32 3 2 k;r 36 36 3 3 w;e 23 56 4 9 n;e 50 57 4 9 n;e 30 83 7 4 N;e 45 83 7 4 N';
let squirrel = null;
function drawHero(g, gear) {
  squirrel = squirrel || shapes(SQUIRREL, 5, 6, TINTS[0]);
  g.clearRect(0, 0, 75, 92);
  g.drawImage(squirrel, 0, 2);
  const on = (slot, x, y, w, h) => { if (gear[slot]) { const a = artOf(gear[slot]).img; g.drawImage(a, x, y, w || a.width, h || a.height); } };
  on('feet', 22, 64); on('body', 22, 42); on('belt', 22, 66); on('neck', 30, 44); on('head', 22, -3);
  on('weapon', 9, 30); on('off', 44, 48); on('hands', 11, 56, 15, 15);
}
