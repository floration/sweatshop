REALN
=====

A top-down bullet-hell loot game in the style of the classic realm-crawlers, built for one player first,
with optional drop-in co-op. Raw C++17 + Vulkan, Win32 window/input/audio, Winsock for networking,
no external libraries. Run realn_prebuilt.exe to play without building.

THE LOOK
--------
The world is drawn in a tilted 3D view, a steep isometric-like angle you can turn all the way round with Q / E.
The ground is a heightmap (hills, plateaus, banks sloping down into water, lit from the north-west) and
dungeon walls are real 3D blocks. Trees, bushes, rocks, flowers, portals, chests and props are flat billboards
standing on the ground, and characters and monsters stay 2D sprites. When a wall hides you, your silhouette
shows through it. The heights are only for looks: gameplay is still on a flat grid.

Everything is forced to one fixed 32-colour palette: the frame is drawn normally into an offscreen image,
then a final pass snaps every pixel to the nearest palette colour (matched perceptually in OKLab, with hue
weighted up so greens stay green). The style is 640x360 while the window stays at native resolution: round
shapes, text and effects are drawn on big "low-res" pixels (window height / 360) with hard edges, but those
pixel grids belong to each object, so movement stays smooth on the native grid. No rounded corners anywhere
and no blurry shadows: every sprite casts a crisp #2f2556 silhouette one low-res pixel down-right, like a
paper cutout. UI text uses a slightly finer pixel grid so it stays readable.

THE LOOP
--------
- You start in the Haven: a safe hall with your Vault (shared by all your heroes), a healing fountain,
  the Hall of Fame statue and the gate to the Realm.
- The Realm is one big procedural island (same every time for your save). Biomes ring the island and get
  more dangerous toward the volcanic summit:
    Shoreline -> Meadows / Mirelands -> Old Forest / Dunes -> Frostreach / Badlands -> Ashlands
  Each biome has its own monsters and its own boss. Monsters have several attacks each and mix
  projectile types (shards, bones, fire, bubbles, skulls...) with area attacks: lobbed bombs and marked
  blasts (stand out of the red circle), lingering pools, expanding nova rings with gaps to slip through,
  laser beams that flash a warning line first, and summoners that call in more monsters.
  Every pattern is built to be dodgeable: aimed fans have gaps wider than you, shots don't outrun you,
  bosses take turns between attacks instead of firing everything at once, spirals come in bursts with
  a breather, and your hurtbox is the core of your sprite.
  No corner camping: your shots need a clear line to a monster's body to hit it (no clipping a big
  hitbox through a wall), and a boss that loses sight of you, or that you're outranging, comes after you
  and drops marked blasts on your position that walls don't stop.
  Everything is pixel art: 8x8 sprites for tiles, items, heroes, monsters and shots; 16x16 for bosses. The orange arrow at the edge of
  the screen points to the nearest boss (your "quest").
- Killing a biome boss opens a timed portal to a dungeon (Sunken Grotto, Barrow Tomb, Frost Hollow,
  Magma Core), each built differently: the Grotto is a winding wet cave with pools and deep water, the
  Barrow is straight stone halls with pillared crypts and side tombs, Frost Hollow is one huge snowy
  cavern with ice spires and crevasses, and the Magma Core is rock islands joined by narrow bridges over
  lava. The boss waits at the end; killing it opens an exit portal back to the Realm.
- Every 6 biome bosses, THE HOLLOW SUN rises over the Ashlands summit as a world event.
- Loot drops in bags. It is personal: in co-op everyone who hit a monster rolls their own loot.

ITEMS
-----
- Slots: weapon, ability, armor, ring, plus 8 inventory slots and 30 vault slots.
- Tiers: weapons and armor T0-T11, abilities T0-T6, rings T0-T5. Deeper biomes and bosses drop higher tiers.
- Rarity: Common, Uncommon (+1 bonus stat), Rare (+2), Epic (+3), Legendary (a unique item with its own
  effect: Tidebreaker, Hailstorm, Orrery Staff, Twin Fangs, Lantern of Ending, Gravecleaver, Aegis of Dawn,
  Stormquiver, Comet Codex, Veil of Nothing, Tome of Rebirth, Warhorn Helm, Phoenix Mantle, Shadowweave,
  Starwoven Robe, Band of the Hoard, Bloodstone Ring).
  Legendaries drop in a golden chest with a pillar of light, trigger a fanfare and a LEGENDARY! banner,
  and each one actually changes how you play: hail storms, homing stars, exploding lantern shots,
  boomerang axe, chain lightning, falling comets, a burning aura that revives you, orbiting stars,
  20% evade, lifesteal, crits and more. Hover one to read its effect and lore.
  Each legendary has its own sources: one to three bosses drop it, and the regular monsters of those bosses'
  biome / dungeon drop it rarely (world-event legendaries only come from the Hollow Sun). Every boss has
  at least one. The Compendium shows the full table with the odds per kill, both on each legendary
  and on each monster. Legendaries still lean toward your class when the source has one you can use.
- Stat potions (bosses) permanently raise a stat up to your class cap. Gold numbers = maxed.
  POTION VAULT (the shelf in the Haven, bottom-right): stores stat potions by stat, shared by all heroes,
  with no slot limit. Clicking a stat potion you're already maxed in sends it there automatically from
  anywhere. At the shelf: Drink, Drink to max, Take one out, or Deposit all from your inventory.
- Health / mana potions go into your belt (6 each).
- Half of all drops are rolled for your own class.

FAME
----
Fame comes from boss kills (double in hardcore), XP past level 20, retiring a hero, and hardcore deaths.

COMPENDIUM: the lectern book in the Haven (bottom-left, [G]) records everything you've discovered across all
heroes: monsters (seen / slain), bosses, every weapon/armor/ability/ring base and tier you've picked up,
legendaries, pets by rarity, stat potions, biomes visited and dungeons cleared. Undiscovered entries show as
dark silhouettes with "?". Hover an entry for details (item tooltips, where a monster lives, its attacks).

HEROES: up to 8 heroes at once, each in its own slot on the Play screen (click an empty slot for a new one).
Each keeps its own level, gear, pet, grave and per-hero feats; the vault, fame, blessings and save-wide feats
are shared. Old saves put their hero in slot 1. Retiring frees a slot.
Lifetime fame unlocks classes and is never lost. You also get to SPEND it at the Hall of Fame statue in the
Haven (walk up and press G):
- Blessings: permanent upgrades for every hero on your save. Quick Study (+XP), Fortune (+drops),
  Vigor (+max HP/MP), Deep Pockets (bigger potion belt), Heirlooms (new heroes start with better gear),
  Beastmaster (+pet XP), Glory (+fame earned). Each has several ranks that cost more each time.
- Offerings for your current hero: potions, stat potions, pet eggs, a Hero's Cache (an item for your level
  with boosted rarity) and the Relic Cache (always Epic or better, about 1 in 3 is Legendary).
- Reforge (tab at the top of the window): pick any equipped or inventory item and reroll its bonus stats
  (the extra stats its rarity gives: Uncommon 1, Rare 2, Epic 3, Legendary 2). Click a bonus to lock it
  and only reroll the others, at double cost. Cost grows with tier and rarity (legendaries a bit more).
Saves from older versions keep their fame as spendable fame.

FEATS: one-time fame bonuses with a banner when you earn them (see them all on the Feats tab at the statue).
  Per hero (double in hardcore): kill 100 / 1,000 / 5,000 monsters, kill 5 / 30 bosses, defeat all 8 biome
  bosses, clear a dungeon, clear all 4 dungeons, help kill the Hollow Sun, reach level 20, max a stat, max all
  stats, explore 40% of the Realm, kill a boss without being hit for 30s, equip a legendary, wear 4
  legendaries at once, max out a pet, win a realm event, defeat the Hollow Sovereign.
  Per save: 25,000 lifetime kills, kill every kind of boss, level 20 with every class, level 20 in hardcore.

PETS
----
Eggs drop from bosses (more from dungeon bosses and the world event). Click an egg to hatch it.
Sprite heals HP, Wisp restores MP, Fang bites nearby monsters, Ember spits fire and heals a little.
Rarity sets the starting and max level (20/40/60/80/100). Pets level from your kills, and you can
Shift+click any item in your inventory to feed it to your pet for a lot of XP.

CLASSES
-------
Knight (sword, Shield Bash stuns), Ranger (piercing triple arrows, Quiver bolt), Mage (twin waving bolts,
Spellbook burst at the cursor), Rogue (daggers, Cloak = invisible to monsters), Priest (wand, Tome heals
you and allies), Berserker (cleaving axe, War Helm frenzy for you and allies).
Rogue, Priest and Berserker unlock at 40 / 120 / 250 total fame. Fame comes from boss kills, XP past
level 20, and hardcore deaths.

Normal mode: if you die you wake up in the Haven and lose a quarter of your level progress; your
inventory waits for you in a grave in the Realm (shown on the map). Equipped gear and the vault are safe.
Hardcore: one life, double fame. When the hero dies only the vault and your fame remain.

CONTROLS
--------
WASD / arrows   move
Mouse           aim, hold left button to shoot
I (or T)        toggle autofire (shoots at the cursor without holding the button)
Space           use ability (at the cursor)
F / V           drink health / mana potion
Q / E           rotate the view (hold, no smoothing); middle mouse drag also turns it
Z               snap the view back to north
G / Enter       interact (portals, vault, gate)
X               take everything from the loot bag you're standing on (or the "Take all" button)
C               pet skill
R               return to the Haven from anywhere
1-8             use / equip an inventory slot
Click           equip / use / take items        Right-click: drop an item
Shift+click     feed an item to your pet
M               full map            Mouse wheel  zoom
Esc             menu (pause in solo, host co-op, volume, save & quit)
Alt+Enter / F11 fullscreen

ELITES: about 1 in 20 regular monsters is an Elite (golden outline, aura and "ELITE" tag, gold ring on the
minimap). 3.5x HP and 30% faster attacks, but always drops an item with boosted rarity (often two, sometimes
a stat potion) and gives triple XP.

BOUNTY BOARD (Haven, bottom centre): three standing jobs scaled to your level - HUNT a number of one monster,
slay a biome WARDEN, DELVE a dungeon. Progress shows at the top-left of the screen and a banner pops when one
is done; claim it at the board for fame plus an item rolled from the target's loot table (so it can be a
legendary from that boss's table). Delve jobs also give a stat potion. Don't like a job? Swap it for 3 fame.

DEATH RECAP: when you die you see what hit you in your last 8 seconds and for how much.

OPTIONS (Esc menu, saved): screen shake on/off, damage numbers on/off, loot filter (show all / hide Common /
hide Common + Uncommon gear; potions, eggs and stat potions always drop).

HEALTH BARS: every monster always shows its health bar, like players do (elites and bosses get a framed one).

BOSS PHASES: every boss has three phases. At 60% HP it ENRAGES (faster, attacks more often, unlocks its
rage-only attacks); at 30% it goes into a FRENZY (faster still, and it drops marked blasts on you every few
seconds). Each change starts with a short roar: the boss stops, is shielded (a golden ring) and ends the roar
with a blast on you. Damage can't skip a phase. The marks on the boss bar show where the phases start.

REALM EVENTS: every couple of minutes, if someone is in the Old Forest / Dunes or deeper, an event starts
near them (announced, with a purple arrow, a minimap ring and a tracker at the top right):
- Gilded Caravan: a treasure beast with guards that runs from you. Catch it in 80s or it escapes.
- Meteor Shower: three Star Shards call meteors down on you. Destroy all three.
- Warband Raid: a Warband Chieftain and his raiders; he calls more of them.
- Void Rift: a rift that keeps pulling monsters through and fires beams. Close it.
Event champions count as dungeon bosses for loot and can drop ANY legendary.
THE SOVEREIGN'S KEEP (final dungeon): win 2 of each kind of event (the "Keep seals", saved; see the tracker
and the Compendium's World page) and the seals shatter: a portal to the Keep opens for 4 minutes where the
last event ended. It's a castle: a courtyard, a walled ring with four towers, and the throne hall on the far
side, where THE HOLLOW SOVEREIGN waits. It drops the best loot in the game (any legendary, 4 stat potions, a
guaranteed egg) and 150 fame.

PET SKILLS (C, or click the pet panel): each pet gets an active skill at pet level 10, stronger and faster at
30 and 60. Sprite: Bloom (big heal, clears slows). Wisp: Mana Nova (refills MP, blasts monsters around you).
Fang: Leap Bite (a huge stunning bite on the nearest monster). Ember: Firestorm (rains fire on the nearest
monster).

Quality of life:
- Walking over a bag puts any health / mana potions straight into your belt.
- A green arrow on an item means it's an upgrade over what you're wearing; a red corner means your class
  can't use it. Every gear tooltip shows the stat change versus your equipped item.
- Vault has Sort and Deposit all buttons.
- Off-screen arrows point to open dungeon portals (with time left), the exit portal and your grave.
- Low health: the screen edges pulse red and you hear a heartbeat.
- Name your hero when you create it.

CO-OP
-----
Play solo as normal. To let friends in, open the Esc menu and pick "Open to friends": your game becomes
the host (UDP port 47123; forward it on your router for internet play, LAN works as is). Friends pick
"Join a friend" on the title screen, type your IP, and bring their own hero from their own save.
The host runs the monsters; everyone keeps their own loot, XP and items.

BUILDING
--------
Run build.bat. It finds Visual Studio / Build Tools with vswhere (falls back to g++), recompiles the
shaders if the Vulkan SDK's glslc is installed (otherwise uses the committed SPIR-V in src/spv), builds
realn.exe and copies it to realn_prebuilt.exe. Needs a GPU with Vulkan 1.3.
Saves go to realn.sav next to the exe.

Source: src/main.cpp (window, input), vk.h (renderer), draw.h/font.h (SDF shapes and text), audio.h
(synth + generative music), data.h (classes, items, enemies), world.h (map generation), net.h (UDP),
game.h (simulation + netcode), render.h (world + UI drawing), menus.h (screens).
