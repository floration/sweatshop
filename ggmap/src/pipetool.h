// pipetool.h - drawing pipes from joint to joint, connecting boxes, and pulling joints and radii around later. Included by tools.h
#pragma once

static PipeOpt g_pipe; static double g_pipeR = 16; static bool g_pipeSquare = false, g_pipeRest = true;   // for the next pipes
static struct { int id = 0, seg = -1, joint = -1; } PP;   // the picked part of the selected pipe
static struct { int id = 0; std::vector<int> trail; V3 at, n; bool rest = false; BrushP eat; } PT;   // the run being drawn: trail holds the joints clicked so far. Before the first segment: at, lying on a surface with the normal n
struct PipeAim { bool ok = false; V3 p, n; int id = 0, joint = -1, seg = -1; BrushP box; };   // what the pointer means: a place, a joint, a pipe to branch off from, or a box

static bool pipeOn() { if (!PP.id || A.play || A.tool != T_SELECT || A.mode != SM_BRUSH || g_sub || livePipe() != PP.id) return false; const Pipe& p = M.pipes[PP.id]; return (PP.seg >= 0 && PP.seg < (int)p.s.size()) || (PP.joint >= 0 && PP.joint < (int)p.j.size()); }
static void pipePickPart(int id, int seg, int joint) { PP.id = id; PP.seg = seg; PP.joint = joint; A.wantFrame = true; }
static void pipePick(const Hit& h) { if (h.b < 0 || h.b >= (int)M.br.size() || !isPipe(*M.br[h.b])) return; int id = M.br[h.b]->group; if (livePipe() != id) return; const Pipe& p = M.pipes[id]; auto ix = groupB(id); size_t k = std::find(ix.begin(), ix.end(), h.b) - ix.begin(); if (k < p.bits.size()) pipePickPart(id, p.bits[k].seg, p.bits[k].seg >= 0 ? -1 : p.bits[k].joint); }
static void pipeEdit(int id, const std::function<bool(Pipe&)>& fn) { if (!M.pipes.count(id)) return; Pipe q = M.pipes[id]; if (!fn(q)) return; pushUndo("pipe"); q.dirty = true; M.pipes[id] = q; stairSync(true); A.wantFrame = true; }
static void pipeSelect(int id) { clearSel(); for (int i : groupB(id)) ed(i).sel = true; g_rev++; stairSync(true); }
static std::string pipeSays(const Pipe& p) { int n = (int)p.s.size(), k = 0; for (size_t j = 0; j < p.j.size(); j++) k += pipeDegree(p, (int)j) > 2; std::string s = std::to_string(n) + (n == 1 ? " segment" : " segments"); if (k) s += ", " + std::to_string(k) + (k == 1 ? " split" : " splits"); return s; }
static bool pipeTight(const Pipe& p) { for (char c : p.bad) if (c) return true; return false; }
static double pipeStep(double r) { return r < 16 ? 1 : r < 64 ? 2 : 8; }
static int pipeJoin(int a, int b) {   // the pipes b become part of a. Returns what has to be added to their joint numbers
    Pipe& p = M.pipes[a]; const Pipe q = M.pipes[b]; const int n = (int)p.j.size(); p.j.insert(p.j.end(), q.j.begin(), q.j.end()); for (PipeSeg s : q.s) { s.a += n; s.b += n; p.s.push_back(s); } p.dirty = true; M.pipes.erase(b); std::vector<char> k(M.br.size(), 0); for (int i : groupB(b)) k[i] = 1; eraseBrushes(k); return n;
}
static void pipeEat(const std::vector<BrushP>& bs) { std::vector<char> k(M.br.size(), 0); for (size_t i = 0; i < k.size(); i++) for (auto& b : bs) if (b && (M.br[i] == b || (sameShape(*M.br[i], *b) && len(M.br[i]->mn - b->mn) < .01 && !M.br[i]->group))) k[i] = 1; eraseBrushes(k); }
static bool isBox(const Brush& b) { if (b.f.size() != 6 || b.group) return false; for (auto& f : b.f) if (!axisV(f.p.n)) return false; return true; }

// ---- connecting boxes ----
static bool pipeBoxes() {   // every selected box becomes a joint. The shortest way to connect them all, so boxes in the middle become splits
    std::vector<BrushP> bs; for (int i : selB()) if (!M.br[i]->group) bs.push_back(M.br[i]); if (bs.size() < 2) { say("Select two or more boxes first, they become the joints of the pipe"); return false; }
    Pipe p; p.o = g_pipe; pipeTextures(p, A.mat, texScale()); const size_t n = bs.size(); std::vector<double> r; for (auto& b : bs) { V3 z = b->mx - b->mn; p.j.push_back((b->mn + b->mx) * .5); r.push_back(std::max(1., std::min(z.x, std::min(z.y, z.z)) * .5)); }
    std::vector<double> best(n, 1e30); std::vector<int> from(n, 0); std::vector<char> in(n, 0); in[0] = 1; for (size_t i = 1; i < n; i++) best[i] = len(p.j[i] - p.j[0]);
    for (size_t m = 1; m < n; m++) { int k = -1; for (size_t i = 0; i < n; i++) if (!in[i] && (k < 0 || best[i] < best[k] - 1e-6)) k = (int)i; in[k] = 1; pipeRoute(p, from[k], k, std::min(r[k], r[from[k]]), g_pipeSquare); for (size_t i = 0; i < n; i++) if (!in[i] && len(p.j[i] - p.j[k]) < best[i] - 1e-6) { best[i] = len(p.j[i] - p.j[k]); from[i] = k; } }
    pipeWeld(p); if (p.s.empty()) { say("Those boxes are all in the same place"); return false; } pushUndo("connect boxes"); pipeEat(bs); clearSel(); int id = M.nextGroup++; M.pipes[id] = p; stairSync(true); dropEmptyBrushEnts(); if (A.tool != T_SELECT) setTool(T_SELECT); A.mode = SM_BRUSH; PP.id = 0; LAST.kind = 0;
    const Pipe& q = M.pipes[id]; say(pipeTight(q) ? "Connected %d boxes. The red ones are too close together for pipes this thick" : "Connected %d boxes. Click a pipe to change its radius, drag the boxes to move them", (int)n); return true;
}
static bool pipeCubes() {   // whether nothing but boxes is selected that look like joints, not like walls or floors
    int n = 0; for (auto& e : M.en) if (e->sel && e->point) return false; for (int i : selB()) { const Brush& b = *M.br[i]; const V3 z = b.mx - b.mn; if (!isBox(b) || std::max(z.x, std::max(z.y, z.z)) > 4 * std::min(z.x, std::min(z.y, z.z))) return false; n++; } return n > 1;
}
static void pipeStart(bool patch) { if (pipeCubes()) { g_pipe.patch = patch; pipeBoxes(); return; } setTool(T_PIPE); g_pipe.patch = patch; }

// ---- drawing ----
static bool piping() { return A.tool == T_PIPE && W.step > 0; }
static void pipeCheck() {   // undo may have taken away what the run was going on from
    if (!piping() || !PT.id) return; auto q = M.pipes.find(PT.id); if (q == M.pipes.end()) { drawReset(); return; } while (!PT.trail.empty() && PT.trail.back() >= (int)q->second.j.size()) PT.trail.pop_back(); if (PT.trail.empty()) drawReset();
}
static V3 pipeLast() { return PT.id ? M.pipes[PT.id].j[PT.trail.back()] : PT.rest ? PT.at + PT.n * g_pipeR : PT.at; }
static V3 pipeFrom(V3 to) { V3 a = pipeLast(); return !PT.id && PT.rest && dot(norm(to - a), PT.n) > .7 ? PT.at : a; }   // a pipe that leaves straight out of a wall starts at the wall
static bool pipeNear(int& id, int& joint) { double best = 12; id = 0; for (auto& q : M.pipes) for (size_t j = 0; j < q.second.j.size(); j++) { if (piping() && q.first == PT.id && (int)j == PT.trail.back()) continue; double d = distTo(q.second.j[j]); if (d < best) { best = d; id = q.first; joint = (int)j; } } return id != 0; }
static PipeAim pipeAim(V3 o, V3 d) {
    PipeAim t; const bool on = piping(); if (pipeNear(t.id, t.joint)) { t.ok = true; t.p = M.pipes[t.id].j[t.joint]; return t; } Hit h = pick(o, d, false, false);
    if (h.b >= 0 && ui.in.ctrl && isBox(*M.br[h.b])) { t.box = M.br[h.b]; t.p = (t.box->mn + t.box->mx) * .5; t.ok = true; return t; }
    if (h.b >= 0 && isPipe(*M.br[h.b])) {   // branches off from the middle of another one
        const int id = M.br[h.b]->group; const Pipe& p = M.pipes[id]; auto ix = groupB(id); size_t k = std::find(ix.begin(), ix.end(), h.b) - ix.begin(); if (k < p.bits.size()) { int s = p.bits[k].seg, j = p.bits[k].joint; const int l = on && id == PT.id ? PT.trail.back() : -1; if (s < 0 && j >= 0 && j != l) { t.ok = true; t.id = id; t.joint = j; t.p = p.j[j]; return t; }
            if (s >= 0 && p.s[s].a != l && p.s[s].b != l) { V3 a = p.j[p.s[s].a], b = p.j[p.s[s].b], u = norm(b - a); const double L = len(b - a); double x = onLine(a, u, o, d); int m = 0; for (int i = 1; i < 3; i++) if (fabs(u[i]) > fabs(u[m])) m = i; if (A.snap) x = (snapTo(a[m] + u[m] * x, A.grid) - a[m]) / u[m]; x = std::max(0., std::min(L, x)); t.ok = true; t.id = id; t.seg = s; t.p = a + u * x; if (x < 1) { t.seg = -1; t.joint = p.s[s].a; } else if (x > L - 1) { t.seg = -1; t.joint = p.s[s].b; } return t; } }
    }
    if (!on) { if (!planeHit(o, d, t.p, t.n)) return t; t.ok = true; return t; } const V3 l = pipeLast(); double z;
    if (ortho()) { if (!rayPlane(o, d, A.fwd, dot(A.fwd, l), z)) return t; t.p = snapOnPlane(o + d * z, A.fwd, A.grid); }
    else if (ui.in.alt) { double s = std::max(-16384., std::min(16384., onLine(l, V3(0, 0, 1), o, d))); t.p = V3(l.x, l.y, A.snap ? snapTo(l.z + s, A.grid) : l.z + s); }
    else {   // at the same height, unless something is in the way: then onto that
        const bool flat = rayPlane(o, d, V3(0, 0, 1), l.z, z) && z < 8000, own = h.b >= 0 && isPipe(*M.br[h.b]); if (h.b >= 0 && !own && (!flat || h.t < z - .01)) { V3 p = snapOnPlane(h.p, h.n, A.grid), in = norm(p - l); t.p = !g_pipeRest || dot(in, h.n) < -.7 ? p : p + h.n * g_pipeR; } else if (flat) { t.p = snapOnPlane(o + d * z, V3(0, 0, 1), A.grid); t.p.z = l.z; } else return t;
    }
    if (ui.in.shift) { V3 v = t.p - l; int m = 0; for (int i = 1; i < 3; i++) if (fabs(v[i]) > fabs(v[m])) m = i; V3 p = l; p[m] = t.p[m]; t.p = p; } t.ok = true; return t;
}
static void pipeClick(const PipeAim& t) {
    auto joint = [&](Pipe& p) { return t.joint >= 0 ? t.joint : t.seg >= 0 ? pipeSplit(p, t.seg, t.p) : pipeAdd(p, t.p); };
    if (!piping()) { PT = {}; W.step = 1; W.n = V3(0, 0, 1); W.p0 = W.p1 = t.p; if (t.id) { if (t.seg >= 0) { pushUndo("pipe joint"); PT.trail = { joint(M.pipes[t.id]) }; } else PT.trail = { t.joint }; PT.id = t.id; g_pipeR = pipeBig(M.pipes[t.id], PT.trail[0]); pipeSelect(t.id); } else { PT.at = t.p; PT.n = t.n; PT.rest = !t.box && g_pipeRest && !ortho(); PT.eat = t.box; clearSel(); } return; }
    const V3 a = pipeFrom(t.p); if (len(t.p - a) < 1) return; pushUndo("pipe"); int id = PT.id, off = 0; if (!id) { if (t.id) id = t.id; else { clearSel(); id = M.nextGroup++; Pipe p; p.o = g_pipe; pipeTextures(p, A.mat, texScale()); M.pipes[id] = p; } } else if (t.id && t.id != id) off = pipeJoin(id, t.id);
    Pipe& p = M.pipes[id]; PipeAim u = t; if (off) { if (u.joint >= 0) u.joint += off; if (u.seg >= 0) u.seg += (int)p.s.size() - (int)g_undo.back().pipes[t.id].s.size(); } const int from = PT.id ? PT.trail.back() : pipeAdd(p, a), to = u.joint >= 0 ? u.joint : u.seg >= 0 ? pipeSplit(p, u.seg, u.p) : pipeAdd(p, u.p);
    if (!pipeRoute(p, from, to, g_pipeR, g_pipeSquare)) { doUndo(); g_redo.clear(); say("These two are connected already"); return; } if (PT.eat || t.box) pipeEat({ PT.eat, t.box }); PT.eat = nullptr; stairSync(true); dropEmptyBrushEnts(); pipeSelect(id); if (!PT.id) PT.trail = { from }; PT.id = id; PT.trail.push_back(to); W.p0 = p.j[to]; LAST.kind = 0;
    if (pipeTight(M.pipes[id])) say("Not enough room for the pipes at the red box. Move it, or make them thinner"); if (t.id) drawReset(); /* it met another pipe, the run ends here */
}
static void pipeGhost(V3 a, V3 b, double r, u32 c) { V3 u = norm(b - a), e = pipeBase(u), f = cross(u, e); const int n = 12; V3 l; for (int i = 0; i <= n; i++) { V3 v = pipeRound(e, f, i * 2 * DPI / n) * r; if (i) { seg2(a + l, a + v, c); seg2(b + l, b + v, c); if (i % 3 == 0) seg2(a + v, b + v, c); } l = v; } }
static void pipeCube(V3 p, double r, u32 c) { V3 h = V3(1, 1, 1) * (r * 1.1 + 1); box3(p - h, p + h, c); }
static void pipeHandle(V3 p, u32 c, bool hot) { double x, y; if (!proj(p, x, y)) return; int k = hot ? 5 : 4; ui.rect((int)x - k, (int)y - k, 2 * k + 1, 2 * k + 1, rgb(0x101010)); ui.rect((int)x - k + 1, (int)y - k + 1, 2 * k - 1, 2 * k - 1, c); }
static void pipeFrame(V3 o, V3 d) {
    const bool on = piping(); if (on && ui.in.wheel && !ui.in.ctrl) { double s = pipeStep(g_pipeR - (ui.in.wheel < 0 ? .01 : 0)); g_pipeR = std::max(1., std::min(1024., snapTo(g_pipeR + ui.in.wheel * s, s))); ui.in.wheel = 0; say("Radius %g", g_pipeR); } PipeAim t = pipeAim(o, d); if (!t.ok) return;
    const u32 c = t.id || t.box ? C_WHITE : C_NEW; pipeCube(!on && !t.id && !t.box && g_pipeRest && !ortho() ? t.p + t.n * g_pipeR : t.p, t.id ? pipeBig(M.pipes[t.id], std::max(0, t.joint)) : g_pipeR, c); pipeHandle(t.p, c, true);
    if (on) { const V3 a = pipeFrom(t.p); W.p1 = t.p; if (!PT.id) pipeCube(a, g_pipeR, C_NEW); Pipe q; q.j = { a, t.p }; pipeRoute(q, 0, 1, g_pipeR, g_pipeSquare); for (auto& s : q.s) pipeGhost(q.j[s.a], q.j[s.b], g_pipeR, C_NEW); if (len(t.p - a) > .01) label3((a + t.p) * .5, UI::fmt(len(t.p - a)) + " long, radius " + UI::fmt(g_pipeR)); }
    if (g_vpress) pipeClick(t);
}

// ---- the selected pipe: its joints can be dragged, the radius pulled ----
static V3 pipeRim(const Pipe& p, int s, V3& w) { V3 a = p.j[p.s[s].a], b = p.j[p.s[s].b], m = (a + b) * .5, l = ortho() ? A.fwd : norm(m - eye()); w = norm(cross(b - a, l)); if (len(w) < .5) w = pipeBase(norm(b - a)); if (dot(w, A.up) + dot(w, A.right) * .1 < 0) w = -w; return m + w * p.s[s].r; }
static void pipeOverlay() {
    if (A.play || M.pipes.empty()) return; const bool tool = A.tool == T_PIPE; const int live = livePipe(); if (!tool && (A.tool != T_SELECT || A.mode != SM_BRUSH || !live)) return;
    for (auto& q : M.pipes) { if (!tool && q.first != live) continue; const Pipe& p = q.second; if (tool && p.j.size() > 400) continue; for (size_t j = 0; j < p.j.size(); j++) { const bool bad = j < p.bad.size() && p.bad[j], on = pipeOn() && PP.joint == (int)j; u32 c = bad ? C_BAD : on ? C_WHITE : C_NEW; pipeCube(p.j[j], pipeBig(p, (int)j), c); pipeHandle(p.j[j], c, on); if (bad && q.first == live) label3(p.j[j] + A.up * (18 * pixelAt(p.j[j])), "too close", C_BAD); } }
    if (!pipeOn() || PP.seg < 0) return; const Pipe& p = M.pipes[PP.id]; auto ix = groupB(PP.id); if (p.pat) curveLines(PP.id, C_WHITE, PP.seg); else for (size_t k = 0; k < ix.size() && k < p.bits.size(); k++) if (p.bits[k].seg == PP.seg) edges3(*M.br[ix[k]], C_WHITE); V3 w, r = pipeRim(p, PP.seg, w); seg2((p.j[p.s[PP.seg].a] + p.j[p.s[PP.seg].b]) * .5, r, C_WHITE); pipeHandle(r, C_WHITE, true); if (D.kind == DR_PRAD) label3(r + A.up * (18 * pixelAt(r)), "radius " + UI::fmt(p.s[PP.seg].r));
}
static bool pipeGrab(V3 o, V3 d) {
    const int id = livePipe(); if (!id || A.mode != SM_BRUSH) return false; const Pipe& p = M.pipes[id]; if (!ui.in.ctrl && pipeOn() && PP.seg >= 0) { V3 w, r = pipeRim(p, PP.seg, w); if (distTo(r) < 9) { if (g_vpress) { dragBegin(DR_PRAD, r, o); D.h = Hit(); D.st = id; D.sd = PP.seg; D.q.x = w; D.sBase = onLine(r, w, o, d); } return true; } }
    double best = 10; int k = -1; for (size_t j = 0; j < p.j.size(); j++) { double x = distTo(p.j[j]); if (x < best) { best = x; k = (int)j; } } if (k < 0) return false; pipeHandle(p.j[k], C_WHITE, true); if (!g_vpress) return true;
    if (ui.in.ctrl) { const int a = PP.joint; if (pipeOn() && a >= 0 && a != k) { double r = std::min(pipeBig(p, a), pipeBig(p, k)); bool ok = !pipeLinked(p, a, k); pipeEdit(id, [&](Pipe& q) { return pipeRoute(q, a, k, r, g_pipeSquare); }); say(ok ? "Connected" : "These two are connected already"); } pipePickPart(id, -1, k); return true; }
    dragBegin(DR_PJOINT, p.j[k], o); D.h = Hit(); D.st = id; D.sd = k; D.sBase = D.vert ? onLine(p.j[k], V3(0, 0, 1), o, d) : 0; return true;
}
static void pipeDrag(V3 o, V3 d) {
    if (!D.start.pipes.count(D.st)) return; if (D.kind == DR_PRAD) { double r0 = D.start.pipes[D.st].s[D.sd].r, st = A.snap ? std::max(1., std::min(A.grid, pipeStep(r0))) : .5, r = std::max(1., std::min(4096., snapTo(r0 + onLine(D.grab, D.q.x, o, d) - D.sBase, st))); if (fabs(r - r0 - D.s) > 1e-9) { dragApply("pipe radius"); D.s = r - r0; Pipe& p = M.pipes[D.st]; p.s[D.sd].r = r; p.dirty = true; } return; }
    V3 g = D.grab + D.base, p = dragPoint(o, d, g, D.vert, g + (D.delta - D.base)), st = p - g; if (D.vert && !ortho()) st = st - V3(0, 0, D.sBase); V3 dl = D.base + moveDelta(st, g, D.vert); if (len(dl - D.delta) > 1e-9) { dragApply("pipe joint"); D.delta = dl; Pipe& q = M.pipes[D.st]; q.j[D.sd] = q.j[D.sd] + dl; q.dirty = true; } V3 e = D.grab + D.delta; seg2(D.grab, e, C_WHITE, 1, 4); label3(e - A.up * (18 * pixelAt(e)), UI::fmt(e.x) + "  " + UI::fmt(e.y) + "  " + UI::fmt(e.z));
}
static void pipeDrop() {   // let go: a joint dropped on another one becomes the same joint
    if (D.kind != DR_PJOINT) return; if (!D.changed) { pipePickPart(D.st, -1, D.sd); return; } if (!M.pipes.count(D.st)) return; Pipe& p = M.pipes[D.st]; int n = 0; for (V3 v : p.j) n += len(v - p.j[D.sd]) < .5; if (n < 2) return; pipeWeld(p); PP.id = 0; if (p.s.empty()) { doUndo(); g_redo.clear(); return; } stairSync(true); say("Joined");
}
static void pipeRadius(int s, double r) { pipeEdit(PP.id, [&](Pipe& q) { q.s[s].r = std::max(1., std::min(4096., r)); return true; }); }
static void pipeRemove() { const int s = PP.seg, j = PP.joint, id = PP.id; if (M.pipes[id].s.size() < 2) { deleteSel(); return; } pipeEdit(id, [&](Pipe& q) { if (s >= 0) pipeDropSeg(q, s); else pipeDropJoint(q, j); return true; }); if (M.pipes.count(id) && M.pipes[id].s.empty()) { std::vector<char> k(M.br.size(), 0); for (int i : groupB(id)) k[i] = 1; M.pipes.erase(id); eraseBrushes(k); } PP.id = 0; say("Removed"); }
static void pipeGoOn(int id, int j) { setTool(T_PIPE); PT = {}; PT.id = id; PT.trail = { j }; W.step = 1; W.n = V3(0, 0, 1); W.p0 = W.p1 = M.pipes[id].j[j]; g_pipeR = pipeBig(M.pipes[id], j); }
static bool pipeKey(int k) {
    if (piping()) { if (k != VK_BACK) return false; if (PT.id && PT.trail.size() > 1 && !g_undoName.empty() && g_undoName.back() == "pipe") { doUndo(); PT.trail.pop_back(); pipeCheck(); } else drawReset(); A.wantFrame = true; return true; }
    if (!pipeOn()) return false; const Pipe& p = M.pipes[PP.id]; const int n = (int)p.s.size(); if (k == VK_ESCAPE) { PP.id = 0; A.wantFrame = true; return true; } if (k == VK_BACK || k == VK_DELETE) { pipeRemove(); return true; } if (PP.seg < 0) return false; const double r = p.s[PP.seg].r;
    switch (k) { case VK_UP: pipeRadius(PP.seg, snapTo(r + pipeStep(r), pipeStep(r))); break; case VK_DOWN: pipeRadius(PP.seg, snapTo(r - pipeStep(r - .01), pipeStep(r - .01))); break; case VK_LEFT: PP.seg = (PP.seg + n - 1) % n; break; case VK_RIGHT: PP.seg = (PP.seg + 1) % n; break; default: return false; } A.wantFrame = true; return true;
}
