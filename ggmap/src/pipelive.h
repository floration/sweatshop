// pipelive.h - keeps live pipes and their brushes in step, the way stairlive.h does it for stairs. Included by it
#pragma once

static int livePipe() {   // the one live pipe that is selected, or has selected sides
    if (M.pipes.empty()) return 0; int id = 0; for (auto& b : M.br) { if (!isPipe(*b)) continue; bool s = b->sel; for (auto& f : b->f) s |= f.sel; if (!s) continue; if (id && id != b->group) return 0; id = b->group; } return id;
}
static void finalizePipe(int id) { M.pipes.erase(id); for (int i : groupB(id)) ed(i).group = 0; g_rev++; }
static void pipeBuild(int id, Pipe& p) {
    std::vector<int> ix = groupB(id); std::vector<Brush> bs; std::vector<PipeBit> ks; pipePieces(p, bs, ks, p.bad); p.pat = p.o.patch ? std::make_shared<std::vector<Patch>>(pipePatches(p, p.bad)) : nullptr; p.dirty = false; p.made.clear(); p.bits = ks; bool sel = ix.empty(), hid = false; int ent = 0; for (int i : ix) sel |= M.br[i]->sel; if (!ix.empty()) { hid = M.br[ix[0]]->hidden; ent = M.br[ix[0]]->ent; }
    for (size_t k = 0; k < bs.size(); k++) { Brush& b = bs[k]; b.group = id; b.sel = sel; b.hidden = hid; b.ent = ent; if (k < ix.size() && !sel) { const Brush& o = *M.br[ix[k]]; if (o.f.size() == b.f.size()) for (size_t j = 0; j < b.f.size(); j++) b.f[j].sel = o.f[j].sel; } auto q = std::make_shared<Brush>(b); if (k < ix.size()) M.br[ix[k]] = q; else M.br.push_back(q); p.made.push_back(q); }
    for (size_t k = ix.size(); k > bs.size(); k--) M.br.erase(M.br.begin() + ix[k - 1]); g_rev++;
}
static void pipeSync(bool force) {
    static u32 rev = 0; if (M.pipes.empty()) return; bool any = force || rev != g_rev; for (auto& q : M.pipes) any |= q.second.dirty; if (!any) return; std::vector<int> ids; for (auto& q : M.pipes) ids.push_back(q.first); wholeStairs();
    for (int id : ids) {
        Pipe& p = M.pipes[id]; std::vector<int> ix = groupB(id); if (ix.empty() && !p.made.empty()) { M.pipes.erase(id); continue; } if (p.dirty || p.made.empty()) { pipeBuild(id, p); if (p.made.empty()) M.pipes.erase(id); continue; }
        bool broken = ix.size() != p.made.size(), redo = false, map = false; std::map<int, FaceTex> paint; for (size_t k = 0; k < ix.size() && !broken; k++) { const Brush &a = *p.made[k], &b = *M.br[ix[k]]; if (&a == &b) continue; broken = !sameShape(a, b); for (size_t j = 0; j < b.f.size() && !broken; j++) { const FaceTex &x = a.f[j].t, &y = b.f[j].t; if (sameTex(x, y)) continue; redo = true; if (x.mat == y.mat && x.contents == y.contents && x.flags == y.flags && x.value == y.value) { map = true; continue; } if (p.bits[k].part[j] < PP_COUNT) paint.insert({ p.bits[k].part[j], y }); } }
        if (broken) { finalizePipe(id); say("The pipes were cut up, so they are plain brushes now. Undo brings the live ones back"); continue; }
        if (redo) { for (auto& t : paint) { PipeTex& x = p.t[t.first]; x.mat = t.second.mat; x.contents = t.second.contents; x.flags = t.second.flags; x.value = t.second.value; } if (paint.empty() && map) say("The texture runs along live pipes by itself. Its size is in their window"); pipeBuild(id, p); continue; }
        for (size_t k = 0; k < ix.size(); k++) p.made[k] = M.br[ix[k]];
    } rev = g_rev;
}
