CLAUDETTE'S CRAZY GOLF
======================

3D mini golf. Eighteen holes over three courses, hosted by Claudette the cat.

  THE GARDEN    holes 1-6    par 16  windmill, uphill paths, spinners, garden gnomes
  THE SEASIDE   holes 7-12   par 16   boardwalks over the sea, kickers, sandcastle gates, boost arrows
  MIDNIGHT      holes 13-18  par 17   neon, ice, teleporters, a big jump and Claudette's own mouth

Play one course or all 18 (par 49), alone or hot-seat with up to 4 players on one mouse or gamepad.
With more than one player you take turns stroke by stroke and every ball stays out on the course, so you can
knock someone else's ball away (or into the cup: that counts for them). A ball knocked into water or out of
bounds goes back where it was, no penalty. TURNS on the PLAY page switches to the old way: each player plays
out the whole hole in turn.

Claudette herself strolls across holes 2, 7 and 13 and naps at either end. She's soft to bump into, and if your
ball stops within reach of a napping cat she swats it.

Play a hole alone and your best score on it is kept as a ghost: a pale ball that plays your best round
alongside you, putt for putt, at the same moments you did. Beat it and it becomes the new ghost. (GHOST BALL in
SETTINGS turns it off.)

PRACTICE A HOLE lets you replay any hole on its own. Best rounds and best scores per hole are saved.
CUSTOM HOLES plays holes you make yourself: text files in the holes folder next to the exe.
holes\README.txt explains the format and holes\the_cat_flap.txt is an example.
Eight strokes is the most on any hole. Water and going out of bounds cost one stroke and put you
back where you hit from.

Run claudette_prebuilt.exe. Needs Windows 10/11 and a GPU with Vulkan 1.3, or Vulkan 1.2 with the
dynamic rendering and synchronization2 extensions (most GPUs from the last several years).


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

  GAMEPAD (any XInput pad, e.g. Xbox)
  Left or right stick    aim (left/right) and tilt the camera (up/down)
  A (hold)               putt: the meter swings, let go to putt.  B cancels
  LB / RB                fine aim
  Triggers               zoom
  Back / View (hold)     look at the whole hole
  Y                      hide / show the help
  Start or B             pause menu.  In menus: d-pad or left stick, A picks, B goes back
  It rumbles on bumpers and when balls collide (PAD RUMBLE in SETTINGS).

The dotted aim guide shows where the ball starts rolling and one bounce off a wall. It can be
made longer or switched off in SETTINGS, along with volume, music, mouse speed, pixel size,
fullscreen, vsync, ink outlines, dither, the ghost ball and pad rumble. Settings live in claudette.cfg, records in
claudette.sav and ghosts in claudette.ghosts, next to the exe (or in
%APPDATA%\Claudette if that folder is read-only). Losing focus (alt-tab) pauses the game and drops
any half-pulled putt.


BUILDING
--------
Run build.bat. It finds Visual Studio (or its Build Tools) with vswhere and falls back to g++.
It builds claudette.exe and copies it to claudette_prebuilt.exe.

  - Raw C++17, Win32 (window, input, waveOut audio, XInput for pads) and Vulkan 1.3 (or 1.2 + extensions),
    all loaded at run time. No libraries. The Khronos headers are vendored in vkheaders\.
    claudette.exe --vulkan12 forces the Vulkan 1.2 path, to test it on a newer driver.
  - Shaders target Vulkan 1.1 SPIR-V so the same binaries run on 1.2 and 1.3 drivers.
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
  - ghosts: a player putts with pauses between shots and a ghost replays it on a fresh hole: it must land exactly
    where the ball did, on every hole,
  - every sound is synthesized and each song is mixed for 20 seconds, checking for clipping,
  - a bot plays all 18 through the real game loop and checks every shot ends exactly where the
    solver predicted (the physics is fully deterministic at 480 steps a second),
  - a scripted player plays The Garden with nothing but key presses, clicks and mouse drags through
    the real menus, intro, pause menu, putting, scorecards and practice mode, then plays a two-player hole
    stroke by stroke (knocking the other ball away) and watches the ghost it just recorded hole out,
  - every custom hole in holes\ gets the same solver, shaky-human, ramp and random-shot checks,
  - screenshots of the menus, every hole, a hole in one, the scorecard and the pause menu.
Results go to test_results\log.txt and test_results\*.png.

The physics checks (solver, shaky human, ramps, random shots, ghosts) are plain portable C++ in
src\physics_tests.h, so they also build and run on Linux or macOS with any C++17 compiler:
a tiny main() that defines logf_ and fatal and calls runPhysicsTests().


HOW IT WORKS
------------
Each hole is a small tile map (turf, sand, ice, water, chasms, blocks, boost pads) with a height
map of levels and ramps, plus a list of moving things (windmill, spinners, sliding gates, bumpers,
teleporters, Claudette). Walls and rails are line segments with heights, so a ball that is airborne off a
kicker can fly over a low rail. The cup is a real hole in the floor: the ball has to drop into it,
so a fast ball skims over, clips the far lip and hops out.
