// levels.h - 80 boards, 8 a chapter. The outer ring is part of the text; a gap in it is a door, a : is a shutter.
// c clingy one (C on a goal, q on your place)  _ button  w bed  Z the spare on a goal  z the spare on your place
// P you  S the spare you  E your place  o crate  b barrel  x goal  * crate on a goal  > < turntables  m mirror  # wall  Q you on a goal  e crate on your place
// par is the fewest moves possible. The self test solves every board again and fails if a number here is wrong.
#pragma once
struct LevelDef { const char* name; int par; const char* map; const char* tip; };
static const int NLEVELS = 80, LASTMAIN = 47;   // LASTMAIN: solving this one ends the game
static const LevelDef LEVELS[NLEVELS] = {
    // Turquoise Coast: crates, and what happens to a stuck one
    { "Hello, me", 5, "######/#....#/#Po.x#/#....#/#...E#/######", "You are the little box. The board you are standing on is on your own head. Get the crate onto the yellow square, then stand on your own face." },
    { "Open wide", 5, "######/#....#/#.Po##/#..#.#/#E..x./######", "A crate that can't move goes into you, if you have a door on that side. Your inside is this board, so watch where it turns up." },
    { "Side door", 11, "######/#....#/#...E./#oP.x#/.....#/##.###", "A door in the wall of the board is a door in your side. They are the same door." },
    { "Around the inside", 11, "###.##/#.xE.#/#....#/..P..#/#.o..#/#.####", "" },
    { "Two bites", 13, "##.###/...###/#Eo.P#/#o...#/#..xx./######", "" },
    { "Indigestion", 15, "####.#/#...x#/#eP###/..#..#/#....#/##.###", "" },
    { "Self service", 19, "##.###/#....#/.xP..#/#o..x#/#Eo..#/#.####", "" },
    { "Inner tide", 30, "####.#/#oo..#/#Q.Ex#/#.#.../#.#..#/######", "" },
    // Graffiti District: more crates than room
    { "Tagged", 21, "#######/#..E.##/#.###.#/#.ooP.#/.x....#/#...#x./#######", "" },
    { "Back alley", 23, "#######/#.x...#/#.....#/#....../#e.oPx#/......#/####.##", "" },
    { "Fire escape", 28, "#######/#.#.P.#/#ex...#/......./#....x#/#.#o..#/####.##", "" },
    { "Three deep", 29, "##.####/#E.oo##/....oP#/#.....#/#.#..x#/###x.x./#######", "" },
    { "Chain link", 32, "####.##/......#/#o...../#xx..o#/#oP...#/#E##.x#/#######", "" },
    { "Loading dock", 37, "#######/#E#x#x#/#o.P#../#o...x#/......#/#..o..#/##.####", "" },
    { "Whole block", 62, "###.###/#Ex..o#/#.x.#o./#.o#..#/....P.#/#..x..#/#######", "" },
    { "Four-course meal", 75, "###.###/##....#/#x...o#/#.x#.##/.P#..x#/#Eo..o#/##.####", "" },
    // Harbor Town: barrels
    { "Roll out", 6, "#######/#.....#/#Pb..x#/#.....#/#.....#/#...E.#/#######", "Barrels keep going until something stops them." },
    { "Off the pier", 14, "#####.#/#....../#.....#/#.....#/#..#.b#/.E#x.P#/###.###", "A rolling barrel can roll out of the board, and it can roll into you." },
    { "Low tide", 16, "##.####/#.x..../#.#...#/#...#E#/#.....#/#Pb.#.#/#######", "" },
    { "Dead reckoning", 21, "#####.#/......./#..#P.#/##.b..#/#E...x#/#.....#/####.##", "" },
    { "Bilge", 25, "#####.#/#.b#..#/#.P#..#/#...#../#E..#.#/....x.#/####.##", "" },
    { "Message in a barrel", 27, "###.###/#...#.#/###..x#/##EP.b#/#...#.#/......./###.###", "" },
    { "Twin screws", 37, "#######/#.#...#/.....b./#.E.#.#/##x.#.#/#.x#bP#/#######", "" },
    { "Harbor master", 55, "#####.#/#.....#/#.bxx.#/#.....#/.P..x.#/#Eob#.#/#####.#", "" },
    // Music Planet: turntables
    { "Right way up", 8, "#####/#####/#P>E#/#####/#####", "Records turn you a quarter. To finish, you have to match your own face." },
    { "B-side", 18, "####.##/#....##/#...>o#/#....P#/#x.<..#/.E....#/####.##", "Push a crate off the board and it comes out of you, on whichever side that door is facing now." },
    { "Skipping", 20, "####.##/#..P.../...>.o#/#....##/#.#...#/##xE>##/#######", "" },
    { "Long player", 20, "#######/#x..E.#/#.....#/#...Po#/#.>..../#....<#/####.##", "" },
    { "Crossfade", 25, "##.####/#.E#.##/#...Qo#/...##../#<.#..#/#.<...#/###.###", "" },
    { "Spin doctor", 26, "####.##/##o...#/#....E#/##P...#/#....>./#.x#..#/#######", "" },
    { "Double album", 33, "#######/....>../#x.x..#/#>xo..#/##..o.#/#Pe##.#/#######", "" },
    { "Encore", 59, "#######/#.#.o.#/#o##<.#/..xx#o./###..Q#/##.<.E#/###.###", "" },
    // Snow Resort: mirrors
    { "Other hand", 4, "#####/#####/#PmE#/#####/#####", "Ice mirrors swap your left and right sides. Doors and all." },
    { "Reflection", 17, "##.####/##E.xm./#.....#/#..Po##/#...#.#/#.....#/#######", "" },
    { "Black ice", 19, "#######/#...#.#/#..#..#/#.EP#.#/###mom#/..x...#/##.####", "" },
    { "Cold shoulder", 25, "##.####/##E...#/..m.x##/#.###P#/#.#..o#/#..m.../#######", "" },
    { "Snow angel", 26, "#######/#..x..#/#....##/#o.#..#/..Pm.../#.mE..#/#######", "" },
    { "Ski lift", 33, "##.####/#o..mE#/#Q..o##/#x....#/#....m./#.....#/#######", "" },
    { "Whiteout", 45, "#####.#/.oo.P.#/##Exm.#/#.x...#/#....../##m#..#/####.##", "" },
    { "Ambidextrous", 57, "#######/.omox##/#.#...#/###m..#/#..oxE./#.#Px##/#.#####", "" },
    // Cosmic Station: all of it at once
    { "Airlock", 31, "##.####/#Pb...#/##..xx#/#<..o.#/......./#..mE##/####.##", "" },
    { "Escape velocity", 36, "##.####/#...>P#/##.b.>#/#Eo#.x#/#.##x.#/#.##.../####.##", "" },
    { "Three-body problem", 51, "#######/#.x..##/#x#m..#/#bPE.>./#.....#/.<.o..#/####.##", "" },
    { "Event horizon", 52, "#######/##....#/#xo<P.#/#ex##.#/#.b#.<./#m.#x.#/#####.#", "" },
    { "Closed universe", 52, "####.##/#.x<o##/#.>.P.#/#.#mb.#/###.#x#/#E....#/#######", "" },
    { "Strange loop", 60, "#######/#mE#..#/#.x.#x#/#...Pb#/#.>..<./#.##o##/#.#####", "" },
    { "Fixed point", 66, "#######/#Em..##/.bP..##/#.#.xx#/#o##>.#/#..#..#/#######", "" },
    { "The set of all me", 75, "#####.#/..#x.E#/#b.#.x./#.>.#.#/#..#..#/##mbQo#/####.##", "" },
    // Casino Strip: a second you. Opens after the first chapter
    { "Body double", 6, "#######/#.P.S##/#.....#/#######/.....E#/#.....#/#######", "That is a spare you, asleep. It has your doors and your board. Push it against the wall and keep walking." },
    { "Double or nothing", 7, "#######/#P.oS##/#.....#/#######/...x.##/#...E.#/#######", "Crates go into it too. Nothing ever comes out of it: things only come out of you." },
    { "Out of body", 14, "#######/#.PxE../#...###/#.oS..#/#.....#/#.....#/###.###", "" },
    { "Beside myself", 21, "###.###/#..E.##/#.#.#.#/......#/#o...##/#.xPS##/####.##", "" },
    { "Split hand", 27, "#######/##..#.#/#..#.E./#.P.x.#/#oS..##/...#..#/##.####", "" },
    { "Second opinion", 35, "#######/#..##S#/##...../#oP...#/...#xx#/#...e.#/##.####", "" },
    { "Side bet", 51, "###.###/.P.S..#/##..Eo./#....##/##....#/#x...x#/#######", "" },
    { "The house always wins", 77, "#######/.PS.#.#/##o.o../#....##/##.E..#/###.xx#/#######", "" },
    // Zombie Estate: the clingy ones. Opens after the first chapter
    { "Hold my hand", 4, "#######/#.....#/#.....#/#cP.x.#/#....E#/#.....#/#######", "This one doesn't want to be alone. Walk straight away from it and it comes along. Turn a corner and it loses you." },
    { "Conga line", 4, "########/#......#/#......#/#ccPxx.#/#.....E#/#......#/#......#/########", "They hold on to each other, too." },
    { "Separation anxiety", 25, "#######/...x#.#/#.....#/##.#.../#E.#Pc#/#...#.#/#######", "" },
    { "Shake it off", 31, "###.###/#.....#/#..#..#/..P.###/#..#.../#..cxE#/#######", "" },
    { "Dance partner", 34, "#######/###...#/##.xc.#/#.#E#.#/...#P>./#.....#/#######", "" },
    { "Third wheel", 39, "####.##/......#/###...#/#.Exx.#/#.c#.b./#P#...#/####.##", "" },
    { "House guests", 65, "#######/#..#oc#/#.#.xc#/#..#Q../#.#.E.#/...x.##/####.##", "" },
    { "Never let go", 89, "#.#####/#.xxP.#/..E.#b#/#cx#..#/#x.#o##/#.#.o.#/#.#####", "" },
    // Lost Pyramid: buttons, and doors that are shutters. Opens after the first chapter
    { "Open sesame", 10, "####:###/#x...o##/#...._P#/##...E.#/##.....#/#......#/##.....#/########", "A shutter in your side is open while something holds down the button. The button is inside you." },
    { "Doorstop", 12, "###:###/#...xo#/#...._#/#..#.A#/#.#...#/#.....#/#####.#", "It is the button that counts, not what is on it. You will do." },
    { "Dead weight", 23, "####.##/#.x...#/#.....#/:.....#/#....P#/#E_.o.#/#######", "" },
    { "Tomb service", 29, "#######/#...#.:/:.#...#/#..P###/#E##..#/#_.xo.#/##.####", "" },
    { "In and out", 35, "#######/#.#...#/#.#P..#/#e..._#/:.#..>./#x#...#/#######", "" },
    { "Four walls", 52, "####.##/#Px_c.#/##..x.#/#.#_.o./#.#.e##/#.x.###/#:#####", "" },
    { "Grave robbers", 64, "#####:#/#.##Pc#/#.x#.e#/:..x#_#/#x...../#.#o..#/####.##", "" },
    { "Curse of the crate", 94, "###:###/#.bo._#/#P.#x../####.x#/#o...##/#...Ex#/####.##", "" },
    // Midnight Freeway: beds, and which one of you is awake. Opens after 5 boards of Casino Strip
    { "Sleep on it", 6, "#######/#P.w..#/#.....#/#######/#S...E#/#.....#/#######", "Lie down, and the other you wakes up. Whoever is awake is you, and things only come out of the one who is awake." },
    { "Night shift", 23, "#######/#...EP#/#w..w.#/###..##/#Sm.#../#..xo.#/####.##", "" },
    { "Wrong side of the bed", 27, "#######/#.o...#/#P.#..#/##...E./#S#..w#/#.x...#/#.#####", "" },
    { "Sleepwalker", 28, "#######/#..#Sc#/#..wP.#/#....##/##...x#/#..w#E./##.####", "" },
    { "Double shift", 33, "####.##/###E..#/#....o#/#Q#..##/#....##/#Sw.w##/####.##", "" },
    { "Insomnia", 51, "#######/..#.###/#oo.w##/###...#/#zPxxw./#..#.##/####.##", "" },
    { "Tag team", 74, "#######/#S#.#E#/#.....#/.c.#.x:/#..._w#/#.w..P#/#:#####", "" },
    { "Neither of us", 82, "#######/#...o##/##..wE#/#x..x##/#.#S.P:/.o_.#m#/#######", "" },
};
