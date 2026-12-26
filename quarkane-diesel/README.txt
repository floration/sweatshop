QUARKANE-DIESEL
Cocaine Diesel's movement, weapons, models, sounds and shaders without qfusion under them.
Netcode in Quark's design, UniverseBox sky, microhrtf 3D sound, maps from Hangtown's city generator.
Windows, C++17, Vulkan 1.3, no external libraries. One exe, everything is inside it.

KEYS
wasd                 move
space                jump, or the perk's first ability
shift / right mouse  dash, or the perk's second ability (right mouse zooms the longshot)
left mouse           fire            r        reload
e or g               gadget          q        last weapon
1-5, wheel           weapons         b        loadout
tab                  scores          t        chat
k                    respawn         esc      menu
f11                  fullscreen

GAME
Up to 16 players, bots fill in. Pick the mode and the map in PLAY.
35 weapons (9 of them melee), 5 gadgets, 12 perks. Pick them in LOADOUT.
10 ready-made classes with a bonus each in CLASSES. A new class starts on your next life. Gladiator ignores classes.
Damage you take stays on the health bar as an orange chunk and adds up while you keep getting hit. After 0.9 seconds without a hit it drains.
46 masks: 12 from Cocaine Diesel and 34 white paper ones. Pick one in MASKS, everyone sees it.

MAPS
CARFENTANIL   Cocaine Diesel's bomb map at night, with eight new openings into the districts around it.
              South: pill monument plaza and pharmacy. West: chemical canal and warehouse.
              East: three-level parking garage. North: rail yard and elevated station.
              Bomb sites are the original two rooms. Ladders work, 8 jump pads. The original's spikes are left out.
NEW CITY      a different generated city every match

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

PERKS (shift is the ability)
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

CLASSES
BRUISER    knuckles, berserk    melee hits 30% harder
ASSASSIN   knife, ghost         a kill refills stamina and gives 30 health
SNIPER     spear, spider        headshots hit 30% harder
MEDIC      yoyo, courier        heals itself and teammates close by
DEMOMAN    bat, boomer          own explosions barely hurt
TANK       sawblade, bastion    40 more health
RUNNER     katana, wheel        reloads 40% faster
TRAPPER    leech, chrono        traps, glue and leashes last twice as long
REAPER     scythe, vampire      every kill adds 10 max health, up to 50
GAMBLER    random every life    hits 15% harder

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
Skin and trim take the team color. Masks and the crown fit all of them, corpses keep the body.
With your own kit the perk decides the body: WHEEL runner, COURIER medic, BASTION tank, SPIDER sniper, GHOST assassin,
VAMPIRE reaper, CHRONO trapper, BERSERK bruiser, BOOMER demoman. HOOLIGAN, MIDGET and JETPACK keep the originals.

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
Matches without rounds end after ten minutes. When dead in BOMB or GLADIATOR, click to watch someone else.

MULTIPLAYER
PLAY hosts on UDP port 27977. JOIN lists games on the LAN or takes an address. For the internet, forward that port.
125 ticks a second. Client prediction and replay, delta snapshots, lag compensation, reliable events.

BUILD
build.bat finds Visual Studio Build Tools, or g++, and writes quarkane-diesel.exe and quarkane-diesel_prebuilt.exe.
The Vulkan SDK is only needed to change shaders/sky.*. Cocaine Diesel's shaders ship as SPIR-V in src/assets.pak.
Names listed in a file called test.req (sim, net, play, team, shots, modes, masks, class, comic, gear, fp, hud, guns, guns0, m0 to m7, and for carfentanil cf, cfp, cfb, cfm) run as self-tests after the build. Pictures land in obj.
Weapons, gadgets and projectiles are smooth shaded when they load. An edge stays hard above 50 degrees, unless the model already had it smooth. guns0 draws them without that.
src/cf.pak is the original carfentanil, packed by src/mp.cpp. A file called mp.req makes build.bat pack it again from ../leftovers.
src/cl.pak is the class bodies, generated by src/cl.cpp around Cocaine Diesel's rig. A file called cl.req makes build.bat generate it again.
Settings go to quarkane-diesel.cfg. The baked sky is cached in %LOCALAPPDATA%\quarkane-diesel.

CREDITS
Cocaine Diesel   code and shaders under the GPL, see GPL.txt; assets see CD_LICENSE.txt
Quark            the networking design
UniverseBox      sky, src/ubx
microhrtf        src/nanohrtf*, github.com/floration/microhrtf; head measurements SADIE II (University of York), Apache-2.0
dr_mp3, stb_image, stb_vorbis
