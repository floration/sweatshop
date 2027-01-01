LOW WATER
=========
A huge three-way territory war in first person, in the spirit of the big combined arms shooters. It is an original game: its own
world, armies, vehicles, map, look and music. It is not PlanetSide and uses nothing from it.

The water is gone. Three armies want what was under it.

9,000 fighters are in the basin at all times, 3,000 in every army. You are one of them and the rest are bots. There is no online
play. ARMY SIZE on the first page goes from 100 to 100,000 in every army. 10,000 runs on a fast PC; far beyond
that the war gets slow, and sizes over 10,000 have not been tried.

Play: run lowwater_prebuilt.exe (Windows, a graphics card with Vulkan 1.3). Nothing to install.


THE WAR
- Thirteen bases: three forts that cannot fall, and ten refineries, depots, relays and the Core to fight for.
- Stand within 10 m of a control point to turn it. More of you than of them turns it faster.
- Hold more than half of a base's points until the bar fills, and it is yours.
- You can only take a base that is linked to one of yours. The lines on the map show the links.
- 7 bases win the campaign. After 30 minutes the army with the most wins it; at a tie the one with more control points, then more kills. Then a new campaign begins.
- The gold ring on the map is where your army is pushing.
- Whoever holds the Core pays x0.5 for vehicles.

ARMIES
  HALDEN CORPS   HC-7 Maul: slow, 27 damage a shot
  VERDANT LINE   V9 Thresher: fast, 48 shots in a magazine
  NORTH ACCORD   NA-4 Lancet: accurate, no bullet drop

CLASSES (F is the ability; what each can carry is on the deploy screen, most of it needs a rank)
  RECON      scoped rifles; cloak for 9 seconds
  AIRBORNE   jump pack; a dash where you look
  MEDIC      tool that heals and revives; heals everyone within 9 m by 55
  ENGINEER   shotgun, tool that repairs vehicles; a sentry gun
  HEAVY      machine gun and rocket launcher; plus 90 shield for 8 seconds

VEHICLES (bought with supply on the deploy screen; supply comes faster the more bases your army holds)
  BADGER TANK     350   120 mm cannon, thick plates
  DART BUGGY      100   twin guns, fast, thin skin
  HERON GUNSHIP   300   flies, cannons and rockets
  CARAVAN APC     250   parked, its ramp opens and your side can deploy at it

HITTING THINGS
Every shot of yours draws a line from the muzzle to where it ends. Whoever you hit lights up, and over them stands the damage you have
done so far and a bar with what they have left. White is a hit, gold a head shot, red a kill.

YOUR FIRETEAM
Seven bots follow you, two of them medics. Q sends them where you look, Q again calls them back.

SUPPORT (paid with supply)
  4  ARTILLERY    220   12 shells where you look (rank 3)
  5  SCAN          80   shows enemies within 130 m for 20 seconds
  6  SUPPLY POD   120   heals and gives grenades back for 40 seconds

RANKS, ORDERS, CREDITS
There are 50 ranks. Three orders are open at any time, and a new one comes for each that is done. You get 1 credit for every
7 points, plus 25 for an order and plus 100 for a rank. Ranks 41, 43, 44 and 46 to 49 open no gun and pay 1,000 more.
The record page keeps your totals and shows what opens next.

ARMORY
Guns: 27 kinds, 81 guns. A rank opens a kind. The version of the army you fight for is free then, the other two cost 2,000 each, once.
  1 assault rifle, carbine, light pistol, rocket launcher   4 burst rifle   7 submachine gun   8 nail gun   10 shotgun   11 revolver
  12 machine gun   14 grenade tube rifle   16 sniper rifle   17 marksman rifle   19 dart rifle   20 grenade launcher   21 machine pistol
  22 breaching launcher   24 silenced rifle   26 rivet gun   28 hand cannon   29 flamethrower   33 anti-vehicle rifle   34 flak gun
  36 twin pistols   38 crossbow   39 shock baton   42 guided launcher
Parts: barrel, bolt, magazine, stock and ammo, five levels each for 60, 110, 190, 310 and 450 credits, so 5,600 for a whole gun. What each
level adds to the gun as it was:
  DAMAGE +6%    FIRE RATE +4%    RECOIL -10%    SPREAD -10%    MAGAZINE +15%    RELOAD -8% time    HANDLING -10% (aiming, swapping)
Scope, muzzles and piercing ammo are bought once for all guns they fit. SOLDIER GEAR has eight upgrades that help with any gun.
Skins: 17 that fit every gun, bought gun by gun, 8 for 500 and 9 for 2,000. Every kind has two special ones for 10,000, with a paint of
their own and a piece added to the gun. A click shows a skin on the gun before you pay. Skins change nothing but the looks, and only
guns you arrive with wear them, never one from the ground.
You carry these guns in the war; the bots and your fireteam still carry the ten old ones.


TESTING RANGE (on the first page)
A flat place with targets at 10, 25, 50, 100 and 200 m, some of them walking, and an APC to shoot at. No war, nothing is earned or lost.
  F1 to F7       seven presets: As it was, Snappy, Weighty, Punchy, Tactical, Smooth, and Standard (halfway between Snappy and Smooth,
                 with a little spread while aiming that the SPREAD upgrade shrinks), which everyone starts with
  Tab            the panel. While it is open, the buttons of the mouse still fire and aim beside it
GUN RACK, its first page: 27 kinds of gun, each made by all three armies with its own model, name, numbers and sound. That is 81 guns,
plus the ten old ones. Halden's hit hardest and are slow, Verdant's are quick with big magazines, Accord's are the most exact. Each has five parts
with five levels (barrel, bolt, magazine, stock, ammo) that you can see on the gun, a red dot or scope, a muzzle and piercing ammo where
they fit. Below them are five things to throw: frag, smoke, flash and anti-tank grenades, and mines. A gun rests on cover by itself
when you aim over it. Every gun, part and skin is free to try here. Smoke, flash, anti-tank grenades and mines are only in the range so far.
GUN FEEL, its second page: all 26 numbers, also to copy as text. They are saved by themselves and count for your own guns
in the war too, never for the bots. The little line on each bar is the Standard. The targets can be made to shoot back. The presets and numbers are in src/feel.h. Four walls on the left are there to climb: 1 m, 1.6 m, a window, and 2.1 m.

MOVING AND RELOADING (you only, bots do not do this yet)
  Climb    jump at a wall up to 2.2 m high: over it if it is thin, through a window, or onto it. The gun is down meanwhile
  Slide    crouch while running: about 8 m on flat ground, further downhill. You can shoot and aim; a jump ends it
  Reload   with a shot left it takes x0.8 of the time. Changing weapons or hitting with the butt keeps what was done, and it goes on from
           there. The shotgun takes its shells two at a time; pull the trigger to stop and fire


CONTROLS
  Mouse         look
  W A S D        move
  Left button    fire
  Right button   aim; rockets in the gunship
  Space          jump; hold to fly as airborne; up in the gunship
  Shift          run; boost in the buggy and the gunship
  Ctrl or C      crouch; down in the gunship
  R              reload
  F              ability
  G              grenade
  V              hit with the rifle butt
  E              climb into a vehicle or out of it; pick up the gun of a fallen soldier
  X              fire the grenade tube under the barrel, on the rifle that has one (testing range)
  B              next kind of grenade (testing range)
  Q              send the fireteam, or call it back
  1 2 3, wheel   weapons
  4 5 6          support
  M              map
  Tab            scores
  Enter          go, on the deploy screen; pressed early, you go as soon as you can
  Esc            menu (the war waits)
  F11            fullscreen
  F12            screenshot, saved next to the exe

Every key from W to Tab, except C and the wheel, can be changed under SETTINGS, KEYS, also to the middle and side mouse buttons. Aiming, running and
crouching can be held or pressed once, and the mouse has its own speed for aiming.

A jump still counts up to 0.13 seconds before you land or 0.1 seconds after an edge, and a click while a weapon comes up fires once
it is ready. Aimed shots are accurate once the sight is up.

Settings, ranks, credits and upgrades are kept in lowwater.cfg next to the exe. RESET SAVE in the settings deletes rank, credits,
upgrades, orders and record after a second click; settings and keys stay.


BUILDING
Run build.bat. It needs the Visual Studio Build Tools (or g++) and nothing else: Vulkan is loaded at runtime, its headers are in
vkheaders, and the shaders are embedded as SPIR-V from src/spv. If glslc is installed, the shaders are compiled again.
Success prints BUILD OK and copies the exe to lowwater_prebuilt.exe.

  src/main.cpp    window, input, settings file, loop
  src/app.h       player control, camera, deploy screen, HUD, menus
  src/keys.h      which key does what
  src/game.h      the war: fighters, bots, vehicles, shots, control points, fireteam, orders, support
  src/feel.h      how the guns feel: the numbers, the presets, and where the range's targets stand
  src/guns.h      the 81 guns: names, numbers, what is special about each
  src/gunsmith.h  builds their models and parts when the game starts, each under 3,000 triangles
  src/addons.h    the piece each special skin adds
  src/looks.h     ranks, prices, and the skins' names and colors; their patterns are in shaders/mesh.frag
  src/gang.h      spreads the bots over the processor's cores
  src/world.h     the basin, collision, walking maps
  src/sites.h     the bases
  src/mold.h      the tools the bases and props are made with
  src/skins.h     their sixteen textures, made at startup
  src/baked.h     opens assets/models.pak: soldiers, weapons, hands, vehicles, gear, with their textures
  src/models.h    the list of models, the soldiers' bones, rocks, trees and wrecks
  src/scene.h     posing everything for the picture
  src/render.h    Vulkan, and the crowd on the graphics card
  src/ui.h        letters and panels
  src/audio.h     sounds and music, all made at startup
  src/tests.h     checks without a window

Checks: write lines into test.req and run build.bat. Each line is one run: "war 600 1 3000" (seconds, seed,
fighters in every army), "models", "rules", "shots 0" to "shots 7" (7 is the range),"sound", "window". Results are printed, pictures are in shots.
"sound" also writes obj/firefight.wav: every gun in turn, then with the war around it. "shots 5" is a war of 10,000 a side.
"perf" (or "perf 2560 1440") measures the speed, alone in the file. Everybody further off than 48 m is sorted out and drawn by the
graphics card itself (shaders/cull.comp, crowd.vert); only the fighters close to you are posed bone by bone on the processor.

MODELS
assets/models.pak is finished and goes into the exe, so building needs no Blender. To make models again, Blender has to be installed:
write lines into models.req and run build.bat. Each line is one item of tools/make.py ("soldier_h", "rifles", "tank"...), with " fast"
behind it for a rough look; "pack" as the last line puts everything into the pak. With a file called models.only next to it, the game
itself is not built. Every item is sculpted twice, a fine version and a light one, and the fine one's surface is written into the
light one's texture. The uniforms are real cloth that falls over a body.
  tools/kit.py       the workshop: sculpting, unwrapping, baking, paint and wear, preview pictures in obj
  tools/soldiers.py  the three armies' soldiers      tools/guns.py      weapons and sights
  tools/hands.py     gloved hands on the weapons     tools/vehicles.py  tank, buggy, gunship, carrier
  tools/gear.py      packs, control point, sentry    tools/pack.py      makes the pak

Letters: Hardpoint and Tidepool, from ../fonts.
