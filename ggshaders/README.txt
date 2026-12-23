GGSHADERS
A node editor for shaders and visual effects, stocked with the shaders of the other sweatshop projects.
Run ggshaders_prebuilt.exe (Windows, a graphics card with Vulkan 1.3). Nothing has to be installed.

WHAT IT DOES
  Left      Effects: 51 ready-made ones to open and take apart. Nodes: 866 building blocks. Saved: your own.
  Middle    the picture on top, the nodes below. Every node shows what it makes.
  Right     the settings of the chosen node, or of all of them.
  A graph ends in one or more results:
    Screen      laid over the picture, or changing it (glitch, rain on glass, fire)
    Surface     a material on an object: color, height, roughness, metal, glow, see-through
    Sky         everything behind
    Particles   sparks, snow, leaves
  They can be combined: a fire on the screen plus sparks as particles is one effect.
  196 of the nodes are paints and grounds in a second version that wraps around an object.

NODES
  Left drag on the board      move the view, or the node under the mouse
  Wheel                       zoom
  Drag from dot to dot        connect. Drop a wire on empty board to pick a node that fits
  Right click                 add a node
  Double click a node         look at only that one in the big picture. Esc goes back
  Shift + drag                select several
  Click in the list           add a node. Shift + click plugs it in behind the chosen one
  Del  remove     F  show all     Space  pause
  Ctrl + Z / Y  undo, redo     Ctrl + C / X / V / D  copy, cut, paste, duplicate
  Ctrl + A  all     Ctrl + S  save     Ctrl + E  export

SETTINGS
  Drag a slider. Right click puts it back to its default, double click lets you type a number.

PICTURE
  Left drag  turn     Right drag  move the sun     Wheel  zoom
  The buttons below pick what is behind the effect: nothing, a table, a street, a valley, a studio or a photo.
  GLSL shows the finished shader code.

FILES
  Drop a picture on the window to use it as a node, a .ggs file to open it, or a .glsl file to add your own nodes.
  Your work is kept in session.ggs when you close the program. Folders are made next to the exe:
  saved\  pictures\  nodes\  exports\

EXPORT
  Vulkan effect   a folder in exports\ with readable GLSL, compiled SPIR-V, and a C++ header with everything in it.
                  Include the header and ggfx.h (also in the folder) and use it in your own Vulkan 1.3 program: nothing to link.
                  All settings stay adjustable while the program runs. How to call it is at the top of ggfx.h.
  Picture         one PNG, with a see-through background if the effect has one
  Frames          a PNG for each frame. Sprite sheet: all of them in one picture.
                  Loops are closed by fading the end into the beginning, so a few frames can look doubled.
  Texture maps    color, height, normal, roughness and glow of a surface, as tileable squares

YOUR OWN NODES
  A node is one GLSL function with a few comment lines above it. Put the .glsl file into nodes\ : it appears at once and is
  reloaded whenever you save it. Mistakes are shown with their line. nodes\NODES.txt explains everything, with an example.

GOOD TO KNOW
  A flat pattern on a round object has seams where its sides meet. Set "Lay it on" of the Surface node to flat, or use a cube.
  The nodes are reworked copies. Lights, shadows and fog of the games were left out of materials, and shaders that
  only make sense with one game's own data (its maps, its ray tracer) were not brought over. The origin is written on each node.

BUILDING
  build.bat needs Visual Studio Build Tools or g++, and glslc from the Vulkan SDK only if you change the shaders of the interface.
  Exported shaders are compiled by the program's own GLSL compiler (src\glsl.h).
  Self-test: write words into obj\autotest and build. nodes (compile every node, check it with spirv-val and
  glslc), presets and sheets (draw all effects and nodes), compare (pictures against glslc's), ui (work the interface), export,
  harness (build a separate program out of exported effects and compare its pictures). Pictures and the log go to obj\test_results. It never opens a window or touches the mouse.

  The lettering is "Trace", drawn for this program.
