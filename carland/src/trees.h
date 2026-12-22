// trees.h - the twenty kinds of tree, and which of them grows where. Included by world.h.
// Near the player a tree is a billboard sprite (drawTree in sandbox.h draws each kind); far off it's a simple solid
// shape in the same place, the same size and the same color.
#pragma once

enum { SP_OAK, SP_MAPLE, SP_BIRCH, SP_WILLOW, SP_POPLAR, SP_CYPRESS, SP_CHERRY, SP_JACARANDA, SP_GINKGO, SP_FRUIT, SP_ACACIA, SP_STONEPINE, SP_EUCALYPTUS, SP_SPRUCE, SP_SNOWSPRUCE, SP_REDWOOD, SP_PALM, SP_DATE, SP_JOSHUA, SP_DEAD, SP_COUNT };
enum { FAR_ROUND, FAR_CONE, FAR_COLUMN, FAR_FLAT, FAR_PALM, FAR_BARE };   // the solid shape it is from a distance
struct Species { const char* name; float h0, h1, w, trunk; vec3 a, b, bark; u8 solid; };   // height range, half the crown's width, trunk radius to crash into, leaf color from a to b
static const Species SPECIES[SP_COUNT] = {
    { "oak",           6.5f, 9.5f, 2.6f, 0.38f, { 0.20f, 0.36f, 0.10f }, { 0.32f, 0.48f, 0.10f }, { 0.16f, 0.11f, 0.08f }, FAR_ROUND },
    { "maple",         7.0f, 10.f, 2.4f, 0.35f, { 0.46f, 0.10f, 0.05f }, { 0.60f, 0.27f, 0.06f }, { 0.18f, 0.12f, 0.09f }, FAR_ROUND },
    { "birch",         8.0f, 12.f, 1.8f, 0.22f, { 0.29f, 0.42f, 0.12f }, { 0.43f, 0.45f, 0.11f }, { 0.58f, 0.57f, 0.54f }, FAR_COLUMN },
    { "willow",        6.5f, 9.0f, 3.4f, 0.45f, { 0.23f, 0.37f, 0.12f }, { 0.31f, 0.44f, 0.15f }, { 0.20f, 0.15f, 0.10f }, FAR_ROUND },
    { "poplar",        12.f, 17.f, 1.5f, 0.32f, { 0.20f, 0.40f, 0.12f }, { 0.30f, 0.50f, 0.13f }, { 0.24f, 0.20f, 0.15f }, FAR_COLUMN },
    { "cypress",       8.0f, 13.f, 0.95f, 0.25f, { 0.07f, 0.22f, 0.11f }, { 0.11f, 0.29f, 0.14f }, { 0.18f, 0.12f, 0.08f }, FAR_COLUMN },
    { "cherry",        5.0f, 7.0f, 2.5f, 0.28f, { 0.60f, 0.24f, 0.36f }, { 0.68f, 0.35f, 0.45f }, { 0.20f, 0.11f, 0.10f }, FAR_ROUND },
    { "jacaranda",     7.0f, 10.f, 3.1f, 0.35f, { 0.31f, 0.18f, 0.52f }, { 0.42f, 0.26f, 0.60f }, { 0.20f, 0.15f, 0.13f }, FAR_FLAT },
    { "ginkgo",        8.0f, 11.f, 2.2f, 0.32f, { 0.54f, 0.35f, 0.05f }, { 0.61f, 0.43f, 0.08f }, { 0.25f, 0.19f, 0.13f }, FAR_CONE },
    { "fruit tree",    3.8f, 5.4f, 1.9f, 0.24f, { 0.14f, 0.36f, 0.10f }, { 0.22f, 0.45f, 0.12f }, { 0.22f, 0.15f, 0.10f }, FAR_ROUND },
    { "acacia",        5.8f, 8.5f, 3.9f, 0.32f, { 0.28f, 0.38f, 0.12f }, { 0.38f, 0.45f, 0.15f }, { 0.24f, 0.16f, 0.11f }, FAR_FLAT },
    { "stone pine",    10.f, 14.f, 3.0f, 0.38f, { 0.10f, 0.29f, 0.13f }, { 0.15f, 0.36f, 0.15f }, { 0.34f, 0.18f, 0.11f }, FAR_FLAT },
    { "eucalyptus",    13.f, 19.f, 2.8f, 0.42f, { 0.28f, 0.40f, 0.28f }, { 0.36f, 0.47f, 0.31f }, { 0.66f, 0.58f, 0.48f }, FAR_FLAT },
    { "spruce",        6.0f, 12.f, 2.4f, 0.38f, { 0.09f, 0.23f, 0.13f }, { 0.12f, 0.29f, 0.16f }, { 0.16f, 0.11f, 0.08f }, FAR_CONE },
    { "snowy spruce",  6.0f, 12.f, 2.4f, 0.38f, { 0.50f, 0.57f, 0.60f }, { 0.57f, 0.63f, 0.65f }, { 0.16f, 0.11f, 0.08f }, FAR_CONE },
    { "redwood",       21.f, 32.f, 3.4f, 0.95f, { 0.09f, 0.23f, 0.10f }, { 0.14f, 0.30f, 0.12f }, { 0.36f, 0.16f, 0.09f }, FAR_CONE },
    { "fan palm",      7.0f, 12.f, 3.6f, 0.32f, { 0.06f, 0.27f, 0.20f }, { 0.09f, 0.33f, 0.24f }, { 0.16f, 0.11f, 0.08f }, FAR_PALM },
    { "date palm",     4.5f, 7.0f, 3.5f, 0.45f, { 0.20f, 0.36f, 0.14f }, { 0.28f, 0.43f, 0.18f }, { 0.27f, 0.18f, 0.11f }, FAR_PALM },
    { "joshua tree",   4.0f, 6.5f, 2.1f, 0.30f, { 0.34f, 0.42f, 0.18f }, { 0.42f, 0.48f, 0.24f }, { 0.30f, 0.22f, 0.15f }, FAR_BARE },
    { "dead tree",     5.0f, 8.0f, 2.3f, 0.26f, { 0.30f, 0.26f, 0.22f }, { 0.38f, 0.34f, 0.30f }, { 0.30f, 0.26f, 0.22f }, FAR_BARE },
};
static Sprite makeSprite(int sp, float x, float y, float z, float sc, u32 q) {   // for palms h is where the fronds start
    const Species& k = SPECIES[sp]; C3 leaf = jitterC(mix(k.a, k.b, rnd01(q)), q, 0.14f); float h = lerpf(k.h0, k.h1, rnd01(q)) * sc;
    Sprite p = { x, y, z, h, k.w * sc, (u8)sp, leaf.r, leaf.g, leaf.b, (u8)(rnd01(q) * 255) }; return p;
}
// its size, color and shape come from where it stands, so the near and far versions always agree
static void plant(MB& mb, int sp, float x, float y, float z, float sc, std::vector<Circ>* cc) {
    u32 q = hash2((int)(x * 16), (int)(z * 16), g_seed + 655) | 1; const Species& k = SPECIES[sp]; Sprite p = makeSprite(sp, x, y, z, sc, q);
    if (cc) { Circ c = { x, z, k.trunk * sc }; cc->push_back(c); }
    if (t_spr) { t_spr->push_back(p); return; }
    C3 leaf = { p.r, p.g, p.b }, bark = colv(k.bark); float h = p.h, w = p.w;
    if (k.solid == FAR_ROUND) { float ry = tmin(w * 1.05f, h * 0.42f); mb.blob(V(x, y + h - ry * 0.9f, z), w * 0.95f, ry, w * 0.95f, leaf, 15, q); }
    else if (k.solid == FAR_CONE) mb.prism(V(x, y + (sp == SP_REDWOOD ? h * 0.22f : 0), z), h * (sp == SP_REDWOOD ? 0.78f : 1), w, 0, 4, leaf, 15, false, rnd01(q));
    else if (k.solid == FAR_COLUMN) mb.blob(V(x, y + h * 0.52f, z), w, h * 0.48f, w, leaf, 15, q);
    else if (k.solid == FAR_FLAT) { float ry = sp == SP_EUCALYPTUS ? h * 0.24f : w * 0.4f; mb.prism(V(x, y - 0.3f, z), h - ry, w * 0.09f, w * 0.06f, 3, bark, 16, false); mb.blob(V(x, y + h - ry, z), w * 0.95f, ry, w * 0.95f, leaf, 15, q); }
    else if (k.solid == FAR_BARE) mb.prism(V(x, y - 0.3f, z), h, w * 0.12f, 0.03f, 3, sp == SP_JOSHUA ? leaf : bark, 16, false);
    else { mb.prism(V(x, y - 0.3f, z), h + 0.3f, w * 0.08f, w * 0.06f, 3, bark, 16, false); vec3 top = V(x, y + h, z);
        for (int i = 0; i < 5; i++) { float a = i * 2 * PI / 5 + rnd01(q) * 0.4f; vec3 d = V(cosf(a), 0, sinf(a)), sv = V(-d.z, 0, d.x) * (w * 0.16f), M = top + d * (w * 0.5f) + V(0, w * 0.1f, 0), T = top + d * w - V(0, w * 0.3f, 0);
            vec3 n = norm(cross(M - sv - top, T - top)); if (n.y < 0) n = -n; mb.tri(top, M - sv, T, n, leaf, 15); mb.tri(top, T, M + sv, n, leaf, 15); } }
}

// ------------------------------------------------------------------ what grows where
enum { GROW_STREET, GROW_GARDEN, GROW_PARK, GROW_WILD };
// trees keep company: each patch of ground (55 m across in town, 130 m outside, with wandering edges) has a favorite kind
// that most of its trees are, and the rest are a mixture. A street gets the same kind all the way along: pass its own hash as
// the roll. What the climate won't have is swapped for something that likes it there,
// though in town people plant palms and jacarandas wherever they please, short of the desert
static int pickTree(int where, const Bio& b, double wx, double wz, float y, u32 roll) {
    static const u8 STREET[] = { SP_OAK, SP_MAPLE, SP_CHERRY, SP_GINKGO, SP_JACARANDA, SP_PALM, SP_BIRCH, SP_POPLAR, SP_DATE, SP_OAK, SP_CYPRESS, SP_PALM };
    static const u8 GARDEN[] = { SP_FRUIT, SP_FRUIT, SP_CHERRY, SP_MAPLE, SP_OAK, SP_OAK, SP_BIRCH, SP_PALM, SP_SPRUCE, SP_CYPRESS, SP_JACARANDA, SP_DATE, SP_GINKGO, SP_WILLOW };
    static const u8 PARK[] = { SP_OAK, SP_MAPLE, SP_BIRCH, SP_WILLOW, SP_CHERRY, SP_GINKGO, SP_JACARANDA, SP_STONEPINE, SP_SPRUCE, SP_PALM, SP_EUCALYPTUS, SP_POPLAR, SP_OAK };
    static const u8 FOREST[] = { SP_OAK, SP_BIRCH, SP_SPRUCE, SP_REDWOOD, SP_MAPLE, SP_OAK, SP_SPRUCE, SP_BIRCH, SP_STONEPINE, SP_REDWOOD, SP_GINKGO, SP_DEAD };
    static const u8 MOUNTAIN[] = { SP_SPRUCE, SP_SPRUCE, SP_STONEPINE, SP_REDWOOD, SP_SPRUCE, SP_BIRCH, SP_SPRUCE, SP_DEAD };
    static const u8 FARM[] = { SP_OAK, SP_FRUIT, SP_POPLAR, SP_FRUIT, SP_WILLOW, SP_OAK, SP_BIRCH, SP_CHERRY };
    static const u8 DRY[] = { SP_ACACIA, SP_EUCALYPTUS, SP_STONEPINE, SP_CYPRESS, SP_OAK, SP_ACACIA, SP_EUCALYPTUS, SP_DEAD };
    static const u8 MILD[] = { SP_OAK, SP_MAPLE, SP_BIRCH, SP_POPLAR, SP_WILLOW, SP_OAK, SP_EUCALYPTUS, SP_CHERRY };
    static const u8 COAST[] = { SP_PALM, SP_DATE, SP_PALM, SP_STONEPINE };
    static const u8 DESERT[] = { SP_JOSHUA, SP_JOSHUA, SP_DEAD, SP_ACACIA, SP_JOSHUA, SP_DATE };
    const u8* L = MILD; int n = sizeof MILD;
#define TREES(a) (L = a, n = (int)sizeof a)
    if (where == GROW_STREET) TREES(STREET); else if (where == GROW_GARDEN) TREES(GARDEN); else if (where == GROW_PARK) TREES(PARK);
    else if (b.desert > 0.5f) TREES(DESERT); else if (b.mount > 0.3f) TREES(MOUNTAIN); else if (y < 4 && b.temp > 0.45f) TREES(COAST); else if (b.farm > 0.4f) TREES(FARM); else if (b.forest > 0.35f) TREES(FOREST); else if (b.temp > 0.5f) TREES(DRY);
#undef TREES
    u32 q = hash2((int)roll, 77, g_seed + 656) | 1; int t = L[rnd32(q) % n];
    if (where == GROW_PARK || where == GROW_WILD) { double size = where == GROW_PARK ? 55 : 130; u32 f = hash2((int)floor((wx + (vnoise(wx / 40, wz / 40, g_seed + 657) - 0.5) * size) / size), (int)floor((wz + (vnoise(wx / 40, wz / 40, g_seed + 658) - 0.5) * size) / size), g_seed + 659) | 1; int fav = L[rnd32(f) % n]; if (rnd01(q) < 0.6f && fav != SP_DEAD) t = fav; }
    if (where == GROW_WILD && b.temp < 0.42f) switch (t) { case SP_PALM: t = SP_SPRUCE; break; case SP_DATE: t = SP_BIRCH; break; case SP_JACARANDA: t = SP_CHERRY; break; case SP_EUCALYPTUS: t = SP_POPLAR; break; case SP_ACACIA: t = SP_OAK; break; case SP_CYPRESS: t = SP_SPRUCE; break; }
    if (where != GROW_WILD && b.desert > 0.5f) switch (t) { case SP_OAK: t = SP_DATE; break; case SP_MAPLE: t = SP_ACACIA; break; case SP_BIRCH: t = SP_JOSHUA; break; case SP_WILLOW: t = SP_PALM; break; case SP_SPRUCE: t = SP_STONEPINE; break; case SP_CHERRY: t = SP_JACARANDA; break; case SP_GINKGO: t = SP_ACACIA; break; }
    return t;
}
