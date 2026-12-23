HEARTWOOD
=========
One axe, eight trees. You walk into a forest with a hand axe, start on a birch as thick as your wrist and finish on a
redwood 3.7 meters through and 92 meters tall. Raw C++17 and Vulkan for Windows, no libraries.

Run mee-channel_prebuilt.exe. It needs a graphics card and driver with Vulkan 1.3.


CONTROLS
  Mouse               look
  W A S D, Shift      walk, run
  Hold left button    take the axe in both hands. While you hold it, the mouse swings:
                        pull away from the tree (right) to swing back,
                        throw the other way (left) to cut. The slope of the throw is the slope of the cut:
                        left and down for a slanted cut, straight left for a flat one
  Stuck?              keep holding and pull back until the bit comes free
  Hold R + mouse      rub the stone over the edge to sharpen it
  Esc                 rest: settings, start the tree over
  F11 or Alt+Enter    full screen
  F12                 screenshot into shots\
Left-handed swing, mouse speed, sound and the wood view are in the settings. The game saves next to the exe.


HOW IT CUTS
- The mouse doesn't move the axe, it tells your arms how hard to pull. Arms are limited and get weaker the faster they
  move, so speed has to be built over a long arc.
- At the top of the swing your body winds up like a spring, and the mark on the trunk turns orange. Throw while it is
  orange. Wait and it fades, and the same stroke lands with about a fifth less in it.
- Wood is a bundle of fibers. Square across them the axe stops early; slanted it goes in deeper. A chip only comes out
  when its fibers are cut at both ends: one slanted cut from above, one flat cut that meets it below.
- A deep cut that frees nothing pinches the bit. Too flat an angle on the bark glances off. Hitting dirt dulls the edge.
- The handle is as real as the bit. In a deep narrow hole it hits the sides and the blow is lost, and it knocks against
  other trees on the way back too. The mark turns red where it won't fit: step round, or open the cut wider.
- Swinging without a break makes you tired: less force, worse aim.

FELLING
- The orange stake shows where the tree should land. Cut the notch on the side of the stake, past the middle, then walk
  round and cut the back a little higher.
- The strip of wood you leave is the hinge, and it steers. Thicker on one side, and the tree gets pulled to that side.
  The round picture at the bottom left shows the wood that is left, how hard it is working (orange is being torn, blue is
  being crushed) and, as a white dot, where the weight hangs.
- Trees fall on what is under them: other trees, slopes, you. Don't stand in front of it, and stand back from the stump.
- Three axes per tree: one for getting it down, one for landing within 10 degrees of the stake, one for par.


WHAT IS SIMULATED
The lower trunk is a grid of up to 65 million voxels, about a centimeter each. Every stroke is worked out from the
head's energy, the angle to the grain, the species' hardness and the edge.
After each one the game works out which wood is still joined to which, in three dimensions. Whatever is joined to neither
the ground nor the crown breaks off as a lump with its own weight and falls, slides and lands. So does a lump on a thread
too thin to hold it. For the rest it solves how the load runs down the fibers and across them; wood that carries nothing
doesn't count, and where the sideways force is too much the trunk splits along the grain. When the weakest place passes
the strength of that species its fibers snap, one bundle after another, and the tree goes over on what is left. A trunk
cut right through on a slope or in steps falls as well. Weight, height and wood strength are real numbers: the redwood is about 339 tons.
Nothing is sped up. A stroke takes out the same wood on the redwood as it does on the first birch, so the last trees
are real work: thousands of strokes, many evenings. The game saves half-cut trees by itself every few minutes.


BUILDING
Run build.bat. It uses Visual Studio or its Build Tools, otherwise g++. With the Vulkan SDK installed the shaders in
shaders\ are recompiled into src\spv\, without it the ones already there are used. After compiling it tests itself for
some seconds: a bot fells every marked tree, a pretend mouse plays the first job through the real controls, and the
window is opened without being shown. If one of those fails, so does the build. A file called shots.req makes it render
a set of pictures into shots\ as well. On the three biggest trees the bot only does its first 250 strokes for real and
then fells a quick copy with oversized strokes; with a file called full.req it cuts all of them down stroke by stroke.

  src\tree.h       the wood: cutting, hinge, fall, loose lumps
  src\graph.h      what is joined to what, and what carries what
  src\swing.h      the axe as a weight on two arms
  src\levels.h     the eight marked trees
  src\world.h      land, trail, forest
  src\geom.h       every shape and leaf, made in code
  src\game.h       the person, chips, screens, saving
  src\render.h     Vulkan
  src\audio.h      synthesized sound
  src\font_kerf.h  Kerf, the game's own typeface, made of axe cuts
  src\selftest.h, src\tour.h   tests and pictures
