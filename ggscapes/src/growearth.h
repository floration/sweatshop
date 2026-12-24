// growearth.h - the Earth, 1 to 100,000: 127.42 m across. Included by growdeep.h, inside its namespace. Land, sea floor, clouds and lights are
// the measured maps in earth.h; it is a little flat at the poles, as the real one is. The triangles carry the shape and a rough color for
// blocks and .glb files. On the card mesh.frag draws the surface from the maps themselves, 10 km (here 10 cm) to a point.
#pragma once

enum { K_EARTH = 44 }; // its place among the kinds
enum { EA_SHOW, EA_BIG, EA_TALL, EA_CLOUDS, EA_LIGHTS, EA_LINES, EA_TILT, EA_STAND, EA_SCALE };
static const char* const SCALES[] = { "1 to 100,000", "1 to 1,000" };
static const char* const EARTHS[] = { "as it is", "without its water", "cut open" };
static const Knob EARTH[] = {
    { "show it", 0, 2, 1, 0, EARTHS },
    { "times as big (1 is 1 to 100,000)", .002f, 2, .001f, 0, 0 },
    { "mountains, times as high", 1, 40, .5f, 0, 0 },
    { "clouds", 0, 1, .01f, "on it", 0 },
    { "lights on its night side", 0, 1, 1, 0, NOYES },
    { "map lines", 0, 1, 1, 0, NOYES },
    { "tilted as it really is", 0, 1, 1, "how it stands", NOYES },
    { "on a stand", 0, 1, 1, 0, NOYES },
    { "scale", 0, 1, 1, 0, SCALES }, // at 1 to 1,000 it is drawn by planet.h: the triangles made here are only for files
};
static const float EARTH_R = 63.71f, EARTH_WIDE = 6378.137f / 6371, EARTH_FLAT = 6356.752f / 6371, EARTH_TILT = 23.44f * PI / 180;
static const float EARTH_TURN = .534f; // so that the Americas look at whoever opens it. The same number is in mesh.frag
struct EarthIs { // what the shader has to know
    int code;    // 8, + 1 without water, + 2 lights, + 4 map lines, + 8 tilted
    float mid;   // how high its middle is over the ground
    bool big;    // 1 to 1,000
};
static bool earthBig(const Made& q) { return q.v[EA_SCALE] > .5f; }
static Made earthOf(Made q) { // that one has one size, no stand and is never cut open: what planet.h draws is always all of it
    if (earthBig(q)) q.v[EA_BIG] = 1, q.v[EA_STAND] = 0, q.v[EA_SHOW] = (int)q.v[EA_SHOW] == 1 ? 1.0f : 0.0f;
    return q;
}
static float earthR(const Made& q) { return EARTH_R * q.v[EA_BIG] * (earthBig(q) ? 100 : 1); }
static EarthIs earthIs(const Made& q0) {
    const Made q = earthOf(q0);
    const float R = earthR(q);
    EarthIs e = { 8 + ((int)q.v[EA_SHOW] == 1 ? 1 : 0) + (q.v[EA_LIGHTS] > .5f ? 2 : 0) + (q.v[EA_LINES] > .5f ? 4 : 0) + (q.v[EA_TILT] > .5f ? 8 : 0), R * (q.v[EA_STAND] > .5f ? 1.36f : EARTH_FLAT), earthBig(q) };
    return e;
}
static u8 earthByte(const Made& q) { // clouds and mountains in one number, for each corner. 255 is for what is not the surface
    const int c = (int)(clampf(q.v[EA_CLOUDS], 0, 1) * 7 + .5f), t = (int)(log2f(tmax(1.0f, q.v[EA_TALL])) * 5.6f + .5f);
    return (u8)(c * 31 + tmin(t, 30));
}
static void earthUv(vec3 d, float& u, float& v) { // d: from the middle, y to the north pole
    u = (atan2f(-d.z, d.x) + EARTH_TURN) / (2 * PI) + .5f;
    u -= floorf(u);
    v = .5f - asinf(clampf(d.y, -1, 1)) / PI;
}
static vec3 earthDir(float lat, float lon) { // the other way, from degrees
    const float a = lon * PI / 180 - EARTH_TURN, b = lat * PI / 180;
    return V(cosf(b) * cosf(a), sinf(b), -cosf(b) * sinf(a));
}
template <class T> static float earthTap(const std::vector<T>& p, int w, int h, int ch, float u, float v) {
    const float x = u * w - .5f, y = clampf(v * h - .5f, 0, h - 1.001f);
    const int i = (int)floorf(x), j = (int)y, a = ((i % w) + w) % w, b = (a + 1) % w, k = tmin(j + 1, h - 1);
    const float fx = x - i, fy = y - j;
    return lerpf(lerpf(p[((size_t)j * w + a) * 4 + ch], p[((size_t)j * w + b) * 4 + ch], fx), lerpf(p[((size_t)k * w + a) * 4 + ch], p[((size_t)k * w + b) * 4 + ch], fx), fy) * (sizeof(T) == 2 ? 1 / 256.0f : 1.0f);
}
static float earthHigh(vec3 d) { // kilometers over the sea
    const EarthMaps& m = earthMaps();
    float u, v;
    earthUv(d, u, v);
    return earthKm(earthTap(m.lay, m.w2, m.h2, 0, u, v));
}
static vec3 earthColor(vec3 d, bool dry, float clouds) { // the same as in mesh.frag, roughly
    const EarthMaps& m = earthMaps();
    float u, v;
    earthUv(d, u, v);
    const float km = earthKm(earthTap(m.lay, m.w2, m.h2, 0, u, v)), wet = earthTap(m.look, m.w, m.h, 3, u, v) / 255, cl = earthTap(m.lay, m.w2, m.h2, 1, u, v) / 255 * clouds;
    vec3 c = V(earthTap(m.look, m.w, m.h, 0, u, v), earthTap(m.look, m.w, m.h, 1, u, v), earthTap(m.look, m.w, m.h, 2, u, v)) * (1 / 255.0f);
    const float deep = tmax(0.0f, -km);
    if (dry) c = mix(c, mix(V(.74f, .68f, .55f), V(.20f, .23f, .30f), clampf(deep / 7, 0, 1)), wet);
    else c = mix(c, mix(V(.12f, .40f, .54f), V(.03f, .12f, .29f), 1 - expf(-deep / 1.1f)), wet);
    return mix(c, V(.95f, .96f, .98f), cl);
}
static void earth(const Made& q0, Mold& m, bool fine) {
    const Made q = earthOf(q0);
    const float R = earthR(q), tall = q.v[EA_TALL], clouds = q.v[EA_CLOUDS];
    const bool dry = (int)q.v[EA_SHOW] == 1, open = (int)q.v[EA_SHOW] == 2, tilt = q.v[EA_TILT] > .5f;
    const float mid = earthIs(q).mid, ct = tilt ? cosf(EARTH_TILT) : 1, st = tilt ? sinf(EARTH_TILT) : 0;
    const u8 tag = earthByte(q);
    auto turn = [&](vec3 p) { return V(p.x * ct + p.y * st, p.y * ct - p.x * st, p.z); }; // the north pole leans over to +x
    auto stand = [&](vec3 p) { return turn(p) + V(0, mid, 0); };
    auto oval = [&](vec3 d, float r) { return V(d.x * EARTH_WIDE, d.y * EARTH_FLAT, d.z * EARTH_WIDE) * r; };
    auto top = [&](vec3 d) {
        const float km = earthHigh(d);
        return R * (1 + (dry ? km : tmax(km, 0.0f)) * tall / 6371);
    };
    auto put = [&](vec3 p, vec3 n, vec3 c, u8 a, bool glow) {
        Vtx t = { { p.x, p.y, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), (int8_t)(glow ? 127 : 0) }, { (u8)(clampf(c.x, 0, 1) * 255), (u8)(clampf(c.y, 0, 1) * 255), (u8)(clampf(c.z, 0, 1) * 255), a } };
        m.v.push_back(t);
    };
    static const vec3 A[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    static const vec3 B[6] = { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 0, 1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 } };
    auto dirAt = [&](int f, float a, float b) { return norm(A[f] + B[f] * tanf(a * PI / 4) + cross(A[f], B[f]) * tanf(b * PI / 4)); };
    auto gone = [](vec3 d) { return d.x < 0 && d.y > 0 && d.z > 0; }; // the eighth that is cut out: it faces whoever opens it
    // the surface: a cube blown up into a ball, so that no part of it has much smaller triangles than another
    const int N = fine ? 128 : 24, G = N + 1;
    if (fine) m.v.reserve((size_t)N * N * 36 + 40000);
    std::vector<vec3> d(G * G), p(G * G), n(G * G), c(G * G);
    for (int f = 0; f < 6; f++) {
        for (int j = 0; j < G; j++)
            for (int i = 0; i < G; i++) {
                const int k = j * G + i;
                d[k] = dirAt(f, 2.0f * i / N - 1, 2.0f * j / N - 1);
                p[k] = oval(d[k], top(d[k]));
                c[k] = earthColor(d[k], dry, clouds);
            }
        for (int j = 0; j < G; j++)
            for (int i = 0; i < G; i++) {
                const vec3 a = p[j * G + tmin(i + 1, N)] - p[j * G + tmax(i - 1, 0)], b = p[tmin(j + 1, N) * G + i] - p[tmax(j - 1, 0) * G + i];
                vec3 k = norm(cross(a, b));
                n[j * G + i] = turn(dot(k, d[j * G + i]) < 0 ? -k : k);
            }
        for (int j = 0; j < N; j++)
            for (int i = 0; i < N; i++) {
                const int q4[4] = { j * G + i, j * G + i + 1, (j + 1) * G + i + 1, (j + 1) * G + i }, ix[6] = { 0, 1, 2, 0, 2, 3 };
                if (open && gone(d[q4[0]] + d[q4[2]])) continue;
                const bool flip = dot(cross(p[q4[1]] - p[q4[0]], p[q4[2]] - p[q4[0]]), d[q4[0]]) < 0;
                for (int k = 0; k < 6; k++) {
                    const int w = q4[ix[flip ? 5 - k : k]];
                    put(stand(p[w]), n[w], c[w], tag, false);
                }
            }
    }
    if (open) { // what is inside, at its true depth: 35 km of crust, the mantle down to 2,890, the liquid core to 5,150, the solid one in the middle
        struct Layer {
            float in, out; // km from the middle. out 0: up to the ground
            vec3 a, b;
            bool hot;
        };
        static const Layer L[] = {
            { 1221.5f, 2300, { 1, .80f, .36f }, { 1, .68f, .22f }, true },         { 2300, 3480, { 1, .68f, .22f }, { .98f, .52f, .12f }, true },
            { 3480, 4600, { .80f, .27f, .10f }, { .70f, .22f, .10f }, false },     { 4600, 5711, { .70f, .22f, .10f }, { .60f, .18f, .10f }, false },
            { 5711, 5961, { .68f, .33f, .16f }, { .64f, .31f, .16f }, false },     { 5961, 6336, { .52f, .20f, .13f }, { .44f, .19f, .14f }, false },
            { 6336, 0, { .50f, .42f, .33f }, { .56f, .49f, .39f }, false },
        };
        static const vec3 P[3][3] = { { { 0, 1, 0 }, { 0, 0, 1 }, { -1, 0, 0 } }, { { -1, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 } }, { { -1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } } }; // from, to, which way it looks
        for (auto& w : P)
            for (int i = 0; i < N; i++) {
                const float a0 = i * PI / 2 / N, a1 = (i + 1) * PI / 2 / N;
                const vec3 e0 = w[0] * cosf(a0) + w[1] * sinf(a0), e1 = w[0] * cosf(a1) + w[1] * sinf(a1), nn = turn(w[2]);
                for (const Layer& l : L) {
                    const vec3 q[4] = { oval(e0, R * l.in / 6371), oval(e1, R * l.in / 6371), oval(e1, l.out > 0 ? R * l.out / 6371 : top(e1)), oval(e0, l.out > 0 ? R * l.out / 6371 : top(e0)) };
                    const int ix[6] = { 0, 1, 2, 0, 2, 3 };
                    const bool flip = dot(cross(q[1] - q[0], q[2] - q[0]), w[2]) < 0;
                    for (int k = 0; k < 6; k++) {
                        const int o = ix[flip ? 5 - k : k];
                        put(stand(q[o]), nn, o < 2 ? l.a : l.b, 255, l.hot);
                    }
                }
            }
        const int C = fine ? 24 : 8;
        for (int f = 0; f < 6; f++) // the solid core stands out whole
            for (int j = 0; j < C; j++)
                for (int i = 0; i < C; i++) {
                    vec3 q[4];
                    for (int k = 0; k < 4; k++) q[k] = dirAt(f, 2.0f * (i + (k == 1 || k == 2)) / C - 1, 2.0f * (j + (k > 1)) / C - 1);
                    if (!gone(q[0] + q[2])) continue;
                    const int ix[6] = { 0, 1, 2, 0, 2, 3 };
                    const bool flip = dot(cross(q[1] - q[0], q[2] - q[0]), q[0]) < 0;
                    for (int k = 0; k < 6; k++) {
                        const vec3 e = q[ix[flip ? 5 - k : k]];
                        put(stand(e * (R * 1221.5f / 6371)), turn(e), mix(V(1, .90f, .58f), V(1, .97f, .84f), clampf(.5f + .5f * dot(e, V(-.5f, .62f, .6f)), 0, 1)), 255, true);
                    }
                }
    }
    if (q.v[EA_STAND] > .5f) { // a bow from pole to pole, a stem, a foot
        const bool kept = m.keep;
        m.keep = true;
        const vec3 brass = q.c[1], wood = q.c[0];
        const int seg = fine ? 48 : 12, ring = fine ? 10 : 5;
        const float r = R * 1.09f, t = R * .028f;
        for (int i = 0; i < seg; i++) {
            const float a = PI * i / seg, b = PI * (i + 1) / seg;
            m.tube(stand(V(sinf(a), cosf(a), 0) * r), stand(V(sinf(b), cosf(b), 0) * r), t, t, ring, brass, i == 0 || i == seg - 1);
        }
        for (float s : { -1.0f, 1.0f }) m.tube(stand(V(0, s * R * .97f, 0)), stand(V(0, s * R * 1.13f, 0)), t * .8f, t * .8f, ring, brass * .9f);
        const float low = mid - r;
        m.tube(V(0, R * .10f, 0), V(0, low, 0), R * .07f, R * .045f, ring * 2, brass);
        m.tube(V(0, 0, 0), V(0, R * .06f, 0), R * .52f, R * .50f, fine ? 48 : 12, wood);
        m.tube(V(0, R * .06f, 0), V(0, R * .12f, 0), R * .44f, R * .16f, fine ? 48 : 12, wood * 1.12f);
        m.keep = kept;
    }
}
