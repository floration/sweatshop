MURK
Thick fog, seamless hills, tracers, one bullet. Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat            compiles murk.exe (Visual C++ or g++; no Vulkan SDK needed)
build_and_test.bat   compiles, tests itself, leaves logs and pictures in test_results

PLAYING WITH PEOPLE
One player picks "host a game"; the rest type that PC's address into "join".
UDP port 28555 has to reach the host (same network, Tailscale, or a forwarded port).
Up to 16 players. Bots give up their places when the game is full.
The shooter's PC decides what it hit, so play with people you trust.

KEYS
wasd move, shift run (hold breath while scoped), space jump, c crouch, z prone
left fire, right aim (the rifle's scope is thermal), wheel zoom, r reload, 1 2 q weapon
t thermal colours, v scope centred or beside, tab scores, f3 fps, f11 window, f12 screenshot

The scope is zeroed at 100 m. The ticks below centre are the hold for 150, 200, 250, 300, 350 m,
and each tick is as wide as a man's shoulders at that range, so it doubles as a rangefinder.

SOURCE
world.h hills and cover   game.h rules, ballistics, bots, network   scene.h bodies and tracers
render.h Vulkan           audio.h synthesised sound                 main.cpp window, menu, HUD, tests
Numbers worth tweaking: WPN at the top of game.h, FOG_D / FOG_EYES / FOG_THERMAL in render.h.
After editing shaders/, run tools_embed_shaders.py (needs the Vulkan SDK), then build.bat.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
