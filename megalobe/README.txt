MEGALOBE

An ordinary American city, some time from now, with some buildings that got out of hand. Downtown is 25 by 40 blocks around three
ultrascrapers of 1060 to 1310 floors. Around it lie four more districts: homes, shops, offices and industry, 53 by 68 blocks in all,
each with its own megascrapers, huge towers and buildings that are not tall but many blocks wide. Everything is made of 25 cm
voxels, down to the balconies, and the tall ones sway in the wind.

The ground has many levels. The interstate has two decks with ramps to the streets and to each other, and runs straight through the
legs of the tallest tower. Roads cross the city 26 and 44 m up, one goes through the giants at 80 m, and corkscrews lead from the
streets up to them. A train runs above that. Three hundred floors up, the skyport hangs between the three ultrascrapers: two runways
you can walk onto from their terraces. The airport is east of the city, with its own road.

You are a courier, on foot, with nothing. Three parcels are always waiting (amber diamonds). Touch one, take it to the teal diamond:
a street door, a rooftop, or a terrace hundreds of floors up. It pays by distance and height, a tip for being quick, less if you
smash into things. Any car on the street can be borrowed. Money buys a car of your own ($400), a helicopter of your own ($3500),
better shoes, engines and faster lifts (Esc, Upgrades).

Blue rings are the way up. The big towers have glass lifts on the outside: walk in and press E. Every other building of three floors
or more has an elevator inside: stand in the ring at its wall and press E, and again on the roof to come down. The blue diamond on
the screen points at the lift you need next, and the map shows where the glass lifts are.

Up is worth it: the first time you stand on top of a tower it pays, the higher the more and most by glass lift, but not if you flew
there. And helicopters wait on some of those roofs, on the skyport and at the airport, free to take.

PLAY
  Run megalobe_prebuilt.exe. Windows, and a graphics card with Vulkan 1.3.

CONTROLS
  WASD          walk, drive, fly
  Mouse         look; turns the helicopter
  Shift         run; fly faster
  Space         jump; handbrake; climb. In the air: open the parachute (and again to let it go)
  Ctrl          descend
  E             get in or out of anything with an engine; in a glass lift: up. Next to a lift: call it.
                In a blue ring at a wall: elevator to the roof
  Q             in a lift: one stop down
  C / H         have your car / your helicopter brought to you, once you own one
  V             change the view
  M             map
  G             drop the job
  Esc           pause, upgrades, settings
  F11           full screen

  Settings has how far the towers sway (from like real ones to terrifying), the time of day, and the size of the picture.
  Lens is the opposite of a tilt shift. Looming: the view widens when you stand below a giant, so its walls race together, and
  narrows when you see the towers from afar, so they stack up behind the haze. Towering does more of it, plain none.
  Falling without a parachute costs you a $25 hospital bill.

BUILD
  build.bat finds the Visual Studio Build Tools (or g++) and makes megalobe.exe, then copies it to megalobe_prebuilt.exe.
  With the Vulkan SDK's glslc the shaders are recompiled into src\spv, otherwise the ones that are there are used.
  Raw C++17, Win32 and Vulkan. No libraries, no asset files: buildings, cars, people, letters and sounds are all made in code.
  Self-test: put the words "rules" and "live" (or "shots") into obj\autotest and run build.bat. Results land in test_results\.
  "live" runs the real game from title to quit. Crashes are noted in megalobe.log as an address; obj\megalobe.map says where that is.

HOW IT WORKS
  src\city.h     the city. It grew out of the city generator in ..\ggscapes (src\gen_fortworth.h)
  src\districts.inl  the districts, the raised roads, the airport and the skyport
  src\tiles.h    the pieces of wall and roof, 4 x 4 x 3 m each, that every building is put together from
  src\traffic.h  cars, the raised roads, sirens, people
  src\game.h     you, the car, the helicopter, lifts, jobs, roofs
  src\render.h   Vulkan
  src\scene.h    camera, daylight, HUD, menus
  A city of voxels this size would never fit into memory, so none of it is stored. A function says what is in any voxel; the same
  sums run on the graphics card for the picture and here for feet and wheels (City::vox and shaders\box.glsl: change both).
  Sway: every layer of voxels slides a little over the one below it, along the curve of a bending tower. The voxels stay cubes, and
  whoever stands on them is carried along.
