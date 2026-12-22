KRANG
A lighthouse keeper's laser puzzles on chunky little islands, drawn like a 1990s console game (240 lines,
wobbly textures, jittery vertices, 15-bit colour). Walk the hub, step into a puzzle, push mirrors, glass and
prisms around until every crystal gets exactly the light it wants.
150 puzzles in eleven regions, twelve kinds of things to learn, eleven gates and two lighthouses.
Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat   compiles krang.exe (Visual C++ or g++). Before that it builds and runs obj\verify.exe, which solves
            every puzzle and every gate by brute force and walks the hub from start to finish. After it, the game
            plays itself through to both endings without a window (krang.exe --selftest). Either failing fails the build.
krang_prebuilt.exe   ready to run.

KEYS
arrows / wasd   walk, push
z (or backspace) undo, as far back as you like (on the hub too)
r               reset the puzzle (undo brings it back). On the hub it puts every hub piece back.
h               hint: solves the board from where it is now and points at the next push, or tells you if it
                can no longer be finished. Works in puzzles and in the gates.
tab             on the hub: the chart. Shows how far you are in every region and takes you to any you have reached.
q / e           turn the view a quarter (walking follows the view)
esc             leave the puzzle; on the hub press twice to quit
m               music on/off       f11 or alt+enter  fullscreen
In the hub, walk into a stone pedestal to enter its puzzle.
Every puzzle remembers your fewest moves. Match the fewest possible (the build works it out) and it is "perfect".

THE HUB
Each region is a cluster of islets with a puzzle on each. Solving one raises causeways to its neighbours, so
there is nearly always another way round a puzzle you are stuck on. Behind the last row is the region's gate: a
light puzzle built into the hub itself, using what the region just taught you. Light its crystal and the whole
next region comes up out of the sea. The first lighthouse is past the fourth gate, the last past the eleventh.

THE PIECES
lamp            shines one colour in one direction. Fixed.
crystal         wants exactly the colour on its pedestal. Lights mix: red + blue = magenta, red + green = yellow,
                green + blue = cyan, all three = white. Too much is as bad as too little; a ring on the pedestal
                shows what it is getting. Black crystals want no light at all and flash red when touched.
you             block light too.
THE TWELVE THINGS TO LEARN
mirror  / \     turns light 90 degrees, both faces. Push it.
crate           blocks light. Push it into the sea and it sinks into a bridge you can walk on.
turnstile       a mirror bolted to a pink stone. Walk into it to swing it the other way.
coloured glass  only lets its own colours through (yellow glass = red + green, and so on). Push it.
half mirror     lets light through and turns a copy of it.
prism           red turns left, green goes straight on, blue turns right (left and right as the light travels).
ice             whatever you push onto it slides until something stops it or the ice runs out. You walk normally.
lily            opens, and can be walked on, only while light passes over it. Your own shadow counts, but the
                one under your feet holds. Pieces can't be pushed onto lilies.
shells          come in pairs. Light into one comes out of its twin, still going the same way. Push them.
tow mirror      a mirror on a buoy. Push it like any other, or stand beside it and walk straight away: it follows.
opal            light goes straight through and comes out the next colour round: red to green to blue to red. Push it.
plates, sluices a sluice is a barred gate. All of them open while every brass plate has something standing on it,
                you or a piece. Shut, they stop you, pieces and light.

THE REGIONS
 1 the shore (mirrors, crates, turnstiles)   2 the glasshouse (glass, half mirrors)   3 the prism isles
 4 the reach (everything so far)             5 the frost (ice)                        6 the pond (lilies)
 7 the echo coast (shells)                   8 the harbour (tow mirrors)              9 opal bay
10 the locks (plates and sluices)           11 the deep (everything)
Progress is saved in krang.sav next to the exe (delete it to start over). Saves from the 25-puzzle version still
load: everything you had solved and every gate you had opened stays that way.

SOURCE
src/logic.h     the rules: moving, pushing, towing, sliding, sinking, tracing light, and the breadth-first solver
src/puzzles.h   the 150 puzzles and 11 gates as text (written by forge)
src/levels.h    builds the hub around them: islets, causeways, courtyards, what rises when
src/verify.cpp  build-time check: solves everything (list in obj\solutions.txt), walks the hub, writes src/par.h
src/par.h       the fewest moves for each puzzle (generated)
src/main.cpp    window, input, hub, puzzles, drawing, UI             src/mesh.h   shapes and the 5x7 font
src/render.h    Vulkan: draws at ~240 lines, no AA, blows it up      src/audio.h  synthesised sounds, sea, marimba
src/selftest.h  the game playing itself
shaders/        GLSL: vertex snapping, affine procedural textures, ordered dither. build.bat recompiles them into
                src/spv/ when the Vulkan SDK is installed; otherwise the committed SPIR-V headers are used.
vkheaders/      Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).

HOW THE PUZZLES WERE MADE
src/handmade.h  the 25 originals and their seven gates, laid out by hand; also the names of the rest
src/jobs.txt    what the other 125 (and four gates) should be: board size, pieces, the mechanics that have to matter
                and how hard. Each region climbs from its first job to its last.
src/forge.cpp   searches for them with the solver, throwing out boards where a piece or a mechanic is not needed.
src/forged.txt  what it found.
To search again put the seconds per job in obj\forge.txt and run build.bat (it only looks for jobs without a good
result). Then create obj\emit.txt and run it once more to write src/puzzles.h.

krang.exe --level 5-7 --moves URDR --shot k.png          jumps into a puzzle, plays moves and saves a screenshot.
krang.exe --gates 3 --region 4 [--map] --shot h.png      the same on the hub.
