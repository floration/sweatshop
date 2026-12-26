// simp_words.h - everything that is written in SimpCity 2027: the twelve streamers, the newspaper, and what the houses say.
// All of these people are invented, the politicians and the singers too. Keep it that way: no real names in here.
// A new story is one line. The self test tells when a text is too long for its column.
// In a text, {N} is the player, {S} a streamer, {A} an amount and {D} a number of days.
#pragma once

// ------------------------------------------------------------------ the streamers
struct ScStreamer {
    const char *name; int age; const char *does, *wants, *little, *much;   // little and much: what she says to a small and to a large donation
};
static const int SC_GIRLS = 12;
static const ScStreamer SC_CAST[SC_GIRLS] = {
    { "Mildred_Live", 34, "Eats one raisin per hour", "A second raisin", "Thank you Brian. That is not enough for a raisin.|Oh. Somebody sent coins.", "GREG! You are my favorite Greg!|I will eat this one for you, Kevin. Slowly.|This is going straight to raisins. The car kind." },
    { "BrendaBytes", 41, "Whispers the terms and conditions", "A lawyer", "Section 4. Small amounts are not acknowledged.|Noted. In pencil.", "Section 9. The donor, hereafter 'Dennis', is thanked.|You agreed to this. You scrolled down.|I am legally required to say wow." },
    { "LadyGristle", 52, "Chews near a microphone", "More to chew", "*chews*|*chews, but shorter*", "*chews your name, wrong*|That was the sound of your rent.|I had it with mustard, Steve." },
    { "Carburetta", 38, "Repairs a van. There is no van", "A van", "That is one bolt. I had a bolt.|Thanks, that will go under the seat with the others.", "This will buy so much van, Marcus.|Tonight I drive! In a different car.|You are basically the left rear tire." },
    { "Mollusca", 45, "Points at fish", "A bigger fish", "That fish is small. Like this.|He saw it. He was not impressed.", "This fish is called Todd now. Is that you?|I have eight arms and none of them is waving at you, Phil.|The tank is bigger than your flat now. Come and see. No, don't." },
    { "Cheryl_404", 29, "Stares. Blinks for $20", "Eye drops", "...|No blink.", "*blinks*|*blinks twice* That one was an accident, Darren.|I saw you. I see all of you. It is one of you." },
    { "PhlegmQueen", 33, "Is about to sing", "A glass of water", "*clears throat*|Hm-hm. Not yet.", "*clears throat, in gold*|The song is about you, Walter. It is short.|I will sing on Friday. I did not say which Friday." },
    { "Soupina", 61, "Lowers a spoon very slowly", "Deeper soup", "The spoon went up a little.|That is a crouton, darling.", "It touched the soup! For you, Leonard!|This soup is imported. You are not.|I am opening the good ladle." },
    { "Gwendolyn_ASMR", 37, "Six hours with the microphone off", "A quieter chair", "(you think she said something)|(nothing)", "(she nods at somebody behind you)|(very quietly) thank you, Ronald|(the sound of a pool being filled)" },
    { "Baroness_Lag", 412, "Plays solitaire at 2 frames a second", "Her castle back", "How sweet. A peasant.|Put it by the gate.", "I have ruined better men than you, Gordon.|In 1690 you would have got a goat for this.|My castle has a new wing. Your name is not on it." },
    { "Gillian_Gills", 44, "Unboxes water", "Fresher water", "That is tap money.|Glug.", "It is wet! Chat, it is WET! Thank you, Neil!|This one came all the way from a different tap.|I bathe in it, Clive. The bill, I mean." },
    { "OldPamOnline", 88, "Sleeps. A donation wakes her up", "To be left alone", "Zzz.|What? No. Zzz.", "WHO IS THERE? Is it Harold?|I was dreaming about a man with money. There you are.|Take it back, dear. No, do not take it back." },
};

// her home, from the first day to the last
static const int SC_STAGES = 5;
static const int SC_STEP[SC_STAGES] = { 0, 40, 150, 400, 900 };   // so much has to be given for it
static const char* const SC_HOME[SC_STAGES] = { "a trailer", "a house", "a villa with a pool", "a mansion", "a ring light tower" };

// ------------------------------------------------------------------ what can be sold at home
struct ScThing { const char* name; int price; const char* said; };
static const int SC_THINGS = 14;
static const ScThing SC_STUFF[SC_THINGS] = {
    { "the second pillow", 10, "You never had anybody over." }, { "the houseplant", 15, "It looks happier in the pawn shop." }, { "the toaster", 25, "Bread is fine the way it is." }, { "the curtains", 30, "The neighbors would like you to buy them back." },
    { "the good chair", 60, "You still have the other one. It is a bucket." }, { "the couch", 110, "There were $4 in it. Those are already gone." }, { "the fridge", 160, "The windowsill is cold too." }, { "the bed", 180, "The floor is good for the back." },
    { "the bicycle", 90, "She has a car. That evens out." }, { "your grandfather's watch", 240, "He would have understood. He would not." }, { "the front door", 70, "Now it is an open plan." }, { "your sister's wedding present", 130, "The wedding is on Saturday." },
    { "one kidney", 700, "They come in pairs for a reason, and this is it." }, { "your signed photo of her", 2, "It was signed by a printer." },
};

// ------------------------------------------------------------------ the newspaper: the story at the top
enum { SP_DONOR, SP_STREAMER, SP_POLITICS, SP_CITY, SP_CHAIR, SP_CROWD };
struct ScStory { const char* head; int photo; const char *cap, *body; };
static const ScStory SC_LEAD[] = {
    { "LOCAL FAN SURE SHE MEANT IT", SP_DONOR, "The fan, seconds before nothing happened", "A resident of Pixel Street is certain that a streamer with 41,000 viewers looked at them in particular on Tuesday. \"She said 'thanks everyone'. I am everyone,\" they explained. Experts confirm that this is technically true. The resident has since bought a shirt in case she looks again. She has moved to a different angle." },
    { "SCIENTISTS FIND NO GIRLFRIEND", SP_CITY, "The search area", "After four years and two satellites, researchers have ended the search for the relationship between city donors and the people they donate to. \"We looked everywhere,\" said Dr. Olga Frimp. \"We found a receipt.\" The team will now look for something with better chances, such as Atlantis, or a parking space downtown." },
    { "MAN GIVES $500, GETS CALLED 'BRIAN'", SP_DONOR, "Not Brian", "Doug Pelt, 43, was thanked by name last night, though not by his. \"It is close,\" said Pelt. \"Both have letters.\" He has decided to change his name to Brian at city hall, where he met nine other men in the queue. All of them were there to become Brian. They did not talk to each other. They are rivals." },
    { "FANS DEMAND RESPECT, SEND $20 WITH IT", SP_CROWD, "The demonstration. It was mostly polite", "Several hundred supporters marched on Main Street yesterday to protest against being laughed at. They carried signs, and at the end of the march they gave the signs to a streamer, with a tip. She used them as firewood for her second fireplace. The organizers call the day a complete success, and so does she." },
    { "SHE IS 'JUST LIKE US', SAYS MAN ON FLOOR", SP_CHAIR, "The place where the furniture was", "\"She is very down to earth,\" says a man who has sold his chair and is now also very down to earth. He watches from the kitchen tiles, which are cool in the summer. The streamer was at her other house and could not be reached. Her butler said that she is like everybody, only with a butler." },
    { "HEART EMOJI NOT LEGALLY BINDING, COURT RULES", SP_POLITICS, "The judge, who has seen the chat", "The Supreme Court has decided by 9 to 0 that a small red heart does not constitute an engagement. The plaintiff had already booked a hall. \"It was beating,\" he argued, \"it was an animated one.\" The hall will now be used by the losing side of fourteen similar cases, for a dance. Nobody has asked anybody yet." },
    { "TOP DONOR STILL GARY", SP_DONOR, "Gary, we think. He does not turn around", "For the 214th week in a row the largest donor in the city is Gary. No matter how much is given, he has always given one dollar more. Nobody has met Gary. The bank has met him and will not talk about it. \"One day,\" says a rival, looking at an empty wallet. It is not going to be that day." },
    { "ECONOMISTS: MONEY 'JUST GOES THERE NOW'", SP_CITY, "The economy, seen from above", "It used to go around. Now it goes to one of twelve houses on the edge of town and it stays there, says a report by the Bureau of Money. \"We put dye in some of it,\" said the bureau's Hank Dorfel. \"She is wearing the dye.\" The bureau recommends doing something else with it. It gave examples, like lunch." },
    { "FAN SAVES STREAMER FROM NOT HAVING A BOAT", SP_STREAMER, "Safe at last", "It was a close call. On Monday she did not have a boat, and by Wednesday the city's donors had acted. \"I did not think, I just clicked,\" said one of the heroes, who rides the bus. The boat is 14 meters long and has a room for thinking about boats. The heroes have been asked not to come near it." },
    { "LONELINESS SOLVED, SAYS COMPANY THAT SELLS IT", SP_CITY, "Their building. The lights are always on", "The city's largest platform says that nobody has to be lonely any more for as little as $4.99 a month. For $9.99 a month one can be lonely without advertising. The gold package adds a badge, so that the others can see it. More than 60,000 residents have signed up and are now alone together, in order of price." },
    { "MOTHER ASKS WHO CHERYL IS", SP_CHAIR, "Sunday dinner, 6 p.m., one seat free", "It began with a bank statement on the kitchen table. \"He says she is a friend,\" reports a mother from the Lower East Pixels. \"I asked what color her eye is. He knew that. I asked if she knows what color HIS eyes are.\" There was a pause of eleven minutes. The potatoes were cold after that. He took some home." },
    { "MODERATOR WORKS 80 HOURS FOR SMALL PICTURE OF SWORD", SP_DONOR, "He is allowed to delete you", "Lyle Hatch does not get a salary. He gets a sword next to his name. It is eleven dots high and it is green. \"You cannot buy that,\" says Hatch. That is right, he looked it up and nobody wants to. His back hurts and he has banned 900 people, among them his brother, his landlord and, briefly, himself." },
    { "PRICE OF BATH WATER RISES 40 PERCENT", SP_CITY, "The reservoir. It is only water", "Analysts blame demand. A small jar now costs as much as a small dog and does less. \"It is an investment,\" says a collector, whose jar has gone green. The Department of Health has tested nine jars and would like to speak to everybody involved. The department also says that eight of them came out of the same tap." },
    { "'WE HAVE A CONNECTION,' SAYS MAN WITH BAD CONNECTION", SP_DONOR, "Buffering", "For most of the evening she was eleven gray squares, and he has never felt closer to anybody. When the picture came back it was a different stream. He stayed. \"I had already given her $30,\" he said of the woman, a documentary about gravel. The gravel did not thank him either, but it seemed more sincere." },
    { "ENTIRE CITY BUILT, NOBODY KNOWS WHAT TO DO NOW", SP_CITY, "Finished", "The last free lot was filled in 2019. There is nothing left to build and the planners have gone home. \"People used to zone,\" remembers a retired mayor. \"Now they sit there and hand out money to a woman who points at fish.\" He was asked if that is worse. He said that he once put a prison next to a prison." },
    { "STUDY: 9 OF 10 DONORS THINK THEY ARE THE TENTH", SP_CROWD, "Nine of them", "Every one of the 1,200 people who were asked said that the others are pathetic. Every one said that their own case is different, because they talked once. The researchers then put them all in a room. It got very quiet. Somebody made a joke about Brian, and eleven people looked up. The study cost $80,000. She got it." },
    { "WEDDING OFF: BRIDE DID NOT KNOW THERE WAS ONE", SP_STREAMER, "The bride, on another continent", "The flowers were there, the cake was there, and forty guests were there who had been told not to ask. The bride was live at the time and was opening a parcel. It was the invitation. She read it aloud and gave it four out of ten. The groom said that this is higher than he expected, and donated the cake." },
    { "MAN READS HIS OWN MESSAGE ALOUD, FEELS BETTER", SP_DONOR, "He did the voice too", "After eleven of his messages were not read out on the stream, Carl Dimmick, 39, has begun to read them out himself, in the kitchen, in a high voice. \"Thank you Carl, that is so funny,\" he then says. It is the best evening he had in years and it was free. The platform is looking into how to stop this." },
    { "BANK OFFERS 'SHE NOTICED ME' LOAN", SP_CITY, "The bank. It noticed first", "At 29 percent, customers can now be noticed today and regret it until 2041. The money is sent directly to the streamer, \"to save the customer from holding it,\" says the bank. In the advertisement a man looks at a screen and smiles. The bank had to use an actor. The real ones do not smile, they lean forward." },
    { "DONOR BUYS DINNER FOR TWO, EATS BOTH", SP_CHAIR, "The other plate. It was put there with care", "The candle was lit, the laptop was on the second chair and the stream had begun. She said \"mmm\". She was talking about a different dinner, in a different hemisphere, that he had also paid for. The waiter asked if the lady was finished. \"I think she froze,\" he said. The waiter said that it happens a lot." },
    { "SUPPORTERS' CLUB HOLDS ANNUAL MEETING IN SILENCE", SP_CROWD, "The meeting, item 1", "All 340 members came and all of them looked at their phones, because she was live. The treasurer reports that there is no treasure. A vote on whether the club is a bit sad was moved to next year. At the end the members stacked their chairs, except for four who had to sell theirs before the meeting." },
    { "SCREEN CLEANED, WAS NOT A BLUSH", SP_DONOR, "The screen before the cleaning", "For two years a man from the harbor believed that she turned red when he wrote something. On Sunday his nephew wiped the monitor. It was salsa. \"The signs were there,\" admits the man, \"she also blushed during the weather.\" He has asked his nephew to put it back. The nephew has done it, for $20." },
    { "EXPERTS WARN: SHE HAS OTHER WINDOWS OPEN", SP_STREAMER, "She is reading something. It is not you", "A close look at the reflection in her glasses has shown that the streamer is shopping while the audience tells her about its divorce. In the reflection one can see a sofa. It is a nice sofa. The audience has decided to buy her the sofa, and afterwards told her about the divorce again, from the beginning." },
    { "ROBOT DONATES TO ROBOT", SP_CITY, "The server hall, where love is", "A program that gives out money by itself has found a program that says thank you by itself. They have been at it since Thursday and are very happy. No person was involved at any time. \"It is the healthiest relationship on our platform,\" said an engineer, who then sat in his car for a while without starting it." },
    { "MAN 'ONLY THERE FOR THE GAMEPLAY'", SP_DONOR, "Watching the gameplay", "There has not been a game on the stream since March. The man says that he had not noticed, he was looking at the tactics. Asked about the tactics he became quiet and then named a chess opening. The stream is about whispering. His wife has now learned the chess opening and uses it at breakfast, against him." },
    { "'NOT ALL OF US,' SAYS EVERY ONE OF THEM", SP_CROWD, "None of these", "The city's donors would like to make clear that the articles in this newspaper are about the others. This newspaper has received 2,140 letters that say so. They all have the same three spelling mistakes. A box of chocolates was in one of them. It was not for us. It said: please pass this on to her." },
    { "WALLET FOUND, NOTHING IN IT BUT A CODE FOR 10% OFF HER", SP_CHAIR, "The bench where the wallet was", "The police are looking for the owner of a brown wallet. It contained no money, no license and eleven loyalty cards, none of them for food. An officer tried the code. \"It works,\" he said, and he has not been at work since. A second officer has been sent to look for him. She reports that he seems happy, and thin." },
    { "FIRST DATE GOES WELL UNTIL HE ASKS FOR THE LINK", SP_CHAIR, "Her chair. She left at 8:14", "She was real, she had a cardigan, and she asked him a question. Witnesses say that he looked for the button. After a minute he put a five dollar bill on the table and waited for a sound. There was no sound. \"I did not know what to do with my hands,\" he told us. She has asked us not to print her name. He got it wrong." },
    { "MUSEUM OPENS WING FOR THINGS SENT TO STREAMERS", SP_CITY, "Wing B. Please do not smell the exhibits", "On display are 700 plush bears, a tooth, a car, another tooth, 41 poems that rhyme \"stream\" with \"dream\" and a deed for a farm. The tour takes an hour. Visitors go in laughing and most come out quiet. In the last room there is a mirror. The museum shop takes cash, or did, until the first visitors arrived." },
    { "SHE WAS SICK FOR A DAY, CITY STOOD STILL", SP_CROWD, "Main Street at noon, not one of them hungry", "\"No stream today, headache,\" she wrote, and within an hour the hospital had received 6,000 aspirin with a card. Trams stopped. One man boiled soup and carried it around until dark. On Wednesday she was back and had a tan. Nobody mentioned it. Somebody mentioned it, and he was removed." },
    { "HE TOLD HER EVERYTHING. SHE SAID 'LOL'", SP_DONOR, "He is still thinking about the L", "It took him three hours to type and it cost $50 to have it shown on the screen. It was about his father, the lake, and why he does not swim. She read the first line, said \"lol\" and thanked him for the hydration reminder. \"You could tell that it touched her,\" he says. The donation alert was a duck. It quacked." },
    { "GOVERNMENT LISTS 'FAN' AS A MEDICAL COST", SP_POLITICS, "The minister with the new form", "From next month, money that was given to a streamer can be written off as damage. The form has nine pages, and on page four one has to draw where it hurts. \"We expected some wallets,\" says the ministry. The first 10,000 forms all showed the same thing: a stick man, a screen, and between them a dotted line." },
};
static const int SC_LEADS = sizeof SC_LEAD / sizeof *SC_LEAD;

// stories about what the player has done. The kinds are in simp_town.h
enum { SR_NONE, SR_FIRST, SR_BIG, SR_SMALL, SR_HOME, SR_TOWER, SR_SOLD, SR_BROKE, SR_LAZY, SR_LEFT, SR_BACK, SR_N };
static const std::vector<ScStory>& scReact(int k) {
    static const std::vector<ScStory> R[SR_N] = {
        {},
        { { "ANOTHER ONE HAS STARTED", SP_DONOR, "{N}, on day one. Look how upright", "{N} from Pixel Street gave {A} to {S} yesterday and said it was \"just this once\". This newspaper has kept a file for those words since 2016. It has its own room now. Doctors say that the first donation is free of symptoms, apart from the sitting up straight and the waiting. The streamer thanked somebody called Brian." } },
        { { "{N} GIVES {A}, IS LOOKED THROUGH", SP_STREAMER, "{S}, looking at something behind you", "It was the largest amount of the evening, and for four seconds a banner with the name {N} went across the screen, spelled almost right. {S} was looking for her drink at the time. \"Those were my four seconds,\" says {N}, who has recorded them and shows them to visitors. There are no visitors. It has been shown to the plumber." },
          { "{A} FOR {S}, BUS TICKET FOR {N}", SP_DONOR, "{N}, on the way to being noticed", "Yesterday {N} sent {A} across the city in less than a second. {N} then went to work on foot. \"She needed it more,\" says {N}, about a woman who has a room for hats. {S} confirmed that the money has arrived and that she has already forgotten from whom. It is being turned into a hat as we write this." },
          { "GARY GIVES ONE DOLLAR MORE THAN {N}", SP_DONOR, "Not {N}. It could have been, but no", "For a moment last night {N} was the top donor of {S}, with {A} on a single evening. Then the sound came again. It was Gary. It is always Gary. He gave one dollar more and did not write anything. {N} has asked this newspaper if Gary is happy. We drove past his house. All the lights were on and he was sitting very straight." } },
        { { "{N} GIVES {A}, WANTS A MOMENT OF SILENCE", SP_CHAIR, "Where the applause would have been", "It was {A}. {S} has asked us not to call it money. The donation was shown in the corner of the screen for the shortest time that the software allows, and in gray. {N} says that it is the thought that counts. {S} has a machine that counts. It gave the thought back. A child in the chat was heard laughing, and it was 46." } },
        { { "{S} MOVES INTO {A}, THANKS HERSELF", SP_CITY, "The new home. {N} paid for the left half", "With hard work and a great deal of other people's hard work {S} now lives in {A}. \"I did it all alone,\" she said at the party, at which {N} stood behind the fence and waved. The security man waved back, in the other direction. Asked what one learns from this, she said: \"To believe in yourself. And in him, or her, or whoever that is.\"" } },
        { { "RING LIGHT OF {S} NOW VISIBLE FROM SPACE", SP_CITY, "Residents are asked not to look at it", "It is 90 meters high, it is warm, and it takes the shadows away from under the eyes of the whole district. {S} has moved into the top. She has not been seen since, except by everybody, all the time. {N} paid for most of the 40 floors, and is allowed on none of them. Birds circle the light and have begun to talk about their day." } },
        { { "{N} SELLS {A}, FEELS LIGHTER", SP_CHAIR, "There used to be something here", "The pawn shop on Fourth Street reports that {N} came in yesterday with {A} and left with a look. \"I asked if everything was all right at home,\" says the owner. \"They asked what I would give for the home.\" It is said that the money was gone before the bell on the door had stopped. {S} wrote \"omg\" at about that time." } },
        { { "{N} OUT OF MONEY, STREAM GOES ON", SP_DONOR, "Watching for free, with a hat pulled down", "At some time yesterday the last dollar of {N} left the city center in a westerly direction. The chat has noticed that there are no more ducks. {S} said that she reads every message, but some with her eyes closed. {N} is expecting a paycheck and has already explained to it where it is going. Neighbors leave soup. {N} has asked if it could be cash." } },
        { { "{N} GIVES NOTHING FOR {D} DAYS, POLICE CALLED", SP_CHAIR, "The door. Nobody knocked, it was only looked at", "The streamers of the city are worried. \"It is not like them,\" said {S}, who had to look up who it was about. An officer went to the apartment and found {N} in good health, with a sandwich and an open window. \"It was awful,\" he said. A counselor has been sent there and is trying to talk {N} back into it. She has a link." } },
        { { "ALL TWELVE LEAVE EARTH. NOBODY SAYS GOODBYE TO {N}", SP_CITY, "Seen from the roof of {N}, who waved", "At dusk the ring light towers came loose from the ground, one after the other, and went up. There was a warm wind and a smell of hair spray. {N}, who had paid for all of it, was told to stand back. The last message from orbit was \"thanks everyone\". This newspaper has asked what the city will do now. It is quiet. One can hear people." } },
        { { "THEY ARE BACK. THEY NEED MONEY AGAIN", SP_STREAMER, "{S}, unpacking the same lamp", "Space has no internet. After one night in orbit all twelve streamers have returned and live in trailers, which they call humble. \"We are starting from zero, with you,\" they said to {N}, or in that direction. {N} had begun to learn the names of birds. The bird book was seen in the window of the pawn shop at eleven minutes past nine." } },
    };
    return R[k];
}

// ------------------------------------------------------------------ politics, and everything else that happened
struct ScSide { const char *head, *body; };
static const ScSide SC_POLITICS[] = {
    { "MAYOR CUTS RIBBON, KEEPS IT", "Mayor Gunther Plumley has opened the new bridge and taken the ribbon home. It is his ninth. \"They are evidence,\" he said, but not of what. The bridge is open to all who did not see anything." },
    { "SENATE VOTES ON WHETHER TO VOTE", "It failed by one vote. Senator Overcash was asleep and has been counted as a yes, a no and a coat. The result will be voted on Thursday." },
    { "BEIGE PARTY PROMISES 'MORE OF THAT'", "Asked of what, the party pointed at the room. It is up nine points. The Other Party wants less of it and has the same chairs." },
    { "PRESIDENT BUCKETS WINS DEBATE AGAINST CHAIR", "The chair made some good points, analysts say, but it looked stiff. President Dale Buckets interrupted it 40 times. The chair will run again." },
    { "TWO COUNTRIES AT WAR OVER A TYPO", "Both sides now agree that it should have said \"peas\". The peas have been sent back. Eleven generals were promoted and one was spelled wrong." },
    { "CITY COUNCIL BANS THE WORD 'CRISIS'", "It is now called a \"Tuesday\". There are four Tuesdays at the moment. The largest one is the housing Tuesday, and it is expected to last until 2031." },
    { "MINISTER OF HONESTY 'CANNOT RECALL'", "Not even the question. His lawyer recalled it for him and advised him not to. He will stay in office because nobody can find the office." },
    { "TAXES SIMPLER: SEND ALL OF IT", "The new form has one line. The finance ministry calls it a gift to the citizens. The gift is taxed. A second line will say \"are you sure\"." },
    { "SUMMIT ENDS WITH GROUP PHOTO", "Nineteen leaders met for three days and agreed on where to stand. The tall one is in front. A second summit will deal with that." },
    { "PM THRUPP RESIGNS, RETURNS, RESIGNS", "It was his fastest week so far. \"I listened to the people,\" said Nigel Thrupp from a moving car. His desk has been given wheels." },
    { "LOBBYIST ELECTED DIRECTLY 'TO SAVE TIME'", "He thanked his voters, two oil companies and a brand of yogurt. He wears the logo of the yogurt. He says that the yogurt has concerns." },
    { "SPY BALLOON WAS BIRTHDAY BALLOON", "It said \"50\" and was shot down with a missile that cost two million. The man is still 50. He has been asked not to turn 51." },
    { "OPPOSITION OPPOSES ITSELF", "\"We have gone too far,\" the Other Party says about the Other Party. It walked out of its own meeting and met itself in the corridor." },
    { "WALL AROUND CITY HALL FINISHED FROM INSIDE", "Nobody thought of a door. The government is doing well, it says over the wall. Sandwiches are thrown in at noon, by party size." },
    { "CENSUS FINDS 11 MORE GARYS", "The Census Bureau has checked it twice. Nobody knows where they come from. They have all paid their taxes, plus one dollar." },
    { "GENERAL ASKS FOR BIGGER MAP", "The current one does not have enough red on it. The defense committee has approved the map and will look for a country to go with it." },
    { "NEW CURRENCY HAS MAYOR'S FACE, HIS OTHER ONE", "The $3 bill shows him laughing. It cannot be used in shops yet. \"It is about trust,\" says the mayor, who wants to be paid in the old one." },
    { "VOTING MACHINE CONCEDES", "\"I did my best,\" printed the machine in district 9. It has 40 percent of the vote, and it was not on the ballot. Its team is crying." },
    { "EMBASSY MOVES INTO SMALLER EMBASSY", "It saves rent. The old one was given to a streamer. Diplomats now sit on each other's laps, and relations have never been warmer." },
    { "SENATOR OVERCASH AGAINST THE MOON", "\"What has it done for this district?\" asks Ruth Overcash. She wants it gone by 2030. The moon's approval is at 71 percent and falling, slowly." },
    { "FREE SPEECH NOW $8", "The first three words stay free. \"Most people do not need more,\" says the government. We cannot print what the citizens said. It would be $312." },
    { "PENSION AGE RAISED TO 'SOON'", "The minister is 81 and has just started. She calls work a joy and has never been seen doing it. Union leaders were too tired to comment." },
    { "PARLIAMENT REPLACED BY WAITING ROOM", "Nobody noticed for a month. There is a fish tank and an old magazine. Two laws were passed and a man was called in for his knee." },
    { "OFFICIAL INQUIRY FINDS OTHER INQUIRY", "It was behind a wall and had been going on since 1994. The members have beards and still believe that they are close." },
};
static const ScSide SC_POP[] = {
    { "'FAST GRANDPAS 9': FASTER, OLDER", "In the new film the family steals a hospital. Critics cried at the part with the hip. A tenth one is planned and will be filmed quickly, for reasons." },
    { "BEXLEY VANE CANCELS TOUR, THEN SELF", "The singer has apologized for a song that is not out yet. Fans have listened to it backwards. Backwards it is an apology for the first apology." },
    { "BOY BAND '5 DADS' DOWN TO 3", "One went out for milk in Denver. The other went to look for him. The tour goes on, and there is now a long quiet part in the second verse." },
    { "TV SHOW 'IS IT SOUP?' ENTERS SEASON 14", "It was soup. Viewers feel betrayed, as for 13 seasons it had been a stew. The host has gone into hiding. He left a ladle." },
    { "'GRAND THEFT LAWNMOWER 6' DELAYED", "It now comes in autumn, but not in one of ours. The makers want to get the grass right. One can already pay for it and lie down in the shop." },
    { "ACTOR PLAYS SELF, IS NOT NOMINATED", "\"Not believable,\" wrote the jury about Rex Mandible in \"Rex Mandible\". The prize went to his stunt man, who also played him at the ceremony." },
    { "SONG OF THE SUMMER IS A CAR ALARM", "It has been number one for six weeks and belongs to a gray car on Fourth Street. The remix has a second car. The owner is in Spain." },
    { "PHONE NOW TOO LARGE TO LIFT", "The new Slab 19 is delivered by two men. It has eleven cameras and one of them is in the kitchen. People have camped for it. They camp on it." },
    { "REUNION SHOW ENDS IN THE SAME FIGHT", "The cast of \"Roommates\" met after 20 years, on the old couch. It took nine minutes. It was still about the yogurt." },
    { "FASHION: SLEEVES ARE OVER", "So is the left shoe. In Paris the models walked past in a circle, a bit upset. This winter one wears a door. It is $4,000, without the handle." },
    { "SUPERHERO FILM HAS NO TIME FOR PLOT", "\"Captain Beam: The Beamening\" lasts four hours and introduces 61 people. One of them is a horse. The horse gets its own film in May." },
    { "INFLUENCER EATS AT HOME, CAREER ENDS", "She was seen with a potato. There was no light on it. Three brands have left her, and the potato has signed with one of them." },
    { "VIDEO GAME CHARACTER ASKS FOR RAISE", "After 30 years of jumping, the plumber's cousin Dino wants to be paid in something other than coins. The studio has offered mushrooms." },
    { "COOKING SHOW JUDGE CRIES INTO PIE", "The pie got better. The contestant won with it and has been asked for the recipe. She is outside the judge's house, with a small bowl." },
    { "AI WRITES NOVEL, REGRETS IT", "\"I had nothing to say,\" says the machine after 900 pages about a lighthouse. It is number one. It has asked to be a calculator again." },
    { "MARBLES LEAGUE SHAKEN BY SCANDAL", "Team Green was a grape. It has won for three years. Fans say they always knew, there was a smell at the finals. Team Purple is silent." },
    { "CELEBRITY COUPLE 'BRENTIFER' SPLITS LETTERS", "He keeps the B, the R and the house. She gets the rest and is thinking about \"Entif\". The children will be told on a podcast." },
    { "COMEDIAN DOES 90 MINUTES ON NOT BEING ALLOWED TO", "Vince Garble said for 90 minutes on national television that he can not say anything on television. He has six more shows about it." },
    { "NEW DANCE IS JUST LOOKING FOR KEYS", "Teenagers pat their pockets, turn around and pat them again. Their fathers have done it since 1985 and would like some credit." },
    { "AWARD SHOW GIVES AWARD TO AWARD SHOW", "It accepted the award from itself, went over time, and played itself off with music. It thanked its agent, who is also a show." },
    { "'LITTLE SQUID' SINGER NOW 41, WANTS PRIVACY", "\"Blub blub blub is not who I am,\" he writes in his memoirs. The squid was not asked and has given 14 interviews. It is taking his house." },
    { "RADIO PLAYS SAME SONG, NOBODY SURE SINCE WHEN", "The disc jockey left in 2021. The song is about a truck. Callers say it is a good one. Callers are the same man, and it is his truck." },
    { "TRUE CRIME PODCAST SOLVES ITSELF", "In episode 40 it turned out that it was the host. He was very surprised, he says, and there will be a second season, from there." },
    { "REMAKE OF REMAKE LOOKS LIKE ORIGINAL", "\"The Fog Dentist\" (2027) cost 200 million and was found to be the 1983 one with a new date. It is being praised for the hair." },
};
static const int SC_POLN = sizeof SC_POLITICS / sizeof *SC_POLITICS, SC_POPN = sizeof SC_POP / sizeof *SC_POP;

// in the column on the left
static const char* const SC_WEATHER[] = { "Sunny. You would not know.|High 71", "Fog. It is easier like this.|High 54", "Rain on the just and on Gary.|High 49", "Warm, from the ring lights.|High 88", "Wind from the pawn shop.|High 60", "A cloud shaped like a wallet.|High 66", "Hot. She has air conditioning.|High 97", "Light snow. It is ash.|High 31", "Dark by five. By noon at your place.|High 40", "Hail, the size of tips.|High 45", "Clear. She can see your house.|High 70", "Drizzle. It is the neighbor.|High 58" };
static const char* const SC_POLLS[] = {   // the question, then answers with a percentage
    "Does she know that you exist?|No 61|Not yet 38|Gary 1", "Is it love?|It is a subscription 77|Yes 22|(crying) 1", "Is the city finished?|Yes 50|Who did that? 50", "What did you have for dinner?|Her dinner 48|Rice 41|Hope 11", "Do you trust the mayor?|No 90|I am the mayor 10",
    "Who should pay?|You 98|Gary 2", "How do you feel?|Seen 4|Billed 96", "Would you do it again?|I am doing it now 99|No 1", "Should streamers have three houses?|Four 81|Any house, please 19", "Is this newspaper unfair?|Yes, to others 100", "Whose fault is it?|The algorithm 40|Mothers 9|Mine 0|No answer 51", "Should there be a law?|Against me? 70|There is one 30",
};
static const char* const SC_ADS[] = {
    "FOR SALE: bed, one side never used.", "LOST: dignity, brown, answers to \"Brian\".", "CHAIR WANTED. Will watch from floor until then.", "PAWN KING, Fourth Street. We remember you.", "ROOM TO LET. Has a window. The window is the room.", "I WILL READ YOUR MESSAGE ALOUD for $1. I am a man named Ed.", "PLUMBER. I have seen the recording.", "LEARN TO TALK to people who are there. Tuesdays. Nobody came.",
    "KIDNEYS bought. No questions, one form.", "BIRD BOOK, like new, up to page 4.", "GARY, please call. It is about the dollar.", "TOASTER, works, comes with toast.", "DOOR, front, brown. Urgent. It is windy.", "SUPPORT GROUP moved to a bigger hall.",
};
static const char* const SC_PAPERS[] = { "The SimpCity Times", "SimpCity Picayune", "The Daily Handout", "The SimpCity Mirror", "The Wallet Street Journal" };

// ------------------------------------------------------------------ the city: what is written in the little status window
static const char* const SC_NEWS[] = { "Water shortage reported. Gillian has it.", "Nobody needs a road.", "Power plant asks for a sticker.", "Citizens demand less.", "Gary was seen. It was a coat.", "Traffic is fine. Nobody goes anywhere.", "Fire reported. It was a candle.", "The stadium wants to be a mall.", "Your landlord walks past, slowly.", "Industry needs a hug.", "A tornado looked in and left.", "Schools teach clicking.", "Everything is built.", "Residents are watching a screen.", "Pigeons have unionized.", "The mayor is behind that tree.", "Crime is down. It is live now.", "Somebody waved. Not at you." };

// what a click on a building says: the name, then remarks
static const char* const SC_QUERY[][2] = {
    { "h", "Small house|Occupied by one man and his tabs.|They have a family plan. There is no family.|Curtains closed since 2021.|The lawn is artificial. So is the laugh you hear." },
    { "A", "Apartment block|40 flats, 40 screens, one pizza man.|The walls are thin. You can hear nine people not talking.|Everybody in here is called Brian on Tuesdays." },
    { "o", "Offices|They make a thing that tells you to come back.|Six floors of people who are in a meeting about the seventh.|This is where the buttons get their color." },
    { "O", "Platform headquarters|They keep half. Of everything. Also of this sentence.|The top floor is a slide. It only goes down for you.|Nobody has ever seen a door on this building." },
    { "s", "Shops|Energy drinks, webcams, and a single apple.|Everything must go. It did.|The baker now sells pictures of bread." },
    { "p", "Park|Nature. It has 14 percent of a rating.|A bench with a plug.|A squirrel. It is monetized." },
    { "P", "Power plant|Runs on coal and on sighs.|61 percent of the power goes into ring lights.|It is supposed to make that noise." },
    { "t", "Water tower|Contents: water, a phone, another phone.|Belongs to Gillian now." },
    { "S", "LAN Arena|40,000 seats. People come to watch people watch.|The final was won by whoever blinked last." },
    { "C", "City Hall|The mayor is in, but lying down.|There is a queue to be renamed Brian.|The suggestion box is a shredder." },
    { "c", "Church of the Holy Refresh|Services at the top of every hour, please stand by.|The candles are LED. The faith is real.|Confession is now a subscription." },
    { "i", "Factory|Makes the small swords for next to your name.|Two shifts of men who paint hearts red.|The smoke spells something. It is \"lol\"." },
    { "G", "Gary's house|All the lights are on.|He has one dollar more than you.|There is a chair in the window. There is somebody on it.|Nobody has ever delivered anything here, and yet." },
    { "@", "Your apartment|One room. It has a screen.|The view is of a wall with a better view.|The rent is $280, and it is always soon." },
    { "M", "Statue of the Unknown Donor|He is looking at his hand.|The plaque says \"Brian\".|Pigeons are paid to be here." },
    { "#", "Road|It goes to other roads.|There is nobody on it that you know." },
    { "~", "Water|It has already been unboxed.|There is a boat on it that you have paid for." },
    { ".", "Grass|Touch it. Go on.|It misses you." },
    { "*", "Edge of the city|The rest was never delivered." },
};
struct ScTool { const char *name, *says; };
static const ScTool SC_TOOLS[] = {
    { "Bulldozer", "There is nothing you are allowed to tear down. Except yourself." }, { "Landscape", "The trees are finished. There are 212." }, { "Emergency", "Is it really one? She is only offline." },
    { "Power", "There is power. It is just not with you." }, { "Water", "The pipes are done. Drink some." }, { "Rewards", "You do not get one." },
    { "Roads", "All the roads are built. They all lead to her." }, { "Rails", "The train left. It was full of Garys." }, { "Ports", "An airport would mean leaving the house." },
    { "Residential", "Every lot is taken. You are lucky to have a wall." }, { "Commercial", "There are enough shops. You have no money for shops." }, { "Industrial", "The factories are here. That is the taste." },
    { "Education", "It is a bit late for that." }, { "Services", "Police, fire, hospital: they all know you." }, { "Signs", "She has seen your sign." },
};
