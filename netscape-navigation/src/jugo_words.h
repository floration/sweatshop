// jugo_words.h - everything that is said in Jugo: the names of the games, how they are played, and what he thinks of us.
// Alternatives are divided by |, one of them is picked.
#pragma once

struct JugoText { const char *name, *what, *keys, *item; const char* insult[4]; const char* lost; };      // insult: by the reason, see Why in jugo_play.h
static const JugoText JUGO_TEXT[5] = {
    { "YUGO 45", "Drive home along the coast. Goats, potholes, and an uncle who overtakes in the bend. Do not run out of fuel.", "Left, right: steer. Up: faster. Down: brake.", "MARLBUREK",
        { "That was my goat! I mean, now it is lunch. But it was my GOAT!|She was standing there since 1974 and YOU did not see her!|A goat has no brakes. What is YOUR excuse?|You drive like you got the license with a ham!",
          "That was uncle Mile! He never brakes! EVERYBODY knows he never brakes!|He honked! That means MOVE, you turnip!|Now I have to pay for his headlight. With YOUR kidney!",
          "A TRUCK! It is green, it is four meters high, and you looked for it?|Did you want to read the license plate from the inside?",
          "The needle was on red, donkey! Red is not a DECORATION!|You think it runs on compliments? It is not a German car!|Now I walk. ME! Look at these legs! These legs are for sitting!" },
        "The Yugo is in the sea. It floats better than it drives." },
    { "AIR MATTRESSES", "Hop across the bay to Dragana. A mattress sinks when you stand on it, and there are tourists on jet skis.", "Arrows: hop. Do not stand still.", "RAKIJA",
        { "That was WATER! Do I look like a sardine to you?|There was a mattress left and a mattress right, and you picked the ADRIATIC!|I ate four hours ago! You must wait FIVE! My mother told you!|My slippers are wet. Do you know what wet slippers do to a man?",
          "I have 128 kilos, genius! It is a mattress, not a FERRY!|You stood there like a tax inspector! MOVE!|It said PFFFF for two seconds! What did you think that was, applause?",
          "A tourist! I was run over by a man who paid 9 euros for a coffee!|He came with a big red SIGN, and you waved!|That one had no license. He had a WRISTBAND!" },
        "He is at the bottom of the bay now. The octopus wants to see his papers." },
    { "THE RECORD SARMA", "The village made a sarma of 900 kilos for the Guinness book. It got loose, and you know who was sitting on it. Run.", "Left, right: change lanes. Up: jump. Down: duck.", "CEVAPI",
        { "Three days we rolled it! With our HANDS! And you stop for a ROCK!|It is a ROCK! It did not even MOVE!|That stone is older than Rome, and you found it with my SHIN!",
          "She ate cabbage all her life! Now it comes BACK and you put me in the MIDDLE!|You ran into a COW! From the FRONT! She was looking at you!|Her name is Ruza and she wants an apology!|You can not jump over a cow! Did you go to school in a HOLE?",
          "The log lies DOWN! You go UP! It is not philosophy!|Jump! JUMP! It means with BOTH feet, professor!",
          "I had my mother-in-law's underwear on my FACE! DUCK next time!|Those were hanging there to dry, and now they need a PRIEST!|Down! I said DOWN! That is the other direction!" },
        "He is in the sarma now. The judge says it counts as filling." },
    { "THE CELLAR", "Your mother-in-law went to church. Look at the map, get her jars and bottles, and be out before she comes down the stairs.", "Left, right: turn. Up: walk. Down: turn around.", "VEGETIC AND RAKIJA",
        { "She has a ROLLING PIN and you were reading LABELS!|I gave you a MAP! On a NAPKIN! With a red LINE!|Do you know what she did to the last one? He is the third JAR on the left!|Thirteen steps! She has bad knees! And she was FASTER than you!|You went left! There is NOTHING left! There was never anything left!" },
        "She has put him on the shelf, between the peppers and her first husband." },
    { "CUSTOMS", "Three posts, five lanes. Walk only while ALL the guards snore. Crates hide you. Tins wake everybody. Dogs like cevapi, lamps like nobody.", "Arrows: walk. Space: throw cevapi to a dog.", "CARTONS",
        { "He was LOOKING at you! With both EYES! And you did a little DANCE!|When the snoring stops, YOU stop! Even my cousin knows that, and he is in PRISON!|Stand still like a lamp! You never saw a LAMP?|Eleven years nobody caught me! ELEVEN! And then came YOU!",
          "The dog wants MEAT! I am MEAT! You see the problem?|You had cevapi in your pocket and gave him my LEG!|His name is Rex and now we are ENGAGED!",
          "It is a LAMP! It makes a big yellow CIRCLE! What more do you want, a letter?|Congratulations, now I am on TELEVISION!",
          "The shift is OVER! Now comes the one who does not DRINK!|You were so slow that they changed the CURRENCY!" },
        "He has declared everything. Also things that they had not asked about." },
};
static const char* const JUGO_PICK = "Pick one. One is double, one is triple, and one is water.";
static const char* const JUGO_BOTTLE[3] = { "WATER! In MY house! I will never be clean again!", "Good stuff! My cousin makes it in the bathtub! TIMES TWO!", "THIS one! I can hear my grandfather! TIMES THREE!" };
static const char* const JUGO_LOCKED = "Nobody talks about this one.|First show me that you can do the other four.|I do not know what you mean. There is no number five.";
static const char* const JUGO_HELP = "Jugo has five places to be, and none of them is work. In each game you have 3 lives.\n\nArrow keys, or a telephone: 2 is up, 4 is left, 6 is right, 8 is down. On the number pad up is up. Enter or Space goes on, P: pause, Esc: back to the games.\n\nAt the end Dragana puts three bottles on the table. Pick one.\n\nThe fifth game opens when you have 1000 points in each of the other four.";
