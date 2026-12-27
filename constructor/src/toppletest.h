// toppletest.h - does something tall that is pushed over break up when it lands, or does it just lie down? The tallest thing
// on the site is cut from the ground and tipped sideways; after it is down: how much of it still hangs together, in what size
// of lumps, and how high the wreck stands. Run with a 'k' in obj\selftest.
#pragma once

static bool pushOver(float& H, int& j0) {
    int top = -1; for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (p.alive && p.body < 0 && p.comp >= 0 && g_C[p.comp].pcs.size() > 30 && (top < 0 || p.pos.y > g_P[top].pos.y)) top = (int)i; }
    if (top < 0) return false;
    std::vector<int> pcs = g_C[g_P[top].comp].pcs;
    float x1 = -1e9f, x0 = 1e9f; H = 0; double M = 0, I = 0; vec3 com = V(0, 0, 0); for (int pi : pcs) { const Piece& p = g_P[pi]; if (p.pos.y < 6) { x1 = tmax(x1, p.pos.x); x0 = tmin(x0, p.pos.x); } H = tmax(H, p.pos.y); M += p.mass; com += p.pos * p.mass; } com = com / (float)M;
    const vec3 piv = V(x1, 0, com.z); for (int pi : pcs) { vec3 r = g_P[pi].pos - piv; r.z = 0; I += g_P[pi].mass * len2(r); }
    const float rise = sqrtf(sqr(com.x - x1) + com.y * com.y) - com.y, w = 1.25f * sqrtf((float)(2 * M * 9.81 * rise / I)) + 0.05f;
    j0 = 0; for (int pi : pcs) { for (size_t k = 0; k < g_P[pi].joints.size();) { const int ji = g_P[pi].joints[k]; if (g_J[ji].b < 0) unlinkJoint(ji); else { j0++; k++; } } g_P[pi].kick = cross(V(0, 0, -w), g_P[pi].pos - piv); g_P[pi].kickT = 1; } j0 /= 2;
    LOG("%d pieces, %.0f t, %.0f m tall, %.0f wide, pushed at %.2f rad/s", (int)pcs.size(), M / 1000, H, x1 - x0, w); g_topoDirty = true; return true;
}
// the last part of a fall: the whole thing, still in one piece, 75 degrees over and coming down as fast as it would be by then
static bool layDown(float& H, int& j0) {
    int top = -1; for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (p.alive && p.body < 0 && p.comp >= 0 && g_C[p.comp].pcs.size() > 30 && (top < 0 || p.pos.y > g_P[top].pos.y)) top = (int)i; }
    if (top < 0) return false; std::vector<int> pcs = g_C[g_P[top].comp].pcs; std::vector<char> in(g_P.size(), 0); for (int pi : pcs) in[pi] = 1;
    for (size_t i = 0; i < g_P.size(); i++) if (g_P[i].alive && !in[i]) killPiece((int)i);   // clear ground to land on
    float x1 = -1e9f; H = 0; double M = 0, I = 0; vec3 com = V(0, 0, 0); for (int pi : pcs) { const Piece& p = g_P[pi]; if (p.pos.y < 6) x1 = tmax(x1, p.pos.x); H = tmax(H, p.pos.y); M += p.mass; com += p.pos * p.mass; } com = com / (float)M;
    const vec3 piv = V(x1, 0, com.z); const quat q = qaxis(V(0, 0, 1), -1.309f); const mat3 R = qmat(q); const float y0 = com.y; float low = 1e9f; com = piv + R * (com - piv);
    j0 = 0; for (int pi : pcs) { Piece& p = g_P[pi]; for (size_t k = 0; k < p.joints.size();) { const int ji = p.joints[k]; if (g_J[ji].b < 0) unlinkJoint(ji); else { j0++; k++; } } p.pos = piv + R * (p.pos - piv); p.q = qnorm(qmul(q, p.q)); p.R = qmat(p.q); p.sway = false; low = tmin(low, p.pos.y - aabbHalf(p).y); vec3 r = p.pos - piv; r.z = 0; I += p.mass * len2(r); } j0 /= 2;
    const float w = sqrtf(tmax(0.0f, (float)(2 * M * 9.81 * (y0 - com.y) / I))); for (int pi : pcs) { Piece& p = g_P[pi]; p.kick = cross(V(0, 0, -w), p.pos - piv); p.kickT = 1; p.pos.y += 0.05f - low; }
    LOG("%d pieces, %.0f t, %.0f m tall, lands turning at %.2f rad/s, its top at %.0f m/s", (int)pcs.size(), M / 1000, H, w, w * H); g_topoDirty = g_staticDirty = true; return true;
}
static void toppleTest(int site, bool landing) {
    buildSite(site); physFrames(60); float H = 0; int j0 = 0; if (!(landing ? layDown(H, j0) : pushOver(H, j0))) { LOG("nothing to push over"); return; } g_nanFixes = 0;
    const float secs = landing ? 7.0f : H > 200 ? 24.0f : H > 60 ? 15.0f : 11.0f; double tw = 0, all = 0; int frames = 0;
    for (float t = 0; t < secs; t += 1.0f / 60) { const double a = qnow(); physFrames(1); const double d = qnow() - a; tw = tmax(tw, d); all += d; frames++;
        if (frames % 12 == 0) for (const Comp& C : g_C) if (!C.grounded && C.body >= 0 && C.pcs.size() > 1500) { double F = 0; for (int pi : C.pcs) F += len(g_P[pi].Fh); LOG("     lump of %d at %.2f s: solving %d, converged %d, %d rounds, off by %.4f, worst load %.2f of what it bears, pushed by %.1f times its weight, going %.1f m/s, factorings so far %.0f, answers %d", (int)C.pcs.size(), t, C.solving, C.converged, C.its, C.res, C.maxUtil, F / (g_B[C.body].m * 9.81), len(g_B[C.body].v), g_tm[8], g_solveRounds); }
        if (frames % 60 && t + 1.0f / 60 < secs) continue;
        // everything that is loose: how it is lumped, by mass, and the height below which 95% of it lies
        size_t big = 0; double m = 0, l30 = 0, l200 = 0; int awake = 0, nb = 0, js = 0; float fast = 0; std::vector<std::pair<float, float>> hh;
        for (const Body& b : g_B) if (b.alive && !b.sphere) { nb++; if (!b.sleeping) { awake++; fast = tmax(fast, len(b.v)); } big = tmax(big, b.pcs.size()); m += b.m; if (b.pcs.size() >= 30) l30 += b.m; if (b.pcs.size() >= 200) l200 += b.m; for (int pi : b.pcs) hh.push_back(std::make_pair(g_P[pi].pos.y, g_P[pi].mass)); }
        for (const Joint& j : g_J) if (j.alive && g_P[j.a].body >= 0) js++;
        std::sort(hh.begin(), hh.end()); double s = 0; float h95 = 0; for (auto& q : hh) { s += q.second; if (s > 0.95 * m) { h95 = q.first; break; } }
        LOG("   %4.1f s: %5d lumps, biggest %5d pieces, %3.0f%% of the mass in lumps of 30+, %3.0f%% in 200+, %5d of %d joints hold, wreck %.1f m high, fastest %.0f m/s, %d awake, %d pieces", t, nb, (int)big, 100 * l30 / tmax(m, 1.0), 100 * l200 / tmax(m, 1.0), js, j0, h95, fast, awake, (int)(g_P.size() - g_freeP.size())); }
    LOG("%d crash landings, %d cuts through lumps", g_crashes, g_lumpCuts); LOG("END %s: %.0f ms a frame, worst %.0f, %d bad numbers", SITE_NAME[site], all / frames, tw, g_nanFixes);
}
