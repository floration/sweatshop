// selftest.h - a bot that plays the game from bed to every ending with the real physics, doors and puzzle logic.
// It walks with the same keys a player has. If it can't finish, build.bat refuses to ship the exe.
#pragma once
#include "game.h"
#include <stdexcept>

struct Bot {
    Game& g; FILE* out; int steps = 0; float gaze = -0.15f; int startTaken = 0;
    Bot(Game& a, FILE* f) : g(a), out(f) {}
    void note(const char* fmt, ...) { char b[512]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); fprintf(out, "%s\n", b); fflush(out); }
    [[noreturn]] void die(const char* fmt, ...) { char b[512], c[800]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); vec3 p = g.pos - g.w.at(g.room, 0, 0, 0); snprintf(c, sizeof c, "STUCK in %s at %.2f %.2f %.2f, lantern %d: %s", g.w.rooms[g.room].name, p.x, p.y, p.z, (int)g.lantern, b); throw std::runtime_error(c); }
    void step() { g.update(1 / 60.0f); memset(g.in.hit, 0, sizeof g.in.hit); g.in.lhit = g.in.rhit = false; steps++; if (g.pos.x != g.pos.x) die("position is not a number"); }
    void idle(int n) { memset(g.in.key, 0, sizeof g.in.key); for (int i = 0; i < n; i++) step(); }
    void tap(int k) { memset(g.in.key, 0, sizeof g.in.key); g.in.hit[k] = true; step(); }

    // ---- finding a way
    struct Node { int x, y, z, L; }; struct Edge { Node n; int how; };   // how: 0 walk, 1 jump up, 2 use the lantern, 3 jump a gap
    bool free_(int x, int y, int z, int L) const { u8 b = g.w.get(x, y, z); return b == AIR || (b == HUSH && L) || (b == EMBER && !L); }
    bool stand(int x, int y, int z, int L, float& h) const {
        const Room& q = g.w.rooms[g.room]; if (x < q.x0 || z < q.z0 || x >= q.x0 + q.sx || z >= q.z0 + q.sz || y < q.y0 + 1 || y >= q.y0 + q.sy + 2) return false; u8 b = g.w.get(x, y, z); if (b == SLABV || b == SLABP) { h = y + 0.5f; return free_(x, y + 1, z, L) && free_(x, y + 2, z, L); }
        if (!free_(x, y, z, L) || !free_(x, y + 1, z, L)) return false; u8 u = g.w.get(x, y - 1, z); if (free_(x, y - 1, z, L) || Game::hgt(u) < 1) return false; h = (float)y; return true;
    }
    bool doorCell(int x, int y, int z) const { for (int i = 0; i < D_N; i++) { const Door& d = g.w.doors[i]; if (d.exists && d.room == g.room && !d.hidden && Game::inDoor(d, V(x + 0.5f, (float)y, z + 0.5f), -0.1f, 1)) return true; } return false; }
    Node here() const { Node n = { ifloor(g.pos.x), ifloor(g.pos.y + 0.1f), ifloor(g.pos.z), g.lantern }; return n; }
    template<class G> bool path(G goal, std::vector<Edge>& outp) {
        const Room& q = g.w.rooms[g.room]; int SX = q.sx, SY = q.sy + 4, SZ = q.sz; std::vector<int> par((size_t)SX * SY * SZ * 2, -2); std::vector<Edge> ed; auto id = [&](const Node& n) { return (((size_t)(n.y - q.y0) * SZ + (n.z - q.z0)) * SX + (n.x - q.x0)) * 2 + n.L; }; std::vector<int> from; bool gal = g.room == R_G1 || g.room == R_G3 || g.room == R_L1, breath = g.room == R_G2;
        auto push = [&](Node n, int how, int pr) { if (n.x < q.x0 || n.z < q.z0 || n.y < q.y0 || n.x >= q.x0 + SX || n.z >= q.z0 + SZ || n.y >= q.y0 + SY) return; if (doorCell(n.x, n.y, n.z)) return; if (breath) { u8 b = g.w.get(n.x, n.y - 1, n.z); if (b == CANDLET) n.L = 1; if (b == GRATE) n.L = 0; } size_t k = id(n); if (par[k] != -2) return; par[k] = pr; Edge e = { n, how }; ed.push_back(e); from.push_back(pr); };
        { Node s = here(); if (s.x < q.x0 || s.z < q.z0 || s.y < q.y0 || s.x >= q.x0 + SX || s.z >= q.z0 + SZ || s.y >= q.y0 + SY) die("outside the room"); par[id(s)] = -1; Edge e = { s, 0 }; ed.push_back(e); from.push_back(-1); }
        for (size_t i = 0; i < ed.size(); i++) {
            Node n = ed[i].n; if (goal(n)) { outp.clear(); for (int k = (int)i; k > 0; k = from[k]) outp.insert(outp.begin(), ed[k]); return true; } float h; if (!stand(n.x, n.y, n.z, n.L, h)) { if (i) continue; h = g.pos.y; }
            static const int DX[4] = { 1, -1, 0, 0 }, DZ[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++) { int x = n.x + DX[k], z = n.z + DZ[k]; bool found = false; for (int y = n.y + 1; y >= n.y - 12 && !found; y--) { float h2; if (stand(x, y, z, n.L, h2) && h2 - h <= 1.1f) { bool up = h2 - h > 0.55f; if (up && !free_(n.x, n.y + 2, n.z, n.L)) break; Node m = { x, y, z, n.L }; push(m, up ? 1 : 0, (int)i); found = true; } else if (y <= n.y && !free_(x, y, z, n.L)) break; }
                if (gal) { float h2; if (!found && stand(x, n.y, z, !n.L, h2) && h2 == h) { Node m = { x, n.y, z, !n.L }; push(m, 3, (int)i); } int x2 = x + DX[k], z2 = z + DZ[k]; if (!found && free_(x, n.y, z, n.L) && free_(x, n.y + 1, z, n.L)) for (int L = 0; L < 2; L++) if (stand(x2, n.y, z2, L, h2) && h2 == h) { Node m = { x2, n.y, z2, L }; push(m, 3, (int)i); } } }
            float h3; if (!breath && stand(n.x, n.y, n.z, !n.L, h3) && h3 == h) { Node m = { n.x, n.y, n.z, !n.L }; push(m, 2, (int)i); }
        }
        return false;
    }
    void face(float x, float z) { g.yaw = atan2f(x - g.pos.x, -(z - g.pos.z)); g.pitch = gaze; }
    void steer(float x, float z, float eps = 0.12f, bool jump = false, int maxS = 240) {
        int t = g.tele; for (int i = 0; i < maxS; i++) { float d = sqrtf((x - g.pos.x) * (x - g.pos.x) + (z - g.pos.z) * (z - g.pos.z)); if (d < eps && g.ground) { memset(g.in.key, 0, sizeof g.in.key); return; } memset(g.in.key, 0, sizeof g.in.key); face(x, z); if (d > eps * 0.7f) g.in.key['W'] = true; if (jump && g.ground) g.in.key[VK_SPACE] = true; step(); if (g.takenT >= 0) die("it caught me"); if (g.tele != t) die("moved somewhere unexpected while walking"); }
        die("could not reach %.1f %.1f", x - g.w.rooms[g.room].x0, z - g.w.rooms[g.room].z0);
    }
    void follow(const std::vector<Edge>& p) {
        for (auto& e : p) { float x = e.n.x + 0.5f, z = e.n.z + 0.5f;
            if (e.how == 2) { tap('F'); idle(3); continue; }
            if (e.how == 3) { idle(12); bool tog = e.n.L != (int)g.lantern; int t = g.tele, air = 0; bool done = false; for (int i = 0; i < 150 && !done; i++) { memset(g.in.key, 0, sizeof g.in.key); face(x, z); float d = sqrtf((x - g.pos.x) * (x - g.pos.x) + (z - g.pos.z) * (z - g.pos.z)); if (d > 0.1f) g.in.key['W'] = true; if (!air) g.in.key[VK_SPACE] = true; if (!g.ground) air++; if (tog && air == 9) { g.in.hit['F'] = true; tog = false; } step(); if (g.tele != t || g.fallT >= 0) die("fell off a jump"); if (air > 3 && g.ground && d < 0.3f) done = true; } if (!done) die("jump never landed"); continue; }
            steer(x, z, 0.14f, e.how == 1); }
    }
    void go(int x, int z) { idle(8); std::vector<Edge> p; if (!path([&](const Node& n) { return n.x == x && n.z == z; }, p)) die("no way to cell %d %d", x - g.w.rooms[g.room].x0, z - g.w.rooms[g.room].z0); follow(p); idle(6); }
    void goL(float x, float z) { const Room& q = g.w.rooms[g.room]; go(q.x0 + (int)x, q.z0 + (int)z); }
    void aim(vec3 t) { vec3 d = t - g.eye(); g.yaw = atan2f(d.x, -d.z); g.pitch = atan2f(d.y, sqrtf(d.x * d.x + d.z * d.z)); }
    void need(int room) { if (g.room != room) die("expected to be in %s", g.w.rooms[room].name); }
    // walk up to something, look at it, press a key
    void use(int kind, int id, int key = 'E') {
        std::vector<Act> v; g.acts(v); const Act* a = 0; for (auto& k : v) if (k.kind == kind && k.id == id) a = &k; if (!a) die("nothing to use: %d %d", kind, id); vec3 p = a->p;
        if (kind == A_DOOR || kind == A_ENDDOOR) front(id); else { std::vector<Edge> e; if (!path([&](const Node& n) { float dx = n.x + 0.5f - p.x, dz = n.z + 0.5f - p.z, dy = n.y + 1.62f - p.y; return dx * dx + dz * dz + dy * dy < 6.2f && dx * dx + dz * dz > 0.2f && g.w.los(V(n.x + 0.5f, n.y + 1.62f, n.z + 0.5f), p + norm(V(dx, 0, dz)) * 0.1f); }, e)) die("no way to use %d %d", kind, id); follow(e); }
        idle(10); aim(p); step(); if (g.act.kind != kind || g.act.id != id) die("aimed at %d %d but got %d %d", kind, id, g.act.kind, g.act.id); tap(key);
    }
    void front(int d) { const Door& D = g.w.doors[d]; vec3 p = D.c + dirN(D.dir) * 1.05f; go(ifloor(p.x), ifloor(p.z)); steer(p.x, p.z, 0.1f); }
    void pass(int d, bool close = true) { // open it, walk through it, and shut it again from the other side
        const Door& D = g.w.doors[d]; if (D.room != g.room) die("door %d is not in this room", d); front(d); int want = D.link < 0 ? -1 : g.w.doors[D.link].room, t = D.link; vec3 mid = D.c + V(0, D.h * 0.52f, 0);
        if (!D.arch) { idle(4); aim(mid); step(); if (!g.w.doors[D.own].want) { if (g.act.kind != A_DOOR || g.act.id != d) die("can't aim at door %d (got %d %d)", d, g.act.kind, g.act.id); tap('E'); if (!g.w.doors[D.own].want) die("door %d stayed shut: %s", d, g.msg.c_str()); } idle(45); }
        int tl = g.tele; vec3 to = D.c - dirN(D.dir) * 0.4f; for (int i = 0; i < 200 && g.tele == tl; i++) { memset(g.in.key, 0, sizeof g.in.key); face(to.x, to.z); g.in.key['W'] = true; step(); if (g.takenT >= 0) die("it caught me in the doorway"); } if (g.tele == tl) die("door %d would not let me through", d); if (g.room != want) die("door %d led to %s", d, g.w.rooms[g.room].name);
        const Door& E = g.w.doors[t]; vec3 f = E.c + dirN(E.dir) * 1.2f; steer(f.x, f.z, 0.12f); idle(4); if (D.arch || !close) return; aim(E.c + V(0, E.h * 0.52f, 0)); step(); if (g.w.doors[D.own].want && g.act.kind == A_DOOR && g.act.id == t) tap('E'); idle(30);
    }
    void letter(int k) { idle(20); if (!(g.s.letters >> k & 1)) die("letter %d was not found", k + 1); note("  secret: letter %d of 5", k + 1); }

    void play() {
        need(R_BED); tap('F'); aim(g.w.at(R_BED, 1.1f, 2.6f, 2.6f)); letter(0); tap('F'); use(A_NOTE, 0); if (g.noteOpen != 0) die("note did not open"); tap('E');
        pass(D_BED_H); pass(D_HH_F); need(R_HH); pass(D_HH_K); use(A_KNOB, K_BRASS); pass(D_KIT_D); use(A_DOOR, D_HH_S); if (g.s.knob[0] != 0) die("brass knob not fitted"); pass(D_HH_S); need(R_LAND); note("reached the Landing (%d s)", steps / 60);
        pass(D_LA_H); need(R_LOOP); int guard = 0; while (g.backs < 3 || g.anom == 11) { pass(D_LO_A); if (++guard > 30) die("loop"); } goL(14, 5); aim(g.w.at(R_LOOP, 14, 3.2f, 4.1f)); letter(1);
        guard = 0; while (!g.s.hall) { pass(g.anom ? D_LO_A : D_LO_B); if (++guard > 40) die("the hall never let me out"); } note("solved the Long Hall in %d passes", guard); pass(D_LO_N); need(R_NARROW);
        gaze = -1.55f; use(A_HINGE, 0); use(A_KNOB, K_BONE); pass(D_NA_X); gaze = -0.15f; need(R_BED); note("hinge 1 and the bone knob, out through the wardrobe (%d s)", steps / 60);
        pass(D_BED_H); pass(D_HH_S); use(A_DOOR, D_LA_S); pass(D_LA_S); need(R_G1); pass(D_G1_X); need(R_G2); goL((float)g.w.g2letter[0], (float)g.w.g2letter[1]); letter(2); pass(D_G2_X); need(R_G3); use(A_HINGE, 1); use(A_KNOB, K_GLASS); pass(D_G3_X); need(R_LAND); note("hinge 2 and the glass knob, crossed the Gallery (maze: %d moves at best) (%d s)", g.w.g2steps, steps / 60);
        drop(28.5f, 28.5f, 31); note("stepped off the edge and landed back on top"); use(A_DOOR, D_LA_S, 'R'); if (g.s.knob[1] != -1) die("could not take the bone knob back"); for (int i = 0; i < 3 && g.sel != K_GLASS; i++) tap('Q'); use(A_DOOR, D_LA_S); if (g.s.knob[2] != 2) die("glass knob not fitted"); pass(D_LA_S); need(R_DOLL);
        std::vector<int> sol; g.w.dollBfs(&sol); for (size_t i = 1; i < sol.size(); i++) { int a = sol[i - 1], b = sol[i], n = b >> 5, x = (a ^ b) & 31; if (x) { int k = 0; while (!(x >> k & 1)) k++; if (k < 3 && g.room == R_MAZE) pass(D_MA_W); use(A_STRING, k); } else { if (g.room == R_DOLL) pass(D_DO_M); goL(n % 3 * 4 + 2.0f, n / 3 * 4 + 2.0f); } }
        need(R_MAZE); use(A_TINY, 0); if (!g.s.cellar) die("cellar"); pass(D_MA_O); need(R_DOLL); pass(D_DO_E); note("solved the Dollhouse (%d moves at best) (%d s)", g.w.dollSteps, steps / 60);
        use(A_DOOR, D_LA_S, 'R'); pass(D_LA_BR); need(R_HH); pass(D_HH_K); for (int i = 0; i < 3 && g.sel != K_GLASS; i++) tap('Q'); use(A_DOOR, D_KIT_P); pass(D_KIT_P); need(R_EYE); goL(3, 3); aim(g.w.at(R_EYE, 3, 3, 1.1f)); letter(3); pass(D_EYE); pass(D_KIT_D); pass(D_HH_C); need(R_CELLAR); goL(17, 6);
        { int i = 0; for (; i < 1500 && g.room != R_UNDER; i++) { memset(g.in.key, 0, sizeof g.in.key); if (g.takenT < 0) aim(g.sh[1].p + V(0, 1.6f, 0)); step(); } if (g.room != R_UNDER) die("it never took me"); } note("let it take me to the Under (%d s)", steps / 60);
        g.god = true; idle(60); pass(D_U_H); need(R_UNHOUSE); use(A_HINGE, 2); pass(D_UH_D); need(R_UNDER); { const Door& b = g.w.doors[D_U_BACK]; vec3 p = b.c + dirN(b.dir) * 2.6f; go(ifloor(p.x), ifloor(p.z)); } pass(D_U_BACK); need(R_BEHIND); goL(4, 3); aim(g.w.at(R_BEHIND, 4.2f, 2.6f, 1.1f)); letter(4); pass(D_BEH); need(R_UNDER); pass(D_U0 + g.ajarU); need(R_BED); g.god = false; note("hinge 3, and out through the door that isn't shut (%d s)", steps / 60);
        pass(D_BED_H); pass(D_HH_S); need(R_LAND); goL(33, 33); drop(38.5f, 38.0f, 23); for (int i = 0; i < 5; i++) for (int k = 0; k < 9 && DIAL[g.s.dial[i]] != CODE[i]; k++) use(A_DIAL, i); if (!g.s.codeOk) die("the code did not work"); pass(D_LA_CO); need(R_FIRST); { const Room& q = g.w.rooms[R_FIRST]; for (int i = 0; i < 1500 && !g.ending; i++) { memset(g.in.key, 0, sizeof g.in.key); face(q.x0 + 40.0f, q.z0 + 22.5f); g.in.key['W'] = true; if (i % 20 == 0) g.in.key[VK_SPACE] = true; step(); } } if (g.ending != 3) die("ending three"); note("ENDING THREE, OUTSIDE (%d s)", steps / 60);
        g.ending = 0; g.fade = 0; g.room = R_LAND; g.pos = g.w.at(R_LAND, 28.5f, 31.01f, 27.5f); g.entry = g.pos; memset(g.in.key, 0, sizeof g.in.key); idle(60); use(A_DOOR, D_LA_L); if (!g.s.placed[2]) die("hinges not placed"); pass(D_LA_L); need(R_L1); pass(D_L1_O); need(R_L2); gaze = -1.55f; pass(D_L2_O); need(R_FBED); gaze = -0.15f; Save keep = g.s; use(A_ENDDOOR, D_FB_D); if (g.ending != 1) die("ending one"); note("ENDING ONE, SHUT (%d s)", steps / 60);
        g.ending = 0; g.fade = 0; g.s = keep; use(A_BED, 0); if (g.ending != 2) die("ending two"); note("ENDING TWO, AJAR"); g.ending = 0; g.fade = 0;
    }
    void drop(float lx, float lz, float wantY) { // walk off an edge towards a spot and see where you end up
        const Room& q = g.w.rooms[g.room]; bool air = false; for (int i = 0; i < 900; i++) { memset(g.in.key, 0, sizeof g.in.key); float x = q.x0 + lx, z = q.z0 + lz, d = sqrtf((x - g.pos.x) * (x - g.pos.x) + (z - g.pos.z) * (z - g.pos.z)); face(x, z); if (d > 0.4f) g.in.key['W'] = true; step(); if (g.vel.y < -5) air = true; if (air && g.ground) { idle(20); if (fabsf(g.pos.y - (q.y0 + wantY)) > 1.1f) die("landed at the wrong height"); return; } } die("never landed"); }
    // things an honest player does by accident
    void draftTest() {
        g.fresh(); g.s.land = true; g.fade = 0; idle(5); pass(D_BED_H, false); { const Door& d = g.w.doors[D_HH_B]; if (!g.w.doors[d.own].want) die("door closed itself"); } use(A_DOOR, D_HH_K); goL(2, 9); int i = 0; for (; i < 60 * 90 && !g.sh[0].on; i++) { memset(g.in.key, 0, sizeof g.in.key); step(); } if (!g.sh[0].on) die("two open doors and nothing came in"); note("left two doors open: it came in after %d s", i / 60);
        vec3 a = g.sh[0].p; g.aimAway(); for (int k = 0; k < 120; k++) step(); if (g.sh[0].on && len(g.sh[0].p - a) > 0.01f) die("it moved while I wasn't looking"); for (i = 0; i < 900 && g.takenT < 0; i++) { aim(g.sh[0].p + V(0, 1.6f, 0)); step(); if (!g.sh[0].on) die("it left while I was looking"); } if (g.takenT < 0) die("staring at it did nothing"); note("looked away: it stood still. looked at it: caught"); }
    void fuzz(int part) {
        int bad = 0; for (int d = part; d < D_N; d += 3) { const Door& D = g.w.doors[d]; if (!D.exists || D.arch || D.hidden) continue; g.fresh(); g.s.land = g.s.cellar = true; g.god = true; g.room = D.room; if (g.room == R_UNDER) g.setUnder(); g.pos = D.c + dirN(D.dir) * 1.0f + V(0, 0.01f, 0); if (g.hit(g.pos)) { note("  door %d opens into a wall", d); bad++; } g.entry = g.pos; g.fade = 0; g.roomShades(); u32 r = 1234 + d; memset(g.in.key, 0, sizeof g.in.key);
            for (int i = 0; i < 60 * 14; i++) { if (i % 14 == 0) { for (int k : { (int)'W', (int)'A', (int)'S', (int)'D', VK_SPACE, VK_SHIFT }) g.in.key[k] = rnd32(r) % 3 != 0; g.in.key['S'] = rnd32(r) % 5 == 0; g.in.mdx = (rnd01(r) - 0.5f) * 160; } if (i % 40 == 0) for (int k : { 'E', 'F', 'R' }) g.in.hit[k] = rnd32(r) % 2 == 0; step(); g.in.mdx = 0; if (g.ending) { g.ending = 0; break; } const Room& q = g.w.rooms[g.room]; vec3 p = g.pos - V((float)q.x0, (float)q.y0, (float)q.z0); if (p.x < 0 || p.z < 0 || p.x > q.sx || p.z > q.sz || p.y < -30) { if (g.room == R_LAND && p.y > -30) continue; note("  got outside %s from door %d at %.1f %.1f %.1f", q.name, d, p.x, p.y, p.z); bad++; break; } } }
        g.god = false; if (bad) throw std::runtime_error("random walking got out of bounds"); note("random walking from the doors, third %d of 3: never got out of bounds", part + 1);
    }
};
// part 1 plays the whole game, part 2 tests what comes in through open doors, parts 3 to 5 walk about at random
static const int TEST_PARTS = 5;
static int runSelftest(Game& g, const char* path, int part) {
    FILE* f = fopen(path, "w"); if (!f) return 2; int rc = 0; Bot b(g, f); g_rng = 20261222; g.savePath[0] = 0;
    try { g.fresh(); g.fade = 0; if (part == 1) b.play(); else if (part == 2) b.draftTest(); else b.fuzz(part - 3); } catch (std::exception& e) { fprintf(f, "%s\n", e.what()); rc = 1; }
    fclose(f); return rc;
}
