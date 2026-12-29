// machbuild.h - what the machines are made of: the pitching machine, the conveyor belt and the shredder.
// All face +z. The pitching machine's head turns around PM_H, the belt runs from -x to +x, the shredder spits out in front.
#pragma once

enum { MC_PITCH, MC_BELT, MC_SHRED, NMACH };
struct MachDef { const char* name; int price; vec3 half; const char* note; const char* what; };
static const MachDef MACH[NMACH] = {
    { "Pitching machine", 150, { .80f, 2.32f, .80f }, "Throws whatever you own at you. Bring a bat.", "Throws anything up to the size of a crate. Stand in front of it and swing." },
    { "Conveyor belt", 1200, { 4.86f, 2.80f, 1.06f }, "Everything you own, delivered to your fists.", "Brings things past you, even a piano, and takes the rubble away at the other end." },
    { "Shredder", 3000, { 1.04f, 1.75f, 1.32f }, "Toss anything in the top. Keep your hands.", "Two toothed rollers drag down whatever lands in the hopper and chew it to scraps." },
};
static const float DOCK_X = 5.9f, SH_NIP = .62f, SH_Z = .21f, LIFT_Y = 1.02f;         // where the shredder stands next to the belt, height and half distance of its rollers, how far the lift raises things
static const vec3 PM_H = { 0, 1.30f, 0 };                                            // the pivot of the head, and the middle of the barrel
static const float BT_Y = .50f, BT_W = .80f, BT_IN = 3.0f, BT_END = 4.80f, BT_TOP = 2.58f;   // belt height, half width, where the curtains hang, the far ends, top of the openings
static const float CU_L = 2.05f, SLAT = .30f; static const int NSTRIP = 13;
static GMesh g_pmBase, g_pmYoke, g_pmHead, g_pmTire, g_btFrame, g_btSlat, g_btStrip, g_bulb, g_shFrame, g_shRoll, g_btLift;

static void buildPitcher() {
    const u32 gr = rgb(.20f, .36f, .27f), cr = rgb(.88f, .85f, .74f), bk = rgb(.085f, .085f, .09f), st = rgb(.62f, .63f, .64f), dk = rgb(.30f, .31f, .33f);
    {   // the stand: four splayed legs, a column, a cable trailing off
        Forge b; b.mat_(M_PAINT, dk, 0, .10f); b.cyl(V(0, .10f, 0), V(0, .66f, 0), .15f, .13f, 28); b.turn(V(0, .60f, 0), { { 0, 0 }, { .33f, 0 }, { .36f, .02f }, { .36f, .06f }, { 0, .06f } }, ident(), 36, .006f);
        for (int k = 0; k < 4; k++) { float sx = k & 1 ? 1.f : -1.f, sz = k & 2 ? 1.f : -1.f; b.mat_(M_PAINT, dk, 0, .12f); b.tube({ V(sx * .06f, .46f, sz * .06f), V(sx * .36f, .33f, sz * .36f), V(sx * .60f, .05f, sz * .60f) }, .036f, .032f, 14, 6); b.tube({ V(sx * .05f, .16f, sz * .05f), V(sx * .42f, .24f, sz * .42f) }, .016f, .016f, 10, 1);
            b.mat_(M_RUBBER, bk); b.turn(V(sx * .605f, 0, sz * .605f), { { 0, 0 }, { .085f, 0 }, { .080f, .022f }, { .040f, .050f }, { 0, .055f } }, ident(), 24, .005f); }
        for (int k = 0; k < 8; k++) { float a = k * TAU / 8; b.screw(V(cosf(a) * .30f, .66f, sinf(a) * .30f), V(0, 1, 0), .017f); }
        b.mat_(M_RUBBER, rgb(.05f, .05f, .05f)); b.tube({ V(0, .20f, -.12f), V(.02f, .05f, -.28f), V(.10f, .012f, -.45f), V(-.05f, .012f, -.62f), V(.12f, .012f, -.76f) }, .012f, .012f, 10, 8); g_pmBase = b.bake(.004f);
    }
    {   // the fork that carries the head and turns with it
        Forge b; b.mat_(M_PAINT, dk, 0, .12f); b.box(V(0, .690f, 0), V(.63f, .024f, .20f)); for (int s = -1; s <= 1; s += 2) { b.next(); b.box(V(s * .602f, 1.03f, 0), V(.026f, .33f, .115f)); b.next(); b.box(V(s * .50f, .745f, 0), V(.075f, .032f, .03f)); b.mat_(M_STEEL, st, 0, .2f); b.cyl(V(s * .56f, 1.30f, 0), V(s * .665f, 1.30f, 0), .060f, .055f, 24); b.screw(V(s * .665f, 1.30f, 0), V((float)s, 0, 0), .030f); b.mat_(M_PAINT, dk, 0, .12f); } g_pmYoke = b.bake(.006f);
    }
    {   // the head, around its own pivot, throwing along +z
        Forge b; const mat3 F = rotX(PI / 2); b.mat_(M_PAINT, gr, 0, .10f); b.turn(V(0, 0, 0), { { 0, -.66f }, { .30f, -.66f }, { .47f, -.60f }, { .530f, -.50f }, { .530f, .31f }, { .515f, .33f }, { .470f, .33f }, { .462f, .30f }, { .462f, -.10f } }, F, 56, .010f);
        b.mat_(M_RUBBER, rgb(.022f, .022f, .024f)); b.turn(V(0, 0, 0), { { .461f, .29f }, { .455f, -.40f }, { .40f, -.52f }, { 0, -.54f } }, F, 48, 0);
        b.mat_(M_STEEL, st, 0, .15f); for (float z : { -.42f, .20f }) b.torus(V(0, 0, z), V(0, 0, 1), .531f, .013f, 56, 10); b.torus(V(0, 0, .325f), V(0, 0, 1), .492f, .016f, 56, 10);
        for (int k = 0; k < 10; k++) { float a = (k + .5f) * TAU / 10; b.screw(V(cosf(a) * .534f, sinf(a) * .534f, -.11f), V(cosf(a), sinf(a), 0), .013f); }
        for (int s = -1; s <= 1; s += 2) {   // brackets, axles and motors of the two wheels
            b.mat_(M_PAINT, dk, 0, .12f); for (int e = -1; e <= 1; e += 2) { b.next(); vec3 q[8]; for (int i = 0; i < 8; i++) { bool fr = i & 4; q[i] = V(s * (i & 1 ? (fr ? .67f : .56f) : (fr ? .53f : .44f)), e * .165f + (i & 2 ? .014f : -.014f), fr ? .66f : .16f); } b.hexa(q); }
            b.mat_(M_STEEL, st, 0, .2f); b.cyl(V(s * .60f, -.215f, .58f), V(s * .60f, .20f, .58f), .024f, .024f, 18); b.mat_(M_PAINT, rgb(.80f, .62f, .16f), 0, .08f); b.turn(V(s * .60f, .178f, .58f), { { 0, 0 }, { .098f, 0 }, { .104f, .02f }, { .104f, .20f }, { .080f, .235f }, { 0, .240f } }, ident(), 32, .008f); b.mat_(M_PAINT, dk); for (int k = 0; k < 6; k++) b.torus(V(s * .60f, .215f + k * .028f, .58f), V(0, 1, 0), .105f, .0055f, 28, 6);
            b.mat_(M_RUBBER, bk); b.tube({ V(s * .60f, .40f, .53f), V(s * .57f, .44f, .30f), V(s * .46f, .36f, .10f) }, .011f, .011f, 8, 8);
        }
        // the hopper
        const float y0 = .46f, y1 = .985f, a0 = .26f, a1 = .47f, cz = -.13f, t = .010f; b.mat_(M_PAINT, cr, 0, .10f); for (int s = 0; s < 4; s++) { mat3 R = rotY(s * PI / 2); vec3 q[8]; for (int i = 0; i < 8; i++) { float w = i & 2 ? a1 : a0; q[i] = V(0, i & 2 ? y1 : y0, cz) + R * V(i & 1 ? w : -w, 0, w + (i & 4 ? t : -t)); } b.next(); b.hexa(q); }
        b.mat_(M_STEEL, st, 0, .2f); for (int s = 0; s < 4; s++) { mat3 R = rotY(s * PI / 2); b.cyl(V(0, y1, cz) + R * V(-a1, 0, a1), V(0, y1, cz) + R * V(a1, 0, a1), .017f, .017f, 12); b.ball(V(0, y1, cz) + R * V(a1, 0, a1), .019f, 14, 8); } b.mat_(M_PAINT, gr, 0, .1f); b.box(V(0, .475f, cz), V(.29f, .06f, .29f));
        b.mat_(M_PLASTIC, rgb(.60f, .12f, .10f)); { vec3 up = norm(V(0, y1 - y0, a1 - a0)), n = norm(V(0, -(a1 - a0), y1 - y0)); sign(b, "SLUGGER", V(0, lerpf(y0, y1, .56f), cz + lerpf(a0, a1, .56f)) + n * (t + .003f), V(1, 0, 0), up, .0245f, .004f); }
        // the control box, with the post for the warning light on it
        b.mat_(M_PAINT, dk, 0, .08f); b.box(V(-.42f, .56f, .12f), V(.10f, .08f, .06f)); b.mat_(M_STEEL, st); b.cyl(V(-.42f, .63f, .12f), V(-.42f, .70f, .12f), .012f, .012f, 12); b.turn(V(-.42f, .695f, .12f), { { 0, 0 }, { .036f, 0 }, { .036f, .016f }, { 0, .016f } }, ident(), 20, .002f); b.mat_(M_PLASTIC, bk); for (int k = 0; k < 3; k++) b.turn(V(-.475f + k * .055f, .565f, .18f), { { 0, 0 }, { .017f, 0 }, { .014f, .018f }, { 0, .018f } }, F, 16, .002f);
        g_pmHead = b.bake(.005f);
    }
    {   // one wheel, axle along y
        Forge b; b.mat_(M_RUBBER, rgb(.060f, .060f, .062f)); std::vector<V2> p = { { .150f, -.085f }, { .235f, -.100f }, { .262f, -.075f }, { .270f, -.030f }, { .270f, .030f }, { .262f, .075f }, { .235f, .100f }, { .150f, .085f } }; b.turn(V(0, 0, 0), p, ident(), 44, .010f); b.mat_(M_RUBBER, rgb(.035f, .035f, .036f)); for (int k = 0; k < 28; k++) { float a = k * TAU / 28; mat3 R = rotY(a); b.next(); b.box(R * V(.2665f, 0, 0), V(.0060f, .062f, .0055f), R * rotX(k & 1 ? .5f : -.5f)); }
        b.mat_(M_PAINT, cr, 0, .12f); b.turn(V(0, 0, 0), { { 0, -.03f }, { .06f, -.03f }, { .10f, -.045f }, { .152f, -.082f }, { .158f, -.082f }, { .158f, .082f }, { .152f, .082f }, { .10f, .045f }, { .06f, .03f }, { 0, .03f } }, ident(), 36, .004f); for (int k = 0; k < 5; k++) { float a = k * TAU / 5; for (int s = -1; s <= 1; s += 2) { b.screw(V(cosf(a) * .045f, s * .031f, sinf(a) * .045f), V(0, (float)s, 0), .009f); b.hole(V(cosf(a + .6f) * .105f, s * .0495f, sinf(a + .6f) * .105f), V(0, (float)s, 0), .018f); } } g_pmTire = b.bake();
    }
    { Forge b; b.mat_(M_LIGHT, 0xffffffff); b.turn(V(0, 0, 0), { { 0, 0 }, { .030f, 0 }, { .030f, .030f }, { .024f, .050f }, { .012f, .062f }, { 0, .065f } }, ident(), 24, .004f); g_bulb = b.bake(); }
}

static void buildBelt() {
    const u32 pa = rgb(.40f, .46f, .50f), st = rgb(.50f, .52f, .54f), ye = rgb(.86f, .66f, .14f), bk = rgb(.075f, .075f, .078f), dk = rgb(.26f, .27f, .29f);
    Forge b; b.mat_(M_RUBBER, rgb(.055f, .055f, .057f)); b.box(V(0, BT_Y - .012f, 0), V(4.70f, .012f, BT_W)); b.next(); b.box(V(0, .285f, 0), V(4.66f, .006f, BT_W - .02f));   // the belt itself, and its way back underneath
    for (int s = -1; s <= 1; s += 2) {   // side channels with a guard strip on top
        b.mat_(M_PAINT, ye, 0, .10f); b.box(V(0, .415f, s * .848f), V(BT_IN, .095f, .016f)); b.next(); b.box(V(0, .513f, s * .866f), V(BT_IN, .010f, .034f)); b.next(); b.box(V(0, .318f, s * .866f), V(BT_IN, .010f, .034f)); for (int k = 0; k < 14; k++) b.screw(V(-2.86f + k * .44f, .415f, s * .864f), V(0, 0, (float)s), .016f);
        b.mat_(M_STEEL, st, 0, .15f); b.cyl(V(-BT_IN, .560f, s * .866f), V(BT_IN, .560f, s * .866f), .013f, .013f, 12); for (int k = 0; k < 9; k++) b.cyl(V(-2.80f + k * .70f, .52f, s * .866f), V(-2.80f + k * .70f, .560f, s * .866f), .009f, .009f, 10);
    }
    for (int k = 0; k < 9; k++) {   // legs
        float x = -4.60f + k * 1.15f; b.mat_(M_PAINT, dk, 0, .12f); for (int s = -1; s <= 1; s += 2) { b.next(); b.box(V(x, .165f, s * .80f), V(.036f, .155f, .036f)); b.next(); b.box(V(x, .008f, s * .80f), V(.075f, .008f, .065f)); b.screw(V(x + .055f, .016f, s * .80f), V(0, 1, 0), .010f); b.screw(V(x - .055f, .016f, s * .80f), V(0, 1, 0), .010f); } b.next(); b.box(V(x, .11f, 0), V(.022f, .022f, .765f));
    }
    b.mat_(M_STEEL, st, 0, .1f); for (int k = 0; k < 15; k++) { float x = -4.03f + k * .575f; b.cyl(V(x, .315f + .07f, -.83f), V(x, .315f + .07f, .83f), .042f, .042f, 16); }
    // the motor, slung under the middle
    b.mat_(M_PAINT, rgb(.22f, .36f, .52f), 0, .08f); b.cyl(V(1.35f, .165f, .30f), V(1.35f, .165f, .74f), .092f, .092f, 28, .006f); for (int k = 0; k < 12; k++) { float a = k * TAU / 12; b.next(); b.box(V(1.35f + cosf(a) * .097f, .165f + sinf(a) * .097f, .50f), V(.009f, .0025f, .16f), rotZ(a)); } b.mat_(M_PAINT, dk, 0, .1f); b.box(V(1.35f, .175f, .16f), V(.11f, .10f, .14f)); b.mat_(M_RUBBER, bk); b.tube({ V(1.35f, .26f, .60f), V(1.55f, .30f, .66f), V(2.1f, .22f, .70f), V(2.9f, .24f, .74f) }, .011f, .011f, 8, 8);
    // stop button on the rail
    b.mat_(M_PAINT, ye); b.box(V(-2.55f, .62f, .90f), V(.055f, .055f, .040f)); b.mat_(M_PLASTIC, rgb(.72f, .08f, .06f)); b.turn(V(-2.55f, .62f, .94f), { { 0, 0 }, { .016f, 0 }, { .016f, .016f }, { .036f, .020f }, { .036f, .032f }, { .020f, .042f }, { 0, .044f } }, rotX(PI / 2), 26, .003f);
    for (int s = -1; s <= 1; s += 2) {   // the two booths
        const float xc = s * (BT_IN + BT_END) / 2, hw = (BT_END - BT_IN) / 2, yt = 2.74f, z1 = .99f, t = .014f; b.mat_(M_PAINT, pa, 0, .08f);
        for (int e = -1; e <= 1; e += 2) { b.next(); b.box(V(xc, .10f + (yt - .10f) / 2, e * z1), V(hw, (yt - .10f) / 2, t)); } b.next(); b.box(V(s * (BT_END - t), .10f + (yt - .10f) / 2, 0), V(t, (yt - .10f) / 2, z1 - t)); b.next(); b.box(V(xc, yt + .012f, 0), V(hw + .03f, .014f, z1 + .045f));
        b.next(); b.box(V(s * (BT_IN + t), (BT_TOP + yt) / 2, 0), V(t, (yt - BT_TOP) / 2, z1 - t)); for (int e = -1; e <= 1; e += 2) { b.next(); b.box(V(s * (BT_IN + t), (BT_TOP + .10f) / 2, e * .925f), V(t, (BT_TOP - .10f) / 2, .052f)); }
        for (int e = -1; e <= 1; e += 2) {   // black and yellow round the opening
            for (int k = 0; k < 16; k++) { b.mat_(M_PAINT, k & 1 ? ye : bk, 0, .05f); float h = (BT_TOP - .56f) / 16; b.box(V(s * (BT_IN - .003f), .56f + (k + .5f) * h, e * .925f), V(.003f, h / 2, .050f)); }
            // outside: a door with a handle and louvres, corner angles, and the name
            b.mat_(M_PAINT, tint(pa, .90f), 0, .10f); b.box(V(xc + s * .18f, 1.12f, e * (z1 + t + .006f)), V(.56f, .82f, .007f)); b.mat_(M_PAINT, tint(pa, .62f)); for (int k = 0; k < 7; k++) { b.next(); b.box(V(xc + s * .18f, .50f + k * .055f, e * (z1 + t + .017f)), V(.36f, .016f, .006f), rotX(-e * .55f)); } b.mat_(M_STEEL, st, 0, .2f); b.tube({ V(xc - s * .27f, 1.10f, e * (z1 + t + .010f)), V(xc - s * .27f, 1.12f, e * (z1 + t + .055f)), V(xc - s * .27f, 1.32f, e * (z1 + t + .055f)), V(xc - s * .27f, 1.34f, e * (z1 + t + .010f)) }, .010f, .010f, 10, 5);
            for (int k = 0; k < 2; k++) b.cyl(V(xc + s * .748f, .62f + k * .95f, e * (z1 + t + .016f)), V(xc + s * .748f, .74f + k * .95f, e * (z1 + t + .016f)), .013f, .013f, 12); b.mat_(M_PAINT, dk, 0, .15f); for (int k = 0; k < 2; k++) { b.next(); b.box(V(xc + (k ? hw - .012f : -hw + .012f), .10f + (yt - .10f) / 2, e * (z1 + t + .004f)), V(.024f, (yt - .10f) / 2, .005f)); }
            b.mat_(M_PLASTIC, rgb(.90f, .88f, .80f)); sign(b, s < 0 ? "ARRIVALS" : "DEPARTURES", V(xc, 2.34f, e * (z1 + t + .003f)), V((float)e, 0, 0), V(0, 1, 0), s < 0 ? .046f : .038f, .0035f);
        }
        for (int k = 0; k < 11; k++) { b.mat_(M_PAINT, k & 1 ? ye : bk, 0, .05f); float w = 1.95f / 11; b.box(V(s * (BT_IN - .003f), (BT_TOP + yt) / 2, -.975f + (k + .5f) * w), V(.003f, (yt - BT_TOP) / 2, w / 2)); }
        b.mat_(M_RUBBER, rgb(.02f, .02f, .02f)); b.box(V(s * (BT_END - .04f), 1.54f, 0), V(.006f, 1.03f, .95f)); for (int e = -1; e <= 1; e += 2) { b.next(); b.box(V(xc + s * .02f, 1.54f, e * .955f), V(hw - .06f, 1.03f, .006f)); }   // black inside
        b.mat_(M_STEEL, st); b.cyl(V(s * (BT_IN + .06f), BT_TOP + .012f, -.96f), V(s * (BT_IN + .06f), BT_TOP + .012f, .96f), .012f, .012f, 10);
    }
    b.mat_(M_STEEL, st); b.turn(V(-3.9f, 2.765f, 0), { { 0, 0 }, { .075f, 0 }, { .075f, .02f }, { 0, .02f } }, ident(), 26, .003f); g_btFrame = b.bake(.004f);
    { Forge q; q.mat_(M_RUBBER, rgb(.17f, .17f, .175f)); q.box(V(0, BT_Y + .001f, 0), V(.014f, .004f, BT_W - .03f)); g_btSlat = q.bake(.002f); }
    { Forge q; q.mat_(M_RUBBER, rgb(.27f, .275f, .28f)); for (int k = 0; k < 4; k++) q.box(V(0, -CU_L * (k + .5f) / 4, 0), V(.0035f, CU_L / 8, .070f)); g_btStrip = q.bake(.002f); }
}
// The hopper's four walls, thickness t, as slanted boxes. Used for the model and for what things bump into.
template<class B> static void hopper(B& b, float t) {
    const float x0 = .78f, x1 = .95f, z0 = .50f, z1 = .85f, y0 = .80f, y1 = 1.45f; for (int s = 0; s < 4; s++) { bool side = s & 1; float g = s & 2 ? -1.f : 1.f; vec3 q[8]; for (int i = 0; i < 8; i++) { bool up = i & 2; float o = i & 4 ? t : 0, e = i & 1 ? 1.f : -1.f, x = up ? x1 : x0, z = up ? z1 : z0; e *= g; q[i] = side ? V(g * (x + o), up ? y1 : y0, -e * (z + t)) : V(e * (x + t), up ? y1 : y0, g * (z + o)); } b.next(); b.hexa(q); }
}
static void buildShredder() {
    const u32 bo = rgb(.80f, .33f, .06f), dk = rgb(.17f, .18f, .19f), st = rgb(.52f, .54f, .56f), ye = rgb(.88f, .68f, .12f), bk = rgb(.07f, .07f, .073f); const mat3 F = rotX(PI / 2);
    Forge b; b.mat_(M_PAINT, bo, 0, .16f); hopper(b, .026f); for (int s = -1; s <= 1; s += 2) for (int k = -1; k <= 1; k++) { vec3 lo = V(s * .81f, .82f, k * .33f), hi = V(s * .985f, 1.42f, k * .56f); b.next(); b.tube({ lo, hi }, .016f, .016f, 8, 1); }   // ribs down the sides
    b.mat_(M_STEEL, st, 0, .25f); { const float X1 = .975f, Z1 = .875f, y = 1.452f; for (int s = -1; s <= 1; s += 2) { b.cyl(V(-X1, y, s * Z1), V(X1, y, s * Z1), .024f, .024f, 16); b.cyl(V(s * X1, y, -Z1), V(s * X1, y, Z1), .024f, .024f, 16); for (int e = -1; e <= 1; e += 2) b.ball(V(s * X1, y, e * Z1), .026f, 16, 10); } }
    // the box around the rollers
    b.mat_(M_PAINT, dk, 0, .14f); for (int s = -1; s <= 1; s += 2) { b.box(V(s * .845f, .50f, 0), V(.028f, .36f, .56f)); b.next(); b.box(V(s * .815f, .815f, 0), V(.055f, .022f, .56f)); b.next(); } b.box(V(0, .50f, -.545f), V(.82f, .36f, .018f)); b.next(); b.box(V(0, .690f, .545f), V(.82f, .165f, .018f)); b.next(); b.box(V(0, .845f, .555f), V(.90f, .014f, .035f)); b.next(); b.box(V(0, .845f, -.555f), V(.90f, .014f, .035f));
    for (int k = 0; k < 9; k++) { b.screw(V(-.76f + k * .19f, .80f, .563f), V(0, 0, 1), .015f); b.screw(V(-.76f + k * .19f, .80f, -.563f), V(0, 0, -1), .015f); }
    for (int k = 0; k < 20; k++) { b.mat_(M_PAINT, k & 1 ? ye : bk, 0, .10f); float w = 1.60f / 20; b.box(V(-.80f + (k + .5f) * w, .555f, .566f), V(w / 2, .026f, .004f)); }
    b.mat_(M_RUBBER, rgb(.10f, .10f, .105f)); for (int k = 0; k < 11; k++) { b.next(); b.box(V(-.75f + k * .15f, .485f, .552f), V(.068f, .062f, .004f)); }   // rubber flaps over the mouth
    // bearings, gears under a cover on one side, a cover plate on the other
    for (int s = -1; s <= 1; s += 2) for (int e = -1; e <= 1; e += 2) { mat3 S = rotZ(-s * PI / 2); vec3 c = V(s * .873f, SH_NIP, e * SH_Z); b.mat_(M_IRON, rgb(.30f, .31f, .32f), 0, .1f); b.turn(c, { { 0, 0 }, { .135f, 0 }, { .135f, .022f }, { .095f, .036f }, { .085f, .075f }, { 0, .075f } }, S, 32, .006f); b.mat_(M_STEEL, st, 0, .2f); b.turn(c, { { 0, .074f }, { .046f, .074f }, { .046f, .125f }, { 0, .125f } }, S, 24, .004f); for (int k = 0; k < 4; k++) { float a = PI / 4 + k * PI / 2; b.screw(c + V(s * .022f, cosf(a) * .115f, sinf(a) * .115f), V((float)s, 0, 0), .014f); } }
    b.mat_(M_PAINT, bo, 0, .14f); b.loft({ { V(.905f, .62f, 0), .40f, .175f, .16f }, { V(1.020f, .62f, 0), .40f, .175f, .16f } }, V(0, 0, 1), V(0, 1, 0), .018f, 8); for (int k = 0; k < 8; k++) { float a = (k + .5f) * TAU / 8; b.screw(V(1.020f, .62f + sinf(a) * .145f, (k < 2 || k > 5 ? 1.f : -1.f) * (.23f + fabsf(cosf(a)) * .12f)), V(1, 0, 0), .012f); }
    // the motor behind, on its shelf, with the belt guard over to the gears
    b.mat_(M_PAINT, rgb(.16f, .30f, .47f), 0, .10f); b.cyl(V(-.42f, .50f, -.86f), V(.48f, .50f, -.86f), .185f, .185f, 40, .014f); for (int k = 0; k < 26; k++) { float a = k * TAU / 26; b.next(); b.box(V(.03f, .50f + sinf(a) * .195f, -.86f + cosf(a) * .195f), V(.36f, .016f, .0035f), rotX(-a)); } b.mat_(M_PAINT, dk, 0, .10f); b.turn(V(-.42f, .50f, -.86f), { { 0, 0 }, { .190f, 0 }, { .190f, .05f }, { .150f, .10f }, { 0, .10f } }, rotZ(PI / 2), 36, .012f); for (int k = 0; k < 4; k++) b.torus(V(-.521f, .50f, -.86f), V(1, 0, 0), .03f + k * .032f, .004f, 28, 6);
    b.next(); b.box(V(.02f, .765f, -.86f), V(.13f, .055f, .10f)); for (float x : { -.30f, .36f }) { b.next(); b.box(V(x, .27f, -.86f), V(.045f, .055f, .16f)); } b.next(); b.box(V(.03f, .205f, -.86f), V(.62f, .012f, .24f)); for (float x : { -.50f, .56f }) { b.next(); b.box(V(x, .10f, -1.03f), V(.028f, .10f, .028f)); b.next(); b.box(V(x, .007f, -1.03f), V(.055f, .007f, .055f)); b.next(); b.box(V(x, .175f, -.70f), V(.022f, .022f, .20f)); }
    b.mat_(M_PAINT, bo, 0, .14f); b.loft({ { V(.60f, .50f, -.805f), .235f, .215f, .20f }, { V(.74f, .50f, -.805f), .235f, .215f, .20f } }, V(0, 0, 1), V(0, 1, 0), .016f, 8); b.mat_(M_STEEL, st, 0, .2f); b.cyl(V(.47f, .50f, -.86f), V(.61f, .50f, -.86f), .035f, .035f, 18);
    b.mat_(M_PAINT, dk, 0, .14f); for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) { b.next(); b.box(V(sx * .845f, .10f, sz * .50f), V(.05f, .10f, .05f)); b.next(); b.box(V(sx * .845f, .009f, sz * .50f), V(.085f, .009f, .085f)); b.screw(V(sx * .845f + sx * .063f, .018f, sz * .50f), V(0, 1, 0), .012f); }
    // the switch box: green, black, and the big red one
    b.mat_(M_PAINT, dk, 0, .10f); b.rbox(V(-.68f, .715f, .600f), V(.115f, .085f, .040f), .012f); b.mat_(M_PLASTIC, ye); b.turn(V(-.735f, .715f, .640f), { { 0, 0 }, { .046f, 0 }, { .046f, .006f }, { 0, .006f } }, F, 28, .002f); b.mat_(M_PLASTIC, rgb(.72f, .07f, .05f)); b.turn(V(-.735f, .715f, .644f), { { 0, 0 }, { .018f, 0 }, { .018f, .014f }, { .036f, .018f }, { .036f, .030f }, { .020f, .040f }, { 0, .042f } }, F, 28, .003f); b.mat_(M_PLASTIC, rgb(.10f, .52f, .18f)); b.turn(V(-.635f, .745f, .640f), { { 0, 0 }, { .019f, 0 }, { .016f, .016f }, { 0, .016f } }, F, 20, .002f); b.mat_(M_PLASTIC, bk); b.turn(V(-.635f, .690f, .640f), { { 0, 0 }, { .019f, 0 }, { .016f, .016f }, { 0, .016f } }, F, 20, .002f);
    b.mat_(M_STEEL, st); b.cyl(V(-.90f, 1.46f, -.80f), V(-.90f, 1.62f, -.80f), .014f, .014f, 14); b.turn(V(-.90f, 1.615f, -.80f), { { 0, 0 }, { .075f, 0 }, { .075f, .02f }, { 0, .02f } }, ident(), 26, .003f);   // post of the warning light
    { vec3 up = norm(V(0, .65f, .35f)), n = norm(V(0, -.35f, .65f)), c = V(0, 1.125f, .675f) + n * .0262f; b.mat_(M_PLASTIC, ye); b.box(c + n * .001f, V(.50f, .125f, .003f), transpose(M3(V(1, 0, 0), up, n))); b.mat_(M_PLASTIC, bk); sign(b, "NO HANDS", c + n * .004f, V(1, 0, 0), up, .0205f, .004f); }
    // the belt that brings the scraps out in front
    b.mat_(M_RUBBER, rgb(.055f, .055f, .057f)); b.box(V(0, .168f, .375f), V(.72f, .012f, .875f)); b.next(); b.box(V(0, .070f, .375f), V(.70f, .006f, .86f)); b.mat_(M_STEEL, st, 0, .15f); b.cyl(V(-.74f, .118f, 1.225f), V(.74f, .118f, 1.225f), .050f, .050f, 24); for (int k = 0; k < 4; k++) b.cyl(V(-.74f, .125f, -.2f + k * .36f), V(.74f, .125f, -.2f + k * .36f), .030f, .030f, 16);
    for (int s = -1; s <= 1; s += 2) { b.mat_(M_PAINT, ye, 0, .14f); b.box(V(s * .755f, .155f, .92f), V(.014f, .075f, .35f)); b.next(); b.box(V(s * .770f, .232f, .92f), V(.030f, .008f, .35f)); b.mat_(M_PAINT, dk, 0, .12f); b.box(V(s * .755f, .040f, 1.16f), V(.026f, .040f, .030f)); for (int k = 0; k < 3; k++) b.screw(V(s * .769f, .155f, .68f + k * .24f), V((float)s, 0, 0), .013f); }
    g_shFrame = b.bake(.004f);
    {   // one roller, turning around x: the teeth lean the way it turns
        Forge q; q.mat_(M_STEEL, rgb(.40f, .41f, .43f), 0, .10f); q.cyl(V(-.815f, 0, 0), V(.815f, 0, 0), .150f, .150f, 40, .004f); std::vector<Pt> p; const int N = 7; for (int k = 0; k < N; k++) { static const float A2[5] = { .05f, .30f, .62f, .80f, .815f }, R2[5] = { .206f, .214f, .250f, .264f, .212f }; for (int i = 0; i < 5; i++) { float a = k * TAU / N + A2[i]; p.push_back({ sinf(a) * R2[i], cosf(a) * R2[i], true }); } }
        for (int i = 0; i < 12; i++) { std::vector<Pt> z = p; float t = i * .31f; for (Pt& e : z) { float x = e.x * cosf(t) + e.y * sinf(t), y = e.y * cosf(t) - e.x * sinf(t); e.x = x; e.y = y; } q.mat_(M_STEEL, i % 3 ? rgb(.46f, .47f, .49f) : rgb(.40f, .41f, .43f), 0, .22f); q.plate(z, .022f, .004f, -.7475f + .13f * i); } g_shRoll = q.bake(.003f);
    }
    {   // what the belt gets when the two stand together: a lift on top of the far booth, and a door towards the hopper
        Forge q; const u32 pa = rgb(.40f, .46f, .50f); q.mat_(M_PAINT, pa, 0, .10f); q.box(V(3.90f, 3.245f, 0), V(.90f, .465f, .97f)); q.next(); q.box(V(3.90f, 3.722f, 0), V(.94f, .014f, 1.01f)); q.mat_(M_PAINT, dk, 0, .12f); for (int sx = -1; sx <= 1; sx += 2) for (int sz = -1; sz <= 1; sz += 2) { q.next(); q.box(V(3.90f + sx * .885f, 3.245f, sz * .955f), V(.022f, .465f, .022f)); }
        q.mat_(M_PAINT, tint(pa, .62f)); for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 6; k++) { q.next(); q.box(V(3.45f, 3.05f + k * .07f, e * .980f), V(.26f, .020f, .008f), rotX(-e * .55f)); } q.mat_(M_PLASTIC, rgb(.90f, .88f, .80f)); for (int e = -1; e <= 1; e += 2) sign(q, "GOODS LIFT", V(4.17f, 3.24f, e * .972f), V((float)e, 0, 0), V(0, 1, 0), .0165f, .0035f);
        q.mat_(M_RUBBER, rgb(.02f, .02f, .02f)); q.box(V(4.822f, 2.51f, 0), V(.006f, 1.06f, .90f)); for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 14; k++) { q.mat_(M_PAINT, k & 1 ? ye : bk, 0, .08f); float h = 2.10f / 14; q.box(V(4.845f, 1.46f + (k + .5f) * h, e * .925f), V(.024f, h / 2, .035f)); } for (int k = 0; k < 13; k++) { q.mat_(M_PAINT, k & 1 ? ye : bk, 0, .08f); float w = 1.92f / 13; for (float y : { 1.435f, 3.585f }) { q.next(); q.box(V(4.845f, y, -.96f + (k + .5f) * w), V(.024f, .030f, w / 2)); } }
        q.mat_(M_STEEL, st, 0, .2f); q.cyl(V(4.850f, 3.545f, -.90f), V(4.850f, 3.545f, .90f), .010f, .010f, 10); g_btLift = q.bake(.004f);
    }
}
static void buildMachines() { buildPitcher(); buildBelt(); buildShredder(); }

// What bodies bump into: kept simple, and hollow where things pass through.
static void machineSolid(Build& b, int m, bool belt) {
    b.anchor = true; b.next(); b.use(M_STEEL, 0xffffffff); if (m == MC_PITCH) { b.prism(V(0, .33f, 0), .22f, .16f, .33f, 10); b.box(V(0, .025f, 0), V(.62f, .025f, .62f), rotY(PI / 4)); b.prism(V(0, 1.24f, 0), .60f, .60f, .55f, 14); b.prism(V(0, 2.03f, -.05f), .42f, .56f, .24f, 12); return; }
    if (m == MC_SHRED && belt) { b.use(M_RUBBER, 0xffffffff); b.box(V(0, .11f, .375f), V(.74f, .07f, .875f)); return; }
    if (m == MC_SHRED) {
        hopper(b, .05f); for (int s = -1; s <= 1; s += 2) { b.box(V(s * .88f, .43f, 0), V(.065f, .43f, .57f)); b.box(V(s * .765f, .13f, .92f), V(.022f, .11f, .35f)); } b.box(V(0, .43f, -.56f), V(.86f, .43f, .035f)); b.box(V(0, .69f, .555f), V(.86f, .165f, .035f)); b.box(V(.08f, .36f, -.86f), V(.70f, .36f, .25f)); return;
    }
    if (belt) { b.use(M_RUBBER, 0xffffffff); b.box(V(0, BT_Y - .07f, 0), V(4.74f, .07f, BT_W)); return; }
    for (int s = -1; s <= 1; s += 2) { b.box(V(0, .44f, s * .855f), V(4.74f, .13f, .045f)); for (int k = 0; k < 9; k++) b.box(V(-4.60f + k * 1.15f, .16f, s * .80f), V(.04f, .16f, .04f));
        for (int e = -1; e <= 1; e += 2) { b.box(V(s * 3.9f, 1.42f, e * .985f), V(.90f, 1.32f, .03f)); b.box(V(s * (BT_IN + .02f), 1.34f, e * .925f), V(.02f, 1.24f, .05f)); } b.box(V(s * 4.785f, 1.42f, 0), V(.02f, 1.32f, .96f)); b.box(V(s * 3.9f, 2.75f, 0), V(.93f, .02f, 1.03f)); b.box(V(s * (BT_IN + .02f), 2.66f, 0), V(.02f, .08f, .96f)); }
}
