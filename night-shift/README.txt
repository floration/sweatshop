NIGHT SHIFT
===========
You work the night desk of a city. There is a map on the desk and a phone next to it. People call: the warehouses, the gas company, the cable crew.
Pick a call, and the view goes down into the map to the place itself. When it is solved, that block of the city changes for good.

This is step 1 of a bigger plan: the desk, the map and three jobs with 36 puzzles, spread over six nights.
Run night-shift_prebuilt.exe. Windows and a graphics card with Vulkan 1.3 are needed, nothing else.


THE DESK
  click a pin, or the ringing phone    who is calling and why
  Go there, or click the pin again     go
  Hang up, or Esc                      back to the desk. The job stays exactly as you left it

There are up to three calls at a time. Six make a night; after four you can clock off early, and the rest stays on the map.
Solved blocks can be visited again.

EVERYWHERE
  Z or Backspace                       undo, as far back as you like
  R                                    restart (can be undone too)
  Esc                                  hang up, or the menu
  F11 or Alt+Enter                     full screen

Nothing is timed, counted or rated.

WAREHOUSE
  WASD or arrow keys                   walk and push
  click the floor                      walk there
  click a crate next to you, or drag   push it
Put a crate on every mark. Later there is ice, and there are beams that keep doors shut.

GAS COMPANY
  left click                           there is a leak here
  right click                          there is nothing here
  drag                                 paint several tiles
  hold the mouse over a gauge          shows the tiles it counts
Find every leak. No board ever needs a guess.

CABLE CREW
  drag from an end or from a cable     lay cable. Drag back to shorten it
  drag across another cable            cuts that one
  right click                          take a cable away
Join the ends that look alike. Two cables never share a post.

The exact rules are left out on purpose: the first small board of each kind shows them.


SAVING
Everything is kept in night-shift.sav next to the exe, also half-finished jobs. Delete the file to start over.


BUILDING
build.bat needs the Visual Studio Build Tools ("Desktop development with C++") or g++. The compiled shaders are in src\spv; with the Vulkan SDK
installed they are compiled again. After compiling, the exe tests itself: every puzzle is solved, checked for the trick it is meant to need (and,
for gas and cable, for having one answer) and played with a pretend mouse. The build fails if one of them is wrong.

  gen.req      a file with seconds and kinds of puzzle: searches for new boards instead of building (src\gen.cpp)
  shots.req    a file with one or more of: words style desk flow jobs close gray speed land font all. Renders those pictures into shots\

  src\puzzles.h     all puzzles as text, with callers and names. Names never change, saves use them
  src\*_sim.h       the rules and the solvers of the three jobs
  src\job*.h        how each job is played and drawn
  src\city.h        the map
  src\desk.h        calls, nights, camera, menus, saving
  src\ui.h          paper slips, the stamp, the switchboard keys
  src\models.h      all models, src\font.h the font "Party Line" and its typed version; made by hand for this
  src\render.h      the renderer, from long-ladder
  shaders\scene.frag  the surfaces: brick, boards, cloth, leaves, slates, ice, asphalt. shaders\post.frag: lens blur, glow, color
