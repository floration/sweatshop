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
            once, and each one helps the two hanging next to it. On the way to the next planet
            there are three marks, and each one makes his bites x1.5.
   Stars    Every planet earns up to 100 stars for its deepest dig. They stay for ever.
   Ball     Squashing all six planets is the ending, and then you can dig into the ball: planets
            start over and hang themselves, and every dough you got makes all clay x10. No end.
   Played by a bot that follows the rules without mistakes the ending takes 19 to 23 hours, most of
   them idle. First layer 1 minute, first firing 4 minutes, first meal 28 minutes, planet two 6 hours.

NUMBERS
   There is no biggest number. 1.23e45 is 1.23 with 45 zeros. e1.23e4 is ten to the 12,300. ee1.00e20
   is ten to the ten to the 1e20. 2.02F100 is a tower of a hundred tens with 2.02 on top.
   The More page can switch 1.23e16 to letters like 12.3aa.

BUILD
   build.bat finds Visual Studio (or g++), builds gubbys-layers.exe, runs its self test and copies
   it to gubbys-layers_prebuilt.exe. C++17, Win32 and Vulkan only. No libraries.
   shots.req   (any content) also renders screenshots into shots\ without showing a window
   bot.req     only lets the bot play, result in obj\bot.txt: "80" plays 80 hours well, "foe 80" plays
               it in 23 bad or sneaky ways, "endless 40" goes on after the ending, "plan 40" helps pricing

FILES
   src\sim.h      every rule and number          src\game.h     the set, the panel, saving
   src\ui.h       clay boxes, letters, pictures  src\audio.h    sounds and music, made in code
   src\render.h   Vulkan                         src\main.cpp   window, self test, screenshots
   src\bot.cpp    the bot that checks the pace   src\foe.h      the players who try to break it
   src\big.h      numbers of any size
   tools\assets.py renders every figure in Blender and packs assets\atlas.png and the letters:
      blender -b -P tools/assets.py -- [only name,name] [pack] [font]
   tools\fingerprints.py makes the fingerprints on all the clay, figures and panel alike.
   The letters are Coil, drawn for this game as rolled strings of clay.
   DESIGN.txt has the plan, renders\ the five art styles it was picked from (A won).
