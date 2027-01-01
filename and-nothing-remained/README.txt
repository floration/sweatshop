AND NOTHING REMAINED
====================

A basic prototype of an open world singleplayer shooter, in murk's rain (multiplayer64's version of it).

Run and-nothing-remained_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3).

THE WORLD
---------
This is the world it comes with. The world editor (below) can change all of it.
A new game starts in a capsule, shot from orbit toward the first zone. "It" talks to you on the way down.
Four zones on the ground and one in the sky. Each one on the ground is a 256 x 256 m map that loops forever in every direction, so you can't walk out of one.
The way out is underground: every zone has two huts with a green lamp over a dark doorway, and the tunnel
under each leads to the next zone. The four zones make a ring, and a third tunnel leads from the first one to a fifth
zone in the sky.
Every zone has three buildings, with an orange lamp over the door and guards outside. Going in loads the
inside as a zone of its own: run down factories, boiler houses and offices full of rust and trash, with more guards than outside. The best guarded room
has a red lamp and a better weapon in it.
Every door you go through is a checkpoint. When you die you're back at that door with what you had there:
everything you found since is gone, and everybody and everything in that zone is back. Zones you left alive
stay the way you left them.
In the third zone it hails steel: spiked balls like the head of a morning star. They hurt you and your enemies, unless you wear a hail suit. One lies in the best room of the
small building there, and of the ones in the two zones next to it.
The second zone has deep puddles of acid. They kill you within seconds, unless you wear an acid suit: then you can
dive in them, but the suit slowly falls apart while it's in there. One lies in the small building of each of the
first three zones.
The tunnel between the second and the third zone and the third zone's medium building are completely dark. Your
flashlight helps, but it eats a battery in 45 seconds, and the thermo scope eats one in 20. Without a light they
only see you from close up in there. Night vision goggles (worn on the head, N) make everything visible in green and
don't give you away, and a battery lasts 90 seconds in them. There is a pair in the best room of the first building
of every zone that has a dark place in or next to it.
Every light can be shot out: lamps inside and outside, candles, fires, even dirty windows and holes in the ceiling.
Explosions, the knife and enemies' bullets do it too.
The fifth zone, 512 x 512 m, has no ground: it is a concrete structure hanging in the sky, platforms, stairs and
walkways that all hang together. It is reached from the first zone. Falling off kills you. In the editor "sky" is
one of the two lands a theme can have, so any zone can be like that; every seed builds another one.
A zone has fog or it doesn't. Without it you see the land go on to the horizon (the zone repeats itself) under a moving
sky with moons, planets, stars and lightning, on all sides, also below you. Zone 4 has one of those. Weather and
hazards are the same in both. The lightning up in the clouds is only to look at.
The sixth zone is a snowy city: alleys and crooked streets between buildings that never end, gone in the mist further up.
Heavy snow, no wind. Laser snipers sit behind its windows (below). Only four doors lead anywhere: the tunnel from the first
zone, an open building with the red id card in it, a building that needs the red card and has the blue one in it, and the
tunnel to the third zone, which needs the blue card. A world.txt from before this gets the city as one more zone.
Locked doors have a panel next to them, with a stripe in the color of the card. With that card on you, E at the panel opens
the door for good. You keep the card. If you die, doors opened since the last checkpoint are locked again.
Roofs, trees and walls keep rain, snow and hail off, along the way the wind blows them: with wind it gets in under the edge.
Most of the steel balls dig into the ground. A few stay stuck: don't step on them, and get away when they start to crackle,
then they go off. Before one of the big ones lands next to you it whistles and you see its shadow on the ground.
In the rain the ground is wet, with puddles, and dry under a roof. Under a roof the rain sounds duller.
Skulls and bones break when you shoot them, and fly when something blows up next to them.

ENEMIES
-------
Soldiers       with an smg or a rifle, all over the place.
Hazmat suits   the same kind of soldiers, in orange with yellow goggles (second zone) and in white with purple
               goggles and two filters on the mask (fourth zone).
The masked man one of the guards of a large building, and one in the best room of medium and large ones.
               He stands still for a moment and throws a grenade, then phases to the left or right and
               closer. Shoot him while he stands: nothing hits him during a phase. Once he's close he
               vanishes and is behind you, and his knife kills you if you're still there when it comes down.
               Turn around and shoot, or run. When he dies he falls apart into smoke and embers.
Iron warden    a fat one with a caged head, one outside every large building. His rocket launcher fires fast.
               Only his head can be hurt, anywhere else he just sparks. Sometimes he charges up and then
               runs straight at you: that kills you, so get out of his way. The electricity he leaves on the
               ground hurts for a few seconds. When his health is gone he kneels for 8 seconds. Finish him with
               a sniper round in the head, an explosion, or your knife in the console on his back (E, when
               you stand right behind him: you ram it in and it stays in him, so that costs you the knife). Otherwise he gets up again with 30% of his health. He also jumps at you, and
               landing sets off an electric explosion: get out from under him. Once he's finished he shakes,
               zaps everything around him and explodes. All of that hurts, so get away.
               Lightning strikes one after the other along the way he has charged. He also throws spiked metal
               balls that zap you when you come close. Two smg shots pop one, and lightning strikes where it was.
               With 25% of his health left he is enraged: red eyes, shaking, electrified all the time (keep
               away), and he charges much more often, further, faster, and turns after you.
Burning man    one of them, in the second zone. He has a red helmet and a lot of health and floats with his arms
               crossed until he attacks. Five flaming rocks in a pentagram that fly at you one by one. A fast salvo of
               small meteors. All of them explode, and he aims at the ground under you. A dive into the ground: he
               comes out where you're running to, so turn around the moment he's gone. Walls of fire behind you that
               burn for 25 seconds, or outside a ring of fire all around you with one way out: he throws meteors into
               it until you leave, and then dives after you. And two illusions of himself that throw a meteor every
               second or two and burn away after 15 smg shots. When he dies he pulsates for two seconds and then
               explodes, with meteors flying everywhere. Get away from him.
Enforcer       nearly four meters tall and with a lot of health, one of them walks around the fourth zone. He keeps
               flying about with his jetpack and sometimes stops right above you: run, he comes down as a
               stomp whose shockwave hurts and throws you, less the further away you are. He lets out drones.
               His rail gun kills. The quick shot charges for a second and then holds still on where you are,
               so keep moving. The long one charges for four seconds, follows you and is aimed ahead of you:
               keep running until its line stands still, then stop. When he dies he explodes, so get away.
Flying torso   a torso without arms or legs on a jetpack, floating in the fourth and the fifth zone. It spits a stream of
               green plasma balls. Where they land they leave acid on the ground for a few seconds. Three looks: bare
               (8 balls), skullcap (fast, floats higher, 5 quick ones) and steel helmet (slow, tough, 16 of them).
Bone centipede a giant centipede wearing a human skeleton, in the second zone and one in the fifth. It slithers toward
               you and bites. From further away it squirts a jet of glowing acid at you that leaves a puddle for some
               seconds. Three looks: red, black (tougher, the longest jet) and amber (fast).
Infant spider  an infant's head on eight thin legs, in the third zone, its dark building, and the fifth. They crawl and hop
               toward you, crouch, and then jump at your face. Three looks: pale, veiny (hits harder, jumps
               further) and stitched (fastest). Move aside when one crouches.
               An acid suit keeps the acid of all of these off you.
Mine diver     a diver with a naval mine on a pole, buried in the ground until you come close. Then he bursts out and
               runs at you, and blows up when he touches you. Shoot him and he falls, and the mine goes off when it hits
               the ground. Shoot the mine and it goes off right away, but he swings it left and right.
Rat            small ones, outside and inside. Alone they run away from you, but they look for each other, and once
               there are enough of them together they attack. So does a single one when it's cornered or when you run
               into it. Walking over them does nothing to them. Each one snakes toward you at its own pace, and now
               and then darts aside or does a little hop.
Rabid dog      doberman (fastest, 70 health), rottweiler (slowest, 140 health, hits hardest) and german shepherd
               (in between), outside in the first four zones. They run at you in an unpredictable line with sudden
               darts and hops, circle you up close and jump at you. Every bite slows you down for about a second:
               to x0.5, the rottweiler's to x0.4. They are faster than you, so running away doesn't work.
Giant rat     as big as a person, fast, and jumps at you. Killed, it rolls onto its back, its belly bursts, and 10 to
               20 small ones come charging out.
Laser sniper   sits behind a window in the city and leads a red beam over the street. Touch it and he fires, and then again
               every 1 to 2 seconds for as long as he sees you. A hit takes 45 health but never the last of it. He gives up
               when he hasn't seen you for 60 seconds. He can be shot.
Drones         roam around in a zone and mind their own business until they see you. You hear them buzz by. When one is
               shot down a new one turns up somewhere far away from you after a while.

A rail shield (worn on the body) stops one rail gun hit and then needs 30 seconds to charge. One lies in the best
room of the fourth zone's first building.

They see you in front of them, and they hear you all around. How far depends on what you do, like in
mindfuck-sp: 1.5 m whatever you do, 12 m for walking (Shift), 22 m for running, 65 m for a shot, 70 m for an
explosion. Crouching is silent, except to the masked man at 3 m. Whoever hears something goes to look where it
came from. Inside, sounds only carry 28% as far. Every kind of enemy has its own distances in the editor.

Doors use mindfuck-sp's transition, and the whole game stands still until it is over.

CONTROLS
--------
Hold E         skip a cutscene
W A S D        move
Mouse          look
Space          jump, or up while you're in the acid
Shift          walk, quieter than running
Ctrl or C      crouch, silent, or down while you're in the acid
Z              lie down (takes a third of a second) and get up again, a jump or crouching gets you up too
Left mouse     shoot
Right mouse    scope (m24)
R              reload. The mossberg and the m24 are loaded one by one, shooting stops it
F              shoulder light. It hangs on your shoulder, not on your eyes: it sways when you move and lags behind when you turn
N              night vision goggles, when you wear them
1 to 4, wheel  the four weapons you carry
H              use the best medicine you have
E              take things, search bodies, doors and tunnels
Tab or I       inventory
Esc            closes the inventory, or menu (pauses), or back to the editor if you started from there
F11, Alt+Enter window or fullscreen

"pixels" in the menu: how big the picture's pixels are, like murk's. On a 1080p screen coarse is 480x270 (blocks of 4,
the default), normal 640x360 (blocks of 3) and fine 960x540 (blocks of 2). Blocks are always whole numbers, so in a small
window two of them can be the same. Weapons, hands and the HUD stay as big as they are with coarse, pixels included.

You start with the knife and the glock. The knife kills in one hit from behind, if they haven't noticed you.
Weapons: glock 19, mossberg 590, mp5, m24, colt 723. The glock and the mp5 take a suppressor (each its own), which
makes a shot carry only 22% as far. The m24 takes a thermo scope, which shows everything warm, also in fog and in
the dark. To put one on, hold it over the gun with COMBINE on. Right click the gun to take it off again, after its
rounds. In the first world a glock suppressor lies in the first zone's medium building, an mp5 suppressor in the
third zone's small one, and thermo scopes in the large ones of the second and the fourth.
Settings are kept in and-nothing-remained.cfg next to the exe.
Starting takes a few seconds (there's a bar). The first start after an update takes longest, because the graphics
driver has to translate the shaders. The result is kept in and-nothing-remained.shaders, which can be deleted any time.
If something goes wrong, and-nothing-remained.log says how long each step took.

You have weight: getting going and stopping take a moment, sideways and backward are slower than forward, a jump
is about 40 cm and landing costs you speed. Your head is remi-gaillard's, hung on springs: it moves with every step, and it
wobbles when you change direction, crouch, land, fire, are shot at or hit, more the closer you are to death. Bullets go
where the crosshair is, so all of it moves your aim. Recoil goes up and a bit sideways. Most of it comes back down by
itself, the rest you have to pull down, and it and the spread grow while you keep firing. Crouched there is less recoil,
lying down least. The crosshair is gone while you move. Stand still and it fades in as a cross that closes into a dot:
after 1.6 seconds standing, 0.8 crouched, 0.4 lying down.

Every sound is synthesized and then kept the way Half-Life and the first Counter-Strike kept theirs: mono, 22050 Hz,
8 bit, played back without smoothing. The game page can change that to 16 bit or 11025 Hz. A shot is a pressure
wave, a crack and a short body of noise, driven into clipping, and after it, separately, the metal of the gun
(src\gunsound.h).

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
  gunpowder + scrap metal or sheet metal          9 mm or 5.56 rounds
  gunpowder + nails or metal bars                 12 gauge shells or rifle rounds
  capacitors + copper wire                        batteries
  gunpowder + tin can or pipe                     40 mm grenade or rocket
  metal bars + copper wire or capacitors          rail slugs
  skull + string                                  skull necklace
  dog skull or gold tooth + string                tooth necklace

WORLD EDITOR
------------
"world editor" in the menu. Everything is saved by itself to world.txt next to the exe, and the game plays
that world. Delete world.txt to get the first one back.

zones    Where it opens. On the left what you can put down, in the middle the map of one zone, on the right what you're
         changing. Pick something on the left: the right side shows what the next one will be like. Click the map to place
         it (with Shift several). Click something on the map: the right side has its name, description and everything about
         it. Click nothing: the right side is the zone itself, with its land, weather, dangers, fog or sky.
         An enemy that's selected shows what they see and hear on the map.
         "look" (top right of the map) shows the zone itself instead of its map: fly around with W A S D, E and Q. "look
         at it" goes to what's selected. Everything on the right can be changed in there too.
         Items, props and single bones have a height above or under the ground. Over an acid tunnel or a hollow "on the cave
         floor" puts one right down there (again: on the next floor further down).
         "skull trench" and "loose bones": hold the left button and draw on the map, right click when you're done. Width,
         depth, how many bones, how many of them skulls, age and size on the right. A selected line can be dragged.
         "one bone": skulls, jaws, limbs, ribs, ribcages, spines, pelvises, shoulder blades, hands and heaps, one by one.
         "prop" puts something down outside: 24 kinds in four groups (war, ruins, wood, junk), each with a color, a
         size, a height and a direction. The ones that lie around by themselves are the small colored marks on the map.
         "show" (top left of the map) hides whatever you don't need to see while you work: buildings, enemies, items,
         every group of props, trees, rocks, wire and so on. What's hidden can't be clicked either. The game always has
         everything. Building mode has the same button, for its groups of props, enemies and items.
         An orange frame means two buildings or huts are too close together.
         Npcs, quests, quest items and notes are only marks on the map so far, the game doesn't show them.
the small window, top left
         All zones as boxes, the tunnels between them as lines. "bigger" shows it over the whole map. Click a zone to
         go there, double click nothing for a new one, drag a box to move it, drag from its red square to another
         box to dig a tunnel, click a tunnel to go into it.
acid     "acid puddle": a bowl full of it, any size and depth. "hollow": a cave under the ground. By itself it's dry,
         with a slider for how much acid is in it. Closer to the surface than its own size it breaks through and is
         full to the top. "acid tunnel": click a puddle or a hollow and then another one, or open ground for a new
         hollow. It is full of acid, has a width, and a slider moves its middle up or down. It comes up in a pit in
         the hollow's floor. Things and huts placed over a hollow get a tick "down in the hollow": then they lie or
         stand down there, and a hut is only its door. Each puddle can have as many tunnels as you like.
building Click a building or a tunnel on the map or the graph to go into it. Until you change something in there it's
         built by itself out of its seed. Top left are its rooms as boxes and the ways between them as lines. Click a box to work on that room.
         The big plan is the selected room, 18 x 18 tiles of 3 m. Under the boxes is what you can put there, on the right
         what's selected, or else the room and the building: room 1, 2, 3
         or 4 tiles high, wall, raised floor, platforms, stairs that climb one tile over one, two or three tiles.
         "floor you work on" is how many tiles up you put things, and every floor can be built separately.
         "concrete floor" is a closed upper floor, "solid block" fills one floor of a tile and leaves what's above and
         below it free, so walkways, corridors and tunnels can run over and under each other. Thin wall, doorway, wide
         opening, window opening, half wall, bars and guard rail stand on the edge between two tiles: drag along
         the edge, the right button takes them away. The tab "things" has the enemies, items and props.
         Doors, ladders and elevators to other rooms: pick one, click a wall, then pick the room it leads to top left
         (or "to a new room") and click a wall in there. Ways out: as many as you like. A building's come out of any
         of its four walls, a tunnel's of huts in any zone. "look inside" shows the room in 3D.
         "forget the changes in here" goes back to the one that is built by itself.
         made of    what a room looks like: old concrete, factory, boiler house, filthy tiles, sewer, storm drain, rusty
                    tunnel. All but the old concrete get steel gratings, railings and open stairs for platforms.
         props      89 of them in eleven groups, "<" and ">" goes through the groups: crates and cover, electrical,
                    machinery, pipes, cables, furniture, utensils and tools, trash, the dead, burning, lights. Pipes,
                    valves, windows and the like stick to the closest wall, others hang from the ceiling, and small
                    things put on a table lie on it. Every one that's placed has a color, a size, a height, and lights
                    and fires how strong they are. Burning trash hurts when you stand in it. Pipes, cable trays and air
                    ducts that are put next to each other join, and where a run stops it goes into the wall.
         light      what a placed lamp does: as it comes, steady, flickers, failing, slow pulse or broken.
         Buildings and tunnels nobody has changed get a mix of the texture sets and props on their own. What they're
         made of, how much stands around in them, how bright their lamps are, how far they reach, how dark the
         corners are, and how many lamps are colored, flicker or are broken is on the game page.
locks    Select a building, a tunnel's hut, or inside a door, elevator or way out, and pick what it "needs": nothing or one of
         four id cards. The panel comes by itself. The cards are items, put them wherever you want.
the zone's look: on the right of its map when nothing is selected. Every zone has its own, changing it changes no other zone.
         "copy a look" takes over another zone's, or one that "keep this look" put aside. The land (hills, or a concrete
         structure in the sky). Then fog or no fog, which decides what the rest is.
         city      the third land: "different land" builds other streets. Sliders for how many snipers and how high up the
                   mist starts. 1024 m at most. Buildings and huts placed in it become doors in the closest wall.
         no fog    weather   the same weather and hazards as with fog, and how far the land goes on
                    skies     24 ready-made ones: red whirl, violet storm, moonlit, cloud towers, red moon, pink
                              lightning, blue storm, crimson, black sky, golden hour, pale day, pastel dawn, ash,
                              toxic, rust storm, black sun, distant fires, abyss, aurora, milky way, ringed giant,
                              three moons, the eye, witch eye. A click gives all of it to the zone
                    top, middle, bottom   three layers of sky, each with its own color, stars and clouds (how many,
                              their bright and dark side, size, flat, torn or heaped, soft, how fast they go)
                    light     where the layers meet and how far they blend, the light in the clouds, the light on the ground
                    moon 1-4  moon, planet or sun: where, how wide, colors, phase, glow, rings, how fast it moves
                    stars, storms   turning, twinkling, falling stars, milky way; a whirling storm, lightning
                    Colors have three short lines for red, green and blue; click the color itself to write the numbers.
         Weather (clear, rain or snow up to 2000%), wind and the direction it blows in, thunder, hazards
         (barbed wire, how many props stand around outside, lightning strikes, steel hail, deep acid, rats outside and rats inside up to 500%, up to 12 drones, and after how many seconds
         at least and at most a new one comes when one was shot down), fog color, how far you see into it and where it starts.
enemies  The kinds of enemies. Make as many as you like: the model (soldier, orange hazmat, white hazmat, masked
         man, iron warden, enforcer, flying torso, bone centipede, infant spider, burning man) is only one of their properties, and so is the way they fight (soldier or phasing).
         gear            health, clothes, up to four weapons with a chance for each, what's in their pockets
         fight           damage, accuracy, reactions, ducking, speeds, where they go, how long they search
         senses          how far and wide they see, and how far they hear steps, shots and explosions
         special         only the head can be hurt, kneeling before they die, charging, electricity, phasing
         heavy           jetpack, stomp, drones, the rail gun's two shots, exploding when they die
         death           jumping at you and what the landing does, shaking and zapping before the end, vanishing, blood
         beast           which of its three looks, floating, spitting plasma or acid, the puddles, hopping, pouncing,
                         snaking, darting aside, circling, how much a bite slows you down and for how long
         fire            flaming rocks, the salvo, diving into the ground, walls and rings of fire
         rage            enraged with little health left, lightning behind a charge, spiked balls, illusions
         They wear what they wear for armor and loot, it doesn't change how they look. In their hands you
         see an smg or a rifle, whichever is closer to the weapon they got.
weapons  Every number of every weapon, in your hands and in an enemy's.
items    How many fit in one place, armor, healing, and how likely a thing lies around or is in a pocket.
recipes  What can be combined into what.
scenes   Cutscenes. Left: which one, when it plays (a new game starts, you get into a zone, you come near a spot, or
         never by itself) and who is in it. Middle: a map for putting people and spots down, buttons that add a clip
         at the red line, and the picture exactly as it will be at that second. Under it the timeline: drag clips,
         pull their ends, Space plays. Right: everything about the selected clip.
         place           where it happens: a spot in a zone, the capsule falling, the capsule landed
         you look        at a spot, a character, a screen, or a direction (drag in the picture to turn it)
         you move        to a spot or in a direction, with buttons for the length it takes to sneak, walk, run or flee
         text            who says what for how long. "It" talks over the screens, the radio or in a vision
         a character     appears, walks, faces something, stands, crouches, lies down, and is gone: vanishes, fades,
                         drops dead, is torn apart, or is killed by a drone or lightning
         the rest        explosions, lightning, sounds, shaking, black, the hatch, and what the screens show
         "test it" plays it in the game at once, "test from the line" from the red line on. When it's over, or with
         Esc, you're back in the editor.
game     You (health, speed, how heavy you are, how much your head wobbles, what you start with), sounds, drones, lightning, steel hail (size, how many, how many stay stuck, how long until they go off, the explosion), acid, batteries, blood, how much lies around.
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
The flying torso, the centipede and the spider by tools\creatures.py, each in three variants.
The two rats by tools\rats.py, each with three coats.
The three dogs by tools\dogs.py: 11 poses each, 1,584 pictures ("dog render pack" in obj\sprites.req).
The burning man by tools\burner.py: 9 poses, 432 pictures. His flames are drawn by the game.
The skulls and bones by tools\bones.py: 34 pieces from 16 sides and three heights, 1,632 pictures ("bones render pack").
The structure in the sky is made by src\skyzone.h out of the zone's seed.
The weapons in your hands are 2D sprites. The arms are modeled by tools\arms.py, the guns by tools\weapons.py with
tools\gunkit.py, and gg3d22d bakes every frame (tools\bake.js drives it, tools\vmpack.cpp packs the frames).
The weapons and arms from before are in stash\. The inventory's pictures are rendered by tools\icons.py with chest-nut's tools.
The finished pictures are in assets\ and go into the exe, so nothing of this is needed to build.

BUILDING
--------
build.bat finds the Visual Studio Build Tools, or g++. No libraries needed.
  obj\sprites.req   containing "render pack": render the enemies again (needs Blender and ..\multiplayer64)
                    "masked render pack", "warden render pack", "enforcer render pack", "orange render pack", "white render pack",
                    "torso render pack", "centipede render pack", "spider render pack", "burner render pack": the others. With "fresh" in it
                    too, pictures that are already in obj\ are made again, which a changed model needs
  obj\guns.req      make and bake the weapons again (needs Blender and ..\gg3d22d)
                    "look glock mossberg": quick pictures of the hands from all sides, obj\look_<gun>.png, no bake
  obj\icons.req     render the inventory's pictures again (needs Blender and ..\chest-nut)
  obj\autotest      one word a line, hidden and muted self-tests: check play zones inside guns men screens
                    editor worlds bag hazards thermo masked checkpoint effects kinds suits warden enforcer
                    arms black acid deaths big sky beasts goggles burner rooms diver caves rats dogs pixels
                    prone (lying down, recoil and crosshair in all stances, the shoulder light, drones) bones (trenches, loose
                    bones, every piece, climbing out, an item down in an acid tunnel)
                    hail (the steel hail and who it hurts, breaking bones, wet ground)
                    plans (600 made up buildings and tunnels: can everything in them be reached)
                    sets props (every texture set, every prop close up) lights (shoots out every light there is)
                    yard (every outdoor prop close up) solid (nothing may stop a shot, a look or a body where there is
                    nothing to see: goes through every prop and the whole world. Run it after adding or changing a prop)
                    city (the streets, the snipers) locks (doors, panels, cards) shelter (do roofs keep the weather off)
                    feel (weight, jump, head and recoil in numbers) sounds (measures the shots and writes obj\guns.wav)
                    boot (the real start and the real game loop, hidden: may never leave Windows without an answer)
                    bootagain (the next start) bootcold (a driver that has never seen the shaders). Run boot and
                    bootcold after every change to the shaders or to what gets loaded, the log says what took how long
                    skies (every sky in all directions, in every weather, the land to the horizon, the editor's pages)
                    trailer: films the trailer again (src\trailer.h) into trailer\, needs ffmpeg and ..\logo\intro
                    reel: films a bot playing through every kind of enemy (src\reel.h), the game's own sound, into
                    trailer\and-nothing-remained_gameplay.mp4 (always under 20 MB). Needs ffmpeg and 4 GB of space
  obj\before\       pictures (sheet_t_*.png) from before a change that must not change the look: the self-tests' new
                    ones are compared with them (tools\compare.ps1)
Every number of the game is in src\props.h (enemies, weapons, items, recipes, game). A line in one of its tables
puts it into the editor, the world file and the layout. The skies' numbers and the ready-made ones are in
src\skyprops.h, they are drawn by openSky() in shaders\sky.frag out of the noise from src\noise3.h.
Cutscenes: src\cutdata.h is what they're made of (and the first one), src\cuts.h plays them, src\crt.h draws what the
screens show, src\podmesh.h is the capsule, src\cutstab.h the editor's page. Self-tests: cuts, cutedit.

Fonts: Digital Numbers for the HUD, the menu and titles, Determination for the editor and item descriptions. The Vulkan headers in vkheaders\ are Khronos' own.
