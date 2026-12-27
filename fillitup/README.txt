ONE TRIP
========
The truck is full of groceries and you are not walking back. Fit everything into the bags on the tailgate, lift them,
and carry the lot to the kitchen in one go.

Bags are grids, but in 3D, and groceries are awkward clumps of cells: a U of kielbasa, a staircase of tomatoes, a
ginger root that points three ways, and a yam and a sweet potato that are mirror images of each other.

Run fillitup_prebuilt.exe (Windows, a graphics card with Vulkan 1.3).


CONTROLS
  Left click           pick up, put down
  A D   W S   Q E      turn what you hold: around, forward and back, sideways (in the flat tote: turn, and W S to flip)
  Mouse wheel          while holding: choose the layer. Otherwise: zoom (Ctrl + wheel zooms any time)
  Right drag, arrows   look around
  Right click          put it back on the truck
  Space                hold to pull the packing apart and see inside
  Layers panel         every layer of every bag from above. Point at one to peel off what is over it; click to place there
  Z / R / H            undo / take it all out / hint
  Enter                lift
  Esc                  menu          F11 or Alt+Enter   full screen

A thing you hold lands on whatever is under the mouse. To slide it under an overhang, scroll to the layer or use the panel.
A hint puts one right thing in, going along with what you have done so far. If that can't work any more, it takes
out what is in the way instead.


LEVELS
  100 levels in 10 chapters, all open from the start, plus New on every row: a fresh random one, for ever.
   1 Flat tote          one layer deep, in 2D
   2 Paper bag          the same in 3D, up to 4 x 4 x 4
   3 Odd bags           pyramid, funnel, stairs, bucket, hourglass, chimney, ball...
   4 Handle with care   nothing on top of eggs, bread and tomatoes; milk stays upright
   5 Keep apart         raw meat off fresh food, cleaners off both, glass off glass
   6 Cold chain         everything frozen in one clump
   7 Both hands         two or three bags for one pile, some with a weight limit
   8 Dead weight        one bag has to hang level, several have to weigh the same
   9 Weird luggage      odd bags with rules
  10 The big shop       all of it

Progress is kept in fillitup.sav next to the exe.


BUILDING
  build.bat finds Visual Studio (or its Build Tools) through vswhere, or falls back to g++. No other libraries: vulkan-1.dll
  is loaded at run time, the Vulkan headers are in vkheaders\, shaders are embedded (recompiled if the Vulkan SDK is there).
  After compiling it plays all 100 levels through the real mouse and keyboard code, and fails if one can't be finished.
  gen.req   a file with a number in it: make 100 new levels, that many seconds each on ten idle threads
  shots.req any file: render a tour of the game into shots\

FILES
  src\sim.h             groceries, bag shapes, rules, solver, level maker and the list of what each level should be
  src\levels.h          the 100 levels, written by the level maker
  src\models.h          every grocery, the truck, the house and the kitchen, modeled in code
  src\game.h            aiming, moving, hints, the walk to the kitchen, all the receipts
  src\font_showcard.h   "Showcard", the typeface, drawn for this game after hand-painted supermarket signs
  src\render.h ui.h audio.h mesh.h base.h main.cpp
