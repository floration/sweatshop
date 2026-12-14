FPTS - a pocketful of minigames
================================

A collection of 20 small minigames you can pick from a menu, handheld-style. Five categories, four games each.
Mouse only (the mouse is your stylus). Best scores, unlocked levels and your casino coins are saved to fpts.sav
next to the exe.

LEVELS  (beat a level to unlock the next; replay any unlocked level)
  Lights Out    - click a light to flip it and its neighbours; turn them all off. 30 levels, with a par.
  One Stroke    - drag one line from the dot through every open square exactly once. 30 levels.
  Brick Break   - paddle and ball, mouse moves the paddle, click to launch. 20 levels, 3 balls each.
  Color Flood   - grow your blob from the top-left corner by picking colours; fill the board within the move limit. 30 levels.

SCORE
  Bomb Sort     - red and black bombs walk out of the middle. Drag each into the pen of its colour before its
                  fuse runs out. A wrong pen or a burnt-out fuse ends it.
  Wanted!       - find the face on the WANTED poster in the crowd. +5 s per find, -10 s per wrong click. The
                  crowd grows and starts scrolling, bouncing, spinning in rings and raining.
  Bonk!         - bonk the faces popping out of holes (glowing ones are worth 3), not the bombs. 40 seconds.
  Star Catch    - move the basket, catch stars, dodge bombs. 3 hits and you're out.

REFLEX
  Quick Draw    - click the instant it says DRAW!. Best average over 5 rounds, early clicks are fouls.
  Juggle        - click the heads to bop them back up; off-centre hits steer. More join as you go.
  Echo          - repeat the light-and-tone sequence; it grows by one each round.
  Target Pop    - click targets before they shrink away; centre hits are worth more. 30 seconds.

CASINO  (one shared coin purse; start with 100, the house spots you 50 if you go broke)
  Picture Poker - five picture cards, hold some and draw once, beat the dealer's hand.
  Blackjack     - hit, stand or double; dealer stands on 17, blackjack pays 3 to 2.
  Slots         - three reels, click to stop each one.
  High or Low   - guess the next card, the pot grows with every right guess, cash out before you miss.

OTHER
  Memory Match  - find the ten pairs, fastest time.
  Minefield     - left click digs, right click flags, click a number to dig around it. Fastest time.
  Slide Puzzle  - the 15 puzzle, fastest time.
  Sketch        - doodle pad with colours, brush sizes and stamps.

Controls
  Mouse         everything
  Esc           pause (in a game), back (in menus); casino games and Sketch go straight back
  Left/Right    switch category on the main menu
  Enter/Space   play / retry / next level
  F11, Alt+Enter  fullscreen
  F2            palette snap on/off
  F3            LCD pixel grid on/off

Look
  Everything is drawn into a 480x360 picture with hard pixel edges, blown up to the window in whole-pixel steps,
  snapped to the ENDESGA 32 palette with a light ordered dither, with a faint handheld-LCD grid when the pixels are
  big enough. Text uses the Determination pixel font (baked into the exe from assets\determination.ttf).

Building
  Run build.bat. It finds Visual Studio (or its Build Tools) through vswhere and falls back to g++.
  If the Vulkan SDK is installed, shaders\*.vert/frag are compiled to src\spv\*.inc first; otherwise the
  committed .inc files are used. Output: fpts.exe, copied to fpts_prebuilt.exe.
  Raw C++17 + Vulkan 1.3 (vulkan-1.dll loaded at runtime), Win32 window/input, waveOut audio. No libraries.

Code
  src/main.cpp        window, loop, menu, level select, pause and results screens
  src/core.h          input, random, game registry, save file, buttons, particles, shared art (faces, cards, symbols)
  src/games_*.h       the games, one namespace each; every game registers itself with REG({...})
  src/draw.h          SDF shape drawing on a 960x720 canvas, rasterised at 480x360
  src/font.h          Determination pixel font atlas (5x7 fallback)
  src/vk.h            the Vulkan renderer
  src/audio.h         tiny synth: sound effects, jingles and the menu tune
