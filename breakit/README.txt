BREAK IT
An empty parking lot, a pile of things you own, and nobody watching. Break them, get paid, buy worse ideas.
You start with your hands and a glass bottle. You finish with a tank and a house.
Raw Win32 + Vulkan 1.3 in C++, no libraries.

breakit_prebuilt.exe   play without building
build.bat              compiles breakit.exe (Visual C++ or g++; no Vulkan SDK needed)

KEYS
wasd                move              shift  run        space  jump
mouse               look
left mouse          punch, swing, fire. hold it to keep going. throws what you are carrying
right mouse         pick up / put down (up to 48 kg)
0-9 or wheel        tools (0 is the tenth)
r                   turn the saw blade between upright and flat. while placing: turn the object
q                   another one of whatever you ordered last. left mouse puts it down, shift keeps placing
tab                 shop              c  clear the rubble away
e                   climb into and out of the tank
esc                 pause, settings   f11 or alt+enter  full screen

IN THE TANK
wasd drives, shift goes faster, the mouse aims the turret, left mouse fires. The ring shows where the gun really points.
Driving over things counts.

MONEY
You are paid for the surface you tear open: cracks, dents, seams that let go. Most of an object's worth comes in as you go,
the last fifth when it is WRECKED. You pay for an object once, then order as many as you like for free.

COLLECTIONS
The 61 things to break are sorted into ten collections: the list on the left of the shop, or the wheel while it is open. Wreck
one of everything in a collection and it pays a bonus, once, worth about one more round of all of it. A green check marks what
you have wrecked, a yellow dot means there is something new in there you can afford.

fruits                watermelon, crate of apples, bananas, pineapple, coconuts, pumpkin, fruit stand
glassware             glass bottle, dinner plates, champagne tower, bottle crate, standing mirror, patio door, fish tank,
                      china cabinet
appliances            toaster, blender, microwave, water cooler, stove, washing machine, fridge
electronics           old TV, gaming PC, office copier, arcade machine, vending machine
music                 acoustic guitar, boombox, xylophone, drum kit, upright piano
furniture             wooden chair, toilet, bookshelf, grandfather clock
targets               can pyramid, pinata, straw mats, crash test dummy, brick wall
yard & street         garden gnome, flower pot, mailbox, fire hydrant, phone booth, greenhouse
vehicles              shopping cart, bicycle, moped, sedan, pickup, ice cream truck, school bus
homes                 doghouse, tent, dollhouse, outhouse, camper, log cabin, house

THINGS TO DO IT WITH  hands, claw hammer, baseball bat, sledgehammer, katana, cut-off saw, shotgun, dynamite,
                      rocket launcher, tank

THE KATANA
It cuts in the direction your mouse is moving when you click; hold still and it alternates by itself. The blade really passes
through things: every square centimeter costs energy by material, so it goes through straw, melon and plastic, gets stuck in
thick wood, shatters glass, and rings off steel and stone.

HOW THINGS BREAK
Nothing is pre-broken. Every object is built out of convex parts with real sizes and densities, joined by seams with a strength.
A hit brings energy in joules. Brittle parts crack along a fresh Voronoi pattern around the spot you hit, wood splits along
its grain, sheet metal dents, and seams that get more than they can take let go. Whatever is no longer connected becomes
its own rigid body. In walls and houses the weight is worked out as it flows through every joint to the ground, so if you take
out enough of the ground floor the rest comes down by itself.
Sound is made the same way: every knock and crack is a set of ringing modes picked from the material, the size and the energy.
The strings of the piano and the guitar and the bars of the xylophone are tuned. Water stays in its glass, tank or bottle until something lets it out.

SETTINGS AND SAVING
Volume, mouse speed, view angle, render scale, vertical sync and full screen are in the pause menu. If it runs slowly, lower the
render scale. Money, tools and objects are saved in breakit.sav next to the exe; "Start over" wipes them.
The first start takes a few seconds longer while the graphics driver compiles the shaders (kept in breakit.cache, safe to delete).
Needs a graphics card with Vulkan 1.3. If it won't start, breakit.log says why.

SOURCE
src/poly.h     materials, convex pieces, bonds, Voronoi cutting      src/phys.h   rigid bodies, contacts, breaking, load paths
src/objects.h  the objects, with prices and pay                      src/scene.h  the lot, hands, tools (prices, energy), tank
src/objects2.h, objects3.h, objects4.h   how the newer ones are built
src/game.h     you, tools, money, shop, HUD                          src/fx.h     dust, sparks, chips, drawing the world
src/audio.h    sound                                                 src/render.h Vulkan
src/ui.h       interface and its own hand-drawn letters              src/main.cpp window, input, loop
src/selftest.h breakit.exe --test start obj0-14 obj14-28 calm0-12 cut0-28 hold swing carry tank plays every object and tool by
               script in hidden windows, four at a time, and leaves a log and screenshots in test_results. The numbers pick
               objects, 0-61. build.bat runs it when obj\autotest.txt holds the part names.
shaders/       GLSL. With the Vulkan SDK installed build.bat recompiles them into src/spv, otherwise it uses what is there.
vkheaders/     Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT)
