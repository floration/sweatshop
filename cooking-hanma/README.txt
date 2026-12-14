COOKING HANMA
=============

Hanma is a sweet chef grandma and she's going to teach you to cook five meals.
Chop, stir, crack, flip, season, and get your stars. It's a lovely kitchen.
Until the third meal.

Five meals:
  1  Garden Salad      chop cucumber and tomato, toss, dressing
  2  Fluffy Pancakes   crack eggs, whisk, flip, syrup
  3  Homestyle Stew    chop the carrot. Flat hand, like Hanma. Quick quick.
  4  Finger Sausages   night, rain, a flickering lamp
  5  Hanma's Special   the cleaver. Two endings.

CONTROLS (mouse only)
  Chop          move the knife over a glowing line, click
  Stir / whisk  hold the button and circle the mouse; keep the speed in the band
  Crack eggs    click when the needle is in the green
  Flip          click when the colour bar reaches the gold box
  Season        shake the mouse left and right over the dish, cover it evenly
  Drag          click and drag pieces into the pot
  Space         same as a click
  Esc           pause (settings, back to title)
  F11           fullscreen
  F12           screenshot

After you've finished it once, CHOOSE A MEAL lets you jump to any meal.
Settings (volume, music, fullscreen, half resolution, vsync) are saved to
hanma.cfg, progress to hanma.sav.

RUNNING
  Double-click cookinghanma_prebuilt.exe. Needs Windows 10/11 and a GPU with
  Vulkan 1.3 drivers.

BUILDING
  build.bat. It finds Visual Studio Build Tools through vswhere (falls back to
  g++), compiles the GLSL in shaders/ to SPIR-V with glslc from the Vulkan SDK
  (src/spv/*.inc, embedded in the exe), builds cookinghanma.exe and copies it
  to cookinghanma_prebuilt.exe. Vulkan headers are vendored in vkheaders/;
  vulkan-1.dll is loaded at runtime. No other libraries.

  If obj\autotest exists, the build also runs a self-test (cookinghanma.exe
  --shots): a bot plays the whole game to both endings, checks the accident
  happens even if you never click, and writes screenshots to obj\shots and a
  log to obj\test_log.txt.

NOTES
  Original game, inspired by cooking-minigame games. The look is a PS3-era one:
  HDR, Blinn-Phong with fresnel and reflections, PCF shadows, bloom, depth of
  field, ACES tone map, film grain; the horror drains colour and adds
  chromatic aberration and VHS tearing. After the accident things quietly get
  worse: her neck grows a little every meal, she stretches it to peer at you
  over the counter while you work, her head snaps to new angles, her words
  sometimes turn into other words, there are whispers on one side, single
  frames of her face up close, and someone stands outside the window in the
  storm, closer every time the lightning shows them. Hanma isn't well: she
  talks to Pip, who isn't there, sings, eats, and screams at you for looking
  at the door. Keep an eye on the photos above the jar shelf. Meal 5 has a
  few surprises of its own, including one in the pause menu. The text font, "Butterknife", is
  hand-drawn for this game. All sound and music is synthesized at runtime.
