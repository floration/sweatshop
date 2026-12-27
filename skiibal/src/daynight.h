// daynight.h - the clock, where the sun and moon are, what colour the light is, and the lights that come on after dark.
// The sky itself is UniverseBox's (skybake.h); this decides how it lands on the snow. Everything here ends up in g_env.
#pragma once
#include "engine.h"
#include "tune.h"

static float g_dayP = 0;                       // the time: 0 sunrise, 0.25 midday, 0.5 sunset, 0.75 the middle of the night
static float g_sunEl = 40, g_night = 0;        // the sun's height in degrees; how much it is night, 0..1
static float g_lamps = 0;                      // lamps, windows, helmets and gate tape: they come on at dusk, 0..1
static vec3 g_sunDir = { 0, 1, 0 }, g_moonDir = { 0, 1, 0 }, g_keyCol = { 0, 0, 0 };
static void setHour(float h) { g_dayP = (h - 6) / 24; g_dayP -= floorf(g_dayP); }
static float hourNow() { return fmodf(g_dayP * 24 + 6, 24.0f); }

static vec3 keyed(const float (*k)[4], int n, float x) {   // rows of { x, r, g, b }
    if (x <= k[0][0]) return V(k[0][1], k[0][2], k[0][3]);
    for (int i = 1; i < n; i++) if (x <= k[i][0]) { float t = (x - k[i - 1][0]) / (k[i][0] - k[i - 1][0]); return mix(V(k[i - 1][1], k[i - 1][2], k[i - 1][3]), V(k[i][1], k[i][2], k[i][3]), t); }
    return V(k[n - 1][1], k[n - 1][2], k[n - 1][3]);
}
static vec3 dirOf(float azDeg, float elDeg) { float a = azDeg * PI / 180, e = elDeg * PI / 180; return V(sinf(a) * cosf(e), sinf(e), cosf(a) * cosf(e)); }   // azimuth 0 = down the mountain, + to the right

// ---------------------------------------------------------------- lamps, fires and flashes
struct LightReq { vec3 p; float r; vec3 c; float score; };
static std::vector<LightReq> g_lights;
static void addLight(vec3 p, float r, vec3 c) { LightReq l = { p, r, c, 0 }; g_lights.push_back(l); }

static void dayStep(float dt) { if (T_DAYLEN > 0.01f) { g_dayP += dt / (60 * T_DAYLEN); g_dayP -= floorf(g_dayP); } }

// work out this moment's light. Call before drawing anything
static void envBegin(float t) {
    // far north: the sun comes up ahead of you, just left of the way down, goes round behind you, and sets ahead of you just to
    // the right. It lingers near the horizon at both ends, because that's the good part. g_sunEl is its true height, which sets the
    // colours; it's drawn (and lights the snow) a bit higher than that when it's low, like the sky around it (see sky.frag)
    bool day = g_dayP < 0.5f; float h = day ? g_dayP * 2 : g_dayP * 2 - 1, s = powf(sinf(PI * h), 1.4f);
    g_sunEl = day ? 46 * s : -28 * s; float az = day ? -15 - 332 * smooth(0, 1, h) : 13 - 28 * smooth(0, 1, h), shown = g_sunEl > 0 ? 90 * (sqrtf(0.1764f + 2.32f * g_sunEl / 90) - 0.42f) / 1.16f : g_sunEl * 1.8f;
    g_sunDir = dirOf(az, shown); float nh = day ? (h > 0.5f ? 0.0f : 1.0f) : h; g_moonDir = dirOf(-58 + 34 * nh, 15 + 24 * sinf(PI * nh));
    g_night = g_dark = 1 - smooth(-9, 0, g_sunEl);g_lamps = 1 - smooth(-3, 3, g_sunEl);
    // sunlight reddens by as much as UniverseBox says the air takes out of it
    float L = clampf((g_sunEl - LUT_SUN0) / LUT_SUNSTEP, 0, LUT_SUN - 1.001f); int l0 = (int)L; float lf = L - l0; vec3 T; { const float* a = g_lut.sunT[l0]; const float* b = g_lut.sunT[l0 + 1]; const float* r = g_lut.sunT[LUT_SUN - 8];
        auto ch = [&](int k) { return powf(clampf(lerpf(a[k], b[k], lf) / tmax(r[k], 1e-4f), 0, 1), 0.60f); }; T = V(ch(0), ch(1), ch(2)); }
    float sunK = smooth(-1.0f, 2.5f, g_sunEl), moonK = 1 - smooth(-10, -5, g_sunEl); vec3 sunL = cmul(V(1.0f, 0.93f, 0.80f), T) * (0.62f * sunK * lerpf(1.55f, 1.0f, smooth(2, 25, g_sunEl)));
    vec3 moonL = V(0.24f, 0.32f, 0.50f) * (0.62f * moonK * T_NIGHTB); bool moonKey = g_sunEl < -1.2f;
    g_sun = moonKey ? g_moonDir : g_sunDir; g_keyCol = moonKey ? moonL : sunL;
    static const float AMB[][4] = { { -18, 0.085f, 0.115f, 0.215f }, { -10, 0.125f, 0.155f, 0.290f }, { -5, 0.24f, 0.24f, 0.42f }, { 0, 0.36f, 0.33f, 0.50f }, { 6, 0.44f, 0.45f, 0.62f }, { 20, 0.50f, 0.58f, 0.74f } };
    vec3 amb = keyed(AMB, 6, g_sunEl) * lerpf(1, T_NIGHTB, g_night);
    static const float DISC[][4] = { { -3, 1.0f, 0.28f, 0.16f }, { 1, 1.0f, 0.46f, 0.18f }, { 8, 1.0f, 0.70f, 0.38f }, { 25, 1.0f, 0.93f, 0.78f } }; vec3 disc = keyed(DISC, 4, g_sunEl);
    float swell = 0.62f + 0.25f * sinf(t * 0.11f) + 0.13f * sinf(t * 0.29f + 2), au = (1 - smooth(-15, -8, g_sunEl)) * swell * T_AURORA;
    vec3 auL = mix(V(0.05f, 0.21f, 0.11f), V(0.10f, 0.13f, 0.21f), 0.35f + 0.35f * sinf(t * 0.07f + 1)) * au;
    { const float dim = 1 - tmin(0.9f, 0.85f * g_storm + 0.45f * g_smokeK); g_keyCol = g_keyCol * dim; disc = disc * dim; amb = mix(amb, V(amb.y, amb.y, amb.y) * 1.12f, g_storm * 0.7f); }   // the sun doesn't get through a whiteout, and smoke dulls it
    auto put = [](float* d, vec3 v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; }; Env& e = g_env;
    put(e.sun, g_sunDir, g_sunEl); put(e.sunCol, disc, au); put(e.key, g_sun, g_storm); put(e.keyCol, g_keyCol, T_CLOUDS); put(e.amb, amb, g_night); put(e.moon, g_moonDir, moonK);
    put(e.night, V(0.016f, 0.027f, 0.062f) * (g_night * (0.5f + 0.5f * T_NIGHTB)), 1 - smooth(-14, -6, g_sunEl)); put(e.aur, auL, T_HEADLAMP * 0.62f * tmax(g_lamps, 0.8f * g_caveK) * (g_lampOut > 0 ? (g_lampOut < 1 && fmodf(g_lampOut, 0.2f) < 0.1f ? 0.7f : 0.0f) : 1.0f)); e.misc[0] = t; e.misc[3] = g_rangeK; e.misc[1] = -g_dayP * 2 * PI;
    { const float f = g_volcK * (0.75f + 0.25f * sinf(t * 7.3f) * sinf(t * 3.1f)) * (0.35f + 0.65f * g_night); e.aur[0] += 0.150f * f; e.aur[1] += 0.045f * f; e.aur[2] += 0.012f * f; put(e.volc, V(g_volcK, g_volcFlow, g_volcAsh), (float)(g_seed % 97)); }   // an eruption lights the whole slope red
    g_lights.clear();
}
// after drawing: the camera, the lights that matter most from here, and where the sun is on screen for its rays
static void envEnd(const Cam& c) {
    Env& e = g_env; auto put = [](float* d, vec3 v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; };
    float ty = tanf(c.fov * PI / 360), tx = ty * SW / SH; put(e.camR, c.r, tx); put(e.camU, c.u, ty); put(e.camF, c.f, g_smokeK);
    for (auto& l : g_lights) { vec3 d = l.p - c.eye; float n = len(d), side = dot(d, c.f) < -l.r ? 0.0f : 1.0f; l.score = side * (l.c.x + l.c.y + l.c.z) * l.r / (4 + n); }
    int n = (int)tmin(g_lights.size(), (size_t)MAXL); std::partial_sort(g_lights.begin(), g_lights.begin() + n, g_lights.end(), [](const LightReq& a, const LightReq& b) { return a.score > b.score; });
    int k = 0; for (int i = 0; i < n; i++) if (g_lights[i].score > 0) { put(e.lp[k], g_lights[i].p - c.eye, g_lights[i].r); put(e.lc[k], g_lights[i].c, 0); k++; } e.misc[2] = (float)k;
    float z = dot(g_sunDir, c.f); g_bloom.p[1] = T_GLOW; g_bloom.sun[2] = 0;
    if (z > 0.1f) {
        float x = dot(g_sunDir, c.r) / (z * tx) * 0.5f + 0.5f, y = 0.5f - dot(g_sunDir, c.u) / (z * ty) * 0.5f, off = tmax(tmax(-x, x - 1), tmax(-y, y - 1));
        g_bloom.sun[0] = x; g_bloom.sun[1] = y; g_bloom.sun[2] = T_GLOW * 1.5f * smooth(-3, 0, g_sunEl) * lerpf(1.0f, 0.35f, smooth(10, 30, g_sunEl)) * (1 - smooth(0, 0.35f, off));
        g_bloom.sunCol[0] = e.sunCol[0]; g_bloom.sunCol[1] = e.sunCol[1]; g_bloom.sunCol[2] = e.sunCol[2];
    }
}
