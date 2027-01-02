ggdice - a studio for making shiny board game dice

Run ggdice_prebuilt.exe (Windows, any graphics card with Vulkan). Nothing to install.
A .dice file can also be dropped on the window or on the exe.

WHAT IT DOES
  23 shapes: D4 to D30, a D2 coin, D3, D5, D7, D14, D16, D18, D24, D48, D60, D120, rhombic D12, crystal D6 and D8, and the
  hundred-sided zocchihedron. And any other number: type D17 or 4d33 at "Any die at all" on the Table page, or turn the
  Sides dial of a die. Everything from D1 to D250. An odd die (D3, D9, D17...) has every number exactly once. Nothing lies
  opposite a side on such a die, so there it has a small blank foot, a blunted corner, and the numbered sides are a little
  domed: it always comes to rest on a foot, with a number straight up. D3 is a bar with pointed ends, the others are balls.
  D5 and D7 are short prisms like the ones in the shops: the lowest and the highest number are on the two ends, the others
  stand on both sides of every long edge. When an end is up, read it; when an edge is up, read the number along it. They
  are not fair by symmetry but by their thickness, which was set by throwing them. A material with another bounce or weight
  shifts that by a few percent. "Style" under the Sides dial gives the same number of sides another form: ball, pill,
  crystal bar, spinning top (D3 to D20), double pyramid or twisted (even ones up to D24). In these every side can be turned
  into every other one, so they are fair by their shape alone. Those without a side opposite a number have blank feet too.
  The feet of the ball-like odd dice from D9 to D63 are trimmed by many thousand throws until all numbers come up nearly
  alike. Up to 12 dice and 256 sides in a set, each from 5 to 80 mm. Everything is ray traced: light bends through the
  resin, bounces off flakes of glitter and gold leaf, and throws colored light on the table. The picture gets cleaner the
  longer you leave it alone, then the graphics card goes idle.

  Swift (Options, the eye next to the colors; on by default): while the camera or the dice move, each new frame is laid
  over the last picture, carried along with the camera, instead of starting from grain. Lens blur, rough reflections and
  soft prop shadows are left out for those frames and come back once everything stands still. Standing still, Swift and
  the true picture end the same (measured 0.4 to 0.5 of 255 apart); moving, Swift has about half the grain or less.
  Rolling dice carry their own old picture along as they turn (grain in the middle of a roll 1.0 to 1.3 against 2.5 to
  2.8 in the true mode). The old picture is read sharply (Catmull-Rom), so moving things stay in focus.
  It is not reliably faster per frame. Saved pictures and GIFs never use it. Eye closed: the old way.

  Strange dice, in "Style" and at the end of the list behind the + on the Table page:
    Teetotum          the spinning top: it is not thrown but set on its point and spun.
    Stick             long D4, D6 or D8 bars. Weighted sphere: a ball with numbers all around (D6 to D26 even, and D30)
                      that a weight inside turns until one is straight up. Stellated: star shaped D6, D12, D20; they
                      roll as their hull and are never see-through.
    Knucklebone       four sides worth 1, 3, 4 and 6 as the Greeks and Romans counted. Not fair, like the real thing:
                      measured 3: 43.8%, 4: 41.4%, 1: 7.3%, 6: 7.5%.
    Throwing stick    half a round stick, flat side up counts 1, round side up 0. Measured 53.6% to 46.4%.
    Tesseract         a hypercube with 16 corners, 32 edges and 24 square sides, seen as its shadow in 3D. Every roll
                      turns it in a random plane of four dimensions; the square that ends up nearest to us in the
                      fourth direction is lit and gives 1 to 24.
    Fractal           a Mandelbulb. A roll picks a point on it and dives in; how deep it goes (1 to the number of
                      sides) is the result. Every fractal die rolled gets its own window into its dive.
    Lightning         a glass cube with a thunderstorm inside; the wall the lightning strikes gives the number.
                      "Lightning" under Style: one strike, or two or three that chain from wall to wall and add up.
    Liquid chrome     flows without a form while it rolls, then sets into a number.
    Moebius band      a band with one side; a light runs along it and stops on a number.
    Dice in dice      (a look on the Looks page) the small die inside is rolled as well and added: "3 + 5".
  The tesseract, fractal, chrome and Moebius dice live in a weighted glass ball. Their results are drawn by the roll, not
  by which side is up. Numbers tab, "Numbering", for a D6: Efron's four dice (each beats the next 24 times of 36),
  Sicherman's pair (same totals as two normal dice), Miwin's three (17 of 36) and Fudge/Fate (+, blank, -). The Book has
  sets of all of these, "Ancient dice" and "Impossible dice". Long sticks poured from a cup often land across each other
  and are picked up and dropped again by themselves.

  Dice      Body: clear, cloudy or solid resin, or solid metal; twelve patterns, among them circuit, rings, hex mesh and
            data; soft or razor edges; a liquid surface (with metal: liquid chrome); frosting; shimmer; brilliance up to
            diamond; rainbow fire; neon tubes along the edges, and patterns that shine by themselves
            Inside: glitter (also holographic), metal leaf, and a core: pearl, eyeball that watches you, planet, ember,
            liquid metal, reactor, liquid core, potion, hourglass, black hole, LEDs, another die, creatures and fossils;
            petals, needles, bubbles
            Effects: glows at night, lights up under UV light, changes color with the angle or with time, dichroic
            glass, hologram, crackle, rubber that bounces
            Build: hollow cage, magnets that pull dice together, or hovering over a magnetic stand
            Numbers: engraved or raised, runes, balanced or spindown (every number next to the one before); six sci-fi typefaces or any font on your PC, metallic or glowing paint, hollow like a bent neon
            tube, inlaid edge trim. Every side can be a number, pips, text, one of 24 symbols, your own drawing, or blank
  Physics   every material has its own weight, bounce, grip, air drag and sound: rubber jumps, gold thuds and shoves the
            others away, ice slides, cork and aerogel are pushed around, steel rings. "Acts like" on the Body page gives a
            die the behavior of any of 23 materials, whatever it looks like. Hollow dice are light, a liquid core slows a
            die down, and felt, wood, marble or metal under the dice makes a difference too
  Towers    plain, castle, deco, pagoda, gothic or clock tower, 75 to 250% of the usual height and 100 to 200% of the width.
            Inside: zigzag ramps, winding ramps or free fall. Body, trim and ramps each have their own material and color.
            With a see-through front and a built-in tray if you like. The dice really tumble down it, and one that gets
            stuck is nudged loose or dropped in again by itself
  Cups      classic, banded or goblet. Shakes the dice and pours them out
  Trays     square, round or hexagon, with their own floor
            All three come in 16 materials (felt, wood, marble, lacquer, leather, metal, brick, clear plastic, castle stone,
            concrete, bamboo, rusty iron, old copper, carbon fiber, terrazzo, neon that lights the table),
            grow to fit the dice, can be dragged around, and export for 3D printing
  Lights    up to eight: soft box, round lamp, ring light, window, glow ball, candle. Color, power, size, softness and
            place are all yours, or start from a ready-made room
  Rolls     by hand, from the cup or down the tower; add up, keep highest or lowest, drop the lowest, bonus, list of rolls,
            and a fairness test that throws the die 2000 times
  Games     32 ready-made ones on the Play page. Each brings its dice and table, and reads the roll by its own rules:
            D&D       D20 check, advantage, disadvantage, Bless, longsword, ability score, fireball, magic missile,
                      healing potion, death save, percentile
            Others    Call of Cthulhu, Vampire, Shadowrun, Blades in the Dark, Apocalypse World, Fate, Savage Worlds,
                      Alien, Warhammer
            Tables    Yahtzee, Farkle, poker dice, liar's dice, craps, backgammon, Monopoly, Catan, Risk, King of Tokyo,
                      Left Center Right, story dice
            "My dice" plays them with the look of the picked die on your own table. Dark numbers did not count.
            A game is saved with the scene. Put dice on the table that do not belong and rolls are simply added up again

  "The whole set" sends changes to every die, "Only this die" to the picked one. Looks has 94
  ready-made ones on shelves (classics, chrome and neon, special effects, something inside, materials), plus 118 gems and
  58 workshop materials that keep your numbers and what is inside, plus your own. The Book has whole sets under "Begin a
  new one": Y2K, mini, chonk, spindown, zocchihedron, odd shapes, special effects, creatures and relics, runic.
  The very first start takes longer: the graphics driver prepares the special effects in the background, then keeps them.
  The Past page goes back to any step. Work in progress is kept in %APPDATA%\ggdice.

THEMES
  The key at the bottom right opens the options: three themes (Alchemy, Dark fantasy, Liquid chrome), eight sets of colors for
  each, or mix paper, ink, accent and glow yourself. Kept for next time. Letters are always kept readable against the paper.
  Dark fantasy has the same pages, drawn differently: rose windows are the dials, a lit candle means on, colors stand in
  chalices, and the skull rolls the dice.
  Liquid chrome is the year 2000: poured metal around the dice, lit by neon from both sides. Neon rings are the dials, a
  bead of mercury is the switch, colors are bubbles of gel. The chrome die rolls, and melts while the dice are in the air.

THE PLATE (theme: Alchemy)
  The window is an engraved plate with the dice behind an arch. Left: Table (what stands on it), Play (games), Looks,
  Past (history), Rolls and the Book, which holds files, pictures, 3D print, views and sound. Right: the picked thing.
  Sun dials are the numbers: point at the rim, drag the middle up or down, or click it and type. An open eye means on.
  A flask is filled with its color, click it for the color wheel. The snake at the bottom rolls the dice.

CONTROLS
  Left drag on the table    look around            Wheel        zoom, or nudge the dial under the mouse
  Left drag on a die        pick it up, fling it   Click a die  work on that die (and that side of it)
  Left drag on a prop, lamp move it                Right drag   turn a die or a prop
  Click a dial's middle     type a value           Space        roll
  L line up   M place dice exactly   F see everything   C close-up   Tab hide the plate  P picture   Delete remove
  Ctrl Z / Y undo, redo     Ctrl D duplicate       Ctrl C / V copy, paste a look       Ctrl S / O save, open

FILES
  Save       a .dice text file with the whole scene (files from older versions still open)
  Picture    PNG without the interface, up to 3840 x 2160, also square, portrait and banner
  Turntable  a looping GIF, once around the table
  3D print   dice, towers, cups and trays as watertight STL in millimeters (a standard D6 is 16 mm)

BUILDING
  build.bat uses Visual Studio Build Tools (found with vswhere) or g++. Raw C++17 and Vulkan, no external libraries;
  vulkan-1.dll is loaded at runtime. Shaders are recompiled if the Vulkan SDK is installed, otherwise src\spv is used.
  If obj\autotest exists the build also runs the self test (pictures and logs in test_results\), only one part if the
  file says "theme", "looks", "shapes", "cam" (camera, throws, any-number dice), "matter" (how materials behave), "odd"
  and "oddroll" (odd dice), "tune" (trims their feet again and writes src\feet.h; takes an hour, and is needed after
  changing how dice roll; "tune D13 D19 ." does only those) or "even" (fairness) or "styles" (pills, tops...) or "prism" (D5, D7) or
  "tower" (every kind of tower) or "weird" (strange and impossible dice, other numberings) or "swift" (grain and ms, swift against true), all but the pictures if it says "short".

  src\model.h  dice, lights, props, save format          src\props.h  building towers, cups and trays, placing them
  src\art.h    letters, symbols, engraving               src\phys.h   rolling
  src\vk.h     Vulkan                                    src\stl.h, src\gif.h  3D print mesh, animation
  src\app.h    the studio's state, history, files        src\ui.h     canvas, font, mouse
  src\alchemy.h  the Alchemy theme                       src\panels.h view of the table, keys
  src\grim.h   the Dark fantasy theme                    src\options.h  options menu, colors of the themes
  src\chrome.h the Liquid chrome theme                   src\fonts.h  the typefaces inside the exe
  src\relief.h snake, skull, chalice: modeled as solids, printed as engraving or dots
  src\shapes.h the solids and where the numbers go       src\materials.h  gems and workshop materials
  src\games.h  ready-made games and their rules           shaders\common.glsl  dice, props and lights

  Interface font: Alkhemikal, with T, 7 and 8 redrawn to be easier to read at this size.
  Liquid chrome uses Telemetry and Nebula Soft. Dice can wear Megacorp, Nebula Soft, Quasar Grid, Voidrunner, Synthskin
  and Black ICE. All seven are our own, from the fonts project (..\fonts).
