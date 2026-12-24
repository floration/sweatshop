// growcave.h - what makes a cave a place instead of a tunnel: ledges, buttresses, rubble, flowstone, what grows out of the walls, what
// lies about on the floor. Included by growdeep.h, inside its namespace, last. What belongs on a wall has the wall behind it, at z = 0,
// and comes out toward -z like everything looks; what grows straight out of rock is built standing on y = 0.
#pragma once

enum { K_NOOK = 46 }; // its place among the kinds
static const char* const NOOKS[] = { "ledge", "buttress", "rubble", "gravel", "fallen slabs", "hanging rock", "flowstone fall", "broken dripstone", "cave pearls", "cave popcorn", "twisted straws", "stone flowers", "shelf fungi", "little mushrooms",
                                     "roots on the wall", "lava columns", "lava crust", "wall torch", "shoring", "barrels", "sacks", "pipes on the wall", "heap of skulls", "clay mound", "wall niche", "egg sacs", "chains", "handprints" };
enum { NK_LEDGE, NK_RIB, NK_RUBBLE, NK_GRAVEL, NK_SLABS, NK_PENDANT, NK_FALL, NK_BROKEN, NK_PEARLS, NK_POPCORN, NK_TWIST, NK_FLOWERS, NK_SHELF, NK_SHROOMS, NK_ROOTS, NK_COLUMNS, NK_CRUST, NK_TORCH, NK_SHORING, NK_BARRELS, NK_SACKS, NK_PIPES, NK_SKULLS,
       NK_MOUND, NK_NICHE, NK_EGGS, NK_CHAINS, NK_HANDS, NK_N };
enum { NO_WHAT, NO_SIZE, NO_MANY, NO_ROUGH, NO_THICK, NO_GLOW };
static const Knob NOOK[] = {
    { "what", 0, NK_N - 1, 1, 0, NOOKS },
    { "size, m", .1f, 30, .05f, 0, 0 },
    { "how many", 1, 40, 1, 0, 0 },
    { "rough", 0, 1, .01f, "looks", 0 },
    { "thick", .3f, 3, .01f, 0, 0 },
    { "glows", 0, 1, 1, 0, NOYES },
};

struct Broken { // a rock with flat faces: a ball that planes have been cut from
    vec3 d[12];
    float at[12];
    int n;
    Broken(Rng& r, int n_, float least = .62f) : n(n_) {
        for (int i = 0; i < n; i++) d[i] = r.dir(), at[i] = r(least, .98f);
    }
    float reach(vec3 q) const {
        float k = 1.1f;
        for (int i = 0; i < n; i++) {
            const float c = dot(q, d[i]);
            if (c > .05f) k = tmin(k, at[i] / c);
        }
        return k;
    }
};
template <class CF> static void rockAt(Mold& m, vec3 c, vec3 R, float yaw, Rng& r, int n, int rows, float rough, const CF& col, float rear = 1e9f) {
    const Broken b(r, 12, .50f);
    const u32 sd = (u32)(r() * 1e6f);
    const float ca = cosf(yaw), sa = sinf(yaw);
    net(
        m, n, rows, true, BODY,
        [&](float u, float t) {
            const float a = 2 * PI * u, h = PI * (t - .5f);
            const vec3 q = V(cosf(h) * cosf(a), sinf(h), cosf(h) * sinf(a));
            const float k = b.reach(q) * (1 + rough * .30f * bumpy(q, 2.6f, sd));
            const vec3 p = V(q.x * k * R.x, q.y * k * R.y, q.z * k * R.z);
            vec3 o = c + V(p.x * ca + p.z * sa, p.y, p.z * ca - p.x * sa);
            o.z = tmin(o.z, rear + .02f * q.z);
            return o;
        },
        [&](float, float, vec3 p, vec3 nn) { return col(p, nn); });
}
template <class CF> static void againstWall(Mold& m, vec3 c, vec3 R, float yaw, Rng& r, int n, int rows, float rough, const CF& col) { rockAt(m, c, R, yaw, r, n, rows, rough, col, .03f); } // cut off flat where the wall begins
static void chip(Mold& m, vec3 c, float R, Rng& r, vec3 col) { // eight faces are enough for something so small
    const float a = r(0, 6.28f);
    vec3 e[6];
    for (int i = 0; i < 4; i++) e[i] = c + round_(a + i * PI / 2 + r(-.3f, .3f)) * (R * r(.7f, 1.2f)) + UP * (R * r(-.15f, .15f));
    e[4] = c + V(r(-.3f, .3f), r(.45f, .8f), r(-.3f, .3f)) * R;
    e[5] = c - UP * (R * .5f);
    for (int i = 0; i < 4; i++)
        for (int k = 4; k < 6; k++) {
            const vec3 p = e[i], q = e[(i + 1) % 4];
            m.tri(p, q, e[k], col * (k == 4 ? r(.88f, 1.10f) : .7f), (p + q + e[k]) * (1 / 3.0f) - c);
        }
}

static void nook(const Made& q, Mold& out, bool fine) {
    const float* v = q.v;
    const int what = (int)v[NO_WHAT], many = (int)v[NO_MANY];
    const vec3 A = q.c[0], B = q.c[1], C = q.c[2];
    const float rough = v[NO_ROUGH], T = v[NO_THICK];
    const bool lit = v[NO_GLOW] > .5f;
    const u32 sd = q.seed;
    Mold m;
    m.keep = out.keep;
    Rng r(sd, 97);
    auto stoneCol = [&](vec3 p, vec3 n) { return mix(A, B, patch(p, 3, sd + 3)) * (.80f + .20f * clampf(n.y + .3f, 0, 1)); };
    auto wood = [&](int i) { return A * (.80f + .34f * spot(i, 1, 1, sd)); };
    if (what == NK_LEDGE) { // shelves of rock one over the other, wider than they are high
        const int k = tmax(1, tmin(many, 6));
        vec3 top = V(0, 0, 0), wide = top; // of the highest one
        for (int i = 0; i < k; i++) {
            const float w = .5f * r(.6f, 1), d = .22f * T * r(.6f, 1.1f), h = .075f * T * r(.7f, 1.2f), x = r(-.5f, .5f) * (1 - w), y = .10f * T + i * .15f * T + r(-.02f, .02f);
            const int blocks = 5;
            top = V(x, y + h * .62f, -d * .3f), wide = V(w * .55f, 0, d * .22f);
            for (int j = 0; j < blocks; j++) { // broken blocks of one layer, the longest in the middle
                const float s = (j + .5f) / blocks * 2 - 1, end = sqrtf(1 - .8f * s * s), R0 = r(.8f, 1.25f), R1 = r(.75f, 1.2f), R2 = r(.7f, 1.2f), dy = r(-.25f, .25f) * h, yaw = r(-.35f, .35f);
                if (!fine && (j & 1)) continue;
                againstWall(m, V(x + s * w * .86f, y + dy, 0), V(w * .34f * R0 * (fine ? 1 : 1.6f), h * R1, d * end * R2), yaw, r, fine ? 16 : 7, fine ? 10 : 5, rough, stoneCol);
            }
        }
        for (int i = 0; i < (fine ? 9 : 2); i++) rockAt(m, top + V(wide.x * r(-1, 1), 0, wide.z * r(-1, 1)), V(.03f, .024f, .03f) * r(.7f, 1.6f), r(0, 6), r, fine ? 8 : 4, fine ? 5 : 3, rough, stoneCol);
    } else if (what == NK_RIB) { // stands out of the wall from the floor up, gets lost further up
        const int k = tmax(1, tmin(many, 5));
        for (int i = 0; i < k; i++) {
            const float x0 = (i - (k - 1) * .5f) * .22f + r(-.03f, .03f), H = i ? r(.55f, .95f) : 1, w = .15f * T * r(.75f, 1.2f), d = .20f * T * r(.7f, 1.1f), wob = r(0, 9);
            const int blocks = k > 2 ? 6 : 9;
            for (int j = 0; j < blocks; j++) { // broken blocks one on the other, getting smaller
                const float t = (j + .35f) / blocks, thin = (1 - .72f * powf(t, 1.4f)) * (1 + .45f * expf(-t * 7)), wander = .09f * bumpy(V(wob, t * 3, 0), 1, sd + 4);
                const float R0 = r(.80f, 1.2f), R1 = r(1.0f, 1.5f), R2 = r(.75f, 1.2f), dx = r(-.25f, .25f) * w * thin, yaw = r(-.5f, .5f);
                if (!fine && (j & 1) && j < blocks - 1) continue;
                againstWall(m, V(x0 + wander + dx, H * t, 0), V(w * thin * R0, H / blocks * R1 * (fine ? 1 : 1.5f), d * thin * R2), yaw, r, fine ? 16 : 7, fine ? 11 : 5, rough, stoneCol);
            }
        }
    } else if (what == NK_RUBBLE || what == NK_GRAVEL) {
        const bool small_ = what == NK_GRAVEL;
        const int n = small_ ? many * 6 : many, stones = fine ? n : tmin(n, small_ ? 46 : 16);
        for (int i = 0; i < stones; i++) {
            const float e = sqrtf((i + .3f) / stones), a = i * GOLD + sd, s = (small_ ? .020f : .115f) * T * (i % 5 == 0 ? r(1.1f, 1.7f) : r(.45f, 1.05f)) * (small_ ? 1 : 1.15f - .5f * e);
            const vec3 p = V(cosf(a) * e * .5f, small_ ? s * .25f : s * .45f + (1 - e) * .16f * T * r(.3f, 1), sinf(a) * e * .5f);
            const vec3 c = mix(A, B, r()) * r(.82f, 1.1f);
            if (small_ || s < .055f) chip(m, p, s, r, c);
            else rockAt(m, p, V(r(.8f, 1.25f), r(.6f, .95f), r(.8f, 1.2f)) * s, r(0, 6), r, fine ? 14 : 6, fine ? 9 : 4, rough, [&](vec3, vec3 nn) { return c * (.80f + .22f * clampf(nn.y + .3f, 0, 1)); });
        }
        if (!small_) // and the crumbs around them
            for (int i = 0; i < (fine ? many * 5 : 6); i++) {
                const float a = r(0, 6.28f), e = r(.25f, .62f);
                chip(m, V(cosf(a) * e, .004f, sinf(a) * e), r(.010f, .030f) * T, r, mix(A, B, r()) * r(.8f, 1.1f));
            }
    } else if (what == NK_SLABS || what == NK_CRUST) { // plates that came down, leaning on each other
        const bool crust = what == NK_CRUST;
        for (int i = 0; i < tmin(many, 16); i++) {
            const float a = i * GOLD + sd, e = sqrtf((i + .2f) / tmin(many, 16)) * .38f, s = r(.16f, .30f) * (i ? 1 : 1.25f), th = s * (crust ? .13f : .22f) * T, lean = r(.05f, crust ? .8f : .45f), dirn = r(0, 6.28f);
            const vec3 n = norm(UP + round_(dirn) * lean), x = norm(cross(n, round_(dirn + 1.3f))), y = cross(n, x), c = V(cosf(a) * e, th + s * lean * .42f, sinf(a) * e);
            const int k = 5 + (int)(r() * 3);
            std::vector<vec3> o;
            for (int j = 0; j < k; j++) o.push_back((x * cosf(j * 2 * PI / k) + y * sinf(j * 2 * PI / k)) * (s * r(.72f, 1.08f)));
            const vec3 top = mix(A, B, r()) * r(.9f, 1.08f);
            for (int j = 0; j < k; j++) {
                const vec3 p0 = c + o[j], p1 = c + o[(j + 1) % k], h = n * th, in0 = c + o[j] * .93f, in1 = c + o[(j + 1) % k] * .93f;
                m.tri(c + h * 1.05f, in0 + h, in1 + h, top, n);
                m.quad(in0 + h, in1 + h, p1 + h * .55f, p0 + h * .55f, top * 1.08f, n + o[j] * 2);
                m.glow = lit && crust;
                m.quad(p0 + h * .55f, p1 + h * .55f, p1 - h * .6f, p0 - h * .6f, crust && lit ? mix(C, A, .25f) : top * .74f, o[j] + o[(j + 1) % k]);
                m.glow = false;
                m.tri(c - h, p0 - h * .6f, p1 - h * .6f, top * .5f, -n);
            }
        }
        for (int i = 0; i < (fine ? 40 : 8); i++) {
            const float a = r(0, 6.28f), e = r(.1f, .55f);
            chip(m, V(cosf(a) * e, .003f, sinf(a) * e), r(.010f, .032f), r, mix(A, B, r()) * r(.8f, 1.1f));
        }
    } else if (what == NK_PENDANT) { // lumps and noses of the roof, turned over by whoever hangs them up
        for (int i = 0; i < tmin(many, 12); i++) {
            const float e = i ? sqrtf(i / (float)tmin(many, 12)) * .40f : 0, a = i * GOLD + sd, H = (i ? r(.16f, .42f) : .5f) * T, R = (i ? r(.10f, .18f) : .22f) * (.6f + .4f * T), wob = r(0, 9);
            const vec3 c = V(cosf(a) * e, 0, sinf(a) * e), lean = V(r(-.2f, .2f), 0, r(-.2f, .2f));
            net(
                m, fine ? 20 : 8, fine ? 15 : 5, true, BODY,
                [&](float u, float t) {
                    const vec3 d = round_(2 * PI * u);
                    const float k = R * (powf(tmax(0.0f, 1 - powf(t, 1.7f)), .6f) + .8f * expf(-t * 8)) * (1 + rough * (1.3f * bumpy(V(d.x + wob, t * 3, d.z), 1.3f, sd) + .5f * bumpy(V(d.x * 2.5f + wob, t * 8, d.z * 2.5f), 1.3f, sd + 1)));
                    return c + d * tmax(0.0f, k) + UP * (H * t) + lean * (H * t * t);
                },
                [&](float, float, vec3 p, vec3 n) { return stoneCol(p, n); });
        }
    } else if (what == NK_FALL) { // a waterfall that turned to stone, against the wall
        const int tiers = tmax(2, tmin(many, 8));
        net(
            m, fine ? 84 : 26, fine ? 70 : 20, false, V(0, .1f, -1),
            [&](float u, float t) { // t from the top down
                const float s = u * 2 - 1, k = t * tiers, whole = tmin(floorf(k), tiers - 1.0f), in = k - whole;
                const float wide = (.17f + .30f * powf(t, .8f)) * (1 + .16f * bumpy(V(t * 6, s > 0 ? 3.0f : 9.0f, 0), 1, sd + 7));
                const float belly = powf(tmax(0.0f, 1 - fabsf(s) * fabsf(s)), .6f), lip = powf(sinf(PI * clampf(in * .94f + .04f, 0, 1)), .7f);
                const float pipes = .5f + .5f * cosf(s * (26 + 5 * whole) + 3 * bumpy(V(s * 2, whole, 0), 1, sd + 8)), fold = .5f + .5f * cosf(s * 61 + whole * 2);
                const float d = (.05f + .22f * t * T) * belly * (.62f + .38f * lip) + belly * (.022f * pipes * (.4f + in) + .008f * fold) * (1 + rough) + .04f * rough * bumpy(V(s * 3, t * 5, 0), 1.4f, sd);
                return V(s * wide + .05f * bumpy(V(t * 3, 0, 0), 1, sd + 9), (1 - t) - .012f * pipes * smooth(.7f, 1, in) * belly, .03f - d);
            },
            [&](float u, float t, vec3 p, vec3 n) {
                const float k = t * tiers, in = k - floorf(k);
                return mix(A, B, clampf(patch(V(p.x * 7, p.y * 1.2f, 0), 1, sd + 5) * .8f + .25f * cosf((u * 2 - 1) * 30), 0, 1)) * (.70f + .34f * smooth(.85f, .3f, in));
            });
        for (int i = 0; i < (fine ? 34 : 9); i++) { // what drips from the lips
            const int k = 1 + (int)(r() * (tiers - 1));
            const float t = k / (float)tiers, s = r(-.8f, .8f), wide = .17f + .30f * powf(t, .8f), L = r(.03f, .10f);
            Mold one;
            one.keep = m.keep;
            dripCone(one, V(0, 0, 0), L, L * r(.10f, .18f), fine ? 6 : 3, fine ? 5 : 2, rough, sd + i, A, B, V(0, 0, 0));
            upsideDown(one);
            spread(m, one, V(s * wide, 1 - t - L * .8f, .03f - (.05f + .22f * t * T) * sqrtf(tmax(0.0f, 1 - s * s)) * .86f), 0, 1);
        }
    } else if (what == NK_BROKEN) { // stalactites that came down
        for (int i = 0; i < tmin(many, 14); i++) {
            const float L = r(.22f, .60f) * (i ? 1 : 1.5f), R = L * r(.09f, .14f) * T, a = r(0, 6.28f), e = i ? r(.08f, .42f) : 0, b = i * GOLD;
            const vec3 c = V(cosf(b) * e, R * .75f, sinf(b) * e), d = round_(a);
            const vec3 col = mix(A, B, r());
            const int parts = r() < .5f ? 2 : 1;
            for (int k = 0; k < parts; k++) {
                const float t0 = k * .52f, t1 = parts == 2 && !k ? .47f : 1;
                const vec3 off = V(-d.z, 0, d.x) * (k * L * r(-.10f, .10f));
                const vec3 p0 = c + d * (L * (t0 - .5f)) + off, p1 = c + d * (L * (t1 - .5f)) + off - UP * (R * .5f * t1);
                worm(m, { p0, mix(p0, p1, .33f), mix(p0, p1, .66f), p1 }, { 0, R * (1 - t0 * .7f), R * (1 - (t0 + t1) * .36f), k == parts - 1 ? 0.0f : R * .5f }, fine ? 11 : 5, fine ? 14 : 5, [&](float t, float g, vec3, vec3 n) { return t < .06f ? B * 1.05f : col * (.80f + .16f * n.y + .10f * sinf(t * 40 + g)); });
            }
        }
        for (int i = 0; i < (fine ? 30 : 6); i++) {
            const float a = r(0, 6.28f), e = r(.05f, .5f);
            chip(m, V(cosf(a) * e, .004f, sinf(a) * e), r(.008f, .026f), r, mix(A, B, r()));
        }
    } else if (what == NK_PEARLS) { // a nest of them, turned round by the drops
        const float R = .5f;
        net(
            m, fine ? 40 : 14, fine ? 12 : 6, true, UP,
            [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float x = 1 - t, rim = expf(-powf((x - .72f) / .13f, 2));
                return d * (R * x * (1 + .16f * bumpy(d, 1.3f, sd))) + UP * (.12f * rim * (1 + rough * bumpy(d, 3, sd + 1)) + .012f * (1 - x));
            },
            [&](float, float, vec3 p, vec3) { return mix(A, B, patch(p, 7, sd)) * .92f; });
        const int n = fine ? many * 2 : tmin(many, 18);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .3f) / n) * .28f, s = r(.018f, .045f) * T;
            const vec3 col = mix(C, B, r(0, .5f));
            orb(m, V(cosf(i * GOLD) * e, .012f + s * .8f, sinf(i * GOLD) * e), s, fine ? 10 : 5, fine ? 7 : 3, [&](vec3 d) { return col * (.82f + .18f * d.y); });
        }
    } else if (what == NK_POPCORN) { // knobs shoulder to shoulder, right out of the rock: nothing under them, the rock is there already
        const int n = fine ? many * 6 : many * 2;
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .4f) / n), a = i * GOLD + r(-.2f, .2f), k = e * .34f * (1 + 1.1f * bumpy(round_(a), 1.4f, sd)), s = r(.022f, .056f) * T * (fine ? 1 : 1.6f) * (1.2f - .55f * e), h = s * r(-.1f, .7f) + .07f * T * (1 - e * e) * (.5f + bumpy(round_(a) * e, 3, sd + 1));
            const vec3 d = norm(UP + round_(a) * e), p = round_(a) * k + UP * tmax(0.0f, h), col = mix(A, B, r(.1f, 1));
            m.glow = lit && i % 5 == 0;
            orb(m, p, s, fine ? 8 : 5, fine ? 5 : 4, [&](vec3 q) { return col * (.72f + .28f * dot(q, d)); });
            if (fine && i % 3 == 0) orb(m, p + d * (s * .85f), s * .6f, 7, 4, [&](vec3 q) { return mix(col, B, .5f) * (.80f + .22f * dot(q, d)); });
            m.glow = false;
        }
        flatFoot(m);
    } else if (what == NK_TWIST) { // helictites: they do not care which way is down
        const int n = tmin(many, 30);
        for (int i = 0; i < (fine ? n : 5); i++) // the crust they come out of
            orb(m, round_(i * GOLD + 1) * (sqrtf(i / (float)n) * .19f), r(.014f, .034f) * T, fine ? 7 : 5, 4, [&](vec3 q) { return A * (.72f + .26f * q.y); });
        for (int i = 0; i < n; i++) {
            vec3 d = norm(round_(i * GOLD) * r(.2f, 1.1f) + UP * r(.5f, 1)), p = round_(i * GOLD) * (sqrtf(i / (float)n) * .20f) + UP * .02f;
            const float L = r(.2f, .55f) * (i ? 1 : 1.2f), R = r(.008f, .016f) * T;
            std::vector<vec3> l = { p };
            for (int k = 0; k < 7; k++) {
                d = norm(d + r.dir() * (.35f + .6f * rough));
                if (d.y < .1f) d = norm(V(d.x, .15f, d.z));
                p += d * (L / 7);
                l.push_back(p);
            }
            const vec3 col = mix(A, B, r());
            worm(m, l, { R * 1.6f, R, R * .8f, R * .2f }, fine ? 6 : 3, fine ? 22 : 7, [&](float t, float, vec3, vec3) { return mix(col, B, t); });
        }
        flatFoot(m);
    } else if (what == NK_FLOWERS) { // gypsum, pressed out of the rock like paste
        const int heads = tmax(1, tmin(many, 12));
        for (int h = 0; h < heads; h++) {
            const float e = h ? sqrtf(h / (float)heads) * .36f : 0, big = h ? r(.35f, .75f) : 1;
            const vec3 c = round_(h * GOLD + sd) * e;
            const int n = fine ? 9 : 5;
            for (int i = 0; i < n; i++) {
                const float a = i * 2 * PI / n + r(-.2f, .2f), w = r(.030f, .055f) * T * big, L = r(.20f, .32f) * big, curl = r(1.6f, 3.1f);
                const vec3 o = round_(a), s = V(-o.z, 0, o.x);
                net(
                    m, 3, fine ? 12 : 4, false, UP - o,
                    [&](float u, float t) {
                        const float g = curl * t;
                        return c + UP * (L * sinf(g) / curl * 1.6f + .01f) + o * (L * (1 - cosf(g)) / curl * 1.7f + .02f * big) + s * ((u - .5f) * 2 * w * (1 - .55f * t)) + UP * (.012f * sinf(u * 9 + i));
                    },
                    [&](float u, float t, vec3, vec3) { return mix(A, B, t) * (.86f + .14f * sinf(u * 9)); });
            }
            orb(m, c + UP * .02f, .035f * big, fine ? 8 : 4, 4, [&](vec3) { return A; });
        }
    } else if (what == NK_SHELF) { // brackets, one above the other
        const int n = tmin(many, 24);
        for (int i = 0; i < n; i++) {
            const float y = (i + .5f) / n * .9f, x = r(-.24f, .24f), R = r(.07f, .17f) * T * (i % 4 ? 1 : 1.35f), th = R * r(.16f, .28f), tilt_ = r(-.05f, .12f);
            const vec3 col = mix(A, C, r(0, .45f));
            net(
                m, fine ? 18 : 7, fine ? 12 : 5, false, V(0, .4f, -1),
                [&](float u, float t) { // over the top, round the rim and back under it
                    const float a = PI * u, k = t < .6f ? t / .6f : 1 - (t - .6f) / .4f, wav = 1 + .10f * sinf(a * 5 + i) + .07f * bumpy(V(a, i * 3.0f, 0), 2, sd);
                    const float up = t < .6f ? th * powf(tmax(0.0f, 1 - k * k), .6f) : -th * .9f * powf(tmax(0.0f, 1 - k), .7f);
                    return V(x - cosf(a) * R * k * wav, y + up + tilt_ * k * R, .015f - sinf(a) * R * k * wav * .95f);
                },
                [&](float, float t, vec3, vec3) { return t < .6f ? mix(col * .72f, col, .5f + .5f * sinf(t * 46)) : mix(B, B * .7f, (t - .6f) / .4f); });
            if (lit) {
                m.glow = true;
                for (int k = 0; k < (fine ? 6 : 2); k++) {
                    const float a = PI * (k + .5f) / (fine ? 6 : 2);
                    orb(m, V(x - cosf(a) * R * .8f, y - th * .5f, -sinf(a) * R * .76f), R * .055f, 5, 3, [&](vec3) { return C; });
                }
                m.glow = false;
            }
        }
    } else if (what == NK_SHROOMS) {
        const int n = tmin(many, 40);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .2f) / n) * .46f, a = i * GOLD + sd, h = r(.12f, .42f) * (1.15f - e), R = h * r(.26f, .42f) * T;
            const vec3 p = V(cosf(a) * e, 0, sinf(a) * e), top = p + V(r(-.06f, .06f), h, r(-.06f, .06f)), col = mix(A, C, r(0, .35f));
            hose(m, { p, mix(p, top, .5f) + V(r(-.02f, .02f), 0, r(-.02f, .02f)), top }, { R * .16f, R * .11f, R * .10f }, fine ? 5 : 3, B, false);
            m.glow = lit;
            turned(m, top - UP * (R * .1f), UP, { { -R * .16f, R * .96f, col * .8f }, { 0, R, col }, { R * .32f, R * .78f, col }, { R * .56f, R * .40f, mix(col, C, .4f) }, { R * .66f, 0, mix(col, C, .6f) } }, fine ? 9 : 5);
            m.glow = false;
        }
    } else if (what == NK_ROOTS) { // they came through the roof and feel their way down the wall
        const int n = tmin(many, 16);
        for (int i = 0; i < n; i++) {
            vec3 p = V((i + .5f) / n * .8f - .4f + r(-.05f, .05f), 1, -.02f);
            const float L = i ? r(.45f, .95f) : 1, R = r(.010f, .024f) * T;
            std::vector<vec3> l = { p };
            float dx = r(-.05f, .05f);
            for (int k = 0; k < 9; k++) {
                dx = clampf(dx + r(-.05f, .05f) * (.5f + rough), -.09f, .09f);
                p = V(p.x + dx, p.y - L / 9, -.015f - .035f * r());
                l.push_back(p);
                if (k > 1 && k < 8 && r() < .55f) { // a thinner one leaves it
                    const float g = r() < .5f ? -1.0f : 1.0f, s = r(.06f, .16f);
                    worm(m, { p, p + V(g * s * .5f, -s * .5f, -.01f), p + V(g * s * .8f, -s * 1.3f, .0f) }, { R * .45f, R * .3f, R * .08f }, fine ? 5 : 3, fine ? 6 : 2, mix(A, B, r()) * .92f);
                }
            }
            const vec3 col = mix(A, B, r());
            worm(m, l, { R, R * .85f, R * .55f, R * .12f }, fine ? 7 : 3, fine ? 26 : 8, [&](float t, float, vec3 k, vec3) { return col * (.72f + .42f * noise(k * 30.0f + V(50, 50, 50), sd)) * (1 - .1f * t); });
        }
    } else if (what == NK_COLUMNS) { // lava that cooled slowly
        const int side = fine || many < 12 ? many : 12;
        const float R = .5f / sqrtf((float)side) * .92f;
        int put = 0;
        for (int gz = -4; gz <= 4 && put < side; gz++)
            for (int gx = -4; gx <= 4 && put < side; gx++) {
                const vec3 c = V((gx + (gz & 1) * .5f) * R * 1.76f, 0, gz * R * 1.53f);
                if (len(c) > .50f) continue;
                put++;
                const float h = T * (.75f - len(c) * .9f) * (.45f + .85f * spot(gx, gz, 1, sd)) + .06f, turn = PI / 6;
                const vec3 col = mix(A, B, spot(gx, gz, 2, sd));
                const vec3 lean = V(spot(gx, gz, 3, sd) - .5f, 0, spot(gx, gz, 4, sd) - .5f) * .05f;
                for (int i = 0; i < 6; i++) {
                    const vec3 a = c + round_(turn + i * PI / 3) * (R * .985f), b = c + round_(turn + (i + 1) * PI / 3) * (R * .985f), up = UP * h + lean, o = round_(turn + (i + .5f) * PI / 3);
                    const int cuts = fine ? 4 : 1;
                    for (int k = 0; k < cuts; k++) m.quad(a + up * (k / (float)cuts), b + up * (k / (float)cuts), b + up * ((k + 1) / (float)cuts), a + up * ((k + 1) / (float)cuts), col * (.74f + .16f * spot(gx + i, gz, 5 + k, sd)), o);
                    m.tri(c + up * .985f, a + up, b + up, col * 1.12f, UP);
                }
            }
    } else if (what == NK_TORCH) {
        const vec3 IR = V(.20f, .18f, .17f);
        brick(m, V(0, .30f, -.012f), V(.045f, 0, 0), V(0, .10f, 0), V(0, 0, .012f), IR);
        hose(m, { V(0, .28f, -.02f), V(0, .24f, -.09f), V(0, .30f, -.15f) }, { .014f }, fine ? 6 : 4, IR);
        ringAt(m, V(0, .33f, -.155f), V(1, 0, 0), V(0, 0, 1), .042f, .008f, fine ? 14 : 6, 4, IR);
        worm(m, { V(0, .06f, -.13f), V(0, .30f, -.152f), V(0, .52f, -.18f) }, { .018f, .024f, .030f }, fine ? 8 : 5, 5, wood(1));
        orb(m, V(0, .55f, -.183f), .055f, fine ? 10 : 6, fine ? 7 : 4, [&](vec3) { return B * .45f; });
        if (lit) flames(m, V(0, .56f, -.183f), .42f, fine ? 8 : 4, fine, mix(C, V(1, .95f, .6f), .6f), C, r);
    } else if (what == NK_SHORING) { // boards that keep the wall where it is
        const int posts = tmax(2, tmin(many, 6));
        const float W = (posts - 1) * .5f;
        for (int i = 0; i < posts; i++) worm(m, { V(i * .5f - W * .5f, 0, -.09f), V(i * .5f - W * .5f + r(-.02f, .02f), .5f, -.085f), V(i * .5f - W * .5f, 1, -.08f) }, { .042f * T, .038f * T, .036f * T }, fine ? 9 : 5, fine ? 6 : 2, wood(i));
        for (int k = 0; k < 8; k++) {
            if (spot(k, 3, 3, sd) < rough * .35f) continue;
            const float a = r(-.02f, .02f), b = r(-.02f, .02f), y = .07f + k * .122f;
            plank(m, V(-W * .5f - .10f, y + a, -.028f), V(W * .5f + .10f, y + b, -.028f), .105f, .022f, wood(k + 11));
        }
        plank(m, V(-W * .5f, .12f, -.135f), V(W * .5f, .88f, -.130f), .07f, .03f, wood(30));
        for (int i = 0; i < (fine ? posts * 4 : 0); i++) orb(m, V((i % posts) * .5f - W * .5f, .13f + i / posts * .244f, -.132f), .008f, 5, 3, [&](vec3) { return V(.25f, .23f, .22f); });
    } else if (what == NK_BARRELS) {
        const int n = tmin(many, 7);
        for (int i = 0; i < n; i++) {
            Mold one;
            one.keep = m.keep;
            const vec3 IR = V(.30f, .27f, .25f);
            const int k = fine ? 18 : 8;
            turned(one, V(0, 0, 0), UP, { { 0, .125f, wood(i) }, { .04f, .140f, wood(i) }, { .15f, .158f, wood(i) * 1.05f }, { .28f, .158f, wood(i) * 1.05f }, { .39f, .140f, wood(i) }, { .43f, .125f, wood(i) }, { .43f, .110f, wood(i) * .6f }, { .41f, .110f, wood(i) * .8f }, { .41f, 0, wood(i) * .8f } }, k);
            for (float y : { .05f, .14f, .29f, .38f }) turned(one, V(0, y - .012f, 0), UP, { { 0, .144f + (y > .1f && y < .3f ? .015f : 0), IR }, { .024f, .144f + (y > .1f && y < .3f ? .015f : 0), IR } }, k);
            const bool lies = i == n - 1 && n > 2;
            if (lies) {
                for (Vtx& t : one.v) {
                    const float y = t.p[1], z = t.p[2], ny = t.n[1], nz = t.n[2];
                    t.p[1] = .158f - z, t.p[2] = y - .21f, t.n[1] = (int8_t)-nz, t.n[2] = (int8_t)ny;
                }
            }
            const vec3 at = i == 3 && !lies ? V(.12f, .43f, .05f) : V((i % 3) * .33f - .30f + r(-.02f, .02f), 0, (i / 3) * .34f + r(-.03f, .03f));
            spread(m, one, at, r(0, 6.28f), r(.92f, 1.05f));
        }
    } else if (what == NK_SACKS) {
        const int n = tmin(many, 14);
        for (int i = 0; i < n; i++) {
            const int row = i < n * .55f ? 0 : i < n * .87f ? 1 : 2, in = row == 0 ? i : row == 1 ? i - (int)ceilf(n * .55f) : i - (int)ceilf(n * .87f);
            const vec3 c = V((in - (row == 0 ? n * .27f : row == 1 ? n * .16f : n * .07f)) * .26f + r(-.03f, .03f), .075f + row * .135f, r(-.05f, .05f)), x = norm(V(r(.1f, .5f), r(-.08f, .08f), 1)), y = norm(V(r(-.12f, .12f), 1, r(-.08f, .08f)));
            const vec3 col = mix(A, B, r()) * r(.85f, 1.08f);
            pillow(m, c, norm(cross(y, x)) * .135f, y * .082f, x * .20f, .72f, fine ? 16 : 7, fine ? 10 : 5, col);
            for (int e = 0; e < 2; e++) { // tied up at the ends
                const vec3 p = c + x * ((e ? 1 : -1) * .20f);
                hose(m, { p, p + x * ((e ? 1 : -1) * .045f) + UP * .01f }, { .020f, .034f }, fine ? 7 : 4, col * .9f);
            }
        }
    } else if (what == NK_PIPES) { // and the cable with them
        const vec3 IR = A;
        const int n = tmax(1, tmin(many, 5));
        for (int i = 0; i < n; i++) {
            const float y = .10f + i * .09f * T, R = (i % 2 ? .016f : .026f) * T;
            hose(m, { V(-.5f, y, -.06f), V(-.2f, y, -.06f), V(.2f, y, -.06f), V(.5f, y, -.06f) }, { R }, fine ? 10 : 5, mix(IR, B, spot(i, 1, 2, sd) * rough));
            for (int k = 0; k < 4; k++) turned(m, V(-.42f + k * .28f, y, -.06f), V(1, 0, 0), { { -.012f, R * 1.0f, IR }, { -.012f, R * 1.5f, IR }, { .012f, R * 1.5f, IR }, { .012f, R * 1.0f, IR } }, fine ? 10 : 5);
        }
        const float top = .10f + n * .09f * T;
        for (int k = 0; k < 3; k++) brick(m, V(-.36f + k * .36f, top * .5f + .02f, -.022f), V(.012f, 0, 0), V(0, top * .5f, 0), V(0, 0, .022f), IR * .7f);
        std::vector<vec3> cable;
        for (int k = 0; k <= 12; k++) cable.push_back(V(-.5f + k / 12.0f, top + .06f - .035f * fabsf(sinf(k * PI / 4)), -.03f));
        hose(m, cable, { .007f * T }, 4, V(.10f, .10f, .11f));
        if (lit)
            for (int k = 0; k < 2; k++) {
                const vec3 p = V(-.25f + k * .5f, top - .005f, -.05f);
                m.glow = true;
                orb(m, p, .022f, fine ? 9 : 5, fine ? 6 : 3, [&](vec3) { return C; });
                m.glow = false;
                turned(m, p + UP * .018f, UP, { { 0, .034f, IR * .6f }, { .018f, .014f, IR * .6f }, { .03f, 0, IR * .6f } }, 8);
            }
    } else if (what == NK_SKULLS) {
        Mold sk[2];
        for (int k = 0; k < (fine ? 2 : 0); k++) sk[k].keep = m.keep, skullAt(sk[k], rough, A * (k ? .88f : 1), fine ? 900 : 200, sd + k);
        const int n = tmin(many, 14);
        int i = 0;
        for (int row = 0; row < 4 && i < n; row++) {
            const int here = row == 0 ? tmax(1, n / 2) : row == 1 ? tmax(1, n / 3) : 2;
            for (int k = 0; k < here && i < n; k++, i++) {
                const float a = k * 2 * PI / here + row * .6f, e = here > 1 ? .24f * sqrtf(here / 5.0f) * (1 - row * .25f) : 0;
                const float turn = -a + PI * .5f + r(-.7f, .7f), big = .24f * r(.9f, 1.08f);
                if (fine) spread(m, sk[i & 1], V(cosf(a) * e, row * .135f,sinf(a) * e), turn, big);
                else orb(m, V(cosf(a) * e, row * .135f + big * .45f, sinf(a) * e), big * .45f, 9, 7, [&](vec3 d) { return A * (d.y > 0 ? .95f : .6f); });
            }
        }
        for (int k = 0; k < (fine ? 12 : 5); k++) {
            const float a = r(0, 6.28f), e = r(.25f, .52f);
            const vec3 p = V(cosf(a) * e, .02f, sinf(a) * e), d = round_(r(0, 6.28f)) * r(.07f, .13f);
            boneAt(m, p - d, p + d, .014f, A * r(.82f, 1), fine);
        }
    } else if (what == NK_MOUND) { // clay that was washed in, with ripples and pebbles stuck in it
        net(
            m, fine ? 56 : 18, fine ? 24 : 8, true, UP,
            [&](float u, float t) {
                const vec3 d = round_(2 * PI * u);
                const float x = 1 - t, k = .5f * x * (1 + .5f * bumpy(d, 1.2f, sd));
                return d * k + UP * (.17f * T * (.5f + .5f * cosf(PI * x)) * (1 + rough * .8f * bumpy(d * x * 2, 1.8f, sd + 2)) + .008f * sinf(x * 34 + 3 * bumpy(d * x, 3, sd)) * x);
            },
            [&](float, float, vec3 p, vec3) { return mix(A, B, patch(p, 5, sd + 3)); });
        for (int i = 0; i < (fine ? many * 2 : tmin(many, 10)); i++) {
            const float a = r(0, 6.28f), e = sqrtf(r()) * .46f;
            chip(m, V(cosf(a) * e, .17f * T * (.5f + .5f * cosf(PI * tmin(1.0f, e * 2))) * .9f, sinf(a) * e), r(.012f, .030f), r, C * r(.75f, 1.1f));
        }
    } else if (what == NK_NICHE) { // a hollow in the rock with something left in it: a rim, a dark back, candles
        const int n = fine ? 40 : 14;
        auto rim = [&](float u, float k) { const float a = 2 * PI * u; return V(cosf(a) * .32f * k * (1 + .22f * bumpy(round_(a), 1.4f, sd)), .42f + sinf(a) * .36f * k * (1 + .22f * bumpy(round_(a), 1.4f, sd + 1)), 0); };
        net(
            m, n, fine ? 12 : 5, true, V(0, 0, -1),
            [&](float u, float t) { // from the wall up over the rim and in
                const float k = lerpf(1.42f, .001f, t), out_ = .16f * expf(-powf((k - 1) / .20f, 2)) * (1 + rough * bumpy(rim(u, 3), 2, sd + 5));
                return rim(u, k) + V(0, 0, .02f - out_);
            },
            [&](float, float t, vec3 p, vec3 nn) { return t > .42f ? A * lerpf(.40f, .10f, smooth(.42f, .8f, t)) : stoneCol(p, nn); });
        for (int i = 0; i < tmin(many, 7); i++) {
            const float x = (i - (tmin(many, 7) - 1) * .5f) * .065f, h = r(.05f, .13f);
            turned(m, V(x, .13f, -.09f - (i & 1) * .03f), UP, { { 0, .026f, C * .8f }, { .012f, .017f, C * .92f }, { h, .015f, C * .96f }, { h, 0, C } }, fine ? 9 : 5);
            m.glow = lit;
            worm(m, { V(x, .13f + h, -.09f - (i & 1) * .03f), V(x, .155f + h, -.09f - (i & 1) * .03f), V(x, .19f + h, -.09f - (i & 1) * .03f) }, { .003f, .009f, 0 }, fine ? 6 : 4, fine ? 5 : 3, V(1, .72f, .30f));
            m.glow = false;
        }
        pillow(m, V(0, .105f, -.085f), V(.25f, 0, 0), V(0, .035f, 0), V(0, 0, .085f), .5f, fine ? 14 : 8, fine ? 8 : 4, mix(A, B, .5f));
    } else if (what == NK_EGGS) {
        const int n = tmin(many, 26);
        for (int i = 0; i < n; i++) {
            const float e = sqrtf((i + .3f) / n) * .36f, a = i * GOLD + sd, s = r(.06f, .13f) * T * (1.2f - e);
            const vec3 p = V(cosf(a) * e, s * r(.8f, 1.5f), sinf(a) * e), col = mix(A, B, r());
            m.glow = lit && i % 4 == 0;
            net(
                m, fine ? 12 : 6, fine ? 9 : 4, true, BODY,
                [&](float u, float t) {
                    const float b = PI * (t - .5f);
                    const vec3 d = V(cosf(b) * cosf(2 * PI * u), sinf(b), cosf(b) * sinf(2 * PI * u));
                    return p + V(d.x, d.y * 1.35f, d.z) * (s * (1 + .10f * bumpy(d, 2.5f, sd + i)));
                },
                [&](float, float t, vec3 k, vec3) { return mix(col, C, .35f * smooth(.35f, .1f, fabsf(t - .5f)) * patch(k, 9, sd)); });
            m.glow = false;
            for (int k = 0; k < (fine ? 4 : 1); k++) hose(m, { p + r.dir() * (s * .8f), round_(r(0, 6.28f)) * r(.2f, .52f) + UP * .004f }, { .0025f }, 3, B, false);
        }
    } else if (what == NK_CHAINS) { // from a ring in the wall
        const int n = tmin(many, 4);
        for (int i = 0; i < n; i++) {
            const float x = (i - (n - 1) * .5f) * .28f, L = r(.65f, .95f);
            const int links = fine ? 20 : 9;
            brick(m, V(x, .965f, -.012f), V(.035f, 0, 0), V(0, .035f, 0), V(0, 0, .012f), A * .8f);
            for (int k = 0; k < links; k++) {
                const float t = k / (float)links, h = L / links;
                const vec3 c = V(x + .02f * sinf(t * 5 + i), .955f - t * L, -.045f - .02f * sinf(t * 3));
                const vec3 s = k & 1 ? V(1, 0, 0) : V(0, 0, 1);
                const float w = h * .34f;
                for (int g = 0; g < 2; g++) hose(m, { c + s * (g ? w : -w) + UP * (h * .30f), c + s * (g ? w : -w) - UP * (h * .30f) }, { h * .12f * T }, fine ? 5 : 3, mix(A, B, r() * rough), false);
                for (int g = 0; g < 2; g++) hose(m, { c + s * w + UP * ((g ? 1 : -1) * h * .30f), c + UP * ((g ? 1 : -1) * h * .56f), c - s * w + UP * ((g ? 1 : -1) * h * .30f) }, { h * .12f * T }, fine ? 5 : 3, mix(A, B, r() * rough), false);
            }
            ringAt(m, V(x + .02f * sinf(5.0f + i), .955f - L - .045f, -.045f), V(1, 0, 0), V(0, 0, 1), .045f, .010f * T, fine ? 16 : 7, fine ? 6 : 3, mix(A, B, .5f * rough));
        }
    } else { // red hands on the bare rock, and dots, and a spiral
        const vec3 F = V(0, 0, -1);
        const float off = -.012f;
        auto deep = [&](float x, float y) { return .02f - .035f * (1 - powf(tmin(1.0f, sqrtf(x * x / .27f + (y - .4f) * (y - .4f) / .17f)), 2)) - .02f * bumpy(V(x * 3, y * 3, 0), 1, sd); };
        // A slab broken out of a wall. Where there is a wall already only the paint shows, and that is shaders/paint.glsl; so it is on this one.
        // The hands made of triangles are for blocks and for models that go somewhere else
        float brk[9];
        for (float& b : brk) b = r(.90f, 1.08f);
        auto edge = [&](float a) { float k = 1.12f; for (int i = 0; i < 9; i++) { const float c = cosf(a - i * 2 * PI / 9); if (c > .2f) k = tmin(k, brk[i] / c); } return k; };
        auto rim = [&](float u, float k) { const float a = 2 * PI * u; k *= edge(a); return V(cosf(a) * .54f * k, .4f + sinf(a) * .42f * k, 0); };
        auto stoneAt = [&](float, float, vec3 p, vec3) { return A * (.84f + .30f * noise(p * 9.0f + V(40, 40, 40), sd)); };
        net(m, fine ? 54 : 18, fine ? 14 : 6, true, F, [&](float u, float t) { const vec3 p = rim(u, 1 - t); return V(p.x, p.y, deep(p.x, p.y)); }, stoneAt);
        net(m, fine ? 54 : 18, 3, true, BODY, [&](float u, float t) { const vec3 p = rim(u, 1 - .10f * t); return V(p.x, p.y, lerpf(deep(p.x, p.y), .16f, t)); }, stoneAt);
        net(m, 18, 2, true, V(0, 0, 1), [&](float u, float t) { const vec3 p = rim(u, .9f * (1 - t)); return V(p.x, p.y, .16f); }, stoneAt);
        auto on = [&](float x, float y) { return V(x, y, deep(x, y) + off * (fine ? 1 : 1.6f)); };
        auto dab = [&](float x, float y, float s, vec3 c) { for (int k = 0; k < 6; k++) m.tri(on(x, y), on(x + cosf(k * PI / 3) * s, y + sinf(k * PI / 3) * s), on(x + cosf((k + 1) * PI / 3) * s, y + sinf((k + 1) * PI / 3) * s), c, F); };
        auto stroke = [&](float x0, float y0, float x1, float y1, float w, vec3 c) {
            const float l = tmax(1e-4f, sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0))), nx = -(y1 - y0) / l * w, ny = (x1 - x0) / l * w;
            m.quad(on(x0 - nx, y0 - ny), on(x0 + nx, y0 + ny), on(x1 + nx, y1 + ny), on(x1 - nx, y1 - ny), c, F);
        };
        for (int h = 0; h < tmin(many, 9); h++) {
            const float x = -.30f + (h % 4) * .20f + r(-.03f, .03f), y = .20f + h / 4 * .19f + r(-.03f, .03f), k = r(.75f, 1.05f), g = r() < .5f ? -1.0f : 1.0f;
            const vec3 c = mix(B, C, r() < .3f ? .8f : 0) * r(.85f, 1.1f);
            dab(x, y, .036f * k, c);
            dab(x, y - .012f, .034f * k, c);
            for (int f = 0; f < 4; f++) stroke(x + (f - 1.5f) * .018f * k, y + .02f * k, x + (f - 1.5f) * .030f * k, y + (f == 0 || f == 3 ? .075f : .092f) * k, .0075f * k, c);
            stroke(x + g * .026f * k, y - .01f * k, x + g * .068f * k, y + .022f * k, .008f * k, c);
        }
    }
    putDown(m, out, v[NO_SIZE], sd);
}
static int stone(const Made& q) { // 1: a piece of the rock around it, 2: what water built. See stoneOf in deep.h
    if (q.kind == 4) return 1; // "rock" among the kinds
    if (q.kind == K_SPELEO) {
        const int w = (int)q.v[SO_WHAT];
        return w == SP_ARCH ? 1 : w <= SP_TERRACE && q.v[SO_GLOW] < .5f ? 2 : 0;
    }
    if (q.kind != K_NOOK) return 0;
    switch ((int)q.v[NO_WHAT]) {
    case NK_LEDGE: case NK_RIB: case NK_RUBBLE: case NK_GRAVEL: case NK_SLABS: case NK_PENDANT: case NK_CRUST: case NK_COLUMNS: case NK_NICHE: return 1;
    case NK_FALL: case NK_BROKEN: case NK_MOUND: case NK_PEARLS: return 2;
    case NK_POPCORN: case NK_TWIST: return q.v[NO_GLOW] > .5f ? 0 : 2;
    }
    return 0;
}
