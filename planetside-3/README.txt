LOW WATER
=========
A huge three-way territory war in first person, in the spirit of the big combined arms shooters. It is an original game: its own
world, crews, machines, map, look and music. It is not PlanetSide and uses nothing from it.

One night the sea went down a hole. Three salvage crews fight over the dry basin and the bronze plug in its middle, which hangs on
a chain that goes up into the sky.

9,000 fighters are in the basin at all times, 3,000 in every crew. You are one of them and the rest are bots. There is no online
play. If that is too much for your PC, WAR SIZE in the settings goes down to 2000, 1000, 500 or 100 in every crew.

Play: run lowwater_prebuilt.exe (Windows, a graphics card with Vulkan 1.3). Nothing to install.


THE WAR
- Thirteen strongholds: three homes that cannot fall and ten to fight for.
- Stand near a beacon to turn it. More of you than of them turns it faster.
- Hold most of the beacons of a stronghold until the bar fills, and it is yours.
- You can only take ground that is linked to ground you hold. The lines on the map show the links.
- Seven strongholds win the tide. After 30 minutes the crew with the most wins it. Then a new tide begins.
- The gold ring on the map is where your crew is pushing.
- Whoever holds the plug pays half for machines.

CREWS
  KILNGUARD      slow, hard hitting rifles
  WRACKBORN      fast rifles with deep magazines
  ROSE LANTERN   straight, accurate rifles

TRADES (F is the ability)
  SKIMMER   scoped long gun, fades from sight
  KITE      burner pack to fly with, a dash through the air
  MENDER    tool that heals and revives, a wave that mends everyone near
  RIGGER    shotgun, tool that repairs machines, a sentry gun
  BREAKER   heavy gun and rocket tube, a second skin of shield

MACHINES (bought with brine on the deploy screen; brine comes faster the more ground your crew holds)
  CRAB       walking cannon that climbs almost anything
  SKIFF      fast hover craft with two guns
  RAY        flies, guns and rockets
  NAUTILUS   parked, it opens and your crew can come ashore at it

Kills, revives, repairs and beacons earn marks. Marks buy permanent upgrades.


CONTROLS
  Mouse          look
  W A S D        move
  Left button    fire
  Right button   aim; rockets in the ray
  Space          jump; hold to fly as a kite; hop in the skiff; up in the ray
  Shift          run; boost in the skiff and the ray
  Ctrl or C      crouch; down in the ray
  R              reload
  F              ability
  G              throw a sea urchin (grenade)
  E              climb into a machine or out of it
  1 2 3, wheel   weapons
  M              map
  Tab            scores
  Enter          go, on the deploy screen
  Esc            menu (the war waits)
  F11            fullscreen
  F12            screenshot, saved next to the exe

Settings, marks and upgrades are kept in lowwater.cfg next to the exe.


BUILDING
Run build.bat. It needs the Visual Studio Build Tools (or g++) and nothing else: Vulkan is loaded at runtime, its headers are in
vkheaders, and the shaders are embedded as SPIR-V from src/spv. If glslc is installed, the shaders are compiled again.
Success prints BUILD OK and copies the exe to lowwater_prebuilt.exe.

  src/main.cpp    window, input, settings file, loop
  src/app.h       player control, camera, deploy screen, HUD, menus
  src/game.h      the war: fighters, bots, machines, shots, beacons
  src/gang.h      spreads the bots over the processor's cores
  src/world.h     the basin, collision, walking maps
  src/sites.h     the strongholds
  src/models.h    fighters, machines, weapons, sea growth
  src/scene.h     posing everything for the picture
  src/render.h    Vulkan, and the crowd on the graphics card
  src/ui.h        letters and panels
  src/audio.h     sounds and music, all made at startup
  src/tests.h     checks without a window

Checks: write lines into test.req and run build.bat. Each line is one run: "war 600 1 3000" (seconds, seed,
fighters in every crew), "models", "shots 0" to "shots 4", "sound", "window". Results are printed, pictures are in shots.
"perf" (or "perf 2560 1440") measures the speed, alone in the file. Everybody further off than 48 m is sorted out and drawn by the
graphics card itself (shaders/cull.comp, crowd.vert); only the fighters close to you are posed limb by limb on the processor.

Letters: Hardpoint and Tidepool, from ../fonts.
