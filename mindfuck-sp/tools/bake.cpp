// bake.cpp - offline sprite baker for MINDFUCK's first-person hands.
// Reads the rigged arms (binary FBX from Blender), their skin texture (PNG) and the Glock (GLB), poses the rig by hand
// for every action, software-renders each frame and writes them out as palette-indexed, run-length sprites
// (src\sprites.inc) that the game draws as 2D overlays, Delta Force / Doom style. Previews go to test_results\.
// No libraries: its own inflate, PNG reader/writer, FBX reader, glTF/JSON reader and rasterizer.
#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int64_t i64; typedef uint64_t u64;

static FILE* g_log;
static void LOG(const char* f, ...) { va_list a; va_start(a, f); vfprintf(stdout, f, a); va_end(a); printf("\n"); if (g_log) { va_start(a, f); vfprintf(g_log, f, a); va_end(a); fprintf(g_log, "\n"); } }

static bool readFile(const char* p, std::vector<u8>& out) { FILE* f = fopen(p, "rb"); if (!f) return false; fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); out.resize(n); bool ok = fread(out.data(), 1, n, f) == (size_t)n; fclose(f); return ok; }

// ---------------------------------------------------------------- inflate (after Mark Adler's puff)
struct Inflater {
    const u8* in; size_t n, pos = 0; u32 bitbuf = 0; int bitcnt = 0; std::vector<u8>* out;
    struct Huff { short count[16]; short symbol[320]; };
    int bits(int need) { u32 val = bitbuf; while (bitcnt < need) { if (pos >= n) throw 1; val |= (u32)in[pos++] << bitcnt; bitcnt += 8; } bitbuf = val >> need; bitcnt -= need; return (int)(val & ((1u << need) - 1)); }
    int decode(const Huff& h) { int code = 0, first = 0, index = 0; for (int len = 1; len < 16; len++) { code |= bits(1); int count = h.count[len]; if (code - count < first) return h.symbol[index + (code - first)]; index += count; first += count; first <<= 1; code <<= 1; } throw 2; }
    static void build(Huff& h, const short* length, int nsym) { for (int l = 0; l < 16; l++) h.count[l] = 0; for (int s = 0; s < nsym; s++) h.count[length[s]]++; short offs[16]; offs[1] = 0; for (int l = 1; l < 15; l++) offs[l + 1] = offs[l] + h.count[l]; for (int s = 0; s < nsym; s++) if (length[s]) h.symbol[offs[length[s]]++] = (short)s; }
    void codes(const Huff& lc, const Huff& dc) {
        static const short lbase[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 }, lext[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
        static const short dbase[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 }, dext[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
        for (;;) { int sym = decode(lc); if (sym < 256) out->push_back((u8)sym); else if (sym == 256) return; else { sym -= 257; if (sym >= 29) throw 3; int len = lbase[sym] + bits(lext[sym]); int ds = decode(dc); if (ds >= 30) throw 4; size_t dist = dbase[ds] + bits(dext[ds]); if (dist > out->size()) throw 5; size_t s = out->size() - dist; for (int i = 0; i < len; i++) out->push_back((*out)[s + i]); } }
    }
    void run() {
        int last; do { last = bits(1); int type = bits(2);
            if (type == 0) { bitbuf = 0; bitcnt = 0; if (pos + 4 > n) throw 6; u32 len = in[pos] | in[pos + 1] << 8; pos += 4; if (pos + len > n) throw 7; out->insert(out->end(), in + pos, in + pos + len); pos += len; }
            else if (type == 1) { static Huff lc, dc; static bool made = false; if (!made) { short l[288]; int s = 0; for (; s < 144; s++) l[s] = 8; for (; s < 256; s++) l[s] = 9; for (; s < 280; s++) l[s] = 7; for (; s < 288; s++) l[s] = 8; build(lc, l, 288); for (s = 0; s < 30; s++) l[s] = 5; build(dc, l, 30); made = true; } codes(lc, dc); }
            else if (type == 2) { static const short order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 }; int nlen = bits(5) + 257, ndist = bits(5) + 1, ncode = bits(4) + 4; short len[320] = { 0 }; for (int i = 0; i < ncode; i++) len[order[i]] = (short)bits(3); Huff lencode, lc, dc; build(lencode, len, 19);
                int idx = 0; while (idx < nlen + ndist) { int sym = decode(lencode); if (sym < 16) len[idx++] = (short)sym; else { short l = 0; int rep; if (sym == 16) { if (!idx) throw 8; l = len[idx - 1]; rep = 3 + bits(2); } else if (sym == 17) rep = 3 + bits(3); else rep = 11 + bits(7); if (idx + rep > nlen + ndist) throw 9; while (rep--) len[idx++] = l; } }
                build(lc, len, nlen); build(dc, len + nlen, ndist); codes(lc, dc); }
            else throw 10;
        } while (!last);
    }
};
static bool zinflate(const u8* d, size_t n, std::vector<u8>& out, bool zlibHeader = true) { if (zlibHeader) { if (n < 2) return false; d += 2; n -= 2; } Inflater I; I.in = d; I.n = n; I.out = &out; try { I.run(); } catch (int e) { LOG("inflate error %d", e); return false; } return true; }

// ---------------------------------------------------------------- PNG
struct Image { int w = 0, h = 0; std::vector<u8> px; /* RGBA */ u32 at(float u, float v) const { if (!w) return 0xff808080; u -= floorf(u); v -= floorf(v); int x = std::min(w - 1, (int)(u * w)), y = std::min(h - 1, (int)(v * h)); const u8* p = &px[(y * w + x) * 4]; return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; } };
static u32 be32(const u8* p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
static bool decodePNG(const u8* d, size_t n, Image& img) {
    if (n < 8 || memcmp(d, "\x89PNG", 4)) return false; size_t p = 8; int bd = 0, ct = 0, il = 0; std::vector<u8> idat, pal, trns;
    while (p + 8 <= n) { u32 len = be32(d + p); const u8* t = d + p + 4; const u8* c = d + p + 8; if (p + 12 + len > n) break;
        if (!memcmp(t, "IHDR", 4)) { img.w = be32(c); img.h = be32(c + 4); bd = c[8]; ct = c[9]; il = c[12]; }
        else if (!memcmp(t, "PLTE", 4)) pal.assign(c, c + len); else if (!memcmp(t, "tRNS", 4)) trns.assign(c, c + len);
        else if (!memcmp(t, "IDAT", 4)) idat.insert(idat.end(), c, c + len); else if (!memcmp(t, "IEND", 4)) break; p += 12 + len; }
    if (bd != 8 || il) { LOG("png: unsupported depth %d / interlace %d", bd, il); return false; }
    int ch = ct == 6 ? 4 : ct == 2 ? 3 : ct == 4 ? 2 : 1; std::vector<u8> raw; if (!zinflate(idat.data(), idat.size(), raw)) return false;
    size_t stride = (size_t)img.w * ch; if (raw.size() < (stride + 1) * img.h) { LOG("png: short data"); return false; }
    std::vector<u8> cur(stride), prev(stride, 0); img.px.resize((size_t)img.w * img.h * 4);
    for (int y = 0; y < img.h; y++) { const u8* r = &raw[y * (stride + 1)]; int f = r[0]; r++;
        for (size_t i = 0; i < stride; i++) { int a = i >= (size_t)ch ? cur[i - ch] : 0, b = prev[i], cc = i >= (size_t)ch ? prev[i - ch] : 0, x = r[i];
            if (f == 1) x += a; else if (f == 2) x += b; else if (f == 3) x += (a + b) >> 1; else if (f == 4) { int pp = a + b - cc, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - cc); x += (pa <= pb && pa <= pc) ? a : pb <= pc ? b : cc; } cur[i] = (u8)x; }
        for (int x = 0; x < img.w; x++) { u8* o = &img.px[(y * img.w + x) * 4]; const u8* s = &cur[x * ch];
            if (ch == 4) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = s[3]; } else if (ch == 3) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = 255; }
            else if (ch == 2) { o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; } else if (ct == 3) { int k = s[0]; o[0] = k * 3 + 2 < (int)pal.size() ? pal[k * 3] : 0; o[1] = k * 3 + 2 < (int)pal.size() ? pal[k * 3 + 1] : 0; o[2] = k * 3 + 2 < (int)pal.size() ? pal[k * 3 + 2] : 0; o[3] = k < (int)trns.size() ? trns[k] : 255; } else { o[0] = o[1] = o[2] = s[0]; o[3] = 255; } }
        prev = cur; }
    return true;
}
static u32 crcTab[256]; static void crcInit() { for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcTab[i] = c; } }
static u32 crc(const u8* d, size_t n, u32 c = 0xffffffffu) { for (size_t i = 0; i < n; i++) c = crcTab[(c ^ d[i]) & 255] ^ (c >> 8); return c; }
static void writePNG(const char* path, int w, int h, const u8* rgba) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgba + y * w * 4, rgba + (y + 1) * w * 4); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t p = 0; while (p < raw.size() || p == 0) { size_t len = std::min<size_t>(65535, raw.size() - p); bool last = p + len >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(len & 255); z.push_back(len >> 8); z.push_back(~len & 255); z.push_back((~len >> 8) & 255); z.insert(z.end(), raw.begin() + p, raw.begin() + p + len); p += len; if (last) break; }
    u32 a = 1, b = 0; for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; } u32 ad = b << 16 | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad);
    FILE* f = fopen(path, "wb"); if (!f) return; fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
    auto chunk = [&](const char* t, const std::vector<u8>& d) { u8 L[4] = { (u8)(d.size() >> 24), (u8)(d.size() >> 16), (u8)(d.size() >> 8), (u8)d.size() }; fwrite(L, 1, 4, f); std::vector<u8> td(t, t + 4); td.insert(td.end(), d.begin(), d.end()); fwrite(td.data(), 1, td.size(), f); u32 c = ~crc(td.data(), td.size()); u8 C[4] = { (u8)(c >> 24), (u8)(c >> 16), (u8)(c >> 8), (u8)c }; fwrite(C, 1, 4, f); };
    std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 6, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}

// ---------------------------------------------------------------- maths
struct V3 { double x, y, z; };
static V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; } static V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; } static V3 operator*(V3 a, double s) { return { a.x * s, a.y * s, a.z * s }; }
static double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static double len(V3 a) { return sqrt(dot(a, a)); } static V3 norm(V3 a) { double l = len(a); return l > 1e-12 ? a * (1 / l) : V3{ 0, 0, 0 }; }
struct M4 { double m[16]; };   // column-major: m[12..14] is the translation
static M4 ident() { M4 r = {}; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
static M4 mul(const M4& a, const M4& b) { M4 r; for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) { double s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + rr] * b.m[c * 4 + k]; r.m[c * 4 + rr] = s; } return r; }
static V3 xfp(const M4& a, V3 p) { return { a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z + a.m[12], a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z + a.m[13], a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z + a.m[14] }; }
static V3 xfv(const M4& a, V3 p) { return { a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z, a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z, a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z }; }
static M4 inverse(const M4& M) { const double* m = M.m; double inv[16];
    inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    double det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12]; M4 r; if (fabs(det) < 1e-30) return ident(); for (int i = 0; i < 16; i++) r.m[i] = inv[i] / det; return r; }
static M4 axisAngle(V3 ax, double a) { ax = norm(ax); double c = cos(a), s = sin(a), t = 1 - c, x = ax.x, y = ax.y, z = ax.z; M4 r = ident();
    r.m[0] = t * x * x + c; r.m[1] = t * x * y + s * z; r.m[2] = t * x * z - s * y; r.m[4] = t * x * y - s * z; r.m[5] = t * y * y + c; r.m[6] = t * y * z + s * x; r.m[8] = t * x * z + s * y; r.m[9] = t * y * z - s * x; r.m[10] = t * z * z + c; return r; }
static M4 trans(V3 t) { M4 r = ident(); r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
static M4 scale(double s) { M4 r = ident(); r.m[0] = r.m[5] = r.m[10] = s; return r; }
static M4 quatM(double x, double y, double z, double w) { M4 r = ident(); r.m[0] = 1 - 2 * (y * y + z * z); r.m[1] = 2 * (x * y + z * w); r.m[2] = 2 * (x * z - y * w); r.m[4] = 2 * (x * y - z * w); r.m[5] = 1 - 2 * (x * x + z * z); r.m[6] = 2 * (y * z + x * w); r.m[8] = 2 * (x * z + y * w); r.m[9] = 2 * (y * z - x * w); r.m[10] = 1 - 2 * (x * x + y * y); return r; }

// ---------------------------------------------------------------- FBX (binary)
struct FProp { char t; i64 i = 0; double d = 0; std::string s; std::vector<double> ad; std::vector<i64> ai; };
struct FNode { std::string name; std::vector<FProp> props; std::vector<FNode> kids; const FNode* kid(const char* n) const { for (auto& k : kids) if (k.name == n) return &k; return nullptr; } };
struct FbxReader {
    const u8* d; size_t n; u32 ver; bool big;
    u64 rd(size_t& p, int sz) { u64 v = 0; for (int i = 0; i < sz; i++) v |= (u64)d[p + i] << (8 * i); p += sz; return v; }
    bool readArray(size_t& p, char t, FProp& pr) { u32 cnt = (u32)rd(p, 4), enc = (u32)rd(p, 4), clen = (u32)rd(p, 4); int es = (t == 'd' || t == 'l') ? 8 : (t == 'b' ? 1 : 4); std::vector<u8> buf;
        if (enc == 1) { if (!zinflate(d + p, clen, buf)) return false; } else buf.assign(d + p, d + p + clen); p += clen; if (buf.size() < (size_t)cnt * es) return false;
        for (u32 i = 0; i < cnt; i++) { const u8* e = &buf[i * es];
            if (t == 'd') { double v; memcpy(&v, e, 8); pr.ad.push_back(v); } else if (t == 'f') { float v; memcpy(&v, e, 4); pr.ad.push_back(v); }
            else if (t == 'l') { i64 v; memcpy(&v, e, 8); pr.ai.push_back(v); } else if (t == 'i') { int32_t v; memcpy(&v, e, 4); pr.ai.push_back(v); } else pr.ai.push_back(e[0]); }
        return true; }
    bool node(size_t& p, FNode& out, bool& isNull) {
        int os = big ? 8 : 4; size_t start = p; u64 end = rd(p, os), np = rd(p, os); rd(p, os); u8 nl = d[p++];
        if (end == 0) { isNull = true; (void)start; return true; } isNull = false; out.name.assign((const char*)d + p, nl); p += nl;
        for (u64 i = 0; i < np; i++) { FProp pr; pr.t = (char)d[p++];
            switch (pr.t) { case 'Y': pr.i = (int16_t)rd(p, 2); break; case 'C': pr.i = d[p++]; break; case 'I': pr.i = (int32_t)rd(p, 4); break; case 'L': pr.i = (i64)rd(p, 8); break;
                case 'F': { u32 v = (u32)rd(p, 4); float f; memcpy(&f, &v, 4); pr.d = f; break; } case 'D': { u64 v = rd(p, 8); memcpy(&pr.d, &v, 8); break; }
                case 'S': case 'R': { u32 l = (u32)rd(p, 4); pr.s.assign((const char*)d + p, l); p += l; break; }
                case 'f': case 'd': case 'l': case 'i': case 'b': if (!readArray(p, pr.t, pr)) return false; break; default: LOG("fbx: bad prop type %c", pr.t); return false; }
            out.props.push_back(pr); }
        while (p < end) { FNode k; bool nul; if (!node(p, k, nul)) return false; if (nul) break; out.kids.push_back(std::move(k)); }
        p = (size_t)end; return true; }
    bool parse(const std::vector<u8>& f, FNode& root) { d = f.data(); n = f.size(); if (n < 27 || memcmp(d, "Kaydara FBX Binary", 18)) return false; ver = d[23] | d[24] << 8 | d[25] << 16 | d[26] << 24; big = ver >= 7500; size_t p = 27;
        while (p + 13 < n) { FNode k; bool nul; if (!node(p, k, nul)) return false; if (nul) break; root.kids.push_back(std::move(k)); } return true; }
};
static std::string objName(const std::string& s) { size_t z = s.find('\0'); return z == std::string::npos ? s : s.substr(0, z); }

struct Bone { std::string name; i64 id = 0; int parent = -1; M4 bind, local, pose; bool hasBind = false; };
struct SkinVert { int b[4] = { 0, 0, 0, 0 }; float w[4] = { 0, 0, 0, 0 }; };
struct Mesh {   // triangles with per-corner uv, positions indexed into pos
    std::vector<V3> pos, cur; std::vector<SkinVert> skin; std::vector<int> tri; std::vector<float> uv; std::vector<M4> clXf; const Image* tex = nullptr; u32 color = 0xff808080; M4 bindXf = ident(); bool skinned = false, flipV = false; std::string name; int nodeTag = 0;
};

struct Rig { std::vector<Bone> bones; std::vector<Mesh> meshes; std::map<i64, int> boneById;
    int find(const char* n) const { for (size_t i = 0; i < bones.size(); i++) if (bones[i].name == n) return (int)i; return -1; } };

static bool loadFBX(const char* path, Rig& rig, const Image* tex) {
    std::vector<u8> f; if (!readFile(path, f)) { LOG("can't read %s", path); return false; }
    FNode root; FbxReader R; if (!R.parse(f, root)) { LOG("fbx parse failed"); return false; } LOG("fbx version %u, %d top nodes", R.ver, (int)root.kids.size());
    const FNode* objs = root.kid("Objects"); const FNode* conns = root.kid("Connections"); if (!objs || !conns) return false;
    std::map<i64, const FNode*> byId; for (auto& o : objs->kids) if (!o.props.empty()) byId[o.props[0].i] = &o;
    std::multimap<i64, i64> parentsOf; for (auto& c : conns->kids) if (c.props.size() >= 3 && c.props[0].s == "OO") parentsOf.insert({ c.props[1].i, c.props[2].i });
    auto childrenOf = [&](i64 id) { std::vector<i64> r; for (auto& kv : parentsOf) if (kv.second == id) r.push_back(kv.first); return r; };
    for (auto& o : objs->kids) if (o.name == "Model" && o.props.size() >= 3) { std::string info; if (auto p70 = o.kid("Properties70")) for (auto& P : p70->kids) if (P.props.size() >= 7 && (P.props[0].s.find("Lcl") == 0 || P.props[0].s.find("PreRot") == 0)) { char b[160]; snprintf(b, sizeof b, " %s(%.2f %.2f %.2f)", P.props[0].s.c_str(), P.props[4].d, P.props[5].d, P.props[6].d); info += b; }
        if (o.props[2].s != "LimbNode" || objName(o.props[1].s).find("clavicle") == 0) LOG("model %s [%s]%s", objName(o.props[1].s).c_str(), o.props[2].s.c_str(), info.c_str()); }
    // bones: every LimbNode model
    for (auto& o : objs->kids) if (o.name == "Model" && o.props.size() >= 3 && o.props[2].s == "LimbNode") { Bone b; b.id = o.props[0].i; b.name = objName(o.props[1].s); b.bind = ident(); rig.boneById[b.id] = (int)rig.bones.size(); rig.bones.push_back(b); }
    for (auto& b : rig.bones) { auto r = parentsOf.equal_range(b.id); for (auto it = r.first; it != r.second; ++it) { auto f2 = rig.boneById.find(it->second); if (f2 != rig.boneById.end()) b.parent = f2->second; } }
    // bind matrices from the clusters (and the bind pose for bones without one)
    for (auto& o : objs->kids) if (o.name == "Pose") for (auto& pn : o.kids) if (pn.name == "PoseNode") { const FNode* nd = pn.kid("Node"); const FNode* mx = pn.kid("Matrix"); if (!nd || !mx || mx->props.empty() || mx->props[0].ad.size() != 16) continue;
        auto it = rig.boneById.find(nd->props[0].i); if (it != rig.boneById.end() && !rig.bones[it->second].hasBind) { memcpy(rig.bones[it->second].bind.m, mx->props[0].ad.data(), 128); rig.bones[it->second].hasBind = true; } }
    for (auto& o : objs->kids) if (o.name == "Deformer" && o.props.size() >= 3 && o.props[2].s == "Cluster") { const FNode* tl = o.kid("TransformLink"); if (!tl) continue;
        for (i64 c : childrenOf(o.props[0].i)) { auto it = rig.boneById.find(c); if (it != rig.boneById.end()) { memcpy(rig.bones[it->second].bind.m, tl->props[0].ad.data(), 128); rig.bones[it->second].hasBind = true; } } }
    // meshes
    for (auto& o : objs->kids) if (o.name == "Geometry" && o.props.size() >= 3 && o.props[2].s == "Mesh") {
        const FNode* vn = o.kid("Vertices"); const FNode* pi = o.kid("PolygonVertexIndex"); if (!vn || !pi) continue; Mesh m; m.name = objName(o.props[1].s); m.tex = tex; m.flipV = true;
        const auto& V = vn->props[0].ad; for (size_t i = 0; i + 2 < V.size(); i += 3) m.pos.push_back({ V[i], V[i + 1], V[i + 2] });
        const auto& P = pi->props[0].ai; const FNode* luv = o.kid("LayerElementUV"); std::vector<double> UV; std::vector<i64> UVI; std::string map, ref;
        if (luv) { if (auto k = luv->kid("UV")) UV = k->props[0].ad; if (auto k = luv->kid("UVIndex")) UVI = k->props[0].ai; if (auto k = luv->kid("MappingInformationType")) map = k->props[0].s; if (auto k = luv->kid("ReferenceInformationType")) ref = k->props[0].s; }
        auto uvOf = [&](size_t corner, int vtx, float& u, float& v) { u = v = 0; i64 idx = map == "ByControlPoint" ? vtx : (i64)corner; if (ref == "IndexToDirect" && idx < (i64)UVI.size()) idx = UVI[idx]; if (idx >= 0 && (size_t)(idx * 2 + 1) < UV.size()) { u = (float)UV[idx * 2]; v = (float)UV[idx * 2 + 1]; } };
        size_t start = 0; for (size_t c = 0; c < P.size(); c++) { if (P[c] >= 0) continue; size_t endc = c; // polygon [start..endc]
            for (size_t k = start + 1; k + 1 <= endc; k++) { size_t cs[3] = { start, k, k + 1 }; for (size_t q : cs) { int vi = (int)(P[q] < 0 ? ~P[q] : P[q]); float u, v; uvOf(q, vi, u, v); m.tri.push_back(vi); m.uv.push_back(u); m.uv.push_back(v); } }
            start = c + 1; }
        m.skin.resize(m.pos.size());
        // skin: Geometry <- Skin <- Clusters <- bones
        for (i64 sk : childrenOf(o.props[0].i)) { auto so = byId.find(sk); if (so == byId.end() || so->second->name != "Deformer") continue;
            for (i64 cl : childrenOf(sk)) { auto co = byId.find(cl); if (co == byId.end()) continue; const FNode* C = co->second; int bone = -1; for (i64 bc : childrenOf(cl)) { auto it = rig.boneById.find(bc); if (it != rig.boneById.end()) bone = it->second; } if (bone < 0) continue;
                // Blender writes Transform = inverse(bone at bind) * mesh, so a vertex goes  bone_now * Transform * v
                if (m.clXf.empty()) m.clXf.assign(rig.bones.size(), ident()); if (auto t = C->kid("Transform")) memcpy(m.clXf[bone].m, t->props[0].ad.data(), 128); m.skinned = true;
                const FNode* ix = C->kid("Indexes"); const FNode* wt = C->kid("Weights"); if (!ix || !wt) continue;
                for (size_t q = 0; q < ix->props[0].ai.size(); q++) { int vi = (int)ix->props[0].ai[q]; float w = (float)wt->props[0].ad[q]; if (vi < 0 || vi >= (int)m.skin.size()) continue; SkinVert& s = m.skin[vi]; int lo = 0; for (int j = 1; j < 4; j++) if (s.w[j] < s.w[lo]) lo = j; if (w > s.w[lo]) { s.w[lo] = w; s.b[lo] = bone; } } } }
        LOG("fbx mesh '%s': %d verts, %d tris, uv %s/%s, skinned %d", m.name.c_str(), (int)m.pos.size(), (int)m.tri.size() / 3, map.c_str(), ref.c_str(), (int)m.skinned);
        rig.meshes.push_back(std::move(m)); }
    for (auto& b : rig.bones) { M4 pb = b.parent >= 0 ? rig.bones[b.parent].bind : ident(); b.local = mul(inverse(pb), b.bind); b.pose = b.bind; }
    return true;
}

// ---------------------------------------------------------------- JSON + glTF (GLB)
struct J { enum T { NUL, NUM, STR, ARR, OBJ, BOOL } t = NUL; double n = 0; std::string s; std::vector<J> a; std::vector<std::pair<std::string, J>> o;
    const J& operator[](const char* k) const { static J nul; for (auto& kv : o) if (kv.first == k) return kv.second; return nul; } const J& operator[](size_t i) const { static J nul; return i < a.size() ? a[i] : nul; } const J& operator[](int i) const { return (*this)[(size_t)(i < 0 ? 1u << 30 : i)]; }
    double num(double def = 0) const { return t == NUM ? n : def; } bool has() const { return t != NUL; } };
struct JP { const char* p; const char* e; void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
    std::string str() { std::string r; p++; while (p < e && *p != '"') { if (*p == '\\') { p++; char c = *p++; if (c == 'n') r += '\n'; else if (c == 'u') { p += 4; r += '?'; } else r += c; } else r += *p++; } p++; return r; }
    J val() { ws(); J v; if (p >= e) return v; char c = *p;
        if (c == '{') { v.t = J::OBJ; p++; ws(); if (*p == '}') { p++; return v; } for (;;) { ws(); std::string k = str(); ws(); p++; J x = val(); v.o.push_back({ k, x }); ws(); if (*p == ',') { p++; continue; } p++; break; } }
        else if (c == '[') { v.t = J::ARR; p++; ws(); if (*p == ']') { p++; return v; } for (;;) { v.a.push_back(val()); ws(); if (*p == ',') { p++; continue; } p++; break; } }
        else if (c == '"') { v.t = J::STR; v.s = str(); } else if (c == 't') { v.t = J::BOOL; v.n = 1; p += 4; } else if (c == 'f') { v.t = J::BOOL; p += 5; } else if (c == 'n') p += 4;
        else { v.t = J::NUM; char* q; v.n = strtod(p, &q); p = q; } return v; } };

static std::vector<Image> g_glbImages;
static bool loadGLB(const char* path, Rig& rig) {
    std::vector<u8> f; if (!readFile(path, f) || f.size() < 20 || memcmp(f.data(), "glTF", 4)) { LOG("can't read glb %s", path); return false; }
    u32 jl; memcpy(&jl, &f[12], 4); JP jp{ (const char*)&f[20], (const char*)&f[20] + jl }; J g = jp.val(); size_t bo = 20 + jl; const u8* bin = nullptr; if (bo + 8 <= f.size()) bin = &f[bo + 8];
    auto view = [&](int vi, size_t& off, size_t& stride) -> const u8* { const J& bv = g["bufferViews"][vi]; off = (size_t)bv["byteOffset"].num(); stride = (size_t)bv["byteStride"].num(); return bin + off; };
    auto acc = [&](int ai, std::vector<double>& out, int& comps) { const J& a = g["accessors"][ai]; std::string ty = a["type"].s; comps = ty == "SCALAR" ? 1 : ty == "VEC2" ? 2 : ty == "VEC3" ? 3 : ty == "VEC4" ? 4 : 16; int ct = (int)a["componentType"].num(); size_t cnt = (size_t)a["count"].num();
        size_t off, stride; const u8* b = view((int)a["bufferView"].num(), off, stride) + (size_t)a["byteOffset"].num(); int cs = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : 1; if (!stride) stride = cs * comps; bool nrm = a["normalized"].t == J::BOOL && a["normalized"].n;
        out.resize(cnt * comps); for (size_t i = 0; i < cnt; i++) for (int c = 0; c < comps; c++) { const u8* e = b + i * stride + c * cs; double v = 0;
            if (ct == 5126) { float x; memcpy(&x, e, 4); v = x; } else if (ct == 5125) { u32 x; memcpy(&x, e, 4); v = x; } else if (ct == 5123) { u16 x; memcpy(&x, e, 2); v = nrm ? x / 65535.0 : x; } else if (ct == 5122) { int16_t x; memcpy(&x, e, 2); v = nrm ? std::max(-1.0, x / 32767.0) : x; } else if (ct == 5121) v = nrm ? e[0] / 255.0 : e[0]; else { v = nrm ? std::max(-1.0, (int8_t)e[0] / 127.0) : (int8_t)e[0]; } out[i * comps + c] = v; } };
    for (size_t i = 0; i < g["images"].a.size(); i++) { const J& im = g["images"][i]; Image I; LOG("glb image %d: %s %s", (int)i, im["mimeType"].s.c_str(), im["name"].s.c_str());
        if (im["bufferView"].has() && im["mimeType"].s == "image/png") { const J& bv = g["bufferViews"][(int)im["bufferView"].num()]; decodePNG(bin + (size_t)bv["byteOffset"].num(), (size_t)bv["byteLength"].num(), I); }
        if (I.w) { char p[128]; snprintf(p, sizeof p, "test_results\\bake_glbtex%d.png", (int)i); std::vector<u8> sm; int sw = std::min(I.w, 256), sh = std::min(I.h, 256); sm.resize(sw * sh * 4); for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) memcpy(&sm[(y * sw + x) * 4], &I.px[((y * I.h / sh) * I.w + x * I.w / sw) * 4], 4); writePNG(p, sw, sh, sm.data()); }
        g_glbImages.push_back(I); }
    for (size_t i = 0; i < g["materials"].a.size(); i++) { const J& mt = g["materials"][i]; const J& pbr = mt["pbrMetallicRoughness"]; LOG("material %d %s: base tex %d (src %d), mr tex %d, normal %d", (int)i, mt["name"].s.c_str(), (int)pbr["baseColorTexture"]["index"].num(-1), pbr["baseColorTexture"].has() ? (int)g["textures"][(int)pbr["baseColorTexture"]["index"].num()]["source"].num(-1) : -1, (int)pbr["metallicRoughnessTexture"]["index"].num(-1), (int)mt["normalTexture"]["index"].num(-1)); }
    int base = (int)rig.meshes.size();
    struct Walk { static void go(const J& g, int ni, M4 parent, Rig& rig, decltype(acc)& acc, int depth) {
        const J& nd = g["nodes"][ni]; M4 L = ident();
        if (nd["matrix"].has()) { for (int i = 0; i < 16; i++) L.m[i] = nd["matrix"][i].num(); }
        else { M4 T = ident(), Rr = ident(), S = ident(); if (nd["translation"].has()) T = trans({ nd["translation"][0].num(), nd["translation"][1].num(), nd["translation"][2].num() }); if (nd["rotation"].has()) Rr = quatM(nd["rotation"][0].num(), nd["rotation"][1].num(), nd["rotation"][2].num(), nd["rotation"][3].num(1));
            if (nd["scale"].has()) { S.m[0] = nd["scale"][0].num(1); S.m[5] = nd["scale"][1].num(1); S.m[10] = nd["scale"][2].num(1); } L = mul(T, mul(Rr, S)); }
        M4 W = mul(parent, L); LOG("glb node %d '%s'%s depth %d", ni, nd["name"].s.c_str(), nd["mesh"].has() ? " (mesh)" : "", depth);
        if (nd["mesh"].has()) { const J& me = g["meshes"][(int)nd["mesh"].num()];
            for (auto& pr : me["primitives"].a) { Mesh m; m.name = nd["name"].s; m.nodeTag = ni; std::vector<double> P, T, I; int c;
                acc((int)pr["attributes"]["POSITION"].num(), P, c); for (size_t i = 0; i + 2 < P.size(); i += 3) m.pos.push_back(xfp(W, { P[i], P[i + 1], P[i + 2] }));
                bool hasUV = pr["attributes"]["TEXCOORD_0"].has(); if (hasUV) acc((int)pr["attributes"]["TEXCOORD_0"].num(), T, c);
                if (pr["indices"].has()) acc((int)pr["indices"].num(), I, c); else for (size_t i = 0; i < m.pos.size(); i++) I.push_back((double)i);
                for (double ix : I) { int vi = (int)ix; m.tri.push_back(vi); m.uv.push_back(hasUV ? (float)T[vi * 2] : 0); m.uv.push_back(hasUV ? (float)T[vi * 2 + 1] : 0); }
                if (pr["material"].has()) { const J& mat = g["materials"][(int)pr["material"].num()]; const J& pbr = mat["pbrMetallicRoughness"]; if (pbr["baseColorFactor"].has()) { auto cf = [&](int k) { return (u32)std::min(255.0, pbr["baseColorFactor"][k].num(1) * 255); }; m.color = 0xff000000 | cf(0) | cf(1) << 8 | cf(2) << 16; }
                    if (pbr["baseColorTexture"].has()) { int ti = (int)pbr["baseColorTexture"]["index"].num(); int src = (int)g["textures"][ti]["source"].num(); if (src < (int)g_glbImages.size() && g_glbImages[src].w) m.tex = &g_glbImages[src]; }
                    LOG("  material '%s' colour %08x tex %d", mat["name"].s.c_str(), m.color, m.tex ? 1 : 0); }
                m.skin.resize(m.pos.size()); LOG("  primitive: %d verts %d tris", (int)m.pos.size(), (int)m.tri.size() / 3); rig.meshes.push_back(std::move(m)); } }
        for (auto& ch : nd["children"].a) go(g, (int)ch.num(), W, rig, acc, depth + 1); } };
    const J& sc = g["scenes"][(int)g["scene"].num()]; for (auto& r : sc["nodes"].a) Walk::go(g, (int)r.num(), ident(), rig, acc, 0);
    LOG("glb: %d primitives", (int)rig.meshes.size() - base); return true;
}

// ---------------------------------------------------------------- posing + raster
static void skinMesh(const Rig& rig, Mesh& m) {
    m.cur.resize(m.pos.size());
    if (!m.skinned) { m.cur = m.pos; return; }
    std::vector<M4> K(rig.bones.size()); for (size_t i = 0; i < rig.bones.size(); i++) K[i] = mul(rig.bones[i].pose, m.clXf[i]);
    for (size_t i = 0; i < m.pos.size(); i++) { const SkinVert& s = m.skin[i]; double ws = s.w[0] + s.w[1] + s.w[2] + s.w[3]; if (ws <= 0) { m.cur[i] = xfp(K[0], m.pos[i]); continue; }
        V3 r = { 0, 0, 0 }; for (int j = 0; j < 4; j++) if (s.w[j] > 0) r = r + xfp(K[s.b[j]], m.pos[i]) * (s.w[j] / ws); m.cur[i] = r; }
}

struct Cam { V3 eye, fwd, right, up; double fov = 60, orthoH = 0, pcx = .5, pcy = .5; };   // pcx/pcy: where the view axis lands, as a fraction of the image
struct Raster { int W, H; std::vector<u32> col; std::vector<float> z;
    void clear() { col.assign(W * H, 0); z.assign(W * H, 1e30f); }
    void draw(const Mesh& m, const Cam& c, V3 light, const M4* xf = nullptr) {
        size_t nv = m.cur.size(); std::vector<V3> P(nv); std::vector<V3> N(nv, V3{ 0, 0, 0 }); std::vector<V3> Wp(nv);
        for (size_t i = 0; i < nv; i++) Wp[i] = xf ? xfp(*xf, m.cur[i]) : m.cur[i];
        for (size_t t = 0; t + 2 < m.tri.size(); t += 3) { V3 a = Wp[m.tri[t]], b = Wp[m.tri[t + 1]], cc = Wp[m.tri[t + 2]]; V3 fn = cross(b - a, cc - a); for (int k = 0; k < 3; k++) N[m.tri[t + k]] = N[m.tri[t + k]] + fn; }
        double ty = tan(c.fov * 3.14159265 / 360);
        for (size_t i = 0; i < nv; i++) { V3 d = Wp[i] - c.eye; double zc = dot(d, c.fwd), xc = dot(d, c.right), yc = dot(d, c.up);
            if (c.orthoH > 0) P[i] = { W_ * .5 + xc / c.orthoH * H * .5, H * .5 - yc / c.orthoH * H * .5, zc }; else P[i] = { W_ * c.pcx + xc / (zc * ty) * H * .5, H * c.pcy - yc / (zc * ty) * H * .5, zc }; }
        for (size_t t = 0; t + 2 < m.tri.size(); t += 3) { int ia = m.tri[t], ib = m.tri[t + 1], ic = m.tri[t + 2]; V3 a = P[ia], b = P[ib], cc = P[ic]; if (a.z < .01 || b.z < .01 || cc.z < .01) continue;
            double area = (b.x - a.x) * (cc.y - a.y) - (b.y - a.y) * (cc.x - a.x); if (fabs(area) < 1e-9) continue;
            int x0 = std::max(0, (int)floor(std::min({ a.x, b.x, cc.x }))), x1 = std::min(W - 1, (int)ceil(std::max({ a.x, b.x, cc.x }))), y0 = std::max(0, (int)floor(std::min({ a.y, b.y, cc.y }))), y1 = std::min(H - 1, (int)ceil(std::max({ a.y, b.y, cc.y })));
            const float* uv = &m.uv[t * 2]; V3 na = norm(N[ia]), nb = norm(N[ib]), nc = norm(N[ic]);
            for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { double px = x + .5, py = y + .5;
                double w0 = ((b.x - px) * (cc.y - py) - (b.y - py) * (cc.x - px)) / area, w1 = ((cc.x - px) * (a.y - py) - (cc.y - py) * (a.x - px)) / area, w2 = 1 - w0 - w1; if (w0 < 0 || w1 < 0 || w2 < 0) continue;
                double iz = c.orthoH > 0 ? 1 : w0 / a.z + w1 / b.z + w2 / cc.z; double zz = c.orthoH > 0 ? w0 * a.z + w1 * b.z + w2 * cc.z : 1 / iz; if (zz >= z[y * W + x]) continue;
                double q0 = c.orthoH > 0 ? w0 : w0 / a.z * zz, q1 = c.orthoH > 0 ? w1 : w1 / b.z * zz, q2 = 1 - q0 - q1;
                float u = (float)(q0 * uv[0] + q1 * uv[2] + q2 * uv[4]), v = (float)(q0 * uv[1] + q1 * uv[3] + q2 * uv[5]); u32 tc = m.tex ? m.tex->at(u, m.flipV ? 1 - v : v) : m.color; if (m.tex && (tc >> 24) < 100) continue;
                V3 n = norm(na * q0 + nb * q1 + nc * q2); if (dot(n, c.fwd) > 0) n = n * -1; double l = .38 + .75 * std::max(0.0, -dot(n, light));
                int r = std::min(255, (int)((tc & 255) * l)), gg = std::min(255, (int)((tc >> 8 & 255) * l)), bb = std::min(255, (int)((tc >> 16 & 255) * l));
                z[y * W + x] = (float)zz; col[y * W + x] = 0xff000000 | r | gg << 8 | bb << 16; } } }
    int W_ = 0;
};

static void bounds(const Rig& rig, V3& lo, V3& hi) { lo = { 1e30, 1e30, 1e30 }; hi = { -1e30, -1e30, -1e30 }; for (auto& m : rig.meshes) for (auto& p : m.cur) { lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) }; hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) }; } }
static void preview3(const char* path, Rig& rig) {   // front / side / top orthographic views, side by side
    for (auto& m : rig.meshes) skinMesh(rig, m); V3 lo, hi; bounds(rig, lo, hi); V3 c = (lo + hi) * .5; double ext = std::max({ hi.x - lo.x, hi.y - lo.y, hi.z - lo.z }) * .6;
    LOG("bounds (%.3f %.3f %.3f) .. (%.3f %.3f %.3f)", lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    const int S = 320; std::vector<u8> out(S * 3 * S * 4, 0);
    Cam cams[3] = { { c + V3{ 0, 0, ext * 4 }, { 0, 0, -1 }, { 1, 0, 0 }, { 0, 1, 0 } }, { c + V3{ ext * 4, 0, 0 }, { -1, 0, 0 }, { 0, 0, -1 }, { 0, 1, 0 } }, { c + V3{ 0, ext * 4, 0 }, { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } } };
    for (int v = 0; v < 3; v++) { Raster R; R.W = R.W_ = S; R.H = S; R.clear(); cams[v].orthoH = ext; for (auto& m : rig.meshes) R.draw(m, cams[v], norm(V3{ -.3, -.6, -.7 }));
        for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { u32 p = R.col[y * S + x]; u8* o = &out[(y * S * 3 + v * S + x) * 4]; if (!p) { o[0] = o[1] = o[2] = 40 + 10 * ((x / 16 + y / 16) & 1); o[3] = 255; } else { o[0] = p & 255; o[1] = p >> 8 & 255; o[2] = p >> 16 & 255; o[3] = 255; } } }
    writePNG(path, S * 3, S, out.data());
}

// ---------------------------------------------------------------- the first-person rig
// Arm space: Y up, the body faces +Z, the character's right hand is at -X. ~900 units to the metre.
static const double U = 900;
static const V3 EYE = { 0, 280, 108 }, CR = { -1, 0, 0 }, CU = { 0, 1, 0 }, CF = { 0, 0, 1 };   // camera right / up / forward in arm space
static V3 camP(V3 c) { return EYE + CR * (c.x * U) + CU * (c.y * U) + CF * (c.z * U); }        // camera-space metres -> arm space
static V3 camD(V3 c) { return norm(CR * c.x + CU * c.y + CF * c.z); }
static M4 frame(V3 a, V3 b) { a = norm(a); V3 c = norm(cross(a, b)); b = cross(c, a); M4 r = ident(); r.m[0] = a.x; r.m[1] = a.y; r.m[2] = a.z; r.m[4] = b.x; r.m[5] = b.y; r.m[6] = b.z; r.m[8] = c.x; r.m[9] = c.y; r.m[10] = c.z; return r; }   // orthonormal basis, a first
static M4 transpose3(M4 a) { M4 r = ident(); for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) r.m[i * 4 + j] = a.m[j * 4 + i]; return r; }
static M4 rotBetween(V3 a0, V3 b0, V3 a1, V3 b1) { return mul(frame(a1, b1), transpose3(frame(a0, b0))); }   // rotation taking frame (a0,b0) onto (a1,b1)
static V3 head(const M4& m) { return { m.m[12], m.m[13], m.m[14] }; }
static M4 aboutHead(const M4& bind, V3 newHead, const M4& R) { return mul(trans(newHead), mul(R, mul(trans(head(bind) * -1), bind))); }

static double THUMB_A = 1, THUMB_B = -1;
struct Side { int clav, up, low, hand, fing[5][3]; };   // fingers: index middle ring pinky thumb
struct HandPose {
    bool use = false; V3 wrist, dir, palm; double elbowOut = 1;   // world targets: wrist position, hand direction (wrist->knuckles), palm normal
    double curl[5] = { 0, 0, 0, 0, 0 }; double spread = 0;            // radians per joint (index middle ring pinky thumb)
};
struct ArmRig {
    Rig r; Side S[2]; V3 handDirB[2], handPalmB[2], acrossB[2];
    void init() {
        const char* fn[5] = { "index", "middle", "ring", "pinky", "thumb" };
        for (int s = 0; s < 2; s++) { const char* sx = s ? "_r" : "_l"; char b[64];
            snprintf(b, 64, "clavicle%s", sx); S[s].clav = r.find(b); snprintf(b, 64, "upperarm%s", sx); S[s].up = r.find(b); snprintf(b, 64, "lowerarm%s", sx); S[s].low = r.find(b); snprintf(b, 64, "hand%s", sx); S[s].hand = r.find(b);
            for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) { snprintf(b, 64, "%s_0%d%s", fn[f], j + 1, sx); S[s].fing[f][j] = r.find(b); }
            V3 h = head(r.bones[S[s].hand].bind), mid = head(r.bones[S[s].fing[1][0]].bind), ix = head(r.bones[S[s].fing[0][0]].bind), pk = head(r.bones[S[s].fing[3][0]].bind);
            handDirB[s] = norm(mid - h); acrossB[s] = norm(ix - pk); V3 pn = norm(cross(acrossB[s], handDirB[s])); if (s == 0) pn = pn * -1; handPalmB[s] = pn; }
    }
    // the palm normal convention gets checked against a picture: see the README of this tool at the bottom of main()
    void pose(const HandPose hp[2]) {
        for (auto& b : r.bones) b.pose = b.bind;
        std::vector<bool> fixedB(r.bones.size(), false);
        for (int s = 0; s < 2; s++) { const Side& sd = S[s]; if (!hp[s].use) continue; const HandPose& p = hp[s];
            const M4 &Bu = r.bones[sd.up].bind, &Bl = r.bones[sd.low].bind, &Bh = r.bones[sd.hand].bind; V3 Sh = head(Bu), Eb = head(Bl), Wb = head(Bh);
            double a = len(Eb - Sh), bl = len(Wb - Eb); V3 W = p.wrist, d = W - Sh; double dl = std::min(len(d), (a + bl) * .999); V3 dh = norm(d);
            V3 pole = norm(V3{ s ? -1.0 : 1.0, -1.2, -.2 } * 1.0); pole = norm(pole + V3{ s ? -p.elbowOut : p.elbowOut, 0, 0 } * .5); V3 ph = norm(pole - dh * dot(pole, dh));
            double ca = (a * a + dl * dl - bl * bl) / (2 * a * dl); ca = std::max(-1.0, std::min(1.0, ca)); V3 E = Sh + (dh * ca + ph * sqrt(1 - ca * ca)) * a; W = Sh + dh * dl;
            V3 du0 = norm(Eb - Sh), dl0 = norm(Wb - Eb), du1 = norm(E - Sh), dl1 = norm(W - E);
            M4 Ru = rotBetween(du0, cross(du0, dl0), du1, cross(du1, dl1)); r.bones[sd.up].pose = aboutHead(Bu, Sh, Ru);
            V3 pal1 = norm(p.palm), dir1 = norm(p.dir); V3 pb0 = handPalmB[s] - dl0 * dot(handPalmB[s], dl0), pb1 = pal1 - dl1 * dot(pal1, dl1);   // forearm twist follows the palm
            M4 Rl = rotBetween(dl0, pb0, dl1, pb1); r.bones[sd.low].pose = aboutHead(Bl, E, Rl);
            M4 Rh = rotBetween(handDirB[s], handPalmB[s], dir1, pal1); r.bones[sd.hand].pose = aboutHead(Bh, W, Rh);
            fixedB[sd.up] = fixedB[sd.low] = fixedB[sd.hand] = true; }
        for (size_t i = 0; i < r.bones.size(); i++) { Bone& b = r.bones[i]; if (fixedB[i]) continue; M4 pp = b.parent >= 0 ? r.bones[b.parent].pose : ident();
            if (!b.hasBind) { b.pose = pp; continue; } M4 Rloc = ident();
            for (int s = 0; s < 2; s++) if (hp[s].use) for (int f = 0; f < 5; f++) for (int j = 0; j < 3; j++) if (S[s].fing[f][j] == (int)i) {
                V3 ax = f == 4 ? (j == 0 ? handDirB[s] : handPalmB[s]) : acrossB[s]; V3 axl = norm(xfv(inverse(b.bind), ax)); double ang = hp[s].curl[f] * (f == 4 ? 1 : j == 0 ? .95 : j == 1 ? 1.05 : .75);
                if (s == 1) ang = -ang; if (f == 4) ang *= (j == 0 ? THUMB_A * .6 : THUMB_B); else ang = -ang; Rloc = axisAngle(axl, ang);
                if (j == 0 && f != 4 && hp[s].spread != 0) { V3 pn = norm(xfv(inverse(b.bind), handPalmB[s])); Rloc = mul(axisAngle(pn, hp[s].spread * (f - 1.5) * .12), Rloc); } }
            b.pose = b.parent >= 0 ? mul(pp, mul(b.local, Rloc)) : mul(b.bind, Rloc); }
    }
};

// the pistol: parts move as groups; everything is placed by a single world matrix
struct GunRig { Rig r; int grp[32]; double slide = 0, barrel = 0; V3 magOff = { 0, 0, 0 }; bool magIn = true, spareMag = false; M4 spare = ident(); bool trigger = false; bool casing = false; M4 casingXf = ident();
    void init() { for (size_t i = 0; i < r.meshes.size() && i < 32; i++) { const std::string& n = r.meshes[i].name; int g = 0;
            if (n.find("Upper_low") == 0 || n.find("Rear Sight") == 0 || n.find("Upper BackPlate") == 0 || n.find("Cartridge") == 0 || n.find("Misery") == 0) g = 1;   // slide
            else if (n.find("Barrel") != std::string::npos || n.find("Bolt Cover") == 0) g = 2;                                                                    // barrel
            else if (n.find("Magaz") == 0) g = 3; else if (n.find("Bullet") == 0) g = 4; else if (n.find("Trigger") != std::string::npos) g = 5; grp[i] = g; } }
    static constexpr double MAGZ = .0855;   // the model keeps its magazine 8.5 cm behind the grip; this seats it
    M4 partXf(int i, const M4& G) const { int g = grp[i];
        if (g == 1) return mul(G, trans({ 0, 0, -slide }));
        if (g == 2) return mul(G, mul(trans({ 0, slide * .12, -slide * .45 }), ident()));
        if (g == 3) return mul(G, trans(V3{ 0, 0, MAGZ } + magOff));
        if (g == 5) return mul(G, trans({ 0, 0, trigger ? -.006 : 0 }));
        return G; }
};
static M4 gunWorld(V3 grip, V3 fwd, V3 up) {   // grip: where the middle of the grip goes (arm space); the gun's +Z along fwd, +Y along up, in arm units
    V3 f = norm(fwd), u = norm(up - f * dot(up, f)); V3 x = cross(u, f); M4 R = ident(); R.m[0] = x.x; R.m[1] = x.y; R.m[2] = x.z; R.m[4] = u.x; R.m[5] = u.y; R.m[6] = u.z; R.m[8] = f.x; R.m[9] = f.y; R.m[10] = f.z;
    return mul(trans(grip), mul(R, mul(scale(U), trans({ 0, .01, .045 })))); }   // grip centre in gun space: (0, -0.01, -0.045)
static V3 gunPt(const M4& G, V3 p) { return xfp(G, p); }
static V3 gunDir(const M4& G, V3 d) { return norm(xfv(G, d)); }

// ---------------------------------------------------------------- keyframed actions
static double sm(double t) { t = std::max(0.0, std::min(1.0, t)); return t * t * (3 - 2 * t); }
static V3 lerp(V3 a, V3 b, double t) { return a + (b - a) * t; } static double lerp(double a, double b, double t) { return a + (b - a) * t; }
struct HSpec { V3 w = { 0, 0, 0 }, d = { 0, 0, 1 }, p = { 1, 0, 0 }; double curl[5] = { 0, 0, 0, 0, 0 }; double spread = 0; };
static HSpec lerp(const HSpec& a, const HSpec& b, double t) { HSpec r; r.w = lerp(a.w, b.w, t); r.d = norm(lerp(a.d, b.d, t)); r.p = norm(lerp(a.p, b.p, t)); for (int i = 0; i < 5; i++) r.curl[i] = lerp(a.curl[i], b.curl[i], t); r.spread = lerp(a.spread, b.spread, t); return r; }
static HSpec hs(V3 w, V3 d, V3 p, double c0, double c1, double c2, double c3, double c4, double spread = 0) { HSpec h; h.w = w; h.d = d; h.p = p; h.curl[0] = c0; h.curl[1] = c1; h.curl[2] = c2; h.curl[3] = c3; h.curl[4] = c4; h.spread = spread; return h; }
static HandPose toWorld(const HSpec& s, bool gunSpace, const M4& G) { HandPose h; h.use = true; for (int i = 0; i < 5; i++) h.curl[i] = s.curl[i]; h.spread = s.spread;
    if (gunSpace) { h.wrist = gunPt(G, s.w); h.dir = gunDir(G, s.d); h.palm = gunDir(G, s.p); } else { h.wrist = camP(s.w); h.dir = camD(s.d); h.palm = camD(s.p); } return h; }
static HandPose blend(const HandPose& a, const HandPose& b, double t) { HandPose r = a; r.wrist = lerp(a.wrist, b.wrist, t); r.dir = norm(lerp(a.dir, b.dir, t)); r.palm = norm(lerp(a.palm, b.palm, t)); for (int i = 0; i < 5; i++) r.curl[i] = lerp(a.curl[i], b.curl[i], t); r.spread = lerp(a.spread, b.spread, t); return r; }

struct PKey { double t = 0; V3 gp = { .052, -.062, .082 }, aim = { -.77, .338, 1.86 }; /* yawed hard in: you see the back of the slide and its left side */ double kick = 0, roll = 0, yaw = 0, slide = 0; V3 mag = { 0, 0, 0 }; double magVis = 1; V3 spare = { 0, -.4, 0 }; double spareVis = 0;
    HSpec Lg, Lc; double Lon = 1; double trig = 0, flash = 0, casing = -1; };
static PKey lerp(const PKey& a, const PKey& b, double t) { PKey r = a; r.gp = lerp(a.gp, b.gp, t); r.aim = lerp(a.aim, b.aim, t); r.kick = lerp(a.kick, b.kick, t); r.roll = lerp(a.roll, b.roll, t); r.yaw = lerp(a.yaw, b.yaw, t); r.slide = lerp(a.slide, b.slide, t);
    r.mag = lerp(a.mag, b.mag, t); r.magVis = t < .5 ? a.magVis : b.magVis; r.spare = lerp(a.spare, b.spare, t); r.spareVis = t < .5 ? a.spareVis : b.spareVis; r.Lg = lerp(a.Lg, b.Lg, t); r.Lc = lerp(a.Lc, b.Lc, t); r.Lon = lerp(a.Lon, b.Lon, t);
    r.trig = lerp(a.trig, b.trig, t); r.flash = a.flash > 0 && b.flash > 0 ? lerp(a.flash, b.flash, t) : (t < .5 ? a.flash : b.flash); r.casing = a.casing >= 0 && b.casing >= 0 ? lerp(a.casing, b.casing, t) : (t < .5 ? a.casing : b.casing); return r; }
template <class K> static K sample(const std::vector<K>& ks, double t) { if (t <= ks[0].t) return ks[0]; for (size_t i = 0; i + 1 < ks.size(); i++) if (t <= ks[i + 1].t) return lerp(ks[i], ks[i + 1], sm((t - ks[i].t) / std::max(1e-6, ks[i + 1].t - ks[i].t))); return ks.back(); }
struct FKey { double t = 0; HSpec R, L; };
static FKey lerp(const FKey& a, const FKey& b, double t) { FKey r; r.t = a.t; r.R = lerp(a.R, b.R, t); r.L = lerp(a.L, b.L, t); return r; }

static const HSpec R_GRIP = hs({ -.012, -.045, -.105 }, { 0, -.45, 1 }, { -1, 0, 0 }, .45, 1.45, 1.5, 1.5, .5, -1);      // shooting hand, gun space
static const HSpec L_CUP = hs({ .035, -.08, -.075 }, { -.25, .3, 1 }, { .8, -.5, 0 }, 1.1, 1.2, 1.25, 1.3, .3, -1);      // support hand, gun space
static const HSpec L_DOWN = hs({ -.12, -.55, .22 }, { 0, .2, 1 }, { -1, -.3, 0 }, .9, 1, 1, 1, .3);                         // support hand gone, camera space

static M4 pistolMatrix(const PKey& k) {
    V3 f = camD(norm(k.aim - k.gp)), u = CU; V3 x = norm(cross(u, f)); u = norm(cross(f, x));
    { M4 Y = axisAngle(CU, k.yaw); f = xfv(Y, f); u = xfv(Y, u); x = norm(cross(u, f)); }
    { double c = cos(k.kick), s = sin(k.kick); V3 f2 = f * c + u * s, u2 = u * c - f * s; f = f2; u = u2; }
    { M4 Rr = axisAngle(f, k.roll); u = xfv(Rr, u); }
    return gunWorld(camP(k.gp), f, u); }

struct Shot { std::vector<u32> px; };   // 427x240, 0 = empty
static const int SW = 427, SH = 240, SS = 2;
// the look is posed at a 74 degree view (wide and close: the back of the gun looms); GSCALE shrinks that picture and the off-centre axis
// pins its bottom-right corner to the screen's, so the pistol sits small in the bottom right like a modern shooter's
static const double GSCALE = .55, SFOV = 2 * atan(tan(74 * 3.14159265 / 360) / GSCALE) * 180 / 3.14159265, SPCX = 1 - .5 * GSCALE, SPCY = 1 - .5 * GSCALE;
static Shot renderShot(GunRig* Gn, const M4& G, const PKey* pk) {   // the pistol alone: no arms, no hands
    Raster R; R.W = R.W_ = SW * SS; R.H = SH * SS; R.clear(); Cam c{ EYE, CF, CR, CU, SFOV }; c.pcx = SPCX; c.pcy = SPCY; V3 L = camD({ .45, -.65, .6 });
    if (Gn) { for (size_t i = 0; i < Gn->r.meshes.size(); i++) { Mesh& m = Gn->r.meshes[i]; m.cur = m.pos; int g = Gn->grp[i];
            if (g == 4) { if (!pk || pk->casing < 0 || m.name.find("Bullet Case") != 0) continue; double cc = pk->casing; V3 c0 = { 0, -.09, -.129 };
                M4 X = mul(G, mul(trans(V3{ -.02 - .10 * cc, .055 + .09 * cc - .12 * cc * cc, .01 - .03 * cc }), mul(axisAngle({ 0, 1, 0 }, 1.4 + cc * 5), mul(axisAngle({ 1, 0, 0 }, cc * 7), trans(c0 * -1))))); R.draw(m, c, L, &X); continue; }
            if (g == 3 && pk && pk->spareVis > .5 && len(pk->spare) > .004) { M4 Xs = mul(G, trans(V3{ 0, 0, GunRig::MAGZ } + pk->spare)); R.draw(m, c, L, &Xs); }   // the fresh one on its way in
            if (g == 3 && (len(Gn->magOff) < .004 || (pk && pk->magVis < .5))) continue;   // seated, it's inside the grip (from behind it would show through the open back strap)
            M4 X = Gn->partXf((int)i, G); R.draw(m, c, L, &X);
            if (false) { M4 Xs = mul(G, trans(V3{ 0, 0, GunRig::MAGZ } + pk->spare)); R.draw(m, c, L, &Xs); } } }
    Shot s; s.px.assign(SW * SH, 0);
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { int n = 0, r = 0, g = 0, b = 0; for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) { u32 p = R.col[(y * SS + j) * R.W + x * SS + i]; if (!p) continue; n++; r += p & 255; g += p >> 8 & 255; b += p >> 16 & 255; }
        if (n * 2 >= SS * SS) s.px[y * SW + x] = 0xff000000 | (r / n) | (g / n) << 8 | (b / n) << 16; }
    if (Gn && pk && pk->flash > 0) {   // muzzle flash: a ragged star at the muzzle, white-hot in the middle
        V3 mz = gunPt(G, { 0, .045, .16 }), d = mz - EYE; double zc = dot(d, CF), ty = tan(SFOV * 3.14159265 / 360); double sx = SW * SPCX + dot(d, CR) / (zc * ty) * SH * .5, sy = SH * SPCY - dot(d, CU) / (zc * ty) * SH * .5;
        double R0 = 22 * GSCALE * pk->flash; u32 seed = 1234 + (u32)(pk->flash * 100);
        double spk[12]; for (int k = 0; k < 12; k++) { seed = seed * 1103515245 + 12345; spk[k] = .45 + (seed >> 16 & 1023) / 1023.0 * .8; }
        for (int y = (int)(sy - R0 * 1.4); y <= sy + R0 * 1.4; y++) for (int x = (int)(sx - R0 * 1.4); x <= sx + R0 * 1.4; x++) { if (x < 0 || y < 0 || x >= SW || y >= SH) continue; double dx = x - sx, dy = y - sy, r = sqrt(dx * dx + dy * dy), a = atan2(dy, dx);
            double k = (a + 3.14159265) / (2 * 3.14159265) * 12; int k0 = (int)k % 12; double fr = k - floor(k); double lim = R0 * lerp(spk[k0], spk[(k0 + 1) % 12], fr) * (.55 + .45 * fabs(cos(fr * 3.14159265)));
            if (r > lim) continue; double q = r / std::max(1.0, lim); u32 cc = q < .3 ? 0xffe8f6ff : q < .6 ? 0xff7fd8ff : 0xff2a8cff; s.px[y * SW + x] = cc; } }
    return s; }

struct AnimOut { std::string name; int first, count; double fps; };
// the PSX characters (assets\killers, copied from uploads\): Character_Monster_05 is the zombie, everyone else waits behind the gate
static const char* CHAR_NAMES[] = { "Character_Killer", "Character_Killer_01", "Character_Killer_02", "Character_Killer_03", "Character_Killer_04", "Character_Killer_05", "Character_Killer_06", "Character_Killer_07",
    "Character_Monster", "Character_Monster_01", "Character_Monster_02", "Character_Monster_03", "Character_Monster_04", "Character_Monster_05" };
static const int NCHAR = 14, CHAR_ZOMBIE = 13;

int main(int argc, char** argv) {
    crcInit(); g_log = fopen("test_results\\bake_log.txt", "w");
#if 0   // the arms are gone: the sprites are the pistol alone
    Image skin; { std::vector<u8> f; if (readFile("assets\\hands\\arms_diffuse.png", f) && decodePNG(f.data(), f.size(), skin)) LOG("skin texture %dx%d", skin.w, skin.h); else LOG("skin texture missing"); }
    Rig arms; if (!loadFBX("assets\\hands\\arms.fbx", arms, &skin)) { LOG("arms failed"); return 1; }
    for (size_t i = 0; i < arms.bones.size(); i++) { const Bone& b = arms.bones[i]; V3 h = xfp(b.bind, { 0, 0, 0 }); LOG("bone %2d %-28s parent %2d bind %d head (%.3f %.3f %.3f)", (int)i, b.name.c_str(), b.parent, (int)b.hasBind, h.x, h.y, h.z); }
    for (const char* nm : { "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r", "index_01_r", "index_02_r" }) { int b = arms.find(nm); int ch = -1; for (size_t i = 0; i < arms.bones.size(); i++) if (arms.bones[i].parent == b && arms.bones[i].hasBind) { ch = (int)i; break; } if (b < 0 || ch < 0) continue;
        V3 d = norm(xfp(inverse(arms.bones[b].bind), xfp(arms.bones[ch].bind, { 0, 0, 0 }))); V3 sx = xfv(arms.bones[b].bind, { 1, 0, 0 }); LOG("%s -> %s: child along local (%.2f %.2f %.2f), axis scale %.2f", nm, arms.bones[ch].name.c_str(), d.x, d.y, d.z, len(sx)); }
    preview3("test_results\\bake_arms_bind.png", arms);
#endif
    Rig gun; if (!loadGLB("assets\\hands\\g17.glb", gun)) { LOG("gun failed"); return 1; }
    for (auto& m : gun.meshes) { V3 lo = { 1e9, 1e9, 1e9 }, hi = { -1e9, -1e9, -1e9 }; for (auto& p : m.pos) { lo = { std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) }; hi = { std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) }; }
        LOG("part %-48s y %.3f..%.3f  z %.3f..%.3f  x %.3f..%.3f", m.name.c_str(), lo.y, hi.y, lo.z, hi.z, lo.x, hi.x); }
    preview3("test_results\\bake_g17.png", gun);
    GunRig Gn; Gn.r = std::move(gun); Gn.init(); (void)argc; (void)argv;
    {   // the PSX killers: what's in each file
        const char* const* names = CHAR_NAMES;
        for (int ci = 0; ci < NCHAR; ci++) { char p[200]; snprintf(p, sizeof p, "assets\\killers\\%s.fbx", names[ci]); std::vector<u8> f; if (!readFile(p, f)) { LOG("%s: missing", p); continue; }
            FNode root; FbxReader R; if (!R.parse(f, root)) { LOG("%s: not binary fbx (%.20s)", p, (const char*)f.data()); continue; }
            const FNode* objs = root.kid("Objects"); int counts[8] = {}; const char* kinds[8] = { "Model", "Geometry", "Material", "Texture", "Video", "AnimationStack", "AnimationCurve", "Deformer" };
            if (objs) for (auto& o : objs->kids) { for (int k = 0; k < 8; k++) if (o.name == kinds[k]) counts[k]++;
                if (o.name == "Video" || o.name == "Texture") { std::string fn; for (auto& kk : o.kids) if ((kk.name == "FileName" || kk.name == "RelativeFilename" || kk.name == "Filename") && !kk.props.empty()) fn = kk.props[0].s; size_t content = 0; if (auto c = o.kid("Content")) if (!c->props.empty()) content = c->props[0].s.size();
                    LOG("  %s %s '%s' file '%s' content %d bytes", o.name.c_str(), objName(o.props.size() > 1 ? o.props[1].s : "").c_str(), o.props.size() > 2 ? o.props[2].s.c_str() : "", fn.c_str(), (int)content); }
                if (o.name == "Material") LOG("  material %s", objName(o.props.size() > 1 ? o.props[1].s : "").c_str());
                if (o.name == "AnimationStack") LOG("  anim stack %s", objName(o.props.size() > 1 ? o.props[1].s : "").c_str()); }
            LOG("%s: fbx %u, %d models, %d geometries, %d materials, %d textures, %d videos, %d anim stacks, %d curves, %d deformers", names[ci], R.ver, counts[0], counts[1], counts[2], counts[3], counts[4], counts[5], counts[6], counts[7]);
            Rig rg; if (loadFBX(p, rg, nullptr)) { for (auto& m : rg.meshes) skinMesh(rg, m); V3 lo, hi; bounds(rg, lo, hi); LOG("  bounds x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f, %d bones", lo.x, hi.x, lo.y, hi.y, lo.z, hi.z, (int)rg.bones.size());
                if (ci == 0) for (auto& b : rg.bones) LOG("  bone %s parent %d", b.name.c_str(), b.parent);
                char q[200]; snprintf(q, sizeof q, "test_results\\char_%d.png", ci); preview3(q, rg); } } }
    {   // ...and baked for the game: src\killers.inc. Rigid skinning (each vertex follows its heaviest bone), PSX style; metres, feet at y 0, facing -z, +x to its right
        const char* const* names = CHAR_NAMES; double unitScale = 0;   // one scale for everyone (from the first killer), so the monsters keep their own heights
        const char* KEYS[14] = { "Hips", "Spine", "Spine1", "Spine2", "Neck", "Head", "LeftArm", "LeftForeArm", "RightArm", "RightForeArm", "LeftUpLeg", "LeftLeg", "RightUpLeg", "RightLeg" };
        // no textures came with them (the files point at PNGs on the author's machine), so each gets clothes by body part; a real texture next to them wins
        static const u32 PAL[7][4] = {   // skin, top, trousers, shoes (0xBBGGRR)
            { 0x6f7f9a, 0x2a2c30, 0x3a3226, 0x141414 }, { 0x5a6a86, 0x1c2a4a, 0x22262c, 0x101010 }, { 0x7a8aa8, 0x6a6a64, 0x2c3440, 0x1a1a1a }, { 0x51607a, 0x1a1a6a, 0x202020, 0x181818 },
            { 0x8090a8, 0x2c3a2c, 0x34404a, 0x101418 }, { 0x9aa6b4, 0x3a4044, 0x262a2e, 0x141414 }, { 0x607088, 0x40546a, 0x1e1e22, 0x121212 } };
        std::string o = "// generated by tools\\bake.cpp from uploads\\Character_Killer*.fbx (the PSX killers). Don't edit: re-bake.\n";
        o += "enum { KB_HIPS, KB_SPINE, KB_SPINE1, KB_SPINE2, KB_NECK, KB_HEAD, KB_LARM, KB_LFORE, KB_RARM, KB_RFORE, KB_LUPLEG, KB_LLEG, KB_RUPLEG, KB_RLEG, KB_COUNT };\n";
        o += "struct KLChar { int nb, ntri; const signed char* parent; const short* head; const short* tv; const unsigned char* tb; const unsigned* tc; short key[KB_COUNT]; short eye[3]; };\n";
        { char b2[64]; snprintf(b2, sizeof b2, "static const int KL_N = %d, KL_ZOMBIE = %d;\n", NCHAR, CHAR_ZOMBIE); o += b2; }
        std::string tab = "static const KLChar KL[] = {\n"; char b[256];
        for (int ci = 0; ci < NCHAR; ci++) { char p[200]; snprintf(p, sizeof p, "assets\\killers\\%s.fbx", names[ci]); Rig rg; if (!loadFBX(p, rg, nullptr)) { LOG("killer %d failed", ci); return 1; }
            Image tex; bool hasTex = false; for (const char* dir : { "assets\\killers\\", "uploads\\" }) { char tp[200]; snprintf(tp, sizeof tp, "%s%s.png", dir, names[ci]); std::vector<u8> f; if (!hasTex && readFile(tp, f) && decodePNG(f.data(), f.size(), tex)) { hasTex = true; LOG("killer %d: texture %s %dx%d", ci, tp, tex.w, tex.h); } }
            for (auto& m : rg.meshes) skinMesh(rg, m);
            auto bfind = [&](const char* k) { for (size_t i = 0; i < rg.bones.size(); i++) { const std::string& n = rg.bones[i].name; size_t c = n.rfind(':'); std::string s = c == std::string::npos ? n : n.substr(c + 1); if (s == k) return (int)i; } return -1; };
            auto H = [&](int i) { return head(rg.bones[i].bind); };
            int kb[14]; for (int k = 0; k < 14; k++) { kb[k] = bfind(KEYS[k]); if (kb[k] < 0) { LOG("%s: no bone %s", names[ci], KEYS[k]); if (k == 0) return 1; kb[k] = kb[0]; } }
            V3 lo, hi; bounds(rg, lo, hi); if (unitScale == 0) unitScale = 1.85 / (hi.y - lo.y);
            double s = unitScale; if (ci == CHAR_ZOMBIE || (hi.y - lo.y) * s < 1.2 || (hi.y - lo.y) * s > 2.8) s = 1.85 / (hi.y - lo.y);   // the zombie fits its hit boxes; odd units get a man's height
            V3 lat = H(kb[8]) - H(kb[6]); lat.y = 0; lat = norm(lat); V3 fw = norm(cross(lat, { 0, 1, 0 })); int lf = bfind("LeftFoot"), lt = bfind("LeftToeBase");
            if (lf >= 0 && lt >= 0 && dot(H(lt) - H(lf), fw) < 0) fw = fw * -1; V3 org = H(kb[0]); org.y = lo.y;
            auto M = [&](V3 q) { V3 d = q - org; return V3{ dot(d, lat) * s, d.y * s, -dot(d, fw) * s }; };   // model space
            // bones, parents first
            int nb = (int)rg.bones.size(); std::vector<int> order, rank(nb, -1); std::vector<bool> done(nb, false);
            for (int pass = 0; pass < nb && (int)order.size() < nb; pass++) for (int i = 0; i < nb; i++) if (!done[i] && (rg.bones[i].parent < 0 || done[rg.bones[i].parent])) { done[i] = true; rank[i] = (int)order.size(); order.push_back(i); }
            std::string sp = "static const signed char kl" + std::to_string(ci) + "_par[] = {", sh = "static const short kl" + std::to_string(ci) + "_head[] = {";
            for (int r = 0; r < nb; r++) { int i = order[r]; snprintf(b, sizeof b, "%d,", rg.bones[i].parent < 0 ? -1 : rank[rg.bones[i].parent]); sp += b; V3 h = M(H(i)); snprintf(b, sizeof b, "%d,%d,%d,", (int)lround(h.x * 1000), (int)lround(h.y * 1000), (int)lround(h.z * 1000)); sh += b; }
            o += sp + "};\n" + sh + "};\n";
            // triangles
            std::string sv = "static const short kl" + std::to_string(ci) + "_tv[] = {", sb = "static const unsigned char kl" + std::to_string(ci) + "_tb[] = {", sc = "static const unsigned kl" + std::to_string(ci) + "_tc[] = {"; int ntri = 0;
            double headTop = -1e9, faceZ = 1e9; V3 hh = M(H(kb[5])); std::vector<V3> headV;
            auto region = [&](int bone) { std::string n = rg.bones[bone].name; if (n.find("Head") != std::string::npos || n.find("Neck") != std::string::npos || n.find("Hand") != std::string::npos) return 0; if (n.find("Foot") != std::string::npos || n.find("Toe") != std::string::npos) return 3; if (n.find("Leg") != std::string::npos) return 2; return 1; };
            for (auto& m : rg.meshes) for (size_t t = 0; t + 2 < m.tri.size(); t += 3) { int bn[3]; V3 v[3];
                for (int k = 0; k < 3; k++) { int vi = m.tri[t + k]; const SkinVert& sv2 = m.skin[vi]; int best = kb[0]; float bw = 0; for (int j = 0; j < 4; j++) if (sv2.w[j] > bw) { bw = sv2.w[j]; best = sv2.b[j]; } bn[k] = best; v[k] = M(m.cur[vi]);
                    snprintf(b, sizeof b, "%d,%d,%d,", (int)lround(v[k].x * 1000), (int)lround(v[k].y * 1000), (int)lround(v[k].z * 1000)); sv += b; snprintf(b, sizeof b, "%d,", rank[best]); sb += b;
                    if (best == kb[5]) { headTop = std::max(headTop, v[k].y); headV.push_back(v[k]); } }
                u32 col; if (hasTex) { const float* uv = &m.uv[t * 2]; u32 c = tex.at((uv[0] + uv[2] + uv[4]) / 3, 1 - (uv[1] + uv[3] + uv[5]) / 3); col = (c & 255) << 16 | (c >> 8 & 255) << 8 | (c >> 16 & 255); }
                else { int r0 = region(bn[0]), r1 = region(bn[1]), r2 = region(bn[2]); int rg2 = r0 == r1 || r0 == r2 ? r0 : r1 == r2 ? r1 : r0; if (rg2 == 1 && (v[0].y + v[1].y + v[2].y) / 3 < hh.y * .5) rg2 = 2; u32 c = PAL[ci % 7][rg2]; col = (c & 255) << 16 | (c >> 8 & 255) << 8 | (c >> 16 & 255); }
                snprintf(b, sizeof b, "0x%06x,", col); sc += b; ntri++; if (ntri % 20 == 0) { sv += "\n"; sc += "\n"; } }
            o += sv + "};\n" + sb + "};\n" + sc + "};\n";
            double eyeY = hh.y + (headTop - hh.y) * .45;   // the face's depth at eye height, beside the nose (not a snout's tip)
            for (auto& q : headV) if (fabs(q.y - eyeY) < .03 && fabs(fabs(q.x) - .036) < .025) faceZ = std::min(faceZ, q.z); if (faceZ > 1e8) for (auto& q : headV) faceZ = std::min(faceZ, q.z); LOG("killer %d (%s): %d bones, %d tris, %.2f m, head bone y %.2f, head top %.2f, face z %.3f%s", ci, names[ci], nb, ntri, (hi.y - lo.y) * s, hh.y, headTop, faceZ, hasTex ? "" : " (no texture: clothes by body part)");
            snprintf(b, sizeof b, "{%d,%d,kl%d_par,kl%d_head,kl%d_tv,kl%d_tb,kl%d_tc,{", nb, ntri, ci, ci, ci, ci, ci); tab += b; for (int k = 0; k < 14; k++) { snprintf(b, sizeof b, "%d,", rank[kb[k]]); tab += b; }
            snprintf(b, sizeof b, "},{%d,%d,%d}},\n", (int)lround((eyeY - hh.y) * 1000), (int)lround((faceZ - hh.z) * 1000), 36); tab += b; }
        o += tab + "};\n";
        FILE* f = fopen("src\\killers.inc", "wb"); if (!f) { LOG("can't write src\\killers.inc"); return 1; } fwrite(o.data(), 1, o.size(), f); fclose(f); LOG("killers.inc: %d bytes", (int)o.size()); }
#if 0   // arm and hand checks, kept for reference
    if (argc > 1 && !strcmp(argv[1], "--tests")) {
    {   // axes check: both hands straight ahead, palms facing each other, fingers open; thumbs should point up. Then a fist pair.
        {   // thumb axis signs: four right fists, zoomed
            const int W = 320, H = 240; std::vector<u8> out(W * 4 * H * 4);
            for (int k = 0; k < 4; k++) { THUMB_A = k & 1 ? -1 : 1; THUMB_B = k & 2 ? -1 : 1; HandPose hp[2]; hp[1].use = true; hp[1].wrist = camP({ .14, -.12, .32 }); hp[1].dir = camD({ 0, 0, 1 }); hp[1].palm = camD({ -1, 0, 0 }); for (int f = 0; f < 5; f++) hp[1].curl[f] = f == 4 ? .8 : 1.4;
                A.pose(hp); for (auto& m : A.r.meshes) skinMesh(A.r, m); Raster R; R.W = R.W_ = W; R.H = H; R.clear(); Cam c{ EYE, CF, CR, CU, 70 }; V3 f = norm(camP({ .14, -.12, .40 }) - EYE); c.fwd = f; c.right = norm(cross(f, CU)); if (dot(c.right, CR) < 0) c.right = c.right * -1; c.up = norm(cross(c.right, f)); if (dot(c.up, CU) < 0) c.up = c.up * -1; c.fov = 24;
                for (auto& m : A.r.meshes) R.draw(m, c, camD({ .4, -.6, .7 })); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 p = R.col[y * W + x]; u8* o = &out[(y * W * 4 + k * W + x) * 4]; o[0] = p ? p & 255 : 70; o[1] = p ? p >> 8 & 255 : 90; o[2] = p ? p >> 16 & 255 : 110; o[3] = 255; } }
            writePNG("test_results\\bake_thumbs.png", W * 4, H, out.data()); THUMB_A = THUMB_B = 1; }
        for (int t = 0; t < 2; t++) { HandPose hp[2]; for (int s = 0; s < 2; s++) { hp[s].use = true; double sx = s ? 1 : -1; hp[s].wrist = camP({ sx * .14, -.12, .32 }); hp[s].dir = camD({ 0, 0, 1 }); hp[s].palm = camD({ -sx, 0, 0 }); if (t) for (int f = 0; f < 5; f++) hp[s].curl[f] = f == 4 ? .6 : 1.4; }
            A.pose(hp); for (auto& m : A.r.meshes) skinMesh(A.r, m); const int W = 427 * 2, H = 240 * 2; Raster R; R.W = R.W_ = W; R.H = H; R.clear(); Cam c{ EYE, CF, CR, CU, 70 }; V3 L = camD({ .4, -.6, .7 }); for (auto& m : A.r.meshes) R.draw(m, c, L);
            std::vector<u8> out(W * H * 4); for (int i = 0; i < W * H; i++) { u32 p = R.col[i]; out[i * 4] = p ? p & 255 : 70; out[i * 4 + 1] = p ? p >> 8 & 255 : 90; out[i * 4 + 2] = p ? p >> 16 & 255 : 110; out[i * 4 + 3] = 255; }
            writePNG(t ? "test_results\\bake_axes_fist.png" : "test_results\\bake_axes_open.png", W, H, out.data()); } }
    {   // the assembled pistol from its right side, slide locked back on the right half
        const int W = 400, H = 240; std::vector<u8> out(W * 2 * H * 4);
        for (int k = 0; k < 2; k++) { Gn.slide = k ? .03 : 0; Raster R; R.W = R.W_ = W; R.H = H; R.clear(); Cam c{ { -1, .0, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 } }; c.orthoH = .13;
            for (size_t i = 0; i < Gn.r.meshes.size(); i++) { Gn.r.meshes[i].cur = Gn.r.meshes[i].pos; M4 X = Gn.partXf((int)i, ident()); R.draw(Gn.r.meshes[i], c, norm(V3{ 1, -1, .3 }), &X); }
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 p = R.col[y * W + x]; u8* o = &out[(y * W * 2 + k * W + x) * 4]; o[0] = p ? p & 255 : 70; o[1] = p ? p >> 8 & 255 : 90; o[2] = p ? p >> 16 & 255 : 110; o[3] = 255; } }
        Gn.slide = 0; writePNG("test_results\\bake_gun_side.png", W * 2, H, out.data()); }
    // a test pose
    for (int zoom = 0; zoom < 2; zoom++) { HandPose hp[2]; V3 gp = { .12, -.16, .30 }; V3 aim = norm(V3{ -.25, .08, 2.5 } - gp); M4 G = gunWorld(camP(gp), camD(aim), camD({ 0, 1, 0 }));
        hp[1].use = true; hp[1].wrist = gunPt(G, { -.01, -.045, -.105 }); hp[1].dir = gunDir(G, { 0, -.45, 1 }); hp[1].palm = gunDir(G, { 1, 0, 0 }); double cr[5] = { .5, 1.3, 1.3, 1.3, .4 }; memcpy(hp[1].curl, cr, sizeof cr);
        hp[0].use = true; hp[0].wrist = gunPt(G, { .035, -.08, -.075 }); hp[0].dir = gunDir(G, { -.25, .3, 1 }); hp[0].palm = gunDir(G, { -.8, .5, 0 }); double cl[5] = { 1, 1, 1, 1, .3 }; memcpy(hp[0].curl, cl, sizeof cl);
        A.pose(hp); for (auto& m : A.r.meshes) skinMesh(A.r, m);
        const int W = 427 * 2, H = 240 * 2; Raster R; R.W = R.W_ = W; R.H = H; R.clear(); Cam c{ EYE, CF, CR, CU, 70 }; V3 L = camD({ .4, -.6, .7 });
        if (zoom) { V3 f = norm(camP(gp) - EYE); c.fwd = f; c.right = norm(cross(CU, f)) * -1; if (dot(c.right, CR) < 0) c.right = c.right * -1; c.up = cross(c.fwd, c.right) * -1; if (dot(c.up, CU) < 0) c.up = c.up * -1; c.fov = 28; }
        for (auto& m : A.r.meshes) R.draw(m, c, L); for (size_t i = 0; i < Gn.r.meshes.size(); i++) { if (Gn.grp[i] == 4) continue; Gn.r.meshes[i].cur = Gn.r.meshes[i].pos; M4 X = Gn.partXf((int)i, G); R.draw(Gn.r.meshes[i], c, L, &X); }
        std::vector<u8> out(W * H * 4); for (int i = 0; i < W * H; i++) { u32 p = R.col[i]; out[i * 4] = p ? p & 255 : 70; out[i * 4 + 1] = p ? p >> 8 & 255 : 90; out[i * 4 + 2] = p ? p >> 16 & 255 : 110; out[i * 4 + 3] = 255; }
        writePNG(zoom ? "test_results\\bake_pose_zoom.png" : "test_results\\bake_pose_test.png", W, H, out.data()); }
    }

    {   // fist check: spread sign x palm direction, zoomed on the right fist
        const int W = 320, H = 240; std::vector<u8> out(W * 4 * H * 4);
        for (int k = 0; k < 4; k++) { HandPose hp[2]; hp[1].use = true; hp[1].wrist = camP({ .15, -.2, .3 }); hp[1].dir = camD({ -.1, .3, 1 }); hp[1].palm = k & 2 ? camD({ -1, -.2, 0 }) : camD({ -.3, -1, 0 }); for (int f = 0; f < 5; f++) hp[1].curl[f] = f == 4 ? .9 : 1.55; hp[1].spread = k & 1 ? 1.6 : -1.6;
            A.pose(hp); for (auto& m : A.r.meshes) skinMesh(A.r, m); Raster R; R.W = R.W_ = W; R.H = H; R.clear(); Cam c{ EYE, CF, CR, CU, 70 }; V3 f = norm(camP({ .15, -.2, .38 }) - EYE); c.fwd = f; c.right = norm(cross(f, CU)); if (dot(c.right, CR) < 0) c.right = c.right * -1; c.up = norm(cross(c.right, f)); if (dot(c.up, CU) < 0) c.up = c.up * -1; c.fov = 24;
            for (auto& m : A.r.meshes) R.draw(m, c, camD({ .4, -.6, .7 })); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 p = R.col[y * W + x]; u8* o = &out[(y * W * 4 + k * W + x) * 4]; o[0] = p ? p & 255 : 70; o[1] = p ? p >> 8 & 255 : 90; o[2] = p ? p >> 16 & 255 : 110; o[3] = 255; } }
        writePNG("test_results\\bake_fists.png", W * 4, H, out.data()); }
#endif
    // ================================================================ the actions
    std::vector<Shot> shots; std::vector<AnimOut> anims;
    auto pistolAnim = [&](const char* name, int n, double fps, const std::vector<PKey>& ks) {
        AnimOut a{ name, (int)shots.size(), n, fps };
        for (int i = 0; i < n; i++) { double t = n > 1 ? (double)i / (n - 1) : 0; PKey k = sample(ks, t); M4 G = pistolMatrix(k); Gn.slide = k.slide; Gn.trigger = k.trig > .5; Gn.magOff = k.mag;
            shots.push_back(renderShot(&Gn, G, &k)); }
        anims.push_back(a); LOG("anim %-12s frames %d..%d", name, a.first, a.first + n - 1); };

    PKey base; base.Lg = L_CUP; base.Lc = L_DOWN; base.Lon = 1;
    auto K = [&](double t) { PKey k = base; k.t = t; return k; };
    {   // P_IDLE
        pistolAnim("p_idle", 1, 1, { K(0) }); }
    {   // P_EMPTY: slide locked back on an empty magazine
        PKey k = K(0); k.slide = .009; pistolAnim("p_empty", 1, 1, { k }); }
    {   // P_FIRE: flash, slide back, muzzle climbs, the casing flies off to the right, settle (travel scaled down: the gun is right under your nose)
        PKey a = K(0), b = K(.12), c = K(.3), d = K(.55), e = K(1);
        a.flash = 1.0; a.slide = .007; a.kick = .035; a.gp = base.gp + V3{ 0, .003, -.005 }; a.trig = 1; a.casing = 0;
        b.flash = .55; b.slide = .009; b.kick = .07; b.gp = base.gp + V3{ .002, .006, -.008 }; b.trig = 1; b.casing = .3;
        c.slide = .006; c.kick = .06; c.gp = base.gp + V3{ .002, .005, -.006 }; c.casing = .65;
        d.slide = 0; d.kick = .025; d.gp = base.gp + V3{ .001, .002, -.002 }; d.casing = 1;
        pistolAnim("p_fire", 6, 24, { a, b, c, d, e }); }
    {   // P_FIRE_LAST: the same, but the slide stays back
        PKey a = K(0), b = K(.12), c = K(.3), d = K(.55), e = K(1);
        a.flash = 1.0; a.slide = .007; a.kick = .035; a.gp = base.gp + V3{ 0, .003, -.005 }; a.trig = 1; a.casing = 0;
        b.flash = .55; b.slide = .009; b.kick = .07; b.gp = base.gp + V3{ .002, .006, -.008 }; b.trig = 1; b.casing = .3;
        c.slide = .009; c.kick = .06; c.gp = base.gp + V3{ .002, .005, -.006 }; c.casing = .65; d.slide = .009; d.kick = .025; d.gp = base.gp + V3{ .001, .002, -.002 }; d.casing = 1; e.slide = .009;
        pistolAnim("p_fire_last", 6, 24, { a, b, c, d, e }); }
    {   // P_DRY: the trigger goes, nothing happens, a small flinch
        PKey a = K(0), b = K(.35), c = K(1); b.trig = 1; b.kick = .02; b.gp = base.gp + V3{ 0, -.004, .004 }; pistolAnim("p_dry", 4, 16, { a, b, c });
        a.slide = b.slide = c.slide = .009; pistolAnim("p_dry_back", 4, 16, { a, b, c }); }   // the same with the slide locked back: it stays back
    {   // P_RELOAD: tilt in, drop the magazine, left hand fetches a new one, seats it, slaps it home, racks the slide
        PKey s0 = K(0); s0.slide = .009;   // starts locked back (empty)
        PKey s1 = K(.10); s1.slide = .009; s1.gp = base.gp + V3{ -.01, .012, .045 }; s1.roll = -.45; s1.kick = .2; s1.yaw = .15; s1.Lon = 0;
        PKey s2 = s1; s2.t = .18; s2.mag = { 0, -.06, -.025 };
        PKey s3 = s1; s3.t = .26; s3.mag = { 0, -.25, -.1 }; s3.magVis = 0;
        PKey s4 = s1; s4.t = .40; s4.magVis = 0; s4.spareVis = 1; s4.spare = { .05, -.28, -.06 }; s4.Lc = hs({ -.04, -.42, .2 }, { .2, .6, 1 }, { -.6, .6, 0 }, 1.2, 1.3, 1.3, 1.3, .3); s4.Lon = 0;
        PKey s5 = s4; s5.t = .55; s5.spare = { 0, -.055, -.022 }; s5.Lg = hs({ .0, -.16, -.07 }, { 0, .6, 1 }, { 0, 1, -.2 }, 1.2, 1.3, 1.3, 1.3, .3); s5.Lon = 1;
        PKey s6 = s5; s6.t = .64; s6.spare = { 0, 0, 0 }; s6.Lg = hs({ .0, -.11, -.05 }, { 0, .6, 1 }, { 0, 1, -.2 }, .6, .6, .6, .6, .2); s6.kick = .17;
        PKey s7 = s6; s7.t = .74; s7.spareVis = 0; s7.magVis = 1; s7.mag = { 0, 0, 0 }; s7.kick = .1; s7.Lg = hs({ .04, .09, -.11 }, { -.6, .1, .8 }, { -.2, -1, 0 }, 1.1, 1.2, 1.2, 1.2, .9);
        PKey s8 = s7; s8.t = .84; s8.slide = .011; s8.Lg.w = s7.Lg.w + V3{ 0, 0, -.04 };
        PKey s9 = s7; s9.t = .90; s9.slide = 0; s9.Lg.w = s7.Lg.w + V3{ .02, .02, -.08 }; s9.Lg.curl[0] = s9.Lg.curl[1] = s9.Lg.curl[2] = s9.Lg.curl[3] = .5;
        PKey s10 = K(1);
        // the slide follows the hand on the way back and snaps home after
        pistolAnim("p_reload", 22, 16, { s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10 }); }
    {   // P_RAISE: up from below the screen
        PKey a = K(0); a.gp = base.gp + V3{ .03, -.13, .0 }; a.kick = -.5; a.roll = -.3; PKey b = K(1); pistolAnim("p_raise", 5, 20, { a, b }); }


    // ================================================================ palette, contact sheets, sprites.inc
    std::vector<u32> pal(1, 0); {   // popularity on a 5-bit cube, then the nearest of the 255 winners
        std::vector<int> hist(32768, 0); for (auto& s : shots) for (u32 p : s.px) if (p) hist[(p >> 3 & 31) | (p >> 11 & 31) << 5 | (p >> 19 & 31) << 10]++;
        std::vector<int> idx(32768); for (int i = 0; i < 32768; i++) idx[i] = i; std::sort(idx.begin(), idx.end(), [&](int a, int b) { return hist[a] > hist[b]; });
        for (int i = 0; i < 32768 && pal.size() < 256; i++) { int k = idx[i]; if (!hist[k]) break; u32 r = (k & 31) * 255 / 31, g = (k >> 5 & 31) * 255 / 31, b = (k >> 10 & 31) * 255 / 31; bool near_ = false;
            for (size_t j = 1; j < pal.size(); j++) { int dr = (int)(pal[j] & 255) - (int)r, dg = (int)(pal[j] >> 8 & 255) - (int)g, db = (int)(pal[j] >> 16 & 255) - (int)b; if (dr * dr + dg * dg + db * db < 60) { near_ = true; break; } } if (!near_) pal.push_back(0xff000000 | r | g << 8 | b << 16); } }
    std::vector<u8> lut(32768); for (int k = 0; k < 32768; k++) { int r = (k & 31) * 255 / 31, g = (k >> 5 & 31) * 255 / 31, b = (k >> 10 & 31) * 255 / 31; int best = 1, bd = 1 << 30; for (size_t j = 1; j < pal.size(); j++) { int dr = (int)(pal[j] & 255) - r, dg = (int)(pal[j] >> 8 & 255) - g, db = (int)(pal[j] >> 16 & 255) - b; int dd = dr * dr * 3 + dg * dg * 4 + db * db * 2; if (dd < bd) { bd = dd; best = (int)j; } } lut[k] = (u8)best; }
    LOG("palette: %d colours for %d frames", (int)pal.size(), (int)shots.size());
    for (auto& an : anims) {   // contact sheet per action, frames side by side at half size... no, full size in a grid of 4
        int cols = std::min(an.count, 4), rows = (an.count + 3) / 4; std::vector<u8> out(SW * cols * SH * rows * 4, 0);
        for (int f = 0; f < an.count; f++) { const Shot& s = shots[an.first + f]; int ox = (f % 4) * SW, oy = (f / 4) * SH;
            for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { u32 p = s.px[y * SW + x]; u8* o = &out[((oy + y) * SW * cols + ox + x) * 4]; if (p) { u32 q = pal[lut[(p >> 3 & 31) | (p >> 11 & 31) << 5 | (p >> 19 & 31) << 10]]; o[0] = q & 255; o[1] = q >> 8 & 255; o[2] = q >> 16 & 255; } else { int c = ((x / 8 + y / 8) & 1) ? 58 : 50; o[0] = c; o[1] = c + 4; o[2] = c + 8; if (x == 0 || y == 0) o[0] = o[1] = o[2] = 20; } o[3] = 255; } }
        char p[160]; snprintf(p, sizeof p, "test_results\\hands_%s.png", an.name.c_str()); writePNG(p, SW * cols, SH * rows, out.data()); }
    {   // src\sprites.inc
        std::string o = "// generated by tools\\bake.cpp from assets\\hands (the rigged arms, their skin, the G17). Don't edit: re-bake.\n";
        char b[256]; snprintf(b, sizeof b, "static const int HS_W = %d, HS_H = %d, HS_NFRAMES = %d, HS_NANIMS = %d;\n", SW, SH, (int)shots.size(), (int)anims.size()); o += b;
        o += "static const u32 HS_PAL[256] = {"; for (int i = 0; i < 256; i++) { u32 c = i < (int)pal.size() ? pal[i] : 0; snprintf(b, sizeof b, "%s0x%06x", i ? "," : "", i ? ((c & 255) << 16 | (c >> 8 & 255) << 8 | (c >> 16 & 255)) : 0); o += b; if (i % 16 == 15) o += "\n"; } o += "};\n";
        std::vector<u8> rle; std::string fr = "struct HSFrame { short x, y, w, h; int off; };\nstatic const HSFrame HS_FRAMES[] = {\n";
        for (auto& s : shots) { int x0 = SW, y0 = SH, x1 = -1, y1 = -1; for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) if (s.px[y * SW + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
            if (x1 < 0) { x0 = y0 = 0; x1 = y1 = -1; } snprintf(b, sizeof b, "{%d,%d,%d,%d,%d},", x0, y0, x1 - x0 + 1, y1 - y0 + 1, (int)rle.size()); fr += b;
            for (int y = y0; y <= y1; y++) { int x = x0; while (x <= x1) { u32 p = s.px[y * SW + x]; int ci = p ? lut[(p >> 3 & 31) | (p >> 11 & 31) << 5 | (p >> 19 & 31) << 10] : 0; int n = 1;
                    while (x + n <= x1 && n < 255) { u32 q = s.px[y * SW + x + n]; int cq = q ? lut[(q >> 3 & 31) | (q >> 11 & 31) << 5 | (q >> 19 & 31) << 10] : 0; if (cq != ci) break; n++; } rle.push_back((u8)n); rle.push_back((u8)ci); x += n; } } }
        fr += "\n};\n"; o += fr;
        {   // round trip: decode frame 0's runs the way the game does
            std::vector<u8> img(SW * SH * 4, 0); const Shot& s = shots[0]; int x0 = SW, y0 = SH, x1 = -1, y1 = -1; for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) if (s.px[y * SW + x]) { x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
            const u8* p = rle.data(); int w = x1 - x0 + 1, h = y1 - y0 + 1; LOG("frame 0 box %d,%d %dx%d", x0, y0, w, h);
            for (int y = 0; y < h; y++) { int x = 0; while (x < w) { int n = p[0], ci = p[1]; p += 2; for (int i = 0; i < n; i++) { u8* q = &img[((y0 + y) * SW + x0 + x + i) * 4]; u32 c = pal[ci]; q[0] = ci ? c & 255 : 255; q[1] = ci ? c >> 8 & 255 : 0; q[2] = ci ? c >> 16 & 255 : 255; q[3] = 255; } x += n; } }
            writePNG("test_results\\hands_rle_check.png", SW, SH, img.data()); }
        o += "struct HSAnim { const char* name; int first, count; float fps; };\nstatic const HSAnim HS_ANIMS[] = {"; for (auto& a : anims) { snprintf(b, sizeof b, "{\"%s\",%d,%d,%.1ff},", a.name.c_str(), a.first, a.count, a.fps); o += b; } o += "};\n";
        o += "enum {"; for (auto& a : anims) { std::string up = a.name; for (auto& ch : up) ch = (char)toupper(ch); o += " HA_" + up + ","; } o += " HA_COUNT };\n";
        snprintf(b, sizeof b, "static const u8 HS_RLE[%d] = {\n", (int)rle.size()); o += b; for (size_t i = 0; i < rle.size(); i++) { snprintf(b, sizeof b, "%d,", rle[i]); o += b; if (i % 40 == 39) o += "\n"; } o += "};\n";
        FILE* f = fopen("src\\sprites.inc", "wb"); if (!f) { LOG("can't write src\\sprites.inc"); return 1; } fwrite(o.data(), 1, o.size(), f); fclose(f); LOG("sprites.inc: %d frames, %d bytes of runs", (int)shots.size(), (int)rle.size()); }
    remove("obj\\rebake");   // baked: later builds use src\sprites.inc as it is (make obj\rebake again to re-bake)
    if (g_log) fclose(g_log); return 0;
}
