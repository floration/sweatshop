GGTRACKER
=========
A music tracker where every instrument is a clock on a big map.

Run ggtracker_prebuilt.exe. It opens with a blank map: drag a sound in from the left, click some nodes onto it, press PLAY.

HOW IT WORKS
  Circle     One instrument. A hand goes round it in time with the BPM and plays every node it passes.
  Node       A note or a hit on one of the circle's spokes.
  Pattern    What's on a circle. Every circle has 16, each with its own number of steps and its own speed.
  Sequence   Which pattern every circle plays, or whether it sits out.
  Track      Sequences one after another. That's the song.

THE MAP
  Drag empty space       look around (the right or middle button works too)
  Wheel                  zoom. Home fits everything on screen
  Drag from the left     put an instrument on the map. A click plays it, the + places it for you
  Middle of a circle     click to select, drag to move, right-click to mute
  Rim of a circle        drag to resize
  On the clock           click to add a node. On a one-shot circle keep dragging to paint more, on a chromatic one
                         drag round to make the note longer. Another pitch on the same spoke makes a chord (up to 6)
  On a node              drag to move it, Shift-drag up or down for loudness, right-click to erase

SOUNDS BY GENRE (left side)
  The tabs over the instruments are genres. TRAP is the first. Click a drawer to open it:
    808S (20)          short, boomy, mellow, distorted, crushed, spacey
    KICKS (20)         snappy, clicky, thumpy, crunchy
    SNARES (20)        mostly short and quick, plus three accents and three ghosts
    CLOSED HATS (20)   snappy, clicky, dry, splashy, gritty
    SNAPS (15)         finger snaps: dry, with rooms and echoes, quiet
    COWBELLS (20)      five 808 ones, then phonk, glass, wobbling, reversed, haunted and worse. They play tunes
    ANALOG BASSES (11) warm ladder basses, rubbery and squelchy ones, dark ones
    LEADS (11)         soft saws and sines, detuned, glowing, villainous
    SYNTHS + STABS (15)  chorus polys, drunk saws, shimmer, brass and funky stabs
    ELECTRIC PIANOS (10) Rhodes, Wurlitzer and FM kinds
    PIANOS (8)         felt, muted, dusty, reversed
    PADS + STRINGS (12)  warm, evolving, dark, chorused, and old string machines
    PLUCKS (11)        dreamy, muted, metallic, bubbly
    BELLS + MALLETS (12) glass, chapel, marimba, kalimba, music box, vibes
    GUITARS (7)        muted, chorused, nylon, harmonics
    VOICES (7)         airy choirs, a hum, monks, a hiccup
    TEXTURES (12)      drones, grains, stretched and organic things
    ARPS + CHORDS (13) these play more than the note you give them, see below
  The melodic ones behave like analog gear: every note is tuned and shaped a little differently, pitch drifts by a few cents
  (DRIFT), filters keep moving (MOTION) and loud notes round off softly.
  Each is a preset with twelve knobs and many bring effects and filters along, all of which can be changed or taken off.
  BASICS has the drums, keys, synths and noises from before.
  808s ring for as long as their DECAY says. A longer node holds them up longer, and a new note cuts off the last one.
  Turn GLIDE up for slides. LOWS MONO (on for every 808) keeps everything under 500 Hz in the middle, whatever the effects
  and the pan do. Above that they can be as wide as you like.

  ARP sounds run up and down for as long as the node lasts, CHORD sounds build a chord from the song's scale, REPLY sounds
  answer every note quietly. If a node has a chord of its own they use that. The button above the knobs switches it off.

MOODS AND ROLL A BEAT (TRAP tab)
  HYPE, MELODY, CHILL, GROOVE, ATMOS and BOUNCE narrow the list to the sounds that fit. Click the lit one to see everything.
  ROLL A BEAT puts eight sounds of the mood on the map with a four bar beat in your key and scale, as a new sequence next to
  what you have. It deals the sounds it has used least first, so it doesn't keep coming up with the same set. On a blank map
  it also sets the BPM. Ctrl+Z takes it back.

LP AND HP
  Nodes, circles, the master and every single effect have an LP and an HP slider, each with RES (resonance) and a curve:
    12 dB, 6 dB, 24 dB, 48 dB      plain slopes, gentle to brick wall
    LADDER, ACID, SCREAM           synth filters that saturate, squelch and howl
    SHELF, BUMP, TWIN, NOTCH, BAND turns down instead of off, a hill first, two peaks, a hole, a narrow band
    PHASE, VOWEL                   phaser notches, a talking mouth
    COMB +, COMB -, TEETH, METAL   combs that ring in tune, ring hollow, cut notches, or clang
    ALIAS, FOLD                    sample and hold, wavefolder
  LP all the way right is off, HP all the way left is off. The graph shows what the two do together.
  On a delay, reverb or chorus slot they only filter what the effect adds, so an HP there keeps the echoes out of the sub.

CHROMATIC AND ONE-SHOT (the CIRCLE tab)
  Chromatic circles have a ring for every pitch, low in the middle and high at the rim. One-shot circles have a single ring
  of hits. Synths start chromatic and drums one-shot, but any instrument can be either.
  KEY and scale at the top choose which rings there are. Turn SNAP off to get all twelve notes.

SETTINGS (right side)
  NODE      Loudness, chance, repeats, pan, length or tuning, chord buttons, and four effects for that node alone
  CIRCLE    Name, sound, level, pan, glide, mute, solo, mono, octave, the sound's knobs, LP and HP, four effects on the circle
  MASTER    LP and HP and four effects on everything
  When there's more than fits, drag the bar at the right edge or roll the wheel between the sliders.
  Drag a bar or roll the wheel over it. Right-click puts it back to normal, or takes an effect off.

BELOW THE MAP
  Sequences    Click one to see it. While looping, the next one takes over at the next bar. COPY makes a variation, but
               both use the same patterns: pick another pattern number before changing notes.
  Patterns     Numbers for the selected circle (a line underneath means there's something in it), then STEPS, the
               4/4 LOCK, SPIN, < > to rotate, and SPREAD, which spaces hits evenly. See below.
  Track        + ADD puts the current sequence on the end. Drag blocks to reorder, wheel for repeats, right-click to
               remove, click to play from there. LOOP goes round one sequence, SONG plays the track.

STEPS, SPIN AND POLYRHYTHMS
  The - and + in the middle of a circle change how many steps it has. So does STEPS under the map. It's set per pattern.
  4/4 LOCK keeps a circle to 2, 4, 8, 16 or 32 steps. Click it to unlock that circle and use anything from 1 to 32.
  SPIN says what a step is worth:
    1/16 steps (and 1/8, 1/4T...)  Every step lasts that long, so fewer steps make a shorter loop and a faster hand. 6 steps
                                   against a 16 step kick drift apart and meet again three bars later.
    fit 1 bar (and 1/2, 2, 4)      The trip always takes that long, and the steps are squeezed in. 6 steps in 1 bar
                                   against 4 kicks is a 6 over 4 polyrhythm.
  Everything follows the BPM. Taking steps away only hides their nodes (not in the "fit" modes): add the steps back and
  they return. While a sequence repeats the circles run on. They all start from the top when the next one comes in.

KEYS
  Space           play / stop               Enter          loop / song
  1-9              pick a sequence           M, S           mute / solo the selected circle
  Up / Down        move the selected note    Del            delete the selected node or circle
  Ctrl+Z / Y       undo / redo               Ctrl+D         duplicate the circle
  Ctrl+C / V       copy / paste a pattern    Ctrl+S / O / N save / open / new
  F11              full screen               Esc            select nothing

FILES
  Songs are .ggt text files. What you're working on is also kept in autosave.ggt next to the exe and comes back next time.
  WAV exports the whole track in SONG mode, or the current sequence in LOOP mode.

BUILD
  build.bat finds Visual Studio (or the Build Tools) through vswhere, falling back to g++, and builds ggtracker.exe, then
  copies it to ggtracker_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into
  src\spv\. Otherwise the committed SPIR-V is used. Needs a GPU and driver with Vulkan 1.3.
  Plain C++17 with Win32, Vulkan (vulkan-1.dll loaded at runtime) and WASAPI. No libraries, no samples: every sound is
  synthesized in src\voice.h and src\analog.h. The font is Determination. If obj\autotest exists, build.bat also runs
  ggtracker.exe --selftest, which drives the interface offscreen and writes screenshots and a log to test_results\.
