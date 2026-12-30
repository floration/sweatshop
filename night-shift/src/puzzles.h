// puzzles.h - every puzzle as text. The first line is its name and never changes: saves go by it. Then
//   night   on which night the call comes in            who, ask, done   the caller, what they say, what they say afterwards
//   rules   ice, beams | pairs, sight | areas           needs            what the solver proves it can't be done without (see ware_sim.h)
//   oh      the one idea in it, in a sentence. Never shown; a puzzle for which nobody can write it gets cut
//   map     the board, always last                      beam             after the map: door, tile its lamp sits in, direction
// Calls of one job come in the order they have here.
#pragma once
static const char* const NIGHTLINE[6] = { "Your first one. The phone does most of the talking.", "It froze over the river.", "The new gas meters came. Nobody explained them.", "The loading doors have light beams now.", "Everybody's trouble is starting to touch everybody else's.", "The last night of the week." };
static const char* const NIGHTEND[6] = {
    "The bread van leaves the bakery. The yard is clear, the street doesn't smell, and the shop on the corner picks up when the driver calls ahead. Six people ate warm rolls this morning and never heard of you.",
    "The fish came in frozen and stays frozen. The van that brings it takes the street the gas company dug up yesterday. It's flat again. The driver doesn't notice, which is the point.",
    "The printers call the paper, the paper calls the van, and the van waits at a door that opens. Page four says it was a quiet night.",
    "A milk truck, a doctor on her way home and a man with a tuba, all on roads you kept open. The man with the tuba waves at a window that has its light on.",
    "Somebody on Harbor Street counted the lit windows and told the paper there were more than last week. The paper called to ask you why. You said you only pick up the phone.",
    "The van goes round one last time and there's no dark street left on the way. You reach for your coat. Then the phone rings, and it's a number you don't have a pin for.\nBrandt Elevators: \"Car 2 has stopped on a floor the building doesn't have. There's somebody in it. They say the view is lovely.\"" };

static const char* const PUZZLES[] = {
// ---------------------------------------------------------------- night 1
R"(warehouse/plain/01
night 1
who Otto, night porter
ask Two crates, two marked spots, and one of them is already where it belongs. So I thought it'd be quick.
done Had to move the good one. Of course I did. Good night.
oh The crate that is already in the right place is standing in yours.
needs off
map
#######
#..o..#
#.#$#.#
#..*@.#
#.....#
#######)",
R"(gas/pairs/01
night 1
who Mrs. Abel, Mill Lane
ask I smell gas. The old pipes break at the joints, so leaks come in twos, side by side, and one pair never touches another. The dials count what's right around them.
done I can smell my soup again. Thank you, dear.
oh Half a pair tells you where the other half is, and that nothing else is near.
rules pairs
map
..4..
.....
...1.
.....
.1...)",
R"(cable/lines/01
night 1
who Dora, line crew
ask Three calls to put through on this block. Same shape to same shape, one cable per post, and they can't cross.
done All three are talking. One of them is only breathing, but that's her business.
oh The two that stand close together have to go the long way round.
map
a + + + +
.........
c b + + +
.........
+ + c + +
.........
a b + + +
.........
+ + + + +)",
R"(warehouse/plain/02
night 1
who Otto, night porter
ask Me again. Next hall. Somebody left these right by the wall where I can't get behind them.
done If anybody asks, they were always there.
oh Push it past the place it should go, then bring it back from the other side.
needs away
map
#######
#.@$..#
#.....#
###$.o#
#.....#
#######)",
R"(cable/lines/02
night 1
who Dora, line crew
ask A truck took out a post here, so there's a hole you can't use. They want it all working before the shops open.
done Lights are up. I'm sending the truck driver the bill.
oh Two ends that are neighbors can't be joined first, they decide everything else.
map
+ + + + +
.........
+ + + + +
.........
+ + _ a +
.........
+ a c b +
.........
+ + + b c)",
R"(warehouse/plain/03
night 1
who Lena, dispatch
ask Three pallets for the early truck. The driver says one's already in its spot and he won't have it touched. He's asleep, though.
done He'll never know. The truck's rolling.
oh The third one can only pass if the first two aren't finished yet.
needs off away
map
########
#.....o#
#....*.#
#....$##
#.##$.o#
#.@....#
########)",
// ---------------------------------------------------------------- night 2
R"(warehouse/ice/01
night 2
who Signe, cold store
ask The freezer burst and the whole floor's a rink. Give something a push and it goes till it hits something. That includes you.
done Both by the hatch. I'm going to go and stand next to an oven.
oh The first crate is the wall the second one needs.
rules ice
needs cratestop
map
########
#.$,,OO#
#..#####
#.$#####
#.@#####
########)",
R"(gas/pairs/02
night 2
who Mr. Fenn, Potter's Row
ask My wife says there's one leak and it's under the neighbors. She says that about most things. Old pipes here too, leaks in twos.
done So it was more than one, and it was us as well. I won't bring it up.
oh A dial in the corner needs its whole neighborhood, and that leaves no room for the next one.
rules pairs
map
...1#
.....
#....
3.2..
.....)",
R"(warehouse/ice/02
night 2
who Signe, cold store
ask Second room. I went in to get a crate and slid right past it, out the other end. Twice.
done You used a crate to stop yourself? I've been using the wall and my knees.
oh A crate that isn't going anywhere can still stop you.
rules ice
needs brake walkice
map
########
###,.o.#
#,,%,#.#
#,#,,#.#
#,#,%&##
#..,,,,#
########)",
R"(cable/lines/03
night 2
who Dora, line crew
ask Four lines, one big square, and the ice has eaten two posts. My feeling is the outside is the way to go.
done Four for four. My feelings are usually worse than that.
oh Only one cable gets the outside, and the others live in what it leaves.
map
+ + + + + + c
.............
+ + + d b + +
.............
+ + b _ + + +
.............
+ + + + + a +
.............
+ + + + d _ +
.............
+ + + + + a c)",
R"(warehouse/ice/03
night 2
who Piet, fish market
ask Fish goes on the marks, but where I end up when I push is half the trouble. I push and I'm gone as well.
done Fish is up. I've stopped calling it falling. I'm calling it transport.
oh Pushing is also how you travel: you slide along behind the crate.
rules ice
needs follow walkice
map
########
#..o#..#
###....#
#.$,####
#..&,%,#
#o..,,,#
########)",
R"(gas/pairs/03
night 2
who Ferry office
ask The whole quay smells. Five dials and every one of them says something. The ferry sails at six with or without a street.
done She's sailing. The street's staying.
oh Two high numbers next to each other have to share a pair.
rules pairs
map
......
....2.
.3....
..4...
..2...
......)",
// ---------------------------------------------------------------- night 3
R"(warehouse/ice/04
night 3
who Signe, cold store
ask Third room. There's a crate in the way of everything, including itself.
done I watched that through the hatch. I'd pay to see it again.
oh Use one crate as your brake, then ride behind the other.
rules ice
needs brake follow walkice
map
########
##.##,,#
#o..#%,#
#..$,,,#
#...,,,#
##.#&#O#
########)",
R"(gas/sight/01
night 3
who Ruth, meter office
ask New meters. They don't sniff around them, they look: straight up, down, left and right, as far as the street goes. A house blocks the view.
done It works! Don't tell them I wasn't sure.
oh A leak right next to the meter doesn't count if it isn't straight ahead.
rules sight
map
...3#
1....
...3#
...4.
.1...)",
R"(cable/areas/01
night 3
who Dora, line crew
ask The city wants districts. The cable's the border, and every piece needs one exchange with exactly as many houses as it has lamps on its roof.
done Three districts. They're already arguing about whose tree that is.
oh The cable isn't there to connect two things, it's there to separate all the others.
rules areas
map
+ + + +
.2.h.h.
a + + +
.h.3.h.
+ + + +
.h.1.h.
+ + + a)",
R"(warehouse/ice/05
night 3
who Piet, fish market
ask The big order. Two crates, no floor to speak of, and whoever put up these walls has never carried a fish.
done That's the order! Now I just have to get back out.
oh The two crates take turns: each one stops the other, and you.
rules ice
needs cratestop brake follow walkice
map
########
#o##,,,#
#,,,,#,#
#,,&##,#
#,%,%,##
##,,,..#
########)",
R"(cable/areas/02
night 3
who Mayor's office
ask The mayor drew these borders on a napkin and the napkin's in the wash. It has to come out fair this time. Each piece one exchange.
done The mayor says it's just like the napkin. It isn't.
oh The exchange with one lamp needs only one house, and that pins the border right beside it.
rules areas
map
+ + + + +
.h.h...4.
+ + + + a
.3.h...h.
+ + + + +
.1.h.h.h.
+ + + + +
.h.h.h.2.
+ a + + +)",
R"(warehouse/door/01
night 3
who Lena, dispatch
ask They put a light beam across the loading door. As long as the beam gets through, the door stays shut. It's for our safety.
done So all it wanted was something in the way. Same as my brother.
oh A crate is also a thing that stands in the light.
rules beams
needs crateblock
map
########
#.oA...#
#@##...#
#.$.$..#
#......#
########
beam A 7 4 left)",
// ---------------------------------------------------------------- night 4
R"(warehouse/door/02
night 4
who Lena, dispatch
ask One crate, one door, one beam, and I can't spare the crate to block it with. The manual says nobody may stand in the light.
done You stood in the light. I didn't see anything.
oh You are a thing that stands in the light too.
rules beams
needs bodyblock
map
########
#..A.#o#
#..#$..#
#..#...#
#..@...#
#.....##
########
beam A 2 0 down)",
R"(gas/sight/02
night 4
who Ruth, meter office
ask Tailor's Yard. The man at number six swears the pipe in front of his door is fine. He also swears he's thirty-nine.
done Leaking from both ends, that street. And he's fifty.
oh The meter that says one is worth more than the one that says five.
rules sight
map
#1...4
.##...
1.....
...2..
.3..1.
5.....)",
R"(warehouse/door/03
night 4
who Bo, forklift
ask Forklift's broken. Door's shut unless somebody's in the light, but if I'm in the light I'm not at the door, am I.
done Left it in the doorway! It can't shut on a crate. That's going in the manual.
oh A door with a crate in it can't close, so the crate can wait there while you walk.
rules beams
needs wedge bodyblock
map
########
#....@.#
#..$.#.#
#....#.#
#.##...#
#..A.o.#
########
beam A 5 6 up)",
R"(cable/areas/03
night 4
who School board
ask Every child on the same line as its teacher, please. The parents have opinions, and most of them called tonight.
done Everyone's cross about the same amount. That's as good as it gets.
oh Land that nobody lives on can be left out altogether.
rules areas
map
+ + + + a +
.h.h.h.h.h.
+ + + + + +
.........2.
+ + + + + +
.h.1.3.....
a + + + + +
.h.h.h.4.h.
+ + + + + +)",
R"(warehouse/door/04
night 4
who Lena, dispatch
ask One of these is right where it should be. I've learned what that means by now.
done You moved it. I knew it. Coffee's on me, whoever you are.
oh One crate holds the light, the other holds the door, and then they swap.
rules beams
needs crateblock wedge
map
########
#...#@.#
#.o$A..#
#..$#..#
#.o.#..#
##.....#
########
beam A 4 3 left)",
R"(gas/sight/03
night 4
who Brewery, back gate
ask Something's fizzing and for once it isn't us. The new meters are on both sides of the wall and they don't agree.
done They did agree. They just weren't looking at the same thing. Cheers.
oh Two meters in one row split their numbers at the wall between them.
rules sight
map
..61...
3#.#...
......2
5...3..
...3.2.
.#.#2..)",
// ---------------------------------------------------------------- night 5
R"(warehouse/door/05
night 5
who Bo, forklift
ask Two doors, two beams now. I asked who thought of that and they said it was me.
done I'd like to take back my suggestion.
oh The crate that opens the second door has to come through the first.
rules beams
needs crateblock wedge
map
#########
#..B.Ao.#
#o.###..#
#.$..@..#
#..$..#.#
#.....###
#.....#.#
#########
beam A 3 2 left
beam B 0 5 right)",
R"(gas/both/01
night 5
who Ruth, meter office
ask New meters on the old pipes. So they look in straight lines, and what they see comes in twos. I've sat down.
done I followed about half of that. The half that isn't leaking anymore.
oh A meter sees both halves of a pair only if the pair points at it.
rules pairs sight
map
#.2..#
.3....
......
.#....
..1...)",
R"(cable/both/01
night 5
who Dora, line crew
ask Two cables this time, and they're both borders. I drew it four times and ran out of pencil.
done I'm framing this one.
oh One cable starts a border and the other one finishes it.
rules areas
map
+ + a b +
.h.h.h.h.
a + + + +
.2.4.h.3.
+ + + + +
.h.h.h.h.
+ b + + +)",
R"(warehouse/both/01
night 5
who Signe, cold store
ask They've put one of those beams in the freezer. The door only opens while something's in the light, and nothing in here stays anywhere.
done It opened its own door! While it was still going!
oh A crate that slides through the light opens the door for itself.
rules ice beams
needs cratestop crateblock moving
map
########
#..&####
#.$#####
#.$,AO,#
########
beam A 3 2 down)",
R"(cable/both/02
night 5
who Telephone exchange
ask Two of the girls went home and the other two hate each other. Could everybody just have a street of their own?
done Quiet as a church. Better, there's a wedding tomorrow.
oh A cable between two near posts still goes the long way round, because the long way is the fence.
rules areas
map
_ + + a b +
.h...h...h.
a + + + + +
.2.h.....3.
+ + + b + +
.h.4...h.h.
+ + + + + +
.h.h.1...h.
+ + + + + +)",
R"(warehouse/both/02
night 5
who Piet, fish market
ask Door's open now because there's a crate in the light. It's the crate I need. You see where this is going.
done I don't know what I just saw but the fish is where it goes.
oh You can only leave through a door that you're about to shut behind you.
rules ice beams
needs cratestop brake follow crateblock moving walkice
map
#########
#@OA%,..#
####..%.#
#####.,,#
#########
beam A 4 0 down)",
// ---------------------------------------------------------------- night 6
R"(warehouse/both/03
night 6
who Signe, cold store
ask The mark's behind the door. If the door's open I slide straight through and out of reach. If it's shut, well, it's shut.
done You wanted it shut. Nobody ever wants it shut!
oh A shut door is a wall, and a wall is what you've been missing.
rules ice beams
needs follow doorstop crateblock walkice
map
########
#..#####
##...###
#..%,###
##,$&Ao#
##...###
########
beam A 1 2 right)",
R"(gas/both/02
night 6
who Hospital, boiler room
ask Please hurry a little, there are people sleeping upstairs. New meters, old pipes. One of the meters says six.
done Nobody woke up. That's the nicest thing I can tell you.
oh Six in sight and never three in a row, because pairs keep apart.
rules pairs sight
map
...4..
.....1
....#.
......
.62..#
...#..)",
R"(cable/both/03
night 6
who Dora, line crew
ask Last one of the week and it's the old town. Nobody's ever got it right. I've got a flask and a folding chair.
done I folded the chair up again. Look at that. Look at all those windows.
oh The straight cable at the top decides everything for the two crooked ones below it.
rules areas
map
+ + + + +
.h...2.h.
c + + + c
...h.h.h.
b + + + +
.h.h.3.h.
+ + + + +
.h.1.h.4.
a + a b +)",
R"(warehouse/both/04
night 6
who Bo, forklift
ask Ice, a door, a beam and three crates. I'm calling from outside. I'm not going in there.
done I went in there. It's beautiful. I can't feel my hands.
oh Everything you've learned gets in the way of one crate.
rules ice beams
needs cratestop brake doorstop crateblock bodyblock moving walkice
map
#########
#,#,,,,,#
#,%o,####
#.##...##
#.###,$,#
#.,OA,$&#
#,,,#,.##
#########
beam A 5 2 down)",
R"(gas/both/03
night 6
who Gasworks, night shift
ask This is the gasworks. Yes. We know how it sounds.
done We'd appreciate it if this stayed between us.
oh The empty lines tell you more than the full ones.
rules pairs sight
map
..#.#..
.2.3...
....33.
...#...
....5..
......5
......#)",
R"(warehouse/both/05
night 6
who Otto, night porter
ask It's Otto. From the first night. They've put me in the freezer now. I said I know somebody.
done Told them so. Get some sleep, whoever you are.
oh Hold the door for the crate, then let the crate hold the door for you.
rules ice beams
needs cratestop brake follow wedge doorstop bodyblock walkice
map
#########
##,,,o..#
#O%#,,,,#
#.,A,%,&#
#.##,,###
#,,,,####
#########
beam A 1 1 down)",
};
