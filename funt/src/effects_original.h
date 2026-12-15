#pragma once
/* FUNT originals: effects that aren't imitations of anything. Each one is a
   little made-up rule about how pixels behave, then let run. */

static int hueBin(uint32_t c, int bins) {
    float h, s, v; rgb2hsv(c, h, s, v);
    if (v < .18f) return bins;
    if (s < .18f) return v > .7f ? bins + 2 : bins + 1;
    return std::min(bins - 1, (int)(h * bins));
}

/* districts drawn by a committee with a grudge, each one painted in its winning colour */
static void fxGerrymander(Image& im, Rng& R) {
    int W = im.w, H = im.h, n = R.i(10, 22);
    std::vector<float> sx(n), sy(n);
    for (int k = 0; k < n; k++) { sx[k] = R.r(0, (float)W); sy[k] = R.r(0, (float)H); }
    Noise N1(R.i(1, 9999)), N2(R.i(1, 9999));
    float warp = std::max(W, H) * R.r(.25f, .45f), fq = 3.f / std::max(W, H);
    std::vector<uint8_t> lab((size_t)W * H);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float wx = x + (N1.fbm(x * fq, y * fq, 4) - .5f) * warp, wy = y + (N2.fbm(x * fq, y * fq, 4) - .5f) * warp;
            int b = 0; float bd = 1e30f;
            for (int k = 0; k < n; k++) { float d = (wx - sx[k]) * (wx - sx[k]) + (wy - sy[k]) * (wy - sy[k]); if (d < bd) { bd = d; b = k; } }
            lab[(size_t)y * W + x] = (uint8_t)b;
        }
    const int B = 15;
    std::vector<int> votes(n * B, 0);
    std::vector<long long> sr(n * B), sg(n * B), sb(n * B);
    std::vector<long long> cxs(n), cys(n), cnt(n);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            size_t i = (size_t)y * W + x; int d = lab[i], b = hueBin(im.p[i], 12);
            votes[d * B + b]++; sr[d * B + b] += CR(im.p[i]); sg[d * B + b] += CG(im.p[i]); sb[d * B + b] += CB(im.p[i]);
            cxs[d] += x; cys[d] += y; cnt[d]++;
        }
    std::vector<uint32_t> win(n);
    std::vector<int> winBin(n);
    for (int d = 0; d < n; d++) {
        int b = 0; for (int k = 1; k < B; k++) if (votes[d * B + k] > votes[d * B + b]) b = k;
        int v = std::max(1, votes[d * B + b]);
        win[d] = rgb((int)(sr[d * B + b] / v), (int)(sg[d * B + b] / v), (int)(sb[d * B + b] / v));
        winBin[d] = b;
    }
    Image src = im;
    int dot = std::max(4, W / 110);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            size_t i = (size_t)y * W + x; int d = lab[i];
            bool edge = (x + 1 < W && lab[i + 1] != d) || (y + 1 < H && lab[i + W] != d) || (x > 0 && lab[i - 1] != d) || (y > 0 && lab[i - W] != d);
            uint32_t c = win[d];
            if (x % dot == dot / 2 && y % dot == dot / 2 && hueBin(src.p[i], 12) != winBin[d]) c = src.p[i];
            im.p[i] = edge ? 0xFF101010 : c;
        }
    int sc = std::max(1, W / 400);
    for (int d = 0; d < n; d++) {
        if (!cnt[d]) continue;
        int cx = (int)(cxs[d] / cnt[d]), cy = (int)(cys[d] / cnt[d]);
        char b[16]; snprintf(b, sizeof b, "D%d", d + 1);
        int tw = textWidth(b, sc * 2);
        fillRect(im, cx - tw / 2 - 2 * sc, cy - 2 * sc, tw + 4 * sc, 11 * sc, 0xFFFFFFFF, .8f);
        drawText(im, cx - tw / 2, cy, b, sc * 2, 0xFF101010);
    }
}

/* every pixel walks back toward the part of the picture where its colour lives */
static void fxPixelsGoHome(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    const int B = 15;
    std::vector<double> cx(B), cy(B), n(B);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int b = hueBin(im(x, y), 12); cx[b] += x; cy[b] += y; n[b]++; }
    for (int b = 0; b < B; b++) if (n[b]) { cx[b] /= n[b]; cy[b] /= n[b]; }
    float t = R.r(.45f, .8f);
    Image out = im; blur(out, std::max(2, W / 100), 2);
    for (auto& c : out.p) { float l = lumc(c); c = mixc(c, gray(l * .5f), .7f); }
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            uint32_t c = im(x, y); int b = hueBin(c, 12);
            float tt = t * R.r(.8f, 1.1f);
            int tx = (int)(x + (cx[b] - x) * tt + R.r(-2, 2)), ty = (int)(y + (cy[b] - y) * tt + R.r(-2, 2));
            if (out.in(tx, ty)) out(tx, ty) = c;
            if (out.in(tx + 1, ty)) out(tx + 1, ty) = c;
        }
    im = out;
}

/* pixels pass their colour to the neighbours, and the story changes a bit every time it's told */
static void fxGossip(Image& im, Rng& R) {
    int W = im.w, H = im.h, passes = R.i(18, 30);
    float drift = R.r(.006f, .015f) * (R.chance(.5f) ? 1 : -1);
    Image b = im;
    for (int p = 0; p < passes; p++) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                if (!R.chance(.55f)) { b(x, y) = im(x, y); continue; }
                uint32_t c = im.get(x + R.i(-2, 2), y + R.i(-2, 2));
                if (dist2c(c, im(x, y)) > 9 * 2000) { b(x, y) = im(x, y); continue; }
                float h, s, v; rgb2hsv(c, h, s, v);
                b(x, y) = hsv2rgb(h + drift, std::min(1.f, s * 1.01f), v);
            }
        std::swap(im.p, b.p);
    }
}

/* the pixels that don't match their surroundings leave and form a support group */
static void fxLonelyPixels(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    Image avg = im; blur(avg, 2, 1);
    std::vector<std::pair<int, int>> sc;
    sc.reserve(im.p.size());
    for (size_t i = 0; i < im.p.size(); i++) sc.push_back({dist2c(im.p[i], avg.p[i]), (int)i});
    int k = std::min((int)(im.p.size() / 150), 4000);
    std::partial_sort(sc.begin(), sc.begin() + k, sc.end(), [](const std::pair<int, int>& a, const std::pair<int, int>& b) { return a.first > b.first; });
    std::vector<uint32_t> lonely;
    for (int i = 0; i < k; i++) { int p = sc[i].second; lonely.push_back(im.p[p]); im.p[p] = mixc(avg.p[p], 0xFF808080, .5f); }
    std::sort(lonely.begin(), lonely.end(), [](uint32_t a, uint32_t b) { float ha, sa, va, hb, sb, vb; rgb2hsv(a, ha, sa, va); rgb2hsv(b, hb, sb, vb); return ha < hb; });
    int md = std::min(W, H);
    float gx = R.chance(.5f) ? W * .8f : W * .2f, gy = H * R.r(.6f, .8f);
    float sp = std::max(3.f, md / 170.f);
    float rr = sp * sqrtf((float)k) * .55f;
    fillCircle(im, gx + sp * 2, gy + sp * 2, rr + sp * 4, 0xFF000000, .35f);
    fillCircle(im, gx, gy, rr + sp * 4, rgb(240, 232, 214));
    for (int i = 0; i < k; i++) {
        float a = i * 2.39996f, r = sp * .55f * sqrtf((float)i);
        fillRect(im, (int)(gx + cosf(a) * r), (int)(gy + sinf(a) * r), (int)sp, (int)sp, lonely[i]);
    }
    int ts = std::max(1, md / 220);
    textBlock(im, (int)gx, (int)(gy - rr - sp * 4 - 12 * ts), "SUPPORT GROUP", (int)(rr * 3), ts * 2, 0xFFFFF0C8, true);
}

/* average pixels become perfectly average. weird ones get weirder about it */
static void fxMediocrity(Image& im, Rng& R) {
    double mr = 0, mg = 0, mb = 0;
    for (auto c : im.p) { mr += CR(c); mg += CG(c); mb += CB(c); }
    float n = (float)im.p.size();
    float r0 = (float)(mr / n), g0 = (float)(mg / n), b0 = (float)(mb / n);
    float thr = R.r(60, 110);
    for (auto& c : im.p) {
        float dr = CR(c) - r0, dg = CG(c) - g0, db = CB(c) - b0, d = sqrtf(dr * dr + dg * dg + db * db);
        float k = d < thr ? .08f + .3f * (d / thr) * (d / thr) : 1.5f + (d - thr) / 120.f;
        c = rgb((int)(r0 + dr * k), (int)(g0 + dg * k), (int)(b0 + db * k));
    }
}

/* the brightest pixels hand their brightness to the darkest ones, colours stay put */
static void fxRedistribute(Image& im, Rng& R) {
    int n = (int)im.p.size();
    std::vector<std::pair<float, int>> L(n);
    for (int i = 0; i < n; i++) { float h, s, v; rgb2hsv(im.p[i], h, s, v); L[i] = {v, i}; }
    std::sort(L.begin(), L.end());
    float share = R.r(.12f, .3f);
    int cut = (int)(n * share);
    std::vector<uint32_t> out = im.p;
    for (int r = 0; r < n; r++) {
        int idx = L[r].second;
        float nv;
        if (r < cut || r >= n - cut) nv = L[n - 1 - r].first;
        else nv = L[r].first;
        float h, s, v; rgb2hsv(im.p[idx], h, s, v);
        out[idx] = hsv2rgb(h, s, nv);
    }
    im.p = out;
}

/* the picture is shy and is hiding just off the edge */
static void fxShy(Image& im, Rng& R) {
    static const char* lines[] = {"UM. HI.", "IS IT OVER?", "PLEASE DON'T ZOOM IN", "I'M NOT READY", "...", "OH NO, PEOPLE"};
    int W = im.w, H = im.h;
    Image bg(W, H);
    uint32_t a = avgRect(im, 0, 0, W, H);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) bg(x, y) = mulc(mixc(a, rgb(230, 225, 215), .7f), .85f + .15f * N.fbm(x * .01f, y * .01f, 3));
    float s = R.r(.75f, .9f);
    int sw = (int)(W * s), sh = (int)(H * s);
    Image pic = resizeImg(im, sw, sh);
    bool fromLeft = R.chance(.5f);
    float vis = R.r(.18f, .32f);
    int px = fromLeft ? (int)(sw * vis) - sw : W - (int)(sw * vis), py = (H - sh) / 2 + (int)(R.r(-.1f, .1f) * H);
    float ang = (fromLeft ? 1 : -1) * R.r(.03f, .08f);
    float cx = px + sw * .5f, cy = py + sh * .5f, ca = cosf(ang), sa = sinf(ang);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float dx = x - cx, dy = y - cy;
            float u = dx * ca + dy * sa + sw * .5f, v = -dx * sa + dy * ca + sh * .5f;
            float u2 = u - W / 90.f, v2 = v - W / 90.f;
            if (u2 >= 0 && v2 >= 0 && u2 < sw && v2 < sh && !(u >= 0 && v >= 0 && u < sw && v < sh)) bg(x, y) = mulc(bg(x, y), .7f);
            if (u >= 0 && v >= 0 && u < sw - 1 && v < sh - 1) bg(x, y) = sampleBil(pic, u, v);
        }
    const char* t = PICK(R, lines);
    int sc = std::max(2, W / 200);
    int tw = textWidth(t, sc);
    int bx = fromLeft ? (int)(sw * vis) + W / 20 : W - (int)(sw * vis) - W / 20 - tw - 8 * sc, by = (int)(H * .3f);
    fillRect(bg, bx - 4 * sc, by - 4 * sc, tw + 8 * sc, 15 * sc, 0xFFFFFFFF);
    fillTri(bg, (float)(fromLeft ? bx : bx + tw), (float)(by + 11 * sc), (float)(fromLeft ? bx + 6 * sc : bx + tw - 6 * sc), (float)(by + 11 * sc), (float)(fromLeft ? bx - 8 * sc : bx + tw + 8 * sc), (float)(by + 18 * sc), 0xFFFFFFFF);
    drawText(bg, bx, by, t, sc, 0xFF202020);
    im = bg;
}

/* the boring parts of the picture have been forgotten and badly remembered */
static void fxAmnesia(Image& im, Rng& R) {
    std::vector<float> L = lumMap(im);
    int b = std::max(16, std::min(im.w, im.h) / 7);
    std::vector<std::pair<float, std::pair<int, int>>> blocks;
    for (int y = 0; y + b <= im.h; y += b) for (int x = 0; x + b <= im.w; x += b) blocks.push_back({regionVar(L, im.w, x, y, b, b), {x, y}});
    std::sort(blocks.begin(), blocks.end(), [](const std::pair<float, std::pair<int, int>>& a, const std::pair<float, std::pair<int, int>>& c) { return a.first < c.first; });
    Image src = im;
    int forget = (int)(blocks.size() * R.r(.35f, .6f));
    int sc = std::max(2, b / 12);
    for (int k = 0; k < forget; k++) {
        if (!R.chance(.8f)) continue;
        int x0 = blocks[k].second.first, y0 = blocks[k].second.second;
        auto& o = blocks[R.i(0, (int)blocks.size() - 1)].second;
        int pad = b / 4;
        for (int y = -pad; y < b + pad; y++)
            for (int x = -pad; x < b + pad; x++) {
                int X = x0 + x, Y = y0 + y;
                if (!im.in(X, Y)) continue;
                float ex = std::min(std::min(x + pad, b + pad - x), std::min(y + pad, b + pad - y)) / (float)pad;
                float a = sat(ex) * .9f;
                uint32_t c = mixc(src.get(o.first + x, o.second + y), rgb(210, 205, 200), .35f);
                im(X, Y) = mixc(im(X, Y), c, a);
            }
        drawTextCentered(im, x0 + b / 2, y0 + b / 2 - 7 * sc / 2, "?", sc, 0xFFFFFFFF);
    }
}

/* bright pixels boil off the top of the picture */
static void fxEvaporate(Image& im, Rng& R) {
    Image src = im;
    int md = std::min(im.w, im.h);
    int n = (int)(im.w * im.h / 30);
    float wind = R.r(-.4f, .4f);
    for (int k = 0; k < n; k++) {
        int x = R.i(0, im.w - 1), y = R.i(0, im.h - 1);
        uint32_t c = src(x, y);
        float l = lumc(c);
        if (R.f() > l * l) continue;
        float len = l * md * R.r(.05f, .25f), fx = (float)x, fy = (float)y, ph = R.r(0, 6);
        for (float t = 0; t < len; t += 1.5f) {
            fx += wind * .7f + sinf(t * .15f + ph) * .6f; fy -= 1.5f;
            blendPx(im, (int)fx, (int)fy, c, .5f * (1 - t / len));
        }
        im(x, y) = mulc(im(x, y), .85f);
    }
}

/* pixels only listen to pixels that already agree with them */
static void fxEchoChamber(Image& im, Rng& R) {
    int W = im.w, H = im.h, iters = R.i(5, 9);
    float rs = R.r(800, 2500);
    Image b = im;
    for (int it = 0; it < iters; it++) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                uint32_t c = im(x, y);
                float sr = 0, sg = 0, sb = 0, sw = 0;
                for (int dy = -2; dy <= 2; dy++)
                    for (int dx = -2; dx <= 2; dx++) {
                        uint32_t d = im.get(x + dx, y + dy);
                        float w = expf(-dist2c(c, d) / rs);
                        sr += CR(d) * w; sg += CG(d) * w; sb += CB(d) * w; sw += w;
                    }
                b(x, y) = rgb((int)(sr / sw), (int)(sg / sw), (int)(sb / sw));
            }
        std::swap(im.p, b.p);
    }
    adjustImg(im, 1.4f, 1.15f, 0);
    for (int y = 0; y < H - 1; y++)
        for (int x = 0; x < W - 1; x++) if (dist2c(im(x, y), im(x + 1, y)) + dist2c(im(x, y), im(x, y + 1)) > 9 * 900) im(x, y) = mulc(im(x, y), .6f);
}

/* the picture drains through the middle into a pile at the bottom */
static void fxHourglass(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int topH = H / 2;
    float s = std::min((float)W / im.w, (float)topH / im.h);
    int tw = std::max(1, (int)(im.w * s)), th = std::max(1, (int)(im.h * s));
    Image top = resizeImg(im, tw, th);
    Image out(W, H, rgb(26, 22, 34));
    int ox = (W - tw) / 2, oy = topH - th;
    float cx = W * .5f, depth = th * R.r(.3f, .6f), slope = R.r(1.2f, 2.f);
    std::vector<uint32_t> sand;
    for (int y = 0; y < th; y++)
        for (int x = 0; x < tw; x++) {
            float X = (float)(ox + x), Y = (float)(oy + y);
            bool hole = Y > topH - depth + fabsf(X - cx) * slope * .5f;
            if (hole) sand.push_back(top(x, y));
            else out(ox + x, oy + y) = top(x, y);
        }
    for (size_t i = sand.size(); i > 1; i--) std::swap(sand[i - 1], sand[R.next() % i]);
    float hw = W * .42f;
    float A = sand.size() * 3.f / (4.f * hw);
    if (A > (H - topH) * .8f) { A = (H - topH) * .8f; hw = sand.size() * 3.f / (4.f * A); hw = std::min(hw, W * .5f); }
    size_t k = 0;
    for (int y = H - 1; y > topH && k < sand.size(); y--) {
        float hgt = (float)(H - 1 - y);
        float half = hw * sqrtf(std::max(0.f, 1 - hgt / A));
        if (half < 1) break;
        for (int x = (int)(cx - half); x <= (int)(cx + half) && k < sand.size(); x++) if (out.in(x, y)) out(x, y) = sand[k++];
    }
    int pileTop = H - 1 - (int)A;
    for (int y = topH; y < pileTop + 4; y++) { uint32_t c = sand.empty() ? 0xFF808080 : sand[R.next() % sand.size()]; fillRect(out, (int)cx - 1, y, 3, 1, c); }
    float th2 = std::max(2.f, W / 250.f);
    uint32_t glass = rgb(190, 210, 230);
    drawLine(out, W * .04f, 0, cx - W * .02f, (float)topH, th2, glass, .7f);
    drawLine(out, W * .96f, 0, cx + W * .02f, (float)topH, th2, glass, .7f);
    drawLine(out, cx - W * .02f, (float)topH, W * .04f, (float)H, th2, glass, .7f);
    drawLine(out, cx + W * .02f, (float)topH, W * .96f, (float)H, th2, glass, .7f);
    im = out;
}

/* the year happens from left to right */
static void fxFourSeasons(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    Image src = im;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float t = (float)x / W * 4 - .5f;
            int s0 = clampi((int)floorf(t), 0, 3), s1 = clampi(s0 + 1, 0, 3);
            float f = smoothstep(.75f, 1.f, t - floorf(t));
            if (t < 0) f = 0;
            float h, s, v; rgb2hsv(src(x, y), h, s, v);
            uint32_t cs[4];
            cs[0] = hsv2rgb(h < .45f && h > .12f ? h + .03f : h, s * .75f, std::min(1.f, v * .9f + .12f));
            cs[1] = hsv2rgb(h - .01f, std::min(1.f, s * 1.4f), std::min(1.f, v * 1.05f));
            float ah = (h > .1f && h < .5f) ? .02f + (h - .1f) * .18f : h;
            cs[2] = hsv2rgb(ah, std::min(1.f, s * 1.2f + .1f), v * .9f);
            float l = v * .85f + .15f;
            cs[3] = rgbf(l * .88f, l * .93f, std::min(1.f, l * 1.05f));
            im(x, y) = mixc(cs[s0], cs[s1], f);
        }
    int md = std::min(W, H);
    for (int k = (int)(W * H / 900); k > 0; k--) {
        float x = R.r(0, (float)W), y = R.r(0, (float)H);
        int s = clampi((int)(x / W * 4), 0, 3);
        float r = md * R.r(.003f, .008f);
        if (s == 0 && R.chance(.5f)) fillCircle(im, x, y, r, rgb(255, 190, 210), .9f);
        else if (s == 2 && R.chance(.5f)) fillEllipse(im, x, y, r * 1.4f, r * .7f, R.r(0, 3), R.chance(.5f) ? rgb(220, 90, 20) : rgb(180, 40, 20), .9f);
        else if (s == 3) fillCircle(im, x, y, r * .8f, 0xFFFFFFFF, .9f);
    }
    int sc = std::max(1, W / 450);
    const char* names[4] = {"SPRING", "SUMMER", "AUTUMN", "WINTER"};
    for (int k = 0; k < 4; k++) drawTextCentered(im, W * (2 * k + 1) / 8, 6 * sc, names[k], sc * 2, 0xFFFFFFFF, true);
}

/* the picture filled in a census form about its colours */
static void fxCensus(Image& im, Rng& R) {
    int k = 6;
    auto pal = kmeans(im, k, R);
    std::vector<int> cnt(k, 0);
    for (auto c : im.p) cnt[nearestIdx(pal, c)]++;
    std::vector<int> ord(k);
    for (int i = 0; i < k; i++) ord[i] = i;
    std::sort(ord.begin(), ord.end(), [&](int a, int b) { return cnt[a] > cnt[b]; });
    int W = std::max(900, im.w), H = (int)(W * .62f);
    Image out(W, H, rgb(244, 240, 230));
    uint32_t ink = rgb(30, 30, 40);
    int sc = W / 300;
    drawText(out, W / 30, W / 40, "COLOUR CENSUS", sc * 2, ink);
    char sub[64]; snprintf(sub, sizeof sub, "POPULATION: %d PIXELS", (int)im.p.size());
    drawText(out, W / 30, W / 40 + 18 * sc, sub, sc, ink);
    int tw = W * 2 / 5, th = (int)(tw * (float)im.h / im.w);
    th = std::min(th, H * 38 / 100);
    tw = (int)(th * (float)im.w / im.h);
    Image thumb = resizeImg(im, tw, th);
    int tx = W / 30, ty = W / 40 + 30 * sc;
    fillRect(out, tx - 2, ty - 2, tw + 4, th + 4, ink);
    for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) out(tx + x, ty + y) = thumb(x, y);
    float pcx = W * .74f, pcy = H * .36f, pr = std::min(W * .2f, H * .3f);
    std::vector<float> start(k + 1, 0);
    for (int i = 0; i < k; i++) start[i + 1] = start[i] + (float)cnt[ord[i]] / im.p.size();
    for (int y = (int)(pcy - pr - 1); y <= (int)(pcy + pr + 1); y++)
        for (int x = (int)(pcx - pr - 1); x <= (int)(pcx + pr + 1); x++) {
            float dx = x - pcx, dy = y - pcy, d = sqrtf(dx * dx + dy * dy);
            if (d > pr + 1 || !out.in(x, y)) continue;
            float a = (atan2f(dy, dx) + PI_F) / (2 * PI_F);
            int s = 0; while (s < k - 1 && a > start[s + 1]) s++;
            float edge = std::min(fabsf(a - start[s]), fabsf(start[s + 1] - a)) * 2 * PI_F * d;
            uint32_t c = edge < 1.5f ? 0xFFFFFFFF : pal[ord[s]];
            blendPx(out, x, y, d > pr ? ink : c, sat(pr + 1 - d));
        }
    static const char* moods[] = {"SAD", "LOUD", "SUSPICIOUS", "DAMP", "SMUG", "TIRED", "MYSTERY", "ANXIOUS", "POLITE", "GREASY", "FORMER"};
    int ly = ty + th + 14 * sc, lx = W / 30;
    for (int i = 0; i < k && ly < H - 12 * sc; i++) {
        uint32_t c = pal[ord[i]];
        float h, s, v; rgb2hsv(c, h, s, v);
        const char* hn;
        if (v < .2f) hn = "BLACK"; else if (s < .15f) hn = v > .8f ? "WHITE" : "GREY";
        else if (h < .04f || h >= .94f) hn = "RED"; else if (h < .1f) hn = v < .6f ? "BROWN" : "ORANGE"; else if (h < .18f) hn = v < .6f ? "MUD" : "YELLOW";
        else if (h < .45f) hn = "GREEN"; else if (h < .55f) hn = "TEAL"; else if (h < .7f) hn = "BLUE"; else if (h < .82f) hn = "PURPLE"; else hn = "PINK";
        char line[64]; snprintf(line, sizeof line, "%4.1f%%  %s %s", 100.f * cnt[ord[i]] / im.p.size(), moods[R.i(0, 10)], hn);
        fillRect(out, lx, ly - sc, 9 * sc, 9 * sc, c);
        drawText(out, lx + 12 * sc, ly, line, sc, ink);
        ly += 12 * sc;
    }
    static const char* notes[] = {"MARGIN OF ERROR: YES", "SOME PIXELS DECLINED TO ANSWER", "FIGURES NOT ADJUSTED FOR VIBES", "1 PIXEL WROTE IN 'GOOSE'"};
    int ny = (int)(pcy + pr + 16 * sc);
    for (int i = 0; i < 2; i++) {
        const char* n = PICK(R, notes);
        int ns = fitScale(n, (int)(W * .44f), sc);
        drawText(out, (int)(pcx - textWidth(n, ns) / 2), ny, n, ns, rgb(110, 100, 90));
        ny += 11 * ns;
    }
    im = out;
}

/* chopped into tiles and tidied into a drawer, sorted by colour */
static void fxTidyDrawer(Image& im, Rng& R) {
    int n = R.i(8, 14);
    int s = std::max(4, im.w / n), rows = std::max(1, im.h / s);
    struct T { float key; int x, y; };
    std::vector<T> t;
    for (int j = 0; j < rows; j++)
        for (int i = 0; i < n; i++) {
            uint32_t a = avgRect(im, i * s, j * s, s, s);
            float h, sa, v; rgb2hsv(a, h, sa, v);
            float key = sa < .15f ? 10 + v : floorf(h * 8) + v * .5f;
            t.push_back({key, i * s, j * s});
        }
    std::sort(t.begin(), t.end(), [](const T& a, const T& b) { return a.key < b.key; });
    Image src = im;
    Noise N(R.i(1, 9999));
    for (int y = 0; y < im.h; y++) for (int x = 0; x < im.w; x++) im(x, y) = mulc(rgb(140, 95, 55), .7f + .4f * N.fbm(x * .004f, y * .06f, 4));
    int g = std::max(2, s / 14);
    for (size_t k = 0; k < t.size(); k++) {
        int dx = (int)(k % n) * s, dy = (int)(k / n) * s;
        fillRect(im, dx + g + g, dy + g + g, s - 2 * g, s - 2 * g, 0xFF000000, .4f);
        for (int y = g; y < s - g; y++) for (int x = g; x < s - g; x++) if (im.in(dx + x, dy + y)) im(dx + x, dy + y) = src.get(t[k].x + x, t[k].y + y);
    }
}

/* some tiles got bored, grew legs and wandered off */
static void fxWanderingTiles(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    float s = .62f;
    int pw = (int)(W * s), ph = (int)(H * s);
    Image pic = resizeImg(im, pw, ph);
    Image out(W, H);
    Noise N(R.i(1, 9999));
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) out(x, y) = mulc(rgb(196, 182, 160), .85f + .2f * N.fbm(x * .03f, y * .03f, 3) + (N.hash(x, y) - .5f) * .06f);
    int px = (W - pw) / 2, py = (H - ph) / 2;
    int nx = R.i(4, 6), ny = std::max(2, (int)(nx * (float)ph / pw + .5f));
    int tw = pw / nx, th = ph / ny;
    fillRect(out, px + W / 80, py + W / 80, pw, ph, 0xFF000000, .3f);
    for (int y = 0; y < ph; y++) for (int x = 0; x < pw; x++) out(px + x, py + y) = pic(x, y);
    int lw = std::max(1, W / 400);
    for (int k = R.i(3, 6); k > 0; k--) {
        int i = R.i(0, nx - 1), j = R.i(0, ny - 1);
        fillRect(out, px + i * tw, py + j * th, tw, th, rgb(40, 36, 44));
        fillRect(out, px + i * tw, py + j * th, tw, std::max(2, th / 12), rgb(20, 18, 24));
        float ang = R.r(0, 2 * PI_F), dist = std::max(W, H) * R.r(.25f, .45f);
        int cx = (int)(px + i * tw + tw / 2 + cosf(ang) * dist), cy = (int)(py + j * th + th / 2 + sinf(ang) * dist * .6f);
        cx = clampi(cx, tw / 2, W - tw / 2); cy = clampi(cy, th / 2, H - th);
        int x0 = cx - tw / 2, y0 = cy - th / 2 - th / 4;
        float legH = th * .4f, step = R.r(-1, 1);
        float lx1 = x0 + tw * .3f, lx2 = x0 + tw * .7f, ly = (float)(y0 + th);
        fillEllipse(out, (float)cx, ly + legH, tw * .5f, th * .1f, 0, 0xFF000000, .3f);
        drawLine(out, lx1, ly, lx1 - step * tw * .12f, ly + legH, (float)lw * 2, 0xFF101010);
        drawLine(out, lx2, ly, lx2 + step * tw * .12f, ly + legH, (float)lw * 2, 0xFF101010);
        drawLine(out, lx1 - step * tw * .12f, ly + legH, lx1 - step * tw * .12f + tw * .08f, ly + legH, (float)lw * 2, 0xFF101010);
        drawLine(out, lx2 + step * tw * .12f, ly + legH, lx2 + step * tw * .12f + tw * .08f, ly + legH, (float)lw * 2, 0xFF101010);
        for (int y = 0; y < th; y++) for (int x = 0; x < tw; x++) if (out.in(x0 + x, y0 + y)) out(x0 + x, y0 + y) = pic.get(i * tw + x, j * th + y);
        for (int m = 0; m < 3; m++) {
            float mx = cx - cosf(ang) * (tw * .7f + m * tw * .15f), my = cy + th * .1f * (m - 1) - sinf(ang) * th * .5f;
            drawLine(out, mx, my, mx - cosf(ang) * tw * .25f, my - sinf(ang) * th * .15f, (float)lw, 0xFF505050, .7f);
        }
    }
    im = out;
}

/* hung up to dry; the dark parts are heavier and sag */
static void fxHeavyCloth(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    std::vector<float> L = lumMap(im);
    blurF(L, W, H, std::max(2, W / 40), 2);
    float k = R.r(1.5f, 3.5f);
    Image src = im;
    std::vector<float> pos(H + 1);
    for (int x = 0; x < W; x++) {
        pos[0] = 0;
        for (int y = 0; y < H; y++) pos[y + 1] = pos[y] + 1 + k * (1 - L[(size_t)y * W + x]) * ((float)y / H);
        float sc = (float)H * 1.1f / pos[H];
        int sy = 0;
        for (int y = 0; y < H; y++) {
            float target = y / sc;
            while (sy < H - 1 && pos[sy + 1] < target) sy++;
            float f = (target - pos[sy]) / std::max(1e-4f, pos[sy + 1] - pos[sy]);
            im(x, y) = sy < H ? sampleBil(src, (float)x, sy + sat(f)) : 0xFF000000;
        }
    }
    for (int y = 0; y < H; y++)
        for (int x = 1; x < W - 1; x++) {
            float d = L[(size_t)std::min(H - 1, y) * W + x + 1] - L[(size_t)std::min(H - 1, y) * W + x - 1];
            im(x, y) = mulc(im(x, y), clampf(1 + d * 3 * (float)y / H, .8f, 1.2f));
        }
    int md = std::min(W, H);
    fillRect(im, 0, 0, W, std::max(2, md / 120), rgb(90, 90, 90));
    for (int k2 = 0; k2 < 4; k2++) {
        float x = W * (k2 + .5f) / 4;
        fillRect(im, (int)(x - md * .012f), 0, (int)(md * .024f), (int)(md * .07f), rgb(200, 170, 120));
        fillRect(im, (int)(x - md * .002f), 0, std::max(1, (int)(md * .004f)), (int)(md * .07f), rgb(120, 90, 60));
    }
}

/* every pixel is a building; brightness buys you floors */
static void fxPixelCity(Image& im, Rng& R) {
    int W = im.w, H = im.h;
    int gw = R.i(40, 64), gh = std::max(2, gw * im.h / im.w);
    Image g = resizeImg(im, gw, gh);
    float tw = W * .95f / ((gw + gh) * .5f);
    float th = tw * .5f;
    float maxH = H * R.r(.15f, .3f);
    float totalH = (gw + gh) * th * .5f + maxH;
    float sc = 1;
    if (totalH > H * .95f) { sc = H * .95f / totalH; tw *= sc; th *= sc; maxH *= sc; }
    float ox = W * .5f - (gw - gh) * tw * .25f, oy = (H - ((gw + gh) * th * .5f + maxH)) * .5f + maxH;
    Image out(W, H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) out(x, y) = mixc(rgb(20, 16, 40), rgb(90, 60, 110), (float)y / H);
    for (int s = 0; s < gw + gh - 1; s++)
        for (int i = 0; i < gw; i++) {
            int j = s - i;
            if (j < 0 || j >= gh) continue;
            uint32_t c = g(i, j);
            float hgt = std::max(1.f, lumc(c) * maxH);
            float x = ox + (i - j) * tw * .5f, y = oy + (i + j) * th * .5f;
            float t = y - hgt;
            fillTri(out, x - tw * .5f, t + th * .5f, x, t + th, x, y + th, mulc(c, .55f));
            fillTri(out, x - tw * .5f, t + th * .5f, x, y + th, x - tw * .5f, y + th * .5f, mulc(c, .55f));
            fillTri(out, x, t + th, x + tw * .5f, t + th * .5f, x + tw * .5f, y + th * .5f, mulc(c, .78f));
            fillTri(out, x, t + th, x + tw * .5f, y + th * .5f, x, y + th, mulc(c, .78f));
            fillTri(out, x, t, x + tw * .5f, t + th * .5f, x, t + th, c);
            fillTri(out, x, t, x, t + th, x - tw * .5f, t + th * .5f, c);
            if (hgt > th * 2 && R.chance(.5f)) {
                for (float wy = t + th * 1.3f; wy < y; wy += th * .7f) fillRect(out, (int)(x + tw * .18f), (int)wy, std::max(1, (int)(tw * .12f)), std::max(1, (int)(th * .25f)), R.chance(.6f) ? rgb(255, 230, 140) : mulc(c, .5f));
            }
        }
    im = out;
}
