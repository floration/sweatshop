// fillers.h - what nobody can stand on in the warehouse. All of it without color, so that it never competes with ladders, men, goals and lifts, and none of it with a flat top like the pallets.
// Included by themes.h inside namespace warehouse. One layer is 0.5 high, N are stacked; every other layer lies crosswise where that helps to count them.
template <class F> static void turnedLayer(Forge& f, int q, F g) { f.at(V(0, q * .5f, 0), q & 1 ? PI / 2 : 0, g); }
template <int N> static void tires(Forge& f) {
    for (int q = 0; q < N; q++) { const float y = q * .5f, R = .495f - q * .028f; f.paint(V(.075f, .076f, .080f)); f.lathe({ { .25f, y + .09f }, { .30f, y + .02f }, { R - .07f, y + .005f }, { R - .02f, y + .06f }, { R - .02f, y + .43f }, { R - .07f, y + .495f }, { .30f, y + .48f }, { .25f, y + .41f }, { .29f, y + .25f }, { .25f, y + .09f } }, 28); for (int k = 0; k < 22; k++) f.at(V(0, 0, 0), k * 2 * PI / 22, [&] { f.box(V(0, y + .25f, R - .022f), V(.085f, .34f, .040f), .006f); }); f.paint(V(.30f, .30f, .29f)); f.lathe({ { R - .105f, y + .490f }, { R - .105f, y + .499f }, { R - .145f, y + .497f }, { R - .145f, y + .485f } }, 28); }
}
template <int N> static void blocks(Forge& f) {   // hollow concrete blocks, two courses to a layer, the open cells up
    u32 r = 41; for (int c = 0; c < N * 2; c++) {
        const bool top = c == N * 2 - 1; const float w = .985f - (c / 2) * .055f, bw = w / 2 - .014f, bd = w / 3 - .014f, t = .050f;
        f.at(V(0, c * .25f, 0), c & 1 ? PI / 2 : 0, [&] { for (int a = 0; a < 2; a++) for (int b = -1; b < 2; b++) f.at(V((a - .5f) * w * .5f, 0, b * w / 3), (rnd01(r) - .5f) * .05f, [&] {
            f.paint(V(.37f, .37f, .36f) * (.84f + .30f * rnd01(r)), STONE); if (!top) { f.box(V(0, .123f, 0), V(bw, .240f, bd), .008f); return; }
            f.both([&](float s) { f.box(V(0, .123f, s * (bd - t) * .5f), V(bw, .246f, t), .006f); f.box(V(s * (bw - t) * .5f, .123f, 0), V(t, .246f, bd - t), .006f); }); f.box(V(0, .123f, 0), V(t, .246f, bd - t), .006f); f.paint(V(.035f, .035f, .036f)); f.box(V(0, .04f, 0), V(bw - .04f, .06f, bd - .04f), 0);
        }); });
    }
}
template <int N> static void drums(Forge& f) {   // two cable drums lying on their sides, wound full
    for (int q = 0; q < N; q++) turnedLayer(f, q, [&] { const float L = .485f - q * .020f; f.both([&](float z) { const float c = z * .2475f, R = .2465f;
        f.paint(V(.030f, .031f, .033f), SOFT); f.pipe(V(-L + .03f, .25f, c), V(L - .03f, .25f, c), .182f, 20); for (int k = 0; k < 9; k++) f.ring(V((k - 4) * (L - .07f) / 4.4f, .25f, c), V(1, 0, 0), .180f, .038f, 18, 6);
        f.both([&](float s) { f.paint(V(.44f, .44f, .43f), WOODZ); f.cyl(V(s * (L - .055f), .25f, c), V(s * L, .25f, c), R, R, 28, .006f); f.paint(V(.16f, .165f, .17f)); f.cyl(V(s * L, .25f, c), V(s * (L + .006f), .25f, c), .085f, .085f, 16, .002f); f.paint(V(.010f, .010f, .011f)); f.cyl(V(s * L, .25f, c), V(s * (L + .009f), .25f, c), .042f, .042f, 12, .001f); }); }); });
}
template <int N> static void pipes(Forge& f) {   // steel pipes with open ends, strapped together
    u32 r = 63; for (int q = 0; q < N; q++) turnedLayer(f, q, [&] { const float R = .1215f, L = .480f - q * .018f; for (int l = 0; l < 2; l++) for (int a = 0; a < 4; a++) {
        const float x = (a - 1.5f) * .245f, y = .1225f + l * .246f, d = (rnd01(r) - .5f) * .030f, i = R - .020f; const vec3 A = V(x, y, -L + d), B = V(x, y, L + d); f.paint(V(.34f, .35f, .36f) * (.86f + .28f * rnd01(r)), 40); f.turned(A, B, { { i, .16f }, { i, 0 }, { R, 0 }, { R, 2 * L }, { i, 2 * L }, { i, 2 * L - .16f } }, 18); f.paint(V(.012f, .012f, .013f)); f.pipe(A + V(0, 0, .10f), B - V(0, 0, .10f), i - .002f, 14); }
        f.paint(DK); f.both([&](float s) { const float z = s * L * .56f; f.box(V(0, .4925f, z), V(.80f, .008f, .045f), 0); f.both([&](float e) { f.box(V(e * .4895f, .245f, z), V(.008f, .28f, .045f), 0); f.pipe(V(e * .40f, .4925f, z), V(e * .4885f, .37f, z), .010f, 6); }); }); });
}
template <int N> static void wrap(Forge& f) {   // four rolls of black plastic wrap on their ends, a hole in the middle of each
    for (int q = 0; q < N; q++) for (int i = 0; i < 4; i++) { const float s = .2475f - q * .013f, R = s - .005f, y = q * .5f; const M34 o = f.m; f.m = f.m * mT(i & 1 ? s : -s, y, i & 2 ? s : -s); f.paint(V(.020f, .021f, .023f), 40); f.lathe({ { R - .02f, .004f }, { R, .024f }, { R, .452f }, { R - .012f, .468f }, { .100f, .472f }, { .100f, .10f } }, 26); f.paint(V(.085f, .087f, .092f)); for (int k = 0; k < 3; k++) f.ring(V(0, .470f, 0), V(0, 1, 0), .130f + k * (R - .150f) / 3, .0035f, 24, 4); f.paint(V(.40f, .40f, .39f)); f.lathe({ { .098f, .30f }, { .098f, .499f }, { .076f, .499f }, { .076f, .12f } }, 20); f.paint(V(.008f, .008f, .009f)); f.cyl(V(0, .12f, 0), V(0, .13f, 0), .078f, .078f, 14, 0); f.m = o; }
}
template <int N> static void mats(Forge& f) {   // two ribbed rubber mats, rolled up
    for (int q = 0; q < N; q++) turnedLayer(f, q, [&] { const float L = .482f - q * .020f; f.both([&](float x) { const float c = x * .2475f, R = .232f;
        f.paint(V(.050f, .051f, .054f)); f.pipe(V(c, .25f, -L), V(c, .25f, L), R, 26); for (int k = 0; k < 26; k++) { const float a = 2 * PI * k / 26; f.pipe(V(c + cosf(a) * R, .25f + sinf(a) * R, -L + .004f), V(c + cosf(a) * R, .25f + sinf(a) * R, L - .004f), .013f, 5); }
        f.paint(V(.21f, .212f, .22f)); f.both([&](float s) { auto P = [&](int k) { const float a = k * .42f, d = .025f + k * .0044f; return V(c + cosf(a) * d, .25f + sinf(a) * d, s * L); }; for (int k = 0; k < 44; k++) f.pipe(P(k), P(k + 1), .0065f, 4); }); f.paint(V(.36f, .36f, .35f)); f.both([&](float s) { f.ring(V(c, .25f, s * L * .55f), V(0, 0, 1), R + .006f, .0105f, 26, 6); }); }); });
}
static const int NFILL = 6; static const char* const FILL[NFILL] = { "Truck tires", "Concrete blocks", "Cable drums", "Steel pipes", "Plastic wrap", "Rubber mats" };
static bool fillTurns(int k) { return k == 0 || k == 1 || k == 4; }   // may lie in any direction; the others lie all the same way
static int fillOf(int room) { if (room < 2) return room; return (room - 2) % 19 * NFILL / 19 % NFILL; }   // by sets of about three rooms, the same for the 19 first ones and the 20 others
#define THREE(K) K<1>, K<2>, K<3>
#define ALL_FILLS THREE(tires), THREE(blocks), THREE(drums), THREE(pipes), THREE(wrap), THREE(mats)
