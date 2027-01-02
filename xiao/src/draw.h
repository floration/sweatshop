// draw.h - everything visible, as flat triangles: black, white, and one color for each class. 3D meshes are projected here on the CPU; the figures are real 3D, only their color is flat.
#pragma once
#include "sim.h"
#include "vk.h"

static const u8 FONT_TTF[] = {
#include "font_determination.inc"
};
struct PixFont { int h, top, cap; int adv[95]; u32 rows[95][32]; bool ok; }; static PixFont g_pf;
static void loadFont(int px) {   // Determination at its 12 pixel base size, without smoothing
    DWORD nf = 0; AddFontMemResourceEx((void*)FONT_TTF, sizeof FONT_TTF, 0, &nf); const u8* d = FONT_TTF; const size_t Z = sizeof FONT_TTF; auto be16 = [&](size_t o) { return o + 2 <= Z ? (u32)(d[o] << 8 | d[o + 1]) : 0u; }; auto be32 = [&](size_t o) { return be16(o) << 16 | be16(o + 2); }; wchar_t face[64] = { 0 };
    for (u32 i = 0, nt = be16(4); i < nt; i++) { const size_t r = 12 + 16 * i; if (memcmp(d + r, "name", 4)) continue; const size_t t = be32(r + 8); for (u32 k = 0; k < be16(t + 2); k++) { const size_t e = t + 6 + 12 * k, s = t + be16(t + 4) + be16(e + 10); if (be16(e + 6) != 1 || be16(e) != 3) continue; int m = 0; for (u32 q = 0; q + 1 < be16(e + 8) && m < 63; q += 2) face[m++] = (wchar_t)be16(s + q); face[m] = 0; } }
    HFONT f = CreateFontW(-px, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face); HDC dc = CreateCompatibleDC(0); BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = 64; bi.bmiHeader.biHeight = -64; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); SelectObject(dc, bm); SelectObject(dc, f); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, 0);
    wchar_t got[64] = { 0 }; GetTextFaceW(dc, 64, got); g_pf.ok = nf && face[0] && !_wcsicmp(got, face); TEXTMETRICW tm; GetTextMetricsW(dc, &tm); g_pf.h = tmin((int)tm.tmHeight, 32); int top = 99, bot = 0;
    for (int c = 0; c < 95; c++) { memset(bits, 0, 64 * 64 * 4); wchar_t w = (wchar_t)(c + 32); TextOutW(dc, 0, 0, &w, 1); GdiFlush(); SIZE sz = {}; GetTextExtentPoint32W(dc, &w, 1, &sz); int right = 0; for (int y = 0; y < 32; y++) { u32 m = 0; for (int x = 0; x < 32; x++) if (((u32*)bits)[y * 64 + x] & 0xffffff) { m |= 1u << x; right = tmax(right, x + 1); } g_pf.rows[c][y] = m; if (c == 'H' - 32 && m) { top = tmin(top, y); bot = y; } } g_pf.adv[c] = tmin(32, right ? tmax((int)sz.cx, right + 1) : (int)sz.cx); }
    g_pf.top = top; g_pf.cap = bot - top + 1; DeleteDC(dc); DeleteObject(bm); DeleteObject(f);
}

struct Cam { float x = 0, y = 2, d = 14, up = 1.6f, ox = 0, oy = 0; };   // looks straight back from distance d at (x, y, 0), eye a little higher, so the tops of things show and uprights stay upright
struct Draw {
    std::vector<Vtx> world, over; Cam c; float W = 1, H = 1, S = 1, tx = 1, ty = .3f, time = 0; u32 seed = 1;
    void begin(float w, float h) { W = w; H = h; S = tmax(1.f, floorf(tmin(h / 540, w / 940))); ty = .30f; tx = ty * w / h; world.clear(); over.clear(); }
    Vtx put(vec3 p, float tone, float bias = 0) const { const float w = tmax(.3f, c.d - p.z), n = .3f, f = 300, k = f / (f - n); return { (p.x - c.x) / tx + c.ox * w, -(p.y - c.y - c.up + c.up * w / c.d) / ty + c.oy * w, w * (k - n * k / tmax(.31f, w + bias)), w, tone }; }
    vec3 px(vec3 p) const { Vtx v = put(p, 0); return V3((v.x / v.w * .5f + .5f) * W, (v.y / v.w * .5f + .5f) * H); }
    vec3 un(float x, float y) const { return V3(c.x + ((x / W * 2 - 1) - c.ox) * c.d * tx, c.y - ((y / H * 2 - 1) - c.oy) * c.d * ty); } float pxPer() const { return H * .5f / (c.d * ty); }
    void tri(vec3 a, vec3 b, vec3 d, float t, float bias = 0) { world.push_back(put(a, t, bias)); world.push_back(put(b, t, bias)); world.push_back(put(d, t, bias)); }
    void quad(vec3 a, vec3 b, vec3 d, vec3 e, float t, float bias = 0) { tri(a, b, d, t, bias); tri(a, d, e, t, bias); }
    void seg(vec3 a, vec3 b, float wpx, float t, float bias = 0) {   // a line in space with a fixed width on screen
        Vtx p = put(a, t, bias), q = put(b, t, bias); float dx = (q.x / q.w - p.x / p.w) * W, dy = (q.y / q.w - p.y / p.w) * H, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; const float nx = -dy / l * wpx / W, ny = dx / l * wpx / H, ex = dx / l * wpx / W * .5f, ey = dy / l * wpx / H * .5f;
        auto o = [](Vtx v, float x, float y) { v.x += x * v.w; v.y += y * v.w; return v; }; Vtx A = o(p, nx - ex, ny - ey), B = o(p, -nx - ex, -ny - ey), C = o(q, -nx + ex, -ny + ey), D = o(q, nx + ex, ny + ey); world.push_back(A); world.push_back(B); world.push_back(C); world.push_back(A); world.push_back(C); world.push_back(D); }
    // a limb: a tube with round ends
    void cap(vec3 a, vec3 b, float ra, float rb, float t, float bias = 0, bool flat = false) {
        const int M = 32; static float cs[2][M + 1], sn[2][M + 1]; if (!cs[0][0]) for (int q = 0; q < 2; q++) for (int i = 0, n = q ? M : 14; i <= n; i++) { cs[q][i] = cosf(i * 2 * PI / n); sn[q][i] = sinf(i * 2 * PI / n); } const int Q = tmax(ra, rb) * pxPer() > 9 * S ? 1 : 0, N = Q ? M : 14; vec3 d = b - a; float l = len(d); d = l > 1e-5f ? d * (1 / l) : V3(0, 1, 0); const vec3 u = norm(cross(d, fabsf(d.z) < .9f ? V3(0, 0, 1) : V3(1, 0, 0))), v = cross(d, u);
        Vtx r[2][M + 1]; int cur = 0; const int HR = Q ? 9 : 5, RINGS = flat ? 4 : HR * 2; for (int k = 0; k < RINGS; k++) { vec3 o; float rad; if (flat) { o = k < 2 ? a : b; rad = k == 1 ? ra : k == 2 ? rb : 0; } else if (k < HR) { const float g = k * PI / 2 / (HR - 1); o = a - d * (cosf(g) * ra); rad = sinf(g) * ra; } else { const float g = (k - HR) * PI / 2 / (HR - 1); o = b + d * (sinf(g) * rb); rad = cosf(g) * rb; }
            for (int i = 0; i <= N; i++) r[cur][i] = put(o + u * (cs[Q][i] * rad) + v * (sn[Q][i] * rad), t, bias); if (k) for (int i = 0; i < N; i++) { const Vtx& p = r[cur ^ 1][i], & q = r[cur ^ 1][i + 1], & s = r[cur][i + 1], & w = r[cur][i]; world.push_back(p); world.push_back(q); world.push_back(s); world.push_back(p); world.push_back(s); world.push_back(w); } cur ^= 1; } }
    // a flat shape with a rim, in space
    void shape(const vec3* p, int n, float fill, float rim, float wpx, float bias = 0) { vec3 m = V3(0, 0, 0); for (int i = 0; i < n; i++) m = m + p[i] * (1.f / n); for (int i = 0; i < n; i++) { tri(m, p[i], p[(i + 1) % n], fill, bias); seg(p[i], p[(i + 1) % n], wpx, rim, bias - .004f); } }
    void box(vec3 a, vec3 b, float wpx) {   // white with black edges, like the rooms in the cartoons
        const vec3 p[8] = { V3(a.x,a.y,a.z), V3(b.x,a.y,a.z), V3(b.x,b.y,a.z), V3(a.x,b.y,a.z), V3(a.x,a.y,b.z), V3(b.x,a.y,b.z), V3(b.x,b.y,b.z), V3(a.x,b.y,b.z) }; static const int F[6][4] = { { 4,5,6,7 }, { 0,1,2,3 }, { 3,2,6,7 }, { 0,1,5,4 }, { 0,4,7,3 }, { 1,5,6,2 } }, E[12][2] = { { 0,1 }, { 1,2 }, { 2,3 }, { 3,0 }, { 4,5 }, { 5,6 }, { 6,7 }, { 7,4 }, { 0,4 }, { 1,5 }, { 2,6 }, { 3,7 } };
        for (auto& f : F) quad(p[f[0]], p[f[1]], p[f[2]], p[f[3]], 1, .02f); for (auto& e : E) seg(p[e[0]], p[e[1]], wpx, 0, 0); }

    // ---- 2D on top, in window pixels
    Vtx flat(float x, float y, float t) const { return { x / W * 2 - 1, y / H * 2 - 1, 0, 1, t }; }
    void tri2(vec3 a, vec3 b, vec3 d, float t) { over.push_back(flat(a.x, a.y, t)); over.push_back(flat(b.x, b.y, t)); over.push_back(flat(d.x, d.y, t)); }
    void rect(float x, float y, float w, float h, float t) { const Vtx a = flat(x, y, t), b = flat(x + w, y, t), d = flat(x + w, y + h, t), e = flat(x, y + h, t); over.push_back(a); over.push_back(b); over.push_back(d); over.push_back(a); over.push_back(d); over.push_back(e); }
    void frame(float x, float y, float w, float h, float th, float t) { rect(x, y, w, th, t); rect(x, y + h - th, w, th, t); rect(x, y, th, h, t); rect(x + w - th, y, th, h, t); }
    void line(vec3 a, vec3 b, float w, float t) { vec3 d = b - a; d.z = 0; const float l = len(d); if (l < 1e-4f) return; d = d * (w * .5f / l); const vec3 n = V3(-d.y, d.x); tri2(a + n, a - n, b - n, t); tri2(a + n, b - n, b + n, t); }
    void disc(float x, float y, float r, float t, int n = 20) { for (int i = 0; i < n; i++) { const float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n; tri2(V3(x, y), V3(x + cosf(a) * r, y + sinf(a) * r), V3(x + cosf(b) * r, y + sinf(b) * r), t); } }
    static float textW(const char* s, float k) { float w = 0; for (; *s; s++) { const int ch = (u8)*s - 32; if (ch >= 0 && ch < 95) w += g_pf.adv[ch] * k; } return w; }
    void text(float x, float y, const char* s, float t, float k, int align = 0) { x = floorf(x - (align ? textW(s, k) * (align == 1 ? .5f : 1) : 0)); y = floorf(y) - g_pf.top * k; for (; *s; s++) { const int ch = (u8)*s - 32; if (ch < 0 || ch >= 95) continue; for (int r = 0; r < g_pf.h; r++) { const u32 m = g_pf.rows[ch][r]; for (int i = 0; i < 32;) { if (!(m >> i & 1)) { i++; continue; } int e = i; while (e < 32 && (m >> e & 1)) e++; rect(x + i * k, y + r * k, (e - i) * k, k, t); i = e; } } x += g_pf.adv[ch] * k; } }

    // ---- figures
    struct Look { float body, rim, limb; };   // a figure in the color of its class, or, when both players took the same class, a white one with a rim in that color
    static float tone(int who) { static const float C[4] = { 0, 2, 3, 4 }; return C[who & 3]; }   // rogue black, knight red, mystic blue, brawler green
    static Look look(int who, int hollow) { const float c = tone(who); Look l = { hollow ? 1.f : c, hollow ? c : 1.f, hollow ? .10f : .9f }; return l; }
    float ol() const { return tmax(.028f, 1.6f / pxPer()); }
    void part(vec3 a, vec3 b, float ra, float rb, const Look& l, bool flat = false) { const float o = ol(); cap(a, b, ra, rb, l.body, 0, flat); const vec3 d = norm(b - a) * (flat ? o : 0.f); cap(a - d, b + d, ra + o, rb + o, l.rim, l.limb, flat); }
    static vec3 at(vec3 v, float x, float y, int face, float z = 0) { return V3(x + face * v.x, y + v.y, v.z + z); }
    // flat shape facing the viewer, used for flames, leaves, stones and dust
    void blob(const vec3* p, int n, float fill, float z = .42f) { std::vector<vec3> q(p, p + n); for (vec3& v : q) v.z = z; shape(q.data(), n, fill, 0, 2 * S); }
    void flame(vec3 o, float ang, float l, float w, float fill) { const float c = cosf(ang), s = sinf(ang); static const float F[9][2] = { { 0,0 }, { .12f,.42f }, { .36f,.5f }, { .62f,.26f }, { 1,.10f }, { .74f,-.04f }, { .60f,-.24f }, { .34f,-.46f }, { .10f,-.38f } }; vec3 p[9]; for (int i = 0; i < 9; i++) { const float a = F[i][0] * l, b = F[i][1] * w; p[i] = V3(o.x + c * a - s * b, o.y + s * a + c * b); } blob(p, 9, fill); if (fill) { for (vec3& v : p) v = mixv(V3(o.x + c * l * .2f, o.y + s * l * .2f), v, .45f); blob(p, 9, 0, .44f); } }
    void element(int e, const Hit& h, float x, float y, int face, float k, float t, vec3 from, float fill) {   // drawn exactly where the hitbox is
        vec3 q[4]; float r; quadOf(h, x, y, face, k, q, r); const vec3 m = (q[0] + q[1] + q[2] + q[3]) * .25f; const float R = h.shape == SH_CIRCLE ? r : h.shape == SH_CAPSULE ? h.w * k + r : (h.w + h.h) * .5f * k; Rng g; g.s = 77 + (u32)(t / 2) * 7919 + 1; g.u(); const float away = atan2f(m.y - from.y, m.x - from.x);
        if (e == 4) for (int i = 0; i < 7; i++) { const float u = h.shape == SH_CIRCLE ? 0 : g.f(-1, 1); const vec3 c0 = mixv((q[0] + q[3]) * .5f, (q[1] + q[2]) * .5f, u * .5f + .5f); const float a = g.f(-PI, PI), s = g.f(.45f, .85f) * tmin(R, .7f); flame(V3(c0.x + cosf(a) * R * .35f, c0.y + sinf(a) * R * .3f), lerpf(PI / 2, away, .35f) + g.f(-.5f, .5f), s * 1.3f, s * .55f, fill); }
        if (e == 1) for (int i = 0; i < 3; i++) { const float r0 = R * (.55f + .22f * i), a0 = -face * t * .75f + i * 2.1f; vec3 p; for (int j = 0; j <= 12; j++) { const float a = a0 - face * j * .19f, rr = r0 * (1 - j * .012f); vec3 n = V3(m.x + cosf(a) * rr, m.y + sinf(a) * rr * .8f, .42f); if (j) seg(p, n, 2.6f * S * (1 - j / 14.f) + .6f, 0); p = n; } }
        if (e == 2) { for (int i = 0; i < 6; i++) { const float a = g.f(-PI, PI), d = R * g.f(.35f, 1.f), s = g.f(.09f, .20f) * tmin(1.4f, .6f + R * .5f); vec3 p[5]; const float w = g.f(0, 6); for (int j = 0; j < 5; j++) { const float b = w + j * 1.2566f, l = s * g.f(.7f, 1.2f); p[j] = V3(m.x + cosf(a) * d + cosf(b) * l, m.y + sinf(a) * d * .8f + sinf(b) * l); } blob(p, 5, fill); } }
        if (e == 3) { const vec3 b = face > 0 == (h.angle <= 90 || h.angle > 180) ? (m.x > x ? (q[1] + q[2]) * .5f : (q[1] + q[2]) * .5f) : (q[1] + q[2]) * .5f; const float l = tmax(.2f, len(b - from)); const vec3 d = (b - from) * (1 / l), n = V3(-d.y, d.x); vec3 o = from; o.z = .4f; for (int j = 1; j <= 14; j++) { const float u = j / 14.f; vec3 p = from + d * (l * u) + n * (sinf(u * 11 + t * .9f) * .07f * (1 - u * .5f)); p.z = .4f; seg(o, p, (4.2f - 2.2f * u) * S, 0); if (j % 3 == 1) { const float sd = j & 1 ? 1.f : -1.f; const vec3 f[4] = { p, p + d * .05f + n * (.10f * sd), p + d * .20f + n * (.15f * sd), p + d * .13f + n * (.03f * sd) }; blob(f, 4, fill, .41f); } o = p; } }
    }
    struct Fig { int who, hollow; float x, y; int face; float gnd; };
    void figure(const Pose& p, const Fig& f, Look l) {   // the plain stickman and nothing else: lines for limbs, a ball for a head. Hands and feet are cut off square
        const Body& b = BODY[f.who]; const Skel s = skeleton(p, b, f.gnd); const float k = b.size, L = b.limb * k, A = b.arm * k; auto T = [&](vec3 v) { return at(v, f.x, f.y, f.face); };
        for (int i = 0; i < 2; i++) { part(T(s.hp[i]), T(s.kn[i]), L, L, l); part(T(s.kn[i]), T(s.an[i]), L, L, l); part(T(s.an[i]), T(s.toe[i]) + norm(T(s.toe[i]) - T(s.an[i])) * (.05f * k), L, L, l, true); part(T(s.neck), T(s.sh[i]), A, A, l); part(T(s.sh[i]), T(s.el[i]), A, A, l); part(T(s.el[i]), T(s.ha[i]), A, A, l, true); }
        const float W0 = tmax(L, b.torso * k); part(T(s.hip), T(s.chest), W0, W0, l); part(T(s.chest), T(s.neck), W0, W0, l); const vec3 h = T(s.head); part(h, h, b.head * k, b.head * k, l);
    }
    vec3 tip(const Pose& p, const Fig& f, int which) { const Skel s = skeleton(p, BODY[f.who], f.gnd); const vec3 v = which == T_HANDF ? s.ha[0] : which == T_HANDB ? s.ha[1] : which == T_FOOTF ? s.toe[0] : s.toe[1]; return at(v, f.x, f.y, f.face); }
    // the streak behind a fist or a foot
    void smear(const Move& m, float t, const Pose& st, Fig f) {
        if (t < m.windup - .5f || t > m.windup + m.active + 3) return; const int N = 140; const float back = tmin(4.2f, tmin(t - m.windup + 1.6f, m.windup + m.active + 3.4f - t) * 1.5f); if (back <= .2f) return;
        for (int w = 1; w <= 8; w <<= 1) if (m.trail & w) { vec3 pa, pb; for (int i = 0; i <= N; i++) { const float u = i / (float)N, ft = t - back * u; const Pose p = poseAt(m, tmax(0.f, ft), st); vec3 a = tip(p, f, w), b; const Skel s = skeleton(p, BODY[f.who], f.gnd); const vec3 root = at(w & 3 ? s.sh[w == 2] : s.hp[w == 8], f.x, f.y, f.face); b = a + norm(root - a) * (.17f * (1 - u)); a = a + norm(a - root) * (.05f * (1 - u)); a.z -= .05f; b.z -= .05f; if (i) quad(pa, a, b, pb, 0, .05f); pa = a; pb = b; } }
    }
    // ---- hitbox drawings: thick rim and hatching = hits, thin rim = can be hit
    void outline(const vec3* q, float r, std::vector<vec3>& o) { const vec3 m = (q[0] + q[1] + q[2] + q[3]) * .25f; o.clear(); const int N = 40; if (r <= 0) { for (int i = 0; i < 4; i++) o.push_back(q[i]); return; } const vec3 a = (q[0] + q[3]) * .5f, b = (q[1] + q[2]) * .5f; vec3 d = b - a; const float l = len(d), base = l > 1e-5f ? atan2f(d.y, d.x) : 0; (void)m; for (int i = 0; i <= N / 2; i++) { const float g = base - PI / 2 + i * 2 * PI / N; o.push_back(b + V3(cosf(g), sinf(g)) * r); } for (int i = 0; i <= N / 2; i++) { const float g = base + PI / 2 + i * 2 * PI / N; o.push_back(a + V3(cosf(g), sinf(g)) * r); } }
    void hatch(const std::vector<vec3>& p, float gap, float w, float t) {   // p in pixels
        float lo = 1e9f, hi = -1e9f; for (vec3 v : p) { const float s = v.x + v.y; lo = tmin(lo, s); hi = tmax(hi, s); } for (float s = ceilf(lo / gap) * gap; s < hi; s += gap) { std::vector<float> x; for (size_t i = 0; i < p.size(); i++) { const vec3 a = p[i], b = p[(i + 1) % p.size()]; const float sa = a.x + a.y - s, sb = b.x + b.y - s; if ((sa < 0) != (sb < 0)) x.push_back(a.x + (b.x - a.x) * sa / (sa - sb)); } std::sort(x.begin(), x.end()); for (size_t i = 0; i + 1 < x.size(); i += 2) line(V3(x[i], s - x[i]), V3(x[i + 1], s - x[i + 1]), w, t); } }
    void hitBox(const Hit& h, float x, float y, int face, float k, bool sel) { vec3 q[4]; float r; quadOf(h, x, y, face, k, q, r); std::vector<vec3> o; outline(q, r, o); for (vec3& v : o) v = px(v); hatch(o, 9 * S, 3.4f * S, 1); hatch(o, 9 * S, 1.4f * S, 0); for (int pass = 0; pass < 2; pass++) for (size_t i = 0; i < o.size(); i++) line(o[i], o[(i + 1) % o.size()], (pass ? (sel ? 4.f : 2.4f) : (sel ? 7.f : 5.4f)) * S, (float)!pass); }
    void hurtBox(const Hurt& h, float x, float y, int face, float k, bool sel) { const float X = x + face * h.x * k, Y = y + h.y * k, w = h.w * k, e = h.h * k; const vec3 p[4] = { px(V3(X - w, Y - e)), px(V3(X + w, Y - e)), px(V3(X + w, Y + e)), px(V3(X - w, Y + e)) }; for (int i = 0; i < 4; i++) { const vec3 a = p[i], b = p[(i + 1) & 3]; line(a, b, (sel ? 5 : 3) * S, 1); const float l = len(b - a); for (float s = 0; s < l; s += 7 * S) line(a + (b - a) * (s / l), a + (b - a) * (tmin(l, s + 4 * S) / l), (sel ? 2.6f : 1.3f) * S, 0); } }

    // ---- the place: only what can be stood on
    void stage() { const float l = 2.2f * S; box(V3(-STAGE_W, -STAGE_D, -2.2f), V3(STAGE_W, 0, 2.2f), l); for (int i = 1; i < 4; i++) box(V3(PLATS[i].x - PLATS[i].hw, PLATS[i].y - .22f, -1.2f), V3(PLATS[i].x + PLATS[i].hw, PLATS[i].y, 1.2f), l); }
};
