// world.h - the room geometry as real-time PS1 polygons: faces cut into <=0.5m cells (as games subdivided to hide
// affine warping and near-plane holes), 32x32 4-bit textures made from the same materials the baker uses and tiled
// with texture windows, and per-vertex colours baked from the scene lights (shadows + AO) - "baked lighting".
#pragma once
#include "bake.h"
#include <array>
#include <map>

// quads in PS1 Z order (0 1 / 2 3). col: baked light per vertex; pc: vertex paint per vertex (128 = 1.0)
struct RPoly { int n = 4, kind = K_WALL, tex = 0, room = -1, floor = 0; vec3 p[4]; vec3 nrm; u8 col[4][3]; u8 pc[4][3]; u8 u[4], v[4]; };

struct WorldMesh {
    std::vector<RPoly> polys; std::vector<psx::Tex> tex; std::vector<int> texKey; bool showPaint = false;   // showPaint: unlit, paint only (the editor's paint view)
    static float period(int mat) { switch (mat) { case M_TILE: case M_CEIL: return .6f; case M_CHECKER: return .8f; case M_WOOD: return .84f; case M_BRICK: return .44f; case M_MUD: return 2.0f; case M_SLAB: return 2.5f; default: return 1.0f; } }
    static bool stretch(int mat) { return mat == M_CRATE || mat == M_METAL || mat == M_DOOR || mat == M_CLOCK; }

    // 32x32 texture for (material, colour, variant): sampled from albedo(), reduced to a 16-colour CLUT by luminance buckets
    int texFor(psx::TexMgr& tm, const Face& f, int variant) {
        int key = (int)(fnv(&f.col, sizeof f.col, f.mat * 7 + variant) & 0x7fffffff);
        for (size_t i = 0; i < texKey.size(); i++) if (texKey[i] == key) return (int)i;
        int slot = roomSlots; if (slot >= 64) return 0; roomSlots++;
        Face q = f; q.o = V(0, 0, 0); q.tu = V(1, 0, 0); q.tv = V(0, 1, 0); q.su = q.sv = 1.0f; if (variant == 1) q.mat = M_PLASTER;
        float P = stretch(f.mat) ? 1.0f : period(q.mat); std::vector<vec3> c(1024);
        if (f.mat == M_DOOR) { q.su = 1.0f; q.sv = 2.1f; }
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) { float s = (x + .5f) / 32 * P, t = (31.5f - y) / 32 * P; if (f.mat == M_DOOR) { s = (x + .5f) / 32; t = (31.5f - y) / 32 * 2.1f; } vec3 p = V(s, t, 0); c[y * 32 + x] = albedo(q, p); }
        std::vector<int> ord(1024); for (int i = 0; i < 1024; i++) ord[i] = i; auto lum = [&](int i) { return c[i].x * .3f + c[i].y * .59f + c[i].z * .11f; };
        std::sort(ord.begin(), ord.end(), [&](int a, int b) { return lum(a) < lum(b); });
        vec3 pal[16]; u16 pal16[16]; for (int k = 0; k < 16; k++) { vec3 s = V(0, 0, 0); for (int i = k * 64; i < (k + 1) * 64; i++) s += c[ord[i]]; pal[k] = s * (1.0f / 64); pal16[k] = psx::rgb555((int)(pal[k].x * 255), (int)(pal[k].y * 255), (int)(pal[k].z * 255)); }
        u8 idx[1024]; for (int i = 0; i < 1024; i++) { int best = 0; float bd = 1e9f; for (int k = 0; k < 16; k++) { vec3 d = c[i] - pal[k]; float dd = dot(d, d); if (dd < bd) { bd = dd; best = k; } } idx[i] = (u8)best; }
        psx::Tex t = tm.upload4(704, 0, (slot % 8) * 32, (slot / 8) * 32, 32, 32, idx, pal16);
        tex.push_back(t); texKey.push_back(key); return (int)tex.size() - 1;
    }
    int roomSlots = 0, modelSlots = 0;
    // a prop model's image as a 128x128 8-bit texture page (256-colour CLUT), 16 of them in VRAM x 768-1023
    int modelTex(psx::TexMgr& tm, int img) {
        int key = -(img + 2); for (size_t i = 0; i < texKey.size(); i++) if (texKey[i] == key) return (int)i;
        if (img < 0 || img >= (int)g_models.images.size() || modelSlots >= 16) return -1;
        const MImage& m = g_models.images[img]; const int N = 128; std::vector<u32> px(N * N);
        for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) {   // box filter down to 128x128
            int x0 = x * m.w / N, x1 = tmax(x0 + 1, (x + 1) * m.w / N), y0 = y * m.h / N, y1 = tmax(y0 + 1, (y + 1) * m.h / N); int r = 0, g = 0, b = 0, n = 0;
            for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) { u32 c = m.px[(size_t)yy * m.w + xx]; r += c & 255; g += c >> 8 & 255; b += c >> 16 & 255; n++; }
            px[y * N + x] = (u32)(r / n) | (u32)(g / n) << 8 | (u32)(b / n) << 16; }
        // palette: the 256 most used 4-4-4 colour buckets (their average colour), every texel to the nearest
        std::vector<int> cnt(4096, 0); std::vector<vec3> sum(4096, V(0, 0, 0));
        for (u32 c : px) { int k = ((c & 255) >> 4) | ((c >> 8 & 255) >> 4) << 4 | ((c >> 16 & 255) >> 4) << 8; cnt[k]++; sum[k] += V((float)(c & 255), (float)(c >> 8 & 255), (float)(c >> 16 & 255)); }
        std::vector<int> ord; for (int k = 0; k < 4096; k++) if (cnt[k]) ord.push_back(k); std::sort(ord.begin(), ord.end(), [&](int a, int b) { return cnt[a] > cnt[b]; }); if (ord.size() > 256) ord.resize(256);
        vec3 pal[256]; u16 pal16[256]; int np = (int)ord.size(); for (int i = 0; i < 256; i++) { pal[i] = i < np ? sum[ord[i]] * (1.0f / cnt[ord[i]]) : V(0, 0, 0); pal16[i] = psx::rgb555((int)pal[i].x, (int)pal[i].y, (int)pal[i].z); if (!pal16[i]) pal16[i] = 0x0421; }
        std::vector<u8> idx(N * N); for (int i = 0; i < N * N; i++) { vec3 c = V((float)(px[i] & 255), (float)(px[i] >> 8 & 255), (float)(px[i] >> 16 & 255)); int best = 0; float bd = 1e30f;
            for (int k = 0; k < np; k++) { vec3 d = c - pal[k]; float dd = dot(d, d); if (dd < bd) { bd = dd; best = k; } } idx[i] = (u8)best; }
        int s = modelSlots++; psx::Tex t = tm.upload8(768 + (s % 4) * 64, (s / 4) * 128, N, N, idx.data(), pal16);
        tex.push_back(t); texKey.push_back(key); return (int)tex.size() - 1;
    }

    void build(const Scene& sc, psx::TexMgr& tm, float cell = .5f) {
        polys.clear(); tex.clear(); texKey.clear(); roomSlots = modelSlots = 0; std::map<u64, std::array<u8, 3>> litCache;
        for (const Face& f : sc.faces) {
            if (f.mat == M_MODEL) {   // prop triangles go in as they are, with their own UVs and smooth-normal lighting
                RPoly r; r.n = 3; r.kind = f.kind; r.room = f.room; r.floor = f.floor; r.nrm = f.nrm; for (int i = 0; i < 3; i++) r.p[i] = f.p[i]; r.p[3] = f.p[2];
                int ti = modelTex(tm, f.img); float u[3], v[3];
                if (ti < 0) { r.tex = texFor(tm, f, 0); for (int i = 0; i < 3; i++) { u[i] = 4; v[i] = 4; } }
                else { r.tex = ti; for (int i = 0; i < 3; i++) { u[i] = f.uv[i][0] * 128; v[i] = f.uv[i][1] * 128; } }
                float mu = floorf(tmin(u[0], tmin(u[1], u[2])) / 128) * 128, mv = floorf(tmin(v[0], tmin(v[1], v[2])) / 128) * 128;
                for (int i = 0; i < 3; i++) { r.u[i] = (u8)tclamp((int)(u[i] - mu), 0, 255); r.v[i] = (u8)tclamp((int)(v[i] - mv), 0, 255);
                    vec3 p = r.p[i], n = f.vn[i]; u64 key = (u64)(u32)lroundf(p.x * 500) * 73856093ull ^ (u64)(u32)lroundf(p.y * 500) * 19349663ull ^ (u64)(u32)lroundf(p.z * 500) * 83492791ull ^ (u64)(u32)lroundf(n.x * 20 + n.y * 400 + n.z * 8000) << 40;
                    auto it = litCache.find(key); if (it != litCache.end()) { memcpy(r.col[i], it->second.data(), 3); continue; }
                    u32 seed = hash2((int)(p.x * 977), (int)(p.z * 977 + p.y * 331), 77) | 1; vec3 E = irradiance(sc, p + n * .005f, n, 6, 2, seed);
                    vec3 c = V(powf(clampf(E.x * 1.25f, 0, 3.9f), 1 / 2.2f), powf(clampf(E.y * 1.25f, 0, 3.9f), 1 / 2.2f), powf(clampf(E.z * 1.25f, 0, 3.9f), 1 / 2.2f));
                    std::array<u8, 3> cc = { (u8)tclamp((int)(c.x * 128), 0, 255), (u8)tclamp((int)(c.y * 128), 0, 255), (u8)tclamp((int)(c.z * 128), 0, 255) }; memcpy(r.col[i], cc.data(), 3); litCache[key] = cc; }
                r.u[3] = r.u[2]; r.v[3] = r.v[2]; memcpy(r.col[3], r.col[2], 3); paintPoly(sc, r); polys.push_back(r); continue;
            }
            if (f.n == 4) {
                vec3 e1 = f.p[1] - f.p[0], e3 = f.p[3] - f.p[0]; int ns = tmax(1, (int)ceilf(len(e1) / cell - .01f));
                std::vector<float> ts; bool vert = fabsf(e3.y) > .99f * len(e3) && len(e3) > 0;
                if (vert) { float y0 = f.p[0].y, y1 = f.p[3].y, a = tmin(y0, y1), b = tmax(y0, y1); ts.push_back(0); for (float y = floorf(a / cell + 1) * cell; y < b - .01f; y += cell) ts.push_back((y - y0) / (y1 - y0)); ts.push_back(1); std::sort(ts.begin(), ts.end()); }
                else { int nt = tmax(1, (int)ceilf(len(e3) / cell - .01f)); for (int i = 0; i <= nt; i++) ts.push_back((float)i / nt); }
                for (size_t j = 0; j + 1 < ts.size(); j++) for (int i = 0; i < ns; i++) {
                    float s0 = (float)i / ns, s1 = (float)(i + 1) / ns, t0 = ts[j], t1 = ts[j + 1];
                    auto at = [&](float s, float t) { vec3 a = mix(f.p[0], f.p[1], s), b = mix(f.p[3], f.p[2], s); return mix(a, b, t); };
                    RPoly r; r.n = 4; r.kind = f.kind; r.room = f.room; r.floor = f.floor; r.nrm = f.nrm; r.p[0] = at(s0, t0); r.p[1] = at(s1, t0); r.p[2] = at(s0, t1); r.p[3] = at(s1, t1);
                    float cy = (r.p[0].y + r.p[3].y) * .5f - f.o.y; int variant = (f.mat == M_PANEL && cy > 1.0f) ? 1 : 0; r.tex = texFor(tm, f, variant);
                    finish(sc, f, r, variant); polys.push_back(r);
                }
            } else {
                std::vector<std::vector<vec3>> st = { { f.p[0], f.p[1], f.p[2] } }; int guard = 0;
                while (!st.empty() && guard++ < 100000) {
                    std::vector<vec3> t = st.back(); st.pop_back(); float l[3]; int m = 0; for (int i = 0; i < 3; i++) { l[i] = len(t[(i + 1) % 3] - t[i]); if (l[i] > l[m]) m = i; }
                    if (l[m] > cell * 1.5f) { vec3 mid = (t[m] + t[(m + 1) % 3]) * .5f; st.push_back({ t[m], mid, t[(m + 2) % 3] }); st.push_back({ mid, t[(m + 1) % 3], t[(m + 2) % 3] }); continue; }
                    RPoly r; r.n = 3; r.kind = f.kind; r.room = f.room; r.floor = f.floor; r.nrm = f.nrm; r.p[0] = t[0]; r.p[1] = t[1]; r.p[2] = t[2]; r.p[3] = t[2]; r.tex = texFor(tm, f, 0); finish(sc, f, r, 0); polys.push_back(r);
                }
            }
        }
        LOG("world mesh: %d polygons, %d textures", (int)polys.size(), (int)tex.size());
    }
    void finish(const Scene& sc, const Face& f, RPoly& r, int variant) {
        float P = period(variant ? M_PLASTER : f.mat), k = 32.0f / P; float u[4], v[4];
        for (int i = 0; i < r.n; i++) {
            vec3 p = r.p[i]; float s = dot(p - f.o, f.tu), t = dot(p - f.o, f.tv);
            if (stretch(f.mat)) { u[i] = clampf(s / tmax(f.su, .01f), 0, 1) * 31.9f; v[i] = (1 - clampf(t / tmax(f.sv, .01f), 0, 1)) * 31.9f; }
            else if (f.kind == K_FLOOR || f.kind == K_CEIL) { u[i] = p.x * k; v[i] = p.z * k; }
            else if (f.mat == M_PANEL && !variant) { u[i] = s * k; v[i] = (1 - t) * 32; }
            else { u[i] = s * k; v[i] = -t * k; }
            u32 seed = hash2((int)(p.x * 977), (int)(p.z * 977 + p.y * 331), 77) | 1;
            vec3 E = irradiance(sc, p, f.nrm, 6, 2, seed); vec3 c = V(powf(clampf(E.x * 1.25f, 0, 3.9f), 1 / 2.2f), powf(clampf(E.y * 1.25f, 0, 3.9f), 1 / 2.2f), powf(clampf(E.z * 1.25f, 0, 3.9f), 1 / 2.2f));
            r.col[i][0] = (u8)tclamp((int)(c.x * 128), 0, 255); r.col[i][1] = (u8)tclamp((int)(c.y * 128), 0, 255); r.col[i][2] = (u8)tclamp((int)(c.z * 128), 0, 255);
        }
        float mu = 1e9f, mv = 1e9f; for (int i = 0; i < r.n; i++) { mu = tmin(mu, u[i]); mv = tmin(mv, v[i]); } mu = floorf(mu / 32) * 32; mv = floorf(mv / 32) * 32;
        for (int i = 0; i < r.n; i++) { r.u[i] = (u8)tclamp((int)(u[i] - mu), 0, 255); r.v[i] = (u8)tclamp((int)(v[i] - mv), 0, 255); }
        if (r.n == 3) { r.u[3] = r.u[2]; r.v[3] = r.v[2]; memcpy(r.col[3], r.col[2], 3); }
        paintPoly(sc, r);
    }
    static void paintPoly(const Scene& sc, RPoly& r) { for (int i = 0; i < 4; i++) { vec3 c = sc.paintAt(r.p[i < r.n ? i : r.n - 1]); r.pc[i][0] = (u8)tclamp((int)lroundf(c.x * 128), 0, 255); r.pc[i][1] = (u8)tclamp((int)lroundf(c.y * 128), 0, 255); r.pc[i][2] = (u8)tclamp((int)lroundf(c.z * 128), 0, 255); } }
    // vertex paint changed: refresh the painted colours (only near c when r > 0); the baked lighting stays
    void repaint(const Scene& sc, vec3 c = V(0, 0, 0), float r = -1) { for (RPoly& p : polys) { if (r > 0 && len(p.p[0] - c) > r + 1.0f) continue; paintPoly(sc, p); } }

    // GeometryRenderer, static part: transform, cull, fog, sort into the OT
    // flash: optional extra light per poly vertex (polys.size() * 4, linear 1.0 = 128), added to the baked light (the flashlight)
    void draw(psx::OT& ot, const psx::Gte& g0, const psx::LightRig& L, int onlyRoom = -1, int onlyFloor = -1, const std::vector<vec3>* flash = 0, const std::vector<int>* roomArea = 0, int area = -1) const {
        using namespace psx; Gte g = g0; g.setObject(mident(), V(0, 0, 0));
        for (size_t pi = 0; pi < polys.size(); pi++) { const RPoly& rp = polys[pi];
            if (onlyFloor >= 0 && rp.floor != onlyFloor) continue; if (onlyRoom >= 0 && rp.room != onlyRoom) continue;
            if (roomArea && rp.room >= 0 && rp.room < (int)roomArea->size() && (*roomArea)[rp.room] != area) continue;   // another area: not loaded
            if (dot(rp.nrm, g.camPos - rp.p[0]) <= 0) continue;
            Prim p; p.n = (u8)rp.n; bool ok = true; float zs = 0; int offL = 0, offR = 0, offT = 0, offB = 0;
            for (int i = 0; i < rp.n && ok; i++) { if (!g.rtp(rp.p[i], p.v[i])) ok = false; zs += p.v[i].z; offL += p.v[i].x < 0; offR += p.v[i].x >= SW; offT += p.v[i].y < 0; offB += p.v[i].y >= SH; }
            if (!ok || offL == rp.n || offR == rp.n || offT == rp.n || offB == rp.n) continue;
            for (int i = 0; i < rp.n; i++) { int s = S.gouraud ? i : 0; vec3 fl = flash ? (*flash)[pi * 4 + s] * 128.0f : V(0, 0, 0);
                vec3 bc = showPaint ? V(100, 100, 100) : V(rp.col[s][0], rp.col[s][1], rp.col[s][2]);
                p.v[i].r = (u8)tmin(255, (int)((bc.x + fl.x) * rp.pc[s][0]) >> 7); p.v[i].g = (u8)tmin(255, (int)((bc.y + fl.y) * rp.pc[s][1]) >> 7); p.v[i].b = (u8)tmin(255, (int)((bc.z + fl.z) * rp.pc[s][2]) >> 7);
                p.v[i].u = rp.u[i]; p.v[i].v = rp.v[i]; fogVert(L, p.v[i], &rp.p[i]); }
            p.flags = PF_GOUR | PF_3D; applyTex(p, tex[rp.tex], true);
            if (!S.textures) { p.flags &= ~PF_TEX; for (int i = 0; i < rp.n; i++) { p.v[i].r = (u8)tmin(255, p.v[i].r * 3 / 4); p.v[i].g = (u8)tmin(255, p.v[i].g * 3 / 4); p.v[i].b = (u8)tmin(255, p.v[i].b * 3 / 4); } }
            int z = (int)(zs / rp.n); if (rp.kind == K_FLOOR && S.otSort) z = 65535;   // floors go to the far end of the OT, as games did
            ot.add(z, p);
        }
    }
};
