// levels.h - story mode: fifteen places, each with its own stuff, look, music and bit of the plot, plus six
// "specials": little staged cutscenes (a bathtub, a bus trip, a debate, a hot tub, a rocket launch and election
// night) that play before the first level and after every third.
//
// THE STORY: it's election week in Puddleby. Mayor Duck, a magnificent rubber duck in a top hat, is up against
// Councillor Goose, who has promised every voter a solid gold statue (of himself). Duck has promised something
// better: the BIGGEST BALL OF STUFF EVER ROLLED. Their tiny intern, Pip, does the rolling.
// The Mayor never doubts, never apologises and never stops admiring themself. Goose is smug. Pip is earnest.
#pragma once
#include "catalog.h"

enum { WHO_DUCK, WHO_GOOSE, WHO_PIP, WHO_SIGN };
static const char* WHONAME[4] = { "MAYOR DUCK", "COUNCILLOR GOOSE", "PIP", "" };
struct Line { int who; const char* text; };
struct LevelDef {
    const char* name; const char* tag; u32 th; float startD, goalD, minutes;
    u32 gA, gB, top, hor; int ground, sky, music; bool grass;
    std::vector<Line> intro, win, lose;
};
// ground: 0 checker 1 agar 2 lawn stripes 3 tiles 4 carpet 5 sand 6 wood 7 sea floor 8 asphalt 9 moon dust
// sky: 0 day 1 space 2 underwater 3 microscope 4 indoors 5 night 6 sunburst (title cards and specials)
// music: 0 na-na pop (the theme) 1 bossa lounge 2 polka 3 disco 4 mambo 5 chip march 6 waltz 7 space lounge 8 swing
static std::vector<LevelDef>& levels() {
    static std::vector<LevelDef> L;
    if (!L.empty()) return L;
    L.push_back({ "THE MAYOR'S DESK", "where every great campaign begins", TH_DESK, 0.03f, 0.3f, 5,
        0xE8B070, 0xD89A58, 0xFFE8C8, 0xFFF6E8, 6, 4, 0, false,
        { {WHO_DUCK, "Pip! Behold my desk. The desk of a GENIUS. Try not to be overwhelmed by its majesty."}, {WHO_PIP, "I'm a little overwhelmed!"},
          {WHO_DUCK, "As you should be. Today we begin a campaign so dazzling that historians will need sunglasses."}, {WHO_GOOSE, "HONK. A ball. How small. How very, very small."},
          {WHO_DUCK, "Ignore the goose. Geese cannot see greatness, it is too bright for them. Roll up the paper clips!"}, {WHO_SIGN, "~ roll it up to 30 cm ~"} },
        { {WHO_DUCK, "Magnificent! My desk has never been tidier. I am a visionary AND a cleaner."}, {WHO_GOOSE, "A ball of paper clips. I am trembling. With laughter. HONK."}, {WHO_DUCK, "Laugh while you can, Goose! Next, Pip: SCIENCE."} },
        { {WHO_DUCK, "Hm. That is not a ball, that is a crumb. A brave crumb. But a crumb."}, {WHO_GOOSE, "HONK HONK HONK! (that's goose for 'ha ha ha')"}, {WHO_DUCK, "Again, Pip! I believe in you almost as much as I believe in me!"} } });
    L.push_back({ "PETRI DISH PARTY", "the germs are having a rave", TH_MICRO, 0.0002f, 0.003f, 6,
        0xFFE0A8, 0xFFC890, 0xC8F0E8, 0xF0FFF8, 1, 3, 3, false,
        { {WHO_DUCK, "Welcome to the Puddleby Science Lab, which I opened, with scissors, magnificently. Shrink-o-ray: TEENY!"}, {WHO_PIP, "Wait, wait, I'm not rea-"}, {WHO_SIGN, "~ ZWOOOP ~"},
          {WHO_DUCK, "Every germ is a voter, Pip. BILLIONS of tiny voters, and every one of them adores me."}, {WHO_PIP, "Do germs even vote?"}, {WHO_DUCK, "They will once they're stuck to a ball. Three millimetres, chop chop!"} },
        { {WHO_DUCK, "Splendid! The germs are chanting your name! (it sounds like 'blorp')"}, {WHO_GOOSE, "Germs can't vote. I checked. With a lawyer. HONK."}, {WHO_DUCK, "Lunch! The picnic awaits its hero! That's me. You can come too."} },
        { {WHO_DUCK, "Still a speck. A lovely speck. A speck I am very proud of. But a speck."}, {WHO_PIP, "The water bears were so big..."} } });
    L.push_back({ "PICNIC PANIC", "a nice sunny lunch, until you showed up", TH_PICNIC, 0.05f, 0.8f, 6,
        0x8CE07A, 0xB8F0A0, 0x6EC8FF, 0xFFF0E0, 0, 0, 6, true,
        { {WHO_DUCK, "The Puddleby Annual Picnic! Sandwiches! Lemonade! Voters with their mouths full, unable to argue!"}, {WHO_GOOSE, "I made the sandwiches. They have my face on them. You're welcome."},
          {WHO_DUCK, "Roll up the picnic, Pip. Blankets, baskets, ants. It is what the people want, even if they don't know it yet."}, {WHO_PIP, "The ants were here first!"}, {WHO_DUCK, "Then they get the best seats on the ball! Eighty centimetres!"} },
        { {WHO_DUCK, "Not a crumb left! The ants are furious, and also attached. A triumph."}, {WHO_GOOSE, "My face sandwiches! My beautiful, beautiful face sandwiches!"}, {WHO_DUCK, "Onward, Pip! Greatness waits for no duck."} },
        { {WHO_DUCK, "The picnic survived. Good for the picnic. Terrible for democracy."}, {WHO_GOOSE, "HONK! Have a face sandwich, loser."} } });
    L.push_back({ "KITCHEN CATASTROPHE", "grandma's kitchen, before and after", TH_KITCHEN, 0.04f, 1.5f, 7,
        0xF4F0FF, 0xC8D8F0, 0xFFF0E0, 0xFFF8F0, 3, 4, 2, false,
        { {WHO_DUCK, "This is Grandma Gloop's kitchen. She said we could 'tidy up a bit'. I heard 'roll up everything'."}, {WHO_PIP, "Is rolling everything into a ball tidying?"},
          {WHO_DUCK, "It is the MOST tidying. Nothing left means nothing out of place. I'm a genius. Write that down."}, {WHO_GOOSE, "Grandma Gloop is voting for me. I fixed her toaster. With my beak."}, {WHO_DUCK, "Then the toaster goes on first! One and a half metres!"} },
        { {WHO_DUCK, "Spotless! Grandma Gloop is speechless with gratitude!"}, {WHO_GOOSE, "She's speechless because you rolled up her CHAIR. With her in it."}, {WHO_DUCK, "And she has never had a better view. Next: the MEGA MARKET!"} },
        { {WHO_DUCK, "The kitchen is still mostly a kitchen. Unacceptable. Unforgivable. Try again."}, {WHO_PIP, "The fridge was so big and so cold..."} } });
    L.push_back({ "THE MEGA MARKET", "hundreds of snacks and nobody at the checkout", TH_MARKET, 0.1f, 8, 12,
        0xF4F4F8, 0xD8E4F0, 0xFFF4E0, 0xFFFAF0, 3, 4, 1, false,
        { {WHO_DUCK, "The Puddleby Mega Market! Eleven aisles! Ninety brands of cereal! All of them inferior to me!"}, {WHO_GOOSE, "I own the cereal aisle now. It's ALL Honk Brand. HONK."},
          {WHO_DUCK, "Pip, my magnificent little meatball. Start with the produce. Then the aisles. Then the carts..."}, {WHO_PIP, "...then the checkouts? Then the CAR PARK?"},
          {WHO_DUCK, "Now you're thinking like a mayor! Eight metres! Shop till they drop!"} },
        { {WHO_DUCK, "Eight metres of groceries! That's the whole weekly shop AND the shop!"}, {WHO_GOOSE, "You didn't pay for any of that. HONK. I'm telling."}, {WHO_DUCK, "Put it on my tab. My tab is legendary. To the toy box!"} },
        { {WHO_DUCK, "We barely got out of the cereal aisle. The cereal aisle, Pip."}, {WHO_GOOSE, "Honk Brand: still on the shelves. Still delicious. Still me."} } });
    L.push_back({ "TOY BOX TUMBLE", "the nursery, at full volume", TH_TOY, 0.05f, 2, 8,
        0xB8D8FF, 0xD8E8FF, 0xFFE8F8, 0xFFF4FA, 4, 4, 5, false,
        { {WHO_PIP, "Ooh! Robots! Rubber ducks! Blocks with letters on!"}, {WHO_DUCK, "Rubber ducks?! My cousins! Hello, cousins! You are all coming on the ball. It is an honour."},
          {WHO_DUCK, "Children can't vote, Pip, but their parents can, and every parent dreams of a tidy nursery."}, {WHO_GOOSE, "The Honkinator action figure is MINE. Limited edition. Do NOT touch."}, {WHO_DUCK, "Two metres! Roll like you mean it!"} },
        { {WHO_DUCK, "Every toy in one place! Parents everywhere are weeping with joy, I assume!"}, {WHO_GOOSE, "You rolled up the Honkinator. You MONSTER. HONK."}, {WHO_DUCK, "Tonight, a debate! I shall be devastatingly charming!"} },
        { {WHO_PIP, "I got distracted by the bouncy balls."}, {WHO_DUCK, "Understandable. They're nearly as round as me."} } });
    L.push_back({ "UNDER THE SEA", "fish, more fish, and one rude submarine", TH_SEA, 0.1f, 30, 9,
        0xF4E0B0, 0xE0C890, 0x2A8AC8, 0x7AD8F0, 7, 2, 4, false,
        { {WHO_DUCK, "Blub blub! I float, naturally. Effortlessly. Beautifully. Fish don't vote, but they are VERY persuasive."}, {WHO_PIP, "Can a ball even roll underwater?"},
          {WHO_DUCK, "This one can, because I say so. Shells, then fish, then BIG fish, then the BIGGEST fish!"}, {WHO_GOOSE, "I've hired a submarine. It's yellow. It's mine. HONK."},
          {WHO_DUCK, "Then roll up the submarine! Thirty metres! Make a splash!"} },
        { {WHO_DUCK, "The ocean is ours! And noticeably emptier! Bravo!"}, {WHO_GOOSE, "Give me back my SUBMARINE!"}, {WHO_DUCK, "No. Next: Nerd-a-Palooza, where I am a beloved icon!"} },
        { {WHO_DUCK, "The whales are laughing at us, Pip. Nobody laughs at the Mayor."}, {WHO_PIP, "Whales are really big though."} } });
    L.push_back({ "NERD-A-PALOOZA", "the Puddleby Convention Center, sold out", TH_CON, 0.1f, 25, 10,
        0x8A6AC8, 0xA88AE0, 0x3A2A5A, 0x9A7AD0, 4, 4, 3, false,
        { {WHO_DUCK, "Nerd-a-Palooza! Forty thousand fans in costume! Forty thousand VOTES! Several of them are dressed as me!"}, {WHO_GOOSE, "I'm the guest of honour. I'm signing autographs. Of my statue."},
          {WHO_PIP, "Is that Captain Cosmos?! And Professor Pickle?!"}, {WHO_DUCK, "Roll the merch! Roll the booths! Roll the giant robot! Twenty-five metres!"} },
        { {WHO_DUCK, "The fans ADORE it! They're cosplaying as the ball now!"}, {WHO_GOOSE, "Nobody came to my signing. Not one goose. HONK..."}, {WHO_DUCK, "Fresh air! To the farm, where the cows know quality!"} },
        { {WHO_DUCK, "The giant robot is still standing. That robot is now my nemesis."}, {WHO_GOOSE, "Autographs! Anyone? ...anyone?"} } });
    L.push_back({ "BARNYARD BONANZA", "cows, chickens, and a lot of hay", TH_FARM, 0.2f, 40, 9,
        0x9AD86A, 0xC0E890, 0x6EC8FF, 0xFFF4D8, 2, 0, 2, true,
        { {WHO_DUCK, "Old MacDuckle's farm! The farmers decide every election in Puddleby, and they have excellent taste."}, {WHO_GOOSE, "The geese here are my cousins. They'll vote for me. HONK HONK."},
          {WHO_PIP, "The cows look friendly!"}, {WHO_DUCK, "Then they'll LOVE the ball! Barn, silo, tractor, all of it! Forty metres!"} },
        { {WHO_DUCK, "The whole farm! Moo! Oink! Baa! That's farmer for 'what a magnificent mayor'."}, {WHO_GOOSE, "You rolled up my COUSINS!"}, {WHO_DUCK, "They're having a lovely time. And now... I have earned a soak."} },
        { {WHO_DUCK, "The barn is still there. And it is judging us. I can feel it."}, {WHO_PIP, "A chicken pecked me."} } });
    L.push_back({ "SUNNY SUBURBIA", "lawns, gnomes and very nervous neighbours", TH_HOOD, 0.3f, 60, 10,
        0x7ACE6A, 0xA8E890, 0x7ACCFF, 0xFFF4E8, 2, 0, 8, true,
        { {WHO_DUCK, "Puddleby Heights. Nice lawns. Nicer voters. Very particular about their gnomes."}, {WHO_GOOSE, "Every gnome on this street has my face painted on it."},
          {WHO_PIP, "That's a LOT of gnome faces."}, {WHO_DUCK, "An outrage! Roll the gnomes! The cars! The HOUSES! Sixty metres!"} },
        { {WHO_DUCK, "Puddleby Heights is now Puddleby Ball! Property values are rolling UP!"}, {WHO_GOOSE, "Where's my house? I LIVED there. HONK."}, {WHO_DUCK, "Pip, the museum, after dark. Bring a torch. And a snack for me."} },
        { {WHO_DUCK, "The neighbours waved. We waved back. Nothing got rolled up. Shameful."}, {WHO_GOOSE, "Gnome sweet gnome. HONK."} } });
    L.push_back({ "DINO MUSEUM AFTER DARK", "the bones are big and the guard is asleep", TH_DINO, 0.2f, 50, 10,
        0xD8D0C0, 0xB8B0A0, 0x1A1A40, 0x4A4A80, 3, 5, 6, false,
        { {WHO_DUCK, "The Puddleby Natural History Museum. Closed. Very, very closed. Shhh."}, {WHO_PIP, "Are we allowed in here?"},
          {WHO_DUCK, "I'm the mayor! I'm allowed everywhere! I have a key! ...somewhere. In my hat, probably."}, {WHO_GOOSE, "I'm donating a gold statue of myself. It goes next to the T-REX."},
          {WHO_DUCK, "Then the T-rex goes on the ball. Fifty metres. Tiptoe, Pip. Tiptoe-roll."} },
        { {WHO_DUCK, "The museum now has one exhibit: THE BALL. Admission free! You're welcome, culture!"}, {WHO_GOOSE, "That T-rex was on LOAN!"}, {WHO_DUCK, "The sun is up! To the beach, where I look fabulous!"} },
        { {WHO_DUCK, "The guard woke up. Run, Pip. Run with dignity."}, {WHO_PIP, "Balls can't run!"} } });
    L.push_back({ "BEACH BASH", "sun, sand and suspiciously many seagulls", TH_BEACH, 0.2f, 100, 10,
        0xF4DCA0, 0xFFE8B8, 0x5AC8FF, 0xFFF0D0, 5, 0, 4, false,
        { {WHO_DUCK, "Puddleby Beach! Sun! Sand! Me, in a tiny swimsuit! Try to stay focused."}, {WHO_GOOSE, "I've built a sandcastle of myself. It's six metres tall. Admire it."},
          {WHO_PIP, "The seagulls keep looking at my lunch."}, {WHO_DUCK, "Roll the towels, the huts, the boats! A hundred metres! Wahoo!"} },
        { {WHO_DUCK, "The beach is now a ball! The sea looks enormous now! Almost as impressive as me!"}, {WHO_GOOSE, "My SANDCASTLE! It took me all MORNING!"}, {WHO_DUCK, "...hm. What's that rumbling over on Goose Island?"} },
        { {WHO_DUCK, "Sandy. Sunburnt. Only a little bit bigger. Not our finest hour."}, {WHO_GOOSE, "Behold my sandcastle! HONK!"} } });
    L.push_back({ "WONKY WONDERLAND", "the theme park, on election rally day", TH_PARK, 1, 300, 12,
        0xFFD8E8, 0xFFF0C0, 0x7AB8FF, 0xFFE8F4, 0, 0, 0, true,
        { {WHO_DUCK, "The big election rally! Rides! Corn dogs! Mascots! VOTERS! A stage, for me!"}, {WHO_GOOSE, "I've rented the whole park. There's a Goose Coaster. It only goes up."},
          {WHO_PIP, "Can I go on the teacups?"}, {WHO_DUCK, "You can ROLL UP the teacups! And the coaster! Three hundred metres! Glory awaits!"} },
        { {WHO_DUCK, "The whole park in one ball! The greatest ride ever built, and I built it! Well, you did. For me."}, {WHO_GOOSE, "My coaster! It never even reached the top!"}, {WHO_DUCK, "Pip. It's time. The city."} },
        { {WHO_DUCK, "We spent far too long on the teacups."}, {WHO_PIP, "Everything is spinning..."} } });
    L.push_back({ "BIG CITY RUSH", "downtown Puddleby, the night before the vote", TH_CITY, 2, 800, 13,
        0x9A98B0, 0xB8B6C8, 0x5A6AC8, 0xFFC8A8, 8, 0, 3, false,
        { {WHO_DUCK, "Downtown Puddleby! Ten thousand voters! Twenty thousand pigeons! One magnificent mayor!"}, {WHO_GOOSE, "My face is on every billboard in this city. HONK."},
          {WHO_PIP, "The buildings are SO tall."}, {WHO_DUCK, "Not for long! Taxis! Towers! The bridge! Eight hundred metres!"} },
        { {WHO_DUCK, "The whole city in one ball! The polls are closing and..."}, {WHO_GOOSE, "Wait. If everyone is on the ball... who's voting?"},
          {WHO_DUCK, "...a minor detail."}, {WHO_PIP, "Um. Mayor? There's one thing bigger than the city."}, {WHO_DUCK, "The MOON, Pip. We are going to the MOON."} },
        { {WHO_DUCK, "Puddleby still has buildings in it. How embarrassing for the buildings."}, {WHO_GOOSE, "Honk if you love traffic!"} } });
    L.push_back({ "THE MOON AND BEYOND", "the final campaign promise", TH_SPACE, 300, 12000000, 15,
        0xB8B8C8, 0xD0D0E0, 0x0A0820, 0x3A2A6A, 9, 1, 7, false,
        { {WHO_DUCK, "This is it, Pip. The BIGGEST BALL OF STUFF EVER ROLLED. They'll name a day after me. Possibly a week."}, {WHO_GOOSE, "My gold statue stands on the moon. You'll never top that. HONK."},
          {WHO_PIP, "We're going to roll up the moon, aren't we."}, {WHO_DUCK, "The moon! The planets! The STATUE! Twelve thousand kilometres! Make me proud! Prouder!"} },
        { {WHO_DUCK, "WE DID IT! The biggest ball EVER! You can see it from every voting booth in the galaxy!"}, {WHO_GOOSE, "...fine. FINE. It is a very good ball. You have my vote."} },
        { {WHO_DUCK, "So close! The moon is still up there, smirking at us."}, {WHO_GOOSE, "My statue still stands! HONK HONK!"} } });
    return L;
}
static const int NLEVELS = 15;

// ---- the specials: staged cutscenes. `after` is the level that has to be won first (-1: before level 1).
// Each line also moves the little play along (the stage reads which line is showing).
struct SpecialDef { const char* title; const char* sub; int after; int sky; u32 top, hor; int music; std::vector<Line> lines; };
static std::vector<SpecialDef>& specials() {
    static std::vector<SpecialDef> S;
    if (!S.empty()) return S;
    S.push_back({ "A VERY IMPORTANT BATH", "in which a plan is hatched", -1, 6, 0xFFB8E0, 0xFFF4C8, 0, {
        {WHO_SIGN, "~ Puddleby Town Hall. The Mayor's private bathtub. 7:00 am ~"},
        {WHO_DUCK, "La la laaa~ Nothing beats a morning bubble bath. Except winning. And being admired. And winning."},
        {WHO_DUCK, "But Councillor Goose has promised everyone a golden statue. A statue! Of HIMSELF! The vanity!"},
        {WHO_DUCK, "...!!! A BALL! The biggest ball of stuff ever rolled! Nobody can resist a ball! I am a genius!"},
        {WHO_PIP, "Good morning, Mayor! I'm Pip, your new intern! I brought a ball, like the advert said!"},
        {WHO_DUCK, "PERFECT! Pip, you are now Chief Roller of Puddleby. Your salary is one (1) sticker."},
        {WHO_PIP, "I won't let you down!!"} } });
    S.push_back({ "THE CAMPAIGN BUS", "on the road to the ballot box", 2, 0, 0x6EC8FF, 0xFFF0E0, 0, {
        {WHO_SIGN, "~ Somewhere on the Puddleby ring road ~"},
        {WHO_DUCK, "VOTE DUCK! VOTE DUCK! Hello voters! Hello cows! Hello, that tree! You're welcome, everyone!"},
        {WHO_PIP, "Mayor, why am I tied to the back of the bus?"},
        {WHO_DUCK, "So the ball can roll up the scenery on the way! Efficiency, Pip! I think of everything!"},
        {WHO_GOOSE, "HONK HONK! Vote Goose! Gold statues for everyone!"},
        {WHO_DUCK, "He has a banner! On a PLANE! ...we need a bigger bus."} } });
    S.push_back({ "THE GREAT DEBATE", "live from the Puddleby Town Hall", 5, 6, 0xC8A8FF, 0xFFD8F0, 3, {
        {WHO_SIGN, "~ Tonight: the Great Debate! Live on Channel 3 ~"},
        {WHO_GOOSE, "My policy is simple. Gold. Statues. Of me. Everywhere. HONK."},
        {WHO_DUCK, "And MY policy is a ball so big you can see it from your bath! Which I recommend! Baths are wonderful!"},
        {WHO_GOOSE, "A ball is not a policy!"},
        {WHO_DUCK, "Pip! Show him our policy!"},
        {WHO_PIP, "Policy, coming through!"},
        {WHO_GOOSE, "...my PODIUM. You rolled up my podium. HONK!!"} } });
    S.push_back({ "HOT TUB TRUCE", "a little break at the Puddleby Mountain Spa", 8, 5, 0x2A2A6A, 0xFF9ABA, 6, {
        {WHO_SIGN, "~ The Puddleby Mountain Spa. Even candidates need a soak ~"},
        {WHO_DUCK, "Ahhh... I was born for warm water. Some say I invented it. I say it, mostly."},
        {WHO_GOOSE, "...why are YOU here."},
        {WHO_DUCK, "Councillor! A truce! No campaigning in the hot tub. It's the law. I wrote it just now."},
        {WHO_GOOSE, "Fine. Truce. HONK. ...your intern is very good at rolling."},
        {WHO_PIP, "Thank you! I've been practising on the rubber ducks."},
        {WHO_DUCK, "My COUSINS?!"} } });
    S.push_back({ "LAUNCH NIGHT", "meanwhile, on Goose Island", 11, 5, 0x0A0A30, 0x5A3A8A, 7, {
        {WHO_SIGN, "~ Meanwhile, on top-secret Goose Island ~"},
        {WHO_GOOSE, "Behold! The GOOSE-1 rocket! With my solid gold statue on top!"},
        {WHO_GOOSE, "When it lands on the moon, everybody in Puddleby will look up and see ME. Forever. HONK."},
        {WHO_DUCK, "He's putting himself on the MOON?! That's... that's MY kind of idea! How dare he!"},
        {WHO_GOOSE, "Three... two... one... HONK OFF!"},
        {WHO_PIP, "We're going to have to roll up the moon, aren't we."} } });
    S.push_back({ "ELECTION NIGHT", "and the winner is...", 14, 5, 0x1A1050, 0xFF8AC8, 0, {
        {WHO_SIGN, "~ Election night. The votes are in ~"},
        {WHO_DUCK, "Puddleby! The votes have been counted, and the winner is..."},
        {WHO_SIGN, "~ drum roll ~"},
        {WHO_DUCK, "...ME! Obviously! Mayor Duck! For the fourteenth year in a row! OHOHOHO!"},
        {WHO_GOOSE, "Congratulations. HONK. ...the ball was very good."},
        {WHO_DUCK, "Councillor Goose, I hereby name you Deputy Mayor of Balls! And Pip..."},
        {WHO_PIP, "Yes?!"},
        {WHO_DUCK, "...you get TWO stickers."},
        {WHO_PIP, "BEST DAY EVER!!!"},
        {WHO_SIGN, "THE END ~ thank you for rolling! Endless mode has every single thing in it. Keep rolling forever!"} } });
    return S;
}
static const int NSPECIALS = 6;
