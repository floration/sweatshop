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
