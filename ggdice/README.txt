ggdice - a studio for making shiny board game dice

Run ggdice_prebuilt.exe (Windows, any graphics card with Vulkan). Nothing to install.

WHAT IT DOES
  D4, D6, D8, D10, D%, D12, D20 and D30, up to 12 dice in a set. Every die is ray traced: light bends through the resin,
  bounces off flakes of glitter and gold leaf, and throws colored light on the table. The picture gets cleaner the longer
  you leave it alone, then the graphics card goes idle.

  Body      clear, cloudy or solid resin, or solid metal; eight patterns; soft or razor edges; frosting; shimmer;
            brilliance up to diamond; rainbow fire
  Inside    glitter (also holographic), metal leaf, and a core: pearl, eyeball that watches you, planet, ember, liquid metal
  Numbers   any font on your PC, paint color, metallic or glowing paint, inlaid edge trim. Every side can be a number, pips,
            text, one of 24 symbols, your own drawing, or blank
  Table     six kinds of light, five surfaces, camera blur, glare, sound, and a fairness test that throws the die 2000 times

  "Whole set" sends changes to every die, "This die only" to the picked one. 24 ready-made looks, or press Surprise me.

CONTROLS
  Left drag on the table    look around            Wheel        zoom
  Left drag on a die        pick it up, fling it   Click a die  work on that die (and that side of it)
  Right drag on a die       turn it                Space        roll everything
  L  line up    C  close-up    P  picture    Ctrl Z / Ctrl Y  undo / redo    Ctrl S / Ctrl O  save / open    Delete  remove die
  Wheel over a slider nudges it.

FILES
  Save       a .dice text file with the whole set
  Picture    a clean 2560 x 1440 PNG without the interface
  3D print   the picked die as a watertight STL in millimeters with the engraving cut in (a standard D6 is 16 mm)

BUILDING
  build.bat uses Visual Studio Build Tools (found with vswhere) or g++. Raw C++17 and Vulkan, no external libraries;
  vulkan-1.dll is loaded at runtime. Shaders are recompiled if the Vulkan SDK is installed, otherwise src\spv is used.
  If obj\autotest exists the build also runs the self test (pictures and logs in test_results\).

  src\model.h  shapes, numbering, looks, save format     src\phys.h  rolling
  src\art.h    letters, symbols, engraving               src\stl.h   3D print mesh
  src\vk.h     Vulkan                                    src\ui.h, src\app.h  interface
  shaders\common.glsl  the inside of a die

  Interface font: Determination.
