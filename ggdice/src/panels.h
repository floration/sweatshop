// panels.h - what all themes share: the view of the table with the mouse in it, the keys, and one frame from start to end
#pragma once
#include "alchemy.h"

static const Theme THEMES[] = { { "Alchemy", alch::panels, alch::over } };   // a new look is a new header and a line here
static int g_theme = 0;

static void mouseRay(float mx, float my, vec3& o, vec3& d) { auto& c = A.gs.cam; o = vec3(c[0][0], c[0][1], c[0][2]); float x = (mx / A.uw * 2 - 1) * c[2][3] * c[1][3], y = (1 - my / A.uh * 2) * c[2][3]; d = norm(vec3(c[3][0], c[3][1], c[3][2]) + vec3(c[1][0], c[1][1], c[1][2]) * x + vec3(c[2][0], c[2][1], c[2][2]) * y); }
static bool project(vec3 p, int& x, int& y) { auto& c = A.gs.cam; vec3 q = p - vec3(c[0][0], c[0][1], c[0][2]); float z = dot(q, vec3(c[3][0], c[3][1], c[3][2])); if (z < .1f) return false; x = (int)((dot(q, vec3(c[1][0], c[1][1], c[1][2])) / z / c[2][3] / c[1][3] * .5f + .5f) * A.uw); y = (int)((.5f - dot(q, vec3(c[2][0], c[2][1], c[2][2])) / z / c[2][3] * .5f) * A.uh); return true; }
static int pickDie(float mx, float my, int* face, float* at = nullptr) {
    vec3 o, d; mouseRay(mx, my, o, d); int best = -1; float bt = 1e9f; for (int i = 0; i < (int)A.w.b.size(); i++) { const Body& b = A.w.b[i]; const Shape& s = g_shape[b.shape]; vec3 lo = qrot(qconj(b.q), o - b.p), ld = qrot(qconj(b.q), d); float tn = -1e9f, tf = 1e9f; int fn = 0; for (int f = 0; f < (int)s.n.size(); f++) { float h = dot(lo, s.n[f]) - s.d * b.size, v = dot(ld, s.n[f]); if (fabsf(v) < 1e-7f) { if (h > 0) tn = 1e9f; continue; } float t = -h / v; if (v < 0) { if (t > tn) { tn = t; fn = f; } } else tf = std::min(tf, t); } if (tn < tf && tn > 0 && tn < bt) { bt = tn; best = i; if (face) *face = fn; } } if (at) *at = bt; return best;
}
static int pickGroup(float mx, float my, float before) { vec3 o, d; mouseRay(mx, my, o, d); int best = -1; for (int k = 0; k < (int)A.g.grp.size(); k++) { const Placed& q = A.g.grp[k]; for (int i = q.first; i < q.first + q.n; i++) if (partRay(A.g.part[i], o, d, before)) best = k; if (q.lamp >= 0) { vec3 e = A.g.lamp[q.lamp].p - o; float b = dot(e, d), r = A.g.lamp[q.lamp].r * 1.2f; if (b > 0 && b < before && dot(e, e) - b * b < r * r) { before = b; best = k; } } } return best; }
static vec3 onTable(float mx, float my, float h) { vec3 o, d; mouseRay(mx, my, o, d); float t = d.y < -.02f ? (h - o.y) / d.y : 20; return o + d * std::max(0.f, t); }

static void viewport() {
    Input& in = ui.in; bool free_ = !ui.overPanel() && !ui.blocked; int dx = in.mx - A.lastX, dy = in.my - A.lastY; A.lastX = in.mx; A.lastY = in.my; float mx = (float)in.mx, my = (float)in.my;
    if ((in.press || in.rpress) && free_ && ui.active == 0) {
        ui.focus = 0; int f = 0; float at; int i = pickDie(mx, my, &f, &at), k = A.w.running ? -1 : pickGroup(mx, my, at); A.dragX = in.mx; A.dragY = in.my; A.moved = false; A.drag = in.press ? 1 : 4;
        if (k >= 0) { const Placed& q = A.g.grp[k]; A.grabO = q.at - onTable(mx, my, 0); if (q.lamp >= 0) { A.on = ON_LAMP; A.selL = q.lamp; if (in.press) A.drag = 6; } else { A.on = ON_PROP; A.selP = q.def; A.drag = in.press ? 5 : 8; } }
        else if (i >= 0) { bool same = i == A.sel; A.sel = i; if (in.press) A.face = f; A.on = ON_DIE; if (in.press) { if (!A.close && !A.w.running) { A.drag = A.place ? 7 : 2; A.grabO = A.w.b[i].p - onTable(mx, my, A.w.b[i].p.y); } } else if (!A.w.running) { A.drag = 3; A.showRoll = false; } if (A.close && !same) setAim(); }
    }
    if (abs(in.mx - A.dragX) + abs(in.my - A.dragY) > 4) A.moved = true;
    if ((A.drag == 1 && in.down) || (A.drag == 4 && in.rdown)) { A.yawT -= dx * .006f; A.pitchT = clampf(A.pitchT + dy * .005f, .06f, 1.5f); }
    if (A.drag == 2 && in.down && A.moved && A.grab < 0) { A.grab = A.sel; A.grabV = vec3(); A.showRoll = false; }
    if (A.drag == 7 && in.down && A.moved) { Body& b = A.w.b[A.sel]; vec3 p = onTable(mx, my, b.p.y) + A.grabO; b.p.x = clampf(p.x, -60, 60); b.p.z = clampf(p.z, -60, 60); A.showRoll = false; }
    if (A.drag == 5 && in.down && A.moved && A.selP < (int)A.S().prop.size()) { PropDef& p = A.S().prop[A.selP]; int g = groupOf(A.selP); if (!p.moved && g >= 0) p.yaw = A.g.grp[g].yaw; vec3 q = onTable(mx, my, 0) + A.grabO; p.moved = true; p.x = clampf(q.x, -50, 50); p.z = clampf(q.z, -50, 50); A.showRoll = false; }
    if (A.drag == 6 && in.down && A.moved && A.selL < (int)A.S().lamp.size()) { LampDef& l = A.S().lamp[A.selL]; vec3 q = onTable(mx, my, 0) + A.grabO; l.x = clampf(q.x, -35, 35); l.z = clampf(q.z, -35, 35); if (l.x == 0) l.x = .01f; }
    if (A.drag == 8 && in.rdown && dx && A.selP < (int)A.S().prop.size()) { PropDef& p = A.S().prop[A.selP]; p.yaw = wrapf(p.yaw + dx * .01f + PI, 2 * PI) - PI; }
    if (A.drag == 3 && in.rdown) { Body& b = A.w.b[A.sel]; auto& c = A.gs.cam; quat q = qmul(qaxis(vec3(c[2][0], c[2][1], c[2][2]), dx * .011f), qaxis(vec3(c[1][0], c[1][1], c[1][2]), dy * .011f)); if (dx || dy) { b.q = qnorm(qmul(q, b.q)); float low = 0; for (auto& v : g_shape[b.shape].verts) low = std::min(low, World::corner(b, v).y); b.p.y = -low + .02f; if (A.close) A.aimT = b.p; } }
    if (!in.down && A.grab >= 0) { Body& b = A.w.b[A.grab]; b.v = A.grabV * .8f; float l = len(b.v); if (l > 24) b.v = b.v * (24 / l); b.w = cross(vec3(0, 1, 0), b.v) * .9f + vec3(A.rng.range(-5, 5), A.rng.range(-5, 5), A.rng.range(-5, 5)); b.in = len2(b.p.x - A.w.mid.x, b.p.z - A.w.mid.z) + World::radius(b) < A.w.wall; A.grab = -1; A.w.begin(ROLL_HAND); }
    if (!in.down && !in.rdown) A.drag = 0; if (in.wheel && free_) A.distT = clampf(A.distT * powf(.9f, (float)in.wheel), 2.f, 110);
    if (ui.focus == 0 && !ui.pop) { std::vector<int> keys = in.keys; for (int k : keys) { if (in.ctrl) { if (k == 'Z') { if (in.shift) redo(); else undo(); } if (k == 'Y') redo(); if (k == 'S') fileSave(in.shift); if (k == 'O') fileOpen(); if (k == 'D') duplicatePicked(); if (k == 'C') { A.clip = A.D().look; A.clipFont = A.D().font; A.hasClip = true; say("Copied the look of this die"); } if (k == 'V' && A.hasClip) applyPreset(A.clip, A.clipFont); continue; } if (k == VK_SPACE) roll(); if (k == 'L') { A.close = false; lineUp(); setAim(); } if (k == 'C') toggleClose(); if (k == 'F') { A.close = false; setAim(); } if (k == 'M') A.place = !A.place; if (k == 'P') filePicture(); if (k == VK_TAB) { A.hidden = !A.hidden; setAim(); } if (k == VK_DELETE) removePicked(); } }
}
static bool appFrame(int w, int h, int k, std::vector<u32>* shot = nullptr) {
    double now = nowMs(); float dt = clampf((float)(now - A.lastT) / 1000, .001f, .04f); A.lastT = now; int W = w / k, H = h / k; A.uw = W; A.uh = H; ui.begin(W, H); pickFix(); updateAtlas(A.set);
    // with the whole set picked, whatever the theme changed on one die goes to all of them. Not when it swapped the set itself
    Look before = A.D().look; std::string bf = A.D().font; bool bb = A.D().bold; int bs = A.sel, bn = (int)A.set.d.size(), bw = A.swaps; THEMES[g_theme].panels(W, H);
    if (A.all && A.on == ON_DIE && bs == A.sel && bn == (int)A.set.d.size() && bw == A.swaps) { DieDef& d = A.D(); for (auto& o : A.set.d) { for (int i = 0; i < NF; i++) if (d.look.f[i] != before.f[i]) o.look.f[i] = d.look.f[i]; for (int i = 0; i < NK; i++) if (d.look.c[i] != before.c[i]) o.look.c[i] = d.look.c[i]; if (d.font != bf) o.font = d.font; if (d.bold != bb) o.bold = d.bold; } }
    viewport(); pickFix(); restage();
    if (A.grab >= (int)A.w.b.size()) A.grab = -1; if (A.grab >= 0) { Body& b = A.w.b[A.grab]; float up = 1.8f * std::max(A.g.big, 1.f); vec3 p = onTable((float)ui.in.mx, (float)ui.in.my, up); if (A.g.grp.empty()) { float r = len2(p.x, p.z), lim = A.w.wall - World::radius(b) * 1.2f; if (r > lim) { p.x *= lim / r; p.z *= lim / r; } } else { p.x = clampf(p.x, -40, 40); p.z = clampf(p.z, -40, 40); } p.y = up; vec3 np = b.p + (p - b.p) * std::min(1.f, dt * 16); A.grabV = A.grabV + ((np - b.p) * (1 / dt) - A.grabV) * std::min(1.f, dt * 14); b.p = np; b.q = qnorm(qmul(qaxis(norm(vec3(A.grabV.z, .3f, -A.grabV.x)), std::min(.12f, len(A.grabV) * dt * .3f)), b.q)); }
    if (A.w.running) { bool done = A.w.advance(dt, A.rng); int st = A.S().table; for (auto& c : A.w.hits) S.clack(c.power, c.x, clampf(c.size, .6f, 2), st == MT_WOOD || st == MT_FELT || st == MT_LEATHER); if (done) rollDone(); } A.w.hits.clear();
    if (A.close) A.aimT = A.w.b[A.sel].p; float e = 1 - expf(-dt * 9); A.aim = A.aim + (A.aimT - A.aim) * e; A.dist += (A.distT - A.dist) * e; float e2 = 1 - expf(-dt * 22); A.yaw += (A.yawT - A.yaw) * e2; A.pitch += (A.pitchT - A.pitch) * e2; if (len(A.aim - A.aimT) < .002f) A.aim = A.aimT; if (fabsf(A.dist - A.distT) < .002f) A.dist = A.distT; if (fabsf(A.yaw - A.yawT) < .0005f) A.yaw = A.yawT; if (fabsf(A.pitch - A.pitchT) < .0005f) A.pitch = A.pitchT;
    if (!ui.in.down && !ui.in.rdown && !ui.numId && ui.focus == 0 && (ui.in.release || !ui.in.keys.empty() || ui.in.wheel || A.wantFrame || ui.resId)) remember();
    updateAtlas(A.set); vec3 eye = eyePos(A.yaw); float focus = A.dist * 1.75f; { Body& b = A.w.b[A.sel]; vec3 f = norm(A.aim - eye); if (A.close) focus = dot(b.p - eye, f) - World::radius(b) * .75f; else if (!A.g.grp.empty()) focus = dot(A.w.mid + vec3(0, A.g.big * .5f, 0) - eye, f); } fillScene(A.gs, A.set, A.w, A.g, (float)w / h, eye, A.aim, focus);
    THEMES[g_theme].over(W, H);
    // what changed decides what starts over: a new camera keeps the light on the table
    bool moving = A.w.running || A.grab >= 0, art = !V.dirtyCells.empty(); size_t cam = sizeof A.gs.cam; bool scene = art || memcmp((char*)&A.gs + cam, (char*)&A.prev + cam, sizeof(GScene) - cam) != 0, view = scene || memcmp(&A.gs, &A.prev, cam) != 0; if (V.acc.w != w || V.acc.h != h) view = true; A.prev = A.gs; if (scene) A.lightN = 0; if (view) A.viewN = 0;
    Job j = jobFor(w, h, k); if (view && A.level) j.div = A.level + 1; static int turn = 0; j.chan = turn++ % 3; j.viewSpp = 3; j.lightSpp = scene ? (A.level ? 3 : 6) : 4;
    if (A.lightN < LIGHT_GOAL) { j.lightA = moving ? .34f : 1.f / (A.lightN + 2); A.lightN++; } if (A.viewN < VIEW_GOAL || A.lightN < LIGHT_GOAL) { j.viewA = view ? 1.f : 1.f / (std::min(A.viewN, A.lightN < LIGHT_GOAL ? 20 : 9999) + 1); static int wasDiv = 1; if (!view && wasDiv > 1) { j.viewA = 1; A.viewN = 0; } wasDiv = j.div; A.viewN++; }
    bool ok = vkFrame(A.gs, ui.px.data(), W, H, j, shot); if (!ok) { A.lightN = std::min(A.lightN, 2); A.viewN = 0; return false; }
    if (j.viewA > 0) { A.ms = V.gpuMs; if (view) { if (A.ms > 34 && A.level < 3) A.level++; else if (A.ms < 7 && A.level > 0) A.level--; } } return true;
}
