// rules.h - every number and name of the game: weapons, junk, creatures, the night's timetable, the shed, the people, the chores.
#pragma once
#include "puppets.h"

static const float NIGHT = 15 * 60, DAY = 3 * 60, LAP = NIGHT + DAY; // seconds from eight in the evening to six in the morning, and back to eight. It never stops

enum Snd {
    S_NAIL,
    S_PLATE,
    S_SMASH,
    S_ZAP,
    S_BOWL,
    S_PINS,
    S_ROCKET,
    S_BOOM,
    S_RECORD,
    S_PECK,
    S_THUMP,
    S_SPLAT,
    S_BEES,
    S_HIT,
    S_KILL,
    S_GEM,
    S_COIN,
    S_EAT,
    S_LEVEL,
    S_PICK,
    S_NO,
    S_CHEST,
    S_EVOLVE,
    S_JUMP,
    S_DASH,
    S_LAND,
    S_STEP,
    S_SLAM,
    S_HOOK,
    S_HURT,
    S_DEAD,
    S_TOAST,
    S_RING,
    S_CRASH,
    S_STOMP,
    S_CHOMP,
    S_JINGLE,
    S_GONG,
    S_STATIC,
    S_SUCK,
    S_UI,
    S_BUY,
    S_WHOOSH,
    S_GEYSER,
    // the gun in front of you, and what it does to the neighborhood
    S_STRETCH,
    S_TWANG,
    S_REVOLVER,
    S_RIFLE,
    S_MP9,
    S_CLICK,
    S_LOAD,
    S_BOLT,
    S_TINK,
    S_RICO,
    S_PING,
    S_GLASS,
    S_QUACK,
    S_ALARM,
    S_BOING,
    S_HORN,  // a wave begins
    S_HOOT,  // the 8:15
    S_CHORD, // the piano, all of it at once
    S_KEY,   // and one key of it
    S_SPRAY,
    S_POUR,
    // what they are made of, being hit and coming apart. Same order as Stuff
    S_HIT_BONE,
    S_HIT_METAL,
    S_HIT_SOFT,
    S_HIT_WOOD,
    S_HIT_CHINA,
    S_KILL_BONE,
    S_KILL_METAL,
    S_KILL_SOFT,
    S_KILL_WOOD,
    S_KILL_CHINA,
    // what they sound like when they just walk about
    S_CHATTER,
    S_FLAP,
    S_CLACK,
    S_RATTLE,
    S_HUM,
    S_SLOSH,
    S_MOTOR,
    S_SCRAPE,
    S_CREAK,
    S_HISS,
    S_CHINK,
    S_SQUEAK,
    S_CLANK,
    S_CHUFF,
    S_TICK,
    // me and the town
    S_HEART,
    S_GRUDGE,
    S_STEP_GRASS,
    S_STEP_ROOF,
    S_DOG,
    S_OWL,
    S_BIRD,
    S_COUNT
};

// ---- the gun you fire yourself. You start with the slingshot; the others are delivered
enum Arm { AR_SLING, AR_REVOLVER, AR_RIFLE, AR_MP9, AR_COUNT };
struct ADef {
    const char *name, *what;
    int mesh, snd;
    float dmg, gap; // gap: seconds between shots
    int mag;        // 0: never runs out
    float load;     // seconds to reload
    int pierce;
    float push, spread, punch, zoom, range;
    int need; // this many stopped by hand before the next one is sent
};
static const ADef ARMS[AR_COUNT] = {
    { "SLINGSHOT", "Hold to pull it back, let go to shoot. Pebbles bounce.", W_SLING, S_TWANG, 27, .16f, 0, 0, 1, 7, .002f, .006f, .85f, 70, 60 },
    { "REVOLVER", "Six rounds, and they go through whoever is first in line.", W_REVOLVER, S_REVOLVER, 36, .27f, 6, 1.45f, 1, 9, .004f, .040f, .78f, 110, 170 },
    { "HUNTING RIFLE", "Has a scope. One shot goes through a whole queue.", W_RIFLE, S_RIFLE, 150, .85f, 5, 2.1f, 8, 17, .0008f, .060f, .30f, 220, 260 },
    { "MP9", "Thirty rounds in two seconds. Hold on to something.", W_MP9, S_MP9, 26, .070f, 30, 1.5f, 1, 3.5f, .014f, .0085f, .75f, 90, 0 },
};
static const float WEAK_MUL = 2.2f, SWEET0 = .48f, SWEET1 = .66f; // the part of a reload where a second press finishes it
// the meter: hand kills, weak spots, stomps, trick shots
static const int RANKS = 4;
static const float RANK_AT[RANKS] = { 7, 18, 36, 62 };
static const char* const RANK_SAY[RANKS + 1] = { "", "NICE", "WILD", "BANANAS", "TOTALLY ZONKERS" };
static const char* const SHOUT_LOUD[] = { "KEEP IT DOWN OUT THERE!", "SOME OF US WORK TOMORROW!", "NOT THE BEGONIAS!", "NICE SHOT, KID!", "IT IS A SCHOOL NIGHT!", "GET THE GNOME! THE GNOME!", "I AM WRITING A LETTER ABOUT THIS!", "THAT WAS MY GOOD WINDOW!", "DO THE LEAF BLOWER GUY NEXT!", "AIM FOR THE HEAD!" };
static const char* const SHOUT_IDLE[] = { "HAS ANYBODY SEEN MY TOASTER?", "HONEY, THE WASHER IS LOOSE!", "DID YOU ORDER TEETH?", "WHO LEFT THE GNOMES OUT?", "THE HOUSE NEXT DOOR JUST BLINKED!", "MY LAWN IS HISSING!", "DOES THIS EVER STOP?", "SHOPPING CARTS! AGAIN!", "IF THAT IS THE ICE CREAM VAN, DO NOT OPEN!", "THERE IS A DUCK ON THE LAMP!" };

// ---- weapons
enum Weap { WP_NAILER, WP_PLATES, WP_ZAPPER, WP_BOWL, WP_ROCKET, WP_RECORD, WP_FLAMINGO, WP_BOOMBOX, WP_PAINT, WP_BEES, WP_COUNT };
enum Pass { PS_SAUCE, PS_COFFEE, PS_LENS, PS_BATTERY, PS_BAG, PS_SODA, PS_BANDAID, PS_TINHAT, PS_SHOES, PS_SPRING, PS_MAGNET, PS_HORSESHOE, PS_COUNT };
static const int WMAX = 8, PMAX = 5, SLOTS = 6;
struct Step {
    char a; // d damage, n number, c cooldown, r reach, t time, p pierce, v speed
    float x;
    char b;
    float y;
};
struct WDef {
    const char *name, *what, *evo, *evoWhat, *unit;
    int mesh, pair, snd;
    float dmg, cd, area, dur, speed;
    int n, pierce;
    Step up[WMAX - 1];
};
static const WDef WEAPS[WP_COUNT] = {
    { "NAIL GUN", "Shoots where you look, and bends a little toward whatever is there.", "THE RIVETER", "Never stops. Nails go through everything and bounce off walls.", "nail", W_NAILER, PS_COFFEE, S_NAIL,
      9, .62f, 1, 1.6f, 52, 1, 0, { { 'n', 1 }, { 'd', .3f, 'p', 1 }, { 'c', .15f }, { 'n', 1 }, { 'd', .4f, 'c', .1f }, { 'n', 1, 'p', 1 }, { 'd', .5f, 'c', .15f } } },
    { "FINE CHINA", "A fan of plates. They break, and the pieces cut too.", "WEDDING PRESENT", "The whole cabinet at once. The pieces find their own way.", "plate", W_PLATE, PS_BAG, S_PLATE,
      12, 1.9f, 1, 1.1f, 24, 3, 1, { { 'n', 1 }, { 'd', .3f }, { 'n', 1, 'p', 1 }, { 'c', .15f }, { 'd', .4f }, { 'n', 2 }, { 'd', .4f, 'c', .15f } } },
    { "BUG ZAPPER", "Lightning that jumps from one to the next.", "THE POWER GRID", "Jumps to nearly everything there is, and leaves it stunned.", "jump", W_ZAPPER, PS_BATTERY, S_ZAP,
      14, 1.7f, 1, 1, 0, 3, 0, { { 'n', 1 }, { 'd', .3f }, { 'n', 1, 'r', .15f }, { 'c', .2f }, { 'n', 2 }, { 'd', .5f }, { 'n', 2, 'c', .2f } } },
    { "BOWLING BALL", "Rolls down the street and does not care.", "PERFECT GAME", "Everything it flattens leaves pins that go off.", "ball", W_BOWL, PS_TINHAT, S_BOWL,
      44, 3.0f, 1, 3.4f, 17, 1, 99, { { 'd', .3f }, { 'r', .25f }, { 'n', 1 }, { 'd', .4f, 'v', .2f }, { 'c', .2f }, { 'n', 1 }, { 'd', .6f, 'r', .25f } } },
    { "FIREWORKS", "Go up, look around, come down where it is crowded.", "GRAND FINALE", "Each rocket bursts into five more.", "rocket", W_ROCKET, PS_SAUCE, S_ROCKET,
      17, 3.3f, 1, 3, 22, 1, 0, { { 'n', 1 }, { 'r', .2f }, { 'd', .35f }, { 'n', 1 }, { 'c', .2f }, { 'r', .2f, 'd', .3f }, { 'n', 2 } } },
    { "RECORDS", "Circle around you at 33 a minute, more or less.", "LONG PLAY", "Two rings that never stop.", "record", W_RECORD, PS_LENS, S_RECORD,
      22, 3.2f, 1, 4.0f, 1, 2, 99, { { 'n', 1 }, { 'd', .3f }, { 't', .3f }, { 'n', 1 }, { 'r', .2f, 'v', .2f }, { 'd', .5f }, { 'n', 2, 't', .3f } } },
    { "LAWN FLAMINGO", "Put one down and it pecks whatever comes near.", "FLAMBOYANCE", "Which is the word for a lot of flamingos.", "flamingo", W_FLAMINGO, PS_SPRING, S_PECK,
      9, 6.0f, 1, 8, 9, 1, 0, { { 'd', .3f }, { 't', .3f }, { 'n', 1 }, { 'd', .4f, 'r', .2f }, { 'c', .2f }, { 'n', 1 }, { 'd', .6f } } },
    { "BOOM BOX", "One loud beat, all the way around.", "BLOCK PARTY", "A second beat right behind the first, and it heals you.", "beat", W_BOOMBOX, PS_SODA, S_THUMP,
      17, 2.2f, 1, 1, 26, 1, 0, { { 'r', .2f }, { 'd', .35f }, { 'c', .15f }, { 'r', .2f }, { 'd', .4f }, { 'c', .2f }, { 'd', .5f, 'r', .25f } } },
    { "HOUSE PAINT", "Splashes. Whoever stands in it is slow and sorry.", "WET PAINT", "You leave a trail of it wherever you run.", "can", W_PAINT, PS_SHOES, S_SPLAT,
      6, 3.6f, 1, 4.5f, 15, 1, 0, { { 'r', .2f }, { 'd', .35f }, { 'n', 1 }, { 't', .35f }, { 'd', .4f, 'r', .15f }, { 'n', 1 }, { 'c', .2f, 'd', .4f } } },
    { "BEES", "Not trained. Just angry in the right direction.", "THE QUEEN", "Bees that never go home, and there are more of them.", "bee", W_HIVE, PS_BANDAID, S_BEES,
      5, 4.5f, 1, 5.0f, 15, 3, 0, { { 'n', 2 }, { 'd', .4f }, { 't', .3f }, { 'n', 2 }, { 'd', .4f, 'v', .2f }, { 'n', 3 }, { 'd', .5f, 'c', .2f } } },
};
struct PDef {
    const char *name, *what;
    int mesh;
    float per;
};
static const PDef PASSES[PS_COUNT] = {
    { "HOT SAUCE", "damage +12%", P_SAUCE, .12f },
    { "BLACK COFFEE", "everything fires 7% sooner", P_COFFEE, .07f },
    { "MAGNIFYING GLASS", "reach and size +12%", P_LENS, .12f },
    { "BIG BATTERY", "things last 15% longer", P_BATTERY, .15f },
    { "FANNY PACK", "one more of everything at levels 2 and 5", P_BAG, 1 },
    { "LARGE SODA", "health +18%", P_SODA, .18f },
    { "BAND-AIDS", "heals 0.35 a second", P_BANDAID, .35f },
    { "TINFOIL HAT", "every hit takes 1.2 less", P_TINHAT, 1.2f },
    { "NEW SNEAKERS", "speed +8%", P_SHOES, .08f },
    { "MATTRESS SPRING", "jump 10% higher; slams and stomps 40% harder", P_SPRING, .10f },
    { "JUNKYARD MAGNET", "pull things in from 35% farther", P_MAGNET, .35f },
    { "HORSESHOE", "luck +12%: better cards, more critical hits", P_HORSESHOE, .12f },
};

// ---- who is out there
struct FDef {
    const char* name;
    float hp, speed, dmg, rad, tall, mass;
    int xp;
    float fly; // how high it likes to be
    const char* about;
};
static const FDef FOES[E_COUNT] = {
    { "GNASHER", 7, 5.0f, 7, .45f, 1.0f, 1, 1, 0, "Wound up at eight o'clock sharp. Alone it is funny." },
    { "BOOKBAT", 9, 6.6f, 6, .45f, .4f, .7f, 1, 1.5f, "Overdue since 1974. Comes in from above." },
    { "POPPER", 20, 3.4f, 9, .50f, .7f, 1.4f, 3, 0, "Keeps its distance and burns the toast on purpose." },
    { "CONE STACK", 16, 3.5f, 10, .45f, .9f, 1.5f, 2, 0, "Knock it over and you have several problems." },
    { "GNOME", 34, 10.5f, 17, .42f, 1.3f, 2, 4, 0, "Never moves. Not while you are looking, anyway." },
    { "BROLLY", 20, 8, 15, .60f, 1.0f, 1, 3, 8, "Folds up, comes down. Stuck in the ground it is helpless." },
    { "TROLLEY", 44, 3.8f, 19, .75f, 1.3f, 4, 5, 0, "One wheel wobbles. Lure it into a wall." },
    { "RINGER", 30, 5.2f, 8, .45f, 1.0f, 1.2f, 7, 0, "Wakes the others up. Get it first." },
    { "HOOVER", 72, 3.6f, 13, .60f, 1.5f, 3, 8, 0, "Eats your gems. Gives them all back when it bursts." },
    { "BOOMLOON", 22, 4.2f, 12, .65f, 1.2f, .6f, 4, 5, "Pop it over its friends." },
    { "STATIC", 60, 3.0f, 18, .60f, 1.5f, 2.5f, 7, 0, "Never on the channel you left it on." },
    { "WASHER", 170, 2.6f, 20, .85f, 1.5f, 8, 12, 0, "Heavy duty. Jump when it lands." },
    { "LAMPER", 130, 3.0f, 9, .60f, 4.6f, 5, 14, 0, "It sees you. That is the part that burns." },
    { "ODD SOCK", 12, 5.2f, 4, .32f, .5f, .8f, 2, 0, "Clings to your ankles. A dash shakes it off." },
    { "HOSER", 62, 5.6f, 14, .45f, 1.0f, 2.5f, 8, 0, "Somebody left it running. Now it is running." },
    { "SLOUCH", 150, 2.9f, 18, .75f, 1.5f, 8, 12, 0, "Soaks up anything from the front. Get behind it." },
    { "SAUCER", 36, 8.5f, 10, .65f, .8f, 1.2f, 6, 6.2f, "Earl Grey, hot, from above." },
    { "FIXIT", 55, 5.2f, 8, .48f, .9f, 1.8f, 10, 0, "Puts the others back together while you take them apart." },
    { "FINDERS KEEPER", 130, 8.2f, 22, .55f, 1.0f, 3, 12, 0, "Looks like a box. Blinks like a box should not." },
    { "FLATIRON", 48, 13, 15, .42f, .55f, 3, 6, 0, "Only ever goes straight. Whatever was in the way is flat." },
    { "MR. DRIPPY", 1500, 9, 24, 1.9f, 3.0f, 40, 120, 0, "He knows what you did last summer." },
    { "FATHER TIME'S UP", 6500, 4.2f, 24, 1.3f, 5.5f, 60, 220, 0, "Mind the hands." },
    { "THE BIG BITE", 15000, 6.6f, 28, .62f, 1.3f, 60, 320, 0, "Somebody has to be king of the teeth." },
    { "HOME SWEET HOME", 40000, 4.6f, 34, 4.4f, 13, 999, 0, 0, "You did lock the door, did you not?" },
    { "THE COLD SHOULDER", 3400, 3.8f, 24, 1.25f, 4.6f, 60, 160, 0, "Keeps its distance, and its temperature." },
    { "THE 8:15", 4000, 11, 24, 1.15f, 2.8f, 60, 160, 0, "On time, for once. Mind the gap." },
    { "BABY GRAND", 9500, 5.2f, 26, 1.9f, 3.2f, 60, 260, 0, "Takes requests. Never the one you made." },
    { "HIGH SOCIETY", 9000, 6.5f, 26, 1.7f, 2.4f, 60, 260, 7.5f, "Looks down on you, and then comes down on you." },
};

// ---- what each of them sounds like: what it is made of, and the noise it makes on its way to you, so that you can hear who is behind you
enum Stuff { OF_BONE, OF_METAL, OF_SOFT, OF_WOOD, OF_CHINA };
struct MDef {
    int of;
    float rate;
    int voice;
    float vrate, gain, every; // seconds between two of them saying something, whoever of that kind is closest
};
static const MDef MADE[E_COUNT] = {
    { OF_BONE, 1, S_CHATTER, 1, .55f, .28f },       // gnasher
    { OF_SOFT, 1.3f, S_FLAP, 1, .55f, .35f },       // bookbat
    { OF_METAL, 1.2f, S_TICK, 1.2f, .45f, .5f },    // popper
    { OF_WOOD, .9f, S_CLACK, 1, .6f, .30f },        // cone stack
    { OF_CHINA, .7f, S_SCRAPE, 1, 1.0f, .7f },      // gnome: only while it moves, so only while you are not looking
    { OF_SOFT, 1.1f, S_FLAP, .6f, .5f, .8f },       // brolly
    { OF_METAL, .9f, S_RATTLE, 1, .7f, .7f },       // trolley
    { OF_METAL, 1.5f, S_TICK, .8f, .6f, .5f },      // ringer
    { OF_WOOD, .7f, S_MOTOR, 1, .7f, .85f },        // hoover
    { OF_SOFT, 1.5f, S_SQUEAK, 1, .5f, 1.3f },      // boomloon
    { OF_CHINA, .8f, S_HUM, 1.7f, .55f, 1.0f },     // static
    { OF_METAL, .6f, S_SLOSH, 1, .8f, .9f },        // washer
    { OF_METAL, .8f, S_HUM, 1, .75f, 1.0f },        // lamper
    { OF_SOFT, 1.6f, S_FLAP, 1.7f, .35f, .6f },     // odd sock
    { OF_SOFT, .8f, S_HISS, 1.1f, .4f, 1.1f },      // hoser
    { OF_SOFT, .6f, S_CREAK, .8f, .75f, 1.1f },     // slouch
    { OF_CHINA, 1.3f, S_CHINK, 1, .6f, .7f },       // saucer
    { OF_METAL, 1.2f, S_CLANK, 1, .55f, .8f },      // fixit
    { OF_WOOD, 1, S_CREAK, 1.5f, .55f, .9f },       // finders keeper: not while it is a box
    { OF_METAL, .9f, S_HISS, .8f, .55f, .8f },      // flatiron
    { OF_METAL, .5f, S_MOTOR, .55f, 1.0f, .9f },    // Mr. Drippy
    { OF_WOOD, .6f, S_TICK, .45f, 1.6f, .5f },      // Father Time's Up
    { OF_BONE, .5f, S_CHATTER, .55f, 1.3f, .7f },   // the Big Bite
    { OF_WOOD, .4f, S_CREAK, .4f, 1.7f, 1.4f },     // Home Sweet Home
    { OF_METAL, .45f, S_HUM, .7f, 1.3f, 1.3f },     // the Cold Shoulder
    { OF_METAL, .6f, S_CHUFF, 1, 1.4f, .36f },      // the 8:15
    { OF_WOOD, .5f, S_CREAK, .6f, 1.2f, 1.2f },     // Baby Grand
    { OF_CHINA, .8f, S_CHINK, .7f, 1.4f, .5f },     // High Society
};

// ---- the waves. The first night runs down this list, a wave a minute if you keep up; after that they are drawn from its second half
struct Wave {
    const char* name;
    int kinds[5];
    int alive;
    float every; // seconds between arrivals
};
static const Wave WAVES[16] = {
    { "TEETHING TROUBLE", { E_GNASHER, E_GNASHER, -1 }, 16, .75f },
    { "OVERDUE", { E_GNASHER, E_GNASHER, E_BOOKBAT, -1 }, 34, .42f },
    { "LAUNDRY DAY", { E_GNASHER, E_BOOKBAT, E_SOCK, -1 }, 44, .40f }, // the first six bring exactly one new kind each; for the rest Game::debut() sees to it
    { "BURNT TOAST", { E_GNASHER, E_GNASHER, E_SOCK, E_POPPER, E_POPPER }, 56, .34f },
    { "ROADWORKS", { E_GNASHER, E_CONE, E_CONE, E_POPPER, -1 }, 52, .37f },
    { "SCATTERED SHOWERS", { E_BOOKBAT, E_BROLLY, E_GNASHER, E_BROLLY, E_CONE }, 70, .30f },
    { "EVERYTHING MUST GO", { E_TROLLEY, E_HOOVER, E_GNASHER, E_RINGER, E_MIMIC }, 80, .26f },
    { "BAD RECEPTION", { E_BOOMLOON, E_GNASHER, E_TROLLEY, E_TV, E_BOOKBAT }, 96, .22f },
    { "TEA TIME", { E_GNASHER, E_SAUCER, E_POPPER, E_GNOME, E_CONE }, 90, .24f },
    { "SOME ASSEMBLY REQUIRED", { E_FIXIT, E_HOOVER, E_WASHER, E_GNASHER, E_GNASHER }, 112, .19f },
    { "THE LIVING ROOM", { E_SLOUCH, E_LAMPER, E_GNASHER, E_BOOKBAT, E_GNOME }, 114, .185f },
    { "EVERYBODY UP", { E_GNASHER, E_GNASHER, E_GNASHER, E_RINGER, -1 }, 130, .13f },
    { "GARDEN PARTY", { E_HOSER, E_BROLLY, E_GNOME, E_GNASHER, E_BOOMLOON }, 145, .14f },
    { "SPIN CYCLE", { E_WASHER, E_SOCK, E_IRON, E_SAUCER, E_GNASHER }, 165, .115f },
    { "MOVING DAY", { E_SLOUCH, E_TROLLEY, E_FIXIT, E_BOOKBAT, E_GNASHER }, 135, .155f },
    { "OPEN HOUSE", { E_LAMPER, E_WASHER, E_TV, E_GNASHER, E_MIMIC }, 200, .09f }, // from the second night on
};
static const Wave DAYWAVES[3] = {
    { "YARD SALE", { E_GNASHER, E_CONE, E_TROLLEY, E_MIMIC, E_HOOVER }, 95, .20f },
    { "PICNIC", { E_GNASHER, E_SAUCER, E_HOSER, E_POPPER, E_SOCK }, 95, .20f },
    { "SIESTA", { E_GNASHER, E_SLOUCH, E_BROLLY, E_IRON, E_GNOME }, 95, .20f },
};
enum Twist { TW_NONE, TW_FAST, TW_BIG, TW_SMALL, TW_PAY, TW_CROWNS, TW_COUNT }; // what is different about a wave
static const char* const TWISTS[TW_COUNT] = { "", "and they are in a hurry", "extra large", "travel size, twice as many", "payday: everybody has change on them", "three of them have crowns" };
static const float GRUDGE_FROM = 300; // before this a wave may take as long as it takes
static const float WAVE_LONG = 90, FIRST_LONG = 1.2f, LULL = 4.5f; // FIRST_LONG: the waves of the first night are this much longer, so that fewer names come by twice. // a wave you do not clear ends after this. then a moment to breathe

// bosses go by the clock. First night: minute by minute; -2 is one of the first two newcomers, -3 one of the others
static const int BOSS_AT[15] = { -1, -1, -1, -1, E_VAN, -1, -2, -1, E_CLOCK, -1, -3, -1, E_KING, -1, E_HOUSE };
static const int BOSS_TURNS[7] = { E_FRIDGE, E_CLOCK, E_TRAIN, E_KING, E_CHAND, E_VAN, E_PIANO }; // the order from the second night on
static const int BOSS_NOON[3] = { E_VAN, E_TRAIN, E_FRIDGE };                                     // the van comes at noon, like vans do
static const float LATE = 1.07f;                                                                 // from the first sunrise on everything also gets this much tougher every minute
static const float BOSS_LATE[8] = { 40, 12, 6, 2.7f, 18, 16, 8.5f, 9 };                           // after the first night a boss has to keep up with what you carry by then
// what the cards say when there is nothing left to learn. No end to these
enum Over { OV_DMG, OV_HP, OV_HAND, OV_REGEN, OV_CRIT, OV_REACH, OV_COUNT };
struct ODef {
    const char *name, *what;
    int mesh, max;
};
static const ODef OVERS[OV_COUNT] = {
    { "MORE OF THE SAME", "damage +10%. There is always more of this.", W_NAIL, 1 << 20 },
    { "LATE DINNER", "health +12%, and it heals you some", I_BURGER, 1 << 20 },
    { "ITCHY FINGER", "the gun you fire yourself: damage +15%", W_REVOLVER, 1 << 20 },
    { "SECOND WIND", "heals 0.4 a second more", P_BANDAID, 1 << 20 },
    { "SORE SPOTS", "critical hits do 25% more", P_HORSESHOE, 1 << 20 },
    { "WIDE LOAD", "reach and size +4%", P_LENS, 12 },
};
enum Event { EV_NONE, EV_STAMPEDE, EV_BLACKOUT, EV_GNOMES, EV_BROLLIES, EV_TEETH, EV_SOCKS, EV_BOXES, EV_TEA };
struct Plan {
    float t;
    int ev;
    const char* say;
};
static const Plan PLANS[] = { { 150, EV_STAMPEDE, "ALL TROLLEYS TO CHECKOUT ONE" }, { 215, EV_SOCKS, "THE DRYER EXPLODED" },          { 330, EV_BLACKOUT, "THE LIGHTS WENT OUT" },
                              { 420, EV_GNOMES, "WERE THOSE GNOMES ALWAYS THERE?" }, { 455, EV_BOXES, "LOST AND FOUND, EVERYTHING FREE" }, { 540, EV_TEA, "TEA IS SERVED" },
                              { 670, EV_BROLLIES, "SCATTERED UMBRELLAS" },         { 700, EV_STAMPEDE, "RUSH HOUR" },                  { 765, EV_TEETH, "SOMEBODY WOUND UP ALL OF THEM" } };

// ---- THE SHED: bought once, kept for good
enum Perk { K_DMG, K_HP, K_ARMOR, K_REGEN, K_SPEED, K_CD, K_AREA, K_DUR, K_AMOUNT, K_MAGNET, K_LUCK, K_GREED, K_GROWTH, K_DASH, K_ROPE, K_REROLL, K_SKIP, K_BANISH, K_REVIVE, K_HAND, K_LOAD, K_GUN, K_COUNT }; // the save file goes by number: only ever add at the end
struct KDef {
    const char *name, *what;
    int max, cost;
    float grow;
    int mesh;
};
static const KDef PERKS[K_COUNT] = {
    { "SHARPER EVERYTHING", "damage +5%", 6, 60, 1.55f, W_NAIL },
    { "SECOND BREAKFAST", "health +10%", 5, 50, 1.6f, I_BURGER },
    { "THICK COAT", "every hit takes 1 less", 3, 150, 2.2f, P_TINHAT },
    { "SLEEP DEBT", "heals 0.15 a second", 4, 110, 1.8f, P_BANDAID },
    { "MORNING JOGS", "speed +4%", 4, 80, 1.7f, P_SHOES },
    { "THIRD COFFEE", "everything fires 3% sooner", 5, 120, 1.7f, P_COFFEE },
    { "ELBOW ROOM", "reach and size +5%", 4, 100, 1.7f, P_LENS },
    { "SPARE BATTERIES", "things last 8% longer", 3, 90, 1.8f, P_BATTERY },
    { "DEEP POCKETS", "one more of everything", 1, 1400, 1, P_BAG },
    { "MAGNETIC PERSONALITY", "pull things in from 20% farther", 3, 60, 1.8f, P_MAGNET },
    { "FOUND A PENNY", "luck +8%", 4, 90, 1.8f, P_HORSESHOE },
    { "LOOSE CHANGE", "coins +12%", 5, 80, 1.7f, I_COIN },
    { "QUICK STUDY", "experience +4%", 5, 110, 1.7f, I_GEM },
    { "KNEE BRACE", "one more dash", 1, 500, 1, P_SPRING },
    { "LONGER ROPE", "the hook reaches 20% farther and is ready 15% sooner", 3, 120, 1.9f, P_BATTERY },
    { "SECOND OPINION", "one more reroll a night", 4, 90, 1.8f, W_RECORD },
    { "NO THANK YOU", "one more skip a night", 3, 60, 1.8f, W_PLATE },
    { "THROW IT OUT", "one more banish a night", 3, 90, 1.9f, W_BOWL },
    { "GET BACK UP", "once a night, get back up", 1, 900, 1, I_PHONE },
    { "STEADY AIM", "the gun you fire yourself: damage +8%", 5, 70, 1.6f, W_SLING },
    { "SPEED LOADER", "reload 10% faster", 3, 90, 1.8f, W_CYL },
    { "UNDER THE PILLOW", "start the night one gun further along", 2, 600, 2.2f, W_REVOLVER },
};

// ---- who goes out
struct CDef {
    const char *name, *what, *how;
    int weapon;
    float dmg, hp, speed, cd, area, luck, magnet, growth;
    int amount, cost;
};
static const int CHARS = 7;
static const CDef PEOPLE[CHARS] = {
    { "THE HANDYMAN", "Fixes things. Fires 8% sooner.", "", WP_NAILER, 0, 0, 0, .08f, 0, 0, 0, 0, 0, 0 },
    { "THE CATERER", "Quick on the feet: speed +12%, health -10%.", "costs 200 coins", WP_PLATES, 0, -.10f, .12f, 0, 0, 0, 0, 0, 0, 200 },
    { "THE ELECTRICIAN", "Damage +15%, but slower to pick up on things: experience -8%.", "costs 350 coins", WP_ZAPPER, .15f, 0, 0, 0, 0, 0, 0, -.08f, 0, 350 },
    { "THE LEAGUE BOWLER", "Built like a lane: health +35%, speed -6%.", "beat Mr. Drippy", WP_BOWL, 0, .35f, -.06f, 0, .05f, 0, 0, 0, 0, 0 },
    { "THE NIGHT DJ", "Reach and size +20%, damage -5%.", "live through ten minutes", WP_RECORD, -.05f, 0, 0, 0, .20f, 0, 0, 0, 0, 0 },
    { "THE BEEKEEPER", "Pulls things in from twice as far. Luck +20%.", "2,000 gone zonkers in one night", WP_BEES, 0, 0, 0, 0, 0, .20f, 1.0f, 0, 0, 0 },
    { "THE RETIREE", "Has all the lawn ornaments. One more of everything, health -30%, damage -10%.", "see the sun come up once", WP_FLAMINGO, -.10f, -.30f, 0, 0, 0, 0, 0, 0, 1, 0 },
};

// ---- where
static const int STAGES = 6;
struct SDef {
    const char *name, *what, *how;
    float hard, pay;
};
static const SDef PLACES[STAGES] = {
    { "THE NEIGHBORHOOD", "Lawns, fences, people asleep.", "", 1.0f, 1.0f },
    { "OLD TOWN", "Bricks and alleys. Good roofs.", "survive 8 minutes in the neighborhood", 1.15f, 1.25f },
    { "THE PARK", "Dark, big trees, nowhere to hide.", "beat Father Time's Up", 1.30f, 1.5f },
    { "THE WORKS", "Chimneys that never go out.", "see the sun come up in old town", 1.65f, 1.8f },
    { "DOWNTOWN", "Goes up a long way.", "see the sun come up in the park", 2.0f, 2.2f },
    { "THE TEETH", "Bare rock. Something chewed on it.", "see the sun come up downtown", 2.65f, 2.8f },
};

// ---- chores: small goals that pay
enum Chore { H_KILL100, H_FIVE, H_VAN, H_STOMP, H_EVOLVE, H_GNOME, H_TEN, H_CLOCK, H_WALL, H_BALLOON, H_HOOVER, H_PHONE, H_KILL2K, H_KING, H_NOHIT, H_ROOF, H_FULL, H_DAWN, H_LEVEL50, H_ALLDAWN, H_DUCKS, H_WEAK, H_ZONK, H_ARMED, H_FRIDGE, H_TRAIN, H_PIANO, H_CHAND, H_WAVES, H_MIMIC, H_COUNT }; // only ever add at the end
struct HDef {
    const char *name, *what;
    int pay;
};
static const HDef CHORES[H_COUNT] = {
    { "TAKE OUT THE TRASH", "stop 100 things that went zonkers", 25 },
    { "STAY UP LATE", "live through five minutes", 40 },
    { "NO SPRINKLES", "beat Mr. Drippy", 80 },
    { "WATCH YOUR HEAD", "stomp on 25 heads in one night", 50 },
    { "SOME ASSEMBLY REQUIRED", "turn a weapon into its best self", 80 },
    { "STARING CONTEST", "break 10 gnomes in one night", 50 },
    { "PAST BEDTIME", "live through ten minutes", 80 },
    { "SPRING FORWARD", "beat Father Time's Up", 120 },
    { "CLEANUP IN AISLE FOUR", "let 10 trolleys hit a wall", 60 },
    { "PARTY POOPER", "blow up 40 things with their own balloons", 60 },
    { "EMPTY THE BAG", "burst a hoover that swallowed 25 gems", 60 },
    { "WRONG NUMBER", "win 3 dares from phone booths", 80 },
    { "SPRING CLEANING", "stop 2,000 in one night", 120 },
    { "SAY AAH", "beat the Big Bite", 160 },
    { "FRESH AS A DAISY", "go three minutes without being touched", 70 },
    { "UP ON THE ROOFTOP", "stand on something 20 meters up", 40 },
    { "FULL HANDS", "carry six weapons and six bits of junk", 80 },
    { "GOOD MORNING", "see the sun come up", 250 },
    { "OVERQUALIFIED", "reach level 50", 150 },
    { "INSOMNIAC", "see the sun come up everywhere", 800 },
    { "ALL IN A ROW", "shoot 8 rubber ducks in one night", 80 },
    { "RIGHT ON THE NOSE", "hit 60 weak spots in one night", 60 },
    { "TOTALLY ZONKERS", "fill the meter all the way", 80 },
    { "SPECIAL DELIVERY", "get your hands near an MP9", 100 },
    { "DEFROST", "beat the Cold Shoulder", 120 },
    { "END OF THE LINE", "beat the 8:15", 120 },
    { "NO ENCORE", "beat the Baby Grand", 160 },
    { "SWITCHED OFF", "beat High Society", 160 },
    { "WAVE THEM GOODBYE", "clear 10 waves in one night out", 100 },
    { "RETURN TO SENDER", "break 5 boxes that bite", 60 },
};
