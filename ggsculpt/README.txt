ggsculpt
========
A sculpting studio for Windows, a sibling of ggcanvas. The piece is solid material all the way through, not a skin: what you cut
off is gone, what you push aside rises next to the tool, and how it answers depends on what it is made of and how wet, dry or
fired it is. When it is finished you light it and photograph it.

There is no undo. Clay can be put back, stone cannot. Save before you do something bold.

Run ggsculpt_prebuilt.exe, or build it yourself. Needs a graphics card with Vulkan 1.3. A dedicated card is a good idea.

QUICK START
  Examples   seven pieces to open, or to watch being made. Esc stops the making, and the piece is yours as it stands.
  New        pick a material, a shape, a size and how fine the detail is.
  Workshop   tools on the left, the settings of the chosen tool on the right.
  Kiln       drying, firing, weather, melting, sand settling.
  Studio     lamps and backdrop on the left, camera, filters and film on the right.

CONTROLS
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
  Ctrl + S, Ctrl + O      save, open
  Ctrl + N, Ctrl + P      new piece, take the picture
  Ctrl + plus, minus      size of the interface
  F1                      help
  Esc                     stops what is running

MATERIALS
  Clay and wax      terracotta, stoneware, porcelain, black clay, plasticine, beeswax
  Stone             Carrara marble, Nero Marquina, alabaster, soapstone, limestone, sandstone, granite
  Masonry           brickwork (bricks with mortar joints all through), mortar, plaster, solid brick
  Ice, snow, sand   clear ice, packed snow, sand

  Each has its own hardness. A tool that is too soft slides over and does nothing: a thumb does not dent marble, and a loop that
  cuts wet clay will not touch it once it is fired. Soft layers wear faster than hard ones. Parts that are cut loose come off.

TOOLS
  52 of them, each with its own sliders: width, length, thickness, depth, lean, turn, edge radius, how much it pushes aside, drag
  marks, raggedness, teeth, grit, moisture, unsteadiness and more. "Back to usual" resets one tool.
  Hands    thumb, pull, pinch, twist, wet finger, lump, coil, slab, paddle
  Blades   round and square loops, V gouge, knife, needle, steel and toothed ribs, wire, sponge, stamp and roller (9 reliefs)
  Stone    pitching tool, point, tooth and flat chisels, round gouge, bush hammer, hand saw, rasp, riffler, sandpaper, polishing felt
  Power    angle grinder, burr, drill, chainsaw, sandblaster, heat gun, hot iron
  Build    sand bucket, pour sand, lay a brick, mortar, trowel, straw, water spray
  Color    brush, wash, dry brush, color sponge, airbrush, spatter, rinse

  Sandpaper runs from grit 36 to 3000. Go through them in order: skip a step and the scratches of the last one stay.
  Dry sand slides until its slope is about 33 degrees. Damp sand stands until it dries.
  Wire: draw a line right across the piece.  Twist: hold Alt to turn the other way.

COLOR AND GLAZE
  Acrylic paint, ceramic color, 13 glazes, varnish, and gold, silver, copper or bronze leaf. Glaze goes on as a dull powder and
  only becomes glass in the kiln. It melts at its own temperature, runs down, thins on edges and pools in hollows. Celadon and
  copper red need a kiln short of air (Reduction). Fired too cool a glaze stays dry, fired too hot it runs.

CLAY, FROM WET TO FIRED
  1. Shape it wet.
  2. Dry it. Under plastic it dries evenly; too fast and it cracks. Clay shrinks as it dries.
  3. Bisque fire at about 1000 C. Clay that goes in wet can be damaged by steam, so be patient.
  4. Glaze it, leave the foot bare, and fire again. The buttons on the Kiln page set up the usual firings.

STUDIO
  Up to 8 lamps (softbox, dish, bulb, sun) with power, color temperature, gels, grids and shadow patterns such as blinds or leaves.
  Six backdrops in any color. The camera has four sensor sizes, 12 to 400 mm lenses, f/1.2 to f/64, shutter, ISO, white balance,
  focus, tilt, swing, rise and shift, anamorphic squeeze, blade count, distortion and color fringes.
  Filters: warming, cooling, yellow, orange, red, green and blue glass, neutral density, graduated, polarizer, mist, star, halation.
  Eight films, three of them black and white. The picture is path traced, so it starts grainy and clears up when you stop moving.
  Take the picture saves a PNG or JPG, 1920 to 7680 pixels along the longer side.

DETAIL AND MEMORY
  The New page shows what each detail level takes, from 0.5 down to 0.03 mm for a cell. Finer needs a smaller piece or a bigger card.
  Drying, firing and weathering work through the whole piece and can take from seconds to a minute or more on a large, fine one.

FILES
  Pieces go to pieces\ as .ggsculpt, pictures to photos\. Both can go anywhere else you choose.
  Export STL writes the shape as a mesh in millimeters, for printing or other programs. Colors are not part of it.

EXAMPLES
  Tenmoku Vase            stoneware, thrown, fluted, dried, bisque fired, dipped and glaze fired
  Nautilus, Unfinished    Carrara marble, polished shell in a rough block
  Swan                    clear ice, finished with the heat gun
  Tide Coming In          a sandcastle, with one tower that dried out and slid
  The Old Gate            brickwork and carved sandstone, two hundred years in the rain
  Roman Matron            matte Carrara marble, carved from one block by taking stone away: a veiled lady, half length, rubbed smooth with pumice
  Aphrodite, Off Duty     matte Carrara marble, carved the same way: full length, taking a selfie, a double cup in her other hand. The slowest one
  They are built step by step in src\shows.h with the same operations the tools use. There are no stored models.

BUILDING
  Run build.bat. It finds the Visual Studio Build Tools by itself, or uses g++. Raw C++17, Win32 and Vulkan, no libraries.
  The compiled shaders are in src\spv, so the Vulkan SDK is only needed to change them.
  The typeface is "Quarry", drawn for this program in src\font.h.
  Self-test: put words in obj\autotest before building: tools, near, ui, sand, probe, sketch (draws the depths for the Aphrodite without carving), "shots 1 2 3 4 5 6 7" (add fine for large
  pictures, round to see them from two other sides), thumbs (makes src\thumbs.inc for the Examples page, used from the next build on;
  with numbers behind it only those are made again). Results go to test_results\.
