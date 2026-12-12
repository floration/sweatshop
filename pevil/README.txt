PEVIL
=====
Build an abomination. Take their skulls. Make the land flesh.

You are the Pit, a heart in a crater of teeth. In the Pit you grow a creature out of parts,
Besiege-style but meat: bone, muscle, ligament, gut sacks, spider legs, claws, jaws, tentacles,
horns, spines and eyes. Then you unleash it on the open countryside to tear through villages.
Every human dropped leaves a skull. Carry skulls home and feed them to the Pit: they pay for
more parts, and they make the living flesh around the Pit spread further.

Smash every house in a village and it is razed: a flesh node takes root there and the corruption
spreads from it too. You can drop off skulls and regrow at any node. Raze all eight villages to win.

The humans fight back. Spearmen and knights hack at whatever part of you is closest and rip it off
(anything that was hanging from it falls off too: lose the bone holding a leg and the leg goes with it).
Archers shoot from range. Every couple of minutes a village sends a warband to burn one of your
nodes. If they burn the Pit itself, you lose.

Run pevil_prebuilt.exe. Needs Windows 10/11 and a graphics driver with Vulkan 1.3.

PARTS
  HEART     the core. If it bursts the whole thing dies (it regrows in the Pit, but carried skulls are dropped).
  BONE      hard block, takes less damage
  MUSCLE    block, more power: faster legs, faster strikes
  LIGAMENT  cheap light block, fragile
  GUT SACK  block, carries 6 more skulls
  LEG       IK spider leg. More legs = steadier and faster. No legs and it crawls.
  CLAW      quick slashes, medium reach
  JAW       slow bite, huge damage, eating heals
  TENTACLE  long whipping reach
  HORN      gores whatever you lunge into
  SPINES    hurts anything that gets close
  EYE       looks around at its prey. +10% damage each
Parts only grow from blocks (heart, bone, muscle, ligament, gut). Appendages point the way the face you
clicked points. Weapons strike on their own at anything in reach on their side of the body.

CONTROLS - in the Pit (build)
  LMB                grow the selected part on the face under the mouse
  RMB                cut a part off (refunded, along with anything that falls off with it)
  RMB drag / wheel   turn / zoom
  1-9, 0, -          pick a part           P, [ ]   paint mode and colour
  X                  mirror left/right     C        strip back to the heart (all refunded)
  ENTER              unleash it            ESC      title

CONTROLS - out in the world
  WASD               move (relative to the camera)
  Mouse              look                  Wheel    zoom
  LMB / Space        lunge (tramples, horns gore, breaks houses)
  RMB / E            roar (everyone nearby cowers)
  B                  reshape your creature (while standing in the Pit)
  M                  big map               ESC      pause
  F11                fullscreen
Walk into the Pit or a flesh node to drop off skulls, heal and regrow lost parts.
Standing on corrupted ground slowly heals you, and hurts humans.

BUILDING
Run build.bat. It finds Visual Studio (or the Build Tools) through vswhere, or falls back to g++,
and builds pevil.exe, then copies it to pevil_prebuilt.exe. If the Vulkan SDK is installed, the
GLSL in shaders\ is recompiled to SPIR-V in src\spv\; otherwise the committed .inc files are used.
Raw C++17 and Vulkan 1.3 (vulkan-1.dll is loaded at runtime), Win32 window/input, waveOut audio
with every sound synthesised at startup. No external libraries.

  -validate   turn on the Vulkan validation layer (if installed) and log to pevil.log
  -selftest   scripted run that writes screenshots to test_results\ and exits
