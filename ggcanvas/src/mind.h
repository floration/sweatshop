// mind.h - what the painter of the gallery pictures has in mind before touching the canvas: six invented scenes, as color, direction
// of the form, and which thing is where. masters.h then paints them, stroke by stroke. Nothing here reaches the canvas by itself.
#pragma once
#include "paint.h"

namespace mind {
struct V3 { float x, y, z; };
static V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len3(V3 a) { return sqrtf(dot(a, a)); }
static V3 unit(V3 a) { return a * (1 / tmax(len3(a), 1e-6f)); }
static RGB hex(u32 h) { return { (h >> 16 & 255) / 255.0f, (h >> 8 & 255) / 255.0f, (h & 255) / 255.0f }; }
static RGB mixc(RGB a, RGB b, float t) { t = clampv(t, 0.0f, 1.0f); return { lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t) }; }
static RGB mul(RGB a, float k) { return { a.r * k, a.g * k, a.b * k }; }
static float toLin(float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }
static float toG(float v) { v = clampv(v, 0.0f, 1.0f); return v < .0031308f ? v * 12.92f : 1.055f * powf(v, 1 / 2.4f) - .055f; }
static RGB lin(RGB c) { return { toLin(c.r), toLin(c.g), toLin(c.b) }; }
static RGB gam(RGB c) { return { toG(c.r), toG(c.g), toG(c.b) }; }
static float lumG(RGB c) { return .3f * c.r + .59f * c.g + .11f * c.b; }
static float far_(RGB a, RGB b) { return sqrtf((a.r - b.r) * (a.r - b.r) * .9f + (a.g - b.g) * (a.g - b.g) * 1.5f + (a.b - b.b) * (a.b - b.b) * .6f); }
static float ramp(float a, float b, float x) { x = clampv((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
static RGB steps(const std::vector<RGB>& c, float t) { t = clampv(t, 0.0f, .9999f) * (c.size() - 1); int i = (int)t; return mixc(c[i], c[i + 1], t - i); }
static float spot(int x, int y, int s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)s * 2147483647u; h = (h ^ h >> 13) * 1274126177u; return ((h ^ h >> 16) & 0xffff) / 65535.0f; }
static float vnoise(float x, float y, int s = 0) { int i = (int)floorf(x), j = (int)floorf(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); return lerpf(lerpf(spot(i, j, s), spot(i + 1, j, s), u), lerpf(spot(i, j + 1, s), spot(i + 1, j + 1, s), u), v); }
static float fbm(float x, float y, int n = 4, int s = 0) { float a = .5f, t = 0, w = 0; for (int i = 0; i < n; i++) { t += a * vnoise(x, y, s + i); w += a; x *= 2.03f; y *= 2.03f; a *= .5f; } return t / w; }
static float along(const std::vector<v2>& p, float x) { if (x <= p[0].x) return p[0].y; for (size_t i = 1; i < p.size(); i++) if (x <= p[i].x) return lerpf(p[i - 1].y, p[i].y, (x - p[i - 1].x) / (p[i].x - p[i - 1].x)); return p.back().y; }
static float toSeg(v2 p, v2 a, v2 b, float* t_ = 0) { v2 d = b - a, e = p - a; float t = clampv((e.x * d.x + e.y * d.y) / tmax(d.x * d.x + d.y * d.y, 1e-6f), 0.0f, 1.0f); if (t_) *t_ = t; return len(e - d * t); }
static bool inside(const std::vector<v2>& p, v2 q) { bool in = false; for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) if ((p[i].y > q.y) != (p[j].y > q.y) && q.x < (p[j].x - p[i].x) * (q.y - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in; return in; }
// a smooth curve through the points
static std::vector<v2> curve(const std::vector<v2>& p, bool closed, int per = 10) { std::vector<v2> o; const int n = (int)p.size(); for (int i = 0; i < (closed ? n : n - 1); i++) { auto P = [&](int k) { return closed ? p[(k + n) % n] : p[clampv(k, 0, n - 1)]; }; v2 A = P(i - 1), B = P(i), C = P(i + 1), D = P(i + 2); for (int k = 0; k < per; k++) { float t = (float)k / per, t2 = t * t, t3 = t2 * t; o.push_back((B * 2.0f + (C - A) * t + (A * 2.0f - B * 5.0f + C * 4.0f - D) * t2 + (B * 3.0f - A - C * 3.0f + D) * t3) * .5f); } } if (!closed) o.push_back(p.back()); return o; }

struct Dot { RGB c; float dir; int id; };
struct Plan {
    int W = 0, H = 0; std::vector<RGB> c; std::vector<float> dir; std::vector<u8> id;
    template <class F> void make(int w, int h, F f) { W = w; H = h; c.resize((size_t)w * h); dir.resize(c.size()); id.resize(c.size()); parFor(h, [&](int y) { for (int x = 0; x < w; x++) { Dot d = { { 0, 0, 0 }, 0, 0 }; f(v2{ x + .5f, y + .5f }, d); size_t k = (size_t)y * w + x; c[k] = d.c; dir[k] = d.dir; id[k] = (u8)d.id; } }); }
    size_t at(v2 p) const { return (size_t)clampv((int)p.y, 0, H - 1) * W + clampv((int)p.x, 0, W - 1); }
    bool on(v2 p) const { return p.x >= 0 && p.y >= 0 && p.x < W && p.y < H; }
    // the color under a brush of that size
    RGB around(v2 p, float r) const { RGB s = {}; float n = 0; const int i0 = id[at(p)]; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { v2 q = p + v2{ i * r, j * r }; if ((i || j) && id[at(q)] != i0) continue; RGB e = c[at(q)]; float w = i || j ? 1.0f : 2.0f; s.r += e.r * w; s.g += e.g * w; s.b += e.b * w; n += w; } return mul(s, 1 / n); }
    void png(const char* path) const { std::vector<u8> o(c.size() * 3); for (size_t i = 0; i < c.size(); i++) { o[i * 3] = (u8)(clampv(c[i].r, 0.0f, 1.0f) * 255); o[i * 3 + 1] = (u8)(clampv(c[i].g, 0.0f, 1.0f) * 255); o[i * 3 + 2] = (u8)(clampv(c[i].b, 0.0f, 1.0f) * 255); } writePng(path, o.data(), W, H); }
};

// ---- people who never lived ---------------------------------------------------------------------------------------------
// A head modeled from rounded volumes, as in a drawing manual: skull, face, brow, sockets, eyeballs with lids, nose, mouth, chin.
// One unit is half the height of the head, y is up, z comes toward the viewer.
static float ell(V3 p, V3 c, V3 r) { p = p - c; V3 a = { p.x / r.x, p.y / r.y, p.z / r.z }, b = { a.x / r.x, a.y / r.y, a.z / r.z }; float k0 = len3(a), k1 = len3(b); return k1 < 1e-5f ? -tmin(r.x, tmin(r.y, r.z)) : k0 * (k0 - 1) / k1; }
static float cap(V3 p, V3 a, V3 b, float ra, float rb) { V3 d = b - a, e = p - a; float t = clampv(dot(e, d) / dot(d, d), 0.0f, 1.0f); return len3(e - d * t) - lerpf(ra, rb, t); }
static float smin(float a, float b, float k) { float h = tmax(k - fabsf(a - b), 0.0f) / k; return tmin(a, b) - h * h * k * .25f; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }
static V3 turnY(V3 p, float a) { float c = cosf(a), s = sinf(a); return { c * p.x - s * p.z, p.y, s * p.x + c * p.z }; }
static V3 turnX(V3 p, float a) { float c = cosf(a), s = sinf(a); return { p.x, c * p.y - s * p.z, s * p.y + c * p.z }; }
static V3 turnZ(V3 p, float a) { float c = cosf(a), s = sinf(a); return { c * p.x - s * p.y, s * p.x + c * p.y, p.z }; }
enum { BACK = 0, SKIN = 1, EYE = 2, LOCKS = 3, CLOTH = 4, HAT = 5, FUR = 6, LEDGE = 7, FRUIT = 8, LINEN = 9, LEAF = 10, CHAIN = 11 };
struct Sitter {
    bool old; float cx, cy, sc, yaw, pitch, roll, body; V3 L; float key, amb;
    V3 head(V3 p) const { return turnX(turnY(turnZ(p + V3{ 0, .7f, .15f }, -roll), yaw), pitch) - V3{ 0, .7f, .15f }; }
    // the old man's shoulders are drawn up
    V3 trunk(V3 p) const { return turnY(old ? p - V3{ 0, .30f, 0 } : p, body); }
    // Where the eye is open: negative inside
    static float slit(float u, float v, bool old_) { const float w = tmax(0.0f, 1 - u * u); return tmax(v - (old_ ? .054f : .053f) * powf(w, .7f) + .004f * u, -(old_ ? .036f : .030f) * w - v); }
    float map(V3 p, int& part) const {
        const V3 q0 = head(p); const V3 q = { fabsf(q0.x), q0.y, q0.z }; float d;
        // skull and face
        d = smin(ell(q, { 0, .30f, -.12f }, { .64f, .70f, .78f }), ell(q, { 0, -.25f, .10f }, old ? V3{ .50f, .74f, .58f } : V3{ .47f, .72f, .58f }), .18f);
        d = smin(d, ell(q, { 0, -.80f, .37f }, { .17f, .13f, .16f }), .22f); d = smin(d, ell(q, { .31f, -.22f, .40f }, old ? V3{ .17f, .15f, .19f } : V3{ .17f, .20f, .17f }), .20f);
        d = smin(d, cap(q, { 0, .17f, .60f }, { .30f, .17f, .48f }, .06f, .06f), old ? .10f : .16f); d = smax(d, -ell(q, { .235f, .015f, .70f }, { .155f, old ? .100f : .085f, .115f }), old ? .11f : .12f);
        if (old) d = smax(d, -cap(q, { .27f, -.34f, .66f }, { .33f, -.56f, .52f }, .02f, .02f), .10f);
        // eyeball and lids
        const V3 e = q - V3{ .235f, 0, .462f }; const float ball = len3(e) - .138f, open = slit(e.x / .128f, e.y - (old ? -.004f : 0), old), lid = smax(len3(e) - .156f, -open, .008f); d = smin(d, lid, .035f);
        if (old) d = smin(d, cap(q, { .15f, -.13f, .56f }, { .32f, -.12f, .50f }, .028f, .022f), .05f);
        // nose
        float n = cap(q, { 0, .10f, .605f }, { 0, -.27f, .765f }, old ? .058f : .045f, old ? .092f : .066f); n = smin(n, ell(q, { 0, -.305f, .775f }, old ? V3{ .10f, .085f, .09f } : V3{ .072f, .065f, .075f }), .06f); n = smin(n, ell(q, { .088f, -.325f, .675f }, old ? V3{ .062f, .058f, .075f } : V3{ .048f, .046f, .065f }), .05f); d = smin(d, n, .075f); d = smax(d, -ell(q, { .045f, -.375f, .735f }, { .024f, .018f, .035f }), .02f);
        // mouth
        d = smin(d, ell(q, { 0, -.54f, .52f }, { .21f, .15f, .13f }), .12f); d = smin(d, cap(q, { 0, -.505f, .655f }, { .15f, -.530f, .565f }, .030f, .010f), .03f); d = smin(d, cap(q, { 0, -.578f, .640f }, { .10f, -.568f, .59f }, .038f, .016f), .03f); d = smax(d, -cap(q, { 0, -.538f, .690f }, { .18f, -.525f, .575f }, .009f, .007f), .018f); d = smax(d, -ell(q, { 0, -.655f, .66f }, { .10f, .03f, .05f }), .06f);
        if (old) d = smin(d, ell(q, { .66f, -.06f, -.08f }, { .07f, .17f, .11f }), .03f);
        // neck and body stand in their own direction
        const V3 b0 = trunk(p), b ={ fabsf(b0.x), b0.y, b0.z }; d = smin(d, cap(b, { 0, -1.75f, -.32f }, { 0, -.62f, -.16f }, .30f, .27f), .14f); part = SKIN; if (ball < d) { d = ball; part = EYE; }
        float t = ell(b, { 0, -2.75f, -.25f }, old ? V3{ 1.15f, 1.5f, .70f } : V3{ .92f, 1.35f, .58f }); t = smin(t, cap(b, { 0, -1.72f, -.30f }, old ? V3{ 1.02f, -2.02f, -.30f } : V3{ .80f, -1.92f, -.30f }, .24f, old ? .36f : .27f), .35f); t = smin(t, cap(b, old ? V3{ 1.15f, -2.15f, -.28f } : V3{ .93f, -2.05f, -.28f }, old ? V3{ 1.45f, -3.7f, .05f } : V3{ 1.17f, -3.6f, .05f }, old ? .42f : .32f, .44f), .15f);
        if (!old) t = smin(t, ell(b, { .34f, -2.62f, .22f }, { .34f, .36f, .22f }), .3f);
        auto put = [&](float v, int k) { if (v < d) { d = v; part = k; } };
        if (!old) {
            d = tmin(d, part == SKIN ? smin(d, t, .10f) : d); const float open_ = tmax(b.x - .56f - .10f * (b.y + 2), -2.12f + .28f * b.x * b.x - b.y), fold = .020f * sinf(9 * b0.x + 5 * b.y + 3 * sinf(3.1f * b.y + b0.x * 2)) * ramp(.6f, 1.0f, b.x) + .012f * sinf(16 * b0.x + 1.5f * sinf(b.y * 3)) * ramp(-2.5f, -3.0f, b.y);
            put(smax(t - .045f - fold, -open_, .02f), CLOTH); if (b.x < .68f && b.y > -2.3f) put(smax(t - .022f, -tmax(b.x - .52f - .10f * (b.y + 2), -2.075f + .28f * b.x * b.x - b.y), .01f), LINEN);
            // hair: parted in the middle, over the ears, down to the shoulders in slow waves
            const float w = .05f * sinf(q.y * 5.2f + (q0.x > 0 ? 1.0f : 2.2f)), st = .010f * sinf(60 * (q.x + w) + 14 * q.z + 5 * sinf(q.y * 3)); float h = ell(q, { 0, .30f, -.17f }, { .735f, .79f, .85f }) + .035f * expf(-q.x * q.x * 900); h = smax(h, -ell(q, { 0, -.26f, .66f }, { .485f, .96f, .74f }), .05f);
            float f = cap(q, { .60f, .10f, .02f }, { .655f + w, -.75f, .02f }, .15f, .17f); f = smin(f, cap(q, { .655f + w, -.75f, .02f }, { .70f + w, -1.85f, .16f }, .17f, .05f), .08f); h = smin(h, f, .12f); put(h - st * .8f, LOCKS);
        } else {
            const float fz = .05f * (fbm(b0.x * 9, b0.y * 9 + b0.z * 5, 3, 5) - .5f), fold = .03f * sinf(5 * b0.x + 4 * b.y + 3 * sinf(2.1f * b.y)); put(t - .05f - fold, CLOTH);
            float c = cap(b, { .30f, -1.52f, -.18f }, { .52f, -2.05f, .24f }, .20f, .30f); c = smin(c, cap(b, { .52f, -2.05f, .24f }, { .30f, -3.7f, .52f }, .30f, .26f), .12f); put(c + fz * 1.6f, FUR); if (b.y > -2.25f) put(tmax(cap(b, { 0, -1.45f, .02f }, { 0, -2.3f, .36f }, .27f, .18f), b.y + 1.42f), LINEN);
            // beard, moustache, hair over the ears
            const float hz = .05f * (fbm(q0.x * 13, q0.y * 4 + q.z * 3, 3, 9) - .5f); float h = ell(q, { 0, -.98f, .36f }, { .36f, .42f, .25f }); h = smin(h, cap(q, { .43f, -.40f, .18f }, { .25f, -.92f, .30f }, .10f, .16f), .14f); h = smax(h, -ell(q, { 0, -.585f, .72f }, { .12f, .045f, .14f }), .03f); h = smin(h, cap(q, { .03f, -.455f, .715f }, { .25f, -.60f, .52f }, .045f, .040f), .04f); h = smin(h, ell(q, { .57f, .08f, -.14f }, { .13f, .46f, .26f }), .16f); h = smin(h, cap(q, { .57f, -.05f, .02f }, { .45f, -.42f, .16f }, .06f, .10f), .12f); put(h + hz * 1.5f, LOCKS);
            const V3 k = turnZ(q0 - V3{ .06f, .66f, -.10f }, -.13f); float bt = ell(k, { 0, .14f, 0 }, { .98f, .27f, .92f }); bt = smin(bt, ell({ k.x, k.y, k.z }, { 0, -.06f, .02f }, { .70f, .13f, .80f }), .07f); put(bt + .02f * sinf(k.x * 7 + k.z * 4), HAT);
        }
        return d;
    }
    float only(V3 p) const { int k; return map(p, k); }
    v2 screen(V3 p) const { return { cx + p.x * sc, cy - p.y * sc }; }
    // Fills in the figure where there is one. flat: no shading, for the first drawing
    bool look(v2 s, Dot& o, float* depth = 0) const {
        V3 p = { (s.x - cx) / sc, (cy - s.y) / sc, 1.6f }; int part = 0; float d = 1; for (int i = 0; i < 110 && p.z > -1.6f; i++) { d = map(p, part); if (d < .0015f) break; p.z -= d * .75f; } if (d > .01f) return false; if (depth) *depth = p.z;
        const float h = .004f; V3 n = unit({ only(p + V3{ h, 0, 0 }) - only(p - V3{ h, 0, 0 }), only(p + V3{ 0, h, 0 }) - only(p - V3{ 0, h, 0 }), only(p + V3{ 0, 0, h }) - only(p - V3{ 0, 0, h }) });
        const V3 q = head(p), l = unit(L); const float ax = fabsf(q.x); o.id = part; float shine = 0, wet = 0; RGB a = {};
        const V3 b = trunk(p); auto nl = [&](V3 g) { n = unit(n + g); };
        if (part == SKIN) {
            a = old ? hex(0xd9a07a) : hex(0xeccaa6); const float blush = expf(-((ax - .34f) * (ax - .34f) * 22 + (q.y + .27f) * (q.y + .27f) * 26)); a = mixc(a, old ? hex(0xc46a4c) : hex(0xe39a7e), blush * (old ? .55f : .55f)); if (old) a = mixc(a, hex(0xc0644a), .6f * expf(-((q.x * q.x) * 60 + (q.y + .3f) * (q.y + .3f) * 30)));
            // lips, with the line between them
            const float x2 = q.x * q.x, top = -.489f + .010f * expf(-(ax - .045f) * (ax - .045f) * 900) - .75f * x2, bot = -.618f + 2.4f * x2, mid = -.538f + .48f * x2 - .004f * cosf(q.x * 45); if (q.z > .4f && ax < .19f && q.y < -.4f && q.y > -.7f) { float in = ramp(-.010f, .010f, tmin(top - q.y, q.y - bot)) * ramp(.185f, .150f, ax); a = mixc(a, old ? hex(0xa8584a) : hex(0xc96a58), in * .9f); a = mul(a, 1 - (old ? .65f : .6f) * expf(-(q.y - mid) * (q.y - mid) * 14000) * ramp(.20f, .16f, ax)); }
            // brows, the line of the lashes and the fold over the lid
            const float bx = (ax - .25f) / .20f, by = .150f + .045f * (1 - bx * bx) + (old ? -.012f : .012f); a = mixc(a, old ? hex(0x8d7f70) : hex(0x7d5638), (old ? .75f : .38f) * expf(-powf((q.y - by) / (old ? .030f : .015f), 2)) * ramp(1.05f, .7f, fabsf(bx))); const V3 e = { ax - .235f, q.y, q.z - .462f }; if (q.z > .3f) { const float sl = Sitter::slit(e.x / .128f, e.y, old); a = mul(a, 1 - .62f * expf(-powf(tmax(sl, 0.0f) / .008f, 2)) * (e.y > 0 ? 1.0f : .35f) * ramp(.145f, .12f, fabsf(e.x))); }
            if (old) { // what the years did
                const float w1 = sinf(q.y * 62 + 2.2f * sinf(q.x * 5) + 1.5f) * ramp(.24f, .32f, q.y) * ramp(.42f, .30f, ax), w2 = sinf(60 * (q.y + .55f * (ax - .4f)) + 1) * ramp(.36f, .42f, ax) * ramp(.16f, .05f, fabsf(q.y + .02f)), w3 = fbm(q.x * 14, q.y * 14, 3, 3) - .5f; nl({ 0, .20f * w1 + .22f * w2 + .30f * w3, 0 }); nl({ .3f * (fbm(q.x * 16, q.y * 12, 3, 8) - .5f), 0, 0 }); shine = .10f; } else shine = .04f;
        } else if (part == EYE) {
            const V3 e = { q.x > 0 ? q.x - .235f : q.x + .235f, q.y, q.z - .462f }; const V3 g = unit(turnY({ 0, old ? -.02f : 0, 1 }, yaw * (old ? .75f : .85f))); const float c = dot(unit(e), g), an = acosf(clampv(c, -1.0f, 1.0f)); a = hex(0xd9cdb8); a = mixc(a, old ? hex(0x5a4030) : hex(0x6b4426), ramp(.50f, .45f, an)); a = mixc(a, hex(0x160f0b), ramp(.24f, .19f, an)); a = mul(a, 1 - .5f * ramp(.008f, .045f, q.y)); wet = 1;
        } else if (part == LOCKS) { a = old ? mixc(hex(0x9a8f82), hex(0xd8d0c2), fbm(q.x * 22, q.y * 5, 3, 2)) : mixc(hex(0x5e341a), hex(0x9a6030), clampv(.5f + .22f * sinf(105 * (ax + .05f * sinf(q.y * 5.2f)) + 25 * q.z) + .9f * (fbm(ax * 9 + q.z * 5, q.y * 1.3f, 3, 21) - .5f), 0.0f, 1.0f)); shine = old ? .05f : .16f; if (old) nl({ .5f * (fbm(q.x * 24, q.y * 6, 2, 4) - .5f), 0, 0 }); }
        else if (part == CLOTH) { a = old ? hex(0x4a2a20) : hex(0x2d5550); if (!old) { a = mixc(a, hex(0x8a3a28), ramp(.80f, .86f, fabsf(b.x) + .10f * (b.y + 2.4f))); const float edge = b.y - (-2.12f + .28f * b.x * b.x); if (fabsf(b.x) < .70f && edge > -.115f && b.z > 0) { a = mixc(hex(0xb98a34), hex(0x5c3a18), .5f + .5f * sinf(b.x * 46) * cosf(edge * 60)); shine = .12f; } } }
        else if (part == HAT) { a = hex(0x5c1f1a); shine = .05f; const V3 k = turnZ(q - V3{ .06f, .66f, -.10f }, -.13f); if (k.y < .0f && k.y > -.075f) { a = mixc(hex(0xc9902f), hex(0x5a3010), .5f + .5f * sinf(atan2f(k.x, k.z) * 30)); shine = .35f; } }
        else if (part == FUR) { a = mixc(hex(0x5a3a22), hex(0xb0824e), fbm(b.x * 24, b.y * 9, 3, 6)); nl({ .8f * (fbm(b.x * 20, b.y * 14, 2, 7) - .5f), .5f * (fbm(b.x * 20, b.y * 14, 2, 17) - .5f), 0 }); }
        if (old && (part == FUR || part == CLOTH) && b.z > 0 && fabsf(b.x) < .74f) { const float s1 = b.y + 1.92f + .95f * (1 - powf(b.x / .74f, 2)); if (fabsf(s1) < .050f || len({ b.x, b.y + 2.98f }) < .12f) o.id = CHAIN; if (fabsf(s1) < .050f) { a = mixc(hex(0xf4c450), hex(0x7a4a14), .5f + .5f * sinf(b.x * 52)); shine = .6f; n = unit(n + V3{ 0, s1 * 12, .5f }); } if (len({ b.x, b.y + 2.98f }) < .12f) { a = hex(0xf0b848); shine = .7f; n = unit(V3{ b.x * 6, (b.y + 2.98f) * 6, 1 }); } }
        else if (part == LINEN) { a = hex(0xe6dcc6); nl({ .25f * sinf(b.x * 40 + 3 * sinf(b.y * 9)), 0, 0 }); }
        // light, its shadow, and what reaches the hollows
        float sh = 1; for (float t = .03f; t < 1.6f;) { float s_ = only(p + l * t); sh = tmin(sh, .5f + .5f * s_ / (.10f * t + .004f)); if (sh < 0) { sh = 0; break; } t += clampv(s_, .012f, .12f); } sh = clampv(sh, 0.0f, 1.0f); sh = sh * sh * (3 - 2 * sh); float ao = 1; for (int i = 1; i < 5; i++) { float r = .045f * i * i * .55f; ao -= tmax(0.0f, r - only(p + n * r)) * (1.6f / i); } ao = clampv(ao, .12f, 1.0f); const bool gaze = old && part == EYE; if (gaze) { sh = tmax(sh, q.x > 0 ? .10f : .5f); ao = q.x > 0 ? .6f : 1; } // eyes stay alive, even in the dark half
        const float nl_ = dot(n, l), dif = tmax(gaze ? (q.x > 0 ? .06f : .34f) : 0.0f, tmax(0.0f, old ? nl_ : (nl_ + .25f) / 1.25f) * (old ? sh : .25f + .75f * sh)), bounce = tmax(0.0f, dot(n, unit({ .7f, -.4f, .4f }))); const RGB A = lin(a); const RGB sun = old ? RGB{ 1.10f, .92f, .66f } : RGB{ 1.04f, .98f, .86f }, sky = old ? RGB{ .75f, .52f, .34f } : RGB{ .95f, .85f, .72f };
        RGB r; const float am = amb * ao * (.6f + .4f * n.y) + .35f * amb * bounce; r.r = A.r * (key * dif * sun.r + am * sky.r); r.g = A.g * (key * dif * sun.g + am * sky.g); r.b = A.b * (key * dif * sun.b + am * sky.b); const V3 hv = unit(l + V3{ 0, 0, 1 }); const float sp = powf(tmax(0.0f, dot(n, hv)), wet > 0 ? 160.0f : 22.0f) * sh * (wet > 0 ? .9f : shine); r.r += sp; r.g += sp * .92f; r.b += sp * .78f; o.c = gam(r);
        // strokes run round the form; hair and cloth fall
        o.dir = part == LOCKS ? 1.5708f + .35f * cosf(q.y * 5.2f) - .5f * n.x * (q.y > .3f ? 1.6f : .2f) : part == CLOTH || part == FUR ? 1.5708f - .5f * n.x : atan2f(-n.y, n.x) + 1.5708f; return true;
    }
};

// Leonardo's kind of picture: a young woman behind a ledge with a quince, far rocks and water dissolving in blue air
static Sitter lady() { return { false, 432, 400, 225, -.42f, .02f, .03f, .30f, { -.55f, .75f, .85f }, 1.02f, .20f }; }
static void leonardo(Plan& P) {
    const Sitter S = lady(); P.make(864, 1152, [&](v2 p, Dot& o) {
        // ledge
        if (p.y > 1046) { float g = fbm(p.x * .02f, p.y * .05f, 4, 40); o.id = LEDGE; o.dir = 0; o.c = mixc(hex(0x6d5a44), hex(0x8d7758), g); if (p.y < 1062) o.c = mixc(hex(0xb09a76), hex(0x9a8462), g); else o.c = mul(o.c, 1 - .35f * ramp(1062, 1152, p.y)); const float sh = expf(-powf((p.x - 262) / 78, 2) - powf((p.y - 1060) / 12, 2)); o.c = mul(o.c, 1 - .55f * sh); }
        const v2 f = p - v2{ 232, 1008 }; const float fr = len({ f.x / 60, f.y / 62 }); if (fr < 1) { const float z = sqrtf(1 - fr * fr); V3 n = { f.x / 60, -f.y / 62, z }; float l = tmax(0.0f, dot(n, unit({ -.55f, .75f, .85f }))); o.id = FRUIT; o.dir = atan2f(f.y, f.x) + 1.5708f; o.c = mul(mixc(hex(0xd9a83a), hex(0x9a9a3c), fbm(p.x * .03f, p.y * .03f, 3, 3) * .8f), .30f + .80f * l); o.c = mixc(o.c, hex(0x4a2c12), .6f * expf(-powf(len(f - v2{ 6, -50 }) / 9, 2))); return; }
        for (int i = 0; i < 2; i++) { const v2 a = { 240, 954 }, b = i ? v2{ 330, 918 } : v2{ 176, 912 }; float t, d = toSeg(p, a, b, &t); const float w = 19 * sinf(3.14f * powf(t, .8f)) ; if (d < w && p.y < 960) { o.id = LEAF; o.dir = atan2f(b.y - a.y, b.x - a.x); o.c = mixc(hex(0x3a4a26), hex(0x7a8a48), (d / w) * .6f + (p.y < lerpf(a.y, b.y, t) ? .3f : 0)); if (d < 1.5f) o.c = hex(0x9aa060); return; } }
        if (p.y > 1046) return; if (S.look(p, o)) return;
        // far country: every ridge further away is paler and bluer
        o.id = BACK; const float x = p.x, y = p.y; o.dir = 0; o.c = steps({ hex(0x9fb3b0), hex(0xb9c4b2), hex(0xd3cfae), hex(0xdccfa4) }, y / 430); for (int k = 0; k < 6; k++) {
            const float base = 300 + k * 78.0f, fr2 = .0045f + .0012f * k; float r = base - (150 - 12 * k) * powf(fbm(x * fr2 * 2.2f + k * 7.3f, k * 3.1f, 4, 20 + k), 1.6f) * (k < 4 ? 1.25f : .9f) * (.5f + fabsf(x - 432) / 432); if (y < r) continue;
            const float t = k / 5.0f, m = fbm(x * .03f + k * 5, y * .012f, 4, 50 + k), e = (y - r) / 90; const RGB hz = steps({ hex(0xa3b8b6), hex(0x8ea8a8), hex(0x7f9790), hex(0x7a8468), hex(0x74683f), hex(0x5a4a2c) }, t), dk = steps({ hex(0x8aa6ac), hex(0x6d8f96), hex(0x587672), hex(0x4f5a42), hex(0x463c24), hex(0x33291a) }, t); o.c = mixc(dk, hz, ramp(.28f, .72f, m)); o.c = mixc(o.c, steps({ hex(0xc4c8b0), hex(0xaebcae), hex(0x9aa890), hex(0x8c8c62) }, t), .75f * ramp(.35f, 1.0f, e) * (k < 4)); o.dir = 1.2f + .7f * (m - .5f) + (m > .5f ? .4f : -.2f); }
        // a river, winding away
        const float ry = y; if (ry > 455 && ry < 800) { const float t = (ry - 455) / 345, c = 720 + 60 * sinf(t * 9) * (.3f + t) - 60 * t, w = 4 + 30 * t * t; const float in = ramp(w, w * .5f, fabsf(x - c)) * ramp(800, 730, ry); if (in > 0) { o.c = mixc(o.c, mixc(hex(0xb9c8bc), hex(0x8ba39a), t), in); o.dir = 0; } }
        o.c = mixc(o.c, mul(o.c, .72f), ramp(560, 1040, y) * .8f); });
}
// Rembrandt's kind: an old man in a beret and a gold chain, one light from the upper left, the rest left in the dark
static Sitter oldMan() { return { true, 425, 455, 245, .36f, -.05f, -.05f, -.25f, { -.85f, .85f, .62f }, 1.55f, .055f }; }
static void rembrandt(Plan& P) {
    const Sitter S = oldMan(); P.make(864, 1152, [&](v2 p, Dot& o) {
        if (S.look(p, o)) { const float f = ramp(560, 1100, p.y); o.c = mul(o.c, 1 - .55f * f); o.c = { tmax(o.c.r, .095f), tmax(o.c.g, .068f), tmax(o.c.b, .048f) }; return; }
        const float n = fbm(p.x * .006f, p.y * .006f, 4, 3), g = expf(-(powf((p.x - 660) / 300, 2) + powf((p.y - 560) / 330, 2))); o.id = BACK; o.c = mixc(hex(0x1e140d), hex(0x6a4a2a), clampv(g * .95f + (n - .5f) * .35f, 0.0f, 1.0f)); o.dir = .8f + 2 * (n - .5f); });
}
// Van Gogh's kind: a cottage in the wheat under a sun that turns the whole sky
static float hillFar(float x) { return 560 - 52 * sinf(x * .0042f + .5f) - 20 * sinf(x * .013f + 2); }
static float hillNear(float x) { return 632 - 26 * sinf(x * .0052f + 2.6f) - 10 * sinf(x * .017f); }
static float pathMid(float t) { return 700 - 190 * sinf(t * 2.6f) * t - 20 * t; }
enum { V_SKY = 1, V_SUN, V_FAR, V_NEAR, V_WHEAT, V_PATH, V_WALL, V_ROOF, V_DOOR, V_POPLAR, V_OLIVE, V_TRUNK, V_SIDE };
static const std::vector<v2> COT_WALL = { { 610, 640 }, { 800, 632 }, { 800, 736 }, { 610, 740 } }, COT_SIDE = { { 530, 628 }, { 570, 566 }, { 612, 640 }, { 612, 740 }, { 530, 722 } }, COT_ROOF = { { 566, 560 }, { 762, 552 }, { 818, 640 }, { 606, 650 } }, COT_CHIM = { { 700, 512 }, { 728, 511 }, { 729, 566 }, { 701, 568 } };
static void vincent(Plan& P) {
    static const v2 SUN = { 1190, 210 }; P.make(1536, 1152, [&](v2 p, Dot& o) {
        const float x = p.x, y = p.y, n = fbm(x * .02f, y * .02f, 3, 1), n2 = fbm(x * .05f, y * .05f, 2, 9);
        // ---- sky: currents, two whirls and the rings of the sun
        { v2 d = { 1, .34f * cosf(x * .0062f + 1.1f + y * .002f) }; float ph = y * .050f - .34f / .0062f * .050f * sinf(x * .0062f + 1.1f + y * .002f), w0 = 1; float val = .5f + .5f * sinf(ph * 1.5f);
          static const struct { v2 c; float R, s; } WH[3] = { { { 420, 235 }, 165, 1 }, { { 800, 150 }, 105, -1 }, { { 90, 420 }, 110, -1 } }; for (auto& w : WH) { v2 e = p - w.c; float r = len(e), k = expf(-powf(r / w.R, 4)); if (k < .01f) continue; v2 tg = v2{ -e.y, e.x } * (w.s / tmax(r, 1.0f)) - e * (.22f / tmax(r, 1.0f)); d = d * (1 - k) + tg * k; float sp = .5f + .5f * sinf(r * .105f - w.s * atan2f(e.y, e.x) * 1.0f); val = lerpf(val, sp, k); w0 *= 1 - k; }
          v2 e = p - SUN; const float r = len(e), k = expf(-powf(r / 255, 6)); d = d * (1 - k) + v2{ -e.y, e.x } * (k / tmax(r, 1.0f)); o.dir = atan2f(d.y, d.x); val = clampv(val + (n - .5f) * .7f, 0.0f, 1.0f); o.c = steps({ hex(0x1f4a9c), hex(0x2f6fc0), hex(0x4f9ccb), hex(0x8cc6c6), hex(0xd6e2b8) }, val * .95f); o.c = mixc(o.c, hex(0xcfe0b4), .35f * ramp(330, 600, y)); o.id = V_SKY;
          if (r < 255) { const float q = .5f + .5f * sinf(r * .16f + 1.2f); RGB ring = mixc(mixc(hex(0xf6d34a), hex(0xf2a832), q), mixc(hex(0xe8e79a), hex(0x9fd0b4), q), ramp(90, 215, r)); o.c = mixc(ring, o.c, ramp(170, 262, r + 24 * (n - .5f))); } if (r < 62) { o.c = mixc(hex(0xfff09a), hex(0xf7c32e), ramp(12, 52, r)); o.id = V_SUN; } }
        // ---- hills
        if (y > hillFar(x)) { const float t = (y - hillFar(x)) / 80; o.id = V_FAR; o.c = mixc(mixc(hex(0x3f62ae), hex(0x6f8fd0), n * 1.3f - .1f), hex(0x8a7cc0), .45f * n2); if (t < .10f) o.c = hex(0x24408a); o.dir = atan2f(hillFar(x + 5) - hillFar(x - 5), 10) + .5f * sinf(x * .02f); }
        if (y > hillNear(x)) { o.id = V_NEAR; o.c = mixc(hex(0x3f7a56), hex(0x9cb860), n * 1.4f - .2f); if (y - hillNear(x) < 7) o.c = hex(0x1f4a52); o.dir = atan2f(hillNear(x + 5) - hillNear(x - 5), 10) + .35f * sinf(x * .05f); }
        // ---- wheat, bending in waves
        const float edge = 684 + 9 * sinf(x * .02f); if (y > edge) { const float t = (y - edge) / (1152 - edge), wv = sinf(x * .011f + y * .013f) + .6f * sinf(x * .023f - y * .009f); o.id = V_WHEAT; float v = clampv(.5f + .28f * wv + .7f * (n - .5f), 0.0f, 1.0f); o.c = steps({ hex(0x8a5a1e), hex(0xc58a24), hex(0xe9b434), hex(0xf6d560), hex(0xfbe99a) }, v); if (n2 > .66f) o.c = mixc(o.c, hex(0x6f8f3a), .7f); if (n2 < .28f) o.c = mixc(o.c, hex(0xc4622a), .5f); o.dir = -1.5708f + .48f * sinf(x * .008f + y * .006f + 1) + .25f * wv;
            // the path, violet against the yellow
            const float c = pathMid(t), w = 20 + 105 * t; if (fabsf(x - c) < w) { o.id = V_PATH; o.c = mixc(mixc(hex(0xb08fb4), hex(0xe6c8a4), n * 1.5f - .2f), hex(0x7f9ec4), n2 > .6f ? .7f : 0.0f); if (fabsf(x - c) > w - 7 - 6 * t) o.c = hex(0x7a4a2a); const float t2 = tmin(1.0f, t + .03f); o.dir = atan2f((t2 - t) * (1152 - edge), pathMid(t2) - c + (x - c) * .1f); if (t > .98f) o.dir = 1.9f; } }
        // ---- olive tree on the right, poplars on the left
        { static const struct { v2 c; float r; } B[6] = { { { 1180, 560 }, 92 }, { { 1290, 505 }, 112 }, { { 1405, 560 }, 98 }, { { 1240, 610 }, 78 }, { { 1350, 620 }, 84 }, { { 1470, 625 }, 66 } }; const v2 tr[5] = { { 1322, 800 }, { 1300, 740 }, { 1330, 690 }, { 1296, 640 }, { 1310, 580 } }; for (int i = 0; i < 4; i++) { float t, d = toSeg(p, tr[i], tr[i + 1], &t); if (d < 24 - 4 * (i + t)) { o.id = V_TRUNK; o.c = mixc(hex(0x4a3a5a), hex(0xa8764a), n2 * 1.4f - .2f); o.dir = atan2f(tr[i + 1].y - tr[i].y, tr[i + 1].x - tr[i].x); } }
          float best = 9; int bi = -1; for (int i = 0; i < 6; i++) { float r = len(p - B[i].c) / (B[i].r * (.9f + .25f * n)); if (r < 1 && r < best) { best = r; bi = i; } } if (bi >= 0) { v2 e = p - B[bi].c; o.id = V_OLIVE; float li = clampv(.55f - (e.x * -.35f + e.y * .75f) / B[bi].r * .5f + (n2 - .5f) * 1.1f, 0.0f, 1.0f); o.c = steps({ hex(0x16394a), hex(0x2c6048), hex(0x5f8f4a), hex(0xa8bf66), hex(0xd6dc98) }, li); o.dir = atan2f(e.x, -e.y) + .5f; } }
        static const float PX[2][4] = { { 205, 205, 745, 50 }, { 312, 300, 735, 40 } }; for (auto& q : PX) { const float t = (y - q[1]) / (q[2] - q[1]); if (t < 0 || t > 1) continue; const float c = q[0] + 12 * sinf(t * 7 + q[0]) * (1 - t * .5f), w = q[3] * powf(sinf(3.14159f * powf(t, .62f)), .8f) * (.85f + .3f * vnoise(t * 14, x > c ? 3.0f : 8.0f, 4)) + 12 * ramp(.6f, .95f, t); if (fabsf(x - c) < w) { o.id = V_POPLAR; const float u = (x - c) / tmax(w, 1.0f); float li = clampv(.42f + .30f * u + (n2 - .5f) * 1.2f + .25f * sinf(u * 5 + t * 18), 0.0f, 1.0f); o.c = steps({ hex(0x122a3a), hex(0x1f4a3c), hex(0x3f6f3a), hex(0x8a9a3e), hex(0xc8b850) }, li); o.dir = -1.5708f + .55f * u + .5f * sinf(t * 20 + u * 2); } }
        // ---- the cottage
        if (inside(COT_CHIM, p)) { o.id = V_ROOF; o.c = hex(0xb8482a); o.dir = 1.57f; } if (inside(COT_SIDE, p)) { o.id = V_SIDE; o.c = mixc(hex(0x6f9ac8), hex(0xb4c8dc), n); o.dir = 1.5f; } if (inside(COT_WALL, p)) { o.id = V_WALL; o.c = mixc(hex(0xe8ecd8), hex(0xf4dfa0), n * 1.4f - .2f); o.dir = .05f; } if (inside(COT_ROOF, p)) { o.id = V_ROOF; o.c = steps({ hex(0xb83c1e), hex(0xe0662a), hex(0xf49a3e) }, n * 1.5f - .25f); o.dir = 1.02f; }
        if ((x > 682 && x < 718 && y > 664 && y < 738)) { o.id = V_DOOR; o.c = hex(0x1f6f6a); o.dir = 1.57f; } if ((x > 636 && x < 664 && y > 668 && y < 700) || (x > 744 && x < 774 && y > 664 && y < 696)) { o.id = V_DOOR; o.c = hex(0x27509a); o.dir = 1.57f; } });
}
// Monet's kind: a green boat asleep among water lilies, the sky lying in the pond
enum { M_BANK = 1, M_WATER, M_PAD, M_FLOWER, M_BOAT, M_IRIS, M_WILLOW, M_HULL };
struct Pad { v2 c; float rx, ry; int fl; };
static const std::vector<Pad>& pads() { static std::vector<Pad> v; if (v.empty()) { static const struct { float x, y, w; int n; } G[7] = { { 330, 560, 210, 13 }, { 1180, 640, 230, 15 }, { 700, 730, 200, 11 }, { 250, 850, 260, 15 }, { 1050, 910, 300, 17 }, { 620, 1040, 260, 11 }, { 1400, 1060, 170, 8 } }; int s = 0; for (auto& g : G) for (int i = 0; i < g.n; i++) { s++; const float q = spot(s, 1, 7) * 6.283f, r = sqrtf(spot(s, 2, 7)), y = g.y + sinf(q) * r * g.w * .22f, k = .35f + (y - 480) / 640; v.push_back({ { g.x + cosf(q) * r * g.w, y }, (34 + 26 * spot(s, 3, 7)) * k + 9, (9 + 6 * spot(s, 4, 7)) * k + 3, spot(s, 5, 7) < .30f ? 1 + (int)(spot(s, 6, 7) * 3) : 0 }); } std::sort(v.begin(), v.end(), [](const Pad& a, const Pad& b) { return a.c.y < b.c.y; }); } return v; }
static void monet(Plan& P) {
    const auto& V = pads(); P.make(1536, 1152, [&](v2 p, Dot& o) {
        const float x = p.x, y = p.y, n = fbm(x * .012f, y * .012f, 4, 1), n2 = fbm(x * .045f, y * .045f, 2, 5), shore = 352 + 14 * sinf(x * .006f + 1) + 8 * sinf(x * .021f);
        // what stands on the far bank at height h above the water; the pond shows it again upside down
        auto bank = [&](float x_, float h, float soft) { const float m = fbm(x_ * .008f, h * .010f, 4, 3), gap = expf(-powf((x_ - 610) / 210, 2)), top = 250 + 260 * fbm(x_ * .0045f, 2, 3, 8) - 300 * gap; RGB sky = mixc(hex(0xf6e2c4), hex(0xc4d4ec), ramp(120, 420, h)); sky = mixc(sky, hex(0xf2c6c4), .5f * ramp(.5f, .8f, m)); RGB lf = steps({ hex(0x234a4e), hex(0x2f6a55), hex(0x5a8f52), hex(0xa4b860), hex(0xe2d888) }, clampv(m * 1.5f - .38f + .25f * gap + h * .0004f, 0.0f, 1.0f)); lf = mixc(lf, hex(0x5a5a9c), .55f * ramp(.62f, .30f, m) * ramp(160, 20, h)); return mixc(lf, sky, ramp(-soft, soft, h - top + 90 * (m - .5f))); };
        if (y < shore) { o.id = M_BANK; o.c = bank(x, shore - y, 40); o.dir = 1.2f + 2.6f * (n2 - .5f) + (n > .5f ? .8f : 0); const float g = ramp(34, 6, shore - y); o.c = mixc(o.c, steps({ hex(0x55804a), hex(0xb8c468), hex(0xe8c878) }, n2 * 1.4f - .2f), g * .85f); }
        else { const float d = y - shore, far2 = ramp(0, 760, d); o.id = M_WATER; o.dir = .06f * sinf(x * .01f + y * .03f); const float wob = 14 * sinf(y * .09f + 3 * n); o.c = bank(x + wob, d * .92f, 70); o.c = mixc(o.c, steps({ hex(0x7f9fd8), hex(0xb9b4e2), hex(0xf0c9d0), hex(0xf7e4c0) }, n * 1.6f - .3f), .34f + .30f * far2); o.c = mixc(o.c, hex(0x4f6fb4), .5f * ramp(.56f, .34f, fbm(x * .004f, y * .022f, 3, 12))); if (d < 9) o.c = mixc(o.c, hex(0x3a4a6a), .6f); }
        // ---- boat and its double in the water
        { const float bx = (x - 985) / 235; auto hull = [&](float yy) { const float rim = 432 - 26 * bx * bx * (bx < 0 ? 1.2f : 1), keel = 488 - 26 * bx * bx - 60 * powf(fabsf(bx), 7.0f); return fabsf(bx) < 1 && yy > rim && yy < keel ? (yy - rim) / (keel - rim) : -1.0f; }; const float h = hull(y), r = hull(490 - (y - 490) * .62f); if (r >= 0 && y > 488) { o.c = mixc(o.c, mixc(hex(0x2f5a5a), hex(0x6a4a7a), n2), .72f); o.id = M_WATER; } if (h >= 0) { o.id = h < .16f ? M_BOAT : M_HULL; o.dir = atan2f(-52 * bx / 235, 1) + (h > .5f ? .05f : 0); o.c = h < .16f ? hex(0xf0dc9c) : mixc(mixc(hex(0x3f9a72), hex(0x86c890), n2 * 1.3f - .1f), hex(0x274f6a), ramp(.45f, 1, h)); } const float in = (y - (418 - 20 * bx * bx)) / 20; if (fabsf(bx) < .82f && in > 0 && h < 0 && y < 440) { o.id = M_HULL; o.c = mixc(hex(0x5a4a6a), hex(0x9a6a5a), n2); o.dir = 0; } }
        // ---- lilies
        for (auto& q : V) { const v2 e = p - q.c; const float r = len({ e.x / q.rx, e.y / q.ry }); if (r < 1) { o.id = M_PAD; o.dir = .1f * e.x / q.rx; o.c = mixc(steps({ hex(0x3f7a62), hex(0x7faa68), hex(0xc0cf8c), hex(0xa9c4c8) }, clampv(.5f - e.y / q.ry * .4f + (n2 - .5f), 0.0f, 1.0f)), hex(0x7a5a8a), spot((int)q.c.x, 3, 1) < .25f ? .5f : 0.0f); if (r > .8f && e.y > 0) o.c = hex(0x3a4f7a); } if (q.fl) { const float f = len({ e.x / (q.rx * .34f), (e.y + q.ry * .9f) / (q.rx * .26f) }); if (f < 1) { o.id = M_FLOWER; o.dir = atan2f(e.y + q.ry * .9f, e.x); const RGB c1 = q.fl == 1 ? hex(0xfdf0ec) : q.fl == 2 ? hex(0xf4a9bc) : hex(0xfbe9a8), c2 = q.fl == 1 ? hex(0xe8b8d0) : q.fl == 2 ? hex(0xd45a86) : hex(0xf0b85a); o.c = mixc(c1, c2, f * .8f); } } }
        // ---- irises on the near bank, bottom left
        const float ib = 1152 - 300 * powf(clampv(1 - x / 470, 0.0f, 1.0f), .8f) + 26 * (n2 - .5f); if (y > ib && x < 470) { o.id = M_IRIS; o.dir = -1.5708f + .5f * sinf(x * .03f); o.c = steps({ hex(0x24504a), hex(0x4f8a52), hex(0xa0b860) }, clampv(n2 * 1.5f - .2f, 0.0f, 1.0f)); }
        // ---- willow hanging in from the top right
        const float wl = 1010 + 30 * sinf(y * .01f), strand = fbm(x * .030f, 1.5f, 3, 30), dn = 120 + 430 * strand * ramp(wl, 1480, x); if (x > wl && y < dn && fbm(x * .055f, y * .004f, 2, 31) > .40f) { o.id = M_WILLOW; o.dir = 1.5708f + .10f * sinf(x * .02f); o.c = steps({ hex(0x2c5a50), hex(0x5f9450), hex(0xb0bf58), hex(0xe8dc88) }, clampv(n2 * 1.3f - .1f + .2f * ramp(300, 0, y), 0.0f, 1.0f)); } });
}
// Bob Ross's kind: morning light in the haze, a mountain, a waterfall. The trees come later, straight from the brush.
enum { R_SKY = 1, R_MOUNT, R_HILL, R_CLIFF, R_FALL, R_POOL, R_BANK };
static const std::vector<v2> RIDGE = { { 330, 560 }, { 400, 512 }, { 470, 436 }, { 520, 398 }, { 556, 352 }, { 590, 378 }, { 650, 420 }, { 700, 396 }, { 760, 318 }, { 800, 280 }, { 850, 206 }, { 884, 158 }, { 905, 140 }, { 934, 176 }, { 975, 232 }, { 1010, 252 }, { 1060, 330 }, { 1110, 352 }, { 1150, 332 }, { 1200, 392 }, { 1270, 452 }, { 1350, 520 }, { 1420, 566 } };
static float rossHill(float x) { return 566 - 30 * sinf(x * .0048f + 1) - 34 * fabsf(x - 760) / 760; }
static float rossCliff(float x) { const float d = fabsf(x - 742); return d < 74 ? 668 : 668 - tmin(1.0f, (d - 74) / 60) * 26 - 40 * ramp(130, 700, d) - 14 * fbm(x * .02f, 1, 3, 4); }
static float rossShore(float x) { return x < 742 ? lerpf(1010, 822, ramp(20, 640, x)) : lerpf(820, 985, ramp(850, 1500, x)); }
static void ross(Plan& P) {
    static const std::vector<std::vector<v2>> SP = { { { 905, 140 }, { 916, 220 }, { 896, 300 }, { 922, 400 }, { 905, 560 } }, { { 556, 352 }, { 565, 420 }, { 552, 560 } }, { { 1150, 332 }, { 1160, 420 }, { 1146, 560 } } }; P.make(1536, 1152, [&](v2 p, Dot& o) {
        const float x = p.x, y = p.y, n = fbm(x * .012f, y * .012f, 4, 1); const float gl = expf(-(powf((x - 560) / 520, 2) + powf((y - 470) / 260, 2)));
        o.id = R_SKY; o.c = steps({ hex(0x4a7fb8), hex(0x86aed0), hex(0xbfcfd6), hex(0xe9d8bc) }, y / 560 * .8f + .12f * (n - .5f)); o.c = mixc(o.c, hex(0xfbe0a4), gl * .85f); o.dir = 0; const RGB mist = mixc(hex(0xd6d6d2), hex(0xf5dfb6), gl);
        if (y > along(RIDGE, x)) { o.id = R_MOUNT; float bd = 1e9f, sd = 1; for (auto& s : SP) { if (y < s[0].y) continue; float sx = s.back().x; for (size_t i = 1; i < s.size(); i++) if (y <= s[i].y) { sx = lerpf(s[i - 1].x, s[i].x, (y - s[i - 1].y) / (s[i].y - s[i - 1].y)); break; } sx += 60 * (fbm(y * .03f, s[0].x, 3, 61) - .5f) * ramp(0, 50, y - s[0].y); if (fabsf(x - sx) < bd) { bd = fabsf(x - sx); sd = x < sx ? -1.0f : 1.0f; } } const float m = fbm(x * .018f - sd * y * .011f, y * .009f, 4, 13), sn = ramp(.44f, .52f, m + .10f * (1 - bd / 160)); o.c = mixc(mixc(hex(0x3c3f52), hex(0x565060), m), sd < 0 ? hex(0xfbeee0) : hex(0x8fa4cc), sn); o.dir = sd < 0 ? 2.15f : 1.0f; o.c = mixc(o.c, mist, .92f * ramp(360, 560, y)); }
        if (y > rossHill(x)) { o.id = R_HILL; o.dir = 1.5708f; o.c = mixc(mixc(hex(0x7f9696), hex(0x9caa9a), n), mist, .25f + .6f * ramp(0, 95, y - rossHill(x))); }
        const float cl = rossCliff(x), sh = rossShore(x); if (y > cl) { const float m = fbm(x * .03f, y * .012f, 4, 23); o.id = R_CLIFF; o.dir = 1.5f + .5f * (m - .5f); o.c = mixc(hex(0x2f2a28), hex(0xa08a78), ramp(.42f, .74f, m)); if (y < cl + 16) { o.c = mixc(hex(0x55702e), hex(0xa9ac48), n); o.dir = 0; } }
        const float fw = 66 + 18 * ramp(668, 830, y) + 8 * sinf(y * .04f); if (fabsf(x - 742) < fw && y > 662 && y < 838) { const float m = fbm(x * .06f, y * .006f, 3, 33); o.id = R_FALL; o.dir = 1.5708f; o.c = mixc(hex(0x8fb2c8), hex(0xfbfcfa), ramp(.32f, .60f, m)); if (y < 676) o.dir = .8f; }
        const float pool = 818 + 6 * sinf(x * .02f); if (y > pool && (y < sh ? false : true) && fabsf(x - (742 + 120 * sinf((y - 818) * .0085f) - (y - 818) * .1f)) < 105 + (y - 818) * 1.15f + 26 * sinf(y * .045f + (x > 742 ? 2 : 0))) { const float d = y - pool, m = fbm(x * .006f, y * .05f, 3, 43); o.id = R_POOL; o.dir = 0; o.c = steps({ hex(0x2f5666), hex(0x5f8d9c), hex(0xa8c4c8), hex(0xe6e4d2) }, clampv(m * 1.2f - .1f + .30f * expf(-d / 60) + .25f * expf(-powf((x - 720) / 190, 2)), 0.0f, 1.0f)); }
        else if (y > tmin(sh, 1152.0f) && y > 812) { const float m = fbm(x * .02f, y * .03f, 4, 53); o.id = R_BANK; o.dir = 1.2f; o.c = mixc(hex(0x2a261c), hex(0x5a5a2c), m); } });
}

// ---- Picasso's kind: a woman with a yellow cat, seen from the front and from the side at once. Flat planes, heavy contours.
struct Shape { std::vector<v2> p; RGB c; bool line, fill; };
struct Cubes { std::vector<Shape> s; std::vector<std::vector<v2>> ink; std::vector<float> inkW; };
static Cubes& pablo() {
    static Cubes C; if (!C.s.empty()) return C; typedef std::vector<v2> Q; auto poly = [&](Q p, u32 c, bool ln = true) { C.s.push_back({ p, hex(c), ln, true }); }; auto blob = [&](Q p, u32 c, bool ln = true) { C.s.push_back({ curve(p, true), hex(c), ln, true }); }; auto ink = [&](Q p, float w, bool smooth_ = true) { C.ink.push_back(smooth_ ? curve(p, false, 6) : p); C.inkW.push_back(w); };
    // the room: wallpaper, a window, a chair
    poly({ { -10, -10 }, { 330, -10 }, { 250, 420 }, { -10, 560 } }, 0xb5382c); poly({ { -10, 560 }, { 250, 420 }, { 200, 800 }, { -10, 900 } }, 0x8f2434); poly({ { 330, -10 }, { 874, -10 }, { 874, 300 }, { 560, 240 }, { 300, 180 } }, 0x2f5f9c); poly({ { 560, 240 }, { 874, 300 }, { 874, 760 }, { 640, 700 } }, 0x3f8f8a); poly({ { 250, 420 }, { 300, 180 }, { 560, 240 }, { 640, 700 }, { 200, 800 } }, 0x24345c, false); poly({ { 690, 40 }, { 830, 62 }, { 818, 214 }, { 676, 190 } }, 0xf0d27a);
    blob({ { 640, 640 }, { 760, 600 }, { 850, 700 }, { 850, 960 }, { 780, 1140 }, { 700, 1160 } }, 0xc7873a); blob({ { 690, 690 }, { 765, 668 }, { 812, 740 }, { 812, 930 }, { 756, 1060 }, { 716, 1060 } }, 0x5a2c24);
    // hair, big on one side
    blob({ { 420, 96 }, { 560, 110 }, { 668, 220 }, { 690, 380 }, { 650, 520 }, { 690, 650 }, { 590, 690 }, { 540, 560 }, { 560, 300 } }, 0x1d2a3a); blob({ { 300, 170 }, { 232, 260 }, { 214, 400 }, { 236, 520 }, { 286, 560 }, { 300, 400 } }, 0x34608a);
    // neck and body
    poly({ { 372, 540 }, { 450, 560 }, { 446, 790 }, { 350, 760 } }, 0xe9b7a0); poly({ { 450, 560 }, { 530, 530 }, { 552, 750 }, { 446, 790 } }, 0xb9746e); blob({ { 350, 742 }, { 230, 770 }, { 128, 850 }, { 70, 1010 }, { 50, 1170 }, { 300, 1180 }, { 446, 1170 }, { 446, 796 } }, 0x6a4a94); blob({ { 552, 738 }, { 660, 780 }, { 742, 880 }, { 780, 1030 }, { 790, 1180 }, { 446, 1180 }, { 446, 796 } }, 0x3f8a5c); poly({ { 350, 760 }, { 446, 790 }, { 552, 750 }, { 500, 900 }, { 446, 940 }, { 390, 890 } }, 0xf3e6cf);
    // the face: a front view, cut by a profile that looks left
    blob({ { 440, 112 }, { 560, 160 }, { 618, 290 }, { 604, 430 }, { 540, 560 }, { 452, 612 }, { 372, 566 }, { 296, 440 }, { 276, 300 }, { 330, 168 } }, 0xf2c46a);
    { Q pr = curve({ { 440, 112 }, { 402, 176 }, { 390, 250 }, { 384, 296 }, { 352, 360 }, { 318, 420 }, { 346, 446 }, { 384, 452 }, { 356, 478 }, { 388, 496 }, { 358, 520 }, { 380, 560 }, { 452, 612 } }, false, 8), back = curve({ { 452, 612 }, { 372, 566 }, { 296, 440 }, { 276, 300 }, { 330, 168 }, { 440, 112 } }, false, 8); Q a = pr; a.insert(a.end(), back.begin() + 1, back.end()); C.s.push_back({ a, hex(0xd9d3e6), true, true }); }
    blob({ { 520, 380 }, { 584, 372 }, { 590, 432 }, { 540, 500 }, { 496, 456 } }, 0xe5735a, false); poly({ { 430, 128 }, { 520, 150 }, { 590, 262 }, { 470, 250 } }, 0xf9e2a4, false); poly({ { 286, 330 }, { 340, 370 }, { 322, 420 }, { 304, 440 } }, 0x9aa6cf, false);
    // eyes: one from the front, one sideways
    blob({ { 440, 318 }, { 490, 276 }, { 560, 300 }, { 572, 326 }, { 510, 356 } }, 0xfbf6ea); blob({ { 500, 288 }, { 530, 294 }, { 534, 330 }, { 508, 346 }, { 488, 320 } }, 0x2f8a78, false); blob({ { 506, 304 }, { 522, 308 }, { 520, 328 }, { 504, 326 } }, 0x141418, false);
    blob({ { 288, 312 }, { 322, 276 }, { 372, 306 }, { 330, 338 } }, 0xfbf6ea); blob({ { 304, 292 }, { 334, 290 }, { 338, 326 }, { 312, 326 } }, 0xc4502c, false); blob({ { 312, 302 }, { 326, 302 }, { 326, 318 }, { 314, 318 } }, 0x141418, false);
    // mouth, front and side at once
    blob({ { 356, 478 }, { 400, 464 }, { 430, 474 }, { 474, 462 }, { 512, 486 }, { 440, 496 } }, 0xc22c34); blob({ { 358, 520 }, { 388, 496 }, { 440, 497 }, { 506, 490 }, { 450, 530 }, { 396, 534 } }, 0x8f1f34);
    // hat with a feather
    poly({ { 226, 214 }, { 330, 96 }, { 470, 34 }, { 640, 150 }, { 668, 206 }, { 440, 134 } }, 0xc8322c); poly({ { 330, 96 }, { 470, 34 }, { 440, 134 } }, 0xec8a34); blob({ { 560, 96 }, { 640, 30 }, { 740, 22 }, { 700, 80 }, { 620, 134 } }, 0x3f8a5c);
    // the cat, and the hand that holds it
    blob({ { 330, 900 }, { 470, 868 }, { 640, 930 }, { 700, 1040 }, { 660, 1130 }, { 480, 1160 }, { 300, 1130 }, { 250, 1010 } }, 0xf0bc2c); blob({ { 640, 1010 }, { 742, 960 }, { 800, 860 }, { 826, 880 }, { 780, 1010 }, { 680, 1100 } }, 0xd98a24); poly({ { 420, 960 }, { 560, 930 }, { 620, 1060 }, { 470, 1090 } }, 0xf8de7c, false);
    poly({ { 176, 862 }, { 214, 936 }, { 160, 960 } }, 0xd98a24); poly({ { 338, 858 }, { 344, 950 }, { 288, 930 } }, 0xd98a24); blob({ { 172, 930 }, { 252, 908 }, { 336, 934 }, { 352, 1010 }, { 300, 1078 }, { 222, 1086 }, { 166, 1020 } }, 0xf6cd3c); poly({ { 256, 910 }, { 338, 934 }, { 350, 1010 }, { 300, 1076 }, { 262, 1080 } }, 0xe39a2a, false); blob({ { 190, 976 }, { 218, 958 }, { 244, 980 }, { 216, 996 } }, 0x8cc05a); blob({ { 276, 974 }, { 306, 954 }, { 330, 982 }, { 300, 996 } }, 0xf4f0dc); poly({ { 246, 1012 }, { 276, 1010 }, { 260, 1032 } }, 0xc2443c);
    blob({ { 520, 1004 }, { 600, 966 }, { 700, 1000 }, { 740, 1080 }, { 700, 1150 }, { 610, 1130 }, { 560, 1080 } }, 0xe9b7a0); for (int i = 0; i < 4; i++) { float y = 1000 + i * 34.0f; blob({ { 600, y - 14 }, { 520 - i * 4.0f, y - 12 }, { 470 + i * 6.0f, y + 4 }, { 520 - i * 4.0f, y + 18 }, { 610, y + 18 } }, i & 1 ? 0xf3cdb4 : 0xe0a08a); }
    // lines that are only lines
    ink({ { 216, 966 }, { 218, 990 } }, 2.6f); ink({ { 302, 962 }, { 304, 990 } }, 2.6f); ink({ { 260, 1032 }, { 262, 1050 }, { 236, 1058 } }, 1.6f); ink({ { 262, 1050 }, { 290, 1054 } }, 1.6f); for (int i = 0; i < 3; i++) { ink({ { 226, 1030.0f + i * 9 }, { 122, 1012.0f + i * 22 } }, 1.0f); ink({ { 300, 1028.0f + i * 9 }, { 404, 1002.0f + i * 22 } }, 1.0f); }
    ink({ { 430, 262 }, { 490, 232 }, { 580, 262 } }, 4.2f); ink({ { 280, 270 }, { 320, 246 }, { 372, 268 } }, 3.6f); for (int i = 0; i < 4; i++) ink({ { 476 + i * 26.0f, 284 - (i == 1 || i == 2 ? 6.0f : 0) }, { 470 + i * 30.0f, 256 } }, 1.3f); ink({ { 420, 430 }, { 436, 410 }, { 428, 372 } }, 2.2f); ink({ { 560, 96 }, { 640, 66 }, { 738, 24 } }, 1.4f);
    for (int i = 0; i < 6; i++) ink({ { 575 + i * 17.0f, 190 + i * 22.0f }, { 592 + i * 14.0f, 380 }, { 566 + i * 17.0f, 520 }, { 590 + i * 14.0f, 660 } }, 1.2f); for (int i = 0; i < 3; i++) ink({ { 698 + i * 26.0f, 780 + i * 4.0f }, { 704 + i * 26.0f, 1030 - i * 10.0f } }, 2.4f); return C;
}
static void picasso(Plan& P) {
    const Cubes& C = pablo(); P.make(864, 1152, [&](v2 p, Dot& o) {
        for (int i = (int)C.s.size() - 1; i >= 0; i--) if (inside(C.s[i].p, p)) { o.id = i + 1; break; } if (!o.id) { o.id = 1; } o.c = C.s[o.id - 1].c;
        // large straight cuts through everything: each side of a cut catches a different light
        float k = 0; k += (p.y - (930 - .75f * p.x) > 0 ? -.07f : .05f); k += (p.y - (120 + 1.35f * p.x) > 0 ? .05f : -.05f); k += (p.x - (700 - .25f * p.y) > 0 ? -.06f : .02f); o.c = mul(o.c, 1 + k * 1.5f); o.dir = .7f + 1.9f * spot(o.id, 3, 3); });
}
}
