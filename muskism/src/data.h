// data.h - upgrades, career, headlines and one-liners.
#pragma once
#include "base.h"

static const float ATM = 3000.0f, G0 = 18.0f, GR = 4000.0f, THRONE = 3000000.0f, OCEAN_X = 9000.0f, MACH = 343.0f;

enum { U_LAUNCH, U_WINGS, U_ENGINE, U_FUEL, U_LIFE, U_WARP, U_ARMOR, U_MAGNET, U_COUNT };
struct UpDef { const char* cat; const char* what; int n; const char* names[6]; double cost[6]; float val[6]; const char* unit; };
static const UpDef UPS[U_COUNT] = {
    { "LAUNCHER", "How fast you leave the ramp", 6, { "Garage Ramp", "Zip2 Slingshot", "PayPal Catapult", "Ludicrous Mode Rail", "Mechazilla Chopsticks", "Hyperloop Mass Driver" }, { 0, 40, 160, 600, 2200, 8000 }, { 24, 36, 52, 72, 100, 140 }, "m/s" },
    { "WINGS", "Lift. Hold UP to pull up, DOWN to dive", 5, { "Bare Suit", "Cardboard Wings", "Roadster Spoiler", "Cybertruck Glider", "Starship Flaps" }, { 0, 60, 260, 1000, 3600 }, { 0, .006f, .011f, .016f, .022f }, "lift" },
    { "ENGINE", "Rocket thrust while you hold SPACE", 6, { "No Engine", "Hobby Rocket", "Merlin Engine", "Raptor Engine", "Raptor Cluster", "Super Heavy Booster" }, { 0, 90, 350, 1400, 5000, 16000 }, { 0, 22, 34, 52, 80, 130 }, "m/s2" },
    { "FUEL", "Seconds of rocket burn", 6, { "Soda Bottle", "Propane Tank", "Falcon Tank", "Methalox Tank", "Starship Tank", "Orbital Refilling" }, { 0, 50, 220, 900, 3200, 11000 }, { 1.5f, 3, 5, 8, 12, 18 }, "s" },
    { "LIFESPAN", "Seconds you survive above the sky", 6, { "Mortal Body", "Kale Smoothies", "Young Blood Transfusions", "Robot Organs", "Neuralink Backup", "MIND UPLOAD (IMMORTAL)" }, { 0, 500, 2500, 9000, 30000, 120000 }, { 10, 16, 22, 30, 40, -1 }, "s" },
    { "WARP", "Exponential space speed, no fuel", 5, { "Newtonian Physics", "Dogecoin Drive", "Ego Drive", "Hyperdrive", "Reality Distortion Field" }, { 0, 3000, 12000, 40000, 120000 }, { 0, .035f, .06f, .09f, .13f }, "/s" },
    { "ARMOR", "Speed you keep when you smash into things", 4, { "Soft Flesh", "Cybertruck Steel", "Stainless Exoskeleton", "Unbreakable Ego" }, { 0, 120, 900, 7000 }, { .45f, .62f, .78f, .92f }, "%" },
    { "MAGNET", "Pulls loot in from further away", 5, { "No Aura", "Reply Guy Aura", "Blue Check Aura", "Algorithm Boost", "Main Character Energy" }, { 0, 150, 700, 3000, 12000 }, { 0, 45, 85, 135, 210 }, "px" },
};

struct Mile { int kind; float need; const char* year; const char* title; const char* line; double bonus; const char* tag; };   // kind 0 distance, 1 altitude
static const Mile MILES[] = {
    { 0, 40, "1989", "NEW WORLD", "Moved to Canada with a backpack and a dream", 10, "" },
    { 0, 120, "1999", "ZIP2", "Sold his first company. Bought a McLaren. Crashed the McLaren.", 30, "" },
    { 0, 320, "2000", "PAYPAL", "Ousted as CEO while on honeymoon. Still got rich.", 80, "" },
    { 1, 40, "2002", "SPACEX", "Founded a rocket company to grow plants on Mars", 120, "SPACEX" },
    { 0, 800, "2004", "TESLA", "Joined a car company. Later legally became its founder.", 250, "" },
    { 1, 250, "2008", "FALCON 1", "Three rockets exploded. The fourth one didn't.", 500, "FALCON 1" },
    { 0, 2500, "2018", "BORING CO.", "Sold 20,000 flamethrowers. Totally normal.", 900, "" },
    { 1, 1000, "2019", "CYBERTRUCK", "Threw a steel ball at the bulletproof window. It broke.", 1500, "CYBERTRUCK" },
    { 1, 3000, "2022", "THE BIRD APP", "Bought it for $44B. Renamed it a letter.", 3000, "SPACE" },
    { 1, 10000, "2025", "STARLINK", "Owns the wifi of the entire sky", 6000, "STARLINK" },
    { 1, 40000, "2031", "THE MOON", "Annexed. Renamed Moon X. Moon stock up 400%.", 15000, "MOON" },
    { 1, 150000, "2040", "MARS", "Emperor of the Martian colony, as promised", 40000, "MARS" },
    { 1, 450000, "2077", "JUPITER", "Rebranded the gas giant as Xupiter", 100000, "JUPITER" },
    { 1, 1200000, "2500", "THE GALAXY", "Neuralink hivemind online. Everyone agrees with him.", 250000, "GALAXY" },
    { 1, 3000000, "FOREVER", "THE THRONE", "Immortal leader of the universe", 0, "THRONE" },
};
static const int NMILE = 15;

static const char* HEADLINES[] = {
    "LOCAL MAN FLUNG FROM GARAGE, CALLS IT 'A LEARNING EXPERIENCE'",
    "ANALYSTS: FLINGING YOURSELF IS 'NOT A BUSINESS MODEL'",
    "SHORT SELLERS LOSE BILLIONS, BLAME BLIMP",
    "CYBERTRUCK USED AS TRAMPOLINE, OWNERS 'NOT SURPRISED'",
    "FULL SELF-FLYING PROMISED BY NEXT YEAR, AGAIN",
    "DOGECOIN UP 400% AFTER MAN FLIES THROUGH IT",
    "SEC LAUNCHES SAUCER FLEET TO 'KEEP AN EYE ON THINGS'",
    "BIRDS REPORT RECORD NUMBER OF COLLISIONS WITH BILLIONAIRE",
    "MARS COLONY ANNOUNCED. MARS NOT CONSULTED.",
    "STUDY: 97% OF RAMPS NOT DESIGNED FOR HUMANS",
    "MAN REPLIES 'CONCERNING' TO HIS OWN TRAJECTORY",
    "NEURALINK MONKEY BEATS FOUNDER AT PONG, ASKS FOR RAISE",
    "TUNNEL COMPANY DIGS TUNNEL, FINDS SECOND TUNNEL",
    "KALE SMOOTHIE SALES SPIKE AS RICH MAN TRIES TO LIVE FOREVER",
    "BOARD APPROVES TRILLION-DOLLAR PAY PACKAGE FOR 'GOING UP'",
    "ROCKET LANDS ITSELF. FOUNDER DOES NOT.",
    "CEO: HUMANITY MUST BECOME MULTIPLANETARY 'BY TUESDAY'",
    "SATELLITES NOW OUTNUMBER STARS, ASTRONOMERS 'FINE WITH IT'",
    "MOON STOCK SPLITS 3-FOR-1",
    "HYPERLOOP FINALLY OPENS. IT IS A VERY LONG SLIDE.",
    "FLAMETHROWER RECALLED FOR 'THROWING FLAMES'",
    "OPINION: SHOULD ANYONE OWN THE SKY? THE SKY: 'PLEASE'",
    "GIRAFFES IN PRETORIA REPORT LOW-FLYING BILLIONAIRE",
    "CANADIAN MOOSE FILES NOISE COMPLAINT",
    "TEXAS WELCOMES NEW RESIDENT, STATE INCOME TAX STILL ZERO",
    "DOLPHINS: 'HE SKIPPED ACROSS US LIKE A STONE'",
    "NEW PODCAST EPISODE IS 9 HOURS LONG, MOSTLY WIND NOISE",
    "BIRD APP RENAMED AGAIN, NOW JUST A SOUND",
};
static const int NHEAD = sizeof(HEADLINES) / sizeof(HEADLINES[0]);

static const char* Q_LAUNCH[] = { "FIRST PRINCIPLES!", "TO MARS!", "FUNDING SECURED", "SHIP IT", "ITERATE!", "MUCH WOW", "LET THAT SINK IN", "HOLD MY FLAMETHROWER" };
static const char* Q_HIT[] = { "CONCERNING.", "LOOKING INTO IT", "FAKE NEWS", "OOF", "I'LL ALLOW IT", "THIS IS FINE", "HATERS" };
static const char* Q_GOOD[] = { "!!", "INTERESTING", "EXACTLY", "100%", "TRUE", "WOW", "EPIC" };
static const char* Q_LAND[] = { "WE LEARNED A LOT", "RAPID UNSCHEDULED DISASSEMBLY", "NEXT ONE GOES FURTHER", "THAT WAS THE PLAN" };
#define QN(a) ((int)(sizeof(a) / sizeof(a[0])))

static const char* INTRO[] = {
    "PRETORIA, 1971.",
    "A boy reads every science fiction book in the library.",
    "He decides humanity needs a backup planet.",
    "He decides he should be in charge of it.",
    "Forever.",
};
static const char* CREDITS[] = {
    "THE ETERNAL TECHNOKING",
    "",
    "CEO of Everything",
    "Chief Engineer of Reality",
    "Owner of the Sky, the Moon and most of the Wifi",
    "",
    "SPECIAL THANKS",
    "The short sellers, for the motivation",
    "The SEC, for the saucers",
    "Dogecoin, for finally being worth something",
    "Every bird he flew through",
    "The moose of Canada, sorry",
    "Mars, who was not consulted",
    "",
    "The universe has been renamed X.",
    "Everything is X now.",
    "",
    "THANK YOU FOR FLINGING",
};
static const int NCREDITS = sizeof(CREDITS) / sizeof(CREDITS[0]);

static std::string commas(double v) {
    char b[64]; snprintf(b, sizeof b, "%.0f", floor(v)); std::string s = b, o; int n = (int)s.size(); bool neg = s[0] == '-';
    for (int i = 0; i < n; i++) { o += s[i]; int r = n - 1 - i; if (r > 0 && r % 3 == 0 && !(neg && i == 0)) o += ','; }
    return o;
}
static std::string fmtDist(float m) { return m < 100000 ? commas(m) + " m" : commas(m / 1000) + " km"; }
static std::string fmtMoney(double M) {   // M is millions of dollars
    if (M < 0) return "-" + fmtMoney(-M);
    if (M < 1000) return "$" + commas(M) + "M";
    if (M < 1e6) return fmt("$%.2fB", M / 1e3);
    if (M < 1e9) return fmt("$%.2fT", M / 1e6);
    return fmt("$%.2fQ", M / 1e9);
}
