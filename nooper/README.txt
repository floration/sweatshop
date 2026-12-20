NOOPER
======
A top-down arcade mouse racer in an open world. Your mouse IS the steering: move it and the car moves
the same way. There are no walls: drive anywhere. The road is generated as you go (a glowing paver lays
it out in front of you and the old end crumbles away behind), and it is the fast way through: off the
road you only get 60% of your mouse speed, and trees, rocks, cacti and city blocks are solid.
Race through checkpoint gates against an arcade clock: every gate adds time.

Raw C++17 and Vulkan, no libraries. Windows.
Run nooper_prebuilt.exe. Progress is saved to nooper.sav next to the exe.

HOW TO PLAY
  Pick a stage on the map, click to start, wait for GO, then go.
  You start with a short clock. Drive through the next CHECKPOINT gate (two glowing posts across the road,
  "+N" above it) to add time; the last one is the checkered finish. An arrow at the screen edge points to
  the next gate when it's out of view. Cutting across the grass is allowed: it's slower, but a bend can be
  a lot shorter that way, and there are bonus gem clusters out there. Three hearts per stage.
  Enemies, gems and perks are placed on each new stretch of road as it is laid.
  Enemies, blockages and bullets each cost a heart (you blink for a moment after a hit). Bumping into
  scenery doesn't hurt the car, it just stops you.
  Faster finish = better medal (bronze, silver, gold).

  Boss stages: no gates, the road goes on and the boss glides along beside you. Glowing CORES appear on
  the road ahead of you. Drive through one and it fires a bolt into the boss. Empty its health bar before
  time runs out. Bosses get meaner at half health.

CONTROLS
  Steer ................... move the mouse (the cursor is locked to the window while racing)
  Start a stage ........... left click
  Pause ................... Esc   (also pauses if you alt-tab)
  Mouse speed ............. uses your Windows pointer speed and acceleration as-is: the car moves exactly
                            as far as the cursor would. [ and ] (or Options) add a multiplier on top, 1.00 = Windows
  Music on/off ............ M
  Fullscreen .............. F11 or Alt+Enter

VEHICLES (you start on a bike and get a bigger ride as you go)
  Stages 1-2   BIKE ............ tiny, goes exactly where your mouse goes
  Stages 3-4   CAR ............. a little wider; runs over cones
  Stages 5-6   TRUCK ........... long rigid bed dragged behind the cab; also flattens crawlers
  Stages 7-8   BUS ............. longer still, swing wide on the bends
  Stage 9      SEMI ............ cab towing a trailer on a hitch; also flattens chasers
  Stages 10-12 ROAD TRAIN ...... 2, then 3, then 4 trailers. Every trailer cuts the corner a bit more
  The ready screen shouts UPGRADE! whenever you get a new ride.
  Anything your vehicle is big enough to flatten is worth +30 instead of costing a heart.
  Only the CAB gets hurt by enemies, bullets and lasers. If a bed/trailer grinds against scenery you
  get sparks and a moment to pull it free before it costs a heart.
  Bigger rides get wider roads, gentler bends and a bit less clutter to make room.
  Everything still moves 1:1 with your mouse (Windows speed). Shrink makes long rigs shorter too.
  Endless mode upgrades you every two levels, up to a road train with 6 trailers.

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
