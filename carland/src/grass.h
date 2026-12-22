// grass.h - the grass underfoot. Chunks near the player know where it grows, to the metre (sowGrass in world.h fills
// ChunkData::grass); the blades round the camera are made fresh every frame, so they can bend with the wind and lie down
// under the car. Included by sandbox.h.
#pragma once

struct Blade { float x, z, c, s, h, lx, lz, k; };   // offset, which way it faces, height, lean, shade
static bool g_noGrass; static int g_grassN; static double g_grassMs;   // for the self-test
static const float GRASS_R = 70;   // it has thinned out and sunk away by here
static void drawGrass() {
    static Blade T[256]; static bool made; if (!made) { made = true; u32 s = 99; for (Blade& b : T) { float a = rnd01(s) * PI; b.c = cosf(a); b.s = sinf(a); b.x = (rnd01(s) - 0.5f) * 1.25f; b.z = (rnd01(s) - 0.5f) * 1.25f; b.h = 0.6f + 0.6f * rnd01(s); b.lx = (rnd01(s) - 0.5f) * 0.8f; b.lz = (rnd01(s) - 0.5f) * 0.8f; b.k = 0.85f + 0.3f * rnd01(s); } }
    g_grassN = 0; if (g_noGrass) return; LARGE_INTEGER q0, q1, fq; QueryPerformanceCounter(&q0);
    double cwx = g_ox + g_camL.x, cwz = g_oz + g_camL.z; vec3 fh = V(F.f.x, 0, F.f.z); float fl = len(fh); if (fl > 0.05f) fh = fh * (1 / fl);
    vec3 car = g_pc.p - g_camL; bool press = !g_hideCarGrass;
    for (auto& kv : WLD.chunks) {
        const Chunk& ch = kv.second; if (ch.lod != 0 || !ch.data || ch.data->grass.empty()) continue; const ChunkData& cd = *ch.data;
        double ox = ch.cx * (double)CHUNK, oz = ch.cz * (double)CHUNK; float ex = (float)(cwx - ox), ez = (float)(cwz - oz); if (ex < -GRASS_R || ez < -GRASS_R || ex > CHUNK + GRASS_R || ez > CHUNK + GRASS_R) continue;
        float lx = (float)(ox - g_ox) - g_camL.x, lz = (float)(oz - g_oz) - g_camL.z; float wx0 = (float)fmod(ox, 6400.0), wz0 = (float)fmod(oz, 6400.0);
        int c0 = tmax(0, (int)((ex - GRASS_R) / 8)), c1 = tmin(19, (int)((ex + GRASS_R) / 8)), r0 = tmax(0, (int)((ez - GRASS_R) / 8)), r1 = tmin(19, (int)((ez + GRASS_R) / 8));
        for (int j = r0; j <= r1; j++) for (int i = c0; i <= c1; i++) {
            u32 a = cd.grassAt[j * 20 + i], e = cd.grassAt[j * 20 + i + 1]; if (a == e) continue;
            float mx = lx + i * 8 + 4, mz = lz + j * 8 + 4, md = len2d(mx, mz); if (md > GRASS_R + 6) continue; float al = mx * fh.x + mz * fh.z, lat = fabsf(mx * fh.z - mz * fh.x); if (al < -7 || (al > 0 && lat > al * F.tx * 1.2f + 8)) continue;
            for (u32 q = a; q < e; q++) {
                const GrassP& g = cd.grass[q]; float rx = lx + g.x, rz = lz + g.z, ry = g.y - g_camL.y, d = sqrtf(rx * rx + rz * rz + ry * ry); if (d > GRASS_R) continue;
                if (F.dyn.size() > 300000) goto full;
                float fade = 1 - smooth(GRASS_R * 0.6f, GRASS_R, d), nf = tmax(4.0f, (g.h < 30 ? 52.0f : 32.0f) * tmin(1.0f, 8.0f / tmax(d, 1.0f))), h = g.h * 0.01f * fade, w = (0.022f + 0.018f * tmin(1.0f, g.h * 0.02f)) * (1 + d * 0.09f);
                float X = wx0 + g.x, Z = wz0 + g.z, gust = 0.35f + 0.5f * sinf(g_t * 1.5f - X * 0.21f - Z * 0.13f) + 0.2f * sinf(g_t * 3.3f + X * 0.7f - Z * 0.5f), wu = gust * 0.38f, wv = gust * 0.2f, down = 1;
                if (press) { float dx = rx - car.x, dz = rz - car.z, dd = sqrtf(dx * dx + dz * dz); if (dd < 2.6f && fabsf(ry - car.y) < 1.8f) { float k = 1 - dd / 2.6f; down = 1 - 0.85f * tmin(1.0f, k * 1.6f); wu += dx / (dd + 0.1f) * k * 1.6f; wv += dz / (dd + 0.1f) * k * 1.6f; } }
                float gx = g.gx * (1 / 64.0f), gz = g.gz * (1 / 64.0f); int n = (int)ceilf(nf);
                for (int k = 0; k < n; k++) {
                    const Blade& b = T[(g.seed + k * 37) & 255]; float grow = tmin(1.0f, nf - k), bh = h * b.h * grow * down, bw = w * grow;   // the last one shrinks away rather than popping
                    float x = rx + b.x, z = rz + b.z, y = ry + b.x * gx + b.z * gz - 0.03f, tx = x + (b.lx + wu) * h * b.h * grow, tz = z + (b.lz + wv) * h * b.h * grow;
                    float lo = b.k * 0.86f, hi = b.k * 1.22f; C3 cl = { (u8)tmin(255.0f, g.r * lo), (u8)tmin(255.0f, g.g * lo), (u8)tmin(255.0f, g.b * lo) }, ct = { (u8)tmin(255.0f, g.r * hi), (u8)tmin(255.0f, g.g * hi), (u8)tmin(255.0f, g.b * hi) }; const vec3 up = V(0, 1, 0);
                    sprV(V(x - b.c * bw, y, z - b.s * bw), up, cl, 26); sprV(V(x + b.c * bw, y, z + b.s * bw), up, cl, 26); sprV(V(tx, y + bh, tz), up, ct, 26); }
                g_grassN += n;
            } }
    }
full:
    QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&fq); g_grassMs = (q1.QuadPart - q0.QuadPart) * 1000.0 / fq.QuadPart;
}

// ---- the flowers in it: sixteen kinds (flowers.h), petal by petal close by, a dab of color further off
static int g_flowerN; static bool g_flowerRow; static vec3 g_flowerAt[FL_COUNT];   // for the self-test: how many, and one clump of each kind
static inline void petal(const vec3& a, const vec3& b, const vec3& c, C3 ca, C3 cb, C3 cc) { const vec3 up = V(0, 1, 0); sprV(a, up, ca, 26); sprV(b, up, cb, 26); sprV(c, up, cc, 26); }
// one flower: g is where it stands, H the top of its stem, d how far off, t its own random numbers
static void drawFlower(const Bloom& B, int kind, vec3 g, vec3 H, float d, const Blade& t, vec3 color, float size) {
    float r = B.r * size * (0.85f + 0.3f * t.h) * (1 + d * 0.012f); vec3 cc = color * t.k; C3 c = colv(cc), dark = colv(cc * 0.62f), lite = colv(cc * 1.12f), mid = colv(B.mid), green = colv(V(0.17f, 0.36f, 0.11f) * t.k), gdark = colv(V(0.10f, 0.24f, 0.08f) * t.k);
    float dl = len2d(H.x, H.z) + 0.01f; vec3 side = V(-H.z / dl, 0, H.x / dl); float sw = (kind == FL_SUNFLOWER ? 0.02f : 0.007f) * (1 + d * 0.09f);
    if (d < 48) petal(g - side * sw, g + side * sw, H, gdark, gdark, green);
    if (d < 26) { int n = kind == FL_SUNFLOWER ? 5 : kind == FL_TULIP || kind == FL_IRIS || kind == FL_DAFFODIL || kind == FL_LILY ? 3 : 2; vec3 st = H - g;   /* leaves: blades from the ground, or broad ones up the stem */
        for (int k = 0; k < n; k++) { float a = t.x * 5 + k * 2.4f; vec3 o = V(cosf(a), 0, sinf(a)), w = V(-o.z, 0, o.x); if (n == 3) petal(g - w * 0.022f, g + w * 0.022f, g + st * 0.7f + o * (st.y * 0.22f), gdark, gdark, green);
            else { float L = kind == FL_SUNFLOWER ? 0.3f : 0.07f + st.y * 0.1f; vec3 q = g + st * (0.2f + 0.55f * k / n), m = q + o * (L * 0.5f) + V(0, L * 0.2f, 0), e = q + o * L - V(0, L * 0.1f, 0); w = w * (L * 0.32f); petal(q, m - w, m + w, gdark, green, green); petal(m - w, e, m + w, green, gdark, green); } } }
    if (d > 24) {   /* a dab facing the camera */
        if (B.shape == FS_SPIKE || B.shape == FS_BELLS) { vec3 lo = g + (H - g) * 0.5f; petal(lo - side * (r * 0.6f), lo + side * (r * 0.6f), H + V(0, r * 0.5f, 0), dark, c, lite); }
        else if (kind == FL_SUNFLOWER) { vec3 u = V(0, r * 0.95f, 0), w = side * (r * 0.95f), z = norm(H) * -0.03f; petal(H - w, H + w, H + u, c, c, lite); petal(H - w, H + w, H - u, c, c, c); petal(H - w * 0.7f + u * 0.7f, H + w * 0.7f + u * 0.7f, H - u * 0.7f, c, c, c); petal(H + z - w * 0.5f, H + z + w * 0.5f, H + z + u * 0.5f, mid, mid, mid); petal(H + z - w * 0.5f, H + z + w * 0.5f, H + z - u * 0.5f, mid, mid, mid); }
        else { float up = r * (B.cup > 1 ? 1.1f : 0.6f); vec3 m = H + V(0, up * 0.5f, 0); petal(m - side * r, m + side * r, m + V(0, up, 0), c, c, lite); petal(m - side * r, m + side * r, m - V(0, up, 0), c, c, dark); }
        return; }
    if (B.shape == FS_SPIKE) { int n = B.petals * (d < 12 ? 2 : 1); for (int k = 0; k < n; k++) { float f = (k + 0.5f) / n, a = k * 2.4f + t.x * 9, q = r * (1.1f - 0.75f * f); vec3 o = V(cosf(a), 0, sinf(a)), w = V(-o.z, 0, o.x), p = g + (H - g) * (0.45f + 0.57f * f), e = p + o * q - V(0, q * 0.45f, 0); petal(p + V(0, q * 0.35f, 0), e - w * (q * 0.5f), e + w * (q * 0.5f), dark, k & 1 ? c : lite, c); } return; }
    if (B.shape == FS_BELLS) { float a = t.x * 9; vec3 o = V(cosf(a), 0, sinf(a)); for (int k = 0; k < B.petals; k++) { float f = (float)k / B.petals; vec3 p = g + (H - g) * (0.55f + 0.45f * f) + o * (0.02f + 0.05f * f); p.y -= 0.02f * f; float R0 = r * 0.42f, L = r * 0.95f; for (int q = 0; q < 3; q++) { float b0 = q * 2.094f + k, b1 = b0 + 2.094f; petal(p, p + V(cosf(b0) * R0, -L, sinf(b0) * R0), p + V(cosf(b1) * R0, -L, sinf(b1) * R0), dark, c, lite); } } return; }
    // the way it looks: mostly up, but sunflowers all look the same way and daffodils and lilies nod
    vec3 U = kind == FL_SUNFLOWER ? norm(V(0.62f + t.lx * 0.3f, 0.5f, 0.45f + t.lz * 0.3f)) : kind == FL_DAFFODIL || kind == FL_LILY ? norm(V(t.c, 0.55f, t.x > 0 ? t.s : -t.s)) : norm(V(t.lx * 0.9f, 1, t.lz * 0.9f)); vec3 A = norm(cross(U, fabsf(U.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0))), E = cross(U, A);
    int n = B.petals; float da = 2 * PI / n, a0 = t.x * 7;
    if (B.shape == FS_CUP) { bool deep = B.cup > 1; for (int k = 0; k < n; k++) { float a = a0 + k * da; bool fall = kind == FL_IRIS && (k & 1); vec3 o = A * cosf(a) + E * sinf(a), w = (E * cosf(a) - A * sinf(a)) * (r * sinf(da * 0.5f) * 1.25f); vec3 m = H + o * (r * 0.8f) + U * (r * B.cup * (fall ? 0.1f : 0.5f)), e = H + o * (r * (deep ? 0.62f : fall ? 1.25f : 1.0f)) + U * (r * B.cup * (fall ? -1.6f : kind == FL_IRIS ? 2.6f : 1.0f)); petal(H, m - w, m + w, dark, c, c); petal(m - w, e, m + w, c, k & 1 ? lite : c, c); }
        float q = r * 0.24f; vec3 m = H + U * (r * 0.3f); petal(m + A * q, m + E * q, m - A * q, mid, mid, mid); petal(m - A * q, m - E * q, m + A * q, mid, mid, mid); return; }
    int rings = B.shape == FS_POM ? 2 : 1; for (int j = 0; j < rings; j++) { float R1 = r * (j ? 0.62f : 1.0f), cu = B.cup * (j ? 2.2f : 1.0f), wd = R1 * sinf(da * 0.5f) * (rings > 1 ? 1.1f : 0.92f); for (int k = 0; k < n; k++) { float a = a0 + (k + j * 0.5f) * da; vec3 o = A * cosf(a) + E * sinf(a), w = (E * cosf(a) - A * sinf(a)) * wd, m = H + o * (R1 * 0.62f) + U * (R1 * cu * 0.45f), e = H + o * R1 + U * (R1 * cu * (kind == FL_LILY ? 0.3f : 1.0f)); petal(H, m - w, m + w, dark, c, c); petal(m - w, e, m + w, c, k & 1 ? lite : c, c); } }
    float q = r * (kind == FL_SUNFLOWER ? 0.5f : kind == FL_DAFFODIL ? 0.34f : 0.27f), up = kind == FL_DAFFODIL ? r * 0.65f : r * (0.1f + B.cup * 0.5f); vec3 m = H + U * up; C3 md = colv(B.mid * 0.7f); for (int k = 0; k < 6; k++) { float b0 = k * PI / 3, b1 = b0 + PI / 3; vec3 p0 = m + A * (cosf(b0) * q) + E * (sinf(b0) * q), p1 = m + A * (cosf(b1) * q) + E * (sinf(b1) * q); petal(kind == FL_DAFFODIL ? H : m + U * (q * 0.3f), p0, p1, md, mid, mid); }
}
static void drawFlowers() {
    static Blade T[256]; static bool made; if (!made) { made = true; u32 s = 1717; for (Blade& b : T) { float a = rnd01(s) * PI, e = rnd01(s) * 2 * PI, q = sqrtf(rnd01(s)); b.c = cosf(a); b.s = sinf(a); b.x = cosf(e) * q; b.z = sinf(e) * q; b.h = rnd01(s); b.lx = (rnd01(s) - 0.5f) * 0.8f; b.lz = (rnd01(s) - 0.5f) * 0.8f; b.k = 0.88f + 0.2f * rnd01(s); } }
    g_flowerN = 0; if (g_noGrass) return; LARGE_INTEGER q0, q1, fq; QueryPerformanceCounter(&q0); vec3 fh = V(F.f.x, 0, F.f.z); float fl = len(fh); if (fl > 0.05f) fh = fh * (1 / fl); vec3 car = g_pc.p - g_camL; bool press = !g_hideCarGrass;
    auto clump = [&](const ChunkData::FlowerPt& f, vec3 p, float X, float Z) {
        float d = len(p); if (d > GRASS_R) return; float al = p.x * fh.x + p.z * fh.z, lat = fabsf(p.x * fh.z - p.z * fh.x); if (al < -2 || (al > 0 && lat > al * F.tx * 1.2f + 3)) return;
        const Bloom& B = BLOOMS[f.kind]; float fade = 1 - smooth(GRASS_R * 0.7f, GRASS_R, d), spread = f.kind == FL_SUNFLOWER ? 0.8f : f.kind == FL_FOXGLOVE || f.kind == FL_LUPIN ? 0.65f : 0.5f, gust = 0.35f + 0.5f * sinf(g_t * 1.5f - X * 0.21f - Z * 0.13f) + 0.2f * sinf(g_t * 3.3f + X * 0.7f - Z * 0.5f), wu = gust * 0.2f, wv = gust * 0.1f, down = 1;
        if (press) { float dx = p.x - car.x, dz = p.z - car.z, dd = sqrtf(dx * dx + dz * dz); if (dd < 2.6f && fabsf(p.y - car.y) < 1.8f) { float k = 1 - dd / 2.6f; down = 1 - 0.85f * tmin(1.0f, k * 1.6f); wu += dx / (dd + 0.1f) * k * 1.4f; wv += dz / (dd + 0.1f) * k * 1.4f; } }
        for (int k = 0; k < f.n; k++) { const Blade& t = T[(f.seed + k * 53) & 255]; vec3 g = p + V(t.x * spread, (t.x * f.gx + t.z * f.gz) * spread / 64.0f - 0.03f, t.z * spread); float h = tmax(B.h0 + (B.h1 - B.h0) * t.h, f.grass * 0.0125f + 0.05f) * fade; vec3 H = g + V((t.lx * 0.3f + wu) * h, h * down, (t.lz * 0.3f + wv) * h); u32 c = f.color; if ((f.seed + k * 7) % 9 == 0) c += 1; drawFlower(B, f.kind, g, H, d, t, B.col[c % B.ncol], fade); }
        g_flowerN += f.n; };
    if (g_flowerRow) { for (int k = 0; k < FL_COUNT; k++) { ChunkData::FlowerPt f = { 0, 0, 0, 0, 0, (u8)k, 0, (u8)(k == FL_SUNFLOWER ? 3 : 7), 5, (u8)(k * 31) }; clump(f, g_flowerAt[k] - g_camL, 0, 0); } }
    else for (auto& kv : WLD.chunks) { const Chunk& ch = kv.second; if (ch.lod != 0 || !ch.data || ch.data->flowers.empty()) continue; double ox = ch.cx * (double)CHUNK, oz = ch.cz * (double)CHUNK; vec3 o = V((float)(ox - g_ox) - g_camL.x, -g_camL.y, (float)(oz - g_oz) - g_camL.z); if (o.x > GRASS_R || o.z > GRASS_R || o.x < -CHUNK - GRASS_R || o.z < -CHUNK - GRASS_R) continue;
        float wx0 = (float)fmod(ox, 6400.0), wz0 = (float)fmod(oz, 6400.0); for (const auto& f : ch.data->flowers) { if (F.dyn.size() > 520000) break; clump(f, o + V(f.x, f.y, f.z), wx0 + f.x, wz0 + f.z); } }
    QueryPerformanceCounter(&q1); QueryPerformanceFrequency(&fq); g_grassMs += (q1.QuadPart - q0.QuadPart) * 1000.0 / fq.QuadPart;
}
