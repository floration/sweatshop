CAR - sphere-based vehicle physics prototype
============================================

A driving-feel sandbox. The only physics body is a rolling sphere. The Car04 model rides on top of it as a purely
visual rig, and a custom handling layer makes the ball behave like a rear-wheel-drive car that you can throw into
corners, drift, countersteer and catch.

Run car_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3). Your tuning is saved next to the exe as car.cfg.

CONTROLS
  W / Up            throttle
  S / Down          brake, then reverse once stopped
  A D / Left Right  steer
  Space             handbrake
  R                 reset the car          T  reset cones, skid marks and the trail
  C                 cycle camera: chase, hood, top-down, orbit (drag the mouse, wheel zooms)
  M                 slow motion (0.25x)
  F1                tuning menu            F5 save car.cfg    F9 load car.cfg
  F2                debug vectors          F3 physics sphere view
  F4                path trail             F6 telemetry panel
  F11 / Alt+Enter   fullscreen             Esc quit (or close the menu)
  Gamepad (XInput): left stick steer, RT throttle, LT brake/reverse, A/X/RB handbrake, Y reset, Back camera,
                    Start tuning menu.
  In the air        steer = roll (and a little yaw), hold gas = no pitch, let go of gas = nose down,
                    brake = nose up. It's only a nudge: the ramp does the flipping, you just save the landing.

RAMPS AND FLIPS
  Off a ramp the car rotates freely on every axis. Curled ramps throw you into backflips, twisted ramps into
  barrel rolls, and anything flat stays calm. Land within ~55 degrees of upright and you drive away (a FLIP! pops
  up for every full turn); land on the roof or side and the car EXPLODES: fireball, the charred shell, doors and
  wheels fly off, and after ~2 s you respawn standing still on flat ground about a second's drive before the jump,
  facing the same way, ready to retry. (FLIPS > explode on crash off = the old tumble that rights itself.) Ramp park is in the east (+x) end of the lot. Lanes run toward -z, so start at the far wall.
  From left to right: curl kicker (backflip), left corkscrew, right corkscrew, steep twister. Further down there's
  a table top, a gap jump with a landing ramp, and the "washing machine". West side has a mega kicker and a row of
  little roll bumps. A few loose kickers are dotted around the middle. All of it is tunable on the FLIPS page.

F1 TUNING MENU
  Every handling, sphere, rig, camera, effect, debug and audio number is live.
  Up/Down pick, Left/Right change (Shift x10, Ctrl /10), Tab or PgUp/PgDn change page, mouse drag on the sliders,
  mouse wheel over a row nudges it. Backspace resets a row, Delete resets the page, Home resets everything.
  An orange tick marks values you've changed; the white tick on each slider is the default.
  While the menu is open the arrow keys belong to it, so drive with WASD.

DEBUG VIEW
  Blue arrow     car heading (where the nose points)
  Green arrow    velocity (where the ball is actually going)
  Yellow arc     body slip angle between them, with the number in degrees
  Cyan line      front wheel direction
  Axle arrows    lateral tyre force on the front and rear axle; white = gripping, red = past the peak slip angle
  Sphere (F3)    the physics ball, rolling on its own under a see-through car
  Trail (F4)     white grip, orange drift, blue understeer, red oversteer, grey airborne
  Telemetry      speed, slip, axle slip angles, grip used per axle, inputs, and a 6 second graph of slip (yellow)
                 against steering (cyan): when the two lines sit on the same side you are countersteering.

HOW IT WORKS (src/, each module only reads the ones above it)
  world.h               the test lot: ground, walls, ramps, speed bumps, pillars, drift circle, figure eight,
                        knockable cones; sphere contact and ground-height queries
  sphere_body.h         the physics body: a ball with gravity, collisions (bounce + wall friction), ground
                        contact and snap, and its own roll. It knows nothing about cars.
  vehicle_controller.h  the handling. Keeps its own heading and yaw rate (independent from the ball's velocity, so
                        the car can point sideways while sliding forward) and runs a two-axle bicycle model on the
                        ball's velocity: per-axle slip angles, a tyre curve with a peak and a slide level per axle,
                        friction circle (throttle eats rear grip = power oversteer, braking eats front grip),
                        load transfer, wheelspin and handbrake. On top of that sits an arcade layer:
                        - grip assist (GRIP page): the nose follows the steering up to a cornering limit, so
                          steering hard at speed pushes wide (understeer) instead of snapping round.
                        - arcade drift (DRIFT page): handbrake + steer kicks the tail out. While drifting,
                          throttle and steering set the drift ANGLE and how tight the ARC is (steer in = more
                          angle and a tighter line, countersteer = less angle and a wider line, until it
                          straightens back into grip). Lift off and centre the wheel to end it too.
                        - flips: in the air it switches to a full 3D body with its own angular velocity, taken off
                          the ramp (how fast the ground was turning under the car + a lip kick from steep or
                          tilted ramps). Crooked landings start a tumble, then it rights itself.
                        Writes accelerations into the ball and telemetry out. No wheel colliders.

DRIVING TIPS
  Get some speed, steer into the corner and tap Space. Keep the throttle on and steer to shape the arc.
  Countersteer to straighten out. Set GRIP > grip assist to 0 for the raw tyre sim.
  vehicle_rig.h         the visual car: follows heading (never the ball's roll), four ground probes for tilt,
                        spring-damper pitch/roll from the controller's accelerations, heave on landings, per-wheel
                        suspension travel, steering front wheels, spinning (or handbrake-locked) wheels, steering
                        wheel. It never feeds back into the physics.
  camera.h, effects.h (skids, smoke), debug_viz.h, audio.h (synth engine + squeal), menu.h over tweak.h.
  Physics runs at a fixed 240 Hz; everything else per frame.

BUILD
  build.bat finds Visual Studio Build Tools via vswhere (falls back to g++), builds car.exe and copies it to
  car_prebuilt.exe. Raw C++17 + Vulkan loaded from vulkan-1.dll at runtime, Win32 window/input/waveOut audio,
  no libraries. Shaders are embedded as SPIR-V (src/spv, recompiled when the Vulkan SDK's glslc is installed).
  The car mesh and texture are baked into src/car_model.inc by tools/export_car.py (Blender, headless) from
  assets/Car04.fbx + assets/tex_carTexture.png; the .inc is committed so Blender isn't needed to build.
  The HUD font is Determination (assets/determination.ttf, baked into the exe at its 12px size).
  Developer test: create obj\autotest and build.bat runs "car.exe --shots", a scripted launch / handbrake drift /
  held slide / over-pushed corner, offscreen, writing screenshots and telemetry to test_results\.
