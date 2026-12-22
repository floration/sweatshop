# GRIM TROOP: adversarial review

`DESIGN.md` makes claims. This is the attempt to break them, done again from scratch after the game was re-themed.

**Added since:** eight special balloons, the Jellyfish and the Turtle. The two reviewers have not seen them. The author
checked them in screenshots and with the same 108 bot games; the balance numbers below are the new ones.

**Redrawn since:** the whole look is now gritty dark fantasy, with a new font. The picture findings below are about the
old, brighter art. The rules did not change, and the bot games ended the same. The author checked the new look in
screenshots only; what that turned up: burnt panel edges swallowed text, a seam showed in the lagoon, and towers
disappeared into the ground.

**Renamed since:** the game was called Pop Troop, and nearly everything in it got a darker name. The findings below use
the names of their time; the tables in `DESIGN.md` show the old ones next to the new. The music was rewritten too: it is
measured (level, notes against chords, cost), but nobody has listened to it yet. All 108 bot games still end the same.

**Modifiers added since:** Gilded, Bloated, Wrathful, Shackled and Cursed. The two reviewers have not seen them. The
author checked each rule on its own in the self-test (a frozen balloon in a chain is dragged, a fully frozen chain stands
still, a burst reaches its neighbors and no farther, gold is worth more early, rage skips the others, a curse lands), looked
at screenshots, and ran the 108 bot games again; the balance numbers below are the new ones. What that turned up: the
chain between two balloons could not be seen against the path, and the money text was too small to read. Both are fixed.

**Late game added since:** rounds 61 to 90, the Grave Eel, the Lanternjaw, the Gravedigger, the Last Breath, the Damned
difficulty and Legends. The two reviewers have not seen them. The author checked them in screenshots and in the self-test
(the light halves damage but not for the Lanternjaw, a second legend of a kind is refused, a legend survives saving and
loading), and the bots now play 156 games: 96 mixed, 36 with one tower, 24 on to round 90. What that turned up: handbook
text ran over the edge of the page, and a legend's portrait covered its own text. Both are fixed.

**Torment, Oblivion and rounds 91 to 150 added since,** with the bosses in pairs and the Knot. Damned's beasts and bosses
got 15% tougher. The two reviewers have not seen any of it. The author checked it in screenshots, in the self-test (how
many balloons get something extra, lives that don't come back, records and saves) and with 246 bot games: 180 mixed on six
difficulties, 36 with one tower, 30 on to round 150. What that turned up:

- Early bosses would have come back with their early health: the Doomhorn starts with 85. They now have at least 20,000.
- The first bot to win Oblivion did it too easily, so health climbs faster after round 90.
- The Knot looked like sausages and lollipops. It is twisted cord now.

**How it was done.** Two AI reviewers worked separately from the author, changed no files, and were told to find what is
wrong. One had the code and the rules, the other the pictures and the words. Bots then played 108 full games: 72 with
mixed builds, 36 with a single kind of tower. The author looked through the screenshots after the fixes.

## Did the gameplay stay the same?

The re-theme was meant to change what you see and hear, not how the game plays.

- The author compared the rules code with the old version word by word. Only names, colors, comments and the scraps that
  fly off a pop differ. (The code reviewer had no access to the old version, so this check is the author's own.)
- The 108 bot games ended the same as before the re-theme, in every cell of the table: same rounds, same boss health left.

The special balloons came later and do change how the game plays.

## Rules and code

| Finding | Fix |
|---|---|
| Switching windows between rounds with auto-start on let the next round begin without you | it pauses then too |
| After losing, a save from before the rename could come back | both files are cleared |
| "Really sell?" could stay armed after closing a tower and hit the next one | reset when nothing is selected |
| Loaded games turned every tower to face away | they face you, as when placed |
| Lives lost per leak are capped at 20 and 50, but the game never said so | in the handbook and README |
| Texts promised too much: Snow Macaque and metal, Blimp Stopper and bosses, Troop Leader's reach | corrected |
| Notes said 105 bot games; it is 108 | corrected |

## Pictures

| Finding | Fix |
|---|---|
| A feather headdress and a carved mask leaned on tribal clichés | baseball cap; the drums are now a drum kit |
| Thatched huts did the same | painted cabins, a striped canvas tent |
| Minnow, Whale and Leviathan went blue, red, green, like the blimps in the games that inspired this | teal, navy with flukes and a spout, dark red |
| Clay balloons vanished against the brown boardwalk | bleached planks |
| The canyon tunnel looked like a slab | rocks on top, dark mouths at both ends |
| Lava Crater was not a crater | it has a rim |
| The fallen camp looked like a cookie with a face | a flattened tent, broken posts, a dropped flag |
| Several upgrades were hard to see (Lemur, Sap, Sniper, Crop Duster, Mage, Titan) | each has a clear new part |
| A hut touched the camp; pines looked like agaves; ice floes had spikes | redrawn |
| Towers you can't afford were too faint to recognize | darker card, clearer picture |

## Words

| Finding | Fix |
|---|---|
| Upgrade names too close to those of a well-known balloon game | renamed: Hard Frost, Icicles, Endless Winter, Ember Bolt, Pressure Tanks, Red Lasers and others |
| "Two blacks and two whites" reads badly | "two black balloons and two white ones" |
| "Two nuts." | "Shoots two coconuts at once." |
| What stops what was only in running text | a row of pictures at the bottom of "How to play" |

While fixing these the author broke two things and caught both in the screenshots: the Lava Crater lost its path, and
tower tips lost their titles.

## Balance

Wins out of six maps. The bots buy from a fixed list and never react, so a person should do better.

| Build | Easy | Normal | Hard | Damned | Torment | Oblivion | Easy, on to round 150 |
|---|---|---|---|---|---|---|---|
| Cannons, mages, a Titan | 6 | 5 | 0 | 0 | 0 | 0 | 0 |
| Lemurs, Tack Drums, sap, Spike Mills | 6 | 3 | 0 | 0 | 0 | 0 | 2 |
| Fruit Market first | 6 | 3 | 1 | 0 | 0 | 0 | 5 |
| Gunboats and Crop Dusters | 6 | 5 | 3 | 3 | 0 | 0 | 3 |
| Gunboats, a Fruit Market, Crop Dusters | 6 | 5 | 3 | 3 | 1 | 1 | 5 |
| **Total of 30** | **30** | **21** | **7** | **6** | **1** | **1** | **15** |

The last build was added to find out whether Oblivion can be won at all. It can, on Bonewood Clearing.

Before the five new modifiers the totals were 24, 15 and 3; before the special balloons, 24, 15 and 4.

Twelve towers tried alone on Normal, on three maps each: none wins. The Ferryman now comes close: alone it reaches round
44 of 45 on Bonewood Clearing and Drowned Lagoon, where it used to end at 23. The likely reason is the gold, which buys
its torpedoes in time for iron. The next best, the Mandrill Warlock, ends at round 30.

## Still open

- **Lava Crater** (now Hellmouth) is the hardest map by far: one bot wins it on Normal, none on Hard.
- **Gunboats are strong** where there is water: with planes they have six of the seven Hard wins and every win above that, and see the
  Ferryman above. A build that survives Hard there goes on to win Damned untouched, so rounds 61 to 90 may be too kind to it.
- **Late money snowballs.** The one bot that wins Oblivion lives off a Black Market and its legend, and earns about
  $1.6 million. Without a market the same build dies at round 105.
- **On Widow's Fork, Drowned Lagoon and Hellmouth** no bot gets past Hard's first 45 rounds, so nothing shows yet that the three
  hardest settings can be won there.
- **Round 30 is a wall.** Many lost games end at The Phantom. Bring camo sight.
- **The five plain balloons differ mainly by color**, which is hard on color-blind players. Speed and size help a little.
- **Crowded corners** make towers overlap, so the smaller upgrade details are easiest to see in the side panel.

## Not tested

The pictures were drawn without a window and the sounds were measured, not heard. Nobody has yet played this version with
a mouse: the window and its icon, clicks and keys, fullscreen, saving and loading (old saves included), and sound through
real speakers are unchecked.
