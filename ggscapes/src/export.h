// export.h - out of the catalog and into a game: GLB models, PNG, 16-bit height maps, Radiance .hdr. And .hdr back in.
#pragma once
#include "scape.h"
#include <map>

// ---- png
static u32 crc32_(u32 c, const u8* p, size_t n) {
    static u32 T[256];
    if (!T[1])
        for (u32 i = 0; i < 256; i++) {
            u32 k = i;
            for (int j = 0; j < 8; j++) k = k & 1 ? 0xedb88320u ^ (k >> 1) : k >> 1;
            T[i] = k;
        }
    c = ~c;
    for (size_t i = 0; i < n; i++) c = T[(c ^ p[i]) & 255] ^ (c >> 8);
    return ~c;
}
static void deflate_(const std::vector<u8>& in, std::vector<u8>& out) { // zlib stream, fixed codes, a small hash table for repeats
    u32 bits = 0;
    int nb = 0;
    auto put = [&](u32 v, int n) {
        bits |= v << nb;
        nb += n;
        while (nb >= 8) {
            out.push_back((u8)bits);
            bits >>= 8;
            nb -= 8;
        }
    };
    auto code = [&](u32 v, int n) {
        u32 r = 0;
        for (int i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i);
        put(r, n);
    };
    auto lit = [&](int s) {
        if (s < 144) code(48 + s, 8);
        else if (s < 256) code(400 + s - 144, 9);
        else if (s < 280) code(s - 256, 7);
        else code(192 + s - 280, 8);
    };
    static const int LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const int DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    out.push_back(0x78);
    out.push_back(0x01);
    put(1, 1);
    put(1, 2);
    std::vector<int> head(1 << 15, -1);
    size_t n = in.size(), i = 0;
    while (i < n) {
        int best = 0, dist = 0;
        if (i + 4 <= n) {
            u32 k = (in[i] | in[i + 1] << 8 | in[i + 2] << 16 | (u32)in[i + 3] << 24) * 2654435761u >> 17;
            int p = head[k];
            head[k] = (int)i;
            if (p >= 0 && i - p <= 32768) {
                int m = 0;
                while (m < 258 && i + m < n && in[p + m] == in[i + m]) m++;
                if (m >= 4) {
                    best = m;
                    dist = (int)(i - p);
                }
            }
        }
        if (!best) {
            lit(in[i++]);
            continue;
        }
        int l = 28, d = 29;
        while (LB[l] > best) l--;
        while (DB[d] > dist) d--;
        lit(257 + l);
        int le = l < 8 || l == 28 ? 0 : (l - 4) / 4, de = d < 4 ? 0 : d / 2 - 1;
        put(best - LB[l], le);
        code(d, 5);
        put(dist - DB[d], de);
        i += best;
    }
    lit(256);
    if (nb) put(0, 8 - nb);
    u32 a = 1, b = 0;
    for (u8 v : in) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (int k = 0; k < 2; k++) {
        u32 v = k ? a : b;
        out.push_back((u8)(v >> 8));
        out.push_back((u8)v);
    }
}
static std::vector<u8> pngBytes(int w, int h, int ch, int depth, const u8* px, int stride) { // 16-bit pixels: big end first
    std::vector<u8> raw, z, o;
    int row = w * ch * depth / 8, bpp = ch * depth / 8;
    raw.reserve((size_t)(row + 1) * h);
    for (int y = 0; y < h; y++) {
        const u8* s = px + (size_t)y * stride;
        raw.push_back(1);
        for (int x = 0; x < row; x++) raw.push_back((u8)(s[x] - (x >= bpp ? s[x - bpp] : 0)));
    }
    deflate_(raw, z);
    auto be = [](std::vector<u8>& v, u32 a) {
        for (int i = 3; i >= 0; i--) v.push_back((u8)(a >> i * 8));
    };
    static const u8 SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    o.insert(o.end(), SIG, SIG + 8);
    auto chunk = [&](const char* t, const std::vector<u8>& d) {
        be(o, (u32)d.size());
        size_t at = o.size();
        o.insert(o.end(), t, t + 4);
        o.insert(o.end(), d.begin(), d.end());
        be(o, crc32_(0, &o[at], o.size() - at));
    };
    std::vector<u8> hd;
    be(hd, w);
    be(hd, h);
    hd.push_back((u8)depth);
    hd.push_back(ch == 1 ? 0 : ch == 3 ? 2 : 6);
    hd.insert(hd.end(), 3, 0);
    chunk("IHDR", hd);
    chunk("IDAT", z);
    chunk("IEND", {});
    return o;
}
static FILE* open_(const std::string& path, const char* mode) {
    wchar_t w[1024], m[8];
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, w, 1024);
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, m, 8);
    return _wfopen(w, m);
}
static bool save_(const std::string& path, const void* d, size_t n) {
    FILE* f = open_(path, "wb");
    if (!f) return false;
    bool ok = fwrite(d, 1, n, f) == n;
    return fclose(f) == 0 && ok;
}
static bool load_(const std::string& path, std::vector<u8>& o) {
    FILE* f = open_(path, "rb");
    if (!f) return false;
    _fseeki64(f, 0, SEEK_END);
    long long n = _ftelli64(f);
    rewind(f);
    o.resize(n > 0 ? (size_t)n : 0);
    bool ok = n > 0 && fread(o.data(), 1, (size_t)n, f) == (size_t)n;
    fclose(f);
    return ok;
}
static bool savePng(const std::string& path, int w, int h, int ch, int depth, const u8* px, int stride) {
    std::vector<u8> o = pngBytes(w, h, ch, depth, px, stride);
    return save_(path, o.data(), o.size());
}

// ---- radiance hdr
static bool saveHdr(const std::string& path, int w, int h, const float* rgb) {
    char hd[128];
    int n = snprintf(hd, sizeof hd, "#?RADIANCE\nSOFTWARE=ggscapes\nFORMAT=32-bit_rle_rgbe\n\n-Y %d +X %d\n", h, w);
    std::vector<u8> o(hd, hd + n);
    std::vector<u8> row(w * 4);
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            const float* c = rgb + ((size_t)y * w + x) * 3;
            float m = tmax(c[0], tmax(c[1], c[2]));
            int e = 0;
            float s = m < 1e-32f ? 0 : frexpf(m, &e) * 256 / m;
            for (int k = 0; k < 3; k++) row[k * w + x] = (u8)(tmax(c[k], 0.0f) * s);
            row[3 * w + x] = (u8)(s > 0 ? e + 128 : 0);
        }
        o.push_back(2);
        o.push_back(2);
        o.push_back((u8)(w >> 8));
        o.push_back((u8)w);
        for (int k = 0; k < 4; k++) // runs where there are any, plain bytes in between
            for (int x = 0; x < w;) {
                const u8* r = &row[k * w];
                int run = 1;
                while (x + run < w && run < 127 && r[x + run] == r[x]) run++;
                if (run > 3) {
                    o.push_back((u8)(128 + run));
                    o.push_back(r[x]);
                    x += run;
                    continue;
                }
                int e = x;
                while (e < w && e - x < 128 && !(e + 3 < w && r[e] == r[e + 1] && r[e] == r[e + 2] && r[e] == r[e + 3])) e++;
                o.push_back((u8)(e - x));
                o.insert(o.end(), r + x, r + e);
                x = e;
            }
    }
    return save_(path, o.data(), o.size());
}
static bool loadHdr(const std::string& path, int& w, int& h, std::vector<float>& rgb) {
    std::vector<u8> d;
    if (!load_(path, d) || d.size() < 16 || d[0] != '#' || d[1] != '?') return false;
    size_t at = 0;
    w = h = 0;
    for (int line = 0; line < 64 && at < d.size(); line++) {
        std::string s;
        while (at < d.size() && d[at] != '\n') s += (char)d[at++];
        at++;
        if (sscanf(s.c_str(), "-Y %d +X %d", &h, &w) == 2) break;
    }
    if (w < 1 || h < 1 || w > 32768 || h > 16384) return false;
    rgb.resize((size_t)w * h * 3);
    std::vector<u8> row(w * 4);
    for (int y = 0; y < h; y++) {
        if (at + 4 > d.size()) return false;
        if (w >= 8 && w < 32768 && d[at] == 2 && d[at + 1] == 2 && (d[at + 2] << 8 | d[at + 3]) == w) {
            at += 4;
            for (int k = 0; k < 4; k++)
                for (int x = 0; x < w;) {
                    if (at + 1 >= d.size()) return false;
                    int n = d[at++];
                    bool run = n > 128;
                    if (run) n -= 128;
                    if (!n || x + n > w || at + (run ? 1 : n) > d.size()) return false;
                    for (int i = 0; i < n; i++) row[(x + i) * 4 + k] = d[run ? at : at + i];
                    at += run ? 1 : n;
                    x += n;
                }
        } else {
            if (at + row.size() > d.size()) return false;
            memcpy(row.data(), &d[at], row.size());
            at += row.size();
        }
        for (int x = 0; x < w; x++) {
            float s = row[x * 4 + 3] ? ldexpf(1, row[x * 4 + 3] - 136) : 0;
            for (int k = 0; k < 3; k++) rgb[((size_t)y * w + x) * 3 + k] = row[x * 4 + k] * s;
        }
    }
    return true;
}
static void halve(int& w, int& h, std::vector<float>& rgb) {
    int nw = w / 2, nh = h / 2;
    std::vector<float> o((size_t)nw * nh * 3);
    for (int y = 0; y < nh; y++)
        for (int x = 0; x < nw; x++)
            for (int k = 0; k < 3; k++) {
                size_t a = ((size_t)y * 2 * w + x * 2) * 3 + k, b = a + (size_t)w * 3;
                o[((size_t)y * nw + x) * 3 + k] = (rgb[a] + rgb[a + 3] + rgb[b] + rgb[b + 3]) * .25f;
            }
    rgb.swap(o);
    w = nw;
    h = nh;
}
// Light for the scene, read off a picture of the sky: colors for haze and bounce, and where the sun is.
static void readSky(int w, int h, const std::vector<float>& rgb, vec3 pal[10], float& sunYaw, float& sunPitch) {
    vec3 sum[3] = {}, hot = V(0, 0, 0);
    double wt[3] = {}, lum = 0, all = 0;
    float top = -1;
    int bx = w / 2, by = h / 2;
    for (int y = 0; y < h; y++) {
        float pit = (.5f - (y + .5f) / h) * PI, k = cosf(pit);
        int band = pit > .35f ? 0 : pit > -.12f ? 1 : 2;
        for (int x = 0; x < w; x++) {
            const float* c = &rgb[((size_t)y * w + x) * 3];
            vec3 q = V(c[0], c[1], c[2]);
            float l = q.x * .3f + q.y * .59f + q.z * .11f;
            sum[band] += V(tmin(q.x, 4.0f), tmin(q.y, 4.0f), tmin(q.z, 4.0f)) * k;
            wt[band] += k;
            lum += l * k;
            all += k;
            if (l > top) {
                top = l;
                hot = q;
                bx = x;
                by = y;
            }
        }
    }
    auto shown = [](vec3 c) { return V(powf(clampf(c.x, 0, 1), 1 / 2.2f), powf(clampf(c.y, 0, 1), 1 / 2.2f), powf(clampf(c.z, 0, 1), 1 / 2.2f)); };
    vec3 up = shown(sum[0] * (float)(1 / tmax(wt[0], 1e-6))), mid = shown(sum[1] * (float)(1 / tmax(wt[1], 1e-6))),
         down = shown(sum[2] * (float)(1 / tmax(wt[2], 1e-6)));
    float hard = smooth(3, 30, (float)(top / tmax(lum / all, 1e-6)));
    vec3 sun = shown(hot * (1 / tmax(top, 1e-6f)));
    vec3 p[10] = { mid, mix(mid, sun, .3f), up, down, sun, mid * .6f, mid, sun * lerpf(.12f, 1.0f, hard), mix(up, mid, .4f) * .85f, mix(down, mid, .3f) * .5f };
    memcpy((void*)pal, p, sizeof p);
    // the middle of the disc: everything nearly as bright as the brightest spot, and close to it
    auto toward = [&](int x, int y) {
        float a = ((x + .5f) / w - .5f) * 2 * PI, e = (.5f - (y + .5f) / h) * PI;
        return V(sinf(a) * cosf(e), sinf(e), -cosf(a) * cosf(e));
    };
    vec3 spot = toward(bx, by), mean = V(0, 0, 0);
    for (int y = 0; y < h; y++) {
        float k = cosf((.5f - (y + .5f) / h) * PI);
        for (int x = 0; x < w; x++) {
            const float* c = &rgb[((size_t)y * w + x) * 3];
            if (c[0] * .3f + c[1] * .59f + c[2] * .11f < top * .6f) continue;
            vec3 d = toward(x, y);
            if (dot(d, spot) > .97f) mean += d * k;
        }
    }
    mean = len(mean) > 1e-6f ? norm(mean) : spot;
    sunYaw = atan2f(mean.x, -mean.z);
    sunPitch = asinf(clampf(mean.y, -1, 1));
}

// ---- the shaders' noise and paint, once more for the processor
static u32 hashu(int x, int y, int z) {
    u32 h = (u32)x * 0x27d4eb2du ^ (u32)y * 0x165667b1u ^ (u32)z * 0x9e3779b1u;
    h ^= h >> 15;
    h *= 0x85ebca6bu;
    h ^= h >> 13;
    h *= 0xc2b2ae35u;
    return h ^ h >> 16;
}
static float hash3(int x, int y, int z) { return (hashu(x, y, z) >> 8) / 16777216.0f; }
static float loopNoise(float x, float y, int per, int sd) {
    int ix = (int)floorf(x), iy = (int)floorf(y), m = per - 1;
    float fx = x - ix, fy = y - iy;
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    return lerpf(lerpf(hash3(ix & m, iy & m, sd), hash3((ix + 1) & m, iy & m, sd), fx),
                 lerpf(hash3(ix & m, (iy + 1) & m, sd), hash3((ix + 1) & m, (iy + 1) & m, sd), fx), fy);
}
static float sampleGrid(const std::vector<float>& a, float x, float z) {
    float gx = clampf(x / GCELL, 0, GN - .001f), gz = clampf(z / GCELL, 0, GN - .001f);
    int i = (int)gx, j = (int)gz;
    float fx = gx - i, fz = gz - j;
    return lerpf(lerpf(a[j * GW + i], a[j * GW + i + 1], fx), lerpf(a[(j + 1) * GW + i], a[(j + 1) * GW + i + 1], fx), fz);
}
// shaders/terrain.frag without the light
static std::vector<u8> paintGround(const TileData& t, float x0, float z0, float size, int res, bool lines = true) { // lines: no when each point stands for a whole block
    std::vector<u8> o((size_t)res * res * 3);
    float step = size / res, aa = lines ? step * .7f + .01f : .01f;
    for (int j = 0; j < res; j++)
        for (int i = 0; i < res; i++) {
            float x = x0 + (i + .5f) * step, z = z0 + (j + .5f) * step;
            int gx = tmin(GN - 1, tmax(0, (int)(x / GCELL))), gz = tmin(GN - 1, tmax(0, (int)(z / GCELL)));
            float hx = (t.h[gz * GW + gx + 1] - t.h[gz * GW + gx]) / GCELL, hz = (t.h[(gz + 1) * GW + gx] - t.h[gz * GW + gx]) / GCELL,
                  up = 1 / sqrtf(1 + hx * hx + hz * hz);
            float r = sampleGrid(t.road, x, z), tn = sampleGrid(t.town, x, z), wd = sampleGrid(t.wood, x, z);
            float big = loopNoise(x / 8, z / 8, 64, 1), med = loopNoise(x, z, 512, 2);
            float tex = hash3((int)floorf(x * 4) & 2047, (int)floorf(z * 4) & 2047, 3), tx2 = hash3((int)floorf(x) & 511, (int)floorf(z) & 511, 5);
            vec3 pave = V(.52f, .48f, .44f), c = mix(V(.40f, .47f, .24f), V(.58f, .53f, .28f), big);
            c = mix(c, V(.25f, .33f, .22f), smooth(.40f, .62f, wd + .2f * (med - .5f)));
            c = mix(c, V(.45f, .39f, .37f) * (.8f + .4f * med), 1 - smooth(.70f, .84f, up + .08f * (med - .5f)));
            c = mix(c, pave * (.9f + .15f * tx2), smooth(.52f, .66f, tn + .12f * (med - .5f)) * smooth(.7f, .85f, up));
            vec3 own = V(0, 0, 0);
            float cover = 0, u = clampf(x / GCELL - gx, 0, 1), w = clampf(z / GCELL - gz, 0, 1);
            for (int k = 0; k < 4; k++) {
                u32 q = t.gpu[(gz + (k >> 1)) * GW + gx + (k & 1)].color;
                float m = (k & 1 ? u : 1 - u) * (k >> 1 ? w : 1 - w);
                own += unCol(q) * m;
                cover += (q >> 24) / 255.0f * m;
            }
            c = mix(c, own, cover);
            c = c * (.84f + .18f * tex + .14f * tx2);
            float town = smooth(.35f, .5f, tn);
            c = mix(c, pave * 1.08f, town * (1 - smooth(5.4f - aa, 5.4f + aa, r)));
            c = mix(c, mix(V(.47f, .39f, .31f), V(.17f, .185f, .205f), smooth(.2f, .4f, tn)) * (.92f + .16f * tex), 1 - smooth(3.9f - aa, 3.9f + aa, r));
            if (lines) c = mix(c, V(.84f, .78f, .62f), .8f * town * (smooth(3.25f - aa, 3.3f, r) - smooth(3.5f, 3.55f + aa, r)));
            u8* p = &o[((size_t)j * res + i) * 3];
            p[0] = (u8)(clampf(c.x, 0, 1) * 255 + .5f);
            p[1] = (u8)(clampf(c.y, 0, 1) * 255 + .5f);
            p[2] = (u8)(clampf(c.z, 0, 1) * 255 + .5f);
        }
    return o;
}

static vec3 blockSide(vec3 c, int down) { // the side of a column, so many blocks below its top. shaders/voxel.frag does the same
    if (down < 1) return c * .92f;
    const vec3 earth = mix(V(c.x * .74f, c.y * .68f, c.z * .62f), V(.42f, .33f, .25f), .4f);
    return down < 4 ? earth : mix(earth, V(.40f, .37f, .36f), .55f);
}

// ---- glb
struct Glb {
    std::vector<u8> bin;
    std::string views, accs, meshes, mats, nodes, images, roots;
    int nView = 0, nAcc = 0, nMesh = 0, nMat = 0, nNode = 0, nImage = 0;
    u32 tris = 0;
    static void add(std::string& s, const char* f, ...) {
        char b[1024];
        va_list a;
        va_start(a, f);
        vsnprintf(b, sizeof b, f, a);
        va_end(a);
        if (!s.empty()) s += ',';
        s += b;
    }
    int view(const void* p, size_t n, int target) {
        while (bin.size() & 3) bin.push_back(0);
        add(views, target ? "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu,\"target\":%d}" : "{\"buffer\":0,\"byteOffset\":%zu,\"byteLength\":%zu}", bin.size(), n, target);
        bin.insert(bin.end(), (const u8*)p, (const u8*)p + n);
        return nView++;
    }
    int acc(int v, int type, size_t n, const char* kind, bool norm = false, const char* more = "") {
        add(accs, "{\"bufferView\":%d,\"componentType\":%d,\"count\":%zu,\"type\":\"%s\"%s%s}", v, type, n, kind, norm ? ",\"normalized\":true" : "", more);
        return nAcc++;
    }
    int positions(const std::vector<vec3>& p) {
        vec3 a = p[0], b = p[0];
        for (vec3 q : p) {
            a = V(tmin(a.x, q.x), tmin(a.y, q.y), tmin(a.z, q.z));
            b = V(tmax(b.x, q.x), tmax(b.y, q.y), tmax(b.z, q.z));
        }
        char m[256];
        snprintf(m, sizeof m, ",\"min\":[%.6g,%.6g,%.6g],\"max\":[%.6g,%.6g,%.6g]", a.x, a.y, a.z, b.x, b.y, b.z);
        return acc(view(p.data(), p.size() * 12, 34962), 5126, p.size(), "VEC3", false, m);
    }
    static float lin(float c) { return powf(clampf(c, 0, 1), 2.2f); }
    int paint(vec3 tint) {
        add(mats, "{\"name\":\"paint\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[%.4f,%.4f,%.4f,1],\"metallicFactor\":0,\"roughnessFactor\":0.9},\"doubleSided\":true}", lin(tint.x), lin(tint.y), lin(tint.z));
        return nMat++;
    }
    int glow() {
        add(mats, "{\"name\":\"light\",\"pbrMetallicRoughness\":{\"metallicFactor\":0,\"roughnessFactor\":1},\"extensions\":{\"KHR_materials_unlit\":{}},\"doubleSided\":true}");
        return nMat++;
    }
    int water() {
        add(mats, "{\"name\":\"water\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[0.6,0.72,0.75,0.6],\"metallicFactor\":0,\"roughnessFactor\":0.2},\"alphaMode\":\"BLEND\",\"doubleSided\":true}");
        return nMat++;
    }
    int sheet(vec3 c, bool glows) { // a lake, or a lake of fire
        if (glows)
            add(mats, "{\"name\":\"lava\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[%.4f,%.4f,%.4f,1],\"metallicFactor\":0,\"roughnessFactor\":1},\"extensions\":{\"KHR_materials_unlit\":{}},\"doubleSided\":true}", lin(c.x), lin(c.y), lin(c.z));
        else
            add(mats, "{\"name\":\"lake\",\"pbrMetallicRoughness\":{\"baseColorFactor\":[%.4f,%.4f,%.4f,0.75],\"metallicFactor\":0,\"roughnessFactor\":0.12},\"alphaMode\":\"BLEND\",\"doubleSided\":true}", lin(c.x), lin(c.y), lin(c.z));
        return nMat++;
    }
    int picture(const std::vector<u8>& png) {
        add(images, "{\"bufferView\":%d,\"mimeType\":\"image/png\"}", view(png.data(), png.size(), 0));
        nImage++;
        add(mats, "{\"name\":\"ground\",\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":%d},\"metallicFactor\":0,\"roughnessFactor\":1},\"doubleSided\":true}", nImage - 1);
        return nMat++;
    }
    void node(const std::string& name, int mesh, const Xf* m) {
        std::string s = "{\"name\":\"" + name + "\",\"mesh\":" + std::to_string(mesh);
        if (m) {
            char b[400];
            snprintf(b, sizeof b, ",\"matrix\":[%.6g,%.6g,%.6g,0,%.6g,%.6g,%.6g,0,%.6g,%.6g,%.6g,0,%.6g,%.6g,%.6g,1]", m->x.x, m->x.y, m->x.z, m->y.x, m->y.y, m->y.z,
                     m->z.x, m->z.y, m->z.z, m->t.x, m->t.y, m->t.z);
            s += b;
        }
        if (!nodes.empty()) nodes += ',';
        nodes += s + "}";
        if (!roots.empty()) roots += ',';
        roots += std::to_string(nNode++);
    }
    std::vector<u8> finish() {
        while (bin.size() & 3) bin.push_back(0);
        std::string j = "{\"asset\":{\"version\":\"2.0\",\"generator\":\"ggscapes\"},\"extensionsUsed\":[\"KHR_materials_unlit\"],\"scene\":0,\"scenes\":[{\"nodes\":[" + roots +
                        "]}],\"nodes\":[" + nodes + "],\"meshes\":[" + meshes + "],\"materials\":[" + mats + "],\"accessors\":[" + accs + "],\"bufferViews\":[" + views +
                        "],\"buffers\":[{\"byteLength\":" + std::to_string(bin.size()) + "}]";
        if (nImage) {
            j += ",\"images\":[" + images + "],\"textures\":[";
            for (int i = 0; i < nImage; i++) j += (i ? ",{\"source\":" : "{\"source\":") + std::to_string(i) + "}";
            j += "]";
        }
        j += "}";
        while (j.size() & 3) j += ' ';
        std::vector<u8> o;
        auto le = [&](u32 v) {
            for (int i = 0; i < 4; i++) o.push_back((u8)(v >> i * 8));
        };
        le(0x46546C67);
        le(2);
        le((u32)(12 + 8 + j.size() + 8 + bin.size()));
        le((u32)j.size());
        le(0x4E4F534A);
        o.insert(o.end(), j.begin(), j.end());
        le((u32)bin.size());
        le(0x004E4942);
        o.insert(o.end(), bin.begin(), bin.end());
        return o;
    }
};
struct Geo { // loose triangles
    std::vector<vec3> p, n;
    std::vector<u16> c;
    void tri(const vec3* q, vec3 nn, vec3 col) {
        for (int i = 0; i < 3; i++) {
            p.push_back(q[i]);
            n.push_back(nn);
            c.push_back((u16)(Glb::lin(col.x) * 65535));
            c.push_back((u16)(Glb::lin(col.y) * 65535));
            c.push_back((u16)(Glb::lin(col.z) * 65535));
            c.push_back(65535);
        }
    }
    std::string prim(Glb& g, int mat) const {
        int a = g.positions(p), b = g.acc(g.view(n.data(), n.size() * 12, 34962), 5126, n.size(), "VEC3"),
            k = g.acc(g.view(c.data(), c.size() * 2, 34962), 5123, p.size(), "VEC4", true);
        char s[256];
        snprintf(s, sizeof s, "{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"COLOR_0\":%d},\"material\":%d}", a, b, k, mat);
        return s;
    }
};

// Cut a triangle down to a convex outline seen from above.
static void clipTri(const vec3* t, const std::vector<vec3>& outline, std::vector<vec3>& out) {
    std::vector<vec3> a(t, t + 3), b;
    for (size_t e = 0; e < outline.size() && !a.empty(); e++) {
        vec3 p = outline[e], d = outline[(e + 1) % outline.size()] - p;
        auto side = [&](vec3 q) { return d.x * (q.z - p.z) - d.z * (q.x - p.x); };
        b.clear();
        for (size_t i = 0; i < a.size(); i++) {
            vec3 q = a[i], r = a[(i + 1) % a.size()];
            float s = side(q), u = side(r);
            if (s >= 0) b.push_back(q);
            if ((s >= 0) != (u >= 0)) b.push_back(mix(q, r, s / (s - u)));
        }
        a.swap(b);
    }
    for (size_t i = 2; i < a.size(); i++) {
        out.push_back(a[0]);
        out.push_back(a[i - 1]);
        out.push_back(a[i]);
    }
}

// Everything in one tile as a model file. Trees, cars, lamps, rocks and roofs stay separate, named objects that share their meshes;
// walls and ledges are merged, with every window as real geometry. Lit things are unlit white-hot materials, so an engine can find them.
static bool onRock(const TileData& d, const Part& p); // deep.h: a painting with a wall behind it
static std::vector<u8> buildGlb(const TileData& t, const Cut& cut, const Surface& surf, int wraps, float thick, float night, int groundRes, u32* tris) {
    Glb g;
    const Library& l = lib();
    bool curved = surf.shape >= 0;
    vec3 mid = curved ? V(0, 0, 0) : cut.on ? V(cut.x, t.base, cut.z) : V(TILE / 2, t.base, TILE / 2);
    int glowM = g.glow(), plainM = g.paint(V(1, 1, 1)), waterM = -1;
    Geo solid, light;
    auto place = [&](vec3 q) { return curved ? surf.point(q) : q - mid; };
    auto quad = [&](Geo& o, const vec3* q, vec3 col) {
        vec3 k[4] = { place(q[0]), place(q[1]), place(q[2]), place(q[3]) }, n = norm(cross(k[1] - k[0], k[2] - k[0]));
        vec3 a[3] = { k[0], k[1], k[2] }, b[3] = { k[0], k[2], k[3] };
        o.tri(a, n, col);
        o.tri(b, n, col);
    };
    struct Kind {
        int mesh;
        std::string name;
    };
    std::map<std::pair<int, u32>, Kind> kinds;
    std::vector<int> count(l.m.size(), 0);
    int copies = curved ? wraps : 1;
    for (int cz = 0; cz < copies; cz++)
        for (int cx = 0; cx < copies; cx++)
            for (const Part& p0 : t.parts) {
                if (!cut.has(p0.ax, p0.az, p0.ar * .8f)) continue;
                Part p = p0;
                p.p.x += cx * TILE;
                p.p.z += cz * TILE;
                Xf m = partXf(p);
                const MeshDef& d = l.m[p.mesh];
                if (d.name == "block") { // a wall, a ledge, a sign
                    vec3 hs = p.s * .5f, tint = p.mat == MAT_NEON ? p.tint * .3f : p.tint;
                    if (!t.dye.empty()) tint = dyed(t.dye.data(), t.dyeMuch, tint);
                    auto at = [&](vec3 q) { return mul(m, V(q.x / p.s.x, q.y / p.s.y, q.z / p.s.z)); };
                    for (int f = 0; f < 6; f++) {
                        int ax = f >> 1;
                        float s = f & 1 ? 1.0f : -1.0f;
                        auto on = [&](float a, float b, float lift) {
                            return ax == 0 ? V(s * (hs.x + lift), b, -s * a) : ax == 2 ? V(s * a, b, s * (hs.z + lift)) : V(a, s * (hs.y + lift), -s * b);
                        };
                        float ha = ax == 0 ? hs.z : hs.x, hb = ax == 1 ? hs.z : hs.y;
                        int cuts = curved ? tmax(1, tmin(8, (int)(ha / 4))) : 1;
                        for (int i = 0; i < cuts; i++) {
                            float a0 = -ha + 2 * ha * i / cuts, a1 = -ha + 2 * ha * (i + 1) / cuts;
                            vec3 q[4] = { at(on(a0, -hb, 0)), at(on(a1, -hb, 0)), at(on(a1, hb, 0)), at(on(a0, hb, 0)) };
                            quad(solid, q, tint);
                        }
                        if (p.mat == MAT_NEON && ax != 1 && ha > .4f) {
                            vec3 q[4] = { at(on(-ha + .25f, -hb + .35f, .03f)), at(on(ha - .25f, -hb + .35f, .03f)), at(on(ha - .25f, hb - .35f, .03f)), at(on(-ha + .25f, hb - .35f, .03f)) };
                            quad(light, q, p.tint);
                        }
                        if (p.mat != MAT_WALL || ax == 1) continue;
                        int sd = (int)p.seed, cols = tmax(1, (int)floorf((ha * 2 - 1.2f) / 2.4f)), fs = sd * 7 + (int)((ax == 0 ? s : 3 * s) + 5.0f);
                        float cw = (ha * 2 - 1.2f) / cols, slim = hash3(sd, 1, 2) >= .6f ? 1.0f : 0.0f, lx = lerpf(.14f, .04f, slim), ly = lerpf(.22f, .34f, slim),
                              hx = 1 - lerpf(.14f, .04f, slim), hy = 1 - lerpf(.20f, .16f, slim), dir = ax == 0 ? -s : s;
                        for (int j = 0; (j + 1) * 3.4f <= hs.y * 2; j++)
                            for (int i = 0; i < cols; i++) {
                                float h = hash3(i, j, fs), y0 = hs.y - (j + hy) * 3.4f, y1 = hs.y - (j + ly) * 3.4f, u0 = (i + lx) * cw - ha + .6f, u1 = (i + hx) * cw - ha + .6f;
                                bool lit = h >= .74f - .24f * night;
                                vec3 q[4] = { at(on(u0 * dir, y0, .02f)), at(on(u1 * dir, y0, .02f)), at(on(u1 * dir, y1, .02f)), at(on(u0 * dir, y1, .02f)) };
                                if (dir < 0) {
                                    std::swap(q[0], q[1]);
                                    std::swap(q[2], q[3]);
                                }
                                quad(lit ? light : solid, q, lit ? (h >= .94f ? V(.70f, .92f, .95f) : V(1, .78f, .42f)) : V(.27f, .33f, .37f) * (.75f + .45f * hash3(i, j, fs + 1)));
                            }
                    }
                    continue;
                }
                if (!d.count || p0.bound <= 0) continue;
                auto q8 = [](float c) { return (u32)(clampf(c, 0, 1.24f) * 25 + .5f); };
                u32 key = q8(p.tint.x) | q8(p.tint.y) << 8 | q8(p.tint.z) << 16;
                auto it = kinds.find({ p.mesh, key });
                if (it == kinds.end()) {
                    Geo a, b;
                    const size_t no = &p0 - t.parts.data();
                    const bool dye = !t.dye.empty() && l.m[no < t.src.size() ? t.src[no] : p.mesh].name.compare(0, 11, "grow:token/"); // those have the colors of their style
                    grow::Verts mv = grow::vertsOf(p.mesh);
                    const bool onlyPaint = p0.mat == MAT_MODEL && onRock(t, p0);
                    for (u32 i = 0; i + 2 < mv.n; i += 3) {
                        const Vtx* v = mv.p + i;
                        if (onlyPaint && (v->n[0] || v->n[1])) continue; // not the slab it is on
                        vec3 q[3], n = norm(V(v->n[0], v->n[1], v->n[2])), c = V(v->c[0], v->c[1], v->c[2]) * (1 / 255.0f);
                        for (int k = 0; k < 3; k++) q[k] = V(v[k].p[0], v[k].p[1], v[k].p[2]);
                        if (dot(cross(q[1] - q[0], q[2] - q[0]), n) < 0) std::swap(q[1], q[2]);
                        if (v->c[3] < 128) c = V(c.x * (key & 255), c.y * (key >> 8 & 255), c.z * (key >> 16)) * (1 / 25.0f); // the rest keeps its own color
                        if (dye && v->n[3] <= 64) c = dyed(t.dye.data(), t.dyeMuch, c);
                        (v->n[3] > 64 ? b : a).tri(q, n, c);
                    }
                    std::string pr;
                    if (p.mat == MAT_WATER && waterM < 0) waterM = g.water();
                    if (!a.p.empty()) pr = a.prim(g, p.mat == MAT_WATER ? waterM : plainM);
                    if (!b.p.empty()) pr += (pr.empty() ? "" : ",") + b.prim(g, glowM);
                    if (!g.meshes.empty()) g.meshes += ',';
                    std::string called = grow::label(t.src.empty() ? d.name : l.m[t.src[&p0 - t.parts.data()]].name);
                    g.meshes += "{\"name\":\"" + called + "\",\"primitives\":[" + pr + "]}";
                    Kind k = { g.nMesh++, called };
                    it = kinds.insert({ { p.mesh, key }, k }).first;
                }
                if (curved) {
                    Surface::At a = surf.at(p.p.x, p.p.z);
                    auto turn = [&](vec3 v) { return (a.x * v.x + a.n * v.y + a.z * v.z) * a.s; };
                    m.x = turn(m.x);
                    m.y = turn(m.y);
                    m.z = turn(m.z);
                }
                m.t = place(p.p);
                char nm[96];
                snprintf(nm, sizeof nm, "%s_%04d", it->second.name.c_str(), ++count[p.mesh]);
                g.node(nm, it->second.mesh, &m);
                g.tris += d.count / 3;
            }
    if (cut.on) {
        std::vector<Vtx> v;
        plinth(t, cut, thick, v);
        for (size_t i = 0; i + 2 < v.size(); i += 3) {
            vec3 q[3], n = V(v[i].n[0], v[i].n[1], v[i].n[2]) * (1 / 127.0f);
            for (int k = 0; k < 3; k++) q[k] = V(v[i + k].p[0], v[i + k].p[1], v[i + k].p[2]) - mid;
            if (dot(cross(q[1] - q[0], q[2] - q[0]), n) < 0) std::swap(q[1], q[2]);
            const vec3 c = V(v[i].c[0], v[i].c[1], v[i].c[2]) * (1 / 255.0f);
            solid.tri(q, n, t.dye.empty() ? c : dyed(t.dye.data(), t.dyeMuch, c));
        }
    }
    std::string pr;
    if (!solid.p.empty()) pr = solid.prim(g, plainM);
    if (!light.p.empty()) pr += (pr.empty() ? "" : ",") + light.prim(g, glowM);
    if (!pr.empty()) {
        if (!g.meshes.empty()) g.meshes += ',';
        g.meshes += "{\"name\":\"buildings\",\"primitives\":[" + pr + "]}";
        g.node("buildings", g.nMesh++, 0);
        g.tris += (u32)(solid.p.size() + light.p.size()) / 3;
    }
    if (!t.roof.empty()) { // of a cave, seen from inside. What lies in the rock is left out
        Geo e;
        const bool blocks = !t.roofCol.empty();
        const float B = blocks ? t.block : GCELL;
        const int n = (int)(TILE / B + .5f);
        for (int cz = 0; cz < copies; cz++)
            for (int cx = 0; cx < copies; cx++) {
                const vec3 by = V(cx * TILE, 0, cz * TILE);
                for (int z = 0; z < n; z++)
                    for (int x = 0; x < n; x++) {
                        const float X = x * B, Z = z * B;
                        if (!cut.has(X + B * .5f, Z + B * .5f, 0)) continue;
                        if (!blocks) {
                            const int k = z * GW + x, c[4] = { k, k + 1, k + GW + 1, k + GW };
                            bool any = false, hole = false;
                            for (int i : c) any = any || t.roofGpu[i].h > t.h[i], hole = hole || t.hole[i] > .5f;
                            if (!any || hole) continue;
                            const vec3 q[4] = { V(X, t.roofGpu[c[0]].h, Z) + by, V(X + B, t.roofGpu[c[1]].h, Z) + by, V(X + B, t.roofGpu[c[2]].h, Z + B) + by, V(X, t.roofGpu[c[3]].h, Z + B) + by };
                            quad(e, q, unCol(t.roofGpu[k].color));
                            continue;
                        }
                        const u32 q = t.roofCol[z * n + x];
                        if (q >> 19 == 8191 || colTop(q) < colTop(t.col[z * n + x])) continue;
                        const float y = colTop(q) * B;
                        const vec3 f[4] = { V(X, y, Z) + by, V(X + B, y, Z) + by, V(X + B, y, Z + B) + by, V(X, y, Z + B) + by };
                        quad(e, f, colColor(q));
                        for (int s = 0; s < 4; s++) {
                            const int dx = (s == 0) - (s == 1), dz = (s == 2) - (s == 3), a = x + dx, b = z + dz;
                            if (a < 0 || b < 0 || a >= n || b >= n) continue;
                            const u32 o = t.roofCol[b * n + a];
                            const float to = o >> 19 == 8191 ? y + 2 * B : colTop(o) * B;
                            if (to <= y) continue;
                            const vec3 p = V(X + (dx > 0) * B, y, Z + (dz > 0) * B) + by, w = dx ? V(0, 0, B) : V(B, 0, 0), h = V(0, to - y, 0);
                            vec3 g4[4] = { p, p + w, p + w + h, p + h };
                            if (dot(cross(g4[1] - g4[0], g4[2] - g4[0]), V((float)dx, 0, (float)dz)) < 0) std::swap(g4[1], g4[3]);
                            quad(e, g4, colColor(q) * .85f);
                        }
                    }
            }
        if (!e.p.empty()) {
            std::string ep = e.prim(g, plainM);
            Glb::add(g.meshes, "{\"name\":\"cave roof\",\"primitives\":[%s]}", ep.c_str());
            g.node("cave roof", g.nMesh++, 0);
            g.tris += (u32)e.p.size() / 3;
        }
    }
    if (!t.col.empty()) { // the ground in blocks: every side that shows, in its own color
        const float B = t.block, upw = t.hang ? -1.0f : 1.0f, edge = t.hang ? t.hi + B : t.lo - B;
        const int n = (int)(TILE / B + .5f);
        auto in = [&](int x, int z) { return x >= 0 && z >= 0 && x < n && z < n && cut.has((x + .5f) * B, (z + .5f) * B, 0); };
        for (int cz = 0; cz < copies; cz++)
            for (int cx = 0; cx < copies; cx++) {
                Geo e, w;
                auto face = [&](Geo& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 nn, vec3 col) {
                    vec3 q[4] = { a, b, c, d };
                    if (dot(cross(b - a, c - a), nn) < 0) std::swap(q[1], q[3]);
                    for (vec3& v : q) v.x += cx * TILE, v.z += cz * TILE;
                    quad(o, q, col);
                };
                for (int z = 0; z < n; z++)
                    for (int x = 0; x < n; x++) {
                        if (!in(x, z)) continue;
                        const u32 q = t.col[z * n + x];
                        const int h = colTop(q);
                        const float y = h * B, X = x * B, Z = z * B;
                        const vec3 c = colColor(q);
                        face(e, V(X, y, Z), V(X, y, Z + B), V(X + B, y, Z + B), V(X + B, y, Z), V(0, upw, 0), c);
                        if (!t.hang && t.water > y) face(w, V(X, t.water, Z), V(X, t.water, Z + B), V(X + B, t.water, Z + B), V(X + B, t.water, Z), V(0, 1, 0), V(1, 1, 1));
                        for (int s = 0; s < 4; s++) {
                            const int dx = s == 0 ? 1 : s == 1 ? -1 : 0, dz = s == 2 ? 1 : s == 3 ? -1 : 0;
                            const bool there = in(x + dx, z + dz);
                            if (!there && cut.on) continue; // the plinth has that wall
                            const float to = there ? colTop(t.col[(z + dz) * n + x + dx]) * B : edge;
                            if ((y - to) * upw <= 0) continue;
                            const vec3 a = V(X + (dx > 0) * B, 0, Z + (dz > 0) * B), b = a + (dx ? V(0, 0, B) : V(B, 0, 0));
                            static const int AT[4] = { 0, 1, 4, 1 << 20 };
                            const int deep = (int)(fabsf(y - to) / B + .5f);
                            for (int k = 0; k < 3 && AT[k] < deep; k++) {
                                const float y0 = y - upw * AT[k] * B, y1 = y - upw * tmin(deep, AT[k + 1]) * B;
                                face(e, V(a.x, y0, a.z), V(b.x, y0, b.z), V(b.x, y1, b.z), V(a.x, y1, a.z), V((float)dx, 0, (float)dz), blockSide(c, AT[k]));
                            }
                        }
                    }
                if (!e.p.empty()) {
                    std::string ep = e.prim(g, plainM);
                    Glb::add(g.meshes, "{\"name\":\"ground\",\"primitives\":[%s]}", ep.c_str());
                    g.node("ground", g.nMesh++, 0);
                    g.tris += (u32)e.p.size() / 3;
                }
                if (!w.p.empty()) {
                    std::string wp = w.prim(g, g.sheet(t.waterCol, t.glow));
                    Glb::add(g.meshes, "{\"name\":\"water\",\"primitives\":[%s]}", wp.c_str());
                    g.node("water", g.nMesh++, 0);
                    g.tris += (u32)w.p.size() / 3;
                }
            }
    } else if (!t.h.empty()) {
        float x0 = cut.on ? tmax(0.0f, cut.x - cut.half) : 0, z0 = cut.on ? tmax(0.0f, cut.z - cut.half) : 0, size = cut.on ? cut.half * 2 : TILE;
        int mat = g.picture(pngBytes(groundRes, groundRes, 3, 8, paintGround(t, x0, z0, size, groundRes).data(), groundRes * 3));
        std::vector<vec3> outline;
        for (int i = 0; cut.on && i < (cut.round ? 256 : 4); i++) {
            static const float QX[4] = { -1, 1, 1, -1 }, QZ[4] = { -1, -1, 1, 1 };
            outline.push_back(cut.round ? V(cut.x + cosf(2 * PI * i / 256) * cut.half, 0, cut.z + sinf(2 * PI * i / 256) * cut.half)
                                        : V(cut.x + QX[i] * cut.half, 0, cut.z + QZ[i] * cut.half));
        }
        for (int cz = 0; cz < copies; cz++)
            for (int cx = 0; cx < copies; cx++) {
                std::vector<vec3> flat;
                std::vector<u32> ix;
                std::map<std::pair<int, int>, u32> seen;
                auto corner = [&](int x, int z) { return V(x * GCELL, t.h[z * GW + x], z * GCELL); };
                if (!cut.on) {
                    for (int z = 0; z < GW; z++)
                        for (int x = 0; x < GW; x++) flat.push_back(corner(x, z));
                    for (int z = 0; z < GN; z++)
                        for (int x = 0; x < GN; x++) {
                            u32 a = z * GW + x;
                            u32 up[6] = { a, a + GW, a + 1, a + 1, a + GW, a + GW + 1 }, dn[6] = { a, a + 1, a + GW, a + 1, a + GW + 1, a + GW };
                            ix.insert(ix.end(), t.hang ? dn : up, (t.hang ? dn : up) + 6);
                        }
                } else {
                    for (int z = 0; z < GN; z++)
                        for (int x = 0; x < GN; x++) {
                            float mx = (x + .5f) * GCELL - cut.x, mz = (z + .5f) * GCELL - cut.z;
                            if (fabsf(mx) > cut.half + 2 || fabsf(mz) > cut.half + 2) continue;
                            vec3 a[3] = { corner(x, z), corner(x + 1, z), corner(x, z + 1) }, b[3] = { corner(x + 1, z), corner(x + 1, z + 1), corner(x, z + 1) };
                            clipTri(a, outline, flat);
                            clipTri(b, outline, flat);
                        }
                    for (u32 i = 0; i + 2 < flat.size(); i += 3) {
                        ix.push_back(i);
                        ix.push_back(t.hang ? i + 1 : i + 2);
                        ix.push_back(t.hang ? i + 2 : i + 1);
                    }
                }
                std::vector<vec3> pos, nrm;
                std::vector<float> uv;
                for (vec3 q : flat) {
                    int gx = tmin(GN, (int)(q.x / GCELL + .5f)), gz = tmin(GN, (int)(q.z / GCELL + .5f));
                    u32 pk = t.gpu.empty() ? packSn(0, 0) : t.gpu[gz * GW + gx].normal;
                    float nx = (int16_t)(pk & 65535) / 32767.0f, nz = (int16_t)(pk >> 16) / 32767.0f;
                    vec3 n = V(nx, (t.hang ? -1 : 1) * sqrtf(tmax(0.0f, 1 - nx * nx - nz * nz)), nz);
                    uv.push_back((q.x - x0) / size);
                    uv.push_back((q.z - z0) / size);
                    q.x += cx * TILE;
                    q.z += cz * TILE;
                    if (curved) {
                        Surface::At a = surf.at(q.x, q.z);
                        n = a.x * n.x + a.n * n.y + a.z * n.z;
                    }
                    pos.push_back(place(q));
                    nrm.push_back(norm(n));
                }
                if (pos.empty()) continue;
                int a = g.positions(pos), b = g.acc(g.view(nrm.data(), nrm.size() * 12, 34962), 5126, nrm.size(), "VEC3"),
                    c = g.acc(g.view(uv.data(), uv.size() * 4, 34962), 5126, pos.size(), "VEC2"), d = g.acc(g.view(ix.data(), ix.size() * 4, 34963), 5125, ix.size(), "SCALAR");
                Glb::add(g.meshes, "{\"name\":\"ground\",\"primitives\":[{\"attributes\":{\"POSITION\":%d,\"NORMAL\":%d,\"TEXCOORD_0\":%d},\"indices\":%d,\"material\":%d}]}", a, b, c, d, mat);
                g.node("ground", g.nMesh++, 0);
                g.tris += (u32)ix.size() / 3;
            }
        if (t.water > t.lo) {
            Geo w;
            if (cut.on)
                for (size_t i = 2; i < outline.size(); i++) {
                    vec3 q[3] = { place(outline[0] + V(0, t.water, 0)), place(outline[i] + V(0, t.water, 0)), place(outline[i - 1] + V(0, t.water, 0)) };
                    w.tri(q, V(0, 1, 0), V(1, 1, 1));
                }
            else { // in squares of 8 m, only where there is ground below the water
                const int S = 4;
                for (int cz = 0; cz < copies; cz++)
                    for (int cx = 0; cx < copies; cx++)
                        for (int z = 0; z < GN; z += S)
                            for (int x = 0; x < GN; x += S) {
                                bool wet = false;
                                for (int j = 0; j <= S; j++)
                                    for (int i = 0; i <= S; i++) wet = wet || t.h[(z + j) * GW + x + i] < t.water;
                                if (!wet) continue;
                                float ax = cx * TILE + x * GCELL, az = cz * TILE + z * GCELL, e = S * GCELL;
                                vec3 q[4] = { V(ax, t.water, az), V(ax, t.water, az + e), V(ax + e, t.water, az + e), V(ax + e, t.water, az) };
                                quad(w, q, V(1, 1, 1));
                            }
            }
            if (!w.p.empty()) {
                std::string wp = w.prim(g, g.sheet(t.waterCol, t.glow));
                Glb::add(g.meshes, "{\"name\":\"water\",\"primitives\":[%s]}", wp.c_str());
                g.node("water", g.nMesh++, 0);
                g.tris += (u32)w.p.size() / 3;
            }
        }
    }
    if (tris) *tris = g.tris;
    return g.finish();
}
// 16-bit heights and a mask picture (red road, green town, blue wood), with a note that says what black and white mean.
static bool saveMaps(const std::string& stem, const TileData& t) {
    std::vector<u8> a(GW * GW * 2), m(GW * GW * 3);
    float range = tmax(t.hi - t.lo, .01f);
    for (int i = 0; i < GW * GW; i++) {
        float h = t.col.empty() ? t.h[i] : t.ground((i % GW) * GCELL, (i / GW) * GCELL);
        u32 v = (u32)((h - t.lo) / range * 65535 + .5f);
        a[i * 2] = (u8)(v >> 8);
        a[i * 2 + 1] = (u8)v;
        m[i * 3] = (u8)(255 * (1 - smooth(3.4f, 4.4f, t.road[i])));
        m[i * 3 + 1] = (u8)(t.town[i] * 255);
        m[i * 3 + 2] = (u8)(t.wood[i] * 255);
    }
    char n[400];
    int k = snprintf(n, sizeof n, "height map: 257 x 257 corners, %g m apart, 512 m across. The last row and column repeat the first when it loops.\nblack = %.4f m\nwhite = %.4f m\n%s\nmasks: red road, green town, blue wood\n",
                     GCELL, t.lo, t.hi, t.hang ? "This one hangs: the ground is a ceiling, things grow down from it." : "This one stands.");
    return savePng(stem + "_height16.png", GW, GW, 1, 16, a.data(), GW * 2) && savePng(stem + "_masks.png", GW, GW, 3, 8, m.data(), GW * 3) && save_(stem + "_height.txt", n, k);
}
