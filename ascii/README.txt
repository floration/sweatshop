ascii
=====

A 1-bit, mostly-text idle MMO-lite. You wander an 8x8 world of sectors; each
sector is a little graph of nodes (clearings, thickets, ponds, crags, caves, ruins, dens,
towns and outposts). At a node you split your energy (1 at the start, +1 every
second level) between hunt / gather / explore, start a run, wait it out, and collect what it found. To farm a node well you need
the right gear, skills and buffs: thickets want an axe for wood, crags and caves want a pick,
ponds want a rod, caves are dark (bring a torch, lantern or oil flask), and every node has a
level that your power has to keep up with (efficiency = power / (node level + 1)).

Exploring a node charts it. As its charted % rises, the paths out of it appear. A fully
charted node gives +10% yield. The X nodes at a sector's edges lead to the next sector;
sectors get higher level the further you go from the start town in D5.

Runs are stamped with the real clock, so they keep going while the game is closed (with
repeat on, it keeps repeating). The game saves to ascii.sav next to the exe.

Multiplayer (global / guild / trade chat, trading) is planned; for now the chat and the market
are simulated locally and everything is single player.

Shop and trade: their tabs have been removed for now (drawShop / drawTrade in src\ui.h are still there,
just not reachable). Trade offers still show up in trade chat.

There is no stop, repeat or auto-explore: a run, once started, plays out to the end, and you start
each one yourself (the auto-explore code in src\game.h is still there but nothing turns it on).

Controls
--------
mouse            everything: click nodes to walk, +/- to assign energy, click items, tabs
                 You can click a place several stops away: you take the shortest known route, passing
                 only through places you've already been (never through a sector exit). Hovering lights
                 up the route, and clicking somewhere else mid-walk changes course when the current leg ends.
hover            tooltips on almost everything (nodes, skills, items, efficiency, sectors);
                 the bag is a grid of item icons with stack counts, hover one for its name and details
space            start the run
1 2 3 4          add a point to hunt / gather / explore / scavenge (shift removes)
l                dark mode (default) / light mode (an experiment, not saved): light mode flips every colour's lightness, keeping its hue
                 (applyMode in src\gfx.h), so it's the same palette as paper and ink
f1 or `          debug settings: pick the display palette (each with a swatch strip) and light / dark mode.
                 The choice is kept in ascii_settings.txt. To add a palette: put its hex colours in an array
                 in src\gfx.h and add a line to PALS; everything is drawn with the original 64 and then shown
                 as the nearest colour of the chosen palette.
tab              cycle the character tabs on the left: bag / skills / equip / stats
                 The node window under the map previews the node you point at on the map (or the one
                 you're on): what each activity finds there at your power, the creatures living there
                 and their share of the population.
                 The log is the 4th tab of the chat window (lights up yellow on new lines).
                 (the bag has vertical category tabs: materials, equipment, cards, consumables, quest items;
                  click a consumable to use it, active buffs are listed on the stats tab)
                 The character tabs (character, bag, skills, equip, tools, bestiary) are a vertical list
                 left of the bars. The bestiary shows every creature: dark silhouettes until you kill
                 one, then its portrait and kill count; hover for where it lives and its drops.
                 Tools (hatchet, pickaxe, rod) are permanent unlocks on the character, not gear: each has
                 a level 1-3 (+4 / +10 / +22 gather where that tool is needed, half where none is).
                 Everyone starts with all three at level 1; old saves turn their tool items into levels.
                 Upgrading isn't in yet (TOOL_* in src\game.h).
f2               the world editor (also in the f1 menu). Pick a sector on the 8x8 world grid, set its
                 name / biome / level, and build its map: left-click a place to select it, drag to
                 move it, right-click empty ground to add a place of the chosen kind, right-click another
                 place to add or remove a path to the selected one, delete removes the selected place.
                 The selected place lists its paths with a find chance each (+/- by 5, shift by 1): the
                 chance every explore survey at either end finds that path, 100% = always visible (default
                 30%, shown on the map at each path's middle). In world.txt that's "e a b chance".
                 The side panel's LOOK tab sets the sector's own world tile pattern + colour, node map
                 ground pattern + colour, map plant / rock / block colours, the fight map's theme (which
                 land's plants, rocks and blocks it uses), its ground pattern + colour and its plant /
                 grass / rock / block colours. Click a colour to pick from the palette, x = back to the
                 biome's. In world.txt these are "look <what> <value>" lines.
                 In the game the node preview's explore column shows a single "?" while any path out of
                 that place is still hidden; found paths only show on the map. A fully charted place
                 shows all its paths, and a place with none known yet shows its easiest one.
                 Exits snap to the nearest edge and lead to the sector on that side. The left panel lists
                 problems (unconnected places, exits with no way back, a start sector with no town).
                 ctrl+s (or the button) saves world.txt next to the exe; f2 / esc goes back to the game
                 (it saves too). Only sectors you changed are written; the rest stay generated.
                 Send world.txt to Claude: it goes in uploads\, build.bat copies it to assets\world.txt
                 and bakes it into the exe (src\world_data.inc). A world.txt next to the exe wins over the
                 built-in one, so delete yours to play the built-in world.
enter            chat (enter sends, esc cancels)
right-click      sell one item from the bag (at a shop)
m                mute
f11, alt+enter   fullscreen
mouse wheel      scroll lists, log and chat

Building
--------
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere, falls back to g++,
builds ascii.exe and copies it to ascii_prebuilt.exe. Raw C++17, Win32 and Vulkan loaded at
runtime from vulkan-1.dll; no external libraries. The Vulkan headers are vendored in
vkheaders\. If the Vulkan SDK's glslc is installed, shaders\ is recompiled into src\spv\
(the SPIR-V is committed, so the SDK is optional). The start button uses goochie's Alkhemikal font
(assets\Alkhemikal.ttf, baked into src\font_alk.inc the same way). goochie's DePixelSchmal font is baked into the
exe from assets\DePixelSchmal.ttf (src\font_main.inc). Its outlines are sampled on the font's own pixel
grid (113.5 units a pixel: capitals 8px, lowercase 6px), so every glyph comes out exactly as drawn.

Everything is drawn on the CPU into a 1280x720 picture (1px lines, 1-bit glyphs, flat colour)
which Vulkan scales up to the window with nearest filtering, by whole steps only: where the screen isn't
a whole multiple (e.g. 1080p) it's shown 1:1 with borders around it. Text stays at its native size so
there's room for it; the map / run scene panel is drawn at half size and pixel-doubled so the sprites keep
their chunky look (the mouse is mapped into that space, so hover and clicks still line up).

Monsters and item sprites come from assets\guignol.png and assets\pcb.png (16x16 sprites, baked into
src\sprites.inc; Guignol is 0-159, PCB is 160-319, see test_results\sprites_p*.png after --shots).
assets\monsters2.png (4x4 sprites, 1px gaps) adds sprites 320-335: big beasts found at nodes of level 4+.
assets\creatures3.png (16x20 sprites, white on transparent) adds sprites 336-655: animals, sea life,
undead, humanoids, and the adventurer you walk the map as (PLAYER_SPR in src\game.h).
test_results\bestiary_small.png / bestiary_big.png show every creature. Each huntable node has a creature (CREATURES in src\game.h), items map to sprites in itemSprite() (src\ui.h).
Combat scenery comes from the isometric pack assets\iso.png (32x32 tiles, light + dark tone, baked into
src\iso.inc; numbered in test_results\iso_p*.png). Runs happen on an endless isometric strip (drawStrip in
src\ui.h) that you walk down toward the bottom right: checkered cells of the node's colour, a row of
biome-picked iso blocks behind it (isoPiece()), and the gather / scavenge spots and landmarks are iso
pieces standing on it.
Layout: the middle column is a square node map (drawn 1:1; runs play in it pixel-doubled) over the node window.
The node window holds the run settings: - n + energy under each activity column (at the place you're on) and a
run bar along the bottom of every tab (start / stop + progress, walking progress, cross, auto, repeat).
Node window: places don't show their level. Each activity is a column listing what it can turn up there;
anything you haven't found at that place yet shows as ?. Finds are remembered per place in the save.
Player model:goochie's 14x17 figure (assets\player.png) is baked by tools\bake.cpp into src\player.inc and
appended as the sprite sheet's last slot (PLAYER_SPR); it's you on the map, on the run strip and in fights.
Plants & rocks: goochie's 1-bit plants sheet (uploads\image.png -> assets\plants.png) is cut by tools\bake.cpp
into 65 pieces in src\plants.inc (rocks, sprouts, plants, tall plants, a boulder, grass tufts; all shown
in test_results\plants_baked.png). Each biome has its own mix (crags, caverns and ashland are rocky, woods
and meadow leafy). They grow along both edges of the run strip and as tufts on it, beside the creature in the node preview, and, small and dim, in the empty parts of the node map
(kept clear of every node and path so it stays readable).
Biome textures come from the 16px pattern sheet assets\patterns.png (240 patterns, baked into
src\patterns.inc, numbered in test_results\pat_p*.png): biomePat() in src\ui.h picks one per biome for
the world map cells and the sector map ground (same fill and pattern colours as your sector's world map cell); PAT_FOG marks the unexplored sectors next to yours.
Palette: goochie's 64-colour palette (PAL_HEX in src\gfx.h). The UI colours are picked from it, and every
frame is snapped to it at the end (quantizeFB), so dimmed and blended tones land on palette entries too.
Faint tints use shade(), which picks the nearest palette tone that isn't black or the background.
UI icons: goochie's "1bit 16px icons part-2 outlines" sheet (21x21 on a 24px pitch) is baked as sprites
848-1288. They mark the left tabs (open tab shows its name), HP/MP/XP and gold, chat channels and each
chat message, and every log line (by what it's about: hunt, gather, explore, scavenge, level up, gold...).
The UI_* constants at the top of src\ui.h say which icon is used where.
Loot tables: every unique creature has its own table (LOOT_SRC in src\game.h, "item pct, item pct").
A hunt run turns into catches; each catch rolls every line of the prey's table on its own. Rare lines
scale with efficiency (x0.4 at 0% to x2.4 at 200%, max 95%). Hover the hunt row or a map node to see it.
Fights play out right on the strip: the pack waits on it ahead of you, and when you reach it that stretch
of strip becomes the field, with you and the pack running around on it and bumping/bouncing off each
other and the edges. The outcome is calculated first:
when you reach a fight, resolveFight() (src\game.h) rolls every swing, miss, crit, kill, drop and every
blow you take into a script of timed beats, and the run plays those beats out. The fight (arenaStep and
drawStrip in src\ui.h) then animates a scene that matches: before each beat the attacker lunges so it lands exactly
on time, a hit knocks both apart (the target harder) with a spark, a miss or dodge makes the target hop
aside. The fatal blow, if there is one, is decided up front as well.
Runs are their own scene. Starting a run swaps the node map for the iso strip, walking a route
with one stop per point of energy, in random order (sceneBuild / runStepAt in src\game.h, drawRunScene in src\ui.h):
  hunt     4 search ticks; each tick may turn up one creature, so a fight has 0-4 foes.
           You hit the front one, then every foe still standing hits back.
  gather   a spot worked 3-5 times, each swing rolls the node's drops (or "nothing").
  explore  a landmark surveyed 3-5 times, each survey charts a bit and can reveal a path. Exploring
           finds no materials: each survey rolls a chance for every thing at the place you haven't
           found yet (DISC_* in src\game.h): its creatures (the hunt column's ?s, per place), its
           gather finds, its lore lines (short texts, each unlocks once ever, shown in the log and on
           hover) and, at about a quarter of wild places, a dungeon entrance (dungeons aren't playable
           yet). Common creatures and finds turn up sooner. Meeting a creature in a fight also
           reveals it at that place.
  (scavenge has been removed: no place offers it any more.)
The node window shows your energy split as a triangle (hunt / gather / explore), drawn like the stat chart.
Creature pools: every node has a fixed population (nodePool in src\game.h): 2-5 species with head
counts, plus a few big beasts at level 4+. Encounters are drawn by head count (90 of one, 10 of another
= 90% / 10%). Each tick's encounter chance = population / 150, clamped 8%..75% for hunt ticks, x0.25
for work ticks (every gather/explore/scavenge swing is a tick; getting jumped is an ambush, max 2 foes).
The knobs are the POOL_* / TICK_* constants. The node preview's hunt column lists the pool with shares.
COMBAT follows goochie's uploads\combat.txt (the classic six-stat model), all in src\game.h:
  fights run in real time: you attack attacksPerSec() = 50 / (200 - ASPD) times a second, each foe on
  its own interval (small 1.5s, medium 1.8s, big 2.4s). A blow lands on 80 + HIT - FLEE (5..95%);
  crits (LUK/3 %) always land, roll the weapon's top damage and ignore DEF; perfect dodge (LUK) can
  still slip a foe's blow that would land.
  damage = status ATK + STR bonus (melee) + weapon roll x size modifier, then x (1 - hard DEF%) - soft DEF,
  x the element modifier (your attacks are neutral for now: elements only show until elemental weapons exist).
  weapon ATK = the weapon's attack value (or its hunt bonus x 4 if it has none) + 2 per hunt talent power
  + 2 per power buff point. Weapon types (sword, dagger, bow, spear...) come from the weapon's name and
  set the size table and melee / ranged.
  the swordsman starts with a sword (attack 25) equipped and a blade (53) and falchion (39) in the bag.
  older saves get the same three on load, and the sling is taken away.
  foes (makeFoe): hp 25 + 10L + 3L^2, atk (3 + 3.5L) +-20%, hit 8 + 2L, flee 2 + 1.5L, def 1.5L% + L,
  size small / medium (fixed per creature) or large (big beasts: x4 hp, x1.8 atk, +10 def), element
  from the place (pond water, crag / cave earth, thicket wind, anything in the ashlands fire).
  Missing what a place needs (light in a cave) halves your damage. Each kill rolls its loot table.
Finds are only banked when the run ends. At 0 health the run FAILS: everything it found is lost, you
limp on at 15% health and repeat stops. So a node well above your level will beat you.
With repeat on and under 60% health, you rest (idle pace) before the next run. The whole simulation also
plays out step by step while the game is closed.
The status window (top left) shows level, nickname, gold, HP, MP and an XP bar.
Under 25% HP you're wounded (hunt power halved); at 0 MP explore/scavenge are halved. Both refill over
time (faster when idle) and fully when you arrive at a town or outpost. Old saves load with both full.
The STATS tab holds your six core stats as a hexagon radar: STR DEX AGI VIT INT LUK. They all start
at 1 with 100 points to spend, and every level gives 3 more (+ buttons).
  STR  melee status ATK +1, melee bonus floor(STR/10)^2; ranged +1 per 5
  DEX  HIT +1, ranged status ATK +1 (melee +1 per 5), steadier weapon rolls, a little ASPD
  AGI  FLEE +1, ASPD +0.4
  VIT  max HP +1%, HP regen, soft DEF (about VIT/2 + VIT x 0.3, more at high VIT)
  INT  MATK INT + floor(INT/7)^2 ~ INT + floor(INT/5)^2, max SP +1%, SP regen, soft MDEF
  LUK  CRIT +1 per 3, ATK +1 per 3, FLEE +1 per 10, perfect dodge +1% per 10
  HP = (35 + 7L + L^2/4) x (1 + VIT/100), SP = (10 + 3L) x (1 + INT/100).
  The character tab lists ATK, MATK, HIT, FLEE, CRIT, ASPD, DEF and MDEF; hover each pair for the math.
  Stats no longer touch gathering, run speed, charting or drops.
Hunt, gather and explore are TALENTS (the talents tab): they level up on their own as you use them,
1 to 99, but a level only pays off at its milestones (TALENT_MS in src\game.h): small power bumps
(short ticks on the talent's road) and named unlocks / synergies with other talents (tall ticks, listed
under it). The unlocks are placeholders; a talent's power is the sum of the bumps it has reached.
The SKILLS tab holds your class's combat skills (you're a swordsman): 5 skill trees (blade, guard,
mastery, warcry, footwork), active skills (sword icon) and passives (star, double frame). One skill
point per character level; each tree has rows that open at character levels 1 / 6 / 12 / 18 / 24 / 30,
and lines show which skills need a point in another first (diablo 2 style). Up to 10 ranks each.
Click to learn a rank, right-click to take one back (only if nothing learned needs it). The trees and
names are placeholders and have no effect in fights yet (data: CTREES in src\game.h).
Effect tiles live in assets\fx\ (baked into src\fxpats.inc, shown in test_results\fx_all.png). The
activity panel uses them as a faint backdrop: the 241-243 interference frames loop while a run works,
the thread drifts while you walk, the swirl sits in towns, the arc wave scrolls at sector paths.
goochie's items pack (uploads\items.zip, unzipped by build.bat into assets\items\): its 16px sheet
items_transparent.png becomes sprites 656-847 (weapons, tools, potions, lamps...), and the framed 32x32
item pictures are baked into src\art32.inc and shown in item tooltips (itemArt() in src\ui.h).
Map node icons come from the 16px icon sheet assets\icons-general.png, baked into src\icons.inc
by the same tool (kind -> icon table is kindIcon() in src\ui.h).
The panel frames come from the 1-bit frame sheets in assets\ (frames_1-bit.png, frames-32-4.png,
frames-more.png; the last one's "56 EF" sample text is painted out and white-filled tiles inverted).
tools\bake.cpp (built and run by build.bat when src\frames.inc is missing, or when obj\rebake
exists) decodes them with WIC and turns every frame into a resizable 9-slice in src\frames.inc.
The styles in use are picked by number in src\gfx.h (FR_PANEL, FR_FANCY, FR_BUTTON, FR_TIP);
the --shots run writes test_results\frames_p*.png with every frame numbered.

ascii.exe --shots renders a scripted run into test_results\ without opening a window.
