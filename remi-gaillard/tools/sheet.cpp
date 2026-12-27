// sheet.cpp - draws the animation sheet of a strike: 8 drawings, from the side, the front and the top, and both shoes from close by.
// Not part of the game. With the word sheet in obj\autotest, build.bat compiles and runs it: art\strike_sheet.png.
//
// A skeleton is posed 8 times. Every body part is a distance function, the shoes are the ones of the game with the same bend. Each view gives a
// picture of what lies where; the outlines in that are followed, smoothed and drawn again as pencil strokes. So the three views always agree.
#include "../src/sculpt.h"
#include "../src/boot.h"
#include <thread>
#include <atomic>
#include <functional>
#include <objidl.h>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

void logf_(const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); printf("\n"); }
void fatal(const char* f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); printf("\n"); exit(1); }
#define Body Figure      // ball.h has a Body of its own
using guy::smin; using guy::smax; using guy::ell; using guy::cap;

static const float RAD = PI / 180;
static const int W = 4880, H = 2500, COL = 595, LEFT = 60;
static const vec3 PAPER = { 0.962f, 0.960f, 0.950f }, LEAD = { 0.13f, 0.13f, 0.14f }, RED = { 0.93f, 0.13f, 0.07f }, REDD = { 0.70f, 0.05f, 0.05f };
static std::vector<vec3> g_c; static std::vector<float> g_tooth;

// ---------------------------------------------------------------- the pencil
struct P2 { float x, y; };
typedef std::vector<P2> Line;
struct Clip { int x0, y0, x1, y1; };
static float dist(P2 a, P2 b) { return hypotf(a.x - b.x, a.y - b.y); }
static Line even(const Line& p, float step) {
    Line o; if (p.empty()) return o; o.push_back(p[0]); float left = step;
    for (size_t i = 1; i < p.size(); i++) { P2 a = p[i - 1], b = p[i]; float l = dist(a, b), at = 0; while (l - at >= left) { at += left; left = step; o.push_back({ lerpf(a.x, b.x, at / l), lerpf(a.y, b.y, at / l) }); } left -= l - at; }
    if (dist(o.back(), p.back()) > step * 0.3f) o.push_back(p.back()); return o;
}
static Line soft(const Line& p, int n) {
    Line a = p; const bool closed = p.size() > 8 && dist(p[0], p.back()) < 3; const int N = (int)a.size();
    for (int k = 0; k < n; k++) { Line b = a; for (int i = 0; i < N; i++) { if (!closed && (i == 0 || i == N - 1)) continue; P2 l = a[i ? i - 1 : N - 2], r = a[i < N - 1 ? i + 1 : 1]; b[i] = { (l.x + 2 * a[i].x + r.x) / 4, (l.y + 2 * a[i].y + r.y) / 4 }; } a = b; }
    return a;
}
// one drag of the pencil. w: width, o: how dark, shake: how far the hand is off
static void drag(const Line& in, float w, float o, float shake, vec3 col, const Clip& c, u32& s, bool taper = true) {
    Line p = even(in, 2.0f); const int n = (int)p.size(); if (n < 2) return; const float sx = rnd01(s) * 999, sy = rnd01(s) * 999, sw = rnd01(s) * 999, L = n * 2.0f;
    for (int i = 0; i < n; i++) { const float t = i * 2.0f; p[i].x += (vnoise(t / 45, sx, 5) * 2 - 1) * shake + (vnoise(t / 11, sx, 6) * 2 - 1) * shake * 0.22f; p[i].y += (vnoise(t / 45, sy, 7) * 2 - 1) * shake + (vnoise(t / 11, sy, 8) * 2 - 1) * shake * 0.22f; }
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (P2 q : p) { x0 = tmin(x0, q.x); y0 = tmin(y0, q.y); x1 = tmax(x1, q.x); y1 = tmax(y1, q.y); }
    const int X0 = tmax(c.x0, (int)(x0 - w - 2)), Y0 = tmax(c.y0, (int)(y0 - w - 2)), X1 = tmin(c.x1, (int)(x1 + w + 3)), Y1 = tmin(c.y1, (int)(y1 + w + 3)); if (X1 <= X0 || Y1 <= Y0) return; const int bw = X1 - X0; std::vector<float> m((size_t)bw * (Y1 - Y0), 0.0f);
    for (int i = 0; i + 1 < n; i++) {
        const float t = i * 2.0f, end = taper ? smooth(0, tmin(16.0f, L * 0.3f), t + 2) * smooth(0, tmin(22.0f, L * 0.35f), L - t) : 1, pr = (0.72f + 0.5f * vnoise(t / 38, sw, 9)) * lerpf(0.45f, 1, end), r = w * 0.5f * pr, dark = lerpf(0.6f, 1, end) * (0.8f + 0.35f * vnoise(t / 26, sw + 50, 10)); const P2 a = p[i], b = p[i + 1]; const float dx = b.x - a.x, dy = b.y - a.y, dd = tmax(dx * dx + dy * dy, 1e-6f);
        for (int y = tmax(Y0, (int)(tmin(a.y, b.y) - r - 1)); y < tmin(Y1, (int)(tmax(a.y, b.y) + r + 2)); y++) for (int x = tmax(X0, (int)(tmin(a.x, b.x) - r - 1)); x < tmin(X1, (int)(tmax(a.x, b.x) + r + 2)); x++) { const float u = clampf(((x - a.x) * dx + (y - a.y) * dy) / dd, 0, 1), d = hypotf(x - a.x - dx * u, y - a.y - dy * u), v = clampf(r + 0.6f - d, 0, 1) * dark; float& q = m[(size_t)(y - Y0) * bw + x - X0]; if (v > q) q = v; } }
    for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++) { const float v = m[(size_t)(y - Y0) * bw + x - X0]; if (v <= 0) continue; const size_t i = (size_t)y * W + x; const float k = clampf(v * o * lerpf(0.55f + 0.85f * g_tooth[i], 1, o * o * 0.6f), 0, 1); g_c[i] = mix(g_c[i], col, k); }
}
// a contour the way it is sketched: in several drags that run past each other, and gone over once more, lightly
static void sketch(const Line& p0, float w, float o, vec3 col, const Clip& c, u32& s, float loose = 1) {
    const Line p = even(p0, 2.0f); const int n = (int)p.size(); if (n < 3) return; int at = 0;
    while (at < n - 1) { int l = (int)(55 + 70 * rnd01(s)); if (n - at - l < 25) l = n - at; Line q(p.begin() + tmax(0, at - 5), p.begin() + tmin(n, at + l + 4)); if (q.size() > 6 && loose > 0) { P2 a = q[q.size() - 1], b = q[q.size() - 5]; q.push_back({ a.x + (a.x - b.x) * 0.45f * loose, a.y + (a.y - b.y) * 0.45f * loose }); } drag(q, w, o, 0.8f * loose, col, c, s); at += l; }
    if (loose > 0) { const int a = (int)(rnd01(s) * n * 0.25f), b = n - (int)(rnd01(s) * n * 0.25f); if (b - a > 8) drag(Line(p.begin() + a, p.begin() + b), w * 0.55f, o * 0.45f, 2.3f * loose, col, c, s); }
}

// ---------------------------------------------------------------- lettering: x and y of every point, 0 to 4 and 0 to 6
static const char* glyph(char c) {
    static const char* L[26] = { "062046,1434", "0006,0030413203,033344453606", "4130100105163645", "0006,002042442606", "40000646,0333", "400006,0333", "41301001051636454323", "0006,4046,0343", "2026", "4045361605", "0006,4003,1346", "000646", "0600234046", "06004640", "100105163645413010", "06003041423303", "100105163645413010,2446", "06003041423303,2346", "413010010213334445361605", "0040,2026", "000516364540", "002640", "0016233640", "0046,4006", "002340,2326", "00400646" };
    static const char* N[10] = { "100105163645413010", "112026", "01103041420646", "004023334445361605", "36300444", "400003334445361605", "40200305163645443303", "004016", "1001021333444536160504133342413010", "43130201103041433616" };
    if (c >= 'A' && c <= 'Z') return L[c - 'A']; if (c >= '0' && c <= '9') return N[c - '0']; if (c == '*') return "1021120110"; if (c == '.') return "2526"; if (c == '-') return "1333"; if (c == '/') return "4006"; return "";
}
static float textW(const char* t, float h) { float x = 0; for (; *t; t++) x += (*t == 'I' || *t == '1' ? 0.60f : *t == ' ' ? 0.50f : *t == '*' ? 0.5f : 0.86f) * h; return x; }
static void text(const char* t, float x, float y, float h, float w, const Clip& c, u32& s, bool halo = false, float o = 0.92f) {      // y: the top. * is the degree sign
    for (int pass = halo ? 0 : 1; pass < 2; pass++) { float X = x; for (const char* k = t; *k; k++) { const float adv = textW(std::string(1, *k).c_str(), h), off = *k == 'I' || *k == '1' ? -0.22f * h : 0, dy = (vnoise((k - t) * 3.7f, y, 3) - 0.5f) * h * 0.10f; Line q; const char* g = glyph(*k); auto flush = [&] { if (q.size() > 1) { if (pass) drag(q, w, o, h * 0.012f + 0.3f, LEAD, c, s, false); else drag(q, w + 9, 1, 0, PAPER, c, s, false); } q.clear(); };
        for (; *g; ) { if (*g == ',') { flush(); g++; continue; } const float gx = (g[0] - '0') / 4.0f, gy = (g[1] - '0') / 6.0f; q.push_back({ X + off + gx * h * 0.60f + (1 - gy) * h * 0.08f, y + dy + gy * h }); g += 2; } flush(); X += adv; } }
}

// ---------------------------------------------------------------- the skeleton. x: where the ball goes, y: up, z: his right
struct Foot { int ground; vec3 p; float a, yaw, b; };      // on the ground: p is under the ball of the foot, a how far the heel is up. In the air: p is the ankle, a how far the foot is stretched. yaw: toes out, b: toes bent up
struct Pose { const char* name; vec3 pel; float pyaw, cyaw, lean, side; Foot f[2]; vec3 hand[2]; float look; vec3 ball; bool has; float cx; };      // f and hand: 0 left, 1 right
static const float SHOE = 1.34f, THIGH = 0.44f, SHIN = 0.43f, BALL = 0.118f;
static Pose P[8] = {
    { "PUSH OFF",       { -1.02f, 0.93f, -0.42f }, 20,   4,  14,  -2, { { 0, { -0.52f, 0.34f, -0.44f }, 5, 0, 6 }, { 1, { -1.42f, 0, -0.33f }, 48, 12, 46 } }, { { -0.34f, -0.26f, -0.30f }, { 0.36f, -0.20f, 0.20f } }, 22, { 0, BALL, 0 }, true, -0.62f },
    { "STEP IN",        { -0.57f, 0.90f, -0.34f }, 28,   4,   4,  -7, { { 1, { 0.02f, 0, -0.33f }, -18, 0, 4 }, { 1, { -1.07f, 0, -0.20f }, 62, 12, 50 } }, { { 0.06f, 0.02f, -0.58f }, { 0.08f, -0.34f, 0.40f } }, 30, { 0, BALL, 0 }, true, -0.46f },
    { "WIND UP",        { -0.44f, 0.87f, -0.30f }, 34,  -2,  -7, -14, { { 1, { 0.03f, 0, -0.33f }, 0, 2, 0 }, { 0, { -1.03f, 0.62f, -0.12f }, 38, 8, 16 } }, { { 0.22f, 0.18f, -0.56f }, { -0.26f, -0.26f, 0.44f } }, 34, { 0, BALL, 0 }, true, -0.36f },
    { "SWING",          { -0.42f, 0.89f, -0.28f }, 14,   8,   2, -18, { { 1, { 0.03f, 0, -0.33f }, 0, 2, 0 }, { 0, { -0.76f, 0.30f, -0.06f }, 46, 14, 6 } }, { { 0.33f, 0.12f, -0.50f }, { -0.32f, -0.22f, 0.44f } }, 38, { 0, BALL, 0 }, true, -0.26f },
    { "HIT",            { -0.49f, 0.95f, -0.28f }, -4,  12,   8, -20, { { 1, { 0.03f, 0, -0.33f }, 4, 2, 4 }, { 0, { -0.305f, 0.292f, -0.01f }, 13, 14, -12 } }, { { 0.36f, 0.00f, -0.42f }, { -0.36f, -0.12f, 0.44f } }, 38, { 0.012f, BALL, 0 }, true, -0.14f },
    { "DRIVE THROUGH",  { -0.30f, 0.97f, -0.25f }, -20, 14,   3, -15, { { 1, { 0.03f, 0, -0.33f }, 20, 2, 20 }, { 0, { 0.29f, 0.42f, -0.06f }, 42, 10, 0 } }, { { 0.38f, -0.08f, -0.24f }, { -0.38f, 0.00f, 0.42f } }, 24, { 0.70f, 0.32f, 0.01f }, true, 0.02f },
    { "FOLLOW THROUGH", { -0.14f, 0.99f, -0.23f }, -30, 14,  -5,  -9, { { 1, { 0.04f, 0, -0.33f }, 46, 2, 46 }, { 0, { 0.60f, 0.86f, -0.16f }, 34, 4, 10 } }, { { 0.42f, -0.02f, -0.12f }, { -0.36f, 0.05f, 0.44f } }, 8, { 0, 0, 0 }, false, 0.16f },
    { "LAND",           { 0.30f, 0.92f, -0.20f }, -12,   8,  11,  -2, { { 1, { 0.04f, 0, -0.33f }, 60, 4, 50 }, { 1, { 0.78f, 0, -0.10f }, -16, 6, 4 } }, { { 0.32f, -0.26f, -0.20f }, { -0.30f, -0.34f, 0.28f } }, 4, { 0, 0, 0 }, false, 0.30f } };

static vec3 spin(vec3 v, vec3 k, float a) { const float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }
struct Body { M34 pel, chest, head, foot[2]; float bend[2]; vec3 hip[2], knee[2], ank[2], sho[2], elb[2], wri[2], neck; M34 hand[2]; };      // the axes of pelvis, chest and head: x his right, y up, z forward. A shoe: x outward, y up, z to the toes
static Mesh g_boot; static std::vector<vec3> g_bootLow;
static vec3 bent(vec3 p, float b) { const float BZ = 0.040f, BW = 0.060f, BY = -0.012f, s = p.z - BZ; if (fabsf(b) < 1e-3f || s <= 0) return p; const float a = b * tmin(s / BW, 1.0f), r = BW / b, h = p.y - BY, e = tmax(s - BW, 0.0f); return V(p.x, BY + r * (1 - cosf(a)) + h * cosf(a) + e * sinf(a), BZ + r * sinf(a) - h * sinf(a) + e * cosf(a)); }
static vec3 bentN(vec3 n, vec3 p, float b) { const float s = p.z - 0.040f; if (s <= 0) return n; const float a = b * tmin(s / 0.060f, 1.0f); return V(n.x, n.y * cosf(a) + n.z * sinf(a), n.z * cosf(a) - n.y * sinf(a)); }
static M34 frame(float yaw, float lean, float side) { vec3 f = V(cosf(yaw), 0, sinf(yaw)), u = V(0, 1, 0), r = cross(f, u); u = spin(u, f, side); r = spin(r, f, side); u = spin(u, r, -lean); f = spin(f, r, -lean); M34 m = { r, u, f, V(0, 0, 0) }; return m; }      // side < 0: leans to his left
static vec3 joint(vec3 a, vec3& b, float l1, float l2, vec3 hint, float* over = 0) {
    vec3 d = b - a; float l = len(d); const float most = (l1 + l2) * 0.995f; if (over) *over = l - most; if (l > most) { b = a + d * (most / l); d = b - a; l = most; } const vec3 u = d * (1 / l), h = norm(hint - u * dot(hint, u)); const float x = (l1 * l1 - l2 * l2 + l * l) / (2 * l); return a + u * x + h * sqrtf(tmax(0.0f, l1 * l1 - x * x));
}
static Body make(const Pose& q, int n) {
    Body B; B.pel = frame(q.pyaw * RAD, q.lean * 0.35f * RAD, q.side * 0.45f * RAD); B.pel.p = q.pel; B.chest = frame(q.cyaw * RAD, q.lean * RAD, q.side * RAD); B.chest.p = q.pel + B.pel.y * 0.10f + mix(B.pel.y, B.chest.y, 0.7f) * 0.36f; B.neck = at(B.chest, V(0, 0.085f, -0.01f));
    B.head = frame(q.cyaw * 0.3f * RAD, q.look * RAD, q.side * 0.45f * RAD); B.head.p = B.neck + mix(B.chest.y, B.head.y, 0.5f) * 0.185f + B.head.z * 0.025f;
    for (int i = 0; i < 2; i++) {
        const float s = i ? 1.0f : -1.0f; const Foot& F = q.f[i]; B.bend[i] = F.b * RAD; B.hip[i] = at(B.pel, V(s * 0.095f, 0, 0)); const vec3 fw = norm(B.pel.z + V(0.5f, 0.1f, 0) + B.pel.x * (s * 0.10f)); float over = 0;
        if (F.ground) { const vec3 h = V(cosf(s * F.yaw * RAD), 0, sinf(s * F.yaw * RAD)), up = V(0, 1, 0); const float a = F.a * RAD; const vec3 f = h * cosf(a) - up * sinf(a), u = up * cosf(a) + h * sinf(a), o = cross(h, up) * s; M34 m = { o * SHOE, u * SHOE, f * SHOE, V(0, 0, 0) }; m.p = F.p - turn(m, V(0, -0.04f, 0.07f)); float low = 9; for (vec3 v : g_bootLow) low = tmin(low, at(m, bent(v, B.bend[i])).y); m.p.y -= low; B.foot[i] = m; B.ank[i] = at(m, V(0, 0.082f, -0.040f)); B.knee[i] = joint(B.hip[i], B.ank[i], THIGH, SHIN, fw, &over); }
        else { B.ank[i] = F.p; B.knee[i] = joint(B.hip[i], B.ank[i], THIGH, SHIN, fw, &over); const vec3 d = norm(B.ank[i] - B.knee[i]); vec3 lat = norm(B.pel.x - d * dot(B.pel.x, d)); lat = spin(lat, d, s * F.yaw * RAD); const vec3 t = cross(lat, d); const float a = F.a * RAD; const vec3 f = t * cosf(a) + d * sinf(a), u = t * sinf(a) - d * cosf(a); M34 m = { lat * (s * SHOE), u * SHOE, f * SHOE, V(0, 0, 0) }; m.p = B.ank[i] - turn(m, V(0, 0.082f, -0.040f)); B.foot[i] = m; }
        float low = 9; for (vec3 v : g_bootLow) low = tmin(low, at(B.foot[i], bent(v, B.bend[i])).y); printf("  %d %-14s %s foot: lowest %.3f m%s\n", n + 1, q.name, i ? "right" : "left ", low, over > 0.002f ? ", LEG TOO SHORT" : "");
        B.sho[i] = at(B.chest, V(s * 0.178f, 0.035f, 0)); B.wri[i] = at(B.chest, V(q.hand[i].z, q.hand[i].y, q.hand[i].x)); B.elb[i] = joint(B.sho[i], B.wri[i], 0.285f, 0.255f, B.chest.y * -0.8f - B.chest.z * 0.6f + B.chest.x * (s * 0.35f));
        const vec3 a = norm(B.wri[i] - B.elb[i]); vec3 t = B.chest.z * 0.8f + B.chest.y * 0.7f; t = norm(t - a * dot(t, a)); M34 h = { t, a * -1.0f, cross(a, t) * -s, B.wri[i] }; B.hand[i] = h;      // x to the thumb, fingers along -y, z out of the palm
    }
    return B;
}

// ---------------------------------------------------------------- the body parts
enum Id { NONE, SHIRT, HEAD, HAIR, ARM, ARM2, SHORTS, LEG, LEG2, SOCK, SOCK2, GLOBE, PENTA, SH = 20 };      // SH + 10 * foot + the part of the shoe
struct Part { int id; std::function<float(vec3)> f; std::vector<vec3> pts; float pad; };
static float headF(vec3 q) {
    const vec3 a = V(fabsf(q.x), q.y, q.z); float d = ell(q - V(0, 0.025f, -0.008f), V(0.094f, 0.110f, 0.110f)); d = smin(d, ell(q - V(0, -0.062f, 0.030f), V(0.062f, 0.066f, 0.072f)), 0.04f); d = smin(d, cap(q, V(0, 0.004f, 0.100f), V(0, -0.028f, 0.118f), 0.010f, 0.017f), 0.012f); return smin(d, ell(a - V(0.097f, -0.012f, -0.008f), V(0.013f, 0.034f, 0.024f)), 0.006f);
}
static float hairF(vec3 q) {
    float d = ell(q - V(0, 0.040f, -0.018f), V(0.104f, 0.112f, 0.120f)); d = smax(d, 0.018f - 0.030f * fabsf(sinf(q.x * 62 + 0.5f)) * smooth(0, 0.06f, q.z) + 0.42f * q.z + (fabsf(q.x) > 0.08f ? 0.02f : 0.0f) - q.y, 0.012f);
    static const float T[7][3] = { { -0.055f, 0.030f, 0.035f }, { -0.020f, 0.050f, 0.050f }, { 0.020f, 0.052f, 0.052f }, { 0.055f, 0.034f, 0.040f }, { -0.035f, 0.015f, 0.036f }, { 0.035f, 0.016f, 0.036f }, { 0, -0.015f, 0.030f } }; for (auto& t : T) { const vec3 a = V(t[0], 0.118f, t[1]); d = smin(d, cap(q, a, a + V(t[0] * 0.25f, t[2], 0.028f), 0.026f, 0.004f), 0.014f); } return d;
}
static float handF(vec3 q) {
    q = q * (1 / 1.12f); float d = ell(q - V(0, -0.048f, 0), V(0.040f, 0.050f, 0.019f)); static const float X[4] = { 0.029f, 0.010f, -0.009f, -0.027f }, L[4] = { 0.060f, 0.068f, 0.062f, 0.048f }; for (int i = 0; i < 4; i++) { const vec3 a = V(X[i], -0.082f, 0), b = a + V(X[i] * 0.22f, -L[i] * 0.55f, 0.008f), c = b + V(X[i] * 0.05f, -L[i] * 0.45f, 0.022f); d = smin(d, tmin(cap(q, a, b, 0.0108f, 0.0100f), cap(q, b, c, 0.0100f, 0.0085f)), 0.004f); }
    const vec3 a = V(0.026f, -0.030f, 0.004f), b = V(0.056f, -0.058f, 0.014f), c = V(0.062f, -0.088f, 0.020f); return smin(d, tmin(cap(q, a, b, 0.0140f, 0.0118f), cap(q, b, c, 0.0118f, 0.0095f)), 0.010f) * 1.12f;
}
static std::vector<Part> parts(const Body& B) {
    std::vector<Part> o; const Body* b = new Body(B); const vec3 waist = b->pel.p + b->pel.y * 0.05f;
    o.push_back({ SHIRT, [b, waist](vec3 p) {
        const auto flatten = [b](vec3 v) { vec3 q = into(b->chest, v); q.z *= 1.42f; return q; }; const vec3 q = flatten(p), w = flatten(waist); float d = cap(q, V(0, 0.0f, 0), w, 0.158f, 0.150f); d = smin(d, cap(q, w, w + (w - V(0, 0, 0)) * 0.24f, 0.150f, 0.166f), 0.03f); d = smin(d, cap(q, V(-0.125f, 0.030f, 0), V(0.125f, 0.030f, 0), 0.080f, 0.080f), 0.05f); d *= 0.75f; d = smax(d, -(dot(p - b->pel.p, b->pel.y) + 0.004f), 0.008f);
        for (int i = 0; i < 2; i++) { const vec3 u = b->elb[i] - b->sho[i], e = b->sho[i] + u * 0.62f; float s = cap(p, b->sho[i], e, 0.066f, 0.080f); s = smax(s, dot(p - e, norm(u)), 0.006f); d = smin(d, s, 0.035f); }
        return smax(d, -cap(p, b->neck + b->chest.y * 0.012f, b->neck + b->chest.y * 0.2f, 0.060f, 0.10f), 0.008f); }, { b->sho[0], b->sho[1], b->elb[0], b->elb[1], b->neck, b->pel.p }, 0.20f });
    o.push_back({ HEAD, [b](vec3 p) { return smin(headF(into(b->head, p)), cap(p, b->neck - b->chest.y * 0.05f, b->head.p - b->head.y * 0.06f - b->head.z * 0.02f, 0.052f, 0.048f), 0.02f); }, { b->neck, b->head.p }, 0.17f });
    o.push_back({ HAIR, [b](vec3 p) { return hairF(into(b->head, p)); }, { b->head.p + b->head.y * 0.06f }, 0.20f });
    o.push_back({ SHORTS, [b](vec3 p) { vec3 q = into(b->pel, p); float d = ell(q - V(0, 0.015f, 0), V(0.172f, 0.115f, 0.128f)); for (int i = 0; i < 2; i++) { const vec3 u = b->knee[i] - b->hip[i], e = b->hip[i] + u * 0.64f; float s = cap(p, b->hip[i] + b->pel.y * 0.01f, e, 0.098f, 0.108f); d = smin(d, smax(s, dot(p - e, norm(u)), 0.006f), 0.02f); } return d; }, { b->hip[0], b->hip[1], b->knee[0], b->knee[1] }, 0.17f });
    for (int i = 0; i < 2; i++) {
        o.push_back({ ARM + i, [b, i](vec3 p) { float d = smin(cap(p, b->sho[i], b->elb[i], 0.050f, 0.040f), cap(p, b->elb[i], mix(b->elb[i], b->wri[i], 0.35f), 0.040f, 0.043f), 0.015f); d = smin(d, cap(p, mix(b->elb[i], b->wri[i], 0.35f), b->wri[i], 0.043f, 0.027f), 0.015f); return smin(d, handF(into(b->hand[i], p)), 0.014f); }, { b->sho[i], b->elb[i], b->wri[i], at(b->hand[i], V(0, -0.17f, 0)) }, 0.10f });
        const vec3 calf = mix(b->knee[i], b->ank[i], 0.30f), sd = norm(b->ank[i] - b->knee[i]), top = mix(b->knee[i], b->ank[i], 0.22f); const vec3 back = norm(cross(b->pel.x, sd)) * -0.020f; auto shin = [b, i, calf, back](vec3 p) { float d = cap(p, b->knee[i], calf, 0.050f, 0.050f); d = smin(d, cap(p, calf, b->ank[i], 0.050f, 0.037f), 0.02f); return smin(d, ell(p - calf - back, V(0.050f, 0.050f, 0.050f)) , 0.05f); };
        o.push_back({ LEG + i, [b, i, shin, top, sd](vec3 p) { float d = cap(p, b->hip[i], b->knee[i], 0.080f, 0.056f); return smin(d, smax(shin(p), dot(p - top, sd) - 0.05f, 0.01f), 0.02f); }, { b->hip[i], b->knee[i], calf }, 0.12f });
        o.push_back({ SOCK + i, [shin, top, sd](vec3 p) { const float h = dot(p - top, sd); return smax(shin(p) - 0.005f - 0.006f * smooth(0.045f, 0.040f, h), -h, 0.005f); }, { top, b->ank[i] }, 0.10f });
    }
    return o;
}

// ---------------------------------------------------------------- one drawing
struct View { vec3 r, u, d; };
static const View SIDE = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } }, FRONT = { { 0, 0, -1 }, { 0, 1, 0 }, { 1, 0, 0 } }, TOP = { { 1, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } };
struct Cell {
    Clip c; View v; vec3 mid; float K; int w, h; std::vector<float> z; std::vector<int> id; std::vector<vec3> n; u32 s;
    Cell(Clip c_, View v_, vec3 m, float k, u32 seed) : c(c_), v(v_), mid(m), K(k), s(seed) { w = c.x1 - c.x0; h = c.y1 - c.y0; z.assign((size_t)w * h, -1e9f); id.assign(z.size(), 0); n.assign(z.size(), V(0, 0, 0)); }
    P2 at2(vec3 p) const { p = p - mid; return { c.x0 + w * 0.5f + dot(p, v.r) * K, c.y0 + h * 0.5f - dot(p, v.u) * K }; }
    float deep(vec3 p) const { return dot(p - mid, v.d); }
    void solid(const Part& q) {
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, z1 = -1e9f, z0 = 1e9f; for (vec3 p : q.pts) { const P2 a = at2(p); const float e = q.pad * K, d = deep(p); x0 = tmin(x0, a.x - e); x1 = tmax(x1, a.x + e); y0 = tmin(y0, a.y - e); y1 = tmax(y1, a.y + e); z1 = tmax(z1, d + q.pad); z0 = tmin(z0, d - q.pad); }
        for (int y = tmax(0, (int)y0 - c.y0); y < tmin(h, (int)y1 - c.y0); y++) for (int x = tmax(0, (int)x0 - c.x0); x < tmin(w, (int)x1 - c.x0); x++) {
            const vec3 o = mid + v.r * ((x - w * 0.5f) / K) + v.u * ((h * 0.5f - y) / K); float t = z1; const size_t i = (size_t)y * w + x; bool hit = false; for (int k = 0; k < 90 && t > z0 && t > z[i]; k++) { const float d = q.f(o + v.d * t); if (d < 0.0012f) { hit = true; break; } t -= tmax(d * 0.8f, 0.0008f); } if (!hit || t <= z[i]) continue;
            const vec3 p = o + v.d * t; const float e = 0.003f; z[i] = t; id[i] = q.id; n[i] = norm(V(q.f(p + V(e, 0, 0)) - q.f(p - V(e, 0, 0)), q.f(p + V(0, e, 0)) - q.f(p - V(0, e, 0)), q.f(p + V(0, 0, e)) - q.f(p - V(0, 0, e)))); }
    }
    void shoe(const M34& m, float b, int foot) {
        for (size_t k = 0; k + 2 < g_boot.size(); k += 3) {
            const Vtx* t = &g_boot[k]; if (t->m == B_LACE) continue; P2 q[3]; float d[3]; vec3 nn[3]; for (int i = 0; i < 3; i++) { const vec3 l = V(t[i].x, t[i].y, t[i].z), p = at(m, bent(l, b)); q[i] = at2(p); q[i].x -= c.x0; q[i].y -= c.y0; d[i] = deep(p); nn[i] = turn(m, bentN(V(t[i].nx / 127.0f, t[i].ny / 127.0f, t[i].nz / 127.0f), l, b)); }
            const float A = (q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (q[1].y - q[0].y); if (fabsf(A) < 1e-9f) continue; const int x0 = tmax(0, (int)floorf(tmin(q[0].x, tmin(q[1].x, q[2].x)))), x1 = tmin(w - 1, (int)ceilf(tmax(q[0].x, tmax(q[1].x, q[2].x)))), y0 = tmax(0, (int)floorf(tmin(q[0].y, tmin(q[1].y, q[2].y)))), y1 = tmin(h - 1, (int)ceilf(tmax(q[0].y, tmax(q[1].y, q[2].y))));
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { const float a1 = ((x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (y - q[0].y)) / A, a2 = ((q[1].x - q[0].x) * (y - q[0].y) - (x - q[0].x) * (q[1].y - q[0].y)) / A, a0 = 1 - a1 - a2; if (a0 < -1e-3f || a1 < -1e-3f || a2 < -1e-3f) continue; const float D = d[0] * a0 + d[1] * a1 + d[2] * a2; const size_t i = (size_t)y * w + x; if (D <= z[i]) continue; z[i] = D; id[i] = SH + foot * 10 + t->m; n[i] = norm(nn[0] * a0 + nn[1] * a1 + nn[2] * a2); } }
    }
    static bool boot(int i) { return i >= SH; }
    static int same(int i) { if (i < SH) return i; const int f = (i - SH) / 10, p = (i - SH) % 10; return SH + f * 10 + (p == B_STUD ? B_PLATE : p == B_LINING ? B_COLLAR : p); }      // no lines between these
    void marker() {      // the only color on the sheet
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const size_t i = (size_t)y * w + x; if (!boot(id[i])) continue; const int p = (id[i] - SH) % 10; const float lit = dot(n[i], norm(v.d * 0.5f + v.u * 0.75f - v.r * 0.45f)), g = vnoise((x + y) * 0.22f, (x - y) * 0.018f, 77); vec3 k = p == B_PLATE ? V(1, 1, 1) : p == B_STUD ? V(0.08f, 0.08f, 0.09f) : p == B_LINING || p == B_COLLAR ? V(0.12f, 0.11f, 0.12f) : lit > 0.02f ? RED : REDD; if (p == B_PLATE && lit < -0.25f) k = V(0.80f, 0.80f, 0.81f); if (p == B_UPPER || p == B_TONGUE) k = mix(k, V(1, 0.42f, 0.30f), 0.22f * smooth(0.55f, 0.95f, g)); g_c[(size_t)(y + c.y0) * W + x + c.x0] = k; }
    }
    void clean() { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (id[(size_t)y * w + x] && !boot(id[(size_t)y * w + x])) { vec3& q = g_c[(size_t)(y + c.y0) * W + x + c.x0]; q = mix(q, V(0.99f, 0.99f, 0.985f), 0.92f); } }
    // hatching: slanted strokes wherever inside() says so
    template<class F> void hatch(F inside, float gap, float width, float dark, float slope) {
        for (float o = -h * fabsf(slope); o < w + h * fabsf(slope); o += gap * (0.8f + 0.4f * rnd01(s))) { Line q; auto flush = [&] { if (q.size() > 7) drag({ q.front(), q.back() }, width, dark, 0.7f, LEAD, c, s); q.clear(); }; for (int y = 0; y < h; y++) { const int x = (int)(o + (slope > 0 ? h - y : y) * fabsf(slope)); if (x < 0 || x >= w || !inside((size_t)y * w + x)) { flush(); continue; } q.push_back({ (float)(x + c.x0), (float)(y + c.y0) }); } flush(); }
    }
    // the outlines: where one thing ends and another begins, thinned to one pixel, followed, joined where they run on
    void outlines(float weight) {
        std::vector<u8> e(z.size(), 0); auto X = [&](int x, int y) -> u8& { return e[(size_t)y * w + x]; };
        for (int y = 1; y < h - 2; y++) for (int x = 1; x < w - 2; x++) { const size_t i = (size_t)y * w + x; for (size_t j : { i + 1, i + w }) { const int a = same(id[i]), b = same(id[j]); if (a != b || (a && fabsf(z[i] - z[j]) > (a >= SH ? 0.034f : 0.030f))) e[i] = 1; } }
        for (bool more = true; more; ) { more = false; for (int st = 0; st < 2; st++) { std::vector<size_t> del; for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { if (!X(x, y)) continue; const u8 p[9] = { X(x, y - 1), X(x + 1, y - 1), X(x + 1, y), X(x + 1, y + 1), X(x, y + 1), X(x - 1, y + 1), X(x - 1, y), X(x - 1, y - 1), X(x, y - 1) }; int b = 0, a = 0; for (int k = 0; k < 8; k++) { b += p[k]; a += !p[k] && p[k + 1]; } if (b < 2 || b > 6 || a != 1) continue; if (st ? (p[0] && p[2] && p[6]) || (p[0] && p[4] && p[6]) : (p[0] && p[2] && p[4]) || (p[2] && p[4] && p[6])) continue; del.push_back((size_t)y * w + x); } for (size_t i : del) e[i] = 0; if (!del.empty()) more = true; } }
        std::vector<Line> L; const int DX[8] = { 1, 0, -1, 0, 1, 1, -1, -1 }, DY[8] = { 0, 1, 0, -1, 1, -1, 1, -1 }; auto deg = [&](int x, int y) { int k = 0; for (int i = 0; i < 8; i++) k += X(x + DX[i], y + DY[i]) != 0; return k; };
        for (int pass = 0; pass < 2; pass++) for (int y = 1; y < h - 1; y++) for (int x = 1; x < w - 1; x++) { if (X(x, y) != 1 || (!pass && deg(x, y) != 1 && deg(x, y) < 3)) continue;
            for (int k = 0; k < 8; k++) { if (X(x + DX[k], y + DY[k]) != 1) continue; Line q; q.push_back({ (float)x, (float)y }); X(x, y) = 2; int a = x + DX[k], b = y + DY[k]; for (;;) { q.push_back({ (float)a, (float)b }); X(a, b) = 2; if (a < 2 || b < 2 || a > w - 3 || b > h - 3) break; int m = -1; for (int i = 0; i < 8; i++) if (X(a + DX[i], b + DY[i]) == 1) { m = i; break; } if (m < 0) break; a += DX[m]; b += DY[m]; } if (q.size() > 2) L.push_back(q); if (pass) break; } }
        auto dir = [](const Line& q, bool end) { const int n = (int)q.size(), k = tmin(n - 1, 9); const P2 a = end ? q[n - 1] : q[0], b = end ? q[n - 1 - k] : q[k]; const float l = tmax(dist(a, b), 1e-3f); return P2{ (a.x - b.x) / l, (a.y - b.y) / l }; };
        for (;;) { float best = 0.55f; int A = -1, B = -1; bool ea = false, eb = false; for (int i = 0; i < (int)L.size(); i++) for (int j = i + 1; j < (int)L.size(); j++) for (int k = 0; k < 4; k++) { const bool x = k & 1, y = (k & 2) != 0; const P2 a = x ? L[i].back() : L[i][0], b = y ? L[j].back() : L[j][0]; if (dist(a, b) > 4.5f) continue; const P2 u = dir(L[i], x), q = dir(L[j], y); const float d = -(u.x * q.x + u.y * q.y); if (d > best) { best = d; A = i; B = j; ea = x; eb = y; } } if (A < 0) break; if (!ea) std::reverse(L[A].begin(), L[A].end()); if (eb) std::reverse(L[B].begin(), L[B].end()); L[A].insert(L[A].end(), L[B].begin(), L[B].end()); L.erase(L.begin() + B); }
        for (Line& q : L) { if (q.size() < 9) continue; int shoe_ = 0, out = 0; for (P2 a : q) { const size_t i = (size_t)a.y * w + (size_t)a.x; bool sh = false, bg = false; for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) { const int k = id[i + dy * w + dx]; sh |= boot(k); bg |= !boot(k); } shoe_ += sh; out += bg; } const float n_ = (float)q.size(); const bool isShoe = shoe_ > n_ * 0.6f, rim = out > n_ * 0.5f; Line p = soft(q, 7); for (P2& a : p) { a.x += c.x0 + 0.5f; a.y += c.y0 + 0.5f; }
            sketch(p, weight * (isShoe ? rim ? 4.6f : 2.4f : 3.2f), isShoe ? 1.0f : 0.86f, isShoe ? V(0.04f, 0.04f, 0.05f) : LEAD, c, s, isShoe ? 0.55f : 1.0f); }
    }
    // a line on the surface, only where it is not hidden
    template<class D> void on(const std::vector<vec3>& p, float tol, D draw) { Line q; auto flush = [&] { if (q.size() > 1) draw(q); q.clear(); }; for (size_t i = 0; i + 1 < p.size(); i++) for (int k = 0; k < 6; k++) { const vec3 a = mix(p[i], p[i + 1], k / 5.0f); const P2 b = at2(a); const int x = (int)b.x - c.x0, y = (int)b.y - c.y0; if (x < 0 || y < 0 || x >= w || y >= h || deep(a) < z[(size_t)y * w + x] - tol) { flush(); continue; } q.push_back(b); } flush(); }
    void lines(const std::vector<vec3>& p, float wd, float dark, float tol = 0.012f, float shake = 0.6f, vec3 col = LEAD) { on(p, tol, [&](const Line& q) { if (wd > 1.95f || dist(q[0], q.back()) > 16) drag(q, wd, dark, shake, col, c, s); }); }
    void shoeLines(const M34& m, float b, const Boot& B, float k) {
        if (fabsf(b) > 0.10f) { static const float A[8] = { 4.75f, 4.35f, 3.95f, 3.55f, 13.25f, 13.65f, 14.05f, 14.45f }; for (int i = 0; i < 8; i++) { if (fabsf(b) < 0.3f && (i & 1)) continue; std::vector<vec3> q; const float top = i % 4 == 1 || i % 4 == 2 ? 0.62f : 0.50f; for (int j = 0; j <= 10; j++) q.push_back(at(m, bent(Boot::upper(A[i] / 18, lerpf(0.16f, top, j / 10.0f)), b))); lines(q, 2.3f * k, 0.95f, 0.010f, 0.4f, V(0.05f, 0.03f, 0.03f)); } }      // folds in the leather
        static const float Z[5] = { 0.0870f, 0.0755f, 0.0640f, 0.0525f, 0.0410f }; for (int i = 0; i < 5; i++) { const float hw = 0.0205f - i * 0.0004f; std::vector<vec3> q; for (int j = 0; j <= 8; j++) { const float x = Boot::mid(Z[i]) + hw * (j / 4.0f - 1), z_ = Z[i] + (j / 8.0f - 0.5f) * 0.004f; q.push_back(at(m, bent(V(x, B.topAt(x, z_) + 0.0022f, z_), b))); } lines(q, 4.4f * k, 1, 0.010f, 0.2f, V(0.06f, 0.05f, 0.05f)); lines(q, 2.6f * k, 1, 0.010f, 0.2f, V(1, 1, 1)); }
        for (int s_ = 0; s_ < 2; s_++) { std::vector<vec3> q; for (int j = 0; j <= 12; j++) { const float a = lerpf(6.0f, 8.6f, j / 12.0f) / 18; q.push_back(at(m, bent(Boot::upper(s_ ? 1 - a : a, lerpf(0.30f, 0.42f, j / 12.0f)), b))); } lines(q, 1.8f * k, 0.8f, 0.010f, 0.4f, V(0.05f, 0.03f, 0.03f)); }      // the seam round the heel
    }
};
static void dashes(P2 a, P2 b, float w, float o, const Clip& c, u32& s, float on = 13, float off = 9) { const float l = dist(a, b); for (float t = 0; t < l; t += on + off) { const float e = tmin(t + on, l); drag({ { lerpf(a.x, b.x, t / l), lerpf(a.y, b.y, t / l) }, { lerpf(a.x, b.x, e / l), lerpf(a.y, b.y, e / l) } }, w, o, 0.4f, LEAD, c, s, false); } }
static void arrow(P2 a, P2 b, float w, float o, const Clip& c, u32& s, float size = 15) { drag({ a, b }, w, o, 0.6f, LEAD, c, s, false); const float t = atan2f(b.y - a.y, b.x - a.x); for (int k = -1; k <= 1; k += 2) drag({ b, { b.x - size * cosf(t + k * 0.45f), b.y - size * sinf(t + k * 0.45f) } }, w, o, 0.4f, LEAD, c, s, false); }
static void ring(P2 m, float rx, float ry, float turn_, float w, float o, const Clip& c, u32& s, float shake = 2) { Line q; const float a0 = rnd01(s) * 6; for (int i = 0; i <= 44; i++) { const float a = a0 + i * 6.9f / 44, x = cosf(a) * rx, y = sinf(a) * ry; q.push_back({ m.x + x * cosf(turn_) - y * sinf(turn_), m.y + x * sinf(turn_) + y * cosf(turn_) }); } drag(q, w, o, shake, LEAD, c, s); }
// the angle between two directions on the paper, with its arc and the number at it
static void angle(P2 o, P2 a, P2 b, float r, float deg, const Clip& c, u32& s, float push = 26) {
    const float t0 = atan2f(a.y - o.y, a.x - o.x); float d = wrapAngle(atan2f(b.y - o.y, b.x - o.x) - t0); Line q; for (int i = 0; i <= 24; i++) { const float t = t0 + d * i / 24; q.push_back({ o.x + r * cosf(t), o.y + r * sinf(t) }); } drag(q, 9, 0.9f, 0, PAPER, c, s, false); drag(q, 3.0f, 1, 0.4f, LEAD, c, s, false);
    char m[16]; snprintf(m, sizeof m, "%.0f*", deg); if (deg < 30 && push > 0) { const float l = tmin(q[0].x, q.back().x); text(m, l - 12 - textW(m, 27), o.y + r - 32, 27, 3.2f, c, s, true, 1); return; } push = fabsf(push); const float t = t0 + d * 0.5f; text(m, o.x + (r + push) * cosf(t) - textW(m, 27) / 2, o.y + (r + push) * sinf(t) - 13, 27, 3.2f, c, s, true, 1);
}

static Body g_b[8]; static Boot* g_B;
static vec3 path(float t) { auto T = [](int i) { i = tmax(0, tmin(7, i)); return at(g_b[i].foot[1], bent(V(0, 0, 0.15f), g_b[i].bend[1])); }; const int i = (int)floorf(t); const float u = t - i; const vec3 a = T(i - 1), b = T(i), c = T(i + 1), d = T(i + 2); return b + ((c - a) + ((a * 2 - b * 5 + c * 4 - d) + ((b - c) * 3 + d - a) * u) * u) * (0.5f * u); }
static void ball(Cell& k, const Pose& q, bool hit, bool glass) {
    const float g = (1 + sqrtf(5.0f)) / 2; std::vector<vec3> I; for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) { I.push_back(norm(V(0, (float)a, b * g))); I.push_back(norm(V((float)a, b * g, 0))); I.push_back(norm(V(b * g, 0, (float)a))); } for (vec3& v : I) v = spin(spin(v, V(1, 0, 0), 0.4f), V(0, 0, 1), 0.35f - q.ball.x * 2); const float sx = hit ? 0.86f : 1, sy = hit ? 1.06f : 1;
    if (glass) { const P2 m = k.at2(q.ball); for (int i = 0; i < 2; i++) ring(m, BALL * k.K * sx, BALL * k.K * sy, 0, 2.6f, 0.85f, k.c, k.s, 1.3f); for (vec3 v : I) if (dot(v, k.v.d) > 0.35f) { const P2 a = k.at2(q.ball + v * BALL); ring(a, 8, 8 * dot(v, k.v.d), 0, 1.6f, 0.5f, k.c, k.s, 0.6f); } return; }
    for (int y = 0; y < k.h; y++) for (int x = 0; x < k.w; x++) { vec3 o = k.mid + k.v.r * ((x - k.w * 0.5f) / k.K) + k.v.u * ((k.h * 0.5f - y) / k.K) - q.ball; const float a = dot(o, k.v.r) / (fabsf(k.v.r.x) > 0.5f ? sx : 1), b = dot(o, k.v.u) / sy, r2 = BALL * BALL - a * a - b * b; if (r2 < 0) continue; const vec3 v = norm(k.v.r * a + k.v.u * b + k.v.d * sqrtf(r2)); const float D = k.deep(q.ball) + sqrtf(r2); const size_t i = (size_t)y * k.w + x; if (D <= k.z[i] || (k.v.d.z > 0.5f && Cell::boot(k.id[i]))) continue; float best = 0; for (vec3 t : I) best = tmax(best, dot(t, v)); k.z[i] = D; k.n[i] = v; k.id[i] = best > 0.945f ? PENTA : GLOBE; }
}

static void figure(int f, int view, Clip c) {
    const Pose& q = P[f]; const Body& B = g_b[f]; const View& v = view == 0 ? SIDE : view == 1 ? FRONT : TOP; const float K = 268; const vec3 mid = view == 0 ? V(q.cx, 0.90f, 0) : view == 1 ? V(0, 0.90f, -0.20f) : V(q.cx, 0, -0.25f); Cell k(c, v, mid, K, 1000 + f * 31 + view * 7); u32& s = k.s;
    // the ground, and the spot the ball lay on
    if (view < 2) { const float y = k.at2(V(0, 0, 0)).y; for (int i = 0; i < 2; i++) drag({ { c.x0 + 22.0f + 12 * i, y + 1 }, { (c.x0 + c.x1) * 0.5f, y + 2 }, { c.x1 - 20.0f - 9 * i, y + 1 } }, 2.2f, 0.55f, 1.4f, LEAD, c, s); if (view == 0 && !(q.has && q.ball.x < 0.1f)) { const P2 a = k.at2(V(0, 0, 0)); drag({ { a.x - 8, a.y + 5 }, { a.x + 8, a.y + 17 } }, 2.4f, 0.8f, 0.4f, LEAD, c, s); drag({ { a.x + 8, a.y + 5 }, { a.x - 8, a.y + 17 } }, 2.4f, 0.8f, 0.4f, LEAD, c, s); } }
    else { P2 a = k.at2(V(q.cx - 1.05f, 0, 0)), b = k.at2(V(q.cx + 1.02f, 0, 0)); dashes(a, b, 1.8f, 0.5f, c, s); arrow({ b.x - 20, b.y }, b, 2.6f, 0.8f, c, s, 13); if (!(q.has && q.ball.x < 0.1f)) { const P2 m = k.at2(V(0, 0, 0)); drag({ { m.x - 7, m.y - 7 }, { m.x + 7, m.y + 7 } }, 2.4f, 0.8f, 0.4f, LEAD, c, s); drag({ { m.x + 7, m.y - 7 }, { m.x - 7, m.y + 7 } }, 2.4f, 0.8f, 0.4f, LEAD, c, s); } }
    for (const Part& p : parts(B)) k.solid(p); for (int i = 0; i < 2; i++) k.shoe(B.foot[i], B.bend[i], i); const bool glass = view == 1; if (q.has && !glass) ball(k, q, f == 4, false);
    // shadows on the ground, a few strokes
    if (view == 0) for (int i = 0; i < 3; i++) { if (i == 2 ? !q.has || q.ball.y > 0.2f : q.f[i].ground == 0) continue; const P2 a = k.at2(i == 2 ? flat(q.ball) : flat(at(B.foot[i], V(0, 0, 0.05f)))); for (int j = 0; j < 7; j++) { const float x = a.x - 42 + j * 13; drag({ { x, a.y + 5 }, { x - 9, a.y + 13 } }, 1.8f, 0.5f, 0.5f, LEAD, c, s); } }
    k.clean(); k.marker();
    // the rough underneath: head, ribs, hips, the bones and the joints, left standing the way they are on a rough
    { auto li = [&](vec3 a, vec3 b) { drag({ k.at2(a), k.at2(b) }, 2.0f, 0.20f, 2.2f, LEAD, c, s); }; ring(k.at2(B.head.p), 0.112f * K, 0.128f * K, 0, 1.8f, 0.24f, c, s, 3); ring(k.at2(B.chest.p - B.chest.y * 0.05f), 0.15f * K, (view == 2 ? 0.17f : 0.19f) * K, 0, 1.8f, 0.17f, c, s, 4); li(B.neck, B.pel.p); li(B.sho[0], B.sho[1]); li(B.hip[0], B.hip[1]); for (int i = 0; i < 2; i++) { li(B.hip[i], B.knee[i]); li(B.knee[i], B.ank[i]); li(B.sho[i], B.elb[i]); li(B.elb[i], B.wri[i]); ring(k.at2(B.knee[i]), 14, 14, 0, 1.7f, 0.24f, c, s, 1.5f); ring(k.at2(B.elb[i]), 10, 10, 0, 1.7f, 0.22f, c, s, 1.2f); } }
    const vec3 sun = norm(V(0.25f, 0.75f, 0.35f) + v.d * 0.35f - v.r * 0.5f); const auto& id = k.id; const auto& n = k.n; auto dark = [&](size_t i, float a) { return dot(n[i], sun) < a; };
    k.hatch([&](size_t i) { return id[i] == HAIR; }, 4.6f, 2.6f, 0.72f, 0.55f); k.hatch([&](size_t i) { return id[i] == SHORTS; }, 8.5f, 1.9f, 0.42f, 0.8f); k.hatch([&](size_t i) { return id[i] == SHORTS && dark(i, 0.12f); }, 7.0f, 1.9f, 0.45f, -0.7f); k.hatch([&](size_t i) { return id[i] == PENTA; }, 3.0f, 2.4f, 0.85f, 0.6f);
    k.hatch([&](size_t i) { return id[i] && id[i] != HAIR && id[i] != SHORTS && id[i] != PENTA && !Cell::boot(id[i]) && dark(i, -0.05f); }, 8.5f, 1.7f, 0.38f, 0.8f); k.hatch([&](size_t i) { return (id[i] == LEG || id[i] == SOCK || id[i] == ARM) && view == 0; }, 10, 1.5f, 0.25f, 0.8f);      // the far side is a little grayer
    k.outlines(1);
    for (int i = 0; i < 2; i++) k.shoeLines(B.foot[i], B.bend[i], *g_B, 0.95f);
    // the face
    { const M34& h = B.head; auto skin = [&](float x, float y) { vec3 p = V(x, y, 0.2f); for (int i = 0; i < 40; i++) { const float d = headF(p); if (d < 0.001f) break; p.z -= d * 0.8f; } return at(h, p + V(0, 0, 0.002f)); }; for (int e = -1; e <= 1; e += 2) { k.lines({ skin(e * 0.036f, 0.022f), skin(e * 0.036f, -0.002f) }, 5.6f, 1, 0.012f, 0.1f); k.lines({ skin(e * 0.016f, 0.040f), skin(e * 0.036f, 0.049f), skin(e * 0.060f, 0.043f) }, 3.0f, 0.95f, 0.014f, 0.3f); } if (f == 4 || f == 5) { k.lines({ skin(-0.026f, -0.064f), skin(0, -0.058f), skin(0.026f, -0.064f), skin(0.014f, -0.082f), skin(-0.014f, -0.082f), skin(-0.026f, -0.064f) }, 2.4f, 0.9f, 0.014f, 0.2f); } else k.lines({ skin(-0.026f, -0.068f), skin(0, -0.071f), skin(0.030f, -0.064f) }, 2.6f, 0.9f, 0.014f, 0.2f); }
    // folds: across the shirt from the shoulder to the hip that is pulled, and out of the crotch
    { const auto all = parts(B); auto lie = [&](const Part& p, vec3 a) { vec3 e = a + v.d * 0.45f; for (int i = 0; i < 60; i++) { const float d = p.f(e); if (d < 0.002f) break; e = e - v.d * (d * 0.8f); } return e; }; for (int i = 0; i < 4; i++) { std::vector<vec3> l; const vec3 a = mix(B.sho[1], B.sho[0], 0.25f + 0.12f * i) - B.chest.y * (0.10f + 0.03f * i), b = mix(B.hip[0], B.hip[1], 0.25f + 0.1f * i) + B.pel.y * (0.15f - 0.03f * i); const float u0 = 0.15f + 0.1f * (i & 1), u1 = u0 + 0.45f; for (int j = 0; j <= 8; j++) l.push_back(lie(all[0], mix(a, b, lerpf(u0, u1, j / 8.0f)) + B.chest.x * (0.02f * sinf(j * 0.4f)))); if (view < 2) k.lines(l, 1.9f, 0.5f, 0.03f, 1.0f); }
      for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) { std::vector<vec3> l; for (int m = 0; m <= 6; m++) l.push_back(lie(all[3], mix(B.pel.p - B.pel.y * 0.05f, mix(B.hip[i], B.knee[i], 0.30f + 0.18f * j), 0.25f + m / 8.0f))); k.lines(l, 1.9f, 0.55f, 0.03f, 0.8f); } }
    if (q.has && glass) ball(k, q, false, true);      // see-through, so that it never hides a shoe
    if (view == 0 && f > 0 && f < 5) ring(k.at2(q.ball), BALL * K * (f == 4 ? 0.86f : 1), BALL * K * (f == 4 ? 1.06f : 1), 0, 2.8f, 0.9f, c, s, 0.8f);
    // where the shoe came from, and where the ball goes
    if (view != 1 && f > 0) { Line l; const float t0 = f - (f == 4 || f == 5 ? 0.9f : 0.75f); for (int i = 0; i <= 30; i++) l.push_back(k.at2(path(lerpf(t0, f - 0.12f, i / 30.0f)))); l = even(l, 4); for (size_t i = 0; i + 4 < l.size(); i += 7) drag(Line(l.begin() + i, l.begin() + i + 4), 2.4f, 0.55f, 0.5f, LEAD, c, s, false); }
    if (q.has && f == 5 && view != 1) for (int i = -1; i <= 1; i++) { const P2 a = k.at2(q.ball); const float t = view == 0 ? 0.36f : 0.0f; auto R = [&](float x, float y) { return P2{ a.x + x * cosf(t) + y * sinf(t), a.y - x * sinf(t) + y * cosf(t) }; }; drag({ R(-46, i * 17.0f), R(-88 + 12.0f * abs(i), i * 17.0f) }, 2.4f, 0.75f, 0.6f, LEAD, c, s); }
    if (f == 4 && view == 0) { const P2 a = k.at2(V(-0.115f, 0.15f, 0)); for (int i = 0; i < 4; i++) { const float t = (-60 - i * 24.0f) * RAD; drag({ { a.x + 36 * cosf(t), a.y + 36 * sinf(t) }, { a.x + 60 * cosf(t), a.y + 60 * sinf(t) } }, 3.2f, 0.95f, 0.4f, LEAD, c, s); } }
    // the angles
    char m[64]; float ty = (float)c.y1 - 46; auto under = [&](const char* t) { text(t, (c.x0 + c.x1) / 2 - textW(t, 23) / 2, ty, 23, 2.6f, c, s, true); };
    if (view < 2) {
        const vec3 h = B.hip[1], a = B.ank[1]; const P2 o = k.at2(h), e = k.at2(a); const float l = tmax(dist(o, e), 1.0f), g = atan2f(e.x - o.x, e.y - o.y) / RAD, r = clampf(l * 0.62f, (view ? 0.45f : 0.26f) * K, 0.50f * K); const P2 far_ = { o.x + (e.x - o.x) / l * tmax(l, r + 20), o.y + (e.y - o.y) / l * tmax(l, r + 20) };
        dashes(o, { o.x, o.y + r + 34 }, 2.2f, 0.85f, c, s); drag({ o, far_ }, 7.5f, 0.75f, 0, PAPER, c, s, false); drag({ o, far_ }, 3.2f, 1, 0.4f, LEAD, c, s, false); ring(o, 6, 6, 0, 3, 1, c, s, 0.3f); angle(o, { o.x, o.y + 10 }, e, r, fabsf(g), c, s, 26);
        if (view == 0) { const float kn = acosf(clampf(dot(norm(B.hip[1] - B.knee[1]), norm(B.ank[1] - B.knee[1])), -1, 1)) / RAD; snprintf(m, sizeof m, "LEG %.0f* %s   KNEE %.0f*", fabsf(g), g < 0 ? "BACK" : "FORWARD", kn); } else { const vec3 t = B.neck - B.pel.p; snprintf(m, sizeof m, "LEG %.0f* %s   BODY LEANS %.0f*", fabsf(g), g < 0 ? "OUT" : "ACROSS", fabsf(atan2f(t.z, t.y)) / RAD); } under(m);
    } else {
        const P2 a = k.at2(B.hip[0]), b = k.at2(B.hip[1]), o = k.at2(B.pel.p); const float l = dist(a, b), ux = (b.x - a.x) / l, uy = (b.y - a.y) / l, r = 0.40f * K; Line part; for (int i = 0; i <= 121; i++) { const float t = i / 60.0f - 1; const P2 p = { o.x + ux * r * t, o.y + uy * r * t }; const int in = id[(size_t)((int)p.y - c.y0) * k.w + (int)p.x - c.x0]; if (i == 121 || in == HAIR || in == HEAD) { if (part.size() > 3) { drag(part, 7.5f, 0.75f, 0, PAPER, c, s, false); drag(part, 3.2f, 1, 0.4f, LEAD, c, s, false); } part.clear(); } else part.push_back(p); }
 dashes(o, { o.x, o.y + r + 16 }, 2.2f, 0.85f, c, s); angle(o, { o.x, o.y + 9 }, { o.x + ux * 9, o.y + uy * 9 }, r * 0.88f, fabsf(q.pyaw), c, s, -24); snprintf(m, sizeof m, "HIPS %.0f* %s", fabsf(q.pyaw), q.pyaw > 0 ? "OPEN" : "TURNED THROUGH"); under(m);
    }
}
static void closeup(int f, int foot, Clip c) {      // the shoe alone, from the side
    const Body& B = g_b[f]; const float K = 640; const vec3 m = at(B.foot[foot], bent(V(0, 0.012f, 0.035f), B.bend[foot])); Cell k(c, SIDE, m, K, 5000 + f * 13 + foot); u32& s = k.s; for (const Part& p : parts(B)) if (p.id == SOCK + foot) { Part q = p; const vec3 a = B.ank[foot], d = norm(B.ank[foot] - B.knee[foot]); auto g = p.f; q.f = [g, a, d](vec3 x) { return smax(g(x), -dot(x - a, d) - 0.075f, 0.004f); }; k.solid(q); } k.shoe(B.foot[foot], B.bend[foot], foot);
    if (P[f].f[foot].ground) { const float y = k.at2(V(0, 0, 0)).y; drag({ { c.x0 + 14.0f, y + 2 }, { c.x1 - 14.0f, y + 2 } }, 2.4f, 0.6f, 1.2f, LEAD, c, s); for (int j = 0; j < 9; j++) { const float x = c.x0 + 60 + j * 20.0f; drag({ { x, y + 6 }, { x - 9, y + 15 } }, 1.8f, 0.45f, 0.5f, LEAD, c, s); } }
    k.clean(); k.marker(); k.hatch([&](size_t i) { return k.id[i] == SOCK + foot; }, 11, 1.8f, 0.35f, 0.8f); k.outlines(1.15f); k.shoeLines(B.foot[foot], B.bend[foot], *g_B, 1.7f);
    // the bend: a line along the sole behind the fold, one along the toes
    char t[48]; const int deg = (int)lroundf(fabsf(B.bend[foot]) / RAD); if (deg >= 9) { auto G = [&](vec3 p) { return k.at2(at(B.foot[foot], p)); }; const float y = -0.066f; const vec3 o3 = V(0, y, 0.066f); const P2 o = G(o3), a = G(o3 + V(0, 0, 0.075f)), h = G(o3 - V(0, 0, 0.12f)); const float b = B.bend[foot]; const P2 e = G(o3 + V(0, sinf(b), cosf(b)) * 0.11f); drag({ h, o }, 2.6f, 0.95f, 0.4f, LEAD, c, s, false); dashes(o, a, 2.0f, 0.8f, c, s, 9, 7); drag({ o, e }, 2.6f, 0.95f, 0.4f, LEAD, c, s, false); }
    const char* who = foot ? "KICKING SHOE" : "STANDING SHOE"; text(who, (c.x0 + c.x1) / 2 - textW(who, 19) / 2, c.y1 - 64.0f, 19, 2.4f, c, s, true); snprintf(t, sizeof t, deg < 1 ? "STRAIGHT" : B.bend[foot] > 0 ? "TOES UP %d*" : "TOES DOWN %d*", deg); text(t, (c.x0 + c.x1) / 2 - textW(t, 19) / 2, c.y1 - 34.0f, 19, 2.4f, c, s, true);
}

static void save(const std::wstring& path_, int x0, int y0, int w, int h) {
    Gdiplus::Bitmap b(w, h, PixelFormat24bppRGB); Gdiplus::BitmapData d; Gdiplus::Rect r(0, 0, w, h); b.LockBits(&r, Gdiplus::ImageLockModeWrite, PixelFormat24bppRGB, &d); for (int y = 0; y < h; y++) { u8* o = (u8*)d.Scan0 + (ptrdiff_t)y * d.Stride; for (int x = 0; x < w; x++) { const vec3 c = g_c[(size_t)(y + y0) * W + x + x0]; *o++ = b8(c.z); *o++ = b8(c.y); *o++ = b8(c.x); } } b.UnlockBits(&d);
    const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } }; const bool ok = b.Save(path_.c_str(), &png) == Gdiplus::Ok; printf("%s %ls\n", ok ? "saved" : "COULD NOT SAVE", path_.c_str());
}
int main() {
    Gdiplus::GdiplusStartupInput in; ULONG_PTR tok; Gdiplus::GdiplusStartup(&tok, &in, 0); Boot B(g_boot); g_B = &B; B.build(); for (size_t i = 0; i < g_boot.size(); i += 5) if (g_boot[i].y < 0) g_bootLow.push_back(V(g_boot[i].x, g_boot[i].y, g_boot[i].z)); for (int i = 0; i < 8; i++) g_b[i] = make(P[i], i);
    g_c.resize((size_t)W * H); g_tooth.resize(g_c.size()); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const size_t i = (size_t)y * W + x; const float t = clampf(vnoise(x * 0.55f, y * 0.55f, 21) * 0.6f + hashf(x, y, 22) * 0.4f, 0, 1); g_tooth[i] = t; g_c[i] = PAPER * (1 - 0.012f * floorf(t * 3)); }
    const int Y[5] = { 190, 875, 1560, 2080, 2470 }; u32 s = 77; const Clip all = { 0, 0, W, H };
    // the sheet: peg holes, title, boxes
    for (int i = 0; i < 3; i++) { const float x = W / 2 + (i - 1) * 560.0f; const bool round_ = i == 1; for (int y = 20; y < 76; y++) for (int a = -70; a <= 70; a++) { const float dx = tmax(0.0f, fabsf((float)a) - (round_ ? 0 : 40)), r = hypotf(dx, y - 48.0f); if (r < 22) g_c[(size_t)y * W + (int)x + a] = V(0.30f, 0.30f, 0.31f); } }
    text("STRIKING THE BALL", 74, 34, 62, 6.5f, all, s); text("RIGHT FOOT. 8 DRAWINGS, 3 VIEWS", 78, 122, 28, 3.2f, all, s); text("DASHED LINE - PATH OF THE SHOE", W - 800, 50, 26, 2.8f, all, s); text("ARC - ANGLE OF LEG / HIPS", W - 800, 94, 26, 2.8f, all, s);
    for (int r = 0; r < 5; r++) for (int i = 0; i < 2; i++) drag({ { LEFT - 10.0f + 6 * i, (float)Y[r] }, { W / 2.0f, Y[r] + 1.5f }, { LEFT + 8.0f * COL + 10 - 5 * i, (float)Y[r] } }, 3.0f, 0.6f, 1.6f, LEAD, all, s, false); for (int f = 0; f <= 8; f++) drag({ { LEFT + (float)f * COL, Y[0] - 8.0f }, { LEFT + f * COL + 1.0f, H / 2.0f }, { LEFT + (float)f * COL, Y[4] + 8.0f } }, 2.6f, 0.55f, 1.6f, LEAD, all, s, false);
    std::vector<std::function<void()>> jobs; for (int f = 0; f < 8; f++) { const int x = LEFT + f * COL; for (int v = 0; v < 3; v++) jobs.push_back([=] { figure(f, v, { x + 5, Y[v] + 5, x + COL - 5, Y[v + 1] - 5 }); }); for (int k = 0; k < 2; k++) jobs.push_back([=] { closeup(f, 1 - k, { x + 5 + k * (COL / 2), Y[3] + 5, x + 5 + k * (COL / 2) + COL / 2 - 7, Y[4] - 5 }); }); }
    std::atomic<int> next(0); std::vector<std::thread> th; for (int t = 0; t < 8; t++) th.emplace_back([&] { for (int i; (i = next++) < (int)jobs.size(); ) jobs[i](); }); for (auto& t : th) t.join();
    static const char* N[4] = { "SIDE", "FRONT", "TOP", "SHOES" }; for (int r = 0; r < 4; r++) for (int f = 0; f < 8; f++) { const float x = LEFT + f * COL + 40.0f, y = Y[r] + 40.0f; char m[8]; snprintf(m, sizeof m, "%d", f + 1); if (r < 3) { ring({ x, y }, 23, 23, 0, 2.8f, 0.85f, all, s, 1.2f); text(m, x - (f ? 9 : 3), y - 14, 28, 3.6f, all, s); } if (r == 0) text(P[f].name, x + 36, y - 13, 26, 3.0f, all, s); if (f == 0 && r) text(N[r], r == 3 ? x - 22 : x + 36, y - 13, 26, 3.4f, all, s); if (f == 0 && !r) text(N[0], x - 20, y + 36, 26, 3.4f, all, s); }
    CreateDirectoryW(L"art", 0); CreateDirectoryW(L"test_results", 0); save(L"art\\strike_sheet.png", 0, 0, W, H);
    for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) { wchar_t n[64]; swprintf(n, 64, L"test_results\\sheet_%d%d.png", r, k); save(n, LEFT + k * 2 * COL, Y[r], 2 * COL, Y[r + 1] - Y[r]); }
    return 0;
}
