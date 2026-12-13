SLICKERZ
========

Police tower defense meets incremental roguelite, in an endless procedural downtown at night.

A gang wants the city. First they go for TOWN HALL. Every minute and a bit they pick a new target (the
Bank, the Jail, the Hospital, the TV Station, the Casino...) further out in the city, and each new target
brings its own blue patrol zone, so the area you have to cover keeps growing. Gangsters walk (and drive)
in along the streets from outside the zones and wreck whatever they reach.

Deploy units on any lot inside a blue zone: rooftops, parks or parking lots. With a unit picked, every
lot you can use lights up with green corner brackets (orange if you can't afford it yet), lots outside
the zone get a red cross, and the lot under the mouse says why it can or can't take the unit. Units on tall roofs get
extra range. Rank them up, buy BUDGET (more income) and ARMORY (more damage) upgrades, and every
promotion (XP from arrests) and every new target lets you pick one of three perks. Lose a target and you
lose a star of ORDER; lose all three, or lose Town Hall, and the run is over. It goes until you die.

Units
  1 BEAT COP       cheap pistol, steady fire
  2 SHOTGUN SQUAD  short range, splash
  3 SWAT SNIPER    huge range, hits the toughest gangster in reach
  4 TEAR GAS       lobs gas: slows and burns (unlocks with the 2nd target)
  5 CHOPPER        gunship circling its helipad (unlocks with the 3rd target)

Gang: thugs, runners, bruisers, lowriders, and a KINGPIN with escort every two minutes.
HEAT: while none of your targets has been hit for 20 seconds, the gang escalates on its own (tougher,
more numerous, harder-hitting); it cools off once they get through. THREAT in the top bar flashes orange
while heat is up. A perfect defence doesn't stay comfortable for long. Heat only starts building after
the first couple of minutes.

New targets get 25 seconds of grace ("GANG ARRIVES IN 20s" over the building) before the gang goes for
them, so teleport there and set up. Unit ranks cost 60% of the unit's price (x1.5 per rank) and each
rank adds +50% damage.

Controls
  1-5            pick a unit to deploy (again to put it away)
  Left click     deploy on a lot / select a unit
  Right drag     pan (middle drag too), WASD / arrows also pan, Shift = faster
  Right click    cancel / deselect
  U              rank up the selected unit      X  sell it (60% back)
  Q              buy BUDGET (+income)           E  buy ARMORY (+damage)
  Space          teleport to the target in the most trouble
  G              teleport to the target in the alert box (new target / one that just got hit)
  T              show/hide the TARGETS list (top right; click a row to teleport there)
  Clicking an edge arrow also teleports you to that target.
  Tab            cycle through targets          H  back to Town Hall
  F              game speed 1x / 2x / 3x        P  pause
  Mouse wheel    zoom from 1/4x (whole-district overview) to 4x, also -/+ or PgUp/PgDn
  Z              jump between the normal view and a zoomed-out overview
                 (zoomed out: gangsters show as red dots, units as coloured squares)
  B              unit tags on/off (the selected / hovered unit always shows its tag)
  1 2 3          pick a perk on the promotion screen
  F11 / Alt+Enter fullscreen, Esc leaves fullscreen / quits from the title

Look and sound
  The internal resolution is always half your window / monitor (960x540 on 1080p, 1280x720 on 1440p), so
  every pixel is exactly 2x2 on screen. The HUD scales by whole numbers; the city at the zoom level. Every unit stands on a pad rimmed in its colour with flashing police
  lights at the corners, and wears a map-pin tag (CP cop, SG shotgun, SN sniper, TG tear gas, HL chopper)
  with its rank pips. Range rings only show for the unit you select or hover, and for the one you're placing.
  Attacks are loud: alarm beeps and a "HIT! - GO" box when a target starts taking damage, a flashing row in
  the TARGETS list, a pulsing red alarm ring and siren on the building ("UNDER ATTACK x12"), big flashing
  edge arrows and a red screen border while it is off screen. A new target pops up a "GO THERE" box. Everything is snapped to
  a fixed 32-colour (5-bit) palette in the fragment shader, with ordered dithering for shading and
  transparency. The city is flat 2D but buildings, units, cars and choppers are extruded boxes under a
  fixed 3/4 oblique camera: every building rises straight up the screen with the same slight lean, showing
  its roof plus its south and west walls, wherever it is on screen and at any zoom. Synth sound effects and a
  procedural cop-show funk loop that gets busier with the fight, all bit-crushed to 6 bits.

Build
  Run build.bat. It finds Visual Studio (or its Build Tools) through vswhere and falls back to g++.
  If the Vulkan SDK's glslc is installed, shaders\*.vert/frag are recompiled into src\spv first; otherwise
  the committed SPIR-V in src\spv is used. Output is slickerz.exe, copied to slickerz_prebuilt.exe.
  Raw C++17 + Vulkan (vulkan-1.dll loaded at runtime, vendored headers in vkheaders\), Win32 for the
  window, input and audio. No external libraries.

Balance testing
  slickerz.exe --autoplay report.txt runs the game headless (no window, no sound): five scripted players
  (idle, cop spam, balanced, greedy economy, turtle) play 5 seeded runs each, capped at 30 minutes, and
  the report lists how long each lasted, what killed it and a timeline. build.bat runs it and prints the
  report when a file named obj\autoplay.on exists (it deletes the file afterwards). The bots live in
  src\bot.h. Last tuning pass: idle ~0:45, turtle ~4:40, cop spam ~12:30, greedy ~12:30, balanced ~14:00
  (range 7-24 min), and no run survives to the cap.
