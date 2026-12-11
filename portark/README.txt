POTARK
Instagib arena shooter with full six-degrees-of-freedom flight inside one cube that wraps.
Fly out of the top face and you come back in through the bottom. The cube is drawn tiled about
ten copies in every direction, so you see endless copies of the arena and the players, but only
the real cube has hitboxes. A rail that hits a wall comes back in through the opposite one, so
shooting at a copy of a player works. Drawn by a Vulkan ray tracer in a Bryce 3D style (chrome,
checkerboards, marble, floating rocks), or switch Settings > Style to PSX.
Raw C++17, Win32 and Vulkan, no libraries.

Imported from github.com/floration/Potark (branch claude/first-playable, commit 9a4cbb7).

RUN
potark_prebuilt.exe          the game: main menu over a live bot match
potark_server_prebuilt.exe   headless dedicated server (UDP 27600)

KEYS
mouse         look (pitch and yaw in your own frame)
w a s d       thrust forward, left, back, right
space / ctrl (or c)  thrust up / down
q / e         roll
shift         boost (1.6 s cooldown)
left mouse    fire the rail (1.1 s reload, the ring round the crosshair)
right mouse   zoom
tab           scores
f1 fps, f2 quality (50/75/100/150%), f3 rail trails, f11 or alt+enter fullscreen
esc           pause menu
First to 15 frags wins, then a new match starts.

MAPS
Seven room shapes whose copies fill space: Cube, Colossus, Hall, Hive (hex prism),
Garnet (rhombic dodecahedron), Spire (elongated dodecahedron), Kelvin (truncated octahedron).
Pick one on the main menu. The server rotates maps after every match (-map N, -norotate).

MULTIPLAYER
potark_server_prebuilt.exe -port 27600
potark_prebuilt.exe -connect host[:port] -name YourName
Server simulates at 60 Hz, snapshots at 30 Hz. Clients predict their own flight; rails are
lag-compensated. Bots fill empty slots and step aside when people join.

OPTIONS
-local, -connect skip the menu. -bots N, -skill 0..1, -fov 120, -sens 0.0011, -scale 0.5..2,
-vsync, -w W -h H. -smoke SEC prints the frame rate with bots.
-shot out.bmp -frames N -pos x y z -look x y z renders off-screen and saves a screenshot.
Settings are saved to potark.cfg in the folder the game is started from.

BUILD
build.bat finds Visual C++ (vswhere) or falls back to g++, and builds potark.exe and
potark_server.exe, then copies them to the *_prebuilt.exe files.
Shaders are embedded as SPIR-V in src\spv\*.inc. If the Vulkan SDK's glslc is installed,
build.bat recompiles them from shaders\ first; otherwise it uses the committed .inc files.
vkheaders\ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).

SOURCE
platform_win32.cpp window, raw mouse, keys, audio out   vkr.cpp Vulkan setup and passes
shaders\vis.*  ray-traced impostors per room copy        shaders\scene.frag shading, mirrors, shadows, HUD
game.cpp map, spheres, wrapped ray casts, rails, bots    lattice.cpp room shape from the lattice
main.cpp loop, camera, HUD, scene upload                 server/client/net.cpp, proto.h networking
audio.cpp procedural sound                               maps.cpp the seven maps
