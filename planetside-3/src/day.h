// day.h - the clock and the weather. A day is 24 minutes long, one minute for an hour. The colors of every sky are those of ggscapes: ten of them made
// out of three, blended from hour to hour and into the weather that a land has. The same clock gives the same sky, so nothing of it has to be saved.
#pragma once
#include "world.h"

enum { W_CLEAR, W_PUFFS, W_WISPS, W_RIPPLES, W_BLANKET, W_FOG, W_RAIN, W_STORM, W_SNOW, W_BLIZZARD, W_DUST, W_ASH, W_KINDS };
enum { FALL_NONE, FALL_RAIN, FALL_SNOW, FALL_DUST, FALL_ASH };
struct Weather {
    const char* name;
    u32 top, hor, sun;  // as in ggscapes' list of skies
    float own;          // how much of these colors comes through, against the hour's own
    int cloud;          // 0 none, 1 puffs, 2 towers, 3 wisps, 4 ripples, 5 a blanket
    float amount, level, thick, shade, fog, wet, fall, gloom, light;
    int what;
};
static const Weather WEATHER[W_KINDS] = {
    { "CLEAR", 0x3a7fd6, 0xcfe6f6, 0xfff4d8, 0, 3, .15f, 1500, 0, 0, .05f, 0, 0, 0, 1, FALL_NONE },
    { "FAIR", 0x3a7fd6, 0xcfe6f6, 0xfff4d8, 0, 1, .42f, 700, 420, .55f, .05f, 0, 0, 0, 1, FALL_NONE },
    { "HIGH CLOUD", 0x4a86cc, 0xdce8f0, 0xfff0d4, .2f, 3, .75f, 1500, 0, .12f, .06f, 0, 0, 0, .95f, FALL_NONE },
    { "MACKEREL SKY", 0x3a5a9c, 0xf4a878, 0xffc488, .15f, 4, .8f, 1200, 0, .25f, .06f, 0, 0, 0, .95f, FALL_NONE },
    { "OVERCAST", 0x6a7884, 0xa8b2b6, 0xe6e8e4, .85f, 5, .92f, 620, 0, .35f, .10f, 0, 0, .8f, .40f, FALL_NONE },
    { "FOG", 0x7c9cc4, 0xd8d4cc, 0xffe0b4, .6f, 5, .6f, 700, 0, .2f, .50f, .15f, 0, .6f, .50f, FALL_NONE },
    { "RAIN", 0x6a7884, 0xa8b2b6, 0xe6e8e4, .9f, 5, 1, 520, 0, .3f, .20f, 1, .7f, .95f, .30f, FALL_RAIN },
    { "THUNDERSTORM", 0x44505e, 0x8a959c, 0xdfe2de, .95f, 2, .86f, 480, 900, .5f, .22f, 1, 1, 1, .22f, FALL_RAIN },
    { "SNOWFALL", 0x8fa2b8, 0xdce4ea, 0xfff4e4, .8f, 5, .9f, 560, 0, .3f, .24f, 0, .55f, .8f, .45f, FALL_SNOW },
    { "BLIZZARD", 0xa4b0bc, 0xd4dce2, 0xf4f4f0, .95f, 5, 1, 420, 0, .2f, .58f, 0, 1, 1, .32f, FALL_SNOW },
    { "DUST STORM", 0x8a7258, 0xbfa280, 0xf0d8b4, .92f, 5, .7f, 500, 0, .2f, .55f, 0, 1, .8f, .42f, FALL_DUST },
    { "ASHFALL", 0x3a2824, 0x9c4c34, 0xff9050, .8f, 5, .85f, 650, 0, .3f, .26f, 0, .6f, .7f, .45f, FALL_ASH },
};
struct Sky {
    float pal[10][4], wx[4][4];
    vec3 sun, sunCol;
    float hour = 12, night = 0, fall = 0, wind = 1, sight = 1, flash = 0, dim = 1, disc = 1, moon = 0; // sight: how far soldiers see, against a clear day; dim: how bright smoke is
    int what = 0, now = 0;
};
namespace day {
static const float LONG = 1440; // seconds
static vec3 rgb(u32 c) { return V((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f); }
struct Pal { vec3 c[10]; };
static Pal made(vec3 t, vec3 h, vec3 s) { // ten colors out of three, as worlds.h of ggscapes does it
    const float l = clampf(h.x * .3f + h.y * .59f + h.z * .11f, 0, 1), bright = lerpf(.45f, .80f, smooth(.1f, .7f, l)), dim = lerpf(1, .72f, smooth(.4f, .9f, l)), dark = 1 - smooth(0, .3f, l);
    return { { h, mix(h, s, .45f), t, mix(h, t, .3f) * .85f, mix(s, V(1, 1, 1), .4f), mix(t, h, .55f) * .8f, mix(h, V(1, 1, 1), .35f * l + .1f), s * bright, mix(h, V(.6f, .52f, .46f), .4f) * ((.35f + .5f * l) * dim), mix(t, h, .35f) * ((.25f + .45f * l) * dim) + V(.03f, .04f, .05f) + V(.13f, .10f, .18f) * dark } };
}
static int segment(int map, int k) { // which weather this stretch of the clock has, on this map
    static const struct { int w; float share; } T[LANDS][8] = {
        { { W_CLEAR, 2 }, { W_PUFFS, 2.5f }, { W_WISPS, 2 }, { W_RIPPLES, 1.5f }, { W_DUST, 2.2f }, { W_BLANKET, .5f }, { W_STORM, .5f }, { -1, 0 } },
        { { W_PUFFS, 3 }, { W_RAIN, 2.6f }, { W_STORM, 1.3f }, { W_FOG, 1.3f }, { W_CLEAR, .8f }, { W_BLANKET, 1 }, { W_WISPS, 1 }, { -1, 0 } },
        { { W_SNOW, 2.8f }, { W_BLIZZARD, 1.2f }, { W_FOG, 1.5f }, { W_PUFFS, 1.5f }, { W_CLEAR, 1.5f }, { W_BLANKET, 1 }, { W_WISPS, 1 }, { -1, 0 } },
        { { W_ASH, 3 }, { W_STORM, 1 }, { W_BLANKET, 1.5f }, { W_WISPS, 1.2f }, { W_PUFFS, 1.2f }, { W_RIPPLES, 1 }, { W_FOG, .6f }, { -1, 0 } },
    };
    const auto& L = T[MAPDEF[map].land];
    float all = 0;
    for (const auto& e : L) all += e.share;
    float x = (hash2(k, map, 311) & 0xffff) / 65536.0f * all;
    for (const auto& e : L)
        if ((x -= e.share) < 0) return e.w;
    return W_CLEAR;
}
// the sky at this moment of the war's clock. fixed: a weather to show, -1 what the map has; level: how high the ground is
static Sky at(double clock, int map, float level, float time, int fixed = -1) {
    Sky o;
    const float hour = (float)(fmod(clock, LONG) / LONG * 24);
    o.hour = hour;
    // ---- the hours
    static const struct { float h; u32 top, hor, sun; float night; } H[] = {
        { 0, 0x0b1430, 0x22355c, 0xb8ccec, 1 }, { 4.5f, 0x0b1430, 0x22355c, 0xb8ccec, 1 }, { 5.5f, 0x223a70, 0x9a6a78, 0xffa880, .55f }, { 6.3f, 0x3a5a9c, 0xf4a878, 0xffc488, .1f }, { 7.8f, 0x4a80c0, 0xf2dcc0, 0xffdca4, 0 },
        { 10, 0x3a7fd6, 0xcfe6f6, 0xfff4d8, 0 }, { 15.5f, 0x3a7fd6, 0xcfe6f6, 0xfff4d8, 0 }, { 17.2f, 0x4a80c0, 0xf2dcc0, 0xffdca4, 0 }, { 18.3f, 0x3a5a9c, 0xf4a878, 0xffc488, .05f }, { 19.1f, 0x2a3468, 0xb8605c, 0xff9868, .45f }, { 20.2f, 0x0b1430, 0x22355c, 0xb8ccec, 1 }, { 24, 0x0b1430, 0x22355c, 0xb8ccec, 1 },
    };
    int i = 0;
    while (hour > H[i + 1].h) i++;
    const float t = smooth(H[i].h, H[i + 1].h, hour);
    vec3 top = mix(rgb(H[i].top), rgb(H[i + 1].top), t), hor = mix(rgb(H[i].hor), rgb(H[i + 1].hor), t), sunc = mix(rgb(H[i].sun), rgb(H[i + 1].sun), t);
    o.night = lerpf(H[i].night, H[i + 1].night, t);
    const int land = MAPDEF[map].land;
    if (land == LAND_ASH) top = mix(top, rgb(0x3a2824) * (1 - .7f * o.night), .45f), hor = mix(hor, rgb(0xb8705a) * (1 - .8f * o.night), .45f), sunc = mix(sunc, rgb(0xffa070), .4f * (1 - o.night));
    if (land == LAND_DESERT) hor = mix(hor, rgb(0xe8c8a0) * (1 - .8f * o.night), .22f);
    // ---- the weather: two minutes and a half of each, half a minute to change
    const double SPAN = 150;
    const int k = (int)floor(clock / SPAN);
    const float in = (float)(clock - k * SPAN), b = smooth(0, 30, in);
    const int w0 = fixed >= 0 ? fixed : segment(map, k - 1), w1 = fixed >= 0 ? fixed : segment(map, k);
    const Weather &A = WEATHER[w0], &B = WEATHER[w1], &C = b < .5f ? A : B;
    auto L = [&](float Weather::*f) { return lerpf(A.*f, B.*f, b); };
    o.now = b < .5f ? w0 : w1;
    // bad weather at night is a dark one
    const float dayk = 1 - .88f * o.night, own = L(&Weather::own);
    vec3 wt = mix(rgb(A.top), rgb(B.top), b), wh = mix(rgb(A.hor), rgb(B.hor), b), ws = mix(rgb(A.sun), rgb(B.sun), b);
    const vec3 blue = mix(V(1, 1, 1), V(.75f, .88f, 1.25f), o.night);
    const float low = smooth(.05f, .5f, 1 - o.night) * .85f + .15f; // dusk is darker under clouds as well
    top = mix(top, wt * blue * (dayk * lerpf(.5f, 1, low)), own), hor = mix(hor, wh * blue * (dayk * lerpf(.5f, 1, low)), own), sunc = mix(sunc, ws, own * (1 - o.night));
    const Pal p = made(top, hor, sunc);
    for (int c = 0; c < 10; c++) { // ggscapes works in what the screen shows, this game in light
        const float gain = c == 8 ? 1.0f : c == 9 ? 1.45f : c == 7 ? 1.0f : 1.30f;
        o.pal[c][0] = powf(clampf(p.c[c].x, 0, 1.5f), 2.2f) * gain, o.pal[c][1] = powf(clampf(p.c[c].y, 0, 1.5f), 2.2f) * gain, o.pal[c][2] = powf(clampf(p.c[c].z, 0, 1.5f), 2.2f) * gain, o.pal[c][3] = 0;
    }
    // ---- sun and moon: up from 5:45 to 18:45
    const float up = (hour - 5.75f) / 13 * PI;
    vec3 s = norm(V(cosf(up) * .92f, sinf(up), .42f));
    const bool moon = hour < 5.60f || hour > 18.90f;
    if (moon) {
        const float m = (hour > 12 ? hour - 18.9f : hour + 5.1f) / 10.7f * PI;
        s = norm(V(cosf(m) * .8f, .28f + .75f * sinf(m), -.45f));
    }
    const float light = lerpf(A.light, B.light, b), gloom = L(&Weather::gloom);
    float strong;
    if (moon) strong = smooth(0, .8f, fminf(fabsf(hour - 18.9f), fabsf(hour - 5.6f)));
    else strong = smooth(.0f, .16f, s.y);
    if (s.y < .06f) s = norm(V(s.x, .06f, s.z)); // flat light makes endless shadows
    o.sun = s;
    const vec3 sl = V(powf(p.c[7].x, 2.2f), powf(p.c[7].y, 2.2f), powf(p.c[7].z, 2.2f));
    const float pk = tmax(sl.x, tmax(sl.y, sl.z));
    o.sunCol = moon ? V(.20f, .27f, .42f) * (strong * lerpf(.60f, 1, light)) : sl * (1 / tmax(pk, .01f) * 1.50f * strong * light);
    o.pal[9][0] += .010f * o.night, o.pal[9][1] += .016f * o.night, o.pal[9][2] += .030f * o.night; // never so dark that the war stops
    o.pal[8][0] += .012f * o.night, o.pal[8][1] += .014f * o.night, o.pal[8][2] += .020f * o.night;
    const float murk = own * o.night; // a storm or ash at night takes the moon away: some of it comes back from everywhere, and the clouds stay visible
    for (int c = 0; c < 10; c++) { const float k = c >= 8 ? .075f : c == 7 ? 0 : .018f; o.pal[c][0] += k * .70f * murk, o.pal[c][1] += k * .90f * murk, o.pal[c][2] += k * 1.5f * murk; }
    // ---- what it does
    const float change = fabsf(b * 2 - 1);
    o.what = C.what, o.fall = C.fall * (w0 == w1 ? 1 : change);
    o.wind = w1 == W_BLIZZARD || w1 == W_DUST || w1 == W_STORM ? lerpf(1, 2.6f, b) : w0 == W_BLIZZARD || w0 == W_DUST || w0 == W_STORM ? lerpf(2.6f, 1, b) : 1;
    if (o.now == W_STORM) { // lightning
        const int sl_ = (int)floorf(time / 5.5f);
        const float off = (hash2(sl_, map, 77) & 1023) / 1023.0f * 4.5f, q = time - sl_ * 5.5f - off;
        if (q > 0 && q < .5f) o.flash = expf(-q * 11) * (q < .08f || q > .13f ? 1.0f : .15f);
    }
    const bool after = w0 == W_RAIN || w0 == W_STORM;
    const float clears = after && B.what != FALL_RAIN && !moon ? smooth(10, 35, in) * smooth(95, 60, in) * smooth(.9f, .4f, s.y) : 0;
    const float aur = (land == LAND_SNOW ? 1.0f : 0.0f) * smooth(.7f, 1, o.night) * (1 - gloom);
    const float fog = L(&Weather::fog) + .10f * smooth(4.5f, 6.3f, hour) * smooth(8.5f, 6.5f, hour) * (land == LAND_FOREST ? 1.6f : .7f);
    float* w = &o.wx[0][0];
    const float snow = land == LAND_SNOW ? .62f + .25f * (o.what == FALL_SNOW ? o.fall : 0) : 0, amount = w0 == w1 || A.cloud == B.cloud ? L(&Weather::amount) : C.amount * change;
    const float V_[16] = { (float)C.cloud, C.thick, C.shade * (w0 == w1 ? 1 : change), snow, fog, level, L(&Weather::wet), o.what == FALL_RAIN ? o.fall : 0, clears, aur, o.flash, gloom, amount, level + C.level, o.night, o.wind };
    memcpy(w, V_, sizeof V_);
    static const vec3 DUST[LANDS] = { { .36f, .27f, .19f }, { .17f, .15f, .10f }, { .42f, .44f, .48f }, { .12f, .115f, .11f } }; // what settles on things in this land
    o.pal[0][3] = DUST[land].x, o.pal[1][3] = DUST[land].y, o.pal[2][3] = DUST[land].z;
    o.disc = 1 - gloom, o.moon = moon;
    o.sight = clampf((1 - .45f * o.night) * (1 - .55f * smooth(.2f, .6f, fog)), .3f, 1);
    o.dim = clampf((o.pal[9][0] + o.pal[9][1] + o.pal[9][2]) * .9f + (o.sunCol.x + o.sunCol.y + o.sunCol.z) * .13f, .05f, 1);
    return o;
}
static const char* partOf(float h) { return h < 5 ? "NIGHT" : h < 8 ? "DAWN" : h < 17 ? "DAY" : h < 20 ? "DUSK" : "NIGHT"; }
}
