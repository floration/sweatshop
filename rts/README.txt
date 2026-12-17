RTS
===

An isometric real-time strategy on a 128x128 grid, 640x360 base resolution
(integer-scaled to the window). The ground is a smooth lit heightfield
(Comanche / Delta Force style): rolling hills, river banks cut down to flat
water, rocky crags where the boulder fields are, and terraced mountains
up to ~10 levels high: flat shelves stepped by sheer cliffs, with the odd
walkable ramp up. Canyon country (Grand Canyon style): six winding
canyons cut down through raised red-rock mesas, with banded sandstone
walls that step down in ledges to a flat canyon floor, and here and
there a long gentle trail up to the mesa top. Bases, river banks and a valley pass cut along the
lowest route from base to fortress stay flat. 4 terrain vertices per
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
  to keep steering). On an enemy it attacks, Dota style: he runs until
  it's in range (14), stops, turns to it, winds up (0.25 s), fires, winds
  down (0.25 s) and waits out the cooldown, then goes again until it dies
  or you give another order (one shot every 0.7 s, 20 damage). Shots are
  hitscan: the damage lands the instant he fires, shown as a thin tracer.
  ACCURACY: every shot inside half the range is a sure hit; past that the
  chance drops in a straight line to 50% at full range (75% at 3/4). A
  miss zips past the target and kicks up dirt behind it. Buildings are
  always hit. Enemies follow the same rule with their own ranges
  (troopers 7, runners 5, bruisers 4, fortress 9).
  Moving during the wind-up cancels the shot; moving during the wind-down
  just cuts it short. Every soldier fights the same way (troopers 0.3 s
  wind-up, bruisers a slow 0.45 s, runners a quick 0.15 s).
  Skills sit on hotkeys. Q: grenade, thrown at the cursor (up to 7 cells),
  arcs over and blows up for 75 damage around it (less towards the edge,
  half to buildings, breaks walls). 6 s cooldown.
  CLIFFS: ground steeper than about 56 degrees (F1 shows cliff cells in
  orange) can't be climbed: click the top of a cliff and he runs to the
  nearest foot of it (or round by a ramp or trail if there is one) and
  stops ("Too steep to climb"). Going DOWN is another matter: send him
  over the edge and it takes his feet out: you lose control and he tumbles
  down as a ragdoll, bouncing and spinning off the rocks, and dies where he
  stops (or in the water at the bottom). His pathing goes round cliffs when
  that's not a huge detour, so a fall is on you. Enemy soldiers route round
  cliffs and keep their feet.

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
  Movement is free, not grid based. A* runs on a half-tile search grid
  (256x256) to find the way round walls and water (no corner cutting,
  connected-component checks so unreachable clicks go to the nearest
  reachable spot), then the route is pulled tight into straight runs at
  any angle that only bend where something is in the way, ending exactly
  on the clicked point. Soldiers never collide with each other.
  A group runs in formation: one route for the group, every soldier
  following it at his own offset so they keep their spacing as a loose
  block. Each man holds his place loosely (drifts in towards the route by
  his own amount, runs a touch ahead or behind, weaves a little), so it's
  part block, part column; narrow spots squeeze the block (soldiers let whoever is further
  along go first, so they file through) and it opens up again after.
  A group stops in a loose cluster around the click: free spots about
  half a cell apart (a jittered spiral, clear of walls and of anyone
  already standing there). Spots are handed out by where each soldier
  ends the run, so the front of the block takes the deep spots and the
  back the near ones; nobody runs through the group. Idle soldiers that
  end up on top of each other ease a step apart. Path requests are queued
  with a per-frame time budget.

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
