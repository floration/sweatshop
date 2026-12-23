// Every effect, included by audio.h. Three rules: things are struck, blown or sung, never beeped; nothing sounds the same twice;
// whatever has a note takes it from the key of the music that is playing.
static float g_jf = 1, g_jv = 1;  // this play's own pitch and loudness, a hair off the last one
static float g_wet = 1;           // how much of the chamber it gets
static int g_keyShift = 0;        // from D, where the notes below are written, to the tune's own key
static uint32_t g_voSeed = 1;
static uint32_t voRand() { g_voSeed = g_voSeed * 1664525u + 1013904223u; return g_voSeed >> 9; }
// wave, start Hz, end Hz, seconds, volume, delay, curve. For struck things curve is how hard the mallet is; for air below 0 means it swells and fades.
static void vo(int w, float f0, float f1, float dur, float vol, float delay = 0, float curve = 3) {
    Vo v = {w, f0 * g_jf, f1 * g_jf, dur, vol * g_jv, g_pan, delay, curve}; v.wet = g_wet; v.ns = (voRand() << 3) | 1; g_pend.push_back(v);
}
static float hz(float n) { return 440 * powf(2, (n - 69) / 12); }
static float kn(float n) { return hz(n + g_keyShift); }
static float penta(int i) { static const float s[5] = {0, 3, 5, 7, 10}; i = tmax(i, 0); return s[i % 5] + 12.f * (i / 5); }  // the five notes that never clash
// something struck: material, Hz, seconds until silent, volume, delay, hardness
static void hitv(int w, float f, float dur, float vol, float delay = 0, float hard = 3) { vo(w, f, f, dur, vol, delay, hard); }
// a handful of the same thing, scattered in time and pitch
static void spill(int w, int n, float f, float spread, float dur, float vol, float t0, float gap, float hard = 4) { for (int i = 0; i < n; i++) { float a = (voRand() & 1023) / 1023.f, b = (voRand() & 1023) / 1023.f; hitv(w, f * (1 + spread * (a - 0.5f)), dur * (0.7f + 0.6f * b), vol * (1 - 0.6f * i / n), t0 + gap * (i + 0.6f * b), hard); } }

static void sfxVoices(int id, float p) {
    switch (id) {
    // the pop: a skin letting go and the little hollow inside it. Its note climbs the scale with the layer, so a chain plays a run.
    case SFX_POP: { const float f = kn(62 + penta((int)lroundf((p - 1) / 0.07f) + 2)); vo(W_PLOP, f * 2.3f, f, 0.10f, 0.36f); vo(W_AIR, 4200, 1500, 0.03f, 0.20f, 0, 4); hitv(W_WOOD, f * 1.5f, 0.05f, 0.05f); } break;
    case SFX_TINK: hitv(W_IRON, 1180, 0.16f, 0.20f, 0, 4); hitv(W_STONE, 700, 0.05f, 0.12f); break;
    // a flowerpot: a hollow knock, then the shards. A church window: one crack, then splinters ringing. A coffin lid: wood, a thump, two nails.
    case SFX_CLAY: hitv(W_STONE, 330, 0.16f, 0.42f); vo(W_AIR, 1500, 500, 0.08f, 0.17f); spill(W_STONE, 5, 1000, 0.9f, 0.07f, 0.13f, 0.03f, 0.024f); break;
    case SFX_GLASS: vo(W_AIR, 3800, 1800, 0.05f, 0.13f, 0, 4); hitv(W_GLASS, 820, 0.25f, 0.15f, 0, 5); spill(W_GLASS, 7, 1700, 0.9f, 0.24f, 0.10f, 0.012f, 0.030f, 5); break;
    case SFX_COFFIN: vo(W_DRUM, 135, 72, 0.28f, 0.42f); hitv(W_WOOD, 165, 0.24f, 0.42f); vo(W_AIR, 620, 220, 0.14f, 0.18f); for (int i = 0; i < 2; i++) hitv(W_IRON, 760 + i * 130.f, 0.08f, 0.08f, 0.07f + i * 0.09f); break;
    // the beasts going down: a body, the air leaving it, and a voice
    case SFX_MINNOW: vo(W_THUD, 150, 50, 0.42f, 0.42f); vo(W_AIR, 1200, 210, 0.55f, 0.40f, 0, 1.8f); vo(W_CHOIR, 116, 66, 0.5f, 0.30f, 0.02f); break;
    case SFX_WHALE: vo(W_THUD, 130, 34, 0.8f, 0.60f); vo(W_AIR, 1500, 150, 1.1f, 0.44f, 0, 1.6f); vo(W_CHOIR, 104, 50, 1.0f, 0.42f, 0.04f); hitv(W_WOOD, 120, 0.35f, 0.22f, 0.06f); break;
    case SFX_SCREAM: vo(W_AIR, 600, 3300, 0.60f, 0.50f, 0, -1); vo(W_AIR, 3000, 420, 0.7f, 0.30f, 0.34f, 1.5f); vo(W_CHOIR, 330, 700, 0.55f, 0.15f, 0.02f); vo(W_THUD, 90, 45, 0.5f, 0.3f, 0.36f); break;
    case SFX_HORN: for (int i = 0; i < 2; i++) { vo(W_BRASS, kn(43) * p, kn(43) * p, 0.44f, 0.36f, i * 0.52f, 0.4f); vo(W_BRASS, kn(50) * p, kn(50) * p, 0.44f, 0.26f, i * 0.52f, 0.4f); vo(W_CHOIR, kn(43) * p, kn(43) * p, 0.5f, 0.18f, i * 0.52f); } break;
    case SFX_VANISH: vo(W_FLUTE, 740, 370, 0.6f, 0.17f, 0, 1); vo(W_FLUTE, 784, 392, 0.6f, 0.13f, 0.05f, 1); vo(W_AIR, 2200, 500, 0.6f, 0.17f, 0, -1); spill(W_GLASS, 3, kn(86), 0.02f, 0.4f, 0.05f, 0.05f, 0.09f); break;
    case SFX_INHALE: vo(W_AIR, 240, 1900, 0.70f, 0.50f, 0, -1); vo(W_CHOIR, 82, 130, 0.65f, 0.22f); break;
    case SFX_SKIN: vo(W_AIR, 300, 1500, 0.40f, 0.30f, 0, -1); vo(W_CHOIR, kn(45), kn(57), 0.4f, 0.22f); vo(W_BRASS, kn(57), kn(57), 0.8f, 0.24f, 0.27f, 1); vo(W_BRASS, kn(62), kn(62), 0.8f, 0.20f, 0.27f, 1); vo(W_DRUM, 110, 50, 0.4f, 0.4f, 0.27f); break;
    case SFX_BOSSDIE: vo(W_THUD, 150, 28, 1.5f, 0.70f); vo(W_DRUM, 92, 44, 0.9f, 0.45f, 0.02f); vo(W_AIR, 2100, 130, 1.7f, 0.46f, 0, 1.8f); vo(W_CHOIR, kn(50), kn(38), 1.4f, 0.34f, 0.1f); vo(W_TOLL, kn(38), kn(38), 2.8f, 0.32f, 0.45f); for (int i = 0; i < 7; i++) vo(W_LUTE, kn(62 + penta(i)), kn(62 + penta(i)), 1.1f, 0.20f, 0.5f + i * 0.08f); break;
    // a life lost: a post breaking and a low drum
    case SFX_LEAK: vo(W_DRUM, 150, 64, 0.42f, 0.62f); hitv(W_WOOD, 175, 0.20f, 0.38f, 0.01f); hitv(W_WOOD, 290, 0.10f, 0.22f, 0.045f, 5); vo(W_AIR, 800, 240, 0.14f, 0.20f); break;
    // the organ steps down into the grave and a bell tolls; a win is the same minor walk that ends on a major chord
    case SFX_LOSE: { static const float n[] = {62, 60, 58, 57}; for (int i = 0; i < 4; i++) { float e = i == 3 ? 1.7f : 0.46f; vo(W_ORGAN, kn(n[i]), kn(n[i]), e, 0.20f, i * 0.42f); vo(W_ORGAN, kn(n[i] - 12), kn(n[i] - 12), e, 0.20f, i * 0.42f); vo(W_CHOIR, kn(n[i] + 3 + (i == 3)), kn(n[i] + 3 + (i == 3)), e, 0.22f, i * 0.42f); } vo(W_TOLL, kn(45), kn(45), 3.2f, 0.42f, 1.26f); vo(W_DRUM, 80, 38, 0.9f, 0.4f, 1.26f); } break;
    case SFX_WIN: { static const float n[] = {62, 65, 67, 69, 74}; for (int i = 0; i < 5; i++) { float e = i == 4 ? 1.8f : 0.28f; vo(W_BRASS, kn(n[i]), kn(n[i]), e, 0.20f, i * 0.24f, 0.7f); vo(W_LUTE, kn(n[i]), kn(n[i]), 0.9f, 0.20f, i * 0.24f); vo(W_ORGAN, kn(n[i] - 12), kn(n[i] - 12), e, 0.13f, i * 0.24f); vo(W_DRUM, 112, 62, 0.35f, 0.32f, i * 0.24f); } static const float c[] = {62, 66, 69, 78}; for (float k : c) vo(W_CHOIR, kn(k), kn(k), 2.0f, 0.14f, 0.96f); vo(W_TOLL, kn(62), kn(62), 2.6f, 0.26f, 0.96f); } break;
    // shots sit low in the mix, each tower made of its own stuff: a dart is feathers, tacks are nails, a wheel is turning air
    case SFX_DART: vo(W_AIR, 1900 * p, 800 * p, 0.08f, 0.17f, 0, 2.5f); hitv(W_WOOD, 540 * p, 0.06f, 0.11f); break;
    case SFX_TACKS: spill(W_IRON, 4, 1250, 0.4f, 0.07f, 0.09f, 0, 0.018f); vo(W_DRUM, 250, 170, 0.12f, 0.22f); vo(W_AIR, 1700, 900, 0.06f, 0.10f); break;
    case SFX_RANG: for (int i = 0; i < 4; i++) vo(W_AIR, 620 + i * 130.f, 980 + i * 130.f, 0.12f, 0.30f - i * 0.055f, i * 0.088f, -1); break;
    case SFX_CANNON: vo(W_THUD, 220, 56, 0.26f, 0.46f); vo(W_DRUM, 150, 72, 0.2f, 0.20f); vo(W_AIR, 1000, 230, 0.20f, 0.26f, 0, 2.5f); break;
    case SFX_BOOM: vo(W_THUD, 140 * p, 40, 0.38f, 0.42f); vo(W_AIR, 850 * p, 110, 0.42f, 0.36f, 0, 2.2f); spill(W_STONE, 3, 620, 0.8f, 0.05f, 0.05f, 0.10f, 0.05f); break;
    case SFX_SNOW: vo(W_AIR, 1300, 2500, 0.30f, 0.17f, 0, -1); hitv(W_GLASS, kn(86), 0.40f, 0.045f, 0.04f); hitv(W_GLASS, kn(93), 0.35f, 0.03f, 0.10f); break;
    case SFX_SAP: vo(W_PLOP, 480, 150, 0.13f, 0.26f); vo(W_PLOP, 260, 560, 0.07f, 0.11f, 0.055f); vo(W_AIR, 500, 260, 0.09f, 0.09f); break;
    case SFX_SNIPE: vo(W_AIR, 2300 * p, 350 * p, 0.12f, 0.30f, 0, 3.5f); vo(W_THUD, 260 * p, 74 * p, 0.16f, 0.30f); vo(W_AIR, 750 * p, 260 * p, 0.45f, 0.08f, 0.07f, 1.6f); break;
    case SFX_BOAT: for (int i = 0; i < 2; i++) { vo(W_THUD, 235, 88, 0.12f, 0.22f, i * 0.06f); vo(W_AIR, 850, 320, 0.08f, 0.12f, i * 0.06f); } break;
    case SFX_PLANE: vo(W_AIR, 1300, 2000, 0.10f, 0.14f, 0, 1.5f); for (int i = 0; i < 2; i++) hitv(W_WOOD, 310, 0.05f, 0.09f, i * 0.035f); break;
    case SFX_MAGIC: hitv(W_GLASS, kn(74), 0.45f, 0.12f, 0, 2); hitv(W_GLASS, kn(81), 0.50f, 0.09f, 0.05f, 2); vo(W_AIR, 1500, 2800, 0.20f, 0.06f, 0, -1); break;
    case SFX_ZAP: for (int i = 0; i < 3; i++) vo(W_AIR, 3300 - i * 600.f, 1300, 0.032f, 0.17f - i * 0.03f, i * 0.021f, 4); vo(W_RASP, 210, 90, 0.11f, 0.16f, 0, 2); hitv(W_GLASS, 1150, 0.10f, 0.05f); break;
    case SFX_FIRE: vo(W_AIR, 320, 850, 0.34f, 0.44f, 0, -1); vo(W_AIR, 1300, 450, 0.20f, 0.12f, 0, 1.5f); break;
    case SFX_SPIKES: spill(W_IRON, 3, 980, 0.35f, 0.10f, 0.10f, 0, 0.034f); hitv(W_WOOD, 300, 0.09f, 0.18f); break;
    case SFX_LASER: vo(W_PLOP, 980, 380, 0.09f, 0.12f); hitv(W_GLASS, 1300, 0.09f, 0.045f); break;
    case SFX_STOMP: vo(W_THUD, 110, 30, 0.50f, 0.62f); vo(W_AIR, 360, 80, 0.34f, 0.36f, 0, 2); hitv(W_STONE, 210, 0.16f, 0.20f); spill(W_STONE, 4, 700, 0.9f, 0.05f, 0.07f, 0.09f, 0.04f); break;
    case SFX_SLING: vo(W_AIR, 1500, 700, 0.05f, 0.13f); vo(W_PLOP, 640, 330, 0.08f, 0.20f); break;
    // Dread Horn: a blown horn that rises, over one big drum hit. Blood Oath: a drum roll, then men's voices and low horns on one bare fifth.
    case SFX_CRY: vo(W_BRASS, kn(55), kn(62), 0.3f, 0.34f, 0, 0.3f); vo(W_BRASS, kn(62), kn(62), 0.85f, 0.34f, 0.28f, 0.9f); vo(W_BRASS, kn(69), kn(69), 0.85f, 0.20f, 0.28f, 0.9f); vo(W_CHOIR, kn(50), kn(50), 0.9f, 0.20f, 0.28f); vo(W_DRUM, 125, 44, 0.7f, 0.65f, 0.28f); break;
    case SFX_RALLY: for (int i = 0; i < 7; i++) vo(W_DRUM, 108 + (i & 1) * 34.f, 66, 0.2f, 0.20f + i * 0.05f, i * 0.055f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, kn(n), kn(n), 1.0f, 0.26f, 0.38f); vo(W_BRASS, kn(n), kn(n), 0.8f, 0.15f, 0.38f, 0.8f); } break;
    case SFX_LEVEL: { static const float n[] = {62, 65, 69, 74}; for (int i = 0; i < 4; i++) vo(W_LUTE, kn(n[i]), kn(n[i]), 1.1f, 0.30f, i * 0.085f); vo(W_TOLL, kn(74), kn(74), 1.7f, 0.16f, 0.26f); hitv(W_GLASS, kn(86), 0.7f, 0.05f, 0.26f, 2); } break;
    case SFX_PLACE: hitv(W_WOOD, 225, 0.18f, 0.40f); vo(W_DRUM, 165, 92, 0.18f, 0.34f); hitv(W_STONE, 540, 0.06f, 0.10f, 0.02f); vo(W_LUTE, kn(62), kn(62), 0.5f, 0.12f, 0.04f); break;
    case SFX_UPGRADE: { const int i = (int)lroundf((p - 1) * 10); hitv(W_IRON, 830, 0.40f, 0.20f, 0, 4); hitv(W_WOOD, 260, 0.08f, 0.20f); vo(W_LUTE, kn(50 + penta(i)), kn(50 + penta(i)), 0.8f, 0.32f, 0.06f); vo(W_LUTE, kn(57 + penta(i)), kn(57 + penta(i)), 0.9f, 0.30f, 0.14f); } break;  // a hammer on iron, then a fifth
    case SFX_SELL: spill(W_COIN, 5, 1500, 0.5f, 0.22f, 0.16f, 0, 0.045f); hitv(W_WOOD, 330, 0.08f, 0.16f); break;
    case SFX_CLICK: hitv(W_WOOD, 480, 0.08f, 0.30f); hitv(W_STONE, 850, 0.03f, 0.07f); break;
    case SFX_NO: hitv(W_WOOD, 185, 0.14f, 0.44f); hitv(W_WOOD, 139, 0.20f, 0.46f, 0.11f); break;
    case SFX_START: vo(W_DRUM, 98, 47, 0.5f, 0.52f); vo(W_DRUM, 98, 47, 0.6f, 0.58f, 0.22f); for (int i = 0; i < 2; i++) { vo(W_BRASS, kn(50 + i * 7.f), kn(50 + i * 7.f), 0.9f, 0.24f, 0.22f, 0.8f); vo(W_CHOIR, kn(50 + i * 7.f), kn(50 + i * 7.f), 0.9f, 0.12f, 0.22f); } break;  // two drums and a war horn
    // the specials: a crackle, a soft whump, a wet blip, two rising chimes, a hiss that climbs
    case SFX_SHOCK: for (int i = 0; i < 5; i++) vo(W_AIR, 3000 - i * 330.f, 1100, 0.04f, 0.22f - i * 0.025f, i * 0.034f, 4); vo(W_RASP, 170, 80, 0.2f, 0.24f, 0, 1.5f); vo(W_THUD, 130, 55, 0.24f, 0.32f); break;
    case SFX_PUFF: vo(W_AIR, 620, 210, 0.45f, 0.42f, 0, 1.6f); vo(W_THUD, 140, 62, 0.18f, 0.24f); break;
    case SFX_BUBBLE: vo(W_PLOP, 360 * p, 800 * p, 0.09f, 0.26f); vo(W_PLOP, 520 * p, 1150 * p, 0.07f, 0.15f, 0.06f); break;
    case SFX_HEAL: hitv(W_GLASS, kn(74), 0.5f, 0.10f, 0, 2); hitv(W_GLASS, kn(81), 0.6f, 0.10f, 0.10f, 2); vo(W_FLUTE, kn(74), kn(74), 0.3f, 0.09f, 0, 1); vo(W_FLUTE, kn(81), kn(81), 0.35f, 0.09f, 0.10f, 1); break;
    case SFX_FUSE: vo(W_AIR, 1100, 3400, 0.5f, 0.22f, 0, 0.4f); spill(W_STONE, 6, 1500, 0.8f, 0.03f, 0.10f, 0.02f, 0.07f, 6); vo(W_CHOIR, 150, 300, 0.45f, 0.10f); break;
    // the modifiers: coins on stone, a wet burst, a growl, links pulling tight, two low voices a half step apart
    case SFX_GOLD: spill(W_COIN, 6, 1700, 0.5f, 0.24f, 0.17f, 0, 0.045f); break;
    case SFX_BURST: vo(W_AIR, 850, 140, 0.30f, 0.42f, 0, 2.2f); vo(W_PLOP, 420, 90, 0.20f, 0.40f); for (int i = 0; i < 3; i++) vo(W_PLOP, 420 - i * 80.f, 180, 0.07f, 0.17f, 0.09f + i * 0.055f); break;
    case SFX_RAGE: vo(W_RASP, 74, 112, 0.42f, 0.36f, 0, 0.8f); vo(W_CHOIR, 82, 123, 0.42f, 0.28f); vo(W_AIR, 350, 900, 0.35f, 0.15f, 0, -1); break;
    case SFX_CHAIN: spill(W_IRON, 7, 560, 0.6f, 0.13f, 0.18f, 0, 0.036f); vo(W_AIR, 1300, 600, 0.22f, 0.10f, 0, -1); break;
    case SFX_CURSE: vo(W_CHOIR, kn(50), kn(47), 0.9f, 0.30f); vo(W_CHOIR, kn(51), kn(46), 0.9f, 0.24f); vo(W_THUD, 85, 45, 0.5f, 0.30f); break;
    // the late game: earth closing over something, a shovel and a lid, one long breath in and out, a bell and a choir on a bare fifth
    case SFX_DIVE: vo(W_AIR, 560 * p, 130 * p, 0.5f, 0.44f, 0, 1.4f); vo(W_THUD, 135 * p, 44 * p, 0.45f, 0.36f); spill(W_STONE, 4, 480, 0.8f, 0.06f, 0.08f, 0.05f, 0.06f); break;
    case SFX_DIG: for (int i = 0; i < 2; i++) { hitv(W_IRON, 520, 0.12f, 0.12f, i * 0.32f); vo(W_AIR, 1500, 500, 0.16f, 0.32f, i * 0.32f, 2); spill(W_STONE, 5, 560, 0.9f, 0.05f, 0.12f, 0.12f + i * 0.32f, 0.03f); } hitv(W_WOOD, 130, 0.35f, 0.50f, 0.68f); vo(W_DRUM, 100, 46, 0.4f, 0.45f, 0.68f); break;
    case SFX_BREATH: vo(W_AIR, 280, 1300, 0.95f, 0.40f, 0, -1); vo(W_AIR, 1100, 170, 1.2f, 0.42f, 0.8f, -1); vo(W_CHOIR, kn(38), kn(37), 1.7f, 0.34f, 0.2f); vo(W_CHOIR, kn(44), kn(43), 1.7f, 0.22f, 0.2f); break;
    // rope creaking tight, then a tug
    case SFX_KNOT: for (int i = 0; i < 7; i++) hitv(W_WOOD, (230 + i * 26) * p, 0.07f, 0.16f + i * 0.02f, 0.46f * sqrtf(i / 7.f), 2); vo(W_AIR, 400 * p, 700 * p, 0.55f, 0.18f, 0, -1); vo(W_DRUM, 118 * p, 50 * p, 0.55f, 0.55f, 0.52f); vo(W_CHOIR, kn(33), kn(32), 1.3f, 0.26f, 0.46f); break;
    case SFX_LEGEND: vo(W_TOLL, kn(50), kn(50), 3.0f, 0.36f); vo(W_DRUM, 92, 42, 0.7f, 0.55f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 62.f; vo(W_CHOIR, kn(n), kn(n), 1.7f, 0.22f, 0.15f + i * 0.12f); vo(W_ORGAN, kn(n), kn(n), 1.5f, 0.11f, 0.15f + i * 0.12f); } break;
    // what missions bring: two barks, a sigh of many voices, a rope going out with iron on the end, the biggest upgrade, the thing that should not be, a lock opening, something being eaten
    case SFX_HOUND: for (int i = 0; i < 2; i++) { vo(W_CHOIR, 300 * p, 135 * p, 0.13f, 0.44f, i * 0.16f); vo(W_RASP, 190 * p, 90 * p, 0.11f, 0.20f, i * 0.16f, 1.6f); vo(W_AIR, 900 * p, 350 * p, 0.10f, 0.16f, i * 0.16f, 2); } break;
    case SFX_SOULS: vo(W_CHOIR, kn(62), kn(69), 0.8f, 0.22f); vo(W_CHOIR, kn(65), kn(74), 0.8f, 0.17f, 0.05f); vo(W_AIR, 700, 1900, 0.65f, 0.13f, 0, -1); break;
    case SFX_HOOK: vo(W_AIR, 700 * p, 2000 * p, 0.22f, 0.24f, 0, -1); spill(W_IRON, 3, 720, 0.4f, 0.11f, 0.14f, 0.12f, 0.04f); hitv(W_WOOD, 170, 0.14f, 0.32f, 0.14f); break;
    case SFX_FIFTH: hitv(W_IRON, 420, 1.0f, 0.24f, 0, 3); vo(W_AIR, 1700, 500, 0.12f, 0.20f); vo(W_DRUM, 105, 44, 0.7f, 0.55f, 0.06f); for (int i = 0; i < 3; i++) { float n = i == 0 ? 50.f : i == 1 ? 57.f : 65.f; vo(W_BRASS, kn(n), kn(n), 1.2f, 0.18f, 0.12f + i * 0.10f, 0.7f); vo(W_LUTE, kn(n + 12), kn(n + 12), 1.2f, 0.14f, 0.12f + i * 0.10f); } vo(W_TOLL, kn(62), kn(62), 2.4f, 0.22f, 0.4f); break;
    case SFX_HORROR: vo(W_THUD, 78, 26, 2.0f, 0.66f); vo(W_RASP, 46, 80, 1.5f, 0.34f, 0.1f, 0.5f); vo(W_AIR, 200, 1200, 1.2f, 0.38f, 0, -1); vo(W_AIR, 1600, 130, 1.1f, 0.38f, 1.0f, 1.5f); for (int i = 0; i < 4; i++) { float n = 38 + i * 6.f + (i & 1); vo(W_CHOIR, kn(n), kn(n - 1), 2.0f, 0.19f, 0.2f + i * 0.09f); } vo(W_TOLL, kn(38), kn(38), 2.8f, 0.40f, 1.0f); break;
    case SFX_UNLOCK: hitv(W_IRON, 900, 0.10f, 0.16f); hitv(W_WOOD, 240, 0.12f, 0.36f, 0.09f); { static const float n[] = {57, 62, 66, 69, 74}; for (int i = 0; i < 5; i++) vo(W_LUTE, kn(n[i]), kn(n[i]), 1.3f, 0.29f, 0.22f + i * 0.09f); } vo(W_TOLL, kn(74), kn(74), 2.0f, 0.18f, 0.62f); vo(W_CHOIR, kn(62), kn(62), 1.3f, 0.16f, 0.62f); hitv(W_GLASS, kn(86), 0.8f, 0.05f, 0.62f, 2); break;
    case SFX_TOLL: for (int i = 0; i < 3; i++) vo(W_AIR, 1000 - i * 230.f, 220, 0.15f, 0.36f, i * 0.13f, 2); vo(W_THUD, 95, 34, 0.8f, 0.50f); hitv(W_WOOD, 140, 0.3f, 0.40f, 0.05f); vo(W_CHOIR, kn(41), kn(38), 1.1f, 0.28f, 0.3f); break;
    // an iron gate let go: chain running, then the ground. A dry creak and a whisper. One stroke of a big bell with its hum. A gulp from under water.
    // Boards giving way. And somebody nodding off
    case SFX_GATE: spill(W_IRON, 5, 760 * p, 0.5f, 0.08f, 0.13f, 0, 0.028f); vo(W_THUD, 125 * p, 44 * p, 0.40f, 0.46f, 0.15f); hitv(W_IRON, 205 * p, 0.70f, 0.28f, 0.15f, 2); vo(W_AIR, 1000 * p, 220 * p, 0.18f, 0.26f, 0.15f, 2); break;
    case SFX_OMEN: for (int i = 0; i < 4; i++) hitv(W_WOOD, (330 + i * 40) * p, 0.06f, 0.14f, i * 0.05f, 2); vo(W_AIR, 1500, 2600, 0.40f, 0.14f, 0.08f, -1); vo(W_CHOIR, kn(56), kn(55), 0.6f, 0.13f, 0.05f); break;
    case SFX_BELL: vo(W_TOLL, kn(45) * p, kn(45) * p, 3.6f, 0.44f); vo(W_TOLL, kn(57) * p, kn(57) * p, 2.4f, 0.15f); vo(W_SINE, kn(33) * p, kn(33) * p, 2.4f, 0.26f, 0, 1.6f); hitv(W_IRON, 420 * p, 0.5f, 0.10f, 0, 2); break;
    case SFX_GULP: vo(W_PLOP, 110 * p, 340 * p, 0.12f, 0.42f); vo(W_PLOP, 380 * p, 78 * p, 0.22f, 0.44f, 0.09f); vo(W_AIR, 480 * p, 140 * p, 0.26f, 0.24f, 0.05f, 1.6f); for (int i = 0; i < 2; i++) vo(W_PLOP, (380 + i * 110) * p, (760 + i * 130) * p, 0.07f, 0.13f, 0.27f + i * 0.08f); break;
    case SFX_ROT: for (int i = 0; i < 6; i++) hitv(W_WOOD, 420 - i * 45.f, 0.09f, 0.26f, i * 0.055f + (i & 1) * 0.02f, 5); vo(W_AIR, 700, 200, 0.4f, 0.20f, 0.04f, 1.2f); hitv(W_WOOD, 130, 0.35f, 0.42f, 0.36f); vo(W_THUD, 110, 48, 0.4f, 0.36f, 0.36f); break;
    case SFX_SLEEP: vo(W_CHOIR, kn(65), kn(57), 1.1f, 0.19f); vo(W_CHOIR, kn(60), kn(53), 1.2f, 0.15f, 0.15f); vo(W_AIR, 700, 260, 1.0f, 0.12f, 0.05f, -1); break;
    // the other heroes: a coin flicked, iron turning over in the air, one tick, ash coming down with embers in it, a psalm, a purse
    // dropped on a coffin lid, a blade that falls and stops, a clock whose spring lets go
    case SFX_COIN: hitv(W_COIN, 1850, 0.25f, 0.15f, 0, 5); vo(W_AIR, 1800, 1100, 0.03f, 0.07f); break;
    case SFX_AXE: for (int i = 0; i < 3; i++) vo(W_AIR, 520 + i * 80.f, 900 + i * 80.f, 0.12f, 0.32f - i * 0.07f, i * 0.09f, -1); hitv(W_WOOD, 200, 0.12f, 0.20f); break;
    case SFX_TICK: hitv(W_WOOD, 1050, 0.05f, 0.30f, 0, 5); hitv(W_IRON, 1500, 0.04f, 0.06f, 0, 5); hitv(W_WOOD, 760, 0.06f, 0.26f, 0.16f, 5); break;
    case SFX_ASH: vo(W_AIR, 1400 * p, 230 * p, 1.4f, 0.40f, 0, -1); spill(W_STONE, 10, 1300 * p, 0.9f, 0.03f, 0.14f, 0.06f, 0.09f, 6); vo(W_CHOIR, kn(45) * p, kn(44) * p, 1.2f, 0.24f, 0.1f); break;
    case SFX_VIGIL: { static const float n[] = {50, 57, 62, 65}; for (int i = 0; i < 4; i++) vo(W_CHOIR, kn(n[i]) * p, kn(n[i]) * p, 1.7f, 0.19f, i * 0.10f); hitv(W_GLASS, kn(86) * p, 1.0f, 0.08f, 0.1f, 2); vo(W_ORGAN, kn(38) * p, kn(38) * p, 1.5f, 0.14f); } break;
    case SFX_DEBT: vo(W_DRUM, 138, 72, 0.3f, 0.42f); hitv(W_WOOD, 150, 0.25f, 0.30f); spill(W_COIN, 9, 1500 * p, 0.7f, 0.24f, 0.19f, 0.04f, 0.042f); break;
    case SFX_DROP: vo(W_AIR, 700 * p, 2400 * p, 0.24f, 0.32f, 0, -1); vo(W_THUD, 125 * p, 36 * p, 0.7f, 0.60f, 0.2f); hitv(W_IRON, 330 * p, 1.0f, 0.28f, 0.2f, 3); vo(W_AIR, 1300 * p, 220 * p, 0.24f, 0.30f, 0.2f, 2); break;
    case SFX_CLOCK: vo(W_TOLL, kn(50) * p, kn(50) * p, 2.2f, 0.38f); for (int i = 0; i < 8; i++) { float d = 0.05f + 0.10f * i * (1 + i * 0.09f); hitv(W_WOOD, (1000 - i * 52) * p, 0.05f, 0.26f - i * 0.02f, d, 5); } vo(W_FLUTE, 660 * p, 330 * p, 1.1f, 0.12f, 0.05f, 1); break;
    case SFX_ROUND: vo(W_TOLL, kn(62), kn(62), 2.6f, 0.30f); vo(W_TOLL, kn(57), kn(57), 3.0f, 0.28f, 0.5f); break;  // the bell says it's over, for now
    }
}
static bool tonal(int id) { return id == SFX_HORN || id == SFX_LOSE || id == SFX_WIN || id == SFX_CRY || id == SFX_RALLY || id == SFX_LEVEL || id == SFX_UPGRADE || id == SFX_START || id == SFX_ROUND || id == SFX_LEGEND || id == SFX_FIFTH || id == SFX_UNLOCK || id == SFX_VIGIL || id == SFX_BELL || id == SFX_HEAL || id == SFX_MAGIC || id == SFX_SKIN || id == SFX_BOSSDIE; }  // these stay exactly in tune
