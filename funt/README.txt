FUNT
====

A funny image editor. Give it any picture and it does the strangest, most niche
things to it: 110 effects, every one randomised so clicking twice never gives the
same result.

FUNT ORIGINALS (yellow with a pink * at the top of the list): effects that don't
imitate anything, just made-up rules about how pixels behave.
  Gerrymander        pixels hold an election in badly drawn districts
  Pixels Go Home     every pixel walks to where its colour mostly lives
  Gossip             colours spread to neighbours and drift with each retelling
  Lonely Pixels      the misfits leave and form a support group in the corner
  Mediocrity         average pixels go fully average, odd ones get odder
  Redistribution     the brightest pixels give their brightness to the darkest
  Shy                the picture hides off the edge of the frame
  Amnesia            boring bits are forgotten and remembered wrong
  Evaporate          bright pixels boil off upward
  Echo Chamber       pixels only listen to pixels that agree with them
  Hourglass          the picture drains through the middle into a pile
  Four Seasons       a year passes from left to right
  Colour Census      a census report on the picture's colours
  Tidied The Drawer  cut into tiles and put away sorted by colour
  Wandering Tiles    some tiles grew legs and left
  Heavy Cloth        hung up to dry, the dark parts sag
  Pixel City         every pixel is a building, brightness buys floors

Some of what's in there: Deep Fry, Pixel Sort, Heavy Darkness (dark pixels sink),
Teletext, Cross Stitch, Stained Glass, Googly Eyes, Knitwear, Brickify, Little
Planet, Velvet Oil Painting, Thermal Camera, Night Vision, Fax From 1994,
Photocopy x9, VHS Tape, Topo Map, Rorschach, Sunday Comics (misregistered CMYK
halftone), Dashboard Melt, Bee Stings, Alphabetize (every pixel sorted by colour),
Self Mosaic, Droste, ASCII, Termites, Opened In Notepad (byte corruption), Cubism,
Impressionism, Spaghettify, Toast, Watchers, Seam Carve, Sliding Puzzle, Dot
Matrix, Microwaved, Censored, Motivational Poster, Enhance, Gingerbread, Magic Eye
(a real autostereogram), CRT Close-up, Mugshot, Wanted Poster, Polaroid, Trading
Card, Subtitles, Front Page News, Drawn With A Mouse, 2009 HDR Photo, Tiny Model
Town, Trail Cam, CCTV, Blueprint, Chalkboard, Banknote, Jigsaw, Cracked Screen,
Spreadsheet, Ridgelines, Film Reel, Sprinkles, Fuse Beads, Haunted, Green Screen
Fail, Dial-Up, Word Salad, Moss and more.

Just run funt_prebuilt.exe. It opens with a demo picture so you can start ruining
things straight away.

Controls
--------
  Click an effect in the list     apply it (stacks on top of what's there)
  Drag a file onto the window     open it (png, jpg, bmp, gif, tiff, webp/heic if Windows has the codec)
  Ctrl+O / Ctrl+S                 open / save (png, jpg or bmp)
  Ctrl+V / Ctrl+C                 paste a picture (or a copied file) / copy the result
  Ctrl+Z / Ctrl+Y                 undo / redo (24 steps)
  Space or R                      random effect
  X                               CHAOS: 3-5 random effects in a row
  Hold Tab                        peek at the original
  Mouse wheel, Up/Down            scroll the effect list
  You can also pass a picture on the command line: funt.exe photo.jpg

Big pictures are shrunk to 1400 px on the long side so the effects stay quick.

Building
--------
Run build.bat. It finds Visual Studio / Build Tools through vswhere (falls back to
g++), builds funt.exe and copies it to funt_prebuilt.exe.

Stack: plain C++17 and Win32, no external libraries. Pictures load and save through
WIC (Windows Imaging Component, part of Windows). The window is drawn in software
and shown with GDI. Not a game, so no Vulkan here.

The text uses "Highwaist", FUNT's own hand-drawn 5x7 pixel font (src/font.h): every
crossbar and joint sits high on row 2, and fancy text gets a glossy top, an outline
and letters that hop.

Developer self test: create an empty file called selftest.on next to build.bat and
the build also runs "funt.exe --selftest test_out", which renders every effect into
contact sheets (test_out/sheet*.png), a UI screenshot and a font sheet, and logs
timings. You can give it your own picture: funt.exe --selftest outdir photo.jpg
