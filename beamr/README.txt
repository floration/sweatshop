BEAMR
=====

An endless dot-to-dot. You are the pen.

Connect the numbered dots in order. Every dot you reach extends your ink line.
But the source (dot 1) is rotten, and the rot crawls along the line you drew,
toward you. It also bleeds out of the line into the world. Stay ahead of it.

- The bar at the bottom is how far the rot is behind you, measured along the line.
  If it reaches the pen, you're done. If you touch the rot, you're done.
- Draw a loop with the pen around a landmark (lighthouse, oak, windmill, chapel...)
  to SEAL it: +100, the rot recoils down the line, and the ground around the
  landmark stays clean for good (the rot crawls slowly through it).
  Leave a landmark too long and the rot takes it, and spores come out.
- Spores hunt you. Draw a loop around them to kill them.
- A loop around rot burns it away.
- Dots the rot swallows are lost; the count skips ahead.

Controls
--------
Mouse            steer (the pen chases the cursor)
WASD / arrows    steer with the keyboard instead
Space / click    dash (brief invulnerability to rot and spores, 2s cooldown)
Mouse wheel      zoom
R                restart
F11 / Alt+Enter  fullscreen
Esc              back to title / quit

Best score is kept in beamr.sav next to the exe.

Build
-----
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere, or
falls back to g++, and builds beamr.exe, copying it to beamr_prebuilt.exe.
If the Vulkan SDK's glslc is installed the shaders in shaders/ are recompiled
into src/spv/*.inc; otherwise the committed ones are used.

Needs a GPU with Vulkan 1.3. Raw C++17, Win32 and Vulkan (vulkan-1.dll is loaded
at runtime, headers vendored in vkheaders/), no other libraries. Text uses the
Windows Bahnschrift font, rendered once into a signed-distance atlas.
