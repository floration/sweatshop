QUARKANE-DIESEL
Cocaine Diesel's movement, weapons, models, sounds and shaders without qfusion under them.
Netcode in Quark's design, UniverseBox sky, microhrtf 3D sound, maps from Hangtown's city generator.
Windows, C++17, Vulkan 1.3, no external libraries. One exe, everything is inside it.

KEYS
wasd                 move
space                jump, or the perk's first ability
shift / right mouse  dash, or the perk's second ability (right mouse zooms the longshot, sniper and scout)
left mouse           fire            r        reload
e or g               ability         q        last weapon
1 2 3                guns            4        melee
wheel                next weapon     b        loadout, or the movement in MOVEMENT mode
tab                  scores          t        chat
k                    kill yourself   esc      menu (also has KILL and VOTE)
f1 / f2              vote yes / no   f11      fullscreen

GAME
Up to 16 players, bots fill in. Pick the mode and the map in PLAY.
11 classes, 55 guns, 10 melee weapons, 10 abilities, 13 class abilities.
Pick a class in LOADOUT, then 3 of its 5 guns, 1 of its 5 melee weapons and 1 of its 5 abilities. The class ability is fixed.
No two classes share a gun. Every class remembers what you picked. Changes start on your next life. Gladiator gives everyone random things.
Damage you take stays on the health bar as an orange chunk and adds up while you keep getting hit. After 0.9 seconds without a hit it drains.
46 masks: 12 from Cocaine Diesel and 34 white paper ones. Pick one in MASKS, everyone sees it.

MAPS
CARFENTANIL   Cocaine Diesel's bomb map at night, with eight new openings into the districts around it.
              South: pill monument plaza and pharmacy. West: chemical canal and warehouse.
              East: three-level parking garage. North: rail yard and elevated station.
              Bomb sites are the original two rooms. Ladders work, 8 jump pads. The original's spikes are left out.
NEW CITY      a different generated city every match
              Parked cars, taxis, vans, trucks, buses and police cars, a gas station, a substation, a water tower,
              pylons and utility poles with wires, traffic lights, crosswalks, bus stops, phone booths, vending machines,
              hydrants, dumpsters, roadworks, shop fronts, fire escapes, rooftop machinery. Vehicles and big objects are cover.
Carfentanil has the vehicles, street objects and air conditioners too.
FROM COCAINE DIESEL
              BACKYARD, CARENTAN, COCAINE, DOWNTOWN, DUST, KUKUMENE, SHEPAS, SUMMER, TOWN, TRAIN, KRACH, SAND, SUICIDE, TOWER.
              GLADIATOR picks one of 17 small arenas. Colors are reconstructed, the old textures were never published.
BUILT WITH GGMAP
              FOUNDRY, OVERPASS, COURTYARD
GROWN WITH GGSCAPES
              VILLAGE, DRYDOCK, MOTHERSHIP, RUINS
Bots fall off SUICIDE and the GLADIATOR arenas a lot.

MELEE
LEECH     heals you a little on every hit
YOYO       hold it out and steer it
KNIFE      fast, 95 damage in the back, you run 12% faster holding it
BAT        sends people flying
SAWBLADE   hold to grind, slows whoever is in it
KATANA     every swing dashes forward
SPEAR      long reach, headshots count
SCYTHE     hits everyone around you and heals 8 for each
KNUCKLES   every third hit is an uppercut
HAMMER     slow and heavy, launches people

NEWER GUNS (hover any gun in LOADOUT to read what it does)
SHOTGUN    ten pellets                      SAWN-OFF   throws you backwards
9MM        poisons                          BURST      three bullets, half again as much in the back
CROSSBOW   a headshot kills                 SNIPER     zooms, a headshot kills
SCOUT      zooms, whoever it hits takes 30% more for 5 seconds
BUBBLE     heals teammates                  LASER      heals you while it hurts them
LAUNCHER   bounces, breaks into four        STICKY     sticks, explodes after a second
MINIGUN    ninety bullets                   BAZOOKA    a big rocket
ASSAULT    tiny explosions                  FLAMER     sets people on fire
PISTOL     bounces three times, 10 more damage each time
SMG        sprays and reloads fast          ROADGUN    slows
MINE       waits for someone to come close  RIFLE      every hit heals you 3
RAIL       goes through everybody           BLASTER    nine pellets that bounce once
COFFIN     goes through everybody and roots them
DEAGLE     rolls a die, eight damage times whatever comes up
CARDS      five in a fan
WAND       a random spell every shot: poison, fire, roots, slow, or 30% more damage taken
HAT        two rabbits that hop after people
DOVES      three birds that chase whoever is close
BOX-SAW    takes half of whatever health they have left
RINGS      links people for 6 seconds, half the damage to one also hits the others
Flamer, mine, coffin, cards and the magician's five are new. The rest are unused guns from Cocaine Diesel with new behavior.

ABILITIES (e)
AXE        two to throw                     MARTYR     you explode after two and a half seconds
FLASH      blinds                           ROCKET     two rockets from your hand
SHURIKEN   four stars                       MEDKIT     45 health, 25 for teammates near you
FROST      slows everyone close by          BOOSTER    three big jumps
TURRET     shoots by itself for 9 seconds   PULSE      shoves people away, wipes out shots in the air

CLASS ABILITIES (shift)
HOOLIGAN   dash and wall jump
MIDGET     small, climbs walls
WHEEL      rolls fast and keeps its speed
JETPACK    flies
COURIER    air jump and blink
BASTION    shield and ground slam
SPIDER     hold to swing on a web
GHOST      invisible until you attack or press it again. Hold jump to glide
VAMPIRE    pounce. A third of the damage you do heals you
CHRONO     drops a beacon. Press again within 7 seconds to go back to it with your old health
BERSERK    faster and up to 40% stronger when hurt. Hold to ram people
BOOMER     blasts you into the air. Explodes when killed
ILLUSION   you vanish for a second and a fake you runs on, which blinds whoever hits it. Shooting reveals you

CLASSES
BRUISER    berserk    melee hits 30% harder
           shotgun, tesla, leash, magnet, sawn-off
ASSASSIN   ghost      a kill refills stamina and gives 20 health
           9mm, crossbow, needle, voodoo, burst
SNIPER     spider     headshots hit 30% harder
           longshot, sniper, echo, scout, lance
MEDIC      courier    heals itself and teammates close by
           bubble, prism, bees, laser, balloon
DEMOMAN    boomer     own explosions barely hurt
           serpent, launcher, sticky, meteor, frog
TANK       bastion    15 more health
           minigun, bazooka, flamer, assault, anvil
RUNNER     wheel      reloads 40% faster
           smg, pistol, orbit, pinball, boomerang
TRAPPER    chrono     traps, glue and leashes last twice as long
           roadgun, mine, glue, mousetrap, cyclone
REAPER     vampire    every kill adds 10 max health, up to 50
           rifle, blaster, haunt, rail, coffin
GAMBLER    random     a different class ability every life, hits 15% harder
           deagle, jackpot, cards, swapper, splitter
MAGICIAN   illusion   one hit in seven turns into feathers
           wand, doves, box-saw, hat, rings

Every class has its own body:
BRUISER    huge boxer, mohawk, title belt, wrapped fists
ASSASSIN   hooded, scarf, throwing knives
SNIPER     ghillie cape, wide hat, eye scope
MEDIC      lab coat, face mask, head mirror
DEMOMAN    big belly, dungarees, ginger beard, hard hat
TANK       full plate armor, great helm, plume
RUNNER     racing helmet, singlet, inline skates
TRAPPER    fur vest, ushanka, rope, bear trap
REAPER     skeleton in a robe
GAMBLER    top hat, tailcoat, monocle
MAGICIAN   tailcoat, cape, curled mustache, top hat with a rabbit in it
Skin and trim take the team color. Masks and the crown fit all of them, corpses keep the body.
In Gladiator the class ability decides the body. HOOLIGAN, MIDGET and JETPACK keep the originals.

MODES
FREE FOR ALL  first to 25 kills
TEAMS         first team to 50 kills
BOMB          carry it to A or B and stand still for a second to plant. Stand by it for 4 seconds to defuse.
              30 second fuse, one life a round, first to 5 rounds, sides swap after 4
GLADIATOR     last one alive takes the round, first to 3. Nobody survives past 75 seconds
POWERMATCH    each team shares one health pool, all damage drains it, first to 3 rounds
CROWN         wear the crown for 30 seconds in total. Dying drops it
GUN RACE      every kill gives the next gun, 16 guns
ZONE          hold the ring for a point a second, first to 100. It moves every 45 seconds
MOVEMENT      everyone picks the game they move like, all in one match, first to 25 kills
Matches without rounds end after ten minutes. When dead in BOMB or GLADIATOR, click to watch someone else.

MOVEMENT MODE
Seven movements, each with the physics of its game: speeds, friction, acceleration, jumps, air control, dashes.
Everything else is the same for everyone: bazooka, rail, laser, knuckles, 100 health, same size, no abilities.
Press b in the match, or MOVEMENT in the menu, to pick. The new one starts on your next life. The number under the crosshair is your speed.
COCAINE DIESEL  runs 400. Shift dashes, and kicks off walls in the air. Hold space
QUAKE 3         runs 320. Hold w with a or d in the air and turn that way. No steering in the air. Tap space
CPM             a or d alone turns hard, w alone steers. Land on a crate or stairs within 0.4 seconds and jump again to go higher. Tap space
QUAKEWORLD      a or d alone, let go of w. No speed limit. Tap space
WARSOW          shift dashes and wall jumps. Holding w gains speed in a straight line, a or d turns, corners clipped after a jump cost no speed. Hold space
WARFORK         shift dashes and wall jumps. Holding w gains speed up to 925 and steers, a or d alone turns harder. Hold space
QUARK           runs 338. Shift dashes twice, also in the air. Space during a ground dash keeps its speed. Dash down into the floor and jump
                for a super dash. Hold right mouse to grapple (walls and ground, not players). Hold space
There is no crouching, so crouch slides are left out. CPM uses its published numbers, the others come from their source code.

MULTIPLAYER
PLAY hosts on UDP port 27977. JOIN lists games on the LAN or takes an address. For the internet, forward that port.
The first entry in JOIN is play.quark.casa, with its mode, players and ping.
VOTE in the menu calls a vote for a new mode and map, or to kick a player for 5 minutes. More than half of the players passes it at once,
half against stops it, otherwise the most votes after 20 seconds win. Bots don't vote. The host can't be kicked. 30 seconds between votes per player.
125 ticks a second. Client prediction and replay, delta snapshots, lag compensation, reliable events.
The server sends a checksum of its map. If yours is different, the game says so in red: everybody needs the same build.

BUILD
build.bat finds Visual Studio Build Tools, or g++, and writes quarkane-diesel.exe and quarkane-diesel_prebuilt.exe.
The Vulkan SDK is only needed to change shaders/sky.*. Cocaine Diesel's shaders ship as SPIR-V in src/assets.pak.
Names listed in a file called test.req (sim, bal, kit, net, ds, map, play, team, shots, modes, masks, class, comic, gear, fp, hud, guns, guns0, mv, mvp, netmv, vote, m0 to m8, and for carfentanil cf, cfp, cfb, cfm, and for the other maps mi0 to mi3, mp0 to mp3) run as self-tests after the build. Pictures land in obj.
Weapons, gadgets and projectiles are smooth shaded when they load. An edge stays hard above 50 degrees, unless the model already had it smooth. guns0 draws them without that.
src/cf.pak is the original carfentanil, packed by src/mp.cpp. A file called mp.req makes build.bat pack it again from ../leftovers.
src/cl.pak is the class bodies, generated by src/cl.cpp around Cocaine Diesel's rig. A file called cl.req makes build.bat generate it again.
src/mp.pak is all other maps, packed by src/mq.cpp. A file called mq.req makes build.bat pack it again; it clones the old Cocaine Diesel versions into obj for that.
gm.req builds the ggmap maps again (src/gm.cpp, needs ../ggmap), gs.req the ggscapes maps (src/gs.cpp, needs ../ggscapes). They land in maps. The .ggmap files there open in ggmap.
Settings go to quarkane-diesel.cfg. The baked sky is cached in %LOCALAPPDATA%\quarkane-diesel.

CREDITS
Cocaine Diesel   code and shaders under the GPL, see GPL.txt; assets see CD_LICENSE.txt
                 maps by the Cocaine Diesel team, from releases v0.0.2.22, v0.0.9.53 and v0.1.0.40; some assets there come from Warsow, CC BY-SA 4.0 and CC BY-ND 4.0
Quark            the networking design and its movement
Quake 3, QuakeWorld (id Software), Warsow, Warfork   movement in MOVEMENT mode, GPL
UniverseBox      sky, src/ubx
microhrtf        src/nanohrtf*, github.com/floration/microhrtf; head measurements SADIE II (University of York), Apache-2.0
dr_mp3, stb_image, stb_vorbis
