// walktests.h - included by tests.h: do the feet slide, and film strips of walking and running and of every tool in the hand. "walk" in obj\autotest takes only these pictures.
#pragma once
static void walkTests() {
    for (float v : { 0.9f, 1.75f, 3.1f, 4.1f }) {
        const int N = 720; float slide = 0, under = 0, jump = 0, bend = 9, from[2] = {}; bool was[2] = {}; Pose last = walking(0, v); int air = 0;
        for (int i = 0; i <= N * 2; i++) {
            const float u = (float)i / N, gone = u * 2 * stepLength(v); const Pose p = walking(u * 2 * PI, v); int down = 0;
            for (int k = 0; k < 2; k++) {
                const float hip = k ? p.hipL : p.hipR, knee = k ? p.kneeL : p.kneeR, pitch = (k ? p.ankL : p.ankR) - hip + knee, c = cosf(pitch), s = sinf(pitch), piv = pitch > 0 ? 0.14f : -0.06f; const bool on = soleAt(u + k * 0.5f, v).down;
                const float z = THIGH_L * sinf(hip) + SHIN_L * sinf(hip - knee) - (piv + ANKLE_Y * s - piv * c), y = HIP_Y - p.down - THIGH_L * cosf(hip) - SHIN_L * cosf(hip - knee) - (ANKLE_Y * c + piv * s);
                under = tmin(under, y); bend = tmin(bend, knee); if (on) { down++; if (!was[k]) from[k] = z + gone; slide = tmax(slide, fabsf(z + gone - from[k])); } was[k] = on;
            }
            const float *a = &p.shR, *b = &last.shR; for (int j = 0; &a[j] != &p.down; j++) jump = tmax(jump, fabsf(a[j] - b[j])); last = p; air += !down;
        }
        check(slide < 0.02f && under > -0.012f, "at %.1f m/s a foot on the ground stays where it is (%.3f) and none goes under it (%.3f)", v, slide, under);
        check(jump < 0.06f && bend >= 0 && (v > 3 ? air > 0 : !air), "at %.1f m/s nothing jerks (%.3f), no knee bends backward (%.2f), both feet off the ground: %.0f%%", v, jump, bend, 100.0f * air / (2 * N));
    }
}
template<class S, class W> static void walkShots(Game& G, S snap, W view) {
    beAt(G, P_CITY); G.tilt = 0; G.noHud = true; const int lv[TOOLS] = {}; (void)lv; int keep[TOOLS]; for (int i = 0; i < TOOLS; i++) { keep[i] = G.lvl[i]; G.lvl[i] = 1; } const vec3 mid = V(0, 0, 6000 + 9); char b[48]; G.pos = mid + V(0, 0, 25); G.tool = 0; G.speed = 0; G.phase = 0;
    // eight moments of one round, seen from the right, from the front, from behind and from the left
    static const char* SIDE[4] = { "right", "front", "back", "left" }; static const float TURN[4] = { PI / 2, 0, PI, -PI / 2 };
    auto row = [&](const char* name, int s, int n, float gap, float dist, auto fill) { G.twins.clear(); for (int i = 0; i < n; i++) { Game::Twin t = { mid + V((i - (n - 1) * 0.5f) * gap, 0, 0), TURN[s], 0, 0, 0 }; t.p.y = G.P->ground(t.p.x, t.p.z); fill(t, i); G.twins.push_back(t); } view(mid + V(0, 0.92f, 0), 0, 0.10f, dist); snprintf(b, sizeof b, "%s_%s", name, SIDE[s]); snap(b); };
    for (int s = 0; s < 3; s++) for (int r = 0; r < 2; r++) row(r ? "strip_run" : "strip_walk", s, 8, r ? 1.15f : 0.95f, r ? 7.4f : 6.4f, [&](Game::Twin& t, int i) { t.phase = i * PI / 4; t.speed = r ? 4.1f : 1.75f; });
    for (int m = 0; m < 5; m++) { if (m >= 3) for (int i = 0; i < TOOLS; i++) G.lvl[i] = i == T_DART ? 1 : i == T_DET ? m - 2 : m - 1; for (int h = 0; h < 2; h++) for (int s = 0; s < (m >= 3 ? 2 : 4); s++) { static const char* N[5] = { "idle", "walk", "run", "better", "alien" }; char w[24]; snprintf(w, sizeof w, "tools%d_%s", h, N[m]); row(w, s, h ? 3 : 4, 1.35f, 4.7f, [&](Game::Twin& t, int i) { t.tool = 1 + h * 4 + i; t.speed = m == 2 ? 4.1f : m == 1 ? 1.75f : 0; t.phase = m == 1 || m == 2 ? 0.9f + i * 1.7f : 0; }); } }
    G.twins.clear(); for (int i = 0; i < TOOLS; i++) G.lvl[i] = keep[i]; G.noHud = false; G.freeCam = false; G.go(2); G.fade = 0;
}
