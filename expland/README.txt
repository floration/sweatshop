PERMIT DENIED
=============

The county stamped DENIED on your shed permit one time too many.
So you bolted armour plate onto a riding lawn mower.

Drive into buildings to grind them apart block by block. Knock out enough
of the ground floor (or most of the building) and it comes down, either
pancaking in place or toppling over and smashing into its neighbours.
Every block, prop and building pays cash. Run out of fuel or get busted by
the police (armour gone) and the run ends; busted costs 20% of the take.

Spend the money in the garage on five upgrades, six tiers each:
  BLADE   - damage and how high it reaches
  ENGINE  - top speed and ramming power (the machine grows too)
  ARMOR   - survive cops and falling rubble
  FUEL    - longer rampages
  TURBO   - hold Shift for a 2x damage burst

Flatten the goal share of a zone (including its government building) to
unlock the next: Maple Court -> Old Town -> Civic Center -> Metropolis.
Flattened buildings stay flattened between runs.

Controls
--------
  W/S or Up/Down       drive forward / reverse
  A/D or Left/Right    turn (zero-turn, spins on the spot)
  Shift                turbo (once fitted)
  Mouse                look around, wheel zooms
  Space or H           horn
  Esc                  pause
  F11                  fullscreen

  Garage: W/S pick upgrade, Enter buy, A/D or Tab pick zone, Space go.

Files
-----
  expland.sav  progress (cash, upgrades, flattened buildings)
  expland.cfg  options (volume, music, mouse, fullscreen)
  expland.log  log of the last run

Build
-----
Windows only. Raw C++17 and Vulkan, no external libraries; vulkan-1.dll
is loaded at runtime and Vulkan headers are vendored in vkheaders/.
Run build.bat: it finds Visual Studio Build Tools through vswhere (or
falls back to g++), compiles shaders/ with glslc if the Vulkan SDK is
installed (otherwise uses the committed src/spv/*.inc), and builds
expland.exe, copying it to expland_prebuilt.exe on success.

If obj\autotest exists, build.bat also runs "expland.exe --shots", a
self-test where a bot drives a run in every zone and writes screenshots
and a log to test_results\.

Text uses "Hardhat", an original hand-drawn stencil pixel font made for
this game (src/font_hardhat.h). Sound and music are synthesized.
