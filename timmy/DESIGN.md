# TIMMY: design plan

Timmy turns eight. The party balloons come alive and drift toward his cake. His toys pick up sharp things.

A tower defense in the tradition of the monkey-and-balloon games: layered balloons on a fixed path, toys with two
upgrade paths. Everything drawn, named and scored here is our own.

Every item below has a **job** (why it exists) and a **hole** (what it can't do). If two items share both, one goes.
`REVIEW.md` is where this plan gets attacked.

## Pillars

1. **Read it at a glance.** Every balloon has its own silhouette or print, never only a color.
2. **No toy wins alone.** Immunities, sneaky balloons and blimps, so a one-toy build has to break.
3. **The cake is the health bar.** Every layer that gets through takes a bite, and slices disappear as the bites add up.
   One balloon takes at most 20 bites and one blimp 50: a slip should hurt, not end the game. Bosses take everything.
4. **It's a kid's room.** Objects are toys, places are places in the house, sounds could come out of a toy box.

## Damage types

| Type | Stopped by | Why |
|---|---|---|
| Sharp | Foil | A tack skids off mylar |
| Blast | Confetti | A bang only shuffles the confetti |
| Heat | Water balloon | Obvious to anyone who has seen water |
| Cold | Foil | It is already cold and shiny |
| Zap / Blunt | nothing | Paid for with price or upgrades |

## Balloons

| Balloon | Look | Job |
|---|---|---|
| Red | plain | the unit of measure |
| Blue | one white band | slightly faster, two hits |
| Green | polka dots | three hits, first real pressure |
| Yellow | star print | speed check |
| Pink | heart shape | fastest plain one, punishes gaps in cover |
| Confetti | clear with paper bits | breaks cannon-only builds |
| Water | wide teal drop, half full of dark water, no string | breaks fire-only builds |
| Foil | silver star | breaks sharp-only builds |
| Twisty | balloon dog | opens into confetti and water at once, so it tests mixed damage |
| Pinata | paper donkey, 10 HP | first sponge: tests damage per hit, not number of hits |

Mods, readable on any of them: **Sneaky** (see-through, dashed outline: needs sight), **Patched** (a bandage:
grows layers back, punishes chip damage), **Taped** (gray tape: double HP on foil, pinatas and blimps).

| Blimp | Job |
|---|---|
| Whoopee | first big single target; raspberry when it goes |
| Bouncy Castle | slow, carries 4 Whoopees: tests sustained damage |
| Screamer | fast, sneaky, shrugs off sharp and blast: tests preparation |
| Parade Float | carries 4 Castles: the late-game exam |

## Bosses: one lesson each, every 15 rounds

| Round | Boss | Lesson | Mechanic |
|---|---|---|---|
| 15 | Bingo the Clown | spread out | at each quarter of health, honks and stuns every toy near him |
| 30 | Madame Zeppelina | bring sight | vanishes on a timer and scatters sneaky balloons |
| 45 | Count Inflato | kill the escort | inhales nearby balloons to heal |
| 60 | King Helium | mix your damage | changes skin each quarter: rubber, foil, confetti, water |

A boss that reaches the cake ends the game.

## Toys

| Toy | Job | Hole |
|---|---|---|
| Army Guy | cheap first pick, scales in groups | foil, low reach |
| Jack-in-the-Box | corners and bends | tiny range |
| Yo-Yo | crowds in a line, out and back | slow on single targets |
| Pop Cannon | clumps, foil | confetti, fast singles |
| Snow Globe | slows a crowd for others; fully upgraded, the strongest slow | hardly any damage |
| Glue Stick | long slow on single targets; fully upgraded, itch damage or making others hit harder | needs a partner |
| Telescope Teddy | sees the whole map, single big hits | swarms |
| Rubber Duck | best value for money, the reward for reading the map | water only; foil and sneaky balloons until upgraded |
| Paper Plane | cover anywhere, no range | thin damage, wanders |
| Magic Bunny | bolts hit everything and seek | pricey for its rate; the fire path is stopped by water balloons |
| Brick Box | last line on the path, stores power between rushes | slow to build up |
| Boombox | multiplies neighbors, gives sight | does nothing alone |
| Lemonade Stand | money later for danger now | never pays back late |
| Wind-Up Rex | the thing you save for | the price |
| Timmy | one only, levels up by himself, two abilities | cannot be upgraded with cash |

Upgrades: two paths of four. Both can reach tier 2; only one can go past it. Tier 1-2 fix a weakness, tier 3 changes
how the toy behaves, tier 4 is the late-game version. Every tier adds something you can see on the toy.

A stun is followed by about a second in which the balloon can't be stunned again, so nothing holds it still forever.

## Maps: one idea each

| Map | Idea |
|---|---|
| Play Rug | long road, many pockets: a place to learn |
| Train Table | figure eight: the crossing is prime real estate, the tunnel hides balloons |
| Backyard | a long arc around a kiddie pool: ducks shine, the middle is far from everything else |
| Kitchen Counter | two short doors that merge: hold the merge or split up |
| Bathtub | long spiral, almost no dry land: every land spot counts |
| Attic | two separate lanes, no water, cramped: covering both is the whole problem |

## Sound

Toy instruments only: glockenspiel, toy piano, kazoo, tuba, snare.

- Pop: pitch rises with the layer, so a chain plays a little run. It is the most frequent sound, so it is the shortest.
- "Tink" for an immune hit is deliberately dry and unlike a pop: it has to say "this isn't working".
- Every blimp and boss makes a noise as it enters. A few share one: Bingo and the Parade Float both honk, for example.
- Losing cake is a gulp, up then down. The cannon is a higher, shorter thump, so the two can't be confused.
- Music: a waltz for the title, three marches shared between the maps in different keys and leads, a minor tune for bosses.

## Look

Vector shapes drawn as signed distance fields, so it is sharp at any window size. One light from the top left, one dark
plum outline. Grounds stay muted so balloons and shots own the saturated colors. The font, "Frosting", is piped
strokes like writing on a cake, drawn for this game.

## How balance is checked

The game plays itself without a window: four mixed builds on every map and difficulty, and single-toy builds on three maps.
The bots buy from a fixed list and never react, so they are a floor for what a person can do. The goals:

- Easy: a sensible mix wins. Normal: some mixes win on most maps. Hard: a fixed list should usually lose.
- No single toy wins Normal.

The current numbers are in `REVIEW.md`; a self-test build writes fresh ones to `test_results\balance.txt`.
