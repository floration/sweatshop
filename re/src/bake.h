// bake.h - the BackgroundRenderer's offline half: renders each camera's view of the plain geometry as a "1998 CG"
// background (ray traced soft shadows + ambient occlusion, supersampled), then degrades it the way the disc did:
// 320x240, MDEC-style 8x8 DCT compression with 4:2:0 chroma, 15-bit colour with ordered dither.
// Alongside the picture it writes the occluder depth mask (walls, boxes, ceilings; the floor never occludes) that the
// compositor tests character polygons against.
#pragma once
#include <windows.h>
#include "scene.h"
#include "psx.h"
#include <thread>
#include <atomic>

struct Background { std::vector<u16> c555, depth; std::vector<u32> c888; u32 hash = 0; bool ok = false; };

static inline float s2l(float c) { return powf(clampf(c, 0, 1), 2.2f); }
static inline float l2s(float c) { return powf(clampf(c, 0, 1), 1 / 2.2f); }

// light arriving at p with normal n (linear). aoRays = 0 skips occlusion. seed varies the soft-shadow samples.
static vec3 irradiance(const Scene& sc, vec3 p, vec3 n, int aoRays, int shadowRays, u32 seed) {
    vec3 o = p + n * .004f; float ao = 1;
    if (aoRays > 0) { float occ = 0; vec3 t = fabsf(n.y) < .9f ? norm(cross(n, V(0, 1, 0))) : V(1, 0, 0), b = cross(n, t);
        for (int i = 0; i < aoRays; i++) { float u1 = (i + rnd01(seed)) / aoRays, u2 = rnd01(seed); float r = sqrtf(u1), ph = 2 * PI * u2; vec3 d = norm(t * (r * cosf(ph)) + b * (r * sinf(ph)) + n * sqrtf(tmax(0.0f, 1 - u1)));
            float tt = 1.0f; if (sc.bvh.hit(o, d, tt) >= 0) occ += 1 - tt; }
        ao = 1 - .85f * occ / aoRays; }
    vec3 E = sc.ambient * (ao * 2.2f);
    for (auto& L : sc.lights) {
        if (L.sentry) continue;   // searchlights are live, never baked
        vec3 dl = L.p - p; float d = len(dl); if (d > L.radius || d < 1e-4f) continue; vec3 ld = dl * (1 / d); float lam = dot(n, ld); if (lam <= 0) continue;
        float w = 1 - (d / L.radius) * (d / L.radius); float att = w * w * 2.6f * L.power / (1 + d * d * .35f);
        float vis = 0; int ns = tmax(1, shadowRays);
        for (int s = 0; s < ns; s++) { vec3 j = ns > 1 ? V(rnd01(seed) - .5f, rnd01(seed) - .5f, rnd01(seed) - .5f) * .25f : V(0, 0, 0); vec3 lp = L.p + j - o; float ld2 = len(lp); if (!sc.bvh.occluded(o, lp * (1 / ld2), ld2 - .02f)) vis += 1; }
        E += L.col * (lam * att * vis / ns);
    }
    return E;
}

// MDEC-ish: YCbCr, chroma averaged 2x2, 8x8 DCT, quantised with the JPEG luminance table scaled by q, and back.
static void mdecDegrade(std::vector<vec3>& img, int W, int H, float q) {
    if (q <= 0) return;
    static const int QT[64] = { 16,11,10,16,24,40,51,61, 12,12,14,19,26,58,60,55, 14,13,16,24,40,57,69,56, 14,17,22,29,51,87,80,62, 18,22,37,56,68,109,103,77, 24,35,55,64,81,104,113,92, 49,64,78,87,103,121,120,101, 72,92,95,98,112,100,103,99 };
    std::vector<float> Y(W * H), Cb(W * H), Cr(W * H);
    for (int i = 0; i < W * H; i++) { vec3 c = img[i] * 255.0f; Y[i] = .299f * c.x + .587f * c.y + .114f * c.z; Cb[i] = -.1687f * c.x - .3313f * c.y + .5f * c.z; Cr[i] = .5f * c.x - .4187f * c.y - .0813f * c.z; }
    for (int y = 0; y < H; y += 2) for (int x = 0; x < W; x += 2) { float b = 0, r = 0; int n = 0; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) if (x + i < W && y + j < H) { b += Cb[(y + j) * W + x + i]; r += Cr[(y + j) * W + x + i]; n++; } b /= n; r /= n; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) if (x + i < W && y + j < H) { Cb[(y + j) * W + x + i] = b; Cr[(y + j) * W + x + i] = r; } }
    float cs[8][8]; for (int u = 0; u < 8; u++) for (int x = 0; x < 8; x++) cs[u][x] = cosf((2 * x + 1) * u * PI / 16) * (u ? .5f : .3535534f);
    auto block = [&](std::vector<float>& ch, int bx, int by, float sc) {
        float in[64], co[64]; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) in[j * 8 + i] = ch[tmin(by + j, H - 1) * W + tmin(bx + i, W - 1)] - 128;
        for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) { float s = 0; for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) s += in[y * 8 + x] * cs[u][x] * cs[v][y]; float qq = tmax(1.0f, QT[v * 8 + u] * sc); co[v * 8 + u] = roundf(s / qq) * qq; }
        for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) { float s = 0; for (int v = 0; v < 8; v++) for (int u = 0; u < 8; u++) s += co[v * 8 + u] * cs[u][x] * cs[v][y]; if (by + y < H && bx + x < W) ch[(by + y) * W + bx + x] = s + 128; }
    };
    for (int by = 0; by < H; by += 8) for (int bx = 0; bx < W; bx += 8) { block(Y, bx, by, q * .25f); }
    for (int i = 0; i < W * H; i++) { Cb[i] += 128; Cr[i] += 128; }
    for (int by = 0; by < H; by += 8) for (int bx = 0; bx < W; bx += 8) { block(Cb, bx, by, q * .5f); block(Cr, bx, by, q * .5f); }
    for (int i = 0; i < W * H; i++) { float y = Y[i], b = Cb[i] - 128, r = Cr[i] - 128; img[i] = V(clampf((y + 1.402f * r) / 255, 0, 1), clampf((y - .344f * b - .714f * r) / 255, 0, 1), clampf((y + 1.772f * b) / 255, 0, 1)); }
}

struct BakeProgress { std::atomic<int> rows{ 0 }; int total = 1; };

// camera ray through continuous screen position (sx, sy), matching the GTE projection exactly
static inline vec3 camRay(const psx::Gte& g, float sx, float sy) {
    vec3 r = V(g.camR.m[0][0], g.camR.m[0][1], g.camR.m[0][2]), dn = V(g.camR.m[1][0], g.camR.m[1][1], g.camR.m[1][2]), f = V(g.camR.m[2][0], g.camR.m[2][1], g.camR.m[2][2]);
    return norm(f + r * ((sx - g.ofx) / g.H) + dn * ((sy - g.ofy) / g.H));
}

// the night sky (linear), seen where a ray escapes an open-air room: low storm clouds, a little lighter toward the horizon
static vec3 skyColor(vec3 d) {
    float up = clampf(d.y, 0, 1); float hz = 1 - up; vec3 base = V(.008f, .010f, .014f) + V(.010f, .011f, .013f) * (hz * hz * hz);
    if (d.y > .01f) { float u = d.x / (d.y + .15f), v = d.z / (d.y + .15f); float c = fbm(u * .9f, v * .9f, 71, 5), c2 = fbm(u * 2.6f + 9, v * 2.6f, 73, 3);
        float cl = smooth(.42f, .78f, c) * (.6f + .5f * c2); base = mix(base, V(.026f, .027f, .031f), cl * .9f); }
    return base;
}
// quick = the on-the-fly bake (first-person mode): one sample per pixel and fewer occlusion rays, same look otherwise
static Background bakeCamera(const Scene& sc, const Cam& cam, BakeProgress* prog = 0, bool quick = false) {
    using namespace psx; Background bg; const int W = SW, H = SH; int S = quick ? 1 : sc.bake.ss; int aoN = quick ? tmin(sc.bake.ao, 4) : sc.bake.ao;
    Gte g; g.setCamera(cam.pos, cam.tgt, cam.fov); vec3 fwd = V(g.camR.m[2][0], g.camR.m[2][1], g.camR.m[2][2]);
    std::vector<vec3> img(W * H); bg.depth.assign(W * H, 0xffff);
    int nt = tmax(1, (int)std::thread::hardware_concurrency()); std::atomic<int> nextRow{ 0 }; if (prog) { prog->total = H; prog->rows = 0; }
    auto work = [&]() {
        for (;;) { int y = nextRow++; if (y >= H) break;
            for (int x = 0; x < W; x++) {
                vec3 acc = V(0, 0, 0); u32 seed = hash2(x, y, 0x51ed) | 1;
                for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
                    float sx = x + (i + .5f) / S, sy = y + (j + .5f) / S; vec3 d = camRay(g, sx, sy); float t = 200; int ti = sc.bvh.hit(cam.pos, d, t);
                    if (ti < 0) { acc += skyColor(d) * sc.bake.exposure; continue; }
                    const Face& f = sc.faces[sc.bvh.tris[ti].face]; vec3 p = cam.pos + d * t; vec3 n = shadeNormal(f, p); if (dot(f.nrm, d) > 0) n = -n;
                    vec3 a = albedo(f, p) * sc.paintAt(p); vec3 E = irradiance(sc, p, n, aoN, quick ? 1 : 3, seed);
                    vec3 c = V(s2l(a.x), s2l(a.y), s2l(a.z)) * E * sc.bake.exposure; acc += c;
                    if (i == S / 2 && j == S / 2 && f.kind != K_FLOOR) bg.depth[y * W + x] = (u16)tmin(65534.0f, dot(d * t, fwd) * 1000.0f);
                }
                acc = acc * (1.0f / (S * S)); vec3 tm = V(1 - expf(-acc.x * 1.5f), 1 - expf(-acc.y * 1.5f), 1 - expf(-acc.z * 1.5f));
                float gr = sc.bake.grain * (rnd01(seed) - .5f) * 2; img[y * W + x] = V(clampf(l2s(tm.x) + gr, 0, 1), clampf(l2s(tm.y) + gr, 0, 1), clampf(l2s(tm.z) + gr, 0, 1));
            }
            if (prog) prog->rows++;
        }
    };
    std::vector<std::thread> th; for (int i = 0; i < nt; i++) th.emplace_back(work); for (auto& t : th) t.join();
    mdecDegrade(img, W, H, sc.bake.mdec);
    bg.c555.resize(W * H); bg.c888.resize(W * H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { vec3 c = img[y * W + x] * 255.0f; int d = sc.bake.dither ? DITHER[y & 3][x & 3] : 0;
        bg.c555[y * W + x] = rgb555((int)(c.x + .5f) + d, (int)(c.y + .5f) + d, (int)(c.z + .5f) + d); bg.c888[y * W + x] = RGBc((int)(c.x + .5f), (int)(c.y + .5f), (int)(c.z + .5f)); }
    bg.hash = sc.camHash(cam); bg.ok = true; return bg;
}

static std::string bakeDir(const Scene& sc) { std::string b = sc.path; size_t s = b.find_last_of("/\\"); std::string dir = s == std::string::npos ? "" : b.substr(0, s + 1); std::string fn = s == std::string::npos ? b : b.substr(s + 1); size_t dt = fn.rfind('.'); if (dt != std::string::npos) fn = fn.substr(0, dt); return dir + "bake_" + fn; }
static std::string bgPath(const Scene& sc, const Cam& c) { return bakeDir(sc) + "/" + c.name + ".rbg"; }

static bool saveBackground(const Background& bg, const std::string& path) {
    std::string dir = path.substr(0, path.find_last_of("/\\")); CreateDirectoryA(dir.c_str(), 0);
    FILE* f = fopen(path.c_str(), "wb"); if (!f) return false; fwrite("RBG1", 1, 4, f); fwrite(&bg.hash, 4, 1, f); fwrite(bg.c555.data(), 2, bg.c555.size(), f); fwrite(bg.depth.data(), 2, bg.depth.size(), f); fwrite(bg.c888.data(), 4, bg.c888.size(), f); fclose(f);
    std::string png = path.substr(0, path.size() - 4) + ".png"; std::vector<u32> px(bg.c555.size()); for (size_t i = 0; i < px.size(); i++) px[i] = psx::from555(bg.c555[i]); writePng(png.c_str(), px.data(), psx::SW, psx::SH, 1);
    return true;
}
static bool loadBackground(Background& bg, const std::string& path) {
    bg = Background(); FILE* f = fopen(path.c_str(), "rb"); if (!f) return false; char m[4]; const int N = psx::SW * psx::SH;
    bool ok = fread(m, 1, 4, f) == 4 && !memcmp(m, "RBG1", 4) && fread(&bg.hash, 4, 1, f) == 1; if (ok) { bg.c555.resize(N); bg.depth.resize(N); bg.c888.resize(N); ok = fread(bg.c555.data(), 2, N, f) == (size_t)N && fread(bg.depth.data(), 2, N, f) == (size_t)N && fread(bg.c888.data(), 4, N, f) == (size_t)N; }
    fclose(f); bg.ok = ok; return ok;
}
