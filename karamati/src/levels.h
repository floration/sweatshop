// levels.h - story mode: fifteen places, each with its own stuff, look, music and bit of the plot.
//
// THE STORY: it's election week in Puddleby. Mayor Duck is up against Councillor Goose, who has promised every
// voter a solid gold statue (of himself). Duck has promised something better: the BIGGEST BALL OF STUFF EVER
// ROLLED. His intern, Pip, does the rolling. Goose is not impressed, and keeps turning up to say so.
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
// sky: 0 day 1 space 2 underwater 3 microscope 4 indoors 5 night
// music: 0 swing 1 bossa 2 polka 3 disco 4 calypso 5 chip march 6 waltz 7 space
static std::vector<LevelDef>& levels() {
    static std::vector<LevelDef> L;
    if (!L.empty()) return L;
    L.push_back({ "THE MAYOR'S DESK", "where every great campaign begins", TH_DESK, 0.03f, 0.3f, 5,
        0xE8B070, 0xD89A58, 0xFFE8C8, 0xFFF6E8, 6, 4, 0, false,
        { {WHO_DUCK, "Pip! PIP! Wake up, it's election week!"}, {WHO_PIP, "...five more minutes..."},
          {WHO_DUCK, "Councillor Goose has promised every voter a solid gold statue. Of HIMSELF."}, {WHO_GOOSE, "HONK. It's a very handsome statue."},
          {WHO_DUCK, "So we'll promise something better: the BIGGEST BALL OF STUFF EVER ROLLED!"}, {WHO_DUCK, "Start small. Start with my desk. It's a mess anyway."},
          {WHO_PIP, "Rolling! Rolling! Make it 30 centimetres?"} },
        { {WHO_DUCK, "My desk is CLEAN! For the first time since 1987!"}, {WHO_GOOSE, "A ball of paperclips. Terrifying. I'm shaking. HONK."}, {WHO_DUCK, "To the laboratory! I have a very small idea."} },
        { {WHO_DUCK, "Hmm. That's more of a marble than a ball."}, {WHO_GOOSE, "HONK HONK HONK! (that's goose for 'ha ha ha')"}, {WHO_DUCK, "Again, Pip! With feeling!"} } });
    L.push_back({ "PETRI DISH PARTY", "the germs are having a rave", TH_MICRO, 0.0002f, 0.003f, 6,
        0xFFE0A8, 0xFFC890, 0xC8F0E8, 0xF0FFF8, 1, 3, 3, false,
        { {WHO_DUCK, "Welcome to the Puddleby Science Lab! Everything here is tiny."}, {WHO_DUCK, "Every germ is a voter, Pip. Billions of voters!"},
          {WHO_PIP, "Do germs even vote?"}, {WHO_DUCK, "They will if you stick them to a ball. Shrink-o-ray... GO!"}, {WHO_SIGN, "(you are now 0.2 millimetres tall. try to reach 3 mm)"} },
        { {WHO_DUCK, "Three whole millimetres! The germs are chanting your name!"}, {WHO_GOOSE, "Germs can't vote. I checked. HONK."}, {WHO_DUCK, "Lunchtime! The park is having a picnic."} },
        { {WHO_DUCK, "Still a speck. A lovely speck, but a speck."}, {WHO_PIP, "The water bears were really big..."} } });
    L.push_back({ "PICNIC PANIC", "a nice sunny lunch, until you showed up", TH_PICNIC, 0.05f, 0.8f, 6,
        0x8CE07A, 0xB8F0A0, 0x6EC8FF, 0xFFF0E0, 0, 0, 6, true,
        { {WHO_DUCK, "The Puddleby Annual Picnic! Free sandwiches, free votes!"}, {WHO_GOOSE, "I brought the sandwiches. They have my face on them."},
          {WHO_DUCK, "Pip, roll up the picnic. All of it. The ants too."}, {WHO_PIP, "The ants were here first!"}, {WHO_DUCK, "Then they'll be first on the ball! 80 centimetres!"} },
        { {WHO_DUCK, "Not one crumb left! The ants are furious and also attached!"}, {WHO_GOOSE, "My sandwiches! My beautiful face sandwiches!"}, {WHO_DUCK, "Next stop: a kitchen. Somebody has to do the dishes."} },
        { {WHO_DUCK, "The picnic survived. That's... nice for the picnic."}, {WHO_GOOSE, "HONK! Have a face sandwich, loser."} } });
    L.push_back({ "KITCHEN CATASTROPHE", "grandma's kitchen, before and after", TH_KITCHEN, 0.04f, 1.5f, 7,
        0xF4F0FF, 0xC8D8F0, 0xFFF0E0, 0xFFF8F0, 3, 4, 2, false,
        { {WHO_DUCK, "This is Grandma Gloop's kitchen. She said we could 'tidy up'."}, {WHO_PIP, "Is rolling everything into a ball tidying?"},
          {WHO_DUCK, "It's tidy if nothing is left! Spoons, pots, fridges, GO!"}, {WHO_GOOSE, "Grandma Gloop is voting for me. I fixed her toaster."}, {WHO_DUCK, "Then we'll roll up the toaster! 1.5 metres!"} },
        { {WHO_DUCK, "Spotless! Grandma Gloop is speechless!"}, {WHO_GOOSE, "She's speechless because you rolled up her CHAIR. With her in it. HONK."}, {WHO_DUCK, "She's fine! She waved! Next: the MEGA MARKET!"} },
        { {WHO_DUCK, "The kitchen is still mostly a kitchen. Bad."}, {WHO_PIP, "The fridge was so big..."} } });
    L.push_back({ "THE MEGA MARKET", "hundreds of snacks and nobody at the checkout", TH_MARKET, 0.1f, 8, 12,
        0xF4F4F8, 0xD8E4F0, 0xFFF4E0, 0xFFFAF0, 3, 4, 1, false,
        { {WHO_DUCK, "The Puddleby Mega Market! Eleven aisles! Ninety brands of cereal!"}, {WHO_GOOSE, "I own the cereal aisle. It's all Honk Brand now."},
          {WHO_DUCK, "Pip, it's a big shop. Start with the produce, then do the aisles, then the trolleys..."}, {WHO_PIP, "...then the checkouts? Then the CAR PARK?"},
          {WHO_DUCK, "Now you're thinking like a mayor! Eight metres!"} },
        { {WHO_DUCK, "Eight metres of groceries! That's the whole weekly shop and the shop!"}, {WHO_GOOSE, "You didn't pay for any of that. HONK. I'm telling."}, {WHO_DUCK, "Put it on my tab! Onward, to the toy box!"} },
        { {WHO_DUCK, "We barely got out of the cereal aisle."}, {WHO_GOOSE, "Honk Brand: still on the shelves. Still delicious."} } });
    L.push_back({ "TOY BOX TUMBLE", "the nursery, at full volume", TH_TOY, 0.05f, 2, 8,
        0xB8D8FF, 0xD8E8FF, 0xFFE8F8, 0xFFF4FA, 4, 4, 5, false,
        { {WHO_PIP, "Ooh! Robots! Rubber ducks! Blocks with letters on!"}, {WHO_DUCK, "Focus, Pip. Kids can't vote, but their parents can."},
          {WHO_DUCK, "And every parent wants the nursery tidied. Two metres!"}, {WHO_GOOSE, "The Honkinator action figure is MINE. Limited edition. Do not touch."} },
        { {WHO_DUCK, "Every toy in one place! Parents everywhere are weeping with joy!"}, {WHO_GOOSE, "You rolled up the Honkinator. You MONSTER."}, {WHO_DUCK, "Pack your swimming trunks, Pip. We're going deeper."} },
        { {WHO_PIP, "I got distracted by the bouncy balls."}, {WHO_DUCK, "We ALL got distracted by the bouncy balls."} } });
    L.push_back({ "UNDER THE SEA", "fish, more fish, and one rude submarine", TH_SEA, 0.1f, 30, 9,
        0xF4E0B0, 0xE0C890, 0x2A8AC8, 0x7AD8F0, 7, 2, 4, false,
        { {WHO_DUCK, "Blub blub! Fish don't vote either, but they're VERY persuasive."}, {WHO_PIP, "Can balls even roll underwater?"},
          {WHO_DUCK, "This one can! Start with the shells, then the fish, then the BIG fish."}, {WHO_GOOSE, "I've hired a submarine. It's yellow. It's mine. HONK."},
          {WHO_DUCK, "Then roll up the submarine! Thirty metres!"} },
        { {WHO_DUCK, "The ocean is ours! And slightly emptier!"}, {WHO_GOOSE, "Give me back my submarine!"}, {WHO_DUCK, "Nope! Next: the Nerd-a-Palooza convention!"} },
        { {WHO_DUCK, "The whales are laughing at us, Pip."}, {WHO_PIP, "Whales are really big though."} } });
    L.push_back({ "NERD-A-PALOOZA", "the Puddleby Convention Center, sold out", TH_CON, 0.1f, 25, 10,
        0x8A6AC8, 0xA88AE0, 0x3A2A5A, 0x9A7AD0, 4, 4, 3, false,
        { {WHO_DUCK, "Nerd-a-Palooza! Forty thousand fans in costume! That's a LOT of votes!"}, {WHO_GOOSE, "I'm the guest of honour. I'm signing autographs. Of my statue."},
          {WHO_PIP, "Is that Captain Cosmos?! And Professor Pickle?!"}, {WHO_DUCK, "Roll the merch, roll the booths, roll the giant robot. Twenty-five metres!"} },
        { {WHO_DUCK, "The fans LOVE it! They're cosplaying as the ball!"}, {WHO_GOOSE, "Nobody came to my signing. Not one goose. HONK."}, {WHO_DUCK, "Fresh air next. The farm!"} },
        { {WHO_DUCK, "The giant robot is still standing. Our dignity isn't."}, {WHO_GOOSE, "Who wants an autograph? Anyone? ...anyone?"} } });
    L.push_back({ "BARNYARD BONANZA", "cows, chickens, and a lot of hay", TH_FARM, 0.2f, 40, 9,
        0x9AD86A, 0xC0E890, 0x6EC8FF, 0xFFF4D8, 2, 0, 2, true,
        { {WHO_DUCK, "Old MacDuckle's farm! The farmers decide every election in Puddleby."}, {WHO_GOOSE, "The geese here are my cousins. They'll vote for me. HONK HONK."},
          {WHO_PIP, "The cows look friendly!"}, {WHO_DUCK, "Then they'll love being on the ball! Barn, silo and all. Forty metres!"} },
        { {WHO_DUCK, "That's the whole farm! Moo! Oink! Baa! (that's farmer for 'thank you')"}, {WHO_GOOSE, "You rolled up my cousins!"}, {WHO_DUCK, "They're having a lovely time. Next: the suburbs!"} },
        { {WHO_DUCK, "The barn is still there. And it's judging us."}, {WHO_PIP, "A chicken pecked me."} } });
    L.push_back({ "SUNNY SUBURBIA", "lawns, gnomes and very nervous neighbours", TH_HOOD, 0.3f, 60, 10,
        0x7ACE6A, 0xA8E890, 0x7ACCFF, 0xFFF4E8, 2, 0, 1, true,
        { {WHO_DUCK, "Puddleby Heights. Nice lawns. Nicer voters. Very particular about their gnomes."}, {WHO_GOOSE, "Every gnome on this street has my face painted on it."},
          {WHO_PIP, "That's a lot of gnome faces."}, {WHO_DUCK, "Roll the gnomes, roll the cars, roll the HOUSES. Sixty metres!"} },
        { {WHO_DUCK, "Puddleby Heights is now Puddleby Ball! Property values are soaring!"}, {WHO_GOOSE, "Where's my house? I LIVED there. HONK."}, {WHO_DUCK, "Pip, the museum after dark. Bring a torch."} },
        { {WHO_DUCK, "The neighbours waved. We waved back. Nothing got rolled up."}, {WHO_GOOSE, "Gnome sweet gnome. HONK."} } });
    L.push_back({ "DINO MUSEUM AFTER DARK", "the bones are big and the guard is asleep", TH_DINO, 0.2f, 50, 10,
        0xD8D0C0, 0xB8B0A0, 0x1A1A40, 0x4A4A80, 3, 5, 6, false,
        { {WHO_DUCK, "The Puddleby Natural History Museum. Closed. Very closed."}, {WHO_PIP, "Are we allowed in here?"},
          {WHO_DUCK, "I'm the mayor! I have a key! ...somewhere."}, {WHO_GOOSE, "I'm donating a gold statue of myself to the museum. It goes next to the T-REX."},
          {WHO_DUCK, "Then the T-rex is going on the ball. Fifty metres, quietly!"} },
        { {WHO_DUCK, "The museum is now one exhibit: THE BALL. Admission is free!"}, {WHO_GOOSE, "That T-rex was on LOAN!"}, {WHO_DUCK, "Sun's coming up. To the beach!"} },
        { {WHO_DUCK, "The guard woke up. RUN, PIP."}, {WHO_PIP, "Balls can't run!"} } });
    L.push_back({ "BEACH BASH", "sun, sand and suspiciously many seagulls", TH_BEACH, 0.2f, 100, 10,
        0xF4DCA0, 0xFFE8B8, 0x5AC8FF, 0xFFF0D0, 5, 0, 4, false,
        { {WHO_DUCK, "Puddleby Beach! Last stop before election day!"}, {WHO_GOOSE, "I've built a sandcastle of myself. It's six metres tall. Please admire it."},
          {WHO_PIP, "The seagulls keep looking at my lunch."}, {WHO_DUCK, "Roll the towels, roll the huts, roll the boats! A hundred metres!"} },
        { {WHO_DUCK, "The beach is now a ball! The sea looks so much bigger now!"}, {WHO_GOOSE, "My SANDCASTLE! It took me all morning!"}, {WHO_DUCK, "Election rally at the theme park! Everyone will be there!"} },
        { {WHO_DUCK, "Sandy, tired and only a bit bigger."}, {WHO_GOOSE, "Behold my sandcastle! HONK!"} } });
    L.push_back({ "WONKY WONDERLAND", "the theme park, on election rally day", TH_PARK, 1, 300, 12,
        0xFFD8E8, 0xFFF0C0, 0x7AB8FF, 0xFFE8F4, 0, 0, 5, true,
        { {WHO_DUCK, "The big election rally! Rides! Corn dogs! VOTERS!"}, {WHO_GOOSE, "I've rented the whole park. There's a Goose Coaster. It only goes up."},
          {WHO_PIP, "Can I go on the teacups?"}, {WHO_DUCK, "You can ROLL UP the teacups! And the coaster! Three hundred metres!"} },
        { {WHO_DUCK, "The whole park, in one ball! It's the best ride ever!"}, {WHO_GOOSE, "My coaster! It never even reached the top!"}, {WHO_DUCK, "Pip. It's time. The city."} },
        { {WHO_DUCK, "We spent too long on the teacups."}, {WHO_PIP, "I'm so dizzy."} } });
    L.push_back({ "BIG CITY RUSH", "downtown Puddleby, the night before the vote", TH_CITY, 2, 800, 13,
        0x9A98B0, 0xB8B6C8, 0x5A6AC8, 0xFFC8A8, 8, 0, 3, false,
        { {WHO_DUCK, "Downtown Puddleby! Ten thousand voters live right here!"}, {WHO_GOOSE, "I've put up a billboard of myself on every building. HONK."},
          {WHO_PIP, "The buildings are SO tall."}, {WHO_DUCK, "Not for long! Taxis, towers, the bridge, the lot! Two kilometres!"} },
        { {WHO_DUCK, "The whole city in one ball! The polls are closing... and..."}, {WHO_GOOSE, "Wait. If everyone is on the ball... who's voting?"},
          {WHO_DUCK, "...ah."}, {WHO_PIP, "Um. Mayor? There's one thing bigger than the city."}, {WHO_DUCK, "The MOON, Pip. We're going to the MOON."} },
        { {WHO_DUCK, "Puddleby still has buildings in it. Embarrassing."}, {WHO_GOOSE, "Honk if you love traffic!"} } });
    L.push_back({ "THE MOON AND BEYOND", "the final campaign promise", TH_SPACE, 300, 12000000, 15,
        0xB8B8C8, 0xD0D0E0, 0x0A0820, 0x3A2A6A, 9, 1, 7, false,
        { {WHO_DUCK, "This is it, Pip. The BIGGEST BALL OF STUFF EVER ROLLED."}, {WHO_GOOSE, "I've put a gold statue of myself on the moon. You'll never top that. HONK."},
          {WHO_PIP, "We're going to roll up the moon, aren't we."}, {WHO_DUCK, "The moon, the planets, the statue, ALL OF IT! Twelve thousand kilometres!"} },
        { {WHO_DUCK, "WE DID IT! The biggest ball EVER! Visible from every voting booth in the galaxy!"}, {WHO_GOOSE, "...fine. FINE. It's a very good ball. You have my vote."},
          {WHO_DUCK, "Councillor Goose! You'll be my Deputy Mayor of Balls!"}, {WHO_GOOSE, "HONK! (that means yes)"}, {WHO_PIP, "So... what do we roll up next?"},
          {WHO_SIGN, "THE END. (endless mode now has every single thing in it. keep rolling forever!)"} },
        { {WHO_DUCK, "So close! The moon is still up there, mocking us."}, {WHO_GOOSE, "My statue still stands! HONK HONK!"} } });
    return L;
}
static const int NLEVELS = 15;
