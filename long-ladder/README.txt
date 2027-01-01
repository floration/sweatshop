LONG LADDER
A puzzle game about carrying a ladder that is much too long.

Run long-ladder_prebuilt.exe. Windows 10/11 with a Vulkan 1.3 graphics driver.

HOW IT WORKS
  One key is one step, and nothing moves unless you do.
  You take up one tile, the ladder one to seven in a line (five to begin with), and you always hold it at one of them.
  Get yourself and a ladder onto the glowing blue outline. Which way round doesn't matter.

  High things (walls, buildings, blocks) stop you and the ladder.
  Low things (fences, water) only stop you. The ladder passes over them.
  The ladder pushes a block one tile if there is room behind it. Your bare hands don't.
  A turn is stopped by anything the ladder would sweep over. It never pushes.
  Lying down it is a bridge: both ends must be on land and nothing of it on a fence.

  Water     A block pushed into it sinks and is ground from then on.
  Long ones Blocks two or three tiles long never turn. They only sink when all of them is over water.
  Plates    A gate is open while every plate of its color is weighed down: by you, a block or a ladder lying on it.
            A gate can't close on something, so whatever is in it keeps it open.
  Ice       You slide until there is ground or the ladder hits something, and that is one step. Blocks slide too.
            A ladder lying on ice is safe to walk on.
  Ladders   With more than one, lay one down and carry another across it. They can't lie on top of each other.
            The one Space would pick up is lit.
  Saw       Yellow and black stripes. Put a ladder down across it and it is cut in two right there.
            Carrying it over, or laying it alongside, does nothing.
  Welder    The gray bar with a light in it. When two ladders lie in line with their ends meeting on it, they become one.
  Two men   Sometimes there is a second worker in orange. Tab swaps between the two and is not a step.
            Stand at the ladder he holds, or right next to it, and Space takes it out of his hands.
            With empty hands he ducks when a ladder passes over him. Two ladders in hand don't get past each other.

KEYS
  W A S D or arrows    walk; the ladder keeps its direction
  Q / E                turn a quarter circle left / right
  Mouse wheel, or
  Shift + W A S D      stand still and slide the ladder through your hands
  Space                put the ladder down / pick it up from where you are or right next to it
  Tab                  be the other worker, when there are two
  Z or Backspace       undo, as far back as you like (also undoes a restart)
  R                    start the job again
  T                    turn marks on / off: dots where a turn would sweep, red crosses for what is in the way
  Esc                  all jobs, sound, full screen (also F11)

  Progress is kept in long-ladder.sav next to the exe. So is what every job took until it worked for the first time: all steps
  (also the ones you undid or lost to a restart; pressing undo is free), restarts and time. The list of jobs shows it, with how
  many times the shortest solution that is. Nothing is counted after the first time, and nothing leaves your PC.

  The row One to ten was meant to go from 1 to 10 out of 10 in difficulty. For the first player 4, 6 and 8 were the hardest.
  The row By hand has two jobs whose ideas were thought up instead of searched for. They were meant to be hard and turned out easy.
  DIFFICULTY.md gives their solutions away.
  The last row, Discoveries, has seven jobs that each show one thing which follows from the rules and which no job before needed.
  They aren't meant to be hard. DISCOVERIES.md explains them and gives their solutions away.

PROTOTYPE 1 (on the title and in the list of jobs)
  20 rooms with rules of their own; the jobs don't know about them. The goal is a man on each blue ring, or a ladder on the blue outline.
  Five sets that get harder from left to right and from top to bottom. Each has its own walls and its own two warehouse workers:
    1  Lend a hand     5 rooms   truck tires       orange and purple
    2  Going up        3 rooms   rubber mats       blue and yellow
    3  Locked in       4 rooms   cable drums       teal and orange
    4  Cut and weld    4 rooms   plastic wrap      navy and pink
    5  Overtime        4 rooms   concrete blocks   red and green
  The number next to a room is how many steps it takes. Doing a room opens the next one; being shown how
  doesn't. The button at the top of the list opens all of them, or locks all but the first again. Ladders are mint, magenta, violet,
  lime and blue, one color for each set. The table is PROTO in src\rooms.h.

THE TEST ROOMS (on the title and in the list of jobs)
  The same rules: two rooms to play around in and 19 more with a goal. Those were made for low walls, and nearly all of them need the
  ladder swung out over them.

RULES AND KEYS OF BOTH
  Each of the 39 rooms with a goal was found by a search and has one way only: every ladder laid down and every lever
  moved on that way has to be exactly there, and each needs certain tricks. A trick gets its name when you first do it; the list keeps them.
  Two men who can do exactly the same, and blocks that are 0.5, 1.0 and 1.5 high.
    W A S D          go where you press, up, left, down, right on the screen; hold to keep walking
                     with a ladder in hand: along it he walks, forward or back; across it he swings the end in front of him that way
                     The button in the list of rooms changes this to tank keys: W / S forward and back, A / D a quarter turn
    Space            pick the ladder up from inside it / put it down. The one he would take has a thin glowing line along its silhouette
                     Up to six keys pressed ahead are remembered
    Left / Right     turn on the spot, with or without a ladder
    Up / Down        the ladder in his hands: hip (0.5), shoulder (1.0), above the head (1.5)
                     with empty hands in front of a lever: move its lifts up or down by 0.5
                     with empty hands anywhere else: pick up the ladder where he stands, at whatever height it is
    Q / E            turn the camera a quarter round the room; W A S D then mean the new ways on the screen
    Tab              be the other man
    Z, R, Esc        undo, start again, the list of rooms
    H                watch the room being solved; any key stops it
    V                look straight down / from the side
  The rooms are in a warehouse. Things are as high as they look, and height is only how many are stacked: one is 0.5, two 1.0, three 1.5.
  Pallets are for standing on. What nobody can stand on is black or gray and never has a flat top: truck tires, rubber mats, cable drums,
  plastic wrap or hollow concrete blocks. The ladder swings over them and can lie on them. A gap is a hole in the floor. Around the
  floor is a drop, and the ladder can hang out over it. High racks stop it at any height, and so do the
  steel beams that stand in for them in the row nearest to the camera and right in front of a lever, where a rack would hide too much. While you hold a
  ladder, everything too high for it has a red edge. Lifts are gray with black and red stripes and open one more X for each step. Their
  lever has a red ball on a gray console, and the display shows how high the lifts are, 0 to 3. Consoles are 1.0 high; one with a beam
  right next to it stops the ladder at any height. One lamp lights the room, and what stands in the dark round it is only decoration. Men, ladders and goals behind something shine through it.
  The ladder passes over every block that isn't higher than itself. Put down, it comes to rest on the highest block under it.
  At 0.5 above his feet he is stuck inside it until somebody lifts it. At 1.0 he ducks and walks out, at 1.5 he just walks out.
  A step goes 0.5 up or down at most. A man can step onto any ladder within that, also one the other
  man just holds in his hands, and is lifted and carried along with it. Only both at once, each on the other's ladder, doesn't work.
  A ladder in hand can't be let down onto the other man, and at hip height he is in its way.
  Ladders pass over and under each other at different heights, never through each other. None can rest on another.
  A lever block takes along whatever is on it: a man, a ladder, a man with a ladder. Going down, it leaves behind what rests on something else.
  A ladder that comes to rest on a saw is cut there, also when a lever brings it. Two whose ends meet on a welder become one, five tiles
  and more. The saw or welder has to be at the height of the ladder. Nobody can stand over a hole, but a ladder reaches across it.

BUILDING
  build.bat needs the Visual Studio Build Tools (or g++) and nothing else. With the Vulkan SDK installed it recompiles the shaders,
  otherwise it uses the ones in src\spv. Every build runs long-ladder.exe --selftest, which solves all 121 jobs, proves that
  each one can't be done without the trick it is about, and plays every solution through the real keys.

  Small files that make build.bat do more (each is deleted after use):
    gen.req      "60 4": search 60 seconds for new boards of kind 4 (the list is in src\gen.cpp), result in obj\gen.txt.
                 "90 -1 13": 90 seconds of kind 13 of src\deep.h, which looks for boards that make a player walk in circles
                 "-2 0": solve the boards written in obj\draft.txt (map; things; goal x y direction length), "-2 1" also shows
                 every stage of the solution. With "* 2" after the goal it tries two crates in every place
                 "-3 0": which jobs need which discovery of src\truth.h. "-3 24 6 18": experiment 24 seconds each with 6 and 18
                 "-4 4 0": the finished jobs under a try-out rule that is not in the game (end of DISCOVERIES.md)
                 "-5 0": check the rules of the test rooms and take apart the rooms in obj\rooms.txt (map;things and goal), "-5 1" step by step
                 "-5 60 r": change each room in obj\rooms.txt bit by bit for 60 seconds and keep what needs more tricks
                 "-5 60k40 5 f14": 60 seconds each for new rooms of kind 5 and for rooms around trick 14 (src\hunt.h, src\room.h)
                 "-5 q": check every finished room: shortest way, every ladder laid down and lever moved forced, every trick needed
                 "-5 o": turn and mirror every finished room so that its lever and its high racks hide the least, into src\roomlist.inc
                 "-5 l": list every room: free floor, what is done on the way and by whom, what it can't do without
                 "-5 W 75 3 4": more floor for rooms 3 and 4, 75 seconds each, without changing the solution (src\spice.h)
                 "-5 S 60 m5 8": make room 8 more interesting, with no more than five things to do. "-5 N 60 5": rooms that need observation 5
                 "-5 T": clean up the rooms in obj\pick.txt (number and a line of the lists above) and put them into src\roomlist.inc; then "-5 o" and "-5 q"
                 "-5 w": cut down the outer walls of the rooms in obj\rooms.txt (map;things:needs:keys:name) as far as the puzzle stays the same
    shots.req    also render a tour of the game into shots\ ("--rooms" in it: only the test rooms, "--concepts": only the looks of the warehouse)

FILES
  src\sim.h      the rules and the solver, shared by the game, the tests and the search
  src\hard.h     how hard a job is to see through: a stand-in player tries what looks right first, and its detours are counted.
                 The hard jobs are ordered by this, not by steps. gen.req "0" writes the rating of every job to obj\gen.txt.
                 A player rated ten jobs and it was wrong about them, so don't trust it.
  src\player.h   the next try: a stand-in that walks the board, all its steps divided by the fewest possible. Used by src\deep.h
  src\truth.h    the discoveries, each as a question about one step, and the proof that a job can't be done without it
  src\lab.h      the experiments: random rooms, explored completely, kept when a discovery can't be avoided there
  src\levels.h   the 121 jobs as text; add new ones at the end, since progress is kept by their place in the list.
                 CH below them says which jobs make up a chapter and in what order they are played
  src\room.h     the rules of the test rooms, their proofs and checks; src\rooms.h the rooms, src\hunt.h the search for them,
                 src\spice.h and src\tidy.h the second search, for more floor and better solutions,
                 src\roomview.h how they look and play, src\roomtour.h their self-test and pictures, src\themes.h the five looks
  src\game.h draw.h screens.h ui.h audio.h render.h    the game
  src\models.h   every model, built in code at start-up with the shapes in src\mold.h
  assets\        the typefaces, Warroom and Tactician
  DISCOVERIES.md the journal of discoveries: used, rejected and why, and what the older jobs show
  DIFFICULTY.md  research: what people find hard in puzzles, with sources, a checklist for new jobs and what src\hard.h misses

  The look (models, materials, light, sand, sky, panels) is taken from OPERAND, in ..\operand.
