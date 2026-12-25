// weather.h - the sky changes its mind every few minutes, and the ground remembers: rain wets the road and then floods the
// low spots, snow settles and builds up, and both take their time to go. The physics reads g_gnd (car.h) and the shaders
// draw the same numbers, so a puddle you can see is a puddle you can aquaplane on. Included by main.cpp.
#pragma once
enum WxKind { WX_CLEAR, WX_CLOUDY, WX_RAIN, WX_STORM, WX_SNOW, WX_FOG, WX_DUST, WX_COUNT };
static const char* WX_NAME[WX_COUNT] = { "CLEAR", "CLOUDY", "RAIN", "STORM", "SNOW", "FOG", "DUST STORM" };
struct Weather { int kind; float left, cloud, rain, snow, fog, dust, flash, boomT, cold; bool forced; };   // cloud, rain, snow, fog, dust: how much of each there is right now, 0..1
static Weather g_wx;
static void wxSet(int kind, float minutes) { g_wx.kind = kind; g_wx.left = minutes * 60; }
static void wxClear() { g_wx = Weather(); g_wx.left = 150; g_gnd = Ground(); }
static void wxJump(int kind, float wet, float snow, float flood) {   // straight there, no waiting (the self test, and joining somebody's trip)
    wxSet(kind, 60); g_wx.cloud = kind == WX_CLEAR ? 0.0f : kind == WX_STORM ? 1.0f : 0.8f; g_wx.rain = kind == WX_RAIN ? 0.6f : kind == WX_STORM ? 1.0f : 0.0f; g_wx.snow = kind == WX_SNOW ? 1.0f : 0.0f; g_wx.fog = kind == WX_FOG ? 1.0f : 0.0f; g_wx.dust = kind == WX_DUST ? 1.0f : 0.0f;
    g_gnd.wet = wet; g_gnd.snow = snow; g_gnd.flood = flood; }
static void wxUpdate(float dt) {
    Weather& w = g_wx; if (cfg.weather == 1 && !w.forced) { if (w.cloud + g_gnd.wet + g_gnd.snow + g_gnd.flood > 0 || w.kind) wxClear(); return; }
    static float bioT; static Bio here; bioT -= dt; if (bioT <= 0) { bioT = 3; here = bioAt(pWX(), pWZ()); w.cold = clampf(here.mount * 1.2f - 0.3f + (0.45f - here.temp) * 1.5f, 0, 1); }
    w.left -= dt;
    if (w.left <= 0 && !w.forced) {   // what comes next follows from what there was: it clouds over before it rains
        float r = rnd(); int k = w.kind;
        if (k == WX_CLEAR) k = r < 0.62f ? WX_CLOUDY : r < 0.85f ? WX_FOG : WX_CLEAR;
        else if (k == WX_CLOUDY) k = r < 0.18f + 0.45f * w.cold ? WX_SNOW : r < 0.72f ? WX_RAIN : WX_CLEAR;
        else if (k == WX_RAIN) k = r < 0.4f ? WX_STORM : r < 0.7f ? WX_CLOUDY : WX_CLEAR;
        else if (k == WX_STORM) k = r < 0.6f ? WX_RAIN : WX_CLOUDY; else k = r < 0.5f ? WX_CLOUDY : WX_CLEAR;
        if (here.desert > 0.6f && k != WX_CLEAR) k = w.kind != WX_DUST && rnd() < 0.4f ? WX_DUST : WX_CLOUDY;   // no rain out here, but the wind picks the sand up
        wxSet(k, k == WX_CLEAR ? rnd(3, 6) : k == WX_STORM ? rnd(1.5f, 3) : rnd(2, 4));
        if (k == WX_DUST) toast("DUST STORM", "you can't see far in it", ORANGE, 0, 3); else if (k == WX_STORM) toast("STORM", "water will stand in the dips: slow down for it", CYAN, 0, 3); else if (k == WX_SNOW) toast("SNOW", "it's starting to settle", WHITE, 0, 3); else if (k == WX_RAIN && w.rain < 0.1f) toast("RAIN", "the road is getting slippery", CYAN, 0, 2.4f);
    }
    bool dry = here.desert > 0.6f; int k = w.kind; auto go = [&](float& v, float to, float sec) { v = approach(v, to, dt / sec); };
    go(w.cloud, k == WX_CLEAR ? 0.0f : k == WX_STORM ? 1.0f : k == WX_FOG ? 0.55f : k == WX_DUST ? 0.25f : 0.8f, 25); go(w.dust, k == WX_DUST && (dry || w.forced) ? 1.0f : 0.0f, 18); go(w.fog, k == WX_FOG ? 1.0f : 0.0f, 25);
    go(w.rain, dry ? 0.0f : k == WX_RAIN ? 0.6f : k == WX_STORM ? 1.0f : 0.0f, 12); go(w.snow, dry ? 0.0f : k == WX_SNOW ? 1.0f : 0.0f, 12);
    Ground& g = g_gnd; float fall = tmax(w.rain, w.snow * 0.25f);
    g.wet = fall > 0.05f ? approach(g.wet, tmin(1.0f, fall * 1.5f), dt / 25) : approach(g.wet, g.snow > 0.05f ? 0.4f : 0.0f, dt / (w.cloud > 0.5f ? 160 : 80));
    g.flood = w.rain > 0.65f ? approach(g.flood, 1, dt / 75) : w.rain > 0.3f ? approach(g.flood, 0.35f, dt / 60) : approach(g.flood, 0, dt / 110);
    g.snow = w.snow > 0.3f ? approach(g.snow, 1, dt * w.snow / 110) : approach(g.snow, 0, dt * (0.4f + w.rain * 2) * (1.2f - w.cold) / 130);
    w.flash = tmax(0.0f, w.flash - dt * 5);
    if (w.rain > 0.85f && rnd() < dt * 0.09f) { w.flash = 1; w.boomT = rnd(0.4f, 2.5f); } if (w.boomT > 0) { w.boomT -= dt; if (w.boomT <= 0) A.ui(S_THUNDER, 0.55f, rnd(0.8f, 1.1f)); }
    // spray off the tyres
    auto spray = [&](const Car& c) { float v = c.speed(); if (v < 11 || !c.wheelsDown) return; float much = tmax(tmax(g.wet * 0.5f, c.puddle * 2), g.snow * 0.7f) * clampf(v / 35, 0, 1); if (rnd() < much * dt * 26) { int i = 2 + (rnd() < 0.5f); vec3 p = c.p + qrot(c.q, c.wheelLocal(i)) - c.up() * 0.35f; spawnPart(0, p, c.v * 0.35f + V(rnd(-1, 1), rnd(0.8f, 2.2f) + c.puddle * 2, rnd(-1, 1)), rnd(0.4f, 0.9f), 0.35f + c.puddle * 0.4f, V(g.snow > 0.3f ? 0.95f : 0.7f, 0, 0)); } };
    spray(g_pc); for (Agent& a : g_ag) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 90) spray(a.car); }
}
// overcast takes the sun away, rain and fog bring the horizon in
static void wxSky() {
    const Weather& w = g_wx; F.wet = g_gnd.wet; F.snow = g_gnd.snow; F.flood = g_gnd.flood; if (w.cloud + w.fog + w.dust <= 0.001f && w.flash <= 0) return;
    float c = clampf(w.cloud, 0, 1); float lum = dot(F.fogCol, V(0.3f, 0.6f, 0.1f)); vec3 grey = V(0.9f, 0.96f, 1.04f) * (lum * lerpf(1, 0.62f, c)); bool noir = noirOn();
    F.fogCol = mix(F.fogCol, grey, c * (noir ? 0.35f : 0.85f)); F.skyTop = mix(F.skyTop, grey * 0.75f, c * (noir ? 0.2f : 0.9f)); F.sunCol = F.sunCol * (1 - 0.8f * c); F.shadowK *= 1 - 0.75f * c; F.amb *= 1 + 0.12f * c; F.clouds = lerpf(F.clouds, 1.6f, c);
    if (w.dust > 0.001f) { vec3 dc = V(0.8f, 0.63f, 0.42f) * (0.25f + lum) * (noir ? 0.5f : 1.0f); F.fogCol = mix(F.fogCol, dc, w.dust * 0.85f); F.skyTop = mix(F.skyTop, dc * 0.9f, w.dust * 0.7f); F.sunCol = F.sunCol * (1 - 0.4f * w.dust); }
    float near_ = tmax(w.rain * 0.55f, w.snow * 0.68f); F.fogD = lerpf(lerpf(lerpf(F.fogD, 170, near_), 95, w.fog), 80, w.dust); if (w.flash > 0) { F.amb += w.flash * 0.9f; F.skyTop += V(0.4f, 0.45f, 0.6f) * w.flash; }
}
static float frand01(int i) { return (hash2(i, 77, 5) >> 8) / 16777216.0f; }
// drops and flakes in a box that travels with the camera, each streak as long as it would be on film
static void wxDraw() {
    if (g_wx.dust > 0.02f) {   // puffs of sand blowing past
        const float B = 48; double ox = g_ox + g_camL.x, oz = g_oz + g_camL.z; auto wrapB = [&](double v) { v = fmod(v, (double)B); return (float)(v < 0 ? v + B : v) - B * 0.5f; }; float lum = tmin(dot(F.fogCol, V(0.3f, 0.6f, 0.1f)) * 1.3f, 1.0f);
        for (int i = 0, n = (int)(160 * g_wx.dust); i < n; i++) {
            float hy = frand01(i * 3 + 7002); vec3 p = V(wrapB(frand01(i * 3 + 7001) * B + g_t * 9.0 - ox), -2 + hy * 6, wrapB(frand01(i * 3 + 7003) * B + g_t * 2.0 - oz)); float s = 0.5f + hy * 0.8f, a = 0.3f * smooth(1.0f, 5.0f, len(p)) * smooth(B * 0.5f, B * 0.35f, tmax(fabsf(p.x), fabsf(p.z)));
            vec3 r = F.r * s, u = F.u * s; u8 m = (u8)(128 + a * 127); const float c0 = lum, c1 = lum * 0.72f;
            for (int k = 0; k < 6; k++) { float a0 = k * PI / 3, a1 = (k + 1) * PI / 3; pushV(F.glow, p, V(0, 1, 0), 1, c0, c1, m); pushV(F.glow, p + r * cosf(a0) + u * sinf(a0), V(0, 1, 0), 0, c0, c1, m); pushV(F.glow, p + r * cosf(a1) + u * sinf(a1), V(0, 1, 0), 0, c0, c1, m); }
        }
    }
    const Weather& w = g_wx; float much = tmax(w.rain, w.snow); if (much < 0.02f) return; bool snow = w.snow > w.rain; const float L = snow ? 22.0f : 16.0f; int n = (int)((snow ? 900 : 700) * much);
    double cx = g_ox + g_camL.x, cz = g_oz + g_camL.z; vec3 vel = snow ? V(1.2f, -1.7f, 0.7f) : V(1.5f, -13, 0.8f); vec3 streak = snow ? V(0, 0, 0) : (vel - g_pc.v) * 0.028f; float sl = len(streak); if (sl > 1.6f) streak = streak * (1.6f / sl);
    auto wrap = [&](double v) { double m = fmod(v, (double)L); return (float)(m < 0 ? m + L : m) - L * 0.5f; }; vec3 col = (F.fogCol * 0.8f + V(0.12f, 0.13f, 0.15f)) * (snow ? 1.2f : 0.55f); u8 m = snow ? 16 : 9; float t = fmodf(g_t, 4096.0f);
    for (int i = 0; i < n; i++) {
        float hx = frand01(i * 3 + 1) * L, hy = frand01(i * 3 + 2) * L, hz = frand01(i * 3 + 3) * L, sway = snow ? sinf(t * 1.3f + i) * 0.5f : 0; vec3 p = V(wrap(hx + vel.x * t + sway - cx), wrap(hy + (double)vel.y * t - g_camL.y), wrap(hz + vel.z * t - cz)); float d = dot(p, F.f); if (d < 0.5f) continue;
        if (snow) { vec3 a = F.r * 0.028f, b = F.u * 0.028f; pushV(F.glow, p - a, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p + b, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p + a, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p - a, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p + a, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p - b, V(0, 1, 0), col.x, col.y, col.z, m); }
        else { vec3 side = cross(streak, p); float q = len(side); if (q < 1e-4f) continue; side = side * (0.006f * tmax(1.0f, d * 0.22f) / q); vec3 e = p + streak; pushV(F.glow, p - side, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, p + side, V(0, 1, 0), col.x, col.y, col.z, m); pushV(F.glow, e, V(0, 1, 0), 0, 0, 0, m); }
    }
}
// how careful a driver has to be: 1 on a dry road, less on a slippery one
static float wxCare() { float m = tyreMu(SF_ROAD, 0, 0, 0); return clampf(sqrtf(m) * (1 - 0.12f * g_gnd.flood) * (1 - 0.15f * g_wx.fog), 0.5f, 1); }
