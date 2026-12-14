#pragma once
/* Second batch of effects. Included from effects.h after the shared helpers. */

static std::vector<float> edgeMap(const Image& im, int pre) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, pre, 1);
    std::vector<float> M(L.size(), 0.f);
    double sum = 0;
    for (int y = 1; y < im.h - 1; y++)
        for (int x = 1; x < im.w - 1; x++) {
            auto l = [&](int dx, int dy) { return L[(size_t)(y + dy) * im.w + x + dx]; };
            float gx = -l(-1, -1) - 2 * l(-1, 0) - l(-1, 1) + l(1, -1) + 2 * l(1, 0) + l(1, 1);
            float gy = -l(-1, -1) - 2 * l(0, -1) - l(1, -1) + l(-1, 1) + 2 * l(0, 1) + l(1, 1);
            float m = sqrtf(gx * gx + gy * gy);
            M[(size_t)y * im.w + x] = m; sum += m;
        }
    float k = (float)(sum / M.size()) * 4 + 1e-4f;
    for (auto& m : M) m = sat(m / k);
    return M;
}
static void textBlock(Image& im, int cx, int y, const char* s, int maxW, int sc, uint32_t col, bool fancy = false) {
    sc = fitScale(s, maxW, sc);
    drawTextCentered(im, cx, y, s, sc, col, fancy);
}
static const char* pickStr(Rng& R, const char* const* list, int n) { return list[R.i(0, n - 1)]; }
#define PICK(R, arr) pickStr(R, arr, (int)(sizeof(arr) / sizeof(arr[0])))

static Image rotateOnto(const Image& src, int W, int H, float ang, uint32_t bg, const Image* bgImg = nullptr) {
    Image out = bgImg ? *bgImg : Image(W, H, bg);
    float cx = W * .5f, cy = H * .5f, ca = cosf(ang), sa = sinf(ang);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = x - cx, dy = y - cy;
            float sx = dx * ca + dy * sa + src.w * .5f, sy = -dx * sa + dy * ca + src.h * .5f;
            if (sx < 0 || sy < 0 || sx > src.w - 1 || sy > src.h - 1) continue;
            out(x, y) = sampleBil(src, sx, sy);
        }
    return out;
}

/* ---------------------------------------------------------------- */

static void fxMagicEye(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    std::vector<float> Z = lumMap(im);
    blurF(Z, W, H, std::max(1, W / 150), 2);
    int E = std::max(40, W / 8);
    float mu = 1 / 3.f;
    auto pal = kmeans(im, 8, R);
    for (auto& c : pal) { float h, s, v; rgb2hsv(c, h, s, v); c = hsv2rgb(h, std::max(.5f, s), std::max(.45f, v)); }
    std::vector<int> same(W);
    std::vector<uint32_t> col(W);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) same[x] = x;
        for (int x = 0; x < W; x++) {
            float z = Z[(size_t)y * W + x];
            int s = (int)((1 - mu * z) * E / (2 - mu * z) + .5f);
            int left = x - s / 2, right = left + s;
            if (left < 0 || right >= W) continue;
            int l = same[left];
            while (l != left && l != right) {
                if (l < right) { left = l; l = same[left]; }
                else { same[left] = right; left = right; l = same[left]; right = l; }
            }
            same[left] = right;
        }
        for (int x = W - 1; x >= 0; x--) {
            if (same[x] == x) col[x] = mulc(pal[R.i(0, (int)pal.size() - 1)], R.r(.75f, 1.1f));
            else col[x] = col[same[x]];
            im(x, y) = col[x];
        }
    }
    float dy = H * .05f;
    fillCircle(im, W * .5f - E * .5f, dy, std::max(4.f, W / 120.f), 0xFF000000);
    fillCircle(im, W * .5f + E * .5f, dy, std::max(4.f, W / 120.f), 0xFF000000);
}

static void fxCRT(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int p = std::max(6, W / R.i(70, 120));
    Image m(W, H, 0xFF000000);
    for (int cy = 0; cy * p < H + p; cy++)
        for (int cx = 0; cx * p < W; cx++) {
            int oy = (cx & 1) ? p / 2 : 0;
            uint32_t c = avgRect(im, cx * p, cy * p - oy, p, p);
            int ch[3] = {CR(c), CG(c), CB(c)};
            for (int k = 0; k < 3; k++) {
                int x0 = cx * p + k * p / 3, ww = std::max(1, p / 3 - 1);
                for (int y = cy * p - oy + 1; y < cy * p - oy + p - 1; y++)
                    for (int x = x0; x < x0 + ww; x++) {
                        if (!m.in(x, y)) continue;
                        float edge = 1 - .35f * fabsf((y - (cy * p - oy + p * .5f)) / (p * .5f));
                        int v = (int)(ch[k] * edge * 1.7f);
                        m(x, y) = rgb(k == 0 ? v : v / 6, k == 1 ? v : v / 6, k == 2 ? v : v / 6);
                    }
            }
        }
    Image glow = m; blur(glow, std::max(2, p), 2);
    for (size_t i = 0; i < m.p.size(); i++) { uint32_t a = m.p[i], b = glow.p[i]; m.p[i] = rgb(CR(a) + CR(b), CG(a) + CG(b), CB(a) + CB(b)); }
    float cx = W * .5f, cyy = H * .5f;
    im = warpImg(m, W, H, [&](float x, float y, float& sx, float& sy) {
        float dx = (x - cx) / cx, dy = (y - cyy) / cyy, r2 = dx * dx + dy * dy;
        float k = 1 + .12f * r2;
        sx = cx + dx * k * cx; sy = cyy + dy * k * cyy;
        if (sx < 0 || sy < 0 || sx > W - 1 || sy > H - 1) { sx = -1000; sy = -1000; }
    });
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = (x - cx) / cx, dy = (y - cyy) / cyy, r2 = dx * dx + dy * dy, k = 1 + .12f * r2;
            if (fabsf(dx * k) > 1 || fabsf(dy * k) > 1) im(x, y) = 0xFF0A0A0A;
        }
    vignette(im, .5f, .5f);
}

static void fxMugshot(Image& im, Rng& R) {
    adjustImg(im, .35f, 1.15f, .03f);
    int W = im.w, H = im.h;
    int sc = std::max(1, H / 260);
    int feet = 7;
    for (int k = 0; k <= feet * 2; k++) {
        int y = H - (int)((float)k / (feet * 2) * H * 1.05f);
        bool major = k % 2 == 0;
        fillRect(im, 0, y, W, major ? 2 * sc : sc, 0xFF202020, .45f);
        if (major) { char b[8]; snprintf(b, sizeof b, "%d'0", k / 2); drawText(im, 6 * sc, y + 3 * sc, b, sc * 2, 0xFF202020); drawText(im, W - textWidth(b, sc * 2) - 6 * sc, y + 3 * sc, b, sc * 2, 0xFF202020); }
    }
    int pw = (int)(W * .46f), ph = (int)(H * .2f), px = (W - pw) / 2, py = H - ph - H / 20;
    fillRect(im, px + 4 * sc, py + 4 * sc, pw, ph, 0xFF000000, .4f);
    fillRect(im, px, py, pw, ph, 0xFF0C0C0E);
    static const char* depts[] = {"FUNT COUNTY SHERIFF", "DEPT OF VIBES", "PICTURE POLICE", "FUNT P.D."};
    char num[32]; snprintf(num, sizeof num, "%04d %03d %02d", R.i(0, 9999), R.i(0, 999), R.i(0, 99));
    char dt[32]; snprintf(dt, sizeof dt, "%02d.%02d.%02d", R.i(1, 12), R.i(1, 28), R.i(80, 99));
    int line = ph / 4;
    textBlock(im, W / 2, py + line / 3, PICK(R, depts), pw - 12 * sc, std::max(1, line / 9), 0xFFF0F0F0);
    textBlock(im, W / 2, py + line + line / 2, num, pw - 12 * sc, std::max(1, line / 7), 0xFFF0F0F0);
    textBlock(im, W / 2, py + line * 3, dt, pw - 12 * sc, std::max(1, line / 9), 0xFFF0F0F0);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float d = sqrtf((x - W * .5f) * (x - W * .5f) + (y - H * .45f) * (y - H * .45f)) / (W * .6f);
            im(x, y) = mixc(im(x, y), 0xFFFFFFFF, .12f * (1 - sat(d)));
        }
}

static void fxWanted(Image& im, Rng& R) {
    static const char* crimes[] = {"FOR CRIMES AGAINST PHOTOGRAPHY", "FOR STEALING ALL THE SPOONS", "FOR BEING WEIRD AT THE SALOON", "FOR LICKING THE BUTTER",
                                   "FOR RUSTLING A SINGLE GOAT", "FOR OWING THE DOCTOR 4 CENTS", "FOR LOOKING LIKE THAT"};
    static const char* bounty[] = {"$5,000 REWARD", "$12 REWARD", "REWARD: ONE HAM", "$1,000,000 REWARD", "REWARD: A NICE HAT"};
    int W = (int)(im.w * 1.3f), H = (int)(im.h * 1.85f);
    Noise N(R.i(1, 9999));
    Image out(W, H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float n = N.fbm(x * .01f, y * .01f, 4);
            float ex = fabsf(x - W * .5f) / (W * .5f), ey = fabsf(y - H * .5f) / (H * .5f);
            float burn = smoothstep(.8f, 1.05f, std::max(ex, ey) + (n - .5f) * .3f);
            out(x, y) = mulc(rgb(226, 196, 140), (.85f + .25f * n) * (1 - burn * .75f));
        }
    uint32_t ink = rgb(60, 30, 14);
    int sc = std::max(2, W / 90);
    int y = H / 26;
    textBlock(out, W / 2, y, "WANTED", (int)(W * .85f), sc * 2, ink);
    y += 7 * fitScale("WANTED", (int)(W * .85f), sc * 2) + H / 40;
    Image s = im;
    for (auto& c : s.p) { float l = lumc(c); c = mixc(rgbf(l * 1.05f, l * .85f, l * .6f), rgb(226, 196, 140), .15f); }
    int x0 = (W - im.w) / 2;
    fillRect(out, x0 - sc, y - sc, im.w + 2 * sc, im.h + 2 * sc, ink);
    for (int yy = 0; yy < im.h; yy++) for (int xx = 0; xx < im.w; xx++) out(x0 + xx, y + yy) = s(xx, yy);
    y += im.h + H / 40;
    textBlock(out, W / 2, y, "DEAD OR ALIVE", (int)(W * .8f), sc, ink);
    y += 7 * fitScale("DEAD OR ALIVE", (int)(W * .8f), sc) + H / 50;
    const char* b = PICK(R, bounty);
    textBlock(out, W / 2, y, b, (int)(W * .85f), sc + sc / 2, ink);
    y += 7 * fitScale(b, (int)(W * .85f), sc + sc / 2) + H / 50;
    textBlock(out, W / 2, y, PICK(R, crimes), (int)(W * .85f), std::max(1, sc / 2), ink);
    im = out;
}

static void fxPolaroid(Image& im, Rng& R) {
    static const char* caps[] = {"SUMMER '03 ??", "MOM'S BIRTHDAY (?)", "DO NOT LOSE", "WHO IS THIS", "BEST DAY EVER", "BEFORE THE INCIDENT", "GARY (NOT GARY)", "DON'T SHOW DAD"};
    Image p = im;
    for (auto& c : p.p) {
        float r = CR(c) / 255.f, g = CG(c) / 255.f, b = CB(c) / 255.f;
        r = .1f + r * .85f; g = .08f + g * .82f; b = .14f + b * .7f;
        c = rgbf(r * 1.05f, g, b);
    }
    vignette(p, .35f, .5f);
    int bw = std::max(8, p.w / 16), bb = bw * 4;
    Image pol(p.w + 2 * bw, p.h + bw + bb, rgb(246, 243, 234));
    for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) pol(bw + x, bw + y) = p(x, y);
    const char* c = PICK(R, caps);
    int sc = std::max(1, bb / 14);
    textBlock(pol, pol.w / 2, p.h + bw + (bb - 7 * sc) / 2, c, pol.w - 4 * bw, sc, rgb(30, 40, 110));
    int W = (int)(pol.w * 1.18f), H = (int)(pol.h * 1.12f);
    Image bg(W, H);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) bg(x, y) = mulc(rgb(170, 120, 70), .7f + .5f * N.fbm(x * .05f, y * .05f, 3) + (N.hash(x, y) - .5f) * .15f);
    float ang = R.r(-.08f, .08f);
    Image sh = Image(pol.w, pol.h, 0xFF000000);
    Image out = bg;
    Image shadowed = rotateOnto(sh, W, H, ang, 0, &bg);
    for (size_t i = 0; i < out.p.size(); i++) out.p[i] = mixc(bg.p[i], shadowed.p[i], .45f);
    Image shifted(W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) shifted(x, y) = out.get(x - W / 80, y - W / 80);
    out = rotateOnto(pol, W, H, ang, 0, &shifted);
    int tw = W / 5, th = W / 22;
    fillRect(out, (W - tw) / 2, (H - pol.h) / 2 - th / 2, tw, th, rgb(240, 236, 200), .55f);
    im = out;
}

static void fxTradingCard(Image& im, Rng& R) {
    static const char* adj[] = {"SOGGY", "ANCIENT", "TURBO", "CURSED", "MILD", "FERAL", "HOLY", "DAMP", "MEGA", "SUSPICIOUS"};
    static const char* noun[] = {"TOASTER", "GOBLIN", "PIGEON", "LANDLORD", "SPOON", "WIZARD", "LASAGNA", "UNCLE", "CRAB", "DENTIST"};
    static const char* abil[] = {"Once per turn, may be weird.", "Cannot be returned to the store.", "Smells faintly of soup.", "Wins ties. Loses everything else.",
                                 "If played on a Tuesday, nothing happens.", "Immune to criticism.", "Draw a card. Then draw a horse."};
    int cw = (int)(im.w * 1.16f), chh = (int)(cw * 1.4f);
    int m = cw / 22;
    Image card(cw, chh, rgb(200, 160, 60));
    uint32_t panel = rgb(240, 232, 210), ink = rgb(30, 24, 20);
    fillRect(card, m, m, cw - 2 * m, chh - 2 * m, rgb(120, 90, 40));
    fillRect(card, m + 3, m + 3, cw - 2 * m - 6, chh - 2 * m - 6, panel);
    char name[64]; snprintf(name, sizeof name, "%s %s", PICK(R, adj), PICK(R, noun));
    int nameH = chh / 12;
    int sc = std::max(1, nameH / 11);
    char lv[16]; snprintf(lv, sizeof lv, "HP %d", R.i(1, 99) * 10);
    int lvW = textWidth(lv, sc);
    int ns = fitScale(name, cw - 4 * m - lvW - 2 * m, sc);
    drawText(card, m * 2, m + (nameH - 7 * ns) / 2, name, ns, ink);
    drawText(card, cw - m * 2 - lvW, m + (nameH - 7 * sc) / 2, lv, sc, rgb(170, 20, 20));
    int iw = cw - 4 * m, ih = (int)(iw * (float)im.h / im.w);
    ih = std::min(ih, chh / 2);
    Image pic = resizeImg(im, iw, ih);
    int iy = m + nameH;
    fillRect(card, 2 * m - 3, iy - 3, iw + 6, ih + 6, rgb(90, 70, 30));
    for (int y = 0; y < ih; y++) for (int x = 0; x < iw; x++) card(2 * m + x, iy + y) = pic(x, y);
    int ty = iy + ih + m;
    auto lines = wrapWords(PICK(R, abil), std::max(8, (iw) / (6 * sc)));
    for (auto& l : lines) { drawText(card, 2 * m, ty, l.c_str(), sc, ink); ty += 10 * sc; }
    char st[48]; snprintf(st, sizeof st, "ATK %d  /  DEF %d", R.i(0, 40) * 100, R.chance(.3f) ? 0 : R.i(1, 40) * 100);
    int ss = fitScale(st, cw - 4 * m, sc);
    drawText(card, 2 * m, chh - 2 * m - 9 * ss, st, ss, ink);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < chh; y++)
        for (int x = 0; x < cw; x++) {
            float t = (x + y) * 4.f / cw + N.fbm(x * .01f, y * .01f, 2) * 3;
            uint32_t holo = hsv2rgb(t, .6f, 1);
            float a = .12f + .12f * sinf(t * 6);
            card(x, y) = mixc(card(x, y), holo, a);
        }
    im = card;
}

static void fxSubtitles(Image& im, Rng& R) {
    static const char* subs[] = {"[ominous accordion music]", "[distant goose]", "I told you not to microwave the fork.", "[sobbing in french]",
                                 "...and that's why the house is in the lake.", "[sound of a single grape]", "Is that... my lasagna?", "[crowd murmurs about cheese]",
                                 "We were never here. Neither was the horse.", "[intense whispering intensifies]", "You absolute spoon."};
    for (auto& c : im.p) {
        float r = CR(c) / 255.f, g = CG(c) / 255.f, b = CB(c) / 255.f, l = .3f * r + .59f * g + .11f * b;
        r = lerpf(r, l, .3f); g = lerpf(g, l, .3f); b = lerpf(b, l, .3f);
        r += (l - .5f) * .25f; b -= (l - .5f) * .25f; g += (l - .5f) * .05f;
        c = rgbf((r - .5f) * 1.15f + .5f, (g - .5f) * 1.15f + .5f, (b - .5f) * 1.15f + .5f);
    }
    int bar = std::max(0, (im.h - (int)(im.w / 2.39f)) / 2);
    bar = std::max(bar, im.h / 10);
    fillRect(im, 0, 0, im.w, bar, 0xFF000000);
    fillRect(im, 0, im.h - bar, im.w, bar, 0xFF000000);
    const char* s = PICK(R, subs);
    int sc = fitScale(s, im.w * 9 / 10, std::max(2, im.w / 220));
    drawTextCentered(im, im.w / 2, im.h - bar - 12 * sc, s, sc, rgb(255, 240, 150), true);
}

static void fxNewspaper(Image& im, Rng& R) {
    static const char* heads[] = {"LOCAL PICTURE RUINED", "EXPERTS BAFFLED BY THIS", "MAN SEES THING", "IT'S HAPPENING AGAIN", "TOWN DEMANDS ANSWERS",
                                  "SCIENTISTS: 'NO COMMENT'", "MAYOR RESIGNS OVER PHOTO", "WE ASKED A GOOSE"};
    int W = (int)(im.w * 1.3f), H = (int)(im.h * 1.75f);
    uint32_t paper = rgb(232, 226, 208), ink = rgb(28, 26, 26);
    Image out(W, H, paper);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) out(x, y) = mulc(paper, .94f + .08f * N.fbm(x * .02f, y * .02f, 3));
    int m = W / 20, sc = std::max(2, W / 120);
    int y = m / 2;
    textBlock(out, W / 2, y, "THE DAILY FUNT", W - 2 * m, sc * 2, ink);
    y += 7 * fitScale("THE DAILY FUNT", W - 2 * m, sc * 2) + sc * 3;
    fillRect(out, m, y, W - 2 * m, std::max(1, sc / 2), ink);
    char dl[64]; snprintf(dl, sizeof dl, "MONDAY, DECEMBER 14   VOL. %d   %d CENTS", R.i(2, 300), R.i(5, 95));
    textBlock(out, W / 2, y + sc * 2, dl, W - 2 * m, std::max(1, sc / 2), ink);
    y += sc * 8;
    fillRect(out, m, y, W - 2 * m, std::max(1, sc / 2), ink);
    y += sc * 3;
    const char* hd = PICK(R, heads);
    int hs = fitScale(hd, W - 2 * m, sc * 2);
    textBlock(out, W / 2, y, hd, W - 2 * m, hs, ink);
    y += 7 * hs + sc * 3;
    int pw = W - 2 * m, ph = std::min((int)(pw * (float)im.h / im.w), H - y - H / 5);
    pw = (int)(ph * (float)im.w / im.h);
    Image pic = resizeImg(im, pw, ph);
    int px = (W - pw) / 2;
    float d = std::max(3.f, pw / 130.f), ca = cosf(PI_F / 4), sa = sinf(PI_F / 4);
    for (int yy = 0; yy < ph; yy++)
        for (int xx = 0; xx < pw; xx++) {
            float u = (xx * ca + yy * sa) / d, v = (-xx * sa + yy * ca) / d;
            float cu = floorf(u) + .5f, cv = floorf(v) + .5f;
            float wx = (cu * ca - cv * sa) * d, wy = (cu * sa + cv * ca) * d;
            float l = 1 - lumc(pic.get((int)wx, (int)wy));
            float rad = sqrtf(l) * .7f, dd = sqrtf((u - cu) * (u - cu) + (v - cv) * (v - cv));
            float cov = sat((rad - dd) * d + .5f);
            out(px + xx, y + yy) = mixc(out(px + xx, y + yy), ink, cov * .92f);
        }
    y += ph + sc * 2;
    drawText(out, px, y, "ABOVE: THE PICTURE IN QUESTION. (FILE PHOTO)", std::max(1, sc / 2), ink);
    y += sc * 6;
    int cols = 3, gap = m / 2, colW = (W - 2 * m - gap * (cols - 1)) / cols;
    int lh = std::max(3, sc * 2);
    for (int c = 0; c < cols; c++)
        for (int yy = y; yy < H - m / 2; yy += lh) {
            int len = (R.chance(.12f)) ? (int)(colW * R.r(.3f, .8f)) : colW;
            for (int xx = 0; xx < len; xx += R.i(2, 6) * sc) {
                int ww = R.i(2, 6) * sc - sc;
                fillRect(out, m + c * (colW + gap) + xx, yy, std::min(ww, len - xx), std::max(1, lh / 2), ink, .55f);
            }
        }
    im = out;
}

static void fxMousePaint(Image& im, Rng& R) {
    Image src = im; blur(src, 2, 2);
    auto pal = kmeans(src, R.i(6, 9), R);
    for (auto& c : pal) { float h, s, v; rgb2hsv(c, h, s, v); c = hsv2rgb(h, std::min(1.f, s * 1.5f + .1f), std::min(1.f, v * 1.1f)); }
    Noise N(R.i(1, 9999));
    int W = im.w, H = im.h;
    std::vector<uint8_t> lab((size_t)W * H);
    float wob = std::max(2.f, W / 200.f);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float ox = (N.v(x * .03f, y * .03f) - .5f) * wob * 2, oy = (N.v(x * .03f + 50, y * .03f) - .5f) * wob * 2;
            lab[(size_t)y * W + x] = (uint8_t)nearestIdx(pal, src.get((int)(x + ox), (int)(y + oy)));
        }
    int t = std::max(1, W / 350);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint8_t l = lab[(size_t)y * W + x];
            bool edge = false;
            for (int d = 1; d <= t && !edge; d++)
                if ((x + d < W && lab[(size_t)y * W + x + d] != l) || (y + d < H && lab[(size_t)(y + d) * W + x] != l)) edge = true;
            im(x, y) = edge ? 0xFF000000 : pal[l];
        }
    float sx = R.r(.2f, .8f) * W, sy = R.r(.2f, .8f) * H, sr = std::min(W, H) * .12f;
    uint32_t spray = hsv2rgb(R.r(0, 1), 1, 1);
    for (int k = 0; k < 1500; k++) {
        float a = R.r(0, 2 * PI_F), r = sr * sqrtf(R.f());
        int x = (int)(sx + cosf(a) * r), y = (int)(sy + sinf(a) * r);
        if (im.in(x, y)) im(x, y) = spray;
    }
}

static void fxHDR2009(Image& im, Rng& R) {
    Image b = im; blur(b, std::max(4, im.w / 40), 3);
    float amt = R.r(2.5f, 4);
    for (size_t i = 0; i < im.p.size(); i++) {
        uint32_t c = im.p[i], d = b.p[i];
        float base = .5f;
        auto f = [&](int cv, int dv) { return (int)(((dv / 255.f - .5f) * .45f + base + (cv - dv) / 255.f * amt) * 255); };
        im.p[i] = rgb(f(CR(c), CR(d)), f(CG(c), CG(d)), f(CB(c), CB(d)));
    }
    adjustImg(im, 1.9f, 1.15f, 0);
    sharpenImg(im, 1.2f);
}

static void fxTiltShift(Image& im, Rng& R) {
    Image b = im; blur(b, std::max(3, im.w / 90), 3);
    float y0 = im.h * R.r(.45f, .65f), band = im.h * .07f, fall = im.h * .3f;
    for (int y = 0; y < im.h; y++) {
        float t = smoothstep(band, band + fall, fabsf(y - y0));
        for (int x = 0; x < im.w; x++) im(x, y) = mixc(im(x, y), b(x, y), t);
    }
    adjustImg(im, 1.6f, 1.2f, .02f);
}

static void fxAnamorphic(Image& im, Rng& R) {
    Image br(im.w, im.h);
    for (size_t i = 0; i < im.p.size(); i++) { float l = lumc(im.p[i]); float k = std::max(0.f, l - .6f) * 2.5f; br.p[i] = gray(k); }
    Image st = br;
    int r = std::max(8, im.w / 8);
    for (int p = 0; p < 3; p++) blurH(st, r);
    Image st2 = br;
    for (int p = 0; p < 2; p++) blurH(st2, r / 6);
    blurV(st2, 1);
    float hue = R.chance(.75f) ? .58f : R.r(0, 1);
    for (size_t i = 0; i < im.p.size(); i++) {
        uint32_t c = mulc(im.p[i], .85f);
        float a = CR(st.p[i]) / 255.f * 3, b = CR(st2.p[i]) / 255.f * 1.5f;
        uint32_t tint = hsv2rgb(hue, .7f, 1);
        im.p[i] = rgb(CR(c) + (int)(CR(tint) * a + 255 * b * .6f), CG(c) + (int)(CG(tint) * a + 255 * b * .7f), CB(c) + (int)(CB(tint) * a + 255 * b));
    }
    for (int y = 0; y < im.h; y += 1) if ((y / 3) % 7 == 0) for (int x = 0; x < im.w; x++) im(x, y) = mulc(im(x, y), .97f);
}

static void fxUnderwater(Image& im, Rng& R) {
    Image src = im;
    float ph = R.r(0, 6);
    im = warpImg(src, im.w, im.h, [&](float x, float y, float& sx, float& sy) {
        sx = x + sinf(y * .03f + ph) * im.w * .008f; sy = y + sinf(x * .025f + ph * 1.3f) * im.h * .008f;
    });
    Noise N(R.i(1, 9999));
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            uint32_t c = im(x, y);
            float depth = (float)y / im.h;
            float r = CR(c) / 255.f * .35f, g = CG(c) / 255.f * .8f + .06f, b = CB(c) / 255.f * .75f + .18f;
            float n = N.fbm(x * .012f, y * .02f, 3), ca = powf(1 - fabsf(n * 2 - 1), 10) * (1 - depth) * .7f;
            float k = 1 - depth * .5f;
            im(x, y) = rgbf((r + ca * .6f) * k, (g + ca) * k, (b + ca) * k);
        }
    int md = std::min(im.w, im.h);
    for (int k = R.i(25, 60); k > 0; k--) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), r = md * R.r(.004f, .018f);
        fillCircle(im, x, y, r, 0xFFE0FFFF, .35f);
        fillCircle(im, x, y, r * .75f, 0xFF60B0C0, .4f);
        fillCircle(im, x - r * .35f, y - r * .35f, r * .25f, 0xFFFFFFFF, .9f);
    }
}

static void fxTrailCam(Image& im, Rng& R) {
    adjustImg(im, 0, 1.3f, .08f);
    blur(im, 1, 1);
    addNoise(im, R, 30, true);
    std::vector<float> L = lumMap(im);
    int md = std::min(im.w, im.h);
    int bx = im.w / 2, by = im.h / 2; float best = 9;
    for (int k = 0; k < 40; k++) {
        int x = R.i(im.w / 8, im.w * 7 / 8), y = R.i(im.h / 8, im.h * 3 / 4);
        if (L[(size_t)y * im.w + x] < best) { best = L[(size_t)y * im.w + x]; bx = x; by = y; }
    }
    float er = md * .008f, sep = md * .035f;
    for (int e = -1; e <= 1; e += 2) {
        fillCircle(im, bx + e * sep * .5f, (float)by, er * 4, 0xFFFFFFFF, .25f);
        fillCircle(im, bx + e * sep * .5f, (float)by, er, 0xFFFFFFFF);
    }
    vignette(im, .5f);
    int sc = std::max(1, im.w / 320), bh = 11 * sc;
    fillRect(im, 0, im.h - bh, im.w, bh, 0xFF000000);
    char buf[96];
    snprintf(buf, sizeof buf, "TRAILCAM-%02d  %dF  12-14-2026 %02d:%02d:%02d  MOTION", R.i(1, 9), R.i(18, 40), R.i(1, 4), R.i(0, 59), R.i(0, 59));
    int s2 = fitScale(buf, im.w - 8 * sc, sc);
    drawText(im, 4 * sc, im.h - bh + (bh - 7 * s2) / 2, buf, s2, 0xFFFFFFFF);
}

static void fxCCTV(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    Image s = resizeImg(im, std::max(1, W / 3), std::max(1, H / 3));
    im = resizeImg(s, W, H);
    for (auto& c : im.p) { float l = lumc(c); c = rgbf(l * .85f, l * .95f, l * .85f); }
    Image src = im;
    float cx = W * .5f, cy = H * .5f;
    im = warpImg(src, W, H, [&](float x, float y, float& sx, float& sy) {
        float dx = (x - cx) / cx, dy = (y - cy) / cy, r2 = dx * dx + dy * dy, k = .8f + .2f * r2;
        sx = cx + dx * k * cx; sy = cy + dy * k * cy;
    });
    for (int y = 0; y < H; y++) { float k = (y & 1) ? .82f : 1; int o = R.chance(.01f) ? R.i(-3, 3) : 0; for (int x = 0; x < W; x++) im(x, y) = mulc(im.get(x + o, y), k); }
    addNoise(im, R, 14, true);
    int sc = std::max(1, W / 300);
    char buf[64];
    snprintf(buf, sizeof buf, "CAM %02d", R.i(1, 16));
    drawText(im, 6 * sc, 6 * sc, buf, sc * 2, 0xFFFFFFFF);
    snprintf(buf, sizeof buf, "12-14-2026  %02d:%02d:%02d", R.i(0, 23), R.i(0, 59), R.i(0, 59));
    drawText(im, W - textWidth(buf, sc) - 6 * sc, H - 12 * sc, buf, sc, 0xFFFFFFFF);
    fillCircle(im, W - 30.f * sc, 10.f * sc, 3.f * sc, 0xFFFF2020);
    drawText(im, W - 25 * sc, 7 * sc, "REC", sc, 0xFFFFFFFF);
}

static void fxBlueprint(Image& im, Rng& R) {
    auto E = edgeMap(im, 1);
    int W = im.w, H = im.h;
    int g = std::max(10, W / 50);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint32_t c = rgb(22, 64, 140);
            if (x % g == 0 || y % g == 0) c = rgb(40, 90, 170);
            if (x % (g * 5) == 0 || y % (g * 5) == 0) c = rgb(60, 110, 190);
            c = mixc(c, rgb(235, 245, 255), smoothstep(.25f, .6f, E[(size_t)y * W + x]));
            im(x, y) = c;
        }
    int sc = std::max(1, W / 400);
    uint32_t wl = rgb(220, 235, 255);
    for (int k = 0; k < 3; k++) {
        float y = H * R.r(.1f, .9f), x0 = W * R.r(.05f, .4f), x1 = W * R.r(.6f, .95f);
        drawLine(im, x0, y, x1, y, (float)sc, wl);
        drawLine(im, x0, y - 5.f * sc, x0, y + 5.f * sc, (float)sc, wl);
        drawLine(im, x1, y - 5.f * sc, x1, y + 5.f * sc, (float)sc, wl);
        char b[24]; snprintf(b, sizeof b, "%d'%d\"", R.i(1, 40), R.i(0, 11));
        int tw = textWidth(b, sc * 2);
        fillRect(im, (int)((x0 + x1) / 2 - tw / 2 - 2 * sc), (int)y - 4 * sc - 7 * sc, tw + 4 * sc, 9 * sc, rgb(22, 64, 140));
        drawText(im, (int)((x0 + x1) / 2 - tw / 2), (int)y - 10 * sc, b, sc * 2, wl);
    }
    int bw = W / 3, bh = H / 7, bx = W - bw - 8 * sc, by = H - bh - 8 * sc;
    fillRect(im, bx, by, bw, bh, rgb(22, 64, 140));
    fillRect(im, bx, by, bw, sc, wl); fillRect(im, bx, by + bh - sc, bw, sc, wl); fillRect(im, bx, by, sc, bh, wl); fillRect(im, bx + bw - sc, by, sc, bh, wl);
    int ts = std::max(1, bh / 40);
    drawText(im, bx + 4 * ts, by + 4 * ts, "PROJECT: FUNT", ts, wl);
    drawText(im, bx + 4 * ts, by + 4 * ts + bh / 3, "SCALE: VIBES TO 1", ts, wl);
    drawText(im, bx + 4 * ts, by + 4 * ts + bh * 2 / 3, "DRAWN BY: ???", ts, wl);
}

static void fxChalkboard(Image& im, Rng& R) {
    auto E = edgeMap(im, 1);
    std::vector<float> L = lumMap(im);
    Noise N(R.i(1, 9999));
    int W = im.w, H = im.h, fr = std::max(8, W / 40);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float n = N.fbm(x * .006f, y * .006f, 4);
            uint32_t c = mulc(rgb(36, 58, 46), .8f + .5f * n);
            float e = smoothstep(.25f, .55f, E[(size_t)y * W + x]);
            float dust = N.hash(x, y);
            float hatch = (((x + y) % 7) == 0 && L[(size_t)y * W + x] > .65f) ? .5f : 0;
            float chalk = std::max(e, hatch) * (dust > .3f ? 1 : .2f);
            c = mixc(c, rgb(236, 236, 226), chalk * .9f);
            if (x < fr || y < fr || x >= W - fr || y >= H - fr) c = mulc(rgb(130, 82, 44), .8f + .4f * N.v(x * .5f, y * .02f));
            im(x, y) = c;
        }
    fillRect(im, W / 6, H - fr - fr / 2, W / 8, fr / 2, rgb(240, 240, 235));
    int sc = std::max(1, W / 350);
    drawText(im, W - fr * 2 - textWidth("DO NOT ERASE", sc * 2), fr * 2, "DO NOT ERASE", sc * 2, rgb(240, 240, 230));
}

static void fxEngraving(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, 1, 1);
    int W = im.w, H = im.h;
    float period = std::max(4.f, W / 140.f);
    bool green = R.chance(.6f);
    uint32_t paper = green ? rgb(232, 236, 214) : rgb(240, 232, 216), ink = green ? rgb(30, 70, 50) : rgb(40, 30, 60);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float d = 1 - L[(size_t)y * W + x];
            float wv = sinf(x * .03f) * period * .8f + sinf((x + y) * .011f) * period;
            float v1 = .5f + .5f * sinf((y + wv) * 2 * PI_F / period);
            float cov = sat((d * 1.1f - v1) * 4 + .5f);
            if (d > .6f) { float v2 = .5f + .5f * sinf((x * .7f + y * .7f) * 2 * PI_F / period); cov = std::max(cov, sat(((d - .6f) * 2.5f - v2) * 4 + .5f)); }
            im(x, y) = mixc(paper, ink, cov);
        }
    float cx = W * .5f, cy = H * .5f;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = (x - cx) / (W * .46f), dy = (y - cy) / (H * .44f), r = sqrtf(dx * dx + dy * dy);
            if (r > 1) im(x, y) = (((x / 3) + (y / 3)) % 4 == 0 || r < 1.03f) ? ink : paper;
        }
    int sc = std::max(2, W / 200);
    drawText(im, 10 * sc, 8 * sc, "1", sc * 3, ink, false);
    drawText(im, W - 10 * sc - textWidth("1", sc * 3), H - 8 * sc - 21 * sc, "1", sc * 3, ink, false);
    textBlock(im, W / 2, H - 13 * sc, "ONE FUNT", W / 2, sc * 2, ink);
}

static void fxJigsaw(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int nx = R.i(4, 7);
    float s = (float)W / nx;
    int ny = std::max(2, (int)(H / s + .5f));
    float sy = (float)H / ny;
    std::vector<int> hs((nx + 1) * ny), vs(nx * (ny + 1));
    for (auto& v : hs) v = R.chance(.5f) ? 1 : -1;
    for (auto& v : vs) v = R.chance(.5f) ? 1 : -1;
    std::vector<int> owner((size_t)W * H);
    auto inCirc = [](float u, float v, float cu, float cv, float r) { return (u - cu) * (u - cu) + (v - cv) * (v - cv) < r * r; };
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float u = x / s, v = y / sy;
            int i = std::min(nx - 1, (int)u), j = std::min(ny - 1, (int)v);
            int o = j * nx + i;
            if (i < nx - 1) { int sg = hs[j * (nx + 1) + i + 1]; if (inCirc(u, v, i + 1 + sg * .12f, j + .5f, .17f)) o = sg > 0 ? j * nx + i : j * nx + i + 1; }
            if (i > 0) { int sg = hs[j * (nx + 1) + i]; if (inCirc(u, v, i + sg * .12f, j + .5f, .17f)) o = sg > 0 ? j * nx + i - 1 : j * nx + i; }
            if (j < ny - 1) { int sg = vs[(j + 1) * nx + i]; if (inCirc(u, v, i + .5f, j + 1 + sg * .12f, .17f)) o = sg > 0 ? j * nx + i : (j + 1) * nx + i; }
            if (j > 0) { int sg = vs[j * nx + i]; if (inCirc(u, v, i + .5f, j + sg * .12f, .17f)) o = sg > 0 ? (j - 1) * nx + i : j * nx + i; }
            owner[(size_t)y * W + x] = o;
        }
    std::vector<bool> gone(nx * ny, false);
    for (int k = R.i(2, 4); k > 0; k--) gone[R.i(0, nx * ny - 1)] = true;
    Noise N(R.i(1, 9999));
    Image src = im;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int o = owner[(size_t)y * W + x];
            if (gone[o]) {
                uint32_t wood = mulc(rgb(150, 100, 60), .75f + .4f * N.fbm(x * .005f, y * .08f, 4));
                bool sh = (x > 3 && y > 3 && !gone[owner[(size_t)(y - 4) * W + x - 4]]);
                im(x, y) = sh ? mulc(wood, .6f) : wood;
                continue;
            }
            bool edgeR = x + 1 < W && owner[(size_t)y * W + x + 1] != o, edgeD = y + 1 < H && owner[(size_t)(y + 1) * W + x] != o;
            bool edgeL = x > 0 && owner[(size_t)y * W + x - 1] != o, edgeU = y > 0 && owner[(size_t)(y - 1) * W + x] != o;
            uint32_t c = src(x, y);
            if (edgeR || edgeD) c = mulc(c, .45f);
            else if (edgeL || edgeU) c = mixc(c, 0xFFFFFFFF, .35f);
            im(x, y) = c;
        }
}

static void fxCracked(Image& im, Rng& R) {
    int W = im.w, H = im.h, md = std::min(W, H);
    float cx = R.r(.25f, .75f) * W, cy = R.r(.25f, .75f) * H;
    int sectors = R.i(9, 16);
    std::vector<float> off(sectors * 2), br(sectors);
    for (int k = 0; k < sectors; k++) { off[k * 2] = R.r(-1, 1) * md * .006f; off[k * 2 + 1] = R.r(-1, 1) * md * .006f; br[k] = R.r(.85f, 1.15f); }
    Image src = im;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float a = atan2f(y - cy, x - cx) + PI_F;
            int k = std::min(sectors - 1, (int)(a / (2 * PI_F) * sectors));
            float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / md;
            float sc = sat(d * 3);
            im(x, y) = mulc(sampleBil(src, x + off[k * 2] * sc, y + off[k * 2 + 1] * sc), lerpf(1, br[k], sc));
        }
    float th = std::max(1.f, md / 400.f);
    for (int k = 0; k < sectors; k++) {
        float a = (k + R.r(-.2f, .2f)) * 2 * PI_F / sectors, x = cx, y = cy;
        float len = md * R.r(.4f, 1.2f), step = md * .02f;
        for (float t = 0; t < len; t += step) {
            a += R.r(-.25f, .25f);
            float nx = x + cosf(a) * step, ny = y + sinf(a) * step;
            drawLine(im, x + 1, y + 1, nx + 1, ny + 1, th * 1.5f, 0xFF000000, .5f);
            drawLine(im, x, y, nx, ny, th, 0xFFF0F4F8, .85f);
            if (R.chance(.08f)) {
                float ba = a + R.r(-1, 1), bx = nx, by = ny;
                for (int b = 0; b < 6; b++) { float ex = bx + cosf(ba) * step, ey = by + sinf(ba) * step; drawLine(im, bx, by, ex, ey, th * .7f, 0xFFE0E8F0, .7f); bx = ex; by = ey; ba += R.r(-.3f, .3f); }
            }
            x = nx; y = ny;
        }
    }
    for (int ring = 1; ring <= 3; ring++) {
        float rr = md * .04f * ring, a0 = R.r(0, 2 * PI_F);
        for (int s = 0; s < 14; s++) {
            if (R.chance(.35f)) continue;
            float a = a0 + s * 2 * PI_F / 14, b = a + 2 * PI_F / 14;
            drawLine(im, cx + cosf(a) * rr, cy + sinf(a) * rr, cx + cosf(b) * rr * R.r(.9f, 1.1f), cy + sinf(b) * rr * R.r(.9f, 1.1f), th, 0xFFF0F4F8, .7f);
        }
    }
    fillCircle(im, cx, cy, md * .02f, 0xFFF8F8FF, .6f);
    uint32_t bleed[3] = {0xFFFF00FF, 0xFF00FF40, 0xFF00E0FF};
    for (int k = R.i(1, 4); k > 0; k--) { int x = R.i(0, W - 1); fillRect(im, x, 0, std::max(1, md / 300), H, bleed[R.i(0, 2)]); }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (md * .12f);
            if (d < 1) im(x, y) = mixc(im(x, y), 0xFF000000, (1 - d) * .8f);
        }
}

static void fxSpreadsheet(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int cw = std::max(24, W / 30), ch = std::max(12, cw / 2);
    int hdrW = cw, hdrH = ch, fbar = ch + 4;
    Image src = im;
    Image out(W, H, 0xFFFFFFFF);
    uint32_t grid = rgb(212, 212, 212), hdr = rgb(236, 236, 236), dark = rgb(60, 60, 60);
    int top = fbar + hdrH;
    for (int y = top, r = 1; y < H; y += ch, r++)
        for (int x = hdrW, c = 0; x < W; x += cw, c++) {
            int sx = (int)((float)(x - hdrW) / (W - hdrW) * src.w), sy = (int)((float)(y - top) / (H - top) * src.h);
            int sw = std::max(1, cw * src.w / (W - hdrW)), sh = std::max(1, ch * src.h / (H - top));
            uint32_t a = avgRect(src, sx, sy, sw, sh);
            fillRect(out, x, y, cw, ch, a);
            char b[8]; snprintf(b, sizeof b, "%d", (int)(lumc(a) * 255));
            int ts = 1;
            if (textWidth(b, ts) < cw - 3) drawText(out, x + cw - textWidth(b, ts) - 2, y + (ch - 7) / 2, b, ts, lumc(a) > .5f ? 0xFF000000 : 0xFFFFFFFF);
        }
    for (int x = hdrW; x < W; x += cw) fillRect(out, x, fbar, 1, H - fbar, grid);
    for (int y = top; y < H; y += ch) fillRect(out, 0, y, W, 1, grid);
    fillRect(out, 0, fbar, W, hdrH, hdr);
    fillRect(out, 0, fbar, hdrW, H - fbar, hdr);
    for (int x = hdrW, c = 0; x < W; x += cw, c++) {
        char b[4] = {0};
        if (c < 26) b[0] = (char)('A' + c); else { b[0] = (char)('A' + c / 26 - 1); b[1] = (char)('A' + c % 26); }
        drawText(out, x + (cw - textWidth(b, 1)) / 2, fbar + (hdrH - 7) / 2, b, 1, dark);
        fillRect(out, x, fbar, 1, hdrH, grid);
    }
    for (int y = top, r = 1; y < H; y += ch, r++) { char b[8]; snprintf(b, sizeof b, "%d", r); drawText(out, (hdrW - textWidth(b, 1)) / 2, y + (ch - 7) / 2, b, 1, dark); fillRect(out, 0, y, hdrW, 1, grid); }
    fillRect(out, 0, 0, W, fbar, rgb(248, 248, 248));
    static const char* fx[] = {"FX  =AVERAGE(VIBES)", "FX  =SUM(REGRETS)", "FX  =IF(PICTURE, \"NO\", \"ALSO NO\")", "FX  =VLOOKUP(MEANING, LIFE, 42)", "FX  #REF!"};
    drawText(out, 6, (fbar - 7) / 2, PICK(R, fx), 1, dark);
    fillRect(out, 0, fbar - 1, W, 1, grid);
    int sxc = R.i(2, 6), syc = R.i(2, 6);
    int bx = hdrW + sxc * cw, by = top + syc * ch;
    fillRect(out, bx, by, cw, 2, rgb(30, 120, 60)); fillRect(out, bx, by + ch - 1, cw, 2, rgb(30, 120, 60));
    fillRect(out, bx, by, 2, ch, rgb(30, 120, 60)); fillRect(out, bx + cw - 1, by, 2, ch + 1, rgb(30, 120, 60));
    im = out;
}

static void fxRidgelines(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, std::max(1, im.w / 300), 1);
    int W = im.w, H = im.h;
    int n = R.i(45, 75);
    float sp = (float)H / (n + 6), amp = sp * R.r(3, 6);
    bool colour = R.chance(.35f);
    Image src = im;
    im = Image(W, H, 0xFF000000);
    Noise N(R.i(1, 9999));
    float th = std::max(1.f, W / 600.f);
    for (int k = 0; k < n; k++) {
        float y0 = sp * (k + 5);
        float px = 0, py = y0;
        for (int x = 0; x < W; x++) {
            int sy = clampi((int)y0, 0, H - 1);
            float v = L[(size_t)sy * W + x];
            float edge = smoothstep(0, .15f, (float)x / W) * smoothstep(0, .15f, 1 - (float)x / W);
            float y = y0 - (v * amp + (N.v(x * .05f, k * 3.f) - .5f) * sp * .6f) * (.3f + .7f * edge);
            for (int yy = std::max(0, (int)y); yy < std::min(H, (int)(y0 + sp * 6)); yy++) im(x, yy) = 0xFF000000;
            uint32_t c = colour ? src(x, sy) : 0xFFF0F0F0;
            if (x > 0) drawLine(im, px, py, (float)x, y, th, c);
            px = (float)x; py = y;
        }
    }
}

static void fxFilmReel(Image& im, Rng& R) {
    int m = std::max(16, im.w / 10);
    int W = im.w + 2 * m, H = im.h;
    Image out(W, H, rgb(18, 14, 12));
    Noise N(R.i(1, 9999));
    float flick = R.r(.85f, 1.1f);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < im.w; x++) {
            float l = lumc(im(x, y));
            uint32_t c = mixc(im(x, y), rgbf(l * 1.05f, l * .9f, l * .7f), .7f);
            out(m + x, y) = mulc(c, flick * (1 - .25f * smoothstep(.5f, 1.f, fabsf(x / (float)im.w - .5f) * 2)));
        }
    float hw = m * .45f, hh = m * .3f, hsp = m * .75f;
    for (float y = hsp * .3f; y < H; y += hsp)
        for (int side = 0; side < 2; side++) {
            int x0 = side ? W - m + (int)((m - hw) / 2) : (int)((m - hw) / 2);
            fillRect(out, x0, (int)y, (int)hw, (int)hh, rgb(230, 225, 210));
        }
    int sc = std::max(1, m / 18);
    for (int y = (int)(H * .2f), k = R.i(10, 40); y < H; y += H / 2, k++) {
        char b[16]; snprintf(b, sizeof b, "%d >%dA", k, k + 1);
        drawText(out, W - m + 2, y, b, sc, rgb(230, 140, 40));
    }
    for (int k = R.i(3, 8); k > 0; k--) {
        int x = m + R.i(0, im.w - 1); float a = R.r(.2f, .6f);
        for (int y = 0; y < H; y++) if (N.v(x * .1f, y * .01f) > .3f) out(x, y) = mixc(out(x, y), 0xFFFFFFFF, a);
    }
    for (int k = (int)(im.w * im.h / 9000); k > 0; k--) fillCircle(out, R.r((float)m, (float)(W - m)), R.r(0, (float)H), R.r(.5f, 2.5f), R.chance(.5f) ? 0xFF000000 : 0xFFFFFFFF, .7f);
    if (R.chance(.6f)) {
        float bx = R.r(.3f, .8f) * W, by = R.r(.2f, .8f) * H, br = std::min(W, H) * R.r(.12f, .25f);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                float d = sqrtf((x - bx) * (x - bx) + (y - by) * (y - by)) / br + (N.fbm(x * .02f, y * .02f, 4) - .5f) * .8f;
                if (d < .7f) out(x, y) = rgb(255, 250, 235);
                else if (d < .85f) out(x, y) = mixc(rgb(255, 160, 40), rgb(255, 250, 200), (.85f - d) / .15f);
                else if (d < 1.05f) out(x, y) = mixc(out(x, y), rgb(90, 30, 5), (1.05f - d) / .2f);
            }
    }
    im = out;
}

static void fxSprinkles(Image& im, Rng& R) {
    static const uint32_t sp[] = {0xFFFF6FA8, 0xFF5FB8FF, 0xFFFFE04A, 0xFF6FE07A, 0xFFFFFFFF, 0xFFFF8C3A, 0xFF6A3A22, 0xFFA05FE0, 0xFFE83030, 0xFF202020};
    std::vector<uint32_t> pal(sp, sp + 10);
    Image src = im;
    for (auto& c : im.p) c = mixc(c, rgb(250, 235, 240), .55f);
    float s = std::max(6.f, std::min(im.w, im.h) / 40.f);
    int n = (int)(im.w * im.h / (s * s * .3f));
    for (int k = 0; k < n; k++) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), a = R.r(0, PI_F);
        uint32_t c = pal[nearestIdx(pal, src.get((int)x, (int)y))];
        float dx = cosf(a) * s * .5f, dy = sinf(a) * s * .5f, th = s * .32f;
        drawLine(im, x - dx + 1.5f, y - dy + 1.5f, x + dx + 1.5f, y + dy + 1.5f, th, 0xFF000000, .25f);
        drawLine(im, x - dx, y - dy, x + dx, y + dy, th, c);
        drawLine(im, x - dx - th * .15f, y - dy - th * .2f, x + dx - th * .15f, y + dy - th * .2f, th * .3f, 0xFFFFFFFF, .45f);
    }
}

static void fxFuseBeads(Image& im, Rng& R) {
    static const uint32_t beads[] = {0xFFFFFFFF, 0xFF111111, 0xFFD81E28, 0xFF1F5FC4, 0xFFFFD21F, 0xFF2BA84A, 0xFFF47A20, 0xFF7A4A28, 0xFF9A9A9A, 0xFFFF8FB8,
                                     0xFF7E3FB0, 0xFF6FC8F0, 0xFFA8D84A, 0xFFF0D8A8, 0xFF5A1A1A, 0xFF1A3A6A, 0xFFE8B0D8, 0xFF40C0A0};
    std::vector<uint32_t> pal(beads, beads + 18);
    Image src = im;
    int p = std::max(8, im.w / 48);
    im = Image(im.w, im.h, rgb(222, 226, 230));
    for (int cy = 0; cy * p < im.h; cy++)
        for (int cx = 0; cx * p < im.w; cx++) {
            float x = cx * p + p * .5f, y = cy * p + p * .5f;
            uint32_t c = pal[nearestIdx(pal, avgRect(src, cx * p, cy * p, p, p))];
            fillCircle(im, x + p * .06f, y + p * .08f, p * .47f, 0xFF000000, .2f);
            fillCircle(im, x, y, p * .47f, mulc(c, .8f));
            fillCircle(im, x - p * .04f, y - p * .04f, p * .4f, c);
            fillCircle(im, x, y, p * .2f, rgb(200, 204, 210));
            fillCircle(im, x - p * .2f, y - p * .22f, p * .08f, 0xFFFFFFFF, .6f);
        }
    (void)R;
}

static void fxHaunted(Image& im, Rng& R) {
    Image src = im;
    for (auto& c : im.p) { float l = lumc(c); c = mixc(c, rgbf(l * .85f, l * .95f, l * 1.05f), .75f); }
    float dx = R.r(-.04f, .04f) * im.w, dy = R.r(-.03f, .03f) * im.h;
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            uint32_t g = src.get((int)((x - im.w * .5f) / 1.05f + im.w * .5f + dx), (int)((y - im.h * .5f) / 1.05f + im.h * .5f + dy));
            float l = lumc(g);
            im(x, y) = rgb(CR(im(x, y)) + (int)(l * 55), CG(im(x, y)) + (int)(l * 60), CB(im(x, y)) + (int)(l * 70));
        }
    Image ghost(im.w, im.h, 0xFF000000);
    int md = std::min(im.w, im.h);
    float gx = R.r(.2f, .8f) * im.w, gy = R.r(.25f, .6f) * im.h, gr = md * R.r(.12f, .2f);
    fillCircle(ghost, gx, gy, gr, 0xFFFFFFFF);
    fillRect(ghost, (int)(gx - gr), (int)gy, (int)(gr * 2), (int)(gr * 1.4f), 0xFFFFFFFF);
    for (int k = 0; k < 4; k++) fillCircle(ghost, gx - gr + gr * .5f * k + gr * .25f, gy + gr * 1.4f, gr * .25f, 0xFFFFFFFF);
    fillEllipse(ghost, gx - gr * .35f, gy - gr * .1f, gr * .14f, gr * .24f, 0, 0xFF000000);
    fillEllipse(ghost, gx + gr * .35f, gy - gr * .1f, gr * .14f, gr * .24f, 0, 0xFF000000);
    fillEllipse(ghost, gx, gy + gr * .45f, gr * .16f, gr * .26f, 0, 0xFF000000);
    blur(ghost, std::max(2, md / 120), 2);
    for (size_t i = 0; i < im.p.size(); i++) { float a = CR(ghost.p[i]) / 255.f * .32f; im.p[i] = mixc(im.p[i], rgb(220, 240, 255), a); }
    addNoise(im, R, 16, true);
    vignette(im, .75f, .3f);
}

static void fxGreenScreen(Image& im, Rng& R) {
    float hist[12] = {0};
    for (auto c : im.p) { float h, s, v; rgb2hsv(c, h, s, v); if (s > .25f && v > .2f) hist[std::min(11, (int)(h * 12))] += s; }
    int b = 0; for (int i = 1; i < 12; i++) if (hist[i] > hist[b]) b = i;
    float target = (b + .5f) / 12;
    bool space = R.chance(.5f);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < im.h; y++)
        for (int x = 0; x < im.w; x++) {
            float h, s, v; rgb2hsv(im(x, y), h, s, v);
            float dh = fabsf(h - target); dh = std::min(dh, 1 - dh);
            float key = (1 - smoothstep(.05f, .1f, dh)) * smoothstep(.15f, .3f, s);
            if (key <= 0) { if (!space) im(x, y) = mixc(im(x, y), rgb(60, 200, 60), .08f); continue; }
            uint32_t bg;
            if (space) {
                float n = N.fbm(x * .006f, y * .006f, 4);
                bg = mixc(rgb(4, 2, 14), hsv2rgb(.75f + n * .2f, .8f, .5f), smoothstep(.45f, .8f, n));
                if (N.hash(x, y) > .997f) bg = 0xFFFFFFFF;
            } else bg = rgb(0, 255, 0);
            im(x, y) = mixc(im(x, y), bg, key);
        }
}

static void fxWind(Image& im, Rng& R) {
    bool left = R.chance(.5f);
    float decay = R.r(.96f, .985f);
    for (int y = 0; y < im.h; y++) {
        float pr = 0, pg = 0, pb = 0, pl = 0;
        for (int i = 0; i < im.w; i++) {
            int x = left ? im.w - 1 - i : i;
            uint32_t c = im(x, y);
            float l = lumc(c);
            pl *= decay; pr *= decay; pg *= decay; pb *= decay;
            if (l > pl) { pl = l; pr = (float)CR(c); pg = (float)CG(c); pb = (float)CB(c); }
            else im(x, y) = mixc(c, rgb((int)pr, (int)pg, (int)pb), sat((pl - l) * 2.5f));
        }
    }
    int md = std::min(im.w, im.h);
    for (int k = R.i(20, 50); k > 0; k--) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), len = md * R.r(.02f, .08f);
        drawLine(im, x, y, x + (left ? -len : len), y + R.r(-2, 2), std::max(1.f, md / 500.f), 0xFFFFFFFF, .4f);
    }
}

static void fxDialup(Image& im, Rng& R) {
    float f = R.r(.3f, .7f);
    int y0 = (int)(im.h * f), y1 = std::min(im.h, y0 + im.h / 6);
    int m = std::max(8, im.w / 25);
    pixelateRect(im, 0, y0, im.w, y1, m);
    for (int y = y1; y < im.h; y++) for (int x = 0; x < im.w; x++) im(x, y) = rgb(192, 192, 192);
    int sc = std::max(1, im.w / 300);
    int bw = im.w / 2, bh = 12 * sc, bx = (im.w - bw) / 2, by = y1 + (im.h - y1) / 2 - bh;
    if (by < y1 + 4) by = y1 + 4;
    fillRect(im, bx, by, bw, bh, rgb(255, 255, 255));
    fillRect(im, bx + 2, by + 2, (int)((bw - 4) * f), bh - 4, rgb(0, 0, 160));
    char b[96]; snprintf(b, sizeof b, "DOWNLOADING... %d%%  14.4 KBPS  ABOUT %d HOURS LEFT", (int)(f * 100), R.i(2, 9));
    textBlock(im, im.w / 2, by + bh + 4 * sc, b, im.w - 8 * sc, sc, 0xFF000000);
}

static void fxNegative(Image& im, Rng& R) {
    for (auto& c : im.p) {
        float r = 1 - CR(c) / 255.f, g = 1 - CG(c) / 255.f, b = 1 - CB(c) / 255.f;
        c = rgbf(.25f + r * .72f, .12f + g * .5f, .05f + b * .32f);
    }
    int bh = std::max(10, im.h / 16), sc = std::max(1, bh / 12);
    fillRect(im, 0, 0, im.w, bh, rgb(20, 10, 6));
    fillRect(im, 0, im.h - bh, im.w, bh, rgb(20, 10, 6));
    for (int x = bh / 2; x < im.w; x += bh * 2) { fillRect(im, x, bh / 4, bh, bh / 2, rgb(60, 30, 14)); fillRect(im, x, im.h - bh + bh / 4, bh, bh / 2, rgb(60, 30, 14)); }
    char b[48]; snprintf(b, sizeof b, "SAFETY FILM 400   %d  >%dA", R.i(2, 30), R.i(2, 30));
    drawText(im, bh, (bh - 7 * sc) / 2, b, sc, rgb(240, 140, 40));
}

static void fxSolarize(Image& im, Rng& R) {
    float th = R.r(.4f, .65f);
    bool silver = R.chance(.5f);
    for (auto& c : im.p) {
        auto f = [&](int v) { float t = v / 255.f; t = t < th ? t / th : (1 - t) / (1 - th); return t; };
        float r = f(CR(c)), g = f(CG(c)), b = f(CB(c));
        if (silver) { float l = (r + g + b) / 3; c = rgbf(l * .95f, l * .97f, l * 1.05f); }
        else c = rgbf(r, g, b);
    }
    sharpenImg(im, .8f);
}

static void fxStretchRow(Image& im, Rng& R) {
    int mode = R.i(0, 3);
    if (mode < 2) {
        int y0 = (int)(im.h * R.r(.3f, .7f));
        for (int y = 0; y < im.h; y++) {
            bool past = mode == 0 ? y > y0 : y < y0;
            if (past) memcpy(&im.p[(size_t)y * im.w], &im.p[(size_t)y0 * im.w], im.w * 4);
        }
    } else {
        int x0 = (int)(im.w * R.r(.3f, .7f));
        for (int y = 0; y < im.h; y++) { uint32_t c = im(x0, y); for (int x = 0; x < im.w; x++) { bool past = mode == 2 ? x > x0 : x < x0; if (past) im(x, y) = c; } }
    }
}

static void fxWordSalad(Image& im, Rng& R) {
    static const char* words[] = {"HELLO", "SOUP", "WHY", "YES", "NO", "GOOSE", "FUNT", "HMM", "OK", "LOUD", "SPOON", "BEEP", "HAT", "WOW", "PLEASE", "HELP", "TOAST", "SIR"};
    Image src = im;
    im = Image(im.w, im.h, 0xFF0C0A10);
    int sc = std::max(1, im.w / 300);
    for (int y = 0; y < im.h; y += 9 * sc) {
        int x = -R.i(0, 30) * sc;
        while (x < im.w) {
            const char* w = PICK(R, words);
            int tw = textWidth(w, sc);
            uint32_t c = src.get(x + tw / 2, y + 4 * sc);
            float h, s, v; rgb2hsv(c, h, s, v);
            drawText(im, x, y, w, sc, hsv2rgb(h, s, std::min(1.f, v * 1.2f + .08f)));
            x += tw + 6 * sc;
        }
    }
}

static void fxMoss(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    blurF(L, im.w, im.h, 2, 1);
    Noise N(R.i(1, 9999));
    int md = std::min(im.w, im.h);
    for (int k = (int)(im.w * im.h / 10); k > 0; k--) {
        int x = R.i(0, im.w - 1), y = R.i(0, im.h - 1);
        float l = L[(size_t)y * im.w + x];
        float grow = (1 - l) * .9f + (N.fbm(x * .008f, y * .008f, 3) - .5f) * 2.5f - .2f;
        if (R.f() > grow) continue;
        float g = R.r(.3f, .8f);
        uint32_t c = rgbf(g * .35f, g * .75f, g * .2f);
        float a = R.r(0, 2 * PI_F), len = md * R.r(.003f, .01f);
        drawLine(im, (float)x, (float)y, x + cosf(a) * len, y + sinf(a) * len, std::max(1.f, md / 600.f), c, .85f);
    }
    for (int k = R.i(5, 15); k > 0; k--) {
        float x = R.r(0, (float)im.w), y = R.r(0, (float)im.h), r = md * R.r(.006f, .015f);
        if (L[(size_t)(int)y * im.w + (int)x] > .6f) continue;
        drawLine(im, x, y, x, y - r * 2, std::max(1.f, r * .25f), rgb(230, 220, 200));
        fillEllipse(im, x, y - r * 2, r * 1.2f, r * .6f, 0, rgb(200, 60, 40));
        fillCircle(im, x - r * .4f, y - r * 2.2f, r * .18f, 0xFFFFFFFF);
    }
}
