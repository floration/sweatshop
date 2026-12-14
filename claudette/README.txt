CLAUDETTE'S CRAZY GOLF
======================

3D mini golf. Eighteen holes over three courses, hosted by Claudette the cat.

  THE GARDEN    holes 1-6    par 16  windmill, uphill paths, spinners, garden gnomes
  THE SEASIDE   holes 7-12   par 16   boardwalks over the sea, kickers, sandcastle gates, boost arrows
  MIDNIGHT      holes 13-18  par 17   neon, ice, teleporters, a big jump and Claudette's own mouth

Play one course or all 18 (par 49), alone or hot-seat with up to 4 players on one mouse.
PRACTICE A HOLE lets you replay any hole on its own. Best rounds and best scores per hole are saved.
Eight strokes is the most on any hole. Water and going out of bounds cost one stroke and put you
back where you hit from.

Run claudette_prebuilt.exe. Needs Windows 10/11 and a GPU with Vulkan 1.3.


CONTROLS
--------
  Mouse                  aim (left/right) and tilt the camera (up/down)
  Hold left button,      pull the mouse back (towards you) to set power, let go to putt.
    pull back, let go    Right click (or Esc) while pulling cancels the shot.
  Shift                  fine aim
  A / D or arrows        aim with keys,  W / S tilt the camera
  Space (hold)           putt with keys: the meter swings, let go to putt
  Mouse wheel            zoom
  Tab (hold)             look at the whole hole
  H                      hide / show the help
  Esc                    pause menu (carry on, scorecard, settings, quit to title)
  F11 or Alt+Enter       fullscreen
  F12                    screenshot (claudette_HHMMSS.png next to the exe)

The dotted aim guide shows where the ball starts rolling and one bounce off a wall. It can be
made longer or switched off in SETTINGS, along with volume, music, mouse speed, pixel size,
fullscreen, vsync, ink outlines and dither. Settings live in claudette.cfg, records in claudette.sav, next to the exe (or in
%APPDATA%\Claudette if that folder is read-only). Losing focus (alt-tab) pauses the game and drops
any half-pulled putt.


BUILDING
--------
Run build.bat. It finds Visual Studio (or its Build Tools) with vswhere and falls back to g++.
It builds claudette.exe and copies it to claudette_prebuilt.exe.

  - Raw C++17, Win32 (window, input, waveOut audio) and Vulkan 1.3 loaded from vulkan-1.dll at
    run time. No libraries. The Khronos headers are vendored in vkheaders\.
  - Shaders are in shaders\ and embedded as SPIR-V (src\spv\*.inc). If the Vulkan SDK's glslc is
    installed, build.bat recompiles them; otherwise the committed .inc files are used.
  - All text uses "Whisker", a pixel font drawn by hand for this game (src\font_whisker.h): thick stems,
    thin bars, a slashed zero, curly tails, and a glossy top edge on big titles.
  - All sounds and the three course tunes are synthesized at start-up.

Self-test: create an empty file obj\autotest and run build.bat. The exe then runs with --shots:
  - a solver plays every hole from the tee with the game's own physics and checks par is reachable,
  - a "shaky human" (the solver's line with aim and power wobble) plays each hole 40 times at two
    skill levels, to check the pars are fair,
  - 600 random shots per hole look for balls that never stop, rest inside walls or off the course,
  - every sound is synthesized and each song is mixed for 20 seconds, checking for clipping,
  - a bot plays all 18 through the real game loop and checks every shot ends exactly where the
    solver predicted (the physics is fully deterministic at 480 steps a second),
  - a scripted player plays The Garden with nothing but key presses, clicks and mouse drags through
    the real menus, intro, pause menu, putting, scorecards and practice mode,
  - screenshots of the menus, every hole, a hole in one, the scorecard and the pause menu.
Results go to test_results\log.txt and test_results\*.png.


HOW IT WORKS
------------
Each hole is a small tile map (turf, sand, ice, water, chasms, blocks, boost pads) with a height
map of levels and ramps, plus a list of moving things (windmill, spinners, sliding gates, bumpers,
teleporters). Walls and rails are line segments with heights, so a ball that is airborne off a
kicker can fly over a low rail. The cup is a real hole in the floor: the ball has to drop into it,
so a fast ball skims over, clips the far lip and hops out.
