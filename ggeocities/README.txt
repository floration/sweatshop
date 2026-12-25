GGEOCITIES
==========
Rolls a wall of 100 random 90s web page gifs. Every one is drawn from scratch,
nothing is downloaded or sampled. The subjects come from any era, the gif
technology does not: it stops at 1998.

Run ggeocities_prebuilt.exe. Windows, no install.

THE WALL
  Space or ROLL 100    new wall
  Backspace / Ctrl+Z   back to the previous wall (keeps 12)
  Left click           open a gif's knobs
  Right click          keep a gif: it survives the next rolls
  Wheel, PgUp, PgDn    scroll
  Z                    1x or 2x
  P                    page background: stars, black, white, gray, a rolled tile
On the left: which styles and kinds are in the dice (right-click one for only
that), your own words separated by commas, and the tech limits.

ONE GIF
  R                    reroll it
  S                    save it to gifs\
  Ctrl+C               copy the file, then paste it into Discord or a folder
  K                    keep it
  Esc                  close the knobs
Every knob: click for the picker, scroll to flip through, the die rolls only
that knob, the box locks it. The picker shows your gif with every choice, moving.
Type to search, Enter takes the first match, Esc closes it. Motifs also have
category buttons. "Roll a wall like it" makes a wall of relatives; locked
knobs never change.

"Save as web page" writes the wall and an index.html to pages\, in the HTML of
the day. Put your own .ttf or .otf files in fonts\ next to the program and they
show up in the font list.

WHAT IS IN IT
  48 styles     homepage 96, construction, acid, brutalist, Y2K, aero, vaporwave,
                memphis, rave, goth, hacker, metalheart, swiss, risograph,
                psychedelic, neo tribal, bling, kidcore, win95, coffeehouse,
                scene, glitch, bauhaus, weirdcore, office clipart, 8-bit, zine
                punk, atomic age, mystic, kawaii, infomercial, motorsport,
                cyberpunk, steampunk, medieval, western, tiki, art deco, pop art,
                dreamcore, cottagecore, varsity, casino, christmas, halloween,
                nautical, lab, tropical house
  22 kinds     word art, 3D letters, clipart, 3D object, sticker, badge, picture,
                poster, 88x31 button, 468x60 banner, blinkie, stamp, divider, hit
                counter, popup, bullet, tiling background, loading bar, web ring,
                avatar, ticket, trading card. Most have several layouts.
  452 animated motifs in 16 categories, 17 ways to arrange one or two of them
  and 11 ways to color them. 61 fills, 80 backgrounds, 46 solids in 29 materials,
  219 palettes, 95 fonts, plus borders, extras, motions and letter shapes.

THE TECH, AS IT WAS
  GIF89a, one global palette of 2 to 256 colors, or the web-safe 216, the 16
  Windows colors, grays, 1-bit, or the colors of an old home computer. LZW.
  Transparency is on or off per pixel, with the fringe you got from a wrong matte
  if you want it. Eight dithers. 1 to 24 frames at 1 to 25 per second.
  Weight limit: 4 to 50 KB. A gif that is too heavy loses its dither, then
  colors, then every other frame, until it fits. Load times are for 28.8k.

BUILD
  build.bat finds the Visual Studio Build Tools (or g++) and prints BUILD OK. No
  libraries. The fonts in assets\fonts are from ..\fonts plus Determination.
  src\styles*.h  the styles, one row of plain text each; copy one to add one
  src\clip*.h    the motifs; motifs.h is the list with their categories
  src\draw.h     fills, backgrounds, flames, lettering (more in fills2.h, bgs2.h)
  src\solid.h    3D (more in solids2.h)
  src\gen.h      recipes, dice, layouts (more in kinds2.h)
  src\gif.h      palettes, dither, the encoder
  src\app.h      the program
  If obj\autotest exists the build also runs a self test (all, or any of: motifs
  arr layouts borders extras motions letters ptypes newkinds zoomfx fills bgs
  solids kinds styles strip files ui) and puts pictures and a log in
  test_results\.
