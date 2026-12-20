#pragma once
// Rendering of the world: ground, the morphing track, everything on it, bosses and the HUD.

static uint32_t g_bg[W * H];

static void buildBg(int world) {
    g_bgWorld = world;
    g_props.clear();
    static uint32_t save[W * H];
    memcpy(save, FB, sizeof FB);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        uint32_t h = hash2(x, y), c;
        // every pattern repeats exactly every W x H pixels so the ground can scroll forever
        if (world == 0) {
            bool stripe = ((x + y * 2) / 40) & 1;
            c = stripe ? C(78, 146, 64) : C(68, 132, 58);
            c = shade(c, 0.93f + (h & 15) * 0.009f);
            if (h % 1301 == 0) c = (h >> 8) & 1 ? C(250, 250, 240) : C(255, 220, 70);
        } else if (world == 1) {
            float v = sinf(x * (TAU * 5 / W) + sinf(y * (TAU / H)) * 2.5f + y * (TAU * 5 / H));
            c = mixc(C(220, 176, 110), C(196, 146, 88), 0.5f + 0.5f * v);
            c = shade(c, 0.95f + (h & 7) * 0.012f);
            if (h % 2003 == 0) c = C(150, 110, 70);
        } else {
            // night streets between blocks
            c = shade(C(22, 18, 34), 0.9f + (h & 7) * 0.02f);
            if ((x % 80 == 39 || y % 72 == 35) && ((x + y) / 4) % 2 == 0) c = C(70, 64, 40);
        }
        g_bg[y * W + x] = c;
    }
    uint32_t s = 777 + world * 13;
    memcpy(FB, g_bg, sizeof FB);
    if (world == 0) {
        for (int i = 0; i < 46; i++) {
            float r = frange(s, 6, 12), x = frange(s, r + 2, W - r - 6), y = frange(s, r + 2, H - r - 6);
            g_props.push_back({ x, y, r * 0.85f, 0, 0, false });
            circleBlend(x + 3, y + 3, r, C(20, 50, 20), 0.5f);
            circleFill(x, y, r, C(38, 92, 40)); circleFill(x - r * 0.25f, y - r * 0.25f, r * 0.6f, C(56, 120, 52));
            circleFill(x - r * 0.4f, y - r * 0.4f, r * 0.25f, C(90, 160, 80));
        }
    } else if (world == 1) {
        for (int i = 0; i < 30; i++) {
            float x = frange(s, 10, W - 12), y = frange(s, 12, H - 12);
            if (frand(s) < 0.5f) {
                float r = frange(s, 3, 7);
                g_props.push_back({ x, y, r, 0, 0, false });
                circleBlend(x + 2, y + 2, r, C(90, 60, 30), 0.5f); circleFill(x, y, r, C(150, 120, 100)); circleFill(x - 1, y - 1, r * 0.6f, C(180, 150, 128));
            } else {
                g_props.push_back({ x, y - 2, 4, 0, 0, false });
                rectBlend((int)x + 2, (int)y - 6, 3, 14, C(90, 60, 30), 0.5f);
                rectFill((int)x - 1, (int)y - 9, 3, 14, C(60, 130, 70)); rectFill((int)x - 4, (int)y - 5, 2, 5, C(60, 130, 70)); rectFill((int)x + 2, (int)y - 7, 2, 4, C(60, 130, 70));
                rectFill((int)x - 4, (int)y - 1, 4, 1, C(60, 130, 70)); rectFill((int)x, (int)y - 4, 4, 1, C(60, 130, 70));
            }
        }
    } else if (world == 2) {
        // city blocks seen from above: rooftops with lit windows, AC units and the odd neon sign
        for (int by = 0; by < H; by += 72) for (int bx = 0; bx < W; bx += 80) {
            int nb = 1 + (int)(xrand(s) % 3);
            for (int k = 0; k < nb; k++) {
                int w = 18 + (int)(xrand(s) % 40), hh = 16 + (int)(xrand(s) % 34);
                int x0 = bx + 3 + (int)(xrand(s) % (uint32_t)tmax(1, 70 - w)), y0 = by + 3 + (int)(xrand(s) % (uint32_t)tmax(1, 62 - hh));
                g_props.push_back({ (float)x0, (float)y0, 0, (float)w, (float)hh, true });
                uint32_t roof = mixc(C(34, 30, 56), C(54, 44, 80), frand(s));
                rectBlend(x0 + 3, y0 + 4, w, hh, C(0, 0, 0), 0.5f);
                rectFill(x0, y0, w, hh, roof);
                rectFill(x0, y0, w, 1, shade(roof, 1.4f)); rectFill(x0, y0, 1, hh, shade(roof, 1.2f));
                rectFill(x0, y0 + hh - 1, w, 1, shade(roof, 0.6f)); rectFill(x0 + w - 1, y0, 1, hh, shade(roof, 0.6f));
                for (int wy = y0 + 3; wy < y0 + hh - 2; wy += 4) for (int wx = x0 + 3; wx < x0 + w - 2; wx += 4)
                    if (frand(s) < 0.35f) pset(wx, wy, frand(s) < 0.7f ? C(255, 220, 120) : C(120, 220, 255));
                if (frand(s) < 0.5f) rectFill(x0 + w / 3, y0 + hh / 3, 5, 4, C(80, 80, 96));
                if (frand(s) < 0.25f) rectFill(x0 + 2, y0 + hh - 4, tmin(w - 4, 12), 2, frand(s) < 0.5f ? C(255, 60, 200) : C(60, 230, 255));
            }
        }
    }
    memcpy(g_bg, FB, sizeof FB);
    memcpy(FB, save, sizeof FB);
}

struct TrackPal { uint32_t outer, kerbA, kerbB, line, asphalt; bool neon; };
static TrackPal trackPal(int world) {
    if (world == 1) return { C(170, 128, 86), C(240, 120, 30), C(252, 236, 200), C(255, 244, 214), C(98, 80, 68), false };
    if (world == 2) return { C(90, 20, 110), C(255, 40, 200), C(40, 220, 255), C(150, 255, 255), C(28, 22, 50), true };
    return { C(158, 150, 134), C(224, 44, 44), C(244, 244, 244), C(252, 252, 252), C(72, 74, 84), false };
}

// band of the track between two lateral offsets (px from the centerline), for segments i0..i1
// samples near the old end crumble away: pixels drop out more the closer they are to the edge
static const int CRUMBLE = 18;
template <class F> static void trackBand(const Track& T, int i0, int i1, float la, float ka, float lb, float kb, F f) {
    i0 = tmax(i0, T.tail); i1 = tmin(i1, T.head - 1);
    for (int i = i0; i < i1; i++) {
        int a = i % TN, b = (i + 1) % TN;
        // skip pieces that are entirely off screen
        float mx = T.px[a], my = T.py[a];
        if (mx < -60 || mx > W + 60 || my < -60 || my > H + 60) continue;
        float a0 = la + ka * T.hw[a], a1 = lb + kb * T.hw[a], b0 = la + ka * T.hw[b], b1 = lb + kb * T.hw[b];
        int age = i - T.tail;
        rasterQuad(T.px[a] + T.nx[a] * a0, T.py[a] + T.ny[a] * a0, T.px[b] + T.nx[b] * b0, T.py[b] + T.ny[b] * b0,
                   T.px[b] + T.nx[b] * b1, T.py[b] + T.ny[b] * b1, T.px[a] + T.nx[a] * a1, T.py[a] + T.ny[a] * a1, [&](int x, int y) {
                       if (age < CRUMBLE) { uint32_t h = hash2((x - G.camX) >> 1, (y - G.camY) >> 1); if ((int)(h % CRUMBLE) >= age) return; }
                       f(x, y, i);
                   });
    }
}
// a line straight across the road at s, in `rows` rows of checks (or a plain stripe when rows == 0)
static void roadStripe(const Track& T, float s, int rows, uint32_t a0, uint32_t a1) {
    if (s < T.tail + CRUMBLE || s > T.head - 3) return;
    for (int row = 0; row < tmax(1, rows); row++) {
        float s0 = s - 1 + row * 1.0f, s1 = s0 + 1.0f;
        TFrame a = trackFrame(T, s0), b = trackFrame(T, s1);
        int nc = rows ? tmax(2, (int)(a.hw * 2 / 3.0f)) : 1;
        for (int c = 0; c < nc; c++) {
            float u0 = -1 + 2.0f * c / nc, u1 = -1 + 2.0f * (c + 1) / nc;
            uint32_t col = ((row + c) & 1) ? a1 : a0;
            rasterQuad(a.x + a.nx * u0 * a.hw, a.y + a.ny * u0 * a.hw, b.x + b.nx * u0 * b.hw, b.y + b.ny * u0 * b.hw,
                       b.x + b.nx * u1 * b.hw, b.y + b.ny * u1 * b.hw, a.x + a.nx * u1 * a.hw, a.y + a.ny * u1 * a.hw, [&](int x, int y) { FB[y * W + x] = col; });
        }
    }
}

static void drawTrack(const Track& T, int world, float time) {
    TrackPal P = trackPal(world);
    int A = T.tail, B = T.head;
    // outer runoff
    if (P.neon) {
        auto fo = [&](int x, int y, int) { padd(x, y, P.outer, 0.5f); };
        trackBand(T, A, B, 5, 1, 10, 1, fo); trackBand(T, A, B, -10, -1, -5, -1, fo);
    } else {
        auto fo = [&](int x, int y, int) { uint32_t h = hash2(x - G.camX, y - G.camY); FB[y * W + x] = shade(P.outer, 0.85f + (h & 15) * 0.015f); };
        trackBand(T, A, B, 5, 1, 9, 1, fo); trackBand(T, A, B, -9, -1, -5, -1, fo);
    }
    // kerbs, alternating blocks
    auto fk = [&](int x, int y, int i) { FB[y * W + x] = ((i / 6) & 1) ? P.kerbA : P.kerbB; };
    trackBand(T, A, B, 1, 1, 5, 1, fk); trackBand(T, A, B, -5, -1, -1, -1, fk);
    // asphalt in lateral strips (keeps each triangle small)
    auto fa = [&](int x, int y, int) {
        uint32_t h = hash2(x - G.camX, y - G.camY);
        FB[y * W + x] = shade(P.asphalt, 0.9f + (h & 15) * 0.012f + ((h >> 8) % 61 == 0 ? 0.25f : 0));
    };
    const int NS = 6;
    for (int k = 0; k < NS; k++) {
        float t0 = -1 + 2.0f * k / NS, t1 = -1 + 2.0f * (k + 1) / NS;
        trackBand(T, A, B, 0, t0, 0, t1, fa);
    }
    // edge lines
    auto fl = [&](int x, int y, int) { if (P.neon) padd(x, y, P.line, 0.8f); else FB[y * W + x] = P.line; };
    trackBand(T, A, B, -1, 1, 1, 1, fl); trackBand(T, A, B, -1, -1, 1, -1, fl);
    // dashed center line
    for (int i = A - A % 16 + 16; i < B; i += 16) trackBand(T, i, i + 6, -0.6f, 0, 0.6f, 0, [&](int x, int y, int) { pblend(x, y, P.line, 0.35f); });
    // direction chevrons
    for (int i = A - A % 64 + 34; i < B - 8; i += 64) {
        if (i < A + CRUMBLE) continue;
        TFrame f = trackFrame(T, (float)i), g = trackFrame(T, (float)i + 4);
        float lx = f.x + f.nx * 5, ly = f.y + f.ny * 5, rx = f.x - f.nx * 5, ry = f.y - f.ny * 5;
        lineThick(lx, ly, g.x, g.y, 1.5f, P.line, 0.22f); lineThick(rx, ry, g.x, g.y, 1.5f, P.line, 0.22f);
    }
    // start line, checkpoints, finish line
    roadStripe(T, G.startS, 2, C(250, 250, 250), C(20, 20, 24));
    if (!G.sd.boss) {
        // checkpoint gates: two glowing posts and a beam of light across the road; the next one pulses.
        // The last one of a section also gets a checkered line.
        for (int i = G.cpNext; i < G.cpNext + 8; i++) {
            float cs = cpS(i);
            if (cs < T.tail + CRUMBLE || cs > T.head - 3) continue;
            if (G.secCpDone + (i - G.cpNext) + 1 == G.secCps) roadStripe(T, cs, 3, C(250, 250, 250), C(20, 20, 24));
            TFrame f = trackFrame(T, cs);
            bool next = i == G.cpNext;
            float pu = next ? 0.75f + 0.25f * sinf(time * 8) : 0.35f;
            uint32_t c = next ? C(80, 255, 255) : C(120, 160, 200);
            float ax = f.x + f.nx * (f.hw + 5), ay = f.y + f.ny * (f.hw + 5), bx = f.x - f.nx * (f.hw + 5), by = f.y - f.ny * (f.hw + 5);
            lineThick(ax, ay, bx, by, 5, c, 0.18f * pu); lineThick(ax, ay, bx, by, 1.5f, C(255, 255, 255), 0.6f * pu);
            for (int sd = 0; sd < 2; sd++) {
                float px = sd ? bx : ax, py = sd ? by : ay;
                circleFill(px + 1.5f, py + 1.5f, 3.5f, C(0, 0, 0)); circleFill(px, py, 3.5f, C(40, 50, 70)); circleFill(px, py, 2, c);
                glow(px, py, 9, c, 0.5f * pu);
            }
            if (next) textC((int)f.x, (int)f.y - (int)f.hw - 16, fmt("+%d", (int)G.cpBonus), 1, C(200, 255, 255), C(80, 200, 220), pu);
        }
    }
    // the paver: a glowing point where new road is being laid
    if (T.head - 1 > T.tail) {
        int r = (T.head - 1) % TN;
        float x = T.px[r], y = T.py[r];
        glow(x, y, 14 + sinf(time * 12) * 2, P.neon ? C(255, 80, 220) : C(255, 230, 140), 0.6f);
        for (int k = 0; k < 2; k++) pblend((int)(x + rnd(-6, 6)), (int)(y + rnd(-6, 6)), C(255, 255, 220), 0.8f);
    }
}

// ---- sprites ----
static void drawCar(float x, float y, float a, uint32_t body, float sc = 1, float alpha = 1) {
    float ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
    auto at = [&](float al, float ac, float& ox, float& oy) { ox = x + (ux * al + vx * ac) * sc; oy = y + (uy * al + vy * ac) * sc; };
    float ox, oy;
    boxRot(x + 2, y + 2, 5.5f * sc, 3.6f * sc, a, C(0, 0, 0), 0.35f * alpha);
    uint32_t tire = C(24, 24, 28);
    for (int i = 0; i < 4; i++) { at(i < 2 ? 3.0f : -3.0f, (i & 1) ? 3.4f : -3.4f, ox, oy); boxRot(ox, oy, 1.6f * sc, 1.0f * sc, a, tire, alpha); }
    boxRot(x, y, 5.2f * sc, 3.0f * sc, a, body, alpha);
    at(3.4f, 0, ox, oy); boxRot(ox, oy, 1.6f * sc, 2.4f * sc, a, shade(body, 0.75f), alpha);
    at(-0.3f, 0, ox, oy); boxRot(ox, oy, 1.4f * sc, 2.0f * sc, a, C(30, 40, 60), alpha);
    at(0.2f, -0.8f, ox, oy); pblend((int)ox, (int)oy, C(160, 200, 255), alpha);
    at(-4.9f, 0, ox, oy); boxRot(ox, oy, 0.7f * sc, 3.6f * sc, a, C(30, 30, 34), alpha);
    at(0, 0, ox, oy); boxRot(ox, oy, 5.2f * sc, 0.6f * sc, a, C(30, 30, 34), 0.8f * alpha);
}
// a box from point f (front) back to point r, half-width hw; returns its angle
static float drawSection(float fx, float fy, float rx, float ry, float extF, float extR, float hw, uint32_t col, uint32_t top, float alpha = 1) {
    float a = atan2f(fy - ry, fx - rx), ux = cosf(a), uy = sinf(a);
    float L = sqrtf((fx - rx) * (fx - rx) + (fy - ry) * (fy - ry));
    float cx = (fx + rx) * 0.5f + ux * (extF - extR) * 0.5f, cy = (fy + ry) * 0.5f + uy * (extF - extR) * 0.5f, hl = L * 0.5f + (extF + extR) * 0.5f;
    boxRot(cx, cy, hl, hw, a, col, alpha);
    boxRot(cx, cy, hl - 1, hw - 1.2f, a, top, alpha);
    return a;
}
static void wheelsAt(float x, float y, float a, float spread, uint32_t tire = 0xFF1C1A18u) {
    float vx = -sinf(a), vy = cosf(a);
    boxRot(x + vx * spread, y + vy * spread, 1.8f, 1.0f, a, tire); boxRot(x - vx * spread, y - vy * spread, 1.8f, 1.0f, a, tire);
}
// long truck: cab up front, long flatbed with a tarp load behind it, three axles
static void drawTruck(float fx, float fy, float rx, float ry) {
    float a = atan2f(fy - ry, fx - rx), ux = cosf(a), uy = sinf(a);
    float L = sqrtf((fx - rx) * (fx - rx) + (fy - ry) * (fy - ry));
    boxRot((fx + rx) * 0.5f + 2, (fy + ry) * 0.5f + 2, L * 0.5f + 3, 4.2f, a, C(0, 0, 0), 0.35f);
    wheelsAt(fx - ux * 1.5f, fy - uy * 1.5f, a, 3.8f);
    wheelsAt(rx + ux * 4.0f, ry + uy * 4.0f, a, 3.8f); wheelsAt(rx + ux * 0.5f, ry + uy * 0.5f, a, 3.8f);
    float hx = fx - ux * 5.5f, hy = fy - uy * 5.5f;
    drawSection(hx, hy, rx, ry, 0, 3, 4.3f, C(90, 60, 30), C(196, 140, 70));
    for (int i = 1; i < 6; i++) { float t = i / 6.0f; boxRot(lerpf(hx, rx, t), lerpf(hy, ry, t), 0.4f, 3.4f, a, C(120, 80, 40)); }
    drawSection(fx, fy, hx, hy, 3, -0.5f, 4.1f, C(120, 30, 20), C(230, 70, 40));
    boxRot(fx + ux * 0.8f, fy + uy * 0.8f, 1.0f, 2.6f, a, C(30, 40, 60));
    pset((int)(fx + ux * 2.6f - uy * 2.4f), (int)(fy + uy * 2.6f + ux * 2.4f), C(255, 250, 200));
    pset((int)(fx + ux * 2.6f + uy * 2.4f), (int)(fy + uy * 2.6f - ux * 2.4f), C(255, 250, 200));
}
// bike: two thin wheels, a frame and a rider in a helmet
static void drawBike(float x, float y, float a, float sc = 1) {
    float ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
    auto at = [&](float al, float ac, float& ox, float& oy) { ox = x + (ux * al + vx * ac) * sc; oy = y + (uy * al + vy * ac) * sc; };
    float ox, oy;
    boxRot(x + 1.5f, y + 1.5f, 4.2f * sc, 1.4f * sc, a, C(0, 0, 0), 0.35f);
    at(3.2f, 0, ox, oy); boxRot(ox, oy, 1.6f * sc, 0.7f * sc, a, C(24, 24, 28));
    at(-3.2f, 0, ox, oy); boxRot(ox, oy, 1.6f * sc, 0.7f * sc, a, C(24, 24, 28));
    boxRot(x, y, 2.8f * sc, 0.6f * sc, a, C(255, 70, 90));
    at(2.4f, 0, ox, oy); boxRot(ox, oy, 0.4f * sc, 2.2f * sc, a, C(200, 200, 210));
    at(-0.6f, 0, ox, oy); circleFill(ox, oy, 1.7f * sc, C(40, 60, 160)); circleFill(ox, oy, 1.1f * sc, C(255, 220, 60));
    at(3.6f, 0, ox, oy); pset((int)ox, (int)oy, C(255, 250, 200));
}
// city bus: one long box with a row of windows down each side and a roof stripe
static void drawBus(float fx, float fy, float rx, float ry) {
    float a = atan2f(fy - ry, fx - rx), ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
    float L = sqrtf((fx - rx) * (fx - rx) + (fy - ry) * (fy - ry));
    boxRot((fx + rx) * 0.5f + 2, (fy + ry) * 0.5f + 2, L * 0.5f + 3.5f, 4.6f, a, C(0, 0, 0), 0.35f);
    wheelsAt(fx - ux * 2.5f, fy - uy * 2.5f, a, 4.2f); wheelsAt(rx + ux * 3.0f, ry + uy * 3.0f, a, 4.2f);
    drawSection(fx, fy, rx, ry, 3.5f, 3.0f, 4.6f, C(150, 90, 10), C(250, 180, 40));
    float sx = fx - ux * 2.5f, sy = fy - uy * 2.5f, ex = rx + ux * 1.5f, ey = ry + uy * 1.5f;
    for (int i = 0; i < 8; i++) {
        float t = (i + 0.5f) / 8, cx = lerpf(sx, ex, t), cy = lerpf(sy, ey, t);
        for (int sd = -1; sd <= 1; sd += 2) boxRot(cx + vx * sd * 3.0f, cy + vy * sd * 3.0f, 1.2f, 0.7f, a, C(40, 60, 90));
    }
    boxRot((sx + ex) * 0.5f, (sy + ey) * 0.5f, L * 0.5f - 1, 0.7f, a, C(255, 240, 200));
    boxRot(fx + ux * 2.4f, fy + uy * 2.4f, 0.9f, 3.4f, a, C(30, 40, 60));
    pset((int)(fx + ux * 3.4f - uy * 3.4f), (int)(fy + uy * 3.4f + ux * 3.4f), C(255, 250, 200));
    pset((int)(fx + ux * 3.4f + uy * 3.4f), (int)(fy + uy * 3.4f - ux * 3.4f), C(255, 250, 200));
}
// one box trailer from its hitch point h back to its rear axle r
static const uint32_t TRAILER_STRIPE[6] = { 0xFFC83CFFu, 0xFFFFC040u, 0xFF40E080u, 0xFF4080FFu, 0xFF40FFFFu, 0xFFFF60C0u };
static void drawTrailer(float hx, float hy, float rx, float ry, float nose, int idx, bool last, float time) {
    float ta = atan2f(hy - ry, hx - rx), tux = cosf(ta), tuy = sinf(ta);
    float sx = hx - tux * nose, sy = hy - tuy * nose;
    float TL = sqrtf((sx - rx) * (sx - rx) + (sy - ry) * (sy - ry));
    boxRot((sx + rx) * 0.5f + 2, (sy + ry) * 0.5f + 2, TL * 0.5f + 2, 4.4f, ta, C(0, 0, 0), 0.4f);
    wheelsAt(rx + tux * 4.5f, ry + tuy * 4.5f, ta, 4.0f); wheelsAt(rx + tux * 1.0f, ry + tuy * 1.0f, ta, 4.0f);
    // a dolly drawbar to the trailer in front
    if (nose > 3.5f) { lineThick(hx, hy, sx, sy, 1.2f, C(50, 50, 60)); wheelsAt(sx - tux * 1.5f, sy - tuy * 1.5f, ta, 4.0f); }
    drawSection(sx, sy, rx, ry, 0, 2, 4.7f, C(90, 96, 120), C(200, 206, 222));
    for (int i = 0; i < 8; i++) { float t = (i + 0.5f) / 8; boxRot(lerpf(sx, rx, t), lerpf(sy, ry, t), 0.5f, 3.6f, ta, C(150, 156, 176)); }
    boxRot((sx + rx) * 0.5f, (sy + ry) * 0.5f, TL * 0.5f - 2, 0.8f, ta, TRAILER_STRIPE[idx % 6]);
    if (last) {
        float blink = fmodf(time, 0.6f) < 0.3f ? 1.0f : 0.3f;
        glow(rx - tux * 2 - tuy * 3, ry - tuy * 2 + tux * 3, 4, C(255, 40, 40), 0.6f * blink);
        glow(rx - tux * 2 + tuy * 3, ry - tuy * 2 - tux * 3, 4, C(255, 40, 40), 0.6f * blink);
    }
}
// semi / road train: tractor cab from the front point to the fifth wheel (joint 0), then a trailer per joint after that
static void drawRoadTrain(float fx, float fy, const float* jx, const float* jy, int nj, float time) {
    float hx = jx[0], hy = jy[0];
    float ca = atan2f(fy - hy, fx - hx), cux = cosf(ca), cuy = sinf(ca);
    boxRot((fx + hx) * 0.5f + 2, (fy + hy) * 0.5f + 2, 7, 4, ca, C(0, 0, 0), 0.4f);
    // the back trailers first so the ones in front overlap their drawbars
    for (int j = nj - 1; j >= 2; j--) drawTrailer(jx[j - 1], jy[j - 1], jx[j], jy[j], 6.0f, j - 1, j == nj - 1, time);
    // tractor, then the first trailer's nose sits on top of its fifth wheel
    wheelsAt(hx + cux * 1.0f, hy + cuy * 1.0f, ca, 3.9f); wheelsAt(fx - cux * 1.5f, fy - cuy * 1.5f, ca, 3.9f);
    drawSection(fx, fy, hx, hy, 3, 2.5f, 4.4f, C(20, 120, 110), C(60, 230, 200));
    boxRot(fx + cux * 1.0f, fy + cuy * 1.0f, 1.2f, 2.8f, ca, C(20, 30, 50));
    circleFill(hx, hy, 2.0f, C(60, 60, 70));
    glow(fx + cux * 4 - cuy * 2.4f, fy + cuy * 4 + cux * 2.4f, 5, C(255, 250, 200), 0.5f);
    glow(fx + cux * 4 + cuy * 2.4f, fy + cuy * 4 - cux * 2.4f, 5, C(255, 250, 200), 0.5f);
    if (nj >= 2) drawTrailer(hx, hy, jx[1], jy[1], -3.0f, 0, nj == 2, time);
}
static void drawVehicleJ(int v, float x, float y, float a, const float* jx, const float* jy, float time, float sc = 1) {
    if (v == 0) drawBike(x, y, a, sc);
    else if (v == 1) drawCar(x, y, a, C(255, 210, 40), sc);
    else if (v == 2) drawTruck(x, y, jx[0], jy[0]);
    else if (v == 3) drawBus(x, y, jx[0], jy[0]);
    else drawRoadTrain(x, y, jx, jy, vehJoints(v), time);
}
static void drawVehicle(int v, float x, float y, float a, float time, float sc = 1) {
    drawVehicleJ(v, x, y, a, G.pl.jx, G.pl.jy, time, sc);
}
// a vehicle parked in a straight line pointing along angle a (menus)
static void drawVehiclePreview(int v, float x, float y, float a, float time, float sc = 1) {
    float jx[10], jy[10], ax = x, ay = y;
    for (int j = 0; j < vehJoints(v); j++) { float L = vehJointLen(v, j); ax -= cosf(a) * L; ay -= sinf(a) * L; jx[j] = ax; jy[j] = ay; }
    drawVehicleJ(v, x, y, a, jx, jy, time, sc);
}
static const char* HEART_ROWS[6] = { ".##.##.", "#######", "#######", ".#####.", "..###..", "...#..." };
static void drawHeart(int x, int y, uint32_t c, bool empty) {
    for (int r = 0; r < 6; r++) for (int i = 0; i < 7; i++) if (HEART_ROWS[r][i] == '#') {
        rectFill(x + i - 1, y + r - 1, 3, 3, C(16, 10, 20));
    }
    for (int r = 0; r < 6; r++) for (int i = 0; i < 7; i++) if (HEART_ROWS[r][i] == '#') {
        uint32_t cc = empty ? C(70, 60, 70) : (r == 1 && i < 3 ? C(255, 190, 190) : c);
        pset(x + i, y + r, cc);
    }
}

static void drawPickup(const Pickup& q, float time) {
    float bob = sinf(q.t * 4) * 1.0f;
    float x = q.x, y = q.y + bob;
    if (q.type == P_GEM) {
        glow(x, y, 7, C(255, 200, 60), 0.25f);
        triFill(x, y - 4, x + 3, y, x, y + 4, C(255, 196, 40)); triFill(x, y - 4, x, y + 4, x - 3, y, C(255, 232, 120));
        pset((int)x - 1, (int)(y - 1), C(255, 255, 255));
    } else if (q.type == P_CORE) {
        float p = 0.5f + 0.5f * sinf(time * 8);
        glow(x, y, 16 + p * 4, C(255, 255, 200), 0.5f);
        ring(x, y, 7 + p * 2, 1.2f, C(255, 255, 255), 0.8f);
        circleFill(x, y, 3.5f, C(255, 255, 255));
        for (int i = 0; i < 4; i++) { float a = time * 3 + i * PI / 2; lineThick(x, y, x + cosf(a) * 8, y + sinf(a) * 8, 1, C(255, 240, 160), 0.6f); }
    } else {
        uint32_t c = PERK_COL[q.type];
        glow(x, y, 12, c, 0.35f);
        circleBlend(x + 1.5f, y + 1.5f, 6.5f, C(0, 0, 0), 0.35f);
        circleFill(x, y, 6.5f, C(20, 14, 24)); circleFill(x, y, 5.5f, c); circleFill(x - 1, y - 1.5f, 3, mixc(c, C(255, 255, 255), 0.4f));
        char s[2] = { PERK_ICON[q.type], 0 };
        int w = textW(s, 1); text((int)x - w / 2, (int)y - 3, s, 1, C(255, 255, 255), C(230, 230, 240));
    }
}

static void drawEnemy(const Enemy& e, float time) {
    const Track& T = G.tr;
    switch (e.type) {
    case E_CRAWLER: {
        TFrame f = trackFrame(T, e.s);
        float dir = e.spd > 0 ? 1.0f : -1.0f, a = atan2f(f.ty * dir, f.tx * dir);
        circleBlend(e.x + 2, e.y + 2, 5, C(0, 0, 0), 0.35f);
        float ux = cosf(a), uy = sinf(a), vx = -uy, vy = ux;
        for (int i = -1; i <= 1; i++) for (int sd = -1; sd <= 1; sd += 2) {
            float w = sinf(e.t * 18 + i * 2 + sd) * 1.5f;
            float bx = e.x + ux * i * 2.5f, by = e.y + uy * i * 2.5f;
            lineThick(bx, by, bx + vx * sd * 6.5f + ux * w, by + vy * sd * 6.5f + uy * w, 1, C(40, 16, 50));
        }
        circleFill(e.x, e.y, 5, C(110, 30, 140)); circleFill(e.x - 0.8f, e.y - 1, 3.6f, C(186, 80, 214));
        pset((int)(e.x + ux * 3 + vx * 1.5f), (int)(e.y + uy * 3 + vy * 1.5f), C(255, 255, 255));
        pset((int)(e.x + ux * 3 - vx * 1.5f), (int)(e.y + uy * 3 - vy * 1.5f), C(255, 255, 255));
    } break;
    case E_SPINNER: {
        float ax, ay, bx, by; spinnerEnds(e, ax, ay, bx, by);
        lineThick(ax + 2, ay + 2, bx + 2, by + 2, 4, C(0, 0, 0), 0.35f);
        lineThick(ax, ay, bx, by, 4, C(250, 204, 40));
        for (int i = 0; i < 6; i++) {
            float t0 = (i + 0.25f) / 6, t1 = (i + 0.6f) / 6;
            lineThick(lerpf(ax, bx, t0), lerpf(ay, by, t0), lerpf(ax, bx, t1), lerpf(ay, by, t1), 4, C(30, 24, 20));
        }
        circleFill(e.x, e.y, 4, C(60, 60, 70)); circleFill(e.x, e.y, 2, C(200, 200, 210));
    } break;
    case E_GATE: {
        TFrame f = trackFrame(T, e.s);
        float gc = gateGap(e) * f.hw, gh = gateHalf(), lim = f.hw + 2;
        float l0 = -lim, l1 = gc - gh, r0 = gc + gh, r1 = lim;
        auto P = [&](float l, float& x, float& y) { x = f.x + f.nx * l; y = f.y + f.ny * l; };
        float x0, y0, x1, y1;
        float pulse = 0.6f + 0.4f * sinf(time * 10);
        if (l1 > l0) { P(l0, x0, y0); P(l1, x1, y1); lineThick(x0 + 2, y0 + 2, x1 + 2, y1 + 2, 3.5f, C(0, 0, 0), 0.35f); lineThick(x0, y0, x1, y1, 3.5f, C(255, 70, 50)); glow(x1, y1, 6, C(255, 80, 60), pulse * 0.6f); circleFill(x1, y1, 2.2f, C(255, 230, 220)); }
        if (r1 > r0) { P(r0, x0, y0); P(r1, x1, y1); lineThick(x0 + 2, y0 + 2, x1 + 2, y1 + 2, 3.5f, C(0, 0, 0), 0.35f); lineThick(x0, y0, x1, y1, 3.5f, C(255, 70, 50)); glow(x0, y0, 6, C(255, 80, 60), pulse * 0.6f); circleFill(x0, y0, 2.2f, C(255, 230, 220)); }
    } break;
    case E_PULSER: {
        TFrame f = trackFrame(T, e.s);
        float r = pulserR(e, f.hw);
        circleBlend(e.x, e.y, r, C(255, 40, 70), 0.35f);
        ring(e.x, e.y, r, 1.5f, C(255, 120, 140), 0.95f);
        glow(e.x, e.y, r * 0.7f + 3, C(255, 60, 90), 0.6f);
        circleFill(e.x, e.y, 2, C(255, 230, 230));
    } break;
    case E_CONE: {
        circleBlend(e.x + 2, e.y + 2, 4, C(0, 0, 0), 0.4f);
        circleFill(e.x, e.y, 4, C(255, 120, 20)); ring(e.x, e.y, 2.8f, 1, C(255, 255, 255)); circleFill(e.x - 0.5f, e.y - 0.5f, 1.2f, C(255, 200, 120));
    } break;
    case E_TURRET: {
        float a = angToPlayer(e.x, e.y);
        circleBlend(e.x + 2, e.y + 2, 7, C(0, 0, 0), 0.4f);
        circleFill(e.x, e.y, 7, C(50, 52, 62)); circleFill(e.x, e.y, 5.5f, C(100, 104, 120));
        lineThick(e.x, e.y, e.x + cosf(a) * 9, e.y + sinf(a) * 9, 3, C(40, 40, 48));
        if (e.fire < 0.5f) glow(e.x + cosf(a) * 9, e.y + sinf(a) * 9, 7, C(255, 160, 60), (0.5f - e.fire) * 2);
        circleFill(e.x, e.y, 2.5f, e.fire < 0.5f ? C(255, 200, 80) : C(255, 70, 50));
    } break;
    case E_CHASER: {
        float al = e.life < 1 ? e.life : 1;
        circleBlend(e.x + 2, e.y + 2, 5, C(0, 0, 0), 0.35f * al);
        for (int i = 0; i < 8; i++) {
            float a = e.t * 4 + i * TAU / 8, a2 = a + 0.3f, a3 = a - 0.3f;
            triBlend(e.x + cosf(a) * 8, e.y + sinf(a) * 8, e.x + cosf(a2) * 4, e.y + sinf(a2) * 4, e.x + cosf(a3) * 4, e.y + sinf(a3) * 4, C(255, 60, 40), al);
        }
        circleBlend(e.x, e.y, 5, C(200, 30, 30), al);
        float a = atan2f(e.vy, e.vx);
        pblend((int)(e.x + cosf(a + 0.5f) * 2.5f), (int)(e.y + sinf(a + 0.5f) * 2.5f), C(255, 255, 255), al);
        pblend((int)(e.x + cosf(a - 0.5f) * 2.5f), (int)(e.y + sinf(a - 0.5f) * 2.5f), C(255, 255, 255), al);
    } break;
    }
}

static void drawBoss(float time) {
    Boss& b = G.boss;
    if (!b.alive) return;
    bool fl = b.flash > 0 && fmodf(time, 0.08f) < 0.04f;
    float jx = b.dying ? rnd(-2, 2) : 0, jy = b.dying ? rnd(-2, 2) : 0;
    float x = b.x + jx, y = b.y + jy;
    float pa = angToPlayer(b.x, b.y);
    if (b.kind == 1) {
        circleBlend(x + 4, y + 5, 27, C(0, 0, 0), 0.35f);
        uint32_t metal = fl ? C(255, 255, 255) : C(120, 124, 136), dark = fl ? C(230, 230, 230) : C(70, 72, 84);
        for (int i = 0; i < 12; i++) {
            float a = b.ang + i * TAU / 12;
            boxRot(x + cosf(a) * 23, y + sinf(a) * 23, 4.5f, 3.4f, a, dark);
        }
        circleFill(x, y, 22, metal); ring(x, y, 22, 1.5f, dark);
        for (int i = 0; i < 6; i++) { float a = -b.ang * 0.5f + i * TAU / 6; circleFill(x + cosf(a) * 14, y + sinf(a) * 14, 3, dark); }
        circleFill(x, y, 10, C(40, 30, 36)); glow(x, y, 16, C(255, 60, 40), b.phase == 2 ? 0.9f : 0.5f);
        circleFill(x + cosf(pa) * 3, y + sinf(pa) * 3, 4.5f, C(255, 70, 40)); circleFill(x + cosf(pa) * 3, y + sinf(pa) * 3, 2, C(255, 230, 200));
    } else if (b.kind == 2) {
        for (int i = 0; i < 9; i++) {
            float a = i * TAU / 9 + sinf(time * 0.7f) * 0.2f, px = x, py = y;
            for (int sgm = 1; sgm <= 6; sgm++) {
                float aa = a + sinf(time * 2.5f + i + sgm * 0.7f) * 0.25f, r = 22 + sgm * 4.5f;
                float nx = x + cosf(aa) * r, ny = y + sinf(aa) * r;
                lineThick(px, py, nx, ny, 4.5f - sgm * 0.55f, fl ? C(255, 255, 255) : C(90, 40, 110));
                px = nx; py = ny;
            }
        }
        circleBlend(x + 4, y + 5, 26, C(0, 0, 0), 0.35f);
        circleFill(x, y, 26, fl ? C(255, 255, 255) : C(236, 226, 206));
        ring(x, y, 26, 2, C(120, 60, 110));
        float ix = x + cosf(pa) * 9, iy = y + sinf(pa) * 7;
        bool charging = false; for (auto& l : G.lz) if (l.warn > 0) charging = true;
        circleFill(ix, iy, 11, b.phase == 2 ? C(220, 40, 90) : C(140, 60, 200));
        circleFill(ix, iy, 5 + (charging ? 1.5f : 0), C(10, 6, 14));
        circleFill(ix - 3, iy - 3, 2, C(255, 255, 255));
        float blink = fmodf(time, 4.0f);
        if (blink < 0.15f) { rectBlend((int)x - 26, (int)y - 26, 52, 52, C(90, 40, 110), 0.9f); }
    } else {
        circleBlend(x + 4, y + 6, 24, C(0, 0, 0), 0.35f);
        uint32_t robe = fl ? C(255, 255, 255) : C(110, 40, 170);
        circleFill(x, y, 22, robe); circleFill(x - 5, y - 6, 12, fl ? C(255, 255, 255) : C(150, 80, 210));
        for (int i = 0; i < 10; i++) { float a = i * TAU / 10; circleFill(x + cosf(a) * 21, y + sinf(a) * 21 + 1, 2.5f, C(250, 250, 250)); }
        float ex = cosf(pa) * 2, ey = sinf(pa) * 2;
        circleFill(x - 7 + ex, y - 2 + ey, 4, C(255, 255, 255)); circleFill(x + 7 + ex, y - 2 + ey, 4, C(255, 255, 255));
        circleFill(x - 7 + ex * 1.5f, y - 2 + ey * 1.5f, 2, C(10, 10, 10)); circleFill(x + 7 + ex * 1.5f, y - 2 + ey * 1.5f, 2, C(10, 10, 10));
        for (int i = -6; i <= 6; i++) pset((int)x + i, (int)(y + 8 + (i * i) / 12.0f), C(20, 10, 30));
        uint32_t gold = C(255, 200, 40), goldD = C(200, 140, 20);
        float cy = y - 22;
        rectFill((int)x - 13, (int)cy - 1, 27, 6, goldD); rectFill((int)x - 13, (int)cy - 1, 27, 4, gold);
        for (int i = 0; i < 4; i++) { float px = x - 13 + i * 8.66f; triFill(px - 3, cy, px + 3, cy, px, cy - 9, gold); circleFill(px, cy - 9, 1.6f, C(255, 80, 80)); }
        circleFill(x, cy + 1.5f, 2, C(80, 200, 255));
    }
    if (b.phase == 2 && !b.dying) glow(x, y, 40, C(255, 40, 60), 0.15f + 0.1f * sinf(time * 6));
}

static void drawLasers(float time) {
    for (auto& l : G.lz) {
        float x0 = G.boss.x, y0 = G.boss.y, x1 = x0 + cosf(l.ang) * 800, y1 = y0 + sinf(l.ang) * 800;
        if (l.warn > 0) {
            float f = 0.25f + 0.25f * sinf(time * 40);
            lineThick(x0, y0, x1, y1, 1.2f, C(255, 80, 120), f + (l.warn < 0.3f ? 0.3f : 0));
        } else {
            lineThick(x0, y0, x1, y1, l.width + 4, C(255, 40, 120), 0.35f);
            lineThick(x0, y0, x1, y1, l.width, C(255, 90, 170), 0.85f);
            lineThick(x0, y0, x1, y1, l.width * 0.35f, C(255, 240, 255), 1);
        }
    }
}

static void drawParticles() {
    for (auto& q : G.pa) {
        float a = q.life / q.max;
        if (q.add) glow(q.x, q.y, q.size * 2.2f, q.col, a);
        else rectBlend((int)(q.x - q.size * 0.5f), (int)(q.y - q.size * 0.5f), (int)ceilf(q.size), (int)ceilf(q.size), q.col, a * 0.8f);
    }
}

static void drawWorld(float time) {
    if (g_bgWorld != G.sd.world) buildBg(G.sd.world);
    // the ground tile scrolls with the camera
    int ox = ((G.camX % W) + W) % W, oy = ((G.camY % H) + H) % H;
    for (int y = 0; y < H; y++) {
        const uint32_t* src = g_bg + ((y - oy + H) % H) * W;
        uint32_t* dst = FB + y * W;
        memcpy(dst + ox, src, (W - ox) * sizeof(uint32_t));
        if (ox) memcpy(dst, src + (W - ox), ox * sizeof(uint32_t));
    }
    if (G.sd.world == 2) {
        for (int i = 0; i < 40; i++) {
            uint32_t h = hash2(i, 99);
            float tw = 0.5f + 0.5f * sinf(time * (1 + (h & 3)) + i);
            glow((float)((h % W + ox) % W), (float)(((h >> 12) % H + oy) % H), 3, C(180, 160, 255), tw * 0.6f);
        }
    }
    drawTrack(G.tr, G.sd.world, time);
    for (auto& q : G.pk) drawPickup(q, time);
    for (auto& e : G.en) if (e.type != E_CHASER) drawEnemy(e, time);
    drawBoss(time);
    drawLasers(time);
    // car
    Player& p = G.pl;
    if (!(G.failed && G.failReason == 0)) {
        bool blink = p.invuln > 0 && fmodf(time, 0.12f) < 0.06f;
        float sc = G.shrinkT > 0 ? 0.6f : 1.0f;
        if (!blink) drawVehicle(G.vehicle, p.x, p.y, p.heading, time, sc);
        if (G.shield) { ring(p.x, p.y, 9, 1.2f, C(255, 220, 80), 0.6f + 0.2f * sinf(time * 8)); glow(p.x, p.y, 12, C(255, 200, 80), 0.25f); }
    }
    for (auto& e : G.en) if (e.type == E_CHASER) drawEnemy(e, time);
    for (auto& b : G.bu) { glow(b.x, b.y, b.r * 2.6f, b.col, 0.7f); circleFill(b.x, b.y, b.r, b.col); circleFill(b.x - 0.5f, b.y - 0.5f, b.r * 0.5f, C(255, 255, 255)); }
    drawParticles();
}

static void applyShake() {
    int sx = (int)roundf(rnd(-1, 1) * G.shake * 0.5f), sy = (int)roundf(rnd(-1, 1) * G.shake * 0.5f);
    if (sx == 0 && sy == 0) return;
    static uint32_t tmp[W * H];
    memcpy(tmp, FB, sizeof FB);
    for (int y = 0; y < H; y++) {
        int yy = tclamp(y - sy, 0, H - 1);
        for (int x = 0; x < W; x++) FB[y * W + x] = tmp[yy * W + tclamp(x - sx, 0, W - 1)];
    }
}

static std::string fmtTime(float t) {
    if (t < 0) t = 0;
    int m = (int)(t / 60); float s = t - m * 60;
    return fmt("%d:%04.1f", m, s);
}

static void drawHUD(float time) {
    const uint32_t WH = C(255, 255, 255), GR = C(190, 190, 210), YE = C(255, 220, 80), OR = C(255, 150, 40);
    rectBlend(0, 0, W, 19, C(10, 6, 16), 0.55f);
    text(5, 3, fmt("SECTION %d", G.section + 1), 1, YE, OR);
    text(5, 11, G.sd.name, 1, WH, GR);
    text(5, 34, vehName(G.vehicle), 1, C(120, 255, 200), C(60, 200, 150));
    if (G.sd.boss) {
        Boss& b = G.boss;
        int bw = 200, bx = W / 2 - bw / 2;
        textC(W / 2, 2, BOSS_NAMES[b.kind], 1, C(255, 120, 140), C(255, 60, 90));
        rectFill(bx - 1, 11, bw + 2, 6, C(16, 10, 20));
        float f = tmax(0.0f, b.hp) / b.maxhp;
        rectFill(bx, 12, (int)(bw * f), 4, b.phase == 2 ? C(255, 60, 90) : C(255, 120, 60));
        rectFill(bx, 12, (int)(bw * f), 1, C(255, 220, 200));
        for (int i = 1; i < (int)b.maxhp; i++) rectFill(bx + bw * i / (int)b.maxhp, 12, 1, 4, C(16, 10, 20));
    } else {
        // checkpoints passed, and a pip for each one
        float lf = G.lapFlash > 0 ? G.lapFlash : 0;
        uint32_t lc = lf > 0 && fmodf(time, 0.2f) < 0.1f ? C(255, 255, 255) : YE;
        bool last = G.secCpDone >= G.secCps - 1;
        textC(W / 2, 2, last ? std::string("SECTION END AHEAD") : fmt("CHECKPOINT %d/%d", G.secCpDone + 1, G.secCps), 1, lc, OR);
        int n = G.secCps, pw = tmin(14, 220 / tmax(1, n)), bx = W / 2 - n * pw / 2;
        for (int i = 0; i < n; i++) {
            bool done = i < G.secCpDone, isNext = i == G.secCpDone;
            uint32_t c = done ? C(80, 255, 255) : isNext ? (fmodf(time, 0.5f) < 0.25f ? C(255, 255, 255) : C(80, 160, 180)) : C(50, 50, 70);
            if (i == n - 1) { rectFill(bx + i * pw + 1, 11, pw - 2, 6, C(16, 10, 20)); for (int q = 0; q < 4; q++) rectFill(bx + i * pw + 2 + (q & 1) * 3, 12 + (q >> 1) * 2, 3, 2, ((q == 0 || q == 3) ^ done) ? C(250, 250, 250) : C(20, 20, 24)); }
            else { rectFill(bx + i * pw + 1, 11, pw - 2, 6, C(16, 10, 20)); rectFill(bx + i * pw + 2, 12, pw - 4, 4, c); }
        }
        // where's the next ring? an arrow at the screen edge when it's out of view
        {
            float cs = cpS(G.cpNext);
            if (cs < G.tr.head - 2) {
                TFrame f = trackFrame(G.tr, cs);
                if (f.x < 16 || f.x > W - 16 || f.y < 30 || f.y > H - 16) {
                    float dx = f.x - G.pl.x, dy = f.y - G.pl.y, a = atan2f(dy, dx);
                    float ux = cosf(a), uy = sinf(a);
                    float tx = (ux > 0 ? (W - 22 - G.pl.x) : (22 - G.pl.x)) / (fabsf(ux) > 1e-3f ? ux : 1e-3f);
                    float ty = (uy > 0 ? (H - 22 - G.pl.y) : (36 - G.pl.y)) / (fabsf(uy) > 1e-3f ? uy : 1e-3f);
                    float t = tmin(fabsf(tx), fabsf(ty));
                    float ax = G.pl.x + ux * t, ay = G.pl.y + uy * t;
                    uint32_t c = last ? C(255, 255, 255) : C(80, 255, 255);
                    float pu = 0.7f + 0.3f * sinf(time * 8);
                    glow(ax, ay, 12, c, 0.4f * pu);
                    triFill(ax + ux * 8, ay + uy * 8, ax - ux * 4 - uy * 6, ay - uy * 4 + ux * 6, ax - ux * 4 + uy * 6, ay - uy * 4 - ux * 6, c);
                    int dist = (int)(sqrtf(dx * dx + dy * dy) / 10);
                    textC((int)(ax - ux * 14), (int)(ay - uy * 14) - 3, fmt("%dM", dist), 1, C(255, 255, 255), C(200, 230, 240));
                }
            }
        }
        if (G.offroad && !G.cleared && !G.failed) textC((int)G.pl.x, (int)G.pl.y + 12, "OFF ROAD", 1, C(255, 200, 120), C(200, 130, 60), 0.6f);
    }
    float tl = G.timeLeft;
    uint32_t tc = tl < 10 && fmodf(time, 0.5f) < 0.25f ? C(255, 70, 70) : WH;
    textR(W - 6, 3, fmtTime(tl), 2, tc, tl < 10 ? C(255, 90, 90) : GR);
    // hearts + shield
    for (int i = 0; i < G.maxHearts; i++) if (i < G.hearts || i < 3) drawHeart(6 + i * 10, 24, C(255, 60, 80), i >= G.hearts);
    if (G.shield) { circleFill(60, 27, 4, C(255, 210, 70)); text(58, 24, "S", 1, C(255, 255, 255), C(240, 240, 240)); }
    textR(W - 6, 23, fmt("GEMS %d", G.gems), 1, YE, OR);
    textR(W - 6, 32, fmt("SCORE %d", G.score), 1, WH, GR);
    // active perks
    struct PT { int type; float t, max; } pts[4] = { { P_SLOW, G.slowT, 6 }, { P_WIDE, G.wideT, 8 }, { P_MAGNET, G.magnetT, 10 }, { P_SHRINK, G.shrinkT, 8 } };
    int py = H - 14;
    for (auto& pt : pts) {
        if (pt.t <= 0) continue;
        uint32_t c = PERK_COL[pt.type];
        circleFill(10, (float)py + 3, 5, c);
        char s[2] = { PERK_ICON[pt.type], 0 }; text(8, py, s, 1, WH, WH);
        text(19, py, PERK_NAMES[pt.type], 1, WH, GR);
        rectFill(19, py + 9, 50, 2, C(30, 20, 40)); rectFill(19, py + 9, (int)(50 * pt.t / pt.max), 2, c);
        py -= 16;
    }
    // wrong way
    if (G.msgT > 0) {
        float a = tmin(1.0f, G.msgT * 2);
        textC((int)G.tr.cx, (int)G.tr.cy - 8, G.msg, 2, YE, OR, a);
    }
    if (G.countdown > 0 && G.started == false) {
        int n = (int)ceilf(G.countdown);
        float f = G.countdown - floorf(G.countdown);
        int sc = 5 + (int)(f * 3);
        textC((int)G.tr.cx, (int)G.tr.cy - sc * 4, fmt("%d", n), sc, C(255, 255, 255), YE);
    } else if (G.goT > 0) {
        textC((int)G.tr.cx, (int)G.tr.cy - 24, "GO!", 6, C(120, 255, 140), C(40, 200, 80), tmin(1.0f, G.goT * 3));
    }
    // between sections: a big banner (section name, upgrades, boss warnings), and a white flash when the world changes
    if (G.flashT > 0) rectBlend(0, 0, W, H, C(255, 255, 255), tmin(1.0f, G.flashT / 0.5f) * 0.7f);
    if (G.bannerT > 0 && !G.failed) {
        float a = tmin(1.0f, G.bannerT * 2) * tmin(1.0f, (3.2f - G.bannerT) * 5);
        bool warn = G.sd.boss && strncmp(G.banner, "WARNING", 7) == 0;
        uint32_t c0 = warn ? (fmodf(time, 0.3f) < 0.15f ? C(255, 80, 90) : C(255, 255, 255)) : C(255, 255, 140);
        rectBlend(0, 58, W, 50, C(10, 4, 20), 0.55f * a);
        textC(W / 2, 64, G.banner, 3, c0, warn ? C(200, 30, 50) : C(255, 160, 40), a);
        textC(W / 2, 92, G.banner2, 1, WH, GR, a);
    }
    if (G.hitFlash > 0) {
        float a = G.hitFlash / 0.35f * 0.35f;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            float dx = (x - W / 2) / (float)(W / 2), dy = (y - H / 2) / (float)(H / 2), v = dx * dx + dy * dy;
            if (v > 0.5f) pblend(x, y, C(255, 30, 40), a * tmin(1.0f, (v - 0.5f) * 1.5f));
        }
    }
}
