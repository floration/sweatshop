touch grass
===========

The start of a small PvP FPS. Right now: a 100 x 100 m plane covered in lawn grass, pill-shaped players,
basic FPS movement, and a bot that stands there doing nothing.

Run touchgrass_prebuilt.exe (Windows, any Vulkan GPU). It starts borderless fullscreen.

Controls
--------
  Mouse          look
  W A S D        move
  Space          jump
  Shift          sprint
  Ctrl or C      crouch
  ` or F1        debug console (frees the mouse)
  Esc            free the mouse (click to grab it again)
  F11 / Alt+Enter  fullscreen / window
  F10            quit

Debug console
-------------
Left: a command line. Right: a slider for every setting.
  - drag a slider, mouse wheel over it to nudge, right click to reset it to default
  - the white tick on each slider marks the default, changed settings show in yellow
  - commands: help, cvars [filter], reset [name|all], save, clear, bot, quit
  - <name> prints a setting, <name> <value> sets it. Tab completes, up/down is history.
Settings are saved to touchgrass.cfg next to the exe when the console closes.

The settings: grass length, length variance, blade width, density, LOD distance and minimum density,
far-blade widening, lean, mowing (cuts the texture's tip off), which blade texture, colour variation,
lawn patches, brightness, saturation, root darkening, translucency, specular, normal and roughness strength;
wind strength, direction, speed, wavelength, gusts, gust size, flutter; how far and hard pills push the
grass aside; sun direction, height and strength, sky light, fog, exposure; FOV, sensitivity, speed, jump,
gravity, vsync.

The render pipeline
-------------------
Every frame runs these 12 stages in this order. Most of the later ones are placeholders for now, ready to be
filled in one at a time. Type "pipeline" in the console, or set show_pipeline 1, to see each stage with its
GPU time.
   1  Geometry & Material          scene shaders fill a Surface (albedo, normal, roughness...)   lighting.glsl
   2  Physically Based Lighting    sun: wrapped diffuse, GGX specular, translucency               lighting.glsl
   3  GI & Reflections             sky hemisphere light + sky reflection (placeholder)           lighting.glsl
   4  Volumetrics & Atmosphere     analytic sky + distance fog                                    common.glsl
   5  HDR Scene Buffer             RGBA16F linear radiance + R16F view distance, 4x MSAA resolved
   6  Camera Lens Simulation       own pass, placeholder (DoF, bloom, flares, vignetting)        lens.frag
   7  Optical Aberrations          own pass, placeholder (chromatic aberration, distortion)      optics.frag
   8  Sensor Simulation            own pass, placeholder (noise, Bayer, rolling shutter)         sensor.frag
   9  Exposure & White Balance     EV gain + white balance gains from K and tint                 exposure.frag
  10  Digital Image Processing     the tone curve (ACES fit), HDR -> display                     dip.frag
  11  Video Compression Simulation own pass, placeholder (chroma subsampling, DCT blocks)        codec.frag
  12  Color Grading & Output       contrast, saturation, sRGB out, then the UI on top            grade.frag
Stages 1-4 share one scene pass and write HDR radiance (no tone mapping) into the stage 5 buffer. Each stage
from 6 to 11 is its own fullscreen pass. They hand the image along between two RGBA16F buffers and can each
be switched off (stage_lens, stage_optics, stage_sensor, stage_exposure, stage_dip, stage_codec). A stage
that is off is skipped completely. Stage 12 always runs. Every post stage can also read the scene's view
distance (for depth of field and the like).

How the grass works
-------------------
After GPU Gems ch. 7 ("Rendering Countless Blades of Waving Grass") and Pixelant's "Rendering millions of
grass blades" write-up.
  - Textures: tools_bake_grass.ps1 takes the three lighter, unburnt blades from goochie's scan
    (uploads\blendertc-grass-texture-7744695.png), straightens each one along its centre line and works out
    a height field from it (rounded cross-section, a groove down the midrib, veins from the scan's brightness).
    From that it makes the normal map and the roughness map. Output is in assets\: grass_albedo.png,
    grass_normal.png, grass_roughness.png and grass_maps_preview.png (all three side by side). The game
    gets the same maps at 32x256 per blade, in src\grass_tex.inc.
  - Every blade is a textured card built in the vertex shader. There is no mesh and no per-blade data.
    The field is cut into 4 m tiles. The CPU skips the tiles outside the view and draws each of the rest as
    one instanced draw. Blades in a tile follow the R2 low-discrepancy sequence, so any first N of them are
    spread evenly. Far tiles just draw fewer, each blade fades out by shrinking, and the ones left get wider
    so the lawn stays covered.
  - 4x MSAA with alpha-to-coverage (alpha is sharpened with fwidth, and the mipmaps keep the blade's
    coverage), so the edges stay crisp without sorting.
  - Wind: travelling sine waves, a scrolling gust noise and a fast per-blade flutter, all stronger toward
    the tip. The blade bends on a curve and keeps roughly its length. Pills push the grass aside and cast
    a soft contact shadow on it.
  - Shading: wrapped diffuse, sunlight through the blade from behind (less through the thick midrib),
    GGX specular from the roughness map, darker toward the roots, fog.

Building
--------
Run build.bat. It finds Visual Studio / Build Tools with vswhere (falls back to g++), recompiles the
shaders if the Vulkan SDK's glslc is installed (otherwise it uses the committed SPIR-V in src\spv), rebakes
the grass maps when the scan or the bake script has changed, builds touchgrass.exe and copies it to
touchgrass_prebuilt.exe. Raw C++17 and Vulkan (vulkan-1.dll is loaded at run time), Win32, no libraries.
The UI font is Determination (assets\determination.ttf, baked into the exe).
