AND NOTHING REMAINED
====================

A basic prototype of an open world singleplayer shooter, in murk's rain (multiplayer64's version of it).

Run and-nothing-remained_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3).

THE WORLD
---------
This is the world it comes with. The world editor (below) can change all of it.
Four zones. Each is a 256 x 256 m map that loops forever in every direction, so you can't walk out of one.
The way out is underground: every zone has two huts with a green lamp over a dark doorway, and the tunnel
under each leads to the next zone. The four zones make a ring.
Every zone has three buildings, with an orange lamp over the door and guards outside. Going in loads the
inside as a zone of its own: rooms, crates, pillars and more guards than outside. The best guarded room
has a red lamp and a better weapon in it.
Every door you go through is a checkpoint. When you die you're back at that door with what you had there:
everything you found since is gone, and everybody and everything in that zone is back. Zones you left alive
stay the way you left them.
In the third zone it hails rocks. They hurt, unless you wear a hail suit. One lies in the best room of the
small building there, and of the ones in the two zones next to it.

ENEMIES
-------
Soldiers       with an smg or a rifle, all over the place.
Hazmat suits   the same kind of soldiers, in orange with yellow goggles (second zone) and in white with purple
               goggles and two filters on the mask (fourth zone).
The masked man one of the guards of a large building, and one in the best room of medium and large ones.
               He stands still for a moment and throws a grenade, then phases to the left or right and
               closer. Shoot him while he stands: nothing hits him during a phase. Once he's close he
               vanishes and is behind you, and his knife kills you if you're still there when it comes down.
               Turn around and shoot, or run.
Iron warden    a fat one with a caged head, one outside every large building. His rocket launcher fires fast.
               Only his head can be hurt, anywhere else he just sparks. Sometimes he charges up and then
               runs straight at you: that kills you, so get out of his way. The electricity he leaves on the
               ground hurts for a few seconds. When his health is gone he kneels for 8 seconds. Finish him with
               a sniper round in the head, an explosion, or your knife in the console on his back (E, when
               you're behind him). Otherwise he gets up again with 30% of his health.
Enforcer       nearly four meters tall and with a lot of health, one of them walks around the fourth zone. He keeps
               flying about with his jetpack and sometimes stops right above you: run, he comes down as a
               stomp whose shockwave hurts and throws you, less the further away you are. He lets out drones.
               His rail gun kills. The quick shot charges for a second and then holds still on where you are,
               so keep moving. The long one charges for four seconds, follows you and is aimed ahead of you:
               keep running until its line stands still, then stop. When he dies he explodes, so get away.
Drones         come out of the sky.

A rail shield (worn on the body) stops one rail gun hit and then needs 30 seconds to charge. One lies in the best
room of the fourth zone's first building.

They see you in front of them, and they hear you all around. How far depends on what you do, like in
mindfuck-sp: 1.5 m whatever you do, 12 m for walking (Shift), 22 m for running, 65 m for a shot, 70 m for an
explosion. Crouching is silent, except to the masked man at 3 m. Whoever hears something goes to look where it
came from. Inside, sounds only carry 28% as far. Every kind of enemy has its own distances in the editor.

Doors use mindfuck-sp's transition, and the whole game stands still until it is over.

CONTROLS
--------
W A S D        move
Mouse          look
Space          jump
Shift          walk, quieter than running
Ctrl or C      crouch, silent
Left mouse     shoot
Right mouse    scope (sniper rifle and thermo sniper)
R              reload
1 to 4, wheel  the four weapons you carry
H              use the best medicine you have
E              take things, search bodies, doors and tunnels
Tab or I       inventory
Esc            closes the inventory, or menu (pauses), or back to the editor if you started from there
F11, Alt+Enter window or fullscreen

You start with the knife and the pistol. The knife kills in one hit from behind, if they haven't noticed you.
The thermo sniper's sight shows everything warm, also in fog. In the first world it lies in the best room of
the third zone's large building.
Settings are kept in and-nothing-remained.cfg next to the exe.

INVENTORY
---------
The game goes on while it is open.
Left click     pick up, put down, swap
Shift click    move between you and the body, or put on
Right click    use medicine, put clothes on, take the rounds out of a weapon
Click outside  drop what you're holding
COMBINE        a button. While it is on, hold one thing over another: green goes together, red doesn't.
               Click to do it.

The weapons of enemies are biometrically locked to them. They don't shoot for you and their magazines don't
come out. Loose ammo on a body is fine to take. Clothes and armor take off some of the damage. Jewelry and
skulls are only nice to have.

Ammo goes into weapons, piles go onto piles, and:
  rags + antiseptic or duct tape                  bandages
  bandage + antiseptic                            medkit
  t-shirt, shirt or socks + knife                 rags (the knife stays)
  sheet metal + string or leather                 scrap armor
  gunpowder + scrap metal, nails or metal bars    9 mm, revolver or rifle rounds
  gunpowder + tin can or pipe                     40 mm grenade or rocket
  metal bars + copper wire or capacitors          rail slugs
  skull + string                                  skull necklace
  dog skull or gold tooth + string                tooth necklace

WORLD EDITOR
------------
"world editor" in the menu. Everything is saved by itself to world.txt next to the exe, and the game plays
that world. Delete world.txt to get the first one back.

world    The zones as boxes, the tunnels as lines between them. Double click empty space for a new zone, drag
         a box to move it, drag from its red square to another box to dig a tunnel. Click a zone or a tunnel
         for its name and description. Zones also have a size (128, 256, 512 or 1024 m) and a theme.
         "different land" makes other hills.
zone     The map of one zone. Pick something on the left and click the map to place it: buildings (size, how many
         of which enemies outside and inside, who and what is in the best room), any item, any kind of
         enemy, the start. An enemy that's selected shows what they see and hear on the map.
         Everything can have a name and a description. The tunnel huts can be moved too.
         An orange frame means two buildings or huts are too close together.
         Npcs, quests, quest items and notes are only marks on the map so far, the game doesn't show them.
themes   Weather (clear, rain or snow up to 2000%), wind and the direction it blows in, thunder, hazards
         (barbed wire, lightning strikes and rock hail up to 500%, up to 12 drones hunting you), fog color, how far you see into it and where it starts.
         Copy murk to make another one.
enemies  The kinds of enemies. Make as many as you like: the model (soldier, orange hazmat, white hazmat, masked
         man, iron warden, enforcer) is only one of their properties, and so is the way they fight (soldier or phasing).
         gear            health, clothes, up to four weapons with a chance for each, what's in their pockets
         fighting        damage, accuracy, reactions, ducking, speeds, where they go, how long they search
         senses          how far and wide they see, and how far they hear steps, shots and explosions
         special         only the head can be hurt, kneeling before they die, charging, electricity, phasing
         heavy           jetpack, stomp, drones, the rail gun's two shots, exploding when they die
         They wear what they wear for armor and loot, it doesn't change how they look. In their hands you
         see an smg or a rifle, whichever is closer to the weapon they got.
weapons  Every number of every weapon, in your hands and in an enemy's.
items    How many fit in one place, armor, healing, and how likely a thing lies around or is in a pocket.
recipes  What can be combined into what.
game     You (health, speed, what you start with), sounds, drones, lightning, rock hail, how much lies around.
On these pages: drag a line or use the wheel (with Shift ten steps), click a number to write one, right click
for the normal one. Yellow means it isn't the normal one.

save layout   writes world_layout.txt next to the exe and copies it: every zone, tunnel, theme, enemy and
              thing with its name, description and place, and every number you changed. The world itself is at
              the end of the file.
play          starts at the start. "play from here" on the zone page starts in the middle of the map you see.
Ctrl+Z, Ctrl+Y undo, redo. Del deletes, R turns, the wheel zooms, the right mouse button moves the map.
"start with an empty world" keeps the old one in world_old.txt.

HOW THE PICTURES ARE MADE
-------------------------
Enemies are billboards. tools\posedump.cpp poses multiplayer64's own soldier model with its own code,
and tools\sprites.py renders every pose in Blender from 16 sides and 3 heights: idle, running, ducking,
going prone, shooting while standing, crouching and prone, and dying from all three, once with the smg and
once with the rifle. 70 poses, 3,360 pictures. The two hazmat suits are the same poses with other
clothes, hoods and masks from tools\hazmat.py. The masked man is sculpted by tools\masked.py: 14 poses, 672
pictures. The iron warden by tools\warden.py: 18 poses, 864 pictures.
The enforcer by tools\enforcer.py: 12 poses, 576 pictures.
The weapons in your hands are 2D sprites of multiplayer64's weapon models, baked by gg3d22d
(tools\bake.js drives it, tools\vmpack.cpp packs the frames). The two sniper rifles are models of their own
from tools\rifles.py. The inventory's pictures are rendered by tools\icons.py with chest-nut's tools.
The finished pictures are in assets\ and go into the exe, so nothing of this is needed to build.

BUILDING
--------
build.bat finds the Visual Studio Build Tools, or g++. No libraries needed.
  obj\sprites.req   containing "render pack": render the enemies again (needs Blender and ..\multiplayer64)
                    "masked render pack", "warden render pack", "enforcer render pack", "orange render pack", "white render pack": the others
  obj\guns.req      bake the weapons again (needs ..\gg3d22d and ..\multiplayer64)
  obj\rifles.req    make the two sniper rifles again (needs Blender), then bake the weapons
  obj\icons.req     render the inventory's pictures again (needs Blender and ..\chest-nut)
  obj\autotest      one word a line, hidden and muted self-tests: check play zones inside guns men screens
                    editor worlds bag hazards thermo masked checkpoint effects kinds suits warden enforcer
Every number of the game is in src\props.h (enemies, weapons, items, recipes, game). A line in one of its tables
puts it into the editor, the world file and the layout.

Font: Determination. The Vulkan headers in vkheaders\ are Khronos' own.
