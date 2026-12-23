// Every effect, included by audio.h. The game is a paper theater, so everything is made of what is on that table: paper that tears,
// crumples and flaps, card that is knocked, taut paper drums, a comb with paper over it for horns, and the steel tines of a music box
// for anything with a note. Nothing sounds the same twice, and whatever has a note takes it from the key of the music that is playing.
static float g_jf = 1, g_jv = 1;  // this play's own pitch and loudness, a hair off the last one
static float g_wet = 1;           // how much of the box it gets
static int g_keyShift = 0;        // from D, where the notes below are written, to the tune's own key
static uint32_t g_voSeed = 1;
static uint32_t voRand() { g_voSeed = g_voSeed * 1664525u + 1013904223u; return g_voSeed >> 9; }
// wave, start Hz, end Hz, seconds, volume, delay, curve. For struck things curve is how hard the mallet is; for air and paper below 0 means it swells and fades.
static void vo(int w, float f0, float f1, float dur, float vol, float delay = 0, float curve = 3) {
    Vo v = {w, f0 * g_jf, f1 * g_jf, dur, vol * g_jv, g_pan, delay, curve}; v.wet = g_wet; v.ns = (voRand() << 3) | 1; g_pend.push_back(v);
}
static float hz(float n) { return 440 * powf(2, (n - 69) / 12); }
static float kn(float n) { return hz(n + g_keyShift); }
static float penta(int i) { static const float s[5] = {0, 3, 5, 7, 10}; i = tmax(i, 0); return s[i % 5] + 12.f * (i / 5); }  // the five notes that never clash
static void hitv(int w, float f, float dur, float vol, float delay = 0, float hard = 3) { vo(w, f, f, dur, vol, delay, hard); }
static void tine(float n, float dur, float vol, float delay = 0) { vo(W_TINE, kn(n), kn(n), dur, vol, delay); }
static void comb(float n, float dur, float vol, float delay = 0) { vo(W_COMB, kn(n), kn(n), dur, vol, delay); }
static void reed(float n, float dur, float vol, float delay = 0) { vo(W_REED, kn(n), kn(n), dur, vol, delay); }
// The four things paper does. tear: one rip, from f0 to f1. crush: a hand closing on a sheet. flap: a loose sheet beating the air, f0 to f1 beats a second. thump: a drum with a paper skin
static void tear(float f0, float f1, float dur, float vol, float delay = 0, float curve = 1.5f) { vo(W_RIP, f0, f1, dur, vol, delay, curve); }
static void crush(float f0, float f1, float dur, float vol, float delay = 0, float curve = 1.2f) { vo(W_CRINKLE, f0, f1, dur, vol, delay, curve); }
static void flap(float r0, float r1, float dur, float vol, float delay = 0) { vo(W_FLAP, r0, r1, dur, vol, delay, -1); }
static void thump(float f, float dur, float vol, float delay = 0) { vo(W_THUD, f, f * 0.42f, dur, vol, delay); tear(1500, 700, tmin(0.09f, dur * 0.4f), vol * 0.30f, delay, 4); }
static void knock(float f, float dur, float vol, float delay = 0, float hard = 3) { hitv(W_CARD, f, dur, vol, delay, hard); }
// a handful of the same thing, scattered in time and pitch
static void spill(int w, int n, float f, float spread, float dur, float vol, float t0, float gap, float hard = 4) { for (int i = 0; i < n; i++) { float a = (voRand() & 1023) / 1023.f, b = (voRand() & 1023) / 1023.f; hitv(w, f * (1 + spread * (a - 0.5f)), dur * (0.7f + 0.6f * b), vol * (1 - 0.6f * i / n), t0 + gap * (i + 0.6f * b), hard); } }

static void sfxVoices(int id, float p) {
    switch (id) {
    // the pop: a paper bag between two hands, and one tine of the music box. The note climbs with the layer, so a chain plays a run.
    case SFX_POP: { const int i = (int)lroundf((p - 1) / 0.07f) + 2; tear(2600, 1100, 0.05f, 0.42f, 0, 3.5f); vo(W_THUD, 330, 130, 0.07f, 0.24f); tine(62 + penta(i), 0.55f, 0.15f, 0.004f); } break;
    case SFX_TINK: hitv(W_TIN, 1250, 0.12f, 0.24f, 0, 5); knock(620, 0.05f, 0.22f); break;  // foil over card
    // a flowerpot of papier-mache, a window of colored tissue, a cardboard lid
    case SFX_CLAY: knock(290, 0.14f, 0.55f); crush(1500, 700, 0.20f, 0.42f, 0.015f); spill(W_CARD, 4, 760, 0.8f, 0.06f, 0.16f, 0.04f, 0.028f); break;
    case SFX_GLASS: tear(3000, 1900, 0.10f, 0.36f, 0, 2.5f); for (int i = 0; i < 5; i++) tine(74 + penta(i * 2 % 5), 0.5f, 0.07f, 0.02f + i * 0.035f); crush(2400, 1500, 0.16f, 0.16f, 0.05f); break;
    case SFX_COFFIN: knock(130, 0.30f, 0.62f); thump(125, 0.28f, 0.36f); tear(1100, 500, 0.16f, 0.24f, 0.03f); for (int i = 0; i < 2; i++) hitv(W_TIN, 760 + i * 130.f, 0.07f, 0.09f, 0.08f + i * 0.09f); break;
    // the beasts going down: a long lantern folding up, sheet by sheet, and a voice in it
    case SFX_MINNOW: vo(W_THUD, 150, 50, 0.40f, 0.42f); tear(1800, 500, 0.38f, 0.48f, 0, 1.2f); for (int i = 0; i < 4; i++) knock(420 - i * 60.f, 0.07f, 0.24f, 0.04f + i * 0.06f); vo(W_CHOIR, 116, 66, 0.5f, 0.20f, 0.02f); break;
    case SFX_WHALE: vo(W_THUD, 130, 34, 0.8f, 0.60f); tear(1500, 300, 0.8f, 0.60f, 0, 1.0f); for (int i = 0; i < 7; i++) knock(360 - i * 34.f, 0.10f, 0.32f, 0.05f + i * 0.085f); vo(W_CHOIR, 104, 50, 1.0f, 0.30f, 0.04f); crush(900, 420, 0.7f, 0.24f, 0.35f); break;
    case SFX_SCREAM: tear(700, 3000, 0.55f, 0.55f, 0, -1); vo(W_COMB, 330, 720, 0.55f, 0.13f, 0.02f); tear(2600, 420, 0.6f, 0.34f, 0.36f, 1.5f); thump(95, 0.5f, 0.3f, 0.38f); break;
    case SFX_HORN: for (int i = 0; i < 2; i++) { comb(43, 0.44f, 0.30f, i * 0.52f); comb(50, 0.44f, 0.22f, i * 0.52f); reed(38, 0.46f, 0.20f, i * 0.52f); } break;
    case SFX_VANISH: flap(9, 30, 0.6f, 0.36f); for (int i = 0; i < 4; i++) tine(86 - penta(i), 0.7f, 0.07f, i * 0.08f); vo(W_FLUTE, 740, 370, 0.6f, 0.10f, 0, 1); break;
    case SFX_INHALE: vo(W_AIR, 240, 1700, 0.70f, 0.38f, 0, -1); crush(500, 1500, 0.65f, 0.38f, 0.02f, -1); vo(W_CHOIR, 82, 130, 0.65f, 0.16f); break;
    case SFX_SKIN: tear(600, 2300, 0.42f, 0.50f, 0, -1); flap(10, 22, 0.4f, 0.18f); comb(57, 0.8f, 0.20f, 0.30f); comb(62, 0.8f, 0.16f, 0.30f); thump(115, 0.4f, 0.44f, 0.30f); break;
    case SFX_BOSSDIE: vo(W_THUD, 150, 28, 1.5f, 0.70f); tear(2000, 260, 1.3f, 0.60f, 0, 0.9f); for (int i = 0; i < 9; i++) knock(400 - i * 30.f, 0.12f, 0.30f, 0.08f + i * 0.10f); vo(W_CHOIR, kn(50), kn(38), 1.4f, 0.26f, 0.1f); vo(W_TOLL, kn(38), kn(38), 2.6f, 0.22f, 0.5f); for (int i = 0; i < 7; i++) tine(62 + penta(i), 1.2f, 0.16f, 0.6f + i * 0.09f); break;
    // a life lost: a hole punched in the page
    case SFX_LEAK: vo(W_THUD, 170, 58, 0.36f, 0.66f); tear(1100, 420, 0.20f, 0.52f, 0.01f, 2); knock(170, 0.18f, 0.40f, 0.02f); break;
    // the music box runs down and stops on the wrong note; a win is wound up again and ends on a major chord
    case SFX_LOSE: { static const float n[] = {74, 72, 70, 69, 65, 62}; for (int i = 0; i < 6; i++) { const float t = i * 0.26f + i * i * 0.035f; tine(n[i], 1.4f, 0.26f, t); tine(n[i] - 12, 1.4f, 0.14f, t); reed(n[i] - 24, 0.30f + i * 0.07f, 0.13f, t); } thump(80, 0.9f, 0.45f, 2.2f - 0.45f); for (int i = 0; i < 9; i++) knock(900 - i * 40.f, 0.03f, 0.12f, 0.05f * i * (1 + i * 0.22f), 5); crush(700, 260, 0.6f, 0.30f, 1.25f); } break;
    case SFX_WIN: { static const float n[] = {62, 65, 67, 69, 74}; for (int i = 0; i < 5; i++) { const float t = i * 0.22f; tine(n[i] + 12, 1.3f, 0.20f, t); comb(n[i], i == 4 ? 1.4f : 0.24f, 0.15f, t); thump(118, 0.3f, 0.30f, t); } static const float c[] = {62, 66, 69, 78}; for (float k : c) { reed(k, 1.7f, 0.08f, 0.88f); tine(k + 12, 1.6f, 0.11f, 0.88f); } for (int i = 0; i < 6; i++) flap(16 + i * 3.f, 9, 0.35f, 0.10f, 0.9f + i * 0.12f); } break;  // and confetti
    // shots sit low in the mix, each made of its own stuff: a folded dart, card teeth, a sheet spinning
    case SFX_DART: flap(48 * p, 30 * p, 0.10f, 0.20f); knock(640 * p, 0.05f, 0.15f); break;
    case SFX_TACKS: spill(W_CARD, 4, 900, 0.5f, 0.05f, 0.17f, 0, 0.016f, 5); thump(230, 0.10f, 0.18f); break;
    case SFX_RANG: flap(17, 24, 0.40f, 0.42f); vo(W_AIR, 700, 1000, 0.36f, 0.10f, 0, -1); break;
    case SFX_CANNON: vo(W_THUD, 220, 56, 0.26f, 0.48f); knock(180, 0.14f, 0.40f); tear(1500, 420, 0.13f, 0.34f, 0.005f, 2.6f); break;  // a cardboard tube
    case SFX_BOOM: vo(W_THUD, 140 * p, 40, 0.36f, 0.42f); tear(1300 * p, 350, 0.30f, 0.46f, 0, 2.0f); crush(1100, 500, 0.34f, 0.24f, 0.08f); break;
    case SFX_SNOW: vo(W_AIR, 1300, 2300, 0.26f, 0.12f, 0, -1); tine(86, 0.7f, 0.08f, 0.02f); tine(93, 0.6f, 0.05f, 0.08f); crush(2300, 1700, 0.16f, 0.10f); break;
    case SFX_SAP: vo(W_PLOP, 430, 150, 0.13f, 0.24f); crush(1100, 600, 0.12f, 0.22f, 0.02f); break;
    case SFX_SNIPE: tear(2300 * p, 600 * p, 0.10f, 0.42f, 0, 3.0f); vo(W_THUD, 260 * p, 74 * p, 0.16f, 0.30f); flap(40, 14, 0.40f, 0.10f, 0.06f); break;
    case SFX_BOAT: for (int i = 0; i < 2; i++) { knock(230 + i * 30.f, 0.09f, 0.26f, i * 0.06f); vo(W_THUD, 235, 88, 0.10f, 0.16f, i * 0.06f); } break;
    case SFX_PLANE: flap(38, 58, 0.14f, 0.24f); knock(420, 0.04f, 0.10f); break;
    case SFX_MAGIC: tine(74, 0.8f, 0.14f); tine(81, 0.8f, 0.10f, 0.05f); tine(86, 0.7f, 0.05f, 0.10f); flap(20, 34, 0.20f, 0.10f); break;
    case SFX_ZAP: for (int i = 0; i < 4; i++) tear(2700 - i * 380.f, 1300, 0.035f, 0.38f - i * 0.05f, i * 0.024f, 3); vo(W_COMB, 190, 95, 0.11f, 0.12f); break;  // foil snapping
    case SFX_FIRE: crush(700, 1700, 0.36f, 0.44f, 0, -1); vo(W_AIR, 320, 850, 0.34f, 0.28f, 0, -1); break;  // burning paper
    case SFX_SPIKES: spill(W_CARD, 3, 760, 0.35f, 0.08f, 0.17f, 0, 0.034f, 5); knock(240, 0.09f, 0.18f); break;
    case SFX_LASER: tine(86, 0.25f, 0.07f); vo(W_PLOP, 900, 400, 0.08f, 0.09f); break;
    case SFX_STOMP: vo(W_THUD, 110, 30, 0.50f, 0.64f); knock(120, 0.25f, 0.50f); crush(700, 320, 0.36f, 0.34f, 0.03f); break;
    case SFX_SLING: flap(60, 34, 0.07f, 0.16f); vo(W_PLOP, 640, 330, 0.08f, 0.18f); break;
    // Dread Horn: a comb and paper that rises over one big drum. Blood Oath: a roll on paper skins, then the reeds and voices on one bare fifth.
    case SFX_CRY: comb(55, 0.28f, 0.28f); comb(62, 0.85f, 0.28f, 0.28f); comb(69, 0.85f, 0.17f, 0.28f); reed(50, 0.9f, 0.18f, 0.28f); thump(130, 0.7f, 0.62f, 0.28f); break;
    case SFX_RALLY: for (int i = 0; i < 7; i++) thump(112 + (i & 1) * 34.f, 0.18f, 0.18f + i * 0.05f, i * 0.055f); for (int i = 0; i < 3; i++) { const float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, kn(n), kn(n), 1.0f, 0.18f, 0.38f); reed(n, 0.9f, 0.13f, 0.38f); } flap(12, 26, 0.6f, 0.18f, 0.36f); break;
    case SFX_LEVEL: { static const float n[] = {74, 77, 81, 86}; for (int i = 0; i < 4; i++) tine(n[i], 1.4f, 0.26f, i * 0.085f); reed(62, 0.9f, 0.12f, 0.26f); reed(69, 0.9f, 0.09f, 0.26f); flap(14, 28, 0.3f, 0.14f); } break;
    case SFX_PLACE: knock(205, 0.16f, 0.56f); vo(W_THUD, 170, 80, 0.16f, 0.30f); crush(1300, 800, 0.14f, 0.26f, 0.03f); tine(62, 0.7f, 0.12f, 0.05f); break;  // stood up on its fold
    case SFX_UPGRADE: { const int i = (int)lroundf((p - 1) * 10); tear(1600, 2500, 0.16f, 0.30f, 0, -1); knock(300, 0.08f, 0.28f, 0.13f); tine(62 + penta(i), 1.1f, 0.30f, 0.16f); tine(69 + penta(i), 1.1f, 0.24f, 0.24f); } break;  // one cut of the scissors, then a fifth
    case SFX_SELL: tear(1900, 1000, 0.18f, 0.34f, 0, 1); spill(W_COIN, 4, 1500, 0.5f, 0.20f, 0.14f, 0.10f, 0.045f); break;  // torn off the page
    case SFX_CLICK: knock(520, 0.06f, 0.36f, 0, 4); crush(1700, 1400, 0.05f, 0.14f); break;
    case SFX_NO: knock(175, 0.13f, 0.56f); knock(131, 0.18f, 0.60f, 0.11f); break;
    case SFX_START: thump(104, 0.5f, 0.52f); thump(104, 0.6f, 0.58f, 0.22f); for (int i = 0; i < 2; i++) { comb(50 + i * 7.f, 0.85f, 0.20f, 0.22f); reed(38 + i * 7.f, 0.9f, 0.13f, 0.22f); } break;  // two paper drums and the comb
    // the specials: foil cracking, a bag let go, a wet blip, two rising tines, a fuse of twisted paper
    case SFX_SHOCK: for (int i = 0; i < 6; i++) tear(2800 - i * 280.f, 1100, 0.04f, 0.44f - i * 0.04f, i * 0.034f, 3); vo(W_COMB, 160, 80, 0.2f, 0.16f); vo(W_THUD, 130, 55, 0.24f, 0.32f); break;
    case SFX_PUFF: crush(900, 380, 0.42f, 0.44f, 0, 1.2f); vo(W_AIR, 620, 210, 0.45f, 0.26f, 0, 1.6f); vo(W_THUD, 140, 62, 0.18f, 0.24f); break;
    case SFX_BUBBLE: vo(W_PLOP, 360 * p, 800 * p, 0.09f, 0.24f); vo(W_PLOP, 520 * p, 1150 * p, 0.07f, 0.14f, 0.06f); tine(81, 0.4f, 0.05f, 0.05f); break;
    case SFX_HEAL: tine(74, 0.9f, 0.14f); tine(81, 0.9f, 0.14f, 0.10f); reed(62, 0.45f, 0.08f); flap(12, 20, 0.4f, 0.08f); break;
    case SFX_FUSE: crush(1500, 3000, 0.5f, 0.42f, 0, -1); vo(W_AIR, 1100, 3000, 0.5f, 0.12f, 0, 0.4f); break;
    // the modifiers: coins, a sodden bag bursting, a growl through a comb, paper chains pulling tight, two low voices a half step apart
    case SFX_GOLD: spill(W_COIN, 5, 1700, 0.5f, 0.24f, 0.16f, 0, 0.045f); crush(1800, 1300, 0.12f, 0.12f); break;
    case SFX_BURST: tear(1300, 300, 0.26f, 0.46f, 0, 2); vo(W_PLOP, 420, 90, 0.20f, 0.38f); for (int i = 0; i < 3; i++) vo(W_PLOP, 420 - i * 80.f, 180, 0.07f, 0.15f, 0.09f + i * 0.055f); break;
    case SFX_RAGE: vo(W_COMB, 74, 112, 0.42f, 0.34f); vo(W_CHOIR, 82, 123, 0.42f, 0.20f); tear(600, 1500, 0.35f, 0.24f, 0, -1); break;
    case SFX_CHAIN: for (int i = 0; i < 7; i++) knock(560 + (i * 5 % 7) * 60.f, 0.06f, 0.22f, i * 0.036f, 4); tear(1300, 700, 0.24f, 0.20f, 0, -1); break;
    case SFX_CURSE: vo(W_CHOIR, kn(50), kn(47), 0.9f, 0.26f); vo(W_CHOIR, kn(51), kn(46), 0.9f, 0.20f); reed(38, 0.8f, 0.14f); crush(500, 900, 0.7f, 0.24f, 0, -1); break;
    // the late game: a sheet pulled under another, card shoveled aside, one long breath through paper, the box and the voices on a bare fifth
    case SFX_DIVE: tear(900 * p, 260 * p, 0.5f, 0.48f, 0, 1.0f); vo(W_THUD, 135 * p, 44 * p, 0.45f, 0.36f); break;
    case SFX_DIG: for (int i = 0; i < 2; i++) { knock(330, 0.10f, 0.26f, i * 0.32f); tear(1500, 600, 0.18f, 0.44f, i * 0.32f, 1.5f); crush(900, 600, 0.14f, 0.20f, 0.14f + i * 0.32f); } knock(115, 0.35f, 0.60f, 0.68f); thump(100, 0.4f, 0.40f, 0.68f); break;
    case SFX_BREATH: vo(W_AIR, 280, 1300, 0.95f, 0.28f, 0, -1); flap(7, 19, 0.95f, 0.40f); crush(900, 240, 1.1f, 0.40f, 0.8f, -1); vo(W_AIR, 1100, 170, 1.2f, 0.28f, 0.8f, -1); vo(W_CHOIR, kn(38), kn(37), 1.7f, 0.26f, 0.2f); vo(W_CHOIR, kn(44), kn(43), 1.7f, 0.17f, 0.2f); break;
    case SFX_KNOT: for (int i = 0; i < 7; i++) knock((230 + i * 26) * p, 0.07f, 0.24f + i * 0.02f, 0.46f * sqrtf(i / 7.f), 2); tear(500 * p, 1400 * p, 0.52f, 0.30f, 0, -1); thump(122 * p, 0.55f, 0.52f, 0.52f); vo(W_CHOIR, kn(33), kn(32), 1.3f, 0.22f, 0.46f); break;
    case SFX_LEGEND: vo(W_TOLL, kn(50), kn(50), 2.8f, 0.26f); thump(96, 0.7f, 0.52f); for (int i = 0; i < 3; i++) { const float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, kn(n), kn(n), 1.7f, 0.17f, 0.15f + i * 0.12f); reed(n, 1.5f, 0.11f, 0.15f + i * 0.12f); tine(n + 24, 1.6f, 0.16f, 0.15f + i * 0.12f); } break;
    // what missions bring: two barks through a paper cone, a sigh of many voices, a line going out, the biggest cut, the thing that should not be, a page opening, something being eaten
    case SFX_HOUND: for (int i = 0; i < 2; i++) { vo(W_COMB, 290 * p, 135 * p, 0.13f, 0.32f, i * 0.16f); vo(W_CHOIR, 300 * p, 135 * p, 0.13f, 0.28f, i * 0.16f); tear(1000 * p, 500 * p, 0.09f, 0.26f, i * 0.16f, 2); } break;
    case SFX_SOULS: vo(W_CHOIR, kn(62), kn(69), 0.8f, 0.18f); vo(W_CHOIR, kn(65), kn(74), 0.8f, 0.14f, 0.05f); flap(9, 18, 0.7f, 0.22f); tine(86, 0.8f, 0.05f, 0.2f); break;
    case SFX_HOOK: flap(26 * p, 52 * p, 0.24f, 0.30f); spill(W_CARD, 3, 560, 0.4f, 0.09f, 0.20f, 0.12f, 0.04f); knock(170, 0.14f, 0.36f, 0.14f); break;
    case SFX_FIFTH: tear(900, 2600, 0.24f, 0.46f, 0, -1); thump(108, 0.7f, 0.52f, 0.20f); for (int i = 0; i < 3; i++) { const float n = i == 0 ? 50.f : i == 1 ? 57.f : 65.f; comb(n, 1.1f, 0.13f, 0.24f + i * 0.10f); tine(n + 24, 1.5f, 0.20f, 0.24f + i * 0.10f); } reed(50, 1.3f, 0.12f, 0.24f); break;
    case SFX_HORROR: vo(W_THUD, 78, 26, 2.0f, 0.62f); tear(260, 1900, 1.1f, 0.62f, 0, -1); vo(W_COMB, 46, 80, 1.4f, 0.24f, 0.1f); crush(1500, 260, 1.0f, 0.44f, 0.95f, 1.0f); for (int i = 0; i < 4; i++) { const float n = 38 + i * 6.f + (i & 1); vo(W_CHOIR, kn(n), kn(n - 1), 1.9f, 0.15f, 0.2f + i * 0.09f); } for (int i = 0; i < 5; i++) tine(81 - i * 1.f, 1.0f, 0.09f, 0.9f + i * 0.13f); break;  // the box plays backward for a moment
    case SFX_UNLOCK: { knock(240, 0.10f, 0.34f); flap(14, 30, 0.35f, 0.26f, 0.04f); static const float n[] = {69, 74, 78, 81, 86}; for (int i = 0; i < 5; i++) tine(n[i], 1.5f, 0.24f, 0.22f + i * 0.09f); reed(62, 1.3f, 0.10f, 0.58f); reed(66, 1.3f, 0.07f, 0.58f); reed(69, 1.3f, 0.07f, 0.58f); } break;
    case SFX_TOLL: for (int i = 0; i < 3; i++) tear(1300 - i * 230.f, 400, 0.14f, 0.50f, i * 0.13f, 2); vo(W_THUD, 95, 34, 0.8f, 0.50f); crush(600, 300, 0.45f, 0.34f, 0.12f); vo(W_CHOIR, kn(41), kn(38), 1.1f, 0.22f, 0.3f); break;
    // a paper gate dropped into its slot. A dry crease and a whisper. The bell: card outside, tines inside. A gulp. Damp card giving way. Somebody nodding off
    case SFX_GATE: for (int i = 0; i < 5; i++) knock((620 - i * 40) * p, 0.05f, 0.20f, i * 0.028f, 4); vo(W_THUD, 125 * p, 44 * p, 0.40f, 0.44f, 0.15f); knock(150 * p, 0.35f, 0.55f, 0.15f); tear(900 * p, 420 * p, 0.14f, 0.24f, 0.15f, 2); break;
    case SFX_OMEN: crush(1300 * p, 1900 * p, 0.34f, 0.30f, 0, -1); vo(W_CHOIR, kn(56), kn(55), 0.6f, 0.12f, 0.05f); tine(80, 0.6f, 0.05f, 0.1f); break;
    case SFX_BELL: vo(W_TOLL, kn(45) * p, kn(45) * p, 3.4f, 0.34f); vo(W_SINE, kn(33) * p, kn(33) * p, 2.2f, 0.22f, 0, 1.6f); tine(69, 1.8f, 0.14f); tine(76, 1.6f, 0.08f, 0.01f); knock(260 * p, 0.12f, 0.24f); break;
    case SFX_GULP: vo(W_PLOP, 110 * p, 340 * p, 0.12f, 0.40f); vo(W_PLOP, 380 * p, 78 * p, 0.22f, 0.42f, 0.09f); crush(700 * p, 300 * p, 0.26f, 0.32f, 0.05f); break;
    case SFX_ROT: for (int i = 0; i < 5; i++) knock(380 - i * 45.f, 0.08f, 0.32f, i * 0.055f + (i & 1) * 0.02f, 4); crush(900, 300, 0.45f, 0.34f, 0.05f); knock(120, 0.35f, 0.46f, 0.36f); vo(W_THUD, 110, 48, 0.4f, 0.32f, 0.36f); break;
    case SFX_SLEEP: { vo(W_CHOIR, kn(65), kn(57), 1.1f, 0.15f); static const float zn[] = {77, 74, 69}; for (int i = 0; i < 3; i++) tine(zn[i], 1.2f, 0.11f, 0.1f + i * (0.20f + i * 0.06f)); flap(11, 5, 0.9f, 0.10f); } break;
    // the later specials: a crooked little tune on a reed, a card spring let go, a brick of card falling out, a tine pulled tight
    case SFX_PIPE: { static const float n[] = {74, 77, 76, 69}; for (int i = 0; i < 4; i++) reed(n[i], i == 3 ? 0.5f : 0.2f, 0.10f, i * 0.16f); vo(W_AIR, 1500, 1200, 0.8f, 0.05f); } break;
    case SFX_HOP: vo(W_PLOP, 150 * p, 520 * p, 0.16f, 0.30f); flap(40, 18, 0.22f, 0.16f); break;
    case SFX_BRICK: knock(420 * p, 0.06f, 0.30f); knock(300 * p, 0.07f, 0.20f, 0.05f); break;
    case SFX_WARD: tine(74, 0.9f, 0.12f); tine(81, 1.0f, 0.10f, 0.07f); break;
    // the other heroes: a coin flicked, card turning over in the air, one tick, ash coming down with embers in it, a psalm on the reeds, a purse
    // dropped on a cardboard lid, a guillotine for paper, a music box whose spring lets go
    case SFX_COIN: hitv(W_COIN, 1850, 0.25f, 0.15f, 0, 5); flap(60, 50, 0.05f, 0.08f); break;
    case SFX_AXE: flap(11, 16, 0.36f, 0.50f); knock(200, 0.12f, 0.26f); break;
    case SFX_TICK: knock(1000, 0.04f, 0.40f, 0, 5); knock(740, 0.05f, 0.36f, 0.16f, 5); break;
    case SFX_ASH: crush(1700 * p, 500 * p, 1.4f, 0.52f, 0, -1); vo(W_AIR, 1400 * p, 230 * p, 1.4f, 0.24f, 0, -1); vo(W_CHOIR, kn(45) * p, kn(44) * p, 1.2f, 0.18f, 0.1f); break;
    case SFX_VIGIL: { static const float n[] = {50, 57, 62, 65}; for (int i = 0; i < 4; i++) { reed(n[i], 1.6f, 0.10f, i * 0.10f); vo(W_CHOIR, kn(n[i]) * p, kn(n[i]) * p, 1.7f, 0.12f, i * 0.10f); } tine(86, 1.2f, 0.12f, 0.1f); } break;
    case SFX_DEBT: thump(142, 0.3f, 0.36f); knock(150, 0.25f, 0.42f); spill(W_COIN, 8, 1500 * p, 0.7f, 0.24f, 0.17f, 0.04f, 0.042f); break;
    case SFX_DROP: tear(900 * p, 2600 * p, 0.22f, 0.46f, 0, -1); vo(W_THUD, 125 * p, 36 * p, 0.7f, 0.58f, 0.2f); knock(140 * p, 0.35f, 0.55f, 0.2f); tear(1500 * p, 500 * p, 0.12f, 0.36f, 0.2f, 3); break;
    case SFX_CLOCK: for (int i = 0; i < 9; i++) { const float d = 0.05f + 0.08f * i * (1 + i * 0.10f); tine(86 - penta(i) * 0.5f - (i > 5 ? 1 : 0), 0.9f, 0.18f - i * 0.012f, d); knock((1000 - i * 52) * p, 0.04f, 0.26f - i * 0.02f, d, 5); } reed(38, 1.2f, 0.12f); break;
    case SFX_ROUND: { static const float n[] = {81, 77, 74, 69}; for (int i = 0; i < 4; i++) tine(n[i], 1.8f, 0.22f, i * 0.20f + i * i * 0.02f); reed(50, 1.1f, 0.13f, 0.7f); reed(57, 1.1f, 0.10f, 0.7f); } break;  // the box winds down: over, for now
    }
}
static bool tonal(int id) { return id == SFX_HORN || id == SFX_LOSE || id == SFX_WIN || id == SFX_CRY || id == SFX_RALLY || id == SFX_LEVEL || id == SFX_UPGRADE || id == SFX_START || id == SFX_ROUND || id == SFX_LEGEND || id == SFX_FIFTH || id == SFX_UNLOCK || id == SFX_VIGIL || id == SFX_BELL || id == SFX_HEAL || id == SFX_MAGIC || id == SFX_SKIN || id == SFX_BOSSDIE || id == SFX_CLOCK || id == SFX_SLEEP || id == SFX_PIPE || id == SFX_WARD; }  // these stay exactly in tune
