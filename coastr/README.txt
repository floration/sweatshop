COASTR
======

An endless procedural rollercoaster. The track builds itself ahead of you forever, through six biomes
(Green Valley, Red Mesas, White Peaks, Night Circuit, Ash Lands, Amber Woods). You can't steer the
train, but you control its speed, and speed is what kills you.

Every piece is generated around the speed you'll be doing there: camelback hills sized so the crest
gives airtime, banked turns banked for that speed, teardrop loops sized so you clear the top, heartline
corkscrews, helices, chain-lift drops, launched top hats, and GAP JUMPS where the landing ramp sits
on the ballistic arc of a launch speed. Some turns are FLAT (red/white rails) and need braking. Every
so often the track FORKS and you pick a branch.

How you crash
  - Too much sideways g in a turn: DERAILED. Leaning into the turn (A/D) lets you push harder.
  - Too fast over a crest: THROWN OFF.
  - Too slow at the top of a loop: STALLED UPSIDE DOWN.
  - Wrong speed off a jump: MISSED THE LANDING / LANDED TOO HARD. The HUD shows the speed window.
The HUD warns you ahead of time (TOO FAST, MAX xx KM/H, JUMP xx-yy KM/H, FORK).

Scoring: distance, coins, airtime, and stunts (loops, corkscrews, helices, top hats, jumps, butter
landings, flat turns taken without braking). Stunts raise your combo multiplier; braking bleeds it.
Coins also refill boost. Loops and corkscrews ridden without touching the brake score 1.5x.

Controls
  W / Up        boost (limited, refilled by coins; does nothing on a chain lift)
  S / Down      brake
  A / D         lean left / right, nudge sideways in the air, choose a fork
  Mouse         look around (rider cam)
  C             camera: rider / chase / trackside
  M             music on/off
  R             ride the same track again
  Space         start / new track after a crash
  Esc           back to title / quit
  F11, Alt+Enter  fullscreen

Build
  build.bat finds Visual Studio (or its Build Tools) through vswhere, falling back to g++, and
  produces coastr.exe, then copies it to coastr_prebuilt.exe. If the Vulkan SDK's glslc is
  installed the shaders in shaders/ are recompiled into src/spv/*.inc; otherwise the committed
  SPIR-V is used. Raw C++17 and Vulkan 1.3 (vulkan-1.dll loaded at runtime), Win32 for window,
  input and waveOut audio. No external libraries.

Source
  src/track.h   the generator (pieces, banking, jump windows, forks) and track meshes
  src/world.h   biomes, terrain, the spatial hash that carves cuttings under low track
  src/chunks.h  terrain chunks and scenery
  src/game.h    ride physics, g-forces, crashes, scoring, cameras, HUD
  src/audio.h   synth: wind, rumble, wheel screech, screams, procedural music
  src/vk.h      renderer (4x MSAA, reversed-Z)
