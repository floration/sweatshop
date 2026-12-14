CARPET
======

Wizards on flying carpets fighting over a land they can reshape. A free-for-all: you against five rival
wizards, each with its own colour and its own obelisk tower. First to 20 kills wins, then a new land is raised.
Raw C++17 + Vulkan, Win32 window/input/audio, no external libraries. Run carpet_prebuilt.exe to play without building.

FLYING
------
You hover just above the ground (or the sea) and move fast. Gravity is low, but you only rise when you are
touching the ground: the carpet rides up hills, and you never get launched off a ramp. Fly off a cliff or
over a fresh crater and you drift slowly down to the ground. Space jumps, but only from the ground.

COMBAT
------
Fireballs are 2D billboard sprites that do 10 damage, and they fire fast. Aiming works like Doom: only the
horizontal angle matters. Face an enemy (red brackets show the lock) and fire. The fireball then homes in
on them, goes through hills and towers, and keeps speeding up until it hits, even if they run.
Fire with nobody in front of you and the fireball flies straight and bursts on the ground.
Everyone has 100 health. Mana refills over time. Near your own tower it refills much faster, and your
health refills there too. When you die you come back at your tower after 3 seconds.

SPELLS (keys 1-5, left click to cast, right click is always a quick fireball)
------
1 Fireball     free, homing, 10 damage
2 Raise Land   hold to push the ground up where you look (mesa shape: flat top, steep sides). 22 mana/s
3 Lower Land   hold to dig the ground down. Dig under the sea and it floods. 22 mana/s
4 Meteor       lob a burning rock at the ground you look at. It leaves a crater with a raised rim that tapers
               off outward, and does up to 40 damage in the blast. 30 mana
5 Earthquake   cuts a straight trench with steep walls 95 m ahead of you. It does 25 damage to anyone
               the crack passes under, and they drop into it. 45 mana
Mouse wheel sets the Raise / Lower brush size (3 to 14 m). With another spell selected, it switches spells.

THE TERRAIN
-----------
The land is a quad heightmap of 96 x 96 cells, 4 m each. Every spell works by smoothly raising and
lowering the vertices of the heightmap, over a fraction of a second. When a spell needs more detail than
the cells have, those cells subdivide into 2x2, 4x4 or 8x8 smaller quads first (a small raise brush,
crater or earthquake trench), so steep walls and round craters come out sharp without pulling vertices
up high. Subdivided cells copy their edges from finer neighbours, and finer cells bend their edges onto
coarser neighbours, so no cracks open. The minimap shows how many cells have been subdivided so far.
Every tower stands on exactly one cell.

CONTROLS
--------
Click            capture the mouse (Esc releases it)
WASD / arrows    fly
Mouse            look
Space            jump (from the ground only)
1-5              pick a spell
Left click       cast the selected spell (hold for Raise / Lower)
Right click      quick fireball
Mouse wheel      brush size (Raise / Lower), or switch spells
V                first / third person
Tab              scoreboard
F11 / Alt+Enter  fullscreen

BUILDING
--------
Run build.bat. It finds Visual Studio or its Build Tools with vswhere (falls back to g++). If the Vulkan
SDK's glslc is installed it recompiles the shaders, otherwise it uses the committed SPIR-V in src/spv.
It builds carpet.exe and copies it to carpet_prebuilt.exe. Needs a GPU with Vulkan 1.3.

Source: src/main.cpp (window, input), vk.h (renderer), draw.h (vertex lists, GDI font and procedural
sprite atlas), terrain.h (subdividing heightmap, edits, meshing), audio.h (synthesized sounds over
waveOut), game.h (players, spells, bots, HUD).
