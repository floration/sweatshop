// machines.h - what is built in code and not sculpted: five kinds of vehicle in the manner of each army, what each army adds to the four sculpted ones, the nine
// giants piece by piece, what a mason builds, and what the ten classes carry. Halden welds plates, Verdant bends shells, the Accord cuts wedges and likes rings.
// Included by models.h, inside namespace models.
static const vec3 DK = { .060f, .062f, .067f }, MIDG = { .17f, .175f, .185f }, CANVAS = { .30f, .25f, .17f }, WOODC = { .27f, .17f, .09f }, BRASS = { .46f, .32f, .13f };
static const vec3 LAMP[3] = { { 1, .42f, .16f }, { .40f, 1, .45f }, { .40f, .75f, 1 } };
enum { X_QUAD, X_TRUCK, X_DROP, X_ARTY, X_INTER, XKINDS };

static void body(Forge& f, std::vector<Ring> r, vec3 at, int n = 20, bool caps = true) { // through slices along z: y of a ring is forward, z is down
    const Xf old = f.m;
    f.m = mul(f.m, nose(at)), f.loft(r, n, caps), f.m = old;
}
static void slab(Forge& f, vec3 rootF, vec3 rootB, vec3 tipF, vec3 tipB, float t0, float t1, float bev = .03f) { // a wing, a fin, a sloped plate
    const vec3 up = norm(cross(tipF - rootB, rootF - tipB)), u = up.y < -.01f ? -up : up;
    vec3 c[8];
    for (int i = 0; i < 8; i++) c[i] = (i & 1 ? i & 4 ? tipF : tipB : i & 4 ? rootF : rootB) + u * ((i & 2 ? .5f : -.5f) * (i & 1 ? t1 : t0));
    f.hexa(c, bev);
}
static void lampAt(Forge& f, vec3 p, float r, vec3 c) { f.paint(DK, MT_STEEL), f.cyl(p - V(0, 0, r), p + V(0, 0, r * .3f), r * 1.25f, r * 1.25f, 14, r * .2f), f.paint(c, MT_GLOW), f.ball(p + V(0, 0, r * .3f), V(r, r, r * .35f), 12, 6); }
static void crate(Forge& f, vec3 c, vec3 s, vec3 col) {
    f.paint(col, MT_HULL), f.box(c, s, .03f), f.paint(col * .55f, MT_STEEL);
    for (int k = -1; k <= 1; k += 2) f.box(c + V(k * s.x * .32f, 0, 0), V(s.x * .07f, s.y * 1.03f, s.z * 1.03f), .012f);
}
static void ductFan(Forge& f, vec3 c, float R, int a) { // the ring a rotor turns in
    f.own(MT_HULL, .9f);
    const float h = a == 0 ? .62f : a == 1 ? .52f : .34f;
    f.turned(c - V(0, h / 2, 0), c + V(0, h / 2, 0), { { R * 1.02f, 0 }, { R * 1.14f, h * .1f }, { R * 1.17f, h * .6f }, { R * 1.08f, h }, { R * 1.01f, h * .92f }, { R * .99f, h * .5f }, { R * 1.02f, 0 } }, a == 0 ? 12 : 28);
    f.paint(DK, MT_STEEL);
    for (int k = 0; k < 3; k++) { const float q = k * PI * 2 / 3 + .3f; f.beam(c - V(0, h * .3f, 0), c + V(cosf(q) * R * 1.02f, -h * .3f, sinf(q) * R * 1.02f), .07f, .10f, .01f); }
    f.cyl(c - V(0, h * .5f, 0), c + V(0, .05f, 0), R * .17f, R * .13f, 14);
}
static void cushions(Forge& f, vec3 c, float w, float l) { f.paint(V(.07f, .065f, .06f), MT_CLOTH), f.box(c, V(w, .12f, l), .04f), f.box(c + V(0, .28f, -l * .45f), V(w, .48f, .10f), .04f); }

// ---- the quad: nothing but wheels, an engine and two seats
static void quadBike(Forge& f, int a) {
    f.paint(DK, MT_STEEL);
    f.both([&](float s) {
        f.path({ V(s * .20f, .46f, -1.0f), V(s * .25f, .40f, -.3f), V(s * .25f, .40f, .35f), V(s * .18f, .55f, 1.0f) }, .032f);
        for (int z = -1; z <= 1; z += 2) f.beam(V(s * .16f, .50f, z * .80f), V(s * .46f, .35f, z * .84f), .05f, .05f), f.cyl(V(s * .20f, .78f, z * .74f), V(s * .42f, .40f, z * .84f), .038f, .030f, 10), f.cyl(V(s * .24f, .72f, z * .76f), V(s * .34f, .55f, z * .80f), .055f, .055f, 10);
    });
    f.paint(MIDG, MT_TECH), f.box(V(0, .56f, -.02f), V(.34f, .36f, .58f), .04f);
    for (int k = 0; k < 6; k++) f.paint(V(.12f, .12f, .125f), MT_STEEL), f.box(V(0, .46f + k * .05f, .0f), V(.42f, .016f, .46f), .004f);
    f.paint(MIDG * .6f, MT_STEEL), f.path({ V(.20f, .50f, .1f), V(.30f, .44f, -.3f), V(.30f, .58f, -.9f) }, .045f), f.cyl(V(.30f, .56f, -.72f), V(.30f, .62f, -1.16f), .07f, .065f, 12);
    f.paint(V(.05f, .048f, .046f), MT_RUBBER), f.side({ { -.95f, .86f }, { -.20f, .82f }, { .06f, .90f }, { .02f, .98f }, { -.22f, .92f }, { -.55f, .96f }, { -.90f, 1.02f }, { -1.0f, .98f } }, -.19f, .19f, .035f);
    f.paint(DK, MT_STEEL), f.path({ V(-.38f, 1.12f, .34f), V(-.14f, 1.08f, .50f), V(.14f, 1.08f, .50f), V(.38f, 1.12f, .34f) }, .018f), f.beam(V(0, .70f, .66f), V(0, 1.08f, .50f), .06f, .06f);
    f.paint(V(.04f, .04f, .04f), MT_RUBBER), f.both([&](float s) { f.cyl(V(s * .25f, 1.10f, .42f), V(s * .40f, 1.125f, .33f), .026f, .026f, 10); });
    f.own();
    if (a == 0) {
        f.side({ { .12f, .78f }, { .95f, .70f }, { 1.05f, .78f }, { .62f, .98f }, { .18f, 1.0f } }, -.17f, .17f, .03f);
        f.both([&](float s) { for (int z = -1; z <= 1; z += 2) f.at(V(s * .58f, .80f, z * .84f), 0, [&] { f.side({ { -.42f, -.14f }, { -.24f, .02f }, { .24f, .02f }, { .42f, -.14f }, { .40f, -.07f }, { .24f, .08f }, { -.24f, .08f }, { -.40f, -.07f } }, -.16f, .16f, .012f); }); });
        f.paint(DK, MT_STEEL), f.path({ V(-.34f, .42f, 1.18f), V(-.34f, .82f, 1.14f), V(.34f, .82f, 1.14f), V(.34f, .42f, 1.18f) }, .032f), f.path({ V(-.14f, .44f, 1.18f), V(-.14f, .82f, 1.15f) }, .022f), f.path({ V(.14f, .44f, 1.18f), V(.14f, .82f, 1.15f) }, .022f);
        crate(f, V(0, 1.02f, -1.02f), V(.62f, .22f, .34f), V(.20f, .19f, .16f));
    } else if (a == 1) {
        body(f, { { -.45f, 0, .05f, .14f, .10f, 2.2f }, { -.1f, 0, 0, .20f, .16f, 2.3f }, { .30f, 0, .03f, .19f, .15f, 2.3f }, { .62f, 0, .12f, .10f, .07f, 2.2f } }, V(0, .88f, .42f), 16);
        f.both([&](float s) { for (int z = -1; z <= 1; z += 2) { const Xf old = f.m; f.m = mul(f.m, aimXf(V(s * .58f, .36f, z * .84f), 0)); f.ball(V(0, 0, 0), V(.17f, .47f, .47f), 20, 5, .45f, PI * .5f); f.m = old; } });
        f.paint(CANVAS, MT_BURLAP), f.capsule(V(-.28f, 1.06f, -1.02f), V(.28f, 1.06f, -1.02f), .12f, .12f, 12), f.paint(WOODC * .6f, MT_CLOTH);
        for (int k = -1; k <= 1; k++) f.ring(V(k * .17f, 1.06f, -1.02f), V(1, 0, 0), .122f, .012f, 16, 6);
    } else {
        f.side({ { -.05f, .80f }, { 1.12f, .60f }, { 1.14f, .66f }, { .55f, 1.04f }, { .40f, 1.20f }, { .36f, 1.18f }, { .30f, 1.0f }, { -.02f, .98f } }, -.20f, .20f, .035f);
        f.both([&](float s) { for (int z = -1; z <= 1; z += 2) slab(f, V(s * .30f, .78f, z * .84f + .42f), V(s * .30f, .80f, z * .84f - .38f), V(s * .74f, .72f, z * .84f + .28f), V(s * .74f, .76f, z * .84f - .30f), .05f, .03f, .012f); });
        f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.beam(V(s * .205f, .84f, .1f), V(s * .205f, .72f, .9f), .012f, .02f, .002f); });
        f.own(), f.side({ { -1.15f, .98f }, { -.85f, 1.0f }, { -.85f, 1.05f }, { -1.20f, 1.16f } }, -.24f, .24f, .012f);
    }
    f.both([&](float s) { lampAt(f, V(s * .20f, a == 1 ? .74f : .70f, a == 2 ? 1.02f : 1.06f), .055f, V(1, .92f, .72f)); });
}
// ---- what every big wheeled thing stands on, and its cabin: z runs from -back to front
static void chassis(Forge& f, float front, float back, const float* axle, int n, float y) {
    f.paint(DK, MT_STEEL);
    f.both([&](float s) { f.beam(V(s * .48f, y + .16f, -back), V(s * .48f, y + .16f, front), .24f, .14f, .02f); });
    for (float z = -back + .2f; z < front; z += .95f) f.box(V(0, y + .16f, z), V(.96f, .12f, .10f), .015f);
    for (int i = 0; i < n; i++) f.cyl(V(-1.06f, y, axle[i]), V(1.06f, y, axle[i]), .085f, .085f, 12), f.ball(V(0, y, axle[i]), V(.24f, .22f, .24f), 14, 8), f.both([&](float s) { for (int k = 0; k < 3; k++) f.box(V(s * .62f, y + .08f + k * .03f, axle[i]), V(.10f, .024f, 1.1f - k * .24f), .006f); });
}
static void cabin(Forge& f, int a, float z, float w, float y0, float h) { // z: its back wall; it is about two meters long
    const float x = w / 2;
    f.own();
    if (a == 0) { // flat, with plates bolted on
        f.side({ { z, y0 }, { z + 1.95f, y0 }, { z + 2.0f, y0 + h * .42f }, { z + 1.72f, y0 + h * .88f }, { z + 1.5f, y0 + h }, { z, y0 + h } }, -x, x, .07f);
        f.own(MT_ARMOR, .78f), f.both([&](float s) { f.box(V(s * (x + .03f), y0 + h * .28f, z + .95f), V(.07f, h * .46f, 1.5f), .025f); });
        f.box(V(0, y0 + h * .20f, z + 2.04f), V(w * .9f, h * .32f, .09f), .03f), f.paint(DK, MT_STEEL);
        for (int k = 0; k < 5; k++) f.box(V(0, y0 + h * (.10f + .05f * k), z + 2.10f), V(w * .5f, .035f, .03f), .006f);
        f.bolts(V(-x + .15f, y0 + h * .36f, z + 2.085f), V(x - .15f, y0 + h * .36f, z + 2.085f), 8, V(0, 0, 1), .028f);
        f.paint(V(.03f, .045f, .055f), MT_GLASS);
        f.both([&](float s) { slab(f, V(s * .10f, y0 + h * .86f, z + 1.775f), V(s * .10f, y0 + h * .48f, z + 1.995f), V(s * (x - .14f), y0 + h * .86f, z + 1.775f), V(s * (x - .14f), y0 + h * .48f, z + 1.995f), .05f, .05f, .01f), f.box(V(s * (x + .005f), y0 + h * .70f, z + .98f), V(.04f, h * .28f, .85f), .012f); });
        f.paint(DK, MT_STEEL), f.both([&](float s) { f.box(V(s * (x + .20f), y0 + h * .72f, z + 1.75f), V(.18f, .34f, .05f), .015f), f.beam(V(s * x, y0 + h * .6f, z + 1.6f), V(s * (x + .2f), y0 + h * .6f, z + 1.75f), .03f, .03f); });
        f.box(V(0, y0 - .02f, z + 2.12f), V(w * 1.02f, .26f, .18f), .05f);
    } else if (a == 1) { // a round nose, a split windscreen
        body(f, { { 0, 0, .05f, x * .97f, h * .50f, 4.5f }, { .75f, 0, 0, x, h * .53f, 4.0f }, { 1.20f, 0, .10f, x * .97f, h * .46f, 3.6f }, { 1.55f, 0, h * .19f, x * .90f, h * .34f, 3.2f }, { 2.05f, 0, h * .24f, x * .72f, h * .27f, 2.8f }, { 2.22f, 0, h * .27f, x * .45f, h * .17f, 2.4f } }, V(0, y0 + h * .5f, z), 28);
        f.paint(V(.03f, .045f, .055f), MT_GLASS);
        f.both([&](float s) { slab(f, V(s * .06f, y0 + h * .90f, z + 1.24f), V(s * .06f, y0 + h * .58f, z + 1.66f), V(s * (x * .78f), y0 + h * .86f, z + 1.14f), V(s * (x * .80f), y0 + h * .58f, z + 1.50f), .30f, .30f, .03f), f.ball(V(s * x * .965f, y0 + h * .68f, z + .68f), V(.06f, h * .17f, .42f), 16, 8); });
        f.own(MT_ARMOR, .8f), f.box(V(0, y0 + h * .25f, z + 2.12f), V(x * 1.02f, h * .30f, .30f), .05f), f.paint(DK, MT_STEEL); // a plain grille: a ring there looked like a mouth
        for (int k = 0; k < 5; k++) f.box(V(0, y0 + h * (.15f + .05f * k), z + 2.275f), V(x * .86f, .035f, .03f), .006f);
        f.path({ V(-x, y0 + .02f, z + 1.9f), V(-x * .6f, y0 + .02f, z + 2.3f), V(x * .6f, y0 + .02f, z + 2.3f), V(x, y0 + .02f, z + 1.9f) }, .055f);
        f.paint(CANVAS, MT_BURLAP), f.capsule(V(-x * .7f, y0 + h * 1.06f, z + .3f), V(x * .7f, y0 + h * 1.06f, z + .3f), .15f, .15f, 12);
    } else { // one long wedge with a band of glass
        f.side({ { z, y0 }, { z + 2.15f, y0 + h * .02f }, { z + 2.25f, y0 + h * .14f }, { z + 1.05f, y0 + h * .96f }, { z + .6f, y0 + h }, { z, y0 + h } }, -x, x, .10f);
        f.paint(V(.03f, .045f, .055f), MT_GLASS), slab(f, V(-x * .88f, y0 + h * .86f, z + 1.215f), V(-x * .88f, y0 + h * .46f, z + 1.80f), V(x * .88f, y0 + h * .86f, z + 1.215f), V(x * .88f, y0 + h * .46f, z + 1.80f), .06f, .06f, .015f);
        f.both([&](float s) { slab(f, V(s * (x + .005f), y0 + h * .82f, z + 1.06f), V(s * (x + .005f), y0 + h * .82f, z + .25f), V(s * (x + .005f), y0 + h * .55f, z + 1.45f), V(s * (x + .005f), y0 + h * .55f, z + .25f), .03f, .03f, .008f); });
        f.paint(LAMP[2], MT_GLOW), f.box(V(0, y0 + h * .20f, z + 2.235f), V(w * .84f, .025f, .03f), .004f), f.both([&](float s) { f.box(V(s * (x + .01f), y0 + h * .44f, z + .8f), V(.015f, .022f, 1.3f), .003f); });
        f.own(MT_ARMOR, .8f), f.both([&](float s) { slab(f, V(s * x, y0 + .25f, z + 1.9f), V(s * x, y0 + .25f, z + .1f), V(s * (x + .12f), y0 - .25f, z + 1.7f), V(s * (x + .12f), y0 - .25f, z + .3f), .06f, .05f, .015f); });
    }
    f.both([&](float s) { lampAt(f, V(s * x * (a == 1 ? .74f : .80f), y0 + h * (a == 2 ? .09f : .17f), z + (a == 0 ? 2.11f : a == 1 ? 1.98f : 2.20f)), .10f, V(1, .92f, .72f)); });
}
static void arches(Forge& f, const float* axle, int n, float x, float y, float R, int a) { // over the wheels
    f.own(MT_ARMOR, .85f);
    for (int i = 0; i < n; i++) f.both([&](float s) {
        std::vector<P2> o;
        const int N = a == 0 ? 4 : 9;
        for (int k = 0; k <= N; k++) { const float q = PI * (.08f + .84f * k / N); o.push_back({ axle[i] + cosf(q) * (R + .16f), y + sinf(q) * (R + .16f) }); }
        for (int k = N; k >= 0; k--) { const float q = PI * (.08f + .84f * k / N); o.push_back({ axle[i] + cosf(q) * (R + .10f), y + sinf(q) * (R + .10f) }); }
        for (size_t k = 0; k + 1 < o.size() / 2; k++) { // one flat piece after the other, as the middle does not see all corners
            const size_t m = o.size() - 1;
            f.side({ o[k], o[k + 1], o[m - k - 1], o[m - k] }, s * (x - .24f), s * (x + .24f), .012f);
        }
    });
}
static const float TRUCKAXLE[3] = { 2.35f, -1.15f, -2.45f }, ARTYAXLE[4] = { 2.75f, 1.45f, -1.55f, -2.85f };
static void truck(Forge& f, int a) {
    chassis(f, 3.3f, 3.5f, TRUCKAXLE, 3, .56f), cabin(f, a, 1.25f, 2.46f, 1.0f, 1.72f), arches(f, TRUCKAXLE, 3, 1.22f, .56f, .56f, a);
    f.own(MT_HULL, .8f), f.box(V(0, 1.16f, -1.30f), V(2.5f, .12f, 4.6f), .03f);
    f.paint(DK, MT_STEEL), f.both([&](float s) { f.cyl(V(s * .98f, .86f, .05f), V(s * .98f, .86f, .95f), .25f, .25f, 16, .05f), f.ring(V(s * .98f, .86f, .25f), V(0, 0, 1), .255f, .018f, 18, 6), f.ring(V(s * .98f, .86f, .75f), V(0, 0, 1), .255f, .018f, 18, 6); });
    if (a == 0) f.paint(MIDG * .6f, MT_STEEL), f.both([&](float s) { f.cyl(V(s * 1.12f, 1.2f, 1.12f), V(s * 1.12f, 3.05f, 1.06f), .08f, .08f, 12); });
    else f.paint(MIDG * .6f, MT_STEEL), f.path({ V(1.12f, 1.0f, 1.1f), V(1.14f, 2.0f, 1.1f), V(1.14f, 2.7f, 1.0f) }, .07f, 10);
}
static void truckBack(Forge& f, int k) { // what the three kinds of truck carry, the same for everybody but for the color
    const float z0 = -3.55f, z1 = .95f;
    f.own(MT_HULL, .9f);
    if (k != BK_FLAK) f.both([&](float s) { f.box(V(s * 1.23f, 1.50f, -1.3f), V(.07f, .58f, 4.5f), .02f); for (float z = z0 + .2f; z < z1; z += .85f) f.box(V(s * 1.28f, 1.50f, z), V(.06f, .62f, .10f), .015f); });
    if (k == BK_TROOPS) {
        f.paint(WOODC, MT_BARK), f.both([&](float s) { f.box(V(s * .92f, 1.62f, -1.3f), V(.40f, .06f, 4.3f), .015f), f.box(V(s * 1.13f, 2.0f, -1.3f), V(.05f, .22f, 4.3f), .015f); });
        f.paint(CANVAS * .9f, MT_BURLAP), body(f, { { 0, 0, 0, 1.24f, .98f, 3.4f }, { 1.1f, 0, .03f, 1.20f, .95f, 3.4f }, { 2.2f, 0, 0, 1.24f, .98f, 3.4f }, { 3.3f, 0, .03f, 1.20f, .95f, 3.4f }, { 4.3f, 0, 0, 1.24f, .98f, 3.4f } }, V(0, 2.18f, z0 + .1f), 28, false);
        f.paint(DK, MT_STEEL);
        for (int i = 0; i < 5; i++) f.path({ V(-1.26f, 1.7f, z0 + .12f + i * 1.07f), V(-1.24f, 2.75f, z0 + .12f + i * 1.07f), V(-.95f, 3.16f, z0 + .12f + i * 1.07f), V(.95f, 3.16f, z0 + .12f + i * 1.07f), V(1.24f, 2.75f, z0 + .12f + i * 1.07f), V(1.26f, 1.7f, z0 + .12f + i * 1.07f) }, .03f);
    } else if (k == BK_SUPPLY) {
        static const vec3 C[4] = { { .20f, .21f, .15f }, { .25f, .20f, .12f }, { .16f, .18f, .20f }, { .22f, .22f, .21f } };
        for (int i = 0; i < 6; i++) crate(f, V(i & 1 ? .58f : -.58f, 1.66f, -2.95f + (i / 2) * 1.4f), V(1.08f, .86f, 1.25f), C[i * 5 % 4]);
        for (int i = 0; i < 3; i++) crate(f, V(i == 1 ? .30f : -.25f, 2.43f, -2.8f + i * 1.3f), V(1.2f, .66f, 1.05f), C[(i + 1) % 4]);
        f.paint(V(.40f, .24f, .05f), MT_HULL);
        for (int i = 0; i < 2; i++) f.cyl(V(.72f - i * .1f, 2.1f, -.55f + i * .7f), V(.72f - i * .1f, 2.95f, -.55f + i * .7f), .29f, .29f, 18, .04f);
        f.paint(DK, MT_RUBBER);
        for (int i = 0; i < 3; i++) f.path({ V(-1.25f, 1.75f, -2.7f + i * 1.35f), V(-.9f, 2.80f, -2.7f + i * 1.35f), V(.9f, 2.80f, -2.7f + i * 1.35f), V(1.25f, 1.75f, -2.7f + i * 1.35f) }, .022f);
    } else {
        f.both([&](float s) { f.box(V(s * 1.28f, 1.06f, -1.3f), V(.07f, .5f, 4.4f), .02f); });
        f.paint(MIDG, MT_ARMOR), f.turned(V(0, 1.2f, -1.7f), V(0, 2.5f, -1.7f), { { 1.05f, 0 }, { 1.05f, .10f }, { .55f, .22f }, { .38f, .6f }, { .38f, 1.15f }, { .52f, 1.3f } }, 20);
        for (int i = 0; i < 4; i++) crate(f, V(i & 1 ? .86f : -.86f, 1.42f, i & 2 ? .45f : -3.1f), V(.55f, .42f, .7f), V(.20f, .21f, .15f));
    }
}
static void arty(Forge& f, int a) {
    chassis(f, 3.6f, 3.8f, ARTYAXLE, 4, .56f), cabin(f, a, 1.75f, 2.56f, 1.0f, 1.55f), arches(f, ARTYAXLE, 4, 1.24f, .56f, .56f, a);
    f.own(), f.taper(V(0, 1.30f, -.9f), V(2.6f, .5f, 5.1f), .94f, .97f, 0, .05f);
    f.paint(MIDG, MT_ARMOR), f.turned(V(0, 1.5f, -1.4f), V(0, 1.95f, -1.4f), { { 1.0f, 0 }, { 1.0f, .18f }, { .86f, .26f }, { .86f, .45f }, { 0, .45f } }, 28);
    f.paint(DK, MT_STEEL), f.both([&](float s) { for (float z : { .25f, -3.55f }) f.beam(V(s * 1.0f, 1.0f, z), V(s * 1.55f, .75f, z), .16f, .16f, .02f), f.cyl(V(s * 1.55f, .26f, z), V(s * 1.55f, 1.05f, z), .09f, .09f, 12), f.cyl(V(s * 1.55f, .20f, z), V(s * 1.55f, .28f, z), .24f, .20f, 14); });
    crate(f, V(.75f, 1.78f, 1.15f), V(.8f, .5f, .8f), V(.20f, .21f, .15f)), crate(f, V(-.75f, 1.72f, 1.2f), V(.7f, .38f, .7f), V(.22f, .2f, .14f));
}
static void rockets12(Forge& f, int a) { // around the axle it is tipped up on
    f.paint(DK, MT_STEEL), f.both([&](float s) { f.box(V(s * .80f, -.10f, 0), V(.14f, .62f, .9f), .03f), f.cyl(V(s * .70f, 0, 0), V(s * .92f, 0, 0), .16f, .16f, 14); }), f.cyl(V(0, -.1f, .6f), V(0, .1f, 1.4f), .07f, .07f, 10);
    auto tube = [&](vec3 c) {
        f.paint(DK * .9f, MT_STEEL), f.turned(c + V(0, 0, -1.95f), c + V(0, 0, 2.15f), { { .13f, 0 }, { .185f, 0 }, { .185f, 4.1f }, { .145f, 4.1f }, { .145f, 3.6f }, { 0, 3.6f } }, 12);
        f.paint(V(.50f, .17f, .05f), MT_HULL), f.ball(c + V(0, 0, 1.78f), V(.125f, .125f, .30f), 10, 6);
    };
    if (a == 0) {
        for (int i = 0; i < 12; i++) tube(V((i % 4 - 1.5f) * .44f, .35f + (i / 4 - 1) * .42f, 0));
        f.own();
        for (float z : { -1.5f, 0.0f, 1.6f }) f.both([&](float s) { f.box(V(s * .93f, .35f, z), V(.08f, 1.32f, .5f), .02f); }), f.box(V(0, 1.01f, z), V(1.9f, .07f, .5f), .02f), f.box(V(0, -.31f, z), V(1.9f, .07f, .5f), .02f);
    } else if (a == 1) {
        for (int i = 0; i < 9; i++) tube(V(cosf(i * 2 * PI / 9) * .66f, .40f + sinf(i * 2 * PI / 9) * .66f, 0));
        for (int i = 0; i < 3; i++) tube(V(cosf(i * 2 * PI / 3 + .5f) * .24f, .40f + sinf(i * 2 * PI / 3 + .5f) * .24f, 0));
        f.own(), f.turned(V(0, .40f, -1.2f), V(0, .40f, 1.3f), { { .80f, 0 }, { .90f, .12f }, { .92f, 1.25f }, { .90f, 2.38f }, { .80f, 2.5f } }, 28);
        f.paint(BRASS, MT_STEEL), f.ring(V(0, .40f, -1.3f), V(0, 0, 1), .84f, .05f, 28, 8), f.ring(V(0, .40f, 1.42f), V(0, 0, 1), .84f, .05f, 28, 8);
    } else {
        f.both([&](float s) { for (int i = 0; i < 6; i++) tube(V(s * .60f + cosf(i * PI / 3) * .37f, .38f + sinf(i * PI / 3) * .37f, 0)); });
        f.own(), f.both([&](float s) { for (float z : { -1.4f, 1.3f }) f.turned(V(s * .60f, .38f, z - .16f), V(s * .60f, .38f, z + .16f), { { .575f, 0 }, { .63f, .05f }, { .63f, .27f }, { .575f, .32f }, { .56f, .16f }, { .575f, 0 } }, 24); f.side({ { -1.9f, .70f }, { 1.4f, .82f }, { 1.2f, .94f }, { -1.7f, .94f } }, s * .22f, s * .98f, .02f); });
        f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.ring(V(s * .60f, .38f, 1.50f), V(0, 0, 1), .60f, .014f, 32, 6); });
    }
}
// ---- the transport: its middle is its origin
static const struct { int n; float x, y, z, R; } DROPFAN[3] = { { 4, 3.35f, 1.10f, 3.3f, 1.25f }, { 2, 3.75f, 1.35f, .2f, 1.85f }, { 2, 3.55f, .55f, -.9f, 1.75f } };
static vec3 dropFan(int a, int i) { const auto& D = DROPFAN[a]; return V(i & 1 ? D.x : -D.x, D.y, D.n == 4 ? i & 2 ? D.z : -D.z : D.z); }
static void dropship(Forge& f, int a) {
    const vec3 glass = V(.03f, .045f, .055f);
    f.own(MT_HULL);
    if (a == 0) {
        f.side({ { -5.6f, 1.35f }, { -6.1f, .2f }, { -4.6f, -1.45f }, { 4.4f, -1.45f }, { 6.0f, -.75f }, { 6.1f, -.2f }, { 4.9f, 1.2f }, { 3.9f, 1.5f } }, -1.72f, 1.72f, .16f);
        f.own(MT_ARMOR, .8f), f.both([&](float s) { f.box(V(s * 1.80f, -.45f, -2.2f), V(.12f, 1.5f, 5.2f), .04f), f.box(V(s * 1.80f, -.3f, 4.0f), V(.12f, 1.5f, 1.9f), .04f); f.beam(V(s * 1.5f, 1.2f, 3.3f), V(s * 3.35f, 1.1f, 3.3f), .8f, .30f, .05f), f.beam(V(s * 1.5f, 1.2f, -3.3f), V(s * 3.35f, 1.1f, -3.3f), .8f, .30f, .05f); });
        f.both([&](float s) { f.at(V(s * 1.1f, 1.9f, -5.6f), 0, [&] { f.side({ { -.9f, -.5f }, { .5f, -.5f }, { -.1f, 1.1f }, { -.9f, 1.1f } }, -.07f, .07f, .03f); }); });
        f.paint(glass, MT_GLASS), slab(f, V(-1.35f, 1.14f, 5.02f), V(-1.35f, .02f, 6.02f), V(1.35f, 1.14f, 5.02f), V(1.35f, .02f, 6.02f), .08f, .08f, .02f), f.both([&](float s) { f.box(V(s * 1.73f, .62f, 4.5f), V(.05f, .7f, .9f), .02f); });
    } else if (a == 1) {
        body(f, { { -6.2f, 0, -.9f, .25f, .25f, 2 }, { -5.0f, 0, -.65f, .85f, .75f, 2.2f }, { -3.2f, 0, -.15f, 1.55f, 1.45f, 2.6f }, { 0, 0, 0, 1.85f, 1.65f, 2.8f }, { 3.2f, 0, 0, 1.75f, 1.55f, 2.6f }, { 4.8f, 0, .18f, 1.35f, 1.15f, 2.4f }, { 5.9f, 0, .42f, .80f, .65f, 2.2f }, { 6.3f, 0, .5f, .3f, .25f, 2 } }, V(0, 0, 0), 32);
        f.both([&](float s) { f.path({ V(s * 1.2f, 1.2f, .2f), V(s * 2.0f, 1.75f, .2f), V(s * 3.0f, 1.55f, .2f) }, .30f, 12), slab(f, V(0, .9f, -5.0f), V(0, .9f, -6.0f), V(s * 2.3f, 1.5f, -5.6f), V(s * 2.3f, 1.5f, -6.3f), .18f, .08f, .03f); slab(f, V(s * 2.3f, 1.0f, -5.5f), V(s * 2.3f, 1.0f, -6.3f), V(s * 2.35f, 2.3f, -5.9f), V(s * 2.35f, 2.3f, -6.4f), .07f, .05f, .02f); });
        f.paint(glass, MT_GLASS), f.ball(V(0, .32f, 4.95f), V(1.05f, .72f, 1.05f), 24, 12), f.paint(DK, MT_STEEL);
        for (int k = -1; k <= 1; k++) f.ring(V(k * .5f, .32f, 4.95f), V(1, 0, 0), .90f, .028f, 28, 6);
        f.paint(CANVAS, MT_BURLAP), f.both([&](float s) { for (int k = 0; k < 3; k++) f.capsule(V(s * 1.78f, -.9f + .05f * k, -2.6f + k * .55f), V(s * 1.9f, -.2f, -2.6f + k * .55f), .17f, .17f, 10); });
    } else {
        f.side({ { -6.2f, .30f }, { -5.6f, -.6f }, { -3.5f, -1.3f }, { 3.2f, -1.3f }, { 6.3f, -.5f }, { 6.3f, -.38f }, { 3.6f, 1.1f }, { 1.5f, 1.4f }, { -4.0f, 1.2f } }, -1.55f, 1.55f, .22f);
        f.both([&](float s) { slab(f, V(s * 1.5f, .45f, 2.6f), V(s * 1.5f, .45f, -4.4f), V(s * 4.9f, .55f, .2f), V(s * 4.9f, .55f, -3.0f), .55f, .12f, .05f), slab(f, V(s * 1.0f, 1.1f, -4.0f), V(s * 1.0f, .8f, -6.0f), V(s * 2.0f, 2.7f, -5.6f), V(s * 2.0f, 2.7f, -6.5f), .14f, .06f, .03f); });
        f.paint(glass, MT_GLASS), slab(f, V(-1.25f, 1.05f, 3.70f), V(-1.25f, .05f, 5.40f), V(1.25f, 1.05f, 3.70f), V(1.25f, .05f, 5.40f), .08f, .08f, .03f);
        f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.beam(V(s * 1.56f, -.1f, 4.2f), V(s * 1.56f, .25f, -5.0f), .03f, .05f, .006f); });
    }
    f.paint(V(.035f, .035f, .038f), MT_TECH), f.both([&](float s) { f.box(V(s * (a == 1 ? 1.72f : 1.74f), -.05f, 1.55f), V(.22f, 1.75f, 1.9f), .05f); }); // the open doors
    f.paint(V(.9f, .62f, .1f), MT_HAZARD), f.both([&](float s) { f.box(V(s * 1.84f, -.97f, 1.55f), V(.12f, .09f, 2.0f), .02f); });
    for (int i = 0; i < DROPFAN[a].n; i++) ductFan(f, dropFan(a, i), DROPFAN[a].R, a);
    f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * 1.15f, -1.3f, 3.1f), V(s * 1.35f, -1.72f, 3.1f), .12f, .12f), f.beam(V(s * 1.15f, -1.3f, -3.2f), V(s * 1.35f, -1.72f, -3.2f), .12f, .12f), f.beam(V(s * 1.38f, -1.74f, 3.9f), V(s * 1.38f, -1.74f, -4.0f), .16f, .08f, .02f); });
    f.both([&](float s) { f.paint(s > 0 ? V(1, .1f, .05f) : V(.1f, 1, .2f), MT_GLOW), f.ball(V(s * (DROPFAN[a].x + DROPFAN[a].R * 1.17f), DROPFAN[a].y, DROPFAN[a].n == 4 ? 3.3f : DROPFAN[a].z), V(.06f, .06f, .09f), 8, 6); });
    lampAt(f, V(0, -1.05f, a == 0 ? 5.35f : a == 1 ? 5.1f : 4.6f), .13f, V(1, .95f, .8f));
}
static void rotor(Forge& f) { // one meter; it lies flat
    for (int k = 0; k < 7; k++) f.paint(V(.09f, .09f, .095f), MT_HULL), f.at(V(0, 0, 0), k * 2 * PI / 7, [&] { slab(f, V(-.07f, .035f, .14f), V(.07f, -.035f, .14f), V(-.10f, .015f, .97f), V(.07f, -.02f, .97f), .022f, .012f, .004f); });
    f.paint(MIDG, MT_STEEL), f.turned(V(0, -.05f, 0), V(0, .16f, 0), { { .17f, 0 }, { .17f, .08f }, { .10f, .17f }, { 0, .21f } }, 16);
}
// ---- the interceptor
static void interceptor(Forge& f, int a) {
    const vec3 glass = V(.03f, .045f, .055f);
    f.own(MT_HULL);
    if (a == 0) {
        f.side({ { -3.2f, .42f }, { -3.3f, -.40f }, { 2.0f, -.45f }, { 3.7f, -.22f }, { 3.75f, -.02f }, { 2.1f, .34f }, { -.6f, .52f } }, -.48f, .48f, .10f);
        f.both([&](float s) { f.side({ { -2.9f, .28f }, { -2.9f, -.42f }, { .9f, -.42f }, { 1.3f, -.3f }, { 1.3f, .22f } }, s * .50f, s * 1.02f, .06f), slab(f, V(s * .95f, .0f, .6f), V(s * .95f, .0f, -2.0f), V(s * 2.75f, -.10f, -.5f), V(s * 2.75f, -.10f, -2.0f), .20f, .10f, .03f), slab(f, V(s * .80f, .25f, -1.7f), V(s * .80f, .25f, -3.1f), V(s * 1.15f, 1.35f, -2.6f), V(s * 1.15f, 1.35f, -3.3f), .12f, .07f, .02f); });
        f.own(MT_ARMOR, .75f), f.both([&](float s) { f.box(V(s * 2.72f, -.12f, -1.2f), V(.22f, .30f, 1.7f), .04f); });
    } else if (a == 1) {
        body(f, { { -3.2f, 0, -.05f, .34f, .30f, 2 }, { -2.2f, 0, 0, .55f, .48f, 2.2f }, { 0, 0, 0, .58f, .52f, 2.2f }, { 1.6f, 0, .02f, .46f, .42f, 2.2f }, { 3.0f, 0, .10f, .22f, .20f, 2 }, { 3.75f, 0, .14f, .05f, .05f, 2 } }, V(0, 0, 0), 24);
        f.both([&](float s) { slab(f, V(s * .45f, .10f, 1.1f), V(s * .45f, .10f, -1.1f), V(s * 1.7f, .30f, .1f), V(s * 1.7f, .30f, -1.3f), .17f, .11f, .03f), slab(f, V(s * 1.7f, .30f, .1f), V(s * 1.7f, .30f, -1.3f), V(s * 2.8f, .05f, -1.7f), V(s * 2.8f, .05f, -2.1f), .11f, .05f, .02f), slab(f, V(s * .3f, .10f, -2.5f), V(s * .3f, .10f, -3.1f), V(s * 1.15f, .5f, -3.5f), V(s * 1.15f, .5f, -3.9f), .08f, .04f, .015f); });
        f.paint(BRASS, MT_STEEL), f.ring(V(0, .02f, 1.55f), V(0, 0, 1), .47f, .03f, 24, 8);
    } else {
        f.side({ { -2.7f, .30f }, { -2.8f, -.30f }, { 1.2f, -.38f }, { 3.9f, -.10f }, { 3.9f, -.04f }, { 1.5f, .30f }, { -.8f, .42f } }, -.42f, .42f, .12f);
        f.both([&](float s) { slab(f, V(s * .38f, -.04f, 2.1f), V(s * .38f, -.04f, -2.4f), V(s * 2.8f, -.10f, -1.5f), V(s * 2.8f, -.10f, -2.4f), .22f, .05f, .03f), slab(f, V(s * 2.0f, -.05f, -.9f), V(s * 2.0f, -.05f, -2.3f), V(s * 2.35f, .85f, -2.1f), V(s * 2.35f, .85f, -2.7f), .07f, .04f, .015f); });
        f.turned(V(0, 0, -3.3f), V(0, 0, -2.3f), { { .78f, 0 }, { .90f, .10f }, { .92f, .7f }, { .80f, 1.0f }, { .74f, .6f }, { .78f, 0 } }, 32);
        f.paint(LAMP[2], MT_GLOW), f.ring(V(0, 0, -3.28f), V(0, 0, 1), .80f, .02f, 32, 6), f.both([&](float s) { f.beam(V(s * .5f, .08f, 1.9f), V(s * 2.7f, -.05f, -1.45f), .03f, .02f, .004f); });
    }
    f.paint(glass, MT_GLASS), f.ball(V(0, a == 1 ? .30f : .28f, 1.0f), V(.33f, .36f, 1.05f), 20, 10);
    f.paint(DK, MT_STEEL), f.both([&](float s) { f.box(V(s * .62f, -.24f, 1.0f), V(.18f, .18f, 1.5f), .03f), f.muzzle(V(s * .62f, -.22f, 1.7f), V(s * .62f, -.22f, 3.55f), .05f, .028f, 12), f.cyl(V(s * .62f, -.22f, 2.5f), V(s * .62f, -.22f, 2.9f), .075f, .075f, 12); });
    const auto jet = [&](vec3 p, float r) { f.paint(MIDG * .7f, MT_STEEL), f.turned(p, p - V(0, 0, .5f), { { r * 1.05f, 0 }, { r, .3f }, { r * .86f, .5f }, { r * .74f, .5f }, { r * .7f, .1f }, { 0, .1f } }, 20), f.paint(V(1, .45f, .15f), MT_GLOW), f.turned(p - V(0, 0, .12f), p - V(0, 0, .13f), { { r * .66f, 0 }, { 0, .01f } }, 20); };
    if (a == 0) f.both([&](float s) { jet(V(s * .76f, -.07f, -2.85f), .30f); });
    else jet(V(0, a == 1 ? .03f : 0, a == 1 ? -3.0f : -2.6f), a == 1 ? .36f : .46f);
}
static void hullOf(Forge& f, int k, int a) { k == X_QUAD ? quadBike(f, a) : k == X_TRUCK ? truck(f, a) : k == X_DROP ? dropship(f, a) : k == X_ARTY ? arty(f, a) : interceptor(f, a); }

// ---- the guns of the second seat, around where they turn
static void topGun(Forge& f) {
    f.paint(DK, MT_STEEL), f.cyl(V(0, -.30f, 0), V(0, -.05f, 0), .09f, .07f, 14), f.both([&](float s) { f.box(V(s * .10f, 0, 0), V(.03f, .22f, .18f), .008f); });
    f.paint(MIDG, MT_GUN), f.box(V(0, .03f, -.05f), V(.15f, .17f, .62f), .02f), f.paint(DK, MT_GUN), f.cyl(V(0, .04f, .24f), V(0, .04f, .75f), .055f, .05f, 14), f.muzzle(V(0, .04f, .7f), V(0, .04f, 1.2f), .032f, .016f, 12);
    for (int k = 0; k < 5; k++) f.ring(V(0, .04f, .30f + k * .09f), V(0, 0, 1), .058f, .007f, 16, 6);
    f.own(MT_ARMOR, .8f), f.both([&](float s) { slab(f, V(s * .12f, .34f, .22f), V(s * .12f, -.20f, .30f), V(s * .46f, .28f, .06f), V(s * .46f, -.16f, .14f), .03f, .03f, .008f); });
    crate(f, V(.20f, -.02f, -.02f), V(.18f, .22f, .30f), V(.16f, .17f, .12f));
}
static void flakGun(Forge& f) {
    f.paint(MIDG, MT_ARMOR), f.both([&](float s) { f.box(V(s * .62f, -.05f, 0), V(.10f, .62f, .55f), .03f); }), f.cyl(V(-.66f, 0, 0), V(.66f, 0, 0), .10f, .10f, 14);
    for (int k = 0; k < 4; k++) {
        const float x = (k - 1.5f) * .27f, y = k & 1 ? .07f : -.07f;
        f.paint(DK, MT_GUN), f.box(V(x, y, -.15f), V(.17f, .22f, .8f), .02f), f.cyl(V(x, y, .2f), V(x, y, .75f), .065f, .055f, 12), f.muzzle(V(x, y, .7f), V(x, y, 2.05f), .038f, .02f, 12), f.cyl(V(x, y, 1.86f), V(x, y, 2.07f), .058f, .05f, 12);
    }
    f.own(MT_ARMOR, .85f), f.both([&](float s) { slab(f, V(s * .05f, .75f, .30f), V(s * .05f, .18f, .44f), V(s * 1.0f, .62f, .12f), V(s * 1.0f, -.45f, .26f), .05f, .05f, .012f); });
    crate(f, V(.95f, -.10f, -.15f), V(.42f, .5f, .6f), V(.20f, .21f, .15f)), crate(f, V(-.95f, -.10f, -.15f), V(.42f, .5f, .6f), V(.20f, .21f, .15f));
}
static void doorGun(Forge& f) {
    f.paint(DK, MT_STEEL), f.cyl(V(0, -.8f, 0), V(0, -.08f, 0), .05f, .04f, 12), f.box(V(0, 0, -.1f), V(.13f, .15f, .6f), .02f);
    for (int k = 0; k < 6; k++) { const float q = k * PI / 3; f.pipe(V(cosf(q) * .045f, .01f + sinf(q) * .045f, .18f), V(cosf(q) * .045f, .01f + sinf(q) * .045f, 1.05f), .016f, 8); }
    for (float z : { .3f, .7f, 1.0f }) f.cyl(V(0, .01f, z), V(0, .01f, z + .05f), .075f, .075f, 16);
    f.paint(BRASS, MT_STEEL), f.both([&](float s) { f.path({ V(s * .05f, .05f, -.4f), V(s * .09f, .06f, -.55f), V(s * .09f, -.08f, -.58f) }, .016f); });
}

// ---- what each army adds to the four sculpted vehicles. k: 0 buggy, 1 tank, 2 APC, 3 gunship, 4 the tank's turret
static void addOn(Forge& f, int k, int a) {
    const float X[3] = { 1.16f, 1.84f, 1.62f };
    if (k == 4) {
        if (a == 0) f.own(MT_ARMOR, .8f), f.both([&](float s) { f.at(V(s * 1.20f, .42f, .35f), s * .12f, [&] { f.box(V(0, 0, 0), V(.10f, .62f, 1.5f), .03f), f.paint(DK, MT_STEEL), f.bolts(V(s * .055f, .2f, -.6f), V(s * .055f, .2f, .6f), 5, V(s, 0, 0), .03f), f.own(MT_ARMOR, .8f); }); });
        if (a == 1) f.paint(CANVAS, MT_BURLAP), f.both([&](float s) { f.capsule(V(s * 1.17f, .52f, -1.35f), V(s * 1.17f, .52f, -.35f), .115f, .115f, 12); }), f.paint(BRASS, MT_STEEL), f.cyl(V(0, .9f, -1.1f), V(0, 1.0f, -1.1f), .3f, .22f, 18);
        if (a == 2) f.paint(DK, MT_STEEL), f.cyl(V(.55f, .8f, -1.0f), V(.55f, 1.9f, -1.0f), .035f, .022f, 10), f.ring(V(.55f, 1.9f, -1.0f), V(0, 1, 0), .20f, .025f, 24, 8), f.paint(LAMP[2], MT_GLOW), f.ball(V(.55f, 1.92f, -1.0f), V(.05f, .05f, .05f), 10, 6);
        return;
    }
    if (k == 3) { // the gunship
        f.own(MT_HULL, .9f);
        if (a == 0) f.both([&](float s) { f.box(V(s * .98f, -.35f, 1.4f), V(.10f, .7f, 1.5f), .03f), slab(f, V(s * .30f, .9f, -3.0f), V(s * .30f, .9f, -4.0f), V(s * .75f, 1.9f, -3.7f), V(s * .75f, 1.9f, -4.3f), .10f, .06f, .02f); });
        if (a == 1) slab(f, V(0, 1.0f, -.9f), V(0, .9f, -3.6f), V(0, 1.8f, -2.6f), V(0, 1.7f, -3.9f), .12f, .06f, .02f), f.paint(BRASS, MT_STEEL), f.both([&](float s) { f.ring(V(s * 3.36f, .28f, -.02f), V(0, 1, 0), 1.25f, .045f, 32, 8); });
        if (a == 2) f.turned(V(0, .55f, -4.1f), V(0, .55f, -3.6f), { { .74f, 0 }, { .82f, .08f }, { .82f, .42f }, { .74f, .5f }, { .70f, .25f }, { .74f, 0 } }, 32), f.paint(LAMP[2], MT_GLOW), f.ring(V(0, .55f, -4.1f), V(0, 0, 1), .76f, .018f, 32, 6);
        return;
    }
    const float x = X[k], L = k == 0 ? 1.0f : 2.6f, top = k == 0 ? 1.1f : k == 1 ? 1.22f : 1.9f;
    if (a == 0) { // plates on the sides and something to push with
        f.own(MT_ARMOR, .8f);
        if (k) for (int i = 0; i < 4; i++) f.both([&](float s) { const float z = -L + .7f + i * (2 * L - .7f) / 4 + .1f; f.box(V(s * (x + .05f), top - .28f, z), V(.07f, .62f, (2 * L - .7f) / 4 - .06f), .02f); });
        f.paint(DK, MT_STEEL);
        const float z = k == 0 ? 2.02f : k == 1 ? 3.25f : 3.45f;
        f.path({ V(-x * .8f, .45f, z - .2f), V(-x * .7f, .55f, z + .12f), V(x * .7f, .55f, z + .12f), V(x * .8f, .45f, z - .2f) }, .06f), f.path({ V(-x * .7f, .95f, z - .1f), V(-x * .6f, .95f, z + .08f), V(x * .6f, .95f, z + .08f), V(x * .7f, .95f, z - .1f) }, .05f);
        f.both([&](float s) { f.beam(V(s * x * .5f, .5f, z + .1f), V(s * x * .5f, 1.0f, z + .06f), .07f, .07f); });
    } else if (a == 1) { // what one needs on a long way
        if (k) f.both([&](float s) { // rolled canvas, strapped down, and jerrycans
            f.paint(CANVAS * .62f, MT_BURLAP), f.capsule(V(s * (x + .02f), top - .03f, -1.9f), V(s * (x + .02f), top - .03f, -.6f), .11f, .11f, 12), f.paint(DK, MT_RUBBER);
            for (int i = 0; i < 3; i++) f.ring(V(s * (x + .02f), top - .03f, -1.75f + i * .5f), V(0, 0, 1), .113f, .012f, 14, 6);
            f.paint(V(.13f, .15f, .09f), MT_HULL);
            for (int i = 0; i < 2; i++) f.box(V(s * (x + .05f), top - .08f, .1f + i * .42f), V(.17f, .40f, .34f), .04f);
        });
        f.paint(WOODC, MT_BARK), f.cyl(V(-x * .85f, k == 0 ? .78f : k == 1 ? 1.25f : 1.15f, k == 0 ? -2.1f : k == 1 ? -3.3f : -3.62f), V(x * .85f, k == 0 ? .78f : k == 1 ? 1.25f : 1.15f, k == 0 ? -2.1f : k == 1 ? -3.3f : -3.62f), .13f, .12f, 12);
        if (k == 0) f.paint(DK, MT_STEEL), f.path({ V(-.7f, 1.95f, -.9f), V(-.7f, 1.95f, .1f), V(.7f, 1.95f, .1f), V(.7f, 1.95f, -.9f) }, .025f);
    } else { // smooth skirts, and a line of light
        f.own(MT_HULL, .95f), f.both([&](float s) { slab(f, V(s * (x + .02f), top + .02f, L * .96f), V(s * (x + .02f), top + .02f, -L), V(s * (x + .15f), top - .62f, L * .78f), V(s * (x + .15f), top - .62f, -L * .9f), .06f, .05f, .018f); });
        f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.beam(V(s * (x + .075f), top - .12f, L * .9f), V(s * (x + .075f), top - .12f, -L * .9f), .025f, .012f, .003f); });
    }
}
// two special skins for each vehicle bring a piece with them. It sits on the roof, or wherever `at` says
static void craftSpecial(Forge& f, int kind, int n) {
    static const vec3 AT[CRAFTS] = { { 0, 1.02f, -.98f }, { 0, 2.0f, -1.3f }, { 0, 2.72f, 1.9f }, { .6f, 2.5f, -1.5f }, { 0, 1.45f, 2.2f }, { 0, 2.45f, 2.1f }, { 0, 1.05f, -.3f }, { 0, 2.55f, 2.4f }, { 0, .50f, -1.3f } };
    const vec3 p = AT[kind];
    const int what = (kind * 2 + n) % 6;
    f.at(p, 0, [&] {
        if (what == 0) { f.paint(DK, MT_STEEL), f.cyl(V(0, 0, 0), V(0, 1.6f, -.25f), .02f, .012f, 8), f.paint(V(.60f, .12f, .05f), MT_CLOTH); for (int k = 0; k < 4; k++) slab(f, V(0, 1.55f - k * .04f, -.25f - k * .22f), V(0, 1.15f + k * .05f, -.2f - k * .22f), V(.03f * (k & 1 ? 1 : -1), 1.51f - k * .04f, -.47f - k * .22f), V(.03f * (k & 1 ? 1 : -1), 1.20f + k * .05f, -.42f - k * .22f), .01f, .01f, .002f); }
        if (what == 1) { f.paint(DK, MT_STEEL), f.beam(V(-.55f, .12f, 0), V(.55f, .12f, 0), .07f, .07f); for (int k = 0; k < 4; k++) lampAt(f, V(-.42f + k * .28f, .15f, .09f), .095f, V(1, .85f, .5f)); }
        if (what == 2) { f.paint(V(.50f, .46f, .38f), MT_HULL), f.both([&](float s) { f.path({ V(s * .1f, 0, 0), V(s * .45f, .25f, .05f), V(s * .62f, .65f, .15f) }, .045f, 10), f.path({ V(s * .45f, .25f, .05f), V(s * .75f, .35f, .2f) }, .032f, 8); }), f.paint(DK, MT_STEEL), f.cyl(V(-.14f, 0, 0), V(.14f, 0, 0), .07f, .07f, 12); }
        if (what == 3) { f.paint(V(.38f, .08f, .05f), MT_HULL); for (int k = -1; k <= 1; k++) f.cyl(V(k * .30f, .0f, 0), V(k * .30f, .42f, 0), .135f, .135f, 16, .03f), f.paint(DK, MT_STEEL), f.cyl(V(k * .30f, .42f, 0), V(k * .30f, .47f, 0), .05f, .05f, 10), f.paint(V(.38f, .08f, .05f), MT_HULL); }
        if (what == 4) { f.paint(MIDG, MT_STEEL), f.turned(V(0, 0, 0), V(0, .5f, 0), { { .28f, 0 }, { .26f, .1f }, { .10f, .16f }, { .08f, .42f }, { .0f, .5f } }, 16), f.at(V(0, .55f, 0), .6f, [&] { f.turned(V(0, 0, 0), V(0, .12f, .18f), { { .0f, 0 }, { .30f, .10f }, { .42f, .22f }, { .30f, .12f }, { 0, .02f } }, 22); }); }
        if (what == 5) { f.paint(DK, MT_RUBBER); f.ring(V(0, .14f, 0), V(0, 1, 0), .36f, .13f, 24, 10), f.paint(MIDG, MT_STEEL), f.cyl(V(0, .10f, 0), V(0, .20f, 0), .24f, .24f, 16); }
    });
}

// ---- the giants. part -1 is what never breaks; the others are made around the middle of their piece
static void bigGun(Forge& f, int a, vec3 h, int barrels, float l) { // a turret that fills its piece
    f.own();
    if (a == 0) f.taper(V(0, 0, 0), V(h.x * 1.9f, h.y * 1.7f, h.z * 1.7f), .74f, .80f, -h.z * .1f, .22f), f.own(MT_ARMOR, .8f), f.both([&](float s) { f.box(V(s * h.x * .98f, -h.y * .2f, h.z * .1f), V(.35f, h.y * 1.1f, h.z * 1.2f), .1f); });
    else if (a == 1) body(f, { { -h.z * .9f, 0, 0, h.x * .55f, h.y * .5f, 2.3f }, { -h.z * .4f, 0, 0, h.x * .95f, h.y * .9f, 2.6f }, { h.z * .3f, 0, 0, h.x * .95f, h.y * .88f, 2.6f }, { h.z * .95f, 0, 0, h.x * .6f, h.y * .5f, 2.3f } }, V(0, 0, 0), 28), f.paint(DK * 1.5f, MT_STEEL), body(f, { { -h.z * .12f, 0, 0, h.x * .97f, h.y * .92f, 2.6f }, { h.z * .06f, 0, 0, h.x * .99f, h.y * .93f, 2.6f } }, V(0, 0, 0), 28), f.own(MT_ARMOR, .7f), f.box(V(0, h.y * .86f, -h.z * .3f), V(h.x * .7f, .5f, h.z * .6f), .12f);
    else f.side({ { -h.z * .9f, -h.y * .8f }, { h.z * .7f, -h.y * .8f }, { h.z * 1.0f, -h.y * .3f }, { -h.z * .1f, h.y * .85f }, { -h.z * .8f, h.y * .7f } }, -h.x * .9f, h.x * .9f, .2f), f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.beam(V(s * h.x * .91f, -h.y * .3f, h.z * .8f), V(s * h.x * .91f, h.y * .3f, -h.z * .7f), .12f, .06f, .01f); });
    f.paint(MIDG, MT_STEEL), f.cyl(V(0, -h.y * 1.4f, 0), V(0, -h.y * .8f, 0), tmin(h.x, h.z) * .85f, tmin(h.x, h.z) * .8f, 28, .1f);
    for (int i = 0; i < barrels; i++) {
        const float x = (i - (barrels - 1) * .5f) * h.x * 1.2f / tmax(1, barrels - 1) * (barrels > 1), r = barrels > 2 ? .26f : .34f;
        f.paint(MIDG * .8f, MT_ARMOR), f.cyl(V(x, 0, h.z * .6f), V(x, 0, h.z * 1.15f), r * 1.9f, r * 1.6f, 20, .06f), f.paint(DK * 1.3f, MT_GUN), f.muzzle(V(x, 0, h.z), V(x, 0, h.z + l), r, r * .6f, 18), f.cyl(V(x, 0, h.z + l * .45f), V(x, 0, h.z + l * .62f), r * 1.35f, r * 1.35f, 18, .05f), f.cyl(V(x, 0, h.z + l - .9f), V(x, 0, h.z + l - .1f), r * 1.4f, r * 1.3f, 18, .05f);
    }
}
static void bigTrack(Forge& f, vec3 h, int a) { // around its own middle, with a skirt over it
    f.track(0, h.x * 1.7f, -h.z + h.y, h.z - h.y, -h.y, h.y * .92f);
    f.own(MT_ARMOR, .85f);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 6; i++) { const float w = 2 * (h.z - h.y * .6f) / 6, z = -h.z + h.y * .6f + w * (i + .5f); f.box(V(s * (h.x * .98f), h.y * .52f, z), V(.22f, h.y * (a == 2 ? .8f : .95f), w - .12f), .06f); }
    f.box(V(0, h.y * 1.02f, 0), V(h.x * 2.1f, .28f, h.z * 1.72f), .1f);
}
static void heart(Forge& f, vec3 h, vec3 glow) { // what has to be hit in the end: a glowing core in a cage
    f.paint(DK, MT_TECH), f.box(V(0, -h.y * .8f, 0), V(h.x * 1.8f, h.y * .35f, h.z * 1.8f), .15f), f.box(V(0, h.y * .8f, 0), V(h.x * 1.8f, h.y * .35f, h.z * 1.8f), .15f);
    f.paint(glow, MT_GLOW), f.ball(V(0, 0, 0), V(h.x * .55f, h.y * .62f, h.z * .6f), 24, 14), f.paint(MIDG, MT_STEEL);
    for (int i = 0; i < 8; i++) { const float q = i * PI / 4 + .39f; f.cyl(V(cosf(q) * h.x * .8f, -h.y * .7f, sinf(q) * h.z * .8f), V(cosf(q) * h.x * .8f, h.y * .7f, sinf(q) * h.z * .8f), .24f, .24f, 12); }
    for (int k = -1; k <= 1; k++) f.both([&](float s) { f.beam(V(s * h.x * .82f, k * h.y * .3f, -h.z * .7f), V(s * h.x * .82f, k * h.y * .3f, h.z * .7f), .16f, .22f, .03f); });
}
static void windows(Forge& f, vec3 a, vec3 b, int n, vec3 size) { f.paint(V(1, .80f, .45f), MT_GLOW); for (int i = 0; i < n; i++) f.box(mix(a, b, n > 1 ? i / (n - 1.0f) : .5f), size, .01f); }
static void stair(Forge& f, vec3 a, vec3 b) { f.paint(DK * 1.5f, MT_STEEL), f.both([&](float s) { f.beam(a + V(0, 0, s * .35f), b + V(0, 0, s * .35f), .07f, .07f); }); for (int i = 0; i <= 10; i++) f.beam(mix(a, b, i / 10.0f) - V(0, 0, .35f), mix(a, b, i / 10.0f) + V(0, 0, .35f), .05f, .05f); }
static void fence(Forge& f, vec3 a, vec3 b) { // a railing, for the size of things
    f.paint(DK * 1.6f, MT_STEEL), f.pipe(a + V(0, 1, 0), b + V(0, 1, 0), .035f, 6), f.pipe(a + V(0, .5f, 0), b + V(0, .5f, 0), .025f, 6);
    const int n = tmax(1, (int)(len(b - a) / 2));
    for (int i = 0; i <= n; i++) f.pipe(mix(a, b, (float)i / n), mix(a, b, (float)i / n) + V(0, 1, 0), .03f, 6);
}
static void clutter(Forge& f, vec3 c, float w, float l, int n, u32 r) { // what stands around on a deck of w by l: vents, hatches, lockers, pipes, lamps
    for (int i = 0; i < n; i++) {
        const float x = (rnd01(r) - .5f) * w, z = ((i + .2f + .6f * rnd01(r)) / n - .5f) * l, k = rnd01(r), s = .8f + .6f * rnd01(r);
        f.at(c + V(x, 0, z), rnd01(r) < .5f ? 0 : PI / 2, [&] {
            if (k < .25f) f.paint(DK * 1.5f, MT_STEEL), f.box(V(0, .35f * s, 0), V(1.5f * s, .7f * s, 1.1f * s), .08f), f.paint(DK * .5f, MT_STEEL), [&] { for (int j = -2; j <= 2; j++) f.box(V(j * .24f * s, .72f * s, 0), V(.12f * s, .05f, .85f * s), .01f); }();
            else if (k < .45f) f.own(MT_ARMOR, .7f), f.turned(V(0, 0, 0), V(0, .35f, 0), { { .75f * s, 0 }, { .75f * s, .2f }, { .55f * s, .34f }, { 0, .36f } }, 16), f.paint(MIDG, MT_STEEL), f.ring(V(0, .5f, 0), V(0, 1, 0), .28f * s, .04f, 16, 6);
            else if (k < .65f) f.own(MT_HULL, .85f), f.box(V(0, .5f * s, 0), V(.9f * s, 1.0f * s, 2.0f * s), .07f), f.paint(DK, MT_STEEL), f.both([&](float q) { f.box(V(q * .46f * s, .5f * s, .4f * s), V(.03f, .7f * s, .7f * s), .01f); });
            else if (k < .85f) f.paint(MIDG, MT_STEEL), f.path({ V(-.3f, 0, -1.6f * s), V(-.3f, .4f, -1.6f * s), V(-.3f, .4f, 1.6f * s), V(-.3f, 0, 1.6f * s) }, .12f, 10), f.path({ V(.15f, 0, -1.3f * s), V(.15f, .3f, -1.3f * s), V(.15f, .3f, 1.3f * s), V(.15f, 0, 1.3f * s) }, .09f, 10);
            else f.paint(DK * 1.4f, MT_STEEL), f.cyl(V(0, 0, 0), V(0, 2.2f * s, 0), .09f, .06f, 8), f.box(V(0, 2.25f * s, .1f), V(.5f, .22f, .3f), .04f), f.paint(V(1, .88f, .6f), MT_GLOW), f.box(V(0, 2.22f * s, .27f), V(.4f, .13f, .03f), .01f);
        });
    }
}
static void giant(Forge& f, int n, int part) {
    const int a = n / 3;
    const Piece* P = PIECE[n];
    if (part >= 0) {
        const Piece& q = P[part];
        const vec3 h = q.h;
        if (q.what == GP_HEART) { heart(f, n == 8 ? V(2.6f, 3.4f, 2.6f) : h * .92f, n == 8 ? V(.9f, .97f, 1) : a == 0 ? V(1, .38f, .10f) : a == 1 ? V(.55f, 1, .35f) : V(.45f, .8f, 1)); if (n == 8) f.paint(V(.9f, .97f, 1), MT_GLOW), f.ring(V(0, 0, 0), V(0, 1, 0), 3.6f, .12f, 40, 8), f.ring(V(0, 0, 0), V(1, 0, .4f), 3.5f, .09f, 40, 8); return; }
        if (n == 4 && q.what == GP_MOVE) return; // the legs are drawn one by one
        if (q.what == GP_MOVE && (n < 3)) { bigTrack(f, h, a); return; }
        if (q.what == GP_GUN && n != 2 && n != 5 && n != 8) { bigGun(f, a, h, n == 0 ? 3 : n == 4 && part == 0 ? 2 : n == 7 ? 3 : 2, n == 0 ? 6.5f : n == 6 ? 4.0f : 3.6f); return; }
        if (n == 0) { // the bridge
            f.own(), f.taper(V(0, -1, 0), V(6.4f, 5.4f, 6.8f), .82f, .84f, -.3f, .2f), f.own(MT_ARMOR, .8f), f.taper(V(0, 2.4f, .2f), V(6.6f, 1.6f, 6.4f), .9f, .9f, 0, .15f);
            for (int s = 0; s < 4; s++) f.at(V(0, 0, 0), s * PI / 2, [&] { windows(f, V(-2, 2.5f, 3.12f), V(2, 2.5f, 3.12f), 6, V(.6f, .5f, .12f)); });
            f.paint(DK, MT_STEEL), f.cyl(V(1.2f, 3, -1), V(1.2f, 8.5f, -1), .16f, .07f, 10), f.cyl(V(-1.5f, 3, -1.4f), V(-1.5f, 7, -1.4f), .12f, .05f, 10), f.beam(V(-.8f, 5.6f, -1), V(3.2f, 5.6f, -1), .12f, .12f), f.beam(V(.2f, 6.9f, -1), V(2.2f, 6.9f, -1), .10f, .10f), f.turned(V(-1.5f, 5.5f, -1.4f), V(-1.5f, 5.9f, -.9f), { { 0, 0 }, { .8f, .25f }, { 1.1f, .6f }, { .8f, .3f }, { 0, .1f } }, 20);
            f.paint(V(1, .15f, .06f), MT_GLOW), f.ball(V(1.2f, 8.6f, -1), V(.2f, .2f, .2f), 10, 6);
        }
        if (n == 1) { // the ram
            f.own(MT_ARMOR, .8f);
            for (int s = -1; s <= 1; s += 2) slab(f, V(0, h.y * .8f, 2.4f), V(0, -h.y * .95f, 3.4f), V(s * h.x, h.y * .95f, -1.6f), V(s * h.x, -h.y * .95f, -.8f), .8f, .7f, .15f);
            f.paint(V(.9f, .62f, .10f), MT_HAZARD), f.both([&](float s) { slab(f, V(0, -h.y * .66f, 3.66f), V(0, -h.y * .96f, 3.84f), V(s * h.x * 1.01f, -h.y * .62f, -.52f), V(s * h.x * 1.01f, -h.y * .96f, -.36f), .3f, .3f, .06f); });
            f.paint(DK * 1.4f, MT_STEEL);
            for (int i = 0; i < 5; i++) f.both([&](float s) { f.at(V(s * (.9f + i * 1.45f), -.4f + (i & 1) * 2.2f, 2.9f - i * .78f), s * .48f, [&] { f.turned(V(0, 0, 0), V(0, 0, 1.5f), { { .62f, 0 }, { .5f, .3f }, { .16f, 1.3f }, { 0, 1.5f } }, 10); }); });
            f.both([&](float s) { f.cyl(V(s * 3.5f, 1.5f, .5f), V(s * 3.5f, 1.8f, -3.2f), .42f, .42f, 16), f.cyl(V(s * 3.5f, -2, .5f), V(s * 3.5f, -1.6f, -3.2f), .42f, .42f, 16); });
        }
        if (n == 2 && q.what == GP_GUN) { // the rail: two bars with rings around them
            f.own(), f.taper(V(0, -.4f, -12), V(4.6f, 4.4f, 14), .8f, .94f, .3f, .25f);
            f.paint(DK * 1.5f, MT_GUN), f.both([&](float s) { f.box(V(s * .85f, 0, 4), V(.75f, 1.9f, 33), .12f); }), f.paint(BRASS, MT_STEEL);
            for (int i = 0; i < 9; i++) f.turned(V(0, 0, -4 + i * 2.9f), V(0, 0, -3.1f + i * 2.9f), { { 1.5f, 0 }, { 1.95f, .1f }, { 1.95f, .8f }, { 1.5f, .9f }, { 1.4f, .45f }, { 1.5f, 0 } }, a == 0 ? 8 : 24);
            f.paint(V(1, .55f, .2f), MT_GLOW), f.box(V(0, 0, 6), V(.10f, .5f, 28), .02f), f.own(MT_ARMOR, .8f), f.box(V(0, 0, 20.2f), V(3.6f, 3.0f, 1.2f), .2f);
        }
        if (n == 2 && q.what == GP_OWN) { for (int i = 0; i < 5; i++) {
            const float z = -5 + i * 2.5f; // capacitors: ribbed, in a frame, with a bus bar over their heads
            f.paint(MIDG * .8f, MT_STEEL), f.cyl(V(0, -2.6f, z), V(0, 2.1f, z), .92f, .92f, 20, .1f), f.paint(DK, MT_RUBBER);
            for (int j = 0; j < 7; j++) f.ring(V(0, -2.0f + j * .62f, z), V(0, 1, 0), .94f, .11f, 20, 6);
            f.paint(BRASS * .7f, MT_STEEL), f.cyl(V(0, 2.1f, z), V(0, 2.7f, z), .34f, .28f, 14, .04f), f.paint(V(1, .55f, .2f), MT_GLOW), f.ring(V(0, 2.16f, z), V(0, 1, 0), .55f, .05f, 18, 6);
            if (i == 4) f.paint(BRASS * .7f, MT_STEEL), f.box(V(0, 2.7f, 0), V(.5f, .18f, 11.4f), .04f), f.own(MT_ARMOR, .74f), f.box(V(0, -2.5f, 0), V(2.5f, .5f, 12.6f), .1f), f.both([&](float s) { f.beam(V(s * 1.15f, -2.5f, 6.2f), V(s * 1.15f, 2.3f, 6.2f), .22f, .22f, .04f), f.beam(V(s * 1.15f, -2.5f, -6.2f), V(s * 1.15f, 2.3f, -6.2f), .22f, .22f, .04f), f.beam(V(s * 1.15f, 2.3f, -6.2f), V(s * 1.15f, 2.3f, 6.2f), .22f, .22f, .04f); });
        } }
        if (n == 3 && q.what == GP_MOVE) { // the drill, lying along z
            f.paint(MIDG, MT_STEEL), f.turned(V(0, 0, -5.5f), V(0, 0, 6.5f), { { 4.9f, 0 }, { 5.0f, 1.5f }, { 4.4f, 4 }, { 2.9f, 8 }, { 1.1f, 11 }, { 0, 12 } }, 28), f.paint(V(.40f, .36f, .28f), MT_ARMOR);
            for (int k = 0; k < 3; k++) { vec3 was; for (int i = 0; i <= 34; i++) { const float t = i / 34.0f, q_ = k * 2 * PI / 3 + t * 9, R = lerpf(5.15f, .7f, t * t * .6f + t * .4f); const vec3 p = V(cosf(q_) * R, sinf(q_) * R, lerpf(-4.2f, 6.1f, t)); if (i) f.beam(was, p + norm(p - was) * .1f, .95f - .6f * t, .5f, .08f); was = p; } }
        }
        if (n == 3 && q.what == GP_OWN) f.own(MT_ARMOR, .8f), f.box(V(0, 0, 0), V(2.2f, 4.6f, 7), .2f), f.paint(V(.9f, .62f, .10f), MT_HAZARD), f.box(V(part == 3 ? 1.12f : -1.12f, 0, 0), V(.14f, 3.6f, 5.6f), .04f), f.own(), f.box(V(part == 3 ? 1.2f : -1.2f, 0, 0), V(.12f, 3.0f, 5.0f), .04f);
        if (n == 5 && q.what == GP_GUN) { // combs the drones come out of
            f.own(MT_HULL, .9f), body(f, { { -h.z, 0, 0, h.x * .45f, h.y * .45f, 2 }, { -h.z * .5f, 0, 0, h.x * .92f, h.y * .92f, 2.2f }, { h.z * .4f, 0, 0, h.x * .95f, h.y * .95f, 2.2f }, { h.z, 0, 0, h.x * .5f, h.y * .5f, 2 } }, V(0, 0, 0), 24);
            for (int j = 0; j < 4; j++) for (int i = 0; i < 3; i++) { const vec3 c = V((i - 1) * 1.7f + (j & 1) * .85f - .4f, -h.y * .90f, (j - 1.5f) * 1.6f); f.paint(DK, MT_TECH), f.cyl(c + V(0, .8f, 0), c - V(0, .25f, 0), .86f, .86f, 6, .1f), f.paint(V(1, .7f, .15f), MT_GLOW), f.cyl(c - V(0, .2f, 0), c - V(0, .32f, 0), .55f, .5f, 6, .02f); }
        }
        if (n == 5 && q.what == GP_MOVE) f.both([&](float s) { ductFan(f, V(0, 0, s * 2.4f), 2.1f, 1); }), f.paint(DK, MT_STEEL), f.beam(V(part == 3 ? -5 : 5, -.6f, 0), V(0, 0, 0), .7f, .5f, .1f);
        if (n == 6 && q.what == GP_MOVE) { f.own(MT_HULL, .9f), f.box(V(0, 1.0f, 0), V(h.x * 1.9f, 1.2f, h.z * 2), .3f); for (int i = 0; i < 3; i++) f.own(MT_HULL, .85f), f.turned(V(0, -h.y, (i - 1) * 4.5f), V(0, 1, (i - 1) * 4.5f), { { 1.5f, 0 }, { 2.05f, .4f }, { 2.1f, 2.6f }, { 1.6f, 3.4f } }, 28), f.paint(LAMP[2], MT_GLOW), f.turned(V(0, -h.y + .25f, (i - 1) * 4.5f), V(0, -h.y + .26f, (i - 1) * 4.5f), { { 0, 0 }, { 1.5f, 0 } }, 28); }
        if (n == 6 && part == 4) f.own(), f.side({ { -4, -4.4f }, { 4.6f, -4.4f }, { 2.6f, 4.0f }, { -2.6f, 4.4f } }, -1.6f, 1.6f, .25f), windows(f, V(0, 2.6f, 3.0f), V(0, 2.6f, 3.0f), 1, V(2.6f, .7f, .3f)), windows(f, V(1.62f, 2.8f, -1.6f), V(1.62f, 2.8f, 1.8f), 5, V(.1f, .5f, .5f)), windows(f, V(-1.62f, 2.8f, -1.6f), V(-1.62f, 2.8f, 1.8f), 5, V(.1f, .5f, .5f)), f.paint(DK, MT_STEEL), f.cyl(V(0, 4, -1), V(0, 9, -1.4f), .14f, .05f, 10), f.ring(V(0, 6, -1.15f), V(0, 1, 0), 1.3f, .09f, 28, 8);
        if (n == 6 && part == 5) f.own(MT_HULL, .9f), f.box(V(0, 1.6f, 0), V(12, .6f, 12), .15f), f.both([&](float s) { f.box(V(s * 5.7f, 0, 0), V(.6f, 3.6f, 12), .15f); }), f.paint(V(.9f, .8f, .5f), MT_GLOW), f.both([&](float s) { f.box(V(s * 4.9f, 1.25f, 0), V(.2f, .08f, 11), .02f); }), f.paint(V(.9f, .62f, .1f), MT_HAZARD), f.box(V(0, 1.6f, 6.05f), V(12, .5f, .1f), .02f);
        if (n == 7 && q.what == GP_OWN) f.own(MT_HULL, .9f), f.turned(V(0, -6, 0), V(0, 6, 0), { { 1.8f, 0 }, { 1.5f, 1 }, { .8f, 4 }, { .6f, 9.6f }, { .9f, 10.2f } }, 6), f.paint(LAMP[2], MT_GLOW), f.ball(V(0, 5.2f, 0), V(.85f, .85f, .85f), 18, 10), f.paint(MIDG, MT_STEEL), f.ring(V(0, 5.2f, 0), V(0, 1, 0), 1.5f, .14f, 28, 8), f.ring(V(0, 5.2f, 0), V(1, 0, 0), 1.35f, .10f, 28, 8);
        if (n == 7 && q.what == GP_MOVE) { f.own(MT_HULL, .9f), f.turned(V(0, -1.3f, 0), V(0, 1.2f, 0), { { 7.2f, 0 }, { 9.8f, .3f }, { 10.4f, 1.2f }, { 9.6f, 2.2f }, { 7.4f, 2.5f }, { 7.2f, 0 } }, 40), f.paint(LAMP[2], MT_GLOW), f.turned(V(0, -1.34f, 0), V(0, -1.33f, 0), { { 7.5f, 0 }, { 9.5f, 0 } }, 40), f.ring(V(0, .15f, 0), V(0, 1, 0), 10.42f, .09f, 48, 6); }
        if (n == 8 && part == 0) { f.paint(V(.35f, .55f, .68f), MT_GLASS), f.ball(V(0, -.4f, 0), V(2.5f, 2.5f, 2.5f), 28, 16), f.paint(V(.9f, .97f, 1), MT_GLOW), f.ball(V(0, -1.9f, 0), V(1.3f, 1.3f, 1.3f), 20, 12), f.paint(BRASS, MT_STEEL); for (int i = 0; i < 4; i++) f.ring(V(0, -.4f, 0), V(cosf(i * PI / 4), 0, sinf(i * PI / 4)), 2.62f, .11f, 36, 8); f.own(), f.turned(V(0, 1.3f, 0), V(0, 3.2f, 0), { { 2.4f, 0 }, { 2.0f, .8f }, { 1.5f, 1.9f } }, 28); }
        if (n == 8 && q.what == GP_MOVE) { f.own(MT_HULL, .9f), f.turned(V(0, -1, 0), V(0, 1, 0), { { 6.1f, 0 }, { 7.4f, .3f }, { 7.7f, 1 }, { 7.4f, 1.7f }, { 6.1f, 2 }, { 6.1f, 0 } }, 44), f.paint(LAMP[2], MT_GLOW), f.ring(V(0, 0, 0), V(0, 1, 0), 7.72f, .08f, 48, 6), f.paint(MIDG, MT_STEEL); for (int i = 0; i < 6; i++) { const float q_ = i * PI / 3; f.beam(V(cosf(q_) * 2, 0, sinf(q_) * 2), V(cosf(q_) * 6.3f, 0, sinf(q_) * 6.3f), .5f, .7f, .1f); } }
        if (n == 8 && part == 3) for (int i = 0; i < 6; i++) f.at(V(0, 0, 0), i * PI / 3 + .5f, [&] { f.paint(V(.62f, .66f, .70f), MT_STEEL), slab(f, V(-1.3f, 1.9f, 4.2f), V(-1.3f, -1.9f, 4.9f), V(1.3f, 1.9f, 4.2f), V(1.3f, -1.9f, 4.9f), .14f, .14f, .04f), f.paint(DK, MT_STEEL), f.beam(V(0, 0, 1.8f), V(0, 0, 4.4f), .25f, .25f, .04f); });
        return;
    }
    // ---- the bodies
    f.own();
    if (n == 0) { // three decks, like a ship
        f.side({ { -23, 4 }, { 22, 4 }, { 25, 7 }, { 21, 10.5f }, { -22, 10.5f }, { -24.5f, 8 } }, -7.2f, 7.2f, .5f), f.own(MT_ARMOR, .88f), f.taper(V(0, 12.3f, -3.5f), V(11, 3.8f, 27), .88f, .94f, 0, .3f), f.taper(V(0, 15.6f, -1), V(8, 3.0f, 15), .9f, .94f, 0, .25f), f.box(V(0, 19, -5), V(5.4f, 5, 5.6f), .2f);
        f.both([&](float s) { for (int i = 0; i < 7; i++) f.own(MT_ARMOR, i & 1 ? .74f : .82f), f.box(V(s * 7.35f, 7.3f, -18 + i * 5.9f), V(.5f, 5.0f, 5.4f), .12f); windows(f, V(s * 5.46f, 12.6f, -14), V(s * 5.46f, 12.6f, 7), 12, V(.14f, .45f, .5f)); fence(f, V(s * 6.9f, 10.5f, -21), V(s * 6.9f, 10.5f, 20)); stair(f, V(s * 7.7f, 2.5f, -10), V(s * 7.7f, 10.5f, -7)); });
        f.paint(MIDG * .8f, MT_STEEL), f.both([&](float s) { for (int i = 0; i < 2; i++) f.cyl(V(s * 2.3f, 14, -11.5f - i * 2.6f), V(s * 2.3f, 21 - i, -12.2f - i * 2.6f), .85f, .75f, 20, .1f); });
        for (int i = 0; i < 2; i++) f.paint(MIDG, MT_STEEL), f.cyl(V(0, 10.4f, i ? -15.0f : 14.0f), V(0, 12, i ? -15.0f : 14.0f), 3.8f, 3.6f, 32, .15f);
        f.cyl(V(0, 15, 3), V(0, 16.4f, 3), 3.4f, 3.2f, 32, .15f);
        f.both([&](float s) { clutter(f, V(s * 6.2f, 10.5f, -2), .8f, 34, 9, 11 + (int)s), clutter(f, V(s * 4.3f, 14.2f, -6), .8f, 18, 6, 21 + (int)s); });
        clutter(f, V(0, 10.5f, 19.3f), 8, 2, 3, 5), clutter(f, V(0, 10.5f, -20.6f), 8, 2, 3, 6);
        f.own(MT_ARMOR, .8f), f.both([&](float s) { for (int i = 0; i < 4; i++) f.at(V(s * 6.1f, 11.6f, -14 + i * 8.5f), 0, [&] { f.cyl(V(0, -1.1f, 0), V(0, .1f, 0), .7f, .6f, 14, .05f), f.box(V(s * .2f, .4f, 0), V(1.3f, .8f, 1.2f), .1f), f.paint(DK * 1.3f, MT_GUN), f.muzzle(V(s * .8f, .45f, .25f), V(s * 2.6f, .6f, .25f), .10f, .06f, 10), f.muzzle(V(s * .8f, .45f, -.25f), V(s * 2.6f, .6f, -.25f), .10f, .06f, 10), f.own(MT_ARMOR, .8f); }); });
        f.paint(V(.9f, .62f, .10f), MT_HAZARD), f.box(V(0, 4.3f, 22.6f), V(13.6f, .5f, .5f), .08f), f.paint(DK * 1.4f, MT_STEEL), f.both([&](float s) { f.ring(V(s * 5.4f, 7.8f, 24.2f), V(s, 0, 1), .8f, .18f, 18, 8), f.path({ V(s * 7.5f, 9.8f, -22), V(s * 7.9f, 9.8f, -10), V(s * 7.9f, 9.8f, 8), V(s * 7.5f, 9.8f, 19) }, .16f, 10); });
    }
    if (n == 1) {
        f.side({ { -17, 3.4f }, { 15, 3.4f }, { 16.5f, 8 }, { 12, 11.2f }, { -4, 11.2f }, { -7, 13.5f }, { -16, 13.5f }, { -18, 8 } }, -5.6f, 5.6f, .45f), f.own(MT_ARMOR, .8f), f.both([&](float s) { f.box(V(s * 5.7f, 7.6f, -2), V(.5f, 4.6f, 24), .15f); stair(f, V(s * 6.1f, 3, -10), V(s * 6.1f, 11.2f, -8)); fence(f, V(s * 5.3f, 11.2f, -3.5f), V(s * 5.3f, 11.2f, 11)); });
        f.paint(DK * 1.3f, MT_STEEL), f.both([&](float s) { f.cyl(V(s * 3.5f, 6.5f, 10), V(s * 3.5f, 6.5f, 17), .7f, .7f, 20), f.cyl(V(s * 3, 13, -13), V(s * 3, 17, -13.6f), .6f, .55f, 18); }), f.own(), f.taper(V(0, 12.9f, 3), V(5, 3.4f, 5), .8f, .8f, .2f, .2f), windows(f, V(-1.6f, 13.3f, 5.55f), V(1.6f, 13.3f, 5.55f), 4, V(.6f, .6f, .2f));
        f.paint(V(.02f, .02f, .022f), MT_TECH), f.box(V(0, 6.2f, -17.6f), V(7, 5, 1), .1f), f.paint(V(1, .85f, .6f), MT_GLOW), f.box(V(0, 8.5f, -18.0f), V(5, .2f, .2f), .03f); // where people come out
        f.both([&](float s) { clutter(f, V(s * 4.2f, 11.2f, 4), 1, 13, 5, 31 + (int)s), clutter(f, V(s * 4.0f, 13.5f, -11), 1, 8, 3, 37 + (int)s); f.paint(DK * 1.4f, MT_STEEL), f.path({ V(s * 6.1f, 10.2f, -14), V(s * 6.2f, 10.2f, 6), V(s * 4.5f, 9.0f, 15) }, .22f, 12); f.own(MT_ARMOR, .74f); for (int i = 0; i < 4; i++) f.box(V(s * 6.0f, 7.6f, -10.6f + i * 6), V(.3f, 3.6f, 4.6f), .1f); });
    }
    if (n == 2) {
        f.side({ { -25, 4 }, { 20, 4 }, { 23, 6.5f }, { 18, 9 }, { -12, 9.5f }, { -14, 13 }, { -24, 13 }, { -26, 9 } }, -4.8f, 4.8f, .4f), f.own(MT_ARMOR, .8f), f.both([&](float s) { f.taper(V(s * 2.6f, 11.5f, 2), V(1.6f, 6, 5), .7f, .7f, 0, .2f), f.taper(V(s * 2.6f, 11.2f, 14), V(1.4f, 5, 4), .7f, .7f, 0, .2f); fence(f, V(s * 4.5f, 9.2f, -11), V(s * 4.5f, 9, 17)); stair(f, V(s * 5.2f, 3, -14), V(s * 5.2f, 9.5f, -12)); });
        f.taper(V(0, 14.6f, -21), V(5.5f, 3.4f, 5), .8f, .8f, 0, .2f), windows(f, V(-2, 15, -18.55f), V(2, 15, -18.55f), 5, V(.5f, .5f, .2f)), f.paint(DK, MT_RUBBER), f.both([&](float s) { f.path({ V(s * 1.5f, 12, -17), V(s * 3.6f, 13.5f, -10), V(s * 2, 15, -6) }, .35f, 10); });
        f.both([&](float s) { clutter(f, V(s * 3.9f, 9.1f, 3), .8f, 26, 8, 41 + (int)s); f.own(MT_ARMOR, .76f); for (int i = 0; i < 6; i++) f.box(V(s * 4.9f, 6.6f, -20 + i * 7), V(.35f, 3.6f, 5.6f), .1f); });
    }
    if (n == 3) {
        body(f, { { -20, 0, -.5f, 3.4f, 3.2f, 2.4f }, { -17, 0, 0, 5.2f, 4.8f, 2.6f }, { -4, 0, 0, 5.8f, 5.4f, 2.8f }, { 8, 0, 0, 5.6f, 5.2f, 2.6f }, { 14, 0, 0, 5.1f, 5.0f, 2.1f }, { 15.5f, 0, 0, 4.7f, 4.7f, 2 } }, V(0, 5.5f, 0), 36);
        f.paint(BRASS, MT_STEEL); for (float z : { -16.0f, -9.0f, 1.0f, 9.0f }) f.turned(V(0, 5.5f, z), V(0, 5.5f, z + .9f), { { 5.5f, 0 }, { 5.95f, .15f }, { 5.95f, .75f }, { 5.5f, .9f } }, 36);
        for (int i = 0; i < 6; i++) f.at(V(0, 5.5f, 0), 0, [&] { const float q_ = i * PI / 3 + PI / 6; f.paint(DK * 1.4f, MT_TREAD), f.beam(V(cosf(q_) * 5.7f, sinf(q_) * 5.4f, -14), V(cosf(q_) * 5.7f, sinf(q_) * 5.4f, 7), 1.5f, 1.0f, .1f); });
        f.paint(V(1, .8f, .45f), MT_GLOW), f.both([&](float s) { for (int i = 0; i < 6; i++) f.ball(V(s * 5.35f, 7.8f, -12 + i * 3.1f), V(.3f, .5f, .5f), 12, 8); });
        f.paint(MIDG * .8f, MT_STEEL), f.both([&](float s) { f.cyl(V(s * 2, 10, -15), V(s * 2.2f, 13.5f, -16.5f), .6f, .5f, 16); });
    }
    if (n == 4) {
        body(f, { { -11, 0, -.3f, 2.6f, 2.2f, 2.2f }, { -8, 0, 0, 5.0f, 3.9f, 2.5f }, { -1, 0, 0, 6.0f, 4.2f, 2.6f }, { 6, 0, .3f, 5.0f, 3.6f, 2.5f }, { 9.5f, 0, 1, 2.8f, 2.2f, 2.3f } }, V(0, 17, 0), 32);
        f.paint(DK * 1.5f, MT_STEEL), body(f, { { -4.6f, 0, 0, 5.65f, 4.22f, 2.6f }, { -3.9f, 0, 0, 5.75f, 4.26f, 2.6f } }, V(0, 17, 0), 32), body(f, { { 2.2f, 0, .1f, 5.72f, 4.12f, 2.6f }, { 2.9f, 0, .1f, 5.62f, 4.06f, 2.6f } }, V(0, 17, 0), 32);
        f.both([&](float s) { f.paint(DK, MT_TECH), f.box(V(s * 5.85f, 18.2f, -.9f), V(.5f, 1.1f, 5.6f), .15f), windows(f, V(s * 6.12f, 18.2f, -3), V(s * 6.12f, 18.2f, 1.2f), 6, V(.06f, .5f, .5f)); f.own(MT_ARMOR, .72f), slab(f, V(s * 3.4f, 20.6f, 4.6f), V(s * 3.4f, 20.9f, -5), V(s * 6.5f, 17.4f, 3.6f), V(s * 6.6f, 17.3f, -4), .4f, .3f, .1f); });
        clutter(f, V(0, 21, 1.6f), 3, 4.5f, 3, 61),f.paint(MIDG, MT_STEEL), f.both([&](float s) { for (int i = -1; i <= 1; i++) f.ball(V(s * 5.6f, 15.5f, i * 6.5f), V(1.9f, 1.9f, 1.9f), 20, 12); }), f.cyl(V(0, 11, 2), V(0, 14, 2), 1.3f, 1.8f, 24, .1f), f.cyl(V(0, 16, 9), V(0, 15.6f, 11), 1.8f, 1.5f, 20, .1f);
        f.paint(MIDG * .8f, MT_STEEL), f.both([&](float s) { f.path({ V(s * 2, 20, -7), V(s * 2.4f, 24, -8), V(s * 2.4f, 25.5f, -9.6f) }, .5f, 14); });
    }
    if (n == 5) {
        body(f, { { -15, 0, -1, 1.2f, 1.0f, 2 }, { -12, 0, -.5f, 4.2f, 2.8f, 2.3f }, { -4, 0, -.3f, 7.2f, 4.4f, 2.5f }, { 4, 0, 0, 7.4f, 4.8f, 2.5f }, { 11, 0, .6f, 5.0f, 3.6f, 2.3f }, { 15, 0, 1.2f, 1.9f, 1.4f, 2 } }, V(0, 1, 0), 36);
        // bands that lie on the hull, a flat deck along the back with masts and vents, a bridge in the nose, and wings that carry the combs and the fans
        const float W[6][4] = { { -15, 1.2f, 1.0f, -1 }, { -12, 4.2f, 2.8f, -.5f }, { -4, 7.2f, 4.4f, -.3f }, { 4, 7.4f, 4.8f, 0 }, { 11, 5.0f, 3.6f, .6f }, { 15, 1.9f, 1.4f, 1.2f } };
        auto band = [&](float z, float l) {
            int i = 0;
            while (i < 4 && W[i + 1][0] < z) i++;
            auto sec = [&](float at) { const float t = (at - W[i][0]) / (W[i + 1][0] - W[i][0]); return V(lerpf(W[i][1], W[i + 1][1], t) + .14f, lerpf(W[i][2], W[i + 1][2], t) + .14f, lerpf(W[i][3], W[i + 1][3], t)); };
            const vec3 p = sec(z), q = sec(z + l);
            body(f, { { z, 0, p.z, p.x, p.y, 2.5f }, { z + l, 0, q.z, q.x, q.y, 2.5f } }, V(0, 1, 0), 36);
        };
        f.paint(DK * 1.5f, MT_STEEL), band(-9.5f, .7f), band(-1, .8f), band(6, .7f);
        f.own(MT_ARMOR, .74f), f.taper(V(0, 5.2f, 0), V(5.6f, 2.2f, 15), .86f, .92f, 0, .25f), f.both([&](float s) { fence(f, V(s * 2.3f, 6.3f, -6.6f), V(s * 2.3f, 6.3f, 6.4f)); slab(f, V(s * 6.0f, 1.6f, 7), V(s * 6.0f, 1.4f, -6), V(s * 9.5f, .9f, 4.5f), V(s * 9.5f, .8f, -4.5f), .9f, .5f, .15f); });
        clutter(f, V(0, 6.3f, 0), 3, 12, 7, 71), f.paint(DK * 1.4f, MT_STEEL), f.cyl(V(0, 6, -6), V(0, 11, -6.8f), .16f, .06f, 10), f.beam(V(-1.4f, 9, -6.5f), V(1.4f, 9, -6.5f), .10f, .10f);
        f.own(MT_ARMOR, .8f), f.taper(V(0, 3.6f, 11.4f), V(5.2f, 2.0f, 4.6f), .78f, .7f, -.5f, .2f), f.paint(V(.02f, .03f, .035f), MT_GLASS), f.box(V(0, 3.95f, 13.2f), V(3.9f, .55f, .5f), .06f), f.both([&](float s) { f.box(V(s * 2.3f, 3.95f, 11.5f), V(.3f, .5f, 2.4f), .05f); }), f.own(MT_ARMOR, .7f), f.taper(V(0, 4.5f, 11.7f), V(5.4f, .35f, 4.8f), .9f, .85f, 0, .08f), f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * .7f, 3.66f, 13.46f), V(s * .65f, 4.24f, 13.42f), .09f, .06f, .01f); });
        f.paint(DK, MT_TECH), f.both([&](float s) { f.cyl(V(s * 2.6f, .6f, -12.4f), V(s * 2.9f, .6f, -15.2f), 1.25f, 1.0f, 24, .1f); }), f.paint(V(1, .62f, .25f), MT_GLOW), f.both([&](float s) { f.cyl(V(s * 2.9f, .6f, -15.1f), V(s * 2.91f, .6f, -15.25f), .78f, .74f, 20, .02f); });
    }
    if (n == 6) {
        f.side({ { -27, 1 }, { -22, -2.6f }, { 16, -2.6f }, { 29, 1.2f }, { 29, 2.2f }, { 20, 3.6f }, { -26, 3.6f } }, -9.5f, 9.5f, .6f);
        f.both([&](float s) { slab(f, V(s * 9, 1.5f, 15), V(s * 9, 1.5f, -24), V(s * 14, 1.8f, 2), V(s * 14, 1.8f, -22), 2.2f, 1.0f, .25f); fence(f, V(s * 9, 3.6f, -24), V(s * 9, 3.6f, 18)); windows(f, V(s * 9.56f, .6f, -18), V(s * 9.56f, .6f, 12), 18, V(.14f, .5f, .7f)); });
        f.paint(V(.055f, .058f, .062f), MT_TREAD), f.box(V(1.5f, 3.68f, -2), V(12, .14f, 42), .04f), f.paint(V(.75f, .75f, .70f), MT_HULL); for (int i = 0; i < 8; i++) f.box(V(1.5f, 3.77f, -19 + i * 5), V(.3f, .03f, 2.6f), .005f);
        f.paint(LAMP[2], MT_GLOW), f.both([&](float s) { f.box(V(1.5f + s * 5.7f, 3.78f, -2), V(.14f, .04f, 40), .008f); });
        clutter(f, V(-6.9f, 3.6f, 9), 1.6f, 14, 6, 51), clutter(f, V(-6.9f, 3.6f, -17), 1.6f, 12, 5, 53), clutter(f, V(8.2f, 3.6f, -4), .5f, 30, 6, 55);
        f.both([&](float s) { f.own(MT_ARMOR, .8f); for (int i = 0; i < 7; i++) f.box(V(s * 9.5f, -1.0f, -19 + i * 5.2f), V(.3f, 1.8f, 4.4f), .1f); });
        f.at(V(0, 3.7f, 0), 0, [&] { for (int i = 0; i < 3; i++) f.at(V(4.8f, .1f, -18 + i * 6.5f), .3f, [&] { const Xf old = f.m; f.m = mul(f.m, aimXf(V(0, 1.0f, 0), 0)); interceptor(f, 2); f.m = old; }); }); // three of its own parked on it
    }
    if (n == 7) {
        f.turned(V(0, 3, 0), V(0, 12.5f, 0), { { 7.0f, 0 }, { 7.3f, 1.2f }, { 5.6f, 3.6f }, { 4.6f, 4.2f } }, 12), f.own(MT_ARMOR, .85f);
        for (int i = 0; i < 6; i++) f.at(V(0, 0, 0), i * PI / 3, [&] { slab(f, V(-1.5f, 6.2f, 6.3f), V(-1.5f, 3.0f, 7.9f), V(1.5f, 6.2f, 6.3f), V(1.5f, 3.0f, 7.9f), .4f, .4f, .1f); });
        f.paint(MIDG, MT_STEEL); for (int i = 0; i < 3; i++) { const float q_ = i * 2 * PI / 3 + PI / 2; f.beam(V(0, 13, 0), V(cosf(q_) * 7.8f, 12.5f, sinf(q_) * 7.8f), .5f, .5f, .08f); }
        f.cyl(V(0, 11.8f, 0), V(0, 14.5f, 0), 3.2f, 1.6f, 24, .2f), f.paint(LAMP[2], MT_GLOW), f.ring(V(0, 14.2f, 0), V(0, 1, 0), 1.9f, .1f, 32, 8);
    }
    if (n == 8) {
        f.turned(V(0, -10, 0), V(0, 19, 0), { { .6f, 0 }, { 1.9f, 1.2f }, { 1.9f, 5 }, { 2.9f, 8 }, { 3.3f, 13 }, { 2.9f, 18 }, { 1.6f, 21.5f }, { 1.6f, 22 } }, 32), f.paint(MIDG, MT_STEEL);
        for (int i = 0; i < 4; i++) f.at(V(0, 0, 0), i * PI / 2, [&] { f.path({ V(0, 11.6f, 1.4f), V(0, 13, 4.2f), V(0, 17, 4.6f), V(0, 20.5f, 2), V(0, 24, 0) }, .28f, 12); f.own(MT_HULL, .9f), slab(f, V(0, 8, 2.6f), V(0, -3, 2.2f), V(0, 6, 5.8f), V(0, -1, 5.0f), .35f, .2f, .08f), f.paint(MIDG, MT_STEEL); });
        windows(f, V(0, 4.5f, 3.3f), V(0, -1, 3.05f), 5, V(.8f, .4f, .3f)), windows(f, V(0, 4.5f, -3.3f), V(0, -1, -3.05f), 5, V(.8f, .4f, .3f));
    }
}
static const float STILT_A = 11.5f, STILT_B = 12.5f; // a leg of the walker: thigh and shin, both hang from their upper end
static void stiltLeg(Forge& f, int lower) {
    const float L = lower ? STILT_B : STILT_A;
    if (!lower) f.own(), f.turned(V(0, 0, 0), V(0, -L, 0), { { 1.2f, 0 }, { 1.5f, 2 }, { 1.0f, 8 }, { .9f, L } }, 20), f.paint(MIDG, MT_STEEL), f.ball(V(0, -L, 0), V(1.35f, 1.35f, 1.35f), 20, 12), f.both([&](float s) { f.cyl(V(s * 1.3f, -1.5f, .2f), V(s * 1.0f, -L + 1, .3f), .28f, .2f, 12); });
    else f.own(MT_HULL, .9f), f.turned(V(0, 0, 0), V(0, -L + .9f, 0), { { .95f, 0 }, { 1.25f, 1.6f }, { .7f, 6 }, { .5f, L - .9f } }, 20), f.paint(MIDG, MT_STEEL), f.turned(V(0, -L, 0), V(0, -L + 1.3f, 0), { { 2.1f, 0 }, { 2.1f, .35f }, { .9f, 1.0f }, { .5f, 1.3f } }, 20), f.paint(BRASS, MT_STEEL), f.ring(V(0, -1.6f, 0), V(0, 1, 0), 1.25f, .14f, 24, 8);
}

// ---- what a mason builds: as Game::workBoxes has the blocks
static void bags(Forge& f, vec3 a, vec3 b, int rows, u32& r) { // a wall of sandbags from a to b
    const float l = len(b - a);
    const vec3 d = (b - a) * (1 / l);
    for (int j = 0; j < rows; j++)
        for (float t = j & 1 ? .24f : 0; t < l - .1f; t += .47f) {
            const vec3 c = a + d * (t + .23f) + V(0, .11f + j * .20f, 0) + V(rnd01(r) - .5f, 0, rnd01(r) - .5f) * .04f;
            f.paint(CANVAS * (.8f + .4f * rnd01(r)), MT_BURLAP), f.at(c, aimYaw(d) + (rnd01(r) - .5f) * .15f, [&] { f.ball(V(0, 0, 0), V(.17f, .125f, .27f), 10, 6); });
        }
}
static void works(Forge& f, int k) {
    u32 r = 60 + k;
    const vec3 conc = V(.42f, .41f, .39f), plank = V(.33f, .23f, .13f);
    auto boards = [&](vec3 c, vec3 s, bool up) { // planks side by side, across x
        const int n = tmax(1, (int)((up ? s.x : s.y) / .24f));
        for (int i = 0; i < n; i++) { const float t = (i + .5f) / n - .5f; f.paint(plank * (.8f + .4f * rnd01(r)), MT_BARK), up ? f.box(c + V(t * s.x, 0, 0), V(s.x / n - .015f, s.y, s.z), .012f) : f.box(c + V(0, t * s.y, 0), V(s.x, s.y / n - .015f, s.z), .012f); }
    };
    if (k == W_LOW) { bags(f, V(-1.6f, 0, .10f), V(1.6f, 0, .10f), 4, r), bags(f, V(-1.5f, 0, -.14f), V(1.5f, 0, -.14f), 3, r), bags(f, V(-1.35f, .78f, 0), V(1.35f, .78f, 0), 1, r); }
    if (k == W_HIGH) {
        f.paint(conc, MT_CONCRETE), f.box(V(0, .60f, 0), V(3.6f, 1.24f, .44f), .04f), f.box(V(0, 2.2f, 0), V(3.6f, .80f, .44f), .04f), f.both([&](float s) { f.box(V(s * 1.55f, 1.5f, 0), V(.5f, .72f, .44f), .03f); }), f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * 1.1f, 2.2f, -.24f), V(s * 1.1f, 0, -1.1f), .10f, .10f), f.box(V(s * .9f, 1.3f, .24f), V(.08f, 2.5f, .05f), .01f); }), f.paint(V(.9f, .62f, .1f), MT_HAZARD), f.box(V(0, .22f, .225f), V(3.2f, .2f, .02f), .004f);
    }
    if (k == W_RAMP) {
        f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * 1.05f, .05f, -2.4f), V(s * 1.05f, 2.25f, 2.3f), .12f, .16f), f.beam(V(s * 1.05f, 0, 2.3f), V(s * 1.05f, 2.3f, 2.3f), .12f, .12f), f.beam(V(s * 1.05f, 0, 0), V(s * 1.05f, 1.2f, .1f), .10f, .10f), f.beam(V(s * 1.05f, 0, 2.2f), V(s * 1.05f, 1.2f, .1f), .07f, .07f); });
        for (int i = 0; i < 20; i++) { const float t = (i + .5f) / 20; f.paint(plank * (.8f + .4f * rnd01(r)), MT_BARK), f.at(V(0, .12f + 2.28f * t, -2.4f + 4.8f * t), 0, [&] { f.box(V(0, 0, 0), V(2.4f, .07f, .24f), .012f); }, .443f); }
    }
    if (k == W_NEST) { for (int j = 0; j < 2; j++) bags(f, V(-1.9f, 0, 1.28f + j * .24f), V(1.9f, 0, 1.28f + j * .24f), 5, r); f.both([&](float s) { bags(f, V(s * 1.78f, 0, -1.3f), V(s * 1.78f, 0, 1.2f), 5, r); }); f.paint(DK, MT_STEEL), f.box(V(0, 1.14f, 1.4f), V(1.6f, .05f, .3f), .012f), crate(f, V(1.2f, .2f, .7f), V(.6f, .36f, .4f), V(.20f, .21f, .15f)); }
    if (k == W_TOWER) {
        f.paint(WOODC, MT_BARK);
        for (int i = 0; i < 4; i++) f.cyl(V(i & 1 ? 1.7f : -1.7f, 0, i & 2 ? 1.7f : -1.7f), V(i & 1 ? 1.7f : -1.7f, 4.8f, i & 2 ? 1.7f : -1.7f), .15f, .13f, 10);
        for (int i = 0; i < 4; i++) f.at(V(0, 0, 0), i * PI / 2, [&] { f.beam(V(-1.7f, .4f, 1.7f), V(1.7f, 4.3f, 1.7f), .10f, .08f), f.beam(V(1.7f, .4f, 1.72f), V(-1.7f, 4.3f, 1.72f), .10f, .08f); });
        for (int i = 0; i < 16; i++) f.paint(plank * (.8f + .4f * rnd01(r)), MT_BARK), f.box(V(-1.78f + i * .237f, 4.93f, 0), V(.22f, .09f, 3.8f), .012f);
        boards(V(0, 5.45f, 1.8f), V(3.8f, .86f, .08f), false), f.at(V(0, 5.45f, 0), PI / 2, [&] { boards(V(0, 0, 1.8f), V(3.8f, .86f, .08f), false), boards(V(0, 0, -1.8f), V(3.8f, .86f, .08f), false); });
        f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * .55f, 0, -6.7f), V(s * .55f, 4.5f, -2.3f), .09f, .14f); });
        for (int i = 0; i < 9; i++) f.paint(plank * (.8f + .4f * rnd01(r)), MT_BARK), f.box(V(0, .5f * (i + 1) - .05f, -6.4f + .5f * i), V(1.1f, .08f, .44f), .012f);
        bags(f, V(-1.4f, 5.0f, 1.55f), V(1.4f, 5.0f, 1.55f), 3, r);
    }
    if (k == W_BUNKER) {
        f.paint(conc, MT_CONCRETE), f.box(V(0, .6f, 2), V(5.2f, 1.2f, .5f), .05f), f.box(V(0, 2.35f, 2), V(5.2f, .7f, .5f), .05f), f.both([&](float s) { f.box(V(s * 2.4f, 1.35f, 0), V(.5f, 2.7f, 4.4f), .05f), f.box(V(s * 1.6f, 1.35f, -2), V(2, 2.7f, .5f), .05f); }), f.taper(V(0, 2.9f, 0), V(5.6f, .36f, 4.9f), .92f, .92f, 0, .06f);
        f.paint(DK, MT_STEEL), f.box(V(0, 1.98f, 2.28f), V(4.4f, .07f, .1f), .01f), f.box(V(0, 1.22f, 2.28f), V(4.4f, .07f, .1f), .01f), f.both([&](float s) { f.box(V(s * .62f, 1.35f, -2.28f), V(.08f, 2.6f, .08f), .01f); });
        bags(f, V(-2.2f, 3.05f, 1.7f), V(2.2f, 3.05f, 1.7f), 1, r), bags(f, V(-2.4f, 0, 2.42f), V(2.4f, 0, 2.42f), 2, r), f.paint(V(1, .75f, .4f), MT_GLOW), f.box(V(0, 2.6f, 0), V(.5f, .05f, .16f), .01f);
    }
}

// ---- what people carry, seen in the space of the chest: y .535 is the shoulder, -z the back. Every class has its own, and every army puts it on differently
static void gearOf(Forge& f, int j, int a) {
    const vec3 cloth = CLOTHES[a] * .8f, web = V(.10f, .095f, .085f);
    auto pouch = [&](vec3 c, vec3 s) { f.paint(cloth, MT_CLOTH), f.box(c, s, .012f), f.paint(web, MT_CLOTH), f.box(c + V(0, s.y * .32f, (c.z > 0 ? 1 : -1) * s.z * .52f), V(s.x * 1.02f, s.y * .34f, .008f), .003f); };
    auto pad = [&](float s, float big) { // on the shoulder
        f.own();
        if (a == 0) f.at(V(s * .225f, .555f, -.005f), 0, [&] { f.taper(V(0, 0, 0), V(.13f * big, .10f * big, .19f * big), .7f, .8f, 0, .018f); });
        else if (a == 1) f.ball(V(s * .215f, .535f, -.005f), V(.085f * big, .075f * big, .10f * big), 14, 8);
        else slab(f, V(s * .13f, .605f, .075f), V(s * .13f, .605f, -.085f), V(s * .30f, .530f, .060f * big), V(s * .30f, .530f, -.070f * big), .022f, .016f, .006f);
    };
    if (j >= 1 && j <= 5) { // those five have a sculpted pack already: only what the army adds
        if (j == J_HEAVY) pad(1, 1.35f), pad(-1, 1.35f);
        else if (j != J_RECON) pad(1, .9f);
    }
    if (j == J_RIFLE) { // a small pack with a blanket on it, and a radio
        pad(1, 1), pad(-1, 1);
        f.paint(cloth, MT_CLOTH), f.taper(V(0, .36f, -.20f), V(.30f, .34f, .15f), .9f, .8f, 0, .03f), f.paint(CANVAS, MT_BURLAP), f.capsule(V(-.16f, .585f, -.205f), V(.16f, .585f, -.205f), .062f, .062f, 12), f.paint(web, MT_CLOTH), f.both([&](float s) { f.ring(V(s * .09f, .585f, -.205f), V(1, 0, 0), .064f, .007f, 14, 6); });
        f.paint(DK, MT_TECH), f.box(V(.17f, .42f, -.20f), V(.055f, .17f, .09f), .01f), f.cyl(V(.18f, .5f, -.21f), V(.20f, .86f, -.24f), .006f, .003f, 6);
        for (int i = -1; i <= 1; i++) pouch(V(i * .095f, .17f, .135f), V(.075f, .12f, .05f));
    }
    if (j == J_SABO) { // flat and dark, charges and a coil of wire
        f.paint(DK * 1.2f, MT_CLOTH), f.taper(V(0, .38f, -.175f), V(.27f, .36f, .09f), .85f, .8f, 0, .025f), f.paint(BRASS, MT_STEEL);
        for (int i = 0; i < 4; i++) f.ring(V(.0f, .40f, -.232f - i * .010f), V(0, 0, 1), .085f - i * .006f, .008f, 20, 6);
        for (int i = 0; i < 3; i++) f.paint(V(.34f, .10f, .05f), MT_HULL), f.cyl(V(-.09f + i * .045f, .12f, .13f), V(-.09f + i * .045f, .25f, .135f), .019f, .019f, 10, .004f);
        f.paint(DK, MT_TECH), f.box(V(.10f, .19f, .135f), V(.09f, .12f, .03f), .006f), f.paint(V(1, .2f, .08f), MT_GLOW), f.box(V(.12f, .225f, .152f), V(.014f, .014f, .004f), .001f);
    }
    if (j == J_SHIELD) { // the generator on the back, a plate at either shoulder
        pad(1, 1.5f), pad(-1, 1.5f);
        f.paint(MIDG, MT_ARMOR), f.taper(V(0, .36f, -.22f), V(.36f, .46f, .16f), .82f, .8f, 0, .03f), f.paint(DK, MT_TECH), f.cyl(V(0, .40f, -.29f), V(0, .40f, -.345f), .105f, .095f, 20, .01f), f.paint(LAMP[a], MT_GLOW), f.ring(V(0, .40f, -.345f), V(0, 0, 1), .070f, .010f, 24, 6);
        f.paint(DK, MT_STEEL), f.both([&](float s) { f.cyl(V(s * .15f, .14f, -.24f), V(s * .15f, .62f, -.24f), .032f, .032f, 12), f.path({ V(s * .15f, .6f, -.24f), V(s * .23f, .66f, -.12f), V(s * .25f, .60f, .02f) }, .012f); });
    }
    if (j == J_CREWMAN) { // a harness, an oxygen bottle, a hose
        f.paint(V(.44f, .24f, .05f), MT_CLOTH), f.both([&](float s) { f.beam(V(s * .09f, .60f, -.13f), V(s * .11f, .10f, -.145f), .045f, .012f, .003f), f.beam(V(s * .10f, .58f, .115f), V(s * .10f, .14f, .135f), .045f, .012f, .003f); });
        f.paint(V(.50f, .48f, .42f), MT_HULL), f.capsule(V(-.05f, .20f, -.195f), V(-.05f, .46f, -.195f), .055f, .055f, 14), f.paint(DK, MT_RUBBER), f.path({ V(-.05f, .52f, -.195f), V(.06f, .57f, -.19f), V(.13f, .56f, -.06f), V(.10f, .48f, .12f) }, .013f), f.paint(DK, MT_TECH), f.box(V(.10f, .44f, .135f), V(.07f, .09f, .03f), .006f);
        pouch(V(-.10f, .16f, .135f), V(.09f, .12f, .05f));
    }
    if (j == J_MASON) { // planks, a shovel, a roll of wire netting
        f.paint(DK, MT_STEEL), f.both([&](float s) { f.beam(V(s * .13f, .08f, -.17f), V(s * .13f, .74f, -.19f), .022f, .022f, .004f); });
        for (int i = 0; i < 4; i++) f.paint(WOODC * (1 + .2f * i), MT_BARK), f.at(V(-.03f, .44f + .01f * i, -.215f - i * .024f), 0, [&] { f.box(V(0, 0, 0), V(.11f, .70f - .05f * i, .020f), .003f); });
        f.paint(WOODC, MT_BARK), f.cyl(V(.13f, .10f, -.235f), V(.13f, .74f, -.235f), .014f, .014f, 8), f.paint(MIDG, MT_STEEL), f.taper(V(.13f, .83f, -.235f), V(.13f, .19f, .012f), .8f, 1, 0, .004f), f.paint(CANVAS, MT_BURLAP), f.capsule(V(-.17f, .12f, -.22f), V(.17f, .12f, -.22f), .06f, .06f, 12);
        for (int i = -1; i <= 1; i += 2) pouch(V(i * .10f, .16f, .14f), V(.10f, .13f, .06f));
        pad(1, 1);
    }
    if (a == 1 && j != J_RECON) f.paint(CLOTHES[1] * .7f, MT_BURLAP), f.ring(V(0, .625f, -.01f), V(0, 1, .15f), .098f, .034f, 18, 8); // a scarf
    if (a == 2) f.paint(MIDG, MT_ARMOR), f.turned(V(0, .585f, -.005f), V(0, .64f, -.01f), { { .125f, 0 }, { .135f, .01f }, { .118f, .055f }, { .108f, .05f }, { .125f, 0 } }, 20); // a collar
}
// ---- the trophy hall: 26 x 44 m inside, 8 m high, open toward +z
static void hallPart(Forge& f, int k) {
    const vec3 conc = V(.33f, .325f, .31f), dark = V(.060f, .064f, .070f);
    if (k == 0) {
        f.paint(conc * .55f, MT_CONCRETE), f.box(V(0, -.3f, 0), V(27.6f, .6f, 45.6f), .02f);
        f.paint(dark, MT_TREAD), f.both([&](float s) { f.box(V(s * 3.1f, .006f, -1), V(2.0f, .014f, 38), .004f); }); // the way through
        f.paint(BRASS * .8f, MT_STEEL), f.both([&](float s) { f.box(V(s * 2.02f, .008f, -1), V(.07f, .018f, 38), .004f), f.box(V(s * 4.18f, .008f, -1), V(.07f, .018f, 38), .004f); });
        f.paint(conc, MT_CONCRETE), f.both([&](float s) { f.box(V(s * 13.3f, 4, 0), V(.6f, 8.2f, 45.6f), .03f); }), f.box(V(0, 4, -22.3f), V(27, 8.2f, .6f), .03f);
        f.paint(conc * .7f, MT_CONCRETE), f.box(V(0, 8.3f, 0), V(27.6f, .6f, 46.4f), .05f);
        for (int i = 0; i < 9; i++) { // ribs: a pillar on either side and a girder across, lamps between them
            const float z = -21 + i * 5.25f;
            f.paint(conc * .82f, MT_CONCRETE), f.both([&](float s) { if (i == 0 || i == 1 || i == 7 || i == 8) f.box(V(s * 12.7f, 4, z), V(.7f, 8, .8f), .06f); else f.box(V(s * 12.75f, 6.5f, z), V(.6f, 3, .8f), .06f); });
            f.paint(dark * 1.4f, MT_STEEL), f.box(V(0, 7.75f, z), V(25.4f, .12f, .5f), .02f), f.box(V(0, 7.35f, z), V(25.4f, .12f, .5f), .02f), f.box(V(0, 7.55f, z), V(25.4f, .4f, .08f), .01f);
            if (i < 8) for (int s = -1; s <= 1; s++) f.paint(dark, MT_STEEL), f.box(V(s * 8.0f, 7.2f, z + 2.6f), V(.5f, .14f, 2.4f), .03f), f.paint(V(1, .84f, .60f), MT_GLOW), f.box(V(s * 8.0f, 7.12f, z + 2.6f), V(.3f, .04f, 2.2f), .01f);
        }
        f.both([&](float s) { // the colors of the army between the pillars, and the boards for guns and tags
            for (float z : { -18.4f, 18.4f }) f.own(MT_CLOTH, .9f), f.box(V(s * 12.94f, 4.6f, z), V(.05f, 5.0f, 2.3f), .01f), f.paint(BRASS * .8f, MT_STEEL), f.cyl(V(s * 12.85f, 7.15f, z - 1.35f), V(s * 12.85f, 7.15f, z + 1.35f), .05f, .05f, 12), f.own(MT_CLOTH, 1.5f), f.box(V(s * 12.91f, 4.6f, z), V(.03f, 1.0f, 1.0f), .01f);
            f.paint(dark, MT_SHEET), f.box(V(s * 12.95f, 2.25f, 0), V(.10f, 2.9f, 9.4f), .03f), f.paint(dark * 2, MT_STEEL);
            for (float y : { .8f, 3.7f }) f.beam(V(s * 12.88f, y, -4.75f), V(s * 12.88f, y, 4.75f), .10f, .10f, .02f);
            for (float z : { -4.72f, 4.72f }) f.beam(V(s * 12.88f, .8f, z), V(s * 12.88f, 3.7f, z), .10f, .10f, .02f);
            f.paint(V(1, .84f, .60f), MT_GLOW), f.box(V(s * 12.72f, 3.92f, 0), V(.10f, .05f, 9.0f), .01f), f.paint(dark, MT_STEEL), f.box(V(s * 12.74f, 3.99f, 0), V(.22f, .09f, 9.4f), .02f);
        });
        f.paint(dark, MT_SHEET), f.box(V(0, 2.5f, -21.97f), V(14.6f, 2.9f, .10f), .03f), f.paint(dark * 2, MT_STEEL);
        for (float y : { 1.05f, 3.95f }) f.beam(V(-7.3f, y, -21.9f), V(7.3f, y, -21.9f), .10f, .10f, .02f);
        f.both([&](float s) { f.beam(V(s * 7.3f, 1.05f, -21.9f), V(s * 7.3f, 3.95f, -21.9f), .10f, .10f, .02f); });
        f.paint(V(1, .84f, .60f), MT_GLOW), f.box(V(0, 4.17f, -21.72f), V(14.2f, .05f, .10f), .01f), f.paint(dark, MT_STEEL), f.box(V(0, 4.24f, -21.74f), V(14.6f, .09f, .22f), .02f);
        // the window: nothing but frames, a rail and the land far below
        f.paint(dark * 1.3f, MT_STEEL);
        for (int i = 0; i <= 6; i++) f.beam(V(-13 + i * 4.333f, 0, 22.2f), V(-13 + i * 4.333f, 8, 22.2f), .26f, .34f, .03f);
        f.box(V(0, .3f, 22.2f), V(26.4f, .6f, .5f), .05f), f.box(V(0, 5.9f, 22.2f), V(26.4f, .16f, .3f), .03f), f.pipe(V(-13, 1.1f, 21.9f), V(13, 1.1f, 21.9f), .045f, 10);
        for (int i = 0; i <= 12; i++) f.pipe(V(-13 + i * 2.166f, .6f, 21.9f), V(-13 + i * 2.166f, 1.1f, 21.9f), .03f, 8);
        // where you stand yourself, and the stele of the wars
        f.paint(dark * 1.3f, MT_ARMOR), f.cyl(V(5.2f, 0, 18), V(5.2f, .22f, 18), 1.25f, 1.25f, 40, .03f), f.cyl(V(5.2f, .22f, 18), V(5.2f, .41f, 18), 1.0f, 1.0f, 40, .03f), f.paint(BRASS, MT_STEEL), f.ring(V(5.2f, .23f, 18), V(0, 1, 0), 1.1f, .025f, 48, 8);
        f.paint(dark * 1.2f, MT_ROCK), f.taper(V(-5.2f, 1.2f, 18), V(1.6f, 2.4f, .5f), .92f, .8f, 0, .04f), f.paint(BRASS * .8f, MT_STEEL);
        for (int i = 0; i < 7; i++) f.box(V(-5.2f, 2.0f - i * .2f, 17.735f + i * .0045f - .03f), V(1.15f - (i % 3) * .14f, .035f, .03f), .004f);
        f.box(V(-5.2f, .05f, 18), V(2.0f, .1f, .9f), .02f);
    }
    if (k == 1) { // a plinth, in the colors of whoever built the giant
        f.paint(dark * 1.4f, MT_CONCRETE), f.box(V(0, .07f, 0), V(3.1f, .14f, 4.3f), .03f), f.taper(V(0, .48f, 0), V(2.8f, .74f, 4.0f), .97f, .98f, 0, .04f), f.paint(dark, MT_ARMOR), f.box(V(0, .875f, 0), V(3.0f, .07f, 4.2f), .02f);
        f.own(MT_ARMOR, 1.1f), f.box(V(0, .78f, 0), V(2.92f, .06f, 4.12f), .01f), f.paint(BRASS * .8f, MT_STEEL), f.box(V(0, .52f, -2.0f), V(.9f, .24f, .03f), .008f);
    }
    if (k == 2) { // two tags on a chain
        f.paint(STEELC * .9f, MT_STEEL), f.at(V(-.05f, -.14f, .035f), 0, [&] { f.box(V(0, 0, 0), V(.17f, .28f, .014f), .006f); }), f.box(V(.06f, -.18f, .018f), V(.17f, .28f, .014f), .006f);
        f.own(MT_ARMOR, 1.6f), f.box(V(-.05f, -.22f, .044f), V(.17f, .05f, .006f), .002f), f.paint(dark, MT_STEEL);
        for (int i = 0; i < 4; i++) f.box(V(-.05f, -.07f - i * .032f, .043f), V(.12f - (i & 1) * .03f, .009f, .004f), .001f);
        f.paint(STEELC * .7f, MT_STEEL), f.path({ V(-.05f, -.01f, .03f), V(-.05f, .10f, .02f), V(0, .20f, .05f), V(.05f, .10f, .02f), V(.06f, -.04f, .02f) }, .007f, 6), f.cyl(V(0, .185f, -.06f), V(0, .195f, .08f), .012f, .012f, 8);
    }
    if (k == 3) { // a medal, the color of its step
        f.paint(V(.10f, .018f, .016f), MT_CLOTH), f.taper(V(0, .23f, .025f), V(.17f, .24f, .018f), 1, 1, 0, .003f), f.paint(V(.34f, .30f, .22f), MT_CLOTH), f.box(V(0, .23f, .036f), V(.05f, .24f, .004f), .001f);
        f.own(MT_STEEL), f.cyl(V(0, 0, .01f), V(0, 0, .045f), .150f, .145f, 36, .008f), f.ring(V(0, 0, .046f), V(0, 0, 1), .128f, .010f, 36, 8), f.box(V(0, .355f, .03f), V(.20f, .03f, .035f), .006f);
        for (int i = 0; i < 5; i++) { const float q = i * 2 * PI / 5 + PI / 2; f.beam(V(0, 0, .050f), V(cosf(q) * .085f, sinf(q) * .085f, .047f), .036f, .016f, .004f); }
    }
    if (k == 4) f.paint(BRASS * .7f, MT_STEEL), f.cyl(V(0, 0, 0), V(0, 1.2f, 0), .035f, .03f, 14);
}
static void allMachines(Builder& b) {
    Forge f;
    auto put = [&](int m) {
        for (Vtx& v : f.v) if (v.c[3] == 0 || v.c[3] == 64) v.u[0] = 5; // whatever has the army's color can wear a skin
        b.add(m, f), f = Forge();
    };
    auto large = [&] { for (Vtx& v : f.v) if (v.n[3] < MT_TEXTURES) v.n[3] += MT_LARGE; };
    auto plated = [&] { for (Vtx& v : f.v) if (v.n[3] == MT_ARMOR || v.n[3] == MT_HULL) v.n[3] += MT_CRAFT; }; // painted plates as long as a door, not tiles
    for (int a = 0; a < 3; a++) {
        for (int k = 0; k < XKINDS; k++) hullOf(f, k, a), plated(), put(M_HULL0 + k * 3 + a);
        for (int k = 0; k < 5; k++) addOn(f, k, a), plated(), put(M_ADD0 + k * 3 + a);
        rockets12(f, a), plated(), put(M_ROCKETS0 + a);
    }
    for (int k = 0; k < BACKS; k++) truckBack(f, k), plated(), put(M_BACK0 + k);
    topGun(f), plated(), put(M_TOPGUN), flakGun(f), plated(), put(M_FLAKGUN), doorGun(f), plated(), put(M_DOORGUN), rotor(f), put(M_ROTOR);
    f.wheel(V(0, 0, 0), .35f, .25f, 18), put(M_WHEELQ);
    for (int n = 0; n < 9; n++)
        for (int p = -1; p < GPARTS; p++)
            if (p < 0 || PIECE[n][p].name) giant(f, n, p), large(), put(M_GIANT0 + n * (GPARTS + 1) + p + 1);
    stiltLeg(f, 0), large(), put(M_STILT0), stiltLeg(f, 1), large(), put(M_STILT0 + 1);
    for (int k = 0; k < WORKS; k++) {
        if (k == W_TRAPS) { Pak none; prop(f, P_TRAP, none); }
        else works(f, k);
        put(M_WORK0 + k);
    }
    for (int j = 0; j < JOBS; j++) for (int a = 0; a < 3; a++) gearOf(f, j, a), put(M_GEAR0 + j * 3 + a);
    for (int k = 0; k < CRAFTS; k++) for (int n = 0; n < SPECIALS; n++) craftSpecial(f, k, n), plated(), put(M_CSPEC0 + k * SPECIALS + n);
    f.paint(V(.16f, .17f, .18f), MT_STEEL), f.cyl(V(0, 0, 0), V(0, .05f, 0), .075f, .06f, 14), f.paint(DK, MT_TECH), f.cyl(V(0, .05f, 0), V(0, .14f, 0), .035f, .03f, 12), f.paint(V(.3f, .9f, 1), MT_GLOW), f.ball(V(0, .15f, 0), V(.028f, .028f, .028f), 12, 8), put(M_SENSOR);
    for (int k = 0; k < 5; k++) hallPart(f, k), put(M_HALL0 + k);
    // a limb that is not where it belongs: an arm, a leg, a helmet
    f.own(MT_CLOTH, .9f), f.capsule(V(0, 0, 0), V(0, -.27f, .03f), .055f, .045f, 10), f.capsule(V(0, -.27f, .03f), V(0, -.50f, .14f), .045f, .035f, 10), f.paint(V(.05f, .05f, .05f), MT_RUBBER), f.ball(V(0, -.56f, .17f), V(.045f, .06f, .05f), 10, 6), f.paint(V(.26f, .012f, .010f), MT_PLAIN), f.ball(V(0, .03f, 0), V(.050f, .035f, .050f), 10, 6), put(M_LIMB0);
    f.own(MT_CLOTH, .9f), f.capsule(V(0, 0, 0), V(0, -.40f, .03f), .085f, .065f, 12), f.capsule(V(0, -.40f, .03f), V(0, -.76f, -.06f), .062f, .050f, 12), f.paint(V(.05f, .05f, .05f), MT_RUBBER), f.box(V(0, -.84f, .0f), V(.10f, .10f, .27f), .03f), f.paint(V(.26f, .012f, .010f), MT_PLAIN), f.ball(V(0, .05f, 0), V(.080f, .05f, .080f), 10, 6), put(M_LIMB0 + 1);
    f.own(MT_ARMOR), f.ball(V(0, .04f, 0), V(.125f, .135f, .145f), 18, 10), f.paint(V(.02f, .025f, .03f), MT_GLASS), f.ball(V(0, .01f, .05f), V(.10f, .07f, .11f), 14, 8), f.paint(V(.26f, .012f, .010f), MT_PLAIN), f.ball(V(0, -.09f, 0), V(.07f, .04f, .07f), 10, 6), put(M_LIMB0 + 2);
    for (int a = 0; a < 3; a++) { int n = 0; for (int k = 0; k < XKINDS; k++) n = tmax(n, (int)b.range[M_HULL0 + k * 3 + a].count / 3); LOG("  vehicles of army %d: up to %d triangles", a, n); }
    for (int n = 0; n < 9; n++) { u32 sum = 0; for (int p = 0; p <= GPARTS; p++) sum += b.range[M_GIANT0 + n * (GPARTS + 1) + p].count; LOG("  giant %d: %d triangles", n, (int)sum / 3); }
}
