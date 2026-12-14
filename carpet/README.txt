CARPET
======

Floating overlords fighting over a land they can reshape. A free-for-all: you against five rivals, each a
smooth white low-poly menace hovering with legs dangling, its dome, shoulder pads, chest plate, wrist bands and
shin guards in its own colour, each with its own obelisk tower. First to 20 kills wins, then a new land is raised.
Raw C++17 + Vulkan, Win32 window/input/audio, no external libraries. Run carpet_prebuilt.exe to play without building.

LOOK: N64 STYLE
---------------
- The world renders at 360 lines (640x360 on a 16:9 window) and is scaled up to the window.
- Post-process ported from "Updated N64 RDP Dither + VI Post-Process" (godotshaders.com): the RDP writes a
  16-bit framebuffer (5 bits per channel, magic-square dither), then the VI's anti-dither reconstruction,
  divot filter, 5-bit horizontal interpolation when scaling, and gamma (1.15).
- After godot-n64-shader-demo: N64 3-point texture filtering, per-vertex (Gouraud) lighting and per-vertex fog.
- N64-style skybox: a hand-drawn 512x128 panorama slid across the screen by camera yaw/pitch, like
  "N64 Style Skybox" (godotshaders.com).
- Every asset colour comes from one 46-colour palette (terrain colours are snapped to it per vertex).
- The HUD is drawn at full window resolution on top, so text stays readable.

MAIN MENU
---------
Pick a map: Overground or Underground (or Quit). Esc during a match pauses it: Resume, Main menu, Quit.

THE MAPS
--------
Both maps wrap around seamlessly: fly off one edge and you come out on the other, and everything works
across the seam (fireballs, spells, the terrain itself, what you see in the distance).
- Overground: hills, mountains and sea under an open sky.
  Water and lava are solid-looking (opaque) surfaces you float over; nothing under them is drawn.
- Underground: a cave. The ceiling is a second heightmap, flipped to face down. In many places the floor
  and ceiling meet and make rock walls and pillars, so you fly through big high-roofed halls and wide
  tunnels. Floor and ceiling are the same rock. Your wizard's lamp lights it, and glowing veins run through
  it. Lava lakes fill many of the halls, and lava rivers wind across the map, cutting their own canyons
  through the rock (you float over lava like water); the rock goes black and glows orange at the lava's
  edge. Every tower sits in its own large chamber, kept clear of lava, and tunnels link the chambers. Aim at the ceiling and Raise / Lower / Meteor work on the ceiling instead: Raise brings it
  down (adds rock), Lower pushes it up. Close the rock on someone and they get crushed.

FLYING
------
You hover just above the ground (or the sea) and move fast. Gravity is low, but you only rise when you are
touching the ground: the carpet rides up hills, and you never get launched off a ramp. Fly off a cliff or
over a fresh crater and you drift slowly down to the ground. Space jumps, but only from the ground.
Underground you slide along walls, and you can't fit where the floor and ceiling are too close together.

COMBAT
------
Fireballs are 2D billboard sprites that do 10 damage, and they fire fast. Aiming works like Doom: only the
horizontal angle matters. Face an enemy (red brackets show the lock) and fire. The fireball then homes in
on them, goes through hills, rock and towers, and keeps speeding up until it hits, even if they run.
Fire with nobody in front of you and the fireball flies straight and bursts on what it hits.
Everyone has 100 health. Mana refills over time. Near your own tower it refills much faster, and your
health refills there too. When you die you come back at your tower after 3 seconds.
For now the bots don't attack: they fly around and chase you, but they never cast anything.

SHEEP, MANA BALLS AND LEVELS
----------------------------
Flocks of 40-60 sheep (2D billboard sprites) graze around each map. They wander slowly as a group in stop-and-go
steps, keep a little personal space, and avoid water, lava and walls. Shoot at one (or near the flock, or drop a
meteor close by) and the whole flock panics: they jostle around faster but stay together, and a few bolt off on
their own for a few seconds before coming back. One fireball kills one sheep; meteors and earthquakes kill
them too. Flocks slowly grow back, and a wiped-out flock reappears somewhere else later.
Every dead sheep drops a gold mana ball that gives off tiny sparkles. Unclaimed balls roll freely around the
terrain: downhill into hollows, with a slow wandering push, bouncing off cave walls and drifting on lava/water. Right click (M2) fires a paint shot: it homes in on the mana ball you're
facing, the same Doom-style way, and paints it your colour. A painted ball rolls slowly to its owner's obelisk.
Anyone can repaint a ball, including ones already painted by someone else, and it turns round for their tower.
When a ball reaches your castle it disappears inside and is stored there (+10 mana too). 30 stored balls take you
and your castle to level 2, then 45 more for level 3, 60 for level 4 and so on. Each level gives +8 max health,
+10 max mana and 5% faster mana regen, and the castle grows Babel-style: a new, wider square tier of wall with
battlements rumbles up out of the ground under the obelisk, lifting everything above it, and the obelisk itself
gets taller. The terraces are solid floor you can hover up onto. Underground the cave roof above the castle is
hollowed out so it fits. Your level, stored-ball count and progress bar are above your health; Tab shows everyone's level.

SCORCH AND CLEANUP
------------------
Meteor craters and earthquake lines leave the ground burnt charcoal-black, with flecks of glowing orange
and flickering embers that throw the odd spark and cool off over about a minute (underground the ceiling
gets burnt too). Spells split the terrain into finer quads where they need detail; once an area has been
left alone for a moment, a background pass merges those quads back into bigger ones wherever the removed
vertices bend the surface by less than 4 degrees (or a few centimetres), keeping burn-mark detail. The cave
map is also merged that way when it is generated, so flat floors and ceilings use far fewer triangles.

MANA
----
Two pools. Blue mana is for attack spells (key 1). Purple earth mana pays for every terrain-shaping spell
(keys 2-5: raise, lower, meteor, earthquake). Both regenerate, faster near your castle; stored mana balls top
up earth mana, and levels raise both. All spells leave from your right hand, at the lower right of the view.
Underground a meteor hits floor and ceiling at once and blows a ball of rock out around the impact, so firing
meteors into a wall bores a tunnel through it.

SPELLS (keys 1-5, left click to cast, right click is the paint shot)
------
1 Fireball     free, homing, 10 damage
2 Raise Land   hold to add rock where you look (mesa shape: flat top, steep sides). 22 mana/s
               Aim it at water or lava and a low island pops up there at once, then keeps rising.
3 Lower Land   hold to dig. Dig below the sea (or lava) level and it floods. 22 mana/s
4 Meteor       a burning rock (lobbed overground, thrown straight underground). It leaves a crater with a
               raised rim that tapers off outward, and does up to 40 damage in the blast. 30 mana
5 Earthquake   bores a round tube 95 m straight ahead. Overground its axis lies on the ground, so it cuts
               a half-circle channel through hills. Underground the tube runs at your height: a full
               circular tunnel, even straight through solid rock. 25 damage to anyone it passes. 45 mana
Mouse wheel sets the Raise / Lower brush size (3 to 14 m). With another spell selected, it switches spells.

THE TERRAIN
-----------
Each surface is a quad heightmap of 96 x 96 cells, 4 m each. Every spell works by smoothly raising and
lowering the vertices of the heightmap, over a fraction of a second. When a spell needs more detail than
the cells have, those cells subdivide into 2x2, 4x4 or 8x8 smaller quads first (a small raise brush,
crater or earthquake tube), so steep walls and round shapes come out sharp without pulling vertices
up high. Subdivided cells copy their edges from finer neighbours, and finer cells bend their edges onto
coarser neighbours, so no cracks open. The edges wrap, so the last column of cells is stitched to the first.
The minimap shows how many cells have been subdivided so far. Every tower stands on exactly one cell.

CONTROLS
--------
Click            capture the mouse
Esc              pause menu
WASD / arrows    fly
Mouse            look
Space            jump (from the ground only)
1-5              pick a spell
Left click       cast the selected spell (hold for Raise / Lower)
Right click      paint shot (claims mana balls)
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
sprite atlas), terrain.h (wrapping subdividing heightmaps, cave generation, edits, meshing), audio.h
(synthesized sounds over waveOut), game.h (players, spells, bots, menus, HUD).
