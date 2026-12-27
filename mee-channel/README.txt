HEARTWOOD
=========
Cut down the entire forest: 3,007 trees, from saplings to a redwood 3.7 meters through and 92 meters tall. You start with
a hatchet and no money. Work a tree up: limbs off, trunk cut to length, rounds split into firewood. Then carry the wood to
a yard, which pays for it. The money buys an axe, a chopping block, boots, a wheelbarrow, a maul, a bow saw, wedges, a
tree saw, a chainsaw, a tracked carrier, a log splitter and, much later, a crew.
Raw C++17 and Vulkan for Windows, no libraries.

Run mee-channel_prebuilt.exe. It needs a graphics card and driver with Vulkan 1.3.


CONTROLS
  Mouse               look
  W A S D, Shift      walk, run
  1 to 6, wheel       hatchet, axe, maul, bow saw, tree saw, chainsaw
  Tab or B            catalog: buy tools
  Hold E              pick up finished wood and twigs, piece by piece: into your arms, the wheelbarrow or the carrier.
                      Also takes hold of a loaded barrow or carrier you left standing
  Left button         while carrying: let go. An armful falls down, a barrow or carrier just stands there
  M                   map of what still stands or lies, and of the yards
  H                   light up every log on the ground that still needs work, through trees and hills. Again: what is
                      finished and waits to be hauled. Again: off
  Esc                 rest: settings, title screen
  F1                  dev menu: money, tools, felling and clearing trees, jumping along the trail. What you do there
                      goes into your save; a copy from before is kept next to it as mee-channel.sav.before_dev
  F11 or Alt+Enter    full screen
  F12                 screenshot into shots\

  Hatchet and axe     hold the left button and swing with the mouse: pull away from the tree to swing back, throw the
                      other way to cut. The slope of the throw is the slope of the cut. If the bit sticks, pull back
  On the ground       same button, but overhead: pull the mouse toward you to raise it, push it away to strike
  Hand saws           hold the left button and move the mouse left and right. Long strokes cut best
  Chainsaw            hold the left button. W leans on it, S eases off. Lean too hard and the chain stops
  Q                   slant the saw, for the second cut of a notch
  Right button        push the tree. With wedges, and a cut open in front of you: hammer one in. Stand a round up,
                      or lift it onto the block or splitter if that is near
  F                   set the chopping block or the splitter down where you look
  Splitter            look at the round on it and hold the left button: the ram pushes it onto the wedge
  Hold R              sharpen (move the mouse too), or fill the chainsaw's tank, which costs money

EASY MODE (Esc, Settings, Easy mode)
Hold the left button and the work goes on by itself: the axe swings, rocks loose when it sticks and picks good places for
its cuts, the saw goes to and fro, and holding R sharpens. The mouse is free to look about. On the ground, look along the
trunk and it goes from limb to limb. Blows are no stronger than good ones by hand, and breath and dull edges still count.
You still choose the tree and the side, and walk round when it tells you to. Off to begin with; saved with the game.

Left-handed swing, easy mode, mouse speed, sound, the wood view and the graphics are in the settings. Graphics goes from low to
ultra and changes at once, without a restart: size of the 3D picture (words stay sharp), smooth edges, shadows, sun
shafts, how far grass and bushes reach and how far trees keep their detail. High is the look the game was made in; on
a PC without a graphics card of its own it starts on low. The game saves next to the exe, half-cut
trees and half-split rounds included. Saves from before trees had to be worked up carry over: what was down counts as
cleared. Saves from the very first version, with eight trees, keep their settings only and are copied to .sav.old.


THE JOB
- You are paid by the volume and kind of wood, when it gets to a yard. Firewood brings two thirds more than a saw log.
  Twigs bring a little. A tree is cleared when nothing of it is left to work up.
- Eight trees are marked with a stake. Land one of those on its stake and its wood pays double.
- A tree that another one knocks over lies there and has to be worked up like any other.
- All wood waits where it lies until you move it. Stumps stay.
- The hired crew clears trees you leave lying untouched, for half the price of plain logs. Touch one and it is yours.
  Finished wood you walk away from they haul to a yard, for a quarter of what it brings.
- Standing under a falling tree costs a doctor's bill.
- Every cutting tool is about twice as fast as the one before. One cut through a 26 cm pine: hatchet 38 seconds, axe 19,
  bow saw 11, tree saw 5, chainsaw 2.5. The axe and the maul also tire you less for the work they do.
- The game's test bot reckons about 28 hours for the whole forest: a quarter of an hour to the block, a bit over three and
  a half hours to the chainsaw, over four to the splitter and seven and a half to the crew, to which it then leaves most
  of the trees. Splitting all of it by hand would take far longer.

HAULING
- There are 13 yards with an orange sign: seven along the trail, six out in the woods. Walk up to one with a load and it
  comes off and gets paid by itself. While you carry something, the nearest one is marked.
- Arms take 35 kg, and a full load halves your pace. Caulk boots: 55 kg, and hardly any slower.
- The wheelbarrow takes 110 kg, or 180 in boots. The tracked carrier takes 1,500 kg and is the only way to move saw logs.
  Whichever is the best you own is there when you hold E.
- A saw log over 1,500 kg is more than anybody can move. The mill's truck comes for it, and it is paid where it lies.

WORKING UP A TREE
- Limbs first. Look along the trunk; the mark jumps to the next place where limbs grow. Axe or saw. The thin top comes off
  with the last of them.
- Then the trunk, from either end. The line at the top of the screen says how long the piece will be and what it is good
  for, and the mark settles on a good length by itself. Up to 15 cm thick and 1.3 m long burns as it is. From 40 cm thick,
  pieces of 2.4 to 5.2 m sell as saw logs. Everything else becomes rounds of 65 cm or less.
- Stand a round up with the right button and hit it from above. The blow runs along the line you see. If it only cracks,
  hit the same crack again. A short line through the narrow way splits easier than one across. Pieces fall apart, and
  the ones still too thick go up again. Wood from the crown has knots and holds on harder.
- The maul splits best and does nothing else. The axe and hatchet do it too, but stick in the grain.
- In the dirt the ground gives way and swallows two thirds of every blow, an axe that goes right through gets duller, and
  the firewood comes out muddy, which pays 40% less.
- The chopping block gives nothing away and keeps the wood clean, and it is wide enough that halves which are still too thick stay standing on it
  for the next blow. You can lift up to 120 kg onto it. Heavier rounds have to be split where they stand first.
- The splitter pushes with 25 tons and doesn't care about knots. Its wedge is a cross, so one push makes up to four pieces.
  Its lift takes up to 300 kg. Once you own it, it takes the place of the block.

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
On the ground every log, round and split piece is a rigid body with its own weight that rolls, tips and comes to rest on
the ground, on stumps and on other wood. A cut goes as deep as the blow or the teeth have paid for, and a split costs what
it takes to tear that much wood apart along the grain.
Weight, height and wood strength are real numbers: the big redwood is about 339 tons. No stroke is ever scaled up. A
better tool cuts better because it is a different tool.


BUILDING
Run build.bat. It uses Visual Studio or its Build Tools, otherwise g++. With the Vulkan SDK installed the shaders in
shaders\ are recompiled into src\spv\, without it the ones already there are used. After compiling it tests itself: a bot
fells trees with every tool, a pretend player goes from the first tree to the ending and works some up, the economy is
reckoned for the whole forest, and the window is opened without being shown. If one of those fails, so does the build.
A file called shots.req makes it render a set of pictures into shots\ as well. With the axe on the three biggest trees the
bot only does its first 250 strokes for real and then fells a quick copy; a file called full.req makes it do them all.

  src\tree.h       the wood: cutting, hinge, fall, loose lumps
  src\graph.h      what is joined to what, and what carries what
  src\swing.h      the axe as a weight on two arms
  src\saw.h        saws, wedges, prices
  src\wood.h       limbs, logs, rounds and splits: shapes, and how hard they are
  src\logs.h       working a tree up: aiming, chopping, sawing, splitting, pay, the crew
  src\limbs.h      cut-off limbs: how they fall and lie flat
  src\station.h    the chopping block and the splitter
  src\haul.h       carrying, the wheelbarrow, the carrier, the yards
  src\levels.h     the eight marked trees
  src\world.h      land, trail, forest, undergrowth
  src\geom.h, src\gear.h   every shape and leaf, made in code
  src\game.h       the person, tools, money, saving
  src\draw.h, src\ui.h     drawing the world, words and screens
  src\render.h     Vulkan
  src\dev.h        the dev menu
  src\quality.h    what low, medium, high and ultra mean
  src\audio.h      synthesized sound
  src\font_kerf.h  Kerf, the game's own typeface, made of axe cuts
  src\selftest.h, src\tour.h   tests and pictures
