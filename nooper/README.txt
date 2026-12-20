NOOPER
======
A top-down arcade mouse racer: one big run down a road that never ends. Your mouse IS the steering:
move it and your vehicle moves the same way. There are no walls: drive anywhere. The road is generated
as you go (a glowing paver lays it out in front of you and the old end crumbles away behind), and it is
the fast way through: off the road you only get 60% of your mouse speed, and trees, rocks, cacti and
city blocks are solid.
You start on a bike. As you get further your ride upgrades on the fly: car, truck, bus, semi, then
road trains with more and more trailers. Get as far as you can before the clock or your hearts run out.

Raw C++17 and Vulkan, no libraries. Windows.
Run nooper_prebuilt.exe. Your best score and furthest section are saved to nooper.sav next to the exe.

HOW TO PLAY
  Click PLAY, click to start, wait for GO, then go. There is no stage select: it's one continuous run.
  The road is split into SECTIONS. Each section is a handful of CHECKPOINT gates (two glowing posts
  across the road, "+N" above it): every gate adds time to the clock (max 60 s). The last gate of a
  section has a checkered line; driving through it starts the next section straight away, with a banner
  telling you what's coming. Every cleared section gives back a heart (max 5).
  An arrow at the screen edge points to the next gate when it's out of view. Cutting across the grass
  is allowed: it's slower, but a bend can be a lot shorter that way, and there are bonus gem clusters out
  there. Enemies, gems and perks are placed on each new stretch of road as it is laid.
  Enemies, blockages and bullets each cost a heart (you blink for a moment after a hit). Bumping into
  scenery doesn't hurt you, it just stops you.
  Game over when the clock hits zero (TIME UP) or you run out of hearts (WRECKED).

  BOSSES: every 4th section a boss shows up (WARNING!). No gates then: the road goes on and the boss
  glides along beside you. Glowing CORES appear on the road ahead. Drive through one and it fires a bolt
  into the boss. Empty its health bar before time runs out. Bosses get meaner at half health.
  Beating one is worth 1000 points, a heart and 10 seconds, and takes you into a new world (a white
  flash, and the scenery changes around you): Green Mile, Dust Bowl, Night City, then round again,
  harder each time.

CONTROLS
  Steer ................... move the mouse (the cursor is locked to the window while racing)
  Start ................... left click
  Pause ................... Esc   (also pauses if you alt-tab): resume, restart or quit the run
  Mouse speed ............. uses your Windows pointer speed and acceleration as-is: the car moves exactly
                            as far as the cursor would. [ and ] (or Options) add a multiplier on top, 1.00 = Windows
  Music on/off ............ M
  Fullscreen .............. F11 or Alt+Enter

VEHICLES (the ride upgrades during the run; the new one rolls out of the old one, no stopping)
  Sections 1-2    BIKE ............ tiny, goes exactly where your mouse goes
  Sections 3-4    CAR ............. a little wider; runs over cones
  Sections 5-6    TRUCK ........... long rigid bed dragged behind the cab; also flattens crawlers
  Sections 7-8    BUS ............. longer still, swing wide on the bends
  Section 9       SEMI ............ cab towing a trailer on a hitch; also flattens chasers
  Sections 10+    ROAD TRAIN ...... 2, 3, 4 ... up to 6 trailers. Every trailer cuts the corner a bit more
  Every upgrade also gives you a heart.
  Anything your vehicle is big enough to flatten is worth +30 instead of costing a heart.
  Only the CAB gets hurt by enemies, bullets and lasers. If a bed/trailer grinds against scenery you
  get sparks and a moment to pull it free before it costs a heart.
  Bigger rides get wider roads, gentler bends and a bit less clutter to make room.
  Everything still moves 1:1 with your mouse (Windows speed). Shrink makes long rigs shorter too.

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

THE ROAD AHEAD
  Green Mile: First Lap, Crawlspace, Spin Cycle, boss GEARHEART
  Dust Bowl:  Shifting Sands, The Narrows, Turret Row, boss THE WATCHER
  Night City: Wildline, Gauntlet, Hairpin Hell, boss KING NOOP
  After the King the sections are rolled at random and keep getting harder, with a boss every 4th.

BUILDING
  Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere, or falls back to g++.
  It builds nooper.exe and copies it to nooper_prebuilt.exe.
  The shaders (shaders\blit.*) are compiled to SPIR-V into src\spv\ when the Vulkan SDK's glslc is
  installed; otherwise the committed .inc files are used. Vulkan headers are vendored in vkheaders\.
  Everything on screen is drawn in software into a 640x360 picture that Vulkan scales up.
  The font ("Kerb") is hand-drawn for this game in src\font.h. Sound and music are synthesized live.

  Self-test: create an empty file obj\autotest and build.bat also runs "nooper.exe --shots": an
  invincible bot drives one long run through the real simulation (every section, boss, world change and
  upgrade, logging how the clock holds up), screenshots go to test_results\. Then a careful bot that CAN
  get hurt (it plans a second ahead and dodges) plays 8 whole runs at two paces and logs how far each got
  (test_results\log.txt, "mortal" lines).
