// bushes.h - the fourteen kinds of bush, and which of them grows where. Included by details.h.
// They are little solid shapes in the ground mesh, only near the player, and you drive straight through them.
#pragma once

enum { BU_BOX, BU_CONE, BU_HYDRANGEA, BU_ROSE, BU_LAVENDER, BU_AZALEA, BU_FORSYTHIA, BU_JUNIPER, BU_HOLLY, BU_FLAME, BU_FERN, BU_PAMPAS, BU_SAGE, BU_AGAVE, BU_COUNT };
static const char* BUSH_NAME[BU_COUNT] = { "boxwood", "clipped cone", "hydrangea", "rose bush", "lavender", "azalea", "forsythia", "juniper", "holly", "burning bush", "fern", "pampas grass", "sagebrush", "agave" };
static thread_local int* t_bushes;   // the self-test counts them here

// a leafy mound, r across the middle and h tall. The light catches the top and the color darkens toward the ground; the
// normals lean upward so the shaded side stays green
static void mound(MB& mb, vec3 p, float r, float h, C3 col, float lumpy, u32& s) {
    const int S = 6; vec3 a[S], b[S], c[S], n[S], m[S]; float turn = rnd01(s) * PI; vec3 top = p + V((rnd01(s) - 0.5f) * r * lumpy, h, (rnd01(s) - 0.5f) * r * lumpy); C3 low = dimC(col, 0.55f), mid = dimC(col, 0.82f), hi = dimC(col, 1.1f);
    for (int k = 0; k < S; k++) { float t = turn + k * 2 * PI / S, q = r * (1 + (rnd01(s) - 0.5f) * lumpy), w = h * (1 + (rnd01(s) - 0.5f) * lumpy * 0.5f); vec3 d = V(cosf(t), 0, sinf(t));
        a[k] = p + d * (q * 0.78f) - V(0, 0.25f, 0); b[k] = p + d * q + V(0, w * 0.42f, 0); c[k] = p + d * (q * 0.66f) + V(0, w * 0.84f, 0); n[k] = norm(d + V(0, 0.8f, 0)); m[k] = norm(d + V(0, 1.8f, 0)); }
    auto v = [&](vec3 q, vec3 nn, C3 cc) { mb.vert(q, nn, cc, 26); };
    for (int k = 0; k < S; k++) { int j = (k + 1) % S;
        v(a[k], n[k], low); v(a[j], n[j], low); v(b[j], n[j], mid); v(a[k], n[k], low); v(b[j], n[j], mid); v(b[k], n[k], mid);
        v(b[k], n[k], mid); v(b[j], n[j], mid); v(c[j], m[j], hi); v(b[k], n[k], mid); v(c[j], m[j], hi); v(c[k], m[k], hi);
        v(c[k], m[k], hi); v(c[j], m[j], hi); v(top, V(0, 1, 0), hi); }
}
// blossoms or berries dotted over a mound: n of them, each q across
static void dots(MB& mb, vec3 p, float r, float h, int n, float q, C3 col, u32& s) {
    for (int k = 0; k < n; k++) { float t = (k + rnd01(s) * 0.7f) * 2.4f, up = 0.4f + 0.58f * (k + 0.5f) / n, out = up < 0.58f ? 1.0f : 1.0f - 0.95f * (up - 0.58f) / 0.42f; vec3 d = V(cosf(t), 0, sinf(t)), o = p + d * (r * out + 0.02f) + V(0, h * up + 0.02f, 0), side = V(-d.z, 0, d.x) * q, rise = norm(V(0, 1, 0) - d * (up * 0.8f)) * q, tip = o + norm(d * (1.05f - up) + V(0, up, 0)) * (q * 0.6f); C3 c = dimC(col, 0.85f + 0.3f * rnd01(s)); vec3 nn = norm(d * 0.5f + V(0, 1, 0));   // three-sided studs
        vec3 e0 = o + rise, e1 = o - rise * 0.5f + side * 0.87f, e2 = o - rise * 0.5f - side * 0.87f; mb.tri(e0, e1, tip, nn, dimC(c, 1.12f), 26); mb.tri(e1, e2, tip, nn, dimC(c, 0.85f), 26); mb.tri(e2, e0, tip, nn, c, 26); }
}
// a leaf that arches out from the middle: up by rise at its halfway point, and its tip at height end
static void blade(MB& mb, vec3 p, vec3 d, float len, float w, float rise, float end, C3 low, C3 tip) {
    vec3 sd = V(-d.z, 0, d.x) * (w * 0.5f), m = p + d * (len * 0.5f) + V(0, rise, 0), t = p + d * len + V(0, end, 0), n = V(0, 1, 0); p.y -= 0.08f;
    mb.vert(p, n, low, 26); mb.vert(m - sd, n, tip, 26); mb.vert(m + sd, n, tip, 26); mb.vert(m - sd, n, tip, 26); mb.vert(t, n, tip, 26); mb.vert(m + sd, n, tip, 26);
}
// a proper bush: three lumps of leaves grown together, every facet its own shade, with nd blossoms of size q on each
static void leafy3(MB& mb, vec3 p, float r, float h, C3 col, u32& s, int nd = 0, float q = 0, C3 dot = C3()) {
    float turn = rnd01(s) * 2 * PI; const int S = 5;
    for (int i = 0; i < 3; i++) { float at = turn + i * 2.1f, lr = r * (0.66f + 0.14f * rnd01(s)), lh = h * (i == 0 ? 1.0f : 0.68f + 0.2f * rnd01(s)); vec3 c = p + V(cosf(at), 0, sinf(at)) * (r * 0.46f), a[S], b[S], n[S], top = c + V((rnd01(s) - 0.5f) * lr * 0.5f, lh, (rnd01(s) - 0.5f) * lr * 0.5f);
        for (int k = 0; k < S; k++) { float t = at + (k + 0.4f * rnd01(s)) * 2 * PI / S; vec3 d = V(cosf(t), 0, sinf(t)); a[k] = c + d * (lr * 0.8f) - V(0, 0.25f, 0); b[k] = c + d * (lr * (0.88f + 0.24f * rnd01(s))) + V(0, lh * (0.48f + 0.2f * rnd01(s)), 0); n[k] = norm(d + V(0, 1.1f, 0)); }
        for (int k = 0; k < S; k++) { int j = (k + 1) % S; C3 lo = dimC(col, 0.5f + 0.1f * rnd01(s)), mi = dimC(col, 0.72f + 0.18f * rnd01(s)), hi = dimC(col, 0.95f + 0.3f * rnd01(s)); mb.vert(a[k], n[k], lo, 26); mb.vert(a[j], n[j], lo, 26); mb.vert(b[j], n[j], mi, 26); mb.vert(a[k], n[k], lo, 26); mb.vert(b[j], n[j], mi, 26); mb.vert(b[k], n[k], mi, 26); mb.vert(b[k], n[k], hi, 26); mb.vert(b[j], n[j], hi, 26); mb.vert(top, V(0, 1, 0), hi, 26); }
        if (nd) dots(mb, c, lr, lh, nd, q, dot, s); }
}
static void bush(MB& mb, int kind, vec3 p, float sc, u32& s) {
    if (t_bushes) t_bushes[kind]++;
    auto pick = [&](vec3 a, vec3 b) { return jitterC(mix(a, b, rnd01(s)), s, 0.15f); };
    float r = (0.55f + 0.15f * rnd01(s)) * sc, h = (0.75f + 0.3f * rnd01(s)) * sc; u32 v = rnd32(s) >> 8;
    switch (kind) {
    case BU_BOX: mound(mb, p, r, r * 1.6f, pick(V(0.11f, 0.30f, 0.10f), V(0.17f, 0.37f, 0.12f)), 0.06f, s); break;   // clipped into a ball
    case BU_CONE: { C3 c = pick(V(0.08f, 0.26f, 0.11f), V(0.12f, 0.31f, 0.13f)); h *= 1.6f; for (int k = 0; k < 8; k++) { float a0 = k * PI / 4, a1 = a0 + PI / 4; vec3 d0 = V(cosf(a0), 0, sinf(a0)), d1 = V(cosf(a1), 0, sinf(a1)), n0 = norm(d0 + V(0, 0.8f, 0)), n1 = norm(d1 + V(0, 0.8f, 0)); mb.vert(p + d0 * (r * 0.8f) - V(0, 0.2f, 0), n0, dimC(c, 0.65f), 26); mb.vert(p + d1 * (r * 0.8f) - V(0, 0.2f, 0), n1, dimC(c, 0.65f), 26); mb.vert(p + V(0, h, 0), V(0, 1, 0), dimC(c, 1.25f), 26); } break; }
    case BU_HYDRANGEA: { static const vec3 C[4] = { { 0.30f, 0.38f, 0.64f }, { 0.62f, 0.30f, 0.46f }, { 0.58f, 0.58f, 0.54f }, { 0.44f, 0.30f, 0.60f } }; leafy3(mb, p, r * 1.1f, h, pick(V(0.13f, 0.32f, 0.11f), V(0.18f, 0.38f, 0.13f)), s, 5, 0.21f * sc, colv(C[v % 4])); break; }
    case BU_ROSE: { static const vec3 C[4] = { { 0.60f, 0.06f, 0.08f }, { 0.64f, 0.28f, 0.38f }, { 0.60f, 0.58f, 0.52f }, { 0.64f, 0.42f, 0.10f } }; leafy3(mb, p, r * 0.95f, h * 1.15f, pick(V(0.10f, 0.27f, 0.10f), V(0.14f, 0.32f, 0.11f)), s, 6, 0.13f * sc, colv(C[v % 4])); break; }
    case BU_LAVENDER: { C3 g = pick(V(0.27f, 0.36f, 0.24f), V(0.32f, 0.40f, 0.28f)), f = pick(V(0.36f, 0.22f, 0.58f), V(0.44f, 0.30f, 0.62f)); mound(mb, p, r * 0.85f, h * 0.42f, g, 0.2f, s); for (int k = 0; k < 14; k++) { float a = k * 2.4f, q = sqrtf((k + 0.5f) / 14); vec3 d = V(cosf(a), 0, sinf(a)), o = p + d * (r * 0.75f * q) + V(0, h * 0.34f, 0), t = o + d * (r * 0.4f * q) + V(0, h * (0.5f + 0.2f * rnd01(s)), 0), sd = V(-d.z, 0, d.x) * (0.05f * sc); mb.tri(o - sd * 0.3f, o + sd * 0.3f, mix(o, t, 0.39f), V(0, 1, 0), g, 26); mb.tri(mix(o, t, 0.4f) + sd, t, mix(o, t, 0.4f) - sd, V(0, 1, 0), f, 26); } break; }
    case BU_AZALEA: { static const vec3 C[3] = { { 0.62f, 0.16f, 0.36f }, { 0.64f, 0.32f, 0.42f }, { 0.62f, 0.20f, 0.14f } }; C3 c = jitterC(C[v % 3], s, 0.15f); leafy3(mb, p, r * 1.2f, h * 0.75f, pick(V(0.12f, 0.30f, 0.10f), V(0.16f, 0.36f, 0.12f)), s, 8, 0.24f * sc, c); break; }   // all flower, with a few leaves showing
    case BU_FORSYTHIA: { C3 lo = pick(V(0.34f, 0.32f, 0.10f), V(0.38f, 0.36f, 0.12f)), y = pick(V(0.60f, 0.48f, 0.06f), V(0.64f, 0.54f, 0.10f)); for (int k = 0; k < 18; k++) { float a = k * 2.4f + rnd01(s) * 0.4f, q = 0.35f + 0.65f * (k % 6) / 5.0f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * 1.7f * q, 0.2f * sc, h * (1.35f - 0.35f * q), h * (1.35f - 1.0f * q), lo, dimC(y, 0.8f + 0.3f * rnd01(s))); } break; }
    case BU_JUNIPER: { C3 c = pick(V(0.15f, 0.32f, 0.27f), V(0.22f, 0.38f, 0.32f)); mound(mb, p, r * 1.1f, h * 0.4f, dimC(c, 0.8f), 0.4f, s); for (int k = 0; k < 14; k++) { float a = k * 2.4f + rnd01(s) * 0.5f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * (1.3f + 0.7f * rnd01(s)), 0.3f * sc, h * (0.32f + 0.18f * rnd01(s)), h * (0.3f + 0.35f * rnd01(s)), dimC(c, 0.6f), dimC(c, 0.9f + 0.3f * rnd01(s))); } break; }
    case BU_HOLLY: leafy3(mb, p, r, h * 1.35f, pick(V(0.07f, 0.23f, 0.10f), V(0.10f, 0.28f, 0.12f)), s, 4, 0.09f * sc, col3(0.62f, 0.06f, 0.05f)); break;
    case BU_FLAME: { C3 c = pick(V(0.52f, 0.08f, 0.06f), V(0.60f, 0.20f, 0.06f)); leafy3(mb, p, r * 1.05f, h * 1.3f, c, s, 5, 0.19f * sc, dimC(c, 1.15f)); break; }   // the studs are sprigs of leaves
    case BU_FERN: { C3 c = pick(V(0.16f, 0.40f, 0.10f), V(0.24f, 0.48f, 0.14f)); for (int k = 0; k < 11; k++) { float a = k * 2 * PI / 11 + rnd01(s) * 0.3f, q = k & 1 ? 1.0f : 0.72f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * 1.7f * q, 0.3f * sc, h * (1.1f - 0.4f * q), h * (0.85f - 0.65f * q), dimC(c, 0.55f), dimC(c, k & 1 ? 0.9f : 1.15f)); } break; }
    case BU_PAMPAS: { C3 g = pick(V(0.34f, 0.42f, 0.17f), V(0.42f, 0.46f, 0.20f)), f = pick(V(0.56f, 0.50f, 0.40f), V(0.62f, 0.56f, 0.46f)); for (int k = 0; k < 14; k++) { float a = k * 2.4f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * (1.1f + 0.7f * rnd01(s)), 0.09f * sc, h * 0.95f, h * 0.35f, dimC(g, 0.6f), g); }
        for (int k = 0; k < 5; k++) { float a = k * 2.4f + 1; vec3 d = V(cosf(a), 0, sinf(a)), t = p + d * (r * 0.4f) + V(0, h * (1.7f + 0.3f * rnd01(s)), 0), m = mix(p, t, 0.62f), sd = V(-d.z, 0, d.x) * (0.13f * sc), sd2 = d * (0.13f * sc); mb.tri(p - sd * 0.12f, p + sd * 0.12f, m, V(0, 1, 0), g, 26); for (int q = 0; q < 2; q++) { vec3 e = q ? sd2 : sd; mb.tri(m, m + (t - m) * 0.4f + e, m + (t - m) * 0.4f - e, V(0, 1, 0), dimC(f, 0.88f), 26); mb.tri(m + (t - m) * 0.4f + e, t, m + (t - m) * 0.4f - e, V(0, 1, 0), f, 26); } } break; }
    case BU_SAGE: { C3 c = pick(V(0.36f, 0.40f, 0.30f), V(0.44f, 0.47f, 0.36f)); leafy3(mb, p, r * 0.8f, h * 0.7f, c, s, 6, 0.15f * sc, dimC(c, 1.12f)); for (int k = 0; k < 9; k++) { float a = k * 2.4f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * 1.2f, 0.13f * sc, h * 0.6f, h * (0.6f + 0.4f * rnd01(s)), dimC(c, 0.6f), dimC(c, 1.1f)); } break; }
    case BU_AGAVE: { C3 c = pick(V(0.24f, 0.38f, 0.30f), V(0.32f, 0.45f, 0.34f)); for (int k = 0; k < 15; k++) { float a = k * 2.4f, q = 1 - k / 15.0f; blade(mb, p, V(cosf(a), 0, sinf(a)), r * (0.35f + 1.0f * q), 0.22f * sc, h * (0.62f - 0.4f * q), h * (1.1f - 0.75f * q), dimC(c, 0.6f), dimC(c, k & 1 ? 0.9f : 1.12f)); } break; }
    }
}
// what grows where. Bushes come in drifts of one kind, a dozen metres across; a garden passes its own hash as the roll
enum { BED_GARDEN, BED_PARK, BED_WILD };
static int pickBush(int where, const Bio& b, double wx, double wz, float y, u32 roll) {
    static const u8 GARDEN[] = { BU_BOX, BU_HYDRANGEA, BU_ROSE, BU_LAVENDER, BU_AZALEA, BU_CONE, BU_HYDRANGEA, BU_ROSE, BU_FORSYTHIA, BU_HOLLY, BU_FLAME, BU_JUNIPER };
    static const u8 PARK[] = { BU_AZALEA, BU_HYDRANGEA, BU_FORSYTHIA, BU_FERN, BU_ROSE, BU_PAMPAS, BU_LAVENDER, BU_HOLLY, BU_FLAME, BU_JUNIPER, BU_BOX };
    static const u8 FOREST[] = { BU_FERN, BU_FERN, BU_FERN, BU_HOLLY, BU_AZALEA, BU_JUNIPER }, FIELD[] = { BU_LAVENDER, BU_FORSYTHIA, BU_HOLLY, BU_FLAME, BU_FERN, BU_ROSE }, HILL[] = { BU_JUNIPER, BU_JUNIPER, BU_FERN, BU_FLAME }, COAST[] = { BU_PAMPAS, BU_PAMPAS, BU_JUNIPER, BU_AGAVE }, DRY[] = { BU_SAGE, BU_AGAVE, BU_SAGE };
    if (where == BED_GARDEN) return GARDEN[roll % sizeof GARDEN];
    const u8* L = FIELD; int n = sizeof FIELD;
    if (b.desert > 0.5f) { L = DRY; n = sizeof DRY; } else if (where == BED_PARK) { L = PARK; n = sizeof PARK; } else if (b.mount > 0.3f) { L = HILL; n = sizeof HILL; } else if (y < 5) { L = COAST; n = sizeof COAST; } else if (b.forest > 0.4f) { L = FOREST; n = sizeof FOREST; }
    double q = 13, jx = (vnoise(wx / 9, wz / 9, g_seed + 671) - 0.5) * q, jz = (vnoise(wx / 9, wz / 9, g_seed + 672) - 0.5) * q; u32 f = hash2((int)floor((wx + jx) / q), (int)floor((wz + jz) / q), g_seed + 673);
    return L[(roll % 4 ? f : roll >> 2) % n];
}
