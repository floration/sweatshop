// wagon_words.h - The Wagon Queen: everything that is said and everything that can happen on the way to Gravyland. Only tables.
//
// What happens is written as short words, one letter and a number: "h2 m-8 $-20" is two hours lost, 8 morale and 20 dollars less.
//   h hours   d miles   m morale   $ money   s snacks (lb)   p patience (oz)   u underwear (pairs)   t spare tires   g gas (gal)
//   w health of {N}   i {N} gets this illness (a number of WgIll)   ! the same question is asked again
// {N} is somebody on the back seat, {K} is somebody else. A label with a price in it ("$12") can only be chosen with that much money.
#pragma once

struct WgOut { int chance; const char *text, *does; };       // the chances of one option add up to 100
struct WgOpt { const char* label; std::vector<WgOut> out; };
struct WgEvent { char when; const char* text; std::vector<WgOpt> opts; };   // when: a always, f only when Dad is fast, d only in the desert. No label: it just happens

// ------------------------------------------------------------------ what one can have
enum WgIll { WI_NONE, WI_DYSENTERY, WI_SICK, WI_SUNBURN, WI_BEE, WI_BOREDOM, WI_CORNDOG, WI_COUNT };
struct WgIllness { const char *name, *starts; float drain, heals; };        // health lost in an hour, and the chance in an hour that it goes away
static const WgIllness WG_ILLS[WI_COUNT] = {
    { "fine", "", 0, 0 },
    { "dysentery", "{N} has dysentery.", 15, .06f },
    { "car sickness", "{N} is car sick. {N} says it is the curves. There was one curve.", 7, .12f },
    { "a sunburned arm", "{N} has a sunburned arm. Only the one at the window.", 6, .09f },
    { "a bee", "{N} has a bee.", 11, .10f },
    { "boredom", "{N} has boredom.", 9, .09f },
    { "a corn dog", "{N} has eaten a corn dog from a machine.", 13, .08f },
};

// ------------------------------------------------------------------ who Dad is
// tenths: what the points are multiplied with, in tenths. Set so that a good trip is worth about the same with every job, and a bit
// more with the poor ones, who arrive less often. After a change look at the word "record" (test_wagon_score.h)
struct WgJob { const char *name, *line; int cash, tenths; };
static const WgJob WG_JOBS[] = {
    { "Dentist", "He has $800. He looks at everybody's teeth.", 800, 20 },
    { "Substitute teacher", "He has $640. Nobody listens to him at work, either.", 640, 23 },
    { "Inventor", "He has $560 and a patent for a wet lamp.", 560, 26 } };
static str wgTimes(int job) { const int t = WG_JOBS[job].tenths; return "x " + num(t / 10) + (t % 10 ? "." + num(t % 10) : str()); }
static const int WG_NJOB = 3;
static const char* const WG_NAMES[4][6] = {
    { "Mom", "Linda", "Barb", "Carol", "Gail", "Peggy" }, { "Kevin", "Todd", "Randy", "Scott", "Doug", "Brent" },
    { "Tiffany", "Kimberly", "Stacy", "Dawn", "Heather", "Tammy" }, { "Grandma", "Uncle Ray", "Aunt Deb", "Grandpa", "The Exchange Student", "Kevin's Friend" } };

// ------------------------------------------------------------------ the shop
struct WgWare { const char *name, *unit; float price; int step, most; const char* say; };
enum { WS_GAS, WS_SNACKS, WS_PATIENCE, WS_UNDERWEAR, WS_TIRES, WG_WARES };
static const WgWare WG_SHOP[WG_WARES] = {
    { "Gas", "gal", 1.2f, 5, 60, "The car takes 22 gallons. The rest goes on Grandma's lap." },
    { "Snacks", "lb", 1, 5, 200, "They eat a pound an hour. More if somebody opens the good bag." },
    { "Patience", "oz", 2, 5, 99, "Every \"are we there yet?\" takes an ounce. Then it takes morale." },
    { "Clean underwear", "pairs", 3, 5, 60, "One pair for each, every morning. Do not save here." },
    { "Spare tires", "", 28, 1, 5, "They look like the ones on the car, but round." } };

// ------------------------------------------------------------------ the road
enum { WX_NONE = -1, WX_TOLL, WX_FLOOD, WX_WASH, WX_ROUND };
struct WgStop { int mile; const char *name, *line; int price, cross; bool buffet; const char* look; };   // price: percent, 0 without a shop. cross: what is in the way
static const WgStop WG_STOPS[] = {
    { 0, "The Driveway", "2,000 miles to Gravyland. Dad has already honked.", 100, WX_NONE, false, "The neighbor waves. He has been waving since they started packing. He wants to see them leave." },
    { 180, "Gas 'n' Regret", "Gas, snacks, and a man who does not blink.", 110, WX_NONE, true, "There is a restroom key. It is tied to a car door. The car door has its own key." },
    { 340, "The Long Toll Bridge", "It is a very small river. It is a very long bridge.", 0, WX_TOLL, false, "A sign says: NO COINS BACK. Under it, smaller: we mean it, Doug." },
    { 520, "The Second Largest Ball of Yarn", "The largest one is 4 miles from here. They do not talk.", 0, WX_NONE, false, "You touch the yarn. It is warm. A man in a vest writes something down." },
    { 760, "Aunt Carol's House", "She has a buffet now. It is her whole kitchen.", 90, WX_NONE, true, "Everything has a cover. The sofa has one, the phone has one, Uncle Bill has one." },
    { 960, "The Flooded Underpass", "There is a road in there. It says so on the map.", 0, WX_FLOOD, false, "A shopping cart looks out of the water. It has been here longer than the water." },
    { 1150, "Buffet Junction", "Two highways meet here, and 41 kinds of potato salad.", 115, WX_NONE, true, "A plaque: On this spot, in 1974, a man asked if it was fresh." },
    { 1340, "The Hole", "It is a hole. $4 for a look, $3 if you have seen one.", 0, WX_NONE, false, "You look into the hole. It is all right. There is another family at the bottom, and they are waving." },
    { 1530, "The Drive-Through Car Wash", "The road goes in on this side. It comes out in the desert.", 0, WX_WASH, false, "Somebody has written HELP on the inside of the glass. Somebody else has written SAME." },
    { 1720, "Last Gas, Really", "They mean it this time. They have a sign.", 145, WX_NONE, true, "There are five signs that say LAST GAS. This one is the fourth." },
    { 1880, "The Roundabout", "Nobody in this car has ever seen one.", 0, WX_ROUND, false, "In the middle is a statue of a man who is looking for his exit. It is very lifelike. It blinks." },
    { 2000, "Gravyland", "Home of the World's Only Gravy Fountain", 0, WX_NONE, false, "" } };
static const int WG_NSTOP = (int)(sizeof WG_STOPS / sizeof *WG_STOPS), WG_ALL = 2000;

static const WgEvent WG_CROSS[] = {
    { 'a', "The toll is $11, exact change. The man in the booth is behind glass, and so are his feelings.", {
        { "Pay the $11", { { 100, "He counts it twice. It is right both times. He looks sad.", "$-11 h1" } } },
        { "Look for coins under the seats", { { 45, "$3 and a tooth. Dad says the tooth is from this family.", "$3 h1 m-2 !" }, { 35, "A sandwich. Nobody remembers a sandwich.", "s2 h1 !" }, { 20, "You find a bee. {N} has it now.", "i4 h1 !" } } },
        { "Follow a truck, very closely", { { 50, "It works! Dad does not speak until the other side. Then he speaks for an hour.", "m6" }, { 50, "The barrier comes down on the luggage. There is a fine, and there is underwear on the river.", "$-24 u-6 h2 m-6" } } } } },
    { 'a', "The water is {F} feet deep. Dad says he has seen deeper. He does not say where.", {
        { "Drive through it", { { 0, "", "" } } },             // the depth decides, see WgTrip::ford()
        { "Close the gaps with chewing gum and float", { { 60, "The Wagon Queen floats! She floats like a queen. She floats past two houses and an exam.", "h2 m8 p-4" }, { 25, "She floats backwards. It is 14 miles until somebody finds the shore.", "d-14 h3 m-6" }, { 15, "It was sugar-free gum. The snacks are soup now.", "s-30 h2 m-8 u-4" } } },
        { "Wait until it goes down", { { 100, "You wait. A duck goes by and looks into the car.", "h3 m-4 p-3 !" } } },
        { "Ask a local man how deep it is", { { 70, "Dad says there is no local man. The local man is standing next to him.", "h1 m-3 !" }, { 30, "The local man says there is a bridge 200 feet to the left. Dad does not talk to anybody until evening.", "h1 m-6" } } } } },
    { 'a', "The car wash takes the whole car, and the road is on the other side. A sign says: WINDOWS.", {
        { "Everybody rolls up their window, $8", { { 65, "It is dark and it rumbles. For four minutes nobody asks anything. Best part of the trip.", "$-8 h1 m10" }, { 35, "Everybody rolls up their window. {N} rolls it down. {N} is very clean now.", "$-8 h1 w-14 u-1 m-3" } } },
        { "Go around, through the sand", { { 55, "It is only sand. It is only 20 miles of sand.", "h3 g-3 m-5" }, { 45, "Something in the sand wanted a tire.", "h3 t-1 m-6" } } },
        { "Neutral, no brakes, $4 deluxe", { { 60, "The brushes push the Wagon Queen through and out, and then 9 miles further. It was the deluxe.", "$-4 d9 m8" }, { 40, "The hot wax takes the luggage rack for a part of the car, and then for a part of the wax.", "$-4 u-7 s-8 h2 m-7" } } } } },
    { 'a', "It is round. It has four exits. All four look like the one Dad wants.", {
        { "Take the first exit", { { 40, "It is the right one! Dad says he could smell it.", "m8" }, { 60, "It goes to a gravel pit. The gravel pit also has a roundabout.", "h2 g-3 m-6 !" } } },
        { "Take the third exit", { { 55, "It is the right one. {N} said so. This will never be mentioned again.", "m4" }, { 45, "It goes back to the desert. You recognize some of the sand.", "h2 d-25 m-7" } } },
        { "Let Dad feel it", { { 30, "He closes his eyes. He turns. It is the right one, and it is terrible that it is.", "m10" }, { 70, "He is waiting for a sign. Eleven rounds. Everybody has a side of the car now, and one arm longer.", "h2 g-4 i2 m-6 !" } } },
        { "Ask for directions", { { 100, "\"We are NOT lost,\" says Dad, and takes the next one on purpose, to show you.", "h2 m-10 d-15" } } } } },
};

// ------------------------------------------------------------------ what happens
static const WgEvent WG_EVENTS[] = {
    // Dad does not ask
    { 'a', "Dad knows a shortcut.", {
        { "Let him", { { 35, "It is one! You come out 45 miles further. He will bring this up at every funeral.", "d45 m8" }, { 45, "It ends at a barn. The people in the barn had just sat down.", "h2 g-3 m-8" }, { 20, "It ends where it began. Dad says the scenery is different. It is not.", "h3 g-4 m-10" } } },
        { "Suggest asking for directions", { { 100, "Dad turns up the radio. It is not on. He turns it up anyway, and takes the long way.", "h2 m-7" } } },
        { "Say that {N} has to pee", { { 65, "While {N} pees, you ask a man at the fence. You say you had a dream about the way. Dad believes in dreams.", "h1 m3" }, { 35, "By the time he stops it is true, and then it is over.", "u-2 m-3 h1" } } } } },
    { 'a', "This is the wrong state. Dad says the state is wrong.", {
        { "Say nothing", { { 60, "In an hour he turns around \"for the view\".", "h2 g-3 m-3" }, { 40, "In three hours he turns around. Everybody looks out of a window. Any window.", "h3 g-5 m-8" } } },
        { "Hold up the map", { { 50, "It is a map of the zoo. You find the way with it. It is a good zoo.", "h1 m2" }, { 50, "He folds the map. Nobody has ever folded that map. He is in there for 2 hours.", "h2 m-5" } } } } },
    { 'a', "Dad has seen a sign. He will not say what was on it.", { { "", { { 50, "He drives a little faster now.", "d15 m-3" }, { 50, "He drives a little slower now.", "h1 m-3" } } } } },
    { 'a', "An old man at a fence says: \"You're not from here.\"", {
        { "Ask him for the way", { { 60, "He tells you. It takes an hour and most of it is about his brother. It is 30 miles shorter.", "h1 d30 m2" }, { 40, "Dad drives off in the middle of the word \"left\".", "m-6" } } },
        { "Say that you are", { { 50, "He asks who your father is. Dad leans over and gives a name. You are now in a parade.", "h2 m9" }, { 50, "He says: \"No you're not.\" It hurts more than it should.", "m-5" } } } } },
    // the back seat
    { 'a', "{N} says that {K} is breathing on {N}'s side.", {
        { "Draw a line", { { 55, "The line holds. There are border guards.", "m4" }, { 45, "The line moves at night. Nobody knows who moves it.", "m-6 p-3" } } },
        { "Tell {K} to stop breathing", { { 100, "{K} tries. {K} is good at it. Then everybody is upset.", "w-8 m-4" } } },
        { "Dad says \"don't make me turn around\"", { { 60, "It is quiet for 30 miles.", "m2 p-2" }, { 40, "\"You wouldn't,\" says {N}. He slows down. He looks at everybody in the mirror. Then he goes on.", "m-9" } } } } },
    { 'a', "{N} wants to sing. {N} knows one song, and it has 99 parts.", {
        { "Sing along", { { 60, "You get to 14 before the first one cries. That is a record.", "m8 p-3" }, { 40, "At 61 something changes in Dad's face.", "m-8 p-5" } } },
        { "Say that the car is tired", { { 100, "{N} apologizes to the car.", "p-1" } } } } },
    { 'a', "{N} has to go. Now. The last sign said: NEXT REST AREA 74 MILES.", {
        { "Stop at a bush", { { 60, "It is a good bush.", "h1 m2" }, { 40, "It is the bush of a bee.", "h1 i4 m-3" } } },
        { "Keep going", { { 35, "{N} makes it. {N} is a different person now, but {N} makes it.", "m2" }, { 65, "There are 74 miles, and {N} had 12.", "u-4 m-7" } } },
        { "Hand back the empty bottle", { { 50, "Nobody will ever speak of it. There is a lid.", "m-3" }, { 50, "Dad hits a bump. It was the only bump in the state.", "u-5 m-11" } } } } },
    { 'a', "{N} has licked the window \"to know\".", { { "", { { 50, "It tastes like Ohio. {N} is fine.", "m2" }, { 50, "Now {N} knows.", "i1" } } } } },
    { 'a', "Somebody took off their shoes.", {
        { "Open the windows", { { 60, "The map flies out. Dad says he does not need it, and he looks relieved.", "h1 m-2" }, { 40, "Two pairs of underwear fly out. A truck driver salutes.", "u-2 m3" } } },
        { "Find out who", { { 100, "Nobody took off their shoes. It is getting stronger. Nobody took off their shoes.", "m-9" } } } } },
    { 'a', "{N} counts license plates. {N} is at 640. {N} does not look out of the window.", { { "", { { 100, "", "i5" } } } } },
    { 'a', "The tape is stuck. It has one side now, and it is polka.", {
        { "Leave it", { { 45, "By evening {N} is humming it. By midnight everybody is.", "m5" }, { 55, "The accordion comes back every four minutes. You begin to wait for it.", "m-8 p-4" } } },
        { "Pull it out", { { 60, "38 feet of tape, on every head. But it is quiet.", "m3 h1" }, { 40, "The radio comes out, too. Something behind it was also living there.", "m-4 w-6" } } } } },
    { 'a', "{N} asks where we go when we die.", {
        { "Say \"Gravyland\"", { { 100, "It is quiet in the back for 20 miles. {K} is writing something down.", "m5 d5" } } },
        { "Let Dad answer", { { 100, "\"Not on MY vacation,\" says Dad.", "m-3" } } } } },
    // the car
    { 'a', "Bang. That was a tire.", {
        { "Put on a spare", { { 100, "", "" } } },             // see WgTrip::tire()
        { "Drive on three", { { 40, "It works if everybody leans. Everybody leans for 60 miles.", "h2 m-8" }, { 60, "It does not work. A tow truck driver laughs until he has to sit down.", "$-45 h3 m-9" } } } } },
    { 'a', "There is smoke, and it is on the inside.", {
        { "Stop and look", { { 60, "It is the toaster. {N} has a toaster. {N} has had it since Ohio.", "h1 s-2 m2" }, { 40, "It is the engine. Dad looks at it for an hour and says \"well\".", "h2 $-30 m-6" } } },
        { "Close the vent", { { 50, "The smoke goes somewhere else. It was somebody else's problem all along.", "" }, { 50, "Now it is on the inside AND it is warm.", "w-14 m-7" } } } } },
    { 'a', "The wood on the side is not wood. It is coming off in one long piece.", { { "", { { 100, "Dad ties it on with a belt. Now he drives with one hand.", "h1 m-3" } } } } },
    { 'a', "The gas needle is stuck on FULL. Dad says that is good news.", { { "", { { 100, "It was not. He walks back to look for the cap and finds it on the road, after 5 gallons.", "g-5 h1 m-3" } } } } },
    { 'a', "The luggage rack opens on the highway.", {
        { "Stop and pick it all up", { { 70, "You get nearly everything back. One sock is still running.", "h2 u-1 m-3" }, { 30, "It has been put on. By whom, one can not see. They wave.", "h1 u-6 m-4" } } },
        { "Drive on. Do not look back", { { 100, "Behind you, for a mile, it is laundry day.", "u-9 s-6 m2" } } } } },
    // others
    { 'a', "A man wants to ride along. He has a box, and the box has holes.", {
        { "Take him along", { { 45, "He is a retired map. I mean, he drew them. He knows every road. You save 50 miles.", "d50 m4" }, { 35, "He eats 14 pounds of snacks, looking at {N}. Then he says \"here is good\". There is nothing here.", "s-14 m-6" }, { 20, "The box is empty now. Nobody saw it happen. {N} is itching.", "i4 m-5" } } },
        { "Do not", { { 100, "He understands. In the mirror one can see him telling the box.", "m-2" } } } } },
    { 'a', "Another family is passing in a better car. They have ice cream.", {
        { "Wave", { { 50, "They wave back, slowly, all with the same hand.", "m-5" }, { 50, "Their Dad and your Dad nod. It is the closest thing to a hug this year.", "m6" } } },
        { "Race them", { { 35, "The Wagon Queen wins! A part of her comes in second.", "d25 g-4 m12" }, { 65, "She does 81. Then she does a noise. Then she does 40.", "g-6 $-20 h1 m-6" } } } } },
    { 'a', "GIANT SHRIMP, 6 MILES. SEE IT. Everybody has seen the sign.", {
        { "See it, $9", { { 55, "It is a normal shrimp. It is in a very small room.", "$-9 h1 m-4" }, { 45, "It is so large. Nobody was ready. Mankind is not alone, thinks {N}.", "$-9 h1 m15" } } },
        { "Drive past it", { { 100, "They look at it through the back window until it is small. Until it is a normal shrimp.", "m-8 p-3" } } } } },
    { 'a', "A farmer sells corn. \"It's the good corn,\" he says, and looks around.", {
        { "Buy 20 lb for $8", { { 70, "It is good corn. He was right to look around.", "$-8 s20" }, { 30, "It is good corn. Some of it is moving.", "$-8 s12 i1" } } },
        { "No, thank you", { { 100, "\"That's what they all say,\" he says, \"the first time.\"", "m-1" } } } } },
    { 'a', "It rains. The wagon has one wiper. It is on {N}'s side.", { { "", { { 60, "{N} tells Dad what is out there. It takes longer.", "h1 m2" }, { 40, "{N} lies.", "h2 m-6" } } } } },
    { 'a', "A cow is standing on the road. It is standing there with intent.", {
        { "Honk", { { 40, "It moves. It moves toward the car.", "h1 $-18 m-5" }, { 60, "It honks back. It has been here for a while.", "h1 m5" } } },
        { "Wait", { { 100, "It takes two hours. At the end everybody knows a lot about that cow.", "h2 m1 p-3" } } },
        { "Give it 6 lb of snacks", { { 100, "It takes the bag and leaves. It was never about the road.", "s-6 m4" } } } } },
    { 'a', "There is a yard sale. {N} has already opened the door.", {
        { "Stop there, $15", { { 50, "Eight pairs of underwear, new, with the days of the week on them. No Thursdays. Nobody asks.", "$-15 u8 h1 m3" }, { 50, "It is a lamp. Now the lamp has a seat, and {N} has the floor.", "$-15 h1 m-5" } } },
        { "Keep rolling", { { 100, "The door is still open. {N} takes a rake along as you go by.", "m2 w-3" } } } } },
    { 'a', "Somebody has left a cooler at the side of the road.", {
        { "Open it", { { 45, "16 pounds of cold cuts and a note: \"for whoever\". You are whoever.", "s16 m5" }, { 35, "It is a cooler full of coolers.", "h1 m-1" }, { 20, "It is not cold. It has not been cold in a while. {N} had already bitten into it.", "i1 m-4" } } },
        { "It is a trap", { { 100, "You drive on. In the mirror, a cooler lid closes, slowly, by itself.", "m-2" } } } } },
    { 'a', "Dad wants a photo in front of the sign for a town named Boring.", { { "", { { 60, "Eleven photos. In every one somebody has closed eyes, and it is always Dad.", "h1 m-3" }, { 40, "A stranger takes it. The stranger is in it. It is the best photo of the family that there is.", "m7" } } } } },
    { 'a', "{N} has found $20 in the door!", { { "", { { 70, "It was there when Dad bought the car. It has been waiting for somebody.", "$20 m6" }, { 30, "It is Dad's. It was always Dad's. He has been looking for it since 1988.", "$20 m-3" } } } } },
    { 'a', "Grandma's recipe tin has been under the seat all this time.", { { "", { { 100, "12 pounds of fudge from another decade. It has kept, and nobody wants to know how.", "s12 m4" } } } } },
    { 'a', "It is quiet in the car. Everybody is looking at the same cloud.", { { "", { { 100, "Later nobody can say how long it was. It was the vacation. That was it.", "m12 p5" } } } } },
    { 'a', "{N} has let a wasp in and wants to keep it.", { { "", { { 50, "It is out again. It took the exit, and it used the blinker.", "m1" }, { 50, "Nobody can keep a wasp. A wasp keeps you.", "i4 h1 m-3" } } } } },
    // fast
    { 'f', "Blue lights. An officer leans in. \"Do you know how fast you were going?\"", {
        { "Pay the $35", { { 100, "He says thank you. He says it very slowly, at 25.", "$-35 h1 m-4" } } },
        { "Dad says he was not lost", { { 40, "The officer also has a Dad. He lets you go. He is crying a little.", "h1 m4" }, { 60, "\"I did not ask that,\" says the officer. It is $60 now.", "$-60 h2 m-7" } } },
        { "{N} holds up a drawing of him", { { 55, "He puts it on his hat. No ticket.", "m7 h1" }, { 45, "It is a very honest drawing.", "$-50 h1 m-6" } } } } },
    { 'f', "At this speed the hubcaps have their own plans.", { { "", { { 60, "One of them passes you. It uses the left lane.", "m2 $-6" }, { 40, "The wheel goes with it, for a while.", "h2 t-1 m-6" } } } } },
    { 'f', "Something flew against the windshield. It had a collar.", { { "", { { 100, "It was only a collar. Nobody feels better.", "m-5" } } } } },
    // the desert
    { 'd', "It is 109 degrees. The vinyl seats have become one with {N}.", {
        { "Peel {N} off, on three", { { 60, "On two. Always on two.", "w-8 m3" }, { 40, "A part of the seat comes along. It suits {N}.", "m5" } } },
        { "Give {N} a wet pair of underwear for the head", { { 100, "Now everybody wants one.", "u-4 m6" } } } } },
    { 'd', "The air conditioner says ON. That is all it does.", { { "", { { 60, "Everybody holds an arm out of the window. {N} holds it out too long.", "i3 m-3" }, { 40, "Dad says it is a dry heat. Nobody in the car is dry.", "m-7 u-2" } } } } },
    { 'd', "There is a lake up ahead! It moves away when you come closer.", {
        { "Follow it", { { 25, "It is a lake! It was only shy.", "h1 m16 u-2" }, { 75, "You follow it for two hours. It was the road. You were following the road.", "h2 g-4 m-7" } } },
        { "Explain light to the children", { { 100, "\"So nothing is real,\" says {N}. Well.", "m-4 p-2" } } } } },
    { 'd', "A cactus has been standing beside the road since this morning. The same one.", { { "", { { 50, "It is the same one. You have been driving in a circle, but a large one.", "h2 g-3 m-5" }, { 50, "They are all the same one, says Dad. He says it like he has met them.", "m-3" } } } } },
    { 'd', "{N} left the snacks in the sun. The chocolate has joined the pretzels.", { { "", { { 60, "It is better now. Nobody will ever be able to make it again.", "m7 s-3" }, { 40, "It has also joined the seat.", "s-10 u-1 m-3" } } } } },
};
static const int WG_NEVENT = (int)(sizeof WG_EVENTS / sizeof *WG_EVENTS);

// no gas, and one night after the other
static const WgEvent WG_EMPTY = { 'a', "The Wagon Queen rolls, and then she does not. No gas. Dad says it is the altitude.", {
    { "Dad walks, with the can", { { 60, "Four hours. He comes back with 12 gallons and a different shirt.", "$-14 g12 h4 m-9" }, { 40, "Six hours. He walked in the wrong direction. He is not going to say it, his shoes say it.", "$-14 g12 h6 m-14" } } },
    { "Everybody pushes", { { 50, "10 miles! A farmer sees it, turns off his TV, and gives you 10 gallons.", "d10 g10 h3 m-4 w-10" }, { 50, "It is uphill. In the evening a tow truck comes with 12 gallons and an opinion.", "$-25 g12 h4 m-12 w-12" } } } } };
static const WgEvent WG_NIGHT = { 'a', "It is 9 in the evening. Dad can see two roads, and one of them is a dog.", {
    { "Motel, $34", { { 70, "The bed takes quarters. The bed takes a LOT of quarters.", "$-34 m9 w12" }, { 20, "There is one towel. It has been folded into a swan. Nobody wants to be the one.", "$-34 m6 w10" }, { 10, "Something in the wall knows {N}'s name.", "$-34 m-4 w5" } } },
    { "Sleep in the car", { { 45, "Everybody sleeps. Everybody sleeps in the same direction.", "m-5" }, { 35, "The windows are wet on the inside. It is not raining on the inside.", "m-8 w-4" }, { 20, "Something walks around the car all night. In the morning the car is cleaner.", "m-7" } } },
    { "Dad drives through the night", { { 45, "Dad drives. At 4 he says a name that nobody here has. But you are a lot further!", "d240 g-17 m-9 w-7 p-4" }, { 55, "Dad falls asleep, and the Wagon Queen goes on without him. She finds a field.", "d90 g-8 $-25 m-15 w-15" } } } } };
static const char* const WG_FORD_OK[] = { "The water comes in at the bottom of the doors and leaves at the other bottom of the doors.", "You are through! There is a fish on the hood. He looks surprised, and proud." };
static const char* const WG_FORD_WET[] = { "The snacks are swimming. The snacks can swim better than {N}.", "It was deeper than that. It is ALWAYS deeper than that. The underwear is clean now, and gone." };

// ------------------------------------------------------------------ small talk
static const char* const WG_BARKS[] = { "Are we there yet?", "Are we there yet?", "Are we there yet?", "Is THAT it?", "How many miles?", "He's touching me.", "I'm not touching him.", "I'm hungry.", "I'm still hungry.", "I have to go.", "Are we in Ohio?", "What is that smell?", "Is it far?", "I saw a horse.", "My leg is asleep." };
static const char* const WG_BINNY[] = {
    "Buy no underwear. I have never had any, and look at me.",
    "If the shrimp is green, it is still growing. That is a good shrimp.",
    "Never ask for directions. I asked once. Now I am here.",
    "A flat tire is only flat at the bottom. Turn it.",
    "You can drink from the buffet. It is all one soup, if you wait.",
    "The faster you drive, the less you are there.",
    "Put the snacks under Grandma. She will not tell.",
    "Dysentery? I have that every Thursday.",
    "The water is never too deep. The car is too low.",
    "Save on the gas. Push. It builds children.",
    "The man behind the counter can not see you if you do not look at him.",
    "There is a shortcut at mile 1,400. I have never seen anybody come back from it to complain.",
    "Patience is for people without a lid.",
    "I would eat the map. Then you always have it with you.",
    "Tell them it is around the corner. The world is round. It is not a lie.",
    "Leave one of them here. You can get another one on the way back." };
static const char* const WG_CURES[] = { "{N} is better. Nobody did anything.", "{N} feels fine again and wants a corn dog.", "{N} is well. {N} would like that written down." };

// ------------------------------------------------------------------ stones that were here before you
static const struct { int mile; const char *name, *cause, *line; } WG_OLD[] = {
    { 612, "Clyde", "asking the way", "HE WANTED TO KNOW" }, { 1247, "Doug", "a second helping", "IT WAS INCLUDED" }, { 1811, "A Lamp", "the sun", "WE LIKED THE LAMP" } };
