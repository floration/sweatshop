#pragma once
// What the sky of theme 1 does to the things standing on the hill. They are backlit: dark toward the viewer, with a pale edge
// on the side of the moon and a red one wherever the sky behind them burns. Worked out again for every frame, so the light
// wanders over the stones as the camera moves, flares when a cloud drifts past and dies down when one covers the moon.
// It is light of the sky and not of the ground, so it is written in the sky's reds and the bone tones of SPIDER_PAL.
static const int GLW = W / 8, GLH = H / 8; static float g_glow[GLH][GLW], g_moonVis = 1;
static float glowAt(float x, float y) {
    x = tclamp(x / 8 - .5f, 0.f, GLW - 1.01f); y = tclamp(y / 8 - .5f, 0.f, GLH - 1.01f); int i = (int)x, j = (int)y; float u = x - i, v = y - j;
    return lerpf(lerpf(g_glow[j][i], g_glow[j][i + 1], u), lerpf(g_glow[j + 1][i], g_glow[j + 1][i + 1], u), v);
}
// Reads the finished sky, before the ground covers it: how brightly each 8x8 block burns, and how much of the moon is free
static void readSky() {
    static float bright[768]; static int made = -1; auto sum = [](u32 c) { return (c & 255) + (c >> 8 & 255) + (c >> 16 & 255); };
    if (made != g_skyKind) { made = g_skyKind; memset(bright, 0, sizeof bright); static const float B[10] = { 0, 0, .04f, .12f, .20f, .40f, .62f, .82f, 1, 1.3f }; for (int i = 0; i < 10; i++) bright[sum(g_sky[i])] = B[i]; }
    static float raw[GLH][GLW]; int white = 0;
    for (int j = 0; j < GLH; j++) for (int i = 0; i < GLW; i++) { float s = 0; for (int y = 0; y < 8; y++) { const u32* p = &FB[(j * 8 + y) * W + i * 8]; for (int x = 0; x < 8; x++) { s += bright[sum(p[x])]; white += p[x] == g_sky[9]; } } raw[j][i] = s / 64; }
    for (int j = 0; j < GLH; j++) for (int i = 0; i < GLW; i++) { float s = 0; for (int b = -1; b <= 1; b++) for (int a = -1; a <= 1; a++) s += raw[tclamp(j + b, 0, GLH - 1)][tclamp(i + a, 0, GLW - 1)]; g_glow[j][i] = s / 9; }
    g_moonVis = .35f + .65f * sat(white * 1.1f / g_skyFull);
}
static void moonlight(int sx, int sy) {
    if (sy >= g_lith) return;
    static const u32 PALE[3] = { SPIDER_PAL[2], SPIDER_PAL[1], SPIDER_PAL[0] };
    // open sky. In the archipelago that is wherever there was no island to begin with, and the light creeps around all of it
    auto open = [&](int x, int y) { return !g_solid.get(x, y) && (g_isles ? !g_back.get(x, y) : y < g_surf[tclamp(x, 0, WW - 1)]); };
    for (int y = 0; y < H; y++) { int wy = y + sy; if (wy < 2 || wy >= g_lith) continue; u64 skin = 0; for (int x = 0; x < W; x++) {
        int wx = wrapX(x + sx), d; if (!g_isles && (wx < 2 || wx > WW - 3)) continue;
        if (g_isles) { if (!(x & 63)) { int at = (x & ~63) + sx; skin = g_solid.get64(at, wy) & ~(g_back.get64(at - 3, wy) & g_back.get64(at + 3, wy) & g_back.get64(at, wy - 3) & g_back.get64(at, wy + 3)); } if (!(skin >> (x & 63) & 1)) continue; d = g_back.get(wx, wy) ? 0 : -1; }
        else { d = wy - g_surf[wx]; if (d > 2 || !g_solid.get(wx, wy)) continue; }
        u32& out = FB[y * W + x]; if (!(out >> 24)) continue;
        bool thing = d < 0 && g_lay[wy][wx] == L_PLANT; if (g_isles && !thing && (!g_solid.get(wx, wy + 1) || !g_solid.get(wx - 1, wy) || !g_solid.get(wx - 1, wy + 1))) continue;   // its dark side starts here
        int k = shadeOf(out); u32 h = hash2(wx, wy + 31); float t = .62f * (bayer8(wx, wy) / 64.f) + .38f * ((h & 255) / 255.f) - .5f;
        float dx = g_moonX - (x + .5f), dy = g_moonY - (y + .5f), dist = sqrtf(dx * dx + dy * dy) + .01f, ux = dx / dist, uy = dy / dist, moon = g_moonVis * tclamp(1.25f - dist / 560, .3f, 1.f);
        // its outline: which way the open sky lies
        int ex = 0, ey = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if ((i | j) && open(wx + i, wy + j)) { ex += i; ey += j; }
        bool edge = open(wx - 1, wy) || open(wx + 1, wy) || open(wx, wy - 1) || open(wx, wy + 1);
        u32 N = thing ? g_nrm[wy][wx] : 0; float nx = 0, ny = 0, nz = 1, ao = 1; if (N) { nx = ((int)(N >> 16 & 255) - 128) / 127.f; ny = ((int)(N >> 8 & 255) - 128) / 127.f; nz = sqrtf(tmax(0.f, 1 - nx * nx - ny * ny)); ao = (N & 255) / 255.f; }
        // the moon: a hard line on the side that faces it, softer one pixel further in
        float rim = open((int)floorf(wx + .5f + ux * 1.5f), (int)floorf(wy + .5f + uy * 1.5f)) ? 1.f : open((int)floorf(wx + .5f + ux * 2.7f), (int)floorf(wy + .5f + uy * 2.7f)) ? .52f : 0.f;
        if (rim > 0) {
            if (!thing) { rim *= .62f; for (int q = 5; q < 60; q += 3) if (g_solid.get((int)(wx + ux * q), (int)(wy + tmin(uy, -.12f) * q) - 2)) { rim = 0; break; } }   // what stands between it and the moon throws a shadow over the grass
            float l = sqrtf((float)(ex * ex + ey * ey)), turn = l > 0 ? (ex * ux + ey * uy) / l : N ? (nx * ux + ny * uy) * 1.2f : .8f; rim *= sat(.18f + .95f * turn);   // thins out where the edge turns away
            float worn = vnoise(wx / 4.f, wy / 4.f, 71); float v = rim * moon * (.42f + 1.05f * worn) * 3 + t * .8f; int i = v > 2.25f ? 2 : v > 1.35f ? 1 : v > .65f ? 0 : -1; if (i >= 0) { out = PALE[i]; continue; }
        }
        // the burning sky: its light creeps around every edge, strongest where the clouds behind are brightest
        float red = 0; if (edge) { float l = tmax(1.f, sqrtf((float)(ex * ex + ey * ey))); red = glowAt(x + ex / l * 9, y + ey / l * 9) * (thing ? 1.7f : 1.f) + .10f; }
        else if (N && k) { float f = 1 - nz; red = (glowAt(x + nx * 14, y + ny * 14) + .08f) * sat(f * 1.7f) * ao * (.95f + .22f * k) * (1 - .55f * sat(nx * ux + ny * uy)); }
        int r = (int)floorf(3 + red * 5.4f + t * 1.2f); if (r >= (edge ? 4 : k < 3 ? 4 : 5)) { out = g_sky[tmin(r, 8)]; continue; }
        // and what the moon reaches of the front
        if (N && k) { float lam = tmax(0.f, (nx * ux + ny * uy) * .95f + nz * .10f); int up = (int)floorf(k + lam * ao * ao * moon * 3.4f + t * .8f); if (up > k) out = TK(tmin(up, 7)); }
    } }
}
