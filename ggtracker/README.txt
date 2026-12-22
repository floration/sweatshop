GGTRACKER
=========
A music tracker where every instrument is a clock on a big map.

Run ggtracker_prebuilt.exe and press PLAY. It opens with a small song already on the map.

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

CHROMATIC AND ONE-SHOT (the CIRCLE tab)
  Chromatic circles have a ring for every pitch, low in the middle and high at the rim. One-shot circles have a single ring
  of hits. Synths start chromatic and drums one-shot, but any instrument can be either.
  KEY and scale at the top choose which rings there are. Turn SNAP off to get all twelve notes.

SETTINGS (right side)
  NODE      Loudness, chance, repeats, pan, length or tuning, chord buttons, and four effects for that node alone
  CIRCLE    Name, sound, level, pan, glide, mute, solo, mono, octave, eight sound knobs, four effects on the circle
  MASTER    Four effects on everything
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
  synthesised in src\voice.h. The font is Determination. If obj\autotest exists, build.bat also runs
  ggtracker.exe --selftest, which drives the interface offscreen and writes screenshots and a log to test_results\.
