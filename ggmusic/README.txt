GGMUSIC
=======
A paint program where the picture is the song. Paint something, press SPACE, and hear it.

Run ggmusic_prebuilt.exe.

HOW A PICTURE PLAYS
  Left to right      Time. A page is four bars of 16 steps. The red line is where it's playing.
  Bottom to top      Low notes to high notes. Every row is a note of the current chord, so nothing you paint can clash.
  Color              The instrument: Kick, Clap, Hat, Bass, Keys, Bell, Pad, Pluck, Vox, Shaker.
  Pattern            The rhythm. With a pattern picked, every tool only paints where the pattern has ink: on the beat,
                     off the beat, gallop, rising and falling arpeggios, stabs, zigzag, freckles, dashes, tumble...
  Shader paint       The effect. Rainbow strums chords, Fire distorts, Plasma wobbles, Sparkle twinkles up above,
                     Chrome rings like metal, Disco chops, Candy boings into the note.
  A line of Bass, Keys, Pad or Vox is one long note. The others strike again in every square.

TOOLS (left button paints the front color, right button the back one, which starts as "nothing", so it erases)
  Select             Drag a box, drag inside it to move the notes. Ctrl copies, Del wipes.
  Pick, Eraser, Fill, Pencil, Brush, Spray, Line   What you'd expect. Fill pours the pattern too.
  Hand               Slides the whole page around. It wraps.
  Stamp              A beat, a bass line, chords, an arpeggio, a tune, a heart, a smiley, a star. New every time.
  Possessed marker   Hold it down and something else writes the tune.
  Tree               Click, and a melody grows branches.
  Bouncy ball        Drops from where you click and bounces off to the right, leaving notes.
  Bomb               Light it, stand back.
  Drain              Hold it over notes and they drip down the scale.

AROUND THE CANVAS
  Chord bar (top)    The chords. Click to play from there.
  Menu               New, Undo, Redo, Flip H (plays backwards), Flip V (upside-down tune), Repeat bar 1, Dream...
                     The flips only touch the selection if there is one.
  Left               Play, Record, the Mood (chord progression), the Key, Dream a page, The show, Save WAV.
  Right              Each color's eye (hush or wake it), loudness and brightness. Four Pages: clicking an empty one
                     starts it as a copy, right-click empties one. Chain plays every page in turn. Then Speed, Swing,
                     Loose (played by a person), Bright, Echo, Dust (old tape) and Volume.
  Save WAV           Writes ggmusic_bounce_N.wav next to the exe: the page twice, or every page with Chain on.

THE BAND
  Every color on the page has a googly-eyed band member under the canvas who plays along, wearing its shader paint.
  The show gives them the whole window, and pressing a WAV is a show of its own.

KEYS
  Space                play / stop
  1-9, 0               pick a color
  X                    swap front and back colors
  [ ] or the wheel     tool size (the wheel also moves sliders)
  A S D F G H J K L ;  jam in the current color. With Record on and the song playing, it gets painted in.
  Ctrl+Z / Ctrl+Y      undo / redo
  Ctrl+A / Del         select everything / wipe the selection
  Tab                  the show (Esc leaves it)
  F11                  full screen

The song is saved to ggmusic.sav next to the exe when you quit. Songs from the older ring version are painted onto the
canvas when they load.

BUILD
  build.bat finds Visual Studio (or the Build Tools) through vswhere, falling back to g++, and builds ggmusic.exe, then
  copies it to ggmusic_prebuilt.exe. If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into
  src\spv\. Otherwise the committed SPIR-V is used. Needs a GPU and driver with Vulkan 1.3.
  Plain C++17 with Win32, Vulkan (vulkan-1.dll loaded at runtime) and waveOut. No libraries.
  Every sound is synthesised live in src\synth.h. The font is ggmusic's own hand-drawn "Tubeway" (src\font_tubeway.h).
  The tool icons are derived from ggpaint's. If obj\autotest exists, build.bat also runs ggmusic.exe --selftest, which
  drives the interface offscreen and writes screenshots and a log to test_results\.
