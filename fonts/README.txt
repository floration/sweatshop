GENRE FONTS
===========
160 original fonts for games: 10 for each of 16 genres, each in 5 cuts
(Regular, Bold, Light, Condensed, Loose), so 800 TrueType files.

  ttf/<genre>/<Font>-<Cut>.ttf    the fonts, ready to install or embed
  specimens/00-overview.png       every font name set in itself
  specimens/<genre>.png           each font's full alphabet and all 5 cuts
  index.html                      open in a browser to try any text in any font

Genres: Action, Adventure, Fantasy RPG, Horror, Sci-Fi, Cyberpunk, Racing,
Sports, Fighting, Platformer, Puzzle, Strategy, Simulation, Rhythm,
Retro Arcade, Western.

Installing: Regular and Bold share a family (so Ctrl+B works), and Light,
Condensed and Loose each show up as "<Font> Light" and so on.
Character set: 219 characters. ASCII, the accented letters of Western European
languages, fractions, curly quotes, dashes, currency and (c) (r) TM.
Some display fonts are all caps or small caps: lowercase keys give capitals.

HOW THEY ARE MADE
Every glyph is a hand-written stroke skeleton (src/skeletons.h, src/glyphs.h), with
separate hand-drawn alphabets for blackletter, runic, techno, starship and pixel
fonts (src/alternates.h, src/bitmaps.h). src/styles.h lists the 160 fonts: each picks
an alphabet, a pen, proportions, stroke ends or serifs, and finishing effects.
fontsmith renders each glyph as a signed field, traces it, fits quadratic curves and
writes the TTF tables itself. No libraries.

Type design rules it follows:
  - round letters overshoot the baseline and cap line so they look the same height
  - horizontals are thinner than verticals, and strokes thin out where they join
  - strokes end flat with sharp mitred corners unless the font is meant to be soft
  - Bold gets wider as it gets heavier; crowded letters (M W & @) are drawn lighter
  - Condensed is redrawn with straighter sides, not squeezed
  - side spacing comes from each letter's shape: straight sides get most, round less
  - kerning pairs (AV, To, Ty...) are measured from the shapes, in GPOS and kern tables
  - all 5 cuts of a font share the same line height

BUILD
  build.bat   finds Visual Studio Build Tools (or g++), builds fontsmith.exe,
              regenerates ttf/, manifest.tsv and index.html, then loads every font
              through Windows GDI+ to check it and draws the specimen sheets.
              Takes under half a minute. Prints BUILD OK.
To add or change a font, edit src/styles.h and run build.bat again.
