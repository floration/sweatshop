#pragma once
// The second sky of the archipelago: everything of the red one that fits (streaks, clouds, bats, embers), in ten greens, but
// with a turning vortex in place of the moon and broken pieces of land floating in front of it. Part of sky.h.
static const uint32_t VORTEX_PAL[10] = { RAW(0x020d0c), RAW(0x041512), RAW(0x061f1a), RAW(0x083020), RAW(0x0b4426), RAW(0x126a2c), RAW(0x1e9434), RAW(0x35c23c), RAW(0x62f04a), RAW(0xe8ffd8) };
static const int SKIES = 2, VX = 404, VY = 104, VRX = 262, VRY = 158;
static const char* const SKY_NAME[SKIES] = { "Blood moon", "Green vortex" };

static u8 g_vortBack[SBH][SBW]; static short g_vortA[2 * VRY][2 * VRX], g_vortL[2 * VRY][2 * VRX]; static float g_vortR[2 * VRY][2 * VRX], g_sine[1024];
static void makeVortex() {
    for (int i = 0; i < 1024; i++) g_sine[i] = sinf(i * TAU / 1024);
    for (int y = 0; y < SBH; y++) for (int x = 0; x < SBW; x++) {   // dark overhead, a sick glow low down and around the vortex, and bent rays
        float yy = y - 30.f, dx = x - (float)VX, dy = (yy - VY) * 1.35f, d = sqrtf(dx * dx + dy * dy) + 1, a = atan2f(dy, dx) + logf(d) * 1.15f, v = .2f + 4.3f * powf(tclamp(yy / 260, 0.f, 1.f), 1.4f);
        float ray = vnoise(cosf(a) * 3 + 20, sinf(a) * 3 + 20, 93) * .6f + vnoise(cosf(a) * 8 + 40, sinf(a) * 8 + 40, 94) * .4f; v += 3.0f * expf(-d / 120) + smooth01(.50f, .57f, ray) * 1.05f * tclamp(1 - d / 520, 0.f, 1.f) * smooth01(60, 150, d) + (fbm(x / 120.f, y / 40.f, 19) - .5f) * 1.3f;
        g_vortBack[y][x] = (u8)tclamp(skyDither(tmin(v, 5.6f), x, y, 1.0f), 0, 7);
    }
    for (int j = 0; j < 2 * VRY; j++) for (int i = 0; i < 2 * VRX; i++) {   // seen at an angle: squashed and tilted
        float p = i - VRX + .5f, q = j - VRY + .5f, u = p * cosf(.16f) - q * sinf(.16f), v = (p * sinf(.16f) + q * cosf(.16f)) * 1.72f, r = sqrtf(u * u + v * v);
        g_vortA[j][i] = (short)((int)(atan2f(v, u) / TAU * 1024 + 2048) & 1023); g_vortL[j][i] = (short)(logf(r + 6) * 256); g_vortR[j][i] = r;
    }
}
static int drawVortex(int cx, int cy, float time) {   // returns how many of its brightest pixels there are
    int white = 0, t1 = (int)(time * 74), t2 = (int)(time * 190), in = (int)(time * 26); static float glow[300], fade[300]; if (!glow[0]) for (int i = 0; i < 300; i++) { glow[i] = 1.3f + 6.4f * expf(-i / 62.f); fade[i] = 1 - smooth01(95, 250, (float)i); }
    for (int j = tmax(0, VRY - cy); j < 2 * VRY && j + cy - VRY < H; j++) { u32* o = &FB[(j + cy - VRY) * W]; for (int i = tmax(0, VRX - cx); i < 2 * VRX && i + cx - VRX < W; i++) {
        float r = g_vortR[j][i]; if (r >= 250) continue; int a = g_vortA[j][i], l = g_vortL[j][i], s = a + l * 5 / 2;   // s is constant along an arm
        int n0 = g_cloud[(l + in) & DM][(s - t1) & DM]; float n = (n0 - 128) / 255.f, lit = (n0 - g_cloud[(l + in) & DM][(s - t1 + 14) & DM]) / 255.f, f = (g_cloud[(l * 2 + in * 3) & DM][(s * 3 - t2) & DM] - 128) / 255.f, b = bayer8(i, j) / 64.f;
        if (fade[(int)r] + n * .9f * (r > 60) < .06f + b * .8f) continue;
        float v = glow[(int)r] + g_sine[(s * 3 - t1 * 3) & 1023] * 1.25f + n * 4.2f + lit * 5 + f * 1.6f; int k = tclamp((int)floorf(v + b), 0, 8);
        float e = r + n * 7; if (e < 13) k = 0; else if (e < 18) { k = 9; white++; } else if (e < 21) k = 8;   // the eye of it
        o[i + cx - VRX] = VORTEX_PAL[k];
    } }
    return white;
}

// The floating land: flat shapes with a few cracks. Their edges are marked by the way they face, and the ones that face the vortex light up
enum { ED_R = 20, ED_L, ED_U, ED_D };
struct Floe { int w, h, cx, cy; std::vector<u8> p; float x, y, par, ph; bool far_; }; static std::vector<Floe> g_floe;
static void makeFloes() {
    struct Want { float x, y, half, deep, par; int top; }; static const Want WANT[] = {   // top: 1 a church, 2 a huge tree, 3 crosses, 0 nothing. The far ones first
        { 70, 84, 24, 34, .070f, 0 }, { 470, 60, 32, 40, .075f, 3 }, { 800, 104, 27, 36, .070f, 0 }, { 1090, 72, 36, 48, .078f, 3 }, { 300, 176, 84, 92, .155f, 1 }, { 940, 158, 70, 84, .150f, 2 } };
    uint32_t q = 9241; for (int i = 0; i < 6; i++) xrand(q); int id = 0;
    for (auto& k : WANT) {
        Strip s; const int SH = 300, MX = 640, MY = 150; s.init(SH); bool far_ = k.par < .1f; int body = far_ ? 3 : 1; id++;
        for (int i = (int)-k.half; i <= (int)k.half; i++) {
            float u = i / k.half, flat = far_ ? .5f : .72f, rise = fabsf(u) < flat ? 0 : (fabsf(u) - flat) / (1 - flat); int x = MX + i, top = MY + (int)(rise * rise * k.deep * .20f + (vnoise(x / 5.f, id * 7.f, 31) - .5f) * (fabsf(u) < flat && k.top == 1 ? 2 : 6));
            float hang = powf(tmax(0.f, 1 - powf(fabsf(u), 1.5f)), .8f) * (.42f + .58f * vnoise(x / 9.f, id * 5.f, 33)) + (vnoise(x / 3.2f, id * 3.f, 35) - .5f) * .22f; int low = MY + 3 + (int)(tmax(0.f, hang) * k.deep);
            for (int y = top; y <= low; y++) { float split = vnoise(x / 4.f + (y - MY) * .05f, y / 19.f, 37 + id), face = vnoise(x / 11.f, y / 13.f, 39 + id); s.set(x, y, tmax(0, skyDither(body + (face > .6f ? .8f : 0) - (split < .33f ? 1.f : 0), x, y, .5f))); }
        }
        for (int c = 0; c < (far_ ? 4 : 9); c++) {   // crumbs that broke off and hang around it
            float a = frange(q, .1f, PI - .1f), d = frange(q, 1.05f, 1.35f), r = frange(q, 1.2f, far_ ? 2.6f : 4.6f); int cx = MX + (int)(cosf(a) * k.half * d), cy = MY + 6 + (int)(sinf(a) * k.deep * d);
            for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) if (fabsf((float)i) * .8f + fabsf((float)j) * (j > 0 ? .6f : 1.3f) + (hash2(cx + i, cy + j) & 1) * .5f < r) s.set(cx + i, cy + j, body);
        }
        if (k.top == 1) cathedral(s, MX, MY + 2); else if (k.top == 2) hugeTree(s, MX - 8, MY + 4, .80f); else if (k.top == 3) for (int c = -1; c <= 1; c++) { int x = MX + c * 9 + (c ? 0 : 2), h = 9 + (c + id & 1) * 4; skyBox(s, x, MY - h, 1 + (c == 0), h + 5, body, body); skyBox(s, x - 2, MY - h + 3, 5 + (c == 0), 1, body, body); }
        int x0 = SKP, x1 = 0, y0 = SH, y1 = 0; for (int y = 0; y < SH; y++) for (int x = 0; x < SKP; x++) if (s.get(x, y) != 255) { x0 = tmin(x0, x); x1 = tmax(x1, x); y0 = tmin(y0, y); y1 = tmax(y1, y); }
        Floe f; f.w = x1 - x0 + 1; f.h = y1 - y0 + 1; f.cx = MX - x0; f.cy = MY - y0; f.x = k.x; f.y = k.y; f.par = k.par; f.ph = id * 2.1f; f.far_ = far_; f.p.resize(f.w * f.h);
        for (int y = 0; y < f.h; y++) for (int x = 0; x < f.w; x++) {
            int X = x + x0, Y = y + y0, v = s.get(X, Y); if (v != 255 && (hash2(X / 2, Y / 2) & 7)) { if (s.get(X + 1, Y) == 255) v = ED_R; else if (s.get(X - 1, Y) == 255) v = ED_L; else if (s.get(X, Y - 1) == 255) v = ED_U; else if (s.get(X, Y + 1) == 255) v = ED_D; }
            f.p[y * f.w + x] = (u8)v;
        }
        g_floe.push_back(f);
    }
}
static double posMod(double v, double m) { v = fmod(v, m); return v < 0 ? v + m : v; }
static void drawFloes(bool far_, double camx, int camy, float time, int mx, int my) {
    for (auto& f : g_floe) if (f.far_ == far_) {
        int x0 = (int)floor(posMod(f.x - camx * f.par, SKP + 0.)) - 160 - f.cx, y0 = (int)floorf(f.y + sinf(time * .35f + f.ph) * (far_ ? 2.f : 3.5f) - camy * (far_ ? .16f : .24f)) - f.cy;
        for (int y = tmax(0, -y0); y < f.h && y + y0 < H; y++) for (int x = tmax(0, -x0); x < f.w && x + x0 < W; x++) {
            int v = f.p[y * f.w + x]; if (v == 255) continue; int X = x + x0, Y = y + y0;
            if (v >= ED_R) { float dx = (float)(mx - X), dy = (float)(my - Y), d = sqrtf(dx * dx + dy * dy) + 1, c = (v == ED_R ? dx : v == ED_L ? -dx : v == ED_U ? -dy : dy) / d, l = c * tclamp(1.25f - d / 420, .25f, 1.f); v = l > .15f ? tclamp((int)(3.2f + l * 4.6f + bayer8(x, y) / 90.f), 4, 8) : far_ ? 2 : 0; if (far_) v = tmin(v, 6); }
            FB[Y * W + X] = VORTEX_PAL[v];
        }
    }
}
