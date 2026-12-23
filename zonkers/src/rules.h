// rules.h - every number and name of the game: weapons, junk, creatures, the night's timetable, the shed, the people, the chores.
#pragma once
#include "puppets.h"

static const float NIGHT = 15 * 60; // seconds from eight in the evening to six in the morning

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
    S_COUNT
};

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
    { "MR. DRIPPY", 1500, 9, 24, 1.9f, 3.0f, 40, 120, 0, "He knows what you did last summer." },
    { "FATHER TIME'S UP", 6500, 4.2f, 24, 1.3f, 5.5f, 60, 220, 0, "Mind the hands." },
    { "THE BIG BITE", 15000, 6.6f, 28, 2.2f, 4.6f, 60, 320, 0, "Somebody has to be king of the teeth." },
    { "HOME SWEET HOME", 40000, 4.6f, 34, 4.4f, 13, 999, 0, 0, "You did lock the door, did you not?" },
};

// ---- the timetable: what is about in each minute
struct Shift {
    int kinds[5];
    int alive;
    float every; // seconds between arrivals
    int boss;
};
static const Shift SHIFTS[16] = {
    { { E_GNASHER, E_GNASHER, -1 }, 16, .75f, -1 },
    { { E_GNASHER, E_GNASHER, E_BOOKBAT, -1 }, 34, .42f, -1 },
    { { E_GNASHER, E_CONE, E_POPPER, -1 }, 44, .40f, -1 },
    { { E_GNASHER, E_BOOKBAT, E_POPPER, E_GNOME, -1 }, 56, .34f, -1 },
    { { E_GNASHER, E_CONE, E_CONE, -1 }, 50, .38f, E_VAN },
    { { E_BOOKBAT, E_BROLLY, E_GNASHER, E_TROLLEY, E_HOOVER }, 70, .30f, -1 },
    { { E_GNOME, E_POPPER, E_GNASHER, E_RINGER, E_CONE }, 84, .25f, -1 },
    { { E_BOOMLOON, E_GNASHER, E_TROLLEY, E_TV, E_BOOKBAT }, 96, .22f, -1 },
    { { E_GNASHER, E_BROLLY, E_BOOKBAT, E_CONE, -1 }, 90, .24f, E_CLOCK },
    { { E_TV, E_HOOVER, E_WASHER, E_GNASHER, E_GNASHER }, 112, .19f, -1 },
    { { E_WASHER, E_LAMPER, E_POPPER, E_BOOKBAT, E_GNOME }, 118, .18f, -1 },
    { { E_GNASHER, E_GNASHER, E_GNASHER, E_RINGER, -1 }, 130, .13f, E_KING },
    { { E_TROLLEY, E_BROLLY, E_LAMPER, E_GNASHER, E_BOOMLOON }, 145, .14f, -1 },
    { { E_WASHER, E_GNOME, E_TV, E_BOOKBAT, E_GNASHER }, 170, .11f, -1 },
    { { E_GNASHER, E_POPPER, E_CONE, E_BOOKBAT, E_TROLLEY }, 130, .16f, E_HOUSE },
    { { E_LAMPER, E_WASHER, E_TV, E_GNASHER, E_GNOME }, 200, .09f, -1 }, // only for those who stay up
};
enum Event { EV_NONE, EV_STAMPEDE, EV_BLACKOUT, EV_GNOMES, EV_BROLLIES, EV_TEETH };
struct Plan {
    float t;
    int ev;
    const char* say;
};
static const Plan PLANS[] = { { 150, EV_STAMPEDE, "ALL TROLLEYS TO CHECKOUT ONE" }, { 330, EV_BLACKOUT, "THE LIGHTS WENT OUT" },    { 420, EV_GNOMES, "WERE THOSE GNOMES ALWAYS THERE?" },
                              { 570, EV_BROLLIES, "SCATTERED UMBRELLAS" },         { 700, EV_STAMPEDE, "RUSH HOUR" },                  { 765, EV_TEETH, "SOMEBODY WOUND UP ALL OF THEM" } };

// ---- THE SHED: bought once, kept for good
enum Perk { K_DMG, K_HP, K_ARMOR, K_REGEN, K_SPEED, K_CD, K_AREA, K_DUR, K_AMOUNT, K_MAGNET, K_LUCK, K_GREED, K_GROWTH, K_DASH, K_ROPE, K_REROLL, K_SKIP, K_BANISH, K_REVIVE, K_COUNT };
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
    { "THE WORKS", "Chimneys that never go out.", "see the sun come up in old town", 1.55f, 1.8f },
    { "DOWNTOWN", "Goes up a long way.", "see the sun come up in the park", 1.85f, 2.2f },
    { "THE TEETH", "Bare rock. Something chewed on it.", "see the sun come up downtown", 2.2f, 2.8f },
};

// ---- chores: small goals that pay
enum Chore { H_KILL100, H_FIVE, H_VAN, H_STOMP, H_EVOLVE, H_GNOME, H_TEN, H_CLOCK, H_WALL, H_BALLOON, H_HOOVER, H_PHONE, H_KILL2K, H_KING, H_NOHIT, H_ROOF, H_FULL, H_DAWN, H_LEVEL50, H_ALLDAWN, H_COUNT };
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
};
