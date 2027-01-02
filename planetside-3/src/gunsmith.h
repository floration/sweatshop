// gunsmith.h - builds the 81 guns of guns.h. What the three of a kind share is where the hands go, where the sight sits and how it loads; the outside is
// the army's own. Halden: thick and square, riveted, dark red paint worn to bare steel. Verdant: open frames, curved magazines, cloth and tape.
// The Accord: slim and closed, white and blue, with a small light. The grip is at the origin, the bore runs along +z, +x is left. 3000 triangles at most.
#pragma once

namespace models {
struct Smith {
    Forge f;
    int a; // the army
    Fit t;
    Smith(int army) : a(army) {}
    float P(float h, float v, float c) const { return a == 0 ? h : a == 1 ? v : c; }
    // ---- what it is made of
    void skin() { a == 0 ? f.paint(V(.165f, .034f, .026f), MT_ARMOR) : a == 1 ? f.paint(V(.120f, .165f, .075f), MT_ARMOR) : f.paint(V(.52f, .54f, .56f), MT_ARMOR), f.zone = 1; } // zone: what a bought skin paints over
    void other() { a == 0 ? f.paint(V(.075f, .074f, .076f), MT_GUN) : a == 1 ? f.paint(V(.070f, .074f, .056f), MT_GUN) : f.paint(V(.060f, .125f, .260f), MT_ARMOR), f.zone = 2; }
    void dark() { f.paint(GUNM, MT_GUN); }
    void steel() { f.paint(V(.24f, .245f, .25f), MT_STEEL); }
    void rubber() { f.paint(V(.045f, .045f, .048f), MT_RUBBER); }
    void cloth() { a == 1 ? f.paint(V(.235f, .195f, .125f), MT_BURLAP) : f.paint(V(.06f, .06f, .065f), MT_RUBBER), f.zone = a == 1 ? 3 : 0; }
    void tape() { f.paint(V(.30f, .27f, .20f), MT_CLOTH); }
    void hole() { f.paint(V(.003f, .003f, .003f), MT_PLAIN); }
    void lamp() { f.paint(a == 0 ? V(1, .30f, .06f) : a == 1 ? V(.35f, 1, .25f) : V(.30f, .62f, 1), MT_GLOW); }
    // ---- simple shapes, by where they begin and end
    void bx(float z0, float z1, float y0, float y1, float w, float bev = .002f, float x = 0) { f.box(V(x, (y0 + y1) / 2, (z0 + z1) / 2), V(2 * w, y1 - y0, z1 - z0), bev); }
    void pr(const std::vector<P2>& o, float w, float bev = .003f) { f.outline(o, -w, w, bev); }
    void pan(const std::vector<P2>& o, float w, float thick = .0016f) { f.outline(o, w - .002f, w + thick, .0008f), f.outline(o, -w - thick, -w + .002f, .0008f); } // a plate on both sides
    void rod(float y, float z0, float z1, float r0, float r1, int n = 12, float bev = .0015f, float x = 0) { f.cyl(V(x, y, z0), V(x, y, z1), r0, r1, n, bev); }
    void disc(float y, float z, float r, int n = 10, float x = 0) { f.turned(V(x, y, z), V(x, y, z + .001f), { { r, 0 }, { r, .0006f }, { 0, .0006f } }, n); }
    void rivets(float z0, float z1, float y, float w, int n) {
        steel();
        for (int i = 0; i < n; i++)
            for (int s = -1; s <= 1; s += 2) {
                const float z = n > 1 ? z0 + (z1 - z0) * i / (n - 1) : z0;
                f.turned(V(s * w, y, z), V(s * (w + .0022f), y, z), { { .0034f, 0 }, { .0026f, .0018f }, { 0, .0022f } }, 6);
            }
    }
    void rail(float z0, float z1, float y = RAIL) {
        dark(), bx(z0, z1, y - .0100f, y - .0028f, .0076f, 0);
        const int n = tmax(2, (int)((z1 - z0) / .0175f));
        for (int i = 0; i < n; i++) { const float m = z0 + (i + .5f) * (z1 - z0) / n; bx(m - .0048f, m + .0048f, y - .0032f, y, .0106f, 0); }
    }
    void grip(bool pistol = false) {
        static const std::vector<P2> R = { { -.0120f, .0330f }, { -.0165f, .0140f }, { -.0190f, -.0080f }, { -.0255f, -.0380f }, { -.0325f, -.0700f }, { -.0310f, -.0820f }, { .0040f, -.0860f }, { .0060f, -.0600f }, { .0110f, -.0360f }, { .0125f, -.0140f }, { .0170f, .0060f }, { .0215f, .0330f } };
        static const std::vector<P2> S = { { -.0120f, .0330f }, { -.0190f, .0140f }, { -.0200f, -.0080f }, { -.0265f, -.0380f }, { -.0325f, -.0700f }, { -.0310f, -.0820f }, { .0040f, -.0870f }, { .0110f, -.0800f }, { .0120f, -.0600f }, { .0165f, -.0360f }, { .0185f, -.0140f }, { .0255f, .0330f } };
        const float k = pistol ? .0055f : 0;
        other(), pr(pistol ? S : R, .0140f, .0050f);
        cloth(), pan({ { -.0135f, .004f }, { -.0230f, -.040f }, { -.0270f, -.070f }, { .0000f + k, -.072f }, { .0050f + k, -.040f }, { .0085f + k, -.004f } }, .0134f, .0014f);
        if (a == 0) steel(), bx(-.0315f, .0060f + k, -.0900f, -.0840f, .0146f, .0012f);
        if (a == 1) tape(), bx(-.0275f, .0100f + k, -.0560f, -.0490f, .0152f, .0008f);
        if (a == 2) skin(), bx(-.0315f, .0060f + k, -.0905f, -.0845f, .0144f, .0020f);
        a == 2 ? skin() : dark();
        const vec3 G[4] = { V(0, .030f, .0215f + k), V(0, -.0065f, .036f + k), V(0, -.0080f, .0640f), V(0, .027f, .0805f) };
        for (int i = 0; i < 3; i++) f.beam(G[i], G[i + 1], .0075f, .0034f, .0006f);
        steel(), bx(.0430f + k * .5f, .0470f + k * .5f, -.0005f, .0300f, .0028f, 0);
    }
    void port(float y, float z, float w, float l = .055f) { // where the cases come out, on the right
        hole(), f.box(V(-w, y, z), V(.0016f, .0170f, l), 0), steel(), f.box(V(-w - .0004f, y + .0010f, z - l * .12f), V(.0022f, .0115f, l * .70f), .0006f);
    }
    // ---- the big pieces, each army's way
    void body(float z0, float z1, float well = .103f) { // well: where a magazine goes in, 0 for none
        if (a == 0) {
            skin(), bx(z0, z1, .0500f, .0905f, .0205f, .0030f);
            other(), pr({ { z0 + .004f, .0520f }, { z0 + .002f, .0330f }, { -.040f, .0210f }, { .072f, .0200f }, { z1 - .004f, .0220f }, { z1, .0520f } }, .0188f, .0025f);
            if (well) dark(), bx(well - .037f, well + .037f, .0050f, .0480f, .0180f, .0025f);
            pan({ { z0 + .012f, .0600f }, { -.012f, .0600f }, { -.012f, .0830f }, { z0 + .012f, .0830f } }, .0200f, .0022f), port(.0690f, .034f, .0206f);
            rivets(z0 + .010f, z1 - .012f, .0555f, .0205f, 5);
            t.side = .0205f;
        } else if (a == 1) {
            dark(), rod(.0700f, z0, z1, .0190f, .0190f, 12, .0030f);
            skin(), pr({ { z0 + .008f, .0580f }, { z0 + .014f, .0350f }, { -.035f, .0215f }, { .074f, .0215f }, { z1, .0300f }, { z1, .0580f } }, .0172f, .0035f);
            for (float z : { z0 + .006f, .066f, z1 - .020f }) skin(), bx(z, z + .013f, .0440f, .0905f, .0200f, .0020f);
            if (well) other(), pr({ { well - .036f, .0060f }, { well + .034f, .0110f }, { well + .038f, .0400f }, { well - .040f, .0400f } }, .0168f, .0025f);
            tape(), bx(-.030f, -.012f, .0480f, .0898f, .0198f, .0015f), port(.0700f, .034f, .0188f);
            dark(), bx(z0 + .01f, z1, .0860f, .0900f, .0060f, 0);
            t.side = .0192f;
        } else {
            skin(), pr({ { z0, .0460f }, { z0 + .020f, .0300f }, { -.035f, .0210f }, { .070f, .0200f }, { z1 - .010f, .0240f }, { z1, .0420f }, { z1, .0780f }, { z1 - .012f, .0905f }, { z0 + .016f, .0905f }, { z0, .0800f } }, .0182f, .0060f);
            if (well) skin(), pr({ { well - .034f, .0070f }, { well + .032f, .0050f }, { well + .036f, .0300f }, { well - .038f, .0300f } }, .0170f, .0035f);
            other(), pan({ { z0 + .030f, .0440f }, { z1 - .012f, .0400f }, { z1 - .012f, .0540f }, { z0 + .030f, .0600f } }, .0178f, .0014f), port(.0715f, .030f, .0184f, .048f);
            lamp();
            for (int s = -1; s <= 1; s += 2) f.box(V(s * .0184f, .0650f, tmin(z1 - .040f, .095f)), V(.0012f, .0022f, .034f), 0);
            t.side = .0185f;
        }
    }
    void hand(float z0, float z1, float top = .0905f) { // what the left hand holds: 42 mm wide and its bottom at 11 mm on every gun
        t.front = z1;
        if (a == 0) {
            skin(), bx(z0, z1, .0110f, top, .0220f, .0040f);
            const int n = tmax(2, (int)((z1 - z0 - .03f) / .042f));
            hole();
            for (int i = 0; i < n; i++)
                for (int s = -1; s <= 1; s += 2) f.box(V(s * .0221f, (.011f + top) / 2 + .008f, z0 + .018f + (i + .5f) * (z1 - z0 - .036f) / n), V(.0012f, .0100f, .0240f), 0);
            other(), bx(z1 - .020f, z1 + .003f, .0140f, top - .002f, .0232f, .0030f), rivets(z0 + .008f, z1 - .009f, .0260f, .0222f, 2);
        } else if (a == 1) {
            cloth(), pr({ { z0, .0180f }, { z0 + .010f, .0110f }, { z1 - .022f, .0110f }, { z1, .0230f }, { z1, .0480f }, { z0, .0500f } }, .0212f, .0060f);
            tape();
            for (float k : { .12f, .50f, .84f }) { const float z = lerpf(z0, z1, k); bx(z, z + .0100f, .0098f + (k > .8f ? .004f : 0), .0500f, .0218f, .0020f); }
            if (top > .07f) {
                skin(), bx(z0 - .004f, z1, top - .0130f, top, .0125f, .0020f);
                for (float z : { z0 + .012f, z1 - .016f }) bx(z, z + .010f, .0440f, top - .002f, .0148f, .0016f);
                steel(), rod(.0810f - (.0905f - top), z0, z1 + .010f, .0042f, .0042f, 6, 0);
            }
        } else {
            other(), pr({ { z0, .0110f }, { z1 - .040f, .0110f }, { z1 - .006f, .0300f }, { z1 + .004f, top - .024f }, { z1 - .008f, top }, { z0, top } }, .0212f, .0075f);
            const float m = (.011f + top) / 2;
            skin(), pan({ { z0 + .010f, m }, { z1 - .024f, m + .006f }, { z1 - .014f, m + .016f }, { z0 + .010f, m + .016f } }, .0206f, .0014f);
        }
    }
    void barrel(float y, float z0, float z1, float r, bool plain = false) {
        t.tip = V(0, y, z1), t.bore = r * 1.5f;
        if (a == 0) {
            dark(), rod(y, z0, plain ? z1 : z1 - .050f, r * 1.25f, r * 1.25f, 12, .0010f);
            if (!plain) {
                bx(z1 - .056f, z1, y - r * 1.9f, y + r * 1.9f, r * 1.9f, .0022f), hole();
                for (int i = 0; i < 2; i++)
                    for (int s = -1; s <= 1; s += 2) f.box(V(s * r * 1.9f, y, z1 - .018f - i * .018f), V(.0010f, r * 1.9f, .0075f), 0);
                steel(), bx(z1 - .064f, z1 - .056f, y - r * 1.5f, y + r * 1.5f, r * 1.5f, 0);
            }
        } else if (a == 1) {
            dark(), rod(y, z0, z1 - .040f, r, r, 12, .0010f);
            if (!plain) f.turned(V(0, y, z1 - .046f), V(0, y, z1), { { r, 0 }, { r * 1.25f, .003f }, { r * 1.25f, .012f }, { r * .95f, .016f }, { r * 1.7f, .046f }, { r * .9f, .046f }, { r * .7f, .030f } }, 12);
            else rod(y, z1 - .040f, z1, r * 1.1f, r, 12, .0010f);
        } else {
            skin(), rod(y, z0, z1 - .030f, r * 1.5f, r * 1.5f, 14, .0020f);
            other(), f.turned(V(0, y, z1 - .030f), V(0, y, z1), { { r * 1.5f, 0 }, { r * 1.5f, .024f }, { r * 1.25f, .030f }, { r * .75f, .030f }, { r * .75f, .012f } }, 14);
        }
        hole(), disc(y, plain || a == 0 ? z1 : z1 - .012f, r * .75f);
    }
    void stock(float back, bool slight = false) {
        t.butt = V(0, a == 2 ? .034f : .033f, back);
        if (slight) { // folds away: wire, a strut or a blade
            if (a == 0) {
                steel();
                for (int s = -1; s <= 1; s += 2) rod(.0760f, back + .006f, -.060f, .0045f, .0045f, 8, 0, s * .0125f), f.pipe(V(s * .0125f, .0760f, back + .010f), V(s * .0125f, .0000f, back + .010f), .0045f, 8);
                skin(), bx(-.082f, -.066f, .0560f, .0880f, .0180f, .0020f);
            } else if (a == 1) skin(), f.beam(V(0, .0720f, -.066f), V(0, .0720f, back + .008f), .0130f, .0110f, .0020f), f.beam(V(0, .0680f, back + .070f), V(0, .0050f, back + .010f), .0110f, .0090f, .0020f), tape(), bx(back + .035f, back + .062f, .0640f, .0800f, .0082f, .0020f);
            else skin(), pr({ { -.060f, .0840f }, { -.060f, .0560f }, { back + .070f, .0520f }, { back + .010f, .0020f }, { back + .010f, .0840f } }, .0085f, .0030f);
            rubber(), bx(back - .004f, back + .012f, -.0100f, .0870f, .0150f, .0035f);
            return;
        }
        if (a == 0) {
            dark(), rod(.0660f, back + .050f, -.062f, .0150f, .0150f, 10, .0010f);
            skin(), pr({ { -.108f, .0820f }, { -.108f, .0450f }, { -.140f, .0380f }, { back + .052f, -.0120f }, { back + .012f, -.0220f }, { back + .012f, .0880f }, { back + .030f, .0900f }, { -.118f, .0900f } }, .0180f, .0045f);
            other(), bx(back + .060f, -.125f, .0865f, .0945f, .0130f, .0025f), rivets(back + .034f, -.126f, .0700f, .0180f, 3);
            rubber(), bx(back - .004f, back + .014f, -.0240f, .0905f, .0184f, .0040f);
        } else if (a == 1) {
            skin(), f.beam(V(0, .0790f, -.066f), V(0, .0790f, back + .010f), .0170f, .0130f, .0025f), f.beam(V(0, .0330f, -.060f), V(0, -.0100f, back + .012f), .0150f, .0120f, .0025f);
            f.beam(V(0, .0760f, back + .070f), V(0, .0060f, back + .060f), .0120f, .0100f, .0020f), f.beam(V(0, .0790f, -.072f), V(0, .0300f, -.072f), .0160f, .0120f, .0020f);
            cloth(), bx(back + .040f, back + .112f, .0705f, .0890f, .0118f, .0045f), tape(), bx(back + .046f, back + .054f, .0700f, .0896f, .0124f, .0030f), bx(back + .096f, back + .104f, .0700f, .0896f, .0124f, .0030f);
            rubber(), bx(back - .004f, back + .013f, -.0240f, .0905f, .0168f, .0040f);
        } else {
            skin(), pr({ { -.072f, .0860f }, { -.072f, .0360f }, { -.112f, .0330f }, { back + .050f, -.0060f }, { back + .010f, -.0120f }, { back + .010f, .0800f }, { back + .030f, .0870f } }, .0148f, .0062f);
            other(), pan({ { -.125f, .0480f }, { back + .050f, .0200f }, { back + .030f, .0240f }, { back + .030f, .0620f }, { -.125f, .0680f } }, .0140f, .0014f);
            rubber(), bx(back - .004f, back + .012f, -.0150f, .0830f, .0150f, .0045f);
        }
    }
    void mag(float z, float len_, float deep = .060f, float wide = .0125f, float bend = .30f, float y = .018f) {
        bend = a == 0 ? 0 : a == 1 ? bend * 1.7f : bend * .5f, len_ *= P(.88f, 1.15f, 1);
        const int n = a == 0 ? 1 : 5;
        std::vector<P2> F, B;
        float k = -PI / 2;
        P2 q = { z, y };
        for (int i = 0; i <= n; i++) {
            const P2 d = { cosf(k), sinf(k) };
            F.push_back({ q.x - d.y * deep / 2, q.y + d.x * deep / 2 }), B.push_back({ q.x + d.y * deep / 2, q.y - d.x * deep / 2 });
            if (i < n) q.x += d.x * len_ / n, q.y += d.y * len_ / n, k += bend / n;
        }
        for (int i = 0; i < n; i++) { // link by link: a curve has no middle that sees all of it
            vec3 c[8];
            for (int j = 0; j < 8; j++) { const P2 p = (j & 4 ? F : B)[j & 2 ? i : i + 1]; c[j] = V(j & 1 ? wide : -wide, p.y, p.x); }
            a == 1 && i % 2 ? dark() : other(), f.hexa(c, n > 1 ? .0008f : .0025f);
        }
        t.mag = V(0, q.y, q.x), t.tilt = k + PI / 2, t.deep = deep, t.wide = wide;
        if (a == 0) { // pressed ribs, a steel foot
            dark();
            for (float u : { .28f, .55f }) pan({ { z + deep * .36f, y - len_ * u - .010f }, { z + deep * .36f, y - len_ * u }, { z - deep * .36f, y - len_ * u }, { z - deep * .36f, y - len_ * u - .010f } }, wide - .0004f, .0014f);
            steel(), bx(z - deep * .54f, z + deep * .54f, q.y - .007f, q.y + .002f, wide + .0016f, .0016f);
        } else if (a == 1) {
            const int i = 3;
            tape();
            vec3 c[8];
            for (int j = 0; j < 8; j++) { const P2 p0 = (j & 4 ? F : B)[i], p1 = (j & 4 ? F : B)[i + 1]; const float u = j & 2 ? .25f : .75f, o = j & 4 ? .0012f : -.0012f; c[j] = V((j & 1 ? 1 : -1) * (wide + .0010f), lerpf(p0.y, p1.y, u), lerpf(p0.x, p1.x, u) + o); }
            f.hexa(c, .0008f);
        } else { // you see how many are left
            lamp();
            for (int s = -1; s <= 1; s += 2)
                for (int i = 1; i < 4; i++) f.box(V(s * (wide + .0002f), lerpf(F[i].y, B[i].y, .3f), lerpf(F[i].x, B[i].x, .3f)), V(.0010f, .0090f, .0030f), 0);
        }
    }
    void drum(float z, float y, float r, float half, float x = 0) { // lies across
        other(), f.cyl(V(x - half, y, z), V(x + half, y, z), r, r, 16, .0040f), skin(), f.cyl(V(x - half - .002f, y, z), V(x + half + .002f, y, z), r * .62f, r * .62f, 12, .0020f);
        steel(), f.cyl(V(x - half - .004f, y, z), V(x + half + .004f, y, z), r * .18f, r * .18f, 8, .0010f);
        t.mag = V(0, y - r, z), t.tilt = 0, t.deep = r, t.wide = half;
    }
    void bipod(float z, float y) {
        dark(), bx(z - .012f, z + .012f, y - .004f, y + .008f, .0160f, .0020f), steel();
        for (int s = -1; s <= 1; s += 2) f.beam(V(s * .0130f, y - .002f, z), V(s * .0170f, y - .008f, z - .110f), .0065f, .0065f, .0010f);
    }
    void handle(float z, float l, float y = .1000f) { // to carry it by: beside the rail
        dark(), f.beam(V(-.022f, .078f, z), V(-.040f, y + .016f, z), .007f, .007f, .0010f), f.beam(V(-.022f, .078f, z + l), V(-.040f, y + .016f, z + l), .007f, .007f, .0010f);
        cloth(), rod(y + .018f, z - .012f, z + l + .012f, .0085f, .0085f, 8, .0015f, -.041f);
    }
    void glass(float y, float z0, float r, float l, float big = 1) { // a long scope
        const float e = r * 1.28f * big;
        a == 2 ? skin() : dark();
        f.turned(V(0, y, z0), V(0, y, z0 + l), { { r * .8f, 0 }, { r, .003f }, { r, l * .12f }, { r * .74f, l * .18f }, { r * .74f, l * .68f }, { e, l * .80f }, { e, l }, { e * .9f, l }, { e * .9f, l - .010f } }, 14);
        f.paint(V(.02f, .05f, .07f), MT_GLASS), disc(y, z0 + l - .012f, e * .9f, 14), f.turned(V(0, y, z0 + .004f), V(0, y, z0), { { r * .8f, 0 }, { r * .8f, .001f }, { 0, .001f } }, 12);
        other();
        for (float k : { .26f, .60f }) bx(z0 + l * k - .008f, z0 + l * k + .008f, .0880f, y + r * .2f, .0120f, .0016f), bx(z0 + l * k - .008f, z0 + l * k + .008f, y - r * .85f, y + r * .85f, r * .86f, .0020f);
        steel(), f.cyl(V(0, y, z0 + l * .43f), V(0, y + r + .010f, z0 + l * .43f), .0100f, .0090f, 10, .0010f), f.cyl(V(0, y, z0 + l * .43f), V(-r - .010f, y, z0 + l * .43f), .0100f, .0090f, 10, .0010f);
        lamp(), bx(z0 + l * .30f, z0 + l * .34f, y + r * .70f, y + r * .78f, .0016f, 0);
    }
    void bolt(float z, float y = .072f) { // a lever on the right
        steel(), f.pipe(V(-.016f, y, z), V(-.042f, y - .022f, z - .006f), .0046f, 8), cloth(), f.ball(V(-.045f, y - .025f, z - .007f), V(.0090f, .0090f, .0090f), 8, 5);
    }
    void irons(float z0, float z1, float y) { // rear notch and front post of a pistol; the eye is at height y
        dark();
        for (int s = -1; s <= 1; s += 2) bx(z0, z0 + .007f, y - .0100f, y + .0016f, .0026f, 0, s * .0052f);
        bx(z1 - .005f, z1, y - .0100f, y + .0004f, .0012f, 0), lamp(), bx(z1 - .0058f, z1 - .005f, y - .0018f, y + .0002f, .0011f, 0);
        t.sight = y;
    }
    // ---- a pistol's frame and slide, its muzzle at z
    void pistol(float z, float w = .0128f, float top = .0720f) {
        t.handy = true, t.side = w, t.tip = V(0, .057f, z), t.bore = .0095f, t.butt = V(0, .014f, .115f), t.mag = V(0, -.088f, -.012f), t.tilt = 0, t.deep = .040f, t.wide = .0140f;
        grip(true);
        other(), pr({ { -.042f, .0440f }, { -.036f, .0260f }, { .084f, .0240f }, { z - .022f, .0270f }, { z - .016f, .0440f } }, w * .93f, .0025f);
        if (a == 0) {
            skin(), bx(-.046f, z - .006f, .0436f, top, w, .0025f), dark();
            for (int i = 0; i < 5; i++) bx(-.040f + i * .0065f, -.037f + i * .0065f, .0480f, top - .005f, w + .0008f, 0);
            rivets(.014f, .014f, .0340f, w * .93f, 1);
        } else if (a == 1) { // the barrel lies open in front
            skin(), bx(-.046f, .040f, .0436f, top, w, .0030f), bx(z - .040f, z - .012f, .0436f, top, w, .0030f);
            for (int s = -1; s <= 1; s += 2) bx(.038f, z - .036f, .0440f, .0530f, .0030f, 0, s * (w - .0030f));
            tape(), bx(-.036f, -.022f, .0450f, top + .0008f, w + .0008f, .0015f);
        } else {
            skin(), pr({ { -.046f, .0440f }, { z - .004f, .0440f }, { z - .010f, top - .010f }, { z - .030f, top }, { -.036f, top }, { -.048f, top - .010f } }, w, .0045f);
            other(), pan({ { -.030f, .0500f }, { z - .034f, .0490f }, { z - .040f, .0560f }, { -.030f, .0600f } }, w - .0004f, .0010f), lamp();
            for (int s = -1; s <= 1; s += 2) f.box(V(s * w, .0650f, .010f), V(.0010f, .0018f, .020f), 0);
        }
        port(.0640f, .050f, w, .038f), steel(), rod(.057f, .030f, z, .0080f, .0076f, 12, .0008f), hole(), disc(.057f, z, .0052f);
        irons(-.036f, z - .020f, top + .0085f);
    }
    // ---- a tube for the shoulder
    void shoulder(float r, float z0, float z1) {
        const float y = .105f;
        t.tube = true, t.sight = .163f, t.tip = V(0, y, z1), t.bore = r, t.side = r, t.butt = V(0, .030f, -.205f), t.mag = V(0, .020f, .135f), t.deep = .050f, t.wide = .0150f;
        if (a == 0) {
            skin(), bx(z0 + .060f, z1 - .070f, y - r, y + r, r, r * .30f), other(), bx(z1 - .080f, z1, y - r * 1.13f, y + r * 1.13f, r * 1.13f, r * .30f), bx(z0, z0 + .070f, y - r * 1.16f, y + r * 1.16f, r * 1.16f, r * .30f);
            for (float z : { z0 + .16f, .115f }) dark(), bx(z, z + .022f, y - r * 1.07f, y + r * 1.07f, r * 1.07f, r * .25f), rivets(z + .011f, z + .011f, y - r * .4f, r * 1.07f, 1), rivets(z + .011f, z + .011f, y + r * .4f, r * 1.07f, 1);
        } else if (a == 1) {
            skin(), rod(y, z0 + .050f, z1 - .020f, r, r, 18, .0020f), other(), rod(y, z0, z0 + .060f, r * 1.34f, r, 18, .0030f);
            for (int i = 0; i < 6; i++) { const float k = i * PI / 3 + PI / 6; dark(), f.beam(V(cosf(k) * r * 1.02f, y + sinf(k) * r * 1.02f, z1 - .150f), V(cosf(k) * r * 1.22f, y + sinf(k) * r * 1.22f, z1), .006f, .006f, 0); }
            dark(), rod(y, z1 - .010f, z1, r * 1.26f, r * 1.26f, 18, .0030f);
            cloth(), rod(y, .120f, .200f, r * 1.05f, r * 1.05f, 14, .0030f), tape(), rod(y, .116f, .126f, r * 1.08f, r * 1.08f, 14, .0015f), rod(y, .194f, .204f, r * 1.08f, r * 1.08f, 14, .0015f);
        } else {
            skin(), f.turned(V(0, y, z0), V(0, y, z1), { { 0, .002f }, { r * .98f, 0 }, { r * 1.16f, .030f }, { r * 1.16f, .070f }, { r, .120f }, { r, z1 - z0 - .110f }, { r * 1.14f, z1 - z0 - .070f }, { r * 1.14f, z1 - z0 - .012f }, { r * 1.04f, z1 - z0 }, { r * .9f, z1 - z0 } }, 18);
            other(), rod(y, .060f, .215f, r * 1.03f, r * 1.03f, 18, .0030f), lamp(), rod(y, .218f, .221f, r * 1.012f, r * 1.012f, 18, 0);
        }
        hole(), disc(y, z1 - (a == 1 ? 0 : .001f), r * .9f, 16), f.turned(V(0, y, z0), V(0, y, z0 - .001f), { { r * .8f, 0 }, { r * .8f, .001f }, { 0, .001f } }, 14);
        other(), pr({ { -.064f, .0640f }, { -.056f, .0240f }, { .100f, .0220f }, { .114f, .0400f }, { .114f, .0640f } }, .0170f, .0035f);
        hand(.170f, .350f, .0600f), rubber(), pr({ { -.250f, .0620f }, { -.246f, .0240f }, { -.180f, .0100f }, { -.120f, .0190f }, { -.110f, .0620f } }, .0200f, .0060f);
        // the bracket to the left that carries the red dot, which Hold1::gear() puts on it
        dark(), f.box(V(.056f, .1165f, .040f), V(.052f, .012f, .070f), .0020f), a == 2 ? skin() : other(), f.box(V(.067f, .1090f, .040f), V(.022f, .014f, .050f), .0020f);
        grip();
    }
    void finish() {
        if (a == 2) // kept clean: no paint comes off at its edges
            for (Vtx& q : f.v)
                if (q.c[3] == 191) q.c[3] = 255;
        t.made = true;
    }
    void build(int kind);
};

inline void Smith::build(int kind) {
    auto railed = [&](float z0, float z1) { rail(z0, z1), t.rail = true; };
    const float T = P(.0115f, .0092f, .0094f); // how thick a rifle's barrel is
    switch (kind) {
    case KD_ASSAULT:
    case KD_TUBED: {
        const bool tubed = kind == KD_TUBED;
        const float end = P(.575f, .505f, .610f);
        if (a == 1) { // the magazine sits behind the grip
            body(-.080f, .160f, 0), skin(), pr({ { -.242f, .0880f }, { -.242f, -.0200f }, { -.172f, -.0080f }, { -.078f, .0240f }, { -.064f, .0880f } }, .0188f, .0050f);
            other(), pan({ { -.212f, .0300f }, { -.120f, .0450f }, { -.120f, .0760f }, { -.212f, .0760f } }, .0184f, .0016f);
            tape(), bx(-.110f, -.098f, .0180f, .0890f, .0196f, .0020f), rubber(), bx(-.258f, -.240f, -.0240f, .0905f, .0180f, .0045f), t.butt = V(0, .033f, -.258f);
            mag(-.140f, .140f, .058f, .0122f, .24f, .012f);
        } else body(-.078f, .152f), stock(-.238f), mag(.103f, .150f);
        if (tubed) { // the hand holds the tube
            dark(), rod(.0320f, .152f, .420f, .0200f, .0200f, 14, .0020f), skin(), rod(.0320f, .175f, .345f, .0212f, .0212f, 14, .0030f);
            steel(), rod(.0320f, .410f, .440f, .0225f, .0225f, 14, .0020f), hole(), disc(.0320f, .4401f, .0165f, 12);
            other(), bx(.152f, .405f, .0540f, .0905f, .0190f, .0035f), a == 1 ? tape() : steel(), rod(.0320f, .365f, .378f, .0222f, .0222f, 14, .0010f);
            if (a == 0) rivets(.170f, .390f, .0720f, .0190f, 4);
            if (a == 2) lamp(), rod(.0320f, .352f, .355f, .0207f, .0207f, 14, 0);
        } else hand(.155f, P(.402f, .380f, .425f));
        barrel(.062f, .360f, tubed ? end + .02f : end, T), railed(-.070f, P(.398f, .370f, .410f));
        break;
    }
    case KD_SNIPER:
    case KD_HEAVY: {
        const bool big = kind == KD_HEAVY;
        const float end = big ? P(1.02f, .98f, 1.08f) : P(.86f, .83f, .90f), r = T * (big ? 1.45f : 1.12f);
        body(-.095f, big ? .215f : .190f, .112f), stock(big ? -.275f : -.255f), mag(.112f, big ? .100f : .075f, big ? .092f : .080f, big ? .0165f : .0134f, .10f);
        hand(big ? .215f : .190f, big ? .470f : .440f, .0580f), barrel(.072f, .18f, end, r, big);
        if (big) { // a brake as big as a fist
            if (a == 0) dark(), bx(end - .100f, end - .004f, .0400f, .1040f, .0310f, .0050f), hole();
            else if (a == 1) skin(), bx(end - .100f, end - .078f, .0440f, .1000f, .0270f, .0040f), bx(end - .060f, end - .038f, .0440f, .1000f, .0270f, .0040f), bx(end - .020f, end, .0440f, .1000f, .0270f, .0040f), hole();
            else skin(), rod(.072f, end - .130f, end - .002f, .0300f, .0260f, 16, .0060f), hole();
            if (a != 1) for (int i = 0; i < 3; i++) for (int s = -1; s <= 1; s += 2) f.box(V(s * (a ? .0285f - i * .0008f : .0311f), .072f, end - .082f + i * .026f), V(.0016f, a ? .020f : .044f, .013f), 0);
            hole(), disc(.072f, end, .0120f, 12), steel(), f.turned(V(0, .072f, .300f), V(0, .072f, .470f), { { r * 1.2f, 0 }, { r * 2.2f, .006f }, { r * 2.2f, .160f }, { r * 1.2f, .170f } }, 12); // the recoil spring's sleeve
        } else if (a == 0) for (int i = 0; i < 3; i++) steel(), rod(.072f, .48f + i * .060f, .496f + i * .060f, r * 1.9f, r * 1.9f, 8, .0015f);
        else if (a == 1) cloth(), rod(.072f, .50f, .62f, r * 1.7f, r * 1.6f, 10, .0030f), tape(), rod(.072f, .50f, .51f, r * 1.9f, r * 1.9f, 10, .0010f), rod(.072f, .605f, .615f, r * 1.9f, r * 1.9f, 10, .0010f);
        glass(.138f, big ? -.125f : -.115f, big ? .0230f : .0205f, big ? .360f : .330f, big ? 1.1f : 1), bolt(-.030f), bipod(big ? .500f : .465f, .0230f), t.sight = .138f;
        break;
    }
    case KD_GRENADES:
        body(-.078f, .100f, 0), stock(-.232f), hand(.190f, .345f, .0560f);
        if (a == 0) { // a revolving drum of six
            other(), rod(.0600f, .104f, .186f, .0460f, .0460f, 12, .0040f), steel(), hole();
            for (int i = 0; i < 6; i++) hole(), disc(.0600f + sinf(i * PI / 3) * .028f, .1862f, .0115f, 8, cosf(i * PI / 3) * .028f);
            skin(), bx(.096f, .194f, .0960f, .1060f, .0160f, .0025f), t.mag = V(0, .015f, .145f), t.deep = .060f, t.wide = .020f;
        } else if (a == 1) mag(.142f, .135f, .082f, .0210f, .24f, .040f), skin(), bx(.098f, .190f, .0400f, .0900f, .0230f, .0040f);
        else skin(), f.turned(V(0, .056f, .100f), V(0, .056f, .190f), { { .020f, 0 }, { .0430f, .012f }, { .0430f, .078f }, { .0300f, .090f } }, 18), lamp(), rod(.056f, .143f, .146f, .0434f, .0434f, 18, 0), t.mag = V(0, .014f, .145f), t.deep = .060f, t.wide = .018f;
        a == 2 ? skin() : dark(), rod(.0800f, .186f, P(.400f, .420f, .430f), .0240f, .0240f, 16, .0020f), steel(), rod(.0800f, P(.380f, .400f, .410f), P(.412f, .432f, .442f), .0275f, .0275f, a == 0 ? 8 : 16, .0030f);
        hole(), disc(.0800f, P(.412f, .432f, .442f), .0205f, 14), t.tip = V(0, .0800f, P(.412f, .432f, .442f)), t.bore = .024f;
        if (a == 1) cloth(), rod(.0800f, .300f, .360f, .0258f, .0258f, 12, .0030f);
        railed(-.070f, .090f);
        break;
    case KD_BURST:
        body(-.080f, .160f, .108f), stock(-.236f), mag(.108f, .135f, .064f, .0122f, .20f), hand(.162f, P(.350f, .345f, .390f));
        barrel(.060f, .330f, P(.540f, .520f, .590f), T * .95f); // three ribs on the barrel: three shots
        for (int i = 0; i < 3; i++) { const float z = P(.385f, .385f, .430f) + i * .028f; a == 2 ? lamp() : a == 1 ? tape() : steel(); a == 0 ? bx(z, z + .012f, .0400f, .0800f, .0200f, .0020f) : rod(.060f, z, z + (a == 2 ? .004f : .012f), T * (a == 2 ? 1.5f : 1.8f), T * (a == 2 ? 1.5f : 1.8f), 12, a == 2 ? 0 : .0015f); }
        skin(), pr({ { .040f, .0880f }, { .150f, .0880f }, { P(.330f, .310f, .370f), .0905f }, { .150f, .0935f }, { .040f, .0935f } }, .0150f, .0010f), railed(-.072f, P(.330f, .320f, .370f));
        break;
    case KD_SHOTGUN: {
        const float end = P(.540f, .560f, .600f), y = .074f;
        body(-.080f, .165f, 0), stock(-.234f), barrel(y, .150f, end, .0130f, true);
        a == 2 ? skin() : dark(), rod(.0410f, .155f, end - .045f, .0125f, .0125f, 12, .0020f);
        if (a == 0) skin(), bx(.190f, .350f, .0100f, .0590f, .0228f, .0050f), hole();
        else if (a == 1) cloth(), rod(.0350f, .190f, .350f, .0240f, .0240f, 12, .0060f), tape();
        else other(), pr({ { .190f, .0110f }, { .330f, .0110f }, { .356f, .0250f }, { .350f, .0580f }, { .190f, .0580f } }, .0220f, .0080f), skin();
        for (int i = 0; i < 5; i++) { const float z = .208f + i * .026f; a == 1 ? (i % 2 ? (void)0 : rod(.0350f, z, z + .008f, .0250f, .0250f, 12, .0010f)) : bx(z, z + .008f, .0200f, .0480f, a ? .0226f : .0234f, 0); }
        steel(), bx(end - .075f, end - .062f, .0270f, .0900f, .0150f, .0020f), lamp(), bx(end - .012f, end - .008f, y + .013f, y + .018f, .0016f, 0);
        for (int i = 0; i < 5; i++) f.paint(V(.50f, .09f, .05f), MT_PLAIN), f.cyl(V(t.side + .011f, .040f, .020f + i * .024f), V(t.side + .011f, .072f, .020f + i * .024f), .0092f, .0092f, 8, .0015f); // spare shells on its left
        other(), bx(.006f, .130f, .0500f, .0600f, .0040f, .0010f, t.side + .003f);
        if (a == 0) dark(), bx(.170f, end - .090f, .0880f, .0930f, .0140f, .0010f), rivets(.18f, .46f, .0855f, .0132f, 3);
        t.mag = V(0, .020f, .075f), t.deep = .070f, t.wide = .0140f, railed(-.066f, .150f);
        break;
    }
    case KD_MACHINE: {
        const float end = P(.700f, .680f, .730f);
        body(-.098f, .195f, 0), stock(-.242f), hand(.200f, .400f, .0520f), barrel(.066f, .190f, end, T * 1.15f);
        if (a == 0) { // a riveted box of belt, and a square jacket
            other(), bx(.060f, .178f, -.1000f, .0160f, .0360f, .0050f), steel(), bx(.066f, .172f, .0140f, .0200f, .0300f, .0015f), rivets(.072f, .166f, -.0860f, .0360f, 2), rivets(.072f, .166f, .0020f, .0360f, 2);
            dark(), bx(.400f, .600f, .0450f, .0870f, .0210f, .0030f), hole();
            for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s += 2) f.box(V(s * .0211f, .066f, .425f + i * .050f), V(.0012f, .018f, .030f), 0);
            t.mag = V(0, -.100f, .119f), t.deep = .100f, t.wide = .034f;
        } else if (a == 1) { // a pan on its left and a bare barrel with a cloth round it
            drum(.118f, -.030f, .0620f, .0270f), skin(), bx(.100f, .136f, .0100f, .0400f, .0160f, .0025f);
            steel(), rod(.0420f, .395f, .560f, .0060f, .0060f, 8, .0010f), skin(), bx(.545f, .560f, .0340f, .0800f, .0120f, .0020f), cloth(), rod(.066f, .410f, .520f, .0165f, .0165f, 10, .0030f);
        } else { // a closed cassette, a round jacket with lights
            skin(), pr({ { .066f, .0200f }, { .060f, -.0820f }, { .076f, -.0980f }, { .168f, -.0920f }, { .180f, -.0760f }, { .176f, .0200f } }, .0290f, .0080f), other(), pan({ { .078f, -.0100f }, { .078f, -.0700f }, { .160f, -.0660f }, { .160f, -.0100f } }, .0286f, .0014f);
            other(), rod(.066f, .402f, .620f, .0205f, .0185f, 16, .0040f), lamp();
            for (int i = 0; i < 4; i++) rod(.066f, .440f + i * .040f, .443f + i * .040f, .0208f - i * .0003f, .0208f - i * .0003f, 16, 0);
            t.mag = V(0, -.096f, .120f), t.deep = .090f, t.wide = .027f;
        }
        for (int i = 0; i < 4; i++) f.paint(V(.62f, .43f, .16f), MT_GUN), rod(.034f + i * .010f, .096f, .150f, .0052f, .0030f, 6, 0, .026f + .004f * sinf(i * .9f)); // the belt goes in on the left
        skin(), bx(-.080f, .180f, .0860f, .0940f, .0200f, .0030f), handle(.120f, .070f), bipod(.440f, P(.040f, .042f, .038f)), railed(-.085f, .100f);
        break;
    }
    case KD_SILENT: {
        const float end = P(.590f, .570f, .640f), r = P(.0220f, .0200f, .0195f);
        body(-.072f, .145f), stock(-.222f, a != 0), mag(.103f, .130f, .056f, .0120f, .34f), hand(.148f, .340f);
        if (a == 0) dark(), bx(.338f, end, .0620f - r, .0620f + r, r, .0050f), steel(), bx(.345f, .358f, .0620f - r - .002f, .0620f + r + .002f, r + .002f, .0020f), bx(end - .020f, end - .008f, .0620f - r - .002f, .0620f + r + .002f, r + .002f, .0020f);
        else if (a == 1) dark(), rod(.0620f, .330f, end, r, r, 14, .0030f), cloth(), rod(.0620f, .380f, end - .060f, r + .0025f, r + .0025f, 12, .0040f), tape(), rod(.0620f, .385f, .395f, r + .004f, r + .004f, 12, .0010f), rod(.0620f, end - .080f, end - .070f, r + .004f, r + .004f, 12, .0010f);
        else skin(), rod(.0620f, .330f, end, r + .001f, r - .002f, 16, .0060f), other(), rod(.0620f, .400f, .500f, r + .0008f, r, 16, .0010f);
        hole(), disc(.0620f, end, .0070f, 10), t.tip = V(0, .0620f, end), t.bore = r * .9f, railed(-.066f, .325f);
        break;
    }
    case KD_CANNON: {
        const float end = P(.235f, .245f, .255f);
        pistol(end, .0160f, .0790f);
        a == 2 ? skin() : dark(), bx(.090f, end - .004f, .0100f, .0300f, .0120f, .0035f), steel(), rod(.057f, end - .030f, end + .004f, .0125f, .0125f, a == 0 ? 8 : 14, .0015f), hole(), disc(.057f, end + .004f, .0080f);
        if (a == 0) other(), bx(end - .060f, end - .002f, .0380f, .0760f, .0186f, .0035f), rivets(end - .045f, end - .012f, .0470f, .0186f, 2);
        if (a == 1) cloth(), bx(.100f, .130f, .0080f, .0310f, .0132f, .0040f);
        t.tip = V(0, .057f, end + .004f), t.bore = .0160f;
        break;
    }
    case KD_FLAK: {
        const float end = P(.760f, .780f, .820f);
        body(-.095f, .200f, 0), stock(-.245f), hand(.205f, .400f, .0540f);
        for (int i = 0; i < (a == 2 ? 1 : 2); i++) { // two barrels over each other; the Accord has one wide one
            const float y = a == 2 ? .072f : .0600f + i * .0280f;
            dark(), rod(y, .195f, end - .030f, a == 2 ? .0190f : .0118f, a == 2 ? .0150f : .0108f, 12, .0010f), a == 1 ? skin() : steel(), f.turned(V(0, y, end - .040f), V(0, y, end), { { .0120f, 0 }, { .0150f, .006f }, { a == 1 ? .0190f : .0150f, .040f }, { .0100f, .040f } }, 10), hole(), disc(y, end - .002f, .0105f, 10);
        }
        if (a == 0) { skin(); for (int i = 0; i < 5; i++) bx(.425f + i * .036f, .440f + i * .036f, .0420f, .1060f, .0230f, .0025f); }
        else if (a == 1) cloth(), pr({ { .420f, .0420f }, { .540f, .0440f }, { .540f, .1030f }, { .420f, .1060f } }, .0165f, .0050f), tape(), bx(.430f, .440f, .0410f, .1070f, .0172f, .0015f), bx(.520f, .530f, .0420f, .1060f, .0172f, .0015f);
        else other(), rod(.072f, .410f, .600f, .0260f, .0210f, 16, .0050f), lamp(), rod(.072f, .480f, .484f, .0248f, .0248f, 16, 0), rod(.072f, .520f, .524f, .0238f, .0238f, 16, 0);
        if (a == 2) skin(), pr({ { .070f, .0200f }, { .066f, -.0700f }, { .160f, -.0640f }, { .166f, .0200f } }, .0250f, .0080f), t.mag = V(0, -.066f, .114f), t.deep = .090f, t.wide = .0240f;
        else drum(.118f, -.016f, .0560f, .0300f);
        t.tip = V(0, a == 2 ? .072f : .074f, end), t.bore = .020f, railed(-.085f, .190f), bipod(.415f, .0300f);
        break;
    }
    case KD_NAIL: {
        const float end = P(.395f, .405f, .430f);
        body(-.070f, .130f, 0), stock(-.205f, true), hand(.190f, .330f, .0700f);
        if (a == 0) drum(.140f, .030f, .0460f, .0190f);                                                                     // nails on a coil
        else if (a == 1) skin(), pr({ { .090f, .0300f }, { .126f, .0300f }, { .190f, -.0980f }, { .154f, -.1040f } }, .0100f, .0025f), steel(), pan({ { .104f, .0100f }, { .120f, .0100f }, { .170f, -.0880f }, { .156f, -.0920f } }, .0096f, .0010f), t.mag = V(0, -.100f, .172f), t.tilt = .46f, t.deep = .038f, t.wide = .0100f; // a strip
        else mag(.120f, .110f, .046f, .0150f, .10f, .030f);
        skin(), bx(.126f, .340f, .0520f, .0905f, .0190f, .0040f);
        steel(), rod(.060f, .335f, end - .020f, .0100f, .0100f, 10, .0010f), bx(end - .030f, end, .0490f, .0710f, .0115f, .0030f), dark(), bx(.330f, end - .012f, .0380f, .0450f, .0060f, .0010f), hole(), disc(.060f, end, .0060f, 8);
        f.paint(V(.50f, .36f, .05f), MT_ARMOR), rod(.0400f, -.170f, -.074f, .0210f, .0210f, 14, .0080f), steel(), rod(.0400f, -.076f, -.062f, .0080f, .0080f, 8, .0010f); // its gas
        t.tip = V(0, .060f, end), t.bore = .0120f, railed(-.062f, .320f);
        break;
    }
    case KD_CARBINE:
        body(-.072f, .140f), stock(-.212f, true), mag(.103f, .125f, .058f, .0122f, .30f), hand(.142f, .315f), barrel(.062f, .300f, P(.440f, .430f, .475f), T * .95f), railed(-.066f, .305f);
        if (a == 0) dark(), bx(.316f, .350f, .0300f, .0860f, .0170f, .0030f);
        if (a == 1) skin(), f.beam(V(0, .0905f, .320f), V(0, .0640f, .372f), .0080f, .0060f, .0010f);
        break;
    case KD_SMG:
        body(-.066f, .135f), stock(-.205f, true), mag(.103f, .175f, .036f, .0106f, .16f), hand(.137f, .315f);
        if (a == 0) dark(), rod(.062f, .300f, .400f, .0175f, .0175f, 8, .0020f), hole(), disc(.062f, .400f, .0080f);
        else if (a == 1) { dark(), rod(.062f, .300f, .410f, .0085f, .0085f, 10, .0010f), skin(); for (int i = 0; i < 3; i++) rod(.062f, .325f + i * .028f, .335f + i * .028f, .0160f, .0160f, 10, .0020f); hole(), disc(.062f, .410f, .0060f); }
        else skin(), rod(.062f, .300f, .420f, .0155f, .0130f, 14, .0040f), hole(), disc(.062f, .420f, .0070f);
        t.tip = V(0, .062f, P(.400f, .410f, .420f)), t.bore = P(.0175f, .0120f, .0145f), railed(-.060f, .305f);
        break;
    case KD_MARKSMAN:
        body(-.088f, .160f, .110f), stock(-.250f), mag(.110f, .110f, .078f, .0134f, .12f), hand(.162f, P(.440f, .420f, .460f)), barrel(.062f, .420f, P(.720f, .690f, .760f), T), bipod(P(.455f, .435f, .475f), .0180f), railed(-.070f, P(.430f, .410f, .440f));
        if (a == 0) for (int i = 0; i < 3; i++) steel(), bx(.490f + i * .045f, .506f + i * .045f, .0460f, .0780f, .0165f, .0020f);
        if (a == 1) cloth(), rod(.062f, .480f, .580f, .0140f, .0140f, 10, .0030f);
        if (a == 2) other(), rod(.062f, .500f, .620f, .0155f, .0150f, 14, .0010f);
        break;
    case KD_LIGHT: pistol(P(.180f, .190f, .200f), P(.0130f, .0115f, .0112f), P(.0720f, .0690f, .0685f)); break;
    case KD_REVOLVER: {
        const float end = P(.220f, .235f, .250f);
        grip(true), t.handy = true, t.side = .0180f, t.butt = V(0, .016f, .125f), t.mag = V(0, -.088f, -.012f), t.deep = .040f, t.wide = .0140f;
        other(), pr({ { -.044f, .0640f }, { -.036f, .0260f }, { .030f, .0240f }, { .030f, .0760f }, { -.030f, .0760f } }, .0120f, .0040f), pr({ { .024f, .0700f }, { .088f, .0700f }, { .088f, .0780f }, { .024f, .0780f } }, .0100f, .0015f), pr({ { .024f, .0220f }, { .100f, .0220f }, { .100f, .0290f }, { .024f, .0290f } }, .0100f, .0015f);
        a == 2 ? skin() : steel(), rod(.0490f, .032f, .082f, .0200f, .0200f, a == 0 ? 6 : 18, .0030f), hole(); // the cylinder
        for (int i = 0; i < 6; i++) { const float k = i * PI / 3; disc(.0490f + sinf(k) * .0135f, .0822f, .0042f, 6, cosf(k) * .0135f); }
        for (int i = 0; i < 6 && a; i++) { const float k = i * PI / 3 + PI / 6; f.beam(V(cosf(k) * .0198f, .0490f + sinf(k) * .0198f, .044f), V(cosf(k) * .0198f, .0490f + sinf(k) * .0198f, .078f), .0050f, .0016f, 0); }
        if (a == 0) skin(), bx(.086f, end, .0400f, .0760f, .0140f, .0035f), rivets(.100f, end - .016f, .0480f, .0140f, 3);
        else if (a == 1) dark(), rod(.0600f, .086f, end, .0100f, .0090f, 12, .0010f), skin(), bx(.086f, end - .020f, .0690f, .0770f, .0060f, .0015f), rod(.0420f, .088f, .170f, .0055f, .0055f, 8, .0010f), tape(), rod(.0600f, .150f, .166f, .0112f, .0112f, 10, .0010f);
        else skin(), pr({ { .086f, .0380f }, { end - .030f, .0420f }, { end, .0560f }, { end, .0680f }, { end - .014f, .0770f }, { .086f, .0770f } }, .0115f, .0045f), other(), pan({ { .096f, .0460f }, { end - .040f, .0490f }, { end - .030f, .0580f }, { .096f, .0560f } }, .0111f, .0012f), lamp(), bx(.100f, .124f, .0640f, .0660f, .0121f, 0);
        hole(), disc(.0600f, end, .0062f), steel(), f.beam(V(0, .0600f, -.036f), V(0, .0820f, -.054f), .0070f, .0060f, .0010f); // the hammer
        irons(-.026f, end - .006f, .0850f), t.tip = V(0, .0600f, end), t.bore = .0120f;
        break;
    }
    case KD_MPISTOL:
        pistol(P(.205f, .210f, .225f), .0130f, .0730f);
        other(), bx(-.032f, .010f, P(-.165f, -.185f, -.160f), -.082f, .0098f, .0020f), t.mag = V(0, P(-.165f, -.185f, -.160f), -.011f);
        if (a == 0) dark(), rod(.057f, .160f, .250f, .0140f, .0140f, 8, .0020f), hole(), disc(.057f, .2501f, .0060f), t.tip.z = .250f;
        else if (a == 1) skin(), bx(.190f, .250f, .0440f, .0700f, .0120f, .0030f), tape(), bx(-.033f, .011f, -.140f, -.128f, .0106f, .0010f), hole(), disc(.057f, .2501f, .0060f), t.tip.z = .250f;
        else skin(), rod(.057f, .190f, .262f, .0120f, .0110f, 14, .0030f), lamp(), rod(.057f, .236f, .239f, .0122f, .0122f, 14, 0), hole(), disc(.057f, .2621f, .0060f), t.tip.z = .262f;
        break;
    case KD_TWINS:
        pistol(P(.185f, .190f, .200f), .0140f, .0740f);
        other(), bx(-.032f, .010f, P(-.140f, -.155f, -.135f), -.082f, .0098f, .0020f), t.mag = V(0, P(-.140f, -.155f, -.135f), -.011f);
        a == 1 ? cloth() : skin(), bx(.088f, P(.190f, .180f, .195f), .0060f, .0250f, .0110f, .0040f), steel(); // a second barrel below the first
        rod(.0150f, .150f, P(.200f, .205f, .215f), .0070f, .0070f, 10, .0010f), hole(), disc(.0150f, P(.200f, .205f, .215f), .0048f, 8);
        break;
    case KD_DART: {
        const float end = P(.560f, .545f, .620f);
        body(-.072f, .140f, 0), stock(-.225f, a == 1), hand(.145f, .345f);
        a == 2 ? skin() : steel(), rod(.062f, .330f, end, .0085f, .0070f, 12, .0010f), other(), rod(.062f, .345f, .385f, .0150f, .0150f, 12, .0030f), hole(), disc(.062f, end, .0048f, 8);
        // the glass with what heals in it, green whoever made it
        other(), rod(.0060f, .078f, .094f, .0220f, .0220f, 14, .0030f), rod(.0060f, .142f, .158f, .0220f, .0220f, 14, .0030f), f.paint(V(.16f, .85f, .42f), MT_GLOW), rod(.0060f, .094f, .142f, .0165f, .0165f, 12, 0);
        steel();
        for (int s = -1; s <= 1; s += 2) f.pipe(V(s * .019f, .0060f, .092f), V(s * .019f, .0060f, .144f), .0026f, 6);
        f.pipe(V(0, -.010f, .092f), V(0, -.010f, .144f), .0026f, 6);
        f.paint(V(.62f, .64f, .64f), MT_ARMOR), pan({ { .010f, .0300f }, { .062f, .0300f }, { .062f, .0420f }, { .010f, .0420f } }, t.side - .001f, .0016f); // a white band: a medic's
        t.tip = V(0, .062f, end), t.bore = .0100f, t.mag = V(0, -.018f, .118f), t.deep = .050f, t.wide = .0150f, railed(-.066f, .330f);
        break;
    }
    case KD_FLAME: {
        const float end = P(.520f, .560f, .580f), q = a == 2 ? .0f : .0360f;
        body(-.078f, .150f, 0), hand(.155f, .350f, .0700f);
        steel(), rod(.066f, .140f, end - .060f, .0125f, .0125f, 12, .0010f);
        if (a == 0) dark(), rod(.066f, .360f, end, .0260f, .0260f, 8, .0040f), hole();
        else if (a == 1) { skin(); for (int i = 0; i < 3; i++) rod(.066f, .390f + i * .055f, .404f + i * .055f, .0220f, .0220f, 10, .0020f); dark(), rod(.066f, end - .060f, end, .0140f, .0260f, 12, .0020f), hole(); }
        else skin(), rod(.066f, .350f, end, .0230f, .0190f, 16, .0050f), hole();
        disc(.066f, end, P(.0190f, .0220f, .0140f), 12);
        dark(), f.pipe(V(0, .036f, .330f), V(0, .038f, end - .010f), .0045f, 8), f.paint(V(1, .45f, .10f), MT_GLOW), f.ball(V(0, .040f, end - .006f), V(.0060f, .0060f, .0085f), 8, 5); // the small flame that lights it
        for (int s = -1; s <= (a == 2 ? -1 : 1); s += 2) { // what it burns, behind
            skin(), f.capsule(V(s * q, .0400f, -.270f), V(s * q, .0400f, -.125f), a == 2 ? .0480f : .0340f, a == 2 ? .0480f : .0340f, a == 1 ? 12 : 14);
            a == 1 ? tape() : steel(), rod(.0400f, -.240f, -.226f, a == 2 ? .0490f : .0350f, a == 2 ? .0490f : .0350f, 14, .0010f, s * q), rod(.0400f, -.166f, -.152f, a == 2 ? .0490f : .0350f, a == 2 ? .0490f : .0350f, 14, .0010f, s * q);
        }
        rubber(), f.path({ V(-.020f, .060f, -.100f), V(-.034f, .030f, -.040f), V(-.030f, .010f, .100f), V(-.014f, .014f, .165f) }, .0062f, 8);
        if (a == 2) lamp(), rod(.0400f, -.200f, -.197f, .0484f, .0484f, 14, 0);
        t.tip = V(0, .066f, end), t.bore = .0230f, t.butt = V(0, .040f, -.305f), t.mag = V(0, .006f, -.196f), t.deep = .060f, t.wide = .0160f, railed(-.070f, .140f);
        break;
    }
    case KD_RIVET: {
        const float end = P(.420f, .440f, .460f);
        body(-.078f, .150f, .103f), stock(-.222f), mag(.103f, .100f, .066f, .0165f, .10f), hand(.155f, .330f, .0640f);
        other(), a == 0 ? bx(.140f, .350f, .0560f, .0905f, .0250f, .0050f) : rod(.072f, .140f, .350f, .0240f, .0240f, 14, .0050f); // its piston
        steel();
        for (int i = 0; i < 5; i++) a == 0 ? bx(.356f + i * .012f, .362f + i * .012f, .0470f, .0890f, .0210f, 0) : rod(.068f, .356f + i * .012f, .362f + i * .012f, .0190f, .0190f, 10, 0); // a spring
        dark(), rod(.068f, .345f, end - .020f, .0120f, .0120f, 10, .0010f), f.paint(V(.60f, .40f, .04f), MT_HAZARD), a == 0 ? bx(end - .032f, end, .0460f, .0900f, .0220f, .0040f) : rod(.068f, end - .032f, end, .0200f, .0230f, 12, .0030f), hole(), disc(.068f, end, .0110f, 10);
        skin(), f.capsule(V(-.034f, .0480f, .020f), V(-.034f, .0480f, .120f), .0145f, .0145f, 10), steel(), f.pipe(V(-.034f, .0480f, .132f), V(-.018f, .0560f, .160f), .0040f, 6);
        t.tip = V(0, .068f, end), t.bore = .0200f, railed(-.070f, .130f);
        break;
    }
    case KD_CROSSBOW: {
        const float z = P(.420f, .400f, .430f), w = P(.200f, .230f, .170f), y = .066f;
        body(-.078f, .150f, 0), stock(-.236f), hand(.155f, .400f, .0560f);
        other(), bx(.148f, z + .020f, .0560f, .0620f, .0130f, .0015f), bx(z - .030f, z + .026f, .0460f, .0740f, .0280f, .0050f);
        for (int s = -1; s <= 1; s += 2) {
            const vec3 r = V(s * .024f, y - .004f, z), m = V(s * w * .58f, y - .004f, z + P(.006f, .030f, .010f)), e = V(s * w, y - .004f, z - P(.070f, .085f, .060f));
            if (a == 0) steel(), f.beam(r, m, .0080f, .0240f, .0015f), f.beam(m, e, .0070f, .0200f, .0015f), skin(), f.beam(r, mix(r, m, .6f), .0150f, .0300f, .0020f);
            else if (a == 1) skin(), f.beam(r, m, .0110f, .0180f, .0025f), f.beam(m, e, .0090f, .0140f, .0020f), tape(), f.beam(mix(r, m, .35f), mix(r, m, .55f), .0130f, .0200f, .0010f), f.beam(mix(m, e, .1f), mix(m, e, .3f), .0110f, .0170f, .0010f);
            else skin(), f.beam(r, m, .0130f, .0180f, .0040f), other(), f.beam(m, e, .0100f, .0150f, .0030f), steel(), f.cyl(e - V(0, .006f, 0), e + V(0, .006f, 0), .0200f, .0200f, 14, .0020f), lamp(), f.cyl(e + V(0, .0060f, 0), e + V(0, .0072f, 0), .0060f, .0060f, 8, 0);
            f.paint(V(.08f, .08f, .07f), MT_RUBBER), f.beam(e, V(s * .004f, y + .004f, .165f), .0022f, .0022f, 0);
        }
        steel(), rod(y + .004f, .165f, z + .060f, .0032f, .0032f, 6, 0), other(), f.cyl(V(0, y + .004f, z + .030f), V(0, y + .004f, z + .070f), .0070f, .0070f, 8, .0015f), lamp(), rod(y + .004f, z + .044f, z + .048f, .0073f, .0073f, 8, 0), steel(), rod(y + .004f, z + .070f, z + .094f, .0060f, .0003f, 8, 0); // the bolt and its charge
        t.tip = V(0, y + .004f, z + .094f), t.bore = .0120f, t.mag = V(0, .018f, .100f), t.deep = .050f, t.wide = .0140f, railed(-.070f, .135f);
        break;
    }
    case KD_BATON: {
        const float end = P(.520f, .560f, .560f);
        grip(true), t.handy = true, t.side = .0180f, t.sight = .11f, t.mag = V(0, -.088f, -.012f), t.deep = .040f, t.wide = .0140f, t.butt = V(0, .014f, .110f);
        if (a == 0) skin(), bx(-.050f, .130f, .0250f, .0750f, .0185f, .0045f), rivets(-.036f, .116f, .0330f, .0185f, 4), rivets(-.036f, .116f, .0670f, .0185f, 4), other(), bx(.020f, .070f, .0720f, .0850f, .0120f, .0030f);
        else if (a == 1) skin(), rod(.0500f, -.050f, .130f, .0200f, .0200f, 12, .0050f), tape(), rod(.0500f, .010f, .050f, .0212f, .0212f, 12, .0020f), steel(), f.pipe(V(.016f, .070f, -.030f), V(.016f, .070f, .110f), .0060f, 8);
        else skin(), pr({ { -.056f, .0420f }, { -.040f, .0240f }, { .120f, .0260f }, { .140f, .0420f }, { .140f, .0580f }, { .116f, .0740f }, { -.040f, .0740f }, { -.056f, .0600f } }, .0180f, .0075f), lamp(), bx(-.020f, .060f, .0480f, .0506f, .0184f, 0);
        rubber(), rod(.0500f, .120f, end - .060f, .0130f, .0120f, 12, .0020f);
        for (int i = 0; i < 5; i++) a == 0 ? steel() : a == 1 ? cloth() : other(), rod(.0500f, .170f + i * .055f, .186f + i * .055f, .0158f, .0158f, a == 0 ? 6 : 12, .0020f);
        other(), a == 0 ? bx(end - .070f, end - .035f, .0300f, .0700f, .0200f, .0040f) : rod(.0500f, end - .070f, end - .035f, .0180f, .0200f, 12, .0040f);
        for (int s = -1; s <= 1; s += 2) steel(), rod(.0500f, end - .038f, end, .0038f, .0024f, 8, .0005f, s * .0115f);
        f.paint(V(.35f, .65f, 1), MT_GLOW), rod(.0500f, end - .032f, end - .029f, .0160f, .0160f, 12, 0), f.beam(V(-.0115f, .0500f, end - .006f), V(.0115f, .0500f, end - .006f), .0016f, .0016f, 0);
        t.tip = V(0, .0500f, end), t.bore = .0150f;
        break;
    }
    case KD_GUIDED:
        shoulder(.0500f, -.360f, P(.400f, .420f, .440f));
        a == 2 ? skin() : other(), f.box(V(-.060f, .183f, .070f), V(.054f, .050f, .060f), .0050f); // the eye that follows
        f.paint(V(.06f, .015f, .02f), MT_GLASS), disc(.183f, .1002f, .0190f, 14, -.060f), lamp(), disc(.183f, .1012f, .0050f, 8, -.060f);
        dark(), f.box(V(-.060f, .130f, .050f), V(.022f, .060f, .100f), .0040f), lamp(), f.box(V(-.0714f, .140f, .040f), V(.0010f, .012f, .030f), 0);
        break;
    case KD_BREACH: { // two short tubes side by side
        shoulder(.0420f, -.220f, P(.330f, .340f, .360f));
        const float end = t.tip.z;
        for (int s = -1; s <= 1; s += 2) {
            a == 0 ? dark() : a == 1 ? skin() : other(), rod(.105f, end - .100f, end + .060f, .0270f, .0270f, a == 0 ? 8 : 14, .0030f, s * .0300f);
            f.paint(V(.62f, .42f, .05f), MT_HAZARD), rod(.105f, end + .046f, end + .074f, .0285f, .0285f, a == 0 ? 8 : 14, .0030f, s * .0300f), steel(), rod(.105f, end + .070f, end + .110f, .0200f, .0090f, 10, .0020f, s * .0300f); // blunt noses
        }
        t.tip.z = end + .110f;
        break;
    }
    case KD_ROCKET: {
        shoulder(.0460f, -.360f, P(.360f, .380f, .380f));
        const float end = t.tip.z, y = .105f;
        f.paint(a == 0 ? V(.16f, .15f, .14f) : a == 1 ? V(.30f, .24f, .10f) : V(.060f, .125f, .260f), MT_ARMOR);
        f.turned(V(0, y, end - .010f), V(0, y, end + .200f), a == 0 ? std::vector<P2>{ { .0300f, 0 }, { .0560f, .030f }, { .0560f, .120f }, { .0200f, .175f }, { .0200f, .200f }, { 0, .200f } } : a == 1 ? std::vector<P2>{ { .0380f, 0 }, { .0400f, .100f }, { .0250f, .160f }, { .0080f, .195f }, { 0, .200f } } : std::vector<P2>{ { .0380f, 0 }, { .0420f, .070f }, { .0360f, .130f }, { .0200f, .180f }, { 0, .204f } }, 16);
        f.paint(a == 2 ? V(.30f, .62f, 1) : V(.60f, .36f, .04f), a == 2 ? MT_GLOW : MT_ARMOR), rod(y, end + .060f, end + (a == 2 ? .063f : .074f), P(.0565f, .0405f, .0425f), P(.0565f, .0405f, .0420f), 16, 0);
        t.tip.z = end + .190f;
        break;
    }
    }
    if (!t.handy && !t.tube) grip();
    finish();
}

// what the upgrades put on a gun, each army's way. Each is drawn longer with every level
static void gunPart(Smith& s, int p) {
    Forge& f = s.f;
    const int a = s.a;
    if (p == UP_BARREL) { // a sleeve behind the muzzle: its front at the origin, made for a barrel 17 mm thick
        a == 0 ? s.steel() : a == 1 ? s.skin() : s.other();
        if (a == 0) s.bx(-.050f, 0, -.0205f, .0205f, .0205f, .0030f), s.rivets(-.040f, -.010f, 0, .0205f, 2);
        else if (a == 1) { for (int i = 0; i < 3; i++) s.rod(0, -.050f + i * .019f, -.038f + i * .019f, .0215f, .0215f, 12, .0020f); s.tape(), s.rod(0, -.048f, -.002f, .0188f, .0188f, 10, 0); }
        else s.rod(0, -.050f, 0, .0205f, .0195f, 14, .0040f), s.lamp(), s.rod(0, -.012f, -.0095f, .0206f, .0206f, 14, 0);
    } else if (p == UP_BOLT) { // on the right, from the origin outward
        s.steel(), f.box(V(-.0030f, 0, 0), V(.0070f, .0150f, .0420f), .0015f), f.cyl(V(-.004f, 0, -.010f), V(-.020f, 0, -.010f), .0050f, .0060f, 8, .0010f);
        a == 1 ? s.tape() : s.skin(), a == 0 ? f.box(V(-.0225f, 0, -.010f), V(.0070f, .0150f, .0150f), .0020f) : f.ball(V(-.0220f, 0, -.010f), V(.0075f, .0075f, .0075f), 8, 5);
    } else if (p == UP_MAG) { // a longer foot, from the origin down. 1 wide and 1 deep, the gun says how much
        a == 2 ? s.skin() : s.other(), f.box(V(0, -.0105f, 0), V(2.12f, .0230f, 1.02f), .0016f), a == 0 ? s.steel() : a == 1 ? s.tape() : s.lamp(), f.box(V(0, -.0130f, 0), V(2.20f, a == 2 ? .0016f : .0055f, 1.05f), .0006f);
    } else if (p == UP_STOCK) { // behind the stock, from the origin back
        a == 0 ? s.steel() : a == 1 ? s.cloth() : s.other(), s.bx(-.016f, .004f, -.0480f, .0500f, .0160f, .0035f), s.rubber(), s.bx(-.026f, -.014f, -.0530f, .0540f, .0172f, .0045f);
    } else { // one cartridge, standing on the left side
        f.paint(V(.66f, .45f, .16f), MT_GUN), f.cyl(V(0, 0, 0), V(0, .0240f, 0), .0058f, .0054f, 8, .0008f), a == 0 ? f.paint(V(.50f, .10f, .05f), MT_ARMOR) : a == 1 ? f.paint(V(.20f, .32f, .10f), MT_ARMOR) : f.paint(V(.25f, .55f, .95f), MT_ARMOR);
        f.cyl(V(0, .0240f, 0), V(0, .0370f, 0), .0046f, .0012f, 8, .0005f), s.dark(), f.box(V(-.0030f, .0090f, 0), V(.0050f, .0090f, .0150f), .0008f);
    }
    s.finish();
}
static void thrown(Forge& f, int k) { // what flies through the air or lies on the ground, its middle at the origin
    if (k == TH_FRAG) f.paint(V(.10f, .12f, .07f), MT_GUN), f.ball(V(0, 0, 0), V(.030f, .036f, .030f), 12, 8), f.paint(STEELC, MT_STEEL), f.cyl(V(0, .030f, 0), V(0, .050f, 0), .011f, .009f, 8, .002f), f.box(V(.014f, .034f, 0), V(.006f, .036f, .010f), .001f);
    if (k == TH_SMOKE || k == TH_FLASH) {
        k == TH_SMOKE ? f.paint(V(.34f, .36f, .34f), MT_ARMOR) : f.paint(V(.05f, .05f, .06f), MT_GUN), f.cyl(V(0, -.055f, 0), V(0, .045f, 0), .028f, .028f, 14, .004f);
        k == TH_SMOKE ? f.paint(V(.50f, .28f, .04f), MT_ARMOR) : f.paint(V(.75f, .75f, .72f), MT_ARMOR), f.cyl(V(0, -.005f, 0), V(0, .015f, 0), .0288f, .0288f, 14, .001f);
        f.paint(STEELC, MT_STEEL), f.cyl(V(0, .045f, 0), V(0, .064f, 0), .012f, .009f, 8, .002f), f.box(V(.018f, .034f, 0), V(.006f, .060f, .011f), .001f);
    }
    if (k == TH_TANK) f.paint(V(.13f, .13f, .12f), MT_ARMOR), f.cyl(V(0, .020f, 0), V(0, .120f, 0), .045f, .045f, 16, .008f), f.paint(V(.60f, .36f, .04f), MT_HAZARD), f.cyl(V(0, .060f, 0), V(0, .080f, 0), .0460f, .0460f, 16, .001f), f.paint(V(.05f, .05f, .05f), MT_RUBBER), f.cyl(V(0, -.120f, 0), V(0, .022f, 0), .015f, .017f, 10, .003f);
    if (k == TH_MINE) {
        f.paint(V(.12f, .12f, .10f), MT_ARMOR), f.cyl(V(0, -.030f, 0), V(0, .020f, 0), .130f, .118f, 20, .010f), f.paint(V(.05f, .05f, .05f), MT_RUBBER), f.cyl(V(0, .018f, 0), V(0, .032f, 0), .060f, .055f, 16, .004f);
        f.paint(STEELC, MT_STEEL);
        for (int i = 0; i < 6; i++) { const float q = i * PI / 3; f.box(V(cosf(q) * .095f, .020f, sinf(q) * .095f), V(.016f, .008f, .016f), .002f); }
        f.paint(V(1, .15f, .05f), MT_GLOW), f.ball(V(0, .032f, 0), V(.010f, .006f, .010f), 8, 4);
    }
}
#include "addons.h"
static void smithy(Builder& b) { // all of it
    int most = 0, worst = 0, top = 0;
    for (int k = 0; k < KINDS; k++) {
        int n[3];
        for (int a = 0; a < 3; a++) {
            Smith s(a);
            s.build(k);
            b.add(M_KIT0 + k * 3 + a, s.f), FIT[M_KIT0 + k * 3 + a] = s.t;
            n[a] = (int)s.f.v.size() / 3;
            for (int i = 0; i < SPECIALS; i++) { // what its special skins add
                Smith o(a);
                o.t = s.t;
                Extra e(o);
                e.build(k, i), b.add(M_SPEC0 + (k * 3 + a) * SPECIALS + i, o.f), top = tmax(top, (int)o.f.v.size() / 3);
            }
            if (n[a] > most) most = n[a], worst = k * 3 + a;
            if (n[a] > 3000) LOG("TOO MANY triangles: %s has %d", KIND[k].gun[a], n[a]);
        }
        LOG("  %-20s %5d %5d %5d triangles", KIND[k].name, n[0], n[1], n[2]);
    }
    LOG("81 guns, at most %d triangles (%s)", most, KIND[worst / 3].gun[worst % 3]);
    LOG("%d add-ons for special skins, at most %d triangles", KITS * SPECIALS, top);
    for (int a = 0; a < 3; a++)
        for (int p = 0; p < GUNUPS; p++) {
            Smith s(a);
            gunPart(s, p), b.add(M_PART0 + a * GUNUPS + p, s.f);
        }
    for (int k = 0; k < THROWS; k++) { Forge f; thrown(f, k), b.add(M_THROW0 + k, f); }
    Forge f; // a dart, a nail, a bolt in flight; then the bands on the magazine that say which ammo is in it
    f.paint(STEELC, MT_STEEL), f.cyl(V(0, 0, -.16f), V(0, 0, .05f), .0045f, .0045f, 8, 0), f.cyl(V(0, 0, .05f), V(0, 0, .09f), .0080f, .0005f, 8, 0), f.paint(V(.55f, .10f, .05f), MT_CLOTH);
    for (int i = 0; i < 3; i++) { const float q = i * 2 * PI / 3; f.beam(V(cosf(q) * .010f, sinf(q) * .010f, -.155f), V(cosf(q) * .010f, sinf(q) * .010f, -.110f), .020f, .0016f, 0); }
    b.add(M_DART, f), f = Forge();
    f.paint(V(.02f, .02f, .02f), MT_GUN), f.box(V(0, .008f, 0), V(2.10f, .0120f, 1.03f), .0010f), f.paint(V(.85f, .55f, .05f), MT_HAZARD), f.box(V(0, .017f, 0), V(2.14f, .0050f, 1.05f), .0008f), b.add(M_AP, f);
    static const struct { vec3 c; int n; float h; } BAND[4] = { { { .62f, .26f, .12f }, 2, .0050f }, { { .05f, .42f, .75f }, 1, .0100f }, { { .70f, .06f, .03f }, 2, .0070f }, { { .80f, .74f, .55f }, 3, .0036f } }; // hollow point, shock, incendiary, explosive
    for (int i = 0; i < 4; i++) {
        f = Forge(), f.paint(V(.02f, .02f, .02f), MT_GUN), f.box(V(0, .011f, 0), V(2.10f, .0220f, 1.03f), .0010f), f.paint(BAND[i].c, MT_STEEL);
        for (int k = 0; k < BAND[i].n; k++) f.box(V(0, .011f + (k - (BAND[i].n - 1) * .5f) * .0078f * (BAND[i].n == 2 ? 1.3f : 1), 0), V(2.14f, BAND[i].h, 1.05f), .0008f);
        b.add(M_AP + 1 + i, f);
    }
}
}
