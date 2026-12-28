AND NOTHING REMAINED
====================

A basic prototype of an open world singleplayer shooter, in murk's rain (multiplayer64's version of it).

Run and-nothing-remained_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3).

THE WORLD
---------
Four zones. Each is a 256 x 256 m map that loops forever in every direction, so you can't walk out of one.
The way out is underground: every zone has two huts with a green lamp over a dark doorway, and the tunnel
under each leads to the next zone. The four zones make a ring.
Every zone has three buildings, with an orange lamp over the door and guards outside. Going in loads the
inside as a zone of its own: rooms, crates, pillars and more guards than outside. The best guarded room
has a red lamp and a better weapon in it.
Whatever you kill or take stays killed or taken. When you die you go back to the door you came in by,
with everything you were carrying.
Doors use mindfuck-sp's transition, and the whole game stands still until it is over.

CONTROLS
--------
W A S D        move
Mouse          look
Space          jump
Ctrl or C      crouch
Left mouse     shoot
Right mouse    scope (rifle)
R              reload
1 to 8, wheel  weapons you have: knife, pistol, revolver, smg, rifle, grenade launcher, rocket launcher, rail gun
E              doors and tunnels
Esc            menu (pauses)
F11, Alt+Enter window or fullscreen

You start with the knife and the pistol. Enemies drop the smg or the rifle they were holding. Walk over
weapons, ammo and medkits to take them. The knife kills in one hit from behind, if they haven't noticed you.
Settings are kept in and-nothing-remained.cfg next to the exe.

HOW THE PICTURES ARE MADE
-------------------------
Enemies are billboards. tools\posedump.cpp poses multiplayer64's own soldier model with its own code,
and tools\sprites.py renders every pose in Blender from 16 sides and 3 heights: idle, running, ducking,
going prone, shooting while standing, crouching and prone, and dying from all three, once with the smg and
once with the rifle. 70 poses, 3,360 pictures.
The weapons in your hands are 2D sprites of multiplayer64's weapon models, baked by gg3d22d
(tools\bake.js drives it, tools\vmpack.cpp packs the frames).
The finished pictures are in assets\ and go into the exe, so nothing of this is needed to build.

BUILDING
--------
build.bat finds the Visual Studio Build Tools, or g++. No libraries needed.
  obj\sprites.req   containing "render pack": render the enemies again (needs Blender and ..\multiplayer64)
  obj\guns.req      bake the weapons again (needs ..\gg3d22d and ..\multiplayer64)
  obj\autotest      one word a line, hidden and muted self-tests: check play zones inside guns men screens

Font: Determination. The Vulkan headers in vkheaders\ are Khronos' own.
