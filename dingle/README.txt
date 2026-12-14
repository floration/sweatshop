THE DINGLE  -  a survey
=======================

Winter, 1931. The Carrow Reservoir Board has sent you to survey a hollow below the
moor. Hollis will hold the staff. Observe the triangles between the marked stations
and enter everything in the field book.

Play: run dingle_prebuilt.exe (Windows 10/11, any GPU with a Vulkan driver).
Best with headphones, in one sitting, about 30-40 minutes.

CONTROLS
  WASD            walk                     Ctrl / C   crouch
  Mouse           look                     Shift      walk slowly
  Right mouse     hold to sight the theodolite
  Left mouse      (while sighting) take a reading
  Tab             field book  (A / D turn pages)
  E               use: bed, books, stake tags, the instrument
  G               set the theodolite down / pick it up
  F11             fullscreen               Esc        pause / close book

HOW A READING WORKS
  Stand at a stone cairn (a station), hold right mouse, put the crosshair on
  another station's red-and-white pole and click. The bearing, distance and
  depth are entered in your field book. The book works out the triangle for you.
  When the day's six readings are done, go back to the hut and sleep.

PAY ATTENTION
  Everything strange in the game can be checked with the game's own tools:
  the paces between stations, the floor depths, the bearings, the entries in
  the other hand, the book on the table. Nothing is announced.

  The game remembers. It keeps a small field book between runs at
  %LOCALAPPDATA%\TheDingle\fieldbook.txt (stopping counts as an entry too).
  Delete that file to forget.

BUILD
  build.bat finds Visual Studio / Build Tools via vswhere (falls back to g++),
  recompiles shaders\ with glslc if the Vulkan SDK is installed (otherwise uses
  the committed src\spv\*.inc), builds dingle.exe and copies it to
  dingle_prebuilt.exe. Vulkan headers are vendored in vkheaders\.
  If a file named selftest.flag exists, build.bat also runs the game once in
  screenshot mode (dingle.exe --shots) and writes shots\*.png + shots\log.txt.

TECH
  The world is one raymarched fragment shader at reduced resolution
  (auto-scaled to hold the frame rate). Terrain and bare trees are sphere-traced,
  and props (cairns, poles, stakes, hut, Hollis) are intersected analytically.
  Space curvature warps the world (y += K*d^2 from the eye) instead of bending
  rays, so the far land really does rise up and close over you, and collision
  stays exact. The field book and HUD are drawn with GDI into a CPU canvas and
  uploaded as a texture. All sound is synthesized (waveOut). No libraries.

See DESIGN.md for the design, and the changes made after the adversarial review.
