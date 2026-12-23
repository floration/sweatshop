// models_more.h - the second batch that went zonkers: socks, hoses, armchairs, tea, tools, boxes and irons, and four more bosses.
// Same rules as models_zonk.h: meters, facing -z, standing on y = 0 unless noted, and nothing has fingers.
#pragma once
#include "models.h"

inline void ModelBuilder::lodgers() {
    const vec3 chrome = V(.74f, .77f, .82f), black = V(.09f, .09f, .11f), cream = V(.94f, .89f, .76f), white = V(.95f, .95f, .93f), red = V(.86f, .15f, .14f),
               brass = V(.88f, .66f, .26f), wood = V(.46f, .25f, .14f), ink = V(.05f, .05f, .07f), hot = V(1.0f, .48f, .12f);
    auto flat = [&](std::initializer_list<P2> o, float y0, float y1) { // an outline seen from above: (x, how far to the front)
        std::vector<P2> q(o);
        Xf keep = X;
        X = mul(X, xfLook(V(0, 0, 0), 0, -PI / 2));
        plate(q, y0, y1);
        X = keep;
    };

    // ---- the odd sock: a foot and a leg, both from the heel
    begin(Z_SOCKFOOT);
    use(white, 1);
    egg(V(0, 0, .005f), V(.100f, .092f, .105f), 8, 12);
    sweep({ V(0, 0, 0), V(0, -.004f, -.14f), V(0, -.004f, -.27f) }, .092f, .094f, 12);
    use(red, 1);
    egg(V(0, -.004f, -.31f), V(.099f, .090f, .135f), 8, 14);
    egg(V(0, -.012f, .050f), V(.080f, .078f, .085f), 7, 10); // the heel
    use(V(.20f, .36f, .66f), 1);
    torus(V(0, -.004f, -.19f), V(0, 0, 1), .087f, .012f, 16, 6);
    use(V(.36f, .60f, .34f), 1); // somebody mended it once
    rbox(V(.074f, .030f, -.115f), V(.026f, .030f, .036f), .010f);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .055f, .080f, -.330f), .052f, V(s * .10f, .10f, -1), .48f, s * -.35f, red * .85f);
    use(ink, 1);
    sweep({ V(-.050f, -.022f, -.425f), V(0, -.008f, -.440f), V(.050f, -.022f, -.425f) }, .009f, .009f, 6);
    end(Z_SOCKFOOT);
    begin(Z_SOCKLEG); // from the heel up
    use(white, 1);
    sweep({ V(0, 0, 0), V(0, .12f, .004f), V(0, .26f, -.004f), V(0, .36f, 0) }, .088f, .096f, 12);
    for (int k = 0; k < 3; k++) {
        use(k == 1 ? red : V(.20f, .36f, .66f), 1);
        torus(V(0, .20f + k * .055f, 0), V(0, 1, 0), .086f, .014f, 16, 6);
    }
    use(white * .92f, 1);
    turn(V(0, .34f, 0), V(0, 1, 0), { { 0, .098f }, { .02f, .108f }, { .11f, .106f }, { .125f, .098f }, { .11f, .088f } }, 16);
    for (int k = 0; k < 16; k++) {
        float a = k * PI / 8;
        cyl(V(cosf(a) * .107f, .365f, sinf(a) * .107f), V(cosf(a) * .106f, .445f, sinf(a) * .106f), .0065f, .0065f, 4);
    }
    use(ink, 1);
    turn(V(0, .452f, 0), V(0, 1, 0), { { 0, .090f }, { .001f, 0 } }, 16);
    end(Z_SOCKLEG);

    // ---- the hose. The end of the hose is the origin of its head
    begin(Z_HOSEHEAD);
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, .06f), V(0, 0, -1), { { 0, 0 }, { 0, .098f }, { .02f, .112f }, { .07f, .112f }, { .09f, .096f }, { .15f, .088f }, { .22f, .104f }, { .33f, .150f }, { .40f, .172f }, { .43f, .172f }, { .44f, .150f }, { .39f, .120f } }, 20);
    use(brass * .75f, 1);
    for (int k = 0; k < 10; k++) {
        float a = k * PI / 5;
        cyl(V(cosf(a) * .112f, sinf(a) * .112f, .04f), V(cosf(a) * .112f, sinf(a) * .112f, -.01f), .009f, .009f, 5);
    }
    shine = 0;
    use(ink, 1);
    turn(V(0, 0, -.325f), V(0, 0, -1), { { 0, .124f }, { .001f, 0 } }, 18);
    shine = 40;
    use(red, 1);
    torus(V(0, 0, -.27f), V(0, 0, 1), .136f, .020f, 20, 7);
    use(cream, 1);
    for (int k = 0; k < 10; k++) {
        float a = (k + .5f) * PI / 5;
        turn(V(cosf(a) * .146f, sinf(a) * .146f, -.372f), V(-cosf(a) * .75f, -sinf(a) * .75f, -.8f), { { 0, .024f }, { .075f, 0 } }, 6);
    }
    for (int s = -1; s <= 1; s += 2) eye(V(s * .078f, .128f, -.155f), .070f, V(s * .10f, .02f, -1), .50f, s * -.42f, V(.62f, .44f, .14f));
    end(Z_HOSEHEAD);
    begin(Z_HOSESEG); // a meter from the origin to -z, always scaled to fit
    shine = 40;
    use(V(.16f, .50f, .22f), 1);
    sweep({ V(0, 0, 0), V(0, 0, -.5f), V(0, 0, -1) }, .078f, .078f, 11);
    use(V(.92f, .82f, .26f), 1);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .072f, .016f, 0), V(s * .072f, .016f, -1) }, .013f, .013f, 5);
    end(Z_HOSESEG);
    begin(Z_HOSEEND); // where it came off the tap
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, 0), V(0, 0, 1), { { -.03f, .084f }, { .02f, .100f }, { .11f, .100f }, { .13f, .085f }, { .09f, .070f } }, 14);
    for (int k = 0; k < 8; k++) egg(V(cosf(k * PI / 4) * .100f, sinf(k * PI / 4) * .100f, .065f), V(.016f, .016f, .036f), 5, 7);
    use(ink, 1);
    turn(V(0, 0, .09f), V(0, 0, 1), { { 0, .072f }, { .001f, 0 } }, 12);
    end(Z_HOSEEND);

    // ---- the armchair. Its legs are the ones of the television
    begin(Z_CHAIR);
    {
        const vec3 plaid = V(.60f, .30f, .16f), dark = V(.42f, .19f, .11f), light = V(.76f, .52f, .24f);
        use(plaid, 1);
        rbox(V(0, .40f, .02f), V(.56f, .14f, .48f), .06f);
        rbox(V(0, .60f, -.06f), V(.375f, .095f, .43f), .075f); // the cushion
        Xf keep = X;
        X = mul(keep, xfLook(V(0, .52f, .34f), 0, .20f)); // leans back
        rbox(V(0, .42f, 0), V(.44f, .48f, .13f), .11f, .94f);
        use(light, 1);
        for (int k = 0; k < 3; k++) rbox(V(0, .16f + k * .30f, -.126f), V(.405f, .012f, .012f), .008f);
        use(dark, 1);
        for (int k = 0; k < 5; k++)
            for (int j = 0; j < 2; j++) egg(V(-.30f + k * .15f, .76f + j * .08f - (k & 1) * .04f, -.128f), V(.020f, .020f, .012f), 5, 8);
        // the back of it: the cover is torn and the springs are out
        use(ink, 1);
        rbox(V(0, .40f, .128f), V(.29f, .28f, .008f), .007f);
        shine = 80;
        use(V(.86f, .74f, .46f), 1);
        for (int k = 0; k < 5; k++) {
            vec3 c = V(-.20f + (k % 3) * .20f + (k > 2 ? .10f : 0), k > 2 ? .54f : .28f, .14f);
            std::vector<vec3> w;
            for (int j = 0; j <= 24; j++) w.push_back(c + V(cosf(j * .80f) * .070f, sinf(j * .80f) * .070f, j * .0085f));
            sweep(w, .011f, .011f, 5);
        }
        shine = 0;
        use(white, 1); // a crocheted thing over the top
        rbox(V(0, .885f, -.02f), V(.22f, .022f, .155f), .018f);
        for (int k = 0; k < 7; k++) egg(V(-.195f + k * .065f, .850f, -.160f), V(.034f, .040f, .010f), 5, 8);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .155f, .600f, -.135f), .100f, V(s * .05f, -.02f, -1), .55f, s * -.36f, dark);
        X = keep;
        for (int s = -1; s <= 1; s += 2) { // arms: rolled, with a wooden front
            use(plaid * .93f, 1);
            rbox(V(s * .475f, .60f, -.03f), V(.095f, .20f, .47f), .07f);
            sweep({ V(s * .485f, .79f, -.46f), V(s * .485f, .79f, .30f) }, .122f, .122f, 14);
            shine = 40;
            use(wood, 1);
            turn(V(s * .485f, .79f, -.548f), V(0, 0, -1), { { 0, .110f }, { .03f, .105f }, { .035f, .085f }, { .04f, 0 } }, 18);
            use(brass, 1);
            egg(V(s * .485f, .79f, -.590f), V(.028f, .028f, .014f), 5, 9);
            shine = 0;
        }
        use(V(.16f, .04f, .06f), 1); // the mouth is where everybody loses their keys
        rbox(V(0, .490f, -.485f), V(.36f, .062f, .02f), .018f);
        shine = 40;
        use(cream, 1);
        for (int k = 0; k < 9; k++) turn(V(-.30f + k * .075f, .545f, -.500f), V(0, -1, -.08f), { { 0, .032f }, { .085f, 0 } }, 6);
        use(black, 1); // the remote
        rbox(V(.485f, .925f, -.12f), V(.040f, .014f, .105f), .010f);
        use(red, 1);
        for (int k = 0; k < 3; k++) egg(V(.485f, .940f, -.19f + k * .045f), V(.011f, .006f, .011f), 4, 6);
    }
    end(Z_CHAIR);
    begin(Z_FOOTREST); // hinged at the origin, lies out toward -z
    use(V(.60f, .30f, .16f), 1);
    rbox(V(0, .0f, -.26f), V(.36f, .070f, .24f), .055f);
    use(V(.76f, .52f, .24f), 1);
    for (int k = 0; k < 3; k++) rbox(V(0, .066f, -.12f - k * .14f), V(.33f, .010f, .010f), .008f);
    shine = 80;
    use(chrome, 1);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .28f, -.03f, .10f), V(s * .28f, -.085f, -.10f), V(s * .28f, -.065f, -.30f) }, .016f, .016f, 6);
    end(Z_FOOTREST);

    // ---- a cup and its saucer. The middle of the rim is the origin
    begin(Z_SAUCER);
    shine = 40;
    use(V(.93f, .94f, .96f), 1);
    turn(V(0, -.16f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .20f }, { -.02f, .215f }, { .0f, .27f }, { .06f, .50f }, { .13f, .66f }, { .145f, .665f }, { .15f, .650f }, { .08f, .48f }, { .035f, .26f }, { .03f, 0 } }, 28);
    turn(V(0, -.125f, 0), V(0, 1, 0), { { 0, .15f }, { .03f, .155f }, { .05f, .20f }, { .14f, .285f }, { .26f, .325f }, { .39f, .335f }, { .395f, .325f }, { .30f, .30f } }, 24);
    use(V(.24f, .42f, .78f), 1);
    turn(V(0, -.125f, 0), V(0, 1, 0), { { .325f, .3345f }, { .33f, .3400f }, { .355f, .3410f }, { .36f, .3360f } }, 24);
    torus(V(0, -.018f, 0), V(0, 1, 0), .640f, .012f, 30, 5);
    for (int k = 0; k < 12; k++) { // roses, more or less
        float a = k * PI / 6;
        use(k & 1 ? V(.90f, .40f, .48f) : V(.36f, .62f, .40f), 1);
        egg(V(cosf(a) * .50f, -.068f, sinf(a) * .50f), V(.045f, .010f, .045f), 4, 8);
    }
    sweep({ V(.315f, .19f, 0), V(.43f, .21f, 0), V(.48f, .11f, 0), V(.42f, .01f, 0), V(.29f, .0f, 0) }, .030f, .026f, 8);
    use(V(.42f, .20f, .07f), 1);
    turn(V(0, .20f, 0), V(0, 1, 0), { { 0, .310f }, { .001f, 0 } }, 24);
    shine = 80;
    use(chrome, 1);
    sweep({ V(-.10f, .18f, .10f), V(-.17f, .36f, .19f), V(-.22f, .52f, .25f) }, .014f, .020f, 7);
    shine = 0;
    for (int k = 0; k < 10; k++) { // lights along the edge. It has seen the films
        float a = (k + .5f) * PI / 5;
        on(k & 1 ? V(1, .80f, .30f) : V(.45f, .95f, 1), 1);
        egg(V(cosf(a) * .585f, -.105f, sinf(a) * .585f), V(.034f, .026f, .034f), 5, 8);
        off();
    }
    for (int s = -1; s <= 1; s += 2) eye(V(s * .125f, .12f, -.285f), .098f, V(s * .06f, -.16f, -1), .50f, s * -.40f, V(.66f, .72f, .84f));
    use(ink, 1);
    sweep({ V(-.075f, -.030f, -.232f), V(0, -.012f, -.246f), V(.075f, -.030f, -.232f) }, .012f, .012f, 6);
    end(Z_SAUCER);

    // ---- the toolbox. Stands on casters; the lid is hinged at its own origin
    begin(Z_TOOLBOX);
    shine = 40;
    use(red, 1);
    rbox(V(0, .42f, 0), V(.42f, .165f, .215f), .030f);
    use(red * .72f, 1);
    rbox(V(0, .265f, 0), V(.435f, .022f, .228f), .018f);
    use(ink, 1);
    box(-.385f, .583f, -.180f, .385f, .590f, .180f);
    shine = 80;
    use(chrome, 1);
    for (int s = -1; s <= 1; s += 2) {
        rbox(V(s * .405f, .42f, -.205f), V(.022f, .135f, .022f), .010f);
        rbox(V(s * .27f, .555f, -.222f), V(.034f, .045f, .012f), .008f);
        torus(V(s * .435f, .44f, 0), V(1, 0, 0), .060f, .012f, 14, 5);
    }
    // what lies on top
    sweep({ V(-.30f, .605f, .06f), V(.16f, .610f, .08f) }, .020f, .020f, 7);
    use(V(.92f, .72f, .16f), 1);
    sweep({ V(-.20f, .610f, -.07f), V(-.02f, .610f, -.09f) }, .034f, .030f, 8);
    use(V(.20f, .42f, .74f), 1);
    rbox(V(.24f, .605f, -.05f), V(.085f, .024f, .055f), .012f);
    shine = 40;
    use(cream, 1); // teeth stand along the edge
    for (int k = 0; k < 9; k++) turn(V(-.32f + k * .08f, .580f, -.195f), V(0, 1, 0), { { 0, .030f }, { .080f, 0 } }, 6);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .125f, .455f, -.220f), .084f, V(s * .05f, .05f, -1), .42f, s * .22f, red * .72f); // this one means well
    use(V(.96f, .80f, .22f), 1);
    rbox(V(0, .335f, -.218f), V(.17f, .024f, .008f), .006f);
    end(Z_TOOLBOX);
    begin(Z_TOOLLID); // the hinge at the back is the origin
    shine = 40;
    use(red, 1);
    rbox(V(0, .055f, -.215f), V(.43f, .050f, .225f), .035f, .90f);
    use(ink, 1);
    box(-.38f, .000f, -.40f, .38f, .006f, -.03f);
    use(cream, 1);
    for (int k = 0; k < 8; k++) turn(V(-.28f + k * .08f, .010f, -.412f), V(0, -1, 0), { { 0, .030f }, { .075f, 0 } }, 6);
    shine = 80;
    use(chrome, 1);
    sweep({ V(-.17f, .10f, -.215f), V(-.15f, .19f, -.215f), V(.15f, .19f, -.215f), V(.17f, .10f, -.215f) }, .016f, .016f, 7);
    use(black, 1);
    sweep({ V(-.10f, .19f, -.215f), V(.10f, .19f, -.215f) }, .030f, .030f, 9);
    end(Z_TOOLLID);
    begin(Z_WRENCH);
    shine = 80;
    use(chrome, 1);
    rbox(V(0, 0, 0), V(.026f, .165f, .013f), .010f);
    for (int s = -1; s <= 1; s += 2) {
        std::vector<vec3> w;
        for (int j = 0; j <= 9; j++) {
            float a = PI * .5f * s + (.16f + j * .076f) * 2 * PI * .97f;
            w.push_back(V(cosf(a) * .050f, s * .205f + sinf(a) * .050f, 0));
        }
        sweep(w, .019f, .019f, 7);
    }
    end(Z_WRENCH);

    // ---- what lives in the box that is not a lost and found box
    begin(Z_MIMIC);
    shine = 40;
    use(V(.30f, .05f, .09f), 1);
    rbox(V(0, .515f, 0), V(.395f, .012f, .275f), .010f);
    use(cream, 1);
    for (int k = 0; k < 9; k++) {
        float x = -.36f + k * .09f, h = k & 1 ? .13f : .17f;
        turn(V(x, .505f, -.285f), V(0, 1, -.10f), { { 0, .040f }, { h * .5f, .026f }, { h, 0 } }, 7);
        turn(V(x, .505f, .285f), V(0, 1, .10f), { { 0, .040f }, { h * .5f, .026f }, { h, 0 } }, 7);
    }
    use(V(.90f, .36f, .46f), 1); // the tongue
    sweep({ V(.02f, .54f, .10f), V(.03f, .60f, -.10f), V(.03f, .61f, -.30f), V(.06f, .50f, -.45f), V(.10f, .33f, -.50f), V(.12f, .20f, -.56f) }, .105f, .060f, 11, .42f);
    use(V(.42f, .16f, .30f), 1);
    for (int s = -1; s <= 1; s += 2) {
        sweep({ V(s * .13f, .51f, .06f), V(s * .15f, .68f, .07f), V(s * .16f, .80f, .02f) }, .040f, .034f, 8);
        eye(V(s * .165f, .86f, -.02f), .115f, V(s * .04f, -.05f, -1), .50f, s * -.44f, V(.42f, .16f, .30f));
    }
    // things that belonged to people
    shine = 0;
    use(V(.24f, .50f, .72f), 1);
    sweep({ V(-.28f, .53f, .12f), V(-.34f, .60f, .02f), V(-.45f, .54f, -.06f), V(-.485f, .38f, -.10f) }, .050f, .038f, 7, .4f);
    end(Z_MIMIC);

    // ---- the iron
    begin(Z_IRON);
    {
        shine = 80;
        use(chrome, 1);
        flat({ { -.200f, -.340f }, { .200f, -.340f }, { .235f, -.10f }, { .205f, .13f }, { .120f, .34f }, { 0, .50f }, { -.120f, .34f }, { -.205f, .13f }, { -.235f, -.10f } }, .030f, .085f);
        shine = 0;
        on(hot, 1);
        flat({ { -.19f, -.33f }, { .19f, -.33f }, { .220f, -.10f }, { .190f, .12f }, { .11f, .32f }, { 0, .475f }, { -.11f, .32f }, { -.190f, .12f }, { -.220f, -.10f } }, .022f, .031f);
        off();
        shine = 40;
        const vec3 mint = V(.22f, .62f, .62f);
        use(mint, 1);
        flat({ { -.175f, -.31f }, { .175f, -.31f }, { .205f, -.09f }, { .175f, .12f }, { .10f, .30f }, { 0, .42f }, { -.10f, .30f }, { -.175f, .12f }, { -.205f, -.09f } }, .085f, .185f);
        use(mint * .86f, 1);
        flat({ { -.14f, -.28f }, { .14f, -.28f }, { .165f, -.08f }, { .14f, .09f }, { .08f, .24f }, { 0, .33f }, { -.08f, .24f }, { -.14f, .09f }, { -.165f, -.08f } }, .185f, .250f);
        use(black, 1); // the handle
        sweep({ V(0, .235f, .235f), V(0, .37f, .275f), V(0, .435f, .20f), V(0, .445f, .02f), V(0, .420f, -.12f), V(0, .31f, -.16f), V(0, .235f, -.13f) }, .045f, .040f, 11, 1);
        use(cream, 1);
        turn(V(0, .245f, -.02f), V(0, 1, 0), { { 0, .070f }, { .03f, .066f }, { .034f, 0 } }, 16);
        use(red, 1);
        box(-.006f, .278f, -.075f, .006f, .283f, -.02f);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .078f, .245f, -.265f), .076f, V(s * .16f, .05f, -1), .52f, s * -.46f, mint * .72f);
        use(ink, 1);
        rbox(V(0, .130f, -.392f), V(.050f, .022f, .030f), .010f);
        use(white, 1);
        for (int k = 0; k < 3; k++) turn(V(-.030f + k * .030f, .150f, -.420f), V(0, -1, -.1f), { { 0, .013f }, { .034f, 0 } }, 5);
        use(black, 1);
        sweep({ V(0, .30f, .27f), V(.03f, .30f, .38f), V(.10f, .10f, .48f), V(.02f, .03f, .62f), V(-.12f, .03f, .74f), V(-.05f, .03f, .90f) }, .018f, .016f, 6);
        rbox(V(-.045f, .045f, .945f), V(.038f, .028f, .045f), .015f);
        shine = 80;
        use(brass, 1);
        for (int s = -1; s <= 1; s += 2) cyl(V(-.045f + s * .018f, .045f, .985f), V(-.045f + s * .018f, .045f, 1.035f), .006f, .006f, 5);
    }
    end(Z_IRON);

    // ================================================================ bosses
    begin(Z_FRIDGE); // THE COLD SHOULDER. The box, without its door; .55 is the height of its feet
    {
        const vec3 avo = V(.50f, .56f, .30f), dark = V(.30f, .34f, .18f), in = V(.80f, .88f, .92f);
        shine = 40;
        use(avo, 1);
        rbox(V(0, 3.78f, 0), V(1.05f, .72f, .90f), .17f); // the freezer on top
        rbox(V(0, 1.72f, .84f), V(1.05f, 1.37f, .10f), .08f);
        for (int s = -1; s <= 1; s += 2) rbox(V(s * .955f, 1.72f, .02f), V(.095f, 1.37f, .88f), .07f);
        rbox(V(0, .43f, 0), V(1.05f, .10f, .90f), .08f);
        rbox(V(0, 3.02f, 0), V(1.05f, .09f, .90f), .07f);
        shine = 0;
        on(V(.62f, .82f, 1.0f), 1); // the light in there never goes out
        box(-.86f, .53f, .70f, .86f, 2.93f, .745f);
        off();
        use(in, 1);
        for (int s = -1; s <= 1; s += 2) box(s * .862f - .01f, .53f, -.80f, s * .862f + .01f, 2.93f, .74f);
        box(-.86f, .525f, -.80f, .86f, .54f, .74f);
        box(-.86f, 2.92f, -.80f, .86f, 2.935f, .74f);
        shine = 80;
        use(chrome, 1);
        for (int k = 0; k < 3; k++) {
            float y = 1.12f + k * .60f;
            sweep({ V(-.85f, y, -.42f), V(.85f, y, -.42f) }, .022f, .022f, 6);
            for (int j = 0; j < 9; j++) cyl(V(-.80f + j * .20f, y, -.42f), V(-.80f + j * .20f, y, .70f), .011f, .011f, 4);
        }
        // what is still good in there
        shine = 40;
        use(white, 1);
        rbox(V(-.52f, .85f, -.05f), V(.15f, .30f, .15f), .03f);
        turn(V(-.52f, 1.15f, -.05f), V(0, 1, 0), { { 0, .14f }, { .10f, .05f }, { .10f, 0 } }, 4);
        use(red, 1);
        turn(V(.05f, .55f, -.02f), V(0, 1, 0), { { 0, 0 }, { 0, .11f }, { .26f, .11f }, { .36f, .05f }, { .48f, .04f }, { .48f, 0 } }, 12);
        use(V(.98f, .80f, .30f), 1);
        rbox(V(.42f, 1.24f, .05f), V(.30f, .10f, .20f), .02f);
        use(V(.34f, .62f, .28f), 1);
        egg(V(-.40f, 1.32f, .05f), V(.23f, .19f, .22f), 7, 10);
        use(V(.82f, .46f, .30f), 1);
        egg(V(.12f, 1.92f, .05f), V(.34f, .19f, .25f), 7, 12);
        for (int s = -1; s <= 1; s += 2) egg(V(.12f + s * .30f, 1.92f, -.14f), V(.09f, .08f, .15f), 6, 8);
        use(V(.90f, .92f, .96f), 1); // icicles, up and down
        for (int k = 0; k < 9; k++) {
            float x = -.78f + k * .195f, h = .30f + .16f * ((k * 5) % 3);
            turn(V(x, 2.95f, -.74f), V(0, -1, 0), { { 0, .092f }, { h * .4f, .055f }, { h, 0 } }, 7);
            if (k < 8) turn(V(x + .097f, .52f, -.74f), V(0, 1, 0), { { 0, .088f }, { h * .35f, .05f }, { h * .8f, 0 } }, 7);
        }
        // the freezer door is its face
        shine = 40;
        use(avo * 1.08f, 1);
        rbox(V(0, 3.78f, -.93f), V(1.00f, .67f, .085f), .07f);
        shine = 80;
        use(chrome, 1);
        rbox(V(0, 3.20f, -1.03f), V(.40f, .055f, .02f), .015f);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .40f, 3.84f, -1.00f), .285f, V(s * .05f, -.12f, -1), .52f, s * -.40f, dark);
        shine = 0;
        use(white, 1); // it has not been defrosted since the wedding
        for (int k = 0; k < 11; k++) {
            float x = -.96f + k * .192f;
            egg(V(x, 4.48f, -.80f + .1f * (k & 1)), V(.17f, .075f, .20f), 5, 8);
            if (k & 1) turn(V(x, 4.46f, -.955f), V(0, -1, 0), { { 0, .075f }, { .22f + .05f * (k % 3), 0 } }, 6);
        }
        // and nobody has dusted up here either
        use(V(.70f, .52f, .34f), 1);
        rbox(V(.45f, 4.68f, .25f), V(.34f, .19f, .30f), .02f);
        shine = 40;
        use(V(.22f, .42f, .74f), 1);
        turn(V(-.45f, 4.48f, .20f), V(0, 1, 0), { { 0, 0 }, { 0, .17f }, { .10f, .27f }, { .30f, .30f }, { .32f, .28f }, { .12f, .22f } }, 16);
        use(dark, 1); // the back
        for (int k = 0; k < 8; k++) sweep({ V(-.80f, .75f + k * .30f, .985f), V(.80f, .75f + k * .30f, .985f) }, .026f, .026f, 6);
        for (int s = -1; s <= 1; s += 2) sweep({ V(s * .80f, .70f, .985f), V(s * .80f, 2.90f, .985f) }, .030f, .030f, 6);
        use(black, 1);
        sweep({ V(.5f, .6f, .95f), V(.55f, .3f, 1.15f), V(.3f, .06f, 1.5f), V(-.1f, .05f, 1.7f), V(-.3f, .05f, 2.1f) }, .035f, .030f, 6);
        rbox(V(-.33f, .07f, 2.20f), V(.08f, .06f, .10f), .025f);
    }
    end(Z_FRIDGE);
    begin(Z_FRIDGEDOOR); // the hinge is the origin, the door goes to +x. y runs from 0 to 2.5
    {
        const vec3 avo = V(.50f, .56f, .30f);
        shine = 40;
        use(avo * 1.08f, 1);
        rbox(V(1.00f, 1.25f, 0), V(1.00f, 1.24f, .085f), .07f);
        shine = 0;
        use(V(.84f, .90f, .93f), 1);
        rbox(V(1.00f, 1.25f, .080f), V(.90f, 1.13f, .025f), .02f);
        for (int k = 0; k < 3; k++) {
            use(V(.72f, .80f, .84f), 1);
            rbox(V(1.00f, .28f + k * .72f, .19f), V(.82f, .15f, .10f), .03f);
            for (int j = 0; j < 5; j++) {
                use(j == 0 ? red : j == 1 ? V(.98f, .80f, .28f) : j == 2 ? white : j == 3 ? V(.36f, .54f, .28f) : V(.60f, .34f, .18f), 1);
                if ((j + k) % 4) turn(V(.42f + j * .29f, .22f + k * .72f, .20f), V(0, 1, 0), { { 0, .085f }, { .30f, .085f }, { .38f, .038f }, { .47f, .038f }, { .47f, 0 } }, 9);
            }
        }
        shine = 80;
        use(chrome, 1);
        sweep({ V(1.80f, .80f, -.09f), V(1.80f, .88f, -.22f), V(1.80f, 1.72f, -.22f), V(1.80f, 1.80f, -.09f) }, .045f, .045f, 9);
        shine = 0;
        use(white, 1); // a drawing of a house. and a list
        rbox(V(.62f, 1.62f, -.090f), V(.27f, .20f, .006f), .004f);
        use(red, 1);
        tri(V(.46f, 1.66f, -.099f), V(.78f, 1.66f, -.099f), V(.62f, 1.78f, -.099f), V(0, 0, -1));
        use(V(.24f, .44f, .76f), 1);
        box(.50f, 1.50f, -.100f, .74f, 1.655f, -.096f);
        use(V(.98f, .92f, .50f), 1);
        rbox(V(1.20f, 1.02f, -.090f), V(.15f, .24f, .006f), .004f);
        use(ink, 1);
        for (int k = 0; k < 6; k++) box(1.09f, 1.17f - k * .065f, -.099f, k % 3 == 2 ? 1.23f : 1.31f, 1.182f - k * .065f, -.095f);
        shine = 40;
        for (int k = 0; k < 7; k++) {
            use(k % 3 == 0 ? red : k % 3 == 1 ? V(.96f, .74f, .18f) : V(.26f, .56f, .84f), 1);
            egg(V(.32f + (k * 37 % 11) * .115f, .45f + (k * 53 % 17) * .10f, -.095f), V(.050f, .050f, .024f), 5, 9);
        }
    }
    end(Z_FRIDGEDOOR);
    begin(Z_STUMPFOOT); // one of four, 55 cm from the ankle down
    shine = 80;
    use(chrome, 1);
    turn(V(0, 0, 0), V(0, -1, 0), { { -.10f, .13f }, { .12f, .12f }, { .20f, .17f }, { .24f, .12f }, { .36f, .15f } }, 14);
    shine = 0;
    use(black, 1);
    egg(V(0, -.42f, -.03f), V(.24f, .13f, .28f), 8, 14);
    end(Z_STUMPFOOT);
    begin(Z_CUBE); // ice, half a meter
    shine = 80;
    use(V(.70f, .88f, .98f), 1);
    rbox(V(0, 0, 0), V(.24f, .22f, .24f), .06f);
    use(V(.96f, .99f, 1.0f), 1);
    for (int k = 0; k < 5; k++) egg(V(sinf(k * 2.4f) * .11f, cosf(k * 1.7f) * .11f, -.215f), V(.035f, .035f, .030f), 4, 6);
    end(Z_CUBE);

    // ---- THE 8:15. A wind-up toy for a very large child
    begin(Z_ENGINE);
    {
        const vec3 green = V(.12f, .36f, .26f), paint = V(.82f, .16f, .13f);
        shine = 40;
        use(paint, 1);
        rbox(V(0, .74f, .10f), V(.86f, .13f, 1.90f), .05f); // the frame
        use(green, 1);
        turn(V(0, 1.55f, .75f), V(0, 0, -1), { { 0, 0 }, { 0, .72f }, { 2.10f, .72f } }, 26);
        rbox(V(0, 1.62f, 1.25f), V(.88f, .88f, .60f), .06f); // the cab
        shine = 80;
        use(brass, 1);
        for (int k = 0; k < 3; k++) torus(V(0, 1.55f, .35f - k * .75f), V(0, 0, 1), .725f, .035f, 28, 6);
        turn(V(0, 1.55f, -1.35f), V(0, 0, -1), { { 0, .73f }, { .05f, .75f }, { .12f, .74f }, { .15f, .66f } }, 28);
        turn(V(0, 2.20f, -.25f), V(0, 1, 0), { { 0, .26f }, { .12f, .25f }, { .28f, .17f }, { .34f, .05f }, { .35f, 0 } }, 16, true); // the dome
        shine = 40;
        use(black, 1);
        turn(V(0, 2.15f, -.98f), V(0, 1, 0), { { 0, .22f }, { .10f, .19f }, { .50f, .20f }, { .78f, .36f }, { .88f, .37f }, { .90f, .33f }, { .55f, .15f } }, 18); // the stack
        use(paint, 1);
        rbox(V(0, 2.56f, 1.25f), V(1.02f, .07f, .78f), .05f);
        shine = 0;
        on(V(1, .72f, .30f), 1);
        for (int s = -1; s <= 1; s += 2) box(s * .885f - .01f, 1.72f, .95f, s * .885f + .01f, 2.28f, 1.55f);
        box(-.62f, 1.75f, .635f, -.30f, 2.22f, .655f);
        box(.30f, 1.75f, .635f, .62f, 2.22f, .655f);
        off();
        shine = 40;
        use(paint, 1);
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 2; k++) rbox(V(s * .892f, 1.72f + k * .57f, 1.25f), V(.016f, .025f, .33f), .01f);
        // the face: one lid over two eyes, and a mouth with the cowcatcher for a jaw
        use(cream * .96f, 1);
        turn(V(0, 1.55f, -1.44f), V(0, 0, -1), { { 0, .66f }, { .05f, .64f }, { .12f, .46f }, { .15f, 0 } }, 28, true);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .235f, 1.72f, -1.52f), .195f, V(s * .06f, -.10f, -1), .50f, s * -.42f, V(.80f, .74f, .58f));
        use(V(.86f, .40f, .34f), 1);
        egg(V(0, 1.52f, -1.62f), V(.085f, .075f, .085f), 7, 10);
        use(V(.20f, .04f, .06f), 1);
        egg(V(0, 1.24f, -1.545f), V(.33f, .11f, .06f), 7, 14);
        use(white, 1);
        for (int k = 0; k < 7; k++) turn(V(-.24f + k * .08f, 1.325f - fabsf(k - 3.0f) * .010f, -1.60f), V(0, -1, 0), { { 0, .036f }, { .10f, 0 } }, 6);
        use(paint, 1);
        rbox(V(0, .80f, -1.86f), V(.88f, .13f, .08f), .04f);
        for (int s = -1; s <= 1; s += 2) {
            shine = 80;
            use(brass, 1);
            turn(V(s * .62f, .82f, -1.92f), V(0, 0, -1), { { 0, .13f }, { .13f, .13f }, { .15f, .18f }, { .19f, .18f }, { .20f, 0 } }, 14);
            sweep({ V(s * .80f, 1.42f, .55f), V(s * .80f, 1.42f, -1.25f) }, .022f, .022f, 6);
            shine = 40;
        }
        use(cream, 1); // the cowcatcher
        for (int k = 0; k < 9; k++) {
            float x = -.68f + k * .17f, out = .62f * (1 - fabsf(x) / .80f);
            sweep({ V(x * .95f, .72f, -1.90f), V(x, .13f, -2.02f - out) }, .055f, .032f, 6);
        }
        use(paint, 1);
        sweep({ V(-.70f, .13f, -2.08f), V(0, .13f, -2.68f), V(.70f, .13f, -2.08f) }, .045f, .045f, 6);
        shine = 80; // the key it was wound up with
        use(brass, 1);
        sweep({ V(0, 1.95f, 1.85f), V(0, 1.95f, 2.20f) }, .07f, .07f, 9);
        for (int s = -1; s <= 1; s += 2) torus(V(s * .24f, 1.95f, 2.26f), V(0, 0, 1), .19f, .065f, 18, 8);
        sweep({ V(-.55f, 2.35f, -.62f), V(-.55f, 2.35f, -.62f) + V(0, .12f, 0) }, .05f, .09f, 8); // the whistle
    }
    end(Z_ENGINE);
    begin(Z_WAGON); // takes a tint on its boards
    {
        shine = 40;
        use(V(.30f, .17f, .11f), 1);
        rbox(V(0, .62f, 0), V(.82f, .09f, 1.32f), .04f);
        use(V(1, 1, 1)); // no color of its own
        for (int s = -1; s <= 1; s += 2) {
            for (int k = 0; k < 3; k++) {
                rbox(V(s * .80f, .86f + k * .27f, 0), V(.045f, .120f, 1.28f), .025f);
                rbox(V(0, .86f + k * .27f, s * 1.25f), V(.80f, .120f, .045f), .025f);
            }
        }
        use(V(.30f, .17f, .11f), 1);
        for (int s = -1; s <= 1; s += 2)
            for (int k = -1; k <= 1; k++) rbox(V(s * .855f, 1.12f, k * .95f), V(.025f, .42f, .065f), .015f);
        const vec3 C[4] = { V(.92f, .74f, .22f), V(.26f, .52f, .82f), V(.88f, .30f, .26f), V(.40f, .70f, .36f) };
        for (int k = 0; k < 6; k++) { // building blocks
            use(C[k % 4], 1);
            Xf keep = X;
            X = mul(keep, xfLook(V((k % 2 - .5f) * .74f, 1.34f + (k % 3) * .09f, -.82f + (k / 2) * .80f), k * .7f, (k % 3 - 1) * .25f));
            rbox(V(0, 0, 0), V(.29f, .29f, .29f), .045f);
            use(cream, 1);
            for (int s = -1; s <= 1; s += 2) rbox(V(0, 0, s * .285f), V(.20f, .20f, .012f), .01f);
            use(C[(k + 1) % 4], 1);
            for (int s = -1; s <= 1; s += 2) rbox(V(0, 0, s * .297f), V(.045f, .14f, .010f), .008f), rbox(V(0, .10f, s * .297f), V(.12f, .040f, .010f), .008f);
            X = keep;
        }
        shine = 80;
        use(V(.30f, .32f, .37f), 1);
        sweep({ V(0, .62f, -1.32f), V(0, .60f, -1.62f), V(0, .70f, -1.70f) }, .045f, .045f, 7);
        torus(V(0, .64f, 1.45f), V(0, 1, 0), .11f, .035f, 12, 6);
    }
    end(Z_WAGON);
    begin(Z_TRAINWHEEL); // turns round x, half a meter across the middle
    shine = 40;
    use(V(.82f, .16f, .13f), 1);
    torus(V(0, 0, 0), V(1, 0, 0), .36f, .062f, 24, 7);
    for (int k = 0; k < 8; k++) {
        float a = k * PI / 4;
        cyl(V(0, 0, 0), V(0, cosf(a) * .35f, sinf(a) * .35f), .036f, .028f, 6, false);
    }
    shine = 80;
    use(brass, 1);
    egg(V(0, 0, 0), V(.085f, .095f, .095f), 7, 12);
    use(V(.60f, .62f, .66f), 1);
    torus(V(0, 0, 0), V(1, 0, 0), .400f, .045f, 24, 6);
    end(Z_TRAINWHEEL);

    // ---- BABY GRAND. The body; the ground is 0, legs and lid are separate
    begin(Z_PIANO);
    {
        const vec3 lac = V(.115f, .09f, .10f), gold = V(.86f, .64f, .26f);
        shine = 40;
        use(lac, 1);
        flat({ { -1.60f, 1.30f }, { -1.60f, -2.35f }, { -1.35f, -2.62f }, { -.85f, -2.62f }, { -.40f, -2.35f }, { -.05f, -1.75f }, { .30f, -1.15f }, { .85f, -.80f }, { 1.35f, -.45f }, { 1.60f, .05f }, { 1.60f, 1.30f } }, 1.55f, 2.25f);
        shine = 80;
        use(gold, 1);
        flat({ { -1.45f, .75f }, { -1.45f, -2.28f }, { -1.28f, -2.46f }, { -.90f, -2.46f }, { -.52f, -2.24f }, { -.18f, -1.66f }, { .18f, -1.04f }, { .75f, -.66f }, { 1.23f, -.34f }, { 1.45f, .10f }, { 1.45f, .75f } }, 2.25f, 2.262f);
        use(V(.90f, .88f, .82f), 1);
        for (int k = 0; k < 24; k++) {
            float x = -1.36f + k * .115f, z1 = k < 10 ? 2.25f - k * .06f : tmax(.35f, 1.62f - (k - 10) * .095f);
            sweep({ V(x, 2.30f, -.62f), V(x + .02f, 2.30f, z1) }, .0085f, .0085f, 4);
        }
        use(gold * .8f, 1);
        for (int k = 0; k < 3; k++) sweep({ V(-1.35f + k * .75f, 2.31f, -.65f), V(-1.20f + k * .52f, 2.31f, 1.85f - k * .75f) }, .055f, .045f, 7, .6f);
        shine = 40;
        use(lac * 1.3f, 1); // the shelf under the keys, and the two blocks beside them
        rbox(V(0, 1.62f, -1.52f), V(1.62f, .10f, .36f), .05f);
        for (int s = -1; s <= 1; s += 2) rbox(V(s * 1.50f, 1.86f, -1.50f), V(.12f, .17f, .34f), .06f);
        rbox(V(0, 2.10f, -1.24f), V(1.60f, .34f, .07f), .04f); // the fall board, tipped up for a brow
        use(V(.30f, .05f, .09f), 1);
        rbox(V(0, 1.76f, -1.50f), V(1.37f, .055f, .30f), .02f);
        use(V(.96f, .93f, .84f), 1); // 26 white teeth
        for (int k = 0; k < 26; k++) rbox(V(-1.3125f + k * .105f, 1.850f, -1.60f + .012f * ((k * 7) % 3)), V(.0485f, .062f, .275f), .020f);
        use(black, 1);
        for (int k = 0; k < 25; k++)
            if (k % 7 != 2 && k % 7 != 6) rbox(V(-1.26f + k * .105f, 1.945f, -1.46f), V(.030f, .045f, .170f), .015f);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .56f, 2.36f, -1.30f), .30f, V(s * .05f, -.12f, -1), .52f, s * -.42f, V(.30f, .22f, .25f));
        shine = 80;
        use(gold, 1);
        rbox(V(0, 2.12f, -1.318f), V(.24f, .028f, .006f), .005f);
        for (int s = -1; s <= 1; s += 2) turn(V(s * 1.42f, 2.24f, -1.10f), V(0, 1, 0), { { 0, .10f }, { .03f, .11f }, { .06f, .07f }, { .42f, .045f }, { .44f, .12f }, { .47f, .13f }, { .49f, .08f } }, 14); // candlesticks
        shine = 0;
        use(cream, 1);
        for (int s = -1; s <= 1; s += 2) cyl(V(s * 1.42f, 2.70f, -1.10f), V(s * 1.42f, 3.02f, -1.10f), .045f, .040f, 10);
        on(V(1, .74f, .28f), 1);
        for (int s = -1; s <= 1; s += 2) turn(V(s * 1.42f, 3.03f, -1.10f), V(0, 1, 0), { { 0, .012f }, { .05f, .040f }, { .10f, .032f }, { .19f, 0 } }, 9, true);
        off();
        shine = 40; // the pedals dangle below: a small beard
        use(lac * 1.3f, 1);
        for (int s = -1; s <= 1; s += 2) cyl(V(s * .16f, 1.55f, -.95f), V(s * .13f, .72f, -.95f), .045f, .035f, 8);
        rbox(V(0, .66f, -.95f), V(.24f, .10f, .10f), .03f);
        shine = 80;
        use(gold, 1);
        for (int k = -1; k <= 1; k++) rbox(V(k * .13f, .62f, -1.12f), V(.042f, .014f, .12f), .010f);
    }
    end(Z_PIANO);
    begin(Z_PIANOLID); // hinged along its left edge: the hinge is the origin, it goes to +x
    shine = 40;
    use(V(.135f, .105f, .115f), 1);
    flat({ { 0, 1.28f }, { 0, -2.35f }, { .25f, -2.64f }, { .75f, -2.64f }, { 1.20f, -2.37f }, { 1.55f, -1.77f }, { 1.90f, -1.17f }, { 2.45f, -.82f }, { 2.95f, -.47f }, { 3.22f, .05f }, { 3.22f, 1.28f } }, 0, .075f);
    shine = 80;
    use(V(.86f, .64f, .26f), 1);
    for (int k = 0; k < 3; k++) cyl(V(0, .0f, -.90f + k * 1.45f), V(0, .0f, -.55f + k * 1.45f), .050f, .050f, 9);
    end(Z_PIANOLID);
    begin(Z_PIANOLEG); // from the hip down, 1.6 m, ending in a brass caster
    shine = 40;
    use(V(.115f, .09f, .10f), 1);
    turn(V(0, .10f, 0), V(0, -1, 0), { { 0, .22f }, { .24f, .24f }, { .34f, .17f }, { .40f, .24f }, { .60f, .26f }, { .90f, .16f }, { 1.20f, .10f }, { 1.26f, .15f }, { 1.36f, .15f }, { 1.42f, .08f } }, 16);
    shine = 80;
    use(V(.86f, .64f, .26f), 1);
    torus(V(0, -.24f, 0), V(0, 1, 0), .185f, .030f, 18, 6);
    turn(V(0, -1.30f, 0), V(0, -1, 0), { { 0, .09f }, { .07f, .10f }, { .12f, .05f } }, 12);
    turn(V(-.05f, -1.50f, .03f), V(1, 0, 0), { { 0, 0 }, { 0, .09f }, { .02f, .11f }, { .08f, .11f }, { .10f, .09f }, { .10f, 0 } }, 16);
    end(Z_PIANOLEG);

    // ---- HIGH SOCIETY. The middle of the lower ring is the origin; it hangs from nothing
    begin(Z_CHANDELIER);
    {
        const vec3 gold = V(.90f, .68f, .28f), glass = V(.80f, .90f, .98f);
        shine = 80;
        use(gold, 1);
        turn(V(0, -.75f, 0), V(0, 1, 0), { { 0, 0 }, { .04f, .10f }, { .16f, .22f }, { .34f, .30f }, { .52f, .22f }, { .60f, .30f }, { .68f, .32f }, { .74f, .20f }, { 1.10f, .13f }, { 1.30f, .24f }, { 1.44f, .26f }, { 1.54f, .14f }, { 1.95f, .09f }, { 2.10f, .17f }, { 2.20f, .12f }, { 2.30f, 0 } }, 20, true);
        for (int t = 0; t < 2; t++) {
            const int N = t ? 6 : 10;
            const float R = t ? .95f : 1.62f, y0 = t ? .72f : -.12f, y1 = t ? .92f : .12f;
            use(gold, 1);
            torus(V(0, y1 - .10f, 0), V(0, 1, 0), R * .985f, .030f, 40, 6);
            for (int k = 0; k < N; k++) {
                float a = 2 * PI * (k + .5f * t) / N;
                vec3 o = V(cosf(a), 0, sinf(a));
                shine = 80;
                use(gold, 1);
                sweep({ o * .16f + V(0, y0 + .10f, 0), o * (R * .40f) + V(0, y0 - .20f, 0), o * (R * .78f) + V(0, y0 - .16f, 0), o * R + V(0, y1 - .04f, 0) }, .042f, .032f, 8);
                turn(o * R + V(0, y1 - .06f, 0), V(0, 1, 0), { { 0, .02f }, { .03f, .12f }, { .06f, .135f }, { .07f, .11f }, { .05f, .05f } }, 12);
                shine = 0;
                use(cream, 1);
                cyl(o * R + V(0, y1 - .02f, 0), o * R + V(0, y1 + .26f, 0), .040f, .036f, 9);
                on(V(1, .76f, .30f), 1);
                turn(o * R + V(0, y1 + .27f, 0), V(0, 1, 0), { { 0, .012f }, { .05f, .042f }, { .10f, .034f }, { .20f, 0 } }, 9, true);
                off();
                shine = 80;
                use(glass, 1);
                for (int j = 0; j < 2; j++) { // drops
                    vec3 q = o * (R - j * R * .26f) + V(0, y1 - .15f - j * .16f, 0);
                    cyl(q + V(0, .10f, 0), q, .007f, .007f, 4, false);
                    turn(q, V(0, -1, 0), { { 0, 0 }, { .05f, .040f }, { .15f, .055f }, { .27f, 0 } }, 6);
                }
                float b = 2 * PI * (k + 1 + .5f * t) / N; // strings of beads between the arms
                vec3 u = V(cosf(b), 0, sinf(b));
                for (int j = 1; j < 7; j++) {
                    float w = j / 7.0f;
                    vec3 q = (o + (u - o) * w) * R + V(0, y1 - .08f - .24f * sinf(PI * w), 0);
                    use(glass, 1);
                    egg(q, V(.034f, .034f, .034f), 5, 7);
                }
            }
        }
        use(gold, 1); // two links of the chain it bit through
        torus(V(0, 1.64f, 0), V(1, 0, 0), .10f, .028f, 14, 6);
        torus(V(0, 1.80f, 0), V(0, 0, 1), .10f, .028f, 14, 6);
        shine = 80;
        use(glass, 1);
        turn(V(0, -.74f, 0), V(0, -1, 0), { { 0, 0 }, { .08f, .10f }, { .26f, .14f }, { .52f, 0 } }, 8);
        // the face, on the big bowl in the middle
        for (int s = -1; s <= 1; s += 2) eye(V(s * .170f, -.32f, -.27f), .165f, V(s * .08f, -.35f, -1), .52f, s * -.42f, gold * .72f);
        shine = 40;
        use(V(.62f, .08f, .16f), 1); // lipstick
        sweep({ V(-.115f, -.585f, -.215f), V(-.05f, -.565f, -.245f), V(0, -.578f, -.250f), V(.05f, -.565f, -.245f), V(.115f, -.585f, -.215f) }, .024f, .024f, 7);
        sweep({ V(-.10f, -.605f, -.205f), V(0, -.625f, -.225f), V(.10f, -.605f, -.205f) }, .024f, .024f, 7);
    }
    end(Z_CHANDELIER);
    begin(Z_CRYSTAL);
    shine = 80;
    use(V(.78f, .90f, 1.0f), 1);
    lathe(V(0, .34f, 0), V(0, -1, 0), { { 0, 0 }, { .16f, .14f }, { .34f, .18f }, { .72f, 0 } }, 7);
    end(Z_CRYSTAL);
}
