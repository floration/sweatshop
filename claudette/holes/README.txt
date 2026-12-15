CUSTOM HOLES
============

Every .txt file in this folder (except this one) is a hole. They show up in the game under CUSTOM HOLES,
for 1 to 4 players. Edit a file and pick LOOK IN THE FOLDER AGAIN to reload without restarting.
If a file has a mistake the menu says which file and what is wrong (claudette.log has the details).

the_cat_flap.txt is an example to copy.


THE FILE
--------
  name: THE CAT FLAP            up to 24 characters
  par: 2                        1 to 7
  theme: garden                 garden, seaside or midnight
  tip: Up the ramp...           one line shown before the hole starts
  tiles:                        the map, one character a tile (1 m), north at the top, up to 40 x 40
  heights:                      optional: the height of each tile, same layout as tiles:
  feats:                        optional: moving things and decorations, one per line (or separated by ;)
Lines starting with # are comments.


TILES
-----
  .  nothing (a railed edge)          _  a chasm (an open edge: fall off and it's out of bounds)
  o  turf                             T  the tee (exactly one)          H  the cup (exactly one)
  s  sand (slow)                      i  ice (fast)                     w  water (one stroke penalty)
  x  a block, 0.5 m high              X  a tall block, 1 m high
  1-9 (not 5)  a boost pad pushing the way that digit points on a number pad (8 north, 6 east, 3 south-east ...)


HEIGHTS
-------
  0-9  the tile's level, 0.25 m a step (. or a space is 0)
  ^ > v <  a ramp rising to the north / east / south / west. A run of ramp tiles shares the climb from the
           level before it to the level after it. A ramp that ends at a drop or a chasm is a kicker: the ball flies.


FEATURES (x and z are in tiles: x east from the left edge, z south from the top, 0.5 is the middle of the first tile)
--------
  b x z [radius]                           a bumper (bounces the ball off harder than it came in)
  p x z [radius]                           a post
  r x z halfLength speed phase             a spinning bar (speed in radians a second, minus for the other way)
  m x z speed N|E|S|W                      a windmill facing that way
  l x0 z0 x1 z1 halfX halfZ period phase   a block sliding between two points (period in seconds, phase 0-1)
  t x z toX toZ exitHeadingDegrees         a teleporter pad (0 = the ball leaves heading north, 90 east)
  c x0 z0 x1 z1 period phase               Claudette: strolls from one point to the other, naps, strolls back, naps.
                                           Napping, she swats any ball that stops within reach.
  decorations (no effect on the ball):     k Claudette statue, g gnome, f flowers, u umbrella, q lamp  -  all: x z yawDegrees scale
