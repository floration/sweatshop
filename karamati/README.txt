KARAMATI
Roll up everything. Win the election.
Push a sticky candy ball around and anything smaller than it sticks to it, so the ball grows. There are three ways to
play: STORY, fifteen hand-built levels with a goal size and a clock, ENDLESS, which never stops until you quit, and
DAILY, five minutes in a world that is the same for everyone on the same day.
Raw Win32 + Vulkan 1.3 in C++, no libraries. Everything you hear is synthesised, including nine styles of music and
a little "na na na" choir.

THE STORY
It's election week in Puddleby. Mayor Duck is up against Councillor Goose, who has promised a solid gold statue of
himself on the moon. Mayor Duck's plan is to have their intern Pip roll up the whole town as a campaign stunt. Each level
starts and ends with a little scene; Goose heckles you while you roll ("HONK! Is that ball for ants?").
Every third level there is a SPECIAL: a staged cutscene on its own little set, played once (they are remembered in
the save file):
  before level 1   A Very Important Bath    the Mayor has an idea in the bubble bath; Pip turns up with a ball
  after level 3    The Campaign Bus         Duck on the roof with a megaphone, Pip towed behind, Goose's banner plane
  after level 6    The Great Debate         Pip rolls up Goose's podium on live TV
  after level 9    Hot Tub Truce            towels on heads at the mountain spa, under the party lights
  after level 12   Launch Night             the GOOSE-1 rocket takes the gold statue to the moon
  after level 15   Election Night           fireworks, confetti, and the result
Levels open with a READY? ... ROLL!! card and end with a FINISH!! / TIME UP! slam, and comic words pop up while you
play: BONK! WHOMP! HOW RUDE! when you hit something, MAGNIFICENT! SPLENDID! DELICIOUS! for big bites, and
UNSTOPPABLE! when you're rolling fast. Mayor Duck is grand, pompous and never, ever doubts themself.

THE LEVELS (story mode; each one unlocks when you get a star on the one before)
 1 The Mayor's Desk          3 cm -> 30 cm    5 min   pencils, paper clips, mugs, staplers
 2 Petri Dish Party          0.2 -> 3 mm      6 min   germs, amoebas, tardigrades, colonies on jelly
 3 Picnic Panic              5 cm -> 80 cm    6 min   sandwiches, ants, picnic baskets, blankets
 4 Kitchen Catastrophe       4 cm -> 1.5 m    7 min   cutlery, pots, cookie jars, everything on the counters
 5 The Mega Market           10 cm -> 8 m    12 min   hundreds of foods on shelves, carts, shoppers, the car park
 6 Toy Box Tumble            5 cm -> 2 m      8 min   blocks, plushies, robots, toy shelves, a bunk bed
 7 Under the Sea             10 cm -> 30 m    9 min   fish, coral, kelp, a shipwreck, whales
 8 Nerd-a-palooza            10 cm -> 25 m   10 min   comics, figures, cosplayers, merch booths, giant mechs
 9 Barnyard Bonanza          20 cm -> 40 m    9 min   crops, hens, cows in pens, pigs in mud, the barn
10 Sunny Suburbia            30 cm -> 60 m   10 min   gnomes, dogs, mailboxes, cars, houses
11 Dino Museum After Dark    20 cm -> 50 m   10 min   fossils, skeletons, exhibits, plinths
12 Beach Bash                20 cm -> 100 m  10 min   sandcastles, umbrellas, huts, boats, the sea
13 Wonky Wonderland          1 m -> 300 m    12 min   food carts, mascots, rides, coasters, the castle
14 Big City Rush             2 m -> 800 m    13 min   pigeons, taxis, buses, buildings, towers
15 The Moon and Beyond       300 m -> 12,000 km 15 min  craters, rockets, moons, planets, and a gold Goose statue
Reach the goal for one star, 1.5x the goal for two and 2.5x for three. Once you hit the goal you can press enter to
finish early, or keep rolling for more stars.

THE GOOSE BALL
From level 2 on (and in endless and daily), Councillor Goose turns up pushing a gold-and-white ball of his own, rolling
things up just like you. The HUD shows its size, and an arrow on the screen edge points at it when it's out of view.
  smaller than you   roll right through it and it's yours, with a big growth bonus (and an outraged HONK)
  bigger than you    it comes after you; a ram knocks things off your ball and onto his. Then he waddles off to gloat
  about the same     you bonk off each other
He comes back half a minute after you roll him up, and he never gets much more than half again your size.

RESULTS TURNTABLE
At the end of a level (or a daily run) the camera circles your finished ball, with labels on the biggest things,
a golden one and a brand-new find as they swing into view.

DAILY
Today's world, built from today's date, so everyone who plays on the same day starts in the same place. Five minutes,
then your size goes on the record; the save keeps your best for the day.

ENDLESS
The original mode: an endless world that builds little places ahead of you at your size, from thumbtacks to galaxies.
It uses every thing from every level (about 3,900 kinds), so there is always something new to find.

KEYS
w / up           roll faster (hold it against something big to climb up it)
s / down         slow down (and turn tighter)
a d / left right steer                    space      zoom (a quick boost, recharges)
enter            choose / next line / finish a level once the goal is reached
esc              pause (q in the pause menu gives up or goes back to the title); skips a cutscene
m                music on/off             f11        fullscreen (alt+enter works too)
Gamepad: left stick to steer and roll (and move through menus), triggers for speed, A to zoom/confirm, Start to pause,
B to finish a level once the goal is reached, Back in the pause menu to give up.

HOW IT WORKS
- Anything whose biggest side is smaller than the ball's radius sticks. Bigger things bonk you, and a hard bonk
  knocks a few things off the ball again.
- The ball is sticky enough to climb: keep rolling into a table, a shelf or a car (up to about three ball
  widths tall) and it creeps up the side and out on top. Zooming into it still bonks.
- Things on shelves and tables stand on them; roll up the shelf and everything on it tumbles down.
- Animals and people run away once you are big enough to roll them up.
- Picking things up in quick succession climbs a musical scale in the current tune's key.
- Everything you roll up stays visible on the ball. Once something is tiny next to you, it melts into a lump of its
  own colour, so the ball is always a lumpy clump of everything you have eaten.
- Mayor Duck gives orders ("roll me up 12 PURPLE THINGS!") that pay out a growth spurt, and announces events: it
  rains apples, a parade marches past, magnet mode (now it only pulls small, nearby things for a few seconds),
  golden hour.
- The Thingopedia on the pause screen shows how much of each kind and each place you have found, plus your newest
  finds. It is saved in karamati.sav with your stars, your biggest balls and today's daily best. The save is
  written to a temp file and then swapped in, so a crash can't wipe it, and it is not in the repository: every
  copy starts fresh. Only endless and daily balls count toward "biggest endless ball".
- Music: nine styles of bouncy lounge-pop: "na-na pop" (the theme, with a handwritten verse and chorus that goes
  up a key each time round), bossa lounge, polka, disco, mambo, chip march, waltz, space lounge and swing. Each has
  its own drums, bass, comping, brass stabs and leads (whistle and glockenspiel, kazoo, vibraphone, brass, clarinet,
  steel drum, chip square, accordion, theremin) plus a three-part choir that sings "na na na", "ba da ba" or "aah"
  on the choruses. The story levels each write their own tune from a seed.

BUILD
build.bat            compiles karamati.exe (Visual C++ Build Tools, or g++), copies it to karamati_prebuilt.exe
                     If the Vulkan SDK's glslc is installed the shaders in shaders\ are recompiled into src\spv\,
                     otherwise the committed SPIR-V is used.
selftest             create an empty file called selftest.flag and run build.bat: the fresh exe renders every music
                     style, shoots each special, plays all 15 levels on autopilot (logging when each goal is reached), then an endless run,
                     all with the Vulkan validation layer on. Screenshots and a log go to test_results\, and the flag
                     is deleted.
karamati.exe --validate   runs with the validation layer (if installed), messages go to karamati.log

Source: src\main.cpp (window, input, loop, self-test), game.h (ball, world, spawning, camera, story, HUD and menus),
levels.h (the 15 levels, the 6 specials and their scripts), specials.h (the specials' stages), layouts.h (how each level is laid out), catalog.h (the first 106 things),
items.h (the thousands of generated things, plus shelves and tables), render.h (Vulkan), audio.h (sound effects),
audio_music.h (the music), mesh.h, font.h, base.h.
