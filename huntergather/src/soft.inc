// soft.inc - included inside struct Game: plants that bend, get squashed and swing back when somebody walks through them, and the twinkles. Only for the eye, nothing here changes the game.
enum Soft { SOFT_NONE, SOFT_LOW, SOFT_BUSH, SOFT_TREE, SOFT_SEA, SOFT_LILY, SOFT_FOUNTAIN };      // the numbers xform.glsl knows
struct Spring { float x, z, sq, vx, vz, vsq; }; std::vector<Spring> springs; std::vector<u8> softOf; std::vector<float> softH; struct Step { float x, z, age, k; } trail[12] = {}; int trailAt = 0; vec3 trailP = { 1e9f, 0, 0 };
void softInit() {
    springs.assign(P->nInst, Spring{}); softOf.assign(P->nInst, SOFT_NONE); softH.assign(P->nInst, 1); static const struct { const char* n; int k; } T[] = { { "tuft", SOFT_LOW }, { "flower", SOFT_LOW }, { "reeds", SOFT_LOW }, { "fern", SOFT_LOW }, { "broad", SOFT_LOW }, { "bigbloom", SOFT_BUSH }, { "bush", SOFT_BUSH }, { "tumble", SOFT_BUSH }, { "tree", SOFT_TREE }, { "jtree", SOFT_TREE }, { "swtree", SOFT_TREE }, { "pine", SOFT_TREE }, { "palm", SOFT_TREE }, { "kelp", SOFT_SEA }, { "anemone", SOFT_SEA }, { "coralfan", SOFT_SEA }, { "lily", SOFT_LILY }, { "fountain", SOFT_FOUNTAIN } };
    for (u32 i = 0; i < P->nInst; i++) { const InstDef& q = P->inst[i]; if (indoors(q.x, q.z)) continue; const Model& m = P->models[q.model]; for (auto& t : T) if (!strncmp(m.name, t.n, strlen(t.n))) { softOf[i] = (u8)t.k; softH[i] = tmax(0.15f, m.hi[1] * q.s); break; } }
}
void updateSoft(float dt) {
    dt = tmin(dt, 1 / 30.0f); for (auto& s : trail) s.age += dt; if (inside) { trailP = V(1e9f, 0, 0); return; }
    if (hypotf(pos.x - trailP.x, pos.z - trailP.z) > 0.33f) { if (trailP.x < 1e8f && hypotf(pos.x - trailP.x, pos.z - trailP.z) < 3) { trail[trailAt] = { trailP.x, trailP.z, 0, 1 }; trailAt = (trailAt + 1) % 12; } trailP = pos; }
    const int pl = isIsle(pos); vec3 who[8]; int n = 0; who[n++] = pos; if (pl <= P_ISLE) for (auto& f : folk) if (n < 8) who[n++] = f.p;
    for (int i = P->instOf[pl][0]; i < P->instOf[pl][1]; i++) {
        const int k = softOf[i]; if (!k || k >= SOFT_LILY) continue; const InstDef& q = P->inst[i]; Spring& s = springs[i]; const float H = softH[i]; float bx = 0, bz = 0, sq = 0; bool touched = false;
        const float reach = k == SOFT_LOW ? 0.55f + 0.18f * tmin(H, 1.2f) : k == SOFT_BUSH ? q.rad + 0.80f : k == SOFT_SEA ? q.rad + 0.75f : q.rad + 0.60f;
        for (int w = 0; w < n; w++) { float dx = q.x - who[w].x, dz = q.z - who[w].z; if (fabsf(dx) > reach || fabsf(dz) > reach || fabsf(who[w].y - q.y) > 1.5f) continue; const float d = hypotf(dx, dz); if (d > reach) continue; if (d < 0.04f) { dx = sinf(yaw) * 0.04f; dz = cosf(yaw) * 0.04f; } const float c = 1 - d / reach, l = tmax(d, 0.04f); static const float B[5] = { 0, 1.25f, 0.42f, 0.035f, 0.9f }, S[5] = { 0, 0.62f, 0.50f, 0.02f, 0.25f }; bx += dx / l * c * B[k]; bz += dz / l * c * B[k]; sq += c * S[k]; touched = true; }
        if (treeOf[i] >= 0 && trees[treeOf[i]].shake > 0) { const float h = trees[treeOf[i]].shake; sq += 0.11f * h * sinf(time * 21); const vec3 a = norm(V(q.x - pos.x, 0, q.z - pos.z)); bx += a.x * 0.07f * h * sinf(time * 21 + 1.2f); bz += a.z * 0.07f * h * sinf(time * 21 + 1.2f); touched = true; }
        if (!touched && fabsf(s.x) + fabsf(s.z) + fabsf(s.sq) + (fabsf(s.vx) + fabsf(s.vz) + fabsf(s.vsq)) * 0.1f < 0.002f) { s = Spring{}; continue; }
        const float w0 = 2 * PI * (k == SOFT_LOW ? 2.1f : k == SOFT_BUSH ? 2.3f : k == SOFT_SEA ? 0.8f : 2.4f), z = k == SOFT_SEA ? 0.30f : k == SOFT_LOW ? 0.15f : 0.13f; auto pull = [&](float& p, float& v, float to) { v += ((to - p) * w0 * w0 - 2 * z * w0 * v) * dt; p += v * dt; }; pull(s.x, s.vx, bx); pull(s.z, s.vz, bz); pull(s.sq, s.vsq, tmin(sq, 0.55f)); s.sq = clampf(s.sq, -0.45f, 0.62f);
    }
}
void soften(DrawCmd& c, int i) const { const int k = softOf[i]; if (!k) return; const Spring& s = springs[i]; c.soft = (float)k; c.bend[0] = s.x; c.bend[1] = s.z; c.bend[2] = s.sq; c.bend[3] = softH[i]; }
// the same sums as softly() in shaders\xform.glsl for a tree, so its fruit stays on the twig
vec3 onTree(int i, vec3 p) const {
    if (softOf[i] != SOFT_TREE) return p; const InstDef& q = P->inst[i]; const Spring& s = springs[i]; vec3 d = p - V(q.x, q.y, q.z); const float H = softH[i], t = time, ph = q.x * 0.9f + q.z * 0.7f, y = clampf(d.y / H, 0, 1.2f), w = 0.25f + tmin(wind, 1.5f), fy = 1 - s.sq, wide = lerpf(1, 1 / sqrtf(tmax(fy, 0.3f)), smooth(0.15f, 0.5f, y)); d.y *= fy; d.x *= wide; d.z *= wide;
    const float k = smooth(0.1f, 1.0f, y) * y, gust = 0.55f + 0.45f * sinf(q.x * 0.42f + q.z * 0.25f - t * (1.2f + wind)), bx = s.x + (0.86f * gust + sinf(t * 1.9f + ph) * 0.55f) * 0.016f * w, bz = s.z + (0.5f * gust + cosf(t * 1.6f + ph * 1.3f) * 0.55f) * 0.016f * w; d.x += bx * H * k; d.z += bz * H * k; d.y -= 0.42f * tmin(bx * bx + bz * bz, 1.2f) * H * k * y; return V(q.x, q.y, q.z) + d;
}
// a short twinkle now and then, at a different time for everything. every: seconds between two of them
void twinkle(FrameDesc& f, vec3 p, float size, float every, float seed_, u32 color, float strength = 1) const {
    if (f.glints.size() >= 160) return; const vec3 d = p - camP; const float z = dot(d, ff); if (z < 0.5f || z > 26) return; const float t = time / every + seed_ * 7.13f, n = floorf(t), a = (t - n) * every / 0.62f; if (a >= 1) return; const float r1 = fmodf(fabsf(sinf(n * 12.9898f + seed_ * 78.233f)) * 437.585f, 1.0f), r2 = fmodf(r1 * 57.31f, 1.0f); Glint g; g.p = p + fr * ((r1 - 0.5f) * size) + fu * ((r2 - 0.3f) * size); g.size = (0.10f + 0.10f * size) * sinf(a * PI) * smooth(26, 16, z); g.turn = a * 0.9f + r1; g.r = (color >> 16 & 255) / 255.0f; g.g = (color >> 8 & 255) / 255.0f; g.b = (color & 255) / 255.0f; g.frame = tmin(3, (int)(a * 4)); g.k = strength; f.glints.push_back(g);
}
// things that pop out of the ground or fall from a tree stretch on the way and land flat
static Mat bounce(const Pickup& q) { float sq = 0; if (q.vy != 0) sq = -clampf(fabsf(q.vy) * 0.07f, 0, 0.28f); else if (!q.wild && q.landed > 0) sq = 0.30f * expf(-q.landed * 7) * cosf(q.landed * 24); const float y = 1 - sq, w = 1 / sqrtf(y); Mat m = mI(); m.x.x = w; m.y.y = y; m.z.z = w; return m; }
