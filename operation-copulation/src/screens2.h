// screens2.h - RIG, OBSERVE (pick, setup, imaging) and DARKROOM screens, plus the physics overlay.
#pragma once
#include "screens.h"

// ============================================================ RIG
template<class F> static int cycleOwned(int cur, int n, int dir, F owned) { for (int k = 1; k <= n; k++) { int i = ((cur + dir * k) % n + n) % n; if (owned(i)) return i; } return cur; }

static void drawFovSketch(int x, int y, int w, int h, const Rig& r, int target) {
    cv->fill(x, y, w, h, pal::bg); cv->rect(x, y, w, h, pal::line);
    const TargetDef& T = TARGETS[target];
    float tw = T.majA * 60, th = T.minA * 60;
    float span = tmax(tmax(r.fovW, tw) * 1.25f, tmax(r.fovH, th) * 1.25f * w / h);
    float s = w / span; int cx = x + w / 2, cy = y + h / 2;
    // target outline
    float pa = deg2rad(T.pa);
    for (int i = 0; i < 180; i++) { float a = i / 180.0f * 2 * PI; float u = cosf(a) * tw / 2, v = sinf(a) * th / 2; float px = u * cosf(pa) - v * sinf(pa), py = u * sinf(pa) + v * cosf(pa); cv->put(cx + (int)(px * s), cy - (int)(py * s), pal::ha); }
    int fw = (int)(r.fovW * s), fh = (int)(r.fovH * s);
    cv->rect(cx - fw / 2, cy - fh / 2, fw, fh, pal::accent);
    // moon for scale
    int mr = (int)(930 * s); if (mr > 2 && mr < w) { cv->circle(x + 4 + mr, y + h - 4 - mr, mr, pal::faint); cv->text(x + 8 + 2 * mr, y + h - 12, "Moon", pal::faint); }
    cv->text(x + 4, y + 4, T.name, pal::ha);
    cv->textR(x + w - 4, y + 4, "your field", pal::accent);
}

static void drawRig() {
    panel(10, 32, 470, 484, "LOADOUT");
    int y = 58;
    int d;
    if ((d = stepper(22, y, 446, "Mount", MOUNTS[G->mount].name))) G->mount = cycleOwned(G->mount, NMOUNT, d, [](int i) { return G->ownMount[i]; }); y += 22;
    if ((d = stepper(22, y, 446, "Optics", OPTICS[G->optic].name))) G->optic = cycleOwned(G->optic, NOPTIC, d, [](int i) { return G->ownOptic[i]; }); y += 22;
    if ((d = stepper(22, y, 446, "Camera", CAMERAS[G->camera].name))) G->camera = cycleOwned(G->camera, NCAMERA, d, [](int i) { return G->ownCam[i]; }); y += 22;
    if ((d = stepper(22, y, 446, "Filter", FILTERS[G->filter].name))) G->filter = cycleOwned(G->filter, NFILTER, d, [](int i) { return G->ownFilter[i]; }); y += 22;
    std::string gl = CAMERAS[G->camera].dslr ? fmt("ISO %d", 400 << G->gain) : fmt("gain %d", G->gain * 100);
    if ((d = stepper(22, y, 446, "Gain", gl, "Higher gain: less read noise, but a smaller full well (saturates sooner)."))) G->gain = clampi(G->gain + d, 0, 3); y += 28;
    cv->text(22, y, "Accessories (click to fit / remove)", pal::accent); y += 14;
    int col = 0;
    for (int i = 0; i < NACC; i++) if (G->ownAcc[i]) {
        bool v = G->accOn[i]; checkbox(26 + col * 225, y, ACCS[i].name, v, ACCS[i].blurb); G->accOn[i] = v;
        if (++col == 2) { col = 0; y += 15; }
    }
    if (col) y += 15;
    bool any = false; for (int i = 0; i < NACC; i++) any |= G->ownAcc[i]; if (!any) { cv->text(26, y, "None yet: buy or build some.", pal::faint); y += 15; }
    y += 8;
    Rig r = gameRig(*G, G->filter, G->gain, 8);
    if (r.weight > r.payload) { y = para(22, y, 446, fmt("Warning: %.1f kg on a mount rated for %.1f kg. Expect wobble and worse tracking.", r.weight, r.payload), pal::bad) + 4; }
    if (MOUNTS[G->mount].type != MT_EQ && accActive(*G, ACC_GUIDER)) y = para(22, y, 446, "The autoguider needs an equatorial mount to steer.", pal::bad) + 4;
    if (accActive(*G, ACC_REDUCER) && OPTICS[G->optic].type != OT_SCT) y = para(22, y, 446, "The 0.63× reducer only fits the SCT.", pal::faint) + 4;
    if (accActive(*G, ACC_COMA) && OPTICS[G->optic].type != OT_NEWT) y = para(22, y, 446, "The coma corrector is made for Newtonians.", pal::faint) + 4;
    int sy = tmax(y, 330);
    if ((d = stepper(22, sy, 446, "Compare with", TARGETS[G->rigTarget].name))) G->rigTarget = (G->rigTarget + d + NTARGET) % NTARGET;
    drawFovSketch(22, sy + 22, 446, 516 - (sy + 22) - 8, r, G->rigTarget);

    panel(488, 32, 462, 484, "WHAT THIS RIG DOES");
    auto L = rigPhysics(r, 2.5f, TARGETS[G->rigTarget].dec);
    int yy = 56; for (auto& s : L) yy = para(500, yy, 440, s, pal::cool) + 2;
    yy += 4;
    // per-pixel photon budget on a mag-20 per arcsec^2 patch
    float sb[NB] = { sbLin(21), sbLin(21), sbLin(21), 0, 0 }; float rt[3]; sbToRate(r, sb, rt);
    float sky[3]; for (int b = 0; b < 3; b++) sky[b] = sbLin(19.6f); float sr[3]; skyRate(r, sky, sr);
    float S = 0, B = 0; for (int c = 0; c < r.C; c++) { S += rt[c]; B += sr[c]; }
    yy = para(500, yy, 440, fmt("Photon budget per pixel for a faint 21 mag/\"² nebula under a Bortle-6 sky (19.6 mag/\"²):  target %.3f e-/s, sky %.2f e-/s. Each photon count N carries √N of shot noise.", S, B), pal::text) + 2;
    float t10 = 10 * r.rn * r.rn / tmax(1e-4f, B);
    yy = para(500, yy, 440, fmt("Sub length to bury read noise (sky ≥ 10 × RN² = %.0f e-): %s. Longer than that gains almost nothing; shorter wastes SNR to read noise.", 10 * r.rn * r.rn, expStr(t10).c_str()), pal::text) + 2;
    float hours = 0; { float snr = 0; float t = 0; while (snr < 20 && t < 200 * 3600) { t += 600; snr = S * t / sqrtf((S + B + darkRate(r, r.sensorT) * r.C) * t + r.rn * r.rn * r.C * t / tmax(1.0f, t10)); } hours = t / 3600; }
    para(500, yy, 440, fmt("Time to reach SNR 20 on it: about %s.", hours >= 200 ? "forever" : durStr(hours * 3600).c_str()), pal::accent);
}

// ============================================================ OBSERVE: pick
static void drawAltGraph(int x, int y, int w, int h, int target, int site, int day, float tNow, const Night* n) {
    cv->fill(x, y, w, h, pal::bg); cv->rect(x, y, w, h, pal::line);
    float L = nightLenH(day) * 3600;
    // grid: altitude 0..90
    for (int a = 30; a <= 60; a += 30) { int yy = y + h - 2 - (int)(a / 90.0f * (h - 4)); for (int k = 0; k < w; k += 3) cv->put(x + k, yy, pal::line); cv->text(x + 2, yy - 9, fmt("%d°", a).c_str(), pal::faint); }
    for (int hr = 0; hr < 24; hr++) {
        float t = fmodf(hr - clockHour(day, 0) + 48, 24) * 3600; if (t > L) continue;
        int px = x + (int)(t / L * w); cv->vline(px, y + h - 4, y + h - 2, pal::dim); if (hr % 2 == 0) cv->text(px - 5, y + h + 2, fmt("%02d", hr).c_str(), pal::faint);
    }
    // clouds
    if (n) for (int k = 0; k < w; k++) { float t = (float)k / w * L; float tr = cloudTrans(n->cond, t); if (tr < 0.95f) cv->vline(x + k, y + 1, y + 1 + (int)((1 - tr) * 14), 0xFF6A7080); }
    // moon
    int prevY = -1;
    for (int k = 0; k < w; k++) {
        float t = (float)k / w * L; float mra, mdec; moonRaDec(day, t, mra, mdec);
        float a = altitude(mra, mdec, lstAt(day, t), SITES[site].lat);
        if (a > 0 && k % 2 == 0) cv->put(x + k, y + h - 2 - (int)(a / 90 * (h - 4)), 0xFFB8A860);
        float ra, dec; targetRaDec(TARGETS[target], day, t, ra, dec);
        float ta = altitude(ra, dec, lstAt(day, t), SITES[site].lat);
        int yy = y + h - 2 - (int)(clampf(ta, -5, 90) / 90 * (h - 4));
        if (ta > -5) { u32 c = ta > 30 ? pal::good : ta > 15 ? pal::accent : pal::bad; if (prevY >= 0) cv->vline(x + k, tmin(prevY, yy), tmax(prevY, yy), c); else cv->put(x + k, yy, c); prevY = yy; } else prevY = -1;
    }
    if (tNow >= 0) { int px = x + (int)(tNow / L * w); cv->vline(px, y + 1, y + h - 2, pal::text); }
    cv->textR(x + w - 3, y + 3, "target (green above 30°)  moon (yellow)  clouds (grey)", pal::faint);
}

static void drawPick() {
    panel(10, 32, 470, 484, "TARGET");
    int y = 56;
    for (int i = 0; i < NTARGET; i++) {
        const TargetDef& T = TARGETS[i]; bool sel = G->pickTarget == i;
        float hu = T.kind == TK_MOON ? hoursUp(i, G->day, G->pickSite, 15) : hoursUp(i, G->day, G->pickSite);
        bool job = false; for (auto& j : G->jobs) if (j.state == 1 && j.target == i) job = true;
        if (over(18, y, 454, 27) && g_in.clicked) { G->pickTarget = i; g_in.clicked = false; sfx(SFX_CLICK); }
        cv->bevel(18, y, 454, 27, sel ? 0xFF1C2438 : pal::panel2, sel ? pal::accent : pal::line, 3);
        cv->text(26, y + 4, T.name, hu > 0.5f ? pal::text : pal::faint);
        cv->text(26, y + 15, T.kind == TK_MOON ? fmt("%.0f%% lit", moonIllum(G->day) * 100).c_str() : fmt("%.0f' · dec %+.0f°", T.majA, T.dec).c_str(), pal::faint);
        int bw = (int)(hu / 11 * 150); cv->fill(300, y + 10, 150, 6, pal::bg); cv->fill(300, y + 10, bw, 6, hu > 2 ? pal::good : pal::accent);
        cv->text(260, y + 9, fmt("%.1fh", hu).c_str(), pal::dim);
        if (job) cv->text(456, y + 9, "$", pal::good);
        y += 29;
    }
    panel(488, 32, 462, 484, "SITE & TONIGHT");
    y = 56;
    for (int i = 0; i < NSITE; i++) {
        const SiteDef& s = SITES[i]; bool sel = G->pickSite == i;
        NightCond fc = makeNight(G->day, i, true);
        if (over(496, y, 446, 30) && g_in.clicked) { G->pickSite = i; g_in.clicked = false; sfx(SFX_CLICK); }
        cv->bevel(496, y, 446, 30, sel ? 0xFF1C2438 : pal::panel2, sel ? pal::accent : pal::line, 3);
        cv->text(504, y + 5, s.name, pal::text);
        cv->textR(934, y + 5, s.cost ? money(s.cost).c_str() : "free", s.cost <= G->money ? pal::good : pal::bad);
        cv->text(504, y + 17, fmt("Bortle %d (%.1f mag/\"²)  seeing ~%.1f\"  forecast %.0f%% cloud", s.bortle, s.skyMag, s.seeing, fc.cloud * 100).c_str(), pal::dim);
        y += 33;
    }
    y += 2;
    y = para(500, y, 436, SITES[G->pickSite].blurb, pal::faint) + 4;
    cv->text(500, y, fmt("%s: dusk %s, dawn %s (%.1f h dark).  Moon %.0f%% lit.", dateStr(G->day).c_str(), clockStr(G->day, 0).c_str(), clockStr(G->day, nightLenH(G->day) * 3600).c_str(), nightLenH(G->day), moonIllum(G->day) * 100).c_str(), pal::text); y += 14;
    drawAltGraph(500, y, 436, 120, G->pickTarget, G->pickSite, G->day, -1, 0); y += 136;
    Rig r = gameRig(*G, G->filter, G->gain, 8);
    y = para(500, y, 436, fmt("Rig: %s on %s, %s. Field %s.", OPTICS[G->optic].name, MOUNTS[G->mount].name, CAMERAS[G->camera].name, r.fovW > 7200 ? fmt("%.1f° × %.1f°", r.fovW / 3600, r.fovH / 3600).c_str() : fmt("%.0f' × %.0f'", r.fovW / 60, r.fovH / 60).c_str()), pal::dim);
    bool up = hoursUp(G->pickTarget, G->day, G->pickSite, 15) > 0.2f;
    bool afford = G->money >= SITES[G->pickSite].cost;
    if (button(500, 484, 200, 24, SITES[G->pickSite].cost ? fmt("Drive out (%s)", money(SITES[G->pickSite].cost).c_str()).c_str() : "Set up in the yard", up && afford)) {
        beginNight(*G, G->pickSite, G->pickTarget); saveGame(*G);
    }
    if (!up) cv->text(710, 492, "Not up tonight.", pal::bad); else if (!afford) cv->text(710, 492, "Can't afford the trip.", pal::bad);
}

// ============================================================ OBSERVE: setup tools
static void makePreview(Night& n, int day) {
    n.previewDirty = false;
    const Rig& r = n.rig; int W = r.W / 2, H = r.H / 2; float sc = r.scale * 2; const TargetDef& T = TARGETS[n.target];
    std::vector<float> img(3 * W * H, 0);
    float ra, dec; targetRaDec(T, day, n.t, ra, dec);
    float alt = altitude(ra, dec, lstAt(day, n.t), SITES[n.site].lat);
    float sky[3]; skyFlux(n.site, day, n.t, tmax(alt, 5.0f), ra, dec, 1, sky); float sr[3]; skyRate(r, sky, sr);
    float e = tmin(60.0f, EXPOSURES[n.plan.expIdx]);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float sx = n.g.fx + (x + 0.5f - W * 0.5f) * sc, sy = n.g.fy - (y + 0.5f - H * 0.5f) * sc;
        float sb[NB]; targetSB(T, sx, sy, day, sb); float rt[3]; sbToRate(r, sb, rt);
        for (int c = 0; c < 3; c++) { int cc = r.C == 1 ? 0 : c; img[c * W * H + y * W + x] = (rt[cc] + sr[cc]) * e; }
    }
    std::vector<Star> st; makeStars(T, n.g.fx, n.g.fy, r.fovW * 0.55f, r.fovH * 0.55f, 15, st);
    float A = effArea(r);
    for (auto& s : st) {
        float ph[NB]; starPhotons(s.mag, s.bv, ph);
        int px = (int)(W * 0.5f + (s.x - n.g.fx) / sc), py = (int)(H * 0.5f - (s.y - n.g.fy) / sc);
        if (px < 0 || py < 0 || px >= W || py >= H) continue;
        for (int c = 0; c < 3; c++) { int cc = r.C == 1 ? 0 : c; float v = 0; for (int b = 0; b < NB; b++) v += ph[b] * r.resp[cc][b]; v *= A * e / sq(r.k * 2);
            img[c * W * H + py * W + px] += v; }
    }
    std::vector<u32> small; quickStretch(img.data(), W, H, 3, small);
    n.preview.resize(W * 2 * H * 2); n.pvW = W * 2; n.pvH = H * 2;
    for (int y = 0; y < H * 2; y++) for (int x = 0; x < W * 2; x++) n.preview[y * W * 2 + x] = small[(y / 2) * W + x / 2];
}

static void drawPolarView(Night& n, int x, int y, int w, int h) {
    cv->fill(x, y, w, h, 0xFF05070C);
    bool cam = accActive(*G, ACC_POLARCAM);
    float scale = cam ? 6.0f : 1.6f;    // px per arcmin
    int cx = x + w / 2, cy = y + h / 2;
    cv->circle(cx, cy, 140, pal::line2); cv->circle(cx, cy, 70, pal::line);
    cv->hline(cx - 150, cx + 150, cy, pal::line); cv->vline(cx, cy - 150, cy + 150, pal::line);
    for (int a = 0; a < 360; a += 30) { float r = deg2rad((float)a); cv->line(cx + (int)(cosf(r) * 132), cy + (int)(sinf(r) * 132), cx + (int)(cosf(r) * 140), cy + (int)(sinf(r) * 140), pal::line2); }
    // where Polaris should be is the reticle centre; where it is shows the mount's error
    float wob = cam ? 0 : 1.2f;
    float px = cx + n.paX * scale + wob * sinf(G->time * 7), py = cy + n.paY * scale + wob * cosf(G->time * 5.3f);
    int R = cam ? 2 : 3;
    for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) { float d = sqrtf((float)i * i + j * j); float v = expf(-d * d / (2 * R * R)); if (v > 0.05f) cv->blend((int)px + i, (int)py + j, 0xFFF0F4FF, v); }
    cv->circle(cx, cy, 5, pal::good);
    cv->text(x + 8, y + 8, cam ? "POLAR ALIGNMENT CAMERA (plate-solved)" : "POLAR SCOPE (by eye)", pal::dim);
    if (cam) cv->text(x + 8, y + 20, fmt("Error: %.1f'  (alt %+.1f', az %+.1f')", paErr(n), -n.paY, n.paX).c_str(), pal::accent);
    else cv->text(x + 8, y + 20, "Put Polaris in the green circle. Through an eyepiece you can't judge much better than a few arcminutes.", pal::faint);
}

static void drawFocusView(Night& n, int x, int y, int w, int h, bool live) {
    cv->fill(x, y, w, h, 0xFF05070C);
    const Rig& r = n.rig;
    float T = nightTemp(n.cond, n.t, G->day);
    float def = n.focusPos + r.thermal * (T - n.focusT) + r.modFocusErr;
    float see = n.cond.seeing * (1 + 0.1f * sinf(G->time * 3.1f) + 0.05f * sinf(G->time * 11.0f));
    float fwhm = sqrtf(sq(see) + sq(r.blur) + sq(airyFWHM(r.D, 550)));
    float sig = tmax(0.4f, fwhm / 2.355f / r.plate);
    float dr = (float)(fabsf(def) / r.N / r.FL * ARCSEC_PER_RAD) * 0.5f / r.plate;
    const int Z = 64; static float img[Z * Z]; static RNG nr(5);
    float cx = Z / 2.0f + 0.3f * sinf(G->time * 2.3f), cy = Z / 2.0f + 0.3f * cosf(G->time * 1.7f);
    bool mask = accActive(*G, ACC_BAHTINOV) && G->diy.built[1];
    for (int j = 0; j < Z; j++) for (int i = 0; i < Z; i++) {
        float dx = i + 0.5f - cx, dy = j + 0.5f - cy; float rr = sqrtf(dx * dx + dy * dy); float v;
        if (dr > sig * 1.2f && dr > 0.8f) v = smooth(dr + sig, dr - sig, rr) * (r.obs > 0 ? smooth(dr * r.obs - sig, dr * r.obs + sig, rr) : 1.0f) / (PI * dr * dr) * 2 * PI * sig * sig;
        else v = expf(-rr * rr / (2 * sig * sig));
        if (mask) {
            // three diffraction spikes; the middle one shifts sideways with defocus
            float off = 9.0f / 32 * (r.D / r.FL) * def / (CAMERAS[r.camera].pix * 1e-3f) * 6.0f;
            float q = r.bahtQ;
            auto spike = [&](float ang, float o) { float c = cosf(ang), s = sinf(ang); float along = dx * c + dy * s, across = -dx * s + dy * c - o; return expf(-across * across / (2 * sq(sig * 0.6f))) * expf(-fabsf(along) / (Z * 0.35f * (0.4f + q))) * 0.35f * (0.3f + 0.7f * q); };
            v += spike(0.35f, 0) + spike(-0.35f, 0) + spike(0, off);
        }
        img[j * Z + i] = v + 0.004f * nr.gauss();
    }
    int S = tmin(w, h) / Z; if (S < 1) S = 1;
    int ox = x + (w - Z * S) / 2, oy = y + (h - Z * S) / 2;
    for (int j = 0; j < Z; j++) for (int i = 0; i < Z; i++) { float v = sqrtf(clampf(img[j * Z + i], 0, 1)); u32 c = RGBf(v, v, v * 1.05f); cv->fill(ox + i * S, oy + j * S, S, S, c); }
    float hfr = 0.5f * sqrtf(sq(fwhm / r.plate) + sq(dr * 1.4f));
    float shown = hfr * (1 + 0.05f * sinf(G->time * 9.7f));
    cv->text(x + 8, y + 8, mask ? "Bahtinov mask on a bright star (1:1 pixels, magnified)" : "Bright star, 1:1 pixels, magnified", pal::dim);
    cv->text(x + 8, y + 20, fmt("HFR %.2f px   (%.1f\" FWHM seeing now)", shown, see).c_str(), pal::accent);
    cv->text(x + 8, y + h - 14, fmt("Focuser at %.3f mm   critical focus zone ±%.0f µm", 25.0f + n.focusPos, cfzMM(r.N) * 500).c_str(), pal::faint);
    (void)live;
}

static void focusNudge(Night& n, float mm) {
    float T = nightTemp(n.cond, n.t, G->day);
    n.focusPos += n.rig.thermal * (T - n.focusT); n.focusT = T;   // rebase to now
    n.focusPos += mm; n.t += 3; n.focusDone = true;
}

static void drawNightHeader(Night& n, int x, int y) {
    const SiteDef& s = SITES[n.site];
    float T = nightTemp(n.cond, n.t, G->day);
    float ra, dec; targetRaDec(TARGETS[n.target], G->day, n.t, ra, dec); float az;
    float alt = altitude(ra, dec, lstAt(G->day, n.t), s.lat, &az);
    float sky[3]; skyFlux(n.site, G->day, n.t, tmax(alt, 5.0f), ra, dec, cloudTrans(n.cond, n.t), sky);
    float skyMag = -2.5f * log10f(sky[1] / F0);
    float mra, mdec; moonRaDec(G->day, n.t, mra, mdec); float malt = altitude(mra, mdec, lstAt(G->day, n.t), s.lat);
    cv->text(x, y, s.name, pal::accent, 1);
    cv->textR(x + 440, y, clockStr(G->day, n.t).c_str(), pal::text, 2);
    y += 16;
    cv->text(x, y, fmt("Air %.1f°C  dew point %.1f°C  wind %.0f m/s  seeing %.1f\"", T, n.cond.T0 - n.cond.dewSpread, n.cond.wind, n.cond.seeing).c_str(), pal::dim); y += 11;
    cv->text(x, y, fmt("Sky %.2f mag/\"² here  clouds %.0f%%  moon %s", skyMag, (1 - cloudTrans(n.cond, n.t)) * 100, malt > 0 ? fmt("up %.0f°, %.0f%% lit", malt, moonIllum(G->day) * 100).c_str() : "down").c_str(), pal::dim); y += 11;
    cv->text(x, y, fmt("%s: alt %.0f°, airmass %.2f", TARGETS[n.target].name, alt, alt > 0 ? airmass(alt) : 99.0f).c_str(), alt > 30 ? pal::good : alt > 15 ? pal::accent : pal::bad);
}

struct Predict { float S, B, D, R2, snrSub, peak, trail, satPerHour, sky10; int subs; float snrTot; float tSat; };
static Predict predict(Night& n) {
    Predict p; const Rig& r = n.rig; const TargetDef& T = TARGETS[n.target];
    float e = EXPOSURES[n.plan.expIdx];
    float ra, dec; targetRaDec(T, G->day, n.t, ra, dec);
    float alt = tmax(10.0f, altitude(ra, dec, lstAt(G->day, n.t), SITES[n.site].lat)); float X = airmass(alt);
    float sb[NB]; charSB(T, G->day, sb); float rt[3]; sbToRate(r, sb, rt);
    float sky[3]; skyFlux(n.site, G->day, n.t, alt, ra, dec, 1, sky); float sr[3]; skyRate(r, sky, sr);
    float ext = powf(10.0f, -0.4f * 0.17f * X);
    p.S = 0; p.B = 0; for (int c = 0; c < r.C; c++) { p.S += rt[c] * e * ext; p.B += sr[c] * e; }
    p.D = darkRate(r, r.sensorT) * e * r.C; p.R2 = r.rn * r.rn * r.C;
    p.snrSub = p.S / sqrtf(p.S + p.B + p.D + p.R2);
    // brightest star peak
    float bm = T.kind == TK_WIDE_ORION ? 0.2f : T.kind == TK_WIDE_CYGNUS ? 1.2f : T.kind == TK_PLEIADES ? 2.9f : T.kind == TK_HORSEHEAD ? 1.8f : 6.5f;
    float ph[NB]; starPhotons(bm, 0, ph); float E = 0; for (int b = 0; b < NB; b++) E += ph[b] * r.resp[r.C == 3 ? 1 : 0][b]; E *= effArea(r) * e * ext;
    float fw = sqrtf(sq(n.cond.seeing * powf(X, 0.6f)) + sq(r.blur) + sq(airyFWHM(r.D, 550))); float sg = tmax(0.5f, fw / 2.355f / r.plate);
    p.peak = E / (2 * PI * sg * sg) + p.B / r.C;
    if (T.kind == TK_MOON) { p.peak = rt[r.C == 3 ? 1 : 0] * e * ext + p.B / r.C; }
    // trailing estimate
    const MountDef& m = MOUNTS[r.mount];
    float pa = paErr(n);
    if (r.mtype == MT_TRIPOD) p.trail = SIDEREAL * cosf(deg2rad(dec)) * e;
    else if (r.mtype == MT_EQ && r.acc[ACC_GUIDER]) p.trail = 0;
    else p.trail = PI * m.pe / m.period * e * 0.7f + 0.00436f * pa * e + (r.mtype == MT_BARNDOOR ? fabsf(r.barnErr) * SIDEREAL * e : 0);
    if (r.mtype == MT_ALTAZ) { float az; altitude(ra, dec, lstAt(G->day, n.t), SITES[n.site].lat, &az); float w = (float)(2 * PI / 86164.0) * cosf(deg2rad(SITES[n.site].lat)) * cosf(az) / tmax(0.15f, cosf(deg2rad(alt))); p.trail += w * e * r.fovW * 0.5f; }
    p.satPerHour = 1.5e-4f * 2 * r.fovW * r.fovH / (3600.0f * 3600.0f) * 3600;
    p.sky10 = 10 * r.rn * r.rn / tmax(1e-6f, p.B / r.C / e);
    float L = nightLenH(G->day) * 3600 - n.t; float sub = e + frameOverhead(r, n.plan);
    p.subs = n.plan.untilDone ? (int)(L / sub) : n.plan.count;
    p.snrTot = p.snrSub * sqrtf((float)tmax(1, p.subs));
    p.tSat = 0;
    return p;
}

static void drawNightSetup() {
    Night& n = G->night;
    // left: view
    int vx = 10, vy = 32, vw = 480, vh = 320;
    cv->bevel(vx, vy, vw, vh, 0xFF05070C, pal::line, 4);
    if (n.tool == NT_PA) drawPolarView(n, vx + 2, vy + 2, vw - 4, vh - 4);
    else if (n.tool == NT_FOCUS) drawFocusView(n, vx + 2, vy + 2, vw - 4, vh - 4, true);
    else {
        if (n.previewDirty) makePreview(n, G->day);
        int ox = vx + (vw - n.pvW) / 2, oy = vy + (vh - n.pvH) / 2;
        blit(n.preview, n.pvW, n.pvH, ox, oy);
        const Rig& r = n.rig;
        // target outline
        const TargetDef& T = TARGETS[n.target]; float pa = deg2rad(T.pa); float s = 1.0f / r.scale;
        if (T.kind != TK_WIDE_CYGNUS && T.kind != TK_WIDE_ORION)
            for (int i = 0; i < 160; i++) { if (i % 4 > 1) continue; float a = i / 160.0f * 2 * PI; float u = cosf(a) * T.majA * 30, v = sinf(a) * T.minA * 30; float px = u * cosf(pa) - v * sinf(pa), py = u * sinf(pa) + v * cosf(pa);
                cv->put(ox + n.pvW / 2 + (int)((px - n.g.fx) * s), oy + n.pvH / 2 - (int)((py - n.g.fy) * s), pal::ha); }
        int lx = ox + (int)n.g.loupeX, ly = oy + (int)n.g.loupeY; int lh = (int)(LOUPE / r.k / 2) + 1;
        cv->rect(lx - lh, ly - lh, 2 * lh + 1, 2 * lh + 1, pal::accent);
        cv->text(ox + 4, oy + 4, fmt("Frame preview: %s × %s", r.fovW > 7200 ? fmt("%.1f°", r.fovW / 3600).c_str() : fmt("%.0f'", r.fovW / 60).c_str(), r.fovH > 7200 ? fmt("%.1f°", r.fovH / 3600).c_str() : fmt("%.0f'", r.fovH / 60).c_str()).c_str(), pal::dim);
        if (n.newProject && over(ox, oy, n.pvW, n.pvH)) {
            G->hint = "Click to place the 1:1 loupe (the orange box): a native-pixel crop that shows star shapes, focus and noise.";
            if (g_in.clicked) { n.g.loupeX = clampf((float)(g_in.mx - ox), LOUPE / r.k / 2 + 1, n.pvW - LOUPE / r.k / 2 - 1); n.g.loupeY = clampf((float)(g_in.my - oy), LOUPE / r.k / 2 + 1, n.pvH - LOUPE / r.k / 2 - 1); g_in.clicked = false; }
        }
    }
    drawAltGraph(10, 358, 480, 140, n.target, n.site, G->day, n.t, &n);

    // right: header + tools
    panel(498, 32, 452, 484);
    drawNightHeader(n, 510, 40);
    int ty = 100;
    const char* tn[4] = { "Polar align", "Focus", "Frame", "Plan" };
    bool paNeeded = n.rig.mtype != MT_TRIPOD && n.rig.mtype != MT_ALTAZ;
    for (int i = 0; i < 4; i++) {
        bool done = i == 0 ? n.paDone : i == 1 ? n.focusDone : false;
        std::string lab = std::string(tn[i]) + (done ? " ✓" : "");
        if (button(510 + i * 108, ty, 104, 20, lab.c_str(), i != 0 || paNeeded, n.tool == i)) { n.tool = i; n.previewDirty = true; }
    }
    int x = 510, y = ty + 30;
    const Rig& r = n.rig;
    if (n.tool == NT_PA) {
        bool cam = accActive(*G, ACC_POLARCAM);
        y = para(x, y, 428, "Point the mount's polar axis at the celestial pole. Any error makes the sky drift slowly across the sensor during long exposures (0.26\"/min per arcminute of error).", pal::text) + 6;
        float step = cam ? 0.2f : 1.0f;
        int bx = x + 60, by = y;
        if (button(bx + 30, by, 28, 20, "↑") || g_in.kp[VK_UP]) n.paY -= step;
        if (button(bx, by + 24, 28, 20, "←") || g_in.kp[VK_LEFT]) n.paX -= step;
        if (button(bx + 60, by + 24, 28, 20, "→") || g_in.kp[VK_RIGHT]) n.paX += step;
        if (button(bx + 30, by + 48, 28, 20, "↓") || g_in.kp[VK_DOWN]) n.paY += step;
        para(x + 170, by, 260, fmt("Altitude and azimuth bolts. Each click moves %.1f'. (Arrow keys work too.)", step), pal::dim);
        y += 80;
        y = para(x, y, 428, fmt("Physics: drift = 15.04\"/s × sin(error). %s", cam ? fmt("Right now: %.1f' → %.2f\"/min of drift.", paErr(n), 0.262f * paErr(n)).c_str() : "You can't see the number by eye. Get it into the circle."), pal::cool) + 6;
        if (button(x, y, 160, 22, fmt("Done (%d min)", cam ? 5 : 10).c_str())) { n.paDone = true; n.t += cam ? 300 : 600; n.tool = NT_FOCUS; }
    } else if (n.tool == NT_FOCUS) {
        y = para(x, y, 428, "Rack the focuser until the star is as small as it gets. Out of focus, a star becomes a disc (a doughnut, if the scope has a central obstruction). The blur diameter is the focus error divided by the f-ratio.", pal::text) + 6;
        float sc = r.otype == OT_LENS ? 0.1f : 1.0f;
        float steps[6] = { -0.5f, -0.05f, -0.005f, 0.005f, 0.05f, 0.5f }; const char* lb[6] = { "<<<", "<<", "<", ">", ">>", ">>>" };
        for (int i = 0; i < 6; i++) if (button(x + i * 52, y, 48, 20, lb[i])) focusNudge(n, steps[i] * sc);
        y += 28;
        y = para(x, y, 428, fmt("Steps: %.3f / %.3f / %.4f mm.  CFZ = 4.88 λ N² = %.0f µm: inside it, the defocus blur is smaller than the diffraction blur.", 0.5f * sc, 0.05f * sc, 0.005f * sc, cfzMM(r.N) * 1000), pal::cool) + 4;
        if (accActive(*G, ACC_BAHTINOV) && G->diy.built[1]) y = para(x, y, 428, fmt("Bahtinov mask fitted (quality %.0f%% for this scope): centre the middle spike between the two outer ones.", r.bahtQ * 100), pal::accent) + 4;
        else y = para(x, y, 428, "Tip: a Bahtinov mask (workbench, $6) makes focus errors visible as a shifted spike.", pal::faint) + 4;
        if (r.thermal > 0.02f) y = para(x, y, 428, fmt("This optic's focus drifts %.2f mm per °C as it cools. Expect to refocus.", r.thermal), pal::faint) + 4;
        if (r.modFocusErr > 0.05f) y = para(x, y, 428, "Your astro-mod glass is the wrong thickness: the lens can't reach focus!", pal::bad) + 4;
        if (r.afStep > 0 && button(x, y, 120, 20, "Autofocus")) { n.focusPos = n.rng.f(-0.5f, 0.5f) * tmax(r.afStep, cfzMM(r.N) * 0.1f); n.focusT = nightTemp(n.cond, n.t, G->day); n.t += 60 + 25 * G->diy.bp[6]; n.focusDone = true; }
        if (button(x + 130, y, 120, 20, "Done")) { n.focusDone = true; n.tool = NT_FRAME; n.previewDirty = true; }
    } else if (n.tool == NT_FRAME) {
        if (n.newProject) {
            y = para(x, y, 428, "Compose the shot. The client wants the whole object in the frame; some want it large. Nudge the pointing, and click the preview to place the 1:1 loupe.", pal::text) + 6;
            float st = r.fovW * 0.05f; int bx = x + 60, by = y;
            if (button(bx + 30, by, 28, 20, "↑")) { n.g.fy += st; n.previewDirty = true; }
            if (button(bx, by + 24, 28, 20, "←")) { n.g.fx -= st; n.previewDirty = true; }
            if (button(bx + 60, by + 24, 28, 20, "→")) { n.g.fx += st; n.previewDirty = true; }
            if (button(bx + 30, by + 48, 28, 20, "↓")) { n.g.fy -= st; n.previewDirty = true; }
            if (button(bx + 110, by + 24, 90, 20, "Centre")) { n.g.fx = n.g.fy = 0; n.previewDirty = true; }
            y += 80;
        } else y = para(x, y, 428, "Continuing an existing project: framing is locked so the new frames stack with the old ones.", pal::accent) + 6;
        float fill; float fit = framingFit(TARGETS[n.target], n.g, r.fovW, r.fovH, &fill);
        y = para(x, y, 428, fmt("Target inside the frame: %.0f%%.  Spans %.0f%% of the frame.", fit * 100, fill * 100), fit > 0.92f ? pal::good : pal::bad) + 2;
        for (auto& j : G->jobs) if (j.state == 1 && j.target == n.target) y = para(x, y, 428, fmt("%s wants: whole object in, %s", j.client.c_str(), j.minFill > 0 ? fmt("spanning ≥ %.0f%%.", j.minFill * 100).c_str() : "any size."), pal::dim) + 2;
        y = para(x, y + 4, 428, fmt("Field = sensor size / focal length: %.1f mm / %.0f mm = %.2f rad = %s across.", CAMERAS[r.camera].pix * CAMERAS[r.camera].wPx / 1000, r.FL, CAMERAS[r.camera].pix * CAMERAS[r.camera].wPx / 1000 / r.FL,
            r.fovW > 7200 ? fmt("%.1f°", r.fovW / 3600).c_str() : fmt("%.0f'", r.fovW / 60).c_str()), pal::cool);
        if (button(x, 440, 120, 20, "Next: plan")) n.tool = NT_PLAN;
    } else {
        int d;
        if ((d = stepper(x, y, 428, "Exposure", expStr(EXPOSURES[n.plan.expIdx]), "Length of each sub-exposure."))) { n.plan.expIdx = clampi(n.plan.expIdx + d, 0, NEXP - 1); n.previewDirty = true; } y += 18;
        if ((d = stepper(x, y, 300, "Subs", n.plan.untilDone ? "until dawn / target sets" : fmt("%d", n.plan.count), "How many sub-exposures.", !n.plan.untilDone))) n.plan.count = clampi(n.plan.count + d * (n.plan.count >= 50 ? 10 : 5), 5, 2000);
        checkbox(x + 312, y + 2, "all night", n.plan.untilDone); y += 18;
        if ((d = stepper(x, y, 428, "Filter", FILTERS[n.plan.filter].name))) { n.plan.filter = cycleOwned(n.plan.filter, NFILTER, d, [](int i) { return G->ownFilter[i]; }); n.rig = gameRig(*G, n.plan.filter, n.plan.gain, n.cond.T0); n.previewDirty = true; } y += 18;
        std::string gl = CAMERAS[G->camera].dslr ? fmt("ISO %d", 400 << n.plan.gain) : fmt("gain %d", n.plan.gain * 100);
        if ((d = stepper(x, y, 428, "Gain", gl, "Higher gain: lower read noise, smaller full well."))) { n.plan.gain = clampi(n.plan.gain + d, 0, 3); n.rig = gameRig(*G, n.plan.filter, n.plan.gain, n.cond.T0); } y += 18;
        bool canD = r.mtype == MT_EQ && r.acc[ACC_GUIDER];
        bool dth = n.plan.dither && canD; checkbox(x, y + 2, "Dither between subs (guided)", dth, "Shift the pointing a few pixels between frames so hot pixels land on different stars: rejection removes them.", canD); if (canD) n.plan.dither = dth; y += 16;
        if ((d = stepper(x, y, 140, "Darks", fmt("%d", n.plan.nDark), "Lens-cap frames at the same exposure and temperature: map dark current, hot pixels, amp glow."))) n.plan.nDark = clampi(n.plan.nDark + d * 5, 0, 60);
        if ((d = stepper(x + 144, y, 140, 0, fmt("flats %d", n.plan.nFlat), "Evenly lit frames: map vignetting and dust. Need a flat panel or a clear dawn."))) n.plan.nFlat = clampi(n.plan.nFlat + d * 5, 0, 60);
        if ((d = stepper(x + 290, y, 138, 0, fmt("bias %d", n.plan.nBias), "Shortest possible frames: map the readout offset."))) n.plan.nBias = clampi(n.plan.nBias + d * 10, 0, 100);
        y += 22;
        Predict p = predict(n);
        float fw = n.rig.fw;
        y = para(x, y, 428, fmt("Per sub at the target's typical brightness: signal %.1f e-, sky %.1f e-, dark %.2f e-, read noise² %.1f e-²", p.S, p.B, p.D, p.R2), pal::cool) + 1;
        y = para(x, y, 428, fmt("SNR(sub) = S/√(S+B+D+R²) = %.2f    →  %d subs: SNR ≈ %.2f·√%d = %.1f", p.snrSub, p.subs, p.snrSub, p.subs, p.snrTot), pal::accent) + 1;
        y = para(x, y, 428, p.B / r.C > 10 * r.rn * r.rn ? fmt("Sky-limited: sky noise swamps read noise (needs ≥ %s subs).", expStr(p.sky10).c_str()) : fmt("Read-noise limited: subs shorter than %s waste signal to read noise.", expStr(p.sky10).c_str()), p.B / r.C > 10 * r.rn * r.rn ? pal::good : pal::accent) + 1;
        y = para(x, y, 428, p.peak > fw ? fmt("Saturation: brightest %s peaks at %.0fk e-, over the %.0fk full well. Clipped.", TARGETS[n.target].kind == TK_MOON ? "surface" : "star", p.peak / 1000, fw / 1000) : fmt("Brightest pixel ~%.0f%% of full well.", p.peak / fw * 100), p.peak > fw ? pal::bad : pal::good) + 1;
        y = para(x, y, 428, fmt("Tracking smear per sub ≈ %.1f\" = %.1f px%s", p.trail, p.trail / r.plate, r.mtype == MT_TRIPOD ? " (untracked: 15.04\"·cosδ·t)" : r.mtype == MT_EQ && r.acc[ACC_GUIDER] ? " (guided)" : ""), p.trail / r.plate > 1.5f ? pal::bad : pal::good) + 1;
        y = para(x, y, 428, fmt("Satellites: ~%.1f per hour cross this field.", p.satPerHour), pal::faint);
    }
    bool ready = true;
    if (button(510, 488, 210, 22, "START IMAGING", ready, true, "Run the night. You can stop any time and keep what you have.")) { startImaging(*G); }
    if (button(728, 488, 210, 22, "Pack up and go home", true, false, "Abandon the night (the trip is paid for).")) { n.phase = OP_PICK; nextDay(*G); saveGame(*G); }
}

static void drawNightRun() {
    Night& n = G->night; Project& P = G->projects[n.project];
    // advance
    float dt = g_dt;
    static int speed = 2; static bool showLoupe = false;
    if (!n.paused) { n.accum += dt * speed; if (n.accum >= 0.25f) { n.accum = 0; captureStep(*G); if (n.phase != OP_RUN) return; } }
    cv->bevel(10, 32, 480, 320, 0xFF05070C, pal::line, 4);
    if (showLoupe) { if (!n.lastLoupe.empty()) blit(n.lastLoupe, LOUPE, LOUPE, 10 + 240 - LOUPE * 3 / 2, 32 + 160 - LOUPE * 3 / 2, 3); cv->text(16, 38, "1:1 loupe, 3×", pal::dim); }
    else if (!n.lastImg.empty()) blit(n.lastImg, P.W, P.H, 10 + (480 - P.W) / 2, 32 + (320 - P.H) / 2);
    else cv->textC(250, 190, "First exposure underway...", pal::dim);
    if (button(400, 336, 86, 14, showLoupe ? "Full frame" : "1:1 loupe")) showLoupe = !showLoupe;
    drawAltGraph(10, 358, 480, 100, n.target, n.site, G->day, n.t, &n);
    // per-frame quality strip
    cv->fill(10, 470, 480, 46, pal::bg); cv->rect(10, 470, 480, 46, pal::line);
    float mx = 1; for (float f : n.fwHist) mx = tmax(mx, f);
    int m = (int)n.fwHist.size();
    for (int i = 0; i < m; i++) {
        int x0 = 12 + i * 476 / tmax(m, 24); int bw = tmax(2, 476 / tmax(m, 24) - 1);
        int h = (int)(n.fwHist[i] / mx * 30); cv->fill(x0, 512 - h, bw, h, n.trHist[i] < 0.6f ? 0xFF606878 : pal::cool);
    }
    cv->text(14, 473, "star FWHM per frame (grey: cloudy)", pal::faint);

    panel(498, 32, 452, 484);
    drawNightHeader(n, 510, 40);
    int y = 100;
    cv->text(510, y, fmt("Frame %d of %d  (%d subs × %s, groups of %d)", n.framesDone, n.framesPlanned, n.subsDone, expStr(EXPOSURES[n.plan.expIdx]).c_str(), n.groupSize).c_str(), pal::text); y += 12;
    cv->fill(510, y, 428, 5, pal::bg); cv->fill(510, y, 428 * n.framesDone / tmax(1, n.framesPlanned), 5, pal::accent); y += 10;
    if (!P.frames.empty()) {
        const Frame& F = P.frames.back();
        cv->text(510, y, fmt("Last: FWHM %.1f\"  e=%.2f  sky %.0f e-  transp %.0f%%  sensor %.1f°C", F.fwhm, F.ecc, F.bg, F.trans * 100, n.rig.sensorT + (CAMERAS[n.rig.camera].cooled < 0 ? 0 : F.temp - n.cond.T0)).c_str(), pal::dim); y += 11;
        cv->text(510, y, fmt("Defocus %.3f mm (CFZ ±%.3f)%s", F.defocus, cfzMM(n.rig.N) * 0.5f, F.dew > 0.05f ? fmt("   DEW %.0f%%", F.dew * 100).c_str() : "").c_str(), fabsf(F.defocus) > cfzMM(n.rig.N) * 0.5f ? pal::bad : pal::dim); y += 14;
    }
    cv->text(510, y, "Log", pal::accent); y += 12;
    int start = tmax(0, (int)n.events.size() - 22);
    for (int i = start; i < (int)n.events.size(); i++) { std::string s = n.events[i]; while (s.size() > 4 && cv->textW(s.c_str()) > 428) s.pop_back(); cv->text(510, y, s.c_str(), pal::dim); y += 11; }
    if (button(510, 462, 100, 20, n.paused ? "Resume" : "Pause")) n.paused = !n.paused;
    const char* sp[3] = { "1×", "2×", "4×" };
    for (int i = 0; i < 3; i++) if (button(616 + i * 34, 462, 30, 20, sp[i], true, speed == (1 << i))) speed = 1 << i;
    if (button(722, 462, 100, 20, "Refocus", true, false, "Stop, refocus on a star (with the mask if you have one), carry on. Takes a few minutes.")) {
        bool mask = accActive(*G, ACC_BAHTINOV) && G->diy.built[1];
        float cfz = cfzMM(n.rig.N); n.ctx.focusPos = n.rng.f(-1, 1) * cfz * (mask ? 0.25f / tmax(0.3f, n.rig.bahtQ) : 0.9f); n.ctx.focusT = nightTemp(n.cond, n.t, G->day);
        n.t += mask ? 240 : 420; n.events.push_back(clockStr(G->day, n.t) + "  Refocused.");
    }
    if (button(828, 462, 110, 20, "Stop, keep data")) finishNight(*G, "Stopped by you.");
    para(510, 488, 428, "Each frame is simulated photon by photon: target + sky + dark current, Poisson shot noise, read noise, tracking, seeing, clouds, dew, satellites.", pal::faint);
}

static void drawNightDone() {
    Night& n = G->night;
    panel(10, 32, 940, 484, "NIGHT OVER");
    int y = 60;
    if (!n.lastImg.empty() && n.project >= 0 && n.project < (int)G->projects.size()) { Project& P = G->projects[n.project]; blit(n.lastImg, P.W, P.H, 24, y); }
    int x = 520;
    cv->text(x, y, fmt("%s at %s", TARGETS[n.target].name, SITES[n.site].name).c_str(), pal::accent, 1); y += 16;
    cv->text(x, y, fmt("%d frames, %d sub-exposures, %s of light.", n.framesDone, n.subsDone, durStr(n.subsDone * EXPOSURES[n.plan.expIdx]).c_str()).c_str(), pal::text); y += 16;
    int start = tmax(0, (int)n.events.size() - 26);
    for (int i = start; i < (int)n.events.size(); i++) { y = para(x, y, 420, n.events[i], pal::dim); }
    if (n.framesDone > 0 && button(x, 484, 180, 24, "To the darkroom →")) { G->tab = TAB_DARK; G->darkProj = n.project; G->needStack = true; n.phase = OP_PICK; }
    if (button(x + 190, 484, 180, 24, "Back to the office")) { G->tab = TAB_OFFICE; n.phase = OP_PICK; }
}

static void drawObserve() {
    switch (G->night.phase) {
    case OP_PICK: drawPick(); break;
    case OP_NIGHT: drawNightSetup(); break;
    case OP_RUN: drawNightRun(); break;
    case OP_DONE: drawNightDone(); break;
    }
}

// ============================================================ DARKROOM
static void drawDarkroom() {
    if (G->projects.empty()) { panel(10, 32, 940, 484, "DARKROOM"); para(30, 64, 880, "No data yet. Go and image something: OBSERVE → pick a target and a site. Raw frames live here until you quit the game.", pal::dim); return; }
    if (G->darkProj < 0 || G->darkProj >= (int)G->projects.size()) { G->darkProj = 0; G->needStack = true; }
    Project& P = G->projects[G->darkProj];
    int d = stepper(10, 32, 480, 0, fmt("%s · %s + %s · %d frames", TARGETS[P.target].name, OPTICS[P.rig.optic].name, CAMERAS[P.rig.camera].name, (int)P.frames.size()));
    if (d) { G->darkProj = (G->darkProj + d + (int)G->projects.size()) % (int)G->projects.size(); G->needStack = true; G->darkSub = 0; G->deliverMsg.clear(); return; }
    if (G->needStack) restack(*G);
    if (G->needRender) rerender(*G);
    int ix = 10, iy = 50;
    cv->bevel(ix, iy, 480, 320, 0xFF05070C, pal::line, 4);
    int v = G->darkView; G->darkSub = clampi(G->darkSub, 0, (int)P.frames.size() - 1);
    static std::vector<u32> tmp; static int tmpKey = -1;
    const char* vn[6] = { "Stack", "Stack 1:1", "One sub", "Sub 1:1", "Master dark", "Master flat" };
    if (v == 0) blit(G->darkImg, P.W, P.H, ix + (480 - P.W) / 2, iy + (320 - P.H) / 2);
    else if (v == 1) blit(G->darkLoupe, LOUPE, LOUPE, ix + 240 - 150, iy + 10, 3);
    else {
        int key = G->darkProj * 1000000 + v * 10000 + G->darkSub;
        if (key != tmpKey) {
            tmpKey = key; const Frame& F = P.frames[G->darkSub]; const NightCal& c = P.cals[F.night];
            if (v == 2) quickStretch(F.d.data(), P.W, P.H, P.C, tmp);
            else if (v == 3) quickStretch(F.L.data(), LOUPE, LOUPE, P.C, tmp);
            else if (v == 4) { if (!c.dark.empty()) quickStretch(c.dark.data(), P.W, P.H, P.C, tmp); else tmp.clear(); }
            else { if (!c.flat.empty()) { std::vector<float> f(c.flat); for (auto& a : f) a = (a - 0.6f) * 2.5f; std::vector<u32> o(P.W * P.H); for (int i = 0; i < P.W * P.H; i++) { float q = clampf(f[i], 0, 1); o[i] = RGBf(q, q, q); } tmp = o; } else tmp.clear(); }
        }
        if (G->needRender) tmpKey = -1;
        if (tmp.empty()) cv->textC(ix + 240, iy + 150, v == 4 ? "No darks that night." : "No flats that night.", pal::dim);
        else if (v == 3) blit(tmp, LOUPE, LOUPE, ix + 240 - 150, iy + 10, 3);
        else blit(tmp, P.W, P.H, ix + (480 - P.W) / 2, iy + (320 - P.H) / 2);
        cv->text(ix + 6, iy + 6, fmt("frame %d/%d  night %d  %s", G->darkSub + 1, (int)P.frames.size(), P.frames[G->darkSub].night + 1, v >= 4 ? "(this frame's night)" : "(raw, auto-stretched)").c_str(), pal::dim);
    }
    if (v == 1 || v == 3) para(ix + 340, iy + 20, 130, "Native pixels, magnified 3×. Hot pixels, noise grain, star shape, focus and coma live here.", pal::faint);
    for (int i = 0; i < 6; i++) if (button(10 + i * 80, 374, 78, 16, vn[i], true, v == i)) { G->darkView = i; tmpKey = -1; }
    // frame strip
    int sy = 394, sh = 44; cv->fill(10, sy, 480, sh, pal::bg); cv->rect(10, sy, 480, sh, pal::line);
    int nf = (int)P.frames.size(); float mxf = 1; for (auto& f : P.frames) mxf = tmax(mxf, f.fwhm);
    for (int i = 0; i < nf; i++) {
        const Frame& F = P.frames[i];
        int x0 = 12 + i * 476 / tmax(nf, 24), bw = tmax(2, 476 / tmax(nf, 24) - 1);
        int h = (int)(F.fwhm / mxf * 34);
        u32 c = F.rejected ? pal::bad : F.trans < 0.65f ? 0xFF606878 : (F.sat || F.plane) ? pal::accent : pal::cool;
        cv->fill(x0, sy + sh - 3 - h, bw, h, c);
        if (i == G->darkSub) cv->hline(x0, x0 + bw - 1, sy + sh - 2, pal::text);
        if (over(x0, sy, bw + 1, sh)) {
            G->hint = fmt("Frame %d: FWHM %.1f\", e=%.2f, transparency %.0f%%, %s%s%s. Click = reject/keep, right-click = view it.", i + 1, F.fwhm, F.ecc, F.trans * 100, expStr(F.exp).c_str(), F.nsub > 1 ? fmt(" ×%d", F.nsub).c_str() : "", F.sat ? ", satellite" : F.plane ? ", aircraft" : "");
            if (g_in.clicked) { P.frames[i].rejected = !P.frames[i].rejected; g_in.clicked = false; G->needStack = true; sfx(SFX_CLICK); }
            if (g_in.rclicked) { G->darkSub = i; if (G->darkView < 2) G->darkView = 2; tmpKey = -1; g_in.rclicked = false; }
        }
    }
    cv->text(14, sy + 3, "frames: height = star size, red = rejected, orange = trail, grey = cloud", pal::faint);
    // report
    int ry = 444;
    if (G->haveReport) {
        const Report& R = G->report;
        cv->text(14, ry, fmt("Stack: %d frames, %s total.  SNR %.1f   stars %.1f\"   e=%.2f   in frame %.0f%%   spans %.0f%%   %s", R.nFrames, durStr(R.hours * 3600).c_str(), R.snr, R.fwhm, R.ecc, R.fit * 100, R.fill * 100, R.color ? "colour" : "mono").c_str(), pal::text);
        ry += 12;
        int k = 0; for (auto& s : R.issues) { if (k++ >= 5) break; std::string t = "- " + s; while (t.size() > 4 && cv->textW(t.c_str()) > 470) t.pop_back(); cv->text(14, ry, t.c_str(), pal::bad); ry += 11; }
        if (R.issues.empty()) cv->text(14, ry, "No visible artefacts.", pal::good);
    }

    // controls
    panel(498, 32, 452, 484);
    int x = 510, y = 40;
    const NightCal* anyC = P.cals.empty() ? 0 : &P.cals.back();
    int nd = 0, nfl = 0, nb = 0; for (auto& c : P.cals) { nd += c.nDark; nfl += c.nFlat; nb += c.nBias; }
    cv->text(x, y, "CALIBRATION", pal::accent); y += 13;
    bool ch = false;
    ch |= checkbox(x, y, fmt("Subtract darks (%d)", nd).c_str(), G->stS.useDark, "light - dark: removes the bias offset, dark current, hot pixels and amp glow (if the temperature matched).", nd > 0);
    ch |= checkbox(x + 150, y, fmt("Divide flats (%d)", nfl).c_str(), G->stS.useFlat, "light / flat: cancels vignetting and dust donuts. The flat must have its offset removed (bias) to be exact.", nfl > 0);
    ch |= checkbox(x + 300, y, fmt("Bias (%d)", nb).c_str(), G->stS.useBias, "Readout offset. Used when no darks are applied, and to correct the flats.", nb > 0);
    y += 16;
    if (anyC && anyC->nDark > 0) { cv->text(x, y, fmt("Last darks at %.1f°C, lights at %.1f°C%s", anyC->darkT, anyC->lightT, fabsf(anyC->darkT - anyC->lightT) > 2 ? "  (mismatch: dark current scales 2× per 6.3°C)" : "").c_str(), fabsf(anyC->darkT - anyC->lightT) > 2 ? pal::accent : pal::faint); }
    y += 16;
    cv->text(x, y, "INTEGRATION", pal::accent); y += 13;
    for (int i = 0; i < 3; i++) if (button(x + i * 96, y, 92, 16, STACK_NAMES[i], true, G->stS.method == i, i == 0 ? "Mean of all frames: best SNR, but keeps outliers (satellites, cosmic rays) at 1/N strength." : i == 1 ? "Median: ignores outliers, but noisier (only ~80% of the mean's SNR)." : "Sigma-clip: mean of the values within 2.5σ of the median. Near-mean SNR, outliers rejected.")) { G->stS.method = i; ch = true; }
    y += 20;
    cv->text(x, y + 1, fmt("Reject FWHM > %.1f× best", G->stS.maxFwhmRel).c_str(), pal::dim); if (slider(x + 170, y + 1, 150, G->stS.maxFwhmRel, 1.05f, 3.0f, "Throw away blurry frames (wind, clouds, dew, bad focus).")) ch = true;
    y += 16;
    ch |= checkbox(x, y, "Reject cloudy frames", G->stS.rejClouds, "Drop frames where clouds dimmed the stars below 70%.");
    ch |= checkbox(x + 170, y, "Background extraction", G->stS.bgExtract, "Fit a smooth surface to the empty sky and subtract it: removes light-pollution and moonlight gradients.");
    y += 18;
    if (ch) G->needStack = true;
    cv->text(x, y, "STRETCH", pal::accent); y += 13;
    bool rr = false;
    cv->text(x, y + 1, "Black point", pal::dim); rr |= slider(x + 100, y + 1, 220, G->strS.black, -0.3f, 0.6f, "Where black sits relative to the background noise. Too high clips faint detail."); y += 14;
    cv->text(x, y + 1, "Stretch", pal::dim); rr |= slider(x + 100, y + 1, 220, G->strS.strength, 0.03f, 0.5f, "Midtone transfer: lifts faint signal non-linearly. The data is linear; your eye isn't."); y += 14;
    if (P.C == 3 || G->darkFilters.size() > 1) { cv->text(x, y + 1, "Saturation", pal::dim); rr |= slider(x + 100, y + 1, 220, G->strS.sat, 0.0f, 2.5f, "Colour intensity."); y += 14;
        bool unl = !G->strS.linked; if (checkbox(x, y, "Neutralise background (unlinked channels)", unl, "Stretch each colour channel separately so the sky comes out grey instead of light-pollution orange.")) { G->strS.linked = !unl; rr = true; } y += 14; }
    if (rr) G->needRender = true;
    y += 2;
    if (G->haveReport) {
        cv->text(x, y, "CLIENT CHECKLIST", pal::accent); y += 13;
        const Report& R = G->report;
        y = para(x, y, 428, fmt("SNR %.1f at typical target brightness (CCD equation over %d subs%s).", R.snr, (int)[&] { int s = 0; for (int i : G->stack.used) s += P.frames[i].nsub; return s; }(), G->stS.method == SM_MEDIAN ? ", median penalty" : ""), pal::text);
        for (auto& s : R.notes) y = para(x, y, 428, "· " + s, pal::dim);
        y += 4;
        int shown = 0;
        for (auto& j : G->jobs) if (j.state == 1 && j.target == P.target) {
            if (shown++ >= 3) break;
            if (button(x, y, 428, 20, fmt("Deliver to %s (%s)", j.client.c_str(), money(j.pay).c_str()).c_str(), true, false, reqLine(j).c_str())) { deliver(*G, j); saveGame(*G); }
            y += 24;
        }
        if (!shown) y = para(x, y, 428, "No accepted commission for this target. (Take one at the OFFICE; you can deliver this stack later.)", pal::faint);
    }
    if (!G->deliverMsg.empty()) {
        cv->fillA(60, 120, 380, 220, pal::bg, 0.92f); cv->bevel(60, 120, 380, 220, pal::panel, pal::accent, 5);
        para(74, 134, 352, G->deliverMsg, pal::text);
        if (button(200, 312, 100, 20, "OK")) G->deliverMsg.clear();
    }
}

// ============================================================ physics overlay (F1)
static void drawPhysicsOverlay() {
    cv->fillA(0, 27, cv->w, cv->h - 27, 0xFF02030A, 0.9f);
    panel(40, 40, 880, 470, "THE PHYSICS ON THIS SCREEN  (F1 to close)");
    std::vector<std::string> L;
    Rig r = gameRig(*G, G->filter, G->gain, 8);
    switch (G->tab) {
    case TAB_OFFICE:
        L = { "Signal-to-noise ratio (SNR) is how much the signal stands out from its own randomness. Photons arrive at random (Poisson statistics): collect N and the count wobbles by √N.",
              "The CCD equation: SNR = S / √(S + B + D + R²) where S = target electrons, B = sky electrons, D = dark-current electrons, R = read noise per readout.",
              "Stack n subs and the signal grows as n while the noise grows as √n, so SNR grows as √n. Twice the SNR costs four times the time.",
              "Star size (FWHM, full width at half maximum) adds in quadrature: seeing, optics, diffraction (1.03 λ/D), focus error, tracking jitter and the pixel itself.",
              "Clients pay for SNR, sharp round stars, framing, colour and clean calibration. Reputation unlocks bigger targets and budgets." };
        break;
    case TAB_SHOP: case TAB_RIG: L = rigPhysics(r, 2.5f, 30);
        L.push_back("Aperture D collects light ∝ D². Focal length sets image scale. f-ratio N = FL/D sets the light per pixel for extended objects (∝ 1/N²), which is why 'fast' scopes reach faint nebulae quicker.");
        L.push_back("Equatorial mounts cancel Earth's rotation with a single axis aimed at the pole. Alt-az mounts track with two axes, so the field rotates.");
        break;
    case TAB_BENCH: L = { "Barn door: angle = atan(screw travel / r). A constant-speed straight screw gives a constant tan(θ) rate, not a constant θ rate (tangent error).",
                          "Bahtinov mask: three gratings; their diffraction spikes cross at a point that shifts with defocus by (9/32)(D/f)·Δ.",
                          "Flat panel: division cancels multiplicative errors (vignetting, dust). Any additive offset in the flat (bias) breaks the division.",
                          "Dew heater: glass radiates heat to the cold sky and drops below air temperature; dew forms below the dew point. P = V²/R.",
                          "Peltier: heat pumped = αIT - ½I²R - KΔT. Joule heating (I²R) eventually beats the Peltier effect, so there's an optimum current.",
                          "Astro-mod: a glass plate of thickness t moves focus back by t(n-1)/n.",
                          "Autofocuser: critical focus zone 4.88 λ N². Faster optics (small N) have tiny CFZs and need finer steps." }; break;
    case TAB_OBSERVE: {
        Night& n = G->night;
        L = { "Altitude: sin(alt) = sin(lat) sin(δ) + cos(lat) cos(δ) cos(H), with hour angle H = local sidereal time - RA. Stars rise 4 minutes earlier each night (365.25 vs 366.25 days).",
              "Airmass X ≈ 1/sin(alt). Extinction dims light by 10^(-0.4·k·X) with k ≈ 0.28 (blue), 0.17 (green), 0.11 (red) mag per airmass: Rayleigh scattering ∝ 1/λ⁴ reddens low targets.",
              "Seeing (turbulence) grows as X^0.6. Sky glow brightens towards the horizon and with the Moon; clouds reflect town light back down.",
              "Polar error ε makes the sky drift at ~15.04\"/s × ε(rad) ≈ 0.26\"/min per arcminute. Periodic error is the worm gear's wobble, period = one worm turn.",
              "Untracked, a star moves 15.04\"/s × cos δ. Over the whole sky it's a rotation about the celestial pole: wide-field trails are arcs.",
              "Focus drifts as the tube cools (aluminium expands 23 µm per metre per °C). Dew forms when the glass falls below the dew point.",
              "Satellites are sunlit near dusk and dawn: more trails at the start and end of the night." };
        if (n.phase >= OP_NIGHT) { auto R = rigPhysics(n.rig, n.cond.seeing, TARGETS[n.target].dec); L.insert(L.end(), R.begin(), R.begin() + 6); }
        break; }
    case TAB_DARK: L = { "Raw = (target + sky) × flat + dark + bias + noise. Calibration inverts it: (raw - dark) / normalised flat.",
                         "A master dark averages N darks: its noise is √N lower, but it's subtracted from every light, so its noise never averages away. Take plenty.",
                         "Dark current doubles every ~6.3°C. Darks from a colder or warmer sensor leave hot pixels over- or under-subtracted.",
                         "Registration aligns frames on the stars. Things fixed to the sensor (hot pixels, amp glow) then move between frames, and pixel rejection can throw them out.",
                         "Mean stacking: best SNR. Median: robust but SNR × √(2/π) ≈ 0.8. Sigma-clipping: mean of the values within kσ of the median: best of both.",
                         "Background extraction fits a low-order polynomial to sky-only samples and subtracts it: removes gradients from light pollution and the Moon.",
                         "Stretching: the data is linear (twice the photons = twice the value) but faint nebulae sit within 1% of the sky level. A midtone transfer function lifts them without clipping the stars.",
                         "SNR here is measured at the target's typical surface brightness (1.5 mag below its peak) using the CCD equation over all accepted subs." }; break;
    }
    int y = 66; for (auto& s : L) y = para(60, y, 840, "• " + s, pal::text) + 5;
}

static void drawToast() {
    if (G->toastT <= 0) return;
    G->toastT -= g_dt;
    int w = cv->textW(G->toast.c_str()) + 24; int x = cv->w - w - 6, y = 521;
    cv->fillA(x, y, w, 18, pal::bg, 0.85f); cv->bevel(x, y, w, 18, pal::panel2, pal::accent, 3);
    cv->text(x + 12, y + 6, G->toast.c_str(), pal::text);
}

static void frameUI(Canvas& c, Game& g) {
    cv = &c; G = &g; g.hint.clear(); g.time += g_dt;
    c.fill(0, 0, c.w, c.h, pal::bg);
    // faint starfield behind everything
    for (int i = 0; i < 160; i++) { int x = (int)(hash3(i, 1, 7) % (u32)c.w), y = (int)(hash3(i, 2, 7) % (u32)c.h); float tw = 0.5f + 0.5f * sinf(g.time * (1 + i % 5) + i); c.blend(x, y, 0xFF8090B0, 0.25f * tw); }
    if (g_in.kp[VK_F1]) g.showPhysics = !g.showPhysics;
    bool overlay = g.showPhysics;
    if (!overlay) {
        switch (g.tab) {
        case TAB_OFFICE: drawOffice(); break;
        case TAB_SHOP: drawShop(); break;
        case TAB_BENCH: drawBench(); break;
        case TAB_RIG: drawRig(); break;
        case TAB_OBSERVE: drawObserve(); break;
        case TAB_DARK: drawDarkroom(); break;
        }
    } else if (g.night.phase == OP_RUN && g.tab == TAB_OBSERVE) { /* keep the night running underneath */ }
    drawTopBar();
    if (button(c.w - 230, 4, 18, 18, "?", true, overlay, "Show the physics behind this screen (F1).")) g.showPhysics = !g.showPhysics;
    if (overlay) drawPhysicsOverlay();
    if (g.tab == TAB_OFFICE && g.showIntro && !overlay) drawIntro();
    // status line
    c.fill(0, c.h - 18, c.w, 18, 0xFF0A0F1A); c.hline(0, c.w - 1, c.h - 18, pal::line);
    std::string h = g.hint.empty() ? std::string("F1: physics  ·  mouse wheel adjusts values  ·  ") + TIER_NAMES[playerTier(g)] + fmt(", %d jobs done", g.jobsDone) : g.hint;
    while (h.size() > 4 && c.textW(h.c_str()) > c.w - 16) h.pop_back();
    c.text(8, c.h - 12, h.c_str(), g.hint.empty() ? pal::faint : pal::text);
    drawToast();
}
