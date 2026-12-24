LINK
====
A small top-down adventure at 256x144 in the style of the 8-bit handhelds, with its own editor built in.
Run link_prebuilt.exe (Windows, any GPU with Vulkan). Nothing to install.

PLAYING
  Arrows or WASD   walk
  Z, J or Space    attack; talk or read when you face someone or a sign
  With the BALL    WASD walks, the arrows shoot (hold to keep going). Z throws one the way you face
  X, K or Shift    hold to charge a dash, then run until you hit something (steer away to stop)
  Tab or I         inventory
  C, V, B          use the item on slot 1, 2 or 3 (the keys 1, 2, 3 work too)
  P                next whole-game palette (Back on a gamepad)
  O                the painted look of the world map on and off, to compare it with the plain tiles
  M                sound on and off
  F1               editor
  F2               speed panel: change the numbers while you play (below)
  F11, Alt+Enter   fullscreen
  Gamepad          stick or d-pad, A attack/talk, right stick shoots the ball, B dash, X, Y and right shoulder are
                   the slots, Start inventory

WEAPONS
  The bag has a second page: go past its left or right edge, round and round. Pick a weapon there with Z; the
  yellow one is in your hand.
    SWORD        swings at what is in front of you. You stand still for it.
    BALL         shoots up, down, left or right while you walk any way you like. A ball takes some of your movement
                 along: it drifts sideways, flies further ahead and slower when you back away. It goes over holes,
                 water and ledges, cuts bushes, and stops at walls and people. Not while swimming.
  BALL SPEED, RANGE, WAIT, DAMAGE, DRIFT and PUSH are in the editor's SETTINGS, and in the F2 panel while you hold it.
  ATTACK SPEED counts for both weapons.

ITEMS
  Three slots at the right of the black bar, and a bag of 6x4. In the bag, move the cursor onto an item and press a slot's
  button to put it there; press it again to take it off. Equipped items are yellow in the bag. Z uses the first
  free slot. Tab closes it. The game waits meanwhile.
  Some items work by themselves while they are equipped, others when you press their slot's button.
    PLANK        always on. Lies down on the first tile (16 px) of any hole you walk into and stays there
                 until you are back on the ground. Its open sides hold you, so you can't walk along a trench
                 on it, and in a hole wider than a tile you stop at its end. You can jump on from there. It
                 only comes when you walk up from the ground, not out of a jump or off a cloud.
    RAFT         always on. Lies down on the first tile of water you walk up to. With 80% of you on it, it sails
                 off the way you were looking when it was laid, until something other than water is in front, and
                 waits there. You can walk around on it, and off it into the water; then it sinks. Its front
                 edge holds you until you let go of the direction you boarded with. The next one
                 comes when you walk up to water from land. It carries on from room to room. RAFT SPEED is in
                 the editor's SETTINGS.
    CLOUD        press. You float for 1 second over holes and water and can walk, dash, swing and jump
                 meanwhile. It flickers before it goes. Press again on the ground to start over, not out over a
                 hole or water. Planks and rafts are pulled in while you float and only come back once you're
                 on the ground. CLOUD TIME is in the editor's SETTINGS.
    WATER WINGS  always on. With them you swim. Without them (or a raft or cloud) you drown: you come back on
                 the last land you stood on and lose half a heart. Falling in a hole costs a quarter.
    HOP SHOES    press. Jumps 1.5 tiles the way you hold (or face), over holes and water and up or down
                 ledges one tile high. Nothing can hit you in the air. From up to half a tile away it also
                 clears anything solid that is one tile thick: rocks, signs, bushes. Not people.
                 Come down inside something solid (a rock, a wall, a person) and you bounce back the way you
                 came, down onto the first ground you pass over. Come down over a hole, from the jump or the
                 bounce, and you fall in; in water you swim or drown.

WHOLE-GAME PALETTES
  P trades every color on the screen for one from the chosen set: ORIGINAL or GOOCHIE 64. The art itself is
  not changed, and the choice is kept in link_palette.txt next to the exe. To add a set, make a folder called
  palettes next to the exe and put .hex files in it (one RRGGBB color a line, up to 256; the file name is the
  name shown).

THE WORLD
  The game starts on a beach, the first room of the real world map. Three screens so far, west to east:
    BEACH        sea to the left (it drowns you without the wings), rocks above and below, the way on to the right
    PALM SANDS   sand still, with the first palms, grass and trees
    JUNGLE GATE  north wins the game: YOU WON, then the beach again with every heart back. Rubies and the bag
                 are kept. The way south has a rock in it.
  They are on map 10 and are added to whatever world you have, saved ones too, unless rooms with these names are there.
  Edit them like any other. Any warp can win the game: set its EFFECT to YOU WON. tools\world_map.h puts them together.
  Where the game starts is START MAP in the editor's SETTINGS (F1): 2 the beach, 1 the dev map, 0 the village.

THE BEAUTY PASS
  The world map is painted over so it doesn't look like tiles: every tree, palm, rock and stone is drawn by itself, no
  two alike, the edges of the sand, grass and water don't follow the grid, and pictures go on from one screen to the
  next. It is drawn like an old anime cel: flat shapes, one even outline, one light and one hard shadow from the upper
  left, and small details from hand-drawn stamps. Still 4 colors in every 8x8. Only the look is different: walls, warps, bushes and saves are the same tiles as before.
  The editor always shows the plain tiles. A cell you edit there shows its new tile in the game, not the painting; new
  tile colors don't reach the painted cells. tools\beauty.h and beauty_plants.h paint every room of map 10 anew in each
  build from what its tiles are (sand, grass, water, cliff, woods, palm, rock...), into src\beauty.inc. It
  knows the pieces those three rooms are made of; a new kind of piece has to be taught to it (paint(), "read the
  tiles") or it is painted over with plain ground. To only paint, make a file obj\paint_only and build: the pictures are in
  test_results\beauty_0.png and on, nothing else is built. Delete the file for a full build.

THE DEV MAP
  Set START MAP to 1 to start here. First comes DEV FIELD, 40 x 22 tiles with a bit of everything: woods,
  bushes, tall grass, a hill with ledges and steps, ice, water, holes, rocks, signs, people and two slimes. The view
  follows you and stops at the edges. Its way out, in the south east, leads to one test room for every item in
  the bag, side by side, and at the far end one for the ball.
  Without the setting: in the editor's WORLD tab go to any room, here or in the village, and press T.
  The rooms are on map 99 and can be edited like any other. One that's missing is made again at the next start.
  Items are in src\items.h, the ball in src\weapons.h, their rooms in src\devmap.h. A new item without a room of its own gets an empty one.

THE ISLAND AND THE GREEN PLACES
  Six teleporter pads on DEV FIELD, just south of where you start, each with a pad to come back:
    ISLAND      100 x 56 tiles in one scrolling piece: desert, dark woods, a market, a castle on its own isle, purple
                fields. All 32 doors open. Behind them are shops, a museum, a throne room, caves and five boss rooms.
                The ALPACA STOPS are joined in a ring by pads. Bring the raft or the wings for the far bits and the
                plank for the gaps. The way into the FIRE TEMPLE is through the caves in the south east.
    FARMSTEAD   a farm, with a cottage and a tomb.
    PINE TOWN   clowns.
    MOSSWOOD    four cabins you can go into (two are shops), a mushroom hut, deep woods, and stairs down to the MOSS
                RUINS with a golem in them. Nothing in the shops can be bought yet; read what's on the counters.
    AGES COAST  in color: beach, meadows, a lake, sand bars to sail to, an old plaza with holes in its floor, and
                the SUNKEN SHRINE behind the door in the cliff. Bring the raft or the wings.
    THE ARCHIVE a hall of pads. The top row leads to 14 galleries, one per kind of tile (walls take two), with every tile
                of every pack laid out to walk round and collide with. The bottom row leads to scenes made of them:
                  BIT TOWN         houses, a hedge maze, and a hole into the CRYSTAL CAVERN. Two houses are open:
                                   GREEN MANOR (with an upstairs) and TIMBER HALL
                  CRYSTAL CAVERN   a 35 x 35 cave after its pack's own map
                  GIANT WOODS      trees you walk behind
                  THE CRYPTS       the same stone in gray, blue, gold and red
                  SHADE HALL       panels, pits and doorways in black and white
                  AGES HARBOR      piers, ponds and paving. LITTLE SHORE is the same idea, smaller
                  PYRAMID FIELD    tombs, a keep, a row of everything else
                  SKULL KEEP       a temple with two dungeons in it
                  ICE HALLS        a palace, then GLITTER CAVE, FROST HALL and LEAF HALL
  These rooms are on maps 100 to 104 and are added to whatever world you have, saved ones too. Edit them like any
  other. A deleted one comes back at the next start. They are put together in tools\packs_world.h,
  tools\packs_more.h and tools\scenes.h.
  Eight of the packs came in four Game Boy greens. tools\paint.h colors them: a list of what each part of a sheet is
  made of (leaves, wood, stone, water...) and four colors for each: outline, dark side, base, highlight. Every 8x8
  piece keeps to 4 colors, see-through included. The packs that came in gray (the crypts, SHADE HALL) are as they were.

GETTING AROUND
  Walk off the edge of a room and the screen slides to the next one. Doors close to a circle.
  On ice you slide the way you stepped on until you reach ground again. The keys turn you but don't steer, and there
  is no dashing. A hop sends you off in a new direction. If something stops you, a direction key pushes you off again.
  ICE SPEED is in the editor's SETTINGS.
  Cut bushes, swim (with the wings), climb ladders, don't fall in holes. Pushing against a corner nudges
  you around it. The top 16 px of the screen are a black bar with hearts, rubies and item slots; the world
  gets the 256x128 under it, so one screen of a room is 32 x 16 cells of 8 px. Bigger rooms scroll.
  The village has 25 rooms: a village road, woods, a ridge, a lake, a snowfield, six interiors,
  three caves, and people to talk to.


THE SPEED PANEL (F2)
  The game goes on, whole, with the numbers beside and below it, so you can walk with one hand and drag with the
  other. PLAYER SPEED, JUMP SPEED and ATTACK SPEED are times the usual (2 is twice as fast); the rest are the numbers
  behind them, plus dash, knockback, hearts, raft, cloud, doors and text. Drag sideways, roll the wheel or click the
  arrows; right click puts one back. A bright edge marks what you changed. SAVE writes link_world.txt like the
  editor does, RESET puts all of them back. F2, Esc or CLOSE closes it. The numbers are also in the editor's SETTINGS.

THE EDITOR (F1)
  F1 goes back to the game where you left it, with your changes in place.
  Ctrl+S saves everything to link_world.txt next to the exe. The game loads that file from then on;
  delete it to get the built-in world back. Ctrl+Z and Ctrl+Y undo and redo.
  Hover anything and the bottom line says what it does. Drag a number sideways or roll the wheel on it.
  Text boxes: click to put the cursor somewhere, drag to pick text, arrows, Home and End move (with Shift they
  pick, with Ctrl they go by words), Ctrl+A picks all, Ctrl+C, Ctrl+X and Ctrl+V copy, cut and paste.

  WORLD     Layers GROUND, DETAIL and OVER (keys 1 2 3), COLLIDE (4) and OBJECTS (5).
            Tools: PEN (B), BOX (R), FILL (F), RUB (E), PAL (P: change only the palette).
            Pick tiles on the left, drag for a block. Right drag in the room picks up tiles.
            BY KIND puts all packs together on 13 pages: GROUND, WATER, PLANTS, CLIFFS, HOLES, HOUSES, FENCES,
            WALLS, FLOORS, DECOR, THINGS, ITEMS and OTHER. BY PACK shows each pack's own sheet. Switching
            keeps the tile you had. Gaps between things on a page leave the room as it was.
            X and Y mirror. AUTO WALLS sets the collision along with the tile. C shows collision, H a grid.
            Wheel zooms, middle drag or arrows pan, Home centers. Click a dimmed room to edit it.
            T starts playing right where the mouse is.
            OBJECTS: actors, signs, warps and the start point. Click one to change who it is, what it says
            or where it leads (AIM IT, then click the spot). Right click adds an actor, Del removes one.
            Drag one to move it, with Ctrl held it snaps to the 16 px tiles (8 px with SNAP 16 PX off).
  MAP       Drag rooms around, make, copy, resize, rename and delete them. Rooms that touch are joined.
            The MAP number keeps separate places (outside, indoors, caves) apart.
  SPRITES   Every sprite and its frames. 4 colors per 8x8 tile plus see-through; keys 0 to 4 pick one.
            Add, copy, reorder, flip and shift frames, set the delay and the foot point, make new sprites.
  TILES     Draw on the tile sheets, set each tile's usual collision, animate tiles. KIND moves the picked tiles to
            another page; that is saved with the world. The built-in pages are in src\kinds.h.
  PALETTES  All palettes, 4 colors each, grouped by what they are used for most: ground, water, houses, people,
            enemies... The list leaves black out, as nearly every palette has it for outlines; you can still change it
            on the right. A change shows everywhere at once. WORLD and ACTORS tell by name which palette the picked
            tiles or thing use; (OWN) means the one the art came with.
            WHOLE GAME PALETTE at the top recolors everything at once (see below).
  ACTORS    Kinds of people, enemies, items and props: sprites, behavior, speed, health, damage, usual line.
            What people and signs say: Enter when done, Shift+Enter starts a new page. Pages are numbered with a line
            between them, and each opens a new box in the game. The note under the text tells when one is too long.
            Start a page with a tag to give just that page another frame: :143/16: is frame 143 with light and dark
            trading places every 16 frames, :143: is frame 143 as it is. Any frame and any number of frames up to
            9999 will do. The tag itself isn't shown in the game.
  FRAMES    The borders. NPC, SIGN and BAG each have their own (71, 102 and 28 to begin with): pick which one to change
            above the preview, which shows the real box over the room you were editing. 143 frames in three sizes.
            Hold the mouse on a frame to try it on, click to keep it, left and right step through them.
            PAPER is the color inside, INK the outline and the text; all frames share the two, and INVERT trades
            them. Saved with the world.
  SETTINGS  Walking, dashing, jumping, sword, knockback, slide speed, text speed, paper and ink colors.

  To make your saved world the built-in one, copy link_world.txt over data\world.txt and build.

SPEED
  Everything runs at 60 frames a second, on faster monitors too (src\pace.h).

MOVEMENT
  From the two articles it was modeled on: 1.5 px a frame as 2,1,2,1 (north and west start on the 2),
  1 px per axis on diagonals, slower in tall grass and on stairs, the dash and its bonk, corner nudging,
  the wait before a ledge hop, and the first game's pull to an 8 px half grid (off; SETTINGS turns it on).
  Sword timing, reach, knockback, swimming, ice and the slide speed are not in them and were set by feel.

BUILDING
  build.bat finds Visual Studio (or its Build Tools) and falls back to g++ (not tried yet). It makes link.exe
  and copies it to link_prebuilt.exe. The shaders are embedded; glslc is only used if the Vulkan SDK is there.

  The art is not in this repository. The Legend of Zink packs may be used in games but not shared, so to
  build from a fresh copy put these four files in uploads\ first:
    Legend_of_Zink_Asset_Pack.zip, LOZ_Ice_Zone_Update.zip, frames_1-bit.png, Zeldadx.fon
  and for the island and the green places these three (without them the game builds, but leaves those out):
    8bitadventure.zip, RPG_fantasy_tilesets.zip, gb_assets.zip
  and for MOSSWOOD and the AGES COAST, on top of those, these eight:
    200_GB_Zelda-Style_-_Tileset__Sprites_16x16.zip, gameboys_march_2k18.zip, Ages_Past_-_Land__Sea.zip,
    Ages_Past_-_Land__Sea_GBS_Optimizations.zip, Top-down_Gameboy_Asset_Pack.png, Tileset.png,
    RetroAdventure_PetricakeGames_PNG.png, ForestTiles.png
  and for THE ARCHIVE, on top of all those, these four (the .rar is unpacked with the tar that comes with Windows):
    GBStudioBasicTiles.zip, Meus_Tiles.zip, Unity_Black_White.zip, GB_Adventure_Environment_-_Demo.rar
  tools\bake.cpp turns them into src\art.inc and src\packs.inc. To look at new art first, make a file obj\look_only
  with lines like "3 uploads\Tileset.png" (zoom, then a png or a folder): the next build.bat only draws those with a
  16 px grid to test_results\look_*.png (tools\look.cpp). data\world.txt is only regenerated when it's missing.

CREDITS
  Tiles and characters: Legend of Zink Asset Pack and its Ice Zone Update. Text frames: frames 1-bit.
  The island: the 8-bit adventure pack, after its own sample map. The green places: RPG fantasy tilesets and the
  Game Boy outdoor assets. MOSSWOOD: 200+ GB Zelda-Style, Top-down Gameboy Asset Pack, RetroAdventure by Petricake
  Games, ForestTiles, Tileset and gameboys march 2k18. AGES COAST: Ages Past - Land & Sea.
  BIT TOWN: Bit Tiles by Marceles (https://marceles.itch.io/), CC BY 4.0, recolored for this game.
  CRYSTAL CAVERN and GIANT WOODS: Meus Tiles. The crypts: Unity Black White. SHADE HALL: GB Adventure Environment
  (demo).
  Font: Zelda DX.
