// models_world.h - scenery. Metres, right way up, standing on y = 0. Things that go on a wall have it at z = 0 and stick out to -z.
// White parts take the tint a thing is placed with; use(c, 1) and on(c, 1) make a colour that stays what it is.
#pragma once

inline void ModelBuilder::rock(int sd) { // unit radius at y=0 tapering to ~.17 at y=-1, in worn layers
    r = 771 + sd * 91;
    const int N = 15, K = 13;
    vec3 p[N + 1][K];
    float w[K], ph = rr(0, 6);
    for (int j = 0; j < K; j++) w[j] = rr(.88f, 1.05f);
    for (int i = 0; i <= N; i++) {
        float t = i / (float)N, shelf = (i % 3 == 0 ? 1.05f : i % 3 == 1 ? .97f : .91f) + .03f * sinf(i * 2.1f + ph);
        for (int j = 0; j < K; j++) {
            float a = 2 * PI * (j + .35f * (i & 1)) / K, q = lerpf(1, .17f, t) * (i == 0 ? 1.0f : w[j] * shelf * rr(.93f, 1.07f));
            p[i][j] = V(cosf(a) * q, -t + (i && i < N ? rr(-.018f, .018f) : 0), sinf(a) * q);
        }
    }
    for (int i = 0; i < N; i++)
        for (int j = 0; j < K; j++) {
            int k = (j + 1) % K;
            vec3 o = p[i][j] + p[i + 1][k];
            o.y = 0;
            tri(p[i][j], p[i][k], p[i + 1][j], o);
            tri(p[i][k], p[i + 1][k], p[i + 1][j], o);
        }
    for (int j = 0; j < K; j++) {
        int k = (j + 1) % K;
        tri(V(0, .02f, 0), p[0][j], p[0][k], V(0, 1, 0));
        tri(V(0, -1.05f, 0), p[N][j], p[N][k], V(0, -1, 0));
    }
}

inline void ModelBuilder::scenery() {
    const vec3 white = V(1, 1, 1), iron = V(.20f, .21f, .23f), dark = V(.10f, .10f, .12f), steel = V(.50f, .52f, .54f),
               cream = V(.88f, .83f, .72f), warm = V(1, .80f, .48f), wood = V(.42f, .30f, .21f), bark = V(.34f, .26f, .20f),
               concrete = V(.60f, .57f, .53f), brass = V(.72f, .55f, .28f), lit = V(.98f, .66f, .34f),
               glass = V(.20f, .28f, .33f);
    auto flat = [](float a) { return V(cosf(a), 0, sinf(a)); };
    auto word = [&](const char* s, vec3 at, float q) { // 3 by 5 letters on a wall that faces -z; at is their top left, q one dot
        static const struct {
            char c;
            u8 rows[5];
        } GL[7] = { { 'O', { 7, 5, 5, 5, 7 } }, { 'P', { 7, 5, 7, 4, 4 } }, { 'E', { 7, 4, 7, 4, 7 } },
                    { 'N', { 7, 5, 5, 5, 5 } }, { 'H', { 5, 5, 7, 5, 5 } }, { 'A', { 7, 5, 7, 5, 5 } },
                    { 'G', { 7, 4, 5, 5, 7 } } };
        for (; *s; s++, at.x -= 4 * q)
            for (int g = 0; g < 7; g++)
                if (GL[g].c == *s)
                    for (int y = 0; y < 5; y++)
                        for (int x = 0; x < 3; x++)
                            if (GL[g].rows[y] >> (2 - x) & 1) {
                                vec3 p = at - V(x * q, y * q, 0);
                                quad(p, p - V(q, 0, 0), p - V(q, q, 0), p - V(0, q, 0), V(0, 0, -1));
                            }
    };
    auto leaves = [&](vec3 c, float R, float sq, int n, float size) { // loose ones, so a crown has no hard outline
        for (int i = 0; i < n; i++) {
            float a = rr(0, 6.28f), y = rr(-.8f, 1), q = sqrtf(tmax(0.0f, 1 - y * y));
            vec3 o = V(cosf(a) * q, y * sq, sinf(a) * q), t = norm(V(-o.z + rr(-.5f, .5f), rr(-.6f, .6f), o.x + rr(-.5f, .5f)));
            vec3 p = c + o * (R * rr(.94f, 1.05f));
            tri(p - t * size, p + t * size, p + o * (size * rr(1.0f, 1.8f)) + V(0, -size * .4f, 0), o + V(0, .3f, 0));
        }
    };
    for (int i = 0; i < 2; i++) {
        begin(M_ROCK0 + i);
        use(white);
        rock(i);
        end(M_ROCK0 + i);
    }

    // --- things that grow. The F ones are the same trees with less in them, for when they are far off
    for (int i = 0; i < 2; i++) {
        vec3 a = i ? V(.50f, .52f, .22f) : V(.36f, .46f, .24f), b = i ? V(.60f, .55f, .24f) : V(.42f, .50f, .25f);
        begin(M_TREE0 + i);
        use(bark);
        tube({ V(0, -.7f, 0), V(.03f, .5f, .02f), V(.10f, 1.7f, 0), V(.12f, 2.9f, .03f) }, .27f, .15f, 7);
        for (int k = 0; k < 5; k++) { // roots
            vec3 o = flat(2 * PI * k / 5 + i);
            tube({ o * .10f + V(0, .45f, 0), o * .34f + V(0, .10f, 0), o * .66f + V(0, -.12f, 0) }, .11f, .03f, 4);
        }
        tube({ V(.1f, 1.9f, 0), V(.55f, 2.8f, .22f), V(1.05f, 3.9f, .45f) }, .11f, .04f, 5);
        tube({ V(.1f, 2.1f, 0), V(-.45f, 2.8f, -.25f), V(-.90f, 3.4f, -.5f) }, .10f, .04f, 5);
        tube({ V(.1f, 2.4f, 0), V(.0f, 3.1f, .5f), V(-.2f, 3.8f, .9f) }, .08f, .03f, 4);
        use(a);
        blob(V(.1f, 4.1f, 0), 1.60f, .85f, i * 3);
        use(b);
        blob(V(1.15f, 4.3f, .5f), 1.10f, .8f, i * 3 + 1);
        blob(V(-.95f, 3.55f, -.5f), 1.05f, .8f, i * 3 + 2);
        use(mix(a, b, .5f) * 1.10f);
        blob(V(-.35f, 4.9f, .55f), .85f, .8f, i * 3 + 40);
        blob(V(.35f, 4.75f, -.80f), .80f, .8f, i * 3 + 41);
        use(a * .84f);
        blob(V(-.30f, 3.5f, 1.05f), .80f, .8f, i * 3 + 42);
        blob(V(.85f, 3.4f, -.65f), .75f, .8f, i * 3 + 43);
        r = 4100 + i;
        use(a * 1.15f);
        leaves(V(.1f, 4.1f, 0), 1.62f, .85f, 34, .17f);
        use(b * 1.12f);
        leaves(V(1.15f, 4.3f, .5f), 1.10f, .8f, 22, .15f);
        leaves(V(-.95f, 3.55f, -.5f), 1.05f, .8f, 22, .15f);
        end(M_TREE0 + i);
        begin(M_TREE0F + i);
        use(bark);
        cyl(V(0, -.6f, 0), V(.1f, 2.9f, 0), .25f, .15f, 5, false);
        use(a);
        blob(V(.1f, 4.1f, 0), 1.75f, .85f, i * 3);
        use(b);
        blob(V(1.1f, 4.3f, .5f), 1.15f, .8f, i * 3 + 1);
        blob(V(-.9f, 3.5f, -.5f), 1.1f, .8f, i * 3 + 2);
        end(M_TREE0F + i);
    }
    begin(M_PINE);
    use(V(.34f, .25f, .20f));
    cyl(V(0, -.6f, 0), V(0, 2.2f, 0), .22f, .15f, 6, false);
    for (int k = 0; k < 4; k++) {
        vec3 o = flat(2 * PI * k / 4 + .4f);
        tube({ o * .08f + V(0, .35f, 0), o * .30f + V(0, .05f, 0), o * .52f + V(0, -.12f, 0) }, .09f, .03f, 4);
        cyl(o * .1f + V(0, .9f + k * .08f, 0), o * .62f + V(0, .78f + k * .10f, 0), .03f, .008f, 4, false);
    }
    r = 909;
    for (int i = 0; i < 6; i++) { // skirts with ragged hems
        const int K = 9;
        float s = 1.52f * (1 - i * .145f), y = 1.05f + i * .80f;
        vec3 tip = V(0, y + 1.45f - i * .03f, 0), p[K * 2];
        for (int j = 0; j < K * 2; j++) {
            float a = PI * j / K + i * .5f, q = s * ((j & 1) ? .72f : 1) * rr(.90f, 1.08f);
            p[j] = V(cosf(a) * q, y + ((j & 1) ? .26f : -.04f) + rr(-.05f, .05f), sinf(a) * q);
        }
        for (int j = 0; j < K * 2; j++) {
            vec3 a = p[j], b = p[(j + 1) % (K * 2)], o = a + b;
            use(V(.21f + i * .018f, .34f + i * .024f, .26f + i * .004f) * ((j & 2) ? 1.0f : 1.12f));
            o.y = tmax(.2f, o.y * .1f);
            tri(a, b, tip, o);
            use(V(.13f, .21f, .17f));
            tri(a, b, V(0, y + .35f, 0), V(0, -1, 0));
        }
    }
    end(M_PINE);
    begin(M_PINEF);
    use(V(.34f, .25f, .20f));
    cyl(V(0, -.6f, 0), V(0, 2, 0), .2f, .16f, 5, false);
    for (int i = 0; i < 4; i++) {
        float s = 1 - i * .2f;
        use(V(.22f + i * .02f, .35f + i * .03f, .27f));
        cyl(V(0, 1.1f + i * 1.2f, 0), V(0, 3.1f + i * 1.2f, 0), 1.45f * s, .05f, 7, true);
    }
    end(M_PINEF);
    begin(M_DEAD); // a tree that has stopped trying
    use(V(.46f, .41f, .37f));
    tube({ V(0, -.6f, 0), V(.05f, 1.1f, .04f), V(-.10f, 2.3f, .08f), V(.12f, 3.5f, -.05f), V(.05f, 4.6f, .1f) }, .26f, .04f, 6);
    r = 5150;
    for (int k = 0; k < 7; k++) {
        float a = k * 2.4f, y = 1.4f + k * .42f, L = 1.7f - k * .16f;
        vec3 o = flat(a), b = V(0, y, 0), m = b + o * (L * .5f) + V(0, L * .22f, 0),
             e = b + o * L + V(rr(-.2f, .2f), L * rr(.35f, .7f), rr(-.2f, .2f));
        tube({ b, m, e }, .075f, .018f, 4);
        tube({ m, m + flat(a + .9f) * (L * .35f) + V(0, L * .3f, 0) }, .03f, .03f, 3);
        tube({ mix(m, e, .5f), mix(m, e, .5f) + flat(a - 1.0f) * (L * .3f) + V(0, L * .12f, 0) }, .022f, .022f, 3);
    }
    for (int k = 0; k < 4; k++) {
        vec3 o = flat(2 * PI * k / 4);
        tube({ o * .10f + V(0, .4f, 0), o * .38f + V(0, .05f, 0), o * .7f + V(0, -.15f, 0) }, .10f, .03f, 4);
    }
    end(M_DEAD);
    begin(M_BUSH);
    use(V(.33f, .43f, .22f));
    blob(V(0, .38f, 0), .62f, .75f, 60);
    use(V(.41f, .50f, .25f));
    blob(V(.52f, .30f, .16f), .44f, .8f, 61);
    blob(V(-.42f, .28f, .28f), .42f, .8f, 62);
    r = 62;
    use(V(.48f, .56f, .28f));
    leaves(V(0, .40f, 0), .64f, .75f, 22, .10f);
    leaves(V(.52f, .30f, .16f), .45f, .8f, 12, .09f);
    end(M_BUSH);
    begin(M_TUFT);
    r = 63;
    for (int k = 0; k < 13; k++) {
        float a = rr(0, 6.28f), q = rr(0, .26f), h = rr(.26f, .62f);
        vec3 b = flat(a) * q, t = flat(a + 1.4f) * .035f, e = b + flat(a) * rr(.05f, .26f) + V(0, h, 0);
        use(mix(V(.42f, .50f, .22f), V(.66f, .60f, .30f), rr(0, 1)));
        tri(b - t - V(0, .1f, 0), b + t - V(0, .1f, 0), e, V(0, 1, 0) + flat(a) * .6f);
    }
    end(M_TUFT);
    begin(M_FLOWER);
    r = 64;
    for (int k = 0; k < 8; k++) {
        float a = rr(0, 6.28f), q = rr(.05f, .42f), h = rr(.22f, .48f);
        vec3 b = flat(a) * q, t = flat(a + 1.5f) * .02f, e = b + flat(a) * .05f + V(0, h, 0);
        use(V(.38f, .50f, .24f), 1);
        tri(b - t - V(0, .1f, 0), b + t - V(0, .1f, 0), e, V(0, 1, 0) + flat(a));
        tri(b, b + flat(a + 2) * .14f + V(0, .10f, 0), b + flat(a + 2.6f) * .10f + V(0, .05f, 0), V(0, 1, 0));
        use(white);
        for (int j = 0; j < 4; j++) {
            vec3 u = flat(a + j * PI / 2), w = flat(a + j * PI / 2 + .8f);
            tri(e, e + u * .085f + V(0, .025f, 0), e + w * .06f + V(0, .02f, 0), V(0, 1, 0));
        }
        use(V(.95f, .78f, .30f), 1);
        tri(e + V(.02f, .02f, 0), e + V(-.015f, .02f, .02f), e + V(-.015f, .02f, -.02f), V(0, 1, 0));
    }
    end(M_FLOWER);
    begin(M_STONE);
    use(white);
    blob(V(0, .18f, 0), .52f, .62f, 65);
    use(V(.90f, .90f, .90f));
    blob(V(.55f, .08f, .25f), .26f, .7f, 66);
    blob(V(-.38f, .05f, .46f), .19f, .7f, 67);
    end(M_STONE);
    begin(M_STUMP);
    use(bark);
    lathe(V(0, -.2f, 0), V(0, 1, 0), { { 0, .52f }, { .30f, .37f }, { .66f, .33f } }, 9);
    for (int k = 0; k < 5; k++) {
        vec3 o = flat(2 * PI * k / 5 + .3f);
        tube({ o * .30f + V(0, .22f, 0), o * .58f + V(0, .04f, 0), o * .86f + V(0, -.1f, 0) }, .11f, .03f, 4);
    }
    use(V(.70f, .55f, .38f));
    lathe(V(0, .455f, 0), V(0, 1, 0), { { 0, .33f }, { .008f, 0 } }, 9);
    use(V(.52f, .38f, .26f));
    hoop(V(0, .46f, 0), V(0, 1, 0), .20f, .012f, 9, 3);
    hoop(V(0, .46f, 0), V(0, 1, 0), .10f, .012f, 7, 3);
    use(bark);
    tube({ V(-.9f, .14f, 1.0f), V(.3f, .16f, .85f), V(1.5f, .13f, 1.05f) }, .17f, .13f, 7);
    tube({ V(.4f, .2f, .85f), V(.65f, .55f, .7f) }, .05f, .05f, 4);
    end(M_STUMP);
    begin(M_VINE); // hangs down from y = 0, one long: stretched to fit
    r = 68;
    for (int k = 0; k < 6; k++) {
        float a = rr(0, 6.28f), q = rr(.05f, .55f), L = rr(.45f, 1.0f);
        vec3 b = flat(a) * q;
        use(V(.30f, .32f, .18f));
        vec3 pv = b + V(0, .05f, 0);
        for (int j = 1; j <= 4; j++) {
            vec3 nx = b + V(rr(-.10f, .10f), -L * j / 4, rr(-.10f, .10f)), t = V(.018f, 0, 0), z = V(0, 0, .018f);
            quad(pv - t, pv + t, nx + t, nx - t, V(0, 0, 1));
            quad(pv - z, pv + z, nx + z, nx - z, V(1, 0, 0));
            use(mix(V(.34f, .44f, .22f), V(.52f, .54f, .26f), rr(0, 1)));
            for (int m = 0; m < 3; m++) {
                vec3 c = mix(pv, nx, m / 3.0f), o = flat(rr(0, 6.28f)), s = V(-o.z, 0, o.x) * .07f;
                tri(c, c + o * .13f + s - V(0, .012f, 0), c + o * .15f - s - V(0, .030f, 0), V(0, 1, 0) + o * .5f);
            }
            use(V(.30f, .32f, .18f));
            pv = nx;
        }
    }
    end(M_VINE);
    begin(M_ROOTS); // the underside of an island: y = 0 is inside the rock
    use(V(.38f, .29f, .23f));
    r = 69;
    for (int k = 0; k < 7; k++) {
        float a = 2 * PI * k / 7 + rr(-.3f, .3f), L = rr(.5f, 1.0f);
        vec3 o = flat(a), t = flat(a + 1.57f);
        tube({ o * .10f + V(0, .10f, 0), o * .26f + V(0, -L * .3f, 0) + t * rr(-.1f, .1f),
               o * .20f + V(0, -L * .65f, 0) + t * rr(-.16f, .16f), o * .32f + V(0, -L, 0) + t * rr(-.2f, .2f) },
             .045f, .008f, 4);
        tube({ o * .24f + V(0, -L * .3f, 0), o * .46f + V(0, -L * .52f, 0) }, .018f, .018f, 3);
    }
    end(M_ROOTS);
    begin(M_SHROOM); // only where the sun does not
    for (int k = 0; k < 4; k++) {
        float a = k * 1.9f, h = 1.25f - k * .26f, q = .62f - k * .11f;
        vec3 b = flat(a) * (k ? .75f : 0);
        use(V(.66f, .58f, .60f), 1);
        tube({ b - V(0, .2f, 0), b + V(.04f, h * .5f, 0), b + V(0, h, 0) }, .11f - k * .015f, .07f - k * .01f, 6);
        use(V(.46f, .30f, .40f), 1);
        lathe(b + V(0, h, 0), V(0, 1, 0), { { -.12f * q, q }, { .10f * q, q * .92f }, { .40f * q, q * .58f }, { .55f * q, 0 } },
              9);
        on(V(.95f, .56f, .70f), 1);
        for (int j = 0; j < 5; j++) {
            vec3 o = flat(j * 1.3f + k);
            bolt(b + o * (q * .58f) + V(0, h + .38f * q, 0), o + V(0, .8f, 0), .09f * q);
        }
        lathe(b + V(0, h - .10f * q, 0), V(0, 1, 0), { { .10f * q, .07f }, { 0, q * .92f } }, 9);
        off();
    }
    end(M_SHROOM);

    // --- roofs, roads
    begin(M_ROOF); // white = tiles. It hangs point down, so this one is modelled as it hangs
    use(white);
    {
        vec3 a = V(-1, 0, -1), b = V(1, 0, -1), c = V(1, 0, 1), d = V(-1, 0, 1), e = V(0, -1, -1), f = V(0, -1, 1);
        quad(a, d, f, e, V(-1, -.6f, 0));
        quad(b, c, f, e, V(1, -.6f, 0));
        quad(a, b, c, d, V(0, 1, 0));
        use(cream * .85f, 1); // gable ends, with a round window
        tri(a, b, e, V(0, 0, -1));
        tri(d, c, f, V(0, 0, 1));
        for (int s = -1; s <= 1; s += 2) {
            use(wood, 1);
            lathe(V(0, -.36f, s * 1.0f), V(0, 0, (float)s), { { 0, .17f }, { .02f, .17f }, { .02f, .12f }, { .004f, .12f } }, 8);
            use(glass, 1);
            lathe(V(0, -.36f, s * 1.0f), V(0, 0, (float)s), { { .004f, .12f }, { .004f, 0 } }, 8);
        }
        for (int s = -1; s <= 1; s += 2) { // rows of tiles, each lapping over the next
            for (int k = 0; k < 6; k++) {
                float t0 = k / 6.0f, t1 = (k + 1) / 6.0f;
                use(white * ((k & 1) ? .90f : 1.04f));
                vec3 p0 = V(s * (1 - t0), -t0, 0), p1 = V(s * (1 - t1), -t1, 0), n = V(s * .024f, -.024f, 0);
                quad(p0 + V(0, 0, -1.02f) + n * 1.6f, p0 + V(0, 0, 1.02f) + n * 1.6f, p1 + V(0, 0, 1.02f) + n * .3f,
                     p1 + V(0, 0, -1.02f) + n * .3f, n);
                quad(p0 + V(0, 0, -1.02f), p0 + V(0, 0, 1.02f), p0 + V(0, 0, 1.02f) + n * 1.6f, p0 + V(0, 0, -1.02f) + n * 1.6f,
                     V((float)s, .8f, 0));
            }
            use(wood, 1); // barge boards
            for (int g = -1; g <= 1; g += 2) {
                vec3 h[8] = { V(s * 1.03f, .02f, g * 1.0f),   V(s * .93f, .02f, g * 1.0f), V(s * .93f, .02f, g * 1.035f),
                              V(s * 1.03f, .02f, g * 1.035f), V(0, -1.035f, g * 1.0f),     V(0, -.92f, g * 1.0f),
                              V(0, -.92f, g * 1.035f),        V(0, -1.035f, g * 1.035f) };
                hex(h);
            }
        }
        use(white * .72f);
        box(-.05f, -1.05f, -1.03f, .05f, -.985f, 1.03f);
    }
    end(M_ROOF);
    auto wheels = [&](float x, float z0, float z1, float R) {
        for (int k = 0; k < 4; k++) {
            float sx = k & 1 ? 1.0f : -1.0f, z = k & 2 ? z1 : z0;
            use(V(.12f, .12f, .13f), 1);
            lathe(V(sx * (x - .20f), R, z), V(sx, 0, 0),
                  { { 0, R * .9f }, { .03f, R }, { .19f, R }, { .22f, R * .88f }, { .20f, R * .62f } }, 11);
            use(V(.66f, .66f, .64f), 1);
            lathe(V(sx * (x - .20f), R, z), V(sx, 0, 0),
                  { { .20f, R * .62f }, { .17f, R * .30f }, { .22f, R * .20f }, { .22f, 0 } }, 8);
        }
    };
    begin(M_CAR); // front is -z
    use(white);
    slab({ { -2.06f, .34f },
           { -2.12f, .60f },
           { -2.02f, .80f },
           { -.95f, .95f },
           { 1.55f, .97f },
           { 2.08f, .86f },
           { 2.12f, .50f },
           { 2.02f, .34f } },
         -.90f, .90f, .09f);
    slab({ { -.92f, .92f }, { -.30f, 1.46f }, { .20f, 1.52f }, { .85f, 1.48f }, { 1.58f, .94f } }, -.76f, .76f, .11f);
    use(glass, 1);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { -.62f, .98f }, { -.24f, 1.38f }, { .22f, 1.42f }, { .22f, .98f } }, s > 0 ? .74f : -.775f, s > 0 ? .775f : -.74f,
             .01f);
        slab({ { .32f, .98f }, { .32f, 1.42f }, { .78f, 1.39f }, { 1.26f, .98f } }, s > 0 ? .74f : -.775f, s > 0 ? .775f : -.74f,
             .01f);
        use(iron, 1);
        box(s * .905f - .006f, .42f, -.70f, s * .905f + .006f, .93f, -.68f);
        box(s * .905f - .006f, .42f, .26f, s * .905f + .006f, .95f, .28f);
        box(s * .90f - .02f, .42f, -.98f, s * .90f + .02f, .50f, .98f);
        use(steel, 1);
        box(s * .915f - .015f, .80f, .06f, s * .915f + .015f, .83f, .20f);
        use(white);
        taper(V(s * .98f, .98f, -.55f), .08f, .05f, V(s * .99f, 1.12f, -.52f), .09f, .05f);
        cyl(V(s * .84f, 1.0f, -.54f), V(s * .95f, 1.04f, -.54f), .02f, .02f, 4, false);
        use(glass, 1);
    }
    quad(V(-.58f, 1.0f, -.86f), V(.58f, 1.0f, -.86f), V(.52f, 1.42f, -.365f), V(-.52f, 1.42f, -.365f), V(0, .6f, -1));
    quad(V(-.58f, 1.02f, 1.50f), V(.58f, 1.02f, 1.50f), V(.52f, 1.42f, .955f), V(-.52f, 1.42f, .955f), V(0, .6f, 1));
    use(iron, 1); // grille, bumpers, plate
    box(-.42f, .52f, -2.13f, .42f, .68f, -2.05f);
    use(steel, 1);
    for (int k = 0; k < 3; k++) box(-.40f, .545f + k * .045f, -2.145f, .40f, .560f + k * .045f, -2.12f);
    slab({ { -2.20f, .38f }, { -2.20f, .48f }, { -2.08f, .50f }, { -2.08f, .36f } }, -.88f, .88f, .02f);
    slab({ { 2.20f, .38f }, { 2.20f, .48f }, { 2.08f, .50f }, { 2.08f, .36f } }, -.88f, .88f, .02f);
    use(cream, 1);
    box(-.22f, .58f, 2.10f, .22f, .69f, 2.13f);
    use(V(.62f, .14f, .12f), 1);
    for (int s = -1; s <= 1; s += 2) box(s * .70f - .14f, .62f, 2.07f, s * .70f + .14f, .76f, 2.125f);
    on(V(1, .92f, .70f), 1);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .66f, .64f, -2.06f), V(0, 0, -1), { { 0, .12f }, { .05f, .11f }, { .07f, 0 } }, 8);
    off();
    wheels(.93f, -1.32f, 1.32f, .34f);
    end(M_CAR);
    begin(M_VAN);
    use(white);
    slab({ { -2.45f, .36f },
           { -2.55f, .90f },
           { -2.35f, 1.12f },
           { -1.75f, 1.95f },
           { -1.30f, 2.12f },
           { 2.45f, 2.12f },
           { 2.52f, .36f } },
         -.98f, .98f, .10f);
    use(cream, 1);
    for (int s = -1; s <= 1; s += 2) {
        slab({ { -.70f, .80f }, { -.70f, 1.75f }, { 2.25f, 1.75f }, { 2.25f, .80f } }, s > 0 ? .97f : -.995f,
             s > 0 ? .995f : -.97f, .006f);
        use(glass, 1);
        slab({ { -2.02f, 1.16f }, { -1.62f, 1.80f }, { -.95f, 1.86f }, { -.95f, 1.16f } }, s > 0 ? .96f : -.995f,
             s > 0 ? .995f : -.96f, .008f);
        use(V(.80f, .42f, .24f), 1);
        slab({ { -.30f, 1.05f }, { .10f, 1.52f }, { 1.90f, 1.52f }, { 1.50f, 1.05f } }, s > 0 ? .99f : -1.002f,
             s > 0 ? 1.002f : -.99f, .002f);
        use(iron, 1);
        box(s * .99f - .012f, .42f, -.86f, s * .99f + .012f, 1.95f, -.83f);
        box(s * .96f - .04f, .38f, -1.1f, s * .96f + .04f, .48f, 1.1f);
        cyl(V(s * .95f, 1.30f, -2.02f), V(s * 1.14f, 1.34f, -2.06f), .02f, .02f, 4, false);
        box(s * 1.14f - .05f, 1.22f, -2.10f, s * 1.14f + .05f, 1.50f, -2.04f);
        cyl(V(s * .62f, 2.20f, -.9f), V(s * .62f, 2.20f, 2.2f), .025f, .025f, 5);
        use(cream, 1);
    }
    use(iron, 1);
    for (int k = 0; k < 4; k++) box(-.64f, 2.18f, -.6f + k * .85f, .64f, 2.22f, -.55f + k * .85f);
    use(wood, 1);
    box(-.30f, 2.22f, -.7f, .02f, 2.28f, 2.1f);
    use(V(.70f, .36f, .26f), 1);
    cyl(V(.35f, 2.33f, -.3f), V(.35f, 2.33f, 1.6f), .12f, .12f, 7);
    use(glass, 1);
    quad(V(-.80f, 1.20f, -2.32f), V(.80f, 1.20f, -2.32f), V(.74f, 1.86f, -1.845f), V(-.74f, 1.86f, -1.845f), V(0, .6f, -1));
    use(iron, 1);
    box(-.55f, .62f, -2.56f, .55f, .86f, -2.46f);
    box(-.99f, .34f, -2.62f, .99f, .50f, -2.44f);
    box(-.99f, .34f, 2.46f, .99f, .50f, 2.60f);
    box(-.012f, .55f, 2.50f, .012f, 2.0f, 2.535f);
    on(V(1, .92f, .70f), 1);
    for (int s = -1; s <= 1; s += 2) box(s * .74f - .13f, .68f, -2.575f, s * .74f + .13f, .86f, -2.50f);
    off();
    wheels(.99f, -1.62f, 1.60f, .38f);
    end(M_VAN);
    begin(M_LAMP); // the lamp is at (0, 4.3, -1): Land puts the light there
    use(V(.24f, .27f, .28f));
    lathe(V(0, -.4f, 0), V(0, 1, 0),
          { { 0, .24f },
            { .50f, .22f },
            { .56f, .15f },
            { .95f, .12f },
            { 1.0f, .15f },
            { 1.06f, .15f },
            { 1.10f, .085f },
            { 4.4f, .06f },
            { 4.44f, .10f },
            { 4.52f, .10f },
            { 4.56f, .05f },
            { 4.95f, .035f },
            { 5.05f, .06f },
            { 5.12f, 0 } },
          7);
    tube({ V(0, 4.0f, 0), V(0, 4.42f, -.22f), V(0, 4.66f, -.56f), V(0, 4.66f, -.92f), V(0, 4.56f, -1.0f) }, .04f, .03f, 5);
    hoop(V(0, 4.32f, -.38f), V(1, 0, 0), .13f, .016f, 8, 3);
    cyl(V(-.32f, 3.55f, 0), V(.32f, 3.55f, 0), .022f, .022f, 4);
    lathe(V(0, 4.60f, -1.0f), V(0, -1, 0),
          { { 0, 0 }, { .02f, .10f }, { .12f, .27f }, { .17f, .29f }, { .17f, .22f }, { .10f, .15f } }, 8);
    use(brass);
    hoop(V(0, .30f, 0), V(0, 1, 0), .125f, .02f, 7, 3);
    on(V(1, .82f, .50f));
    lathe(V(0, 4.50f, -1.0f), V(0, -1, 0), { { .02f, .17f }, { .16f, .15f }, { .25f, .07f }, { .27f, 0 } }, 7);
    off();
    end(M_LAMP);
    begin(M_BENCH);
    use(iron, 1);
    for (int s = -1; s <= 1; s += 2) {
        tube({ V(s * .72f, 0, -.24f), V(s * .72f, .42f, -.20f), V(s * .72f, .44f, .18f), V(s * .72f, .92f, .32f) }, .028f, .028f,
             4);
        cyl(V(s * .72f, .42f, .16f), V(s * .72f, 0, .26f), .028f, .028f, 4);
        tube({ V(s * .72f, .42f, -.18f), V(s * .72f, .64f, -.20f), V(s * .72f, .66f, .22f) }, .02f, .02f, 4);
    }
    use(white);
    for (int k = 0; k < 4; k++) box(-.90f, .43f, -.24f + k * .115f, .90f, .47f, -.15f + k * .115f);
    for (int k = 0; k < 3; k++) box(-.90f, .56f + k * .13f, .19f + k * .04f, .90f, .66f + k * .13f, .225f + k * .04f);
    end(M_BENCH);
    begin(M_BIN);
    use(white);
    lathe(V(0, 0, 0), V(0, 1, 0),
          { { 0, .24f }, { .06f, .28f }, { .72f, .31f }, { .74f, .34f }, { .80f, .34f }, { .82f, .27f }, { .60f, .25f } }, 9);
    use(dark, 1);
    lathe(V(0, .62f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .25f } }, 9);
    use(steel, 1);
    for (int k = 0; k < 9; k++) {
        vec3 o = flat(2 * PI * (k + .5f) / 9);
        cyl(o * .285f + V(0, .08f, 0), o * .305f + V(0, .70f, 0), .014f, .014f, 3, false);
    }
    use(cream, 1);
    blob(V(.05f, .72f, .03f), .17f, .7f, 5);
    use(V(.80f, .42f, .30f), 1);
    box(-.14f, .72f, -.10f, -.04f, .92f, .0f);
    end(M_BIN);
    begin(M_HYDRANT);
    use(white);
    lathe(V(0, 0, 0), V(0, 1, 0),
          { { 0, .20f },
            { .07f, .20f },
            { .09f, .13f },
            { .50f, .12f },
            { .52f, .16f },
            { .58f, .16f },
            { .66f, .11f },
            { .72f, .05f },
            { .78f, .05f },
            { .78f, 0 } },
          9);
    use(steel, 1);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .10f, .38f, 0), V((float)s, 0, 0),
              { { 0, .06f }, { .08f, .06f }, { .08f, .08f }, { .12f, .08f }, { .12f, 0 } }, 7);
    lathe(V(0, .34f, -.10f), V(0, 0, -1), { { 0, .08f }, { .08f, .08f }, { .08f, .10f }, { .13f, .10f }, { .13f, 0 } }, 7);
    end(M_HYDRANT);
    begin(M_POST); // a letter box
    use(white);
    lathe(V(0, 0, 0), V(0, 1, 0),
          { { 0, .28f },
            { .10f, .28f },
            { .12f, .24f },
            { 1.20f, .24f },
            { 1.22f, .28f },
            { 1.30f, .28f },
            { 1.42f, .16f },
            { 1.45f, 0 } },
          10);
    use(dark, 1);
    box(-.13f, 1.04f, -.262f, .13f, 1.09f, -.20f);
    use(cream, 1);
    box(-.10f, .74f, -.252f, .10f, .94f, -.21f);
    end(M_POST);
    begin(M_SIGNPOST);
    use(steel, 1);
    cyl(V(0, -.3f, 0), V(0, 2.7f, 0), .035f, .035f, 5);
    use(white);
    lathe(V(0, 2.30f, -.04f), V(0, 0, -1), { { 0, 0 }, { 0, .36f }, { .025f, .36f }, { .025f, 0 } }, 8, PI / 8);
    use(cream, 1);
    lathe(V(0, 2.30f, -.066f), V(0, 0, -1), { { 0, .32f }, { .004f, .29f }, { 0, .27f } }, 8, PI / 8);
    box(-.20f, 2.26f, -.072f, .20f, 2.34f, -.064f);
    use(white * .8f);
    vec3 sg[8] = { V(-.42f, 1.66f, -.05f), V(.34f, 1.66f, -.05f), V(.34f, 1.66f, -.02f), V(-.42f, 1.66f, -.02f),
                   V(-.42f, 1.86f, -.05f), V(.34f, 1.86f, -.05f), V(.34f, 1.86f, -.02f), V(-.42f, 1.86f, -.02f) };
    hex(sg);
    use(cream, 1);
    for (int k = 0; k < 4; k++) box(-.36f + k * .17f, 1.73f, -.056f, -.25f + k * .17f, 1.79f, -.048f);
    end(M_SIGNPOST);
    begin(M_FENCE); // 2.4 m of pickets along x
    use(white);
    for (int k = 0; k < 9; k++) {
        float x = -1.12f + k * .28f, h = .92f + ((k * 7) % 4) * .02f;
        box(x - .055f, -.25f, -.02f, x + .055f, h, .02f);
        taper(V(x, h, 0), .055f, .02f, V(x, h + .10f, 0), .004f, .02f);
    }
    use(V(.86f, .86f, .86f));
    box(-1.22f, .24f, .02f, 1.22f, .33f, .055f);
    box(-1.22f, .68f, .02f, 1.22f, .77f, .055f);
    box(-1.25f, -.3f, .0f, -1.15f, 1.0f, .11f);
    end(M_FENCE);
    begin(M_CRATE);
    for (int k = 0; k < 3; k++) {
        float x = k == 1 ? 1.05f : k == 2 ? .42f : 0, y = k == 2 ? .92f : 0, z = k == 1 ? .15f : 0, q = k == 0 ? .46f : .40f;
        use(V(.62f, .46f, .30f));
        box(x - q + .03f, y + .03f, z - q + .03f, x + q - .03f, y + 2 * q - .03f, z + q - .03f);
        use(V(.74f, .57f, .38f));
        for (int s = -1; s <= 1; s += 2)
            for (int t = -1; t <= 1; t += 2) {
                box(x + s * (q - .05f) - .05f, y, z + t * (q - .05f) - .05f, x + s * (q - .05f) + .05f, y + 2 * q,
                    z + t * (q - .05f) + .05f);
                box(x - q + .1f, y + (s > 0 ? 2 * q - .1f : 0), z + t * (q - .04f) - .035f, x + q - .1f,
                    y + (s > 0 ? 2 * q : .1f), z + t * (q - .04f) + .035f);
                box(x + t * (q - .04f) - .035f, y + (s > 0 ? 2 * q - .1f : 0), z - q + .1f, x + t * (q - .04f) + .035f,
                    y + (s > 0 ? 2 * q : .1f), z + q - .1f);
            }
    }
    end(M_CRATE);
    begin(M_DRUMS);
    for (int k = 0; k < 4; k++) {
        static const float DX[4] = { 0, .66f, .30f, 1.30f }, DZ[4] = { 0, .06f, .60f, .5f };
        vec3 b = V(DX[k], 0, DZ[k]);
        use(k == 2 ? V(.84f, .55f, .24f) : k == 1 ? V(.70f, .72f, .74f) : white, k == 2 ? 1.0f : 0);
        if (k < 3)
            lathe(b, V(0, 1, 0),
                  { { 0, 0 },
                    { 0, .29f },
                    { .28f, .29f },
                    { .30f, .315f },
                    { .33f, .29f },
                    { .58f, .29f },
                    { .60f, .315f },
                    { .63f, .29f },
                    { .90f, .29f },
                    { .90f, .26f },
                    { .87f, .25f },
                    { .87f, 0 } },
                  10);
        else
            lathe(b + V(-.35f, .30f, 0), V(1, 0, .3f),
                  { { 0, 0 },
                    { 0, .29f },
                    { .28f, .29f },
                    { .30f, .315f },
                    { .33f, .29f },
                    { .58f, .29f },
                    { .60f, .315f },
                    { .63f, .29f },
                    { .90f, .29f },
                    { .90f, 0 } },
                  10);
    }
    end(M_DRUMS);

    // --- what people hang on their houses
    begin(M_DOOR); // white = the door itself
    use(cream * .9f, 1);
    box(-.78f, -.6f, -.16f, -.60f, 2.42f, .1f);
    box(.60f, -.6f, -.16f, .78f, 2.42f, .1f);
    box(-.90f, 2.36f, -.24f, .90f, 2.58f, .1f);
    use(white);
    box(-.60f, -.5f, -.06f, .60f, 2.36f, .05f);
    use(white * .78f);
    for (int s = -1; s <= 1; s += 2) {
        box(s * .28f - .20f, .25f, -.085f, s * .28f + .20f, .95f, -.055f);
        box(s * .28f - .20f, 1.08f, -.085f, s * .28f + .20f, 1.62f, -.055f);
    }
    use(brass, 1);
    ball(V(.48f, 1.02f, -.12f), V(.05f, .05f, .05f), 4, 6);
    box(-.16f, 1.0f, -.092f, .16f, 1.04f, -.080f);
    on(lit, 1);
    box(-.50f, 1.78f, -.075f, .50f, 2.20f, -.055f);
    off();
    use(iron, 1);
    box(-.02f, 1.76f, -.085f, .02f, 2.22f, -.06f);
    use(concrete, 1);
    box(-1.0f, -.7f, -.75f, 1.0f, .0f, .1f);
    box(-1.15f, -.7f, -1.10f, 1.15f, -.16f, .1f);
    use(iron, 1); // a little roof on brackets, and a lantern
    slab({ { .0f, 2.98f }, { -.95f, 2.66f }, { -.95f, 2.72f }, { .0f, 3.08f } }, -1.05f, 1.05f, .01f);
    for (int s = -1; s <= 1; s += 2)
        tube({ V(s * .92f, 2.10f, -.02f), V(s * .92f, 2.42f, -.45f), V(s * .92f, 2.72f, -.75f) }, .03f, .025f, 4);
    cyl(V(1.02f, 1.98f, 0), V(1.02f, 2.02f, -.16f), .015f, .015f, 4, false);
    on(warm, 1);
    lathe(V(1.02f, 1.98f, -.18f), V(0, -1, 0), { { 0, .04f }, { .05f, .08f }, { .20f, .06f }, { .20f, 0 } }, 6);
    off();
    end(M_DOOR);
    begin(M_SHOP); // 4.4 m of shop. white = the awning's stripes
    use(iron, 1);
    box(-2.2f, -.6f, -.14f, 2.2f, .55f, .1f);
    for (int k = 0; k < 5; k++) box(-2.2f + k * 1.075f, .5f, -.14f, -2.1f + k * 1.075f, 2.75f, .1f);
    box(-2.2f, 2.05f, -.12f, 2.2f, 2.13f, .1f);
    on(lit, 1);
    box(-2.1f, .55f, -.06f, 2.1f, 2.75f, .02f);
    off();
    use(V(.38f, .26f, .20f), 1); // what is in the window
    for (int k = 0; k < 9; k++) {
        float x = -1.95f + k * .47f, h = .22f + ((k * 5) % 4) * .13f;
        if (k & 1)
            lathe(V(x, .55f, -.09f), V(0, 1, 0), { { 0, .11f }, { h * .6f, .13f }, { h, .06f }, { h + .06f, .05f } }, 6);
        else
            box(x - .13f, .55f, -.13f, x + .13f, .55f + h, -.065f);
    }
    use(white * .55f); // the board over it
    box(-2.3f, 2.75f, -.24f, 2.3f, 3.35f, .1f);
    on(V(1, .90f, .68f), 1);
    word("OPEN", V(.68f, 3.27f, -.27f), .088f);
    off();
    for (int k = 0; k < 10; k++) { // awning
        float x0 = -2.2f + k * .44f, x1 = x0 + .44f;
        use((k & 1) ? cream : white, (k & 1) ? 1.0f : 0);
        quad(V(x0, 2.72f, -.22f), V(x1, 2.72f, -.22f), V(x1, 2.20f, -1.35f), V(x0, 2.20f, -1.35f), V(0, 1, -.4f));
        quad(V(x0, 2.69f, -.22f), V(x1, 2.69f, -.22f), V(x1, 2.17f, -1.35f), V(x0, 2.17f, -1.35f), V(0, -1, .4f));
        tri(V(x0, 2.20f, -1.35f), V(x1, 2.20f, -1.35f), V((x0 + x1) * .5f, 1.92f, -1.36f), V(0, 0, -1));
    }
    use(iron, 1);
    for (int s = -1; s <= 1; s += 2) cyl(V(s * 2.16f, 1.75f, -.1f), V(s * 2.16f, 2.18f, -1.33f), .022f, .022f, 4, false);
    end(M_SHOP);
    begin(M_BALCONY); // white = the slab
    use(white * .9f);
    slab({ { 0, -.16f }, { 0, .02f }, { -1.0f, .02f }, { -1.0f, -.08f } }, -1.10f, 1.10f, .02f);
    for (int s = -1; s <= 1; s += 2)
        slab({ { .0f, -.62f }, { .0f, -.10f }, { -.62f, -.10f }, { -.18f, -.32f } }, s * .80f - .06f, s * .80f + .06f, .01f);
    use(iron, 1);
    box(-1.08f, .94f, -.99f, 1.08f, .99f, -.94f);
    for (int s = -1; s <= 1; s += 2) box(s * 1.055f - .025f, .94f, -.99f, s * 1.055f + .025f, .99f, 0);
    for (int k = 0; k < 11; k++) box(-1.07f + k * .211f, .02f, -.975f, -1.045f + k * .211f, .94f, -.955f);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++) box(s * 1.055f - .012f, .02f, -.75f + k * .22f, s * 1.055f + .012f, .94f, -.728f + k * .22f);
    use(V(.66f, .38f, .28f), 1);
    lathe(V(-.74f, .02f, -.62f), V(0, 1, 0), { { 0, .12f }, { .28f, .18f }, { .32f, .19f }, { .32f, 0 } }, 7);
    use(V(.38f, .50f, .25f), 1);
    blob(V(-.74f, .60f, -.62f), .27f, 1.1f, 71);
    r = 71;
    leaves(V(-.74f, .60f, -.62f), .27f, 1.1f, 10, .08f);
    use(wood, 1); // a chair nobody sits on
    box(.30f, .40f, -.62f, .72f, .44f, -.22f);
    box(.30f, .44f, -.25f, .72f, .88f, -.21f);
    for (int k = 0; k < 4; k++)
        box(.31f + (k & 1) * .37f, .02f, -.61f + (k >> 1) * .36f, .34f + (k & 1) * .37f, .40f, -.58f + (k >> 1) * .36f);
    end(M_BALCONY);
    begin(M_AC);
    use(V(.80f, .79f, .75f));
    slab({ { -.08f, 0 }, { -.08f, .62f }, { -.50f, .62f }, { -.50f, 0 } }, -.46f, .46f, .03f);
    use(dark, 1);
    lathe(V(-.12f, .31f, -.502f), V(0, 0, -1), { { 0, .25f }, { .004f, .25f }, { .004f, 0 } }, 10);
    use(steel, 1);
    for (int k = 0; k < 3; k++) hoop(V(-.12f, .31f, -.515f), V(0, 0, 1), .08f + k * .08f, .008f, 10, 3);
    for (int k = 0; k < 6; k++) box(.20f, .10f + k * .075f, -.515f, .40f, .13f + k * .075f, -.50f);
    use(iron, 1);
    for (int s = -1; s <= 1; s += 2)
        tube({ V(s * .34f, -.40f, 0), V(s * .34f, -.04f, -.46f), V(s * .34f, -.04f, 0) }, .022f, .022f, 4);
    use(cream * .8f, 1);
    tube({ V(.46f, .12f, -.20f), V(.58f, .06f, -.12f), V(.58f, -.55f, -.05f) }, .025f, .025f, 4);
    end(M_AC);
    begin(M_PIPE); // y = 0 down to -1, stretched to fit
    use(white);
    cyl(V(0, 0, -.13f), V(0, -1, -.13f), .075f, .075f, 6);
    use(V(.70f, .70f, .70f));
    for (int k = 0; k < 7; k++) {
        float y = -.06f - k * .145f;
        lathe(V(0, y, -.13f), V(0, -1, 0), { { 0, .075f }, { 0, .105f }, { .008f, .105f }, { .008f, .075f } }, 6);
        box(-.03f, y - .007f, -.10f, .03f, y - .001f, .02f);
    }
    end(M_PIPE);
    begin(M_ESCAPE); // one floor of a fire escape, 3.4 m
    use(white);
    box(-1.5f, -.05f, -1.15f, 1.5f, .0f, -1.09f);
    box(-1.5f, -.05f, -.10f, 1.5f, .0f, -.04f);
    for (int k = 0; k < 9; k++) box(-1.5f + k * .355f, -.045f, -1.1f, -1.34f + k * .355f, -.015f, -.05f);
    box(-1.5f, .95f, -1.14f, 1.5f, .99f, -1.10f);
    box(-1.5f, .50f, -1.13f, 1.5f, .53f, -1.11f);
    for (int s = -1; s <= 1; s += 2) {
        box(s * 1.48f - .02f, .95f, -1.14f, s * 1.48f + .02f, .99f, 0);
        box(s * 1.48f - .02f, .50f, -1.13f, s * 1.48f + .02f, .53f, 0);
        tube({ V(s * 1.3f, -.75f, 0), V(s * 1.3f, -.05f, -.85f) }, .03f, .03f, 4);
    }
    for (int k = 0; k < 6; k++) box(-1.5f + k * .592f, .0f, -1.14f, -1.46f + k * .592f, .95f, -1.10f);
    for (int s = 0; s < 2; s++) { // the stairs up to the next one
        vec3 a = V(-1.2f, 0, -.30f - s * .55f), b = V(1.0f, 3.4f, -.30f - s * .55f), t = V(.05f, -.035f, 0), z = V(0, 0, .018f);
        vec3 h[8] = { a - t - z, a + t - z, a + t + z, a - t + z, b - t - z, b + t - z, b + t + z, b - t + z };
        hex(h);
    }
    for (int k = 1; k < 10; k++) {
        float t = k / 10.0f;
        box(-1.2f + 2.2f * t - .12f, 3.4f * t - .015f, -.86f, -1.2f + 2.2f * t + .10f, 3.4f * t + .015f, -.29f);
    }
    end(M_ESCAPE);
    begin(M_PLANTER); // a box under a window. white = the flowers
    use(V(.50f, .34f, .24f), 1);
    slab({ { 0, 0 }, { 0, .28f }, { -.34f, .28f }, { -.28f, 0 } }, -.80f, .80f, .02f);
    r = 73;
    for (int k = 0; k < 5; k++) {
        use(V(.36f, .48f, .24f) * rr(.9f, 1.15f), 1);
        blob(V(-.62f + k * .31f, .34f, -.17f), .19f, .8f, 74 + k);
    }
    for (int k = 0; k < 16; k++) {
        vec3 c = V(rr(-.74f, .74f), rr(.34f, .54f), rr(-.36f, -.06f)), o = flat(rr(0, 6.28f)) * .06f, t = V(-o.z, 0, o.x);
        use(white * rr(.85f, 1));
        quad(c - o, c - t, c + o, c + t, V(0, 1, -.5f));
    }
    use(V(.36f, .48f, .24f), 1);
    for (int k = 0; k < 7; k++) {
        float x = rr(-.7f, .7f), q = rr(.2f, .5f);
        tri(V(x - .05f, .26f, -.33f), V(x + .05f, .26f, -.33f), V(x + rr(-.05f, .05f), .26f - q, -.36f), V(0, 0, -1));
    }
    end(M_PLANTER);
    begin(M_TANK);
    use(iron, 1);
    for (int k = 0; k < 4; k++) {
        vec3 a = flat(PI / 4 + k * PI / 2), b = flat(PI / 4 + (k + 1) * PI / 2);
        cyl(a * 1.10f - V(0, .3f, 0), a * .95f + V(0, 1.5f, 0), .06f, .06f, 4);
        cyl(a * 1.06f + V(0, .15f, 0), b * .97f + V(0, 1.35f, 0), .025f, .025f, 3, false);
        cyl(b * 1.06f + V(0, .15f, 0), a * .97f + V(0, 1.35f, 0), .025f, .025f, 3, false);
    }
    lathe(V(0, 1.45f, 0), V(0, 1, 0), { { 0, 0 }, { 0, 1.30f }, { .10f, 1.30f }, { .10f, 0 } }, 12);
    for (int j = 0; j < 14; j++) { // staves
        float a = 2 * PI * j / 14, b = 2 * PI * (j + 1) / 14;
        use(white * ((j % 3) ? 1 : .86f));
        quad(flat(a) * 1.18f + V(0, 1.55f, 0), flat(b) * 1.18f + V(0, 1.55f, 0), flat(b) * 1.12f + V(0, 3.6f, 0),
             flat(a) * 1.12f + V(0, 3.6f, 0), flat((a + b) / 2));
    }
    use(iron, 1);
    for (int k = 0; k < 4; k++) hoop(V(0, 1.72f + k * .56f, 0), V(0, 1, 0), 1.17f - k * .015f, .025f, 14, 3);
    use(white * .72f);
    lathe(V(0, 3.55f, 0), V(0, 1, 0),
          { { 0, 1.10f }, { 0, 1.32f }, { .10f, 1.28f }, { .85f, .10f }, { .95f, .10f }, { 1.0f, 0 } }, 14);
    use(steel, 1);
    for (int s = -1; s <= 1; s += 2) cyl(V(s * .18f, .0f, -1.22f), V(s * .18f, 3.7f, -1.22f), .018f, .018f, 3, false);
    for (int k = 0; k < 11; k++) box(-.18f, .20f + k * .32f, -1.235f, .18f, .23f + k * .32f, -1.205f);
    cyl(V(.5f, -.2f, .3f), V(.5f, 1.5f, .3f), .08f, .08f, 6, false);
    end(M_TANK);
    begin(M_DISH);
    use(iron, 1);
    cyl(V(0, -.2f, 0), V(0, .72f, 0), .04f, .04f, 5);
    box(-.22f, -.1f, -.22f, .22f, .03f, .22f);
    use(white);
    {
        vec3 d = norm(V(0, .62f, -1)), c = V(0, .85f, -.05f);
        lathe(c, d,
              { { -.02f, 0 },
                { .02f, .22f },
                { .12f, .42f },
                { .22f, .55f },
                { .24f, .55f },
                { .15f, .42f },
                { .05f, .22f },
                { .02f, 0 } },
              11);
        use(steel, 1);
        for (int k = 0; k < 3; k++) {
            vec3 u = norm(cross(d, V(1, 0, 0))), w = cross(d, u);
            cyl(c + d * .22f + (u * cosf(k * 2.09f) + w * sinf(k * 2.09f)) * .52f, c + d * .62f, .012f, .012f, 3, false);
        }
        use(V(.70f, .36f, .26f), 1);
        lathe(c + d * .56f, d, { { 0, 0 }, { 0, .06f }, { .10f, .05f }, { .10f, 0 } }, 6);
    }
    end(M_DISH);
    begin(M_VENT); // a box with louvres, and the turbine next to it
    use(white * .9f);
    slab({ { -.7f, -.3f }, { -.7f, .95f }, { .7f, .95f }, { .7f, -.3f } }, -1.0f, .5f, .04f);
    use(iron, 1);
    for (int k = 0; k < 5; k++) {
        box(-.86f, .16f + k * .15f, -.75f, .36f, .22f + k * .15f, -.70f);
        box(-1.04f, .16f + k * .15f, -.55f, -.99f, .22f + k * .15f, .55f);
    }
    lathe(V(-.25f, .95f, 0), V(0, 1, 0), { { 0, .48f }, { .10f, .48f }, { .10f, .40f }, { .02f, .40f }, { .02f, 0 } }, 10);
    use(steel, 1);
    for (int k = 0; k < 4; k++) {
        vec3 o = flat(k * PI / 2 + .3f), t = V(-o.z, 0, o.x);
        quad(V(-.25f, 1.02f, 0) + o * .05f - t * .05f, V(-.25f, 1.02f, 0) + o * .05f + t * .05f,
             V(-.25f, 1.0f, 0) + o * .38f + t * .14f, V(-.25f, 1.04f, 0) + o * .38f - t * .04f, V(0, 1, 0));
    }
    lathe(V(1.0f, -.2f, .2f), V(0, 1, 0),
          { { 0, .16f }, { .75f, .16f }, { .78f, .24f }, { 1.0f, .30f }, { 1.2f, .24f }, { 1.26f, 0 } }, 9);
    tube({ V(.4f, .2f, -.4f), V(.85f, .2f, -.4f), V(.90f, -.25f, -.4f) }, .09f, .09f, 6);
    end(M_VENT);
    begin(M_CHIMNEY); // white = bricks
    use(white);
    box(-.38f, -1.6f, -.30f, .38f, 1.05f, .30f);
    use(white * .82f);
    for (int k = 0; k < 6; k++) box(-.39f, -.60f + k * .28f, -.31f, .39f, -.57f + k * .28f, .31f);
    use(concrete, 1);
    box(-.46f, 1.05f, -.38f, .46f, 1.18f, .38f);
    use(V(.72f, .42f, .30f), 1);
    for (int s = -1; s <= 1; s += 2)
        lathe(V(s * .19f, 1.18f, 0), V(0, 1, 0),
              { { 0, .14f }, { .36f, .11f }, { .38f, .14f }, { .44f, .14f }, { .44f, .08f }, { .2f, 0 } }, 7);
    end(M_CHIMNEY);
    begin(M_BILL); // white = the picture's colour
    use(iron, 1);
    for (int s = -1; s <= 1; s += 2) {
        box(s * 1.8f - .06f, -1.9f, -.16f, s * 1.8f + .06f, 1.7f, .02f);
        cyl(V(s * 1.8f, -1.3f, 0), V(s * 1.8f, -1.62f, -.95f), .03f, .03f, 4, false);
    }
    box(-2.6f, -1.5f, -.32f, 2.6f, 1.5f, -.12f);
    box(-2.6f, -1.70f, -.98f, 2.6f, -1.65f, -.25f);
    box(-2.6f, -1.15f, -.98f, 2.6f, -1.12f, -.95f);
    for (int k = 0; k < 7; k++) box(-2.6f + k * .86f, -1.67f, -.98f, -2.57f + k * .86f, -1.13f, -.95f);
    glow = true; // the picture: a sun, hills, and a word
    use(white * .42f);
    box(-2.5f, -1.4f, -.335f, 2.5f, 1.4f, -.32f);
    use(white * .92f);
    lathe(V(1.25f, .45f, -.336f), V(0, 0, -1), { { 0, .72f }, { .006f, .70f }, { .006f, 0 } }, 12);
    use(white * .62f);
    tri(V(-2.5f, -1.4f, -.340f), V(1.4f, -1.4f, -.340f), V(-.9f, .15f, -.340f), V(0, 0, -1));
    use(white * .75f);
    tri(V(-.4f, -1.4f, -.344f), V(2.5f, -1.4f, -.344f), V(1.3f, -.35f, -.344f), V(0, 0, -1));
    use(V(1, .95f, .82f), 1);
    word("HANG", V(.35f, 1.18f, -.36f), .15f);
    word("ON", V(.35f, .28f, -.36f), .15f);
    off();
    use(steel, 1);
    for (int k = 0; k < 4; k++)
        tube({ V(-1.95f + k * 1.3f, 1.5f, -.22f), V(-1.95f + k * 1.3f, 1.80f, -.60f), V(-1.95f + k * 1.3f, 1.70f, -.85f) }, .02f,
             .02f, 3);
    end(M_BILL);
    begin(M_WALK); // the railing posts and the truss of a catwalk: one long in x, stretched to fit (30 m is about right)
    use(V(.40f, .34f, .30f));
    for (int s = -1; s <= 1; s += 2) {
        for (int k = 0; k <= 16; k++) {
            float x = -.5f + k / 16.0f;
            box(x - .0014f, .20f, s * 1.45f - .04f, x + .0014f, .92f, s * 1.45f + .04f);
        }
        box(-.5f, .53f, s * 1.45f - .025f, .5f, .58f, s * 1.45f + .025f);
        box(-.5f, .25f, s * 1.47f - .012f, .5f, .40f, s * 1.47f + .012f);
        box(-.5f, -.78f, s * 1.0f - .05f, .5f, -.68f, s * 1.0f + .05f);
        for (int k = 0; k < 16; k++) {
            float x0 = -.5f + k / 16.0f, x1 = x0 + 1 / 16.0f, y0 = (k & 1) ? -.70f : -.25f, y1 = (k & 1) ? -.25f : -.70f,
                  w = .0016f;
            vec3 h[8] = { V(x0 - w, y0, s * 1.0f - .035f), V(x0 + w, y0, s * 1.0f - .035f), V(x0 + w, y0, s * 1.0f + .035f),
                          V(x0 - w, y0, s * 1.0f + .035f), V(x1 - w, y1, s * 1.0f - .035f), V(x1 + w, y1, s * 1.0f - .035f),
                          V(x1 + w, y1, s * 1.0f + .035f), V(x1 - w, y1, s * 1.0f + .035f) };
            hex(h);
        }
    }
    for (int k = 0; k <= 8; k++) box(-.5f + k / 8.0f - .0016f, -.76f, -1.0f, -.5f + k / 8.0f + .0016f, -.69f, 1.0f);
    end(M_WALK);
    // strung between two walls: from the origin to z = -1, stretched to fit, sagging in metres
    auto wire = [&](float sag, vec3 c) {
        use(c, 1);
        const int N = 12;
        auto at = [=](float t) { return V(0, -4 * sag * t * (1 - t), -t); }; // ggscapes: by value. The game kept a reference to sag, gone by the time it is used
        for (int k = 0; k < N; k++) {
            vec3 a = at(k / (float)N), b = at((k + 1) / (float)N), x = V(.022f, 0, 0), y = V(0, .022f, 0);
            quad(a - x, a + x, b + x, b - x, V(0, 1, 0));
            quad(a - y, a + y, b + y, b - y, V(1, 0, 0));
        }
        return at;
    };
    begin(M_WIRE);
    wire(1.1f, dark);
    wire(1.7f, dark);
    end(M_WIRE);
    begin(M_LANTERNS); // white = the light
    {
        auto at = wire(1.6f, dark);
        const float Q = 1 / 20.0f;
        for (int k = 0; k < 9; k++) {
            vec3 c = at((k + .5f) / 9) - V(0, .30f, 0);
            use(dark, 1);
            box(c.x - .06f, c.y + .15f, c.z - .06f * Q, c.x + .06f, c.y + .30f, c.z + .06f * Q);
            glow = true;
            use(white * ((k & 1) ? 1.0f : .86f));
            ball(c, V(.16f, .19f, .16f * Q), 4, 7);
            off();
        }
    }
    end(M_LANTERNS);
    begin(M_LAUNDRY);
    {
        auto at = wire(.8f, cream * .7f);
        static const vec3 CL[6] = { { .88f, .86f, .80f }, { .72f, .34f, .28f }, { .34f, .48f, .58f },
                                    { .90f, .72f, .38f }, { .58f, .62f, .50f }, { .80f, .60f, .60f } };
        r = 77;
        for (int k = 0; k < 10; k++) {
            float t = .08f + k * .088f, w = rr(.028f, .036f), h = rr(.6f, 1.25f), o = rr(-.16f, .16f);
            vec3 a = at(t - w), b = at(t + w), d = V(o, -h, 0), m = V(o * .3f, -h * .5f, 0);
            use(CL[(k * 5) % 6], 1);
            quad(a, b, b + m, a + m, V(1, 0, 0));
            quad(a + m, b + m, b + d, a + d, V(1, .3f, 0));
            if (k % 3 == 0) { // sleeves
                tri(a, a + V(.02f, -.1f, w * .8f), a + V(.02f, -.42f, w * .7f), V(1, 0, 0));
                tri(b, b + V(.02f, -.1f, -w * .8f), b + V(.02f, -.42f, -w * .7f), V(1, 0, 0));
            }
        }
    }
    end(M_LAUNDRY);

    // --- the works
    begin(M_STACK);
    use(white);
    lathe(V(0, 0, 0), V(0, -1, 0), { { 0, 1 }, { 1, .8f } }, 16);
    for (int i = 0; i < 9; i++) { // courses
        float y = .06f + i * .105f, q = lerpf(1, .8f, y);
        use(white * ((i & 1) ? .88f : .94f));
        lathe(V(0, -y, 0), V(0, -1, 0), { { 0, q + .002f }, { 0, q + .018f }, { .008f, q + .018f }, { .008f, q } }, 16);
    }
    use(V(.35f, .33f, .33f), 1);
    for (int i = 0; i < 4; i++) {
        float y = .2f + i * .24f, q = lerpf(1, .8f, y);
        lathe(V(0, -y, 0), V(0, -1, 0), { { 0, q }, { 0, q + .06f }, { .018f, q + .06f }, { .018f, q } }, 16);
    }
    for (int s = -1; s <= 1; s += 2) { // a ladder all the way
        vec3 h[8] = { V(s * .16f - .015f, 0, -1.10f), V(s * .16f + .015f, 0, -1.10f), V(s * .16f + .015f, 0, -1.07f),
                      V(s * .16f - .015f, 0, -1.07f), V(s * .16f - .015f, -1, -.90f), V(s * .16f + .015f, -1, -.90f),
                      V(s * .16f + .015f, -1, -.87f), V(s * .16f - .015f, -1, -.87f) };
        hex(h);
    }
    for (int k = 0; k < 30; k++) {
        float t = (k + .5f) / 30, z = -1.085f + .2f * t;
        box(-.16f, -t - .0016f, z - .015f, .16f, -t + .0016f, z + .015f);
    }
    use(V(.80f, .30f, .22f), 1); // painted at the end, so nobody flies into it
    lathe(V(0, 0, 0), V(0, -1, 0), { { .90f, .823f }, { .90f, .828f }, { .945f, .819f }, { .945f, .812f } }, 16);
    use(cream, 1);
    lathe(V(0, 0, 0), V(0, -1, 0), { { .945f, .812f }, { .945f, .819f }, { .985f, .811f }, { .985f, .803f } }, 16);
    use(V(.22f, .20f, .20f), 1);
    lathe(V(0, 0, 0), V(0, -1, 0),
          { { .985f, .80f }, { .985f, .86f }, { 1.004f, .86f }, { 1.004f, .68f }, { .97f, .66f }, { .97f, 0 } }, 16);
    end(M_STACK);
    begin(M_CRANE); // 26 m of mast, 24 m of arm toward -z
    use(white);
    {
        auto lattice = [&](vec3 a, vec3 b, vec3 u, vec3 w, float h, int n) { // four corners and zigzags between them
            for (int k = 0; k < 4; k++) {
                vec3 o = u * (k & 1 ? h : -h) + w * (k & 2 ? h : -h);
                cyl(a + o, b + o, .07f, .07f, 4, false);
            }
            for (int i = 0; i < n; i++) {
                vec3 p = mix(a, b, i / (float)n), q = mix(a, b, (i + 1) / (float)n);
                float s = (i & 1) ? 1.0f : -1.0f;
                for (int g = -1; g <= 1; g += 2) {
                    cyl(p + u * (h * s) + w * (h * g), q - u * (h * s) + w * (h * g), .035f, .035f, 3, false);
                    cyl(p + w * (h * s) + u * (h * g), q - w * (h * s) + u * (h * g), .035f, .035f, 3, false);
                }
            }
        };
        lattice(V(0, -2, 0), V(0, 24.5f, 0), V(1, 0, 0), V(0, 0, 1), .60f, 15);
        lattice(V(0, 24.7f, 9), V(0, 24.7f, -20), V(1, 0, 0), V(0, 1, 0), .45f, 17);
        use(iron, 1);
        cyl(V(0, 25, 0), V(0, 28.5f, 0), .16f, .08f, 5);
        cyl(V(0, 28.4f, 0), V(0, 25.1f, -15), .035f, .035f, 3, false);
        cyl(V(0, 28.4f, 0), V(0, 25.1f, 8), .035f, .035f, 3, false);
        use(concrete, 1);
        box(-.9f, 22.7f, 6.8f, .9f, 24.6f, 8.8f);
        box(-1.4f, -2, -1.4f, 1.4f, .5f, 1.4f);
        use(cream, 1); // the cab
        slab({ { -2.0f, 22.6f }, { -2.2f, 23.4f }, { -2.0f, 24.3f }, { -.6f, 24.3f }, { -.6f, 22.6f } }, .5f, 1.9f, .08f);
        use(glass, 1);
        box(.62f, 23.0f, -2.24f, 1.78f, 24.0f, -2.08f);
        use(iron, 1);
        box(-.35f, 23.9f, -13.4f, .35f, 24.3f, -12.6f);
    }
    end(M_CRANE);
    begin(M_HOOKLINE); // what a crane lets down: gravity is the other way up from the crane, so it is its own thing
    use(iron, 1);
    box(-.02f, -7, -.02f, .02f, 0, .02f);
    use(V(.86f, .58f, .22f), 1);
    slab({ { -.18f, -7.7f }, { -.18f, -7.0f }, { .18f, -7.0f }, { .18f, -7.7f } }, -.22f, .22f, .04f);
    use(iron, 1);
    hoop(V(0, -8.0f, 0), V(1, 0, 0), .24f, .06f, 8, 5, 1.2f, .75f);
    end(M_HOOKLINE);

    begin(M_FALL);
    use(white);
    cyl(V(0, 0, 0), V(0, 1, 0), 2.3f, 1, 9, false);
    end(M_FALL);
}
