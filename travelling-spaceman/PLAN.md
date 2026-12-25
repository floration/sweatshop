# Travelling Spaceman: the plan (draft)

Built so far: the first area, 72 doors (see "The path"). Nothing after it gets built until this is settled. Marks: [yes] decided by usbTypeF, [?] proposed, waiting for an answer.
Details of every zone are in ZONES.md.

**The test lab** (title screen of the game) has a tiny room for every pair of pieces. usbTypeF answers yes, no or maybe per room, and
those answers decide the open points below. INTERACTIONS.md lists every room and what happens in it. Pieces that exist only in the lab
so far, all [?]: snow, thin ice, hot coals, glass floor, rubber, magnetic floor, spring, fan, teleporter, hot sunbeam, ice block,
honey block, glass block, rubber block, sponge, bomb, barrel, balloon, spiked crate. Not in the lab yet: placing the ladder as a bridge,
putting the stool down, the "one cell higher" view on walking sticks, and shapes beyond the long and the corner block.

## The rules that never change

[yes] usbTypeF's own list. If an idea breaks one of these, the idea changes, not the rule.

1. **Grid.** Everything is a tile on a 3D grid, or sits on the line between two tiles.
2. **Time.** One action is one time step, and waiting is an action. Nothing moves unless you act.
3. **No luck.** The same action in the same situation always gives the same result.
4. **Consistent.** Two things always interact the same way. Only a tool, item, effect or equip can change a default behavior or physics.
5. **Visible.** What a thing does, and anything changing it, shows on the thing itself. Never by color alone.
6. **Undo.** Every action can be undone, a reset after failing too.
7. **Always solvable.** You can never enter a level or job you can't finish with what you own.
8. **Nothing lost.** Failing only resets the current level. Upgrades, delivered doors and opened paths are yours for good.
9. **No grind.** No currencies, and never the same solution twice to get further.
10. **Never in the game:** fighting, Baba Is You word rules, Parabox recursion.
11. **Any solution counts.** If the job is done, it's done, however you did it and however many steps it took.
12. **Free to leave.** You can leave a level at any point.
13. **Taught first.** Each new concept is taught in a simple tutorial style level at least once.

### One time step: all at once

[yes] usbTypeF: a step is not a list of events in order, everything in it happens at the same moment. [?] What follows from that:

- Everything decides by what the level looks like when you press the key: you, clones, ghosts, belts, currents, wind, magnets.
- Nothing moves twice in one step. What walked or was pushed isn't carried, blown or pulled in that same step.
- So stepping on to a belt or a raft is one tile, and it carries you from the next step on. A raft waits for whoever steps on it.
- A tile that is being left can be entered in the same step, so you can walk right behind your clone, and a full belt moves as a row.
- If two things are carried to the same tile, neither goes.
- What is set loose drifts until it rests, within the step.
- Plates, switches and light follow once everything has moved. If that takes the ground away under a tied thing, it falls in the
  same step.
- If you or something the job can't do without was lost, the level resets.

[yes] Every action you take with a key is one time step: a walk, push, jump, tool or wait all cost the same.
[?] So a push and the whole drift it causes is one step too, however far it goes.

Undo takes back one whole step, waiting included. Undo and the camera are not actions and take no time.

### Others about

[yes] Clones can push things. Ghosts can't. The infection can't.

- **Clone** [?] - repeats your moves a few steps late. It's solid, stands on plates and pushes like you.
- **Ghost** [?] - steps towards you each time step. Goes through nothing, weighs nothing. Touching you resets the level.
- **Infection** [?] - takes over the tiles you stepped on, one per time step, along your trail. An infected tile is gone for you, and it
  resets the level if it reaches you. Cargo standing on a tile keeps it clean, so a crate is also a wall against it.

## Default behaviors and physics [?]

What holds until a tool, item, effect or equip changes it (rule 4).

"Now" marks what src/sim.h does today, "new" what would have to be built.

**Physics: how the world works, for everything in it**

1. **Solid.** Two things can't be in the same tile. (now)
2. **Faces.** Every face is its own surface, and the face you touch decides what happens. [yes] Not every face is ground. (new:
   today a whole tile is one material)
3. **Holding.** Ground holds what's on it: rock, the top of a crate, hard light and gravity panels that are on. Houses and
   empty space don't. Metal holds him but not cargo [yes], moss holds cargo but not him [yes]. (him on metal is new: today he drifts too)
4. **Gravity** belongs to each thing. **Free** is the default: ground holds it on any side. **Tied** [yes]: it has one direction that
   is down, and only ground on that side holds it. (free now, tied new)
5. **Drifting.** A free thing that is pushed and not held keeps going straight until it passes over ground, which catches it, or hits
   something, which it lands on. (now)
6. **At rest stays at rest.** If the ground under a free thing goes away it hangs there until something moves it. A tied thing falls
   at once. (free now, tied new)
7. **Edges.** A free thing goes round the corner and turns with it. A tied thing falls. (free now, tied new)
8. **Lost.** What leaves the level is gone until undo or reset. (now)
9. **Light** goes straight. Anything solid stops it, you included. Mirrors turn it, pink glass splits it. (now)
10. **Switches.** Eyes want light, plates want anything standing on them. A color is on when all its eyes and plates are satisfied. (now)

**Behavior: what he can do without tools**

1. Walk one tile, on any ground, round any edge. (now)
2. Push one thing one tile, and step after it. (now)
3. Jump straight up, only where nothing holds him. (now)
4. Wait. (new)
5. He can't: pull, push two things in a row, climb a step, turn a thing on the spot, jump off ground, stop on ice, walk on liquid.
6. On metal he walks, round edges too [yes]. [?] He can't jump off it, it holds him like ground does. Flying starts from
   moss, where nothing holds him. (new)
7. A move that's blocked does nothing and takes no time. (now)

**Riding along**

[yes] What stands on a thing rides along when that thing moves. (built, in all levels. Everything was solved again after it, and
Fuse Box had to be replaced.)

[?] The details:

- A rider is whatever is held by that thing, on any of its sides, and whatever is held by the rider in turn. You ride like cargo does.
- Standing next to it isn't riding: each thing is held by one floor only.
- A stack still counts as one thing to push. "Two in a row" is about what's in front, not what's on top.
- Going round an edge the whole stack turns with it. A drifting or falling thing takes its riders along.
- A rider that has no room is left behind, and the thing under it moves on. A low ceiling scrapes the top crate off. Left behind,
  a free rider hangs there and a tied one falls.
- A rider in front of the push that has no room blocks the push instead, because it's in the way.

### The grounds

[yes] The list: regular ground, metal, ice, dust, lava, acid, water, spikes, goo, probably some others. Regular ground is the
default and may have any color or texture. [yes] What each does to you, a crate and a package:

- **Regular ground** - holds everything. Whatever it looks like on a planet, it never looks like one of the others.
- **Metal** - [yes] you walk on it as normal, everything else slides. Cargo keeps going straight, off the edge and into space.
- **Moss** - [yes] you slide, nothing else does. The mirror image of metal. [?] Wet and slimy:
  boots slip on it, a heavy crate squashes it flat and stays put. You keep going straight, off the edge and into space, and you can
  jump off it. Cargo stands on it as on regular ground. Clones slide like you. Looks: thick, wet, shiny green.
- **Ice** - [yes] everything slides, you included. It holds, but nothing stops on it. You and cargo slide on, round edges too, until other ground or something in the way.
  Something that slides all the way round to where it began stops there, so a ring of ice can't go on forever.
- **Dust** - holds, once. When what stands on it leaves, the whole tile crumbles away.
- **Goo** - holds and sticks. It also stops anything sliding. Getting out takes one extra step or push: the first pulls loose, the
  second moves.
- **Spikes** - you: the level resets. Package: bursts. Crate: rests on top unharmed, and you can walk over it.
- **Lava** - you: the level resets. Package: burns. Crate: sinks in and turns to stone, flush with the ground, so that tile is regular
  ground from then on.
- **Acid** - you: the level resets. Crate and package: eaten. The acid stays, so it can't be bridged.
- **Water** - you: the level resets, he can't swim. Crate and package: float, with their top flush with the ground, so you can step on.
  A current carries what floats one tile per time step, riders too.

Liquids lie one tile deep in the rock. Whatever is pushed onto one goes in. Losing a package always resets the level.
Walking sticks cross all three liquids and goo, but not spikes.

- **Belt** (probably yes) - moves what's on it one tile per time step, the way its arrows point.

Not grounds [yes], but still in the game some other way [?]:

- **Sunlight** is light, not ground. It falls from one side on everything, burns you, and stops at whatever is in the way.
- **Turner** is a machine, like eyes and plates: a turntable set in the rock, worked by a switch, that turns what stands on it a quarter.

### Edges: things between two tiles

[yes] Railings are in, and rule 1 was changed for them. Whatever moves still fills a tile and moves tile by tile, only things that stay
put sit on a line.

- **Railing** [yes] - nothing on the ground crosses that line: not you, not cargo, not something sliding. It's low, so light passes over it,
  and so does whatever rides on top of a crate, and you on walking sticks.
- On the rim of a rock it closes that edge: no going round it, and nothing slides off there.
- [yes] The same family: **gate** (a railing a switch opens), **one-way flap** (lets things through in one direction).

### The blocks [?]

A block isn't one of a long list, it's put together from five choices. Learn the choices once and you can read any block:
**material, faces, what's inside, gravity, shape.** The plain crate is: wood, six regular faces, nothing inside, free, one tile.
Whatever isn't listed works like the plain crate. A level uses blocks with one or two choices changed, not five.

**1. Material** - how it moves, and what it leaves in a liquid

- **Wood** - [yes] the plain crate. One push, one tile. Lava turns it to ground, water floats it, acid eats it.
- **Stone** - too heavy to push without strong arms. Sinks in lava and water, both turn to ground there. Acid eats it.
- **Metal** - its faces are metal: you can walk on it, cargo on top slides. Carries current to metal it touches. Sinks in lava and
  water and leaves a metal tile. Acid eats it.
- **Ice** - slides on any ground but goo until something stops it. Its faces are ice too. Light goes through. In water it freezes that
  tile to ice, in lava both turn to ground.
- **Honey** - sticks to every crate it touches, and they move as one from then on. Lava melts the honey crate and frees the others.

**2. Faces** - any face can be any of the grounds: spikes, moss, goo, a belt and so on. It turns with the block. What counts for
sliding is the floor a thing stands on, not the face it stands with. Pushing against a spiked face resets the level.

**3. What's inside** - at most one thing

- **Mirror** (now), **pink glass**, splits light (now), **tinted glass**, colors light, **pipe**, bend, straight or T.

**4. Gravity**

- **Free** (now), **tied**: its down never changes, **magnet**: its down is one of its faces and rolls along.

**5. Shape**

[yes] Long blocks are in, and usbTypeF is open to other shapes such as pentominoes. [?] How any shape works:

- It's one solid piece. A push moves all of it one tile, or nothing if any tile of it is blocked.
- It's held as long as one of its tiles stands on ground that holds it. So it can stick out over an edge, and that's a bridge.
- Once none of its tiles has ground, it swings round the edge as a whole. Lying flat it ends up flat on the next side. Standing up it
  ends up sticking out sideways like a shelf. If there's no room for the swing, the push is blocked.
- Pushing never turns it on the spot. Two things turn it: a turner, and going round a corner of the rock. Over three sides that meet
  in a corner and back to where it began, it has turned a quarter. That's only possible in 3D.
- Pushing never stands it up either. It stands when it drifts end first into something and lands on it.
- Each of its tiles counts by itself for plates, light and ground. Crates stuck together with honey follow these same rules.

Sets, from easy to hard:

- **Long** (2) and **straight three** and **corner** (3) - bridges and hooks, on any rock from the first planets on.
- **The seven Soma pieces** (3 or 4 tiles, some of them bent in all three directions) - together they make a 3x3x3 cube. The big Packing
  puzzle: collect the pieces on one planet, then pack them into the van.
- **Pentominoes** (12 pieces of 5) - need room, so only on large planets. For packing floors and filling outlines.

**The package** is its own thing: cardboard, always with a "this side up" face. Burns in lava, bursts on spikes, eaten by acid, floats.
Losing it resets the level.

Cut: glass crate that breaks (needs counting tiles). Spiked and heavy crates are now a face and a material.

### Zones that need care

- **The Drain** pulls crates off heavy floor. Fix: its crates are tied, and their down is the black hole. You are free.
- **Balance** (a rock tips and everything drifts) has to be a visible effect on the whole rock, or be dropped.
- **Water currents** carry things one tile per time step, so they may run in a full circle and you can wait for the right moment.
- **The Hollow** lets you walk up walls, which rock never does. Fix: its inside is curved at the corners, and it's that
  curve you walk up. A square step stops you there like everywhere.

## What you do

[yes] A mailman in space, going door to door (usbTypeF, 2026-12-24: "a mailman fits better than a salesperson"). In the game since then:
cap, mailbag, a mailbox at every door, and his mail is ninety years late because the bag was lost behind a radiator.

Right now every level has the same goal: stand on the doormat and hand over a letter. Crates are only tools. [?] The proposal is that
every door is a job, and there are five kinds:

1. **Letter** - get yourself to the door. What the game has now.
2. **Parcel** - get the right parcel onto the doormat, the right way up. Going round an edge turns a parcel, so "this side up" is a puzzle.
3. **Pickup** - get a parcel from the door out to the carpet. A parcel job backwards, with the way out as the problem.
4. **Hookup** - what came in the mail needs power. Bring the laser to the house.
5. **Moving day** - the customer wants to live somewhere else. Push the whole house to its new lot.

Letter, Parcel and Pickup are the bread and butter [yes], the other two are for variety. The door shows which kind it is before you start.

### Customers come back

[yes] The same door grows with you. First it's just a letter. Later, with an upgrade, you have to deliver a package there. Later still,
with more upgrades, you pick a package up from them and take it with you somewhere else.

[?] How it works:

- Same rock every time, set up again for each visit. Knowing the ground already is part of the fun, the new job makes it a new puzzle.
- Each visit needs an upgrade the last one didn't, and opens something new when it's done.
- The package from a pickup is real cargo. On every rock along the way it arrives on the carpet with you, and you have to get it to
  the next carpet too. So rocks you know turn into new puzzles, because now two things have to get across.
- A trip is 2 to 4 rocks long. Put the package down at any carpet and it waits there, so a trip can't be ruined.
- The house changes: lit windows after the letter, then the delivered thing stands in the garden, then the lights are on for a regular.
- The mailbox flag (in the game: up until the first letter has come) goes up again when a customer has a new job and you own what it takes. The map shows the same flag.
- [yes] The number of jobs differs per door. Many have one, some two or three, and a few have more than three.
- The few with more are the regulars: named customers, one or two per planet, with 4 to 6 jobs that run through the whole game and
  tell a small story. Hookup and Moving day belong mostly to them. Their last job is among the hardest on that planet.
- Jobs don't have to come in the order letter, parcel, pickup. A door can start with a parcel, or be a pickup only.

## Puzzle types to build with [?]

Lasers fit because you solve a second puzzle by pushing crates, and because rolling a mirror round an edge turns it.
What follows was picked by that same test: made of things you push, and better in 3D than flat.

1. **Pipes** - crates with a bend, a straight or a T inside. Join them from the tank to the house. Rolling one over an edge turns it.
2. **Shadow pictures** - a lamp shines at a wall with an outline on it. Stack crates so their shadow fills it. Two lamps, two walls, one stack.
3. **Colored light** - tinted crates color a beam, and beams that meet mix. An eye wants one color only.
4. **Wiring** - metal crates carry current when they touch. Reach the house without touching the wrong wire.
5. **Gears** - gear crates turn their neighbors. Drive the lift the right way round; round an edge the turning changes direction.
6. **Dice** - numbered faces. The number on top has to match the plate, so how a crate got there matters.
7. **Packing** - odd-shaped cargo that has to fit a delivery van exactly, in 3D.
8. **Marble run** - set up ramps and chutes, then let a ball go once. It falls towards whichever floor pulls it.
9. **Dominoes** - tall crates that knock each other over, round corners and over edges. One push, and all of them have to fall.
10. **One line** - every tile of a plot has to be walked exactly once, going round all its sides.
11. **Constellations** - star crates in sight of each other are joined by a line. Make the pattern on the door, without lines crossing.
12. **Picky neighbors** - parcels, plants and pets that can't stand next to each other. Logic first, then the pushing to get there.
13. **Balance** - a rock that tips over towards its heavier side, and then everything loose drifts that way.
14. **Sound** - bell crates ring when a wave reaches them. Space them so they play the customer's doorbell tune.

## Upgrades

[yes] You upgrade yourself during the trip, so places that had one solution get more, which opens more paths.
Rotating objects, step stool, portable ladder, grapple hook, long jump, walking sticks and strength are usbTypeF's.

Today's rules are: push one thing, never pull, never climb a step, only jump where nothing holds you. Each upgrade breaks
exactly one of them. [?] What each one does:

1. **Step stool** - carry it, put it down, climb one step. It's a thing on the ground, so it can also block, bridge or get lost.
2. **Turntable** - turn a crate on the spot. Mirrors, pipes, dice and "this side up" all change.
3. **Strong arms** - push two in a row. Later three.
4. **Walking sticks** - [yes] walk through lava, acid and other liquids. [?] They work like stilts: you stand one cell higher, so you
   can't push what's on the ground, and you can't go round an edge on them.
5. **Long jump** - leap a gap of one or two cells from heavy floor.
6. **Ladder** - climb two or three steps, or lay it flat as a bridge. You have to go back and pick it up.
7. **Grapple hook** - reel yourself to something heavy, or reel something light to you. The first way to pull, so it comes late.

Rules for them [?]:

- Two kinds. Body upgrades (strong arms, long jump, walking sticks) and tools you place or use (stool, ladder, turntable, hook).
- Carry two or keep everything: usbTypeF says it depends on how well the world can be designed. So design for keeping everything,
  and fall back to two only if a small test area shows it doesn't hold. What makes keeping everything work:
  - Most upgrades move you, not the package. You can jump a gap or wade through lava, the package can't. Later jobs stay hard.
  - Every upgrade has a clear limit: a gap too wide, a step too high, no edges on sticks, no footing for the hook on metal.
  - Upgrades get in each other's way: on sticks you can't push, a placed ladder blocks a push.
  - Places are built around two or three upgrades together, not one obstacle per upgrade like a lock and its key.
  - The solver plays each job with every set of upgrades you could own by then, and reports any that skip the puzzle.
- Every door can be done with what you own when you first get there. Nobody has to go back to get on.
- [yes] New solutions lead somewhere new. That is the point of upgrades. A rock's second door opens its own carpet, to places
  the first door never leads to. The first door doesn't have to stay hard for letters, because its later jobs are the new challenge.
- [?] Where a second door leads: a side street of new rocks, a shortcut between planets, another way into a planet, or an upgrade.
- [?] A second door is visible from the first visit, clearly out of reach, so you remember it when you get the right upgrade.
- [?] The map shows doors you have seen but not reached, so going back is never a search.
- One upgrade per planet, from its last customer. The next planets are built with it in mind.
- These replace the old "samples" idea. Its magnet boots aren't needed, he walks on metal by default. In their place: **ice cleats**,
  you walk on ice and stop where you like, cargo still slides.

## Liquids

[yes] Lava, acid and other liquids you can't walk through without the walking sticks. What each one does is under "The grounds".

They cling to every side of a rock, so a river can run right round it. Lava also glows, and lasers pass over all of them.

## The path

1. **Doorstep** - built. usbTypeF asked for a beginner area based on the bare mechanics. It replaces Sales School (6 small rocks in a row).
   One planet, 8 doors on its six sides, only rock and crates, open in any order. 5 deliveries open the way on. What each door teaches:
   - Front Lawn: walking, and what a mat is for
   - Over the Edge: the other sides are ground too
   - Mind the Gap: a crate fills a ditch
   - Step Up: a crate goes over the edge as well, and makes a step
   - The Ditch: you can climb into a ditch and push the crate along it
   - Double Wide: a crate can be pushed over another crate
   - The Penthouse: two ways up. Move a stack in one piece, or walk from the side of a crate on to a wall
   - Out of Reach: no crate of its own. The one from Step Up can be brought round. Works from the first minute, if you know how
   - Drifting and jumping are no longer taught here. The first metal rocks of Home Street do that.
2. [yes] **The first area** - built. usbTypeF: "begin with a total area of 60-80 levels that only uses default ground, boxes, packages,
   switches, 2 long blocks, and fences". 72 doors: Doorstep (8), then Home Street on small rocks. Read as: long blocks are two tiles long.
   - Regolith Row (6): crates and edges. Was there before
   - Picket Lane (10): fences
   - Parcel Park (11): parcels, never with a fence, because you can come here before you have seen one
   - Long Acre (11): long crates, some with fences
   - Gatehouse Green (11): plates and gates. Gates are fences that open, because without metal and light there was nothing else to switch
   - The Sorting Yard (15): all of it. Opens after one certain door in each of the three streets before, so nothing in it is new.
     usbTypeF: "crate on a crate should exist in the sorting yard more; maybe not more puzzles but longer and more creative puzzles". So every
     level there is impossible without stacking (a crate that only fills a ditch doesn't count) or without carrying something on a crate
   - A lost parcel: the step is taken back, like when he gets lost himself. "This side up" isn't in yet
3. [?] **The rest of Home Street** - the 31 older doors with metal, light and gravity panels. They now come after the Sorting Yard.
4. [?] **First planets**, in any order - The Hollow, Dustfall, The Comet.
5. [?] **Second planets**, in any order - Shadow Side, Honeycomb, Wormholes.
6. [?] **Third planets**, in any order - Clockwork, The Drain, Twin Stars.
7. [?] **The Grand Bazaar** - everything mixed.
8. [?] **Head Office** - moves here from the end of Home Street. The last door.
9. [?] **After the end** - the hidden secret opens the hardest moons.

- [yes] Each zone has its own special thing and 20 to 30 levels. The Hollow (inside) and Dustfall (blocks that fade) are usbTypeF's.
- [yes] Larger planets as well as rocks. [?] One zone is one planet, with small rocks as its moons.
- [?] About two thirds of a planet's doors earn its upgrade. All three upgrades of a group open the next one, so later planets
  can count on them, and the hardest third of the doors is never in the way.

### Planet by planet [?]

Each one: its rule, the puzzle type that lives there, the liquid, the upgrade it gives, and what that opens on ground you know.

- **Home Street** - no special rule. First deliveries. Gives the **step stool**. Opens: raised doors on Home Street itself, so
  the very first upgrade shows straight away that going back pays off.

First planets (you have the stool):
- **The Hollow** - walls become floor, you walk round the inside. Pipes. Gives the **ladder**, which is also how you climb out of the
  hole to the outside. Opens: the high houses on Home Street, and the outside of the Hollow.
- **Dustfall** - floor crumbles behind you. Dice, since you can't roll a crate back over dust. Gives the **long jump**.
  Opens: rocks next to Home Street that never had a carpet.
- **The Comet** - crates slide on ice. Water, with currents, on its sunny side. Gives **strong arms**. Opens: doors blocked by two
  crates in a row, from Doorstep on.

Second planets (plus ladder, long jump, strong arms):
- **Shadow Side** - sunlit ground burns, you walk in shadows. Shadow pictures. Lava. Gives the **walking sticks**.
  Opens: the far banks of every river you passed, and a boat-less way across the Comet's water.
- **Honeycomb** - touching crates stick together. Packing. Goo. Gives **ice cleats**. Opens: places on the Comet you could
  only ever slide past.
- **Wormholes** - in one hole, out of another, turned. Colored light. Gives the **turntable**. Opens: laser, pipe and dice rocks with
  a second way to line them up.

Third planets (plus sticks, cleats, turntable):
- **Clockwork** - cranks turn slices of the planet. Gears. Acid. Gives **stronger arms** (three in a row).
- **The Drain** - loose crates fall towards the black hole with each step. Dominoes. Gives the **grapple hook**.
  Opens: something on nearly every planet, because it's the first time you can pull.
- **Twin Stars** - two of you, moving together. Balance. Gives no upgrade: the second spaceman is the reward, and a few old rocks
  have a second carpet where he can stand.

The end:
- **The Grand Bazaar** - no new rule, everything combined. Your regulars have their stalls here, and their last jobs start here.
- **Head Office** - one long delivery instead of one hard rock: a package from the Bazaar back along Home Street, across rocks you
  know from the first hour, to the last door.
- **After the end** - the hardest moons.

### Everything, place by place [?]

usbTypeF found the first chart short on features and asked for more: from the games they named, and own ideas like pipes. The full list
is FEATURES.md, drawn in shots/path_plan.png and path_plan2.png. All three are made from src/features.h, which goes before the
planet texts above where they differ. New in it:

- One more planet in each group: **Snowfall** (gives the backpack), **Customs** (the swap ticket), **Pole Station** (the remote).
  So each group has four upgrades, and all four open the next group.
- Eight things for each place, one new one about every third door, so each can be taught by itself (rule 13).
- Nothing in it rewrites rules with words or puts rooms into boxes. From Baba Is You and Patrick's Parabox only how objects behave.

What shots/path_levels.png shows about the older doors:

- Heavy Sleeper is meant to teach gravity panels, but can be done without them.
- Only one level has a light door. Jumping is only needed in three, all on Zero Street.

### Going back

- A return trip never takes longer than a minute: from the map you can jump to any carpet you have stood on.
  Only while carrying a package do you have to go rock by rock.
- Each new upgrade opens about ten places at once, spread over at least two older areas.

- [?] Ten planets first, about 250 levels on top of the 103. The other zones in ZONES.md wait until those are good.

## Features for the whole game

- [yes] Second doors: another solution on the same ground, mostly reached with an upgrade, leading somewhere new
- [?] Playable hints instead of "next move"
- [yes] Silly story scenes at turning points, and he talks to you. First version built (src/story.h): 14 scenes, his mother calls,
  the boss only turns up at the end. usbTypeF's idea; who calls and every line are proposals
- [?] Notebook of what you have found out
- [?] Honors on finished doors
- [?] Redo
- [?] A secret that works from the first minute (Out of Reach on Doorstep is a small one)

## Not doing

- [yes] Changing rules by pushing words (Baba Is You)
- [yes] Recursion, boxes inside boxes (Patrick's Parabox)
- [yes] Door outlines that stay on
