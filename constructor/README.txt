CONSTRUCTOR
===========

A construction sandbox. Build real structures out of real materials at their real sizes, then tear them
down with a sledgehammer, a saw, a torch, explosives, a bulldozer or a wrecking ball.

Run constructor_prebuilt.exe (Windows 10/11, any graphics card with Vulkan 1.3).
It opens on a demo site: a stud-framed shed with OSB, drywall, a window and a 2x10 roof; a 20' block wall
on a footing; a deck on piers; a reinforced concrete portal; and a small steel frame with block on top.


HOW IT WORKS
------------
Every piece is a box of a real material at its real size: a 2x4 is 1-1/2" x 3-1/2", a CMU is 7-5/8"
nominal 8x8x16, a W8x18 is 8" deep. Mass, stiffness and strength come from the material (SPF lumber,
plywood, OSB, gypsum board, concrete block, clay brick, concrete, steel, glass).

Pieces that touch are tied by a JOINT made of whatever holds them: so many nails or screws along the
contact, a glue line, a mortar bed, cast concrete, anchors, bolts, a weld, or nothing at all (friction).
Each joint can take so much pull, shear, bending and twist.

Everything connected to the ground is solved as a frame, 6 degrees of freedom per piece, for the force in
every joint under gravity and whatever is pushing on it (debris resting on it, the dozer blade, the ball,
a blast). A joint pulled, sheared, bent or twisted past its capacity lets go. A piece whose own bending,
tension, crushing, shear or buckling capacity is exceeded snaps where the moment is worst. A block that
is only resting tips over when its load leaves the middle of its base.

Whatever loses its path to the ground falls as rigid-body debris, and a hard landing can break it up.
Fresh concrete needs 10 seconds to cure and is weak (and held by its formwork) until then. Wood burns,
chars and loses strength; fire climbs through what it touches. Steel softens above 400 C.
Explosives use TNT-equivalent overpressure (Kinney-Graham): close in they pulverise (brittle stuff
first), further out they push, and unreinforced block walls and unbraced decks are as fragile as the
real thing. Press V for the stress view to see how hard every piece is working.


CONTROLS
--------
Esc              menu (demo site, empty lot, save, load, settings, controls)
WASD / mouse     walk and look     Shift run     Space jump     C fly (Space / Ctrl up and down)
1-5              materials: lumber, sheets, block and brick, concrete, steel
6 sledgehammer   7 saw   8 torch   9 charges   0 machines

Building (1-5)
  LMB place      RMB remove      wheel pick the item      Z / X shorter / longer
  R turn (which way the length runs)    T roll (which way the width faces)
  F fasteners: nails, screws, glue, none      G grid: 1/2", 4", 8", 16"      hold Shift for a 1/2" grid
  B rebar / grout for concrete and block      Q copy the piece you are looking at      Ctrl+Z undo
  The grid lines up with the piece you are building on, so studs at 16" land on the plate's layout.

Sledgehammer     hold LMB to swing
Saw              hold LMB on a piece to cut it where you aim (sheets are cut across your view)
Torch            LMB burns wood and heats steel, RMB is the extinguisher
Charges          wheel picks the size (0.1 to 10 kg TNT), LMB sticks one on, RMB fires them all in
                 sequence, Z clears them
Machines         wheel picks dozer or crane, LMB delivers one where you look, RMB sends it away,
                 E gets in and out
  Dozer          W/S drive, A/D steer
  Crane          A/D swing, W/S boom up and down, Space/Ctrl hoist up and down (one crane on site)

V stress view    M slow motion    P pause physics    F5 save    F9 load    F11 fullscreen    F12 screenshot

Settings are kept in constructor.cfg and the saved site in constructor_site.txt next to the exe.


BUILDING FROM SOURCE
--------------------
Run build.bat. It uses Visual Studio or its Build Tools (found with vswhere), or g++ if that is all there is,
and on success copies constructor.exe to constructor_prebuilt.exe. If the Vulkan SDK is installed the
shaders in shaders\ are recompiled into src\spv\ first; otherwise the committed SPIR-V is used.

Raw C++17, Win32 and Vulkan (vulkan-1.dll is loaded at runtime; the Khronos headers are in vkheaders\).
No other libraries. All sound is synthesized. The HUD font, "Plate", is drawn by hand in src\font_plate.h.

src\sim.h       materials, the catalogue, joints, the frame solver, rigid bodies, fire, blasts
src\main.cpp    the site, player, tools, machines, particles, HUD, menus, save/load
src\render.h    the Vulkan renderer (shadows, low-res HDR scene, ink outlines, dither)
src\audio.h     the synthesizer and mixer

Developer checks (obj\ is never committed): create an empty file obj\selftest and build.bat also runs a
windowless test that builds the demo site, lets it settle, drives the dozer, starts a fire and sets off
charges, and prints what stood and what fell. Create obj\takeshots and it renders a screenshot tour into
obj\shots\ from a window parked off the edge of the desktop.
