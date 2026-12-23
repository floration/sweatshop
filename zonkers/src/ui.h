// ui.h - everything flat: a typeface drawn by hand for this game, little pictures made from the models, and paper to put them on.
#pragma once
#include "game.h"

// RATTLEBOX, 9 rows to the baseline and 3 below it. Heavy on the left, thin on the right, and it kicks out a foot now and then.
struct GlyphSrc {
    char c;
    const char* rows;
    int top; // the row it starts on
};
static const GlyphSrc GLYPHS[] = {
    { 'A', "...##../...##../..#.##./..#.##./..#.##./.#..##./.######/#....##/##...##", 0 },
    { 'B', "#####../.##..#./.##..#./.####../.##..##/.##...#/.##...#/.##..##/######.", 0 },
    { 'C', "..####./.##..##/##....#/##...../##...../##...../##....#/.##..##/..####.", 0 },
    { 'D', "#####../.##.##./.##..##/.##...#/.##...#/.##...#/.##..##/.##.##./#####..", 0 },
    { 'E', "######/.##..#/.##.../.##.#./.####./.##.#./.##.../.##..#/######", 0 },
    { 'F', "######/.##..#/.##.../.##.#./.####./.##.#./.##.../.##.../####..", 0 },
    { 'G', "..####./.##..##/##....#/##...../##...../##..###/##...##/.##..##/..###.#", 0 },
    { 'H', "##...#./##...#./##...#./##...#./######./##...#./##...#./##...#./##...##", 0 },
    { 'I', "####/.##./.##./.##./.##./.##./.##./.##./####", 0 },
    { 'J', "..####/...##./...##./...##./...##./...##./#..##./##.##./.###..", 0 },
    { 'K', "##...#./##..#../##.#.../###..../####.../##.##../##..##./##..##./##...##", 0 },
    { 'L', "####../.##.../.##.../.##.../.##.../.##.../.##.../.##..#/######", 0 },
    { 'M', "##....##/###..###/########/##.##.##/##.##.##/##....##/##....##/##....##/##....##", 0 },
    { 'N', "##...#./###..#./###..#./####.#./##.#.#./##.###./##..##./##..##./##...##", 0 },
    { 'O', "..###../.##.##./##...##/##....#/##....#/##....#/##...##/.##.##./..###..", 0 },
    { 'P', "#####../.##.##./.##..##/.##..##/.##.##./.####../.##..../.##..../####...", 0 },
    { 'Q', "..###../.##.##./##...##/##....#/##....#/##.#..#/##.####/.##.##./..#####/.....##", 0 },
    { 'R', "#####../.##.##./.##..##/.##.##./.####../.##.#../.##.##./.##..#./####.##", 0 },
    { 'S', ".####./##..##/##...#/###.../.####./...###/#...##/##..##/.####.", 0 },
    { 'T', "########/#..##..#/...##.../...##.../...##.../...##.../...##.../...##.../..####..", 0 },
    { 'U', "##...#./##...#./##...#./##...#./##...#./##...#./##...#./##..##./.###.##", 0 },
    { 'V', "##...##/##....#/##....#/.##..#./.##..#./.##..#./..###../..###../...#...", 0 },
    { 'W', "##.....##/##..#..##/##..#..##/##..#..##/##.###.##/##.#.#.##/.###.###./.##...##./.#.....#.", 0 },
    { 'X', "##...##/##...#./.##.#../.##.#../..###../..#.##./.#..##./.#...##/##...##", 0 },
    { 'Y', "##...##/##....#/.##..#./.##..#./..###../..##.../..##.../..##.../.####..", 0 },
    { 'Z', "#######/#....##/....##./...##../..##.../..##.../.##..../##....#/#######", 0 },
    { 'a', ".###../#..##./.####./##.##./##.##./.##.##", 3 },
    { 'b', "##..../##..../##..../##.##./###.##/##...#/##...#/###.##/#.###.", 0 },
    { 'c', ".###./##..#/##.../##.../##..#/.###.", 3 },
    { 'd', "....##/....##/....##/.##.##/##.###/#...##/#...##/##.###/.##.##", 0 },
    { 'e', ".####./##..##/######/##..../##...#/.####.", 3 },
    { 'f', "..###/.##.#/.##../####./.##../.##../.##../.##../####.", 0 },
    { 'g', ".###.#/##.###/##..##/##..##/.#####/....##/....##/#..##./.###..", 3 },
    { 'h', "##..../##..../##..../##.##./###.##/##..##/##..##/##..##/##..##", 0 },
    { 'i', "##./##./.../##./##./##./##./##./###", 0 },
    { 'j', "..##/..##/..../..##/..##/..##/..##/..##/..##/#.##/.##.", 0 },
    { 'k', "##..../##..../##..../##..##/##.##./####../####../##.##./##..##", 0 },
    { 'l', "##./##./##./##./##./##./##./##./###", 0 },
    { 'm', "#######./##.##.##/##.##.##/##.##.##/##.##.##/##.##.##", 3 },
    { 'n', "##.##./###.##/##..##/##..##/##..##/##..##", 3 },
    { 'o', ".####./##..##/##..##/##..##/##..##/.####.", 3 },
    { 'p', "##.##./###.##/##..##/##..##/###.##/##.##./##..../##..../##....", 3 },
    { 'q', ".##.##/##.###/##..##/##..##/##.###/.##.##/....##/....##/....##", 3 },
    { 'r', "##.##/###.#/##.../##.../##.../##...", 3 },
    { 's', ".####/##.../###../.####/...##/####.", 3 },
    { 't', ".##../.##../#####/.##../.##../.##../.##.#/..###", 1 },
    { 'u', "##..##/##..##/##..##/##..##/##.###/.##.##", 3 },
    { 'v', "##...#/##...#/.##.#./.##.#./..##../..#...", 3 },
    { 'w', "##....##/##.##.##/##.##.##/########/.##..##./.#....#.", 3 },
    { 'x', "##..##/.##.#./..##../..##../.#.##./##..##", 3 },
    { 'y', "##..##/##..##/##..##/##..##/##.###/.##.##/....##/#..##./.###..", 3 },
    { 'z', "#####/#..##/..##./.##../##..#/#####", 3 },
    { '0', ".####./##..##/##..##/##...#/##...#/##...#/##..##/##..##/.####.", 0 },
    { '1', "..##./.###./#.##./..##./..##./..##./..##./..##./.####", 0 },
    { '2', ".####./##..##/#...##/....##/...##./..##../.##.../##...#/######", 0 },
    { '3', ".####./##..##/....##/....##/..###./....##/....##/##..##/.####.", 0 },
    { '4', "....##./...###./..#.##./..#.##./.#..##./#...##./#######/....##./...####", 0 },
    { '5', "######/##..../##..../#####./....##/....##/#...##/##..##/.####.", 0 },
    { '6', "..###./.##.../##..../##..../#####./##..##/##..##/##..##/.####.", 0 },
    { '7', "######/#...##/....##/...##./...##./..##../..##../..##../..##..", 0 },
    { '8', ".####./##..##/##..##/##..##/.####./##..##/##..##/##..##/.####.", 0 },
    { '9', ".####./##..##/##..##/##..##/.#####/....##/....##/...##./.###..", 0 },
    { '.', "##/##", 7 },
    { ',', "##/##/.#/#.", 7 },
    { '!', "###/###/###/.#./.#./.#./.../###/###", 0 },
    { '?', ".####./##..##/#...##/....##/...##./..##../....../..##../..##..", 0 },
    { '\'', "##/##/.#", 0 },
    { '"', "##.##/##.##/.#..#", 0 },
    { ':', "##/##/../../##/##", 3 },
    { ';', "##/##/../../##/##/.#/#.", 3 },
    { '-', "####/####", 4 },
    { '+', "..##../..##../######/######/..##../..##..", 2 },
    { '%', "##...#/##..#./...#../..#.../..#.../.#..##/#...##", 1 },
    { '/', "...##/...##/...#./..##./..#../.##../.#.../##.../##...", 0 },
    { '(', "..##/.##./##../##../##../##../##../.##./..##", 0 },
    { ')', "##../.##./..##/..##/..##/..##/..##/.##./##..", 0 },
    { '&', ".###.../##.##../##.##../.###.../.##..#./##.#.#./##..##./##..##./.###.##", 0 },
    { '*', ".##./####/####/.##.", 3 },
    { '=', "#####/#####/...../#####/#####", 3 },
    { '<', "...##/..##./.##../##.../.##../..##./...##", 1 },
    { '>', "##.../.##../..##./...##/..##./.##../##...", 1 },
    { '_', "######", 9 },
};

struct Rc {
    short x, y, w, h;
};
struct Glyph {
    std::vector<Rc> fill, fat; // fat: with a line around it
    int w;
};
struct Font {
    static const int SZ = 6; // sizes 1, 2, 3, 4, 6, 8
    Glyph g[SZ][128];
    static int sizeOf(int i) {
        static const int S[SZ] = { 1, 2, 3, 4, 6, 8 };
        return S[i];
    }
    typedef std::vector<u8> Bits;
    static u8 at(const Bits& b, int w, int h, int x, int y) { return x < 0 || y < 0 || x >= w || y >= h ? 0 : b[y * w + x]; }
    static Bits twice(const Bits& b, int& w, int& h) { // corners get rounded while it grows
        Bits o(w * h * 4);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                u8 e = at(b, w, h, x, y), u = at(b, w, h, x, y - 1), d = at(b, w, h, x, y + 1), l = at(b, w, h, x - 1, y), r = at(b, w, h, x + 1, y);
                u8 q[4] = { e, e, e, e };
                if (u != d && l != r) {
                    q[0] = l == u ? l : e;
                    q[1] = u == r ? r : e;
                    q[2] = l == d ? l : e;
                    q[3] = d == r ? r : e;
                }
                for (int k = 0; k < 4; k++) o[(y * 2 + k / 2) * w * 2 + x * 2 + (k & 1)] = q[k];
            }
        w *= 2;
        h *= 2;
        return o;
    }
    static Bits thrice(const Bits& b, int& w, int& h) {
        Bits o(w * h * 9);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                auto p = [&](int i, int j) { return at(b, w, h, x + i, y + j); };
                u8 A = p(-1, -1), B = p(0, -1), C = p(1, -1), D = p(-1, 0), E = p(0, 0), F = p(1, 0), G = p(-1, 1), H = p(0, 1), I = p(1, 1);
                u8 q[9];
                memset(q, E, 9);
                if (B != H && D != F) {
                    q[0] = D == B ? D : E;
                    q[1] = (D == B && E != C) || (B == F && E != A) ? B : E;
                    q[2] = B == F ? F : E;
                    q[3] = (D == B && E != G) || (D == H && E != A) ? D : E;
                    q[5] = (B == F && E != I) || (H == F && E != C) ? F : E;
                    q[6] = D == H ? D : E;
                    q[7] = (D == H && E != I) || (H == F && E != G) ? H : E;
                    q[8] = H == F ? F : E;
                }
                for (int k = 0; k < 9; k++) o[(y * 3 + k / 3) * w * 3 + x * 3 + k % 3] = q[k];
            }
        w *= 3;
        h *= 3;
        return o;
    }
    static void runs(const Bits& b, int w, int h, int ox, int oy, std::vector<Rc>& out) {
        std::vector<Rc> open, next;
        for (int y = 0; y <= h; y++) {
            next.clear();
            if (y < h)
                for (int x = 0; x < w;) {
                    if (!b[y * w + x]) {
                        x++;
                        continue;
                    }
                    int a = x;
                    while (x < w && b[y * w + x]) x++;
                    Rc r = { (short)a, (short)y, (short)(x - a), 1 };
                    for (Rc& q : open)
                        if (q.x == r.x && q.w == r.w && q.h) r.y = q.y, r.h = q.h + 1, q.h = 0;
                    next.push_back(r);
                }
            for (const Rc& q : open)
                if (q.h) out.push_back({ (short)(q.x + ox), (short)(q.y + oy), q.w, q.h });
            open = next;
        }
    }
    void build() {
        for (const GlyphSrc& s : GLYPHS) {
            int w = 0, h = 1;
            for (const char* p = s.rows; *p; p++) h += *p == '/';
            for (const char* p = s.rows; *p && *p != '/'; p++) w++;
            Bits b(w * h);
            int x = 0, y = 0;
            for (const char* p = s.rows; *p; p++) {
                if (*p == '/') {
                    x = 0;
                    y++;
                    continue;
                }
                if (x < w) b[y * w + x] = *p == '#';
                x++;
            }
            for (int i = 0; i < SZ; i++) {
                int S = sizeOf(i), bw = w, bh = h;
                Bits q = b;
                if (S == 2 || S == 4 || S == 8 || S == 6) q = twice(q, bw, bh);
                if (S == 4 || S == 8) q = twice(q, bw, bh);
                if (S == 8) q = twice(q, bw, bh);
                if (S == 3 || S == 6) q = thrice(q, bw, bh);
                Glyph& o = g[i][(int)s.c];
                o.w = bw;
                runs(q, bw, bh, 0, s.top * S, o.fill);
                int m = S < 3 ? 1 : S < 5 ? 2 : 3, fw = bw + 2 * m, fh = bh + 2 * m;
                Bits f(fw * fh);
                for (int yy = 0; yy < fh; yy++)
                    for (int xx = 0; xx < fw; xx++)
                        for (int k = -m; k <= m && !f[yy * fw + xx]; k++)
                            for (int j = -m; j <= m; j++)
                                if (j * j + k * k <= m * m + 1 && at(q, bw, bh, xx - m + j, yy - m + k)) f[yy * fw + xx] = 1;
                runs(f, fw, fh, -m, s.top * S - m, o.fat);
            }
        }
        for (int i = 0; i < SZ; i++) g[i][' '].w = 4 * sizeOf(i);
    }
};

// what everything on a menu is colored with
static const vec3 PAPER = { .95f, .89f, .75f }, INK = { .13f, .09f, .16f }, TOMATO = { .86f, .26f, .20f }, MUSTARD = { .97f, .72f, .22f }, TEAL = { .13f, .50f, .49f }, GRAPE = { .40f, .20f, .48f },
                  CARD = { .74f, .55f, .36f }, FADED = { .52f, .45f, .42f }, WHITE = { 1, 1, 1 }, SKYB = { .42f, .72f, .95f }, LEAF = { .42f, .66f, .26f };

struct Icons { // the models, shrunk to stamps
    struct Pic {
        std::vector<std::pair<Rc, vec3>> r;
    };
    static const int S = 32, SMALL = 20;
    Pic big[M_COUNT], small_[M_COUNT];
    void bake(int m, int N, Pic& out, float yaw, float pitch) {
        const ModelBuilder& mb = models();
        const MeshRange g = mb.range[m];
        if (!g.count) return;
        const int K = 4, W = N * K;
        std::vector<float> z(W * W, -1e9f);
        std::vector<vec3> c(W * W);
        Xf X = turned(V(0, 0, 0), yaw, pitch);
        vec3 lo = V(1e9f, 1e9f, 0), hi = V(-1e9f, -1e9f, 0);
        std::vector<vec3> p(g.count);
        for (u32 i = 0; i < g.count; i++) {
            const Vtx& v = mb.v[g.first + i];
            p[i] = rot(X, V(v.p[0], v.p[1], v.p[2]));
            lo = V(tmin(lo.x, p[i].x), tmin(lo.y, p[i].y), 0);
            hi = V(tmax(hi.x, p[i].x), tmax(hi.y, p[i].y), 0);
        }
        float s = (W - 2.5f * K) / tmax(tmax(hi.x - lo.x, hi.y - lo.y), 1e-3f), cx = (lo.x + hi.x) * .5f, cy = (lo.y + hi.y) * .5f;
        vec3 L = norm(V(-.45f, .8f, .55f));
        for (u32 i = 0; i + 2 < g.count; i += 3) {
            vec3 q[3];
            for (int k = 0; k < 3; k++) q[k] = V((p[i + k].x - cx) * s + W * .5f, W * .5f - (p[i + k].y - cy) * s, p[i + k].z);
            float A = (q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (q[1].y - q[0].y);
            if (fabsf(A) < 1e-5f) continue;
            int x0 = tmax(0, (int)tmin(q[0].x, tmin(q[1].x, q[2].x))), x1 = tmin(W - 1, (int)tmax(q[0].x, tmax(q[1].x, q[2].x)) + 1);
            int y0 = tmax(0, (int)tmin(q[0].y, tmin(q[1].y, q[2].y))), y1 = tmin(W - 1, (int)tmax(q[0].y, tmax(q[1].y, q[2].y)) + 1);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float fx = x + .5f, fy = y + .5f, b1 = ((fx - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (fy - q[0].y)) / A, b2 = ((q[1].x - q[0].x) * (fy - q[0].y) - (fx - q[0].x) * (q[1].y - q[0].y)) / A, b0 = 1 - b1 - b2;
                    if (b0 < 0 || b1 < 0 || b2 < 0) continue;
                    float d = q[0].z * b0 + q[1].z * b1 + q[2].z * b2;
                    if (d <= z[y * W + x]) continue;
                    z[y * W + x] = d;
                    const Vtx *a = &mb.v[g.first + i], *b = a + 1, *e = a + 2;
                    vec3 n = norm(rot(X, V(a->n[0] * b0 + b->n[0] * b1 + e->n[0] * b2, a->n[1] * b0 + b->n[1] * b1 + e->n[1] * b2, a->n[2] * b0 + b->n[2] * b1 + e->n[2] * b2)));
                    if (n.z < 0) n = -n;
                    vec3 col = V(a->c[0], a->c[1], a->c[2]) * (1 / 255.0f);
                    if (m == I_GEM) col = V(.35f, .75f, 1.0f);
                    float l = .50f + .62f * tmax(0.0f, dot(n, L)), sp = powf(tmax(0.0f, dot(n, norm(L + V(0, 0, 1)))), 24) * (a->n[3] ? .55f : 0);
                    if (a->n[3] == 127) l = 1.05f, sp = 0;
                    c[y * W + x] = col * l + V(sp, sp, sp);
                }
        }
        std::vector<int> px(N * N, -1);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                vec3 t = V(0, 0, 0);
                int n = 0;
                for (int k = 0; k < K * K; k++) {
                    int i = (y * K + k / K) * W + x * K + k % K;
                    if (z[i] > -1e8f) t += c[i], n++;
                }
                if (n < K * K * 2 / 5) continue;
                t = t * (1.0f / n);
                auto Q = [](float a) { return (int)(clampf(a, 0, 1) * 17 + .5f); };
                px[y * N + x] = Q(t.x) << 10 | Q(t.y) << 5 | Q(t.z);
            }
        std::vector<int> o2 = px; // a dark line around it
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++)
                if (px[y * N + x] < 0)
                    for (int k = 0; k < 4; k++) {
                        int u = x + (k == 0) - (k == 1), v = y + (k == 2) - (k == 3);
                        if (u >= 0 && v >= 0 && u < N && v < N && px[v * N + u] >= 0) o2[y * N + x] = 2 << 10 | 1 << 5 | 3;
                    }
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N;) {
                int q = o2[y * N + x], a = x;
                while (x < N && o2[y * N + x] == q) x++;
                if (q >= 0) out.r.push_back(std::make_pair(Rc{ (short)a, (short)y, (short)(x - a), 1 }, V((q >> 10) / 17.0f, (q >> 5 & 31) / 17.0f, (q & 31) / 17.0f)));
            }
    }
    void build() {
        auto both = [&](int m, float yaw, float pitch) {
            bake(m, S, big[m], yaw, pitch);
            bake(m, SMALL, small_[m], yaw, pitch);
        };
        for (int m = W_NAILER; m <= I_PHONE; m++) {
            float yaw = PI * .82f, pit = -.30f;
            if (m == W_NAILER || m == W_NAIL) yaw = -PI * .42f, pit = -.1f;
            if (m == W_REVOLVER || m == W_RIFLE || m == W_MP9 || m == W_MAG || m == W_SHELL || m == W_BOLT) yaw = -PI * .46f, pit = -.08f;
            if (m == W_SLING) yaw = PI * .94f, pit = -.05f;
            if (m == W_BAND) continue;
            if (m == W_PLATE || m == W_RECORD) pit = -.95f;
            if (m == W_ROCKET) yaw = -.8f, pit = .75f;
            if (m == W_FLAMINGO) yaw = PI * .5f, pit = 0;
            if (m == P_SHOES) yaw = PI * .6f;
            if (m == P_LENS || m == P_MAGNET || m == P_HORSESHOE || m == P_BANDAID || m == I_COIN || m == I_GEM || m == P_SPRING) yaw = PI * .92f, pit = -.1f;
            both(m, yaw, pit);
        }
    }
};

struct Ui {
    std::vector<UiV>* o = 0;
    float W = 960, H = 540, t = 0;
    Font font;
    Icons icons;
    // the pointer and the keys
    float mx = -1, my = -1;
    bool click = false, rclick = false, moved = false, enter = false;
    int dx = 0, dy = 0;
    struct Item {
        float x, y, w, h;
    };
    std::vector<Item> items, last;
    int focus = 0;
    int sound = 0; // 1: moved, 2: pressed

    void build() {
        font.build();
        icons.build();
    }
    void begin(std::vector<UiV>* out, float w, float h, float time) {
        o = out;
        W = w;
        H = h;
        t = time;
        last.swap(items);
        items.clear();
        sound = 0;
        if ((dx || dy) && !last.empty()) { // arrows: on to the nearest thing that way
            focus = tmin(tmax(focus, 0), (int)last.size() - 1);
            const Item a = last[focus];
            float ax = a.x + a.w * .5f, ay = a.y + a.h * .5f, best = 1e9f;
            int to = -1;
            for (int i = 0; i < (int)last.size(); i++) {
                float x = last[i].x + last[i].w * .5f - ax, y = last[i].y + last[i].h * .5f - ay, al = x * dx + y * dy, off = fabsf(x * dy) + fabsf(y * dx);
                if (i == focus || al < 2) continue;
                float s = al + off * 2.2f;
                if (s < best) best = s, to = i;
            }
            if (to >= 0) focus = to, sound = 1;
        }
    }
    void open(int f = 0) { // a new page
        focus = f;
        items.clear();
        last.clear();
    }
    // ---- shapes
    void tri(float x0, float y0, float x1, float y1, float x2, float y2, vec3 c, float a) {
        o->push_back({ x0, y0, c.x, c.y, c.z, a });
        o->push_back({ x1, y1, c.x, c.y, c.z, a });
        o->push_back({ x2, y2, c.x, c.y, c.z, a });
    }
    void rect(float x, float y, float w, float h, vec3 c, float a = 1) {
        tri(x, y, x + w, y, x + w, y + h, c, a);
        tri(x, y, x + w, y + h, x, y + h, c, a);
    }
    void arc(float x, float y, float r0, float r1, float a0, float a1, vec3 c, float a = 1) { // 0 is up, clockwise
        int n = tmax(2, (int)(fabsf(a1 - a0) * r1 * .4f));
        n = tmin(n, 48);
        for (int i = 0; i < n; i++) {
            float p = lerpf(a0, a1, i / (float)n), q = lerpf(a0, a1, (i + 1) / (float)n), s0 = sinf(p), c0 = -cosf(p), s1 = sinf(q), c1 = -cosf(q);
            tri(x + s0 * r0, y + c0 * r0, x + s0 * r1, y + c0 * r1, x + s1 * r1, y + c1 * r1, c, a);
            tri(x + s0 * r0, y + c0 * r0, x + s1 * r1, y + c1 * r1, x + s1 * r0, y + c1 * r0, c, a);
        }
    }
    void disc(float x, float y, float r, vec3 c, float a = 1) { arc(x, y, 0, r, 0, 2 * PI, c, a); }
    // a sheet cut out with bad scissors
    void sheet(float x, float y, float w, float h, vec3 c, int seed, float tilt = 0, float a = 1) {
        x = floorf(x), y = floorf(y);
        auto edge = [&](int k, int s) { return (float)(hash2(k, s, (u32)seed) % 3); };
        const int step = 9;
        for (int pass = 0; pass < 2; pass++) {
            float ox = pass ? 0 : 4.0f, oy = pass ? 0 : 5.0f;
            vec3 q = pass ? c : V(0, 0, 0);
            float al = pass ? a : .38f * a;
            for (float k = 0; k < h; k += step) {
                float hh = tmin((float)step, h - k), l0 = edge((int)k, 1), l1 = edge((int)k + step, 1), r0 = edge((int)k, 2), r1 = edge((int)k + step, 2), s0 = (k - h * .5f) * -tilt, s1 = (k + hh - h * .5f) * -tilt;
                tri(x + l0 + ox + s0, y + k + oy, x + w - r0 + ox + s0, y + k + oy, x + w - r1 + ox + s1, y + k + hh + oy, q, al);
                tri(x + l0 + ox + s0, y + k + oy, x + w - r1 + ox + s1, y + k + hh + oy, x + l1 + ox + s1, y + k + hh + oy, q, al);
            }
        }
        rect(x + 4, y + 1, w - 8, 1, mix(c, WHITE, .5f), .6f * a);
        rect(x + 4, y + h - 3, w - 8, 2, INK, .10f * a);
    }
    void tape(float x, float y, float w, float ang, vec3 c) {
        float cx = cosf(ang) * w * .5f, cy = sinf(ang) * w * .5f, nx = -sinf(ang) * 6, ny = cosf(ang) * 6;
        tri(x - cx - nx, y - cy - ny, x + cx - nx, y + cy - ny, x + cx + nx, y + cy + ny, c, .72f);
        tri(x - cx - nx, y - cy - ny, x + cx + nx, y + cy + ny, x - cx + nx, y - cy + ny, c, .72f);
    }
    // ---- text
    static int sizeIx(int s) {
        for (int i = 0; i < Font::SZ; i++)
            if (Font::sizeOf(i) >= s) return i;
        return Font::SZ - 1;
    }
    float width(const char* s, int size = 1) const {
        int i = sizeIx(size), n = 0;
        for (; *s; s++) n += font.g[i][*s & 127].w + Font::sizeOf(i);
        return (float)tmax(0, n - Font::sizeOf(i));
    }
    // align: 0 left, 1 middle, 2 right. line: how dark the line around it is. bounce: letters that cannot sit still
    float text(float x, float y, const char* s, vec3 c, int size = 1, int align = 0, float line = 0, float a = 1, float bounce = 0, vec3 lc = INK) {
        int ix = sizeIx(size), S = Font::sizeOf(ix);
        x = floorf(x - (align == 1 ? width(s, size) * .5f : align == 2 ? width(s, size) : 0));
        y = floorf(y);
        for (int pass = line > 0 ? 0 : 1; pass < 2; pass++) {
            float cx = x;
            int k = 0;
            for (const char* p = s; *p; p++, k++) {
                const Glyph& g = font.g[ix][*p & 127];
                float oy = bounce ? floorf(sinf(t * 3.1f + k * 1.3f) * bounce + ((k * 7) % 5 - 2) * bounce * .5f) : 0;
                for (const Rc& r : pass ? g.fill : g.fat) rect(cx + r.x, y + oy + r.y, r.w, r.h, pass ? c : lc, pass ? a : line * a);
                cx += g.w + S;
            }
        }
        return width(s, size);
    }
    float textf(float x, float y, vec3 c, int size, int align, float line, const char* f, ...) {
        char b[256];
        va_list v;
        va_start(v, f);
        vsnprintf(b, sizeof b, f, v);
        va_end(v);
        return text(x, y, b, c, size, align, line);
    }
    float para(float x, float y, float w, const char* s, vec3 c, int align = 0, int size = 1, bool draw = true, float line = 0) { // returns how tall it came out
        char l[256];
        int n = 0, cut = -1;
        float y0 = y;
        const char* p = s;
        while (*p) {
            n = 0, cut = -1;
            const char* q = p;
            while (*q && *q != '\n' && n < 250) {
                l[n++] = *q;
                l[n] = 0;
                if (width(l, size) > w && cut > 0) break;
                if (*q == ' ') cut = n;
                q++;
            }
            if (*q && *q != '\n' && cut > 0) n = cut;
            l[n] = 0;
            p += n;
            if (*p == '\n') p++;
            while (n && l[n - 1] == ' ') l[--n] = 0;
            if (draw) text(align == 1 ? x + w * .5f : x, y, l, c, size, align, line);
            y += 14.0f * size;
        }
        return y - y0;
    }
    void icon(int mesh, float x, float y, int scale = 1, float a = 1, bool small_ = false, bool dark = false) {
        x = floorf(x), y = floorf(y);
        const Icons::Pic& p = small_ ? icons.small_[mesh] : icons.big[mesh];
        for (const auto& r : p.r) rect(x + r.first.x * scale, y + r.first.y * scale, r.first.w * scale, scale, dark ? INK : r.second, dark ? a * .55f : a);
    }
    // ---- things to press
    bool hot(float x, float y, float w, float h, bool& pressed) { // has it got the pointer or the arrows?
        int id = (int)items.size();
        items.push_back({ x, y, w, h });
        bool over = mx >= x && my >= y && mx < x + w && my < y + h;
        if (over && (moved || click) && focus != id) focus = id, sound = 1;
        bool f = focus == id;
        pressed = (over && click) || (f && enter);
        if (pressed) sound = 2;
        return f;
    }
    bool button(float x, float y, float w, const char* s, vec3 c = MUSTARD, int size = 2, bool on = true) {
        bool p;
        float h = 13.0f * size + 8;
        bool f = hot(x, y, w, h, p);
        float up = f ? 3.0f : 0;
        sheet(x - up, y - (f ? 1 : 0), w + up * 2, h, f ? mix(c, WHITE, .30f) : c, (int)(x * 7 + y * 13), f ? .10f : .04f, on ? 1 : .6f);
        text(x + w * .5f, y + 5 + size, s, on ? INK : FADED, size, 1);
        if (f) text(x - 14 + sinf(t * 7) * 2, y + 5 + size, ">", WHITE, size, 1, 1);
        return p && on;
    }
};
