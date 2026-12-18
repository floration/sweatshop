// model.h - props from goochie's model packs: glTF binary (.glb) files read at run time from the "models" folder next to
// the exe, textures from inside the .glb (or the "textures" folder beside it). Nothing here is embedded in the exe.
// A model becomes a list of textured triangles in its own space, re-centred so its footprint is centred on x/z = 0 and
// it stands on y = 0. The scene places it (box lines with "model <file> scale <s>"), the baker ray-traces those triangles
// with their textures, and the world mesh turns them into PS1 polygons with an 8-bit texture page in VRAM.
#pragma once
#include "base.h"
#include <windows.h>
#include <wincodec.h>
#include <map>

// ---- a small JSON reader (enough for glTF) ----
struct JV {
    int t = 0; double n = 0; std::string s; std::vector<JV> a; std::vector<std::pair<std::string, JV>> o;   // t: 0 null, 1 number, 2 string, 3 array, 4 object, 5 bool
    const JV* get(const char* k) const { for (auto& p : o) if (p.first == k) return &p.second; return nullptr; }
    double num(const char* k, double d) const { const JV* v = get(k); return v && (v->t == 1 || v->t == 5) ? v->n : d; }
    std::string str(const char* k) const { const JV* v = get(k); return v && v->t == 2 ? v->s : std::string(); }
    int size() const { return (int)a.size(); }
};
struct JParse {
    const char* p; const char* e; bool bad = false;
    void ws() { while (p < e && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++; }
    JV val() {
        ws(); JV v; if (p >= e) { bad = true; return v; }
        char c = *p;
        if (c == '{') { p++; v.t = 4; ws(); if (p < e && *p == '}') { p++; return v; }
            while (p < e && !bad) { ws(); JV k = val(); ws(); if (p >= e || *p != ':') { bad = true; break; } p++; JV x = val(); v.o.push_back(std::make_pair(k.s, x)); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == '}') { p++; break; } bad = true; } return v; }
        if (c == '[') { p++; v.t = 3; ws(); if (p < e && *p == ']') { p++; return v; }
            while (p < e && !bad) { v.a.push_back(val()); ws(); if (p < e && *p == ',') { p++; continue; } if (p < e && *p == ']') { p++; break; } bad = true; } return v; }
        if (c == '"') { p++; v.t = 2; while (p < e && *p != '"') { if (*p == '\\' && p + 1 < e) { p++; char q = *p; if (q == 'n') v.s += '\n'; else if (q == 't') v.s += '\t'; else if (q == 'u') { p += 4; v.s += '?'; } else v.s += q; } else v.s += *p; p++; } p++; return v; }
        if (c == 't') { v.t = 5; v.n = 1; p += 4; return v; }
        if (c == 'f') { v.t = 5; v.n = 0; p += 5; return v; }
        if (c == 'n') { p += 4; return v; }
        char* end = 0; v.t = 1; v.n = strtod(p, &end); if (end == p) { bad = true; p++; } else p = end; return v;
    }
};

// ---- column-major 4x4 (glTF's convention) ----
struct M4 { float m[16]; };
static M4 m4id() { M4 r = {}; r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1; return r; }
static M4 m4mul(const M4& a, const M4& b) { M4 r = {}; for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) { float s = 0; for (int k = 0; k < 4; k++) s += a.m[k * 4 + rr] * b.m[c * 4 + k]; r.m[c * 4 + rr] = s; } return r; }
static vec3 m4pt(const M4& a, vec3 p) { return V(a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z + a.m[12], a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z + a.m[13], a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z + a.m[14]); }
static vec3 m4dir(const M4& a, vec3 p) { return V(a.m[0] * p.x + a.m[4] * p.y + a.m[8] * p.z, a.m[1] * p.x + a.m[5] * p.y + a.m[9] * p.z, a.m[2] * p.x + a.m[6] * p.y + a.m[10] * p.z); }
static M4 m4trs(const JV& node) {
    const JV* mt = node.get("matrix"); if (mt && mt->size() == 16) { M4 r; for (int i = 0; i < 16; i++) r.m[i] = (float)mt->a[i].n; return r; }
    float tx = 0, ty = 0, tz = 0, qx = 0, qy = 0, qz = 0, qw = 1, sx = 1, sy = 1, sz = 1;
    if (const JV* t = node.get("translation")) if (t->size() == 3) { tx = (float)t->a[0].n; ty = (float)t->a[1].n; tz = (float)t->a[2].n; }
    if (const JV* q = node.get("rotation")) if (q->size() == 4) { qx = (float)q->a[0].n; qy = (float)q->a[1].n; qz = (float)q->a[2].n; qw = (float)q->a[3].n; }
    if (const JV* s = node.get("scale")) if (s->size() == 3) { sx = (float)s->a[0].n; sy = (float)s->a[1].n; sz = (float)s->a[2].n; }
    M4 r = m4id();
    r.m[0] = (1 - 2 * (qy * qy + qz * qz)) * sx; r.m[1] = (2 * (qx * qy + qz * qw)) * sx; r.m[2] = (2 * (qx * qz - qy * qw)) * sx;
    r.m[4] = (2 * (qx * qy - qz * qw)) * sy; r.m[5] = (1 - 2 * (qx * qx + qz * qz)) * sy; r.m[6] = (2 * (qy * qz + qx * qw)) * sy;
    r.m[8] = (2 * (qx * qz + qy * qw)) * sz; r.m[9] = (2 * (qy * qz - qx * qw)) * sz; r.m[10] = (1 - 2 * (qx * qx + qy * qy)) * sz;
    r.m[12] = tx; r.m[13] = ty; r.m[14] = tz; return r;
}

// ---- PNG / JPEG through Windows' own codecs ----
static bool decodeImageWIC(const u8* data, size_t n, const std::wstring* file, std::vector<u32>& px, int& w, int& h) {
    IWICImagingFactory* f = 0; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
    IWICStream* st = 0; IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* cv = 0; bool ok = false;
    HRESULT hr = file ? f->CreateDecoderFromFilename(file->c_str(), 0, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &d)
                      : (SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromMemory((BYTE*)data, (DWORD)n)) ? f->CreateDecoderFromStream(st, 0, WICDecodeMetadataCacheOnDemand, &d) : E_FAIL);
    if (SUCCEEDED(hr) && SUCCEEDED(d->GetFrame(0, &fr)) && SUCCEEDED(f->CreateFormatConverter(&cv)) && SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
        UINT W, H; cv->GetSize(&W, &H); w = (int)W; h = (int)H; px.resize((size_t)w * h); ok = SUCCEEDED(cv->CopyPixels(0, W * 4, W * H * 4, (BYTE*)px.data())); }
    if (cv) cv->Release(); if (fr) fr->Release(); if (d) d->Release(); if (st) st->Release(); f->Release(); return ok;
}

// an image a model uses (RGBA, R in the low byte like RGBc), shrunk to at most 512 on a side - plenty for 320x240
struct MImage { std::string name; int w = 0, h = 0; std::vector<u32> px; u32 key = 0; };
// a triangle in model space: positions, vertex normals, UVs, which image (-1 = none) and the material's colour factor
struct MTri { vec3 p[3], n[3]; float uv[3][2]; int img = -1; vec3 tint = { 1, 1, 1 }; };
struct Model { std::string file, err; bool ok = false; std::vector<MTri> tris; vec3 mn = { 0, 0, 0 }, mx = { 0, 0, 0 }; };

struct ModelLib {
    std::string dir = "models", texDir = "textures";
    std::vector<std::string> files;                 // every .glb in the models folder (for the editor's picker)
    std::map<std::string, Model> models; std::vector<MImage> images;
    static std::string category(const std::string& f) { std::string s = f; size_t d = s.rfind('.'); if (d != std::string::npos) s = s.substr(0, d); size_t e = s.find("_etx"); if (e != std::string::npos) s = s.substr(0, e); for (char& c : s) if (c == '_') c = ' '; return s; }
    // where each .glb was found. Forgiving about layout: models\, models\<any>\, and <any>\models\ next to the exe
    // (so the zip's own top folder, e.g. Textures\models\, works when dropped in as it is)
    std::map<std::string, std::string> where; bool scanned = false;
    static std::vector<std::string> subdirs(const std::string& d) { std::vector<std::string> o; WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((d.empty() ? std::string("*") : d + "\\*").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) { do if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && fd.cFileName[0] != '.') o.push_back(d.empty() ? std::string(fd.cFileName) : d + "\\" + fd.cFileName); while (FindNextFileA(h, &fd)); FindClose(h); } return o; }
    void scanDir(const std::string& d) { WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((d + "\\*.glb").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) { do { std::string f = fd.cFileName; if (!where.count(f)) { where[f] = d + "\\" + f; files.push_back(f); } } while (FindNextFileA(h, &fd)); FindClose(h); } }
    void scan() {
        files.clear(); where.clear(); scanned = true; scanDir(dir); for (auto& s : subdirs(dir)) scanDir(s);
        for (auto& top : subdirs("")) { if (_stricmp(top.c_str(), dir.c_str()) == 0) continue; for (auto& s : subdirs(top)) { size_t k = s.find_last_of('\\'); if (_stricmp(s.c_str() + k + 1, "models") == 0) { scanDir(s); for (auto& s2 : subdirs(s)) scanDir(s2); } } }
        std::sort(files.begin(), files.end());
        LOG("models: %d .glb files found (models\\ next to the exe, or any <folder>\\models\\)", (int)files.size());
    }
    std::string pathOf(const std::string& f) { if (!scanned) scan(); auto it = where.find(f); return it != where.end() ? it->second : dir + "\\" + f; }
    std::vector<std::string> categories() const { std::vector<std::string> c; for (auto& f : files) { std::string k = category(f); if (std::find(c.begin(), c.end(), k) == c.end()) c.push_back(k); } return c; }
    int addImage(const std::string& name, std::vector<u32>& px, int w, int h) {
        while (w > 512 || h > 512) { int nw = tmax(1, w / 2), nh = tmax(1, h / 2); std::vector<u32> q((size_t)nw * nh);
            for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) { int r = 0, g = 0, b = 0, a = 0; for (int k = 0; k < 4; k++) { u32 c = px[(size_t)tmin(h - 1, y * 2 + k / 2) * w + tmin(w - 1, x * 2 + k % 2)]; r += c & 255; g += c >> 8 & 255; b += c >> 16 & 255; a += c >> 24; }
                q[(size_t)y * nw + x] = (u32)(r / 4) | (u32)(g / 4) << 8 | (u32)(b / 4) << 16 | (u32)(a / 4) << 24; }
            px.swap(q); w = nw; h = nh; }
        u32 key = fnvHash(px.data(), px.size() * 4); for (size_t i = 0; i < images.size(); i++) if (images[i].key == key && images[i].w == w) return (int)i;   // the packs embed the same atlas in many models
        MImage m; m.name = name; m.w = w; m.h = h; m.px.swap(px); m.key = key; images.push_back(std::move(m)); return (int)images.size() - 1;
    }
    static u32 fnvHash(const void* d, size_t n) { const u8* p = (const u8*)d; u32 h = 2166136261u; for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 16777619u; } return h; }
    // texture colour (sRGB 0..1) at uv, nearest texel, wrapping
    vec3 sample(int img, float u, float v) const {
        if (img < 0 || img >= (int)images.size()) return V(.6f, .6f, .6f); const MImage& m = images[img]; u -= floorf(u); v -= floorf(v);
        int x = tclamp((int)(u * m.w), 0, m.w - 1), y = tclamp((int)(v * m.h), 0, m.h - 1); u32 c = m.px[(size_t)y * m.w + x]; return V((c & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c >> 16 & 255) / 255.0f);
    }
    const Model* get(const std::string& file) {
        if (file.empty()) return nullptr; auto it = models.find(file); if (it != models.end()) return &it->second;
        Model& m = models[file]; m.file = file; load(m); if (!m.ok) LOG("model %s: %s", file.c_str(), m.err.c_str()); return &m;
    }
    // Wavefront .obj (with its .mtl): v / vt / vn / f, polygons fanned into triangles. The colour texture is the mtl's
    // map_Kd looked up beside the .obj (by file name), else <name>.png beside it, else in textures\.
    void loadObj(Model& md, const std::string& path) {
        FILE* f = fopen(path.c_str(), "rb"); if (!f) { md.err = "missing (" + path + ")"; return; }
        std::string txt; { char b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) txt.append(b, n); } fclose(f);
        std::string mdir = path.substr(0, path.find_last_of('\\')), base = path.substr(0, path.size() - 4);
        std::vector<vec3> P, N; std::vector<float> T; std::map<std::string, int> matImg; int curImg = -1; std::string curMat;
        auto loadImg = [&](const std::string& mapKd) -> int {
            std::vector<std::string> tries; if (!mapKd.empty()) { size_t s = mapKd.find_last_of("/\\"); std::string nm = s == std::string::npos ? mapKd : mapKd.substr(s + 1); tries.push_back(mdir + "\\" + nm); tries.push_back(texDir + "\\" + nm); }
            tries.push_back(base + ".png"); size_t s2 = base.find_last_of('\\'); tries.push_back(texDir + "\\" + base.substr(s2 + 1) + ".png");
            // mtl files often point at the author's own disk (C:/Users/someone/Downloads/Head (2).png): then take the image
            // beside the model that shares the most of its name (PSX_BoneSkull.obj -> BoneSkull_128px.png), previews last
            { auto low = [](std::string s) { for (char& ch : s) ch = (char)tolower((unsigned char)ch); return s; }; std::string stem = low(base.substr(s2 + 1));
              std::vector<std::string> toks; { std::string cur; for (char ch : stem + "_") { if (ch == '_' || ch == '-' || ch == ' ' || ch == '.') { if (cur.size() >= 4) toks.push_back(cur); cur.clear(); } else cur += ch; } }
              std::vector<std::pair<int, std::string>> cand; for (const char* ext : { "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.tga" }) { WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA((mdir + "\\" + ext).c_str(), &fd);
                  if (h == INVALID_HANDLE_VALUE) continue; do { std::string nm = low(fd.cFileName); int sc = 0; for (auto& t : toks) if (nm.find(t) != std::string::npos) sc += (int)t.size();
                      if (nm.find("_pre") != std::string::npos || nm.find("preview") != std::string::npos || nm.find("thumb") != std::string::npos) sc -= 100; if (sc > 0) cand.push_back({ -sc, mdir + "\\" + fd.cFileName }); } while (FindNextFileA(h, &fd)); FindClose(h); }
              std::sort(cand.begin(), cand.end()); for (auto& c : cand) tries.push_back(c.second); }
            for (auto& t : tries) { std::vector<u32> px; int w = 0, h = 0; std::wstring wt(t.begin(), t.end()); if (decodeImageWIC(0, 0, &wt, px, w, h)) { LOG("model %s: texture %s", base.c_str(), t.c_str()); return addImage(t, px, w, h); } }
            LOG("model %s: no texture found (mtl says \"%s\")", base.c_str(), mapKd.c_str()); return -1; };
        auto lines = [](const std::string& s, auto fn) { size_t i = 0; while (i < s.size()) { size_t e = s.find_first_of("\r\n", i); if (e == std::string::npos) e = s.size(); if (e > i) fn(s.substr(i, e - i)); i = e + 1; } };
        lines(txt, [&](const std::string& ln) {
            const char* c = ln.c_str(); while (*c == ' ' || *c == '\t') c++;
            if (!strncmp(c, "mtllib ", 7)) { std::string mf = c + 7; FILE* m = fopen((mdir + "\\" + mf).c_str(), "rb"); if (!m) return; std::string mt; char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, m)) > 0) mt.append(b, n); fclose(m);
                std::string name; lines(mt, [&](const std::string& l2) { const char* d = l2.c_str(); while (*d == ' ' || *d == '\t') d++;
                    if (!strncmp(d, "newmtl ", 7)) { name = d + 7; matImg[name] = -2; } else if (!strncmp(d, "map_Kd ", 7) && !name.empty()) matImg[name] = loadImg(d + 7); }); }
            else if (!strncmp(c, "usemtl ", 7)) { curMat = c + 7; auto it = matImg.find(curMat); if (it == matImg.end() || it->second == -2) matImg[curMat] = loadImg(""); curImg = matImg[curMat]; }
            else if (c[0] == 'v' && c[1] == ' ') { float x = 0, y = 0, z = 0; sscanf(c + 2, "%f %f %f", &x, &y, &z); P.push_back(V(x, y, z)); }
            else if (c[0] == 'v' && c[1] == 't') { float u = 0, v = 0; sscanf(c + 3, "%f %f", &u, &v); T.push_back(u); T.push_back(1 - v); }   // obj's v runs up, the images' down
            else if (c[0] == 'v' && c[1] == 'n') { float x = 0, y = 0, z = 0; sscanf(c + 3, "%f %f %f", &x, &y, &z); N.push_back(V(x, y, z)); }
            else if (c[0] == 'f' && c[1] == ' ') {
                struct FV { int p = -1, t = -1, n = -1; }; std::vector<FV> fv; const char* q = c + 2;
                while (*q) { while (*q == ' ' || *q == '\t') q++; if (!*q) break; FV v; int k = 0; long a[3] = { 0, 0, 0 };
                    while (*q && *q != ' ' && *q != '\t') { if (*q == '/') { k++; q++; continue; } char* e; long x = strtol(q, &e, 10); if (e == q) { q++; continue; } if (k < 3) a[k] = x; q = e; }
                    auto res = [](long i, size_t n) { return i > 0 ? (int)i - 1 : i < 0 ? (int)n + (int)i : -1; };
                    v.p = res(a[0], P.size()); v.t = res(a[1], T.size() / 2); v.n = res(a[2], N.size()); fv.push_back(v); }
                for (size_t i = 1; i + 1 < fv.size(); i++) { MTri t; t.img = curImg; FV vv[3] = { fv[0], fv[i], fv[i + 1] }; bool ok = true;
                    for (int j = 0; j < 3; j++) { if (vv[j].p < 0 || vv[j].p >= (int)P.size()) { ok = false; break; } t.p[j] = P[vv[j].p]; t.uv[j][0] = vv[j].t >= 0 && vv[j].t * 2 + 1 < (int)T.size() ? T[vv[j].t * 2] : 0; t.uv[j][1] = vv[j].t >= 0 && vv[j].t * 2 + 1 < (int)T.size() ? T[vv[j].t * 2 + 1] : 0; }
                    if (!ok) continue; vec3 fn = cross(t.p[1] - t.p[0], t.p[2] - t.p[0]); if (len(fn) < 1e-12f) continue; fn = norm(fn);
                    for (int j = 0; j < 3; j++) t.n[j] = vv[j].n >= 0 && vv[j].n < (int)N.size() && len(N[vv[j].n]) > 1e-6f ? norm(N[vv[j].n]) : fn;
                    md.tris.push_back(t); } } });
        finish(md);
    }
    // re-centre: footprint centred on x/z 0, standing on y 0
    void finish(Model& md) {
        if (md.tris.empty()) { md.err = "no triangles"; return; }
        vec3 mn = V(1e9f, 1e9f, 1e9f), mx = -mn; for (auto& t : md.tris) for (auto& p : t.p) { mn = V(tmin(mn.x, p.x), tmin(mn.y, p.y), tmin(mn.z, p.z)); mx = V(tmax(mx.x, p.x), tmax(mx.y, p.y), tmax(mx.z, p.z)); }
        vec3 o = V((mn.x + mx.x) * .5f, mn.y, (mn.z + mx.z) * .5f); for (auto& t : md.tris) for (auto& p : t.p) p = p - o; md.mn = mn - o; md.mx = mx - o; md.ok = true;
    }
    void load(Model& md) {
        std::string path = pathOf(md.file); if (path.size() > 4 && _stricmp(path.c_str() + path.size() - 4, ".obj") == 0) { loadObj(md, path); return; }
        FILE* f = fopen(path.c_str(), "rb"); if (!f) { md.err = "missing (" + path + ")"; return; }
        std::string mdir = path.substr(0, path.find_last_of('\\')), tdir = mdir.size() > 7 && _stricmp(mdir.c_str() + mdir.size() - 6, "models") == 0 ? mdir.substr(0, mdir.size() - 6) + "textures" : texDir;
        std::vector<u8> d; { u8 b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); } fclose(f);
        auto rd32 = [&](size_t o) { return o + 4 <= d.size() ? (u32)d[o] | (u32)d[o + 1] << 8 | (u32)d[o + 2] << 16 | (u32)d[o + 3] << 24 : 0u; };
        if (d.size() < 20 || rd32(0) != 0x46546C67) { md.err = "not a .glb"; return; }
        u32 jl = rd32(12); if (rd32(16) != 0x4E4F534A || 20 + jl > d.size()) { md.err = "no JSON chunk"; return; }
        JParse jp{ (const char*)&d[20], (const char*)&d[20] + jl }; JV J = jp.val(); if (jp.bad) { md.err = "bad JSON"; return; }
        size_t binOff = 20 + jl, binLen = 0; if (binOff + 8 <= d.size() && rd32(binOff + 4) == 0x004E4942) { binLen = rd32(binOff); binOff += 8; } else binOff = 0;
        const JV* acc = J.get("accessors"); const JV* bvs = J.get("bufferViews"); const JV* meshes = J.get("meshes"); const JV* nodes = J.get("nodes");
        if (!acc || !bvs || !meshes || !nodes) { md.err = "no meshes"; return; }
        auto view = [&](int bi, size_t& off, size_t& len, int& stride) -> bool { if (bi < 0 || bi >= bvs->size()) return false; const JV& b = bvs->a[bi]; off = binOff + (size_t)b.num("byteOffset", 0); len = (size_t)b.num("byteLength", 0); stride = (int)b.num("byteStride", 0); return binLen && off + len <= d.size(); };
        // an accessor as floats (count x comps)
        auto readAcc = [&](int ai, int& comps) -> std::vector<float> {
            std::vector<float> out; comps = 0; if (ai < 0 || ai >= acc->size()) return out; const JV& a = acc->a[ai]; std::string ty = a.str("type");
            comps = ty == "SCALAR" ? 1 : ty == "VEC2" ? 2 : ty == "VEC3" ? 3 : ty == "VEC4" ? 4 : ty == "MAT4" ? 16 : 0; int ct = (int)a.num("componentType", 5126), cnt = (int)a.num("count", 0);
            int cs = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : 1; size_t off, len; int stride; if (!comps || !view((int)a.num("bufferView", -1), off, len, stride)) return out;
            off += (size_t)a.num("byteOffset", 0); if (!stride) stride = cs * comps; bool norm = a.num("normalized", 0) != 0; out.resize((size_t)cnt * comps);
            for (int i = 0; i < cnt; i++) for (int c = 0; c < comps; c++) { size_t o = off + (size_t)i * stride + (size_t)c * cs; if (o + cs > d.size()) return std::vector<float>(); float v = 0;
                switch (ct) { case 5126: { u32 u = rd32(o); memcpy(&v, &u, 4); break; } case 5125: v = (float)rd32(o); break; case 5123: v = (float)(d[o] | d[o + 1] << 8); if (norm) v /= 65535; break;
                    case 5122: v = (float)(i16)(d[o] | d[o + 1] << 8); if (norm) v = tmax(v / 32767, -1.0f); break; case 5121: v = d[o]; if (norm) v /= 255; break; case 5120: v = (float)(i8)d[o]; if (norm) v = tmax(v / 127, -1.0f); break; }
                out[(size_t)i * comps + c] = v; }
            return out; };
        // materials -> (image, colour factor); images decoded once and shared
        std::vector<int> imgOf; const JV* ims = J.get("images"); const JV* texs = J.get("textures"); const JV* mats = J.get("materials");
        if (ims) for (const JV& im : ims->a) { std::vector<u32> px; int w = 0, h = 0; bool ok = false; std::string nm = im.str("name"), uri = im.str("uri");
            size_t off, len; int st; if (im.get("bufferView") && view((int)im.num("bufferView", -1), off, len, st)) ok = decodeImageWIC(&d[off], len, nullptr, px, w, h);
            if (!ok) { std::vector<std::string> tries; if (!uri.empty()) { tries.push_back(mdir + "\\" + uri); size_t s = uri.find_last_of("/\\"); tries.push_back(tdir + "\\" + (s == std::string::npos ? uri : uri.substr(s + 1))); tries.push_back(texDir + "\\" + (s == std::string::npos ? uri : uri.substr(s + 1))); }
                if (!nm.empty()) { tries.push_back(tdir + "\\" + nm + ".png"); tries.push_back(texDir + "\\" + nm + ".png"); }
                for (auto& t : tries) { std::wstring wt(t.begin(), t.end()); if (decodeImageWIC(0, 0, &wt, px, w, h)) { ok = true; break; } } }
            imgOf.push_back(ok ? addImage(nm, px, w, h) : -1); }
        auto matInfo = [&](int mi, int& img, vec3& tint) { img = -1; tint = V(1, 1, 1); if (!mats || mi < 0 || mi >= mats->size()) return; const JV* pbr = mats->a[mi].get("pbrMetallicRoughness"); if (!pbr) return;
            if (const JV* bc = pbr->get("baseColorFactor")) if (bc->size() >= 3) tint = V((float)bc->a[0].n, (float)bc->a[1].n, (float)bc->a[2].n);
            if (const JV* bt = pbr->get("baseColorTexture")) { int ti = (int)bt->num("index", -1); if (texs && ti >= 0 && ti < texs->size()) { int si = (int)texs->a[ti].num("source", -1); if (si >= 0 && si < (int)imgOf.size()) img = imgOf[si]; } } };
        // walk the scene's node tree
        std::vector<int> roots; const JV* scs = J.get("scenes"); int sc0 = (int)J.num("scene", 0);
        if (scs && sc0 < scs->size()) { if (const JV* rn = scs->a[sc0].get("nodes")) for (const JV& r : rn->a) roots.push_back((int)r.n); }
        if (roots.empty()) for (int i = 0; i < nodes->size(); i++) roots.push_back(i);
        std::vector<std::pair<int, M4>> stack; for (int r : roots) stack.push_back(std::make_pair(r, m4id())); int guard = 0;
        while (!stack.empty() && guard++ < 10000) {
            int ni = stack.back().first; M4 parent = stack.back().second; stack.pop_back(); if (ni < 0 || ni >= nodes->size()) continue; const JV& nd = nodes->a[ni]; M4 M = m4mul(parent, m4trs(nd));
            if (const JV* ch = nd.get("children")) for (const JV& c : ch->a) stack.push_back(std::make_pair((int)c.n, M));
            int mi = (int)nd.num("mesh", -1); if (mi < 0 || mi >= meshes->size()) continue; const JV* prims = meshes->a[mi].get("primitives"); if (!prims) continue;
            for (const JV& pr : prims->a) {
                if ((int)pr.num("mode", 4) != 4) continue; const JV* at = pr.get("attributes"); if (!at) continue; int pc, nc, tc, ic;
                std::vector<float> P = readAcc((int)at->num("POSITION", -1), pc), N = readAcc((int)at->num("NORMAL", -1), nc), T = readAcc((int)at->num("TEXCOORD_0", -1), tc); if (pc != 3 || P.empty()) continue;
                std::vector<float> I = readAcc((int)pr.num("indices", -1), ic); size_t nv = P.size() / 3; std::vector<u32> idx;
                if (!I.empty()) for (float f : I) idx.push_back((u32)f); else for (size_t i = 0; i < nv; i++) idx.push_back((u32)i);
                int img; vec3 tint; matInfo((int)pr.num("material", -1), img, tint);
                for (size_t k = 0; k + 2 < idx.size(); k += 3) { MTri t; t.img = img; t.tint = tint; bool okv = true;
                    for (int j = 0; j < 3; j++) { u32 vi = idx[k + j]; if (vi >= nv) { okv = false; break; } t.p[j] = m4pt(M, V(P[vi * 3], P[vi * 3 + 1], P[vi * 3 + 2]));
                        vec3 n = nc == 3 && vi * 3 + 2 < N.size() ? m4dir(M, V(N[vi * 3], N[vi * 3 + 1], N[vi * 3 + 2])) : V(0, 1, 0); float nl = len(n); t.n[j] = nl > 1e-6f ? n * (1 / nl) : V(0, 1, 0);
                        t.uv[j][0] = tc == 2 && vi * 2 + 1 < T.size() ? T[vi * 2] : 0; t.uv[j][1] = tc == 2 && vi * 2 + 1 < T.size() ? T[vi * 2 + 1] : 0; }
                    if (okv && len(cross(t.p[1] - t.p[0], t.p[2] - t.p[0])) > 1e-10f) md.tris.push_back(t); }
            }
        }
        finish(md);
    }
};
static ModelLib g_models;
