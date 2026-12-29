TALL ORDER
==========

You carry the plates. All of them. Clear the tables of a packed 1970s diner, pile everything on one tray, and get it to the
kitchen while chairs slide out and people wander into your way. A taller stack in one trip pays much more. What you break comes
out of your pay. If the whole lot goes, the room claps.

Run tall-order_prebuilt.exe. Needs Windows 10 or 11 and a graphics card with Vulkan 1.3.

CONTROLS
--------
W A S D          walk (stopping is harder than going, more so with a tall stack)
Mouse            tilts the tray
Right button     hold it to turn with the mouse (the tray stays as it is meanwhile)
Shift            hurry
Space            brace: steadies the stack, slows you to a shuffle
E or left click  take a dish (hold to keep going); in the kitchen, set the stack down
Wheel            choose which dish to take
Esc or P         pause, volume, tray speed
F11              full screen

GOOD TO KNOW
------------
- Tables with a number on them are ready to be cleared. The number is how many dishes.
- Order matters: big ones at the bottom. A plate with leftovers on it is slippery for whatever goes on top.
- The dial at the bottom right shows where the stack wants to go. Tilt the tray away from the dot. The small ring is your tilt.
- When something stands on its edge the stack goes into a slow lean. That is your chance.
- A chair scrapes and shakes for about a second before it slides out.
- A shift is five minutes. Best pay and tallest delivery are kept in tall-order.sav next to the exe.

BUILDING
--------
Run build.bat. It finds the Visual Studio Build Tools (or g++), builds tall-order.exe, runs the tests and copies the result to
tall-order_prebuilt.exe. Shaders are recompiled if the Vulkan SDK is installed; otherwise the ones in src\spv are used.
Put a file named shots.req next to build.bat to render a tour of pictures into shots\.

Raw C++17, Win32 and Vulkan, no libraries. Everything is made in code: models, sounds, music and the font ("Blue Plate").

src\stack.h      the pile: every dish has its own weight, size and grip
src\stacktest.h  the pile's tests: resting, carrying 5 / 10 / 15 / 30 on one route, saving a bad lean
src\game.h       the diner, the waiter, the hazards, the crash, the money, the bot
src\draw.h       camera, lamps, what goes where      src\screens.h  keys, mouse, menus, everything flat
src\models.h     all models                          src\people.h   puts people together and moves them
src\audio.h      sounds, room talk, jukebox          src\render.h   Vulkan
