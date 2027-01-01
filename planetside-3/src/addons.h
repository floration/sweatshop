// addons.h - the piece that each special skin adds to its gun, two for every kind, built the army's own way. Included by gunsmith.h, inside its namespace.
// Nothing may cross the line of sight, and nothing may sit where a hand, the magazine or an upgrade part goes.
struct Extra {
    Smith& s;
    Forge& f;
    const Fit t;
    const int a;
    const float E, Y, F, B; // the muzzle and its height, where the front hand ends, the end of the stock
    Extra(Smith& q) : s(q), f(q.f), t(q.t), a(q.a), E(t.tip.z), Y(t.tip.y), F(t.front), B(t.butt.z) {}
    float saddleW() const { return s.P(.0215f, .0130f, .0180f); }

    void blade(float z0, float z1, float y, float h) { // a knife under the barrel
        s.steel(), s.pr({ { z0, y - h * .5f }, { z1 - h * 1.6f, y - h * .5f }, { z1, y + h * .30f }, { z1 - h * .5f, y + h * .5f }, { z0, y + h * .5f } }, .0024f, .0014f);
        s.dark(), s.bx(z0 - .050f, z0 + .003f, y - h * .45f, y + h * .45f, .0070f, .0020f), s.bx(z0 - .004f, z0 + .004f, y - h * .75f, y + h * .75f, .0085f, .0010f);
        s.skin(), s.bx(z0 - .038f, z0 - .022f, y, Y, .0060f, .0010f);
    }
    void rings(float z0, float z1, int n, float out, float wide, bool lit) {
        for (int i = 0; i < n; i++) {
            const float z = lerpf(z0, z1, n > 1 ? i / (n - 1.0f) : 0);
            if (lit) s.steel(), s.rod(Y, z - wide, z + wide * 2, t.bore + out, t.bore + out, 12, .0008f), s.lamp(), s.rod(Y, z, z + wide, t.bore + out + .0012f, t.bore + out + .0012f, 12, 0);
            else i % 2 ? s.other() : s.skin(), s.rod(Y, z, z + wide, t.bore + out, t.bore + out, a == 0 ? 8 : 14, .0008f);
        }
    }
    void wrap(float z0, float z1, float r) { // cloth round the barrel, its ends hang down
        s.cloth(), s.rod(Y, z0, z1, r, r, 10, .0030f), s.tape();
        for (float z : { z0 + .006f, z1 - .014f }) s.rod(Y, z, z + .008f, r + .0014f, r + .0014f, 10, .0008f);
        s.cloth(), f.beam(V(r * .7f, Y - r * .6f, z1 - .012f), V(r * 1.15f, Y - r - .080f, z1 - .040f), .0190f, .0016f, 0), f.beam(V(r * .5f, Y - r * .7f, z1 - .018f), V(r * .55f, Y - r - .055f, z1 - .012f), .0170f, .0016f, 0);
    }
    void tags(vec3 p) { // two name plates on a short chain
        s.steel();
        for (int i = 0; i < 7; i++) f.box(p + V(.0008f * (i % 2), -.0045f * i, 0), V(.0032f, .0036f, .0032f), 0);
        f.at(p + V(.0022f, -.050f, .004f), 0, [&] { f.box(V(0, 0, 0), V(.0014f, .0360f, .0210f), .0006f); }, .18f);
        f.at(p + V(-.0012f, -.047f, -.006f), 0, [&] { f.box(V(0, 0, 0), V(.0014f, .0360f, .0210f), .0006f); }, -.22f);
    }
    void torch(vec3 p, float l, float r) { // a lamp along the barrel
        s.dark(), f.cyl(p - V(0, 0, l * .5f), p + V(0, 0, l * .25f), r * .78f, r * .78f, 12, .0015f), s.steel(), f.cyl(p + V(0, 0, l * .22f), p + V(0, 0, l * .5f), r * .82f, r, 12, .0015f);
        f.paint(V(1, .93f, .78f), MT_GLOW), f.cyl(p + V(0, 0, l * .5f), p + V(0, 0, l * .5f + .0012f), r * .80f, r * .80f, 12, 0);
        s.skin(), f.box(V(p.x * .5f, p.y, p.z - l * .1f), V(p.x, r * .9f, l * .24f), 0);
    }
    void gauge(vec3 p, float r) { // a dial, facing left
        s.steel(), f.cyl(p, p + V(.0090f, 0, 0), r, r, 14, .0015f), f.paint(V(.70f, .68f, .60f), MT_PLAIN), f.cyl(p + V(.0088f, 0, 0), p + V(.0098f, 0, 0), r * .80f, r * .80f, 14, 0);
        f.paint(V(.55f, .04f, .03f), MT_PLAIN), f.beam(p + V(.0102f, -r * .2f, -r * .15f), p + V(.0102f, r * .55f, r * .42f), .0016f, .0006f, 0), s.dark();
        for (int i = 0; i < 5; i++) { const float q = -.9f + i * .9f; f.box(p + V(.0100f, cosf(q) * r * .66f, sinf(q) * r * .66f), V(.0006f, .0022f, .0022f), 0); }
    }
    void bottle(vec3 p, float l, float r, bool lit = false) {
        lit ? (void)f.paint(V(.16f, .85f, .42f), MT_GLOW) : s.skin();
        f.capsule(p - V(0, 0, l * .5f - r), p + V(0, 0, l * .5f - r), r, r, 10), s.steel();
        for (float k : { -.22f, .22f }) f.cyl(p + V(0, 0, l * k - .004f), p + V(0, 0, l * k + .004f), r * 1.08f, r * 1.08f, 10, .0008f), f.box(V(p.x * .55f, p.y, p.z + l * k), V(p.x * .9f, .0060f, .0070f), .0008f);
        f.cyl(p + V(0, 0, l * .5f - .002f), p + V(0, 0, l * .5f + .012f), r * .35f, r * .28f, 8, .0008f);
    }
    void saddle(float z0, float z1) { s.cloth(), s.bx(z0, z1, .0440f, .0840f, saddleW(), .0040f), s.tape(), s.bx(z0 + .004f, z0 + .010f, .0434f, .0846f, saddleW() + .0006f, .0020f), s.bx(z1 - .010f, z1 - .004f, .0434f, .0846f, saddleW() + .0006f, .0020f); } // a cloth round the stock
    void row(vec3 p, int n, float r, float l, vec3 tip) { // cartridges side by side, held by a strap
        for (int i = 0; i < n; i++) {
            const vec3 q = p + V(r, 0, i * r * 2.25f);
            f.paint(V(.66f, .45f, .16f), MT_GUN), f.cyl(q - V(0, l * .5f, 0), q + V(0, l * .20f, 0), r, r, 8, 0), f.paint(tip, MT_ARMOR), f.cyl(q + V(0, l * .20f, 0), q + V(0, l * .5f, 0), r * .82f, r * .25f, 8, 0);
        }
        s.dark(), f.box(p + V(r * 1.1f, -l * .12f, (n - 1) * r * 1.125f), V(r * 2.5f, l * .16f, n * r * 2.25f), .0010f);
    }
    void claws(float z, int n, float l, float r, float w_) { // prongs round the muzzle, bent inward in front
        for (int i = 0; i < n; i++) {
            const float k = PI / 2 + PI / n + i * 2 * PI / n;
            const vec3 d = V(cosf(k), sinf(k), 0), c = V(0, Y, 0);
            s.skin(), f.beam(c + d * (r * .9f) + V(0, 0, z - l * .35f), c + d * (r * 1.25f) + V(0, 0, z + l * .35f), w_, w_ * .8f, .0010f);
            s.steel(), f.beam(c + d * (r * 1.25f) + V(0, 0, z + l * .33f), c + d * (r * .85f) + V(0, 0, z + l), w_ * .7f, w_ * .5f, .0008f);
        }
        s.other(), s.rod(Y, z - l * .38f, z - l * .24f, r * 1.12f, r * 1.12f, a == 0 ? 8 : 14, .0015f);
    }
    void plates(float z0, float z1, float y0, float y1, float w_) { // a shield on each side
        s.skin();
        for (int k = -1; k <= 1; k += 2) {
            const float x0 = k * w_, x1 = k * (w_ + .0050f);
            f.outline({ { z0, y0 + .010f }, { z0 + .012f, y0 }, { z1 - .020f, y0 }, { z1, y0 + .018f }, { z1, y1 - .006f }, { z1 - .008f, y1 }, { z0 + .010f, y1 }, { z0, y1 - .010f } }, tmin(x0, x1), tmax(x0, x1), .0018f);
        }
        s.steel(), s.bx(z0 + .020f, z0 + .030f, (y0 + y1) / 2 - .004f, (y0 + y1) / 2 + .004f, w_ + .0010f, 0), s.bx(z1 - .034f, z1 - .024f, (y0 + y1) / 2 - .004f, (y0 + y1) / 2 + .004f, w_ + .0010f, 0);
        s.rivets(z0 + .018f, z1 - .022f, y1 - .010f, w_ + .0050f, 3), s.rivets(z0 + .018f, z1 - .022f, y0 + .010f, w_ + .0050f, 3);
    }
    void whip(vec3 p, float l) { // an antenna, leaning back and outward
        const vec3 d = norm(V(.16f, 1, -.50f));
        s.dark(), f.box(p, V(.016f, .020f, .024f), .0020f), f.cyl(p, p + d * .034f, .0055f, .0040f, 8, .0008f), f.pipe(p + d * .030f, p + d * l, .0013f, 5), s.lamp(), f.ball(p + d * l, V(.0032f, .0032f, .0032f), 6, 4);
    }
    void cage(float z0, float z1, float r, int n) { // bars round the barrel between two rings
        s.other(), s.rod(Y, z0, z0 + .009f, r + .003f, r + .003f, a == 0 ? 8 : 14, .0015f), s.rod(Y, z1 - .009f, z1, r + .003f, r + .003f, a == 0 ? 8 : 14, .0015f), s.skin();
        for (int i = 0; i < n; i++) { const float k = i * 2 * PI / n + PI / n; f.beam(V(cosf(k) * r, Y + sinf(k) * r, z0 + .004f), V(cosf(k) * r, Y + sinf(k) * r, z1 - .004f), .0055f, .0055f, 0); }
    }
    void vanes(float z0, float z1, float r, float h, int n) { // flat fins, like those of a dart
        s.other(), s.rod(Y, z0 - .004f, z1 + .004f, r, r, 12, .0015f), s.skin();
        const Xf old = f.m;
        for (int i = 0; i < n; i++) {
            const float k = i * 2 * PI / n + PI / n + PI / 2, c = cosf(k), q = sinf(k);
            f.m = mul(old, Xf{ V(-q, c, 0), V(c, q, 0), V(0, 0, 1), V(0, Y, 0) });
            f.outline({ { z0, r * .8f }, { z1, r * .8f }, { z1 - (z1 - z0) * .55f, r + h }, { z0 - (z1 - z0) * .10f, r + h } }, -.0014f, .0014f, .0008f);
        }
        f.m = old;
    }
    void saw(vec3 p, float r) { // a toothed disc, its axle lying across
        s.steel(), f.cyl(p - V(.0014f, 0, 0), p + V(.0014f, 0, 0), r, r, 20, .0004f);
        for (int i = 0; i < 14; i++) { const float k = i * 2 * PI / 14; f.beam(p + V(0, cosf(k), sinf(k)) * (r * .94f), p + V(0, cosf(k + .16f), sinf(k + .16f)) * (r * 1.17f), .0026f, .0090f, 0); }
        s.skin(), f.cyl(p - V(.0060f, 0, 0), p + V(.0060f, 0, 0), r * .34f, r * .34f, 10, .0015f), f.beam(p + V(0, 0, 0), V(0, Y, p.z - r * .4f), .0090f, .0110f, .0015f);
    }
    void chain(vec3 p, vec3 q, int n, float sag) {
        s.steel();
        vec3 last = p;
        for (int i = 1; i <= n; i++) {
            const float u = (float)i / n;
            const vec3 c = mix(p, q, u) - V(0, sag * 4 * u * (1 - u), 0);
            i % 2 ? f.beam(last, c, .0090f, .0030f, 0) : f.beam(last, c, .0030f, .0090f, 0);
            last = c;
        }
    }
    void pouch(vec3 p, vec3 size) { // a small bag, flap to the left
        s.cloth(), f.box(p, size, .0045f), f.box(p + V(size.x * .16f, size.y * .26f, 0), V(size.x * .86f, size.y * .56f, size.z * 1.05f), .0030f), s.tape(), f.box(p + V(size.x * .30f, -.02f * size.y, 0), V(size.x * .70f, size.y * .72f, size.z * .20f), .0015f), s.steel(), f.box(p + V(size.x * .66f, size.y * .06f, 0), V(.0025f, .0060f, .0090f), .0006f);
    }
    void flag(vec3 p, float l) { // a strip of cloth on a ring, for the wind
        s.steel(), s.rod(Y, p.z - .004f, p.z + .004f, t.bore + .0035f, t.bore + .0035f, 10, .0008f), s.skin();
        vec3 a0 = V(t.bore, Y - t.bore * .5f, p.z);
        for (int i = 0; i < 4; i++) {
            const vec3 b = a0 + V(.005f * sinf(i * 1.9f + .6f), -l * .25f * (.8f + .05f * i), -l * .25f * .55f);
            f.beam(a0, b, .0150f - i * .0020f, .0014f, 0), a0 = b;
        }
    }
    void twinMag() { // the next magazine taped to this one
        s.other(), f.at(t.mag + V(t.wide * 2.15f, .030f, 0), 0, [&] { f.box(V(0, .024f, 0), V(t.wide * 1.95f, .120f, t.deep * .88f), .0025f); s.tape(), f.box(V(-t.wide, .032f, 0), V(t.wide * 4.25f, .020f, t.deep * 1.06f), .0015f); }, t.tilt);
    }
    void build(int kind, int n) {
        const float q = t.bore, side = t.side, sx = saddleW(), fz = F + .014f, bz = E - .070f; // fz to bz: the bare barrel
        const vec3 dial = V(side - .001f, .072f, -.034f), rack = V(sx, .064f, B + .050f);
        const vec3 RED = { .45f, .04f, .03f }, GRN = { .12f, .26f, .08f }, BLU = { .08f, .20f, .46f }, WHT = { .60f, .60f, .56f };
        switch (kind * 2 + n) {
        case KD_ASSAULT * 2: blade(E - .080f, E + .135f, Y - .040f, .0250f); break;
        case KD_ASSAULT * 2 + 1: twinMag(), tags(V(side + .004f, .038f, -.055f)); break;
        case KD_SNIPER * 2: flag(V(0, 0, E - .115f), .15f), tags(V(0, .012f, F - .040f)); break;
        case KD_SNIPER * 2 + 1: saddle(B + .038f, B + .130f), row(rack, 5, .0060f, .050f, RED); break;
        case KD_GRENADES * 2: saddle(B + .030f, B + .135f), row(rack - V(0, 0, .002f), 3, .0125f, .046f, WHT); break;
        case KD_GRENADES * 2 + 1: for (int i = 0; i < 5; i++) { const float z = .352f - i * .014f - (a == 0 ? .01f : 0); i % 2 ? s.lamp() : s.other(), s.rod(Y, z, z + .005f, .0315f, .0315f, 14, .0008f); } break;
        case KD_BURST * 2: claws(E - .004f, 3, .060f, q + .006f, .0100f); break;
        case KD_BURST * 2 + 1: rings(F + .018f, F + .066f, 3, .0100f, .0030f, true), gauge(dial, .0140f); break;
        case KD_SHOTGUN * 2: s.skin(), s.rod(Y, E - .030f, E + .004f, .0215f, .0215f, 14, .0020f), s.steel(); for (int i = 0; i < 8; i++) { const float k = i * PI / 4; f.beam(V(cosf(k) * .0185f, Y + sinf(k) * .0185f, E), V(cosf(k) * .0205f, Y + sinf(k) * .0205f, E + .026f), .0090f, .0045f, .0008f); } break;
        case KD_SHOTGUN * 2 + 1: saddle(B + .030f, B + .128f), pouch(V(sx + .012f, .062f, B + .056f), V(.026f, .040f, .046f)), row(V(sx, .064f, B + .090f), 2, .0092f, .044f, RED); break;
        case KD_MACHINE * 2: plates(F + .030f, F + .170f, .0300f, .1040f, .0290f); break;
        case KD_MACHINE * 2 + 1: chain(V(.006f, Y - q, F + .075f), V(.006f, Y - q, E - .080f), 13, .050f), rings(F + .075f, E - .080f, 2, .0075f, .0090f, false); break;
        case KD_SILENT * 2: wrap(E - .150f, E - .050f, q * 1.1f + .0060f); break;
        case KD_SILENT * 2 + 1: vanes(E - .150f, E - .060f, q * 1.1f + .0030f, .0120f, 6); break;
        case KD_CANNON * 2: s.skin(), s.bx(.095f, E - .006f, -.0080f, .0130f, .0150f, .0040f), s.rivets(.110f, E - .024f, .0030f, .0150f, 3), row(V(side - .001f, .034f, .098f), 4, .0055f, .024f, RED); break;
        case KD_CANNON * 2 + 1: tags(V(.008f, -.092f, -.026f)), claws(E - .006f, 4, .034f, .0175f, .0070f); break;
        case KD_FLAK * 2: whip(V(side + .006f, .066f, -.060f), .24f), gauge(dial + V(0, 0, .016f), .0135f); break;
        case KD_FLAK * 2 + 1: vanes(E - .110f, E - .050f, .0320f, .0240f, 4); break;
        case KD_NAIL * 2: saw(V(0, .018f, E - .024f), .0240f); break;
        case KD_NAIL * 2 + 1: gauge(dial, .0160f), bottle(V(side + .016f, .070f, .215f), .100f, .0125f); break;
        case KD_CARBINE * 2: torch(V(.0330f, .078f, F + .012f), .078f, .0135f), tags(V(side + .004f, .038f, -.055f)); break;
        case KD_CARBINE * 2 + 1: blade(E - .070f, E + .090f, Y - .036f, .0220f), wrap(F + .006f, F + .046f, q + .0050f); break;
        case KD_SMG * 2: rings(F + .012f, E - .018f, 4, .0060f, .0025f, true); break;
        case KD_SMG * 2 + 1: twinMag(), torch(V(-.0330f, .078f, F + .004f), .070f, .0120f); break;
        case KD_MARKSMAN * 2: cage(F + .060f, E - .070f, q + .0120f, 6), gauge(dial, .0130f); break;
        case KD_MARKSMAN * 2 + 1: wrap(F + .070f, E - .090f, q + .0050f), saddle(B + .040f, B + .120f); break;
        case KD_LIGHT * 2: cage(E - .012f, E + .036f, .0170f, 6); break;
        case KD_LIGHT * 2 + 1: tags(V(.006f, -.092f, -.026f)), s.skin(), s.bx(.092f, E - .010f, .0080f, .0235f, .0085f, .0025f), s.lamp(), s.bx(E - .0105f, E - .0095f, .0120f, .0190f, .0040f, 0); break;
        case KD_REVOLVER * 2: s.other(), s.bx(.096f, E - .020f, .0180f, .0330f, .0090f, .0020f), row(V(.0095f, .034f, .104f), 5, .0052f, .026f, WHT); break;
        case KD_REVOLVER * 2 + 1: vanes(E - .075f, E - .012f, .0190f, .0080f, 5), tags(V(.008f, -.092f, -.026f)); break;
        case KD_MPISTOL * 2: claws(E - .002f, 3, .044f, .0185f, .0080f), rings(E - .034f, E - .034f, 1, .0060f, .0030f, true); break;
        case KD_MPISTOL * 2 + 1: blade(.145f, E + .060f, .0060f, .0190f), row(V(side, .036f, .100f), 4, .0042f, .020f, GRN); break;
        case KD_TUBED * 2: saddle(B + .030f, B + .135f), row(rack, 3, .0115f, .048f, GRN), tags(V(0, .016f, F - .020f)); break;
        case KD_TUBED * 2 + 1: plates(.345f, .470f, .0440f, .1000f, .0250f), whip(V(side + .006f, .066f, -.060f), .20f); break;
        case KD_HEAVY * 2: chain(V(.006f, Y - q, F + .075f), V(.006f, Y - q, E - .130f), 19, .070f), wrap(F + .060f, F + .100f, q + .0080f); break;
        case KD_HEAVY * 2 + 1: vanes(E - .240f, E - .150f, q + .0060f, .0200f, 3), blade(E - .190f, E + .090f, Y - .058f, .0300f); break;
        case KD_TWINS * 2: blade(.150f, E + .075f, -.0050f, .0180f); break;
        case KD_TWINS * 2 + 1: rings(E - .016f, E + .006f, 2, .0080f, .0030f, true), tags(V(.006f, -.140f, -.011f)); break;
        case KD_DART * 2: bottle(V(side + .014f, .078f, .050f), .100f, .0115f, true), gauge(dial, .0135f); break;
        case KD_DART * 2 + 1: saddle(B + .030f, B + .128f), pouch(V(sx + .013f, .062f, B + .078f), V(.028f, .042f, .066f)), flag(V(0, 0, E - .100f), .11f); break;
        case KD_FLAME * 2: claws(E - .008f, 4, .075f, q + .0070f, .0110f), rings(E - .050f, E - .050f, 1, .0070f, .0030f, true); break;
        case KD_FLAME * 2 + 1: plates(F + .020f, F + .130f, .0260f, .1040f, .0330f), rings(E - .034f, E - .010f, 3, .0080f, .0050f, false); break;
        case KD_RIVET * 2: gauge(dial, .0170f), bottle(V(side + .019f, .082f, .205f), .120f, .0130f); break;
        case KD_RIVET * 2 + 1: torch(V(.0400f, .078f, .345f), .090f, .0160f), cage(E - .075f, E - .012f, .0290f, 8); break;
        case KD_CROSSBOW * 2: s.skin(), f.box(V(side + .010f, .060f, .045f), V(.020f, .030f, .120f), .0040f); for (int i = 0; i < 4; i++) { const float y = .050f + (i % 2) * .016f, x = side + .008f + (i / 2) * .009f; s.steel(), f.pipe(V(x, y, -.100f), V(x, y, .125f), .0026f, 6), f.cyl(V(x, y, .125f), V(x, y, .145f), .0050f, .0004f, 6, 0), i % 2 ? s.lamp() : (void)f.paint(RED, MT_CLOTH), f.box(V(x, y, -.085f), V(.0016f, .0120f, .030f), 0), f.box(V(x, y, -.085f), V(.0080f, .0016f, .030f), 0); } break;
        case KD_CROSSBOW * 2 + 1: flag(V(0, 0, E - .130f), .12f), tags(V(side + .004f, .038f, -.055f)), saddle(B + .040f, B + .120f); break;
        case KD_BATON * 2: for (int i = 0; i < 9; i++) { const float z = .185f + i * .030f; i % 2 ? s.steel() : s.lamp(), s.rod(Y, z, z + .005f, .0195f, .0195f, 12, .0008f); } s.other(); for (int i = 0; i < 3; i++) { const float k = i * 2 * PI / 3 + PI / 2; f.beam(V(cosf(k) * .0195f, Y + sinf(k) * .0195f, .178f), V(cosf(k) * .0195f, Y + sinf(k) * .0195f, .436f), .0045f, .0045f, 0); } break;
        case KD_BATON * 2 + 1: claws(E - .022f, 4, .060f, .0220f, .0080f), wrap(.140f, .200f, .0165f); break;
        case KD_GUIDED * 2: whip(V(side + .004f, .095f, -.120f), .30f), gauge(V(side * .98f, .105f, .215f), .0180f); break;
        case KD_GUIDED * 2 + 1: vanes(-.300f, -.190f, side * 1.02f, .0420f, 4); break;
        case KD_BREACH * 2: saw(V(0, .0330f, E - .150f), .0300f), rings(.130f, .160f, 2, .0050f, .0100f, false); break;
        case KD_BREACH * 2 + 1: rings(-.110f, .300f, 2, .0055f, .0110f, false), chain(V(side + .004f, .080f, -.100f), V(side + .004f, .080f, .305f), 21, .050f); break;
        case KD_ROCKET * 2: { const float z = s.P(.360f, .380f, .380f); s.skin(); for (int i = 0; i < 6; i++) { const float k = i * PI / 3 + PI / 6; f.beam(V(cosf(k) * side * 1.20f, Y + sinf(k) * side * 1.20f, z - .060f), V(cosf(k) * side * 1.48f, Y + sinf(k) * side * 1.48f, z + .030f), .0150f, .0070f, .0015f), s.steel(), f.beam(V(cosf(k) * side * 1.48f, Y + sinf(k) * side * 1.48f, z + .026f), V(cosf(k) * side * 1.50f, Y + sinf(k) * side * 1.50f, z + .075f), .0110f, .0050f, .0010f), s.skin(); } s.other(), s.rod(Y, z - .070f, z - .050f, side * 1.26f, side * 1.26f, 18, .0030f); break; }
        case KD_ROCKET * 2 + 1: flag(V(0, 0, .250f), .24f), tags(V(side * .7f, .070f, -.130f)), wrap(-.120f, -.040f, side * 1.04f); break;
        }
        (void)fz, (void)bz, (void)BLU;
        s.finish();
    }
};
