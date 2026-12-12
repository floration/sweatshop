SEAN GOOCHIE'S PRO GRAPPLER 2
=============================

First-person PSX-style skate/grind game. Each level is a hand-made area on an infinite concrete
plane in black fog; past it, random ledges/rails/buildings/walls/ramps/vents/loops go on forever.

MENUS
  Main menu: CAREER, FREESTYLE, EXTRAS, OPTIONS, EXIT. Freestyle unlocks at 3 career goals, Extras
  at 12 (they show a padlock until then).
  Career -> level select: an ortho city map with a CRT TV for each level. Locked levels show TV
  static and a "?" title. The right panel shows a rotating 3D preview, goals and your best run.
  The shop (the little shop with a deck on the roof) sells stat upgrades: speed, accel, jump, spin,
  balance (5 levels each). The stop sign goes back to the main menu.
  Levels: CONCRETE PLAZA, ROOFTOPS (3 goals), COASTER YARD (7), WALL CITY (11), THE LOOP (16).
  Career runs last 2 minutes. Each level has 5 goals (high/pro/sick score, collect the floating
  S-K-A-T-E letters, plus things like land a 720, grind 60m, x10 combo, 2s wallride); each pays cash.
  Freestyle: same levels, no timer, no goals.
  Test level (main menu): empty plane with a ledge, rail, ramp, vent, wall, a loop rail and a
  floating, tilted, spinning UV-checker cube whose faces are single quads (raw affine warping).
  Extras: moon gravity, turbo, perfect balance, endless wallride, no fog, max PSX.
  Options: debug box, fullscreen, affine warp, dither, reset career (press twice).
  Progress is saved to grappler_save.cfg next to the exe.
  Menus: arrows/WASD move, Enter/Space select, Esc back.

TRICKS AND COMBO
  Every trick (each grind, wallride, vent launch, and each 180/360/540/720... spin) adds +1 to the
  combo multiplier, which starts at 1x. Touching the ground banks the combo (points x multiplier)
  into your score and resets it to 1x. Spins count when you land, grind or wallride (30 degrees of
  slack). Grind distance and wallride time add points too.
  Ramps boost you past the max speed (to "ramp boost" x move speed) until you touch ground again.
  Vents launch you straight up ("vent height"); the ones next to the buildings get you onto the roofs.

Run grappler_prebuilt.exe (needs a Vulkan 1.3 graphics driver).

CONTROLS
  (auto)      you roll forward on your own
  W           push: speed up to the "push speed"
  A / D       turn left / right (in the air: spin, and steer a bit by "air steer")
  S           brake to a full stop (hold to stay stopped, let go to roll again)
  Space       jump
  Q / E       (air) spin left / right at 3x turn speed ("air spin")
  Space (air) lock onto the nearest edge or rail and grind it; if there's none but a wall is right
              beside you, wallride it. Buffered briefly, so you can press it a little early. The edge
              that will be grabbed glows and "SPACE: GRIND" / "SPACE: WALLRIDE" shows.
  A / D (grinding) balance, THPS2 style: the meter's needle tips further the further it leans and
              wobbles more the longer you grind; push it back the other way. Past the end you bail
              and lose the combo.
  W,S or S,W (air) up then down queues a MANUAL, down then up a NOSE MANUAL: you land into it and the
              combo keeps going. W / S balance it (vertical meter); jump out of it to continue.
  Tab         hold to show the level's objectives
  Space (grinding) hop off. Hold A or D while hopping to hop to that side.
  Space (wallriding) with no turn held: jump up along the wall keeping your speed, drifting off it
              only slightly, so you can press Space at the top to grind the roof edge. Holding A or D:
              kick off away from the wall.
  S (grinding) slow the grind down
  Backspace / F5  respawn
  F2          free cam on/off: WASD fly, Q/E (or Ctrl/Space) down/up, Shift fast, arrows or hold
              right mouse to look. The skater and the career timer pause while it's on.
  F11 or Alt+Enter  fullscreen
  F12         screenshot (1280x720 PNG into shots\). "grappler.exe --shots" renders a tour of the
              menus and levels into shots\ and quits; build.bat does that once if shots.req exists.
  Esc         pause (resume / restart / level select / main menu)

DEBUG BOX (top right, while skating)
  F1          show / hide (off by default, also in Options)
  Up / Down   pick a setting
  Left/Right  change it (Shift = x10 steps, Ctrl = x0.1 steps)
  R           reset the selected setting, F3 resets all
  Settings: move speed, push speed, accel time, turn speed, brake time to full stop, roll friction,
  jump height, gravity, air steer, air spin, grind lock range, grind hop height, grind friction,
  rail gravity, wallride time, wallride gravity, vent height, ramp boost, fog start,
  fog distance, FOV, affine warp (0 = perspective-correct, 1 = full PS1 warping), vertex jitter
  (size of the pixel grid vertices snap to), dither on/off.
  Settings are saved to grappler.cfg next to the exe.

LOOK
  The 3D scene renders at 428x240 and the UI at 640x360; both are scaled up with nearest filtering.
  Textures are 64x64 with a 16-colour (4-bit) palette each, ordered-dithered when generated.
  Affine texture mapping: the vertex shader outputs (uv * w, w) and the fragment shader divides
  them, which cancels perspective correction (faces are subdivided into ~1.5m pieces like PS1 games
  did). Vertices snap to the 428x240 pixel grid in clip space ("vertex snap" 1 = one pixel, 0 = off),
  lighting is per-vertex, and the fog is black. Dithering is a post-process on the scene: a 4x4
  Bayer value is added to each pixel and every channel is quantized to 32 levels (15-bit colour).

BUILDING
  Run build.bat. It finds Visual Studio / Build Tools via vswhere (falls back to g++), builds
  grappler.exe and copies it to grappler_prebuilt.exe. Raw C++17 + Vulkan, no libraries:
  vulkan-1.dll is loaded at runtime, headers are vendored in vkheaders/. If the Vulkan SDK's glslc
  is installed the shaders in shaders/ are recompiled into src/spv/*.inc (SPIR-V embedded in the
  exe); otherwise the committed .inc files are used.
