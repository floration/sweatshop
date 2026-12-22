PLANNET
=======
You're the overseer of a new universe. Pick cards to set its rules and nudge it along, and see who turns up.

Run plannet_prebuilt.exe (Windows, needs a graphics card with Vulkan 1.3), or build it yourself (below).
One universe is 19 cards and takes about ten minutes. There are 20 endings.


HOW IT WORKS
  Every card changes some of six numbers, each from 0 to 10:
    Heat, Order    start in the middle. If either is on a red mark when an age ends, so is the universe.
    Life           needs 5 by the end of The Worlds, or nothing ever lives there.
    Mind           needs 6 by the end of The Living, or nobody ever wonders about it.
    Strife         on a red mark at the end of an age once there are people, they finish themselves off.
    Craft          what they can build, which decides how they can end.
  Rule cards (red border) stay in play. They act every age, or every time you play a card of one kind.
  Every card is one of six kinds: Fire, Water, Stone, Song, Blood, Tool.
  Some pairs of cards react when you play both.
  Point at a card to see what it does to the numbers, rules included.
  Look closer (3 per universe) shows every card for the question instead of the ones you were dealt.
  The last hand depends on what your people turned into. Endings you haven't seen are dealt first.
  The Endings page keeps the ones you've found and gives a hint for the rest.


CONTROLS
  Mouse                      everything
  1 to 5                     play that card
  Arrows or A D, then Enter  pick a card or button (Space works too)
  L                          look closer
  M                          sound on or off
  Esc                        menu
  F11 or Alt+Enter           full screen
  The universe you're in saves after every card, to plannet.sav next to the exe.


BUILDING
  build.bat finds Visual Studio (or its Build Tools) and falls back to g++. It writes plannet.exe and copies it to
  plannet_prebuilt.exe. No libraries are needed: vulkan-1.dll is loaded at run time and the headers are in vkheaders\.
  With the Vulkan SDK installed the shaders are recompiled into src\spv\; otherwise the committed ones are used.

  src\cards.h    all the writing: ages, questions, cards, reacting pairs, endings. Card pictures are short strings
                 of drawing commands, explained at the top of the file.
  src\story.h    the rules. A universe is a seed plus the list of what you did, and saves replay that list.
  src\ui.h       screens, cards and numbers
  src\draw.h     shapes, text and card pictures
  src\font.h     Ephemeris, a font made for this game out of pen strokes
  src\audio.h    the music and sounds, all made while you play. Strife makes it sour.
  src\vk.h       Vulkan
  src\tests.h    self tests
  shaders\       cosmos.frag draws the whole sky, shape.* draws cards and text

  Self tests: make a file called obj\autotest with any of these on their own lines, then run build.bat:
  sim, panel, sound, cards, pics, ends. They run offscreen and write to test_results\.
