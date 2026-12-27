# BALLOON SURPLUS: adversarial review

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

**Every model and name made again since** (December 26, 2026): the troop is now the staff of a balloon factory. The findings
below use the names of their time; `DESIGN.md` under "Names" has the whole table. The rules did not change: all 1,717 results
in the bots' summary are the same before and after. The author looked at the screens in test pictures. What that turned
up: a bell, a helmet and an eyelid lying on their side, signs with words wider than the sign, a toaster and a hammer that
reflected themselves white, a candle that looked like a skull, straws that looked like a hand of bones, and mission titles
that pushed "Done" into the text below. All are fixed. Nobody has judged the new names or models in a real game yet.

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

## Missions and what they unlock

The first version of the missions could not be won: eight bots played all eight, and the best got ten rounds into fourteen.
They asked for mid-game defenses on early-game money. So a tester was written that makes up build plans, 200 for each mission.
The money was then set so that some of them win:

| Mission | Plans that win, of 200 |
|---|---|
| The Empty Kennel | 46 |
| Six Graves | 31 |
| The Long Silence | 26 |
| Blackout | 22 |
| One Breath | 26 |
| No Dawn | 18 |
| Seven Funerals | 16 |
| The Offering | 18 |

All of these runs had nothing unlocked, so a player who brings a mission tower has it easier.

| Finding | Fix |
|---|---|
| Do missions change the normal game for someone who has not done any? | no: all 246 older bot games end exactly as before |
| Every boss in Seven Funerals was out of reach, the first one included | the first is weak, the last is 18 times stronger |
| The plane's fifth upgrades were 6 to 7 times as strong as its fourth | cut to about half |
| Taking a share of a beast's health was too strong with many bolts | lowered to 1 to 3%, and a tenth of that from bosses |
| Dark letters on the legend button's gold could not be read | light letters with an outline |
| Mission cards ran their text into the button and off the edge | shorter text, one fact per line |

The five builds with everything unlocked, wins out of 30 (nothing unlocked in brackets): Hard 4 (7), Damned 3 (6),
Torment 3 (1), Oblivion 3 (1), on to round 150 on Easy 15 (15). Boats and planes gain: they now win Oblivion on three maps
without losing a life. The build with a Black Market gets worse, because it saves for expensive fifth upgrades instead of
buying more towers. A person would not. Horrors showed up in only 5 of the 207 games with everything unlocked, all of them
won at round 150, so their strength is hardly tested.

## Starting with four towers

This is how it was while bones opened everything. "XP, levels and spending bones" below has the current numbers.

Three more bots begin every game with zero bones and get new towers as they earn them. Wins out of six maps:

| Build | Easy | Normal | Hard |
|---|---|---|---|
| A bit of everything | 6 | 5 | 1 |
| Cannons | 6 | 0 | 0 |
| Darts and wheels only | 0 | 0 | 0 |

The same three also played one game after another and kept their bones. The first two had everything open after 7 games.
The last one lost every game and still got there in 10.

- Older results did not move: with all bones, every earlier bot game and mission plan ends exactly as before.
- Checked one rule at a time: a locked tower can't be placed, a path stops at the third upgrade, a mission lends the
  whole troop, bones survive a restart, and the steps together reach every tower.
- **Open question:** the mix wins Normal on five maps from zero bones, so the locks may be gentler than they look. New towers
  arriving mid-game help it.

## Six more maps

The five mixed builds with nothing from missions, wins out of 5:

| Map | Road | Easy | Normal | Hard | Damned | Torment, Oblivion |
|---|---|---|---|---|---|---|
| Gibbet Hill | 2828 | 5 | 2 | 0 | 0 | 0 |
| Rotwood Mire | 2188 | 5 | 4 | 2 | 2 | 0 |
| Plague Quarter | 2984 | 5 | 3 | 2 | 0 | 0 |
| Crow's Cross | 1456 | 5 | 2 | 0 | 0 | 0 |
| The Blind Mine | 2464 | 3 | 0 | 0 | 0 | 0 |
| The Gullet | 768 | 3 | 2 | 0 | 0 | 0 |

From zero bones, the "bit of everything" build wins Easy on all six and Normal on four.

| Finding | Fix |
|---|---|
| Did the first six maps change? | no: every earlier bot game and mission plan ends exactly as before |
| The Gullet was called Expert, but bots had it easy | a third of the road cut, and it is called Tricky now |
| Plague Quarter was called Tricky, but three of five bots win it on Normal | Medium |
| The Quarter's streets could not be told from its paving | dark earth around pale cobbles |
| Slate roofs looked like crates, dead trees like spiders | rows of slates; crooked limbs of different lengths |

- Records of the new maps go to the end of the settings file, so older files still load. Checked by saving and loading.
- **Open question:** Gibbet Hill is called Gentle and still beats three of the five on Normal. Two of those are boat builds with a pond far from
  the road.
- No bot wins Torment or Oblivion on any of the six, or Hard on four of them. A person may; nothing here proves it.

## Six heroes, one per game

Attacked with 210 more bot games: five plans with each new hero and with nobody, on Bonewood Clearing, Bleeding Canyon and
Widow's Fork. The table counts wins on Hard out of 15. The captain's games are the older ones on the same maps.

| Hero | Hard wins, first try | after the changes |
|---|---|---|
| Captain Marrow | about 6 | the same |
| Sister Cinder | 5 | 5 |
| Brother Tallow | 2 | 5 |
| Old Penny | 6 | 7 |
| The Headsman | 12 | 9 |
| Nana Midnight | 8 | 9 |
| nobody | 0 | 0 |

| Attack | What changed |
|---|---|
| The Headsman was good at everything: beasts end most games, so killing beasts wins most games | fewer throws, a third to half less extra damage, The Drop takes 15% instead of 20% |
| Brother Tallow only paid off in a finished cluster | wider light, and a little more speed from it at levels 1, 7 and 10 |
| Yesterday nearly restarted a round | throws balloons, beasts and bosses back less |
| Selling the hero and hiring another would get around the rule | the game remembers the first one, also in the saved game |
| An old save has a hero but no name for it | it becomes the captain. Checked by loading one |

- Every older bot game ends exactly as before, so the captain didn't change.
- **Open question:** The Headsman and Nana Midnight still lead by a little. Nana's bots place the clock in one good spot
  and use the abilities the moment they can, which a person may do better or worse.
- Having no hero loses every one of those Hard games, so a hero is more of a must than a bonus there.

## Vows

Attacked with 312 bot games on Bonewood Clearing: six plans on Normal and Hard with each vow, the same with none, and 60
handfuls of three on Easy. With nothing sworn the six win 6 on Normal and 2 on Hard.

| Attack | What changed |
|---|---|
| Rotten Coin paid 25% but cost four of six Normal wins and both on Hard | 35% |
| Forsaken paid 15% and cost three on Normal and both on Hard | 25% |
| Empty Purse paid 20% and cost both on Hard | 30% |
| One of Each and Stunted paid 25% and cost next to nothing | 15% and 20% |
| Long Night cost nothing at 15% less reach | 25% less, now it costs two on Normal |
| Plague on one balloon in four cost nothing, and on every second one still doesn't | every second one, and only 10% |
| Drawn Lots could hand out a troop that can't win | three of the six are chosen by what they can do. 2,000 draws at three stages of the game: none without a starter or an answer to iron |
| The Toll's warning would have hidden the warning before a boss | the boss goes first, the skull over the doomed tower stays |
| Swearing off everyone who can see | the screen says so in red |
| A mercy as a shortcut to medals | no medal, record or star with one |

- Three random vows on Easy: 52 of 60 won, so a surprise is no trap there.
- Every bot game without vows ends exactly as before. Saves and settings from before vows still load.
- **Open question:** Blood Price only matters to people who sell, and bots never do. Its 5% is a guess. The bots also spend
  everything at once, so Grave Tax is probably harder on people than it looks here.

## Six more plain balloons

They replace others in 33 of the 150 rounds, with about as many hits in all; a few late rounds got a little more. All 1,309
bot games were played again. The tables above are from before this change. The five mixed builds with nothing from missions:

| Wins out of 30, first six maps | Easy | Normal | Hard | Damned | Torment | Oblivion | Easy, on to round 150 |
|---|---|---|---|---|---|---|---|
| before | 30 | 21 | 7 | 6 | 1 | 1 | 15 |
| after | 30 | 20 | 7 | 6 | 1 | 1 | 15 |

| Attack | What changed |
|---|---|
| Towers set to Strong go by a balloon's number, and the new ones have high numbers: a Mold Teal would have come before Grave Clay | each has a rank of its own among the old ones |
| Fire on Grave Wax would have carried its triple damage into the violets inside | only the wax melts faster |
| The mold of the shrouded could hardly be seen on five of the six | it grows over the stitches, the window and the lid now |
| The bruise looked like an eye, the wax like a skeleton's hand, and the violet was nearly red | redrawn |
| Do the missions still work as measured? | they keep their old rounds, and every mission plan ends exactly as before |

- **Nana Midnight lost her lead:** 6 of 15 Hard wins instead of 9. The Headsman still has 9, the others 4 to 7.
- **Hellmouth on Normal** is now lost by all five; two used to win it.
- **Vows** cost the bots about what they did before: three random ones on Easy win 53 of 60.
- The six were checked one hit at a time: each takes exactly as many hits as the handbook says.

## Five more layers

The ladder went from six colors to eleven. The new ones replace other balloons in 11 of the 150 rounds, with about as many hits.
All bot games were played again: the five mixed builds win exactly as often as in the "after" row above, on every setting,
and every mission plan ends as before.

| Attack | What changed |
|---|---|
| Venom Lime came out as Bile Yellow, Clot Crimson as Blood Red and Ghost Cyan nearly white once the palette was done with them | new colors, compared side by side at real size |
| The tear that shows the next layer looked like fingers, then like glued-on paper | a split with a black gap and a stretched lip |
| An undying cyan could grow back layers forever for money | regrown layers pay nothing, checked |
| Does each open into the right one? | checked one hit at a time: 7, 8, 9, 10 and 11 hits |

- **Heroes on Hard,** wins of 15: The Headsman and Nana Midnight 9 each, so Nana has her lead back. The others 3 to 7, nobody 0. Tallow is now the weakest, with 3.

## XP, levels and spending bones

One total used to open everything. Now towers learn by being used, the troop levels up, and bones are won and spent.

| Attack | Answer |
|---|---|
| Did the balance move? | no: every bot game and mission plan that owns everything ends exactly as before |
| Relics could make the last setting easier | they do nothing there: all 30 Oblivion games with every relic end like those without, and a check compares the numbers on every setting and mission |
| Winning the easiest map over and over for bones | a repeat pays a fifth: 2 bones on Easy |
| A mercy makes a win cheap | it pays no bones |
| Bones paid twice for one win, by playing on or loading | paid once, checked for playing on. A saved win loads as already paid |
| Someone who can't win earns nothing | no bones, but XP: a bot that lost 20 games in a row still reached level 17 and rank V with both its towers |
| Old players lose what they had | twelve old settings files, from 0 to 600 bones, load with everything still open, and past wins are paid out |
| Bones had to be fetched from the title screen | the altar is on the map screen too, and glows when something is affordable |

**The very first game,** four towers and nothing learned, wins out of twelve maps:

| Build | Easy | Normal |
|---|---|---|
| A bit of everything | 10 | 0 |
| Cannons | 12 | 0 |
| Darts and wheels only | 0 | 0 |

Before, the mix won Normal on nine of twelve in its first game. The locks were too gentle, and now they matter.

**A career:** the mix wins Easy three times, then Normal on its fourth game with 7 towers and three kinds at rank IV. The first
rank V comes after 6 games, the first VI after 13. After 19 games it is level 33, has 12 of 17 towers and no relic yet.

**Every relic,** 680 bones' worth, the five mixed builds, wins out of 30:

| | Normal | Hard | Damned | Torment | Oblivion |
|---|---|---|---|---|---|
| none | 20 | 7 | 6 | 1 | 1 |
| all | 28 | 16 | 6 | 3 | 1 |

- **Open question:** all of them together are not that small on Hard. It takes a lot of wins to get there, and the bots never
  did. If Hard feels too easy with them, the purse and the plate are the first to cut.
- The bots buy towers from the cheapest up and never save, so a person will choose better.

## Four more towers, four more missions

| Attack | Answer |
|---|---|
| Did the old game move? | no: every bot game and mission plan without the new towers ends exactly as before. Only one career and Drawn Lots differ, because there is more to buy and to draw |
| The Omen Aye-Aye won Normal all by itself, without losing a life | its price and upgrades cost more and hit less. Alone it now dies in rounds 27 to 39 |
| The Marsh Maw died in round 5 | cheaper, chews faster, reaches farther. Alone it gets to rounds 7 to 10, as a helper should |
| A gate could hold the path shut forever | it falls faster the more push, whatever got past one can't be held for three seconds, and beasts run it over until the third upgrade |
| A gate with nowhere to fall is a wasted tower | tried 873 spots next to the road on all maps: 843 get one. The rest are above a tunnel, mostly in The Blind Mine |
| On Rotten Boards you could sell just before the fall and get more back | selling pays the same half there |
| Whoever does best sleeps, so build only one tower | then nobody is awake in the next round, and that ends it quickly |
| A balloon nobody can pop walks around forever | every lap takes lives, so it ends |
| Two legends or two horrors might break Normal games | they come from missions 10 and 12, long after Normal is won. Two horrors are never of one kind |
| 22 squares don't fit the sidebar, 12 missions don't fit the screen | four columns, and pages for missions, towers and legends |

Wins out of 200 made-up plans, and out of eight fixed builds that know nothing about the rule:

| Mission | Made-up plans | Fixed builds |
|---|---|---|
| Rotten Boards | 6 | 3 |
| Low Water | 20 | 0 |
| The Envious Dead | 7 | 1 |
| The Long Way Round | 4 | 2 |

- **Open question:** three of the four are harder than the goal of one in ten. Both fixed builds that win The Long Way Round
  are Ferrymen with planes, and they don't lose a single life, so it may be too hard for everyone else and too easy for them.
- Two mixed builds around the new towers win 7 of 12 on Normal and 4 of 12 on Hard. The five old ones, with nothing from
  missions, win 20 of 30 and 7 of 30.

## The third page of maps

The five mixed builds with nothing from missions, wins out of 5:

| Map | Grade | Road | Easy | Normal | Hard | Damned | Torment | Oblivion |
|---|---|---|---|---|---|---|---|---|
| The Long Penance | Beginner | 4128 | 5 | 5 | 4 | 2 | 2 | 1 |
| Kingsbarrow | Gentle | 2908 | 5 | 5 | 1 | 0 | 0 | 0 |
| The Black River | Medium | 2576 | 5 | 4 | 2 | 2 | 0 | 0 |
| The Bottomless | Medium | 2300, a fifth of it in the pit | 5 | 3 | 2 | 0 | 0 | 0 |
| The Broken Wall | Expert | 1644 and its mirror image | 3 | 0 | 0 | 0 | 0 | 0 |
| Liar's Road | Expert | 2024 and a shortcut | 3 | 0 | 0 | 0 | 0 | 0 |

A new player's "bit of everything" build wins Easy on all six and Normal on none.

| Finding | Fix |
|---|---|
| Did the first twelve maps change? | no: every earlier bot game and mission plan ends exactly as before |
| The Bottomless was planned as Expert, but every bot won Easy untouched and planes won Hard | the road starts later and the camp moved closer. The same number of bots still win, so it is called Medium |
| The Broken Wall was planned as Tricky, but no bot wins it on Normal | longer roads did not change that, so it is Expert. The bots don't know what a breach is good for; a person should do better |
| Balloons would have vanished before they reached the pit | the self-test now compares the pit's rim with the hidden part of the road |
| The pit's rim had notches where its circles met | one straight piece between two half circles |
| Records of the new maps in an old settings file | they go at the very end; a file from the last version loads with everything in it, and the new maps start empty |

- **Open question:** The Long Penance is generous. Boats with planes win it up to Torment, from one small pond. It is the map
  to learn on and pays the least, like Bonewood Clearing, where the same build wins Oblivion.

## Nicer sounds

All 79 effects were made again. The self-test records 24 seconds of three real rounds, before and after:

| Finding | Fix |
|---|---|
| Every shot and pop was the same recording again, even its noise | each play gets its own pitch, loudness and grain; the test plays four of them twice and compares |
| In round 53 the game asks for 195 pops a second and played up to 36, evenly spaced: a buzz | uneven gaps that widen when it is busy, softer, and the run of notes wanders |
| That round pushed 246 samples over 0.6, where the sound is squashed | none: the effects are turned down as one |
| Beeps and bare hiss | struck materials and filtered air |
| The echo rang like a pipe | eight echoes that feed each other |
| First version sounded dull: nearly nothing above 5 kHz, coins and darts at half their loudness | harder strikes, some unfiltered breath, small bright things louder |

- **Open question:** this was measured and read from pictures, not heard. `soundR` writes `test_results\sounds_demo.wav` to judge by ear.

## Lost Causes

Eight missions that unlock nothing. 200 made-up plans each, with nothing unlocked, and twelve bots, once with nothing unlocked and once with everything:

| Lost Cause | Plans that win, of 200 |
|---|---|
| Three Nails | 3 |
| The Last Candle | 2 |
| Blunt Knives | 2 |
| Stampede | 4 |
| Double Burial | 3 |
| The Long Fast | 2 |
| The Whole Court | 4 |
| The Worst Night | 1 |

| Finding | Fix |
|---|---|
| The first version was no harder than the other missions: Double Burial and The Last Candle fell to 6 of the first 40 plans, and bots won Blunt Knives without losing a life | less money, tougher beasts and bosses, until every one was at 4 of 200 or below |
| The Whole Court ended nearly every plan in round 1, so its best round was never seen | its bosses start weaker and grow each round |
| Could winning one unlock something by accident, or open the next real mission? | the test wins all eight and compares every tower, path and upgrade before and after |
| Settings from the last version | load with every record, and the new ones start empty |
| Did the older missions change? | no: every earlier bot game and plan ends exactly as before |

- **Open question:** these numbers are from bots. With third paths, fifths and horrors unlocked a good player has far more to
  work with than a made-up plan, and one bot with everything wins The Worst Night without losing a life.

## Trying to break the game

This time the goal was to cheat. `src/attack.h` keeps every attempt as a test. Balance numbers in older sections are from before this.

| Attack | Before | Fix | After |
|---|---|---|---|
| Dread Gorillas with World Breaker drag a Leviathan back over and over | three hold it forever; ten hold a boss forever | all dragging shares one timer per balloon | ten hold a Leviathan 151 s, a boss 46 s (41 s with none) |
| Warlock storms blow Grave Clay back | ten hold it forever | the same timer | 14 s |
| Build nothing but Black Markets for 45 rounds | 99 markets: $483,830 | later markets pay 75%, 50%, 25% | $53,585 at best; one market $23,760 |
| Old Penny collects Old Debts again and again | 20 times in one round, $30,000 | once a round | $1,500 |
| Ferrymen alone on Normal | round 44 of 45 on two of three maps | $450 instead of $400, and dearer guns | round 23 on all three |

| What was dull or unfair | Fix |
|---|---|
| Good players waited for the last balloon to crawl home | "Next now" sends the next round early for a little money, only in missions and Lost Causes. Bots that always do it win 12 of 100, bots that wait 13 |
| The loss screen didn't say what got through | it does now |
| The maps were bare between the road and the edges | 144 props, bushes, roadside stones, things in the air |

A sign showing the next round and a second chance after a loss were built too, and taken out again: they were not wanted.

**What it cost:** in the main table Hard wins fell from 7 to 5, Damned from 6 to 4, and Oblivion from 1 to 0. With everything
unlocked, boats and planes still win Oblivion on three maps, so it can be done.

## Simpler models

"It's hard to tell what they do or are" was right. At game size every tower was a ring of spikes and frills.

| Problem | Fix |
|---|---|
| The weapon was the smallest part | all towers and heroes redrawn around it |
| Animals turned with their aim, so faces were often upside down | bodies stay upright, only the weapon turns |
| Upgrades added tiny extras | they change the weapon or add one clear piece |
| Beasts were covered in slits, stitches and spines | one body and one big feature each |
| Balloons had holes and fringes all around | gone; markings are thicker |

Only drawings changed: every bot game ends exactly as before.

## Six more special balloons

Hexguard (the magic shield), Brickwork, Grave Piper, Grave Flea, Wisp and Brood Sac. They take room from other balloons in
27 rounds, and one of them joins every round after 150. Missions keep their old rounds.

| Attack | Answer |
|---|---|
| Grave Clay already looked like a brick wall | it is a clay jar now, so bricks mean Brickwork |
| The shield looks like a Warden's ward | six straight golden sides instead of a round pale bubble |
| With only 1 health behind the shield, it would never get to grow back | 4 health behind it |
| Sap could make a jump only a little shorter | sap stops the jump, so there is an answer to it |
| A Wisp that is gone could be lost from sight | a faint shape stays on the road |
| A Brood Sac held in one place would pay forever | six eggs, then it is empty |

| Wins out of 30, first six maps | Normal | Hard | Damned | Torment | Oblivion |
|---|---|---|---|---|---|
| before | 19 | 5 | 4 | 1 | 0 |
| after | 19 | 5 | 4 | 0 | 0 |

The one Torment win that went missing was a boats, market and planes game on Bonewood Clearing. Each rule is checked by itself in shots0.

## Every asset on its own

Each picture was attacked by itself, at game size: can you tell what it is and what it does, does it look like something
else, is it goofy? The author did this alone, from the self-test's screenshots.

**Balloons**

| Asset | Verdict |
|---|---|
| Blood Red, Drowned Blue, Grave Green, the other plain colors, Iron, Convict | pass |
| Bruise Violet | the bruise had a ring like a target. Irregular blotches now |
| Grave Clay | no opening, so it wasn't a jar. It has one now |
| Ichor | dripping what? Black slime now |
| Hellfuse | fins and a porthole made it a toy submarine. A powder keg with a fuse that burns once it is lit |
| Censer | a gray balloon. A brass band with glowing vents now, smoke rising from the top |
| Brood Sac | a blueberry muffin. Small blue balloons sit in pockets now, and it hangs from threads |
| Scapegoat | horns like noodles. Solid ones now |
| Stormheart, Warden, Plague Doctor, Gravestone, Hexguard, Brickwork, Grave Piper, Grave Flea, Wisp | pass |
| All eight modifiers | pass |

**Beasts and bosses**

| Asset | Verdict |
|---|---|
| Gravefin, Night Ray, Dirge Whale, Crypt Turtle, Medusa | round eyes and little mouths made them pets. Slits, no mouths, Medusa has no face at all |
| Leviathan, Phantom, Lanternjaw, Grave Eel, The Last Breath | pass |
| Doomhorn | horns everywhere but no front. One big horn leads now |
| Glutton | tongue, eyes and a balloon in its cheeks: a cartoon. Two jaws and a furnace now |
| Hollow King | a face with a crown. An empty hood now |
| The Gravedigger | a cute mole. It wears a cowl now |
| The Knot | a veined eyeball. One slit in the dark now |

**Towers**

| Asset | Verdict |
|---|---|
| Cutthroat Chimp, Torment Wheel, Grave Cannon, Deadeye Baboon, Ferryman, Carrion Flyer, Stake Mill, Dread Gorilla, Hook Colobus, Lychgate | pass |
| Reaper Lemur | its scythe was a banana and its face a movie mask. Rusty blade with a bright edge, a lemur's snout |
| Rime Macaque | the second path put it in a Santa hat. A blue hood now |
| Blight Tamarin | a mustache. A cloth over its mouth now |
| Mandrill Warlock | a star on the hat. A glowing slit now |
| War Drums | circus colors, and upgrades one and two looked the same. Dark red, and the second adds two small drums |
| Black Market | a popcorn stand. Dark stripes now |
| Kennel Howler | tusks under the chin. Fangs in the muzzle now |
| Soul Jar | a ghost saying boo. A hooded shade now |
| Omen Aye-Aye | a teddy bear. Torn ears, thin snout, slit eyes |
| Passing Bell | the first upgrade couldn't be seen. The clapper is much bigger |
| Marsh Maw | frog eyes. Slits now |
| Third paths | the first two upgrades looked alike. The sign starts small and grows |
| The six horrors | too much on top of each other. Their third-path signs are gone |

**Heroes**

| Asset | Verdict |
|---|---|
| Captain Marrow, Sister Cinder, Brother Tallow, Old Penny, The Headsman | pass |
| Nana Midnight | round eyes. Narrow now |

**Maps**

| Asset | Verdict |
|---|---|
| Every map with water | a bug: all ponds were the same bright cyan, whatever the map asked for. The Black River wasn't black. Each has its own water now, and Bleeding Canyon's is red |
| The camp | a birthday cake with candles. Trodden earth and a wooden palisade now |
| Dead trees on six maps | starfish with faces. Bare trees, standing up |
| Widow's Fork | Christmas trees and paper umbrellas. Snowy pines and slabs of ice |
| Sunken Crypt | the drain was a grinning mask. It has bars now |
| Crow's Cross | the scarecrow grinned. It doesn't |
| Bleeding Canyon | pink flowers on the cacti. Dark red |
| Drowned Lagoon | the boats had spikes at both ends. Shorter hulls |
| Bonewood Clearing, Hellmouth, Plague Quarter, The Blind Mine, The Gullet, The Long Penance, The Bottomless | nothing beyond the water and the camp |
| Gibbet Hill, Rotwood Mire, Kingsbarrow, The Black River, The Broken Wall, Liar's Road | nothing beyond the water, the camp and the trees |

**Sounds:** no effect stands out as too loud or too quiet. That is from measurements; nobody has listened to them.

**Rules:** the Omen Aye-Aye still won Normal alone on Bonewood Clearing. "A Full Hand" costs $3,600 instead of $2,800, and
now it dies in the last round there. No other bot game without it changed. Missions and Lost Causes can all still be won, a few by one or
two made-up plans fewer than before.

- **Open question:** alone it still gets to the very last round on that map, so it stays the strongest single tower.

## Trying to break the game again

A second round against the rules, with everything that came since. `src/attack2.h` measures every tower and upgrade by
itself and keeps the holes below closed. Balance numbers in older sections are from before this.

| Attack | Before | Fix | After |
|---|---|---|---|
| Mix towers that pull, slow and stun | one Hook Colobus with The Long Way Back held a Leviathan forever; so did several mixes | every pull is 15% weaker than the last, and a gate lets go for longer each time | 102 s (65 s with nobody there) |
| Three fifth upgrades at once against Grave Clay | over 900 s, no end | a pull can't be longer than the way already walked | 565 s at most |
| Drain, a $1,130 Warlock | killed any Leviathan in under 100 s, in round 55 as in 139 | damage by percent has a limit per hit | 63% of one in a minute in round 55, 8% in 139 |
| Golden Rot and Golden Plague | paid back in 3 rounds; Golden Plague made $24,605 in round 58 | about half the pay | $12,302 |
| Save up for the big upgrades | Twin Barrels and Verdict of the Sky did next to nothing late | more damage | 2.5 and 3 to 4 times as much |

| What was unfair or dull | Fix |
|---|---|
| Popping a big balloon near the camp could cost far more lives than letting it in. Adding one good tower lost 2,569 more lives in round 53 | what comes out of a balloon never costs more than the balloon would have. Not so for bosses |
| Hard was empty from round 46 to 59, then the Hollow King ended 11 of the 19 games that reached him | eight thicker rounds, and he has 20,000 health instead of 24,000. He ends 5 of 19 |

| Wins out of 30, first six maps | Normal | Hard | Damned | Torment | Oblivion |
|---|---|---|---|---|---|
| before | 19 | 5 | 4 | 0 | 0 |
| after | 19 | 9 | 6 | 1 | 0 |

So Hard got easier, mostly through the lives rule and the softer King. With everything unlocked, bots win Oblivion on two of
these maps instead of three. Every mission and Lost Cause can still be won by at least two of 200 made-up plans.

## Still open

- **Rounds 46 to 59 on Hard** still end no bot's game, even thicker.
- **The Toll** can be fed with a cheap tower built only for that, and **Plague** and **Broken Bell** cost the bots nothing.
- **Easy** is a walk for anyone who upgrades.
- **Soul Jar** does nothing when a round is all beasts, because it feeds on pops.
- **The Blind Mine**, **The Broken Wall** and **Liar's Road** are the hardest maps: no bot wins them on Normal. Since the new plain balloons none wins **Hellmouth** (once Lava Crater) either.
- **Boats with planes are still the best build** where there is water: six of the nine Hard wins and every win above that. A Ferryman
  alone is no longer enough, but the pair may still be too good.
- **"Next now"** was only tried by bots. Whether the pay feels worth the risk is for people to say.
- **On Widow's Fork, Drowned Lagoon and Hellmouth** none of the five mixed builds wins Hard without relics or mission unlocks, so
  nothing shows yet that the three hardest settings can be won there.
- **Torment** is won once by the five mixed builds on the first six maps without mission unlocks, **Oblivion** never.
- **Round 30 is a wall.** Many lost games end at The Phantom. Bring true sight.
- **The five plain balloons differ mainly by color**, which is hard on color-blind players. Speed and size help a little.
- **Crowded corners** make towers overlap, so the smaller upgrade details are easiest to see in the side panel.

## Not tested

The pictures were drawn without a window and the sounds were measured, not heard. Nobody has yet played this version with
a mouse: the window and its icon, clicks and keys, fullscreen, saving and loading (old saves included), and sound through
real speakers are unchecked.
