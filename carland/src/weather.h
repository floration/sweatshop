// weather.h - weather that belongs to the land. Included into main.cpp after police.h.
//
// The world is cut into 3 km weather cells, and every few minutes each cell rolls its weather from its own land: wet
// regions rain more, storms bring lightning and thunder, the mountains and the cold north get snow instead of rain,
// and the desert gets dust storms. Driving from one cell into another, or waiting, blends one weather into the next.
// Rain wets the roads (dark, glossy, puddles that mirror the lamps) and takes grip away; snow settles on the ground.
#pragma once

struct Weather { float rain, snow, dust, cloud, wet, cover, clock, flashT, boltT, thunderT; int kind, shownKind; float kindT; };
static Weather g_wx = { 0, 0, 0, 0, 0, 0, 0, 0, 8, -1, 0, 0, 0 };
enum { WX_CLEAR, WX_CLOUDY, WX_RAIN, WX_STORM, WX_SNOW, WX_DUST };
static const char* WX_NAME[6] = { "CLEAR", "OVERCAST", "RAIN", "THUNDERSTORM", "SNOW", "DUST STORM" };
static const float WX_CELL = 3000, WX_SLOT = 240;   // metres, seconds
static int g_wxForce = -1;   // the self test pins the weather to one kind

// what one cell's weather is in one time slot
static int weatherKind(int cx, int cz, int slot, float& rain, float& snow, float& dust, float& cloud) {
    rain = snow = dust = cloud = 0; double x = (cx + 0.5) * WX_CELL, z = (cz + 0.5) * WX_CELL; Bio b = bioAt(x, z);
    float r = (hash2(cx * 31 + slot * 7, cz * 17 - slot * 3, g_seed + 901) % 1000) / 1000.0f;
    if (b.desert > 0.55f) { if (r < 0.22f) { dust = 1; cloud = 0.25f; return WX_DUST; } return WX_CLEAR; }
    bool cold = b.mount > 0.55f || b.temp < 0.4f; float pWet = 0.14f + clampf((b.moist - 0.42f) * 1.6f, 0.0f, 0.34f);
    if (r < pWet * 0.3f) { cloud = 1; if (cold) { snow = 1; return WX_SNOW; } rain = 1; return WX_STORM; }
    if (r < pWet) { cloud = 0.85f; if (cold) { snow = 0.6f; return WX_SNOW; } rain = 0.55f; return WX_RAIN; }
    if (r < pWet + 0.16f) { cloud = 0.7f; return WX_CLOUDY; }
    cloud = r > 0.8f ? 0.15f : 0; return WX_CLEAR;
}
static void weatherUpdate(float dt, double x, double z) {
    g_wx.clock += dt; float tr = 0, ts = 0, td = 0, tc = 0; int kind = WX_CLEAR;
    if (!cfg.weather && !g_shots) kind = weatherKind((int)floor(x / WX_CELL), (int)floor(z / WX_CELL), (int)(g_wx.clock / WX_SLOT) + (int)(SV.driven / 20000), tr, ts, td, tc);
    float k = 1 - expf(-dt / 18.0f);   // weather drifts in over twenty seconds or so
    if (g_wxForce >= 0) { kind = g_wxForce; tr = kind == WX_STORM ? 1.0f : kind == WX_RAIN ? 0.55f : 0; ts = kind == WX_SNOW ? 1.0f : 0; td = kind == WX_DUST ? 1.0f : 0; tc = kind == WX_CLEAR ? 0 : kind == WX_DUST ? 0.25f : kind == WX_CLOUDY ? 0.7f : 1.0f; k = 1;
        g_wx.wet = tr > 0 ? 1.0f : 0; g_wx.cover = ts > 0 ? 0.85f : 0; }
    g_wx.rain += (tr - g_wx.rain) * k; g_wx.snow += (ts - g_wx.snow) * k; g_wx.dust += (td - g_wx.dust) * k; g_wx.cloud += (tc - g_wx.cloud) * k;
    // the ground gets wet fast and dries slowly; snow settles slowly and melts slower
    g_wx.wet = approach(g_wx.wet, g_wx.rain > 0.05f ? tmin(1.0f, g_wx.rain * 1.6f) : 0.0f, dt * (g_wx.rain > 0.05f ? 1 / 20.0f : 1 / 120.0f));
    g_wx.cover = approach(g_wx.cover, g_wx.snow > 0.05f ? tmin(0.85f, g_wx.snow * 1.2f) : 0.0f, dt * (g_wx.snow > 0.05f ? 1 / 40.0f : 1 / 200.0f));
    g_wxGrip = 1 - 0.16f * g_wx.wet - 0.18f * g_wx.cover;
    // lightning, then the thunder a moment later
    g_wx.flashT = tmax(0.0f, g_wx.flashT - dt);
    if (g_wx.rain > 0.75f && g_wx.cloud > 0.9f) { g_wx.boltT -= dt; if (g_wx.boltT <= 0) { g_wx.boltT = rnd(7, 20); g_wx.flashT = 0.4f; g_wx.thunderT = rnd(0.4f, 3.0f); } }
    if (g_wx.thunderT > 0) { g_wx.thunderT -= dt; if (g_wx.thunderT <= 0) { A.ui(S_THUNDER, 0.55f, rnd(0.8f, 1.1f)); g_wx.thunderT = -1; } }
    // tell the player when the weather turns
    g_wx.kind = g_wx.dust > 0.5f ? WX_DUST : g_wx.snow > 0.3f ? WX_SNOW : g_wx.rain > 0.75f && g_wx.cloud > 0.9f ? WX_STORM : g_wx.rain > 0.3f ? WX_RAIN : g_wx.cloud > 0.5f ? WX_CLOUDY : WX_CLEAR;
    if (g_wx.kind != g_wx.shownKind) { g_wx.kindT += dt; if (g_wx.kindT > 3) { int was = g_wx.shownKind; g_wx.shownKind = g_wx.kind; g_wx.kindT = 0; if (g_state != ST_DRIVE) was = -1;
        if (was < 0) {} else if (g_wx.kind == WX_RAIN && was != WX_STORM) toast("RAIN", "wet roads: less grip", CYAN, 0, 2.4f); else if (g_wx.kind == WX_STORM) toast("THUNDERSTORM", "wet roads: less grip", CYAN, 0, 2.4f);
        else if (g_wx.kind == WX_SNOW) toast("SNOW", "slippery: take it easy", WHITE, 0, 2.4f); else if (g_wx.kind == WX_DUST) toast("DUST STORM", "you can't see far", ORANGE, 0, 2.4f);
        else if (g_wx.kind == WX_CLEAR && (was == WX_RAIN || was == WX_STORM || was == WX_SNOW || was == WX_DUST)) toast("CLEARING UP", "", GREY, 0, 2.0f); } }
    else g_wx.kindT = 0;
    (void)kind;
}
// the sky, the light and the haze
static void weatherSky() {
    float c = g_wx.cloud, dust = g_wx.dust; if (c < 0.001f && dust < 0.001f && g_wx.wet < 0.001f && g_wx.cover < 0.001f && g_wx.flashT <= 0) { F.wet = F.snowK = 0; return; }
    F.clouds = F.clouds + c * 0.9f;
    float lum = (F.fogCol.x + F.fogCol.y + F.fogCol.z) / 3; vec3 grey = V(lum, lum, lum * 1.05f) * 0.82f;
    F.fogCol = mix(F.fogCol, grey, c * 0.65f); F.skyTop = mix(F.skyTop, grey * 0.8f, c * 0.6f);
    F.sunCol = F.sunCol * (1 - 0.7f * c); F.shadowK *= 1 - 0.85f * c; F.amb *= 1 + 0.2f * c; F.sat *= 1 - 0.2f * c;
    if (dust > 0.001f) { vec3 dc = V(0.8f, 0.63f, 0.42f) * (0.25f + 0.75f * lum / 0.75f); F.fogCol = mix(F.fogCol, dc, dust * 0.85f); F.skyTop = mix(F.skyTop, dc * 0.9f, dust * 0.7f); F.sunCol = F.sunCol * (1 - 0.4f * dust); }
    F.fogD *= 1 - 0.5f * g_wx.rain - 0.6f * g_wx.snow - 0.8f * dust;
    F.wet = g_wx.wet; F.snowK = g_wx.cover;
    if (g_wx.flashT > 0) { float f = g_wx.flashT / 0.4f; F.flash = tmax(F.flash, (fmodf(g_wx.flashT * 20, 3.0f) < 1.6f ? 0.55f : 0.2f) * f); F.flashCol = V(0.8f, 0.85f, 1.0f); }
}
// rain streaks, snowflakes and blown dust in a box around the camera (fixed to the world, so they stream past)
static void weatherParticles() {
    double cwx = g_ox + g_camL.x, cwz = g_oz + g_camL.z; const float B = 48;
    auto wrapRel = [&](float h, double c) { double v = h * B - c; v = fmod(v, (double)B); if (v < 0) v += B; return (float)(v - B / 2); };
    float day = clampf(F.amb * 1.4f, 0.12f, 1.0f);
    int nr = (int)(650 * g_wx.rain);
    for (int i = 0; i < nr; i++) {
        float hx = hashf(i, 1, 77), hz = hashf(i, 2, 77), hy = hashf(i, 3, 77); vec3 p = V(wrapRel(hx, cwx), 0, wrapRel(hz, cwz));
        float fall = fmodf(g_t * 13.0f + hy * 24.0f, 24.0f); p.y = 14 - fall; vec3 d = V(0.12f, -1, 0.05f) * 0.9f; vec3 a = p, b = p + d;
        vec3 side = cross(norm(d), norm(p)); float sl = len(side); if (sl < 1e-3f) continue; side = side * (0.012f / sl);
        vec3 col = V(0.6f, 0.65f, 0.75f) * day; u8 m = 3;
        pushV(F.glow, a - side, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, a + side, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b + side, V(0, 1, 0), 0, 0, 0, m);
        pushV(F.glow, a - side, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, b + side, V(0, 1, 0), 0, 0, 0, m); pushV(F.glow, b - side, V(0, 1, 0), 0, 0, 0, m);
    }
    int ns = (int)(500 * g_wx.snow);
    for (int i = 0; i < ns; i++) {
        float hx = hashf(i, 4, 77), hz = hashf(i, 5, 77), hy = hashf(i, 6, 77); float fall = fmodf(g_t * 1.7f + hy * 20.0f, 20.0f);
        vec3 p = V(wrapRel(hx, cwx) + sinf(g_t * 1.3f + i) * 0.4f, 10 - fall, wrapRel(hz, cwz) + cosf(g_t * 1.1f + i * 0.7f) * 0.4f);
        vec3 r = F.r * 0.05f, u = F.u * 0.05f; u8 m = 128 + 110;
        pushV(F.glow, p - r - u, V(0, 1, 0), 1, 0.97f, 0, m); pushV(F.glow, p + r - u, V(0, 1, 0), 1, 0.97f, 0, m); pushV(F.glow, p + r + u, V(0, 1, 0), 1, 0.97f, 0, m);
        pushV(F.glow, p - r - u, V(0, 1, 0), 1, 0.97f, 0, m); pushV(F.glow, p + r + u, V(0, 1, 0), 1, 0.97f, 0, m); pushV(F.glow, p - r + u, V(0, 1, 0), 1, 0.97f, 0, m);
    }
    int nd = (int)(160 * g_wx.dust);
    for (int i = 0; i < nd; i++) {
        float hx = hashf(i, 7, 77), hz = hashf(i, 8, 77), hy = hashf(i, 9, 77); float blow = fmodf(g_t * 9.0f + hx * B, B);
        vec3 p = V(wrapRel(fmodf(hx + blow / B, 1.0f), cwx), -2 + hy * 6, wrapRel(hz, cwz)); float s = 0.5f + hy * 0.8f;
        vec3 r = F.r * s, u = F.u * s; u8 m = 128 + 40;
        pushV(F.glow, p, V(0, 1, 0), 1, 0.7f, 1, m); pushV(F.glow, p - r - u, V(0, 1, 0), 0, 0.7f, 1, m); pushV(F.glow, p + r - u, V(0, 1, 0), 0, 0.7f, 1, m);
        pushV(F.glow, p, V(0, 1, 0), 1, 0.7f, 1, m); pushV(F.glow, p + r + u, V(0, 1, 0), 0, 0.7f, 1, m); pushV(F.glow, p - r + u, V(0, 1, 0), 0, 0.7f, 1, m);
    }
}
