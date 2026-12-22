// Wearable loot: bases with a size in bag cells, affixes, names, orbs.
const SLOTS = {   // slot id: name, kind of gear, place on the doll in cells (x y w h)
  weapon: ['Weapon', 'weapon', 0, 1.5, 2, 3], off: ['Off hand', 'off', 10, 1.5, 2, 3],
  head: ['Head', 'head', 5, 0, 2, 2], neck: ['Neck', 'neck', 8, 0.35, 1, 1], body: ['Body', 'body', 5, 2.4, 2, 3],
  ring1: ['Ring', 'ring', 3, 0.35, 1, 1], ring2: ['Ring', 'ring', 3, 1.75, 1, 1],
  hands: ['Hands', 'hands', 2.5, 3.2, 2, 2], feet: ['Feet', 'feet', 7.5, 3.2, 2, 2], belt: ['Belt', 'belt', 5, 5.8, 2, 1],
};
// The last number, if there is one, is how thick a frame to cut off around the icon.
// The first 23 ids are older than these icons, save files use them.
const BASES = [
  ['plng', 'Spiky Ball Stick', 'weapon', 2, 3, '3/15'],
  ['self', 'Very Long Stick', 'weapon', 2, 3, '3/16'],
  ['foam', 'Overcompensator', 'weapon', 2, 3, '3/9'],
  ['bagu', 'Stale Loaf', 'weapon', 2, 2, '3/41'],
  ['shiv', 'Regular Sword', 'weapon', 2, 2, '3/10'],
  ['bow', 'Bow, No Refunds', 'weapon', 2, 3, '3/11'],
  ['axe', 'Borrowed Axe', 'weapon', 2, 2, '2/38'],
  ['axe2', 'Axe With a Spare', 'weapon', 2, 3, '1/18', 5],
  ['shov', 'Shovel', 'weapon', 2, 3, '3/56'],
  ['rod', 'Fishing Rod', 'weapon', 2, 3, '3/55'],
  ['lid', 'Pot Lid', 'off', 2, 2, '2/23'],
  ['pizz', 'Shield', 'off', 2, 2, '3/12'],
  ['lapt', 'Unread Book', 'off', 2, 2, '3/20'],
  ['door', 'Entire Door', 'off', 2, 3, '2/30'],
  ['cone', 'Horny Helmet', 'head', 2, 2, '2/20'],
  ['buck', 'Bucket With a View', 'head', 2, 2, '3/13'],
  ['prop', 'Crusty Crusader Hat', 'head', 2, 2, '2/22'],
  ['gogg', 'Viking Goggles', 'head', 2, 2, '2/21'],
  ['robe', 'Framed Chainmail', 'body', 2, 3, '1/24'],
  ['vest', 'Cowhide, Mostly Cow', 'body', 2, 3, '2/11'],
  ['cbox', 'Just a Barrel', 'body', 2, 3, '1/15', 4],
  ['mitt', 'Left Gauntlet', 'hands', 2, 2, '3/14'],
  ['fing', 'Arm Tube', 'hands', 2, 2, '1/21', 5],
  ['fann', 'Fanny Pack', 'belt', 2, 1, '3/33'],
  ['cord', 'Coin Purse', 'belt', 2, 1, '3/8'],
  ['clog', 'Fish Slippers', 'feet', 2, 2, '3/47'],
  ['sand', 'Shoebox', 'feet', 2, 2, '2/60'],
  ['cand', 'Ring, Probably Glass', 'ring', 1, 1, '3/64'],
  ['zipt', 'Square Ring', 'ring', 1, 1, '2/13'],
  ['lany', 'Compass on a Hook', 'neck', 1, 1, '2/45'],
  ['cloc', 'Wall Clock on a Chain', 'neck', 1, 1, '1/33'],
].map(([id, name, kind, w, h, art, inset]) => ({ id, name, kind, w, h, art, inset }));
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
  weapon: ['The Final Poke', 'It started as a gentle poke.'], off: ['Lid of Lids', 'Blocks 100% of steam.'], head: ['Crown of the Unread Email', 'Heavy is the head.'],
  neck: ['Employee of the Millennium', 'You do not work here.'], body: ['The Emperor\'s New Hoodie', 'Everyone can see it. Probably.'], ring: ['One Ring to Ignore Them', 'Straight to voicemail.'],
  hands: ['Hands of the Snack God', 'Permanently orange.'], feet: ['Boots of Not Going Outside', 'Zero miles on them.'], belt: ['The Load Bearer', 'Do not remove.'],
};
const ORBS = [
  ['redo', 'Orb of Do-Over', 2, 'Rerolls every bonus on a piece of gear.', '1/62', 58],
  ['more', 'Shard of Extra', 3, 'Raises gear one rarity and adds a bonus. Stops at legendary.', '3/6', 30],
  ['yolo', 'Orb of Bad Ideas', 4, 'Two rarities up, or it turns into a toadstool. Coin flip.', '1/57', 12],
].map(([id, name, rar, flavor, art, weight]) => ({ id, name, rar, flavor, art, weight }));
const ORB = Object.fromEntries(ORBS.map(o => [o.id, o]));
const COINS = icon('3/4');

// ---- an item: { t: g gear, m trinket, o orb, c coins;  id;  n stack;  r rarity;  a [[affix, value]];  s seed;  l level }
// Pictures are used at their own size everywhere: gear that is 2 x 2 or more is drawn double.
const artCache = {};
function artOf(it) {
  const key = it.t + it.id;
  if (!artCache[key]) {
    let img = it.t === 'm' ? ITEM[it.id].img : it.t === 'c' ? COINS : it.t === 'o' ? icon(ORB[it.id].art) : null;
    if (!img) { const b = BASE[it.id]; img = b.inset ? cut(icon(b.art), b.inset) : icon(b.art); if (b.h > 1) img = grow(img, 2); }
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
const KINDS = [...new Set(BASES.map(b => b.kind))];
const anyBase = () => {   // rings fill two slots, so they come up twice as often as any other kind
  const k = Math.floor(Math.random() * (KINDS.length + 1)), kind = KINDS[k] || 'ring', of = BASES.filter(b => b.kind === kind);
  return of[Math.floor(Math.random() * of.length)].id;
};
const makeGear = (r, lvl, id) => ({ t: 'g', id: id || anyBase(), n: 1, r, a: rollAffixes(r, lvl), s: Math.floor(Math.random() * 65536), l: lvl });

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

// You: someone in a hood, with your hat, weapon and off hand. 56 x 56, shown at a multiple.
const FACE = icon('3/36');
function drawHero(g, gear) {
  const small = s => { const b = BASE[gear[s].id]; return b.inset ? cut(icon(b.art), b.inset) : icon(b.art); };
  g.clearRect(0, 0, 56, 56);
  g.drawImage(FACE, 12, 24);
  if (gear.head) g.drawImage(small('head'), 12, 14);
  if (gear.weapon) g.drawImage(small('weapon'), -3, 24);
  if (gear.off) g.drawImage(small('off'), 29, 25);
}
