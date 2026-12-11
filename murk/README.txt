MURK
Thick fog, seamless hills, tracers, one bullet. Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat            compiles murk.exe (Visual C++ or g++; no Vulkan SDK needed)
build_and_test.bat   compiles, tests itself, leaves logs and pictures in test_results

PLAYING WITH PEOPLE
One player picks "host a game"; the rest type that PC's address into "join".
UDP port 28555 has to reach the host (same network, Tailscale, or a forwarded port).
Up to 16 players. Bots give up their places when the game is full.
The shooter's PC decides what it hit, so play with people you trust.

MAPS (pick one on the title screen: "map < hills / frost >")
hills   rolling wrapped hills in the rain. Lightning, barbed wire, pylons to grapple.
frost   bigger wrapped hills under snow in blue fog: ice crystals, ramps to jump off, rock where it's steep.

HAZARDS (both maps)
lightning   a crackle and a pale glow mark where it will land in ~2 s: get out of the circle
drones      one per player. They fly straight patrol lines, scan a red cone below, pip twice
            when they spot you, then dive. One bullet brings them down; a new one drops out of
            the sky 5-10 s later. Their buzz carries ~55 m (~70 m on a dive)
wire        snags and bleeds you while you're in it
Hazards wear down health (bar bottom left); it comes back after a few calm seconds.
Bullets still kill in one.

KEYS
wasd move, space jump, c / ctrl crouch, z prone
shift       hold to ski (Tribes style): slopes speed you up, nothing slows you down.
            Press it slow (under ~9.5 m/s) and you dash forward onto your skis first.
            While scoped, shift also holds your breath.
e (hold)    the rope (from hangtown): the hook flies out, bites, and yanks you toward it.
            A near miss still bites. Hold space to reel in hard, let go of e to fling off.
            Reel in to an island's rim and you climb over it. A very short line snaps off by itself.
Your speed (units = metres per second) is at the bottom of the screen. Top speed is 22 u/s.
Nothing takes your skis off (not the rope, not the scope): hold shift and space and you ski and reel at once.
Skis won't carry you up anything steeper than 60 degrees: walls and ledges stop you.
Skiing on the ground kicks up a trail of chunky brown dust behind you, thicker the faster you go.
Eyes leave short red trails when a man turns or moves fast.
The dead fall as ragdolls and spray chunky red blood. Drone blasts and lightning throw the body,
and now and then (about 1 in 5) tear it into a skull, limbs and bones. Your death cam rides your
own body (or your skull), the colours go to the blood gradient and the picture datamoshes the whole
time you're dead, starting over from a fresh frame every 500 ms, and the fade to black before respawning lies over it (after ompuco's technique: camera
motion vectors per 8 px block push last frame's pixels around, a third of the blocks lose their
vector). The crosshair is a small fixed cross. The HUD font is BMcorrode at 13 px
(assets\BMcorrode.ttf, baked into the exe as src\font_bmcorrode.inc by build.bat).
The rope is drawn as a string of beads; settings > visuals > rope beads sets their spacing (default 5 cm).
Speed and fps sit at the bottom of the screen.
left fire, right aim (the rifle's scope is thermal), wheel zoom, r reload, 1 2 q weapon
t thermal colours, v scope centred or beside, tab scores, f3 fps, f11 window, f12 screenshot

WEAPONS
vigil rifle       bolt action, thermal scope, one shot. Kicks hard.
tallow revolver   six heavy rounds, slow to fire. Fire fast and the shots wander.

POST EFFECTS (settings > visuals)
depth view, gradient map (ember, frost, toxic, sepia, four greens, dusk, blood, mono),
dither (bayer 2/4/8, white noise, gradient noise, halftone, lines) with cell size,
contrast, brightness, and posterize (2-16 levels, default 16). Pixels default to coarse. With a gradient map on, only its colours show.

The scope is zeroed at 100 m. The ticks below centre are the hold for 150, 200, 250, 300, 350 m,
and each tick is as wide as a man's shoulders at that range, so it doubles as a rangefinder.

SOURCE
world.h hills and cover   game.h rules, ballistics, bots, network   scene.h bodies and tracers
render.h Vulkan           audio.h synthesised sound                 main.cpp window, menu, HUD, tests
Numbers worth tweaking: WPN at the top of game.h, FOG_D / FOG_EYES / FOG_THERMAL in render.h.
build.bat recompiles shaders/ into src/spv/*.inc when the Vulkan SDK's glslc is installed;
without it the committed .inc files are used.
Test switches: --selftest, --map 0|1, --stage N (20/21 = hazard scenes), --shot name --png, --dieat N (killed by a blast at frame N, to look at the death cam).
Recording: murk.exe --windowed --solo --auto --video clip.mp4 --vidkill  plays with bots at a fixed 30 fps and saves
10 s (7 before, 3 after) around the first time you kill or die, as 1280x720 H.264 + AAC through Windows' Media
Foundation. Without --vidkill it records 300 frames from --vidstart N. --seed N fixes the random seed.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
