# GRIM TROOP: design plan

Something breathed into the balloons, and now they drift down the path toward the camp. A troop of monkeys, and the
machines they built, let it out again.

A tower defense in the tradition of the monkey-and-balloon games: layered balloons on a fixed path, towers with two
upgrade paths. Every name, picture, sound and tune here is our own.

Every item below has a **job** (why it exists) and a **hole** (what it can't do). If two items share both, one goes.
`REVIEW.md` is where this plan gets attacked.

## Pillars

1. **Read it at a glance.** What stops a tower is on the balloon: rivets for iron, stripes for what's inside, a heart
   for the undying, mold for the shrouded. Only the five plain ones differ by color alone, and nothing is immune among those.
2. **No tower wins alone.** Immunities, shrouds and beasts, so a one-tower build has to break.
3. **The camp is the health bar.** Every layer that gets through costs a life, and posts and bananas disappear as lives do.
   One balloon costs at most 20 lives and one beast 50: a slip should hurt, not end the game. Bosses take everything.
4. **The troop built it.** Wood, rope, powder, sap and scrap iron. Animals do the aiming, machines do the heavy work.

## Names

Dark, but never at the cost of knowing what a thing does.

- The seven plain-skinned balloons keep their color in the name (Blood Red, Pitch Black), because hints and tips speak in colors.
- A special balloon's name says its trick: a Censer smokes, a Warden wards, a Scapegoat takes the blame.
- Tower names keep the animal or the machine. Terms are the same everywhere: shrouded and true sight, undying, ironclad, beasts.
- Easy, Normal and Hard stay as they are.

The code still uses the older, plainer names; they are in the tables below.

## Damage types

| Type | Stopped by | Why |
|---|---|---|
| Sharp | Iron | a dart skids off |
| Blast | Pitch Black | thick hide rides out a bang |
| Fire | Bone White | burned once already |
| Cold | Iron | iron doesn't mind the cold |
| Pops anything | nothing | paid for with price or upgrades |

## Balloons

| Balloon | In code | Look | Job |
|---|---|---|---|
| Blood Red | RED | plain | the unit of measure |
| Drowned Blue | BLUE | plain | slightly faster, two hits |
| Rot Green | GREEN | plain | three hits, first real pressure |
| Bile Yellow | YELLOW | plain | speed check |
| Raw Pink | PINK | plain | fastest plain one, punishes gaps in cover |
| Pitch Black | BLACK | dark hide | breaks cannon-only builds |
| Bone White | WHITE | pale hide | breaks fire-only builds |
| Iron | METAL | pitted iron, four rivets | breaks sharp-only builds |
| Convict | STRIPED | black and white bands | holds two black and two white balloons, so it tests mixed damage, and it says so |
| Grave Clay | CLAY | fired clay, cracks at each quarter, 10 health | first sponge: tests damage per hit, not number of hits |

Special balloons each break one habit. They arrive one at a time from round 12, with a hint the first time.

| Special | In code | Round | Look | Habit it breaks | Answer |
|---|---|---|---|---|---|
| Scapegoat | DECOY | 12 | red with a bullseye, 20 health | trusting towers to aim: they pick it first | nails, stakes and blasts, which don't aim |
| Ichor | SLICK | 20 | purple, dripping | leaning on slows: cold and sap slide off | plain popping power |
| Hellfuse | ROCKET | 23 | orange, fins and a porthole, 4 health | weak first hits: one lights the fuse and it dashes | one hard hit, or many towers in reach |
| Censer | SMOKE | 25 | gray in a ring of smoke | true sight in one spot: its cloud hides others for 2.5 s | true sight where you pop most |
| Stormheart | ZAPPER | 26 | dark blue with a bolt | crowding the path: popping it shocks nearby towers for 1.5 s | long range |
| Warden | BUBBLER | 31 | light blue, wards floating on it | few big hits: a ward soaks up one hit of any size | many small hits, rot |
| Plague Doctor | MEDIC | 34 | pale with a green cross | slow chip damage: heals and regrows its neighbors | aim at Strong and pop it first |
| Gravestone | STONE | 35 | rock with moss, 20 health | many weak hits: each does 1 less, hits of 1 do half | damage per hit |

Warden and Gravestone ask for opposite things on purpose. A shocked tower can't be shocked again for 5 seconds.

Mods, readable on any of them: **Shrouded** (moldy blotches: needs true sight), **Undying** (heart-shaped: grows layers
back, punishes chip damage), **Ironclad** (iron bands: double health on iron, clay and beasts).

Beasts are things from the deep. They point where they are going, and burn holes appear as they wear down.

| Beast | In code | Look | Job |
|---|---|---|---|
| Gravefin | MINNOW | small, teal | first big single target |
| Medusa | JELLY | coral, trailing tentacles, pink balloons inside | sheds pairs of pink balloons as it goes: kill it early or face a crowd |
| Dirge Whale | WHALE | navy blue, tail flukes, a spout | slow, carries 4 Gravefins: tests sustained damage |
| Crypt Turtle | TURTLE | green shell, flippers | hides in its shell, where only blasts and rot work fully: tests timing and mix |
| Night Ray | STINGRAY | dark delta wing, jet tail | fast, shrouded, shrugs off sharp and blast: tests preparation |
| Leviathan | LEVIATHAN | dark red, spines and teeth | carries 4 Dirge Whales: the late-game exam |

## Bosses: one lesson each, every 15 rounds

| Round | Boss | In code | Lesson | Mechanic |
|---|---|---|---|---|
| 15 | The Doomhorn | FOGHORN | spread out | at each quarter of health it sounds its horns, stuns every tower near it, and loses a horn |
| 30 | The Phantom | PHANTOM | bring true sight | vanishes on a timer and scatters shrouded balloons |
| 45 | The Glutton | GLUTTON | kill the escort | swallows nearby balloons to heal |
| 60 | The Hollow King | KING | mix your damage | changes skin each quarter: hide, iron, blastproof, fireproof |

A boss that reaches the camp ends the game.

## Towers

| Tower | In code | Job | Hole |
|---|---|---|---|
| Cutthroat Chimp | DART | cheap first pick, scales in groups | iron, low reach |
| Torment Wheel | TACK | corners and bends | tiny range |
| Reaper Lemur | RANG | crowds in a line, out and back | slow on single targets |
| Grave Cannon | CANNON | clumps, iron | black balloons, fast singles |
| Rime Macaque | SNOW | slows a crowd for others; fully upgraded, the strongest slow | hardly any damage |
| Blight Tamarin | SAP | long slow on single targets; fully upgraded, rot or making others hit harder | needs a partner |
| Deadeye Baboon | SNIPER | sees the whole map, single big hits | swarms |
| Ferryman | BOAT | best value for money, the reward for reading the map | water only; iron and shrouds until upgraded |
| Carrion Flyer | PLANE | cover anywhere, no range | thin damage, wanders |
| Mandrill Warlock | MAGE | bolts hit everything and seek | pricey for its rate; the fire path is stopped by white balloons |
| Stake Mill | MILL | last line on the path, stores power between rushes | slow to build up |
| War Drums | DRUMS | multiplies neighbors, gives true sight | does nothing alone |
| Black Market | FRUIT | money later for danger now | never pays back late |
| Dread Gorilla | TITAN | the thing you save for | the price |
| Captain Marrow | HERO | one only, levels up by herself, two abilities | cannot be upgraded with cash |

Each animal is picked for the job: tamarins really do feed on tree sap, Japanese macaques live in snow, mandrills already
have a warlock's face, a ring-tailed lemur is easy to spot, and marmosets are tiny, so the captain makes up for it with a big hat.

Upgrades: two paths of four. Both can reach tier 2; only one can go past it. Tier 1-2 fix a weakness, tier 3 changes
how the tower behaves, tier 4 is the late-game version. Every tier adds something you can see on the tower.

A stun is followed by about a second in which the balloon can't be stunned again, so nothing holds it still forever.

## Maps: one idea each

| Map | Idea | Ground |
|---|---|---|
| Bonewood Clearing | long path, many pockets: a place to learn | dead grass, dirt path, bones |
| Bleeding Canyon | figure eight: the crossing is prime real estate, the tunnel hides balloons | rippled red sand, cart track, rock tunnel |
| Drowned Lagoon | a long arc around a lagoon: the Ferryman shines, the middle is far from everything else | beach, boardwalk |
| Widow's Fork | two short trails that merge: hold the merge or split up | old snow, packed ice, floes |
| Sunken Crypt | long spiral, almost no dry land: every land spot counts | flooded ruins, flagstones |
| Hellmouth | two separate lanes, no water, cramped: covering both is the whole problem | crater floor inside a rim, glowing cracks, lava pits |

## Sound

- Pop: pitch rises with the layer, so a chain plays a little run. It is the most frequent sound, so it is the shortest.
- "Tink" for an immune hit is deliberately dry and unlike a pop: it has to say "this isn't working".
- Special balloons that act have their own sound: a shock, a puff, a ward closing, a soft heal, a fizzing fuse.
- Every beast and boss makes a noise as it enters: engines, a jet, a tearing hull, a real foghorn.
- Losing a life is wood breaking over a low drum. The cannon is drier and shorter, so the two can't be confused.
- The end of a round is two strokes of a church bell. A round starts with two drums and a war horn.

## Music

Written for a crypt, synthesized while you play: pipe organ, a choir, low strings, lute, horns, a tolling bell and war
drums, all in one stone hall. Everything is in a minor key.

| Tune | Where | Character |
|---|---|---|
| Procession | Bonewood Clearing, Widow's Fork | slow march, carrying something heavy |
| Half step | Bleeding Canyon, Sunken Crypt | Phrygian: the note above home never lets go |
| Waltz for the dead | Drowned Lagoon, Hellmouth | in three: slow in the water, fast over the fire |
| Boss | every boss | a gallop that opens with the shape of the Dies irae, a chant from the Middle Ages |
| Hymn | title | a great organ, nobody in the pews |

The tune passes between lute, choir and horns each time round. Between rounds the drums stop and one voice sings alone.

## Look

Gritty 90s dark fantasy, like a prerendered model on a CD-ROM, after its neighbor Chest-nut.

- Every shape is a signed distance field inflated into a lump of clay, iron, wood, bone or stone. One warm lamp at the top
  left lights all of it, so everything belongs to the same room.
- A second pass dithers the picture onto a fixed 128-color palette with faint scanlines. That is what ties it together.
- Balloons keep the most saturated colors and grounds are nearly black: what you must react to is what you see first.
  Towers stand in a little lamplight, because dark fur on dark ground disappears.
- Menus are burnt parchment in braided stone frames with a gilt edge, buttons are stained stone in rusty bronze.
- Your lives are a skull full of blood that drains as balloons get through.
- The font, "Rootcarve", is drawn for this game: Roman capitals with cut serifs, small capitals instead of lowercase.

## How balance is checked

The game plays itself without a window: four mixed builds on every map and difficulty, and single-tower builds on three
maps. The bots buy from a fixed list and never react, so they are a floor for what a person can do. The goals:

- Easy: a sensible mix wins. Normal: some mixes win on most maps. Hard: a fixed list should usually lose.
- No single tower wins Normal.

The current numbers are in `REVIEW.md`; a self-test build writes fresh ones to `test_results\balance.txt`.
