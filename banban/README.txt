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
- The pink ones are clingy. Walk straight away from one and it comes along, and
  one behind it holds on to that one. Turn a corner and it loses you.
- A red shutter is a door that is only open while every button is held down. You,
  a crate, anything will do. It checks before each move, so stepping off a button
  is still a move with the shutter open.
- Lie down on a bed and the spare wakes up. From then on that one is you: things
  come out of it, and your old body is the spare. Each body keeps its own turn.
- The spare turns on turntables and mirrors too, when it is pushed onto them.
- Some of you is higher than the rest. Nothing gets up onto raised floor by
  itself, but anything can fall off it. Push a ladder against it and keep
  walking: you go over the ladder in one move. Ladders are pushed like crates.
- Some boards have another side, underneath. A green edge leads round to it, for
  you, crates, ladders and barrels. The side you stand on is always up: walk over
  the edge and all of you rolls over, inside and out. Only the doors on the side
  that is up work. A small map shows the side you can't see, and holding V turns
  you over for a look.

208 boards in 13 chapters: 8 of its own in each, and 8 remixes. The first six
chapters open in order, each after 5 boards of the one before. These open after 5
boards of the first chapter: Casino Strip (the spare), Zombie Estate (clingy
ones), Lost Pyramid (shutters), Jungle Relic (ladders) and Ocean Trench (the
other side). Midnight Freeway (beds, and everything else mixed in) opens after 5
of Casino Strip, and Rocket Base (ladders and the other side at once) after 5 of
Jungle Relic and 5 of Ocean Trench.
A remix mixes in the rule of another chapter, and can't be solved without both.
It opens after 5 boards of its own chapter and 5 of the other one.
On the board list a check means solved, and a diamond means solved in the fewest
moves possible.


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
  Click the rim         door, then shutter, then wall again. With two sides the
                        left and right rim also have the green rolled edge
  V                     turn it over, if it has another side (up to 7 squares wide)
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
  V or Tab              hold to see your other side
  Esc                   pause menu
  F11 or Alt+Enter      fullscreen
  F12                   screenshot

  Gamepad: stick or d-pad moves, A confirms, B undo, X hint, Y restart,
  left shoulder shows the other side.

Options: music, sound, picture (480 lines or sharp), the world outside you on or
off, fullscreen. Progress is saved in banban.sav next to the exe.


BUILDING

Run build.bat. It uses Visual Studio or its Build Tools, or else g++. With the
Vulkan SDK installed it recompiles the shaders; without it, it uses the ones in
src\spv. No other libraries are needed.

After compiling, the game tests itself: a solver goes through all 208 boards and
the build fails if one can't be solved or its fewest-moves number is wrong. It
also makes random moves on made boards and solves one fresh board of each kind.
From chapter 8 on the boards must be impossible without their new rule, and the
remixes without either of their two.

The tile sheets are packed into assets\tiles.bin, without loss. Delete that file
and build.bat makes it again from the PNGs.

  gen.req     put a number of seconds in this file and build.bat searches for
              new boards instead, and writes them to obj\gen.txt. Chapter
              numbers after the seconds search for those chapters only: 1 to
              10, 11 to 20 for their remixes, 21 to 23 for chapters 11 to 13
              and 24 to 26 for theirs
  shots.req   build.bat also renders screenshots into shots\, without a window


CREDITS

The tiles, fonts, sound effects and instruments are the Dreamcast set from
..\thesetthatcontainsallsets. The songs are written in src\audio.h and played on
those instruments.
