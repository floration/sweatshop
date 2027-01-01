// more.h - what the walls after the wallpapers share (albums, games, maps, cards, errors, labels, magazines, tattoos, receipts): shading, glints, turning over, common dice. Included by gen.h through xlist.h.
#pragma once
#include <array>
#include <set>

static const char* const MOZ_NAMES[] = { "small", "normal", "large" }; static const int MOZ_[] = { 70, 100, 140 };
static const char* const MOM_NAMES[] = { "still", "a glint", "turning over", "colors go around", "a wobble" }; enum { MO_STILL, MO_GLINT, MO_TURN, MO_HUE, MO_WOBBLE };
static const char* const MOW_NAMES[] = { "like new", "used", "folded", "stained", "sun-bleached", "photocopied" }; enum { MW_NEW, MW_USED, MW_FOLD, MW_STAIN, MW_SUN, MW_COPY, MW_COUNT };

static const XMode& xmode(int m);
struct Mo : PcBase {
    Mo(const Recipe& q, int n) : PcBase(q, n) {} static std::string pick_(std::initializer_list<const char*> l, u32 n) { return *(l.begin() + n % l.size()); } template <int N> static const char* pick_(const char* const (&a)[N], u32 n) { return a[n % N]; }
    int R(int n, int k) const { return k < 1 ? 0 : (int)(h(n) % (u32)k); } float U(int n) const { return hashf(n, 73, r[R_SEED]); } std::string pick(const char* l, int n) const { return fill(from(l, n), n); }
    mutable std::map<std::array<int, 4>, Px> shots; Px photoPx(int kind, int seed, int w, int h2, const std::string& words = "") const { Px& q = shots[{ kind, seed, w, h2 }]; if (q.p.empty()) q = ::photoPx(kind, seed, w, h2, words); return q; }   // a photo is taken once, however many frames show it
    static std::string two(int v) { return (v < 10 ? "0" : "") + std::to_string(v); } std::string digits(int n, int k) const { std::string s; for (int e = 0; e < k; e++) s += (char)('0' + R(n * 31 + e, 10)); return s; } std::string money(int n, int lo, int hi) const { return "$" + std::to_string(lo + R(n, std::max(1, hi - lo))) + "." + (R(n + 1, 3) ? "99" : R(n + 2, 2) ? "49" : "95"); }
    std::string day(int n) const { static const char* const M[] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" }; return two(1 + R(n, 28)) + " " + M[R(n + 1, 12)] + " " + std::to_string(madeIn(r, 1988 + R(n + 2, 15))); }
    void shade(Px& p, int x, int y, int w, int H, u32 c, float a) const { for (int j = std::max(0, y); j < std::min(p.h, y + H); j++) for (int e = std::max(0, x); e < std::min(p.w, x + w); e++) if (p.at(e, j)) p.set(e, j, pxMix(p.at(e, j), c, a)); }
    // a line that gets smaller before it gets cut off, and a choice from a list that fits the space if any of them does
    int snug(Px& p, int x, int y, const std::string& s, int w, int face, int px, u32 c, int al = -1) const { int q = px; while (q > 8 && wG(s, face, q) > w) q--; return textG(p, x, y + (px - q) / 2, fitG(s, w, face, q), face, q, c, al); }
    std::string fits(const char* l, int n, int w, int face, int px, bool big = false) const { const auto a = split(l, '|'); const u32 o = h(n); for (size_t e = 0; e < a.size(); e++) { std::string s = fill(a[(o + e) % a.size()], n); if (big) s = up_(s); if (wG(s, face, px) <= w) return s; } std::string s = fill(a[o % a.size()], n); if (big) s = up_(s); return fitG(s, w, face, px); }
    void slope(Px& p, int x, int y, int w, int H, u32 a, u32 b, bool side = false) const { for (int j = 0; j < H; j++) for (int e = 0; e < w; e++) p.set(x + e, y + j, pxMix(a, b, side ? (float)e / std::max(1, w - 1) : (float)j / std::max(1, H - 1))); }
    Px pic(int id, int n, int look = -1, float tt = 0) const { return motifPx(id, n, look < 0 ? r[R_LOOK] : look == F_CLIP && r[R_LOOK] != F_CLIP ? -1 : look, pal, r[R_SEED], tt); } void art(Px& p, int id, int cx, int cy, int n, int look = -1, int sh = 2) const { const Px q = pic(id, std::max(6, n), look); if (sh) cast(p, q, cx, cy, sh); else p.put(q, cx - q.w / 2, cy - q.h / 2); }
    Px ground(int b, int w, int H, float tt = 0, int salt = 0) const { Px q = bgPx(b, w, H, tt, pal, r[R_SEED] + salt); for (u32& c : q.p) if (!c) c = C(0); return q; } void back(Px& p, int b, float tt = 0, int salt = 0) const { p.put(ground(b, p.w, p.h, tt, salt), 0, 0); }
    static void grain(Px& p, int salt, float k, float cell = 2) { for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) if (p.at(x, y)) { const float n = hashf(x, y, salt) - .5f + (pnoise(x / (cell * 9), y / (cell * 9), 256, 256, salt) - .5f) * 1.6f; p.set(x, y, pxMix(p.at(x, y), n > 0 ? 0xFFFFFF : 0, fabsf(n) * k)); } }
    static void bars(Px& p, int x, int y, int w, int H, int seed, u32 c = 0x101010) { for (int e = 0; e < w; e++) if (hash2(e / 1, 9, seed) & 1) p.box(x + e, y, 1, H, c); p.box(x, y, 2, H, c); p.box(x + w - 2, y, 2, H, c); }
    static void rot(Px& p, const Px& q, float cx, float cy, float a, float k = 1, bool shadow = false) {   // q laid on p, turned, its middle at cx, cy
        const float c = cosf(a), s = sinf(a); const int R_ = (int)(sqrtf((float)(q.w * q.w + q.h * q.h)) * k / 2) + 2; for (int pass = shadow ? 0 : 1; pass < 2; pass++) { const int o = pass ? 0 : 3; for (int y = -R_; y <= R_; y++) for (int x = -R_; x <= R_; x++) { const float u = (x * c + y * s) / k + q.w / 2.f, v = (-x * s + y * c) / k + q.h / 2.f; if (u < 0 || v < 0 || u >= q.w || v >= q.h) continue; const u32 g = q.at((int)u, (int)v); if (!g) continue; const int X = (int)cx + x + o, Y = (int)cy + y + o; if (pass) p.set(X, Y, g); else if (p.at(X, Y)) p.set(X, Y, pxMix(p.at(X, Y), 0, .5f)); } }
    }
    void wear(Px& p, int w) const {
        const int W = p.w, H = p.h; auto mix = [&](int x, int y, u32 c, float a) { if (p.at(x, y)) p.set(x, y, pxMix(p.at(x, y), c, a)); }; switch (w) {
        case MW_USED: for (int k = 0; k < (W + H) / 9; k++) { const int s = h(700 + k) % 4, q = h(740 + k) % 5; const int x = s < 2 ? h(780 + k) % W : s == 2 ? q % 2 : W - 1 - q % 2, y = s >= 2 ? h(820 + k) % H : s ? q % 2 : H - 1 - q % 2; for (int e = 0; e < 5; e++) mix(x + (s < 2 ? e : 0), y + (s < 2 ? 0 : e), 0xF4F0E8, .7f); } for (int k = 0; k < 5; k++) { float x = (float)(h(860 + k) % W), y = (float)(h(870 + k) % H); const float a = h(880 + k) % 628 * .01f; for (int e = 0; e < 40; e++) { mix((int)x, (int)y, 0xFFFFFF, .35f); x += cosf(a); y += sinf(a); } } break;
        case MW_FOLD: for (int x = 0; x < W; x++) { mix(x, H / 2, 0xFFFFFF, .5f); mix(x, H / 2 + 1, 0, .3f); } for (int y = 0; y < H; y++) { mix(W / 2, y, 0xFFFFFF, .5f); mix(W / 2 + 1, y, 0, .3f); } for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((x < W / 2) != (y < H / 2)) mix(x, y, 0, .07f); break;
        case MW_STAIN: for (int k = 0; k < 2; k++) { const float cx = (float)(h(900 + k) % W), cy = (float)(h(904 + k) % H), q = 18.f + h(908 + k) % 22; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) + 3 * pnoise(x / 6.f, y / 6.f, 256, 256, 5); if (d < q) mix(x, y, 0x7A5020, d > q - 3 ? .5f : .14f); } } break;
        case MW_SUN: for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) mix(x, y, 0xF8E8C8, .28f + .3f * x / W); break;
        case MW_COPY: for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (p.at(x, y)) { const float v = pxLum(p.at(x, y)) / 255.f * 1.15f - .06f + (pfbm(x / 24.f, y / 60.f, 32, 32, r[R_SEED], 3) - .5f) * .3f; p.set(x, y, bayer(x, y, v) && hash2(x, y, 3) % 300 ? 0xF2F2EC : 0x1C1C20); } break; }
    }
    void deco(Px& p, const DecoBox& a, const std::vector<DecoBox>& keep_ = {}, u32 pen = 0x1828A0, float sc = 1) const { decorate(p, a, r[R_X6], r[R_SEED] + 77, pen, keep_, sc); }   // what somebody drew on it and stuck to it
    // the movements all of them know. face draws one side
    Px moved(int mv, const std::function<Px()>& front, const std::function<Px()>& behind) {
        Px p = once(9001, [&](Px& q) { q = front(); }); const int W = p.w, H = p.h; if (mv == MO_GLINT) { const int a = (int)(t * (W + H / 2 + 90)) - 30; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const int d = abs(x + y / 2 - a); if (d < 18 && p.at(x, y)) p.set(x, y, pxMix(p.at(x, y), 0xFFFFFF, d < 5 ? .6f : .32f * (18 - d) / 18)); } }
        if (mv == MO_TURN) { const float c = cosf(TAU * t); const Px q = c >= 0 ? p : once(9002, [&](Px& e) { e = behind(); if (e.w != W || e.h != H) e = fitPx(e, W, H); }); const int w = std::max(2, (int)(W * fabsf(c))); const Px s = fitPx(q, w, H); p = Px(W, H); for (int y = 0; y < H; y++) for (int x = 0; x < w; x++) if (s.at(x, y)) p.set((W - w) / 2 + x, y, pxMix(s.at(x, y), 0, .45f * (1 - fabsf(c)))); }
        if (mv == MO_HUE) for (u32& c : p.p) if (c) c = pxC(huerot(hex(c & 0xFFFFFF), t)); if (mv == MO_WOBBLE) { const Px q = p; p = Px(W, H); const float a = .06f * sinf(TAU * t), k = .92f; const float c = cosf(a) / k, s = sinf(a) / k; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const float X = x - W / 2.f, Y = y - H / 2.f; const int u = (int)floorf(X * c + Y * s + W / 2.f), v = (int)floorf(-X * s + Y * c + H / 2.f); if (const u32 g = q.at(u, v)) p.set(x, y, g); } } return p;
    }
};
template <class T> static Frames moFrames(const Recipe& r, int nf) { T h(r, nf); Frames o; for (int i = 0; i < nf; i++) { h.step(i); o.push_back(h.frame().p); } return o; }
static Size moSize(const Size& s, int k) { return { s.w * MOZ_[clampv(k, 0, 2)] / 100, s.h * MOZ_[clampv(k, 0, 2)] / 100 }; }
// the dice for the knobs they all have
static bool moRoll(Recipe& r, int f, Rng& g, const char* motifs, const int* fills, int nfills) {
    switch (f) { case R_SIZE: { static const int A[] = { 0, 1, 1, 1, 1, 1, 2 }; r[f] = A[g.i(7)]; return true; } case R_BG: r[f] = g.ch(.6f) ? 0 : 1 + g.i(B_COUNT - 1); return true; case R_MOTIF: r[f] = pcMotif(motifs, g); return true; case R_FONT: r[f] = pcFont(r, g); return true; case R_FILL: r[f] = g.ch(.8f) ? fills[g.i(nfills)] : g.i(F_COUNT); return true;
        case R_LOOK: { static const int A[] = { F_CLIP, F_CLIP, F_CLIP, F_CLIP, F_CHROME, F_LIQUID, F_NEON, F_HALFTONE, F_GRAD, F_FLAT, F_INK, F_HOLO }; r[f] = g.ch(.88f) ? A[g.i(cnt(A))] : g.i(F_COUNT); return true; } case R_WARP: r[f] = g.ch(.6f) ? 0 : g.i(WP_COUNT); return true; case R_FRAMES: r[f] = at(FRAMES, 16); return true; case R_DELAY: r[f] = at(DELAYS, 10); return true; } return false;
}
static int moWeighted(std::initializer_list<int> w, Rng& g) { int s = 0; for (int q : w) s += q; int k = g.i(s), i = 0; for (int q : w) { if (k < q) return i; k -= q; i++; } return 0; }
static std::string moWord(const RollOpts& o, Rng& g, const std::string& s) { return o.words.empty() ? s : any(o.words, g); }
static std::string moMade(const char* a, const char* b, Rng& g) { auto x = split(a, '|'), y = split(b, '|'); return trim(any(x, g) + " " + any(y, g)); }
static std::string moFill(std::string s, Rng& g) { std::string o; for (char c : s) { if (c == '#') o += PC_NICK[g.i(cnt(PC_NICK))]; else if (c == '%') o += PC_LAST[g.i(cnt(PC_LAST))]; else if (c == '@') o += PC_TOWN[g.i(cnt(PC_TOWN))]; else o += c; } return o; }
