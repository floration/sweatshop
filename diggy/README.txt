DIGGY
A tropical island with a volcano, and a hole in the middle: 3 meters wide and so deep that the whole island has to go into it.
A guy pays for every cubic meter. Start with bare hands, buy shovels, then machines, trucks, a conveyor belt and explosives.

  WASD        walk or drive (Shift runs, Space jumps)
  left mouse  dig, pick up rocks, chop, break rock (hold it)
  right mouse tip out what you carry; on a rock: grab it, then throw it
  E (hold)    pour what you carry into the hole, when you stand next to it
  F           talk to the guy: sells your wood, opens the shop
  wheel, 1-0  change tool or machine
  X  C  B     place a charge, other kind of charge, blow everything up
  T  G        trucks come here, trucks go to the hole
  H           put the hopper of the conveyor belt here
  Esc         pause (N twice starts over, Q saves and quits)
  M           sound     F11 or Alt+Enter  full screen

  diggers     left mouse scoops where you look, right mouse tips the bucket out there: on the ground, in a truck or in the hole
  bulldozer   hold left mouse to lower the blade, then drive

THE GROUND
  sand    runs out flat          soil    makes normal heaps, steep edges break off
  clay    sticks, stands steep and slides slowly
  rock    under the soil, basalt in the volcano: shovels and small diggers do nothing. Pickaxe, jackhammer or explosives turn it
          into rubble, which you can scoop. The two largest diggers rip it out as it is.
  rocks   roll, bump into each other and knock smaller ones along. Boulders wider than the hole have to be broken first.
Nothing disappears: what you dig is somewhat more once it is loose, and all of it has to go down the hole. The island slopes
towards it, so loose stuff wants to go there anyway.

The game saves by itself to diggy2.sav next to the exe (saves of the first version, diggy.sav, are not used).

BUILD   build.bat (Visual Studio Build Tools or g++). Needs the folder ..\ggscapes: src\models.cpp compiles its generator in, which
        grows the plants and machines when the game starts. Vulkan 1.3 driver needed to play.
        If the file obj\autotest exists, build.bat also plays a scripted test and writes test_results\log.txt and pictures.
FILES   src\world.h the island, materials, sliding, rocks and blasts; src\game.h tools, machines, trucks, shop and drawing;
        src\main.cpp window, main loop and self-test; src\models.cpp things from ggscapes; src\sound.h sounds;
        src\render.h, ui.h, base.h Vulkan, lettering and math; shaders\ GLSL, embedded as SPIR-V.
        tools\ holds two scripts that adapted copied files once; they are not needed anymore.
