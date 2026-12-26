GUBBY'S LAYERS
A clay incremental game: dig a planet down layer by layer, fire what you dug, feed it to a
giant, hang the next planet in the sky, and in the end squash them all into one ball.

PLAY
   Run gubbys-layers_prebuilt.exe. Needs Windows and a graphics driver with Vulkan 1.3.
   It saves by itself to gubbys-layers.sav next to the exe, and keeps digging while closed
   for up to 8 hours (24 with the Deep sleep helper).

CONTROLS
   Move the mouse over the block   scrape up clay, no clicking needed
   Click                           everything in the panel on the right; hold to keep buying
   1 to 8                          make a gubby of that size
   M                               buy every gubby and layer upgrade you can
   Tab                             next page of the panel
   F11 or Alt+Enter                fullscreen, Esc leaves it
   Hover over things to read what they do. Volume is on the More page.

HOW IT GOES
   Dig      Scraping and gubbies make clay. Dig deep enough and the layer is cleared. Cleared
            layers keep paying their own clay, which buys that layer's upgrade.
   Gubbies  Eight sizes. Each one makes the size below it, the smallest digs.
   Fire     Trades clay, gubbies and layers for pots and shards. Pots multiply all clay, shards
            buy upgrades. Glazed pots on the shelf help too, and some glazes pair up.
   Eat      Clear all six layers and the giant wakes up. He eats everything and leaves bites,
            which buy helpers that play for you, and open six runs with a broken rule each.
   Orbit    Enough bites hang a new planet. Six planets, each with its own rule. They all run at
            once, and each one helps the two hanging next to it, so their order matters.
   Played by a bot that follows the rules without mistakes it takes about 34 hours, most of them
   idle. First layer 1 minute, first firing 4 minutes, first meal 27 minutes, planet two 8.5 hours.

BUILD
   build.bat finds Visual Studio (or g++), builds gubbys-layers.exe, runs its self test and copies
   it to gubbys-layers_prebuilt.exe. C++17, Win32 and Vulkan only. No libraries.
   shots.req   (any content) also renders screenshots into shots\ without showing a window
   bot.req     (a number of hours) only lets the bot play, timeline in obj\bot.txt

FILES
   src\sim.h      every rule and number          src\game.h     the set, the panel, saving
   src\ui.h       clay boxes, letters, pictures  src\audio.h    sounds and music, made in code
   src\render.h   Vulkan                         src\main.cpp   window, self test, screenshots
   src\bot.cpp    the bot that checks the pace
   tools\assets.py renders every figure in Blender and packs assets\atlas.png and the letters:
      blender -b -P tools/assets.py -- [only name,name] [pack] [font]
   tools\fingerprints.py makes the fingerprints on all the clay, figures and panel alike.
   The letters are Coil, drawn for this game as rolled strings of clay.
   DESIGN.txt has the plan, renders\ the five art styles it was picked from (A won).
