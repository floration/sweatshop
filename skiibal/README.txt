SKIIBAL
Endless downhill on a procedural mountain. Skiers come out of the trees to chase you down and snowball you.
You brought a rifle; a minigun, a chainsaw, an RPG and a flamethrower come with the ski pass. Arcade scoring: tricks, kills, headshots,
collaterals, streaks, combos.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Every sound is synthesised; the music is procedural jungle
(hangtown's jungle engine: a synthesised break chopped and re-cut live, sub, reese, stabs, a lead).

Run skiibal_prebuilt.exe, or build.bat to compile skiibal.exe.

KEYS
menus        W S (or up/down) move    A D (or left/right) change    enter, space or click  pick    esc  back
             the mouse works everywhere. G opens the gear from the title and after a run
mouse        look / aim (your head turns on your body; carving turns your body)
left click   fire (hold for minigun/flamer/saw)    right click  scope / aim down sights (rifle: wheel zooms)
1-5, wheel   pick a weapon (1 rifle, 2 minigun, 3 RPG, 4 flamer, 5 saw)    Q  last weapon    R  reload
A D          carve left / right
W            a bit faster, 15% at the most (the rest of your speed comes from the slope and the scoring boosts;
             you skate along on your own if you nearly stop)
S            brake / snowplough. In the air: a bit slower, 15% at the most
space        jump: HOLD it, then LET GO (full after 0.3 s, the bar under the crosshair says when). Letting go is
             what jumps; a quick tap is only a small hop
in the air:  wheel up front flip, wheel down back flip: six notches is one flip, and if you stop close to
             upright you straighten up by yourself (the wheel only changes guns on the snow; 1-5 and Q always do)
             A D drift left / right to pick where you land (they never turn you), W S a bit further / shorter,
             shift grab
             space STOMP: drive straight down, squared up for a clean landing that never hurts, and the
             landing blast flattens anyone close (STOMPED, two or more is a special). Needs 2.5 m of
             air under you, and 2.5 s between stomps
AIR          a ring on the snow shows where you'll land: cyan clean, orange it'll hurt, red with an X there's
             a tree / rock / cabin there. Gravity gets heavier the faster you go (x1.8 from 80 to 180 km/h),
             so a jump at speed doesn't sail for ever. Every shot in the air pushes you the other way: the
             minigun is a thruster, the RPG a kick, the flamer a steady shove, the rifle a nudge. SKIING tab
             has all of it.
MESSAGES     everything the game has to say (kills, tricks, warnings, tips, bosses) slams into one spot over the
             crosshair, one at a time. The more there is waiting, the quicker they go by; a warning (JUMP!) cuts in
             front, and whatever has waited too long is dropped. Your perks show for a moment after a new one, and
             on the pause screen. The bursts go away with "white/red flashes" at 0 (CAMERA tab)
esc          pause (R restart, Q end the run)
[ ]          mouse speed    M  music on/off    F11 / alt+enter  fullscreen
tab          every number in the game (anywhere; pauses the run)

FIRST RUN
The first time there's nothing to choose: drop in. The controls come up one at a time when they're some use (turn, jump, shoot,
flip, scope, weapons, reload) and don't come back. Mountains, difficulty, gear and the ski pass appear on the title after that
run. The weapon list only shows once there's a fight on.

SKI PASS
Every run earns xp, whichever way it ends, and every level opens one thing: a gun, a piece of gear, a mountain, the second
perk slot. The last one comes at level 31; the levels go on after that.
  GUNS    you start with the rifle. MINIGUN at level 2, CHAINSAW 5, RPG 7, FLAMER 10. Until then they aren't in the weapon list,
          the wheel skips them, their number says when they open, and no goal or boss perk asks for one.
  SCORE   a better run pays more, but not in proportion: ten times the points is three times the xp. Easy x0.8, hard x1.3.
  GOALS   three at a time (38 in all). Some have to be done in one run, others add up over as many as it takes. They show
          for the first seconds of a run and in the pause. Swap one you don't like on the ski pass screen. When you've
          done them all they come round again, asking and paying half as much again.
  MEDALS  four on each mountain, for its best score on any difficulty: bronze 50,000, silver 250,000, gold 1,000,000,
          black diamond 2,500,000.
Mountains open at level 4 (GLASSWATER), 8 (IRON PASS), 12 (THE WIDOWMAKER) and 15 (HOLLOW GLACIER); WHITEPINE, BROKENBACK, SLEIGHBELL and
the DAILY MOUNTAIN always are. A save from before the ski pass keeps every mountain and the gear it had on, and its
records are paid out as xp. One from before the guns were on the pass keeps everything it had open; the guns go by its level. A TUNED RUN (see below) earns nothing.
Don't want any of that? OPTIONS, MORE, "open everything on the pass".

OPTIONS
Mouse speed, left / right sensitivity (how hard A and D turn you, and push you in the air, 20 to 180%), field of view,
volume, music, screen shake, fullscreen and the list of controls. MORE has sound effects, speed
blur, blood and the slider screen below. From the title and from the pause.

EVERY NUMBER IN THE GAME
TAB opens a slider for every number in the game, in tabs: SKIING (gravity, max speed, drag, grip, turn,
carve, skate, jump, air drift, flips, landing tolerances, tree smashing, boost, health), CAMERA (FOV, FOV widening,
gun size: the gun has a lens of its own, so it looks the same at any FOV,
head lean in an air drift, gun weight, shake, rumble, hitstop, speed lines, blur, flashes, vignette), WEAPONS (rounds, fire rate, reload, damage,
spread, climb, rocket speed, blast/fire/tree radius, fuse, self-push, flamer range/heat, burn time, axe
reach/lunge, tree damage), ENEMIES (count, spawn rate, health, speed, aim, throw rate, snowball damage),
EVENTS (how often the rare enemies and the events come, what each of them does to you, or pick one event only),
GORE+FX (blood, chunks, per-weapon flesh chunk count/size, how much the hit direction aims the gore,
blood on the snow, launch force, chunk lifetime/limits, explosion size, smoke,
fire, snow spray, snowfall), SKY (length of a day, starting hour, night, northern lights, lamps, glow), MOUNTAIN (steepness, path bends size/length x3, run width, forest density,
valley walls, kickers, moguls, bumps, fog, draw distance - the mountain rebuilds when you let go), MUSIC
(volumes, and how much speed, score/combo and nearby enemies push the music), SCORING.
Drag a slider or use up/down + left/right (shift = fine), right click or backspace puts one back to its
default (the faint tick on each slider), Q/E or click to change tab, RESET TAB / RESET ALL. Changed values
show in gold and are saved to skiibal_tune.cfg (delete it to go back to stock).
A run played with any of the game's own numbers moved (SKIING, WEAPONS, ENEMIES, EVENTS, MOUNTAIN, SCORING) is a TUNED RUN: the
HUD says so and it doesn't go on the BEST list. The camera, gore, sky, music, fog and draw distance don't count.

MUSIC
The jungle follows how you're doing: the faster you go and the bigger your score and combo (and the more
of them are around), the harder it goes - it drops into the full break, brings in the reese, ride and
stabs, cuts the break up wilder and pushes the tempo; hitting a high crashes straight into a drop.
Under the chopped break sit a synthesised kick and snare body, a sub with an octave-up bass layer that
speakers can carry (ducked by the kick), and a reese in the drops. Every eight-bar phrase ends in a fill -
snare roll, tom run, stutter, or a drop-out where the sub dives and a riser takes over (about a third are
skipped so you can't set a watch by them) - and every fill lands on the one with a crash and a kick.
It moves on: every 32 bars new chords and a new lead phrase, every 64 a key change and a new bassline, and
never more than 32 bars of drop without a breakdown or a half-time section. Busy leads rest 8 bars in 32.
It answers you: specials and big moments fire a sting that lands on the next beat (one per 4 s at most),
every kill hits the snare, a boss turns it half-time with the reese wide open, low health dulls the world,
and dying winds the tape down. The prize sounds (trick, streak, bank, special) are played in the track's key.
Until you start a fight it's calm - pads, a quiet lead and a soft groove (hats, a light snare, a short sub).
Your first shot crashes it into the drop; when things calm down again, a closing fill and the drums go.
Mix: the music ducks under the sound effects and the whole lot goes through one limiter, so a gunshot
over the drop is loud, not distorted. MUSIC tab: duck amount, volumes, how it reacts.

SEVEN MOUNTAINS (each keeps its own BEST for every difficulty)
  WHITEPINE       the home mountain: a bit of everything.
  BROKENBACK      red rock, tight walls, a gorge every few hundred metres.
  GLASSWATER      wide, gentle and open, with long frozen lakes. Starts at dawn.
  IRON PASS       villages, larch woods and a working railway.
  THE WIDOWMAKER  steep, starts at dusk, avalanches far more often than anywhere else, and all the hazards below.
  HOLLOW GLACIER  360 m of open snow, then one ice cave that never ends. It's a string of chambers, and each one you get
                  through without a wipeout pays (CLEAN THROUGH ...):
                    THE BLUE HALL      wide, with a few pillars, kickers and rails.
                    THE PIPE           narrow and round, a slalom course with walls to ride.
                    THE FROZEN RIVER   the floor is ice: less grip.
                    THE CATHEDRAL      the tallest, full of pillars; part of the roof has fallen in, so you see the sky.
                    THE MAGMA CHAMBER  a rare one: basalt, lava falls and streams across the way.
                  Skiers and bosses come down through the roof. No helicopters or avalanches in here, but earthquakes
                  shake the icicles loose.
  SLEIGHBELL      Christmas all year: villages, elves, reindeer and gingerbread men, then Santa, then Krampus. Open to everybody.
What's coming up shows at the top of the screen with its distance.
  GORGE + BRIDGE  the planks start falling in behind you the moment you're on them: don't slow down. A bridge only works
                  once. You can also clear the whole gorge in the air (GORGE JUMP). Falling in hurts and puts you on
                  the far side.
  FROZEN LAKE     hardly any grip or brakes. The ice opens up wherever you've just been, so keep moving; the marked holes
                  are open already. Stomps, hard landings and rockets break it too.
  RAILWAY         bells and red lights mean a train. Beat it, brake, or jump it: there's a snow ramp down the middle before every
                  track (orange poles, blue lip), and a full jump off the end of it clears any train. Just skiing off it only
                  does it with a lot of speed on. Beside the ramp the snow stays low. Coming down on the roof counts too
                  (OFF THE ROOF). Being hit costs a lot of health.
  ICE CAVE        the run goes through a glacier for 164 m, on every mountain (GLASSWATER has the most). Loose icicles drop as
                  you arrive; shoot any of them down onto whoever is underneath (ICICLED), or put a rocket in the roof. The
                  sides are bare ice you can ride up (WALL RIDE), the pillars in the big hall are solid. An avalanche goes
                  over the top (SAFE UNDER THE ICE), and coming out without a wipeout pays (CLEAN THROUGH THE ICE CAVE).
  LAVA CAVE       now and then the cave is black basalt instead. Lava pours through the roof and runs down one side, with
                  streams across the floor: jump them (LAVA JUMP) or go round the end. Touching lava burns and throws you up.
They're as dangerous for everybody else as for you. EVENTS tab: how often, damage, how fast bridges fall and trains run,
how much an icicle hurts, how many are loose, how bright the crystals glow.

RIVALS
Now and then somebody turns up who only wants to out-ski you: INGRID, THE DUKE, MOTOKO, BIG SVEN, ZARA or OLD PAVEL. For 45
seconds you're scored against each other on tricks, rails, gates and stunts (scoreboard top right; kills don't count).
They throw flips, spins and grabs off the same kickers, jump trains, and wipe out sometimes. Win for points, health and
ammo. They never attack you. You can shoot them, but that ends the contest and starts a fight.

GEAR (G) - opened a piece at a time by the ski pass; each one gives something and most take something
SKIS all-mountain, downhill racers, twin tips, powder fats, ice blades.   BOOTS soft shells, spring heels, race shells, shock boots.
BINDINGS standard, bolted down (hardly any recoil), quick release, loose screws (every gun is an engine).
WEAPON KIT standard issue, marksman, gunner, demolition, lumberjack.
PERKS (two) second wind, showoff, vampire, hot streak, magpie, bulldozer, daredevil, light feet.
The screen only shows what you own, and a slot turns up once there's a choice in it. It's kept in skiibal.cfg.

RECOIL
Every shot pushes you, on the snow as well as in the air. Fire behind you to speed up, ahead to lose a little, to the side to
slide across the run, and an RPG at your feet to hop. The minigun is the strongest over time. SKIING tab: snow and air recoil.

DAILY MOUNTAIN
A / D on MOUNTAIN on the title goes round all seven, and after the last comes the DAILY MOUNTAIN: today's date is the seed,
so it's the same mountain for everyone today - the same bends, trees, kickers and rails, and the same first skiers out of
the same trees. It has its own BEST for each difficulty, which starts again at midnight.

THE MOUNTAIN
It never ends and is never the same twice. A groomed run winds down a valley in big sweeping bends with
tighter S-bends laid over them; the outside of every bend is banked so it carries you round. Go over a crest
fast enough and you fly off it (SKIING tab: how hard your legs hold you down). The forest thickens and
the walls climb either side. Kickers (orange poles, blue lip line) are built on the run; mogul fields,
rollers, rocks, snowmen, slalom flags, cabins and a chairlift with moving chairs are scattered along it.
Rocks, lift towers and cabins wipe you out if you hit them, and stay solid while you tumble (no sliding
inside them). A wipeout is a short lurch onto your side, not a barrel roll: SKIING tab has sliders for
how far the view tumbles and how fast it rights itself after a landing. Snowmen just explode. Trees can come down: hit
one fast and you smash straight through it (it topples, you lose a big chunk of speed and a little health,
no wipeout, combo kept); a rifle round fells one, the minigun chews through one in a second, the chainsaw cuts one in about half a second, and an RPG flattens
everything round the blast (TIMBERRR). A falling tree crushes anyone it lands on (FLATTENED).
The mountain changes every ~400 m, with the name showing at the top as you enter. New kinds open up as you get
further down (every 4 km: woods from the start, then the rockfield, the rollers, and the village at 12 km):
  OPEN SLOPES     the classic run.
  THE DEEP WOODS  trees crowd onto the run, and fallen logs lie across it - jump them (LOG HOP) or go round.
  ROCKFIELD       boulders everywhere, on the run too, and broken lumpy ground. Fewer trees.
  THE ROLLERS     long waves across the run that throw you if you're quick, and nearly every kicker gets built.
  VILLAGE         cabins down both sides close to the run, and iron lamp posts along its edges (don't).

SLALOM, RAILS AND PERFECT LANDINGS
SLALOM   every run opens with a course, and more turn up all the way down: six pairs of red and blue panels
         swinging across the run. Go between them (on the snow or in the air). Each gate in a row pays more than
         the last and shoves you on; miss one and the count starts again. All six is a CLEAN COURSE. An arrow
         bobs over the next gate, and the pips at the top show how you're doing.
RAILS    a yellow-ended rail between two tall pennants. Ski straight up its ramp, or drop onto it from the air
         (you lock on if you're close and lined up; any trick you were doing is scored). It carries you to the
         end, paying by the metre, with the combo clock frozen. Jump off any time; hold A or D as you jump to
         pick the side.
PERFECT  come down from a flip dead upright: PERFECT LANDING, bonus points, a shove
         downhill and none of the speed a normal landing costs.
A tree you're too slow to smash can't pin you: lean on it for a moment and it goes over.
Sliders: MOUNTAIN (course and rail chance), SKIING (rail catch distance and friction, how square is perfect),
SCORING (points for each).

SCENERY
The mountains on the horizon are a real 48 km piece of land, raised and then worn down by half a million raindrops
when the game starts (about a second, in the background): peaks, gullies, forest, a lake, village lights after dark.
They're lit live, so they go pink at sunset and green under the northern lights. The slope itself carries on for
860 m. Snow has drifts, groomed ridges that follow the run, old ski tracks and glitter, and rock shows where it's steep.
Trees, rocks and cabins throw blue shadows on the snow, and a tree's shadow goes when the tree does. Everyone
leaves ski tracks, you too. Yellow chevron boards stand outside the sharp bends and point the way round (they
break: SIGN SMASH). Saplings, bare shrubs, dead grass and stumps along the edges aren't solid. Cabins have smoking
chimneys, shutters, icicles and woodpiles; the village has strings of coloured lights over the run; people ride
the lift up; every few hundred metres something crosses high over the run: telephone wires on wooden poles (crows sit
on them and scatter as you come), another chairlift with people on it, gondola cabins that glow at night, or a power line
on steel pylons with orange balls on the wires. You pass through the wires, but the poles are solid (they stand in the
trees). Crows wheel over the valley; clouds drift; the wind drags loose snow along the ground.
MOUNTAIN tab: how often wires and lifts cross overhead, shadow strength, undergrowth distance, and two draw distances (full detail, forest): turn the forest
one down first if the game runs slowly.

DAY AND NIGHT
A whole day goes by every 8 minutes. A run starts mid-afternoon: the sun sets ahead of you about a minute in, it's
dark by two, and it comes up again after about five. At sunset and sunrise the clouds catch fire, the snow turns pink,
shadows stretch and sunbeams come over the peaks. At night there's a moon, the Milky Way, shooting stars and the
northern lights, which tint the snow under them. After dark your helmet lamp comes on, and so do the cabin windows,
lamp posts, village bulbs, slalom gates, kicker flags, neon under the rails, and a head lamp on everyone hunting
you (the Yeti's eyes glow instead). Gunfire, rockets, explosions and burning men light up the snow.
SKY tab: minutes per day (0 stops the clock), the hour a run starts, night brightness, northern lights, clouds,
helmet lamp, other lights, glow and sunbeams.
The colour of the air at every height of the sun, the stars and the Milky Way are computed by UniverseBox when the
game starts (about a second, on the processor, in the background). Clouds, moon and northern lights are drawn on top.

THEM
Skiers (bright jackets), snowboarders (green, fast) and big lobbers (purple, throw three at a time) spawn
inside the forest, ski out onto the run and pace you, flanking, ahead and behind, winding up and throwing
snowballs that lead your line. A yellow ! marks a man winding up; arrows at the edge of the screen point at
the ones you can't see, and a ring/arrow warns of a snowball about to hit you. More of them, throwing more
often and more accurately, the further down you get. They can also wrap themselves round a tree.
They leave you alone until you attack: nobody throws anything until you fire (the HUD says PEACEFUL, and
the markers are blue). Once it's a FIGHT, go 30 s without one and they calm down again
(it takes longer the later it gets, up to 90 s).
A full run is paced over ~14 minutes (ENEMIES tab): the cast, how many there are, how often and how well
they throw all ramp up over it. Boarders turn up at ~40 s, rammers ~1.7 min, blockers ~3, snipers ~4.6, lobbers ~6.3;
the first of each new kind spawns the moment it unlocks.
HOW MANY: 6 to begin with, 1.1 more a minute, 24 at most (x0.8 on normal, x0.6 on easy). Only the ones within 100 m count, and
the emptier it is round you the sooner the next ones come (up to x3), so shooting fast brings more of them instead of clearing
the hill. About a third of the time they come as a group of two or three. While a boss is up only about half of them stay in it.
OVERTIME: after those 14 minutes everything that hits you hurts 15% more for every minute that goes by, they throw that
much more often too, and once you've killed somebody there's no calming them down. Nobody skis for ever.
The rest of the cast:
  RAMMER   black, red helmet. Sits back, flashes !!, then charges straight at you - get hit and it hurts
           a lot and cuts your speed; make him miss close up for DODGED.
  BLOCKER  hi-vis with a STOP sign. Plants himself on the run ahead and throws from there. Ski into him
           and you BOWL HIM OVER (it hurts more below 100 km/h).
  Enemies never wipe you out: a hit is a STUMBLE instead - it just cuts your speed and your combo, no loss
  of control (snowball ~6%, ice ball ~10%, blocker ~16%, rammer/boulder ~20%, boss ~28%).
  SKIING tab: stumble strength (0 = off) and speed lost.
  SNIPER   white camo on the treeline far ahead. A red laser and a flashing + while he aims, then a fast,
           flat ice ball that hurts.
  BOSSES   every 3 minutes, and never sooner than 30 s after the last one is gone; in the last quarter of
           a run they come as a pair (BOTH OF THEM): THE YETI (giant, smashes through trees, fanned volleys, a charge, a boulder)
           and THE MOUNTAIN KING (crown and cape, volleys, a charge, a barrage). A health bar up top; they
           don't go down to one shot - rifle 7 (16 to the head), rocket up to 19, saw ~40 a second, the
           minigun chews, fire burns. Killing one heals you fully, pays a fortune, and drops a PERK. Each one has a quarter more health
           than the first; a pair has 70% each.
  ELITES   from 10 minutes in (an ELITES banner), some of them come armoured: steel chest plate, shoulder
           plates, a gold-crested helmet and a gold belt. The first killing blow only cracks the armour
           (ARMOUR CRACKED, sparks and plates flying), which counts as half a kill: half the ammo, the rifle
           round back with a half-quick bolt, half a body towards a collateral or multi blast. The second
           kills (ELITE DOWN, bonus points and ammo). Bowling an armoured blocker cracks him and knocks you
           back. Their share grows from 0 at 10 min to half of everything at 15 min.
           ELITE BOSSES (every boss after 10 min) have 1.4x health, gold spikes, and two new moves:
             the Yeti: GROUND POUND - he squats, leaps and slams down (a deep boom and JUMP!), sending a ring
               of snow rolling out across the slope. Be in the air when it reaches you, or press jump just
               as it does (JUMPED THE WAVE), or take a hit and a stumble. And an AVALANCHE: three boulders fanned across the run.
             the King: CALLS HIS GUARD - two armoured rammers arrive beside him. And ROYAL HAIL: a fast,
               wide sweep of fourteen snowballs.
           ENEMIES tab: when elites start, when they peak, their top share, elite boss health, shockwave damage.
  RARE ONES  one about every minute, from 42 s in, on top of everybody else. Like the rest they do nothing until you've
           started a fight, and they give up and leave after a while. The machines take several hits (a small health
           bar shows once they're damaged) and leave a burning wreck that blows up a moment later: keep clear.
             WOLF PACK     three of them from both sides, one after another. They crouch, run at you and jump. A bite's small.
             SNOWMOBILE    two up. The one on the back throws snowballs in fours, then the driver revs up and runs at you.
             SNOW LEOPARD  comes out of the trees, goes flat, then pounces. One shot is enough if you see it in time.
             HELICOPTER    hangs over the run ahead, swaying. A red laser, then a burst of ice; or four boulders tipped out.
                           Rifle 6 (3 to the cockpit or tail rotor). It comes down spinning: CHOPPER DOWN.
             PISTE BASHER  a big tracked groomer that comes down slower than you, knocking trees over and swinging across to
                           block you, with somebody on the roof heaving boulders. Shoot it or get past (OVERTOOK THE BASHER).

THE BIG CAST
On top of all of those, a new lot turns up every quarter of a minute or so, and nobody comes twice until everybody who can has been.
The first time you ever meet one, a line says what to do about it. EVENTS tab: how often.
WEAK SPOTS   anything with a special place to shoot (legs, wings, eyes, a cable, whoever is driving) has it marked in
             hot pink: a pulsing light on the spot and brackets round it on the screen. No marker, no weak spot just
             then. The first time you meet each one it goes slow for a moment and a card says how it works, and a
             bullet that does nothing says why (NO DAMAGE: SHOOT THE LEGS). Which ones you've had is in the save.
  ON SKIS
    SKI PATROL           puts whoever you shot last back on their skis. Shoot them before the revive.
    TANDEM PAIR          two on one long pair of skis. Drop one and the other panics.
    SHIELD SKIER         behind a cabin door. Shoot the feet, or wait till the door swings.
    SKI SCHOOL           an instructor and a snake of beginners. Without the instructor they fall over.
    BIATHLETE            skis ahead, lies down, five shots.
    SNOWBALL MACHINE GUN on a sledge. Shoot the two towing it.
    CLOTHESLINERS        a rope between two of them. Jump it, or shoot one.
    SKI JUMPER           over your head and down on you.
    CURLERS              slide stones at you. Shoot the stones back.
    DRUMMER              everybody throws faster while the drum goes.      FLAG BEARER  plants walls of flags. Ski through them.
    THIEF                takes a gun off you and runs. Chase it.           FAKE GATE CREW  gates in the wrong colors. Don't.
    MIRROR SKIER         does what you did a second ago. Steer it into a tree.
    FROZEN MOUNTAINEERS  get up out of the snow and hang on to you. Jump to shake them off.
  STANDING ABOUT
    LUMBERJACKS drop trees across the run.   ICE FISHERS hook you on the lake: shoot the line.   FIGURE SKATER on the lake: shoot
    between the spins.   ANGRY CABIN OWNERS with a shotgun, sometimes, when you go past a cabin.   SNOWBALL CATAPULT: what it throws
    keeps growing.   LIVING SNOWMEN: the head is a bomb.
  ANIMALS
    BEAR (asleep till somebody shoots near it), MOOSE (across the run: hold jump to duck under), MOUNTAIN GOATS (shove you off your
    line), SNOW MOLE (move off the hump), SNOW SNAKE (grind it while it sleeps), EAGLE (drops people on you), BATS in the caves,
    and at night OWLS that want your lamp and FROST WISPS.
  THINGS
    RUNAWAY SNOW CANNON, BOBSLEIGH TEAM (every head slows it down), PARAGLIDER (shoot the canopy), CHAIRLIFT GANG (shoot the cable),
    DRONE SWARM (a wall: shoot a hole in it), ROGUE GONDOLA, ICE GOLEM (the pieces keep coming). AVALANCHE SURFERS ride an avalanche.
  BOSSES (as well as the Yeti and the King; the first boss of a run is one of the simpler ones)
    THE TWIN SLALOMERS   only the glowing one can be hurt, and they swap.
    THE AVALANCHE WORM   under the snow. Keep off the cracks, shoot it when it's out.
    THE ICE DRAGON       shoot the wings and it comes down.
    THE SNOWPLOW KING    land on his back, or make him miss you when he charges: the hood opens, shoot the engine.
    THE OLD CHAMPION     a ghost. Bullets go through: only out-tricking him works.
    THE LIFT OPERATOR    a lift pylon that got up and walked. Shoot out the legs.
    THE MOUNTAIN ITSELF  only in overtime. Go into the mouth and shoot the eyes.
  CHRISTMAS (SLEIGHBELL all year; the other mountains now and then in December)
    ELVES (shoot the presents), REINDEER (they charge), GINGERBREAD MEN (eat them up close), SANTA in the sleigh (shoot the sack for
    ammo), and KRAMPUS (jump the chain).

EVENTS
The mountain does these whether or not there's a fight on, the first at about a minute and a half, then after every
minute or two of calm. They get the others as readily as you (no ammo for those). A line top left says how it's going, and
getting through one pays.
  AVALANCHE      a wall of snow behind you. Keep moving and you'll outrun it; stop or crash and it buries you for a bit.
  WILDFIRE       480 m of burning forest. Go round the flames on the run or jump them (FIRE JUMP); burning trees come down
                 across it. No burns at all is NOT EVEN SINGED. The forest stays black afterwards.
  METEOR SHOWER  a red ring on the snow shows where each one lands. The inner ring closes as it comes.
  WHITEOUT       you can hardly see, and neither can they: their aim goes to pieces.
  EARTHQUAKE     trees fall across the run and boulders roll over it.
  ERUPTION       a rare one. The volcano on the horizon goes off: lava bombs land in the orange rings and burn holes in the
                 snow, and streams of lava come down the side of the valley and across the run, taking the trees with them.
                 Jump them, or go round the end. Skiers who don't look go INTO THE LAVA. No burns at all is NOT EVEN WARM.
EVENTS tab, "only this event": 1 avalanche, 2 wildfire, 3 meteors, 4 whiteout, 5 earthquake, 6 eruption. How often the
volcano goes off, how many bombs it throws, how much lava hurts and how many caves are lava caves are sliders too.

BOSS PERKS (not the two you pick as gear)
Every boss you kill drops a perk: the run stops and you pick one of three (1 2 3 or click). They last the run, most stack:
  THICK SKIN    +25% max health (x3)        QUICK HANDS   reloads and the bolt 20% faster (x3)
  DEEP POCKETS  +50% spare ammo, refilled (x2)   BLOODTHIRST  kills heal +5 more (x3)
  HANG TIME     combo bar 35% longer (x3)   BIG BANG      RPG blast 30% bigger (x2)
  IRON KNEES    landings hurt far less, land crookeder (x1)   ADRENALINE  +15% points (x3)
  COLD BLOODED  hits hurt 20% less (x3)     DEEP BREATH   health comes back sooner and 50% faster (x2)
What you've got shows under the score. ENEMIES tab: switch them off.

DIFFICULTY (on the title screen; each has its own BEST)
  HARD     the game exactly as the sliders have it, but ammo from kills (and what you start with) x0.7.
           Normal gives x1.1, easy x1.6.
  NORMAL   enemy damage x0.7, throw rate x0.78, aim error x1.25, 80% as many, stumbles x0.7, regen x1.4,
           boss health x0.8, wind-ups (rammer !!, sniper laser) 25% longer, the break after a boss 25% longer.
  EASY     damage x0.45, throw rate x0.55, aim error x1.6, 60% as many, stumbles x0.4, regen x2,
           boss health x0.6, wind-ups 60% longer, the break after a boss 50% longer.

AMMO
The rifle never runs out. Everything else does: the minigun and RPG reload out of a stock of spare rounds
and rockets, the flamer and chainsaw burn fuel while you use them. You start with full magazines and about a third of the spares.
Every kill tops up the OTHER weapons by a twentieth - the gun that got the kill gets nothing back - so rifle
kills feed the big guns and the big guns burn it. A boss kill tops up most of the way, and a special kill
gives the weapon in your hands half a load. Kills the mountain makes for you (TIMBER, or a felled tree landing on someone) give no ammo. Spares show next to the weapon list; run one dry and pull the trigger and the rifle comes back
up. Hard gives 0.7x the ammo, normal 1.1x, easy 1.6x. WEAPONS tab: switch it off, or change any of the numbers.

THE RIFLE
One shot, one man, into a mass of blood and bones (skull, spine, ribs, femurs, meat, jacket, skis). The
bullet goes straight through people, so line them up. A man exploding next to another sets him off too.
You can shoot snowballs out of the air. Tree trunks stop bullets; needles don't.
A kill puts the round straight back in the magazine and racks the bolt in half the time:
never miss and you never reload, and you can fire as fast as you can find heads. A miss costs the round
and the full bolt. (WEAPONS tab: refund on/off, bolt time after a kill.)

THE REST OF THE ARSENAL
MINIGUN a 300-round belt. Hold to spin up (~0.3 s), then ~30 rounds a second that punch through a man into
        the next (SHREDDED). 4 kills in one burst = SHREDDER, 8 = MEAT GRINDER. Right click tightens it.
RPG     one rocket, then a reload. Proximity fuse; everyone within ~7 m goes (BLASTED, DIRECT HIT, MULTI
        BLAST xN), anyone a bit further catches fire. Too close and it throws you: land clean for ROCKET JUMP.
FLAMER  hold it down. Anyone in the stream catches; a burning man flails, sets his neighbours alight and then
        goes up charred (TORCHED). Melts snowballs and snowmen. It heats up: run it dry and it OVERHEATs.
SAW     click to lunge at the nearest man ahead, hold to rev it: anyone in front of the bar gets SAWN IN HALF
        (aim high for DECAPITATED), blood all over the lens. Kills close together are DOUBLE CARVE / MASSACRE.
        It shreds snowballs and cuts trees down too.

SPECIAL KILLS
The hard stuff gets its own banner, a beat of slow-mo, a sting in the music, a health top-up and a full
refill of the gun in your hands: AIRSHOT (rocket direct hit on a man in the air), SKY TO SKY AIRSHOT (and
you're in the air too), AIR STRIKE (rocket direct hit fired while you're airborne), DOGFIGHT (rifle, both of you airborne), SKY CARVER / SKY DECAPITATION (chainsaw,
both airborne), COLLATERAL / MEGA COLLATERAL (one bullet, several men), MULTI BLAST, SHREDDER, MEAT GRINDER.

SCORING
Everything you do adds points and +1 to the multiplier: kills (headshot, +AIR, +FLIP while flipping, +LONG
over 90 m, +CLOSE, +TUMBLE while crashing), COLLATERAL xN, CHAIN REACTION, SNOWBALL SNIPED, N IN A ROW (shots
that hit, unbroken), tricks (front/back flips, doubles, MUTE GRAB, BIG AIR), CLOSE CALL
(brushing past a tree fast), SNOWMAN, TIMBER!. Every point lands on your score the moment you earn it, so
the counter only ever goes up; the combo multiplier is a bonus on top that banks when its bar runs out (the
bar is frozen while you're in the air). A snowball hit or a wipeout loses only the multiplier bonus, and
dying banks whatever combo you had running.
Mix it up: doing the same move again within 10 s buys less combo time each time (half, then a quarter...)
and after a couple of repeats stops raising the multiplier. Its message goes greyer each time.
Every scoring move also kicks you downhill a bit faster (RUSH: FOV punch, speed lines), so playing well
means going faster. Jump is buffered and has a little coyote time, so a press just early or just late
off a lip still fires.
Land upright or you wipe out. Coming down while drifting sideways is fine, and the view and crosshair stay
exactly where you were looking.
SPEED PAYS: every point is worth more the faster you're going when you earn it - x1 at 100 km/h rising to
x2 at 190 km/h (the slope alone won't get you there; the speed boosts from scoring do) (POINTS xN shows above the speedo). SCORING tab has the numbers.
Health comes back after a few quiet seconds; kills give a little back. Best score is kept in skiibal.cfg, and a record
counts however the run ends: wiped out, restarted, quit to the title or the window closed.

BUILD NOTES
build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds skiibal.exe and copies it
to skiibal_prebuilt.exe. If the Vulkan SDK's glslc is installed, shaders\ are compiled into src\spv\*.inc
(SPIR-V embedded in the exe); otherwise the committed .inc files are used. jungle.h / leads.h / base.h come
from ..\hangtown once and live in src\ after that. If a file named shots.req exists, build.bat also runs
skiibal.exe --shots: an autopiloted run (god mode) that saves screenshots into shots\ and logs to skiibal.log.
A file named feel.req makes it run skiibal.exe --feel instead (or as well): the autopilot rides six mountains without a
window and feel.log says how they ride (speed, air, hops, crashes per zone, gates made and missed, grinds), anywhere the autopilot got stuck,
whether anything solid stands in a gate or on a rail, that stomp and jump still work, and that A / D in the air move you without
turning you or adding speed.
A file named anim.req runs skiibal.exe --anim: only the poses (you drifting, grabbing, reloading; them carving, throwing,
in the air; the bosses), a picture of each as shots\anim_*.png.
A file named fov.req runs skiibal.exe --anim --fov: every gun, hand and leg pose at six fields of view from 50 to 165, and every
animation as a strip of twelve frames, as shots\fov_*.png. The log says "bad" if the cut end of a sleeve ever shows.
A file named sky.req runs skiibal.exe --sky: only the pictures of each time of day (under a minute).
A file named rare.req checks the rare enemies and the events: --feel --rare (a report in feel.log of how hard each one is on an
autopilot), then --anim --rare and --sky --rare (pictures of them posed and in action).
A file named foe.req checks the big cast: --feel --foe (each of them against an autopilot, then a long run on every mountain; this one
takes a good while), then --anim --foe (portraits) and --sky --foe (each at work). "pics" in the file: only pictures, "report": only
the report.
A file named haz.req checks the mountains: --feel --haz (bridges, lakes, trains, caves, rivals, recoil and gear in numbers, in
feel.log), then --sky --haz (pictures of them all).
A file named menu.req checks the menus: --feel --menu (the ski pass's sums, an old save, every menu worked with made-up keys and
clicks), then --sky --haz --menu (a picture of each).
A file named war.req runs --feel --war: three made-up players of different skill fight for 24 minutes on each difficulty, and
feel.log says how many were near them with and without a boss up, how much they got hurt and when they died (a few minutes).
UniverseBox's headers are in universebox_src\ (copied from ..\spak once).

SOURCE
tune.h    every tweakable number (registered sliders, saved to skiibal_tune.cfg)
world.h   the height function, run, kickers, trees/rocks/snowmen/cabins/lift placement (hashed cells)
game.h    skiing and tricks, enemies, snowballs, the rifle, gore, scoring, the perks bosses drop
progress.h  the ski pass: xp, levels, what opens when, goals, medals;  menu.h  every screen that isn't the run
rare.h / rareai.h / models_rare.h the snowmobile, helicopter, piste basher, leopard and wolves: shape, brains, looks
shout.h      the queue of messages behind that one spot. Every picture run also checks each frame for text on top of
             text and logs it as "text: bad"
weak.h       the weak spots: where they are, and the cards that explain them
foes.h / foerig.h / foeai.h / foeboss.h / foespawn.h  the big cast: who they are, shapes, brains, bosses, who comes when
models_foe.h / models_foe2.h  what they look like;  foetest.h  their self-test
events.h / drawevents.h  avalanche, wildfire, meteors, whiteout, earthquake, wrecks
mountains.h  the seven mountains and where their gorges, lakes, railways, caves and the glacier's chambers go;  hazards.h / drawhaz.h  what those do, looks
cave.h / drawcave.h  the ice caves: icicles, wall rides;  the shell, pillars, crystals and their light
lava.h / drawlava.h  bombs, pits and streams of lava, in the open and in the lava caves (the volcano itself is in sky.frag)
rival.h   the rival skiers and the contest;  gear.h  every piece of gear and what it changes
daynight.h  the clock, sun, moon, light colours and lamps;  skybake.cpp  the sky from UniverseBox
ranges.cpp  the mountains on the horizon: raised, eroded and surveyed into a panorama that sky.frag lights
shaders\  sky.frag (sky, clouds, northern lights), world.* (light on everything), bloom.frag (glow, sunbeams)
draw.h    terrain grid (cached), forest, decor, gibs, blood
anim.h    how everyone moves: springs pushed about by what's really happening, no keyframes; bullets hit the pose that's drawn
models.h  everyone on the mountain, your legs and skis, your hands and the guns
audio.h   synthesised sound effects + mixer;  jungle.h / leads.h  the music
engine.h  window, input, Vulkan renderer;  main.cpp  loop, HUD, screens, autopilot
