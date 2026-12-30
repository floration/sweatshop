// relief.h - figures modeled as solids, carved once when a theme needs them, then printed onto the canvas in ink: either
// engraved (scales and lines that get heavier in the shade) or stippled (dots only, two colors).
#pragma once
#include "app.h"

enum { M_NONE, M_BODY, M_DARK, M_EYE, M_GOLD };
struct Near { float d; int m; };
static Near nearer(Near a, Near b) { return a.d < b.d ? a : b; }
struct Relief {
    struct P { float nx = 0, ny = 0, nz = 0, ao = 1, pat = 1, z = -1e9f; u8 m = 0, edge = 0; }; int w = 0, h = 0, ss = 1; std::vector<P> p;   // w, h in fine pixels, ss of them to a pixel
    const P& at(int x, int y) const { static const P none; return x < 0 || y < 0 || x >= w || y >= h ? none : p[(size_t)y * w + x]; }
};

static float smin(float a, float b, float k) { float h = std::max(k - fabsf(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }
static float ell(vec3 p, vec3 r) { float a = len(vec3(p.x / r.x, p.y / r.y, p.z / r.z)), b = len(vec3(p.x / (r.x * r.x), p.y / (r.y * r.y), p.z / (r.z * r.z))); return b < 1e-6f ? -std::min(r.x, std::min(r.y, r.z)) : a * (a - 1) / b; }
static float limb(vec3 p, vec3 a, vec3 b, float ra, float rb) { vec3 d = b - a; float t = sat(dot(p - a, d) / dot(d, d)); return len(p - a - d * t) - lerpf(ra, rb, t); }
static float crossing(float u, float v) { u = fractf(u); v = fractf(v); return std::min(std::min(u, 1 - u), std::min(v, 1 - v)) * 2; }

// looks along -toward. unit: how much of the model one pixel covers. pat gives a point's distance to the nearest engraved line, 0 to 1
template <class F, class G> static void carve(Relief& r, int w, int h, int ss, float unit, float cx, float cy, float pitch, float deep, F map, G pat) {
    r.w = w * ss; r.h = h * ss; r.ss = ss; r.p.assign((size_t)r.w * r.h, Relief::P()); const float cp = cosf(pitch), sp = sinf(pitch); const vec3 up(0, cp, -sp), to(0, sp, cp); const float eps = unit * .25f;
    parallelFor(r.h, 4, [&](int a, int b) { for (int y = a; y < b; y++) for (int x = 0; x < r.w; x++) {
        vec3 o = vec3(1, 0, 0) * (((x + .5f) / ss - w * .5f) * unit + cx) + up * ((h * .5f - (y + .5f) / ss) * unit + cy) + to * deep; float t = 0; Near q{ 1, 0 }; int k = 0; for (; k < 110 && t < deep * 2; k++) { q = map(o - to * t); if (q.d < eps) break; t += q.d * .75f; } if (q.d >= eps * 3) continue;
        vec3 p = o - to * t; auto D = [&](float i, float j, float l) { return vec3(i, j, l) * map(p + vec3(i, j, l) * (unit * .4f)).d; }; vec3 n = norm(D(1, -1, -1) + D(-1, -1, 1) + D(-1, 1, -1) + D(1, 1, 1)); Relief::P& e = r.p[(size_t)y * r.w + x]; e.nx = n.x; e.ny = dot(n, up); e.nz = dot(n, to); e.z = -t / unit; e.m = (u8)q.m;
        float oc = 0; for (int i = 1; i < 4; i++) { float s = unit * 2.6f * i; oc += std::max(0.f, s - map(p + n * s).d) / s / i; } e.ao = sat(1 - oc * .62f); e.pat = q.m == M_BODY || q.m == M_GOLD ? pat(p, n) : 1;
    } });
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) { Relief::P& e = r.p[(size_t)y * r.w + x]; if (!e.m) continue; int k = std::max(1, (int)(ss * .6f + .5f)); for (int i = 0; i < 4; i++) { const Relief::P& q = r.at(x + (i == 0) * k - (i == 1) * k, y + (i == 2) * k - (i == 3) * k); if (!q.m || q.z < e.z - 2.2f) e.edge = 1; } }
}
static float litBy(const Relief::P& e, float c, float s) { float nx = e.nx * c + e.ny * s, ny = -e.nx * s + e.ny * c, d = nx * -.5f + ny * .62f + e.nz * .6f; return e.ao * (.1f + .95f * std::max(0.f, d)); }

// engraved, turned clockwise by ang
static void engrave(UI& c, const Relief& r, float cx, float cy, float ang, u32 ink, u32 paper, u32 eye) {
    const float ca = cosf(ang), sa = sinf(ang), R = len2((float)r.w, (float)r.h) / r.ss * .5f; auto ch = [](u32 q, int s) { return (float)(q >> s & 255); };
    for (int y = std::max(0, (int)(cy - R)); y <= std::min(c.h - 1, (int)(cy + R)); y++) for (int x = std::max(0, (int)(cx - R)); x <= std::min(c.w - 1, (int)(cx + R)); x++) {
        float sum[3] = {}; int n = 0; for (int k = 0; k < 16; k++) {
            float u = x + (k % 4 + .5f) / 4 - cx, v = y + (k / 4 + .5f) / 4 - cy; const Relief::P& e = r.at((int)floorf((u * ca + v * sa) * r.ss + r.w * .5f), (int)floorf((-u * sa + v * ca) * r.ss + r.h * .5f)); if (!e.m) continue; n++;
            float t = litBy(e, ca, sa); u32 q = e.m == M_DARK || e.edge ? ink : e.m == M_EYE ? eye : e.pat < clampf(1.02f - t * 1.25f, .16f, 1) ? ink : paper; for (int s = 0; s < 3; s++) sum[s] += ch(q, s * 8);
        } if (n) c.dot(x, y, (u32)(sum[2] / n + .5f) << 16 | (u32)(sum[1] / n + .5f) << 8 | (u32)(sum[0] / n + .5f), n / 16.f);
    }
}
// stippled: every pixel either lit or dark, the tone carried over to its neighbors
static void stipple(UI& c, const Relief& r, int x0, int y0, u32 lit, u32 dark, u32 eye, u32 gold, float gain = 1) {
    const int w = r.w / r.ss, h = r.h / r.ss; std::vector<float> tone((size_t)w * h, -1), err((size_t)(w + 2) * 2, 0); std::vector<u8> mat((size_t)w * h, 0);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float t = 0; int n = 0, cnt[5] = {}; for (int j = 0; j < r.ss; j++) for (int i = 0; i < r.ss; i++) { const Relief::P& e = r.at(x * r.ss + i, y * r.ss + j); if (!e.m) continue; n++; cnt[e.m]++; float v = e.m == M_DARK ? 0 : litBy(e, 1, 0); if (e.edge) v *= .35f; v *= lerpf(.25f, 1, sat(e.pat * 2.6f)); if (e.m == M_GOLD) v = v * .9f + .1f; t += v; } if (n * 2 < r.ss * r.ss) continue; tone[(size_t)y * w + x] = sat((t / n - .04f) * 1.12f * gain); int b = 1; for (int k = 2; k < 5; k++) if (cnt[k] > cnt[b]) b = k; mat[(size_t)y * w + x] = (u8)b; }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (tone[(size_t)y * w + x] < 0) { bool by = false; for (int j = -1; j < 2; j++) for (int i = -1; i < 2; i++) { int a = x + i, b = y + j; by |= a >= 0 && b >= 0 && a < w && b < h && tone[(size_t)b * w + a] >= 0; } if (by) c.dot(x0 + x, y0 + y, dark, 1); }
    for (int y = 0; y < h; y++) {
        float *a = &err[(y & 1) * (w + 2) + 1], *b = &err[(~y & 1) * (w + 2) + 1]; std::fill(b - 1, b + w + 1, 0.f); int d = y & 1 ? -1 : 1; for (int k = 0, x = d > 0 ? 0 : w - 1; k < w; k++, x += d) {
            float t = tone[(size_t)y * w + x]; if (t < 0) { a[x] = 0; continue; } int m = mat[(size_t)y * w + x]; if (m == M_EYE) { c.dot(x0 + x, y0 + y, eye, 1); continue; } float v = t + a[x], th = .5f + (hashf(x, y, 61) - .5f) * .34f; bool on = v > th; float e = clampf(v - on, -.6f, .6f); a[x + d] += e * .4375f; b[x - d] += e * .1875f; b[x] += e * .3125f; b[x + d] += e * .0625f; c.dot(x0 + x, y0 + y, on ? m == M_GOLD ? gold : lit : dark, 1);
        }
    }
}

// ---- the serpent's head, about 36 long: x forward, y up, open by gape. It is the same animal in both themes ----
static Near wyrmHead(vec3 p, float gape, bool tongue) {
    vec3 q(p.x, p.y, fabsf(p.z)); float s = sinf(gape), c = cosf(gape); float top = ell(p - vec3(1, 2.5f, 0), vec3(11, 7.5f, 8.8f)); top = smin(top, ell(p - vec3(13, 2.4f, 0), vec3(13.5f, 6, 7)), 4); top = smin(top, ell(p - vec3(23.5f, 2.2f, 0), vec3(4.8f, 5, 5)), 2.5f); top = smax(top, -(p.y + 1.4f + std::max(0.f, 3 - p.x) * .8f), 1); top = smin(top, limb(q, vec3(3.5f, 7.6f, 5.4f), vec3(15, 5.4f, 4.6f), 2.1f, .9f), 1.2f); top = smin(top, ell(q - vec3(-3, -2, 4.5f), vec3(7.5f, 6.5f, 4.5f)), 3);
    float horn = std::min(limb(q, vec3(-3, 7, 5), vec3(-11, 11, 6.8f), 2.7f, 1.8f), limb(q, vec3(-11, 11, 6.8f), vec3(-20, 9.4f, 7.4f), 1.8f, .3f)); horn = std::min(horn, limb(q, vec3(-6, 1, 7.6f), vec3(-14, 3.6f, 9.6f), 1.8f, .3f)); top = smin(top, horn, .8f);
    vec3 a = p - vec3(-3, -4, 0), j(a.x * c - a.y * s, a.x * s + a.y * c, fabsf(a.z)); float jaw = ell(j - vec3(12, -2, 0), vec3(14.5f, 3.2f, 5.6f)); jaw = smax(jaw, j.y - .2f, .8f); jaw = smin(jaw, ell(j - vec3(1, -1, 0), vec3(6, 4.4f, 5.6f)), 3); jaw = smin(jaw, limb(j, vec3(22, -4, 0), vec3(20.5f, -8.5f, 0), 1.3f, .2f), .8f);
    float fang = std::min(limb(q, vec3(21.5f, 0, 3.4f), vec3(19.5f, -8.5f, 3), 1.5f, .2f), limb(q, vec3(15, 0, 4.6f), vec3(14.2f, -4.4f, 4.4f), 1.1f, .2f)); fang = std::min(fang, std::min(limb(j, vec3(22, -.4f, 3), vec3(22.6f, 6, 2.8f), 1.2f, .2f), limb(j, vec3(16.5f, -.4f, 4), vec3(16.6f, 3.2f, 4), 1, .2f)));
    Near h{ smin(top, jaw, 1.5f), M_BODY }; h = nearer(h, { fang, M_BODY }); h = nearer(h, { ell(p - vec3(4, -4.2f, 0), vec3(7, 5, 4.4f)), M_DARK }); h = nearer(h, { len(q - vec3(25.6f, 4.2f, 3.8f)) - 1.4f, M_DARK }); h = nearer(h, { len(q - vec3(9.5f, 4.4f, 5)) - 2.7f, M_EYE }); h = nearer(h, { ell(q - vec3(10, 4.4f, 7.5f), vec3(.7f, 2, .8f)), M_DARK });
    if (tongue) { float g = std::min(limb(j, vec3(4, 2.5f, 0), vec3(25, 5.5f, 0), 1.5f, 1.2f), limb(j, vec3(25, 5.5f, 0), vec3(35, 3, 3.4f), 1.2f, .5f)); h = nearer(h, { g, M_EYE }); } return h;
}
static float headPat(vec3 p) { float a = crossing((p.x + p.y) / 5.4f, (p.x - p.y) / 5.4f), lip = sat(fabsf(p.y + .1f) / 1.1f); return p.x > 5 ? std::min(p.y > -1.4f ? lip : 1.f, p.y > 1.2f ? std::max(a, sat((p.x - 21) * .5f)) : sat(fabsf(fractf(p.x / 3.4f) - .5f) * 2.6f)) : a; }

// the ouroboros: a ring of radius 50, head on top biting to the right
static const float SNAKE_R = 50;
static void carveOuroboros(Relief& r) {
    auto along = [](vec3 p) { float a = atan2f(p.x, p.y); return (a <= 0 ? -a : 2 * PI - a) / (2 * PI); }; auto thick = [](float s) { return s < .3f ? lerpf(8.2f, 10.2f, smooth01(s / .3f)) : s < .5f ? 10.2f : lerpf(10.2f, 3, powf((s - .5f) / .5f, 1.35f)); };
    const float Z = 1.28f, G = .47f; auto head = [=](vec3 p) { Near h = wyrmHead((p - vec3(0, SNAKE_R + 1.5f, 0)) * (1 / Z), G, false); h.d *= Z; return h; };
    auto map = [&](vec3 p) { float a = atan2f(p.x, p.y), s = along(p); float body = a > 0 && a < .1f ? 1e9f : len2(len2(p.x, p.y) - SNAKE_R, p.z) - thick(s); Near h = head(p); if (h.m == M_BODY && a <= .1f && a > -1) h.d = smin(h.d, body, 4); return nearer(h, { std::min(body, 40.f), M_BODY }); };
    auto pat = [&](vec3 p, vec3) { vec3 l = (p - vec3(0, SNAKE_R + 1.5f, 0)) * (1 / Z); if (l.x > -4 && head(p).d < 1) return headPat(l); if (l.x > -22 && l.x < 0 && l.y > 6.2f) return sat(fabsf(fractf(l.x / 3) - .5f) * 3); float s = along(p), t = s * 2 * PI * SNAKE_R, f = atan2f(fabsf(p.z), len2(p.x, p.y) - SNAKE_R); return f > 2.1f ? sat(fabsf(fractf(t / 5.2f) - .5f) * 2.4f) : crossing(t / 9 + f * 1.15f, t / 9 - f * 1.15f); };
    carve(r, 146, 146, 4, 1, 0, 0, 0, 40, map, pat);
}
// a serpent wound around a D20
static void carveCoil(Relief& r) {
    struct Seg { vec3 a, b; float ra, rb, s; }; static std::vector<Seg> seg; struct Ball { vec3 c; float r; }; static std::vector<Ball> ball; seg.clear(); ball.clear(); std::vector<vec3> pt; const int N = 74; const float turns = 1.62f; for (int i = 0; i <= N; i++) { float k = i / (float)N, a = PI / 2 + 2 * PI * turns * (k - 1), R = lerpf(74, 63, smooth01(k * 2)); pt.push_back(vec3(sinf(a) * R, lerpf(-52, 18, k * k * .35f + k * .65f), cosf(a) * R)); }
    static const vec3 C[6] = { vec3(61, 34, -26), vec3(48, 54, -40), vec3(28, 68, -38), vec3(10, 76, -22), vec3(-3, 80, -2), vec3(-14, 80, 14) }; std::vector<vec3> k = { pt[N - 1], pt[N] }; for (auto& c : C) k.push_back(c); k.push_back(vec3(-26, 74, 24)); for (size_t i = 1; i + 2 < k.size(); i++) for (int j = 1; j <= 4; j++) { float t = j / 4.f; pt.push_back((k[i] * 2 + (k[i + 1] - k[i - 1]) * t + (k[i - 1] * 2 - k[i] * 5 + k[i + 1] * 4 - k[i + 2]) * (t * t) + (k[i] * 3 - k[i - 1] - k[i + 1] * 3 + k[i + 2]) * (t * t * t)) * .5f); }
    float s = 0; int n = (int)pt.size(); auto thick = [&](float t) { return t < .32f ? lerpf(1.2f, 9.5f, powf(t / .32f, .8f)) : t < .8f ? 9.5f : lerpf(9.5f, 7.6f, (t - .8f) / .2f); }; for (int i = 0; i + 1 < n; i++) { seg.push_back({ pt[i], pt[i + 1], thick(i / (n - 1.f)), thick((i + 1) / (n - 1.f)), s }); s += len(pt[i + 1] - pt[i]); } for (size_t i = 0; i < seg.size(); i += 8) { vec3 c; int m = 0; for (size_t j = i; j < std::min(seg.size(), i + 8); j++, m++) c = c + seg[j].a; c = c * (1.f / m); float q = 0; for (size_t j = i; j < std::min(seg.size(), i + 8); j++) q = std::max(q, std::max(len(seg[j].a - c), len(seg[j].b - c)) + 10); ball.push_back({ c, q }); }
    const vec3 at = pt.back(), F = norm(vec3(-.86f, -.16f, .5f)), S = norm(cross(F, vec3(0, 1, 0))), U = cross(S, F); const Shape& ico = g_shape[D20]; const quat tilt = qmul(qaxis(vec3(1, 0, 0), .42f), qaxis(vec3(0, 1, 0), .5f)); const float DR = 51;
    auto local = [=](vec3 p) { vec3 d = p - at; return vec3(dot(d, F), dot(d, U), dot(d, S)); }; auto die = [&ico, tilt, DR](vec3 p, float& e) { vec3 q = qrot(qconj(tilt), p - vec3(0, -12, 0)) * (ico.R / DR); float a = -1e9f, b = -1e9f; for (auto& f : ico.n) { float d = dot(q, f); if (d > a) { b = a; a = d; } else if (d > b) b = d; } e = (a - b) * DR / ico.R; return (a - ico.d) * DR / ico.R; };
    auto body = [&](vec3 p, int* w = nullptr, float* u = nullptr) { float d = 1e9f; for (size_t i = 0; i < ball.size(); i++) if (len(p - ball[i].c) - ball[i].r < d) for (size_t j = i * 8; j < std::min(seg.size(), i * 8 + 8); j++) { const Seg& g = seg[j]; vec3 e = g.b - g.a; float t = sat(dot(p - g.a, e) / dot(e, e)), v = len(p - g.a - e * t) - lerpf(g.ra, g.rb, t); if (v < d) { d = v; if (w) { *w = (int)j; *u = t; } } } return d; };
    auto map = [&](vec3 p) { float e, b = body(p); Near h{ die(p, e), M_GOLD }, k{ 1e9f, M_BODY }; vec3 l = local(p); float far_ = len(l - vec3(6, 0, 0)) - 34; if (far_ < 4) { k = wyrmHead(l, .52f, true); if (k.m == M_BODY) k.d = smin(k.d, b, 3); } else k.d = far_; h = nearer(h, k); return nearer(h, { b, M_BODY }); };
    auto pat = [&](vec3 p, vec3) { float e, d = die(p, e); if (d < .8f) return sat(e / 3.2f); int w = 0; float u = 0, b = body(p, &w, &u); if (b > .9f) return headPat(local(p)); const Seg& g = seg[w]; vec3 T = norm(g.b - g.a), B = norm(cross(T, vec3(0, 1, 0))), M = cross(B, T), o = p - (g.a + (g.b - g.a) * u); float f = atan2f(dot(o, B), dot(o, M)), t = g.s + len(g.b - g.a) * u; return fabsf(f) > 2.2f ? sat(fabsf(fractf(t / 5) - .5f) * 2.4f) : crossing(t / 9 + f * 1.15f, t / 9 - f * 1.15f); };
    carve(r, 232, 214, 2, 1, 0, 10, .3f, 130, map, pat);
}

// a skull from the front, 2.2 high; the jaw hangs open by gape
static Near skullAt(vec3 p, float gape) {
    vec3 q(fabsf(p.x), p.y, p.z); float d = ell(p - vec3(0, .36f, -.08f), vec3(.77f, .74f, .92f)); d = smin(d, ell(p - vec3(0, .16f, .40f), vec3(.60f, .44f, .44f)), .18f); d = smin(d, limb(q, vec3(.10f, .13f, .84f), vec3(.50f, .19f, .62f), .085f, .085f), .10f); d = smin(d, ell(q - vec3(.46f, -.27f, .52f), vec3(.19f, .12f, .20f)), .10f); d = smin(d, limb(q, vec3(.56f, -.24f, .42f), vec3(.76f, -.14f, -.02f), .065f, .05f), .05f); d = smin(d, ell(p - vec3(0, -.42f, .48f), vec3(.31f, .27f, .36f)), .13f); d = smin(d, limb(p, vec3(0, .02f, .84f), vec3(0, -.14f, .96f), .07f, .055f), .06f);
    d = smax(d, -ell(q - vec3(.295f, -.04f, .90f), vec3(.20f, .175f, .42f)), .05f); vec3 z = q - vec3(.062f, -.30f, .92f); d = smax(d, -ell(vec3(z.x * .94f + z.y * .34f, z.y * .94f - z.x * .34f, z.z), vec3(.062f, .135f, .26f)), .025f); d = smax(d, -ell(q - vec3(.90f, .02f, .34f), vec3(.20f, .30f, .30f)), .1f); d = smax(d, -ell(q - vec3(.50f, -.52f, .56f), vec3(.13f, .15f, .22f)), .08f);
    float tooth = 1e9f; for (int i = 0; i < 4; i++) { float a = (i + .5f) * .30f; tooth = std::min(tooth, ell(q - vec3(sinf(a) * .30f, -.695f, .46f + cosf(a) * .32f), vec3(.050f - i * .002f, .105f, .055f))); }
    vec3 j = p - vec3(0, -.30f, 0); float s = sinf(gape), c = cosf(gape); j = vec3(q.x, j.y * c + j.z * s, -j.y * s + j.z * c); float jaw = limb(j, vec3(0, -.70f, .70f), vec3(.27f, -.66f, .56f), .125f, .115f); jaw = smin(jaw, limb(j, vec3(.27f, -.66f, .56f), vec3(.48f, -.46f, .14f), .11f, .085f), .05f); jaw = smin(jaw, limb(j, vec3(.48f, -.46f, .14f), vec3(.55f, .02f, 0), .10f, .06f), .05f); jaw = smin(jaw, ell(j - vec3(.07f, -.76f, .75f), vec3(.13f, .09f, .11f)), .06f);
    for (int i = 0; i < 4; i++) { float a = (i + .5f) * .29f; tooth = std::min(tooth, ell(j - vec3(sinf(a) * .27f, -.53f, .46f + cosf(a) * .29f), vec3(.043f, .095f, .05f))); }
    return nearer(nearer(nearer({ std::min(d, jaw), M_BODY }, { tooth, M_BODY }), { ell(p - vec3(0, -.62f - gape * .25f, .20f), vec3(.30f, .34f + gape * .3f, .34f)), M_DARK }), { ell(q - vec3(.295f, -.045f, .60f), vec3(.18f, .155f, .17f)), M_DARK });
}
static float skullPat(vec3 p) {   // cracks and the seams between the bones
    auto wander = [](float t, float k) { return sinf(t * 9 + k) * .05f + sinf(t * 23 + k * 2) * .025f; }; float a = p.y > .42f ? fabsf(p.x - .30f - (p.y - .5f) * .5f - wander(p.y, 1)) : 1, b = p.y > .5f && p.x < -.05f ? fabsf(p.y - .74f + p.x * .35f - wander(p.x, 4)) : 1, c = p.y > .52f && p.y < .86f ? fabsf(p.x - .20f + (p.y - .7f) * .8f - wander(p.y * 1.7f, 2)) : 1; return sat(std::min(a, std::min(b, c)) / .035f);
}
static const float SKULL_U = .0186f; static const int SKULL_W = 104, SKULL_H = 138;
static void carveSkull(Relief& r, float gape) { carve(r, SKULL_W, SKULL_H, 3, SKULL_U, 0, -.13f, .03f, 1.5f, [=](vec3 p) { return skullAt(p, gape); }, [](vec3 p, vec3) { return skullPat(p); }); }

// a chalice full of dice between two dripping candles, on a cracked slab
static void carveChalice(Relief& r) {
    const quat q0 = qmul(qaxis(vec3(1, 0, 0), .4f), qaxis(vec3(0, 1, 0), .3f)), q1 = qmul(qaxis(vec3(0, 0, 1), .5f), qaxis(vec3(0, 1, 0), .8f)), q2 = qmul(qaxis(vec3(0, 0, 1), -.35f), qaxis(vec3(1, 0, 0), .5f)); auto die = [](vec3 p, vec3 c, float R, int shape, quat q, float& e) { const Shape& s = g_shape[shape]; vec3 l = qrot(qconj(q), p - c) * (s.R / R); float a = -1e9f, b = -1e9f; for (auto& f : s.n) { float d = dot(l, f); if (d > a) { b = a; a = d; } else if (d > b) b = d; } e = (a - b) * R / s.R; return (a - s.d) * R / s.R; };
    auto dice = [=](vec3 p, float& e) { float e0, e1, e2, a = die(p, vec3(0, 62, 8), 25, D20, q0, e0), b = die(p, vec3(-22, 52, 2), 17, D6, q1, e1), c = die(p, vec3(23, 52, 0), 17, D8, q2, e2); e = a < b && a < c ? e0 : b < c ? e1 : e2; return std::min(a, std::min(b, c)); };
    auto cup = [](vec3 p) { float R = len2(p.x, p.z); vec3 v(R, p.y, 0); float bowl = smax(ell(vec3(p.x, p.y - 44, p.z), vec3(42, 42, 42)), p.y - 44, 1.5f); bowl = smax(bowl, -ell(vec3(p.x, p.y - 46, p.z), vec3(38, 38, 38)), 1.5f); float rim = len2(R - 41, p.y - 43) - 2.4f; float stem = limb(p, vec3(0, 2, 0), vec3(0, -34, 0), 4, 4.5f), knop = std::min(ell(p - vec3(0, -4, 0), vec3(9, 5, 9)), ell(p - vec3(0, -18, 0), vec3(12, 7, 12))); float foot = limb(v, vec3(0, -34, 0), vec3(0, -50, 0), 4, 24); foot = std::max(foot, -52 - p.y); float base = smax(R - 32, fabsf(p.y + 52) - 4, 1.5f); return smin(smin(std::min(bowl, rim), smin(stem, knop, 3), 3), std::min(foot, base), 2); };
    auto candle = [](vec3 p, float x, float top) { vec3 l = p - vec3(x, 0, 6); float R = len2(l.x, l.z); float d = smax(R - 10.5f, std::max(l.y - top, -46 - l.y), 2.5f); for (int i = 0; i < 6; i++) { float a = i * 1.05f + x, h = 12 + hashf(i, (int)x, 7) * 34; vec3 c(sinf(a) * 10, 0, cosf(a) * 10); d = smin(d, limb(l, c + vec3(0, top - 2, 0), c * 1.06f + vec3(0, top - h, 0), 1.8f, 2.7f), 1.6f); } float dish = std::min(smax(len2(R - 0, l.y + 50) - 22, fabsf(l.y + 48) - 2.6f, 1), len2(R - 21, l.y + 46) - 2.2f); return std::min(d, dish); };
    auto map = [=](vec3 p) { float e; Near h{ dice(p, e), M_GOLD }; h = nearer(h, { cup(p), M_BODY }); h = nearer(h, { std::min(candle(p, -80, 26), candle(p, 80, 4)), M_BODY }); vec3 s(fabsf(p.x) - 108, fabsf(p.y + 63) - 7, fabsf(p.z) - 40); return nearer(h, { len(vec3(std::max(s.x, 0.f), std::max(s.y, 0.f), std::max(s.z, 0.f))) + std::min(std::max(s.x, std::max(s.y, s.z)), 0.f) - 1.2f, M_BODY }); };
    auto pat = [=](vec3 p, vec3 n) { float e; if (dice(p, e) < .8f) return sat(e / 2.6f); if (p.y < -55.5f) return n.y > .7f ? 1.f : sat(fabsf(p.x - 24 * sinf(p.y * .13f) - 40) / 1.6f) * sat(fabsf(p.x + 52 - p.y * .4f) / 1.6f); if (len2(p.x, p.z) > 44) return 1.f; float a = atan2f(p.x, p.z), u = fractf(a * 7 / PI) - .5f; if (p.y > 33 && p.y < 41) return sat(fabsf(len2(u * 9, (p.y - 37) * .9f) - 2.8f) / 1.1f) * sat((p.y - 33) / 1.2f); if (p.y > 6 && p.y <= 33) { float w = (p.y - 6) / 27 * .5f, t = fabsf(fabsf(u) - w * w * 2 * .5f - .02f) * 17; return std::min(sat(t / 1.5f), sat((33 - p.y) / 1.2f)); } if (p.y < -34) return sat(fabsf(u) * 9 / 1.4f); return 1.f; };
    carve(r, 232, 200, 2, 1, 0, 16, .24f, 130, map, pat);
}
