ggtexture
=========
Makes sets of tileable game textures. Pick a theme, generate a matching set, then move, add, restyle or delete anything in it. Everything is computed on a torus, so whichever edges you ask to tile will meet. Run ggtexture_prebuilt.exe.

THEMES
  Sci-fi is the first one: machined hull modules with deep chamfers, pockets, grilles and rolls, plus acid design symbols and
  small industrial decals, with twenty color schemes. The first ten (Bulkhead to Interface) suit it best.
  A set holds several variants of every piece; Size (top bar) says how many:
                      small  medium  large                       small  medium  large
    walls               1      4       6     ceilings              1      3       5
    tech walls          1      4       5     graphics              1      3       5
    almost clean walls  3      6      10     trims (across only)   1      4       8
    clean wall          1      1       1     pillars (down only)   1      4       8
    floors              1      4       7     lights                1      4       8
  Changing the size keeps the textures that are already there. All together 12, 37 or 63 textures.
  Clean and almost clean walls are for filling in between the busy ones. They share one plating and are equal, pixel for pixel,
  along their edges, so within a set they go next to each other in any order. New plating changes it on all of them at once.
  Generate set      a whole new set
  Reroll texture    only the one you are editing
  Add variant       one more of the kind you are editing        Remove   takes it out (Undo brings it back)
  Design (right side)   how a texture is built: Cross brace, Truss, Shoulder bands, Core module, Columns, Spine, Channel, Rack,
                        Grating, Sign, Strapped hull (ribs, straps, hazard strips), Lockers (a dense wall of cabinets),
                        Exposed pipes (posts, beams, braces, pipes), Console (screens, keys, knobs), Interface (flat graphic
                        plates with holo foil), Deck plates (six quiet floors), Almost clean (14 kinds of small detail), Clean,
                        Emblem (one huge symbol), or the older Plate grid. Trims, pillars and lights have eight designs each. New variation draws the same design again with other
                        proportions. Colors made for Strapped hull to Interface, in order: Strapped, Foundry, Ivory, Cockpit, Interface.
  Elements marked "Keep on reroll" stay.

EDITING
  Left panel: symbols (59, some grow a new shape for every "Shape number"), letters (10 faces, any text), trims (13), insets (14),
  shapes (13), panels, lines and bolts. Click one, then click in the texture to place it, or drag to give it a size.
  Finishes for symbols, letters and lines: painted, engraved, raised, chrome, glowing, satin (only the gloss changes), holo foil.
  The Pipe shape has three routes (slanted jog, square jog, elbow); the Cyber plate has a new outline for every Shape number.
  Shapes are what the modules are made of: a flat face at any height, a raised or sunken relief, or just a cut line, with
  chamfered, rounded, soft, stepped or coved edges and an optional seam around them.
  Mirror (above the texture, and on every element) keeps the copies left/right, up/down or both in step while you edit one.
  Click an element to select it: drag to move, square handles to resize, pink handle to rotate, everything else on the right.
  Click an empty plate to change its color, detail and height.
  Tiles across / Tiles down: turn either direction on or off. An edge that does not tile gets closed plates instead.
  Set colors: click a swatch to mix your own; the whole set follows. "Bare metal" turns that color from paint into metal.

VIEWS
  1  Edit           the texture, with its repeats dimmed around it
  2  Tile preview   endless, or 2 x 2 up to 8 x 8, with an optional line on every seam
  3  Wall           an endless wall seen at an angle, with real depth and shadows; drag to turn, right drag to slide, wheel to zoom
  4  Corridor       the whole set in a room; drag to look, WASD or the wheel to walk
  The Lit / Color / Normal / Height / Rough / Metal / AO / Glow buttons show each map, tiled too.

KEYS AND MOUSE
  wheel               zoom                       right or middle drag   pan
  Ctrl+Z, Ctrl+Y      undo, redo                 Ctrl+D                 copy the selection
  Delete              delete                     Esc                    put the tool away / deselect
  [ and ]             one layer down / up        arrows                 nudge (Shift: further)
  Page Up, Page Down  previous, next texture     wheel on the strip     scroll through the set
  F                   fit the view               Ctrl+O, Ctrl+S         open, save a set (.ggt)
  Ctrl + and Ctrl -   big or small interface     Ctrl+wheel on a slider small steps
  While placing:      Ctrl keeps the tool for the next one, Shift lays a trim vertically
  While dragging:     Alt turns snapping off, Shift moves in a straight line or stretches a symbol freely
  Alt+drag            pulls a copy off the element

EXPORT
  Goes to exports\<theme>_<set number>\ next to the exe, at x1, x2 or x4 (up to 4096 pixels), redrawn at that size, not upscaled.
  Per texture: _color _normal _height (16 bit) _rough _metal _ao _glow, _orm (occlusion, roughness, metal in R, G, B) and
  _lit, which has the lighting baked into the color for games without PBR. Normals: OpenGL or DirectX style.

YOUR OWN FONTS
  Put .ttf or .otf files in a folder called fonts next to the exe; they show up under Letters on the next start.

BUILDING
  build.bat finds the Visual Studio Build Tools (or g++) and makes ggtexture.exe, then copies it to ggtexture_prebuilt.exe. With
  the Vulkan SDK installed it also recompiles shaders\ into src\spv\. Raw C++17 and Vulkan, no libraries.
  src\stamp.h    symbols and lettering as distance fields      src\theme.h   themes: colors, words, recipes
  src\compose.h  turns elements into maps                      src\app.h     the editor
  src\hull.h     the module designs                            src\shape.h   the outlines shapes are cut from
  src\doc.h      what a texture consists of, .ggt files        src\test.h    self test (runs when obj\autotest exists)
