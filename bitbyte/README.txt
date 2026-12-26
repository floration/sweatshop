BITBYTE
=======
You must eat the computers. You are a mouth, loose in an office at night, and there are eight floors of them. Run
bitbyte_prebuilt.exe, nothing to install (needs a Vulkan 1.3 graphics driver).

HOW IT WORKS
  Hold the left button to open wide, let go to bite. The wider you open, the bigger the bite. It takes a real piece out of the
  machine: case, glass, boards, drives. What nothing holds up any more falls down, so eat a server from the bottom.
  Your mouth fills up. You chew all by itself, and every extra click chews faster. The pile behind your teeth is what is left.
  The gold block inside is the core. Eat it and the machine dies, falls apart sooner, and you grow three teeth (gold ones).
  Teeth are your health. Lose all 16 and the floor starts over.
  Everything has to be gone before the humans come back in the morning.

WHAT THEY DO ABOUT IT
  Anything plugged in shocks you if you stay close: a ring on the floor fills up, get out of it. Leave one alone while it still
  has power and it restores itself from backup. Bite through the cord and it is harmless, but food that is still running is worth
  double. Laptops run, and snap when cornered. Gaming computers blow you back from the front. Tape machines throw punch cards,
  which you can bite out of the air. A mouthful spat at any of them stuns it. Microwaves are not computers.

  After every floor you pick one of three improvements. You can go on from the last floor you reached.

CONTROLS
  Mouse look           Left button   open, let go to bite
  W A S D walk         Right button  spit out your mouthful
  Space lunge          R  start the floor over     Esc  menu
  M sound              F11 or Alt+Enter  full screen

Progress is kept in bitbyte.sav next to the exe. At the very end the game shows your computer's name on the screen. It reads it
from Windows and sends it nowhere.

BUILDING
  build.bat finds Visual Studio (or its Build Tools), or g++. With the Vulkan SDK installed it also recompiles the shaders.
  src\vox.h     the computers, inside and out        src\game.h   rules, floors, all the numbers (tables at the top)
  src\scene.h   room, teeth, lights, HUD             src\ui.h     drawing text; the font "Overbite" was drawn for this game
  src\audio.h   sounds and music, all made in code   src\render.h Vulkan
  Self-test: put a file named autotest in obj\ and build. Two bots eat all eight floors, then pictures are saved to test_results\.
  With the word rules in the file, only the bots run.
