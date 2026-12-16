RTS
===

An isometric real-time strategy on a 128x128 grid, 640x360 base resolution
(integer-scaled to the window). The ground is a smooth lit heightfield
(Comanche / Delta Force style): rolling hills, river banks cut down to flat
water, rocky crags where the boulder fields are, 4 terrain vertices per
tile with slope lighting and colour grit. Everything stands on the ground
height. The camera keeps a top-down iso pitch but turns freely: right drag
swings it around your man. Walls, crates, ruins and buildings are real lit
boxes so they turn with it, soldiers pick the sprite facing that matches
the view, and running speed stays the same on screen at any angle. Your base is in one corner, the enemy
fortress in the other. You play ONE soldier: clear the enemy camps, hold
off the waves and raze the fortress. Enemy squads move with the group
formation system below. If you fall you're back at the barracks after 4
seconds; lose the barracks and it's over.

YOUR SOLDIER
  Left click is the action button. On open ground it runs there (hold it
  to keep steering). On an enemy it attacks: standing, he closes in until
  it's in range and shoots; already running somewhere, he keeps running
  and shoots it over his shoulder on the way. Shots fly flat in a straight
  line: they hit the first enemy they pass through, stop on walls, crates
  and buildings, and drop after 10 cells. To shoot he turns to face the
  target (a few frames, during which he slows down) and runs on sideways
  or backwards: 65% speed sideways, 50% backwards.
  Skills sit on hotkeys. Q: grenade, thrown at the cursor (up to 7 cells),
  arcs over and blows up for 75 damage around it (less towards the edge,
  half to buildings, breaks walls). 6 s cooldown.

Run rts_prebuilt.exe.

UNITS
  The soldiers are murk's drowned infantry (cowl, visor plate, lamp eyes,
  rags), rebuilt from murk's model code and baked at startup into 16 px
  tall sprites in 8 facings: idle, run, fire, prone fire, die, explode.
  Trooper   rifle, good range
  Bruiser   bigger, tough, heavy short-range rifle
  Runner    cheap, quick-firing revolver, sees furthest, no rags
  Every soldier walks at the same constant speed on any ground: full speed
  at once, no speeding up or slowing down. Speed is measured on screen, so
  running up/down looks as fast as running left/right (the iso view would
  otherwise squash vertical runs to half speed); routes are costed the
  same way. Soldiers that keep shooting from one spot go prone (they take 40% less
  damage) and get up when they move. Heavy hits blow a man apart.

CONTROLS
  Left click ground          run there (hold to steer)
  Left click enemy           attack it
  Right drag                 turn the camera around your man
  Q (or G)                   throw a grenade at the cursor
  X                          stop (and drop the attack)
  B                          walls: drag a line, right-drag removes
  WASD / arrows / edge       scroll (middle drag too)
  Mouse wheel                zoom (3 levels)
  Space                      look at your man (hold to follow him)
  V                          jump to last alert
  Home                       jump to barracks
  F1                         pathing debug view (paths, costs, A* stats)
  F2                         help overlay
  F5                         new random map
  F11 or Alt+Enter           fullscreen
  Esc                        cancel / pause

PATHFINDING
  The movement grid is half the map grid: each tile is 2x2 nav cells
  (256x256 in all) and soldiers walk half-tile to half-tile, through each
  nav cell's centre. 8-direction A* on it for the quickest walk (ground
  doesn't slow anyone),
  no corner cutting, connected-component checks so unreachable clicks go
  to the nearest reachable spot. Soldiers never collide with each other.
  A group runs in formation: one route for the group, every soldier
  following it at his own offset so they keep their spacing as a loose
  block. Each man holds his place loosely (drifts in towards the route by
  his own amount, runs a touch ahead or behind, weaves a little), so it's
  part block, part column; narrow spots squeeze the block (soldiers let whoever is further
  along go first, so they file through) and it opens up again after.
  A tile holds up to 5 soldiers, laid out like the five on a die (centre
  first, then the corners of an X); a group order fills the clicked tile
  and spills the rest into the closest tiles (the side the group comes
  from first). Slots are handed out by where each soldier ends the run,
  so the front of the block takes the deep spots and the back the near
  ones; nobody runs through the group. Soldiers that stop anywhere settle onto a
  free slot of their tile. Path requests are queued with a per-frame time
  budget.

BUILD
  build.bat finds Visual Studio Build Tools via vswhere (falls back to
  g++), unpacks the SBS .rar packs from uploads/ with Windows tar into
  packs/, copies the tiles and their Tiled .tsx files into assets/,
  compiles the shaders with glslc from the Vulkan SDK into src/spv/,
  embeds everything in the exe as resources and builds rts.exe, then
  copies it to rts_prebuilt.exe.
  Create an empty obj\autotest file to have the build run a headless test
  (rts.exe --shots) that writes screenshots and a log to test_results/.

CREDITS
  Tiles: SBS isometric packs (Overworld, Stone Soup, Crates).
  Font: Determination.
  Raw C++17, Win32 and Vulkan (vulkan-1.dll loaded at runtime), no
  libraries. Unit sprites are generated at startup.
