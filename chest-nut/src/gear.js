// Wearable loot: bases with a size in bag cells, affixes, names, orbs.
// The places can be dragged around in the dev panel's Slots tab, its Copy button gives the x and y for here.
const SLOTS = {   // slot id: name, kind of gear, place on the doll in its own cells, 10 x 6 of them (x y w h)
  weapon: ['Weapon', 'weapon', 2, 0, 2, 3], off: ['Off hand', 'off', 6, 0, 2, 3],
  head: ['Head', 'head', 4, 0, 2, 2], body: ['Body', 'body', 4, 2, 2, 3],
  ring1: ['Ring', 'ring', 1, 0, 1, 1], ring2: ['Ring', 'ring', 1, 1, 1, 1], ring3: ['Ring', 'ring', 1, 2, 1, 1], ring4: ['Ring', 'ring', 1, 3, 1, 1], ring5: ['Ring', 'ring', 1, 4, 1, 1],
  ring6: ['Ring', 'ring', 8, 0, 1, 1], ring7: ['Ring', 'ring', 8, 1, 1, 1], ring8: ['Ring', 'ring', 8, 2, 1, 1], ring9: ['Ring', 'ring', 8, 3, 1, 1], ring10: ['Ring', 'ring', 8, 4, 1, 1],
  hands: ['Hands', 'hands', 2, 3, 2, 2], feet: ['Feet', 'feet', 6, 3, 2, 2], belt: ['Belt', 'belt', 4, 5, 2, 1],
};
// The picture is art/g_<id>.png, 32 pixels per bag cell. Some ids are older than what they name
// now, save files use them.
const BASES = [
  ['plng', 'Spiky Ball Stick', 'weapon', 2, 3],
  ['self', 'Very Long Stick', 'weapon', 2, 3],
  ['foam', 'Overcompensator', 'weapon', 2, 3],
  ['bagu', 'Stale Loaf', 'weapon', 2, 2],
  ['shiv', 'Regular Sword', 'weapon', 2, 2],
  ['bow', 'Bow, No Refunds', 'weapon', 2, 3],
  ['axe', 'Borrowed Axe', 'weapon', 2, 2],
  ['axe2', 'Axe With a Spare', 'weapon', 2, 3],
  ['shov', 'Shovel', 'weapon', 2, 3],
  ['rod', 'Fishing Rod', 'weapon', 2, 3],
  ['lid', 'Pot Lid', 'off', 2, 2],
  ['pizz', 'Shield', 'off', 2, 2],
  ['lapt', 'Unread Book', 'off', 2, 2],
  ['door', 'Entire Door', 'off', 2, 3],
  ['cone', 'Horny Helmet', 'head', 2, 2],
  ['buck', 'Bucket With a View', 'head', 2, 2],
  ['prop', 'Crusty Crusader Hat', 'head', 2, 2],
  ['gogg', 'Viking Goggles', 'head', 2, 2],
  ['robe', 'Breezy Chainmail', 'body', 2, 3],
  ['vest', 'Cowhide, Mostly Cow', 'body', 2, 3],
  ['cbox', 'Just a Barrel', 'body', 2, 3],
  ['mitt', 'Left Gauntlet', 'hands', 2, 2],
  ['fing', 'Arm Tube', 'hands', 2, 2],
  ['fann', 'Fanny Pack', 'belt', 2, 1],
  ['cord', 'Coin Purse', 'belt', 2, 1],
  ['clog', 'Fish Slippers', 'feet', 2, 2],
  ['sand', 'Shoebox', 'feet', 2, 2],
  ['cand', 'Ring, Probably Glass', 'ring', 1, 1],
  ['zipt', 'Square Ring', 'ring', 1, 1],
  ['lany', 'Compass on a Hook', 'neck', 1, 1],
  ['cloc', 'Wall Clock on a Chain', 'neck', 1, 1],
].map(([id, name, kind, w, h]) => ({ id, name, kind, w, h }));
const BASE = Object.fromEntries(BASES.map(b => [b.id, b]));

// Everything in the dev panel's Items tab (picks.js) can be pulled into the game too: what you can wear is
// plain gear, the rest are common trinkets. They are not in BASES or ITEMS, so chests only drop them where a loot set names them (world.js).
const PICK_KIND = { dagger: 'weapon', sword: 'weapon', bigsword: 'weapon', leather: 'body', metal: 'body', robe: 'body', helmet: 'head', ring: 'ring', amulet: 'neck', belt: 'belt', shoes: 'feet', smallshield: 'off', largeshield: 'off' };
for (const [g, , w, h] of PICK_GROUPS) for (const id of pickable) if (id.startsWith(`l_${g}_`)) {
  const name = pickName(id).replace(/(^| )[a-z]/g, c => c.toUpperCase()), kind = PICK_KIND[g];
  if (kind) BASE[id] = { id, name, kind, w, h };
  else ITEM[id] = { id, name, rar: 0, flavor: 'Worth exactly what it looks like.', url: url(id), w, h };
}
const fromPick = id => BASE[id] ? { t: 'g', id, n: 1, r: 0, a: [], s: 0, l: 1 } : { t: 'm', id, n: 1 };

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
  ['redo', 'Orb of Do-Over', 2, 'Rerolls every bonus on a piece of gear.', 58],
  ['more', 'Shard of Extra', 3, 'Raises gear one rarity and adds a bonus. Stops at legendary.', 30],
  ['yolo', 'Orb of Bad Ideas', 4, 'Two rarities up, or it turns into a toadstool. Coin flip.', 12],
].map(([id, name, rar, flavor, weight]) => ({ id, name, rar, flavor, weight }));
const ORB = Object.fromEntries(ORBS.map(o => [o.id, o]));

// ---- an item: { t: g gear, m trinket, o orb, c coins;  id;  n stack;  r rarity;  a [[affix, value]];  s seed;  l level }
// Pictures are used at their own size everywhere.
const artName = it => it.id?.startsWith('l_') ? it.id : it.t === 'm' ? 'i_' + it.id : it.t === 'c' ? 'o_coin' : it.t + '_' + it.id;
const artOf = it => { const n = artName(it); return { img: pic(n), url: url(n) }; }, bagArt = it => fitArt(artName(it));      // bagArt: in the size the layout has right now, see art.js
const sizeOf = it => it.t === 'g' ? [BASE[it.id].w, BASE[it.id].h] : it.t === 'm' ? [ITEM[it.id].w || 1, ITEM[it.id].h || 1] : [1, 1];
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
const goesIn = (it, slot) => it.t === 'g' && (BASE[it.id].kind === 'neck' ? 'ring' : BASE[it.id].kind) === SLOTS[slot][1];      // the ring slots take rings and amulets
const KINDS = [...new Set(BASES.map(b => b.kind))];
const anyBase = () => {   // rings fill ten slots, they come up twice as often as any other kind
  const k = Math.floor(Math.random() * (KINDS.length + 1)), kind = KINDS[k] || 'ring', of = BASES.filter(b => b.kind === kind);
  return of[Math.floor(Math.random() * of.length)].id;
};
const makeGear = (r, lvl, id) => ({ t: 'g', id: id || anyBase(), n: 1, r, a: rollAffixes(r, lvl), s: Math.floor(Math.random() * 65536), l: lvl });

// The bag's tabs, left to right: id, name, picture. Every tab is a bag of its own and an item only fits in the one it belongs to.
const TABS = [['gear', 'Equipment', 'tabgear'], ['mats', 'Materials', 'tabmats'], ['food', 'Consumables', 'tabfood'], ['odd', 'Special', 'tabodd']];
// What isn't listed is a material. The groups are the ones of the Items tab, then the old trinkets one by one. Orbs get used up.
const TAB_GROUPS = { vial: 'food', food: 'food', spice: 'food', scroll: 'food', card: 'odd', book: 'odd', cube: 'odd', doll: 'odd', coin: 'odd' };
const TAB_ITEMS = { batt: 'food', pebb: 'food', duck: 'food', dice: 'food', soup: 'food', sock: 'odd', sok2: 'odd', rcpt: 'odd', key: 'odd', marb: 'odd', tape: 'odd', disc: 'odd', eye: 'odd', trop: 'odd', crwn: 'odd', gnut: 'odd' };
const tabOf = it => it.t === 'g' ? 'gear' : it.t === 'o' ? 'food' : (it.id.startsWith('l_') ? TAB_GROUPS[it.id.split('_')[1]] : TAB_ITEMS[it.id]) || 'mats';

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

// You: a dead thing in a hood, with your hat, weapon and off hand. 136 x 168. A helmet takes the hood down.
function drawBody(g, gear) {
  tile(g, pic('t_ember'), 0, 0, 136, 168);
  g.drawImage(pic(gear.head ? 'reaperbare' : 'reaper'), 0, 0);
}
function drawHero(g, gear) { drawBody(g, gear); dressUp(g, gear); }
function dressUp(g, gear) {
  const at = (s, x, y) => { if (gear[s]) { const p = artOf(gear[s]).img; g.drawImage(p, Math.round(x - p.width / 2), Math.round(y - p.height / 2)); } };
  const held = s => gear[s] && 168 - artOf(gear[s]).img.height * 0.25;      // the hands are below the picture, so the lowest quarter is too
  if (gear.head) drawHead(g, gear.head);      // see heads.js
  at('weapon', 24, held('weapon')); at('off', 108, held('off'));
}
function wearOn(g, gear) { g.clearRect(0, 0, 136, 168); dressUp(g, gear); }     // just the gear, on its own canvas over the portrait
let portrait = '';
function drawMe(gear) {              // the portrait on the page, painted at 136 x 168 and brought to the size of the layout's art. Only when something changed
  const worn = ['head', 'weapon', 'off'].map(s => gear[s] && [gear[s].id, artOf(gear[s]).img.complete]), key = JSON.stringify([R, worn, gear.head && headLine(gear.head.id, headOf(gear.head.id))]);
  if (key === portrait) return;
  portrait = key;
  for (const [id, paint] of [['body', drawBody], ['worn', wearOn]]) {
    const c = blank(136, 168), to = $(id); paint(c.getContext('2d'), gear);
    to.width = 136 * R; to.height = 168 * R; to.getContext('2d').drawImage(R > 1 ? resized(c, R) : c, 0, 0);
  }
}
