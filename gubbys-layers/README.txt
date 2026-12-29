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
   M                               buy every gubby you can
   Tab                             next page of the panel
   F11 or Alt+Enter                fullscreen, Esc leaves it
   Hover over things to read what they do. Volume is on the More page.

HOW IT GOES
   Dig      Scraping and gubbies make clay. Under every layer is a hard crust, and clay does not
            break it: only hands do.
   Gubbies  Eight sizes. Each one makes the size below it, the smallest digs. Every full ten of a
            size is one more pair of hands.
   Layers   The dots share your hands out between the crust and the layers you have cleared. Hands on
            a layer dig its own clay, and each layer's upgrade does something different. More hands
            on the crust is faster now, more hands on the layers is stronger later.
   Kiln     A batch takes your clay and gubbies and bakes for a while: gentle is slow and gives pots,
            roaring is quick and gives shards. Pots multiply all clay, shards buy upgrades. Glazed
            pots on the shelf can be moved, and some glazes pair up side by side. Broken crusts
            and layer clay stay when you fire.
   Giant    Clear all six layers and he wakes up. He eats everything and leaves bites, which buy
            helpers and open six runs with a broken rule each. After the first meal he orders
            something each time: clay from certain layers, batches of a certain heat, two glazes
            side by side, or hands on certain layers. Served, a meal is worth three.
   Sky      The next planet takes bites and served orders, 8 for the second planet and 24 for the
            ending. Six planets, each with its own rule, all running at once, each helping its two
            neighbors. One of them is in the sun: it goes twice as fast and cooks his orders.
   Stars    Every planet earns up to 100 stars for its deepest dig. They stay for ever.
   Ball     Squashing all six planets is the ending, and then you can dig into the ball: planets
            start over and hang themselves, and every dough you got makes all clay x10. No end.
   A bot that plays well and never sleeps needs about 15 hours to the ending. First layer 21 seconds,
   first firing 2 minutes, first meal 15 minutes, planet two 2 hours. People will be slower.
   Saves from older versions load. Layer upgrades start over in them, and orders start at none.

NUMBERS
   There is no biggest number. 1.23e45 is 1.23 with 45 zeros. e1.23e4 is ten to the 12,300. ee1.00e20
   is ten to the ten to the 1e20. 2.02F100 is a tower of a hundred tens with 2.02 on top.
   The More page can switch 1.23e16 to letters like 12.3aa.

BUILD
   build.bat finds Visual Studio (or g++), builds gubbys-layers.exe, runs its self test and copies
   it to gubbys-layers_prebuilt.exe. C++17, Win32 and Vulkan only. No libraries.
   shots.req   (any content) also renders screenshots into shots\ without showing a window
   bot.req     only lets the bot play, result in obj\bot.txt: "80" plays 80 hours well, "foe 80" plays
               it in 32 bad or sneaky ways ("foe 80 word" only those with that word in the name),
               "endless 40" goes on after the ending, "plan 40" helps pricing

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
