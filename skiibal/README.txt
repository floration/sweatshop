SKIIBAL
Endless downhill on a procedural mountain. Skiers come out of the trees to chase you down and snowball you.
You brought a rifle, an AK, an RPG, a flamethrower and an axe. Arcade scoring: tricks, kills, headshots,
collaterals, streaks, combos.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Every sound is synthesised; the music is procedural jungle
(hangtown's jungle engine: a synthesised break chopped and re-cut live, sub, reese, stabs, a lead).

Run skiibal_prebuilt.exe, or build.bat to compile skiibal.exe.

KEYS
mouse        look / aim (your head turns on your body; carving turns your body)
left click   fire (hold for the AK and flamer)    right click  scope / aim down sights (rifle: wheel zooms)
1-5, wheel   pick a weapon (1 rifle, 2 AK, 3 RPG, 4 flamer, 5 axe)    Q  last weapon    R  reload
A D          carve left / right
W            tuck (faster; skates you along when slow)
S            brake / snowplough
space        jump
in the air:  A D spin (and drift your line a little sideways), W front flip, S back flip, shift grab
esc          pause (R restart, Q quit to title)
[ ]          mouse speed    M  music on/off    F11 / alt+enter  fullscreen

THE MOUNTAIN
It never ends and is never the same twice. A groomed run winds down a valley in big sweeping bends with
tighter S-bends laid over them; the forest thickens and
the walls climb either side. Kickers (orange poles, blue lip line) are built on the run; mogul fields,
rollers, rocks, snowmen, slalom flags, cabins and a chairlift with moving chairs are scattered along it.
Rocks, lift towers and cabins wipe you out if you hit them. Snowmen just explode. Trees can come down: hit
one fast and you smash straight through it (it topples, you lose a big chunk of speed and a little health,
no wipeout, combo kept); a rifle round fells one, an AK takes about six, two axe chops, and an RPG flattens
everything round the blast (TIMBERRR). A falling tree crushes anyone it lands on (FLATTENED).

THEM
Skiers (bright jackets), snowboarders (green, fast) and big lobbers (purple, throw three at a time) spawn
inside the forest, ski out onto the run and pace you, flanking, ahead and behind, winding up and throwing
snowballs that lead your line. A yellow ! marks a man winding up; arrows at the edge of the screen point at
the ones you can't see, and a ring/arrow warns of a snowball about to hit you. More of them, throwing more
often and more accurately, the further down you get. They can also wrap themselves round a tree.

THE RIFLE
One shot, one man, into a mass of blood and bones (skull, spine, ribs, femurs, meat, jacket, skis). The
bullet goes straight through people, so line them up. A man exploding next to another sets him off too.
You can shoot snowballs out of the air. Tree trunks stop bullets; needles don't.

THE REST OF THE ARSENAL
AK-47   30 rounds, full auto, climbs as you hold it. No penetration; a body shot doesn't always drop a man
        (a lobber takes three), a headshot does. Right click to aim down the sights and tighten the spread.
RPG     one rocket, then a reload. Proximity fuse; everyone within ~7 m goes (BLASTED, DIRECT HIT, MULTI
        BLAST xN), anyone a bit further catches fire. Too close and it throws you: land clean for ROCKET JUMP.
FLAMER  hold it down. Anyone in the stream catches; a burning man flails, sets his neighbours alight and then
        goes up charred (TORCHED). Melts snowballs and snowmen. It heats up: run it dry and it OVERHEATs.
AXE     swing at anyone within reach; a man in front of you within ~13 m pulls you into a lunge. CHOPPED,
        DECAPITATED, CLEAVE xN for several in one swing, and you can bat snowballs back (BATTED).

SCORING
Everything you do adds points and +1 to the multiplier: kills (headshot, +AIR, +SPIN while rotating, +LONG
over 90 m, +CLOSE, +TUMBLE while crashing), COLLATERAL xN, CHAIN REACTION, SNOWBALL SNIPED, N IN A ROW (shots
that hit, unbroken), tricks (180s..., front/back flips, doubles, MUTE GRAB, BIG AIR, SWITCH), CLOSE CALL
(brushing past a tree fast), SNOWMAN, TIMBER!. The combo banks (points x multiplier) when its bar runs out;
the bar is frozen while you're in the air. A snowball hit or a wipeout drops the combo unbanked.
Every scoring move also kicks you downhill a bit faster (RUSH: FOV punch, speed lines), so playing well
means going faster. Jump is buffered and has a little coyote time, so a press just early or just late
off a lip still fires.
Land with your skis along your direction of travel (forwards or switch) and upright, or you wipe out.
Health comes back after a few quiet seconds; kills give a little back. Best score is kept in skiibal.cfg.

BUILD NOTES
build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds skiibal.exe and copies it
to skiibal_prebuilt.exe. If the Vulkan SDK's glslc is installed, shaders\ are compiled into src\spv\*.inc
(SPIR-V embedded in the exe); otherwise the committed .inc files are used. jungle.h / leads.h / base.h come
from ..\hangtown once and live in src\ after that. If a file named shots.req exists, build.bat also runs
skiibal.exe --shots: an autopiloted run (god mode) that saves screenshots into shots\ and logs to skiibal.log.

SOURCE
world.h   the height function, run, kickers, trees/rocks/snowmen/cabins/lift placement (hashed cells)
game.h    skiing and tricks, enemies, snowballs, the rifle, gore, scoring
draw.h    terrain grid (cached), forest, decor, people, gibs, blood, viewmodel
audio.h   synthesised sound effects + mixer;  jungle.h / leads.h  the music
engine.h  window, input, Vulkan renderer;  main.cpp  loop, HUD, screens, autopilot
