SOKOBANBAN
==========

A crate-pushing puzzle that contains itself. You are the puzzle: a cube with a
face, sneakers and gloves, and the board you are solving is on top of your head.
You also stand on that board, as one of its pieces, with the board on your head,
and so on inward and outward for ever.

Run banban_prebuilt.exe. It needs Windows and a graphics card with Vulkan.


RULES

- Cover every goal square, then stand on the square with your own face on it,
  the right way round.
- You push one crate at a time. A crate that can move, moves.
- A gap in the wall of the board is a door in your side. It is the same door.
- Whatever leaves through a gap comes out of you, on the side that door is
  facing.
- A crate that can't move goes into you instead, if you have a door on that
  side. It turns up at that gap on the board.
- Barrels roll until something stops them, through you as well.
- Turntables turn you a quarter. Ice mirrors swap your left and right. Both
  move your doors.
- The blue one is a spare you, asleep. It has your doors and your board, and you
  push it like a crate. When it is stuck, crates go into it through its doors,
  and so do you. Nothing comes out of it: things only come out of you.

56 boards in 7 chapters. A chapter opens when 5 boards of the one before it are
solved. The last one, Casino Strip, has the spare in it and opens after 5 boards
of the first chapter, so you can go there early. On the board list a check means
solved, and a diamond means solved in the fewest moves possible.


FRESH BOARDS

The game finds new boards by itself, for as long as you like. Pick a kind (any
chapter you have opened, or anything) and a size (8 to 20 moves, 21 to 40, or 41
and up). The next board is worked out while you play and is waiting inside you
when you win. Long ones can take a while to find.


MAKE YOURSELF

A board maker with room for 12 boards, 3 to 9 squares wide, up to 7 pieces each.
A solver checks the board after every change and says if it can be solved, and in
how few moves.

  Left click or drag    put down the chosen piece
  Right click or drag   erase
  Click the rim         open or close a door
  Mouse wheel or H      next piece
  Arrows, Enter         the same without a mouse
  Z                     undo
  R                     try the board
  Esc                   back

Copy puts the board on the clipboard as a line of text, and Paste reads one, so
boards can be sent in a chat. "Copy this board" in the pause menu does it for any
board in the game. Your boards are in banban_boards.txt next to the exe.


CONTROLS

  Arrows / WASD         move
  Z or Backspace        undo (hold for more)
  R                     restart the board
  H                     hint: the next move of a shortest solution
  Mouse wheel           fall into yourself, or climb out
  Right mouse drag      look around
  C                     reset the view
  Esc                   pause menu
  F11 or Alt+Enter      fullscreen
  F12                   screenshot

  Gamepad: stick or d-pad moves, A confirms, B undo, X hint, Y restart.

Options: music, sound, picture (480 lines or sharp), the world outside you on or
off, fullscreen. Progress is saved in banban.sav next to the exe.


BUILDING

Run build.bat. It uses Visual Studio or its Build Tools, or else g++. With the
Vulkan SDK installed it recompiles the shaders; without it, it uses the ones in
src\spv. No other libraries are needed.

After compiling, the game tests itself: a solver goes through all 56 boards and
the build fails if one can't be solved or its fewest-moves number is wrong. It
also makes random moves on made boards and solves one fresh board of each kind.

  gen.req     put a number of seconds in this file and build.bat searches for
              new boards instead, and writes them to obj\gen.txt. A chapter
              number after the seconds searches for that chapter only
  shots.req   build.bat also renders screenshots into shots\, without a window


CREDITS

The tiles, fonts, sound effects and instruments are the Dreamcast set from
..\thesetthatcontainsallsets. The songs are written in src\audio.h and played on
those instruments.
