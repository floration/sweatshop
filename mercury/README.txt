LIQUIDUS
A physics puzzle game about tilting a board to roll liquid metal around.
Windows, raw C++17 and Vulkan, no external libraries.

Run mercury_prebuilt.exe to play. It needs a graphics driver with Vulkan 1.3.


CONTROLS
  Mouse, WASD, arrows, left stick     tilt the board
  Q / E, right mouse drag, right stick   turn the view
  Mouse wheel                         zoom
  C                                   reset the view
  R, pad Y                            restart the board
  Esc, P, Start                       pause
  F11 or Alt+Enter                    fullscreen
  F12                                 save a screenshot
  Menus: arrows or WASD, Enter or Space, Esc, mouse, pad A / B


HOW IT WORKS
  Get enough mercury into every basin. What falls off is gone.
  Splitters     run into the point and the blob divides
  Joining       blobs that touch become one, and their colors mix:
                red + green = yellow, red + blue = magenta,
                green + blue = cyan, all three = white
  Dye, rinse    color the mercury, or take the color back off
  Color gates   only pass their own color; a basin can want a color too
  Freezer       ice slides, keeps its shape and doesn't take dye
  Heater        melts it again
  Grate         liquid falls through, ice slides over
  Comb          liquid runs through, ice can't
  Pads          hold a door open; the green kind locks down for good
  Belts, ramps  push and slope
  Magnets       pull or push liquid metal; ice doesn't feel them
  Portals       come in pairs; most of a blob has to be on one to go through
  Cracked floor holds for a moment once touched, then drops away
  Shutters      open and close on a clock; blue and pink take turns
  Springs       throw a blob that is mostly on them; steer it in the air

  84 boards. 64 are in 8 worlds: Cast, Pigment, Cryo, Alloy, Flux, Warp,
  Brittle, Pulse. Finish 3 boards in a world to open the next.
  Gold: under the gold time with at most 5% lost. Silver: within one and a
  half times that, at most 20% lost. Bronze: finished. There are 26 trophies.
  Progress is kept in mercury.sav. Saves from older versions still work.


SECRET BOARDS
  Vault, 8      one at a time as you collect medals; the last needs all 64
  Crucible, 8   one for getting gold on every board of a world
  Zenith, 4     three for gold on all 64 normal boards, and the last one for
                gold on every other secret board
  The menu shows what each locked board is waiting for.


WORKSHOP (the level editor)
  Choose New board in the Workshop column of the menu.
  Left mouse paints, right mouse erases, Shift drags a box, Ctrl picks up
  the tile under the mouse, the wheel zooms.
  Ctrl+Z undo, Ctrl+Y redo, Ctrl+S save, F5 or Tab test, Esc save and leave.
  The panel on the right sets the name, hint, style, size (up to 19 by 19),
  amount of mercury, basin size and gold time, and says if something is
  missing. Boards are text files in the boards folder next to the exe, for
  example boards\board-01.txt. To share one, copy the file.


BUILDING
  Run build.bat. It finds Visual Studio Build Tools (or uses g++), compiles
  the shaders into src\spv when a shader compiler is around, builds
  mercury.exe, runs the self test and copies it to mercury_prebuilt.exe.
  In the self test a bot has to finish all 84 boards, and a scripted player
  goes through the menus and the editor.
  Create an empty file called shots.req first to also render pictures into
  shots\ without opening a window.


FILES
  src\levels.h         the boards, as text, with a legend at the top
  src\sim.h            the fluid, ice, dye, doors and the test bot
  src\surface.h        particles to a smooth metal surface
  src\render.h         Vulkan
  src\game.h           screens, camera, medals, trophies, saving
  src\editor.h         the level editor
  src\boards.h         reading and writing board files
  src\audio.h          music, sound and room ambience, all synthesized while you play
  src\font_meniscus.h  "Meniscus", the hand-made font
  src\selftest.h       the self test
  src\main.cpp         window and input
  shaders\             GLSL sources
