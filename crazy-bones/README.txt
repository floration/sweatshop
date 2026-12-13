CRAZY BONES - FIGURE TEST MENU
==============================

100 original little one-colour figures (two series of 50) in the spirit of Gogo's Crazy Bones / Dracco Heads, shown on a
turntable in the Sean Goochie's Pro Grappler 2 PSX look (428x240 scene, affine textures, vertex snap,
4-bit dithered textures, 15-bit dither).

Run crazybones_prebuilt.exe (needs a Vulkan 1.3 graphics driver).

CONTROLS
  Left / Right (A / D)  previous / next figure
  Up / Down (W / S)     flip through the plastics: 11 opaque colours (red, orange, yellow, lime, green,
                        teal, blue, purple, pink, white, black), the same 11 translucent (clear ..., clear,
                        smoke), then bronze, silver and gold
  Tab                   lineup: 10 figures at a time on a shelf (left/right moves the selection)
  Space                 turntable on / off
  Q / E                 turn the figure by hand
  F1                    PSX effects on / off (affine warp, vertex snap, dither)
  F11 or Alt+Enter      fullscreen
  F12                   screenshot into shots\ ("crazybones.exe --shots" renders a tour and quits;
                        build.bat does that once if a file called shots.req exists)
  Esc                   leave the lineup / quit

HOW THE FIGURES ARE MADE (src/figures.h)
  Each figure is a short recipe of crude shapes: ellipsoids, rounded boxes, cylinders, pyramids / cones
  (tapered), wedges, tori and tapered bent tubes for the body, eye balls, horns, ears, noses, feet, arms,
  flat tongues, bat wings, hats. Those become the low-poly mesh.
  The same recipe also adds detail that never becomes geometry: eye sockets and pupils, mouth grooves and
  open mouths, teeth, brows, nostrils, stitches, warts, and surface patterns (overlapping scales, bumps,
  folds, fur, ribs, rings, spirals, kernels, bricks, brain folds), each optionally limited to one part.
  Everything is one signed distance field.
  Every mesh part gets its own region of the figure's 128x128 texture. Each texel is baked from the SDF:
  a ray is cast from the crude surface into the detailed one, then ambient occlusion, curvature (raised
  edges catch light, crevices go dark), how deep it is carved below the mesh and a soft key light are
  baked into one grey value (2x2 supersampled), 16 levels with an ordered dither. The plastic colour is
  applied at draw time, so the texture is only shadow and highlight, like light on a one-colour toy.
  All 100 are generated at startup on every core (a second or two).
  Opaque plastic: per-vertex lighting + specular that the baked crevices kill. Translucent: triangles
  sorted back to front, alpha by fresnel, light glowing through. Metals: per-vertex stepped chrome
  reflection tinted bronze / silver / gold.

BUILDING
  Run build.bat. It finds Visual Studio / Build Tools via vswhere (falls back to g++), builds
  crazybones.exe and copies it to crazybones_prebuilt.exe. Raw C++17 + Vulkan, no libraries:
  vulkan-1.dll is loaded at runtime, headers are vendored in vkheaders/. If the Vulkan SDK's glslc is
  installed the shaders in shaders/ are recompiled into src/spv/*.inc (SPIR-V embedded in the exe);
  otherwise the committed .inc files are used.
