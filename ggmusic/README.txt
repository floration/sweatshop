GGMUSIC
=======
A music maker meant for vibes, not knobs. The idea comes from Bryce 3D: big sculpted controls you push around by
feel, a trackball for the mood, a sun you drag across the sky. There's no piano roll and no mixer.

Run ggmusic_prebuilt.exe. Press SPACE to play.

HOW IT WORKS
  Seeds (top bar)    Click one to plant a ring for that instrument: KICK, CLAP, HAT, BASS, KEYS, BELL, PAD, PLUCK,
                     VOX (a breathy choir, "oo" when dark and "ah" when bright) and SHAKER.
                     Each new ring starts with a pattern already on it. Up to six rings.
  The rings          The loop is one bar of 16 steps going clockwise from the top. The glowing sweep is the playhead.
                     Click an empty spot to drop a bead. Keep holding and sweep round the ring to drop a trail.
                     Click a bead to lift it off. Right-drag erases.
                     Hold Shift and drag round a ring to spin its whole pattern.
                     Drag a bead up or down (or scroll on it) to bend it: higher note, or a harder drum hit.
                     Notes are steps up the current chord (root, third, fifth, seventh, octave...), so a bead
                     can't land on a wrong note. When the chord changes, every ring moves with it.
  Ring rows (left)   Click the orb to hush a ring (or press 1-6). ? dreams up a new pattern, X removes the ring.
                     LOUD is volume, GLOW goes from dark and round to bright and sharp, LOOSE lets the ring
                     wander (it skips the odd bead, slips notes to a neighbouring chord tone, plays a bit
                     early or late and softer or harder, like a person).
                     Click a row to put that ring "on the keys" for jamming.
  Ring length        The "16 STEPS" pill on each row. Click for another length (12, 8, 6, 15, 7, 5, 3), right-click to go
                     back. A ring that isn't 16 steps comes round at its own pace and drifts against the bar, so a 7 on
                     top of 16s gives you polyrhythms. Each ring gets its own sweep. Beads past the end are kept, so
                     lengthening the ring again brings them back.
  Paint              The little swatch next to a ring's name: like ggpaint's shader paints, it gives that ring's
                     beads (and its band member) a living surface: RAINBOW, FIRE, PLASMA, SPARKLE, CHROME,
                     DISCO or CANDY. Click for the next, right-click for the one before.
  Bomb (top bar)     Pick it up, click on the rings to drop it. The fuse fizzes, then KABOOM: beads near it are
                     blown off and some land a few steps away. One undo step. Right-click or Esc puts it back.
  Moments (A-D)     Bottom left of the rings. Four bead layouts for the same rings (verse, chorus, a break...).
                     Clicking an empty moment starts it as a copy of the one you're on. Right-click empties one.
                     CHAIN plays every moment that has beads in turn, one trip round the path each. While it plays the
                     screen follows along. Click another moment to edit it while the chain carries on (the one that's
                     playing glows), and click the glowing one to follow again.
  GROW               Next to CHAIN. While the song plays, one ring changes a little at the start of every bar: a bead
                     added, lifted, nudged a step or bent up or down. Leave it on and the song slowly grows by itself.
                     Every change is its own undo step.
  Jam (A to ;)       Bottom right. The keys A S D F G H J K L ; play the chosen ring, low to high, always in the
                     chord. Turn on CATCH and press play: what you jam lands on the ring as beads.
  Sky ball           Roll it. Sideways is GLOW (dim and muffled to lit and open), up and down is SPACE
                     (dry and close to echoey and far). The painted sky follows it.
  REC / MOVE         Under the sun. REC records the sky ball for one trip round the path (four bars) while you roll
                     it, and then MOVE plays it back every trip, so the mood rises and falls with the song (bounces
                     too). Grab the ball to take over again, and press MOVE to hand it back to the loop.
  Sun (KEY)          Drag the sun round the dial to change key. The sky's colour follows the key.
  Path               The chord progression, one chord per bar: DAWN, DRIFT, DUSK, NIGHT, BLOOM, HAZE, or MINE.
                     The hub in the middle shows the chord that's playing.
                     Click any of the four chords under the paths to change it (right-click or scroll goes back): the
                     path becomes MINE, starting from the one you were on. With MINE picked, the button next to it
                     sets its scale (SUNNY, MOODY, SOFT, FLOAT) and right-clicking it turns sevenths on or off.
  Pace / Swing       Tempo (60-160 BPM) and how far the off-beats lean back.
  Dust               Old tape and vinyl: wow and flutter, crackle, hiss and a warmer, driven edge.
  The hub            Shows the chord that's playing, with a halo drawn from the sound coming out.
  DREAM              New patterns on every ring.   CLEAR   Sweeps all the beads off. (Both: this moment only.)
  COPY / PASTE       The whole song as one line of text (GGM1:...). COPY puts it on the clipboard to send to a friend.
                     PASTE loads one (Ctrl+Z gets your old song back). Ctrl+C and Ctrl+V do the same.
  BOUNCE             Records to ggmusic_bounce_N.wav next to the exe, plus ggmusic_bounce_N.mid with one track per ring
                     (drums on channel 10), to carry on in a DAW: two trips round the path, or with CHAIN
                     on, one trip through every moment that has beads. Plus the reverb tail. While it records,
                     the show opens and a stomping press cuts your record while the band plays the song in
                     fast forward; then "PRESSED!", confetti and a ding, and back to the rings.

THE BAND
  Every ring has a googly-eyed band member who plays along: THUMPO the kick (squashes on every hit), FLAPS the
  clapping seal, TWEETIE the hi-hat bird, BEANZ the shaker, WORMSLEY the bass worm, FROGBERT on keys (jumps
  higher for higher notes), BELLA the bell flower, PUFF the pad cloud, SPINDLE the plucking spider and MOONIE
  who sings. They wear their ring's paint and their eyes follow your mouse.
  While you work, two of them dance in the top corners of the ring view (the one on the keys, and a guest
  who changes every bar). The hub has eyes too, and the sun gets a face that sings along.
  SHOW (or Tab) gives them the whole window: a stage with spotlights, a bouncing crowd, notes and sparks
  on every hit, confetti each time the path comes round. Tab or Esc goes back.

KEYS
  Space            play / stop
  Ctrl+Z / Ctrl+Y  undo / redo (Ctrl+Shift+Z also redoes)
  1-6              hush / wake a ring
  A S D F G H J K L ;  jam on the chosen ring (it's the home row, so it works the same on any keyboard layout)
  Ctrl+C / Ctrl+V  copy / paste a song code
  Shift + drag     spin a ring
  Tab              the show (Esc also leaves it, or puts a picked-up bomb back)
  F11              full screen

Your song is saved to ggmusic.sav next to the exe a couple of seconds after every change (and when you quit or Windows
shuts down), and loaded again next time. Saves from older versions still load.

BUILD
  build.bat finds Visual Studio (or the Build Tools) through vswhere, falling back to g++, and builds ggmusic.exe, then
  copies it to ggmusic_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into
  src\spv\. Otherwise the committed SPIR-V is used. Needs a GPU and driver with Vulkan 1.3.
  Plain C++17 with Win32, Vulkan (vulkan-1.dll loaded at runtime) and WASAPI for sound (about 20-30 ms from key to ear,
  falling back to waveOut if WASAPI won't open, and reopening on the new device if you unplug headphones). No libraries.
  Everything is drawn as signed-distance quads in one shader (shaders\ui.frag). Every sound is synthesised live in
  src\synth.h. The font is ggmusic's own hand-drawn "Tubeway" (src\font_tubeway.h).
