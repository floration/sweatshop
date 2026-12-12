GRAP
Feed the pit. Hurl black iron, hellfire bombs and skull volleys at towers of stone, rust and bone
stacked on an altar floating over a sea of fire. Knock the hooded effigies down, send the blocks
over the edge. Real rigid-body physics, a 2001-console look. Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat    compiles grap.exe (Visual C++ or g++; no Vulkan SDK needed)
grap_prebuilt.exe   ready to run

MODES
the rites      solo. Each rite is a new structure; topple every effigy before your throws run out.
               Unused throws are worth 50 each. Fail and you can retry the rite.
versus         hot-seat at one PC: 1-4 players pass the mouse, plus 0-3 bots (settings).
               Everyone gets 6 throws, 2 hellfire, 2 skull volleys. Whoever fed the pit most is exalted.
host / join    the same, online. Up to 8 players; joiners take a free seat (or a bot's).

ARENAS
the burning altar      lava sea, eclipse, embers                      (rites 1-2)
frostbitten nave       black ice below, aurora, snow on everything    (rites 3-4)
the plague pit         acid swamp, green fog, spores                  (rites 5-6)
the hungering void     stars below, and an eye where the moon was     (rites 7-8)
the drowned chapel     a dark sea, driving rain, constant lightning   (rites 9-10, then it cycles)
Versus picks one from the arena seed; settings > "versus arena" locks it. Online, the host's choice is used.

PLAYING ONLINE (anywhere in the world)
One player picks "host an online rite"; the others type that PC's address into "join" and press enter.
UDP port 28561 has to reach the host: forward it on the host's router, or put everyone on the same
Tailscale / ZeroTier / Radmin VPN network and use the host's address there.
The host's PC runs the physics and streams every block to the others, so everyone sees the same collapse.
A player who doesn't throw within 45 seconds loses the throw.

KEYS
hold left mouse     wind up (the bar swings up and down), let go to throw at the cursor
right mouse         cancel the wind-up; right-drag circles the camera
a d / arrows        circle the altar          w s   raise / lower the camera     wheel  zoom
1 2 3, q e          iron / hellfire / skull volley
tab scores   r retry a failed rite   space another arena   esc menu   f11 window   f12 screenshot   f3 stats
The dotted arc shows where the throw will land. It's an honest arc: same gravity as the real one.

SCORING
stone 10, bone 15, rust 25, volatile 30, soul 60, effigy 100. A block scores when it falls off the altar;
an effigy scores when it's knocked over. Volatile blocks (black, red rune) explode when struck hard
and set each other off. Three or more in one throw earns a combo bonus.

SOURCE
physics.h  rigid bodies at 240 Hz: SAT box-box with clipped 4-point manifolds, warm-started sequential impulses
           (normal + friction cone), split-impulse overlap correction (no popping), speculative contacts sized by
           closing speed so fast or spinning things can't tunnel, island sleeping
themes.h   the five arenas: fog, sky, abyss, light, flame colour, weather, lightning, drone pitch
game.h     structures, rules, turns, bots, host/client networking (UDP, reliable events + body snapshots)
render.h   Vulkan: per-vertex lit meshes, sky, particles; post pass with bloom, frame-feedback ghost trails,
           interlace shimmer and a 5-bit ordered dither, all at ~448 lines then scaled up with hard pixels
audio.h    synthesised sound and the drone        main.cpp   window, menus, camera, HUD, self-test
shaders/   GLSL. build.bat recompiles them into src/spv/ when the Vulkan SDK's glslangValidator is installed;
           otherwise the committed src/spv/*.h are used.
grap.exe --selftest   runs the physics / rules / network tests headless and writes grap.log.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
