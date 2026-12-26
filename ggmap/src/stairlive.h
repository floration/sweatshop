// stairlive.h - keeps live stairs and their brushes in step: settings make brushes, textures painted on one step go to all of them
#pragma once
#include "view.h"

static bool isLive(const Brush& b) { return b.group && M.stairs.count(b.group); }
static bool isPipe(const Brush& b) { return b.group && M.pipes.count(b.group); }
static bool isCliff(const Brush& b) { return b.group && M.cliffs.count(b.group); }
static bool isMade(const Brush& b) { return isLive(b) || isPipe(b) || isCliff(b); }   // comes out of settings, so it can not be pulled about by hand
static std::vector<int> groupB(int id) { std::vector<int> r; for (size_t i = 0; i < M.br.size(); i++) if (M.br[i]->group == id) r.push_back((int)i); return r; }
static int liveStair() {   // the one live staircase that is selected, or has selected sides
    if (M.stairs.empty()) return 0; int id = 0; for (auto& b : M.br) { if (!isLive(*b)) continue; bool s = b->sel; for (auto& f : b->f) s |= f.sel; if (!s) continue; if (id && id != b->group) return 0; id = b->group; } return id;
}
static void wholeStairs() { std::set<int> g; for (auto& b : M.br) if (b->sel && isMade(*b)) g.insert(b->group); for (int id : g) for (int i : groupB(id)) if (!M.br[i]->sel) ed(i).sel = true; }
static void finalizeStair(int id) { M.stairs.erase(id); for (int i : groupB(id)) ed(i).group = 0; g_rev++; }

static bool sameShape(const Brush& a, const Brush& b) { if (a.f.size() != b.f.size() || a.v.size() != b.v.size()) return false; for (size_t i = 0; i < a.f.size(); i++) if (len(a.f[i].p.n - b.f[i].p.n) > 1e-6 || fabs(a.f[i].p.d - b.f[i].p.d) > 1e-4) return false; return true; }
static bool sameMapping(const FaceTex& a, const FaceTex& b) { return len(a.U - b.U) < 1e-9 && len(a.V - b.V) < 1e-9 && fabs(a.uo - b.uo) < 1e-6 && fabs(a.vo - b.vo) < 1e-6; }
static bool sameTex(const FaceTex& a, const FaceTex& b) { return a.mat == b.mat && a.contents == b.contents && a.flags == b.flags && a.value == b.value && a.fixed == b.fixed && sameMapping(a, b); }
#include "pipelive.h"
#include "clifflive.h"
static void stairAdopt(Stair& s, const StairPlan& p, StairPiece k, const Face& f, const FaceTex& old) {
    V3 n = stairNl(s, p, k, f.p.n); int part = partOf(s, p, k, f.p.n); if (part == SP_HIDDEN) return; if (k.kind == 1 && part == SP_TREAD) k.step = lastStep(s, p, k); StairPart& q = s.part[part]; FaceTex t = f.t, was = q.t;
    if (sameMapping(f.t, old)) copyMapTo(t, was); else if (partAuto(part, n)) { flatten(t, f.p); double a = len(t.U), b = len(t.V); t.U = norm(was.U) * a; t.V = norm(was.V) * b; t.uo = t.vo = 0; } else { t = partPull(s, p, k, f.p.n, part, t); q.fitU = q.fitV = false; } q.t = t;
}
static void stairBuild(int id, Stair& s) {
    std::vector<int> ix = groupB(id); std::vector<Brush> bs; std::vector<StairPiece> ks; stairPieces(s, bs, ks); s.dirty = false; s.made.clear(); s.kinds = ks; if (bs.empty()) { for (int i : ix) s.made.push_back(M.br[i]); s.kinds.assign(ix.size(), { 0, 0 }); return; }
    bool sel = ix.empty(), hid = false; int ent = 0; for (int i : ix) sel |= M.br[i]->sel; if (!ix.empty()) { hid = M.br[ix[0]]->hidden; ent = M.br[ix[0]]->ent; }
    for (size_t k = 0; k < bs.size(); k++) { Brush& b = bs[k]; b.group = id; b.sel = sel; b.hidden = hid; b.ent = ent; if (k < ix.size()) { const Brush& o = *M.br[ix[k]]; if (o.f.size() == b.f.size()) for (size_t j = 0; j < b.f.size(); j++) b.f[j].sel = o.f[j].sel; } auto q = std::make_shared<Brush>(b); if (k < ix.size()) M.br[ix[k]] = q; else M.br.push_back(q); s.made.push_back(q); }
    for (size_t k = ix.size(); k > bs.size(); k--) M.br.erase(M.br.begin() + ix[k - 1]); g_rev++;
}
// Runs once a frame, and before anything is written. Edits show up as brushes that are no longer the ones made here.
static void stairSync(bool force = false) {
    pipeSync(force); cliffSync(force); static u32 rev = 0; if (M.stairs.empty()) return; bool any = force || rev != g_rev; for (auto& q : M.stairs) any |= q.second.dirty; if (!any) return; std::vector<int> ids; for (auto& q : M.stairs) ids.push_back(q.first); wholeStairs();
    for (int id : ids) {
        Stair& s = M.stairs[id]; std::vector<int> ix = groupB(id); if (ix.empty() && !s.made.empty()) { M.stairs.erase(id); continue; } if (s.dirty || s.made.empty()) { stairBuild(id, s); continue; }
        bool broken = ix.size() != s.made.size(), painted = false; std::vector<std::pair<int, int>> ch; for (size_t k = 0; k < ix.size() && !broken; k++) { const Brush &a = *s.made[k], &b = *M.br[ix[k]]; if (&a == &b) continue; broken = !sameShape(a, b); for (size_t j = 0; j < b.f.size() && !broken; j++) if (!sameTex(a.f[j].t, b.f[j].t)) { ch.push_back({ (int)k, (int)j }); painted = true; } }
        if (broken) { finalizeStair(id); say("The stairs were cut up, so they are plain brushes now. Undo brings the live ones back"); continue; }
        if (painted) {   // the first changed side of every kind counts for all steps
            const StairPlan p = stairPlan(s); Stair n = s; std::map<int, std::pair<int, int>> first; for (auto& c : ch) { int part = partOf(s, p, s.kinds[c.first], s.made[c.first]->f[c.second].p.n); if (part != SP_HIDDEN) first.insert({ part, c }); } bool all = first.count(SP_TREAD) && first.count(SP_RISER);
            for (auto& c : first) { if (all && (c.first == SP_FSIDE || c.first == SP_BACK) && s.part[c.first].t.mat == caulkMat()) continue; stairAdopt(n, p, s.kinds[c.second.first], M.br[ix[c.second.first]]->f[c.second.second], s.made[c.second.first]->f[c.second.second].t); } s = n; stairBuild(id, s); continue;   // painting the whole thing leaves the caulk alone
        }
        for (size_t k = 0; k < ix.size(); k++) s.made[k] = M.br[ix[k]];
    } rev = g_rev;
}
