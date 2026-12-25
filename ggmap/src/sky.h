// sky.h - the skies of the picked game: which there are, which one the map uses, and what each of their layers does at a moment.
// Quake 3's family, Doom 3 and Quake 4 describe them in shaders, Quake has a texture with two layers, the others name six pictures
#pragma once
#include "game.h"
#include "vk.h"

struct SkyPic { Pic p; bool clamp = false; int gpu = -1; };
struct SkyLayer { int kind = 100; std::vector<int> pics; float fps = 0; int src = 1, dst = 0; bool wide = false; SkyStage st; };   // kind as in shaders\sky.frag: 10 sides of a box, 20 of a cube map, 30 Cocaine Diesel, 40 Quake, 100 + height clouds
struct Sky { char type = 0; std::string id, name; int state = 0; /* 0 not read, 1 there, 2 nothing to show */ bool moves = false, thumbed = false; std::vector<SkyPic> pics; std::vector<SkyLayer> layers; std::vector<u32> thumb; };   // type: s shader, b six pictures, t Quake texture, c Cocaine Diesel
static std::vector<Sky> g_skies; static u32 g_skyRev = 0; static size_t g_skyMats = 0; static bool g_skyOn = true, g_skyMove = true; static double g_skyT = 0;
static const int THW = 146, THH = 82;

// ---- which there are ----
static bool shaderSkies(int g) { return q3Like(g) || g == G_D3 || g == G_Q4; }
static bool keySkies(int g) { return g == G_Q2 || g == G_HL || g == G_HL2; }
static const char* skyKey(int g) { return g == G_Q1 || g == G_Q2 ? "sky" : "skyname"; }
static bool quakeSkyTex(const Material& m) { if (m.folder == "#" || (m.name.find("sky") == std::string::npos && m.name.find("SKY") == std::string::npos && m.name.find("Sky") == std::string::npos)) return false; return !m.tool && m.folder != "#" && lower(m.name.substr(m.name.find_last_of('/') + 1)).compare(0, 3, "sky") == 0; }   // Quake decides by the name alone
struct SkyShow { std::vector<int> used; std::vector<SkyPass> pass; int back = -1; } SS;   // used: which skies the 3D view needs, faces keep the place in this list
static void skyFree(Sky& s) { for (auto& p : s.pics) if (p.gpu >= 0) { imgFree(V.sky[p.gpu].img); V.skyFree.push_back(p.gpu); } s.pics.clear(); s.layers.clear(); s.state = 0; }
static void skyList() {
    const int g = GI.game; size_t mats = 0; if (g == G_Q1) for (auto& m : g_mats) if (quakeSkyTex(m)) mats += m.missing ? 1 : 4097; if (g_skyRev == g_gameRev && g_skyMats == mats) return; g_skyRev = g_gameRev; g_skyMats = mats; for (auto& s : g_skies) skyFree(s); g_skies.clear(); SS.used.clear(); SS.pass.clear(); SS.back = -1; g_rev++; auto add = [&](char t, const std::string& name) { Sky s; s.type = t; s.name = name; s.id = lower(name); for (auto& q : g_skies) if (q.type == t && q.id == s.id) return; g_skies.push_back(s); };
    if (g == G_CD) add('c', "Cocaine Diesel"); if (shaderSkies(g)) { for (auto& s : g_shaders) if (s.second.isSky && s.first.compare(0, 9, "textures/") == 0) add('s', s.second.name.substr(9)); return; }
    if (g == G_Q1) for (auto& m : g_mats) if (quakeSkyTex(m)) add('t', m.name);
    const std::string at = g == G_Q2 ? "env/" : g == G_HL2 ? "materials/skybox/" : "gfx/env/"; if (g == G_Q1 || keySkies(g)) for (auto& f : vList(at, nullptr)) { const std::string e = extOf(f); if (g == G_HL2 ? e != "vmt" : e != "tga" && e != "bmp" && e != "pcx" && e != "png" && e != "jpg" && e != "dds") continue; std::string n = noExt(VF.f[f].name.substr(at.size())); if (n.size() < 3 || lower(n.substr(n.size() - 2)) != "rt") continue; n.resize(n.size() - 2); if (g == G_HL2 && n.size() > 4 && lower(n.substr(n.size() - 4)) == "_hdr" && vHas(at + n.substr(0, n.size() - 4) + "rt.vmt")) continue; if (!n.empty()) add('b', n); }
    std::stable_sort(g_skies.begin(), g_skies.end(), [](const Sky& a, const Sky& b) { return a.type != b.type ? a.type > b.type : a.id < b.id; });
}
static int skyFind(const std::string& name, char type = 0) { std::string l = lower(name); for (size_t i = 0; i < g_skies.size(); i++) if (g_skies[i].id == l && (!type || g_skies[i].type == type)) return (int)i; return -1; }

// ---- reading one ----
static bool skyImage(const std::string& f, Pic& p) { std::string q = imgFind(f); if (q.empty() && vHas(f + ".bmp")) q = f + ".bmp"; return !q.empty() && readPic("game:" + q, p); }
static bool skySides(Sky& s, const std::string& base, bool vmt, bool native, bool quake) {   // six pictures. One that is missing stays black, as in the games
    static const char* const E[3][6] = { { "rt", "bk", "lf", "ft", "up", "dn" }, { "_forward", "_left", "_back", "_right", "_up", "_down" }, { "_px", "_py", "_nx", "_ny", "_pz", "_nz" } }; int any = 0;
    auto tryIt = [&](int set, const char* sep, int kind) { if (any) return; bool there = false; /* _up belongs to more than one way of naming them */ for (int i = 0; i < 4; i++) { const std::string n = base + sep + E[set][i]; there |= !imgFind(n).empty() || vHas(n + (vmt ? ".vmt" : ".bmp")); } if (there) for (int i = 0; i < 6; i++) { SkyPic p; p.clamp = true; std::string n = base + sep + E[set][i]; bool ok; if (vmt) { Material m; m.file = "game:" + n + ".vmt"; ok = vHas(n + ".vmt") && readVmt(m, p.p); } else ok = skyImage(n, p.p); if (!ok) continue; SkyLayer l; l.kind = kind + i; l.pics.push_back((int)s.pics.size()); l.wide = vmt && p.p.w == p.p.h * 2 && i < 4; s.pics.push_back(std::move(p)); s.layers.push_back(l); any++; } };
    if (vmt) tryIt(0, "", 10); else if (native) tryIt(2, "", 20); else if (quake) { tryIt(0, "", 10); tryIt(0, "_", 10); } else { tryIt(0, "_", 10); tryIt(1, "", 10); tryIt(2, "", 20); tryIt(0, "", 10); } return any > 0;
}
static void skyRead(Sky& s) {
    if (s.state) return; s.state = 2; s.moves = false; const int g = GI.game; if (s.type == 'c') { SkyLayer l; l.kind = 30; s.layers.push_back(l); s.moves = true; s.state = 1; return; }
    if (s.type == 'b') { if (skySides(s, (g == G_Q2 ? "env/" : g == G_HL2 ? "materials/skybox/" : "gfx/env/") + s.name, g == G_HL2, false, true)) s.state = 1; return; }
    if (s.type == 't') {   // the right half is the back, the left half floats in front of it where it is not black
        int k = matFind(s.name); if (k < 0) return; loadMat(k); const Pic& p = g_mats[k].pic; if (g_mats[k].missing || p.w < 2 || p.h < 1) return; const int w = p.w / 2; for (int half = 1; half >= 0; half--) { SkyPic q; q.p.w = w; q.p.h = p.h; q.p.px.resize((size_t)w * p.h); for (int y = 0; y < p.h; y++) for (int x = 0; x < w; x++) { u32 c = p.px[(size_t)y * p.w + x + half * w]; q.p.px[(size_t)y * w + x] = half ? c | 0xFF000000u : (c & 0xFFFFFF) ? c | 0xFF000000u : 0; } SkyLayer l; l.kind = 40; l.pics.push_back((int)s.pics.size()); l.fps = half ? 8.f : 16.f; if (!half) { l.src = 6; l.dst = 7; } s.pics.push_back(std::move(q)); s.layers.push_back(l); } s.moves = true; s.state = 1; return;
    }
    auto it = g_shaders.find("textures/" + s.id); if (it == g_shaders.end()) return; const GShader& sh = it->second; if (!sh.sky.empty()) skySides(s, sh.sky, false, false, false);
    for (auto& st : sh.st) {
        if (st.skip) continue; if (!st.cube.empty()) { size_t n = s.layers.size(); skySides(s, st.cube, false, st.native, false); for (size_t i = n; i < s.layers.size(); i++) { s.layers[i].src = st.src; s.layers[i].dst = st.dst; } continue; } if (GI.game == G_D3 || GI.game == G_Q4) continue;   // the other stages there are not made for a sky
        SkyLayer l; l.kind = 100 + (int)std::min(1e6f, sh.cloudH); l.st = st; l.src = st.src; l.dst = st.dst; l.fps = st.fps; for (auto& f : st.pics) { SkyPic p; if (f == "*white") { p.p.w = p.p.h = 4; p.p.px.assign(16, 0xFFFFFFFFu); } else if (!skyImage(f, p.p)) continue; l.pics.push_back((int)s.pics.size()); s.pics.push_back(std::move(p)); } if (l.pics.empty()) continue;
        s.moves |= st.wave || (l.pics.size() > 1 && st.fps > 0); for (auto& t : st.tc) s.moves |= t.op == 0 || t.op == 2 || t.op >= 4; s.layers.push_back(l);
    }
    s.state = s.layers.empty() ? 2 : 1;
}

// ---- one moment of it ----
struct SkyTurn { double deg = 0; V3 axis{ 0, 0, 1 }; };   // Quake 2 can spin its box
static SkyTurn skyTurn() { SkyTurn t; if (GI.game != G_Q2 || M.en.empty()) return t; t.deg = atof(getKey(*M.en[0], "skyrotate").c_str()); V3 a; if (sscanf(getKey(*M.en[0], "skyaxis").c_str(), "%lf %lf %lf", &a.x, &a.y, &a.z) == 3 && len(a) > 1e-6) t.axis = norm(a); return t; }
static float skyFrac(double v) { return (float)(v - floor(v)); }
static void skyDraws(const Sky& s, double t, const SkyTurn& turn, std::vector<SkyDraw>& out) {
    out.clear(); for (auto& l : s.layers) {
        SkyDraw d = {}; d.kind = (float)l.kind; d.src = l.src; d.dst = l.dst; d.pic = -1; if (!l.pics.empty()) d.pic = l.pics[l.fps > 0 && l.kind >= 100 ? (size_t)(t * l.fps) % l.pics.size() : 0]; auto set = [](float* o, double a, double b, double c, double w) { o[0] = (float)a; o[1] = (float)b; o[2] = (float)c; o[3] = (float)w; };
        if (l.kind < 30) { Mat m; if (turn.deg != 0) m = rotAxis(turn.axis, fmod(turn.deg * t, 360) * DPI / 180); set(d.a, m.x.x, m.x.y, m.x.z, l.wide); set(d.b, m.y.x, m.y.y, m.y.z, 0); set(d.c, m.z.x, m.z.y, m.z.z, 0); }
        else if (l.kind < 40) { set(d.a, fmod(t, 3600), 0, 0, 0); V3 sun = norm(V3(.42, .42, .80)); set(d.b, sun.x, sun.y, sun.z, 0); set(d.c, 1, 1, 1, 1); }
        else if (l.kind < 100) { const float o = skyFrac(t * l.fps / 128); set(d.a, 1 / 128., 0, o, 0); set(d.b, 0, 1 / 128., o, 0); set(d.c, 1, 1, 1, 1); }
        else {   // the movements one after the other make one matrix
            double a[3] = { 1, 0, 0 }, b[3] = { 0, 1, 0 }, amp = 0, ph = 0; auto by = [&](double m00, double m01, double m10, double m11, double t0, double t1) { for (int i = 0; i < 3; i++) { double p = a[i], q = b[i]; a[i] = p * m00 + q * m10; b[i] = p * m01 + q * m11; } a[2] += t0; b[2] += t1; };
            for (auto& c : l.st.tc) { const float* v = c.v; if (c.op == 0) by(1, 0, 0, 1, skyFrac(v[0] * t), skyFrac(v[1] * t)); else if (c.op == 1) by(v[0], 0, 0, v[1], 0, 0); else if (c.op == 2) { double r = -v[0] * t * DPI / 180, cs = cos(r), sn = sin(r); by(cs, sn, -sn, cs, .5 - .5 * cs + .5 * sn, .5 - .5 * sn - .5 * cs); } else if (c.op == 3) by(v[0], v[1], v[2], v[3], v[4], v[5]); else if (c.op == 4) { double w = skyWave(v, t), p = fabs(w) > 1e-4 ? 1 / w : 1; by(p, 0, 0, p, .5 - .5 * p, .5 - .5 * p); } else { amp = v[2]; ph = skyFrac(v[3] + t * v[4]) * 2 * DPI; } }
            a[2] -= floor(a[2]); b[2] -= floor(b[2]); set(d.a, a[0], a[1], a[2], amp); set(d.b, b[0], b[1], b[2], ph); double w = l.st.wave ? std::max(0.f, std::min(1.f, skyWave(l.st.cw.v, t))) : 1; set(d.c, l.st.col[0] * w, l.st.col[1] * w, l.st.col[2] * w, l.st.alpha);
        }
        out.push_back(d);
    }
}

// ---- the same as shaders\sky.frag, for the small pictures ----
struct Px4 { float v[4]; };
static Px4 skyTexel(const Pic& p, float u, float v, bool clamp) {
    float x = u * p.w - .5f, y = v * p.h - .5f; const float fx = floorf(x), fy = floorf(y); x -= fx; y -= fy; auto wrap = [&](long long i, int n) { return clamp ? (int)std::max(0ll, std::min((long long)n - 1, i)) : (int)(((i % n) + n) % n); }; const long long ix = (long long)fx, iy = (long long)fy; Px4 o = {};
    for (int k = 0; k < 4; k++) { u32 c = p.px[(size_t)wrap(iy + (k >> 1), p.h) * p.w + wrap(ix + (k & 1), p.w)]; float w = (k & 1 ? x : 1 - x) * (k >> 1 ? y : 1 - y); for (int i = 0; i < 4; i++) o.v[i] += w * (c >> (8 * i) & 255) / 255.f; } return o;
}
static float skyHash(float x, float y) { auto fr = [](float v) { return v - floorf(v); }; float a = fr(x * .1031f), b = fr(y * .1031f), c = a, d = a * (b + 33.33f) + b * (c + 33.33f) + c * (a + 33.33f); a += d; b += d; c += d; return fr((a + b) * c); }
static float skyNoise(float x, float y) { float ix = floorf(x), iy = floorf(y), fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); return lerpf(lerpf(skyHash(ix, iy), skyHash(ix + 1, iy), fx), lerpf(skyHash(ix, iy + 1), skyHash(ix + 1, iy + 1), fx), fy); }
static bool skyShade(const SkyDraw& s, const Pic* p, V3 dir, Px4& o) {
    if (s.kind < 30) {
        const bool cube = s.kind > 19.5f; const int f = (int)(s.kind + .5f) - (cube ? 20 : 10); V3 d(dot(V3(s.a[0], s.a[1], s.a[2]), dir), dot(V3(s.b[0], s.b[1], s.b[2]), dir), dot(V3(s.c[0], s.c[1], s.c[2]), dir)); const double x = fabs(d.x), y = fabs(d.y), z = fabs(d.z); const int side = z >= x && z >= y ? (d.z > 0 ? 4 : 5) : x >= y ? (d.x > 0 ? 0 : 2) : (d.y > 0 ? 1 : 3); if (side != f || !p) return false; double u, v; const double m = f > 3 ? z : f & 1 ? y : x;
        if (!cube) { u = f == 0 ? -d.y : f == 1 ? d.x : f == 2 ? d.y : f == 3 ? -d.x : -d.y; v = f < 4 ? -d.z : f == 4 ? d.x : -d.x; } else { u = f == 0 ? -d.z : f == 2 ? d.z : f == 5 ? -d.x : d.x; v = f == 1 ? d.z : f == 3 ? -d.z : -d.y; }
        u = u / m * .5 + .5; v = v / m * .5 + .5; if (s.a[3] > .5f) v = std::min(v * 2, 1.); o = skyTexel(*p, (float)u, (float)v, true); o.v[3] = 1; return true;
    }
    V3 d = norm(dir); if (s.kind < 31) {
        double iz = 1 / std::max(d.z, .02); float px = (float)(d.x * iz * .9), py = (float)(d.y * iz * .9), v = 0, k = .5f, sc = 1.4f, wx = .09f * s.a[0], wy = -.07f * s.a[0]; for (int i = 0; i < 5; i++) { float q = 1 + i * .35f; v += k * skyNoise(px * sc + wx * q + v * 2.6f, py * sc + wy * q + v * 2.6f); k *= .5f; sc *= 2.03f; } auto ss = [](float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); };
        float sun = powf((float)std::max(dot(d, V3(s.b[0], s.b[1], s.b[2])), 0.), 66), c = lerpf(.27f, .95f, std::min(sun * 1.6f, 1.f)), cover = ss(.30f, .66f, v) * ss(0, .35f, (float)d.z); c = lerpf(c, .10f, cover * .92f); o = { { c, c, c, 1 } }; return true;
    }
    if (!p) return false; double a, b; if (s.kind < 41) { V3 q(d.x, d.y, d.z * 3); double l = 378 / len(q); a = q.x * l; b = q.y * l; } else { if (d.z < 0 && -d.z >= std::max(fabs(d.x), fabs(d.y))) return false; const double R = 4096, h = s.kind - 100, z = d.z * R; V3 q = d * (sqrt(z * z + 2 * R * h + h * h) - z); q.z += R; q = norm(q); a = acos(q.x); b = acos(q.y); }
    double u = s.a[0] * a + s.a[1] * b + s.a[2], v = s.b[0] * a + s.b[1] * b + s.b[2]; if (s.a[3] != 0) { u += sin((d.x + d.z) * 12.566 + s.b[3]) * s.a[3]; v += sin(d.y * 12.566 + s.b[3]) * s.a[3]; } o = skyTexel(*p, (float)u, (float)v, false); for (int i = 0; i < 4; i++) o.v[i] *= s.c[i]; return true;
}
static void skyBlend(float* dst, const Px4& s, int fs, int fd) {   // what the graphics card does with the two colors
    float r[3]; for (int i = 0; i < 3; i++) { auto f = [&](int k) { switch (k) { case 0: return 0.f; case 2: return s.v[i]; case 3: return 1 - s.v[i]; case 4: return dst[i]; case 5: return 1 - dst[i]; case 6: return s.v[3]; case 7: return 1 - s.v[3]; case 9: return 0.f; default: return 1.f; } }; r[i] = sat(s.v[i] * f(fs) + dst[i] * f(fd)); } for (int i = 0; i < 3; i++) dst[i] = r[i];
}
static u32 skyColor(const std::vector<SkyDraw>& ds, const std::vector<const Pic*>& pics, V3 dir) { float c[3] = {}; for (auto& d : ds) { Px4 o; if (skyShade(d, d.pic >= 0 ? pics[d.pic] : nullptr, dir, o)) skyBlend(c, o, d.src, d.dst); } return packRGBA(c[0], c[1], c[2], 1); }
static Pic skySmall(const Pic& p, int most) { Pic o = p; while (o.w > most && o.h > most / 2 && o.h > 1) { Pic q; q.w = o.w / 2; q.h = o.h / 2; q.px.resize((size_t)q.w * q.h); for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { u32 r = 0; for (int k = 0; k < 4; k++) { u32 s = 2; for (int i = 0; i < 4; i++) s += o.px[(size_t)(y * 2 + (i >> 1)) * o.w + x * 2 + (i & 1)] >> (8 * k) & 255; r |= (s / 4) << (8 * k); } q.px[(size_t)y * q.w + x] = r; } o = std::move(q); } return o; }
static void skyRender(Sky& s, int w, int h, std::vector<u32>& out) {   // looking a little up
    std::vector<SkyDraw> ds; skyDraws(s, 3, SkyTurn(), ds); std::vector<Pic> small_; for (auto& p : s.pics) small_.push_back(skySmall(p.p, 256)); std::vector<const Pic*> ps; for (auto& p : small_) ps.push_back(&p); const double yaw = 35 * DPI / 180, pitch = 20 * DPI / 180; V3 f(cos(yaw) * cos(pitch), sin(yaw) * cos(pitch), sin(pitch)), r(sin(yaw), -cos(yaw), 0), u = cross(r, f); out.resize((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) out[(size_t)y * w + x] = skyColor(ds, ps, f + r * ((x + .5) / w * 2 - 1) + u * ((1 - (y + .5) / h * 2) * h / w));
}
static std::vector<char> g_skyKeep;   // the ones the map shows right now
static void skyThumb(int i) { Sky& s = g_skies[i]; if (s.thumbed) return; const bool was = s.state == 1; skyRead(s); s.thumbed = true; if (s.state == 1) { skyRender(s, THW, THH, s.thumb); if (!was && !(i < (int)g_skyKeep.size() && g_skyKeep[i])) skyFree(s); } }
static bool skyTexPic(const std::string& shader, Pic& p) {   // the texture of a sky shader that names no picture for editors
    Sky s; s.type = 's'; s.id = shader.compare(0, 9, "textures/") ? shader : shader.substr(9); skyRead(s); p.w = p.h = 128; if (s.state != 1) { p.px.assign(128 * 128, 0xFF000000u); return g_shaders.count("textures/" + s.id) != 0; } skyRender(s, 128, 128, p.px); return true;
}

// ---- which one the map uses ----
static void say(const char* f, ...); static std::vector<FaceRef> selF(bool brushesToo);
static bool skyShaderMat(const Material& m) { auto it = g_shaders.find("textures/" + lower(m.name)); return it != g_shaders.end() && it->second.isSky; }
static bool isSkyFace(const Face& f) {
    const Material& m = g_mats[f.t.mat]; if (m.name == "tools/sky") return true; const int g = GI.game; if (shaderSkies(g)) return skyShaderMat(m); if (g == G_Q1) return quakeSkyTex(m); return g == G_Q2 && (f.t.flags & 4);
}
static std::string skyDefault() { return GI.game == G_Q2 ? "unit1_" : GI.game == G_HL ? "desert" : GI.game == G_HL2 ? "sky_day01_01" : ""; }
static int skyCurrent() {   // -1: none, or it is not there
    skyList(); if (g_skies.empty() || M.en.empty()) return -1; const int g = GI.game; if (g == G_CD) return 0; const Ent& w = *M.en[0]; if (keySkies(g)) { std::string k = getKey(w, skyKey(g)); return skyFind(k.empty() ? skyDefault() : k); }
    if (g == G_Q1) { std::string k = getKey(w, "sky"); if (!k.empty()) return skyFind(k, 'b'); } const char t = g == G_Q1 ? 't' : 's'; std::string p = skyPicked(g); if (!p.empty()) { int k = skyFind(p, t); if (k >= 0) return k; }
    bool tool = false; for (auto& b : M.br) if (!b->hidden) for (auto& f : b->f) { if (!isSkyFace(f)) continue; const std::string& n = g_mats[f.t.mat].name; if (n == "tools/sky") { tool = true; continue; } int k = skyFind(n, t); if (k >= 0) return k; } return tool ? skyFind(g == G_Q1 ? "sky1" : "skies/blacksky", t) : -1;
}
static int skyOfFace(const Face& f, int cur) { const Material& m = g_mats[f.t.mat]; if (m.name == "tools/sky") return cur; if (shaderSkies(GI.game)) return skyFind(m.name, 's'); if (GI.game == G_Q1 && getKey(*M.en[0], "sky").empty()) return skyFind(m.name, 't'); return cur; }
static int skyFaces() { int n = 0; for (auto& b : M.br) for (auto& f : b->f) n += isSkyFace(f); return n; }
static void skyPick(int i) {   // this one for the whole map
    if (i < 0 || i >= (int)g_skies.size()) return; const Sky s = g_skies[i]; const int g = GI.game; if (s.type == 'c') { say("Cocaine Diesel has this one sky, there is nothing to pick"); return; } pushUndo("sky"); int n = 0; Ent& w = edE(0);
    if (s.type == 'b') { setKey(w, skyKey(g), s.name); n = skyFaces(); }
    else { if (g == G_Q1) setKey(w, "sky", ""); setKey(w, "_ggsky", std::to_string(g) + " " + s.name); int m = s.type == 't' ? matFind(s.name) : -1; if (m < 0) m = matFind("tools/sky"); /* it is written under the picked name */ for (size_t b = 0; b < M.br.size(); b++) for (size_t k = 0; k < M.br[b]->f.size(); k++) if (isSkyFace(M.br[b]->f[k])) { n++; if (M.br[b]->f[k].t.mat != m) ed(b).f[k].t.mat = m; } }
    g_rev++; if (n) say("%s, on %d faces", s.name.c_str(), n); else say("%s. No face shows it yet: select the ones that should and press On the selection", s.name.c_str());
}
static void skyOnSel() {
    auto fs = selF(true); if (fs.empty()) { say("Select the faces or brushes that should be sky"); return; } skyList(); const int cur = skyCurrent(); int m = matFind("tools/sky"); if (cur >= 0 && (g_skies[cur].type == 't' || (g_skies[cur].type == 's' && skyPicked(GI.game).empty()))) { int k = matFind(g_skies[cur].name); if (k >= 0) m = k; } pushUndo("sky faces"); for (auto& r : fs) ed(r.b).f[r.f].t.mat = m; g_rev++; say("%d faces are sky now", (int)fs.size());
}

// ---- on the graphics card ----
static int skyUse(int i) { if (i < 0) return -1; for (size_t k = 0; k < SS.used.size(); k++) if (SS.used[k] == i) return (int)k; skyRead(g_skies[i]); if (g_skies[i].state != 1) return -1; SS.used.push_back(i); return (int)SS.used.size() - 1; }
static void skyDone() { g_skyKeep.assign(g_skies.size(), 0); for (int i : SS.used) g_skyKeep[i] = 1; for (size_t i = 0; i < g_skies.size(); i++) if (!g_skyKeep[i] && g_skies[i].state == 1) skyFree(g_skies[i]); }
static bool skyMoves() { if (!g_skyOn || !g_skyMove) return false; for (int i : SS.used) if (i < (int)g_skies.size() && (g_skies[i].moves || (g_skies[i].type == 'b' && skyTurn().deg != 0))) return true; return false; }
static bool skySync() {   // every frame
    const SkyTurn turn = skyTurn(); SS.pass.resize(SS.used.size()); for (size_t k = 0; k < SS.used.size(); k++) { Sky& s = g_skies[SS.used[k]]; for (auto& p : s.pics) if (p.gpu < 0) { if (V.skyFree.empty()) { p.gpu = (int)V.sky.size(); V.sky.push_back(GTex()); } else { p.gpu = V.skyFree.back(); V.skyFree.pop_back(); } if (!uploadTo(V.sky[p.gpu], p.p.w, p.p.h, p.p.px.data(), p.clamp ? V.sClamp : V.sLin)) return false; } skyDraws(s, g_skyT, turn, SS.pass[k].d); for (auto& d : SS.pass[k].d) d.pic = d.pic >= 0 ? s.pics[d.pic].gpu : -1; } return true;
}
