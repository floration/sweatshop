// big.h - the yard: what lies in its containers (millimeters, real size), the excavator, the containers and the place itself (meters).
// Included inside struct Models.
// a box girder between two lines of points (x: forward, y: up); it lies along -z and reaches from x0 to x1 across
static void beam(MB& k, const std::vector<vec3>& top, const std::vector<vec3>& bot, float x0, float x1) {
    auto P = [](vec3 p, float x) { return V(x, p.y, -p.x); }; const int n = (int)top.size();
    for (int i = 0; i + 1 < n; i++) { k.quad(P(top[i], x0), P(top[i + 1], x0), P(bot[i + 1], x0), P(bot[i], x0)); k.quad(P(top[i], x1), P(top[i + 1], x1), P(bot[i + 1], x1), P(bot[i], x1)); k.quad(P(top[i], x0), P(top[i + 1], x0), P(top[i + 1], x1), P(top[i], x1)); k.quad(P(bot[i], x0), P(bot[i + 1], x0), P(bot[i + 1], x1), P(bot[i], x1)); }
    k.quad(P(top[0], x0), P(top[0], x1), P(bot[0], x1), P(bot[0], x0)); k.quad(P(top[n - 1], x0), P(top[n - 1], x1), P(bot[n - 1], x1), P(bot[n - 1], x0));
}
// an outline of corners (x: across, y: up) pulled along x from x0 to x1
static void prismX(MB& k, const std::vector<vec3>& p, float x0, float x1) {
    const int n = (int)p.size(); vec3 c = V(0, 0, 0); for (vec3 q : p) c = c + q * (1.f / n);
    for (int i = 0; i < n; i++) { vec3 a = p[i], b = p[(i + 1) % n]; k.quad(V(x0, a.y, a.x), V(x0, b.y, b.x), V(x1, b.y, b.x), V(x1, a.y, a.x)); k.tri3(V(x0, c.y, c.x), V(x0, a.y, a.x), V(x0, b.y, b.x)); k.tri3(V(x1, c.y, c.x), V(x1, a.y, a.x), V(x1, b.y, b.x)); }
}

static void big(MB& k, int id, int lod) {
    const M34 MM = mS(.001f), AX = mS(.001f) * mRZ(-PI / 2); const int RN = lod ? 12 : 28;   /* AX: what is turned round y lies along x */
    auto alongZ = [&](float x, float y, float z) { k.t = MM * mT(x, y, z) * mRX(PI / 2); };   /* what is turned round y now points along z, starting here */
    const u32 BLACK = 0x1c1d1f, STEEL = 0xc4c8cc, DARK = 0x2a2c2e;
    // ---- masonry
    if (id == ME_YBRICK) { k.mat(.85f, 0, KM_MASON).col(0xa8452c); k.bx(0, -10, 0, 107.5f, 22.5f, 51.25f, 3); for (int s = -1; s <= 1; s += 2) { k.bx(0, 22.5f, s * 43.25f, 107.5f, 10, 8, 2.5f); k.bx(s * 99.5f, 22.5f, 0, 8, 10, 35.25f, 2.5f); } return; }
    if (id == ME_CMU) { k.mat(.9f, 0, KM_MASON).col(0x93938e); for (int s = -1; s <= 1; s += 2) k.bx(0, 0, s * 79.f, 195, 95, 16, 3); for (int i = -1; i <= 1; i++) k.bx(i * 180.f, 0, 0, 15, 95, 63, 2); return; }
    if (id == ME_PAVER) { k.mat(.9f, 0, KM_MASON).col(0xb6b2a8); k.bx(0, -3, 0, 150, 22, 150, 3); k.bx(0, 19, 0, 144, 6, 144, 5); return; }
    if (id == ME_CURB) { k.mat(.8f, 0, KM_MASON).col(0x8e8a88); prismX(k, { V(-75, -125, 0), V(75, -125, 0), V(75, 80, 0), V(62, 112, 0), V(32, 125, 0), V(-75, 125, 0) }, -250, 250); return; }
    // ---- pallets and timber
    if (id == ME_PALLET) {
        k.mat(.85f, 0, KM_YWOOD).col(0xc4a270); static const float BZ[5] = { -327.5f, -163.75f, 0, 163.75f, 327.5f }, BW[5] = { 72.5f, 50, 72.5f, 50, 72.5f }; for (int i = 0; i < 5; i++) k.bx(0, 61, BZ[i], 600, 11, BW[i], 2);
        k.col(0xb8966a); for (int i = -1; i <= 1; i++) k.bx(i * 527.5f, 39, 0, 72.5f, 11, 400, 2); k.col(0xa88a5e); for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) k.bx(i * 527.5f, -11, j * 350.f, 72.5f, 39, j ? 50.f : 72.5f, 3); k.col(0xbc9c6c); for (int j = -1; j <= 1; j++) k.bx(0, -61, j * 350.f, 600, 11, j ? 50.f : 72.5f, 2);
        if (!lod) { k.col(0x55585a).mat(.5f, .8f, 0); for (int i = -1; i <= 1; i++) for (int j = 0; j < 5; j++) for (int s = -1; s <= 1; s += 2) k.vcyl(i * 527.5f + s * 30.f, BZ[j] + s * 14.f, 71.5f, 72.8f, 4.5f, 4.5f, 6); } return;
    }
    if (id == ME_PPALLET) {
        k.mat(.45f, 0, KM_YPLASTIC).col(0x1c56b4); for (int s = -1; s <= 1; s += 2) k.bx(0, 60, s * 470.f, 600, 15, 30, 6); for (int i = 0; i < 11; i++) k.bx(-520 + i * 104.f, 60, 0, 36, 15, 442, 5);
        for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) k.bx(i * 515.f, -5, j * 420.f, 80, 50, 72, 12); for (int j = -1; j <= 1; j++) k.bx(0, -65, j * 420.f, 600, 10, 72, 6); return;
    }
    if (id == ME_SLEEPER) {
        k.mat(.9f, 0, KM_YWOOD).col(0x4c3a2a); k.bx(0, 0, 0, 700, 75, 100, 7); for (int s = -1; s <= 1; s += 2) { k.col(0x3c322c).mat(.6f, .7f, 0); k.bx(s * 480.f, 78.5f, 0, 90, 5, 86, 2); for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) k.vcyl(s * 480.f + a * 60.f, b * 55.f, 83, 96, 13, 13, 6); } return;
    }
    if (id == ME_REEL) {
        k.mat(.85f, 0, KM_YWOOD).col(0xb48c5a); for (int s = -1; s <= 1; s += 2) { const float y0 = s > 0 ? 205.f : -250.f, y1 = y0 + 45; k.lathe({ {60, y0}, {400, y0}, {400, y1}, {60, y1}, {60, y0} }, lod ? 18 : 40); } k.col(0x9a7a50); k.lathe({ {205, -205}, {205, 205} }, RN);
        k.col(0x1a1a1c).mat(.7f, 0, KM_RUBBER); { std::vector<std::pair<float, float>> p; for (int i = 0; i < 10; i++) { float y = -190 + i * 38.f; p.push_back({ 244, y }); p.push_back({ 262, y + 5 }); p.push_back({ 270, y + 19 }); p.push_back({ 262, y + 33 }); } p.push_back({ 244, 190 }); k.lathe(p, RN); }
        k.col(0x5a5e62).mat(.45f, .8f, 0); k.lathe({ {45, -256}, {62, -256}, {62, 256}, {45, 256}, {45, -256} }, 16); if (lod) return; for (int s = -1; s <= 1; s += 2) { for (int i = 0; i < 6; i++) { float a = i * PI / 3; k.vcyl(130 * cosf(a), 130 * sinf(a), s > 0 ? 250.f : -259.f, s > 0 ? 259.f : -250.f, 14, 14, 6); } k.col(0x6e5434).mat(.9f, 0, 0); for (int i = -2; i <= 2; i++) { float x = i * 125.f; k.bx(x, s * 250.5f, 0, 2.5f, .7f, sqrtf(400 * 400 - x * x) - 6, .2f); } k.col(0x5a5e62).mat(.45f, .8f, 0); } return;
    }
    // ---- power tools
    if (id == ME_PDRILL) {
        k.t = MM * mT(0, 50, 0) * mRZ(-PI / 2); k.mat(.42f, 0, KM_YPLASTIC).col(0xe2b212); k.lathe({ {0, -118}, {26, -118}, {33, -108}, {34, -40}, {36, -20}, {36, 30}, {30, 45}, {0, 45} }, RN); k.col(BLACK).mat(.7f, 0, KM_RUBBER); k.lathe({ {36.5f, 28}, {38, 32}, {38, 52}, {33, 57} }, RN);
        k.col(0x34363a).mat(.35f, .8f, 0); k.lathe({ {27, 56}, {28, 60}, {28, 88}, {22, 104}, {14, 110}, {0, 110} }, RN); k.t = MM; k.col(BLACK).mat(.75f, 0, KM_RUBBER); k.tube({ V(-40, 24, 0), V(-32, -30, 0), V(-14, -95, 0), V(-8, -120, 0) }, { 26, 23, 23, 26 }, 12, 4);
        k.col(0x2a2a2c).mat(.5f, 0, KM_YPLASTIC); k.bx(-9, 4, 0, 7, 14, 9, 3); k.bx(10, -131, 0, 45, 14, 38, 7); k.col(0xe2b212); k.bx(6, -114, 0, 38, 5, 34, 3); k.col(0x141414).mat(.8f, 0, 0); for (int i = 0; i < 4; i++) for (int s = -1; s <= 1; s += 2) k.bx(-96 + i * 13.f, 50, s * 33.6f, 3.5f, 14, .8f, .3f); return;
    }
    if (id == ME_CSAW) {
        const u32 TEAL = 0x158a94; k.col(0xb8bcc0).mat(.35f, .9f, 0); k.bx(0, -112, 0, 155, 2.5f, 95, 1); alongZ(10, -30, 45); k.col(0xc8ccd0).mat(.22f, 1, 0); k.lathe({ {0, -1.2f}, {95, -1.2f}, {95, 1.2f}, {0, 1.2f} }, lod ? 16 : 40); k.col(0x5a5e62).mat(.4f, .8f, 0); k.lathe({ {0, 1.5f}, {22, 1.5f}, {22, 5}, {0, 5} }, 14);
        alongZ(10, -30, 0); k.col(TEAL).mat(.42f, 0, KM_YPLASTIC); k.lathe({ {0, -95}, {40, -95}, {50, -85}, {52, -20}, {58, -10}, {58, 26} }, RN); k.col(0x141414).mat(.8f, 0, 0); k.lathe({ {0, -96.5f}, {36, -96.5f}, {36, -95} }, 14); k.t = MM; k.col(TEAL).mat(.42f, 0, KM_YPLASTIC);
        { const int N = lod ? 8 : 18; auto P = [](float a, float z) { return V(10 + 104 * cosf(a), -30 + 104 * sinf(a), z); }; for (int i = 0; i < N; i++) { float a = PI * i / N, b = PI * (i + 1) / N; k.quad(P(a, 26), P(b, 26), P(b, 64), P(a, 64)); k.tri3(V(10, -30, 64), P(a, 64), P(b, 64)); k.tri3(V(10, -30, 26), P(a, 26), P(b, 26)); } }
        k.col(BLACK).mat(.75f, 0, KM_RUBBER); k.tube({ V(-95, -40, -25), V(-90, 30, -25), V(-55, 80, -25), V(20, 96, -25), V(75, 70, -25), V(70, 30, -25) }, 15, 10, 4); k.ball(V(120, -40, -20), V(22, 26, 22), 12); k.col(TEAL).mat(.42f, 0, KM_YPLASTIC); k.bx(120, -85, -20, 14, 24, 14, 4); k.bx(-92, -85, -25, 16, 24, 16, 4); return;
    }
    if (id == ME_GRINDER) {
        k.t = AX; k.mat(.42f, 0, KM_YPLASTIC).col(0x2c7c34); k.lathe({ {0, -150}, {24, -150}, {30, -140}, {31, -60}, {34, -40}, {34, 40}, {30, 55} }, RN); k.col(0x141414).mat(.8f, 0, 0); k.lathe({ {0, -153}, {22, -153}, {24, -150} }, 14);
        k.t = MM; k.col(0xa8acb0).mat(.4f, .9f, 0); k.bx(90, 2, 0, 38, 30, 30, 9); k.col(0x2a2a2c).mat(.5f, 0, KM_YPLASTIC); k.bx(-40, 33, 0, 18, 3, 7, 2); k.t = MM * mT(100, 0, 0); k.col(0x3c3834).mat(.9f, 0, 0); k.lathe({ {0, -49}, {12, -49}, {62, -47}, {62, -44}, {0, -44} }, RN); k.col(STEEL).mat(.3f, 1, 0); k.lathe({ {0, -54}, {14, -54}, {14, -49}, {0, -49} }, 10); k.vcyl(0, 0, -44, -28, 12, 12, 10);
        k.col(0x202224).mat(.5f, .5f, 0); { const int N = lod ? 6 : 12; auto P = [](float a, float y) { return V(70 * cosf(a), y, 70 * sinf(a)); }; for (int i = 0; i < N; i++) { float a = PI * .5f + PI * i / N, b = PI * .5f + PI * (i + 1) / N; k.quad(P(a, -34), P(b, -34), P(b, -52), P(a, -52)); k.tri3(V(0, -34, 0), P(a, -34), P(b, -34)); } }
        k.t = MM; k.col(BLACK).mat(.75f, 0, KM_RUBBER); k.tube({ V(100, 4, 28), V(100, 4, 45), V(100, 4, 70), V(100, 4, 84) }, { 9, 15, 16, 13 }, 10, 2); return;
    }
    if (id == ME_JIGSAW) {
        k.mat(.42f, 0, KM_YPLASTIC).col(0xc0281e); k.box(V(-5, -22, 0), V(100, 42, 34), 14); k.col(BLACK).mat(.75f, 0, KM_RUBBER); k.tube({ V(-98, 10, 0), V(-92, 62, 0), V(-50, 88, 0), V(30, 88, 0), V(78, 62, 0), V(86, 14, 0) }, 14.5f, 10, 4);
        k.col(0xa8acb0).mat(.4f, .9f, 0); k.bx(88, -40, 0, 20, 30, 24, 6); k.bx(60, -66, 0, 30, 5, 20, 2); k.col(0xb8bcc0).mat(.35f, .9f, 0); k.bx(10, -72, 0, 95, 2.5f, 36, 1); k.col(0xd0d4d8).mat(.22f, 1, 0); k.bx(92, -84, 0, 4, 16, .7f, .2f); k.col(0x2a2a2c).mat(.5f, 0, KM_YPLASTIC); k.bx(0, 68, 0, 22, 6, 8, 3); return;
    }
    // ---- tires and drums
    if (id == ME_TIRE) {
        k.mat(.85f, 0, KM_RUBBER).col(0x1e1e20); k.lathe({ {215, -95}, {236, -106}, {290, -104}, {316, -88}, {325, -70}, {325, -66}, {318, -62}, {318, -56}, {325, -52}, {325, -26}, {318, -22}, {318, -16}, {325, -12}, {325, 12}, {318, 16}, {318, 22}, {325, 26}, {325, 52}, {318, 56}, {318, 62}, {325, 66}, {325, 70}, {316, 88}, {290, 104}, {236, 106}, {215, 95}, {224, 84}, {286, 86}, {304, 62}, {306, -62}, {286, -86}, {224, -84}, {215, -95} }, lod ? 20 : 48);
        if (!lod) { k.col(0x121214); for (int i = 0; i < 40; i++) { float a = i * 2 * PI / 40; for (int s = -1; s <= 1; s += 2) { k.t = MM * mRY(a) * mT(0, s * 80.f, 322) * mRX(s * -.45f); k.bx(0, 0, 0, 5, 14, 3.2f, 1); } } k.t = MM; } return;
    }
    if (id == ME_OILDRUM) { k.t = mT(0, -DH / 2, 0); drumShell(k, true); k.col(0xffffff).mat(.38f, 0, KM_PAINT); k.lathe({ {0, .014f}, {DR + .003f, .014f} }, 48); k.t = MM; return; }
    if (id == ME_GASCYL) {
        k.col(0x3a3c3e).mat(.5f, 0, KM_PAINT); k.lathe({ {118, -280}, {124, -280}, {124, -250}, {118, -250}, {118, -280} }, RN); k.col(0xb4221a).mat(.4f, 0, KM_PAINT); k.lathe({ {0, -262}, {90, -262}, {135, -250}, {150, -225}, {152, -200}, {152, 120}, {146, 150}, {125, 178}, {90, 196}, {45, 205}, {30, 207}, {30, 215}, {0, 215} }, lod ? 14 : 32);
        k.lathe({ {100, 185}, {104, 185}, {104, 280}, {100, 280}, {100, 185} }, RN); k.col(0xb08a3a).mat(.3f, 1, 0); k.lathe({ {0, 215}, {16, 215}, {16, 232}, {22, 232}, {22, 246}, {10, 250}, {0, 250} }, 12); k.col(0x20242a).mat(.5f, 0, 0); k.lathe({ {0, 252}, {26, 252}, {28, 256}, {26, 260}, {0, 260} }, 12); k.col(0xe8e4d8).mat(.7f, 0, KM_PAPER); k.lathe({ {152.8f, -60}, {152.8f, 30} }, lod ? 14 : 32); return;
    }
    if (id == ME_CONE) {
        k.col(0x1a1a1c).mat(.8f, 0, KM_RUBBER); k.bx(0, -318, 0, 180, 12, 180, 6); const u32 O = 0xea5a10, W = 0xf0eee6; k.mat(.45f, 0, KM_YPLASTIC).col(O); k.lathe({ {150, -306}, {140, -300}, {110, -120} }, RN); k.col(W); k.lathe({ {110, -120}, {88, 10} }, RN); k.col(O); k.lathe({ {88, 10}, {70, 120} }, RN); k.col(W); k.lathe({ {70, 120}, {55, 210} }, RN); k.col(O); k.lathe({ {55, 210}, {36, 322}, {30, 330}, {0, 330} }, RN); return;
    }
    // ---- appliances. Their fronts look toward +z
    if (id == ME_WASHM) {
        k.col(0xe6e6e2).mat(.3f, 0, KM_PAINT); k.box(V(0, 0, -5), V(300, 425, 285), 10); k.col(0xd2d4d4); k.bx(0, 372, 287, 292, 45, 3, 2); k.col(0xdcdcd8); k.bx(0, 425.5f, -5, 280, 1, 265, .5f); k.col(0xc8c8c4); k.bx(0, -395, 288, 290, 25, 2, 1);
        k.col(0x14181c).mat(.1f, 0, 0); k.bx(150, 372, 290.5f, 60, 18, 1, .5f); k.col(0xdadada).mat(.35f, 0, 0); k.bx(-190, 372, 290.5f, 85, 30, 1.2f, .5f); k.col(0x9a9c9c); k.bx(-190, 352, 291.5f, 50, 6, 1, .3f); alongZ(40, 372, 290); k.col(0xc8cccc).mat(.3f, .6f, 0); k.lathe({ {0, 0}, {30, 0}, {32, 3}, {32, 20}, {28, 24}, {0, 24} }, 20);
        alongZ(0, -20, 288); k.col(STEEL).mat(.22f, .9f, 0); k.lathe({ {150, 0}, {196, 0}, {200, 6}, {200, 22}, {190, 30}, {152, 26} }, lod ? 16 : 36); k.col(0x1a2226).mat(.06f, 0, 0); k.lathe({ {152, 26}, {110, 16}, {60, 10}, {0, 8} }, lod ? 16 : 36); k.t = MM; k.col(STEEL).mat(.22f, .9f, 0); k.bx(-196, -20, 306, 8, 40, 8, 3); return;
    }
    if (id == ME_MICRO) {
        k.col(0x3c3e40).mat(.4f, .3f, 0); k.box(V(0, 0, -4), V(240, 140, 176), 8); k.col(0x1c1e20).mat(.15f, 0, 0); k.bx(-60, 0, 174, 172, 128, 3, 3); k.col(0x0c0e10).mat(.07f, 0, 0); k.bx(-70, 0, 177.5f, 120, 85, 1, 1); k.col(0x2c2e30).mat(.3f, 0, 0); k.bx(178, 0, 174, 56, 128, 3, 3);
        k.col(STEEL).mat(.2f, 1, 0); k.cyl(V(95, -100, 190), V(95, 100, 190), 7, 7, 10); for (int s = -1; s <= 1; s += 2) k.bx(95, s * 90.f, 183, 6, 6, 8, 2); k.col(0x123a22).mat(.1f, 0, 0); k.bx(178, 95, 177.5f, 42, 18, 1, .5f);
        k.col(0x8a8e92).mat(.5f, 0, 0); for (int r = 0; r < 4; r++) for (int c = 0; c < 3; c++) k.bx(150 + c * 28.f, 50 - r * 30.f, 178, 10, 10, 1.5f, 1); k.col(0x2a8a3a); k.bx(178, -92, 178, 40, 12, 1.5f, 1); k.col(0x141414).mat(.8f, 0, 0); for (int i = 0; i < 8; i++) k.bx(-150 + i * 18.f, 140.3f, -60, 5, .5f, 70, .2f); return;
    }
    if (id == ME_CRT) {
        k.col(0x8e8c84).mat(.5f, 0, KM_YPLASTIC); k.bx(0, 200, 195, 250, 25, 40, 8); k.bx(0, -165, 195, 250, 40, 40, 8); for (int s = -1; s <= 1; s += 2) k.bx(s * 225.f, 25, 195, 25, 150, 40, 8);
        k.col(0x7e7c74); { vec3 a[4] = { V(-235, -190, 156), V(235, -190, 156), V(235, 210, 156), V(-235, 210, 156) }, b[4] = { V(-130, -110, -235), V(130, -110, -235), V(130, 120, -235), V(-130, 120, -235) }; for (int i = 0; i < 4; i++) k.quad(a[i], a[(i + 1) % 4], b[(i + 1) % 4], b[i]); k.quad(b[0], b[1], b[2], b[3]); }
        k.col(0x1e2a2c).mat(.06f, 0, 0); { u32 b = (u32)k.v.size(); for (int j = 0; j <= 6; j++) for (int i = 0; i <= 8; i++) { float x = -200 + 50.f * i, y = -125 + 50.f * j, fx = x / 200, fy = (y - 25) / 150; k.vt(V(x, y, 186 + 36 * (1 - .5f * fx * fx - .5f * fy * fy)), norm(V(36 * fx / 200, 36 * fy / 150, 1))); } for (int j = 0; j < 6; j++) for (int i = 0; i < 8; i++) { u32 e = b + j * 9 + i; k.tri(e, e + 1, e + 10); k.tri(e, e + 10, e + 9); } }
        k.col(0x3a3a3a).mat(.5f, 0, 0); for (int i = 0; i < 4; i++) k.bx(120 + i * 28.f, -165, 236, 9, 6, 1.5f, 1); k.col(0x2a2a28).mat(.8f, 0, 0); for (int i = 0; i < 7; i++) k.bx(-200 + i * 14.f, -165, 235.6f, 4, 22, .6f, .2f); return;
    }
    if (id == ME_HEATER) {
        k.col(0xe2dccc).mat(.35f, 0, KM_PAINT); k.lathe({ {0, -540}, {120, -538}, {200, -520}, {228, -490}, {230, -460}, {230, 460}, {228, 490}, {200, 520}, {120, 538}, {0, 540} }, lod ? 16 : 36); k.col(0x3a3c3e); k.lathe({ {190, -550}, {196, -550}, {196, -512} }, RN);
        k.col(0xb8b4a8); k.bx(0, -330, 226, 70, 90, 10, 6); alongZ(0, -350, 236); k.col(0xb02a20).mat(.4f, 0, 0); k.lathe({ {0, 0}, {22, 0}, {22, 10}, {0, 12} }, 14); k.t = MM; k.col(0xf0ece0).mat(.7f, 0, KM_PAPER); for (int i = 0; i < 6; i++) { float a = -.36f + i * .12f, b = a + .12f; k.quad(V(231.5f * sinf(a), 40, 231.5f * cosf(a)), V(231.5f * sinf(b), 40, 231.5f * cosf(b)), V(231.5f * sinf(b), 260, 231.5f * cosf(b)), V(231.5f * sinf(a), 260, 231.5f * cosf(a))); }
        k.col(0xb87a4a).mat(.3f, 1, 0); k.vcyl(-90, 0, 525, 575, 14, 14, 10); k.vcyl(90, 0, 525, 575, 14, 14, 10); k.col(0xb08a3a); k.cyl(V(0, 470, 222), V(0, 470, 262), 12, 12, 8); return;
    }
}

// ---- the yard itself and the excavator, in meters
static void yardStat(MB& k, const Font& f, int id) {
    k.t = mI(); k.col(0xffffff); const u32 Y = 0xd9a21b, D = 0x2a2c2e;
    auto grid = [&](vec3 o, vec3 u, vec3 v, int n, int m) { for (int i = 0; i < n; i++) for (int j = 0; j < m; j++) k.quad(o + u * (i / (float)n) + v * (j / (float)m), o + u * ((i + 1) / (float)n) + v * (j / (float)m), o + u * ((i + 1) / (float)n) + v * ((j + 1) / (float)m), o + u * (i / (float)n) + v * ((j + 1) / (float)m)); };
    if (id == MS_SKY) { k.mat(1, 0, KM_SKY); k.ball(V(0, -20, 0), 210, 24); return; }
    if (id == MS_YARD) {
        k.mat(.8f, 0, KM_YARD); grid(V(-58, 0, -16), V(116, 0, 0), V(0, 0, 36), 16, 5); k.mat(.85f, 0, KM_MASON).col(0x9c9a94); grid(V(-52, 0, -13), V(104, 0, 0), V(0, 3.2f, 0), 14, 1); grid(V(-52, 0, -13), V(0, 0, 31), V(0, 3.2f, 0), 5, 1); grid(V(52, 0, -13), V(0, 0, 31), V(0, 3.2f, 0), 5, 1);
        k.col(0xffffff).mat(.6f, 0, KM_SHEET); grid(V(-52, 0, 18), V(104, 0, 0), V(0, 7, 0), 14, 2); k.col(0x9aa09e).mat(.5f, 1, KM_GALV); for (int i = 0; i < 26; i++) k.bx(0, .06f + i * .12f, 17.95f, 1.5f, .055f, .016f, .012f); k.col(0xc79a1c).mat(.45f, 0, KM_PAINT); for (int s = -1; s <= 1; s += 2) k.bx(s * 1.58f, 1.62f, 17.93f, .06f, 1.62f, .05f, .006f); k.bx(0, 3.27f, 17.93f, 1.64f, .09f, .05f, .006f);
        k.col(0xf0ebdc).mat(.75f, 0, KM_PAPER); k.bx(0, 3.85f, 17.95f, 1.5f, .26f, .02f, .005f); k.col(0x1a1c1e); text(k, f, "SORTING HALL", V(0, 3.98f, 17.925f), V(-1, 0, 0), V(0, -1, 0), .26f);
        // lamp masts and a few sea containers along the back wall
        for (int i = 0; i < 4; i++) { float x = -47.5f + i * 31.7f; k.col(0x8a8e8c).mat(.5f, 1, KM_GALV); k.vcyl(x, -11.8f, 0, 9, .11f, .07f, 12); k.cyl(V(x, 9, -11.8f), V(x, 9.1f, -10.6f), .05f, .05f, 8); k.col(0x3a3c3e).mat(.5f, 0, KM_PAINT); k.bx(x, 9.08f, -10.4f, .3f, .06f, .22f, .02f); }
        static const u32 SC[6] = { 0x8a2a20, 0x1c4a7a, 0x2a6a4a, 0xa0621a, 0x6a6e72, 0x1c4a7a }; static const float SX[6] = { -38, -24.5f, -24.5f, 5, 31, 31.3f }; static const int SL[6] = { 0, 0, 1, 0, 0, 1 };
        for (int i = 0; i < 6; i++) { k.t = mT(SX[i], SL[i] * 2.6f, -11.3f); k.col(SC[i]).mat(.5f, 0, KM_PAINT); k.box(V(0, 1.3f, 0), V(3.02f, 1.29f, 1.2f), .03f); for (int j = 0; j < 24; j++) k.bx(-2.85f + j * .248f, 1.3f, 1.215f, .05f, 1.15f, .02f, .01f); k.col(0x2a2c2e); for (int s = -1; s <= 1; s += 2) for (int c = 0; c < 2; c++) for (int e = -1; e <= 1; e += 2) k.bx(s * 2.95f, .09f + c * 2.42f, e * 1.13f, .09f, .09f, .09f, .01f); } k.t = mI(); return;
    }
    if (id == MS_SITE) {   // barriers round the place, the walls of the bays
        k.mat(.85f, 0, KM_MASON).col(0xa4a29c); const std::vector<vec3> J = { V(-.3f, 0, 0), V(.3f, 0, 0), V(.3f, .08f, 0), V(.14f, .28f, 0), V(.1f, .8f, 0), V(-.1f, .8f, 0), V(-.14f, .28f, 0), V(-.3f, .08f, 0) };
        for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 6; i++) { float a = -PEN - .3f + i * (2 * PEN + .6f) / 6; k.t = mT(0, 0, s * (PEN + .3f)); prismX(k, J, a + .03f, a + (2 * PEN + .6f) / 6 - .03f); k.t = mT(s * (PEN + .3f), 0, 0) * mRY(PI / 2); prismX(k, J, a + .03f, a + (2 * PEN + .6f) / 6 - .03f); } k.t = mI();
        k.col(0xb0aea6); const float z0 = -2 * BYW; for (int b = 0; b <= 4; b++) for (int c = 0; c < 2; c++) for (int s = 0; s < 2; s++) { k.box(V(BYX0 + .7f + s * 1.4f, .375f + c * .75f, z0 + b * BYW), V(.69f, .37f, .143f), .03f); if (c) for (int e = -1; e <= 1; e += 2) k.vcyl(BYX0 + .7f + s * 1.4f + e * .35f, z0 + b * BYW, 1.49f, 1.55f, .09f, .08f, 12); }
        for (int c = 0; c < 2; c++) for (int s = 0; s < 7; s++) { float z = -4.9f + .7f + s * 1.4f; k.box(V(BYX1 + .145f, .375f + c * .75f, z), V(.143f, .37f, .69f), .03f); if (c) for (int e = -1; e <= 1; e += 2) k.vcyl(BYX1 + .145f, z + e * .35f, 1.49f, 1.55f, .09f, .08f, 12); } return;
    }
    if (id == MS_BIGBIN) {   // an open container, painted; its middle stands on the ground at the origin
        const float X = CBHX, Z = CBHZ; k.mat(.45f, 0, KM_PAINT); k.bx(0, CBF - .05f, 0, X + .1f, .05f, Z + .1f, .01f); for (int s = -1; s <= 1; s += 2) { k.bx(s * (X + .05f), (CBF + CBT) / 2 - .04f, 0, .05f, (CBT - CBF) / 2 + .04f, Z + .1f, .008f); k.bx(0, (CBF + CBT) / 2 - .04f, s * (Z + .05f), X + .1f, (CBT - CBF) / 2 + .04f, .05f, .008f); k.bx(s * (X + .05f), CBT, 0, .08f, .05f, Z + .13f, .02f); k.bx(0, CBT, s * (Z + .05f), X + .13f, .05f, .08f, .02f);
            for (int i = 0; i < 9; i++) k.bx(s * (X + .13f), .62f, -2.6f + i * .65f, .04f, .44f, .05f, .01f); for (int i = -1; i <= 1; i++) k.bx(i * .7f, .62f, s * (Z + .13f), .05f, .44f, .04f, .01f); }
        k.col(0x2a2c2e); for (int s = -1; s <= 1; s += 2) { k.bx(s * .6f, .04f, 0, .08f, .04f, Z + .1f, .01f); k.cyl(V(s * .6f - .12f, .1f, -Z - .05f), V(s * .6f + .12f, .1f, -Z - .05f), .1f, .1f, 14); k.bx(s * .35f, .9f, Z + .2f, .03f, .3f, .1f, .01f); } k.cyl(V(-.4f, 1.05f, Z + .26f), V(.4f, 1.05f, Z + .26f), .035f, .035f, 10); return;
    }
    if (id == MS_YCORE) { k.mat(.95f, 0, 0); k.bx(0, -.06f, 0, CBHX - .005f, .06f, CBHZ - .005f, .004f); return; }
    if (id >= MS_YLABEL0 && id <= MS_YLABEL4) {
        const int j = id - MS_YLABEL0; const Drum& dr = DRUM[DRUMS + j]; const float z0 = -dr.kn * BYW / 2;
        for (int i = 0; i < dr.kn; i++) { const float zc = z0 + (i + .5f) * BYW, x = BYX1 + .02f; k.col(0x8d9290).mat(.4f, 1, KM_GALV); for (int s = -1; s <= 1; s += 2) k.vcyl(x + .03f, zc + s * .8f, 1.5f, 2.2f, .025f, .025f, 8); k.col(0xf0ebdc).mat(.75f, 0, KM_PAPER); k.bx(x, 1.93f, zc, .012f, .27f, .98f, .004f);
            std::string a = KINDS[dr.k0 + i].name, b; size_t sp = a.rfind(' '); float sz = .3f; const float mw = 1.8f; k.col(0x1a1c1e); if (f.width(a.c_str(), sz) > mw && sp != std::string::npos) { b = a.substr(sp + 1); a = a.substr(0, sp); } float fit = tmin(b.empty() ? sz : .27f, sz * mw / tmax(1e-4f, tmax(f.width(a.c_str(), sz), f.width(b.c_str(), sz)))), H = fit * .7f; vec3 o = V(x - .014f, 1.93f, zc), rx = V(0, 0, 1), dn = V(0, -1, 0);
            if (b.empty()) text(k, f, a.c_str(), o - dn * (H / 2), rx, dn, fit); else { text(k, f, a.c_str(), o - dn * (H + .03f), rx, dn, fit); text(k, f, b.c_str(), o + dn * .03f, rx, dn, fit); } }
        // the board toward the lane, the stencil on the container
        char n[64]; snprintf(n, sizeof n, "%02d  %s", j + 1, dr.name); k.col(0x8d9290).mat(.4f, 1, KM_GALV); for (int s = -1; s <= 1; s += 2) k.vcyl(s * 2.0f, PEN + .75f, 0, 2.5f, .04f, .04f, 10); k.col(0xf0ebdc).mat(.75f, 0, KM_PAPER); k.bx(0, 2.1f, PEN + .79f, 2.3f, .42f, .015f, .005f); k.col(0x1a1c1e); { float sz = tmin(.44f, .44f * 4.2f / tmax(1e-4f, f.width(n, .44f))); text(k, f, n, V(0, 2.1f + sz * .35f, PEN + .807f), V(1, 0, 0), V(0, -1, 0), sz); }
        k.col(0xe6e2d4); for (int s = -1; s <= 1; s += 2) text(k, f, n, V(CBX + s * (CBHX + .102f), 1.47f, 0), V(0, 0, -(float)s), V(0, -1, 0), .30f); return;
    }
    if (id == MS_XBASE) {
        k.col(0x26282a).mat(.6f, .5f, 0); const float R = .43f, L = 3.0f, per = 2 * L + 2 * PI * R; const int N = 48;
        for (int s = -1; s <= 1; s += 2) { const float x = s * 1.15f; k.t = mI(); k.bx(x, .45f, 0, .17f, .2f, 1.45f, .03f); k.cyl(V(x - .2f, .45f, 1.5f), V(x + .2f, .45f, 1.5f), .37f, .37f, 20); k.cyl(V(x - .2f, .43f, -1.5f), V(x + .2f, .43f, -1.5f), .35f, .35f, 20); for (int i = 0; i < 7; i++) k.cyl(V(x - .16f, .19f, -1.2f + i * .4f), V(x + .16f, .19f, -1.2f + i * .4f), .13f, .13f, 12); for (int i = 0; i < 2; i++) k.cyl(V(x - .14f, .74f, -.6f + i * 1.2f), V(x + .14f, .74f, -.6f + i * 1.2f), .09f, .09f, 10);
            for (int i = 0; i < N; i++) { float d = per * i / N, y, z, a; if (d < L) { z = -1.5f + d; y = 0; a = 0; } else if (d < L + PI * R) { a = (d - L) / R; z = 1.5f + R * sinf(a); y = R - R * cosf(a); } else if (d < 2 * L + PI * R) { z = 1.5f - (d - L - PI * R); y = 2 * R; a = PI; } else { a = (d - 2 * L - PI * R) / R; z = -1.5f - R * sinf(a); y = R + R * cosf(a); a += PI; }
                k.t = mT(x, y, z) * mRX(-a); k.bx(0, 0, 0, .28f, .022f, per / N * .46f, .006f); k.bx(0, -.04f, 0, .28f, .02f, .02f, .004f); } }
        k.t = mI(); k.col(0x2b2d30).mat(.5f, 0, KM_PAINT); k.bx(0, .62f, 0, .98f, .22f, .95f, .05f); k.col(0x3a3c40).mat(.5f, .6f, 0); k.lathe({ {.80f, .84f}, {.82f, .86f}, {.82f, 1.08f}, {.74f, 1.10f}, {0, 1.10f} }, 32); return;
    }
    if (id == MS_XHOUSE) {   // looks toward -z
        k.col(D).mat(.5f, 0, KM_PAINT); k.bx(0, 1.2f, .4f, 1.3f, .1f, 1.95f, .03f); k.bx(0, 1.25f, 2.34f, 1.28f, .1f, .2f, .06f); k.col(Y).mat(.4f, 0, KM_PAINT); k.box(V(0, 1.8f, 1.35f), V(1.28f, .5f, .85f), .08f); k.box(V(0, 1.78f, 2.32f), V(1.3f, .5f, .22f), .16f); k.box(V(.9f, 1.62f, -.45f), V(.38f, .32f, .95f), .05f);
        // the cab
        k.bx(-1.24f, 1.62f, -.52f, .02f, .32f, 1.0f, .01f); k.bx(-.26f, 1.62f, -.52f, .02f, .32f, 1.0f, .01f); k.bx(-.75f, 1.5f, -1.53f, .48f, .2f, .02f, .01f); k.bx(-.75f, 2.1f, .48f, .5f, .8f, .02f, .01f); k.box(V(-.75f, 2.95f, -.52f), V(.53f, .05f, 1.05f), .04f);
        k.col(D).mat(.5f, 0, KM_PAINT); for (float x : { -1.22f, -.28f }) for (float z : { -1.52f, .47f }) k.bx(x, 2.1f, z, .035f, .8f, .035f, .01f); for (float x : { -1.22f, -.28f }) k.bx(x, 2.1f, -.5f, .03f, .8f, .03f, .01f);
        k.col(0x1c1c1e).mat(.8f, 0, KM_RUBBER); k.box(V(-.75f, 1.62f, -.2f), V(.24f, .12f, .25f), .05f); k.box(V(-.75f, 2.05f, .08f), V(.24f, .38f, .07f), .05f); for (int s = -1; s <= 1; s += 2) { k.bx(-.75f + s * .33f, 1.7f, -.55f, .06f, .2f, .18f, .02f); k.cyl(V(-.75f + s * .33f, 1.9f, -.6f), V(-.75f + s * .33f, 2.1f, -.64f), .015f, .022f, 8); }
        // the foot of the boom, exhaust, rails, vents, the name
        k.col(Y).mat(.4f, 0, KM_PAINT); for (int s = -1; s <= 1; s += 2) k.bx(XB + s * .28f, 1.62f, -.88f, .025f, .34f, .38f, .01f); k.col(D).mat(.5f, .6f, 0); k.cyl(V(XB - .34f, XSY, -XSZ), V(XB + .34f, XSY, -XSZ), .07f, .07f, 12); for (int s = -1; s <= 1; s += 2) k.cyl(V(XB + s * .40f - .09f, XSY - .55f, -XSZ - .1f), V(XB + s * .40f + .09f, XSY - .55f, -XSZ - .1f), .06f, .06f, 10);
        k.vcyl(.8f, 1.7f, 2.3f, 2.95f, .06f, .06f, 12); k.vcyl(.8f, 1.7f, 2.95f, 3.0f, .075f, .075f, 12); k.tube({ V(1.22f, 1.94f, -1.3f), V(1.22f, 2.4f, -1.25f), V(1.22f, 2.4f, .3f), V(1.22f, 1.94f, .4f) }, .018f, 6, 4);
        k.col(0x141414).mat(.8f, 0, 0); for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 6; i++) k.bx(s * 1.283f, 1.58f, .8f + i * .2f, .004f, .16f, .05f, .002f); k.col(0xb02018).mat(.3f, 0, 0); for (int s = -1; s <= 1; s += 2) k.bx(s * 1.0f, 1.9f, 2.545f, .12f, .05f, .006f, .003f);
        k.col(0x1a1c1e); text(k, f, "GG 210", V(-1.286f, 2.22f, 1.35f), V(0, 0, 1), V(0, -1, 0), .30f); text(k, f, "GG 210", V(1.286f, 2.22f, 1.35f), V(0, 0, -1), V(0, -1, 0), .30f);
        k.col(0x9fc4c8, .22f).mat(.04f, 0, K_GLASS); k.quad(V(-1.19f, 1.72f, -1.53f), V(-.31f, 1.72f, -1.53f), V(-.31f, 2.9f, -1.53f), V(-1.19f, 2.9f, -1.53f)); for (float x : { -1.24f, -.26f }) k.quad(V(x, 1.96f, -1.49f), V(x, 1.96f, .44f), V(x, 2.9f, .44f), V(x, 2.9f, -1.49f)); return;
    }
    if (id == MS_XBOOM) {   // from its foot pin at the origin along -z
        k.col(Y).mat(.4f, 0, KM_PAINT); beam(k, { V(-.32f, .22f, 0), V(2.2f, 1.16f, 0), V(5.18f, .2f, 0) }, { V(-.22f, -.3f, 0), V(2.45f, .40f, 0), V(5.24f, -.13f, 0) }, -.24f, .24f); for (int s = -1; s <= 1; s += 2) k.bx(s * .1f, 1.1f, -2.75f, .02f, .22f, .22f, .01f);
        k.col(D).mat(.5f, .6f, 0); k.cyl(V(-.27f, 0, 0), V(.27f, 0, 0), .1f, .1f, 14); k.cyl(V(-.3f, 0, -XL1), V(.3f, 0, -XL1), .09f, .09f, 14); k.cyl(V(-.48f, .30f, -2.0f), V(.48f, .30f, -2.0f), .05f, .05f, 10); k.cyl(V(-.14f, 1.25f, -2.75f), V(.14f, 1.25f, -2.75f), .045f, .045f, 10);
        k.col(0x151515).mat(.7f, 0, KM_RUBBER); for (float x : { -.12f, -.04f, .04f, .12f }) k.tube({ V(x, .42f, -.25f), V(x, 1.23f, -2.2f), V(x, .78f, -3.9f), V(x, .30f, -5.0f) }, .022f, 6, 4); return;
    }
    if (id == MS_XSTICK) {
        k.col(Y).mat(.4f, 0, KM_PAINT); beam(k, { V(-.85f, .30f, 0), V(-.5f, .52f, 0), V(.6f, .42f, 0), V(2.95f, .14f, 0) }, { V(-.78f, .12f, 0), V(-.45f, -.02f, 0), V(.3f, -.26f, 0), V(2.98f, -.12f, 0) }, -.19f, .19f);
        k.col(D).mat(.5f, .6f, 0); k.cyl(V(-.27f, 0, 0), V(.27f, 0, 0), .09f, .09f, 14); k.cyl(V(-.23f, .38f, .7f), V(.23f, .38f, .7f), .045f, .045f, 10); k.cyl(V(-.24f, 0, -XL2), V(.24f, 0, -XL2), .07f, .07f, 12); return;
    }
    if (id == MS_XCYL) { k.col(D).mat(.45f, 0, KM_PAINT); k.cyl(V(-.07f, 0, 0), V(.07f, 0, 0), .08f, .08f, 12); k.cyl(V(0, 0, -.06f), V(0, 0, -1.8f), .085f, .085f, 14); k.col(0x3a3c40).mat(.4f, .7f, 0); k.cyl(V(0, 0, -1.72f), V(0, 0, -1.83f), .097f, .097f, 14); return; }
    if (id == MS_XROD) { k.col(D).mat(.45f, .6f, 0); k.cyl(V(-.06f, 0, 0), V(.06f, 0, 0), .07f, .07f, 12); k.col(0xd4d8dc).mat(.12f, 1, 0); k.cyl(V(0, 0, -.05f), V(0, 0, -1.75f), .045f, .045f, 12); return; }
    if (id == MS_XHEAD) {   // hangs from the pin at the end of the stick
        k.col(D).mat(.5f, .6f, 0); for (int s = -1; s <= 1; s += 2) k.bx(s * .1f, -.17f, 0, .02f, .2f, .09f, .01f); k.col(0x3a3c40); k.lathe({ {0, -.32f}, {.2f, -.32f}, {.22f, -.36f}, {.22f, -.56f}, {.18f, -.6f}, {0, -.6f} }, 20);
        k.col(Y).mat(.4f, 0, KM_PAINT); k.box(V(0, -.74f, 0), V(.48f, .13f, .3f), .04f); k.col(D).mat(.5f, .6f, 0); for (int s = -1; s <= 1; s += 2) { k.cyl(V(s * .3f, -.85f, -.44f), V(s * .3f, -.85f, .44f), .05f, .05f, 10); k.cyl(V(s * .08f, -.66f, .33f), V(s * .42f, -.8f, .33f), .04f, .04f, 8); k.cyl(V(s * .08f, -.66f, -.33f), V(s * .42f, -.8f, -.33f), .04f, .04f, 8); } return;
    }
    if (id == MS_XJAW) {   // one half of the grab, hanging from its hinge at the origin, on the +x side
        const std::vector<vec3> O = { V(-.06f, .10f, 0), V(.22f, .02f, 0), V(.46f, -.28f, 0), V(.50f, -.62f, 0), V(.32f, -.94f, 0), V(-.26f, -1.08f, 0) }, I = { V(-.06f, -.08f, 0), V(.12f, -.12f, 0), V(.30f, -.32f, 0), V(.34f, -.60f, 0), V(.20f, -.82f, 0), V(-.27f, -1.00f, 0) };
        std::vector<vec3> a, b; for (size_t i = 1; i < O.size(); i++) { a.push_back(mixv(O[i], I[i], .30f)); b.push_back(mixv(O[i], I[i], .55f)); } k.t = mRY(-PI / 2); k.col(0x34363a).mat(.5f, .6f, 0); for (float z : { -.38f, 0.f, .38f }) beam(k, O, I, z - .03f, z + .03f); k.col(0x3c3e42); beam(k, a, b, -.38f, .38f); k.t = mI(); k.col(D); k.cyl(V(0, 0, -.42f), V(0, 0, .42f), .07f, .07f, 10); return;
    }
}
