// xmode.h - whole pixel drawing, small letters and small tunes for the phone, keygen, text mode, teletext and cursor walls (their table is in xtable.h). Included by gen.h.
#pragma once

// ------------------------------------------------------------------ whole pixels only. 0 is transparent, everything else 0xFFrrggbb.
struct Px {
    int w = 0, h = 0; std::vector<u32> p; Px() {} Px(int W, int H, u32 c = 0) : w(W), h(H), p((size_t)W * H, c ? c | 0xFF000000u : 0) {}
    bool in(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; } u32 at(int x, int y) const { return in(x, y) ? p[(size_t)y * w + x] : 0; } void set(int x, int y, u32 c) { if (in(x, y)) p[(size_t)y * w + x] = c | 0xFF000000u; } void cut(int x, int y) { if (in(x, y)) p[(size_t)y * w + x] = 0; }
    void box(int x, int y, int W, int H, u32 c) { for (int j = std::max(0, y); j < std::min(h, y + H); j++) for (int i = std::max(0, x); i < std::min(w, x + W); i++) p[(size_t)j * w + i] = c | 0xFF000000u; }
    void rim(int x, int y, int W, int H, u32 c) { box(x, y, W, 1, c); box(x, y + H - 1, W, 1, c); box(x, y, 1, H, c); box(x + W - 1, y, 1, H, c); }
    void line(int x0, int y0, int x1, int y1, u32 c) { int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy; for (int g = 0; g < 4000; g++) { set(x0, y0, c); if (x0 == x1 && y0 == y1) break; int q = 2 * e; if (q >= dy) { e += dy; x0 += sx; } if (q <= dx) { e += dx; y0 += sy; } } }
    void disc(float cx, float cy, float r, u32 c, bool ring = false) { auto hit = [&](int x, int y) { float a = x - cx, b = y - cy; return a * a + b * b <= r * r; }; for (int y = (int)(cy - r) - 1; y <= cy + r + 1; y++) for (int x = (int)(cx - r) - 1; x <= cx + r + 1; x++) if (hit(x, y) && (!ring || !hit(x - 1, y) || !hit(x + 1, y) || !hit(x, y - 1) || !hit(x, y + 1))) set(x, y, c); }
    void put(const Px& q, int x, int y, bool flip = false) { for (int j = 0; j < q.h; j++) for (int i = 0; i < q.w; i++) if (u32 c = q.p[(size_t)j * q.w + (flip ? q.w - 1 - i : i)]) set(x + i, y + j, c); }
    void bevel(int x, int y, int W, int H, u32 hi, u32 lo) { box(x, y, W, 1, hi); box(x, y, 1, H, hi); box(x, y + H - 1, W, 1, lo); box(x + W - 1, y, 1, H, lo); }
    Px big(int k) const { Px o(w * k, h * k); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.p[(size_t)y * o.w + x] = p[(size_t)(y / k) * w + x / k]; return o; }
    Px trim() const { int x0 = w, y0 = h, x1 = -1, y1 = -1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (p[(size_t)y * w + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } if (x1 < 0) return Px(1, 1); Px o(x1 - x0 + 1, y1 - y0 + 1); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.p[(size_t)y * o.w + x] = p[(size_t)(y + y0) * w + x + x0]; return o; }
};
static u32 pxC(C4 c) { c = satc(c); return 0xFF000000u | (u32)(c.r * 255 + .5f) << 16 | (u32)(c.g * 255 + .5f) << 8 | (u32)(c.b * 255 + .5f); }
static u32 pxMix(u32 a, u32 b, float t) { return pxC(mixc(hex(a & 0xFFFFFF), hex(b & 0xFFFFFF), sat(t))); }
static int pxLum(u32 c) { return (int)((c >> 16 & 255) * 30 + (c >> 8 & 255) * 59 + (c & 255) * 11) / 100; }
static u32 pxOn(u32 bg, u32 lt = 0xFFFFFF, u32 dk = 0) { return pxLum(bg) > 128 ? dk : lt; }
static bool bayer(int x, int y, float v) { return v * 64 > BAYER[y & 7][x & 7] + .5f; }   // should this pixel of a v-gray be on?
// a value in 0..1 through a few steps with an ordered dither between neighbors
static int stepAt(float v, int n, int x, int y) { v = sat(v) * (n - 1); int i = (int)v; return std::min(n - 1, i + (bayer(x, y, v - i) ? 1 : 0)); }

// ------------------------------------------------------------------ 5 x 9 letters, one base-32 digit per row; phones, teletext and small print
static const char* const F5[95] = { "000000000", "444440400", "AAA000000", "AAVAVAA00", "4FKE5U400", "OP248J300", "8KK8LID00", "444000000", "248884200", "842224800", "4LE4EL400", "044V44000", "000004480", "000E00000", "000000400", "01248G000",
    "4AHHHA400", "4C4444E00", "EH168GV00", "V1261HE00", "26AIV2200", "VGU11HE00", "68GUHHE00", "V12488800", "EHHEHHE00", "EHHF12C00", "004000400", "004004480", "248G84200", "00V0V0000", "842124800", "EH2440400",
    "EHNLNGE00", "4AHHVHH00", "UHHUHHU00", "EHGGGHE00", "UHHHHHU00", "VGGUGGV00", "VGGUGGG00", "EHGGJHF00", "HHHVHHH00", "E44444E00", "11111HE00", "HIKOKIH00", "GGGGGGV00", "HRLLHHH00", "HHPLJHH00", "EHHHHHE00", "UHHUGGG00", "EHHHLID00", "UHHUKIH00", "EHGE1HE00", "V44444400", "HHHHHHE00", "HHHAA4400", "HHHLLLA00", "HHA4AHH00", "HHA444400", "V1248GV00", "E88888E00", "0G8421000", "E22222E00", "4AH000000", "0000000V0",
    "840000000", "00E1FHF00", "GGUHHHU00", "00FGGGF00", "11FHHHF00", "00EHVGE00", "244E44400", "00FHHHF1E", "GGUHHHH00", "40C444E00", "404444448", "889ACA900", "C44444E00", "00QLLLL00", "00UHHHH00", "00EHHHE00", "00UHHHUGG", "00FHHHF11", "00BC88800", "00FGE1U00", "44E444200", "00HHHHF00", "00HHAA400", "00HHLLA00", "00HA4AH00", "00HHHHF1E", "00V248V00", "244844200", "444444400", "842428800", "008L20000" };
static int f5row(char ch, int y) { if (ch < 32 || ch > 126 || y < 0 || y > 8) return 0; char c = F5[ch - 32][y]; return c <= '9' ? c - '0' : c - 'A' + 10; }
static void f5span(char ch, int& a, int& b) { int m = 0; for (int y = 0; y < 9; y++) m |= f5row(ch, y); a = 0; b = 2; if (!m) return; while (!(m >> (4 - a) & 1)) a++; b = 4; while (!(m >> (4 - b) & 1)) b--; }
static int w5(const std::string& s, bool bold = false) { int n = 0; for (char c : s) { int a, b; f5span(c, a, b); n += b - a + 2 + bold; } return std::max(0, n - 1); }
static int text5(Px& p, int x, int y, const std::string& s, u32 c, bool bold = false, int k = 1) { for (char ch : s) { int a, b; f5span(ch, a, b); for (int j = 0; j < 9; j++) { int m = f5row(ch, j); for (int i = a; i <= b; i++) if (m >> (4 - i) & 1) p.box(x + (i - a) * k, y + j * k, k * (1 + bold), k, c); } x += (b - a + 2 + bold) * k; } return x; }
static void text5c(Px& p, int cx, int y, const std::string& s, u32 c, bool bold = false, int k = 1) { text5(p, cx - w5(s, bold) * k / 2, y, s, c, bold, k); }
static std::string fit5(std::string s, int w, bool bold = false) { while (s.size() > 1 && w5(s, bold) > w) s.pop_back(); return trim(s); }
// 3 x 5 capitals, one octal digit per row
static const char* const F3[64] = { "00000", "22202", "55000", "57575", "36236", "51245", "25256", "22000", "12221", "42224", "05250", "02720", "00024", "00700", "00002", "11244", "75557", "26227", "71747", "71317", "55711", "74717", "74757", "71122", "75757", "75717", "02020", "02024", "12421", "07070", "42124", "71302", "75747", "25755", "65656", "34443", "65556", "74647", "74644", "34553", "55755", "72227", "11152", "55655", "44447", "57755", "65555", "25552", "65644", "25563", "65655", "34216", "72222", "55557", "55552", "55775", "55255", "55222", "71247", "64446", "44211", "31113", "25000", "00007" };
static int f3row(char ch, int y) { ch = (char)toupper((u8)ch); return ch < 32 || ch > 95 || y < 0 || y > 4 ? 0 : F3[ch - 32][y] - '0'; }
static int text3(Px& p, int x, int y, const std::string& s, u32 c) { for (char ch : s) { for (int j = 0; j < 5; j++) for (int i = 0; i < 3; i++) if (f3row(ch, j) >> (2 - i) & 1) p.set(x + i, y + j, c); x += 4; } return x; }
static int w3(const std::string& s) { return std::max(0, (int)s.size() * 4 - 1); }
// the hinted Windows fonts, one bit deep. y is the top of a capital, whatever the letters are.
static int textG(Px& p, int x, int y, const std::string& s, int face, int px, u32 c, int align = -1) {
    if (trim(s).empty()) return x; Small m = smallText(s, face, px), h = smallText("H" + s, face, px), a = smallText("H", face, px); int dy = 0; for (int j = 0; j < h.h; j++) { bool cap = false; for (int i = 0; i < a.w && i < h.w; i++) cap |= h.b[(size_t)j * h.w + i] != 0; if (cap) { dy = -j; break; } }
    int top = 0; { const int off = h.w - m.w; for (int j = 0; j < h.h; j++) { bool any_ = false; for (int i = std::max(0, off); i < h.w; i++) any_ |= h.b[(size_t)j * h.w + i] != 0; if (any_) { top = j; break; } } } int X = align < 0 ? x : align ? x - m.w : x - m.w / 2; for (int j = 0; j < m.h; j++) for (int i = 0; i < m.w; i++) if (m.b[(size_t)j * m.w + i]) p.set(X + i, y + dy + top + j, c); return X + m.w;
}
static int wG(const std::string& s, int face, int px) { return trim(s).empty() ? 0 : smallText(s, face, px).w; }
static std::string fitG(std::string s, int w, int face, int px) { while (s.size() > 1 && wG(s, face, px) > w) s.pop_back(); return trim(s); }

// ------------------------------------------------------------------ outline fonts and clip art, brought down to whole pixels
struct Mask { int w = 0, h = 0; std::vector<u8> m; Mask() {} Mask(int W, int H) : w(W), h(H), m((size_t)W * H, 0) {} bool at(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h && m[(size_t)y * w + x]; } };
static Mask wordMask(const std::string& s, int font, int w, int h, float stretch = 1.5f, int lines = 1) {   // centered in w x h, a pixel is on when the letter covers most of it
    Mask o(w, h); if (trim(s).empty() || w < 3 || h < 3) return o; const int S = 4; TextOpt q; q.stretch = stretch; q.lines = lines; Path p = textPath(s, clampv(font, 0, (int)g_fonts.size() - 1), 0, 0, (float)w * S, (float)h * S, q); Reg g = fillPath(p, M23(), w * S, h * S, 0, false); if (!g.ok()) return o;
    std::vector<u8> n((size_t)w * h, 0); for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) if (g.m[(size_t)y * g.w + x]) n[(size_t)((y + g.y0) / S) * w + (x + g.x0) / S]++; for (size_t i = 0; i < n.size(); i++) o.m[i] = n[i] >= 7; return o;
}
static Mask cropMask(const Mask& m) { int x0 = m.w, y0 = m.h, x1 = -1, y1 = -1; for (int y = 0; y < m.h; y++) for (int x = 0; x < m.w; x++) if (m.m[(size_t)y * m.w + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); } if (x1 < 0) return Mask(1, 1); Mask o(x1 - x0 + 1, y1 - y0 + 1); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.m[(size_t)y * o.w + x] = m.at(x + x0, y + y0); return o; }
static void maskPut(Px& p, const Mask& m, int x, int y, u32 c) { for (int j = 0; j < m.h; j++) for (int i = 0; i < m.w; i++) if (m.m[(size_t)j * m.w + i]) p.set(x + i, y + j, c); }
static const char* const LT_NAMES[] = { "phone letters", "bold phone letters", "tiny capitals", "tahoma", "verdana", "arial", "times", "comic sans", "courier", "stretched to fit", "any font" }; enum { LT_PHONE, LT_BOLD, LT_TINY, LT_TAHOMA, LT_VERDANA, LT_ARIAL, LT_TIMES, LT_COMIC, LT_COURIER, LT_BIG, LT_FONT, LT_COUNT }; static_assert(cnt(LT_NAMES) == LT_COUNT, "letters have no name");
// words centered in a box, as large as they fit in whole pixels
static void label(Px& p, int x, int y, int w, int h, std::string s, int style, int font, u32 c) {
    s = trim(s); if (s.empty() || w < 3 || h < 3) return; if (style >= LT_BIG) { Mask m = wordMask(s, style == LT_BIG ? std::max(0, fontId("arialblack")) : font, w, h, 1.9f); maskPut(p, m, x, y, c); return; }
    if (style == LT_TINY) { while (s.size() > 1 && w3(s) > w) s.pop_back(); const int k = std::max(1, std::min(w / std::max(1, w3(s)), h / 5)); Px q(w3(s) + 1, 5); text3(q, 0, 0, s, c); q = q.big(k); p.put(q, x + (w - w3(s) * k) / 2, y + (h - 5 * k) / 2); return; }
    if (style <= LT_BOLD) { bool b = style == LT_BOLD; if (b && w5(s, true) > w) b = false; if (w5(s, b) > w) { if (s.size() > 3 && w3(s) <= w) { label(p, x, y, w, h, s, LT_TINY, font, c); return; } s = fit5(s, w, b); } const int k = std::max(1, std::min(w / std::max(1, w5(s, b)), h / 7)); text5c(p, x + w / 2, y + std::max(0, (h - 7 * k) / 2), s, c, b, k); return; }
    static const int FACE[] = { 0, 0, 0, 1, 0, 2, 4, 5, 3 }; const int f = FACE[style]; for (int q = std::min(48, h * 3 / 2 + 1); q >= 8; q--) { Small m = smallText(s, f, q); if (m.w > w || m.h > h) continue; for (int j = 0; j < m.h; j++) for (int i = 0; i < m.w; i++) if (m.b[(size_t)j * m.w + i]) p.set(x + (w - m.w) / 2 + i, y + (h - m.h) / 2 + j, c); return; } label(p, x, y, w, h, s, LT_PHONE, font, c);
}
static std::vector<std::string> wrap5(const std::string& s, int w, int most) { std::vector<std::string> o; std::string c; for (auto& q : split(s, ' ')) { std::string n = c.empty() ? q : c + " " + q; if (!c.empty() && w5(n) > w) { o.push_back(c); c = q; } else c = n; } if (!c.empty()) o.push_back(c); if ((int)o.size() > most) o.resize(most); return o; }
static Px bgPx(int b, int w, int h, float t, const C4* pal, int seed) { Cv cv(w, h); drawBg(cv, 1, b, 0, 0, (float)w, (float)h, t, pal, seed); Px o(w, h); for (size_t i = 0; i < o.p.size(); i++) { C4 c = cv.p[i]; if (c.a > .5f) o.p[i] = pxC({ c.r / c.a, c.g / c.a, c.b / c.a, 1 }); } return o; }
static Px thingPx(int id, int n, float t = -1);   // one of the icon objects or motifs, n x n pixels; t below 0 is a still picture. In xlist.h, after icons.h.

// ------------------------------------------------------------------ small tunes: four voices, made from a seed, for keygens and ring tones
enum { TN_NONE, TN_KEYGEN, TN_HAPPY, TN_DARK, TN_RAVE, TN_CHILL, TN_BAROQUE, TN_CHASE, TN_SWING, TN_COUNT };
static const char* const TN_NAMES[] = { "silence", "keygen anthem", "happy hardcore", "dark dungeon", "rave stabs", "slow and dreamy", "fake baroque", "car chase", "swing" }; static_assert(cnt(TN_NAMES) == TN_COUNT, "a tune has no name");
struct Note { float at, len; int key, voice; };   // in beats; voice 0 lead, 1 chords, 2 bass, 3 drums (key 0 kick, 1 snare, 2 hat)
struct Tune { std::vector<Note> n; float beats = 0, bpm = 140; int style = 0, seed = 0; float seconds() const { return beats * 60 / bpm; } };
static Tune makeTune(int style, int seed) {
    Tune o; o.style = style; o.seed = seed; if (!style) return o; Rng g(seed * 131 + style * 7 + 3); static const float BPM[][2] = { { 0, 0 }, { 138, 150 }, { 165, 178 }, { 96, 112 }, { 140, 152 }, { 84, 98 }, { 118, 132 }, { 158, 172 }, { 122, 138 } }; o.bpm = floorf(g.r(BPM[style][0], BPM[style][1])); o.beats = 32;
    static const int MIN[] = { 0, 2, 3, 5, 7, 8, 10 }, MAJ[] = { 0, 2, 4, 5, 7, 9, 11 }, PHR[] = { 0, 1, 3, 5, 7, 8, 10 }; const bool major = style == TN_HAPPY || (style == TN_SWING && g.ch(.6f)); const int* sc = major ? MAJ : style == TN_DARK ? PHR : MIN; const int root = 45 + g.i(8); auto key = [&](int d, int oct = 0) { int q = d >= 0 ? d / 7 : -((6 - d) / 7); return root + 12 * (q + oct) + sc[d - q * 7]; };
    static const int P[][4] = { { 0, 5, 2, 6 }, { 0, 3, 5, 4 }, { 0, 6, 5, 4 }, { 0, 0, 5, 6 }, { 5, 6, 0, 0 }, { 0, 2, 3, 4 }, { 0, 3, 6, 2 }, { 0, 5, 3, 4 } }; const int* pr = P[major ? 7 : g.i(7)]; const int* pr2 = P[g.i(8)];
    // a two bar phrase, repeated with another ending: that is what makes it stick
    struct S { float at, len; int d; }; std::vector<S> ph; const float grid = style == TN_CHILL || style == TN_DARK ? .5f : .25f; { int d = 7 + 2 * g.i(3); for (float b = 0; b < 8 - .01f;) { float l = grid * (g.ch(.45f) ? 1 : g.ch(.6f) ? 2 : 3); if (style == TN_BAROQUE) l = .25f; if (b + l > 8) l = 8 - b; if (!g.ch(style == TN_BAROQUE ? .03f : .16f)) ph.push_back({ b, l, d }); int st = g.ch(.65f) ? (g.ch(.5f) ? 1 : -1) : g.i(7) - 3; d += st; if (d > 15) d -= 4; if (d < 5) d += 4; b += l; } }
    for (int bar = 0; bar < 8; bar++) {
        const float B = bar * 4.f; const int c = (bar < 4 ? pr : pr2)[bar % 4]; const bool lead = style != TN_RAVE || bar % 2; auto add = [&](float at, float l, int k, int v) { o.n.push_back({ B + at, l, k, v }); };
        // the lead leans on notes of the chord on every beat
        if (lead && !(bar == 0 && g.ch(.3f))) for (auto& n : ph) if (n.at >= (bar % 2) * 4 && n.at < (bar % 2) * 4 + 4) { int d = n.d; if (fmodf(n.at, 1) < .01f) { int q = ((d - c) % 7 + 7) % 7; d += q == 1 ? -1 : q == 3 ? 1 : q == 5 ? -1 : q == 6 ? 1 : 0; } if (bar % 4 == 3) d += bar == 7 ? -1 : 1; add(n.at - (bar % 2) * 4, n.len * .92f, key(d, 1), 0); }
        // chords as fast arpeggios
        const float step = style == TN_CHILL ? .25f : .125f; if (style == TN_RAVE) { static const float H[] = { 0, .75f, 1.5f, 2.5f, 3.25f }; for (float h : H) for (int k = 0; k < 3; k++) add(h + k * .06f, .4f - k * .06f, key(c + k * 2, 1), 1); } else if (style == TN_BAROQUE) for (int i = 0; i < 16; i++) { static const int A[] = { 0, 4, 2, 4 }; add(i * .25f, .22f, key(c + A[i % 4], 0) + 12, 1); } else for (float b = 0; b < 4; b += step) { int i = (int)(b / step); static const int A[] = { 0, 2, 4, 7 }; add(b, step * .95f, key(c + A[i % 4], 1) + (style == TN_KEYGEN && i % 16 > 7 ? 12 : 0), 1); }
        for (int i = 0; i < 8; i++) { const bool off = i & 1; if (style == TN_CHILL && off) continue; if (style == TN_SWING) { if (!off) add(i * .5f, .45f, key(c + (i % 4 ? 4 : 0), -1), 2); continue; } add(i * .5f, .42f, key(c, -1) + (off && style != TN_DARK ? 12 : 0), 2); }
        if (style != TN_BAROQUE) for (int i = 0; i < 16; i++) { const float b = i * .25f + (style == TN_SWING && i % 4 == 2 ? .08f : 0); const bool four = style == TN_HAPPY || style == TN_KEYGEN || style == TN_RAVE; if (four ? i % 4 == 0 : i == 0 || i == 10 || (i == 7 && style == TN_CHASE)) add(b, .2f, 0, 3); if (i % 8 == 4) add(b, .2f, 1, 3); if (i % 4 == 2 || (style == TN_CHASE && !(i & 1))) add(b, .1f, 2, 3); if (bar % 4 == 3 && i > 12) add(b, .1f, 1, 3); }
    }
    return o;
}
static std::vector<u8> tuneWav(const Tune& t, bool beep = false) {   // 8 bits, 22 kHz, one channel; beep: a phone has one square wave and no drums
    const int R = 22050, N = std::max(1, (int)(t.seconds() * R)); std::vector<float> m(N, 0.f); const float spb = 60 / t.bpm;
    for (auto& n : t.n) {
        if (beep && n.voice) continue; const int a = (int)(n.at * spb * R), len = (int)(n.len * spb * R), rel = beep ? 40 : n.voice == 3 ? R / 6 : R / 40; const float f = 440 * powf(2, (n.key + (beep ? 12 : 0) - 69) / 12.f); u32 lf = 0x7FFF + n.key * 77 + a; float ph = 0, nz = 0;
        for (int i = 0; i < len + rel; i++) {
            const float s = (float)i / R, e = i < len ? 1 : 1 - (float)(i - len) / rel; float v = 0; auto sq = [&](float d) { return fractf(ph) < d ? 1.f : -1.f; };
            switch (n.voice) { case 0: ph += f * (1 + (s > .12f && !beep ? .006f * sinf(s * 38) : 0)) / R; v = beep ? sq(.5f) * .5f : sq(.25f + .1f * sinf(s * 5)) * .30f * (.75f + .25f * expf(-s * 9)); break; case 1: ph += f / R; v = sq(t.style == TN_RAVE ? .5f : .125f) * .15f * expf(-s * (t.style == TN_CHILL ? 3 : 7)); break; case 2: ph += f / R; v = (4 * fabsf(fractf(ph) - .5f) - 1) * .42f; break;
                default: if (n.key == 0) { ph += (45 + 150 * expf(-s * 32)) / R; v = sinf(ph * TAU) * .62f * expf(-s * 13); } else { if (i % (n.key == 2 ? 1 : 2) == 0) { lf = lf * 1103515245u + 12345u; nz = (lf >> 16 & 1) ? 1.f : -1.f; } v = nz * (n.key == 2 ? .12f * expf(-s * 60) : .30f * expf(-s * 20)); } }
            m[(size_t)(a + i) % N] += v * e; if (!n.voice && !beep) m[(size_t)(a + i + (int)(.75f * spb * R)) % N] += v * e * .28f;   // the echo wraps around, so the loop has no seam
        }
    }
    std::vector<u8> f; auto le = [&](u32 v, int k) { for (int i = 0; i < k; i++) f.push_back((u8)(v >> (8 * i))); }; auto tag = [&](const char* s) { f.insert(f.end(), s, s + 4); }; tag("RIFF"); le(36 + N, 4); tag("WAVE"); tag("fmt "); le(16, 4); le(1, 2); le(1, 2); le(R, 4); le(R, 4); le(1, 2); le(8, 2); tag("data"); le(N, 4); for (float v : m) { v = v / (1 + fabsf(v) * .35f); f.push_back((u8)clampv((int)(128 + v * 110), 0, 255)); } if (N & 1) f.push_back(128); return f;
}
static std::string tuneRtttl(const Tune& t, const std::string& name) {   // the text people typed into their phones
    static const char* const K[] = { "c", "c#", "d", "d#", "e", "f", "f#", "g", "g#", "a", "a#", "b" }; std::string o; for (char c : name) if (isalnum((u8)c) && o.size() < 10) o += c; o = (o.empty() ? "Tune" : o) + ":d=8,o=5,b=" + std::to_string((int)t.bpm) + ":"; bool first = true; float at = 0; auto put = [&](float len, const std::string& k, int oct) { int d = len < .3f ? 16 : len < .6f ? 8 : len < 1.1f ? 4 : 2; o += (first ? "" : ",") + (d == 8 ? std::string() : std::to_string(d)) + k + (oct && oct != 5 ? std::to_string(oct) : ""); first = false; };
    for (auto& n : t.n) if (!n.voice && n.at < 16) { if (n.at - at > .2f) put(n.at - at, "p", 0); put(n.len / .92f, K[n.key % 12], clampv(n.key / 12 - 1, 4, 7)); at = n.at + n.len / .92f; } return o;
}
