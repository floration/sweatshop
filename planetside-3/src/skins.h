// skins.h - the textures of everything that is built: sixteen tiling pictures, worked out at startup. Each dot holds the slope of the surface (red, green),
// how light the paint is there (blue) and how far it is worn off (alpha; for camouflage it is the tone, for stripes the stripe, for machinery its lamps).
#pragma once
#include "gang.h"
#include "mold.h"

struct Skins {
    static const int N = 512, LAYERS = MT_TEXTURES, MIPS = 10;
    std::vector<u8> px; // every size from the largest down, in each the layers one after the other
    size_t at[MIPS];

    struct Slab {
        int x0, y0, x1, y1;
        u32 id;
    };
    struct Sheet {
        std::vector<float> h, a, w; // height in dots, lightness (1 is as painted), wear
        u32 r;
        Sheet(u32 s) : h(N * N, 0.0f), a(N * N, 1.0f), w(N * N, 0.0f), r(s) {}
        static int I(int x, int y) { return ((y % N + N) % N) * N + ((x % N + N) % N); }
        float R() { return rnd01(r); }
        float R(float lo, float hi) { return lo + (hi - lo) * R(); }
        static float vn(float x, float y, int per, u32 s) { // noise that comes round after `per` cells
            int i = (int)floorf(x), j = (int)floorf(y);
            float u = x - i, v = y - j;
            u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
            auto H = [&](int p, int q) { return (hash2((p % per + per) % per, (q % per + per) % per, s) & 0xffff) / 65535.0f; };
            return lerpf(lerpf(H(i, j), H(i + 1, j), u), lerpf(H(i, j + 1), H(i + 1, j + 1), u), v);
        }
        static float fb(int x, int y, int px_, int py_, u32 s, int oct = 4) {
            float o = 0, k = .5f, all = 0;
            for (int i = 0; i < oct; i++, k *= .5f, px_ *= 2, py_ *= 2) {
                const int per = tmax(px_, py_);
                (void)per;
                float u = (float)x / N * px_, v = (float)y / N * py_;
                int a = (int)floorf(u), b = (int)floorf(v);
                float fu = u - a, fv = v - b;
                fu = fu * fu * (3 - 2 * fu), fv = fv * fv * (3 - 2 * fv);
                auto H = [&](int p, int q) { return (hash2(p % px_, q % py_, s + i) & 0xffff) / 65535.0f; };
                o += k * lerpf(lerpf(H(a, b), H(a + 1, b), fu), lerpf(H(a, b + 1), H(a + 1, b + 1), fu), fv), all += k;
            }
            return o / all;
        }
        template <class F> void all(F f) {
            for (int y = 0; y < N; y++)
                for (int x = 0; x < N; x++) f(x, y, y * N + x);
        }
        void disc(float cx, float cy, float rad, float up, float light, float bare) { // a bolt or a hole
            for (int y = (int)(cy - rad - 2); y <= cy + rad + 2; y++)
                for (int x = (int)(cx - rad - 2); x <= cx + rad + 2; x++) {
                    float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)), k = smooth(rad + 1, rad - 1, d);
                    int i = I(x, y);
                    h[i] += up * k, a[i] *= lerpf(1, light, k), w[i] = tmax(w[i], bare * k);
                    if (up > 0) a[i] *= 1 - .35f * smooth(rad + 2.5f, rad + .5f, d) * (1 - k);
                }
        }
        void stroke(float x, float y, float ang, float l, float wide, float up, float light, float bare) {
            for (float t = 0; t < l; t += .7f) {
                float px_ = x + cosf(ang) * t, py_ = y + sinf(ang) * t, e = wide * (1 - fabsf(t / l * 2 - 1) * .6f);
                for (int j = (int)-ceilf(e); j <= ceilf(e); j++)
                    for (int i = (int)-ceilf(e); i <= ceilf(e); i++) {
                        if (i * i + j * j > e * e + .3f) continue;
                        int k = I((int)px_ + i, (int)py_ + j);
                        h[k] = tmin(h[k], h[k] * .5f + up), a[k] = lerpf(a[k], light, .30f), w[k] = tmax(w[k], bare);
                    }
            }
        }
        void split(std::vector<Slab>& o, Slab s, int least, int most) {
            int wx = s.x1 - s.x0, wy = s.y1 - s.y0;
            const bool canX = wx >= 2 * least, canY = wy >= 2 * least;
            if ((!canX && !canY) || (wx <= most && wy <= most && R() < .45f)) { s.id = rnd32(r), o.push_back(s); return; }
            Slab b = s;
            if (canX && (!canY || wx > wy * (.7f + .6f * R()))) b.x0 = s.x1 = s.x0 + least + (int)(R() * (wx - 2 * least + 1));
            else b.y0 = s.y1 = s.y0 + least + (int)(R() * (wy - 2 * least + 1));
            split(o, s, least, most), split(o, b, least, most);
        }
        static float border(const Slab& s, int x, int y) { return (float)tmin(tmin(x - s.x0, s.x1 - 1 - x), tmin(y - s.y0, s.y1 - 1 - y)); }
        std::vector<Slab> panels(int least, int most, float gap, float deep, float vary) {
            std::vector<Slab> o;
            split(o, { 0, 0, N, N, 0 }, least, most);
            for (const Slab& s : o) {
                const float k = 1 + ((s.id & 255) / 255.0f - .5f) * vary, lift = (s.id >> 8 & 255) / 255.0f * deep * .35f;
                for (int y = s.y0; y < s.y1; y++)
                    for (int x = s.x0; x < s.x1; x++) {
                        float d = border(s, x, y);
                        int i = I(x, y);
                        h[i] += lift - deep * smooth(gap + 1, gap - .6f, d), a[i] *= k * (1 - .55f * smooth(gap + .8f, gap - .6f, d));
                        a[i] *= 1 + .10f * smooth(gap + 3, gap + 1.4f, d) * smooth(gap + .4f, gap + 1.4f, d);
                    }
            }
            return o;
        }
        void chips(int per, float where, float bare, u32 s) { // paint gone in ragged patches
            all([&](int x, int y, int i) {
                float k = fb(x, y, per, per, s, 5);
                k = smooth(where, where + .03f, k);
                w[i] = tmax(w[i], k * bare), h[i] -= k * .5f;
            });
        }
        void scratches(int n, float most, float bare) {
            for (int i = 0; i < n; i++) stroke(R() * N, R() * N, R() < .7f ? R(-.35f, .35f) + (R() < .5f ? 0 : PI) : R(0, 2 * PI), R(most * .2f, most), R(.5f, 1.0f), -.5f, 1.15f, bare * R(.3f, 1));
        }
        void grime(int per, float k, u32 s) {
            all([&](int x, int y, int i) { a[i] *= 1 - k * smooth(.42f, .78f, fb(x, y, per, per, s, 5)); });
        }
        void louvres(const Slab& s, int in, int step, float deep) {
            for (int y = s.y0 + in; y < s.y1 - in; y++)
                for (int x = s.x0 + in; x < s.x1 - in; x++) {
                    int i = I(x, y);
                    float q = (float)((y - s.y0 - in) % step) / step;
                    h[i] += -deep + deep * q, a[i] *= .30f + .75f * q;
                }
        }
        void frame(const Slab& s, int in, float gap, float up) { // a hatch: a second outline inside a panel
            Slab b = { s.x0 + in, s.y0 + in, s.x1 - in, s.y1 - in, 0 };
            for (int y = b.y0; y < b.y1; y++)
                for (int x = b.x0; x < b.x1; x++) {
                    float d = border(b, x, y);
                    int i = I(x, y);
                    h[i] += up * smooth(gap, gap + 2, d) - 1.2f * smooth(gap + .5f, gap - .7f, d), a[i] *= 1 - .45f * smooth(gap + .5f, gap - .7f, d);
                }
        }
    };
    static void draw(int k, Sheet& s) {
        auto weave = [&](float up, int px_) {
            s.all([&](int x, int y, int i) {
                const int cx = x % px_, cy = y % px_, over = ((x / px_) + (y / px_)) & 1;
                float t = over ? sinf(PI * (cx + .5f) / px_) : sinf(PI * (cy + .5f) / px_);
                s.h[i] += up * t, s.a[i] *= .86f + .20f * t;
            });
        };
        auto folds = [&](float up, u32 sd) {
            s.all([&](int x, int y, int i) {
                float f = Sheet::fb(x, y, 5, 3, sd, 3), g = 1 - fabsf(f * 2 - 1);
                s.h[i] += up * g * g, s.a[i] *= .82f + .26f * g;
            });
        };
        switch (k) {
        case MT_PLAIN:
            s.all([&](int x, int y, int i) { s.a[i] = .90f + .20f * Sheet::fb(x, y, 8, 8, 5, 5), s.h[i] = Sheet::fb(x, y, 40, 40, 6, 3) * .9f; });
            break;
        case MT_ARMOR: { // half a meter: plates on a soldier
            std::vector<Slab> p = s.panels(96, 240, 2.2f, 3.0f, .16f);
            for (const Slab& q : p) {
                if ((q.id >> 16 & 3) == 0) s.frame(q, 22, 1.5f, 1.2f);
                for (int c = 0; c < 4; c++)
                    if (q.id >> (18 + c) & 1) s.disc(c & 1 ? q.x1 - 13.0f : q.x0 + 13.0f, c & 2 ? q.y1 - 13.0f : q.y0 + 13.0f, 4.0f, 1.6f, .8f, .5f);
            }
            s.all([&](int x, int y, int i) { s.h[i] += Sheet::fb(x, y, 90, 90, 3, 2) * .7f; });
            s.chips(9, .70f, .9f, 31), s.scratches(46, 70, .55f), s.grime(5, .30f, 41);
            break;
        }
        case MT_HULL: { // two and a half meters: the skin of a vehicle
            std::vector<Slab> p = s.panels(64, 210, 2.0f, 3.0f, .13f);
            for (const Slab& q : p) {
                const int wx = q.x1 - q.x0, wy = q.y1 - q.y0, what = q.id >> 16 & 7;
                if (what == 0 && wx > 60 && wy > 50) s.louvres(q, 12, 9, 3.5f);
                else if (what == 1 && wx > 60 && wy > 60) s.frame(q, 14, 1.4f, 1.4f);
                if (what > 2)
                    for (int e = 0; e < 2; e++) {
                        for (int x = q.x0 + 9; x < q.x1 - 6; x += 21) s.disc((float)x, e ? q.y1 - 9.0f : q.y0 + 9.0f, 2.0f, 1.2f, .85f, .25f);
                        for (int y = q.y0 + 30; y < q.y1 - 20; y += 21) s.disc(e ? q.x1 - 9.0f : q.x0 + 9.0f, (float)y, 2.0f, 1.2f, .85f, .25f);
                    }
            }
            s.chips(12, .71f, .85f, 57), s.scratches(30, 90, .5f), s.grime(4, .34f, 43);
            s.all([&](int x, int y, int i) { // dirt that ran down
                float d = smooth(.60f, .82f, Sheet::fb(x, y, 60, 3, 71, 3));
                s.a[i] *= 1 - .28f * d;
            });
            break;
        }
        case MT_CLOTH: weave(.8f, 4), folds(7, 21), s.grime(6, .22f, 22); break;
        case MT_CAMO: {
            folds(9, 25); // its threads are MT_CLOTH's, laid over it in mesh.frag
            for (int i = 0; i < N * N; i++) s.w[i] = .5f;
            s.all([&](int x, int y, int i) { // blocks of four tones
                const int c = 10, X = x / c * c, Y = y / c * c;
                float p = Sheet::fb(X, Y, 7, 9, 61, 3), q = Sheet::fb(X, Y, 9, 7, 67, 3);
                s.w[i] = p > .58f ? .12f : q > .60f ? .85f : p < .38f ? .30f : .55f;
            });
            break;
        }
        case MT_RUBBER:
            s.all([&](int x, int y, int i) {
                int c = (x + ((y / 32) & 1) * 32) % 64, d = y % 32;
                float e = (float)tmin(tmin(c, 63 - c), tmin(d, 31 - d));
                s.h[i] = 2.4f * smooth(1, 4, e) + Sheet::fb(x, y, 64, 64, 7, 3) * 1.2f, s.a[i] = (.62f + .42f * smooth(1, 4, e)) * (.86f + .28f * Sheet::fb(x, y, 7, 7, 8, 4));
            });
            break;
        case MT_STEEL:
            s.all([&](int x, int y, int i) {
                float b = Sheet::fb(x, y, 3, 150, 9, 3), c = Sheet::fb(x, y, 6, 6, 10, 5);
                s.h[i] = b * 1.1f, s.a[i] = .74f + .30f * b + .22f * (c - .5f);
            });
            s.scratches(60, 120, 0), s.grime(5, .35f, 12);
            break;
        case MT_CONCRETE: { // four meters: cast in panels, with the holes of the ties
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < 2; i++) {
                    Slab q = { i * 256, j * 256, i * 256 + 256, j * 256 + 256, rnd32(s.r) };
                    const float tone = 1 + ((q.id & 255) / 255.0f - .5f) * .14f;
                    for (int y = q.y0; y < q.y1; y++)
                        for (int x = q.x0; x < q.x1; x++) {
                            float d = Sheet::border(q, x, y);
                            int n = y * N + x;
                            s.h[n] -= 2.6f * smooth(2.4f, .8f, d), s.a[n] *= tone * (1 - .42f * smooth(2.4f, .6f, d));
                        }
                    for (int c = 0; c < 4; c++) s.disc(q.x0 + (c & 1 ? 200.0f : 56.0f), q.y0 + (c & 2 ? 200.0f : 56.0f), 3.6f, -2.6f, .45f, 0);
                }
            for (int i = 0; i < 900; i++) s.disc(s.R() * N, s.R() * N, s.R(.4f, 1.6f), -1.0f, .72f, 0);
            s.all([&](int x, int y, int i) {
                s.h[i] += Sheet::fb(x, y, 100, 100, 13, 3) * 1.1f;
                s.a[i] *= .80f + .36f * Sheet::fb(x, y, 5, 5, 14, 6);
                s.a[i] *= 1 - .30f * smooth(.56f, .80f, Sheet::fb(x, y, 40, 2, 15, 4)) * (1 - .6f * (float)(y % 256) / 256);
            });
            for (int c = 0; c < 5; c++) { // cracks
                float x = s.R() * N, y = s.R() * N, g = s.R() * 2 * PI;
                for (int i = 0; i < 60; i++) s.stroke(x, y, g, 4, .7f, -1.4f, .45f, 0), x += cosf(g) * 3, y += sinf(g) * 3, g += s.R(-.55f, .55f);
            }
            break;
        }
        case MT_SHEET: // corrugated steel, the ribs upright
            s.all([&](int x, int y, int i) {
                float q = (float)(x % 64) / 64, p = smooth(.10f, .24f, q) * smooth(.74f, .60f, q);
                s.h[i] = p * 11, s.a[i] = .70f + .34f * p;
                s.a[i] *= .86f + .26f * Sheet::fb(x, y, 6, 6, 16, 5);
                s.a[i] *= 1 - .45f * smooth(3.0f, 1.0f, (float)tmin(y, N - 1 - y));
            });
            s.chips(8, .69f, .55f, 81), s.scratches(30, 60, .5f);
            s.all([&](int x, int y, int i) { s.a[i] *= 1 - .32f * smooth(.58f, .80f, Sheet::fb(x, y, 70, 3, 17, 3)); });
            break;
        case MT_TREAD: // plate with raised lozenges, to walk on
            s.all([&](int x, int y, int i) {
                int cx = x / 32, cy = y / 32;
                float u = (x % 32 - 15.5f) / 16, v = (y % 32 - 15.5f) / 16, a = (cx + cy) & 1 ? .7854f : -.7854f;
                float p = u * cosf(a) + v * sinf(a), q = -u * sinf(a) + v * cosf(a), d = p * p / .85f + q * q / .055f, k = smooth(1.2f, .7f, d);
                s.h[i] = k * 2.6f, s.a[i] = .74f + .34f * k, s.w[i] = k * .35f;
            });
            s.grime(5, .45f, 18), s.scratches(40, 60, .4f);
            break;
        case MT_HAZARD:
            s.all([&](int x, int y, int i) {
                float q = (float)((x + y) % 128) / 128;
                s.w[i] = smooth(.48f, .50f, q) * smooth(1.0f, .98f, q), s.a[i] = 1;
            });
            s.all([&](int x, int y, int i) {
                float c = smooth(.64f, .68f, Sheet::fb(x, y, 11, 11, 19, 5));
                s.a[i] *= 1 - .45f * c, s.h[i] = -c, s.a[i] *= .80f + .3f * Sheet::fb(x, y, 5, 5, 20, 4);
            });
            break;
        case MT_GUN: { // a hand wide: fine grain, screws, thin seams
            std::vector<Slab> p = s.panels(150, 330, 2.4f, 3.2f, .12f);
            for (const Slab& q : p) {
                if (q.id >> 20 & 1) s.disc(q.x0 + 22.0f, q.y0 + 22.0f, 7, -2, .55f, .3f);
                if (q.id >> 21 & 1) s.disc(q.x1 - 22.0f, q.y1 - 22.0f, 7, -2, .55f, .3f);
            }
            s.all([&](int x, int y, int i) { s.h[i] += Sheet::fb(x, y, 200, 200, 23, 2) * .7f, s.a[i] *= .86f + .26f * Sheet::fb(x, y, 9, 9, 24, 5); });
            s.chips(7, .75f, .7f, 91), s.scratches(34, 80, .5f);
            break;
        }
        case MT_BURLAP: weave(1.8f, 8), folds(12, 27), s.grime(5, .30f, 28); break;
        case MT_BARK:
            s.all([&](int x, int y, int i) {
                float f = Sheet::fb(x, y, 16, 3, 29, 5), g = 1 - fabsf(f * 2 - 1);
                s.h[i] = -9 * smooth(.72f, 1, g) + 4 * f, s.a[i] = 1.12f - .65f * smooth(.72f, 1, g) + .3f * (Sheet::fb(x, y, 50, 12, 30, 3) - .5f);
            });
            break;
        case MT_ROCK:
            s.all([&](int x, int y, int i) {
                float f = Sheet::fb(x, y, 4, 5, 33, 7), g = 1 - fabsf(Sheet::fb(x, y, 5, 4, 34, 5) * 2 - 1), l = Sheet::fb(x, y, 2, 22, 35, 4);
                s.h[i] = f * 34 + l * 7 - 7 * smooth(.86f, 1, g), s.a[i] = .62f + .55f * f + .22f * (l - .5f) - .30f * smooth(.88f, 1, g);
            });
            break;
        case MT_TECH: { // machinery behind walls: small plates, vents, a few lamps
            std::vector<Slab> p = s.panels(34, 130, 1.8f, 3.6f, .34f);
            for (const Slab& q : p) {
                const int wx = q.x1 - q.x0, wy = q.y1 - q.y0, what = q.id >> 16 & 7;
                const float lift = (q.id >> 24 & 3) * 2.0f;
                for (int y = q.y0 + 4; y < q.y1 - 4; y++)
                    for (int x = q.x0 + 4; x < q.x1 - 4; x++) s.h[Sheet::I(x, y)] += lift;
                if (what < 2 && wx > 34 && wy > 34) s.louvres(q, 8, 8, 4);
                else if (what == 2) s.frame(q, 9, 1.3f, 2);
                else if (what == 3) s.disc((q.x0 + q.x1) * .5f, (q.y0 + q.y1) * .5f, tmin(wx, wy) * .27f, -3, .5f, 0);
                else if (what == 4)
                    for (int e = 0; e < 3; e++) s.disc(q.x0 + 10.0f + e * 8, q.y0 + 10.0f, 2, .5f, 1.5f, 1);
            }
            s.grime(5, .35f, 36);
            break;
        }
        }
    }
    void make() {
        size_t all_ = 0;
        for (int m = 0; m < MIPS; m++) at[m] = all_, all_ += (size_t)(N >> m) * (N >> m) * 4 * LAYERS;
        px.resize(all_);
        gang().run(LAYERS, 1, [&](int k) {
            Sheet s(7001 + k * 97);
            draw(k, s);
            std::vector<float> c((size_t)N * N * 4);
            const float up = k == MT_ROCK ? .55f : .8f;
            for (int y = 0; y < N; y++)
                for (int x = 0; x < N; x++) {
                    float dx = (s.h[Sheet::I(x - 1, y)] - s.h[Sheet::I(x + 1, y)]) * .5f * up, dy = (s.h[Sheet::I(x, y - 1)] - s.h[Sheet::I(x, y + 1)]) * .5f * up, l = 1 / sqrtf(1 + dx * dx + dy * dy);
                    float* o = &c[((size_t)y * N + x) * 4];
                    o[0] = dx * l * .5f + .5f, o[1] = dy * l * .5f + .5f, o[2] = clampf(s.a[y * N + x] * .5f, 0, 1), o[3] = clampf(s.w[y * N + x], 0, 1);
                }
            for (int m = 0, n = N; m < MIPS; m++, n /= 2) {
                u8* o = &px[at[m] + (size_t)k * n * n * 4];
                for (size_t i = 0; i < (size_t)n * n * 4; i++) o[i] = (u8)(c[i] * 255 + .5f);
                if (n == 1) break;
                const int h = n / 2;
                std::vector<float> d((size_t)h * h * 4);
                for (int y = 0; y < h; y++)
                    for (int x = 0; x < h; x++)
                        for (int q = 0; q < 4; q++) d[((size_t)y * h + x) * 4 + q] = (c[((size_t)y * 2 * n + x * 2) * 4 + q] + c[((size_t)y * 2 * n + x * 2 + 1) * 4 + q] + c[((size_t)(y * 2 + 1) * n + x * 2) * 4 + q] + c[((size_t)(y * 2 + 1) * n + x * 2 + 1) * 4 + q]) * .25f;
                c.swap(d);
            }
        });
    }
};
