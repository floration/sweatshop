PINNY
=====
A pinball table with real physics, in raw C++17 and Vulkan (no libraries). Windows.
Run pinny_prebuilt.exe. The attract mode plays a demo game by itself until you press Enter.

CONTROLS
  Left flipper ............ Left Shift, Z, Left Arrow
  Right flippers .......... Right Shift, /, Right Arrow   (also works the upper right flipper)
  Plunger ................. hold Space, Down Arrow or Enter, let go to launch (hold longer = harder)
  Start game .............. Enter or 1
  Nudge ................... Up Arrow or N   (too many and you TILT)
  Camera .................. C   (player view, high view, low view, follow cam)
  Music on/off ............ M
  Pause ................... P
  Fullscreen .............. F11 or Alt+Enter
  Back to attract / quit .. Esc

THE TABLE
  Skill shot ......... a top lane flashes when the ball is on the plunger. Flip to move it, then plunge so the ball
                       drops through that lane (a soft-to-medium plunge): 75,000.
  P-I-N lanes ........ light all three for the next bonus multiplier (up to 6X). Flippers rotate the lit lanes.
  Pop bumpers ........ 1,000 (2,500 in multiball, and each hit adds to the jackpot).
  Drop targets ....... knock down all three to light the LOCK at the saucer behind them.
  Saucer ............. with the lock lit, lock a ball. Lock two for 3-ball MULTIBALL.
  Ramp ............... the wire ramp needs a solid hit: a weak shot rolls back out. 10,000 and up.
                       During multiball every ramp is a JACKPOT (it grows with bumpers, targets and each jackpot).
                       Three ramps light EXTRA BALL at the saucer.
  Left orbit ......... loops round the top through the spinner. Every second orbit relights the KICKBACK.
  Combos ............. a ramp or orbit within 4 seconds of the last one scores a combo; a jackpot during a combo
                       is a DOUBLE JACKPOT.
  Kickback ........... lit at the start: saves one ball from the left outlane.
  Ball save .......... 10 seconds after each launch (15 at multiball start). SHOOT AGAIN is lit while it runs.
  Bonus .............. counted at the end of each ball (bumpers, ramps, orbits, spins, lanes) times the multiplier.
  High score is kept in pinny.sav next to the exe.

BUILDING
  Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere, falling back to g++, and builds
  pinny.exe, then copies it to pinny_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\
  are recompiled into src\spv\ (committed, so the SDK isn't needed otherwise). vkheaders\ holds the Vulkan headers;
  vulkan-1.dll is loaded at runtime (it comes with any graphics driver).
  After building it runs two checks that don't affect the result:
    pinny.exe -selftest obj\selftest.txt   headless: plunger sweep, a flipper shot map (which flipper timing makes
                                           the ramp/orbit), then an hour of autopilot games with stuck-ball checks
    pinny.exe -shot shots\pinny            renders a few autopilot frames to PNG in a hidden window

CODE
  src\base.h    math, vertex lists, mesh helpers        src\table.h   layout, walls, flippers, ball physics, ramp
  src\font.h    the Highwaist font, dot-matrix drawing  src\game.h    rules, scoring, shows, autopilot, particles
  src\audio.h   synth, sound effects, soundtrack        src\draw.h    playfield art, table mesh, camera, DMD, HUD
  src\vk.h      Vulkan renderer (HDR, bloom post)       src\main.cpp  window, input, loop, -shot, -selftest
