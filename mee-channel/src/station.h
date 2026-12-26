// station.h - where rounds get split: on a chopping block, later with a hydraulic splitter. Part of Game (game.h).
//
// The splitter's own space: x runs along the beam from the engine to the wedge, y up, z toward whoever works it.
#pragma once

inline Log* Game::onStation() const { for (Log* g : logs) if (g->on) return g; return 0; }
inline float Game::ramDeep(const Log& g) const { return clampf((st.lx + g.length() * 0.5f - SPL_EDGE) / (g.length() * 0.5f), 0, 1); }   // 0: at the wedge, 1: it bursts
inline bool Game::stationNear(vec3 p) const { return st.kind && st.kind == stationOwned() && len(V(p.x - st.p.x, 0, p.z - st.p.z)) < 5.0f && hypotf(pos.x - st.p.x, pos.z - st.p.z) < 6.5f; }
inline bool Game::liftable(const Log& g) const { return g.b.m <= (st.kind == 2 ? LIFT_KG : HAND_KG); }

// is there room for it here? It has to stand clear of trees, stumps and wood that still needs work
inline bool Game::stationRoom(int kind, vec3 p, float yw) const {
    for (const Yard& y : yards) if (hypotf(y.p.x - p.x, y.p.z - p.z) < (kind == 2 ? 3.2f : 2.4f)) return false; const int n = kind == 2 ? 5 : 1; const float R = kind == 2 ? 0.36f : BLOCK_R; for (int k = 0; k < n; k++) { float u = n > 1 ? lerpf(SPL_X0 + 0.2f, SPL_X1 - 0.2f, k / (n - 1.0f)) : 0, x = p.x + cosf(yw) * u, z = p.z + sinf(yw) * u; if (fabsf(x) > World::FX - 0.8f || z < World::FZ0 + 0.8f || z > World::FZ1 - 0.8f) return false; if (hypotf(x - pos.x, z - pos.z) < R + 0.3f) return false;
        for (int i : nearT) { const WTree& t = w.trees[i]; if (hypotf(t.p.x - x, t.p.z - z) < R + t.d.D * 0.62f + 0.06f) return false; } for (const Prop& o : w.rocks) if (o.s > 0.15f && hypotf(o.p.x - x, o.p.z - z) < R + o.s * 0.8f) return false;
        for (const Log* g : logs) { if (g->done || g->on) continue; vec3 a = g->at(V(g->b.com.x, g->s0, g->b.com.z)), v = g->b.R.y, q = V(x, p.y + 0.3f, z) - a; float s = clampf(dot(q, v), 0, g->length()); vec3 c = a + v * s; float r0 = g->poly.empty() ? radY(w.trees[g->wi].d, g->s0 + s) : sqrtf(g->area(w.trees[g->wi].d) / PI); if (hypotf(c.x - x, c.z - z) < R + r0 + 0.05f) return false; } }
    return true;
}
inline void Game::poseStation() { // it stands the way the ground slopes; a block gets bedded in level
    vec3 X0 = V(cosf(st.yaw), 0, sinf(st.yaw)), Z0 = cross(X0, V(0, 1, 0)); auto G = [&](vec3 o) { return w.ground(st.p.x + o.x, st.p.z + o.z); }; if (st.kind == 1) { float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 8; i++) { float a = i * PI / 4, y = G(V(cosf(a), 0, sinf(a)) * BLOCK_R); lo = tmin(lo, y); hi = tmax(hi, y); } st.p.y = lerpf(lo, hi, 0.6f); st.R.x = X0; st.R.y = V(0, 1, 0); st.R.z = Z0; return; }
    vec3 X = norm(X0 * 1.8f + V(0, G(X0 * 0.9f) - G(X0 * -0.9f), 0)), Z = norm(Z0 * 0.7f + V(0, G(Z0 * 0.35f) - G(Z0 * -0.35f), 0)); st.p.y = (G(X0 * 0.8f) + G(X0 * -0.45f)) * 0.5f; st.R.x = X; st.R.y = norm(cross(Z, X)); st.R.z = cross(X, st.R.y);
}
inline void Game::placeStation() {
    const int k = stationOwned(); if (!k) { say("NOTHING TO SET DOWN YET. A CHOPPING BLOCK IS IN THE CATALOG.", 3); return; } const float want = pitch < -0.2f ? clampf(1.68f / tanf(-pitch), 1.3f, 3.0f) : 2.2f; bool ok = false; vec3 p = pos; float yw = 0;
    for (int d = 0; d < 7 && !ok; d++) for (int s = 0; s < 7 && !ok; s++) for (int t = 0; t < (k == 2 ? 5 : 1) && !ok; t++) { float a = yaw + ((s + 1) / 2) * (s & 1 ? 0.24f : -0.24f), l = clampf(want + ((d + 1) / 2) * (d & 1 ? 0.3f : -0.3f), 1.2f, 3.4f); vec3 f = V(sinf(a), 0, cosf(a)), rt = cross(f, V(0, 1, 0)); yw = atan2f(rt.z, rt.x) + ((t + 1) / 2) * (t & 1 ? 0.5f : -0.5f); p = pos + f * l; ok = stationRoom(k, p, yw); }
    if (!ok) { say(k == 2 ? "NO ROOM FOR THE SPLITTER HERE. LOOK AT A CLEARER SPOT." : "NO ROOM FOR THE BLOCK HERE. LOOK AT A CLEARER SPOT.", 2.6f); snd(S_STUCK, 0.25f); return; }
    endLift(); const vec3 was = st.p; while (Log* g = onStation()) { g->on = 0; g->up = false; g->b.kick(V(0, 0, 0), g->b.p); } const bool had = st.kind != 0; st = Station(); st.kind = k; st.p = p; st.yaw = yw; poseStation(); if (had) wakeNear(was, 1.6f); wakeNear(st.p, 1.4f); const vec3 X = V(cosf(yw), 0, sinf(yw)); if (k == 2) trample(st.p + X * SPL_X0, st.p + X * SPL_X1, 0.5f); else trample(st.p, st.p + X * 0.01f, 0.6f);
    sndAt(S_BOOM, 0.30f, st.p, k == 2 ? 1.2f : 1.7f); if (k == 2) sndAt(S_GLANCE, 0.10f, st.p, 0.5f); for (int i = 0; i < 6; i++) puff(st.p + V(rnd(-0.4f, 0.4f), 0.05f, rnd(-0.4f, 0.4f)), V(rnd(-0.5f, 0.5f), rnd(0.1f, 0.3f), rnd(-0.5f, 0.5f)), 0.12f, 0.4f, 0.22f, 1.2f, V(0.45f, 0.36f, 0.26f)); shake = tmin(1.0f, shake + 0.12f); dirty = true;
}
// a point of a log against the machine: the table with what hangs under it, and the cylinder on top
inline bool Game::stationHit(vec3 q, vec3& n, float& pen) const {
    if (st.kind != 2) return false; vec3 l = tmul(st.R, q - st.p); auto box = [&](float x0, float x1, float hz, float top) { if (l.x < x0 || l.x > x1 || fabsf(l.z) > hz || l.y > top || l.y < -0.5f) return false; float b = top - l.y, z = hz - fabsf(l.z), xa = l.x - x0, xb = x1 - l.x, s = tmin(z, tmin(xa, xb)); if (b < 0.12f && b < s * 1.5f) { n = st.R.y; pen = tmin(b, 0.04f); } else { n = s == z ? st.R.z * (l.z < 0 ? -1.0f : 1.0f) : st.R.x * (s == xa ? -1.0f : 1.0f); pen = tmin(s, 0.04f); } return true; }; return box(SPL_X0, SPL_PLATE - 0.05f, 0.12f, 0.80f) || box(SPL_X0, SPL_X1, SPL_W, SPL_TOP);
}

// ---- lifting a round on. It goes up through your hands, and the heavier it is the longer that takes
inline void Game::seat(const Log& g, int on, float lx, mat3& R, vec3& p) const {
    const mat3& B = g.b.R; if (on == 1) { float s = B.y.y < 0 ? -1.0f : 1.0f; vec3 x = V(B.x.x, 0, B.x.z); if (len(x) < 0.2f) x = V(B.z.x, 0, B.z.z); R.y = V(0, s, 0); R.x = norm(x); R.z = cross(R.x, R.y); p = st.p + V(0, BLOCK_H + g.length() * 0.5f, 0); return; }
    const vec3 u = -st.R.y; vec3 d; float h; if (g.poly.empty()) { d = tmul(B, u); d.y = 0; d = len(d) > 0.05f ? norm(d) : V(1, 0, 0); h = radY(w.trees[g.wi].d, g.mid()); }
    else { float best = -1; d = V(1, 0, 0); h = 0.1f; for (size_t i = 0; i < g.poly.size(); i++) { const RimPt &a = g.poly[i], &b = g.poly[(i + 1) % g.poly.size()]; float ex = b.x - a.x, ez = b.z - a.z, el = sqrtf(ex * ex + ez * ez); if (el < best || el < 1e-5f) continue; best = el; d = V(ez / el, 0, -ex / el); h = d.x * (a.x - g.b.com.x) + d.z * (a.z - g.b.com.z); } }   /* its longest face goes down */
    R.y = st.R.x * (dot(B.y, st.R.x) < 0 ? -1.0f : 1.0f); vec3 T = cross(R.y, u); R.x = u * d.x + T * d.z; R.z = u * d.z - T * d.x; p = st.p + st.R.x * lx + st.R.y * (SPL_TOP + h);
}
inline void Game::grab(Log* g) { // the right button on a round
    const bool near0 = stationNear(g->b.p); if (!near0) { if (!g->up) standUp(g); return; } const char* s = 0; if (!liftable(*g)) s = st.kind == 2 ? "TOO HEAVY EVEN FOR THE LIFT. SPLIT IT WHERE IT STANDS FIRST." : "TOO HEAVY TO LIFT. SPLIT IT WHERE IT STANDS."; else if (onStation()) s = st.kind == 2 ? "THERE IS ONE ON THE SPLITTER ALREADY." : "THERE IS ONE ON THE BLOCK ALREADY."; if (s) { say(s, 2.6f); if (!g->up) standUp(g); return; }
    for (Log* q : logs) if (q != g && !q->on && !q->car) { vec3 l = tmul(st.R, q->b.p - st.p); if (st.kind == 1 ? hypotf(l.x, l.z) < BLOCK_R && l.y > BLOCK_H * 0.8f : fabsf(l.x) < 1.2f && fabsf(l.z) < SPL_W + 0.05f && l.y > SPL_TOP * 0.8f) { vec3 o = st.kind == 1 ? V(l.x, 0, l.z) : V(0, 0, l.z); o = len(o) > 0.02f ? norm(o) : V(0, 0, -1); q->up = false; q->b.kick(st.R * o * 1.7f + V(0, 0.9f, 0), q->b.p); } } // brush off what is still lying up there
    liftG = g; liftT = 0; liftP = g->b.p; liftR = g->b.R; g->up = false; g->b.rest = true; g->b.v = g->b.w = V(0, 0, 0); if (hlog == g) hlog = 0; wakeNear(g->b.p, 0.6f); snd(S_CHIPFALL, 0.25f, 0, 0.6f); fells[g->wi].touched = true;
}
inline void Game::endLift() { Log* g = liftG; if (!g) return; liftG = 0; st.lx = SPL_PLATE + g->length() * 0.5f + 0.01f; mat3 R; vec3 p; seat(*g, st.kind, st.lx, R, p); g->b.R = R; g->b.p = p; g->on = (u8)st.kind; g->up = true; g->b.rest = true; if (st.kind == 1) sndAt(S_BOOM, clampf(g->b.m * 0.006f, 0.08f, 0.4f), p, 1.9f); sndAt(S_CHIPFALL, 0.35f, p, 0.7f); if (st.kind == 2) sndAt(S_GLANCE, 0.05f, p, 0.6f); dirty = true; }
static inline mat3 turnM(const mat3& a, const mat3& b, float t) { vec3 y = mixv(a.y, b.y, t), x = mixv(a.x, b.x, t); if (len(y) < 0.1f) return t < 0.5f ? a : b; y = norm(y); if (len(x - y * dot(x, y)) < 0.1f) return t < 0.5f ? a : b; mat3 m = { x, y, V(0, 0, 0) }; return orth(m); }

inline void Game::updateStation(float dt) {
    const bool ctl = sc == SC_PLAY && hurtT <= 0, idle = !swing && !sw.stuck && !cut.on; if (ctl && in.hit['F'] && idle && !liftG && !in.key['R']) placeStation();
    if (liftG) { Log* g = liftG; const float T = 0.85f + g->b.m * (st.kind == 2 ? 0.005f : 0.009f); liftT += dt / T; sw.wind = tmax(0.0f, sw.wind - dt / T * (0.03f + tmin(g->b.m, HAND_KG) * 0.0014f)); if (liftT > 0.95f && st.kind == 2 && st.ram > 0.01f) liftT = 0.95f; /* the plate has to be back */
        mat3 R; vec3 p; seat(*g, st.kind, SPL_PLATE + g->length() * 0.5f + 0.01f, R, p); vec3 f = V(sinf(yaw), 0, cosf(yaw)), c = pos + f * (0.70f + sqrtf(g->area(w.trees[g->wi].d) / PI) * 0.7f) + V(0, 1.02f, 0); c = mixv(c, V(p.x, tmax(p.y + 0.12f, c.y), p.z), smooth(0.35f, 0.85f, liftT)); vec3 q = mixv(liftP, c, smooth(0, 0.45f, liftT)); g->b.p = mixv(q, p, smooth(0.72f, 1.0f, liftT)); g->b.R = turnM(liftR, R, smooth(0.15f, 0.8f, liftT)); if (liftT >= 1) endLift(); }
    if (st.kind != 2) { st.run = false; return; }
    Log* g = onStation(); if (ctl && idle && in.lhit && hlog && hMode == LM_RUN && !in.key['R']) { st.run = true; in.lhit = false; } if (!in.ldown || !ctl || hypotf(pos.x - st.p.x, pos.z - st.p.z) > 3.0f) st.run = false; const bool fwd = st.run && g && !st.back; float deep = g ? ramDeep(*g) : 0; const float L = g ? g->length() : 0; st.load = false;
    if (fwd) { const float D = 2 * sqrtf(g->area(w.trees[g->wi].d) / PI); st.load = SPL_PLATE + st.ram + L > SPL_EDGE - 0.002f; st.ram = tmin(0.68f, st.ram + dt * (st.load ? 0.17f / (1 + D) : 0.30f)); st.lx = tmax(st.lx, SPL_PLATE + st.ram + L * 0.5f); vec3 l = tmul(st.R, g->b.p - st.p); l.x = st.lx; g->b.p = st.p + st.R * l; st.warm = 7; fells[g->wi].touched = true;
        float d2 = ramDeep(*g); if (floorf(d2 * 4) > floorf(deep * 4) || (deep == 0 && d2 > 0)) sndAt(rnd() < 0.5f ? S_SNAP2 : S_SNAP, 0.20f + 0.25f * d2, g->b.p, rnd(0.7f, 0.95f)); if (d2 >= 1) { st.back = true; ramSplit(g); } }
    else { st.ram = tmax(0.0f, st.ram - dt * 0.45f); if (st.ram <= 0) st.back = false; }
    if (g && !liftG) st.warm = tmax(st.warm, 2.0f); st.warm = tmax(0.0f, st.warm - dt); if (st.warm > 0 && rnd() < dt * (st.load ? 9 : 3)) puff(st.p + st.R * V(-1.02f, 0.98f, -0.46f), V(rnd(-0.1f, 0.1f), 0.6f, rnd(-0.1f, 0.1f)), 0.05f, 0.30f, st.load ? 0.22f : 0.09f, 1.3f, V(0.32f, 0.31f, 0.30f));
}
// four cutting edges in a cross: one push makes up to four pieces
inline void Game::ramSplit(Log* g) {
    const vec3 c = g->b.p, up = st.R.y, sd = st.R.z; std::vector<Log*> all = { g }; auto by = [&](Log* q, vec3 line) { vec3 l = q->to(c), d = tmul(q->b.R, line); float n = sqrtf(d.x * d.x + d.z * d.z); if (n < 0.1f) return; q->cx = l.x; q->cz = l.z; q->cdx = d.x / n; q->cdz = d.z / n; if (Log* o = halve(q)) all.push_back(o); };
    by(g, up); const size_t n = all.size(); for (size_t i = 0; i < n; i++) if (all[i]->area(w.trees[all[i]->wi].d) > STICK_A) by(all[i], sd);
    for (Log* q : all) { q->on = 0; q->up = q->muddy = false; float s = dot(q->b.p - c, sd) < 0 ? -1.0f : 1.0f, h = dot(q->b.p - c, up) > 0 ? 1.0f : 0.0f; q->b.kick(sd * (s * (1.45f + 0.5f * h + rnd(0, 0.25f))) + up * (0.7f + 0.5f * h) + st.R.x * rnd(0.0f, 0.3f), q->b.p + up * (0.03f * s * 0)); }
    sndAt(S_CRACK, 0.45f, c, rnd(1.2f, 1.5f)); sndAt(S_FREE, 0.12f, c, 1.3f); shake = tmin(1.0f, shake + 0.08f); const int sp = w.trees[g->wi].d.sp; for (int i = 0; i < 6; i++) { Chip k; k.p = c + st.R.x * (g->length() * 0.3f); float z = rnd(0.010f, 0.022f); k.size = V(z * 0.7f, z * 1.8f, z * 0.3f); k.v = V(rnd(-1, 1), rnd(0.8f, 2.0f), rnd(-1, 1)); chipSpawn(k, V(0, 0, 0), sp, rnd(0, 0.6f)); } hitOnce = true; for (Log* q : all) settle(q);
}
inline void Game::stationSound() { if (!a || st.kind != 2 || st.warm <= 0 || sc != SC_PLAY) return; float d = len(st.p - eye), k = 0.55f * tmin(1.0f, st.warm) / (1 + d * 0.22f); if (a->engOn > k) return; a->engOn = k; a->eng = st.load ? 0.16f : st.run ? 0.20f : 0.07f; a->engLoad = st.load ? 0.8f : 0.0f; }

inline void Game::stationSolid(vec3& p) const {
    if (!st.kind) return; if (st.kind == 1) { float dx = p.x - st.p.x, dz = p.z - st.p.z, d = sqrtf(dx * dx + dz * dz), R = BLOCK_R + 0.22f; if (d < R && d > 1e-4f) { p.x = st.p.x + dx / d * R; p.z = st.p.z + dz / d * R; } return; }
    const float c = cosf(st.yaw), s = sinf(st.yaw), dx = p.x - st.p.x, dz = p.z - st.p.z, u = dx * c + dz * s, v = -dx * s + dz * c, m = 0.24f; /* v runs along R.z: cross((c,0,s),up) = (-s,0,c) */ const float z0 = u < -0.62f ? -0.56f : -0.40f, x0 = SPL_X0 - m, x1 = SPL_X1 + m, v0 = z0 - m, v1 = 0.38f + m; if (u < x0 || u > x1 || v < v0 || v > v1) return; float a0 = u - x0, a1 = x1 - u, b0 = v - v0, b1 = v1 - v, k = tmin(tmin(a0, a1), tmin(b0, b1)), du = k == a0 ? -a0 : k == a1 ? a1 : 0, dv = k == a0 || k == a1 ? 0 : k == b0 ? -b0 : b1; p.x += du * c - dv * s; p.z += du * s + dv * c;
}
inline void Game::drawStation(const std::function<bool(vec3, float)>& seen) {
    if (!st.kind) return; float d = len(st.p - eye); if (d > 200) return; int ps = (seen(st.p + V(0, 0.4f, 0), 1.9f) ? 1 : 0) | (d < 22 ? 2 : 0) | (d < 100 ? 4 : 0); if (!ps) return; const float z4[4] = { 0,0,0,0 }, u4[4] = { 1,1,0,0 };
    if (st.kind == 1) { const float D = BLOCK_R * 2, aa[4] = { (float)SP_OAK, 23, 0, 0 }, bb[4] = { D, BLOCK_H, 0, 0 }; one(ps, as.block, 0, mkInst(st.R, V(D, BLOCK_H, D), st.p, aa, bb)); one(ps, as.hoop, 0, mkInst(st.R, V(1, 1, 1), st.p, z4, u4)); static const float C[4][4] = { { 0.02f, 0.05f, 0.30f, 0.4f }, { -0.10f, -0.08f, 0.22f, 2.1f }, { 0.13f, -0.11f, 0.17f, 1.2f }, { -0.13f, 0.14f, 0.14f, 2.8f } }; if (d < 25) for (auto& c : C) one(ps & 1, as.crack, 0, mkInst(yawM(c[3]), V(c[2], 1, 0.009f), st.p + V(c[0], BLOCK_H + 0.0015f, c[1]), z4, u4)); return; } // old hits
    if (Log* g = onStation()) if (float q = g->on == 2 ? ramDeep(*g) : 0) { /* the split runs ahead of the wedge */ std::vector<RimPt> P = g->poly; const TreeDef& d2 = w.trees[g->wi].d; if (P.empty()) rimOf(d2, g->mid(), P); vec3 u = tmul(g->b.R, st.R.y); float lo = 0, hi = 0; chordRim(P, g->b.com.x, g->b.com.z, u.x, u.z, &lo, &hi); const float L = g->length(), cl = L * tmin(0.96f, 0.15f + 0.85f * q); mat3 m = { st.R.x, st.R.y, st.R.z }; one(ps & 1, as.crack, 0, mkInst(m, V(cl, 1, 0.006f + 0.045f * q), g->b.p + st.R.y * (hi + 0.003f) + st.R.x * (L * 0.5f - cl * 0.5f), z4, u4)); }
    const float j = st.warm > 0 ? 0.0012f : 0.0f; vec3 o = st.p + st.R.y * (sinf(time * 190) * j); one(ps, as.splitter, 0, mkInst(st.R, V(1, 1, 1), o, z4, u4)); one(ps, as.ram, 0, mkInst(st.R, V(1, 1, 1), o + st.R.x * (SPL_PLATE + st.ram), z4, u4)); Log* g = onStation(); float h = 0.15f; if (g && g->on == 2) h = clampf(dot(g->b.p - st.p, st.R.y) - SPL_TOP, 0.07f, 0.34f); st.wing += (h - st.wing) * 0.12f; one(ps, as.wing, 0, mkInst(st.R, V(1, 1, 1), o + st.R.y * (SPL_TOP + st.wing), z4, u4));
}
