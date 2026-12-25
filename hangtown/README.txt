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
          Fire rate, burst rounds and magazine become harder rams, a shockwave and a tougher guard.
missiles  lock on to whatever is near the crosshair, chase it and explode. Aim at your feet to launch yourself.
shotgun   nine pellets, short range, and it throws you backwards. Point it down and fly.
Aim is forgiving: a shot that passes close to an enemy you can see still hits it, most of all with the revolver.
What is right under the crosshair always comes first. How close is close enough: nearMiss() in game.h.
Every upgrade that says damage or attack speed counts for all of them. The revolver stops at six shots a second;
attack speed past that goes into the damage of each round.

THE CAMPAIGN
Eight stages, one life, one weapon. Each stage brings in one new enemy and its boss. A stage is four threat levels of a
minute each: its boss arrives after the second minute, and after the fourth it comes back with the last stage's boss
beside it. Bring them down and a gate opens. Threat holds still while a boss is alive. Die anywhere and the run is over.
The campaign is saved at every gate: leave, and the title screen offers to carry on from there. Dying ends that too.
Leaving any run early still counts its score.
  1 the neighbourhood: gnat         the gnat mother     her ring of young, then she's open (wasps join in minute two)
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

WEAPONS AND WHAT THEY UNLOCK
You start with the revolver: one click, one heavy shot, six to a cylinder. Beat the campaign with it and something
under the root wakes up. Beat that and you get the rifle. Beat the campaign with the rifle and the next one wakes,
and so on: revolver, rifle, shield, missiles, shotgun. Each secret boss can be fought again from the weapon screen
once you've found it. The shotgun kicks you backwards: point it down and fly.
Winning any campaign opens endless. Clearing a level in a campaign lets you practise it with that weapon.

ENDLESS
One map. Pick a weapon. It starts with gnats. Every second threat level a boss comes, and once it's down the next
enemy joins in, until everyone is there. Then the secret bosses you've beaten, then more than one boss at a time.
Upgrades have no limit here.

WHO LIVES THERE
  gnat shoots. wasp flies into you. lancer charges a beam. shears cut your rope. sower drops mines: shoot them near others.
  hive hatches wasps. shepherd shields its neighbours. bell fires rings.

HOW IT SCORES
Kills pay points times your flow. Flow grows while you are moving through the air and drops to nothing the moment you touch the ground.
Everything you earn counts as score and can also be spent. Spending never lowers the score.
Threat goes up every minute: more of them, tougher, harder hitting. It holds still during a boss fight.
Drag out a boss fight, or loiter at an open gate, for more than a minute and small kills pay less and less, down to nothing.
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
scene.h drawing   render.h Vulkan   main.cpp window, menus, HUD, tests
Numbers worth tweaking are at the top of game.h: UPS (upgrades), EDEF (enemies and bosses) and LV (levels).
Boss behaviour is in bossBrain() in game.h. Unlocks are cleared() in main.cpp.
THEMES in land.h shapes the districts, styleOf in jungle.h the music.
hangtown.exe --hidden --tour takes 57 pictures of places and models into test_results (the folder has to exist) without
showing a window. --hidden works with --auto too: nothing on screen, no keys taken.
After editing shaders/, run tools_embed_shaders.py (needs the Vulkan SDK), then build.bat.
.clang-format holds the code style. One statement a line: a comment in the middle of a long line once switched off the music.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
