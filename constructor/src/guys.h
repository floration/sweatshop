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
static bool g_solid;                         // a tower packed solid: it goes down through itself instead of folding over
static float g_crushT;                       // it is doing that right now, for this much longer (s)
static bool towering(const Body& b) { const vec3 d = b.mx - b.mn; return b.pcs.size() > 700 && d.y > 80 && d.y > 1.1f * sqrtf(d.x * d.x + d.z * d.z); }
static bool colossal() { return g_world > 500; }
static bool giant() { return g_world > 3000; }
static bool springyWelds() { return g_mast; }

// where a standing piece really is: the solver keeps it where it was built, and knows how far it leans
static void swayPose(const Piece& p, vec3& pos, mat3& R) {
    pos = p.pos; R = p.R; if (!p.sway || p.body >= 0) return;
    vec3 t = V(p.sh[2], p.sh[3], p.sh[4]); float a = len(t); pos.x += p.sh[0]; pos.z += p.sh[1];
    if (a > 1e-7f) R = qmat(qaxis(t / a, tmin(a, 0.6f))) * p.R;
}
static void bakeSway(Piece& p) {   // it comes loose: from here on it really is where it leaned to
    if (!p.sway) return; vec3 pos; mat3 R; swayPose(p, pos, R); p.pos = pos; p.q = qnorm(matq(R)); p.R = qmat(p.q); p.sway = false; memset(p.x, 0, sizeof p.x); memset(p.sh, 0, sizeof p.sh); p.Tpd = V(0, 0, 0); }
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
    vec3 a = endPt(g.e[0], true), b = endPt(g.e[1], true); const float L = len(b - a), sag = guySag(g, L); if (g.both && !g.slack && g_calm <= 0) { int also = 0; for (const Guy& o : g_guys) if (o.jolt > 0 && o.jt < 0.2f) also++; g.jolt = tmin(3.0f, 1.3f + 0.9f * also) * g.T;   /* one parting is a tug; a whole anchor letting go is a blow */ g.jt = 0; g.jn = norm(b - a); }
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
// HINGES. When something very tall gives way at one spot, the steel there is crushed and bent, not gone: what is above it stays
// attached and folds over around that spot. A cut is where that just happened; as soon as it has parted two big sections, they
// are joined by a ball joint there, until they have folded back along each other, or it is torn off.
struct Cut { vec3 p; float t; }; static std::vector<Cut> g_cuts;
struct HingeEnd { int piece; u32 serial; vec3 lp; };
struct Hinge { bool alive; std::vector<HingeEnd> e[2]; float t, load; vec3 at; };
static std::vector<Hinge> g_hinges; static vec3 g_failAt; static float g_failT; static int g_folds; static bool g_noBreak;   // (g_noBreak: the self-test's design check)
static const size_t BIG_SECTION = 14;
static float failReach() { return g_mast ? 7.0f : 26.0f; }   // how much of it gives way at once: a lattice 12' wide, or a strand 100' wide
static void addCut(vec3 p) { if (g_solid) return; for (Cut& c : g_cuts) if (len2(c.p - p) < 9) { c.t = 0.8f; return; } if (g_cuts.size() < 24) { Cut c = { p, 0.8f }; g_cuts.push_back(c); } }
static int hingeBody(const Hinge& h, int s) { return h.e[s].empty() ? -2 : g_P[h.e[s][0].piece].body; }
static bool hinged(int a, int b) { for (const Hinge& h : g_hinges) if (h.alive) { const int x = hingeBody(h, 0), y = hingeBody(h, 1); if ((x == a && y == b) || (x == b && y == a)) return true; } return false; }
static void hingeCuts(float dt) {
    for (size_t ci = 0; ci < g_cuts.size();) { Cut& c = g_cuts[ci]; c.t -= dt; if (c.t <= 0 || c.p.y < 6) { g_cuts[ci] = g_cuts.back(); g_cuts.pop_back(); continue; }
        struct Side { int body; size_t n; }; std::vector<Side> sd; std::vector<int> around; const float R = failReach() * 3;
        for (size_t i = 0; i < g_P.size(); i++) { const Piece& p = g_P[i]; if (!p.alive || len2(p.pos - c.p) > R * R) continue; size_t n = p.body >= 0 ? g_B[p.body].pcs.size() : p.comp >= 0 && p.comp < (int)g_C.size() ? g_C[p.comp].pcs.size() : 0; if (n < BIG_SECTION || (p.body >= 0 && g_B[p.body].sleeping)) continue;
            around.push_back((int)i); bool in = false; for (Side& s : sd) if (s.body == p.body) { s.n = tmax(s.n, n); in = true; } if (!in) { Side s = { p.body, n }; sd.push_back(s); } }
        std::sort(sd.begin(), sd.end(), [](const Side& a, const Side& b) { return a.n > b.n; });
        if (sd.size() < 2) { ci++; continue; } const int A = sd[0].body, B = sd[1].body;
        if (!hinged(A, B)) { Hinge h; h.alive = true; h.t = h.load = 0; vec3 mid[2]; float w[2] = { 0, 0 };
            // sound pieces a little way back from the cut on either side carry it: right at the cut everything is still coming apart
            for (int s = 0; s < 2; s++) { std::vector<std::pair<float, int>> o; const float want = failReach() * 1.1f; for (int pi : around) { const Piece& p = g_P[pi]; if (p.body == (s ? B : A) && isSteel(p.mat)) o.push_back(std::make_pair(fabsf(len(p.pos - c.p) - want) + want * (p.joints.size() < 4 ? 1.0f : 0.0f) - want * tmin(1.0f, p.mass / 1500), pi)); } std::sort(o.begin(), o.end()); mid[s] = V(0, 0, 0);
                for (size_t k = 0; k < o.size() && k < 8; k++) { HingeEnd e = { o[k].second, g_P[o[k].second].serial, V(0, 0, 0) }; h.e[s].push_back(e); mid[s] += g_P[e.piece].pos; w[s] += 1; } if (w[s] > 0) mid[s] = mid[s] / w[s]; }
            if (w[0] > 0 && w[1] > 0) { const vec3 at = (mid[0] + mid[1]) * 0.5f; for (int s = 0; s < 2; s++) for (HingeEnd& e : h.e[s]) { vec3 pp; mat3 pR; swayPose(g_P[e.piece], pp, pR); e.lp = mtmul(pR, at - pp); }
                if (g_hinges.size() < 24) { g_hinges.push_back(h); g_folds++; if (g_breakLog) LOG("     HINGE at (%.1f %.1f %.1f) between %d and %d pieces", at.x, at.y, at.z, (int)sd[0].n, (int)sd[1].n); } } }
        g_cuts[ci] = g_cuts.back(); g_cuts.pop_back(); } }
static void hingeStep(float dt) {
    struct Row { Hinge* h; int b[2]; vec3 at[2], r[2], bias, J; mat3 Ki; }; static std::vector<Row> rows; rows.clear();
    for (Hinge& h : g_hinges) { if (!h.alive) continue; h.t += dt; int b[2];
        for (int s = 0; s < 2; s++) { std::vector<HingeEnd>& e = h.e[s]; for (size_t k = 0; k < e.size();) { const Piece& p = g_P[e[k].piece]; if (!p.alive || p.serial != e[k].serial || (k && p.body != g_P[e[0].piece].body)) { e.erase(e.begin() + k); continue; } k++; } b[s] = hingeBody(h, s); }
        if (b[0] == -2 || b[1] == -2 || b[0] == b[1] || h.t > 40) { if (g_breakLog) LOG("     hinge gone after %.1f s: bodies %d and %d", h.t, b[0], b[1]); h.alive = false; if (h.t < 40) addCut(h.at); continue; }   // what it held on to has come loose in turn: look for a new hold there
        Row r; r.h = &h; r.J = V(0, 0, 0); vec3 dir[2]; mat3 K = mzero(); float light = 1e30f; bool small = false;
        for (int s = 0; s < 2; s++) { const HingeEnd& e = h.e[s][0]; const Piece& p = g_P[e.piece]; r.b[s] = b[s]; vec3 pp; mat3 pR; swayPose(p, pp, pR); r.at[s] = pp + pR * e.lp; dir[s] = V(0, -1, 0); r.r[s] = V(0, 0, 0); if (b[s] < 0) continue;
            Body& o = g_B[b[s]]; if (o.sleeping) wakeBody(b[s]); if (o.pcs.size() < 8) small = true; light = tmin(light, o.m); r.r[s] = r.at[s] - o.x; if (len2(r.r[s]) > 1) dir[s] = norm(-r.r[s]);
            const vec3 q = r.r[s]; mat3 X = M3(V(0, q.z, -q.y), V(-q.z, 0, q.x), V(q.y, -q.x, 0)); K = K + mscale(mident(), o.invM) + X * o.invIw * mtrans(X); }
        const vec3 gap = r.at[1] - r.at[0]; h.at = r.at[0]; if (small) { h.alive = false; addCut(h.at); continue; } if ( dot(dir[0], dir[1]) > 0.55f || len(gap) > failReach() * 0.5f || h.load > tmax(light * 9.81f * 8, g_mast ? 8e6f : 3e10f)) { if (g_breakLog) LOG("     hinge at %.0f m lets go after %.1f s: %s, folded %.2f, gap %.1f, load %.1f times the weight", r.at[0].y, h.t, dot(dir[0], dir[1]) > 0.55f ? "folded" : "torn", dot(dir[0], dir[1]), len(gap), h.load / (light * 9.81f)); h.alive = false; continue; }
        // standing exactly on end it could balance there: whatever way it leans, it starts to go
        if (h.t < 1.5f) for (int s = 0; s < 2; s++) if (b[s] >= 0 && r.r[s].y < -8) { Body& o = g_B[b[s]]; vec3 out = V(-r.r[s].x, 0, -r.r[s].z); if (len2(out) < 0.01f) out = V(0.8f, 0, 0.6f); o.w += cross(V(0, 1, 0), norm(out)) * ((giant() ? 0.006f : 0.06f) * dt); }
        r.Ki = minv(K); r.bias = gap * (0.15f / dt); const float bl = len(r.bias); if (bl > 6) r.bias = r.bias * (6 / bl); rows.push_back(r); }
    auto push = [&](int b, vec3 r, vec3 J) { if (b < 0) return; Body& o = g_B[b]; o.v += J * o.invM; o.w += o.invIw * cross(r, J); };
    for (int it = 0; it < 12 && (it < 1 || rows.size() > 1); it++) for (Row& r : rows) { const vec3 v0 = bodyVelAt(r.b[0], r.at[0]), v1 = bodyVelAt(r.b[1], r.at[1]); vec3 g = V(0, 0, 0); if (r.b[0] < 0 != r.b[1] < 0) g = GRAV * (dt * (r.b[1] < 0 ? -1.0f : 1.0f));   // gravity is only added in the contact solver below: count it in here
        const vec3 J = r.Ki * (-(v1 - v0 + r.bias + g)); push(r.b[0], r.r[0], -J); push(r.b[1], r.r[1], J); r.J += J; }
    for (Row& r : rows) { r.h->load += (len(r.J) / dt - r.h->load) * tmin(1.0f, dt / 0.15f); for (int s = 0; s < 2; s++) { const vec3 F = r.J * ((s ? 1.0f : -1.0f) / dt / r.h->e[s].size()); for (const HingeEnd& e : r.h->e[s]) g_P[e.piece].Fst += F; } }
    for (size_t k = 0; k < g_hinges.size();) if (!g_hinges[k].alive) { g_hinges[k] = g_hinges.back(); g_hinges.pop_back(); } else k++;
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
static void clearGuys() { g_guys.clear(); g_whips.clear(); g_world = 250; g_wind = V(0, 0, 0); g_mast = g_solid = false; g_hinges.clear(); g_cuts.clear(); g_failT = 0; g_folds = 0; g_crushT = 0; }
