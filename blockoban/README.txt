BLOCKOBAN
=========

Grid-based sokoban-style sandbox with tetrominoes and gravity.
Plain HTML + JavaScript in one file (index.html), no libraries, no build step.
Just open index.html in a browser.

Controls
--------
  Mouse click   select a piece
  A / Left      tumble the selected piece left (rotate counter-clockwise)
  D / Right     tumble the selected piece right (rotate clockwise)
  Tab           select next piece (Shift+Tab: previous)
  Z / U / Bksp  undo
  R             reset the map

Rules
-----
- Pieces don't spin in place: they tip over a corner of their bounding box
  (the white dots under the selected piece, marked A and D), like rolling a box.
- Gravity: anything not resting on ground, or on a piece that is, falls.
  Pieces stack on each other.
- Riders: anything resting on the tumbling piece (and anything on that, etc.)
  gets lifted and rotated along with it as one rigid group. If the group
  doesn't fit, the piece tumbles alone and the riders slide off.
- Climbing: if the tumble is blocked, the piece tries landing 1, 2... cells
  higher, up to one less than its own height. So a standing I can tip onto a
  3-high ledge, an O can climb a 1-high step, a flat I can't climb at all.
- Moves are checked along the whole swing, not just where the piece lands,
  so nothing can rotate through a wall or another piece.
- Pushing: if it can't tumble or climb, the piece slides one cell that way and
  shoves everything in front of it (chains too). Walls stop the whole chain.
- Standing up: if even the push is blocked by terrain, the piece rotates in
  place against the wall, lifting itself onto a step if it has to. From
  there the next tumble can climb up onto the next step.

The sandbox map has all seven pieces (I O T S Z J L), a hill, a floating
ledge and some stairs.
