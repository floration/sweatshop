TWILIGHT
========
A 3D game engine and editor with a strange, black-and-white, late-night-television look on top of
PS3-era rendering. Everything is original: models, pictures, letters, icons, music and scenes.

Run twilight_prebuilt.exe (or build your own, see below). It opens on the title card of the first demo.
Press Begin to play it, or Esc to go to the editor.

NEEDS
  Windows 10 or 11 and a graphics card with a Vulkan 1.3 driver.

ANYWHERE
  F5                 play the open scene, or leave play and go back to the editor
  F11 or Alt+Enter   full screen
  F12                save a screenshot to export\
  Ctrl+S             save the project        Ctrl+Z / Ctrl+Y   undo / redo

PLAYING
  WASD or arrows     move, drive or fly
  Mouse              look (third person, first person and space scenes)
  Space              jump; handbrake in the racer
  Shift              run
  Left click         swing or shoot
  Esc                pause menu

THE TABS
  Scene     Fly with the right button held plus WASD and Q/E, Shift for faster. Middle button slides the
            view, wheel moves in and out. 1 move, 2 turn, 3 size. Hold Shift while dragging to ignore the
            snap. G grid, F look at the selected thing, Delete, Ctrl+D copy.
            Every thing can be given a job under "Does": player, enemy, turret, pickup, door, talker,
            lift, spring, hazard, checkpoint, trigger, goal, physics, breakable, light, particles and more.
            Scene settings holds the sky, sun, fog, weather, camera style, gravity and music.
  Model     Build models from 16 shapes with parents and pivots. Right button orbits.
  Animate   Clips and keys on a timeline. Space plays. Dragging a part drops a key at the playhead.
  Image     Draw 64 x 64 textures, fill them with generated patterns, bring in a picture, save a PNG.
  Font      30 typefaces from one hand-drawn alphabet. Four of them (My Pixels A and B, My Strokes A
            and B) are yours to redraw. The Icons page has 170 icons you can also redraw.
  Shader    32 material slots built from 12 kinds of shading, with sliders. This is a material editor:
            you do not type shader code in it. To write your own, edit shaders\ and rebuild.
  UI        Lay out HUDs and menus from panels, labels, icons, bars, buttons, sliders, toggles, maps.
            Any font, any icon, with outline, shadow, glow, wave, shake and gradient. Labels can show
            live values such as {score} or {speed}.
  Render    Nine film looks (Twilight 1959, Hard noir, VHS tape, Comic ink ...) and every slider in them.
  Assets    117 models in nine packs: basics, surreal, horror, platformer, shooter, racing, RPG, space
            and detective.

DEMO SCENES
  Doorway            surreal walk, third person       Lantern Vale     village quest, from above
  Hollow House       haunted house, first person      Far Orbit        space flight
  Cloud Steps        platformer                       Rain on Fifth    detective story, third person
  Sector Nine        shooter                          Shadow Line      side-scrolling platformer
  Midnight Circuit   three-lap race                   Blank Stage      an empty floor to start from

FILES
  twilight_project.twp   your project, saved next to the exe. The save before it is kept as .bak.
  export\                screenshots and saved pictures
  twilight.log           what happened on the last run, useful if it will not start
  "New" goes back to the stock project. Undo brings yours back.

LIMITS
  Games run inside TWILIGHT; it does not export a separate game exe.
  Models are made from its own shapes. It does not import OBJ, FBX or glTF.
  There is no scripting language: behavior comes from the "Does" list and triggers.
  Fonts are drawn in the editor. It does not load TTF files.

BUILDING
  Run build.bat. It finds the Visual Studio Build Tools (or g++), builds twilight.exe and copies it to
  twilight_prebuilt.exe. If the Vulkan SDK is installed the shaders are recompiled too; if not, the
  SPIR-V in src\spv is used. No libraries to install: vulkan-1.dll is loaded when the program starts.
  Create an empty file obj\autotest and build.bat also runs the self-test, which writes checks and
  screenshots to test_results\.
