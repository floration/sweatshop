HEATLINE
========

Street racing and police chases on the public roads of Verano County. Pick a
side: outrace the field and the cops, or drive the cruiser and shut the race
down. Every car can be upgraded, tuned and painted, and climbing the levels
takes you from old boxy coupes to modern electric hypercars.

Run awalk_prebuilt.exe. Windows 10 or 11 and a graphics card with Vulkan 1.3
drivers. Nothing to install. Progress saves to awalk.sav next to the exe.


CONTROLS

                  Keyboard             Gamepad
  Steer           A D or arrows        Left stick
  Gas, brake      W S or up, down      Triggers
  Nitro           Shift                A
  Handbrake       Space                B or RB
  Weapons 1 to 4  1 2 3 4              D-pad
  Ignite heat     E                    LB
  Take a dare     T                    Right stick click
  Look back       Q                    X
  Camera          C                    Y
  Pause           Esc                  Start
  Full screen     F11 or Alt+Enter

Menus work with the mouse, arrows and Enter, a gamepad, or a touch screen.
On a Windows tablet, turn on TOUCH CONTROLS in OPTIONS for on-screen pads.
AUTO GAS in OPTIONS holds the throttle for you.


HOW TO DRIVE

  Heat line   Racers' tires leave a glowing line on the road for a few
              seconds. Drive exactly along somebody else's and your HEAT
              builds (the red ring round the gauge). Near misses, drifts, rams
              and wrong-way driving add some too. A crash costs half of it.
  Ignition    With the heat full, set it off. For a few seconds an outlaw is
              faster and leaves a burning line that slows and hurts anybody
              who drives on it. A cruiser gets the speed and rams harder.
              Rivals do it too: their line flashes white for a second before
              it burns, so get off it. Time Attack and Rapid Response have a
              line painted on the road to follow instead.
  Dares       Now and then a rival (or dispatch) dares you to do something:
              three near misses, a long drift, getting past them. Take it or
              ignore it. Win for the cash and a lot of heat. Run out of time
              or crash and you pay.
  Disasters   About half way through most events the county joins in for 25
              seconds. Every region has its own: a twister throwing cars
              around the desert, a wildfire dropping trees, an avalanche,
              waves and boats over the seawall, a canyon coming down, an
              earthquake, an eruption, a supercell. A ring on the road marks
              where something is about to land, stripes mean those lanes are
              about to go, and there is always a way past. It hits rivals and
              police as hard as you, and ends with one enormous thing. A close
              call builds heat and nitro. Get through without a crash and both
              are full. Level 1 events are calm.
  Drift       Tap the brake while turning, or pull the handbrake. Hold the
              brake to just slow down. Drifts fill the nitro.
  Nitro       Also fills from near misses and from driving in the oncoming
              lane (outlaws only).
  Slipstream  Sit close behind a car until the meter fills, then pull out for
              a slingshot. Rivals do it too.
  Launch      Get on the gas in the green, just before GO. Hold it too early
              and you spin the wheels.
  Chain       Near misses, drifts, jumps, slingshots and wrong-way driving
              link up while they keep coming. The chain pays cash when it
              ends, and nothing if you crash. A longer chain also makes near
              misses worth more nitro.
  Shunts      Squeeze a rival hard into the barrier to wreck them. They come
              back angry.
  Crashes     Wrecks stay on the road and other cars hit them. After a crash,
              tap the gas (or nitro) to get back sooner.
  Shortcuts   Narrow dirt tracks cut across the big bends. They are
              slippery, with rocks to weave between (look for the orange
              markers), so they only pay if you drive them clean. An arrow
              shows as you come up on one, and they are thin on the mini map.
  Clutter     Cones, barrels, bins and crates on the shoulder never slow you
              down. Knock over as many as you like.
  Damage      In pursuits, ramming, spikes and crashes wear down BODYWORK.
              At zero you are out. A red marker over whoever you are after
              shows how much they have left.
  Rams        Hitting the other side pays, and more as part of a chain. The
              running total is under the clock.
  Roadblocks  Red flares burn in front of the lanes that are shut. Aim for the
              lane without any. The plastic barriers fly, the cruisers don't.


DIFFICULTY

Set it in OPTIONS. It starts on PRO. Each event remembers the hardest setting
you have a gold on (an orange ring on the map for PRO, red for INSANE), and
the first gold on a harder setting pays in full again.

  Casual      Rivals wait for you and the police never run out of cruisers.
  Pro         Rivals bring cars closer to yours and ease off less. Tighter
              clocks, more traffic, tougher suspects. Three cruisers per
              police event, then you're out. Pays 1.2x.
  Insane      All of that, harder. Two cruisers. Pays 1.5x.


EVENTS

144 of them: 72 for each side over 60 levels, nine in each of eight regions.
A number on the map is the level that opens that event.

  Outlaw (72) Race, Hot Pursuit (a race with police in it), Duel,
              Time Attack, Getaway
  Police (72) Hot Pursuit (bust the whole field), Interceptor (one suspect
              who takes far more punishment), Rapid Response (reach the call, every crash adds 3 seconds)

  Outlaw weapons: spike strip, EMP, jammer, turbo
  Police weapons: spike strip, EMP, roadblock, helicopter

Regions: Dry Lakes (desert), Redwood National (forest), Mount Sorrel
(mountains, with snow), Paloma Coast, Rust Canyon, San Verano (the city),
Cinder Fields (a live volcano) and Blackwater (swamp). QUICK RACE lets you mix
any event, region, time, weather and car class on 80 different roads.

Times of day:

  Dawn        The sun just up on the left, long shadows, clean pink light.
  Midday      High sun, blue sky.
  Sunset      Low sun on the right through a day's dust.
  Dusk        The sun is down. Afterglow in the west, headlights and street
              lamps on, the first stars.
  Midnight    Moonlight, stars and the Milky Way over the road.
  Storm       Rain, or a blizzard in the mountains.


GARAGE

  CARS   16 cars in five classes, each with a police version. Higher levels
         unlock newer and faster classes, the last one at level 60.
         The map shows which car is next.
  PARTS  Engine, turbo, gearbox, tires, suspension, nitro, armor, weight.
         Five stages each. Electric cars get their own parts.
  TUNE   Gearing, grip or drift balance, wings, steering, nitro jets, ride
         height, brakes. Free, and every setting is a trade.
  STYLE  Paint, finish, wheels, spoilers, aero kits, arches, stripes.
  GEAR   Upgrade your four weapons.

Saves from older versions keep their cars, cash and medals. Levels used to stop
at 30, so an old level 10 becomes about level 19.
START OVER in OPTIONS begins both careers again; the old save is kept as
awalk_before.sav.


BUILDING

Run build.bat. It finds the Visual Studio Build Tools through vswhere, or uses
g++ if there are none, builds awalk.exe and copies it to awalk_prebuilt.exe.
Shaders are in shaders/ and are embedded in the exe as SPIR-V. If the Vulkan
SDK's glslc is found they are recompiled first; otherwise the committed ones
are used.

If obj/autotest exists, each line in it is run as awalk.exe --test=<line> after
the build. These draw offscreen and write to test_results/. Useful names: ui,
tall, audio, action, roads, career (how fast cars unlock, and that old saves
still load), cars0-2, hood0-3, spots0-7, world0-8, bot0-7, ace00-27 (a clean
driver; first digit is the difficulty, second is which eighth of the events),
old00-27 (the same with no igniting and no disasters, to compare), heat0-1 (heat
lines and dares by day and by night), epic0-7 and nite0-7 (each region's
disaster from start to finish, by day and after dark), chase0-1 (police effects), cops0-2 (the cruisers),
cuts0-7 (what the shortcuts are worth), detail0-7 (each region's landmarks,
signs, crowds and clutter up close), crash0-1 (eight kinds of accident as strips
of pictures), crashes (600 wrecks, checked for landing and stopping), sky0-7
(each region at every time of day), fps.

  src/main.cpp    window, input, main loop, self tests
  src/game.h      menus, garage, HUD
  src/scene.h     drawing the race, particles, cameras
  src/sim.h       driving, AI, police, weapons, rules
  src/heat.h      heat lines, ignition and dares
  src/wrath.h     the disasters; src/wrathfx.h draws them, src/titan.h builds
                  the trees, towers and boulders that come down
  src/wreck.h     what a car does in a crash: tumbling, dents, lost wheels
  src/track.h     roads, land and scenery
  src/details.h   landmarks, crowds, fences, street furniture, roadworks
  src/signs.h     road signs and the made-up billboards
  src/cars.h      the cars; src/carmesh.h builds their bodies
  src/events.h    the 144 events
  src/career.h    levels, money, saves
  src/audio.h     synthesized engines, effects and music
  src/render.h    Vulkan renderer
  src/skybake.cpp the skies, stars and Milky Way, worked out by UniverseBox
  src/ui.h        2D drawing and the hand-drawn "Slipstream" font

The look is flat-faced, low-poly shapes under detailed textures. There are no
image files: shaders/bake.frag paints all 38 textures (road, rock, grass, stone
walls, building fronts, whole trees on cards) on the graphics card at startup,
which adds a second or two to startup. --test=tex saves them as
test_results/tex_mat.png and tex_card.png.

The skies come from UniverseBox (universebox_src/), a physical model of the air
and the galaxy. At startup it works out how sunlight scatters at each time of
day, and those colors also light the ground, the haze and the reflections. The
storm sky is painted. The stars are finished in the background a moment later.

C++17, Win32 and Vulkan. No libraries besides UniverseBox's source, which is
built in. All cars, makers and places are made up.
