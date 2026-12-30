// growwonder.h - what people travel far to see: travertine pools, basalt, geysers, hoodoos, frozen falls; and what people dug, cut and
// poured: locks, storm barriers, stepwells, dry docks, bunkers, temples in the rock, mazes. Included by growdeep.h, inside its namespace,
// last. Made in meters where it matters, looking toward -z; putDown and landed turn it round and make it as big as it was asked for.
#pragma once

enum { K_WONDER = 47 }; // its place among the kinds
static const char* const WONDERS[] = { "travertine pools", "basalt columns", "hot spring", "sulfur chimneys", "geyser", "hoodoos", "fairy chimneys", "frozen waterfall", "shatter cones", "canal lock", "tetrapods", "storm barrier", "stepwell", "dry dock", "skybridge", "bunker", "temple in the rock", "maze", "quarry blocks", "canal boat",
                                         "seed vault", "torii", "tunnel", "pyramid", "obelisk", "spiral tower", "treehouse", "hanging monastery", "ziggurat", "dolmen", "standing stones", "amphitheater", "burial mound", "domed tomb", "dish on legs", "dish in a hollow", "infinity pool", "sea fort", "artificial reef", "ruined factory", "grain elevator", "intake tower", "bell-mouth spillway", "sunken plaza", "sluice", "pavilion", "arched bridge", "mud brick houses", "tunnel lining" };
enum { WN_POOLS, WN_BASALT, WN_SPRING, WN_SULFUR, WN_GEYSER, WN_HOODOO, WN_FAIRY, WN_ICE, WN_SHATTER, WN_LOCK, WN_TETRA, WN_BARRIER, WN_WELL, WN_DOCK, WN_SKYWAY, WN_BUNKER, WN_TEMPLE, WN_MAZE, WN_BLOCKS, WN_BOAT,
       WN_VAULT, WN_TORII, WN_TUNNEL, WN_PYRAMID, WN_OBELISK, WN_SPIRAL, WN_TREEHOUSE, WN_HANGING, WN_ZIGGURAT, WN_DOLMEN, WN_MENHIR, WN_AMPHI, WN_TUMULUS, WN_MAUSOLEUM, WN_DISH, WN_BOWL, WN_INFINITY, WN_FORT, WN_REEF, WN_RUIN, WN_ELEVATOR, WN_INTAKE, WN_SPILL, WN_PLAZA, WN_SLUICE, WN_PAVILION, WN_MOONBRIDGE, WN_ADOBE, WN_LINING, WN_N };
enum { WO_WHAT, WO_SIZE, WO_MANY, WO_WIDE, WO_ROUGH, WO_LIT };
static const Knob WONDER[] = {
    { "what", 0, WN_N - 1, 1, 0, WONDERS },
    { "size, m", .5f, 400, .5f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "width", .5f, 2, .01f, 0, 0 },
    { "rough, worn", 0, 1, .01f, "looks", 0 },
    { "steam, water, lights", 0, 1, 1, 0, NOYES },
};
static vec3 firstHit(float yaw) { return V(sinf(yaw), 0, -cosf(yaw)); } // 0 looks at whoever stands in front
static void sprayOver(Yard& y, vec3 o, vec3 X, vec3 out, float W, float H, float much, u32 sd); // graffiti, in growplay.h
#include "growgreat.h"

static void wonder(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[WO_WHAT], many = (int)v[WO_MANY];
    const float W = v[WO_WIDE], rough = v[WO_ROUGH];
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 147);
    Yard y = { m, r, fine, v[WO_LIT] > .5f, 1, q.c[0], q.c[1], q.c[2] };
    const vec3 A = y.A, B = y.B, C = y.C, DARK = V(.05f, .045f, .045f), WAT = V(.10f, .36f, .42f);
    auto S = [&](int i, int j) { return spot(i, j, 47, sd); };
    auto shell = [&](float x, float y0, float y1, float z0, float z1, vec3 col) { // the outside of a pit, for whoever sees it from there
        m.quad(V(-x, y0, z0), V(x, y0, z0), V(x, y1, z0), V(-x, y1, z0), col, -EZ), m.quad(V(-x, y0, z1), V(x, y0, z1), V(x, y1, z1), V(-x, y1, z1), col, EZ);
        for (int g = -1; g <= 1; g += 2) m.quad(V(g * x, y0, z0), V(g * x, y0, z1), V(g * x, y1, z1), V(g * x, y1, z0), col, EX * (float)g);
    };
    auto steam = [&](vec3 o, vec3 lean, float high, float w0, float w1, int n, u32 s) { // puffs that come apart further up
        n = y.n(n, tmax(3, n / 4));
        Rng h(s, 5);
        const size_t from = m.v.size();
        for (int i = 0; i < n; i++) {
            const float t = powf((i + .5f) / n, .85f), R = lerpf(w0, w1, powf(t, .7f)) * (1 - .55f * powf(t, 5)) * h(.65f, 1.3f), a = h(0, 6.28f);
            const vec3 c = o + UP * (high * t) + lean * (t * t) + round_(a) * (R * h(.1f, 1.0f) * smooth(0, .5f, t));
            net(m, y.n(13, 6), y.n(8, 4), true, BODY, [&](float u, float k) { const float e = PI * (k - .5f); const vec3 d = V(cosf(e) * cosf(2 * PI * u), sinf(e), cosf(e) * sinf(2 * PI * u)); return c + V(d.x, d.y * .85f, d.z) * (R * (1 + 1.1f * bumpy(d + UP * (i * 3.0f), 2.1f, s))); }, [&](float, float, vec3 p, vec3 nn) { return mix(V(.84f, .88f, .92f), V(1, 1, 1), clampf(.5f + .5f * nn.y + .25f * t, 0, 1)); });
        }
        for (size_t i = from; i < m.v.size(); i++) { // light goes through it: it is bright on the side away from the sun too
            Vtx& q = m.v[i];
            const vec3 k = norm(V(q.n[0], q.n[1], q.n[2]) * (.45f / 127) + UP * .8f);
            q.n[0] = (int8_t)(k.x * 127), q.n[1] = (int8_t)(k.y * 127), q.n[2] = (int8_t)(k.z * 127);
        }
    };
    bool built = true; // by people: it gets dirty, and rods stay as thick as they are

    if (what >= WN_VAULT) great(y, what, many, W, rough, sd, built);
    else if (what == WN_POOLS) { // each spills over its rim into the ones below
        built = false;
        const int rows = tmax(2, tmin(7, (int)sqrtf((float)many) + 1)), round_n = rows > 5 ? y.n(32, 9) : y.n(42, 13), up_n = rows > 5 ? y.n(7, 3) : y.n(10, 4), in_n = rows > 5 ? y.n(2, 1) : y.n(4, 1);
        for (int j = 0; j < rows; j++) {
            const int n = tmax(1, rows + 1 - j);
            const float top = .055f + j * .075f;
            for (int i = 0; i < n; i++) {
                const vec3 c = V((i - (n - 1) * .5f + (S(i, j) - .5f) * .5f) * .22f * W, 0, j * .13f + .05f * S(i, j + 20));
                const float R = (.13f + .06f * S(i, j + 40)) * W, high = top + .03f * (S(i, j + 60) - .5f);
                const u32 s = sd + i * 31 + j * 7;
                auto edge = [&](float a) { return R * (1 + .55f * bumpy(round_(a), 1.1f, s) + .06f * sinf(a * 5 + s)); };
                net(m, round_n, up_n, true, BODY, [&](float u, float t) {
                    const float a = 2 * PI * u, w = smooth(0, .75f, t), flute = (.5f + .5f * sinf(a * 11+ 4 * bumpy(round_(a), 2, s))) * (1 - w);
                    if (t < .75f) { const float k = t / .75f; return c + round_(a) * (edge(a) * (1.10f - .10f * powf(k, 2) + rough * .06f * flute + .035f * sinf(k * PI))) + UP * (high * k); }
                    const float k = (t - .75f) / .25f;
                    return c + round_(a) * (edge(a) * (1 - .13f * k)) + UP * (high + .010f * sinf(k * PI) - .014f * k);
                }, [&](float u, float t, vec3 p, vec3) { return mix(B, A, clampf(patch(V(u * 40, p.y * 8, (float)i), 1, s) * .6f + smooth(.4f, .8f, t) * .7f, 0, 1)) * (.80f + .22f * smooth(0, .7f, t)); });
                net(m, round_n, in_n, true, UP,[&](float u, float t) { return c + round_(2 * PI * u) * (edge(2 * PI * u) * .92f * (1 - t)) + UP * (high - .006f); }, [&](float, float t, vec3, vec3) { return y.lit ? mix(mix(C, V(.85f, .97f, .95f), .55f), C, smooth(0, .7f, t)) : A * .93f; });
            }
        }
        flatFoot(m);
    } else if (what == WN_BASALT) { // it cracks into six sides as it cools
        built = false;
        const int R = tmax(1, tmin(8, 1 + many / 5));
        const float s = .5f / (R + .5f), H = .75f * W;
        for (int a = -R; a <= R; a++)
            for (int b = -R; b <= R; b++) {
                if (abs(a + b) > R) continue;
                const float x = (a + b * .5f) * s * .98f, z = b * .866f * s * .98f, e = sqrtf(x * x + z * z) / .5f;
                const float t = clampf(1 - .9f * powf(e, 2.2f) * rough - .26f * S(a + 50, b + 50) - .30f * patch(V(x, 0, z), 5, sd), .05f, 1), h = floorf(H * t / .035f) * .035f;
                const vec3 lean = V(x, 0, z) * (.30f * rough), c = V(x, 0, z), base = mix(A, B, S(a + 50, b + 80)) * (.86f + .2f * S(a + 9, b + 9));
                const int parts = y.n(tmax(1, (int)(h / .11f)), 1);
                for (int k = 0; k < 6; k++) {
                    const vec3 d0 = round_((k + .5f) * PI / 3) * (s * .565f), d1 = round_((k + 1.5f) * PI / 3) * (s * .565f);
                    if (e > .8f || h > .12f)
                        for (int p = 0; p < parts; p++) {
                            const float y0 = h * p / parts, y1 = h * (p + 1) / parts, in = parts > 1 ? .985f : 1;
                            m.quad(c + lean * y0 + d0 * in + UP * y0, c + lean * y0 + d1 * in + UP * y0, c + lean * y1 + d1 + UP * y1, c + lean * y1 + d0 + UP * y1, base * (.62f + .30f * y1 / H + .10f * S(p, k + a * 7 + b * 13)), d0 + d1);
                        }
                    m.tri(c + lean * h + UP * (h - .004f), c + lean * h + d0 + UP * h, c + lean * h + d1 + UP * h, mix(base, C, .55f * patch(c, 9, sd + 2)) * 1.12f, UP);
                }
            }
    } else if (what == WN_SPRING) { // hot in the middle; what lives round it needs it cooler, each its own color
        built = false;
        const vec3 ring[8] = { V(.72f, .66f, .56f), V(.60f, .34f, .16f), B, V(.92f, .74f, .22f), V(.55f, .72f, .30f), V(.24f, .68f, .62f), A, A * .55f };
        net(m, y.n(90, 26), y.n(40, 12), true, UP, [&](float u, float t) {
            const vec3 d = round_(2 * PI * u);
            const float k = 1 - t;
            return d * (.5f * k * (1 + .35f * bumpy(d, 1.2f, sd) + .22f * smooth(.7f, 1, k) * bumpy(d, 7, sd + 1))) + UP * (.016f * smooth(1, .72f, k) - .007f * smooth(.66f, .60f, k));
        }, [&](float u, float t, vec3 p, vec3) {
            const float f = clampf(t * 1.25f + .16f * (t < .5f) * bumpy(round_(2 * PI * u), 9, sd + 3) + .05f * bumpy(p, 12, sd + 4), 0, .999f) * 7;
            return mix(ring[(int)f], ring[(int)f + 1], smooth(.15f, .85f, f - floorf(f)));
        });
        if (y.lit) for (int i = 0; i < 3; i++) steam(V((i - 1) * .13f, .01f, .06f * i), V(.10f, 0, .04f), .15f + .05f * i, .010f, .026f, 8, sd + i);
    } else if (what == WN_SULFUR || what == WN_GEYSER) {
        built = false;
        const bool jet = what == WN_GEYSER;
        const int n = jet ? 1 : tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + sd, e = i ? .40f * sqrtf(i / (float)n) : 0, H = jet ? .085f : (i ? r(.12f, .30f) : .42f) * (.6f + .4f * W), R = jet ? .13f * W : H * r(.38f, .55f) * W;
            const vec3 c = round_(a) * e;
            const u32 s = sd + i * 17;
            net(m, y.n(28, 10), y.n(20, 8), true, BODY, [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float up = tmin(1.0f, t / .85f), in = tmax(0.0f, (t - .85f) / .15f), k = R * lerpf(1, .30f, powf(up, .55f)) * (1 - .55f * in) * (1 + (.4f + rough) * bumpy(d + UP * (up * 3 + s), 2.4f, s));
                return c + d * tmax(.002f, k) + UP * (H * up * (1 + .12f * bumpy(d, 2, s + 2)) - H * .35f * in);
            }, [&](float u, float t, vec3 p, vec3) { return t > .9f ? DARK * 2 : mix(mix(A, B, patch(p + V(0, (float)i, 0), 11, s, 2)), C, smooth(.55f, .75f, patch(p, 23, s + 5, 2))) * (.78f + .3f * t); });
            for (int k = 0; k < (jet ? 0 : y.n(26, 4)); k++) { // crystals on its lip
                const float g = r(0, 6.28f), t = r(.45f, 1), w = R * lerpf(1, .30f, powf(t, .55f));
                const vec3 p = c + round_(g) * (w * 1.02f) + UP * (H * t);
                bar(m, p, p + norm(round_(g) + UP * r(-.2f, .9f)) * r(.012f, .035f), .0045f, 4, A * r(.95f, 1.15f));
            }
            if (y.lit && !jet && i < 5) { const float up = r(.26f, .46f); steam(c + UP * (H * .9f), V(.13f, 0, .05f) * r(.6f, 1.2f), up, R * .20f, R * .52f, 7, s); }
        }
        if (!jet) for (int i = 0; i < y.n(70, 12); i++) { const float a = r(0, 6.28f), e = r(.1f, .5f); chip(m, round_(a) * e, r(.008f, .03f), r, mix(A, C, r()) * r(.8f, 1.1f)); }
        if (jet && y.lit) {
            for (int i = 0; i < 9; i++) { // threads of water round the one that goes up furthest
                const float a = i * GOLD, h = i ? r(.45f, .85f) : .95f, w = i ? r(.03f, .10f) : 0;
                std::vector<vec3> l;
                for (int k = 0; k <= 8; k++) { const float t = k / 8.0f; l.push_back(round_(a) * (w * t * t + .012f) + UP * (.07f + h * (1 - powf(1 - t, 2)) * (1 - .08f * t * t))); }
                worm(m, l, { .010f, .016f, .022f, .012f, .0f }, y.n(9, 4), y.n(26, 8), [&](float t, float g, vec3 p, vec3) { return mix(C, V(1, 1, 1), clampf(.35f + t + .5f * bumpy(p, 40, sd + i), 0, 1)); });
            }
            steam(V(0, .24f, 0), V(.20f, 0, .08f), .74f, .030f, .095f * W, 26, sd + 9);
            steam(V(.03f, .08f, .02f), V(.26f, 0, .10f), .42f, .020f, .055f * W, 13, sd + 19);
            for (int g = 0; g < 2; g++) net(m, y.n(44, 12), 3, true, UP, [&](float u, float t) { const vec3 d = round_(2 * PI * u); return d * ((g ? .10f : .24f) * (1 - t) * (1 + .5f * bumpy(d, 2, sd + g))) + V(g ? .16f : 0, .003f + .002f * g, g ? -.10f : 0); }, [&](float, float t, vec3, vec3) { return g ? mix(B, WAT * 1.5f, smooth(.2f, .5f, t)) : mix(B, A, t); });
        }
        flatFoot(m);
    } else if (what == WN_HOODOO || what == WN_FAIRY) {
        built = false;
        const bool fairy = what == WN_FAIRY;
        const int n = tmin(many, 16);
        const float spread_ = n > 1 ? .22f * sqrtf((float)n) * W : 0;
        for (int i = 0; i < n; i++) {
            const float a = i * GOLD + sd, H = i ? r(.45f, .95f) : 1, R = (fairy ? .20f : .085f) * W * (.55f + .45f * H) * r(.85f, 1.15f);
            const vec3 c = round_(a) * (spread_ * sqrtf(i / (float)n));
            const u32 s = sd + i * 23;
            auto rr = [&](float t, vec3 d) {
                const float hard = noise(V(3, t * H * (fairy ? 4 : 11) + i * 9, 5), sd); // which layers wear down first is the same all round
                const float k = fairy ? R * powf(tmax(0.0f, 1.02f - .86f * t), .85f) * (.94f + .12f * hard) : R * (.55f + .75f * smooth(.25f, .75f, hard)) * (1 + 1.1f * expf(-t * 7)) * (1 - .35f * t);
                return tmax(.004f, k * (1 + (.15f + .35f * rough) * bumpy(d + UP * (t * 4 + i), 2, s) + (fairy ? .035f * sinf(atan2f(d.z, d.x) * 9 + 5 * hard) * (1 - t) : 0)));
            };
            net(m, y.n(22, 8), y.n(fairy ? 26 : 36, fairy ? 8 : 12), true, BODY, [&](float u, float t) { const vec3 d = round_(2 * PI * u); return c + d * rr(t, d) + UP * (H * t); }, [&](float, float t, vec3 p, vec3 nn) {
                const float band = noise(V(1, (p.y + .012f * bumpy(p, 5, sd)) * (fairy ? 7 : 26), 2), sd);
                return mix(mix(A, B, smooth(.35f, .65f, band)), C, fairy ? 0 : smooth(.66f, .76f, band) * .8f) * (.80f + .22f * clampf(nn.y + .5f, 0, 1));
            });
            const float cap = rr(1, UP) + (fairy ? .055f * W : .052f * W) * H;
            if (S(i, 3) > .12f || !i) rockAt(m, c + UP * (H + cap * .30f), fairy ? V(cap, cap * .95f, cap) : V(cap * 1.15f, cap * .55f, cap), r(0, 6), r, y.n(20, 8), y.n(12, 5), rough, [&](vec3 p, vec3 nn) { return C * (fairy ? .8f : .92f) * (.78f + .25f * clampf(nn.y + .4f, 0, 1)); });
            if (!fairy || H < .55f) continue;
            for (int k = 0; k < y.n(7, 3); k++) { // people live in them
                const float t = k ? .16f + .085f * k : .055f, yaw = k ? r(-1.3f, 1.3f) : r(-.3f, .3f), w = k ? .014f : .022f, h = k ? .020f : .05f;
                const vec3 f = firstHit(yaw), x = V(-f.z, 0, f.x), p = c + f * (rr(t, f) + .004f) + UP * (H * t), up = norm(UP - f * .28f);
                const bool on = y.lit && S(i, k + 30) < .5f;
                m.quad(p - x * (w * 1.5f) - up * (h * 1.2f), p + x * (w * 1.5f) - up * (h * 1.2f), p + x * (w * 1.5f) + up * (h * 1.3f), p - x * (w * 1.5f) + up * (h * 1.3f), B * .78f, f);
                m.glow = on;
                const vec3 o = p + f * .003f, col = on ? GLOWARM : DARK;
                m.quad(o - x * w - up * h, o + x * w - up * h, o + x * w + up * (h * .6f), o - x * w + up * (h * .6f), col, f);
                m.tri(o - x * w + up * (h * .6f), o + x * w + up * (h * .6f), o + up * (h * 1.15f), col, f);
                m.glow = false;
            }
        }
        flatFoot(m);
    } else if (what == WN_ICE) { // columns side by side, grown together, and icicles between them
        built = false;
        const int n = tmax(6, many);
        for (int i = 0; i < n * 2; i++) {
            const bool hang = i >= n;
            const float s = ((i % n) + .5f) / n * 2 - 1, x = (s * .5f + r(-.02f, .02f)) * W, R = (hang ? r(.012f, .026f) : r(.055f, .085f) * (1 - .35f * s * s) * sqrtf(14.0f / n)) * W, top = 1 - .10f * s * s - r(0, .05f), low = hang ? top - r(.12f, .45f) : 0, z = hang ? -r(.09f, .15f) : r(-.05f, .04f);
            const u32 k = sd + i * 11;
            if (hang && !fine && i % 3) continue;
            net(m, y.n(hang ? 8 : 16, hang ? 4 : 7), y.n(hang ? 7 : 26, hang ? 3 : 9), true, BODY, [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float tier = fabsf(sinf(t * 9 + S(i, 5) * 6)), w = hang ? R * powf(tmax(0.0f, 1 - t), .8f) : R * (1 + .9f * smooth(.7f, 1, t) - .45f * smooth(.10f, 0, t)) * (.72f + .42f * tier);
                return V(x, lerpf(top, low, t), z) + V(d.x, 0, d.z * 1.1f) * (w * (1 + (.25f + .4f * rough) * bumpy(d + UP * (t * 9 + i), 2, k) + .06f * sinf(u * 2 * PI * 6 + i))) - EZ * (hang ? 0 : .05f * smooth(.5f, 1, t));
            }, [&](float u, float t, vec3 p, vec3 nn) { return mix(mix(A, B, patch(V(p.x * 9, p.y * 2.2f, p.z * 9), 1, sd, 1.9f)), C, .75f * smooth(.35f, .8f, nn.y) + .45f * smooth(.93f, 1, t)) * (.84f + .16f * clampf(-nn.z + .3f, 0, 1)); });
        }
        for (int i = 0; i < y.n(12, 5); i++) rockAt(m, V(r(-.55f, .55f) * W, .02f, -r(.10f, .24f)), V(1, .7f, 1) * r(.03f, .085f), r(0, 6), r, y.n(12, 6), y.n(8, 4), rough, [&](vec3, vec3 nn) { return mix(A, C, clampf(nn.y + .5f, 0, 1)); });
        flatFoot(m);
    } else if (what == WN_SHATTER) { // only a hit from space does that to rock: fans of grooves, all from one side
        built = false;
        rockAt(m, V(0, .16f, 0), V(.50f, .26f, .34f), .3f, r, y.n(26, 10), y.n(16, 6), rough, [&](vec3 p, vec3 nn) { return mix(A, B, patch(p, 5, sd)) * (.7f + .2f * nn.y); });
        for (int i = 0; i < tmin(many, 18); i++) {
            const float a = i * GOLD, e = sqrtf((i + .3f) / tmin(many, 18)) * .36f, L = r(.18f, .34f) * (1.2f - e), R = L * r(.36f, .55f) * W;
            const vec3 foot = V(cosf(a) * e * 1.1f, .20f * (1 - e * 1.6f), sinf(a) * e * .8f), ax = norm(V(.30f, 1, -.25f) + round_(a) * .35f);
            const Axes f = axes(ax);
            net(m, y.n(72, 12), y.n(9, 3), true, BODY, [&](float u, float t) { const float g = 2 * PI * u, ridge = powf(fabsf(sinf(g * 9 + i)), .6f) * .10f + powf(fabsf(sinf(g * 18 + 2 * i)), .7f) * .06f; return foot + ax * (L * t) + f.at(g) * (R * (1 - t) * (1 + .5f * (1 - t) * (1 - t)) * (.88f + ridge)); }, [&](float u, float t, vec3 p, vec3) { return mix(A, B, patch(p, 7, sd + i)) * (.66f + .50f * powf(fabsf(sinf(2 * PI * u * 9 + i)), .6f)); });
        }
        flatFoot(m);
    } else if (what == WN_LOCK) { // boats go up and down in it. The canal runs along z
        const float w = 3.6f * W, L = 24, H = 5.5f;
        slab(y, -w - 3, w + 3, -.5f, 0, -L, L, C * .7f);
        for (int g = -1; g <= 1; g += 2) {
            for (int i = 0; i < y.n(12, 4); i++) for (int j = 0; j < y.n(5, 2); j++) { // big stones
                const float d = 2 * L / y.n(12, 4), h = (H - .3f) / y.n(5, 2), z = -L + d * (i + .5f);
                brick(m, V(g * (w + 1.5f), h * (j + .5f), z), EX * 1.5f, UP * (h * .485f), EZ * (d * .492f), mix(A, C, S(i + g * 40, j) * .5f) * (j ? 1 : .7f));
            }
            slab(y, g * w - g * .15f, g * (w + 3), H - .3f, H, -L, L, B);
            for (float z : { -15.0f, 15.0f }) { // a gate: two leaves that lean on each other against the water
                const vec3 h = V(g * w, 0, z), tip = V(0, 0, z + w * .32f), d = norm(tip - h), o = V(-d.z, 0, d.x);
                const float l = len(tip - h);
                brick(m, h + d * (l * .5f) + UP * 2.9f, d * (l * .5f), UP * 2.7f, o * .16f, V(.16f, .15f, .14f));
                for (int k = 0; k < y.n(5, 2); k++) brick(m, h + d * (l * .5f) + UP * (.6f + k * 1.15f), d * (l * .5f), UP * .13f, o * .26f, V(.27f, .22f, .17f));
                hose(m, { tip + UP * 5.9f, h + UP * 5.9f, h - d * 5 + UP * 5.9f }, { .20f, .24f, .30f }, y.n(6, 4), V(.14f, .14f, .14f)); // to push it open with
                brick(m, h - d * 4.6f + UP * 5.9f, d * .5f, UP * .33f, o * .33f, V(.93f, .93f, .90f));
            }
            for (float z : { -20.0f, 0.0f, 20.0f }) turned(m, V(g * (w + .7f), H, z), UP, { { 0, .16f, DARK * 2 }, { .35f, .13f, DARK * 2 }, { .4f, .24f, DARK * 2 }, { .55f, .22f, V(.9f, .9f, .88f) }, { .6f, 0, V(.9f, .9f, .88f) } }, y.n(10, 5));
            if (fine) rungs(y, V(g * (w - .1f), .6f, -6.0f * g), H - .6f, EX * (float)-g, .5f, STEEL);
        }
        slab(y, -w, w, 0, y.lit ? 3.0f : .1f, -14, 15, WAT * .75f), slab(y, -w, w, 0, 4.6f, 16.5f, L, WAT * .85f), slab(y, -w, w, 0, 1.4f, -L, -14, WAT * .70f);
        slab(y, w + 3.6f, w + 9.6f, -.5f, H + 3, -3, 5, V(.80f, .74f, .62f)); // whoever looks after it lives here
        for (int g = -1; g <= 1; g += 2) m.quad(V(w + 6.6f, H + 5.4f, -3.5f), V(w + 6.6f, H + 5.4f, 5.5f), V(w + 6.6f + g * 3.6f, H + 2.8f, 5.5f), V(w + 6.6f + g * 3.6f, H + 2.8f, -3.5f), V(.48f, .24f, .17f), UP + EX * (g * .8f));
        for (float z : { -3.0f, 5.0f }) m.tri(V(w + 3.6f, H + 3, z), V(w + 9.6f, H + 3, z), V(w + 6.6f, H + 5.3f, z), V(.76f, .70f, .58f), EZ * (z < 0 ? -1.0f : 1.0f));
        panes(y, V(w + 3.6f, H + .7f, -3), EX * 6, UP * 1.7f, -EZ, 3, 1, V(.2f, .28f, .32f), .7f), panes(y, V(w + 3.6f, H + .7f, 5), EZ * -8, UP * 1.7f, -EX, 4, 1, V(.2f, .28f, .32f), .7f);
    } else if (what == WN_TETRA) { // four legs hook into each other and the waves run dead in them
        for (int i = 0; i < many; i++) {
            const int layer = i < many * 3 / 5 ? 0 : i < many * 9 / 10 ? 1 : 2, first_ = layer == 0 ? 0 : layer == 1 ? many * 3 / 5 : many * 9 / 10, in = tmax(1, (layer == 0 ? many * 3 / 5 : layer == 1 ? many * 9 / 10 : many) - first_);
            const float e = sqrtf((i - first_ + .5f) / in) * .92f * sqrtf((float)in), a = (i - first_) * GOLD + layer;
            const vec3 c = many == 1 ? V(0, .62f, 0) : V(cosf(a) * e * 1.35f * W, .62f + layer * .98f, sinf(a) * e), up = many == 1 ? UP : norm(UP + r.dir() * (.2f + rough));
            const Axes f = axes(up);
            const float turn = r(0, 6.28f);
            const vec3 col = mix(A, B, r()) * r(.86f, 1.08f);
            for (int k = 0; k < 4; k++) {
                const vec3 d = k ? norm(f.at(turn + k * 2 * PI / 3) * .943f - up * .333f) : up;
                if (fine || many == 1) hose(m, { c, c + d * .20f, c + d * 1.02f, c + d * 1.10f }, { .34f, .36f, .25f, .19f }, y.n(9, 5), col * (c.y < 1 ? .88f : 1));
                else hose(m, { c, c + d * 1.08f }, { .37f, .25f }, 4, col * (c.y < 1 ? .88f : 1));
            }
        }
    } else if (what == WN_BARRIER) { // open for ships and the tide, shut when a storm comes. The sea is in front
        const int n = tmax(1, tmin(many, 14));
        const float w = 20 * W, X = n * w * .5f;
        for (int i = 0; i <= n; i++) {
            const float x = -X + i * w;
            slab(y, x - 2.6f, x + 2.6f, 0, 14, -9, 9, A);
            for (int g = -1; g <= 1; g += 2) turned(m, V(x, 0, g * 9.0f), UP, { { 0, 2.6f, A * .7f }, { 5, 2.6f, A * .9f }, { 14, 2.6f, A }, { 14, 0, A } }, y.n(16, 7));
            slab(y, x - 2.0f, x + 2.0f, 14, 34, -4.5f, -.5f, A * .97f), slab(y, x - 2.4f, x + 2.4f, 31, 36.5f, -5.4f, .4f, B);
            panes(y, V(x - 2.0f, 32.4f, -5.4f), EX * 4, UP * 2.2f, -EZ, 3, 1, V(.18f, .26f, .32f), .7f);
            if (fine) for (int k = 0; k < 6; k++) slab(y, x - 2.05f, x + 2.05f, 16 + k * 2.4f, 16.2f + k * 2.4f, -4.55f, -.45f, A * .8f);
            glim(y, V(x, 37, -2.5f), .4f, V(1, .22f, .14f));
        }
        const float shut = y.lit ? 15 : 0;
        for (int i = 0; i < n; i++) {
            const float x0 = -X + i * w + 2.6f, x1 = x0 + w - 5.2f, lift = i % 5 == 2 ? tmax(shut, 6.0f) : shut;
            slab(y, x0, x1, lift + 1, lift + 12, -2.8f, -2.2f, C); // the gate, with its ribs
            for (int k = 0; k < 4; k++) slab(y, x0, x1, lift + 1.2f + k * 3.1f, lift + 1.8f + k * 3.1f, -4.0f, -2.2f, C * .85f);
            for (int k = 0; k < y.n(7, 2); k++) slab(y, x0 + (x1 - x0) * (k + .5f) / y.n(7, 2) - .15f, x0 + (x1 - x0) * (k + .5f) / y.n(7, 2) + .15f, lift + 1, lift + 12, -3.6f, -2.2f, C * .92f);
            slab(y, x0, x1, 32.2f, 34.2f, -3.6f, -1.4f, B * .9f);
            for (float x : { x0 + 1, x1 - 1 }) bar(m, V(x, lift + 12, -2.5f), V(x, 32.4f, -2.5f), .12f, y.n(5, 3), STEEL);
            slab(y, x0, x1, 0, 1, -6, 6, A * .6f);
        }
        slab(y, -X - 5, X + 5, 14, 15.4f, 1.2f, 9.4f, A * .9f), slab(y, -X - 5, X + 5, 15.4f, 15.5f, 1.7f, 8.9f, V(.20f, .20f, .21f)); // the road over it
        for (int g = 0; g < 2; g++) slab(y, -X - 5, X + 5, 15.4f, 16.4f, g ? 9.0f : 1.2f, g ? 9.3f : 1.5f, A);
        for (int i = 0; i < n * 3; i++) slab(y, -X + (i + .3f) * w / 3, -X + (i + .7f) * w / 3, 15.5f, 15.54f, 5.2f, 5.4f, V(.85f, .85f, .82f));
    } else if (what == WN_WELL) { // stairs down to the water, however low it stands
        const int n = tmax(3, tmin(many, 13));
        const float d = 1.35f, h = 1.5f, bottom = 5.5f * W, X = bottom + n * d, top = n * h + .8f;
        auto side = [&](int s, float x, float yy, float out_) { return s == 0 ? V(x, yy, -out_) : s == 1 ? V(out_, yy, x) : s == 2 ? V(-x, yy, out_) : V(-out_, yy, -x); };
        slab(y, -bottom, bottom, 0, .8f, -bottom, bottom, y.lit ? mix(WAT, B * .5f, .5f) : A * .5f);
        for (int i = 0; i < n; i++) { // from the water up
            const float w = bottom + i * d, y0 = .8f + i * h, y1 = y0 + h, shade = .62f + .38f * (i + 1) / n;
            const int k = tmax(2, (int)(w * 2 / 2.7f)), steps = y.n(4, 1);
            for (int s = 0; s < 4; s++) {
                if (s == 2 && i > n / 2) continue; // the pavilion is there
                const vec3 in = side(s, 0, 0, -1);
                m.quad(side(s, -w, y0, w), side(s, w, y0, w), side(s, w, y1, w), side(s, -w, y1, w), A * (shade * .74f), in);
                m.quad(side(s, -w, y1, w), side(s, w, y1, w), side(s, w + d, y1, w + d), side(s, -w - d, y1, w + d), A * shade, UP);
                for (int j = 0; j < k; j++) { // up from both sides to a landing: seen all together they are diamonds
                    const float cx = (j + .5f) / k * 2 * w - w, half = w / k * .92f, deep = d * .52f;
                    for (int t = 0; t < steps; t++) {
                        const float a = half * (1 - t / (steps + .6f)), yy = y0 + h * (t + 1) / steps, y2 = y0 + h * t / steps;
                        const vec3 col = mix(A, B, .5f * S(i * 4 + s, j)) * (shade * (.92f + .10f * (t & 1)));
                        m.quad(side(s, cx - a, y2, w - deep), side(s, cx + a, y2, w - deep), side(s, cx + a, yy, w - deep), side(s, cx - a, yy, w - deep), col * .84f, in);
                        m.quad(side(s, cx - a, yy, w - deep), side(s, cx + a, yy, w - deep), side(s, cx + a, yy, w), side(s, cx - a, yy, w), col * 1.06f, UP);
                        for (int g = -1; g <= 1; g += 2) m.quad(side(s, cx + g * a, y2, w - deep), side(s, cx + g * a, y2, w), side(s, cx + g * a, yy, w), side(s, cx + g * a, yy, w - deep), col * (g < 0 ? .70f : .96f), side(s, (float)g, 0, 0));
                    }
                }
            }
        }
        for (int s = 0; s < 4; s++) { const vec3 a = side(s, 0, 0, X + 1.7f), l = side(s, X + 3.4f, 0, 0); brick(m, a + UP * (top + .05f), l, UP * .25f, norm(a) * 1.7f, B); brick(m, a * ((X + .25f) / (X + 1.7f)) + UP * (top + .7f), l * (X / (X + 3.4f)), UP * .45f, norm(a) * .22f, A); }
        const int half = n / 2 + 1; // two floors of arches on the far side
        const float y0 = .8f + half * h, w0 = bottom + half * d, tall = (top + 4.5f - y0) / 2;
        slab(y, -w0, w0, y0 - h, y0, w0 - .5f, X, A * .8f);
        for (int f = 0; f < 2; f++) {
            const float b = y0 + f * tall;
            slab(y, -w0, w0, b, b + tall, w0 + 2.6f, w0 + 3, A * .55f), slab(y, -w0 - .4f, w0 + .4f, b + tall - .5f, b + tall, w0 - .9f, w0 + 3, B);
            const int cols = tmax(4, (int)(w0 / 1.5f));
            for (int i = 0; i <= cols; i++) { const float x = lerpf(-w0 + .4f, w0 - .4f, i / (float)cols); turned(m, V(x, b, w0 - .3f), UP, { { 0, .36f, B }, { .3f, .36f, B }, { .35f, .22f, A }, { tall - 1.2f, .20f, A }, { tall - 1.1f, .38f, B }, { tall - .5f, .5f, B } }, y.n(10, 4)); }
        }
        for (int g = -1; g <= 1; g += 2) turned(m, V(g * w0 * .8f, y0 + 2 * tall, w0 + 1), UP, { { 0, 1.5f, A }, { .8f, 1.5f, A }, { 1.0f, 1.7f, B }, { 1.8f, 1.5f, B }, { 2.6f, .9f, B }, { 3.0f, .15f, B }, { 3.6f, 0, B } }, y.n(18, 7));
        shell(X + 3.4f, 0, top - .2f, -X - 3.4f, X + 3.4f, A * .5f);
    } else if (what == WN_DOCK) { // pumped empty, with a ship in it
        const float L = 62, w = 13 * W, H = 12;
        slab(y, -w, w, 0, .6f, -L, L, C * .75f);
        for (int g = -1; g <= 1; g += 2) {
            for (int k = 0; k < 5; k++) slab(y, g * (w + k * 1.1f), g * (w + 7), .4f + k * (H - .4f) / 5, .4f + (k + 1) * (H - .4f) / 5, -L, L, C * (.74f + .06f * k + .04f * (k & 1)));
            guard(y, { V(g * (w + 5), H, -L + 3), V(g * (w + 5), H, -L * .33f), V(g * (w + 5), H, L * .33f), V(g * (w + 5), H, L - 3) }, 1.1f, V(.90f, .70f, .12f));
            for (int k = 0; k < 2; k++) slab(y, g * (w + 5.6f + k), g * (w + 5.7f + k), H, H + .15f, -L, L, STEEL * .6f); // rails for the crane
            for (int k = 0; k < 5; k++) { const float z = -38 + k * 19.0f; bar(m, V(g * 7.6f, 7.2f, z), V(g * (w + 2.2f), 7.0f, z), .28f, y.n(6, 3), V(.46f, .34f, .22f)); } // so that it does not fall over
        }
        slab(y, -w - 7, w + 7, 0, H, L, L + 5, C * .85f);
        slab(y, -w - 5, w + 5, .4f, H + .8f, -L - 3, -L, B), slab(y, -w - 6, w + 6, H + .8f, H + 1.2f, -L - 3.6f, -L + .4f, B * .8f); // the gate that floats
        for (int k = 0; k < y.n(9, 3); k++) slab(y, lerpf(-w - 4, w + 4, (k + .5f) / y.n(9, 3)) - .3f, lerpf(-w - 4, w + 4, (k + .5f) / y.n(9, 3)) + .3f, .4f, H + .6f, -L - 3.5f, -L - 3, B * .85f);
        for (int k = 0; k < y.n(20, 8); k++) slab(y, -.9f, .9f, .5f, 2, -44 + k * 88.0f / y.n(20, 8), -42.6f + k * 88.0f / y.n(20, 8), V(.42f, .32f, .22f));
        auto hull = [&](float u, float t) { // u from one rail under the keel to the other, t from the bow back
            const float a = (u - .5f) * PI, z = lerpf(-50, 50, t), full = powf(clampf(t / .30f, 0, 1), .62f) * (1 - .55f * powf(clampf((t - .86f) / .14f, 0, 1), 2)), up = 2 + 9.5f * powf(clampf((t - .88f) / .12f, 0, 1), 1.6f) * .55f;
            const float sx = sinf(a), k = powf(fabsf(sx), .45f) * (sx < 0 ? -1 : 1), y1 = 14.5f + 3.2f * powf(clampf(1 - t / .25f, 0, 1), 1.5f), lift = powf(1 - cosf(a), 1.6f);
            return V(k * 8.0f * full * (.35f + .65f * smooth(0, .55f, lift + .45f * full)), lerpf(up, y1, lift), z - 4.5f * lift * smooth(.2f, 0, t));
        };
        net(m, y.n(26, 10), y.n(40, 14), false, -UP, hull, [&](float, float, vec3 p, vec3) { return p.y < 8.6f ? V(.52f, .15f, .12f) * (.8f + .3f * noise(p * .5f + V(90, 90, 90), sd)) : p.y < 9.2f ? V(.9f, .9f, .88f) : A; });
        net(m, 2, y.n(40, 14), false, UP, [&](float u, float t) { return mix(hull(0, t), hull(1, t), u) - UP * .7f; }, [&](float, float, vec3, vec3) { return V(.30f, .36f, .33f); });
        for (int k = 0; k < 4; k++) slab(y, -5, 5, 13.8f, 15.6f, -30 + k * 14.0f, -19 + k * 14.0f, mix(A, V(.6f, .6f, .58f), .5f)); // hatches
        for (int k = 0; k < 4; k++) { slab(y, -7 + k * .5f, 7 - k * .5f, 13.8f + k * 2.9f, 16.6f + k * 2.9f, 30, 44 - k * 1.2f, WHITISH), slab(y, -7.4f + k * .5f, 7.4f - k * .5f, 16.5f + k * 2.9f, 16.7f + k * 2.9f, 29.4f, 44.4f - k * 1.2f, WHITISH * .8f); panes(y, V(-6.4f + k * .5f, 14.8f + k * 2.9f, 30), EX * (12.8f - k), UP * (k == 3 ? 1.5f : 1.0f), -EZ, 9, 1, V(.15f, .22f, .28f), .5f); }
        turned(m, V(0, 25, 39.5f), UP, { { 0, 1.8f, B }, { 4, 1.6f, B }, { 4, 1.7f, INKY }, { 5, 1.6f, INKY }, { 5, 0, INKY } }, y.n(16, 7));
        for (int k = 0; k < 4; k++) { const vec3 d = V(cosf(k * PI / 2 + .4f), sinf(k * PI / 2 + .4f), 0); foil(m, fine, V(0, 4.4f, 47.5f) + d * .3f, V(0, 4.4f, 47.5f) + d * 2.6f, norm(cross(d, EZ) + EZ * .6f), EZ, 1.2f, 1.7f, .12f, V(.72f, .55f, .24f), V(.72f, .55f, .24f)); }
        slab(y, -.25f, .25f, 2.2f, 9, 48.6f, 51.4f, V(.50f, .16f, .13f));
        const vec3 cr = V(w + 6.2f, H, -14); // the crane on its rails
        for (int g = 0; g < 4; g++) bar(m, cr + V(g & 1 ? 2.4f : -2.4f, 0, g & 2 ? 3.0f : -3.0f), cr + V(g & 1 ? 1.2f : -1.2f, 17, g & 2 ? 1.2f : -1.2f), .34f, y.n(6, 4), B);
        brick(m, cr + UP * 18.5f, EX * 2.2f, UP * 1.7f, EZ * 2.6f, B), panes(y, cr + V(-2.2f, 17.6f, 2.2f), EZ * -4.4f, UP * 1.8f, -EX, 3, 1, V(.2f, .3f, .35f), .5f);
        truss(y, cr + V(0, 19, 0), cr + V(-24, 34, 0), 1.6f, 1.6f, 12, .11f, B), bar(m, cr + V(-24, 34, 0), cr + V(-24, 9, 0), .07f, 3, INKY), bar(m, cr + V(2, 26, 0), cr + V(-24, 34, 0), .07f, 3, INKY), bar(m, cr + V(1, 20, 0), cr + V(2, 26, 0), .25f, 4, B);
        shell(w + 7, 0, H, -L, L + 5, C * .5f);
    } else if (what == WN_SKYWAY) { // one need not go down to get across
        const int n = tmax(2, tmin(many, 5));
        for (int i = 0; i < n; i++) {
            const float x = (i - (n - 1) * .5f) * 44, w = 9 * W, d = 9 + 2 * S(i, 1), H = 72 + 34 * S(i, 2), z = (S(i, 3) - .5f) * 6;
            const vec3 col = i % 2 ? A : B;
            slab(y, x - w, x + w, 0, H, z - d, z + d, col * .55f), slab(y, x - w - .8f, x + w + .8f, 0, 6, z - d - .8f, z + d + .8f, col);
            const int floors = (int)(H / 3.8f);
            for (int g = -1; g <= 1; g += 2) {
                panes(y, V(x - w, 6.4f, z + g * d), EX * (2 * w), UP * (H - 7), EZ * (float)g, 9, floors, V(.22f, .36f, .44f), .30f), panes(y, V(x + g * w, 6.4f, z - d), EZ * (2 * d), UP * (H - 7), EX * (float)g, 9, floors, V(.20f, .33f, .41f), .30f);
                for (int k = 0; k < y.n(4, 0); k++) slab(y, x - w + 2 * w * k / 3 - .22f, x - w + 2 * w * k / 3 + .22f, 0, H, z + g * (d + .10f) - .25f, z + g * (d + .10f) + .25f, col), slab(y, x + g * (w + .10f) - .25f, x + g * (w + .10f) + .25f, 0, H, z - d + 2 * d * k / 3 - .22f, z - d + 2 * d * k / 3 + .22f, col);
            }
            slab(y, x - w - .5f, x + w + .5f, H, H + 1.4f, z - d - .5f, z + d + .5f, col), slab(y, x - w + .4f, x + w - .4f, H + 1.3f, H + 1.7f, z - d + .4f, z + d - .4f, V(.30f, .42f, .20f)); // a garden on the roof
            for (int k = 0; k < y.n(16, 4); k++) orb(m, V(x + r(-.8f, .8f) * w, H + 2.4f, z + r(-.8f, .8f) * d), r(.8f, 1.9f), y.n(7, 4), y.n(5, 3), [&](vec3 e) { return V(.22f, .40f, .16f) * (.8f + .3f * e.y); });
            glim(y, V(x, H + 4.5f, z), .4f, V(1, .22f, .14f)), bar(m, V(x, H, z), V(x, H + 4.4f, z), .12f, 4, STEEL);
            if (i + 1 == n) continue;
            for (int k = 0; k < 3; k++) { // bridges to the next one
                const float h = 20 + k * 21 + 5 * S(i, k + 10), z1 = (S(i, k + 20) - .5f) * 7, x0 = x + w, x1 = x + 44 - w;
                slab(y, x0, x1, h, h + .5f, z1 - 2.2f, z1 + 2.2f, C), slab(y, x0, x1, h + 3.6f, h + 4.0f, z1 - 2.4f, z1 + 2.4f, C);
                for (int g = -1; g <= 1; g += 2) {
                    panes(y, V(x0, h + .5f, z1 + g * 2.1f), EX * (x1 - x0), UP * 3.1f, EZ * (float)g, 9, 1, V(.30f, .50f, .58f), .8f);
                    for (int j = 0; j < y.n(6, 2); j++) { const float a = lerpf(x0, x1, j / (float)y.n(6, 2)), b = lerpf(x0, x1, (j + 1) / (float)y.n(6, 2)); bar(m, V(a, j & 1 ? h + 3.8f : h + .2f, z1 + g * 2.35f), V(b, j & 1 ? h + .2f : h + 3.8f, z1 + g * 2.35f), .16f, y.n(5, 3), C * 1.1f); }
                    bar(m, V(x0, h - 6.5f, z1 + g * 1.4f), V(lerpf(x0, x1, .4f), h, z1 + g * 1.8f), .22f, y.n(5, 3), C), bar(m, V(x1, h - 6.5f, z1 + g * 1.4f), V(lerpf(x0, x1, .6f), h, z1 + g * 1.8f), .22f, y.n(5, 3), C);
                }
            }
        }
    } else if (what == WN_BUNKER) { // two meters of concrete and a slit
        const float w = 6 * W, H = 3.2f, d = 5;
        auto wedge = [&](float x0, float x1, float y0, float y1, float z0, float z1, float in, vec3 col) { // leaning walls
            const vec3 a[4] = { V(x0, y0, z0), V(x1, y0, z0), V(x1, y0, z1), V(x0, y0, z1) }, b[4] = { V(x0 + in, y1, z0 + in), V(x1 - in, y1, z0 + in), V(x1 - in, y1, z1 - in), V(x0 + in, y1, z1 - in) }, o[4] = { -EZ, EX, EZ, -EX };
            for (int k = 0; k < 4; k++) m.quad(a[k], a[(k + 1) % 4], b[(k + 1) % 4], b[k], col * (.92f + .05f * k), o[k]);
            m.quad(b[0], b[1], b[2], b[3], col * 1.08f, UP);
        };
        wedge(-w, w, 0, 1.75f, -d, d, .25f, A);
        slab(y, -w + 1.1f, w - 1.1f, 1.6f, 2.6f, -d + 1.5f, d - .4f, DARK); // it is dark in there
        for (int g = -1; g <= 1; g += 2) slab(y, g * (w - .3f), g * (w - 1.6f), 1.7f, 2.5f, -d + .3f, d - .3f, A * .95f);
        slab(y, -w + .3f, w - .3f, 1.7f, 2.5f, d - 1.5f, d - .3f, A * .92f), slab(y, -.35f, .35f, 1.7f, 2.5f, -d + .4f, -d + 1.8f, A * .9f);
        wedge(-w - .4f, w + .4f, 2.45f, H + .5f, -d - .5f, d + .3f, .9f, A * 1.02f);
        for (int g = -1; g <= 1; g += 2) hose(m, { V(g * w * .45f, 2.05f, -d + 2), V(g * w * .45f, 2.12f, -d - 1.2f) }, { .13f, .10f }, y.n(9, 4), INKY * 1.4f);
        turned(m, V(w * .35f, H + .4f, 1), UP, { { 0, 1.35f, C }, { .5f, 1.3f, C }, { 1.0f, .95f, C * 1.05f }, { 1.25f, .4f, C * 1.1f }, { 1.3f, 0, C * 1.1f } }, y.n(20, 8)); // a steel cap to look out of
        for (int k = 0; k < 5; k++) brick(m, V(w * .35f, H + 1.02f, 1) + firstHit(k * 1.25f) * 1.18f, V(cosf(k * 1.25f), 0, sinf(k * 1.25f)) * .24f, UP * .08f, firstHit(k * 1.25f) * .08f, DARK);
        for (int k = 0; k < 2; k++) hose(m, { V(-w * .5f + k, H + .3f, 1.5f), V(-w * .5f + k, H + 1.3f, 1.5f), V(-w * .5f + k, H + 1.4f, 1.1f) }, { .14f }, y.n(8, 4), C * .8f);
        slab(y, -w - 3, -w + .4f, 0, 2.3f, .6f, 1.2f, A * .9f), slab(y, -w - 3, -w + .4f, 0, 2.3f, 3.4f, 4, A * .9f), slab(y, -w - .1f, -w + .3f, .1f, 1.7f, 1.6f, 3.0f, C * .6f); // the way in
        for (int i = 0; i < 51; i++) { // sandbags, each on two others
            const float a = -1.35f + 2.7f * (i % 17 + (i / 17 & 1) * .5f) / 16.5f, s = 2.7f * .5f / 16.5f;
            const vec3 p0 = V(sinf(a - s) * (w + 2.6f), 0, -cosf(a - s) * (d + 2.4f)), p1 = V(sinf(a + s) * (w + 2.6f), 0, -cosf(a + s) * (d + 2.4f)), l = p1 - p0;
            const vec3 across = norm(V(-l.z, 0, l.x)), c = (p0 + p1) * .5f + UP * (.18f + .33f * (i / 17)) + across * r(-.04f, .04f), col = mix(B, V(.62f, .55f, .40f), .6f) * r(.82f, 1.08f);
            if (fine) pillow(m, c, l * .54f, UP * .20f, across * .34f, .55f, 8, 4, col);
            else if (i < 17) brick(m, c + UP * .33f, l * .52f, UP * .5f, across * .3f, col);
        }
    } else if (what == WN_TEMPLE) { // cut out of the cliff from the top down. The rock it is in goes round it
        const int cols = tmax(2, tmin(many, 8)) & ~1;
        const float w = 11 * W, D = 5, H1 = 15, H = cols > 3 ? 32.0f : 17.5f;
        auto rockWall = [&](float x0, float x1, float y0, float y1, float z0, float z1) {
            net(m, y.n(tmax(2, (int)((x1 - x0) / 1.5f)), 3), y.n(tmax(3, (int)((y1 - y0) / 1.2f)), 4), false, -EZ, [&](float u, float t) { const vec3 p = V(lerpf(x0, x1, u), lerpf(y0, y1, t), z0); const float e = tmin(tmin(u, 1 - u), t > .5f ? 1 - t : .5f) * 8; return p - EZ * (rough * 1.6f * (.5f + bumpy(p, .22f, sd)) * clampf(e, 0, 1)); }, [&](float, float, vec3 p, vec3) { return mix(A, B, smooth(.3f, .7f, noise(V(p.x * .05f + 9, (p.y + 1.6f * bumpy(p, .12f, sd)) * .8f, 1), sd))) * .95f; });
            slab(y, x0, x1, y0, y1, z0 + .05f, z1, A * .8f);
        };
        for (int g = -1; g <= 1; g += 2) rockWall(g < 0 ? -w - 7 : w, g < 0 ? -w : w + 7, 0, H + 6, -D, 1);
        rockWall(-w, w, H, H + 6, -D, 1);
        const float z = 0; // the wall at the back
        slab(y, -w, w, 0, H, z, z + 1, A * .84f), slab(y, -w, w, -.6f, .3f, -D - 1.5f, z, B * .9f), slab(y, -w + 1, w - 1, .3f, .7f, -D + .4f, z, B);
        auto col_ = [&](float x, float y0, float h, float R, float zz) { turned(m, V(x, y0, zz), UP, { { 0, R * 1.5f, B }, { R * .5f, R * 1.45f, B }, { R * .7f, R, A * 1.05f }, { h - R * 2.2f, R * .84f, A * 1.08f }, { h - R * 2, R * 1.1f, B }, { h - R * .5f, R * 1.6f, B }, { h, R * 1.6f, B } }, y.n(16, 6)); };
        auto gable = [&](float x, float half, float y0, float h, float z0, float z1) { m.tri(V(x - half, y0, z0), V(x + half, y0, z0), V(x, y0 + h, z0), A, -EZ); for (int g = -1; g <= 1; g += 2) { const vec3 a = V(x + g * (half + .4f), y0, 0), b = V(x, y0 + h + .3f, 0); m.quad(a + EZ * (z0 - .5f), b + EZ * (z0 - .5f), b + EZ * z1, a + EZ * z1, B, V(g * h, half, 0)); m.quad(a + EZ * (z0 - .5f), b + EZ * (z0 - .5f), b + EZ * (z0 - .5f) - UP * .6f, a + EZ * (z0 - .5f) - UP * .45f, B * 1.05f, -EZ); } };
        auto door = [&](float x, float y0, float hw, float h, float zz) { slab(y, x - hw - .5f, x + hw + .5f, y0, y0 + h + .6f, zz - .35f, zz, B), slab(y, x - hw - .8f, x + hw + .8f, y0 + h + .6f, y0 + h + 1.0f, zz - .6f, zz, B * 1.05f); m.glow = y.lit; slab(y, x - hw, x + hw, y0, y0 + h, zz - .4f, zz, y.lit ? V(.60f, .34f, .12f) : DARK); m.glow = false; };
        if (cols < 4) { // a tomb: a door and stairs that lead to heaven
            door(0, .7f, 1.5f, 5, z);
            for (int g = -1; g <= 1; g += 2) slab(y, g * (w - 2.4f), g * (w - .6f), .7f, 12, z - .7f, z, A * 1.05f), slab(y, g * (w - 2.6f), g * (w - .4f), 11.2f, 12, z - 1, z, B);
            slab(y, -w + .3f, w - .3f, 12, 13, z - 1.3f, z, B);
            for (int g = -1; g <= 1; g += 2) for (int k = 0; k < 5; k++) slab(y, g * (w - .4f - k * w * .17f), g * (w - .4f - (k + 1) * w * .17f), 13, 13.3f + (4 - k) * .85f, z - .9f, z, A * (1.04f - .02f * k));
        } else {
            for (int i = 0; i < cols; i++) { const float x = lerpf(-w + 1.8f, w - 1.8f, i / (cols - 1.0f)); col_(x, .7f, H1 - 3.7f, .85f, i == 0 || i == cols - 1 || cols < 5 ? z - 1.2f : z - 3); }
            slab(y, -w + .4f, w - .4f, H1 - 3, H1 - 1.5f, z - 4, z, A * 1.02f), slab(y, -w + .1f, w - .1f, H1 - 1.5f, H1 - .9f, z - 4.5f, z, B);
            gable(0, w * .62f, H1 - .9f, 2.6f, z - 4, z);
            door(0, .7f, 1.7f, 7.5f, z);
            for (int g = -1; g <= 1; g += 2) door(g * w * .60f, 3, .8f, 3.6f, z);
            const float b = H1 + 1.2f, h = H - b - 3; // upstairs a round one in the middle, and half a house on each side
            slab(y, -w + .4f, w - .4f, H1 - 1, b, z - 2.6f, z, A);
            turned(m, V(0, b, z - 1.6f), UP, { { 0, 2.0f, A * .9f }, { h - 1.2f, 2.0f, A * .9f }, { h - 1.2f, 3.1f, B }, { h - .4f, 3.2f, B }, { h - .3f, 3.4f, A }, { h + 2.4f, .6f, A }, { h + 2.5f, .8f, B }, { h + 3.4f, .5f, B }, { h + 3.6f, 0, B } }, y.n(26, 10));
            for (int k = 0; k < 5; k++) { const vec3 p = firstHit(-1.3f + k * .65f) * 2.6f; col_(p.x, b, h - 1.2f, .36f, z - 1.6f + p.z); }
            for (int g = -1; g <= 1; g += 2) {
                for (int k = 0; k < 2; k++) col_(g * (w * .50f + k * (w * .5f - 1.8f)), b, h - 1.2f, .55f, z - 1.6f);
                slab(y, g * (w * .43f), g * (w - .6f), b + h - 1.2f, b + h - .2f, z - 2.6f, z, B), slab(y, g * w * .57f, g * w * .83f, b, b + h * .7f, z - .5f, z, DARK * 3);
                m.tri(V(g * w * .43f, b + h - .2f, z - 2.6f), V(g * (w - .6f), b + h - .2f, z - 2.6f), V(g * w * .43f, b + h + 2.4f, z - 2.6f), A, -EZ);
                m.quad(V(g * w * .43f, b + h + 2.4f, z - 2.8f), V(g * (w - .4f), b + h - .2f, z - 2.8f), V(g * (w - .4f), b + h - .2f, z), V(g * w * .43f, b + h + 2.4f, z), B, V(g * 2.0f, 5, 0));
                m.quad(V(g * w * .43f, b + h - .2f, z - 2.6f), V(g * w * .43f, b + h + 2.4f, z - 2.6f), V(g * w * .43f, b + h + 2.4f, z), V(g * w * .43f, b + h - .2f, z), A * .8f, EX * (float)-g);
            }
        }
        for (int i = 0; i < y.n(4, 2); i++) slab(y, -w * .45f, w * .45f, -.6f, .1f - i * .2f, -D - 2 - i * .5f, -D - 1.4f, B * .85f);
    } else if (what == WN_MAZE) { // one way in, one way to the middle, everything else is a dead end
        const int n = tmax(5, tmin(24, many)) | 1;
        std::vector<u8> open_((size_t)n * n, 0); // 1: to the right, 2: to the front, 4: been there
        std::vector<int> way = { n / 2 * n + n / 2 };
        open_[way[0]] = 4;
        while (!way.empty()) {
            const int at = way.back(), x = at % n, z = at / n;
            int can_[4], k = 0;
            for (int d = 0; d < 4; d++) { const int nx = x + (d == 0) - (d == 1), nz = z + (d == 2) - (d == 3); if (nx >= 0 && nz >= 0 && nx < n && nz < n && !(open_[nz * n + nx] & 4)) can_[k++] = d; }
            if (!k) { way.pop_back(); continue; }
            const int d = can_[tmin(k - 1, (int)(r() * k))], to = at + (d == 0 ? 1 : d == 1 ? -1 : d == 2 ? n : -n);
            open_[d < 2 ? tmin(at, to) : tmin(at, to)] |= d < 2 ? 1 : 2;
            open_[to] |= 4, way.push_back(to);
        }
        const float c = 3 * W, X = n * c * .5f, H = 2.3f, th = .45f;
        auto wall = [&](float x0, float z0, float x1, float z1) {
            const bool along = fabsf(x1 - x0) > fabsf(z1 - z0);
            const float L = along ? x1 - x0 : z1 - z0;
            const int parts = y.n(tmax(1, (int)(L / c + .5f)), 1);
            for (int i = 0; i < parts; i++) {
                const float a = (i + .5f) / parts, h = H * (1 + .05f * rough * r(-1, 1)), t = th * (1 + .12f * rough * r(-1, 1));
                const vec3 o = V(lerpf(x0, x1, a), h * .5f, lerpf(z0, z1, a)), l = (along ? EX : EZ) * (L * .5f / parts + (parts == 1 || i == 0 || i == parts - 1 ? th * .98f : 0)), s = (along ? EZ : EX) * t;
                const vec3 col = mix(A, B, r()) * r(.92f, 1.05f);
                brick(m, o, l, UP * (h * .5f), s, col), brick(m, o + UP * (h * .5f), l * .99f, UP * .03f, s * .96f, col * 1.16f);
            }
        };
        slab(y, -X - 1.5f, X + 1.5f, -.2f, .02f, -X - 1.5f, X + 1.5f, C);
        auto shut = [&](int x, int z, bool front) { // is there a wall to the right of this one, or behind it?
            if (front) return z < 0 ? x != n / 2 : z >= n - 1 ? true : !(open_[z * n + x] & 2) && !(abs(x - n / 2) <= 1 && (z == n / 2 - 1 || z == n / 2));
            return x < 0 || x >= n - 1 ? true : !(open_[z * n + x] & 1) && !(abs(z - n / 2) <= 1 && (x == n / 2 - 1 || x == n / 2));
        };
        for (int f = 0; f < 2; f++)
            for (int line = -1; line < n; line++)
                for (int i = 0; i < n;) {
                    if (!(f ? shut(i, line, true) : shut(line, i, false))) { i++; continue; }
                    int e = i;
                    while (e < n && (f ? shut(e, line, true) : shut(line, e, false))) e++;
                    const float at = -X + (line + 1) * c, a = -X + i * c, b = -X + e * c;
                    if (f) wall(a, at, b, at);
                    else wall(at, a, at, b);
                    i = e;
                }
        turned(m, V(0, 0, 0), UP, { { 0, 2.2f, STEEL * 1.2f }, { .7f, 2.2f, STEEL * 1.3f }, { .7f, 1.95f, STEEL * 1.3f }, { .5f, 1.95f, WAT }, { .5f, .35f, WAT * 1.4f }, { 1.9f, .25f, STEEL * 1.3f }, { 2.0f, 1.1f, STEEL * 1.35f }, { 2.2f, 1.1f, STEEL * 1.3f }, { 2.15f, .2f, WAT * 1.5f }, { 3.0f, .12f, STEEL * 1.3f }, { 3.3f, 0, STEEL * 1.3f } }, y.n(28, 10)); // a fountain for whoever got here
        for (int g = -1; g <= 1; g += 2) orb(m, V(g * c * .5f, H + .45f, -X), .55f, y.n(14, 6), y.n(9, 4), [&](vec3 d) { return B * (.85f + .25f * d.y); });
    } else if (what == WN_BLOCKS) { // cut out of the mountain and not yet fetched
        const int n = tmin(many, 24), per = tmax(1, (int)ceilf(sqrtf(n / 1.6f)));
        std::vector<float> top(per * per, 0);
        for (int i = 0; i < n; i++) {
            const int k = i % (per * per);
            const float hx = r(1.15f, 1.6f) * W, hy = r(.6f, .95f), hz = r(.8f, 1.1f), yaw = r(-.12f, .12f) * (1 + 2 * rough);
            const vec3 c = V((k % per - (per - 1) * .5f) * 3.7f * W, top[k] + hy, (k / per - (per - 1) * .5f) * 2.7f), x = V(cosf(yaw), 0, sinf(yaw)), z = V(-x.z, 0, x.x), col = mix(A, B, r()) * r(.92f, 1.05f);
            top[k] += hy * 2 + .12f;
            brick(m, c, x * hx, UP * hy, z * hz, col);
            for (int g = -1; g <= 1; g += 2) {
                for (int d = 0; d < y.n(9, 0); d++) { const vec3 p = c + x * (hx * (-.9f + d * .225f)) + z * (g * hz); brick(m, p - UP * (hy * .05f), x * .025f, UP * (hy * .93f), z * .012f, col * .66f); } // where the drill went down
                if (fine || !i) bar(m, c + x * (g * hx * .6f) - UP * (hy + .06f) - z * hz, c + x * (g * hx * .6f) - UP * (hy + .06f) + z * hz, .06f, 4, C); // on beams, to get a rope under
            }
        }
        for (int i = 0; i < y.n(20, 5); i++) chip(m, V(r(-.6f, .6f) * per * 3.7f, .02f, r(-.6f, .6f) * per * 2.7f), r(.1f, .35f), r, mix(A, B, r()) * .95f);
    } else { // a boat as wide as the locks are
        const float w = 1.05f * W, L = 8.5f;
        auto side = [&](float u, float t, float in) { const float z = lerpf(-L, L, t), k = powf(clampf(t / .16f, 0, 1), .6f) * powf(clampf((1 - t) / .07f, 0, 1), .5f), s = u * 2 - 1; return V((s < 0 ? -1 : 1) * powf(fabsf(s), .35f) * (w - in) * k, lerpf(.05f, 1.15f + .35f * powf(clampf(1 - t / .16f, 0, 1), 1.5f), powf(fabsf(s), 2.5f)), z); };
        net(m, y.n(18, 8), y.n(30, 11), false, -UP, [&](float u, float t) { return side(u, t, 0); }, [&](float, float, vec3 p, vec3) { return p.y < .5f ? INKY : p.y > 1.02f ? C : A * .8f; });
        net(m, 2, y.n(30, 11), false, UP, [&](float u, float t) { return mix(side(0, t, .06f), side(1, t, .06f), u) - UP * .12f; }, [&](float, float, vec3, vec3) { return V(.42f, .30f, .20f); });
        slab(y, -w * .84f, w * .84f, 1, 2.35f, -5, 6, A), slab(y, -w * .90f, w * .90f, 2.35f, 2.45f, -5.3f, 6.3f, C);
        for (int g = -1; g <= 1; g += 2) {
            slab(y, g * w * .845f, g * w * .835f, 1.15f, 2.2f, -4.6f, -.4f, B), slab(y, g * w * .845f, g * w * .835f, 1.15f, 2.2f, .2f, 5.6f, B);
            for (int k = 0; k < 6; k++) turned(m, V(g * w * .84f, 1.72f, -4 + k * 1.75f), EX * (float)g, { { 0, .28f, V(.80f, .66f, .28f) }, { .05f, .28f, V(.80f, .66f, .28f) }, { .05f, .21f, V(.14f, .20f, .25f) }, { .04f, 0, V(.14f, .20f, .25f) } }, y.n(14, 6));
        }
        for (int k = 0; k < 4; k++) { const vec3 p = V((k & 1 ? .4f : -.4f) * w, 2.45f, -3.5f + k * 2.1f); slab(y, p.x - .28f, p.x + .28f, p.y, p.y + .25f, p.z - .3f, p.z + .3f, V(.50f, .34f, .20f)); for (int j = 0; j < y.n(6, 2); j++) orb(m, p + V(r(-.22f, .22f), .34f, r(-.24f, .24f)), r(.09f, .15f), 6, 4, [&](vec3 d) { return (j & 1 ? V(.85f, .24f, .22f) : V(.26f, .48f, .18f)) * (.85f + .2f * d.y); }); }
        hose(m, { V(w * .3f, 2.45f, 4), V(w * .3f, 3.15f, 4) }, { .10f }, y.n(9, 4), INKY), bar(m, V(0, 1.3f, 7.9f), V(0, 1.9f, 6.9f), .05f, 5, C);
    }
    if (!built) return putDown(m, out, v[WO_SIZE], sd);
    wear(m, rough * .8f, sd, mix(A, V(.40f, .36f, .28f), .6f));
    landed(m, out, v[WO_SIZE], sd);
}
