ascii
=====

A 1-bit, mostly-text idle MMO-lite. No combat. You wander an 8x8 world of sectors; each
sector is a little graph of nodes (clearings, thickets, ponds, crags, caves, ruins, dens,
towns and outposts). At a node you split your focus points between hunt / gather / explore /
scavenge, start a run, wait it out, and collect what it found. To farm a node well you need
the right gear, skills and buffs: thickets want an axe for wood, crags and caves want a pick,
ponds want a rod, caves are dark (bring a torch, lantern or oil flask), and every node has a
level that your power has to keep up with (efficiency = power / (node level + 1)).

Exploring a node charts it. As its charted % rises, the paths out of it appear. A fully
charted node gives +10% yield. The X nodes at a sector's edges lead to the next sector;
sectors get higher level the further you go from the start town in D5.

Runs are stamped with the real clock, so they keep going while the game is closed (with
repeat on, it keeps repeating). The game saves to ascii.sav next to the exe.

Multiplayer (global / guild / trade chat, trading) is planned; for now the chat is simulated
locally and everything is single player.

Controls
--------
mouse            everything: click nodes to walk, +/- to assign focus, click items, tabs
hover            tooltips on almost everything (nodes, skills, items, efficiency, sectors)
space            start / stop the run
1 2 3 4          add a point to hunt / gather / explore / scavenge (shift removes)
r                toggle repeat
tab              cycle bag / gear / buffs / shop
enter            chat (enter sends, esc cancels)
right-click      sell one item from the bag (at a shop)
m                mute
f11, alt+enter   fullscreen
mouse wheel      scroll lists, log and chat

Building
--------
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere, falls back to g++,
builds ascii.exe and copies it to ascii_prebuilt.exe. Raw C++17, Win32 and Vulkan loaded at
runtime from vulkan-1.dll; no external libraries. The Vulkan headers are vendored in
vkheaders\. If the Vulkan SDK's glslc is installed, shaders\ is recompiled into src\spv\
(the SPIR-V is committed, so the SDK is optional). The Public Pixel font (8px) is baked into the
exe from assets\PublicPixel.ttf.

Everything is drawn on the CPU into a 640x360 picture (1px lines, 1-bit glyphs, flat colour)
which Vulkan scales up to the window with nearest filtering.

ascii.exe --shots renders a scripted run into test_results\ without opening a window.
