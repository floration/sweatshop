// skyprops.h - the skies of the zones without fog: everything about one of them (SkyP), its lines for the editor and world.txt (SKY_T), and the ready-made ones.
// The same rule as in props.h: a new number gets a place in the struct and a line in the table. world.txt only has what's different from SkyP's own
// numbers, so those must never be changed once they're out, only the ready-made skies further down.
#pragma once
#include "props.h"

struct SkyLayer {   // one of the three: straight up, all around you, and below the horizon
    vec3 air = { .10f, .11f, .16f }, lit = { .60f, .62f, .70f }, dark = { .10f, .10f, .14f };   // behind the clouds, the clouds' side toward the light, and their other side
    float cover = .5f, size = 1, flat_ = 1, puffy = .5f, soft = .3f, speed = 1, stars = 0; };   // speed: 1 is about a hand's width in ten seconds
enum { BD_NONE, BD_MOON, BD_PLANET, BD_SUN, BD_N }; static const char* BODY_NAME[] = { "none", "moon", "planet", "sun", 0 };
static const int BODIES = 4;
struct SkyBody { int kind = BD_NONE; float az = 0, up = 30, size = 6, phase = 0, lean = 30, halo = .3f, ring = 0, move = 0; vec3 col = { .85f, .84f, .78f }, col2 = { .40f, .38f, .36f }; };   // size: how wide it is, in degrees (the real moon is half a degree). phase: 0 full, 1 new. ring: how far out they go, in its own sizes
struct SkyP {
    SkyLayer l[3]; float topAt = 38, topSoft = 22, lowAt = -6, lowSoft = 12;   // the heights, in degrees, at which the layers meet, and how far they reach into each other
    float az = 0, up = 25, glowSize = 25, glowK = .6f, edges = .6f; vec3 glow = { .80f, .78f, .70f };   // where the light comes from: the clouds are bright on that side
    vec3 day = { .75f, .78f, .85f }; float dayK = .8f;   // the light down on the ground
    vec3 band = { .45f, .50f, .75f }; float bandK = 0, bandTilt = 55, bandAz = 60, twinkle = .5f, turn = 2, falling = 0;   // the milky way, the stars, and how fast they go round (degrees a minute)
    SkyBody b[BODIES];
    float whirl = 0, whAz = 0, whUp = 35, whSize = 55, whArms = 3, whTwist = 3, whSpeed = 6; vec3 whCol = { .85f, .13f, .08f }, whCore = { 1.0f, .62f, .22f };   // a storm turning in the sky
    float bolts = 0, boltSize = 40, boltFar = 25, boltLast = .7f, boltK = 1; vec3 boltCol = { .80f, .72f, 1.0f };   // lightning up in the clouds: only to look at
};

#define TT SkyP
#define LAYER_(i, pg, nm, key) \
    T_(K_COLOR, l[i].air, pg nm, key "_color", "behind the clouds", 0, 1, .01f, ""), T_(K_NUM, l[i].stars, pg nm, key "_stars", "stars in it", 0, 3, .05f, ""), \
    T_(K_PCT, l[i].cover, pg nm, key "_clouds", "clouds", 0, 1, .01f, "%"), T_(K_COLOR, l[i].lit, pg nm, key "_bright", "   their bright side", 0, 1, .01f, ""), T_(K_COLOR, l[i].dark, pg nm, key "_dark", "   their dark side", 0, 1, .01f, ""), \
    T_(K_NUM, l[i].size, pg nm, key "_size", "   how big they are", .2f, 5, .05f, "x"), T_(K_NUM, l[i].flat_, pg nm, key "_flat", "   drawn out flat", .3f, 8, .1f, "x"), T_(K_PCT, l[i].puffy, pg nm, key "_puffy", "   torn (0%) or heaped (100%)", 0, 1, .02f, "%"), \
    T_(K_PCT, l[i].soft, pg nm, key "_soft", "   how soft their edges are", 0, 1, .02f, "%"), T_(K_NUM, l[i].speed, pg nm, key "_speed", "   how fast they go", -12, 12, .1f, "x")
#define BODY_(i, pg, nm, key) \
    { pg nm, key "_kind", "what it is", K_LIST, offsetof(TT, b[i].kind), 0, 0, 1, "", BODY_NAME }, T_(K_NUM, b[i].size, pg nm, key "_size", "how wide", .3f, 90, .1f, " degrees"), T_(K_NUM, b[i].az, pg nm, key "_toward", "where: 0 north, 90 east", 0, 360, 1, " degrees"), \
    T_(K_NUM, b[i].up, pg nm, key "_height", "how high (0: horizon)", -90, 90, 1, " degrees"), T_(K_NUM, b[i].move, pg nm, key "_moves", "it moves, a minute", -60, 60, .5f, " degrees"), T_(K_COLOR, b[i].col, pg nm, key "_color", "its color", 0, 1, .01f, ""), \
    T_(K_COLOR, b[i].col2, pg nm, key "_color2", "spots, stripes", 0, 1, .01f, ""), T_(K_PCT, b[i].phase, pg nm, key "_phase", "full (0%) to new (100%)", 0, 1, .01f, "%"), T_(K_NUM, b[i].lean, pg nm, key "_leans", "which way it leans", -180, 180, 5, " degrees"), \
    T_(K_NUM, b[i].halo, pg nm, key "_glow", "the glow around it", 0, 3, .05f, ""), T_(K_NUM, b[i].ring, pg nm, key "_rings", "rings (0: none)", 0, 4, .05f, "x its size")
static const Tune SKY_T[] = {
    LAYER_(0, "1", "the top", "sky_top"), LAYER_(1, "2", "the middle", "sky_middle"), LAYER_(2, "3", "the bottom", "sky_bottom"),
    T_(K_NUM, topAt, "4where they meet", "sky_top_from", "the top begins at", -20, 85, 1, " degrees"), T_(K_NUM, topSoft, "4where they meet", "sky_top_blend", "   and blends over", 1, 60, 1, " degrees"), T_(K_NUM, lowAt, "4where they meet", "sky_bottom_from", "the bottom begins at", -70, 40, 1, " degrees"), T_(K_NUM, lowSoft, "4where they meet", "sky_bottom_blend", "   and blends over", 1, 60, 1, " degrees"),
    T_(K_NUM, az, "4the light in the clouds", "sky_light_toward", "where: 0 north, 90 east", 0, 360, 1, " degrees"), T_(K_NUM, up, "4the light in the clouds", "sky_light_height", "how high up", -60, 90, 1, " degrees"), T_(K_COLOR, glow, "4the light in the clouds", "sky_light_color", "its color", 0, 1, .01f, ""), T_(K_NUM, glowK, "4the light in the clouds", "sky_light", "how bright", 0, 3, .05f, ""), T_(K_NUM, glowSize, "4the light in the clouds", "sky_light_size", "how far it reaches", 2, 120, 1, " degrees"), T_(K_NUM, edges, "4the light in the clouds", "sky_light_edges", "bright edges on the clouds", 0, 3, .05f, ""),
    T_(K_COLOR, day, "4the light on the ground", "sky_ground_color", "its color", 0, 1, .01f, ""), T_(K_NUM, dayK, "4the light on the ground", "sky_ground_light", "how bright (murk: 1)", .05f, 2.5f, .05f, ""),
    BODY_(0, "5", "moon or planet 1", "sky_moon1"), BODY_(1, "6", "moon or planet 2", "sky_moon2"), BODY_(2, "7", "moon or planet 3", "sky_moon3"), BODY_(3, "8", "moon or planet 4", "sky_moon4"),
    T_(K_NUM, turn, "9stars", "sky_stars_turn", "they go round, a minute", -60, 60, .5f, " degrees"), T_(K_PCT, twinkle, "9stars", "sky_stars_twinkle", "twinkling", 0, 1, .02f, "%"), T_(K_NUM, falling, "9stars", "sky_falling_stars", "falling stars, a minute", 0, 120, 1, ""),
    T_(K_NUM, bandK, "9stars", "sky_milky_way", "milky way", 0, 3, .05f, ""), T_(K_COLOR, band, "9stars", "sky_milky_way_color", "   its color", 0, 1, .01f, ""), T_(K_NUM, bandTilt, "9stars", "sky_milky_way_tilt", "   how steep", 0, 90, 1, " degrees"), T_(K_NUM, bandAz, "9stars", "sky_milky_way_toward", "   leaning toward", 0, 360, 1, " degrees"),
    T_(K_NUM, whirl, ":whirling storm", "sky_whirl", "how strong (0: none)", 0, 3, .05f, ""), T_(K_NUM, whAz, ":whirling storm", "sky_whirl_toward", "where: 0 north, 90 east", 0, 360, 1, " degrees"), T_(K_NUM, whUp, ":whirling storm", "sky_whirl_height", "how high up", -90, 90, 1, " degrees"), T_(K_NUM, whSize, ":whirling storm", "sky_whirl_size", "how wide", 5, 160, 1, " degrees"), T_(K_NUM, whArms, ":whirling storm", "sky_whirl_arms", "arms", 1, 12, 1, ""),
    T_(K_NUM, whTwist, ":whirling storm", "sky_whirl_twist", "how wound up", -10, 10, .1f, ""), T_(K_NUM, whSpeed, ":whirling storm", "sky_whirl_speed", "it turns, a second", -90, 90, .5f, " degrees"), T_(K_COLOR, whCol, ":whirling storm", "sky_whirl_color", "its color", 0, 1, .01f, ""), T_(K_COLOR, whCore, ":whirling storm", "sky_whirl_core", "in the middle", 0, 1, .01f, ""),
    T_(K_NUM, bolts, ":lightning in the clouds", "sky_bolts", "how often, a minute", 0, 200, 1, "x"), T_(K_COLOR, boltCol, ":lightning in the clouds", "sky_bolts_color", "its color", 0, 1, .01f, ""), T_(K_NUM, boltK, ":lightning in the clouds", "sky_bolts_light", "how bright", 0, 3, .05f, ""), T_(K_NUM, boltSize, ":lightning in the clouds", "sky_bolts_size", "how far it reaches", 3, 120, 1, " degrees"), T_(K_NUM, boltFar, ":lightning in the clouds", "sky_bolts_spread", "from the light, up to", 0, 180, 1, " degrees"), T_(K_NUM, boltLast, ":lightning in the clouds", "sky_bolts_last", "a bolt lasts", .1f, 5, .1f, " s") };
#undef TT
#undef LAYER_
#undef BODY_

// ------------------------------------------------------------------ the ready-made ones
enum { SKY_WHIRL, SKY_VIOLET, SKY_MOONLIT, SKY_TOWERS, SKY_RED_MOON, SKY_PINK, SKY_BLUE, SKY_CRIMSON, SKY_ANVILS, SKY_N };
static const char* SKY_NAME[SKY_N] = { "red whirl", "violet storm", "moonlit", "cloud towers", "red moon", "pink lightning", "blue storm", "crimson", "black sky" };
static const char* SKY_ABOUT[SKY_N] = { "a burning whirl turning in a purple night", "purple clouds around a glowing hole, lightning in it", "a pale moon behind broken clouds, stars, a green yellow horizon", "huge pale clouds under a maroon night, a sea of cloud below", "a red moon behind burning clouds", "a black sky, pink lightning over blue and cream clouds", "a deep blue storm, white lightning", "red clouds piled up on all sides", "stars, blue gray clouds, a thin orange moon, the last light on the horizon" };
static vec3 hexc(u32 h) { return V((h >> 16 & 255) / 255.0f, (h >> 8 & 255) / 255.0f, (h & 255) / 255.0f); }
static SkyP skyNamed(int i) {
    SkyP s; auto lay = [&](int k, u32 air, u32 lit, u32 dark, float cover, float size, float flat_, float puffy, float soft, float speed, float stars) { SkyLayer& q = s.l[k]; q.air = hexc(air); q.lit = hexc(lit); q.dark = hexc(dark); q.cover = cover; q.size = size; q.flat_ = flat_; q.puffy = puffy; q.soft = soft; q.speed = speed; q.stars = stars; };
    auto light = [&](float az, float up, u32 c, float k, float size, float edges) { s.az = az; s.up = up; s.glow = hexc(c); s.glowK = k; s.glowSize = size; s.edges = edges; }; auto ground = [&](u32 c, float k) { s.day = hexc(c); s.dayK = k; };
    auto body = [&](int k, int kind, float az, float up, float size, u32 c, u32 c2, float phase, float lean, float halo, float ring, float move) { SkyBody& q = s.b[k]; q.kind = kind; q.az = az; q.up = up; q.size = size; q.col = hexc(c); q.col2 = hexc(c2); q.phase = phase; q.lean = lean; q.halo = halo; q.ring = ring; q.move = move; };
    auto bolts = [&](float often, u32 c, float size, float far_, float last, float k) { s.bolts = often; s.boltCol = hexc(c); s.boltSize = size; s.boltFar = far_; s.boltLast = last; s.boltK = k; };
    if (i == SKY_WHIRL) { lay(0, 0x0d0a12, 0x4a2a55, 0x0a080e, .50f, 1.2f, 1, .25f, .55f, .8f, .5f); lay(1, 0x2c1b3a, 0x543060, 0x15101c, .55f, 1.0f, 1.6f, .25f, .60f, .8f, 0); lay(2, 0x232040, 0x3a4a68, 0x0e1020, .60f, 1.0f, 2.5f, .3f, .6f, .6f, 0); light(0, 34, 0xc03028, .35f, 42, .5f); ground(0x9a90b8, .62f);
        s.whirl = 1.2f; s.whAz = 0; s.whUp = 34; s.whSize = 62; s.whArms = 3; s.whTwist = 3.2f; s.whSpeed = 5; body(0, BD_MOON, 165, 38, 7, 0xb8a8b0, 0x5a4a58, .35f, 40, .25f, 0, .5f); body(1, BD_MOON, 192, 24, 2.6f, 0xc86858, 0x702820, .2f, 40, .2f, 0, 1.5f); }
    if (i == SKY_VIOLET) { lay(0, 0x120a1c, 0x5a2f6a, 0x08060d, .72f, .9f, 1, .7f, .25f, 1, .3f); lay(1, 0x5c2c58, 0xb06078, 0x2a1840, .66f, .9f, 1.2f, .8f, .15f, 1, 0); lay(2, 0x8a4a68, 0x5a6a98, 0x3c3a68, .55f, 1.2f, 4, .2f, .9f, .5f, 0); s.lowAt = -1; s.lowSoft = 7; light(0, 38, 0xf09070, .85f, 36, 1.1f); ground(0x8f9fc0, .70f);
        bolts(16, 0xffd8c0, 26, 8, .9f, .75f); body(0, BD_PLANET, 180, 30, 16, 0xc088a0, 0x5a3468, .3f, -40, .25f, 2.1f, 0); }
    if (i == SKY_MOONLIT) { lay(0, 0x0a0f16, 0x33444a, 0x05080b, .30f, 1.1f, 1.8f, .4f, .4f, .8f, 1.2f); lay(1, 0x141f27, 0x6e8686, 0x080c10, .42f, 1.0f, 2.4f, .5f, .3f, .8f, .8f); lay(2, 0x9a9a72, 0x5a6458, 0x20282a, .12f, 1, 5, .2f, .8f, .5f, 0); s.lowAt = 1; s.lowSoft = 9; light(0, 30, 0x9fb4a8, .75f, 24, 1.3f); ground(0x9fb08c, .62f);
        body(0, BD_MOON, 0, 30, 7, 0xe8e2b4, 0xc8c08c, 0, 0, .7f, 0, .25f); body(1, BD_MOON, 205, 48, 2.4f, 0xb8c4cc, 0x6a7880, .55f, 60, .15f, 0, 1); s.falling = 4; s.bandK = .35f; s.band = hexc(0x506878); }
    if (i == SKY_TOWERS) { lay(0, 0x150c12, 0x4a2834, 0x0c070b, .45f, 1.2f, 1.6f, .2f, .7f, .7f, .5f); lay(1, 0x2c4a58, 0xe2dcac, 0x46506a, .60f, .75f, .9f, 1, .06f, .6f, 0); lay(2, 0x5a6484, 0xa0a4c0, 0x363c58, .85f, .9f, 1.6f, .9f, .25f, .5f, 0); s.topAt = 44; s.topSoft = 16; s.lowAt = 0; s.lowSoft = 10; light(330, 48, 0xf0e8b8, .30f, 40, .7f); ground(0xd8d0b0, .95f);
        body(0, BD_MOON, 130, 52, 9, 0xd8c8a8, 0x907868, .25f, -30, .2f, 0, .3f); body(1, BD_PLANET, 215, 58, 4, 0xb06850, 0x603038, .3f, 20, .15f, 0, .5f); }
    if (i == SKY_RED_MOON) { lay(0, 0x1a2234, 0x8a4038, 0x0b0e16, .62f, .9f, 1.1f, .6f, .3f, .9f, .2f); lay(1, 0x2a2a48, 0xe0623e, 0x1c1c2c, .56f, .9f, 1.7f, .75f, .18f, .9f, .2f); lay(2, 0x24404c, 0x5a9098, 0x182c38, .60f, 1.1f, 2.4f, .7f, .5f, .6f, 0); s.topAt = 46; s.topSoft = 18; s.lowAt = 4; s.lowSoft = 8; light(0, 26, 0xff6030, .55f, 24, 1.2f); ground(0xc89888, .72f);
        body(0, BD_MOON, 0, 26, 12, 0xff9048, 0xb03018, .15f, -160, .7f, 0, .2f); body(1, BD_MOON, 172, 40, 4, 0xc8b0a0, 0x685050, .4f, 30, .15f, 0, 1); }
    if (i == SKY_PINK) { lay(0, 0x0a0a0a, 0x4a2850, 0x060608, .50f, 1.0f, 1, .4f, .5f, 1, .5f); lay(1, 0x101a22, 0x5a8898, 0x0c1218, .62f, .9f, 1.3f, .7f, .28f, 1, .3f); lay(2, 0x28505e, 0xc0b090, 0x1a3442, .70f, .9f, 1.7f, .8f, .3f, .6f, 0); s.lowAt = 10; s.lowSoft = 14; light(0, 50, 0xa03890, .60f, 34, .8f); ground(0x98b0b8, .66f);
        bolts(40, 0xf08cd8, 62, 30, 1.1f, 1.1f); body(0, BD_MOON, 200, 34, 11, 0x98b0b8, 0x40606c, .45f, 50, .25f, 0, .3f); }
    if (i == SKY_BLUE) { lay(0, 0x0c1236, 0x6f86d0, 0x090c24, .68f, 1.1f, 1.2f, .55f, .35f, 1.4f, 0); lay(1, 0x15285a, 0x5a80c0, 0x0c1030, .66f, 1.1f, 2.2f, .5f, .35f, 1.4f, 0); lay(2, 0x2a5488, 0x4a78a8, 0x10244a, .50f, 1.1f, 4, .4f, .6f, 1, 0); s.lowAt = 2; s.lowSoft = 8; light(0, 48, 0xb0b8ff, .75f, 30, 1.2f); ground(0x88a0d8, .72f);
        bolts(26, 0xd8d8ff, 50, 14, .8f, 1.4f); body(0, BD_MOON, 170, 36, 10, 0xc0d0f8, 0x6880b8, .2f, 30, .4f, 0, .3f); body(1, BD_MOON, 196, 52, 3, 0x90a0d0, 0x485890, .5f, 30, .15f, 0, 1.2f); }
    if (i == SKY_CRIMSON) { lay(0, 0x5a1a22, 0xc06468, 0x380c14, .78f, .8f, 1, .9f, .15f, .6f, 0); lay(1, 0x2a060c, 0xb84048, 0x26050a, .84f, .7f, .85f, 1, .05f, .5f, 0); lay(2, 0x4a1018, 0x7ab898, 0x24483a, .70f, 1, 2, .7f, .4f, .8f, 0); s.topAt = 50; s.lowAt = -12; light(30, 62, 0xf0a0a0, .45f, 45, .5f); ground(0xd8b0a0, .85f);
        bolts(14, 0xfff0e8, 48, 22, .9f, 1.2f); body(0, BD_PLANET, 200, 42, 20, 0xe09080, 0x7a2028, .25f, 30, .3f, 2.2f, 0); }
    if (i == SKY_ANVILS) { lay(0, 0x060608, 0x5a7884, 0x08090c, .42f, .9f, 1, 1, .05f, .5f, 1.3f); lay(1, 0x0c0d12, 0x8fa8b4, 0x0a0b10, .46f, .75f, 1, 1, .04f, .5f, .8f); lay(2, 0xb08870, 0x584858, 0x26222e, .30f, 1, 6, .1f, .8f, .5f, 0); s.lowAt = 3; s.lowSoft = 11; light(290, 30, 0x90a8b8, .12f, 40, .35f); ground(0xc8a888, .75f);
        body(0, BD_MOON, 0, 15, 4.5f, 0xffa050, 0xe07030, .66f, -20, .35f, 0, .3f); body(1, BD_MOON, 150, 46, 8, 0x9098a0, 0x484c58, .5f, 40, .15f, 0, .4f); body(2, BD_PLANET, 182, 28, 5, 0xc07850, 0x503038, .35f, 30, .15f, 2.0f, .2f); s.bandK = .5f; s.band = hexc(0x5a6a88); s.falling = 3; }
    return s; }

// ------------------------------------------------------------------ as the shader wants it (sky.frag knows the places)
static vec3 skyDir(float az, float up) { return dirFrom(az * PI / 180, up * PI / 180); }
struct SkyBolt { bool on = false; vec3 at = { 0, 1, 0 }; float k = 0; u32 seed = 0; };   // the lightning that's up there right now: where, how bright, and which one
static SkyBolt boltNow(const SkyP& s, double time) {
    SkyBolt o; if (s.bolts <= 0) return o; const double gap = 60.0 / s.bolts; const i32 n0 = (i32)floor(time / gap);
    for (i32 n = n0 - 1; n <= n0; n++) { const float late = (h01(n, 3, 71)) * .6f; const float t = (float)(time - (n + late) * gap), last = tmax(.05f, s.boltLast); if (t < 0 || t > last) continue; const float q = t / last; const float flick = h01(n, (int)(t * 24), 72); const float k = (1 - q * q) * (q < .12f ? 1.0f : .45f + .75f * flick); if (k <= o.k) continue;
        o.on = true; o.k = k; o.seed = hash2(n, 5, 73) | 1; const vec3 L = skyDir(s.az, s.up), x = norm(cross(L, fabsf(L.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(x, L); const float a = h01(n, 1, 74) * 2 * PI, r = sqrtf(h01(n, 2, 75)) * s.boltFar * PI / 180; o.at = norm(L * cosf(r) + (x * cosf(a) + y * sinf(a)) * sinf(r)); }
    return o; }
static void packSky(const SkyP& s, float windTo, double time, float (*o)[4]) {
    memset(o, 0, SK_N * 16); auto put = [&](int i, vec3 v, float w) { o[i][0] = v.x; o[i][1] = v.y; o[i][2] = v.z; o[i][3] = w; }; const float R = PI / 180; const vec3 wind = dirFrom(windTo, 0);
    for (int i = 0; i < 3; i++) { const SkyLayer& q = s.l[i]; const vec3 go = (wind * -1.0f + V(0, .18f, 0)) * (float)(time * .0042 * q.speed); put(i * 5, q.air, q.cover); put(i * 5 + 1, q.lit, q.soft); put(i * 5 + 2, q.dark, q.puffy); put(i * 5 + 3, go + V(i * .37f, i * .61f, i * .23f), .45f / tmax(.05f, q.size)); put(i * 5 + 4, V(q.flat_, q.stars, 0), 0); }
    put(15, V(s.topAt * R, tmax(1.0f, s.topSoft) * .5f * R, s.lowAt * R), tmax(1.0f, s.lowSoft) * .5f * R); put(16, skyDir(s.az, s.up), s.glowK); put(17, s.glow, s.glowSize * R);
    for (int i = 0; i < BODIES; i++) { const SkyBody& b = s.b[i]; const int k = 18 + i * 5; const vec3 P = skyDir(b.az + (float)fmod(b.move * time / 60, 360.0), b.up), x = norm(cross(P, fabsf(P.y) > .98f ? V(1, 0, 0) : V(0, 1, 0))), y = cross(x, P); const float a = b.lean * R, f = b.phase * PI; const vec3 side = x * cosf(a) + y * sinf(a);
        put(k, P, b.kind ? sinf(tmin(89.0f, b.size * .5f) * R) : 0); put(k + 1, b.col, (float)b.kind); put(k + 2, b.col2, b.halo); put(k + 3, P * -cosf(f) + side * sinf(f), (float)fmod(time * .012, 2 * PI)); put(k + 4, norm(y * cosf(a * .6f) + x * sinf(a * .6f) - P * .32f), b.ring); }
    const vec3 W = skyDir(s.whAz, s.whUp); put(38, W, s.whirl); put(39, s.whCol, s.whSize * .5f * R); put(40, s.whCore, floorf(s.whArms + .5f)); put(41, V((float)fmod(s.whSpeed * R * time, 2 * PI), s.whTwist, 0), 0);
    const SkyBolt b = boltNow(s, time); put(42, b.at, b.k * s.boltK); put(43, s.boltCol, tmax(3.0f, s.boltSize) * R);
    if (s.falling > 0) { const double gap = 60.0 / s.falling; const i32 n = (i32)floor(time / gap); const float t = (float)(time - n * gap), life = .55f + .6f * h01(n, 1, 81); if (t < life) { const vec3 at = skyDir(h01(n, 2, 82) * 360, 20 + 55 * h01(n, 3, 83)), x = norm(cross(at, V(0, 1, 0))), y = cross(x, at); const float a = -PI * (.15f + .7f * h01(n, 4, 84)); const vec3 go = x * cosf(a) + y * sinf(a); put(44, norm(at + go * (t * .75f)), sinf(PI * t / life)); put(45, go, .16f); } }
    { const float az = s.bandAz * R; const vec3 lean = dirFrom(az, 0); put(46, norm(V(0, cosf(s.bandTilt * R), 0) + lean * sinf(s.bandTilt * R)), s.bandK); put(47, s.band, s.twinkle); }
    put(48, V((float)fmod(s.turn * R * time / 60, 2 * PI), s.edges, 0), 0); }
static vec3 skySun(const SkyP& s) { vec3 d = skyDir(s.az, s.up); d.y = tmax(.18f, d.y); return norm(d); }   // where the light on the ground comes from
