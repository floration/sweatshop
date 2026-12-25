GGSOFT BRANDING

  ggsoft-plate.png    the picked logo on one page: sizes, icon, colors
  svg\                vector files, use these whenever you can
  png\                the same with see-through gaps, plus icons and a splash screen
  products\           product pictures: mice, boxes, T-shirt (3D renders, not real products)
  ggsoft-round*.png   the sheets that led to it

THE LOGO
  A square plate. GG is cut out of the solid half as three rails, SOFT stands solid in the framed half.
  Outside corners are sharp. Inside corners of SOFT are rounded, on the T only the left one.

COLORS
  Ink #1D1C1A   Paper #E8E3D3   Red #B3321F   Blue #1E4A78   Green #1F5A4C   Ochre #C98A1B
  The main color pair is not picked yet.

TYPE
  Small text is Corner Office, one of our own fonts (..\..\fonts\ttf\17-clean-sans).

RULES
  - Below about 300 pixels wide use the "small" files, they have two fat rails instead of three.
  - Below about 90 pixels use only the icon.
  - No outlines, shadows, gradients or tilting.
  - No (R) sign unless the name is really a registered trademark.

BUILD
  ..\build.bat makes every file again (needs Node and Edge or Chrome).
  tools\plate.mjs draws the logo. The product pictures need Blender 5.3 and are only rendered
  when obj\products.req exists, with a line like: mice,box,wear,range 100 256
