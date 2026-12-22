THE SET THAT CONTAINS ALL SETS

16 tilesets, 16 fonts, 16 color palettes, 16 sound effects and 16 instruments for each of 26 console styles
and 6 PC styles:
arcade, nes, snes, n64, wii, ps1, ps2, ps3, psx, gameboy, ds, dreamcast, atari2600, mastersystem, genesis, gba,
virtualboy, saturn, gamecube, xbox, ps4, xboxone, switch, ps5, xboxseries, switch2, and pc_cga, pc_ega, pc_vga,
pc_dos3d, pc_win98, pc_gaming. 2560 pieces in all.

Run thesetthatcontainsallsets_prebuilt.exe to view and edit everything (Windows, nothing to install).
Or open index.html in a browser to look at everything, try the fonts, click the sounds and play the instruments.

PS1 and PSX are the same machine, so they are two different looks here:
  ps1  the clean, bright look of late 90s commercial games
  psx  the grimy lo-fi horror look people make today

The PCs, oldest first:
  pc_cga     early 80s: 4 colors at once, and a speaker that can only beep one note at a time
  pc_ega     late 80s: the 16 classic PC colors, and the first FM sound cards
  pc_vga     early 90s: 256 colors and 8-bit samples
  pc_dos3d   the first shooters: chunky pixels, light that fades in steps, 11 kHz sound effects
  pc_win98   the first 3D cards: smooth textures, baked colored light, lens flares, 16-bit color
  pc_gaming  a new PC with every setting on ultra: ray traced shadows, reflections and bounced light


THE EDITOR

Pick a console on the top row or a PC at the right end of the second row (some names are shortened, point at one to
see all of it), and a kind at the left of the second row. "All 16" shows the whole set; click one to open it.
An orange dot marks anything you have changed. Every change is redrawn or played right away, within that console's limits.

  Tilesets, Level     2D consoles: pick a piece at the bottom, click to place it, right-click to erase it. The level is
                      shared by all 16 sets of that console.
  Tilesets, Room      3D consoles: drag to look, W A S D or the arrows to walk.
  Tilesets, Paint     draw on the sheet itself. Wheel zooms, middle-drag or Space-drag moves, right-click picks a color.
                      B pencil, F fill, I pick, E erase, R restore the original pixels. Drop a PNG on the window to
                      import a sheet you edited somewhere else. The normal, gloss and ORM maps of the consoles that
                      have them can be viewed, not painted.
  Fonts, Text         type anything to see it. The sliders on the right reshape the whole alphabet.
  Fonts, Letters      redraw one letter: click pixels in pixel fonts, drag points in the others.
  Palettes, Edit      click a color to change it, drag it to move it. The picture shows a tileset in only those colors.
                      Recolor tileset redraws that tileset from the palette. Import reads .gpl, .hex and .pal files.
                      The same palettes are under the brush color in Paint (not on Game Boy or Virtual Boy).
  Sounds, Edit        stacked layers. Drag the colored bars to move or stretch them, the sliders change the selected one.
  Instruments, Edit   the same, plus a piano: use the mouse or the keys A W S E D F T G Y H U J K O L P.
  Song                click to place notes, drag right to hold them, right-click to remove them.

  Vary makes a small change to everything, Random makes something new, Reset brings back the original.
  Copy and Paste also work between consoles. Export saves one item as PNG, TTF, GPL or WAV.

  Ctrl+S save     Ctrl+Z undo     Ctrl+Y redo     Ctrl+C, Ctrl+V copy and paste an item
  Space play      Page Up, Page Down previous and next item     Esc back to all 16

Saving rewrites the files of the items you changed in the folder the program is in, and lists your changes in edits.txt.
build.bat reads that file too, so a rebuild keeps them. Delete edits.txt and rebuild to go back to the originals.
The pictures in previews/ only change when you rebuild.


FOLDERS

  <console>/tilesets/          tile sheets (PNG)
  <console>/tilesets/scenes/   an example room or level built from each sheet
  <console>/fonts/             .ttf, a colored glyph sheet .png, and a BMFont .fnt that describes the sheet
  <console>/palettes/          each palette as .gpl, .hex and a .png of swatches
  <console>/sfx/               one-shot WAVs
  <console>/instruments/       a WAV of each instrument on middle C, plus <console>.sf2 with all 16
  <console>/demo.wav           a short song using that console's instruments
  previews/                    contact sheets, and all_consoles_32k.wav with every demo in a row
  tile_layout.json             where each tile sits, for code
  manifest.js                  every name and file path


2D TILESETS (arcade, nes, snes, gameboy, ds, atari2600, mastersystem, genesis, gba, virtualboy, pc_cga, pc_ega,
pc_vga)

One sheet is 256 x 192: 16 columns and 12 rows of 16 x 16 tiles.
  rows 0-2    ground, 47-tile autotile set plus one plain variant
  rows 3-5    structure, same arrangement
  row 6       platforms, slopes and blocks
  row 7       background wall pieces
  row 8       liquids and spikes
  rows 9-11   props and larger scenery

Autotiling: add up the bits of the neighbors that are filled (N 1, NE 2, E 4, SE 8, S 16, SW 32, W 64, NW 128).
Ignore a corner unless both sides next to it are filled. Find the total in terrain_masks in tile_layout.json; its
position in that list is the tile number.

Color limits: NES uses that console's palette with at most 4 colors a tile. Game Boy uses 4 greens. SNES and DS use
15-bit color, arcade 12-bit. Master System has 64 colors, Genesis 512, GBA 15-bit color, Virtual Boy black and 3 reds.
Atari 2600 pixels are twice as wide, and each line of a tile has one of its 128 colors plus black. The editor's Paint
view keeps you to the right colors there, but does not enforce the wide pixels or the one color a line.
pc_cga sheets use 4 colors in all: a free background plus one of the card's fixed sets of three. pc_ega sheets use the
16 standard colors, pc_vga sheets up to 256 out of 262144. Paint only limits you to colors the card knows, so keep an
eye on how many different ones you use.


3D TILESETS (n64, wii, ps1, ps2, ps3, psx, dreamcast, saturn, gamecube, xbox, ps4, xboxone, switch, ps5, xboxseries,
switch2, pc_dos3d, pc_win98, pc_gaming)

One sheet is 8 x 4 textures: floors, walls, ceiling, trims, door, crate, barrel, ground, liquid, fence, foliage and so
on. The order is in tile_layout.json. The fence, foliage and decal have transparency.
  n64                 32 px a texture, 15-bit color
  ps1, psx, saturn    64 px, 16 colors a texture
  pc_dos3d            64 px, 256 colors for the whole sheet and its room
  wii, ps2, dreamcast, gamecube, pc_win98
                      128 px
  xbox                128 px, plus _normal.png and _gloss.png sheets
  ps3                 256 px, plus _normal.png and _gloss.png sheets
  switch              128 px, hand painted, shown with cel shading and ink outlines
  ps4, xboxone, ps5, xboxseries, switch2, pc_gaming
                      256 px, plus _normal.png and _orm.png sheets
_orm.png is the usual physically based layout: red is occlusion, green is roughness, blue is metal.
Real games on the modern machines use much larger textures. These stay at 256 px to keep the pack downloadable.
The example rooms of ps5, xboxseries, switch2 and pc_gaming are ray traced: soft shadows and real reflections. In the
pc_gaming rooms light also bounces, so a red wall tints the floor next to it.


FONTS

Every font covers the 95 printable ASCII characters. The fonts of the 2D consoles listed above are pixel fonts: use
them at the size index.html shows (or 2x, 3x...) with smoothing off. The others scale to any size.
Some are capitals only; their lowercase keys give capitals.


COLOR PALETTES

Every color is one that console can really show. The .gpl files open in Aseprite, GIMP, Krita and Inkscape.
  gameboy                              4 colors, dark to light, in different tints
  virtualboy                           4 brightnesses of red, dark to light
  atari2600                            8 of its 128 colors
  nes                                  13 colors: one shared, then 4 groups of 3, what a background can use at once
  pc_cga                               4 colors: a background and one of the fixed sets of three
  arcade, snes, n64, ps1, psx, ds,
  mastersystem, genesis, gba, saturn,
  pc_ega                               16 colors: one dark, then 5 ramps of shadow, color, highlight. The pc_ega ones
                                       draw on all 64 colors later EGA modes could pick from
  wii, ps2, ps3, dreamcast,
  gamecube, xbox and all newer ones    32 colors: dark, light, then 6 ramps of 5 shades
previews/<console>_palettes.png shows each one on a scene.


INSTRUMENTS

The .sf2 loads in any SoundFont player or DAW. Programs 0-15 are the 16 instruments and bank 128 is a drum kit.
The jobs are the same on every console, so a song can be moved from one to another:
  0 lead       1 second lead   2 bass    3 pad      4 keys or pluck   5 bell     6 stab   7 strings
  8 voice      9 special      10 kick   11 snare   12 hat            13 cymbal  14 tom   15 percussion
Many of the psx instruments are out of tune on purpose. So are the atari2600 ones: that chip can only divide its clock
by whole numbers, so most notes land a little sharp or flat.
The pc_cga demo song fakes chords and drums on a one-note speaker by switching between the parts 70 times a second.


BUILDING

Run build.bat on Windows. It needs Visual Studio Build Tools or MinGW g++, nothing else.
It compiles two C++17 programs from src/: the generator, which draws and synthesizes everything from scratch and checks
the result, and the editor (Win32 and GDI, no libraries), which it tests off screen. Then it prints BUILD OK.
It DELETES and rewrites the 32 console and PC folders. Changes saved in the editor survive that, because they are in
edits.txt. Files you put in those folders yourself do not.

  src/themes.h      the 512 tileset recipes
  src/fonts_data.h  the 512 font recipes
  src/palettes.h    the 512 palettes, and the code that shades, recolors and saves them
  src/audio_data.h  the sound, instrument and song recipes
  src/tiles.h, font.h, audio.h, main.cpp   the code that uses them
  src/edits.h       reads, checks and writes edits.txt
  src/editor.cpp, ui.h, editor_test.h      the editor, its widgets and its tests

All art, fonts and sounds are original. The console names only describe the style. Not affiliated with any console maker.
