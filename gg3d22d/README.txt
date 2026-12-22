GG3D22D
=======
Turns 3D models into 2D game sprites. Three tabs, each with its own model, animations and
settings:

  Main            the Sprite Baker from ../experiments: a rigged character plus animation
                  files become 4/8/16/32-direction sprite sheets.
  2D Viewmodels   first-person arms and guns become screen-ready 2D viewmodel sheets, like
                  the pre-rendered guns in late-90s shooters.
  Inventory Items many models at once, all turned the same way, become matching item icons.

Run gg3d22d_prebuilt.exe. It is a single file and works offline. It uses the WebView2
runtime that comes with Windows 10 and 11; without it, the app opens in an Edge window.


THE WINDOW
----------
Left    Source and View: what goes in, and where the camera sees it from.
Middle  Live preview, playback, animation table, log.
Right   Look and Output: canvas, light, pixel art, files, and the Bake buttons.
Click a group title to fold it. Files can be dropped anywhere in the window. Settings are
remembered between runs; models are not.


SETTINGS (top right)
--------------------
Theme   Charcoal, Midnight, Jungle, Black, Light or Gray 95, or pick your own background,
        panel, text and accent colors.
Font    Determination, Minecraftia, W95font, MS Sans Serif, any font installed on the PC,
        or a font file. Text size 8 to 24; the layout scales with it.
Changes show right away and are remembered. They never affect baked files.


2D VIEWMODELS
-------------
1. Load a model (FBX / GLB / GLTF). Any of these work:
     arms + gun in one file     the usual viewmodel export
     just a gun                 it is auto placed at the bottom right
     a whole character          cut down to its arms, with the eye at its head
   "Load sample rifle" gives you something to play with.
2. Add animation files, one per action. No animations? Pick a built-in move (still, idle
   sway, walk bob, fire kick, draw, holster) and press Add move.
3. Place the gun in the preview:  drag = move, Shift+drag = rotate, wheel = distance.
4. Bake to folder or ZIP.

Weapon in hand      attach a separate gun file to a hand bone, then move/rotate/scale it.
                    The gun file's own animations are not used.
Hide parts          arms only, single meshes, or single bones.
First-person camera horizontal FOV, which bone or object the eye sits on, whether it
                    follows that through the animation, model axes, near clip.
Gun placement       offsets in % of gun size, pitch/yaw/roll, scale, left-handed mirror,
                    auto place.
Muzzle & shells     the muzzle is found by itself (barrel tip) or taken from an object in
                    the file. Muzzle flash can light the gun, or light it and draw a flash.
                    The Flash column sets how many frames of each animation get it.
Game res            above the preview: 320x200 up to 3840x2160, or type your own. "Stretched
                    to 4:3" is for 320x200-style pixels. Each res keeps its own FOV, gun
                    placement and muzzle nudge until another model is loaded. Bakes use the
                    picked res; change the name between bakes to keep more than one.
Sheet               keep full screen frames, or trim to the gun (per animation, or one box
                    for all). Frames wrap into rows; 0 columns = automatic.


INVENTORY ITEMS
---------------
1. Add models (FBX / GLB / GLTF), as many at once as you like, or drop them in the window.
   "Load sample items" gives you something to play with.
2. Pick the icon size above the preview.
3. Turn them all together:  drag = turn, Shift+drag = move, wheel = zoom. Or use the
   sliders and the angle buttons.
4. Rename or untick items in the table, then bake.

Size                "Each fills its slot" scales every item to fit. "True relative size"
                    uses one scale for all, so a key stays smaller than a sword. That needs
                    models made in the same units.
Perspective         0 = flat.
Models with a skeleton are shown in their rest pose; animations are not used.

Output: <your folder>/output/<set name>/
  icons/<item>.png    one transparent PNG per item
  <set name>.png      all icons in one sheet
  metadata.json       name and sheet position of every icon, plus settings
  contact_sheet.png   every icon with its name


MAIN
----
Same settings and output as the original: directions, elevation, facing offset, framing,
padding, zoom, sprite size, supersampling, shading, pixel art, palette, root motion.
New: a Reflections slider (0 = as before), for GLB models with metal that renders black.


LIGHT BOX (all tabs, in the right panel)
---------
A small 3D view with the model in the middle. Add up to 12 lights and put them anywhere.
  Drag a light          moves it in the plane you are looking at
  Shift+drag            moves it nearer or farther
  Drag empty space      looks around; 3/4, Front, Side and Top are fixed views
Point shines in every direction and gets stronger up close. Spot is a cone aimed at the
middle of the box. Sun is even light from one direction. Each has a color, power, on/off box
and exact X, Y, Z (% of the box: right, up, toward the viewer).
"key" is the Key light from "Shading & light"; dragging it changes Key angle. For only your
own lights, set Ambient, Key light and Reflections to 0. "Unlit" shading ignores all lights.
Every tab keeps its own lights between runs; "Use in all tabs" copies them over the others.
Lights stay put while a character turns through its directions, so every direction is lit
from the same side. In Inventory Items every item gets the same lights; the box shows the
first one. There are no cast shadows. The lights used are saved in metadata.json.


POST PROCESS (all tabs, in the right panel)
------------
Color changes on the finished render, before palette and outline. Each tab keeps its own.
  Brightness, Contrast, Midtones, Shadows, Highlights, Saturation, Hue shift, Warmth, Sharpen
  Posterize          shades per color channel, 0 = off
  Palette strength   100 = only palette colors, lower = closer to the original colors
  Dither             checkered blending between palette colors or posterize steps
  Max colors         use only the most used colors of the chosen palette, 0 = all
Untick Enabled to compare with the untouched picture. Settings are saved in metadata.json.


PALETTES (all tabs, under "Pixel art & palette")
--------
Made from the model   4 to 256 colors picked from the baked frames.
Ready-made            PICO-8, DB16/DB32, Endesga, AAP, Arne, NES, Game Boy, C64, CGA, VGA and
                      more. Every pixel, outline included, becomes the closest palette color.
The name and colors are saved in metadata.json. To add one, put a GIMP .gpl file in
assets/palettes and run build.bat. Credits are in those files.


OUTPUT
------
<your folder>/output/<name>/
  idle.png, fire.png ...   one sheet per animation
                             Main: rows = directions, columns = frames
                             Viewmodels: frames left to right, then down
  frames/<anim>/...        every frame as its own PNG
  metadata.json            timing, sheet coordinates and pivot for every frame, plus settings
  preview.gif, previews/   GIFs
  contact_sheet.png        every frame at a glance
  qc_report.txt            quality checks

To draw a viewmodel frame in a game: copy (x, y, w, h) from the sheet to the screen at
(screenX, screenY). Those, and the per-frame muzzle and eject points, are in pixels of the
chosen game screen. Frames with a baked flash have "muzzleFlash": true.


BUILD
-----
build.bat finds Visual Studio (or its Build Tools), falls back to g++, builds gg3d22d.exe,
runs the self test and copies the result to gg3d22d_prebuilt.exe. The test runs in ten
off-screen windows at once and leaves screenshots in test_results\. "build.bat notest"
skips it.

src/main.cpp      window, folder dialog, loopback file server
src/webview.h     WebView2 hosting without the SDK
web/              the app: state, rig, render, viewmodel, bake, encode, app (UI),
                  items (inventory tab), lights (light box), post (color sliders),
                  look (themes and fonts), selftest, palettes (made by tools/mkpalettes.ps1)
web/vendor/       three.js 0.160.0 (MIT license, see LICENSE there)

Stack: C++17 / Win32 shell around the original JavaScript + three.js baker, so the FBX and
GLTF loading and the baked results stay the same as before.
