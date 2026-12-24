// The world: zones as nodes on a map, and what falls out of which chest. The World and Loot tabs of the dev panel
// (worlddev.js) edit it, their Copy button gives all of it as one text that can go in here as it is (readWorld).
//
// nodes  id, name, x y (0 to 1 on the paper), map (one of MAPS in art.js), mobs and chests (looks, an empty list means any),
//        to (ids it has a road to, one direction is enough), home (where a new game starts, there is only one)
// sets   loot tables. how: 'pick' takes min to max of the items, their chances are weights and nothing comes twice;
//        'each' rolls every item by itself, its chance is percent. items: [key, chance], keys are explained at lootKey
// chests what a chest has inside: how 'pick' takes one of its sets, 'each' rolls every set by itself. sets: [set id, chance]
//        A chest that isn't listed has the everyday set.
const EVERYDAY = 'everyday';
const WORLD_START = {
  nodes: [
    { id: 'cellar', name: 'The Cellar', x: 0.15, y: 0.79, map: 'dungeon', home: 1, to: ['woods'], mobs: ['rat', 'skeleton', 'spider', 'slime', 'roach', 'centipede', 'archer', 'bannerman', 'headless'], chests: ['0', '1', '2', '3', 'crate', 'keg', 'trunk', 'strongbox', 'mimic', 'wicker'] },
    { id: 'woods', name: 'Crooked Woods', x: 0.27, y: 0.6, map: 'forest', to: ['nest', 'graves'], mobs: ['treant', 'mushroom', 'werewolf', 'troll', 'stag', 'moth', 'briar', 'fern', 'ivy', 'mandrake', 'ladybug'], chests: ['1', '2', 'rooted', 'wicker', 'thorns', 'trunk', 'crate'] },
    { id: 'nest', name: 'Too Many Legs', x: 0.13, y: 0.41, map: 'spider', to: [], mobs: ['spider', 'centipede', 'roach', 'scarab', 'mantis', 'phasmid', 'antlion', 'corpsebug', 'cordyceps', 'termite'], chests: ['spider', 'ribcage', 'chained', 'thorns', '3', 'flesh'] },
    { id: 'graves', name: 'Foggy Graves', x: 0.41, y: 0.47, map: 'mist', to: ['jail', 'bog'], mobs: ['ghoul', 'wraith', 'skeleton', 'lich', 'headless', 'necromancer', 'bannerman', 'mummy', 'corpsebug', 'belladonna'], chests: ['coffin', 'ossuary', 'grimoire', 'cathedral', '1', 'sarcophagus'] },
    { id: 'jail', name: 'Overcrowded Jail', x: 0.53, y: 0.26, map: 'prison', to: ['peak', 'temple'], mobs: ['executioner', 'butcher', 'bruiser', 'rat', 'ghoul', 'skeleton', 'pikeman', 'headless', 'crossbowman'], chests: ['chained', 'strongbox', 'spiked', 'crate', 'crusted', 'ribcage'] },
    { id: 'peak', name: 'Frozen Assets', x: 0.35, y: 0.16, map: 'snow', to: [], mobs: ['cryomancer', 'troll', 'werewolf', 'bruiser', 'legionary', 'halberdier', 'golem', 'wraith'], chests: ['frozen', 'marble', '3', 'geode', 'strongbox', 'runestone'] },
    { id: 'bog', name: 'Bog Standard', x: 0.52, y: 0.7, map: 'swamp', to: ['river'], mobs: ['slime', 'mosquito', 'angler', 'fly', 'worm', 'lotus', 'pitcher', 'flytrap', 'sundew', 'dragonfly', 'ghoul'], chests: ['drowned', 'sunken', 'kraken', 'rooted', 'crusted', '2'] },
    { id: 'river', name: 'Blood River', x: 0.72, y: 0.79, map: 'blood', to: [], mobs: ['butcher', 'demon', 'beholder', 'ghoul', 'bloodroot', 'rafflesia', 'worm', 'berserker', 'mosquito'], chests: ['flesh', 'demon', 'ribcage', 'ossuary', 'spiked', 'chained'] },
    { id: 'temple', name: 'Temple of Meh', x: 0.7, y: 0.43, map: 'temple', to: ['furnace'], mobs: ['crusader', 'gladiator', 'wizard', 'king', 'golem', 'minotaur', 'samurai', 'legionary', 'assassin'], chests: ['cathedral', 'marble', 'runestone', 'royal', 'lacquer', 'grimoire', 'clockwork'] },
    { id: 'furnace', name: 'The Furnace', x: 0.86, y: 0.2, map: 'lava', to: [], mobs: ['demon', 'hellhound', 'pyromancer', 'golem', 'minotaur', 'berserker', 'firefly', 'colossus'], chests: ['molten', 'boiling', 'melting', 'dragon', 'demon', 'spiked'] },
  ],
  sets: [
    { id: EVERYDAY, name: 'Everyday loot', how: 'pick', min: 1, max: 1, items: [['m*', 46], ['g*', 38], ['o*', 8], ['c', 8]] },
    { id: 'armory', name: 'Armory', how: 'pick', min: 1, max: 2, items: [['g*weapon', 30], ['g*off', 20], ['g*body', 20], ['g*head', 15], ['g*hands', 8], ['g*feet', 7]] },
    { id: 'pantry', name: 'Pantry', how: 'pick', min: 1, max: 3, items: [['l_food_ham_leg', 10], ['l_food_moldy_bread', 25], ['l_food_cheese_wheel', 12], ['l_food_ale_mug', 18], ['l_food_rat_on_a_stick', 15], ['l_food_stew', 10], ['l_food_onion', 20], ['l*spice', 15]] },
    { id: 'gems', name: 'Gem pouch', how: 'pick', min: 1, max: 3, items: [['l_gem_ruby_round', 12], ['l_gem_emerald_step', 12], ['l_gem_sapphire_oval', 12], ['l_gem_diamond_round', 4], ['l_gem_black_diamond', 1], ['l_gem_rough_diamonds', 8], ['l_gem_amethyst_cluster', 20], ['l_gem_geode', 20]] },
    { id: 'bones', name: 'Bone pile', how: 'pick', min: 1, max: 3, items: [['l_skull_old', 25], ['l_skull_cracked', 20], ['l_skull_no_jaw', 15], ['l_body_femur', 25], ['l_body_one_rib', 20], ['l_body_vertebra', 15], ['l_skull_gold', 2]] },
    { id: 'parts', name: 'Monster parts', how: 'pick', min: 1, max: 2, items: [['l_monster_demon_heart', 6], ['l_monster_demon_horns', 10], ['l_monster_zombie_arm', 25], ['l_monster_goblin_ear', 25], ['l_monster_mimic_teeth', 12], ['l_monster_spider_eyes', 20], ['l_monster_dragon_tooth', 4]] },
    { id: 'alchemist', name: 'Alchemist', how: 'each', min: 1, max: 1, items: [['l_vial_healing_round', 45], ['l_vial_mana_round', 35], ['l_vial_poison', 25], ['l*dust', 30], ['o*', 10]] },
    { id: 'treasury', name: 'Treasury', how: 'each', min: 1, max: 1, items: [['c', 100], ['g*ring', 35], ['g*neck', 20], ['l_coin_gold_crown', 15], ['l_ingot_gold_bars', 10], ['l*jewel', 10]] },
  ],
  chests: {
    '4': { how: 'pick', sets: [[EVERYDAY, 70], ['treasury', 30]] },
    _keg: { how: 'pick', sets: [[EVERYDAY, 60], ['pantry', 40]] }, _crate: { how: 'pick', sets: [[EVERYDAY, 70], ['pantry', 30]] }, _wicker: { how: 'pick', sets: [[EVERYDAY, 70], ['pantry', 30]] },
    _strongbox: { how: 'pick', sets: [[EVERYDAY, 60], ['treasury', 15], ['armory', 25]] }, _chained: { how: 'pick', sets: [[EVERYDAY, 65], ['armory', 35]] }, _spiked: { how: 'pick', sets: [[EVERYDAY, 65], ['armory', 35]] }, _dragon: { how: 'pick', sets: [[EVERYDAY, 60], ['armory', 25], ['treasury', 15]] },
    _geode: { how: 'pick', sets: [[EVERYDAY, 60], ['gems', 40]] }, _marble: { how: 'pick', sets: [[EVERYDAY, 75], ['gems', 25]] }, _royal: { how: 'pick', sets: [[EVERYDAY, 65], ['gems', 15], ['treasury', 20]] },
    _coffin: { how: 'pick', sets: [[EVERYDAY, 65], ['bones', 35]] }, _ossuary: { how: 'pick', sets: [[EVERYDAY, 55], ['bones', 45]] }, _ribcage: { how: 'pick', sets: [[EVERYDAY, 60], ['bones', 40]] },
    _mimic: { how: 'pick', sets: [[EVERYDAY, 60], ['parts', 40]] }, _demon: { how: 'pick', sets: [[EVERYDAY, 60], ['parts', 40]] }, _flesh: { how: 'pick', sets: [[EVERYDAY, 60], ['parts', 40]] }, _spider: { how: 'pick', sets: [[EVERYDAY, 60], ['parts', 40]] },
    _grimoire: { how: 'pick', sets: [[EVERYDAY, 65], ['alchemist', 35]] }, _boiling: { how: 'pick', sets: [[EVERYDAY, 65], ['alchemist', 35]] }, _runestone: { how: 'pick', sets: [[EVERYDAY, 65], ['alchemist', 35]] },
  },
};

// ---- what an entry of a loot set stands for
//   m*  any trinket by rarity    m:fork  one trinket        o*  any orb    o:redo  one orb    c  gold
//   g*  any gear by rarity       g*ring  gear of one kind   g:plng  one piece of gear, with bonuses
//   l*gem  any item of a group in the Items tab             l_gem_geode  one of them (what you can wear gets bonuses too)
const GEAR_NAMES = { weapon: 'weapon', off: 'off hand', head: 'headgear', neck: 'amulet', body: 'body armor', hands: 'gloves', feet: 'boots', belt: 'belt', ring: 'ring' };
const LOOT_KEYS = {};      // key: { name, pic, group }, in the order the Loot tab shows them
LOOT_KEYS['m*'] = { name: 'Any trinket', pic: 'i_' + ITEMS[0].id, group: 'Anything' };
LOOT_KEYS['g*'] = { name: 'Any gear', pic: 'g_shiv', group: 'Anything' };
LOOT_KEYS['o*'] = { name: 'Any orb', pic: 'o_redo', group: 'Anything' };
LOOT_KEYS.c = { name: 'Gold', pic: 'o_coin', group: 'Anything' };
for (const k of KINDS) LOOT_KEYS['g*' + k] = { name: 'Any ' + GEAR_NAMES[k], pic: 'g_' + BASES.find(b => b.kind === k).id, group: 'Anything' };
for (const [g, name] of PICK_GROUPS) { const one = pickable.find(k => k.startsWith(`l_${g}_`)); if (one) LOOT_KEYS['l*' + g] = { name: 'Any of ' + name.toLowerCase(), pic: one, group: 'Anything' }; }
for (const o of ORBS) LOOT_KEYS['o:' + o.id] = { name: o.name, pic: 'o_' + o.id, group: 'Orbs' };
for (const i of ITEMS) LOOT_KEYS['m:' + i.id] = { name: i.name, pic: 'i_' + i.id, group: 'Trinkets' };
for (const b of BASES) LOOT_KEYS['g:' + b.id] = { name: b.name, pic: 'g_' + b.id, group: 'Gear' };
for (const [g, name] of PICK_GROUPS) for (const k of pickable) if (k.startsWith(`l_${g}_`)) LOOT_KEYS[k] = { name: nameOf(fromPick(k)), pic: k, group: name };

// ---- the world in use: the one above, or what the dev panel made of it in this browser
const WORLD_KEY = 'chestnut.world', WORLD = { nodes: [], sets: [], chests: {} };
// Anything odd in a stored or pasted world is dropped. null if there is no world in it at all.
function readWorld(o) {
  if (!o || !Array.isArray(o.nodes) || !Array.isArray(o.sets) || !o.chests || typeof o.chests !== 'object') return null;
  const text = (v, n) => typeof v === 'string' ? v.replace(/[<>&"]/g, '').slice(0, n) : '', num = (v, a, b, d) => Number.isFinite(v) ? Math.max(a, Math.min(b, v)) : d, how = v => v === 'each' ? 'each' : 'pick';
  const look = (all, l) => all.includes(l) ? l : all.includes('_' + l) ? '_' + l : null, looks = (v, all) => [...new Set((Array.isArray(v) ? v : []).map(l => look(all, l)).filter(Boolean))];
  const ids = a => { const seen = new Set(); return a.filter(n => n && text(n.id, 40) && !seen.has(n.id) && seen.add(n.id)); };
  const nodes = ids(o.nodes).map(n => ({ id: text(n.id, 40), name: text(n.name, 40) || 'Nowhere', x: num(n.x, 0, 1, 0.5), y: num(n.y, 0, 1, 0.5), map: MAPS.some(m => m.id === n.map) ? n.map : MAPS[0].id, home: n.home ? 1 : 0, to: Array.isArray(n.to) ? [...new Set(n.to)] : [], mobs: looks(n.mobs, MOB_LOOKS), chests: looks(n.chests, CHEST_LOOKS.filter(l => l !== GOLDEN)) }));
  if (!nodes.length) return null;
  const all = new Set(nodes.map(n => n.id)), home = nodes.find(n => n.home) || nodes[0];
  for (const n of nodes) { n.to = n.to.filter(t => all.has(t) && t !== n.id); n.home = n === home ? 1 : 0; }
  const pairs = (a, ok) => (Array.isArray(a) ? a : []).filter(p => Array.isArray(p) && ok(p[0])).filter((p, i, l) => l.findIndex(q => q[0] === p[0]) === i).map(p => [p[0], num(p[1], 0, 1000, 0)]);
  const sets = ids(o.sets).map(s => { const min = Math.round(num(s.min, 0, 10, 1)); return { id: text(s.id, 40), name: text(s.name, 40) || 'Loot', how: how(s.how), min, max: Math.max(min, Math.round(num(s.max, 0, 10, 1))), items: pairs(s.items, k => Object.hasOwn(LOOT_KEYS, k)) }; });
  if (!sets.some(s => s.id === EVERYDAY)) sets.unshift(structuredClone(WORLD_START.sets[0]));
  const chests = {};
  for (const k of Object.keys(o.chests)) { const l = look(CHEST_LOOKS, k), c = o.chests[k]; if (l && c) chests[l] = { how: how(c.how), sets: pairs(c.sets, id => sets.some(s => s.id === id)) }; }
  return { nodes, sets, chests };
}
const worldText = w => JSON.stringify({ nodes: w.nodes, sets: w.sets, chests: w.chests });
const WORLD_CLEAN = worldText(readWorld(WORLD_START));
Object.assign(WORLD, JSON.parse(WORLD_CLEAN));
try { const w = readWorld(JSON.parse(localStorage.getItem(WORLD_KEY))); if (w) Object.assign(WORLD, w); } catch {}

const nodeOf = id => WORLD.nodes.find(n => n.id === id), homeNode = () => WORLD.nodes.find(n => n.home) || WORLD.nodes[0];
const ZONE = { now: homeNode() };
const roadsOf = n => WORLD.nodes.filter(o => o !== n && (n.to.includes(o.id) || o.to.includes(n.id)));

// ---- who and what turns up here: the zone's list without what the Chests and Monsters tabs have switched off. If nothing is
// left of it, whatever is switched on comes, so "Only this one" in those tabs works everywhere.
const hereOf = (list, off) => list.filter(l => !off.has(l));

// ---- opening a chest
const LOOT_NONE = { how: 'pick', sets: [] };
const chestLoot = look => WORLD.chests[look] || (WORLD.sets.some(s => s.id === EVERYDAY) ? { how: 'pick', sets: [[EVERYDAY, 100]] } : LOOT_NONE);
// Which of [thing, chance] come out. pick: exactly n different ones, chances are weights. each: every one by itself, in percent.
function draw(list, how, n = 1) {
  if (how === 'each') return list.filter(p => Math.random() * 100 < p[1]).map(p => p[0]);
  const left = list.filter(p => p[1] > 0), out = [];
  while (n-- > 0 && left.length) {
    let t = Math.random() * left.reduce((a, p) => a + p[1], 0), i = left.findIndex(p => (t -= p[1]) < 0);
    if (i < 0) i = left.length - 1;
    out.push(left.splice(i, 1)[0][0]);
  }
  return out;
}
const drawSet = s => draw(s.items, s.how, s.min + Math.floor(Math.random() * (s.max - s.min + 1)));
const openKeys = look => { const c = chestLoot(look); return draw(c.sets, c.how).flatMap(id => drawSet(WORLD.sets.find(s => s.id === id))); };
// How often one entry comes out, 0 to 1. Picking several without repeats has no short formula, so that one is counted.
function oddsIn(list, how, min = 1, max = min) {
  const sum = list.reduce((a, p) => a + p[1], 0);
  if (how === 'each') return list.map(p => Math.min(1, p[1] / 100));
  if (!sum) return list.map(() => 0);
  if (min === 1 && max === 1) return list.map(p => p[1] / sum);
  const odds = list.map(() => 0), live = list.filter(p => p[1] > 0).length;
  for (let n = Math.max(1, min); n <= max; n++) {
    const part = 1 / (max - min + 1);
    if (n >= live) { list.forEach((p, i) => { if (p[1] > 0) odds[i] += part; }); continue; }
    const runs = 4000,seen = list.map(() => 0);
    let seed = 7; const rand = () => (seed = (seed * 48271) % 2147483647) / 2147483647;      // always the same, so the numbers on show don't flicker
    for (let r = 0; r < runs; r++) {
      const gone = new Set(); let left = sum;
      for (let k = 0; k < n; k++) {
        let t = rand() * left, last = -1;
        for (let i = 0; i < list.length; i++) { if (gone.has(i) || !list[i][1]) continue; last = i; if ((t -= list[i][1]) < 0) break; }
        gone.add(last); left -= list[last][1]; seen[last]++;
      }
    }
    seen.forEach((c, i) => { odds[i] += c / runs * part; });
  }
  const same = {};      // equal chances have equal odds, whatever the counting says
  list.forEach((p, i) => { (same[p[1]] ||= []).push(odds[i]); });
  return list.map(p => same[p[1]].reduce((a, b) => a + b) / same[p[1]].length);
}
