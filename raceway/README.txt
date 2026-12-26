RACEWAY (prototype)
===================
A time trial with four things that move like nothing else. Each one has its own course and a bot's ghost to chase; once you
finish a lap, your own best lap is the ghost. Run raceway_prebuilt.exe, nothing to install (needs a Vulkan 1.3 graphics driver).

1  TETHER POD      No steering. Two cables: hook a post on the left or the right, swing round it, let go. The dashed line shows
                   where you fly if you let go now. While swinging, hold the other button too to reel in: a shorter cable swings
                   faster, and that is where the speed comes from.
2  COIN            A coin rolling on its edge. Leaning is the only way to turn, and it keeps the lean it has. The flatter, the
                   tighter the turn and the harder it is to get back up; past the red it falls over. Rolling faster stands it up,
                   rolling slowly makes it wobble.
3  GRAVITY MARBLE  Wherever you look is down. The marble falls that way, walls and ceilings are road, and some of the tunnel is missing.
4  WIND WING       No engine. Diving buys speed, climbing stores it. White streaks are wind that pushes you along. Three other
                   wings leave wakes: the air sinks right behind them and rises beside them, where the little arrows are.
                   A missed ring costs 2 seconds.

CONTROLS
  Menu             Up Down, Enter, or the mouse. 1 2 3 4 start a course at any time
  Tether Pod       A / D or left / right mouse button: cable. Both: reel in         Pad: triggers or bumpers
  Coin             A D lean, W or Space roll, S brake                               Pad: left stick, right / left trigger
  Gravity Marble   Mouse, WASD or arrows: look                                      Pad: either stick
  Wind Wing        A D bank, S nose up, W nose down                                 Pad: left stick, pull back for nose up
  R restart   T back to the last gate   Esc menu   M sound   F11 or Alt+Enter full screen
  Pad: Y or Start restart, X last gate, Back menu

Best times and ghosts are kept in raceway.sav next to the exe. Delete it to race the bot again.

BUILDING
  build.bat finds Visual Studio (or its Build Tools), or g++. With the Vulkan SDK installed it also recompiles the shaders.
  src\craft.h    how the four things move; the numbers to tune are at the top of each function. The bots are in there too
  src\track.h    the courses        src\mesh.h  models and scenery      src\game.h  race, camera, effects, HUD
  src\ui.h       HUD and its font, "Bib", drawn for this game           src\render.h  Vulkan
  Self-test: put a file named autotest in obj\ and build. Bots race every course, then pictures go to test_results\. With the
  word physics in the file, only the bots run.
