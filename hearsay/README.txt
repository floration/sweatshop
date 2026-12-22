HEARSAY
=======

A pitch-black 1v1. You will not see them. You fight by sound.

Headphones on. Everything is placed around your head with a binaural model, so left/right, front/behind and
up/down all mean something. Run hearsay_prebuilt.exe and try "ear check" in the menu first.

What you hear
-------------
- Footsteps. Concrete, iron grating, standing water and broken glass all sound different and carry differently.
  Running is loud, walking is audible, sneaking is close to silent.
- Their revolver being reloaded, one shell at a time. Click, click, click.
- Their breathing, if they ran for a while (you get winded too).
- A sonar ping, theirs or yours. A ping shows the pinger the room for a moment, and them too if the ring
  reaches them, but everyone in earshot now knows exactly where it came from.
- Stones you throw, clattering wherever they land. Make them listen to the wrong corner.
- Landmarks that never move: a ceiling fan, a dripping leak, a ticking clock and a dead fluorescent tube that
  still buzzes. They are not mirrored, so they tell you which half of the room you are in.

Sound goes around walls, not through them. A step behind a corner seems to come from the doorway, later
and duller.

What you see
------------
Nothing, mostly. A gunshot lights the room for exactly one frame, and that goes for their shots too. What
you saw then stays on your eyes as an afterimage that cools and fades. Your sonar paints the walls in a
thin cold ring. Between rounds the lights come on, so you can see where everyone actually was.

Firing a gun next to your head leaves you half deaf for a second, with your ears ringing.

Rules: one hit kills, six shots, first to 5 rounds. Spawns are mirrored and so is the room. If a round
goes on for 90 seconds, an alarm starts and pings both of you every 10 seconds.

Controls
--------
  mouse          look
  W A S D        move
  shift          run (loud)
  ctrl or C      sneak (near silent)
  left mouse     fire
  R              reload (one shell at a time; firing interrupts it)
  Q / right mouse  sonar ping (6 s cooldown)
  E / G          throw a stone (2 per round)
  Esc            menu
  F11            fullscreen / window

Modes
-----
- Duel the other one: you against a bot that also only knows what it hears. Pick how well it hears:
  half-deaf, keen, or bat.
- Host a duel / join: 1v1 over the network, UDP port 27631. The host shares their IP, the other types it
  in as  1.2.3.4  or  1.2.3.4:27631. Open or forward the port if you are not on the same LAN.
- Rooms: cistern (flooded, long echoes), foundry (iron grating), archive (tight shelves, broken glass),
  anywhere (a new random room each match).

Settings (menu > settings) are saved to hearsay.cfg next to the exe. "Hearing aid" draws arcs on the
screen showing where sounds came from, if you have no headphones or cannot hear well.

How the sound works
-------------------
The footsteps, gun, ricochets, stones, breathing, water, fan and clock are real recordings, with several
takes of most so they don't repeat. Only the sonar ping, the tube's buzz, the ringing ears and the menu and
round sounds are synthesised, plus some low-end weight under the gunshot.

Each sound is placed with ears measured on a real head (microhrtf, using the SADIE II measurements) instead
of a formula. It reaches you up to seven times: straight from the source, and once off the floor, the ceiling
and the nearest walls around you, each from its own direction and with its own delay. Those bounces are worked
out from the actual room, so standing next to a wall sounds like it. After them comes the room's tail, which
matters more the farther away the sound is. That is what tells you near from far.

Sound travels through the room's walking paths, so around a corner it comes from the opening, farther away
and muffled. Output goes through waveOut at 48 kHz.

Credits
-------
Recordings: the USC Optical Sound Effects Library and Sunset Editorial libraries on archive.org
(Red_Library_* and SSE_Library_*), released under CC0 1.0. The exact files are listed in tools/sources.curl.
Ears: github.com/floration/microhrtf, vendored in microhrtf/. Its head measurements are SADIE II
(University of York), Apache-2.0, by way of OpenAL Soft. See microhrtf/README.md for its licensing notes.

Building
--------
Windows only, C++17 and Vulkan 1.3, no libraries. vulkan-1.dll is loaded at runtime; the Vulkan headers
are vendored in vkheaders/ and the shaders are embedded as SPIR-V (src/spv/*.inc).

  build.bat

finds Visual Studio (or the Build Tools) through vswhere, falls back to g++, builds hearsay.exe and copies
it to hearsay_prebuilt.exe. If the Vulkan SDK is installed, the GLSL in shaders/ is recompiled first.
If a test_results folder exists, build.bat also runs the headless self test (hearsay.exe -selftest:
arenas, the binaural cues, echoes and room tails, the revolver, four bot matches, a host and a guest over
loopback UDP), writes a short test_results\demo.wav of the game's sound, and takes staged screenshots if
test_results\shots.flag exists.

The cut recordings are committed as src/samples.bin, so a normal build downloads nothing. Delete that file to
fetch the originals from archive.org and cut them again with tools/bake.cpp and tools/cuts.txt (Visual C++ only).

Files: src/arena.h (the room, sight and sound paths), src/audio.h (voices, echoes, reverb), microhrtf/ (ears),
src/game.h (rules, the bot, networking), src/render.h (Vulkan), src/main.cpp (window, menu, HUD, tests).
