// haul.h - getting the wood to a yard, where it is paid for: in your arms, in a wheelbarrow, on a tracked carrier. Part of Game (game.h).
//
// The space of whatever carries it: x to the side, y up, z the way it goes. In your arms the wood lies crosswise.
#pragma once

static inline Log* twigLog(const TreeDef& d, int wi, const mat3& R, vec3 mid) { // limbs tied into a bundle a meter long
    Log* g = new Log(); g->wi = wi; g->s0 = d.H * 0.3f; g->s1 = g->s0 + 1; for (int i = 0; i < 8; i++) { float a = i * PI / 4; g->poly.push_back({ cosf(a) * TWIG_R, sinf(a) * TWIG_R, true }); } logBody(*g, d, R, V(0, 0, 0)); g->b.m = twigKg(d); g->b.p = mid; g->kind = LK_TWIGS; g->done = true; g->dirty = false; g->b.rest = true; return g;
}
inline Log* Game::bundleOf(const Brush& q) const {
    const TreeDef& d = w.trees[q.wi].d; float a = hashf(q.wi, q.g, 71) * 6.28f; mat3 R; R.y = V(cosf(a), 0, sinf(a)); R.x = V(0, 1, 0); R.z = cross(R.x, R.y); vec3 p = q.c; p.y = w.ground(p.x, p.z) + TWIG_R - 0.01f; Log* g = twigLog(d, q.wi, R, p); g->val = treePay(d) * PAYK * FIREK * TWIGK / tmax(1, q.G); return g;
}
inline void Game::tieBrush(size_t i) { logs.push_back(bundleOf(brush[i])); dropBrush(i); }

inline float Game::haulCap() const { return car.kind == 2 ? DUMP_KG : car.kind == 1 ? (own[I_BOOTS] ? BARROW_KG : 110.0f) : own[I_BOOTS] ? 55.0f : 35.0f; }
inline float Game::haulPace() const { // how much of your speed is left
    if (!car.on) return 1; const float k = clampf(car.kg / haulCap(), 0, 1); const bool b = own[I_BOOTS]; return car.kind == 2 ? 0.95f - 0.10f * k : car.kind == 1 ? 0.92f - (b ? 0.12f : 0.38f) * k : 1 - (b ? 0.18f : 0.50f) * k; }
inline float Game::waiting() const { float v = 0; for (const Log* g : logs) if (g->done) v += g->val; for (const Brush& q : brush) v += treePay(w.trees[q.wi].d) * PAYK * FIREK * TWIGK / tmax(1, q.G); return v; }
inline int Game::nearYard(vec3 p, float* dist) const { int k = 0; float b = 1e9f; for (int i = 0; i < NYARD; i++) { float d = hypotf(yards[i].p.x - p.x, yards[i].p.z - p.z); if (d < b) { b = d; k = i; } } if (dist) *dist = b; return k; }

// every other yard stands beside the trail, the rest out in the woods to its left and right, each wherever there is a gap between the trees
inline void Game::findYards() {
    for (int i = 0; i < NYARD; i++) { const float z0 = -3 + i * 37.5f, x0 = i & 1 ? (i & 2 ? -56.0f : 56.0f) : 0; float best = -1e9f; for (int k = -14; k <= 14; k++) for (int s = -1; s <= 1; s += 2) for (int c = x0 != 0 ? -8 : 0; c <= (x0 != 0 ? 8 : 0); c++) { float z = z0 + k; if (z < World::FZ0 + 4 || z > World::FZ1 - 4) continue; vec3 t = norm(V(World::trailX(z + 1) - World::trailX(z - 1), 0, 2)), p = V(World::trailX(z) + x0 + c * 1.5f, 0, z) + cross(V(0, 1, 0), t) * (s * 3.0f); float room = 3;
            for (int e = -1; e <= 1; e++) { vec3 c = p + t * (e * 1.3f); for (const WTree& T : w.trees) room = tmin(room, hypotf(T.p.x - c.x, T.p.z - c.z) - T.d.D * 0.62f - 0.65f); for (const Prop& r : w.rocks) room = tmin(room, hypotf(r.p.x - c.x, r.p.z - c.z) - r.s - 0.6f); for (const Prop& r : w.logs) room = tmin(room, hypotf(r.p.x - c.x, r.p.z - c.z) - 1.5f); }
            float v = tmin(room, 1.2f) - abs(k) * 0.02f; if (v > best) { best = v; Yard& y = yards[i]; y = Yard(); y.p = p; y.p.y = w.ground(p.x, p.z); y.yaw = atan2f(t.z, t.x); y.room = room; y.front = cross(V(0, 1, 0), t) * (float)-s; } } }
    for (Prop& p : w.plants) for (const Yard& y : yards) if (hypotf(p.p.x - y.p.x, p.p.z - y.p.z) < 2.3f) p.s = 0;
}

// ---- where every piece lies in the load: side by side, then the next layer
inline void Game::stowNext(Log* g) {
    const bool tw = g->kind == LK_TWIGS; const float r = sqrtf(g->area(w.trees[g->wi].d) / PI);
    if (car.kind == 2) { // on the bed: long ones first, then short ones in two halves
        const float wd = 1.10f, D = tmin(2 * r * 0.96f, wd); auto close = [&]() { const float th = car.thick[0] * 0.96f; if (wd - car.x[0] > 0.10f) car.holes.push_back({ car.x[0], car.top[0], th, {}, {}, {} }); car.top[0] = car.top[1] = car.top[0] + th; car.x[0] = car.x[1] = car.thick[0] = car.thick[1] = 0; };
        if (g->length() >= 1.05f && !tw) { if (car.x[0] > 0 && car.x[0] + D > wd + 0.01f) close(); car.longs = true; g->slot = V(car.x[0] + D * 0.5f - wd * 0.5f, car.top[0] + r, tmax(0.0f, g->length() * 0.5f - 0.98f)); /* they stick out in front, not into your belly */ car.x[0] += D; car.thick[0] = tmax(car.thick[0], D); return; }
        if (car.longs) { close(); car.longs = false; } auto z = [&](int c) { return (c ? 0.52f : -0.48f) + (tw ? 0.06f : 0.0f); };
        for (Hole& h : car.holes) for (int k = 0; k < 2; k++) { const int c = h.y[1] + h.th[1] < h.y[0] + h.th[0] - 0.02f ? 1 - k : k; const float room = wd - h.x0; if (D > room + 0.01f) continue; float x = h.x[c], y = h.y[c], th = h.th[c]; if (x > 0 && x + D > room + 0.01f) { y += th * 0.92f; x = th = 0; } if (y + 2 * r > h.lim + 0.05f) continue; g->slot = V(h.x0 + x + D * 0.5f - wd * 0.5f, h.y0 + y + r, z(c)); h.x[c] = x + D; h.y[c] = y; h.th[c] = tmax(th, D); return; }
        const int c = car.top[1] + car.thick[1] < car.top[0] + car.thick[0] - 0.02f ? 1 : 0; if (car.x[c] > 0 && car.x[c] + D > wd + 0.01f) { car.top[c] += car.thick[c] * 0.92f; car.x[c] = car.thick[c] = 0; } g->slot = V(car.x[c] + D * 0.5f - wd * 0.5f, car.top[c] + r, z(c)); car.x[c] += D; car.thick[c] = tmax(car.thick[c], D); return; }
    auto wide = [&]() { return car.kind == 0 ? 0.46f : car.top[0] < 0.12f ? 0.50f : car.top[0] < 0.24f ? 0.60f : 0.68f; }; auto layer = [&]() { car.top[0] += car.thick[0] * 0.92f; car.x[0] = car.thick[0] = 0; };
    if (tw && car.kind == 1 && !car.longs) { layer(); car.top[0] = tmax(car.top[0], 0.27f); car.longs = true; }   // bundles are longer than the tub and lie across its rims
    if (car.x[0] > 0 && car.x[0] + tmin(2 * r * 0.96f, wide()) > wide() + 0.01f) layer(); const float wd = wide(), D = tmin(2 * r * 0.96f, wd); g->slot = V(car.x[0] + D * 0.5f - wd * 0.5f, car.top[0] + r, 0); car.x[0] += D; car.thick[0] = tmax(car.thick[0], D);
}
inline void Game::restow() { // the long ones at the bottom, twigs on top
    auto rank = [](const Log* g) { return g->kind == LK_SAWLOG ? 0 : g->kind == LK_TWIGS ? 3 : g->length() >= 1.05f ? 1 : 2; }; std::stable_sort(car.load.begin(), car.load.end(), [&](const Log* a, const Log* b) { return rank(a) < rank(b); }); for (int c = 0; c < 2; c++) car.x[c] = car.top[c] = car.thick[c] = 0; car.kg = car.val = 0; car.holes.clear(); car.longs = false; size_t from = 0;
    auto center = [&](size_t to) { if (car.kind == 2 || to <= from) return; float lo = 1e9f, hi = -1e9f; for (size_t i = from; i < to; i++) { const Log* g = car.load[i]; const float r = g->slot.z; lo = tmin(lo, g->slot.x - r); hi = tmax(hi, g->slot.x + r); } for (size_t i = from; i < to; i++) { car.load[i]->slot.x -= (lo + hi) * 0.5f; car.load[i]->slot.z = 0; } from = to; };   /* each row sits in the middle */
    for (size_t i = 0; i < car.load.size(); i++) { Log* g = car.load[i]; const float t = car.top[0]; stowNext(g); if (car.top[0] != t) center(i); if (car.kind != 2) g->slot.z = sqrtf(g->area(w.trees[g->wi].d) / PI); car.kg += g->b.m; car.val += g->val; } center(car.load.size());
}
inline void Game::poseHaul() {
    if (car.kind != haulOwned() && car.load.empty() && !car.on) { car = Cart(); return; }
    { if (car.on) car.yaw = yaw; const vec3 f = V(sinf(car.yaw), 0, cosf(car.yaw)); if (car.kind) { if (car.on) car.p = pos + f * (car.kind == 2 ? 2.05f : 1.30f); const float L = car.kind == 2 ? 0.8f : 0.5f; vec3 a = car.p + f * L, b = car.p - f * L; a.y = w.ground(a.x, a.z); b.y = w.ground(b.x, b.z); car.p.y = (a.y + b.y) * 0.5f; vec3 z = norm(a - b + V(0, car.kind == 1 && car.on ? -0.07f : 0.0f, 0)); car.R.z = z; car.R.x = norm(cross(V(0, 1, 0), z)); car.R.y = cross(z, car.R.x); } else { car.R.z = f; car.R.y = V(0, 1, 0); car.R.x = cross(car.R.y, f); car.p = V(eye.x, 0, eye.z) + f * 0.54f; car.p.y = eye.y - 0.76f; } }
    const float fl = car.kind == 2 ? 0.62f : car.kind == 1 ? 0.44f : 0.0f; for (Log* g : car.load) { mat3 R; vec3 s = g->slot; if (car.kind) { R.y = car.R.z; R.x = car.R.y; g->b.p = car.p + car.R * V(s.x, fl + s.y, s.z + (car.kind == 1 ? 0.06f : 0)); } else { R.y = car.R.x; R.x = car.R.y; g->b.p = car.p + car.R * V(0, s.y, s.x); } R.z = cross(R.x, R.y); float a = hashf((int)(g->s0 * 500), g->wi, 5) * 6.28f; if (g->kind != LK_SAWLOG) { vec3 x = R.x * cosf(a) + R.z * sinf(a); R.z = cross(x, R.y); R.x = x; } g->b.R = R; g->b.rest = true; g->b.v = g->b.w = V(0, 0, 0); g->up = false; }
}
inline void Game::takeUp(Log* g) { g->car = true; g->b.rest = true; if (g->kind != LK_TWIGS && g->on) g->on = 0; car.load.push_back(g); restow(); wakeNear(g->b.p, 0.4f); sndAt(g->b.m > 60 ? S_BOOM : S_CHIPFALL, g->b.m > 60 ? 0.25f : 0.30f, g->b.p, rnd(0.6f, 0.85f)); }
inline void Game::letGo() { // arms: it all falls down. The others just stand there
    if (!car.on) return; car.on = false; if (car.kind) { sndAt(S_BOOM, 0.12f, car.p, 1.7f); dirty = true; return; } spill();
}
inline void Game::spill() { std::vector<Log*> l; l.swap(car.load); dirty = true; for (Log* g : l) { g->car = false; g->b.rest = false; g->b.still = g->b.age = 0; } restow(); }

inline void Game::updateHaul(float dt) {
    car.cd = tmax(0.0f, car.cd - dt); const bool ctl = sc == SC_PLAY && hurtT <= 0, idle = !swing && !sw.stuck && !cut.on && !liftG && !st.run; if (car.on && (hurtT > 0 || (ctl && in.lhit))) { letGo(); in.lhit = in.ldown = false; return; }
    const char* nm = car.kind == 2 ? "CARRIER" : "WHEELBARROW"; char b[120]; if (ctl && idle && in.hit['E'] && !car.on && !car.load.empty()) { float d = hypotf(car.p.x - pos.x, car.p.z - pos.z); if (d < 3.2f) { car.on = true; car.cd = 0.35f; yaw = d > 0.3f ? atan2f(car.p.x - pos.x, car.p.z - pos.z) : yaw; snd(S_CHIPFALL, 0.2f, 0, 0.6f); } else { snprintf(b, sizeof b, "YOUR %s STILL HAS A LOAD ON IT, %.0f METERS AWAY.", nm, d); say(b, 3); snd(S_STUCK, 0.2f); } return; }
    if (ctl && idle && in.key['E'] && car.cd <= 0 && (car.on || car.load.empty())) { // the nearest finished piece that still fits
        const int k = car.on ? car.kind : haulOwned(); const float reach = k == 2 ? 4.6f : k == 1 ? 3.4f : 2.7f; Log* best = 0; float bd = reach; int bi = -1; bool some = false, heavy = false; Cart was = car; if (!car.on) car.kind = k; const float cap = haulCap(), kg = car.on ? car.kg : 0; car = was;
        auto fits = [&](float m) { return kg + m <= cap; }; for (Log* g : logs) { if (!g->done || g->car || g->val <= 0 || !g->b.rest) continue; vec3 a = g->at(V(g->b.com.x, g->s0, g->b.com.z)) - pos, v = g->b.R.y; a.y = 0; v.y = 0; const float L = g->length(), t = clampf(-dot(a, v) / tmax(0.01f, dot(v, v)), 0, L), d = len(a + v * t); if (d > reach) continue; some = true; if (!fits(g->b.m)) { heavy |= g->b.m > cap; continue; } if (d < bd) { bd = d; best = g; } }
        for (size_t i = 0; i < brush.size(); i++) { const Brush& q = brush[i]; if (q.t < 1.2f) continue; float d = tmax(0.0f, hypotf(q.c.x - pos.x, q.c.z - pos.z) - q.R * 0.5f); if (d > reach) continue; some = true; if (!fits(twigKg(w.trees[q.wi].d)) || d >= bd) continue; bd = d; bi = (int)i; }
        if (bi >= 0 || best) { if (!car.on) { spill(); car = Cart(); car.kind = k; car.on = true; poseHaul(); if (k) snd(S_GLANCE, 0.06f, 0, 0.5f); } if (bi >= 0) { sndAt(S_BRUSH, 0.12f, brush[bi].c, 1.5f); tieBrush(bi); best = logs.back(); } takeUp(best); car.cd = (k == 2 ? 0.06f : 0.13f) + tmin(best->b.m, 200.0f) * (k == 2 ? 0.0012f : 0.004f); if (hlog == best) hlog = 0; }
        else if (in.hit['E'] || (some && car.on && noteT <= 0)) { car.cd = 0.3f; if (!some) say(car.on ? "NO MORE FINISHED WOOD IN REACH." : "NO FINISHED WOOD IN REACH.", 1.8f); else if (heavy && !car.on) say(k == 2 ? "TOO HEAVY." : k ? "TOO HEAVY FOR THE WHEELBARROW. A TRACKED CARRIER TAKES IT." : "TOO HEAVY TO CARRY. THE CATALOG HAS THINGS WITH WHEELS.", 3); else say(car.kind ? "FULL. TAKE IT TO A YARD." : "YOUR ARMS ARE FULL. TAKE IT TO A YARD.", 2); }
    }
    // at a yard it comes off by itself, piece by piece
    float d = 0; const int y = nearYard(car.on && car.kind ? (car.p + pos) * 0.5f : pos, &d); if (car.on && !car.load.empty() && d < 3.7f && ctl) { car.off += dt * tmax(9.0f, car.load.size() * 0.8f); while (car.off >= 1 && !car.load.empty()) { car.off -= 1; Log* g = car.load.back(); Yard& q = yards[y]; q.kg += g->b.m; q.sp = w.trees[g->wi].d.sp; const int kind = g->kind == LK_TWIGS ? 3 : g->kind == LK_SAWLOG ? 1 : 0; earn(g->wi, g->val, kind, rgba(0.96f, 0.91f, 0.80f)); sndAt(S_CHIPFALL, 0.35f, q.p, rnd(0.6f, 0.9f)); for (size_t i = 0; i < logs.size(); i++) if (logs[i] == g) { dropLog(i); break; } if (car.load.empty()) { snd(S_CASH, 0.42f); if (!car.kind || car.kind != haulOwned()) car.on = false; } } } else car.off = 0;
    for (Yard& q : yards) if (q.kg > 0 && hypotf(q.p.x - pos.x, q.p.z - pos.z) > 60 && !inView(q.p, 3)) q.kg = 0;   // the mill's truck has been
    if (car.on) { in.lhit = in.rhit = in.rdown = in.ldown = false; in.hit['F'] = false; in.key['R'] = false; }
}
inline void Game::haulSolid(vec3& p) const { // the barrow doesn't go through trees either
    auto off = [&](vec3 c, float R) { for (int i : nearT) { const WTree& t = w.trees[i]; if (t.st == 3 && t.stump < 0.3f) continue; float dx = c.x - t.p.x, dz = c.z - t.p.z, d = sqrtf(dx * dx + dz * dz), r = t.d.D * 0.55f + R; if (d < r && d > 1e-4f) { p.x += dx / d * (r - d); p.z += dz / d * (r - d); } } };
    for (const Yard& y : yards) for (int e = -1; e <= 1; e++) { float cx = y.p.x + cosf(y.yaw) * e, cz = y.p.z + sinf(y.yaw) * e, dx = p.x - cx, dz = p.z - cz, d = sqrtf(dx * dx + dz * dz); if (d < 0.95f && d > 1e-4f) { p.x = cx + dx / d * 0.95f; p.z = cz + dz / d * 0.95f; } }
    if (!car.on || !car.kind) return; const vec3 f = V(sinf(yaw), 0, cosf(yaw)); if (car.kind == 1) off(p + f * 1.5f, 0.26f); else { off(p + f * 1.5f, 0.52f); off(p + f * 2.6f, 0.52f); }
}
inline void Game::haulSound() { if (!a || car.kind != 2 || !car.on || sc != SC_PLAY) return; const float v = tmin(1.0f, hypotf(vel.x, vel.z) / 3); a->engOn = tmax((float)a->engOn, 0.35f); a->eng = 0.10f + 0.12f * v; a->engLoad = 0.3f * v; }

inline void Game::drawHaul(const std::function<bool(vec3, float)>& seen) {
    const float z4[4] = { 0,0,0,0 }, u4[4] = { 1,1,0,0 }; if (car.kind) { const float d = len(car.p - eye); const int ps = (seen(car.p + V(0, 0.5f, 0), 2.0f) ? 1 : 0) | (d < 22 ? 2 : 0) | (d < 90 ? 4 : 0); if (ps && d < 200) one(ps, car.kind == 2 ? as.dumper : as.barrow, 0, mkInst(car.R, V(1, 1, 1), car.p, z4, u4)); }
    for (const Yard& y : yards) { const float d = len(y.p - eye); if (d > 220) continue; const int ps = (seen(y.p + V(0, 0.8f, 0), 2.6f) ? 1 : 0) | (d < 20 ? 2 : 0) | (d < 95 ? 4 : 0); if (!ps) continue; mat3 R; R.x = V(cosf(y.yaw), 0, sinf(y.yaw)); R.y = V(0, 1, 0); R.z = cross(R.x, R.y); one(ps, as.yard, 0, mkInst(R, V(1, 1, 1), y.p, z4, u4));
        const int n = tmin(76, (int)ceilf(y.kg / 10)); mat3 q; q.y = R.z; q.x = R.x; q.z = cross(q.x, q.y); for (int i = 0; i < n; i++) { const int row = i / 19; const float D = 0.125f + 0.03f * hashf(i, 3), x = (i % 19 - 9 + (row & 1 ? 0.25f : -0.25f)) * 0.152f, L = 1.0f + 0.12f * hashf(i, 8); float aa[4] = { (float)y.sp, (float)(i * 7 % 97), 0, 0 }, bb[4] = { D, L, 0, 0 }; const int p2 = d < 60 ? ps : ps & 1; if (p2) one(p2, as.stump[y.sp], 0, mkInst(q, V(D, L, D), y.p + R * V(x, 0.20f + row * 0.132f, -L * 0.5f), aa, bb)); } }
}
