GENRE FONTS
===========
160 original fonts for games: 10 for each of 16 genres, each in 5 cuts
(Regular, Bold, Light, Condensed, Loose), so 800 TrueType files.

  ttf/<genre>/<Font>-<Cut>.ttf    the fonts, ready to install or embed
  specimens/00-overview.png       every font name set in itself
  specimens/<genre>.png           each genre with all 5 cuts
  index.html                      open in a browser to try any text in any font

Genres: Action, Adventure, Fantasy RPG, Horror, Sci-Fi, Cyberpunk, Racing,
Sports, Fighting, Platformer, Puzzle, Strategy, Simulation, Rhythm,
Retro Arcade, Western.

Installing: Regular and Bold share a family (so Ctrl+B works), and Light,
Condensed and Loose each show up as "<Font> Light" and so on.
Character set: printable ASCII (space to ~).

HOW THEY ARE MADE
Every glyph is a hand-written stroke skeleton (src/skeletons.h). Each font is a set of
knobs in src/styles.h: pen (round, square, contrast, broad calligraphy nib, reverse
contrast), how square the curves are, octagon chamfers, width, x-height, slant, slab
or wedge serifs, small caps or all caps, and effects (stencil, inline, hollow outline,
drop shadow, 3D extrude, scan cuts, rough edges, distress, drips, claw marks, waves,
bounce, hand wobble, tapered or spiked ends). Pixel styles snap the skeleton to a cell
grid as solid pixels, LED dots or gapped squares.
fontsmith renders each glyph as a signed field, traces it with marching squares,
simplifies it and writes the TTF tables itself. No libraries.

BUILD
  build.bat   finds Visual Studio Build Tools (or g++), builds fontsmith.exe,
              regenerates ttf/, manifest.tsv and index.html (about 3 seconds),
              then loads every font through Windows GDI+ to check it and draws
              the specimen sheets. Prints BUILD OK.
To add or change a font, edit src/styles.h and run build.bat again.
