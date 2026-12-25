// features.h - everything the whole game is planned to have, in the order it turns up. Drawn by chart.h, which also writes it down as FEATURES.md.
#pragma once

enum { F_YOU, F_EXP, F_SNOW, F_ROLL, F_BABA, F_PARA, F_GENTOO, F_ME, F_N };
static const char* FROM[F_N] = { "usbTypeF", "Monster's Expedition", "Good Snowman", "Sausage Roll", "Baba Is You", "Patrick's Parabox", "Gentoo Rescue", "Claude" };
struct Feat { const char* name, * what; int from; };
// stage: 0 start, 1 street, 2 to 4 planets, 5 end, 6 not a place. built: how many of the row, from the left, are in the game now. gives: the last one is an upgrade
struct Row { int stage; const char* name, * rule; int doors, built; bool gives; Feat f[8]; };
static const char* STAGES[7] = { "Start", "The street: after 5 deliveries", "First planets, any order: with the step stool", "Second planets, any order: with all four first upgrades", "Third planets, any order: with all four second upgrades", "The end: with everything", "All through the game" };
static const Row ROWS[] = {
    { 0, "Doorstep", "One round planet, only rock and crates", 8, 8, false, {
        { "Round the edge", "Every side is ground", F_YOU }, { "Fill a ditch", "A crate makes good floor", F_ME }, { "Crate over the edge", "It turns the corner with you", F_ME }, { "Down in the ditch", "Push along the bottom of it", F_ME },
        { "Crate as a floor", "Walk on it, push another across", F_EXP }, { "Move a stack", "What stands on a crate rides along", F_YOU }, { "Side of a crate", "Step from it on to a wall", F_ME }, { "Borrowed crate", "Bring one from another door", F_EXP } } },
    { 1, "Home Street", "First, on plain ground, six streets", 64, 5, false, {
        { "Fence", "Between two tiles, nothing gets past", F_YOU }, { "Parcel", "Bring it to the mat, don't lose it", F_YOU }, { "Long crate", "Sticks out over an edge as a bridge", F_YOU }, { "Plate", "Weight switches things", F_ME }, { "Gate", "A fence with a switch", F_YOU } } },
    { 1, "Home Street", "Then metal, light and gravity", 31, 7, false, {
        { "Metal", "Crates drift. So do you, until that is changed", F_YOU }, { "Jump", "Push off where nothing holds you", F_YOU }, { "Laser and eye", "Light switches things", F_YOU }, { "Mirror crate", "Roll it over an edge to turn it", F_ME },
        { "Light bridge, light door", "There or not, as the light says", F_YOU }, { "Gravity panel", "Pulls only while it's on", F_YOU }, { "Splitter", "One beam in, two out", F_ME } } },
    { 1, "Home Street", "What still gets added, on side streets", 6, 0, true, {
        { "This side up", "Edges turn it, so mind the way", F_ME }, { "Wait", "Let the world move without you", F_YOU }, { "Second door", "Another solution, another street", F_EXP }, { "Step stool", "Climb one step", F_YOU } } },
    { 2, "The Hollow", "You are inside, and walls become floor", 24, 0, true, {
        { "Walk up walls", "Right round, over the ceiling", F_YOU }, { "Pipes", "Join bends from the tank to the house", F_ME }, { "Pipes round edges", "Roll a bend to turn it in 3D", F_ME }, { "Leak", "An open end floods what's below", F_ME },
        { "Moss", "You slide, crates stay put", F_YOU }, { "Way outside", "Through a hole, where edges are normal", F_ME }, { "Bell crates", "Space them to play the doorbell tune", F_ME }, { "Ladder", "Two steps up, or flat as a bridge", F_YOU } } },
    { 2, "Dustfall", "Ground that lasts one visit", 24, 0, true, {
        { "Dust", "Crumbles when you step off", F_YOU }, { "Falling pillar", "Push it over, it lies as a bridge", F_EXP }, { "Hard dust", "Lasts two visits", F_ME }, { "Dice", "The number on top must match the plate", F_ME },
        { "One line", "Walk every tile exactly once", F_ME }, { "Spikes", "Stop you, but a crate can cover them", F_YOU }, { "Buried crate", "Crumble the dust to get it out", F_ME }, { "Long jump", "Leap over one or two tiles", F_YOU } } },
    { 2, "The Comet", "Blue ice and floating things", 24, 0, true, {
        { "Ice", "Everything slides until it's stopped", F_YOU }, { "Barrel", "Rolls on its side, stands on its end", F_EXP }, { "Raft", "Two logs side by side. Push off and ride", F_EXP }, { "Current", "Carries what floats, tile by tile", F_YOU },
        { "Sliding customers", "Send each one home to their door", F_GENTOO }, { "Ice block", "Freezes the water it falls into", F_ME }, { "One-way flap", "In, but not back out", F_YOU }, { "Strong arms", "Push two in a row", F_YOU } } },
    { 2, "Snowfall", "NEW PLANET. Loose snow on dark rock", 24, 0, true, {
        { "Snowball", "Grows as it rolls over snow", F_SNOW }, { "Bare ground", "Rolling clears the snow for good", F_SNOW }, { "Stack three", "Big, middle, small, in that order", F_SNOW }, { "Take it apart", "Push the top ball down again", F_SNOW },
        { "Heavy plate", "Only a big one is heavy enough", F_ME }, { "Thin ice", "Holds one thing, breaks under two", F_ME }, { "Hot coals", "Melt a ball down one size", F_BABA }, { "Backpack", "Carry one small thing yourself", F_ROLL } } },
    { 3, "Shadow Side", "Too bright on one side, too hot to stand", 24, 0, true, {
        { "Sunlight", "Burns you. Walk in the shade", F_YOU }, { "Push your shade", "Crates throw a shadow to walk in", F_ME }, { "Shadow picture", "Stack crates until the outline is full", F_ME }, { "Lava", "A crate sinks in and becomes ground", F_YOU },
        { "Burning beam", "Mirrors aim sunlight, wood burns away", F_BABA }, { "Moving sun", "It goes on a little with each step", F_ME }, { "Ghost", "One step closer each time you move", F_YOU }, { "Walking sticks", "Wade through lava, acid and water", F_YOU } } },
    { 3, "Honeycomb", "Amber, honey and things that stick", 24, 0, true, {
        { "Honey", "Crates that touch become one piece", F_ME }, { "Goo", "Holds you for a step", F_YOU }, { "Odd shapes", "Corners, hooks and five-tile pieces", F_YOU }, { "Packing", "Fit them all into the van", F_ME },
        { "Melt apart", "Heat lets a piece come loose", F_BABA }, { "Bees", "Fly straight on, turn round when blocked", F_BABA }, { "Infection", "Eats your trail, one tile a step", F_YOU }, { "Ice cleats", "Stop on ice where you like", F_ME } } },
    { 3, "Wormholes", "In here, out over there", 24, 0, true, {
        { "Wormhole", "In one, out of the other", F_BABA }, { "Turned on the way", "You come out with a new down", F_ME }, { "Light through holes", "Beams go through as well", F_ME }, { "Colored light", "Beams that meet mix their colors", F_ME },
        { "Clone", "Repeats your moves a little later", F_YOU }, { "Copier", "One crate in, two out", F_PARA }, { "Mirrored crate", "Push one, its double goes the other way", F_PARA }, { "Turntable", "Turn a thing where it stands", F_YOU } } },
    { 3, "Customs", "NEW PLANET. All luggage gets checked", 24, 0, true, {
        { "Stamps", "Each face on a pad, exactly once", F_ROLL }, { "Rolling trunk", "Slides from the end, rolls from the side", F_ROLL }, { "Walk on a roller", "It turns under you, the other way", F_ROLL }, { "Umbrella", "Sticks out in front, pushes when you turn", F_ROLL },
        { "Lock and key", "The key crate opens it, both are gone", F_BABA }, { "Luggage belt", "Carries what stands on it", F_BABA }, { "Picky neighbors", "Pets and plants that can't be side by side", F_ME }, { "Swap ticket", "Trade places with a thing you face", F_GENTOO } } },
    { 4, "Clockwork", "A planet cut into brass slices", 24, 0, true, {
        { "Crank", "Turns a slice with all that's on it", F_ME }, { "Turner", "Turns one thing, by switch", F_ME }, { "Gears", "Each one turns its neighbor back", F_ME }, { "Rocks on rails", "Move on one tile with each step", F_ME },
        { "Scales", "One side sinks, the other rises", F_ME }, { "Wires", "Iron crates that touch pass power on", F_ME }, { "Acid", "Eats crates, can't be filled", F_YOU }, { "Stronger arms", "Push three in a row", F_ME } } },
    { 4, "The Drain", "A black hole pulls at everything loose", 24, 0, true, {
        { "The pull", "Loose crates fall one tile each step", F_BABA }, { "Tied crate", "Has its own down, always", F_YOU }, { "Dominoes", "One push, and all have to fall", F_ME }, { "Sinkhole", "One crate fills it, both are gone", F_BABA },
        { "Balloon", "Falls up, and lifts what's on it", F_ME }, { "Bomb", "Blows a hole into the rock", F_GENTOO }, { "Marble run", "Lay the chutes, let go once", F_ME }, { "Grapple hook", "Pull things, or pull yourself", F_YOU } } },
    { 4, "Pole Station", "NEW PLANET. A magnet works, red and blue", 24, 0, true, {
        { "Magnet crate", "Drags iron along behind it", F_GENTOO }, { "Red and blue", "Alike push apart, unlike snap together", F_YOU }, { "Turn the poles", "Over an edge, and it's the other way", F_ME }, { "Magnetic floor", "Holds iron, lets go of wood", F_ME },
        { "Spring", "Sends a pushed crate back", F_GENTOO }, { "Fan", "Blows loose things along a line", F_ME }, { "Stopper", "Whatever slides ends here", F_GENTOO }, { "Remote", "Steer a crate instead of yourself", F_PARA } } },
    { 4, "Twin Stars", "Two suns, two of you", 24, 0, true, {
        { "Two of you", "Both take every step", F_BABA }, { "Out of step", "A wall holds one of you back", F_ME }, { "Twin upside down", "Same key, other floor", F_ME }, { "Both at once", "Two mats, reached in the same step", F_ME },
        { "Lift each other", "You are a thing to push too", F_ME }, { "Constellation", "Star crates in line join up", F_ME }, { "Tipping rock", "The heavy side goes down", F_ME }, { "The second you", "Come along to older rocks", F_ME } } },
    { 5, "The Grand Bazaar", "Two planets on every rock", 24, 0, false, {
        { "Frozen pipes", "Hollow + Comet", F_ME }, { "Snow in the sun", "Snowfall + Shadow Side", F_ME }, { "Honey magnets", "Honeycomb + Pole Station", F_ME }, { "Dice through holes", "Dustfall + Wormholes", F_ME },
        { "Stamps on rails", "Customs + Clockwork", F_ME }, { "Twins at the Drain", "Twin Stars + Drain", F_ME }, { "Three at once", "The last third of the doors", F_ME }, { "Regulars' last jobs", "Old customers, hardest orders", F_YOU } } },
    { 5, "Head Office", "The last door, and what comes after", 1, 0, false, {
        { "The long delivery", "One package, all along Home Street", F_YOU }, { "Rocks you know", "Now you can climb, leap and pull", F_YOU }, { "The end", "Of the story, not of the game", F_YOU }, { "Hardest moons", "Opened by the hidden secret", F_EXP } } },
    { 6, "Everywhere", "Not in one place, but always there", 0, 0, false, {
        { "Return jobs", "A letter, later a parcel, then a pickup", F_YOU }, { "Secret from the start", "Works in minute one, if you knew", F_EXP }, { "Skip the hard ones", "Two thirds of the doors open the way", F_PARA }, { "Journal", "Writes down each rule you found out", F_GENTOO },
        { "Hints in steps", "A nudge first, the answer last", F_GENTOO }, { "Redo", "Next to undo, past a restart too", F_GENTOO }, { "Honors", "Extra goals on doors you've been to", F_GENTOO }, { "Build your own", "A rock editor, checked by the solver", F_GENTOO } } },
};
static const int NROWS = sizeof ROWS / sizeof *ROWS;
