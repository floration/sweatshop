GATO
Be a cat in a cul-de-sac made of painted wood. Style 2C, TOY BOX, from huntergather.
So far: the cat and the place. Nothing to win yet.

START
  gato_prebuilt.exe      ready to play, one file, needs Windows 10/11 and a graphics card with Vulkan 1.3
  build.bat              builds gato.exe and copies it to gato_prebuilt.exe

KEYS
  W A S D       walk
  Shift         run
  Ctrl          sneak
  mouse         look around, wheel: closer or further away
  Space         jump; jump at a fence, car, table, roof edge and the cat pulls itself up
  left mouse    swipe, one paw after the other
  right mouse   hold: crouch and wiggle. Let go: pounce. A longer wiggle goes further
  E             hold: scratch. Facing a tree, post or wall: that. Otherwise its own ear
  Q             stretch
  R             roll onto the back
  F             groom
  X / C / Z     sit / lie down / curl up into a ball
  V             hold: knead
  G             hold: arch the back and hiss
  T             meow
  H             show or hide the card with the keys
  Esc           menu: coat, mouse, volume, full screen
  F11           full screen (also Alt+Enter)
Sitting, lying and so on: the same key again, or just walk away. Any key works at any moment.
Left alone, the cat sits down, grooms itself, lies down and finally curls up.

GAMEPAD
  left stick walk, right stick look, RT run, B sneak, A jump, X swipe, Y meow, hold LT wiggle and pounce,
  LB scratch, RB stretch, d-pad sit / lie down / curl up / roll, press R3 groom, press L3 arch, Back knead, Start menu

THE BASE CAT
  data\cat.bin is made by tools\cat.py from uploads\Cat.fbx: its shape and joints, rounded into a toy, with a new tail
  (ten joints), new skin weights, bigger head and paws. Every cat uses the same body and the same movement.
  src\coats.h    a cat is one line of numbers: colors, stripes, patches, socks, eyes, collar. Six so far:
                 BUBBLEGUM, TUXEDO, LAVENDER, PATCHES, LEMON, MIDNIGHT
  The mouth is a real one: lips, a dark inside, tongue and teeth, opened by the jaw joint.
  src\cat.h      a pose is a short list of numbers (hips, chest, spine, neck, tail, ears, paws...); the solver turns it into joints.
                 Paws stay where they were put down, the head stays level, the tail has weight
  src\moves.h    all movement and all actions. An action is a pose that depends on time
  src\flesh.h    the skin over the joints. Legs and paws bend but keep their thickness; what would go into the ground is lifted,
                 not flattened. The toe beans are 20 solid pillows that ride along in the soles
  The animations are not recordings: they are calculated, so they blend from anything into anything.
  Walk, trot and gallop put the paws down in the order real cats do.

COLORS
  Everything is mixed from f9caef f6b4ff fd84f9 3c2cc9 0a4bff 6061ef a29bff 72f8e3 a3f9ff eeffa3.
  The world is in src\town.h (pal), cats in src\coats.h, sky and light in shaders\common.glsl, the menu in src\ui.h

BUILDING
  Visual Studio (or its Build Tools) or g++. With the Vulkan SDK installed the shaders in shaders\ are compiled again,
  otherwise the ones in src\spv are used. No libraries. Every build tests the cat first; a failed test fails the build.
  cat.req        an empty file with this name: build the cat model again with Blender 5.3
  shots.req      words in this file: pictures into shots\. town cat coats gait acts two poses hips curl jump tree behind mouth curb strip trans ui all
                 (trans = every change of pose frame by frame: lie down, roll, get up, turn around)
                 also: swat (swipes from four sides) stalk (sneaking) haunch (folded hind legs, left without and right with src\flesh.h)
                 beans (paws and toe beans close up) overcurb (stepping onto the sidewalk)
  vid.req        lines "name fps url": fetch a clip of a real cat and cut it into contact sheets in obj\vid_name (needs ffmpeg)
  probe.req, ref.req   for development: details of the FBX head, frames of the reference video
  gato.log, gato.sav lie next to the exe
