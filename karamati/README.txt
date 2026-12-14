KARAMATI
Roll up everything. Forever.
Push a sticky candy ball across an endless pastel world. Anything smaller than the ball sticks to it, and the ball
grows. Start with thumbtacks and peas, then move up to cupcakes, cats, cows, cars, houses, castles, mountains, clouds,
moons, planets and galaxies. Past that, everything just comes back giant. There is no end; play until you quit.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Everything you hear is synthesised, including a scat-singing swing tune.

KEYS
w / up           roll faster              s / down   slow down (and turn tighter)
a d / left right steer                    space      zoom (a quick boost, recharges)
esc              pause (q in the pause menu goes back to the title)
m                music on/off             f11        fullscreen (alt+enter works too)
enter            start rolling
Gamepad: left stick to steer and roll, triggers for speed, A to zoom, Start to pause.

HOW IT WORKS
- Anything whose biggest side is smaller than the ball's radius sticks. Bigger things bonk you, and a hard bonk
  knocks a few things off the ball again.
- Animals and people run away once you are big enough to roll them up.
- Picking things up in quick succession climbs a musical scale.
- Every milestone (20 cm, 50 cm, 1 m, 2 m, 5 m, ...) plays a fanfare and repaints the world.
- The world builds little places ahead of you at your size: picnic blankets, desk messes, gardens, toy rugs, parks
  with duck ponds, farms, streets with traffic, beaches, carnivals, cities, deserts, mountain ranges and space junk.
  Now and then you get a giant or teeny version of one. Grass, flowers and pebbles carpet the ground at every size.
- The world is drawn as a little round planet: the horizon is close, and things rise into view over it as you roll on.
  It still never ends.
- Everything you roll up stays visible on the ball. Once something is tiny next to you, it melts into a lump of its
  own colour, so the ball is always a lumpy clump of everything you have eaten.
- 106 kinds of thing. Critters walk and flee, cars and trains drive, butterflies, balloons and blimps fly.
- MAYOR DUCK pops up in the corner with orders ("roll me up 12 PURPLE THINGS!") that pay out a growth spurt, and
  announces events: it rains apples, a parade of frogs marches past, magnet mode, golden hour.
- Golden things sparkle and are worth five times as much. Quick chains of pickups build a combo that adds growth.
- The Thingopedia on the pause screen lists everything you have ever rolled up. It is saved in karamati.sav along
  with your biggest ball.
- New things are spawned ahead of you, sized around your current size, and the world quietly recentres under you so
  the numbers never run out.
- The music changes key every chorus.

BUILD
build.bat            compiles karamati.exe (Visual C++ Build Tools, or g++), copies it to karamati_prebuilt.exe
                     If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into src\spv\,
                     otherwise the committed SPIR-V is used.
selftest             create an empty file called selftest.flag and run build.bat: the fresh exe fast-forwards a
                     12 minute autopilot run with the Vulkan validation layer on, saves screenshots and a log in
                     test_results\, and deletes the flag.
karamati.exe --validate   runs with the validation layer (if installed), messages go to karamati.log

Source: src\main.cpp (window, input, loop, self-test), game.h (ball, world, spawning, camera, HUD), catalog.h (every
thing you can roll up, built from primitives), render.h (Vulkan), audio.h (sound effects and the music), mesh.h,
font.h, base.h.
