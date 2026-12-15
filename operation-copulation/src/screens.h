// screens.h - immediate-mode UI and every screen of the game, drawn on the software canvas.
#pragma once
#include "game.h"

struct Input { int mx = -1, my = -1; bool down = false, clicked = false, rclicked = false, released = false; int wheel = 0; bool kp[256] = {}; bool kd[256] = {}; };
static Input g_in;
static float g_dt = 1 / 60.0f;
static Canvas* cv; static Game* G;

static bool over(int x, int y, int w, int h) { return g_in.mx >= x && g_in.my >= y && g_in.mx < x + w && g_in.my < y + h; }
static bool button(int x, int y, int w, int h, const char* label, bool en = true, bool sel = false, const char* hint = 0) {
    bool ov = over(x, y, w, h);
    if (ov && hint) G->hint = hint;
    u32 fc = sel ? 0xFF3A2A14 : (ov && en) ? pal::line : pal::panel2, ec = sel ? pal::accent : (ov && en) ? pal::line2 : pal::line;
    cv->bevel(x, y, w, h, fc, ec, h >= 16 ? 3 : 2);
    int tw = cv->textW(label);
    cv->text(x + (w - tw) / 2, y + (h - 7) / 2, label, !en ? pal::faint : sel ? pal::accent : pal::text);
    if (ov && en && g_in.clicked) { g_in.clicked = false; sfx(SFX_CLICK); return true; }
    return false;
}
static void panel(int x, int y, int w, int h, const char* title = 0) {
    cv->bevel(x, y, w, h, pal::panel, pal::line, 5);
    if (title) { cv->text(x + 10, y + 7, title, pal::accent); cv->hline(x + 8, x + w - 9, y + 19, pal::line); }
}
static int para(int x, int y, int w, const std::string& s, u32 col, int lh = 11) {
    // word wrap; '\n' forces a break
    std::string line, word; int yy = y;
    auto flush = [&]() { cv->text(x, yy, line.c_str(), col); yy += lh; line.clear(); };
    for (size_t i = 0; i <= s.size(); i++) {
        char ch = i < s.size() ? s[i] : ' ';
        if (ch == ' ' || ch == '\n' || i == s.size()) {
            std::string test = line.empty() ? word : line + " " + word;
            if (cv->textW(test.c_str()) > w && !line.empty()) { flush(); line = word; } else line = test;
            word.clear();
            if (ch == '\n') flush();
        } else word += ch;
    }
    if (!line.empty()) flush();
    return yy;
}
// < value > stepper; returns -1, 0 or +1
static int stepper(int x, int y, int w, const char* label, const std::string& value, const char* hint = 0, bool en = true) {
    int r = 0;
    if (label) cv->text(x, y + 4, label, pal::dim);
    int lx = x + (label ? 92 : 0), bw = 16, vw = w - (lx - x) - 2 * bw - 4;
    if (button(lx, y, bw, 15, "<", en, false, hint)) r = -1;
    cv->bevel(lx + bw + 2, y, vw, 15, pal::bg, pal::line, 2);
    std::string v = value; while (v.size() > 2 && cv->textW(v.c_str()) > vw - 6) v.pop_back();
    cv->textC(lx + bw + 2 + vw / 2, y + 4, v.c_str(), en ? pal::text : pal::faint);
    if (over(lx + bw + 2, y, vw, 15) && hint) G->hint = hint;
    if (button(lx + bw + 4 + vw, y, bw, 15, ">", en, false, hint)) r = 1;
    if (over(lx, y, w - (lx - x), 15) && en) { if (g_in.wheel > 0) r = 1; if (g_in.wheel < 0) r = -1; }
    return r;
}
static bool checkbox(int x, int y, const char* label, bool& v, const char* hint = 0, bool en = true) {
    bool ov = over(x, y, cv->textW(label) + 16, 11); if (ov && hint) G->hint = hint;
    cv->bevel(x, y, 10, 10, pal::bg, ov && en ? pal::line2 : pal::line, 2);
    if (v) cv->fill(x + 3, y + 3, 4, 4, en ? pal::accent : pal::faint);
    cv->text(x + 15, y + 2, label, en ? pal::text : pal::faint);
    if (ov && en && g_in.clicked) { g_in.clicked = false; v = !v; sfx(SFX_CLICK); return true; }
    return false;
}
static bool slider(int x, int y, int w, float& v, float a, float b, const char* hint = 0) {
    bool ov = over(x - 3, y - 4, w + 6, 14); if (ov && hint) G->hint = hint;
    cv->fill(x, y + 2, w, 3, pal::line);
    float t = (v - a) / (b - a); int kx = x + (int)(t * w);
    cv->fill(x, y + 2, kx - x, 3, pal::accent2);
    cv->bevel(kx - 3, y - 2, 7, 11, ov ? pal::accent : pal::text, pal::line2, 2);
    static int dragId = -1; int id = x * 1000 + y;
    if (ov && g_in.clicked) { dragId = id; g_in.clicked = false; }
    if (!g_in.down && dragId == id) dragId = -1;
    if (dragId == id) { float nv = a + clampf((float)(g_in.mx - x) / w, 0, 1) * (b - a); if (nv != v) { v = nv; return true; } }
    if (ov && g_in.wheel) { v = clampf(v + g_in.wheel * (b - a) / 40, a, b); return true; }
    return false;
}
static void blit(const std::vector<u32>& img, int W, int H, int x, int y, int scale = 1) {
    if (img.empty()) return;
    for (int j = 0; j < H * scale; j++) { int yy = y + j; if (yy < cv->cy0 || yy >= cv->cy1) continue;
        for (int i = 0; i < W * scale; i++) { int xx = x + i; if (xx < cv->cx0 || xx >= cv->cx1) continue; cv->px[yy * cv->w + xx] = img[(j / scale) * W + i / scale]; } }
}
static std::string money(int v) { std::string s = fmt("%d", abs(v)); for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ","); return (v < 0 ? "-$" : "$") + s; }

static void moonIcon(int x, int y, int r, int day) {
    float age = moonAge(day); float ph = 2 * PI * age / 29.53f;
    for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) {
        if (i * i + j * j > r * r) continue;
        float nx = (float)i / r, nz = sqrtf(tmax(0.0f, 1 - nx * nx - sq((float)j / r)));
        float lit = nx * -sinf(ph) + nz * -cosf(ph);
        cv->put(x + i, y + j, lit > 0 ? 0xFFE8E2C8 : 0xFF2A2E3A);
    }
}

// ============================================================ physics explanations
static std::vector<std::string> rigPhysics(const Rig& r, float seeing, float dec) {
    std::vector<std::string> L;
    const CameraDef& c = CAMERAS[r.camera];
    L.push_back(fmt("Focal ratio  N = FL / D = %.0f / %.0f = f/%.1f", r.FL, r.D, r.N));
    L.push_back(fmt("Light grasp vs your eye  (D / 7mm)² = %.0f×", sq(r.D / 7)));
    L.push_back(fmt("Plate scale  206.265 × %.2fµm / %.0fmm = %.2f\"/px", c.pix, r.FL, r.plate));
    L.push_back(fmt("Field of view  %.0f × %.0f px = %s × %s", (float)c.wPx, (float)c.hPx,
        r.fovW > 7200 ? fmt("%.1f°", r.fovW / 3600).c_str() : fmt("%.0f'", r.fovW / 60).c_str(), r.fovH > 7200 ? fmt("%.1f°", r.fovH / 3600).c_str() : fmt("%.0f'", r.fovH / 60).c_str()));
    float airy = airyFWHM(r.D, 550);
    L.push_back(fmt("Diffraction  1.03 λ/D = %.2f\" (Dawes limit 116/D = %.2f\")", airy, 116.0f / r.D));
    float tot = sqrtf(sq(seeing) + sq(airy) + sq(r.blur));
    L.push_back(fmt("Star size  √(seeing² + optics² + diffraction²) = √(%.1f²+%.1f²+%.1f²) = %.1f\"", seeing, r.blur, airy, tot));
    float samp = tot / r.plate;
    L.push_back(fmt("Sampling  %.1f\" / %.2f\"/px = %.1f px per FWHM %s", tot, r.plate, samp, samp < 1.5f ? "(undersampled: blocky stars)" : samp > 4 ? "(oversampled: wasting light per pixel)" : "(well sampled)"));
    L.push_back(fmt("Critical focus zone  4.88 λ N² = ±%.0f µm", cfzMM(r.N) * 500));
    float trail1 = r.plate / (SIDEREAL * cosf(deg2rad(dec)));
    L.push_back(fmt("Untracked drift  15.04\"/s × cos %.0f° → 1 px every %.2fs", dec, trail1));
    L.push_back(fmt("Payload  %.1f kg on a %.1f kg mount%s", r.weight, r.payload, r.weight > r.payload ? "  OVERLOADED: wobble + bigger periodic error" : r.weight > r.payload * 0.7f ? "  (near the limit)" : ""));
    L.push_back(fmt("Sensor  %.0f°C, dark current %.3f e-/s/px  [D = D25· 2^((T-25)/6.3)]", r.sensorT, darkRate(r, r.sensorT)));
    L.push_back(fmt("Read noise %.1f e-, full well %.0f e-, gain step %d", r.rn, r.fw, r.gain));
    return L;
}

// ============================================================ top bar
static void drawTopBar() {
    cv->fill(0, 0, cv->w, 26, 0xFF0A0F1A); cv->hline(0, cv->w - 1, 26, pal::line);
    cv->textCA(8, 6, "OPERATION", pal::accent, 1); cv->textCA(8, 15, "COPULATION", pal::ha, 1);
    for (int i = 0; i < NTAB; i++) {
        int x = 84 + i * 86;
        bool lock = G->night.phase == OP_RUN && i != TAB_OBSERVE;
        if (button(x, 4, 82, 18, TAB_NAMES[i], !lock, G->tab == i)) G->tab = i;
    }
    int rx = cv->w - 8;
    std::string m = money(G->money); cv->textR(rx, 5, m.c_str(), G->money < 0 ? pal::bad : pal::good);
    std::string d = fmt("%s  Rep %d", dateStr(G->day).c_str(), G->rep); cv->textR(rx, 15, d.c_str(), pal::dim);
    moonIcon(rx - cv->textW(m.c_str()) - 14, 9, 5, G->day);
}

// ============================================================ OFFICE
static void drawIntro() {
    cv->fillA(0, 0, cv->w, cv->h, pal::bg, 0.85f);
    panel(140, 50, 680, 440);
    cv->textCA(170, 70, "OPERATION COPULATION", pal::accent, 3);
    cv->text(172, 104, "an astrophotography business simulator", pal::dim);
    int y = 126;
    y = para(170, y, 620, "You have an old DSLR, its kit lens, a photo tripod and $260. People will pay for pictures of the sky: a bakery wants the Moon, a planetarium wants the Orion Nebula, a magazine wants galaxies.", pal::text) + 6;
    y = para(170, y, 620, "Everything in the simulation is real physics. Light arrives as photons, counted per pixel. Noise is the square root of the count. The sky glows, Earth turns, the air blurs, sensors leak heat electrons, dust casts shadows and satellites cross your frames. Press F1 (or the ? button) on any screen to see the formulas and the numbers behind it.", pal::text) + 6;
    y = para(170, y, 620, "The loop:  OFFICE take commissions → RIG set up your gear → OBSERVE pick a target and a site, polar align, focus, frame, plan exposures, image through the night → DARKROOM calibrate, stack, stretch, deliver. Spend the money in the SHOP, or build things yourself at the WORKBENCH.", pal::accent) + 6;
    y = para(170, y, 620, "First jobs: the Moon (exposures of thousandths of a second), or a wide constellation shot. A tripod can't track, so keep exposures short or the stars trail. Build a barn-door tracker as soon as you can afford the $35 of parts.", pal::dim);
    if (button(410, 450, 140, 24, "Start the business")) { G->showIntro = false; }
}

static std::string reqLine(const Job& j) {
    std::string s = fmt("SNR ≥ %.0f   stars ≤ %g\"", j.minSNR, j.maxFWHM);
    if (j.minFill > 0) s += fmt("   fills ≥ %.0f%%", j.minFill * 100);
    if (j.color) s += "   colour"; if (j.narrow) s += "   Hα detail";
    return s;
}

static void drawOffice() {
    panel(10, 32, 470, 338, "COMMISSION BOARD");
    int y = 56; int idx = 0;
    std::vector<int> open; for (int i = 0; i < (int)G->jobs.size(); i++) if (G->jobs[i].state == 0) open.push_back(i);
    if (open.empty()) cv->text(24, y, "Nothing on the board today. Sleep, and check tomorrow.", pal::dim);
    for (int ji : open) {
        Job& j = G->jobs[ji]; bool sel = G->jobSel == ji;
        if (over(18, y, 454, 66) && g_in.clicked) { G->jobSel = ji; sfx(SFX_CLICK); g_in.clicked = false; }
        cv->bevel(18, y, 454, 66, sel ? 0xFF1C2438 : pal::panel2, sel ? pal::accent : pal::line, 3);
        cv->text(28, y + 7, TARGETS[j.target].name, pal::text, 1);
        cv->textR(462, y + 7, money(j.pay).c_str(), pal::good);
        cv->text(28, y + 20, fmt("%s, %s", j.client.c_str(), j.text.c_str()).c_str(), pal::dim);
        cv->text(28, y + 33, reqLine(j).c_str(), pal::cool);
        cv->text(28, y + 47, fmt("Due %s (%d days)", dateStr(j.deadline).c_str(), j.deadline - G->day).c_str(), pal::faint);
        for (int s = 0; s <= j.tier; s++) cv->text(450 - s * 9, y + 47, "★", pal::accent);
        y += 72; if (++idx >= 4) break;
    }
    panel(490, 32, 460, 338, "DETAILS");
    if (G->jobSel >= 0 && G->jobSel < (int)G->jobs.size() && G->jobs[G->jobSel].state == 0) {
        Job& j = G->jobs[G->jobSel]; const TargetDef& T = TARGETS[j.target];
        cv->text(504, 58, T.name, pal::accent, 2);
        int yy = para(504, 82, 432, T.blurb, pal::text) + 6;
        yy = para(504, yy, 432, fmt("%s wants it %s. Pays %s, due %s.", j.client.c_str(), j.text.c_str(), money(j.pay).c_str(), dateStr(j.deadline).c_str()), pal::dim) + 6;
        cv->text(504, yy, "Requirements", pal::accent); yy += 13;
        yy = para(504, yy, 432, fmt("• Signal-to-noise ≥ %.0f at the target's typical brightness. More total exposure, darker skies, bigger aperture.", j.minSNR), pal::text);
        yy = para(504, yy, 432, fmt("• Star FWHM ≤ %g\". Seeing, focus, tracking and pixel size all add up.", j.maxFWHM), pal::text);
        yy = para(504, yy, 432, fmt("• Round stars (elongation e ≤ %.2f) and the whole object in the frame.", j.maxEcc), pal::text);
        if (j.minFill > 0) yy = para(504, yy, 432, fmt("• The object spans ≥ %.0f%% of the frame: needs focal length.", j.minFill * 100), pal::text);
        if (j.color) yy = para(504, yy, 432, "• Colour: a colour camera, or mono with R, G and B filters.", pal::text);
        if (j.narrow) yy = para(504, yy, 432, "• Hα detail: a camera that sees 656nm (not a stock DSLR) or an Hα / dual-band filter.", pal::text);
        yy += 4;
        float hu = hoursUp(j.target, G->day, 0);
        if (T.kind == TK_MOON) yy = para(504, yy, 432, fmt("Moon tonight: %.0f%% lit.", moonIllum(G->day) * 100), pal::dim);
        else yy = para(504, yy, 432, fmt("Above 30° for %.1f h tonight (from the backyard). RA %.1fh, Dec %+.0f°, %.0f' across.", hu, T.ra, T.dec, T.majA), pal::dim);
        if (button(504, 336, 120, 22, "Accept")) { j.state = 1; say(*G, fmt("Accepted: %s for %s.", T.name, j.client.c_str())); G->jobSel = -1; }
        if (button(632, 336, 120, 22, "Decline")) { j.state = 3; G->jobSel = -1; }
    } else para(504, 60, 432, "Pick a commission on the left. Accepted jobs are delivered from the DARKROOM once you have an image that meets the brief. Higher tiers unlock as your reputation grows.", pal::dim);

    panel(10, 376, 470, 140, "ACCEPTED");
    y = 400; int shown = 0;
    for (auto& j : G->jobs) if (j.state == 1 || (j.state == 2 && j.deadline >= G->day - 2)) {
        if (shown++ >= 7) break;
        u32 c = j.state == 2 ? pal::good : (j.deadline - G->day <= 2 ? pal::bad : pal::text);
        cv->text(22, y, fmt("%s %s", j.state == 2 ? "✓" : "•", TARGETS[j.target].name).c_str(), c);
        cv->text(200, y, j.client.c_str(), pal::dim);
        cv->textR(470, y, j.state == 2 ? fmt("score %d", j.grade).c_str() : fmt("%d days, %s", j.deadline - G->day, money(j.pay).c_str()).c_str(), c);
        y += 13;
    }
    if (!shown) cv->text(22, y, "None yet.", pal::faint);

    panel(490, 376, 460, 140, "STUDIO");
    int t = playerTier(*G); static const int nextRep[] = { 12, 35, 75, 9999 };
    cv->text(504, 400, fmt("%s  (reputation %d%s)", TIER_NAMES[t], G->rep, t < 3 ? fmt(", next tier at %d", nextRep[t]).c_str() : "").c_str(), pal::text);
    cv->text(504, 413, fmt("Earned %s from %d jobs over %d nights out.", money((int)G->earned).c_str(), G->jobsDone, G->nightsOut).c_str(), pal::dim);
    cv->text(504, 426, fmt("Tonight: moon %.0f%%, %.1f h of darkness, dusk %s.", moonIllum(G->day) * 100, nightLenH(G->day), clockStr(G->day, 0).c_str()).c_str(), pal::dim);
    int ly = 442; for (int i = tmax(0, (int)G->log.size() - 3); i < (int)G->log.size(); i++) { std::string s = G->log[i]; while (s.size() > 4 && cv->textW(s.c_str()) > 430) s.pop_back(); cv->text(504, ly, s.c_str(), pal::faint); ly += 11; }
    if (button(504, 488, 150, 20, "Sleep until tomorrow", true, false, "Skip tonight. Weather changes, the Moon moves on, new jobs appear.")) { nextDay(*G); saveGame(*G); say(*G, "Slept. " + dateStr(G->day) + "."); }
    if (button(662, 488, 70, 20, "Save")) { saveGame(*G); say(*G, "Saved."); }
    if (button(740, 488, 200, 20, "Go observing →")) G->tab = TAB_OBSERVE;
}

// ============================================================ SHOP
static const char* SHOP_CATS[] = { "Mounts", "Optics", "Cameras", "Filters", "Accessories" };
static void drawShop() {
    panel(10, 32, 120, 484, "SHOP");
    for (int i = 0; i < 5; i++) if (button(18, 56 + i * 24, 104, 20, SHOP_CATS[i], true, G->shopCat == i)) { G->shopCat = i; G->shopSel = 0; }
    para(18, 190, 104, "DIY gear (barn door, masks, flat panel, dew heater...) is built at the WORKBENCH.", pal::faint);
    panel(138, 32, 340, 484, SHOP_CATS[G->shopCat]);
    int n = G->shopCat == 0 ? NMOUNT : G->shopCat == 1 ? NOPTIC : G->shopCat == 2 ? NCAMERA : G->shopCat == 3 ? NFILTER : NACC;
    int y = 56;
    for (int i = 0; i < n; i++) {
        const char* name = ""; int price = 0; bool own = false, diy = false, eq = false;
        switch (G->shopCat) {
        case 0: name = MOUNTS[i].name; price = MOUNTS[i].price; own = G->ownMount[i]; diy = MOUNTS[i].diy >= 0; eq = G->mount == i; break;
        case 1: name = OPTICS[i].name; price = OPTICS[i].price; own = G->ownOptic[i]; eq = G->optic == i; break;
        case 2: name = CAMERAS[i].name; price = CAMERAS[i].price; own = G->ownCam[i]; eq = G->camera == i; break;
        case 3: name = FILTERS[i].name; price = FILTERS[i].price; own = G->ownFilter[i]; diy = FILTERS[i].wheel && i >= 3 && i <= 5; eq = G->filter == i; break;
        case 4: name = ACCS[i].name; price = ACCS[i].price; own = G->ownAcc[i]; diy = ACCS[i].diy >= 0; eq = accActive(*G, i); break;
        }
        bool sel = G->shopSel == i;
        if (over(146, y, 324, 24) && g_in.clicked) { G->shopSel = i; g_in.clicked = false; sfx(SFX_CLICK); }
        cv->bevel(146, y, 324, 24, sel ? 0xFF1C2438 : pal::panel2, sel ? pal::accent : pal::line, 3);
        cv->text(154, y + 8, name, own ? pal::text : pal::dim);
        std::string ps = own ? (eq ? "in use" : "owned") : diy ? (G->shopCat == 3 ? "wheel set" : "DIY") : money(price);
        cv->textR(462, y + 8, ps.c_str(), own ? (eq ? pal::accent : pal::good) : diy ? pal::cool : pal::text);
        y += 28;
    }
    panel(486, 32, 464, 484, "DETAILS");
    int i = clampi(G->shopSel, 0, n - 1); int x = 500, yy = 58;
    float see = 2.5f;
    auto buyBtn = [&](int price, bool& own, const char* what) {
        if (own) return false;
        if (button(x, 482, 150, 24, fmt("Buy for %s", money(price).c_str()).c_str(), G->money >= price)) {
            G->money -= price; own = true; sfx(SFX_CASH); say(*G, fmt("Bought the %s.", what)); saveGame(*G); return true;
        }
        if (G->money < price) cv->text(x + 160, 490, "Not enough money.", pal::bad);
        return false;
    };
    switch (G->shopCat) {
    case 0: { const MountDef& m = MOUNTS[i];
        cv->text(x, yy, m.name, pal::accent, 2); yy += 24; yy = para(x, yy, 436, m.blurb, pal::text) + 8;
        static const char* TN[] = { "fixed", "barn door (DIY)", "single-axis tracker", "alt-azimuth GoTo", "German equatorial" };
        yy = para(x, yy, 436, fmt("Type: %s\nPayload: %.1f kg\nPeriodic error: %.0f\" peak-to-peak over %.0f s (the worm gear's one revolution)%s", TN[m.type], m.payload, m.pe, m.period, m.guideRms > 0 ? fmt("\nGuided accuracy: %.2f\" RMS", m.guideRms).c_str() : ""), pal::dim) + 8;
        if (m.pe > 0) yy = para(x, yy, 436, fmt("Physics: the error moves the star by up to π × %.0f\" / %.0fs × t ≈ %.2f\"/s. Over a 60 s sub that's ~%.0f\" of smear unguided.", m.pe, m.period, PI * m.pe / m.period, PI * m.pe / m.period * 60), pal::cool) + 4;
        if (m.type == MT_ALTAZ) yy = para(x, yy, 436, "Physics: field rotation rate = 15.04\"/s × cos(latitude) × cos(azimuth) / cos(altitude). It explodes near the zenith.", pal::cool);
        if (m.type == MT_TRIPOD) yy = para(x, yy, 436, "\"500 rule\": max untracked exposure ≈ 500 / focal length (on full frame). The honest version: trail = 15.04\" × cosδ × t, compare with your plate scale.", pal::cool);
        if (m.diy >= 0) para(x, 482, 436, "Built at the WORKBENCH.", pal::accent);
        else if (buyBtn(m.price, G->ownMount[i], m.name)) G->mount = i;
        if (G->ownMount[i] && G->mount != i && button(x, 482, 120, 24, "Use this")) G->mount = i;
        break; }
    case 1: { const OpticDef& o = OPTICS[i];
        cv->text(x, yy, o.name, pal::accent, 2); yy += 24; yy = para(x, yy, 436, o.blurb, pal::text) + 8;
        Rig r = buildRig(G->mount, i, G->camera, 0, G->accOn, G->gain, G->diy, 10);
        yy = para(x, yy, 436, fmt("Aperture %.0f mm, focal length %.0f mm (f/%.1f), %.1f kg%s", o.D, o.FL, o.FL / o.D, o.weight, o.obstruction > 0 ? fmt(", central obstruction %.0f%%", o.obstruction * 100).c_str() : ""), pal::dim) + 6;
        auto L = rigPhysics(r, see, 30); for (int k = 0; k < 9 && k < (int)L.size(); k++) yy = para(x, yy, 436, L[k], pal::cool);
        yy = para(x, yy + 4, 436, "(with your current camera, in 2.5\" seeing)", pal::faint);
        if (buyBtn(o.price, G->ownOptic[i], o.name)) G->optic = i;
        if (G->ownOptic[i] && G->optic != i && button(x, 482, 120, 24, "Use this")) G->optic = i;
        break; }
    case 2: { const CameraDef& c = CAMERAS[i];
        cv->text(x, yy, c.name, pal::accent, 2); yy += 24; yy = para(x, yy, 436, c.blurb, pal::text) + 8;
        yy = para(x, yy, 436, fmt("%s, %.2f µm pixels, %d × %d (%.1f × %.1f mm)\nQE: B %.0f%%  G %.0f%%  R %.0f%%  Hα %.0f%%\nRead noise %.1f e-, full well %.0f e-\n%s", c.mono ? "Monochrome" : "Colour (Bayer)", c.pix, c.wPx, c.hPx, c.pix * c.wPx / 1000, c.pix * c.hPx / 1000,
            c.qe[0] * 100, c.qe[1] * 100, c.qe[2] * 100, c.qe[3] * 100 * (c.dslr ? 0.22f : 1), c.rn, c.fw, c.cooled < 0 ? fmt("Regulated cooling to %.0f°C", c.cooled).c_str() : fmt("Uncooled: runs %.0f°C above the air", c.selfHeat).c_str()), pal::dim) + 6;
        yy = para(x, yy, 436, fmt("Dark current: %.2f e-/s at 25°C, halving every 6.3°C colder: %.3f e-/s at 0°C, %.4f at -10°C.", c.d25, c.d25 * powf(2, -25 / 6.3f), c.d25 * powf(2, -35 / 6.3f)), pal::cool) + 4;
        if (!c.mono) yy = para(x, yy, 436, "A Bayer matrix puts a red, green or blue filter over each pixel: each colour only gets a quarter to a half of the pixels, so a colour sensor collects ~1/2 the signal per channel of a mono sensor behind a filter.", pal::cool);
        if (buyBtn(c.price, G->ownCam[i], c.name)) G->camera = i;
        if (G->ownCam[i] && G->camera != i && button(x, 482, 120, 24, "Use this")) G->camera = i;
        break; }
    case 3: { const FilterDef& f = FILTERS[i];
        cv->text(x, yy, f.name, pal::accent, 2); yy += 24; yy = para(x, yy, 436, f.blurb, pal::text) + 8;
        yy = para(x, yy, 436, fmt("Passes: blue %.0f%%, green %.0f%%, red %.0f%%, Hα %.0f%%, OIII %.0f%%\nSky glow passed: %.0f%% / %.0f%% / %.0f%%", f.cont[0] * 100, f.cont[1] * 100, f.cont[2] * 100, f.line[0] * 100, f.line[1] * 100, f.sky[0] * 100, f.sky[1] * 100, f.sky[2] * 100), pal::dim) + 6;
        yy = para(x, yy, 436, "Physics: an emission nebula puts most of its light into a few spectral lines. A 7 nm window around a line keeps nearly all of it while rejecting ~95% of the continuum sky glow, so SNR ≈ S/√B climbs by ~√20 ≈ 4.5× for the same time.", pal::cool);
        if (f.wheel && i >= 3 && i <= 5) para(x, 482, 436, "Comes with the filter wheel + RGB set (Accessories).", pal::accent);
        else buyBtn(f.price, G->ownFilter[i], f.name);
        if (G->ownFilter[i] && G->filter != i && button(x + 160, 482, 120, 24, "Use this")) G->filter = i;
        break; }
    case 4: { const AccDef& a = ACCS[i];
        cv->text(x, yy, a.name, pal::accent, 2); yy += 24; yy = para(x, yy, 436, a.blurb, pal::text) + 8;
        if (a.diy >= 0) { para(x, yy, 436, "This one you make yourself at the WORKBENCH" + std::string(a.price ? " or buy ready-made." : "."), pal::accent); }
        else if (buyBtn(a.price, G->ownAcc[i], a.name)) { G->accOn[i] = true; if (i == ACC_WHEEL) G->ownFilter[3] = G->ownFilter[4] = G->ownFilter[5] = true; }
        if (G->ownAcc[i]) { bool on = G->accOn[i]; checkbox(x + 170, 490, "Fitted to the rig", on); G->accOn[i] = on; }
        break; }
    }
}

// ============================================================ WORKBENCH
static void drawGraph(int x, int y, int w, int h, const char* xl, const char* yl) {
    cv->fill(x, y, w, h, pal::bg); cv->rect(x, y, w, h, pal::line);
    cv->text(x + 4, y + 3, yl, pal::faint); cv->textR(x + w - 4, y + h - 11, xl, pal::faint);
}
static void drawBench() {
    panel(10, 32, 300, 484, "WORKBENCH");
    for (int i = 0; i < NDIY; i++) {
        int y = 56 + i * 40; bool sel = G->benchSel == i;
        if (over(18, y, 284, 34) && g_in.clicked) { G->benchSel = i; g_in.clicked = false; sfx(SFX_CLICK); }
        cv->bevel(18, y, 284, 34, sel ? 0xFF1C2438 : pal::panel2, sel ? pal::accent : pal::line, 3);
        cv->text(28, y + 7, DIYS[i].name, pal::text);
        cv->text(28, y + 19, G->diy.built[i] ? fmt("built, quality %.0f%%", G->diy.quality[i] * 100).c_str() : fmt("parts %s", money(DIYS[i].parts).c_str()).c_str(), G->diy.built[i] ? pal::good : pal::dim);
    }
    int i = G->benchSel; const DiyDef& d = DIYS[i];
    panel(318, 32, 632, 484, d.name);
    int x = 332, y = 58;
    y = para(x, y, 600, d.blurb, pal::text) + 8;
    float& p = G->diy.param[i];
    cv->text(x, y, fmt("%s: %.*f %s", d.param, d.pstep < 1 ? (d.pstep < 0.1f ? 2 : 1) : 0, p, d.unit).c_str(), pal::accent); y += 14;
    if (button(x, y, 20, 15, "-")) p = tmax(d.pmin, p - d.pstep);
    slider(x + 28, y + 3, 520, p, d.pmin, d.pmax, "Drag, or use the mouse wheel.");
    if (button(x + 556, y, 20, 15, "+")) p = tmin(d.pmax, p + d.pstep);
    p = roundf(p / d.pstep) * d.pstep; p = clampf(p, d.pmin, d.pmax);
    y += 26;
    Rig r = gameRig(*G, G->filter, G->gain, 8);
    float q = 0; std::vector<std::string> L;
    int gx = x, gy = 300, gw = 600, gh = 160;
    switch (i) {
    case 0: {
        float ideal = 228.55f; float err = ideal / p - 1;
        q = clampf(1 - fabsf(err) / 0.03f, 0, 1);
        L.push_back(fmt("Plank must turn 2π rad / 1436.07 min = %.6f rad/min", 2 * PI / 1436.07f));
        L.push_back(fmt("Rod advances 1.0 mm/min, so angular rate = 1.0 / r = %.6f rad/min", 1.0f / p));
        L.push_back(fmt("Ideal r = 1436.07 / 2π = 228.55 mm.  Yours: rate error %+.2f%%", err * 100));
        L.push_back(fmt("Drift after a 60 s sub: %.1f\" = %.1f px with the %s", fabsf(err) * SIDEREAL * 60, fabsf(err) * SIDEREAL * 60 / r.plate, OPTICS[G->optic].name));
        float w = 2 * PI / 86164.0f; float tang = (w * 1200 - atanf(w * 1200)) * (float)ARCSEC_PER_RAD;
        L.push_back(fmt("Tangent error (straight rod): %.1f\" behind after 20 min. Rewind every 40 min.", tang));
        drawGraph(gx, gy, gw, gh, "time (min) → 40", "tracking error (\")");
        for (int k = 0; k < gw - 2; k++) {
            float t = (float)k / gw * 2400; float e2 = err * SIDEREAL * t - (w * t - atanf(w * t)) * (float)ARCSEC_PER_RAD;
            int yy = gy + gh / 2 - (int)clampf(e2 * 0.4f, -gh / 2 + 2, gh / 2 - 2); cv->put(gx + 1 + k, yy, pal::accent);
        }
        cv->hline(gx + 1, gx + gw - 2, gy + gh / 2, pal::line);
        break; }
    case 1: {
        float ideal = r.FL / 175.0f; q = clampf(1 - fabsf(p - ideal) / (ideal * 0.6f), 0.15f, 1);
        L.push_back(fmt("For the %s: FL %.0f mm → slot width %.1f-%.1f mm (FL/200 to FL/150)", OPTICS[G->optic].name, r.FL, r.FL / 200, r.FL / 150));
        L.push_back("Too fine: spikes long but faint. Too coarse: spikes short and the offset is hard to read.");
        L.push_back(fmt("The middle spike moves by about 9/32 × D/FL × defocus. CFZ here: ±%.0f µm.", cfzMM(r.N) * 500));
        drawGraph(gx, gy, gw, gh, "", "mask preview");
        int cx = gx + gw / 2, cy = gy + gh / 2, R = 70;
        for (int yy = -R; yy <= R; yy++) for (int xx = -R; xx <= R; xx++) {
            if (xx * xx + yy * yy > R * R) continue; bool open;
            float s = tmax(2.0f, p * 3);
            if (yy < 0) open = fmodf(fabsf(xx * 0.7071f + yy * 0.7071f) + 1000, s * 2) < s; else if (xx < 0) open = fmodf(fabsf((float)xx) + 1000, s * 2) < s; else open = fmodf(fabsf((float)yy) + 1000, s * 2) < s;
            if (xx * xx + yy * yy < 64) open = false;
            cv->put(cx + xx, cy + yy, open ? 0xFF0A0A0A : 0xFF8A7050);
        }
        break; }
    case 2: {
        int n = (int)p; float unev = 0.06f * powf(0.5f, (float)n), bright = powf(0.7f, (float)n);
        float rate = 4.0e5f / sq(r.N) * bright; float tflat = r.fw * 0.5f / rate;
        q = (1 - unev / 0.07f) * (tflat < 0.2f ? 0.5f : tflat > 8 ? 0.7f : 1.0f);
        L.push_back(fmt("Panel unevenness: 6%% × 0.5^%d = %.2f%% (it gets baked into every flat)", n, unev * 100));
        L.push_back(fmt("Brightness: 0.7^%d = %.0f%% → %.0f e-/s per pixel at f/%.1f", n, bright * 100, rate, r.N));
        L.push_back(fmt("Flat exposure to reach half full well (%.0f e-): %.2f s", r.fw * 0.5f, tflat));
        L.push_back(tflat < 0.2f ? "Too bright: the shutter/rolling readout leaves bands across sub-0.2 s flats." : tflat > 8 ? "Very dim: long flats pick up dark current, and you'll be at it all morning." : "Good: comfortably between 0.2 s and 8 s.");
        L.push_back("Flats work by division: light / normalised flat cancels vignetting and dust shadows.");
        drawGraph(gx, gy, gw, gh, "diffuser sheets → 8", "unevenness (red) / brightness (blue)");
        for (int k = 0; k <= 8; k++) {
            int px = gx + 20 + k * (gw - 40) / 8;
            int h1 = (int)(0.06f * powf(0.5f, (float)k) / 0.06f * (gh - 30)), h2 = (int)(powf(0.7f, (float)k) * (gh - 30));
            cv->fill(px - 8, gy + gh - 4 - h1, 7, h1, k == n ? pal::ha : 0xFF6A2A30); cv->fill(px + 1, gy + gh - 4 - h2, 7, h2, k == n ? pal::cool : 0xFF2A3A60);
        }
        break; }
    case 3: {
        float P = 144.0f / p, need = r.D / 25.0f;
        q = clampf(P / need, 0, 1) * (P > need * 1.4f ? 0.7f : 1);
        L.push_back(fmt("P = V² / R = 12² / %.0f = %.1f W", p, P));
        L.push_back(fmt("Needed for %.0f mm of glass: ~D/25 = %.1f W (radiative cooling to the sky)", r.D, need));
        L.push_back(fmt("Current draw I = V/R = %.2f A from the battery", 12.0f / p));
        L.push_back(P < need ? "Underpowered: the glass still drops below the dew point on damp nights." : P > need * 1.4f ? "Overpowered: warm air rises off the lens cell and boils the image (tube currents, softer stars)." : "Just right.");
        drawGraph(gx, gy, gw, gh, "resistance (Ω) → 80", "power (W)");
        for (int k = 0; k < gw - 2; k++) { float R = 4 + (float)k / gw * 76; float pw = 144 / R; int yy = gy + gh - 2 - (int)clampf(pw * 4, 0, gh - 4); cv->put(gx + 1 + k, yy, pal::accent); }
        int ny = gy + gh - 2 - (int)clampf(need * 4, 0, gh - 4); for (int k = 0; k < gw; k += 4) cv->put(gx + k, ny, pal::good);
        int mx = gx + 1 + (int)((p - 4) / 76 * gw); cv->vline(mx, gy + 1, gy + gh - 2, pal::text);
        break; }
    case 4: {
        float dT = tecCooling(p); float best = 9.0f / 2.2f;
        q = clampf(dT / tecCooling(best), 0, 1);
        L.push_back(fmt("Net cooling ΔT = αI - ½I²R ≈ 9·I - 1.1·I² = %.1f°C", dT));
        L.push_back(fmt("Optimum at I = 9 / 2.2 = %.1f A. Beyond it, resistive heating (I²R) wins.", best));
        L.push_back(fmt("Dark current falls by 2^(ΔT/6.3) = %.1f×", powf(2, dT / 6.3f)));
        L.push_back(fmt("Power drawn: %.0f W. Watch for frost on the sensor if it goes below the dew point.", 12 * p * 0.8f));
        drawGraph(gx, gy, gw, gh, "current (A) → 7", "ΔT (°C)");
        for (int k = 0; k < gw - 2; k++) { float I = 0.5f + (float)k / gw * 6.5f; int yy = gy + gh - 4 - (int)clampf(tecCooling(I) * 7, 0, gh - 6); cv->put(gx + 1 + k, yy, pal::cool); }
        int mx = gx + 1 + (int)((p - 0.5f) / 6.5f * gw); cv->vline(mx, gy + 1, gy + gh - 2, pal::text);
        break; }
    case 5: {
        float shift = fabsf(p - 1) * (1.5f - 1) / 1.5f;
        q = clampf(1 - shift / 0.1f, 0, 1);
        L.push_back("Stock IR-cut filter passes ~22% at 656 nm (Hα). Removed: ~95%.");
        L.push_back(fmt("Focus shift of a plate of thickness t, index n=1.5: t(n-1)/n → |%.2f - 1.00| × 0.333 = %.3f mm", p, shift));
        L.push_back(shift > 0.05f ? "Too far: camera lenses only have ~0.05 mm of focus travel past infinity. Stars will never be sharp." : "Within the lens's focus margin.");
        drawGraph(gx, gy, gw, gh, "wavelength (nm) 400 → 700", "transmission: stock (grey) / modded (orange)");
        for (int k = 0; k < gw - 2; k++) {
            float nm = 400 + 300.0f * k / gw; float stock = nm < 420 ? 0.3f : nm < 600 ? 0.95f : 0.95f * expf(-sq((nm - 600) / 45)); float mod = nm < 410 ? 0.5f : 0.95f;
            cv->put(gx + 1 + k, gy + gh - 4 - (int)(stock * (gh - 10)), pal::dim); cv->put(gx + 1 + k, gy + gh - 4 - (int)(mod * (gh - 10)) - 1, pal::accent);
            if (fabsf(nm - 656) < 0.6f) cv->vline(gx + 1 + k, gy + 2, gy + gh - 3, pal::ha);
        }
        break; }
    case 6: {
        float step = 40.0f / p; float cfz = cfzMM(r.N) * 1000;
        q = clampf((cfz / 4) / step, 0, 1) * (p > 12 ? 0.85f : 1);
        L.push_back(fmt("Step size 40 µm / %.0f = %.1f µm", p, step));
        L.push_back(fmt("Critical focus zone at f/%.1f: 4.88 λ N² = %.0f µm wide. Steps want to be < CFZ/4 = %.0f µm.", r.N, cfz, cfz / 4));
        L.push_back(fmt("A focus run takes about %.0f s; it runs whenever the temperature drops 1°C.", 60 + 25 * p));
        L.push_back(fmt("Thermal shift of this tube: %.3f mm per °C (about %.1f CFZ).", r.thermal, r.thermal / (cfz / 1000)));
        drawGraph(gx, gy, gw, gh, "focus position →", "star size (HFR) V-curve");
        for (int k = 0; k < gw - 2; k++) { float f = ((float)k / gw - 0.5f) * 8 * cfz; float h = sqrtf(sq(cfz * 0.5f) + sq(f)); int yy = gy + gh - 4 - (int)clampf(h / (4 * cfz) * (gh - 10), 0, gh - 6); cv->put(gx + 1 + k, yy, pal::accent); }
        for (float s = -4 * cfz; s < 4 * cfz; s += step) { int px = gx + 1 + (int)((s / (8 * cfz) + 0.5f) * gw); if (px > gx && px < gx + gw) cv->put(px, gy + gh - 3, pal::text); }
        break; }
    }
    for (auto& s : L) y = para(x, y, 600, s, pal::cool) + 1;
    cv->text(x, 472, fmt("Build quality if you build it like this: %.0f%%", q * 100).c_str(), q > 0.8f ? pal::good : q > 0.5f ? pal::accent : pal::bad);
    bool can = G->money >= d.parts;
    if (button(x, 486, 200, 22, fmt("%s (%s parts)", G->diy.built[i] ? "Rebuild" : "Build it", money(d.parts).c_str()).c_str(), can)) {
        G->money -= d.parts; G->diy.built[i] = true; G->diy.bp[i] = p; G->diy.quality[i] = q;
        static const int grant[] = { -1, ACC_BAHTINOV, ACC_FLATPANEL, ACC_DEW, ACC_PELTIER, ACC_ASTROMOD, ACC_AUTOFOCUS };
        if (i == 0) G->ownMount[1] = true; else { G->ownAcc[grant[i]] = true; G->accOn[grant[i]] = true; }
        sfx(SFX_DONE); say(*G, fmt("Built: %s (quality %.0f%%).", d.name, q * 100)); saveGame(*G);
    }
    if (!can) cv->text(x + 210, 494, "Can't afford the parts.", pal::bad);
}
