HEARTWOOD
=========
Cut down the entire forest: 3,007 trees, from saplings to a redwood 3.7 meters through and 92 meters tall. You start with
a hatchet and no money. Every tree pays, and the money buys an axe, a bow saw, wedges, a tree saw and a chainsaw.
Raw C++17 and Vulkan for Windows, no libraries.

Run mee-channel_prebuilt.exe. It needs a graphics card and driver with Vulkan 1.3.


CONTROLS
  Mouse               look
  W A S D, Shift      walk, run
  1 to 5, wheel       hatchet, axe, bow saw, tree saw, chainsaw
  Tab or B            catalog: buy tools
  M                   map of what still stands
  Esc                 rest: settings, title screen
  F11 or Alt+Enter    full screen
  F12                 screenshot into shots\

  Hatchet and axe     hold the left button and swing with the mouse: pull away from the tree to swing back, throw the
                      other way to cut. The slope of the throw is the slope of the cut. If the bit sticks, pull back
  Hand saws           hold the left button and move the mouse left and right. Long strokes cut best
  Chainsaw            hold the left button. W leans on it, S eases off. Lean too hard and the chain stops
  Q                   slant the saw, for the second cut of a notch
  Right button        push the tree. With wedges, and a cut open in front of you: hammer one in
  Hold R              sharpen (move the mouse too), or fill the chainsaw's tank, which costs money
Left-handed swing, mouse speed, sound and the wood view are in the settings. The game saves next to the exe, half-cut
trees included. Saves from before the forest had to go keep their settings only; the old file is copied to .sav.old.


THE JOB
- You are paid by the volume and kind of wood. Thin trees pay a dollar or two, the great redwood tens of thousands.
- Eight trees are marked with a stake. Land one of those on its stake for double pay.
- A tree that another one knocks over counts, but pays half. In thick woods that is still a fast way to clear ground.
- Logs get hauled away once you leave them. Stumps stay.
- Standing under a falling tree costs a doctor's bill.
- The game's test bot reckons about 23 hours for the whole forest, and two and a half to the chainsaw.

FELLING WITH A SAW
- Thin ones: straight through.
- Thick ones: a level cut a third of the way in on the side it should fall to, then Q and a slanted cut down to meet it.
  A wedge of wood comes out. Then a level cut from the other side, level with the notch or a hand higher.
- The strip of wood you leave is the hinge, and it steers. Thicker on one side, and the tree gets pulled to that side.
  The round picture at the bottom left shows the wood that is left, how hard it is working (orange is being torn, blue is
  being crushed) and, as a white dot, where the weight hangs.
- A tree that leans back sits on the blade and pinches it. Push it, or drive wedges into the cut behind the blade.
- A saw needs room to move in the trunk: the bow saw's frame gets in the way and the tree saw is 2.1 meters long. When a
  chainsaw bar doesn't reach across, cut from both sides.

CUTTING WITH AN AXE
- The mouse doesn't move the axe, it tells your arms how hard to pull. Speed has to be built over a long arc. Throw while
  the mark on the trunk is orange; wait at the top and the stroke loses about a fifth.
- Wood is a bundle of fibers. A chip only comes out when they are cut at both ends: one slanted cut from above, one flat
  cut that meets it below.
- The handle is as real as the bit. In a deep narrow hole it hits the sides. The mark turns red where it won't fit.
- Swinging without a break makes you tired. Hitting dirt dulls the edge.


WHAT IS SIMULATED
The lower trunk is a grid of up to 65 million voxels, about a centimeter each. An axe stroke is worked out from the
head's energy, the angle to the grain, the species' hardness and the edge; a saw takes away as much area as its teeth
and your arms, or its engine, can. After each cut the game works out which wood is still joined to which. Whatever hangs
on nothing breaks off and falls. For the rest it solves how the load runs down the fibers. When the weakest place passes
the strength of that species it snaps, one bundle after another, and the tree goes over on what is left.
Weight, height and wood strength are real numbers: the big redwood is about 339 tons. No stroke is ever scaled up. A
better tool cuts better because it is a different tool.


BUILDING
Run build.bat. It uses Visual Studio or its Build Tools, otherwise g++. With the Vulkan SDK installed the shaders in
shaders\ are recompiled into src\spv\, without it the ones already there are used. After compiling it tests itself: a bot
fells trees with every tool, a pretend player goes through the game from the first tree to the ending, the economy is
reckoned for the whole forest, and the window is opened without being shown. If one of those fails, so does the build.
A file called shots.req makes it render a set of pictures into shots\ as well. With the axe on the three biggest trees the
bot only does its first 250 strokes for real and then fells a quick copy; a file called full.req makes it do them all.

  src\tree.h       the wood: cutting, hinge, fall, loose lumps
  src\graph.h      what is joined to what, and what carries what
  src\swing.h      the axe as a weight on two arms
  src\saw.h        saws, wedges, prices
  src\levels.h     the eight marked trees
  src\world.h      land, trail, forest, undergrowth
  src\geom.h, src\gear.h   every shape and leaf, made in code
  src\game.h       the person, tools, money, saving
  src\draw.h, src\ui.h     drawing the world, words and screens
  src\render.h     Vulkan
  src\audio.h      synthesized sound
  src\font_kerf.h  Kerf, the game's own typeface, made of axe cuts
  src\selftest.h, src\tour.h   tests and pictures
