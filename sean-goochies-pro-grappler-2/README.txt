SEAN GOOCHIE'S PRO GRAPPLER 2
=============================

First-person PSX-style skate/grind prototype. Infinite concrete plane in black fog, with ledges,
rails and boxes to grind (a hand-placed set around the spawn, then random ones forever).

Run grappler_prebuilt.exe (needs a Vulkan 1.3 graphics driver).

CONTROLS
  (auto)      you roll forward on your own
  W           push: speed up to the "push speed"
  A / D       turn left / right (in the air: spin, and steer a bit by "air steer")
  S           brake to a full stop (hold to stay stopped, let go to roll again)
  Space       jump
  Space (air) lock onto the nearest edge and grind it (buffered briefly, so you can press it a
              little early). The edge that will be grabbed glows and "SPACE: GRIND" shows.
  Space (grinding) hop off. Hold A or D while hopping to hop to that side.
  S (grinding) slow the grind down
  Backspace / F5  respawn
  F11 or Alt+Enter  fullscreen
  Esc         quit

DEBUG BOX (top right)
  F1          show / hide
  Up / Down   pick a setting
  Left/Right  change it (Shift = x10 steps, Ctrl = x0.1 steps)
  R           reset the selected setting, F2 resets all
  Settings: move speed, push speed, accel time, turn speed, brake time to full stop, roll friction,
  jump height, gravity, air steer, grind lock range, grind hop height, grind friction, fog start,
  fog distance, FOV, affine warp (0 = perspective-correct, 1 = full PS1 warping), vertex jitter
  (size of the pixel grid vertices snap to), dither on/off.
  Settings are saved to grappler.cfg next to the exe.

LOOK
  The 3D scene renders at 428x240 and the UI at 640x360; both are scaled up with nearest filtering.
  Textures are 64x64 with a 16-colour (4-bit) palette each, ordered-dithered when generated.
  Affine texture mapping is done like
  https://www.pixelwolf.net/blog/recreating-ps1-affine-texture-warping-glsl/ (noperspective UVs),
  with faces subdivided into ~1.5m pieces like PS1 games did. Vertices snap to the low-res pixel
  grid, output is dithered down to 15-bit colour, and the fog is black and per-vertex.

BUILDING
  Run build.bat. It finds Visual Studio / Build Tools via vswhere (falls back to g++), builds
  grappler.exe and copies it to grappler_prebuilt.exe. Raw C++17 + Vulkan, no libraries:
  vulkan-1.dll is loaded at runtime, headers are vendored in vkheaders/. If the Vulkan SDK's glslc
  is installed the shaders in shaders/ are recompiled into src/spv/*.inc (SPIR-V embedded in the
  exe); otherwise the committed .inc files are used.
