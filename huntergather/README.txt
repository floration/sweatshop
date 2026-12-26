HUNTERGATHER (working title)

You are the curator of an empty museum. Pick things up around town, sell them
or put them on display, buy better tools and a bigger museum, and end up with
everything in the world under one roof.

STATUS
There is no game yet. The art style is being picked first:

  styles\1_field_plate.png   copper engraving with watercolor, a page from an old nature book
  styles\2_diorama.png       handmade miniature: flocked grass, painted plaster, painted sky
  styles\3_woodblock.png     Japanese print: flat pigments, ink outlines, wood grain
  styles\4_cartridge.png     late 90s console: low poly, chunky texels, dithering
  styles\5_enamel.png        cloisonne: glossy colored glass between gold wires

2, the diorama, was picked. Seven versions of it to choose between:

  styles\2A_clay.png         modeling clay: pressed on leaves, dents, soft edges
  styles\2B_wool.png         needle felt: fuzz on everything, stitched paths
  styles\2C_toy_box.png      painted wooden toys: grain, lacquer, chipped edges
  styles\2D_old_exhibit.png  a dusty museum case: dry grass, faded paint, wooden frame
  styles\2E_after_hours.png  the original diorama at night, lit by its little lamps
  styles\2F_medium_poly.png  late 2000s console look: medium poly models, detailed painted textures
                             (its tiling textures are in styles\textures, painted by tools\wii.py;
                             render it on its own with "final 2F")
  styles\2G_marionettes.png  string puppet theater: carved lacquered heads, plywood trees,
                             a foil pond, cotton clouds on threads (tools\marionette.py, on its
                             own with "final 2G"; "final 2G close" also puts close-ups in obj\)

All of them show the same scene. They are mockups rendered in Blender, not
screenshots of a game.

RENDERING THEM AGAIN
Needs Blender 5.3. Write "final 1 2 3 4 5" or "final 2A 2B 2C 2D 2E" (or
"draft 3") into styles.req and run build.bat. Don't mix the two groups in one
run. The scene and the first five are in tools\styles.py, the versions of 2 in
tools\variants.py.

FIRST SMALL BUILD, AFTER THE PICK (proposal)
  - one town with a meadow, trees and a pond, plus the museum you can walk into
  - about 25 things to find: rocks, fruit, bugs, fish, a few gems and fossils
  - sell or display each one; a collection book shows what is missing
  - bare hands first, then net, rod, shovel and pickaxe, each with one upgrade
  - one museum expansion, and the rowboat to one small island as the ending
