// sport.h - DIALBALL: the rules, the league, the ball, and every person on the field.
//
// The field ("the dial") is a circle 62 m across the radius with a low wall (the rim) split into twelve hours.
// The striker stands at the pin in the middle. Twelve o'clock is straight behind the striker, six o'clock is straight
// past the hurler. A hurl must skip exactly once on the slate (a stone strip in front of the pin) before it reaches the
// frame, a glowing hoop behind the striker. Every touch of the paddle is in play: there are no fouls, the whole circle
// is fair. Swing early and the ball sweeps round to the pull side, swing late and it goes round the push side; the
// further round the dial it crosses the rim on the fly, the more it is worth. Six o'clock is worth 2, midnight 6.
// After contact the striker may run out to one of four lamps and back to the pin for a tally, as many times as they
// dare; if the latch is holding the ball at the pin while the striker is between safe circles, the striker is out.
#pragma once
#include "base.h"

// ---- field geometry, metres. Pin at the origin, the hurler's toe toward +z (six o'clock), +x is nine o'clock.
static const float RIM_R = 62, RIM_H = 1.4f, PIN_R = 1.5f, TOE_Z = 16, LAMP_D = 15, LAMP_R = 1.3f;
static const float SLATE_Z0 = 3.5f, SLATE_Z1 = 9.5f, SLATE_HW = 0.8f;
static const float FRAME_Z = -1.6f, FRAME_HW = 0.45f, FRAME_Y0 = 0.35f, FRAME_Y1 = 1.35f, LATCH_Z = -3.4f;
static const float BALL_R = 0.045f, GRAV = 9.81f, DRAG = 0.0060f, WINDUP = 1.05f, SIM_DT = 1.0f / 120;
static const vec3 DUEL_CAM = { 0, 3.0f, -8.5f };
static const int CURFEW = 12;   // tallies in one turn that send a side back to the field
static const int DIAL_VALUE[13] = { 0, 5, 5, 4, 3, 2, 2, 2, 3, 4, 5, 5, 6 };   // by hour
static const char* HOUR_WORD[13] = { "", "ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE", "TEN", "ELEVEN", "MIDNIGHT" };
static inline vec3 hourDir(float h) { float a = (h - 6) * (PI / 6); return V(sinf(a), 0, cosf(a)); }
static inline int hourOf(vec3 p) { float a = atan2f(p.x, p.z); int h = (int)floorf(6 + a / (PI / 6) + .5f); h = ((h % 12) + 12) % 12; return h == 0 ? 12 : h; }
static inline vec3 lampPos(int i) { static const float H[4] = { 1.5f, 4.5f, 7.5f, 10.5f }; return hourDir(H[i]) * LAMP_D; }
static inline float standY(float r) { return r < 66 ? 0.0f : 2 + (r - 66) * .727f; }

// ---- people
enum Rating { R_STRIKE, R_POWER, R_EYE, R_SPEED, R_ARM, R_GLOVE, R_VELO, R_CONTROL, R_MOVE, R_STAMINA, R_COUNT };
static const char* RATING_NAME[R_COUNT] = { "STRIKE", "POWER", "EYE", "SPEED", "ARM", "GLOVE", "VELOCITY", "CONTROL", "MOVEMENT", "STAMINA" };
enum Pos { POS_HURLER, POS_LATCH, POS_WARDEN };
static const char* POS_NAME[3] = { "HURLER", "LATCH", "WARDEN" };
enum HurlType { H_FLAT, H_KICKER, H_CURL, H_SINK, H_FLOAT, H_COUNT };
static const char* HURL_NAME[H_COUNT] = { "FLAT", "KICKER", "CURL", "SINK", "FLOATER" };
static const char* HURL_TIP[H_COUNT] = { "FAST, SKIPS LATE, STAYS TRUE", "SKIPS EARLY, KICKS UP AND SLOWS", "BREAKS SIDEWAYS OFF THE SKIP", "SKIDS LOW AND KEEPS ITS PACE", "SLOW CHANGE OF PACE" };
struct HurlSpec { float speed, skipZ, keep, breakA, dy; };
static const HurlSpec HS[H_COUNT] = { { 36, 4.6f, .90f, 0, 0 }, { 30, 7.6f, .64f, 0, .12f }, { 31, 6.2f, .84f, 10, 0 }, { 34, 5.3f, .95f, 0, -.14f }, { 17, 8.6f, .74f, 0, .05f } };

struct Player {
    char first[12], last[14]; u8 num, pos, hand, skin; u8 r[R_COUNT]; u8 nh, hurl[4], grade[4]; float height;
    float rf(int i) const { return r[i] / 99.0f; }
    int overall() const { int s = 0; if (pos == POS_HURLER) s = (r[R_VELO] * 3 + r[R_CONTROL] * 3 + r[R_MOVE] * 2 + r[R_STAMINA] + r[R_GLOVE]) / 10; else s = (r[R_STRIKE] * 3 + r[R_POWER] * 2 + r[R_EYE] * 2 + r[R_SPEED] + r[R_GLOVE] + r[R_ARM]) / 10; return s; }
};
struct Team { char city[16], name[16], abbr[4]; float c1[3], c2[3]; Player p[7]; u8 order[7]; };
static const int NTEAM = 8;

static const char* FIRSTN[] = { "ODELL", "MARCO", "JUNE", "TEO", "RAFI", "BECK", "SOLLY", "IVAN", "DESH", "KAI", "NILS", "OREN", "PIM", "QUINN", "RUSS", "SAUL", "TAJ", "VIC", "WES", "YURI", "ZANE", "ABE", "CAL", "DOV", "ELI", "FINN", "GUS", "HAL", "IKE", "JUDD", "KOFI", "LARS", "MOSE", "NOE", "OTTO", "AMOS", "BRAM", "CY", "DUKE", "EMRE", "FLINT", "GIL", "HUGO", "IRA", "JEM", "KIP", "LEN", "MILO", "NED", "OSSIE", "PAZ", "REG", "SEB", "TOBY", "UMA", "VERN", "WYATT", "XAVI", "YAN", "ZED" };
static const char* LASTN[] = { "VANCE", "OKAFOR", "MERRIT", "DALLOW", "KESSLER", "AMBROSE", "TILLY", "HARLOW", "QUILL", "BRANDT", "SOTO", "MAKI", "PELLOW", "RUSKIN", "ABARA", "COLDWELL", "DRAYTON", "ESPARZA", "FAIRLY", "GRUMMET", "HOLLIS", "IBANEZ", "JARVIS", "KRANTZ", "LOWRY", "MBEKI", "NORCROSS", "OYELARAN", "PRAGER", "QUARRY", "ROOKER", "SALTER", "TREMBLAY", "UDALL", "VOSS", "WHITLOCK", "YARDLEY", "ZAMORA", "BELLWEATHER", "CRANE", "DUBOIS", "ELLERY", "FROST", "GALLO", "HADDOCK", "INGRAM", "JOVANOVIC", "KAPOOR", "LINDQVIST", "MORROW", "NAKATA", "ODUYA", "PIKE", "ROWE", "STAVROS", "THORNE", "UPTON", "VALE", "WEBB", "YOUNGER" };
struct TeamDef { const char* city; const char* name; const char* abbr; float c1[3], c2[3]; };
static const TeamDef TEAMDEF[NTEAM] = {
    { "HARBOR", "KESTRELS", "KES", { .05f, .55f, .55f }, { 1.0f, .52f, .12f } },
    { "IRONVALE", "ANVILS", "ANV", { .32f, .33f, .36f }, { .85f, .12f, .10f } },
    { "SALTMARSH", "HERONS", "HER", { .92f, .92f, .90f }, { .08f, .14f, .38f } },
    { "COPPER BASIN", "COMETS", "COM", { .72f, .36f, .16f }, { .06f, .06f, .07f } },
    { "NORTHGATE", "LANTERNS", "LAN", { 1.0f, .80f, .10f }, { .34f, .12f, .48f } },
    { "REDWATER", "FOXES", "FOX", { .78f, .10f, .08f }, { .96f, .90f, .74f } },
    { "GLASS CITY", "OWLS", "OWL", { .40f, .70f, .95f }, { .95f, .74f, .18f } },
    { "CINDER POINT", "BULLS", "BUL", { .08f, .08f, .09f }, { .55f, .95f, .12f } },
};
static void makePlayer(Player& p, u32& s, int pos, int quality) {
    memset(&p, 0, sizeof p); snprintf(p.first, sizeof p.first, "%s", FIRSTN[rndi(s, (int)(sizeof FIRSTN / sizeof *FIRSTN))]); snprintf(p.last, sizeof p.last, "%s", LASTN[rndi(s, (int)(sizeof LASTN / sizeof *LASTN))]);
    p.pos = (u8)pos; p.hand = rnd01(s) < .28f ? 1 : 0; p.skin = (u8)rndi(s, 6); p.num = (u8)(1 + rndi(s, 98)); p.height = .94f + rnd01(s) * .12f;
    for (int i = 0; i < R_COUNT; i++) p.r[i] = (u8)clampf(quality + (rnd01(s) - .5f) * 34, 30, 96);
    if (pos == POS_HURLER) { p.r[R_STRIKE] = (u8)(p.r[R_STRIKE] * 2 / 3); p.r[R_POWER] = (u8)(p.r[R_POWER] * 2 / 3); p.nh = 4; int k = 0; p.hurl[k++] = H_FLAT; int extra[4] = { H_KICKER, H_CURL, H_SINK, H_FLOAT }; int drop = rndi(s, 4);
        for (int i = 0; i < 4; i++) if (i != drop) p.hurl[k++] = (u8)extra[i]; for (int i = 0; i < 4; i++) p.grade[i] = (u8)clampf(quality + (rnd01(s) - .5f) * 40, 35, 99); }
    else { p.r[R_VELO] = p.r[R_CONTROL] = p.r[R_MOVE] = (u8)(p.r[R_VELO] / 2); if (pos == POS_LATCH) p.r[R_GLOVE] = (u8)tmin(99, p.r[R_GLOVE] + 10); }
}
static void makeLeague(Team* T, u32 seed) {
    u32 s = seed;
    for (int t = 0; t < NTEAM; t++) { Team& m = T[t]; memset(&m, 0, sizeof m); const TeamDef& d = TEAMDEF[t]; snprintf(m.city, 16, "%s", d.city); snprintf(m.name, 16, "%s", d.name); snprintf(m.abbr, 4, "%s", d.abbr); memcpy(m.c1, d.c1, 12); memcpy(m.c2, d.c2, 12);
        int q = 52 + rndi(s, 22); for (int i = 0; i < 7; i++) { makePlayer(m.p[i], s, i == 0 ? POS_HURLER : i == 1 ? POS_LATCH : POS_WARDEN, q); for (int j = 0; j < i; j++) if (m.p[j].num == m.p[i].num) m.p[i].num = (u8)(m.p[i].num % 98 + 1); }
        u8 ord[7] = { 2, 3, 4, 5, 6, 1, 0 }; memcpy(m.order, ord, 7); }
}

// ---- the ball: hurl paths (analytic, two parabolas joined at the skip) and free flight (integrated)
struct HurlPath {
    vec3 P0, S, v0, v2, T; float t1, ax, tc, tf, tEnd, kmh; int type; bool legal, inFrame;
    vec3 at(float t) const { if (t < t1) return P0 + v0 * t + V(0, -.5f * GRAV * t * t, 0); float u = t - t1; vec3 p = S + v2 * u + V(.5f * ax * u * u, -.5f * GRAV * u * u, 0); if (p.y < BALL_R) p.y = BALL_R; return p; }
    void finish() { P0 = S - v0 * t1 - V(0, -.5f * GRAV * t1 * t1, 0); tc = t1 + (0 - S.z) / v2.z; tf = t1 + (FRAME_Z - S.z) / v2.z; tEnd = t1 + (LATCH_Z - S.z) / v2.z; vec3 f = at(tf); T = f;
        inFrame = fabsf(f.x) <= FRAME_HW && f.y >= FRAME_Y0 && f.y <= FRAME_Y1; }
};
struct HurlCmd { int type; float tx, ty, power, acc; };
static HurlPath makeHurl(const Player& h, const HurlCmd& c, u32& s, float speedScale, float fatigue) {
    const HurlSpec& sp = HS[c.type]; int gi = 0; for (int i = 0; i < h.nh; i++) if (h.hurl[i] == c.type) gi = i; float grade = h.nh ? h.grade[gi] / 99.0f : .5f;
    float control = h.rf(R_CONTROL) * (.6f + .4f * grade) * (1 - fatigue * .5f), velo = .80f + .20f * h.rf(R_VELO) * (1 - fatigue * .3f);
    float speed = sp.speed * velo * (.86f + .14f * clampf(c.power, 0, 1)) * speedScale;
    float wild = (.02f + .26f * fabsf(c.acc) * (1.3f - control) + (c.power > .92f ? .06f : 0)) * (1.1f - .2f * grade);
    float a = rnd01(s) * 2 * PI, rr = wild * sqrtf(rnd01(s));
    vec3 T = V(c.tx + cosf(a) * rr, c.ty + sp.dy + sinf(a) * rr * .8f, FRAME_Z);
    float skipZ = sp.skipZ + (rnd01(s) - .5f) * .5f + c.acc * 2.3f * (1.3f - control);
    int hs = h.hand ? -1 : 1; vec3 P0 = V(.45f * hs, 2.0f, TOE_Z - 1.0f);
    float brk = sp.breakA * (.5f + .7f * h.rf(R_MOVE) * (.6f + .4f * grade)) * (float)(-hs);
    HurlPath p; memset(&p, 0, sizeof p); p.type = c.type;
    float frac = (P0.z - skipZ) / (P0.z - FRAME_Z); float h2 = speed * sp.keep; float tf = (skipZ - FRAME_Z) / h2;
    vec3 S = V(lerpf(P0.x, T.x, frac) - .5f * brk * tf * tf * .8f, BALL_R, skipZ);
    float d1 = sqrtf((S.x - P0.x) * (S.x - P0.x) + (S.z - P0.z) * (S.z - P0.z)); float t1 = d1 / speed;
    p.v0 = V((S.x - P0.x) / t1, (S.y - P0.y + .5f * GRAV * t1 * t1) / t1, (S.z - P0.z) / t1);
    p.v2 = V((T.x - S.x - .5f * brk * tf * tf) / tf, (T.y - S.y + .5f * GRAV * tf * tf) / tf, (FRAME_Z - S.z) / tf);
    p.S = S; p.t1 = t1; p.ax = brk; p.kmh = speed * 3.6f; p.legal = skipZ >= SLATE_Z0 && skipZ <= SLATE_Z1 && fabsf(S.x) <= SLATE_HW; p.finish(); return p;
}
struct Free { vec3 p, v; int bounces; bool roll, over, stop, overFly; };
// returns 0 nothing, 1 bounce, 2 wall, 3 over the rim, 4 landed in the stands
static int freeStep(Free& b, float dt) {
    if (b.stop) return 0; int ret = 0;
    if (!b.roll) { float s = len(b.v); b.v += V(0, -GRAV * dt, 0) - b.v * (DRAG * s * dt); b.p += b.v * dt;
        float fl = b.over ? standY(sqrtf(b.p.x * b.p.x + b.p.z * b.p.z)) : 0;
        if (b.p.y < BALL_R + fl) { if (b.over) { b.stop = true; return 4; } b.p.y = BALL_R; if (b.v.y < 0) { float vy = -b.v.y * .42f; b.v.x *= .76f; b.v.z *= .76f; b.v.y = vy; b.bounces++; ret = 1; if (vy < 1.1f) { b.roll = true; b.v.y = 0; } } } }
    else { float s = sqrtf(b.v.x * b.v.x + b.v.z * b.v.z); float ns = tmax(0.0f, s - (2.6f + s * .35f) * dt); if (s > 1e-4f) { b.v.x *= ns / s; b.v.z *= ns / s; } b.p += b.v * dt; b.p.y = BALL_R; if (ns < .04f) { b.v = V(0, 0, 0); } }
    float r = sqrtf(b.p.x * b.p.x + b.p.z * b.p.z);
    if (!b.over && r > RIM_R - BALL_R) {
        if (b.p.y > RIM_H) { b.over = true; b.overFly = b.bounces == 0; b.roll = false; return 3; }
        vec3 n = V(-b.p.x / r, 0, -b.p.z / r); float vn = dot(b.v, n); if (vn < 0) b.v -= n * (vn * 1.45f); b.p.x = -n.x * (RIM_R - BALL_R - .01f); b.p.z = -n.z * (RIM_R - BALL_R - .01f); ret = 2; }
    if (b.over && r > 112) { b.stop = true; return 4; }
    return ret;
}

// ---- match
enum Ctrl { C_BOT, C_HUMAN, C_REMOTE };
enum Phase { PH_INTRO, PH_PREHURL, PH_HURL, PH_PLAY, PH_DEAD, PH_SWITCH, PH_OVER };
enum Anim { A_IDLE, A_READY, A_RUN, A_HURL, A_STANCE, A_SWING, A_CROUCH, A_THROW, A_CATCH, A_DIVE, A_CHEER, A_SAD, A_WALK, A_HOLD };
enum BallSt { B_NONE, B_HAND, B_HURL, B_FREE, B_HELD, B_THROWN, B_OVER, B_GONE };
enum RunSt { RU_PIN, RU_OUT, RU_LAMP, RU_HOME, RU_DONE };
enum Ev { E_NONE, E_HURLSTART, E_RELEASE, E_SKIP, E_POP, E_LOCK, E_DEAD, E_WHIFF, E_CONTACT, E_BOUNCE, E_WALL, E_CATCH, E_DROP, E_THROW, E_LATCHCATCH, E_TALLY,
    E_DIAL, E_BOUNDER, E_SNARED, E_LATCHED, E_GIFT, E_SIDEOUT, E_STRIKER, E_GAMEOVER, E_LAMP, E_RUNGO, E_SAFEHOLD, E_LANDSTANDS, E_FRAMEHIT, E_SWING, E_INTRO, E_STILL };
struct MEv { u8 type, a, b, c; float f, g; vec3 p; };
struct Swing { bool has; int kind; float tp, rx, ry; };
static const float TSW[3] = { .17f, .20f, .15f }, RET_R[3] = { .15f, .105f, .21f }, POWV[3] = { 38.5f, 46, 27 };
static const char* SWING_NAME[3] = { "NORMAL", "POWER", "TAP" };
struct Line { u16 stands, contacts, tallies, dials, gifts, outs, hurls, locks, outsGot, allowed, snares; };

struct Actor { vec3 p; float yaw; int anim; float at; int side, slot; float spd; vec3 goal; bool moving; float plan; float swingT; int pose2; };
struct Match {
    // setup
    Team* tm[2]; int ctrl[2]; int turns; int diff; float botSkill[2]; u32 rng; bool headless;
    int focusSide, focusSlot;
    // state
    int phase; float phaseT; int turn, half, outs, deads, locks; int score[2]; int perTurn[2][16]; int batter[2]; int hurlCount[2];
    Line st[2][7];
    Actor act[16]; int nAct;   // 0..6 defense (by slot), 7 striker, 8 caller, 9..14 the striking side's bench
    // ball
    int bst; vec3 bp, bv; HurlPath hp; float ht; Free fb; int holder; vec3 throwFrom, throwTo; float throwT, throwDur; bool skipped, passed;
    // duel
    bool hurlReady; HurlCmd hcmd; Swing sw; bool swingDone; float waitT; float lastErr; int lastKind; bool lastContact; float botThink; Swing botSw; bool botSwPlanned;
    // play
    int chaser, backer; float chaseT; vec3 chaseP; bool chaseFly; float gatherT; float playT; int runSt, lamp; vec3 rp; float runTurnT; bool runQueue, touched; int tallyThis; int lastRes; int resHour, resVal;
    bool dropFlag; int catchTries; float botRunT; bool standOver;
    std::vector<MEv> ev; bool walkoff; int winner;
    // prediction for fielding
    std::vector<vec3> pred; std::vector<u8> predFly; float predAt;

    int off() const { return half; } int def() const { return half ^ 1; }
    const Player& P(int side, int slot) const { return tm[side]->p[slot]; }
    int strikerSlot() const { return tm[off()]->order[batter[off()] % 7]; }
    const Player& striker() const { return P(off(), strikerSlot()); }
    const Player& hurler() const { return P(def(), 0); }
    float rnd1() { return rnd01(rng); }
    float gauss() { float a = rnd1() + rnd1() + rnd1() + rnd1() - 2; return a * 1.2247f; }
    void emit(int t, int a = 0, int b = 0, int c = 0, float f = 0, float g = 0, vec3 p = V(0, 0, 0)) { MEv e; e.type = (u8)t; e.a = (u8)a; e.b = (u8)b; e.c = (u8)c; e.f = f; e.g = g; e.p = p; if (!headless || t == E_GAMEOVER) ev.push_back(e); }
    float fatigue() const { float stam = hurler().rf(R_STAMINA); float lim = 45 + 60 * stam; return clampf((hurlCount[def()] - lim) / 60.0f, 0, .8f); }
    float speedScale() const { if (ctrl[off()] == C_BOT) return 1; static const float k[4] = { .76f, .87f, .95f, 1.02f }; return k[diff & 3]; }
    float window(const Player& s) const { float base = .085f; if (ctrl[off()] != C_BOT) { static const float k[4] = { .115f, .088f, .067f, .051f }; base = k[diff & 3]; } return base * (.78f + .44f * s.rf(R_EYE)); }

    void start(Team* away, Team* home, int c0, int c1, int nTurns, int difficulty, u32 seed, bool hl) {
        tm[0] = away; tm[1] = home; ctrl[0] = c0; ctrl[1] = c1; turns = nTurns; diff = difficulty; rng = seed | 1; headless = hl; focusSide = focusSlot = -1;
        static const float bs[4] = { .3f, 1.2f, 2.0f, 2.8f }; botSkill[0] = botSkill[1] = 1.5f; for (int s = 0; s < 2; s++) if (ctrl[s ^ 1] == C_HUMAN) botSkill[s] = bs[diff & 3];
        turn = 1; half = 0; outs = deads = locks = 0; score[0] = score[1] = 0; memset(perTurn, 0, sizeof perTurn); batter[0] = batter[1] = 0; hurlCount[0] = hurlCount[1] = 0; memset(st, 0, sizeof st);
        walkoff = false; winner = -1; ev.clear(); bst = B_NONE; lastRes = 0; standOver = false; hurlReady = false; sw.has = false; swingDone = false; botSwPlanned = false; chaser = backer = -1; tallyThis = 0; resHour = 6; resVal = 0; lastErr = 0; lastKind = 0; lastContact = false;
        lamp = 0; touched = runQueue = false; runTurnT = 0; ht = 0; bp = bv = V(0, 1, 16); memset(&fb, 0, sizeof fb); memset(&hp, 0, sizeof hp); placeAll(); phase = PH_INTRO; phaseT = hl ? 99.0f : 0.0f; emit(E_INTRO);
    }
    vec3 homeSpot(int slot) const {
        if (slot == 0) return V(0, 0, TOE_Z); if (slot == 1) return V(0, 0, LATCH_Z - .3f);
        static const float H[5] = { 12, 3, 5, 7, 9 }, R[5] = { 34, 33, 40, 40, 33 }; return hourDir(H[slot - 2]) * R[slot - 2];
    }
    void placeAll() {
        nAct = 15; for (int i = 0; i < 16; i++) { memset(&act[i], 0, sizeof(Actor)); }
        for (int s = 0; s < 7; s++) { Actor& a = act[s]; a.side = def(); a.slot = s; a.p = homeSpot(s); a.goal = a.p; a.yaw = atan2f(-a.p.x, a.p.z); a.anim = s == 1 ? A_CROUCH : A_READY; if (s == 0) a.anim = A_IDLE; a.spd = 6.4f + 2.6f * P(a.side, s).rf(R_SPEED); }
        act[0].yaw = 0;   // the hurler faces the pin (-z)
        act[1].yaw = PI;  // the latch faces the hurler (+z)
        Actor& k = act[7]; k.side = off(); k.slot = strikerSlot(); int hs = striker().hand ? -1 : 1; k.p = V(.75f * hs, 0, .15f); k.yaw = hs > 0 ? -PI * .5f : PI * .5f; k.anim = A_STANCE; k.spd = 6.6f + 2.6f * striker().rf(R_SPEED); k.goal = k.p;
        Actor& c = act[8]; c.side = 2; c.p = V(-2.8f, 0, -2.2f); c.goal = c.p; c.yaw = PI * .62f; c.anim = A_IDLE;
        int b = 0; for (int i = 0; i < 7; i++) { int sl = tm[off()]->order[i]; if (sl == strikerSlot()) continue; Actor& w = act[9 + b]; w.side = off(); w.slot = sl; vec3 d = hourDir(12.0f + (b - 2.5f) * .22f); w.p = d * 57.0f; w.yaw = atan2f(-w.p.x, w.p.z) + PI; w.yaw = atan2f(-d.x, d.z); w.anim = A_IDLE; w.at = b * .7f; b++; }
        runSt = RU_PIN; rp = k.p; bst = B_HAND; holder = 0;
    }
    // ---------------------------------------------------------------- commands (from the local player, a bot or the network)
    void hurlCommand(const HurlCmd& c) { if (phase != PH_PREHURL || hurlReady) return; hcmd = c; hcmd.type = (int)clampf((float)c.type, 0, H_COUNT - 1); hcmd.tx = clampf(c.tx, -1.2f, 1.2f); hcmd.ty = clampf(c.ty, 0, 2.2f); hcmd.power = clampf(c.power, 0, 1); hcmd.acc = clampf(c.acc, -1, 1); hurlReady = true; }
    void swingCommand(const Swing& s) { if (phase != PH_HURL || swingDone || sw.has) return; sw = s; sw.kind = (int)clampf((float)s.kind, 0, 2); if (!s.has) { swingDone = true; } }
    void runCommand(int c) {   // 1 go / round the lamp, 2 turn back
        if (phase != PH_PLAY) return;
        if (c == 1) { if (runSt == RU_PIN) { pickLamp(); runSt = RU_OUT; runQueue = false; emit(E_RUNGO, off(), strikerSlot()); } else if (runSt == RU_OUT) runQueue = true; else if (runSt == RU_LAMP) { runSt = RU_HOME; emit(E_RUNGO, off(), strikerSlot(), 1); } }
        if (c == 2) { if (runSt == RU_OUT) { runSt = RU_HOME; touched = false; runQueue = false; } }
    }
    // every lamp is the same run; take one off to the side of the ball so the camera can see the race
    void pickLamp() { vec3 b = chaser >= 0 ? chaseP : bp; b.y = 0; b = norm(b); float best = 1e9f; lamp = 0; for (int i = 0; i < 4; i++) { float c = dot(norm(lampPos(i)), b), d = fabsf(c) - .3f * c; if (d < best) { best = d; lamp = i; } } touched = false; }

    // ---------------------------------------------------------------- simulation
    void step(float dt) {
        phaseT += dt;
        for (int i = 0; i < nAct; i++) act[i].at += dt;
        switch (phase) {
        case PH_INTRO: if (phaseT > 6.0f) beginStand(true); break;
        case PH_PREHURL: prehurl(dt); break;
        case PH_HURL: hurlPhase(dt); break;
        case PH_PLAY: playPhase(dt); break;
        case PH_DEAD: if (bst == B_OVER && !fb.stop) { freeStep(fb, dt); bp = fb.p; } if (phaseT > (headless ? 0 : lastRes == 3 && resVal > 1 ? 4.6f : 2.8f)) afterDead(); break;
        case PH_SWITCH: if (phaseT > (headless ? 0 : 4.0f)) { placeAll(); beginStand(true); } break;
        case PH_OVER: break;
        }
        moveActors(dt);
    }
    void beginStand(bool fresh) {
        phase = PH_PREHURL; phaseT = 0; hurlReady = false; sw.has = false; swingDone = false; botSwPlanned = false; botThink = 1.1f + rnd1() * 1.1f; bst = B_HAND; holder = 0; standOver = false;
        act[7].anim = A_STANCE; act[7].at = 0; act[0].anim = A_IDLE; act[0].at = 0;
        if (fresh) { deads = locks = 0; if (!headless) botThink += 1.7f; act[7].slot = strikerSlot(); act[7].side = off(); st[off()][strikerSlot()].stands++; emit(E_STRIKER, off(), strikerSlot()); }
    }
    void prehurl(float) {
        if (!hurlReady && ((ctrl[def()] == C_BOT && phaseT > botThink) || (ctrl[def()] == C_REMOTE && phaseT > 45))) botHurl();
        if (hurlReady) { float fat = fatigue(); hp = makeHurl(hurler(), hcmd, rng, speedScale(), fat); hurlCount[def()]++; st[def()][0].hurls++; phase = PH_HURL; phaseT = 0; ht = -WINDUP; skipped = passed = false; sw.has = false; swingDone = false; waitT = 0;
            act[0].anim = A_HURL; act[0].at = 0; emit(E_HURLSTART, hcmd.type, 0, 0, hp.kmh); if (ctrl[off()] == C_BOT) planBotSwing(); }
    }
    void botHurl() {
        const Player& h = hurler(); float s = botSkill[def()]; HurlCmd c; float w[4]; float tot = 0; for (int i = 0; i < h.nh; i++) { w[i] = .3f + h.grade[i] / 99.0f; if (h.hurl[i] == H_FLOAT) w[i] *= .5f; tot += w[i]; }
        float r = rnd1() * tot; int k = 0; for (; k < h.nh - 1; k++) { r -= w[k]; if (r < 0) break; } c.type = h.hurl[k];
        float sx = rnd1() < .5f ? -1.0f : 1.0f; c.tx = sx * (.1f + .3f * rnd1()); c.ty = .55f + .7f * rnd1();
        if (deads >= 3) { c.tx *= .8f; } else if (locks == 2 && rnd1() < .35f) { c.tx = sx * (.55f + .2f * rnd1()); }
        else if (rnd1() < .22f) { c.tx = sx * (.5f + .25f * rnd1()); }
        c.power = .82f + .14f * rnd1(); c.acc = clampf(gauss() * (.72f - .13f * s), -1, 1); hcmd = c; hurlReady = true;
    }
    vec3 projFrame(vec3 p) const { float t = (FRAME_Z - DUEL_CAM.z) / (p.z - DUEL_CAM.z); return DUEL_CAM + (p - DUEL_CAM) * t; }
    void planBotSwing() {
        const Player& k = striker(); float s = botSkill[off()]; float eye = k.rf(R_EYE); vec3 q = projFrame(hp.at(hp.tc));
        float noise = (.16f - .03f * s) * (1.2f - .6f * eye); vec3 g = q + V(gauss() * noise, gauss() * noise, 0);
        bool zone = fabsf(g.x) < FRAME_HW + .04f && g.y > FRAME_Y0 - .04f && g.y < FRAME_Y1 + .04f;
        float chase = clampf(.3f - .06f * s - .12f * eye + (locks == 2 ? .12f : 0) - (deads == 3 ? .1f : 0), .03f, .5f);
        float pz = zone ? (locks == 2 ? .96f : .84f) : chase; botSw.has = rnd1() < pz;
        botSw.kind = deads > locks + 1 && rnd1() < .45f ? 1 : locks == 2 && rnd1() < .4f ? 2 : rnd1() < .12f ? 1 : 0;
        float wnd = window(k); float intent = rnd1() < .45f ? (rnd1() < .5f ? -1.0f : 1.0f) * (.35f + .3f * rnd1()) * wnd : 0;
        float tsd = (.050f - .009f * s) * (1.35f - .7f * k.rf(R_STRIKE));
        if (hp.type == H_KICKER || hp.type == H_FLOAT) tsd *= 1.25f;
        botSw.tp = hp.tc - TSW[botSw.kind] + intent + gauss() * tsd; botSw.rx = g.x + gauss() * .04f; botSw.ry = g.y + gauss() * .04f; botSwPlanned = true;
    }
    void hurlPhase(float dt) {
        ht += dt;
        if (ht < 0) { bst = B_HAND; return; }
        if (bst == B_HAND) { bst = B_HURL; emit(E_RELEASE, hp.type, 0, 0, hp.kmh, 0, hp.P0); }
        bp = hp.at(ht);
        if (!skipped && ht >= hp.t1) { skipped = true; emit(E_SKIP, hp.legal ? 1 : 0, 0, 0, 0, 0, hp.S); }
        if (ctrl[off()] == C_BOT && botSwPlanned && botSw.has && !sw.has && ht >= botSw.tp) { sw = botSw; }
        if (ctrl[off()] == C_BOT && botSwPlanned && !botSw.has && ht > hp.tc + .2f) swingDone = true;
        if (sw.has && !swingDone && act[7].anim != A_SWING) { act[7].anim = A_SWING; act[7].at = tmax(0.0f, ht - sw.tp); act[7].pose2 = sw.kind; emit(E_SWING, sw.kind); }
        // bat reaches the hitting plane
        if (sw.has && !swingDone && ht >= sw.tp + TSW[sw.kind]) { swingDone = true; if (resolveSwing()) return; }
        if (!passed && ht >= hp.tEnd) { passed = true; emit(E_POP, 0, 0, 0, 0, 0, hp.at(hp.tEnd)); }
        if (passed) {
            bp = hp.at(hp.tEnd); bst = B_HELD; holder = 1;
            bool known = swingDone || sw.has || (ctrl[off()] == C_HUMAN && ht > hp.tc + .35f) || (ctrl[off()] == C_BOT && ht > hp.tc + .3f);
            if (ctrl[off()] == C_REMOTE) { waitT += dt; if (waitT > 3.0f) known = true; }
            if (sw.has && !swingDone) known = false;
            if (known) finishHurl(sw.has);
        }
    }
    bool resolveSwing() {
        const Player& k = striker(); int kind = sw.kind; float wnd = window(k); float err = sw.tp + TSW[kind] - hp.tc; lastErr = err; lastKind = kind;
        vec3 q = projFrame(hp.at(hp.tc)); float R = RET_R[kind] * (.8f + .4f * k.rf(R_STRIKE)); float dx = q.x - sw.rx, dy = q.y - sw.ry; float d = sqrtf(dx * dx + dy * dy) / R;
        if (fabsf(err) > wnd || d > 1 || hp.tc + err * .35f > hp.tEnd - .02f) { lastContact = false; return false; }
        float qual = 1 - d * d * .6f, tq = 1 - .35f * (err / wnd) * (err / wnd);
        float exitV = POWV[kind] * (.70f + .30f * k.rf(R_POWER)) * qual * tq * (.92f + .12f * rnd1());
        float la = (8 + 52 * clampf(dy / R, -1, 1) + gauss() * 4) * (kind == 2 ? .7f : 1.0f); la = clampf(la, -28, 72) * PI / 180;
        int hs = k.hand ? -1 : 1; float phi = -hs * (err / wnd) * 175 * PI / 180 + gauss() * .07f;
        vec3 v = V(sinf(phi) * cosf(la), sinf(la), cosf(phi) * cosf(la)) * exitV;
        vec3 at = hp.at(hp.tc + err * .35f); lastContact = true;
        fb.p = at; fb.v = v; fb.bounces = 0; fb.roll = fb.over = fb.stop = fb.overFly = false; bst = B_FREE; holder = -1;
        st[off()][strikerSlot()].contacts++; emit(E_CONTACT, off(), strikerSlot(), kind, err / wnd, exitV, at);
        beginPlay(); return true;
    }
    void finishHurl(bool swung) {
        bool lock = swung || (hp.legal && hp.inFrame);
        if (swung) emit(E_WHIFF, 0, 0, 0, lastErr, fabsf(lastErr) <= window(striker()) ? 1.0f : 0.0f); else if (lock) emit(E_LOCK, 0, 0, 0, 0, 0, hp.T); else emit(E_DEAD, hp.legal ? 1 : 0, hp.inFrame ? 1 : 0, 0, 0, 0, hp.T);
        if (lock) { locks++; st[def()][0].locks++; } else deads++;
        if (locks >= 3) { recordOut(0); lastRes = 1; toDead(); return; }
        if (deads >= 4) { addScore(off(), 1); st[off()][strikerSlot()].gifts++; st[off()][strikerSlot()].tallies++; st[def()][0].allowed++; emit(E_GIFT, off(), strikerSlot()); deads = locks = 0; lastRes = 2; toDead(); return; }
        beginStand(false);
    }
    void addScore(int side, int n) { score[side] += n; perTurn[side][tmin(turn - 1, 15)] += n; }
    void recordOut(int how) { outs++; st[off()][strikerSlot()].outs++; st[def()][0].outsGot++; standOver = true; (void)how; }
    void toDead() { phase = PH_DEAD; phaseT = 0; }
    void afterDead() {
        bool fresh = standOver; if (standOver) batter[off()]++; standOver = false;
        // game end checks
        if (half == 1 && turn >= turns && score[1] > score[0]) { endGame(); return; }
        bool curfew = perTurn[off()][tmin(turn - 1, 15)] >= CURFEW;   // nobody has to stand out there all night
        if (outs >= 3 || curfew) { if (outs < 3 && !fresh) batter[off()]++; emit(E_SIDEOUT, off(), outs < 3 ? 1 : 0); outs = 0;
            if (half == 0 && turn >= turns && score[1] > score[0]) { endGame(); return; }
            if (half == 1 && turn >= turns && (score[0] != score[1] || turn >= turns + 3)) { endGame(); return; }
            if (half == 1) turn++; half ^= 1; phase = PH_SWITCH; phaseT = 0; return; }
        placeAll(); beginStand(fresh);
    }
    void endGame() { phase = PH_OVER; phaseT = 0; winner = score[0] > score[1] ? 0 : score[1] > score[0] ? 1 : -1; emit(E_GAMEOVER, winner < 0 ? 2 : winner); }

    // ---------------------------------------------------------------- ball in play
    void predict() {
        pred.clear(); predFly.clear(); Free b = fb; predAt = playT;
        for (int i = 0; i < 1200 && !b.stop; i++) { freeStep(b, SIM_DT); if (i & 1) { pred.push_back(b.over ? V(1e4f, 0, 0) : b.p); predFly.push_back(b.bounces == 0 && !b.roll ? 1 : 0); } if (b.over) break; }
    }
    void planChase() {
        predict(); chaser = -1; backer = -1; float best = 1e9f, second = 1e9f; vec3 bestP = bp; bool fly = false;
        for (int s = 0; s < 7; s++) { if (s == 1) continue; Actor& a = act[s]; const Player& pl = P(def(), s); float react = (playT < .05f ? .22f + .25f * (1 - pl.rf(R_GLOVE)) : .05f); float sp = a.spd; bool found = false; float t = 0; vec3 q = bp; bool qf = false;
            for (size_t k = 0; k < pred.size(); k++) { t = (k + 1) / 60.0f; q = pred[k]; if (q.x > 9e3f) break; if (q.y > 2.7f) continue; if (t < react) continue;
                float d = sqrtf((q.x - a.p.x) * (q.x - a.p.x) + (q.z - a.p.z) * (q.z - a.p.z)) - .9f;
                if (d <= sp * (t - react)) { found = true; qf = predFly[k] != 0; break; } }
            if (!found) { if (!pred.size() || pred.back().x > 9e3f) continue; q = pred.back(); float d = len(V(q.x - a.p.x, 0, q.z - a.p.z)); t = pred.size() / 60.0f + d / sp; qf = false; }
            if (t < best) { second = best; backer = chaser; best = t; chaser = s; bestP = q; fly = qf; } else if (t < second) { second = t; backer = s; } }
        if (chaser < 0) { best = 0; bestP = bp; }
        chaseT = playT + best; chaseP = bestP; chaseFly = fly;
    }
    void beginPlay() { phase = PH_PLAY; phaseT = 0; playT = 0; lastRes = 0; runTurnT = 0; chaser = -1; runSt = RU_PIN; rp = act[7].p; tallyThis = 0; gatherT = -1; dropFlag = false; catchTries = 0; botRunT = .3f; touched = false; runQueue = false; planChase(); }
    void playPhase(float dt) {
        playT += dt; Actor& L = act[1];
        // ball
        if (bst == B_FREE) {
            int r = freeStep(fb, dt); bp = fb.p; bv = fb.v;
            if (r == 1 && !headless && fb.bounces <= 3) emit(E_BOUNCE, 0, 0, 0, len(fb.v), 0, fb.p);
            if (r == 2) { emit(E_WALL, 0, 0, 0, 0, 0, fb.p); planChase(); }
            if (r == 3) { if (fb.overFly) { int h = hourOf(fb.p); int v = DIAL_VALUE[h]; resHour = h; resVal = v; addScore(off(), v); st[off()][strikerSlot()].dials++; st[off()][strikerSlot()].tallies += (u16)v; st[def()][0].allowed += (u16)v; emit(E_DIAL, off(), strikerSlot(), h, (float)v, 0, fb.p); }
                else { resHour = hourOf(fb.p); resVal = 1; addScore(off(), 1); st[off()][strikerSlot()].tallies++; st[def()][0].allowed++; emit(E_BOUNDER, off(), strikerSlot(), resHour, 1, 0, fb.p); }
                bst = B_OVER; lastRes = 3; }
            if (bst == B_FREE && fmodf(playT, .25f) < dt && (playT - predAt) > .2f) planChase();
            // fielders reaching the ball
            if (bst == B_FREE) for (int s = 0; s < 7; s++) { Actor& a = act[s]; float dxz = sqrtf((fb.p.x - a.p.x) * (fb.p.x - a.p.x) + (fb.p.z - a.p.z) * (fb.p.z - a.p.z)); float reach = s == chaser ? 1.05f : .6f;
                if (dxz < reach && fb.p.y < 2.7f && playT > .12f) { bool fly = fb.bounces == 0 && !fb.roll; const Player& pl = P(def(), s); float spdFrac = len(V(a.goal.x - a.p.x, 0, a.goal.z - a.p.z)) > .5f ? 1.0f : 0.0f;
                    float pc = fly ? clampf(.93f + .06f * pl.rf(R_GLOVE) - .25f * spdFrac * (1 - pl.rf(R_GLOVE)) - (fb.p.y > 2.2f ? .15f : 0) - catchTries * .3f, .2f, .995f) : clampf(.965f + .03f * pl.rf(R_GLOVE), 0, .995f);
                    catchTries++;
                    if (rnd1() < pc) { bst = B_HELD; holder = s; gatherT = fly ? .5f : .3f + .15f * (1 - pl.rf(R_GLOVE)); a.anim = fly ? A_CATCH : A_HOLD; a.at = 0;
                        if (fly) { st[def()][s].snares++; recordOut(1); lastRes = 4; emit(E_SNARED, def(), s, 0, 0, 0, fb.p); toDead(); return; } emit(E_CATCH, def(), s, 0, 0, 0, fb.p); }
                    else { fb.v = V(rnd1() - .5f, .5f + rnd1(), rnd1() - .5f) * (2 + 2 * rnd1()) + fb.v * .1f; fb.roll = false; fb.bounces = tmax(fb.bounces, 1); emit(E_DROP, def(), s, 0, 0, 0, fb.p); planChase(); }
                    break; } }
        } else if (bst == B_HELD && holder >= 0 && holder != 1) {
            Actor& a = act[holder]; bp = a.p + V(0, 1.2f, 0); gatherT -= dt;
            if (gatherT <= 0) { float arm = 24 + 13 * P(def(), holder).rf(R_ARM); throwFrom = a.p + V(0, 1.8f, 0); throwTo = V(0, 1.0f, -.7f); float d = len(throwTo - throwFrom); throwDur = d / arm + .05f; throwT = 0; bst = B_THROWN; a.anim = A_THROW; a.at = 0; emit(E_THROW, def(), holder, 0, d, 0, throwFrom); }
        } else if (bst == B_THROWN) {
            throwT += dt; float u = clampf(throwT / throwDur, 0, 1); float arc = tmin(4.0f, throwDur * throwDur * GRAV * .125f); bp = mix(throwFrom, throwTo, u) + V(0, arc * 4 * u * (1 - u), 0);
            if (u >= 1 && len(V(L.p.x - throwTo.x, 0, L.p.z - throwTo.z)) < 1.6f) { bst = B_HELD; holder = 1; emit(E_LATCHCATCH, 0, 0, 0, 0, 0, bp); }
            else if (u >= 1) { throwTo = L.p + V(0, 1, 0); throwFrom = bp; throwT = 0; throwDur = .3f; }
        } else if (bst == B_HELD && holder == 1) bp = L.p + V(0, 1.0f, .3f);
        // fielders' plans
        for (int s = 0; s < 7; s++) { Actor& a = act[s]; if (s == 1) { a.goal = V(0, 0, -.7f); continue; }
            if (bst == B_FREE) { if (s == chaser) a.goal = chaseFly ? chaseP : (playT > chaseT - .4f ? fb.p : chaseP); else if (s == backer) a.goal = mix(a.p, chaseP, .9f) + norm(chaseP) * 4.0f; else a.goal = mix(homeSpot(s), chaseP, .15f); }
            else if (bst == B_THROWN || (bst == B_HELD && holder == 1)) a.goal = a.p; else if (bst == B_HELD && s != holder) a.goal = a.p; else if (bst == B_HELD) a.goal = a.p; }
        // the runner
        runner(dt);
        // end of the play
        bool dead = false;
        if (bst == B_OVER) { if (phaseT > .05f) dead = true; }
        if (bst == B_HELD && holder == 1 && len(V(L.p.x, 0, L.p.z + .7f)) < 1.4f) dead = true;
        if (playT > 40) dead = true;
        if (dead) {
            if (bst == B_HELD && (runSt == RU_OUT || runSt == RU_HOME) && len(V(rp.x, 0, rp.z)) > PIN_R && len(rp - lampPos(lamp)) > LAMP_R) { recordOut(2); lastRes = 5; emit(E_LATCHED, off(), strikerSlot(), 0, 0, 0, rp); }
            else if (lastRes == 3 || tallyThis > 0) { deads = locks = 0; if (lastRes != 3) lastRes = 6; }
            else { lastRes = 7; locks++; st[def()][0].locks++; if (runSt == RU_LAMP) emit(E_SAFEHOLD, off(), strikerSlot()); emit(E_STILL, locks); if (locks >= 3) { recordOut(0); lastRes = 1; } }
            toDead();
        }
    }
    void runner(float dt) {
        Actor& k = act[7]; const Player& pl = striker(); float spd = 6.6f + 2.6f * pl.rf(R_SPEED);
        if (ctrl[off()] == C_BOT) botRun(dt);
        if (runSt == RU_OUT) { vec3 L = lampPos(lamp); vec3 d = L - rp; d.y = 0; float l = len(d); if (l < .5f) { touched = true; emit(E_LAMP, lamp); if (runQueue) { runSt = RU_HOME; runTurnT = .3f; } else runSt = RU_LAMP; } else rp += d * (tmin(l, spd * dt) / l); }
        else if (runSt == RU_HOME) { if (runTurnT > 0) { runTurnT -= dt; } else { vec3 d = V(0, 0, 0) - rp; d.y = 0; float l = len(d); if (l < .6f) { if (touched) { tallyThis++; addScore(off(), 1); st[off()][strikerSlot()].tallies++; st[def()][0].allowed++; emit(E_TALLY, off(), strikerSlot(), tallyThis, 0, 0, rp); } runSt = RU_PIN; touched = false; } else rp += d * (tmin(l, spd * dt) / l); } }
        k.goal = rp; k.p = rp;
        if (runSt == RU_OUT || (runSt == RU_HOME && runTurnT <= 0)) { k.anim = A_RUN; vec3 d = (runSt == RU_OUT ? lampPos(lamp) : V(0, 0, 0)) - rp; k.yaw = atan2f(d.x, -d.z); k.moving = true; }
        else { k.anim = A_IDLE; k.moving = false; }
    }
    float defenseETA() {   // how long until the latch has the ball at the pin, as a smart runner would guess it
        float t = 0; vec3 from = bp;
        if (bst == B_FREE) { if (chaseFly) return 99; t = tmax(0.0f, chaseT - playT) + .35f; from = chaseP; }
        else if (bst == B_HELD && holder != 1) { t = tmax(0.0f, gatherT); from = bp; } else if (bst == B_THROWN) return (1 - throwT / throwDur) * throwDur; else return 0;
        float arm = 24 + 13 * (chaser >= 0 ? P(def(), chaser).rf(R_ARM) : .5f); return t + len(from - V(0, 1, 0)) / arm + .1f;
    }
    void botRun(float dt) {
        botRunT -= dt; if (botRunT > 0) return; botRunT = .2f; float s = botSkill[off()]; float spd = 6.6f + 2.6f * striker().rf(R_SPEED); float eta = defenseETA() * (1 + (rnd1() - .5f) * (.35f - .08f * s)); float margin = .35f - .05f * s;
        if (runSt == RU_PIN && bst != B_OVER) { float trip = 2 * LAMP_D / spd + .4f; if (trip + margin < eta) { pickLamp(); runSt = RU_OUT; runQueue = true; emit(E_RUNGO, off(), strikerSlot()); } }
        else if (runSt == RU_OUT) { float home = (len(lampPos(lamp) - rp) + LAMP_D) / spd + .3f; runQueue = home + margin < eta; float back = len(rp) / spd; if (!runQueue && back + .2f < eta && len(lampPos(lamp) - rp) > len(rp) * 1.6f) { runSt = RU_HOME; touched = false; } }
        else if (runSt == RU_LAMP) { float home = LAMP_D / spd + .1f; if (home + margin < eta) { runSt = RU_HOME; emit(E_RUNGO, off(), strikerSlot(), 1); } }
    }
    void moveActors(float dt) {
        for (int i = 0; i < 9; i++) { Actor& a = act[i]; if (i == 7) continue; if (phase != PH_PLAY) { a.moving = false; continue; }
            vec3 d = a.goal - a.p; d.y = 0; float l = len(d); float sp = a.spd * (i == 1 ? .8f : 1);
            if (l > .15f) { float m = tmin(l, sp * dt); a.p += d * (m / l); a.yaw = atan2f(d.x, -d.z); a.moving = true; if (a.anim != A_THROW || a.at > .45f) { a.anim = A_RUN; } }
            else { a.moving = false; if (a.anim == A_RUN) a.anim = (i == 1 ? A_CROUCH : A_READY); if (bst != B_HELD || holder != i) { vec3 t = bp - a.p; if (i != 1 || bst != B_HELD) a.yaw = atan2f(t.x, -t.z); } } }
        if (phase == PH_PLAY && bst == B_HELD && holder == 1) act[1].anim = A_HOLD;
    }
    bool focusMoment() const { if (focusSide < 0) return true; if (phase == PH_OVER) return true; if (off() == focusSide && strikerSlot() == focusSlot && (phase == PH_PREHURL || phase == PH_HURL || phase == PH_PLAY || phase == PH_DEAD)) return true;
        if (def() == focusSide && focusSlot == 0 && (phase == PH_PREHURL || phase == PH_HURL || phase == PH_PLAY || phase == PH_DEAD)) return true; return false; }
    int mvp(int side) const { int best = 0, bs = -999; for (int s = 0; s < 7; s++) { const Line& l = st[side][s]; int v = l.tallies * 3 + l.dials * 4 + l.contacts + l.outsGot * 2 + l.snares * 3 - l.outs; if (v > bs) { bs = v; best = s; } } return best; }
};
