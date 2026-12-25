// grow.h - sketching stairs: one click, then they grow after the pointer in whole steps. 1, 2 and 3 turn and split them on the way.
// Later every flight can be picked in the 3D view and gets its own length and direction. Included by tools.h
#pragma once

struct GrowAt { Stair base; std::vector<int> tips; int way = 0, turn = 0, v = 1, last = 1; double head = 0; bool first = true, moved = false, has = false; V3 at; };   // what is set down so far, and how the next flights go on from it. v: 1 up, 0 level, -1 down. way: 0 straight, 1 left, 2 right, 3 both, 4 all three, 5 back on the left, 6 back on the right
static struct { GrowAt a; std::vector<GrowAt> back; int id = 0, n = 1; } GR;   // id: live stairs that get longer, 0 for new ones
static bool g_growDown = false;   // new sketches go down

static bool growing() { return A.tool == T_STAIRS && g_grow && W.step == 1; }
static bool growIdle() { return GR.a.first && !GR.a.moved; }   // clicked, but nothing drawn yet
static double growRise(const Stair& s) { return s.o.lock ? s.o.rise : std::max(1., stairPlan(s).r); }
static double growDeep(const Stair& s) { return s.o.lock ? s.o.deep : std::max(1., stairPlan(s).t); }
static std::vector<double> growHeads(const GrowAt& a, int tip) {
    static const std::vector<double> T[7] = { { 0 }, { 90 }, { -90 }, { 90, -90 }, { 90, 0, -90 }, { 90 }, { -90 } }; double b = a.first ? a.head + a.turn * DPI / 2 : netBase(a.base, tip); std::vector<double> r; for (double t : T[a.way]) if (a.first || netFree(a.base, tip, b + t * DPI / 180)) r.push_back(b + t * DPI / 180); return r;
}
static bool growBuild(Stair& s, std::vector<int>& tips) {   // the stairs with the flights that are growing right now
    const GrowAt& a = GR.a; s = a.base; tips.clear(); const double r = growRise(s), t = growDeep(s); const int less = s.o.topTread ? 0 : 1; for (int q : a.tips) for (double h : growHeads(a, q)) { int from = q; if (a.way > 4) { if ((int)s.net.size() + 2 > NETMAX) continue; from = netAdd(s, q, h, 0, 0, s.net[q].w); h += a.way == 5 ? DPI / 2 : -DPI / 2; } /* a double landing first */ int k = netAdd(s, from, h, GR.n * t, a.v * (GR.n + less) * r, s.net[q].w); if (k > 0) tips.push_back(k); } if (tips.empty()) return false; netDone(s); return true;
}
static void growPhase(int way) { GrowAt& a = GR.a; a.way = way; a.moved = a.has = false; a.last = GR.n; }
static bool growOn(int way) {   // sets down what is there, and goes on from its ends
    Stair s; std::vector<int> t; if (growIdle() || !growBuild(s, t)) { say(growIdle() ? "Drag the first steps out first" : "No room for another flight here"); return false; } GR.a.last = GR.n; GR.back.push_back(GR.a); GrowAt& a = GR.a; a.base = s; a.tips = t; a.first = false; a.turn = 0; growPhase(way); return true;
}
static void growWay(int way) { GrowAt& a = GR.a; if (a.way == 0 && (a.first || a.moved)) growOn(way); else a.way = way; A.wantFrame = true; }   // the first press sets the flight down, more of them only change the turn
static void growBack() { if (GR.back.empty()) { drawReset(); return; } GR.a = GR.back.back(); GR.back.pop_back(); GR.n = GR.a.last; if (!GR.a.first) GR.a.moved = GR.a.has = false; }   // takes the last flights back, the ones before grow again
static void growTurn(int by) {
    GrowAt& a = GR.a; if (a.first) { a.turn = (a.turn + by) & 3; return; } const StairNode o = a.base.net[0]; for (auto& n : a.base.net) { double x = n.x - o.x, y = n.y - o.y; for (int i = 0; i < (by & 3); i++) { double t = x; x = -y; y = t; } n.x = o.x + x; n.y = o.y + y; }   // all of it, around the start
}
static void growSet(const StairOpt& n) {   // the settings on the left, for the sketch that is being drawn. Stairs that get longer keep their steps
    if (!growing() || !GR.id) g_stair = n; if (!growing()) return; auto put = [&](GrowAt& a) { StairOpt& o = a.base.o; o.under = n.under; o.thick = n.thick; o.border = n.border; o.rail = n.rail; if (a.first) { o.topTread = n.topTread; o.rise = n.rise; o.deep = n.deep; a.base.net[0].w = std::max(1., n.width); } }; put(GR.a); for (auto& a : GR.back) put(a); A.wantFrame = true;
}
static StairOpt growNow() { return growing() && GR.id ? GR.a.base.o : g_stair; }
static void sayWalls(const StairOpt& o) { if (o.border > 0) say("Side walls %g wide, %g high", o.border, o.rail); else say("No side walls"); }
static void growWalls() { static double was = 8; StairOpt o = growNow(); if (o.border > 0) { was = o.border; o.border = 0; } else o.border = was; growSet(o); sayWalls(o); }
static void growWheel(double by, bool wide) {
    StairOpt o = growNow(); const double st = A.snap ? std::max(1., std::min(A.grid, 8.)) : 1; if (wide) { double g = std::max(1., st / 2), w = 1e9; if (growing()) for (auto& n : GR.a.base.net) w = std::min(w, n.w); o.border = std::max(g, std::min(std::max(g, floor(w * .45 / g) * g), snapTo(o.border + by * g, g))); } else o.rail = std::max(0., std::min(256., snapTo(o.rail + by * st, st))); growSet(o); sayWalls(o);
}
static bool growKey(int k) {
    if (k == '5' && A.tool == T_STAIRS && g_grow) { growWalls(); return true; } if (!growing()) return false; int& v = GR.a.v; switch (k) {
    case '4': growWay(GR.a.way == 5 ? 6 : 5); break;
    case '1': growWay(GR.a.way == 1 ? 2 : 1); break; case '2': growWay(3); break; case '3': growWay(4); break; case 'R': growTurn(ui.in.shift ? 3 : 1); break; case VK_LEFT: growTurn(1); break; case VK_RIGHT: growTurn(3); break;
    case VK_UP: case VK_PRIOR: v = std::min(1, v + 1); break; case VK_DOWN: case VK_NEXT: v = std::max(-1, v - 1); break; case VK_BACK: case 'Z': growBack(); break; default: return false; } A.wantFrame = true; return true;
}

// ---- the picked flight ----
static struct { int id = 0, f = 0; } FP;
static bool flightOn() { if (!FP.id || A.play || A.tool != T_SELECT || A.mode != SM_BRUSH || netOpen() || g_sub) return false; auto q = M.stairs.find(FP.id); return q != M.stairs.end() && FP.f > 0 && FP.f < (int)q->second.net.size() && liveStair() == FP.id; }
static bool flightJoint(const Stair& s, int f) { return f > 0 && stairPlan(s).fl[f].touch; }   // no steps, only where two landings of a turn back meet
static std::string flightName(const Stair& s, int f) { int n = f; for (int i = 1; i < f; i++) n -= flightJoint(s, i); return "Flight " + std::to_string(n); }
static void flightNext(int by) { const Stair& s = M.stairs[FP.id]; const int n = (int)s.net.size() - 1; for (int i = 0; i < n; i++) { FP.f = (FP.f - 1 + by + n) % n + 1; if (!flightJoint(s, FP.f)) return; } }
static void flightPick(const Hit& h) { if (h.b < 0 || h.b >= (int)M.br.size() || !isLive(*M.br[h.b])) return; int id = M.br[h.b]->group; if (liveStair() != id) return; const Stair& s = M.stairs[id]; if (s.net.size() < 2) return; auto ix = groupB(id); size_t k = std::find(ix.begin(), ix.end(), h.b) - ix.begin(); if (k < s.kinds.size()) { FP.id = id; FP.f = std::max(1, s.kinds[k].flight); while (s.net[FP.f].from > 0 && flightJoint(s, FP.f)) FP.f = s.net[FP.f].from; } }
static V3 flightDir(const Stair& s, int f) { V3 d = netDir(s, s.net[f].from, f); return s.R * d.x + s.S * d.y; }
static V3 flightEnd(const Stair& s, int f) { const StairPlan p = stairPlan(s); const NetFlight& q = p.fl[f]; V3 v(s.net[f].x, s.net[f].y, s.net[f].z); if (q.ok) { v = q.hi == f ? (q.q[1] + q.q[2]) * .5 : (q.q[0] + q.q[3]) * .5; v.z = s.net[f].z; } return s.O + s.R * v.x + s.S * v.y + s.U * v.z; }
static int flightV(const Stair& s, int f) { double h = s.net[f].z - s.net[s.net[f].from].z; return h > 1e-6 ? 1 : h < -1e-6 ? -1 : 0; }
static int flightSteps(const Stair& s, int f) { double t = s.o.lock ? s.o.deep : 0; if (t <= 0) { StairPlan p = stairPlan(s); return p.fl[f].T; } return std::max(1, (int)floor(netRun(s, f) / t + .5)); }
static bool flightRun(Stair& s, int f, double run) { const double t = s.o.lock ? s.o.deep : 1; run = std::max(t, std::min(256 * std::max(1., growDeep(s)), run)); if (s.o.lock) run = floor(run / t + .5) * t; if (fabs(run - netRun(s, f)) < 1e-6) return false; netSetRun(s, f, run, true); netDone(s); return true; }
static void flightEdit(const std::function<bool(Stair&)>& fn) { Stair q = M.stairs[FP.id]; if (!fn(q)) return; pushUndo("flight"); q.dirty = true; M.stairs[FP.id] = q; stairSync(true); A.wantFrame = true; }
static void flightWay(int v) { flightEdit([&](Stair& q) { if (flightV(q, FP.f) == v) return false; netWay(q, FP.f, v, true); netDone(q, true); return true; }); }
static void flightLonger(int n) { flightEdit([&](Stair& q) { return flightRun(q, FP.f, netRun(q, FP.f) + n * growDeep(q)); }); }
static bool flightKey(int k) {
    if (!flightOn()) return false; const Stair& s = M.stairs[FP.id]; const int v = flightV(s, FP.f); switch (k) {
    case VK_UP: flightLonger(1); break; case VK_DOWN: flightLonger(-1); break; case VK_PRIOR: flightWay(std::min(1, v + 1)); break; case VK_NEXT: flightWay(std::max(-1, v - 1)); break;
    case VK_LEFT: flightNext(-1); break; case VK_RIGHT: flightNext(1); break; case VK_ESCAPE: FP.id = 0; break; default: return false; } A.wantFrame = true; return true;
}
static bool flightHandle(int what, double& x, double& y) { if (!proj(flightEnd(M.stairs[FP.id], FP.f), x, y)) return false; if (what) { x += 22; y -= 14; } return true; }   // 0: the end to drag, 1: up or down
static void flightDraw() {   // the picked one is outlined, with a square to pull its end and a button for up and down
    if (!flightOn()) return; const Stair& s = M.stairs[FP.id]; auto ix = groupB(FP.id); for (size_t k = 0; k < ix.size() && k < s.kinds.size(); k++) if (s.kinds[k].flight == FP.f && s.kinds[k].kind != 3 && !(s.kinds[k].kind == 2 && s.kinds[k].side > 1)) edges3(*M.br[ix[k]], C_WHITE);
    double x, y; if (!flightHandle(0, x, y)) return; V3 e = flightEnd(s, FP.f), d = flightDir(s, FP.f); double r = 26 * pixelAt(e); seg2(e - d * r, e + d * r, C_WHITE, 2); ui.rect((int)x - 7, (int)y - 7, 15, 15, rgb(0x101010)); ui.rect((int)x - 5, (int)y - 5, 11, 11, C_WHITE); if (D.kind == DR_FLIGHT) return;
    flightHandle(1, x, y); int cx = (int)x, cy = (int)y, v = flightV(s, FP.f); ui.rect(cx - 9, cy - 9, 19, 19, rgb(0x101010)); ui.rect(cx - 8, cy - 8, 17, 17, C_NEW); if (!v) ui.rect(cx - 5, cy - 1, 11, 3, rgb(0x101010)); else for (int i = 0; i < 6; i++) ui.rect(cx - i, cy + (v > 0 ? i - 3 : 3 - i), 2 * i + 1, 1, rgb(0x101010));
}
static bool flightGrab(V3 o, V3 d) {
    if (ui.in.ctrl || !flightOn()) return false; double x, y; if (flightHandle(1, x, y) && fabs(x - g_ptx) < 10 && fabs(y - g_pty) < 10) { ui.frame((int)x - 11, (int)y - 11, 23, 23, C_WHITE); if (g_vpress) flightWay(flightV(M.stairs[FP.id], FP.f) > 0 ? -1 : 1); return true; }
    if (!flightHandle(0, x, y) || hypot(x - g_ptx, y - g_pty) > 11) return false; ui.frame((int)x - 9, (int)y - 9, 19, 19, C_WHITE); if (g_vpress) { const Stair& s = M.stairs[FP.id]; V3 e = flightEnd(s, FP.f); dragBegin(DR_FLIGHT, e, o); D.h = Hit(); D.st = FP.id; D.sd = FP.f; D.sBase = onLine(e, flightDir(s, FP.f), o, d); } return true;
}
static void flightDrag(V3 o, V3 d) {
    const Stair& a = D.start.stairs[D.st]; const double t = a.o.lock ? a.o.deep : A.snap ? A.grid : 1, run = netRun(a, D.sd), want = std::max(t, std::min(256 * t, snapTo(run + onLine(D.grab, flightDir(a, D.sd), o, d) - D.sBase, t))); if (fabs(want - run - D.s) > 1e-9) { Stair n = a; bool c = flightRun(n, D.sd, want); if (c || D.changed) { dragApply("flight length"); D.s = want - run; if (c) M.stairs[D.st] = n; } }
    const Stair& q = M.stairs[D.st]; int k = flightSteps(q, D.sd); V3 e = flightEnd(q, D.sd); label3(e - A.up * (20 * pixelAt(e)), std::to_string(k) + (k == 1 ? " step" : " steps"));
}

// ---- drawing ----
static Stair growStair() { Stair s; s.o = g_stair; s.o.curve = SC_STRAIGHT; s.o.ell = 0; s.o.lock = true; s.o.byHeight = true; StairNode n; n.w = std::max(1., g_stair.width); s.net = { n }; stairTextures(s, A.mat, texScale()); return s; }
static void growFrom(int id, int f) {   // more flights on the end of one that is there
    if (!M.stairs.count(id) || f <= 0 || f >= (int)M.stairs[id].net.size()) return; const Stair s = M.stairs[id]; setTool(T_STAIRS); g_grow = true; GR = {}; W.step = 1; W.n = V3(0, 0, 1); planeAxes(W.n, W.e1, W.e2); W.p0 = W.p1 = flightEnd(s, f); GR.id = id; GR.n = flightSteps(s, f); GrowAt& a = GR.a; a.base = s; a.tips = { f }; a.first = false; a.v = flightV(s, f); if (!a.v) a.v = 1; growPhase(0);
    for (int w = 0; w < 3; w++) { a.way = w; if (!growHeads(a, f).empty()) return; } drawReset(); setTool(T_SELECT); say("Flights go on in every direction from there already");
}
static void growFinish() {
    if (growIdle()) { say("Drag the stairs out first, then click"); return; } Stair s; std::vector<int> t; if (!growBuild(s, t)) { say("No room for another flight here"); return; } int id = GR.id && M.stairs.count(GR.id) ? GR.id : 0; pushUndo("stairs"); clearSel(); if (id) { s.made = M.stairs[id].made; s.kinds = M.stairs[id].kinds; } else { id = M.nextGroup++; s.made.clear(); s.kinds.clear(); } s.dirty = true; M.stairs[id] = s; stairSync(true); for (int i : groupB(id)) if (!M.br[i]->sel) ed(i).sel = true; stairSync(true); autoHot(groupB(id));
    setTool(T_SELECT); A.mode = SM_BRUSH; LAST.kind = 0; FP.id = id; FP.f = t[0]; g_rev++; say("%s. Click a flight to pick it, pull the square to change its length", stairSays(s).c_str());
}
static bool growPoint(V3 o, V3 d, V3& p) {   // the pointer, at the height the stairs have reached
    double t; if (ortho()) { if (!rayPlane(o, d, A.fwd, dot(A.fwd, A.cursor), t)) return false; p = o + d * t; return true; } const Stair& s = GR.a.base; double z0 = (s.O + s.U * s.net[0].z).z, z = GR.a.tips.empty() ? z0 : (s.O + s.U * s.net[GR.a.tips[0]].z).z; if (o.z < z + 24) z = z0; if (!rayPlane(o, d, V3(0, 0, 1), z, t) || t > 20000) return false; p = o + d * t; return true;
}
static void growFrame(V3 o, V3 d) {
    if (W.step == 0) { V3 p, n, a, b; if (!planeHit(o, d, p, n)) return; double r = std::max(2., A.grid * .5); planeAxes(n, a, b); seg2(p - a * r, p + a * r, C_NEW, 2); seg2(p - b * r, p + b * r, C_NEW, 2); if (!g_vpress) return; W.n = ortho() ? n : V3(0, 0, 1); planeAxes(W.n, W.e1, W.e2); W.p0 = W.p1 = p; W.step = 1; A.status.clear(); /* the keys show in the bottom line */ GR = {}; GR.a.base = growStair(); GR.a.base.O = p; GR.a.tips = { 0 }; GR.a.v = g_growDown || (!ortho() && n.z < -.5) ? -1 : 1; GR.a.at = p; GR.a.has = true; return; }
    if (ui.in.wheel && !ui.in.ctrl && growNow().border > 0) { growWheel(ui.in.wheel, ui.in.shift); ui.in.wheel = 0; }   // without walls, or with Ctrl, it moves the view as always
    GrowAt& a = GR.a; V3 p; const double t = growDeep(a.base); if (growPoint(o, d, p)) {
        if (!a.has) { if (a.first) a.at = a.base.O; else a.at = p; a.has = true; } W.p0 = a.at; W.p1 = p; double x = p.x - a.at.x, y = p.y - a.at.y, l = std::max(fabs(x), fabs(y)); if (l > t * .75) a.moved = true; if (a.moved) { GR.n = std::max(1, std::min(256, (int)floor(l / t + .5))); if (a.first && l > t * .25) a.head = fabs(x) >= fabs(y) ? (x > 0 ? 0 : DPI) : (y > 0 ? DPI / 2 : -DPI / 2); } else if (!a.first) GR.n = a.last;
    }
    if (growIdle()) { double r = std::max(2., A.grid * .5); seg2(W.p0 - W.e1 * r, W.p0 + W.e1 * r, C_NEW, 2); seg2(W.p0 - W.e2 * r, W.p0 + W.e2 * r, C_NEW, 2); label3(W.p0, "Move to grow the stairs"); return; }
    Stair s; std::vector<int> tips; if (!growBuild(s, tips)) { label3(W.p1, "No room here"); if (g_vpress) growFinish(); return; } std::vector<Brush> bs; std::vector<StairPiece> ks; stairPieces(s, bs, ks); std::set<int> live(tips.begin(), tips.end()); for (size_t i = 0; i < bs.size(); i++) edges3(bs[i], ks[i].kind != 3 && live.count(ks[i].flight) ? C_WHITE : C_NEW);
    for (int k : tips) { V3 e = flightEnd(s, k), r = flightDir(s, k), c = cross(r, s.U); double q = std::min(24., s.net[k].w * .3); seg2(e, e - r * q + c * q * .6, C_WHITE, 3); seg2(e, e - r * q - c * q * .6, C_WHITE, 3); const std::string h = UI::fmt((GR.n + (s.o.topTread ? 0 : 1)) * growRise(s)); label3(e + A.up * (24 * pixelAt(e)), a.v ? std::to_string(GR.n) + (GR.n == 1 ? " step, " : " steps, ") + h + (a.v > 0 ? " up" : " down") : UI::fmt(GR.n * t) + " long, level"); }
    if (g_vpress) { if (ui.in.shift) growOn(0); else growFinish(); }
}
