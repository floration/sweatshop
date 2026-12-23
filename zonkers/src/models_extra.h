// models_extra.h - the four guns you fire yourself with the parts of them that move, things to shoot at, and what stands in back yards.
#pragma once
#include "models.h"

inline void ModelBuilder::arms() { // all of them point to -z. scene.h puts the moving parts where they belong
    const vec3 chrome = V(.74f, .77f, .82f), steel = V(.30f, .32f, .37f), blued = V(.20f, .22f, .28f), black = V(.12f, .12f, .14f), walnut = V(.46f, .24f, .12f),
               brass = V(.93f, .70f, .28f), red = V(.86f, .17f, .14f), ink = V(.04f, .04f, .05f), poly = V(.17f, .18f, .20f);

    begin(W_SLING); // a forked branch. the bands are drawn by the scene, from the tips at (+-.058, .118, 0) to the pouch
    shine = 0;
    use(V(.56f, .36f, .19f), 1);
    sweep({ V(.004f, -.190f, .012f), V(-.002f, -.13f, .006f), V(.002f, -.07f, .002f), V(0, -.015f, 0) }, .0185f, .0170f, 11);
    for (int s = -1; s <= 1; s += 2) sweep({ V(0, -.022f, 0), V(s * .022f, .010f, 0), V(s * .046f, .044f, 0), V(s * .056f, .085f, 0), V(s * .058f, .132f, 0) }, .0160f, .0115f, 10);
    use(V(.74f, .52f, .30f), 1);
    turn(V(.004f, -.190f, .012f), V(.1f, -1, .1f), { { .014f, .0165f }, { .0185f, .012f }, { .0190f, 0 } }, 11);
    for (int s = -1; s <= 1; s += 2) turn(V(s * .058f, .137f, 0), V(0, 1, 0), { { .003f, .0108f }, { .0060f, .008f }, { .0062f, 0 } }, 10);
    egg(V(.0165f, -.095f, .004f), V(.006f, .010f, .008f), 5, 8);
    use(red, 1);
    for (int k = 0; k < 6; k++) torus(V(.001f, -.150f + k * .0125f, .006f - k * .0008f), V(.04f, 1, .02f), .0178f, .0052f, 14, 6);
    use(V(.80f, .66f, .42f), 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 3; k++) torus(V(s * .058f, .112f + k * .006f, 0), V(0, 1, 0), .0120f, .0032f, 12, 5);
    end(W_SLING);
    begin(W_BAND); // one meter long from the origin toward -z, one meter wide: always scaled
    shine = 0;
    use(V(1, 1, 1));
    box(-.5f, -.5f, -1, .5f, .5f, 0);
    end(W_BAND);
    begin(W_PEBBLE);
    shine = 0;
    use(V(.62f, .60f, .57f), 1);
    egg(V(0, 0, 0), V(.0125f, .0105f, .0135f), 7, 10);
    end(W_PEBBLE);

    begin(W_REVOLVER); // the cylinder turns at (0, .036, -.010); muzzle (0, .046, -.205)
    shine = 80;
    use(steel, 1);
    turn(V(0, .046f, -.050f), V(0, 0, -1), { { 0, .0135f }, { .146f, .0125f }, { .152f, .0118f }, { .154f, .0100f }, { .154f, .0062f }, { .120f, 0 } }, 16);
    rbox(V(0, .0265f, -.112f), V(.0085f, .0085f, .060f), .005f);
    rbox(V(0, .0620f, -.012f), V(.0095f, .0042f, .044f), .003f);
    rbox(V(0, .0330f, -.047f), V(.0125f, .0300f, .0095f), .005f);
    rbox(V(0, .0340f, .030f), V(.0145f, .0310f, .0135f), .006f);
    rbox(V(0, .0050f, -.010f), V(.0110f, .0065f, .048f), .004f);
    rbox(V(0, .0100f, .040f), V(.0130f, .0200f, .0160f), .007f);
    box(-.0016f, .056f, -.197f, .0016f, .0660f, -.180f);
    for (int s = -1; s <= 1; s += 2) box(s * .0045f - .0022f, .064f, .022f, s * .0045f + .0022f, .0705f, .032f);
    use(chrome, 1);
    sweep({ V(0, .004f, -.040f), V(0, -.022f, -.040f), V(0, -.033f, -.026f), V(0, -.033f, -.006f), V(0, -.022f, .010f), V(0, -.002f, .018f) }, .0034f, .0034f, 7);
    sweep({ V(0, .000f, -.008f), V(0, -.013f, -.013f), V(0, -.024f, -.010f) }, .0034f, .0022f, 7);
    sweep({ V(0, .048f, .038f), V(0, .066f, .046f), V(0, .073f, .058f) }, .0056f, .0042f, 7);
    sweep({ V(0, .027f, -.056f), V(0, .027f, -.118f) }, .0036f, .0036f, 6);
    shine = 40;
    use(walnut, 1); // fat at the bottom, the way they were
    sweep({ V(0, .010f, .040f), V(0, -.016f, .050f), V(0, -.046f, .062f), V(0, -.078f, .080f) }, .0165f, .0205f, 12, 1.05f);
    use(brass, 1);
    for (int s = -1; s <= 1; s += 2) turn(V(s * .0150f, -.012f, .049f), V((float)s, 0, 0), { { 0, .0062f }, { .0030f, .0052f }, { .0034f, 0 } }, 10);
    use(V(1, .42f, .10f), 1);
    box(-.0018f, .0625f, -.1975f, .0018f, .0665f, -.1935f);
    end(W_REVOLVER);
    begin(W_CYL); // turns round z
    shine = 80;
    use(steel * 1.25f, 1);
    turn(V(0, 0, .0235f), V(0, 0, -1), { { 0, 0 }, { 0, .0205f }, { .0020f, .0222f }, { .0450f, .0222f }, { .0470f, .0195f }, { .0470f, 0 } }, 24);
    use(ink, 1);
    for (int k = 0; k < 6; k++) {
        float a = k * PI / 3, b = a + PI / 6;
        turn(V(cosf(a) * .0132f, sinf(a) * .0132f, -.0236f), V(0, 0, -1), { { 0, .0052f }, { .0003f, 0 } }, 9);
        egg(V(cosf(b) * .0240f, sinf(b) * .0240f, -.0100f), V(.0046f, .0046f, .0150f), 6, 8);
    }
    use(brass, 1);
    for (int k = 0; k < 6; k++) {
        float a = k * PI / 3;
        turn(V(cosf(a) * .0132f, sinf(a) * .0132f, .0232f), V(0, 0, 1), { { 0, .0060f }, { .0016f, .0058f }, { .0018f, 0 } }, 10);
    }
    end(W_CYL);

    begin(W_RIFLE); // bolt at (0, .026, .060), scope axis y .078, muzzle (0, .028, -.62)
    shine = 40;
    use(walnut * 1.08f, 1);
    slab({ { .425f, .024f }, { .430f, -.108f }, { .280f, -.072f }, { .165f, -.040f }, { .150f, .004f }, { .260f, .018f } }, -.0185f, .0185f, .009f);
    sweep({ V(0, -.018f, .185f), V(0, -.024f, .140f), V(0, -.016f, .100f), V(0, -.006f, .060f) }, .0215f, .0200f, 12, 1.1f);
    rbox(V(0, .001f, -.030f), V(.0205f, .0180f, .110f), .010f);
    sweep({ V(0, .004f, -.120f), V(0, .005f, -.220f), V(0, .008f, -.310f), V(0, .011f, -.345f) }, .0205f, .0135f, 12);
    use(walnut * .62f, 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 5; k++) rbox(V(s * .0190f, -.004f, -.170f - k * .018f), V(.0020f, .0080f, .0050f), .0018f);
    use(black, 1);
    rbox(V(0, -.0420f, .432f), V(.0190f, .0670f, .0080f), .006f);
    shine = 80;
    use(blued, 1);
    rbox(V(0, .0240f, .010f), V(.0165f, .0150f, .100f), .007f);
    turn(V(0, .028f, -.080f), V(0, 0, -1), { { 0, .0150f }, { .060f, .0120f }, { .500f, .0085f }, { .505f, .0100f }, { .536f, .0100f }, { .540f, .0085f }, { .540f, .0048f }, { .500f, 0 } }, 16);
    turn(V(0, .078f, .115f), V(0, 0, -1), { { .004f, 0 }, { 0, .0150f }, { 0, .0185f }, { .040f, .0185f }, { .058f, .0128f }, { .205f, .0128f }, { .235f, .0230f }, { .285f, .0230f }, { .285f, .0200f }, { .278f, 0 } }, 18);
    turn(V(0, .078f, .030f), V(0, 1, 0), { { .010f, .0095f }, { .024f, .0095f }, { .026f, .0080f }, { .026f, 0 } }, 12);
    turn(V(0, .078f, .030f), V(1, 0, 0), { { .010f, .0095f }, { .023f, .0095f }, { .025f, .0080f }, { .025f, 0 } }, 12);
    for (int k = 0; k < 2; k++) rbox(V(0, .0560f, .062f - k * .080f), V(.0100f, .0240f, .0085f), .004f);
    sweep({ V(0, -.014f, .010f), V(0, -.040f, .016f), V(0, -.046f, .036f), V(0, -.038f, .058f), V(0, -.018f, .066f) }, .0032f, .0032f, 7);
    use(chrome, 1);
    sweep({ V(0, -.014f, .034f), V(0, -.028f, .030f), V(0, -.036f, .034f) }, .0032f, .0022f, 7);
    box(-.0015f, .038f, -.600f, .0015f, .050f, -.588f);
    use(brass, 1);
    turn(V(0, .078f, .115f), V(0, 0, -1), { { .040f, .0190f }, { .0405f, .0195f }, { .044f, .0195f }, { .0445f, .0180f } }, 18);
    shine = 40;
    on(V(.30f, .48f, .70f), 1);
    turn(V(0, .078f, .1135f), V(0, 0, 1), { { 0, .0148f }, { .0008f, 0 } }, 14);
    off();
    end(W_RIFLE);
    begin(W_BOLT); // slides along z, turns round it
    shine = 80;
    use(chrome, 1);
    turn(V(0, 0, .048f), V(0, 0, -1), { { 0, 0 }, { 0, .0085f }, { .004f, .0100f }, { .090f, .0100f }, { .090f, 0 } }, 12);
    sweep({ V(.006f, -.001f, .030f), V(.024f, -.004f, .032f), V(.040f, -.018f, .038f), V(.046f, -.030f, .042f) }, .0050f, .0042f, 8);
    egg(V(.0475f, -.036f, .044f), V(.0098f, .0100f, .0098f), 8, 12);
    end(W_BOLT);

    begin(W_MP9); // magazine slides into the grip along (0, -1, .10); muzzle (0, .030, -.20)
    shine = 40;
    use(poly, 1);
    rbox(V(0, .0290f, -.012f), V(.0205f, .0270f, .1300f), .009f);
    rbox(V(0, .0100f, -.095f), V(.0180f, .0160f, .0500f), .007f);
    slab({ { .040f, .006f }, { .092f, .006f }, { .108f, -.108f }, { .062f, -.112f } }, -.0170f, .0170f, .006f);
    use(poly * 1.6f, 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 6; k++) rbox(V(s * .0168f, -.022f - k * .013f, .070f + k * .0018f), V(.0014f, .0042f, .0190f), .0012f);
    for (int k = 0; k < 10; k++) box(-.0095f, .0555f, -.110f + k * .021f, .0095f, .0605f, -.100f + k * .021f);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++) rbox(V(s * .0182f, .0100f, -.128f + k * .018f), V(.0012f, .0100f, .0050f), .001f);
    use(poly, 1);
    sweep({ V(0, -.004f, -.030f), V(0, -.032f, -.026f), V(0, -.040f, -.004f), V(0, -.038f, .034f), V(0, -.034f, .052f) }, .0055f, .0055f, 7, 1);
    slab({ { -.075f, .000f }, { -.040f, .000f }, { -.044f, -.052f }, { -.068f, -.056f } }, -.0110f, .0110f, .005f);
    use(poly * 1.35f, 1); // the stock, folded along the right side
    rbox(V(.0265f, .0360f, .030f), V(.0050f, .0075f, .1000f), .003f);
    rbox(V(.0275f, .0200f, -.066f), V(.0055f, .0240f, .0070f), .003f);
    rbox(V(.0215f, .0360f, .124f), V(.0100f, .0120f, .0090f), .004f);
    shine = 80;
    use(steel, 1);
    turn(V(0, .030f, -.138f), V(0, 0, -1), { { 0, .0135f }, { .020f, .0135f }, { .022f, .0110f }, { .058f, .0110f }, { .062f, .0095f }, { .062f, .0055f }, { .040f, 0 } }, 14);
    rbox(V(.0200f, .0420f, .000f), V(.0018f, .0070f, .0220f), .0015f);
    use(chrome, 1);
    sweep({ V(0, -.004f, .012f), V(0, -.018f, .006f), V(0, -.028f, .008f) }, .0034f, .0024f, 7);
    rbox(V(0, .0500f, .118f), V(.0140f, .0045f, .0060f), .003f);
    shine = 40;
    use(black, 1); // a little sight
    rbox(V(0, .0670f, .030f), V(.0120f, .0065f, .0200f), .004f);
    torus(V(0, .0880f, .024f), V(0, 0, 1), .0155f, .0026f, 18, 6);
    on(V(1, .20f, .12f), 1);
    egg(V(0, .0880f, .0240f), V(.0014f, .0014f, .0014f), 4, 6);
    off();
    use(V(.97f, .74f, .16f), 1);
    rbox(V(-.0206f, .0320f, .030f), V(.0006f, .0060f, .0240f), .0005f);
    use(red, 1);
    egg(V(-.0195f, .0060f, .060f), V(.0030f, .0030f, .0030f), 5, 7);
    end(W_MP9);
    begin(W_MAG); // hangs from the origin
    shine = 40;
    use(black, 1);
    rbox(V(0, -.0950f, .012f), V(.0100f, .0700f, .0165f), .004f);
    rbox(V(0, -.1650f, .017f), V(.0125f, .0060f, .0200f), .004f);
    shine = 80;
    use(brass, 1);
    turn(V(0, -.0230f, .018f), V(0, 0, -1), { { 0, 0 }, { 0, .0050f }, { .020f, .0050f }, { .030f, 0 } }, 8);
    end(W_MAG);
    begin(W_SHELL); // spent brass, lying along z
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, .012f), V(0, 0, -1), { { 0, 0 }, { 0, .0052f }, { .0016f, .0052f }, { .0030f, .0042f }, { .0240f, .0040f }, { .0240f, .0026f }, { .0120f, 0 } }, 9);
    end(W_SHELL);
}

inline void ModelBuilder::yard() {
    const vec3 chrome = V(.74f, .77f, .82f), black = V(.10f, .10f, .12f), white = V(.94f, .94f, .92f), red = V(.86f, .17f, .14f), yellow = V(.98f, .76f, .14f),
               wood = V(.60f, .42f, .26f), ink = V(.05f, .05f, .06f), steel = V(.42f, .44f, .48f);

    begin(I_CASE); // comes down on a balloon. 1 m wide, the long side to -z
    shine = 40;
    use(V(.16f, .17f, .20f), 1);
    rbox(V(0, .17f, 0), V(.52f, .15f, .20f), .035f);
    use(V(.24f, .26f, .30f), 1);
    for (int k = 0; k < 5; k++)
        for (int s = -1; s <= 1; s += 2) rbox(V(-.36f + k * .18f, .17f, s * .200f), V(.045f, .125f, .012f), .010f);
    shine = 80;
    use(chrome, 1);
    for (int k = 0; k < 8; k++) rbox(V(k & 1 ? .49f : -.49f, k & 2 ? .295f : .045f, k & 4 ? .17f : -.17f), V(.045f, .040f, .045f), .015f);
    for (int s = -1; s <= 1; s += 2) rbox(V(s * .24f, .185f, -.215f), V(.035f, .045f, .012f), .006f);
    shine = 0;
    use(black, 1);
    sweep({ V(-.10f, .17f, -.21f), V(-.09f, .17f, -.27f), V(.09f, .17f, -.27f), V(.10f, .17f, -.21f) }, .016f, .016f, 8);
    on(V(1, .62f, .16f), 1);
    box(-.50f, .180f, -.214f, -.30f, .190f, .214f);
    box(.30f, .180f, -.214f, .50f, .190f, .214f);
    turn(V(0, .318f, 0), V(0, 1, 0), { { 0, .085f }, { .006f, .080f }, { .006f, .055f } }, 20);
    box(-.012f, .318f, -.115f, .012f, .324f, .115f);
    box(-.115f, .318f, -.012f, .115f, .324f, .012f);
    off();
    end(I_CASE);

    begin(I_CAN); // tinted
    shine = 40;
    use(V(1, 1, 1));
    turn(V(0, .010f, 0), V(0, 1, 0), { { 0, .040f }, { .008f, .045f }, { .125f, .045f } }, 14);
    use(white, 1);
    turn(V(0, .010f, 0), V(0, 1, 0), { { .045f, .0453f }, { .085f, .0453f } }, 14);
    shine = 80;
    use(chrome, 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, 0 }, { 0, .036f }, { .010f, .040f } }, 14);
    turn(V(0, .135f, 0), V(0, 1, 0), { { 0, .045f }, { .008f, .038f }, { .008f, .034f }, { .004f, 0 } }, 14);
    end(I_CAN);
    begin(I_BOTTLE);
    shine = 40;
    use(V(.20f, .52f, .30f), 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, 0 }, { 0, .036f }, { .006f, .040f }, { .140f, .040f }, { .180f, .018f }, { .235f, .015f }, { .237f, .018f }, { .250f, .018f }, { .250f, 0 } }, 14);
    use(V(.94f, .88f, .70f), 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { .045f, .0405f }, { .110f, .0405f } }, 14);
    end(I_BOTTLE);
    begin(I_DUCK); // .3 m, looks to -z
    shine = 40;
    use(V(1, .80f, .12f), 1);
    egg(V(0, .085f, .010f), V(.105f, .085f, .140f), 10, 16);
    sweep({ V(0, .110f, .100f), V(0, .150f, .150f), V(0, .185f, .175f) }, .050f, .012f, 9, .6f);
    egg(V(0, .215f, -.060f), V(.075f, .072f, .075f), 10, 14);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .095f, .115f, -.030f), V(s * .115f, .110f, .040f), V(s * .100f, .125f, .110f) }, .034f, .014f, 8, .45f, V((float)s, 0, 0));
    use(V(1, .46f, .10f), 1);
    sweep({ V(0, .205f, -.120f), V(0, .200f, -.165f) }, .034f, .026f, 9, .45f);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .040f, .240f, -.115f), .017f, V(s * .4f, 0, -1), 0, 0, yellow);
    end(I_DUCK);
    begin(I_STAND); // a plank across two barrels. its top is at .92
    shine = 0;
    for (int s = -1; s <= 1; s += 2) {
        use(wood * .85f, 1);
        turn(V(s * .52f, 0, 0), V(0, 1, 0), { { 0, 0 }, { 0, .215f }, { .25f, .260f }, { .45f, .270f }, { .62f, .260f }, { .87f, .215f }, { .87f, 0 } }, 16, true);
        shine = 80;
        use(steel, 1);
        for (int k = 0; k < 3; k++) turn(V(s * .52f, .10f + k * .31f, 0), V(0, 1, 0), { { 0, k == 1 ? .268f : .234f }, { .004f, k == 1 ? .275f : .243f }, { .046f, k == 1 ? .275f : .243f }, { .050f, k == 1 ? .268f : .234f } }, 16);
        shine = 0;
    }
    use(wood * 1.25f, 1);
    rbox(V(0, .895f, -.075f), V(.92f, .025f, .068f), .008f);
    rbox(V(0, .895f, .075f), V(.92f, .025f, .068f), .008f);
    use(white, 1); // a target on a card, hung from the front
    rbox(V(0, .66f, -.165f), V(.20f, .20f, .006f), .004f);
    for (int k = 0; k < 4; k++) {
        use(k & 1 ? white : red, 1);
        turn(V(0, .66f, -.1712f - k * .0008f), V(0, 0, -1), { { 0, .175f - k * .045f }, { .0006f, 0 } }, 20);
    }
    end(I_STAND);
    begin(I_TRAMP); // 1.4 m to the edge, the mat at .52
    shine = 80;
    use(steel * 1.3f, 1);
    torus(V(0, .52f, 0), V(0, 1, 0), 1.36f, .028f, 36, 7);
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2 + PI / 4, b = a + .32f, c = a - .32f;
        sweep({ V(cosf(c) * 1.36f, .50f, sinf(c) * 1.36f), V(cosf(c) * 1.40f, .06f, sinf(c) * 1.40f), V(cosf(a) * 1.44f, .025f, sinf(a) * 1.44f), V(cosf(b) * 1.40f, .06f, sinf(b) * 1.40f), V(cosf(b) * 1.36f, .50f, sinf(b) * 1.36f) }, .024f, .024f, 7);
    }
    shine = 0;
    use(ink * 1.6f, 1);
    turn(V(0, .515f, 0), V(0, 1, 0), { { 0, 1.10f }, { .008f, 1.10f }, { .008f, 0 } }, 32);
    use(V(.18f, .50f, .88f), 1);
    turn(V(0, .515f, 0), V(0, 1, 0), { { -.01f, 1.12f }, { .035f, 1.15f }, { .045f, 1.25f }, { .035f, 1.38f }, { .0f, 1.40f } }, 32);
    use(yellow, 1);
    for (int k = 0; k < 8; k++) {
        float a = k * PI / 4;
        egg(V(cosf(a) * 1.26f, .560f, sinf(a) * 1.26f), V(.055f, .008f, .055f), 5, 9);
    }
    use(V(.95f, .30f, .24f), 1);
    turn(V(0, .5232f, 0), V(0, 1, 0), { { 0, .42f }, { .001f, .30f } }, 24);
    end(I_TRAMP);

    begin(M_GRILL); // white = the lid
    shine = 40;
    use(black, 1);
    turn(V(0, .62f, 0), V(0, 1, 0), { { 0, .04f }, { .02f, .16f }, { .10f, .27f }, { .20f, .315f }, { .22f, .325f }, { .22f, .29f }, { .17f, 0 } }, 18);
    for (int k = 0; k < 3; k++) {
        float a = k * 2.094f + .5f;
        cyl(V(cosf(a) * .14f, .68f, sinf(a) * .14f), V(cosf(a) * .33f, 0, sinf(a) * .33f), .015f, .015f, 6);
    }
    use(V(1, 1, 1)); // propped open behind
    at(V(0, .88f, .30f), 0, 1.15f);
    turn(V(0, 0, -.30f), V(0, 1, 0), { { 0, .325f }, { .06f, .31f }, { .15f, .23f }, { .20f, .10f }, { .21f, 0 } }, 18, true);
    use(wood, 1);
    sweep({ V(-.07f, .21f, -.30f), V(-.06f, .27f, -.30f), V(.06f, .27f, -.30f), V(.07f, .21f, -.30f) }, .014f, .014f, 7);
    at();
    use(steel, 1);
    for (int k = 0; k < 9; k++) cyl(V(-.24f + k * .06f, .845f, -.17f - .10f * (1 - fabsf(k - 4) / 4)), V(-.24f + k * .06f, .845f, .17f + .10f * (1 - fabsf(k - 4) / 4)), .006f, .006f, 4);
    on(V(1, .34f, .08f), 1);
    turn(V(0, .805f, 0), V(0, 1, 0), { { 0, .25f }, { .004f, 0 } }, 12);
    off();
    use(V(.46f, .20f, .10f), 1);
    for (int k = 0; k < 3; k++) turn(V(-.10f + k * .11f, .85f, (k & 1) * .10f - .05f), V(0, 1, 0), { { 0, .048f }, { .024f, .050f }, { .030f, .040f }, { .030f, 0 } }, 10);
    use(V(.80f, .30f, .18f), 1);
    for (int k = 0; k < 2; k++) sweep({ V(.02f + k * .05f, .864f, -.16f), V(.03f + k * .05f, .866f, -.10f) }, .016f, .016f, 7);
    use(white, 1); // the gas bottle that makes it worth shooting at
    turn(V(.42f, 0, .10f), V(0, 1, 0), { { 0, 0 }, { 0, .12f }, { .03f, .14f }, { .30f, .14f }, { .38f, .07f }, { .40f, .03f }, { .46f, .03f }, { .46f, 0 } }, 14);
    use(red, 1);
    turn(V(.42f, 0, .10f), V(0, 1, 0), { { .13f, .1412f }, { .20f, .1412f } }, 14);
    end(M_GRILL);
    begin(M_POOL);
    shine = 40;
    use(V(1, 1, 1));
    torus(V(0, .10f, 0), V(0, 1, 0), 1.15f, .10f, 28, 8);
    use(white, 1);
    torus(V(0, .26f, 0), V(0, 1, 0), 1.13f, .085f, 28, 8);
    use(V(.16f, .50f, .66f), 1);
    turn(V(0, .24f, 0), V(0, 1, 0), { { 0, 1.09f }, { .002f, 0 } }, 24);
    use(V(.55f, .82f, .90f), 1);
    for (int k = 0; k < 3; k++) torus(V(.3f - k * .35f, .243f, .2f * k - .25f), V(0, 1, 0), .18f + .07f * k, .006f, 16, 3);
    use(yellow, 1); // one that nobody shoots
    egg(V(.40f, .29f, .30f), V(.075f, .055f, .095f), 7, 10);
    egg(V(.40f, .37f, .25f), V(.048f, .046f, .048f), 7, 9);
    use(V(1, .46f, .10f), 1);
    egg(V(.40f, .362f, .195f), V(.018f, .010f, .022f), 5, 7);
    end(M_POOL);
    begin(M_HOOP); // faces -z
    use(steel, 1);
    cyl(V(0, -.2f, .35f), V(0, 2.95f, .35f), .055f, .050f, 8);
    sweep({ V(0, 2.85f, .35f), V(0, 3.05f, .20f), V(0, 3.10f, .03f) }, .04f, .035f, 7);
    use(white, 1);
    rbox(V(0, 3.20f, 0), V(.62f, .42f, .025f), .015f);
    use(red, 1);
    for (int s = -1; s <= 1; s += 2) box(s * .20f - .015f, 2.99f, -.032f, s * .20f + .015f, 3.28f, -.026f);
    for (int s = 0; s < 2; s++) box(-.215f, 2.97f + s * .30f, -.032f, .215f, 3.0f + s * .30f, -.026f);
    use(V(1, .42f, .10f), 1);
    torus(V(0, 2.90f, -.27f), V(0, 1, 0), .225f, .014f, 18, 5);
    box(-.03f, 2.88f, -.06f, .03f, 2.92f, .0f);
    use(white, 1);
    for (int k = 0; k < 10; k++) {
        float a = k * PI / 5, b = a + PI / 5;
        for (int s = 0; s < 2; s++) cyl(V(cosf(s ? b : a) * .22f, 2.90f, -.27f + sinf(s ? b : a) * .22f), V(cosf(s ? a : b) * .13f, 2.52f, -.27f + sinf(s ? a : b) * .13f), .006f, .006f, 3, false);
    }
    shine = 40;
    use(V(.90f, .44f, .14f), 1); // the ball rolled off
    egg(V(.75f, .12f, -.55f), V(.12f, .12f, .12f), 9, 14);
    use(ink, 1);
    torus(V(.75f, .12f, -.55f), V(.2f, 1, .1f), .1195f, .0025f, 18, 4);
    torus(V(.75f, .12f, -.55f), V(1, .1f, .2f), .1195f, .0025f, 18, 4);
    end(M_HOOP);
    begin(M_PICNIC);
    use(wood);
    for (int k = 0; k < 5; k++) box(-.90f, .72f, -.36f + k * .148f, .90f, .76f, -.36f + k * .148f + .130f);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 2; k++) box(-.90f, .42f, s * .68f - .13f + k * .135f, .90f, .46f, s * .68f - .005f + k * .135f);
    use(wood * .8f);
    for (int s = -1; s <= 1; s += 2) {
        for (int k = -1; k <= 1; k += 2) cyl(V(s * .62f, .73f, k * .20f), V(s * .62f, 0, k * .62f), .035f, .035f, 5);
        box(s * .62f - .03f, .36f, -.78f, s * .62f + .03f, .42f, .78f);
    }
    use(red, 1); // somebody left in the middle of dinner
    box(-.42f, .761f, -.34f, .30f, .766f, .34f);
    use(white, 1);
    for (int k = 0; k < 4; k++) box(-.36f + k * .18f, .762f, -.34f, -.27f + k * .18f, .768f, .34f);
    for (int k = 0; k < 2; k++) turn(V(-.22f + k * .36f, .768f, k ? .16f : -.18f), V(0, 1, 0), { { 0, 0 }, { 0, .08f }, { .012f, .115f }, { .008f, .08f }, { .006f, 0 } }, 14);
    use(V(.30f, .62f, .24f), 1);
    turn(V(.56f, .76f, -.08f), V(0, 1, 0), { { 0, 0 }, { 0, .040f }, { .13f, .040f }, { .17f, .016f }, { .22f, .014f }, { .22f, 0 } }, 10);
    use(V(.86f, .54f, .22f), 1);
    egg(V(-.22f, .80f, -.18f), V(.055f, .035f, .055f), 6, 10);
    end(M_PICNIC);
    begin(M_SWING); // a frame with two seats
    use(V(1, 1, 1));
    cyl(V(-1.35f, 2.15f, 0), V(1.35f, 2.15f, 0), .045f, .045f, 8);
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; k += 2) cyl(V(s * 1.30f, 2.17f, 0), V(s * 1.45f, -.1f, k * .85f), .040f, .040f, 7);
    for (int s = -1; s <= 1; s += 2) {
        float lean = s * .16f;
        use(steel, 1);
        for (int k = -1; k <= 1; k += 2) cyl(V(s * .58f + k * .20f, 2.12f, 0), V(s * .58f + k * .20f, .58f, lean), .009f, .009f, 4);
        use(s > 0 ? red : V(.20f, .46f, .80f), 1);
        rbox(V(s * .58f, .56f, lean), V(.23f, .018f, .10f), .012f);
    }
    end(M_SWING);
    begin(M_MANHOLE);
    use(steel * .75f, 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { -.02f, .43f }, { .010f, .42f }, { .010f, .36f }, { .004f, .355f }, { .008f, .35f }, { .008f, 0 } }, 20);
    use(steel * .5f, 1);
    for (int k = 0; k < 9; k++) rbox(V((k % 3 - 1) * .18f, .008f, (k / 3 - 1) * .18f), V(.060f, .006f, .018f), .004f);
    end(M_MANHOLE);
    begin(M_SPRINK);
    use(V(.20f, .56f, .30f), 1);
    for (int k = 0; k < 3; k++) sweep({ V(0, .05f, 0), V(cosf(k * 2.094f) * .16f, .02f, sinf(k * 2.094f) * .16f) }, .016f, .012f, 6);
    use(V(.88f, .68f, .28f), 1);
    turn(V(0, .02f, 0), V(0, 1, 0), { { 0, .035f }, { .10f, .028f }, { .12f, .034f }, { .15f, .02f }, { .15f, 0 } }, 9);
    use(V(.24f, .50f, .28f), 1);
    sweep({ V(0, .03f, .02f), V(.10f, .015f, .5f), V(-.15f, .015f, 1.0f), V(.10f, .015f, 1.6f), V(0, .015f, 2.3f) }, .014f, .014f, 6);
    end(M_SPRINK);
    begin(M_CONES); // roadworks: a barrier with two lights on it
    use(white, 1);
    for (int k = 0; k < 2; k++) rbox(V(0, .55f + k * .32f, 0), V(.85f, .11f, .020f), .01f);
    use(V(1, .38f, .07f), 1);
    for (int k = 0; k < 2; k++)
        for (int j = 0; j < 5; j++) {
            float x = -.72f + j * .34f, y = .55f + k * .32f;
            for (int s = -1; s <= 1; s += 2) quad(V(x - .06f, y - .108f, s * .022f), V(x + .07f, y - .108f, s * .022f), V(x + .17f, y + .108f, s * .022f), V(x + .04f, y + .108f, s * .022f), V(0, 0, (float)s));
        }
    use(steel, 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; k += 2) cyl(V(s * .70f, 1.0f, 0), V(s * .70f, 0, k * .34f), .022f, .022f, 5);
    for (int s = -1; s <= 1; s += 2) {
        use(black, 1);
        turn(V(s * .62f, .98f, 0), V(0, 1, 0), { { 0, .05f }, { .05f, .05f }, { .05f, 0 } }, 8);
        on(V(1, .60f, .12f), 1);
        turn(V(s * .62f, 1.10f, -.03f), V(0, 0, 1), { { 0, 0 }, { 0, .07f }, { .06f, .07f }, { .06f, 0 } }, 12);
        off();
    }
    end(M_CONES);
    begin(M_BLIMP); // 26 m, nose to -z
    shine = 40;
    use(V(.90f, .84f, .72f), 1);
    turn(V(0, 0, -13), V(0, 0, 1), { { 0, 0 }, { .12f, .55f }, { .6f, 1.22f }, { 1.6f, 1.95f }, { 3.4f, 2.70f }, { 6, 3.28f }, { 9, 3.55f }, { 13, 3.60f }, { 17, 3.45f }, { 20, 3.0f }, { 23, 2.1f }, { 25, 1.1f }, { 26, 0 } }, 24, true);
    use(red, 1);
    turn(V(0, 0, -4.2f), V(0, 0, 1), { { 0, 3.42f }, { .02f, 3.47f }, { 1.6f, 3.60f }, { 1.62f, 3.55f } }, 20);
    turn(V(0, 0, 3.0f), V(0, 0, 1), { { 0, 3.52f }, { .02f, 3.56f }, { 1.6f, 3.44f }, { 1.62f, 3.36f } }, 20);
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2 + PI / 4;
        vec3 o = V(cosf(a), sinf(a), 0), n = V(-sinf(a), cosf(a), 0);
        fin3(o * 1.6f + V(0, 0, 8.4f), o * 5.2f + V(0, 0, 13.0f), o * .9f + V(0, 0, 12.4f), n, .10f);
        fin3(o * 1.6f + V(0, 0, 8.4f), o * 4.6f + V(0, 0, 10.8f), o * 5.2f + V(0, 0, 13.0f), n, .10f);
    }
    use(V(.30f, .32f, .38f), 1);
    rbox(V(0, -4.0f, -1.0f), V(.80f, .75f, 2.6f), .35f);
    on(V(1, .84f, .46f), 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 5; k++) box(s * .80f - .02f, -4.1f, -3.0f + k * .85f, s * .80f + .02f, -3.6f, -2.5f + k * .85f);
    for (int s = -1; s <= 1; s += 2) // a big glowing Z on both sides
        for (int k = 0; k < 3; k++) {
            float y0 = k == 0 ? 1.15f : -1.15f;
            if (k < 2)
                box(s * 3.62f - .10f, y0 - .22f, -1.3f, s * 3.62f + .10f, y0 + .22f, 1.3f);
            else
                cyl(V(s * 3.62f, -1.1f, s * 1.1f), V(s * 3.62f, 1.1f, s * -1.1f), .20f, .20f, 5);
        }
    off();
    end(M_BLIMP);
}
