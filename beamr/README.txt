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
- PICTURES: every so often the dots trace a figure (star, house, heart, fish...),
  shown as a dotted gold ghost. The last number sits back on the first dot.
  Close it and the picture becomes a permanent WARD: big bonus, the rot recoils
  and stalls, everything inside is purified (landmarks sealed, spores and
  tendrils killed, rot burned), nothing grows inside it again and the rot crawls
  slowly through it. You also get an eraser charge. Let the rot eat one of its
  dots and the picture is ruined.
- FLOW: reach each dot about as fast as a straight run would and the multiplier
  climbs (up to x6) - more points per dot and a faster pen. Detours (loops) break it.
- ERASER (right click / E, holds 3): knocks the rot back down the line, stalls it
  and scrubs the rot around its head. You start with one.
- The rot LUNGES every half minute or so: a warning, then a burst of speed.
  Wards blunt it.
- Later, TENDRILS lash out of the rot at where you're heading: a flickering red
  line warns you first. Dash through or steer off the line.

- GIFTS: every finished picture (and every boss) pauses the world and offers
  3 perks to pick from: Swift Nib, Long Tail, Twin Dash, Ink Shield, Deep
  Pockets, Flow State, Scorched Loops, Burning Dash, Magnet Nib, Spore Hunter,
  Still Heart, Golden Touch. Some stack.
- THE SCRIBBLER: at dot 32 (and every 40 dots after you kill it) a huge
  thorned eye climbs out of the rot and hunts you, spitting fans of tendrils
  and leaving rot behind it. Loop it three times to unwrite it.
- CHAPTERS: every 30 dots the page changes colour - The Blank Page, Sepia, The
  Violet Hour, Deep Water, Bone, The Last Page - and the rot gets faster.
- Near misses with tendrils score and slow time for a moment.
- The score is procedural: a slow minor progression, a pulse that quickens as
  the rot gets close, and an arpeggio that appears when you're in flow.

Controls
--------
Mouse            steer (the pen chases the cursor)
WASD / arrows    steer with the keyboard instead
Space / click    dash (brief invulnerability to rot, spores and tendrils, 2s cooldown)
Right click / E  use an eraser
1 / 2 / 3        pick a gift (or click a card)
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
