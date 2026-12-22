GRIM TROOP
==========
Something breathed into the balloons, and they are drifting toward the camp. The troop has darts.
A balloon-popping tower defense with 14 towers, a captain, 6 maps, 18 balloons, 8 beasts and 7 bosses.

Run grimtroop_prebuilt.exe (64-bit Windows, a graphics driver with Vulkan 1.3). Nothing to install.

HOW TO PLAY
  Pick a tower in the sidebar and click the map. Press Start.
  Balloons follow the path. Every layer that reaches the camp costs a life, at most 20 for a balloon and 50 for a beast.
  Popping pays $1 a layer up to round 45, then less. Each finished round pays a bonus.
  Each tower has two upgrade paths of four. Both can go to 2, only one can go past it.
  A tower with a finished path can become a legend, for a lot of money. There is only one legend of each kind.
  Easy is 30 rounds, Normal 45, Hard 60, Damned 90, Torment 105. Oblivion is the final mode: 150 rounds, 10 lives, and no
  life ever comes back. On Torment and Oblivion many balloons bring an extra modifier. You can keep playing after a win.
  A boss comes every 15 rounds and ends the game if it reaches the camp.

  Sharp bounces off iron. Blasts do nothing to black. Fire does nothing to white.
  Shrouded balloons need a tower with true sight.
  Balloons can also be undying, ironclad, gilded, bloated, wrathful, shackled or cursed. The handbook says what to do.
  "How to play" on the title screen also explains every balloon, beast, boss and tower.

CONTROLS
  Left click        place, select, press buttons (you can also drag a tower onto the map)
  Right click       cancel or deselect
  Shift + click     place several of the same tower
  Space             start the round, then change speed (1x, 2x, 3x)
  Q W E R A S D F Z X C V G B T   pick a tower
  , and .           buy the next upgrade on the first or second path (on a finished path: become a legend)
  Tab               change what the selected tower aims at
  Backspace/Delete  sell the selected tower (the captain and expensive towers ask first: press again)
  1 and 2           the captain's Dread Horn and Blood Oath
  Esc               cancel, then pause
  F11 or Alt+Enter  fullscreen

SAVES
  The game saves between rounds to grimtroop.sav, settings and medals go to grimtroop.cfg, both next to the exe.
  This game used to be called Pop Troop, and Timmy before that. Saves and medals from both are picked up if they are in
  the same folder. Close the old version first.

BUILDING
  Run build.bat. It uses the Visual Studio C++ tools if it finds them, otherwise g++.
  No libraries: raw C++17, Win32, waveOut, and vulkan-1.dll loaded while running. The Vulkan headers are in vkheaders\.
  With the Vulkan SDK installed the shaders in shaders\ are recompiled; otherwise the committed ones in src\spv are used.

  src\data.h    every number: balloons, towers, upgrades, maps, rounds
  src\game.h    the simulation, no drawing
  src\art.h     pictures      src\audio.h  synth and tunes      src\ui.h  screens
  src\render.h  Vulkan        src\font.h   Rootcarve, the font drawn for this game
  shaders\prim  lights every shape      shaders\post  dither, scanlines and the 128-color palette
  src\test.h    the self-test

  Self-test: put a line like shots0+sound0+balance into obj\autotest.txt and build. Parts: shots0-3 draw every screen
  without a window, sound0-6 measure the sounds and tunes, balance lets bots play 246 games. Results go to test_results\.

DESIGN.md is the plan, with a reason for everything. REVIEW.md is the attack on that plan and what changed.
