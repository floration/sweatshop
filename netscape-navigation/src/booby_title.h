// booby_title.h - the title of Boobies, painted like the title of a console game of 1994: one large animal, water all around, a chrome name.
// The head is a model (BbHead) that is lit and painted once, in the background, with nine rays per dot. The name is made of blades
// (letter()). The water and the glints move, the bird blinks. Colors are cut down to 16 steps per channel at the end.
#pragma once
#include <memory>
#include <thread>
#include <atomic>

namespace bbt {
static const int W = bb::W, H = bb::H, SS = 3;
struct F3 { float x, y, z; };
static F3 operator+(F3 a, F3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static F3 operator-(F3 a, F3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static F3 operator*(F3 a, float k) { return { a.x * k, a.y * k, a.z * k }; }
static F3 mul(F3 a, F3 b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static float dot3(F3 a, F3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len3(F3 a) { return sqrtf(dot3(a, a)); }
static F3 unit(F3 a) { return a * (1 / std::max(1e-6f, len3(a))); }
static F3 mix3(F3 a, F3 b, float k) { return a + (b - a) * sat(k); }
static F3 lin(u32 c) { auto f = [](u32 v) { return powf((v & 255) / 255.f, 2.2f); }; return { f(c >> 16), f(c >> 8), f(c) }; }
static float dith(int x, int y) { return bb::dith(x, y); }
static u32 crush(F3 c, int x, int y) {                      // light to one of 16 steps per channel
    auto f = [&](float v) { return (u32)clampv((int)(powf(std::max(0.f, v), 1 / 2.2f) * 15 + .12f + dith(x, y) * .76f), 0, 15) * 17; }; return f(c.x) << 16 | f(c.y) << 8 | f(c.z);
}

// ------------------------------------------------------------------ the head. x goes to the tip of the bill, y up, z to us. The skull is about 1
struct BbHead {
    static float blend(float a, float b, float k) { const float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
    static float cone(F3 p, F3 a, F3 b, float ra, float rb) { const F3 d = b - a; const float t = sat(dot3(p - a, d) / dot3(d, d)); return len3(p - a - d * t) - (ra + (rb - ra) * t); }
    static float gape(float x) { return -.17f - .034f * (x - .5f) + .10f * sat((.75f - x) * 2) - .005f * x * x; }       // where the bill opens
    static float bill(F3 p) {
        F3 q = { p.x, p.y, p.z * 1.22f }; const float t = sat((q.x - .5f) / 3.25f), ridge = -.05f - .16f * t - .14f * t * t * t; const float r = .55f * powf(1 - t, .82f) + .035f; const float over = std::max(0.f, q.x - 3.72f);
        return (sqrtf((q.y - ridge) * (q.y - ridge) + q.z * q.z + over * over + sq(std::min(0.f, q.x - .5f))) - r) * .74f;
    }
    static float sq(float v) { return v * v; }
    static float skull(F3 p) {
        const F3 e = { p.x / 1.20f, (p.y - .06f) / .90f, p.z / .82f }; const float l = len3(e); float d = (l - 1) * .82f;
        d = blend(d, cone(p, { -.42f, -.35f, 0 }, { -.95f, -1.75f, 0 }, .80f, .86f), .55f); d = blend(d, cone(p, { -.95f, -1.75f, 0 }, { -1.35f, -3.4f, 0 }, .86f, 1.35f), .5f); d = blend(d, cone(p, { -1.35f, -3.4f, 0 }, { -2.2f, -5.2f, 0 }, 1.35f, 2.2f), .6f); return d;
    }
    static F3 eyeAt(float z) { return { .74f, .23f, z > 0 ? .565f : -.565f }; }
    bool shut = false;
    int part = 0;                                           // 0 feathers, 1 bill, 2 eye, 3 lid
    float lid(F3 p) const { const F3 c = eyeAt(p.z), q = p - c; const float cut = shut ? -.24f : .085f; return std::max(len3(q) - .245f, cut - (q.y * .95f - q.x * .20f)); }
    float at(F3 p, int* what = nullptr) const {
        const float a = skull(p), b = bill(p), e = len3(p - eyeAt(p.z)) - .215f, l = lid(p); const float d = blend(a, b, .30f);
        if (what) { *what = b < a ? 1 : 0; if (e < d && e < l) *what = 2; else if (l < d) *what = 3; } return std::min(d, std::min(e, l));
    }
};
struct Shot {                                               // how it is held and where it is on the picture
    static constexpr float SIZE = 45, X = 193, Y = 70, YAW = .40f, UP = .27f;
    static F3 toBird(F3 v) { const float c = cosf(YAW), s = sinf(YAW), a = v.x * c + v.z * s, z = -v.x * s + v.z * c, cu = cosf(UP), su = sinf(UP); return { a * cu + v.y * su, -a * su + v.y * cu, z }; }
    static F3 view(float x, float y, float z) { return { (X - x) / SIZE, (Y - y) / SIZE, z }; }     // it looks to the left
};
static float streaks(F3 p, float& flow) {                   // feathers: narrow, pointed, and they run away from the bill
    const F3 q = p - F3{ .75f, .05f, 0 }; flow = len3(q); const float around = atan2f(p.z, p.y + .35f * sat(flow - 1)); const float row = flow * 3.1f, side = (p.y < -1.1f ? p.x * 4.5f - p.z * 2.6f : around * 3.0f) * 4.2f;   // on the neck they hang down
    // rows of small feathers, each one a pale point on a brown ground; every second row is moved by half a feather
    const float wob = bNoise(side * .7f, row * .8f, 505) - .5f, R = row * 1.55f + wob * 1.3f, S = side * 1.15f + wob * .9f; const int line = (int)floorf(R); const float u = R - line, v = S + (line & 1) * .5f, w = v - floorf(v) - .5f; const float tip = sat(1.15f - fabsf(w) * (2.0f + 2.6f * u)), a = bNoise(side * .9f + 40, row * .7f + 9, 501), b = bNoise(side * 5.f + 90, row * 1.6f + 5, 502);
    return sat(.08f + tip * .72f + (a - .5f) * .75f + (b - .5f) * .55f);
}
static F3 shade(const BbHead& B, F3 v, bool& hit) {
    auto D = [&](F3 q, int* w = nullptr) { return B.at(Shot::toBird(q), w); }; float z = 3; hit = false; F3 p = v; for (int i = 0; i < 90 && z > -3; i++) { p = { v.x, v.y, z }; const float d = D(p); if (d < .004f) { hit = true; break; } z -= d * .85f; } if (!hit) return {};
    int what = 0; const F3 b = Shot::toBird(p); B.at(b, &what); const float e = .012f; F3 n = unit({ D(p + F3{ e, 0, 0 }) - D(p - F3{ e, 0, 0 }), D(p + F3{ 0, e, 0 }) - D(p - F3{ 0, e, 0 }), D(p + F3{ 0, 0, e }) - D(p - F3{ 0, 0, e }) });
    float flow, s = streaks(b, flow); const float skin = sat(1 - (len3(b - F3{ .95f, -.02f, b.z > 0 ? .30f : -.30f }) - .50f) * 9 + (s - .5f) * .9f);   // the bare face around the bill
    F3 al; float gloss = .06f, sharp = 12;
    if (what == 2) {
        const F3 c = BbHead::eyeAt(b.z), q = unit(b - c); const F3 look = unit(F3{ .62f, .10f, b.z > 0 ? .78f : -.78f }); const float a = acosf(clampv(dot3(q, look), -1.f, 1.f)); al = a < .36f ? lin(0x060410) : a < .98f ? mix3(lin(0xFFF088), lin(0xD08820), (a - .36f) * 1.5f + .25f * (bNoise(atan2f(q.y, q.x) * 5, 3, 503) - .5f)) : lin(0x181020); gloss = 1.6f; sharp = 90;
    } else if (what == 3) { al = lin(0x586088); gloss = .22f; sharp = 24; }
    else {
        const float back = sat((-b.x - 1.0f - .42f * (-b.y - 1.2f)) * 1.5f + (s - .5f) * .8f), low = sat((-b.y - 1.5f) * .55f); F3 fe = mix3(lin(0x9C6448), lin(0xFFF0E0), s * (.80f + .2f * low) + low * .55f); const float crown = sat((b.y - .25f) * 1.3f); fe = mix3(fe, lin(0xE8C8A8), crown * .35f); fe = mix3(fe, mix3(lin(0x382030), lin(0x7C5448), s), back * sat((-b.y - .9f) * 1.4f));
        const float t = sat((b.x - .6f) / 3); F3 bi = mix3(lin(0x506898), lin(0xB4C8E4), t * .85f + .15f * bNoise(b.x * 2.2f, b.y * 16, 504)); const float g = fabsf(b.y - BbHead::gape(b.x)); if (b.x > .28f && b.x < 3.7f) { bi = mix3(lin(0x141030), bi, (g - .012f) * 26); if (b.y < BbHead::gape(b.x)) bi = mix3(bi, lin(0x8094C0), .35f); }
        const float nostril = fabsf(b.y - (BbHead::gape(b.x) + .30f - .07f * b.x)); if (b.x > .95f && b.x < 2.9f) bi = mix3(mix3(bi, lin(0x384878), .5f), bi, nostril * 34);                                  // the seam that runs along the upper half
        const float w = what == 1 ? std::max(skin, sat((b.x - 1.05f) * 5)) : skin; al = mix3(fe, mix3(lin(0x46527C), bi, sat((b.x - .85f) * 2.4f)), w); if (b.x > .28f && b.x < 1.2f && b.y < .1f) al = mix3(lin(0x141030), al, (g - .014f) * 24 + (b.x < .45f ? (.45f - b.x) * 7 : 0)); gloss = .05f + .75f * w; sharp = 10 + 30 * w;
        const float ring = len3(b - BbHead::eyeAt(b.z)); al = mix3(lin(0x20203C), al, (ring - .235f) * 11); n = unit(n + F3{ 0, 1, 0 } * ((s - .5f) * .30f * (1 - w)));
    }
    static const F3 KEY = unit({ .30f, .80f, .56f }), SEA = unit({ -.75f, -.42f, .42f }); float sh = 1; { float t = .09f; for (int i = 0; i < 16 && t < 2.4f; i++) { const float d = D(p + KEY * t); sh = std::min(sh, sat(d * 9 / t + .1f)); t += clampv(d, .05f, .3f); } }
    const float ao = sat(.35f + D(p + n * .32f) * 2.1f), key = std::max(0.f, dot3(n, KEY)) * sh, sea = sat(dot3(n, SEA) * .6f + .4f), sky = .5f + .5f * n.y, rim = powf(1 - sat(n.z), 2.6f);
    F3 c = mul(al, F3{ 1.55f, 1.28f, 1.16f } * key + F3{ .12f, .34f, .62f } * (sea * .62f * ao) + F3{ .36f, .24f, .62f } * (sky * .62f * ao) + F3{ .05f, .03f, .14f });
    const F3 h = unit(KEY + F3{ 0, 0, 1 }); c = c + F3{ 1, .95f, 1 } * (powf(sat(dot3(n, h)), sharp) * gloss * (what == 2 ? 1.f : .35f + .65f * sh)) + mul(F3{ .35f, .42f, .95f }, mix3(al, { 1, 1, 1 }, .35f)) * (rim * .62f * (.4f + .6f * sat(-n.x + .5f)));
    if (what == 2) { const F3 h2 = unit(SEA + F3{ 0, 0, 1 }); c = c + F3{ .3f, .7f, 1 } * (powf(sat(dot3(n, h2)), 20) * .35f); } return c;
}

// ------------------------------------------------------------------ the name. One letter is 1 high, y goes up; every end is a point
static float oval(float x, float y, float cx, float cy, float rx, float ry, float tilt = 0) { const float c = cosf(tilt), s = sinf(tilt), a = (x - cx) * c + (y - cy) * s, b = -(x - cx) * s + (y - cy) * c; return hypotf(a / rx, b / ry); }
static float letterWide(char c) { return c == 'I' ? .36f : c == 'O' ? .98f : c == 'E' ? .78f : c == 'S' ? .74f : .86f; }
static bool letter(char c, float x, float y) {
    const float v = fabsf(y) * 2; if (v > 1.12f) return false;
    if (c == 'I') { const float h = .085f + .115f * powf(v, 6); return v <= 1 && fabsf(x - .18f + .03f * sinf(y * 5)) < h; }
    if (c == 'O') return oval(x, y, .49f, 0, .49f, .52f) < 1 && oval(x, y, .50f, .01f, .25f, .43f, -.42f) > 1;
    if (c == 'E') { if (oval(x, y, .46f, 0, .46f, .52f) < 1 && oval(x, y, .66f, 0, .47f, .405f) > 1 && x < .76f) return true; const float u = (x - .10f) / .58f; return u > 0 && u < 1 && fabsf(y - .02f - .03f * u) < .070f * powf(1 - u, .7f); }
    if (c == 'S') {
        for (int i = 0; i <= 90; i++) { const float t = i / 90.f; float a, px, py; if (t < .5f) { a = (.12f + t * 2 * 1.38f) * PI_; px = .37f + .285f * cosf(a); py = .245f + .235f * sinf(a); } else { a = (.5f - (t - .5f) * 2 * 1.38f) * PI_; px = .37f + .315f * cosf(a); py = -.235f + .245f * sinf(a); } const float r = .100f * powf(std::max(.0001f, sinf(t * PI_)), .55f); if ((x - px) * (x - px) + (y - py) * (y - py) < r * r) return true; }
        return false;
    }
    const float h = .085f + .03f * v * v; if (v <= 1 && fabsf(x - .17f) < h) return true;                                                  // B: a stem, two bowls, and thorns on the left
    if (x <= .17f && x > -.06f) { const float u = (.17f - x) / .23f; if (fabsf(fabsf(y) - .50f + .035f) < .040f * powf(1 - u, .8f) + .002f) return true; }
    if (x > .14f) { if (oval(x, y, .30f, .245f, .40f, .27f) < 1 && oval(x, y, .27f, .235f, .24f, .165f, -.25f) > 1) return true; if (oval(x, y, .34f, -.235f, .52f, .285f) < 1 && oval(x, y, .30f, -.225f, .33f, .175f, -.22f) > 1) return true; }
    return false;
}
struct Art {
    std::atomic<bool> ok{ false }; std::vector<F3> head[2]; std::vector<float> cover, wave, glow; std::vector<u32> name; std::vector<Pt> tips;       // head: open and shut eyes. cover: how much of the dot it fills
    void paintHead() {
        const int N = 5; std::atomic<int> next{ 0 }; for (auto& h : head) h.assign((size_t)W * H, {}); cover.assign((size_t)W * H, 0); BbHead open, shut; shut.shut = true;
        auto work = [&] { for (int y; (y = next++) < H;) for (int x = 0; x < W; x++) for (int k = 0; k < 2; k++) {
            const size_t i = (size_t)y * W + x; const float ex = x - 150.f, ey = y - 52.f; if (k && ex * ex + ey * ey > 1600) { head[1][i] = head[0][i]; continue; }
            F3 c = {}; int n = 0; for (int b = 0; b < SS; b++) for (int a = 0; a < SS; a++) { bool hit; const F3 q = shade(k ? shut : open, Shot::view(x + (a + .5f) / SS, y + (b + .5f) / SS, 0), hit); if (hit) { c = c + F3{ std::min(q.x, 1.3f), std::min(q.y, 1.3f), std::min(q.z, 1.3f) }; n++; } } if (n) { head[k][i] = c * (1.f / n); if (!k) cover[i] = n / (float)(SS * SS); }
        } };
        std::vector<std::thread> t; for (int i = 1; i < N; i++) t.emplace_back(work); work(); for (auto& q : t) q.join();
    }
    void paintSea() {                                       // how high the water is, seen from above and a bit from the front
        wave.assign((size_t)W * H, 0); glow.assign((size_t)W * H, 0);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            const float s = 250.f / (y + 62), u = (x - W * .5f) * s, v = 2100.f / (y + 62), warp = 5 * bNoise(u * .02f, v * .22f, 510); const float a = bNoise(u * .032f + warp * .3f, v * .85f, 511), b = bNoise(u * .075f, v * 1.9f + warp * .4f, 512), c = bNoise(u * .17f, v * 3.6f, 513); const float crest = 1 - fabsf(a * 2 - 1), fine = 1 - fabsf(b * 2 - 1);
            wave[(size_t)y * W + x] = .16f + .34f * powf(crest, 3) + .26f * powf(fine, 4) + .22f * (c - .5f) + .16f * a; glow[(size_t)y * W + x] = sat(.95f - hypotf((x - 60.f) / 230, (y + 12.f) / 120)) * (.65f + .7f * bNoise(u * .02f, v * .5f, 514));
        }
    }
    void paintName() {
        static const int Z = 4; const float size = 47, x0 = 26, mid = 144; const str s = "BOOBIES"; std::vector<float> m((size_t)W * Z * H * Z, 0), b; float at = 0; std::vector<float> xs; for (char c : s) { xs.push_back(at); at += letterWide(c) + .045f; } const float k = size, left = (W - at * k) / 2 + 3; (void)x0;
        for (int y = (int)((mid - size) * Z); y < (int)((mid + size) * Z); y++) for (int i = 0; i < (int)s.size(); i++) for (int x = (int)((left + (xs[i] - .1f) * k) * Z); x < (int)((left + (xs[i] + letterWide(s[i]) + .1f) * k) * Z); x++) if (x >= 0 && x < W * Z && letter(s[i], ((x + .5f) / Z - left) / k - xs[i], (mid - (y + .5f) / Z) / k)) m[(size_t)y * W * Z + x] = 1;
        b = m; const int R = 4; for (int pass = 0; pass < 4; pass++) { std::vector<float> q(b.size(), 0); const int stepX = pass & 1 ? W * Z : 1; for (int y = 8 * Z; y < (H - 4) * Z; y++) for (int x = 8; x < W * Z - 8; x++) { float a = 0; const size_t i = (size_t)y * W * Z + x; for (int j = -R; j <= R; j++) a += b[i + (std::ptrdiff_t)j * stepX]; q[i] = a / (2 * R + 1); } b.swap(q); }
        name.assign((size_t)W * H, 0); auto M = [&](int x, int y) { float a = 0; if (x < 0 || y < 0 || x >= W || y >= H) return 0.f; for (int j = 0; j < Z; j++) for (int i = 0; i < Z; i++) a += m[(size_t)(y * Z + j) * W * Z + x * Z + i]; return a / (Z * Z); };
        static const u32 C[] = { 0x103058, 0x186088, 0x30A0B8, 0x90E8E8, 0xF8FFFF, 0x6838A0, 0x9058C8, 0xD0A0F0, 0xFFE8FF };
        for (int y = 4; y < H - 4; y++) for (int x = 3; x < W - 3; x++) {
            const float in = M(x, y); if (in < .45f) { float o = 0; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) o = std::max(o, M(x + i, y + j)); if (o > .3f) name[(size_t)y * W + x] = 0xFF080420; else for (int d = 1; d <= 3; d++) if (M(x - d, y - d) > .4f) name[(size_t)y * W + x] = 0x80080420; continue; }
            const float v = (y - (mid - size / 2)) / size; const float t = v < .56f ? v / .56f * 4 : 5 + (v - .56f) / .44f * 3; const int q = clampv((int)t, 0, 7); F3 c = mix3(lin(C[q]), lin(C[q == 4 ? 4 : q + 1]), t - q); if (v < .56f) c = mix3(lin(C[clampv((int)t, 0, 3)]), lin(C[clampv((int)t, 0, 3) + 1]), t - (int)t);
            const size_t i = (size_t)(y * Z + 2) * W * Z + x * Z + 2; const float gx = b[i + 5] - b[i - 5], gy = b[i + 5 * (size_t)W * Z] - b[i - 5 * (size_t)W * Z]; const float l = clampv((gx * .55f + gy * .85f) * 1.5f, -1.f, 1.f); c = l > 0 ? mix3(c, { 1, 1, 1 }, l * 1.2f) : c * (1 + l * .85f); name[(size_t)y * W + x] = 0xFF000000 | crush(c, x, y);
        }
        for (int i = 0; i < (int)s.size(); i++) tips.push_back({ left + (xs[i] + letterWide(s[i]) * (s[i] == 'S' ? .78f : s[i] == 'E' ? .80f : s[i] == 'I' ? .22f : .30f)) * k, mid - size * .43f });
    }
    static const int STEPS = 20, HUES = 9; u32 sea[HUES][STEPS]; std::vector<u32> face[2];                       // both in the colors of the screen
    void mixColors() {
        static const u32 RAMP[] = { 0x080828, 0x101450, 0x182C70, 0x205090, 0x2C78A8, 0x50A8C0, 0xA0DCE0, 0xF4FCFF }, DUSK[] = { 0x140830, 0x281058, 0x482080, 0x7838A0, 0xB058B8, 0xE888C0, 0xFFC0D0, 0xFFF0E8 };
        for (int h = 0; h < HUES; h++) for (int s = 0; s < STEPS; s++) { const float q = s * 6.999f / (STEPS - 1); const int k = (int)q; sea[h][s] = mixu(mixu(RAMP[k], RAMP[k + 1], q - k), mixu(DUSK[k], DUSK[k + 1], q - k), h / (HUES - 1.f)); }
        for (int k = 0; k < 2; k++) { face[k].assign((size_t)W * H, 0); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) face[k][(size_t)y * W + x] = crush(head[k][(size_t)y * W + x], x, y); }
    }
    void make() { paintSea(); paintName(); paintHead(); mixColors(); ok = true; }
};
static std::shared_ptr<Art> art() { static std::shared_ptr<Art> a; if (!a) { a = std::make_shared<Art>(); auto b = a; std::thread([b] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); b->make(); }).detach(); } return a; }

static void glint(float X, float Y, float r) {              // a star with four long and four short points
    const int n = (int)r; for (int d = 0; d <= n; d++) { const float k = 1 - d / (r + .01f); const u32 c = k > .55f ? 0xFFFFFF : k > .25f ? 0xC8E8FF : 0x80A8E8; const int x = (int)X, y = (int)Y; dot1(x + d, y, c); dot1(x - d, y, c); dot1(x, y + d, c); dot1(x, y - d, c); if (d * 5 < n * 2) { dot1(x + d, y + d, c); dot1(x - d, y + d, c); dot1(x + d, y - d, c); dot1(x - d, y - d, c); } if (d * 4 < n) { dot1(x + d, y + 1, c); dot1(x - d, y - 1, c); } }
}
// t: since the window was opened, in: since the picture was finished
static void paint(const Art& A, float t, float in) {
    const float blink = fmodf(t + 2, 5.3f); const auto& face_ = A.face[blink < .16f]; const float fade = sat(in * 1.1f), CX = 200, CY = 178;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        const size_t i = (size_t)y * W + x; const float cover = A.cover[i], line = CY - 3 + 1.6f * sinf(x * .13f + t * 1.4f) + 1.1f * sinf(x * .31f - t * 2.1f); const float body = y < line ? cover : 0; u32 c;
        if (body > .5f) { c = face_[i]; if (y > line - 12) c = mixu(c, 0x18387C, .75f * sat((y - line + 12) / 12)); if (y > line - 1.2f) c = 0xB0E8F0; }
        else {
            const float r = hypotf(x - CX, (y - CY) * 2.7f), ring = r > 40 ? sinf((r - 40) * .30f - t * 1.9f) * expf(-(r - 40) / 75) : 0; float v = A.wave[i] + .035f * sinf(t * 1.3f + x * .05f + y * .4f + A.wave[i] * 30) + .24f * ring * sat((y - 95) / 45.f);
            const float d = dith(x, y); c = A.sea[clampv((int)(A.glow[i] * (Art::HUES - 1) + d), 0, Art::HUES - 1)][clampv((int)(v * (Art::STEPS - 1) + d * .9f), 0, Art::STEPS - 1)];
            if (y >= line) {                                // the bird once more, upside down and broken by the waves
                const int ry = (int)(2 * line - y - 2), rx = x + (int)(3.5f * sinf(y * 1.1f - t * 2.4f + v * 5)); if (ry > 0 && ry < H && rx >= 0 && rx < W) { const size_t j = (size_t)ry * W + rx; if (A.cover[j] > .5f) c = mixu(c, mixu(face_[j], 0x203C80, .45f), sat(.62f - (y - line) / 60) * sat(1.25f - v)); }
            }
            if (body > 0) c = mixu(c, face_[i], body);
        }
        if (fade < 1) c = mixu(0, c, fade);
        const u32 n = A.name[i]; if (n && in > .9f) { const float k = sat((in - .9f) * 1.4f) * (n >> 24) / 255.f; if (k > dith(x, y) * .98f) c = n >> 24 > 200 ? n & 0xFFFFFF : mixu(c, 0x080420, .6f); } dot1(x, y, c);
    }
    if (in < 1.8f) return; const float g = in - 1.8f, each = 1.35f; const int no = (int)(g / each); const float k = fmodf(g, each) / each; static const int ORDER[] = { 3, 6, 1, 5, 0, 2, 4 }; if (k < .6f) { const Pt p = A.tips[ORDER[no % 7]]; glint(p.x, p.y, 9 * sinf(k / .6f * PI_)); }
    for (int i = 0; i < 5; i++) { const float q = t * .8f + i * .37f, f = q - floorf(q); const u32 h = (u32)floorf(q) * 7919u + i * 104729u; const int x = (int)(h * 31u % W), y = (int)(h / 7 % 115); if (A.cover[(size_t)y * W + x] == 0 && A.wave[(size_t)y * W + x] > .42f && f < .5f) glint((float)x, (float)y, 3.4f * sinf(f * TAU)); }
}
}
