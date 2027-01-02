// more.h - the models of drums 11 to 19: flowers, fruit, minerals, seeds, toys, cutlery, tools, bits, fasteners.
// Included inside struct Models. Everything in millimeters at its real size.
static float sq(float x) { return x * x; }
static u32 mixh(u32 a, u32 b, float t) { t = clampf(t, 0, 1); u32 o = 0; for (int s = 0; s < 24; s += 8) o |= (u32)(((a >> s) & 255) * (1 - t) + ((b >> s) & 255) * t + .5f) << s; return o; }
// a closed skin like skinOf, with a color for every corner. test: turn the normals away from the middle (only right for things round their middle)
template<class F, class C> static void skinC(MB& k, int n, int mm, F P, C col, bool test = true) {
    u32 b = (u32)k.v.size(); const u32 keep = k.c;
    for (int j = 0; j <= mm; j++) for (int i = 0; i <= n; i++) { float u = j / (float)mm, a = 2 * PI * (i % n) / n, e = .004f, uu = clampf(u, .012f, .988f); vec3 p = P(u, a), du = P(uu + e, a) - P(uu - e, a), da = P(uu, a + .02f) - P(uu, a - .02f), q = cross(da, du); float l = len(q); q = l > 1e-12f ? q * (1 / l) : V(0, 1, 0); if (test && dot(q, P(uu, a)) < 0) q = -q; k.c = HEX((u32)col(u, a)); k.vt(p, q); }
    for (int j = 0; j < mm; j++) for (int i = 0; i < n; i++) { u32 e = b + j * (n + 1) + i; k.tri(e, e + n + 1, e + n + 2); k.tri(e, e + n + 2, e + 1); } k.c = keep;
}
// a petal lying along +x from the origin: len long, wide across z, cupped, widest toward the tip as tip goes to 1, th thick in the middle
template<class C> static void petal(MB& k, float len, float wide, float cup, float tip, float th, float wave, int n, int mm, C col) {
    skinC(k, n, mm, [=](float u, float a) { float s = clampf(u, 0, 1), h = wide * .5f, w = (u <= 0 || u >= 1) ? 0 : h * powf(sinf(PI * powf(s, 1 + tip)), .6f), z = w * cosf(a), zn = z / h; return V(len * s, th * .5f * sinf(a) * (w / h) + cup * zn * zn * h + wave * sinf(s * 9 + zn * 2) * s, z); }, col, false);
}
// a turned thing along y with flat ends: R(y, a) is how far out it is
template<class F> static void rev(MB& k, int n, int mm, float y0, float y1, F R) { skinOf(k, n, mm, [=](float u, float a) { float y = lerpf(y0, y1, clampf((u * mm - 1) / (mm - 2), 0, 1)), r = (u <= 0 || u >= 1) ? 0 : R(y, a); return V(r * cosf(a), y, r * sinf(a)); }); }
// cutlery: a thin closed skin from x0 to x1. sec(x): half the width, the middle of the width, thickness, height of the rim, depth of the dish, how much thinner the -z edge is
struct Sec { float w, zc, t, y, dish, edge; };
template<class F> static void flatware(MB& k, float x0, float x1, int n, int mm, u32 col, F sec) {
    skinC(k, n, mm, [=](float u, float a) { float x = lerpf(x0, x1, .5f - .5f * cosf(PI * u)); Sec s = sec(x); if (u <= 0 || u >= 1) s.w = 0; float c = cosf(a), sn = sinf(a), cc = (c < 0 ? -1 : 1) * powf(fabsf(c), .8f), th = s.t * .5f * (1 - s.edge * (1 - c) * .5f); return V(x, s.y - s.dish * (1 - cc * cc) + th * sn, s.zc + s.w * cc); }, [col](float, float) { return col; }, false);
}
static float roundEnd(float d, float r) { return sqrtf(tmax(0.f, 1 - sq(1 - clampf(d / r, 0, 1)))); }   // 0 at the very end, 1 from r inward: a half round end

static void more(MB& k, int id, int lod) {
    const M34 MM = mS(.001f), AX = mS(.001f) * mRZ(-PI / 2);   /* AX: what is turned round y lies along x */
    // ---- flowers, dried
    if (id == ME_ROSE) {
        k.mat(.8f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 20, lod ? 5 : 14, [](float u, float a) { float t = clampf(u, 0, 1), r = (u <= 0 || u >= 1) ? 0 : 4.9f * powf(sinf(PI * powf(t, .72f)), .7f), sw = a * 3 / (2 * PI) + t * 1.6f, saw = sw - floorf(sw); r *= 1 - .22f * saw * smooth(.10f, .45f, t); return V(-3.2f + 11.9f * t, r * cosf(a), r * sinf(a)); },
            [](float u, float a) { float sw = a * 3 / (2 * PI) + u * 1.6f, saw = sw - floorf(sw); return mixh(mixh(0x6e2238, 0x4a1424, u), 0x200810, smooth(.6f, 1, saw) * .9f); });
        k.col(0x2c3418); for (int i = 0; i < 5; i++) { float g = i * 2 * PI / 5 + .3f, c = cosf(g), s = sinf(g); k.tube({ V(-3.6f, 1.6f * c, 1.6f * s), V(-1.5f, 3.9f * c, 3.9f * s), V(1.2f, 5.0f * c, 5.0f * s), V(3.8f, 4.7f * c, 4.7f * s) }, { 1.0f, .9f, .6f, .1f }, lod ? 4 : 6, lod ? 2 : 3); }
        k.ball(V(-3.6f, 0, 0), V(2.0f, 2.5f, 2.5f), lod ? 6 : 10); k.col(0x5a4a30); k.cyl(V(-8.4f, 0, 0), V(-4.5f, 0, 0), .8f, .95f, lod ? 5 : 8); return;
    }
    if (id == ME_CHAMO) {
        k.mat(.75f, 0, KM_ORGANIC); const int N = 15; for (int i = 0; i < N; i++) { float g = i * 2 * PI / N + .13f * sinf(i * 7.f); k.t = MM * mRY(g) * mT(2.4f, -.2f + .25f * sinf(i * 3.f), 0) * mRZ(-.16f + .12f * sinf(i * 5.f)); petal(k, 6.0f, 2.3f, -.12f, .35f, .35f, 0, lod ? 4 : 8, lod ? 3 : 6, [](float u, float) { return mixh(0xd8d2bc, 0xf2eee2, smooth(0, .3f, u)); }); }
        k.t = MM; k.mat(.85f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 18, lod ? 4 : 10, [](float u, float a) { float th = PI * u; vec3 d = V(sinf(th) * cosf(a), cosf(th), sinf(th) * sinf(a)); float q = 1 + .07f * (noise3(d * 5.5f + V(4, 4, 4), 3) - .5f); return V(d.x * 3.5f * q, .4f + d.y * (d.y > 0 ? 2.3f : 1.2f) * q, d.z * 3.5f * q); }, [](float u, float) { return mixh(0xe0b020, 0xb88a14, u); });
        k.col(0x333c1a); k.lathe({ {0,-2.5f},{1.0f,-2.4f},{2.3f,-1.5f},{2.6f,-.6f} }, lod ? 7 : 14); return;
    }
    if (id == ME_MARI) {
        k.mat(.8f, 0, KM_ORGANIC); static const int NP[4] = { 13, 11, 9, 6 }; static const float LN[4] = { 9.6f, 8.0f, 6.2f, 4.6f }, TL[4] = { .16f, .55f, .95f, 1.3f }, Y0[4] = { -1.8f, -1.0f, -.2f, .4f };
        for (int j = 0; j < 4; j++) for (int i = 0; i < NP[j]; i++) { float g = (i + j * .5f) * 2 * PI / NP[j] + .2f * sinf(i * 5.f + j); k.t = MM * mRY(g) * mT(1.3f - j * .3f, Y0[j], 0) * mRZ(TL[j] + .1f * sinf(i * 3.f)); const u32 c1 = (i + j) & 1 ? 0xd88214 : 0xc0620e; petal(k, LN[j], 4.6f - j * .4f, .10f, .8f, .4f, .22f, lod ? 4 : 6, lod ? 3 : 9, [c1](float u, float) { return mixh(0x8a3c06, c1, smooth(0, .45f, u)); }); }
        k.t = MM; k.col(0x2e3a18); k.lathe({ {0,-4.8f},{.9f,-4.8f},{2.6f,-4.1f},{3.4f,-2.7f},{3.5f,-1.3f},{2.8f,-.7f} }, lod ? 7 : 14); return;
    }
    if (id == ME_LAV) {
        k.mat(.8f, 0, KM_ORGANIC); skinC(k, lod ? 5 : 10, lod ? 3 : 8, [](float u, float a) { float t = clampf(u, 0, 1), r = (u <= 0 || u >= 1) ? 0 : 1.08f * (.45f + .55f * powf(sinf(PI * powf(t, .6f)), .5f)) * (t > .9f ? 1 - (t - .9f) * 3 : 1) * (1 + .10f * cosf(5 * a)); return V(-2.7f + 5.1f * t, r * cosf(a), r * sinf(a)); },
            [](float u, float) { return mixh(mixh(0x7e7c6a, 0x6c5c92, smooth(.05f, .4f, u)), 0x46387e, smooth(.6f, 1, u)); }); k.col(0x5a4cae); k.ball(V(2.45f, 0, 0), .6f, lod ? 4 : 6); return;
    }
    // ---- fruit
    if (id == ME_CHERRY) {
        k.mat(.12f, 0, KM_ORGANIC); skinC(k, lod ? 10 : 28, lod ? 6 : 18, [](float u, float a) { float th = PI * u; vec3 d = V(sinf(th) * cosf(a), cosf(th), sinf(th) * sinf(a)); float r = 10.3f * (1 - .20f * expf(-sq(th / .42f)) + .035f * sinf(th) * sinf(th) * cosf(th) - .03f * expf(-sq(wrapAngle(a) / .22f)) * sinf(th)); return V(d.x * r, d.y * r * .95f, d.z * r * .93f); },
            [](float u, float a) { float th = PI * u; return mixh(mixh(0x8e0f1e, 0x5e0814, .5f + .5f * sinf(a * 2 + th * 3)), 0xb4502c, expf(-sq(th / .3f)) * .7f); });
        k.mat(.6f, 0, KM_ORGANIC).col(0x4a4a20); k.tube({ V(0, 7.6f, 0), V(.3f, 10.5f, .1f), V(1.1f, 13.6f, .5f) }, { .7f, .6f, .85f }, lod ? 4 : 7, lod ? 2 : 4); return;
    }
    if (id == ME_BLUEB) {
        k.mat(.5f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 20, lod ? 5 : 14, [](float u, float a) { float th = PI * u; vec3 d = V(sinf(th) * cosf(a), cosf(th), sinf(th) * sinf(a)); float r = 6.0f * (1 - .16f * expf(-sq(th / .30f)) + .10f * expf(-sq((th - .42f) / .10f)) * (.55f + .45f * cosf(5 * a))); return V(d.x * r, d.y * r * .9f, d.z * r); }, [](float u, float) { return mixh(0x1c2244, 0x30407a, smooth(.1f, .26f, u)); }); return;
    }
    if (id == ME_GRAPE) {
        k.mat(.14f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 20, lod ? 5 : 14, [](float u, float a) { float x = -cosf(PI * u), r = (u <= 0 || u >= 1) ? 0 : 8.3f * powf(tmax(0.f, 1 - powf(fabsf(x), 2.5f)), .5f) * (1 - .05f * x); float dm = .7f * expf(-sq((x + 1) / .06f)); return V(x * 11.4f + dm, r * cosf(a), r * sinf(a)); },
            [](float u, float a) { return mixh(mixh(0x8fae36, 0xa8bc4a, .5f + .5f * sinf(a * 2 + u * 5)), 0x6e4e2a, 1 - smooth(.02f, .07f, u)); }); k.col(0x6e4e2a).mat(.7f, 0, KM_ORGANIC); k.cyl(V(-12.6f, 0, 0), V(-11.0f, 0, 0), .75f, .95f, lod ? 4 : 7); return;
    }
    if (id == ME_KUMQ) {
        k.mat(.32f, 0, KM_ORGANIC); skinC(k, lod ? 9 : 24, lod ? 6 : 16, [](float u, float a) { float x = -cosf(PI * u), r = (u <= 0 || u >= 1) ? 0 : 10.5f * powf(tmax(0.f, 1 - powf(fabsf(x), 2.3f)), .5f); vec3 p = V(x * 15.8f, r * cosf(a), r * sinf(a)); return p * (1 + .012f * (noise3(p * .9f, 5) - .5f)); }, [](float u, float a) { return mixh(0xe8860e, 0xf09a1c, .5f + .5f * sinf(a * 3 + u * 7)); });
        k.mat(.7f, 0, KM_ORGANIC); for (int i = 0; i < 5; i++) { k.t = MM * mT(-15.7f, 0, 0) * mRX(i * 2 * PI / 5) * mRZ(1.15f); petal(k, 3.6f, 1.9f, 0, .2f, .4f, 0, lod ? 4 : 6, lod ? 2 : 4, [](float, float) { return 0x4e6a2au; }); } k.t = MM; k.col(0x5a5030); k.cyl(V(-16.8f, 0, 0), V(-15.5f, 0, 0), .8f, .9f, lod ? 4 : 7); return;
    }
    if (id == ME_STRAW) {
        auto R = [](float t) { return 12.2f * powf(sinf(PI * powf(clampf(t, 0, 1), .5f)), 1.05f); }; auto Y = [](float t) { return 10.6f - 24.2f * t; };
        k.mat(.3f, 0, KM_ORGANIC); skinC(k, lod ? 9 : 26, lod ? 6 : 18, [=](float u, float a) { float r = (u <= 0 || u >= 1) ? 0 : R(u) * (1 + .03f * cosf(3 * a + 1)); return V(r * cosf(a), Y(u), r * sinf(a)); }, [](float u, float) { return mixh(0xd4502c, 0xb81218, smooth(.01f, .07f, u)); });
        if (!lod) { k.mat(.5f, 0, KM_ORGANIC).col(0xd8c45e); for (int i = 0; i < 150; i++) { float t = .06f + .88f * powf((i + .5f) / 150, 1.25f), g = i * 2.39996f, r = R(t) * (1 + .03f * cosf(3 * g + 1)) - .22f; k.ball(V(r * cosf(g), Y(t), r * sinf(g)), V(.36f, .58f, .36f), 5); } }
        k.mat(.75f, 0, KM_ORGANIC); for (int i = 0; i < 7; i++) { k.t = MM * mT(0, 10.9f, 0) * mRY(i * 2 * PI / 7 + .2f * sinf(i * 4.f)) * mRZ(-.10f - .10f * (i & 1)); petal(k, 8.2f, 3.4f, -.10f, .15f, .4f, 0, lod ? 4 : 8, lod ? 3 : 5, [](float u, float) { return mixh(0x3e6a24, 0x5a8a30, u); }); } k.t = MM; k.col(0x4e6a2a); k.cyl(V(0, 10.3f, 0), V(.3f, 13.2f, 0), .8f, .7f, lod ? 4 : 7); return;
    }
    // ---- rocks and minerals
    if (id == ME_PYRITE) { k.mat(.3f, 1, KM_MINERAL).col(0xcdb26a); k.box(V(-.4f, -.3f, .3f), V(5.9f, 5.9f, 5.9f), lod ? 0 : .22f); k.t = MM * mT(3.5f, 3.3f, -3.4f) * mRY(.5f) * mRX(.3f); k.box(V(0, 0, 0), V(3.0f, 3.0f, 3.0f), lod ? 0 : .15f); k.t = MM * mT(-4.2f, -4.0f, 4.4f) * mRY(-.4f) * mRZ(.35f); k.box(V(0, 0, 0), V(2.1f, 2.1f, 2.1f), lod ? 0 : .12f); k.t = MM; return; }
    if (id == ME_QUARTZ) {
        static const float J[6] = { 1.0f, .9f, 1.08f, .95f, 1.05f, .88f }; auto hx = [](float r, float y) { std::vector<vec3> o; for (int i = 0; i < 6; i++) { float a = i * PI / 3 + .2f; o.push_back(V(r * J[i] * cosf(a), y, r * J[i] * sinf(a))); } return o; };
        k.mat(.08f, 0, KM_MINERAL).col(0xf4f2ec); facets(k, { { V(.5f, 13.2f, .3f) }, hx(4.4f, 6.2f) }); k.col(0xeeeae2); facets(k, { hx(4.4f, 6.2f), hx(4.5f, 0) }); k.col(0xe2ddd2); facets(k, { hx(4.5f, 0), hx(4.5f, -6) }); k.col(0xd4cec2); facets(k, { hx(4.5f, -6), hx(4.3f, -11.6f), hx(3.0f, -12.6f), { V(0, -12.8f, 0) } }); return;
    }
    if (id == ME_OBSID) { k.mat(.05f, 0, KM_MINERAL).col(0x16161a); k.lump(V(0, 0, 0), V(9.0f, 5.8f, 7.4f), .20f, 31, true, lod ? 6 : 16, 1.5f); return; }
    if (id == ME_MALA) { k.mat(.14f, 0, KM_MINERAL).col(0x1f8a5c); k.lump(V(0, 0, 0), V(8.6f, 6.3f, 7.3f), .09f, 57, false, lod ? 8 : 22, 1.2f); return; }
    if (id == ME_ROSEQ) { k.mat(.32f, 0, KM_MINERAL).col(0xe8a8b4); k.lump(V(0, 0, 0), V(8.8f, 6.8f, 7.8f), .28f, 83, false, lod ? 8 : 24, 1.7f); return; }
    // ---- seeds and legumes
    if (id == ME_CHICK) {
        k.mat(.7f, 0, KM_ORGANIC); skinC(k, lod ? 7 : 18, lod ? 5 : 12, [](float u, float a) { float th = PI * u; vec3 d = V(cosf(th), sinf(th) * cosf(a), sinf(th) * sinf(a)); float r = 4.0f * (1 + .10f * (noise3(d * 2.4f + V(5, 5, 5), 9) - .5f)) + 1.0f * expf(-sq(th / .38f)) - .35f * expf(-sq(wrapAngle(a) / .3f)) * smooth(.3f, .9f, th) * (1 - smooth(2.0f, PI, th)); return d * r; }, [](float u, float) { return mixh(0xe0c488, 0xcfae70, u); }); return;
    }
    if (id == ME_KIDNEY) { k.mat(.25f, 0, KM_BEAN); skinOf(k, lod ? 6 : 16, lod ? 5 : 13, [](float u, float a) { float x = -cosf(PI * u), r = powf(tmax(0.f, 1 - powf(fabsf(x), 2.2f)), .5f); if (u <= 0 || u >= 1) r = 0; float n = expf(-x * x * 7) * .40f * tmax(0.f, -sinf(a)); return V(x * 7.9f, r * (sinf(a) * (3.7f - n * 2.6f)) - 1.3f * x * x + .45f, r * cosf(a) * 3.4f); }); return; }
    if (id == ME_SUNF) {
        k.mat(.6f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 32, lod ? 4 : 10, [](float u, float a) { float x = -cosf(PI * u), e = (u <= 0 || u >= 1) ? 0 : sqrtf(tmax(0.f, 1 - x * x)); float wz = 3.1f * powf(e, .8f) * (1 - .30f * x), ty = 1.8f * e * (1 - .15f * x), c = cosf(a), s = sinf(a); return V(x * 5.75f, ty * s, wz * (c < 0 ? -1 : 1) * powf(fabsf(c), .8f)); },
            [lod](float u, float a) { float st = cosf(8 * a + 1.2f * sinf(u * 6)); return lod ? 0x4a4644u : mixh(0x1e1c1c, 0xd4cec0, smooth(.25f, .6f, st) * smooth(0, .12f, u) * (1 - smooth(.85f, 1, u))); }); return;
    }
    if (id == ME_PUMP) {
        k.mat(.55f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 20, lod ? 4 : 10, [](float u, float a) { float x = -cosf(PI * u), e = (u <= 0 || u >= 1) ? 0 : sqrtf(tmax(0.f, 1 - x * x)); float wz = 4.1f * powf(e, .75f) * (1 - .28f * x), c = cosf(a), s = sinf(a), ty = 1.35f * powf(e, .5f) * (.75f + .25f * c * c * c * c); return V(x * 6.75f, ty * s * powf(fabsf(s), .3f), wz * c); }, [](float, float a) { return mixh(0xe8dfc4, 0xcdbf98, smooth(.75f, .95f, fabsf(cosf(a)))); }); return;
    }
    if (id == ME_CORN) {
        k.mat(.35f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 18, lod ? 4 : 10, [](float u, float a) { float x = -cosf(PI * u), s = (x + 1) * .5f, e = (u <= 0 || u >= 1) ? 0 : powf(tmax(0.f, 1 - x * x * x * x), .5f); float wz = lerpf(1.5f, 3.75f, smooth(0, .75f, s)) * e, ty = lerpf(1.1f, 2.3f, smooth(0, .6f, s)) * e * (1 - .22f * expf(-sq((s - .72f) / .16f))), c = cosf(a), n = sinf(a); return V(x * 4.75f, ty * n, wz * (c < 0 ? -1 : 1) * powf(fabsf(c), .7f)); },
            [](float u, float) { float s = .5f - .5f * cosf(PI * u); return mixh(mixh(0xece0b4, 0xe2a416, smooth(.12f, .4f, s)), 0xf2c440, smooth(.75f, 1, s)); }); return;
    }
    if (id == ME_ALMOND) {
        k.mat(.75f, 0, KM_ORGANIC); skinC(k, lod ? 8 : 28, lod ? 5 : 14, [](float u, float a) { float x = -cosf(PI * u), e = (u <= 0 || u >= 1) ? 0 : sqrtf(tmax(0.f, 1 - x * x)); float wz = 6.5f * powf(e, .8f) * (1 - .25f * x), ty = 4.2f * e * (1 - .10f * x) * (1 + .03f * cosf(14 * a)); return V(x * 11.5f, ty * sinf(a), wz * cosf(a)); }, [](float u, float a) { return mixh(0x9a683a, 0x74482a, .5f + .5f * cosf(14 * a + 3 * sinf(u * 9))); }); return;
    }
    // ---- toys
    if (id == ME_DIE) {
        k.mat(.22f, 0, KM_PLASTIC).col(0xf2efe6); k.box(V(0, 0, 0), V(8, 8, 8), lod ? 1.2f : 1.6f); k.mat(.3f, 0, KM_PLASTIC).col(0x15171a); static const vec3 NR[6] = { {0,1,0},{1,0,0},{0,0,1},{0,0,-1},{-1,0,0},{0,-1,0} };   /* the faces 1 to 6 */
        for (int f = 0; f < 6; f++) { vec3 nn = NR[f], ux, uz; MB::frame(nn, ux, uz); M34 m = { ux, nn, uz, nn * 8.0f }; auto pip = [&](int a, int b) { k.t = MM * m * mT(a * 3.7f, 0, b * 3.7f); k.lathe({ {0,.09f},{1.3f,.09f},{1.42f,0} }, lod ? 6 : 14); }; int v = f + 1; if (v & 1) pip(0, 0); if (v > 1) { pip(-1, -1); pip(1, 1); } if (v > 3) { pip(-1, 1); pip(1, -1); } if (v == 6) { pip(-1, 0); pip(1, 0); } } k.t = MM; return;
    }
    if (id == ME_JACK) { k.mat(.3f, 1, KM_STEEL).col(0xb4b8bc); const int n = lod ? 5 : 10; k.cyl(V(-9.5f, 0, 0), V(9.5f, 0, 0), 1.5f, 1.5f, n, false); k.cyl(V(0, 0, -9.5f), V(0, 0, 9.5f), 1.5f, 1.5f, n, false); k.lathe({ {0,-13},{1.5f,-9.5f},{1.5f,9.5f},{0,13} }, n); for (int s = -1; s <= 1; s += 2) { k.ball(V(s * 10.3f, 0, 0), 2.7f, n); k.ball(V(0, 0, s * 10.3f), 2.7f, n); } k.ball(V(0, 0, 0), 2.6f, n); return; }
    if (id == ME_CAR) {
        auto top = [](float x) { float cab = smooth(-14.5f, -9.5f, x) * (1 - smooth(3.5f, 9.5f, x)); return lerpf(x < 0 ? 1.7f : 1.1f, 5.6f, cab); };
        auto at = [=](float u, float a, float& y1) { float xn = -cosf(PI * u), x = xn * 19.7f, e = (u <= 0 || u >= 1) ? 0 : powf(tmax(0.f, 1 - powf(fabsf(xn), 7)), .35f); y1 = top(x); float y0 = -3.3f, yc = (y0 + y1) * .5f, hh = (y1 - y0) * .5f, c = cosf(a), s = sinf(a), y = yc + hh * e * (s < 0 ? -1 : 1) * powf(fabsf(s), .45f), w = 8.3f * e * (1 - .05f * xn * xn); if (y > 1.5f) w *= lerpf(1, .76f, smooth(1.5f, 4.5f, y)); return V(x, y, w * (c < 0 ? -1 : 1) * powf(fabsf(c), .45f)); };
        k.mat(.16f, 0, KM_PLASTIC); skinC(k, lod ? 10 : 28, lod ? 10 : 36, [=](float u, float a) { float y1; return at(u, a, y1); }, [=](float u, float a) { float y1; vec3 p = at(u, a, y1); bool side = p.y > 2.0f && p.y < y1 - .5f && y1 > 2.6f, wind = y1 > 2.2f && y1 < 5.2f && p.y > 1.6f && sinf(a) > .2f; return side || wind ? 0x1a242au : p.y < -2.6f ? 0x2a2c2eu : 0xffffffu; });
        k.mat(.6f, 0, KM_PLASTIC); for (int i = 0; i < 4; i++) { float x = i & 1 ? 11.8f : -12.2f, z = i & 2 ? 1.f : -1.f; k.col(0x17181a); k.cyl(V(x, -2.85f, z * 6.0f), V(x, -2.85f, z * 8.5f), 2.9f, 2.9f, lod ? 7 : 16); if (!lod) { k.col(0xb8bcc0); k.cyl(V(x, -2.85f, z * 8.5f), V(x, -2.85f, z * 8.62f), 1.5f, 1.3f, 10); } }
        if (!lod) { k.mat(.2f, 0, KM_PLASTIC).col(0xf4ecc4); for (int s = -1; s <= 1; s += 2) k.bx(19.3f, -.6f, s * 5.4f, .5f, .8f, 1.3f, .2f); k.col(0xa01410); for (int s = -1; s <= 1; s += 2) k.bx(-19.4f, -.2f, s * 5.6f, .4f, .7f, 1.2f, .2f); } return;
    }
    if (id == ME_BOUNCY) { k.mat(.3f, 0, KM_PLASTIC).col(0xffffff); k.ball(V(0, 0, 0), 10, lod ? 12 : 30); return; }
    if (id == ME_TOP) {
        const int n = lod ? 9 : 28; k.mat(.25f, 1, KM_STEEL).col(0xb0b4b8); k.lathe({ {0,-14.3f},{.7f,-13.4f},{1.1f,-11.4f} }, n); k.mat(.3f, 0, KM_PLASTIC).col(0xb8241c); k.lathe({ {1.2f,-11.4f},{4.6f,-8.2f},{8.4f,-3.4f} }, n); k.mat(.5f, 0, KM_GRAIN).col(0xd8b078); k.lathe({ {8.4f,-3.4f},{10.4f,-.2f},{11.2f,2.6f} }, n);
        k.mat(.3f, 0, KM_PLASTIC).col(0x1c4a9a); k.lathe({ {11.2f,2.6f},{11.0f,4.2f},{9.8f,5.4f} }, n); k.mat(.5f, 0, KM_GRAIN).col(0xd8b078); k.lathe({ {9.8f,5.4f},{6.6f,6.6f},{3.0f,7.2f},{2.2f,8.0f},{1.7f,12.2f},{2.3f,13.6f},{2.1f,15.2f},{1.2f,15.9f},{0,16.0f} }, n); return;
    }
    // ---- cutlery
    const u32 STEEL = 0xc6c8c8;
    if (id == ME_TSPOON || id == ME_SPOON) {
        const bool big = id == ME_SPOON; const float L = big ? 178.f : 135.f, bl = big ? 62.f : 46.f, bw = big ? 41.f : 31.f, we = big ? 17.f : 13.f, wn = big ? 7.f : 5.5f, R = big ? 4.2f : 3.5f, th = big ? 2.2f : 1.8f;   /* length, bowl length and width, handle width at the end and at the neck, half the height it takes lying down, thickness */
        k.mat(.16f, 1, KM_STEEL); flatware(k, -L * .5f, L * .5f, lod ? 6 : 16, lod ? 14 : 64, STEEL, [=](float x) { Sec s; float h0 = -L * .5f, xb = L * .5f - bl, e = clampf((x - xb) / bl, 0, 1), sh = clampf((x - h0) / (xb - h0), 0, 1);
            float hw = lerpf(we, wn, smooth(.10f, .95f, sh)) * .5f * roundEnd(x - h0, we * .5f) * (1 - smooth(.05f, .5f, e)), bo = bw * .5f * powf(sinf(PI * powf(e, .85f)), .6f);
            s.w = powf(hw * hw * hw + bo * bo * bo, 1 / 3.f); s.zc = 0; s.t = lerpf(th, th * .6f, smooth(0, .3f, e)); s.y = lerpf(-R + th * .5f, R - th * .6f, smooth(0, 1, sh)); s.dish = (2 * R - th * 1.1f) * powf(sinf(PI * powf(e, .9f)), .8f); s.edge = 0; return s; }); return;
    }
    if (id == ME_FORK) {
        const float L = 184, R = 3.2f, th = 2.0f, xs = 42, xe = 62;   /* the head starts at xs, the tines at xe */
        auto yf = [=](float x) { float sh = clampf((x + L * .5f) / (xs + L * .5f), 0, 1); return x < xs ? lerpf(-R + th * .5f, R - th * .5f, smooth(0, 1, sh)) : lerpf(R - th * .5f, -R + .9f, smooth(xs + 6, L * .5f, x)); };
        k.mat(.16f, 1, KM_STEEL); flatware(k, -L * .5f, xe + 2, lod ? 6 : 14, lod ? 12 : 48, STEEL, [=](float x) { Sec s; float h0 = -L * .5f, sh = clampf((x - h0) / (xs - h0), 0, 1), hw = lerpf(17, 6.5f, smooth(.10f, .95f, sh)) * .5f * roundEnd(x - h0, 8.5f); s.w = lerpf(hw, 12.6f, smooth(xs - 4, xs + 14, x)) * roundEnd(xe + 2 - x, 1.5f); s.zc = 0; s.t = th; s.y = yf(x); s.dish = 1.2f * smooth(xs, xs + 14, x); s.edge = 0; return s; });
        k.col(STEEL); k.t = MM * mS(1, .5f, 1); for (int i = 0; i < 4; i++) { float z = (i - 1.5f) * 6.4f, d = 1.2f * (1 - sq(z / 12.6f)); auto P = [&](float x) { return V(x, (yf(x) - d) / .5f, z); }; k.tube({ P(xe - 6), P(xe + 6), P(xe + 16), P(xe + 24), P(L * .5f - .8f) }, { 2.0f, 2.0f, 1.9f, 1.6f, .8f }, lod ? 4 : 8, lod ? 2 : 4); } k.t = MM; return;
    }
    if (id == ME_KNIFE) {
        k.mat(.16f, 1, KM_STEEL); flatware(k, -106, 106, lod ? 6 : 14, lod ? 14 : 60, STEEL, [](float x) { Sec s; float bl = clampf((x + 10) / 116.f, 0, 1), k2 = smooth(-18, -8, x), sp = lerpf(7.5f, 6.5f, bl) - 4.5f * smooth(.78f, 1, bl), ed = -9.5f + 11.5f * powf(bl, 3.5f); float hw = lerpf(8.0f, 6.6f, clampf((x + 106) / 90.f, 0, 1)) * roundEnd(x + 106, 8); s.w = lerpf(hw, (sp - ed) * .5f, k2); s.zc = lerpf(0, (sp + ed) * .5f, k2); s.t = lerpf(5.0f, 1.5f, k2); s.y = 0; s.dish = 0; s.edge = .85f * k2; return s; }); return;
    }
    // ---- tools
    if (id >= ME_SD0 && id <= ME_SD2) {
        const int z = id - ME_SD0; const float L = SDL[z], hl = SDH[z], hr = SDR[z], rs = SDS[z], x0 = -L * .5f; k.mat(.3f, 0, KM_PLASTIC);
        skinC(k, lod ? 8 : 24, lod ? 8 : 30, [=](float u, float a) { float t = clampf(u, 0, 1), r = hr * (t < .08f ? sqrtf(tmax(0.f, 1 - sq(1 - t / .08f))) * .88f : t < .3f ? lerpf(.88f, 1, smooth(.08f, .3f, t)) : t < .72f ? lerpf(1, .80f, smooth(.3f, .72f, t)) : t < .84f ? lerpf(.80f, .93f, smooth(.72f, .84f, t)) : lerpf(.93f, 0, smooth(.84f, 1, t))); if (u <= 0 || u >= 1) r = 0; r *= 1 - .09f * (.5f + .5f * cosf(6 * a)) * smooth(.10f, .2f, t) * (1 - smooth(.66f, .76f, t)); return V(x0 + hl * t, r * cosf(a), r * sinf(a)); },
            [](float u, float a) { return u > .14f && u < .70f && cosf(6 * a) < .1f ? 0x1b1c1eu : 0xc0261cu; });
        k.mat(.2f, 1, KM_STEEL); const float xs = x0 + hl * .9f, xe = L * .5f, tl = rs * 5.5f, mf = lod ? 5.f : 12.f;   /* the blade is the last tl of the shaft */
        skinC(k, lod ? 6 : 12, (int)mf, [=](float u, float a) { float v = tmin(1.f, u * mf / (mf - 1)), x = v < .4f ? lerpf(xs, xe - tl, v / .4f) : lerpf(xe - tl, xe, (v - .4f) / .6f), f = smooth(xe - tl, xe - tl * .35f, x), ry = lerpf(rs, rs * .22f, f), rz = lerpf(rs, rs * 1.25f, f), c = cosf(a), s = sinf(a), p = lerpf(1, .35f, f); if (u <= 0 || u >= 1) ry = rz = 0; return V(x, ry * (s < 0 ? -1 : 1) * powf(fabsf(s), p), rz * (c < 0 ? -1 : 1) * powf(fabsf(c), p)); }, [](float, float) { return 0xb6babeu; }); return;
    }
    if (id == ME_WR0 || id == ME_WR1) {
        const bool big = id == ME_WR1; const float L = big ? 170.f : 110.f, s = big ? 13.f : 8.f, t = big ? 6.2f : 4.6f;   /* length, what it fits, thickness */
        k.mat(.18f, 1, KM_STEEL).col(0xc2c6ca); const float h = t * .5f, hh = h * 1.15f, ri = s * .58f, ro = ri + s * .30f, xr = -L * .5f + ro, pw = s * .52f, Ro = s * .5f + pw * 1.18f, xj = L * .5f - s * .95f;   /* xj: the middle of the jaw's round */
        k.t = MM * mT(xr, 0, 0); k.lathe({ {ri,-hh},{ro - .7f,-hh},{ro,-hh + .7f},{ro,hh - .7f},{ro - .7f,hh},{ri,hh},{ri,-hh} }, lod ? 10 : 28); k.t = MM;
        k.bx((xr + ro + xj - Ro) * .5f, 0, 0, (xj - Ro - xr - ro) * .5f + 1.5f, h * .72f, s * .42f, lod ? 0 : .5f);
        const int N = lod ? 10 : 28; std::vector<vec3> in, out; for (int i = 0; i <= N; i++) { float q = i / (float)N, w; vec3 p, d; if (q < .22f) { float f = q / .22f; p = V(xj + s * .95f * (1 - f), 0, s * .5f); d = V(0, 0, 1); w = lerpf(pw * .8f, pw, f); } else if (q > .78f) { float f = (q - .78f) / .22f; p = V(xj + s * .95f * f, 0, -s * .5f); d = V(0, 0, -1); w = lerpf(pw, pw * .8f, f); } else { float g = (q - .22f) / .56f, a = PI * .5f + PI * g; p = V(xj + s * .5f * cosf(a), 0, s * .5f * sinf(a)); d = V(cosf(a), 0, sinf(a)); w = pw * (1 + .18f * sinf(g * PI)); } in.push_back(p); out.push_back(p + d * w); }
        k.t = MM * mT(xj, 0, 0) * mRY(.26f) * mT(-xj, 0, 0); const vec3 up = V(0, h, 0); for (int i = 0; i < N; i++) { k.quad(in[i] + up, in[i + 1] + up, out[i + 1] + up, out[i] + up); k.quad(in[i] - up, in[i + 1] - up, out[i + 1] - up, out[i] - up); k.quad(in[i] - up, in[i + 1] - up, in[i + 1] + up, in[i] + up); k.quad(out[i] - up, out[i + 1] - up, out[i + 1] + up, out[i] + up); } for (int e = 0; e <= N; e += N) k.quad(in[e] - up, out[e] - up, out[e] + up, in[e] + up); k.t = MM; return;
    }
    // ---- bits: a quarter inch hexagon, 25 long, with a ring of paint that tells the tip
    if (id >= ME_BITPH && id <= ME_BITHX) {
        static const u32 BAND[4] = { 0xc0261c, 0xe0b018, 0x1e8a3c, 0x1c56b4 }; const int n = lod ? 8 : 24, mm = lod ? 4 : 10;
        k.mat(.28f, 1, KM_STEEL).col(0x9a9ea2); facets(k, { { V(0, -12.5f, 0) }, ngon(6, 3.1f, -12.5f), ngon(6, 3.67f, -11.9f), ngon(6, 3.67f, -9.6f) }); facets(k, { ngon(6, 3.67f, -7.4f), ngon(6, 3.67f, 1.6f), ngon(6, 3.0f, 2.4f) }); k.mat(.4f, 0, KM_PLASTIC).col(BAND[id - ME_BITPH]); k.lathe({ {3.2f,-9.6f},{3.5f,-9.4f},{3.5f,-7.6f},{3.2f,-7.4f} }, lod ? 8 : 18); k.mat(.3f, 1, KM_STEEL).col(0x6a6e72); k.lathe({ {3.0f,2.4f},{2.7f,3.4f},{2.6f,5.6f} }, lod ? 8 : 18);
        if (id == ME_BITPH) rev(k, n, mm, 5.4f, 12.4f, [](float y, float a) { float t = (y - 5.4f) / 7.f, R = lerpf(2.6f, .55f, powf(t, 1.3f)); return R * (1 - .52f * powf(fabsf(sinf(2 * a)), 1.5f) * smooth(0, .35f, t)); });
        if (id == ME_BITFL) rev(k, n, mm, 5.4f, 12.4f, [](float y, float a) { float t = (y - 5.4f) / 7.f, f = smooth(0, .8f, t), A = lerpf(2.6f, 3.1f, f), B = lerpf(2.6f, .5f, f), p = lerpf(2, 6, f); return powf(powf(fabsf(cosf(a)) / A, p) + powf(fabsf(sinf(a)) / B, p), -1 / p); });
        if (id == ME_BITTX) rev(k, n, mm, 5.4f, 12.4f, [](float y, float a) { return 1.85f * (1 + .17f * cosf(6 * a)) * (1 - .25f * smooth(11.8f, 12.4f, y)); });
        if (id == ME_BITHX) rev(k, n, mm, 5.4f, 12.4f, [](float y, float a) { float s = PI / 3, t = a - s * floorf(a / s) - s / 2; return 2.0f / cosf(t) * (1 - .2f * smooth(11.9f, 12.4f, y)); }); return;
    }
    if (id == ME_DRILL0 || id == ME_DRILL1) {
        const bool big = id == ME_DRILL1; const float L = big ? 92.f : 60.f, R = big ? 3.f : 1.5f, x0 = -L * .5f, xf = x0 + L * .36f, lead = R * 11, mf = lod ? 6.f : 44.f; const u32 col = big ? 0xc29c3c : 0x2c2c30; k.mat(.26f, 1, KM_STEEL);
        auto X = [=](float u) { return lerpf(x0, L * .5f, clampf((u * mf - 1) / (mf - 2), 0, 1)); };
        skinC(k, lod ? 5 : 14, (int)mf, [=](float u, float a) { float x = X(u), f = smooth(xf, xf + R * 2, x), tw = (x - xf) * 2 * PI / lead, g = powf(.5f + .5f * cosf(2 * (a - tw)), 2.2f), r = R * (1 - .42f * g * f) * (1 - smooth(L * .5f - R * .75f, L * .5f + R * .2f, x)); if (u <= 0 || u >= 1) r = 0; return V(x, r * cosf(a), r * sinf(a)); }, [=](float u, float) { return mixh(0xa4a8ac, col, smooth(xf - 1, xf + 1, X(u))); }); return;
    }
    // ---- fasteners
    if (id == ME_NAIL) { k.t = AX; k.mat(.3f, 1, KM_STEEL).col(0xa6aaae); k.lathe({ {0,-25},{3.3f,-25},{3.5f,-24.7f},{3.5f,-24.3f},{1.45f,-23.7f},{1.45f,-21.5f},{1.6f,-21.2f},{1.45f,-20.9f},{1.6f,-20.6f},{1.45f,-20.3f},{1.6f,-20},{1.45f,-19.7f},{1.45f,21},{0,25} }, lod ? 6 : 14); k.t = MM; return; }
    if (id == ME_BOLT) {
        k.mat(.3f, 1, KM_ZINC); facets(k, { { V(0, 17.65f, 0) }, ngon(6, 6.4f, 17.65f), ngon(6, 7.5f, 17.0f), ngon(6, 7.5f, 12.9f), ngon(6, 6.6f, 12.35f) }); k.lathe({ {6.6f,12.35f},{3.9f,12.35f} }, lod ? 8 : 18); if (lod) { k.lathe({ {3.9f,12.35f},{3.9f,-17.2f},{3.3f,-17.65f},{0,-17.65f} }, 7); return; }
        u32 b = (u32)k.v.size(); const int S = 144, N = 16; for (int j = 0; j <= S; j++) for (int i = 0; i <= N; i++) { float a = 2 * PI * i / N, y = lerpf(-17.2f, 12.4f, j / (float)S), ph = y / 1.25f - i / (float)N, t = fabsf(ph - floorf(ph) - .5f) * 2, r = 3.45f + .5f * t; k.vt(V(r * sinf(a), y, r * cosf(a)), norm(V(sinf(a), (ph - floorf(ph) < .5f ? .8f : -.8f), cosf(a)))); }
        for (int j = 0; j < S; j++) for (int i = 0; i < N; i++) { u32 e = b + j * (N + 1) + i; k.tri(e, e + 1, e + N + 2); k.tri(e, e + N + 2, e + N + 1); } k.lathe({ {3.5f,-17.2f},{3.2f,-17.65f},{0,-17.65f} }, 12); return;
    }
    if (id == ME_WING) {
        const int n = lod ? 8 : 20; k.mat(.3f, 1, KM_ZINC); k.lathe({ {2.6f,-5},{5.3f,-5},{5.6f,-4.6f},{4.7f,2.8f},{4.4f,3.3f},{2.6f,3.3f},{2.6f,-5} }, n);
        for (int s = 0; s < 2; s++) { k.t = MM * mRY(s * PI) * mT(2.8f, -3.6f, 0) * mRZ(.80f) * mRX(PI / 2); petal(k, 13.0f, 9.0f, 0, .45f, 2.6f, 0, lod ? 6 : 12, lod ? 4 : 8, [](float, float) { return 0xffffffu; }); } k.t = MM; return;
    }
    if (id == ME_PLUG) {
        const float mf = lod ? 8.f : 40.f; k.mat(.5f, 0, KM_PLASTIC); skinC(k, lod ? 8 : 16, (int)mf, [=](float u, float a) { float x = lerpf(-15, 15, clampf((u * mf - 1) / (mf - 2), 0, 1)), t = (x + 15) / 30, r = t < .06f ? 3.7f : lerpf(3.0f, 2.3f, t); if (t > .12f && t < .9f) { float w = t * 9; r += .45f * (1 - (w - floorf(w))); } r += .7f * powf(fabsf(cosf(a)), 12) * smooth(.1f, .16f, t) * (1 - smooth(.3f, .4f, t)); r *= 1 - .45f * powf(fabsf(sinf(a)), 40) * smooth(.4f, .5f, t); if (u <= 0 || u >= 1) r = 0; return V(x, r * sinf(a), r * cosf(a)); },
            [](float u, float a) { return powf(fabsf(sinf(a)), 40) > .5f && u > .5f ? 0x5a100cu : 0xc8281eu; }); return;
    }
    if (id == ME_GEAR) {   // a brass watch wheel: fourteen teeth, five spokes, a hub. Twenty across here, four millimeters in the hand
        k.mat(.3f, 1, KM_BRASS); const int T = 14, M = T * 4; const float h = 1.0f, R0 = 8.2f, R1 = 10.0f, RI = 6.6f; auto O = [&](int j, float y) { const int t = ((j % 4) + 4) % 4; const float a = 2 * PI * (j + (t == 1 ? .25f : t == 2 ? -.25f : 0)) / M, r = t == 1 || t == 2 ? R1 : R0; return V(r * cosf(a), y, r * sinf(a)); }; auto I = [&](int j, float y) { const float a = 2 * PI * j / M; return V(RI * cosf(a), y, RI * sinf(a)); };
        for (int j = 0; j < M; j++) { for (int s = -1; s <= 1; s += 2) { const vec3 a = O(j, s * h), b = O(j + 1, s * h), c = I(j + 1, s * h), d = I(j, s * h); out3(k, a, b, c); out3(k, a, c, d); } const vec3 a = O(j, h), b = O(j + 1, h), c = O(j + 1, -h), d = O(j, -h); out3(k, a, b, c); out3(k, a, c, d); }
        if (lod) { k.lathe({ {0,h},{RI,h} }, 10); k.lathe({ {RI,-h},{0,-h} }, 10); return; }
        k.lathe({ {RI,h},{RI - .05f,h},{RI - .05f,-h},{RI,-h} }, 40); k.lathe({ {1.1f,1.5f},{1.1f,-1.5f},{2.9f,-1.5f},{3.1f,-1.3f},{3.1f,1.3f},{2.9f,1.5f},{1.1f,1.5f} }, 24);
        for (int i = 0; i < 5; i++) { const float a = i * 2 * PI / 5 + .3f; M34 keep = k.t; k.t = k.t * mRY(a); k.bx(4.85f, 0, 0, 2.0f, .8f, .75f, .2f); k.t = keep; } return;
    }
    if (id == ME_LOCKW) {
        k.mat(.4f, 1, KM_STEEL).col(0x5c5e62); const int N = lod ? 10 : 30; const float ri = 4.2f, ro = 7.2f, h = .9f, g0 = .14f, g1 = 2 * PI - .14f; auto P = [&](int i, float r, float sy) { float a = lerpf(g0, g1, i / (float)N); return V(r * cosf(a), lerpf(-.5f, .5f, i / (float)N) + sy * h, r * sinf(a)); };
        for (int i = 0; i < N; i++) { k.quad(P(i, ri, 1), P(i + 1, ri, 1), P(i + 1, ro, 1), P(i, ro, 1)); k.quad(P(i, ri, -1), P(i + 1, ri, -1), P(i + 1, ro, -1), P(i, ro, -1)); k.quad(P(i, ro, -1), P(i + 1, ro, -1), P(i + 1, ro, 1), P(i, ro, 1)); k.quad(P(i, ri, -1), P(i + 1, ri, -1), P(i + 1, ri, 1), P(i, ri, 1)); } for (int e = 0; e <= N; e += N) k.quad(P(e, ri, -1), P(e, ro, -1), P(e, ro, 1), P(e, ri, 1)); return;
    }
}
