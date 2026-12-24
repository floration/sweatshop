CHEST NUT
=========
A browser game you leave open in a tab. Open index.html. That's the install.

You start with 100 chests. One more shows up every minute, and the tab title
counts them: (101) chest nut, (102) chest nut... Forget about it, keep browsing,
notice it says (539), go pop them all.

THE SCREEN
  Left      you, in a hood: level, attributes, bonuses. The tabs with the e-peen
            monument and the brags are hidden for now (nav in src\page.html;
            they need a wider #left, and their shots back in tools\build.ps1)
  Monsters  a second column, left of the ground. On trial, only there to look at:
            hit one and it bursts, but it drops nothing. Always the same size as
            the chest tower.
            The Colossus, twice as tall, lives in The Furnace. There it is the third
            one and then every twelfth: it takes 12 hits and cracks open halfway
  Middle    the ground, where loot lands under a pile of name labels
  Tower     the chests, one wide, standing next to the inventory
  Right     what you wear, and a bag where gear takes up real space. The tabs
            under it are 12 x 10 cells each: equipment, materials (cogs,
            gems, monster parts), consumables (food, vials, scrolls, orbs) and
            special (dolls, cards, books, boxes, coins). Which item goes where
            is TAB_GROUPS and TAB_ITEMS in src\gear.js
  Messages  one at a time, over the buttons at the bottom of the ground

ONE LAYOUT, 720P TO 4K
  The page is laid out once, for 1280 x 720 units, and scaled as a whole: 720p x1,
  1080p x1.5, 1440p x2, 4K x3, by the real pixels of the screen (Windows scaling
  and the browser's own zoom change nothing). Nothing moves or gets hidden. More
  width goes to the ground, less height (a browser with its bars, down to 600
  units) makes the two columns shorter and the gaps smaller. Sizes in between get
  a scale in between, a bit softer. Under 1280 wide the page scrolls sideways.
  There are two sets of art, small and one and a half times as big (x_<name>,
  chest, mob_), so x1 and x1.5 are pixel for pixel, x2 and x3 are those doubled.
  In src\style.css a px is a unit. fit() in src\game.js picks the scale, the top
  of src\art.js explains U, R and K.

CONTROLS
  Tower         click a chest, or hold for faster and faster (Space pops one)
  Map           the world map (top of the page, or M; Escape closes it). Click a
                place next to one you have been to and you are there, places you
                know are always open. Every zone has its own ground, monsters
                and chests. What you leave on the ground waits for you there
  +100          puts another 100 on the stack, no waiting (top of the page)
  720p          the game as it looks in a 1280 x 720 window, black around it
                (top of the page). Click again for the whole window
  Labels        click to pick up, or hold and sweep across several
  Hide labels   only the items, nothing is buried. Click or sweep the items
                themselves to pick them up. Click again for the labels
  Showing all   loot filter: everything, no junk, rare and up
  Grab good     picks up everything that stacks, then rare or better gear
  Sell rest     sells what is left on the ground
  Bag           click or drag to move, right click to use:
                  gear       wear it (the ten ring slots take rings and amulets)
                  trinkets   smush 5 into 1 of the next rarity
                  orbs       then click a piece of gear
                Ctrl click sells. Escape puts back what you are holding.
  Bag tabs      click one to open it. Items always go to the tab they belong in

ART, FONT AND COLORS
  Everything is prerendered 3D, the way 1997 did it: tools\render.py models every
  chest, skull, gargoyle, stone frame and item in Blender, then dithers the
  renders onto the palette and saves them in art\. The build embeds art\ as is,
  so Blender is only needed to change a picture:
    blender -b -P tools\render.py -- items   (or chests, ui, props, tiles, floor,
                                              frame, xl: the big versions)
  The ground is one tilted tile plus props (crates, barrels, rocks, dirt), which
  scatter() in src\game.js spreads out for any window size.
  Items that would stick out of their cells are shrunk to fit. "-- refit wear"
  redraws only those, tools\edges.py lists what touches an edge.
  The skull is sculpted in tools\skull.py; "-- skulls" renders a quick close-up
  to obj\raw_skulls.png.
  The skull in the character window fills with blood until the next level.
  The font is Optimus Princeps SemiBold (DEFAULT_FONT at the top of src\dev.js).
  F1 or the Dev button changes size, spacing and capitals while the game runs.
  Its Post tab has post processing for the whole game, items and text included:
  color, bloom, color split, vignette, scanlines, dither, grain and so on, with
  presets (src\fx.js). The game starts with the Default one: more contrast, a
  Bayer 2x2 dither and faint scanlines. Never on the dev panel itself.
  "World only" at the top changes just the ground and its crates and rocks, not
  the loot, chests or interface: brightness, contrast, gamma, saturation, hue,
  tint and dark edges, with its own presets (FX_WORLDS). It starts on Darker.
  Dither has 12 patterns, a dot size, 11 color sets (1-bit, handheld, CGA, blood
  and so on), separate dots for red, green and blue, and shimmer. New patterns
  and sets are one line each in FX_DITHERS and FX_SETS.
  Its Head tab (or the Fit button beside the portrait) sets how each helmet sits
  on the skull: move either one, put the skull behind, in the openings or in
  front, and brush away parts of it. Changes stay in that browser. Copy gives one
  line per helmet that goes into the list at the top of src\heads.js as it is.
  Its World tab edits the zones on the world map: drag them, name them, pick the
  background, tick the monsters and chests that turn up there (none ticked means
  any), build roads (Roads, then click a place), add and delete places. "Start
  here" is where a new game begins.
  Its Loot tab edits what chests drop. A loot set is a list of items with a chance
  each; it picks a few of them, or rolls every one by itself. A chest has one or
  more sets with a chance each, and picks one or rolls them all. Chests without a
  list of their own have Everyday loot. The percentages next to the chances are
  what really comes out. Entries like "Any gear" or "Any of gems" roll one of many.
  Both stay in that browser. Copy map and Copy loot give text that goes into
  WORLD_START in src\world.js. The map itself is in src\atlas.js, the tabs in
  src\worlddev.js, its sockets and chains are "-- nodes" in tools\render.py.
  Its Slots tab lets you drag the equipment slots around in the inventory. Copy
  positions gives one line per slot, the x and y for SLOTS in src\gear.js.
  They sit on a 10 x 6 grid and neighbors share the frame between them, so 2 x 3
  rings are exactly as big as the body slot.
  Its Hover tab has 10 ways to mark the item under the mouse in the inventory, with
  color, strength and speed. Copy settings gives the values for HOVER_START in
  src\hover.js, the looks are in src\style.css under "hover markers".
  Its Chests tab shows all 39 chests the tower is made of. Click one to keep it
  out of the tower, "Only this one" in its note fills the tower with it. The first
  five are in tools\render.py, 34 more in tools\chests_more.py ("-- chests" draws
  them all, "-- chest_coffin chest_mimic" just those). What is in them is up to the Loot tab.
  Everything molten uses the liquid in tools\molten.py ("-- lava" draws all items
  with lava on them): it is sculpted with real thickness, never drawn as lines.
  Its Monsters tab does the same for the 81 monsters and can hide their column.
  Its Maps tab has 14 maps (dungeon, snow field, forest, jungle, swamp, lava dungeon,
  desert, prison, spider's lair, blood river, pyramid, temple, oasis, misty graveyard)
  and the 155 props that stand on them. Pick one at the top to look at it, click a prop
  to keep it off the ground. The grounds are in tools\maps.py ("-- floors" or
  "-- floor_snow"), the props in tools\scenery.py and scenery2.py ("-- scenery",
  "-- map_snow" or "-- p_snow_pine"; add "draft" for a quick look). What stands
  where, how often, how bright a map is and if it has fog: MAPS in src\art.js.
  Its UI tab has everything else: parts of the screen, frames, ornaments and what
  chests drop now. New pictures show up there by themselves, their names and groups
  are at the top of src\notes.js.
  Right click any monster, item, chest, map, prop or piece of the UI to write down what should
  change about it (Enter is done, Shift+Enter a new line). Copy changes at the
  bottom copies the notes of all tabs as one prompt. They stay in that browser
  until you clear them.
  They are in categories (Skeletons, Undead, Beasts, Insects, Plants, Brutes, Horrors,
  Forest, Bosses): click one at the top to see it, right click it to put only that one in
  the column. The lists are MOB_KINDS in src\art.js, a new monster goes in there.
  The column picks a category first and then a monster, so they mix evenly. The
  skeleton troop is in tools\skeletons.py ("-- skeletons" draws all 20 and needs
  a lot of memory, "-- mob_king mob_wizard" just those, five at a time is safe).
  Items that were drawn a second time are in tools\redo.py, which wins over the
  older files ("-- redo", or any item by its full name, like "-- l_helmet_dragon").
  The build puts a before and after picture of them in obj\shots\changes.png.
  The 20 insects are in tools\insects.py ("-- insects", or a few by name) and the
  20 plants in tools\plants.py ("-- plants"). The self test prints a "mirror" line:
  how much of each monster equals its own mirror image. New ones shouldn't be near
  the front of it, a turn or a lean (Btany in plants.py) helps.
  The others are sculpted in tools\mobs.py and tools\mobs2.py: balls, tubes and plates
  pressed into one lump of clay, then given fur, bark, bandages or warts ("-- mobs"
  draws them all, "-- draft mob_ghoul mob_troll" just those and quicker, in obj\
  there is a big_mobs picture at triple size). The boss is in tools\boss.py, whole
  and cracked ("-- mob_colossus"). "-- draft close mob_wizard mob_king" is only
  for checking hands and grips: very big, in obj\raw_mobs_close.png, and the
  game's pictures stay as they are.
  Its Items tab shows a selection of things that chests don't drop yet. Drag one
  into your bag, onto a slot or onto the ground, or right click it for a
  button that puts one in the bag. Gear can be worn (common, no bonuses, orbs work on it), the
  rest stacks like trinkets, and all of it is saved. Let go over the panel to drop
  the idea. There are gems,
  coins, vials and materials (tools\loot.py, render with "-- loot"),
  60 skulls, jeweled ones and animals (tools\skulls_more.py, "-- wear_skull"; its
  KFLAW list sets each one's tilt, head shape, jaw, missing teeth and cracks) and
  blades, armor, robes, helmets, jewelry, belts, shoes and shields at their real
  bag size (tools\wear.py, the daggers and swords in tools\blades.py, the big swords in tools\arms.py and more of everything in
  tools\more.py, 61 more armors, robes and helmets in tools\armory.py, 40 more small shields in
  tools\shields.py; "-- wear",
  or one kind such as "-- wear_robe"). All gear is kneaded like clay (CLAY and
  knead() in tools\render.py). Run one Blender at a time, it needs a lot of
  memory. Another 533
  materials in ten kinds: food, spices, dust and organic things are in
  tools\pantry.py, metals, scrap, mechanical parts and craft goods in
  tools\junk.py, body and monster parts in tools\guts.py ("-- wear_food" ...).
  More gems, jewels, playing cards (face down), scrolls and books are in
  tools\library.py ("-- wear_gem wear_jewel wear_card wear_scroll wear_book").
  60 mythical cubes, boxes and small chests are in tools\cubes.py and
  tools\cubes2.py ("-- wear_cube"),
  30 dolls (porcelain, voodoo, straw and so on) in tools\dolls.py ("-- wear_doll").
  Click the good ones, then "Copy my picks" (src\picks.js).
  Drop a .ttf, .otf or .zip on the page to try another font until you reload, or
  run "build.bat fonts" to put every font from uploads\ in that list.
  Every color comes from tools\palette.txt. The build stops if a source file uses
  any other, and the self test checks the drawn art pixel by pixel.

RULES
  - Chests only arrive while the tab is open. A background tab counts, and so
    does a refresh or a tab the browser unloaded by itself. A closed tab earns
    nothing.
  - Golden chests (2% to start with) never drop junk trinkets or plain gear.
  - Gear gets one bonus per rarity step. Some bonuses do nothing at all.
  - E-peen = (monument + cm on your gear) x (girth and % on your gear).
  - Each different shiny trinket makes new monument pieces 5% taller.
  - When something leaves the ground, the other labels slide closer to their items.
  - Labels that don't fit are buried, worst first, and come up as you clear the
    pile. The ground holds 600 things; past that the worst get sold.
  - One tab collects at a time. Opening a second one puts the first to sleep.

NOTES
  Plain HTML, CSS and JS, no libraries, no network. Saves to localStorage in
  that browser; Copy save code on the Brags tab (hidden for now) moves it. Saves from the
  first version carry over.
  Edit the files in src\, then run build.bat: it folds them into index.html,
  runs test\test.js in headless Chrome or Edge, and puts screenshots in
  obj\shots\. Trinkets live in src\data.js, gear in src\gear.js.
