// yard.h - the yard behind the hall: five containers of big things, each with its own excavator. Measures here are units of 16 mm
// from the middle of the site (see kinds.h); the excavator stands there and looks toward -z. Angles and the arm are in meters.
#pragma once
struct Grip { int i; vec3 l; quat q; };   // a piece in the grab: where it sits between the jaws
struct Site {
    World w; int id = 0, rem[4] = {}, total = 0, good[4] = {}, bad[4] = {}, bankG[4] = {}, bankB[4] = {}, bankK[4] = {}, out = 0, took = -1; float level = 1; bool done = false, stale = true; std::vector<Bat> bats;
    float yaw = 0, yawT = 0, yawV = 0, r = 5.2f, rT = 5.2f, h = 2.9f, hT = 2.9f, rot = 0, rotV = 0, jaw = 1, effort = 0, heldH = 0; bool shut = false; vec3 G = { 0,0,0 }, Gv = { 0,0,0 }; std::vector<Grip> held; int heldKind = -1;
    const Drum& D() const { return DRUM[DRUMS + id]; }
    int left() const { return rem[0] + rem[1] + rem[2] + rem[3]; } int inBays() const { int n = 0; for (int k = 0; k < 4; k++) n += good[k] + bad[k]; return n; } int wrong() const { return bad[0] + bad[1] + bad[2] + bad[3]; } float purity() const { int n = inBays(); return n ? 100.f * (n - wrong()) / n : 100; }
    float fillY() const { return (CBF + .15f + level * (CBT - .25f - CBF)) * YS; }
    static bool overBox(vec3 p, float m = 0) { return fabsf(p.x * YU - CBX) < CBHX + m && fabsf(p.z * YU) < CBHZ + m; }
    static int bayOf(vec3 p) { const float x = p.x * YU, z = p.z * YU; if (x < BYX0 - .1f || x > BYX1 + .3f || fabsf(z) >= 2 * BYW) return -1; return tmax(0, tmin(3, (int)((z + 2 * BYW) / BYW))); }
    static vec3 bayAt(int q) { return V((BYX0 + BYX1) * .5f, 0, (q - 1.5f) * BYW); }   /* meters */
    static vec3 ext(const Shape& s) { vec3 e = V(0, 0, 0); if (s.t == SH_BOX) e = V(s.a, s.b, s.c); if (s.t == SH_DISC) e = V(s.a, s.b, s.a); if (s.t == SH_SEG) e = V(s.a, 0, 0); for (int i = 0; i < s.nh; i++) e = V(tmax(e.x, fabsf(s.h[i].x)), tmax(e.y, fabsf(s.h[i].y)), tmax(e.z, fabsf(s.h[i].z))); return e + V(s.r, s.r, s.r); }
    void setFill() { level = left() / (float)tmax(1, total); const float y = fillY(); w.env[0].c = V(CBX * YS, y * .5f, 0); w.env[0].h = V(CBHX * YS, y * .5f, CBHZ * YS); stale = true; }
    void reset(int j, Crew* c) {
        id = j; const Drum& d = D(); total = d.portion * YGRAB[j]; for (int k = 0; k < 4; k++) { rem[k] = total / 4 + (k < total % 4); good[k] = bad[k] = bankG[k] = bankB[k] = bankK[k] = 0; } out = 0; took = -1; done = false; held.clear(); heldKind = -1; heldH = 0; shut = false; jaw = 1; w = World(); w.st = STUFF.data(); w.crew = c; w.floorY = 0;
        auto box = [&](float x, float y, float z, float a, float b, float e) { Box q = { V(x, y, z) * YS, V(a, b, e) * YS }; w.env.push_back(q); }; box(CBX, .1f, 0, CBHX, .1f, CBHZ); setFill();
        for (int s = -1; s <= 1; s += 2) { box(CBX + s * (CBHX + .1f), CBT / 2, 0, .1f, CBT / 2, CBHZ + .2f); box(CBX, CBT / 2, s * (CBHZ + .1f), CBHX + .2f, CBT / 2, .1f); box(0, .5f, s * (PEN + .3f), PEN + .6f, .5f, .3f); box(s * (PEN + .3f), .5f, 0, .3f, .5f, PEN + .6f); }
        for (int b = 0; b <= 4; b++) box(BYX0 + 1.4f, .75f, (b - 2) * BYW, 1.4f, .75f, .143f); box(BYX1 + .145f, .75f, 0, .143f, .75f, 4.9f); box(0, .55f, 0, 1.45f, .55f, 1.95f);
        yaw = yawT = yawV = 0; r = rT = 5.2f; h = hT = 2.9f; rot = rotV = 0; pose(1); Gv = V(0, 0, 0);
    }
    // ---- the arm. S: foot of the boom, E: elbow, W: the pin the grab hangs from, G: the middle of the grab
    struct Arm { vec3 S, E, W, G; float t1, t2; };
    vec3 house(float x, float f, float y) const { const float c = cosf(yaw), s = sinf(yaw); return V(x * c + f * s, y, x * s - f * c); }   /* x to the right, f forward, y up */
    Arm arm() const {
        float ws = r - XSZ, wy = h + HANG - XSY, d = sqrtf(ws * ws + wy * wy), k = clampf(d, 2.65f, 7.75f) / tmax(d, .01f); ws *= k; wy *= k; d *= k; const float a = atan2f(wy, ws), b = acosf(clampf((XL1 * XL1 + d * d - XL2 * XL2) / (2 * XL1 * d), -1, 1)); Arm o; o.t1 = a + b; const float es = XL1 * cosf(o.t1), ey = XL1 * sinf(o.t1); o.t2 = atan2f(wy - ey, ws - es);
        o.S = house(XB, XSZ, XSY); o.E = house(XB, XSZ + es, XSY + ey); o.W = house(XB, XSZ + ws, XSY + wy); o.G = o.W - V(0, HANG, 0); return o;
    }
    void pose(float hs) { const vec3 g = arm().G * YS; Gv = (g - G) * (1 / (hs * .25f)); G = g; }
    quat headQ() const { return qaxis(V(0, 1, 0), -(yaw + rot)); }
    float topAt(float x, float z, float rad) const { float t = 0; for (const Body& b : w.b) if (b.st < 2) { const float R = STUFF[b.kind].sh.R, dx = b.x.x - x, dz = b.x.z - z, q = rad + R * .5f; if (dx * dx + dz * dz < q * q) t = tmax(t, b.x.y + R * .6f); } return t; }
    // how high whatever is under the grab reaches: the pile, a wall, things lying about
    float surf(vec3 p) const { const float x = p.x * YU, z = p.z * YU; const float t = topAt(p.x, p.z, 26); if (overBox(p, -.35f)) return tmax(t, fillY()); if (overBox(p, .55f)) return tmax(t, CBT * YS + 3); if (x > BYX0 - .05f && x < BYX1 + .6f && fabsf(z) < 2 * BYW + .45f) { const float k = z / BYW; if (fabsf(k - roundf(k)) * BYW < .5f || x > BYX1 - .35f) return tmax(t, 1.5f * YS + 3); } return t; }
    // one 120th of a second of the machine
    void drive(float hs) {
        yawV = approach(yawV, clampf((yawT - yaw) * 5, -.95f, .95f), 2.8f * hs); yaw += yawV * hs; const float r0 = r, h0 = h; r += clampf((rT - r) * 6, -1.9f, 1.9f) * hs; rot += rotV * hs;
        const float lo = tmin(4.6f, (surf(G) + tmax(30.f, heldH * .5f + 12)) * YU); hT = tmax(hT, lo); h += clampf((hT - h) * 6, -1.8f, 1.8f) * hs; if (h < lo) h = tmin(lo, h + 4 * hs);
        jaw = approach(jaw, shut ? (held.empty() ? 0.f : .25f) : 1.f, hs * 2.6f); effort = clampf(fabsf(yawV) / .95f + fabsf(r - r0) / (1.9f * hs) * .6f + fabsf(h - h0) / (1.8f * hs) * .8f, 0, 1); pose(hs);
    }
    void carry() {
        const quat Q = headQ(); for (Grip& g : held) { Body& b = w.b[g.i]; b.x = G + qrot(Q, g.l); b.q = Q * g.q; b.v = b.w = V(0, 0, 0); b.st = 2; }
        Kin& k = w.kin[1]; const bool on = shut && held.empty() && jaw < .35f; if (on && !k.on) { k.box.clear(); Box b = { V(0, -4, 0), V(30, 24, 24) }; k.box.push_back(b); k.reach = 48; k.mu = .5f; k.open = 0; k.x = G; k.q = Q; } k.on = on; k.xn = G; k.qn = Q; k.v = Gv; k.w = V(0, -(yawV + rotV) * 4, 0);   /* shut and empty, the grab is a fist that pushes things */
    }
    // every piece turns its thinnest side toward the jaws and its longest along them; they stand in rows like books on a shelf
    void pack(Rng& rn) {
        float x = 0, y = 0, rowH = 0; size_t row0 = 0; const float WMAX = 58; auto endRow = [&](size_t to) { for (size_t i = row0; i < to; i++) held[i].l.x -= x * .5f; row0 = to; };
        for (size_t i = 0; i < held.size(); i++) {
            Grip& g = held[i]; const vec3 e = ext(STUFF[w.b[g.i].kind].sh); const float v[3] = { e.x, e.y, e.z }; int t = 0, l = 0; for (int a = 1; a < 3; a++) { if (v[a] < v[t]) t = a; if (v[a] > v[l]) l = a; } if (t == l) l = (t + 2) % 3; const int m = 3 - t - l;
            const quat q = t == 0 ? (l == 2 ? qI() : qaxis(V(1, 0, 0), PI / 2)) : t == 1 ? (l == 2 ? qaxis(V(0, 0, 1), -PI / 2) : qaxis(V(1, 1, 1), -2 * PI / 3)) : (l == 1 ? qaxis(V(1, 1, 1), 2 * PI / 3) : qaxis(V(0, 1, 0), PI / 2));
            if (x > 0 && x + 2 * v[t] > WMAX) { endRow(i); y -= rowH + .8f; x = 0; rowH = 0; } g.l = V(x + v[t], y - v[m], rn.f(-.5f, .5f)); x += 2 * v[t] + .7f; rowH = tmax(rowH, 2 * v[m]); g.q = qaxis(V(0, 0, 1), rn.f(-.06f, .06f)) * qaxis(V(0, 1, 0), rn.f(-.07f, .07f)) * q;
        }
        endRow(held.size()); heldH = rowH - y; for (Grip& g : held) g.l.y += heldH * .5f - 6;
    }
    // closing over the container takes a mixed bite out of it; anywhere else it takes what lies under it, one kind only
    void grab(Rng& rn) {
        shut = true; if (!held.empty()) return; const Drum& d = D();
        if (overBox(G)) { const int n = tmin(d.portion, left()); for (int i = 0; i < n; i++) { int t = rn.i(left()), k = 0; for (; k < 3; k++) { t -= rem[k]; if (t < 0) break; } rem[k]--; Grip g; g.i = w.add(d.k0 + k, G, qI()); w.b[g.i].seed = (u8)rn.i(256); w.b[g.i].st = 2; held.push_back(g); } heldKind = -1; setFill(); done = false; }
        else {
            auto close = [&](const Body& b, float rad) { if (b.st > 1 || b.x.y > G.y + 12 || b.x.y < G.y - 80) return -1.f; const float R = STUFF[b.kind].sh.R, dx = b.x.x - G.x, dz = b.x.z - G.z, q = dx * dx + dz * dz; return q > World::sq(rad + R * .5f) ? -1.f : q; };
            int best = -1; float bd = 1e9f; for (int i = 0; i < (int)w.b.size(); i++) { float q = close(w.b[i], 34); if (q < 0) continue; q += World::sq(w.b[i].x.y - (G.y - 30)) * .5f; if (q < bd) { bd = q; best = i; } } if (best < 0) return;
            const int kind = w.b[best].kind, cap = tmax(1, tmin(24, (int)(70000 / STUFF[kind].sh.vol))); struct N { float d; int i; }; std::vector<N> v; for (int i = 0; i < (int)w.b.size(); i++) if (w.b[i].kind == kind) { const float q = close(w.b[i], 70); if (q >= 0) { N e = { i == best ? -1 : q, i }; v.push_back(e); } } std::sort(v.begin(), v.end(), [](const N& a, const N& b) { return a.d < b.d; });
            for (int i = 0; i < tmin(cap, (int)v.size()); i++) { Grip g; g.i = v[i].i; w.b[g.i].st = 2; held.push_back(g); } heldKind = kind; w.rouse(G, 120);
        }
        pack(rn); stale = true;
    }
    // opening over the container puts everything back into it
    void letGo(Rng& rn) {
        shut = false; if (held.empty()) return;
        if (overBox(G)) { std::vector<int> ix; for (Grip& g : held) { rem[w.b[g.i].kind - D().k0]++; ix.push_back(g.i); } drop(ix); setFill(); done = false; }
        else for (Grip& g : held) { Body& b = w.b[g.i]; b.st = 0; b.still = 0; b.v = Gv * .6f + V(rn.f(-20, 20), -40, rn.f(-20, 20)); b.w = V(rn.f(-1, 1), rn.f(-1, 1), rn.f(-1, 1)); }
        held.clear(); heldKind = -1; heldH = 0; stale = true;
    }
    void drop(std::vector<int> ix) { std::sort(ix.begin(), ix.end()); for (size_t k = ix.size(); k--;) { w.b[ix[k]] = w.b.back(); w.b.pop_back(); } w.old.clear(); }
    // what lies where. With nothing in the grab: what came to rest in the container belongs to it again, and a bay that is full is emptied by a truck
    void count(bool settle = true) {
        memcpy(good, bankG, sizeof good); memcpy(bad, bankB, sizeof bad); out = 0; const int k0 = D().k0; float vol[4] = {}; int n[4] = {}, awake[4] = {}; std::vector<int> back;
        for (int i = 0; i < (int)w.b.size(); i++) { const Body& b = w.b[i]; const int q = b.st == 2 ? -1 : bayOf(b.x); if (q < 0) { out++; if (b.st == 1 && overBox(b.x)) back.push_back(i); continue; } (b.kind - k0 == q ? good : bad)[q]++; if (b.st == 1) { vol[q] += STUFF[b.kind].sh.vol; n[q]++; } else awake[q]++; }
        if (!settle || !held.empty()) return; bool any = false;
        // what came to rest where the arm cannot get at it (too far out, under the machine, behind a wall) is put back in front of it
        for (int i = 0; i < (int)w.b.size(); i++) { Body& b = w.b[i]; if (b.st != 1 || bayOf(b.x) >= 0 || overBox(b.x)) continue; const float x = b.x.x * YU, z = b.x.z * YU, d = sqrtf(x * x + z * z); if (d > 3.0f && d < 7.6f && !overBox(b.x, .75f) && !(x > BYX0 - .05f && fabsf(z) < 2 * BYW + .45f)) continue; vec3 to = V(0, 0, -5.2f * YS); float room = -1; for (int a = 0; a < 7; a++) { const float an = (a - 3) * .15f; const vec3 c = V(sinf(an) * 5.2f * YS, 0, -cosf(an) * 5.2f * YS); float m = 1e9f; for (int j = 0; j < (int)w.b.size(); j++) if (j != i && w.b[j].st != 2) { const float ex = w.b[j].x.x - c.x, ez = w.b[j].x.z - c.z; m = tmin(m, sqrtf(ex * ex + ez * ez) - STUFF[w.b[j].kind].sh.R); } if (m > room) { room = m; to = c; } }   /* the emptiest spot of the arc in front */ b.x = V(to.x, STUFF[b.kind].sh.R + 6, to.z); b.st = 0; b.still = 0; b.v = b.w = V(0, 0, 0); }
        if (!back.empty()) { for (int i : back) rem[w.b[i].kind - k0]++; drop(back); setFill(); done = false; any = true; }
        else for (int q = 0; q < 4 && !any; q++) if (!awake[q] && (vol[q] > 400000 || n[q] >= 140)) { std::vector<int> ix; for (int i = 0; i < (int)w.b.size(); i++) { const Body& b = w.b[i]; if (b.st == 1 && bayOf(b.x) == q) { (b.kind - k0 == q ? bankG : bankB)[q]++; bankK[b.kind - k0]++; ix.push_back(i); } } drop(ix); took = q; any = true; }
        if (any) { stale = true; count(false); }
    }
    void rescue(Rng& rn) { const float m = (PEN + .2f) * YS; for (Body& b : w.b) if (b.st == 0 && (!std::isfinite(b.x.x + b.x.y + b.x.z) || b.x.y < -30 || fabsf(b.x.x) > m || fabsf(b.x.z) > m)) { b.x = V(rn.f(-60, 60), 60 + rn.f(0, 40), -5.5f * YS + rn.f(-60, 60)); b.v = b.w = V(0, 0, 0); b.q = qI(); } }
};
