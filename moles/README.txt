MOLES
=====
Turn-based artillery like Worms, with moles. Two teams of four on (and in) one hill. Play against the CPU or
two players on one PC. Windows, raw C++17 and Vulkan, no libraries. Run moles_prebuilt.exe.

CONTROLS
  A D               walk
  Space             jump / let go of the rope
  Mouse             aim, and look around
  Right mouse       dig with your claws in any direction; also climbs earth walls
  Left mouse        use the weapon or tool (hold for a harder throw)
  1-9 or wheel      pick a weapon or tool, or click it
  W S               shorten / lengthen the rope
  Enter             end your turn
  Esc               pause          F11 or Alt+Enter   full screen

WEAPONS (using one ends your turn, after 4 seconds to run)
  1 Turnip Rocket   explodes on contact, pushed by the wind
  2 Acorn Grenade   bounces, 3 second fuse
  3 Pepper Gun      two shots of five pellets
  4 Drill Rocket    bores through the ground, then explodes at the end of its tunnel or against a mole
  5 Seed Bomb       bursts into six bomblets
  6 Dynamite        4.5 seconds, very large hole

TOOLS (free, use as many as you like in a turn)
  7 Auger           bores a long straight tunnel
  8 Root Rope       swing with A D; it wraps around corners
  9 Dirt Packer     hold and draw with packed earth: bridges, steps, walls. Costs dirt, which you get by digging

  Worms in the soil give +20 health. Gray rock can't be removed. Long falls hurt. The ground water at the bottom
  drowns moles and starts to rise at turn 17.

THE GROUND
  1920x720 pixels, held as 1-bit masks with 64 pixels to a word (src\terrain.h): solid, rock, earth behind, scorched.
  Craters and tunnels are turned into one span per row and removed with AND-NOT on whole words; popcount says how much
  came out. Moles collide as a 13x13 bitmap, bounces read the slope from popcounts, and outlines and shadows are the
  mask shifted and combined. A rocket crater takes under a microsecond.
  The picture is 640x360, drawn on the CPU, uploaded to a Vulkan texture and scaled up by whole numbers.

BUILDING
  build.bat finds Visual Studio Build Tools (or g++), builds moles.exe and copies it to moles_prebuilt.exe.
  With a file called obj\autotest present it also runs moles.exe --test: checks the bitmap code against a per-pixel
  version, plays CPU matches without a window and writes pictures and log.txt to test_results\.

FILES
  src\terrain.h  masks, carving, map maker     src\game.h   moles, weapons, turns, CPU player, HUD
  src\draw.h     font, sprites, sky, ground    src\main.cpp window, input, menus
  src\audio.h    synthesized sounds            src\vk.h     Vulkan presenter
