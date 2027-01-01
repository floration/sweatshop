// moves.h - every move as plain data: frames, hitboxes, hurtboxes, pushes, pose keys. The editor changes exactly this; moves.txt stores it.
#pragma once
#include "pose.h"

enum { SL_NEUTRAL, SL_SIDE, SL_DOWN, SL_NAIR, SL_FAIR, SL_BAIR, SL_UAIR, SL_DAIR, SL_RECOVERY, SL_POUND, SLOTS };
static const char* const SLOT_NAME[SLOTS] = { "neutral", "side", "down", "neutral air", "forward air", "back air", "up air", "down air", "recovery", "ground pound" };
static const int BASE_SLOTS = 8, OWNERS = 9, O_BODY = 8;
static const char* const OWNER_NAME[OWNERS] = { "ROGUE", "KNIGHT", "MYSTIC", "BRAWLER", "DAGGERS", "GREATSWORD", "SPEAR", "GAUNTLETS", "BODY" };
static const char* const ELEM_NAME[5] = { "none", "wind", "earth", "vine", "fire" };
static inline int slotsOf(int owner) { return owner < 4 ? BASE_SLOTS : owner == O_BODY ? 4 : SLOTS; }

enum { SH_CIRCLE, SH_BOX, SH_CAPSULE }; static const char* const SHAPE_NAME[3] = { "circle", "box", "capsule" };
struct Hit { int start, end, shape, hits, group; float x, y, w, h, rot, dmg, kb, grow, angle; };   // circle: w radius. box: w, h half sizes. capsule: w half length, h radius
struct Hurt { int start, end; float x, y, w, h; };
struct Push { int f; float vx, vy; }; struct Key { float f; Pose p; };
enum { C_JUMP = 1 << 10, C_DASH = 1 << 11, C_ALL = 0xfff, C_GROUND = 7, C_AIR = 0xf8 };
enum { T_HANDF = 1, T_HANDB = 2, T_FOOTF = 4, T_FOOTB = 8, T_WEAPON = 16 };
struct Move {
    char name[24]; int windup, active, recovery, stun, lag, land, cancel, chain, trail; int nhit, nhurt, npush, nkey; Hit hit[4]; Hurt hurt[4]; Push push[3]; Key key[10];
    int total() const { return windup + active + recovery; }
};
static inline bool airSlot(int s) { return s >= SL_NAIR; }

// what an element does to a base move
enum { E_WINDUP, E_ACTIVE, E_RECOVERY, E_RANGE, E_DAMAGE, E_KNOCK, E_ANGLE, E_PULL, E_HITS, E_SHAPE, EN };
static const char* const EPROP[EN] = { "windup x", "active x", "recovery x", "range x", "damage x", "knockback x", "launch angle", "angle strength", "hits", "hitbox shape" };
struct Elem { float v[EN]; };
static const Elem ELEM_DEF[4] = {
    { { .75f, 1.6f, .85f, 1.05f, .90f, .80f, 78, .7f, 3, SH_CIRCLE } },     // wind: quick, many hits, pops up for combos
    { { 1.45f, 1.1f, 1.30f, 1.20f, 1.50f, 1.35f, 66, .5f, 1, SH_BOX } },    // earth: slow, heavy, launches
    { { 1.10f, 1.0f, 1.05f, 1.60f, .90f, .95f, 32, .6f, 1, SH_CAPSULE } },  // vine: long and thin, pushes away
    { { .90f, 1.4f, .95f, .95f, 1.20f, .95f, 50, .3f, 2, SH_CIRCLE } } };   // fire: close, hot, two hits
struct Tune { int elem, weight, reach, angle; };   // one per base move, chosen on the loadout screen; the last three go from -2 to 2

struct Db { Move mv[OWNERS][SLOTS]; Elem el[4]; };
static Db DB, DEF;

// ---- where the body is at a frame
static Pose poseAt(const Move& m, float f, const Pose& stance) {
    if (!m.nkey) return stance; if (f <= m.key[0].f) return mix(nearTo(stance, m.key[0].p), m.key[0].p, 1 - powf(1 - clampf(f / tmax(.01f, m.key[0].f), 0, 1), 2));
    for (int i = 0; i + 1 < m.nkey; i++) { const Key& a = m.key[i], & b = m.key[i + 1]; if (f <= b.f) { const float u = clampf((f - a.f) / tmax(.01f, b.f - a.f), 0, 1), spin = tmax(fabsf(b.p.v[ROT] - a.p.v[ROT]), fabsf(b.p.v[YAW] - a.p.v[YAW])); return mix(a.p, b.p, spin > 170 ? u : smooth01(u)); } }
    const Key& l = m.key[m.nkey - 1]; return mix(l.p, nearTo(stance, l.p), smooth01((f - l.f) / tmax(1.f, m.total() - l.f)));
}

// ---- element and tuning become a new, plain move
static Move resolve(const Move& b, const Tune& t) {
    Move m = b; Elem e = { { 1, 1, 1, 1, 1, 1, 45, 0, 1, -1 } }; if (t.elem > 0) e = DB.el[t.elem - 1]; const int hits = clampi(iround(e.v[E_HITS]), 1, 8); int most = 1; for (int i = 0; i < b.nhit; i++) most = tmax(most, b.hit[i].hits * hits); most = tmin(most, 8);
    m.windup = tmax(2, iround(b.windup * e.v[E_WINDUP] * (1 + .12f * t.weight))); m.active = tmax(tmax(1, most > 1 ? most * 2 : 1), iround(b.active * e.v[E_ACTIVE])); m.recovery = tmax(2, iround(b.recovery * e.v[E_RECOVERY] * (1 + .10f * t.weight)));
    auto at = [&](float f) { if (f <= b.windup) return f * m.windup / tmax(1, b.windup); f -= b.windup; if (f <= b.active) return m.windup + f * m.active / tmax(1, b.active); return m.windup + m.active + (f - b.active) * m.recovery / tmax(1, b.recovery); };
    m.cancel = iround(at((float)b.cancel)); for (int i = 0; i < m.npush; i++) m.push[i].f = iround(at((float)b.push[i].f)); for (int i = 0; i < m.nkey; i++) m.key[i].f = at(b.key[i].f); for (int i = 0; i < m.nhurt; i++) { m.hurt[i].start = iround(at((float)b.hurt[i].start)); m.hurt[i].end = iround(at((float)b.hurt[i].end)); }
    const float range = e.v[E_RANGE] * (1 + .12f * t.reach), dmg = e.v[E_DAMAGE] * (1 + .10f * t.weight) * (1 - .07f * t.reach), kb = e.v[E_KNOCK] * (1 + .08f * t.weight);
    for (int i = 0; i < m.nhit; i++) {
        Hit& h = m.hit[i]; h.start = iround(at((float)b.hit[i].start)); h.end = tmax(h.start + 1, iround(at((float)b.hit[i].end))); h.hits = tmin(8, h.hits * hits); h.end = tmax(h.end, h.start + h.hits); h.dmg *= dmg; h.kb *= kb; h.grow *= kb;
        const int sh = iround(e.v[E_SHAPE]); const float ox = h.x, oy = h.y - .9f;
        if (sh >= 0 && sh != h.shape) { float big = h.shape == SH_CIRCLE ? h.w : tmax(h.w, h.h), small_ = h.shape == SH_CIRCLE ? h.w : h.h; const float out = atan2f(oy, ox) / RAD; if (sh == SH_CIRCLE) { h.w = (big + small_) * .55f; h.h = h.w; h.rot = 0; } else if (sh == SH_BOX) { h.w = big * 1.1f; h.h = tmax(small_, big * .75f); if (h.shape == SH_CIRCLE) h.rot = 0; } else { if (h.shape == SH_CIRCLE) h.rot = out; h.w = big * 1.3f; h.h = small_ * .6f; } h.shape = sh; }
        h.x = ox * range; h.y = .9f + oy * range; h.w *= range; if (h.shape == SH_BOX) h.h *= range;
        if (h.angle <= 180) { const float to = h.angle > 90 ? 180 - e.v[E_ANGLE] : e.v[E_ANGLE]; h.angle = lerpf(h.angle, to, e.v[E_PULL]); h.angle += h.angle > 90 ? -10.f * t.angle : 10.f * t.angle; }
    }
    return m;
}

static void tidy(Move& m);
// ---- the built-in moves
static Move& mk(int o, int s, const char* name, int wu, int ac, int rc, int stun, int land, const Pose& W, const Pose& A, const Pose& B, int trail, float dmg, int hits, float kb, float grow, float ang, int shape, float x, float y, float w, float h, float rot = 0) {
    Move& m = DB.mv[o][s]; m = Move(); snprintf(m.name, sizeof m.name, "%s", name); m.windup = wu; m.active = ac; m.recovery = rc; m.stun = stun; m.land = land; m.lag = clampi(iround(3 + dmg / hits * .55f), 3, 13); m.cancel = wu + ac; m.trail = trail; m.chain = C_ALL; if (s == SL_RECOVERY || s == SL_POUND) m.chain = 0;
    Hit& i = m.hit[m.nhit++]; i = { wu, wu + ac, shape, hits, 0, x, y, w, h, rot, dmg, kb, grow, ang }; const Pose st = airSlot(s) ? AIRG : GUARD; Pose deep = mix(st, W, 1.1f); auto key = [&](float f, const Pose& p) { m.key[m.nkey].f = f; m.key[m.nkey++].p = p; }; key(wu * .5f, W); key(wu - 1.f, deep); key(wu + .5f, A); key((float)(wu + ac), B); key(wu + ac + rc * .3f, B);
    const Skel k = skeleton(A, BODY[MYSTIC], airSlot(s) ? 0.f : 1.f); const vec3 pt[7] = { k.hip, k.chest, k.neck, k.kn[0], k.kn[1], k.an[0], k.an[1] }; float x0 = 9, x1 = -9, y0 = 9, y1 = -9; for (int j = 0; j < 7; j++) { if (j < 3) { x0 = tmin(x0, pt[j].x - .17f); x1 = tmax(x1, pt[j].x + .17f); } y0 = tmin(y0, pt[j].y - (j < 3 ? .1f : .05f)); y1 = tmax(y1, pt[j].y + .1f); }
    auto r2 = [](float v) { return iround(v * 100) / 100.f; }; const int e = wu + ac + iround(rc * .35f); m.hurt[0] = { wu, e, r2((x0 + x1) / 2), r2((y0 + y1) / 2), r2((x1 - x0) / 2), r2((y1 - y0) / 2) }; m.hurt[1] = { wu, e, r2(k.head.x), r2(k.head.y), .19f, .19f }; m.nhurt = 2; return m;   // a first fit around the strike pose; from here on it is plain data
}
static void push(Move& m, int f, float vx, float vy) { m.push[m.npush++] = { f, vx, vy }; }
static void extra(Move& m, int s, int e, int shape, float x, float y, float w, float h, float rot, int group) { Hit i = m.hit[0]; i.start = s; i.end = e; i.shape = shape; i.x = x; i.y = y; i.w = w; i.h = h; i.rot = rot; i.group = group; m.hit[m.nhit++] = i; }
static void defaults() {
    const int C = SH_CIRCLE, B = SH_BOX, K = SH_CAPSULE, HF = T_HANDF, HB = T_HANDB, FF = T_FOOTF, FB = T_FOOTB, WP = T_WEAPON; memset(&DB, 0, sizeof DB); for (int i = 0; i < 4; i++) DB.el[i] = ELEM_DEF[i];
    //                                       wu ac rc  st land  windup    strike    through    trail  dmg n  kb  grow ang
    mk(ROGUE, 0, "quick palm",               3, 3, 9,  17, 0, JAB_W,    JAB_A,    JAB_A,     HF,     3, 1, 14, 25, 60, C, .85f, 1.25f, .27f, 0);
    { Move& m = mk(ROGUE, 1, "slide kick",   6, 7, 13, 22, 0, SWEEP_W,  SLIDE_A,  SLIDE_A,   FF,     6, 1, 26, 45, 68, K, .75f, .30f, .40f, .20f); push(m, 5, .27f, 0); }
    mk(ROGUE, 2, "low sweep",                5, 4, 12, 26, 0, SWEEP_W,  SWEEP_A,  SWEEP_B,   FF,     5, 1, 42, 35, 84, K, .70f, .25f, .42f, .20f);
    mk(ROGUE, 3, "pinwheel",                 4, 12, 9, 20, 5, TUCK,     ROLL_A,   ROLL_B,    FF,     7, 3, 20, 70, 50, C, .05f, .95f, .68f, 0);
    mk(ROGUE, 4, "flying knee",              5, 5, 11, 22, 6, TUCK,     AKNEE_A,  AKNEE_A,   0,      7, 1, 24, 75, 48, C, .45f, .95f, .34f, 0);
    mk(ROGUE, 5, "back heel",                6, 4, 12, 22, 7, BACKK_W,  BACKK_A,  BACKK_A,   FB,     8, 1, 26, 85, 140, K, -.65f, .95f, .38f, .20f);
    mk(ROGUE, 6, "flip kick",                5, 7, 11, 26, 6, UPK_W,    UPK_A,    UPK_B,     FF,     6, 1, 34, 55, 88, C, .10f, 1.60f, .50f, 0);
    { Move& m = mk(ROGUE, 7, "needle drop",  7, 10, 14, 22, 10, STOMP_W, STOMP_A, STOMP_A,   FF,     7, 1, 20, 65, 282, K, .05f, .15f, .30f, .20f, 90); push(m, 7, .12f, -.26f); }

    mk(KNIGHT, 0, "gauntlet jab",            6, 3, 13, 20, 0, CROSS_W,  CROSS_A,  CROSS_A,   HB,     6, 1, 24, 45, 45, C, .95f, 1.25f, .32f, 0);
    { Move& m = mk(KNIGHT, 1, "shoulder charge", 12, 7, 19, 24, 0, SHOULD_W, SHOULD_A, SHOULD_A, 0, 12, 1, 32, 80, 42, B, .45f, 1.0f, .40f, .48f); push(m, 11, .22f, 0); }
    mk(KNIGHT, 2, "stomp",                   10, 4, 17, 28, 0, STAMP_W, STAMP_A,  STAMP_A,   FF,     9, 1, 46, 50, 82, B, .55f, .22f, .62f, .22f);
    mk(KNIGHT, 3, "iron cross",              8, 8, 15, 24, 9, STAR_W,   STAR_A,   STAR_A,    HF | HB, 10, 1, 30, 80, 45, C, 0, .95f, .78f, 0);
    mk(KNIGHT, 4, "hammer fist",             12, 4, 19, 26, 12, AHAM_W, AHAM_A,   AHAM_A,    HF,     13, 1, 30, 92, 40, C, .70f, 1.0f, .44f, 0);
    mk(KNIGHT, 5, "back elbow",              9, 4, 17, 25, 10, APUN_W,  ELBOW_A,  ELBOW_A,   0,      12, 1, 32, 92, 142, C, -.50f, 1.25f, .36f, 0);
    mk(KNIGHT, 6, "helmet butt",             8, 6, 17, 27, 10, HEADB_W, HEADB_A,  HEADB_A,   0,      11, 1, 36, 74, 86, C, .18f, 1.75f, .38f, 0);
    { Move& m = mk(KNIGHT, 7, "iron drop",   13, 12, 21, 26, 16, STOMP_W, STOMP_A, STOMP_A,  FF,     13, 1, 24, 80, 275, C, .05f, .15f, .38f, 0); push(m, 13, 0, -.32f); }

    mk(MYSTIC, 0, "open palm",               5, 4, 10, 19, 0, PALM_W,   PALM_A,   PALM_A,    HF,     4, 1, 20, 35, 65, C, .90f, 1.25f, .30f, 0);
    mk(MYSTIC, 1, "spinning heel",           8, 5, 14, 23, 0, ROUND_W,  ROUND_A,  ROUND_B,   FF,     8, 1, 28, 75, 42, K, .78f, 1.10f, .45f, .22f);
    mk(MYSTIC, 2, "rising lotus",            7, 6, 14, 28, 0, HSTAND_W, HSTAND_A, HSTAND_A,  FF,     7, 1, 44, 45, 88, K, .15f, 1.20f, .50f, .24f, 90);
    mk(MYSTIC, 3, "lotus spin",              6, 14, 10, 20, 5, STAR_W,  SPLIT_A,  SPLIT_B,   FF | FB, 9, 3, 24, 74, 55, B, 0, .92f, .88f, .26f);
    mk(MYSTIC, 4, "crane kick",              7, 6, 11, 23, 6, KICK_W,   FLYK_A,   FLYK_A,    FF,     8, 1, 26, 80, 44, K, .68f, 1.0f, .42f, .21f);
    mk(MYSTIC, 5, "swallow tail",            7, 6, 11, 23, 6, BACKK_W,  BACKK_A,  BACKK_A,   FB,     9, 1, 28, 86, 138, K, -.68f, .98f, .42f, .21f);
    mk(MYSTIC, 6, "halo kick",               6, 8, 11, 28, 5, UPK_W,    UPK_A,    UPK_B,     FF,     7, 1, 38, 55, 90, C, 0, 1.60f, .60f, 0);
    { Move& m = mk(MYSTIC, 7, "falling leaf", 8, 14, 12, 22, 8, TUCK,   DRILL_A,  DRILL_B,   0,      9, 3, 26, 60, 70, K, 0, .20f, .35f, .28f, 90); push(m, 8, .05f, -.14f); }

    { Move& m = mk(BRAWLER, 0, "one two",    3, 9, 9,  20, 0, JAB_W,    JAB_A,    CROSS_A,   HF | HB, 6, 2, 22, 35, 58, C, .85f, 1.25f, .32f, 0); push(m, 4, .07f, 0); }
    { Move& m = mk(BRAWLER, 1, "body blow",  6, 4, 11, 24, 0, CROSS_W,  CROSS_A,  CROSS_A,   HB,     7, 1, 26, 55, 50, C, .90f, 1.05f, .34f, 0); push(m, 5, .17f, 0); }
    mk(BRAWLER, 2, "rising uppercut",        6, 6, 15, 30, 0, UPPER_W,  UPPER_A,  UPPER_A,   HF,     8, 1, 48, 45, 86, K, .40f, 1.50f, .40f, .25f, 80);
    mk(BRAWLER, 3, "double lariat",          5, 10, 11, 22, 6, STAR_W,  LARI_A,   LARI_B,    HF | HB, 8, 2, 24, 78, 50, B, 0, 1.25f, .72f, .24f);
    mk(BRAWLER, 4, "haymaker",               9, 4, 14, 25, 8, APUN_W,   APUN_A,   APUN_A,    HB,     11, 1, 30, 90, 40, C, .75f, 1.15f, .36f, 0);
    mk(BRAWLER, 5, "reverse hammer",         7, 4, 13, 24, 8, ABCK_W,   ABCK_A,   ABCK_A,    HF,     10, 1, 30, 86, 140, C, -.60f, 1.30f, .36f, 0);
    mk(BRAWLER, 6, "headbutt",               5, 5, 12, 27, 6, HEADB_W,  HEADB_A,  HEADB_A,   0,      7, 1, 36, 52, 84, C, .16f, 1.72f, .36f, 0);
    mk(BRAWLER, 7, "double axe",             9, 5, 15, 25, 11, AHAM_W,  AHAM_A,   PLUNGE_B,  HF | HB, 11, 1, 22, 80, 280, C, .50f, .65f, .40f, 0);

    const int D = 4, S = 5, P = 6, G = 7;
    mk(D, 0, "flurry",                       4, 12, 8, 19, 0, THR_W,    THR_A,    JAB_A,     HF | HB, 7, 4, 20, 25, 62, K, .95f, 1.25f, .40f, .24f);
    { Move& m = mk(D, 1, "cross cut",        6, 6, 12, 22, 0, CUT_W,    CUT_A,    CUT_B,     WP,     7, 2, 26, 50, 58, C, .90f, 1.05f, .46f, 0); push(m, 5, .24f, 0); }
    mk(D, 2, "ankle slice",                  5, 5, 11, 29, 0, LOW_W,    LOW_A,    LOW_A,     WP,     5, 1, 46, 30, 86, K, .85f, .35f, .45f, .22f);
    mk(D, 3, "whirl",                        4, 12, 8, 20, 4, WHEEL_A,  WHEEL_A,  SPINW_B,   WP,     7, 4, 22, 60, 62, C, 0, 1.10f, .80f, 0);
    mk(D, 4, "twin cut",                     5, 6, 10, 22, 5, ACUT_W,   ACUT_A,   ACUT_B,    WP,     7, 2, 26, 66, 52, C, .68f, 1.05f, .46f, 0);
    mk(D, 5, "back stab",                    6, 4, 11, 22, 6, ABCK_W,   ABCK_A,   ABCK_A,    WP,     8, 1, 26, 86, 142, K, -.85f, 1.25f, .40f, .18f);
    mk(D, 6, "updraft",                      5, 9, 10, 26, 5, AUP_W,    AUP_A,    AUP_A,     WP,     7, 3, 34, 45, 88, C, 0, 1.95f, .50f, 0);
    { Move& m = mk(D, 7, "dive cut",         7, 12, 13, 23, 10, ADWN_W, ADWN_A,   ADWN_A,    WP,     8, 2, 24, 60, 60, K, .25f, .30f, .40f, .22f, 80); push(m, 7, .17f, -.27f); }
    { Move& m = mk(D, 8, "gale",             5, 16, 14, 22, 12, RISEA_W, RISEA_A, RISEA_S,   WP,     8, 4, 32, 60, 80, C, 0, 1.35f, .68f, 0); push(m, 5, .06f, .36f); }
    { Move& m = mk(D, 9, "cyclone drop",     9, 6, 15, 26, 14, TUCK,    DRILL_A,  DRILL_B,   0,      9, 1, 34, 66, 76, C, 0, .35f, .62f, 0); push(m, 0, 0, .13f); push(m, 9, 0, -.42f); }

    mk(S, 0, "cleave",                       14, 4, 19, 28, 0, CUT_W,   CUT_A,    CUT_B,     WP,     13, 1, 34, 74, 50, B, 1.20f, 1.0f, .72f, .48f);
    { Move& m = mk(S, 1, "wide swing",       17, 5, 23, 30, 0, SWING_W, SWING_A,  SWING_B,   WP,     16, 1, 36, 88, 40, B, 1.25f, 1.1f, .92f, .26f); push(m, 15, .14f, 0); }
    mk(S, 2, "uproot",                       15, 6, 21, 34, 0, RISE_W,  RISE_A,   RISE_B,    WP,     14, 1, 58, 62, 86, B, .85f, 1.55f, .62f, .90f);
    mk(S, 3, "boulder wheel",                12, 12, 18, 27, 12, ACUT_W, WHEEL_A, WHEEL_B,   WP,     13, 1, 32, 80, 50, C, 0, 1.0f, 1.45f, 0);
    mk(S, 4, "landslide",                    15, 5, 21, 29, 15, ACUT_W, ACUT_A,   ACUT_B,    WP,     15, 1, 34, 90, 42, B, 1.05f, .90f, .75f, .62f);
    mk(S, 5, "rear quarry",                  14, 5, 19, 29, 14, ABCK_W, ABCK_A,   ABCK_A,    WP,     15, 1, 36, 90, 140, B, -1.20f, 1.25f, .75f, .34f);
    mk(S, 6, "summit",                       13, 7, 19, 31, 13, AUP_W,  AARC_A,   AARC_B,    WP,     14, 1, 42, 76, 88, B, 0, 2.05f, .85f, .48f);
    mk(S, 7, "anvil",                        16, 7, 23, 30, 18, ADWN_W, ADWN_A,   ADWN_A,    WP,     15, 1, 28, 84, 274, B, .12f, -.05f, .32f, .70f);
    { Move& m = mk(S, 8, "pillar rise",      9, 11, 21, 29, 16, RISEA_W, RISEA_A, RISEA_A,   WP,     11, 1, 42, 72, 82, B, .05f, 2.0f, .42f, .78f); push(m, 9, .05f, .35f); }
    { Move& m = mk(S, 9, "meteor",           14, 6, 25, 32, 24, ADWN_W, PLUNGE_A, PLUNGE_B,  WP,     17, 1, 46, 82, 70, B, .10f, .10f, .55f, .75f); push(m, 0, 0, .15f); push(m, 14, 0, -.50f); }

    mk(P, 0, "poke",                         7, 3, 11, 20, 0, THR_W,    THR_A,    THR_A,     WP,     6, 1, 26, 42, 36, K, 1.45f, 1.25f, .72f, .15f);
    { Move& m = mk(P, 1, "long thrust",      11, 4, 17, 24, 0, THR_W,   THR_A,    THR_A,     WP,     10, 1, 30, 80, 34, K, 1.55f, 1.25f, .80f, .17f); push(m, 10, .22f, 0); }
    mk(P, 2, "root trip",                    8, 4, 14, 28, 0, LOW_W,    LOW_A,    LOW_A,     WP,     7, 1, 44, 40, 78, K, 1.30f, .35f, .72f, .16f, -16);
    mk(P, 3, "spear wheel",                  8, 14, 12, 22, 7, ACUT_W,  WHEEL_A,  WHEEL_B,   WP,     8, 2, 26, 72, 50, C, 0, 1.0f, 1.30f, 0);
    mk(P, 4, "reach",                        9, 4, 13, 24, 8, ACUT_W,   ACUT_A,   ACUT_A,    WP,     9, 1, 28, 82, 38, K, 1.35f, 1.05f, .72f, .17f);
    mk(P, 5, "reverse thrust",               10, 4, 14, 24, 8, ABCK_W,  ABCK_A,   ABCK_A,    WP,     10, 1, 30, 84, 144, K, -1.35f, 1.25f, .72f, .17f);
    mk(P, 6, "bloom",                        8, 5, 13, 27, 7, AUP_W,    AUP_A,    AUP_A,     WP,     8, 1, 38, 62, 90, K, 0, 2.30f, .70f, .20f, 90);
    mk(P, 7, "plant",                        10, 8, 15, 24, 11, ADWN_W, ADWN_A,   ADWN_A,    WP,     9, 1, 24, 72, 285, K, .10f, -.05f, .66f, .18f, 90);
    { Move& m = mk(P, 8, "vine pull",        7, 9, 15, 23, 12, RISEA_W, RISEA_A,  RISEA_A,   WP,     7, 1, 34, 60, 78, K, .05f, 2.2f, .75f, .22f, 88); push(m, 7, .11f, .36f); }
    { Move& m = mk(P, 9, "deep root",        11, 6, 19, 28, 18, ADWN_W, PLUNGE_A, PLUNGE_B,  WP,     12, 1, 36, 80, 62, K, .08f, .15f, .68f, .22f, 90); push(m, 0, 0, .14f); push(m, 11, 0, -.46f); }

    { Move& m = mk(G, 0, "ember jabs",       3, 10, 8, 20, 0, JAB_W,    JAB_A,    CROSS_A,   HF | HB, 7, 3, 22, 32, 56, C, .88f, 1.25f, .34f, 0); push(m, 4, .09f, 0); }
    { Move& m = mk(G, 1, "blaze straight",   7, 4, 12, 24, 0, CROSS_W,  CROSS_A,  CROSS_A,   HB,     10, 1, 30, 76, 42, K, .95f, 1.22f, .42f, .28f); push(m, 6, .26f, 0); }
    mk(G, 2, "flare uppercut",               6, 7, 15, 31, 0, UPPER_W,  UPPER_A,  UPPER_A,   HF,     9, 1, 50, 46, 84, K, .42f, 1.50f, .46f, .30f, 80);
    mk(G, 3, "fire ring",                    5, 9, 10, 22, 6, STAR_W,   LARI_A,   LARI_B,    HF | HB, 8, 1, 26, 76, 52, C, 0, 1.15f, .84f, 0);
    mk(G, 4, "burning hook",                 7, 4, 11, 24, 7, APUN_W,   APUN_A,   APUN_A,    HB,     9, 1, 28, 80, 46, C, .75f, 1.15f, .40f, 0);
    mk(G, 5, "backdraft",                    8, 4, 12, 24, 8, ABCK_W,   ABCK_A,   ABCK_A,    HF,     10, 1, 30, 86, 140, C, -.65f, 1.28f, .42f, 0);
    mk(G, 6, "plume",                        5, 6, 11, 27, 6, AUP_W,    AUP_A,    AUP_A,     HF,     8, 1, 36, 56, 86, C, .05f, 1.75f, .44f, 0);
    mk(G, 7, "ember axe",                    9, 5, 14, 25, 10, AHAM_W,  AHAM_A,   PLUNGE_B,  HF | HB, 10, 1, 24, 78, 282, C, .45f, .60f, .44f, 0);
    { Move& m = mk(G, 8, "rocket punch",     6, 13, 17, 24, 13, RISEA_W, RISEA_A, RISEA_A,   HF,     9, 2, 36, 72, 76, C, .08f, 1.72f, .46f, 0); push(m, 6, .10f, .35f); }
    { Move& m = mk(G, 9, "eruption",         10, 6, 18, 29, 17, AHAM_W, PLUNGE_A, PLUNGE_B,  HF | HB, 13, 1, 40, 78, 74, C, .05f, .35f, .62f, 0); push(m, 0, 0, .14f); push(m, 10, 0, -.47f); }

    // where the body itself can be hit, whenever a move has no hurtboxes of its own
    static const char* const BN[4] = { "standing", "crouching", "in the air", "lying" }; for (int i = 0; i < 4; i++) { Move& m = DB.mv[O_BODY][i]; snprintf(m.name, sizeof m.name, "%s", BN[i]); m.active = 1; }
    auto hu = [&](int s, float x, float y, float w, float h) { Move& m = DB.mv[O_BODY][s]; m.hurt[m.nhurt++] = { 0, 1, x, y, w, h }; }; hu(0, .02f, .68f, .22f, .68f); hu(0, .08f, 1.55f, .19f, .19f); hu(1, .05f, .50f, .30f, .50f); hu(2, .02f, .85f, .26f, .52f); hu(2, .08f, 1.52f, .19f, .19f); hu(3, 0, .22f, .78f, .22f);
    DB.mv[O_BODY][1].key[0].p = CROUCH_P; DB.mv[O_BODY][0].key[0].p = GUARD; DB.mv[O_BODY][2].key[0].p = FALL_P; DB.mv[O_BODY][3].key[0].p = LYING_P; for (int i = 0; i < 4; i++) { DB.mv[O_BODY][i].nkey = 1; }
    for (int o = 0; o < OWNERS; o++) for (int s = 0; s < slotsOf(o); s++) tidy(DB.mv[o][s]); DEF = DB;
}

// ---- moves.txt: one readable line per thing
static bool saveMoves(const char* path) {
    FILE* f = fopen(path, "w"); if (!f) return false; fprintf(f, "xiao moves 1\n"); for (int e = 0; e < 4; e++) { fprintf(f, "element %d", e); for (float v : DB.el[e].v) fprintf(f, " %g", v); fprintf(f, "\n"); }
    for (int o = 0; o < OWNERS; o++) for (int s = 0; s < slotsOf(o); s++) {
        const Move& m = DB.mv[o][s]; fprintf(f, "move %d %d %d %d %d %d %d %d %d %d %d %s\n", o, s, m.windup, m.active, m.recovery, m.stun, m.lag, m.land, m.cancel, m.chain, m.trail, m.name);
        for (int i = 0; i < m.nhit; i++) { const Hit& h = m.hit[i]; fprintf(f, " hit %d %d %d %d %d %g %g %g %g %g %g %g %g %g\n", h.start, h.end, h.shape, h.hits, h.group, h.x, h.y, h.w, h.h, h.rot, h.dmg, h.kb, h.grow, h.angle); }
        for (int i = 0; i < m.nhurt; i++) { const Hurt& h = m.hurt[i]; fprintf(f, " hurt %d %d %g %g %g %g\n", h.start, h.end, h.x, h.y, h.w, h.h); } for (int i = 0; i < m.npush; i++) fprintf(f, " push %d %g %g\n", m.push[i].f, m.push[i].vx, m.push[i].vy);
        for (int i = 0; i < m.nkey; i++) { fprintf(f, " key %g", m.key[i].f); for (float v : m.key[i].p.v) fprintf(f, " %g", v); fprintf(f, "\n"); }
    }
    const bool ok = !ferror(f); return fclose(f) == 0 && ok;
}
static void tidy(Move& m) {   // whatever was edited or typed into the file, the game has to survive it
    m.windup = clampi(m.windup, 1, 90); m.active = clampi(m.active, 1, 90); m.recovery = clampi(m.recovery, 1, 120); m.stun = clampi(m.stun, 1, 120); m.lag = clampi(m.lag, 0, 40); m.land = clampi(m.land, 0, 60); m.cancel = clampi(m.cancel, 1, m.total()); m.chain &= C_ALL; m.trail &= 31;
    for (int i = 0; i < m.nhit; i++) { Hit& h = m.hit[i]; h.start = clampi(h.start, 0, m.total() - 1); h.end = clampi(h.end, h.start + 1, m.total()); h.shape = clampi(h.shape, 0, 2); h.hits = clampi(h.hits, 1, 8); h.group = clampi(h.group, 0, 3); h.w = clampf(h.w, .05f, 5); h.h = clampf(h.h, .05f, 5); h.x = clampf(h.x, -6, 6); h.y = clampf(h.y, -5, 7); h.dmg = clampf(h.dmg, 0, 99); h.kb = clampf(h.kb, 0, 300); h.grow = clampf(h.grow, 0, 300); h.angle = clampf(h.angle, 0, 359); }
    for (int i = 0; i < m.nhurt; i++) { Hurt& h = m.hurt[i]; h.start = clampi(h.start, 0, m.total() - 1); h.end = clampi(h.end, h.start + 1, m.total()); h.w = clampf(h.w, .05f, 4); h.h = clampf(h.h, .05f, 4); h.x = clampf(h.x, -6, 6); h.y = clampf(h.y, -5, 7); }
    for (int i = 0; i < m.npush; i++) { m.push[i].f = clampi(m.push[i].f, 0, m.total() - 1); m.push[i].vx = clampf(m.push[i].vx, -1, 1); m.push[i].vy = clampf(m.push[i].vy, -1, 1); }
    for (int i = 0; i < m.nkey; i++) m.key[i].f = clampf(m.key[i].f, 0, (float)m.total()); std::sort(m.key, m.key + m.nkey, [](const Key& a, const Key& b) { return a.f < b.f; });
}
static bool loadMoves(const char* path) {
    FILE* f = fopen(path, "r"); if (!f) return false; char l[1024]; Move* m = 0; if (!fgets(l, sizeof l, f) || strncmp(l, "xiao moves 1", 12)) { fclose(f); return false; }
    auto nums = [](const char* p, float* o, int n) { for (int i = 0; i < n; i++) { char* e; o[i] = strtof(p, &e); if (e == p || !(o[i] > -1e6f && o[i] < 1e6f)) return false; p = e; } return true; };
    while (fgets(l, sizeof l, f)) {
        char* p = l; while (*p == ' ') p++; float a[24]; int o, s, n = 0, b[9];
        if (!strncmp(p, "element ", 8)) { if (nums(p + 8, a, EN + 1)) memcpy(DB.el[clampi((int)a[0], 0, 3)].v, a + 1, sizeof(Elem)); }
        else if (!strncmp(p, "move ", 5)) { m = 0; if (sscanf(p + 5, "%d %d %d %d %d %d %d %d %d %d %d %n", &o, &s, b, b + 1, b + 2, b + 3, b + 4, b + 5, b + 6, b + 7, b + 8, &n) >= 11 && o >= 0 && o < OWNERS && s >= 0 && s < SLOTS) { m = &DB.mv[o][s]; memset(m, 0, sizeof *m); memcpy(&m->windup, b, sizeof b); char* nm = p + 5 + n; nm[strcspn(nm, "\r\n")] = 0; snprintf(m->name, sizeof m->name, "%.23s", nm); } }
        else if (!m) continue;
        else if (!strncmp(p, "hit ", 4)) { if (m->nhit < 4 && nums(p + 4, a, 14)) { Hit& h = m->hit[m->nhit++]; h = { (int)a[0], (int)a[1], (int)a[2], (int)a[3], (int)a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12], a[13] }; } }
        else if (!strncmp(p, "hurt ", 5)) { if (m->nhurt < 4 && nums(p + 5, a, 6)) m->hurt[m->nhurt++] = { (int)a[0], (int)a[1], a[2], a[3], a[4], a[5] }; } else if (!strncmp(p, "push ", 5)) { if (m->npush < 3 && nums(p + 5, a, 3)) m->push[m->npush++] = { (int)a[0], a[1], a[2] }; }
        else if (!strncmp(p, "key ", 4)) { if (m->nkey < 10 && nums(p + 4, a, PN + 1)) { m->key[m->nkey].f = a[0]; memcpy(m->key[m->nkey++].p.v, a + 1, sizeof(Pose)); } }
    }
    fclose(f); for (int o = 0; o < OWNERS; o++) for (int s = 0; s < slotsOf(o); s++) tidy(DB.mv[o][s]); return true;
}

// ---- do two shapes touch? A hit shape is a turned box with a rounded rim, a hurtbox is an upright box
static float segDist(vec3 p, vec3 a, vec3 b) { vec3 d = b - a; float l = dot(d, d), t = l > 1e-9f ? clampf(dot(p - a, d) / l, 0, 1) : 0; return len(p - a - d * t); }
static void quadOf(const Hit& h, float x, float y, int face, float k, vec3* q, float& r) { const float hw = h.shape == SH_CIRCLE ? 0 : h.w * k, hh = h.shape == SH_BOX ? h.h * k : 0; r = h.shape == SH_CIRCLE ? h.w * k : h.shape == SH_CAPSULE ? h.h * k : 0; const float c = cosf(h.rot * RAD), s = sinf(h.rot * RAD); for (int i = 0; i < 4; i++) { const float u = (i == 0 || i == 3 ? -hw : hw), v = (i < 2 ? -hh : hh); q[i] = V3(x + face * (h.x * k + u * c - v * s), y + h.y * k + u * s + v * c); } }
static bool touches(const vec3* a, float r, const vec3* b) {
    auto apart = [&](vec3 n) { float a0 = 1e9f, a1 = -1e9f, b0 = 1e9f, b1 = -1e9f; for (int i = 0; i < 4; i++) { float p = dot(a[i], n), q = dot(b[i], n); a0 = tmin(a0, p); a1 = tmax(a1, p); b0 = tmin(b0, q); b1 = tmax(b1, q); } return a1 < b0 || b1 < a0; };
    bool sep = apart(V3(1, 0)) || apart(V3(0, 1)); vec3 e = a[1] - a[0], g = a[3] - a[0]; if (dot(e, e) > 1e-9f) sep = sep || apart(norm(e)) || apart(norm(V3(-e.y, e.x))); else if (dot(g, g) > 1e-9f) sep = sep || apart(norm(g)) || apart(norm(V3(-g.y, g.x))); if (!sep) return true; if (r <= 0) return false;
    float d = 1e9f; for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) d = tmin(d, tmin(segDist(a[i], b[j], b[(j + 1) & 3]), segDist(b[i], a[j], a[(j + 1) & 3]))); return d <= r;
}
