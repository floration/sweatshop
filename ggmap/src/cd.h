// cd.h - writes finished Cocaine Diesel maps (.cdmap, format version 2), so a map can be played without running dieselmap
#pragma once
#include "formats.h"

static u64 fnv64(const std::string& s, u64 h = 14695981039346656037ull) { for (char c : s) h = (h ^ (u64)(long long)(signed char)c) * 1099511628211ull; return h; }
struct CdMat { const char* name; bool visible; u16 solid; };   // solid: 1 world, 2 players, 4 weapons, 8 can be shot through, 16 ladder, 64 fence
static const CdMat CDMATS[] = { { "discard", false, 7 }, { "ladder", false, 19 }, { "clip", false, 7 }, { "playerclip", false, 3 }, { "weaponclip", false, 4 }, { "trigger", false, 0x7FFF }, { "wallbangable", true, 11 }, { "bang_wall", false, 11 }, { "bang_fence", false, 67 }, { "door", true, 5 } };
static std::string cdMatName(const std::string& out) { if (out == "editor/glass") return "textures/editor/glass";   // the game's own name for it. dieselmap writes plain "glass", which is a player material
    return out.compare(0, 7, "editor/") == 0 ? out.substr(7) : "textures/" + out; }
static const CdMat* cdMat(const std::string& full) { for (auto& m : CDMATS) if (full == m.name) return &m; return nullptr; }
static int cdSolid(const Brush& b, const SaveOpt& o) { const CdMat* m = cdMat(cdMatName(outName(g_mats[b.f.back().t.mat].name, o))); return m ? m->solid : 7; }   // like dieselmap: the last side decides

struct CdFile {
    struct Vert { float n[3], uv[2]; }; struct Mesh { u64 mat; u32 first, count; }; struct Model { float mn[3], mx[3]; u16 solid, pad; u32 root, mesh, meshes; }; struct Node { u32 a, b; }; struct Br { float mn[3], mx[3]; u16 plane; u8 planes, pad; u16 solid, pad2; }; struct Pl { float n[3], d; }; struct Kv { u32 off, k, v; }; struct En { u32 first, n; }; struct P3 { float p[3]; };
    std::vector<Mesh> mesh; std::vector<En> en; std::vector<Kv> kv; std::vector<Model> model; std::vector<Node> node; std::vector<Pl> plane; std::vector<P3> pos; std::vector<Vert> vert; std::vector<u32> ix, brIx; std::vector<Br> br; std::string text, src; std::string err;
};
static_assert(sizeof(CdFile::Mesh) == 16 && sizeof(CdFile::Model) == 40 && sizeof(CdFile::Br) == 32 && sizeof(CdFile::Vert) == 20 && sizeof(CdFile::Pl) == 16, "cdmap layout");

// Splits space with the surface area rule. A child starts right after its parent, the other one is stored in the parent.
static u32 cdTree(CdFile& c, const std::vector<u32>& ids, V3 mn, V3 mx, int depth) {
    u32 me = (u32)c.node.size(); c.node.push_back({}); size_t n = ids.size(); double best = 80. * n; int axis = -1; double at = 0; auto area = [](V3 d) { return d.x * d.y + d.x * d.z + d.y * d.z; }; double all = area(mx - mn);
    if (n > 1 && depth > 0 && all > 0) for (int a = 0; a < 3; a++) { std::vector<float> lo, hi; for (u32 i : ids) { lo.push_back(c.br[i].mn[a]); hi.push_back(c.br[i].mx[a]); } std::sort(lo.begin(), lo.end()); std::sort(hi.begin(), hi.end()); for (int w = 0; w < 2; w++) for (float d : w ? hi : lo) { if (d <= mn[a] || d >= mx[a]) continue; size_t nb = std::lower_bound(lo.begin(), lo.end(), d) - lo.begin(), na = hi.end() - std::upper_bound(hi.begin(), hi.end(), d); V3 s0 = mx - mn, s1 = s0; s0[a] = d - mn[a]; s1[a] = mx[a] - d; double k = 1 + 80 * (nb && na ? 1 : .5) * (area(s0) * nb + area(s1) * na) / all; if (k < best) { best = k; axis = a; at = d; } } }
    if (axis < 0) { c.node[me].a = (u32)c.brIx.size(); c.node[me].b = 3u | (u32)n << 2; for (u32 i : ids) c.brIx.push_back(i); return me; }
    std::vector<u32> below, above; for (u32 i : ids) { if (c.br[i].mn[axis] < (float)at) below.push_back(i); if (c.br[i].mx[axis] > (float)at) above.push_back(i); } V3 m0 = mx, m1 = mn; m0[axis] = at; m1[axis] = at; cdTree(c, below, mn, m0, depth - 1); u32 r = cdTree(c, above, m1, mx, depth - 1); float d = (float)at; memcpy(&c.node[me].a, &d, 4); c.node[me].b = (u32)axis | r << 2; return me;
}
static bool cdBuild(CdFile& c, const SaveOpt& o, const std::string& src) {
    c.src = src; std::vector<std::vector<int>> own(M.en.size()); for (size_t i = 0; i < M.br.size(); i++) if (!cdDrop(*M.br[i])) { int e = M.br[i]->ent; own[M.en[e]->cls == "func_group" ? 0 : e].push_back((int)i); }
    for (size_t i = 0; i < M.en.size(); i++) {
        const Ent& e = *M.en[i]; if (e.cls == "func_group" || (i && !e.point && own[i].empty())) continue; CdFile::Model m = {}; m.root = (u32)c.node.size(); m.mesh = (u32)c.mesh.size(); std::map<u64, std::pair<std::vector<std::pair<V3, CdFile::Vert>>, std::vector<u32>>> parts; std::vector<u32> ids; V3 lo(1e30, 1e30, 1e30), hi = -lo;
        for (int bi : own[i]) {
            const Brush& b = *M.br[bi]; for (auto& f : b.f) {
                loadMat(f.t.mat); const Material& mt = g_mats[f.t.mat]; std::string name = cdMatName(outName(mt.name, o)); const CdMat* cm = cdMat(name); if (cm && !cm->visible) continue; auto& p = parts[fnv64(name)]; u32 base = (u32)p.first.size();
                for (int k : f.idx) { V3 q = b.v[k]; CdFile::Vert v = { { (float)f.p.n.x, (float)f.p.n.y, (float)f.p.n.z }, { (float)(f.t.u(q) / mt.w), (float)(f.t.v(q) / mt.h) } }; if (q.z <= -1024) q.z = -999999; p.first.push_back({ q, v }); }   // the game stretches everything down there into a bottomless pit
                for (u32 k = 2; k < f.idx.size(); k++) { p.second.push_back(base); p.second.push_back(base + k - 1); p.second.push_back(base + k); }
            }
            CdFile::Br q = {}; if (c.plane.size() > 65535 - 40) { c.err = "too many slanted brushes for one .cdmap"; return false; } q.plane = (u16)c.plane.size(); q.solid = (u16)cdSolid(b, o); size_t p0 = c.plane.size(); for (auto& f : b.f) { bool ax = false; for (int k = 0; k < 3; k++) ax |= fabs(fabs(f.p.n[k]) - 1) <= .001; /* dieselmap: up to 2.5 degrees off counts as straight, the box around the brush does it */ if (!ax) c.plane.push_back({ { (float)f.p.n.x, (float)f.p.n.y, (float)f.p.n.z }, (float)f.p.d }); }
            for (int k = 0; k < 6; k++) { CdFile::Pl p = {}; double s = k & 1 ? 1 : -1; p.n[k / 2] = (float)s; p.d = (float)(s * (k & 1 ? b.mx : b.mn)[k / 2]); c.plane.push_back(p); } if (c.plane.size() - p0 > 255) { c.err = "a brush has too many sides"; return false; } q.planes = (u8)(c.plane.size() - p0); for (int k = 0; k < 3; k++) { q.mn[k] = (float)b.mn[k]; q.mx[k] = (float)b.mx[k]; } m.solid |= q.solid; lo = vmin(lo, b.mn); hi = vmax(hi, b.mx); ids.push_back((u32)c.br.size()); c.br.push_back(q);
        }
        for (auto& p : parts) { CdFile::Mesh q = { p.first, (u32)c.ix.size(), (u32)p.second.second.size() }; u32 base = (u32)c.pos.size(); for (auto& v : p.second.first) { c.pos.push_back({ { (float)v.first.x, (float)v.first.y, (float)v.first.z } }); c.vert.push_back(v.second); } for (u32 k : p.second.second) c.ix.push_back(base + k); c.mesh.push_back(q); m.meshes++; }
        std::string star; if (!ids.empty()) { for (int k = 0; k < 3; k++) { m.mn[k] = (float)lo[k]; m.mx[k] = (float)hi[k]; } cdTree(c, ids, lo, hi, (int)(8 + 1.3 * log2((double)ids.size()) + .5)); star = "*" + std::to_string(c.model.size()); c.model.push_back(m); }
        CdFile::En q = { (u32)c.kv.size(), 0 }; auto put = [&](const std::string& k, std::string v) { if (k == "model" && v.size() > 4 && v.compare(v.size() - 4, 4, ".glb") == 0) v.resize(v.size() - 4); c.kv.push_back({ (u32)c.text.size(), (u32)k.size(), (u32)v.size() }); c.text += k + v; q.n++; };
        for (auto& k : entKeys(e, (int)i)) put(cdText(k.first), cdText(k.second)); if (!star.empty()) put("model", star); c.en.push_back(q);
    }
    return true;
}
static std::vector<u8> cdBytes(const CdFile& c) {
    std::vector<u8> o(120, 0); memcpy(&o[0], "cdmap", 5); u64 ver = 2; memcpy(&o[8], &ver, 8); auto put = [&](int sec, const void* d, size_t n) { u32 v[2] = { n ? (u32)o.size() : 0, (u32)n }; memcpy(&o[16 + sec * 8], v, 8); o.insert(o.end(), (const u8*)d, (const u8*)d + n); };
#define CDPUT(s, v) put(s, v.data(), v.size() * sizeof(v[0]))
    CDPUT(9, c.mesh); CDPUT(1, c.en); CDPUT(3, c.kv); CDPUT(4, c.model); CDPUT(5, c.node); CDPUT(8, c.plane); CDPUT(10, c.pos); CDPUT(11, c.vert); CDPUT(12, c.ix); CDPUT(7, c.brIx); CDPUT(6, c.br); CDPUT(0, c.src); CDPUT(2, c.text);
#undef CDPUT
    return o;
}
static bool saveCdmap(const std::string& path, const SaveOpt& o, const std::string& src, std::string& err) { CdFile c; if (!cdBuild(c, o, src)) { err = c.err; return false; } auto b = cdBytes(c); if (!writeFile(path, b.data(), b.size())) { err = "the file could not be written"; return false; } return true; }
// A .cdmap carries the text it was made from, so opening one means opening that
static bool cdSource(const std::string& d, std::string& out) { u32 v[2]; if (d.size() < 24 || memcmp(d.data(), "cdmap", 6)) return false; memcpy(v, d.data() + 16, 8); if (!v[1] || (u64)v[0] + v[1] > d.size()) return false; out = d.substr(v[0], v[1]); return true; }
