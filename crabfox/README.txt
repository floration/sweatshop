CRABFOX
An endless forward-scrolling bullet-hell rail shooter. You are a flying crab over a sunset sea.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Run crabfox_prebuilt.exe to play without building.

CONTROLS
WASD          fly
mouse         aim the crosshair (the claws fire where it points)
left click    claw laser, hold for auto fire. Hitscan: it hits the instant you shoot. It can't touch bullets
right click   ZAP: a thick yellow beam wrapped in lightning, 3x the laser's damage, and it blasts every
              bullet along it (red ones too, and a key shot's whole group). It drains the ZAP bar (over
              the roll bubbles), which never refills on its own: each kill tops it up by about 1/8
Q             FLASH WAVE, only on a full ZAP bar (it spends all of it): a white flash, then a wall of light
              rushes away down the lane and wipes out every bullet and enemy it passes (big bosses just
              take a heavy hit). Its own kills don't refill the bar
space/shift   barrel roll: a quick dodge, nothing can hit you while you spin. Each roll spends one of
              3 bubbles (bottom left); they refill one at a time, 7 s each
E / right click   next comms line      ENTER   skip the intro briefing
esc           pause (Q in the pause screen gives up)
- / +         volume, M mutes
F11           fullscreen (alt+enter too)
F12           screenshot next to the exe

WORLD MAP
(The world's name slides in, in yellow, when you reach a world: THE OPEN SEA round the first levels, then each
island. The water between islands and the sky aren't worlds, so nothing shows there.)
Click on the title (or enter / space) to open the world map: low-poly 3D islands in a rippling sea, seen
from above, smooth shaded (normals from the ground's slope, colours blended by height and depth). You start in THE OPEN SEA world (HOME WATERS), where the Coral Deep and the Pillar Straits are, with
a side branch to Kelp Drift. Then come Jungle Island (palms, a smoking volcano with a glowing lava crater in
the middle, a straw hut on the beach, a painted tiki totem between two torches, a mossy stepped
temple with torches by its shrine door, and a secret level up in the
volcano's crater, VOLCANO CORE, reached from Monkey Temple), Desert Island (dunes, a red mesa, cacti, a large
and a small pyramid, a skeleton lying next to a treasure chest, vultures circling overhead), Snow Island (a
peak and snowy pines), Big City Island (skyscrapers with lit windows round a stepped tower with a blinking
beacon), Cloud Island (floating up in the sky on a puffy cloud belly: the crab sprouts wings and flies up to
it along a trail of glowing motes, and keeps its wings on the island and in its levels; billowing
cloud ground, a cloud castle with a rainbow behind it, golden stars) and
Space Island (up in space past the end of the sea, a chunk of moon rock with a craggy underside, glowing
crystals and asteroids going round it; the crab flies up to it from cloud island. The sea ends in a bank of
cloud past the big city, and the whole background changes as you go: the sunset over the sea, then white and
cloudy round cloud island, then black space with stars, nebulae and spiral galaxies round space island.
Moon rock and craters, a rocket on its launch pad, glowing crystals, satellites circling, a
ringed planet in the sky). Clouds drifting over the crab get a bubbly round hole cut through them (a boiling
white-rimmed peephole) so you never lose it.
If you saved a world.map before these islands existed, DEFAULT MAP in the editor brings in the new layout.
Each island has a run of levels with branches and a boss node (the spiked pad) at the far side.
WASD / arrows   walk the crab along a path to the next pad that way
click a pad     walk there (the shortest way over cleared pads); click the pad you're on to fly in
enter / space   fly into the level you're on
tab / F2        the level editor          esc   back to the title
Pads: gold = cleared, red with a flag = open, slate = locked. Clearing a level opens the pads next to it.
Levels nobody has made yet are playable placeholders (a generated first draft named after the pad).
After a level, the results card's click takes you back to the map. Dying: click to retry, esc for the map.
Progress is kept in crabfox_map.sav next to the exe.

LEVEL EDITOR
Open it with TAB on the title or the map (or the LEVEL EDITOR dev link, key 4). Two tabs, TAB switches.
LEVEL tab: the level of one map pad (< > at the top left picks which). Along the bottom is a timeline
with a lane for each kind of thing: ENEMIES (groups and Big Puffdar), JELLYFISH, TREASURE, PILLARS,
TALK (squad lines and banners) and END. Each keyframe is a diamond at the second it happens.
  click an empty spot in a lane     drop a keyframe of the picked kind there (1-9, 0 or the palette on the
                                    left picks; a lane falls back to its own kind). Snaps to 1/4 s,
                                    hold shift for free timing
  drag a diamond                    move it in time          right-click a diamond   delete it
  drag the ruler                    move the red playhead
  wheel / ctrl+wheel                scroll / zoom the timeline
  space (or TEST FLY)               fly the level from the playhead; dying, finishing or Q in the pause
                                    menu brings you back to the editor
  ctrl+z undo   ctrl+d duplicate   del delete   ctrl+s save   left/right nudge the picked keyframe
The middle shows the play area face on (dashed: where you fly) with what happens around the playhead.
Drag in it to place the picked keyframe. The right panel sets the picked keyframe's details:
  ENEMY GROUP     kind (the originals and every island's creatures), how many, formation, which way they come
                  in, and where (across / up)
  BIG PUFFDAR     the boss and his escort
  JELLYFISH       one, a line, a ring or a cluster, how many, where
  TREASURE CHEST  left, right or either side
  PILLAR ROW      four slots, each open, stone, or breakable
  SQUAD TALK      who says it and what (click the text to type)
  BANNER          big text across the screen
  LANE THING      one of the fifteen things from the jungle levels (see LEVELS), and where
  MAGMA GOLEM     the lava boss; the level goes on once it's beaten
  END LEVEL       the level ends here, once the enemies are gone
Nothing selected: the level's name (click to type), theme (CORAL DEEP: lit sea floor, DARK CANYON: the
pillar canyon, then the seven above-water jungle looks: LAGOON, RIVER GORGE, CANOPY, TEMPLE, LAVA FLOW,
CRYSTAL CAVE, NIGHT CANOPY, then one for each level of the other islands, DUNE SHORE to COSMIC RINGS;
click to cycle), length and a count of what's in it.
WORLD MAP tab: the map in 3D. Right-drag or WASD pans, wheel zooms.
  V move/select   drag pads, palm trees and island names about (an island's palms move with it)
  N add nodes     click the sea: a new pad, joined to the selected one (so you can chain a route)
  L link paths    click a pad then another to join them (or part them if joined)
  P palm trees    click a palm to grab and drag it, click the land to plant a new one
                  Q / E (hold) turn the picked palm, DEL deletes it
The right panel edits the picked pad (name, its level: timeline level / Coral Deep / Pillar Straits /
start, its file, boss, EDIT ITS LEVEL, make it the start, delete), island (kind, size, shape, delete) or
palm (turn, lean, size, shuffle its look, delete). Palms lean the way they're turned. A world.map saved
before palms were placeable gets the starting palms on load.
ADD ISLAND, SAVE MAP, UNDO, RESET PROGRESS and DEFAULT MAP are on the left.
Files (next to the exe): levels\<file>.lvl (one per level, plain text, one keyframe a line) and
levels\world.map. The editor saves what you changed when you test fly or leave.

LEVELS
Level 1, the CORAL DEEP: under water. God rays slant down from the surface, blue fog closes in,
caustics crawl over the sand, and kelp, coral and glowing anemones scroll past. Enemy formations
come at you until Big Puffdar turns up; popping it ends the level.
Level 2, the PILLAR STRAITS: still under water but deeper and darker (dimmer water, weaker god rays
and caustics, closer fog), a dodge-the-pillars run with no enemies. The pillars are built like the
Coral Deep's reefs (blue-grey blocks piled up out of the sand, coral on the ledges, kelp up the
sides), reaching from the sea bed to the surface, in rows of 4 slots across the lane, never more than 4 pillars a row. Each pillar is as wide as the
crab (about 2.3 with its claws); two side by side can't be squeezed between, and one empty slot is
a gap about 6 wide. It starts with single pillars, then 2, then 3 a row. Paler cracked
pillars with glowing orange seams come in next: shoot one 5 times and it blows apart. The normal
reef rock just takes the hits. Near the end each row has a single way through, and that last stretch's only
gap is plugged with cracked rock you have to blast. Hitting a pillar costs a shell, and a barrel
roll won't get you through rock. 40 rows, about 75 s.
After level 2 you go round again (level 3 is the Coral Deep, harder).
JUNGLE ISLAND's ground levels (all but the two above the canopy) have a few things standing in the way,
one or two at a time every 8 to 11 seconds: palm clumps and sea stacks on the beach, a river giant or a
mossy rock at the falls, carved columns and totems at the temple, single and forked lava-cracked spires at the
volcano, crystals and dripstone in the grotto. They work like the pillars: steer round, no rolling or
shooting through, a hit costs a shell. At least two of the four slots are always open, and they're in the
same places each time. Put a PILLAR ROW in one of these levels in the editor and only your own rows appear,
in that level's look (src\jungle_dodge.h).
LANE THINGS: every jungle level also throws in seven or eight of these, one every 8 seconds or so, in a shuffled
order (src\hazards.h, drawn by src\hazard_models.h):
  SWINGING LOGS   two logs on lianas, slip past on the swing
  FALLING TRUNK   a palm or temple column topples into the lane
  GEYSERS         bubbling spots that blow in turn
  LOW ARCH        rock you go over, then rock you go under (arrows show which)
  COCONUT BOMB    shoot it and the blast takes nearby enemies and bullets along
  VINE WALL       closes the whole lane: zap burns a hole quickest
  SPLIT CRYSTAL   shoot it and the shot splits to the three nearest enemies
  TOTEM HEAD      fires fans until you've shot out both eyes
  SPEED RINGS     six in a row, each worth more and a burst of speed; all six refill your rolls
  BATTERY BUG     runs from your crosshair, a full zap bar if you get it
  SPARE SHELL     rare, mends one shell, sits between two pillars
  THIEF MONKEY    swings off with a treasure chest, shoot it before it's gone
  SPLIT PATH      a rock wall down the middle: gold on one side, but enemies wait there too
  GUST            pushes you sideways for a few seconds
  STAMPEDE        boars charge past below and trample any enemy flying low
A level with its own LANE THING keyframes gets only those.
MAGMA GOLEM: the boss at the end of VOLCANO CORE (src\golem.h, golem_model.h). It climbs out of the lava; only the
diamond in its chest can be hurt. One hand attacks, the other covers the diamond, then they swap. The screen is six
squares (left / right, top / middle / bottom) and a frame closes in on the ones about to be hit: jabs, doubles,
row sweeps, whole-side slams. Magma balls follow into the squares left free, and one at you. A blow makes the
covering hand flinch, and the diamond is wide open for a moment while they swap. From 65% three small heads join
in, firing one shared pattern (wheel, bars, flowers). At 25% it goes mad (and you get a shell back): both fists at once, then pillars
flat, diagonal or rammed in upright, with the small heads firing through it. The level clock waits for the fight.
JELLIES: lots of friendly blue jellyfish float in every level, in formations: broken lines (some
links missing) that drift across the lane, rings facing you, and loose clusters. The Coral Deep has
10 formations (~70 jellies); in the Pillar Straits most gaps between rows hold one, the lines leading
from one row's way through to the next (~150 jellies). They never shoot. One laser hit (or
flying into one) collects it (+500). The HUD counts them, and the end of the level gives a medal:
PLATINUM for every last one (+25000: a big pop, a flash, confetti and a platinum trophy), GOLD for 80%
(+10000), SILVER for half (+5000), BRONZE for a quarter (+2000). The card counts jellies one by one when
there are few; with lots it starts slow and speeds up, done in about 3 s. The card stays up after the
count and the medal until you click (or press enter / space / E) to go on to the next level.
LOADING BOX: between levels, the screen fades into a black void full of stars with a neon grid
floor rushing under you, and neon wireframe shapes (cubes, pyramids, octahedra, icosahedra, spiky
puffdars, jellyfish) stand on the grid or float and spin overhead. The results card counts up your
jellies, drops the medal, and a loading bar fills for the next level. You can still fly and shoot.
Click the card away and the crab charges up in a rainbow glow outline, then shoots off towards the
horizon trailing a rainbow streak, into the next level.

COMMS
Every run opens with a radio briefing from your squad: Cmdr Barnacle (an old lobster who doesn't
understand a word they say), Shrimpy and Octavia (who only speak in brainrot), and Big Puffdar cutting
in to trash talk. They keep chattering through the flight: when you get hit, clear a formation,
max the chain, graze a lot, pop Big Puffdar, crash into a pillar, collect jellies, or crack your shell.

HOW IT PLAYS
Enemies arrive in groups and formations (line, V, arc, grid, rotating ring, column, diamond,
wave). They come in from far ahead, from the sides, from the sky, or rise out of the sea.
They hold station a fixed distance ahead of you and throw bullet patterns, then peel off one by
one (they flash and a red ring locks on) and dive at you. Shoot them on the dive for double points.
Only the ZAP (right click) pops shots. Every group of shots (a fan, a ring, a wall, a spiral, a burst)
has one random key shot in it, red too but glowing: zap it and the whole group pops (+5 each),
blinking white for a moment (harmless) before it's gone. Jellies fire whole rings: fly through
the middle of one as it reaches you for a RING BONUS (300 x chain), or pop its key shot to clear it. Notices like FORMATION CLEAR show
on the left under the chain; waves arrive unannounced.
  darts     aimed 3-way and 5-way fans
  spinners  rotating spiral streams
  jellies   rings that curl as they come at you
  lancers   fast aimed streams
Every island has its own creatures (an island's placeholder levels use them, the Coral Deep mixes
the sea's in with the originals as you go, and the editor's ENEMY GROUP can pick any of them):
  the sea     piranhas (no shots, charge you early), sea urchins (needle spirals, rise from the
              sea), eels (electric bursts), hermit crabs (heavy shell, tough, slow)
  jungle      poison frogs (spit fans), giant wasps (fast stinger bursts, dive early), spore toads
              (spore rings), thorn beetles (armoured, roll straight at you)
  desert      scorpions (fans), locusts (big weak swarms that ram you), cactus crawlers (needle
              spirals), vultures (drop out of the sky and dive almost at once)
  ice         arctic foxes (dart side to side, fans), frost bats (ice shard bursts), crystal
              spiders (freezing web rings), snowball yetis (armoured snowballs that roll at you)
  Each island's first level is hand-made in levels\ (jungle_1 PALM BEACH, desert_1 DUNE SHORE,
  snow_1 ICE FLOE, city_1 HARBOUR DOCKS, cloud_1 MIST GATE, space_1 LAUNCH PAD) and shows off its
  creatures; the rest are still placeholders. For testing, every node on the map is open for now
  (g_openAll in world.h; set it false to bring the locks back).
  and a second batch, two more per island (WALL: a whole sheet of shots with one gap where you were):
  the sea     mantis shrimp (jink about, then punch through you), anglerfish (a glowing lure, walls)
  jungle      coconut monkeys (sweep in on lianas, swing to and fro pelting you with coconuts, let go to dive;
              just one hangs off a palm on the map), toucans (seed fans from the canopy), snapper pods (man-eating flowers, pollen spirals)
  desert      tumbleweeds (bounce in on the wind, ram you), golden scarabs (temple guardians, walls)
  ice         penguin bombers (belly-flop dives), icicle wraiths (walls of falling ice)
  big city    news copters (searchlight, bursts), boomboxes (the bass drops in rings)
  clouds      puffballs (swell up and burst into rings), kite rays (gliding manta kites, fans),
              flying monkeys (feathered wings, red vests and fezzes; swoop out of the clouds in gangs
              of 4-6, weave about and throw aimed bursts of cloud-puffs; waves in MIST GATE)
  space       comet moths (fast, stardust tails, bursts), UFO saucers (ray spirals)
  big city    sewer rats (scurry about, come up from below), pigeon bandits (dive-bomb from above),
              traffic lights (a warning, then a beam of shots), taxis (tough, ram you fast)
  clouds      wind sprites (swirling little shooters), sky moths (dust rings), storm crows
              (lightning feather bursts), harpies (drop from above and dive)
  space       star mites (big swarms), crystal drones (laser shard bursts), nebula jellies
              (energy pulse rings), asteroid crabs (rocks with claws, very tough)
  BULLET SHAPES (goochie: fewer creatures sharing the same pattern; bullet-hell style shapes):
    FAN, SPIRAL, RING, BURST, WALL as before, plus
    FLOWER  petals of nested shots that open out (hermit crabs, snapper pods, sky moths)
    STAR    a five-pointed star that grows as it flies (sea urchins, cactus crawlers)
    BLADE   a flat sweeping bar, flat then upright, go over/under or sidestep (toucans, traffic lights, kite rays)
    SURGE   a cloud of shots that hangs, then rushes at you (spore toads, penguin bombers, asteroid crabs)
    ORBIT   two rings curling opposite ways into a lattice (crystal spiders, wind sprites, nebula jellies)
    CROSS   a spinning four-armed sprinkler (crystal drones, news copters)
    TWIN    two spirals turning against each other (scorpions, UFO saucers)
    HELIX   a double corkscrew aimed right at you (eels, storm crows)
  The bestiary's ATTACK preview shows each one.
  BIG PUFFDAR  the Coral Deep's boss, once every jelly of the level has shown up: double spirals,
            walls of bullets with one gap, flower rings, wide aimed fans. If it gets past you it
            comes back 80 s later. Popping it mends 2 shell, clears every bullet and ends the level.
The crab's shell is its hitbox against bullets (an ellipse over most of the shell; legs and
claws don't count). A bullet that crosses your plane within about 1.7 units of it without hitting is a
graze: +10 points. F1 opens the debug settings (the game holds still): "impact rings" (off by default) draws
rings on your plane where bullets about to arrive will cross it. Saved in crabfox.cfg.
"skip to next level" ends the current level on the spot (results, loading box, next level), for testing.
The UI is drawn on its own 720p layer and laid over the game through a soft N64-style blur (wider sideways than
up and down), so it matches the game's low base res without looking chunky.
"ui text size" (left/right) sets how tall the UI font's capitals are, 12 to 56 UI pixels (default 32 on the 720p UI;
the comms font follows it). "base size" (left/right) steps the game's base resolution by whole pixel
scales of the window (e.g. 1080 tall: 360x3, 270x4, 540x2): smaller base = chunkier pixels and a
bigger UI. Both are saved in crabfox.cfg (text_px, base_lines).
DEV LINKS, small text in the title's bottom right (click one, or press 1 2 3 4 5): CORAL DEEP and PILLARS start you straight
in that level with the intro skipped; TRANSITION starts you at the moment Big Puffdar pops, so you
see the fade out, the loading box and the results card, then land in the Pillar Straits. LEVEL EDITOR
opens the editor.
LEVEL SELECT (dev link 6, or L): every level on the map on one screen, a column per island (green: cleared,
coral: boss). Arrows / WASD or the mouse pick, enter or click plays it as a normal map run (it counts as
cleared and you land on the map after), esc goes back to the title.
BESTIARY (dev link 5, or B): a page for every island plus the bosses (A / D or the arrows), its creatures in
a list (W / S, wheel or click), and the picked one on a pedestal in 3D with its facts (health, points,
attack, group size). 1 IDLE turns it round, 2 ATTACK winds up and fires its real
pattern (fans, spirals, rings, bursts, walls) or rams you, 3 DEATH flashes, spins and bursts apart.
SPACE cycles the three. ESC back to the title.
MUSIC: both tracks are original and were made in REAPER (through usbTypeF's claude_bridge.lua) with the
sampled instruments in usbTypeF's library ("I:\AI LAB\Studio\lib", ReaSamplOmatic5000 track templates).
The sessions are "I:\AI LAB\Studio\bridge\Crabfox_Coral_Deep.rpp" and "Crabfox_Sunset_Sea.rpp".
  Coral Deep (underwater, 72 bpm, 32 bars, ~107 s loop): warm analog pad, string ensemble, ooh choir on the
  second half, fretless bass, sine sub, a tine e-piano figure through a delay, glockenspiel, pan flute lead,
  brush kit, shaker and triangle, bell-pluck bubbles, a dark drone, one shared ReaVerbate.
  Sunset Sea (surface synthwave, 140 bpm, Am F C G, 32 bars, ~55 s loop): 808 kick, snare+clap and hats,
  analog pluck bass, sine sub, synth-pluck arpeggio, string machine, saw lead in the second half.
  Tidepool Breaks (music\tidepool_breaks_loop.ogg, session Tidepool_Breaks.rpp): a 5:39 underwater liquid
  jungle loop, 170 bpm in F minor. Not in the game yet: at 32 kHz stereo it would make the exe about 20 MB.
Each render holds the piece twice; tools\bake_music.ps1 cuts the loop from the second pass (so tails wrap
seamlessly) and packs it as 32 kHz stereo IMA ADPCM into assets\music_*.cfm / src\music_*.inc.
The game crossfades between them in the loading box (Coral Deep theme for level 1, Sunset Sea for the pillars). F9 starts/stops recording the game's actual
sound output to crabfox_rec.wav (next to the exe); crabfox.log reports audio underruns on exit.
--shots writes test_results\seam_*.wav (the loop point of each track) and logs the seam size.
TREASURE: three chests sit on reef tops somewhere in the Coral Deep (gold bracket when in range).
Shoot one 3 times to pop it open: a gold coin spins up out of it and flies to you (+2500 x coins).
New enemies get a rectangular bracket that snaps in round them. When a bracket starts spinning and
blinking, that enemy is about to fire (red: it's winding up to dive at you).
Chained kills build a multiplier up to x8. Wipe out a whole formation for a bonus.
You have 3 shell (upgrades will raise that later), two legs each: every hit knocks two random legs off (they tumble away, leaving stumps),
and mended shell grows legs back. The crab has no wings at first; it grows its glassy beating wings
from the second time round (level 3 on). F1 "crab wings" shows them early. It gets harder the longer you last. Best score is kept in crabfox.sav.

BUILDING
build.bat compiles crabfox.exe with Visual Studio / Build Tools (found with vswhere) or g++,
then copies it to crabfox_prebuilt.exe. If the Vulkan SDK is installed it also recompiles the
GLSL in shaders\ into src\spv\*.inc; otherwise the committed SPIR-V is used.
Needs a GPU and driver with Vulkan 1.3.
The Vulkan headers live in vkheaders\. The fonts are baked in from assets\: Bigdex (by Khurasan, free for
personal use) for the HUD and menus, Bakso Sapi for what the squad says over the comms, and Determination
only to fill in the few characters Bigdex doesn't have (/ < > [ ] and so on). Pear Soda is kept as a fallback.
LOOK: the N64 pipeline from carpet. The world renders at 360 lines. Lighting, fog and the matcaps' texture
coordinates are worked out per vertex (Gouraud, per-vertex fog, texgen) and the matcaps use N64 3-point
filtering. Then the RDP pass writes a 16-bit picture (5 bits a channel, magic-square dither, anti-dither,
divot filter) and the VI pass scales it up with 5-bit horizontal interpolation and gamma 1.15. The HUD is
drawn into the 360-line picture before the RDP pass, so it gets the same 16-bit dither and VI blur as the
world (goochie's call: the old crisp version drew it after the VI). The sea and the water's surface are grids, so
the per-vertex fog has vertices to work with. Screenshots from --shots are window-sized.
Put an empty video.req file next to the exe and the next --shots run also records
test_results\level_select_and_combat.gif (walking the map, a level's box popping up, a fight with the laser
and the zap) and test_results\scoreboard_transition.gif (the level ending into the scoreboard, the count, the
medal, the launch away), each 426x240 at 20 fps, sized to fit Discord. The file is removed once the video is written.
Everything is smooth shaded. The crab and the enemy bullets use matcaps: assets\matcap_crab.png
and assets\matcap_red.png (goochie's red-magenta ball) are baked into src\matcap_*.inc (256x256 RGB)
on the first build.
Delete those .inc files to re-bake after changing a PNG.
If obj\autotest exists, build.bat also runs "crabfox.exe --shots": the game plays itself through the
Coral Deep, the loading box, the whole Pillar Straits run and back into level 3, and saves pictures and a
log into test_results\ (including the pillar-row layout check: every row has a way through).
If obj\autotest starts with the word golem, only the lane things and the MAGMA GOLEM are tested (0h*, 0g*).
It also renders the seven looks of the jungle island's levels, drawn in the game (src\jungle.h, test_results\0j*):
palm beach lagoon, vine river gorge, above the canopy, temple ruins, lava flow, crystal grotto, moonlit canopy.
These are the jungle island's real levels now, played above water with their own sky and fog:
Palm Beach = lagoon, Mango Falls = river gorge, Vine Canopy = canopy, Canopy King = moonlit canopy,
Monkey Temple = temple, Volcano Core = lava flow, Hidden Grotto = crystal grotto (test_results\0v* shows all seven).
Each has its own sky (jungleLookSky picks it, shaders\common.glsl draws it); test_results\0s_all_skies.png compares them.
The desert, snow, city, cloud and space islands have a theme of their own for each of their 22 levels too
(src\islands.h has the list with colours and fog, src\isl_*.h the scenery, shaders\skies.glsl the skies).
Along an island the sky moves on (desert: dawn to a sandstorm at nightfall; snow: morning to a blizzard by
moonlight; city: foggy morning, neon rain, subway, night roofs; clouds: pearl mist to the eye of the storm;
space: the last of the air to an exploded star), and also drifts while you fly a level. The island's landmark
from the map (pyramids, snowy peak, stepped tower, cloud castle, ringed planet) starts small on the horizon
and grows level by level. Pictures: test_results\0w* (every level) and 0x* (each island's skies, start and end).
