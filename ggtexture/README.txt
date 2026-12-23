ggtexture
=========
Makes sets of tileable game textures. Pick a theme, generate eight matching textures, then move, add, restyle or delete anything
in them. Everything is computed on a torus, so whichever edges you ask to tile will meet. Run ggtexture_prebuilt.exe.

THEMES
  Sci-fi is the first one: clean paneling, acid design symbols, technical lettering, trims and insets, with ten color schemes.
  A set holds: wall, wall_b, floor, ceiling, graphic, trim (tiles across only), pillar (tiles down only), lights.
  Generate set      eight new textures
  Reroll texture    only the one you are editing
  New plates / New details (right side)   just the panels, or just what sits on them. Elements marked "Keep on reroll" stay.

EDITING
  Left panel: symbols (50, some grow a new shape for every "Shape number"), letters (8 faces, any text), trims (13), insets (8),
  panels, lines and bolts. Click one, then click in the texture to place it, or drag to give it a size.
  Finishes for symbols, letters and lines: painted, engraved, raised, chrome, glowing, satin (only the gloss changes).
  Click an element to select it: drag to move, square handles to resize, pink handle to rotate, everything else on the right.
  Click an empty plate to change its color, detail and height.
  Tiles across / Tiles down: turn either direction on or off. An edge that does not tile gets closed plates instead.
  Set colors: click a swatch to mix your own; the whole set follows.

VIEWS
  1  Edit           the texture, with its repeats dimmed around it
  2  Tile preview   endless, or 2 x 2 up to 8 x 8, with an optional line on every seam
  3  Corridor       the whole set in a room; drag to look, WASD or the wheel to walk
  The Lit / Color / Normal / Height / Rough / Metal / AO / Glow buttons show each map, tiled too.

KEYS AND MOUSE
  wheel               zoom                       right or middle drag   pan
  Ctrl+Z, Ctrl+Y      undo, redo                 Ctrl+D                 copy the selection
  Delete              delete                     Esc                    put the tool away / deselect
  [ and ]             one layer down / up        arrows                 nudge (Shift: further)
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
  src\doc.h      what a texture consists of, .ggt files        src\test.h    self test (runs when obj\autotest exists)
