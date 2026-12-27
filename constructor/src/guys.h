// guys.h - steel cables between two pieces, and what a very tall, very slender thing needs besides them.
//
// A GUY only ever pulls. While both of its ends belong to things that stand, it is a spring in the frame solver: a
// pretension, plus stiffness along the cable, dropped as soon as the cable goes slack. When either end has come loose it is a
// rope on the moving bodies. It parts when it is overloaded, shot through, blown up, or when nothing is left to hold it.
//
// The frame solver is linear, so on its own a mast a kilometer tall would stand there without any cables at all. For guyed
// structures the lean is fed back in: every force in the frame acts on the pieces where they have moved to, not where they
// were drawn. A little lean makes a little more bending, which makes a little more lean. With its cables a mast settles;
// without them it runs away, slowly at first, until something in it snaps.
#pragma once

struct GuyEnd { int piece; u32 serial; vec3 lp, w; };   // lp: in the piece's frame; w: where that was last seen
struct Guy {
    bool alive, slack, both;   // both: both ends stand, so the frame solver has it
    int cal;                   // pretension still being set: as riggers do, once the mast has settled under its own weight
    GuyEnd e[2]; float EA, T0, Tc, L0, brk, T, hp, flips;
    float given;               // the pull the anchor was last solved with
    float jolt, jt; vec3 jn;   // the pull it had when it parted, how long ago that was, and which way it pulled
    // a mast doesn't ease over to its new balance when a cable parts, it swings through it and back: the missing pull, as a load that fades
    float swing() const { return jolt * cosf(jt * 2.1f) * expf(-0.4f * jt); }
};
static std::vector<Guy> g_guys;
static float g_world = 250;                  // half the size of the world: past this, debris is gone
static vec3 g_wind = { 0, 0, 0 };            // blows on guyed structures only: direction times speed in m/s at 300 m up
static bool g_mast;                          // a mast site: welds are as springy as the real sections between them
static float g_solveDt = 1.0f / 60, g_calm;  // g_calm: a fresh site gets this long to settle before anything is judged
static bool colossal() { return g_world > 500; }
static bool springyWelds() { return g_mast; }

// where a standing piece really is: the solver keeps it where it was built, and knows how far it leans
static void swayPose(const Piece& p, vec3& pos, mat3& R) {
    pos = p.pos; R = p.R; if (!p.sway || p.body >= 0) return;
    vec3 t = V((float)p.x[3], (float)p.x[4], (float)p.x[5]); float a = len(t); pos.x += clampf((float)p.x[0], -200, 200); pos.z += clampf((float)p.x[2], -200, 200);
    if (a > 1e-7f) R = qmat(qaxis(t / a, tmin(a, 0.6f))) * p.R;
}
static void bakeSway(Piece& p) {   // it comes loose: from here on it really is where it leaned to
    if (!p.sway) return; vec3 pos; mat3 R; swayPose(p, pos, R); p.pos = pos; p.q = qnorm(matq(R)); p.R = qmat(p.q); p.sway = false; memset(p.x, 0, sizeof p.x); p.Tpd = V(0, 0, 0); }
static bool endHolds(const GuyEnd& e) { return e.piece >= 0 && e.piece < (int)g_P.size() && g_P[e.piece].alive && g_P[e.piece].serial == e.serial; }
static vec3 endPt(const GuyEnd& e, bool sway) { if (!endHolds(e)) return e.w; const Piece& p = g_P[e.piece]; if (!sway) return p.pos + p.R * e.lp; vec3 pos; mat3 R; swayPose(p, pos, R); return pos + R * e.lp; }
// a piece that was cut in two goes on as two new ones: the cable stays with the half it is on
static bool rehook(GuyEnd& e) {
    if (endHolds(e)) return true; int best = -1; float bd = 0.3f;
    for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || p.item == IT_MACHINE || len2(p.pos - e.w) > 100) continue; vec3 l = mtmul(p.R, e.w - p.pos); vec3 c = V(clampf(l.x, -p.h.x, p.h.x), clampf(l.y, -p.h.y, p.h.y), clampf(l.z, -p.h.z, p.h.z)); float d = len(l - c); if (d < bd) { bd = d; best = (int)i; } }
    if (best < 0) return false; const Piece& p = g_P[best]; e.piece = best; e.serial = p.serial; e.lp = mtmul(p.R, e.w - p.pos); return true;
}
static void addGuy(int a, vec3 pa, int b, vec3 pb, float EA, float T0, float brk) {
    Guy g; memset(&g, 0, sizeof g); g.alive = true; g.cal = 4; const float L = len(pb - pa); g.EA = EA; g.T0 = g.Tc = g.T = T0; g.L0 = L / (1 + T0 / EA); g.brk = brk; g.hp = 5;
    int pc[2] = { a, b }; vec3 w[2] = { pa, pb }; for (int k = 0; k < 2; k++) { GuyEnd& e = g.e[k]; const Piece& p = g_P[pc[k]]; e.piece = pc[k]; e.serial = p.serial; e.w = w[k]; e.lp = mtmul(p.R, w[k] - p.pos); }
    g_guys.push_back(g); g_topoDirty = true;
}
static float guySag(const Guy& g, float L) { const float s = 0.012f * L * clampf(g.T0 / tmax(g.T, 1.0f), 0.3f, 1.0f); return g.L0 > L ? tmax(s, sqrtf(0.375f * L * (g.L0 - L))) : s; }   // how far the middle hangs below the straight line
static vec3 guyAt(vec3 a, vec3 b, float sag, float t) { vec3 p = a + (b - a) * t; p.y = tmax(0.04f, p.y - sag * 4 * t * (1 - t)); return p; }

// what is left of a cable that has parted: a chain of points that falls, whips about and ends up lying in the field. Looks only
struct Whip { std::vector<vec3> p, q; GuyEnd fix; bool held; float seg, t; };
static std::vector<Whip> g_whips;
static void addWhip(const GuyEnd& fix, vec3 from, vec3 to, vec3 other, float sag, float L, float t0, float t1, float T) {
    Whip w; w.fix = fix; w.held = true; w.t = 0; const int n = 36; const float len1 = L * fabsf(t1 - t0); w.seg = len1 / (n - 1); vec3 d = norm(from - to);
    for (int k = 0; k < n; k++) { vec3 p = guyAt(from, other, sag, t0 + (t1 - t0) * k / (n - 1)); w.p.push_back(p); w.q.push_back(p - d * (tmin(30.0f, T * 2.5e-5f) / 60 * ((float)k / n) * ((float)k / n))); }   // it recoils toward the end that still holds
    if (g_whips.size() > 90) g_whips.erase(g_whips.begin()); g_whips.push_back(w);
}
static void cutGuy(int gi, float t) {   // t: where along it, 0 at the first end
    Guy& g = g_guys[gi]; if (!g.alive) return; g.alive = false; g_topoDirty = true; g_urgent = true; t = clampf(t, 0.0f, 1.0f);
    vec3 a = endPt(g.e[0], true), b = endPt(g.e[1], true); const float L = len(b - a), sag = guySag(g, L); if (g.both && !g.slack && g_calm <= 0) { g.jolt = g.T; g.jt = 0; g.jn = norm(b - a); }
    if (t * L > 3) addWhip(g.e[0], a, b, b, sag, L, 0, t, g.T); if ((1 - t) * L > 3) { addWhip(g.e[1], a, b, b, sag, L, 1, t, g.T); std::vector<vec3>& p = g_whips.back().p; std::vector<vec3>& q = g_whips.back().q; for (size_t k = 0; k < p.size(); k++) q[k] = p[k] + (p[k] - q[k]); }
    for (int k = 0; k < 2; k++) if (endHolds(g.e[k])) { const Piece& p = g_P[g.e[k].piece]; if (p.body >= 0) wakeBody(p.body); }
    emit(EV_GUY, guyAt(a, b, sag, t), g.T, 0, 0);
}
static void whipStep(float dt) {
    for (Whip& w : g_whips) { if (w.held && !endHolds(w.fix)) w.held = false; const int n = (int)w.p.size(); vec3 root = w.held ? endPt(w.fix, true) : w.p[0]; const bool moved = w.held && len2(root - w.p[0]) > 1e-4f;
        if (w.t > 60 && !moved) continue; if (moved) w.t = tmin(w.t, 30.0f); w.t += dt; const float drag = expf(-0.13f * dt);
        for (int k = 0; k < n; k++) { vec3 v = (w.p[k] - w.q[k]) * drag; const float vl = len(v), vm = 90 * dt; if (vl > vm) v = v * (vm / vl); w.q[k] = w.p[k]; w.p[k] += v + GRAV * (dt * dt); }
        for (int it = 0; it < 24; it++) { if (w.held) w.p[0] = root; for (int k = 0; k + 1 < n; k++) { vec3 d = w.p[k + 1] - w.p[k]; const float l = len(d); if (l < w.seg || l < 1e-5f) continue; vec3 c = d * ((l - w.seg) / l); if (w.held && !k) w.p[1] -= c; else { w.p[k] += c * 0.5f; w.p[k + 1] -= c * 0.5f; } } }
        for (int k = 0; k < n; k++) if (w.p[k].y < 0.04f) { w.p[k].y = 0.04f; w.q[k].x += (w.p[k].x - w.q[k].x) * 0.5f; w.q[k].z += (w.p[k].z - w.q[k].z) * 0.5f; w.q[k].y = 0.04f; } }
}

// cables with an end on something that moves pull on it, stiff but implicit so they can't blow up
static void guyStep(float dt) {
    for (size_t gi = 0; gi < g_guys.size(); gi++) { Guy& g = g_guys[gi]; if (!g.alive) continue;
        if (!rehook(g.e[0])) { cutGuy((int)gi, 0); continue; } if (!rehook(g.e[1])) { cutGuy((int)gi, 1); continue; }
        Piece& A = g_P[g.e[0].piece]; Piece& B = g_P[g.e[1].piece]; g.e[0].w = endPt(g.e[0], false); g.e[1].w = endPt(g.e[1], false); if (A.body < 0 && B.body < 0) continue;
        vec3 pa = endPt(g.e[0], true), pb = endPt(g.e[1], true), d = pb - pa; const float L = len(d), ext = L - g.L0; if (ext <= 0 || L < 0.01f) { g.T = 0; continue; } vec3 n = d / L;
        float im = 0; const Piece* P[2] = { &A, &B }; vec3 at[2] = { pa, pb }; for (int k = 0; k < 2; k++) if (P[k]->body >= 0) { const Body& b = g_B[P[k]->body]; vec3 r = at[k] - b.x; im += b.invM + dot(n, cross(b.invIw * cross(r, n), r)); }
        const float kk = g.EA / g.L0, c = kk * dt + 0.1f * sqrtf(kk / tmax(im, 1e-9f)), vr = dot(bodyVelAt(B.body, pb) - bodyVelAt(A.body, pa), n);
        const float T = tmax(0.0f, (kk * ext + c * vr) / (1 + c * dt * im)); g.T = T; if (T > g.brk) { cutGuy((int)gi, rnd(0.1f, 0.9f)); continue; }
        Piece* Q[2] = { &A, &B }; for (int k = 0; k < 2; k++) { vec3 F = n * (k ? -T : T); Piece& p = *Q[k]; p.Fst += F; p.Tst += cross(at[k] - p.pos, F); if (p.body < 0) continue; Body& b = g_B[p.body];
            if (b.sleeping) { if (T < 0.3f * b.m * 9.81f) continue; wakeBody(p.body); } b.v += F * (dt * b.invM); b.w += b.invIw * cross(at[k] - b.x, F * dt); } }
}
// the first cable a straight line passes within r of, before maxT; where along the line and along the cable
static int rayGuy(vec3 o, vec3 d, float maxT, float r, float& tHit, float& at) {
    int best = -1; tHit = maxT; const int N = 24;
    for (size_t gi = 0; gi < g_guys.size(); gi++) { const Guy& g = g_guys[gi]; if (!g.alive) continue; vec3 a = endPt(g.e[0], true), b = endPt(g.e[1], true); const float sag = guySag(g, len(b - a)); vec3 p = a;
        for (int k = 1; k <= N; k++) { vec3 q = guyAt(a, b, sag, (float)k / N), e = q - p, w = o - p; const float ee = dot(e, e), de = dot(d, e), dw = dot(d, w), ew = dot(e, w), den = ee - de * de; float s = den > 1e-6f ? clampf((ew - de * dw) / den, 0, 1) : 0; const float t = s * de - dw; vec3 gap = o + d * t - (p + e * s);
            if (t > 0 && t < tHit && len2(gap) < r * r) { tHit = t; at = (k - 1 + s) / N; best = (int)gi; } p = q; } }
    return best;
}
static void blastGuys(vec3 c, float reach) {   // a charge parts any cable within arm's length of it
    for (size_t gi = 0; gi < g_guys.size(); gi++) { const Guy& g = g_guys[gi]; if (!g.alive) continue; vec3 a = endPt(g.e[0], true), b = endPt(g.e[1], true); const float L = len(b - a), sag = guySag(g, L); float bd = 1e9f, bt = 0;
        for (int k = 0; k < 64; k++) { vec3 p = guyAt(a, b, sag, k / 64.0f), e = guyAt(a, b, sag, (k + 1) / 64.0f) - p; const float s = clampf(dot(c - p, e) / tmax(dot(e, e), 1e-6f), 0, 1), dd = len(p + e * s - c); if (dd < bd) { bd = dd; bt = (k + s) / 64; } }
        if (bd < reach) cutGuy((int)gi, bt); }
}
static float windPush(const Piece& p) {   // N, broadside on
    const float v2 = len2(g_wind); if (v2 < 0.01f) return 0; vec3 d = g_wind / sqrtf(v2); float A = 0; for (int k = 0; k < 3; k++) { int a = (k + 1) % 3, b = (k + 2) % 3; A += 4 * p.h[a] * p.h[b] * fabsf(dot(mcol(p.R, k), d)); }
    return 0.5f * 1.2f * 1.6f * v2 * powf(tmax(p.pos.y, 5.0f) / 300, 0.3f) * A; }
static void clearGuys() { g_guys.clear(); g_whips.clear(); g_world = 250; g_wind = V(0, 0, 0); g_mast = false; }
