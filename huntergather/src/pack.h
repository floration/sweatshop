// pack.h - reads data\pack.bin (made by tools\export.py, sits inside the exe): models, the ground of every place, pictures.
#pragma once
#include "base.h"
#include <windows.h>
#include <wincodec.h>

struct Vtx { float x, y, z; i8 n[4]; float u, v; u8 c[4], m[4]; };      // m: texture, mapping, gloss, sky
struct Model { char name[16]; u32 vo, vn, io, in; float c[3], r, lo[3], hi[3]; };
struct GroundPt { float h; i8 f[3]; u8 ao; };      // f: path, sand, soil
struct InstDef { u32 model; float x, y, z, yaw, s, rad; u32 kind; };
struct Rect { float x, z, hx, hz, yaw, h; u32 surf; };      // surf 1: a floor at height h, 0: a wall
struct Pt { char name[16]; float x, y, z, w; };
static const int SKIN0 = 100000;      // things to draw from this number on are finds that came in a family: SKIN0 + item, see Renderer::skins
enum InstKind { K_STILL, K_APPLE, K_PEAR, K_PALM, K_ORE, K_DARK, K_PINE, K_HALL, K_DECO = 10, K_WATER, K_PLAIN };
struct Pic { int w = 0, h = 0; std::vector<u8> px; };
// The places. Town and island share one piece of ground, the others lie a kilometer apart to the south
enum { P_TOWN, P_ISLE, P_DESERT, P_JUNGLE, P_SNOW, P_VOLCANO, P_CITY, P_REEF, P_SWAMP, P_CAVE, PLACES };
static const float SWAMP_Y = 0.10f;      // how high the puddles of the swamp stand, SW in tools\places.py. There is water where the ground is soil and lower than this
static inline int placeOf(vec3 p) { const int k = (int)floorf(p.z / 1000 + 0.5f); return k >= 2 ? tmin(k, PLACES - 1) : p.x > 54 && p.x < 200 ? P_ISLE : P_TOWN; }
static inline bool hasSea(int place) { return place != P_DESERT && place != P_CITY && place != P_REEF && place != P_CAVE; }
// How far from its middle one can get in a far place, as a square, and as a circle where a rim of rock ends the land. Things to find lie within LAND_R
static const float FAR_EDGE = 91, LAND_R = 82; static inline float farRim(int place) { return place == P_REEF ? 76.0f : 9999.0f; }
// The swamp is much larger than the others and not round: how far one gets there to the west, east, north and south, from its middle
static const float BOG_EDGE[4] = { -176, 381, -136, 150 };
// The desert has no edge: it is a square that goes on at its other side (desertland.h). Two places in it are never further apart than half of it each way
static const float DESERT_L = 800; static inline float shortWay(float d) { return d - DESERT_L * floorf(d / DESERT_L + 0.5f); }
static inline void keepIn(int pl, float& x, float& z) { const float c = pl * 1000.0f; if (pl == P_DESERT) return; if (pl == P_SWAMP) { x = x < BOG_EDGE[0] ? BOG_EDGE[0] : x > BOG_EDGE[1] ? BOG_EDGE[1] : x; z = z < c + BOG_EDGE[2] ? c + BOG_EDGE[2] : z > c + BOG_EDGE[3] ? c + BOG_EDGE[3] : z; } else { x = x < -FAR_EDGE ? -FAR_EDGE : x > FAR_EDGE ? FAR_EDGE : x; z = z < c - FAR_EDGE ? c - FAR_EDGE : z > c + FAR_EDGE ? c + FAR_EDGE : z; } }
// The rooms of the museum and everything else with a roof stand far in the east of the town
static inline bool indoors(float x, float z) { return x > 200 && z < 1500; }
// The cave has two parts that do not meet: the one under the town in the west, and the lava tubes under the volcano. SPLIT in tools\places.py
static const float CAVE_SPLIT = 42; static inline bool underVolcano(vec3 p) { return p.x > CAVE_SPLIT; }
struct Grid { int nx, nz; float x0, z0, step; std::vector<GroundPt> g; };

struct Pack {
    const u8* p; std::vector<u8> raw; const Model* models; u32 nModels, nv, ni; const Vtx* v; const u16* idx; std::vector<Grid> grids; const InstDef* inst; u32 nInst; const Rect* rect; u32 nRect; const Pt* pts; u32 nPts; std::vector<std::pair<const char*, std::pair<const u8*, u32>>> pics; IWICImagingFactory* wic = 0;
    int nx = 0, nz = 0; float x0 = 0, z0 = 0, step = 1;      // the grid of town and island
    // Things and walls in the order of the file, sorted by place: from, to
    int instOf[PLACES][2] = {}, rectOf[PLACES][2] = {};
    u32 u() { u32 x; memcpy(&x, p, 4); p += 4; return x; }
    float f() { float x; memcpy(&x, p, 4); p += 4; return x; }
    // everything but the pictures is squeezed with LZMS, which is part of Windows since 8
    void unsqueeze(const u8* z, size_t n) {
        typedef BOOL(WINAPI* Make)(DWORD, void*, void**); typedef BOOL(WINAPI* Undo)(void*, const void*, SIZE_T, void*, SIZE_T, SIZE_T*); HMODULE d = LoadLibraryA("cabinet.dll"); Make make = d ? (Make)GetProcAddress(d, "CreateDecompressor") : 0; Undo undo = d ? (Undo)GetProcAddress(d, "Decompress") : 0; void* h = 0; SIZE_T got = 0;
        if (!make || !undo || !make(5, 0, &h) || !undo(h, z, n, raw.data(), raw.size(), &got) || got != raw.size()) fatal("The game's data cannot be unpacked. It needs Windows 8 or newer");
    }
    void open() {
        HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(1), (LPCSTR)RT_RCDATA); if (!r) fatal("The game's data is missing from the exe"); p = (const u8*)LockResource(LoadResource(0, r)); if (memcmp(p, "HGP3", 4)) fatal("The game's data is damaged"); p += 4;
        const u32 big = u(), small_ = u(); raw.resize(big); unsqueeze(p, small_); const u8* after = p + ((small_ + 3) & ~3u); p = raw.data();
        nModels = u(); models = (const Model*)p; p += nModels * sizeof(Model); nv = u(); ni = u(); unfold(); p = raw.data() + (((p - raw.data()) + 3) & ~(size_t)3);
        const u32 ng = u(); for (u32 k = 0; k < ng; k++) { Grid q; q.nx = u(); q.nz = u(); q.x0 = f(); q.z0 = f(); q.step = f(); const int n = q.nx * q.nz; q.g.resize(n); for (int i = 0; i < n; i++) { i16_ h; memcpy(&h, p + i * 2, 2); q.g[i].h = h / 512.0f; for (int c = 0; c < 3; c++) q.g[i].f[c] = (i8)p[n * (2 + c) + i]; q.g[i].ao = p[n * 5 + i]; } p += n * 6; grids.push_back(std::move(q)); } if (ng != PLACES - 1) fatal("The places in the data do not fit the game");
        nx = grids[0].nx; nz = grids[0].nz; x0 = grids[0].x0; z0 = grids[0].z0; step = grids[0].step;
        // the rest may sit at an odd address: copied out
        nInst = u(); insts.resize(nInst); memcpy(insts.data(), p, nInst * sizeof(InstDef)); inst = insts.data(); p += nInst * sizeof(InstDef); nRect = u(); rects.resize(nRect); memcpy(rects.data(), p, nRect * sizeof(Rect)); rect = rects.data(); p += nRect * sizeof(Rect); nPts = u(); points.resize(nPts); memcpy(points.data(), p, nPts * sizeof(Pt)); pts = points.data();
        sortPlaces(); p = after; u32 n = u(); for (u32 i = 0; i < n; i++) { const char* nm = (const char*)p; p += 16; u32 len = u(); pics.push_back({ nm, { p, len } }); p += (len + 3) & ~3u; }
        // of the trees only the outside gets drawn. Their leaf cards are seen from both sides and come last, so a tree is drawn in two pieces
        shell.assign(nModels, 0); for (u32 i = 0; i < nModels; i++) { const Model& m = models[i]; if (!isTree(m.name)) continue; u32 k = 0; while (k < m.in && v[m.vo + idx[m.io + k]].m[1] != 2) k += 3; shell[i] = strncmp(m.name, "swtree", 6) ? k : beardsLast(m, k); }
        LOG("pack: %u models, %u vertices, %u things, %u pictures", nModels, nv, nInst, n);
    }
    // the moss under a cypress hangs in thin twisted strips, half of their triangles look away: they move behind the closed surface, to what is seen from both sides
    u32 beardsLast(const Model& m, u32 k) {
        std::vector<u32> up(m.vn), many(m.vn, 0); for (u32 i = 0; i < m.vn; i++) up[i] = i; auto top = [&](u32 a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; };
        for (u32 i = 0; i < k; i += 3) { const u16* t = &allIdx[m.io + i]; up[top(t[1])] = top(t[0]); up[top(t[2])] = top(t[0]); } struct Box { float a[3] = { 1e9f, 1e9f, 1e9f }, b[3] = { -1e9f, -1e9f, -1e9f }; }; std::vector<Box> box(m.vn); for (u32 i = 0; i < m.vn; i++) { const u32 o = top(i); many[o]++; const Vtx& q = v[m.vo + i]; const float e[3] = { q.x, q.y, q.z }; for (int c = 0; c < 3; c++) { box[o].a[c] = tmin(box[o].a[c], e[c]); box[o].b[c] = tmax(box[o].b[c], e[c]); } }
        auto hangs = [&](u32 o) { const Box& q = box[o]; const float h = q.b[1] - q.a[1]; return many[o] <= 40 && h > 0.25f && tmax(q.b[0] - q.a[0], q.b[2] - q.a[2]) < h * 0.5f; };
        std::vector<u16> solid, thin; for (u32 i = 0; i < k; i += 3) { const u16* t = &allIdx[m.io + i]; auto& to = hangs(top(t[0])) ? thin : solid; to.insert(to.end(), t, t + 3); }
        LOG("pack: %s, %u triangles of moss are seen from both sides, %u from outside", m.name, (u32)thin.size() / 3, (u32)solid.size() / 3); std::copy(solid.begin(), solid.end(), allIdx.begin() + m.io); std::copy(thin.begin(), thin.end(), allIdx.begin() + m.io + solid.size()); return (u32)solid.size();
    }
    std::vector<u32> shell;      // how many numbers at the start of a model's list are the closed surface of a tree, 0: not a tree
    static bool isTree(const char* n) { if (!strcmp(n, "treebare")) return true; for (const char* t : { "tree", "pine", "bush", "palm", "jtree", "swtree" }) { const size_t l = strlen(t); if (!strncmp(n, t, l) && (!n[l] || !n[l + 1])) return true; } return false; }      // the same names are in tools\export.py
    typedef int16_t i16_; std::vector<InstDef> insts; std::vector<Rect> rects; std::vector<Pt> points;
    void sortPlaces() {      // town and island are one stretch, with the inside of the museum in it; the rest follows place by place
        for (int k = 0; k < PLACES; k++) { int a = -1, b = -1; for (u32 i = 0; i < nInst; i++) if (tmax(1, placeOf(V(0, 0, inst[i].z))) == tmax(1, k)) { if (a < 0) a = i; b = i + 1; } instOf[k][0] = tmax(0, a); instOf[k][1] = tmax(0, b); a = b = -1; for (u32 i = 0; i < nRect; i++) if (tmax(1, placeOf(V(0, 0, rect[i].z))) == tmax(1, k)) { if (a < 0) a = i; b = i + 1; } rectOf[k][0] = tmax(0, a); rectOf[k][1] = tmax(0, b); }
    }
    // In the file a vertex is 22 bytes: its place and texture place are 16 bit steps inside the model's own box. All first numbers come first,
    // then all second ones and so on, and the 16 bit ones as the difference to the vertex before
    std::vector<Vtx> all; std::vector<u16> allIdx;
    template<class F> void steps(u32 n, F to) { u16 a = 0; for (u32 k = 0; k < n; k++) { a = (u16)(a + (p[k] << 8 | p[n + k])); to(k, a); } p += 2 * (size_t)n; }
    void unfold() {
        all.resize(nv); const u8* box = p; p += nModels * 40; std::vector<u16> q((size_t)nv * 5); for (int c = 0; c < 5; c++) steps(nv, [&](u32 k, u16 a) { q[(size_t)k * 5 + c] = a; });
        for (int c = 0; c < 12; c++) { for (u32 k = 0; k < nv; k++) { Vtx& o = all[k]; if (c < 4) o.n[c] = (i8)p[k]; else if (c < 8) o.c[c - 4] = p[k]; else o.m[c - 8] = p[k]; } p += nv; }
        for (u32 i = 0; i < nModels; i++) { float b[10]; memcpy(b, box + i * 40, 40); const Model& m = models[i]; for (u32 k = m.vo; k < m.vo + m.vn; k++) { const u16* s = &q[(size_t)k * 5]; Vtx& o = all[k]; o.x = b[0] + s[0] * b[3]; o.y = b[1] + s[1] * b[4]; o.z = b[2] + s[2] * b[5]; o.u = b[6] + s[3] * b[8]; o.v = b[7] + s[4] * b[9]; } }
        allIdx.resize(ni); steps(ni, [&](u32 k, u16 a) { allIdx[k] = a; }); v = all.data(); idx = allIdx.data();
    }
    // a model the game makes by itself at the start (the slides, see slide.h), before anything is sent to the graphics card
    std::vector<Model> made; std::vector<vec3> holes; /* where no grass may grow: the holes in the ground */
    int add(const char* name, const std::vector<Vtx>& vs_, const std::vector<u16>& ix_) {
        // a point without a place (a length divided by nothing) would spoil the sphere around the whole model, and it would be left out while one still sees it
        std::vector<Vtx> vs = vs_; std::vector<u16> ix; auto sound = [&](const Vtx& q) { const float s = q.x + q.y + q.z; return s > -1e7f && s < 1e7f; }; int bad = 0; for (size_t k = 0; k + 2 < ix_.size(); k += 3) if (sound(vs_[ix_[k]]) && sound(vs_[ix_[k + 1]]) && sound(vs_[ix_[k + 2]])) ix.insert(ix.end(), ix_.begin() + k, ix_.begin() + k + 3); { Vtx good = {}; for (const Vtx& q : vs) if (sound(q)) { good = q; break; } for (Vtx& q : vs) if (!sound(q)) { q.x = good.x; q.y = good.y; q.z = good.z; bad++; } } if (bad) LOG("%s: %d points without a place, left out", name, bad);
        if (made.empty()) made.assign(models, models + nModels); Model m = {}; snprintf(m.name, sizeof m.name, "%s", name); m.vo = nv; m.vn = (u32)vs.size(); m.io = ni; m.in = (u32)ix.size(); for (int k = 0; k < 3; k++) { m.lo[k] = 1e9f; m.hi[k] = -1e9f; } for (const Vtx& q : vs) { const float p[3] = { q.x, q.y, q.z }; for (int k = 0; k < 3; k++) { m.lo[k] = tmin(m.lo[k], p[k]); m.hi[k] = tmax(m.hi[k], p[k]); } }
        for (int k = 0; k < 3; k++) m.c[k] = (m.lo[k] + m.hi[k]) / 2; for (const Vtx& q : vs) m.r = tmax(m.r, len(V(q.x - m.c[0], q.y - m.c[1], q.z - m.c[2]))); all.insert(all.end(), vs.begin(), vs.end()); allIdx.insert(allIdx.end(), ix.begin(), ix.end()); made.push_back(m); shell.push_back(0); models = made.data(); nModels = (u32)made.size(); v = all.data(); idx = allIdx.data(); nv = (u32)all.size(); ni = (u32)allIdx.size(); return (int)nModels - 1;
    }
    int model(const char* n) const { for (u32 i = 0; i < nModels; i++) if (!strncmp(models[i].name, n, 16)) return (int)i; fatal("No model called %s", n); return 0; }
    const Pt& pt(const char* n, int k = 0) const { for (u32 i = 0; i < nPts; i++) if (!strncmp(pts[i].name, n, 16) && k-- == 0) return pts[i]; fatal("No place called %s", n); return pts[0]; }
    const Pt* ptOf(const char* n, int place) const { char b[24]; snprintf(b, sizeof b, "%s%d", n, place); for (u32 i = 0; i < nPts; i++) if (!strncmp(pts[i].name, b, 16)) return pts + i; return 0; }      // "truck2" and so on, 0 when there is none
    int count(const char* n) const { int k = 0; for (u32 i = 0; i < nPts; i++) k += !strncmp(pts[i].name, n, 16); return k; }
    // pictures are JPEG, the player's photos PNG; Windows itself unpacks them
    Pic pic(const char* n) { Pic o; for (auto& q : pics) if (!strncmp(q.first, n, 16)) { if (!unpack(q.second.first, q.second.second, o)) fatal("Picture %s cannot be read", n); return o; } fatal("No picture called %s", n); return o; }
    bool unpack(const u8* data, u32 bytes, Pic& o) {
        if (!wic) { CoInitializeEx(0, COINIT_MULTITHREADED); if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void**)&wic))) fatal("Windows cannot open pictures (WIC is missing)"); }
        {
            IWICStream* s = 0; IWICBitmapDecoder* d = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* c = 0; UINT w = 0, h = 0; HRESULT r = wic->CreateStream(&s);
            if (SUCCEEDED(r)) r = s->InitializeFromMemory((BYTE*)data, bytes); if (SUCCEEDED(r)) r = wic->CreateDecoderFromStream(s, 0, WICDecodeMetadataCacheOnDemand, &d); if (SUCCEEDED(r)) r = d->GetFrame(0, &fr); if (SUCCEEDED(r)) r = wic->CreateFormatConverter(&c); if (SUCCEEDED(r)) r = c->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom); if (SUCCEEDED(r)) r = c->GetSize(&w, &h);
            if (SUCCEEDED(r)) { o.w = w; o.h = h; o.px.resize((size_t)w * h * 4); r = c->CopyPixels(0, w * 4, (UINT)o.px.size(), o.px.data()); } if (c) c->Release(); if (fr) fr->Release(); if (d) d->Release(); if (s) s->Release(); return SUCCEEDED(r); }
    }
    const Grid& gridAt(float z) const { return grids[tmax(1, placeOf(V(0, 0, z))) - 1]; }
    std::vector<u16> ridge;     // of the desert: how high the land stands towards the sun, three numbers for each point of its net
    float ground(float x, float z) const { const Grid& G = gridAt(z); const int nx = G.nx; if (&G == &grids[P_DESERT - 1]) { float a = (x - G.x0) / G.step, b = (z - G.z0) / G.step; int i = (int)floorf(a), j = (int)floorf(b); a -= i; b -= j; i = (i % nx + nx) % nx; j = (j % nx + nx) % nx; const int i1 = i + 1 == nx ? 0 : i + 1, j1 = j + 1 == nx ? 0 : j + 1; const GroundPt *q = G.g.data(); const float h00 = q[j * nx + i].h, h10 = q[j * nx + i1].h, h01 = q[j1 * nx + i].h, h11 = q[j1 * nx + i1].h; return a + b < 1 ? h00 + (h10 - h00) * a + (h01 - h00) * b : h11 + (h01 - h11) * (1 - a) + (h10 - h11) * (1 - b); } float a = clampf((x - G.x0) / G.step, 0, nx - 1.001f), b = clampf((z - G.z0) / G.step, 0, G.nz - 1.001f); int i = (int)a, j = (int)b; a -= i; b -= j; const GroundPt* q = G.g.data() + j * nx + i; return a + b < 1 ? q[0].h + (q[1].h - q[0].h) * a + (q[nx].h - q[0].h) * b : q[nx + 1].h + (q[nx].h - q[nx + 1].h) * (1 - a) + (q[1].h - q[nx + 1].h) * (1 - b); }
    float field(float x, float z, int k) const { const Grid& G = gridAt(z); if (&G == &grids[P_DESERT - 1]) { const int n = G.nx, i = (int)floorf((x - G.x0) / G.step + 0.5f), j = (int)floorf((z - G.z0) / G.step + 0.5f); return G.g[((j % n + n) % n) * n + (i % n + n) % n].f[k] / 127.0f; } int i = (int)clampf((x - G.x0) / G.step + 0.5f, 0, G.nx - 1.0f), j = (int)clampf((z - G.z0) / G.step + 0.5f, 0, G.nz - 1.0f); return G.g[j * G.nx + i].f[k] / 127.0f; }
};
