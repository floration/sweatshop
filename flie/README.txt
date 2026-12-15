FLIE
====
Build aeroplanes from parts, or fly the plans of real ones. Real(ish) physics, a career with money,
research and missions, and a sandbox with everything unlocked.

Run flie_prebuilt.exe (Windows 10/11, any GPU with Vulkan 1.3).

THE GAME
  Career: you start with $6,000, a few wood-and-linen parts and the plans of the Bleriot XI.
  - MISSIONS pay money and research points (RP). Accept one, fit out an aeroplane, launch.
  - RESEARCH spends RP on technologies: new parts, and the plans of a famous aircraft.
  - WORKSHOP: build from parts, or load PLANS (Bleriot XI, Sopwith Camel, Piper J-3 Cub, DC-3,
    Spitfire Mk I, P-51D, Me 262, F-86 Sabre, Bell X-1). 8 save slots.
  Launching costs the price of the aeroplane. Land at any airfield and stop: you get it all back.
  Stop in a field: 75%. Crash or bail out: it's gone. TEST FLIGHTS are free and earn nothing.
  Charters (Home Field to somewhere, with cargo) refresh every time you fly one.

  The workshop shows the numbers that matter: mass, wing loading, stall speed, thrust/weight and
  the STATIC MARGIN. Gold dot = centre of mass, blue = centre of lift. The centre of mass must sit
  AHEAD of the lift (positive margin) or the aeroplane will flip over. Main wheels go just ahead of
  the centre of mass on a taildragger, just behind it with a nose wheel.

FLYING
  W S / Up Down ........ pitch (S = nose up)
  A D / Left Right ..... roll
  Q E .................. rudder (and steering on the ground)
  R F / Shift Ctrl ..... throttle      Z idle, X full   (rockets: one chamber per press)
  B / Space ............ wheel brakes
  G .................... gear up / down
  [ ] .................. flaps up / down
  , . / Home End ....... elevator trim
  C .................... camera: chase, cockpit, flyby
  Right mouse drag ..... look around    Wheel: zoom
  M .................... map
  Enter ................ end the flight once stopped
  Esc .................. pause (controls, settings, restart a test flight, bail out)
  F11 / Alt+Enter ...... fullscreen        F12: screenshot
  A joystick works too: stick, throttle lever, twist for rudder.

  Taking off: full throttle, keep it straight with the rudder (propellers pull to the left),
  and ease back on the stick at about 1.3x the stall speed. CONTROL ASSIST (Settings) softens
  the stick at high speed so you don't pull the wings off.

BUILDING
  Left: the parts catalogue. Click to add. Click a part on the aeroplane to select it.
  Arrows / W S A D move it, PgUp PgDn (or R F) up and down. Shift = big steps, Ctrl = fine.
  The right panel edits size, chord, taper, dihedral, incidence, sweep, leg length...
  Del removes, Ctrl+Z undoes. Wings, tailplanes and side-mounted parts mirror automatically.

PHYSICS, BRIEFLY
  Rigid body at 240 Hz. Every wing, tailplane and fin is cut into strips; each strip finds its
  own angle of attack (including roll and pitch rates, downwash and prop slipstream) and gets
  lift with a proper stall, profile, induced and wave drag. Fuselages have skin-friction and
  crossflow drag. Propellers use momentum theory (static thrust from disc area, then power over
  speed), lose power above their supercharger's critical altitude and twist the aeroplane with
  torque. Jets spool slowly; rockets burn their tank in minutes. ISA atmosphere. Sprung wheels
  with brakes and steering; bad landings break the gear, too many g folds the wings.

FILES
  flie.cfg, flie.sav, flie_sandbox.sav and flie.log live next to the exe (or in %APPDATA%\Flie
  if that folder can't be written).

BUILDING THE EXE
  Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere, falling back to g++,
  and builds flie.exe, then copies it to flie_prebuilt.exe. If the Vulkan SDK is installed the
  shaders in shaders\ are recompiled to SPIR-V in src\spv\; otherwise the committed ones are used.
  No libraries: Win32, waveOut, and vulkan-1.dll loaded at runtime. Vulkan headers in vkheaders\.
  The font is FLIE's own hand-drawn "Rivet" (src\font_rivet.h).
  Developer self-test: create an empty file obj\autotest and build.bat will run flie.exe --test,
  which flies every set of plans under autopilot, logs the numbers and renders screenshots into
  test_results\.
