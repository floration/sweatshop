AJAR
A first-person voxel horror puzzle game about doors. Raw Win32 + Vulkan in C++17, no libraries.

zzcfd_prebuilt.exe   run this to play (Windows, any GPU with Vulkan)
build.bat            compiles zzcfd.exe, plays the whole game with a bot, and only then
                     replaces zzcfd_prebuilt.exe (Visual C++ found through vswhere, or g++)

You wake up at 3:33. There are more doors in the house than there were when you bought it.
Every doorway is a real hole: you can see through it into the place on the other side, and
that place has no reason to be behind that wall.

RULES OF THE HOUSE
- The knob decides where a door goes. Take a knob off one door, fit it to another.
- Close doors behind you. Two left open make a draft, and something comes in on it.
- It only walks while you look at it. You still have to know where it is.
- Being caught isn't the end. It takes you somewhere, and there is a way back.

KEYS
wasd        move            shift   run            space   jump
mouse       look            e / left click   use, open, close, read, pull
r           take the knob off a closed door        q / wheel   which knob you're holding
f           lantern on and off (some blocks are only there in the dark, some only in light)
right click turn a letter dial back
tab         think: a hint for where you are stuck
esc         pause (volume, mouse, fullscreen)      f11 / alt+enter   fullscreen
f12         screenshot
The game saves at every door you walk through, in zzcfd.sav next to the exe.


---------------------------------------------------------------------- SPOILERS FROM HERE

THE WAY THROUGH
 1. Home. The brass knob is on the kitchen table. It fits the black door in the hall.
 2. The Landing, an island in nothing. Fall off and you land on it. The big door wants 3 hinges.
 3. The Long Hall repeats. If it's the same as before, go on. If anything changed, turn back.
    Four right in a row and there's a new door. 15 things can change.
 4. The Narrow. Look at your feet. Hinge 1 and the bone knob are at the end.
 5. Bone knob on the Landing's blank door: the Gallery, a maze whose walls depend on your
    lantern, and the Drop, where you switch it in mid-air. Hinge 2 and the glass knob.
 6. Glass knob on that same door: the Dollhouse. Strings on the wall move gates in the maze
    you see on the table. Find the tiny house in there and open its cellar.
 7. Now your own cellar is open. What's in it has to take you.
 8. The Under. Hinge 3 is in the house with the red lamp. The way out is the door that
    isn't quite shut.
 9. The big door, the Last Hall, your hall, your bedroom. Two ways to end it there.

SECRETS
Five letters are hidden, and a door below the edge of the Landing asks for them in order.
It leads to the third ending.
 1  the bedroom wall, with the lantern off
 2  the Long Hall, after turning back three times running
 3  a dead end in the lantern maze
 4  the glass knob also fits the pantry in your kitchen
 5  the door in the Under that isn't shut has a back


HOW IT WORKS
One 512 x 64 x 256 voxel grid holds every place as a sealed box; only doors join them.
Portals are drawn recursively with the stencil buffer, up to 5 deep, clipped at the doorway.
The lantern casts hard shadows by walking the voxel grid for every pixel, and only shines
through a doorway where the opening lets it. Lamps are baked into the blocks.
The lantern maze and the Dollhouse are searched for from a fixed seed, and the maze is
checked so you can't get stuck in it.
All sound is synthesized. The font, "Jamb", is original and drawn from door shapes.

src\world.h      blocks, rooms, doors, lighting, both mazes
src\game.h       player, doors and knobs, it, every puzzle, drawing, portals
src\render.h     Vulkan          src\audio.h      sound
src\selftest.h   the bot         src\main.cpp     window, menus, settings
src\font_jamb.h  the font        shaders\         GLSL, embedded as SPIR-V from src\spv

build.bat recompiles the shaders if glslc is installed; otherwise it uses the ones in src\spv.
zzcfd.exe --selftest   the bot plays from bed to all three endings, tests the draft, and
                       wanders at random from every door (results in obj\selftest.txt)
zzcfd.exe --shots      renders a tour of the game into shots\ without opening a window (spoilers)
