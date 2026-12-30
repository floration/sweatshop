// aicurve.h - shapes for the AI that take several brushes: arches, domes, balls, tubes and curved walls. Included by ai.h
#pragma once

enum { SH_BOX, SH_WEDGE, SH_CYL, SH_CONE, SH_PRISM, SH_HULL, SH_ARCH, SH_DOME, SH_BALL, SH_TUBE, SH_PATH };
static const std::vector<const char*> SHAPEN = { "box", "wedge", "cylinder", "cone", "prism", "hull", "arch", "dome", "sphere", "tube", "path" };

static bool addHull(const std::vector<V3>& p, const FaceTex& t, double sc, std::vector<Brush>& r) { Brush b; if (!hullBrush(p, nullptr, t, sc, b) || volume(b) < .05) return false; r.push_back(b); return true; }
// Lets the texture run along a curve: a to b is one straight piece of it, that begins after s units
static void runTex(Brush& b, V3 a, V3 e, double s, V3 axis, double sc) {
    const V3 d = norm(e - a); for (auto& f : b.f) { if (fabs(dot(f.p.n, axis)) > .05 || fabs(dot(f.p.n, d)) > .5) continue; FaceTex& t = f.t; V3 u = d - f.p.n * dot(d, f.p.n); if (len(u) < .1) continue; u = norm(u); t.U = u * (1 / sc); t.V = axis * (-1 / sc); t.uo = s / sc - dot(t.U, a); t.vo = 0; if (dot(cross(t.U, t.V), f.p.n) > 0) { t.U = -t.U; t.uo = -t.uo; } }
}
static Brush facedBrush(const std::vector<std::vector<V3>>& fs, V3 mid, const FaceTex& t, double sc) {   // a convex solid from its sides
    Brush b; for (auto& w : fs) { V3 n = newell(w), c = centerOf(w); if (len(n) < 1e-6) continue; n = norm(n); if (dot(n, c - mid) < 0) n = -n; Face f; f.p.n = n; f.p.d = dot(n, c); f.t = t; boxProject(f.t, n, sc); b.f.push_back(f); } if (!buildBrush(b)) b = Brush(); return b;
}
static V3 onBall(V3 c, V3 r, int ns, int j, double lat) { const double q = 2 * DPI * j / ns + DPI / ns; return c + V3(r.x * cos(lat) * cos(q), r.y * cos(lat) * sin(q), r.z * sin(lat)); }

static std::vector<V3> smoothLine(std::vector<V3> p, int n, bool closed) {   // a curve through all points, n pieces between two of them
    if (n < 2 || p.size() < 3) return p; std::vector<V3> r; const int k = (int)p.size(), segs = closed ? k : k - 1; auto at = [&](int i) { if (closed) return p[(i % k + k) % k]; if (i < 0) return p[0] * 2 - p[1]; if (i >= k) return p[k - 1] * 2 - p[k - 2]; return p[i]; };
    for (int i = 0; i < segs; i++) { const V3 a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2); for (int j = 0; j < n; j++) { const double t = (double)j / n, u = t * t, w = u * t; r.push_back((b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * u + (b * 3 - a - c * 3 + d) * w) * .5); } } if (!closed) r.push_back(p.back()); return r;
}
static void pathShape(const Js& q, const FaceTex& t, double sc, std::vector<Brush>& r) {
    const Js& l = needList(q, "points", 100); const double w = argD(q, "width", 16, 1, 4096), hi = needD(q, "height", 1); const bool closed = argB(q, "closed", false); std::vector<V3> p; for (auto& j : l.a) { V3 v; if (aiVec(j, v, 2)) v.z = needD(q, "bottom"); else if (!aiVec(j, v)) aiFail("\"points\" of a path are [[x, y], ...] with \"bottom\", or [[x, y, z], ...]"); if (p.empty() || hypot(v.x - p.back().x, v.y - p.back().y) > .5) p.push_back(v); }
    if (closed && p.size() > 2 && hypot(p[0].x - p.back().x, p[0].y - p.back().y) < .5) p.pop_back(); if (p.size() < (closed ? 3u : 2u)) aiFail("A path needs %s points in different places", closed ? "three" : "two"); p = smoothLine(p, (int)argD(q, "smooth", 0, 0, 32), closed); const int n = (int)p.size(); if (n > 500) aiFail("That path has too many pieces, take fewer points or a smaller \"smooth\"");
    std::vector<V3> L(n), R(n); const double g = w >= 8 ? 1 : 0; auto dir = [&](int i) { V3 d = p[(i + 1) % n] - p[i]; d.z = 0; return norm(d); };
    for (int i = 0; i < n; i++) { const V3 a = i || closed ? dir((i + n - 1) % n) : dir(0), b = i < n - 1 || closed ? dir(i) : a; V3 m = a + b; if (len(m) < .2) aiFail("The path turns back on itself at %g %g", p[i].x, p[i].y); m = norm(m); const V3 s(-m.y, m.x, 0); const double k = w / 2 / std::max(.25, dot(m, a)); L[i] = snapV(p[i] + s * k, g); R[i] = snapV(p[i] - s * k, g); }
    double run = 0; for (int i = 0; i < (closed ? n : n - 1); i++) { const int e = (i + 1) % n; const std::vector<V3> c = { R[i], R[e], L[e], L[i] }; bool ok = true; for (int k = 0; k < 4; k++) { const V3 u = c[(k + 1) % 4] - c[k], v = c[(k + 2) % 4] - c[(k + 1) % 4]; ok &= u.x * v.y - u.y * v.x > -.01; } if (!ok) aiFail("The path turns too tightly for its width near %g %g", p[i].x, p[i].y);
        const V3 up(0, 0, hi); const V3 pn = cross(c[1] - c[0], c[3] - c[0]); const bool flat = len(pn) > 1e-6 && fabs(dot(norm(pn), c[2] - c[0])) < .003; const size_t b0 = r.size(); auto add = [&](std::vector<V3> v) { const size_t k = v.size(); for (size_t j = 0; j < k; j++) v.push_back(v[j] + up); addHull(v, t, sc, r); }; if (flat) add(c); else { add({ c[0], c[1], c[2] }); add({ c[0], c[2], c[3] }); } V3 from = p[i], to = p[e]; from.z = to.z = 0; for (size_t k = b0; k < r.size(); k++) runTex(r[k], from, to, run, V3(0, 0, 1), sc); run += len(to - from); }
}
static void curveShape(int k, const Js& q, V3 a, V3 b, const FaceTex& t, double sc, std::vector<Brush>& r) {
    if (k == SH_PATH) { pathShape(q, t, sc, r); return; } const V3 c = (a + b) * .5, h = (b - a) * .5;
    if (k == SH_ARCH) {
        const int w = pickOf(argS(q, "axis", "y"), { "x", "y" }, "axis of the way through an arch"), u = 1 - w, n = (int)argD(q, "sides", 12, 3, 64), fill = pickOf(argS(q, "fill", "none"), { "none", "square", "inside" }, "fill"); const double H = b.z - a.z, th = argD(q, "thickness", fill == 2 ? 0 : std::min(16., std::min(h[u], H) / 2), 0); if (th >= std::min(h[u], H) - 1) aiFail("An arch %g thick leaves no opening", th); if (!fill && th < 1) aiFail("The arch needs a \"thickness\"");
        const double g = std::min(h[u], H) * DPI / n > 12 ? 1 : 0; auto at = [&](double x, double z, int s) { V3 v; v[u] = x; v[w] = s ? b[w] : a[w]; v.z = z; return v; }; auto on = [&](int i, double in, double& x, double& z) { const double y = DPI * i / n; x = snapTo(c[u] - (h[u] - in) * cos(y), g); z = snapTo(a.z + (H - in) * (i == n ? 0 : sin(y)), g); };
        if (fill == 2) { std::vector<V3> p; for (int i = 0; i <= n; i++) { double x, z; on(i, th, x, z); p.push_back(at(x, z, 0)); } V3 up; up[w] = b[w] - a[w]; Brush x; if (prismBrush(p, up, t, sc, x)) r.push_back(x); return; }
        if (fill == 1 && th > 0) { double x0, x1, z; on(0, th, x0, z); on(n, th, x1, z); r.push_back(boxBrush(at(a[u], a.z, 0), at(x0, b.z, 1), t, sc)); r.push_back(boxBrush(at(x1, a.z, 0), at(b[u], b.z, 1), t, sc)); }
        V3 ax; ax[w] = 1; double run = 0; for (int i = 0; i < n; i++) { double x0, z0, x1, z1, X0, Z0, X1, Z1; on(i, th, x0, z0); on(i + 1, th, x1, z1); on(i, 0, X0, Z0); on(i + 1, 0, X1, Z1); std::vector<V3> p; for (int s = 0; s < 2; s++) { p.push_back(at(x0, z0, s)); p.push_back(at(x1, z1, s)); if (fill) { p.push_back(at(x1, b.z, s)); p.push_back(at(x0, b.z, s)); } else { p.push_back(at(X1, Z1, s)); p.push_back(at(X0, Z0, s)); } } if (addHull(p, t, sc, r) && !fill) runTex(r.back(), at(X0, Z0, 0), at(X1, Z1, 0), run, ax, sc); run += hypot(X1 - X0, Z1 - Z0); }
    }
    if (k == SH_BALL) { const int ns = (int)argD(q, "sides", 12, 4, 32), nr = std::max(2, ns / 2); std::vector<std::vector<V3>> f; for (int i = 0; i < nr; i++) for (int j = 0; j < ns; j++) { const double p = DPI * i / nr - DPI / 2, e = DPI * (i + 1) / nr - DPI / 2; f.push_back({ onBall(c, h, ns, j, p), onBall(c, h, ns, j + 1, p), onBall(c, h, ns, j + 1, e), onBall(c, h, ns, j, e) }); } r.push_back(facedBrush(f, c, t, sc)); }
    if (k == SH_DOME) {
        const int ns = (int)argD(q, "sides", 12, 4, 32), nr = std::max(2, (ns + 2) / 4); const V3 m(c.x, c.y, a.z), R(h.x, h.y, b.z - a.z); const double th = argD(q, "thickness", 0, 0); auto lat = [&](int i) { return DPI / 2 * i / nr; }; if (th && th > std::min(R.x, std::min(R.y, R.z)) - 1) aiFail("A dome %g thick has no room inside. Leave \"thickness\" away for a solid one", th);
        if (!th) { std::vector<std::vector<V3>> f; std::vector<V3> under; for (int j = 0; j < ns; j++) { under.push_back(onBall(m, R, ns, j, 0)); for (int i = 0; i < nr; i++) f.push_back({ onBall(m, R, ns, j, lat(i)), onBall(m, R, ns, j + 1, lat(i)), onBall(m, R, ns, j + 1, lat(i + 1)), onBall(m, R, ns, j, lat(i + 1)) }); } f.push_back(under); r.push_back(facedBrush(f, m + V3(0, 0, R.z * .3), t, sc)); return; }
        const V3 I = R - V3(th, th, th); for (int i = 0; i < nr; i++) for (int j = 0; j < ns; j++) { std::vector<V3> p; for (V3 s : { R, I }) for (int e = 0; e < 2; e++) for (int d = 0; d < 2; d++) p.push_back(onBall(m, s, ns, j + d, lat(i + e))); addHull(p, t, sc, r); }
    }
    if (k == SH_TUBE) {
        const int ax = pickOf(argS(q, "axis", "z"), { "x", "y", "z" }, "axis"), u = (ax + 1) % 3, v = (ax + 2) % 3; const double arc = argD(q, "arc", 360, 5, 360), from = argD(q, "from", 0, -360, 360), th = argD(q, "thickness", 16, .5), small_ = std::min(h[u], h[v]); const int n = (int)argD(q, "sides", std::max(3., ceil(16 * arc / 360)), arc >= 360 ? 3 : 1, 64); if (th >= small_ - .5) aiFail("A tube %g thick has no hole. Use a cylinder", th); const double g = small_ * arc / 180 * DPI / n > 12 ? 1 : 0, off = arc >= 360 ? DPI / n : 0;
        auto at = [&](int i, double in, int s) { const double y = (from + arc * (arc >= 360 ? i % n : i) / n) * DPI / 180 + off; V3 p; p[u] = snapTo(c[u] + (h[u] - in) * cos(y), g); p[v] = snapTo(c[v] + (h[v] - in) * sin(y), g); p[ax] = s ? b[ax] : a[ax]; return p; }; V3 up; up[ax] = 1; double run = 0;
        for (int i = 0; i < n; i++) { std::vector<V3> p; for (int s = 0; s < 2; s++) for (V3 w : { at(i, 0, s), at(i + 1, 0, s), at(i + 1, th, s), at(i, th, s) }) p.push_back(w); if (addHull(p, t, sc, r)) runTex(r.back(), at(i, 0, 0), at(i + 1, 0, 0), run, up, sc); run += len(at(i + 1, 0, 0) - at(i, 0, 0)); }
    }
}
