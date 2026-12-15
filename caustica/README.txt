CAUSTICA
========
A puzzle bench of glass, water and light. Every beam on screen is real: thousands of photons are traced each frame
through lenses, prisms, liquids, ice and mirrors (Snell's law, Fresnel reflection, total internal reflection,
dispersion, absorption, graded-index bending, fluorescence), and each one is drawn as a line of light. Focal points,
rainbows and the dancing net of caustics under rippling water all come out of the physics.

Wake every EYE on the bench. Some eyes want a lot of light, some want a colour, some want pure white, the gentle eye
hates glare, the crossed DARK eye must stay asleep, the fish wants dancing light, a LATCH eye stays open once lit,
and the diamond KEY eye opens a gate or throws a switch.

29 benches in three chapters, plus a sandbox

I. APPRENTICE (the tutorial)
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

II. WORKSHOP
  13 Mirror Maze     three mirrors thread a laser past walls and a sleeping eye
  14 Solar Furnace   slide and tilt a curved mirror to focus the sun into the furnace
  15 Spread Thin     a hollow (spreading) lens tames a beam for the gentle eye and reaches a second one
  16 Oil Slick       pour oil instead of water: it bends harder and drinks blue, turning the beam yellow
  17 Keyhole         two mirrors and a long lens focus the sun through a keyhole onto a hidden candle
  18 Undertow        lasers under water bounce off the surface from below (total internal reflection)
  19 Recombine       a second prism, turned the other way, gathers the rainbow back into white
  20 Folded Rainbow  fold a spectrum with a mirror up through a slot so red and cyan land on their eyes
  21 Frosted         frosted glass scatters one laser into a soft fan for three eyes

III. ALCHEMY
  22 Lumina          a crystal drinks blue laser light and glows green in every direction
  23 Ruby Ladder     blue -> green crystal -> ruby -> red: light climbs down the spectrum
  24 Snap            burn a rope with a laser; the lens it held drops into the sun beam
  25 Glassblower     focus the sun on sand until it fuses into a glass ball, then use the ball as a lens
  26 Mirage          mirage glass is denser on one side, so beams curve inside it; turn it over to curve back
  27 Relay           an eye that sees red turns a switch mirror that routes a second laser
  28 Lighthouse      a sweeping lamp, latch eyes and two mirrors placed to catch the sweep
  29 Magnum Opus     one lens: fuse the sand, light the candle, and let the ball throw the laser into a crystal

SANDBOX
  An empty bench and every part: lamps, lasers, spots, lenses, spreaders, prisms, mirrors, curved mirrors,
  half-silver, glass balls and blocks, frost, filters, lumina and ruby crystals, mirage glass, tanks, eyes,
  candles and sand. Click a part on the left to place it.
  X / Delete removes the part under the cursor, T switches a lamp on or off, C changes colour (lamps, filters,
  eyes, crystals) or liquid (tanks). Drag a tank by its base to move it.

The first bench of every chapter is open from the start; the rest open as you solve them.

Controls
  Left-drag            move glass, mirrors, filters, lamps (each moves only within its outlined area or rail)
  Right-drag           turn the thing under the cursor
  Mouse wheel, Q / E   turn (hold Shift for fine turns; Shift while right-dragging snaps to 5 degrees)
  Drag the waterline   the small arrow at the side of a tank sets its liquid level
  Click under a tank   change its liquid (where it shows < WATER >)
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
  solution, checks it is solved, exercises every sandbox part, and writes a report and screenshots to the folder
  (default test_results). build.bat does this automatically when a file named obj\selftest exists.

Source
  src\world.h    objects, outlines with smooth normals, the photon tracer (incl. graded-index marching and
                 fluorescence), probes
  src\levels.h   the 29 benches, their chapters and their solutions; eyes are placed and tuned by tracing the solution
  src\game.h     interaction, ripples, ice, candles, gates, crystals, rope, sand, relays, sweeping lamps, eyes,
                 the sandbox, drawing, chapter menu
  src\render.h   Vulkan: photon lines into a float buffer, composite + bloom, glass and HUD on top
  src\font.h     "Waterline", the hand-made pixel font (each letter's lower half is refracted)
  src\audio.h    waveOut synth: glass bells, splashes, plips, a quiet drone
