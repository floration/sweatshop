BIGBOX
A box of stuff to play with. Pour it, squish it, stir it, stretch it, melt it, drag it around with magnets.
Everything shares one physics simulation on the graphics card, so everything pushes, carries, coats and mixes with everything else.

Run bigbox_prebuilt.exe. Needs Windows and a graphics card with Vulkan 1.3.

STUFF (bottom rows)
  water, honey, slime, paint, chrome, ferro (magnetic liquid), jelly, putty, foam, sand, glitter, iron filings, choco, lava, gum, pearl
  powders: snow, flour, moon sand, fizz, boom, sugar, glow
  big grains: beads, bearings (magnetic), gems, sprinkles, confetti, styro, pebbles, corn, coal
  - Snow melts when warm. Chilled water turns into snow.
  - Flour and water make dough. Heat bakes it.
  - Fizz foams up when it gets wet. Boom burns and explodes: draw a line of it for a fuse. Keep it dry.
  - Sugar dissolves in water and melts to caramel. Corn pops when hot. Coal keeps burning until you wet it.
  - Colors blend like pigment: yellow and blue make green.
  - Water thins out honey, slime and gum, makes sand clump, and quenches lava into rock.
  - Chocolate and lava set when they cool. Heat melts them again.
  - Ferro and filings follow magnets. Ferro grows spikes, filings line up along the field.
  - The little dots pick a color. "own" is the natural one, "?" keeps changing.

TOOLS (left side, or keys 1 to 0)
  pour   drop a shape   grab   poke   magnet   blow   heat   chill   wall   erase
  Left mouse       use the tool
  Right mouse      grab stuff, whatever the tool is (with the magnet: push away)
  Wheel            size
  Shift + wheel    with "drop": ball, block, star, heart, ring

THINGS (right side)
  Drag one into the box, or click it to put it in the middle.
  Right mouse      carry a thing (the grab tool does it with the left button)
  Wheel, Q / E     turn it while carrying: that is how you pour out a cup
  Shift + wheel    resize it
  Middle or Del    remove it (or drop it outside the box)
  Tap              click it to turn it off, click again to run it with the current stuff

KEYS
  Arrows  lean gravity     G  float           X  shake the box     (you can also shake the window)
  Space   pause            S  slow motion     F  floor on / off    C  clear     R  restart this box
  B       backdrop         M  sound           H  hide the buttons  Tab  next stuff
  F11     full screen      F12  screenshot into shots\

NOTES
  The box holds 240,000 particles. When it is full, the oldest ones are reused.
  If the graphics card can't keep up, time runs slower instead of the picture stuttering.

BUILDING
  Run build.bat. It uses Visual Studio's C++ tools, or g++ if those are missing. If the Vulkan SDK is installed the shaders are
  recompiled; otherwise the compiled ones in src\spv are used. No external libraries: vulkan-1.dll is opened at run time.

  shaders\sim.comp    the simulation: material point method, 384 x 216 grid, 1200 steps a second
  shaders\grain.glsl  what the big grains look like
  shaders\*.frag      splat, blur, height, light, bloom, interface
  src\app.h           the table of substances, tools, things, ready-made boxes, interface
  src\gpu.h           Vulkan      src\audio.h  synthesized sound      src\font.h  "Sag", the font, made for this
  src\test.h          self test: runs from build.bat when obj\autotest exists
