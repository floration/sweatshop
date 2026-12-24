# Travelling Spaceman: the plan (draft)

No new levels get built until this is settled. Marks: [yes] decided by usbTypeF, [?] proposed, waiting for an answer.
Details of every zone are in ZONES.md.

## What you do

[yes] A travelling salesman in space, going door to door. usbTypeF likes delivering packages, as the idea of the game or as one type of level.

Right now every level has the same goal: stand on the doormat. Cases are only tools. [?] The proposal is that every door is a job,
and there are five kinds:

1. **Sale** - get yourself to the door. What the game has now.
2. **Delivery** - get the right parcel onto the doormat, the right way up. Going round an edge turns a parcel, so "this side up" is a puzzle.
3. **Pickup** - get a parcel from the door out to the carpet. A delivery backwards, with the way out as the problem.
4. **Hookup** - the customer bought something that needs power. Bring the laser to the house.
5. **Moving day** - the customer wants to live somewhere else. Push the whole house to its new lot.

Sale, Delivery and Pickup are the bread and butter [yes], the other two are for variety. The door shows which kind it is before you start.

### Customers come back

[yes] The same door grows with you. First it's just a sale. Later, with an upgrade, you have to deliver a package there. Later still,
with more upgrades, you pick a package up from them and take it with you somewhere else.

[?] How it works:

- Same rock every time, set up again for each visit. Knowing the ground already is part of the fun, the new job makes it a new puzzle.
- Each visit needs an upgrade the last one didn't, and opens something new when it's done.
- The package from a pickup is real cargo. On every rock along the way it arrives on the carpet with you, and you have to get it to
  the next carpet too. So rocks you know turn into new puzzles, because now two things have to get across.
- A trip is 2 to 4 rocks long. Put the package down at any carpet and it waits there, so a trip can't be ruined.
- The house changes: a sold sign, then the delivered thing stands in the garden, then the lights are on for a regular.
- A mailbox flag goes up when a customer has a new job and you own what it takes. The map shows the same flag.
- [yes] The number of jobs differs per door. Many have one, some two or three, and a few have more than three.
- The few with more are the regulars: named customers, one or two per planet, with 4 to 6 jobs that run through the whole game and
  tell a small story. Hookup and Moving day belong mostly to them. Their last job is among the hardest on that planet.
- Jobs don't have to come in the order sale, delivery, pickup. A door can start with a delivery, or be a pickup only.

## Puzzle types to build with [?]

Lasers fit because you solve a second puzzle by pushing cases, and because rolling a mirror round an edge turns it.
What follows was picked by that same test: made of things you push, and better in 3D than flat.

1. **Pipes** - cases with a bend, a straight or a T inside. Join them from the tank to the house. Rolling one over an edge turns it.
2. **Shadow pictures** - a lamp shines at a wall with an outline on it. Stack cases so their shadow fills it. Two lamps, two walls, one stack.
3. **Colored light** - tinted cases color a beam, and beams that meet mix. An eye wants one color only.
4. **Wiring** - metal cases carry current when they touch. Reach the house without touching the wrong wire.
5. **Gears** - gear cases turn their neighbors. Drive the lift the right way round; round an edge the turning changes direction.
6. **Dice** - numbered faces. The number on top has to match the plate, so how a case got there matters.
7. **Packing** - odd-shaped cargo that has to fit a delivery van exactly, in 3D.
8. **Marble run** - set up ramps and chutes, then let a ball go once. It falls towards whichever floor pulls it.
9. **Dominoes** - tall crates that knock each other over, round corners and over edges. One push, and all of them have to fall.
10. **One line** - every tile of a plot has to be walked exactly once, going round all its sides.
11. **Constellations** - star cases in sight of each other are joined by a line. Make the pattern on the door, without lines crossing.
12. **Picky neighbors** - parcels, plants and pets that can't stand next to each other. Logic first, then the pushing to get there.
13. **Balance** - a rock that tips over towards its heavier side, and then everything loose drifts that way.
14. **Sound** - bell cases ring when a wave reaches them. Space them so they play the customer's doorbell tune.

## Upgrades

[yes] You upgrade yourself during the trip, so places that had one solution get more, which opens more paths.
Rotating objects, step stool, portable ladder, grapple hook, long jump, walking sticks and strength are usbTypeF's.

Today's rules are: push one thing, never pull, never climb a step, only jump where nothing holds you. Each upgrade breaks
exactly one of them. [?] What each one does:

1. **Step stool** - carry it, put it down, climb one step. It's a thing on the ground, so it can also block, bridge or get lost.
2. **Turntable** - turn a case on the spot. Mirrors, pipes, dice and "this side up" all change.
3. **Strong arms** - push two in a row. Later three.
4. **Walking sticks** - [yes] walk through lava, acid and other liquids. [?] They work like stilts: you stand one cell higher, so you
   can't push what's on the ground, and you can't go round an edge on them. (Keeping your feet on bare metal moves to magnet boots.)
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
  the first door never leads to. The first door doesn't have to stay hard for sales, because its later jobs are the new challenge.
- [?] Where a second door leads: a side street of new rocks, a shortcut between planets, another way into a planet, or an upgrade.
- [?] A second door is visible from the first visit, clearly out of reach, so you remember it when you get the right upgrade.
- [?] The map shows doors you have seen but not reached, so going back is never a search.
- One upgrade per planet, from its last customer. The next planets are built with it in mind.
- These replace the old "samples" idea. Its spring and magnet boots can come back as extra upgrades.

## Liquids

[yes] Lava, acid and other liquids you can't walk through without the walking sticks. [?] Each one treats cargo differently:

- **Lava** - burns up parcels. A sample case sinks and cools into a stepping stone, so it costs you the case.
- **Acid** - eats metal and leaves everything else alone. Push a metal case in and it's gone, which is sometimes what you want.
- **Water** - cases float on it and a current carries them along, round edges too.
- **Goo** - whatever goes in stays stuck until something pushes it from behind.

They cling to every side of a rock, so a river can run right round it. Lava also glows, and lasers pass over all of them.

## The path

1. [yes] **Sales School** - 6 doors, as it is.
2. [?] **Home Street** - the 37 doors there are now, on small rocks. Some become deliveries. Teaches everything that holds everywhere.
3. [?] **First planets**, in any order - The Hollow, Dustfall, The Comet.
4. [?] **Second planets**, in any order - Shadow Side, Honeycomb, Wormholes.
5. [?] **Third planets**, in any order - Clockwork, The Drain, Twin Stars.
6. [?] **The Grand Bazaar** - everything mixed.
7. [?] **Head Office** - moves here from the end of Home Street. The last door.
8. [?] **After the end** - the hidden secret opens the hardest moons.

- [yes] Each zone has its own special thing and 20 to 30 levels. The Hollow (inside) and Dustfall (blocks that fade) are usbTypeF's.
- [yes] Larger planets as well as rocks. [?] One zone is one planet, with small rocks as its moons.
- [?] Two of three planets finished open the next group, and about two thirds of the doors finish a planet, so nobody gets stuck.
- [?] Ten planets first, about 250 levels on top of the 43. The other zones in ZONES.md wait until those are good.

## Features for the whole game

- [yes] Second doors: another solution on the same ground, mostly reached with an upgrade, leading somewhere new
- [?] Playable hints instead of "next move"
- [?] Notebook of what you have found out
- [?] Honors on finished doors
- [?] Redo
- [?] A secret that works from the first minute

## Not doing

- [yes] Changing rules by pushing words (Baba Is You)
- [yes] Recursion, boxes inside boxes (Patrick's Parabox)
- [yes] Door outlines that stay on
