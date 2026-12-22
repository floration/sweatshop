// Everything you can find, build and brag about, plus the pixel art.
// Colors: only ones from tools/palette.txt. The build stops on any other.
const RARITY = [   // back: what a slot is filled with behind the item
  { name: 'junk',      color: '#af9280', back: '#382a21', weight: 58 },
  { name: 'decent',    color: '#8ab350', back: '#164619', weight: 26 },
  { name: 'rare',      color: '#7cb6cb', back: '#0d3c42', weight: 11 },
  { name: 'epic',      color: '#9188b4', back: '#3a2a53', weight: 4 },
  { name: 'legendary', color: '#d3b56a', back: '#614e27', weight: 0.9 },
  { name: 'mythic',    color: '#d0627f', back: '#61234a', weight: 0.1 },
];
const INK = '#161314', PAPER = '#edf5f4', COIN_COLOR = '#dcd483', ORB_COLOR = '#c27638';
const GOLD_WEIGHTS = [0, 0, 78, 17, 4.5, 0.5];   // golden chests never drop junk
const GOLD_CHANCE = 0.02, SHINY_CHANCE = 0.006, SMUSH = 5, CHEST_MS = 60000, START_CHESTS = 100;

const PAL = {
  k: INK, w: PAPER, g: '#abb0be', G: '#5b6073', r: '#bc4042', R: '#8c3638', o: '#c27638',
  y: '#dcd483', Y: '#ac9846', n: '#7c573c', N: '#453624', t: '#d1a36d', e: '#8ab350', E: '#497d2d',
  b: '#5279af', B: '#314780', p: '#9e6192', P: '#5b3568', c: '#91b3c0', q: '#dd90a7',
};

// id, name, rarity, flavor, art (12 x 12, the dark outline is added in code)
const ITEMS = [
  ['fork', 'Bent Fork', 0, 'Someone tried to be psychic.',
    '..g.g.g/..g.g.g/..g.g.g/..ggggg/...ggg/....g/....gg/.....gg/......gg/......gg/.....gg/....gg'],
  ['sock', 'Left Sock', 0, 'The right one is out there somewhere.',
    '...wwwww/...rrrrr/...wwwww/...rrrrr/...wwwww/...rrrrr/..wwwwww/.rrrrrrr/rrrwwwww/rrrrrrr/.rrrrr'],
  ['batt', 'Dead Battery', 0, 'Still in the remote, technically.',
    '....gg/..GGGGGG/..yyyyyy/..yyyyyy/..NNNNNN/..NNwwNN/..NwwNNN/..NNwwNN/..NNwNNN/..NNNNNN/..GGGGGG'],
  ['butt', 'Coat Button', 0, 'You do not own this coat.',
    '...bbbbbb/..bbbbbbbb/.bbBBBBBBbb/.bBbbbbbbBb/.bBbkbbkbBb/.bBbbbbbbBb/.bBbbbbbbBb/.bBbkbbkbBb/.bBbbbbbbBb/.bbBBBBBBbb/..bbbbbbbb/...bbbbbb'],
  ['rcpt', 'Long Receipt', 0, 'One gum. Four feet of coupons.',
    '..wwwwwwww/..wggggggw/..wwwwwwww/..wgggwwgw/..wwwwwwww/..wggwwwgw/..wwwwwwww/..wggggwgw/..wwwwwwww/..wwwwrrrw/..wwwwwwww/..w.ww.ww'],
  ['pebb', 'Okay Pebble', 0, 'Not the best pebble. Not the worst.',
    '....gggg/..ggwwggg/.ggwwgggggg/.gggggggggG/gggggggggGG/ggggggggGGG/.ggggGGGGG/..GGGGGGG'],
  ['bcap', 'Bottle Cap', 0, 'Sorry, try again.',
    '...r.rr.r/..rrrrrrrr/.rrwwwwwwrr/..rwrrrrwr/.rrwrwwrwrr/.rrwrwwrwrr/..rwrrrrwr/.rrwwwwwwrr/..rrrrrrrr/...r.rr.r'],
  ['mold', 'Moldy Nut', 0, 'Do not lick it again.',
    '.....n/....nnn/..nnnnnnn/.nnonnnnnnn/.nonnneennn/.nnnneeEenn/.nnnnneennn/.tnnnnnnnnt/..tttttttt/...tttttt'],

  ['duck', 'Rubber Duck', 1, 'Has heard all of your bugs.',
    '....yyyy/...yyyyyy/...yykyyy/.oooyyyyy/..ooyyyyy/....yyyy..y/..yyyyyyyyy/.yyyYYYyyyy/.yyyyYYYyyy/.yyyyyyyyy/..yyyyyyy'],
  ['key', 'Brass Key', 1, 'Opens nothing. The chests were unlocked.',
    '...YYYY/..YYyyYY/..YY..YY/..YYyyYY/...YYYY/....YY/....YY/....YY/....YYYY/....YY/....YYYY'],
  ['marb', 'Good Marble', 1, 'So that is where you lost it.',
    '....cccc/..cccccccc/..cwwcccbc/.ccwccpbbcc/.ccccppbccc/.cccpppcccc/.ccpppccccc/..cbpccccc/..cccccccc/....cccc'],
  ['sprg', 'Loose Spring', 1, 'Whatever it came out of is broken now.',
    '..gggggggg/.......GG/....GGG/..GGG/..gggggggg/.......GG/....GGG/..GGG/..gggggggg'],
  ['tape', 'Mixtape', 1, 'Track 4 is just breathing.',
    'GGGGGGGGGGGG/GqqqqqqqqqqG/GqkkkkkkkkqG/GqqqqqqqqqqG/GwwwwwwwwwwG/GwkkwwwwkkwG/GwkkwwwwkkwG/GwwwwwwwwwwG/GGGGGGGGGGGG/GGGggggggGGG'],
  ['dice', 'Loaded Die', 1, 'Always lands on the floor.',
    '.rrrrrrrrrr/.rrrrrrrrrR/.rrwwrrrrrR/.rrwwrrrrrR/.rrrrwwrrrR/.rrrrwwrrrR/.rrrrrrwwrR/.rrrrrrwwrR/.rrrrrrrrrR/.RRRRRRRRRR'],
  ['soup', 'Mystery Soup', 1, 'The label says SOUP?',
    '..gggggggg/..GGGGGGGG/..rrrrrrrr/..rrrrrrrr/..rwwwwwwr/..wwooooww/..wwooooww/..wwwwwwww/..wwwwwwww/..GGGGGGGG/..gggggggg'],

  ['toot', 'Gold Tooth', 2, 'Still warm.',
    '..yyy..yyy/.yywyyyyyyy/.ywyyyyyyyy/.yyyyyyyyyY/.yyyyyyyyyY/..yyyyyyyY/..yyyyyyyY/..yyYYYyyY/..yyY..yyY/..yyY..yyY/...y....y'],
  ['disc', 'Disco Ball', 2, 'Party of one.',
    '.....gg/...wcbcpc/..cwcbcwcb/.bcwwcbcpcb/.GGGGGGGGGG/.cbcpcwcbcp/.bcbcwcpcbc/.GGGGGGGGGG/..cpcbcbcb/...bcbcpc/....bcbc'],
  ['eye', 'Glass Eye', 2, 'It saw what you had open in the other tab.',
    '....wwww/..wwwwwwww/.wwwwwwwwwr/.wwwbbbbwww/wrwbbBBbbwww/wwwbBkkBbwww/wwwbBkwBbwrw/wwwbbBBbbwww/.wwwbbbbwww/.rwwwwwwwww/..wwwwwwww/....wwww'],
  ['hat', 'Fancy Hat', 2, 'You cannot pull it off.',
    '...PPPPPP/...PPPPPP/...PpPPPP/...PpPPPP/...PpPPPP/...yyyyyy/...yyyyyy/PPPPPPPPPPPP/.PPPPPPPPPP'],
  ['trop', 'Tiny Trophy', 2, 'For participation in being alive.',
    '..yyyyyyyy/yyyywyyyyyyy/y.yywyyyyY.y/y.yywyyyyY.y/yyyywyyyyYyy/..yyyyyyyY/...yyyyyY/.....yY/.....yY/....yyYY/...nnnnnn/...nnnnnn'],
  ['magn', 'Big Magnet', 2, 'Explains the forks.',
    '...rrrrrr/..rrrrrrrr/.rrrr..rrrr/.rrr....rrr/.rrr....rrr/.rrr....rrr/.rrr....rrr/.ggg....ggg/.ggg....ggg'],

  ['skul', 'Crystal Skull', 3, 'Aliens, probably.',
    '...cccccc/..cwwccccc/.cwwcccccccb/.cwccccccccb/.cBBBccBBBcb/.cBBBccBBBcb/.cccccccccbb/.ccccBBcccb/..ccccccccb/...cBcBcBb/...cBcBcBb/....ccccb'],
  ['lava', 'Lava Lamp', 3, 'Do not drink. We have to say that.',
    '....gggg/....GGGG/...pppppp/...pqqppp/...ppppqp/..ppqqpppp/..pqqqqppp/..ppqqpqpp/..pppppppp/...GGGGGG/..gggggggg/..GGGGGGGG'],
  ['lasr', 'Laser Pointer', 3, 'The cat is still looking.',
    'r.r/.r/r.rgg/...ggGG/...gGGGG/....GGrGG/.....GGGGG/......GGGGG/.......GGGGG/........GGGY/.........GYY'],
  ['vhs', 'Cursed VHS', 3, 'Seven days. Be kind, rewind.',
    'GGGGGGGGGGGG/GwwwwwwwwwwG/GwrrwrwrrwwG/GwwwwwwwwwwG/GGGGGGGGGGGG/GGkkGGGGkkGG/GkwwkrrkwwkG/GkwwkrrkwwkG/GGkkGGGGkkGG/GGGGGGGGGGGG'],

  ['scis', 'The Good Scissors', 4, 'NOT for paper.',
    '.gg......gg/.ggg....ggg/..ggg..ggg/...gggggg/....gwgg/....gggg/...oo..oo/..oooo.oooo/..o..o.o..o/..o..o.o..o/..oooo.oooo'],
  ['moon', 'Chunk of Moon', 4, 'They want it back.',
    '....wwww/..wwwwwwww/.wwggwwwwwg/.wwggwwwwwg/wwwwwwwggwgg/wwwwwwwggwgg/wwgwwwwwwwgg/wwwwwggwwggg/.wwwwggwwgg/.gwwwwwgggg/..gggggggg'],
  ['crwn', 'Actual Crown', 4, 'King of leaving tabs open.',
    'y....yy....y/yy...yy...yy/yyy.yyyy.yyy/yyyyyyyyyyyy/yryyybbyyyry/yryyybbyyyry/yyyyyyyyyyyy/YYYYYYYYYYYY'],

  ['sok2', 'The Other Sock', 5, 'It was in a chest this whole time.',
    '....yyyyy/....ccccc/....yyyyy/....ccccc/....yyyyy/....ccccc/....yyyyyy/....ccccccc/....yyyyyccc/.....ccccccc/......ccccc'],
  ['gnut', 'The Golden Chestnut', 5, 'You nutted.',
    '.....y/....yyy/..yyyyyyy/.yywyyyyyyy/.ywwyyyyyyY/.ywyyyyyyyY/.yyyyyyyyYY/.wYYYYYYYYw/..wwwwwwww/...wwwwww'],
].map(([id, name, rar, flavor, art], i) => ({ i, id, name, rar, flavor, art: art.split('/') }));
const ITEM = Object.fromEntries(ITEMS.map(it => [it.id, it]));
const BY_RAR = RARITY.map((_, r) => ITEMS.filter(it => it.rar === r));

// Monument pieces: id, name, centimetres, e-peen needed to unlock, cost
const PIECES = [
  ['pan', 'Button Pancake',      3,      0,      { butt: 4, bcap: 3 }],
  ['bou', 'Fork Bouquet',        8,      0,      { fork: 4, sprg: 2 }],
  ['tot', 'Sock Totem',          12,     0,      { sock: 5, butt: 2 }],
  ['col', 'Battery Column',      25,     20,     { batt: 5, magn: 1 }],
  ['pyr', 'Duck Pyramid',        40,     50,     { duck: 5, pebb: 4 }],
  ['pil', 'Soup Pillar',         70,     120,    { soup: 4, rcpt: 5, toot: 1 }],
  ['obe', 'Mixtape Obelisk',     120,    300,    { tape: 4, sprg: 3, disc: 2 }],
  ['jud', 'Eyes of Judgment',    250,    600,    { eye: 3, marb: 5, skul: 1 }],
  ['lav', 'Lava Engine',         500,    1500,   { lava: 2, key: 5, trop: 3 }],
  ['cin', 'Cursed Cinema',       1000,   4000,   { vhs: 2, lasr: 2, dice: 4, hat: 2 }],
  ['moo', 'Moon Socket',         4000,   10000,  { moon: 1, skul: 2, mold: 12 }],
  ['tab', 'Crown of the Tab',    10000,  30000,  { crwn: 1, scis: 1, toot: 6 }],
  ['pai', 'The Reunited Pair',   60000,  60000,  { sok2: 1, sock: 1 }],
  ['nut', 'The Chest Nut',       100000, 100000, { gnut: 1, crwn: 1, moon: 1 }],
].map(([id, name, cm, need, cost], i) => ({ i, id, name, cm, need, cost, rar: Math.max(...Object.keys(cost).map(k => ITEM[k].rar)) }));
const PIECE = Object.fromEntries(PIECES.map(p => [p.id, p]));
const GROWTH = 1.12;   // every repeat costs more and stands taller

// centimetres, title, what you are now taller than
const RANKS = [
  [0, 'Peenless', 'nothing at all'],
  [3, 'Grape Rival', 'a grape'],
  [12, 'Mug Class', 'a mug'],
  [30, 'Ruler Ruler', 'a school ruler'],
  [75, 'Knee High', 'a fire hydrant'],
  [180, 'Man Sized', 'a guy named Greg'],
  [300, 'Hoop Dreams', 'a basketball hoop'],
  [550, 'Neck and Neck', 'a giraffe'],
  [1200, 'Pole Position', 'a telephone pole'],
  [2500, 'Whale Watcher', 'a blue whale on its tail'],
  [4600, 'Liberated', 'the Statue of Liberty'],
  [9600, 'Big Bender', 'Big Ben'],
  [14000, 'Pharaoh Enough', 'the Great Pyramid'],
  [33000, 'Eiffel for You', 'the Eiffel Tower'],
  [83000, 'Burj Botherer', 'the Burj Khalifa'],
  [200000, 'Weather Problem', 'most clouds'],
  [885000, 'Everest Ender', 'Mount Everest'],
  [10000000, 'Actual Space Peen', 'the edge of space'],
  [40000000, 'Station Scraper', 'the space station'],
  [38440000000, 'Moon Poker', 'the trip to the Moon'],
];

const BRAGS = [
  ['first', 'Baby\'s First Pop', 'Pop a chest', s => s.popped >= 1],
  ['hund', 'Starter Pack', 'Pop 100 chests', s => s.popped >= 100],
  ['thou', 'Lid Problem', 'Pop 1,000 chests', s => s.popped >= 1000],
  ['tenk', 'Repetitive Strain', 'Pop 10,000 chests', s => s.popped >= 10000],
  ['wait1', 'Oh Right, That Tab', 'Have 200 chests waiting', s => s.maxWait >= 200],
  ['wait2', 'It\'s (539)', 'Have 539 chests waiting', s => s.maxWait >= 539],
  ['wait3', 'Four Digits', 'Have 1,000 chests waiting', s => s.maxWait >= 1000],
  ['sess1', 'Full Shift', 'Keep the tab open 8 hours', s => s.bestOpen >= 8 * 3600e3],
  ['sess2', 'Never Restarting', 'Keep the tab open 3 days', s => s.bestOpen >= 72 * 3600e3],
  ['haul', 'Pop Them All', 'Pop 300 in one go', s => s.bestHaul >= 300],
  ['gold', 'Ooh, Shiny Box', 'Pop a golden chest', s => s.goldPopped >= 1],
  ['epic', 'Purple Drop', 'Find an epic', s => ITEMS.some(i => i.rar === 3 && s.found[i.id])],
  ['lege', 'Orange Drop', 'Find a legendary', s => ITEMS.some(i => i.rar === 4 && s.found[i.id])],
  ['pair', 'Sole Mates', 'Find both socks', s => s.found.sock && s.found.sok2],
  ['shny', 'Sparkle Motion', 'Find a shiny', s => Object.keys(s.shiny).length >= 1],
  ['smsh', 'Smush Hour', 'Smush 50 times', s => s.smushed >= 50],
  ['buil', 'Erector Set', 'Build 25 pieces', s => s.tower.length >= 25],
  ['dres', 'Fashion Week', 'Wear something in every slot', s => Object.keys(SLOTS).every(k => s.gear[k])],
  ['lv20', 'Going Outside Is Level 21', 'Reach level 20', s => s.lvl >= 20],
  ['gira', 'Neck and Neck', 'Out-tall a giraffe', s => s.top >= 550],
  ['eiff', 'Compensating', 'Out-tall the Eiffel Tower', s => s.top >= 33000],
  ['full', 'Hoarder', 'Find all 30 trinkets', s => ITEMS.every(i => s.found[i.id])],
].map(([id, name, how, test]) => ({ id, name, how, test }));

const CHEST_ART = [
  '..oooooooooooooooo..', '.ollmmllllllllmmllo.', 'olwwmmwwwwwwwwmmwwlo', 'owwwmmwwwwwwwwmmwwwo',
  'owwwmmwwwwwwwwmmwwwo', 'odddmmddddddddmmdddo', 'oooooooohhhhoooooooo', 'olllmmlohmmholmmlllo',
  'owwwmmwohkkhowmmwwwo', 'owwwmmwwommowwmmwwwo', 'odddmmdddoodddmmdddo', 'owwwmmwwwwwwwwmmwwwo',
  'owwwmmwwwwwwwwmmwwwo', 'odddmmddddddddmmdddo', 'oooooooooooooooooooo'];
const CHEST_SMALL = [
  '.oooooooo.', 'olmllllmlo', 'owmwwwwmwo', 'oooohhoooo', 'olmlkklmlo', 'owmwwwwmwo', 'odmddddmdo', 'oooooooooo'];
// wood, dark, light, metal, metal highlight. Index 4 is the golden chest.
const CHEST_PALS = [
  ['#986131', '#6f4b2b', '#c27638', '#878ba3', '#ced4da'],
  ['#6f4b2b', '#453624', '#986131', '#ac9846', '#dcd483'],
  ['#576e44', '#445d3e', '#869764', '#8b6d4c', '#cbad91'],
  ['#38657e', '#1b4a56', '#659bb1', '#a8996b', '#c0c497'],
  ['#d3b56a', '#cb9551', '#dcd483', '#bc4042', '#dd90a7'],
];

function paint(rows, pal, outline) {
  const p = outline ? 1 : 0, w = Math.max(...rows.map(r => r.length)), h = rows.length;
  const c = document.createElement('canvas');
  c.width = w + p * 2; c.height = h + p * 2;
  const g = c.getContext('2d');
  const at = (x, y) => { const ch = (rows[y] || '')[x]; return ch && ch !== '.' ? ch : null; };
  if (outline) {
    g.fillStyle = outline;
    for (let y = -1; y <= h; y++) for (let x = -1; x <= w; x++)
      if (!at(x, y) && (at(x - 1, y) || at(x + 1, y) || at(x, y - 1) || at(x, y + 1))) g.fillRect(x + 1, y + 1, 1, 1);
  }
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const ch = at(x, y);
    if (ch) { g.fillStyle = pal[ch]; g.fillRect(x + p, y + p, 1, 1); }
  }
  return c;
}

// Item art centred on a 14 x 14 canvas.
for (const it of ITEMS) {
  const s = paint(it.art, PAL, INK), c = document.createElement('canvas');
  c.width = c.height = 14;
  // trim the empty left margin the drawings are padded with, then centre
  const pad = Math.min(...it.art.map(r => r.search(/[^.]/)).filter(v => v >= 0));
  c.getContext('2d').drawImage(s, Math.floor((14 - (s.width - pad)) / 2) - pad, Math.floor((14 - s.height) / 2));
  it.img = c;
  it.url = c.toDataURL();
}
const CHESTS = CHEST_PALS.map(([w, d, l, m, h]) => {
  const pal = { o: INK, k: INK, w, d, l, m, h };
  return { big: paint(CHEST_ART, pal), small: paint(CHEST_SMALL, pal) };
});
