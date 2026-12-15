CAUSTICA
========
A puzzle bench of glass, water and light. Every beam on screen is real: thousands of photons are traced each frame
through lenses, prisms, liquids, ice and mirrors (Snell's law, Fresnel reflection, total internal reflection,
dispersion, absorption), and each one is drawn as a line of light. Focal points, rainbows and the dancing net of
caustics under rippling water all come out of the physics.

Wake every EYE on the bench. Some eyes want a lot of light, some want a colour, the fish wants dancing light,
and the diamond KEY eye opens a gate.

Twelve benches
  01 First Light     a mirror
  02 Burning Glass   a lens gathers a weak beam into one bright point
  03 Spectrum        a flint prism fans white light into colours
  04 Stained Glass   colour filters and mixing (red + blue = magenta)
  05 Deep Water      drag the waterline: light bends where it enters water
  06 Candlelight     focus the sun on a wick; the candle lights a room the sun cannot reach
  07 Thaw            melt ice with focused sun; its meltwater fills a tank and bends a laser home
  08 Light Pipe      aim into a glass fiber that holds light by total internal reflection
  09 Shimmer         light a pond, then stir it; ripples make the caustics dance and the fish wakes
  10 Half-Silver     a beam splitter feeds two eyes from one lamp
  11 Gatekeeper      wake the key eye to open a gate, then route a laser
  12 Caustica        prism, ice, candle and laser at once, with one lens used twice

Controls
  Left-drag            move glass, mirrors, filters, lamps (each moves only within its outlined area or rail)
  Right-drag           turn the thing under the cursor
  Mouse wheel, Q / E   turn (hold Shift for fine turns; Shift while right-dragging snaps to 5 degrees)
  Drag the waterline   the small arrow at the side of a tank sets its water level
  Click the water      stir a pond (where it says so)
  R                    reset the bench
  H                    hide or show the hint lines
  N / P                next / previous unlocked bench
  Esc                  back to the menu (quits from the menu)
  F11 or Alt+Enter     fullscreen

Progress is saved in caustica.sav next to the exe.

Building
  build.bat finds Visual Studio (or the Build Tools) through vswhere and falls back to g++. It builds caustica.exe
  and copies it to caustica_prebuilt.exe. If the Vulkan SDK is installed its glslc recompiles shaders\ into
  src\spv\*.inc; otherwise the committed SPIR-V is used. Needs a GPU and driver with Vulkan 1.3.
  Raw C++17 + Vulkan (vulkan-1.dll loaded at runtime, headers in vkheaders\) + Win32 for window, input and sound.

  caustica.exe --selftest [folder] runs headless: it loads every bench, checks it starts unsolved, applies a known
  solution, checks it is solved, and writes a report and screenshots to the folder (default test_results).
  build.bat does this automatically when a file named obj\selftest exists.

Source
  src\world.h    objects, outlines with smooth normals, the photon tracer, probes
  src\levels.h   the twelve benches and their solutions
  src\game.h     interaction, ripples, ice, candles, gates, eyes, drawing, menus
  src\render.h   Vulkan: photon lines into a float buffer, composite + bloom, glass and HUD on top
  src\font.h     "Waterline", the hand-made pixel font (each letter's lower half is refracted)
  src\audio.h    waveOut synth: glass bells, splashes, plips, a quiet drone
