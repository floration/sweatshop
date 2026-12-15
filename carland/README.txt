CARLAND - an endless procedural driving game
=============================================

A world that is a pure function of its seed: cities, suburbs, desert, mountains, forest, farmland and coast, joined
by a real road network. Drive anywhere. Earn money from races, time trials, speed traps, vista points, discoveries and
skill chains (drift, big air, flips, near misses, top speed), and spend it on eight cars and their upgrades.

Run carland_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3). Saves go next to the exe (carland.sav, carland.cfg).

CONTROLS
  W / Up            throttle
  S / Down          brake, then reverse once stopped
  A D / Left Right  steer
  Space             handbrake (with the wheel turned it throws the tail out into a drift)
  Shift             nitro (every car has some; the upgrade adds more)
  R                 reset onto the nearest road        C  cycle camera
  M                 map (Enter / right click sets a waypoint, F fast-travels to a garage, Tab cycles places)
  Enter             enter a race or a garage when you're stopped near one
  H                 horn                               Esc pause / settings
  P                 copy a postcard of where you are (seed, spot, heading, time of day) to the clipboard
  F11 / Alt+Enter   fullscreen
  Gamepad (XInput): left stick steer, RT throttle, LT brake/reverse, A handbrake, B nitro, X enter, RB reset,
                    Y camera, Back map, Start pause.
  In the air        steer rolls (and yaws) the car, holding gas keeps it level, lifting off dips the nose,
                    brake lifts it. A nudge only: the hill or ramp does the flipping, you save the landing.

HANDLING (the sphere handling from the "car" prototype)
  Every car is a rolling ball with a handling layer on top. The layer keeps its own heading and yaw rate, apart
  from where the ball is rolling, so the car can point one way while it slides another. It runs a two-axle tyre
  model with slip angles, a grip peak and a slide level, a friction circle, load transfer and wheelspin.
  - Grip: the nose follows the steering up to a cornering limit. Steer harder than that and you push wide.
  - Drift: at speed, pull the handbrake with the wheel turned. While you're sliding, the throttle and steering set
    the drift angle and how tight the arc is. Steer in for more angle. Centre the wheel or countersteer to
    straighten out. A clean exit from a drift longer than ~1 s fires a DRIFT BOOST, and the longer the drift,
    the longer the boost.
  - Nitro: every car has 2.5 s of it (more with the upgrade), on SHIFT. Drifting, air time, landed flips and near
    misses refill it.
  - Flips: off a crest or a jump the body spins freely on every axis and keeps some of the ground's own rotation.
    Land within ~55 degrees of upright and you drive away (each full turn scores a FLIP in your skill chain).
    While a flip or roll is going, a flip assist speeds up or slows down the spin by up to a third so the car comes
    round onto its wheels as it lands. Committed flips land, but half-hearted ones still need a save.
    Land on your roof or side and you're WRECKED: the car burns out, its wheels fly off, the chain is lost and
    you're put back on the road.
  - Stunt ramps: wooden ramps sit beside the country roads and out in open fields. They show as orange dots on the
    map and minimap, and the ground under each one is levelled with a clear landing past it.
      KICKER     a long low ramp, for big air
      CURL       a steep curled lip that throws a backflip at about 90 km/h
      CORKSCREW  a banked lip that throws a barrel roll
      TABLE TOP  up, a flat top, and down again: jump it or drive over it
    Each ramp has a lane of cones into it and hay bales or barrels by the lip.
  - Knock things over: cones, barrels and round hay bales go flying (and score a SMASH in your skill chain). You'll
    find them at the ramps, at road works, out in the fields and in the desert. They're back in place once you've
    driven far enough away.
  - Feel: the body squats and bounces on landings, big landings shake the camera, the camera swings round to look
    down your line in a drift, the view widens on nitro and boosts, and tyres leave skid marks (rubber on the
    tarmac, ruts on dirt, sand and snow).
  Power, gearing, top speed, grip and drive layout (FWD / RWD / AWD) come from each car and its upgrades. Dirt,
  sand, grass and snow have less grip, and AWD copes best off the tarmac.

POLICE
  About one car in twelve is a patrol car (a dim red and blue light bar). Speed past one (over ~110 km/h in town,
  ~155 km/h out of town), ram it, hit traffic or smash up the road works in front of it and a pursuit starts.
  Heat runs from one to five stars: it climbs the longer the chase lasts and with every new offence, and more and
  faster police cars join in (they match whatever you're driving). Get out of sight (the green bar fills while no
  police car is within ~150 m) to escape with a bounty that grows with the heat. Stop with a police car on top of
  you for a couple of seconds and you're BUSTED: a fine, and your skill chain is lost. You can't start an event,
  enter a garage or fast-travel during a pursuit. Speed traps hit during a chase raise the heat. Police can be
  switched off in the settings.

WEATHER
  The world is cut into 3 km weather cells, and every few minutes each one rolls its weather from its land: wet
  regions rain more and get thunderstorms (lightning, thunder), the mountains and the cold north snow instead, and
  the desert gets dust storms. Drive into the next cell, or wait, and the weather blends into the next. Rain makes
  the roads dark and glossy, with puddles that mirror the lamps and headlights, and takes grip away from everyone
  (the AI drives slower too); snow settles on the ground, roofs and trees and is slippery; dust storms close the view
  right down. The current weather shows under the place name. "Always clear" in the settings turns it off.

GHOSTS
  Every time trial records your run. Finish faster than your best (or set the first time) and it's saved in ghosts\
  next to the save. Next time you enter that time trial your best run drives it with you as a see-through car, and
  the race panel shows how many seconds ahead (green) or behind (red) of it you are.

POSTCARDS
  P while driving (or COPY POSTCARD in the pause menu) puts a line like this on the clipboard:
      CARLAND POSTCARD 482113 1532.4 -877.0 1.571 18.25   (MOSSFORD HILLS at 18:15, in a BRUTUS V8)
  Send it to a friend. OPEN POSTCARD on their title screen reads it from the clipboard and puts them exactly there,
  at that time of day. If it's their own world it just drives them there; if it's another world they visit it:
  nothing there is saved, and GO HOME in the pause menu takes them back to their own save.

MONEY
  Races, time trials, speed traps, vista points (+100 for every place they reveal), discoveries, skill chains and
  police bounties pay. Winning an event you've already won pays less: as little as 10% if you
  run it again straight away, recharging as you drive (back to 60% after 8 km). The event card shows the prize.

UPGRADES YOU CAN SEE
  Every upgrade level changes how the car looks. On the garage's UPGRADES tab, the car on the turntable wears the
  next level of whatever you've highlighted, and the camera swings round to that part.
    ENGINE   bonnet vents and twin exhausts, then a scoop, then a supercharger and quad exhausts
    TYRES    wider tyres on alloys, then gold mesh wheels, then the fattest tyres on black race wheels
    WEIGHT   a carbon bonnet, then a carbon roof, then a carbon boot and wing
    GEARBOX  a front splitter, then a rear diffuser, then a big rear wing
    NITRO    bonnet stripes, then stripes over the roof and boot, then side stripes
  Rival racers show their upgrades too.

BUILD
  build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds carland.exe and copies it to
  carland_prebuilt.exe. Physics runs at a fixed 120 Hz and the cars are drawn blended between steps, so it stays
  smooth on any refresh rate. The save is written on a background thread, with explored land stored as runs. Raw C++17 + Vulkan loaded from vulkan-1.dll at runtime, Win32 window/input/waveOut audio,
  no libraries. Shaders are embedded as SPIR-V (src/spv, recompiled when the Vulkan SDK's glslc is installed).
  Developer test: create obj\autotest and build.bat runs "carland.exe --shots". It drag-tests and drift-tests every
  car, jumps one of each kind of stunt ramp, builds races, drives through each kind of land, runs traffic and a whole race on autopilot, starts a police pursuit, renders a storm, snow and a dust storm, and writes
  screenshots and a log to test_results\.
