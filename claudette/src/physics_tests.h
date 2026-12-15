// physics_tests.h - the build-time checks on the holes themselves: the solver makes par from the tee, a "shaky human"
// plays each hole, ramps and kickers fly true, and random shots never end up stuck, inside walls or off the course.
// Portable C++ (no Windows), so they can run anywhere; the game runs them with --shots.
#pragma once
#include <chrono>
#include "solver.h"
#include "custom_holes.h"

static const int MAX_STROKES = 8;
static double secondsSince(std::chrono::steady_clock::time_point t0) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
// returns the number of problems found
static int runPhysicsTests(int firstHole = 0, int lastHole = 17) {
    auto t0 = std::chrono::steady_clock::now(); int problems = 0;
    LOG("== solver: every hole, from the tee, with the game's own physics (%u threads)", std::thread::hardware_concurrency());
    int sumPar = 0, sumBest = 0, failed = 0;
    for (int idx = firstHole; idx <= lastHole; idx++) {
        Hole h; const HoleDef& D = holeDef(idx); h.load(D.tiles, D.heights, D.feats); std::vector<float> df = distField(h);
        Ball b0; h.place(b0, h.teeX, h.teeZ); int hio = 0; std::vector<Sim> all; Sim best = search(h, df, b0, 0, 144, 24, &hio, &all); int strokes = 0;
        int pen = 0, rests = 0; for (auto& s : all) { if (s.b.result >= 2) pen++; else if (s.b.result == 0) rests++; }
        if (best.b.result == 1) strokes = 1;
        else {
            struct Node { Ball b; u32 end; }; std::vector<Node> front;
            auto pick = [&](std::vector<Sim>& v, std::vector<Node>& out) { std::sort(v.begin(), v.end(), [](const Sim& a, const Sim& b) { return a.cost < b.cost; }); out.clear();
                for (auto& s : v) { if (s.b.result != 0) continue; bool apart = true; for (auto& o : out) if ((o.b.x - s.b.x) * (o.b.x - s.b.x) + (o.b.z - s.b.z) * (o.b.z - s.b.z) < 0.16f) { apart = false; break; } if (apart) { Node n = { s.b, s.end }; out.push_back(n); } if (out.size() >= 6) break; } };
            pick(all, front);
            for (int depth = 2; depth <= 5 && !strokes; depth++) { std::vector<Sim> next;
                for (auto& n : front) { std::vector<Sim> a2; Sim s = search(h, df, n.b, n.end + 240, 96, 20, 0, &a2); if (s.b.result == 1) { strokes = depth; break; } next.insert(next.end(), a2.begin(), a2.end()); }
                if (!strokes) pick(next, front); }
            if (!strokes) strokes = 9;
        }
        sumPar += D.par; sumBest += strokes; if (strokes > D.par) failed++;
        LOG("hole %2d %-20s par %d  solver %d  %s  hole-in-one shots %d/%d  splash/out %d  %s", idx + 1, D.name, D.par, strokes, strokes <= D.par ? "ok" : "OVER PAR", hio, 144 * 24, pen, strokes == 1 ? "(ace possible)" : "");
    }
    LOG("solver total: par %d, solver %d, holes over par %d (%.1f s)", sumPar, sumBest, failed, secondsSince(t0)); problems += failed;

    LOG("== a shaky human: the solver's chosen shot, played with a little aim and power wobble, 40 rounds a hole");
    for (int lvl = 0; lvl < 2; lvl++) { float wob = lvl ? 2.0f : 1.0f; LOG("-- %s", lvl ? "casual (twice the wobble)" : "steady"); float tot = 0; for (int idx = firstHole; idx <= lastHole; idx++) {
        Hole h; const HoleDef& D = holeDef(idx); h.load(D.tiles, D.heights, D.feats); std::vector<float> df = distField(h); const int NT = 40; int hist[10] = { 0 }; float sum = 0; u32 sd = 777u + idx * 31u;
        for (int tr = 0; tr < NT; tr++) { Ball b; h.place(b, h.teeX, h.teeZ); u32 st = (u32)(rnd01(sd) * 4800); int strokes = 0;
            while (strokes < MAX_STROKES) { Sim s = search(h, df, b, st, 72, 16); float g1 = rnd01(sd) + rnd01(sd) + rnd01(sd) - 1.5f, g2 = rnd01(sd) + rnd01(sd) + rnd01(sd) - 1.5f;
                float yaw = s.yaw + g1 * 0.035f * wob, pw = clampf(s.pw * (1 + g2 * 0.08f * wob), 0.02f, 1); u32 end; Ball e = simulate(h, b, yaw, pw, st, end); strokes++; st = end + 300 + (u32)(rnd01(sd) * 1500);
                if (e.result == 1) break; if (e.result >= 2) { strokes++; continue; } b = e; }
            strokes = tmin(strokes, MAX_STROKES); hist[strokes]++; sum += strokes; }
        tot += sum / NT; LOG("hole %2d %-20s par %d  average %.2f   aces %d  1:%d 2:%d 3:%d 4:%d 5+:%d", idx + 1, D.name, D.par, sum / NT, hist[1], hist[1], hist[2], hist[3], hist[4], hist[5] + hist[6] + hist[7] + hist[8]); }
      int P = 0; for (int i = firstHole; i <= lastHole; i++) P += holeDef(i).par; LOG("shaky human: %.1f strokes over %d holes (par %d)", tot, lastHole - firstHole + 1, P); }

    LOG("== jumps: walls at the ends of ramps, and shots straight up every ramp that come back down without a wall to blame");
    { int bad = 0; for (int idx = firstHole; idx <= lastHole; idx++) {
        Hole h; const HoleDef& D = holeDef(idx); h.load(D.tiles, D.heights, D.feats); h.ev = 0;
        for (auto& s : h.segs) { if (s.kind == 0) continue; bool horiz = s.az == s.bz; int i0, j0, i1, j1; if (horiz) { i0 = i1 = (int)tmin(s.ax, s.bx); j0 = (int)s.az - 1; j1 = (int)s.az; } else { j0 = j1 = (int)tmin(s.az, s.bz); i0 = (int)s.ax - 1; i1 = (int)s.ax; }
            const Tile& A = h.at(i0, j0); const Tile& B = h.at(i1, j1); bool alongA = A.ramp && ((A.ramp == 1 || A.ramp == 3) == horiz), alongB = B.ramp && ((B.ramp == 1 || B.ramp == 3) == horiz);
            float th = tmax(s.ta, s.tb), hiA = isFloor(A.s) ? tmax(A.h[0], A.h[2]) : -9, hiB = isFloor(B.s) ? tmax(B.h[0], B.h[2]) : -9;
            bool rampIsLow = (alongA && hiA < th - 0.04f) || (alongB && hiB < th - 0.04f);   // a ramp that runs up into a higher step is a real wall
            if (s.step && ((alongA && tmax(s.fa0, s.fa1) > th - 0.04f) || (alongB && tmax(s.fb0, s.fb1) > th - 0.04f))) continue;   // the ramp is the high side: the seam lets it fly
            if ((alongA || alongB) && !rampIsLow) { bad++; LOG("  hole %d: wall across a ramp at (%.0f %.0f)-(%.0f %.0f) tops %.2f %.2f, tiles s%d ramp%d h %.2f | s%d ramp%d h %.2f", idx + 1, s.ax, s.az, s.bx, s.bz, s.ta, s.tb, A.s, A.ramp, A.h[0], B.s, B.ramp, B.h[0]); } }
        // fire up every ramp column from two tiles below it, at every power, and catch any that hit a wall on the ramp itself
        for (int j = 0; j < h.H; j++) for (int i = 0; i < h.W; i++) { const Tile& T = h.at(i, j); if (!T.ramp || !isSolidFloor(T.s)) continue;
            static const int DI[5] = { 0, 0, 1, 0, -1 }, DJ[5] = { 0, -1, 0, 1, 0 }; int r = T.ramp; int si = i - DI[r], sj = j - DJ[r]; while (h.at(si, sj).ramp == r) { si -= DI[r]; sj -= DJ[r]; }
            if (!isSolidFloor(h.at(si, sj).s) || h.at(si, sj).ramp) continue;
            { int ti = i, tj = j; while (h.at(ti, tj).ramp == r) { ti += DI[r]; tj += DJ[r]; } const Tile& Top = h.at(ti, tj); float a0, a1, t0, t1; h.edgeH(h.at(ti - DI[r], tj - DJ[r]), r, t0, t1);
              bool kicker = Top.s == SU_CHASM || Top.s == SU_WATER || (isFloor(Top.s) && Top.h[0] < t0 - 0.05f && Top.h[1] < t0 - 0.05f); (void)a0; (void)a1; (void)t1; if (!kicker) continue; }
            float yaw = r == 1 ? 0 : r == 2 ? PI / 2 : r == 3 ? PI : -PI / 2;
            for (int k = 0; k < 40; k++) { float pw = 0.25f + 0.75f * k / 39; Ball b; h.place(b, si + .5f, sj + .5f); std::vector<Ev> ev; h.ev = &ev; Hole::hit(b, yaw, Hole::puttSpeed(pw));
                for (int st = 0; st < 480 * 6 && b.moving; st++) { h.step(b, st * STEP); for (auto& e : ev) if (e.t == E_WALL || e.t == E_HIT) { int ei = (int)floorf(e.x), ej = (int)floorf(e.z); const Tile& Et = h.at(ei, ej);
                        if (Et.ramp == r || (ei == i + DI[r] && ej == j + DJ[r])) { float vAlong = b.vx * DI[r] + b.vz * DJ[r]; if (vAlong < 0) { bad++; if (bad < 40) LOG("  hole %d: ramp (%d %d) shot power %.2f bounced back off a wall at (%.2f %.2f %.3f)", idx + 1, i, j, pw, e.x, e.z, e.y); st = 1 << 30; break; } } }
                    ev.clear(); } h.ev = 0; } }
      } LOG("jumps: %d problems", bad); problems += bad; }

    LOG("== robustness: random shots from random spots on every hole");
    int anomalies = 0;
    for (int idx = firstHole; idx <= lastHole; idx++) {
        Hole h0; const HoleDef& D = holeDef(idx); h0.load(D.tiles, D.heights, D.feats);
        std::vector<int> floors; for (int j = 0; j < h0.H; j++) for (int i = 0; i < h0.W; i++) { int s = h0.at(i, j).s; if (isSolidFloor(s) && s != SU_TALL && s != SU_BLOCK && s != SU_CUP) floors.push_back(j * h0.W + i); }
        const int NS = 600; std::vector<int> bad(NS, 0); std::vector<std::string> why(NS);
        parallelFor(NS, h0, [&](int k, Hole& h) {
            u32 sd = 1234567u + idx * 7919u + k * 104729u; Ball b; int f = floors[rnd32(sd) % floors.size()]; float x = f % h.W + 0.15f + 0.7f * rnd01(sd), z = f / h.W + 0.15f + 0.7f * rnd01(sd); if (k < NS / 3) { x = h.teeX; z = h.teeZ; }
            h.place(b, x, z); u32 s0 = rnd32(sd) % 4800, end; float yaw = rnd01(sd) * 2 * PI, pw = rnd01(sd);
            for (auto& o : h.obj) if (o.t != O_TELE) { float dx = x - o.x, dz = z - o.z; if (dx * dx + dz * dz < 1.0f) return; }
            Ball e = simulate(h, b, yaw, pw, s0, end, 480 * 30); char w[160] = { 0 };
            if (e.moving) { const Tile& t = h.at((int)floorf(e.x), (int)floorf(e.z)); snprintf(w, sizeof w, "never stopped (v %.3f %.3f %.3f air %d tile s%d ramp%d boost%d)", e.vx, e.vy, e.vz, (int)e.air, t.s, t.ramp, t.boost); }
            else if (e.result == 0) { const Tile& t = h.at((int)floorf(e.x), (int)floorf(e.z)); float fh = h.floorH(e.x, e.z);
                if (!isFloor(t.s)) snprintf(w, sizeof w, "rests off the course");
                else if (fabsf(e.y - fh) > 0.02f) snprintf(w, sizeof w, "rests %.3f off the floor", e.y - fh);
                else if (t.s == SU_TALL || t.s == SU_BLOCK) snprintf(w, sizeof w, "rests on top of a block");
                else for (auto& s : h.segs) { float ex = s.bx - s.ax, ez = s.bz - s.az, L2 = ex * ex + ez * ez, u = clampf(((e.x - s.ax) * ex + (e.z - s.az) * ez) / L2, 0, 1); float qx = s.ax + ex * u, qz = s.az + ez * u; if ((e.x - qx) * (e.x - qx) + (e.z - qz) * (e.z - qz) < BALL_R * BALL_R * 0.8f && e.y < lerpf(s.ta, s.tb, u) - 0.03f) { snprintf(w, sizeof w, "rests inside a wall"); break; } } }
            if (w[0]) { bad[k] = 1; char full[300]; snprintf(full, sizeof full, "%s: from (%.2f %.2f) yaw %.3f power %.3f step %u -> (%.3f %.3f %.3f)", w, x, z, yaw, pw, s0, e.x, e.y, e.z); why[k] = full; } });
        int n = 0; for (int k = 0; k < NS; k++) if (bad[k]) { n++; if (n <= 3) LOG("  hole %d: %s", idx + 1, why[k].c_str()); }
        LOG("hole %2d: %d of %d random shots ended badly", idx + 1, n, NS); anomalies += n;
    }
    LOG("robustness: %d anomalies in total", anomalies); problems += anomalies;
    LOG("== ghosts: a player putts with pauses between shots (the ball is stepped all the while, as in the game), then a ghost replays it on a fresh hole");
    { int bad = 0; for (int idx = firstHole; idx <= lastHole; idx++) {
        Hole h; const HoleDef& D = holeDef(idx); h.load(D.tiles, D.heights, D.feats); h.ev = 0; std::vector<float> df = distField(h);
        Ball b; h.place(b, h.teeX, h.teeZ); std::vector<GhostShot> rec; u32 sd = 4242u + idx * 17u, st = 0, wait = 200 + rnd32(sd) % 1500; int strokes = 0; float lx = b.x, lz = b.z; bool was = false;
        while (st < 480 * 300) {
            if (was && !b.moving) wait = st + 240 + rnd32(sd) % 1200;   // it just stopped: the player looks around for a bit
            was = b.moving;
            if (!b.moving && st >= wait) {
                if (b.result == 1 || strokes >= MAX_STROKES) break;
                if (b.result >= 2) { GhostShot g = { st, 1, lx, lz }; rec.push_back(g); h.place(b, lx, lz); strokes++; wait = st + 300 + rnd32(sd) % 900; }
                else { Sim s = search(h, df, b, st, 48, 12); float yaw = s.yaw + (rnd01(sd) - .5f) * .06f, pw = clampf(s.pw * (1 + (rnd01(sd) - .5f) * .12f), 0.02f, 1);
                    GhostShot g = { st, 0, yaw, pw }; rec.push_back(g); lx = b.x; lz = b.z; Hole::hit(b, yaw, Hole::puttSpeed(pw)); strokes++; was = true; }
            }
            h.step(b, st * STEP); st++;
        }
        Hole h2; h2.load(D.tiles, D.heights, D.feats); GhostRun gr; gr.start(h2); for (u32 k = 0; k < st; k++) gr.step(h2, rec, k);
        bool same = gr.b.result == b.result && fabsf(gr.b.x - b.x) < 1e-5f && fabsf(gr.b.z - b.z) < 1e-5f;
        if (!same) { bad++; LOG("  hole %d: GHOST MISMATCH: player (%.4f %.4f r%d) ghost (%.4f %.4f r%d) after %d actions", idx + 1, b.x, b.z, b.result, gr.b.x, gr.b.z, gr.b.result, (int)rec.size()); }
        else LOG("hole %2d: %d strokes, %d actions, the ghost lands where the ball did (%s)", idx + 1, strokes, (int)rec.size(), b.result == 1 ? "holed" : "not holed");
    } LOG("ghosts: %d mismatches", bad); problems += bad; }
    return problems;
}
