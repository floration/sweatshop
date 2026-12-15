ZORKFIRE
========

An incremental game about a small fire in an endless dark.

The fire's light has a radius. Whatever the light touches is found, and stays found: groves, ruins, black ponds,
stone, iron, crystal, and the zork burrows. Zorks are small shadow creatures with lamp eyes. They creep in from the
dark toward the fire; click one while it's in the light and it's yours, miss it and it grabs a handful of embers and
runs (click it on the way out to get them back twice over). Tamed zorks gather wood, fan the fire, cut stone, dig
iron and grow glass.

Feed the fire to make it bigger. A bigger fire makes more embers and throws its light further, but it also eats more
wood, and if the wood runs out it shrinks. Out in the dark stand six landmarks, each one teaching something new.
The fourth, the Sky Stair, lets you throw the whole fire up into the sky, where it becomes a star and pays out
starlight for permanent upgrades; then a zork brings a coal from the old fire and you start again, warmer. Seven
stars make a constellation. Somewhere past a million paces the dark has an edge.

A first fire takes roughly 40-60 minutes to reach the Sky Stair. The whole thing is a few hours, and it keeps going
afterwards if you want to.


CONTROLS
--------
Mouse                  everything
  click the fire       stoke it (embers, and a flare of light)
  click a grove        gather wood by hand
  click a glinting ruin search it (embers, sometimes a relic)
  click a wild zork    tame it
Space                  stoke the fire
1 - 5                  Fire / Zorks / Build / Ideas / Stars pages
Shift-click + or -     move every zork into or out of a job
Mouse wheel            scroll a page
M                      mute / unmute
F11 or Alt+Enter       fullscreen (Esc leaves it)

The game saves itself every 30 seconds and when you close it (zork.sav next to the exe). The fire keeps burning
while you're away, up to 12 hours' worth.


BUILDING
--------
Just run zork_prebuilt.exe, or build it yourself:

  build.bat

It finds Visual Studio (or its Build Tools) through vswhere and builds zork.exe with cl, falling back to g++ if
there's no Visual Studio. A successful build is copied to zork_prebuilt.exe. Needs Windows and a graphics driver with
Vulkan 1.3; no SDK is needed to build (the shaders are committed as SPIR-V in src/spv, and are recompiled only when
the Vulkan SDK's glslc is installed).

Raw C++17 and Vulkan, nothing else: vulkan-1.dll is loaded at runtime, the window, input and waveOut audio are
plain Win32, every sound and the music are synthesised at startup, and the font ("Cinder") is hand-drawn in
src/font_cinder.h.

  src/game.h      the whole simulation (fire, light, world, zorks, buildings, ideas, stars, saving)
  src/view.h      drawing the world, the HUD and the side panel
  src/ui.h        immediate-mode drawing, the font renderer, buttons, tooltips
  src/audio.h     synthesised sound effects, the fire, and the campfire guitar
  src/render.h    Vulkan: one flat-colour pipeline, drawn small and scaled up crisp
  src/main.cpp    window, main loop, and the self-test bot

Developer self-test: create an empty file obj\autotest and every build.bat run will also have a bot play the whole
game in simulated time, logging every landmark and prestige to test_results\log.txt with screenshots.
