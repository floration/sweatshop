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
  Shift             nitro (once you've bought the upgrade)
  R                 reset onto the nearest road        C  cycle camera
  M                 map (Enter / right click sets a waypoint, F fast-travels to a garage, Tab cycles places)
  Enter             enter a race or a garage when you're stopped near one
  H                 horn                               Esc pause / settings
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
    the drift angle and how tight the arc is. Steer in for more angle, countersteer to straighten out, or lift
    off and centre the wheel to grip up again.
  - Flips: off a crest or a jump the body spins freely on every axis and keeps some of the ground's own rotation.
    Land within ~55 degrees of upright and you drive away (each full turn scores a FLIP in your skill chain).
    Land on your roof or side and you're WRECKED: the chain is lost and you're put back on the road.
  Power, gearing, top speed, grip and drive layout (FWD / RWD / AWD) come from each car and its upgrades. Dirt,
  sand, grass and snow have less grip, and AWD copes best off the tarmac.

BUILD
  build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds carland.exe and copies it to
  carland_prebuilt.exe. Raw C++17 + Vulkan loaded from vulkan-1.dll at runtime, Win32 window/input/waveOut audio,
  no libraries. Shaders are embedded as SPIR-V (src/spv, recompiled when the Vulkan SDK's glslc is installed).
  Developer test: create obj\autotest and build.bat runs "carland.exe --shots". It drag-tests and drift-tests every
  car, builds races, drives through each kind of land, runs traffic and a whole race on autopilot, and writes
  screenshots and a log to test_results\.
