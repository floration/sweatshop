DIVERS
======

A skydiving game in the style of the 32-bit consoles: wobbly snapped vertices, warped affine textures,
dithered 15-bit colour, 240 lines blown up with big square pixels.

Ride the jump plane to the green light and go. Fall through the line of rings, pull, fly your canopy
through the gates and flare onto the target. Five drop zones:

  1 PATCHWORK VALLEY   farmland at noon, light wind, easy rings
  2 RED MESA           desert at golden hour, gusty, wider lines
  3 GULL ISLANDS       land on a small island; miss and you swim
  4 WHITE PEAKS        a high valley, thick cloud, strong wind
  5 NEON DUSK          the city at sundown, tight rings, rooftops

Run divers_prebuilt.exe. Needs Windows 10/11 and a GPU with Vulkan 1.3.


THE BALANCING ACT
-----------------
  In the box position you fall straight down. To get anywhere, hold the left mouse button: he sweeps his
  arms back, straightens his legs and tracks, up to about 160 km/h across the ground. Speed takes seconds to
  build and seconds to lose, so let go early and drift into the ring, or spread out (S) to stop sooner.
  Turning your body doesn't turn your direction of travel at once.
  Diving (W) falls faster, and every ring is worth more the faster you go through it, but it gives you
  less time to line up the next one. Out of the door you still have the plane's speed: don't track yet.
  Rings in a row build a streak multiplier, up to x3. Gold rings are small and worth double.
  Pull (Space) after the last ring, ideally between 800 and 550 m. Above 62 m/s (223 km/h) the canopy
  slams open: line twists, no steering for a few seconds, and a penalty. Flare first.
  Under 220 m above the ground the AAD fires for you, with a big penalty.
  A short audible altimeter beeps at 1600, 1100 and 800 m.
  Under canopy, fly through the pink gates, then land on the target. Hold Space to flare about
  5 m off the ground: too early and you balloon and drop, too late and you hit hard. Full brakes
  (S) is a safe but slower landing.
  The smoke and the windsock at the target show the wind. Coming in under par time earns a bonus.
  Medals: BRONZE, SILVER, GOLD and ACE. Best scores are saved.


CONTROLS
--------
  Left mouse (hold)        track: box position into the track, let go to come back
  Mouse                    while tracking or diving: up / down pitches, left / right turns the heading
  Q / E                    roll (freefall): tap to carve, hold to go over and tumble, let go to recover
  A / D or Left / Right    spin (freefall) / steer (canopy)
  W or Up                  dive (freefall) / front risers: dive the wing (canopy). With the track: a steep 45 degree track
  S or Down                spread out and slow down (freefall) / brakes (canopy)
  Space                    jump from the plane, pull, and (hold) flare for landing
  F3                       show the physics: speeds, forces, body angles, wind
  Esc or P                 pause menu (resume, restart jump, settings, quit to menu)
  R                        retry the zone on the results screen
  F11 or Alt+Enter         fullscreen
  Gamepad (XInput)         left stick spin / dive / slow, RT track, LT slow down, right stick pitch and heading,
                           LB / RB roll, A jump/pull/flare, B back, Start pause

The mouse is locked to the window during a jump and free in every menu and when you switch away.
SETTINGS has volume, music, vertex wobble, dither, fullscreen, mouse speed and which way mouse up pitches.
They live in divers.cfg and best scores in divers.sav, next to the exe.


FREEFALL PHYSICS
----------------
src\physics.h. Only forces move him: gravity, and air resistance against his belly, along his body and from the side,
each with its own area, plus the lift of a tracking body. It all works on the air's speed past him, so wind counts.
Terminal speeds come out of that: about 55 m/s in the box, 39 spread out, 86 head down; a flat track settles at
about 43 m/s across and 40 down. Pitch, roll and yaw are separate from the direction of travel.
He turns as a real body too (src\body.h): the air pushes on his torso, head, arms, thighs and shins where each of them is, and
that twists him. A tap on Q / E carves. Hold it and he goes over: on his side or back his hands and legs barely steer, the
wind swings his legs downwind, drops the nose, tumbles him and leaves him on another heading. Let go and the arch brings him
back belly down in a second or two. Head down, Q / E rolls him around his own length and he stays in control.
Pulling while tumbling means line twists and a penalty.
The camera is mounted on his back and rolls and pitches with him; it swings upright again once the canopy is out.
The first jump writes physics.cfg next to the exe with every number in it (gravity, air density, mass, areas, track force,
speed limits, how fast he changes position and turns, wind...). Take away the # in front of a line to change it; it is read
again at the start of every jump. Delete the file to get everything back.


SPRITE VIEWER (for development)
-------------------------------
Main menu > SPRITE VIEWER (DEV), or F2 on the title screen. The clay diver hangs in the box position over the drop
zone and the camera swings around him; the game shows whichever of the prerendered views is nearest.
  Drag, arrows/WASD, stick  swing the camera
  Wheel, + / -              zoom (at 1.0 one sprite pixel is one game pixel)
  Space                     keep turning
  T                         play the change from the box position to the track, and back
  B / N, POSE slider        one pose back / on
  1 2 3 4 5 6               front, his left, back, his right, top, bottom
  Q / E                     previous / next sprite, looked at straight on
  M                         hide the ball of dots (every view, the lit one is in use)
  R                         reset the camera     Esc  back
  H ANGLES, V ANGLES        fewer angles, to see how few will do: drag the sliders, or Z / X and C / V. H is how many
                            views go around him, V how many rows there are. Nothing is rendered again, it only leaves
                            some out: H 12, 6, 4, 3 and V 7, 3 have equal gaps, the rest come close. WORST OFF is the most the camera can be away from a view, in degrees.
                            The setting is remembered in divers.cfg.

There are 12 views around and 7 heights, all 30 degrees apart, so front, back, both sides, eye level, straight above and
straight below are exact. Straight above and below need one view each (the other 11 would be the same picture turned,
and the game turns it itself), which makes 62 sprites for a pose. There are 8 poses from the box to the track, 496 sprites.
Each is 128x128 pixels, all share one palette of 255 colors.


The font is DIVERS' own: "Drop Zone", a hand-drawn chunky stencil face in src/font.h.


BUILDING
--------
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere and falls back to g++.
Output: divers.exe, copied to divers_prebuilt.exe on success.
If the Vulkan SDK's glslc is installed, shaders\*.vert/frag are recompiled into src\spv\*.inc
(embedded SPIR-V); otherwise the committed .inc files are used. Vulkan headers are vendored in
vkheaders\. No other libraries: vulkan-1.dll and XInput are loaded at runtime, sound goes through
winmm, and every sound and the music are synthesised at startup.

Developer self-test: create an empty file obj\autotest and build.bat runs "divers.exe --shots",
which has a bot jump every zone through the real game loop, logs its scores and writes screenshots
to test_results\.

Clay art: tools\clay_diver.py (with clay_box.py, the poses, and clay_sprites.py, the pictures) sculpts and renders the
diver with Blender (not needed to build).
  blender -b -P tools/clay_diver.py -- sculpt:boxbody,boxshoes,boxhead,boxhand     the clay of all 8 poses (frames:0,7 for some)
  blender -b -P tools/clay_diver.py -- draft strip                                 a quick look at them
  blender -b -P tools/clay_diver.py -- sprites fresh pack                          the views into src\sprites_box.inc, sheets into renders\

Source: src\main.cpp (window, input, loop), game.h (the jump, scoring, HUD, menus, bot, sprite viewer), physics.h (freefall numbers), body.h (the falling body),
sprites.h (picks and draws the clay diver's views), sprites_box.inc (the views themselves), world.h (the five zones and their terrain), render.h (Vulkan), mesh.h, ui.h, font.h, audio.h.
