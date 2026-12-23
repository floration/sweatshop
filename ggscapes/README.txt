GGSCAPES
A generator and catalog of landscapes, skies and world objects for making games.
Windows, Vulkan. Run ggscapes_prebuilt.exe, nothing to install.

WHAT IS IN IT
  Lands     hangtown, hanging   the upside-down city as the game grows it, ten districts
            hangtown, standing  the same city the right way up: same seed, same streets
  Skies     nine from hangtown, one that drifts through eight of them, and any .hdr of yours
  Objects   46 from hangtown: houses, towers, islands, trees, cars, lamps, cranes, shop fronts...
  Saved     what you kept
  The other projects' landscapes come next.

WAYS TO LAY A LAND OUT
  Loop       one 512 m tile that meets itself on every side
  Endless    no two tiles the same, and the edges always meet
  Surface    wrapped onto a cylinder, a sphere or a torus, outside or inside, 1 to 4 tiles around
             (on a torus a standing land is outside and a hanging one is inside the tube)
  Set piece  a square or round piece cut out of a tile; pick the spot on the little map.
             A saved piece is stored stone for stone, so it never changes.

CONTROLS
  left drag          orbit
  right drag + WASD  look and fly (Q/E down and up, Shift faster)
  middle drag        pan
  wheel              closer / further
  F                  frame it          R    new seed
  H                  hide the panels   F12  picture into exports\
  Ctrl+S             save
  sliders            double click to type a number, right click for the default
  drop a .hdr on the window to add it as a set sky

EXPORTS (into exports\ next to the exe)
  Export model   .glb with vertex colors; the layout you see (tile, surface or piece)
  Height maps    16-bit heights plus masks
  Export sky     .hdr panorama plus six cube sides
  Keep as a set sky   the sky becomes a fixed .hdr in hdri\
  Saves are in saved\.

NOT THERE YET
  Placing objects into a landscape by hand.

BUILDING
  build.bat finds Visual Studio Build Tools (or g++), builds ggscapes.exe and copies it to
  ggscapes_prebuilt.exe. Shaders are embedded; with the Vulkan SDK's glslc around they are recompiled.
  ggscapes.exe --validate turns on the Vulkan validation layer and writes ggscapes.log.

  Self-test: put words in obj\autotest (check lands street layouts objects skies ui files, all)
  and run build.bat. Log and pictures go to obj\test_results\.
  "check" compares hangtown's ten districts with the game's own generator.

ADDING A GENERATOR
  src\scape.h          what a land is made of: TileData, parts, meshes, layouts
  src\gen_hangtown.h   how hangtown does it: meshes into the library, knobs, presets, objects, skies
  src\hangtown\        hangtown's own generator and models, taken over with small changes
  A new project gets its own gen_<name>.h and a line in GENS[].

FONT
  Datum, drawn for this program (src\font_datum.h).
