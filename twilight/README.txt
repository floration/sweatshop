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
            and B) are yours to redraw. The Icons page has 192 icons you can also redraw.
  Shader    64 material slots (eight left empty for you) built from 12 kinds of shading, with sliders. This is a material editor:
            you do not type shader code in it. To write your own, edit shaders\ and rebuild.
  UI        Lay out HUDs and menus from panels, labels, icons, bars, buttons, sliders, toggles, maps.
            Any font, any icon, with outline, shadow, glow, wave, shake and gradient. Labels can show
            live values such as {score} or {speed}.
  Render    34 film looks (Twilight 1959, Hard noir, VHS tape, Comic ink, Night vision, Blueprint ...)
            and every slider in them.
  Assets    586 models in 24 packs: basics, surreal, horror, platformer, shooter, racing, RPG, space,
            detective, small town, home, western, underwater, carnival, winter, nature, laboratory,
            Dusk theater, Lost temple, Neon city, Pirate cove, Grand hotel, Dinosaur valley and
            Clockwork town.

SCENE IDEAS
  Stuck for a story? Scene > Scene ideas has 28 written premises (The Borrowed Street, Thirteen O'Clock,
  The Wrong Number, Ghost Tide ...). Picking one builds a small scene around it that you can play right
  away: opening words, sky, film look, HUD, four sets, things to collect and a way out. Then change it.
  Surprise me, at the top, shuffles the same parts into something new each time.

THE DUSK THEATER SET
  An original set in the spirit of late-night 1950s strange-story television. 60 models: a studio with a
  television-headed host, cameras, lights and painted scenery; false house fronts and cardboard neighbors;
  faceless and masked people; a night train; a waiting room; a radio station; giant toys; clocks, keyholes
  and a moon in a cage. It also has 10 ready-made sets (from Soundstage parlor on), 3 scene templates
  (Soundstage, The void, False street), 4 screens (Late show HUD, Opening card, Act break, Sign-off),
  2 film looks (Kinescope, White room), 2 moods and 8 of the demo scenes.

PRESETS
  Scene     New from a template: 21 starting scenes. Add a ready-made set: 65 groups such as a campfire,
            a kitchen or a gas station. Scene settings: 34 moods (sky, sun, fog, weather) and the film looks.
            With a light or particles selected: 18 lights and 23 particle effects.
  Animate   Add a ready-made clip: 17 that work on any model, and 18 motions for people (run, dance, sit ...).
  Image     Start from a texture copies any stock texture into the slot you are drawing on.
  Shader    Start from a preset copies any stock material into the open slot.
  UI        32 screens, 28 ready-made widgets, 26 text styles, and 14 color themes for one widget or the
            whole screen.
  Opened a project from an older version? Assets > Bring in missing defaults adds the new models, scenes,
  screens, materials and textures it does not have yet and leaves yours alone.

DEMO SCENES
  Doorway            surreal walk, third person       Lantern Vale     village quest, from above
  Hollow House       haunted house, first person      Far Orbit        space flight
  Cloud Steps        platformer                       Rain on Fifth    detective story, third person
  Sector Nine        shooter                          Shadow Line      side-scrolling platformer
  Midnight Circuit   three-lap race                   Blank Stage      an empty floor to start from
  Main Street        small-town mystery               Closed Carnival  ticket hunt after dark
  Dry Gulch          western shooter                  White Station    survival in the snow, from above
  Sunken Road        walk on the sea bed              Night Lab        first-person escape
  Fox Hollow         autumn woods at dusk             Salt Flat Rally  desert race
  From the Dusk theater set, each leading to the next:
  Stage Five         a studio with no audience        The Long Minute  platformer on clock faces
  House Fronts       a street with nothing behind it  Dead Air         a radio station in the desert
  Night Local        the last train of the evening    Now Serving      a waiting room
  Small Hours        doll-sized in your own house     Last Cup         a diner on repeat
  Temple, city and cove, also chained together:
  The Gilded Room    idols and their guards           Canopy Run       platformer above the jungle
  Wet Neon           a night market in the rain       Sky Lanes        flying a hover car between towers
  Smuggler's Cove    doubloons on the beach           Lamp Keeper      a dark lighthouse, from above
  Hotel, valley and clockwork, which carry straight on from there:
  Checking In        a lobby that knows your name     The Ninth Floor  a corridor, first person
  Valley of Thunder  amber among the dinosaurs        Fire Mountain    platformer over lava
  Wind-Up Town       a street that runs on a spring   Above the Weather  a biplane among airships
  Then sixty-four short stories, one after another. The last door leads back to Doorway. By kind:
  Streets     The Parade Goes On, Trick or Treaty, The Same Diner, Umbrella Weather, Harvest Row,
              Snowed-In Avenue
  Squares     The Town Clock Is Lying, Carousel for One, The Listening Stones, Moon Picnic,
              The Wishing Hour, Whale Song, Side B
  Rooms       Six Quiet Rooms, The Museum of You, Ward Zero, The Patient Pharaoh, Staff Only,
              Grandmother's Attic. One wall in each is really a door, and it wants a key.
  Mazes       A Hedge Against Time, The Library That Reads You, House of Glass, Cold Storage,
              The Filing Department
  Jumping     A Stack of Sundays, Sugar Rush Hour, Gravity Took the Day Off, The Pond at Midnight,
              Iceberg, Party of One, Please Mind the Vacuum
  Climbing    The Stair That Forgot, The Beanstalk Next Door, The Lighthouse Upstairs,
              Station Identification
  Islands     The Better Neighborhood, Rooftops After Rain, The Shipwreck Committee,
              The Traveling Show, Small Homes, Large Sky
  Flying      The Whale Road, Once Around the Moon, The Dragon's Commute, Falling for Years,
              The Toy Air Show
  Racing      The Midnight Derby, Runaway Sleigh Night, The Brass Grand Prix, Loop Forty,
              Last One to the Lighthouse
  Side view   Paper Shadows, Stage Left, Forever, The Factory Sings, Where the Vines Were Going,
              The Cat's Side of It
  Fighting    Tin Soldiers at Noon, The Graveyard Shift, Garden of Polite Slimes, Raptor Recess
  Shooting    High Midnight, The Appliance Uprising, Red Dust Station, Bunker Thirteen
  Doors       Two Doors Down, The Dream Has Exits, The Last Door on the Left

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
