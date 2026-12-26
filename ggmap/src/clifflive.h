// clifflive.h - keeps live cliffs and their brushes in step, the way pipelive.h does it for pipes. Included by stairlive.h
#pragma once

static int liveCliff() {   // the one live cliff that is selected, or has selected sides
    if (M.cliffs.empty()) return 0; int id = 0; for (auto& b : M.br) { if (!isCliff(*b)) continue; bool s = b->sel; for (auto& f : b->f) s |= f.sel; if (!s) continue; if (id && id != b->group) return 0; id = b->group; } return id;
}
static void finalizeCliff(int id) { M.cliffs.erase(id); for (int i : groupB(id)) ed(i).group = 0; g_rev++; }
static void cliffBuild(int id, Cliff& c) {
    std::vector<int> ix = groupB(id); std::vector<Brush> bs; std::vector<CliffBit> ks; cliffPieces(c, bs, ks); c.dirty = false; c.made.clear(); c.bits = ks; bool sel = ix.empty(), hid = false; int ent = 0; for (int i : ix) sel |= M.br[i]->sel; if (!ix.empty()) { hid = M.br[ix[0]]->hidden; ent = M.br[ix[0]]->ent; }
    for (size_t k = 0; k < bs.size(); k++) { Brush& b = bs[k]; b.group = id; b.sel = sel; b.hidden = hid; b.ent = ent; if (k < ix.size() && !sel) { const Brush& o = *M.br[ix[k]]; if (o.f.size() == b.f.size()) for (size_t j = 0; j < b.f.size(); j++) b.f[j].sel = o.f[j].sel; } auto q = std::make_shared<Brush>(b); if (k < ix.size()) M.br[ix[k]] = q; else M.br.push_back(q); c.made.push_back(q); }
    if (ix.size() > bs.size()) { size_t n = 0, k = 0; for (size_t i = 0; i < M.br.size(); i++) if (M.br[i]->group != id || k++ < bs.size()) M.br[n++] = M.br[i]; M.br.resize(n); } g_rev++;
}
static void cliffSync(bool force) {
    static u32 rev = 0; if (M.cliffs.empty()) return; bool any = force || rev != g_rev; for (auto& q : M.cliffs) any |= q.second.dirty; if (!any) return; std::vector<int> ids; for (auto& q : M.cliffs) ids.push_back(q.first); wholeStairs();
    for (int id : ids) {
        Cliff& c = M.cliffs[id]; std::vector<int> ix = groupB(id); if (ix.empty() && !c.made.empty()) { M.cliffs.erase(id); continue; } if (c.dirty || c.made.empty()) { cliffBuild(id, c); if (c.made.empty()) M.cliffs.erase(id); continue; }
        bool broken = ix.size() != c.made.size(), redo = false, map = false; std::map<int, FaceTex> paint; for (size_t k = 0; k < ix.size() && !broken; k++) { const Brush &a = *c.made[k], &b = *M.br[ix[k]]; if (&a == &b) continue; broken = !sameShape(a, b); for (size_t j = 0; j < b.f.size() && !broken; j++) { const FaceTex &x = a.f[j].t, &y = b.f[j].t; if (sameTex(x, y)) continue; redo = true; if (x.mat == y.mat && x.contents == y.contents && x.flags == y.flags && x.value == y.value) { map = true; continue; } if (c.bits[k].part[j] < CP_COUNT) paint.insert({ c.bits[k].part[j], y }); } }
        if (broken) { finalizeCliff(id); say("The cliff was cut up, so it is plain brushes now. Undo brings the live one back"); continue; }
        if (redo) { for (auto& t : paint) { PipeTex& x = c.t[t.first]; x.mat = t.second.mat; x.contents = t.second.contents; x.flags = t.second.flags; x.value = t.second.value; } if (paint.empty() && map) say("The texture runs over a live cliff by itself. Its size is in the window"); cliffBuild(id, c); continue; }
        for (size_t k = 0; k < ix.size(); k++) c.made[k] = M.br[ix[k]];
    } rev = g_rev;
}
