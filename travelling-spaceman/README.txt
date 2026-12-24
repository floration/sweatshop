TRAVELLING SPACEMAN
===================
You are a door-to-door salesman, and the street is made of asteroids. Get to the front door of
every one, ring, sell something. A happy customer rolls out the red carpet to the neighbors, and
you walk on. It is one connected world with no level list: 43 doors, side streets, and Head Office
at the far end, which only sees people with at least 34 sales.

The first six doors are Sales School, one small lesson each: walking, edges, pushing, pushing over
an edge, drifting and jumping. It tells you when a stop can't be finished any more. "Skip training"
in the pause menu goes straight to the route, "Training" on the title screen plays the school again
and keeps all your other sales.

It is a sokoban in three dimensions. Every surface of every rock is ground, including the bottom.


THE RULE
--------
You and the cargo obey the same one:

  Heavy floor holds things. Rock, the top of a case, hard light, and a gravity panel that is on.
  A push moves a thing one step, and over an edge it goes round the corner and stays on.

  Anything else doesn't. On bare metal, or with nothing underneath at all, a thing keeps drifting
  until something is in the way or heavy floor catches it. What drifts into a wall lands on it.
  With nothing in the way it is gone. Cargo stays gone until you undo or start over. You drift
  off into space as well, and then find yourself back where you were before that step.

You can push one thing at a time, never pull, and never climb a step.


WHAT YOU MEET
-------------
  Houses           every door belongs to one: cottages, town houses, domes, landed rockets. They are
                   solid. You drift into them and cargo stops at them, but they hold nothing.
                   After a sale the windows light up and the chimney smokes
  Sample cases     push them, fill grooves with them, stand on them, block light with them
  Mirrors          turn a beam. They roll over when they go round an edge, so the angle changes
  Pink glass       splits a beam in two
  Lasers and eyes  an eye that sees light switches on everything of its color. You block light too
  Plates           the same, but they want weight
  Hard light       bridges that are only there while they are switched on (an outline shows where)
  Force fields     doors that are only there while they are switched off
  Gravity panels   dark with moving squares: they pull. Pale: they are as slippery as metal

If a color has several eyes or plates, all of them have to be satisfied at once.
Switches take effect when everything has come to rest.


FINDING THE NEXT DOOR
---------------------
On the way to a stop its door flashes gold for two seconds, through everything in front of it, and
after a sale so do all the doors that are open to you. If the door you need is out of view, an arrow
at the edge of the screen points to it. Once a stop is sold, up to four arrows show where to go on.


CONTROLS
--------
  WASD, arrows     walk and push (forward is where the camera looks). He turns along with the
                   camera, so the key that last moved him always goes the way he is facing
  Space            jump, wherever nothing holds you. You land on whatever is overhead
  Z, U, Backspace  take a move back. Hold for more, there is no limit worth mentioning
  R                start this stop over. With the sale made, it puts you back at the door
  H                plays the next right move for you
  Mouse drag       look around (either button)       Wheel   zoom
                   (all the way round, from straight above to straight below)
  Q, E             turn the view a quarter           C       straighten the view
  F                free camera. The spaceman waits while you fly about: mouse looks, WASD flies,
                   Space and Shift go up and down, Q and E roll, wheel sets the speed.
                   F or Esc puts the camera back
  M, Tab           map. Go straight to any door you have sold to
  Esc, P           pause. "Show me how" solves the stop from the start
  F11, Alt+Enter   full screen                       F12     screenshot into shots\
  Gamepad          stick or d-pad walk, right stick look, A jump, B undo, X hint, Y start over,
                   bumpers turn, Back map, Start pause. Press the right stick for the free camera
                   (triggers go up and down, bumpers roll), the left stick to straighten the view

The trip is saved in travelling-spaceman.sav next to the exe, cargo and all.


THE TEST LAB
------------
"Test lab" on the title screen is where it gets decided what goes into the game. It has one tiny
room for every pair of things: every ground, block, machine, tool and light with every other. Each
room says in a line what happens, you try it, and answer yes, no or maybe, or leave a note. Nothing
in the lab changes the 43 doors, they still play by the rules above.

  Board            pick a room with the mouse or the arrow keys, Enter opens it, Q and E turn the
                   page. G switches between only the rooms where something special happens and every
                   pair. "No" on the Pieces page skips all rooms with that piece
  Y, N, M          yes, no, maybe. In a room this also goes on to the next one
  T                write a note
  H                show me: plays the room by itself
  WASD, Space      walk and push, jump           X          wait one step
  F                use the tool, if you have one that is used (hook, long jump, turntable)
  Z                take a step back              R          start the room over
  , and .          previous and next room        Esc        back to the board, then to the title

Everything in a step happens at the same moment and nothing moves twice: stepping on to a belt is
one tile, and it carries you from the next step on. Plates and light follow when all has moved.

The answers are kept in travelling-spaceman-lab.txt next to the exe. "Copy my answers" puts them on
the clipboard, ready to paste. INTERACTIONS.md is the whole list to read without playing; every build
writes it anew by playing all the rooms, so it says what the lab really does.


BUILDING
--------
Run build.bat. It uses Visual Studio or its Build Tools (found with vswhere), or g++ if there is
none. The result is travelling-spaceman.exe, and a copy as travelling-spaceman_prebuilt.exe, which
is in the repository so nobody has to build it. Raw C++17, Win32 and Vulkan 1.3, no libraries;
vulkan-1.dll is opened at runtime. With the Vulkan SDK installed the shaders are recompiled,
otherwise the ones in src\spv are used.

Every build ends with a self test: a solver goes through all islands, then walks the entire trip
through the real game code and undoes it again. If one island can't be solved, the build fails.

  gen.req     put "480 0 99" in it and build.bat looks for better islands for 480 seconds instead
              (first and last island; add "again" to forget the old ones, "missing" for empty slots,
              "check" to only test the ones there are, after changing the rules).
              "0 0 99 homes" finds a place for every house again, needed after islands change: only
              where the shortest solution stays as long, no rule becomes optional, no carpet is blocked
  shots.req   also render pictures into shots\, without a window. obj\shots.txt can hold a list of
              what to render: title i00 ... i42 islands homes hidden close walk
              lost flash fly carpet map pause lab
              For lab, obj\labrooms.txt lists rooms: "ground/wooden-case/lava 9" is that room after
              nine steps of its demonstration


FILES
-----
  src\sim.h             the rules
  src\search.h          the solver
  src\levels.h          who lives where, and the islands made by hand
  src\islands.inc       the islands found by gen.cpp
  src\homes.inc         where the houses stand, found by gen.cpp
  src\world.h           fits all islands into one space, each turned to meet its carpet
  src\game.h            moving, undo, and what a move looks like
  src\scene.h           what gets drawn, and the camera
  src\models.h          every shape, made at startup
  src\render.h          Vulkan
  src\audio.h           a small lounge band and all sounds, worked out live
  src\font_satellite.h  "Satellite", the typeface, drawn for this game
  src\lab_sim.h         the rules of the test lab, apart from sim.h
  src\lab_life.h        one time step of the lab, everything at once
  src\lab_rooms.h       builds the lab's rooms, one for each pair
  src\lab.h             the lab's screens, answers and list
  src\main.cpp          menus, input, self test, screenshots
