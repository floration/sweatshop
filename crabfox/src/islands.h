// islands.h - goochie: a theme of its own for every level on the desert, snow, city, cloud and space islands.
// Each has its own ground, scenery (every prop comes in several variations), mist / rays / particles and its own sky.
// Two things run through a whole island: the sky moves on from level to level (dawn to dusk, calm to storm...), and the
// island's landmark from the world map (pyramids, snowy peak, tower, cloud castle, rocket and ringed planet) starts out as
// a small flat shape on the horizon and grows closer, level by level and also while you fly a level.
// Game::look 8.. picks one: look = ISL_LOOK0 + its place in ISL. The skies are in shaders\skies.glsl (skyKind = look - 2).
#pragma once
#include "jungle.h"

struct IslLook {
    const char* file; const char* theme; const char* slug; int biome, step, steps;   // biome: world.h's order (2 desert .. 6 space). step: which level of the island's run
    vec3 fogA, topA, fogB, topB;   // the sky's colours as the level starts and as it ends
    float fogD, amb, dim, stars, cool;   // dim: how much weaker the main light is (night)
    const char* sub;
};
static const int ISL_LOOK0 = 8, ISL_N = 22;
static const IslLook ISL[ISL_N] = {
    // the desert: from first light to a sandstorm at nightfall
    { "desert_1", "DUNE SHORE", "duneshore", 2, 0, 5, { .97f, .70f, .60f }, { .34f, .46f, .74f }, { .99f, .82f, .66f }, { .36f, .56f, .84f }, 320, .42f, .12f, .5f, 0, "first light where the dunes meet the sea" },
    { "desert_2", "CACTUS RUN", "cactus", 2, 1, 5, { .95f, .88f, .74f }, { .10f, .38f, .78f }, { .97f, .86f, .66f }, { .14f, .42f, .78f }, 330, .46f, 0, 0, 0, "red mesas and cacti under a high noon sky" },
    { "desert_3", "OASIS", "oasis", 2, 2, 5, { 1.0f, .80f, .46f }, { .36f, .56f, .72f }, { 1.0f, .70f, .36f }, { .38f, .46f, .66f }, 270, .44f, .06f, 0, 0, "palms, tents and lotus pools in the golden hour" },
    { "desert_4", "SUN TEMPLE", "suntemple", 2, 3, 5, { .98f, .46f, .18f }, { .46f, .14f, .22f }, { .84f, .30f, .16f }, { .30f, .08f, .22f }, 260, .38f, .22f, 0, 0, "an avenue of crab sphinxes at blazing dusk" },
    { "desert_boss", "SAND WYRM", "wyrm", 2, 4, 5, { .52f, .27f, .16f }, { .20f, .09f, .22f }, { .40f, .19f, .14f }, { .11f, .05f, .17f }, 190, .34f, .35f, .4f, 0, "giant bones and a wall of sand at nightfall" },
    // the snow: a pale morning, snow clouds, dusk, the aurora, then a blizzard by moonlight
    { "snow_1", "ICE FLOE", "icefloe", 3, 0, 5, { .88f, .80f, .74f }, { .40f, .64f, .86f }, { .80f, .84f, .88f }, { .38f, .60f, .86f }, 310, .44f, .10f, 0, .25f, "drifting ice under a cold morning sun" },
    { "snow_2", "FROST PASS", "frostpass", 3, 1, 5, { .74f, .80f, .87f }, { .54f, .61f, .71f }, { .68f, .72f, .82f }, { .46f, .51f, .64f }, 235, .44f, .22f, 0, .4f, "a rope bridge pass in falling snow" },
    { "snow_3", "IGLOO TOWN", "iglootown", 3, 2, 5, { .56f, .48f, .70f }, { .15f, .18f, .44f }, { .36f, .36f, .62f }, { .07f, .10f, .32f }, 260, .32f, .45f, .8f, .55f, "lamps coming on in the snow at dusk" },
    { "snow_4", "AURORA PEAK", "aurora", 3, 3, 5, { .05f, .16f, .24f }, { .008f, .02f, .09f }, { .05f, .13f, .26f }, { .015f, .01f, .10f }, 290, .26f, .58f, 1, 1, "a knife-edge ridge over the clouds, the sky on fire" },
    { "snow_boss", "YETI GLACIER", "glacier", 3, 4, 5, { .36f, .45f, .59f }, { .07f, .10f, .22f }, { .28f, .36f, .52f }, { .04f, .06f, .16f }, 165, .30f, .42f, .3f, .8f, "blue ice walls in a moonlit blizzard" },
    // the city: foggy morning, neon rain, down into the subway, out on the roofs at night
    { "city_1", "HARBOUR DOCKS", "docks", 4, 0, 4, { .74f, .72f, .70f }, { .46f, .56f, .68f }, { .82f, .74f, .66f }, { .46f, .56f, .70f }, 200, .44f, .18f, 0, .1f, "cranes and containers in the morning sea fog" },
    { "city_2", "NEON STREET", "neon", 4, 1, 4, { .30f, .11f, .34f }, { .06f, .04f, .15f }, { .20f, .09f, .36f }, { .04f, .03f, .13f }, 210, .26f, .58f, 0, .4f, "signs and puddles on a rainy evening" },
    { "city_3", "SUBWAY", "subway", 4, 2, 4, { .045f, .05f, .06f }, { .03f, .03f, .04f }, { .06f, .045f, .07f }, { .03f, .03f, .05f }, 170, .30f, .55f, 0, .15f, "down the tracks, station after station" },
    { "city_boss", "ROOFTOPS", "rooftops", 4, 3, 4, { .34f, .19f, .20f }, { .02f, .03f, .11f }, { .22f, .13f, .22f }, { .01f, .015f, .07f }, 290, .26f, .55f, .55f, .5f, "over the roofs, searchlights in the sky" },
    // the clouds: pearly mist, a washed blue noon, the thunderhead, then the storm breaking round the castle
    { "cloud_1", "MIST GATE", "mistgate", 5, 0, 4, { .84f, .77f, .80f }, { .66f, .73f, .88f }, { .80f, .75f, .86f }, { .56f, .66f, .90f }, 245, .40f, .20f, 0, 0, "marble arches in a sea of pearl" },
    { "cloud_2", "RAINBOW RISE", "rainbow", 5, 1, 4, { .88f, .72f, .82f }, { .24f, .54f, .93f }, { .74f, .78f, .92f }, { .18f, .46f, .90f }, 320, .42f, .10f, 0, 0, "balloons and floating isles after the rain" },
    { "cloud_3", "THUNDERHEAD", "thunder", 5, 2, 4, { .27f, .34f, .38f }, { .09f, .12f, .18f }, { .19f, .24f, .31f }, { .05f, .06f, .12f }, 200, .30f, .45f, 0, .5f, "between black cloud towers full of lightning" },
    { "cloud_boss", "STORM CASTLE", "castle", 5, 3, 4, { .58f, .34f, .52f }, { .17f, .11f, .36f }, { .80f, .46f, .42f }, { .22f, .12f, .38f }, 240, .34f, .30f, .2f, .2f, "battlements round the eye of the storm" },
    // space: the last of the air, the moon, a nebula, and out to the planet's rings
    { "space_1", "LAUNCH PAD", "launchpad", 6, 0, 4, { .86f, .50f, .34f }, { .015f, .02f, .10f }, { .46f, .36f, .52f }, { .008f, .008f, .05f }, 290, .32f, .30f, 1, .2f, "rockets steaming at the edge of the air" },
    { "space_2", "MOON CRATERS", "moon", 6, 1, 4, { .045f, .045f, .07f }, { .004f, .004f, .012f }, { .03f, .035f, .07f }, { .002f, .002f, .01f }, 330, .20f, .02f, 1, .1f, "grey dust, black sky, a blue world rising" },
    { "space_3", "STAR FIELD", "starfield", 6, 2, 4, { .10f, .04f, .20f }, { .01f, .01f, .05f }, { .05f, .07f, .20f }, { .01f, .01f, .05f }, 280, .32f, .15f, 1, .2f, "a river of stardust through the asteroids" },
    { "space_boss", "COSMIC RINGS", "rings", 6, 3, 4, { .14f, .06f, .05f }, { .015f, .005f, .02f }, { .20f, .07f, .06f }, { .02f, .005f, .02f }, 290, .30f, .15f, 1, 0, "skimming a planet's rings under an exploded star" },
};
static int islLookFor(const char* file) { for (int i = 0; i < ISL_N; i++) if (!strcmp(ISL[i].file, file)) return ISL_LOOK0 + i; return 0; }
// how near the island's landmark is: 0 at the start of its first level .. 1 at the end of its last
static float islNear(int look, float prog) { const IslLook& I = ISL[look - ISL_LOOK0]; return clampf((I.step + prog) / I.steps, 0, 1); }
// lightning: a double flicker every few seconds (the sky and the scenery share it)
static float iFlash(float t) { float p = fmodf(t, 5.3f); return p < .5f ? ((p < .09f || (p > .17f && p < .27f)) ? 1.0f : .35f) * (1 - p) : 0; }

static void islandLookSky(FrameDesc& F, int look, float prog, float t) {
    const IslLook& I = ISL[look - ISL_LOOK0]; float u = smooth(0, 1, prog);
    F.uw = 0; F.dark = 0; F.vd = 0; F.cloudy = 0; F.cloudTint = 0; F.storm = 0; F.moon = 0;
    F.fogCol = mix(I.fogA, I.fogB, u); F.skyTop = mix(I.topA, I.topB, u); F.fogD = I.fogD; F.amb = I.amb; F.dim = I.dim; F.stars = I.stars; F.cool = I.cool; F.skyKind = (float)(look - 2);
    bool storm = look == ISL_LOOK0 + 4 || look == ISL_LOOK0 + 16 || look == ISL_LOOK0 + 17; F.bolt = storm ? iFlash(t) * (look == ISL_LOOK0 + 17 ? .55f : 1.0f) : 0; F.amb += F.bolt * .22f;
}

// ---------------------------------------------------------------- the pieces every island is built from
#define ISL_VARS std::vector<Vtx>& o = F.dyn; std::vector<Vtx>& g = F.glow; const float SY = SEA_Y, t = L.time, scroll = L.scroll; const vec3 cam = L.cam; (void)o; (void)g; (void)t; (void)scroll; (void)cam; (void)k;
static const vec3 WHITE3 = { 1, 1, 1 };
// like jEach, but nothing past `far_`, where it would only be fog
template<class FN> static void iEach(const JLook& L, float S, float far_, FN fn) {
    int k0 = (int)ceilf((far_ - L.scroll) / S), k1 = (int)ceilf((L.cam.z + 10 - L.scroll) / S);
    for (int k = k0; k <= k1; k++) fn(k, k * S + L.scroll);
}
static void iQ(std::vector<Vtx>& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m = M_LIT) { vtxN(o, a, n, col, m); vtxN(o, b, n, col, m); vtxN(o, c, n, col, m); vtxN(o, a, n, col, m); vtxN(o, c, n, col, m); vtxN(o, d, n, col, m); }
// a crisp flat-sided box (box() rounds its corners off); `top` colours the lid. No back: the camera never sees it
static void iBox(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 h, vec3 col, vec3 top, int m = M_LIT) {
    vec3 p[8]; for (int i = 0; i < 8; i++) p[i] = x(V(c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)));
    vec3 X = norm(x.X), Y = norm(x.Y), Z = norm(x.Z);
    iQ(o, p[4], p[5], p[7], p[6], Z, col, m); iQ(o, p[2], p[3], p[7], p[6], Y, top, m); iQ(o, p[0], p[2], p[6], p[4], X * -1.0f, col, m); iQ(o, p[1], p[3], p[7], p[5], X, col, m); iQ(o, p[0], p[1], p[5], p[4], Y * -1.0f, col * .7f, m);
}
static void iBox(std::vector<Vtx>& o, vec3 c, vec3 h, vec3 col, int m = M_LIT) { iBox(o, JI, c, h, col, col, m); }
static void iBox(std::vector<Vtx>& o, vec3 c, vec3 h, vec3 col, vec3 top, int m = M_LIT) { iBox(o, JI, c, h, col, top, m); }
static void iBox(std::vector<Vtx>& o, const Xf& x, vec3 c, vec3 h, vec3 col, int m = M_LIT) { iBox(o, x, c, h, col, col, m); }
// a round bar from a to b, r0 thick at a and r1 at b (0: a cone)
static void iTube(std::vector<Vtx>& o, vec3 a, vec3 b, float r0, float r1, int n, vec3 col, int m = M_LIT, bool cap = true, vec3 capc = V(-1, 0, 0)) {
    vec3 d = b - a; float ln = tmax(.01f, len(d)); d = d * (1 / ln); vec3 U = norm(cross(d, fabsf(d.y) < .9f ? V(0, 1, 0) : V(1, 0, 0))), W = cross(d, U); float sl = (r0 - r1) / ln; if (capc.x < 0) capc = col;
    vec3 e0 = U, n0 = norm(e0 + d * sl);
    for (int i = 1; i <= n; i++) { float an = 2 * PI * i / n; vec3 e1 = U * cosf(an) + W * sinf(an), n1 = norm(e1 + d * sl);
        vtxN(o, a + e0 * r0, n0, col, m); vtxN(o, a + e1 * r0, n1, col, m); vtxN(o, b + e1 * r1, n1, col, m);
        if (r1 > .01f) { vtxN(o, a + e0 * r0, n0, col, m); vtxN(o, b + e1 * r1, n1, col, m); vtxN(o, b + e0 * r1, n0, col, m);
            if (cap) { vtxN(o, b, d, capc, m); vtxN(o, b + e0 * r1, d, capc, m); vtxN(o, b + e1 * r1, d, capc, m); } }
        e0 = e1; n0 = n1; }
}
// a rough rock: a ball knocked out of shape, flat facets, each its own shade; capc (snow, sand, moss) lies on the parts facing up
static void iRock(std::vector<Vtx>& o, vec3 b, vec3 r, u32 seed, vec3 col, vec3 capc, float capk, int nu = 7, int nv = 5, float spin = 0) {
    vec3 P[2][13]; nu = tmin(nu, 12);
    for (int j = 0; j <= nv; j++) { vec3* q = P[j & 1]; float th = PI * j / nv;
        for (int i = 0; i <= nu; i++) { int ii = j == 0 || j == nv ? 0 : i % nu; float ph = 2 * PI * i / nu + j * .35f + spin, w = .72f + .52f * hashf((int)(seed & 0xffff) + ii * 131, j, seed); q[i] = b + V(sinf(th) * cosf(ph) * r.x, cosf(th) * r.y, sinf(th) * sinf(ph) * r.z) * w; }
        if (!j) continue; vec3* u = P[(j - 1) & 1];
        for (int i = 0; i < nu; i++) { vec3 T[2][3] = { { u[i], q[i], q[i + 1] }, { u[i], q[i + 1], u[i + 1] } };
            for (int s = 0; s < 2; s++) { if ((s == 1 && j == 1) || (s == 0 && j == nv)) continue; vec3 n = norm(cross(T[s][1] - T[s][0], T[s][2] - T[s][0])); if (dot(n, (T[s][0] + T[s][1] + T[s][2]) * (1 / 3.0f) - b) < 0) n = n * -1.0f;
                vec3 c = mix(col * (.82f + .32f * hashf(i, j * 2 + s, seed + 5)), capc, capk * smooth(.35f, .7f, n.y)); for (int v = 0; v < 3; v++) vtxN(o, T[s][v], n, c, M_LIT); } } }
}
static void iGlow(std::vector<Vtx>& g, vec3 p, float s, vec3 c, float a) { sprite(g, p, s, G_SOFT, c, a); }
// columns for a ground: nf even steps over the middle +-flat, then no steps a side spreading out to `out`
static int iCols(float* X, float flat, int nf, float out, int no) {
    int n = 0; for (int i = no; i >= 1; i--) { float u = i / (float)no; X[n++] = -(flat + (out - flat) * u * (.35f + .65f * u)); }
    for (int i = 0; i <= nf; i++) X[n++] = -flat + 2 * flat * i / nf; for (int i = 1; i <= no; i++) { float u = i / (float)no; X[n++] = flat + (out - flat) * u * (.35f + .65f * u); } return n;
}
// a patch of relief standing on its own (mountains): c the middle of its foot, hf(x, z) height, cf(x, z, y, steepness) colour
template<class HF, class CF> static void iRange(std::vector<Vtx>& o, vec3 c, float hw, float hd, int nx, int nz, HF hf, CF cf) {
    static std::vector<JV> v; v.resize((nx + 1) * (nz + 1)); float ex = hw / nx, ez = hd / nz;
    for (int j = 0; j <= nz; j++) for (int i = 0; i <= nx; i++) { float x = -hw + 2 * hw * i / nx, z = -hd + 2 * hd * j / nz, y = hf(x, z); JV& q = v[j * (nx + 1) + i];
        q.p = c + V(x, y, z); q.n = norm(V((hf(x - ex, z) - hf(x + ex, z)) / (2 * ex), 1, (hf(x, z - ez) - hf(x, z + ez)) / (2 * ez))); q.c = cf(x, z, y, q.n.y); }
    for (int j = 0; j < nz; j++) for (int i = 0; i < nx; i++) { const JV* a = &v[j * (nx + 1) + i]; const JV* q[6] = { a, a + 1, a + nx + 2, a, a + nx + 2, a + nx + 1 }; for (const JV* p : q) vtxN(o, p->p, p->n, p->c, M_LIT); }
}

// ---- the small effects
// banks of mist lying across the land in layers, drifting; they cover instead of glowing
static void iMist(FrameDesc& F, const JLook& L, float S, int layers, float y0, float dy, float w, vec3 col, float al, int salt, float far_ = -230, float drift = .12f, float xmin = 0) {
    iEach(L, S, far_, [&](int k, float z) { if (z > -4) return; float nk = smooth(-4, -36, z); for (int j = 0; j < layers; j++) { if (jr(k, j, salt) < .25f) continue;
        float x = (jr(k, j, salt + 1) - .5f) * 170 + sinf(L.time * drift + k * 1.7f + j) * 9, hw = w * (.7f + jr(k, j, salt + 2) * .8f), y = SEA_Y + y0 + j * dy + jr(k, j, salt + 3) * dy * .7f; if (fabsf(x) < xmin) x = x < 0 ? -xmin - hw * .4f : xmin + hw * .4f;
        beam(F.glow, V(x - hw, y, z), V(x + hw, y + (jr(k, j, salt + 4) - .5f) * 2, z), 2.4f + jr(k, j, salt + 5) * 2.2f, col * (.95f + .08f * jr(k, j, salt + 6)), al * (1 - j * .2f) * nk, L.cam, G_MIST); } });
}
// slanting shafts of light
static void iShafts(FrameDesc& F, const JLook& L, float S, vec3 col, float al, float xw, float slant, float w, int salt) {
    iEach(L, S, -190, [&](int k, float z) { if (z > -12) return; float x = (jr(k, 0, salt) - .5f) * xw, br = .7f + .3f * sinf(L.time * .6f + k * 2.1f); beam(F.glow, V(x, SEA_Y + 36, z), V(x + slant, SEA_Y, z + 4), w * (.6f + .8f * jr(k, 1, salt)), col, al * br, L.cam, G_SHAFT); });
}
// specks in the air all round, passing with the level: fn(index, z, fade) draws each
template<class FN> static void iField(const JLook& L, int n, float depth, int salt, float spd, FN fn) {
    for (int i = 0; i < n; i++) { float z = L.cam.z - 1 - depth + fmodf(jr(i, 0, salt) * depth + fmodf(L.scroll * spd, depth), depth); fn(i, z, smooth(2, 12, L.cam.z - z) * smooth(depth, depth * .5f, L.cam.z - z)); }
}
// glowing motes (dust, pollen, sparks, fireflies): rise by vy, twinkle; col and col2 taken in turn
static void iMotes(FrameDesc& F, const JLook& L, int n, float xw, float y0, float y1, float depth, vec3 col, vec3 col2, float size, float al, int salt, float vy = .4f, float wander = 1.2f) {
    iField(L, n, depth, salt, 1, [&](int i, float z, float fk) { float H = y1 - y0, y = SEA_Y + y0 + fmodf(jr(i, 1, salt) * H + (vy < 0 ? H * 1000 : 0) + L.time * vy * (.6f + .8f * jr(i, 4, salt)), H), x = (jr(i, 2, salt) - .5f) * xw + sinf(L.time * .6f + i) * wander;
        float tw = .45f + .55f * sinf(L.time * (1 + jr(i, 3, salt) * 2.5f) + i * 1.7f); if (tw <= .05f) return; float ds = 1 + (L.cam.z - z) * .014f; sprite(F.glow, V(x, y, z), size * ds * (.7f + .6f * jr(i, 5, salt)), G_SOFT, i & 1 ? col : col2, al * tw * fk * (.5f + .5f * smooth(4, 13, fabsf(x)))); });
}
// snow, sand, petals, rain: short solid streaks blowing along `vel` (units a second) as well as past you
static void iStreaks(FrameDesc& F, const JLook& L, int n, vec3 vel, float lenk, float w, vec3 col, float al, int salt, float spd = 1.25f, float depth = 100, float sway = 0) {
    vec3 d = norm(V(vel.x, vel.y, tmax(6.0f, vel.z + 14))) * lenk;
    iField(L, n, depth, salt, spd, [&](int i, float z, float fk) { const float H = 34, W2 = 84; float sp = .75f + .5f * jr(i, 3, salt), y = SEA_Y - 1 + fmodf(jr(i, 1, salt) * H + 10000 * H + vel.y * sp * L.time, H), x = L.cam.x - W2 / 2 + fmodf(jr(i, 2, salt) * W2 + 1000 * W2 + vel.x * sp * L.time, W2) + sinf(L.time * 1.7f + i) * sway;
        vec3 p = V(x, y, z); beam(F.glow, p, p + d, w * (.7f + .6f * jr(i, 4, salt)) + (L.cam.z - z) * .0013f, col, al * fk, L.cam, G_SOLIDBEAM); });
}
// a bird: two flapping wings and a body
static void iBird(std::vector<Vtx>& o, vec3 p, vec3 fw, float s, float flap, vec3 col) {
    vec3 sd = norm(V(-fw.z, 0, fw.x)), up = V(0, 1, 0); for (int e = -1; e <= 1; e += 2) { vec3 el = p + sd * (e * .9f * s) + up * (flap * .5f * s), tip = p + sd * (e * 2.1f * s) + up * ((flap * .2f + .1f) * s) - fw * (.4f * s); tri(o, p + fw * (.35f * s), el + fw * (.2f * s), p - fw * (.35f * s), col, M_LIT); tri(o, el + fw * (.2f * s), tip, p - fw * (.35f * s) + (el - p) * .7f, col * .85f, M_LIT); }
    tri(o, p + fw * (.8f * s), p - fw * (.9f * s) + sd * (.2f * s), p - fw * (.9f * s) - sd * (.2f * s), col, M_LIT);
}
static void iFlock(std::vector<Vtx>& o, vec3 c, int n, float rad, float s, float t, vec3 col, u32 seed) {
    for (int i = 0; i < n; i++) { float a = t * (.25f + .1f * hashf(i, 1, seed)) + i * 6.283f / n + seed, r = rad * (.5f + hashf(i, 2, seed) * .7f); vec3 p = c + V(cosf(a) * r, sinf(t * .6f + i) * rad * .12f + i % 3 * s, sinf(a) * r * .5f); float fl = sinf(t * (6 + i % 3) + i * 2) * smooth(-.4f, .4f, sinf(t * .8f + i * 1.9f)); iBird(o, p, V(-sinf(a), 0, cosf(a)), s * (.8f + .4f * hashf(i, 3, seed)), fl, col); }
}
// flames, small: a flickering glow (and a light, near you)
static void iFire(FrameDesc& F, vec3 p, float s, vec3 col, float t, int seed, bool light) {
    float fl = .82f + .18f * sinf(t * 12 + seed * 1.7f) * sinf(t * 7.3f + seed); sprite(F.glow, p, 1.4f * s * fl, G_SOFT, col, .8f); sprite(F.glow, p + V(sinf(t * 9 + seed) * .12f * s, .5f * s, 0), .75f * s * fl, G_SOFT, mix(col, WHITE3, .5f), .8f);
    if (light && p.z > -80 && p.z < 8) jLight(F, p, 17 * s, col * 1.3f);
}
// a rope from a to b sagging by `sag`; fn(u, point) hangs something on it
template<class FN> static void iRope(std::vector<Vtx>& o, vec3 a, vec3 b, float sag, float r, vec3 col, int n, FN fn) {
    vec3 p = a; for (int i = 1; i <= n; i++) { float u = i / (float)n; vec3 q = mix(a, b, u) - V(0, sag * 4 * u * (1 - u), 0); iTube(o, p, q, r, r, 3, col, M_LIT, false); if (i < n) fn(i, q); p = q; }
}
// a curved horn, rib or tentacle: from b along dir, bending toward `to`, tapering
static void iHorn(std::vector<Vtx>& o, vec3 b, vec3 dir, vec3 to, float ln, float r, int seg, vec3 col, vec3 tipc, int n = 6) {
    vec3 p = b; dir = norm(dir); for (int i = 0; i < seg; i++) { float u = (i + 1) / (float)seg; vec3 d = norm(mix(dir, to, u)), q = p + d * (ln / seg); iTube(o, p, q + d * (ln * .02f), r * (1 - (i / (float)seg) * .92f), r * (1 - u * .92f), n, mix(col, tipc, u), M_LIT, false); p = q; }
}
static vec3 iPick(const vec3* c, int n, float h) { return c[tmin(n - 1, (int)(h * n))]; }
// a drifting puff of cloud, several balls; top and belly colours
static void iPuff(std::vector<Vtx>& o, vec3 b, float s, vec3 top, vec3 belly, u32 seed, int n = 4) {
    for (int i = 0; i < n; i++) { float a = i * 2.3f + seed, r = i ? s * (.55f + .4f * hashf(i, 1, seed)) : s; vec3 p = b + V(i ? cosf(a) * s * .95f : 0, i ? -s * .12f + s * .2f * hashf(i, 2, seed) : s * .1f, i ? sinf(a) * s * .5f : 0); ellip(o, JI, p, V(r * 1.15f, r * .78f, r), 8, 5, top, belly); }
}
// pillar rows (the editor's PILLARS) in the island's own material: sandstone, ice, shipping steel, marble, moon rock
static void islPillar(std::vector<Vtx>& o, std::vector<Vtx>& g, int look, vec3 base, float r, u32 seed, bool brk, float flash, float t) {
    int b = ISL[look - ISL_LOOK0].biome - 2; static const vec3 A[5] = { { .82f, .60f, .36f }, { .62f, .80f, .92f }, { .34f, .40f, .46f }, { .90f, .88f, .94f }, { .46f, .43f, .54f } }, B[5] = { { .70f, .46f, .26f }, { .44f, .66f, .86f }, { .66f, .30f, .16f }, { .74f, .72f, .86f }, { .34f, .32f, .42f } };
    float y = base.y; for (int i = 0; y < base.y + PILLAR_TOP && i < 16; i++) { float hh = 2.6f + hashf(seed, i, 7) * 3, w = r * (.76f + hashf(seed, i, 9) * .16f); vec3 c = flash > 0 ? WHITE3 : (i & 1 ? A[b] : B[b]) * (brk ? .85f : 1.0f); int m = flash > 0 ? M_EMIT : M_LIT;
        if (b == 1 || b == 4) iRock(o, V(base.x, y + hh * .5f, base.z), V(w * 1.15f, hh * .75f, w * 1.1f), seed + i, c, flash > 0 ? c : b == 1 ? V(.95f, .98f, 1) : c * 1.15f, .8f);
        else { Xf x = xfRot(xfAt(V(base.x + (hashf(seed, i, 11) - .5f) * .25f, y + hh * .5f, base.z)), V(0, 1, 0), (hashf(seed, i, 13) - .5f) * (b == 2 ? .1f : .5f)); iBox(o, x, V(0, 0, 0), V(w, hh * .48f, w * .9f), c, c * 1.1f, m); }
        y += hh * .95f; }
    if (brk) for (int i = 0; i < 4; i++) sprite(g, V(base.x + (hashf(seed, i, 31) - .5f) * r, base.y + 3 + i * 4.5f, base.z + r), .8f, G_SOFT, V(1, .55f, .15f), .45f + .3f * sinf(t * 5 + i));   // cracks glowing: this one breaks
}

#include "isl_landmarks.h"
#include "isl_desert.h"
#include "isl_snow.h"
#include "isl_city.h"
#include "isl_cloud.h"
#include "isl_space.h"

static void drawIslandLook(FrameDesc& F, int look, float scroll, float time, vec3 cam, float prog) {
    JLook L = { scroll, time, cam }; int i = look - ISL_LOOK0; if (i < 0 || i >= ISL_N) return; float k = islNear(look, prog);
    typedef void (*Fn)(FrameDesc&, const JLook&, float);
    static const Fn FN[ISL_N] = { isDuneShore, isCactusRun, isOasis, isSunTemple, isSandWyrm, isIceFloe, isFrostPass, isIglooTown, isAuroraPeak, isGlacier, isDocks, isNeonStreet, isSubway, isRooftops,
        isMistGate, isRainbowRise, isThunderhead, isStormCastle, isLaunchPad, isMoonCraters, isStarField, isCosmicRings };
    FN[i](F, L, k);
}
