HANGTOWN
A city hangs upside down over the sky. You have a rope and a gun. Climb through it, then see how long you last.
Raw Win32 + Vulkan 1.3 in C++, same engine as MURK, no libraries.

build.bat            compiles hangtown.exe (Visual C++ or g++; no Vulkan SDK needed)
run_tests.bat        runs the self-test, six parts side by side, no window
build_and_test.bat   compiles, tests itself, plays itself in a window, leaves logs in test_results

KEYS
right mouse (or e)  throw the rope, hold to swing, let go to fly. the line catches on corners and swings you round them
space               on the rope: reel in. otherwise: jump, also off walls
left mouse          fire             r  reload
wasd                run, and steer in the air
tab (or b)          spend points     esc  pause
ctrl (or c)         slide            shift  dash, once you have bought it
f3 fps   f11 window   f12 screenshot

WEAPONS (one a run)
revolver  click for every shot. six heavy rounds, dead straight.
rifle     hold to fire. fast and forgiving.
shield    hits as hard as you are going: double the speed, four times the damage. Hook something and reel into it.
          Kill it and you fly straight through. Stops shots from the front, best while you hold fire. Fire also lunges.
          Rings, beams, dives and bites are only halved, and blocking wears the guard down: at zero it breaks for a moment.
          Fire rate, burst rounds and ricochet become harder rams and a tougher guard, a shockwave, and an arc to the next enemy.
missiles  lock on to whatever is near the crosshair, chase it and explode. Aim at your feet to launch yourself.
shotgun   nine pellets, short range, and it throws you backwards. Point it down and fly.
Aim is forgiving: a shot that passes close to an enemy you can see still hits it, most of all with the revolver.
What is right under the crosshair always comes first. How close is close enough: nearMiss() in game.h.
Every upgrade that says damage or attack speed counts for all of them. The revolver stops at six shots a second;
attack speed past that goes into the damage of each round.

UPGRADES
air jump, move speed, air dash    what they say
fire rate      also a bigger magazine and a faster reload     damage     with every weapon
rope           longer, and reels faster                       health     and 5% less damage each time
live wire      your rope burns whatever it passes through     ricochet   shots jump on to the next enemy
sidekick       a tame gnat that flies beside you, shooting       burst rounds   shots splash, blasts hit wider
slingshot      let go of a hooked enemy and it flies where you look, and smashes into whatever it meets

THE CAMPAIGN
Eight stages, one life, one weapon. Each stage brings in one new enemy and its boss, and no two are built the same way.
A stage is three or four acts out of these. After the last one a gate opens. Threat goes up after each act.
  hunt      stay alive until the clock runs out
  race      eight rings against the clock. running out of time costs you only the bonus
  chase     a golden thief that runs and never fights. bring it down before it gets away
  beacon    stay within 32 m of it until it burns. it drains slowly while you are away. when it goes, it takes them with it
  boss      this stage's boss. stages 7 and 8 end with the last stage's boss beside it
And sometimes the city joins in, on them as well as on you:
  meteor shower   they come up out of the clouds. a red line shows the way, a shrinking ring the spot. some are meant for you
  rush hour       convoys of flying cars. dodge them, shoot them (they blow up), or hook one and be towed
  gale            the wind carries you, and turns now and then. on the rope or on your feet you hold better
  blackout        no sky, no windows, no lamps. only they still glow
Die anywhere and the run is over.
The campaign is saved at every gate: leave, and the title screen offers to carry on from there. Dying ends that too.
Leaving any run early still counts its score.
  1 the neighbourhood: gnat         the gnat mother     her ring of young, then she's open (wasps join in the second act)
  2 old town: wasp                  the hornet          dives where you're going; make it hit a wall
  3 the park: sower                 the gardener        armoured; fences your path with mines; its own mines hurt it
  4 the works: lancer               the furnace         a beam that goes all the way round; vents every two turns
  5 downtown: shepherd              the shepherd king   four tethered guards; kill them all and it's open
  6 the teeth: hive                 the queen           shut, except when she lets her wasps out
  7 the loose end: shears           the tailor          cuts ropes (watch for the flash); dodge its dash and it's open
  8 the root: bell                  the keeper          rings; clear the ring and it's open for a moment
Bosses are armoured outside their open moments, aim at where you're going (circling them doesn't work), and their
rings only hurt near their own plane: go over or under. Their health keeps up with your damage, fire rate and burst rounds.
Touch the ground and your multiplier is x1. Your score gets the multiplier; your spending money doesn't.

THE TREE
Bosses drop crowns, and nothing else does. Crowns buy what grows in the tree, and what you buy there is yours for good, even if
you die a second later. The tree is a wheel: it grows outwards from the middle in five branches, and a thing can be bought once
the one before it is. You start with the revolver; the other four weapons and endless are in there too. 56 things, by price:
  arms   rifle 2, shield 2, missiles 3, shotgun 4, endless 3, scavenger 3 (air kills reload), giant killer 6 (bosses +20%),
         can opener 6 (armored bosses +50%), quick hands 2 (faster reload), deep pockets 3 (a third more rounds),
         first blood 4 (unhurt enemies +50%), last word 5 (the end of a magazine hits x3)
  rope   spring heels 2 (start with an air jump), first dash 4, hot rope 6 (live wire), old friend 8 (a sidekick),
         comet 5 (dash through them), winch 3 (reels faster), long line 4 (+20 m), catapult 5 (letting go throws you 15% faster),
         soft landing 4 (the ground takes your flow slowly), updraft 3 (the clouds cost half), cannonball 5 (hard landings hurt them)
  style  tailwind 2/3 (flow grows 20% faster each), stubborn 3 (getting hurt costs less flow), long memory 3 (longer trick chains),
         showoff 5 (tricks pay money), encore 5 (every fifth trick heals and reloads), close shave 4 (near misses slow time),
         slipstream 4 (+12% top speed), on fire 6 (x4 and up: +15% damage), no ceiling 8 (up to x8), untouchable 7 (x6 and up: -25% hurt)
  city   savings 1/2/3 (+800 to start with each), haggler 3/5 (upgrades 8% cheaper each), parting gift 6 (free upgrade at gates),
         two gifts 8, interest 4 (unspent points +10% a gate), bounties 4 (elites pay double), storm chaser 3 (kills pay more during
         events), thief's cut 3 (thieves pay x3), toll 6 (stage bosses drop one more crown), courier 3 (races, chases and beacons
         +50%), fuel truck 4 (cars blow up wider), trophies 4 (bosses pay double points)
  body   thick skin 1/2/3 (+10 health each), patched up 4 (gates heal you), cornered 5 (nearly dead: +40% damage), adrenaline 4
         (nearly dead: faster), regrowth 5 (heal in the air up to half), sweet tooth 3 (better pickups), bloodthirst 5 (air kills
         heal 2), feast 5 (bosses heal you), spite 4 (hurt them back), grudge 5 (hurt: +30% damage for 4 s), braced 4 (rings, beams -25%)
A stage's boss drops 1 crown in stages 1 and 2, 2 in stages 3 to 5 and 3 in stages 6 to 8, twice that the first time you ever beat
it. The second boss in stages 7 and 8 and every boss in endless drop 1. Secret bosses drop 10 the first time, 3 after.
Everything together costs 251. Crowns are saved the moment they drop. Practice pays none.
Today's city is the same for everyone, so only your weapons count there.
Saves from before the tree keep their weapons and endless, and get crowns for the bosses already beaten.

SECRET BOSSES AND PRACTICE
Clearing a level in a campaign lets you practice it with that weapon.
Beat the whole campaign with the revolver, rifle, shield or missiles and something under the root wakes up: a secret boss
for each. Once found, it can be fought again with "hollow" on the weapon screen.

MENUS
Mouse, or arrows / wasd and enter, on every screen. esc goes back. Throwing away a run asks twice.

ENDLESS
One map. Pick a weapon. It starts with gnats. Every second threat level a boss comes, and once it's down the next
enemy joins in, until everyone is there. Then the secret bosses you've beaten, then more than one boss at a time.
In between, the city throws one of its events at you.
Upgrades have no limit here.

WHO LIVES THERE
  gnat shoots. wasp flies into you. lancer charges a beam. shears cut your rope. sower drops mines: shoot them near others.
  hive hatches wasps. shepherd shields its neighbours. bell fires rings.

HOW IT SCORES
Kills pay points times your flow. Flow grows while you are moving through the air and drops to nothing the moment you touch the ground.
Everything you earn counts as score and can also be spent. Spending never lowers the score.
Threat goes up after every act (every minute in endless): more of them, tougher, harder hitting.
Drag out a boss fight or a beacon, or loiter at an open gate, for more than a minute and small kills pay less and less, down to nothing.
Falling through the clouds costs 22 health, then the updraft throws you back up.
When a boss falls, time slows for a moment.

TRICKS
Wall jumps, slingshots (let go above 28 m/s), kills in the air or on the rope, two kills at once, rocket jumps,
rings dodged by a hair, and swinging round a corner are all tricks. Each new one grows the chain and pays more;
the same trick twice running doesn't grow it. Tricks pay score, never spending money. Touch the ground or get hit
and the chain is over.

MUSIC
Jungle, written while you play. The level picks tempo, mode and its own lead instrument; the world's seed writes the tune;
threat and how many are around you decide how hard it goes. Sound, music and wind have their own sliders.
  neighbourhood: electric piano   old town: accordion   park: flute   works: struck steel pipes   downtown: acid synth
  teeth: war horn   loose end: harp   root: pipe organ   endless: hoover synth   the hollow: choir

TODAY'S CITY
"today" on the weapon screen is a campaign in the city of the day: the same seed for everyone, all day.
Your best try there is kept as a ghost (hangtown_ghost.dat), a pale figure you race on every try after it.

WORLDS
Every run grows new ones from a seed. hangtown.exe --play --seed 4242 --level 5 goes straight to one.
A rope catches on trees, cars and lamps as well as on buildings and rock. You and your shots go through them.
The same goes for balconies, fire escapes, billboards, vans and dead trees. Water tanks and cranes are solid.
An orange lip means you can stand on it. A lime glow is always an enemy.

SOURCE
land.h world growth and collision   dress.h street furniture, balconies, roofs, plants (how much of each: DRESS, per theme)
models.h building tools and bosses   models_world.h scenery   models_enemy.h enemies   models_gear.h weapons, arm and hook
game.h rope, combat, upgrades   audio.h sound   jungle.h music   leads.h lead instruments
scene.h drawing   render.h Vulkan   main.cpp window, HUD, saves, tests   menus.h every menu   icons.h their icons
perks.h the tree: PERKS (names, prices, what grows from what, where it sits on the wheel) and how many crowns bosses drop
Numbers worth tweaking are at the top of game.h: UPS (upgrades), EDEF (enemies and bosses), STAGES (what each stage is made
of, act by act), PURSE_K (how fast money comes in) and LV (levels).
hangtown.exe --play --level 3 --act 2 starts at an act, --event 1 to 4 starts an event, --kit gives some of every upgrade.
Boss behaviour is in bossBrain() in game.h. Buying from the tree is buyPerk() in menus.h.
THEMES in land.h shapes the districts, styleOf in jungle.h the music.
hangtown.exe --hidden --tour takes 57 pictures of places and models into test_results (the folder has to exist) without
showing a window. --hidden works with --auto too: nothing on screen, no keys taken.
After editing shaders/, run tools_embed_shaders.py (needs the Vulkan SDK), then build.bat.
.clang-format holds the code style. One statement a line: a comment in the middle of a long line once switched off the music.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
