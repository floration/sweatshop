// workers.h - the two men of the warehouse rooms: stout, a blocky head, a hard hat, a hi-vis vest with reflective bands. Hat and shirt take the color of the man, the rest is the same for everybody.
// They move on the same bones as the men in models.h (body(), head() and so on), which includes this file. No part that a ladder passes at hip or shoulder height is wider than the room between its rails.
#pragma once
namespace worker {
using theme::SOFT; using theme::DK;
static const vec3 SKIN = { .80f, .50f, .32f }, HAIR = { .085f, .042f, .022f }, TROUSER = { .050f, .055f, .066f }, LIME = { .66f, .82f, .035f }, AMBER = { .96f, .30f, .018f }, SILVER = { .60f, .63f, .62f };
struct Row { float y, x, z, c; };   // a slice: its height, half its width, half its depth, how far it sits forward
// one smooth curve through the slices, without a kink in any of them
static float rowAt(const std::vector<Row>& R, float y, float Row::*m) {
    const int n = (int)R.size(); int i = 0; while (i + 2 < n && y > R[i + 1].y) i++; const float h = R[i + 1].y - R[i].y, t = clampf((y - R[i].y) / h, 0, 1); auto sl = [&](int k) { return (R[k + 1].*m - R[k].*m) / (R[k + 1].y - R[k].y); }; auto tan = [&](int k) { if (k <= 0) return sl(0); if (k >= n - 1) return sl(n - 2); const float a = sl(k - 1), b = sl(k); return a * b <= 0 ? 0.f : 2 * a * b / (a + b); };
    const float a = R[i].*m, b = R[i + 1].*m, p = tan(i) * h, q = tan(i + 1) * h, t2 = t * t, t3 = t2 * t; return a * (2 * t3 - 3 * t2 + 1) + p * (t3 - 2 * t2 + t) + b * (3 * t2 - 2 * t3) + q * (t3 - t2);
}
static float all(vec3) { return 1; }
// a skin over the slices, rounder (2) or squarer (4), puffed out by grow. in says how far a spot is inside of what is wanted; the edge is cut exactly where that is 0
template <class P> static void skin(Forge& f, const std::vector<Row>& R, float pw, int n, int rows, float grow, P in) {
    struct Vx { vec3 p, n; float d; }; const float y0 = R.front().y, y1 = R.back().y;
    auto at = [&](float u, float v) { const float a = 2 * PI * u / n, y = lerpf(y0, y1, v / rows), c = cosf(a), s = sinf(a); auto q = [&](float k) { return (k < 0 ? -1.f : 1.f) * powf(fabsf(k), 2 / pw); }; return V(q(c) * (rowAt(R, y, &Row::x) + grow), y, q(s) * (rowAt(R, y, &Row::z) + grow) + rowAt(R, y, &Row::c)); };
    auto vx = [&](int u, int v) { const vec3 a = at(u + .3f, (float)v) - at(u - .3f, (float)v), b = at((float)u, tmin(v + .4f, (float)rows)) - at((float)u, tmax(v - .4f, 0.f)); vec3 k = cross(b, a); const float l = len(k), d = 2 * PI * u / n; k = l < 1e-10f ? V(0, v > rows / 2 ? 1.f : -1.f, 0) : k * (1 / l); if (k.x * cosf(d) + k.z * sinf(d) < -1e-3f) k = -k; const vec3 p = at((float)u, (float)v); return Vx{ p, k, in(p) }; };
    std::vector<Vx> g; for (int v = 0; v <= rows; v++) for (int u = 0; u <= n; u++) g.push_back(vx(u, v));
    auto tri = [&](const Vx& a, const Vx& b, const Vx& c) { f.put(a.p, a.n); f.put(b.p, b.n); f.put(c.p, c.n); f.put(a.p, a.n); f.put(c.p, c.n); f.put(b.p, b.n); };
    auto cut = [&](const Vx& a, const Vx& b, const Vx& c) { const Vx* t[3] = { &a, &b, &c }; Vx o[4]; int m = 0; for (int i = 0; i < 3; i++) { const Vx &p = *t[i], &q = *t[(i + 1) % 3]; if (p.d > 0) o[m++] = p; if ((p.d > 0) != (q.d > 0)) { const float k = p.d / (p.d - q.d); o[m++] = { mixv(p.p, q.p, k), norm(mixv(p.n, q.n, k)), 0 }; } } if (m > 2) tri(o[0], o[1], o[2]); if (m > 3) tri(o[0], o[2], o[3]); };
    for (int v = 0; v < rows; v++) for (int u = 0; u < n; u++) { const Vx &a = g[v * (n + 1) + u], &b = g[v * (n + 1) + u + 1], &c = g[(v + 1) * (n + 1) + u + 1], &d = g[(v + 1) * (n + 1) + u]; cut(a, b, c); cut(a, c, d); }
}
template <int K> static void body(Forge& f) {   // the hips at the origin
    f.paint(TROUSER, SOFT); skin(f, { { -.128f, .050f, .045f, 0 }, { -.116f, .125f, .110f, 0 }, { -.070f, .176f, .164f, 0 }, { .015f, .192f, .188f, .006f } }, 2.5f, 32, 10, 0, all);
    const std::vector<Row> T = { { -.022f, .191f, .188f, .006f }, { .055f, .204f, .208f, .014f }, { .125f, .202f, .202f, .014f }, { .200f, .188f, .174f, .007f }, { .262f, .170f, .143f, 0 }, { .305f, .144f, .116f, -.003f }, { .332f, .100f, .086f, -.003f }, { .346f, .030f, .030f, -.003f } };
    f.own(SOFT); skin(f, T, 2.5f, 40, 22, 0, all); f.ring(V(0, .322f, -.002f), V(0, 1, 0), .084f, .018f, 22, 7);
    // the vest: open in a V at the neck, cut out at the arms, bands over the shoulders and round the belly, closed down the middle
    auto vest = [](vec3 p) { const float x = fabsf(p.x); float d = tmin(.319f - p.y, p.y - .004f); if (p.z > 0) d = tmin(d, x - .010f - (p.y - .190f) * .64f); if (x > .085f) { const float a = (p.y - .258f) / .100f, b = p.z / .092f; d = tmin(d, (sqrtf(a * a + b * b) - 1) * .09f); } return d; };
    f.paint(K ? AMBER : LIME, SOFT); skin(f, T, 2.5f, 80, 36, .0085f, vest);
    f.paint(SILVER, SOFT); skin(f, T, 2.5f, 96, 44, .0105f, [&](vec3 p) { const float x = fabsf(p.x); return tmin(vest(p), tmax(.0205f - fabsf(p.y - .078f), tmin(.0175f - fabsf(x - .100f), p.y - .070f))); });
    f.paint(V(.10f, .11f, .05f), SOFT); skin(f, T, 2.5f, 160, 30, .0120f, [&](vec3 p) { return p.z < 0 ? -1.f : tmin(tmin(p.y - .006f, .192f - p.y), .0038f - fabsf(p.x)); });
    f.paint(SKIN, SOFT); f.cyl(V(0, .300f, -.002f), V(0, .350f, 0), .072f, .072f, 18, 0);
}
static void head(Forge& f) {   // the neck at the origin
    const std::vector<Row> H = { { -.080f, .060f, .060f, .004f }, { -.072f, .122f, .118f, .004f }, { -.040f, .160f, .153f, .003f }, { .050f, .167f, .159f, .002f }, { .150f, .166f, .158f, 0 }, { .215f, .150f, .145f, 0 } };
    f.paint(SKIN, SOFT); skin(f, H, 3.3f, 48, 18, 0, all); f.both([&](float s) { f.ball(V(s * .166f, .030f, -.010f), V(.021f, .034f, .028f), 12, 7); }); f.ball(V(0, .010f, .164f), V(.021f, .017f, .018f), 12, 7);
    f.paint(HAIR, SOFT); skin(f, H, 3.3f, 72, 36, .008f, [](vec3 p) { return tmax(p.y - .125f, tmax(tmin(p.y + .010f, -.050f - p.z), tmin(p.y - .070f, .040f - p.z))); });
    f.paint(V(.020f, .014f, .012f), SOFT); f.both([&](float s) { const M34 o = f.m; f.m = f.m * mT(s * .056f, .050f, .1595f) * mS(1, 1, .45f); f.capsule(V(0, -.022f, 0), V(0, .028f, 0), .0150f, .0150f, 12); f.m = o; });
    // the hard hat: a dome with three ridges, a brim all the way round that is longer in front
    const std::vector<Row> D = { { .128f, .207f, .217f, -.002f }, { .170f, .206f, .216f, -.002f }, { .225f, .190f, .200f, -.002f }, { .272f, .155f, .164f, -.002f }, { .304f, .102f, .108f, -.002f }, { .319f, .048f, .050f, -.002f }, { .323f, .002f, .002f, -.002f } };
    f.own(SOFT); skin(f, D, 2.15f, 48, 24, 0, all); skin(f, { { .114f, .200f, .212f, .004f }, { .117f, .232f, .272f, .034f }, { .131f, .234f, .274f, .035f }, { .140f, .206f, .218f, 0 } }, 2.2f, 56, 9, 0, all);
    for (int k = -1; k < 2; k++) { const float x = k * .072f; vec3 p[17]; for (int i = 0; i < 17; i++) { const float a = -1 + i / 8.f, z = a * .150f; float lo = .17f, hi = .322f; for (int j = 0; j < 14; j++) { const float y = (lo + hi) * .5f, u = fabsf(x) / rowAt(D, y, &Row::x), v = fabsf(z) / rowAt(D, y, &Row::z); (powf(u, 2.15f) + powf(v, 2.15f) < 1 ? lo : hi) = y; } p[i] = V(x, lo - .002f, z - .002f); } const float r = k ? .011f : .016f; for (int i = 0; i < 16; i++) f.pipe(p[i], p[i + 1], r, 8); for (const vec3& q : p) f.ball(q, V(r, r, r), 8, 6); }
}
static void armU(Forge& f) { f.own(SOFT); f.capsule(V(0, 0, 0), V(0, .17f, 0), .062f, .054f, 18); }
static void armF(Forge& f) { f.own(SOFT); f.capsule(V(0, 0, 0), V(0, .098f, 0), .054f, .047f, 18); f.ring(V(0, .110f, 0), V(0, 1, 0), .035f, .014f, 18, 7); f.paint(SKIN, SOFT); f.cyl(V(0, .09f, 0), V(0, .164f, 0), .036f, .034f, 14, 0); }
// the right hand round a rail, laid out like hand() in models.h: palm outside, four fingers over the top and down inside, the thumb underneath
static void hand(Forge& f) {
    f.paint(SKIN, SOFT); f.ball(V(.014f, .010f, 0), V(.038f, .034f, .040f), 14, 9); f.capsule(V(.044f, .030f, -.026f), V(.044f, .094f, -.028f), .022f, .022f, 12); f.capsule(V(.044f, .030f, .026f), V(.044f, .094f, .028f), .022f, .022f, 12); f.box(V(.044f, .062f, 0), V(.043f, .086f, .056f), .006f);
    for (int i = 0; i < 4; i++) { const float z = -.036f + i * .024f, l = i == 0 || i == 3 ? .034f : .042f; f.capsule(V(.044f, .108f, z), V(-.034f, .112f, z), .0135f, .0130f, 10); f.capsule(V(-.036f, .111f, z), V(-.036f, .111f - l, z), .0130f, .0120f, 10); }
    f.capsule(V(.038f, .018f, -.030f), V(-.022f, .016f, -.032f), .0165f, .0155f, 10); f.capsule(V(-.022f, .016f, -.032f), V(-.038f, .038f, -.032f), .0155f, .0135f, 10);
}
// the same hand with nothing in it: fingers together and a little bent, the thumb in front
static void rest(Forge& f) {
    f.paint(SKIN, SOFT); f.ball(V(.004f, .034f, 0), V(.030f, .046f, .047f), 16, 10);
    for (int i = 0; i < 4; i++) { const float z = -.033f + i * .022f, l = i == 0 ? .026f : i == 3 ? .020f : .032f; f.capsule(V(.006f, .058f, z), V(.000f, .074f + l * .5f, z), .0150f, .0145f, 10); f.capsule(V(.000f, .074f + l * .5f, z), V(-.018f, .078f + l, z), .0145f, .0130f, 10); }
    f.capsule(V(-.002f, .022f, -.036f), V(-.012f, .060f, -.056f), .0175f, .0150f, 10);
}
static void thigh(Forge& f) { f.paint(TROUSER, SOFT); f.capsule(V(0, 0, 0), V(0, -.2464f, 0), .091f, .080f, 18); }
static void shin(Forge& f) { f.paint(TROUSER, SOFT); f.capsule(V(0, 0, 0), V(0, -.128f, 0), .080f, .077f, 18); f.ring(V(0, -.158f, 0), V(0, 1, 0), .063f, .016f, 20, 7); f.paint(V(.028f, .027f, .028f), SOFT); f.cyl(V(0, -.13f, 0), V(0, -.2016f, 0), .060f, .062f, 16, 0); }
static void foot(Forge& f) { f.paint(V(.028f, .027f, .028f), SOFT); f.ball(V(0, -.018f, -.010f), V(.071f, .052f, .074f), 16, 9); f.ball(V(0, -.032f, .072f), V(.074f, .038f, .080f), 16, 9); f.paint(V(.090f, .088f, .085f)); skin(f, { { -.0616f, .070f, .108f, .034f }, { -.0560f, .077f, .116f, .034f }, { -.0400f, .076f, .114f, .034f } }, 2.6f, 28, 3, 0, all); f.box(V(0, -.0605f, .034f), V(.098f, .002f, .17f), 0); }
static void (*const PARTS[10])(Forge&) = { body<0>, body<1>, head, armU, armF, hand, thigh, shin, foot, rest };
// two colors for every set of rooms, which of the two vests each of them wears, and the color of their ladders: the hue that is farthest from both of theirs
struct Crew { const char* name; u32 own[2]; int vest[2]; u32 ladder; };
static const Crew CREW[5] = { { "Orange and purple", { 0xff8a26, 0x9a55cf }, { 0, 0 }, 0x3fe08a }, { "Blue and yellow", { 0x3f86e6, 0xffc51f }, { 0, 0 }, 0xf04cc4 }, { "Teal and orange", { 0x22b0b0, 0xf4662a }, { 0, 1 }, 0xa45cf5 }, { "Navy and pink", { 0x2f55bd, 0xff82a8 }, { 0, 1 }, 0xb4e632 }, { "Red and green", { 0xe8362a, 0x3fa845 }, { 1, 0 }, 0x5a78ff } };
}
