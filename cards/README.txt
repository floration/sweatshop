SOLITAIRE (cards)
=================
Klondike, FreeCell and Spider, plus an extreme version of each with two more suits
(stars and moons) and more columns. Run cards_prebuilt.exe, no install.
Needs Windows and a GPU driver with Vulkan.

THE GAMES
  Klondike           7 columns, 4 suits, 52 cards. Draw 1 or draw 3, set on its tile in the picker.
  FreeCell           8 columns, 4 suits, 52 cards, 4 free cells.
  Spider            10 columns, two decks (104 cards). 1, 2 or 4 suits, set on its tile.
  Klondike Extreme   9 columns, 6 suits, 78 cards.
  FreeCell Extreme  11 columns, 6 suits, 78 cards, still 4 free cells.
  Spider Extreme    12 columns, two decks of 6 suits (156 cards): 6 cards a column, 7 deals, 12 runs.

  Stars and moons are a third color. In Klondike and FreeCell a card goes on any card that is one
  higher and a different color, so in the extreme games four suits fit instead of two.

CONTROLS
  Drag               move a card or a run
  Double click       send a card to the best place it fits
  Right click        send every card home that can go (Klondike, FreeCell)
  Click the stock    turn cards over / deal a row (also Space or D)
  U, Ctrl+Z, Backspace  undo, as far back as you like
  H                  hint, press again for the next one
  F                  finish by itself, once the rest is easy (the button blinks)
  F2                 dev win (also a button in the top bar): sends every card home and plays the win,
                     without touching your records. Menu, then Continue, brings your table back.
  R / N              restart this deal / new deal (N twice if a game is running)
  F1                 rules
  T / B / M          colors (Paper, Night, Classic) / card back (12) / sound
  F11 or Alt+Enter   full screen
  Esc                back to the picker

Each of the six games keeps its table when you leave or quit. Settings, records and running games are
in cards.sav next to the exe; delete it to start over.

BUILDING
  Run build.bat. It needs Visual Studio Build Tools (or g++). glslc from the Vulkan SDK is optional.
  The card art is the "Retrograde Cards 48x64" pack. It came without a license file, so it is not in
  the repository: put retrograde-cards-48x64-v1-0-0.zip in uploads\ first.
  If a file named obj\autotest exists, the build also runs the self test and writes test_results\.

  src\rules.h   the rules of all six games, no drawing
  src\game.h    picker, table, input, animation, saving
  src\gfx.h     card and font drawing into a 640x360 picture
  src\vk.h      Vulkan, scales that picture up by whole numbers
  src\audio.h   synthesized sounds
  src\tests.h   self test: pictures, random play, a playing bot, a FreeCell solver
  tools\bake.cpp  packs the card sheets into src\art.inc

Font: Determination.
