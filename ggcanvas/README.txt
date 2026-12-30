ggcanvas
========
A paint and canvas simulator for Windows. Every spot of the canvas (0.5 to 0.01 mm wide) holds real amounts of 40 pigments, water,
turpentine, oil, acrylic and gum, and those are what flow, mix, dry and get lit. There are no preset "watercolor effects".

Run ggcanvas_prebuilt.exe, or build it yourself. Needs a graphics card with Vulkan 1.3.

PAINT AND SCULPT
  The program has two modes. The Paint and Sculpt buttons at the top left, or F2, go from one to the other. The canvas and the piece
  of clay or stone both stay as they are while you are in the other one. The first change to Sculpt takes a moment.
  Dropping a .ggsculpt file on the window goes to Sculpt, dropping a .ggcanvas file goes to Paint.
  Everything up to the SCULPTING section is about painting.

RESOLUTION
  The Resolution slider, bottom left, sets the size of one cell of the simulation: 0.5, 0.4, 0.3, 0.2, 0.15, 0.1, 0.075, 0.05,
  0.04, 0.03, 0.02, 0.015 or 0.01 mm. It is also on the New canvas page, which shows what each one takes.
  It starts at 0.1 mm, or at 0.2 mm on cards with less than 6 GB and graphics built into the processor.

  Zoomed in past the size of a cell, the view fills in what lies between the cells: it follows the edges of the paint, so they come
  out as smooth lines instead of stairs. That is only how it is drawn, the paint stays on its cells. Captured pictures can do the
  same at 2x, 4x and 8x.

CANVAS SIZE
  The New canvas page has six sizes: Half (154 x 115 mm), Normal (307 x 230), 1.5x, 2x (614 x 461), 3x and 4x (1229 x 922), each as
  landscape, square or portrait. A canvas can be about 32000 cells wide at most. So the normal size goes down to 0.01 mm,
  2x to about 0.02 mm and 4x to about 0.04 mm. Ask for more and you get the largest one that works.

MEMORY
  Only the parts of the canvas with paint on them take graphics memory; bare canvas costs next to nothing. One painted square
  centimeter takes about 2 MB at 0.1 mm, 8 MB at 0.05 mm and 200 MB at 0.01 mm, more with extra colors and special tools.
  When the card is full, the parts you have not touched for longest move to the computer's own memory. They come back when you
  paint there or zoom in on them, and make up for the drying they missed. That gives a short pause now and then, up to about a
  second on the finest grid. When that memory runs out too, the program says so and the stroke does not land.
  A marbling bath moves all at once, so it has to fit on the card as a whole.
  Graphics cards that cannot do this keep the whole canvas in memory, and get a smaller one at fine resolutions.

  The painting moves along when you change the resolution and the sheet keeps its size. When it would shrink, a new canvas is
  offered instead. Going coarser loses detail for good, and going finer adds none to what is already painted.
  Very fine cells also limit the brush: up to 49 mm wide at 0.05 mm, 16 mm at 0.02 mm, 8 mm at 0.01 mm. In return, brushes can be
  as thin as 0.3 mm at 0.05 mm and below.

  When more paint is wet than the card can handle in a frame, parts of the canvas take turns, each making up for the time it
  missed. Paint behaves much the same at every size, but how far thin paint runs down a tilted canvas differs.
  From the command line: ggcanvas_prebuilt.exe --res=0.05  (--coarse is 0.2, --fine is 0.1)
  --cap=2000 lets the painting use 2000 MB of graphics memory at most. --dense keeps the whole canvas in memory, as on older cards.
  Paintings open at any resolution, those from earlier versions too. This version's files do not open in older versions.

CONTROLS
  Left drag              paint, on the canvas or on the glass palette (pen pressure works)
  Click a tube           clean brush, that paint
  Right- or Shift-click  add a part of that tube to the mix
  R                      dip again
  1 to 6                 oil, acrylic, watercolor, gouache, India ink, egg tempera
  Wheel                  zoom          Shift + wheel  brush size       Ctrl + wheel  pressure
  Middle or Space drag   move the view F              fit the canvas
  [ ]                    smaller, larger
  Alt + wheel, or , .    turn the tool, also in the middle of a stroke. The Angle slider does the same, and every tool keeps its own.
                         With "Flat tools turn with stroke" on, the angle counts from square to the stroke: 90 paints with the edge.
                         Off, the tool holds that angle, as for calligraphy. Stamps and stencils turn too.
  Smooth slider          drags the brush behind your hand on a thread, which calms a shaky line. The more of it, the further the brush
                         trails. It catches up when you stop, and goes the rest of the way when you let go. Off to begin with.
                         Taps, stamps, tape and stencils always go right where you point.
  Alt + click            take a color from the canvas and see which tubes make it
  T                      lay the reference picture over the canvas, or take it off
  W                      show what is still wet
  B                      show the brush, or just its outline
  There is no undo, like in real life. Wipe wet paint with the Rag, scrape it off, or let it dry and paint over it. Save often.
  Ctrl+S / Ctrl+O        save, open. Saving also writes a PNG. A painting keeps its wetness.
                         Pictures always come out at full size, one pixel for each cell or more, never less.
  Ctrl+E                 the capture screen (see CAPTURE)
  L                      the scene: the room with its lights (see SCENE)
  Right-drag             lay the ruler (on the canvas). Strokes that start near its edge follow it. The Ruler box puts it away.
  Ctrl+N                 new canvas: 42 surfaces and the marbling bath, six sizes, three shapes
  Ctrl + / Ctrl -        interface size
  F1                     help
  F3                     the AI window (see AI)
  Bottom bar: run time faster, or wait 10 minutes, a day or a week. Tilt the easel, choose which
  way it is tipped, move the first lamp, change the kind of light (black light too).
  A pen's tilt and twist lean and turn the tool.

SCENE
  The Scene button (or L) opens a small 3D view of the studio beside the canvas. It stays open while you paint, and the canvas is lit
  by what stands in that room. Drag a light to move it, drag anywhere else to walk around, wheel to step closer. Up to four lights:
  Far                the same everywhere, like the sun or a window. Haze softens its shadows.
  Bulb, Softbox      fall off with the square of the distance. Larger ones have softer shadows and a broader shine.
  Spot               a cone. Drag the ring to point it.
  Each has its power, warmth in Kelvin, color gel, side and height. The lamp sliders of the bottom bar move the first light.
  Eyes adapt         more light than usual does not burn the picture out. Turn it off and it does.
  Reset brings back the usual lamp. The lights are saved with the painting.

FRAME
  A canvas is cloth pulled over four wooden bars, so its edges are never quite straight. The Frame button opens the settings; five
  presets (Shop bought, Gallery wrap, By hand, Old and loose, Perfect) and "Another one" (other wood, another hand) set them all.
  Tension            tight cloth lies flat and bows the bars inward. Slack cloth buckles into wrinkles and gives under the brush.
  Cloth stiffness    limp cloth wrinkles finely, stiff cloth in a few broad waves. Shows when the cloth is slack.
  Corner folds       how thick the cloth bunches up at the corners, and how strong the creases running in from them are
  Staples apart      the edge is pulled out at each staple and slips in between
  Depth, Bar stiffness, Crooked wood, Edge rounding       the bars themselves
  Painted sides      the picture goes on around the edge, mirrored. Side staples shows them in the sides instead of on the back.
  Boards only bend and sheets of paper only curl; both have slightly uneven edges. "Show how it is held" off gives the flat, perfect
  rectangle. All of it takes the light of the scene and is saved with the painting. The paint itself never moves on the cloth.
  The capture screen has the same settings under Frame. "Wall around it" steps back until the edges are in the picture, and with a lens
  the camera can be turned to see the sides, folds and staples. A flat scan without wall keeps every cell in its place, straight edges
  included, but shows the light on folds and edges. For a picture of nothing but paint, turn "Show how it is held" off.

CAPTURE
  The Capture button (or Ctrl+E) stops time and opens a screen for taking the picture. It starts with the canvas just as you see it, so
  Capture right away saves exactly that. Nothing done here touches the paint. Back to painting (or Esc) lets time go on.
  Lens               Flat scan is no lens at all. The others are cameras: 50 mm, 24 mm wide, 85 mm, Macro, Vintage, Toy camera, Phone,
                     Pinhole. Set focal length, aperture, bent lines, color fringes, soft and dark corners, and turn the camera to the
                     side or up. Click the picture to choose what is in focus. "Closer" takes in less; drag to choose the part.
  Look               six presets, then exposure, warmth, tint, contrast, saturation, faded blacks, sharpness and its width, local
                     contrast, smoothing, glow, film grain
  Curves             for all colors, or red, green and blue alone. Click adds a point, right-click takes it off.
  Lights             the same room as in the scene. The easel gets its own lights back afterwards, unless you tick "Keep these lights".
  Compare            hold it to see the picture without lens and look.     Last capture    the settings of last time
  Files              PNG (exact) or JPG (smaller), at 1x, 2x, 4x or 8x. 1x is one pixel to a cell. The others draw smooth edges between
                     the cells, which adds pixels but no new paint detail. A normal 0.1 mm canvas is 24576 x 18432 pixels at 8x. No
                     side can pass 65535 pixels, so very fine grids stop at 2x or 4x. The largest take minutes and gigabytes, and some
                     programs cannot open them. The title bar shows how far it is, and Esc stops it.

  A tilted camera sees real relief: thick paint covers what is behind it.

WEAR AND ACCIDENTS
  The second tab on the right of the capture screen. 26 sliders, all at none to begin with, that make the picture look handled, old or
  badly photographed. They work on the captured picture or video only: the painting itself stays as it is.
  Start from         Sketchbook, Studio wall, Attic find, Old master, Phone photo, or None to clear them all
  Another arrangement  puts the prints, folds, stains and so on in other places
  Marks of the hand  double lines, ghost lines, line weight, uneven hatching, overlaps, patchy blending, dry brush, ink pooling,
                     underpainting, paper showing
  Handling           smears, fingerprints, skin oils, eraser residue, dust, stains
  Paper and canvas   folds and cracks, wrinkles, dents, scratches, craquelure
  Time               fading, foxing, oxidation
  The photo          bad lighting, reflections
  These are drawn over the finished picture, not simulated like the paint is.

VIDEO OF THE PAINTING BEING MADE
  Every painting started from now on remembers how it was made: each stroke in order, its tool, paint and settings. It is kept inside
  the .ggcanvas file, so it goes on after saving and opening. The six gallery paintings have it too. Paintings from before do not.
  On the capture screen choose Video, then
  720p, 1080p, 4K    the size            15 s to 3 min, or Real time    how long it may get. Waits are cut short in all of them.
  Brush              shows the tool at work
  Tools              beside the picture: the tool, its paint, the palette and the stroke count
  Make video         writes an MP4 (H.264, made by Windows). The strokes are painted again for it, which can take minutes. Esc stops it.
  It ends on your real painting, with the lights and look chosen on the capture screen.

THICK PAINT
  The Impasto slider sets how heaped the paint goes on, for the hairy brushes, Knife, Squeegee and Sponge. 0 lays flat films.
  Higher, a loaded brush leaves furrows, pushes ridges out at the sides of the stroke and pulls up a torn lip where it lifts off.
  Peaks of a few millimeters stand by themselves. It takes stiff paint: turpentine or water makes it slump, and the slider says "too runny".
  With a light hand, a new color goes on top of a wet one and both stay clean. Press hard, or use a nearly empty brush, to blend them.
  With a mouse, the Smooth slider at about 30% keeps the edges of thick strokes from getting ragged.
  Each stroke has furrows of its own, one side heavier than the other. The skin of the wet paint then rounds off whatever is too small
  to hold its shape, so ridges come out soft. Highlights run along the strokes; thick paint is glossier and lets some light through.
  Hollows are darker, ridges throw shadows. A low lamp (Lamp height) shows it best, and so does a turned camera in Capture.

  Knife, Spread      lays slabs and smears
  Knife, Edge        presses the edge of the blade down: a click leaves a thin raised line, square to the angle of the blade
  Knife, Scrape      takes wet paint back off, down to the weave
  Knife, Pat         presses flat and pulls up: peaks
  Comb, Handle end   the blunt end of a brush. Draws lines into wet paint and piles what it moves up beside them.

  Wet under wet: a thick color covered by another one while wet stays wet below, and can be reached again. Draw with the handle end
  lightly and the color below shows; press and it comes up too. Knife (Scrape), Rag and Scraper take both off, a brush pressed hard
  works them into each other. Coats of a millimeter need months to set. Not on the glass palette, and it takes a third to a half
  more memory where paint is heaped on. Changing the resolution sets the covered paint.

TAPPING
  Every brush has two buttons under the tools, Stroke and Tap. Tap puts it straight down and lifts it off: click once, or hold and drag
  to keep tapping along the way. No two taps are alike, and the brush does not turn with the stroke.
  Fan                each tuft leaves a leaf of its own. A plain click with the fan taps too, with less paint. Small sizes and changing
                     angles for the crown of a tree, held level and wider toward the bottom for a fir, dark colors first.
  Stippler           clusters of small dabs, for bushes and moss       Round, Filbert   single leaves and petals

MORE THAN ONE COLOR ON THE BRUSH
  With several tubes picked, the button under "On the brush now" goes through four ways of loading them:
  mixed              stirred to one color
  side by side       one color at each edge, for a lit and a shaded side in one stroke
  in streaks         half stirred, so the stroke comes out in strands
  nearly mixed       almost one color, but a little of each still shows, as with paint off a real palette
  Wipe rubs the brush on a rag. A little paint stays in it, for dry brush and scumbling. It also turns off "Dip again for every stroke".

REFERENCE PICTURE
  The Reference button in the bottom bar loads a picture to paint from (PNG, JPG, BMP, GIF, TIFF). You can also drop the file on the
  window; a dropped .ggcanvas painting is opened. The picture floats beside the canvas: drag its title to move it, its corner to size it.
  Over the canvas    shows it faintly on the canvas, to trace. It is only light: no paint, not saved, not in captures.
  Grid               four squares along the short side, on the picture and on the canvas, for carrying a drawing over by eye
  Click the picture  to match that color

MATCHING A COLOR
  "Match a color", above the glass palette, tells which tubes make a color, in whole parts, up to four tubes. Choose the color in the
  panel, click one in the reference picture, or take one off the canvas (Alt + click, or the button). "Put on the brush" picks those
  tubes and dips. The two patches show what you want and what the paint can do; some bright colors cannot be mixed from pigments.
  It counts on a solid coat, dry for everything but oil. Thin paint lets the ground show, and a dirty brush changes the mix.
  It works for the lamp that is on. Metals and glowing paints are left out.

AFTER A CRASH
  While there are unsaved changes, a copy is kept in the paintings folder, about every two minutes, in a pause between strokes (less
  often when it takes long). It goes away when you save, or leave the painting on purpose. After a crash or a power cut, the next
  start offers it. If you say no, it stays in that folder as left_behind_(date).ggcanvas. This is no undo: there is only the last one.

GALLERY
  The Gallery button in the bottom bar has six paintings made with this program's own brushes and paints. The scenes are new; the
  way of working follows how each painter is known to have worked.
  Morning Falls (Bob Ross), Girl with a Quince (Leonardo da Vinci), Cottage in the Wheat (Vincent van Gogh), Woman with a Yellow Cat
  (Pablo Picasso), Old Man with a Chain (Rembrandt), The Green Boat (Claude Monet)
  Open               loads the finished, dry painting, for you to look at closely or paint over. Needs the gallery folder next to the
                     exe. They are stored at 0.15 mm, without the hidden layers, so sanding will not find older coats under them.
                     Every stroke is in the file, so Capture, Video can make a film of it.
  Watch it painted   paints it from a bare canvas, stroke by stroke. Takes a few minutes and works without the folder. Esc stops it,
                     and the canvas is yours as it stands.

COLORS
  40 tubes. The first 32 are real pigments with their own code on the label.
  Whites and yellows   Titanium White, Zinc White, Naples Yellow, Nickel Yellow, Hansa Yellow, Cadmium Yellow, Indian Yellow,
                       Yellow Ochre
  Oranges to violets   Cadmium Orange, Cadmium Red, Pyrrole Red, Venetian Red, Alizarin Crimson, Quinacridone Rose, Quinacridone
                       Magenta, Cobalt Violet, Dioxazine Violet
  Blues and greens     Ultramarine, Cobalt Blue, Prussian Blue, Phthalo Blue, Cerulean Blue, Cobalt Turquoise, Phthalo Green,
                       Viridian, Chromium Oxide, Green Gold
  Earths and blacks    Burnt Sienna, Burnt Umber, Raw Umber, Mars Black, Ivory Black
  Metals and mica      Silver, Gold, Copper, Pearl. They shine with the lamp.
  Glowing              Neon Pink, Neon Yellow, Neon Blue, Glow Green. Switch the lamp to black light.
  The last eight and sixteen of the others (Naples, Nickel and Indian Yellow, Cadmium Orange, Pyrrole and Venetian Red, Quinacridone Magenta, Cobalt and
  Dioxazine Violet, Prussian and Cerulean Blue, Cobalt Turquoise, Chromium Oxide, Green Gold, Raw Umber, Mars Black) need about
  half as much graphics memory again, plus some speed. It is taken when you first pick one of them, which may cause a short pause,
  and given back when you start a new canvas at another resolution. If the card has no room, the program says so.

TOOLS
  49 of them, in six drawers: Paint, Draw, Mask, Wet, Surface, Press. Some come in kinds, picked with the buttons under the drawer.

  PAINT
  Brushes   Round, Flat, Filbert, Fan, Rigger, Mop
             Single hair  one bristle, for eyelashes, whiskers, threads and fine cracks. Its slider is the thickness of the
                        hair, from one cell of the grid to 1 mm. Lines come out a little wider than the hair, as paint is.
                        Over wet paint it mostly scratches and gets dirty: let the layer below dry first
             Angled     a light touch draws a thin line with the long corner, a firm one paints the full width
             Hake       wide and very soft, for skies and big washes
             Stippler   short, dense and cut flat, for dabbing foliage and broken color
  Blades     Knife      Spread, Edge, Scrape or Pat (see THICK PAINT)
             Comb       scratches lines through wet paint down to what is under it. Its other kind is the handle end of a brush.
             Squeegee   drags wet paint into wide veils
  Others     Sponge, Rag, Mist, Dryer, Tube
             Roller     an even coat
             Finger     smudges wet paint and pastel. Stays dirty until you rinse it with Water or Turps.
             Pastel     a dry stick of the chosen color. It catches on the tooth of the surface, is dry at once, smudges, dusts off
                        with the rag, and turns into paint when you go over it with a wet brush.
             Airbrush   a soft cone of mist. It lands on top of wet paint without stirring it; only thin washes take it in. The same
                        goes for Spatter.
             Spatter    specks and drops flicked off a toothbrush
             Spray can  quick-drying enamel in the color of the tubes, whatever paint is picked. It sprays by the clock: a quick pass
                        lies thin, going slowly or holding still piles the paint up until it sags and runs down in drips. A smaller
                        size is a can held closer, which lies thicker. It goes over wet and dry paint. Six caps:
                          Skinny       thin, clean lines           Standard     a soft, even line
                          Fat          wide fills, drips soonest   Needle       a hair-thin jet that spits a little
                          Calligraphy  a flat slit, thick one way and thin the other. The Angle slider turns it.
                          Splatter     half clogged: blobs and specks
                        Paint only drips on a canvas that stands. If yours lies flat, the easel stands up when you start to spray
                        and lies down again when you paint with another tool. Set the Easel slider yourself and it stays there.
  Pastel, Tube, Airbrush, Spatter and Spray can use the tubes you picked and never run out.

  DRAW       Pencil (HB, 2B, 6B, colored), Charcoal, Crayon (wax: washes draw back from it), Oil pastel, Dip pen (opens with pressure,
             runs dry). Pencil and charcoal catch on the tooth of the paper and build up tone pass by pass, up to what each can
             give. Hard pencils dent the sheet, soft ones and charcoal leave dust. Lines vary a little in width and weight.
             The Rag has two more kinds: Eraser, which leaves a faint trace in the pits, and Kneaded, which lifts tone gently.
  MASK       Tape       drag from end to end, paint over it, peel it off. Runny paint creeps under it on rough paper.
             Mask fluid keeps lines white under a wash       Stencil    paint through the holes
             Peel       pulls all of these off; "Peel everything off" does it in one go       Ruler
  WET        Pour       pick several tubes and hold: they are layered in the cup and make cells. The stirred kind gives one color.
                        Tilt the easel to make it run.
             Salt       pale stars in a wet wash             Alcohol    chases a wash away in rings
             Needle     drags floating or poured paint
  SURFACE    Sandpaper and Scraper go back to older coats. Solvent eats into dry paint. Varnish: gloss deepens the darks, matte does
             less. Metal leaf sticks only to something tacky. Paste stands up in relief. Hot wax sets in seconds, and the Heat gun
             melts it again.
  PRESS      Stamp (leaf, fern and others), Press (plastic wrap, bubble wrap and others), Print glass (paint on the palette, then
             print it mirrored on the sheet), Fold (a blot with two like halves)

  MARBLING   Ctrl+N, marbling bath. Brushes let drops fall that push each other aside, Needle and Comb drag them into patterns.
             "Lay paper on the bath" lifts the picture off, mirrored.

  The tools outside the Paint drawer take more graphics memory from the first time you use one.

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
  Bristles   The Bristles slider sets how many hairs a brush has, from 8 to 3072. Few leave separate lines and hold less paint,
             many are finer and lay an even coat. Stiffness sets how much they bend: soft hairs trail behind and reach into
             the weave, stiff ones cut furrows and push wet paint away. Bristle size is the thickness of one hair in mm: fine
             ones draw thin lines, coarse ones broad streaks. It goes from one cell of the grid up to what still fits in the
             ferrule, so the more bristles, the finer they are. Every brush keeps its own, and the sliders snap to what is usual for it. The usual number grows with the size of the brush, a number you set stays.
  Hairs      All brushes but the single hair are made of separate hairs, usually up to 1600. Pressing brings more of them
             down and bends them, friction makes the tips trail behind, and they swing round when the stroke turns. As the
             paint runs out they gather into tufts and the stroke splits. The brush on screen shows those same hairs.
  Strokes    The head changes shape as it moves: a curve throws weight on its outer side, speed draws it narrow, and it is
             never held perfectly level. A mouse has no pressure, so the arm is made up for it: the brush settles down,
             eases off when quick and lifts away at the end, a little past where you let go. A click is a short dab. The
             Pressure slider sets how hard on the whole. A pen uses its own pressure instead.
  Surfaces   Each has its own relief, color, thirst and sizing. Point at one in the new canvas screen to read about it.
             Canvas   fine cotton, cotton duck, heavy duck, canvas board, portrait linen, raw linen, raw cotton, clear primed
                      linen, burlap, and canvas primed light gray, mid gray, umber or black
             Paper    bristol, hot press, cartridge, cream, cold press, rough, extra rough, etching, ivory laid, xuan, mulberry
             Toned    recycled, light, warm and dark gray, gray laid, tan, black, sanded buff and gray, newsprint, kraft
             Board    chalk gesso panel, mat board, chipboard, corrugated and white cardboard, hardboard, birch plywood

HOW FAR TO TRUST IT
  The pigment curves were fitted by hand to how each pigment is known to look, not measured from samples. Each hair
  bends by a simple rule, not a full elastic rod, hairs do not push each other aside, and a big brush has fewer of them than
  a real one. Paint sits in the brush as a whole, not on each hair. All other tools
  are fixed shapes, and paint the comb's teeth scratch out sticks to it instead of piling up (the handle end does pile it up). Where beads and runs start is seeded at random spots. The
  drying times are typical ones for normal room air. Your picture is one size of grid, so detail smaller than a
  cell is not there. At 0.01 mm a cell is finer than a hair, but the hairs are still drawn as simple strands.

  Thick paint is a height for every cell, so a lip can lean but not truly hang over. Ridges and furrows follow rules set by eye
  against photos of real paintings. Only one wet coat is remembered under the top one: bury two colors and they come up mixed.
  When the top coat has dried, the one below counts as set too.

  Where salt stars and the cells of a pour sit is a random pattern; how strong they get follows from the paint. Sanding remembers
  the top coat and two under it, older ones count as one. Paint on tape and masks is kept only as a color, as it is thrown away
  with them. Pen tilt and twist have been tested with made-up values, not with a real pen.

SCULPTING
  This mode is ggsculpt, which is also in the sweatshop as a program of its own. Pieces saved by either open in both.
  The piece is solid material all the way through, not a skin: what you cut off is gone, what you push aside rises next to the tool,
  and how it answers depends on what it is made of and how wet, dry or fired it is. When it is finished you light it and photograph it.
  There is no undo. Clay can be put back, stone cannot. Save before you do something bold: the copy that the painting side keeps
  against crashes does not cover the sculpture.

  Examples   seven pieces to open, or to watch being made. Esc stops the making, and the piece is yours as it stands.
  New        pick a material, a shape, a size and how fine the detail is.
  Workshop   tools on the left, the settings of the chosen tool on the right.
  Kiln       drying, firing, weather, melting, sand settling.
  Studio     lamps and backdrop on the left, camera, filters and film on the right.

  Left drag               work with the tool (pen pressure works)
  Right drag              walk around the piece. Left drag on the empty table does the same
  Middle drag             move the view
  Wheel                   closer, further
  Shift + wheel, or [ ]   size of the tool
  Ctrl + wheel            pressure
  Alt + wheel             turn the tool
  1 to 6                  drawers: Hands, Blades, Stone, Power, Build, Color
  W                       wheel on or off: the piece spins under the tool, so every touch goes all the way round
  M                       mirror on or off
  F                       look at the whole piece
  Tab                     hide the panels
  Shift + drag            in the studio: moves the chosen lamp
  Ctrl + S, O, N, P       save, open, new piece, take the picture
  F1, F2, Esc             help, back to painting, stop what is running

  Materials
    Clay and wax      terracotta, stoneware, porcelain, black clay, plasticine, beeswax
    Stone             Carrara marble, Nero Marquina, alabaster, soapstone, limestone, sandstone, granite
    Masonry           brickwork (bricks with mortar joints all through), mortar, plaster, solid brick
    Ice, snow, sand   clear ice, packed snow, sand
    Each has its own hardness. A tool that is too soft slides over and does nothing: a thumb does not dent marble, and a loop that
    cuts wet clay will not touch it once it is fired. Parts that are cut loose come off.

  52 tools, each with its own sliders. "Back to usual" resets one.
    Hands    thumb, pull, pinch, twist, wet finger, lump, coil, slab, paddle
    Blades   round and square loops, V gouge, knife, needle, steel and toothed ribs, wire, sponge, stamp and roller (9 reliefs)
    Stone    pitching tool, point, tooth and flat chisels, round gouge, bush hammer, hand saw, rasp, riffler, sandpaper, polishing felt
    Power    angle grinder, burr, drill, chainsaw, sandblaster, heat gun, hot iron
    Build    sand bucket, pour sand, lay a brick, mortar, trowel, straw, water spray
    Color    brush, wash, dry brush, color sponge, airbrush, spatter, rinse
    Sandpaper runs from grit 36 to 3000. Go through them in order: skip a step and the scratches of the last one stay.
    Dry sand slides until its slope is about 33 degrees. Damp sand stands until it dries.
    Wire: draw a line right across the piece.  Twist: hold Alt to turn the other way.

  Color and glaze: acrylic paint, ceramic color, 13 glazes, varnish, and gold, silver, copper or bronze leaf. Glaze goes on as a dull
  powder and only becomes glass in the kiln. Celadon and copper red need a kiln short of air (Reduction). Fired too cool a glaze
  stays dry, fired too hot it runs.
  Clay from wet to fired: shape it wet, dry it (under plastic it dries evenly, too fast and it cracks), bisque fire it at about
  1000 C, glaze it with the foot left bare, and fire it again. The buttons on the Kiln page set up the usual firings.

  Studio: up to 8 lamps with power, color temperature, gels, grids and shadow patterns, six backdrops, and a camera with sensor sizes,
  12 to 400 mm lenses, f/1.2 to f/64, tilt and shift, glass filters and eight films. The picture is path traced, so it starts grainy
  and clears up when you stop moving. Take the picture saves a PNG or JPG, 1920 to 7680 pixels along the longer side.

  Files: pieces go to pieces\ as .ggsculpt, pictures to photos\. Export STL writes the shape as a mesh in millimeters, without colors.
  Memory: once you have been in Sculpt, it keeps up to a third of the graphics card's memory until you close the program. The New page
  shows what each detail level takes, from 0.5 down to 0.03 mm for a cell.
  The examples are built step by step in src\sculpt\shows.h with the same operations the tools use. There are no stored models.

AI (LET A MODEL PAINT OR SCULPT)
  The AI button at the top, or F3, opens a window beside the program. An AI works the real thing with a pointer of its own: it takes a
  brush, mixes tubes, drags sliders and pulls strokes one after the other, in both modes, while you watch. What it is doing right now
  stands on the canvas, and every step is listed in the window the moment it happens.
  Space pauses it, Esc stops it. Speed: Natural, Fast or Fastest. Your own mouse waits while it has the brush.

  Chat              pick a server under Change and say what you want. Claude, ChatGPT, Gemini and OpenRouter with a key of yours; Ollama,
                    LM Studio, llama.cpp and other OpenAI style servers on this PC without one. Local models have to be able to use
                    tools; turn "It can look at pictures" off for those that only know text. The key is kept encrypted for your
                    Windows user in ggcanvas_ai.cfg and only goes to the address shown. That server gets what you write, the state of
                    the program and the pictures the model asks for.
  Desktop programs  Claude Desktop, Cursor, LM Studio, Windsurf...: under Connect tick "Let AI programs connect", press "Copy setup
                    (JSON)", paste it into the MCP settings of the program and restart that. In Claude Desktop: Settings, Developer,
                    Edit Config. It looks like this, with the path of your ggcanvas:
                    { "mcpServers": { "ggcanvas": { "command": "C:\\...\\ggcanvas_prebuilt.exe", "args": ["--mcp"] } } }
                    If ggcanvas is not open, the first call starts it. After moving the exe, copy the setup again.
  Claude Code       claude mcp add ggcanvas -- "C:\...\ggcanvas_prebuilt.exe" --mcp      ("Copy for Claude Code" has it ready)
  By address        http://127.0.0.1:7430/mcp for programs that take an MCP address (streamable HTTP)
  Own scripts       GET http://127.0.0.1:7430/api/tools lists the tools, POST /api/<tool> with a JSON object runs one,
                    /api/openai-tools is the list for chat/completions, /api/guide the instructions for the model. For example
                    curl http://127.0.0.1:7430/api/paint_strokes -d "{\"strokes\":[[[50,50],[120,80]]],\"look\":true}"

  Tools for a purpose: new canvases, paint, tools and tubes, strokes in millimeters with pressure, finding the mix for a color, drying
  time, the reference picture, opening, saving, pictures, videos, STL, the examples; for sculpting new pieces, tools with their
  settings, strokes on the surface, measuring it, walking around it, drying, firing and glazing. For everything else the AI can list
  the controls on the screen and press, drag and set any of them by name, or use the bare pointer, wheel and keys. It asks for
  pictures of the canvas or the piece to see its own work.
  Connecting is off until you switch it on. Only programs on this PC get in, and web pages are turned away; any program on this PC can
  connect while it is on, there is no password. An AI can write only the kinds of files ggcanvas makes. It has to say so explicitly to
  replace a file or give up unsaved work, and is told to ask you first. There is no undo for what it does either. It can not press
  anything in the AI window. During a video or an example being made it can look and stop, nothing else.

BUILDING
  build.bat needs Visual Studio Build Tools (or g++). With the Vulkan SDK installed it also recompiles the shaders in
  shaders\; otherwise it uses the compiled ones in src\spv. No other libraries.
  If obj\autotest exists, the build also runs the self-test in a hidden window: it paints known things and measures them
  (paint conserved, drying times, mixing, beading, dry brush and so on). Pictures and a log land in test_results\.

  Then the whole build runs at the lowest priority on at most 10 processor threads, so the PC stays usable.
  Groups run side by side only while the computer has memory to spare. "only 29" paints paintings\techniques.png and
  paintings\marbled_paper.png.
  "only 8 9" in that file runs just those groups; hundreds stand for other resolutions (616 is group 16 at 0.01 mm). The word demo paints the mountain landscape in src\demo.h instead: a few
  thousand scripted strokes with the program's own brushes, saved as paintings\happy_little_trees_fine.ggcanvas.
  The word evening paints the autumn lake in src\demo2.h, saved as paintings\autumn_evening.ggcanvas. There every stroke is made
  up as mouse input first (missed aims, arcs, changing speed, tremor, whole pixels, one pressure setting) and goes through the
  same calls as a real mouse. "evening coarse" does it at 0.2 mm, which is faster.
  "masters 1 2 3" paints those of the six gallery pictures into gallery\ (1 Ross, 2 Leonardo, 3 van Gogh, 4 Picasso, 5 Rembrandt,
  6 Monet), three at a time; "masters 7" tests the gallery page and the live painting. Add the word film for a video of each.

  "only 52" goes from painting to sculpting and back. A line starting with sculpt runs parts of the sculpting mode's own test:
  "sculpt tools near ui sand probe", "sculpt shots 1 2 3 4 5 6 7" for the examples (add fine or round), "sculpt thumbs" makes
  their small pictures again.

  "only 53 254" tests the AI connector: 53 the painting tools, the server, the pipe, and the chat with a made-up model;
  54 the sculpting tools (254 on a coarse canvas, which leaves them more memory).

  src\ai.h          the tools for AI programs, those for sculpting are in src\sculpt\ai.h     src\aitool.h  what they are made of
  src\drive.h       the pointer, clock and keys of the AI, and the list of controls           src\aitest.h  the tests (group 53)
  src\aiserver.h    MCP and the plain API               src\aichat.h  the chat                src\aiwin.h   the AI window
  src\sculpt\       the sculpting mode. sculpt.cpp is compiled apart from the rest, sculpt.h is all the painting side sees of it
  shaders\sculpt\   its shaders
  src\theme.h       the colors both modes use          shaders\slab.glsl  the plates and buttons both modes use
  src\paint.h       pigments, paints, surfaces, tools, lamps: the numbers to play with
  src\app.h         strokes, time, files                src\ui.h      interface
  src\hairs.h       the brush hairs                     shaders\hair.comp  hairs pressed on the surface
  src\render.h      Vulkan                             src\font.h    Chopin Light (assets\), baked into the exe
  src\mind.h        what the gallery pictures show    src\masters.h how each is painted, stroke by stroke
  src\finish.h      packs a finished painting small
  src\reference.h   loads pictures, finds the tubes for a color         src\ui_match.h  their panels
  src\rescue.h      the copy kept against crashes                       src\test_match.h  tests of all three
  src\scene.h       lights, lenses, looks and curves    src\photo.h   the passes that take the picture
  src\ui_scene.h    the scene panel and the capture screen              src\test_scene.h  their tests
  src\record.h      remembers the strokes               src\video.h, mp4.h  paint them again and write the film
  src\test_video.h, test_impasto.h, test_holds.h, test_taps.h, test_under.h  their tests, those of thick paint, of the
                    knife holds, of tapping and of wet under wet (groups 38 to 42)
  shaders\wear.glsl the 26 kinds of wear                src\test_wear.h  their tests and those of pencil and charcoal (group 43)
  src\smooth.h      the smoothing of the hand; src\test_smooth.h tests it (group 46)
  src\test_ground.h      tests every surface and draws a sample sheet of them (group 47)
  src\test_hair.h   tests of the single hair (group 48)
  src\stretch.h     the cloth on its bars, thread by thread             shaders\frame.glsl  its edges, folds, sides and staples
  src\test_frame.h  their tests (group 49)
  src\test_spray.h  tests of the spray can, its caps and its drips (group 45)
  src\rainforest.h  "only 50" paints a rainforest in thick acrylic, saved as gallery\impasto_rainforest.ggcanvas (drop it on the
                    window to open it), with pictures in test_results\. "only 150" is a quick rough one, "only 250" just the plan.
                    "only 51" pulls single thick strokes and takes them from close by (test_results\trial_*.jpg)
  src\study.h       "only 44" draws a portrait in charcoal and pencil and captures it with each kind of wear
  shaders\look.glsl how paint looks under the lights    shaders\room.frag  the 3D view
  shaders\stone.glsl  the marble, granite and grain of the interface; shaders\slab.glsl puts
                    them on panels, buttons and sliders
  shaders\lens.frag, optics.frag, glow.frag, develop.frag  the camera: what it sees, focus and fringes, glow, the darkroom
  src\chunks.h      memory for the painted parts only, and moving them off the card
  shaders\flow.comp paint moving     shaders\dry.comp    drying, soaking, settling, cracking
  shaders\stroke.comp brush on canvas shaders\resolve.comp paint to color     shaders\view.frag lighting
  shaders\craft.comp the special tools   shaders\warp.comp  marbling         src\test_craft.h  their tests
