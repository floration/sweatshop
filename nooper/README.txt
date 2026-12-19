NOOPER
======
A top-down mouse racing game. Your mouse IS the steering: move it and the little car moves the same way.
The road is generated as you drive: a glowing paver lays new track out in front of you, and the old end
crumbles away behind you, so every run is a different road. The camera follows you along it.
Touch a wall (or the crumbled end) and you lose a heart.

Raw C++17 and Vulkan, no libraries. Windows.
Run nooper_prebuilt.exe. Progress is saved to nooper.sav next to the exe.

HOW TO PLAY
  Pick a stage on the map, click to start, wait for GO, then follow the road.
  A stage is a few LEGS long (yellow checkpoint lines between them); reach the checkered finish line
  before the clock runs out. The bar at the top shows how far there is to go. Three hearts per stage.
  Enemies, gems and perks are placed on each new stretch of road as it is laid.
  Walls, enemies, blockages and bullets each cost a heart (you blink for a moment after a hit).
  Faster finish = better medal (bronze, silver, gold).

  Boss stages: no finish line, the road goes on and the boss glides along beside you. Glowing CORES appear on the track ahead of you. Drive through one and it fires
  a bolt into the boss. Empty its health bar before time runs out. Bosses get meaner at half health.

CONTROLS
  Steer ................... move the mouse (the cursor is locked to the window while racing)
  Start a stage ........... left click
  Pause ................... Esc   (also pauses if you alt-tab)
  Mouse speed ............. uses your Windows pointer speed and acceleration as-is: the car moves exactly
                            as far as the cursor would. [ and ] (or Options) add a multiplier on top, 1.00 = Windows
  Music on/off ............ M
  Fullscreen .............. F11 or Alt+Enter

VEHICLES (one per world, each bigger and harder to fit through the bends)
  Green Mile - KART ......... tiny, goes exactly where your mouse goes
  Dust Bowl  - LONG TRUCK ... the cab follows your mouse and the long rigid bed drags behind it.
                              The back cuts corners, so swing wide
  Night City - SEMI ......... a cab towing a long trailer on a hitch. The trailer follows late and
                              cuts every corner even harder
  Only the CAB gets hurt by enemies, bullets and lasers. The bed/trailer just has to stay on the road:
  if it grinds along a wall you get sparks and a moment to pull it off before it costs a heart.
  Their worlds have wider roads, gentler bends and a bit less clutter to make room.
  All three still move 1:1 with your mouse (Windows speed). Shrink makes the truck/semi shorter too.
  Endless mode uses the vehicle of whichever world the level is in.

ON THE TRACK
  Crawlers ......... purple bugs that wander along the track
  Spinners ......... rotating striped bars across the road
  Gates ............ red barriers with a sliding gap; thread the gap
  Pulsers .......... red circles that grow and shrink
  Cones ............ sit still, just don't hit them
  Turrets .......... towers beside the road that shoot at you once you get close
  Chasers .......... spiky red balls that home in from off-screen, then fizzle out

PERKS (colored badges on the track)
  S  Shield ........ absorbs one hit
  Z  Slow-mo ....... enemies, bullets and the track slow down for 6 s
  W  Wide load ..... the road gets 35% wider for 8 s
  M  Magnet ........ pulls gems in for 10 s
  +  Heart ......... one more heart (max 5)
  T  +8 seconds .... more time on the clock
  *  Shrink ........ tiny car, tiny hitbox for 8 s
  Gems are worth points.

STAGES
  Green Mile: First Lap, Crawlspace, Spin Cycle, boss GEARHEART
  Dust Bowl:  Shifting Sands, The Narrows, Turret Row, boss THE WATCHER
  Night City: Wildline, Gauntlet, Hairpin Hell, boss KING NOOP
  Beat Gearheart to open ENDLESS: procedurally rolled stages that keep getting harder, a boss every
  4th level, hearts and score carry over.

BUILDING
  Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere, or falls back to g++.
  It builds nooper.exe and copies it to nooper_prebuilt.exe.
  The shaders (shaders\blit.*) are compiled to SPIR-V into src\spv\ when the Vulkan SDK's glslc is
  installed; otherwise the committed .inc files are used. Vulkan headers are vendored in vkheaders\.
  Everything on screen is drawn in software into a 640x360 picture that Vulkan scales up.
  The font ("Kerb") is hand-drawn for this game in src\font.h. Sound and music are synthesized live.

  Self-test: create an empty file obj\autotest and build.bat also runs "nooper.exe --shots", where bots
  play every stage through the real simulation and screenshots go to test_results\. It also has a
  careful bot that CAN get hurt (it plans a second ahead and dodges) play every stage 4 times with
  that stage's vehicle, to check each stage is actually beatable (test_results\log.txt, "mortal" lines).
