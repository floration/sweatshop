MOLES
=====
A multiplayer shooter for up to eight centipedes, people or bots, each in a color of its own. Eat through ragged islands
floating under a blood moon, get faster with every bite, and shoot the others out of the sky. First to 20 kills wins
(5 to 50 in the menu), 8 seconds later the next match starts.
Windows, raw C++17 and Vulkan, no libraries. Run moles_prebuilt.exe.

CONTROLS
  Right mouse, Space   hold to eat toward the mouse
  Left mouse           shoot, hold to keep firing
  1 2 3 4 5, wheel     shotgun, rocket, grenade, railgun, laser
  A D                  walk, steer in the air
  W                    jump
  Tab                  score
  Esc                  menu; the match goes on behind it
  F11 or Alt+Enter     full screen
  Hotkeys, under Options and in the pause menu, changes all of them except Esc and F11, with two keys or mouse buttons for each.
  Settings has your name, what your centipede looks like, the volume of sound and music, and vsync. All of it is kept in
  moles_settings.txt next to the exe.
  The mouse stays inside the window while you play; the menu or alt-tab sets it free.

MAIN MENU
  First only a blinking "Press start": any key or click goes on to the title with Play game, Options and Quit.
  The title is the forged GRAVECRAWLER logo with a light that runs across its iron. It is a picture (src\logodata.h) that the
  self-test makes from the design in src\forgefonts.h ("fonts" in obj\autotest); the font it was made with is not shipped.
  Play game       the address of a host, Join, Host, and the games found on this network. Host leads to the map, the kills
                  to win, the number of bots, and Start. For a match against bots alone, host one with bots
                  Your name is in the settings; it counts from the next game on
  Buttons, lines to type into and frames are forged iron like the HUD (uiDraw in src\forge.h): what the mouse is on is
  polished and puts its legs out, and a light runs across it.
  Options         hotkeys, settings, how to play, and the level editor
  Esc goes back a page. Behind it all is a throat of flesh that never ends (src\tunnel.h): rings that come closer and
  squeeze, each made of something else: fat folded lobes, plated tentacles, ribs with thin teeth of bone, balls full of
  pustules, eyes that weep long drips, limbs with hands that reach into the opening, stitched tubes. Eyes blink and follow
  the mouse, there are maws and threads of slime. We fly down it, and it winds: the rings lie along a path that bends to all
  sides and are turned against each other, so the far end swings behind the walls. Every ring is a layer of its own and
  shifts with the mouse by as much as it is near. The rings in front have the light; every ring behind has six sevenths of
  the one before it, so the steps get finer and finer, and the far end is black. Nothing waits there.

STYLES
  Five looks for your centipede, in the settings, also during a match: Bone, Forged (riveted plates), Flayed (muscle, its ribs are
  the legs), Choir (screaming faces) and Saw (a chain with teeth). The host passes the choice on, so everybody sees everybody in
  the style they picked. Only the picture is different. The bots wear all five.
  While a Saw eats, its chain runs like a chainsaw: the teeth above race forward along the body, the ones below back, 9
  rounds a second, shaking and glowing.
  They are in src\styles.h. styleOf in src\isleplay.h is the only place that decides who looks like what, so that is where a
  style that belongs to a map would go.

WEAPONS
  They never run out. Changing to another one takes 150 ms. Everything a player fires has that player's color.
  1 Shotgun    25 damage to everybody who is hit by at least one of its five spines, no matter which or how many. One shot
               every 250 ms. The spines fly 1101 pixels, x1.5 as far as the railgun. Soil doesn't stop them: each one cuts
               a tunnel 11 pixels wide all the way it flies, and ends at the first centipede it meets or in the lake.
               Each leaves a thin line of smoke that drifts apart and is gone after 26 ticks
  2 Rocket     50 damage on a direct hit, one every second. Flies at 14 pixels a tick and bores through soil at 10
  3 Grenade    50 damage on a direct hit, one every second. Bounces, blinks and goes off after 2 seconds, or at once when it
               touches somebody
  4 Railgun    50 damage, one shot every 1500 ms. Hits at once, goes through soil and everybody in the way, 734 pixels far:
               twice the way from the middle of the screen to its corner. Whom it hits is decided
               on the straight line. What flies is a centipede with a fanged head: it winds in long uneven waves, different with every shot and the same on every PC, and
               that shape, head and fangs too, is what it burns into the ground (railOff in src\isleplay.h).
               It goes out segment by segment, from the mouth to the far end, the head last
  5 Laser      5 damage per hit, one hit every 50 ms (100 damage a second). Hits at once, 367 pixels far: from the middle
               of the screen to its corner. It stops at the first player, at soil and at the lake. It doesn't dig, it
               only scorches the soil, and it throws nobody
  Rockets and grenades leave smoke in the color of whoever fired them: small bubbles that grow together, painted like the
  clouds of the sky, with the light on their upper edge (drawSmoke in src\isledraw.h).
  Blasts       50 damage in the middle, still 40 at two thirds of the radius, then quickly down to 0 at the edge (blastDmg).
               They reach 53 pixels for a rocket, 59 for a grenade, and throw whoever they hurt hard enough to be hit again in
               the air. Your own only throw you
  Blast holes  What a blast takes out of the soil is not a disc: a ragged core, 12 bent shards and 7 thin forked cracks,
               up to x1.6 longer in the direction the shot was flying (carveBlast in src\isleplay.h). A grenade that
               lay still blows upward. Whom a blast hurts is still decided by the plain radius above
  All of it is spat out: the jaws fly open with every shot, for each weapon in its own way (drawHead in src\centipede.h).
  The slots at the bottom show what comes out. The rod under each fills up while it reloads, and it stays dark until it is ready.
  The one in use has its legs out, and lights run around its frame.
  The numbers are at the top of src\isleplay.h.

HEALTH
  You have 100, shown by the iron centipede in the upper left. Above 100 it lights up further, up to 200.
  At 25 or less its legs twitch, and a heartbeat gets louder and faster the closer you are to 0. It is part of the music's volume.
  Heart   in the middle of every map: +100, up to 200. At 200 you can still take it, so nobody else gets it. Back after 20
          seconds. It sits in a tiny cave of its own, away from the edge of its island (placeHeart in src\isles.h)
  Vial    five on each map: +50, up to 100. At 100 or more you can't take it. Back after 15 seconds
  Spur    four on each map: +1 to your highest speed until you die, from x6 up to x10. At x10 you can't take it. Back after 30
          seconds
  You take one when any part of your body is within 26 pixels of its middle.
  All three sit in a spiked ring of polished iron that turns slowly, with lights running around it. They are drawn x1.55
  as large as before and fill the ring, and behind each one the ring is filled with a dithered glow, a step duller than its
  own color (itemGlow in src\isledraw.h). Taking any of them sets off the same white flash: a ring that widens, stars, and
  crackling lightning that jumps off it (drawFrame, drawFlash in src\forge.h); no text says what you got.
  Whoever is killed by a shot flies apart, and the pieces have no color. Falling into the lake drowns you and takes one
  kill off your score. While you are dead your picture is grey, doubled, grainy and torn by stripes that jump (deathScreen in
  src\isledraw.h), and the health bar and the weapon slots break off the screen: the bar in slices, each slot by itself.
  They shake, hop up, each to its own side, and fall out of the picture. 1.7 seconds later you start again, far from
  everybody else. You always drop in from 70 pixels above the top of the map, at up to 13 pixels a tick, the camera goes
  down with you, and you can't be hurt while you fall and for 1.25 seconds after you land.
  The pointers around the picture show where the others are, in their colors, always the shorter way around the map, and the one
  with a heart in it where the heart is, while it can be taken. Closer than 450 pixels they have their full size; from there to
  1700 pixels they get smaller and darker. When you are above the top of the picture yourself, one of them in your own color
  stands at the upper edge where you are, and gets smaller and darker the higher you go.

MOVING
  Eating starts at 1.1 pixels a tick, and every pixel of fresh soil adds to it, up to 6.6 (x6.0) after about 600 pixels of
  tunnel, 3 seconds. Each spur adds 1.1 (x1.0) to that limit, up to 11 (x10.0). The legs of everybody
  show how fast they are: they start to glow at the tail, at x10 all of them do, and at the top speed thin streaks a few pixels long stay behind, along the way it goes. The faster
  you are, the wider you turn. In a tunnel that is already eaten you slowly lose speed again.
  Out of the soil you keep all of it; falls can take you past your limit. Holding eat while you fly into soil goes on eating at the
  speed you arrive with.
  Soil that is on nobody's screen grows back at once. Tunnels that are cut off by that get round ends (growBack).
  Left and right the map goes around in a circle. Positions just go on, and only looking up the ground wraps (wrapX in
  src\terrain.h), so the camera and the background never jump.
  The camera stops at the top of the map, an arrow shows how far above it you are.

MAPS
    Drowned Vault   4096x2560, about 90 ragged islands under a blood moon. Seven are long stripes for picking up speed
    The Furnace     4096x2560, nine huge islands and about 30 small ones in the gaps between them, under a green vortex.
                    Dark monoliths lean out of the rock in front of it, and the crosses on them only show from certain spots
  And every level you paint yourself: the Map button goes on to those.
  Six skies: Blood moon, Vortex, and Ice cavern (src\icecave.h): chains with hooks hang from its roof, some with a frozen
  body or a skull on them, and three huge faces in pain are cut into the ice like statues.
  And three you are inside of (src\skies3.h):
    Cathedral     gothic, but wired: three windows whose panes are rows of signs, a sigil in the middle one, a ring of signs
                  over them, shafts of light with dust, columns with seams of light, banners, censers on chains, an iron fence
    Gut           a tunnel of folds that squeeze slowly, one wave after the other; villi, cords of tissue, dripping slime
    Drowned city  seen from under the water: the sun in the surface far above, abandoned prefab blocks, some sunk to one
                  side, lamp posts, sagging cables, kelp, the concrete fence, fish and bubbles
  They start in Bruise, Blood and Trench.
  Every sky comes in 16 colors: Blood, Poison, Glacier, Bruise, Sulfur, Ash, Ember, Trench, Midnight, Plague, Nerve, Bone,
  Eclipse, Gangrene, Hellmouth, Last light (SKYCOL in src\vortex.h). It starts in its own one. Once you pick another color, it
  stays when you change the sky.
  18 soils: Graveyard, Catacombs, Rot, Ossuary, Drowned Vault, Crystal Nerve, Ironworks, Sulfur Pits, Marrow, Furnace,
  Permafrost, Mire, Abyss, Ash Fields, Verdigris, Womb, Abscess, Witchfire.
  What is buried in the soil is a choice of its own, and goes with every soil color and every sky:
    Bones           roots, skulls, mouths, eyes and screaming faces in the dirt (src\dirt.h)
    Flesh           the dirt is torn open over muscle, membrane, brain and packed gut, with coils, umbilical cords, cut arteries,
                    nerves, blisters, maggots, roots and opened bodies in it (src\flesh.h)
  Soil, Buried, Sky and Sky color in the pause menu (< back, > forward) change what you see, for you alone; everything that is dug stays. In a painted level
  they are part of the level, for everybody. Both built-in maps start with Bones.

PLAYING TOGETHER
  "Host a game" opens UDP port 47620, and Windows asks once whether that is allowed. PCs on the same network find the game by
  themselves. For the internet the port has to be open in the router: the button in the host's pause menu asks the router for
  that (UPnP) and then shows the address to pass on; if the router says no, forward UDP 47620 by hand. People can come and go
  at any time, and bots make room for them. The host's pause menu also has the map, kills to win and the number of bots.
  Everybody needs the same exe. Your name and the last address are kept in moles_net.txt next to the exe.
  A server that is always on (src\server.h): moles_prebuilt.exe --server hosts without playing, without a window, Vulkan or
  sound, so all eight places are free. The two maps take turns. With nobody there it rests, and whoever comes first gets a
  new match. What happens is written to moles_server.log.
    Linux VPS      (Ubuntu or Debian, 64 bit Intel/AMD) copy server\install.sh there and run it as root: bash install.sh
                   It installs Wine, downloads the exe from GitHub, and makes a service that starts again after a reboot.
                   Run it again after every new version.
    Windows        server\start_server.bat
    Settings       --map 1 or 2, --kills 20, --bots 3, --port 47620, --name Server, after either of the two
  UDP port 47620 has to be open there. To join, type its address under Play game in the main menu (address:port if the port is another one).
  How it works (src\match.h): every PC works out its own centipede, so moving, digging and shooting never wait for the network.
  30 times a second the host sends everybody what everybody did. The ground is never sent, only the digging, and comes out the
  same everywhere. Whoever shoots decides whether it hit, the host counts health, kills and the heart.

LEVEL EDITOR
  Under Options in the main menu. Everything is in the panel on the left:
    Brush           left mouse paints soil, right mouse erases
    Line            hold, drag, let go. With the right mouse it cuts
    Fill            left fills a closed hole, right removes a whole connected piece
    Island          puts down a random island of the chosen size; the right mouse rolls another shape
    Size, edges     how big the brush is, and whether its edge is ragged or smooth
    Width, height   in steps of 128: 1024 to 4096 wide, 640 to 3840 high. The lowest 130 pixels are the lake. Going smaller cuts
                    off the right side and the bottom; going back, or Undo, brings it back
    Soil            one of the 18 soils
    Buried          Bones or Flesh. The editor shows the torn patches, what lies in them comes when you play
    Sky, color      one of the three skies, in one of the 16 colors
    Graves          whether gravestones, trees and bones grow on the islands. They and the fossils show up when you play
  Wheel zooms, Shift + wheel changes the size, middle mouse or W A S D moves the view, 1 to 4 pick a tool, Ctrl+Z and Ctrl+Y undo
  and redo (80 steps), Ctrl+S saves. The dashed line is where the level starts over: what you paint across it goes on there.
  The game puts the heart as close to the middle of your level as it can.
  Play it starts a match with 3 bots; "Back to the editor" in the pause menu returns to where you were.
  Load also has copies of the two built-in maps to change. Levels are files in levels\ next to the exe, name.mole, 10 to 100
  KB each. Put somebody else's file there and it is in the list. If the window is closed with unsaved changes, they are kept
  as the level "unsaved". When you host, the guests get the level by themselves.
  The format and the limits are in src\level.h, the editor in src\editor.h.

THE LOOK
  640x360, drawn on the CPU, uploaded to a Vulkan texture and scaled up by whole numbers. Only the crosshair is not part of
  that picture: the graphics card draws it on top in real pixels (shaders\cross.frag), looking the same as before.
  The shape of the ground is 1-bit masks with 64 pixels to a word (src\terrain.h): craters and tunnels are one span per row,
  removed with AND-NOT on whole words. What the ground looks like is kept as ranges, from y to y, in every column
  (src\columns.h). Once a frame the part in view is unrolled from them. Level files hold ranges per column too.
  Nothing is blended: shading, smoke and dimmed menus are dither. Each of the 18 soils has 8 colors (PAL8 in src\theme.h), the
  skies have their own (SKY_PAL), so do the players (HUE_PAL) and the iron (METAL). Bones and skulls are SPIDER_PAL. Text has a hard black shadow.
  The HUD, the pickups and everything that is fired are small solids, lit pixel by pixel like metal and then kept as pictures
  (src\forge.h). There are six health bars: Tattoo, Scythe spine, Talons, Reliquary, Saw and Nails. g_bar says which one is
  used; only Tattoo is for now, the others wait to be unlocked some day.
  The music (src\music.h) is made by the exe too: 64 seconds that repeat.
  The soil (src\dirt.h) is clods, cracks, stains and grit made from bent noise and lit from the upper left, with roots, bones,
  nerves, mouths, eyes and faces buried in it. Below and to the left of every edge it has a side 7 pixels thick.
  Flesh is a height map: tubes and lumps are pressed into it, and one light from the upper left goes over all of it. Neither
  of the two changes the shape of the ground, so people with different ones can play together.
  What stands on the islands is lit by the sky, frame by frame (src\moonlight.h): a pale rim on the side of the moon, red light
  on whatever is in front of a burning cloud.
  The font is Double Homicide, 16px without smoothing, baked in from assets\ by build.bat; delete src\font_*.inc to bake it again.

THE MOUSE
  A frame first waits until the screen can take one, and only then reads the mouse, so nothing waits in a queue with an old
  mouse position in it (step() in src\main.cpp, vkBegin and vkShow in src\vk.h). The crosshair moves on every frame, at twice
  the rate of the monitor; the game itself runs at 60 ticks a second. Full screen (F11) is the most direct: in a window,
  Windows may add a frame of its own. Without vsync (Settings) frames don't wait for the monitor and can tear.

BUILDING
  build.bat finds Visual Studio Build Tools (or g++), builds moles.exe and copies it to moles_prebuilt.exe.
  Every PC makes the map itself, and g++ rounds some numbers differently: an exe built with g++ makes other maps, so it can't
  play together with the prebuilt one.
  With a file called obj\autotest present it also runs moles.exe --test, which plays without a window and writes pictures and
  log.txt to test_results\. All of it takes minutes; one of these words in the file runs only a part:
    look     the HUD, weapons and the heart     fight   damage, throws, times     menu    every menu
    isles    bot matches, the network           edit    the level editor          serve   the server and its memory
    sky      pictures of the sky                ice     the ice cavern              flesh   soil full of flesh, in every color
    pix      fingerprints of the maps' pictures, and how long every step of a frame takes
    hud      the six health bars, slots, pointers, pickups, dropping in, hotkeys, settings       music   the music
    styles   the styles of the centipedes       ideas    four more ideas for them (src\styleideas.h), only a picture
    gpu      pix, the crosshair and the mouse, and the real loop of the game for 3 seconds
  "join" and an address in it joins that server over the internet and plays there for 40 seconds.

FILES
  src\main.cpp   window, input, menus               src\ui.h        buttons, sliders, text fields
  src\isleplay.h movement, weapons, damage, soil that grows back    src\bots.h      the bots
  src\match.h    matches, host, guests, the heart   src\net.h       UDP messages and the router
  src\isles.h    the maps                           src\isledraw.h  players, weapons, effects, lake, HUD, score
  src\centipede.h  the body and how it crawls       src\server.h    the server without a player; server\ has its scripts
  src\level.h    painted levels as bytes and files  src\editor.h    the level editor
  src\terrain.h  masks and carving                  src\columns.h   ranges per column
  src\canvas.h   drawing into the ground            src\theme.h     all colors, work on several threads
  src\dirt.h     the soil and the horrors in it     src\relics.h    skulls, headstones, crosses, hands
  src\flesh.h    the soil that was alive
  src\bones.h    graves, trees, fossils             src\moonlight.h the light of the sky on them
  src\sky.h, clouds.h, vortex.h, icecave.h          the skies
  src\draw.h     font, sprites, ground              src\audio.h     synthesized sounds
  src\forge.h    the iron: HUD, pickups, shots      src\music.h     synthesized music
  src\keys.h     hotkeys, settings and their menus  src\styles.h   what centipedes can look like
  src\tunnel.h   the throat behind the main menu    src\logos.h, forgelogo.h, forgefonts.h   concepts for a title logo (pictures only)
  src\vk.h       Vulkan presenter                   src\tests.h, isletest.h, edittest.h, hudtest.h   the self-test
