FONTS
=====
260 original fonts, each in 5 cuts (Regular, Bold, Light, Condensed, Loose), so
1300 TrueType files: 10 for each of 16 game genres, and 100 for anything, sorted
into 10 looks.

  ttf/<group>/<Font>-<Cut>.ttf    the fonts, ready to install or embed
  specimens/00-overview.png       every genre font's name set in itself
  specimens/00-overview-looks.png the same for the 100 fonts for anything
  specimens/<group>.png           each font's full alphabet and all 5 cuts
  index.html                      open in a browser to try any text in any font

Genres: Action, Adventure, Fantasy RPG, Horror, Sci-Fi, Cyberpunk, Racing,
Sports, Fighting, Platformer, Puzzle, Strategy, Simulation, Rhythm,
Retro Arcade, Western.
Looks: Clean Sans, Serif, Slab and Typewriter, Script (lowercase letters join up),
Rounded, Art Deco, Tall and Narrow, Textured, Ornamental, Pixel and Dot.

Installing: Regular and Bold share a family (so Ctrl+B works), and Light,
Condensed and Loose each show up as "<Font> Light" and so on.
Character set: 219 characters. ASCII, the accented letters of Western European
languages, fractions, curly quotes, dashes, currency and (c) (r) TM.
Some display fonts are all caps or small caps: lowercase keys give capitals.

EFFECTS
196 animated text effects that work with any of the fonts.

  effects.html                    open in a browser: type text, pick a font and cut,
                                  click an effect to enlarge it, then save a PNG with a
                                  transparent background, save a 24-frame sprite sheet,
                                  or copy the shader. effects.html#gold=Hello links to one.
  effects/*.gif, 00-all*.png      previews
  effects/shaders/<effect>.frag   one standalone GLSL ES 3.00 shader per effect

Elements:          fire ice magma water storm smoke slime sand moss snow aurora bubbles
Materials:         gold chrome rust diamond stone wood glass holofoil steel marble
                   leather candy
Light and digital: neon laser hologram arcane galaxy godrays glitch arcade pixels
                   datarain vhs blueprint
Horror and fun:    blood ghost slashed shadows comic jelly longshadow extrude sticker
                   rainbow chalk speed
Motion:            wave bounce shake typewriter flip popin swing drop slam ticker
                   heartbeat scramble
Explosions:        blast shatter letterbombs fireworks confetti vaporize blackhole
                   shockwave splat supernova crumble balloon
Colors:            sunset colorcycle tiedye camo heatmap oilslick disco rgbedge police
                   cottoncandy watercolor paintbox
More fire:         bluefire witchfire shadowflame dragonfire inferno burnaway embers
                   fireballs candles sparkler hotiron ringfire
Weather, nature:   rain fog autumn blossom grass vines daybreak ripples tornado deepsea
Food:              chocolate donut pizza watermelon icecream cheese honey gummy soda
                   gingerbread
Patterns:          polkadots plaid zebra leopard checkers parquet opart argyle maze
                   circuit
Craft:             knitted crossstitch papercut crayon graffiti inkstamp sketch quilt
                   mosaic felt
Gems:              ruby emerald amethyst opal pearl obsidian copper carbon mercury
                   rosegold
Screens:           handheld dither terminal scope radar deadchannel wireframe loading
                   nightvision cmyk
Magic and space:   portal magiccircle warpspeed fairydust forcefield plasma eclipse
                   constellation comet poison
Letter moves:      spinner domino stretch zoomwave peek shuffle dance magnet slots
                   leapfrog
Reveals:           curtain iris blinds inkdrop outline focus doors spraypaint filling
                   zipper
Moods:             hearts spotlight lavalamp mirror bats cobweb rave jackpot equalizer
                   fairylights
Motion, Explosions, Letter moves and Reveals restart every 2.4 seconds: start uTime at 0 to play one once.

Using a shader in a game: render the text to a signed distance texture (distance to
the letter edge in cap heights, positive inside), draw a quad larger than the text,
pass vP in cap heights (0 = baseline, 1 = cap line) and set the uniforms described at
the top of the file. The output is premultiplied: blend ONE, ONE_MINUS_SRC_ALPHA.
Shaders that use ltr() move letters one by one. They also need uN and uL, and a texture
with the letters set 0.6 cap heights further apart (the file header explains it).
All effects live in src/fx.glsl and src/fx2.glsl to fx4.glsl. src/fontfx.cpp compiles those same
files as C++ to draw the previews. A new effect needs a "//@" header (ending in |L if it
uses ltr) and an entry in FNS in fontfx.cpp.

HOW THE FONTS ARE MADE
Every glyph is a hand-written stroke skeleton (src/skeletons.h, src/glyphs.h), with
separate hand-drawn alphabets for blackletter, runic, techno, starship, script, art
deco, unicase and pixel fonts (src/alternates.h, src/alternates2.h, src/bitmaps.h).
src/styles.h lists the genre fonts and src/styles2.h the other 100: each picks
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
  build.bat   finds Visual Studio Build Tools (or g++), builds fontsmith.exe
              and fontfx.exe. If the font sources changed it regenerates ttf/,
              manifest.tsv and index.html, loads every font through Windows GDI+ to
              check it and draws the specimen sheets. Then it draws the effect previews,
              writes the shaders and effects.html, and compiles every shader in headless
              Edge or Chrome if there is one. About a minute. Prints BUILD OK.
To add or change a font, edit src/styles.h or src/styles2.h and run build.bat again.
