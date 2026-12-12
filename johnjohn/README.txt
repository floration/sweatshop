JOHNJOHN: MEATWORLD
===================

A first-person open world made entirely of meat. The ground is skin over flesh, fat and muscle, threaded
with veins that bleed, tunnelled by arteries, with lakes of blood, giant ribcages, molars and polyps
poking out of it, and eyes in the dirt that follow you around. The whole world breathes and throbs to a
heartbeat. Chew it apart, fleshcraft what you chew, and grow creatures out of blocks to do the work.

Run johnjohn_prebuilt.exe (Windows 10/11, a graphics driver with Vulkan 1.3).
Start a fresh world with:  johnjohn_prebuilt.exe -new   (or CTRL+N in game)

CONTROLS
  Mouse            look (click the window to grab the mouse, ESC lets go)
  WASD             move            SHIFT sprint        SPACE jump / swim up
  F                fly on/off (SPACE up, CTRL down)
  Left mouse       hold to chew a block (or to take a creature apart again)
  Right mouse      place the selected block
  Wheel / 1-9      pick a block from the hotbar
  Right mouse on a Bladder         take everything out
  SHIFT+Right mouse on a Bladder   feed your raw meat in (for Digesters)
  TAB              fleshcraft menu (click to craft, SHIFT+click for 5)
  F1               help            F5 save            F11 / ALT+ENTER fullscreen
  F12              screenshot (PNG into shots\)

"johnjohn.exe --shots" renders a fixed screenshot tour (world, an eye, a ribcage, a creature farm,
fleshcraft) into shots\ and quits without saving. build.bat runs it once when a file named shots.req exists.

The world saves to johnjohn.sav next to the exe on exit, on F5 and every two minutes.

CREATURES
Stack two body blocks and put a Heart on top. The three blocks wake up as a creature that works
around the spot where it was born:
  2 Muscle  + Heart  ->  Gnawer    quarries a 9x9 pit, always chewing the highest meat first
  2 Bone    + Heart  ->  Hauler    picks up loose drops nearby and fills the nearest Bladder
            (Bone Brick works too)
  2 Fat     + Heart  ->  Brooder   lays Blood, Fat and Marrow every few seconds
  2 Stomach + Heart  ->  Digester  takes 6 raw meat (skin/flesh/fat/hair/gristle) out of a Bladder
                                   and puts 1 Ichor back
Hold left mouse on a creature to dismantle it and get its heart and body back.

A good first farm: a Gnawer in a meaty hill, a Hauler next to it, a Bladder between them, and a
Digester beside the Bladder. The Gnawer digs, the Hauler fills the Bladder, the Digester turns it to Ichor.

FLESHCRAFT
  Bone x2                              -> 4 Bone Brick
  Flesh x3                             -> Muscle
  Skin x4, Hair x2                     -> Bladder
  Blood x3, Muscle x2, Marrow x1       -> Heart
  Flesh x4, Gristle x2, Fat x2         -> Stomach
  Fat x1, Blood x1                     -> 2 Pus (a glowing block)
  Ichor x12, Teeth x8, Eye x4, Marrow x6 -> The Sovereign Brain. Place it to win.

Where things are: Skin on top, Flesh under it, Fat in yellow seams, Muscle deeper down, Bone near the
bottom. Veins (purple-threaded flesh) bleed Blood when chewed. Marrow sits below y 24 and in the spines
of ribcages. Teeth stick out of the ground as molars and hide underground. Eyes are on the surface.
Hair grows in tufts, Gristle makes polyp stalks with glowing Pus heads.

BUILDING
build.bat finds Visual Studio (Build Tools) through vswhere, or falls back to g++. It builds
johnjohn.exe and copies it to johnjohn_prebuilt.exe. If the Vulkan SDK's glslc is installed, the GLSL in
shaders/ is compiled to SPIR-V into src/spv/*.inc first; otherwise the committed .inc files are used.
No libraries: Win32 for the window, input and audio (waveOut, every sound synthesised), Vulkan loaded
from vulkan-1.dll at runtime with the vendored headers in vkheaders/.

Source: src/world.h (blocks, terrain, meshing), src/game.h (player, creatures, crafting, HUD),
src/render.h (Vulkan), src/audio.h, src/main.cpp (window and loop), shaders/ (procedural meat textures).
