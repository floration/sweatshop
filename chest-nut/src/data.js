// Everything you can find, build and brag about.
// Colors: only ones from tools/palette.txt. The build stops on any other.
const RARITY = [   // back: what is behind it in the bag, under it on the ground and at the top of its description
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

// id, name, rarity, flavor. The picture is art/i_<id>.png. The ids are what save files use, so
// they never change, even where a different thing goes by that id now.
const ITEMS = [
  ['fork', 'Free Hay', 0, 'Technically it is wheat. Nobody checked.'],
  ['sock', 'Left Bookend', 0, 'The right one is out there somewhere.'],
  ['batt', 'Empty Bottle', 0, 'Someone got here first.'],
  ['butt', 'Spare Cog', 0, 'Whatever it came out of is broken now.'],
  ['rcpt', 'Long Receipt', 0, 'One gum. Four feet of coupons.'],
  ['pebb', 'Questionable Toadstool', 0, 'Do not lick it again.'],
  ['bcap', 'Broken Heart', 0, 'Sorry, try again.'],
  ['mold', 'Blank Sign', 0, 'It means nothing.'],

  ['duck', 'Someone\'s Beer', 1, 'They are coming back for it.'],
  ['key', 'Big Key', 1, 'Opens nothing. The chests were unlocked.'],
  ['marb', 'Cloudy Crystal Ball', 1, 'It sees another chest within the minute.'],
  ['sprg', 'Useless Lock', 1, 'It had one job.'],
  ['tape', 'Angry Quill', 1, 'Per my last scroll.'],
  ['dice', 'Floor Steak', 1, 'Five hour rule.'],
  ['soup', 'Mystery Potion', 1, 'The label says POTION?'],

  ['toot', 'Big Ruby', 2, 'Tastes like glass.'],
  ['disc', 'Stuck Hourglass', 2, 'You have been here a while.'],
  ['eye', 'Map of Here', 2, 'You are here. That is all it knows.'],
  ['hat', 'Pocket Anvil', 2, 'Goodbye, pocket.'],
  ['trop', 'Tiny Trophy', 2, 'For participation in being alive.'],
  ['magn', 'Shot Heart', 2, 'Cupid was aiming for someone else.'],

  ['skul', 'Some Guy\'s Skull', 3, 'He is not using it.'],
  ['lava', 'Loose Fire', 3, 'Put it back.'],
  ['lasr', 'Bit of Lightning', 3, 'Struck twice. Kept the receipt.'],
  ['vhs', 'Forever Icicle', 3, 'Has not melted since you opened the tab.'],

  ['scis', 'Dragon Head', 4, 'The rest is still looking for it.'],
  ['moon', 'An Actual Star', 4, 'They want it back.'],
  ['crwn', 'Actual Crown', 4, 'King of leaving tabs open.'],

  ['sok2', 'The Other Bookend', 5, 'It was in a chest this whole time.'],
  ['gnut', 'A Smaller, Better Chest', 5, 'It was inside the chest. You nutted.'],
].map(([id, name, rar, flavor], i) => ({ i, id, name, rar, flavor, img: pic('i_' + id), url: url('i_' + id) }));
const ITEM = Object.fromEntries(ITEMS.map(it => [it.id, it]));
const BY_RAR = RARITY.map((_, r) => ITEMS.filter(it => it.rar === r));

// Monument pieces: id, name, centimetres, e-peen needed to unlock, cost
const PIECES = [
  ['pan', 'Heartbreak Machine',  3,      0,      { butt: 4, bcap: 3 }],
  ['bou', 'Locked Haystack',     8,      0,      { fork: 4, sprg: 2 }],
  ['tot', 'Bookend Totem',       12,     0,      { sock: 5, butt: 2 }],
  ['col', 'Column of Empties',   25,     20,     { batt: 5, magn: 1 }],
  ['pyr', 'Beer Garden',         40,     50,     { duck: 5, pebb: 4 }],
  ['pil', 'Potion Pillar',       70,     120,    { soup: 4, rcpt: 5, toot: 1 }],
  ['obe', 'Overdue Obelisk',     120,    300,    { tape: 4, sprg: 3, disc: 2 }],
  ['jud', 'Tower of Bad Omens',  250,    600,    { eye: 3, marb: 5, skul: 1 }],
  ['lav', 'Illegal Bonfire',     500,    1500,   { lava: 2, key: 5, trop: 3 }],
  ['cin', 'Weather Machine',     1000,   4000,   { vhs: 2, lasr: 2, dice: 4, hat: 2 }],
  ['moo', 'Star Socket',         4000,   10000,  { moon: 1, skul: 2, mold: 12 }],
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
  ['pair', 'Shelf Respect', 'Find both bookends', s => s.found.sock && s.found.sok2],
  ['shny', 'Sparkle Motion', 'Find a shiny', s => Object.keys(s.shiny).length >= 1],
  ['smsh', 'Smush Hour', 'Smush 50 times', s => s.smushed >= 50],
  ['buil', 'Erector Set', 'Build 25 pieces', s => s.tower.length >= 25],
  ['dres', 'Fashion Week', 'Wear something in every slot', s => Object.keys(SLOTS).every(k => s.gear[k])],
  ['lv20', 'Going Outside Is Level 21', 'Reach level 20', s => s.lvl >= 20],
  ['gira', 'Neck and Neck', 'Out-tall a giraffe', s => s.top >= 550],
  ['eiff', 'Compensating', 'Out-tall the Eiffel Tower', s => s.top >= 33000],
  ['full', 'Hoarder', 'Find all 30 trinkets', s => ITEMS.every(i => s.found[i.id])],
].map(([id, name, how, test]) => ({ id, name, how, test }));
