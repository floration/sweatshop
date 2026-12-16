DEVIL'S GULCH
=============
A Touhou-style vertical bullet hell set in the Wild West. A drifter takes
down the Devil's million-dollar bounty poster and rides out to break his
contract on the gulch: five stages, five duels, a general store between
them, two endings, and a midnight Extra stage for those who earn it.

Run shmup_prebuilt.exe (Windows 10/11, a Vulkan 1.3 GPU).


CONTROLS
--------
Default keys (two sets, both active at once):

                       arrows hand     WASD hand
  move                 arrow keys      W A S D
  shoot (hold)         Z               J
  dynamite (bomb)      X               K
  focus (hold)         Shift           L
                       (slow movement, tight shot, shows your hitbox)
  skip dialogue        Ctrl            Ctrl

  Esc                  pause (resume / restart / title), back in menus
  F11 or Alt+Enter     fullscreen
  - / +                volume

Every key can be changed in CONTROLS on the title menu. AUTO-FIRE there
makes you shoot all the time. Bindings are saved in shmup.cfg.

  Xbox pad: d-pad/stick move, A shoot, B/X dynamite, LB/RB focus, Y skip,
  Start pause.


THE TITLE MENU
--------------
START         the main game: pick a difficulty and a gun, read the story,
              ride all five stages with the store in between.
EXTRA         (locked) the Bone Flats at midnight, and the Pale Rider.
PRACTICE      play any stage you've reached on its own.
WANTED BOARD  replay any spell card you've met, on any difficulty you've
              unlocked. Shows captures / tries for each card.
MUSIC ROOM    every piece you've heard in the game.
VOLUME, CONTROLS, QUIT.

The ground only ever shows scenery (rock, rails, graves, lava, bones):
anything drawn as a sprite on the playfield is an enemy, a bullet or an
item.


DIFFICULTIES
------------
GREENHORN    slower, thinner bullets, 4 lives, half score
GUNSLINGER   the standard game, 3 lives
DESPERADO    faster and denser, 1.5x score
HELLBOUND    (locked) the Devil's own odds, 2 lives, 2x score


GUNS
----
PEACEMAKER    wide fan of six-gun shots; spurs that home in.
SCATTERGUN    (locked) a short-range hail of pellets, huge damage up close.
SHARPS RIFLE  (locked) a few heavy rounds that pierce through enemies.

Red P items raise POWER (1.00 to 4.00). Each full level widens your shot;
from 2.00 you get two spinning spurs beside you.


PICKUPS (during a stage)
------------------------
Big enemies, and every 26th small one, drop a glowing pickup:
  RAPID FIRE      fire 70% faster for 10 seconds
  SILVER BULLETS  shots hit 25% harder and pierce for 10 seconds
  SHERIFF BADGE   a shield that eats one bullet
  LASSO           pulls every item on screen to you for 5 seconds
  DEAD EYE        slows every bullet to a crawl for 7 seconds


MA CALLAHAN'S GENERAL STORE (between stages)
---------------------------------------------
Everything you shoot pays BOUNTY CASH (gold coins, enemies, captured spell
cards, boss kills, stage clears; more with no misses or no dynamite).
Spend it after each stage:
  SHERIFF'S STAR (life), DYNAMITE, HOLLOW POINTS (+10% damage, x3),
  OILED HAMMER (+12% fire rate, x3), SILVER SPURS (+30% spur damage, x2),
  HORSESHOE MAGNET (item pull range, x2), LUCKY COIN (+25% cash, x2),
  SNAKE OIL (longer deathbomb window, x2), TIN BADGE (a shield every stage),
  SARSAPARILLA (+1 power).


HOW IT PLAYS
------------
- Only the small dot in the middle of your cowboy is the hitbox.
- Grazing: let bullets brush past you for points.
- Fly above the line near the top of the screen to pull in every item.
- Dynamite clears the screen. Press it just after you get hit (deathbomb)
  to save the life.
- Beat a spell card without getting hit or using dynamite to capture its
  bonus (and $60+). Survive until the timer runs out to skip it.
- Red warning stripes: something is about to come through that lane
  (ghost trains across, lightning down, buffalo stampedes).
- Extra lives at 2M, 6M, 12M and 20M points. Continuing resets your
  score and loses you the true ending.


STAGES AND BOSSES
-----------------
1. Tumbleweed Trail      Calamity Kate
2. Bitterwell Ghost Town Padre Mortis
3. Silver Creek Mine     Dynamite Gus (miners, ore carts, bats)
4. Thunderhead Plains    Professor Crank (lightning coils, buffalo, wind)
5. Hellfire Mesa         El Diablo Rojo
EX. The Bone Flats       The Pale Rider (six phases)


UNLOCKS
-------
  Scattergun      reach Thunderhead Plains
  Sharps Rifle    beat the game on any difficulty
  Extra stage     beat the game on Gunslinger or harder with no continues
                  (that's also the true ending)
  Hellbound       beat the game on Desperado or Hellbound
Run "shmup_prebuilt.exe --unlock" to open everything.
Progress, records and the Wanted Board are kept in shmup.sav.


MUSIC
-----
Twelve pieces of western rock, composed and mixed in REAPER through the
claude bridge with the sampled instrument library (guitars, trumpet,
choir, organ, banjo, harmonica, theremin whistle, taiko...): the title
theme, a track for each stage, three duel themes, the store, the ending
and the Pale Rider. tools/music_lib.lua and tools/songs_*.lua are the
REAPER scripts that build them.

The renders are encoded to AAC by tools/bake.cpp (Windows Media
Foundation) into assets/music_*.dgm, linked into the exe as resources,
and decoded on a background thread at startup. Each file carries a
fingerprint of its loop point so the loop stays seamless after encoding.
Sound effects are synthesized at startup.

Text uses "Wanted", an original hand-drawn woodtype pixel font
(src/font_wanted.h).


BUILDING
--------
Run build.bat. It finds Visual Studio Build Tools with vswhere (falls back
to g++), compiles shaders with glslc if the Vulkan SDK is installed
(otherwise uses the committed src/spv/*.inc), bakes the music if the
REAPER renders exist on the bridge drive (otherwise uses the committed
assets/music_*.dgm), builds shmup.exe and copies it to shmup_prebuilt.exe.

No external libraries: raw C++17, Win32 window/input/waveOut audio, Media
Foundation for AAC decoding, Vulkan loaded from vulkan-1.dll at runtime
with vendored headers.

Self-test: "shmup.exe --shots" plays the menus, the whole main game with
the store, and the Extra stage with an invincible bot, and writes
screenshots to test_results\ (build.bat runs it when obj\autotest
exists).
