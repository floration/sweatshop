TRAVELLING SPACEMAN
===================
You are the mailman, and the street is made of asteroids. Get to the front door of every one and
hand over the mail, which is ninety years late. Whoever gets theirs rolls out the red carpet to the
neighbors, and you walk on. It is one connected world with no level list: 103 doors, side streets,
and Head Office at the far end, which only sees people with at least 75 deliveries.

It starts on Doorstep, a small planet with eight doors spread over all six sides. There is nothing
on it but rock and crates, and all of it is open from the first step, in any order. Each door shows
one more thing those two can do. Every delivery lights a lamp by the way out, and with five lit
the red carpet to the route rolls out. The other three doors are there for whoever wants them, now
or later. "Skip to the route" in the pause menu leaves right away.

A new trip opens the Mailman's Handbook: eight short pages that explain the rules one at a time, on
the first four doors. Dots show where to walk, a glowing frame shows the crate to push, arrows show
the way it has to go and bright corners where it belongs, and the key to press next is lit. You don't
have to follow it: it works out the way again from wherever you are, and tells you when a crate is
stuck. "Hide the tutorial" in the pause menu closes it, "Show the tutorial" gets it back for as
long as the red carpet hasn't rolled out.

After that the handbook is there to look things up in: press B, or pick Handbook in the pause menu.
It has a page for everything you have come across, 17 in all, and fills up as you travel. Each page
says what the thing does and has a small island where he shows it, by the same rules as the real ones.
New pages are marked, and a note in the corner tells you when there is one. Up and down or a click
turn the page, dragging turns the island. The notes on what each upgrade does with each thing are
prepared (NOTES in src\manual.h), but stay hidden: there are no upgrades in the game yet.

The first 72 doors are one area on plain ground, with nothing but crates, parcels, plates, long
crates and fences:
  Doorstep          8  crates and edges
  Regolith Row      6  the same on small rocks. Its side streets lead to the next ones
  Picket Lane      10  fences
  Parcel Park      11  parcels. They want the parcel on the mat, not you
  Long Acre        11  long crates
  Gatehouse Green  11  plates, and gates that open while something is on them
  The Sorting Yard 15  all of it together, longer, and never without something on top of a crate.
                       Opens once you delivered to one certain door in Parcel Park, Long Acre and
                       Gatehouse Green each
Each new thing gets a door of its own first that shows nothing else. The other 31 doors, with
metal, lasers and gravity panels, come after the Sorting Yard.

It is a sokoban in three dimensions. Every surface of every rock is ground, including the bottom.


THE RULE
--------
You and the cargo obey the same one:

  Heavy floor holds things. Rock, the top of a crate, hard light, and a gravity panel that is on.
  A push moves a thing one step, and over an edge it goes round the corner and stays on.

  Anything else doesn't. On bare metal, or with nothing underneath at all, a thing keeps drifting
  until something is in the way or heavy floor catches it. What drifts into a wall lands on it.
  With nothing in the way it is gone. Cargo stays gone until you undo or start over. You drift
  off into space as well, and then find yourself back where you were before that step.

You can push one thing at a time, never pull, and never climb a step. One tile of room is enough for
you: under anything lower than your cap you duck by yourself, and can still walk and push.

What stands on a crate rides along when the crate is pushed, and goes round an edge in one piece with
it. If there is no room for it, it stays behind.

Houses and plants are in the way of everything, and nothing can be walked or pushed over them.


WHAT YOU MEET
-------------
  Houses           every door belongs to one: cottages, town houses, domes, landed rockets. They are
                   solid. You drift into them and cargo stops at them, but they hold nothing.
                   Once the mail is there the windows light up and the chimney smokes
  Mailboxes        the flag is up until that door has got its mail
  Wooden crates    push them, fill grooves with them, stand on them, block light with them
  Parcels          move like crates, but the customer is waiting for this one. It has to get on to
                   the mat; standing there yourself is not enough. If a step would lose it in space,
                   that step is taken back
  Long crates      two tiles in one piece. One end on the ground holds all of it, so it can stick
                   out over an edge. With no end on the ground it swings round the edge
  Fences           stand on the line between two tiles and run on round the corners of a rock.
                   Neither you nor cargo gets past. What stands on a crate goes over them
  Gates            a fence that opens while its plate is held down. It has as many lamps as the
                   plate has dots, so you can tell them apart without the colors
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
after a delivery so do all the doors that are open to you. If the door you need is out of view, an
arrow at the edge of the screen points to it. Once a stop has its mail, up to four arrows show where to go on.
On Doorstep, once the handbook is away, the arrows point to the three closest doors, and the tip is
about the closest one. Every side of the planet has its own color.


WHO TALKS
---------
At fourteen moments of the trip the game stops for a short scene: the first day, the first red carpet,
the first step into each new neighborhood, and Head Office. His mother calls a lot. Space, Enter or
a click goes on, Esc skips the scene. Each one comes once per trip, "New route" starts them over.

In between he talks to himself now and then: after a delivery, when he gets lost, when you take back a
lot of moves, or when you leave him standing. That never stops the game.

Leave him alone and he looks around, fixes his cap, juggles a letter, waves or taps his foot. After
about forty seconds he gets drowsy, then he sits down and sleeps until you press a key.


CONTROLS
--------
  WASD, arrows     walk and push (forward is where the camera looks). He turns along with the
                   camera, so the key that last moved him always goes the way he is facing
  Space            jump, wherever nothing holds you. You land on whatever is overhead
  Z, U, Backspace  take a move back. Hold for more, there is no limit worth mentioning
  R                start this stop over. With the mail delivered, it puts you back at the
                   door. On Doorstep all crates go back to their places, and you to the start.
                   What is delivered stays delivered
  H                plays the next right move for you
  Mouse drag       look around (either button)       Wheel   zoom
                   (all the way round, from straight above to straight below. How far away the
                   camera is depends on how big the island is; your zoom is kept on top of that.
                   It looks over walls and crates that hide him, unless you just turned it.
                   It never goes into the rock: it slides up along it instead. Rock is only cut open
                   (hatched) while it really hides his head.
                   Left looking diagonally, it eases straight when he walks, so up is up)
  Q, E             turn the view a quarter           C       straighten the view
  F                free camera. The spaceman waits while you fly about: mouse looks, WASD flies,
                   Space and Shift go up and down, Q and E roll, wheel sets the speed.
                   F or Esc puts the camera back
  M, Tab           map. Go straight to any door that has its mail
  B                the handbook: everything you have come across and what it does
  Esc, P           pause. "Show me how" solves the stop from the start
  F11, Alt+Enter   full screen                       F12     screenshot into shots\
  Gamepad          stick or d-pad walk, right stick look, A jump, B undo, X hint, Y start over,
                   bumpers turn, Back map, Start pause. Press the right stick for the free camera
                   (triggers go up and down, bumpers roll), the left stick to straighten the view

OPTIONS (title screen, or pause) has sliders: drag them, or use left and right.
  Background blur  how far out of focus the other islands are, so they don't get mixed up with the
                   one you are on, which is always sharp. 0 is off
  Blur starts      how many tiles away from your island they are still sharp
There is no blur on the map and in the free camera.

The trip is saved in travelling-spaceman.sav next to the exe, cargo and all.


THE TEST LAB
------------
"Test lab" on the title screen is where it gets decided what goes into the game. It has one tiny
room for every pair of things: every ground, block, machine, tool and light with every other. Each
room says in a line what happens, you try it, and answer yes, no or maybe, or leave a note. Nothing
in the lab changes the 103 doors, they still play by the rules above.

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


FRAME RATE
----------
The game draws one picture per refresh of the monitor (vsync, always on), whatever that is. Every
move is a row of keyframes with times, so it takes the same time and passes the same places at 30 Hz
and at 500 Hz; the self test compares them. When you quit, travelling-spaceman.log says how many
Hz the monitor has, how many frames a second there really were and how many came late.

BUILDING
--------
Run build.bat. It uses Visual Studio or its Build Tools (found with vswhere), or g++ if there is
none. The result is travelling-spaceman.exe, and a copy as travelling-spaceman_prebuilt.exe, which
is in the repository so nobody has to build it. Raw C++17, Win32 and Vulkan 1.3, no libraries;
vulkan-1.dll is opened at runtime. With the Vulkan SDK installed the shaders are recompiled,
otherwise the ones in src\spv are used.

Every build ends with a self test: a solver goes through all doors, then walks the entire trip
through the real game code and undoes it again. If one door can't be reached, the build fails. On
Doorstep it also checks that no door can be had without the crates meant for it.

  gen.req     put "480 0 99" in it and build.bat looks for better islands for 480 seconds instead
              (first and last island; add "again" to forget the old ones, "missing" for empty slots,
              "check" to only test the ones there are, after changing the rules).
              "0 0 99 homes" finds a place for every house again, needed after islands change: only
              where the shortest solution stays as long, no rule becomes optional, no carpet is blocked
  shots.req   also render pictures into shots\, without a window. obj\shots.txt can hold a list of
              what to render: title story planet i01 ... i95 islands homes hidden close walk
              lost flash fly carpet map pause lab path blur duck book idle manual inside
              path draws the charts: shots\path_levels.png, which level uses what (the solver takes each
              thing away and looks whether the level can still be done), and shots\path_plan.png and
              path_plan2.png, everything that is planned. It also writes FEATURES.md
              For lab, obj\labrooms.txt lists rooms: "ground/wooden-crate/lava 9" is that room after
              nine steps of its demonstration


FILES
-----
  src\sim.h             the rules
  src\search.h          the solver
  src\levels.h          who lives where, Doorstep, and the islands made by hand
  src\area.inc          who lives on the new streets of the first area
  src\islands.inc       the islands found by gen.cpp
  src\homes.inc         where the houses stand, found by gen.cpp
  src\world.h           fits all islands into one space, each turned to meet its carpet
  src\game.h            moving, undo, and what a move looks like
  src\scene.h           what gets drawn, and the camera
  src\story.h           the scenes, what he mutters, speech bubbles and portraits
  src\book.h            the Mailman's Handbook, the tutorial's pages
  src\manual.h          the handbook's pages to look things up in, and their little islands
  src\chart.h           the planning charts, not part of the game
  src\features.h        the list of everything planned, in the order it turns up
  src\models.h          every shape, made at startup
  src\render.h          Vulkan
  src\audio.h           a small lounge band and all sounds, worked out live
  src\font_satellite.h  "Satellite", the typeface, drawn for this game
  src\lab_sim.h         the rules of the test lab, apart from sim.h
  src\lab_life.h        one time step of the lab, everything at once
  src\lab_rooms.h       builds the lab's rooms, one for each pair
  src\lab.h             the lab's screens, answers and list
  src\main.cpp          menus, input, self test, screenshots
