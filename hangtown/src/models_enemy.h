// models_enemy.h - the small wardens. Dark hulls, lime lamps: nothing else in the world is that colour. They face -z.
// Shots are tested against these very triangles, so whatever is drawn here can be hit.
#pragma once

inline void ModelBuilder::wardens() {
    const vec3 hull = V(.15f, .165f, .20f), plate = V(.23f, .245f, .295f), trim = V(.32f, .335f, .38f),
               steel = V(.50f, .52f, .56f), lime = V(.74f, 1, .20f), rust = V(.62f, .26f, .22f), brass = V(.62f, .46f, .22f),
               black = V(.045f, .045f, .055f), blade = V(.72f, .74f, .76f);
    auto flat = [](float a) { return V(cosf(a), 0, sinf(a)); };
    auto disc = [](float a) { return V(cosf(a), sinf(a), 0); };
    auto rotor = [&](vec3 c, float R, int n, float turn) { // a fan in its duct
        use(trim);
        lathe(c, V(0, 1, 0),
              { { -.09f, R * .92f },
                { -.10f, R * 1.02f },
                { -.02f, R * 1.10f },
                { .06f, R * 1.06f },
                { .08f, R * .95f },
                { -.09f, R * .92f } },
              12);
        use(steel);
        for (int k = 0; k < n; k++) {
            vec3 o = flat(turn + 2 * PI * k / n), t = V(-o.z, 0, o.x);
            quad(c + o * (R * .1f) - t * .03f + V(0, .03f, 0), c + o * (R * .1f) + t * .03f - V(0, .02f, 0),
                 c + o * (R * .9f) + t * (R * .24f) - V(0, .015f, 0), c + o * (R * .9f) - t * (R * .02f) + V(0, .035f, 0),
                 V(0, 1, 0));
        }
        use(plate);
        lathe(c, V(0, 1, 0), { { -.12f, 0 }, { -.10f, .07f }, { .05f, .08f }, { .10f, 0 } }, 7);
        for (int k = 0; k < 3; k++) { // what holds the motor
            vec3 o = flat(turn + .4f + 2 * PI * k / 3);
            cyl(c + o * .05f - V(0, .08f, 0), c + o * (R * .96f) - V(0, .06f, 0), .018f, .018f, 4, false);
        }
    };

    begin(M_GNAT); // a one-eyed gunship the size of a dog
    use(hull);
    slab({ { -.50f, .00f },
           { -.38f, .18f },
           { -.02f, .25f },
           { .32f, .18f },
           { .54f, .03f },
           { .38f, -.18f },
           { .02f, -.34f },
           { -.36f, -.22f } },
         -.29f, .29f, .10f);
    use(plate);
    slab({ { -.40f, .15f }, { -.10f, .33f }, { .26f, .28f }, { .44f, .12f }, { .1f, .10f } }, -.17f, .17f, .05f);
    use(trim);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { -.30f, .10f }, { .22f, .12f }, { .34f, -.02f }, { .14f, -.16f }, { -.24f, -.12f } }, s > 0 ? .27f : -.34f,
             s > 0 ? .34f : -.27f, .02f);
        cyl(V(s * .30f, .03f, .02f), V(s * .70f, .02f, .02f), .055f, .04f, 6, false);
        cyl(V(s * .30f, -.08f, .10f), V(s * .72f, -.03f, .10f), .025f, .025f, 4, false);
        rotor(V(s * 1.05f, .01f, .02f), .39f, 5, s * .3f);
        use(rust); // little wings behind the ducts
        fin3(V(s * .92f, .06f, .34f), V(s * 1.24f, .20f, .80f), V(s * 1.18f, .06f, .36f), V(0, 1, -.3f), .012f);
        use(trim);
        tube({ V(s * .12f, .28f, .20f), V(s * .20f, .46f, .30f), V(s * .22f, .52f, .48f) }, .014f, .006f, 4);
        for (int k = 0; k < 2; k++) bolt(V(s * .34f, .05f - k * .10f, -.14f + k * .05f), V((float)s, 0, 0), .028f);
        for (int k = 0; k < 3; k++)
            box(s * .19f - .05f, -.02f + k * .05f, .44f - k * .02f, s * .19f + .05f, .00f + k * .05f, .52f - k * .03f);
    }
    use(plate);
    slab({ { -.34f, -.24f }, { .12f, -.26f }, { .06f, -.40f }, { -.28f, -.40f } }, -.10f, .10f, .02f);
    use(steel);
    for (int s = -1; s <= 1; s += 2) {
        lathe(V(s * .055f, -.32f, -.26f), V(0, -.02f, -1),
              { { 0, .036f }, { .36f, .032f }, { .37f, .046f }, { .52f, .046f }, { .52f, .022f }, { .44f, .022f } }, 6);
        use(steel);
    }
    use(brass);
    for (int k = 0; k < 5; k++) box(-.12f, -.37f + k * .018f, -.10f + k * .035f, .12f, -.33f + k * .018f, -.085f + k * .035f);
    use(trim);
    lathe(V(0, .03f, -.40f), V(0, 0, -1), { { 0, .24f }, { .10f, .22f }, { .13f, .18f }, { .10f, .15f } }, 9);
    slab({ { -.56f, .20f }, { -.34f, .24f }, { -.34f, .17f }, { -.50f, .15f } }, -.19f, .19f, .01f); // a brow: it looks cross
    on(lime);
    lathe(V(0, .03f, -.40f), V(0, 0, -1), { { .08f, .16f }, { .16f, .13f }, { .20f, .06f }, { .20f, 0 } }, 9);
    for (int s = -1; s <= 1; s += 2) box(s * 1.05f - .03f, .06f, -.45f, s * 1.05f + .03f, .09f, -.40f);
    box(-.10f, .02f, .50f, .10f, .05f, .55f);
    off();
    end(M_GNAT);

    begin(M_WASP); // a dart that means it. it spins, so it is the same all the way round
    use(hull);
    lathe(V(0, 0, 0), V(0, 0, 1),
          { { -.62f, .07f }, { -.46f, .17f }, { -.30f, .20f }, { -.27f, .24f }, { -.02f, .27f }, { .02f, .22f }, { .06f, .22f } },
          9);
    for (int k = 0; k < 4; k++) { // the striped tail
        float z = .06f + k * .13f, q = .245f - k * .035f;
        use(k & 1 ? hull : rust);
        lathe(V(0, 0, z), V(0, 0, 1), { { 0, q - .03f }, { .02f, q }, { .09f, q - .015f }, { .13f, q - .06f } }, 9);
    }
    use(blade);
    lathe(V(0, 0, -.60f), V(0, 0, -1), { { 0, .065f }, { .08f, .05f }, { .42f, 0 } }, 6);
    for (int k = 0; k < 3; k++) {
        vec3 o = disc(2 * PI * k / 3 + PI / 2), w = cross(o, V(0, 0, 1)), z = V(0, 0, 1);
        use(rust);
        fin3(o * .20f + z * -.12f, o * .86f + z * .74f, o * .18f + z * .42f, w, .018f);
        use(steel); // the edge that does the cutting
        fin3(o * .22f + z * -.20f, o * .90f + z * .72f, o * .22f + z * -.08f, w, .024f);
        use(trim);
        fin3(o * .12f + z * .40f, o * .42f + z * .82f, o * .10f + z * .58f, w, .012f);
        vec3 q = disc(2 * PI * k / 3 - PI / 2), m = cross(q, z); // jaws
        use(steel);
        tube({ q * .16f + z * -.46f, q * .27f + z * -.68f, q * .15f + z * -.92f }, .035f, .006f, 4);
        use(trim);
        lathe(q * .17f + z * -.24f, q, { { 0, .10f }, { .07f, .085f }, { .07f, .06f } }, 7);
        for (int s = -1; s <= 1; s += 2)
            box(q.x * .22f + m.x * .1f * s - .02f, q.y * .22f + m.y * .1f * s - .02f, .0f, q.x * .22f + m.x * .1f * s + .02f,
                q.y * .22f + m.y * .1f * s + .02f, .05f);
    }
    on(lime);
    lathe(V(0, 0, .54f), V(0, 0, 1), { { 0, .13f }, { .07f, .11f }, { .13f, .05f }, { .16f, 0 } }, 8);
    for (int k = 0; k < 3; k++) {
        vec3 q = disc(2 * PI * k / 3 - PI / 2);
        lathe(q * .22f + V(0, 0, -.24f), q, { { 0, .065f }, { .04f, .045f }, { .055f, 0 } }, 7);
    }
    off();
    end(M_WASP);

    begin(M_LANCER); // a rail gun with a tripod for a body
    for (int k = 0; k < 3; k++) {
        float a = 2 * PI * k / 3 + PI / 2;
        vec3 o = flat(a), t = V(-o.z, 0, o.x);
        use(trim);
        cyl(o * .16f + V(0, .72f, 0), o * .50f + V(0, .56f, 0), .085f, .065f, 6, false);
        use(steel);
        cyl(o * .50f + V(0, .58f, 0), o * .74f + V(0, .06f, 0), .035f, .035f, 5, false);
        cyl(o * .28f + V(0, .52f, 0), o * .62f + V(0, .24f, 0), .02f, .02f, 4, false); // the piston
        use(plate);
        ball(o * .51f + V(0, .57f, 0), V(.095f, .095f, .095f), 4, 7);
        taper(o * .76f + V(0, -.02f, 0), .13f, .13f, o * .74f + V(0, .08f, 0), .06f, .06f);
        use(rust);
        fin3(o * .44f + V(0, .70f, 0) + t * .06f, o * .72f + V(0, .78f, 0), o * .44f + V(0, .70f, 0) - t * .06f, V(0, 1, 0),
             .02f);
    }
    use(plate);
    lathe(V(0, .62f, 0), V(0, 1, 0), { { 0, .10f }, { .02f, .24f }, { .08f, .27f }, { .13f, .20f }, { .16f, .20f } }, 10);
    use(hull);
    slab({ { -.46f, .92f },
           { -.40f, 1.16f },
           { -.10f, 1.27f },
           { .30f, 1.24f },
           { .50f, 1.08f },
           { .46f, .84f },
           { .20f, .76f },
           { -.34f, .78f } },
         -.30f, .30f, .08f);
    use(plate);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { -.34f, .88f }, { -.28f, 1.10f }, { .26f, 1.12f }, { .36f, .96f }, { .22f, .84f } }, s > 0 ? .28f : -.35f,
             s > 0 ? .35f : -.28f, .02f);
        use(trim);
        for (int k = 0; k < 5; k++) // cooling fins at the back
            slab({ { .36f + k * .05f, .86f }, { .36f + k * .05f, 1.20f }, { .38f + k * .05f, 1.20f }, { .38f + k * .05f, .86f } },
                 s > 0 ? .06f : -.24f, s > 0 ? .24f : -.06f, 0);
        use(rust);
        tube({ V(s * .33f, .90f, .20f), V(s * .42f, .82f, -.10f), V(s * .18f, .90f, -.62f) }, .022f, .022f, 5);
        use(plate);
        bolt(V(s * .35f, 1.02f, -.20f), V((float)s, 0, 0), .035f);
        bolt(V(s * .35f, 1.02f, .20f), V((float)s, 0, 0), .035f);
        use(steel); // two rails, and the shot runs between them
        slab({ { -1.72f, .985f }, { -1.72f, 1.035f }, { -1.60f, 1.07f }, { -.40f, 1.09f }, { -.40f, .93f }, { -1.60f, .95f } },
             s > 0 ? .045f : -.10f, s > 0 ? .10f : -.045f, .012f);
        use(plate);
    }
    for (int k = 0; k < 5; k++) { // coils, tighter toward the end
        float z = -.62f - k * (.24f - k * .008f), q = .155f - k * .008f;
        use(k & 1 ? trim : brass);
        lathe(V(0, 1.01f, z), V(0, 0, -1), { { 0, .10f }, { 0, q }, { .07f, q }, { .07f, .10f } }, 8, PI / 8);
    }
    use(trim);
    slab({ { -.02f, 1.22f }, { -.02f, 1.40f }, { .10f, 1.48f }, { .34f, 1.46f }, { .36f, 1.24f } }, -.10f, .10f, .03f);
    lathe(V(0, 1.36f, .02f), V(0, 0, -1), { { 0, .10f }, { .10f, .11f }, { .14f, .085f }, { .08f, .07f } }, 8);
    cyl(V(.07f, 1.44f, .28f), V(.10f, 1.92f, .40f), .014f, .005f, 4);
    lathe(V(0, 1.10f, -.38f), V(0, 0, -1), { { 0, .19f }, { .07f, .17f }, { .10f, .14f }, { .06f, .12f } }, 9);
    on(lime);
    lathe(V(0, 1.10f, -.38f), V(0, 0, -1), { { .05f, .13f }, { .11f, .09f }, { .13f, 0 } }, 9);
    lathe(V(0, 1.36f, .02f), V(0, 0, -1), { { .07f, .075f }, { .11f, .04f }, { .12f, 0 } }, 7);
    for (int s = -1; s <= 1; s += 2) box(s * .045f - .008f, 1.0f, -1.75f, s * .045f + .008f, 1.02f, -.80f);
    box(-.04f, .985f, -1.79f, .04f, 1.035f, -1.72f);
    off();
    end(M_LANCER);

    begin(M_BELL); // cast in one piece, long ago
    use(hull);
    lathe(V(0, 0, 0), V(0, 1, 0),
          { { -.62f, .98f },
            { -.86f, 1.24f },
            { -.90f, 1.36f },
            { -.80f, 1.38f },
            { -.70f, 1.27f },
            { -.48f, 1.14f },
            { -.42f, 1.16f },
            { -.34f, 1.10f },
            { -.02f, .98f },
            { .28f, .90f },
            { .33f, .93f },
            { .39f, .88f },
            { .62f, .80f },
            { .88f, .62f },
            { 1.02f, .38f },
            { 1.08f, .22f },
            { 1.08f, 0 } },
          14);
    use(plate);
    for (int k = 0; k < 7; k++) { // riveted ribs
        vec3 o = flat(2 * PI * k / 7), t = V(-o.z, 0, o.x) * .055f;
        vec3 p[8] = { o * 1.00f - t + V(0, -.40f, 0), o * 1.00f + t + V(0, -.40f, 0), o * 1.17f + t + V(0, -.40f, 0),
                      o * 1.17f - t + V(0, -.40f, 0), o * .62f - t + V(0, .84f, 0),   o * .62f + t + V(0, .84f, 0),
                      o * .74f + t + V(0, .84f, 0),   o * .74f - t + V(0, .84f, 0) };
        hex(p);
    }
    use(brass);
    ring(V(0, .28f, 0), .98f, .10f, .10f, 14);
    ring(V(0, -.50f, 0), 1.20f, .10f, .07f, 14);
    for (int k = 0; k < 14; k++)
        bolt(flat(2 * PI * (k + .5f) / 14) * 1.35f + V(0, -.84f, 0), flat(2 * PI * (k + .5f) / 14), .045f);
    hoop(V(0, 1.30f, 0), V(0, 0, 1), .24f, .065f, 10, 6);
    hoop(V(0, 1.24f, 0), V(1, 0, 0), .20f, .045f, 8, 5);
    for (int k = 0; k < 5; k++) { // guns, like horns
        vec3 o = flat(2 * PI * (k + .5f) / 5), d = norm(o + V(0, .45f, 0));
        use(trim);
        lathe(o * 1.02f + V(0, -.32f, 0), d,
              { { 0, .20f },
                { .14f, .17f },
                { .16f, .12f },
                { .40f, .10f },
                { .44f, .15f },
                { .60f, .20f },
                { .62f, .16f },
                { .46f, .07f },
                { .46f, 0 } },
              8);
        use(rust);
        lathe(o * 1.02f + V(0, -.32f, 0), d, { { .24f, .11f }, { .24f, .135f }, { .30f, .135f }, { .30f, .11f } }, 8);
    }
    use(steel);
    cyl(V(0, -.45f, 0), V(0, -.86f, 0), .05f, .05f, 6, false);
    on(lime);
    ball(V(0, -1.00f, 0), V(.34f, .28f, .34f), 5, 9);
    for (int k = 0; k < 7; k++) {
        vec3 o = flat(2 * PI * (k + .5f) / 7), t = V(-o.z, 0, o.x);
        vec3 c = o * 1.01f + V(0, -.06f, 0), u = norm(V(0, 1, 0) - o * .32f);
        quad(c - t * .10f + u * .02f, c - u * .16f + o * .012f, c + t * .10f + u * .02f, c + u * .20f + o * .012f, o);
    }
    off();
    end(M_BELL);

    begin(M_SHEARS); // scissors that learned to fly
    use(hull);
    slab({ { -.10f, .00f }, { .02f, .16f }, { .34f, .20f }, { .56f, .08f }, { .50f, -.10f }, { .20f, -.18f } }, -.16f, .16f,
         .05f);
    use(plate);
    slab({ { .06f, .16f }, { .30f, .25f }, { .52f, .14f }, { .30f, .14f } }, -.09f, .09f, .02f);
    for (int s = -1; s <= 1; s += 2) {
        float h = s * .022f; // one passes over the other
        use(blade);
        vec3 p[8] = { V(s * .03f, h - .022f, -.02f), V(s * .20f, h - .022f, .04f),  V(s * .54f, h - .018f, -.52f),
                      V(s * .40f, h - .018f, -.50f), V(s * .03f, h + .022f, -.02f), V(s * .20f, h + .022f, .04f),
                      V(s * .54f, h + .018f, -.52f), V(s * .40f, h + .018f, -.50f) };
        hex(p);
        vec3 q[8] = { V(s * .40f, h - .018f, -.50f), V(s * .54f, h - .018f, -.52f), V(s * .30f, h - .010f, -.96f),
                      V(s * .24f, h - .010f, -.92f), V(s * .40f, h + .018f, -.50f), V(s * .54f, h + .018f, -.52f),
                      V(s * .30f, h + .010f, -.96f), V(s * .24f, h + .010f, -.92f) };
        hex(q);
        vec3 e[8] = { V(s * .24f, h - .010f, -.92f),  V(s * .30f, h - .010f, -.96f), V(s * .05f, h - .002f, -1.30f),
                      V(s * .04f, h - .002f, -1.27f), V(s * .24f, h + .010f, -.92f), V(s * .30f, h + .010f, -.96f),
                      V(s * .05f, h + .002f, -1.30f), V(s * .04f, h + .002f, -1.27f) };
        hex(e);
        use(steel); // teeth on the inside edge
        for (int k = 0; k < 4; k++) {
            float t = k / 4.0f;
            vec3 a = mix(V(s * .40f, h, -.50f), V(s * .24f, h, -.92f), t),
                 b = mix(V(s * .40f, h, -.50f), V(s * .24f, h, -.92f), t + .2f);
            fin3(a, (a + b) * .5f - V(s * .07f, 0, 0), b, V(0, 1, 0), .010f);
        }
        use(rust); // handles, seen from behind
        hoop(V(s * .27f, 0, .62f), V(0, 1, 0), .17f, .035f, 9, 5);
        cyl(V(s * .08f, 0, .40f), V(s * .20f, 0, .47f), .035f, .035f, 5, false);
        use(plate);
        fin3(V(s * .15f, .06f, .10f), V(s * .82f, .34f, .56f), V(s * .15f, .06f, .36f), V(0, 1, 0), .015f);
        use(rust);
        fin3(V(s * .15f, -.04f, .16f), V(s * .60f, -.24f, .52f), V(s * .15f, -.04f, .34f), V(0, 1, 0), .012f);
    }
    use(brass);
    lathe(V(0, -.07f, -.02f), V(0, 1, 0), { { 0, 0 }, { 0, .07f }, { .02f, .09f }, { .12f, .09f }, { .15f, .06f }, { .15f, 0 } },
          9);
    use(trim);
    lathe(V(0, .13f, -.02f), V(0, .35f, -1), { { 0, .14f }, { .08f, .13f }, { .10f, .10f }, { .07f, .09f } }, 8);
    on(lime);
    lathe(V(0, .13f, -.02f), V(0, .35f, -1), { { .06f, .095f }, { .12f, .06f }, { .14f, 0 } }, 8);
    lathe(V(0, .02f, .52f), V(0, 0, 1), { { 0, .07f }, { .05f, .05f }, { .06f, 0 } }, 7);
    off();
    end(M_SHEARS);

    begin(M_HIVE); // paper in layers, with doors
    use(trim);
    tube({ V(0, 1.30f, 0), V(.05f, 1.62f, .02f), V(-.03f, 1.95f, 0) }, .13f, .05f, 6);
    static const float LY[7] = { 1.36f, 1.06f, .72f, .34f, -.06f, -.46f, -.82f },
                       LR[7] = { .30f, .64f, .90f, 1.02f, .98f, .80f, .54f };
    for (int k = 0; k < 7; k++) {
        use(k & 1 ? hull : plate);
        float y = LY[k], q = LR[k];
        lathe(V((k % 3 - 1) * .03f, y, (k % 2) * .04f), V(0, -1, 0),
              { { 0, q * .55f }, { .06f, q * .86f }, { .26f, q }, { .42f, q * 1.03f }, { .46f, q * .97f }, { .40f, q * .72f } },
              11, k * .29f);
    }
    use(hull);
    lathe(V(0, -1.10f, 0), V(0, -1, 0), { { 0, .52f }, { .16f, .40f }, { .18f, 0 } }, 9);
    for (int k = 0; k < 6; k++) {
        float a = 2 * PI * k / 6;
        vec3 o = flat(a), c = o * .84f + V(0, (k & 1) ? .32f : -.24f, 0);
        use(brass);
        lathe(c, o, { { 0, .30f }, { .16f, .28f }, { .24f, .25f }, { .24f, .19f }, { .12f, .17f } }, 6, PI / 6);
        use(black);
        lathe(c, o, { { .12f, .18f }, { .12f, 0 } }, 6, PI / 6);
        use(trim); // a landing step under every door
        vec3 t = V(-o.z, 0, o.x);
        quad(c + o * .20f + t * .20f - V(0, .24f, 0), c + o * .20f - t * .20f - V(0, .24f, 0),
             c + o * .46f - t * .11f - V(0, .27f, 0), c + o * .46f + t * .11f - V(0, .27f, 0), V(0, 1, 0));
        on(lime);
        lathe(c, o, { { .125f, .12f }, { .19f, .09f }, { .21f, 0 } }, 6, PI / 6);
        off();
    }
    use(rust); // comb hanging out of the bottom
    for (int k = 0; k < 7; k++) {
        vec3 o = k ? flat(2 * PI * k / 6) * .20f : V(0, 0, 0);
        lathe(o + V(0, -1.20f, 0), V(0, -1, 0),
              { { 0, .11f }, { .16f + .05f * (k % 3), .11f }, { .16f + .05f * (k % 3), .06f }, { .06f, .05f } }, 6);
    }
    on(lime);
    for (int k = 0; k < 7; k += 2) {
        vec3 o = k ? flat(2 * PI * k / 6) * .20f : V(0, 0, 0);
        lathe(o + V(0, -1.20f, 0), V(0, -1, 0), { { .09f, .06f }, { .13f, 0 } }, 6);
    }
    off();
    end(M_HIVE);

    begin(M_SHEPHERD); // a hooded thing with a halo and a crook
    {
        const int N = 14, K = 6; // the robe: folds that get deeper toward the hem
        static const float RY[K] = { .42f, .22f, -.05f, -.38f, -.72f, -1.02f }, RR[K] = { .16f, .31f, .27f, .30f, .36f, .40f };
        vec3 p[K][N];
        for (int i = 0; i < K; i++)
            for (int j = 0; j < N; j++) {
                float a = 2 * PI * j / N, f = 1 + ((j & 1) ? -.11f : .07f) * i / 2.0f;
                p[i][j] =
                    V(cosf(a) * RR[i] * f, RY[i] - ((i == K - 1) ? .10f * ((j * 5) % 4) / 3.0f : 0), sinf(a) * RR[i] * f * .85f);
            }
        for (int i = 0; i + 1 < K; i++)
            for (int j = 0; j < N; j++) {
                int k = (j + 1) % N;
                use((j & 1) ? hull : plate);
                vec3 o = p[i][j] + p[i][k] + p[i + 1][j] + p[i + 1][k];
                o.y = 0;
                quad(p[i][j], p[i][k], p[i + 1][k], p[i + 1][j], o);
            }
    }
    use(plate);
    for (int s = -1; s <= 1; s += 2) {
        ball(V(s * .30f, .24f, 0), V(.15f, .11f, .16f), 4, 7);
        tube({ V(s * .34f, .20f, -.02f), V(s * .42f, -.08f, -.10f), V(s * .34f, -.16f, -.32f) }, .07f, .045f, 5);
    }
    use(hull); // hood
    lathe(V(0, .56f, .10f), V(0, .12f, -1),
          { { -.24f, 0 }, { -.16f, .16f }, { .02f, .25f }, { .24f, .27f }, { .31f, .24f }, { .20f, .19f } }, 9);
    fin3(V(-.10f, .76f, .10f), V(0, .92f, .46f), V(.10f, .76f, .10f), V(0, 1, .2f), .03f);
    use(black);
    lathe(V(0, .56f, .10f), V(0, .12f, -1), { { .20f, .20f }, { .16f, 0 } }, 9);
    use(brass);
    lathe(V(0, .28f, .14f), V(0, 0, 1), { { -.03f, .84f }, { -.03f, .97f }, { .03f, .97f }, { .03f, .84f }, { -.03f, .84f } },
          20);
    hoop(V(0, .28f, .14f), V(0, 0, 1), .62f, .022f, 16, 4);
    for (int k = 0; k < 12; k++) {
        vec3 o = disc(2 * PI * k / 12);
        if (k % 3) cyl(o * .62f + V(0, .28f, .14f), o * .86f + V(0, .28f, .14f), .018f, .018f, 4, false);
        if (k % 3)
            fin3(o * .96f + V(-o.y * .05f, .28f + o.x * .05f, .14f), o * 1.12f + V(0, .28f, .14f),
                 o * .96f + V(o.y * .05f, .28f - o.x * .05f, .14f), V(0, 0, 1), .02f);
        if (k % 3 == 0) cyl(o * .24f + V(0, .28f, .14f), o * .86f + V(0, .28f, .14f), .032f, .025f, 5, false);
    }
    use(V(.50f, .36f, .24f)); // the crook
    tube({ V(.36f, -1.10f, -.36f), V(.35f, -.10f, -.34f), V(.36f, .72f, -.34f) }, .028f, .032f, 5);
    hoop(V(.20f, .74f, -.34f), V(0, 0, 1), .16f, .028f, 9, 5, 0, .72f);
    hoop(V(.20f, .74f, -.34f), V(0, 0, -1), .16f, .028f, 9, 5, PI, .5f);
    use(brass);
    lathe(V(.36f, .52f, -.34f), V(0, 1, 0), { { 0, .03f }, { .02f, .055f }, { .08f, .055f }, { .10f, .03f } }, 6);
    on(V(.45f, .90f, 1.0f));
    for (int s = -1; s <= 1; s += 2) ball(V(s * .075f, .57f, -.10f), V(.042f, .055f, .03f), 4, 6);
    ball(V(.20f, .74f, -.34f), V(.075f, .075f, .075f), 4, 7);
    for (int k = 0; k < 4; k++) {
        vec3 o = disc(2 * PI * k / 4);
        ball(o * .92f + V(0, .28f, .14f), V(.10f, .10f, .08f), 4, 7);
    }
    ball(V(0, .02f, -.24f), V(.06f, .09f, .05f), 4, 6);
    off();
    end(M_SHEPHERD);

    begin(M_SOWER); // a seed drill with an engine
    use(hull);
    lathe(V(0, 0, 0), V(0, 0, 1),
          { { -.92f, 0 },
            { -.88f, .12f },
            { -.70f, .27f },
            { -.42f, .39f },
            { -.38f, .43f },
            { .10f, .45f },
            { .14f, .41f },
            { .20f, .41f },
            { .24f, .43f },
            { .56f, .38f },
            { .72f, .28f },
            { .72f, .20f } },
          12);
    use(rust);
    lathe(V(0, 0, -.42f), V(0, 0, 1), { { 0, .39f }, { 0, .46f }, { .06f, .465f }, { .06f, .40f } }, 12);
    lathe(V(0, 0, .30f), V(0, 0, 1), { { 0, .40f }, { 0, .45f }, { .05f, .445f }, { .05f, .38f } }, 12);
    use(plate);
    slab({ { -.46f, .36f }, { -.24f, .56f }, { .22f, .58f }, { .46f, .38f } }, -.13f, .13f, .04f); // hopper lid
    use(brass);
    cyl(V(0, .56f, -.02f), V(0, .66f, -.02f), .07f, .07f, 7);
    cyl(V(-.14f, .66f, -.02f), V(.14f, .66f, -.02f), .022f, .022f, 5);
    for (int k = 0; k < 4; k++) {
        vec3 o = disc(2 * PI * k / 4 + .78f), w = cross(o, V(0, 0, 1)), z = V(0, 0, 1);
        use(rust);
        fin3(o * .38f + z * .28f, o * 1.00f + z * 1.02f, o * .26f + z * .68f, w, .02f);
        use(trim);
        fin3(o * .40f + z * .20f, o * 1.03f + z * .96f, o * .40f + z * .32f, w, .028f);
        bolt(o * .44f + z * -.18f, o, .035f);
        bolt(o * .44f + z * .04f, o, .035f);
    }
    for (int k = 0; k < 3; k++) { // three of its seeds, ready to drop
        float z = -.28f + k * .30f;
        use(trim);
        for (int s = -1; s <= 1; s += 2)
            tube({ V(s * .16f, -.36f, z), V(s * .19f, -.52f, z), V(s * .10f, -.68f, z) }, .025f, .018f, 4);
        use(V(.20f, .21f, .25f));
        ball(V(0, -.56f, z), V(.125f, .125f, .125f), 5, 8);
        use(brass);
        ring(V(0, -.575f, z), .135f, .03f, .03f, 8);
        on(V(1, .38f, .22f));
        ball(V(0, -.69f, z), V(.035f, .035f, .035f), 3, 5);
        off();
    }
    use(steel);
    for (int k = 0; k < 6; k++) { // grille over the intake
        vec3 o = disc(2 * PI * k / 6);
        cyl(o * .13f + V(0, 0, -.90f), o * .33f + V(0, 0, -.62f), .018f, .018f, 4, false);
    }
    on(lime);
    lathe(V(0, 0, .62f), V(0, 0, 1), { { 0, .20f }, { .16f, .16f }, { .22f, .08f }, { .24f, 0 } }, 9);
    for (int s = -1; s <= 1; s += 2) ball(V(s * .25f, .15f, -.66f), V(.055f, .055f, .055f), 4, 6);
    for (int k = 0; k < 4; k++) box(-.05f, .582f, -.16f + k * .09f, .05f, .592f, -.12f + k * .09f);
    off();
    end(M_SOWER);

    begin(M_MINE);
    use(V(.20f, .21f, .25f));
    ball(V(0, 0, 0), V(.42f, .42f, .42f), 7, 11);
    use(trim);
    ring(V(0, -.045f, 0), .455f, .06f, .09f, 12);
    {
        static const vec3 SP[14] = { { 1, 0, 0 },  { -1, 0, 0 },  { 0, 1, 0 },   { 0, -1, 0 },  { 0, 0, 1 },
                                     { 0, 0, -1 }, { 1, 1, 1 },   { -1, 1, 1 },  { 1, 1, -1 },  { -1, 1, -1 },
                                     { 1, -1, 1 }, { -1, -1, 1 }, { 1, -1, -1 }, { -1, -1, -1 } };
        for (int k = 0; k < 14; k++) {
            vec3 d = norm(SP[k]);
            float L = k < 6 ? .70f : .58f;
            use(brass);
            lathe(d * .36f, d, { { 0, .11f }, { .07f, .09f }, { .09f, .05f }, { L - .38f, .035f } }, 6);
            on(V(1, .38f, .22f));
            if (k < 6)
                ball(d * L, V(.06f, .06f, .06f), 4, 6);
            else
                lathe(d * (L - .02f), d, { { 0, .035f }, { .04f, 0 } }, 5);
            off();
        }
    }
    end(M_MINE);
}
