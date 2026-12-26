// pipetex.h - straight pieces of brush pipes, and how the texture runs around and along them. Included by pipes.h
#pragma once

struct PipeDens { double ka = 1, kl = 1, W = 1, L = 1, wf = 1; };   // texels per unit around and along, size of the texture in those directions, width of a side
static PipeDens pipeDens(const Pipe& p, int part, double r) {
    const PipeTex& x = p.t[part]; loadMat(x.mat); const int N = p.o.sides; const Material& m = g_mats[x.mat]; PipeDens d; d.wf = 2 * r * tan(DPI / N); d.W = x.turn ? m.h : m.w; d.L = x.turn ? m.w : m.h; d.ka = x.turn ? x.sv : x.su; d.kl = x.turn ? x.su : x.sv; if (d.wf < 1e-9) return d;
    if (x.seam) { const double rep = std::max(1., floor(N * d.wf * d.ka / d.W + .5)), n = rep * d.W / (N * d.wf); d.kl *= n / d.ka; d.ka = n; } return d;
}
static double pipeFitTex(const Pipe& p, Face& f, int part, const V3* c, const double* a, const double* l, int n) {   // the flat mapping that comes closest to a (around) and l (along) at these corners, slanted if it has to be. Returns how many texels it is off
    const PipeTex& x = p.t[part]; FaceTex t; pipeTexBase(t, x); V3 m; double ma = 0, ml = 0; for (int i = 0; i < n; i++) { m = m + c[i] * (1. / n); ma += a[i] / n; ml += l[i] / n; } V3 X = c[1] - c[0]; for (int i = 2; i < n; i++) if (len(c[i] - c[i - 1]) > len(X)) X = c[i] - c[i - 1]; X = norm(X - f.p.n * dot(X, f.p.n)); const V3 Y = cross(f.p.n, X);
    double xx = 0, xy = 0, yy = 0, ax = 0, ay = 0, lx = 0, ly = 0; for (int i = 0; i < n; i++) { const V3 d = c[i] - m; const double u = dot(d, X), v = dot(d, Y), da = a[i] - ma, dl = l[i] - ml; xx += u * u; xy += u * v; yy += v * v; ax += da * u; ay += da * v; lx += dl * u; ly += dl * v; }
    const double D = xx * yy - xy * xy; if (!(D > 1e-9 * (xx + yy) * (xx + yy))) { pipeFlat(p, f, part, m); return 0; }
    const V3 U = X * ((ax * yy - ay * xy) / D) + Y * ((ay * xx - ax * xy) / D), V = X * ((lx * yy - ly * xy) / D) + Y * ((ly * xx - lx * xy) / D); const double uo = ma - dot(U, m), vo = ml - dot(V, m);
    if (x.turn) { t.U = V; t.uo = vo + x.ou; t.V = -U; t.vo = -uo + x.ov; } else { t.U = U; t.uo = uo + x.ou; t.V = V; t.vo = vo + x.ov; } t.value = part; f.t = t; double off = 0; for (int i = 0; i < n; i++) off = std::max(off, std::max(fabs(dot(U, c[i]) + uo - a[i]), fabs(dot(V, c[i]) + vo - l[i]))); return off;
}
static void pipeCorners(const Pipe& p, const PipeSec& q, int k, double r0, double r1, V3 c[4]) {   // of side k: two at the start, then two at the end, going around it
    const V3 e2 = cross(q.a, q.e1), c0 = q.o + q.a * q.s0, c1 = q.o + q.a * q.s1; for (int i = 0; i < 2; i++) { const V3 e = pipeEdge(p, q.e1, e2, k - 1 + i), P = c0 + e * r0, D = q.a * (q.s1 - q.s0) + e * (r1 - r0); c[i] = P + D * (dot(q.n0, c0 - P) / dot(q.n0, D)); c[3 - i] = P + D * (dot(q.n1, c1 - P) / dot(q.n1, D)); }
}
static double pipeWrap(const Pipe& p, Face& f, int part, const PipeSec& q, int k, double r0, double r1, int tri) {   // around and along the pipe. tri: only one half of the side, 1 or 2
    V3 c[4]; pipeCorners(p, q, k, r0, r1, c); const PipeDens d = pipeDens(p, part, (r0 + r1) * .5); const int in = part == PP_IN, side = in ? 1 : -1; const double a0 = side * (k - .5) * d.wf * d.ka, a1 = side * (k + .5) * d.wf * d.ka, l0 = q.v[in], l1 = l0 + (q.s1 - q.s0) * d.kl * q.kv[in]; const double a[4] = { a0, a1, a1, a0 }, l[4] = { l0, l0, l1, l1 }; if (!tri) return pipeFitTex(p, f, part, c, a, l, 4);
    V3 h[3]; double ha[3], hl[3]; for (int i = 0; i < 3; i++) { const int j = i ? i + tri - 1 : 0; h[i] = c[j]; ha[i] = a[j]; hl[i] = l[j]; } return pipeFitTex(p, f, part, h, ha, hl, 3);
}
static void pipeRoundTex(const Pipe& p, Face& f, int part, const PipeArm& A, V3 c, const std::vector<V3>& v) {   // the short piece where a loop closes: goes on from the pipe that starts there
    const PipeDens d = pipeDens(p, part, part == PP_IN ? pipeInner(p, A.r) : A.r); const V3 e2 = cross(A.u, A.e1); V3 m; for (V3 q : v) m = m + (q - c) * (1. / v.size()); const double mid = atan2(dot(m, e2), dot(m, A.e1)), per = p.o.sides * d.wf * d.ka / (2 * DPI) * (part == PP_IN ? 1 : -1);
    std::vector<double> a, l; for (V3 q : v) { const V3 w = q - c; a.push_back((mid + remainder(atan2(dot(w, e2), dot(w, A.e1)) - mid, 2 * DPI)) * per); l.push_back((dot(w, A.u) - A.d) * d.kl); } pipeFitTex(p, f, part, v.data(), a.data(), l.data(), (int)v.size());
}
static void pipeSection(const Pipe& p, const PipeSec& q, PipeOut& out) {
    const V3 e2 = cross(q.a, q.e1), c0 = q.o + q.a * q.s0, c1 = q.o + q.a * q.s1; const int N = p.o.sides; double off = 0; auto cut = [&](Brush& b) { Face f; f.p.n = q.n0; f.p.d = dot(f.p.n, c0); pipeFlat(p, f, q.p0, c0); b.f.push_back(f); f.p.n = q.n1; f.p.d = dot(f.p.n, c1); pipeFlat(p, f, q.p1, c1); b.f.push_back(f); };
    auto wall = [&](int k, bool in, int tri) { V3 nk = pipeSideN(p, q.e1, e2, k); double r0 = in ? q.w0 : q.r0, r1 = in ? q.w1 : q.r1; Face f; f.p.n = fabs(r0 - r1) < 1e-9 ? nk : norm(nk * (q.s1 - q.s0) + q.a * (r0 - r1)); f.p.d = dot(f.p.n, c0 + nk * r0); if (in) { f.p.n = -f.p.n; f.p.d = -f.p.d; } off = std::max(off, pipeWrap(p, f, in ? PP_IN : PP_OUT, q, k, r0, r1, tri)); return f; };
    const bool solid = q.w0 <= 0 || q.w1 <= 0; if (solid) { Brush b; cut(b); for (int k = 0; k < N; k++) b.f.push_back(wall(k, false, 0)); if (!p.o.fit || off < .04) { pipePut(p, b, q.seg, q.joint, out); return; } }
    for (int k = 0; k < N; k++) {   // one piece per side. With "Fit to bends" two where a flat mapping cannot follow both ends, a triangle always fits
        off = 0; wall(k, false, 0); if (!solid) wall(k, true, 0); const bool two = p.o.fit && off >= .04; V3 x[4], y[4]; pipeCorners(p, q, k, q.r0, q.r1, x); if (!solid) pipeCorners(p, q, k, q.w0, q.w1, y); const V3 m = solid ? (c0 + c1) * .5 : (y[0] + y[2]) * .5; V3 dn = norm(cross(x[2] - x[0], m - x[0])); if (dot(dn, x[1] - x[0]) > 0) dn = -dn;
        for (int t = two ? 1 : 0; t <= (two ? 2 : 0); t++) {
            Brush b; cut(b); b.f.push_back(wall(k, false, t)); if (!solid) b.f.push_back(wall(k, true, t)); for (int s = 0; s < 2; s++) { double g = (k + (s ? .5 : -.5)) * 2 * DPI / N; Face f; f.p.n = pipeRound(q.e1, e2, g + (s ? DPI / 2 : -DPI / 2)); f.p.d = dot(f.p.n, q.o); pipeFlat(p, f, PP_HID, c0); b.f.push_back(f); }
            if (t) { Face f; f.p.n = t == 1 ? dn : -dn; f.p.d = dot(f.p.n, x[0]); pipeFlat(p, f, PP_HID, c0); b.f.push_back(f); } pipePut(p, b, q.seg, q.joint, out);
        }
    }
}
