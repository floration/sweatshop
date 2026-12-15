SKIIBAL
Endless downhill on a procedural mountain. Skiers come out of the trees to chase you down and snowball you.
You brought a rifle, a minigun, an RPG, a flamethrower and a chainsaw. Arcade scoring: tricks, kills, headshots,
collaterals, streaks, combos.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Every sound is synthesised; the music is procedural jungle
(hangtown's jungle engine: a synthesised break chopped and re-cut live, sub, reese, stabs, a lead).

Run skiibal_prebuilt.exe, or build.bat to compile skiibal.exe.

KEYS
mouse        look / aim (your head turns on your body; carving turns your body)
left click   fire (hold for minigun/flamer/saw)    right click  scope / aim down sights (rifle: wheel zooms)
1-5, wheel   pick a weapon (1 rifle, 2 minigun, 3 RPG, 4 flamer, 5 saw)    Q  last weapon    R  reload
A D          carve left / right
S            brake / snowplough (there's no tuck: speed comes from the slope and the scoring boosts;
             you skate along on your own if you nearly stop)
space        jump: tap for a hop, hold and let go for a full jump (charges in 0.3 s)
in the air:  A D spin (and bend your line a little, to steer a landing), W front flip, S back flip, shift grab
             space STOMP: drive straight down, squared up for a clean landing that never hurts, and the
             landing blast flattens anyone close (STOMPED, two or more is a special). Needs 2.5 m of
             air under you, and 2.5 s between stomps
AIR          a ring on the snow shows where you'll land: cyan clean, orange it'll hurt, red with an X there's
             a tree / rock / cabin there. Gravity gets heavier the faster you go (x1.8 from 80 to 180 km/h),
             so a jump at speed doesn't sail for ever. Every shot in the air pushes you the other way: the
             minigun is a thruster, the RPG a kick, the flamer a steady shove, the rifle a nudge. SKIING tab
             has all of it.
on a rail:   A D lean against the wobble (keep the balance bar in the middle), space pops you off
title:       A D difficulty, W S which mountain (ENDLESS or today's DAILY)
esc          pause (R restart, Q quit to title)
[ ]          mouse speed    M  music on/off    F11 / alt+enter  fullscreen
tab          SETTINGS (anywhere; pauses the run)

SETTINGS
TAB opens a slider for every number in the game, in tabs: SKIING (gravity, max speed, drag, grip, turn,
carve, skate, jump, spin, landing tolerances, tree smashing, boost, health), CAMERA (FOV, FOV widening,
shake, rumble, hitstop, speed lines, blur, flashes, vignette), WEAPONS (rounds, fire rate, reload, damage,
spread, climb, rocket speed, blast/fire/tree radius, fuse, self-push, flamer range/heat, burn time, axe
reach/lunge, tree damage), ENEMIES (count, spawn rate, health, speed, aim, throw rate, snowball damage),
GORE+FX (blood, chunks, per-weapon flesh chunk count/size, how much the hit direction aims the gore,
blood on the snow, launch force, chunk lifetime/limits, explosion size, smoke,
fire, snow spray, snowfall), MOUNTAIN (steepness, path bends size/length x3, run width, forest density,
valley walls, kickers, moguls, bumps, fog, draw distance - the mountain rebuilds when you let go), MUSIC
(volumes, and how much speed, score/combo and nearby enemies push the music), SCORING.
Drag a slider or use up/down + left/right (shift = fine), right click or backspace puts one back to its
default (the faint tick on each slider), Q/E or click to change tab, RESET TAB / RESET ALL. Changed values
show in gold and are saved to skiibal_tune.cfg (delete it to go back to stock).
A run played with any of the game's own numbers moved (SKIING, WEAPONS, ENEMIES, MOUNTAIN, SCORING) is a TUNED RUN: the
HUD says so and it doesn't go on the BEST list. The camera, gore, music, fog and draw distance don't count.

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

DAILY MOUNTAIN
W / S on the title switches between ENDLESS (a new mountain every run) and the DAILY MOUNTAIN: today's date is the seed,
so it's the same mountain for everyone today - the same bends, trees, kickers and rails, and the same first skiers out of
the same trees. It has its own BEST for each difficulty, which starts again at midnight.

THE MOUNTAIN
It never ends and is never the same twice. A groomed run winds down a valley in big sweeping bends with
tighter S-bends laid over them; the forest thickens and
the walls climb either side. Kickers (orange poles, blue lip line) are built on the run; mogul fields,
rollers, rocks, snowmen, slalom flags, cabins and a chairlift with moving chairs are scattered along it.
Rocks, lift towers and cabins wipe you out if you hit them, and stay solid while you tumble (no sliding
inside them). A wipeout is a short lurch onto your side, not a barrel roll: SKIING tab has sliders for
how far the view tumbles and how fast it rights itself after a landing. Snowmen just explode. Trees can come down: hit
one fast and you smash straight through it (it topples, you lose a big chunk of speed and a little health,
no wipeout, combo kept); a rifle round fells one, the minigun chews through one in a second, the chainsaw cuts one in about half a second, and an RPG flattens
everything round the blast (TIMBERRR). A falling tree crushes anyone it lands on (FLATTENED).
GRIND RAILS (yellow ramp, steel rail on posts) are built along the run every few hundred metres, following its line. Ride
straight up the ramp, or come down on the rail from a jump (any spin you were doing is scored; land on it upside down and
you slide off), and you grind: the rail pulls you downhill, sparks fly, and the combo bar is frozen while you're on it.
You wobble, and the longer you're on the more you wobble: lean back with A / D to keep the balance bar in the middle.
Off the end or popped off with space it's GRIND / LONG GRIND (points per metre); lose it and you drop off the side for
half (BAILED). Kills while grinding get +GRIND. MOUNTAIN tab: how many rails and how long; SKIING tab: friction, wobble.
The mountain changes every ~400 m, with the name popping up as you enter. New kinds open up as you get
further down (every 4 km: woods from the start, then the rockfield, the rollers, and the village at 12 km):
  OPEN SLOPES     the classic run.
  THE DEEP WOODS  trees crowd onto the run, and fallen logs lie across it - jump them (LOG HOP) or go round.
  ROCKFIELD       boulders everywhere, on the run too, and broken lumpy ground. Fewer trees.
  THE ROLLERS     big waves across the run that throw you, and nearly every kicker gets built.
  VILLAGE         cabins down both sides close to the run, and iron lamp posts along its edges (don't).

THE AVALANCHE
At 1.8 km, and every 2.6 km after that, the mountain lets go behind you (AVALANCHE!): a churning wall of powder right
across the valley that starts ~110 m back and comes down faster and faster. The HUD shows how far behind you it is and
how long until it runs out of steam. Keep ahead of it for 26 s and it's OUTRAN IT, a special (slow-mo, health, a refill).
Crash or slow down and it catches you: BURIED, a wipeout and a big hit. It swallows any skier it reaches (they're just
gone: no points, no ammo, and it doesn't start a fight) and shoves bosses along in front of it. It never starts during a
boss fight. ENEMIES tab: how often, how long, how fast, the damage (0 km = off).

THEM
Skiers (bright jackets), snowboarders (green, fast) and big lobbers (purple, throw three at a time) spawn
inside the forest, ski out onto the run and pace you, flanking, ahead and behind, winding up and throwing
snowballs that lead your line. A yellow ! marks a man winding up; arrows at the edge of the screen point at
the ones you can't see, and a ring/arrow warns of a snowball about to hit you. More of them, throwing more
often and more accurately, the further down you get. They can also wrap themselves round a tree.
They leave you alone until you attack: nobody throws anything until you fire (the HUD says PEACEFUL, and
the markers are blue). Once it's a FIGHT, go 30 s without one and they calm down again.
A full run is paced over ~18 minutes (ENEMIES tab): the cast, how many there are, how often and how well
they throw all ramp up over it. Boarders turn up at ~1 min, rammers ~2, blockers ~4, snipers ~6, lobbers ~8;
the first of each new kind spawns the moment it unlocks.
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
           back. Their share grows from 0 at 10 min to just over a third of everything at 15 min.
           ELITE BOSSES (every boss after 10 min) have 1.4x health, gold spikes, and two new moves:
             the Yeti: GROUND POUND - he squats, leaps and slams down (a deep boom and JUMP!), sending a ring
               of snow rolling out across the slope. Be in the air when it reaches you, or press jump just
               as it does (JUMPED THE WAVE), or take a hit and a stumble. And an AVALANCHE: three boulders fanned across the run.
             the King: CALLS HIS GUARD - two armoured rammers arrive beside him. And ROYAL HAIL: a fast,
               wide sweep of fourteen snowballs.
           ENEMIES tab: when elites start, when they peak, their top share, elite boss health, shockwave damage.

PERKS
Every boss you kill drops a perk: the run stops and you pick one of three (1 2 3 or click). They last the run, most stack:
  THICK SKIN    +25% max health (x3)        QUICK HANDS   reloads and the bolt 20% faster (x3)
  DEEP POCKETS  +50% spare ammo, refilled (x2)   VAMPIRE  kills heal +5 more (x3)
  HANG TIME     combo bar 35% longer (x3)   BIG BANG      RPG blast 30% bigger (x2)
  IRON KNEES    landings hurt far less, land crookeder (x1)   ADRENALINE  +15% points (x3)
  COLD BLOODED  hits hurt 20% less (x3)     SECOND WIND   health comes back sooner and 50% faster (x2)
What you've got shows under the score. ENEMIES tab: switch them off.

DIFFICULTY (A / D or LEFT / RIGHT on the title screen; each has its own BEST)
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
Everything you do adds points and +1 to the multiplier: kills (headshot, +AIR, +SPIN while rotating, +LONG
over 90 m, +CLOSE, +TUMBLE while crashing), COLLATERAL xN, CHAIN REACTION, SNOWBALL SNIPED, N IN A ROW (shots
that hit, unbroken), tricks (180s..., front/back flips, doubles, MUTE GRAB, BIG AIR, SWITCH), CLOSE CALL
(brushing past a tree fast), SNOWMAN, TIMBER!. Every point lands on your score the moment you earn it, so
the counter only ever goes up; the combo multiplier is a bonus on top that banks when its bar runs out (the
bar is frozen while you're in the air). A snowball hit or a wipeout loses only the multiplier bonus, and
dying banks whatever combo you had running.
Mix it up: doing the same move again within 10 s buys less combo time each time (half, then a quarter...)
and after a couple of repeats stops raising the multiplier. The popup shows "again x2" in grey.
Every scoring move also kicks you downhill a bit faster (RUSH: FOV punch, speed lines), so playing well
means going faster. Jump is buffered and has a little coyote time, so a press just early or just late
off a lip still fires.
Land with your skis along your direction of travel and upright, or you wipe out. Forwards and backwards are
the same thing: land a 180 and you just ride on - the view and crosshair stay exactly where you were looking.
SPEED PAYS: every point is worth more the faster you're going when you earn it - x1 at 100 km/h rising to
x2 at 190 km/h (the slope alone won't get you there; the speed boosts from scoring do) (POINTS xN shows above the speedo). SCORING tab has the numbers.
Health comes back after a few quiet seconds; kills give a little back. Best score is kept in skiibal.cfg, and a record
counts however the run ends: wiped out, restarted, quit to the title or the window closed.

BUILD NOTES
build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds skiibal.exe and copies it
to skiibal_prebuilt.exe. If the Vulkan SDK's glslc is installed, shaders\ are compiled into src\spv\*.inc
(SPIR-V embedded in the exe); otherwise the committed .inc files are used. jungle.h / leads.h / base.h come
from ..\hangtown once and live in src\ after that. If a file named shots.req exists, build.bat also runs
skiibal.exe --shots: an autopiloted run (god mode) that saves screenshots into shots\ and logs to skiibal.log. It stages
a rail, an avalanche and a perk pick along the way so those get photographed too.

SOURCE
tune.h    every tweakable number (registered sliders, saved to skiibal_tune.cfg)
world.h   the height function, run, kickers, rails, trees/rocks/snowmen/cabins/lift placement (hashed cells)
game.h    skiing, grinding and tricks, enemies, snowballs, the weapons, gore, scoring, the avalanche, perks
draw.h    terrain grid (cached), forest, decor, people, gibs, blood, viewmodel
audio.h   synthesised sound effects + mixer;  jungle.h / leads.h  the music
engine.h  window, input, Vulkan renderer;  main.cpp  loop, HUD, screens, autopilot
