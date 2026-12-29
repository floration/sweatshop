DIGGY
A tropical island with a volcano, and a hole in the middle: 3 meters wide and so deep that the whole island has to go into it.
A guy pays 10 bucks for every cubic meter. Start with bare hands, pick up rocks and driftwood, sell them, buy better tools.

  WASD        walk (Shift runs, Space jumps)
  left mouse  dig, pick up, chop (hold it)
  E (hold)    pour what you carry into the hole, when you stand next to it
  F           talk to the guy: sells your rocks and wood, opens the shop
  wheel, 1-8  change digging tool
  Esc         pause (N twice starts over, Q saves and quits)
  M           sound     F11 or Alt+Enter  full screen

Rock on the volcano needs a pickaxe or a machine. Trees need an axe; machines just run them over and you keep the wood.
The game saves by itself to diggy.sav next to the exe.

BUILD   build.bat (Visual Studio Build Tools or g++). Needs the folder ..\ggscapes: src\models.cpp compiles its generator in, which
        grows the plants, stones, excavators and trucks when the game starts. Vulkan 1.3 driver needed to play.
FILES   src\world.h the island and digging, src\main.cpp the game, shop and drawing, src\sound.h sounds,
        src\render.h, ui.h, base.h Vulkan, lettering and math (from ..\raceway), shaders\ GLSL, embedded as SPIR-V
