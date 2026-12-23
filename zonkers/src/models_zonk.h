// models_zonk.h - everything that goes zonkers, plus weapons, passives and pickups. Meters, facing -z, standing on y = 0 unless
// noted. Nothing here has fingers: household things have feet, casters, claws and wings, and gnomes keep their sleeves behind them.
#pragma once

inline void ModelBuilder::eye(vec3 c, float R, vec3 look, float lid, float angry, vec3 skin) {
    Xf keep = X;
    X = mul(keep, xfLook(c, yawOf(look), pitchOf(look)));
    int sh = shine;
    shine = 40;
    use(V(.97f, .95f, .88f), 1);
    egg(V(0, 0, 0), V(R, R, R), 7, 12);
    use(V(.06f, .05f, .08f), 1);
    egg(V(0, 0, -R * .60f), V(R * .50f, R * .50f, R * .47f), 6, 10);
    on(V(1, 1, 1), 1);
    egg(V(R * .17f, R * .13f, -R * .99f), V(R * .13f, R * .13f, R * .09f), 4, 6);
    off();
    if (lid > 0) { // a shell over the top, tipped back so that it hangs just over the pupil, and rolled for the mood
        use(skin, 1);
        Xf q = X;
        X = xfLook(V(0, 0, 0), 0, .36f);
        X.x = rotAxis(X.x, V(0, 0, 1), angry);
        X.y = rotAxis(X.y, V(0, 0, 1), angry);
        X.z = rotAxis(X.z, V(0, 0, 1), angry);
        X = mul(q, X);
        egg(V(0, 0, 0), V(R, R, R) * 1.10f, 6, 12, 0, lid);
    }
    X = keep;
    shine = sh;
}

inline void ModelBuilder::arch(bool top) { // half a set of teeth. The hinge is the origin, the bite is at y = 0
    float s = top ? 1.0f : -1.0f;
    const vec3 gum = V(.86f, .24f, .30f), deep = V(.52f, .10f, .18f), ivory = V(.97f, .93f, .80f);
    std::vector<vec3> path;
    auto along = [&](float t) { // 0..1 round the horseshoe
        const float S = .34f, R = .36f, A = PI * R, L = 2 * S + A;
        float d = t * L;
        if (d < S) return V(-R, 0, -d);
        if (d > S + A) return V(R, 0, -(L - d));
        float a = (d - S) / R;
        return V(-cosf(a) * R, 0, -S - sinf(a) * R);
    };
    shine = 40;
    use(gum, 1);
    for (int i = 0; i <= 22; i++) path.push_back(along(i / 22.0f) + V(0, s * .19f, 0));
    sweep(path, .115f, .115f, 9, 1);
    use(deep, 1);
    egg(V(0, s * .19f, -.34f), V(.35f, .13f, .37f), 8, 14);
    use(ivory, 1);
    for (int i = 0; i < 12; i++) {
        float t = (i + .5f) / 12;
        vec3 p = along(t), d = norm(along(t + .02f) - along(t - .02f));
        bool molar = i < 3 || i > 8;
        Xf keep = X;
        X = mul(X, xfLook(p + V(0, s * .058f, 0), yawOf(d) + PI / 2, 0));
        rbox(V(0, 0, 0), V(molar ? .066f : .060f, .070f + (molar ? 0 : .006f), molar ? .062f : .042f), .026f, top ? 1.10f : .90f);
        X = keep;
    }
    if (top) {
        for (int e = -1; e <= 1; e += 2) eye(V(e * .165f, .36f, -.44f), .135f, V(e * .10f, .02f, -1), .52f, e * -.30f, gum * .82f);
    } else {
        use(V(.93f, .42f, .50f), 1);
        egg(V(0, -.075f, -.36f), V(.17f, .05f, .30f), 6, 12);
        use(V(.30f, .32f, .38f), 1); // the clockwork underneath
        shine = 80;
        rbox(V(0, -.27f, -.20f), V(.20f, .05f, .20f), .03f);
    }
}

inline void ModelBuilder::gnome(bool mad) {
    const vec3 skin = V(.93f, .66f, .52f), coat = V(.18f, .34f, .62f), red = V(.80f, .13f, .12f), white = V(.94f, .92f, .88f),
               boot = V(.16f, .11f, .10f);
    shine = 40;
    use(boot, 1);
    for (int s = -1; s <= 1; s += 2) {
        egg(V(s * .115f, .065f, -.07f), V(.095f, .075f, .155f));
        turn(V(s * .115f, .05f, 0), V(0, 1, 0), { { 0, .08f }, { .14f, .085f }, { .16f, .095f }, { .19f, .085f } }, 10);
    }
    use(coat, 1);
    turn(V(0, .19f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .20f }, { .02f, .265f }, { .16f, .255f }, { .30f, .215f }, { .42f, .14f }, { .46f, .06f } }, 16, true);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .17f, .56f, .01f), V(s * .27f, .44f, .06f), V(s * .22f, .34f, .18f), V(s * .06f, .33f, .27f) }, .062f, .075f, 9);
    use(white, 1); // the cuffs, tucked into each other behind the back
    sweep({ V(-.075f, .33f, .275f), V(.075f, .33f, .275f) }, .080f, .080f, 9);
    use(boot, 1);
    turn(V(0, .33f, 0), V(0, 1, 0), { { 0, .262f }, { .005f, .272f }, { .06f, .262f }, { .065f, .245f } }, 16);
    shine = 80;
    use(V(.90f, .70f, .28f), 1);
    rbox(V(0, .362f, -.268f), V(.055f, .042f, .012f), .01f);
    shine = 0;
    use(skin, 1);
    egg(V(0, .70f, 0), V(.165f, .155f, .155f), 8, 14);
    use(mad ? V(.90f, .36f, .28f) : V(.93f, .50f, .42f), 1);
    egg(V(0, .685f, -.165f), V(.052f, .046f, .050f));
    use(white, 1);
    turn(V(0, .645f, -.045f), norm(V(0, -1, -.12f)), { { -.02f, .10f }, { .02f, .150f }, { .10f, .148f }, { .22f, .09f }, { .31f, .035f }, { .37f, 0 } }, 14, true);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .148f, .76f, -.03f), V(s * .150f, .68f, -.05f), V(s * .120f, .60f, -.08f) }, .022f, .050f, 7); // sideburns
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .015f, .645f, -.185f), V(s * .075f, .630f, -.185f), V(s * .135f, .650f, -.150f) }, .032f, .014f, 7);
    if (mad) {
        use(V(.14f, .03f, .05f), 1);
        egg(V(0, .575f, -.175f), V(.085f, .055f, .04f), 6, 12);
        use(white, 1);
        for (int k = 0; k < 5; k++)
            for (int u = -1; u <= 1; u += 2) {
                float x = -.052f + k * .026f, y = .575f + u * (.050f - fabsf(x) * .35f);
                turn(V(x, y, -.212f), V(0, (float)-u, 0), { { 0, .013f }, { .036f, 0 } }, 5);
            }
        on(V(1, .22f, .10f), 1);
        for (int s = -1; s <= 1; s += 2) egg(V(s * .062f, .735f, -.135f), V(.032f, .026f, .025f), 6, 8);
        off();
        use(white * .9f, 1);
        for (int s = -1; s <= 1; s += 2) sweep({ V(s * .025f, .755f, -.160f), V(s * .110f, .800f, -.125f) }, .020f, .012f, 6);
    } else {
        for (int s = -1; s <= 1; s += 2) eye(V(s * .062f, .735f, -.128f), .034f, V(0, 0, -1), 0, 0, skin);
        use(white * .9f, 1);
        for (int s = -1; s <= 1; s += 2) sweep({ V(s * .030f, .785f, -.150f), V(s * .100f, .785f, -.130f) }, .016f, .011f, 6);
    }
    use(red, 1);
    sweep({ V(0, .79f, .01f), V(0, .92f, .015f), V(.01f, 1.06f, .03f), V(.03f, 1.20f, .07f), V(.06f, 1.30f, .13f) }, .175f, .018f, 14);
    use(red * .8f, 1);
    torus(V(0, .795f, .005f), V(0, 1, 0), .165f, .028f, 18, 7);
}

inline void ModelBuilder::zonkers() {
    const vec3 chrome = V(.74f, .77f, .82f), black = V(.09f, .09f, .11f), cream = V(.94f, .89f, .76f), white = V(.95f, .95f, .93f),
               red = V(.86f, .15f, .14f), orange = V(1.0f, .38f, .07f), brass = V(.88f, .66f, .26f), hot = V(1.0f, .48f, .12f),
               wood = V(.46f, .25f, .14f), ink = V(.05f, .05f, .07f);

    begin(Z_TEETH_TOP);
    arch(true);
    end(Z_TEETH_TOP);
    begin(Z_TEETH_LOW);
    arch(false);
    end(Z_TEETH_LOW);
    begin(Z_SHOE); // the ankle is the origin
    shine = 40;
    use(V(.95f, .74f, .18f), 1);
    egg(V(0, -.02f, -.09f), V(.098f, .080f, .165f), 8, 12);
    use(white, 1);
    rbox(V(0, -.085f, -.07f), V(.108f, .022f, .175f), .02f);
    egg(V(0, -.035f, -.205f), V(.080f, .058f, .070f), 6, 10);
    use(V(.80f, .30f, .20f), 1);
    turn(V(0, .02f, 0), V(0, 1, 0), { { 0, .055f }, { .03f, .062f }, { .06f, .05f }, { .24f, .036f }, { .24f, 0 } }, 9);
    end(Z_SHOE);
    begin(Z_KEY); // winds round +z
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, 0), V(0, 0, 1), { { 0, .035f }, { .16f, .035f }, { .16f, 0 } }, 9);
    for (int s = -1; s <= 1; s += 2) torus(V(s * .105f, 0, .20f), V(0, 0, 1), .085f, .028f, 14, 6);
    egg(V(0, 0, .20f), V(.05f, .05f, .035f), 6, 8);
    end(Z_KEY);
    begin(Z_CROWN); // one unit across the band
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, .46f }, { 0, .52f }, { .05f, .50f }, { .22f, .50f }, { .26f, .53f }, { .26f, .47f }, { 0, .46f } }, 24);
    for (int k = 0; k < 8; k++) {
        float a = 2 * PI * k / 8;
        vec3 o = V(cosf(a), 0, sinf(a)), t = V(-o.z, 0, o.x);
        use(brass, 1);
        shine = 80;
        fin3(o * .50f + t * .17f + V(0, .24f, 0), o * .58f + V(0, .62f, 0), o * .50f - t * .17f + V(0, .24f, 0), o, .02f);
        egg(o * .58f + V(0, .64f, 0), V(.045f, .045f, .045f), 6, 8);
        shine = 40;
        use(k & 1 ? V(.16f, .50f, .86f) : red, 1);
        egg(o * .515f + V(0, .13f, 0), V(.05f, .05f, .05f), 6, 8);
    }
    end(Z_CROWN);

    begin(Z_TOASTER);
    shine = 40;
    use(black, 1);
    rbox(V(0, .10f, 0), V(.47f, .06f, .29f), .05f);
    for (int k = 0; k < 4; k++) egg(V((k & 1 ? 1 : -1) * .36f, .04f, (k & 2 ? 1 : -1) * .19f), V(.06f, .045f, .06f), 6, 9);
    shine = 80;
    use(chrome, 1);
    rbox(V(0, .39f, 0), V(.44f, .255f, .26f), .13f);
    shine = 0;
    use(ink, 1);
    for (int s = -1; s <= 1; s += 2) rbox(V(0, .640f, s * .085f), V(.30f, .012f, .036f), .01f);
    on(hot, 1);
    for (int s = -1; s <= 1; s += 2) box(-.28f, .649f, s * .085f - .008f, .28f, .655f, s * .085f + .008f);
    off();
    shine = 40;
    use(black, 1);
    rbox(V(.452f, .40f, 0), V(.012f, .14f, .025f), .01f);
    rbox(V(.49f, .47f, 0), V(.045f, .028f, .07f), .02f);
    use(red, 1);
    turn(V(.44f, .24f, .0f), V(1, 0, 0), { { 0, .05f }, { .035f, .045f }, { .035f, 0 } }, 12);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .165f, .475f, -.245f), .092f, V(s * .06f, 0, -1), .50f, s * -.38f, V(.52f, .55f, .60f));
    use(ink, 1);
    rbox(V(0, .285f, -.258f), V(.225f, .062f, .016f), .015f);
    on(hot, 1);
    for (int k = 0; k < 3; k++) box(-.20f, .242f + k * .036f, -.282f, .20f, .256f + k * .036f, -.272f);
    off();
    use(white, 1);
    for (int k = 0; k < 6; k++) turn(V(-.175f + k * .07f, .342f, -.272f), V(0, -1, -.1f), { { 0, .028f }, { .062f, 0 } }, 6);
    use(black, 1);
    sweep({ V(-.2f, .14f, .27f), V(-.24f, .05f, .42f), V(-.05f, .03f, .60f), V(.18f, .035f, .66f), V(.30f, .04f, .80f) }, .02f, .02f, 6);
    rbox(V(.32f, .045f, .85f), V(.045f, .03f, .05f), .018f);
    end(Z_TOASTER);
    begin(Z_TOAST);
    {
        std::vector<P2> o = { { -.17f, -.19f }, { .17f, -.19f }, { .18f, .04f }, { .21f, .10f }, { .19f, .18f }, { .10f, .215f }, { -.10f, .215f }, { -.19f, .18f }, { -.21f, .10f }, { -.18f, .04f } }, in;
        for (P2 q : o) in.push_back({ q.a * .84f, q.b * .84f });
        use(V(.50f, .27f, .10f), 1);
        plate(o, -.035f, .035f);
        use(V(.93f, .70f, .38f), 1);
        plate(in, -.042f, .042f);
        use(V(.30f, .15f, .06f), 1); // burnt on: a frown
        for (int s = -1; s <= 1; s += 2) {
            box(s * .07f - .02f, .05f, -.047f, s * .07f + .02f, .10f, .047f);
            box(s * .06f - .025f, -.09f, -.047f, s * .06f + .025f, -.065f, .047f);
        }
        box(-.045f, -.07f, -.047f, .045f, -.045f, .047f);
    }
    end(Z_TOAST);

    begin(Z_BOOK);
    shine = 0;
    use(V(.42f, .09f, .11f), 1);
    turn(V(0, -.01f, -.33f), V(0, 0, 1), { { 0, 0 }, { 0, .055f }, { .66f, .055f }, { .66f, 0 } }, 10);
    shine = 80;
    use(brass, 1);
    for (int k = 0; k < 3; k++) turn(V(0, -.01f, -.22f + k * .20f), V(0, 0, 1), { { 0, .055f }, { .005f, .064f }, { .03f, .064f }, { .035f, .055f } }, 10);
    shine = 0;
    eye(V(0, .075f, -.27f), .115f, V(0, .05f, -1), .46f, 0, V(.42f, .09f, .11f));
    use(red, 1); // the bookmark is its tail
    sweep({ V(0, .03f, .32f), V(.02f, .0f, .48f), V(-.03f, -.04f, .64f), V(.02f, -.03f, .80f) }, .032f, .026f, 6, .2f);
    end(Z_BOOK);
    begin(Z_BOOKWING); // hinged at the origin, spreads to +x; pages up
    use(V(.50f, .11f, .13f), 1);
    rbox(V(.245f, -.018f, 0), V(.245f, .016f, .33f), .015f);
    shine = 80;
    use(brass, 1);
    for (int s = -1; s <= 1; s += 2) {
        tri(V(.492f, -.036f, s * .332f), V(.40f, -.036f, s * .332f), V(.492f, -.036f, s * .24f), V(0, -1, 0));
        box(.40f, -.036f, s * .332f - .004f, .492f, .0f, s * .332f + .004f);
    }
    torus(V(.25f, -.034f, 0), V(0, 1, 0), .09f, .008f, 16, 4);
    shine = 0;
    use(cream, 1);
    rbox(V(.225f, .024f, 0), V(.215f, .027f, .30f), .02f);
    use(V(.36f, .30f, .28f), 1);
    for (int k = 0; k < 9; k++) box(.07f, .0515f, -.235f + k * .055f, k % 4 == 3 ? .24f : .39f, .0525f, -.227f + k * .055f);
    end(Z_BOOKWING);

    auto canopy = [&](bool under) {
        const int A = 8, S = 4, N = 6;
        auto P = [&](int i, int j, vec3& n) {
            float u = i / (float)N, f = (j % S) / (float)S, a = 2 * PI * j / (A * S), dip = sinf(PI * f);
            float q = .88f * u * (1 - .10f * u * u * dip);
            n = norm(V(cosf(a) * u * .9f, .75f, sinf(a) * u * .9f)) * (under ? -1.0f : 1.0f);
            return V(cosf(a) * q, .44f * (1 - u * u * .98f) + u * u * u * .10f * dip - (under ? .012f : 0), sinf(a) * q);
        };
        for (int i = 0; i < N; i++)
            for (int j = 0; j < A * S; j++) {
                bool dark = (j / S) & 1;
                use(under ? V(.13f, .05f, .10f) : dark ? V(.14f, .12f, .17f) : V(.66f, .10f, .16f), 1);
                vec3 k[4], a = P(i, j, k[0]), b = P(i, j + 1, k[1]), c = P(i + 1, j + 1, k[2]), d = P(i + 1, j, k[3]);
                quad3(a, b, c, d, k[0], k[1], k[2], k[3]);
            }
    };
    auto hook = [&]() {
        shine = 80;
        use(chrome, 1);
        turn(V(0, -.66f, 0), V(0, 1, 0), { { 0, .018f }, { 1.14f, .018f }, { 1.14f, .03f }, { 1.17f, .03f }, { 1.30f, .004f } }, 8);
        shine = 40;
        use(wood, 1);
        std::vector<vec3> h;
        h.push_back(V(0, -.58f, 0));
        for (int k = 0; k <= 9; k++) h.push_back(V(0, -.80f - sinf(k * PI / 9) * .12f, -.12f + cosf(k * PI / 9) * .12f));
        sweep(h, .034f, .034f, 8);
    };
    begin(Z_BROLLY); // the middle of the rim is the origin; the handle hangs below
    shine = 40;
    canopy(false);
    shine = 0;
    canopy(true);
    shine = 80;
    use(chrome, 1);
    for (int k = 0; k < 8; k++) {
        float a = 2 * PI * k / 8;
        vec3 o = V(cosf(a), 0, sinf(a));
        sweep({ V(0, .41f, 0), o * .44f + V(0, .315f, 0), o * .87f + V(0, .0f, 0) }, .008f, .008f, 4);
        cyl(V(0, .10f, 0), o * .44f + V(0, .31f, 0), .007f, .007f, 4, false);
        egg(o * .885f + V(0, .004f, 0), V(.016f, .016f, .016f), 4, 6);
    }
    hook();
    for (int s = -1; s <= 1; s += 2) eye(V(s * .125f, -.05f, -.05f), .125f, V(s * .05f, -.10f, -1), .50f, s * -.45f, V(.50f, .07f, .13f));
    end(Z_BROLLY);
    begin(Z_BROLLYSHUT); // the point is up +y
    shine = 40;
    for (int k = 0; k < 8; k++) {
        float a = 2 * PI * k / 8, b = a + .30f;
        use(k & 1 ? V(.14f, .12f, .17f) : V(.66f, .10f, .16f), 1);
        sweep({ V(0, .47f, 0), V(cosf(a) * .045f, .25f, sinf(a) * .045f), V(cosf(a) * .080f, 0, sinf(a) * .080f), V(cosf(b) * .085f, -.24f, sinf(b) * .085f), V(cosf(b) * .105f, -.40f, sinf(b) * .105f) }, .014f, .044f, 7);
    }
    hook();
    for (int s = -1; s <= 1; s += 2) eye(V(s * .075f, .06f, -.11f), .075f, V(0, .35f, -1), .55f, s * -.55f, V(.50f, .07f, .13f));
    end(Z_BROLLYSHUT);

    begin(Z_GNOME);
    gnome(false);
    end(Z_GNOME);
    begin(Z_GNOMEMAD);
    gnome(true);
    end(Z_GNOMEMAD);

    begin(Z_TROLLEY);
    {
        shine = 80;
        use(chrome, 1);
        auto P = [&](float a, float y) { // round the basket: a 0..4, one side each
            float t = (y - .46f) / .50f, w = lerpf(.23f, .31f, t), f = lerpf(-.44f, -.60f, t), b = lerpf(.36f, .42f, t);
            int s = (int)a & 3;
            float u = a - floorf(a);
            return s == 0 ? V(lerpf(-w, w, u), y, f) : s == 1 ? V(w, y, lerpf(f, b, u)) : s == 2 ? V(lerpf(w, -w, u), y, b) : V(-w, y, lerpf(b, f, u));
        };
        for (int k = 0; k < 5; k++)
            for (int s = 0; s < 4; s++) {
                float y = .46f + k * .125f, t = k == 4 || k == 0 ? .013f : .007f;
                cyl(P(s, y), P(s + .9999f, y), t, t, 5, false);
            }
        for (int k = 0; k < 40; k++) {
            float a = k / 10.0f;
            cyl(P(a, .46f), P(a, .96f), .0055f, .0055f, 4, false);
        }
        for (int k = 0; k < 7; k++) cyl(V(-.21f + k * .07f, .46f, -.44f), V(-.21f + k * .07f, .46f, .36f), .0055f, .0055f, 4, false);
        for (int s = -1; s <= 1; s += 2) {
            sweep({ V(s * .30f, 1.04f, .60f), V(s * .31f, .97f, .42f), V(s * .27f, .46f, .38f), V(s * .25f, .20f, .42f), V(s * .22f, .17f, .30f), V(s * .20f, .19f, -.42f) }, .017f, .017f, 7);
            sweep({ V(s * .235f, .46f, -.40f), V(s * .20f, .20f, -.30f) }, .014f, .014f, 6);
        }
        shine = 40;
        use(red, 1);
        sweep({ V(-.31f, 1.045f, .605f), V(.31f, 1.045f, .605f) }, .030f, .030f, 9);
        rbox(V(0, .80f, .28f), V(.22f, .13f, .012f), .01f);
        rbox(V(0, .66f, .18f), V(.22f, .012f, .11f), .01f);
        use(red * .8f, 1);
        rbox(V(0, .93f, -.605f), V(.29f, .045f, .015f), .014f);
        use(cream, 1); // the bite: a rack of teeth on the front of the basket
        for (int k = 0; k < 7; k++) {
            turn(V(-.21f + k * .07f, .90f, -.615f), V(0, -1, .10f), { { 0, .032f }, { .11f, 0 } }, 7);
            if (k < 6) turn(V(-.175f + k * .07f, .50f, -.475f), V(0, 1, -.30f), { { 0, .030f }, { .11f, 0 } }, 7);
        }
        for (int s = -1; s <= 1; s += 2) eye(V(s * .165f, 1.05f, -.555f), .105f, V(s * .05f, -.05f, -1), .50f, s * -.42f, red * .85f);
        // a forgotten shopping bag
        shine = 0;
        use(V(.64f, .47f, .30f), 1);
        rbox(V(-.05f, .62f, -.18f), V(.13f, .15f, .10f), .02f);
        use(V(.36f, .60f, .24f), 1);
        sweep({ V(-.10f, .74f, -.18f), V(-.13f, .90f, -.20f), V(-.18f, 1.02f, -.16f) }, .022f, .035f, 6, .5f);
        sweep({ V(-.06f, .74f, -.16f), V(-.04f, .92f, -.14f), V(.01f, 1.05f, -.17f) }, .022f, .035f, 6, .5f);
    }
    end(Z_TROLLEY);
    begin(Z_CASTER); // the fork's pivot is the origin
    shine = 80;
    use(chrome, 1);
    turn(V(0, -.03f, 0), V(0, 1, 0), { { 0, .03f }, { .03f, .022f }, { .06f, .022f } }, 8);
    for (int s = -1; s <= 1; s += 2) rbox(V(s * .032f, -.07f, .02f), V(.006f, .05f, .022f), .005f);
    shine = 0;
    use(V(.16f, .16f, .18f), 1);
    turn(V(-.022f, -.10f, .03f), V(1, 0, 0), { { 0, 0 }, { 0, .055f }, { .008f, .068f }, { .036f, .068f }, { .044f, .055f }, { .044f, 0 } }, 14);
    end(Z_CASTER);

    begin(Z_CONE);
    shine = 40;
    use(orange * .72f, 1);
    rbox(V(0, .03f, 0), V(.25f, .03f, .25f), .025f);
    use(orange, 1);
    turn(V(0, .05f, 0), V(0, 1, 0), { { 0, .19f }, { .02f, .175f }, { .16f, .142f } }, 16);
    turn(V(0, .33f, 0), V(0, 1, 0), { { 0, .112f }, { .09f, .090f } }, 16);
    turn(V(0, .51f, 0), V(0, 1, 0), { { 0, .068f }, { .13f, .038f }, { .15f, .030f }, { .14f, .02f }, { .05f, 0 } }, 16);
    use(white, 1);
    turn(V(0, .21f, 0), V(0, 1, 0), { { 0, .142f }, { .12f, .112f } }, 16);
    turn(V(0, .42f, 0), V(0, 1, 0), { { 0, .090f }, { .09f, .068f } }, 16);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .062f, .35f, -.095f), .056f, V(s * .1f, .1f, -1), .50f, s * -.40f, orange * .8f);
    use(ink, 1);
    sweep({ V(-.06f, .185f, -.150f), V(0, .205f, -.150f), V(.06f, .185f, -.150f) }, .012f, .012f, 6);
    end(Z_CONE);

    begin(Z_HOOVER);
    {
        const vec3 teal = V(.10f, .50f, .52f);
        shine = 40;
        use(teal, 1);
        rbox(V(0, .125f, -.12f), V(.36f, .085f, .22f), .075f);
        egg(V(0, .20f, -.02f), V(.21f, .13f, .19f), 8, 14);
        use(black, 1);
        rbox(V(0, .055f, -.15f), V(.345f, .035f, .21f), .03f);
        use(V(.20f, .04f, .06f), 1);
        rbox(V(0, .075f, -.335f), V(.29f, .045f, .02f), .018f);
        use(cream, 1);
        for (int k = 0; k < 9; k++) turn(V(-.26f + k * .065f, .118f, -.355f), V(0, -1, -.15f), { { 0, .026f }, { .075f, 0 } }, 6);
        for (int s = -1; s <= 1; s += 2) {
            eye(V(s * .175f, .235f, -.235f), .085f, V(s * .05f, .05f, -1), .50f, s * -.45f, teal * .75f);
            use(black, 1);
            turn(V(s * .30f, .075f, .10f), V((float)s, 0, 0), { { 0, 0 }, { 0, .075f }, { .05f, .075f }, { .06f, .05f }, { .06f, 0 } }, 12);
        }
        shine = 80;
        use(chrome, 1);
        sweep({ V(0, .22f, .06f), V(0, .50f, .20f), V(0, 1.10f, .46f), V(0, 1.38f, .58f) }, .024f, .020f, 8);
        shine = 40;
        use(teal, 1);
        turn(V(0, .30f, .10f), V(0, .92f, .40f), { { -.04f, 0 }, { -.02f, .09f }, { .02f, .11f }, { .20f, .10f }, { .24f, .06f }, { .24f, 0 } }, 14);
        use(black, 1);
        sweep({ V(0, 1.36f, .57f), V(0, 1.50f, .60f), V(0, 1.58f, .70f), V(0, 1.52f, .78f), V(0, 1.42f, .72f), V(0, 1.38f, .60f) }, .026f, .026f, 8);
        sweep({ V(.05f, 1.30f, .56f), V(.16f, .95f, .60f), V(.13f, .55f, .42f), V(.06f, .34f, .22f) }, .014f, .014f, 6);
    }
    end(Z_HOOVER);
    begin(Z_HOOVERBAG); // hangs along the pole: its mouth is the origin, a unit long
    use(V(.56f, .14f, .17f), 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, .05f }, { .06f, .13f }, { .22f, .21f }, { .48f, .225f }, { .74f, .17f }, { .92f, .08f }, { 1.0f, .03f }, { 1.0f, 0 } }, 16, true);
    use(V(.85f, .72f, .40f), 1);
    for (int k = 0; k < 8; k++) {
        float a = 2 * PI * k / 8;
        vec3 o = V(cosf(a), 0, sinf(a));
        sweep({ o * .135f + V(0, .06f, 0), o * .214f + V(0, .22f, 0), o * .229f + V(0, .48f, 0), o * .174f + V(0, .74f, 0), o * .084f + V(0, .92f, 0) }, .006f, .006f, 4);
    }
    torus(V(0, .35f, 0), V(0, 1, 0), .221f, .006f, 18, 4);
    torus(V(0, .60f, 0), V(0, 1, 0), .204f, .006f, 18, 4);
    end(Z_HOOVERBAG);

    begin(Z_TV); // the floor under its legs is the origin
    shine = 40;
    use(wood, 1);
    rbox(V(0, .66f, .02f), V(.50f, .37f, .28f), .05f);
    use(wood * .7f, 1);
    rbox(V(0, .66f, .30f), V(.36f, .26f, .12f), .08f);
    use(V(.16f, .14f, .14f), 1);
    rbox(V(-.085f, .665f, -.262f), V(.365f, .305f, .030f), .028f);
    shine = 80;
    use(brass, 1);
    for (int k = 0; k < 2; k++) turn(V(.385f, .84f - k * .14f, -.25f), V(0, 0, -1), { { 0, .052f }, { .03f, .050f }, { .04f, .035f }, { .06f, .030f }, { .06f, 0 } }, 14);
    shine = 0;
    use(ink, 1);
    for (int k = 0; k < 6; k++) box(.325f, .43f + k * .035f, -.268f, .445f, .445f + k * .035f, -.255f);
    shine = 80;
    use(chrome, 1);
    egg(V(0, 1.03f, .06f), V(.10f, .05f, .10f), 6, 12);
    for (int s = -1; s <= 1; s += 2) {
        cyl(V(s * .02f, 1.06f, .06f), V(s * .36f, 1.60f, .12f), .010f, .006f, 6);
        egg(V(s * .362f, 1.61f, .12f), V(.024f, .024f, .024f), 6, 8);
    }
    end(Z_TV);
    begin(Z_SCREEN); // goes with the TV. white, so it can be tinted by whatever is on
    glow = true;
    use(V(1, 1, 1));
    egg(V(-.085f, .665f, -.262f), V(.315f, .255f, .075f), 10, 18);
    off();
    use(ink, 1);
    for (int s = -1; s <= 1; s += 2) { // slanted eyes and a zigzag
        vec3 c = V(-.085f + s * .125f, .73f, -.340f);
        vec3 h[8] = { c + V(-.055f, s * -.018f - .038f, -.004f), c + V(.055f, s * .018f - .038f, -.004f), c + V(.055f, s * .018f - .038f, .02f), c + V(-.055f, s * -.018f - .038f, .02f),
                      c + V(-.055f, s * -.045f + .030f, -.004f), c + V(.055f, s * .045f + .030f, -.004f), c + V(.055f, s * .045f + .030f, .02f), c + V(-.055f, s * -.045f + .030f, .02f) };
        hex(h);
    }
    for (int k = 0; k < 6; k++) cyl(V(-.265f + k * .06f, k & 1 ? .56f : .60f, -.336f + fabsf(k - 2.5f) * .004f), V(-.205f + k * .06f, k & 1 ? .60f : .56f, -.336f + fabsf(k - 1.5f) * .004f), .012f, .012f, 5);
    end(Z_SCREEN);
    begin(Z_PEG); // the hip is the origin
    shine = 40;
    use(wood * .8f, 1);
    turn(V(0, .03f, 0), V(0, -1, 0), { { 0, .045f }, { .30f, .026f } }, 10);
    shine = 80;
    use(brass, 1);
    turn(V(0, -.26f, 0), V(0, -1, 0), { { 0, .031f }, { .05f, .026f }, { .055f, 0 } }, 10);
    end(Z_PEG);

    begin(Z_RINGER);
    shine = 40;
    use(red, 1);
    turn(V(0, .47f, .13f), V(0, 0, -1), { { -.03f, 0 }, { -.03f, .24f }, { .02f, .33f }, { .22f, .35f }, { .26f, .34f }, { .27f, .30f }, { .245f, .29f } }, 24);
    use(cream, 1);
    turn(V(0, .47f, -.10f), V(0, 0, -1), { { 0, .30f }, { .008f, .295f }, { .010f, 0 } }, 24);
    use(ink, 1);
    for (int k = 0; k < 12; k++) {
        float a = 2 * PI * k / 12;
        cyl(V(sinf(a) * .225f, .47f + cosf(a) * .225f, -.113f), V(sinf(a) * (k % 3 ? .255f : .265f), .47f + cosf(a) * (k % 3 ? .255f : .265f), -.113f), k % 3 ? .008f : .014f, k % 3 ? .008f : .014f, 4);
    }
    cyl(V(0, .47f, -.122f), V(.085f, .385f, -.122f), .014f, .008f, 5);
    cyl(V(0, .47f, -.126f), V(-.155f, .40f, -.126f), .011f, .006f, 5);
    egg(V(0, .47f, -.122f), V(.024f, .024f, .015f), 5, 8);
    for (int s = -1; s <= 1; s += 2) {
        eye(V(s * .095f, .555f, -.105f), .068f, V(s * .05f, 0, -1), .46f, s * .40f, red * .85f); // worried rather than cross
        shine = 80;
        use(chrome, 1);
        sweep({ V(s * .18f, .22f, .02f), V(s * .25f, .09f, .02f), V(s * .27f, .03f, -.01f) }, .030f, .036f, 8);
        egg(V(s * .275f, .035f, -.02f), V(.055f, .035f, .075f), 6, 10);
    }
    end(Z_RINGER);
    begin(Z_BELLS); // sits on top of it
    shine = 80;
    for (int s = -1; s <= 1; s += 2) {
        Xf keep = X;
        X = mul(X, xfIdent());
        vec3 d = norm(V(s * .55f, 1, 0));
        use(brass, 1);
        turn(V(s * .20f, .80f, .02f), d, { { 0, .155f }, { .01f, .150f }, { .06f, .135f }, { .10f, .095f }, { .125f, .04f }, { .13f, 0 } }, 18, true);
        use(brass * .5f, 1);
        turn(V(s * .20f, .80f, .02f), d, { { .008f, .148f }, { .03f, .08f }, { .04f, 0 } }, 18);
        use(chrome, 1);
        cyl(V(s * .20f, .80f, .02f) - d * .05f, V(s * .20f, .80f, .02f) + d * .16f, .014f, .014f, 6);
        egg(V(s * .20f, .80f, .02f) + d * .165f, V(.028f, .028f, .028f), 6, 8);
        X = keep;
    }
    use(chrome, 1);
    cyl(V(0, .78f, .02f), V(0, .97f, .02f), .012f, .012f, 6);
    turn(V(-.05f, .975f, .02f), V(1, 0, 0), { { 0, 0 }, { 0, .035f }, { .10f, .035f }, { .10f, 0 } }, 10);
    end(Z_BELLS);

    begin(Z_WASHER);
    shine = 40;
    use(white, 1);
    rbox(V(0, .74f, 0), V(.54f, .66f, .48f), .07f);
    use(V(.70f, .74f, .78f), 1);
    rbox(V(0, 1.26f, -.468f), V(.50f, .10f, .03f), .02f);
    use(V(.62f, .66f, .70f), 1);
    rbox(V(0, .175f, -.468f), V(.48f, .06f, .025f), .02f);
    shine = 80;
    use(chrome, 1);
    torus(V(0, .70f, -.485f), V(0, 0, 1), .325f, .052f, 26, 9);
    use(chrome * .8f, 1);
    rbox(V(.40f, .70f, -.50f), V(.035f, .09f, .035f), .02f);
    shine = 40;
    use(cream, 1);
    for (int k = 0; k < 12; k++) { // the door has teeth
        float a = 2 * PI * (k + .5f) / 12;
        vec3 o = V(cosf(a), sinf(a), 0);
        turn(V(0, .70f, -.515f) + o * .31f, -o, { { 0, .045f }, { .10f, 0 } }, 7);
    }
    for (int s = -1; s <= 1; s += 2) {
        eye(V(s * .19f, 1.27f, -.485f), .095f, V(s * .05f, -.08f, -1), .50f, s * -.42f, V(.66f, .70f, .74f));
        use(black, 1);
        for (int z = -1; z <= 1; z += 2) turn(V(s * .42f, 0, z * .36f), V(0, 1, 0), { { 0, .06f }, { .03f, .06f }, { .05f, .03f }, { .10f, .03f } }, 10);
    }
    on(V(1, .30f, .16f), 1);
    egg(V(.42f, 1.27f, -.50f), V(.025f, .025f, .015f), 5, 8);
    off();
    shine = 0;
    use(V(.42f, .44f, .48f), 1);
    sweep({ V(-.3f, 1.0f, .46f), V(-.32f, .9f, .62f), V(-.30f, .4f, .62f), V(-.24f, .12f, .52f) }, .035f, .035f, 8);
    end(Z_WASHER);
    begin(Z_DRUM); // behind the glass; turns round z, middle at the origin
    use(V(.10f, .13f, .20f), 1);
    turn(V(0, 0, 0), V(0, 0, -1), { { .0f, .30f }, { .004f, 0 } }, 20);
    {
        static const vec3 CL[6] = { { .86f, .26f, .24f }, { .26f, .52f, .80f }, { .95f, .80f, .30f }, { .90f, .88f, .84f }, { .40f, .66f, .36f }, { .72f, .40f, .70f } };
        for (int k = 0; k < 6; k++) {
            float a = k * 1.05f;
            use(CL[k], 1);
            sweep({ V(cosf(a) * .10f, sinf(a) * .10f, -.03f), V(cosf(a + .7f) * .18f, sinf(a + .7f) * .18f, -.045f), V(cosf(a + 1.4f) * .22f, sinf(a + 1.4f) * .22f, -.03f) }, .06f, .045f, 7, .5f);
        }
    }
    shine = 40;
    use(V(.75f, .88f, .96f), 1);
    for (int k = 0; k < 9; k++) egg(V(cosf(k * 2.4f) * (.05f + k * .024f), sinf(k * 2.4f) * (.05f + k * .024f), -.075f), V(.02f, .02f, .014f), 5, 7);
    end(Z_DRUM);

    begin(Z_BALLOON); // white, so it can come in every color. middle of the balloon is the origin
    shine = 40;
    use(white * 1.04f);
    turn(V(0, .56f, 0), V(0, -1, 0), { { 0, 0 }, { .03f, .16f }, { .14f, .32f }, { .32f, .43f }, { .52f, .45f }, { .74f, .37f }, { .94f, .20f }, { 1.06f, .07f }, { 1.10f, .03f }, { 1.14f, .06f }, { 1.14f, 0 } }, 20, true);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .15f, .16f, -.385f), .105f, V(s * .10f, .0f, -1), 0, 0, white);
    use(ink, 1);
    {
        std::vector<vec3> m;
        for (int k = 0; k <= 10; k++) {
            float t = (k - 5) / 5.0f, x = t * .22f, y = -.16f + t * t * .13f;
            m.push_back(V(x, y, -.415f + t * t * .075f + tmax(0.0f, -y - .1f) * .16f));
        }
        sweep(m, .026f, .026f, 7);
        use(white, 1);
        for (int k = 0; k < 6; k++) {
            float t = (k - 2.5f) / 3.6f;
            turn(V(t * .22f, -.150f + t * t * .13f, -.435f + t * t * .07f), V(0, -1, 0), { { 0, .022f }, { .05f, 0 } }, 6);
        }
    }
    use(cream * .8f, 1);
    sweep({ V(0, -.58f, 0), V(.05f, -.78f, .02f), V(-.04f, -.98f, -.02f), V(0, -1.18f, 0) }, .010f, .010f, 5);
    end(Z_BALLOON);
    begin(Z_BOMB); // middle is the origin
    shine = 40;
    use(V(.11f, .11f, .14f), 1);
    egg(V(0, 0, 0), V(.27f, .27f, .27f), 10, 16);
    shine = 80;
    use(V(.42f, .42f, .46f), 1);
    turn(V(0, .24f, 0), V(0, 1, 0), { { 0, .10f }, { .08f, .10f }, { .08f, 0 } }, 12);
    shine = 0;
    use(cream * .85f, 1);
    sweep({ V(0, .32f, 0), V(.02f, .42f, 0), V(.09f, .48f, .02f) }, .018f, .014f, 6);
    use(white, 1); // the skull that comes with bombs
    egg(V(0, .02f, -.245f), V(.085f, .078f, .035f), 6, 10);
    rbox(V(0, -.065f, -.252f), V(.045f, .025f, .018f), .01f);
    use(ink, 1);
    for (int s = -1; s <= 1; s += 2) egg(V(s * .034f, .015f, -.275f), V(.022f, .026f, .012f), 5, 7);
    end(Z_BOMB);

    begin(Z_LAMPER); // a street lamp that pulled itself out. Its hips are the origin
    {
        const vec3 iron = V(.20f, .24f, .26f);
        shine = 0;
        use(V(.50f, .48f, .45f), 1);
        r = 5;
        for (int k = 0; k < 7; k++) {
            float a = k * .9f;
            blob(V(cosf(a) * .22f, -.02f + (k % 3) * .06f, sinf(a) * .22f), .20f, .8f, 200 + k);
        }
        shine = 40;
        use(iron, 1);
        turn(V(0, .05f, 0), V(0, 1, 0), { { 0, .20f }, { .30f, .17f }, { .36f, .12f }, { .62f, .10f }, { .66f, .13f }, { .72f, .13f }, { .76f, .075f }, { 3.1f, .058f } }, 12);
        std::vector<vec3> neck;
        neck.push_back(V(0, 3.0f, 0));
        for (int k = 0; k <= 8; k++) neck.push_back(V(0, 3.35f + sinf(k * PI / 8) * .55f, -.55f + cosf(k * PI / 8) * .55f));
        sweep(neck, .058f, .045f, 9);
        turn(V(0, 3.40f, -1.1f), V(0, -1, 0), { { -.06f, .05f }, { 0, .10f }, { .10f, .16f }, { .20f, .36f }, { .30f, .42f }, { .31f, .39f }, { .21f, .32f }, { .12f, .12f } }, 18);
        shine = 80;
        use(brass, 1);
        torus(V(0, .42f, 0), V(0, 1, 0), .165f, .025f, 14, 6);
        torus(V(0, 3.1f, -1.1f), V(0, 1, 0), .405f, .020f, 18, 6);
        on(V(1, .84f, .46f), 1); // the bulb is its eye
        egg(V(0, 3.10f, -1.1f), V(.26f, .24f, .26f), 9, 14);
        off();
        use(ink, 1);
        egg(V(0, 2.955f, -1.20f), V(.10f, .10f, .10f), 7, 10);
        shine = 0;
        use(black, 1);
        sweep({ V(.1f, .1f, .1f), V(.3f, -.2f, .25f), V(.34f, -.5f, .22f), V(.5f, -.66f, .3f) }, .022f, .016f, 5);
        sweep({ V(-.1f, .1f, .12f), V(-.2f, -.25f, .3f), V(-.36f, -.45f, .34f) }, .022f, .016f, 5);
    }
    end(Z_LAMPER);
    begin(Z_LEG); // an iron root: the hip is the origin, it bends out to -z and ends 1.1 below
    shine = 40;
    use(V(.20f, .24f, .26f), 1);
    sweep({ V(0, 0, 0), V(0, .20f, -.30f), V(0, .16f, -.62f), V(0, -.25f, -.80f), V(0, -.75f, -.78f), V(0, -1.10f, -.86f) }, .085f, .030f, 9);
    shine = 80;
    use(brass, 1);
    egg(V(0, .185f, -.52f), V(.085f, .085f, .085f), 7, 10);
    end(Z_LEG);
    bosses();
    lodgers();
    gear();
    arms();
    yard();
}

inline void ModelBuilder::bosses() {
    const vec3 chrome = V(.74f, .77f, .82f), black = V(.09f, .09f, .11f), cream = V(.96f, .92f, .82f), white = V(.95f, .95f, .93f),
               red = V(.86f, .15f, .14f), pink = V(.96f, .50f, .62f), brass = V(.88f, .66f, .26f), ink = V(.05f, .05f, .07f),
               glass = V(.16f, .24f, .30f), mint = V(.46f, .80f, .70f);

    begin(Z_VAN); // MR. DRIPPY. 5.6 m, front to -z
    shine = 40;
    use(pink, 1);
    rbox(V(0, .98f, .05f), V(1.08f, .46f, 2.72f), .20f);
    use(cream, 1);
    rbox(V(0, 1.92f, .55f), V(1.04f, .68f, 2.16f), .20f);
    rbox(V(0, 1.72f, -1.78f), V(1.00f, .42f, .34f), .18f);
    use(mint, 1);
    rbox(V(0, 1.36f, .30f), V(1.095f, .06f, 2.40f), .03f);
    use(glass, 1);
    rbox(V(0, 1.90f, -1.72f), V(.92f, .40f, .36f), .14f);
    for (int s = -1; s <= 1; s += 2) {
        eye(V(s * .44f, 1.84f, -1.98f), .37f, V(s * .04f, -.04f, -1), .50f, s * -.42f, pink * .85f);
        // wheel arches, lights, side windows with lollies
        use(black, 1);
        for (int k = 0; k < 2; k++) turn(V(s * .98f, .52f, k ? 1.65f : -1.60f), V((float)s, 0, 0), { { 0, .54f }, { .11f, .54f }, { .11f, 0 } }, 20);
        on(V(1, .93f, .70f), 1);
        turn(V(s * .80f, 1.02f, -2.70f), V(0, 0, -1), { { 0, .17f }, { .06f, .15f }, { .09f, 0 } }, 14);
        on(V(1, .20f, .16f), 1);
        rbox(V(s * .84f, 1.0f, 2.76f), V(.10f, .15f, .03f), .02f);
        on(V(1, .86f, .58f), 1);
        box(s * 1.045f - .01f, 1.62f, -.35f, s * 1.045f + .01f, 2.30f, 1.55f);
        off();
        use(chrome, 1);
        shine = 80;
        rbox(V(s * 1.14f, 1.58f, .60f), V(.13f, .025f, 1.02f), .02f);
        shine = 40;
        for (int k = 0; k < 8; k++) { // the awning, striped, with a scalloped edge
            use(k & 1 ? cream : red, 1);
            float z0 = -.45f + k * .2625f, z1 = z0 + .2625f;
            quad(V(s * 1.05f, 2.42f, z0), V(s * 1.05f, 2.42f, z1), V(s * 1.62f, 2.16f, z1), V(s * 1.62f, 2.16f, z0), V(s * .4f, 1, 0));
            for (int j = 0; j < 5; j++) {
                float a = PI * j / 5, b = PI * (j + 1) / 5, m = (z0 + z1) / 2, q = .131f;
                tri(V(s * 1.62f, 2.16f, m), V(s * 1.62f, 2.16f - sinf(a) * q, m - cosf(a) * q), V(s * 1.62f, 2.16f - sinf(b) * q, m - cosf(b) * q), V((float)s, 0, 0));
            }
        }
        static const vec3 LOL[4] = { { .98f, .36f, .30f }, { .98f, .80f, .26f }, { .36f, .74f, .92f }, { .62f, .86f, .36f } };
        for (int k = 0; k < 4; k++) {
            use(LOL[k], 1);
            sweep({ V(s * 1.06f, 1.0f, -.30f + k * .42f), V(s * 1.06f, 1.18f, -.30f + k * .42f) }, .075f, .075f, 8, .35f, V((float)s, 0, 0));
            use(V(.80f, .62f, .40f), 1);
            box(s * 1.065f - .012f, .82f, -.318f + k * .42f, s * 1.065f + .012f, .94f, -.282f + k * .42f);
        }
    }
    use(ink, 1); // the grille is a mouth
    rbox(V(0, .84f, -2.72f), V(.60f, .24f, .06f), .05f);
    use(cream, 1);
    for (int k = 0; k < 7; k++) {
        turn(V(-.48f + k * .16f, 1.06f, -2.79f), V(0, -1, 0), { { 0, .080f }, { .22f, 0 } }, 8);
        if (k < 6) turn(V(-.40f + k * .16f, .62f, -2.79f), V(0, 1, 0), { { 0, .072f }, { .19f, 0 } }, 8);
    }
    shine = 80;
    use(chrome, 1);
    sweep({ V(-1.06f, .50f, -2.45f), V(-.95f, .50f, -2.80f), V(.95f, .50f, -2.80f), V(1.06f, .50f, -2.45f) }, .085f, .085f, 9);
    sweep({ V(-1.0f, .52f, 2.78f), V(1.0f, .52f, 2.78f) }, .08f, .08f, 9);
    shine = 40;
    use(cream * 1.03f, 1); // melted cream runs down off the roof
    r = 8;
    for (int k = 0; k < 26; k++) {
        float s = k & 1 ? 1.0f : -1.0f, z = -1.45f + (k / 2) * .345f, L = rr(.10f, .42f);
        if (k / 2 > 2 && k / 2 < 9) L *= .3f;
        sweep({ V(s * .96f, 2.58f, z), V(s * 1.05f, 2.48f, z), V(s * 1.058f, 2.44f - L, z) }, .085f, .055f, 7);
    }
    use(white, 1);
    egg(V(0, 2.58f, .55f), V(1.0f, .12f, 2.1f), 6, 20);
    end(Z_VAN);
    begin(Z_WHEEL); // axle along x, radius .46
    use(V(.13f, .13f, .15f), 1);
    turn(V(-.15f, 0, 0), V(1, 0, 0), { { 0, .30f }, { 0, .40f }, { .05f, .46f }, { .25f, .46f }, { .30f, .40f }, { .30f, .30f } }, 20);
    shine = 80;
    use(chrome, 1);
    for (int s = -1; s <= 1; s += 2) turn(V(s * .15f, 0, 0), V((float)s, 0, 0), { { -.02f, .30f }, { 0, .28f }, { -.03f, .20f }, { .03f, .10f }, { .04f, 0 } }, 16);
    use(red, 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 5; k++) egg(V(s * .15f, cosf(k * 1.257f) * .20f, sinf(k * 1.257f) * .20f), V(.03f, .03f, .03f), 5, 7);
    end(Z_WHEEL);
    begin(Z_SCOOP); // the sign on the roof. It has opinions
    shine = 0;
    use(V(.86f, .58f, .30f), 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, .16f }, { .70f, .42f }, { .74f, .48f }, { .86f, .49f }, { .88f, .44f } }, 18);
    use(V(.66f, .40f, .18f), 1);
    for (int k = 0; k < 9; k++)
        for (int s = -1; s <= 1; s += 2) {
            std::vector<vec3> w;
            for (int j = 0; j <= 4; j++) {
                float t = j / 4.0f, a = 2 * PI * k / 9 + s * t * .8f, q = lerpf(.165f, .425f, t);
                w.push_back(V(cosf(a) * q, t * .70f, sinf(a) * q));
            }
            sweep(w, .016f, .016f, 5);
        }
    shine = 40;
    for (int k = 0; k < 4; k++) {
        use(k & 1 ? V(.98f, .66f, .74f) : cream, 1);
        torus(V(k * .01f, .98f + k * .22f, 0), V(.08f * (k & 1 ? 1 : -1), 1, 0), .30f - k * .075f, .19f - k * .022f, 20, 10);
    }
    use(cream, 1);
    turn(V(.02f, 1.70f, 0), V(.12f, 1, 0), { { 0, .15f }, { .14f, .08f }, { .28f, .02f }, { .32f, 0 } }, 14, true);
    use(red, 1);
    egg(V(.05f, 2.04f, 0), V(.10f, .10f, .10f), 8, 12);
    use(V(.30f, .50f, .20f), 1);
    sweep({ V(.05f, 2.12f, 0), V(.12f, 2.25f, .02f), V(.24f, 2.30f, .02f) }, .014f, .010f, 5);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .18f, 1.20f, -.42f), .135f, V(s * .1f, .05f, -1), .48f, s * -.4f, pink);
    use(ink, 1);
    sweep({ V(-.18f, .93f, -.475f), V(0, 1.0f, -.50f), V(.18f, .93f, -.475f) }, .030f, .030f, 7);
    end(Z_SCOOP);

    begin(Z_CLOCK); // OLD FATHER TIME'S UP. 5.6 m of mahogany, no hands but the two on its face
    {
        const vec3 oak = V(.40f, .17f, .10f), dark = V(.24f, .09f, .06f);
        shine = 40;
        use(oak, 1);
        rbox(V(0, .82f, 0), V(.95f, .42f, .60f), .06f);
        rbox(V(0, 2.35f, .02f), V(.70f, 1.15f, .44f), .06f);
        rbox(V(0, 4.18f, 0), V(.93f, .74f, .56f), .06f);
        use(dark, 1);
        for (float y : { .36f, 1.26f, 3.42f, 4.94f }) rbox(V(0, y, 0), V(y > 3 ? 1.04f : 1.03f, .075f, .67f), .05f);
        rbox(V(0, .82f, -.60f), V(.72f, .26f, .03f), .02f);
        for (int s = -1; s <= 1; s += 2) {
            // scrolls over the top, turned columns, and balls for feet
            sweep({ V(s * .95f, 5.0f, -.45f), V(s * .75f, 5.14f, -.45f), V(s * .48f, 5.42f, -.45f), V(s * .24f, 5.55f, -.45f), V(s * .16f, 5.42f, -.45f), V(s * .26f, 5.34f, -.45f) }, .13f, .055f, 9);
            for (int z = -1; z <= 1; z += 2) {
                turn(V(s * .88f, 3.50f, z * .52f), V(0, 1, 0), { { 0, .10f }, { .08f, .10f }, { .12f, .06f }, { .30f, .085f }, { .66f, .075f }, { 1.02f, .085f }, { 1.20f, .06f }, { 1.26f, .10f }, { 1.36f, .10f } }, 12);
                shine = 80;
                use(brass, 1);
                egg(V(s * .74f, .13f, z * .42f), V(.17f, .15f, .17f), 8, 12);
                for (int k = -1; k <= 1; k++) sweep({ V(s * .74f + k * .08f, .30f, z * .42f - .05f), V(s * .74f + k * .11f, .20f, z * .42f - .19f), V(s * .74f + k * .09f, .03f, z * .42f - .20f) }, .045f, .018f, 7);
                shine = 40;
                use(dark, 1);
            }
        }
        shine = 80;
        use(brass, 1);
        turn(V(0, 5.0f, -.40f), V(0, 1, 0), { { 0, .12f }, { .20f, .10f }, { .26f, .16f }, { .38f, .19f }, { .52f, .14f }, { .60f, .05f }, { .82f, .015f }, { .84f, 0 } }, 14, true);
        torus(V(0, 4.18f, -.585f), V(0, 0, 1), .64f, .055f, 30, 8);
        shine = 0;
        on(V(1, .90f, .66f), 1);
        turn(V(0, 4.18f, -.565f), V(0, 0, -1), { { 0, .63f }, { .012f, .62f }, { .014f, 0 } }, 30);
        off();
        use(ink, 1);
        for (int k = 0; k < 12; k++) {
            float a = 2 * PI * k / 12;
            vec3 o = V(sinf(a), cosf(a), 0), t = V(o.y, -o.x, 0);
            for (int j = 0; j < 1 + k % 3; j++) {
                vec3 b = t * ((j - (k % 3) * .5f) * .045f) + V(0, 4.18f, -.585f);
                cyl(b + o * .47f, b + o * .585f, .012f, .012f, 4);
            }
        }
        cyl(V(0, 4.18f, -.61f), V(.10f, 4.46f, -.61f), .030f, .012f, 6);
        cyl(V(0, 4.18f, -.62f), V(-.36f, 4.02f, -.62f), .025f, .010f, 6);
        for (int s = -1; s <= 1; s += 2) eye(V(s * .235f, 4.24f, -.60f), .17f, V(s * .04f, -.15f, -1), .52f, s * -.45f, oak);
        shine = 40;
        use(V(.08f, .05f, .07f), 1); // the case is its throat
        rbox(V(0, 2.35f, -.41f), V(.50f, .92f, .03f), .02f);
        use(brass, 1);
        shine = 80;
        for (int s = -1; s <= 1; s += 2) {
            rbox(V(s * .53f, 2.35f, -.45f), V(.045f, .97f, .035f), .02f);
            rbox(V(0, 2.35f + s * .97f, -.45f), V(.57f, .045f, .035f), .02f);
        }
        shine = 40;
        use(cream, 1);
        for (int k = 0; k < 7; k++) {
            turn(V(-.42f + k * .14f, 3.28f, -.47f), V(0, -1, 0), { { 0, .068f }, { .30f, 0 } }, 8);
            turn(V(-.42f + k * .14f, 1.42f, -.47f), V(0, 1, 0), { { 0, .068f }, { .26f, 0 } }, 8);
        }
    }
    end(Z_CLOCK);
    begin(Z_PENDULUM); // swings from the origin
    shine = 80;
    use(brass, 1);
    cyl(V(0, 0, 0), V(0, -1.25f, 0), .018f, .018f, 6);
    turn(V(0, -1.25f, .03f), V(0, 0, -1), { { 0, 0 }, { 0, .20f }, { .03f, .24f }, { .05f, .20f }, { .06f, .10f }, { .07f, 0 } }, 20);
    end(Z_PENDULUM);
    begin(Z_CLOCKHAND); // lies flat, one long toward -z, from the middle of the dial
    shine = 40;
    use(V(.10f, .08f, .13f), 1);
    {
        auto flat = [&](std::initializer_list<P2> o, float h) { // (x, z) outline
            std::vector<P2> q(o);
            Xf keep = X;
            X = mul(X, xfLook(V(0, h, 0), 0, -PI / 2));
            plate(q, -.012f, .012f);
            X = keep;
        };
        flat({ { -.02f, -.12f }, { .02f, -.12f }, { .016f, .72f }, { -.016f, .72f } }, 0);
        flat({ { 0, .68f }, { .055f, .80f }, { .035f, .87f }, { 0, 1.0f }, { -.035f, .87f }, { -.055f, .80f } }, 0);
        torus(V(0, 0, -.62f), V(0, 1, 0), .045f, .012f, 14, 5);
    }
    end(Z_CLOCKHAND);

    begin(Z_HOUSE); // HOME SWEET HOME. The floor of the ground floor is the origin; legs go under it
    {
        const vec3 siding = V(.86f, .80f, .66f), trim = V(.95f, .93f, .88f), tile = V(.46f, .17f, .15f);
        use(V(.42f, .40f, .39f), 1);
        box(-4.3f, -.55f, -3.7f, 4.3f, .1f, 3.7f);
        for (int k = 0; k < 17; k++) { // boards, each lapping over the one below
            float y = .1f + k * .36f;
            use(siding * (k & 1 ? 1.0f : .94f), 1);
            taper(V(0, y, 0), 4.20f, 3.60f, V(0, y + .37f, 0), 4.13f, 3.53f);
        }
        use(trim, 1);
        for (int k = 0; k < 4; k++) {
            float x = (k & 1 ? 4.16f : -4.16f), z = (k & 2 ? 3.56f : -3.56f);
            box(x - .16f, .1f, z - .16f, x + .16f, 6.25f, z + .16f);
        }
        // the roof: ridge along x, rows of tiles down both sides
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 9; k++) {
                float t0 = k / 9.0f, t1 = (k + 1) / 9.0f;
                auto P = [&](float t, float up) { return V(0, 9.4f - 3.4f * t + up, s * 4.5f * t); };
                use(tile * (k & 1 ? .88f : 1.08f), 1);
                vec3 a = P(t0, .10f), b = P(t1, .28f), x = V(4.75f, 0, 0), n = V(0, 4.5f, s * 3.4f);
                quad(a - x, a + x, b + x, b - x, n);
                quad(b - x, b + x, P(t1, 0) + x, P(t1, 0) - x, V(0, -.3f, (float)s));
                for (int e = -1; e <= 1; e += 2) quad(a + x * (float)e, b + x * (float)e, P(t1, 0) + x * (float)e, P(t0, 0) + x * (float)e, V((float)e, 0, 0));
            }
        use(siding * .92f, 1);
        for (int e = -1; e <= 1; e += 2) tri(V(e * 4.12f, 6.1f, -3.6f), V(e * 4.12f, 6.1f, 3.6f), V(e * 4.12f, 9.1f, 0), V((float)e, 0, 0));
        use(tile * .7f, 1);
        box(-4.8f, 9.38f, -.16f, 4.8f, 9.62f, .16f);
        use(trim, 1);
        for (int s = -1; s <= 1; s += 2) box(-4.75f, 5.98f, s * 4.5f - .08f, 4.75f, 6.22f, s * 4.5f + .08f);
        use(V(.54f, .27f, .22f), 1); // chimney
        box(2.2f, 7.0f, .9f, 3.5f, 10.9f, 2.1f);
        use(V(.62f, .58f, .54f), 1);
        box(2.05f, 10.9f, .75f, 3.65f, 11.2f, 2.25f);
        use(V(.72f, .42f, .30f), 1);
        turn(V(2.55f, 11.2f, 1.5f), V(0, 1, 0), { { 0, .24f }, { .7f, .19f }, { .7f, .12f }, { .1f, 0 } }, 12);
        turn(V(3.15f, 11.2f, 1.5f), V(0, 1, 0), { { 0, .24f }, { .5f, .19f }, { .5f, .12f }, { .1f, 0 } }, 12);
        for (int s = -1; s <= 1; s += 2) { // two windows for eyes, shutters for brows
            float x = s * 2.15f;
            use(trim, 1);
            box(x - 1.05f, 3.55f, -3.78f, x + 1.05f, 5.75f, -3.5f);
            on(V(1, .78f, .30f), 1);
            box(x - .88f, 3.72f, -3.82f, x + .88f, 5.58f, -3.7f);
            off();
            shine = 40;
            use(ink, 1);
            egg(V(x - s * .18f, 4.45f, -3.80f), V(.42f, .52f, .16f), 8, 14);
            on(V(1, 1, 1), 1);
            egg(V(x - s * .18f + .14f, 4.65f, -3.95f), V(.09f, .09f, .05f), 5, 7);
            off();
            shine = 0;
            use(trim, 1);
            box(x - .04f, 3.72f, -3.85f, x + .04f, 5.58f, -3.78f);
            use(V(.20f, .36f, .32f), 1);
            {
                Xf keep = X;
                X = mul(X, xfIdent());
                X.t = V(x, 5.55f, -3.95f);
                X.x = rotAxis(X.x, V(0, 0, 1), s * .30f);
                X.y = rotAxis(X.y, V(0, 0, 1), s * .30f);
                box(-1.25f, -.22f, -.12f, 1.25f, .42f, .16f);
                for (int k = 0; k < 5; k++) box(-1.18f, -.16f + k * .115f, -.17f, 1.18f, -.10f + k * .115f, -.10f);
                X = keep;
            }
            use(V(.50f, .34f, .24f), 1); // flower boxes
            rbox(V(x, 3.40f, -3.95f), V(1.0f, .16f, .20f), .04f);
            for (int k = 0; k < 6; k++) {
                use(k & 1 ? red : V(.98f, .80f, .30f), 1);
                egg(V(x - .8f + k * .32f, 3.70f, -3.95f), V(.15f, .13f, .15f), 6, 8);
                use(V(.30f, .46f, .22f), 1);
                egg(V(x - .8f + k * .32f, 3.56f, -3.95f), V(.19f, .10f, .19f), 6, 8);
            }
        }
        for (int e = -1; e <= 1; e += 2) // side windows
            for (int k = 0; k < 4; k++) {
                float z = (k & 1 ? 1.7f : -1.7f), y = k & 2 ? 3.7f : 1.0f;
                use(trim, 1);
                box(e * 4.18f - .06f, y - .1f, z - .75f, e * 4.18f + .06f, y + 1.7f, z + .75f);
                on(V(1, .72f, .34f), 1);
                box(e * 4.21f - .06f, y, z - .62f, e * 4.21f + .06f, y + 1.6f, z + .62f);
                off();
                use(trim, 1);
                box(e * 4.24f - .06f, y, z - .03f, e * 4.24f + .06f, y + 1.6f, z + .03f);
                box(e * 4.24f - .06f, y + .8f, z - .62f, e * 4.24f + .06f, y + .85f, z + .62f);
            }
        use(V(.07f, .03f, .05f), 1); // the front door never closes
        box(-1.75f, .25f, -3.74f, 1.75f, 2.75f, -3.5f);
        on(V(1, .30f, .10f), 1);
        egg(V(0, 1.3f, -3.70f), V(.8f, .55f, .08f), 6, 16);
        off();
        use(trim, 1);
        for (int s = -1; s <= 1; s += 2) box(s * 1.9f - .16f, .1f, -3.95f, s * 1.9f + .16f, 3.0f, -3.5f);
        box(-2.2f, 2.85f, -4.05f, 2.2f, 3.12f, -3.5f);
        shine = 40;
        use(cream, 1);
        for (int k = 0; k < 7; k++) turn(V(-1.47f + k * .49f, 2.90f, -3.88f), V(0, -1, 0), { { 0, .235f }, { .55f, .13f }, { .85f, 0 } }, 9);
    }
    end(Z_HOUSE);
    begin(Z_JAW); // the front steps. Hinged at the door, opens downward
    shine = 0;
    use(V(.58f, .55f, .52f), 1);
    box(-2.0f, -.35f, -1.5f, 2.0f, .02f, 0);
    box(-2.0f, -.70f, -2.0f, 2.0f, -.33f, 0);
    use(red * .8f, 1);
    sweep({ V(0, .06f, .1f), V(0, .07f, -1.0f), V(0, .05f, -1.55f), V(0, -.28f, -1.72f), V(0, -.34f, -2.1f), V(0, -.75f, -2.3f) }, .78f, .55f, 12, .07f, V(0, 1, 0));
    shine = 40;
    use(cream, 1);
    for (int k = 0; k < 7; k++) turn(V(-1.62f + k * .54f, -.05f, -1.35f), V(0, 1, 0), { { 0, .22f }, { .45f, .13f }, { .75f, 0 } }, 9);
    end(Z_JAW);
    begin(Z_THIGH); // 3 m of timber down to the knee
    use(V(.46f, .33f, .22f), 1);
    turn(V(0, .1f, 0), V(0, -1, 0), { { 0, .42f }, { .4f, .40f }, { 3.0f, .27f } }, 10);
    shine = 80;
    use(V(.36f, .37f, .40f), 1);
    for (int k = 0; k < 3; k++) turn(V(0, -.5f - k * .85f, 0), V(0, -1, 0), { { 0, .40f - k * .04f }, { 0, .45f - k * .04f }, { .16f, .44f - k * .04f }, { .16f, .38f - k * .04f } }, 12);
    egg(V(0, -3.0f, 0), V(.42f, .42f, .42f), 9, 14);
    end(Z_THIGH);
    begin(Z_SHIN); // 3 m more, ending in the foot of a bathtub
    use(V(.42f, .30f, .20f), 1);
    turn(V(0, 0, 0), V(0, -1, 0), { { 0, .30f }, { 1.2f, .34f }, { 2.5f, .20f } }, 10);
    shine = 80;
    use(brass, 1);
    turn(V(0, -2.35f, 0), V(0, -1, 0), { { 0, .25f }, { .10f, .30f }, { .30f, .34f }, { .5f, .40f }, { .6f, .30f } }, 14, true);
    egg(V(0, -2.90f, -.10f), V(.34f, .20f, .36f), 8, 14);
    for (int k = 0; k < 4; k++) {
        float a = k == 3 ? PI : (k - 1) * .62f;
        vec3 o = V(sinf(a), 0, -cosf(a));
        sweep({ V(0, -2.70f, 0) + o * .20f, V(0, -2.66f, 0) + o * .55f, V(0, -2.84f, 0) + o * .80f, V(0, -3.03f, 0) + o * .86f }, .16f, .05f, 9);
    }
    end(Z_SHIN);
}

inline void ModelBuilder::gear() {
    const vec3 chrome = V(.74f, .77f, .82f), black = V(.10f, .10f, .12f), cream = V(.96f, .92f, .82f), white = V(.95f, .95f, .93f),
               red = V(.88f, .17f, .15f), brass = V(.90f, .68f, .26f), ink = V(.05f, .05f, .07f), yellow = V(.98f, .76f, .14f),
               blue = V(.20f, .44f, .80f), pink = V(.98f, .46f, .60f);

    begin(W_NAILER); // the muzzle is at (0, .02, -.36)
    shine = 40;
    use(yellow, 1);
    turn(V(0, .06f, .14f), V(0, 0, -1), { { -.03f, 0 }, { -.03f, .055f }, { 0, .078f }, { .20f, .078f }, { .26f, .055f }, { .26f, 0 } }, 14);
    rbox(V(0, .035f, -.02f), V(.050f, .045f, .11f), .02f);
    use(black, 1);
    turn(V(0, .06f, .16f), V(0, 0, 1), { { 0, .06f }, { .03f, .055f }, { .04f, 0 } }, 14);
    for (int k = 0; k < 3; k++) turn(V(0, .06f, .10f - k * .05f), V(0, 0, -1), { { 0, .078f }, { .002f, .084f }, { .018f, .084f }, { .02f, .078f } }, 14);
    slab({ { .13f, .02f }, { .05f, .02f }, { .085f, -.20f }, { .165f, -.20f } }, -.030f, .030f, .012f);
    rbox(V(0, -.215f, .125f), V(.036f, .022f, .055f), .015f);
    use(red, 1);
    rbox(V(0, -.035f, .035f), V(.012f, .028f, .012f), .008f);
    use(V(.34f, .36f, .40f), 1);
    slab({ { -.13f, .01f }, { -.20f, .01f }, { -.02f, -.22f }, { .05f, -.22f } }, -.018f, .018f, .006f);
    shine = 80;
    use(chrome, 1);
    turn(V(0, .025f, -.12f), V(0, 0, -1), { { 0, .034f }, { .12f, .030f }, { .13f, .020f }, { .24f, .016f }, { .24f, .008f }, { .20f, 0 } }, 12);
    end(W_NAILER);

    begin(W_PLATE); // flat, turns round y
    shine = 40;
    use(white, 1);
    turn(V(0, -.012f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .11f }, { .012f, .13f }, { .034f, .235f }, { .040f, .235f }, { .020f, .14f }, { .012f, .12f }, { .012f, 0 } }, 24);
    use(blue, 1);
    turn(V(0, -.012f, 0), V(0, 1, 0), { { .0335f, .200f }, { .0405f, .228f } }, 24);
    for (int k = 0; k < 8; k++) egg(V(cosf(k * PI / 4) * .165f, .012f, sinf(k * PI / 4) * .165f), V(.014f, .005f, .014f), 4, 6);
    for (int k = 0; k < 5; k++) egg(V(cosf(k * 1.257f) * .04f, .003f, sinf(k * 1.257f) * .04f), V(.026f, .005f, .026f), 4, 7);
    use(yellow, 1);
    egg(V(0, .004f, 0), V(.02f, .007f, .02f), 4, 7);
    end(W_PLATE);

    begin(W_ZAPPER);
    shine = 40;
    use(black, 1);
    turn(V(0, .13f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .15f }, { .02f, .155f }, { .06f, .09f }, { .09f, .05f }, { .10f, 0 } }, 16);
    turn(V(0, -.20f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .11f }, { .02f, .14f }, { .05f, .14f }, { .05f, 0 } }, 16);
    shine = 80;
    use(chrome, 1);
    torus(V(0, .27f, 0), V(0, 0, 1), .045f, .008f, 14, 5);
    for (int k = 0; k < 14; k++) cyl(V(cosf(k * PI / 7) * .125f, -.16f, sinf(k * PI / 7) * .125f), V(cosf(k * PI / 7) * .125f, .14f, sinf(k * PI / 7) * .125f), .004f, .004f, 4, false);
    for (int k = 0; k < 3; k++) torus(V(0, -.09f + k * .08f, 0), V(0, 1, 0), .125f, .004f, 16, 4);
    on(V(.66f, .44f, 1), 1);
    for (int s = -1; s <= 1; s += 2) turn(V(s * .04f, -.15f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .026f }, { .28f, .026f }, { .28f, 0 } }, 9);
    off();
    end(W_ZAPPER);

    begin(W_BOWL);
    shine = 40;
    use(V(.30f, .12f, .52f), 1);
    egg(V(0, 0, 0), V(.22f, .22f, .22f), 14, 20);
    use(V(.62f, .30f, .80f), 1);
    r = 21;
    for (int k = 0; k < 7; k++) {
        std::vector<vec3> s;
        vec3 a = norm(V(rr(-1, 1), rr(-1, 1), rr(-1, 1))), b = norm(cross(a, V(rr(-1, 1), 1, rr(-1, 1))));
        for (int j = 0; j < 6; j++) s.push_back(norm(a + b * (j * .22f) + V(0, 0, sinf(j * 1.7f) * .15f)) * .2165f);
        sweep(s, .012f, .004f, 5);
    }
    use(ink, 1);
    for (int k = 0; k < 3; k++) {
        vec3 d = norm(V(k == 2 ? 0 : k ? .22f : -.22f, k == 2 ? .20f : .58f, -.80f));
        turn(d * .2185f, d, { { 0, .030f }, { .003f, .028f }, { .003f, 0 } }, 10);
    }
    end(W_BOWL);

    begin(W_ROCKET); // flies to -z
    shine = 40;
    use(red, 1);
    turn(V(0, 0, .12f), V(0, 0, -1), { { 0, 0 }, { 0, .055f }, { .32f, .055f } }, 14);
    use(yellow, 1);
    for (int k = 0; k < 3; k++) turn(V(0, 0, .08f - k * .10f), V(0, 0, -1), { { 0, .055f }, { .002f, .059f }, { .035f, .059f }, { .037f, .055f } }, 14);
    use(blue, 1);
    turn(V(0, 0, -.20f), V(0, 0, -1), { { 0, .055f }, { 0, .078f }, { .16f, 0 } }, 14);
    use(V(.76f, .58f, .36f), 1);
    cyl(V(.062f, 0, -.10f), V(.062f, 0, .52f), .010f, .010f, 5);
    use(cream, 1);
    sweep({ V(0, 0, .12f), V(.01f, -.01f, .17f), V(-.01f, .01f, .21f) }, .007f, .007f, 5);
    end(W_ROCKET);

    begin(W_RECORD); // turns round y
    shine = 40;
    use(V(.07f, .07f, .09f), 1);
    turn(V(0, -.006f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .30f }, { .012f, .30f }, { .012f, 0 } }, 30);
    use(V(.17f, .17f, .21f), 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 6; k++) turn(V(0, s * .0062f, 0), V(0, (float)s, 0), { { 0, .135f + k * .027f }, { .0015f, .140f + k * .027f }, { 0, .145f + k * .027f } }, 30);
    use(V(.98f, .50f, .16f), 1);
    for (int s = -1; s <= 1; s += 2) turn(V(0, s * .006f, 0), V(0, (float)s, 0), { { 0, .105f }, { .003f, .105f }, { .003f, .018f } }, 24);
    use(cream, 1);
    for (int s = -1; s <= 1; s += 2) turn(V(0, s * .009f, 0), V(0, (float)s, 0), { { 0, .06f }, { .001f, .055f }, { .001f, .018f } }, 20);
    end(W_RECORD);

    begin(W_FLAMINGO); // a meter of plastic, on two wires
    shine = 40;
    use(pink, 1);
    egg(V(0, .58f, .04f), V(.13f, .13f, .21f), 10, 14);
    sweep({ V(0, .62f, .20f), V(0, .64f, .30f), V(0, .60f, .38f) }, .07f, .015f, 8, .6f);
    sweep({ V(0, .62f, -.12f), V(0, .72f, -.23f), V(0, .86f, -.22f), V(0, .96f, -.13f), V(0, 1.06f, -.14f), V(0, 1.10f, -.23f) }, .062f, .042f, 10);
    egg(V(0, 1.10f, -.25f), V(.058f, .055f, .075f), 8, 12);
    use(pink * .84f, 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 3; k++) sweep({ V(s * .115f, .63f - k * .045f, -.06f), V(s * .145f, .60f - k * .045f, .08f), V(s * .10f, .58f - k * .03f, .24f) }, .045f, .012f, 7, .35f, V((float)s, 0, 0));
    use(cream, 1);
    sweep({ V(0, 1.095f, -.31f), V(0, 1.075f, -.36f) }, .034f, .028f, 8);
    use(black, 1);
    sweep({ V(0, 1.07f, -.365f), V(0, 1.035f, -.390f), V(0, 1.00f, -.385f) }, .027f, .008f, 8);
    for (int s = -1; s <= 1; s += 2) eye(V(s * .042f, 1.12f, -.27f), .020f, V((float)s, 0, -.6f), 0, 0, pink);
    shine = 80;
    use(chrome * .8f, 1);
    for (int s = -1; s <= 1; s += 2) cyl(V(s * .045f, .50f, .04f), V(s * .06f, -.15f, .04f), .010f, .010f, 6);
    end(W_FLAMINGO);

    begin(W_BOOMBOX);
    shine = 40;
    use(V(.80f, .82f, .86f), 1);
    rbox(V(0, 0, 0), V(.30f, .155f, .085f), .025f);
    use(black, 1);
    rbox(V(0, -.01f, -.078f), V(.285f, .115f, .015f), .01f);
    for (int s = -1; s <= 1; s += 2) {
        shine = 80;
        use(chrome, 1);
        torus(V(s * .18f, -.012f, -.095f), V(0, 0, 1), .092f, .010f, 20, 6);
        shine = 0;
        use(V(.18f, .18f, .21f), 1);
        turn(V(s * .18f, -.012f, -.094f), V(0, 0, 1), { { 0, .090f }, { .035f, .04f }, { .030f, 0 } }, 18);
        use(red, 1);
        egg(V(s * .18f, -.012f, -.072f), V(.032f, .032f, .022f), 6, 12);
    }
    shine = 40;
    use(V(.55f, .58f, .64f), 1);
    rbox(V(0, -.03f, -.095f), V(.070f, .050f, .010f), .008f);
    on(V(.30f, .90f, .95f), 1);
    box(-.055f, .045f, -.103f, .055f, .068f, -.09f);
    off();
    static const vec3 BT[4] = { { .88f, .17f, .15f }, { .98f, .76f, .14f }, { .30f, .70f, .35f }, { .95f, .95f, .93f } };
    for (int k = 0; k < 4; k++) {
        use(BT[k], 1);
        rbox(V(-.054f + k * .036f, .165f, -.03f), V(.014f, .014f, .02f), .006f);
    }
    use(black, 1);
    sweep({ V(-.24f, .14f, .02f), V(-.24f, .235f, .02f), V(-.20f, .255f, .02f), V(.20f, .255f, .02f), V(.24f, .235f, .02f), V(.24f, .14f, .02f) }, .016f, .016f, 7);
    shine = 80;
    use(chrome, 1);
    cyl(V(.26f, .15f, .06f), V(.40f, .42f, .06f), .005f, .003f, 5);
    end(W_BOOMBOX);

    begin(W_PAINT);
    shine = 80;
    use(chrome, 1);
    turn(V(0, -.17f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .145f }, { .01f, .152f }, { .02f, .145f }, { .32f, .145f }, { .33f, .155f }, { .345f, .150f }, { .345f, .125f }, { .30f, .125f } }, 20);
    shine = 40;
    use(V(.30f, .78f, .42f), 1);
    turn(V(0, -.17f, 0), V(0, 1, 0), { { .05f, .147f }, { .27f, .147f } }, 20);
    turn(V(0, .148f, 0), V(0, 1, 0), { { 0, .126f }, { .004f, 0 } }, 20);
    for (int k = 0; k < 6; k++) {
        float a = k * 1.05f + .3f, L = .06f + .05f * ((k * 7) % 4);
        vec3 o = V(cosf(a), 0, sinf(a));
        sweep({ o * .125f + V(0, .165f, 0), o * .158f + V(0, .165f, 0), o * .158f + V(0, .165f - L, 0) }, .024f, .017f, 7);
    }
    use(white, 1);
    turn(V(0, -.01f, -.140f), V(0, 0, -1), { { 0, .055f }, { .010f, .052f }, { .012f, 0 } }, 14);
    shine = 80;
    use(chrome, 1);
    sweep({ V(-.15f, .10f, 0), V(-.17f, .25f, 0), V(-.10f, .34f, 0), V(0, .37f, 0), V(.10f, .34f, 0), V(.17f, .25f, 0), V(.15f, .10f, 0) }, .006f, .006f, 5);
    end(W_PAINT);

    begin(W_HIVE);
    shine = 0;
    for (int k = 0; k < 7; k++) {
        use(V(.90f, .66f, .28f) * (k & 1 ? .90f : 1.05f), 1);
        torus(V(0, -.16f + k * .058f, 0), V(0, 1, 0), .15f * sqrtf(tmax(.02f, 1 - powf(k / 6.6f, 2.4f))), .036f, 18, 7);
    }
    egg(V(0, .20f, 0), V(.05f, .035f, .05f), 6, 10);
    use(V(.74f, .50f, .20f), 1);
    turn(V(0, -.19f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .17f }, { .30f, .10f } }, 14);
    use(ink, 1);
    egg(V(0, -.09f, -.180f), V(.045f, .040f, .02f), 6, 12);
    shine = 40;
    use(V(1, .70f, .12f), 1);
    sweep({ V(.09f, .06f, -.155f), V(.10f, -.02f, -.180f), V(.10f, -.12f, -.182f) }, .020f, .028f, 7);
    sweep({ V(-.10f, .0f, -.165f), V(-.11f, -.07f, -.175f) }, .016f, .022f, 7);
    end(W_HIVE);

    begin(W_NAIL); // point to -z
    shine = 80;
    use(chrome, 1);
    turn(V(0, 0, .12f), V(0, 0, -1), { { 0, 0 }, { 0, .026f }, { .014f, .026f }, { .014f, .010f }, { .22f, .010f }, { .26f, 0 } }, 7);
    end(W_NAIL);
    begin(W_BEE);
    shine = 40;
    use(yellow, 1);
    egg(V(0, 0, 0), V(.055f, .052f, .085f), 7, 10);
    use(ink, 1);
    for (int k = 0; k < 2; k++) turn(V(0, 0, -.005f + k * .038f), V(0, 0, 1), { { 0, .055f - k * .008f }, { .009f, .057f - k * .010f }, { .018f, .052f - k * .010f } }, 10);
    turn(V(0, 0, .08f), V(0, 0, 1), { { 0, .012f }, { .04f, 0 } }, 6);
    for (int s = -1; s <= 1; s += 2) egg(V(s * .028f, .018f, -.070f), V(.018f, .020f, .014f), 5, 7);
    use(V(.86f, .94f, 1), 1);
    for (int s = -1; s <= 1; s += 2) sweep({ V(s * .02f, .05f, 0), V(s * .08f, .09f, .02f), V(s * .13f, .10f, .05f) }, .014f, .034f, 7, .12f);
    end(W_BEE);
    begin(W_PIN);
    shine = 40;
    use(white, 1);
    turn(V(0, 0, 0), V(0, 1, 0), { { 0, 0 }, { 0, .055f }, { .06f, .085f }, { .16f, .105f }, { .28f, .080f }, { .37f, .048f }, { .43f, .048f }, { .50f, .058f }, { .55f, .040f }, { .57f, 0 } }, 16, true);
    use(red, 1);
    for (int k = 0; k < 2; k++) torus(V(0, .355f + k * .035f, 0), V(0, 1, 0), .049f, .008f, 16, 5);
    end(W_PIN);
    begin(W_SHARD);
    shine = 40;
    use(white, 1);
    plate({ { -.07f, -.06f }, { .08f, -.04f }, { .02f, .11f } }, -.01f, .01f);
    use(blue, 1);
    plate({ { -.06f, -.055f }, { .07f, -.037f }, { .06f, -.01f }, { -.05f, -.025f } }, -.012f, .012f);
    end(W_SHARD);

    // --- passives
    begin(P_SAUCE);
    shine = 40;
    use(V(.80f, .12f, .06f), 1);
    turn(V(0, -.24f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .09f }, { .02f, .10f }, { .24f, .10f }, { .32f, .045f }, { .38f, .040f } }, 16);
    use(V(.24f, .62f, .26f), 1);
    turn(V(0, .14f, 0), V(0, 1, 0), { { 0, .048f }, { .09f, .044f }, { .11f, .02f }, { .11f, 0 } }, 14);
    use(yellow, 1);
    turn(V(0, -.24f, 0), V(0, 1, 0), { { .05f, .102f }, { .20f, .102f } }, 16);
    use(red, 1);
    sweep({ V(-.035f, -.07f, -.104f), V(0, -.115f, -.106f), V(.045f, -.15f, -.100f) }, .024f, .006f, 7);
    end(P_SAUCE);
    begin(P_COFFEE);
    shine = 40;
    use(white, 1);
    turn(V(0, -.16f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .11f }, { .02f, .13f }, { .26f, .14f }, { .27f, .13f }, { .23f, .125f } }, 18);
    torus(V(.18f, -.03f, 0), V(0, 0, 1), .068f, .022f, 16, 7);
    use(V(.26f, .13f, .07f), 1);
    turn(V(0, .075f, 0), V(0, 1, 0), { { 0, .126f }, { .002f, 0 } }, 18);
    use(V(.80f, .60f, .42f), 1);
    torus(V(0, .078f, 0), V(0, 1, 0), .06f, .006f, 14, 4);
    use(red, 1);
    egg(V(0, -.03f, -.133f), V(.045f, .045f, .012f), 6, 12);
    end(P_COFFEE);
    begin(P_LENS);
    shine = 80;
    use(brass, 1);
    torus(V(-.05f, .06f, 0), V(0, 0, 1), .15f, .022f, 24, 8);
    shine = 40;
    use(V(.66f, .86f, .94f), 1);
    egg(V(-.05f, .06f, 0), V(.14f, .14f, .025f), 8, 18);
    use(V(.42f, .20f, .12f), 1);
    sweep({ V(.075f, -.065f, 0), V(.20f, -.19f, 0) }, .024f, .034f, 9);
    on(V(1, 1, 1), 1);
    sweep({ V(-.13f, .10f, -.022f), V(-.09f, .14f, -.022f) }, .010f, .010f, 5);
    off();
    end(P_LENS);
    begin(P_BATTERY);
    shine = 40;
    use(V(.13f, .13f, .15f), 1);
    turn(V(0, -.20f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .10f }, { .01f, .11f }, { .24f, .11f } }, 18);
    use(V(.93f, .56f, .18f), 1);
    turn(V(0, .04f, 0), V(0, 1, 0), { { 0, .11f }, { .13f, .11f }, { .14f, .10f }, { .14f, 0 } }, 18);
    shine = 80;
    use(chrome, 1);
    turn(V(0, .18f, 0), V(0, 1, 0), { { 0, .045f }, { .04f, .042f }, { .04f, 0 } }, 12);
    use(yellow, 1);
    shine = 0;
    plate({ { .02f, .02f }, { -.05f, -.07f }, { -.005f, -.07f }, { -.02f, -.16f }, { .05f, -.05f }, { .005f, -.05f } }, -.118f, -.105f);
    end(P_BATTERY);
    begin(P_BAG);
    shine = 0;
    use(V(.62f, .20f, .62f), 1);
    rbox(V(0, -.03f, 0), V(.21f, .13f, .085f), .07f);
    use(V(.18f, .72f, .70f), 1);
    rbox(V(0, -.075f, -.075f), V(.15f, .065f, .035f), .03f);
    use(yellow, 1);
    sweep({ V(-.16f, .035f, -.080f), V(0, .055f, -.088f), V(.16f, .035f, -.080f) }, .008f, .008f, 5);
    egg(V(.17f, .02f, -.085f), V(.016f, .026f, .012f), 5, 8);
    use(black, 1);
    sweep({ V(-.20f, .0f, 0), V(-.28f, .10f, .05f), V(-.16f, .22f, .10f), V(.16f, .22f, .10f), V(.28f, .10f, .05f), V(.20f, .0f, 0) }, .026f, .026f, 7, .4f);
    end(P_BAG);
    begin(P_SODA);
    shine = 40;
    use(red, 1);
    turn(V(0, -.21f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .095f }, { .33f, .135f } }, 18);
    use(white, 1);
    turn(V(0, -.21f, 0), V(0, 1, 0), { { .12f, .111f }, { .21f, .1215f } }, 18);
    turn(V(0, .12f, 0), V(0, 1, 0), { { 0, .135f }, { 0, .148f }, { .02f, .148f }, { .035f, .12f }, { .035f, 0 } }, 18);
    use(V(.30f, .70f, .90f), 1);
    sweep({ V(.02f, .12f, 0), V(.03f, .27f, 0), V(.12f, .33f, 0) }, .014f, .014f, 7);
    end(P_SODA);
    begin(P_BANDAID);
    at(V(0, 0, 0), 0, 0, .6f);
    shine = 0;
    use(V(.90f, .66f, .48f), 1);
    rbox(V(0, 0, 0), V(.24f, .080f, .020f), .02f);
    use(V(.97f, .84f, .72f), 1);
    rbox(V(0, 0, -.008f), V(.075f, .068f, .020f), .012f);
    use(V(.66f, .42f, .28f), 1);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 6; k++) egg(V(s * (.12f + (k % 3) * .035f), (k / 3) * .05f - .025f, -.020f), V(.007f, .007f, .003f), 4, 6);
    end(P_BANDAID);
    begin(P_TINHAT);
    shine = 80;
    use(chrome, 1);
    turn(V(0, -.10f, 0), V(0, 1, 0), { { .0f, .20f }, { -.01f, .245f }, { .02f, .235f }, { .045f, .16f }, { .12f, .135f }, { .20f, .09f }, { .27f, .035f }, { .32f, .012f }, { .33f, 0 } }, 9);
    turn(V(.0f, .20f, 0), V(.3f, 1, 0), { { 0, .02f }, { .07f, .012f }, { .10f, 0 } }, 6);
    end(P_TINHAT);
    begin(P_SHOES);
    for (int s = -1; s <= 1; s += 2) {
        at(V(s * .10f, -.03f, s * .04f), .5f, 0);
        shine = 40;
        use(V(.20f, .66f, .90f), 1);
        egg(V(0, 0, -.06f), V(.070f, .062f, .145f), 8, 12);
        turn(V(0, -.01f, .055f), V(0, 1, 0), { { 0, .066f }, { .10f, .062f }, { .12f, .068f }, { .12f, .05f } }, 12);
        use(white, 1);
        rbox(V(0, -.055f, -.035f), V(.076f, .022f, .165f), .02f);
        for (int k = 0; k < 3; k++) cyl(V(-.035f, .060f - k * .010f, -.055f - k * .035f), V(.035f, .060f - k * .010f, -.055f - k * .035f), .007f, .007f, 5);
        use(red, 1);
        rbox(V(0, .02f, .120f), V(.022f, .055f, .010f), .008f);
    }
    end(P_SHOES);
    begin(P_SPRING);
    shine = 80;
    use(chrome, 1);
    {
        std::vector<vec3> s;
        for (int k = 0; k <= 48; k++) s.push_back(V(cosf(k * PI / 6) * .11f, -.15f + k * .0063f, sinf(k * PI / 6) * .11f));
        sweep(s, .018f, .018f, 7);
    }
    shine = 40;
    use(red, 1);
    turn(V(0, .155f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .15f }, { .035f, .15f }, { .045f, .13f }, { .045f, 0 } }, 18);
    turn(V(0, -.205f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .15f }, { .035f, .15f }, { .035f, 0 } }, 18);
    end(P_SPRING);
    begin(P_MAGNET);
    at(V(0, 0, 0), 0, 0, .5f);
    shine = 40;
    use(red, 1);
    {
        std::vector<vec3> s;
        s.push_back(V(-.13f, .10f, 0));
        for (int k = 0; k <= 10; k++) s.push_back(V(-cosf(k * PI / 10) * .13f, -.02f - sinf(k * PI / 10) * .13f, 0));
        s.push_back(V(.13f, .10f, 0));
        sweep(s, .050f, .050f, 9);
    }
    shine = 80;
    use(chrome, 1);
    for (int s = -1; s <= 1; s += 2) turn(V(s * .13f, .08f, 0), V(0, 1, 0), { { 0, .053f }, { .10f, .053f }, { .10f, 0 } }, 12);
    end(P_MAGNET);
    begin(P_HORSESHOE);
    shine = 80;
    use(brass, 1);
    {
        std::vector<vec3> s;
        for (int k = 0; k <= 16; k++) {
            float a = -PI * .5f - PI * .82f + k * PI * 1.64f / 16;
            s.push_back(V(cosf(a) * .15f, sinf(a) * .18f + .02f, 0));
        }
        sweep(s, .048f, .048f, 9, .45f, V(0, 0, 1));
        use(ink, 1);
        for (int k = 2; k < 15; k += 2) egg(s[k] + V(0, 0, -.022f), V(.011f, .011f, .008f), 4, 6);
    }
    end(P_HORSESHOE);

    // --- pickups and things standing about
    begin(I_GEM); // white: tinted by what it is worth
    glow = true;
    for (int k = 0; k < 6; k++) {
        float a = 2 * PI * k / 6, b = 2 * PI * (k + 1) / 6;
        vec3 p = V(cosf(a) * .11f, 0, sinf(a) * .11f), q = V(cosf(b) * .11f, 0, sinf(b) * .11f);
        use(V(1, 1, 1) * (k & 1 ? .74f : 1.0f));
        tri(p, q, V(0, .20f, 0), p + q);
        use(V(1, 1, 1) * (k & 1 ? .50f : .66f));
        tri(p, q, V(0, -.20f, 0), p + q);
    }
    off();
    end(I_GEM);
    begin(I_COIN); // stands on edge
    shine = 80;
    use(brass, 1);
    turn(V(0, 0, -.018f), V(0, 0, 1), { { 0, 0 }, { 0, .11f }, { -.006f, .115f }, { -.006f, .135f }, { .042f, .135f }, { .042f, .115f }, { .036f, .11f }, { .036f, 0 } }, 18);
    use(V(1, .86f, .42f), 1);
    for (int s = -1; s <= 1; s += 2) {
        box(-.045f, .035f, s * .022f - .004f, .045f, .055f, s * .022f + .004f); // a Z
        box(-.045f, -.055f, s * .022f - .004f, .045f, -.035f, s * .022f + .004f);
        cyl(V(-.035f, -.045f, s * .022f), V(.035f, .045f, s * .022f), .010f, .010f, 4);
    }
    end(I_COIN);
    begin(I_BOX); // lost and found
    use(V(.72f, .52f, .32f), 1);
    rbox(V(0, .26f, 0), V(.44f, .25f, .32f), .015f);
    use(V(.18f, .12f, .10f), 1);
    box(-.40f, .505f, -.28f, .40f, .512f, .28f);
    shine = 40;
    use(V(.88f, .76f, .46f), 1);
    box(-.06f, .02f, -.326f, .06f, .515f, .326f);
    shine = 0;
    on(V(1, .80f, .30f), 1);
    box(-.36f, .508f, -.24f, .36f, .518f, .24f);
    off();
    use(V(.35f, .20f, .12f), 1);
    for (int s = -1; s <= 1; s += 2) {
        rbox(V(s * .44f, .33f, 0), V(.008f, .035f, .09f), .006f);
        sweep({ V(s * .17f - .06f, .30f, -.328f), V(s * .17f - .05f, .37f, -.328f), V(s * .17f + .04f, .37f, -.328f), V(s * .17f + .05f, .30f, -.328f), V(s * .17f, .25f, -.328f), V(s * .17f, .20f, -.328f) }, .013f, .013f, 5);
        egg(V(s * .17f, .145f, -.328f), V(.018f, .018f, .008f), 5, 7);
    }
    end(I_BOX);
    begin(I_LID); // a flap, hinged at the origin toward +x
    use(V(.78f, .57f, .36f), 1);
    rbox(V(.21f, 0, 0), V(.21f, .010f, .32f), .008f);
    end(I_LID);
    begin(I_BURGER);
    shine = 40;
    use(V(.86f, .54f, .22f), 1);
    turn(V(0, .0f, 0), V(0, 1, 0), { { 0, 0 }, { 0, .19f }, { .03f, .21f }, { .07f, .20f } }, 18);
    use(V(.34f, .17f, .10f), 1);
    turn(V(0, .07f, 0), V(0, 1, 0), { { 0, .20f }, { .02f, .22f }, { .06f, .215f }, { .07f, .19f } }, 18);
    use(V(.98f, .76f, .20f), 1);
    rbox(V(0, .148f, 0), V(.185f, .009f, .185f), .008f);
    use(V(.42f, .74f, .26f), 1);
    for (int k = 0; k < 11; k++) egg(V(cosf(k * .571f) * .19f, .168f + (k & 1) * .008f, sinf(k * .571f) * .19f), V(.055f, .013f, .055f), 5, 8);
    use(red, 1);
    turn(V(0, .175f, 0), V(0, 1, 0), { { 0, .19f }, { .025f, .19f } }, 18);
    use(V(.90f, .58f, .25f), 1);
    egg(V(0, .20f, 0), V(.215f, .14f, .215f), 7, 18, 0, .5f);
    use(cream, 1);
    for (int k = 0; k < 14; k++) {
        float a = k * 2.4f, q = .04f + k * .010f, y = sqrtf(tmax(0.0f, 1 - q * q / (.215f * .215f))) * .14f;
        egg(V(cosf(a) * q, .203f + y, sinf(a) * q), V(.011f, .007f, .016f), 4, 6);
    }
    end(I_BURGER);

    begin(I_VENDING);
    shine = 40;
    use(red, 1);
    rbox(V(0, 1.0f, 0), V(.50f, .98f, .40f), .05f);
    use(black, 1);
    rbox(V(0, .08f, 0), V(.48f, .08f, .38f), .02f);
    on(V(.86f, .94f, 1), 1);
    box(-.42f, .72f, -.412f, .20f, 1.72f, -.38f);
    on(V(1, .90f, .55f), 1);
    box(-.42f, 1.76f, -.412f, .42f, 1.90f, -.38f);
    off();
    static const vec3 CAN[6] = { { .88f, .20f, .18f }, { .18f, .50f, .85f }, { .98f, .72f, .14f }, { .30f, .68f, .32f }, { .92f, .46f, .16f }, { .60f, .28f, .70f } };
    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 5; x++) {
            use(CAN[(x + y * 2) % 6], 1);
            turn(V(-.35f + x * .12f, .77f + y * .24f, -.425f), V(0, 1, 0), { { 0, .040f }, { .01f, .045f }, { .14f, .045f }, { .15f, .036f }, { .15f, 0 } }, 9);
        }
        use(chrome, 1);
        box(-.42f, .745f + y * .24f, -.47f, .20f, .765f + y * .24f, -.40f);
    }
    use(ink, 1);
    rbox(V(-.10f, .42f, -.40f), V(.28f, .10f, .02f), .015f);
    use(V(.74f, .76f, .80f), 1);
    rbox(V(.32f, 1.22f, -.405f), V(.075f, .20f, .015f), .01f);
    use(ink, 1);
    box(.285f, 1.30f, -.425f, .355f, 1.315f, -.41f);
    on(V(.40f, 1, .55f), 1);
    box(.27f, 1.36f, -.425f, .37f, 1.39f, -.41f);
    off();
    use(red * .7f, 1);
    for (int k = 0; k < 6; k++) rbox(V(.295f + (k & 1) * .05f, 1.08f + (k / 2) * .05f, -.425f), V(.015f, .015f, .008f), .006f);
    end(I_VENDING);
    begin(I_PHONE); // a booth with a ringing phone in it
    shine = 40;
    use(V(.16f, .36f, .62f), 1);
    rbox(V(0, .06f, 0), V(.52f, .06f, .52f), .02f);
    rbox(V(0, 2.28f, 0), V(.54f, .16f, .54f), .05f);
    for (int k = 0; k < 4; k++) rbox(V(k & 1 ? .47f : -.47f, 1.15f, k & 2 ? .47f : -.47f), V(.045f, 1.05f, .045f), .015f);
    for (int e = -1; e <= 1; e += 2) {
        box(e * .47f - .015f, .55f, -.45f, e * .47f + .015f, .62f, .45f);
        box(e * .47f - .015f, 1.35f, -.45f, e * .47f + .015f, 1.40f, .45f);
    }
    box(-.45f, .1f, .46f, .45f, 2.2f, .49f);
    on(V(1, .94f, .74f), 1);
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2;
        vec3 o = V(sinf(a), 0, -cosf(a)), t = V(-o.z, 0, o.x);
        vec3 c = V(0, 2.28f, 0) + o * .546f;
        quad(c - t * .38f - V(0, .09f, 0), c + t * .38f - V(0, .09f, 0), c + t * .38f + V(0, .09f, 0), c - t * .38f + V(0, .09f, 0), o);
    }
    off();
    shine = 80;
    use(V(.48f, .50f, .55f), 1);
    rbox(V(0, 1.38f, .36f), V(.17f, .27f, .09f), .03f);
    use(chrome, 1);
    rbox(V(.05f, 1.40f, .262f), V(.075f, .085f, .012f), .01f);
    use(ink, 1);
    for (int k = 0; k < 12; k++) rbox(V(.01f + (k % 3) * .04f, 1.345f + (k / 3) * .037f, .246f), V(.012f, .012f, .006f), .004f);
    shine = 40;
    use(black, 1);
    sweep({ V(-.11f, 1.24f, .24f), V(-.12f, 1.30f, .22f), V(-.12f, 1.46f, .22f), V(-.11f, 1.52f, .24f) }, .030f, .030f, 8);
    egg(V(-.11f, 1.23f, .245f), V(.040f, .035f, .040f), 6, 9);
    egg(V(-.11f, 1.53f, .245f), V(.040f, .035f, .040f), 6, 9);
    sweep({ V(-.11f, 1.20f, .26f), V(-.14f, .98f, .25f), V(-.02f, .90f, .28f), V(.05f, 1.12f, .32f) }, .010f, .010f, 5);
    end(I_PHONE);

    // --- who else is up at this hour
    begin(A_CAT); // gray, so it can be tinted. walking
    use(V(.90f, .90f, .90f));
    egg(V(0, .235f, .03f), V(.075f, .080f, .185f), 9, 12);
    egg(V(0, .260f, -.10f), V(.070f, .080f, .090f), 8, 12);
    egg(V(0, .345f, -.205f), V(.070f, .062f, .066f), 8, 12);
    egg(V(0, .325f, -.260f), V(.034f, .026f, .026f), 6, 8);
    for (int s = -1; s <= 1; s += 2) {
        fin3(V(s * .062f, .375f, -.200f), V(s * .052f, .455f, -.205f), V(s * .012f, .398f, -.200f), V(0, .1f, -1), .008f);
        for (int z = 0; z < 2; z++) sweep({ V(s * .045f, .21f, z ? .15f : -.12f), V(s * .048f, .11f, z ? .165f : -.115f), V(s * .048f, .025f, z ? .135f : -.125f), V(s * .048f, .018f, z ? .110f : -.150f) }, .030f, .018f, 7);
    }
    use(V(.80f, .36f, .38f), 1);
    egg(V(0, .336f, -.286f), V(.009f, .007f, .006f), 4, 6);
    on(V(.85f, 1, .40f), 1);
    for (int s = -1; s <= 1; s += 2) egg(V(s * .029f, .358f, -.262f), V(.013f, .014f, .007f), 5, 8);
    off();
    use(ink, 1);
    for (int s = -1; s <= 1; s += 2) egg(V(s * .029f, .358f, -.268f), V(.004f, .012f, .004f), 4, 6);
    end(A_CAT);
    begin(A_CATTAIL);
    use(V(.90f, .90f, .90f));
    sweep({ V(0, 0, 0), V(0, .05f, .08f), V(0, .16f, .12f), V(0, .26f, .10f), V(0, .31f, .14f) }, .022f, .016f, 8);
    end(A_CATTAIL);
    begin(A_BIRD);
    use(V(.62f, .64f, .70f), 1);
    egg(V(0, .02f, .02f), V(.060f, .058f, .120f), 7, 10);
    use(V(.34f, .46f, .48f), 1);
    egg(V(0, .075f, -.090f), V(.040f, .042f, .045f), 7, 9);
    use(V(.40f, .42f, .48f), 1);
    sweep({ V(0, .02f, .10f), V(0, .015f, .22f) }, .040f, .045f, 6, .2f);
    use(V(.92f, .60f, .24f), 1);
    turn(V(0, .07f, -.13f), V(0, -.2f, -1), { { 0, .014f }, { .035f, 0 } }, 6);
    for (int s = -1; s <= 1; s += 2) cyl(V(s * .022f, -.03f, .01f), V(s * .022f, -.085f, .0f), .005f, .005f, 4);
    end(A_BIRD);
    begin(A_WING); // opens to +x from the origin
    use(V(.56f, .58f, .64f), 1);
    sweep({ V(0, 0, 0), V(.10f, .015f, -.015f), V(.20f, .01f, .02f), V(.28f, 0, .08f) }, .060f, .020f, 7, .16f);
    use(V(.26f, .27f, .32f), 1);
    sweep({ V(.09f, 0, .05f), V(.20f, 0, .08f), V(.27f, 0, .12f) }, .030f, .010f, 6, .14f);
    end(A_WING);
}
