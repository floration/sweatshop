SOLITAIRE (cards)
=================
Ten solitaire games, each in four tiers. Run cards_prebuilt.exe, no install.
Needs Windows and a GPU driver with Vulkan.

THE TIERS (tabs at the top of the picker)
  Classic   the usual four suits, black and red
  Easy      six suits (stars and moons join in), every suit its own color
  Normal    six suits, two to a color, so three colors
  Extreme   six suits, only black and red (in the Night colors, black is blue)

  In Klondike, FreeCell, Yukon and Canfield a card goes on a different color, so fewer colors means
  fewer places to go. The other games go by suit or by rank alone: there the three six-suit tiers
  have the same rules and only look different.

THE GAMES                 Classic                 Easy, Normal, Extreme
  Klondike                7 columns,  52 cards     9 columns,  78 cards   draw 1 or 3, set on its tile
  FreeCell                8 columns,  52 cards    11 columns,  78 cards   4 free cells
  Spider                 10 columns, 104 cards    12 columns, 156 cards   classic: 1, 2 or 4 suits
  Yukon                   7 columns,  52 cards     9 columns,  78 cards
  Scorpion                7 columns,  52 cards     9 columns,  78 cards
  Canfield                4 columns,  52 cards     6 columns,  78 cards   draw 1 or 3, reserve of 13
  Forty Thieves          10 columns, 104 cards    12 columns, 156 cards
  Crescent               16 piles,   104 cards    24 piles,   156 cards   three shifts
  Golf                    7 columns,  52 cards     9 columns,  78 cards
  TriPeaks                3 peaks,    52 cards     4 peaks,    78 cards
  F1 or the Rules button explains the game you are in.

CONTROLS
  Drag               move a card or a run
  Double click       send a card to the best place it fits
  Click              Golf and TriPeaks: play the card
  Right click        send every card home that can go (games with foundations)
  Click the stock    turn cards over / deal / shift the crescent (also Space or D)
  U, Ctrl+Z, Backspace  undo, as far back as you like
  H                  hint, press again for the next one
  F                  finish by itself, once the rest is easy (the button blinks)
  F2                 dev win (also a button in the top bar): sends every card home and plays the win,
                     without touching your records. Menu, then Continue, brings your table back.
  R / N              restart this deal / new deal (N twice if a game is running)
  F1                 rules
  T / B / M          colors (Paper, Night, Classic) / card back (12) / sound
  P                  board pattern: Felt, Plain, Checkers, Stripes, Diamonds, Dots, Suits, Weave,
                     Waves, Bricks (also a button in the picker)
  F11 or Alt+Enter   full screen
  Esc                back to the picker
  F3 in the picker   dev: 192 candidate suits in six tabs (also the button at the top right). Click to
                     pick, Tab or the arrow keys change the tab, C changes the ink, Copy picks puts the
                     list on the clipboard.
  In the picker: 1 to 9 and 0 open a game, Tab or the arrow keys change the tier.

Every game keeps its table in every tier when you leave or quit. Settings, records and running games
are in cards.sav next to the exe; delete it to start over. Files from the older six-game version still
load: what was called Extreme there is Normal now.

BUILDING
  Run build.bat. It needs Visual Studio Build Tools (or g++). glslc from the Vulkan SDK is optional.
  The card art is the "Retrograde Cards 48x64" pack. It came without a license file, so it is not in
  the repository: put retrograde-cards-48x64-v1-0-0.zip in uploads\ first.
  If a file named obj\autotest exists, the build also runs the self test and writes test_results\.

  src\rules.h   the rules of all ten games, no drawing
  src\game.h    picker, table, input, animation, saving
  src\gfx.h     card and font drawing into a 640x360 picture
  src\symbols.h, symbols_more.h  the candidate suits, drawn as shapes and 9x9 pips
  src\vk.h      Vulkan, scales that picture up by whole numbers
  src\audio.h   synthesized sounds
  src\tests.h   self test: pictures, rules, mouse play, random play, solvers
  src\freecell_solver.h  plays 100 FreeCell deals in every tier instead of the self test, when the file
                obj\freecell contains the word run
  tools\bake.cpp  packs the card sheets into src\art.inc

Font: Determination.
