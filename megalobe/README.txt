MEGALOBE

An ordinary American city, some time from now: 25 by 40 blocks of brick walk-ups, offices, shops, parks and parking lots, an
interstate on stilts down the middle, and in between a few buildings that got out of hand. Three ultrascrapers of 1060 to 1310
floors, five megascrapers, eight huge ones, and two factories that are blocks and blocks wide. The interstate runs straight through
the legs of the tallest one. Everything is made of 25 cm voxels, down to the balconies, and the tall ones sway in the wind.

You are a courier. Three parcels are always waiting (amber diamonds). Touch one, take it to the teal diamond: a street door, a
rooftop, or a terrace hundreds of floors up. It pays by distance and height, a tip for being quick, less if you smash into things.
Money buys better shoes, a better car, a better helicopter and faster lifts (Esc, Upgrades).

PLAY
  Run megalobe_prebuilt.exe. Windows, and a graphics card with Vulkan 1.3.

CONTROLS
  WASD          walk, drive, fly
  Mouse         look; turns the helicopter
  Shift         run; fly faster
  Space         jump; handbrake; climb. In the air: open the parachute (and again to let it go)
  Ctrl          descend
  E             get in or out of anything with an engine; in a glass lift: up. Next to a lift: call it
  Q             in a lift: one stop down
  C / H         have your car / your helicopter brought to you
  V             change the view
  M             map
  G             drop the job
  Esc           pause, upgrades, settings
  F11           full screen

  Settings has how far the towers sway (from like real ones to terrifying), the time of day, and the size of the picture.
  Falling without a parachute costs you a $25 hospital bill.

BUILD
  build.bat finds the Visual Studio Build Tools (or g++) and makes megalobe.exe, then copies it to megalobe_prebuilt.exe.
  With the Vulkan SDK's glslc the shaders are recompiled into src\spv, otherwise the ones that are there are used.
  Raw C++17, Win32 and Vulkan. No libraries, no asset files: buildings, cars, people, letters and sounds are all made in code.
  Self-test: put the words "rules" and "live" (or "shots") into obj\autotest and run build.bat. Results land in test_results\.
  "live" runs the real game from title to quit. Crashes are noted in megalobe.log as an address; obj\megalobe.map says where that is.

HOW IT WORKS
  src\city.h     the city. It grew out of the city generator in ..\ggscapes (src\gen_fortworth.h)
  src\tiles.h    68 pieces of wall and roof, 4 x 4 x 3 m each, that every building is put together from
  src\traffic.h  cars, the interstate, people
  src\game.h     you, the car, the helicopter, lifts, jobs
  src\render.h   Vulkan
  src\scene.h    camera, daylight, HUD, menus
  A city of voxels this size would never fit into memory, so none of it is stored. A function says what is in any voxel; the same
  sums run on the graphics card for the picture and here for feet and wheels (City::vox and shaders\box.glsl: change both).
  Sway: every layer of voxels slides a little over the one below it, along the curve of a bending tower. The voxels stay cubes, and
  whoever stands on them is carried along.
