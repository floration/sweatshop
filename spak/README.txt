SPAK - an orbital factory
=========================

Build a modular space station in low orbit and grow it into a factory. Drone bays strip ore from passing
asteroids, mag tubes carry it through refineries and fabricators, and the products build more station.
Keep the power on through the eclipse, keep the crew breathing and fed, research new tech, launch
satellites, put outposts on other worlds, and finally feed 50 warp cores into a Warp Gate.

Run spak_prebuilt.exe (Windows, any Vulkan 1.3 GPU).

Controls
--------
  WASD / arrows        pan the camera (Shift = faster)
  Q / E                turn the camera
  Mouse wheel          zoom
  Right / middle drag  orbit the camera
  1-6                  build categories (Logistics, Power, Production, Crew, Science, Space)
  Left click           place the selected module / select a module to inspect it
  Left drag            lay mag tubes or truss; the line bends into an L to follow the cursor
  R  (Shift+R)         rotate what you're placing, or the selected module in place
  F or middle click    pipette: pick up the hovered module as the build tool, recipe included
  Shift+right click    copy a module's recipe / filter / crew priority
  Shift+left click     paste them onto a module of the same type
  X                    deconstruct tool (click or drag, full refund)
  Right click          drop the tool / deselect
  Delete / Backspace   remove the selected module
  T / C / I / M        research tree, crew, storage, system map (top bar stats are clickable too)
  G                    power graph: generation, demand and battery charge over the last orbit
  U                    upgrade the selected module to Mk II
  Shift+click a tech   queue it; queued research starts by itself when the current one finishes
  Space                pause        + / -   game speed (up to x8)
  F5 / F9              save / load (press F9 twice; it also autosaves and saves on exit). The research queue,
                       shuttles and freighters in flight are saved too. Saves from older versions still load.
  F11 or Alt+Enter     fullscreen
  F1                   controls      Esc   close panels / menu

Getting started
---------------
New to it? Pick Tutorial on the title screen. It walks you through your first production line one step at a
time (the right build buttons pulse) and plays with Relaxed rules. Tick "Relaxed rules" before New Station
for the same gentle pace without the tutorial: life support runs at half speed and crew never leave.

How it works
------------
- Everything lands in one station inventory: the Command Core plus Storage Silos. Build costs come out of it.
- Machines push their output out of the side with the glowing arrow. Tubes carry items into whatever they
  point at. Routers split a line evenly, Sorters pull one item type off to the side.
- The Core and Silos can be set to feed one item type back out, which is how you supply machines from storage.
- A tube fed from the side becomes a curved corner, and items follow the bend.
- The storage panel (I) shows how much of each item your station made in the last minute.
- While placing a powered module, the yellow squares show where the Core and substations deliver power.
- Storage keeps at most 200 hydrogen and 400 oxygen; anything beyond is vented so gases never clog the station.
- Power: the Core makes a little. Solar Arrays make 100 kW but nothing in the planet's shadow (about a third
  of every 8-minute orbit, the top bar counts down to it). Batteries carry you through. Substations connect
  everything within 4 cells and link to each other up to 9 cells apart.
- Crew: each person uses oxygen, food and water. Ice -> Refinery -> Water -> Electrolyzer (oxygen + hydrogen)
  and Hydroponics (food). Fabricators, labs and launch bays need crew to run; set priorities in the crew panel
  (C). Shuttles bring new crew while there are free beds and morale is good. Habitat Rings add beds.
- Research: Fabricators make Data Cores, Labs turn them into research. Pick a tech in the tree (T).
- Fusion Reactors follow the load: they only burn Helium-3 for power the station is short of (or to top up the
  batteries), so a reactor you don't need sits idle with its fuel intact.
- Module Upgrades (research) lets you take Drone Bays, Refineries, Fabricators, Electrolyzers, Hydroponics and
  Labs to Mk II: 50% faster for 30% more power, for 4 Processors and 4 Hull Panels (refunded on deconstruct).

Windfalls and hazards
---------------------
- Rich asteroids: every 6-11 minutes a big ore-veined rock drifts past for 90 seconds. Drone Bays set to mine its
  ore work 3x faster until it's gone (the top bar shows RICH ROCK and the countdown). Switch bays over to cash in.
- Debris storms: once the station has a dozen or so modules, a storm hits every 12-20 minutes, with a 45 second
  warning. Solar arrays, batteries, production, crew and space modules outside a Deflector's field can be knocked
  out. Crew repair them with 2 Hull Panels each. Research Deflectors (cheap, early) and place Deflectors (Power tab):
  each shields everything within 6 cells and only draws full power during a storm. Relaxed rules: no storms.
- Freighters that find every Docking Port full wait in orbit instead of throwing their cargo away.
- Space: Launch Bays fire satellites (survey reveals worlds, solar relays beam power, comms speed research)
  and landers. A lander builds an outpost on another world, whose freighters bring exotic resources back to
  Docking Ports. Those unlock fusion power and, at the end, the Warp Gate.

The backdrop
------------
The planet, its atmosphere, the Milky Way and the stars are baked on your CPU at startup by UniverseBox
(floration/universebox, included in universebox_src/), a physically based sky renderer. There are two
cube maps, orbital day and the planet's night side with city lights, and the station's lighting crossfades
between them as you orbit. The first bake takes a few seconds in the background and is cached in
spak_sky.bin next to the exe (delete it to rebake).

Building
--------
Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere, falls back to g++, builds spak.exe
and copies it to spak_prebuilt.exe. If the Vulkan SDK's glslc is installed, the shaders in shaders/ are
recompiled into src/spv/ first; otherwise the committed SPIR-V is used. vulkan-1.dll is loaded at runtime,
so no SDK is needed to build. Raw C++17, Win32 and Vulkan, no external libraries.

  spak.exe --test      self-test: bakes the sky, runs the demo station, writes test_results\
  spak.exe --validate  run with the Vulkan validation layer (if installed), log in spak.log

Source: src/main.cpp (window, loop), game.h (camera, tools, UI, scene), sim.h (simulation), defs.h (items,
modules, recipes, tech), models.h (procedural 3D models), render.h (Vulkan), skybake.cpp (UniverseBox),
audio.h (synth sound and music), shaders/ (GLSL).
