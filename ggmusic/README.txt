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
  Moments (A-D)      Bottom left of the rings. Four bead layouts for the same rings (verse, chorus, a break...).
                     Clicking an empty moment starts it as a copy of the one you're on. Right-click empties one.
                     CHAIN plays every moment that has beads in turn, one trip round the path each.
  Jam (A to ;)       Bottom right. The keys A S D F G H J K L ; play the chosen ring, low to high, always in the
                     chord. Turn on CATCH and press play: what you jam lands on the ring as beads.
  Sky ball           Roll it. Sideways is GLOW (dim and muffled to lit and open), up and down is SPACE
                     (dry and close to echoey and far). The painted sky follows it.
  Sun (KEY)          Drag the sun round the dial to change key. The sky's colour follows the key.
  Path               The chord progression, one chord per bar: DAWN, DRIFT, DUSK, NIGHT, BLOOM, HAZE.
                     The hub in the middle shows the chord that's playing.
  Pace / Swing       Tempo (60-160 BPM) and how far the off-beats lean back.
  Dust               Old tape and vinyl: wow and flutter, crackle, hiss and a warmer, driven edge.
  The hub            Shows the chord that's playing, with a halo drawn from the sound coming out.
  DREAM              New patterns on every ring.   CLEAR   Sweeps all the beads off. (Both: this moment only.)
  BOUNCE             Records to ggmusic_bounce_N.wav next to the exe: two trips round the path, or with CHAIN
                     on, one trip through every moment that has beads. Plus the reverb tail.

KEYS
  Space            play / stop
  Ctrl+Z / Ctrl+Y  undo / redo (Ctrl+Shift+Z also redoes)
  1-6              hush / wake a ring
  A S D F G H J K L ;  jam on the chosen ring
  Shift + drag     spin a ring
  F11              full screen

Your song is saved to ggmusic.sav next to the exe when you quit, and loaded again next time.

BUILD
  build.bat finds Visual Studio (or the Build Tools) through vswhere, falling back to g++, and builds ggmusic.exe, then
  copies it to ggmusic_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into
  src\spv\. Otherwise the committed SPIR-V is used. Needs a GPU and driver with Vulkan 1.3.
  Plain C++17 with Win32, Vulkan (vulkan-1.dll loaded at runtime) and waveOut. No libraries.
  Everything is drawn as signed-distance quads in one shader (shaders\ui.frag). Every sound is synthesised live in
  src\synth.h. The font is ggmusic's own hand-drawn "Tubeway" (src\font_tubeway.h).
