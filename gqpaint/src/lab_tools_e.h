#pragma once
// Lab tools, set E: novelty, media eras and themes. Old tech (VHS, fax, teletext, CCTV, a bluescreen), crafts
// (cross stitch, fuse beads, jigsaws, sliding puzzles), props (googly eyes, subtitles, posters, polaroids) and a
// few of q's game themes turned into tools (Lighthouse, Crease, Starline, Seahorse Valley, Desktop, Wordweight).
// See lab.h for the LabTool / LabCtx API and the pixel helpers.

// ================================================================ shared helpers ================================================================
struct labE_Box { int x0, y0, x1, y1, w, h; };
static labE_Box labE_box(const LabCtx& c) {
    labE_Box b;
    b.x0 = lclampi((int)floorf(tmin(c.sx, c.x)), 0, c.W - 1); b.x1 = lclampi((int)floorf(tmax(c.sx, c.x)), 0, c.W - 1);
    b.y0 = lclampi((int)floorf(tmin(c.sy, c.y)), 0, c.H - 1); b.y1 = lclampi((int)floorf(tmax(c.sy, c.y)), 0, c.H - 1);
    b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; return b;
}
static inline float labE_smooth(float a, float b, float v) { float t = lclampf((v - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline u32 labE_scale(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }
static inline u32 labE_screen(u32 a, u32 l, float k) {   // light l added over a with strength k (screen blend)
    auto s = [&](int x, int y) { return (int)(255 - (255 - x) * (1.f - y * k / 255.f)); };
    return lrgb(s(CR(a), CR(l)), s(CG(a), CG(l)), s(CB(a), CB(l)), CA(a));
}
static inline u32 labE_flat(u32 q) { float a = CA(q) / 255.f; return lrgb((int)(CR(q) * a + 255 * (1 - a)), (int)(CG(q) * a + 255 * (1 - a)), (int)(CB(q) * a + 255 * (1 - a))); }   // over white
static inline int labE_dist2(u32 a, u32 b) { int r = CR(a) - CR(b), g = CG(a) - CG(b), bl = CB(a) - CB(b); return r * r * 3 + g * g * 4 + bl * bl * 2; }
static void labE_fill(int x0, int y0, int x1, int y1, u32 c) { lbox(x0, y0, x1, y1, [&](int x, int y) { lset(x, y, c); }); }
static void labE_frame(int x0, int y0, int x1, int y1, u32 tl, u32 br) { labE_fill(x0, y0, x1, y0, tl); labE_fill(x0, y0, x0, y1, tl); labE_fill(x0, y1, x1, y1, br); labE_fill(x1, y0, x1, y1, br); }
static void labE_bevel(int x0, int y0, int x1, int y1, bool raised) {   // the classic 2 px desktop bevel
    if (raised) { labE_frame(x0, y0, x1, y1, HEX(0xDFDFDF), HEX(0x000000)); labE_frame(x0 + 1, y0 + 1, x1 - 1, y1 - 1, HEX(0xFFFFFF), HEX(0x808080)); }
    else { labE_frame(x0, y0, x1, y1, HEX(0x808080), HEX(0xFFFFFF)); labE_frame(x0 + 1, y0 + 1, x1 - 1, y1 - 1, HEX(0x000000), HEX(0xDFDFDF)); }
}
// rearranging pixels: bilinear colour, but shader paint is moved whole (nearest) so it keeps animating
static inline void labE_move(int x, int y, float fx, float fy) {
    int nx = (int)floorf(fx), ny = (int)floorf(fy);
    if (lsrcfx(nx, ny)) lcopy(x, y, nx, ny); else lset(x, y, lsample(fx, fy));
}
// text: lab.h's 3 x 5 font plus a few extra signs
static const char* LABE_XF = "[:3,2,2,2,3|]:6,2,2,2,6|(:1,2,2,2,1|):4,2,2,2,4|,:0,0,0,2,4|\":5,5,0,0,0|<:1,2,4,2,1|>:4,2,1,2,4|_:0,0,0,0,7|&:2,5,2,5,3|`:3,2,2,6,6|;:0,2,0,2,4|\\:4,4,2,1,1";
static bool labE_glyph(char ch, int rows[5]) {
    for (const char* p = LABE_XF; *p; ) {
        if (p[0] == ch && p[1] == ':') { const char* q = p + 2; for (int k = 0; k < 5; k++) { rows[k] = *q - '0'; q += 2; } return true; }
        while (*p && *p != '|') p++;
        if (*p) p++;
    }
    return lglyph(ch, rows);
}
template<class F> static void labE_text(float x, float y, int sc, const char* s, F plot) {
    int cx = (int)floorf(x), cy = (int)floorf(y); sc = tmax(1, sc);
    for (; *s; s++) {
        int rows[5];
        if (*s != ' ' && labE_glyph(*s, rows))
            for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if (rows[r] >> (2 - c) & 1)
                for (int yy = 0; yy < sc; yy++) for (int xx = 0; xx < sc; xx++) plot(cx + c * sc + xx, cy + r * sc + yy);
        cx += 4 * sc;
    }
}
static int labE_textW(const char* s, int sc) { int n = (int)strlen(s); return n ? (n * 4 - 1) * sc : 0; }
template<class F, class G> static void labE_textOut(float x, float y, int sc, const char* s, int t, F outline, G fill) {
    labE_text(x, y, sc, s, [&](int px, int py) { for (int dy = -t; dy <= t; dy++) for (int dx = -t; dx <= t; dx++) outline(px + dx, py + dy); });
    labE_text(x, y, sc, s, fill);
}
static void labE_textCol(float x, float y, int sc, const char* s, u32 c) { labE_text(x, y, sc, s, [&](int px, int py) { lset(px, py, c); }); }
static void labE_textShadow(float x, float y, int sc, const char* s, u32 c, u32 sh) {
    int o = tmax(1, sc / 2); labE_textCol(x + o, y + o, sc, s, sh); labE_textCol(x, y, sc, s, c);
}
static std::vector<std::string> labE_wrap(const char* s, int maxc) {
    std::vector<std::string> out; std::string line, word; maxc = tmax(1, maxc);
    for (const char* p = s;; p++) {
        if (*p == ' ' || !*p) {
            if (!word.empty()) {
                if (!line.empty() && (int)(line.size() + 1 + word.size()) > maxc) { out.push_back(line); line.clear(); }
                if (!line.empty()) line += ' ';
                line += word; word.clear();
            }
            if (!*p) break;
        } else word += *p;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}
static inline float labE_bayer4(int x, int y) { static const int B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 }; return (B[(y & 3) * 4 + (x & 3)] + 0.5f) / 16.f; }
// a smaller rect inside the box that shows the whole box, cropped to the rect's shape: source = s0 + (dest + .5) * k
struct labE_Cover { float sx0, sy0, k; };
static labE_Cover labE_cover(const labE_Box& b, float px0, float py0, float pw, float ph) {
    labE_Cover m; float k = tmin(b.w / pw, b.h / ph); m.k = k;
    m.sx0 = b.x0 + (b.w - pw * k) * .5f - px0 * k; m.sy0 = b.y0 + (b.h - ph * k) * .5f - py0 * k; return m;
}
static const char* LABE_MON[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };

// ================================================================ 1. VHS Zone ================================================================
static void labE_vhsStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 4 || b.h < 4) return;
    float s = 0.4f + c.str * 1.2f; u32 sd = c.seed; int v = c.variant;
    float bandY = b.y0 + b.h * (0.55f + 0.3f * lrand()), bandH = tmax(5.f, b.h * (0.06f + 0.08f * c.str));
    float band2Y = b.y0 + b.h * (0.12f + 0.25f * lrand());
    for (int y = b.y0; y <= b.y1; y++) {
        float fy = (y - b.y0) / (float)tmax(1, b.h - 1);
        float off = sinf(y * 0.13f + (sd & 63)) * 0.8f * s + (lnoise(y * 0.2f, 1.f, sd) - 0.5f) * 3.f * s;
        auto bandAt = [&](float cy, float hh) { float d = (y - cy) / hh; return fabsf(d) < 1 ? 1 - d * d : 0.f; };
        float band = 0;
        if (v == 0) { band = bandAt(bandY, bandH); off += band * (lnoise(y * 0.7f, 3.f, sd) * 50.f - 12.f) * s; }
        else if (v == 1) { band = tmax(bandAt(bandY, bandH * 0.5f), bandAt(band2Y, bandH * 0.4f)); off += band * (lhash(y, 5, sd) * 18.f - 4.f) * s; }
        else {
            float ph = fmodf((y - b.y0) / tmax(8.f, b.h / 3.3f) + 0.3f, 1.f); band = ph < 0.18f ? sinf(ph / 0.18f * 3.14159f) : 0.f;
            off += (y - b.y0) * 0.1f * s + band * (lnoise(y * 0.9f, 4.f, sd) * 34.f) * s;
        }
        if (fy > 0.93f) off += (fy - 0.93f) / 0.07f * 16.f * s;   // head switching noise at the bottom
        bool scan = (y - b.y0) & 1;
        for (int x = b.x0; x <= b.x1; x++) {
            float fx = x + 0.5f + off;
            u32 m = lsample(fx, y + .5f), l = lsample(fx - 1, y + .5f), r = lsample(fx + 1, y + .5f);
            float Y = (lluma(l) + 2 * lluma(m) + lluma(r)) * 0.25f, cr = 0, cg = 0, cb = 0;
            for (int k = -3; k <= 3; k++) { u32 q = lsample(fx - 3.f * s + k * 1.7f, y + .5f); float qy = (float)lluma(q); cr += CR(q) - qy; cg += CG(q) - qy; cb += CB(q) - qy; }
            float sat = 0.8f / 7.f, rr = Y + cr * sat, gg = Y + cg * sat, bb = Y + cb * sat;
            rr = 18 + rr * 0.9f; gg = 12 + gg * 0.88f; bb = 20 + bb * 0.86f;
            float n = (lhash(x, y, sd) - 0.5f) * 16.f * s; rr += n; gg += n; bb += n;
            if (band > 0) {
                if (lhash(x / 3, y, sd + 9) < band * 0.45f) { float w = 150 + 105 * lhash(x, y, sd + 3); rr = gg = bb = w; }
                else { rr += band * 30; gg += band * 30; bb += band * 36; }
            }
            if (scan) { rr *= 0.92f; gg *= 0.92f; bb *= 0.92f; }
            lset(x, y, lrgb((int)rr, (int)gg, (int)bb, tmax((int)CA(m), (int)(band * 255))));
        }
    }
    if (b.w < 44 || b.h < 24) return;
    int sc = lclampi(b.h / 45, 1, 4), pad = 3 * sc + 1;
    const char* mode = v == 0 ? "PLAY >" : v == 1 ? "PAUSE ||" : "<< REW";
    u32 osd = HEX(0xF0F0F0), sh = HEX(0x101018);
    labE_textShadow(b.x0 + pad, b.y0 + pad, sc, mode, osd, sh);
    char t[32]; snprintf(t, sizeof t, "0:%02d:%02d", (int)(sd % 60), (int)(sd / 60 % 60));
    labE_textShadow(b.x0 + pad, b.y1 - pad - 5 * sc, sc, "SP", osd, sh);
    labE_textShadow(b.x1 - pad - labE_textW(t, sc), b.y1 - pad - 5 * sc, sc, t, osd, sh);
}

// ================================================================ 2. Fax Machine ================================================================
static float labE_bil(const std::vector<float>& A, int w, int h, float fx, float fy, float outside) {
    fx -= .5f; fy -= .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float u = fx - x0, v = fy - y0, acc = 0;
    for (int k = 0; k < 4; k++) {
        int xx = x0 + (k & 1), yy = y0 + (k >> 1); float wt = ((k & 1) ? u : 1 - u) * ((k >> 1) ? v : 1 - v);
        acc += wt * ((xx < 0 || yy < 0 || xx >= w || yy >= h) ? outside : A[(size_t)yy * w + xx]);
    }
    return acc;
}
static void labE_faxStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 4 || b.h < 4) return;
    u32 sd = c.seed; const u32 ink = HEX(0x1C1C1E);
    float mx = (b.x0 + b.x1 + 1) * .5f, my = (b.y0 + b.y1 + 1) * .5f;
    if (c.variant == 0) {   // fax from 1994: tilted, 1-bit, doubled scan lines, dirty-glass streaks, a header line
        const u32 paper = HEX(0xF2EFE4);
        float ang = lrands() * 0.03f, ca = cosf(ang), sa = sinf(ang);
        int hdr = (b.h >= 40 && b.w >= 60) ? 9 : 0;
        int nst = 2 + lrandi(3), sx[5]; float s0[5], s1[5];
        for (int i = 0; i < nst; i++) { sx[i] = b.x0 + lrandi(b.w); s0[i] = b.y0 + lrand() * b.h; s1[i] = s0[i] + lrand() * b.h * 0.8f; }
        for (int y = b.y0; y <= b.y1; y++) {
            int line = (y - b.y0) >> 1; float yy = b.y0 + line * 2 + 1.f - my;
            if (lhash(0, line, sd + 7) < 0.03f) yy -= 2;   // a stuck line repeats
            for (int x = b.x0; x <= b.x1; x++) {
                float u = x + .5f - mx, fx = mx + u * ca - yy * sa, fy = my + u * sa + yy * ca;
                float L = (float)lluma(labE_flat(lsample(fx, fy)));
                L = (L - 128) * (1.4f + c.str) + 150;
                float thr = 128 + (labE_bayer4(x, line) - 0.5f) * 110 + (lhash(x, y, sd) - 0.5f) * 40;
                bool black = L < thr;
                for (int i = 0; i < nst; i++) if (x == sx[i] && y > s0[i] && y < s1[i]) black = true;
                if (y - b.y0 < hdr) black = false;
                lset(x, y, black ? ink : lmix(paper, HEX(0xE2DDCC), lhash(x / 3, y / 3, sd + 1) * 0.5f));
            }
        }
        if (hdr) {
            char t[96]; snprintf(t, sizeof t, "%s %02d '94 %02d:%02d  FROM: 555 %04d   P.01", LABE_MON[sd % 12], 1 + (int)(sd / 12 % 28), (int)(sd / 7 % 24), (int)(sd / 3 % 60), (int)(sd % 10000));
            int maxc = (b.w - 4) / 4; if ((int)strlen(t) > maxc) t[tmax(0, maxc)] = 0;
            labE_textCol(b.x0 + 2, b.y0 + 2, 1, t, ink);
        }
        return;
    }
    // photocopy of a photocopy of a ... (9 generations)
    int w = b.w, h = b.h; std::vector<float> A((size_t)w * h), B((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) A[(size_t)y * w + x] = (float)lluma(labE_flat(lsrc(b.x0 + x, b.y0 + y)));
    for (int pass = 0; pass < 9; pass++) {
        float sc = 1.007f, dx = lrands() * 0.8f, dy = lrands() * 0.6f + 0.4f, cx = w * .5f, cy = h * .5f, k = 1.16f + c.str * 0.2f;
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            float v = labE_bil(A, w, h, cx + (x + .5f - cx) / sc - dx, cy + (y + .5f - cy) / sc - dy, 240.f);
            v = 128 + (v - 128) * k + 5;
            if (lhash(x, y, sd + pass * 31) < 0.0012f) v -= 170;   // toner specks
            B[(size_t)y * w + x] = lclampf(v, 0, 255);
        }
        A.swap(B);
    }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float v = A[(size_t)y * w + x] / 255.f, e = (float)tmin(tmin(x, y), tmin(w - 1 - x, h - 1 - y)), ew = tmax(3.f, tmin(w, h) * 0.04f);
        if (e < ew) v *= 1 - (1 - e / ew) * (0.5f + 0.5f * lnoise(x * 0.3f, y * 0.3f, sd));   // the lid's shadow
        lset(b.x0 + x, b.y0 + y, lmix(HEX(0x141414), HEX(0xF7F6F1), v));
    }
}

// ================================================================ 3. Notepad Rot ================================================================
static inline int labE_ch(u32 q, int k) { return k == 0 ? CR(q) : k == 1 ? CG(q) : CB(q); }
static void labE_rotStep(LabCtx& c) {
    u32 sd = c.seed;
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        if (d > 0.7f + 0.3f * lhash(x >> 2, y, sd + 5)) return;   // ragged edge
        int bh = 2 + (int)(lhash(0, y / 20, sd + 1) * 9.f), band = y / bh, b0 = band * bh;
        float m = lhash(band, 2, sd);
        if (lhash(band, 1, sd) > 0.35f + 0.65f * c.str) m = 0.1f;   // mild: just the bytes slip
        u32 q = lsrc(x, y);
        if (m < 0.42f) {   // inserted bytes: colours rotate through the channels and the row slips sideways
            int bo = 1 + (int)(lhash(band, 3, sd) * 2.99f), sh = (int)((lhash(band, 4, sd) - 0.5f) * 70.f * c.str);
            int ch[3];
            for (int k = 0; k < 3; k++) { int B = tmax(0, (x + sh) * 3 + k + bo); ch[k] = labE_ch(lsrc(B / 3, y), B % 3); }
            lset(x, y, lrgb(ch[0], ch[1], ch[2], CA(q)));
        } else if (m < 0.6f) lcopy(x, y, x, b0 - (int)(lhash(band, 5, sd) * 30 * c.str));   // a row read twice
        else if (m < 0.8f) {   // stuck bytes smear
            int seg = 6 + (int)(lhash(band, 6, sd) * 40), sx = x - ((x + (int)(lhash(band, 7, sd) * seg)) % seg);
            lcopy(x, y, sx, y);
        } else if (m < 0.93f) {   // flipped bits
            int k = (int)(lhash(band, 9, sd) * 2.99f), mask = lhash(band, 8, sd) < .5f ? 0x80 : 0xE0, ch[3] = { (int)CR(q), (int)CG(q), (int)CB(q) };
            ch[k] ^= mask; lset(x, y, lrgb(ch[0], ch[1], ch[2], CA(q)));
        } else lset(x, y, (lhash(band, 10, sd) < .5f) ? HEX(0x000000) : lrgb(255, 0, 255));   // NUL / magic pink
    });
}

// ================================================================ 4. Surveillance ================================================================
static u32 labE_iron(float t) {
    static const int S[6][3] = { { 0, 0, 10 }, { 40, 0, 110 }, { 150, 0, 140 }, { 230, 60, 10 }, { 255, 185, 0 }, { 255, 255, 225 } };
    t = lclampf(t, 0, 1) * 5; int i = tmin(4, (int)t); float f = t - i;
    return lrgb((int)(S[i][0] + (S[i + 1][0] - S[i][0]) * f), (int)(S[i][1] + (S[i + 1][1] - S[i][1]) * f), (int)(S[i][2] + (S[i + 1][2] - S[i][2]) * f));
}
static void labE_survStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 4 || b.h < 4) return;
    u32 sd = c.seed; int v = c.variant;
    float mx = (b.x0 + b.x1 + 1) * .5f, my = (b.y0 + b.y1 + 1) * .5f, hd = sqrtf((float)(b.w * b.w + b.h * b.h)) * .5f;
    bool bino = b.w > b.h * 1.4f; float er = bino ? tmin(b.h * 0.5f, b.w * 0.3f) : tmin(b.w, b.h) * 0.49f;
    for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
        float ex = (x + .5f - mx) / hd, ey = (y + .5f - my) / hd, vig = ex * ex + ey * ey, n = lhash(x, y, sd) - 0.5f;
        u32 out;
        if (v == 0) {   // CCTV: low res, washed out, green-grey, scan lines
            int qx = b.x0 + ((x - b.x0) & ~1), qy = b.y0 + ((y - b.y0) & ~1);
            u32 q = labE_flat(lsample(qx + 1.f, qy + 1.f)); float Y = (float)lluma(q);
            float r = Y * 0.75f + CR(q) * 0.25f, g = Y * 0.75f + CG(q) * 0.25f, bl = Y * 0.75f + CB(q) * 0.25f;
            r = 30 + r * 0.7f; g = 36 + g * 0.76f; bl = 32 + bl * 0.68f;
            float k = (1 - vig * 0.7f) * (((y - b.y0) & 1) ? 0.86f : 1.f);
            out = lrgb((int)(r * k + n * 24), (int)(g * k + n * 24), (int)(bl * k + n * 24));
        } else if (v == 1) {   // trail cam at night: infra red flash in the middle
            float Y = (float)lluma(labE_flat(lsample(x + .5f, y + .5f)));
            Y = 255 * powf(Y / 255.f, 0.8f); Y = (Y - 128) * 1.3f + 128; Y *= 1.2f - vig * 1.3f; Y += n * 34;
            out = lrgb((int)(Y * 0.96f), (int)Y, (int)(Y * 1.03f));
        } else if (v == 2) {   // thermal camera: smooth, warm colours read hotter
            float Y = 0, wr = 0;
            for (int k = 0; k < 9; k++) { u32 q = labE_flat(lsample(x + .5f + (k % 3 - 1) * 3.f, y + .5f + (k / 3 - 1) * 3.f)); Y += lluma(q); wr += ((int)CR(q) - (int)CB(q)); }
            float t = Y / 9 / 255.f * 0.75f + wr / 9 / 255.f * 0.3f + 0.12f;
            out = labE_iron(t + n * 0.02f);
        } else {   // night vision: green phosphor, heavy grain, eyepieces
            float Y = (float)lluma(labE_flat(lsample(x + .5f, y + .5f)));
            Y = 255 * powf(Y / 255.f, 0.6f) * 1.1f + n * 70;
            float dx = x + .5f - mx, dy = y + .5f - my;
            if (bino) dx = fabsf(dx) - b.w * 0.2f;
            float dd = sqrtf(dx * dx + dy * dy) / er, k = 1 - labE_smooth(0.82f, 1.f, dd);
            out = lrgb((int)(Y * 0.28f * k + 4), (int)(Y * k + 6), (int)(Y * 0.32f * k + 4));
        }
        lset(x, y, out);
    }
    if (b.w < 40 || b.h < 30) return;
    int sc = lclampi(tmin(b.w, b.h) / 70, 1, 3), pad = 3 * sc + 1, th = 5 * sc;
    u32 wh = HEX(0xF4F4F4), sh = HEX(0x0A0A0A);
    char d[48], t[48];
    int mon = 1 + (int)(sd % 12), day = 1 + (int)(sd / 12 % 28), hh = (int)(sd / 7 % 24), mi = (int)(sd / 3 % 60), ss = (int)(sd / 5 % 60);
    if (v == 0) {
        char cam[16]; snprintf(cam, sizeof cam, "CAM %02d", 1 + (int)(sd % 16));
        labE_textShadow(b.x0 + pad, b.y0 + pad, sc, cam, wh, sh);
        int rw = labE_textW("REC", sc); labE_textShadow(b.x1 - pad - rw, b.y0 + pad, sc, "REC", wh, sh);
        lblendDot(b.x1 - pad - rw - 3.5f * sc, b.y0 + pad + 2.5f * sc, 1.6f * sc, HEX(0xFF2020), 1.f);
        snprintf(d, sizeof d, "2026-%02d-%02d %02d:%02d:%02d", mon, day, hh, mi, ss);
        if (labE_textW(d, sc) > b.w - 2 * pad) snprintf(d, sizeof d, "%02d:%02d:%02d", hh, mi, ss);
        labE_textShadow(b.x0 + pad, b.y1 - pad - th, sc, d, wh, sh);
    } else if (v == 1) {
        int bh = th + 2 * sc + 2; labE_fill(b.x0, b.y1 - bh + 1, b.x1, b.y1, HEX(0x000000));
        int f = 30 + (int)(sd % 30); snprintf(t, sizeof t, "TRAILCAM %dF %dC", f, (f - 32) * 5 / 9);
        snprintf(d, sizeof d, "%02d/%02d/2026 %02d:%02dAM", mon, day, 1 + hh % 12, mi);
        int ty = b.y1 - bh + sc + 2, wd = labE_textW(d, sc), wt = labE_textW(t, sc);
        if (wt + wd + 12 * sc < b.w) {
            labE_textCol(b.x0 + 2 * sc, ty, sc, t, wh); labE_textCol(b.x1 - 2 * sc - wd, ty, sc, d, wh);
            float mxm = b.x0 + 2 * sc + wt + (b.w - 4 * sc - wt - wd) * .5f, mym = ty + 2.5f * sc;   // the moon phase
            lblendDot(mxm, mym, 2.3f * sc, wh, 1.f); lblendDot(mxm + (0.5f + lhash(1, 1, sd)) * 1.5f * sc, mym, 2.3f * sc, HEX(0x000000), 1.f);
        } else labE_textCol(b.x0 + 2 * sc, ty, sc, d, wh);
    } else if (v == 2) {
        float tcen = 18 + (float)lluma(labE_flat(lsrc((int)mx, (int)my))) / 255.f * 22.f;
        int L = 5 * sc, g = 2 * sc;
        for (int k = g; k <= L + g; k++) for (int q = 0; q < sc; q++) { lset((int)mx + k, (int)my + q, wh); lset((int)mx - k, (int)my + q, wh); lset((int)mx + q, (int)my + k, wh); lset((int)mx + q, (int)my - k, wh); }
        snprintf(t, sizeof t, "%.1fC", tcen); labE_textShadow(mx + g + 2 * sc, my - g - 6 * sc, sc, t, wh, sh);
        int bx = b.x1 - pad - 3 * sc, by0 = b.y0 + pad + th + 2 * sc, by1 = b.y1 - pad - th - 2 * sc;
        if (by1 - by0 > 10) {
            for (int y = by0; y <= by1; y++) labE_fill(bx, y, bx + 3 * sc - 1, y, labE_iron(1.f - (float)(y - by0) / (by1 - by0)));
            labE_textShadow(bx + 3 * sc - labE_textW("40", sc), by0 - th - sc, sc, "40", wh, sh);
            labE_textShadow(bx + 3 * sc - labE_textW("18", sc), by1 + sc + 1, sc, "18", wh, sh);
        }
        labE_textShadow(b.x0 + pad, b.y0 + pad, sc, "IR 9HZ", wh, sh);
    } else {
        u32 gr = HEX(0x9CFF9C); labE_textShadow(b.x0 + pad, b.y1 - pad - th, sc, "NV 4X", gr, sh);
        labE_textShadow(b.x1 - pad - labE_textW("IR ON", sc), b.y1 - pad - th, sc, "IR ON", gr, sh);
    }
}

// ================================================================ 5. Censor ================================================================
static void labE_blurPass(std::vector<float>& A, int w, int h, int R, bool horiz) {   // box blur of 4 float channels along rows or columns
    int n = horiz ? w : h, lines = horiz ? h : w; std::vector<float> tmp((size_t)n * 4);
    for (int L = 0; L < lines; L++) {
        auto at = [&](int i) -> float* { i = lclampi(i, 0, n - 1); return &A[((size_t)(horiz ? L * w + i : i * w + L)) * 4]; };
        float s[4] = { 0, 0, 0, 0 };
        for (int i = -R; i <= R; i++) { float* p = at(i); for (int k = 0; k < 4; k++) s[k] += p[k]; }
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < 4; k++) tmp[(size_t)i * 4 + k] = s[k] / (2 * R + 1);
            float* a = at(i + R + 1); float* r = at(i - R); for (int k = 0; k < 4; k++) s[k] += a[k] - r[k];
        }
        for (int i = 0; i < n; i++) { float* p = at(i); for (int k = 0; k < 4; k++) p[k] = tmp[(size_t)i * 4 + k]; }
    }
}
static void labE_censorStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 2 || b.h < 2) return;
    if (c.variant == 0) {   // mosaic
        int bs = tmax(3, (int)(tmin(b.w, b.h) / (3.f + (1 - c.str) * 9.f)));
        for (int by = b.y0; by <= b.y1; by += bs) for (int bx = b.x0; bx <= b.x1; bx += bs) {
            float s[4] = { 0, 0, 0, 0 }; int n = 0;
            lbox(bx, by, tmin(bx + bs - 1, b.x1), tmin(by + bs - 1, b.y1), [&](int x, int y) { u32 q = lsrc(x, y); float a = CA(q); s[0] += CR(q) * a; s[1] += CG(q) * a; s[2] += CB(q) * a; s[3] += a; n++; });
            u32 o = s[3] > 0 ? lrgb((int)(s[0] / s[3]), (int)(s[1] / s[3]), (int)(s[2] / s[3]), (int)(s[3] / n)) : 0;
            lbox(bx, by, tmin(bx + bs - 1, b.x1), tmin(by + bs - 1, b.y1), [&](int x, int y) { lset(x, y, o); });
        }
    } else if (c.variant == 1) {   // a bar in your paint, stamped CENSORED
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lpaint(x, y, 1.f); });
        int sc = tmin((b.w - 4) / labE_textW("CENSORED", 1), (b.h - 2) / 7);
        if (sc >= 1) {
            u32 tc = lluma(c.c1) > 140 ? HEX(0x101010) : HEX(0xFFFFFF);
            labE_textCol(b.x0 + (b.w - labE_textW("CENSORED", sc)) / 2, b.y0 + (b.h - 5 * sc) / 2, sc, "CENSORED", tc);
        }
    } else {   // heavy blur
        int w = b.w, h = b.h; std::vector<float> A((size_t)w * h * 4);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { u32 q = lsrc(b.x0 + x, b.y0 + y); float a = CA(q) / 255.f, *p = &A[((size_t)y * w + x) * 4]; p[0] = CR(q) * a; p[1] = CG(q) * a; p[2] = CB(q) * a; p[3] = a; }
        int R = tmax(2, (int)(tmin(w, h) * (0.04f + 0.1f * c.str)));
        for (int it = 0; it < 3; it++) { labE_blurPass(A, w, h, R, true); labE_blurPass(A, w, h, R, false); }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float* p = &A[((size_t)y * w + x) * 4]; float a = tmax(p[3], 1e-4f); lset(b.x0 + x, b.y0 + y, lrgb((int)(p[0] / a), (int)(p[1] / a), (int)(p[2] / a), (int)(p[3] * 255))); }
    }
}

// ================================================================ 6. Googly Eyes ================================================================
static void labE_eye(float cx, float cy, float R, float pang, float pk) {
    ldisc(cx + R * 0.12f, cy + R * 0.18f, R * 1.05f, [&](int x, int y, float d) { lblend(x, y, HEX(0x000000), 0.35f * labE_smooth(1.f, 0.75f, d)); });
    float ow = tmax(1.2f, R * 0.09f);
    ldisc(cx, cy, R + 1, [&](int x, int y, float) {
        float dx = x + .5f - cx, dy = y + .5f - cy, dd = sqrtf(dx * dx + dy * dy), e = lclampf(R + 0.5f - dd, 0, 1); if (e <= 0) return;
        u32 col = dd > R - ow ? HEX(0x151515) : lmix(HEX(0xFFFFFF), HEX(0xB8BCC8), powf(dd / R, 3.f) * 0.8f + lclampf((dx + dy) / R, 0, 1) * 0.25f);
        lblend(x, y, col, e);
    });
    float pr = R * 0.56f, pd = (R - ow - pr - 0.3f) * pk;
    lblendDot(cx + cosf(pang) * pd, cy + sinf(pang) * pd, pr - 0.5f, HEX(0x0A0A0A), 1.f);
    lblendDot(cx - R * 0.36f, cy - R * 0.4f, tmax(0.7f, R * 0.14f), HEX(0xFFFFFF), 0.95f);   // glint on the plastic dome
    lblendDot(cx - R * 0.14f, cy - R * 0.56f, tmax(0.4f, R * 0.06f), HEX(0xFFFFFF), 0.85f);
}
static void labE_eyesStep(LabCtx& c) {
    float R = tmax(3.f, c.r);
    auto ang = [&]() { return 1.5708f + lrands() * 1.5f; };   // pupils mostly fall downward
    if (c.variant == 0) labE_eye(c.x, c.y, R, ang(), 0.75f + 0.25f * lrand());
    else if (c.variant == 1) {
        float r1 = R * (0.85f + 0.1f * lrand()), r2 = R * (0.95f + 0.15f * lrand()), g = (r1 + r2) * 0.5f + 1;
        labE_eye(c.x - g, c.y + lrands() * R * 0.08f, r1, ang(), 0.7f + 0.3f * lrand());
        labE_eye(c.x + g, c.y + lrands() * R * 0.08f, r2, lrand() < 0.3f ? lrand() * 6.28f : ang(), 0.7f + 0.3f * lrand());
    } else {
        float px[12], py[12], pr[12]; int n = 0, want = 6 + lrandi(5);
        for (int a = 0; a < 200 && n < want; a++) {
            float rr = R * (0.3f + 0.55f * lrand()), t = lrand() * 6.2832f, dd = sqrtf(lrand()) * R * 2.2f, x = c.x + cosf(t) * dd, y = c.y + sinf(t) * dd;
            bool ok = true; for (int k = 0; k < n; k++) { float ddx = x - px[k], ddy = y - py[k]; if (ddx * ddx + ddy * ddy < (rr + pr[k] + 1) * (rr + pr[k] + 1)) { ok = false; break; } }
            if (ok) { px[n] = x; py[n] = y; pr[n] = rr; n++; }
        }
        for (int k = 0; k < n; k++) labE_eye(px[k], py[k], pr[k], lrand() < 0.7f ? ang() : lrand() * 6.28f, 0.6f + 0.4f * lrand());
    }
}

// ================================================================ 7. Subtitles ================================================================
static const char* LABE_SUBS[] = {
    "[OMINOUS HUMMING]", "[DISTANT SCREAMING]", "[CHEWING INTENSIFIES]", "[SPEAKS LATIN]", "[DOOR CREAKS]", "[DRAMATIC GASP]",
    "[SAD TROMBONE]", "[PIXELS WHISPERING]", "I WAS NEVER HERE.", "WE HAVE TO GO BACK!", "IS THAT... A PIXEL?", "[MUFFLED BRUSHSTROKES]",
    "[CROWD MURMURS]", "` JAZZ CONTINUES `", "THIS IS FINE.", "[INAUDIBLE]", "WHO PUT THAT THERE?", "[SUSPENSEFUL SILENCE]",
    "IT'S NOT A PHASE, MUM.", "[GOOSE HONKS]", "ENHANCE.", "[LAUGHS IN FRENCH]", "WAIT, IT'S ALL PAINT?", "[UNSETTLING DIAL-UP NOISES]",
};
static void labE_subStep(LabCtx& c) {
    int sc = tmax(1, (int)lroundf(c.size / 10.f)), n = (int)(sizeof LABE_SUBS / sizeof *LABE_SUBS);
    const char* s = LABE_SUBS[lrandi(n)];
    int tw = labE_textW(s, sc); float x0 = floorf(c.x - tw / 2.f), y0 = floorf(c.y - 5 * sc / 2.f); int t = tmax(1, sc / 2);
    if (c.variant == 0) labE_textOut(x0, y0, sc, s, t, [&](int x, int y) { lset(x, y, HEX(0x000000)); }, [&](int x, int y) { lset(x, y, HEX(0xFFFFFF)); });
    else if (c.variant == 1) {
        lbox((int)x0 - 2 * sc, (int)y0 - sc - 1, (int)x0 + tw + 2 * sc - 1, (int)y0 + 6 * sc, [&](int x, int y) { lblend(x, y, HEX(0x000000), 0.82f); });
        labE_textCol(x0, y0, sc, s, HEX(0xFFFFFF));
    } else if (c.variant == 2) labE_textOut(x0, y0, sc, s, t, [&](int x, int y) { lset(x, y, HEX(0x000000)); }, [&](int x, int y) { lset(x, y, HEX(0xFFE000)); });
    else labE_textOut(x0, y0, sc, s, t, [&](int x, int y) { lset(x, y, withA(c.c2, 255)); }, [&](int x, int y) { lpaint(x, y, 1.f); });
}

// ================================================================ 8. Teletext ================================================================
static void labE_ttStep(LabCtx& c) {
    static const u32 P[8] = { HEX(0x000000), HEX(0xFF0000), HEX(0x00FF00), HEX(0xFFFF00), HEX(0x0000FF), HEX(0xFF00FF), HEX(0x00FFFF), HEX(0xFFFFFF) };
    int u = tmax(2, (int)lroundf(c.r / 6.f)), bw = u, bh = tmax(2, (int)lroundf(u * 1.34f)), cw = 2 * bw, ch = 3 * bh;
    int i0 = (int)floorf((c.x - c.r) / cw), i1 = (int)floorf((c.x + c.r) / cw), j0 = (int)floorf((c.y - c.r) / ch), j1 = (int)floorf((c.y + c.r) / ch);
    bool sep = c.variant == 1;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        float ccx = i * cw + cw * .5f - c.x, ccy = j * ch + ch * .5f - c.y; if (ccx * ccx + ccy * ccy > c.r * c.r) continue;
        u32 blk[6];
        for (int k = 0; k < 6; k++) {
            int x0 = i * cw + (k & 1) * bw, y0 = j * ch + (k >> 1) * bh; float s[3] = { 0, 0, 0 }; int n = 0;
            for (int y = y0; y < y0 + bh; y++) for (int x = x0; x < x0 + bw; x++) { u32 q = labE_flat(lsrc(x, y)); s[0] += CR(q); s[1] += CG(q); s[2] += CB(q); n++; }
            blk[k] = lrgb((int)(s[0] / n), (int)(s[1] / n), (int)(s[2] / n));
        }
        int best = 1 << 30, bf = 7, bb = 0;
        for (int g = 0; g < 8; g++) for (int f = 0; f < 8; f++) {
            if (f == g) continue;
            int cost = 0;
            for (int k = 0; k < 6; k++) cost += tmin(labE_dist2(blk[k], P[f]), labE_dist2(blk[k], P[g]));
            if (g != 0) cost += cost / 8 + 2000;   // a black background is the norm; coloured ones cost a control code
            if (cost < best) { best = cost; bf = f; bb = g; }
        }
        for (int k = 0; k < 6; k++) {
            bool lit = labE_dist2(blk[k], P[bf]) < labE_dist2(blk[k], P[bb]);
            int x0 = i * cw + (k & 1) * bw, y0 = j * ch + (k >> 1) * bh;
            for (int y = y0; y < y0 + bh; y++) for (int x = x0; x < x0 + bw; x++) {
                bool on = lit && !(sep && (x == x0 + bw - 1 || y == y0 + bh - 1));
                lset(x, y, on ? P[bf] : P[bb]);
            }
        }
    }
}

// ================================================================ 9. Craft Fair ================================================================
static void labE_craftStep(LabCtx& c) {
    int v = c.variant, cs = (int)lroundf(5 + c.str * 12), chh = v == 2 ? (int)lroundf(cs * 1.25f) : cs;
    int i0 = (int)floorf((c.x - c.r) / cs), i1 = (int)floorf((c.x + c.r) / cs), j0 = (int)floorf((c.y - c.r) / chh), j1 = (int)floorf((c.y + c.r) / chh);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        float ccx = i * cs + cs * .5f - c.x, ccy = j * chh + chh * .5f - c.y; if (ccx * ccx + ccy * ccy > c.r * c.r) continue;
        float s[4] = { 0, 0, 0, 0 };
        for (int y = j * chh; y < (j + 1) * chh; y++) for (int x = i * cs; x < (i + 1) * cs; x++) { u32 q = lsrc(x, y); float a = CA(q); s[0] += CR(q) * a; s[1] += CG(q) * a; s[2] += CB(q) * a; s[3] += a; }
        u32 col = s[3] > 0 ? lrgb((int)(s[0] / s[3]), (int)(s[1] / s[3]), (int)(s[2] / s[3])) : HEX(0xFFFFFF);
        if (v == 1) col = lrgb((CR(col) + 25) / 51 * 51, (CG(col) + 25) / 51 * 51, (CB(col) + 25) / 51 * 51);   // a bead palette
        for (int y = j * chh; y < (j + 1) * chh; y++) for (int x = i * cs; x < (i + 1) * cs; x++) {
            if (!lin(x, y)) continue;
            float u = (x - i * cs + .5f) / cs, w = (y - j * chh + .5f) / chh; u32 out;
            if (v == 0) {   // cross stitch on aida cloth
                float du = tmin(u, 1 - u), dv = tmin(w, 1 - w);
                out = labE_scale(HEX(0xEEE8DA), ((x + y) & 1) ? 0.96f : 1.f);
                if (du < 0.1f && dv < 0.1f) out = HEX(0xA9A290);
                if (u > 0.1f && u < 0.9f && w > 0.1f && w < 0.9f) {
                    float d1 = fabsf(u - w) * 0.7071f, d2 = fabsf(u + w - 1) * 0.7071f, tw = 0.15f;
                    if (d1 < tw) out = labE_scale(col, (1 - (d1 / tw) * (d1 / tw) * 0.6f) * 0.82f * (0.9f + 0.1f * sinf((u + w) * 22)));
                    if (d2 < tw) out = labE_scale(col, (1.08f - (d2 / tw) * (d2 / tw) * 0.6f) * (0.9f + 0.1f * sinf((u - w) * 22)));
                }
            } else if (v == 1) {   // fuse beads on a peg board
                float du = u - 0.5f, dv = w - 0.5f, d = sqrtf(du * du + dv * dv);
                if (d < 0.46f && d > 0.17f) {
                    float sh = (1.f - (du + dv) * 0.55f) * (1 - powf(fabsf(d - 0.315f) / 0.145f, 2.f) * 0.3f);
                    out = labE_scale(col, sh); float gx = du + 0.17f, gy = dv + 0.2f; if (gx * gx + gy * gy < 0.008f) out = lmix(out, HEX(0xFFFFFF), 0.7f);
                } else if (d <= 0.17f) out = labE_scale(col, 0.45f);
                else out = (d < 0.55f && du + dv > 0) ? HEX(0xB4B4B8) : HEX(0xDCDCE0);
            } else {   // knitting: each cell a V of two leaves
                float lu = u < 0.5f ? u : 1 - u, cxl = 0.06f + 0.4f * w, wd = 0.2f * sinf(3.14159f * lclampf(w, 0, 1)) + 0.05f, dd = fabsf(lu - cxl);
                if (dd < wd) out = labE_scale(col, (1 - (dd / wd) * (dd / wd) * 0.45f) * (0.72f + 0.28f * sinf(3.14159f * w)) * (0.94f + 0.06f * sinf(lu * 40 + w * 12)));
                else out = labE_scale(col, 0.35f);
            }
            lset(x, y, out);
        }
    }
}

// ================================================================ 10. Jigsaw Piece ================================================================
static inline int labE_edge(int i, int j, int k) { return lhash(i, j * 2 + k, 9173) < .5f ? 1 : -1; }
static bool labE_inPiece(int i, int j, float px, float py, float s) {
    float u = px / s - i, v = py / s - j; const float tr = 0.17f, to = 0.13f;
    auto inC = [&](float cx, float cy) { float dx = u - cx, dy = v - cy; return dx * dx + dy * dy < tr * tr; };
    int sb = labE_edge(i, j, 0), st = labE_edge(i, j - 1, 0), sr = labE_edge(i, j, 1), sl = labE_edge(i - 1, j, 1);
    if (sb > 0 && inC(0.5f, 1 + to)) return true;
    if (st < 0 && inC(0.5f, -to)) return true;
    if (sr > 0 && inC(1 + to, 0.5f)) return true;
    if (sl < 0 && inC(-to, 0.5f)) return true;
    if (u < 0 || v < 0 || u >= 1 || v >= 1) return false;
    if (sb < 0 && inC(0.5f, 1 - to)) return false;
    if (st > 0 && inC(0.5f, to)) return false;
    if (sr < 0 && inC(1 - to, 0.5f)) return false;
    if (sl > 0 && inC(to, 0.5f)) return false;
    return true;
}
static int labE_owner(float px, float py, float s) {   // which piece a point belongs to, packed
    int i = (int)floorf(px / s), j = (int)floorf(py / s);
    static const int D[5][2] = { { 0, 0 }, { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (auto& d : D) if (labE_inPiece(i + d[0], j + d[1], px, py, s)) return (i + d[0] + 4096) * 8192 + (j + d[1] + 4096);
    return (i + 4096) * 8192 + (j + 4096);
}
static void labE_jigStep(LabCtx& c) {
    float s = tmax(12.f, c.size); int ti = (int)floorf(c.x / s), tj = (int)floorf(c.y / s), target = (ti + 4096) * 8192 + (tj + 4096);
    int ax0 = (int)floorf((ti - 2) * s), ay0 = (int)floorf((tj - 2) * s), ax1 = (int)ceilf((ti + 3) * s), ay1 = (int)ceilf((tj + 3) * s);
    float pcx = (ti + .5f) * s, pcy = (tj + .5f) * s;
    // seams fading out around the piece, and the empty slot
    lbox(ax0, ay0, ax1, ay1, [&](int x, int y) {
        int o = labE_owner(x + .5f, y + .5f, s);
        if (o == target) {
            bool edge = labE_owner(x - 1.5f, y - 1.5f, s) != target;
            u32 tb = lmix(HEX(0x2E2823), HEX(0x3A332C), lhash(x, y, 77)); lset(x, y, edge ? HEX(0x151210) : tb); return;
        }
        bool seam = labE_owner(x + 1.5f, y + .5f, s) != o || labE_owner(x + .5f, y + 1.5f, s) != o;
        if (!seam) return;
        float dx = x - pcx, dy = y - pcy, f = 1 - sqrtf(dx * dx + dy * dy) / (2.4f * s);
        if (f > 0) lblend(x, y, HEX(0x000000), 0.5f * tmin(1.f, f * 1.6f));
    });
    // the lifted piece: shifted, turned, with a shadow and a bevelled edge
    float sg = lrand() < .5f ? -1.f : 1.f, ang = sg * (0.12f + 0.2f * lrand()), ca = cosf(ang), sa = sinf(ang);
    float dcx = pcx + sg * s * (0.12f + 0.12f * lrand()), dcy = pcy - s * (0.15f + 0.15f * lrand()), ext = s * 0.95f, so = tmax(2.f, s * 0.07f);
    auto inv = [&](float px, float py, float& qx, float& qy) { float rx = px - dcx, ry = py - dcy; qx = pcx + rx * ca + ry * sa; qy = pcy - rx * sa + ry * ca; };
    lbox((int)(dcx - ext), (int)(dcy - ext), (int)(dcx + ext + so), (int)(dcy + ext + so * 1.3f), [&](int x, int y) {
        float qx, qy; inv(x + .5f - so, y + .5f - so * 1.3f, qx, qy);
        if (labE_inPiece(ti, tj, qx, qy, s)) lblend(x, y, HEX(0x000000), 0.4f);
    });
    lbox((int)(dcx - ext), (int)(dcy - ext), (int)(dcx + ext), (int)(dcy + ext), [&](int x, int y) {
        float qx, qy; inv(x + .5f, y + .5f, qx, qy);
        if (!labE_inPiece(ti, tj, qx, qy, s)) return;
        labE_move(x, y, qx, qy);
        float ax, ay, bx, by; inv(x + .5f - 1.5f, y + .5f - 1.5f, ax, ay); inv(x + .5f + 1.5f, y + .5f + 1.5f, bx, by);
        if (!labE_inPiece(ti, tj, ax, ay, s)) lblend(x, y, HEX(0xFFFFFF), 0.45f);
        else if (!labE_inPiece(ti, tj, bx, by, s)) lblend(x, y, HEX(0x000000), 0.35f);
    });
}

// ================================================================ 11. Slide Puzzle ================================================================
static void labE_slideStep(LabCtx& c) {
    labE_Box b = labE_box(c); int n = c.variant == 3 ? 8 : 3 + c.variant;
    if (b.w < n * 4 || b.h < n * 4) return;
    int perm[64], N = n * n, bp = N - 1, last = -1;
    for (int i = 0; i < N; i++) perm[i] = i;
    for (int k = 0; k < 30 * N; k++) {   // only legal slides, so it can be solved
        int nb[4] = { 0, 0, 0, 0 }, m = 0, bx = bp % n, by = bp / n;
        if (bx > 0) nb[m++] = bp - 1;
        if (bx < n - 1) nb[m++] = bp + 1;
        if (by > 0) nb[m++] = bp - n;
        if (by < n - 1) nb[m++] = bp + n;
        int q; do q = nb[lrandi(m)]; while (q == last && m > 1);
        std::swap(perm[bp], perm[q]); last = bp; bp = q;
    }
    auto tx = [&](int k) { return b.x0 + k * b.w / n; }; auto ty = [&](int k) { return b.y0 + k * b.h / n; };
    for (int p = 0; p < N; p++) {
        int pi = p % n, pj = p / n, t = perm[p], si = t % n, sj = t / n;
        int dx0 = tx(pi), dx1 = tx(pi + 1) - 1, dy0 = ty(pj), dy1 = ty(pj + 1) - 1, sx0 = tx(si), sy0 = ty(sj), sw = tx(si + 1) - sx0, sh = ty(sj + 1) - sy0;
        int dw = dx1 - dx0 + 1, dh = dy1 - dy0 + 1, bw = tmax(1, tmin(dw, dh) / 14);
        if (t == N - 1) {
            lbox(dx0, dy0, dx1, dy1, [&](int x, int y) { int e = tmin(x - dx0, y - dy0); lset(x, y, e < bw * 2 ? HEX(0x18181A) : HEX(0x2C2C30)); });
            continue;
        }
        lbox(dx0, dy0, dx1, dy1, [&](int x, int y) {
            lcopy(x, y, sx0 + (x - dx0) * sw / dw, sy0 + (y - dy0) * sh / dh);
            int el = x - dx0, et = y - dy0, er = dx1 - x, eb = dy1 - y;
            if (er < bw || eb < bw) lblend(x, y, HEX(0x000000), 0.55f); else if (el < bw || et < bw) lblend(x, y, HEX(0xFFFFFF), 0.5f);
        });
        if (dw >= 14 && dh >= 12) {
            char num[12]; snprintf(num, sizeof num, "%d", t + 1);
            labE_textOut(dx0 + bw + 2, dy0 + bw + 2, 1, num, 1, [&](int x, int y) { lset(x, y, HEX(0x000000)); }, [&](int x, int y) { lset(x, y, HEX(0xFFFFFF)); });
        }
    }
}

// ================================================================ 12. Deep Fryer ================================================================
static std::vector<float> labE_heat;
static void labE_fryBegin(LabCtx& c) { labE_heat.assign((size_t)c.W * c.H, 0.f); }
static u32 labE_fried(int x, int y, float h, int v, u32 sd) {
    float k = tmin(h, 2.5f); u32 q = lsrc(x, y);
    float r = CR(q), g = CG(q), b = CB(q);
    if (v == 0) {   // deep fry: chunky chroma, oversharpened, oversaturated, orange
        int bx = x & ~7, by = y & ~7; u32 b1 = lsrc(bx + 2, by + 2), b2 = lsrc(bx + 5, by + 5);
        float Y = (float)lluma(q), br = (CR(b1) + CR(b2)) * .5f, bg = (CG(b1) + CG(b2)) * .5f, bb = (CB(b1) + CB(b2)) * .5f, bY = (br * 77 + bg * 150 + bb * 29) / 256.f, mk = tmin(1.f, k * 0.4f);
        r = Y + (r - Y) * (1 - mk) + (br - bY) * mk; g = Y + (g - Y) * (1 - mk) + (bg - bY) * mk; b = Y + (b - Y) * (1 - mk) + (bb - bY) * mk;
        u32 a = lsrc(x - 1, y), c2 = lsrc(x + 1, y), d = lsrc(x, y - 1), e = lsrc(x, y + 1);
        float sh = k * 1.3f;
        r += (r - (CR(a) + CR(c2) + CR(d) + CR(e)) * .25f) * sh; g += (g - (CG(a) + CG(c2) + CG(d) + CG(e)) * .25f) * sh; b += (b - (CB(a) + CB(c2) + CB(d) + CB(e)) * .25f) * sh;
        float m = (r + g + b) / 3; r = m + (r - m) * (1 + k * 1.3f); g = m + (g - m) * (1 + k * 1.3f); b = m + (b - m) * (1 + k * 1.3f);
        r = 128 + (r - 128) * (1 + k * 0.45f) + k * 34; g = 128 + (g - 128) * (1 + k * 0.45f) + k * 8; b = 128 + (b - 128) * (1 + k * 0.45f) - k * 34;
        float n = (lhash(x, y, sd) - .5f) * k * 34; r += n; g += n; b += n;
    } else if (v == 1) {   // toast: browning in a bready pattern, then charcoal
        float nn = lfbm(x * 0.12f, y * 0.12f, sd), t = k * 0.55f * (0.6f + 0.8f * nn);
        float tr = lclampf(1 - 0.28f * t, 0.1f, 1), tg = lclampf(1 - 0.55f * t, 0.07f, 1), tb = lclampf(1 - 0.85f * t, 0.04f, 1);
        r = r * tr + 40 * t * tr; g = g * tg + 22 * t * tg; b *= tb;
        if (t > 0.9f) { float ch = lclampf((t - 0.9f) * 1.2f, 0, 1); r += (28 - r) * ch; g += (18 - g) * ch; b += (10 - b) * ch; }
        if (lhash(x, y, sd + 3) < 0.06f * k) { r *= 0.7f; g *= 0.65f; b *= 0.6f; }
    } else {   // microwave: a standing wave of hot spots that bubble and blow out, and cold spots still frozen
        float ph1 = (sd & 255) * 0.1f, ph2 = (sd >> 8 & 255) * 0.1f, wave = 0.5f + 0.5f * cosf(x * 0.11f + ph1) * cosf(y * 0.11f + ph2);
        float hot = k * wave * wave, cold = k * (1 - wave);
        float ddx = sinf(y * 0.3f + ph1) * hot * 2.5f, ddy = -(lnoise(x * 0.25f, y * 0.25f, sd) * hot * 7.f);
        u32 s = lsample(x + .5f + ddx, y + .5f + ddy); r = CR(s); g = CG(s); b = CB(s);
        r += hot * 50; g += hot * 32; b += hot * 8;
        if (hot > 1.2f) { float o = lclampf((hot - 1.2f) * 1.5f, 0, 1); r += (255 - r) * o; g += (238 - g) * o; b += (190 - b) * o; }
        float ic = lclampf(cold * 0.38f, 0, 0.75f); r += (210 - r) * ic; g += (232 - g) * ic; b += (255 - b) * ic;
        if (lhash(x, y, sd + 5) > 1 - cold * 0.05f) { r = g = 255; b = 255; }
    }
    return lrgb((int)r, (int)g, (int)b, CA(q));
}
static void labE_fryStep(LabCtx& c) {
    if (!c.held || labE_heat.empty()) return;
    float rate = (0.5f + c.str * 2.f) * tmax(c.dt, 1.f / 120);
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        float& h = labE_heat[(size_t)y * c.W + x]; h = tmin(3.f, h + rate * (1 - d * d) * 1.6f);
        lset(x, y, labE_fried(x, y, h, c.variant, c.seed));
    });
}
static void labE_fryEnd(LabCtx&) { labE_heat.clear(); labE_heat.shrink_to_fit(); }

// ================================================================ 13. Wanted Poster ================================================================
static void labE_posterStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 24 || b.h < 30) return;
    int v = c.variant; u32 sd = c.seed; bool wanted = v == 0;
    int w = b.w, h = b.h; float m = tmax(3.f, w * 0.07f);
    int tabH = wanted ? 0 : lclampi((int)(h * 0.27f), 12, 60), nt = lclampi(w / 14, 3, 12), gone = lrandi(nt);
    u32 ink = wanted ? HEX(0x2E1C0E) : HEX(0x1E1E22), tink = wanted ? ink : HEX(0xC81E1E);
    for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {   // the paper
        float e = (float)tmin(tmin(x - b.x0, b.x1 - x), tmin(y - b.y0, b.y1 - y));
        if (e < 2.5f * lnoise(x * 0.35f, y * 0.35f, sd)) continue;   // torn edge
        bool tab = y > b.y1 - tabH;
        if (tab) {
            int k = (x - b.x0) * nt / w; if (k == gone && y > b.y1 - tabH + 1) continue;
            if (((x - b.x0) * nt % w) < nt && ((y >> 1) & 1)) { lset(x, y, HEX(0x9A9A9A)); continue; }
        }
        float f = lfbm(x * 0.04f, y * 0.04f, sd);
        u32 p;
        if (wanted) {
            p = labE_scale(HEX(0xE4CC98), 0.86f + 0.26f * f);
            float st = lfbm(x * 0.02f, y * 0.02f, sd + 4); if (st > 0.58f) p = lmix(p, HEX(0xA8844E), (st - 0.58f) * 3.f);
            float bw = tmax(6.f, tmin(w, h) * 0.08f); if (e < bw) p = lmix(p, HEX(0x5A3414), powf(1 - e / bw, 2.f) * 0.85f);
        } else p = labE_scale(HEX(0xF7F6F1), 0.96f + 0.05f * f);
        if (tab && y == b.y1 - tabH + 1) p = HEX(0xA0A0A0);
        lset(x, y, p);
    }
    const char* title = v == 0 ? "WANTED" : v == 1 ? "MISSING" : "LOST CAT";
    const char* l1 = v == 0 ? "DEAD OR ALIVE" : v == 1 ? "HAVE YOU SEEN ME?" : "ANSWERS TO PIXEL";
    const char* l2 = v == 0 ? "$5000 REWARD" : v == 1 ? "LAST SEEN HERE" : "VERY FRIENDLY";
    int sc1 = tmin((int)((w - 2 * m) / labE_textW(title, 1)), (int)(h * 0.15f / 5)); sc1 = tmax(1, sc1);
    int ty = (int)(b.y0 + m), tyEnd = ty + 5 * sc1 + (int)(m * 0.5f);
    labE_textCol(b.x0 + (w - labE_textW(title, sc1)) / 2, ty, sc1, title, tink);
    int sc2 = tmax(1, tmin(sc1 / 2, (int)((w - 2 * m) / labE_textW(l1, 1))));
    int y2 = b.y1 - tabH - (int)(m * 0.7f) - 5 * sc2, y1 = y2 - 7 * sc2;
    if (labE_textW(l1, sc2) <= w - 4) labE_textCol(b.x0 + (w - labE_textW(l1, sc2)) / 2, y1, sc2, l1, ink);
    if (labE_textW(l2, sc2) <= w - 4) labE_textCol(b.x0 + (w - labE_textW(l2, sc2)) / 2, y2, sc2, l2, wanted ? ink : tink);
    // the photo: the box itself, shrunk into the poster
    int px0 = (int)(b.x0 + m * 1.4f), px1 = (int)(b.x1 - m * 1.4f), py0 = tyEnd, py1 = y1 - (int)(m * 0.6f);
    if (px1 - px0 > 8 && py1 - py0 > 8) {
        labE_Cover cv = labE_cover(b, (float)px0, (float)py0, (float)(px1 - px0 + 1), (float)(py1 - py0 + 1));
        lbox(px0, py0, px1, py1, [&](int x, int y) {
            if (x - px0 < 1 || px1 - x < 1 || y - py0 < 1 || py1 - y < 1) { lset(x, y, ink); return; }
            u32 q = labE_flat(lsample(cv.sx0 + (x + .5f) * cv.k, cv.sy0 + (y + .5f) * cv.k)), pap = lget(x, y);
            if (wanted) { float Y = lclampf((lluma(q) - 128) * 1.3f + 128, 0, 255) / 255.f; lset(x, y, lmix(ink, pap, 0.15f + 0.85f * Y)); }
            else { float Y = (float)lluma(q); u32 g = lmix(q, lrgb((int)Y, (int)Y, (int)Y), 0.35f); lset(x, y, lmix(g, pap, 0.1f)); }
        });
    }
    if (wanted) {
        for (int k = 0; k < 2; k++) { float nx = k ? b.x1 - m * 0.6f : b.x0 + m * 0.6f, ny = b.y0 + m * 0.6f; lblendDot(nx, ny, 1.6f, HEX(0x1A1008), 1.f); lblendDot(nx - 0.5f, ny - 0.5f, 0.5f, HEX(0xD0C0A0), 0.8f); }
    } else {   // tear-off phone number tabs, one already taken
        for (int k = 0; k < nt; k++) {
            if (k == gone) continue;
            int tx0 = b.x0 + k * w / nt, tx1 = b.x0 + (k + 1) * w / nt;
            char num[12]; snprintf(num, sizeof num, "%s", labE_textW("555 0199", 1) <= tabH - 4 ? "555 0199" : "5550199");
            num[lclampi((tabH - 2) / 4, 0, 8)] = 0;
            int L = labE_textW(num, 1); if (L < 3 || tx1 - tx0 < 6) continue;
            int ox = (tx0 + tx1) / 2 - 2, oy = b.y1 - (tabH - L) / 2;
            labE_text(0, 0, 1, num, [&](int px, int py) { lset(ox + py, oy - px, ink); });
        }
    }
}

// ================================================================ 14. Polaroid ================================================================
static u32 labE_gradePhoto(u32 q, float vig, int kind) {
    float r = CR(q), g = CG(q), b = CB(q), Y = (r * 77 + g * 150 + b * 29) / 256.f;
    if (kind == 0) {   // instant film: lifted blacks, warm highlights, cyan shadows
        r = 22 + r * 0.84f + 6; g = 20 + g * 0.83f + 2; b = 28 + b * 0.76f;
        if (Y < 110) { float k = (110 - Y) / 110.f; g += 10 * k; b += 16 * k; r -= 6 * k; }
        float k = 1 - 0.38f * vig * vig; r *= k; g *= k; b *= k;
    } else if (kind == 1) { r = r * 1.04f + 8; g = g * 0.98f + 2; b = b * 0.9f; float k = 1 - 0.25f * vig * vig; r *= k; g *= k; b *= k; }
    else {   // slide film: punchy and saturated
        float m = Y; r = m + (r - m) * 1.3f; g = m + (g - m) * 1.3f; b = m + (b - m) * 1.25f;
        r = 128 + (r - 128) * 1.15f + 6; g = 128 + (g - 128) * 1.15f; b = 128 + (b - 128) * 1.12f - 6;
    }
    return lrgb((int)r, (int)g, (int)b);
}
static const char* LABE_CAPS[] = { "SUMMER 94", "ME + YOU", "BEST DAY!", "DAD'S BDAY", "PARIS?", "THE LAKE", "NEW YEAR", "WHO IS THIS", "1987", "FIRST CAR", "GRANDMA'S", "OOPS", "MY DOG" };
static void labE_polaStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 16 || b.h < 16) return;
    int v = c.variant; u32 sd = c.seed;
    if (v == 0) {
        int ms = tmax(2, (int)(b.w * 0.06f)), mb = tmax(ms * 2, (int)(b.h * 0.21f));
        for (int e = 1; e <= 4; e++) {   // drop shadow
            float a = 0.28f * (1 - e / 5.f);
            lbox(b.x1 + e, b.y0 + e + 1, b.x1 + e, b.y1 + e, [&](int x, int y) { lblend(x, y, HEX(0x000000), a); });
            lbox(b.x0 + e + 1, b.y1 + e, b.x1 + e - 1, b.y1 + e, [&](int x, int y) { lblend(x, y, HEX(0x000000), a); });
        }
        int px0 = b.x0 + ms, px1 = b.x1 - ms, py0 = b.y0 + ms, py1 = b.y1 - mb;
        labE_Cover cv = labE_cover(b, (float)px0, (float)py0, (float)(px1 - px0 + 1), (float)(py1 - py0 + 1));
        float pcx = (px0 + px1 + 1) * .5f, pcy = (py0 + py1 + 1) * .5f, ph = sqrtf((float)((px1 - px0) * (px1 - px0) + (py1 - py0) * (py1 - py0))) * .5f;
        for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
            if (x >= px0 && x <= px1 && y >= py0 && y <= py1) {
                float dx = (x + .5f - pcx) / ph, dy = (y + .5f - pcy) / ph;
                lset(x, y, labE_gradePhoto(labE_flat(lsample(cv.sx0 + (x + .5f) * cv.k, cv.sy0 + (y + .5f) * cv.k)), sqrtf(dx * dx + dy * dy), 0));
            } else {
                bool rim = (x == px0 - 1 || x == px1 + 1) && y >= py0 - 1 && y <= py1 + 1; rim = rim || ((y == py0 - 1 || y == py1 + 1) && x >= px0 - 1 && x <= px1 + 1);
                lset(x, y, rim ? HEX(0xD8D4CA) : labE_scale(HEX(0xF6F4EE), 0.97f + 0.04f * lfbm(x * 0.1f, y * 0.1f, sd)));
            }
        }
        // a caption in your paint, a bit wonky like handwriting
        const char* cap = LABE_CAPS[lrandi((int)(sizeof LABE_CAPS / sizeof *LABE_CAPS))];
        int sc = lclampi(tmin((int)(mb * 0.4f / 5), (b.w - 2 * ms) / labE_textW(cap, 1)), 1, 6);
        if (labE_textW(cap, sc) <= b.w - 4 && mb >= 8) {
            float tx = b.x0 + (b.w - labE_textW(cap, sc)) * .5f, tyc = py1 + 1 + (b.y1 - py1 - 5 * sc) * .5f;
            for (const char* p = cap; *p; p++) {
                char one[2] = { *p, 0 }; float jy = lrands() * sc * 0.6f;
                labE_text(tx, tyc + jy, sc, one, [&](int x, int y) { lpaint(x, y, 1.f); });
                tx += 4 * sc;
            }
        }
    } else if (v == 1) {   // a strip of film over the picture
        int hb = tmax(4, (int)(b.h * 0.16f)), fy0 = b.y0 + hb, fy1 = b.y1 - hb, fh = fy1 - fy0 + 1;
        int gap = tmax(2, (int)(fh * 0.08f)), n = tmax(1, (int)lroundf((b.w - gap) / (fh * 1.45f + gap)));
        float fw = (b.w - gap * (n + 1)) / (float)n;
        int hh = tmax(2, (int)(hb * 0.42f)), hw = tmax(2, (int)(hh * 0.75f)), pitch = tmax(hw + 2, (int)(hh * 1.5f));
        bool txt = hb >= 11;
        int hy0 = txt ? b.y0 + 2 : b.y0 + (hb - hh) / 2, hy1 = txt ? b.y1 - 1 - hh : b.y1 - (hb + hh) / 2 + 1;
        for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
            u32 o = lmix(HEX(0x18130F), HEX(0x2A2018), lhash(x >> 1, y >> 1, sd) * 0.4f);
            if (y >= fy0 && y <= fy1) {
                int k = (int)floorf((x - b.x0 - gap) / (fw + gap)); float in = (x - b.x0 - gap) - k * (fw + gap);
                if (k >= 0 && k < n && in >= 0 && in < fw) {
                    float cx = b.x0 + gap + k * (fw + gap) + fw * .5f, dx = (x + .5f - cx) / (fw * .5f), dy = (y + .5f - (fy0 + fy1 + 1) * .5f) / (fh * .5f);
                    if (!(fabsf(dx) > 0.94f && fabsf(dy) > 0.94f)) o = labE_gradePhoto(labE_flat(lsrc(x, y)), sqrtf(dx * dx + dy * dy) * 0.7f, 1);
                }
            } else {
                int rx = (x - b.x0) % pitch; bool hole = rx >= (pitch - hw) / 2 && rx < (pitch - hw) / 2 + hw;
                if (hole && ((y >= hy0 && y < hy0 + hh) || (y >= hy1 && y < hy1 + hh))) o = HEX(0xF0EEE6);
            }
            lset(x, y, o);
        }
        if (txt) for (int k = 0; k < n; k++) {
            char t[24]; int num = 10 + (int)(sd % 20) + k; if (k == 0) snprintf(t, sizeof t, "SAFETY FILM %d", num); else snprintf(t, sizeof t, "%d  %dA", num, num);
            int tx = b.x0 + gap + (int)(k * (fw + gap)); if (tx + labE_textW(t, 1) < b.x1) labE_textCol(tx, b.y1 - hb + 2, 1, t, HEX(0xFF9A30));
        }
    } else {   // a 35 mm slide in its cardboard mount
        int bw = tmax(4, (int)(tmin(b.w, b.h) * 0.17f)); float rr = bw * 0.45f;
        int wx0 = b.x0 + bw, wx1 = b.x1 - bw, wy0 = b.y0 + bw, wy1 = b.y1 - bw;
        labE_Cover cv = labE_cover(b, (float)wx0, (float)wy0, (float)(wx1 - wx0 + 1), (float)(wy1 - wy0 + 1));
        for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
            float qx = tmax(0.f, tmax(wx0 + rr - (x + .5f), (x + .5f) - (wx1 + 1 - rr))), qy = tmax(0.f, tmax(wy0 + rr - (y + .5f), (y + .5f) - (wy1 + 1 - rr)));
            float wd = sqrtf(qx * qx + qy * qy) - rr;   // outside the rounded window's corner arc
            bool inRect = x >= wx0 && x <= wx1 && y >= wy0 && y <= wy1, inWin = inRect && wd <= 0;
            u32 o;
            if (inWin) o = labE_gradePhoto(labE_flat(lsample(cv.sx0 + (x + .5f) * cv.k, cv.sy0 + (y + .5f) * cv.k)), 0, 2);
            else {
                o = labE_scale(HEX(0xEDEAE2), 0.95f + 0.06f * lfbm(x * 0.15f, y * 0.15f, sd));
                int e = tmin(tmin(x - b.x0, b.x1 - x), tmin(y - b.y0, b.y1 - y));
                if (e < 2) o = (x - b.x0 < 2 || y - b.y0 < 2) ? HEX(0xFFFFFF) : HEX(0xA8A49A);
                bool rimR = x >= wx0 - 1 && x <= wx1 + 1 && y >= wy0 - 1 && y <= wy1 + 1;
                float qx2 = tmax(0.f, tmax(wx0 - 1 + rr - (x + .5f), (x + .5f) - (wx1 + 2 - rr))), qy2 = tmax(0.f, tmax(wy0 - 1 + rr - (y + .5f), (y + .5f) - (wy1 + 2 - rr)));
                if (rimR && qx2 * qx2 + qy2 * qy2 <= rr * rr) o = HEX(0x7C786E);
            }
            lset(x, y, o);
        }
        int sc = lclampi(bw / 10, 1, 3); char t1[24], t2[24];
        snprintf(t1, sizeof t1, "ROLL %d", 1 + (int)(sd % 9)); snprintf(t2, sizeof t2, "%s %d", LABE_MON[sd / 9 % 12], 1958 + (int)(sd / 108 % 37));
        if (bw >= 5 * sc + 4) {
            labE_textCol(b.x0 + bw * 0.6f, b.y0 + (bw - 5 * sc) / 2, sc, t1, HEX(0x3A3630));
            if (labE_textW(t2, sc) < b.w - 2 * bw) labE_textCol(b.x1 - bw * 0.6f - labE_textW(t2, sc), b.y1 - bw + (bw - 5 * sc) / 2 + 1, sc, t2, HEX(0x3A3630));
        }
    }
}

// ================================================================ 15. Lighthouse ================================================================
static std::vector<float> labE_expo;
static float labE_lhT = 0, labE_lhPrev = 0;
static void labE_lhBegin(LabCtx& c) { labE_expo.assign((size_t)c.W * c.H, 0.f); labE_lhT = 0; labE_lhPrev = 0; }
static u32 labE_lhLight(const LabCtx& c) { return lluma(c.c1) > 110 ? withA(c.c1, 255) : HEX(0xFFF0B0); }
static inline float labE_beamAt(float dx, float dy, float ca, float sa, float sinH, float L) {
    float d2 = dx * dx + dy * dy; if (d2 > L * L) return 0; float d = sqrtf(d2); if (d < 1) return 1;
    float dot = (dx * ca + dy * sa) / d; if (dot <= 0) return 0;
    float cr = fabsf(dx * sa - dy * ca) / d, e = 1 - labE_smooth(sinH * 0.5f, sinH * 1.2f, cr);
    return e * sqrtf(1 - d / L);
}
static void labE_lhRender(LabCtx& c, float a, float ap, float dt) {
    float lx = c.sx, ly = c.sy, L = tmin(700.f, sqrtf((c.x - lx) * (c.x - lx) + (c.y - ly) * (c.y - ly))); if (L < 4 || labE_expo.empty()) return;   // capped to keep frames quick
    float half = 0.07f + c.str * 0.14f, sinH = sinf(half * 1.15f), glowR = c.r * 1.6f + 6, rate = 2.f + c.str * 5.f;
    float ca = cosf(a), sa = sinf(a), cpa = cosf(ap), spa = sinf(ap);
    u32 light = labE_lhLight(c);
    float bx0 = lx - glowR, by0 = ly - glowR, bx1 = lx + glowR, by1 = ly + glowR;
    for (int k = 0; k < 2; k++) for (int q = -4; q <= 4; q++) {
        float an = (k ? ap : a) + q * half * 0.4f, ex = lx + cosf(an) * L, ey = ly + sinf(an) * L;
        bx0 = tmin(bx0, ex); by0 = tmin(by0, ey); bx1 = tmax(bx1, ex); by1 = tmax(by1, ey);
    }
    lbox((int)floorf(bx0), (int)floorf(by0), (int)ceilf(bx1), (int)ceilf(by1), [&](int x, int y) {
        float dx = x + .5f - lx, dy = y + .5f - ly, d2 = dx * dx + dy * dy; if (d2 > L * L) return;
        float lim2 = sinH * sinH * 1.44f * d2, d1 = dx * ca + dy * sa, c1 = dx * sa - dy * ca, d2b = dx * cpa + dy * spa, c2 = dx * spa - dy * cpa;
        if (!(d1 > 0 && c1 * c1 < lim2) && !(d2b > 0 && c2 * c2 < lim2) && d2 > glowR * glowR && d2 > 1) return;   // cheap reject outside both beams and the glow
        float bm = labE_beamAt(dx, dy, ca, sa, sinH, L), bp = labE_beamAt(dx, dy, cpa, spa, sinH, L);
        float gd = sqrtf(dx * dx + dy * dy) / glowR, gl = gd < 1 ? (1 - gd) * (1 - gd) : 0.f;
        if (bm <= 0 && bp <= 0 && gl <= 0) return;
        float& e = labE_expo[(size_t)y * c.W + x]; if (dt > 0) e += bm * dt * rate;
        u32 q = lsrc(x, y), base = labE_flat(q);
        if (e > 0) {   // bleached by the light, then scorched
            base = lmix(base, labE_screen(base, light, 0.7f), tmin(e, 1.f) * 0.75f);
            if (e > 1) base = lmix(base, labE_scale(HEX(0x5A3416), 0.6f + 0.6f * lnoise(x * 0.2f, y * 0.2f, c.seed)), tmin(1.f, (e - 1) * 0.7f));
        }
        float k = tmin(1.f, bm * 0.8f + gl * 1.2f + (gd < 0.22f ? 1.f : 0.f));
        lset(x, y, withA(labE_screen(base, light, k), tmax((int)CA(q), (int)(k * 255))));
    });
}
static void labE_lhStep(LabCtx& c) {
    float a0 = atan2f(c.y - c.sy, c.x - c.sx), S = 0.75f, T = 2.4f;
    if (c.step > 0) labE_lhT += c.dt;
    float t = tmin(1.f, labE_lhT / T), a = a0 + S * sinf(t * 6.2831853f);
    labE_lhRender(c, a, c.step > 0 ? labE_lhPrev : a, c.step > 0 ? c.dt : 0.f);
    labE_lhPrev = a; if (t >= 1) c.done = true;
}
static void labE_lhEnd(LabCtx& c) {
    labE_lhRender(c, atan2f(c.y - c.sy, c.x - c.sx), labE_lhPrev, 0);
    labE_expo.clear(); labE_expo.shrink_to_fit();
}

// ================================================================ 16. Crease ================================================================
static void labE_creaseStep(LabCtx& c) {
    float dx = c.x - c.sx, dy = c.y - c.sy, L = sqrtf(dx * dx + dy * dy); if (L < 2) return;
    float nx = dy / L, ny = -dx / L; if (c.btn == 1) { nx = -nx; ny = -ny; }
    int W = c.W, H = c.H; const u32 paper = HEX(0xF2EFE7);
    lbox(0, 0, W - 1, H - 1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f, s = (px - c.sx) * nx + (py - c.sy) * ny;
        if (s > 0) { lpaint(x, y, 1.f, true); if (s < 6) lblend(x, y, HEX(0x000000), (1 - s / 6) * (1 - s / 6) * 0.35f); return; }   // where the flap was: the second colour shows through
        float qx = px - 2 * s * nx, qy = py - 2 * s * ny;
        bool flap = qx >= 0 && qy >= 0 && qx < W && qy < H; u32 q = 0;
        if (flap) { q = lsrc((int)qx, (int)qy); if (CA(q) < 8) flap = false; }
        if (flap) {
            float as = -s, sh = (0.7f + 0.3f * labE_smooth(0.f, 26.f, as)) * (as < 1.5f ? 1.12f : 1.f) * (0.97f + 0.05f * lfbm(x * 0.05f, y * 0.05f, 3));
            u32 back = c.variant == 0 ? lmix(paper, labE_flat(q), 0.2f) : labE_flat(q);
            lset(x, y, labE_scale(back, tmin(1.08f, sh)));
        } else {   // the flap's shadow on the picture beside it
            float ox = tmax(0.f, tmax(-qx, qx - W)), oy = tmax(0.f, tmax(-qy, qy - H)), dq = sqrtf(ox * ox + oy * oy), sw = 7.f;
            if (dq < sw) lset(x, y, labE_scale(lsrc(x, y), 1 - (1 - dq / sw) * 0.42f));
        }
    });
}

// ================================================================ 17. Starline ================================================================
static float labE_stX, labE_stY, labE_stR, labE_stNext; static bool labE_stHave; static int labE_stN;
static void labE_star(float x, float y, float R) {
    ldisc(x, y, R * 4.5f + 1, [&](int px, int py, float d) { lblend(px, py, HEX(0xD8E4FF), powf(1 - d, 2.6f) * 0.6f); });
    for (int k = 0; k < 4; k++) {
        float a = k * 1.5708f, len = R * 3.8f + 2;
        lline(x, y, x + cosf(a) * len, y + sinf(a) * len, [&](float fx, float fy, float t) { lblend((int)floorf(fx), (int)floorf(fy), HEX(0xFFFFFF), powf(1 - t, 1.5f) * 0.9f); });
    }
    lblendDot(x, y, R * 0.6f + 0.3f, HEX(0xFFFFFF), 1.f);
}
static const char* LABE_STARS[] = { "URSA MOUSE", "THE LADLE", "ORION'S SOCK", "THE BIG SPOON", "THE LOST REMOTE", "SAGITTARIUS JR", "THE SAUSAGE", "CANIS MINOR",
    "THE KETTLE", "THE GOOSE", "AUNT CAROL", "THE SPARE KEY", "PISCES (BADLY)", "THE SHOPPING CART", "THE WIFI SIGNAL" };
static void labE_stBegin(LabCtx&) { labE_stHave = false; labE_stNext = 0; labE_stN = 0; }
static void labE_stStep(LabCtx& c) {
    if (c.dist < labE_stNext) return;
    labE_stNext = c.dist + c.r * (2.f + 2.f * lrand());
    float x = c.x + lrands() * c.r * 0.8f, y = c.y + lrands() * c.r * 0.8f, R = 0.8f + lrand() * lrand() * c.r * 0.45f * (0.5f + c.str);
    if (labE_stHave) {
        float dx = x - labE_stX, dy = y - labE_stY, d = sqrtf(dx * dx + dy * dy);
        float t0 = (labE_stR * 1.5f + 3) / tmax(d, 1.f), t1 = 1 - (R * 1.5f + 3) / tmax(d, 1.f);
        if (t1 > t0) lpaintLine(labE_stX + dx * t0, labE_stY + dy * t0, labE_stX + dx * t1, labE_stY + dy * t1, 0.35f + c.r * 0.03f, 0.9f);
    }
    for (int k = 0; k < 3; k++) lblend((int)(c.x + lrands() * c.r * 1.6f), (int)(c.y + lrands() * c.r * 1.6f), HEX(0xFFFFFF), 0.3f + 0.5f * lrand());
    labE_star(x, y, R);
    labE_stX = x; labE_stY = y; labE_stR = R; labE_stHave = true; labE_stN++;
}
static void labE_stEnd(LabCtx& c) {
    if (labE_stN < 2) return;
    const char* nm = LABE_STARS[lrandi((int)(sizeof LABE_STARS / sizeof *LABE_STARS))];
    int sc = c.r >= 14 ? 2 : 1, w = labE_textW(nm, sc);
    float tx = labE_stX + labE_stR * 2 + 4, ty = labE_stY + labE_stR + 4;
    if (tx + w > c.W - 2) tx = labE_stX - w - labE_stR * 2 - 4;
    if (ty + 5 * sc > c.H - 2) ty = labE_stY - labE_stR - 4 - 5 * sc;
    labE_text(tx, ty, sc, nm, [&](int x, int y) { lblend(x, y, HEX(0xE8EEFF), 0.9f); });
}

// ================================================================ 18. Seahorse Valley ================================================================
static void labE_mandelStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 4 || b.h < 4) return;
    struct Spot { double x, y, w; int it; };
    static const Spot SP[] = { { -0.7453, 0.1127, 0.0065, 300 }, { -0.743643887037151, 0.131825904205330, 0.00012, 700 }, { -0.74529, 0.113075, 0.0009, 500 }, { -0.7463, 0.1102, 0.012, 260 } };
    int v = c.variant; Spot s = SP[v < 3 ? v : lrandi(4)];
    if (v == 3) { s.x += lrands() * s.w * 0.25; s.y += lrands() * s.w * 0.25; s.w *= 0.4 + lrand(); }
    int w = b.w, h = b.h, maxIt = s.it; std::vector<float> M((size_t)w * h);
    double pw = s.w / w; float mn = 1e9f, mxv = 0;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        double cr = s.x + (x - w * .5 + .5) * pw, ci = s.y + (y - h * .5 + .5) * pw, zr = 0, zi = 0; int it = 0;
        while (it < maxIt) { double r2 = zr * zr, i2 = zi * zi; if (r2 + i2 > 256) break; zi = 2 * zr * zi + ci; zr = r2 - i2 + cr; it++; }
        float mu = -1;
        if (it < maxIt) { double lz = log(zr * zr + zi * zi) * 0.5; mu = (float)(it + 1 - log(lz / log(2.0)) / log(2.0)); mu = tmax(mu, 1.f); mn = tmin(mn, mu); mxv = tmax(mxv, mu); }
        M[(size_t)y * w + x] = mu;
    }
    float lmn = logf(tmax(mn, 1.f)), lmx = logf(tmax(mxv, mn + 1.f)), cyc = 1.5f + c.str * 6.f;
    u32 c1 = withA(c.c1, 255), c2 = withA(c.c2, 255), deep = labE_scale(c1, 0.35f);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float mu = M[(size_t)y * w + x]; int X = b.x0 + x, Y = b.y0 + y;
        if (mu < 0) { lset(X, Y, deep); continue; }
        float lm = logf(mu), t = (lm - lmn) / tmax(1e-3f, lmx - lmn), al = lclampf(t * 1.7f - 0.05f, 0, 1);
        float p = 0.5f - 0.5f * cosf(lm * cyc * 6.2831853f);
        u32 col = lmix(c2, c1, p); col = lmix(col, HEX(0xFFFFFF), powf(t, 6.f) * 0.6f);
        lset(X, Y, lmix(labE_flat(lsrc(X, Y)), col, al));
    }
}

// ================================================================ 19. Desktop ================================================================
static void labE_titleBar(int x0, int y0, int x1, int th, int sc, const char* title, u32 tc, int nbtn) {
    u32 lite = lmix(tc, HEX(0xFFFFFF), 0.55f);
    for (int x = x0; x <= x1; x++) labE_fill(x, y0, x, y0 + th - 1, lmix(tc, lite, (float)(x - x0) / tmax(1, x1 - x0)));
    int bs = th - 4, bx = x1 - 2 - bs, by = y0 + 2;
    int textMax = (bx - (nbtn - 1) * (bs + 2) - 4 - (x0 + 4)) / (4 * sc);
    std::string t = title; if ((int)t.size() > textMax) t = t.substr(0, tmax(0, textMax));
    labE_textCol(x0 + 4, y0 + (th - 5 * sc) / 2, sc, t.c_str(), HEX(0xFFFFFF));
    auto thick = [&](float ax, float ay, float bx2, float by2) { lline(ax, ay, bx2, by2, [&](float x, float y, float) { lset((int)x, (int)y, HEX(0x000000)); lset((int)x + 1, (int)y, HEX(0x000000)); }); };
    for (int k = 0; k < nbtn; k++) {
        int kind = k == 0 ? 2 : k == 1 ? 1 : 0, xx = bx - (k == 0 ? 0 : k * (bs + 1) + 1);
        if (xx < x0 + 4) break;
        labE_fill(xx, by, xx + bs, by + bs - 1, HEX(0xC0C0C0)); labE_frame(xx, by, xx + bs, by + bs - 1, HEX(0xFFFFFF), HEX(0x000000));
        labE_frame(xx + 1, by + 1, xx + bs - 1, by + bs - 2, HEX(0xDFDFDF), HEX(0x808080));
        int g = tmax(2, bs / 4), gx0 = xx + g, gx1 = xx + bs - g, gy0 = by + g - 1, gy1 = by + bs - g - 1;
        if (kind == 2) { thick((float)gx0, (float)gy0, (float)gx1 - 1, (float)gy1); thick((float)gx1 - 1, (float)gy0, (float)gx0, (float)gy1); }
        else if (kind == 1) { labE_frame(gx0, gy0, gx1, gy1, HEX(0x000000), HEX(0x000000)); labE_fill(gx0, gy0 + 1, gx1, gy0 + 1, HEX(0x000000)); }
        else labE_fill(gx0, gy1 - 1, gx1 - 2, gy1, HEX(0x000000));
    }
}
static void labE_arrow(int cx, int cy, int dir, int n) {   // a small black triangle: 0 up 1 down 2 left 3 right
    for (int k = 0; k < n; k++) for (int j = -k; j <= k; j++) {
        int a = (dir == 0 || dir == 2) ? k - n / 2 : n / 2 - k;
        if (dir < 2) lset(cx + j, cy + a, HEX(0x000000)); else lset(cx + a, cy + j, HEX(0x000000));
    }
}
static void labE_scrollBtn(int x0, int y0, int sz, int dir) { labE_fill(x0, y0, x0 + sz - 1, y0 + sz - 1, HEX(0xC0C0C0)); labE_bevel(x0, y0, x0 + sz - 1, y0 + sz - 1, true); labE_arrow(x0 + sz / 2, y0 + sz / 2, dir, tmax(2, sz / 4)); }
static const char* LABE_ERRS[] = { "THIS PICTURE HAS PERFORMED AN ILLEGAL OPERATION AND WILL BE SHUT DOWN.", "NOT ENOUGH CRAYONS TO COMPLETE THIS OPERATION.",
    "THE PIXEL YOU CLICKED IS NOT RESPONDING.", "TASK FAILED SUCCESSFULLY.", "ARE YOU SURE YOU WANT TO PAINT HERE?", "KEYBOARD NOT FOUND. PRESS F1 TO CONTINUE.",
    "THE COLOUR BLUE COULD NOT BE FOUND. USE BLUE INSTEAD?", "AN ERROR OCCURRED WHILE DISPLAYING THE PREVIOUS ERROR." };
static const char* LABE_TITLES[] = { "UNTITLED - PAINT", "MY PICTURE.BMP", "README.TXT", "MY COMPUTER", "HOLIDAY_FINAL2.BMP", "DESKTOP", "C:\\WINDOWS" };
static void labE_deskStep(LabCtx& c) {
    labE_Box b = labE_box(c); if (b.w < 30 || b.h < 24) return;
    int v = c.variant; u32 sd = c.seed;
    int sc = (b.w >= 280 && b.h >= 200) ? 2 : 1, th = 5 * sc + 6;
    u32 tc = withA(c.c1, 255), face = HEX(0xC0C0C0);
    if (v == 2) {   // overclocked: the blue screen, with the picture glitching through
        labE_fill(b.x0, b.y0, b.x1, b.y1, HEX(0x0000AA));
        int tsc = lclampi(b.w / 130, 1, 3), maxc = (b.w - 8 * tsc) / (4 * tsc), y = b.y0 + 5 * tsc;
        const char* head = " GQPAINT ";
        int hw = labE_textW(head, tsc), hx = b.x0 + (b.w - hw) / 2;
        labE_fill(hx - tsc, y - tsc, hx + hw + tsc - 1, y + 6 * tsc - 1, HEX(0xAAAAAA)); labE_textCol(hx, y, tsc, head, HEX(0x0000AA)); y += 10 * tsc;
        char msg[200]; snprintf(msg, sizeof msg, "A FATAL EXCEPTION 0E HAS OCCURRED AT 0028:C%04X1E36. THE CPU WAS OVERCLOCKED TO %d.%d GHZ AND IS NOW SOUP.", (unsigned)(sd & 0xFFFF), 6 + (int)(sd % 4), (int)(sd / 4 % 10));
        const char* paras[3] = { msg, "* PRESS ANY KEY TO TERMINATE THE CURRENT APPLICATION.", "PRESS ANY KEY TO CONTINUE _" };
        for (int p = 0; p < 3; p++) {
            for (auto& ln : labE_wrap(paras[p], maxc)) { if (y + 5 * tsc > b.y1 - 2) break; labE_textCol(p == 2 ? b.x0 + (b.w - labE_textW(ln.c_str(), tsc)) / 2 : b.x0 + 4 * tsc, y, tsc, ln.c_str(), HEX(0xFFFFFF)); y += 7 * tsc; }
            y += 5 * tsc;
        }
        int nb = 2 + (int)(c.str * 9); std::vector<u32> row(b.w);
        for (int k = 0; k < nb; k++) {
            int by0 = b.y0 + lrandi(b.h), bh = 1 + lrandi(tmax(2, b.h / 14)), sh = (int)(lrands() * b.w * 0.3f), xa = b.x0 + lrandi(b.w), xb = tmin(b.x1, xa + b.w / 4 + lrandi(b.w));
            bool leak = lrand() < 0.5f;
            for (int y2 = by0; y2 < tmin(b.y1 + 1, by0 + bh); y2++) {
                for (int x = b.x0; x <= b.x1; x++) row[x - b.x0] = lget(x, y2);
                for (int x = xa; x <= xb; x++) {
                    auto rd = [&](int xx) { return leak ? labE_flat(lsrc(xx, y2)) : row[lclampi(xx - b.x0, 0, b.w - 1)]; };
                    u32 r = rd(x - sh - 3), g = rd(x - sh), bl = rd(x - sh + 3);
                    lset(x, y2, lrgb(CR(r), CG(g), CB(bl)));
                }
            }
        }
        return;
    }
    // the window frame
    labE_fill(b.x0, b.y0, b.x1, b.y1, face); labE_bevel(b.x0, b.y0, b.x1, b.y1, true);
    if (v == 0) {
        labE_titleBar(b.x0 + 3, b.y0 + 3, b.x1 - 3, th, sc, LABE_TITLES[sd % (sizeof LABE_TITLES / sizeof *LABE_TITLES)], tc, 3);
        int my0 = b.y0 + 3 + th + 1, mh = 5 * sc + 6;
        const char* menu[4] = { "FILE", "EDIT", "VIEW", "HELP" }; int mx = b.x0 + 8;
        for (auto m : menu) {
            int mw = labE_textW(m, sc); if (mx + mw > b.x1 - 4) break;
            labE_textCol(mx, my0 + (mh - 5 * sc) / 2, sc, m, HEX(0x000000));
            labE_fill(mx, my0 + (mh + 5 * sc) / 2 + 1, mx + 3 * sc - 1, my0 + (mh + 5 * sc) / 2 + sc, HEX(0x000000));
            mx += mw + 5 * sc + 4;
        }
        int cx0 = b.x0 + 3, cy0 = my0 + mh + 1, cx1 = b.x1 - 3, cy1 = b.y1 - 3;
        if (cy1 - cy0 < 12) return;
        labE_bevel(cx0, cy0, cx1, cy1, false);
        int ix0 = cx0 + 2, iy0 = cy0 + 2, ix1 = cx1 - 2, iy1 = cy1 - 2;
        lbox(ix0, iy0, ix1, iy1, [&](int x, int y) { lcopy(x, y, x, y); });   // the picture stays inside the window
        int sb = tmax(9, 7 * sc + 4);
        if (ix1 - ix0 > sb * 4 && iy1 - iy0 > sb * 4) {
            int vx = ix1 - sb + 1, hy = iy1 - sb + 1;
            lbox(vx, iy0, ix1, hy - 1, [&](int x, int y) { lset(x, y, ((x + y) & 1) ? HEX(0xFFFFFF) : face); });
            lbox(ix0, hy, vx - 1, iy1, [&](int x, int y) { lset(x, y, ((x + y) & 1) ? HEX(0xFFFFFF) : face); });
            labE_fill(vx, hy, ix1, iy1, face);
            labE_scrollBtn(vx, iy0, sb, 0); labE_scrollBtn(vx, hy - sb, sb, 1); labE_scrollBtn(ix0, hy, sb, 2); labE_scrollBtn(vx - sb, hy, sb, 3);
            int tlen = tmax(sb, (hy - iy0 - 2 * sb) / 3), tpos = iy0 + sb + lrandi(tmax(1, hy - iy0 - 2 * sb - tlen));
            labE_fill(vx, tpos, ix1, tpos + tlen - 1, face); labE_bevel(vx, tpos, ix1, tpos + tlen - 1, true);
            int hlen = tmax(sb, (vx - ix0 - 2 * sb) / 3), hpos = ix0 + sb + lrandi(tmax(1, vx - ix0 - 2 * sb - hlen));
            labE_fill(hpos, hy, hpos + hlen - 1, iy1, face); labE_bevel(hpos, hy, hpos + hlen - 1, iy1, true);
        }
    } else {   // an error dialog
        labE_titleBar(b.x0 + 3, b.y0 + 3, b.x1 - 3, th, sc, "ERROR", tc, 1);
        int top = b.y0 + 3 + th + 4 * sc, ir = 6 * sc + 1, ix = b.x0 + 8 * sc + ir, iy = top + ir + 2;
        lblendDot(ix + 1.f, iy + 1.f, (float)ir, HEX(0x000000), 0.5f); lblendDot((float)ix, (float)iy, (float)ir, HEX(0xFF0000), 1.f);
        float g = ir * 0.45f;
        for (int k = -sc; k <= sc; k++) {
            lline(ix - g + k * .5f, iy - g, ix + g + k * .5f, iy + g, [&](float x, float y, float) { lset((int)x, (int)y, HEX(0xFFFFFF)); });
            lline(ix + g + k * .5f, iy - g, ix - g + k * .5f, iy + g, [&](float x, float y, float) { lset((int)x, (int)y, HEX(0xFFFFFF)); });
        }
        int tx = ix + ir + 6 * sc, maxc = (b.x1 - 6 * sc - tx) / (4 * sc), y = top + 2;
        int bh = 5 * sc + 10, bw = tmin(b.w - 10, 26 * sc + 10), by = b.y1 - 5 - bh - 2 * sc, bx = b.x0 + (b.w - bw) / 2;
        for (auto& ln : labE_wrap(LABE_ERRS[sd % (sizeof LABE_ERRS / sizeof *LABE_ERRS)], maxc)) { if (y + 5 * sc > by - 3) break; labE_textCol(tx, y, sc, ln.c_str(), HEX(0x000000)); y += 7 * sc; }
        if (by > top + 2 * ir) {
            labE_frame(bx - 1, by - 1, bx + bw, by + bh, HEX(0x000000), HEX(0x000000)); labE_bevel(bx, by, bx + bw - 1, by + bh - 1, true);
            labE_textCol(bx + (bw - labE_textW("OK", sc)) / 2, by + (bh - 5 * sc) / 2, sc, "OK", HEX(0x000000));
            for (int x = bx + 3; x < bx + bw - 3; x += 2) { lset(x, by + 3, HEX(0x000000)); lset(x, by + bh - 4, HEX(0x000000)); }   // focus rectangle
            for (int y2 = by + 3; y2 < by + bh - 3; y2 += 2) { lset(bx + 3, y2, HEX(0x000000)); lset(bx + bw - 4, y2, HEX(0x000000)); }
        }
    }
}

// ================================================================ 20. Wordweight ================================================================
struct labE_Blk { char ch; float x, rest, ang, t0; };
static labE_Blk labE_blk[16]; static int labE_nb = 0; static float labE_wwT = 0, labE_wwStart = 0, labE_wwS = 22;
static int labE_wx0, labE_wy0, labE_wx1, labE_wy1; static bool labE_wHave = false;
static const char* LABE_WORDS[] = { "LIFT", "STACK", "HEAVY", "BRICK", "WOBBLE", "TOWER", "OOPS", "PIXEL", "GRAVITY", "CLIMB", "LEVERAGE", "TEETER", "BALANCE", "TIMBER", "HOIST", "PAINT", "WEIGHT" };
static void labE_drawBlock(float cx, float cy, float s, float ang, char ch, u32 txt) {
    float ca = cosf(ang), sa = sinf(ang), hs = s * 0.5f, ext = hs * 1.42f + 1, bev = tmax(1.f, s * 0.12f), ol = tmax(1.f, s * 0.06f);
    int rows[5]; bool g = labE_glyph(ch, rows); int ls = tmax(1, (int)(s * 0.62f / 5)); float gw = 3.f * ls, gh = 5.f * ls;
    lbox((int)floorf(cx - ext), (int)floorf(cy - ext), (int)ceilf(cx + ext), (int)ceilf(cy + ext), [&](int x, int y) {
        float dx = x + .5f - cx, dy = y + .5f - cy, u = dx * ca + dy * sa, v = -dx * sa + dy * ca, e = hs - tmax(fabsf(u), fabsf(v));
        if (e < -0.5f) return;
        float cov = lclampf(e + 0.5f, 0, 1);
        if (e < ol) { lblend(x, y, HEX(0x000000), cov); return; }
        lpaint(x, y, 1.f);
        if (hs + v < bev + ol || hs + u < bev + ol) lblend(x, y, HEX(0xFFFFFF), 0.3f); else if (hs - v < bev + ol || hs - u < bev + ol) lblend(x, y, HEX(0x000000), 0.28f);
        int gx = (int)floorf((u + gw / 2) / ls), gy = (int)floorf((v + gh / 2) / ls);
        if (g && gx >= 0 && gx < 3 && gy >= 0 && gy < 5 && (rows[gy] >> (2 - gx) & 1)) lset(x, y, txt);
    });
}
static void labE_wwBegin(LabCtx& c) {
    const char* w = LABE_WORDS[lrandi((int)(sizeof LABE_WORDS / sizeof *LABE_WORDS))];
    labE_nb = tmin(16, (int)strlen(w)); labE_wwT = 0; labE_wHave = false;
    float s = tmax(8.f, c.size), lean = 0, drift = lrands() * 0.08f;
    if (c.variant == 0 && s * labE_nb > c.y - 2) s = tmax(8.f, (c.y - 2) / labE_nb);   // a tower that would leave the top gets lighter blocks
    labE_wwS = s;
    for (int i = 0; i < labE_nb; i++) {
        labE_Blk& k = labE_blk[i]; k.ch = w[i];
        if (c.variant == 0) {   // a wobbly tower
            lean += (drift + lrands() * 0.16f) * s * (0.4f + c.str * 1.2f);
            k.ch = w[labE_nb - 1 - i];   // the last letter lands first, so the word reads downward
            k.x = c.x + lean; k.rest = c.y - s * (i + 0.5f); k.ang = lrands() * 0.08f * (0.3f + c.str) + lean / (s * 10.f); k.t0 = i * 0.2f;
        } else {   // a row, like the word reads
            k.x = c.x + (i - (labE_nb - 1) * .5f) * s * 1.05f; k.rest = c.y - s * 0.5f; k.ang = lrands() * 0.14f * c.str; k.t0 = i * 0.12f;
        }
    }
    labE_wwStart = -s * 1.2f;
}
static void labE_wwDraw(LabCtx& c, float T, bool final) {
    float s = labE_wwS, g = 2600.f;
    if (labE_wHave) lbox(labE_wx0, labE_wy0, labE_wx1, labE_wy1, [&](int x, int y) { lcopy(x, y, x, y); });
    int x0 = 1 << 30, y0 = 1 << 30, x1 = -(1 << 30), y1 = -(1 << 30);
    u32 txt = lluma(c.c1) < 140 ? HEX(0xFFFFFF) : HEX(0x101010);
    for (int i = 0; i < labE_nb; i++) {
        labE_Blk& k = labE_blk[i]; float lt = T - k.t0; if (lt < 0 && !final) continue;
        float start = tmin(labE_wwStart, k.rest - s * 3), fall = sqrtf(2 * (k.rest - start) / g), y, ang = k.ang;
        if (final || lt >= fall) { float tl = final ? 9.f : lt - fall; y = k.rest - fabsf(sinf(tl * 22.f)) * expf(-tl * 10.f) * s * 0.3f; }
        else { y = start + 0.5f * g * lt * lt; ang = k.ang + (1 - lt / fall) * 0.4f * ((i & 1) ? 1 : -1); }
        labE_drawBlock(k.x, y, s, ang, k.ch, txt);
        float e = s * 0.75f + 2; x0 = tmin(x0, (int)(k.x - e)); x1 = tmax(x1, (int)(k.x + e)); y0 = tmin(y0, (int)(y - e)); y1 = tmax(y1, (int)(y + e));
    }
    labE_wHave = x1 >= x0; labE_wx0 = x0; labE_wy0 = y0; labE_wx1 = x1; labE_wy1 = y1;
}
static void labE_wwStep(LabCtx& c) {
    if (c.step > 0) labE_wwT += c.dt;
    labE_wwDraw(c, labE_wwT, false);
    if (labE_nb > 0 && labE_wwT > labE_blk[labE_nb - 1].t0 + 0.9f) c.done = true;
}
static void labE_wwEnd(LabCtx& c) { labE_wwDraw(c, 99.f, true); }

// ================================================================ the table ================================================================
static const LabTool LAB_TOOLS_E[] = {
    { "VHS Zone", "Drag a box to turn it into worn videotape: tracking error, smeared colour, head-switch noise and an on-screen display. Strength sets how worn.",
      "f1,3,14,10,k r1,3,14,10,g f3,5,10,4,G O5,7,2,w O10,7,2,w p5,7,k p10,7,k f5,11,6,2,g", LK_BOX, 0, nullptr, labE_vhsStep, nullptr, "Tracking|Pause|Rewind", 0 },
    { "Fax Machine", "Drag a box to fax it from 1994: tilted, black and white, dirty streaks and a header line. Photocopy x9 copies a copy of a copy nine times.",
      "f3,1,10,9,w r3,1,10,9,k l5,3,10,3,k l5,5,11,5,g l5,7,9,7,k f1,9,14,6,G r1,9,14,6,k l3,12,12,12,k p12,11,e", LK_BOX, 0, nullptr, labE_faxStep, nullptr, "Fax|Photocopy x9", 0 },
    { "Notepad Rot", "Brush to corrupt the picture as if you'd opened it in Notepad and saved it: bytes slip, rows repeat, colours swap channels. Strength sets how much breaks.",
      PAGE "f4,6,6,1,k f5,8,5,1,r f4,10,3,1,c f8,10,3,1,m f4,12,6,1,e", LK_BRUSH, 0, nullptr, labE_rotStep, nullptr, nullptr, 40 },
    { "Surveillance", "Drag a box to put it on camera: CCTV with a timestamp, a night-time trail cam, a thermal camera with a temperature, or night vision.",
      "f3,4,10,6,G r3,4,10,6,k f13,5,2,4,k O6,7,2,n l8,10,8,13,k l5,14,11,14,k p11,6,r", LK_BOX, 0, nullptr, labE_survStep, nullptr, "CCTV|Trail Cam|Thermal|Night Vision", 0 },
    { "Censor", "Drag a box to censor it: a pixel mosaic (strength sets the block size), a CENSORED bar in your paint, or a heavy blur.",
      "O8,8,6,s o8,8,6,k f0,5,16,4,k l6,12,10,12,R p4,10,R p11,10,R", LK_BOX, 0, nullptr, labE_censorStep, nullptr, "Mosaic|Bar|Blur", 0 },
    { "Googly Eyes", "Click to stick on a googly eye, a pair, or a swarm; the pupils fall wherever they like. Size sets the eye size.",
      "O4,9,3,w o4,9,3,k O11,8,4,w o11,8,4,k O4,11,1,k O12,6,2,k p10,6,w", LK_CLICK, 0, nullptr, labE_eyesStep, nullptr, "One|Pair|Swarm", 36 },
    { "Subtitles", "Click to add a subtitle line centred on the click, a different one each time. Size sets the text size; the last style writes in your paint.",
      "f0,2,16,12,C r0,2,16,12,k f1,9,14,4,n l3,10,12,10,w l5,12,10,12,y", LK_CLICK, 0, nullptr, labE_subStep, nullptr, "Film|Caption|Yellow|Your Paint", 20 },
    { "Teletext", "Brush to turn the picture into teletext mosaic blocks: 2x3 cells in the eight broadcast colours. Size sets the cell size too.",
      "f1,1,14,14,k f2,2,2,3,r f4,2,2,3,r f2,5,2,3,y f7,2,2,3,c f9,5,2,3,c f11,2,2,3,e f13,5,2,3,e f2,9,4,3,b f8,9,2,3,m f11,9,3,3,w f2,13,12,1,y", LK_BRUSH, 0, nullptr, labE_ttStep, nullptr, "Graphics|Separated", 36 },
    { "Craft Fair", "Brush to make the picture by hand: cross stitch on aida cloth, ironed fuse beads, or knitting. Strength sets the stitch size.",
      "f1,1,14,14,s l2,2,6,6,r l6,2,2,6,r l7,2,11,6,b l11,2,7,6,b l2,7,6,11,e l6,7,2,11,e l7,7,11,11,r l11,7,7,11,r o13,13,2,m", LK_BRUSH, 0, nullptr, labE_craftStep, nullptr, "Cross Stitch|Fuse Beads|Knit", 40 },
    { "Jigsaw Piece", "Click to lift one jigsaw piece out of the picture: it tilts up with a shadow, leaving its slot empty. Size sets the piece size.",
      "O6,3,2,y O12,8,2,y o6,3,2,k o12,8,2,k f2,4,9,9,y r2,4,9,9,k f5,4,3,1,y f10,7,1,3,y E4,8,7,12,k", LK_CLICK, 0, nullptr, labE_jigStep, nullptr, nullptr, 48 },
    { "Slide Puzzle", "Drag a box to cut it into a shuffled sliding-tile puzzle with one empty slot. It's always solvable.",
      "f1,1,14,14,g f2,2,4,4,y f7,2,4,4,c f12,2,3,4,e f2,7,4,4,m f7,7,4,4,o f2,12,4,3,b f7,12,4,3,r f12,7,3,4,s r1,1,14,14,k", LK_BOX, 0, nullptr, labE_slideStep, nullptr, "3x3|4x4|5x5|8x8", 0 },
    { "Deep Fryer", "Hold over the picture to cook it; the longer you hold, the more it's done. Deep fry, toast or microwave (hot spots bubble, cold spots stay frozen). Strength sets the heat.",
      "f2,7,12,7,G r2,7,12,7,k f3,9,10,4,o l14,9,15,9,k Q4,6,5,4,4,2,g Q8,6,9,4,8,2,g Q12,6,13,4,12,2,g p6,10,y p10,11,y", LK_HOLD, 0, labE_fryBegin, labE_fryStep, labE_fryEnd, "Deep Fry|Toast|Microwave", 50 },
    { "Wanted Poster", "Drag a box to make it a poster of itself: an old west WANTED poster, a MISSING poster or a LOST CAT flyer with tear-off phone numbers.",
      "f2,1,12,14,s r2,1,12,14,B f4,2,8,2,B f4,5,8,6,Y r4,5,8,6,B f4,12,8,1,B p3,2,k p12,2,k", LK_BOX, 0, nullptr, labE_posterStep, nullptr, "Wanted|Missing|Lost Cat", 0 },
    { "Polaroid", "Drag a box to make it a photo: an instant photo with a caption in your paint, a strip of film, or a slide in its mount.",
      "f2,1,12,14,w r2,1,12,14,k f4,3,8,8,c f4,8,8,3,e O9,5,1,y l5,12,10,12,b", LK_BOX, 0, nullptr, labE_polaStep, nullptr, "Instant|Film Strip|Slide", 0 },
    { "Lighthouse", "Drag from the lamp to where the beam should reach. It sweeps back and forth and bleaches, then scorches, whatever it lingers on. Strength sets the beam width and heat.",
      "t7,4,15,1,15,8,y f2,6,4,9,w r2,6,4,9,k f3,9,2,2,r f3,13,2,2,r f1,3,6,3,y r1,3,6,3,k f2,1,4,2,R", LK_LINE, 2.6f, labE_lhBegin, labE_lhStep, labE_lhEnd, nullptr, 16 },
    { "Crease", "Drag a line to fold the picture over it like paper: the flap shows its back, shaded into the crease. Right-click folds the other side.",
      "f1,1,14,14,w r1,1,14,14,k t15,1,15,15,1,15,G P15,1,15,15,1,15,k t1,15,15,1,8,8,s l1,15,15,1,k", LK_LINE, 0, nullptr, labE_creaseStep, nullptr, "Paper|See-through", 0 },
    { "Starline", "Brush across the picture to draw a constellation: stars joined by lines in your paint, and it gets a name when you let go.",
      "f0,0,16,16,n l3,12,7,8,c l7,8,12,10,c l12,10,13,3,c O3,12,1,w O7,8,1,w O12,10,1,w O13,3,1,w p13,1,y p1,4,w p9,14,w", LK_BRUSH, 0, labE_stBegin, labE_stStep, labE_stEnd, nullptr, 22 },
    { "Seahorse Valley", "Drag a box to paint a zoom into the Mandelbrot set's seahorse valley in your two colours; the picture shows through far from the edge. Strength sets the colour bands.",
      "f1,1,14,14,n O9,8,4,k O5,8,2,k O4,4,1,k O4,12,1,k l13,8,15,8,y o9,8,5,c", LK_BOX, 0, nullptr, labE_mandelStep, nullptr, "Valley|Spiral|Feather|Random", 0 },
    { "Desktop", "Drag a box to turn it into a retro window (title bar in your colour, menu, scroll bars), an error message box, or an overclocked bluescreen.",
      "f1,2,14,12,G r1,2,14,12,k f2,3,12,3,n f11,4,2,1,w f3,7,10,6,w r3,7,10,6,g", LK_BOX, 0, nullptr, labE_deskStep, nullptr, "Window|Error|Bluescreen", 0 },
    { "Wordweight", "Click and a random word drops in as heavy letter blocks in your paint, stacking into a wobbly tower (or landing in a row). Size sets the block size, strength the wobble.",
      "f5,1,6,6,y r5,1,6,6,k f1,8,6,7,r r1,8,6,7,k f8,8,6,7,b r8,8,6,7,k l7,3,8,3,k l3,10,4,12,w l10,10,11,12,w", LK_CLICK, 3.5f, labE_wwBegin, labE_wwStep, labE_wwEnd, "Tower|Row", 22 },
};
