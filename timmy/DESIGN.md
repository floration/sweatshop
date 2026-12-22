# POP TROOP: design plan

Balloons drift down the path toward the camp and its bananas. A troop of monkeys, and the machines they built, pop them.

A tower defense in the tradition of the monkey-and-balloon games: layered balloons on a fixed path, towers with two
upgrade paths. Every name, picture, sound and tune here is our own.

Every item below has a **job** (why it exists) and a **hole** (what it can't do). If two items share both, one goes.
`REVIEW.md` is where this plan gets attacked.

## Pillars

1. **Read it at a glance.** What stops a tower is on the balloon: rivets for metal, stripes for what's inside, a heart
   for regrow, blotches for camo. Only the five plain ones differ by color alone, and nothing is immune among those.
2. **No tower wins alone.** Immunities, camo and blimps, so a one-tower build has to break.
3. **The camp is the health bar.** Every layer that gets through costs a life, and posts and bananas disappear as lives do.
   One balloon costs at most 20 lives and one blimp 50: a slip should hurt, not end the game. Bosses take everything.
4. **The troop built it.** Wood, rope, coconuts, sap and scrap metal. Animals do the aiming, machines do the heavy work.

## Damage types

| Type | Stopped by | Why |
|---|---|---|
| Sharp | Metal | a dart skids off |
| Blast | Black | thick rubber rides out a bang |
| Heat | White | fireproof |
| Cold | Metal | metal doesn't mind the cold |
| Pops anything | nothing | paid for with price or upgrades |

## Balloons

| Balloon | Look | Job |
|---|---|---|
| Red | plain | the unit of measure |
| Blue | plain | slightly faster, two hits |
| Green | plain | three hits, first real pressure |
| Yellow | plain | speed check |
| Pink | plain | fastest plain one, punishes gaps in cover |
| Black | dark rubber | breaks cannon-only builds |
| White | pale rubber | breaks fire-only builds |
| Metal | brushed steel, four rivets | breaks sharp-only builds |
| Striped | black and white bands | holds two black and two white balloons, so it tests mixed damage, and it says so |
| Clay | fired clay, cracks at each quarter, 10 health | first sponge: tests damage per hit, not number of hits |

Special balloons each break one habit. They arrive one at a time from round 12, with a hint the first time.

| Special | Round | Look | Habit it breaks | Answer |
|---|---|---|---|---|
| Decoy | 12 | red with a bullseye, 20 health | trusting towers to aim: they pick it first | tacks, spikes and blasts, which don't aim |
| Slick | 20 | purple, dripping oil | leaning on slows: cold and sap slide off | plain popping power |
| Rocket | 23 | orange, fins and a porthole, 4 health | weak first hits: one lights the fuse and it dashes | one hard hit, or many towers in reach |
| Smoke | 25 | gray in a ring of puffs | camo sight in one spot: its cloud hides others for 2.5 s | camo sight where you pop most |
| Zapper | 26 | dark blue with a bolt | crowding the path: popping it shocks nearby towers for 1.5 s | long range |
| Bubbler | 31 | light blue with bubbles | few big hits: a bubble soaks up one hit of any size | many small hits, acid |
| Medic | 34 | mint with a green cross | slow chip damage: heals and regrows its neighbors | aim at Strong and pop it first |
| Stone | 35 | rock with moss, 20 health | many weak hits: each does 1 less, hits of 1 do half | damage per hit |

Bubbler and Stone ask for opposite things on purpose. A shocked tower can't be shocked again for 5 seconds.

Mods, readable on any of them: **Camo** (green blotches: needs camo sight), **Regrow** (heart-shaped: grows layers back,
punishes chip damage), **Armored** (steel bands: double health on metal, clay and blimps).

Blimps are sea creatures. They point where they are going, and burn holes appear as they wear down.

| Blimp | Look | Job |
|---|---|---|
| Minnow | small, teal | first big single target |
| Jellyfish | coral, trailing tentacles, pink balloons inside | drops pairs of pink balloons as it goes: kill it early or face a crowd |
| Whale | navy blue, tail flukes, a spout | slow, carries 4 Minnows: tests sustained damage |
| Turtle | green shell, flippers | hides in its shell, where only blasts and acid work fully: tests timing and mix |
| Stingray | dark delta wing, jet tail | fast, camo, shrugs off sharp and blast: tests preparation |
| Leviathan | dark red, spines and teeth | carries 4 Whales: the late-game exam |

## Bosses: one lesson each, every 15 rounds

| Round | Boss | Lesson | Mechanic |
|---|---|---|---|
| 15 | Foghorn | spread out | at each quarter of health it sounds its horns, stuns every tower near it, and loses a horn |
| 30 | The Phantom | bring camo sight | vanishes on a timer and scatters camo balloons |
| 45 | The Glutton | kill the escort | swallows nearby balloons to heal |
| 60 | King Helium | mix your damage | changes material each quarter: rubber, metal, blastproof, fireproof |

A boss that reaches the camp ends the game.

## Towers

| Tower | Job | Hole |
|---|---|---|
| Dart Chimp | cheap first pick, scales in groups | metal, low reach |
| Tack Drum | corners and bends | tiny range |
| Boomerang Lemur | crowds in a line, out and back | slow on single targets |
| Coconut Cannon | clumps, metal | black balloons, fast singles |
| Snow Macaque | slows a crowd for others; fully upgraded, the strongest slow | hardly any damage |
| Sap Tamarin | long slow on single targets; fully upgraded, acid or making others hit harder | needs a partner |
| Sniper Baboon | sees the whole map, single big hits | swarms |
| River Gunboat | best value for money, the reward for reading the map | water only; metal and camo until upgraded |
| Crop Duster | cover anywhere, no range | thin damage, wanders |
| Mandrill Mage | bolts hit everything and seek | pricey for its rate; the fire path is stopped by white balloons |
| Spike Mill | last line on the path, stores power between rushes | slow to build up |
| Drum Kit | multiplies neighbors, gives camo sight | does nothing alone |
| Fruit Market | money later for danger now | never pays back late |
| Titan Gorilla | the thing you save for | the price |
| Captain Marmo | one only, levels up by herself, two abilities | cannot be upgraded with cash |

Each animal is picked for the job: tamarins really do feed on tree sap, Japanese macaques live in snow, mandrills already
have a wizard's face, a ring-tailed lemur is easy to spot, and marmosets are tiny, so the captain makes up for it with a big hat.

Upgrades: two paths of four. Both can reach tier 2; only one can go past it. Tier 1-2 fix a weakness, tier 3 changes
how the tower behaves, tier 4 is the late-game version. Every tier adds something you can see on the tower.

A stun is followed by about a second in which the balloon can't be stunned again, so nothing holds it still forever.

## Maps: one idea each

| Map | Idea | Ground |
|---|---|---|
| Jungle Clearing | long path, many pockets: a place to learn | grass, dirt path |
| Copper Canyon | figure eight: the crossing is prime real estate, the tunnel hides balloons | rippled sand, cart track, rock tunnel |
| Blue Lagoon | a long arc around a lagoon: gunboats shine, the middle is far from everything else | beach, boardwalk |
| Frozen Fork | two short trails that merge: hold the merge or split up | snow, packed ice, floes |
| Sunken Temple | long spiral, almost no dry land: every land spot counts | flooded ruins, flagstones |
| Lava Crater | two separate lanes, no water, cramped: covering both is the whole problem | crater floor inside a rim, glowing cracks, lava pits |

## Sound

A jungle band: marimba, wooden flute, brass, plucked bass, congas, shaker. All of it is synthesized while you play.

- Pop: pitch rises with the layer, so a chain plays a little run. It is the most frequent sound, so it is the shortest.
- "Tink" for an immune hit is deliberately dry and unlike a pop: it has to say "this isn't working".
- Special balloons that act have their own sound: a shock, a puff, a bubble, a soft heal, a fizzing fuse.
- Every blimp and boss makes a noise as it enters: engines, a jet, a tearing hull, a real foghorn.
- Losing a life is wood breaking over a low drum. The cannon is drier and shorter, so the two can't be confused.
- Music: a march for the title, three grooves shared between the maps in different keys, speeds and lead instruments, and a
  minor riff for bosses. Between rounds the drums drop out and a flute carries the tune.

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
