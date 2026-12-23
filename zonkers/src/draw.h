// draw.h - the hour of the night and its colors, the town with everything that lives in it, and the small shapes effects are made of.
#pragma once
#include "puppets.h"

struct Hour { // one moment of the night
    float t;
    vec3 key, sky, gnd, hor, horSun, zen, cloudA, cloudB;
    float night, lamps, fog, stars;
};
static const Hour HOURS[] = {
    //  t     sun or moon          sky light           bounce              horizon             around the sun      overhead            clouds, dark side   clouds, lit         night lamps fog
    { .00f, { 1.30f, .82f, .46f }, { .52f, .50f, .66f }, { .34f, .27f, .24f }, { .92f, .62f, .48f }, { 1.45f, .80f, .32f }, { .26f, .36f, .64f }, { .56f, .40f, .52f }, { 1.35f, .82f, .56f }, .00f, .25f, 250, 0 },
    { .07f, { 1.15f, .52f, .28f }, { .44f, .38f, .58f }, { .28f, .21f, .22f }, { .82f, .42f, .42f }, { 1.40f, .55f, .24f }, { .17f, .22f, .48f }, { .38f, .25f, .42f }, { 1.20f, .54f, .42f }, .25f, .80f, 235, 0 },
    { .13f, { .05f, .04f, .06f }, { .40f, .36f, .62f }, { .25f, .21f, .27f }, { .48f, .27f, .42f }, { .95f, .38f, .30f }, { .09f, .12f, .32f }, { .20f, .15f, .30f }, { .58f, .30f, .42f }, .60f, 1, 215, 0 },
    { .24f, { .42f, .52f, .78f }, { .27f, .32f, .55f }, { .17f, .17f, .25f }, { .15f, .18f, .34f }, { .20f, .18f, .34f }, { .035f, .05f, .15f }, { .09f, .10f, .20f }, { .26f, .30f, .46f }, 1, 1, 205, 0 },
    { .55f, { .50f, .62f, .90f }, { .26f, .32f, .55f }, { .16f, .17f, .25f }, { .12f, .17f, .32f }, { .12f, .17f, .32f }, { .025f, .04f, .13f }, { .07f, .09f, .18f }, { .24f, .30f, .46f }, 1, 1, 200, 0 },
    { .80f, { .42f, .50f, .74f }, { .30f, .31f, .54f }, { .18f, .17f, .25f }, { .22f, .19f, .36f }, { .34f, .22f, .36f }, { .04f, .05f, .16f }, { .10f, .10f, .20f }, { .30f, .28f, .44f }, 1, 1, 205, 0 },
    { .90f, { .05f, .05f, .07f }, { .36f, .32f, .50f }, { .20f, .17f, .21f }, { .62f, .38f, .46f }, { 1.05f, .46f, .34f }, { .12f, .17f, .40f }, { .26f, .20f, .36f }, { .78f, .42f, .46f }, .50f, .8f, 220, 0 },
    { 1.0f, { 1.45f, .92f, .56f }, { .56f, .54f, .68f }, { .38f, .30f, .26f }, { 1.05f, .70f, .50f }, { 1.60f, .95f, .45f }, { .30f, .46f, .78f }, { .60f, .44f, .54f }, { 1.50f, .98f, .70f }, .00f, .1f, 260, 0 },
};

static const Hour NOON = { .5f, { 1.42f, 1.24f, .98f }, { .50f, .60f, .78f }, { .36f, .35f, .29f }, { .62f, .76f, .90f }, { 1.05f, .98f, .84f }, { .15f, .36f, .76f }, { .62f, .68f, .80f }, { 1.25f, 1.22f, 1.16f }, .00f, .0f, 290, 0 };

static Air airAt(float t, float rain = 0, float danger = 0) { // t: 0 eight in the evening, 1 six in the morning, 2 eight again
    t = clampf(t, 0, 2);
    const int N = sizeof HOURS / sizeof HOURS[0];
    const float up = t - 1; // how far the day is
    t = tmin(t, 1.0f);
    int i = 0;
    while (i < N - 2 && t > HOURS[i + 1].t) i++;
    const Hour &a = up <= 0 ? HOURS[i] : up < .5f ? HOURS[N - 1] : NOON, &b = up <= 0 ? HOURS[i + 1] : up < .5f ? NOON : HOURS[0];
    float k = up <= 0 ? smooth(a.t, b.t, t) : up < .5f ? smooth(0, .35f, up) : smooth(.65f, 1, up);
    Air o = {};
    o.keyCol = mix(a.key, b.key, k);
    o.sky = mix(a.sky, b.sky, k);
    o.gnd = mix(a.gnd, b.gnd, k);
    o.hor = mix(a.hor, b.hor, k);
    o.horSun = mix(a.horSun, b.horSun, k);
    o.zen = mix(a.zen, b.zen, k);
    o.cloudA = mix(a.cloudA, b.cloudA, k);
    o.cloudB = mix(a.cloudB, b.cloudB, k);
    o.night = lerpf(a.night, b.night, k);
    o.lamps = lerpf(a.lamps, b.lamps, k);
    o.fog = lerpf(a.fog, b.fog, k) * (1 - .35f * rain);
    bool morning = t > .5f;
    float se = morning ? lerpf(-.28f, .30f, (t - .85f) / .15f) : lerpf(.26f, -.26f, t / .16f); // how high the sun is
    se = clampf(se, -.5f, .5f);
    o.sun = morning ? norm(V(.92f, se, -.38f)) : norm(V(-.90f, se, .42f));
    if (up > 0) se = lerpf(.30f, .26f, up) + 1.1f * sinf(up * PI), o.sun = norm(V(lerpf(.92f, -.90f, up), se, lerpf(-.38f, .42f, up))); // over the roofs to the other side
    o.sunV = smooth(-.26f, .02f, se);
    float mt = (t - .10f) / .82f, ma = lerpf(.12f, PI - .12f, clampf(mt, 0, 1));
    o.moon = norm(V(cosf(ma) * .85f, sinf(ma) * .95f + .03f, .46f));
    o.moonV = smooth(-.02f, .10f, mt) * smooth(1.02f, .92f, mt);
    bool useSun = t < .13f || t > .90f;
    o.key = useSun ? norm(V(o.sun.x, tmax(o.sun.y, .13f), o.sun.z)) : norm(V(o.moon.x, tmax(o.moon.y, .38f), o.moon.z));
    o.keyShadow = 1;
    o.rain = rain;
    o.wind = 1 + rain * 1.2f;
    o.cloudy = .35f + .65f * rain;
    o.danger = danger;
    vec3 gray = V(.10f, .11f, .15f);
    o.keyCol = o.keyCol * (1 - .55f * rain);
    o.zen = mix(o.zen, gray, rain * .6f);
    o.hor = mix(o.hor, gray * 1.8f, rain * .5f);
    if (danger > 0) o.sky = mix(o.sky, V(o.sky.x * 1.4f, o.sky.y * .8f, o.sky.z * .8f), danger * .7f);
    return o;
}
static Air airStudio() {
    Air o = airAt(0);
    o.studio = 1;
    o.key = norm(V(-.45f, .75f, -.6f));
    o.keyCol = V(.95f, .92f, .86f);
    o.sky = V(.58f, .60f, .68f);
    o.gnd = V(.30f, .28f, .30f);
    o.fog = 1e6f;
    o.lamps = 1;
    o.sunV = o.moonV = 0;
    o.keyShadow = .8f;
    o.hor = V(.55f, .57f, .64f);
    o.zen = V(.35f, .38f, .46f);
    return o;
}

struct Draw {
    int H_ = 540;
    float px(const ViewDesc& v, float d) { return d * v.ty / (H_ * .5f); }
    static void quad(std::vector<FxV>& o, vec3 a, vec3 b, vec3 c, vec3 d, float shape, vec3 col, float al) {
        FxV q[4] = { { a, -1, -1, shape, col.x, col.y, col.z, al },
                     { b, 1, -1, shape, col.x, col.y, col.z, al },
                     { c, 1, 1, shape, col.x, col.y, col.z, al },
                     { d, -1, 1, shape, col.x, col.y, col.z, al } };
        static const int ix[6] = { 0, 1, 2, 0, 2, 3 };
        for (int i = 0; i < 6; i++) o.push_back(q[ix[i]]);
    }
    static void disc(std::vector<FxV>& o, const ViewDesc& v, vec3 rel, float r, float shape, vec3 col, float al) {
        vec3 x = v.r * r, y = v.u * r;
        quad(o, rel - x - y, rel + x - y, rel + x + y, rel - x + y, shape, col, al);
    }
    static void line(std::vector<FxV>& o, vec3 a, vec3 b, float wa, float wb, vec3 col, float al, float shape) {
        vec3 s = norm(cross(b - a, (a + b) * .5f));
        quad(o, a - s * wa, a + s * wa, b + s * wb, b - s * wb, shape, col, al);
    }
    // lying on the ground, following it
    static void decal(std::vector<FxV>& o, const ViewDesc& v, const Land& l, vec3 p, float r, float shape, vec3 col, float al, float lift = .05f) {
        const int N = r > 9 ? 10 : r > 2.5f ? 6 : r > .8f ? 3 : 1;
        vec3 c = delta(p, v.cam);
        if (len(c) > 140 + r) return;
        auto P = [&](int x, int z) {
            FxV q;
            float u = x * 2.0f / N - 1, w = z * 2.0f / N - 1, wx = p.x + u * r, wz = p.z + w * r, g = l.ground(wx, wz);
            if (p.y > g + 1.0f) g = p.y; // up on a roof
            q.p = V(c.x + u * r, g - v.cam.y + lift + .0025f * len(c), c.z + w * r);
            q.u = u;
            q.v = w;
            q.shape = shape;
            q.r = col.x;
            q.g = col.y;
            q.b = col.z;
            q.a = al;
            return q;
        };
        for (int z = 0; z < N; z++)
            for (int x = 0; x < N; x++) {
                FxV a = P(x, z), b = P(x + 1, z), d = P(x + 1, z + 1), e = P(x, z + 1);
                FxV t[6] = { a, b, e, b, d, e };
                o.insert(o.end(), t, t + 6);
            }
    }
    static bool visible(const ViewDesc& v, vec3 rel, float rad) {
        float z = dot(rel, v.f);
        if (z < -rad) return false;
        float x = fabsf(dot(rel, v.r)), y = fabsf(dot(rel, v.u));
        return x - rad * sqrtf(1 + v.tx * v.tx) < z * v.tx + .01f && y - rad * sqrtf(1 + v.ty * v.ty) < z * v.ty + .01f;
    }
    // is it inside the box the shadow map covers?
    vec3 sr, su, sc;
    void shadowBox(const FrameDesc& f) {
        vec3 lf = -norm(f.air.key);
        sr = norm(cross(lf, fabsf(lf.y) > .95f ? V(1, 0, 0) : V(0, 1, 0)));
        su = cross(sr, lf);
        sc = norm(V(f.view.f.x, 0, f.view.f.z)) * (80 * .55f);
    }
    bool shades(vec3 rel, float rad) const {
        vec3 d = rel - sc;
        return fabsf(dot(d, sr)) < 80 + rad && fabsf(dot(d, su)) < 80 + rad;
    }
    void put(FrameDesc& f, int mesh, const Xf& m, vec3 tint, int mat, float flash, float rad, float texel = 0, float seed = 0) {
        vec3 rel = delta(m.t, f.view.cam);
        Inst i = makeInst(m, tint, (float)mat, flash, texel, seed);
        if (visible(f.view, rel, rad)) f.inst[len(rel) > 13 * len(m.y) ? 3 : 0][mesh].push_back(i);
        if (f.shadows && shades(rel, rad)) f.inst[2][mesh].push_back(i);
    }
    void light(FrameDesc& f, vec3 rel, float R, vec3 col) {
        Light l = { rel, R, col };
        f.lights.push_back(l);
    }
    // Only so many lights fit: keep the ones that matter most from here.
    void pickLights(FrameDesc& f) {
        auto worth = [&](const Light& l) {
            float d = len(l.rel);
            return (l.col.x + l.col.y + l.col.z) * l.radius / (6 + d) * (visible(f.view, l.rel, l.radius) ? 1.0f : .15f);
        };
        std::sort(f.lights.begin(), f.lights.end(), [&](const Light& a, const Light& b) { return worth(a) > worth(b); });
        if (f.lights.size() > (size_t)Renderer::NLIGHT) f.lights.resize(Renderer::NLIGHT);
    }

    void creature(FrameDesc& f, const Puppet& p, float rad) {
        puppet(p, [&](int mesh, const Xf& m, vec3 tint, int mat) { put(f, mesh, m, tint, mat, p.flash, rad, mat == MAT_STONE ? 14.0f : 0.0f, 0); });
    }

    void town(FrameDesc& f, const Land& l, float far_ = 1) {
        const ViewDesc& v = f.view;
        for (size_t i = 0; i < l.things.size(); i++) {
            const Thing& t = l.things[i];
            if (t.gone) continue;
            vec3 rel = delta(t.p, v.cam);
            float d2 = rel.x * rel.x + rel.z * rel.z, see = (t.see > 0 ? t.see : t.bound < 1.8f ? 95.0f : t.bound < 3.2f ? 120.0f : t.bound < 9 ? 190.0f : 254.0f) * far_;
            if (d2 > see * see) continue;
            int mesh = t.mesh;
            if (d2 > 55 * 55) mesh = mesh == M_TREE0 ? M_TREE0F : mesh == M_TREE1 ? M_TREE1F : mesh == M_PINE ? M_PINEF : mesh;
            vec3 c = rel;
            if (t.mesh == M_ROCK0 || t.mesh == M_ROCK1 || t.mesh == M_STACK) c.y += t.s.y * .5f;
            bool in = visible(v, c, t.bound), sh = f.shadows && shades(c, t.bound) && (t.bound > 1.2f || d2 < 30 * 30) && t.mesh != M_WIRE;
            if (!in && !sh) continue;
            Xf m = xfLook(t.p, t.yaw, t.pitch);
            if (t.flip) {
                m.y = -m.y;
                m.x = -m.x;
            }
            Inst k = makeInst(scaled(m, t.s), t.tint, t.mat, 0, t.tex, t.seed);
            if (in) f.inst[0][mesh].push_back(k);
            if (sh) f.inst[2][mesh].push_back(k);
        }
        float lit = f.air.lamps;
        if (lit > .05f)
            for (size_t i = 0; i < l.lamps.size(); i++) {
                vec3 r = delta(l.lamps[i], v.cam);
                float d = len(r), flick = hash2((int)i, (int)(f.time * 11), 3) % 97 < 3 && i % 7 == 0 ? .3f : 1.0f;
                if (d > 140) continue;
                if (visible(v, r, 3)) {
                    disc(f.fx, v, r, .9f, 0, V(.50f, .34f, .15f) * (lit * flick * expf(-d / 90)), 0);
                    disc(f.fx, v, r, 2.6f, 0, V(.12f, .08f, .035f) * (lit * flick * expf(-d / 90)), 0);
                }
                if (d < 62) light(f, r, 13, V(.88f, .60f, .29f) * (lit * flick));
            }
        for (size_t i = 0; i < l.beacons.size(); i++) {
            vec3 r = delta(l.beacons[i], v.cam);
            float d = len(r), b = fmodf(f.time * .7f + i * .37f, 1.0f) < .18f ? 1.0f : .15f;
            if (d < 230 && visible(v, r, 2)) disc(f.fx, v, r, tmax(.35f, px(v, d) * 1.5f), 0, V(1.3f, .25f, .20f) * (b * expf(-d / 180)), 0);
        }
    }
    // The air itself: leaves, fireflies, moths round the lamps, rain, smoke from chimneys. None of it is stored, it all follows from the time.
    void motes(FrameDesc& f, const Land& l) {
        const ViewDesc& v = f.view;
        const float t = f.time;
        auto h01 = [](int i, int k) { return (hash2(i, k, 77) & 65535) / 65536.0f; };
        auto wrapB = [](float a, float B) { return a - B * floorf(a / B + .5f); };
        float rain = f.air.rain, dark = f.air.night;
        const float B = 44;
        for (int i = 0; i < 70; i++) { // leaves on the wind
            float s = 1.2f + h01(i, 4), ph = h01(i, 5) * 40;
            vec3 p = V(h01(i, 1) * B + t * s * f.air.wind, 0, h01(i, 2) * B + t * s * .6f * f.air.wind), r = V(wrapB(p.x - v.cam.x, B), 0, wrapB(p.z - v.cam.z, B));
            float wx = v.cam.x + r.x, wz = v.cam.z + r.z, w = l.samp(l.wood, wx, wz), g = l.ground(wx, wz), fall = 9 - fmodf(t * .8f + ph, 9.0f);
            if (w < .30f + .4f * h01(i, 6)) continue;
            r.y = g + fall - v.cam.y;
            r += V(sinf(t * 1.7f + ph), 0, cosf(t * 1.3f + ph)) * .5f;
            float a = t * 2.6f + ph;
            vec3 x = V(cosf(a), sinf(a * 1.3f) * .6f, sinf(a)) * .075f, y = V(-sinf(a) * .5f, .6f, cosf(a) * .5f) * .055f;
            vec3 c = mix(V(.62f, .40f, .13f), V(.42f, .46f, .16f), h01(i, 7));
            c = V(c.x * (f.air.sky.x + f.air.keyCol.x * .4f), c.y * (f.air.sky.y + f.air.keyCol.y * .4f), c.z * (f.air.sky.z + f.air.keyCol.z * .4f));
            quad(f.fx, r - x, r - y, r + x, r + y, 2, c, 1);
        }
        if (dark > .3f && rain < .5f)
            for (int i = 0; i < 80; i++) { // fireflies
                float ph = h01(i, 5) * 40;
                vec3 r = V(wrapB(h01(i, 1) * B + sinf(t * .37f + ph) * 2.2f - v.cam.x, B), 0, wrapB(h01(i, 2) * B + cosf(t * .31f + ph * 2) * 2.2f - v.cam.z, B));
                float wx = v.cam.x + r.x, wz = v.cam.z + r.z;
                if (l.samp(l.town, wx, wz) > .46f || l.samp(l.road, wx, wz) < 5.5f) continue;
                r.y = l.ground(wx, wz) + .5f + 1.1f * h01(i, 3) + .3f * sinf(t * .9f + ph) - v.cam.y;
                float b = tmax(0.0f, sinf(t * (1.1f + h01(i, 8)) + ph)) * dark, d = len(r);
                if (d < 1) continue;
                disc(f.fx, v, r, tmax(.10f, px(v, d) * 1.6f), 0, V(.62f, .85f, .22f) * b, 0);
                disc(f.fx, v, r, tmax(.022f, px(v, d) * .6f), 0, V(1, 1, .6f) * b, 0);
            }
        if (f.air.lamps > .4f)
            for (size_t i = 0; i < l.lamps.size(); i++) {
                vec3 r = delta(l.lamps[i], v.cam);
                float d = len(r);
                if (d > 32) continue;
                for (int k = 0; k < 4; k++) { // moths
                    float a = t * (3.1f + k * .7f) + k * 2 + i, q = .30f + .22f * sinf(t * 2.3f + k * 5 + i);
                    vec3 m = r + V(cosf(a) * q, sinf(a * 1.7f) * .22f - .1f, sinf(a) * q);
                    float w = .035f * fabsf(sinf(t * 31 + k));
                    quad(f.fx, m - v.r * w, m - v.u * .025f, m + v.r * w, m + v.u * .025f, 2, V(.9f, .82f, .62f), 1);
                }
            }
        for (size_t i = 0; i < l.things.size(); i++) { // chimneys, and steam from what stands on the roofs of the works
            const Thing& c = l.things[i];
            if (c.mesh == M_SPRINK || c.mesh == M_MANHOLE || c.mesh == M_CONES) { // the small machinery of a street
                vec3 r = delta(c.p, v.cam);
                float d = len(r);
                if (c.gone || d > 55 || !visible(v, r, 5)) continue;
                vec3 g = f.air.sky + f.air.keyCol * .3f;
                if (c.mesh == M_SPRINK)
                    for (int s = 0; s < 3; s++)
                        for (int k = 0; k < 7; k++) {
                            float q = fmodf(t * 1.3f + k / 7.0f, 1.0f), a = (t - q * .5f) * 1.7f + s * 2.094f + c.seed;
                            vec3 e = V(cosf(a) * q * 3.6f, .15f + q * 2.6f - q * q * 2.75f, sinf(a) * q * 3.6f);
                            vec3 w = V(cosf(a) * .22f, (2.6f - 5.5f * q) * .06f, sinf(a) * .22f);
                            line(f.fx, r + e, r + e + w, .012f, .02f, g * (.55f * (1 - q * .7f)), .25f * (1 - q), 1);
                        }
                if (c.mesh == M_MANHOLE && (int)c.seed % 3 != 0)
                    for (int k = 0; k < 5; k++) {
                        float q = fmodf(t * .22f + k / 5.0f + c.seed * .017f, 1.0f), a = .26f * smooth(0, .2f, q) * (1 - q);
                        disc(f.fx, v, r + V(q * q * 1.3f * f.air.wind, .1f + q * 2.6f, q * .5f), .22f + q * .75f, 5 + fmodf(c.seed * .13f + k * .17f, .95f), g * a, a);
                    }
                if (c.mesh == M_CONES)
                    for (int s = -1; s <= 1; s += 2)
                        if (fmodf(t * 1.1f + (s > 0 ? .5f : 0) + c.seed, 1.0f) < .45f) disc(f.fx, v, r + V(cosf(c.yaw) * .62f * s, 1.10f, sinf(c.yaw) * .62f * s), .34f, 0, V(1.3f, .70f, .15f), 0);
                continue;
            }
            bool stack = c.mesh == M_STACK && c.s.x < 2.6f;
            if ((c.mesh != M_CHIMNEY && !stack) || (int)c.seed % 3 == 0 || c.gone) continue;
            vec3 r = delta(c.p + V(0, stack ? c.s.y : 2.0f, 0), v.cam);
            float d = len(r), big = stack ? 2.6f : 1;
            if (d > 110 * sqrtf(big) || !visible(v, r, 7 * big)) continue;
            for (int k = 0; k < 6; k++) {
                float q = fmodf(t * .13f + k / 6.0f + c.seed * .013f, 1.0f), a = .30f * smooth(0, .15f, q) * (1 - q);
                vec3 p = r + V(q * q * 4.5f * f.air.wind, q * 5.5f, q * q * 2.7f) * big + V(sinf(q * 9 + c.seed), 0, cosf(q * 7 + c.seed)) * (.3f * q * big);
                vec3 g = (f.air.sky + f.air.keyCol * .3f) * .8f;
                disc(f.fx, v, p, (.25f + q * 1.3f) * big, 5 + fmodf(c.seed * .13f + k * .17f, .95f), g * a, a);
            }
        }
        for (int i = 0; i < 9; i++) { // yesterday's paper, still on its way down the road
            float ph = h01(i, 15) * 40, s = 1.6f + h01(i, 14) * 1.5f;
            vec3 r = V(wrapB(h01(i, 11) * B + t * s * f.air.wind - v.cam.x, B), 0, wrapB(h01(i, 12) * B + t * s * .5f * f.air.wind - v.cam.z, B));
            float wx = v.cam.x + r.x, wz = v.cam.z + r.z;
            if (l.samp(l.road, wx, wz) > 5.5f) continue;
            r.y = l.ground(wx, wz) + .14f + .45f * fabsf(sinf(t * 1.3f + ph)) * fabsf(sinf(t * .31f + ph)) - v.cam.y;
            float a = t * 1.9f + ph, b2 = sinf(t * 1.1f + ph) * .9f;
            vec3 x = V(cosf(a) * cosf(b2), sinf(b2), sinf(a) * cosf(b2)) * .17f, y = V(-sinf(a), .25f, cosf(a)) * .12f;
            vec3 g = f.air.sky + f.air.keyCol * .5f, c = V(g.x * .78f, g.y * .75f, g.z * .68f);
            quad(f.fx, r - x - y, r + x - y, r + x + y, r - x + y, 2, c, 1);
            for (int k = 0; k < 3; k++) {
                vec3 o = y * (.5f - k * .5f) + norm(cross(x, y)) * .004f;
                quad(f.fx, r + o - x * .8f - y * .12f, r + o + x * .8f - y * .12f, r + o + x * .8f + y * .08f, r + o - x * .8f + y * .08f, 2, c * .35f, 1);
            }
        }
        // up there: a blimp that goes round and round, a plane, and now and then a star that lets go
        {
            float a = t * .012f + l.seed % 7, base = l.start.y + 74;
            vec3 p = V(WORLD * .5f + cosf(a) * WORLD * .27f, base + sinf(t * .21f) * 2, WORLD * .5f + sinf(a) * WORLD * .27f);
            put(f, M_BLIMP, turned(p, a + PI, sinf(t * .17f) * .04f), V(1, 1, 1), MAT_TOY, .06f, 15);
            vec3 r = delta(p, v.cam);
            if (fmodf(t, 1.6f) < .15f) disc(f.fx, v, r - V(0, 5, 0), 2.2f, 0, V(1.5f, .25f, .2f), 0);
            float q = fmodf(t / 46, 1.0f), k = floorf(t / 46), b2 = k * 2.4f;
            vec3 u = V(cosf(b2), 0, sinf(b2)), w = V(-u.z, 0, u.x), s = u * (900 * (q - .5f)) + w * 160 + V(0, 250, 0);
            float blink = fmodf(t, 1.2f) < .12f ? 1.0f : .25f, n = f.air.night;
            disc(f.fx, v, s, 2.2f, 0, V(1.4f, 1.4f, 1.4f) * (blink * (.3f + .7f * n)), 0);
            disc(f.fx, v, s + w * 6, 1.8f, 0, V(1.2f, .15f, .12f) * (.3f + .7f * n), 0);
            disc(f.fx, v, s - w * 6, 1.8f, 0, V(.12f, 1.0f, .25f) * (.3f + .7f * n), 0);
            float st = fmodf(t, 13.0f);
            int si = (int)(t / 13);
            if (st < .8f && n > .5f && rain < .3f) {
                float ya = h01(si, 21) * 6.28f, pi_ = .45f + h01(si, 22) * .5f;
                vec3 o = dirFrom(ya, pi_) * 500, d = norm(V(cosf(ya), -.45f, sinf(ya)));
                line(f.fx, o + d * (st * 260 - 60), o + d * (st * 260), .1f, 1.5f, V(1.1f, 1.2f, 1.5f) * (sinf(st / .8f * PI) * n), 0, 1);
            }
        }
        if (rain > .05f)
            for (int i = 0; i < (int)(420 * rain); i++) {
                const float R = 22, HH = 14;
                vec3 r = V(wrapB(h01(i, 1) * R - v.cam.x + t * 2, R), wrapB(h01(i, 3) * HH - v.cam.y - t * 17, HH), wrapB(h01(i, 2) * R - v.cam.z + t, R));
                if (v.cam.y + r.y < l.ground(v.cam.x + r.x, v.cam.z + r.z)) continue;
                line(f.fx, r, r + V(-.05f, .55f, -.03f), .008f, .008f, V(.30f, .34f, .42f) * .5f, .18f, 1);
            }
    }
};
