// meshes.h - every model in the game, built from code at startup.
#pragma once
#include "world.h"
#include "clay_soldier.inc"

struct Vtx { float p[3]; int8_t n[4]; u8 c[4]; };   // n.w = 127: glowing lens, 24..60: clay.  c.a: body heat, 255 = gun barrel
struct MeshRange { u32 first, count; };

struct MeshBuilder {
    std::vector<Vtx> v; MeshRange range[M_COUNT];
    vec3 col; float heat; bool glow; u32 r;
    MeshBuilder() { col = V(.2f, .2f, .2f); heat = 0; glow = false; r = 1234567; memset(range, 0, sizeof range); }
    void mat(float R, float G, float B, float h = 0) { col = V(R, G, B); heat = h; }
    float rr(float a, float b) { return a + (b - a) * rnd01(r); }

    void tri(vec3 a, vec3 b, vec3 c, vec3 out) {
        vec3 n = norm(cross(b - a, c - a)); if (dot(n, out) < 0) n = -n; vec3 q[3] = { a, b, c };
        for (int i = 0; i < 3; i++) {
            Vtx t; t.p[0] = q[i].x; t.p[1] = q[i].y; t.p[2] = q[i].z;
            t.n[0] = (int8_t)(n.x * 127); t.n[1] = (int8_t)(n.y * 127); t.n[2] = (int8_t)(n.z * 127); t.n[3] = glow ? 127 : 0;
            t.c[0] = (u8)(clampf(col.x, 0, 1) * 255); t.c[1] = (u8)(clampf(col.y, 0, 1) * 255); t.c[2] = (u8)(clampf(col.z, 0, 1) * 255); t.c[3] = (u8)(clampf(heat, 0, 1) * 255); v.push_back(t);
        }
    }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 out) { tri(a, b, c, out); tri(a, c, d, out); }
    // Eight corners: bottom ring then top ring, each (-x-z, +x-z, +x+z, -x+z)
    void hex(const vec3* p) {
        vec3 m = V(0, 0, 0); for (int i = 0; i < 8; i++) m += p[i] * 0.125f;
        static const int f[6][4] = { {0,1,2,3},{4,5,6,7},{0,1,5,4},{1,2,6,5},{2,3,7,6},{3,0,4,7} };
        for (int i = 0; i < 6; i++) { vec3 c = (p[f[i][0]] + p[f[i][1]] + p[f[i][2]] + p[f[i][3]]) * 0.25f; quad(p[f[i][0]], p[f[i][1]], p[f[i][2]], p[f[i][3]], c - m); }
    }
    void box(float x0, float y0, float z0, float x1, float y1, float z1) { vec3 p[8] = { V(x0,y0,z0),V(x1,y0,z0),V(x1,y0,z1),V(x0,y0,z1),V(x0,y1,z0),V(x1,y1,z0),V(x1,y1,z1),V(x0,y1,z1) }; hex(p); }
    // Tapered box: bottom centre a with half sizes (ax,az), top centre b with (bx,bz)
    void taper(vec3 a, float ax, float az, vec3 b, float bx, float bz) {
        vec3 p[8] = { a + V(-ax,0,-az), a + V(ax,0,-az), a + V(ax,0,az), a + V(-ax,0,az), b + V(-bx,0,-bz), b + V(bx,0,-bz), b + V(bx,0,bz), b + V(-bx,0,bz) }; hex(p);
    }
    void cyl(vec3 a, vec3 b, float ra, float rb, int n, bool caps = true) {
        vec3 d = norm(b - a), u = norm(cross(fabsf(d.y) < 0.9f ? V(0, 1, 0) : V(1, 0, 0), d)), w = cross(d, u);
        for (int i = 0; i < n; i++) {
            float t0 = 2 * PI * i / n, t1 = 2 * PI * (i + 1) / n; vec3 o0 = u * cosf(t0) + w * sinf(t0), o1 = u * cosf(t1) + w * sinf(t1);
            quad(a + o0 * ra, a + o1 * ra, b + o1 * rb, b + o0 * rb, o0 + o1);
            if (caps) { tri(a, a + o0 * ra, a + o1 * ra, -d); tri(b, b + o0 * rb, b + o1 * rb, d); }
        }
    }
    void begin(int m) { range[m].first = (u32)v.size(); glow = false; heat = 0; }
    void end(int m) { range[m].count = (u32)v.size() - range[m].first; }

    void branch(vec3 a, vec3 dir, float L, float rad, int depth) {
        vec3 b = a + dir * L; cyl(a, b, rad, rad * 0.62f, depth > 1 ? 5 : 3, false);
        if (depth <= 0) { cyl(b, b + norm(dir + V(rr(-.3f, .3f), .2f, rr(-.3f, .3f))) * (L * 0.6f), rad * 0.6f, 0.004f, 3, false); return; }
        int k = depth == 3 ? 3 : 2;
        for (int i = 0; i < k; i++) {
            vec3 nd = norm(dir * (i == 0 ? 1.4f : 0.75f) + V(rr(-.75f, .75f), rr(0.0f, .45f), rr(-.75f, .75f)));
            branch(i == 0 ? b : a + dir * (L * rr(0.55f, 0.95f)), nd, L * rr(0.55f, 0.78f), rad * (i == 0 ? 0.62f : 0.42f), depth - 1);
        }
    }
    void rock(int seed) {   // a lumpy subdivided octahedron
        r = 991 + seed * 77;
        const int N = 6, K = 8; vec3 p[N + 1][K];
        for (int i = 0; i <= N; i++) for (int j = 0; j < K; j++) {
            float t = PI * i / N, a = 2 * PI * (j + 0.5f * (i & 1)) / K, w = (i == 0 || i == N) ? 1.0f : rr(0.82f, 1.14f);
            p[i][j] = V(sinf(t) * cosf(a) * w, cosf(t) * w * 0.82f, sinf(t) * sinf(a) * w);
        }
        for (int i = 0; i < N; i++) for (int j = 0; j < K; j++) { int k = (j + 1) % K; vec3 c = p[i][j] + p[i + 1][k]; tri(p[i][j], p[i][k], p[i + 1][j], c); tri(p[i][k], p[i + 1][k], p[i + 1][j], c); }
    }

    void build() {
        // --- the hazmat soldier, sculpted in clay by tools/clay_soldier.py: hood, gas mask with two lamps for eyes, tanks, gauntlets, coat tails, first-person arms ---
        for (const int* p : CLAY_PART) {
            begin(p[0]); for (int k = 0; k < p[3]; k++) { const unsigned short* t = CLAY_T[p[2] + k];
                for (int q = 0; q < 3; q++) { const short* s = CLAY_V[p[1] + t[q]]; Vtx o; for (int a = 0; a < 3; a++) { o.p[a] = s[a] * 1e-4f; o.n[a] = (int8_t)s[3 + a]; o.c[a] = (u8)clampf(t[3 + a] * s[6] / 128.0f, 0, 255); } o.n[3] = (int8_t)(24 + t[7] * 36 / 100); o.c[3] = (u8)t[6]; v.push_back(o); } }   // n.w 24..60: clay, dull to shiny
            if (p[0] == M_HEAD) for (int s = -1; s <= 1; s += 2) { glow = true; mat(1, .12f, .08f, .92f); /* the shader knows a lens by this heat */ cyl(V(s * .0415f, .118f, -.155f), V(s * .042f, .118f, -.178f), .0300f, .0262f, 16); glow = false; }   // the lamps
            end(p[0]); }
        {   // gibs: a skull and a long bone, bloodied at the ends. Origin in the middle
            const vec3 bone = V(.60f, .56f, .47f), gore = V(.30f, .03f, .02f);
            begin(M_SKULL); mat(bone.x, bone.y, bone.z, .5f);
            taper(V(0, -.02f, .01f), .085f, .095f, V(0, .09f, .015f), .105f, .115f); taper(V(0, .09f, .015f), .105f, .115f, V(0, .17f, .03f), .06f, .07f);   // the dome
            taper(V(0, -.10f, -.06f), .05f, .03f, V(0, -.02f, -.07f), .075f, .035f);   // the jaw
            mat(.05f, .04f, .04f, .3f); for (int s = -1; s <= 1; s += 2) box(s * .045f - .022f, .015f, -.105f, s * .045f + .022f, .055f, -.085f);   // sockets
            box(-.012f, -.025f, -.10f, .012f, .005f, -.08f);   // the nose
            mat(gore.x, gore.y, gore.z, .9f); taper(V(0, -.12f, .02f), .04f, .04f, V(0, -.06f, .03f), .06f, .06f); end(M_SKULL);
            begin(M_BONE); mat(bone.x, bone.y, bone.z, .45f); cyl(V(0, -.16f, 0), V(0, .16f, 0), .018f, .016f, 5);
            box(-.04f, .14f, -.03f, .04f, .2f, .03f); box(-.035f, -.2f, -.03f, .035f, -.14f, .03f);   // the knuckles
            mat(gore.x, gore.y, gore.z, .9f); box(-.025f, .03f, -.025f, .025f, .09f, .025f); end(M_BONE);
        }

        // --- weapons: origin at the grip, muzzle toward -z ---
        begin(M_RIFLE);
        mat(.115f, .118f, .12f, 0); box(-.024f, -.015f, -.30f, .024f, .065f, .16f);                     // receiver
        mat(.16f, .135f, .10f, 0); taper(V(0, -.15f, .02f), .018f, .026f, V(0, -.01f, -.01f), .02f, .03f);  // grip
        mat(.15f, .13f, .10f, 0); { vec3 p[8] = { V(-.02f,-.085f,.16f), V(.02f,-.085f,.16f), V(.02f,-.13f,.43f), V(-.02f,-.13f,.43f), V(-.02f,.05f,.16f), V(.02f,.05f,.16f), V(.02f,.04f,.43f), V(-.02f,.04f,.43f) }; hex(p); }
        mat(.06f, .06f, .062f, 0); box(-.022f, -.135f, .43f, .022f, .05f, .455f); box(-.017f, -.11f, -.20f, .017f, -.015f, -.10f);
        mat(.19f, .19f, .185f, 0); box(-.027f, -.005f, -.62f, .027f, .058f, -.30f);                    // shroud
        mat(.04f, .04f, .04f, 0); for (int i = 0; i < 6; i++) { float z = -.60f + i * .048f; box(-.029f, .012f, z, .029f, .04f, z + .024f); }
        mat(.13f, .13f, .135f, 1); cyl(V(0, .03f, -.62f), V(0, .03f, -.98f), .013f, .012f, 6); cyl(V(0, .03f, -.95f), V(0, .03f, -1.07f), .024f, .024f, 6);
        mat(.09f, .09f, .095f, 0); box(.024f, .03f, .02f, .075f, .042f, .032f); cyl(V(.075f, .036f, .026f), V(.092f, .030f, .03f), .013f, .013f, 5);
        mat(.10f, .105f, .105f, .02f); box(-.03f, .085f, -.20f, .03f, .155f, .03f); cyl(V(0, .12f, -.20f), V(0, .12f, -.30f), .036f, .044f, 8); cyl(V(0, .12f, .03f), V(0, .12f, .085f), .026f, .030f, 8); box(-.052f, .10f, -.14f, -.03f, .14f, -.06f); box(-.012f, .06f, -.16f, .012f, .09f, -.13f); box(-.012f, .06f, -.03f, .012f, .09f, 0);
        mat(.30f, .10f, .06f, .0f); cyl(V(0, .12f, -.298f), V(0, .12f, -.303f), .038f, .038f, 8);
        mat(.12f, .12f, .12f, 0); cyl(V(-.02f, -.005f, -.56f), V(-.03f, -.03f, -.36f), .006f, .006f, 4); cyl(V(.02f, -.005f, -.56f), V(.03f, -.03f, -.36f), .006f, .006f, 4);
        end(M_RIFLE);
        begin(M_PISTOL);
        // a heavy revolver: long barrel with an underlug, a fat six-shot cylinder, a spur hammer, a wooden grip
        mat(.15f, .15f, .155f, 0); box(-.013f, .005f, -.075f, .013f, .058f, .035f);                                          // frame
        mat(.17f, .17f, .175f, 1); cyl(V(0, .045f, -.075f), V(0, .045f, -.195f), .012f, .012f, 8); box(-.009f, .022f, -.19f, .009f, .036f, -.075f);   // barrel, underlug
        mat(.11f, .11f, .115f, 0); box(-.004f, .056f, -.19f, .004f, .066f, -.075f);                                           // rib
        mat(.13f, .13f, .135f, .3f); cyl(V(0, .033f, -.068f), V(0, .033f, -.002f), .031f, .031f, 6);                          // cylinder
        mat(.05f, .05f, .05f, 0); for (int i = 0; i < 6; i++) { float a = i * PI / 3 + PI / 6; box(-.002f + sinf(a) * .031f, .031f + cosf(a) * .031f - .002f, -.066f, .002f + sinf(a) * .031f, .031f + cosf(a) * .031f + .002f, -.004f); }   // flutes
        mat(.10f, .10f, .10f, 0); box(-.005f, .045f, .028f, .005f, .078f, .045f); box(-.003f, -.03f, -.04f, .003f, -.004f, -.03f); box(-.012f, -.034f, -.045f, .012f, -.03f, .005f);   // hammer, trigger, guard
        { vec3 p[8] = { V(-.016f,-.115f,.03f), V(.016f,-.115f,.03f), V(.016f,-.115f,.085f), V(-.016f,-.115f,.085f), V(-.014f,.008f,-.005f), V(.014f,.008f,-.005f), V(.014f,.008f,.04f), V(-.014f,.008f,.04f) }; mat(.20f, .12f, .065f, 0); hex(p); }   // grip
        mat(.62f, .36f, .12f, 0); box(-.003f, .066f, -.185f, .003f, .074f, -.175f); mat(.07f, .07f, .07f, 0); box(-.008f, .058f, .03f, -.003f, .067f, .036f); box(.003f, .058f, .03f, .008f, .067f, .036f);
        end(M_PISTOL);
        begin(M_SMG);     // a stubby submachine gun: slab receiver, long magazine ahead of the grip, folded wire stock
        mat(.115f, .118f, .122f, 0); box(-.019f, .0f, -.19f, .019f, .066f, .105f);                                           // receiver
        mat(.075f, .077f, .08f, 0); box(-.021f, .005f, -.275f, .021f, .056f, -.17f);                                         // handguard
        mat(.04f, .04f, .04f, 0); for (int i = 0; i < 4; i++) { float z = -.265f + i * .023f; box(-.023f, .02f, z, .023f, .042f, z + .011f); }   // its slots
        mat(.14f, .14f, .145f, 1); cyl(V(0, .036f, -.275f), V(0, .036f, -.335f), .010f, .010f, 6); cyl(V(0, .036f, -.318f), V(0, .036f, -.35f), .015f, .015f, 6);   // barrel, muzzle ring
        { vec3 p[8] = { V(-.011f,-.185f,-.155f), V(.011f,-.185f,-.155f), V(.011f,-.175f,-.115f), V(-.011f,-.175f,-.115f), V(-.012f,.005f,-.13f), V(.012f,.005f,-.13f), V(.012f,.005f,-.082f), V(-.012f,.005f,-.082f) }; mat(.16f, .165f, .17f, 0); hex(p); }   // magazine
        { vec3 p[8] = { V(-.014f,-.11f,.03f), V(.014f,-.11f,.03f), V(.014f,-.11f,.075f), V(-.014f,-.11f,.075f), V(-.014f,.005f,-.008f), V(.014f,.005f,-.008f), V(.014f,.005f,.038f), V(-.014f,.005f,.038f) }; mat(.06f, .06f, .062f, 0); hex(p); }   // grip
        mat(.09f, .09f, .09f, 0); box(-.003f, -.03f, -.04f, .003f, .0f, -.03f); box(-.010f, -.036f, -.055f, .010f, -.031f, .0f);   // trigger, guard
        mat(.15f, .15f, .15f, 0); box(.019f, .04f, -.15f, .034f, .05f, -.135f); box(.019f, .012f, -.05f, .025f, .02f, .10f); box(.019f, .05f, -.05f, .025f, .058f, .10f); box(.017f, -.02f, .095f, .027f, .062f, .107f);   // bolt handle, stock folded along the side
        mat(.05f, .05f, .05f, 0); box(-.008f, .066f, .05f, -.004f, .084f, .06f); box(.004f, .066f, .05f, .008f, .084f, .06f); mat(.62f, .36f, .12f, 0); box(-.002f, .056f, -.262f, .002f, .080f, -.254f);   // sights
        end(M_SMG);

        // --- scenery ---
        for (int i = 0; i < 3; i++) { begin(M_TREE0 + i); r = 4242 + i * 99; mat(.115f, .108f, .10f, 0); cyl(V(0, -.3f, 0), V(.02f, .5f, 0), .26f, .17f, 6, false); branch(V(.02f, .5f, 0), norm(V(rr(-.08f, .08f), 1, rr(-.08f, .08f))), 2.0f, .165f, 3); end(M_TREE0 + i); }
        for (int i = 0; i < 2; i++) { begin(M_ROCK0 + i); mat(.20f, .20f, .195f, 0); rock(i); end(M_ROCK0 + i); }
        for (int i = 0; i < 2; i++) {
            begin(M_REEDS0 + i); r = 5150 + i * 31;
            for (int k = 0; k < 46; k++) {
                float a = rr(0, 2 * PI), d = sqrtf(rr(0, 1)) * 1.15f, x = cosf(a) * d, z = sinf(a) * d, hh = rr(.8f, 2.1f) * (1.15f - d * .4f), w = rr(.012f, .03f), s = rr(.6f, 1.1f); vec3 lean = V(rr(-.12f, .12f), 0, rr(-.12f, .12f)) * hh;
                mat(.135f * s, .128f * s, .10f * s, 0); cyl(V(x, -.9f, z), V(x, hh, z) + lean, w, w * .8f, 3, true);
            }
            end(M_REEDS0 + i);
        }
        begin(M_WALL); r = 808;
        { const int n = 11; float prev = 2.1f; for (int i = 0; i < n; i++) { float x0 = -2.2f + 4.4f * i / n, x1 = x0 + 4.4f / n, t = clampf(prev + rr(-.32f, .22f), 1.35f, 2.3f), s = rr(.85f, 1.05f); if (i == 0 || i == n - 1) t = rr(1.2f, 1.6f); mat(.235f * s, .232f * s, .222f * s, 0); box(x0, -.4f, -.2f, x1, t, .2f); prev = t; }
          mat(.12f, .085f, .065f, 0); for (int i = 0; i < 6; i++) { float x = rr(-2, 2); cyl(V(x, 1.4f, 0), V(x + rr(-.15f, .15f), rr(2.2f, 2.75f), rr(-.1f, .1f)), .012f, .012f, 3); } }
        end(M_WALL);
        begin(M_HEDGE); mat(.165f, .125f, .10f, 0);
        { vec3 d[3] = { norm(V(1, 1, .2f)), norm(V(-1, .9f, .5f)), norm(V(.1f, .9f, -1.2f)) }; for (int i = 0; i < 3; i++) { vec3 u = norm(cross(d[i], V(.3f, .2f, 1))) * .07f, w = norm(cross(d[i], u)) * .07f, a = d[i] * -.95f, b = d[i] * .95f; quad(a - u - w, a + u - w, b + u - w, b - u - w, -w); quad(a - u + w, a + u + w, b + u + w, b - u + w, w); quad(a - w, a + w, b + w, b - w, u); } }
        end(M_HEDGE);
        begin(M_TRUCK);   // burnt-out lorry: nose toward -z
        mat(.15f, .12f, .10f, 0); box(-.95f, .45f, -2.6f, .95f, .62f, 2.6f);
        mat(.175f, .165f, .145f, 0); box(-1.0f, .62f, -1.75f, 1.0f, 1.25f, -.45f); taper(V(0, .60f, -2.2f), .85f, .48f, V(0, 1.12f, -2.15f), .75f, .42f);
        for (int s = -1; s <= 1; s += 2) { box(s * .96f - .05f, 1.25f, -1.72f, s * .96f + .05f, 2.0f, -1.62f); box(s * .96f - .05f, 1.25f, -.56f, s * .96f + .05f, 2.05f, -.46f); box(s * 1.0f - .06f, .62f, -.3f, s * 1.0f + .06f, 1.15f, 2.6f); }
        box(-1.0f, 2.0f, -1.78f, 1.0f, 2.08f, -.42f); box(-1.02f, .62f, 2.5f, 1.02f, 1.05f, 2.62f); box(-1.0f, .60f, -.35f, 1.0f, 1.45f, -.25f);
        mat(.10f, .10f, .10f, 0); for (int i = 0; i < 4; i++) { float y = 1.15f; cyl(V(-1, y, .1f + i * .78f), V(-.85f, 2.1f, .1f + i * .78f), .025f, .025f, 4); cyl(V(-.85f, 2.1f, .1f + i * .78f), V(i == 2 ? .1f : .85f, i == 2 ? 1.8f : 2.1f, .1f + i * .78f), .025f, .025f, 4); if (i != 2) cyl(V(.85f, 2.1f, .1f + i * .78f), V(1, y, .1f + i * .78f), .025f, .025f, 4); }
        mat(.065f, .065f, .065f, 0); for (int s = -1; s <= 1; s += 2) { cyl(V(s * .78f, .42f, -1.95f), V(s * 1.02f, .42f, -1.95f), .42f, .42f, 9); cyl(V(s * .78f, .42f, 1.0f), V(s * 1.02f, .42f, 1.0f), .42f, .42f, 9); if (s > 0) cyl(V(s * .78f, .36f, 1.9f), V(s * 1.02f, .42f, 1.9f), .42f, .42f, 9); }
        end(M_TRUCK);
        begin(M_POST); mat(.145f, .125f, .10f, 0); taper(V(0, -.2f, 0), .05f, .05f, V(0, 1.35f, 0), .04f, .04f); mat(.12f, .12f, .12f, 0); cyl(V(0, 1.1f, 0), V(.9f, .75f, .2f), .006f, .004f, 3); cyl(V(0, .7f, 0), V(-.7f, .25f, -.1f), .006f, .004f, 3); end(M_POST);

        begin(M_PYLON); r = 515;   // telegraph pole: crossbars, insulators, dead line hanging off
        mat(.13f, .115f, .095f, 0); taper(V(0, -.4f, 0), .16f, .16f, V(0, 11.6f, 0), .11f, .11f);
        mat(.12f, .105f, .09f, 0); box(-1.3f, 10.5f, -.07f, 1.3f, 10.7f, .07f); box(-.9f, 9.5f, -.06f, .9f, 9.68f, .06f);
        mat(.24f, .25f, .25f, 0); for (int i = 0; i < 4; i++) { float x = -1.15f + i * .766f; cyl(V(x, 10.7f, 0), V(x, 10.95f, 0), .045f, .035f, 5); }
        mat(.07f, .07f, .07f, 0); cyl(V(-1.15f, 10.9f, 0), V(-1.5f, 6.5f, .8f), .012f, .012f, 3); cyl(V(.38f, 10.9f, 0), V(.9f, 8.2f, -1.4f), .012f, .012f, 3);
        end(M_PYLON);
        begin(M_WIRE); r = 616;    // one metre of coiled barbed wire along -z, sized to the span when drawn
        mat(.16f, .15f, .14f, 0); { vec3 prev = V(.38f, .45f, 0); for (int i = 1; i <= 26; i++) { float a = i * 2 * PI / 4.3f, z = -i / 26.0f; vec3 q = V(cosf(a) * .38f, .45f + sinf(a) * .4f, z); cyl(prev, q, .012f, .012f, 3, false); if (i % 2 == 0) { cyl(q, q + V(rr(-.07f, .07f), rr(-.07f, .07f), rr(-.04f, .04f)), .008f, .002f, 3, false); } prev = q; } }
        mat(.12f, .11f, .10f, 0); cyl(V(0, .9f, 0), V(0, .9f, -1), .006f, .006f, 3, false); cyl(V(0, .15f, 0), V(0, .15f, -1), .006f, .006f, 3, false);
        end(M_WIRE);
        begin(M_ISLAND); r = 717;  // unit island: flat snow top of radius 1 at y=0, ice cone underneath down to y=-1
        { const int K = 28, RINGS = 7; vec3 ring[RINGS + 1][K];
          for (int j = 0; j <= RINGS; j++) { float t = j == 0 ? 0 : j == 1 ? .3f : .3f + .7f * (j - 1) / (RINGS - 1.0f), rad = j <= 1 ? 1.0f : lerpf(1.0f, .12f, (t - .3f) / .7f);
            for (int i = 0; i < K; i++) { float a = 2 * PI * i / K, w = j == 0 ? 1.0f : rr(.88f, 1.02f), y = -t + (j > 1 ? rr(-.03f, .03f) : 0); ring[j][i] = V(cosf(a) * rad * w, y, sinf(a) * rad * w); } }
          mat(.78f, .83f, .88f, 0); for (int i = 0; i < K; i++) { int k = (i + 1) % K; tri(V(0, 0, 0), ring[0][i], ring[0][k], V(0, 1, 0)); }
          for (int j = 0; j < RINGS; j++) { float s = 1 - j * .07f; if (j == 0) mat(.70f, .78f, .86f, 0); else mat(.42f * s, .55f * s, .66f * s, 0);
            for (int i = 0; i < K; i++) { int k = (i + 1) % K; vec3 o = ring[j][i] + ring[j + 1][k]; o.y = j == 0 ? 0 : -.5f; quad(ring[j][i], ring[j][k], ring[j + 1][k], ring[j + 1][i], V(o.x, j == 0 ? 0 : -.4f, o.z)); } }
          mat(.28f, .37f, .46f, 0); for (int i = 0; i < K; i++) { int k = (i + 1) % K; tri(ring[RINGS][i], ring[RINGS][k], V(rr(-.05f, .05f), -1.15f, rr(-.05f, .05f)), V(0, -1, 0)); }
          mat(.80f, .85f, .90f, 0); for (int i = 0; i < 14; i++) { float a = rr(0, 2 * PI), d = rr(.4f, .9f), s = rr(.03f, .07f); vec3 c = V(cosf(a) * d, 0, sinf(a) * d); taper(c - V(0, .02f, 0), s * 2, s, c + V(0, s * .6f, 0), s, s * .5f); } }
        end(M_ISLAND);
        begin(M_RAMP);             // unit wedge: low edge at z=+1, high edge (y=1) at z=-1
        mat(.66f, .76f, .86f, 0); { vec3 A = V(-1, 0, 1), B = V(1, 0, 1), C = V(1, 0, -1), D = V(-1, 0, -1), E = V(-1, 1, -1), F = V(1, 1, -1); quad(A, B, F, E, V(0, 1, 1)); mat(.48f, .60f, .72f, 0); quad(D, C, F, E, V(0, 0, -1)); tri(A, D, E, V(-1, 0, 0)); tri(B, C, F, V(1, 0, 0)); quad(A, B, C, D, V(0, -1, 0)); }
        mat(.30f, .32f, .34f, 0); box(-1.02f, .96f, -1.02f, 1.02f, 1.02f, -.9f);
        end(M_RAMP);
        begin(M_CRYSTAL); r = 818; // a cluster of ice spars
        for (int i = 0; i < 5; i++) { float a = rr(0, 2 * PI), l = i == 0 ? 4.2f : rr(1.4f, 3.0f), lean = i == 0 ? .05f : rr(.25f, .6f); vec3 d = norm(V(cosf(a) * lean, 1, sinf(a) * lean)), b = V(cosf(a) * (i ? .25f : 0), 0, sinf(a) * (i ? .25f : 0)); float s = rr(.85f, 1.1f); mat(.50f * s, .66f * s, .80f * s, 0); cyl(b - d * .3f, b + d * l * .82f, i ? .22f : .42f, i ? .17f : .34f, 6, false); mat(.70f * s, .82f * s, .92f * s, 0); cyl(b + d * l * .82f, b + d * l, i ? .17f : .34f, .01f, 6, false); }
        end(M_CRYSTAL);
        begin(M_DRONE);            // hostile fpv quad: body faces -z, one red eye
        mat(.10f, .10f, .11f, .55f); box(-.07f, -.04f, -.13f, .07f, .045f, .13f); mat(.16f, .15f, .14f, .9f); box(-.055f, -.075f, -.05f, .055f, -.04f, .09f);
        mat(.08f, .08f, .085f, .3f); for (int i = 0; i < 4; i++) { float x = (i & 1) ? .2f : -.2f, z = (i & 2) ? .2f : -.2f; cyl(V(0, 0, 0), V(x, .01f, z), .016f, .012f, 4, false); cyl(V(x, -.02f, z), V(x, .035f, z), .025f, .025f, 6); }
        mat(.30f, .28f, .20f, .2f); box(-.02f, .045f, .05f, .02f, .06f, .14f); cyl(V(0, .05f, .13f), V(0, .2f, .2f), .004f, .004f, 3, false);
        glow = true; mat(1, .12f, .08f, .9f); cyl(V(0, .005f, -.13f), V(0, .005f, -.155f), .022f, .02f, 6); glow = false;
        end(M_DRONE);
        begin(M_ROTOR); mat(.22f, .22f, .22f, .1f); for (int i = 0; i < 2; i++) { float a = i * PI * .5f; vec3 d = V(cosf(a), 0, sinf(a)) * .12f, s = V(-sinf(a), 0, cosf(a)) * .014f; quad(-d - s, d - s, d + s, -d + s, V(0, 1, 0)); } end(M_ROTOR);
        begin(M_TOWER); r = 4242;   // unit tower: footprint -1..1, base y=0, flat top y=1 (scaled to size when drawn)
        { const int B = 28; for (int i = 0; i < B; i++) { float y0 = i / (float)B, y1 = (i + 1) / (float)B, w = rr(.9f, .97f) + (i % 3 == 0 ? .03f : 0), s = rr(.85f, 1.1f); mat(.41f * s, .36f * s, .35f * s, 0); if (i % 5 == 4) mat(.31f * s, .26f * s, .25f * s, 0); box(-w, y0, -w, w, y1, w); }
          mat(.52f, .44f, .40f, 0); box(-1.06f, .985f, -1.06f, 1.06f, 1.0f, 1.06f); mat(.30f, .25f, .24f, 0); box(-1.03f, .975f, -1.03f, 1.03f, .986f, 1.03f);
          mat(.21f, .18f, .18f, 0); for (int k = 0; k < 4; k++) { float a = k * PI * .5f + PI * .25f; box(cosf(a) * 1.0f - .08f, 0, sinf(a) * 1.0f - .08f, cosf(a) * 1.0f + .08f, .975f, sinf(a) * 1.0f + .08f); } }
        end(M_TOWER);
        begin(M_BLOCK); mat(1, 1, 1, 0); box(-1, 0, -1, 1, 1, 1); end(M_BLOCK);   // footprint -1..1, y 0..1, scaled when drawn
        begin(M_TRUNK); r = 3131; mat(.20f, .175f, .145f, 0);   // canopy: 12 m of a trunk 1.5 m in radius, fluted, y 0..12. The top ring is the bottom one, so they stack without a seam
        { const int NS = 18, NR = 7; float bump[NR][NS]; for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) bump[i][j] = rr(.95f, 1.05f);
          auto Q = [&](int i, int j) { j %= NS; float a = 2 * PI * j / NS, R = 1.5f * (1 + .10f * cosf(a * 4 + .6f) + .05f * cosf(a * 7)) * bump[i % NR][j]; return V(cosf(a) * R, 12.0f * i / NR, sinf(a) * R); };
          for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { vec3 a = Q(i, j), c = Q(i + 1, j + 1); quad(a, Q(i, j + 1), c, Q(i + 1, j), V(a.x + c.x, 0, a.z + c.z)); } }
        end(M_TRUNK);
        begin(M_LIMB); r = 3232; mat(.19f, .165f, .135f, 0);   // a branch 10 m long, z 0..10, .7 m in radius thinning to .3, level and flat along the top (y = 0) so you can run on it
        { const int NS = 11, NR = 9; static const float Z[NR] = { 0, .5f, 1.3f, 2.8f, 4.4f, 6.0f, 7.6f, 9.0f, 10 }; vec3 q[NR][NS];
          for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { float R = lerpf(.7f, .30f, Z[i] / 10) * (i == 0 ? 1.7f : i == 1 ? 1.2f : 1.0f), a = 2 * PI * (j + .5f) / NS + PI * .5f, w = R * rr(.93f, 1.07f), y = sinf(a) * w - R * .8f; q[i][j] = V(cosf(a) * w, y > -.03f ? 0 : y, Z[i]); }
          for (int i = 0; i + 1 < NR; i++) for (int j = 0; j < NS; j++) { int k = (j + 1) % NS; vec3 m = (q[i][j] + q[i][k] + q[i + 1][j] + q[i + 1][k]) * .25f; quad(q[i][j], q[i][k], q[i + 1][k], q[i + 1][j], V(m.x, m.y + .30f, 0)); }
          for (int j = 0; j < NS; j++) tri(V(0, -.24f, 10.3f), q[NR - 1][j], q[NR - 1][(j + 1) % NS], V(0, 0, 1));
          for (int s = -1; s <= 1; s += 2) { vec3 a = V(s * .1f, -.2f, 9.8f), b = V(s * .75f, .10f, 11.0f); cyl(a, b, .16f, .10f, 6, false); cyl(b, V(s * 1.0f, .7f, 12.3f), .10f, .02f, 5, false); cyl(b, V(s * 1.9f, .0f, 11.8f), .07f, .015f, 4, false); }   // it forks at the end
          for (int i = 0; i < 5; i++) { float s = i & 1 ? 1.0f : -1.0f, z = 2.2f + i * 1.6f, R = lerpf(.7f, .30f, z / 10); vec3 a = V(s * R * .7f, -R * .8f, z), b = a + V(s * rr(.8f, 1.2f), rr(-.1f, .25f), rr(.3f, .9f)); cyl(a, b, .11f, .06f, 5, false); cyl(b, b + V(s * rr(.5f, 1.0f), rr(.1f, .6f), rr(-.2f, .9f)), .06f, .012f, 4, false); cyl(b, b + V(s * rr(.3f, .7f), rr(-.5f, .0f), rr(.3f, .9f)), .045f, .01f, 4, false); } }   // side twigs
        end(M_LIMB);
        begin(M_LEAVES); r = 3333;   // a spray of long drooping leaves, about 2 m each way, folded along the rib
        for (int k = 0; k < 20; k++) { float a = k * 2.39996f + rr(-.3f, .3f), up = rr(-.15f, .95f), L = rr(1.1f, 2.1f), W = rr(.13f, .24f), sh = rr(.65f, 1.15f); vec3 o = V(cosf(a), 0, sinf(a)), sd = V(-o.z, 0, o.x), p[5]; float w[5] = { .25f, .85f, 1, .65f, 0 }; p[0] = o * -.03f;
          for (int i = 1; i < 5; i++) { float t = i / 4.0f; p[i] = o * (L * t * (1 - .18f * t)) + V(0, L * (up * t - (.45f + up * .75f) * t * t), 0); }
          for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s += 2) { float g = sh * (s > 0 ? 1.0f : .8f) * (1 + .15f * i); mat(.085f * g, .135f * g, .060f * g, 0); vec3 e0 = sd * (s * W * w[i]) + V(0, W * .35f * w[i], 0), e1 = sd * (s * W * w[i + 1]) + V(0, W * .35f * w[i + 1], 0); quad(p[i], p[i + 1], p[i + 1] + e1, p[i] + e0, V(o.x * .2f, 1, o.z * .2f)); } }
        end(M_LEAVES);
        begin(M_VINE); r = 3434;   // 8 m of vine hanging down from the origin, a few small leaves on it
        { vec3 p = V(0, .1f, 0); for (int i = 0; i < 12; i++) { vec3 q = V(rr(-.10f, .10f), -8.0f * (i + 1) / 12, rr(-.10f, .10f)); mat(.105f, .110f, .070f, 0); cyl(p, q, .035f, .032f, 4, false); if (i % 3) { mat(.075f, .125f, .055f, 0); float a = rr(0, 6.28f); vec3 o = V(cosf(a), 0, sinf(a)), s = V(-o.z, 0, o.x) * .07f, m = q + o * .16f - V(0, .02f, 0); tri(q, m + s, m - s, V(0, 1, 0)); tri(m + s, m - s, q + o * .34f - V(0, .16f, 0), V(0, 1, 0)); } p = q; } }
        end(M_VINE);
        begin(M_FUNGUS); r = 3535; glow = true;   // shelves of mushrooms growing out of bark, toward +z, lit from inside
        for (int i = 0; i < 7; i++) { float x = rr(-.45f, .45f), y = i * .17f - .5f + rr(-.05f, .05f), R = rr(.10f, .24f), g = rr(.7f, 1.0f); mat(.30f * g, .80f * g, .62f * g, 0); cyl(V(x, y, .02f), V(x, y + .05f, .02f), R, R * .72f, 9); mat(.14f * g, .42f * g, .34f * g, 0); cyl(V(x, y - .05f, 0), V(x, y, 0), R * .35f, R * .97f, 9, false); }
        end(M_FUNGUS);
        begin(M_LAUNCHER);   // a fat break-open grenade launcher: drum, short wide tube, folding stock. Origin at the grip, muzzle toward -z
        mat(.13f, .14f, .12f, 0); cyl(V(0, .04f, -.12f), V(0, .04f, -.62f), .045f, .045f, 8); mat(.05f, .05f, .05f, 0); cyl(V(0, .04f, -.62f), V(0, .04f, -.625f), .032f, .032f, 8);
        mat(.20f, .17f, .10f, 0); cyl(V(0, .02f, -.02f), V(0, .02f, -.14f), .075f, .075f, 8); mat(.08f, .08f, .08f, 0); for (int i = 0; i < 6; i++) { float a = i * PI / 3; box(sinf(a) * .07f - .01f, .02f + cosf(a) * .07f - .01f, -.13f, sinf(a) * .07f + .01f, .02f + cosf(a) * .07f + .01f, -.03f); }
        mat(.11f, .11f, .11f, 0); box(-.02f, -.01f, -.02f, .02f, .05f, .14f); mat(.16f, .12f, .07f, 0); taper(V(0, -.15f, .02f), .018f, .026f, V(0, -.01f, -.01f), .02f, .03f); box(-.016f, -.07f, .14f, .016f, .03f, .36f);
        mat(.11f, .11f, .11f, 0); box(-.012f, -.10f, -.36f, .012f, -.0f, -.32f); mat(.55f, .30f, .10f, 0); box(-.006f, .085f, -.58f, .006f, .1f, -.56f);
        end(M_LAUNCHER);
        begin(M_RPG);   // a shoulder rocket launcher: long olive tube with flared back end, a grip and trigger guard, a box sight. Origin at the grip, muzzle toward -z
        mat(.20f, .23f, .13f, 0); cyl(V(0, .06f, .42f), V(0, .06f, -.78f), .055f, .055f, 10);
        mat(.10f, .10f, .09f, 0); cyl(V(0, .06f, -.78f), V(0, .06f, -.80f), .062f, .062f, 10); cyl(V(0, .06f, .40f), V(0, .06f, .52f), .06f, .085f, 10);
        mat(.04f, .04f, .04f, 0); cyl(V(0, .06f, -.801f), V(0, .06f, -.806f), .045f, .045f, 10);
        mat(.13f, .15f, .09f, 0); box(-.06f, .04f, -.30f, .06f, .08f, -.22f); box(-.06f, .04f, .06f, .06f, .08f, .14f);   // bands
        mat(.09f, .09f, .09f, 0); box(-.015f, -.11f, -.02f, .015f, .01f, .03f); box(-.015f, -.09f, -.20f, .015f, .01f, -.16f); box(-.004f, -.05f, -.06f, .004f, -.035f, .0f);   // grip, fore grip, trigger
        mat(.07f, .07f, .07f, 0); box(-.03f, .115f, -.18f, -.005f, .165f, -.08f); mat(.6f, .2f, .1f, 0); box(-.022f, .15f, -.182f, -.012f, .158f, -.178f);   // sight, with a red dot
        end(M_RPG);
        begin(M_ROCKET);   // the rocket: a pointed warhead, a body, four fins. Nose toward -z, length about 1 unit
        mat(.30f, .32f, .24f, 0); cyl(V(0, 0, .45f), V(0, 0, -.2f), .06f, .06f, 8); mat(.55f, .18f, .12f, 0); cyl(V(0, 0, -.2f), V(0, 0, -.5f), .06f, .006f, 8);
        mat(.15f, .15f, .14f, 0); for (int k = 0; k < 4; k++) { float a = k * PI * .5f; box(cosf(a) * .1f - .008f, sinf(a) * .1f - .008f, .3f, cosf(a) * .1f + .008f, sinf(a) * .1f + .008f, .48f); }
        end(M_ROCKET);
        // ---- freight: the cars. Origin on the ground at the middle of the car, length along z (15.2 m of car in a 16 m slot), 3.1 m wide
        auto under = [&]() {   // what every car stands on: two bogies of two axles, a centre sill, couplers
            mat(.07f, .065f, .06f, 0); box(-1.25f, .78f, -7.6f, 1.25f, 1.02f, 7.6f); box(-.13f, .8f, -8.0f, .13f, .98f, -7.6f); box(-.13f, .8f, 7.6f, .13f, .98f, 8.0f);
            for (int bg = -1; bg <= 1; bg += 2) { float bz = bg * 5.4f; mat(.09f, .08f, .07f, 0); box(-1.05f, .3f, bz - 1.35f, 1.05f, .78f, bz + 1.35f);
                for (int ax = -1; ax <= 1; ax += 2) { float z = bz + ax * .9f; mat(.13f, .11f, .1f, 0); for (int sd = -1; sd <= 1; sd += 2) cyl(V(sd * .64f, .42f, z), V(sd * .78f, .42f, z), .42f, .42f, 12); mat(.2f, .19f, .18f, 0); cyl(V(-.64f, .42f, z), V(.64f, .42f, z), .07f, .07f, 6); } } };
        begin(M_CAR_FLAT);   // a flatcar: a plank deck at 1.3 m, stake pockets down the sides
        under(); mat(.36f, .25f, .15f, 0); for (int pl_ = 0; pl_ < 10; pl_++) { float x0 = -1.55f + pl_ * .31f; mat(.30f + .07f * (pl_ % 3) * .5f, .21f + .03f * (pl_ % 2), .13f, 0); box(x0 + .01f, 1.02f, -7.6f, x0 + .30f, 1.3f, 7.6f); }
        mat(.12f, .1f, .09f, 0); for (int s = -6; s <= 6; s += 2) for (int sd = -1; sd <= 1; sd += 2) box(sd * 1.55f - .05f, .9f, s * 1.1f - .08f, sd * 1.55f + .05f, 1.25f, s * 1.1f + .08f);
        end(M_CAR_FLAT);
        begin(M_CAR_BOX);   // a boxcar: ribbed sides, sliding doors, a roof walk
        under(); mat(.42f, .16f, .09f, 0); box(-1.5f, 1.02f, -7.4f, 1.5f, 3.85f, 7.4f); mat(.36f, .13f, .08f, 0); box(-1.56f, 3.85f, -7.5f, 1.56f, 3.97f, 7.5f);
        mat(.34f, .12f, .07f, 0); for (int s = -6; s <= 6; s++) if (abs(s) > 1) for (int sd = -1; sd <= 1; sd += 2) box(sd * 1.5f - .03f, 1.05f, s * 1.1f - .05f, sd * 1.5f + .03f, 3.82f, s * 1.1f + .05f);
        mat(.30f, .11f, .07f, 0); for (int sd = -1; sd <= 1; sd += 2) { box(sd * 1.53f - .03f, 1.15f, -1.5f, sd * 1.53f + .03f, 3.7f, 1.5f); mat(.12f, .1f, .09f, 0); box(sd * 1.53f - .05f, 3.7f, -1.7f, sd * 1.53f + .05f, 3.8f, 1.7f); mat(.30f, .11f, .07f, 0); }
        mat(.25f, .2f, .16f, 0); box(-.3f, 3.97f, -7.4f, .3f, 4.0f, 7.4f);
        end(M_CAR_BOX);
        begin(M_CAR_TANK);   // a tank car: a black barrel with a dome, a catwalk on top (that's what you stand on)
        under(); mat(.07f, .07f, .075f, 0); cyl(V(0, 1.95f, -7.1f), V(0, 1.95f, 7.1f), 1.45f, 1.45f, 16); cyl(V(0, 1.95f, -7.4f), V(0, 1.95f, -7.1f), .9f, 1.45f, 16); cyl(V(0, 1.95f, 7.1f), V(0, 1.95f, 7.4f), 1.45f, .9f, 16);
        mat(.1f, .1f, .1f, 0); cyl(V(0, 3.2f, 0), V(0, 3.75f, 0), .55f, .5f, 12); mat(.2f, .17f, .13f, 0); box(-.55f, 3.33f, -7.0f, .55f, 3.4f, 7.0f); for (int s = -6; s <= 6; s += 2) box(-.5f, 2.9f, s - .04f, .5f, 3.33f, s + .04f);
        mat(.5f, .45f, .4f, 0); box(-1.47f, 1.6f, -3, -1.44f, 2.3f, 3); box(1.44f, 1.6f, -3, 1.47f, 2.3f, 3);   // a pale panel for the stencilling
        end(M_CAR_TANK);
        begin(M_CAR_GOND);   // a gondola: an open steel box with ribs outside, walls 2.6 m up
        under(); mat(.2f, .17f, .14f, 0); box(-1.4f, 1.02f, -7.45f, 1.4f, 1.3f, 7.45f); mat(.26f, .22f, .16f, 0);
        box(-1.55f, 1.02f, -7.6f, -1.39f, 2.6f, 7.6f); box(1.39f, 1.02f, -7.6f, 1.55f, 2.6f, 7.6f); box(-1.55f, 1.02f, -7.6f, 1.55f, 2.6f, -7.44f); box(-1.55f, 1.02f, 7.44f, 1.55f, 2.6f, 7.6f);
        mat(.2f, .17f, .12f, 0); for (int s = -7; s <= 7; s++) for (int sd = -1; sd <= 1; sd += 2) box(sd * 1.55f - .04f, 1.05f, s * 1.0f - .06f, sd * 1.55f + .04f, 2.55f, s * 1.0f + .06f);
        end(M_CAR_GOND);
        begin(M_CAR_HOP);   // a covered hopper: slanted bays underneath, a flat roof with hatches
        under(); mat(.55f, .5f, .38f, 0); box(-1.5f, 1.7f, -7.2f, 1.5f, 3.62f, 7.2f); mat(.5f, .45f, .34f, 0); box(-1.53f, 3.62f, -7.3f, 1.53f, 3.7f, 7.3f);
        for (int s = -1; s <= 1; s++) taper(V(0, .75f, s * 4.6f), .5f, .6f, V(0, 1.7f, s * 4.6f), 1.45f, 2.1f);
        mat(.4f, .36f, .27f, 0); for (int s = -3; s <= 3; s++) box(-.45f, 3.7f, s * 2.0f - .4f, .45f, 3.76f, s * 2.0f + .4f);
        end(M_CAR_HOP);
        begin(M_CRATE);   // a wooden crate, 1.3 m, origin at the bottom middle
        mat(.42f, .30f, .17f, 0); box(-.65f, 0, -.65f, .65f, 1.3f, .65f); mat(.3f, .21f, .12f, 0);
        for (int e = 0; e < 4; e++) { float a = e * PI * .5f; vec3 n = V(sinf(a), 0, cosf(a)), t = V(cosf(a), 0, -sinf(a)); vec3 c = n * .66f; vec3 p[8] = { c - t * .66f + V(0, 0, 0) - n * .02f, c + t * .66f - n * .02f, c + t * .66f + n * .02f, c - t * .66f + n * .02f, c - t * .66f + V(0, .12f, 0) - n * .02f, c + t * .66f + V(0, .12f, 0) - n * .02f, c + t * .66f + V(0, .12f, 0) + n * .02f, c - t * .66f + V(0, .12f, 0) + n * .02f };
            hex(p); for (int k = 0; k < 8; k++) p[k].y += 1.18f; hex(p); }
        end(M_CRATE);
        begin(M_BAT);   // a baseball bat: knob at the origin, the barrel toward -z
        mat(.08f, .07f, .06f, 0); cyl(V(0, 0, .03f), V(0, 0, -.005f), .028f, .028f, 8); cyl(V(0, 0, 0), V(0, 0, -.22f), .017f, .018f, 8);   // knob and grip tape
        mat(.62f, .44f, .25f, 0); cyl(V(0, 0, -.22f), V(0, 0, -.45f), .018f, .026f, 8); cyl(V(0, 0, -.45f), V(0, 0, -.84f), .026f, .036f, 10); cyl(V(0, 0, -.84f), V(0, 0, -.865f), .036f, .03f, 10);
        end(M_BAT);
        begin(M_CACTUS);   // a saguaro, about 4.5 m: a ribbed trunk and two arms
        mat(.22f, .32f, .15f, 0); cyl(V(0, 0, 0), V(0, 4.3f, 0), .3f, .27f, 8); cyl(V(0, 4.3f, 0), V(0, 4.55f, 0), .27f, .12f, 8);
        cyl(V(0, 1.8f, 0), V(.75f, 1.9f, 0), .19f, .19f, 7); cyl(V(.75f, 1.9f, 0), V(.8f, 3.3f, 0), .19f, .16f, 7); cyl(V(.8f, 3.3f, 0), V(.8f, 3.45f, 0), .16f, .07f, 7);
        cyl(V(0, 2.6f, 0), V(-.6f, 2.7f, .1f), .17f, .17f, 7); cyl(V(-.6f, 2.7f, .1f), V(-.65f, 3.7f, .1f), .17f, .14f, 7); cyl(V(-.65f, 3.7f, .1f), V(-.65f, 3.85f, .1f), .14f, .06f, 7);
        end(M_CACTUS);
        begin(M_TPOLE);   // a telegraph pole: weathered wood, a crossarm with glass insulators
        mat(.30f, .24f, .18f, 0); cyl(V(0, 0, 0), V(0, 7.6f, 0), .13f, .1f, 7); box(-1.1f, 6.95f, -.06f, 1.1f, 7.1f, .06f); box(-.8f, 6.3f, -.05f, .8f, 6.42f, .05f);
        mat(.35f, .55f, .55f, 0); for (int k = -2; k <= 2; k++) if (k) { cyl(V(k * .45f, 7.1f, 0), V(k * .45f, 7.28f, 0), .04f, .03f, 6); }
        end(M_TPOLE);
        // ---- poplot: the parking lot
        { auto wheels = [&](float wx, float z0, float z1) { mat(.05f, .05f, .055f, 0); for (int a = 0; a < 2; a++) for (int sd = -1; sd <= 1; sd += 2) { float z = a ? z1 : z0; cyl(V(sd * wx, .33f, z), V(sd * (wx - .22f), .33f, z), .33f, .33f, 10); } mat(.45f, .45f, .47f, 0); for (int a = 0; a < 2; a++) for (int sd = -1; sd <= 1; sd += 2) { float z = a ? z1 : z0; cyl(V(sd * (wx + .005f), .33f, z), V(sd * (wx - .02f), .33f, z), .17f, .17f, 8); } };
          auto lamps = [&](float w, float zf, float zb, float y) { glow = true; mat(1, .95f, .8f, 0); box(-w, y, zf - .02f, -w + .3f, y + .14f, zf + .01f); box(w - .3f, y, zf - .02f, w, y + .14f, zf + .01f); mat(.8f, .05f, .03f, 0); box(-w, y, zb - .01f, -w + .28f, y + .14f, zb + .02f); box(w - .28f, y, zb - .01f, w, y + .14f, zb + .02f); glow = false; };
          begin(M_SEDAN);   // a four-door saloon, 4.4 m, nose toward -z, origin at the ground. Pale body so the tint is its paint
          mat(.8f, .8f, .8f, 0); taper(V(0, .28f, 0), .9f, 2.2f, V(0, .78f, 0), .9f, 2.18f);
          mat(.75f, .75f, .75f, 0); { vec3 p[8] = { V(-.86f, .78f, -.95f), V(.86f, .78f, -.95f), V(.86f, .78f, 1.25f), V(-.86f, .78f, 1.25f), V(-.72f, 1.36f, -.25f), V(.72f, 1.36f, -.25f), V(.72f, 1.36f, .85f), V(-.72f, 1.36f, .85f) }; hex(p); }
          mat(.08f, .1f, .12f, 0); { vec3 p[8] = { V(-.82f, .8f, -.93f), V(.82f, .8f, -.93f), V(.82f, .8f, 1.23f), V(-.82f, .8f, 1.23f), V(-.735f, 1.3f, -.3f), V(.735f, 1.3f, -.3f), V(.735f, 1.3f, .9f), V(-.735f, 1.3f, .9f) }; for (int k = 0; k < 8; k++) { p[k].x *= 1.012f; } hex(p); }   // glass
          mat(.75f, .75f, .75f, 0); box(-.73f, 1.3f, -.24f, .73f, 1.37f, .84f);
          mat(.12f, .12f, .13f, 0); box(-.92f, .26f, -2.24f, .92f, .48f, -2.12f); box(-.92f, .26f, 2.12f, .92f, .48f, 2.24f); lamps(.88f, -2.21f, 2.21f, .56f); wheels(.92f, -1.35f, 1.4f);
          end(M_SEDAN);
          begin(M_HATCH);   // a boxy little hatchback, 3.7 m
          mat(.8f, .8f, .8f, 0); taper(V(0, .3f, 0), .82f, 1.85f, V(0, .8f, 0), .82f, 1.83f);
          mat(.75f, .75f, .75f, 0); { vec3 p[8] = { V(-.8f, .8f, -.75f), V(.8f, .8f, -.75f), V(.8f, .8f, 1.83f), V(-.8f, .8f, 1.83f), V(-.7f, 1.48f, -.1f), V(.7f, 1.48f, -.1f), V(.7f, 1.48f, 1.7f), V(-.7f, 1.48f, 1.7f) }; hex(p); }
          mat(.08f, .1f, .12f, 0); { vec3 p[8] = { V(-.81f, .82f, -.73f), V(.81f, .82f, -.73f), V(.81f, .82f, 1.6f), V(-.81f, .82f, 1.6f), V(-.71f, 1.42f, -.12f), V(.71f, 1.42f, -.12f), V(.71f, 1.42f, 1.5f), V(-.71f, 1.42f, 1.5f) }; hex(p); }
          mat(.12f, .12f, .13f, 0); box(-.84f, .28f, -1.9f, .84f, .48f, -1.78f); box(-.84f, .28f, 1.78f, .84f, .48f, 1.9f); lamps(.8f, -1.87f, 1.87f, .58f); wheels(.84f, -1.15f, 1.2f);
          end(M_HATCH); }
        begin(M_LAMP);   // a tall street lantern, 9 m: a concrete foot, a steel pole, an arm out toward -z and a head that glows (drawn lit)
        mat(.42f, .41f, .39f, 0); taper(V(0, 0, 0), .32f, .32f, V(0, .55f, 0), .26f, .26f);
        mat(.2f, .21f, .22f, 0); cyl(V(0, .55f, 0), V(0, 8.9f, 0), .11f, .07f, 8); cyl(V(0, 8.7f, 0), V(0, 9.05f, -1.3f), .05f, .045f, 6);
        mat(.16f, .17f, .18f, 0); taper(V(0, 8.86f, -1.55f), .3f, .4f, V(0, 9.12f, -1.45f), .16f, .26f);
        glow = true; mat(1, .86f, .6f, 0); box(-.27f, 8.82f, -1.92f, .27f, 8.87f, -1.18f); glow = false;
        end(M_LAMP);
        begin(M_BALLOON);   // a party balloon: an egg of latex, a knot at the bottom. Pale, the tint is its colour. Centre of the round part at the origin
        { const int NR = 9, NS = 12; vec3 p[NR + 1][NS]; for (int i = 0; i <= NR; i++) for (int j = 0; j < NS; j++) { float t = PI * i / NR, a = 2 * PI * j / NS, rad = sinf(t) * (.36f - .05f * (t > PI * .5f ? (t - PI * .5f) / (PI * .5f) : 0)); p[i][j] = V(cosf(a) * rad, cosf(t) * .44f - (t > PI * .6f ? (t - PI * .6f) * .04f : 0), sinf(a) * rad); }
          mat(.92f, .92f, .92f, 0); for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { int k = (j + 1) % NS; vec3 o = (p[i][j] + p[i + 1][k]) * .5f; tri(p[i][j], p[i][k], p[i + 1][j], o); tri(p[i][k], p[i + 1][k], p[i + 1][j], o); }
          mat(.8f, .8f, .8f, 0); cyl(V(0, -.46f, 0), V(0, -.53f, 0), .03f, .055f, 6); }
        end(M_BALLOON);
        begin(M_KNIFE);   // a throwing knife: no guard, a wrapped grip at the origin end, the blade toward -z, 0.3 m
        mat(.12f, .09f, .07f, 0); box(-.012f, -.016f, 0, .012f, .016f, -.11f); mat(.25f, .24f, .23f, 0); cyl(V(0, 0, .01f), V(0, 0, -.005f), .02f, .02f, 6);
        mat(.82f, .84f, .88f, 0); { vec3 p[8] = { V(-.004f, -.022f, -.11f), V(.004f, -.022f, -.11f), V(.002f, -.002f, -.30f), V(-.002f, -.002f, -.30f), V(-.004f, .022f, -.11f), V(.004f, .022f, -.11f), V(.002f, .002f, -.30f), V(-.002f, .002f, -.30f) }; hex(p); }
        end(M_KNIFE);
        begin(M_SKI);   // one ski, boot at the origin, tip toward -z. Pale, so the tint (the player's colour) shows
        { const int S = 9; float zs[S + 1] = { .72f, .5f, .25f, 0, -.25f, -.5f, -.75f, -.92f, -1.02f, -1.08f }, ys[S + 1] = { .0f, 0, 0, 0, 0, 0, 0, .025f, .07f, .12f };
          mat(.82f, .82f, .8f, 0); for (int i = 0; i < S; i++) { float w0 = i >= 7 ? .045f - (i - 7) * .008f : .045f, w1 = i + 1 >= 7 ? .045f - (i + 1 - 7) * .008f : .045f; vec3 p[8] = { V(-w0, ys[i] - .012f, zs[i]), V(w0, ys[i] - .012f, zs[i]), V(w1, ys[i + 1] - .012f, zs[i + 1]), V(-w1, ys[i + 1] - .012f, zs[i + 1]), V(-w0, ys[i] + .012f, zs[i]), V(w0, ys[i] + .012f, zs[i]), V(w1, ys[i + 1] + .012f, zs[i + 1]), V(-w1, ys[i + 1] + .012f, zs[i + 1]) }; hex(p); } }
          mat(.12f, .12f, .13f, 0); box(-.05f, .012f, -.16f, .05f, .05f, .14f); mat(.5f, .5f, .52f, 0); box(-.052f, .012f, .14f, .052f, .07f, .18f);   // binding and heel piece
        end(M_SKI);
        // ---- spires in hell
        begin(M_WSKULL);   // a skull set in the wall, facing -z, back of the head at the origin. The sockets glow (drawn with an eye colour)
        mat(.74f, .68f, .55f, 0); cyl(V(0, .10f, .02f), V(0, .10f, -.16f), .125f, .115f, 8); cyl(V(0, .10f, .02f), V(0, .10f, .07f), .125f, .08f, 8); box(-.105f, -.02f, -.20f, .105f, .08f, -.08f);
        mat(.64f, .58f, .46f, 0); box(-.075f, -.11f, -.17f, .075f, -.02f, -.06f); box(-.115f, .0f, -.15f, -.085f, .06f, -.05f); box(.085f, .0f, -.15f, .115f, .06f, -.05f);   // jaw and cheekbones
        mat(.10f, .07f, .05f, 0); box(-.06f, -.055f, -.175f, .06f, -.035f, -.165f); box(-.012f, .005f, -.205f, .012f, .045f, -.195f);   // teeth gap, nose
        glow = true; mat(1, .45f, .05f, .9f); box(-.085f, .07f, -.212f, -.025f, .125f, -.2f); box(.025f, .07f, -.212f, .085f, .125f, -.2f); glow = false;   // the sockets
        end(M_WSKULL);
        begin(M_SPIKE);   // an iron spike driven into the stone, pointing toward -z
        mat(.15f, .12f, .11f, 0); box(-.09f, -.09f, -.03f, .09f, .09f, .03f); cyl(V(0, 0, -.02f), V(0, 0, -.7f), .065f, .035f, 6); mat(.36f, .09f, .05f, 0); cyl(V(0, 0, -.7f), V(0, 0, -1.15f), .035f, .003f, 6);   // the tip is rust, or something worse
        end(M_SPIKE);
        begin(M_CROWN);   // the top of a spire: a stone rim around a pit, footprint -1..1 like the tower, y from -.7 to 0 in metres
        mat(.30f, .20f, .18f, 0); box(-1.07f, -.7f, -1.07f, 1.07f, 0, -.9f); box(-1.07f, -.7f, .9f, 1.07f, 0, 1.07f); box(-1.07f, -.7f, -.9f, -.9f, 0, .9f); box(.9f, -.7f, -.9f, 1.07f, 0, .9f);
        mat(.12f, .08f, .07f, 0); box(-.95f, -.75f, -.95f, .95f, -.62f, .95f);   // the pit floor, under the lava
        mat(.38f, .30f, .26f, 0); for (int k = 0; k < 4; k++) { float sx = (k & 1) ? 1.0f : -1.0f, sz = (k & 2) ? 1.0f : -1.0f; box(sx * .9f - .1f, -.02f, sz * .9f - .1f, sx * .9f + .1f, .1f, sz * .9f + .1f); }   // corner studs
        end(M_CROWN);
        begin(M_LAVA);   // one flat sheet, drawn with the lava shader
        mat(1, .4f, .05f, 0); quad(V(-.95f, -.5f, -.95f), V(.95f, -.5f, -.95f), V(.95f, -.5f, .95f), V(-.95f, -.5f, .95f), V(0, 1, 0));
        end(M_LAVA);
        begin(M_GRATE);   // a heavy iron grate over the pit, flush with the top
        { mat(.20f, .19f, .19f, 0); const int N = 12; for (int i = 1; i < N; i++) { float c = -.92f + 1.84f * i / N; box(c - .018f, -.06f, -.92f, c + .018f, -.005f, .92f); box(-.92f, -.05f, c - .018f, .92f, -.01f, c + .018f); }
          mat(.26f, .24f, .23f, 0); box(-.92f, -.07f, -.92f, .92f, 0, -.88f); box(-.92f, -.07f, .88f, .92f, 0, .92f); box(-.92f, -.07f, -.88f, -.88f, 0, .88f); box(.88f, -.07f, -.88f, .92f, 0, .88f); }
        end(M_GRATE);
        begin(M_DISC);   // a frisbee lying flat, .15 m in radius: domed top, rolled rim, hollow underneath. Pale, so the tint is its colour; the darker patch shows it spinning
        { const int NS = 24, NP = 9; static const float pr[NP] = { 0, .055f, .075f, .115f, .138f, .149f, .150f, .143f, .134f }, py[NP] = { .019f, .019f, .018f, .015f, .008f, -.002f, -.013f, -.019f, -.012f };
          for (int j = 0; j < NS; j++) { float a0 = 2 * PI * j / NS, a1 = 2 * PI * (j + 1) / NS; vec3 e0 = V(cosf(a0), 0, sinf(a0)), e1 = V(cosf(a1), 0, sinf(a1)), em = norm(e0 + e1), up = V(0, 1, 0);
              for (int i = 0; i + 1 < NP; i++) { float sh = i == 1 ? .45f : i == 2 && j < 5 ? .55f : i > 3 ? .86f : .95f; mat(sh, sh, sh, 0); vec3 a = e0 * pr[i] + up * py[i], b = e1 * pr[i] + up * py[i], c = e1 * pr[i + 1] + up * py[i + 1], d = e0 * pr[i + 1] + up * py[i + 1], o = i == 7 ? em * -1.0f - up : up * (pr[i + 1] - pr[i]) + em * (py[i] - py[i + 1]); if (!i) tri(a, c, d, up); else quad(a, b, c, d, o); }
              mat(.60f, .60f, .60f, 0); vec3 a = e0 * .134f - up * .012f, b = e1 * .134f - up * .012f, c = e1 * .126f + up * .006f, d = e0 * .126f + up * .006f; quad(a, b, c, d, em * -1.0f); tri(V(0, .010f, 0), d, c, V(0, -1, 0)); } }
        end(M_DISC);
        begin(M_MOON);   // the moon: a unit sphere, fine enough to stand on. The craters are the shader's (mesh.frag, sway -3). Pale grey, so the tint is its colour
        { const int NR = 104, NS = 190; mat(.50f, .50f, .49f, 0);
          auto P = [&](int i, int j) { float t = PI * i / NR, a = 2 * PI * j / NS; return V(sinf(t) * cosf(a), cosf(t), sinf(t) * sinf(a)); };
          for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { vec3 a = P(i, j), b = P(i, j + 1), c = P(i + 1, j + 1), d = P(i + 1, j), m = norm(a + b + c + d); if (i == 0) tri(a, c, d, m); else if (i == NR - 1) tri(a, b, c, m); else quad(a, b, c, d, m); } }
        end(M_MOON);
        begin(M_GLOVE);   // punchbowl: a fat boxing glove, about 0.6 m, knuckles toward -z, thumb on the left (it's a right hand). Pale, so the tint is its colour
        { auto ball = [&](vec3 c, float rx, float ry, float rz) { const int NR = 9, NS = 14; auto P = [&](int i, int j) { float t = PI * i / NR, a = 2 * PI * j / NS; return V(sinf(t) * cosf(a) * rx, cosf(t) * ry, sinf(t) * sinf(a) * rz); };
              for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { vec3 a = P(i, j), b = P(i, j + 1), q = P(i + 1, j + 1), d = P(i + 1, j), m = a + b + q + d; m = V(m.x / (rx * rx), m.y / (ry * ry), m.z / (rz * rz)); if (i == 0) tri(c + a, c + q, c + d, m); else if (i == NR - 1) tri(c + a, c + b, c + q, m); else quad(c + a, c + b, c + q, c + d, m); } };
          mat(.92f, .92f, .92f, .3f); ball(V(0, .0f, -.05f), .19f, .17f, .20f); ball(V(0, .055f, -.155f), .175f, .135f, .135f);   // the hand, the padding over the knuckles
          mat(.80f, .80f, .80f, .3f); ball(V(-.165f, -.02f, -.06f), .065f, .075f, .135f);   // the thumb
          mat(.86f, .86f, .86f, .3f); cyl(V(0, -.005f, .08f), V(0, -.005f, .27f), .125f, .15f, 14); mat(.28f, .28f, .28f, .3f); cyl(V(0, -.005f, .125f), V(0, -.005f, .165f), .142f, .146f, 14); cyl(V(0, -.005f, .255f), V(0, -.005f, .285f), .158f, .158f, 14); mat(.05f, .05f, .05f, .3f); cyl(V(0, -.005f, .284f), V(0, -.005f, .288f), .13f, .13f, 12); }   // cuff, strap, hem, the hole
        end(M_GLOVE);
        begin(M_SNOWBALL);   // skiibal's sudden death: a unit ball of packed snow, lumpy, with bits of the hill rolled up in it so you can see it turn
        { r = 5151; const int NR = 12, NS = 20; float hh[NR + 1][NS]; for (int i = 0; i <= NR; i++) { float pole = rr(.95f, 1.05f); for (int j = 0; j < NS; j++) hh[i][j] = i == 0 || i == NR ? pole : rr(.92f, 1.08f); }
          auto P = [&](int i, int j) { float t = PI * i / NR, a = 2 * PI * j / NS; return V(sinf(t) * cosf(a), cosf(t), sinf(t) * sinf(a)) * hh[i][j % NS]; };
          for (int i = 0; i < NR; i++) for (int j = 0; j < NS; j++) { vec3 a = P(i, j), b = P(i, j + 1), c = P(i + 1, j + 1), d = P(i + 1, j), m = norm(a + b + c + d); float sh = rr(.70f, .92f), k = rr(0, 1);
              if (k < .05f) mat(.30f, .24f, .18f, 0); else if (k < .20f) mat(sh * .72f, sh * .80f, sh * .95f, 0); else mat(sh * .96f, sh * .98f, sh, 0);   // dirt, blue ice, snow
              if (i == 0) tri(a, c, d, m); else if (i == NR - 1) tri(a, b, c, m); else quad(a, b, c, d, m); }
          for (int k = 0; k < 9; k++) { vec3 n = norm(V(rr(-1, 1), rr(-1, 1), rr(-1, 1))), s = norm(cross(n, V(.3f, 1, .2f))); mat(.22f, .15f, .09f, 0); cyl(n * .9f, n * 1.13f + s * rr(-.18f, .18f), .03f, .012f, 5); } }   // broken branches sticking out
        end(M_SNOWBALL);
    }
};
