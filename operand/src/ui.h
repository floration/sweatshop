// ui.h - letters (Warroom and Tactician from ../fonts, drawn into a sheet at the size they are needed), little pictures of every unit
// (the real models, drawn once by a small rasterizer in here), and panels, buttons and sliders.
#pragma once
#include "scene.h"

enum { T_HUGE, T_TITLE, T_HEAD, T_BIG, T_TEXT, T_SMALL, T_STYLES };
struct Rgba {
    float r, g, b, a;
};
static Rgba operator*(Rgba c, float a) {
    c.a *= a;
    return c;
}
static Rgba rgba(vec3 c, float a = 1) { return { c.x, c.y, c.z, a }; }
static const Rgba INK = { .95f, .93f, .87f, 1 }, DIM = { .66f, .66f, .62f, 1 }, AMB = { 1.0f, .72f, .20f, 1 }, BAD = { 1.0f, .36f, .24f, 1 }, GOOD = { .45f, .92f, .50f, 1 }, PANEL = { .045f, .055f, .065f, .88f }, LINE = { .95f, .90f, .75f, .22f }, SLOT = { .13f, .145f, .155f, .92f };

struct Letters {
    static const int SW = 2048, SH = 1024;
    struct Glyph {
        short x, y, w, h, ox, oy;
        float adv;
    };
    std::vector<u8> pix;
    Glyph g[T_STYLES][224];
    float up[T_STYLES], line[T_STYLES];
    char face[3][64];
    float made = 0;
    static bool nameOf(const u8* d, u32 n, char* out) { // the font's full name, out of its name table
        auto s = [&](u32 o) { return o + 1 < n ? (u32)(d[o] << 8 | d[o + 1]) : 0u; };
        u32 k = s(4), at = 0;
        for (u32 i = 0; i < k; i++)
            if (!memcmp(d + 12 + i * 16, "name", 4)) at = s(12 + i * 16 + 8) << 16 | s(12 + i * 16 + 10);
        if (!at) return false;
        u32 m = s(at + 2), str = at + s(at + 4);
        for (int want : { 4, 1 })
            for (u32 i = 0; i < m; i++) {
                u32 r = at + 6 + i * 12;
                if (s(r) != 3 || (int)s(r + 6) != want) continue;
                u32 l = s(r + 8) / 2, o = str + s(r + 10);
                l = tmin(l, 31u);
                for (u32 c = 0; c < l; c++) out[c] = (char)d[o + c * 2 + 1];
                out[l] = 0;
                return true;
            }
        return false;
    }
    void load() {
        for (int i = 0; i < 3; i++) {
            strcpy(face[i], "Arial");
            HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(101 + i), (LPCSTR)RT_RCDATA);
            if (!r) {
                LOG("font %d is missing", i);
                continue;
            }
            DWORD n = SizeofResource(0, r), got = 0;
            void* p = LockResource(LoadResource(0, r));
            AddFontMemResourceEx(p, n, 0, &got);
            if (!nameOf((const u8*)p, n, face[i])) LOG("font %d has no name", i);
            LOG("font: %s", face[i]);
        }
    }
    void make(float scale) {
        made = scale;
        static const struct {
            int face;
            float px;
        } ST[T_STYLES] = { { 0, 150 }, { 0, 62 }, { 0, 32 }, { 1, 27 }, { 2, 21 }, { 2, 17 } };
        pix.assign(SW * SH, 0);
        HDC dc = CreateCompatibleDC(0);
        int x = 1, y = 1, row = 0;
        for (int s = 0; s < T_STYLES; s++) {
            HFONT f = CreateFontA(-(int)tmax(9.0f, ST[s].px * scale + .5f), 0, 0, 0, FW_DONTCARE, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, 0, ANTIALIASED_QUALITY, 0, face[ST[s].face]);
            HGDIOBJ old = SelectObject(dc, f);
            TEXTMETRICA tm;
            GetTextMetricsA(dc, &tm);
            up[s] = (float)tm.tmAscent, line[s] = (float)tm.tmHeight;
            for (int c = 32; c < 256; c++) {
                Glyph& q = g[s][c - 32];
                memset(&q, 0, sizeof q);
                if (c > 126 && c != 0xB7 && c != 0xD7 && (c != 0x97 - 0)) continue;
                if (s == T_HUGE && !(c == ' ' || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ':')) continue;
                GLYPHMETRICS m;
                MAT2 id = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } };
                DWORD n = GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, 0, 0, &id);
                if (n == GDI_ERROR) continue;
                q.adv = (float)m.gmCellIncX;
                if (!n) continue;
                std::vector<u8> b(n);
                GetGlyphOutlineA(dc, c, GGO_GRAY8_BITMAP, &m, n, b.data(), &id);
                int w = m.gmBlackBoxX, h = m.gmBlackBoxY, st = (w + 3) & ~3;
                if (x + w + 2 > SW) x = 1, y += row + 2, row = 0;
                if (y + h + 2 > SH) {
                    LOG("the sheet of letters is full at scale %.2f", scale);
                    break;
                }
                for (int j = 0; j < h; j++)
                    for (int i = 0; i < w; i++) pix[(size_t)(y + j) * SW + x + i] = (u8)tmin(255, b[(size_t)j * st + i] * 255 / 64);
                q.x = (short)x, q.y = (short)y, q.w = (short)w, q.h = (short)h, q.ox = (short)m.gmptGlyphOrigin.x, q.oy = (short)m.gmptGlyphOrigin.y;
                x += w + 2;
                row = tmax(row, h);
            }
            SelectObject(dc, old);
            DeleteObject(f);
        }
        DeleteDC(dc);
    }
    float width(int s, const char* t, const char* end = 0) const {
        float w = 0;
        for (; *t && t != end; t++)
            if ((u8)*t >= 32) w += g[s][(u8)*t - 32].adv;
        return w;
    }
};

// ---- pictures
enum { IC_MOVE, IC_ATTACK, IC_STOP, IC_HOLD, IC_PATROL, IC_DEPLOY, IC_BUILD, IC_RALLY, IC_REPAIR, IC_CANCEL, IC_CUT, IC_WEAPONS, IC_PLATING, IC_SEED, IC_MOTORS, IC_CLOCK, IC_MEND, IC_SCAN, IC_BARRAGE, IC_ORE, IC_GRAIN, IC_FLUX, IC_MEN, IC_CHARGE, IC_IDLE, IC_ARMY, IC_GATHER, IC_SKULL, IC_SYMS };
struct Icons {
    static const int S = 96, COLS = 21, ROWS = PLAYERS + 4; // the last two rows: a picture of every world, two cells wide and high
    std::vector<u32> pix;
    std::vector<float> zb;
    // a model through a long lens, from ahead, above and to the left
    void model(int kind, int player, const models::Builder& mb) {
        static std::vector<Inst> near_[M_COUNT];
        for (auto& l : near_) l.clear();
        Stage st;
        st.near_ = st.far_ = near_;
        st.tint = TEAMCOL[player];
        Pose p;
        p.kind = kind, p.moving = .0f, p.aim = V(0, 0, 1), p.grow = .9f, p.time = 1.2f, p.id = 3;
        pose(st, p);
        const int SS = 3, N = S * SS;
        std::vector<vec3> col((size_t)N * N, V(0, 0, 0));
        zb.assign((size_t)N * N, -1e9f);
        vec3 f = norm(V(-.62f, -.52f, -.78f)), r = norm(cross(f, V(0, 1, 0))), u = cross(r, f);
        const vec3 L = norm(V(-.1f, .8f, .55f)), L2 = norm(V(.9f, .1f, -.2f));
        float lo[2] = { 1e9f, 1e9f }, hi[2] = { -1e9f, -1e9f };
        struct T {
            vec3 p[3], n[3], c;
            int mat;
        };
        std::vector<T> tris;
        for (int m = 0; m < M_COUNT; m++)
            for (const Inst& i : near_[m]) {
                Xf x = { V(i.r[0], i.r[1], i.r[2]), V(i.r[4], i.r[5], i.r[6]), V(i.r[8], i.r[9], i.r[10]), V(i.r[3], i.r[7], i.r[11]) };
                for (u32 k = 0; k + 2 < mb.range[m].count; k += 3) {
                    T t;
                    bool deep = false;
                    for (int c = 0; c < 3; c++) {
                        const Vtx& v = mb.v[mb.range[m].first + k + c];
                        if (v.p[1] < -1.5f && isBuilding(kind)) deep = true;
                        vec3 q = mul(x, V(v.p[0], v.p[1], v.p[2]));
                        t.p[c] = V(dot(q, r), dot(q, u), dot(q, f));
                        t.n[c] = norm(rot(x, V(v.n[0], v.n[1], v.n[2]) * (1 / 127.0f)));
                        t.c = V(v.c[0], v.c[1], v.c[2]) * (1 / 255.0f);
                        if (!v.c[3]) t.c = V(t.c.x * i.tint[0], t.c.y * i.tint[1], t.c.z * i.tint[2]);
                        t.mat = v.n[3];
                    }
                    if (deep) continue; // foundations
                    for (int c = 0; c < 3; c++) lo[0] = tmin(lo[0], t.p[c].x), hi[0] = tmax(hi[0], t.p[c].x), lo[1] = tmin(lo[1], t.p[c].y), hi[1] = tmax(hi[1], t.p[c].y);
                    tris.push_back(t);
                }
            }
        if (tris.empty()) return;
        float s = N * .92f / tmax(hi[0] - lo[0], hi[1] - lo[1]), ox = N * .5f - (lo[0] + hi[0]) * .5f * s, oy = N * .5f + (lo[1] + hi[1]) * .5f * s;
        for (const T& t : tris) {
            float x[3], y[3];
            for (int c = 0; c < 3; c++) x[c] = ox + t.p[c].x * s, y[c] = oy - t.p[c].y * s;
            float A = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
            if (fabsf(A) < 1e-6f) continue;
            int x0 = tmax(0, (int)floorf(tmin(x[0], tmin(x[1], x[2])))), x1 = tmin(N - 1, (int)ceilf(tmax(x[0], tmax(x[1], x[2]))));
            int y0 = tmax(0, (int)floorf(tmin(y[0], tmin(y[1], y[2])))), y1 = tmin(N - 1, (int)ceilf(tmax(y[0], tmax(y[1], y[2]))));
            for (int j = y0; j <= y1; j++)
                for (int i = x0; i <= x1; i++) {
                    float px = i + .5f, py = j + .5f;
                    float b1 = ((px - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (py - y[0])) / A, b2 = ((x[1] - x[0]) * (py - y[0]) - (px - x[0]) * (y[1] - y[0])) / A, b0 = 1 - b1 - b2;
                    if (b0 < -.001f || b1 < -.001f || b2 < -.001f) continue;
                    float z = -(t.p[0].z * b0 + t.p[1].z * b1 + t.p[2].z * b2);
                    size_t at = (size_t)j * N + i;
                    if (z <= zb[at]) continue;
                    zb[at] = z;
                    vec3 n = norm(t.n[0] * b0 + t.n[1] * b1 + t.n[2] * b2), h = norm(L - f);
                    float sp = powf(tmax(0.0f, dot(n, h)), t.mat > 60 ? 60.0f : 18.0f);
                    vec3 c = t.c * (.34f + 1.05f * tmax(0.0f, dot(n, L)) + .30f * tmax(0.0f, dot(n, L2)));
                    if (t.mat > 100) c = t.c * 1.25f;
                    else c += V(1, 1, 1) * sp * (t.mat > 30 ? .45f : .10f);
                    col[at] = c;
                }
        }
        const int X = kind * S, Y = player * S;
        for (int j = 0; j < S; j++)
            for (int i = 0; i < S; i++) {
                vec3 c = V(0, 0, 0);
                int k = 0;
                for (int b = 0; b < SS; b++)
                    for (int a = 0; a < SS; a++) {
                        size_t at = (size_t)(j * SS + b) * N + i * SS + a;
                        if (zb[at] > -1e8f) c += col[at], k++;
                    }
                if (!k) continue;
                c = c * (1.0f / k);
                auto q = [](float v) { return (u32)(powf(clampf(v, 0, 1), 1 / 2.2f) * 255 + .5f); };
                pix[(size_t)(Y + j) * S * COLS + X + i] = q(c.x) | q(c.y) << 8 | q(c.z) << 16 | (u32)(k * 255 / (SS * SS)) << 24;
            }
    }
    // symbols: a yes or no for every point of -1..1
    static bool symbol(int k, float x, float y) {
        auto seg = [&](float ax, float ay, float bx, float by, float r) {
            float dx = bx - ax, dy = by - ay, t = clampf(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0, 1);
            float qx = x - ax - dx * t, qy = y - ay - dy * t;
            return qx * qx + qy * qy < r * r;
        };
        auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy) {
            float a = (bx - ax) * (y - ay) - (by - ay) * (x - ax), b = (cx - bx) * (y - by) - (cy - by) * (x - bx), c = (ax - cx) * (y - cy) - (ay - cy) * (x - cx);
            return (a >= 0 && b >= 0 && c >= 0) || (a <= 0 && b <= 0 && c <= 0);
        };
        auto box = [&](float ax, float ay, float bx, float by) { return x > ax && x < bx && y > ay && y < by; };
        float r = sqrtf(x * x + y * y), a = atan2f(y, x);
        switch (k) { // y runs down
        case IC_MOVE: return seg(-.65f, .45f, .25f, -.15f, .13f) || tri(.75f, -.5f, .02f, -.42f, .42f, .22f);
        case IC_ATTACK: return (r < .72f && r > .54f) || seg(-.95f, 0, -.38f, 0, .09f) || seg(.95f, 0, .38f, 0, .09f) || seg(0, -.95f, 0, -.38f, .09f) || seg(0, .95f, 0, .38f, .09f) || r < .12f;
        case IC_STOP: return tmax(fabsf(x), fabsf(y)) < .58f && fabsf(x) + fabsf(y) < .86f;
        case IC_HOLD: return y > -.75f && y < .8f && fabsf(x) < .62f * (y < .05f ? 1 : sqrtf(tmax(0.0f, 1 - (y - .05f) * (y - .05f) / .56f))) && !(fabsf(x) < .10f && y > -.45f && y < .42f) && !(fabsf(y + .1f) < .10f && fabsf(x) < .34f);
        case IC_PATROL: return seg(-.55f, -.3f, .35f, -.3f, .10f) || tri(.8f, -.3f, .3f, -.62f, .3f, .02f) || seg(.55f, .35f, -.35f, .35f, .10f) || tri(-.8f, .35f, -.3f, .03f, -.3f, .67f);
        case IC_DEPLOY: return seg(-.15f, .25f, .5f, -.7f, .13f) || box(-.45f, .15f, .45f, .4f) || seg(-.35f, .4f, -.8f, .8f, .09f) || seg(.35f, .4f, .8f, .8f, .09f);
        case IC_BUILD: return seg(-.65f, .7f, .1f, -.05f, .12f) || (fabsf(x - y * -1 - .5f) < 9 && seg(-.15f, -.55f, .6f, .2f, .2f));
        case IC_RALLY: return seg(-.45f, -.8f, -.45f, .8f, .08f) || tri(-.4f, -.8f, .75f, -.4f, -.4f, .05f);
        case IC_REPAIR: { // a wrench
            float hx = x - .42f, hy = y + .42f, h = sqrtf(hx * hx + hy * hy);
            return (seg(-.62f, .62f, .25f, -.25f, .15f) || h < .38f) && !(h < .16f || (hx - hy > .0f && fabsf(hx + hy) < .20f));
        }
        case IC_CANCEL: return seg(-.55f, -.55f, .55f, .55f, .13f) || seg(-.55f, .55f, .55f, -.55f, .13f);
        case IC_CUT: { // a sickle
            float qx = x - .05f, qy = y + .15f, o = sqrtf(qx * qx + qy * qy), ix = x + .02f, iy = y + .05f, n = sqrtf(ix * ix + iy * iy);
            return (o < .68f && n > .54f && !(x < 0 && y > .1f)) || seg(.05f, .5f, -.4f, .85f, .10f);
        }
        case IC_WEAPONS: return seg(-.6f, .6f, .45f, -.45f, .10f) || tri(.78f, -.78f, .52f, -.25f, .25f, -.52f) || seg(-.65f, .12f, -.12f, .65f, .08f);
        case IC_PLATING: return y > -.8f && y < .85f && fabsf(x) < .68f * (y < .0f ? 1 : sqrtf(tmax(0.0f, 1 - y * y / .72f))) && !(y > -.6f && y < .62f && fabsf(x) < .49f * (y < 0 ? 1 : sqrtf(tmax(0.0f, 1 - y * y / .40f))) && x > 0);
        case IC_SEED: return seg(0, .8f, 0, -.1f, .07f) || ((x - .3f) * (x - .3f) / .09f + (y + .3f - x * -.4f) * (y + .3f - x * -.4f) / .05f < 1) || ((x + .3f) * (x + .3f) / .09f + (y + .05f - x * .4f) * (y + .05f - x * .4f) / .05f < 1);
        case IC_MOTORS: {
            float t = fabsf(sinf(a * 4));
            return r < (t > .5f ? .82f : .62f) && r > .27f;
        }
        case IC_CLOCK: return (r < .8f && r > .64f) || seg(0, 0, 0, -.45f, .08f) || seg(0, 0, .32f, .18f, .08f);
        case IC_MEND: return (fabsf(x) < .22f && fabsf(y) < .7f) || (fabsf(y) < .22f && fabsf(x) < .7f);
        case IC_SCAN: return r < .13f || (r > .32f && r < .44f && a < -.3f && a > -2.84f) || (r > .62f && r < .75f && a < -.3f && a > -2.84f) || seg(0, .1f, 0, .75f, .07f);
        case IC_BARRAGE: return seg(-.5f, -.85f, -.5f, -.05f, .10f) || seg(.0f, -.85f, .0f, .2f, .10f) || seg(.5f, -.85f, .5f, -.05f, .10f) || (y > .35f && y < .8f && fabsf(x) < .25f + (y - .35f) * 1.3f);
        case IC_ORE: return (fabsf(x + .28f) < .26f && y > -.25f + fabsf(x + .28f) * 1.4f - .1f && y < .72f) || (fabsf(x - .22f) < .30f && y > -.75f + fabsf(x - .22f) * 1.5f && y < .72f);
        case IC_GRAIN: {
            if (seg(0, .9f, 0, -.5f, .05f)) return true;
            for (int i = 0; i < 4; i++) {
                float cy = -.55f + i * .30f;
                for (int s = -1; s <= 1; s += 2) {
                    float qx = (x - s * .20f), qy = y - cy, u = qx * .707f * s + qy * -.707f, v = qx * .707f * s + qy * .707f;
                    if (u * u / .06f + v * v / .014f < 1) return true;
                }
            }
            return false;
        }
        case IC_FLUX: { // a drop
            float qy = y - .22f;
            return sqrtf(x * x + qy * qy) < .52f || tri(0, -.88f, -.47f, .02f, .47f, .02f);
        }
        case IC_MEN: return (x * x + (y + .42f) * (y + .42f) < .095f) || (y > -.02f && y < .78f && fabsf(x) < .55f * sqrtf(clampf((y + .08f) * 3, 0, 1)));
        case IC_CHARGE: return tri(.25f, -.9f, -.5f, .15f, .1f, .15f) || tri(-.25f, .9f, .5f, -.15f, -.1f, -.15f);
        case IC_IDLE: return (r < .8f && r > .66f) || seg(-.25f, -.3f, .25f, -.3f, .07f) || seg(.25f, -.3f, -.25f, .3f, .07f) || seg(-.25f, .3f, .25f, .3f, .07f);
        case IC_ARMY: return seg(-.6f, .1f, 0, -.45f, .13f) || seg(.6f, .1f, 0, -.45f, .13f) || seg(-.6f, .6f, 0, .05f, .13f) || seg(.6f, .6f, 0, .05f, .13f);
        case IC_GATHER: return seg(0, -.55f, 0, .8f, .09f) || (fabsf(r - .72f) < .13f && y < -.28f);
        case IC_SKULL: return ((x * x + (y + .15f) * (y + .15f) < .38f) || (fabsf(x) < .34f && y > .2f && y < .72f)) && !((fabsf(x) - .25f) * (fabsf(x) - .25f) + (y + .08f) * (y + .08f) < .028f) && !(fabsf(x) < .05f && y > .45f);
        }
        return false;
    }
    // the shape of a world with its colors, found by walking along a ray for every point of the picture
    static float grain(vec3 p) {
        const int x = (int)floorf(p.x), y = (int)floorf(p.y), z = (int)floorf(p.z);
        auto f = [](float t) { return t * t * (3 - 2 * t); };
        const float a = f(p.x - x), b = f(p.y - y), c = f(p.z - z);
        auto h = [&](int i, int j, int k) { return (hash2(x + i, y + j + (z + k) * 131, 77) & 1023) / 1023.0f; };
        return lerpf(lerpf(lerpf(h(0, 0, 0), h(1, 0, 0), a), lerpf(h(0, 1, 0), h(1, 1, 0), a), b), lerpf(lerpf(h(0, 0, 1), h(1, 0, 1), a), lerpf(h(0, 1, 1), h(1, 1, 1), a), b), c);
    }
    static float shapeAt(int shape, vec3 p) {
        if (shape == W_PLANET) return len(p) - .90f;
        const float q = sqrtf(p.x * p.x + p.z * p.z);
        if (shape == W_TORUS) return sqrtf((q - .66f) * (q - .66f) + p.y * p.y) - .30f;
        const float a = fabsf(q - .90f) - .025f, b = fabsf(p.y) - .25f;
        return sqrtf(tmax(a, 0.0f) * tmax(a, 0.0f) + tmax(b, 0.0f) * tmax(b, 0.0f)) + tmin(tmax(a, b), 0.0f);
    }
    void world(int t) {
        const Theme& T = THEMES[t];
        const int N = S * 2;
        const float tip = T.shape == W_PLANET ? .35f : T.shape == W_TORUS ? .75f : .42f;
        const vec3 f = V(0, -sinf(tip), -cosf(tip)), r = V(1, 0, 0), u = V(0, cosf(tip), -sinf(tip)), L = norm(V(-.55f, .75f, .55f));
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                vec3 sum = V(0, 0, 0);
                int hit = 0;
                for (int k = 0; k < 4; k++) {
                    const float x = ((i + .25f + .5f * (k & 1)) / N * 2 - 1) * 1.02f, y = (1 - (j + .25f + .5f * (k >> 1)) / N * 2) * 1.02f;
                    vec3 p = r * x + u * y - f * 2.0f;
                    float go = 0, d = 1;
                    for (int s = 0; s < 60 && go < 4 && d > .002f; s++) d = shapeAt(T.shape, p), p += f * d, go += d;
                    if (d > .01f) continue;
                    const float e = .004f, d0 = shapeAt(T.shape, p);
                    vec3 n = norm(V(shapeAt(T.shape, p + V(e, 0, 0)) - d0, shapeAt(T.shape, p + V(0, e, 0)) - d0, shapeAt(T.shape, p + V(0, 0, e)) - d0));
                    const vec3 g = p + V(t * 3.7f + 9, 5.0f, t * 1.9f + 9);
                    const float h = grain(g * 2.6f) * .6f + grain(g * 6.1f) * .28f + grain(g * 13.0f) * .12f, wet = clampf(.46f + T.wet * .07f, .28f, .44f);
                    const float q = sqrtf(p.x * p.x + p.z * p.z);
                    const bool hull = T.shape == W_HALO && !(q < .895f && fabsf(p.y) < .235f), sea = h < wet;
                    vec3 c = sea ? T.water * (T.lava > 0 ? 1.0f : 1.5f) : mix(mix(T.low, T.mid, smooth(wet, .55f, h)), T.top, smooth(.55f, .72f, h));
                    if (hull) c = V(.30f, .31f, .33f) * (fmodf(atan2f(p.z, p.x) * 12 + 60, 1.0f) < .08f ? .55f : 1) * (fabsf(p.y) > .235f ? 1.4f : 1);
                    const float ln = dot(n, L), rim = powf(1 - clampf(-dot(n, f), 0, 1), 3);
                    c = c * (.30f + 1.25f * tmax(0.0f, ln * (T.shape == W_HALO && !hull ? .6f : 1) + (T.shape == W_HALO && !hull ? .35f : 0)));
                    if (sea && T.lava > 0) c = c + T.water * .7f;
                    if (!hull) c = c + T.air * (rim * .55f * T.airy);
                    sum += c, hit++;
                }
                if (!hit) continue;
                const vec3 c = sum * (1.0f / hit);
                auto b = [](float v) { return (u32)(powf(clampf(v, 0, 1), 1 / 2.2f) * 255 + .5f); };
                pix[(size_t)((PLAYERS + 2) * S + j) * S * COLS + t * N + i] = b(c.x) | b(c.y) << 8 | b(c.z) << 16 | (u32)(hit * 255 / 4) << 24;
            }
    }
    void make(const models::Builder& mb) {
        pix.assign((size_t)S * COLS * S * ROWS, 0);
        for (int t = 0; t < NTHEME; t++) world(t);
        for (int p = 0; p < PLAYERS; p++)
            for (int k = 1; k < K_COUNT; k++) model(k, p, mb);
        for (int k = 0; k < IC_SYMS; k++) {
            int X = k % COLS * S, Y = (PLAYERS + k / COLS) * S;
            for (int j = 0; j < S; j++)
                for (int i = 0; i < S; i++) {
                    int n = 0;
                    for (int b = 0; b < 4; b++)
                        for (int a = 0; a < 4; a++) n += symbol(k, ((i + (a + .5f) / 4) / S * 2 - 1) * 1.08f, ((j + (b + .5f) / 4) / S * 2 - 1) * 1.08f);
                    pix[(size_t)(Y + j) * S * COLS + X + i] = 0xffffffu | (u32)(n * 255 / 16) << 24;
                }
        }
    }
};

struct Ui {
    std::vector<UiV>* o = 0;
    const Letters* L = 0;
    float s = 1;          // one unit at 1080 lines, in pixels
    float mx = -1, my = -1;
    bool click = false, down = false, rclick = false;
    int over = 0, was = 0; // which button the mouse is on
    bool press = false;    // one was pressed this frame
    int focus = -1, count = 0, act = 0, nudge = 0; // moving through a menu by keys or a gamepad

    void begin(std::vector<UiV>* out) { o = out, was = over, over = 0, press = false, count = 0; }
    void vert(float x, float y, float u, float v, Rgba c, float k) { o->push_back({ x, y, u, v, c.r, c.g, c.b, c.a, k }); }
    void quad(float x, float y, float w, float h, Rgba c, float k = 0, float u0 = 0, float v0 = 0, float u1 = 0, float v1 = 0) {
        vert(x, y, u0, v0, c, k), vert(x + w, y, u1, v0, c, k), vert(x + w, y + h, u1, v1, c, k);
        vert(x, y, u0, v0, c, k), vert(x + w, y + h, u1, v1, c, k), vert(x, y + h, u0, v1, c, k);
    }
    void tri(float ax, float ay, float bx, float by, float cx, float cy, Rgba c) { vert(ax, ay, 0, 0, c, 0), vert(bx, by, 0, 0, c, 0), vert(cx, cy, 0, 0, c, 0); }
    void line(float ax, float ay, float bx, float by, float w, Rgba c) {
        float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy);
        if (l < .01f) return;
        dx *= w * .5f / l, dy *= w * .5f / l;
        tri(ax - dy, ay + dx, ax + dy, ay - dx, bx + dy, by - dx, c), tri(ax - dy, ay + dx, bx + dy, by - dx, bx - dy, by + dx, c);
    }
    void frame(float x, float y, float w, float h, float t, Rgba c) { quad(x, y, w, t, c), quad(x, y + h - t, w, t, c), quad(x, y + t, t, h - 2 * t, c), quad(x + w - t, y + t, t, h - 2 * t, c); }
    void panel(float x, float y, float w, float h, Rgba c = PANEL) { // two corners cut off
        float k = 12 * s, t = tmax(1.0f, 1.5f * s);
        quad(x + k, y, w - k, k, c), tri(x + k, y, x + k, y + k, x, y + k, c);
        quad(x, y + k, w, h - 2 * k, c);
        quad(x, y + h - k, w - k, k, c), tri(x + w - k, y + h - k, x + w, y + h - k, x + w - k, y + h, c);
        quad(x + k, y, w - k, t, LINE), quad(x, y + h - t, w - k, t, LINE), quad(x, y + k, t, h - k, LINE), quad(x + w - t, y, t, h - k, LINE);
        line(x, y + k, x + k, y, t, LINE), line(x + w, y + h - k, x + w - k, y + h, t, LINE);
    }
    void disc(float x, float y, float r, Rgba c, bool ring = false) { quad(x - r, y - r, 2 * r, 2 * r, c, ring ? 6.0f : 5.0f, -1, -1, 1, 1); }
    void icon(int kind, int player, float x, float y, float w, Rgba c = { 1, 1, 1, 1 }) {
        const float U = 1.0f / Icons::COLS, V_ = 1.0f / Icons::ROWS;
        quad(x, y, w, w, c, 2, kind * U, player * V_, (kind + 1) * U, (player + 1) * V_);
    }
    void sym(int k, float x, float y, float w, Rgba c = INK) {
        const float U = 1.0f / Icons::COLS, V_ = 1.0f / Icons::ROWS;
        int i = k % Icons::COLS, j = PLAYERS + k / Icons::COLS;
        quad(x, y, w, w, c, 2, i * U, j * V_, (i + 1) * U, (j + 1) * V_);
    }
    void world(int t, float x, float y, float r) { // round its middle
        const float U = 1.0f / Icons::COLS, V_ = 1.0f / Icons::ROWS;
        quad(x - r, y - r, r * 2, r * 2, { 1, 1, 1, 1 }, 2, t * 2 * U, (PLAYERS + 2) * V_, (t * 2 + 2) * U, (PLAYERS + 4) * V_);
    }
    // a dark plate for letters that lie on the land. x is where the text is aligned
    void plate(float x, float y, float w, float h, int align, float a = 1) { quad(x - (align == 1 ? w * .5f : align == 2 ? w : 0) - 8 * s, y - 2 * s, w + 16 * s, h + 4 * s, { .03f, .035f, .04f, .62f * a }); }
    // align 0 left, 1 middle, 2 right. y is the top of the line
    float text(float x, float y, int st, Rgba c, const char* t, int align = 0, bool shadow = true, const char* end = 0) {
        float w = L->width(st, t, end);
        x = floorf(x - (align == 1 ? w * .5f : align == 2 ? w : 0) + .5f), y = floorf(y + .5f);
        float x0 = x, d = tmax(1.0f, floorf(1.4f * s));
        for (int pass = shadow ? 0 : 1; pass < 2; pass++) {
            x = x0;
            Rgba k = pass ? c : Rgba{ 0, 0, 0, c.a * .65f };
            float q = pass ? 0 : d;
            for (const char* p = t; *p && p != end; p++) {
                if ((u8)*p < 32) continue;
                const Letters::Glyph& g = L->g[st][(u8)*p - 32];
                if (g.w) quad(x + g.ox + q, y + L->up[st] - g.oy + q, g.w, g.h, k, 1, g.x / (float)Letters::SW, g.y / (float)Letters::SH, (g.x + g.w) / (float)Letters::SW, (g.y + g.h) / (float)Letters::SH);
                x += g.adv;
            }
        }
        return w;
    }
    float textf(float x, float y, int st, Rgba c, int align, const char* f, ...) {
        char b[512];
        va_list a;
        va_start(a, f);
        vsnprintf(b, sizeof b, f, a);
        va_end(a);
        return text(x, y, st, c, b, align);
    }
    float wrap(float x, float y, float w, int st, Rgba c, const char* t, bool draw = true) { // gives the height
        float y0 = y;
        while (*t) {
            const char *e = t, *good = t;
            while (*e && *e != '\n') {
                const char* q = e + 1;
                while (*q && *q != ' ' && *q != '\n') q++;
                if (L->width(st, t, q) > w && good > t) break;
                good = q, e = q;
            }
            if (draw) text(x, y, st, c, t, 0, true, good);
            y += L->line[st] * 1.02f;
            t = good;
            while (*t == ' ') t++;
            if (*t == '\n') t++;
        }
        return y - y0;
    }
    bool in(float x, float y, float w, float h) const { return mx >= x && my >= y && mx < x + w && my < y + h; }
    // an invisible button: 0 no, 1 the mouse is on it, 2 pressed
    int hot(float x, float y, float w, float h) {
        int id = ++count;
        bool on = in(x, y, w, h), key = focus == id - 1;
        if (on) over = id;
        if ((on && click) || (key && act)) {
            press = true;
            return 2;
        }
        return on || key ? 1 : 0;
    }
    bool button(float x, float y, float w, float h, const char* t, bool lit = false, bool on = true, int st = T_BIG, bool left = false) {
        int k = on ? hot(x, y, w, h) : 0;
        Rgba c = k ? Rgba{ .30f, .25f, .13f, .95f } : lit ? Rgba{ .24f, .20f, .10f, .95f } : SLOT;
        const float e = tmax(1.0f, s);
        quad(x, y, w, h, on ? c : c * .5f);
        if (on) quad(x, y, w, e, k || lit ? AMB * .55f : LINE), quad(x, y + h - e, w, e, { 0, 0, 0, .45f });
        quad(x, y, (k ? 7 : 4) * s, h, lit || k ? AMB : LINE);
        text(left ? x + (k ? 30 : 24) * s : x + w * .5f, y + (h - L->line[st]) * .5f, st, !on ? DIM * .6f : k || lit ? AMB : INK, t, left ? 0 : 1);
        return k == 2;
    }
    bool slider(float x, float y, float w, float h, float& v) {
        int id = ++count;
        bool on = in(x - 8 * s, y, w + 16 * s, h), key = focus == id - 1;
        if (on) over = id;
        float was_ = v;
        if (on && down) v = clampf((mx - x) / w, 0, 1);
        if (key && nudge) v = clampf(v + nudge * .05f, 0, 1);
        quad(x, y + h * .5f - 2 * s, w, 4 * s, LINE);
        quad(x, y + h * .5f - 2 * s, w * v, 4 * s, AMB);
        quad(x + w * v - 5 * s, y + h * .5f - 12 * s, 10 * s, 24 * s, on || key ? AMB : INK);
        return v != was_;
    }
};
