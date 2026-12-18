// CASH & FREEDOM - a Captain Murica shooting gallery in a Windows 3.1 window.
// Raw C++17 + Vulkan (loaded at runtime) + Win32. The whole window, chrome included, is painted on the CPU into an
// 800x560 canvas and presented through Vulkan. The Captain's height is read from the cursor right before every frame.
#include "draw.h"
#include "render.h"

static Img g_cv;            // the canvas
static Presenter g_pres;
static HWND g_hwnd; static HINSTANCE g_hinst;
static bool g_running = true, g_held = false, g_pressed = false, g_paused = false, g_minimized = false, g_space = false;
static int g_menu = -1, g_menuHot = -1;   // open drop-down
static int g_dialog = 0;                  // 0 none, 1 how to play, 2 about
static int g_scaleMode = 2; static bool g_showFps = false; static float g_fps = 0;
static char g_dir[MAX_PATH];

// ---------------------------------------------------------------- settings / high score
static void savePath(char* out, const char* name) { snprintf(out, MAX_PATH, "%s\\%s", g_dir, name); }
static void loadSave() {
    char p[MAX_PATH]; savePath(p, "murica.sav"); FILE* f = fopen(p, "r"); if (!f) return; char k[32]; long long v;
    while (fscanf(f, "%31s %lld", k, &v) == 2) { if (!strcmp(k, "hiscore")) g.hiscore = v; else if (!strcmp(k, "window")) g_scaleMode = clampi((int)v, 0, 2); else if (!strcmp(k, "sound")) g_au.sfxOn = v != 0; else if (!strcmp(k, "music")) g_au.musicOn = v != 0; }
    fclose(f);
}
static void writeSave() {
    if (g_test) return; char p[MAX_PATH]; savePath(p, "murica.sav"); FILE* f = fopen(p, "w"); if (!f) return;
    fprintf(f, "hiscore %lld\nwindow %d\nsound %d\nmusic %d\n", g.hiscore, g_scaleMode, g_au.sfxOn ? 1 : 0, g_au.musicOn ? 1 : 0); fclose(f);
}

static int curScale();
static float g_fastHz = 240;
// ---------------------------------------------------------------- Windows 3.1 chrome
static const int TB_Y = 4, TB_H = 19, MB_Y = 24, MB_H = 19, PN_Y = 44, PN_Y1 = 98;
struct MenuItem { const char* label; const char* key; int id; };
enum { M_NEW = 1, M_PAUSE, M_EXIT, M_SOUND, M_MUSIC, M_SMALL, M_MEDIUM, M_LARGE, M_FPS, M_HOWTO, M_ABOUT, M_MIN, M_CLOSE, M_BEAST };
static const MenuItem MENU_FILE[] = { { "New Game", "F2", M_NEW }, { "Pause", "P", M_PAUSE }, { 0, 0, 0 }, { "Exit", "Alt+F4", M_EXIT } };
static const MenuItem MENU_OPT[] = { { "Sound", "", M_SOUND }, { "Music", "", M_MUSIC }, { 0, 0, 0 }, { "Window 1x", "", M_SMALL }, { "Window 2x", "", M_MEDIUM }, { "Window 3x", "", M_LARGE }, { 0, 0, 0 }, { "Show FPS", "", M_FPS } };
static const MenuItem MENU_HELP[] = { { "How to Play", "F1", M_HOWTO }, { "Bestiary", "B", M_BEAST }, { 0, 0, 0 }, { "About CASH & FREEDOM...", "", M_ABOUT } };
static const MenuItem MENU_SYS[] = { { "Minimize", "", M_MIN }, { 0, 0, 0 }, { "Close", "Alt+F4", M_CLOSE } };
struct MenuDef { const char* title; const MenuItem* items; int n; int x; };
static MenuDef g_menus[4] = { { "File", MENU_FILE, 4, 6 }, { "Options", MENU_OPT, 8, 50 }, { "Help", MENU_HELP, 4, 122 }, { "", MENU_SYS, 3, 4 } };
static int menuTitleW(int i) { return textW(g_menus[i].title) + 14; }
static Game::R menuBox(int m) { int w = 0; for (int i = 0; i < g_menus[m].n; i++) if (g_menus[m].items[i].label) w = tmax(w, textW(g_menus[m].items[i].label) + textW(g_menus[m].items[i].key) + 50); int h = 4;
    for (int i = 0; i < g_menus[m].n; i++) h += g_menus[m].items[i].label ? 18 : 8; return { g_menus[m].x, m == 3 ? TB_Y + TB_H : MB_Y + MB_H, w, h }; }
static int menuItemAt(int m, int x, int y) { Game::R b = menuBox(m); if (!b.in(x, y)) return -1; int yy = b.y + 2; for (int i = 0; i < g_menus[m].n; i++) { int h = g_menus[m].items[i].label ? 18 : 8; if (y >= yy && y < yy + h) return g_menus[m].items[i].label ? i : -1; yy += h; } return -1; }
static bool menuChecked(int id) { return (id == M_SOUND && g_au.sfxOn) || (id == M_MUSIC && g_au.musicOn) || (id == M_SMALL && curScale() == 1) || (id == M_MEDIUM && curScale() == 2) || (id == M_LARGE && curScale() == 3) || (id == M_FPS && g_showFps) || (id == M_PAUSE && g_paused); }

static void drawChrome(Img& c) {
    // frame
    c.rect(0, 0, CW, CH, C_GRAY); c.frame(0, 0, CW, CH, BLACK); c.frame(3, 3, CW - 6, CH - 6, BLACK);
    for (int k = 0; k < 2; k++) { int y = k ? CH - 24 : 23; c.hline(0, 3, y, BLACK); c.hline(CW - 4, CW - 1, y, BLACK); int x = k ? CW - 24 : 23; c.vline(x, 0, 3, BLACK); c.vline(x, CH - 4, CH - 1, BLACK); }
    // title bar
    c.rect(4, TB_Y, CW - 8, TB_H, C_TITLE); textC(c, CW / 2, TB_Y + 6, "CASH & FREEDOM", WHITE, 1, true);
    c.rect(4, TB_Y, 19, TB_H, C_GRAY); c.vline(23, TB_Y, TB_Y + TB_H - 1, BLACK); c.rect(8, TB_Y + 8, 12, 3, WHITE); c.frame(7, TB_Y + 7, 14, 5, BLACK); c.rect(9, TB_Y + 12, 12, 1, C_DGRAY);
    int bx = CW - 4 - 19; c.vline(bx - 1, TB_Y, TB_Y + TB_H - 1, BLACK); c.rect(bx, TB_Y, 19, TB_H, C_GRAY); c.bevel(bx, TB_Y, 19, TB_H, true); c.bevel(bx + 1, TB_Y + 1, 17, TB_H - 2, true, WHITE, C_GRAY);
    for (int i = 0; i < 4; i++) c.hline(bx + 6 + i, bx + 12 - i, TB_Y + 7 + i, BLACK);
    c.hline(4, CW - 5, TB_Y + TB_H, BLACK);
    // menu bar
    c.rect(4, MB_Y, CW - 8, MB_H, WHITE);
    for (int i = 0; i < 3; i++) { int x = g_menus[i].x, w = menuTitleW(i); bool open = g_menu == i; if (open) c.rect(x, MB_Y + 1, w, MB_H - 2, C_TITLE);
        text(c, x + 7, MB_Y + 6, g_menus[i].title, open ? WHITE : BLACK); int uw = g_pf.adv[g_menus[i].title[0] - 32]; c.hline(x + 7, x + 6 + uw - 1, MB_Y + 16, open ? WHITE : BLACK); }
    c.hline(4, CW - 5, MB_Y + MB_H, BLACK);
    // status panel
    drawPanel(c, PN_Y, PN_Y1); c.hline(4, CW - 5, PN_Y1, BLACK);
}
static void drawMenu(Img& c) {
    if (g_menu < 0) return; Game::R b = menuBox(g_menu); c.rect(b.x + 2, b.y + 2, b.w, b.h, 0xff404040u); c.rect(b.x, b.y, b.w, b.h, WHITE); c.frame(b.x, b.y, b.w, b.h, BLACK);
    int y = b.y + 2;
    for (int i = 0; i < g_menus[g_menu].n; i++) { const MenuItem& it = g_menus[g_menu].items[i];
        if (!it.label) { c.hline(b.x + 1, b.x + b.w - 2, y + 3, BLACK); y += 8; continue; }
        bool hot = i == g_menuHot; if (hot) c.rect(b.x + 1, y, b.w - 2, 18, C_TITLE); u32 col = hot ? WHITE : BLACK;
        if (menuChecked(it.id)) { c.line(b.x + 6, y + 9, b.x + 8, y + 12, col, 1); c.line(b.x + 8, y + 12, b.x + 13, y + 5, col, 1); c.line(b.x + 7, y + 9, b.x + 9, y + 12, col, 1); }
        text(c, b.x + 18, y + 5, it.label, col); if (it.key && it.key[0]) text(c, b.x + b.w - 8 - textW(it.key), y + 5, it.key, col); y += 18; }
}
// ---------------------------------------------------------------- the bestiary: every menace, one page each
struct Beast { int type, spr, f0, nf; const char* name; const char* when; const char* l[3]; };
static const Beast BEASTS0[] = {
    { E_BALLOON, SP_BALLOON_R, 0, 2, "Party Balloon", "wave 1", { "Just floating by. Pop it for pocket change.", "Harmless. Probably.", "" } },
    { E_VULTURE, SP_VULTURE, 0, 2, "Bald Vulture", "wave 2", { "Not the bird on the money. Swoops at your height", "and from wave 8 it spits at you.", "Comes in V formations later on." } },
    { E_CHICKEN, SP_CHICKEN, 0, 2, "Rubber Chicken", "wave 2", { "Why did it cross the road? To get to your side.", "Flies in flapping flocks from wave 4.", "Squeaks when you hit it. Every time." } },
    { E_BEE, SP_BEE, 0, 2, "Killer Bee", "wave 3", { "Comes in swarms and chases your height.", "Buzz off.", "" } },
    { E_BURGER, SP_BURGER, 0, 2, "Angry Burger", "wave 3", { "Bounces in like it's on a trampoline.", "Spits pickles from wave 6.", "Hold the onions." } },
    { E_HOTDOG, SP_HOTDOG, 0, 2, "Hot Dog", "wave 3", { "A wiener dog in a bun. Fast, low, relentless.", "Runs in packs of three from wave 6.", "Frankly, it's the wurst." } },
    { E_TRASH, SP_TRASH, 0, 2, "Trash Can", "wave 3", { "Street furniture: soaks up bullets and hurts to bump.", "Lobs garbage from wave 4.", "Letting it roll past doesn't cost a feather." } },
    { E_REDCOAT, SP_REDCOAT, 0, 2, "Redcoat Balloonist", "wave 4", { "The British are coming, by hot-air balloon.", "Parks and fires musket volleys.", "Gives up and drifts home eventually." } },
    { E_CLOWN, SP_CLOWN, 0, 2, "Pie Clown", "wave 4", { "Hovers on his propeller beanie and", "lobs cream pies at you. Not funny.", "" } },
    { E_COUCH, SP_COUCH, 0, 2, "Couch Potato", "wave 4", { "Never gets up. Flies the whole sofa in and", "flings the TV remote at you instead.", "Two remotes from wave 13. Shoot them down." } },
    { E_DRONE, SP_DRONE, 0, 2, "Drone", "wave 5", { "Lines up with you, flashes red, then rams.", "Fires a pair of shots from wave 10.", "" } },
    { E_FRENCH, SP_FRENCH, 0, 2, "Frenchman", "wave 5", { "Strolls in, stops, hurls spinning baguettes.", "Two at a time from wave 12.", "Sacre bleu." } },
    { E_SCOOTER, SP_SCOOTER, 0, 2, "Scooter Guy", "wave 5", { "Floors it straight at you and steers for your row.", "Honks. Does not brake.", "" } },
    { E_JELLO, SP_JELLO, 0, 2, "Jell-O Mold", "wave 5", { "There's always room. Shoot a big one and it", "wobbles apart into two little ones.", "Contains fruit, allegedly." } },
    { E_TAXMAN, SP_TAXMAN, 0, 2, "Taxman", "wave 6", { "Jetpack, briefcase, tax forms. A form that hits", "you AUDITS you: -15% cash. Shoot them down.", "From wave 12 he shoots real bullets too." } },
    { E_BEETLE, SP_BEETLE, 0, 2, "Bug Car", "wave 6", { "Putters down its lane, honks, then floors it.", "Rams you if you're in its way.", "" } },
    { E_TLIGHT, SP_TLIGHT, 0, 3, "Traffic Light", "wave 6", { "Green: rolls in. Yellow: slows down.", "Red: stops dead and fires a volley.", "An obstacle: drifting past is free." } },
    { E_MIL, SP_MIL, 0, 2, "Mother-in-Law", "wave 6", { "Staying the whole week. Nags, then hurls", "rolling pins. Two at a time from wave 14.", "Take her... please." } },
    { E_UFO, SP_UFO, 0, 2, "UFO", "wave 7", { "Hunts your height, then fires a laser line", "straight down the row. Leaves when bored.", "" } },
    { E_CAMPOLE, SP_CAMPOLE, 0, 2, "Camera Pole", "wave 7", { "Smile, you're on camera. Fires tracers at you.", "Stands on the bottom edge. Tough.", "An obstacle: drifting past is free." } },
    { E_SQUARE, SP_SQUARE, 0, 2, "The Square", "wave 7", { "Strictly by the book. Only moves in straight", "lines and fires its bullets in a neat square.", "Two squares from wave 12. Daddy-o, he's tough." } },
    { E_HAT, SP_HAT, 0, 2, "Cowboy Hat", "wave 4", { "Ten gallons of attitude, sailing in on the wind.", "Rams you if you let it.", "" } },
    { E_TEA, SP_TEA, 0, 2, "Sweet Tea", "wave 4", { "Fires ice cubes three at a time. Hurt it and the", "SUGAR RUSH kicks in: faster, wilder, more ice.", "Bless your heart." } },
    { E_FRIED, SP_FRIED, 0, 2, "Fried Chicken", "wave 5", { "An angry bucket. Parks and pelts you with", "drumsticks. Two at a time from wave 12.", "Finger lickin' dangerous." } },
    { E_SODA, SP_SODA, 0, 2, "Doc Soda", "wave 5", { "Somebody shook it. Rattles for a second, then", "blasts off at you on its own fizz.", "" } },
    { E_STOCK, SP_STOCK, 0, 2, "The Stock Market", "wave 6", { "Jumps up and down at random. Every so often", "it CRASHES straight to the floor.", "Past performance is no guarantee." } },
    { E_COP, SP_COP, 0, 2, "Police Car", "wave 7", { "Pulls up with the lights going, the officer", "fires a few rounds, then floors it past you.", "Don't let it get past." } },
    { E_LONGHORN, SP_LONGHORN, 0, 2, "Longhorn", "wave 8", { "Ambles in, paws the dirt, snorts... then", "charges straight down your row. Move.", "Everything's bigger in Texas, horns included." } },
    { E_BULL, SP_BULL, 0, 2, "Bull Market", "wave 9", { "Charges in on a diagonal, heading up.", "Bounces off the edges.", "" } },
    { E_BEAR, SP_BEAR, 0, 2, "Bear Market", "wave 9", { "Charges in on a diagonal, heading down,", "and swipes when it gets close.", "" } },
    { E_DONKEY, SP_DONKEY, 0, 2, "Donkey", "wave 10", { "Trots in, turns round and bucks horseshoes.", "Two at a time from wave 14. Stubborn.", "Brings the elephant along. Election season." } },
    { E_ELEPHANT, SP_ELEPHANT, 0, 2, "Elephant", "wave 10", { "Big, slow and very tough. Hoses you down", "with a trunkful of water.", "Never forgets. Never votes for the donkey." } },
    { E_TURKEY, SP_TURKEY, 0, 2, "Turkey", "wave 3", { "Legging it before Thanksgiving dinner.", "Sometimes drops a feather when you get it.", "Gobble gobble." } },
    { E_PIE, SP_PIE, 0, 2, "Pumpkin Pie", "wave 3", { "A whole pie, thrown like a discus.", "Fast and wobbly. Don't let it land on you.", "" } },
    { E_GINGER, SP_GINGER, 0, 2, "Gingerbread Man", "wave 4", { "Run, run, as fast as you can.", "Zig-zags and hops. You CAN catch him.", "" } },
    { E_DOLLAR, SP_DOLLAR, 0, 2, "Dollar Bill", "wave 4", { "One dollar, flapping like a bird.", "Shoot it for a pile of cash and a money bag.", "In this game, money literally flies." } },
    { E_CRACKER, SP_CRACKER, 0, 2, "Firecracker", "wave 5", { "Runs at you with its fuse lit, then goes BANG", "in a ring of shots. Shoot it early, near its", "friends: the blast hurts THEM." } },
    { E_SNOWMAN, SP_SNOWMAN, 0, 2, "Snowman", "wave 5", { "Slides in and lobs snowballs.", "Three at a time from wave 12.", "Melts when shot. Obviously." } },
    { E_WASH, SP_WASH, 0, 2, "George Washington", "wave 6", { "The first president. Cannot tell a lie, but", "can throw a hatchet. Two from wave 15.", "" } },
    { E_ASTRO, SP_ASTRO, 0, 2, "Astronaut", "wave 6", { "Moon-bounces across in low gravity.", "One small step for man, one big hitbox.", "" } },
    { E_BOTTLE, SP_BOTTLE, 0, 2, "Bottle Rocket", "wave 7", { "Screams in on a zig-zag, then bursts into", "a ring of sparks. Pop it before it pops.", "" } },
    { E_LINCOLN, SP_LINCOLN, 0, 2, "Abe Lincoln", "wave 8", { "Stovepipe hat, chin beard, a spread of", "pennies. Honestly.", "" } },
    { E_ROCKET, SP_ROCKETSHIP, 0, 2, "Moon Rocket", "wave 8", { "Launches from the ground and climbs.", "Reach the top and it breaks up, raining debris.", "Houston, we have a problem." } },
    { E_XTREE, SP_XTREE, 0, 2, "Christmas Tree", "wave 9", { "Drifts by along the ground firing ornaments.", "An obstacle: drifting past is free.", "" } },
    { E_LANDER, SP_LANDER, 0, 2, "Lunar Lander", "wave 9", { "Comes down from the top to your height,", "then fires laser lines across the row.", "The Eagle has landed. On you." } },
    { E_BELL, SP_BELL, 0, 2, "Liberty Bell", "wave 11", { "Swings in and rings out a full ring of shots.", "Find the gaps.", "Let freedom ring. Loudly." } },
    { E_TEDDY, SP_TEDDY, 0, 2, "Teddy Roosevelt", "wave 11", { "Speaks softly. Then charges down your row", "with a big stick. BULLY!", "" } },
    { E_SAM, SP_SAM, 0, 2, "Uncle Sam", "wave 13", { "He wants YOU. Stops, points, and fires", "a fan of stars. Tough.", "" } },
    { E_BASEBALL, SP_BASEBALL, 0, 2, "Curveball", "wave 3", { "Comes in fast and breaks toward you.", "Batter up.", "" } },
    { E_FOOTBALL, SP_FOOTBALL, 0, 2, "Football", "wave 4", { "A perfect spiral, weaving down the field.", "Intercept it.", "" } },
    { E_APIE, SP_APIE, 0, 2, "Apple Pie", "wave 5", { "Fresh from the windowsill, steaming. Hovers", "and lobs hot apples. Three from wave 12.", "As American as... you know." } },
    { E_PITCHER, SP_PITCHER, 0, 2, "Pitcher", "wave 6", { "Takes the mound and throws fastballs.", "From wave 12 he mixes in curveballs.", "Stee-rike!" } },
    { E_PICKUP, SP_PICKUP, 0, 2, "Pickup Truck", "wave 7", { "Lifted, flag flying, roaring down its lane.", "The dog in the back throws spare tires.", "Good boy. Bad truck." } },
    { E_LINEBACKER, SP_LINEBACKER, 0, 2, "Linebacker", "wave 8", { "Lines up, reads your row, then blitzes -", "juking left and right on the way in.", "Hut! Hut!" } },
    { E_HOLLY, SP_HOLLY, 0, 2, "Hollywood Sign", "wave 10", { "Rolls along the bottom on its hillside.", "Its spotlights fire beams at you.", "Obstacle: huge, tough, and drifting past is free." } },
    { E_PYRAMID, SP_PYRAMID, 0, 2, "Bait Shop Pyramid", "wave 11", { "A giant glass megastore slides in along the", "ground, casts fans of lures and releases bass.", "Tough. Bring it down for 3 bags + a power-up." } },
    { E_BASS, SP_BASS, 0, 2, "Largemouth Bass", "from the pyramid", { "Flops across the floor in big leaps.", "More per release in later waves.", "Catch and release!" } },
    { E_SMORE, SP_SMORE, 0, 2, "S'more", "wave 3", { "A marshmallow on a stick. Hovers, then", "catches fire and flicks flaming goo.", "Shoot it before it's toasted." } },
    { E_PBJ, SP_PBJ, 0, 2, "PB&J", "wave 4", { "Cut on the diagonal, like Mom made it.", "Lobs globs of grape jelly.", "Crusts off!" } },
    { E_R66, SP_R66, 0, 2, "Route 66", "wave 5", { "A highway shield cruising down a winding", "road: fast, with sharp switchbacks.", "Get your kicks." } },
    { E_RANCH, SP_RANCH, 0, 2, "Ranch Bottle", "wave 6", { "Parks and squirts a long, sweeping stream", "of dressing across your row.", "Goes on everything. Including you." } },
    { E_GRILL, SP_GRILL, 0, 2, "Backyard Grill", "wave 7", { "A kettle grill on wheels, smoking away.", "Flings racks of ribs. Three from wave 13.", "Well done!" } },
    { E_DOGCART, SP_DOGCART, 0, 2, "Hot Dog Cart", "wave 9", { "Parks and launches live hot dogs at you.", "More per launch in later waves.", "Get 'em while they're hot!" } },
    { E_CHICKSAND, SP_CHICKSAND, 0, 2, "Chicken Sandwich", "wave 4", { "Flaps its bun and sprays waffle fries.", "Very polite about it. My pleasure!", "Closed Sundays (really: check your calendar)." } },
    { E_F22, SP_F22, 0, 2, "F-22 Raptor", "wave 6", { "Screams through on afterburner and fires", "one heat-seeker that steers after you", "for a couple of seconds. Shoot it down." } },
    { E_CART, SP_CART, 0, 2, "Bulk Club Cart", "wave 7", { "A warehouse-club cart heaped with bulk buys.", "Flings 48-packs of toilet paper. Tough.", "Drops a money bag: you saved so much." } },
    { E_F35, SP_F35, 0, 2, "F-35 Lightning", "wave 9", { "Comes in hot, then hovers on its lift fan", "to line you up and fire bursts.", "Then it blasts off. Very expensive." } },
    { E_CHINOOK, SP_CHINOOK, 0, 2, "Chinook", "wave 10", { "The twin-rotor workhorse. Hovers above", "your row and drops supply crates on you.", "Two at a time from wave 14." } },
    { E_B2, SP_B2, 0, 2, "B-2 Spirit", "wave 12", { "The stealth bomber. Fades in and out of", "sight while carpet-bombing the field.", "Still hittable when you can't see it." } },
    { E_BLIMP, SP_BLIMP, 0, 2, "Tax Blimp", "wave 8", { "Huge and slow. Drops cannonballs and", "releases bees. Drops goodies when popped.", "" } },
    { E_MOTHER, SP_MOTHER, 0, 2, "THE MOTHERSHIP", "boss, wave 11", { "Laser fans, drone squadrons, bullet rings.", "Comes back every 22 waves, tougher.", "" } },
    { E_KING, SP_KING, 0, 2, "THE TAXMAN KING", "boss, wave 22", { "Tax form spreads, Taxman escorts, and the", "AUDIT beam down your row. Move!", "" } },
    { E_GOLDEAGLE, SP_EAGLE, 2, 2, "Golden Eagle", "bonus", { "Zips across the top now and then.", "Shoot it for a power-up and a bag of cash.", "" } },
    { E_GOLD, SP_GOLD, 0, 2, "Gold Bar", "wave 5, rare", { "Tumbles by now and then. Chase it down", "for three money bags.", "Struck gold!" } },
    { E_SILVER, SP_SILVER, 0, 2, "Silver Dollar", "wave 3, rare", { "Rolls through the air. Shoot it for", "a money bag. Hi-yo, Silver!", "" } },
    { E_FLAG, SP_FLAG, 0, 2, "Old Glory", "bonus", { "The flag flies by now and then. Shoot it", "and the country has your back: a Star Shield", "plus a power-up." } },
    { E_SR71, SP_SR71, 0, 2, "SR-71 Blackbird", "wave 4, rare", { "Crosses the whole field in under a second", "with a sonic boom. Tag it for a power-up", "and a money bag. Mach 3!" } },
    { E_SLEIGH, SP_SLEIGH, 0, 2, "Santa's Sleigh", "bonus", { "Crosses the sky now and then. Shoot it down", "for two power-ups and a bag of cash.", "Ho ho ho." } },
    { E_CONST, SP_CONST, 0, 2, "The Constitution", "bonus", { "Drifts by now and then. Shoot it to amend it:", "a power-up, a feather and a bag of cash.", "We the People approve." } },
    { E_CARRIER, SP_BALLOON_B, 0, 2, "Star Balloon", "bonus", { "Carries a star badge. Pop it and", "shoot the badge for a power-up.", "" } },
};
// the hand-written pages, then one page per roster.h row (its bonus targets go last with the others)
static const std::vector<Beast>& beastList() {
    static std::vector<Beast> v;
    if (v.empty()) {
        int n0 = (int)(sizeof BEASTS0 / sizeof BEASTS0[0]), firstBonus = n0; for (int i = 0; i < n0; i++) if (BEASTS0[i].type == E_BLIMP) { firstBonus = i; break; }   // the roster goes in before the blimp, the bosses and the bonus targets
        v.assign(BEASTS0, BEASTS0 + firstBonus);
        std::vector<Beast> bonus;
#define X(ID, NM, HP, VAL, HW, HH, WV, WT, MV, SPD, AT, SH, RT, COL, FL, KILL, HURT, L1, L2, L3) \
        { Beast b = { E_##ID, SP_##ID, 0, 2, NM, ((FL) & F_BONUS) ? "bonus, wave " #WV : "wave " #WV, { L1, L2, L3 } }; if ((FL) & F_BONUS) bonus.push_back(b); else v.push_back(b); }
        ROSTER(X)
#undef X
        v.insert(v.end(), BEASTS0 + firstBonus, BEASTS0 + n0); v.insert(v.end(), bonus.begin(), bonus.end());
    }
    return v;
}
#define BEASTS beastList()
#define NBEASTS ((int)beastList().size())
static const int STRIP = 64;   // thumbnails per strip page (4 rows of 16): the strip shows the page holding the current one
static int g_beast = 0;
static const int BX = CW / 2 - 300, BY = PF_Y + 30, BW = 600, BH = 390;
static Game::R beastPrev() { return { BX + 16, BY + BH - 44, 90, 26 }; }
static Game::R beastNext() { return { BX + 166, BY + BH - 44, 90, 26 }; }
static Game::R beastOk() { return { BX + BW - 100, BY + BH - 44, 80, 26 }; }
static void beastStep(int d) { g_beast = (g_beast + d + NBEASTS) % NBEASTS; g_au.play(S_CLICK, 0.3f); }
static void drawBestiary(Img& c) {
    const Beast& b = BEASTS[g_beast]; const EDef& d = EDEFS[b.type];
    dialogBox(c, BX, BY, BW, BH, "Bestiary");
    // the specimen, animated, at the biggest whole-number zoom that fits the box
    int sx = BX + 16, sy = BY + 32, sw = 240, sh = 300; c.rect(sx, sy, sw, sh, C_FIELD); c.frame(sx - 1, sy - 1, sw + 2, sh + 2, BLACK); c.bevel(sx - 2, sy - 2, sw + 4, sh + 4, false);
    int fr = b.f0 + (int)(GetTickCount() / 160) % b.nf; const Img& im = g_spr[b.spr].f[fr];
    int sc = clampi(tmin((sw - 16) / im.w, (sh - 16) / im.h), 1, 3);
    c.clip(sx, sy, sw, sh); c.blitScaled(im, (float)(sx + sw / 2 - im.w * sc / 2), (float)(sy + sh / 2 - im.h * sc / 2), (float)sc); c.clip(PF_X, PF_Y, PF_W, PF_H);
    // the file on it
    int tx = BX + 276, ty = BY + 36;
    text(c, tx, ty, b.name, BLACK, 2, true);
    const char* kind = b.type == E_MOTHER || b.type == E_KING ? "Boss" : !d.hostile ? "Bonus target" : d.obstacle ? "Obstacle" : "Enemy";
    char ln[96]; int y = ty + 36;
    snprintf(ln, sizeof ln, "Type:  %s", kind); text(c, tx, y, ln, BLACK); y += 18;
    snprintf(ln, sizeof ln, "First seen:  %s", b.when); text(c, tx, y, ln, BLACK); y += 18;
    bool scales = b.type != E_BALLOON && b.type != E_CARRIER && b.type != E_BEE;
    snprintf(ln, sizeof ln, "Toughness:  %.0f hp%s", d.hp, scales ? ", more every wave" : ""); text(c, tx, y, ln, BLACK); y += 18;
    char m[32]; fmtMoney(m, sizeof m, d.value); snprintf(ln, sizeof ln, "Bounty:  %s", m); text(c, tx, y, "Bounty:", BLACK); textSh(c, tx + textW("Bounty:  "), y, m, C_MONEY); y += 30;
    c.hline(tx, BX + BW - 20, y - 8, C_DGRAY); c.hline(tx, BX + BW - 20, y - 7, WHITE);
    for (int i = 0; i < 3; i++) if (b.l[i][0]) { text(c, tx, y, b.l[i], BLACK); y += 18; }
    // paging
    Game::R p = beastPrev(), n = beastNext(), ok = beastOk();
    button(c, p.x, p.y, p.w, p.h, "< Prev", true, p.in(g_mouseX, g_mouseY)); button(c, n.x, n.y, n.w, n.h, "Next >", true, n.in(g_mouseX, g_mouseY));
    snprintf(ln, sizeof ln, "%d / %d", g_beast + 1, NBEASTS); textC(c, BX + 136, p.y + 9, ln, BLACK);
    button(c, ok.x, ok.y, ok.w, ok.h, "OK", true, ok.in(g_mouseX, g_mouseY), true);
    // a little strip of everyone, the current one boxed: click any to jump
    int pg0 = g_beast / STRIP * STRIP; for (int i = pg0; i < tmin(NBEASTS, pg0 + STRIP); i++) { int x = tx + (i % 16) * 19, yy = BY + BH - 126 + (i % STRIP / 16) * 19; c.rect(x, yy, 17, 17, i == g_beast ? C_TITLE : C_FIELD); c.frame(x - 1, yy - 1, 19, 19, BLACK);
        const Img& t = g_spr[BEASTS[i].spr].f[BEASTS[i].f0]; float k = tmin(15.0f / t.w, 15.0f / t.h); c.clip(x, yy, 17, 17);
        if (k >= 1) c.blit(t, x + 8 - t.w / 2, yy + 8 - t.h / 2); else c.blitScaled(t, x + 8 - t.w * k / 2, yy + 8 - t.h * k / 2, k); c.clip(PF_X, PF_Y, PF_W, PF_H); }
    snprintf(ln, sizeof ln, "Wheel/arrows to flip.  PgUp/PgDn: strip %d of %d", g_beast / STRIP + 1, (NBEASTS + STRIP - 1) / STRIP); text(c, tx, BY + BH - 142, ln, C_DGRAY);
}
static int beastStripAt(int x, int y) { int tx = BX + 276, pg0 = g_beast / STRIP * STRIP; for (int i = pg0; i < tmin(NBEASTS, pg0 + STRIP); i++) { int bx = tx + (i % 16) * 19, by = BY + BH - 126 + (i % STRIP / 16) * 19; if (x >= bx && x < bx + 17 && y >= by && y < by + 17) return i; } return -1; }

static Game::R dialogOk() { return { CW / 2 - 40, PF_Y + 330, 80, 26 }; }
static void drawDialog(Img& c) {
    if (!g_dialog) return; c.clip(PF_X, PF_Y, PF_W, PF_H);
    if (g_dialog == 3) { drawBestiary(c); c.noclip(); return; }
    int w = 480, h = 290, x = CW / 2 - w / 2, y = PF_Y + 70; dialogBox(c, x, y, w, h, g_dialog == 1 ? "How to Play" : "About CASH & FREEDOM");
    static const char* HOW[] = { "Your mouse's height IS Captain Murica's height. No lag, no", "easing - he goes exactly where the pointer goes.", "",
        "Hold the left button to keep firing (full auto).", "Right click (or R) reloads early. Space also shoots.", "",
        "Shoot the blue star badges for power-ups, the money for cash,", "and the feathers for health. Tax forms don't hurt... they AUDIT.", "",
        "Between waves, spend your cash in the Freedom Store.", "Survive 22 waves to defeat THE TAXMAN KING." };
    static const char* ABOUT[] = { "CASH & FREEDOM", "", "A shooting gallery in the spirit of the old", "Windows 3.1 bow-and-arrow games.", "",
        "Starring Captain Murica.", "", "C++17, Vulkan and Win32. No libraries.", "Music: Yankee Doodle (traditional).", "", "Made in the sweatshop." };
    const char** L = g_dialog == 1 ? HOW : ABOUT; int n = 11;
    for (int i = 0; i < n; i++) text(c, x + 20, y + 34 + i * 18, L[i], BLACK, 1, g_dialog == 2 && i == 0);
    Game::R r = dialogOk(); button(c, r.x, r.y, r.w, r.h, "OK", true, r.in(g_mouseX, g_mouseY), true);
    c.noclip();
}
static void drawPause(Img& c) {
    c.clip(PF_X, PF_Y, PF_W, PF_H); int w = 260, h = 100, x = CW / 2 - w / 2, y = PF_Y + 150; dialogBox(c, x, y, w, h, "Paused");
    textC(c, CW / 2, y + 40, "The fight for freedom is on hold.", BLACK); textC(c, CW / 2, y + 60, "Click or press P to continue.", BLACK); c.noclip();
}
// goochie's 20-colour palette: the finished frame is snapped to it, so every pixel on screen is one of these
static const u32 PALETTE[20] = { 0x000000, 0x555555, 0xaaaaaa, 0xffffff, 0xffee99, 0x550000, 0xaa0000, 0xaa5500, 0xff7722, 0xffbb22,
                                 0x003322, 0x005500, 0x00aa00, 0x33ff22, 0xffff44, 0x000055, 0x0000bb, 0x5555ff, 0x00aaaa, 0x33ffff };
static u32 g_palLut[32768];
static void buildPalette() {   // 15-bit colour -> nearest palette entry ("redmean" distance, close to how eyes weigh it)
    for (int i = 0; i < 32768; i++) {
        int r = ((i >> 10) & 31) * 255 / 31, gg = ((i >> 5) & 31) * 255 / 31, b = (i & 31) * 255 / 31; float best = 1e30f; u32 bc = 0;
        for (u32 p : PALETTE) { int pr = (p >> 16) & 255, pg = (p >> 8) & 255, pb = p & 255; float rm = (r + pr) * 0.5f, dr = (float)(r - pr), dg = (float)(gg - pg), db = (float)(b - pb);
            float d = (2 + rm / 256) * dr * dr + 4 * dg * dg + (2 + (255 - rm) / 256) * db * db; if (d < best) { best = d; bc = p; } }
        g_palLut[i] = 0xff000000u | bc; }
}
static void quantize(Img& c) { for (auto& v : c.p) v = g_palLut[((v >> 9) & 0x7c00) | ((v >> 6) & 0x3e0) | ((v >> 3) & 31)]; }
static void renderAll(Img& c) {
    drawChrome(c);
    drawWorld(c);
    if (g.state == Game::ST_TITLE) drawTitle(c);
    if (g.state == Game::ST_OVER) drawOver(c);
    if (g_paused && g.state == Game::ST_PLAY && !g_dialog) drawPause(c);
    drawDialog(c);
    drawMenu(c);
    if (g_showFps) { char b[32]; snprintf(b, sizeof b, "%.0f fps", g_fps); textOut(c, PF_X + 6, (int)PF_B - 16, b, WHITE); }
    quantize(c);
}

// ---------------------------------------------------------------- window sizing
// pixel perfect: the window is always a whole multiple of the 800x560 canvas (1x, 2x, 3x), the biggest that fits
static int maxScale() { RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); return tmax(1, tmin((int)(wa.right - wa.left) / CW, (int)(wa.bottom - wa.top) / CH)); }
static int curScale() { return clampi(g_scaleMode + 1, 1, maxScale()); }
static void applyScale(bool center) {
    int s = curScale(); int w = CW * s, h = CH * s;
    RECT wr; GetWindowRect(g_hwnd, &wr); int x = wr.left, y = wr.top;
    if (center) { RECT wa; SystemParametersInfoA(SPI_GETWORKAREA, 0, &wa, 0); x = wa.left + (wa.right - wa.left - w) / 2; y = wa.top + (wa.bottom - wa.top - h) / 2; }
    SetWindowPos(g_hwnd, 0, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}
static void toCanvas(int cx, int cy, int* x, int* y) {   // same whole-number scale and centring as the presenter
    RECT r; GetClientRect(g_hwnd, &r); int s = tmax(1, tmin((int)r.right / CW, (int)r.bottom / CH)); int ox = (r.right - CW * s) / 2, oy = (r.bottom - CH * s) / 2;
    int dx = cx - ox, dy = cy - oy; *x = dx >= 0 ? dx / s : -1 - (-dx - 1) / s; *y = dy >= 0 ? dy / s : -1 - (-dy - 1) / s; }

// ---------------------------------------------------------------- input
static void doMenu(int id) {
    g_au.play(S_CLICK, 0.4f);
    switch (id) {
        case M_NEW: g.newGame(); g_paused = false; break;
        case M_PAUSE: if (g.state == Game::ST_PLAY) g_paused = !g_paused; break;
        case M_EXIT: case M_CLOSE: PostMessageA(g_hwnd, WM_CLOSE, 0, 0); break;
        case M_SOUND: g_au.sfxOn = !g_au.sfxOn; writeSave(); break;
        case M_MUSIC: g_au.musicOn = !g_au.musicOn; writeSave(); break;
        case M_SMALL: g_scaleMode = 0; applyScale(true); writeSave(); break;
        case M_MEDIUM: g_scaleMode = 1; applyScale(true); writeSave(); break;
        case M_LARGE: g_scaleMode = 2; applyScale(true); writeSave(); break;
        case M_FPS: g_showFps = !g_showFps; break;
        case M_HOWTO: g_dialog = 1; break;
        case M_ABOUT: g_dialog = 2; break;
        case M_BEAST: g_dialog = 3; break;
        case M_MIN: ShowWindow(g_hwnd, SW_MINIMIZE); break;
    }
}
static bool inField(int x, int y) { return x >= PF_X && y >= PF_Y && x < PF_R && y < PF_B; }
static bool cursorHidden() { return g.state == Game::ST_PLAY && !g_paused && g_menu < 0 && !g_dialog && inField(g_mouseX, g_mouseY); }
static void onClick(int x, int y) {
    if (g_menu >= 0) { int it = menuItemAt(g_menu, x, y); int m = g_menu; g_menu = -1; if (it >= 0) { doMenu(g_menus[m].items[it].id); return; }
        for (int i = 0; i < 3; i++) if (y >= MB_Y && y < MB_Y + MB_H && x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i) && i != m) { g_menu = i; g_menuHot = -1; } return; }
    if (y >= MB_Y && y < MB_Y + MB_H) { for (int i = 0; i < 3; i++) if (x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i)) { g_menu = i; g_menuHot = -1; g_au.play(S_CLICK, 0.3f); } return; }
    if (y >= TB_Y && y < TB_Y + TB_H) { if (x < 23) { g_menu = 3; g_menuHot = -1; } else if (x >= CW - 24) ShowWindow(g_hwnd, SW_MINIMIZE); return; }
    if (g_dialog == 3) { int k = beastStripAt(x, y);
        if (beastOk().in(x, y)) { g_dialog = 0; g_au.play(S_CLICK, 0.4f); } else if (beastPrev().in(x, y)) beastStep(-1); else if (beastNext().in(x, y)) beastStep(1); else if (k >= 0) { g_beast = k; g_au.play(S_CLICK, 0.3f); }
        return; }
    if (g_dialog) { if (dialogOk().in(x, y)) { g_dialog = 0; g_au.play(S_CLICK, 0.4f); } return; }
    if (!inField(x, y)) return;
    if (g_paused) { g_paused = false; return; }
    switch (g.state) {
        case Game::ST_TITLE: g.newGame(); break;
        case Game::ST_PLAY: g_pressed = true; g_held = true; break;
        case Game::ST_SHOP: g.shopClick(x, y); break;
        case Game::ST_OVER: if (g.overT > 1 && overButton().in(x, y)) { writeSave(); g.newGame(); } break;
        default: break;
    }
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
        case WM_CLOSE: g_running = false; return 0;
        case WM_DESTROY: g_running = false; return 0;
        case WM_NCHITTEST: { POINT p = { (short)LOWORD(l), (short)HIWORD(l) }; ScreenToClient(h, &p); int x, y; toCanvas(p.x, p.y, &x, &y); if (y >= TB_Y && y < TB_Y + TB_H && x >= 24 && x < CW - 24 && g_menu < 0) return HTCAPTION; return HTCLIENT; }
        case WM_SETCURSOR: if (LOWORD(l) == HTCLIENT) { SetCursor(cursorHidden() ? NULL : LoadCursor(NULL, IDC_ARROW)); return TRUE; } break;
        case WM_SIZE: g_minimized = w == SIZE_MINIMIZED; if (!g_minimized) g_pres.dirty = true; return 0;
        case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) { g_held = false; g_space = false; if (g.state == Game::ST_PLAY) g_paused = true; g_menu = -1; } return 0;
        case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { SetCapture(h); int x, y; toCanvas((short)LOWORD(l), (short)HIWORD(l), &x, &y); onClick(x, y); return 0; }
        case WM_LBUTTONUP: g_held = false; ReleaseCapture(); return 0;
        case WM_RBUTTONDOWN: case WM_RBUTTONDBLCLK: if (g.state == Game::ST_PLAY && !g_paused) { if (g.reloadT > 0) g.tryQuickReload(); else if (g.ammo < g.magSize()) g.startReload(); } return 0;
        case WM_MOUSEMOVE: { int x, y; toCanvas((short)LOWORD(l), (short)HIWORD(l), &x, &y); if (g_menu >= 0) { g_menuHot = menuItemAt(g_menu, x, y);
            if (y >= MB_Y && y < MB_Y + MB_H && g_menu < 3) for (int i = 0; i < 3; i++) if (x >= g_menus[i].x && x < g_menus[i].x + menuTitleW(i)) g_menu = i; } return 0; }
        case WM_MOUSEWHEEL: if (g_dialog == 3) beastStep(GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1); return 0;
        case WM_KEYDOWN:
            if (g_dialog == 3 && w == VK_PRIOR) { g_beast = (g_beast / STRIP * STRIP - STRIP + NBEASTS * 2) % NBEASTS; g_beast -= g_beast % STRIP; g_au.play(S_CLICK, 0.3f); return 0; }
            if (g_dialog == 3 && w == VK_NEXT) { g_beast = g_beast / STRIP * STRIP + STRIP; if (g_beast >= NBEASTS) g_beast = 0; g_au.play(S_CLICK, 0.3f); return 0; }
            if (g_dialog == 3 && (w == VK_LEFT || w == VK_UP)) { beastStep(-1); return 0; }
            if (g_dialog == 3 && (w == VK_RIGHT || w == VK_DOWN)) { beastStep(1); return 0; }
            if (g_dialog == 3 && (w == VK_RETURN || w == 'B')) { g_dialog = 0; return 0; }
            if (w == 'B' && !g_dialog && g_menu < 0) { g_dialog = 3; return 0; }
            if (w == VK_F2) { g.newGame(); g_paused = false; g_menu = -1; }
            else if (w == VK_F1) g_dialog = 1;
            else if (w == 'P' || w == VK_PAUSE) { if (g.state == Game::ST_PLAY) g_paused = !g_paused; }
            else if (w == VK_ESCAPE) { if (g_menu >= 0) g_menu = -1; else if (g_dialog) g_dialog = 0; else if (g.state == Game::ST_PLAY) g_paused = !g_paused; }
            else if (w == 'R') { if (g.state == Game::ST_PLAY && !g_paused && g.ammo < g.magSize()) g.startReload(); }
            else if (w == VK_SPACE) { if (!(l & 0x40000000)) { g_space = true; g_pressed = true; if (g_paused) g_paused = false; } }
            else if (w == VK_RETURN) { if (g.state == Game::ST_TITLE) g.newGame(); else if (g.state == Game::ST_SHOP) g.closeShop(); else if (g.state == Game::ST_OVER && g.overT > 1) g.newGame(); }
            return 0;
        case WM_KEYUP: if (w == VK_SPACE) g_space = false; return 0;
        case WM_SYSCOMMAND: if ((w & 0xfff0) == SC_KEYMENU) return 0; break;
        case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcA(h, m, w, l);
}

// ---------------------------------------------------------------- self test (headless: the canvas is CPU, so no window is needed)
static void writePng(const char* path, const Img& im) {
    int w = im.w, h = im.h; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { u32 c = im.p[(size_t)y * w + x]; raw.push_back((u8)cR(c)); raw.push_back((u8)cG(c)); raw.push_back((u8)cB(c)); } }
    static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
    auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
    while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
    u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
}
static void shot(const char* name) { char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\%s.png", g_dir, name); renderAll(g_cv); writePng(p, g_cv); LOG("shot %s", name); }
static float botAim() {   // aim at whatever is closest to the left edge; dodge, but like a person (sometimes not at all)
    const Enemy* best = 0; for (auto& e : g.en) if (!e.dead && e.x < PF_R && e.x > 230 && (!best || e.x < best->x)) best = &e;
    if ((g.beamWarn > 0 || g.beamT > 0) && fabsf(g.beamY - g.aimY) < 80) return g.beamY > PF_Y + PF_H / 2 ? PF_Y + 40.0f : PF_B - 40;
    if (g_rng.chance(0.35f)) return best ? best->y : g.aimY;
    for (auto& s : g.es) if (!s.dead && s.x < 260 && s.vx < 0 && fabsf(s.y - g.aimY) < 60) return clampf(s.y > g.aimY ? s.y - 110 : s.y + 110, PF_Y + 20.0f, PF_B - 20);   // dodge shots
    for (auto& e : g.en) if (!e.dead && EDEFS[e.type].hostile && e.x < 230 && fabsf(e.y - g.aimY) < e.hh + 60) return clampf(e.y > g.aimY ? e.y - e.hh - 90 : e.y + e.hh + 90, PF_Y + 20.0f, PF_B - 20);   // and bodies
    if (g.beamWarn > 0 && fabsf(g.beamY - g.aimY) < 80) return g.beamY > PF_Y + PF_H / 2 ? PF_Y + 40.0f : PF_B - 40;
    return best ? best->y : PF_Y + PF_H * 0.5f;
}
static void botBuyOnce();
static void botBuy() { for (int r = 0; r < 4; r++) { botBuyOnce(); if (g.cash < g.rerollCost * 4) break; g.cash -= g.rerollCost; g.rerollCost += 10 + g.wave * 2; g.rollShop(); } botBuyOnce(); }
static void botBuyOnce() { for (int k = 0; k < 6; k++) { int bi = -1, bp = 1 << 30; for (int i = 0; i < 4; i++) { int u = g.shopItems[i]; if (u < 0) continue; int p = g.price(u); if (p <= g.cash && p < bp) { bp = p; bi = i; } } if (bi < 0) break; g.buy(bi); } }
static float g_botY = PF_Y + PF_H * 0.5f, g_botTarget = g_botY, g_botThink = 0; static int g_botWave = 0;
static void simulate(float secs, float dt = 1.0f / 120) {
    for (float t = 0; t < secs; t += dt) {
        if (g.state == Game::ST_SHOP) { botBuy(); g.closeShop(); }
        static double waveStart = 0; static int shotMask = 0;
        if (g.state == Game::ST_PLAY && g.t - waveStart > 12 && g.t - waveStart < 12.01 + dt) { int w = g.wave; int bit = w == 6 ? 1 : w == 15 ? 2 : w == 30 ? 4 : 0; if (bit && !(shotMask & bit) && g_botWave > 0) { shotMask |= bit; char n[32]; snprintf(n, sizeof n, "bot_wave%d", w); shot(n); } }
        if (g.wave != g_botWave) { waveStart = g.t; g_botWave = g.wave; int alive = 0; for (auto& e : g.en) if (!e.dead && EDEFS[e.type].hostile) alive++;
            LOG("  wave %d at %.0fs: level %d, %d left over, feathers %d/%d cash %lld dmg %.0f barrels %d rapid %d", g.wave, g.t, g.level + 1, alive, g.feathers, g.maxFeathers(), g.cash, g.dmg(), 1 + g.lv[U_BARREL], g.lv[U_RAPID]); }
        g_botThink -= dt; if (g_botThink <= 0) { g_botTarget = botAim(); g_botThink = 0.3f; }   // a human-ish reaction time
        g_botY += clampf(g_botTarget - g_botY, -1800 * dt, 1800 * dt);
        bool press = fmod(g.t, 0.12) < dt; g.update(dt, g_botY, true, press);
    }
}
static void selfTest() {
    CreateDirectoryA((std::string(g_dir) + "\\test_results").c_str(), 0);
    g_cv.make(CW, CH);
    // the captain's keyframes on one sheet
    { Img sheet; int S = g_cap.fr[0].w; sheet.make(S * 5, S * 2, C_FIELD); for (int i = 0; i < CF_COUNT; i++) { sheet.blit(g_cap.fr[i], (i % 5) * S, (i / 5) * S); sheet.rect((int)((i % 5) * S + g_cap.ox + g_cap.mx[i]) - 1, (int)((i / 5) * S + g_cap.oy + g_cap.my[i]) - 1, 3, 3, 0xffff00ffu); }
      char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\frames.png", g_dir); writePng(p, sheet); }
    { Img sheet; sheet.make(800, 220, C_FIELD); int x = 4; for (int i = 0; i < SP_COUNT; i++) { const Img& s = g_spr[i].f[0]; if (x + s.w > 796) break; sheet.blit(s, x, 4); x += s.w + 6; }
      x = 4; for (int i = 0; i < SP_COUNT; i++) { const Img& s = g_spr[i].f[g_spr[i].n > 1 ? 1 : 0]; if (i < 12) continue; sheet.blit(s, x, 110); x += s.w + 6; if (x > 780) break; }
      char p[MAX_PATH]; snprintf(p, sizeof p, "%s\\test_results\\sprites.png", g_dir); writePng(p, sheet); }
    simulate(1.5f); shot("title");
    g.newGame(); simulate(3.2f); shot("wave1_start");
    simulate(4.0f); g.shootAnim = 0.1f; shot("wave1_shoot");
    g.reloadT = 0; g.startReload(); g.update(0.3f, g.aimY, false, false); shot("wave1_reload");
    g.tryQuickReload(); g.update(0.05f, g.aimY, false, false); shot("wave1_reload_jam"); LOG("quick reload miss: reloadMax %.2f of base %.2f", g.reloadMax, g.reloadBase);
    g.reloadT = 0; g.startReload(); for (int k = 0; k < 1000 && g.reloadElapsedFrac() < 0.5f; k++) { if (g.state == Game::ST_SHOP) g.closeShop(); g.update(0.01f, g.aimY, false, false); } g.tryQuickReload(); LOG("quick reload hit: reloadT %.2f ammo %d/%d", g.reloadT, g.ammo, g.magSize());
    double t0 = nowSec(); int guard = 0; while (g.state == Game::ST_PLAY && guard++ < 200000) g.update(1.0f / 120, botAim(), true, fmod(g.t, 0.12) < 1.0 / 120);
    LOG("first level-up after %.1fs game time, wave %d, state %d, cash %lld", g.t, g.wave, g.state, g.cash); g_mouseX = 300; g_mouseY = 250; shot("shop");
    // the street crew, lined up (frozen in place: drawn, not updated)
    { g.newGame(); g.en.clear(); g.wave = 8; const int T[6] = { E_TRASH, E_CAMPOLE, E_TLIGHT, E_BURGER, E_CLOWN, E_SCOOTER };
      for (int i = 0; i < 6; i++) { Enemy& e = g.spawn(T[i], PF_Y + 200.0f); e.x = 220.0f + i * 100; e.y = T[i] == E_CAMPOLE || T[i] == E_TLIGHT ? PF_B - e.hh - 2 : PF_Y + 220.0f + (i & 1) * 60; if (T[i] == E_TLIGHT) e.state = 2; if (T[i] == E_TRASH) e.state = 1; }
      g.lob(620, PF_Y + 200, 60, PF_Y + 300, 4); g.lob(240, PF_Y + 180, 60, PF_Y + 300, 5);
      { Enemy& e = g.spawn(E_FRENCH, PF_Y + 90.0f); e.x = 330; e.shootT = 0.2f; Enemy& b = g.spawn(E_BEETLE, PF_Y + 120.0f); b.x = 560; }
      g.lob(420, PF_Y + 110, 60, PF_Y + 300, 6); renderAll(g_cv); shot("street_crew"); }
    // the dad-joke division, lined up
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 8; const int T[6] = { E_HOTDOG, E_COUCH, E_JELLO, E_SQUARE, E_MIL, E_CHICKEN };
      for (int i = 0; i < 6; i++) { Enemy& e = g.spawn(T[i], PF_Y + 150.0f + (i & 1) * 120); e.x = 220.0f + i * 95; if (T[i] == E_MIL || T[i] == E_COUCH) e.shootT = 0.2f; }
      { Enemy& j = g.spawn(E_JELLO, PF_Y + 380.0f); j.x = 420; j.state = 1; }
      g.lob(560, PF_Y + 100, 60, PF_Y + 300, 7); g.lob(680, PF_Y + 80, 60, PF_Y + 300, 8); for (auto& s : g.es) { s.x -= 80; s.y += 40; }
      shot("dadjokes");
      // shoot a big Jell-O and check it splits
      for (auto& e : g.en) if (e.type == E_JELLO && !e.state) { g.killEnemy(e); break; } int little = 0; for (auto& e : g.en) if (!e.dead && e.type == E_JELLO && e.state) little++; LOG("jello split: %d little ones", little); }
    // the americana division, lined up
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 10; g.bannerT = 0; const int T[12] = { E_HAT, E_LONGHORN, E_FRIED, E_TEA, E_SODA, E_COP, E_STOCK, E_BULL, E_BEAR, E_DONKEY, E_ELEPHANT, E_CONST };
      for (int i = 0; i < 12; i++) { Enemy& e = g.spawn(T[i], 0); e.x = 200.0f + (i % 6) * 105; e.y = e.baseY = PF_Y + 110.0f + (i / 6) * 200; e.shootT = 0.2f; }
      g.lob(560, PF_Y + 300, 60, PF_Y + 300, 9); g.lob(640, PF_Y + 300, 60, PF_Y + 300, 11); g.enemyShot(500, PF_Y + 200, 60, PF_Y + 200, 200, 10);
      shot("americana"); }
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0; const int T[17] = { E_WASH, E_LINCOLN, E_TEDDY, E_DOLLAR, E_ROCKET, E_LANDER, E_ASTRO, E_SNOWMAN, E_GINGER, E_SLEIGH, E_XTREE, E_TURKEY, E_PIE, E_CRACKER, E_BOTTLE, E_BELL, E_SAM };
      for (int i = 0; i < 17; i++) { Enemy& e = g.spawn(T[i], 0); e.x = 190.0f + (i % 6) * 105; e.y = e.baseY = PF_Y + 70.0f + (i / 6) * 150; if (T[i] == E_XTREE) e.y = PF_B - e.hh - 2; e.shootT = 0.2f; e.state = 0; }
      g.lob(560, PF_Y + 300, 60, PF_Y + 300, 12); g.lob(640, PF_Y + 300, 60, PF_Y + 300, 14); g.enemyShot(500, PF_Y + 220, 60, PF_Y + 220, 200, 13); g.enemyShot(460, PF_Y + 230, 60, PF_Y + 230, 200, 15); g.enemyShot(420, PF_Y + 240, 60, PF_Y + 240, 200, 16);
      shot("holidays"); }
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0; const int T[10] = { E_GOLD, E_SILVER, E_FLAG, E_BASEBALL, E_PITCHER, E_FOOTBALL, E_LINEBACKER, E_APIE, E_PICKUP, E_HOLLY };
      for (int i = 0; i < 10; i++) { Enemy& e = g.spawn(T[i], 0); e.x = 190.0f + (i % 5) * 125; e.y = e.baseY = PF_Y + 80.0f + (i / 5) * 160; if (T[i] == E_HOLLY) { e.x = 450; e.y = PF_B - e.hh - 2; } e.shootT = 0.2f; }
      g.lob(560, PF_Y + 300, 60, PF_Y + 300, 18); g.lob(640, PF_Y + 300, 60, PF_Y + 300, 19); g.enemyShot(500, PF_Y + 220, 60, PF_Y + 220, 200, 17);
      shot("ballgame"); }
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0; const int T[8] = { E_B2, E_F22, E_F35, E_CHINOOK, E_SR71, E_CART, E_CHICKSAND, E_B2 };
      for (int i = 0; i < 8; i++) { Enemy& e = g.spawn(T[i], 0); e.x = 230.0f + (i % 4) * 150; e.y = e.baseY = PF_Y + 70.0f + (i / 4) * 200; e.shootT = 5; e.stateT = 9; }
      g.en.back().state = 1; g.en.back().y = g.en.back().baseY = PF_Y + 400; g.en[2].state = 1;
      g.enemyShot(520, PF_Y + 330, 60, PF_Y + 330, 200, 22); g.lob(600, PF_Y + 330, 60, PF_Y + 330, 20); g.lob(660, PF_Y + 330, 60, PF_Y + 330, 23); g.enemyShot(700, PF_Y + 330, 60, PF_Y + 330, 200, 24);
      { EShot sh; memset(&sh, 0, sizeof sh); sh.x = 460; sh.y = PF_Y + 330; sh.vy = 40; sh.kind = 21; sh.life = 6; g.es.push_back(sh); }
      shot("airforce"); }
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0; const int T[6] = { E_GRILL, E_R66, E_SMORE, E_PBJ, E_RANCH, E_DOGCART };
      for (int i = 0; i < 6; i++) { Enemy& e = g.spawn(T[i], 0); e.x = 230.0f + (i % 3) * 200; e.y = e.baseY = PF_Y + 90.0f + (i / 3) * 200; e.tx = 0; e.shootT = 5; e.stateT = 9; }
      g.en[2].state = 1;
      g.lob(520, PF_Y + 400, 60, PF_Y + 400, 25); g.enemyShot(580, PF_Y + 400, 60, PF_Y + 400, 200, 26); g.lob(640, PF_Y + 400, 60, PF_Y + 400, 27);
      for (int i = 0; i < 5; i++) g.enemyShot(700.0f + i * 8, PF_Y + 400, 60, PF_Y + 400, 200, 28);
      shot("cookout"); }
    { g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0;
      { Enemy& p = g.spawn(E_PYRAMID, 0); p.x = 600; p.state = 1; p.shootT = 5; p.stateT = 9; }
      for (int i = 0; i < 3; i++) { Enemy& b = g.spawn(E_BASS, 0); b.x = 300.0f + i * 70; b.y = PF_B - 40.0f - i * 50; }
      for (int i = 0; i < 4; i++) g.enemyShot(560, PF_Y + 270, 60, PF_Y + 150.0f + i * 60, 200, 29);
      shot("pyramid"); }
    for (int pg = 0; pg * 18 < NNEW; pg++) {   // the roster, 18 to a screenshot
      g.newGame(); g.en.clear(); g.es.clear(); g.wave = 12; g.bannerT = 0;
      for (int i = 0; i < 18 && pg * 18 + i < NNEW; i++) { int ty = E_NEW0 + pg * 18 + i; Enemy& e = g.spawn(ty, 0); e.x = 170.0f + (i % 6) * 115; e.y = e.baseY = PF_Y + 70.0f + (i / 6) * 140; e.shootT = 5; e.state = 0; }
      char nm[32]; snprintf(nm, sizeof nm, "roster%d", pg + 1); shot(nm); }
    LOG("roster: %d new enemies, bestiary has %d pages", NNEW, NBEASTS);
    { g.newGame(); g_dialog = 3; for (int i = 0; i < NBEASTS; i++) if (BEASTS[i].type == E_LUMBER) g_beast = i; shot("bestiary_lumberjack"); g_dialog = 0; g_beast = 0; }
    { g.newGame(); g.en.clear(); for (int u = U_SHOTGUN; u <= U_CANDLE; u++) g.lv[u] = 4; g.feathers = 99; g.startWave(6); g.toSpawn = 0; g.bannerT = 0;
      for (int i = 0; i < 14; i++) { Enemy& e = g.spawn(E_VULTURE, PF_Y + 40.0f + i * 30); e.x = 640.0f + (i % 4) * 40; e.hp = e.maxhp = 1e6f; e.vx = -20; }
      for (int u = U_SHOTGUN; u <= U_CANDLE; u++) g.gadT[u] = 0.05f * (u - U_SHOTGUN);
      simulate(1.0f); shot("many_guns"); }
    { g.state = Game::ST_TITLE; g.en.clear(); g.es.clear(); g_mouseX = 0; g_mouseY = 0; g_dialog = 3;
      for (int i = 0; i < NBEASTS; i++) { if (BEASTS[i].type == E_JELLO) { g_beast = i; shot("bestiary_jello"); } if (BEASTS[i].type == E_LONGHORN) { g_beast = i; shot("bestiary_longhorn"); } if (BEASTS[i].type == E_KING) { g_beast = i; shot("bestiary_king"); } }
      g_dialog = 0; }
    // a stacked mid-game run
    // every funky gun at once
    { g.newGame(); g.en.clear(); for (int u = U_SINE; u <= U_AIRRAID; u++) g.lv[u] = 4; g.feathers = 99; g.startWave(6); g.toSpawn = 0; g.bannerT = 0;
      for (int i = 0; i < 14; i++) { Enemy& e = g.spawn(E_VULTURE, PF_Y + 40.0f + i * 30); e.x = 380.0f + (i % 4) * 90; e.hp = e.maxhp = 1e6f; }
      simulate(2.2f); shot("funky_guns"); }
    g.newGame(); g.lv[U_RAPID] = 5; g.lv[U_BARREL] = 3; g.lv[U_BOOM] = 2; g.lv[U_EAGLE] = 2; g.lv[U_MISSILE] = 2; g.lv[U_DMG] = 3; g.lv[U_MAG] = 4; g.lv[U_FIREWORK] = 2; g.feathers = 99;
    g.startWave(9); g.pw[PW_FIREWORKS] = 30; simulate(9.0f); g.feathers = tmin(g.feathers, g.maxFeathers()); shot("chaos_wave9");
    g.newGame(); for (int u = 0; u < U_HEAL; u++) g.lv[u] = UPS[u].max / 2 + 1; g.feathers = 99; g.startWave(22); simulate(7.0f); g.feathers = 4; shot("boss_king");
    g.en.clear(); g.startWave(11); simulate(6.0f); g.feathers = 4; shot("boss_mother");
    g.feathers = 1; g.invul = 0; g.hurtPlayer("test"); simulate(0.3f); shot("dying"); simulate(3.0f); g.overT = 2; g_mouseX = CW / 2; g_mouseY = PF_Y + 300; shot("game_over");
    // a long honest run: the bot plays from wave 1, buying the cheapest things
    for (int run = 0; run < 4; run++) {
        g.rr.s = 1234567u + run * 7919u; g_rng.s = 99u + run; g.newGame(); g_botWave = 0; guard = 0; float gt = 0;
        while (g.state != Game::ST_OVER && gt < 1500 && guard++ < 400000) { simulate(0.5f); gt += 0.5f; if (g.state == Game::ST_DEAD) { simulate(3); break; } }
        LOG("bot run %d: reached wave %d in %.0fs, score %lld, kills %d, best combo %d, %.2fs real", run, g.wave, gt, g.score, g.kills, g.bestStreak, nowSec() - t0);
        if (run == 0) shot("bot_end");
    }
    LOG("selftest done");
}
static DWORD WINAPI watchdog(LPVOID) { Sleep(15000); LOG("vktest: TIMEOUT"); ExitProcess(3); return 0; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmd, int) {
    g_hinst = hi; GetModuleFileNameA(0, g_dir, MAX_PATH); { char* s = strrchr(g_dir, '\\'); if (s) *s = 0; }
    bool shots = cmd && strstr(cmd, "--shots"), vk = cmd && strstr(cmd, "--vktest");
    if (shots || vk) { g_test = true; char p[MAX_PATH]; CreateDirectoryA((std::string(g_dir) + "\\test_results").c_str(), 0); snprintf(p, sizeof p, "%s\\test_results\\%s", g_dir, shots ? "log.txt" : "vklog.txt"); g_log = fopen(p, "w"); }
    SetProcessDPIAware(); timeBeginPeriod(1);
    loadPixFont(12); buildCaptain(); buildArt(); buildPalette(); g.init();
    if (shots) { g_au.ok = false; selfTest(); if (g_log) fclose(g_log); return 0; }
    if (!vk) g_au.init(); loadSave(); g_au.musicK = 0.6f;
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(NULL, IDC_ARROW); wc.lpszClassName = "CashFreedom"; wc.hIcon = LoadIcon(NULL, IDI_APPLICATION); wc.style = CS_DBLCLKS;
    RegisterClassA(&wc);
    g_hwnd = CreateWindowExA(0, "CashFreedom", "CASH & FREEDOM", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, 100, 100, CW, CH, 0, 0, hi, 0);
    if (vk) { CreateThread(0, 0, watchdog, 0, 0, 0); SetWindowPos(g_hwnd, 0, -4000, -4000, CW, CH, SWP_NOZORDER | SWP_NOACTIVATE); ShowWindow(g_hwnd, SW_SHOWNOACTIVATE); }
    else { applyScale(true); ShowWindow(g_hwnd, SW_SHOW); }
    g_cv.make(CW, CH);
    g_pres.init(g_hwnd, hi, CW, CH);
    { HDC dc = GetDC(g_hwnd); int hz = GetDeviceCaps(dc, VREFRESH); ReleaseDC(g_hwnd, dc); if (hz < 30 || hz > 400) hz = 60; g_fastHz = clampf(hz * 2.0f, 120.0f, 288.0f); LOG("refresh %d Hz, play cap %.0f fps", hz, g_fastHz); }
    double last = nowSec(), fpsT = last; int frames = 0, total = 0;
    while (g_running) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { if (msg.message == WM_QUIT) g_running = false; TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (!g_running) break;
        if (g_minimized || IsIconic(g_hwnd)) { Sleep(15); last = nowSec(); continue; }
        bool ok = g_pres.begin();   // waits for the GPU slot first, so the mouse is read as late as possible
        double now = nowSec(); float dt = (float)tmin(now - last, 1.0 / 20); last = now;
        POINT cp; GetCursorPos(&cp); ScreenToClient(g_hwnd, &cp); toCanvas(cp.x, cp.y, &g_mouseX, &g_mouseY);
        bool live = !g_paused && g_menu < 0 && !g_dialog;
        if (live || g.state == Game::ST_TITLE) g.update(dt, (float)g_mouseY, g_held || g_space, g_pressed);
        g_pressed = false;
        if (vk && total == 5) { g.newGame(); }
        renderAll(g_cv);
        if (ok) g_pres.end(g_cv.p.data());
        frames++; total++; if (now - fpsT > 0.5) { g_fps = (float)(frames / (now - fpsT)); frames = 0; fpsT = now; }
        if (vk && total >= 120) { LOG("vktest: %d frames OK, %.0f fps, present mode %s", total, g_fps, g_pres.presentName); break; }
        // frame cap: while you're actually playing, twice the monitor's refresh (120..288 fps) so the mouse stays fresh;
        // store, menus, pause, title and game over only need 60; a window in the background gets 20
        if (!vk) {
            bool fast = live && (g.state == Game::ST_PLAY || g.state == Game::ST_DEAD) && GetForegroundWindow() == g_hwnd;
            double target = 1.0 / (GetForegroundWindow() != g_hwnd ? 20.0 : fast ? g_fastHz : 60.0);
            for (;;) { double left = target - (nowSec() - now); if (left <= 0) break; if (left > 0.0012 || !fast) Sleep(1); else Sleep(0); }
        }
    }
    if (g.score > g.hiscore) g.hiscore = g.score; writeSave();
    g_pres.shutdown(); g_au.shutdown(); timeEndPeriod(1);
    if (g_log) fclose(g_log);
    return 0;
}
