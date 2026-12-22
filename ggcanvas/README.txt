ggcanvas
========
A paint and canvas simulator for Windows. Every spot of the canvas (0.1 mm wide) holds real amounts of 16 pigments, water,
turpentine, oil, acrylic and gum, and those are what flow, mix, dry and get lit. There are no preset "watercolor effects".

Run ggcanvas_prebuilt.exe, or build it yourself. Needs a graphics card with Vulkan 1.3.

RESOLUTION
  The canvas is 4096 x 2304 cells (with the palette), 0.1 mm each, and a painting is saved as a PNG of up to 3072 x 2304.
  That takes 1.3 GB of graphics memory, plus 1 GB for each step of undo. Cards with less than 6 GB, and graphics built into the
  processor, get the coarse grid instead: 0.2 mm cells, a quarter of the memory and work. You can choose yourself:
    ggcanvas_prebuilt.exe --coarse     if a wet canvas stutters
    ggcanvas_prebuilt.exe --fine       to try the fine grid anyway
  Paintings open on either grid, and so do those saved by earlier versions, but opening an old one adds no detail to it.
  Paint behaves nearly the same on both. Thin paint runs somewhat further down a tilted canvas on the fine one.

CONTROLS
  Left drag              paint, on the canvas or on the glass palette (pen pressure works)
  Click a tube           clean brush, that paint
  Right- or Shift-click  add a part of that tube to the mix
  R                      dip again
  1 to 6                 oil, acrylic, watercolor, gouache, India ink, egg tempera
  Wheel                  zoom          Shift + wheel  brush size       Ctrl + wheel  pressure
  Middle or Space drag   move the view F              fit the canvas
  [ ]                    smaller, larger
  , .                    turn a flat brush by hand (switch off "Flat tools turn with stroke" first)
  W                      show what is still wet
  B                      show the brush, or just its outline
  Ctrl+Z / Ctrl+Y        undo, redo
  Ctrl+S / Ctrl+O        save, open. Saving also writes a PNG. A painting keeps its wetness.
  Ctrl+N                 new canvas: 8 surfaces
  Ctrl + / Ctrl -        interface size
  F1                     help
  Bottom bar: run time faster, or wait 10 minutes, a day or a week. Tilt the easel, move the lamp, change the kind of light.

WHAT IT SIMULATES
  Color      Pigments absorb and scatter in 8 bands of the spectrum (Kubelka-Munk). Yellow and blue make green because of
             what each absorbs. Phthalo swamps a mix, zinc white is more see-through than titanium, thin layers let the
             ground show. Two grays that match in daylight can part ways under a tungsten bulb.
  Binder     How strongly a pigment scatters depends on what surrounds it. Acrylic darkens as its milky binder clears,
             gouache dries lighter as air gets in between the grains.
  Flow       Thin-film flow with viscosity, a yield stress (tube oil holds a ridge, a wash runs), surface tension, gravity
             on a tilted easel, pinned edges, soaking and creeping through fibers. Water beads on oily paint.
  Drying     Watercolor gathers a dark rim. Heavy grains sink into the pits of the paper, fine staining ones do not.
             Dry watercolor and gouache lift again with water; acrylic, India ink and oil do not. Oil takes up oxygen for
             days, faster with umber than with black. A lean layer over a fat one cracks.
  Brushes    The brush holds paint in its tip and belly and swaps it with the canvas, so it runs out, picks up wet color and
             gets dirty. Stiffness, hair, size, pressure and load all count. A light dry brush only hits the high threads.
  Hairs      Round, flat, filbert, fan, rigger and mop are made of up to 1600 separate hairs. Pressing brings more of them
             down and bends them, friction makes the tips trail behind, and they swing round when the stroke turns. As the
             paint runs out they gather into tufts and the stroke splits. The brush on screen shows those same hairs.
  Strokes    The head changes shape as it moves: a curve throws weight on its outer side, speed draws it narrow, and it is
             never held perfectly level. A mouse has no pressure, so the arm is made up for it: the brush settles down,
             eases off when quick and lifts away at the end, a little past where you let go. A click is a short dab. The
             Pressure slider sets how hard on the whole. A pen uses its own pressure instead.
  Surfaces   Cotton duck, portrait linen, raw linen, chalk gesso panel, cold press, rough, hot press, xuan rice paper.

HOW FAR TO TRUST IT
  The pigment curves were fitted by hand to how each pigment is known to look, not measured from samples. Each hair
  bends by a simple rule, not a full elastic rod, hairs do not push each other aside, and a big brush has fewer of them than
  a real one. Paint sits in the brush as a whole, not on each hair. Knife, sponge and rag are still fixed shapes. Where beads and runs start is seeded at random spots. The
  drying times are typical ones for normal room air. Your picture is one size of grid, so detail under 0.1 mm is not there.

BUILDING
  build.bat needs Visual Studio Build Tools (or g++). With the Vulkan SDK installed it also recompiles the shaders in
  shaders\; otherwise it uses the compiled ones in src\spv. No other libraries.
  If obj\autotest exists, the build also runs the self-test in a hidden window: it paints known things and measures them
  (paint conserved, drying times, mixing, beading, dry brush and so on). Pictures and a log land in test_results\.

  "only 8 9" in that file runs just those groups. The word demo paints the mountain landscape in src\demo.h instead: a few
  thousand scripted strokes with the program's own brushes, saved as paintings\happy_little_trees_fine.ggcanvas.

  src\paint.h       pigments, paints, surfaces, tools, lamps: the numbers to play with
  src\app.h         strokes, time, undo, files          src\ui.h      interface
  src\hairs.h       the brush hairs                     shaders\hair.comp  hairs pressed on the surface
  src\render.h      Vulkan                             src\font.h    "Reed", the hand-made typeface
  shaders\flow.comp paint moving      shaders\dry.comp    drying, soaking, settling, cracking
  shaders\stroke.comp brush on canvas shaders\resolve.comp paint to color     shaders\view.frag lighting
