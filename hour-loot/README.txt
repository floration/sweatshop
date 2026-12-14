HOUR LOOT
=========

A website project (work in progress). Right now this folder holds the art
direction picker: 16 treasure-chest art styles to choose the look from.

  art/chest_styles.html  - the 16 chests, drawn as SVG (open in a browser)
  art/chest_styles.png   - the same sheet rendered to an image
  art/console_styles.html/.png - a wider chest drawn under 16 retro
                           console limits (Atari 2600, NES, Master System,
                           Game Boy, GBC, Game Gear, Mega Drive, SNES,
                           Neo Geo, Virtual Boy, GBA, PlayStation, N64,
                           C64, ZX Spectrum, PICO-8). PSX and N64 use a
                           tiny software 3D renderer (affine textures and
                           dither vs. filtered textures and fog).

Build
-----
Run build.bat. It renders both art/*.html sheets to PNGs with headless Microsoft Edge (or Chrome if Edge is missing) and prints
BUILD OK.
