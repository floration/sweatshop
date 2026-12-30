# Night Shift (working title)

You run the night desk for a small city. In front of you is a map full of little lights. The phone rings, something has gone wrong somewhere, and you fix it. **Every kind of puzzle is somebody's job:** the warehouse is sokoban, the gas company is minesweeper, the cable crew draws lines.

Lots of puzzle games in one, where the menu has a reason to exist.

## What usbTypeF decided

- Combine many puzzle types in one game, but not like Islands of Insight ("basically just a sloppy menu").
- A bunch of ideas shoved into a single space is weird. **A menu is fine, with a reason.**
- Each type has variants that evolve, in the spirit of 14 Minesweeper Variants.
- Types get space according to how deep they really are. Sokoban is clearly the deepest. Tower of Hanoi is not its equal.
- Difficulty that isn't tedium.
- Grids may be big when the idea needs it.
- Lasers belong inside sokoban.
- Who's-the-liar logic is too weak to be a type of its own.
- 5 to 10 puzzles per variant, plus combined variants, for a few hundred in total.
- Dark theme, with operand's medium poly geometric models and simple textures.

Everything else here is a proposal.

---

# Step 1: the first version

**The question it answers:** does going from job to job feel like working in one city, or like switching between three games?

## What's in it

The desk, the map, the phone, and three jobs with 36 puzzles. Each job follows the same pattern: learn rule A, learn rule B, then both at once.

**Warehouse, 18 (sokoban)**
| Set | Puzzles | Rule |
|---|---|---|
| Plain | 3 | push crates to their spots |
| Freezer room | 5 | on ice, things slide until something stops them |
| Loading door | 5 | a beam holds the door shut, and a crate *or you* can block it |
| Both | 5 | sliding things through beams |

**Gas company, 9 (minesweeper)**
| Set | Puzzles | Rule |
|---|---|---|
| Old pipes | 3 | leaks always come in pairs, side by side, and pairs never touch |
| New meter | 3 | numbers count the leaks seen in a straight line in four directions, buildings block the view |
| Both | 3 | |

**Cable crew, 9 (lines)**
| Set | Puzzles | Rule |
|---|---|---|
| Phone lines | 3 | connect the pairs, no crossing |
| Districts | 3 | the cable cuts the board into areas, and each area must hold the right things |
| Both | 3 | |

## The desk

- The map is the menu. A light blinks, the phone rings, someone tells you in one or two sentences what's wrong.
- About three calls are open at a time, from different jobs. You choose, and you can drop one and come back.
- Zoom from the map right into the place, without a loading screen or a level list in between.
- Solving it changes the map: that block lights up, the truck drives off, the caller goes to bed.
- One night is about six puzzles, with a small thing at the end that ties them together.
- Callers can be wrong ("the leak is on *their* side of the street"). That's a clue you have to judge, never a puzzle type of its own.

## Rules for every puzzle

1. It has one "oh!" that fits in a sentence. If nobody can write that sentence, it gets cut.
2. The new rule must break an old habit. If it can be solved while ignoring the rule, it isn't a real use of it.
3. Once you know the answer, carrying it out is quick. In the warehouse, click a spot and he walks there.
4. The grid is as big as the idea needs. Try cutting off a row: if the puzzle stays just as good, leave it off.
5. Logic boards have exactly one answer and never need a guess.
6. Unlimited undo and restart. No timer, no move limit, no stars.
7. A new rule is shown by the first small puzzle, not by a text box.

## It works if

- you finish a call and pick the next one without thinking "now I'm in the other game"
- at least one person has a favorite job, and it isn't the same one for everybody
- at least one puzzle in each "both" set makes you laugh or swear
- after 36 you want to know what the elevator company's problem is

**If it fails:** if the desk feels like a level list, fix the desk before making more puzzles. If one job is always skipped, replace that job, not the city.

## Order of work

1. The shared parts (next section) with plain blocks for graphics.
2. Warehouse, because it's the backbone.
3. Gas company with its solver, then Cable crew.
4. The desk and the map.
5. usbTypeF plays it and says which puzzles are boring.
6. Then the real style goes on everything. (One picture of it is made at the very start, see Style.)

---

# How it's built so it can grow

**One shell, many jobs.** Every job plugs into the same small set of things: load a puzzle, take input, draw, undo, "is it solved?", and what to change on the map afterward. The desk, saving, sound, undo and menus never know what kind of puzzle is running. Adding a job must not touch the others.

**Rules as switches.** Inside a job, each variant is one rule that can be turned on for a puzzle. Combined variants are two switches on, not new code. Write every rule from the start as if another one could be active too.

**Puzzles are text.** Each one has a permanent name (`warehouse/ice/03`), its rules, the board, the caller's lines and the "oh!" sentence. Progress is saved by name, never by number, so puzzles can be added, moved or cut without breaking a save. (Travelling Spaceman and ggscapes both had trouble with things saved by position.)

**Two solvers.**
- *Moving things* (warehouse, later trains and sliding blocks): searches moves. Gives the shortest solution, and proves a puzzle can't be done without its rule.
- *Logic* (gas, sudoku, districts): works like a person, step by step. Proves there's one answer without guessing, and rates a board by its hardest step instead of its size.

Both also search for new boards. Choosing the good ones stays a human job.

**Already in the repo:** `../krang` (mirrors and beams, 150 puzzles, a verifier), `../travelling-spaceman` and `../banban` (sokoban search and solvers), `../long-ladder` (one key, one step, solver-proven levels), `../fillitup` (packing, rated by a solver). Copy what's useful, never edit those projects, and don't reuse their puzzles.

---

# From step 1 to the full game

| Step | Adds | Puzzles so far, about |
|---|---|---|
| 1 | Desk, map, Warehouse, Gas, Cable | 36 |
| 2 | The rest of the variants for those three | 200 |
| 3 | Elevator repair (programming) | 250 |
| 4 | Hospital schedule (sudoku), sharing the logic solver | 300 |
| 5 | The rest of the combined variants | 400 |
| 6 | Small places, one-off calls, the full story | 450 |

Each step is a complete, playable game, and each one waits for usbTypeF's verdict on the one before.

## The five jobs

**Warehouse: sokoban, 15 variants, about 105 puzzles**
ice, holes you fill, long crates, rolling crates, stacking and climbing, sticky crates, pulling, two workers, floor that breaks behind you, conveyor belts, buttons and doors, beams, mirror crates, scanned labels, carrying something long

**Gas company: minesweeper, 10 variants, about 60**
- *where the leaks are:* one in every 2x2, pairs, a snake, all connected, no three in a row, the same number per row
- *what numbers mean:* off by one, run lengths, line of sight, number of groups

These are close to rules from 14 Minesweeper Variants. The rules are fine as inspiration, but make our own boards and aim to replace some with rules that only make sense in this city. usbTypeF may add ideas from the second game.

**Elevator repair: programming, 8 variants, about 48**
few slots, loops, sensors, remembering one number, reusable routines, two elevators at once, calls coming in while it runs, a broken part. One program has to work for every case the building throws at it.

**Hospital schedule: sudoku, 9 variants, about 45**
killer, thermometer, arrow, German whispers, renban, sandwich, anti-knight, fog, chaos construction. No plain sudoku, ever. Start on small grids with a twist.

**Cable crew: lines, 6 variants, about 36**
pairs, splitting into areas, fill every tile, loops with clues, crossings, limited cable. Wide rather than deep, so stop when it runs dry.

**Combined variants:** about 26 good pairs with 4 puzzles each.

**Small places, about 6 each:** sliding blocks (parking garage), train sorting (rail yard), packing (moving company), dividing land (building lots), ciphers (telegraph), crosswords (newspaper), scheduling (airport).

**One-off calls, about 10 in all:** pouring colors, river crossing, cracking a safe, gears, balancing weights, Lights Out, tuning a piano, finding the fake.

**Never:** Tower of Hanoi, jigsaws, spot the difference, untangling.

These numbers are ceilings. A variant with five good puzzles in it gets five.

## Jobs grow into each other

The city changes, so the work changes. It's never "ice version", it's winter and the freezer door broke.

- Parking garage → ferry dock (first on is last off) → loading the ferry, which is packing
- Gas leaks → leaks along pipes → shutting valves to steer the gas, which is lines
- Switchboard → party lines → the same map becomes the bus routes
- Hospital wards nobody remembers the borders of → dividing land

On the map, lines appear between places as this happens. It starts as separate lights and ends as one city.

**Possible time scale:** each chapter is ten years later, 1955 to 1995. New technology changes the jobs, some disappear, and the callers get older with you.

## Getting through it

- Finishing about half of a job's current puzzles opens the next thing. Someone who hates sudoku still sees the end.
- The rest stays on the map for people who love that job.
- Now and then a big night ties several jobs together: the main bursts, the garage floods, a train has to move.
- A few huge boards, like downtown's cables, sit there for several nights and are done bit by bit.

---

# Style

**usbTypeF's choice:** a dark theme with operand's 3D model style: medium poly, geometric shapes, textures that aren't super detailed.

Everything below is a proposal for how to get there.

## Shapes and surfaces

- Buildings, trucks, crates and people are made of clean solid shapes: boxes with cut-off edges, tapered blocks, cylinders, pipes, sawtooth roofs. Enough parts that you can tell what everything is, and no tiny clutter.
- Surfaces are one plain color with soft, blotchy grain. operand does this with a little noise in the shader and four materials: paint, bare metal, glass, glowing. Add wet asphalt and ice, and stop there.
- No photo textures, no scratches or dirt maps, no tiny lettering.
- Copy operand's modeling tools (`src/mold.h`) and start from its `shaders/mesh.frag`. `../long-ladder` already uses the style on a puzzle grid.

## Dark

- It's always night. Ground, walls and roofs are charcoal, slate and deep blue-green, never pure black, so shapes still read.
- Color comes from light: windows, streetlamps, signs, headlights, beams. **Bright means it matters.** If something glows, it's part of the puzzle or somebody is awake.
- Panels and text boxes are dark too, with one warm accent.
- Dark, not grim. It should feel like being the only one awake, not like a horror game.

Each job gets its own light, on the map and inside the puzzle:

- **Warehouse:** warm amber work lamps, pale blue ice, red beams
- **Gas company:** green gauges, leaks as a sickly yellow-green glow
- **Cable crew:** the cables light up as you connect them, each pair in its own color *and* with its own end shape
- **Elevator repair:** white shaft lights
- **Hospital:** soft teal

Color is never the only clue. Every important thing also has its own shape.

## The map

The city is a dark model seen from above, built from the same pieces as the puzzles. Unsolved blocks are dark with one blinking light. Go to a job and the camera flies down, the roof lifts off, and the puzzle is inside. Every solved call switches a block's windows on, so the city gets brighter as you play.

## Not a copy of operand

Same way of building, different place: no sand, space sky, soldiers or team-colored bases. This is an ordinary city with wet streets, water towers, vans and people in work clothes. It gets its own font.

## Watch out for

- **Readability.** The floor grid, walls, crates and goals must be obvious in the darkest corner. Test: shrink a screenshot to a quarter and make it gray, and you should still be able to tell them apart.
- **Lights.** operand's shaders are built around one sun plus at most 16 small lights, and only the sun casts shadows. A night city needs many more. Let windows and distant lamps simply glow, and save real lights for what's near the camera. One soft moonlight can cast the shadows.

## First picture, before any other art

One scene in two views: a corner of the dark city from above, and the freezer room puzzle with its roof off. Make it in the real renderer. If usbTypeF likes it, everything else follows it.

---

# House notes

- Windows, C++17 and Vulkan, no external libraries, laid out like the other games here.
- An original hand-made font, not Determination.
- Models are built in code with operand's tools, since that's the look usbTypeF asked for. Check each one up close: in Tall Order, crude ones built from simple shapes were rejected.
- Everything in one step moves at the same time, and animation runs on time, not on frames.
- Mouse for everything, keys as well for the warehouse.
- Keep long searches in the background and easy on the PC.
