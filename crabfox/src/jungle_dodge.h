// jungle_dodge.h - goochie: things standing in the lane to steer round on the jungle island's ground levels (not above the
// canopy), a few per level, made of whatever grows or stands there. They play like the Pillar Straits' pillars.
#pragma once

static bool jungleGround(int look) { return look == 1 || look == 2 || look == 4 || look == 5 || look == 6; }
static int jungleDodgeKind(u32 seed) { return (int)(hashf(seed, 2, 5) * 2) & 1; }   // each look has two kinds
// how tall one stands above the water: shots pass over it
static float jungleDodgeTop(int look, u32 seed) { float h = hashf(seed, 1, 5); return look == 1 ? 16 + h * 5 : look == 2 ? 26 + h * 5 : look == 4 ? 17 + h * 6 : look == 5 ? 17 + h * 6 : 18 + h * 6; }

// base: its foot. r: how wide it counts as (the shape fills just that at the heights the crab flies). top: how tall
static void jungleDodge(std::vector<Vtx>& o, std::vector<Vtx>& g, int look, vec3 base, float r, float top, u32 seed, bool brk, float flash, float t, vec3 cam) {
    size_t s0 = o.size(); int kind = jungleDodgeKind(seed); auto H = [&](int i, int j) { return hashf(seed, i, 100 + j); };
    float dz = clampf((base.z - .5f) / 3.5f, 0, 1); dz = dz * dz * (3 - 2 * dz);   // melts away once it has passed you
    float ga = (1 - dz) * smooth(-RUN_Z_DODGE, -RUN_Z_DODGE + 90, base.z);
    switch (look) {
    case 1:
        if (kind) {   // three palms grown from one root, their trunks close together
            const vec3 f[3] = { { -.52f, 0, .1f }, { .55f, 0, 0 }, { .05f, 0, .5f } };
            for (int i = 0; i < 3; i++) jPalm(o, base + f[i] - V(0, .5f, 0), top * (i == 2 ? .78f : .92f + .12f * i), .035f + .03f * H(i, 1), i == 0 ? PI : i == 1 ? 0 : 1.4f, t, seed % 97 + i * 5);
            for (int i = 0; i < 4; i++) { float a = i * 1.6f + seed % 7; iRock(o, base + V(cosf(a) * 1.5f, .1f, sinf(a) * 1.2f), V(.7f, .55f, .6f), seed + i, V(.66f, .60f, .50f), V(.95f, .87f, .66f), .8f); }
        } else {   // a sea stack left standing on the beach: banded sandstone, barnacles and weed low down, grass and a small palm on top
            float y = base.y - .5f; int i = 0; for (; y < base.y + top - 5 && i < 9; i++) { float hh = 2.7f + H(i, 2) * 1.2f, w = r * (i ? .98f + .2f * H(i, 3) : 1.35f);
                iRock(o, base + V((H(i, 4) - .5f) * .3f, y - base.y + hh * .5f, 0), V(w, hh * .85f, w * .95f), seed + i * 3, i & 1 ? V(.80f, .60f, .40f) : V(.66f, .46f, .32f), V(.92f, .78f, .54f), .7f, 8, 5); y += hh * .92f; }
            for (int k = 0; k < 9; k++) { float a = H(k, 5) * PI; sphere(o, base + V(cosf(a) * r * 1.0f, .6f + H(k, 6) * 2.4f, sinf(a) * r * 1.0f), .16f + .12f * H(k, 7), V(.88f, .88f, .80f), M_LIT); }
            jBush(o, V(base.x, y + .3f, base.z), 1.0f, V(.36f, .66f, .26f), seed % 31); jPalm(o, V(base.x + .2f, y, base.z), 5.5f, .18f, H(0, 8) * 6.28f, t, seed % 89);
        } break;
    case 2:
        if (kind) {   // a jungle giant standing in the river, moss up one side, vines off its crown
            jTree(o, base - V(0, 1, 0), top, r * 1.12f, V((H(0, 1) - .5f) * 2, 0, 0), seed % 101, V(.20f, .46f, .17f));
            for (int k = 0; k < 6; k++) { float y = 2 + k * 2.4f, a = .4f + H(k, 2) * 2.3f; ellip(o, xfAt(base + V(cosf(a) * r * .8f, y, r * (1.02f - .012f * y))), V(0, 0, 0), V(.5f, 1.2f, .22f), 6, 4, V(.40f, .62f, .20f), V(.24f, .42f, .14f)); }
            for (int k = 0; k < 4; k++) { float a = k * 1.7f + seed % 5; jVine(o, base + V(cosf(a) * 3.4f, top, sinf(a) * 2.4f), 9 + H(k, 3) * 6, t, seed % 77 + k); }
        } else {   // a pillar of river rock, green on every ledge, creepers down its face
            float y = base.y - 1; int i = 0; for (; y < base.y + top - 7 && i < 10; i++) { float hh = 2.8f + H(i, 2) * 1.4f, w = r * (i ? 1.0f + .2f * H(i, 3) : 1.4f);
                iRock(o, base + V((H(i, 4) - .5f) * .35f, y - base.y + hh * .5f, 0), V(w, hh * .85f, w), seed + i * 3, i & 1 ? V(.46f, .44f, .36f) : V(.36f, .36f, .30f), V(.38f, .62f, .20f), 1, 8, 5); y += hh * .92f;
                if (i & 1) jBush(o, V(base.x + (H(i, 5) - .5f) * r, y - .3f, base.z + r * .55f), .42f, V(.34f, .60f, .22f), seed % 31 + i); }
            jBush(o, V(base.x, y, base.z), 1.5f, V(.30f, .56f, .20f), seed % 29);
            for (int k = 0; k < 3; k++) jVine(o, V(base.x + (k - 1) * .75f, y, base.z + r * 1.05f), 8 + H(k, 6) * 8, t, seed % 77 + k, V(.26f, .50f, .18f));
        } break;
    case 4:
        if (kind) {   // a temple column: plinth, fluted drums that have shifted a little, a chipped capital, creepers
            vec3 st = V(.74f, .71f, .60f); iBox(o, base + V(0, .5f, 0), V(1.5f, .6f, 1.5f), st * .85f, V(.42f, .54f, .30f)); float y = 1.1f; int i = 0;
            for (; y < top - 1.4f && i < 9; i++) { float hh = tmin(2.6f, top - 1.4f - y); vec3 c = base + V((H(i, 1) - .5f) * .16f, y, (H(i, 2) - .5f) * .16f), k = mix(st * (.86f + .16f * H(i, 3)), V(.44f, .54f, .32f), H(i, 4) * .4f);
                iTube(o, c, c + V(0, hh - .14f, 0), r * .95f, r * .95f, 12, k); iTube(o, c + V(0, hh - .14f, 0), c + V(0, hh, 0), r * .82f, r * .82f, 10, st * .45f, M_LIT, false);
                for (int f = 0; f < 5; f++) { float a = .3f + f * .63f; vec3 q = V(cosf(a) * r * .95f, 0, sinf(a) * r * .95f); iBox(o, c + q + V(0, hh * .47f, 0), V(.06f, hh * .40f, .05f), k * .55f); } y += hh; }
            iBox(o, base + V(0, y + .25f, 0), V(1.35f, .28f, 1.35f), st * .92f); iBox(o, xfRot(xfAt(base + V(.1f, y + .85f, 0)), V(0, 0, 1), .05f), V(0, 0, 0), V(1.65f, .38f, 1.6f), st, V(.40f, .54f, .28f));
            for (int k = 0; k < 3; k++) jVine(o, base + V((k - 1) * .9f, y, r * 1.1f), 5 + H(k, 5) * 8, t, seed % 77 + k, V(.24f, .46f, .18f));
        } else {   // a totem: stone faces one on another, each its own brow, eyes and teeth, the eyes alight
            float y = 0; for (int i = 0; y < top - 2.5f && i < 6; i++) { float hh = 3.5f; vec3 st = mix(i & 1 ? V(.62f, .56f, .44f) : V(.50f, .52f, .46f), V(.38f, .50f, .28f), H(i, 1) * .35f); Xf x = xfRot(xfAt(base + V(0, y + hh * .5f, 0)), V(0, 1, 0), (H(i, 2) - .5f) * .22f);
                iBox(o, x, V(0, 0, 0), V(r * .92f, hh * .48f, r * .85f), st, st * 1.1f); float fz = r * .85f; vec3 dk = V(.10f, .09f, .08f);
                iBox(o, x, V(0, 1.05f, fz), V(r * 1.02f, .24f, .24f), st * 1.12f); iBox(o, x, V(0, .30f, fz), V(.20f, .55f, .30f), st * 1.08f);
                for (int e = -1; e <= 1; e += 2) { iBox(o, x, V(e * .55f, .52f, fz + .02f), V(.27f, .22f, .05f), dk); vec3 p = x(V(e * .55f, .52f, fz + .12f)); sprite(g, p, .38f, G_SOFT, V(1, .62f, .20f), (.75f + .2f * sinf(t * 3 + i)) * ga); iBox(o, x, V(e * (r + .02f), .1f, 0), V(.16f, .7f, .35f), st * .9f); }
                if (H(i, 3) < .5f) { iBox(o, x, V(0, -.85f, fz + .02f), V(.70f, .36f, .05f), dk); for (int q = -2; q <= 2; q++) iBox(o, x, V(q * .28f, -.66f, fz + .08f), V(.10f, .17f, .05f), V(.86f, .82f, .68f)); }
                else { iBox(o, x, V(0, -.85f, fz + .04f), V(.74f, .14f, .08f), dk); for (int e = -1; e <= 1; e += 2) iBox(o, x, V(e * .5f, -.70f, fz + .10f), V(.10f, .30f, .06f), V(.86f, .82f, .68f)); }
                y += hh * .97f; }
            jBush(o, base + V(0, y, 0), .9f, V(.32f, .54f, .24f), seed % 31);
        } break;
    case 5:
        if (kind) {   // goochie: the same jagged black rock as the other one, but forked: two horns with lava welling up between them and running down the front
            const float fork = top * .56f, tall = H(0, 7) < .5f ? -1.0f : 1.0f; float y = -.8f;
            for (int i = 0; y < fork && i < 7; i++) { float hh = 2.6f + H(i, 1) * .9f, w = r * (i ? 1.10f : 1.5f); iRock(o, base + V((H(i, 2) - .5f) * .3f, y + hh * .5f, 0), V(w, hh * .9f, w), seed + i * 3, i & 1 ? V(.27f, .22f, .22f) : V(.19f, .16f, .17f), V(.36f, .28f, .26f), .8f, 7, 5); y += hh * .9f; }
            for (int s = -1; s <= 1; s += 2) { const float end = s == tall ? top : top * .82f; float yy = y - 1.2f; int i = 0;
                for (; yy < end - 2.6f && i < 5; i++) { float hh = 2.2f + H(i + 10, 1) * .7f, u = (yy - y) / tmax(1.0f, top - y), w = r * (.62f - .2f * u); iRock(o, base + V(s * r * (.56f + .30f * u), yy + hh * .5f, 0), V(w, hh * .9f, w), seed + 40 + i * 3 + s, i & 1 ? V(.27f, .22f, .22f) : V(.20f, .17f, .18f), V(.36f, .28f, .26f), .8f, 7, 5); yy += hh * .85f; }
                spike(o, JI, base + V(s * r * .82f, yy - .5f, 0), base + V(s * r * 1.05f, end, 0), r * .42f, 6, V(.22f, .18f, .18f), M_LIT, false, false); }
            sprite(g, base + V(0, y + .4f, r * .5f), 1.7f, G_SOFT, V(1, .50f, .12f), .8f * ga);
            const float wd = .19f + len(base - cam) * .002f; vec3 p = base + V(0, y + .2f, r * 1.06f); const int NS = 9;   // the lava: one stream winding down, two thin ones splitting off it
            for (int k = 1; k <= NS; k++) { float u = k / (float)NS; vec3 q = base + V((H(k, 4) - .5f) * r * 1.0f, (y + .2f) * (1 - u) + .2f, r * 1.06f); beam(g, p, q, wd * (1.25f - .4f * u), V(1, .46f, .09f), .95f * ga, cam);
                if (k == 3 || k == 6) { float s = q.x < base.x ? 1.0f : -1.0f; vec3 a = q; for (int j = 0; j < 3; j++) { vec3 b = V(base.x + clampf(a.x - base.x + s * (.25f + .3f * H(k + j, 6)), -r * .75f, r * .75f), a.y - 1.0f, a.z); beam(g, a, b, wd * .7f, V(1, .38f, .06f), .85f * ga, cam); a = b; } } p = q; }
        } else {   // a jagged black spire, split, the cracks running with lava
            float y = -.8f; for (int i = 0; y < top - 3 && i < 9; i++) { float hh = 3 + H(i, 1), w = r * (i ? 1.12f - .28f * y / top : 1.45f); iRock(o, base + V((H(i, 2) - .5f) * .3f, y + hh * .5f, 0), V(w, hh * .9f, w), seed + i * 3, i & 1 ? V(.27f, .22f, .22f) : V(.19f, .16f, .17f), V(.36f, .28f, .26f), .8f, 7, 5); y += hh * .9f; }
            spike(o, JI, base + V(0, y - .6f, 0), base + V(.3f, top, 0), r * .75f, 6, V(.22f, .18f, .18f), M_LIT, false, false);
            for (int k = 0; k < 4; k++) { vec3 p = base + V((H(k, 3) - .5f) * r * 1.2f, 1 + k * 3.2f, r * 1.02f); for (int s = 0; s < 4; s++) { vec3 q = V(base.x + clampf(p.x - base.x + (H(k * 5 + s, 4) - .5f) * 1.2f, -r * .7f, r * .7f), p.y + 1.3f, p.z); beam(g, p, q, .17f + len(p - cam) * .002f, V(1, .42f, .08f), .9f * ga, cam); p = q; } }
        }
        sprite(g, base + V(0, .5f, r), r * 3, G_SOFT, V(1, .45f, .10f), .55f * ga); break;
    case 6: {
        const vec3 CC[3] = { { .95f, .32f, .85f }, { .30f, .85f, .95f }, { .70f, .36f, 1 } }; vec3 c = CC[(int)(H(0, 1) * 3) % 3];
        if (kind) {   // one great crystal standing in the river, smaller ones leaning on it
            jCrystal(o, base - V(0, 1, 0), V((H(0, 2) - .5f) * .05f, 1, 0), top + 1, r * .98f, c, seed % 991);
            for (int k = 0; k < 5; k++) { float a = k * 1.26f + seed % 7; jCrystal(o, base + V(cosf(a) * r * .5f, -.8f, sinf(a) * r * .5f), V(cosf(a) * .16f, 1, sinf(a) * .16f), 4 + H(k, 3) * 5, .42f, k & 1 ? c : CC[k % 3], seed % 97 + k); }
        } else {   // a dripstone column: rings of stone, narrow waisted, crystals sprouting from it
            float y = -1; for (int i = 0; y < top - 3 && i < 10; i++) { float hh = 2.5f + H(i, 4) * .9f, w = r * (i ? 1.18f - .30f * smooth(0, 1, y / top) : 1.6f) * (i & 1 ? 1.0f : .88f); iRock(o, base + V((H(i, 5) - .5f) * .25f, y + hh * .5f, 0), V(w, hh * .85f, w), seed + i * 3, i & 1 ? V(.80f, .60f, 1.0f) : V(.60f, .50f, .92f), V(.55f, .92f, 1.0f), .8f, 9, 5); y += hh * .9f; }
            spike(o, JI, base + V(0, y - .8f, 0), base + V(.2f, top + 1, 0), r * .72f, 8, V(.50f, .38f, .74f), M_LIT, false, false);
            for (int k = 0; k < 6; k++) { float a = .3f + (k & 1 ? 1.9f : 0) + H(k, 6) * .7f; for (int q = 0; q < 2; q++) jCrystal(o, base + V(cosf(a) * r * .6f, 1.2f + k * 2.3f + q * .3f, sinf(a) * r * .7f), V(cosf(a) * (q ? 1.0f : .45f), 1, .5f), 2.0f + H(k, 7) * 1.3f - q * .6f, .36f, c, seed % 97 + k + q * 9); }
        }
        for (int k = 0; k < 3; k++) sprite(g, base + V(0, 2.5f + k * 5, r), 4, G_SOFT, c, .24f * ga); break; }
    default: break;
    }
    // something round its foot, so it sits in the ground it's on: ripples in the water, a glow on the lava
    if (look == 2 || look == 6) for (int k = 0; k < 2; k++) { float f = fmodf(t * .5f + k * .5f, 1.0f), w = r * (1.3f + f * 1.6f); vec3 c = look == 2 ? V(.85f, 1, .85f) : V(.5f, .9f, 1); vec3 p = base + V(w, .1f, 0); for (int i = 1; i <= 12; i++) { float a = i * PI / 6; vec3 q = base + V(cosf(a) * w, .1f, sinf(a) * w); beam(g, p, q, .10f, c, .5f * (1 - f) * ga, cam); p = q; } }
    if (brk) for (int k = 0; k < 4; k++) sprite(g, V(base.x + (H(k, 31) - .5f) * r, base.y + 3 + k * 3.5f, base.z + r), .8f, G_SOFT, V(1, .55f, .15f), (.45f + .3f * sinf(t * 5 + k)) * ga);   // the editor's breakable ones
    if (flash > 0) for (size_t k = s0; k < o.size(); k++) { o[k].r = o[k].g = o[k].b = 255; o[k].m = M_EMIT; }
    if (dz > 0) { i8 d = (i8)(dz * 127); for (size_t k = s0; k < o.size(); k++) o[k].pad = d; }
}
