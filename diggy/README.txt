DIGGY
A tropical island with a volcano, and a hole in the middle: 3 meters wide and so deep that the whole island has to go into it.
A guy pays for every cubic meter. Start with bare hands and end up in the cab of a digger as big as a house.

ON FOOT
  WASD        walk (Shift runs, Space jumps)
  wheel, 1-7  change tool
  F           buy what you stand next to, climb into a machine you own
  hands       left mouse picks a rock up and throws it, right mouse drops it
  spade       hold left mouse to push it in, let go to lever it out, click again to throw, right mouse tips it off
  others      hold left mouse (pickaxe, jackhammer, axe, chainsaw)
  E           take or leave the handles of the wheelbarrow; hold a mouse button to tip it

DIGGERS
  mouse       swings and lifts, like the right and left lever together
  left mouse  pulls the stick in            right mouse  pushes it out
  E           curls the bucket              Q  opens it
  WASD        tracks                        V  seat or outside view
  wheel button (hold)  look around          F  get out
  The bucket really cuts: go too deep and the engine strains and stalls, hit rock and the machine lifts itself. Too much weight
  too far out tips it over its front edge: pull the stick in, or push yourself up with the bucket.

BULLDOZER     WASD drives, the mouse lifts and lowers the blade, hold left mouse to set it to the ground

THE REST
  X  C  B     place a charge, other kind of charge, blow everything up
  T  G        trucks come to where you look, trucks go to the hole
  H           put the hopper of the conveyor belt here
  M           sound     F11 or Alt+Enter  full screen
  Esc         pause (there: N twice starts over, Q saves and quits)

THE GROUND
  sand    light, pours off the spade, runs out flat
  soil    makes normal heaps, steep edges break off
  clay    slow and heavy to cut, comes out as a slab, stands steep
  rock    under the soil, basalt in the volcano: stops spades and small diggers. Pickaxe, jackhammer or explosives turn it into
          rubble, which you can scoop. The two largest diggers rip it out as it is.
  rocks   roll, bump into each other and knock smaller ones along. Boulders wider than the hole have to be broken first.
Nothing disappears: what you dig is somewhat more once it is loose, and all of it has to go down the hole.
Within 18 meters of you the ground is 9 cm fine, and holes, ruts and heaps you leave behind are remembered that finely.

The game saves by itself to diggy3.sav next to the exe. Saves of earlier versions are not used.

BUILD   build.bat (Visual Studio Build Tools or g++). src\grow is a copy of the model generator of ..\ggscapes, which
        grows the plants and machines when the game starts. Delete src\grow and build to fetch the last committed one again. Vulkan 1.3 driver needed to play.
        If the file obj\autotest exists, build.bat also plays a scripted test and writes test_results\log.txt and pictures.
FILES   src\world.h the island, materials, the coarse and the fine ground, sliding, rocks and blasts; src\game.h tools, machines,
        trucks and drawing; src\shapes.h tools, gloved hands and lumps of dirt; src\flora.h trees, bushes and grass;
        src\main.cpp window, main loop and self-test; src\models.cpp things from ggscapes; src\sound.h engine and other sounds;
        src\render.h, ui.h, base.h Vulkan, lettering and math; shaders\ GLSL, embedded as SPIR-V.
        tools\ holds scripts that adapted copied files once; they are not needed anymore.
