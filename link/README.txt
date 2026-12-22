LINK
====
A small top-down adventure at 256x144 in the style of the 8-bit handhelds, with its own editor built in.
Run link_prebuilt.exe (Windows, any GPU with Vulkan). Nothing to install.

PLAYING
  Arrows or WASD   walk
  Z, J or Space    sword; talk or read when you face someone or a sign
  X, K or Shift    hold to charge a dash, then run until you hit something (steer away to stop)
  M                sound on and off
  F1               editor
  F11, Alt+Enter   fullscreen
  Gamepad          stick or d-pad, A or X sword/talk, B or Y dash

  Walk off the edge of a room and the screen slides to the next one. Doors close to a circle.
  Cut bushes, swim, climb ladders, slip on ice, don't fall in holes. Pushing against a corner nudges
  you around it. There are 27 rooms: a village road, woods, a ridge, a lake, a snowfield, six interiors,
  three caves, and people to talk to.

THE EDITOR (F1)
  F1 goes back to the game where you left it, with your changes in place.
  Ctrl+S saves everything to link_world.txt next to the exe. The game loads that file from then on;
  delete it to get the built-in world back. Ctrl+Z and Ctrl+Y undo and redo.
  Hover anything and the bottom line says what it does. Drag a number sideways or roll the wheel on it.

  WORLD     Layers GROUND, DETAIL and OVER (keys 1 2 3), COLLIDE (4) and OBJECTS (5).
            Tools: PEN (B), BOX (R), FILL (F), RUB (E), PAL (P: change only the palette).
            Pick tiles from the sheets on the left, drag for a block. Right drag in the room picks up tiles.
            X and Y mirror. AUTO WALLS sets the collision along with the tile. C shows collision, H a grid.
            Wheel zooms, middle drag or arrows pan, Home centers. Click a dimmed room to edit it.
            T starts playing right where the mouse is.
            OBJECTS: actors, signs, warps and the start point. Click one to change who it is, what it says
            or where it leads (AIM IT, then click the spot). Right click adds an actor, Del removes one.
  MAP       Drag rooms around, make, copy, resize, rename and delete them. Rooms that touch are joined.
            The MAP number keeps separate places (outside, indoors, caves) apart.
  SPRITES   Every sprite and its frames. 4 colors per 8x8 tile plus see-through; keys 0 to 4 pick one.
            Add, copy, reorder, flip and shift frames, set the delay and the foot point, make new sprites.
  TILES     Draw on the tile sheets, set each tile's usual collision, animate tiles.
  PALETTES  All palettes, 4 colors each. A change shows everywhere at once.
  ACTORS    Kinds of people, enemies, items and props: sprites, behavior, speed, health, damage, usual line.
  SETTINGS  Walking, dashing, sword, knockback, slide speed, text speed, paper and ink colors.

  To make your saved world the built-in one, copy link_world.txt over data\world.txt and build.

MOVEMENT
  From the two articles it was modeled on: 1.5 px a frame as 2,1,2,1 (north and west start on the 2),
  1 px per axis on diagonals, slower in tall grass and on stairs, the dash and its bonk, corner nudging,
  the wait before a ledge hop, and the first game's pull to an 8 px half grid (off; SETTINGS turns it on).
  Sword timing, reach, knockback, swimming, ice and the slide speed are not in them and were set by feel.

BUILDING
  build.bat finds Visual Studio (or its Build Tools) and falls back to g++ (not tried yet). It makes link.exe
  and copies it to link_prebuilt.exe. The shaders are embedded; glslc is only used if the Vulkan SDK is there.

  The art is not in this repository. The Legend of Zink packs may be used in games but not shared, so to
  build from a fresh copy put these four files in uploads\ first:
    Legend_of_Zink_Asset_Pack.zip, LOZ_Ice_Zone_Update.zip, frames_1-bit.png, Zeldadx.fon
  tools\bake.cpp turns them into src\art.inc. data\world.txt is only regenerated when it's missing.

CREDITS
  Tiles and characters: Legend of Zink Asset Pack and its Ice Zone Update. Paper frame: frames 1-bit.
  Font: Zelda DX.
