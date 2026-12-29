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
1-7                 a weapon category: takes what you used last from it, pressed again the next one you own in it
wheel               through every weapon you own
r                   set off the sticky charges. with a saw in hand: turn the blade between upright and flat.
                    while placing: turn the object
q                   another one of whatever you ordered last. left mouse puts it down, shift keeps placing
tab                 shop              c  clear the rubble away
e                   climb into and out of the tank. next to a machine: its settings
f                   start and stop the nearest machine
esc                 pause, settings   f11 or alt+enter  full screen

IN THE TANK
wasd drives, shift goes faster, the mouse aims the turret, left mouse fires. The ring shows where the gun really points.
Driving over things counts.

MONEY
You are paid for the surface you tear open: cracks, dents, seams that let go. Most of an object's worth comes in as you go,
the last fifth when it is WRECKED. You pay for an object once, then order as many as you like for free.

COLLECTIONS
The 62 things to break are sorted into ten collections: the list on the left of the shop, or the wheel while it is open. Wreck
one of everything in a collection and it pays a bonus, once, worth about one more round of all of it. A green check marks what
you have wrecked, a yellow dot means there is something new in there you can afford.

fruits                watermelon, crate of apples, bananas, pineapple, coconuts, pumpkin, fruit stand
glassware             glass bottle, dinner plates, champagne tower, bottle crate, standing mirror, patio door, fish tank,
                      china cabinet
appliances            toaster, blender, microwave, water cooler, stove, washing machine, fridge
electronics           old TV, gaming PC, office copier, arcade machine, vending machine
music                 acoustic guitar, boombox, xylophone, drum kit, upright piano
furniture             wooden chair, toilet, bookshelf, grandfather clock
targets               can pyramid, pinata, straw mats, domino run, crash test dummy, brick wall
yard & street         garden gnome, flower pot, mailbox, fire hydrant, phone booth, greenhouse
vehicles              shopping cart, bicycle, moped, sedan, pickup, ice cream truck, school bus
homes                 doghouse, tent, dollhouse, outhouse, camper, log cabin, house

The domino run pays extra for a long chain: every domino that falls pays a little more than the one before it, as long as they
keep falling. The first one is at the front right, the red end. All 200 in one go bring in about $160 on top of the usual pay.

WEAPONS
26 of them in seven categories, on the right side of the shop (the wheel over that side goes through them). Wreck something
with every weapon in a category and it pays a bonus, once: a fifth of what the set costs. Whatever did the last damage gets
the credit, and a green check.

1 blunt               hands, claw hammer, frying pan, baseball bat, crowbar (pulls seams apart), sledgehammer
2 blades              machete, fire axe, katana
3 throwing            brick, bowling ball, grenade
4 power tools         nail gun, chainsaw (wood, not metal), freeze sprayer, cut-off saw, jackhammer
5 guns                revolver, shotgun, minigun
6 explosives          dynamite, sticky charges (up to eight, r sets them off), rocket launcher
7 heavy               anvil drop, air strike (six bombs in a row where you point), tank

Every hit stops the weapon for a moment, kicks the view and throws chips of whatever you hit; the thing that finally gives up
does it in a short slow motion. Nails stay where you shoot them, the revolver turns its cylinder, barrels and saw blades glow
when they get hot.

THE KATANA
It cuts in the direction your mouse is moving when you click; hold still and it alternates by itself. The blade really passes
through things: every square centimeter costs energy by material, so it goes through straw, melon and plastic, gets stuck in
thick wood, shatters glass, and rings off steel and stone.

THE FREEZE SPRAYER
It breaks nothing by itself. Hold it on something until that turns white, then hit it with anything: frozen parts shatter like
glass, whatever they are made of. Big parts take longer. It thaws again after some seconds. The sprayer gets credit for whatever
you wreck after freezing part of it.

MACHINES
The last entry in the list on the left of the shop. Buy one, put it down, press f. The first two only use things you own, and
you can pick which of them go in.

pitching machine      $150. throws anything up to the size of a crate at you, or straight ahead if you turn aiming off. The lamp
                      turns red and it beeps just before each throw. Set how hard and how often.
conveyor belt         $1,200. carries things past you, up to a fridge or a piano, and takes the rubble away at the other end.
                      Set how fast it runs and how much room there is between things.
shredder              $3,000. throw anything in the top that fits, up to a fridge or a piano. Two toothed rollers drag it down and
                      the scraps come out in front. What you throw in pays in full. Put it down near the far end of the
                      conveyor belt and the two dock: a lift takes over what reaches the end and drops it in. What goes
                      through without you touching it pays a tenth.

With anything you swing, you hit what is flying in if you look roughly at it and it is close enough, and a swing that comes a
moment early waits for it. Things you let go by pay nothing and are cleared away after a while.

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
src/forge.h    rounded edges and the shapes the weapons are made of
src/arms.h     the weapon categories and the models of all weapons
src/machbuild.h, machines.h   the pitching machine, the belt and the shredder: models, and how they work
src/game.h     you, tools, money, shop, HUD                          src/fx.h     dust, sparks, chips, drawing the world
src/audio.h    sound                                                 src/render.h Vulkan
src/ui.h       interface and its own hand-drawn letters              src/main.cpp window, input, loop
src/selftest.h breakit.exe --test start obj0-14 obj14-28 calm0-12 cut0-28 arms10-25 hold swing carry tank plays every object and tool by
               script in hidden windows, four at a time, and leaves a log and screenshots in test_results. The numbers pick
               objects, 0-62, or for arms weapons, 10-26. build.bat runs it when obj\autotest.txt holds the part names.
               models takes pictures of every weapon, feel0-26 uses each one and measures its kick, stop and slow motion.
               machpitch and machbelt run those two machines, with and without somebody swinging at what they bring. machshred
               feeds the shredder everything that fits, then docks it to the belt. freeze and domino try out those two.
shaders/       GLSL. With the Vulkan SDK installed build.bat recompiles them into src/spv, otherwise it uses what is there.
vkheaders/     Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT)
