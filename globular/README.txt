GLOBULAR
an incremental in a petri dish

A backlit petri dish on a light table. You drip ink into it. Drops that touch
coalesce, and every merge pays gloss. Feed one drop until it reaches critical
mass and it blooms: it bursts into pearls and a spray of daughter droplets.
The rest is up to you.

  Gloss     earned by merges. Buys Apparatus (pipettes on the rim, pigment,
            heat, swirl, bigger critical mass...).
  Pearls    earned by blooms. Buy Catalysts (gilded drops, twin lens, a
            magnetic stirring rod, overflow, prism...).
  Essence   earned by distilling the dish once a run has made 10B gloss.
            Every point is +10% gloss forever, and Formulae bought with it
            unlock new reagents:
              quicksilver  never mixes with ink, shoulders drops aside and
                           sweeps them together; worth 8x
              luciferin    glows, and lights up the ink that swallows it
              acid         dissolves what it touches and pays for the whole
                           drop at once (never touches quicksilver)
              the core     a black hole in the middle of the dish. Feed it.
  Stars     earned by filling the core and gathering the cluster (3 per
            cluster, plus x5 gloss forever). Spend them in the STARS tab on
            the Constellation, which is never lost: Lodestar (more essence),
            Archive (keep apparatus when you distill), Starlit Ink, Comet,
            Deep Dish and Supernova. Every cluster makes the next core
            hungrier, so later clusters come round faster than you'd think.

REACTIONS

  Flashpoint  acid that touches something glowing (luciferin, or ink lit by
              it) detonates and dissolves everything soluble nearby at once
  Amalgam     quicksilver that brushes a gilded drop steals the gilding
  Etching     acid that touches a big quicksilver drop splits it into twins

TRIALS

After three distillations the DISTILL tab lists four trials. Entering one
distills your run as usual and starts the next run under a rule: Dry Hands
(no hand dripping), Still Water (no stirring at all), Shallow Dish (120 drops
max) or Lights Out (no motes). Earn 100x the gloss of the run you gave up,
then distill again to win a permanent reward. You can abandon a trial at any
time and the run carries on as normal.

Twin merges (two drops of the same size) pay double. Quick merges in a row
build a chain multiplier. Motes drift through now and then: click one for a
frenzy, a downpour, a windfall, pearl rain or an early bloom. There are 21
hidden observations to find in the NOTES tab, each worth +3% gloss.

The game saves to globular.sav next to the exe (every 20 seconds and on exit).
While it is closed (or the PC is asleep with it open) the dish keeps working at
a reduced rate, for up to 12 hours.


CONTROLS

  Left mouse (hold)       drip ink into the dish
  Right mouse (drag)      stir: push the liquid around
  Left click a mote       catch it
  Click a card            buy it; Shift-click buys as many as you can afford;
                          hold the button to keep buying
  Mouse wheel             scroll the panel lists
  1 2 3 4 5               Apparatus / Catalysts / Distill / Notes / Stars tabs
  M                       mute
  F11 or Alt+Enter        fullscreen (Esc leaves fullscreen)

The pointer is held inside the window while it is over the dish. Move it off
the dish, or alt-tab, and it is free again.

Distilling, entering or abandoning a trial and erasing the save all ask you
to click twice.


BUILDING

Run build.bat. It uses Visual Studio or its Build Tools (found with vswhere),
or g++ if that is all there is, and writes globular.exe plus a copy called
globular_prebuilt.exe. If the Vulkan SDK is installed, the GLSL shaders in
shaders/ are recompiled into src/spv/; otherwise the committed SPIR-V is used.

Needs Windows and a GPU with Vulkan 1.3. No libraries: vulkan-1.dll is loaded
at run time, the headers are vendored in vkheaders/, the window, input and
sound are plain Win32 (waveOut). Text uses the Bahnschrift font that ships
with Windows 10 and 11.

  src/sim.h       the whole game: physics, economy, save/load (no Windows)
  src/view.h      UI, effects, sound cues, the panel and the finale
  src/vk.h        Vulkan renderer (metaball field pass, shape pass, dish shader)
  src/audio.h     the synthesizer: bubble plips, bells, reverb, ambient pad
  src/simtest.cpp headless balance test: a bot plays the real game logic
                  (args: hours, clusters to gather, 1 to play the trials, seed)
  shaders/post.frag   the dish: Beer-Lambert absorption, refraction, caustics,
                      mirror metal, lensing around the core

Development extras: create an empty file obj\do_sim before running build.bat
to build and run the balance test, or obj\do_shots to have the game write a
set of screenshots to obj\shots (globular.exe --shots <dir>). That run also
checks the pointer lock (capture.txt) without touching the real mouse.
