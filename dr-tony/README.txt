DR. TONY'S HOUSE CALLS
======================
A bright 16-bit style platformer. Feelgood Island has caught the Grumps, so Dr. Tony packs a bag and goes door to door.

Run drtony_prebuilt.exe (Windows, any GPU with Vulkan). Nothing to install. The save file, drtony.sav, appears next to the exe.

CONTROLS
              Keyboard            Gamepad
  Move        Arrows or WASD      Stick or D-pad
  Jump        Z, Space or K       A
  Run, carry  X, Shift or J       X
  Twirl       C or L              B
  Pause       Enter or Esc        Start
  Full screen F11 or Alt+Enter

  Hold jump to go higher. Hold run to pick up a cheered critter, let go to throw it, hold down and let go to set it down.
  Down on a slope slides. Twirl bounces off spikes and prickly things.
  On the map: walk with the arrows, jump to enter, run to use a secret door you have already found.

THE GAME
  120 levels in 11 areas on one connected map, 8 bosses, 25 secret exits, 4 clinics, 324 stickers.
  You do not hurt anyone. Bop a grump and it cheers up and turns into something useful: a frog is a trampoline, a snail a
  sliding shell, a puff a parachute, a popper a bomb.
  A lost chick carried home to its nest is a secret exit: side levels, clinics, shortcuts, the Waiting Room, Cloud Nine.
  Clinics fill in the dotted blocks of their color on the whole island.
  Note blocks swap on the bar of the music. Arrow blocks swap whenever you jump.
  Tonics: Fizz (jump again in the air to fly for a moment), Bubble (run throws bubbles), Mint (run across water, but do not stop).
  The coat takes one hit for you. 100 lollipops buy a spare one, worn after a fall. There are no lives to run out of.
  The bell halfway is a checkpoint. Stickers you have picked up stay yours.

BUILDING
  Run build.bat. It finds Visual Studio (or Build Tools), or falls back to g++. No libraries are needed: vulkan-1.dll is loaded
  at run time and the headers are in vkheaders\. If glslc is around the shaders are recompiled, otherwise src\spv is used.
  The recorded instruments are already packed into src\samples.inc. Re-baking them (tools\bake_audio.cpp) needs the VSCO 2 CE
  and VCSL libraries on disk.

HOW IT WAS MADE
  DESIGN.md has the 25 ideas and their scores, the ten map shapes, and what the reviews threw out.

CREDITS
  Instruments recorded by Versilian Studios and contributors (VSCO 2 Community Edition and VCSL, both CC0).
  Everything else, including the font, is made in code for this game.
