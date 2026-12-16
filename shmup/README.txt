DEVIL'S GULCH
=============
A Touhou-style vertical bullet hell set in the Wild West. Ride through three
stages, collect power and bounty, graze bullets for points, and duel each
stage's boss through their spell cards.

Run shmup_prebuilt.exe (Windows 10/11, a Vulkan 1.3 GPU).


CONTROLS
--------
Default keys (two sets, both active at once):

                       arrows hand     WASD hand
  move                 arrow keys      W A S D
  shoot (hold)         Z               J
  focus (hold)         Shift           Space
                       (slow movement, tight shot, shows your hitbox)
  dynamite (bomb)      X               K
  skip dialogue        Ctrl            L

  Esc                  pause (resume / restart stage / title)
  F11 or Alt+Enter     fullscreen
  - / +                volume

Every key can be changed in CONTROLS on the title menu: pick an action,
left/right picks key 1 or key 2, Enter then press the new key (Esc
cancels, Delete clears it). AUTO-FIRE there makes you shoot all the time
without holding anything. Bindings are saved in shmup.cfg.

  Xbox pad: d-pad/stick move, A shoot, B/X dynamite, LB/RB focus, Y skip,
  Start pause.

Title menu: START, STAGE SELECT (left/right picks a stage; you start with
extra power), VOLUME, CONTROLS, QUIT.

The ground only ever shows scenery (rock, ruts, rails, graves, lava):
anything drawn as a sprite on the playfield is an enemy, a bullet or an
item.


HOW IT PLAYS
------------
- Only the small dot in the middle of your cowboy is the hitbox.
- Grazing: let bullets brush past you for points (GRAZE counter).
- Red P items raise POWER (1.00 to MAX 4.00); big P is a full point.
  More power = more spurs (side guns) and a wider spread.
- Gold coins are BOUNTY. Fly above the line near the top of the screen
  to pull in every item on screen.
- Dynamite clears the screen and makes you briefly invincible. Press it
  just after you get hit (deathbomb) to save the life.
- Beat a spell card without getting hit or using dynamite to capture its
  bonus. Survive until the timer runs out to skip it.
- Extra lives at 2M, 6M, 12M and 20M points. Continues reset your score.


STAGES AND BOSSES
-----------------
1. Tumbleweed Trail   - Sharpshooter Kate
     SIX-SHOOTER "FAN THE HAMMER", LASSO "RODEO ROUND-UP"
2. Boot Hill          - Padre Mortis
     FUNERAL "COFFIN NAILS", GHOST TRAIN "MIDNIGHT EXPRESS"
3. Hellfire Mesa      - El Diablo Rojo
     BRAND "DEVIL'S BRANDING IRON", SHOWDOWN "HIGH NOON",
     HELLFIRE "STAMPEDE OF THE DAMNED"


MUSIC
-----
"Dust Devil" (stages, E minor, 150 bpm) and "High Noon" (bosses, A minor,
172 bpm): western rock with double-tracked chugging guitars, singing lead,
trumpet, choir, tubular bells, timpani, banjo, twang, theremin whistle and
harmonica. Composed and mixed in REAPER through the claude bridge using the
sampled instrument library, then baked into the exe as looping IMA ADPCM
(assets/music_*.cfm). Sessions: Shmup_Dust_Devil.rpp, Shmup_High_Noon.rpp.
Sound effects are synthesized at startup.

Text uses "Wanted", an original hand-drawn woodtype pixel font
(src/font_wanted.h).


BUILDING
--------
Run build.bat. It finds Visual Studio Build Tools with vswhere (falls back
to g++), compiles shaders with glslc if the Vulkan SDK is installed
(otherwise uses the committed src/spv/*.inc), turns assets/music_*.cfm
into src/music_*.inc, builds shmup.exe and copies it to shmup_prebuilt.exe.
If the REAPER renders exist on the bridge drive, the music is re-baked
from them first.

No external libraries: raw C++17, Win32 window/input/waveOut audio,
Vulkan loaded from vulkan-1.dll at runtime with vendored headers.

Settings are saved in shmup.cfg, the hi-score in shmup.sav.

Self-test: "shmup.exe --shots" plays all three stages with an invincible
bot and writes screenshots to test_results\ (build.bat runs it when
obj\autotest exists).
