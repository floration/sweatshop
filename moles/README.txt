MOLES
=====
You are a mole on top of a deep hill. Dig wherever you like, for as long as you like. Sealed caves are hidden in the
soil: get close and the whole cave shows up as a black patch, but fog hides what is inside until you break in, and then
whatever lives there wakes up and comes for you.
Single player in real time, and a multiplayer mode called Archipelago. Windows, raw C++17 and Vulkan, no libraries. Run moles_prebuilt.exe.

THEMES
  The Theme button in the main menu switches between the two (and starts a new map). Same controls, weapons and digging in
  both; the look, the names, the map and what lives in the caves differ. The game starts in the graveyard.
    Mole hill      the original: 1920x1536 pixels, 22 colors, 34 caves.
    Graveyard      you are a skull spider or a centipede, in a graveyard over 1920x8192 pixels of ground with about
                   80 huge caves. Ten layers, each with its own soil, buried things and 8 colors:
                   The Graveyard, The Catacombs, The Rot, The Ossuary, The Drowned Vault, The Crystal Nerve,
                   The Ironworks, The Sulfur Pits, The Marrow, The Furnace. The deeper, the more dangerous.
                   The bar beside the small map shows how far down you are.
  Characters (graveyard only): click one of the two cards beside the main menu. Weapons, speed and health are the same.
    Skull spider   a white mechanical spider with a human skull for a body
    Centipede      a jawless skull with fangs on a long crawling spine. It shoots out of its mouth, and the head turns to
                   the mouse. Only the head can be hurt. The body drags behind, clings to ground in reach, hangs down
                   where there is none, and crushes humans it passes over (src\centipede.h)
  The spider holds nothing: it shoots out of its eye sockets, and the red points in them follow the mouse. The Nail Gun fires
  from both at once, everything else takes turns, and the web comes out of the first (muzzle() in src\game.h, drawEye() in
  src\skull.h; the skull itself is SKULL_ART there).
  Names in the spider theme, in the order used below: Nail Gun, Acid Spray, Skull Rocket, Bone Grenade, Spine Drill, Tooth Bomb,
  Coffin Charge, Grave Screw, Web Line, Bone Packer; coffins for crates. There are no
  worms and humans drop nothing, so health only comes back when you die and start again on the surface.
  Humans, 3x5 pixels each, 30 to 60 to a cave, hide from the spider in huts, around camp fires and on ledges. They run when it gets close
  and die when it steps on them. Everything of theirs is slow, to suit their size (src\humans.h):
    Rocketeer    fires homing rockets of one pixel that wobble, kick sideways and loop back. The spider can outrun them
    Grenadier    lobs grenades of one pixel in long slow arcs
    Gunner       fires bursts of 5 to 8 bullets with a machine gun: straight, faster than rockets
    Jetpacks     some rocketeers and gunners have one; they hover around you and follow you into tunnels
  Out of your 1000 health a rocket takes 30, a grenade 70 (40 from further away) and a bullet 10 (HUMAN_DMG in src\humans.h).
  All their shots blink between two colors. Rockets and grenades also have the four corners of a square around them, which
  turn three times when the shot is new and stay until it goes off.
  F1 opens a dev panel for the shots (src\dev.h): each kind flying in a loop, its two colors and its rate. The settings are
  kept in moles_dev.txt next to the exe; delete the file, or press Reset all, for the built-in ones (BLINK0 in src\humans.h).
  Huts hold four people, who come running out one after the other. They stop shots until they break: nine nails, any
  explosion, or the spider walking into them.
  Bullets, rockets and grenades can be shot down with any weapon or swatted with the claws. One that goes off beside humans kills them.
  The ten palettes are PAL8 in src\theme.h, one line per layer, darkest to lightest. All of them start in the purple black
  and wine of the sky, with a tint of their own on top. Everything in a layer, menus and HUD
  included, is drawn in shades 0-7 and gets that layer's colors last.
  Rock, which nothing can destroy, has four accent colors of its own in every layer (ACCENT in the same file, shades 8-11),
  always in a hue that layer's soil doesn't have. Nothing else may use them. The spider is
  the exception: SPIDER_PAL in the same file, white, two bone tones and nine reds, the same in every layer. So is the acid,
  four greens (ACID_PAL).
  The sky (src\sky.h) has its own ten colors too, SKY_PAL: nine reds and the white of the crescent moon. Four layers of
  clouds, three of land, stars, bats and embers slide past each other at their own speeds; clouds near the moon light up.
  The clouds (src\clouds.h) are dark masses that grow together, drawn only by the light on their edges, in hard flat tones.
  What stands on the hill is lit by that sky, frame by frame (src\moonlight.h): a pale rim on the side of the moon, red
  light on whatever is in front of a burning cloud, shadow on the side toward you. It changes as you walk and as the clouds
  drift, and gets weaker when they cover the moon. This light uses the sky's reds and the spider's bone tones.
  Fonts: Unbalanced for the mole hill, Double Homicide for the skull spider, both 16px without smoothing (initFont in
  src\draw.h). They are baked in from assets\ by build.bat; delete src\font_*.inc to bake them again.

ARCHIPELAGO
  The multiplayer mode: up to eight centipedes, each in a color of its own, shoot each other out of the sky. First to 20 kills
  wins (5 to 50 in the menu), 8 seconds later the next match starts. Play against 7 bots, host a game, or join one.
  Two maps, 4096x2560 pixels of open sky above a dark lake, always the same islands:
    Drowned Vault   about 90 ragged islands under a blood moon. Seven are long stripes for picking up speed
    The Furnace     nine huge islands with at least 175 pixels of air between them, under a green vortex. The crosses on the
                    monoliths in the background only show from certain spots
  And every level you paint yourself (LEVEL EDITOR below): the Map button in the lobby and in the pause menu goes on to those.
  Three skies: Blood moon, Green vortex, and Ice cavern, where insects and skulls are frozen into the ice (src\icecave.h).
  Soil and Sky in the pause menu change what you see, for you alone; everything that is dug stays.
  Left and right the map goes around in a circle. Nothing is ever moved back to the other side: positions just go on, and only
  looking up the ground wraps (wrapX in src\terrain.h), so the camera and the background never jump. Moon, vortex and stars
  stand still; the other layers of the background repeat on their own.
  Below and to the left of every edge the soil has a side 7 pixels thick in its own darker shades (drawSide in src\draw.h).
    Space           hold it to eat toward the mouse
    Left mouse      drill rocket, hold to keep firing (one every 0.3 s)
    Right mouse     grenade (one every 0.75 s). It bounces, blinks and goes off after 2 seconds, or at once when it touches
                    somebody
    A D             walk, steer in the air                 W       jump
    Tab             score                                  Esc     menu; the match goes on behind it
  Everybody has 100 health and nothing gives it back. A direct hit kills. A blast takes up to 75, less the further away it is,
  and your own only throws you. Whoever is killed by a shot flies apart. Falling into the lake drowns you and takes one kill
  off your score. 1.7 seconds later you start again, far from everybody else, and can't be hurt for the first 1.25 seconds.
  Soil that is on nobody's screen grows back at once. Tunnels that are cut off by that get round ends (growBack in
  src\isleplay.h).
  Hosting: "Host a game" opens UDP port 47620, and Windows asks once whether that is allowed. PCs on the same network find the
  game by themselves. For the internet the port has to be open in the router: the button in the host's pause menu asks the
  router for that (UPnP) and then shows the address to pass on; if the router says no, forward UDP 47620 by hand. People can
  come and go at any time, and bots make room for them. The host's pause menu also has the map, kills to win and the number of
  bots. Everybody needs the same exe. Your name and the last address are kept in moles_net.txt next to the exe.
  A server that is always on (src\server.h): moles_prebuilt.exe --server hosts without playing, without a window, Vulkan or
  sound, so all eight places are free. The two maps take turns. With nobody there it rests, and whoever comes first gets a
  new match. What happens is written to moles_server.log.
    Linux VPS      (Ubuntu or Debian, 64 bit Intel/AMD) copy server\install.sh there and run it as root: bash install.sh
                   It installs Wine, downloads the exe from GitHub, and makes a service that starts again after a reboot.
                   Run it again after every new version. Runs on Ubuntu 24.04: about 24 MB, 6% of a core with one player
    Windows        server\start_server.bat
    Settings       --map 1 or 2, --kills 20, --bots 3, --port 47620, --name Server, after either of the two
  UDP port 47620 has to be open there. To join, type its address in the lobby (address:port if the port is another one).
  How it works (src\match.h): every PC works out its own centipede, so moving, digging and shooting never wait for the network.
  30 times a second the host sends everybody what everybody did. The ground is never sent, only the digging, and comes out the
  same everywhere. Whoever shoots decides whether it hit, the host counts health and kills. About 20 to 30 KB a second for each guest.
  Speed: eating starts at 1.1 pixels a tick, as in the other modes, and every pixel of fresh soil adds to it, up to 6.6 (x6.0)
  after about 600 pixels of tunnel, 3 seconds. The faster you are, the wider you turn. In a tunnel that is already eaten
  you slowly lose speed again. Out of the soil you keep all of it; falls can take you past x6.0.
  Holding Space while you fly into soil goes on eating at the speed you arrive with.
  The drill rocket flies at 14 pixels a tick (1.6 to 11 in the other modes) and bores at 10 (2.6). Its blast pushes you.
  The camera stops at the top of the map, an arrow shows how far above it you are.
  All of these numbers are at the top of src\isleplay.h. The maps are made in src\isles.h (ISLEMAP, one line for each), the
  colors of the players in src\theme.h (initHues).

LEVEL EDITOR
  In the main menu. Paints levels for the archipelago. Everything is in the panel on the left:
    Brush           left mouse paints soil, right mouse erases
    Line            hold, drag, let go. With the right mouse it cuts
    Fill            left fills a closed hole, right removes a whole connected piece
    Island          puts down a random island of the chosen size; the right mouse rolls another shape
    Size, edges     how big the brush is, and whether its edge is ragged or smooth
    Width, height   in steps of 128: 1024 to 4096 wide, 640 to 3840 high. The lowest 130 pixels are the lake. Going smaller cuts
                    off the right side and the bottom; going back, or Undo, brings it back
    Soil            one of the ten
    Sky, color      one of the three skies, in one of six colors: Blood, Poison, Glacier, Bruise, Sulfur, Ash
    Graves          whether gravestones, trees and bones grow on the islands. They and the fossils show up when you play
  Wheel zooms, Shift + wheel changes the size, middle mouse or W A S D moves the view, 1 to 4 pick a tool, Ctrl+Z and Ctrl+Y undo
  and redo (80 steps), Ctrl+S saves. The dashed line is where the level starts over: what you paint across it goes on there.
  Play it starts a match with 3 bots; "Back to the editor" in the pause menu returns to where you were.
  Load also has copies of the two built-in maps to change. Levels are files in levels\ next to the exe, name.mole, 10 to 100
  KB each. Put somebody else's file there and it is in the list. If the window is closed with unsaved changes, they are kept
  as the level "unsaved". When you host, the guests get the level by themselves.
  The format and the limits are in src\level.h, the editor in src\editor.h.

CONTROLS
  A D               walk
  Space             jump / let go of the rope
  Mouse             aim, and look around
  Right mouse       dig with your claws in any direction; also climbs earth walls and scratches enemies
  Left mouse        use the weapon or tool (hold for a harder throw)
  1-0 or wheel      pick a weapon or tool
  W S               shorten / lengthen the rope
  Esc               pause          F11 or Alt+Enter   full screen          F1   dev panel (spider theme)
  The mouse stays inside the window while you play; pausing or alt-tab sets it free.

WEAPONS
  1 Pepper Gun      five pellets, hold to keep firing      5 Drill Rocket   bores through the ground, then explodes
  2 Acid Spray      see below                              6 Seed Bomb      bursts into six bomblets
  3 Turnip Rocket   explodes on contact                    7 Dynamite       3 seconds, very large hole
  4 Acorn Grenade   bounces, 2 second fuse
TOOLS
  8 Auger           bores a long straight tunnel
  9 Root Rope       swing with A D; it wraps around corners
  0 Dirt Packer     hold and draw with packed earth: bridges, steps, or a wall between you and them. Costs dug dirt
  1, 2, 3, 4 and 9 never run out. Crates in the caves refill the rest.
  Health pays for everything. You have 1000. Digging takes 1 for every 10 ticks of removing earth (about 6 a second), every
  shot takes 10 (the Auger too), the Acid Spray 50; the rope and the packer are free. Paying can't kill you: a shot you can't
  afford doesn't fire, and digging is free at 1 health. The numbers are HP_MAX, DIG_STROKE and WCOST in src\draw.h.
  Acid Spray: one click sprays for half a second in a sweep on the side the mouse is on, from straight down up to 60
  degrees above level (ARC_UP). Fresh drops cut through up to 7-10 pixels of earth on the way, less the longer they fly
  (PUNCH), so grass, twigs and crumbs don't stop them. Then they stick to earth, huts and whoever they hit, fizz for a moment, then
  melt their way down and drip out of the holes they make, for up to 11 seconds. Rock only makes them run off to the side.
  They don't hurt you (src\acid.h).

CAVES
  (Mole hill.) About 34 to a map, more dangerous further down. Enemies follow you out through the tunnels you dug.
  Beetle       crawls on floors, walls and ceilings, leaps when close
  Bat          fast and erratic, sleeps hanging from the ceiling
  Bone Spider  keeps its distance and spits
  Weasel       deep caves only: tough, fast, pounces, and digs through if you wall it off
  Worms in the soil and some dead enemies give health. If you die you start again on the surface; the hill stays as
  you left it. Bright blue rock can't be removed.
  Breaking into a cave always leaves a way through as wide as the mole, even from a hole one pixel wide: the rest of the
  wall caves in, rock included if it is in the way. You can still pack it shut afterwards.

THE GROUND
  1920x1536 pixels, held as 1-bit masks with 64 pixels to a word (src\terrain.h): solid, rock, earth behind, scorched,
  fogged. Craters and tunnels are one span per row, removed with AND-NOT on whole words; popcount says how much came out.
  Caves are sealed; a fogged pixel beside an open, seen one means a wall was broken (shifts and ORs over the whole map,
  about 50 microseconds). That cave's fog then dissolves everywhere at once in 0.3 s, in the order of the 8x8 dither.
  The picture is 640x360, drawn on the CPU, uploaded to a Vulkan texture and scaled up by whole numbers.

THE LOOK
  Atari style without the hardware limits: 22 colors (src\base.h) and nothing in between, no blending anywhere. Shading,
  shadows, smoke and dimmed menus are all dither. Every soil layer has three flat colors and three patterns of its own:
    topsoil     dashes, crumbs, 8x8 ordered dither       teal        chevrons, zigzag, XOR squares
    loam        diagonals, crosshatch, plus signs        blue        10 PRINT maze, Sierpinski triangles, rings
    clay        waves, halftone, scanlines               the deep    basket weave, diamonds, stars
    sandstone   bricks, 8x8 ordered dither, columns      rock        Floyd-Steinberg error diffusion
    moss        fish scales, checkers, big zigzag        packed dirt bricks
  Two kinds of fog of war: soil you haven't been near is slanted hatching, and stays uncovered once the mole, a shot or
  an opened cave has been within a small radius of it (SIGHT in src\terrain.h). Caves look like
  that soil too until the same radius touches them; then the whole cave turns to black, dotted murk until it is opened.
  Patterns are in pattern() and the table that assigns them is LAYER, both in src\terrain.h.
  The spider theme uses none of that: its soil (src\dirt.h) is clods, cracks, stains and grit made from bent noise and lit
  from the upper left, with roots, bones, skulls, nerves, maggot holes, mouths, eyes and faces buried in it, and giant
  faces and skulls in the back walls of the caves. SOIL sets the dirt of each layer, HORROR how much of what lies in it.
  DREAD does the same for the big things: choirs of screaming skulls, heads clawed by their own hands, reaching arms, flesh
  full of eyes, round mouths, curled up bodies, winged eyes and entrails. One of each: test_results\91_dread0-2.png.
  Soil you haven't been near is black there, with pulsing veins.

BUILDING
  build.bat finds Visual Studio Build Tools (or g++), builds moles.exe and copies it to moles_prebuilt.exe.
  With a file called obj\autotest present it also runs moles.exe --test: checks the bitmap code against a per-pixel
  version, digs into the caves, fights every enemy without a window and writes pictures and log.txt to test_results\.
  That takes minutes; with the word light in that file it only tests the light on the graves, with acid only the
  acid and what things cost, with isles only the archipelago, with sky only pictures of the sky,
  with ice only the ice cavern, with edit only the level editor, with serve only the server and its memory.
  "join" and an address in it joins that server over the internet and plays there for 40 seconds.

FILES
  src\terrain.h  masks, carving, fog, map maker     src\game.h   mole, weapons, enemies, HUD
  src\draw.h     font, sprites, sky, ground, fog    src\main.cpp window, input, menus
  src\plants.h   the giant carrots and mushrooms    src\theme.h  the ten palettes and layer names
  src\skull.h    spider theme: player, enemies, items; src\sky.h its sky     src\bones.h  spider theme: graves, trees, fossils
  src\centipede.h  spider theme: the centipede, its body and how it crawls
  src\dirt.h     spider theme: the soil and the horrors in it
  src\relics.h   spider theme: skulls, headstones, crosses, statues and hands, modeled as solids (skullShape, tombShape),
                 lit from the upper left and turned into pixels once at the start; all of them: test_results\89_relics.png,
                 the skulls up close where they lie: 90_skulls0-3.png
  src\humans.h   spider theme: humans, their rockets, grenades and camps
  src\acid.h     the acid spray                     src\acidtest.h its self-test
  src\isles.h    archipelago: its maps              src\isleplay.h  its movement, weapons, soil that grows back
  src\match.h    archipelago: matches, host, guests src\net.h       UDP messages and the router
  src\bots.h     archipelago: the bots              src\isledraw.h  players, lake, HUD, score
  src\isletest.h archipelago: its self-test. It also starts a second moles.exe that joins over a bad connection
  src\server.h   archipelago: the server without a player, its settings; server\ has the scripts that start it
  src\level.h    painted levels as bytes and files src\editor.h    the level editor; src\edittest.h its self-test
  src\vortex.h   the green vortex and sky colors   src\icecave.h   the ice cavern
  src\audio.h    synthesized sounds              src\vk.h     Vulkan presenter
