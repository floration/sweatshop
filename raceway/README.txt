RACEWAY (prototype)
===================
A time trial with a giant coin rolling on its edge. Run raceway_prebuilt.exe, nothing to install (needs a Vulkan 1.3 graphics
driver). You chase a bot's ghost; once you finish a lap, your own best lap is the ghost.

HOW IT MOVES
  You steer where the coin points. Where it goes follows a moment later, so it slides. Let go and it stands up by itself.
  Hold Space in a bend and it lies down on its edge: it turns much harder, slides, and winds up (the arc fills). Let go and it
  stands up, bites, and shoots off the way it points. Hold it too long after the arc is full and it rattles and loses the shot.

  Three kinds of grip to compare, each with its own best time:
  1  CARVE   goes where you point it
  2  SLIDE   drifts a little
  3  ICE     hardly any grip, turn long before the bend
  Press 1 2 3 while racing to change the grip on the move (that run is not kept as a best time).

CONTROLS
  A D or arrows    steer                 Pad: left stick
  W / S            roll / brake          Pad: right / left trigger
  Space or Shift   lay it down           Pad: A or right bumper
  1 2 3            grip                  Pad: D-pad right for the next one
  R restart        T back to last gate   Esc menu   M sound   F11 or Alt+Enter full screen
  Pad: Y or Start restart, X last gate, Back menu

Best times and ghosts are kept in raceway.sav next to the exe.

BUILDING
  build.bat finds Visual Studio (or its Build Tools), or g++. With the Vulkan SDK installed it also recompiles the shaders.
  src\craft.h    how the coin moves. The three grips are the FEELS table at the top, the rest is at the top of move()
  src\track.h    the course         src\mesh.h  models and scenery      src\game.h  race, camera, effects, HUD
  src\ui.h       HUD and its font, "Bib", drawn for this game           src\render.h  Vulkan
  The first prototype also had a tether pod, a gravity marble and a wing. They were dropped; their handling is in git, commit
  bbbd0d61. Their courses and models are still in track.h and mesh.h, unused.
  Self-test: put a file named autotest in obj\ and build. It measures the steering, drives every grip with a good bot and with a
  clumsy one on a keyboard, then saves pictures to test_results\. With the word physics in the file, no pictures.
