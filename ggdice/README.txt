ggdice - a studio for making shiny board game dice

Run ggdice_prebuilt.exe (Windows, any graphics card with Vulkan). Nothing to install.
A .dice file can also be dropped on the window or on the exe.

WHAT IT DOES
  D4, D6, D8, D10, D%, D12, D20 and D30, up to 12 dice in a set, each from 8 to 48 mm. Everything is ray traced: light
  bends through the resin, bounces off flakes of glitter and gold leaf, and throws colored light on the table. The picture
  gets cleaner the longer you leave it alone, then the graphics card goes idle.

  Dice      Body: clear, cloudy or solid resin, or solid metal; twelve patterns, among them circuit, rings, hex mesh and
            data; soft or razor edges; a liquid surface (with metal: liquid chrome); frosting; shimmer; brilliance up to
            diamond; rainbow fire; neon tubes along the edges, and patterns that shine by themselves
            Inside: glitter (also holographic), metal leaf, and a core: pearl, eyeball that watches you, planet, ember,
            liquid metal, reactor
            Numbers: six sci-fi typefaces or any font on your PC, metallic or glowing paint, hollow like a bent neon
            tube, inlaid edge trim. Every side can be a number, pips, text, one of 24 symbols, your own drawing, or blank
  Towers    plain, castle or deco, with a see-through front and a built-in tray if you like. The dice really tumble down it
  Cups      classic, banded or goblet. Shakes the dice and pours them out
  Trays     square, round or hexagon, with their own floor
            All three come in many materials, grow to fit the dice, can be dragged around, and export for 3D printing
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

  "The whole set" sends changes to every die, "Only this die" to the picked one. 36 ready-made looks, 12 of
  them chrome and neon, plus your own. The Book has a whole Y2K set under "Begin a new one".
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
  If obj\autotest exists the build also runs the self test (pictures and logs in test_results\), only the themes if the
  file says "theme".

  src\model.h  dice, lights, props, save format          src\props.h  building towers, cups and trays, placing them
  src\art.h    letters, symbols, engraving               src\phys.h   rolling
  src\vk.h     Vulkan                                    src\stl.h, src\gif.h  3D print mesh, animation
  src\app.h    the studio's state, history, files        src\ui.h     canvas, font, mouse
  src\alchemy.h  the Alchemy theme                       src\panels.h view of the table, keys
  src\grim.h   the Dark fantasy theme                    src\options.h  options menu, colors of the themes
  src\chrome.h the Liquid chrome theme                   src\fonts.h  the typefaces inside the exe
  src\relief.h snake, skull, chalice: modeled as solids, printed as engraving or dots
  src\games.h  ready-made games and their rules           shaders\common.glsl  dice, props and lights

  Interface font: Alkhemikal, with T, 7 and 8 redrawn to be easier to read at this size.
  Liquid chrome uses Telemetry and Nebula Soft. Dice can wear Megacorp, Nebula Soft, Quasar Grid, Voidrunner, Synthskin
  and Black ICE. All seven are our own, from the fonts project (..\fonts).
