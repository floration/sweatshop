// drape.h - chains on headwear: slung from shape to shape, in swags or as a fringe under the band, long ones at the temples, or over the head.
// Every chain starts and ends in a ball that is soldered to the metal, and whatever hangs from one hangs on a wire of its own. Included by crown.h.
#pragma once

static int drapeStyle() { return DRAPE[clampi(JW.slink, 0, NDRAPE - 1)]; }
static float drapeSize(float total) {   // half the width of the links. Where there are very many of them they are made simpler, and at last a little larger
    static const float GAP[NCHAIN] = { 2.44f, 0, 1.62f, 0, 1.62f, 2.2f, 1.55f, 5.0f, .66f, 0, 1.0f, 1.45f, 2.5f, 1.32f, 2.36f, 0, 4.7f, 2.05f, 1.85f }, COST[NCHAIN] = { 300, 0, 200, 0, 300, 300, 650, 650, 200, 0, 250, 300, 370, 300, 0, 0, 1500, 560, 300 };
    const int c = drapeStyle(); float s = .045f * JW.sthick; const float many = GAP[c] > 0 ? total * COST[c] / (GAP[c] * s) : 0; g_tiny = many > 160000; if (many > 450000) s *= tmin(1.8f, many / 450000); return s;
}
static float drapeLow(float x) {   // where the lower edge of the band is at x in the flat drawing
    const float e = JW.bw * .08f; if (JW.strap != HW_DIADEM) return -crownLip(JW, x); const float up = bandRise(JW, x / CROWN_R), k = lerpf(1, .60f, smooth(.7f, 1, clampf(fabsf(x) / CROWN_R / bandSpan(JW), 0, 1))); return -e + e * (1 - k) / (1 + up / (2 * e));
}
static vec3 drapePt(float x, float d) {   // d below the band at x, hanging straight down. From a headband it lies on the head instead, toward the forehead
    if (JW.strap == HW_HEADBAND) { const float a = x / CROWN_R, R = HEAD_R + .12f, f = asinf(clampf(crownPt(V2(x, drapeLow(x))).z / R, -1, 1)) + d / R; return V(sinf(a) * cosf(f) * R, HEAD_Y + cosf(a) * cosf(f) * R, sinf(f) * R); }
    const float y = drapeLow(x) - d; return crownPt(V2(x, y), -y * CROWN_LEAN + .10f);
}
static vec3 drapeOut(vec3 v) { return JW.strap == HW_HEADBAND ? norm(v - V(0, HEAD_Y, 0)) : norm(V(v.x, 0, v.z)); }

struct Drape {   // the work of hanging them
    CrownWork& C; MB& B; const int style; float s, rb;   // rb: the balls at the ends
    Drape(CrownWork& c, float total) : C(c), B(c.B), style(drapeStyle()), s(drapeSize(total)), rb(tmax(.050f, s * 1.25f)) { B.at(xid()); B.use(C.metal); }
    ~Drape() { g_tiny = false; B.at(xid()); B.use(C.metal); }
    void ball(vec3 p, float k = 1) { B.at(xid()); B.sphere(p, rb * k, g_tiny ? 10 : 14); }
    void run(const std::vector<vec3>& way, const FaceAt& face) { const bool was = g_coarse; g_coarse = true; chainOn(way, style, face, s); g_coarse = was; B.at(xid()); }
    vec3 hook(float x) { const vec3 p = drapePt(x, .05f); B.at(xid()); B.rod(crownPt(V2(x, drapeLow(x) + .05f)), p, .03f, .03f, 8); ball(p); return p; }   // on the lower edge of the band
    void fall(vec3 p, vec3 out, vec3 dn, float r) {   // what hangs from a ball at p
        if (!JW.sfall) return; dn = norm(dn - out * dot(dn, out)); X3 f; f.z = out; f.y = dn * -1.f; f.x = cross(f.y, f.z); const float gap = rb + .06f; auto wireTo = [&](vec3 q) { B.at(xid()); B.rod(p, q, .020f, .020f, 8); };
        switch (JW.sfall) {
        case 1: f.p = p + dn * (gap + r * 1.2f) + out * .02f; if (smallRound(f, r, true)) wireTo(g_sat.f.pt(V(0, g_sat.reach(PI / 2) + .10f * g_sat.m(), 0))); break;
        case 2: f.p = p + dn * (gap + r * 2.0f) + out * .03f; C.jewelAt(5, C.jewel(), V2(0, 0), r * 1.15f, r * 1.8f, PI / 2, 0, 0, &f); if (C.sits) wireTo(C.last.f.pt(V(0, C.last.rim(PI / 2) * .97f, C.last.hg * .8f))); break;
        case 3: case 4: { const vec3 c = p + dn * (gap + r); wireTo(c - dn * (r * .5f)); C.ball(c, r, JW.sfall == 3, 16); break; }
        case 5: { f.p = p + dn * (gap + r * 1.6f); C.starry(V2(0, 0), r * 1.2f, r * 1.7f, r * .42f, r * .40f, 0, &f); wireTo(f.p); break; }
        default: { const float R = r * 1.55f; f.p = p + dn * (gap + R); const X3 g = { f.x, f.z, f.y * -1.f, f.p }; B.at(g); B.cyl(R, -.022f, .022f, 24, .010f); B.torus(V(0, .020f, 0), V(0, 1, 0), R * .80f, .012f, 24); wireTo(f.pt(V(0, R * .7f, 0))); break; } }
        B.at(xid()); B.use(C.metal);
    }
};
static float drapeSpan() { return JW.strap == HW_HEADBAND ? .95f * CROWN_R : bandSpan(JW) * CROWN_R * .93f; }   // how far out on each side an open band can carry chains

static void drapeSwags(CrownWork& C, int rows) {   // from hook to hook under the band
    const float half = C.closed ? PI * CROWN_R : drapeSpan(), wide = 2 * half; int n = tmax(3, (int)(wide / 2.45f + .5f)); n = C.closed ? (n + 1) & ~1 : n | 1; const float w = wide / n; Drape D(C, wide * rows * 1.12f); const int N = C.closed ? n : n + 1;
    std::vector<vec3> at(N); std::vector<char> there(N, 0); auto X = [&](int i) { return C.closed ? (i - n / 2 + .5f) * w : i * w - half; }; auto open = [&](int i) { return JW.strap != HW_DROP || (fabsf(wrapAngle(X(i) / CROWN_R)) * CROWN_R > 3.05f && fabsf(wrapAngle(X(i + 1) / CROWN_R)) * CROWN_R > 3.05f); };   // a circlet's drop has chains of its own in front
    for (int i = 0; i < n; i++) if (open(i)) there[i] = there[(i + 1) % N] = 1; for (int i = 0; i < N; i++) if (there[i]) at[i] = D.hook(X(i)); rowOf(n);
    for (int i = 0; i < n; i++) { if (!open(i)) continue; for (int k = 0; k < rows; k++) { const float deep = slungRow(JW, k); std::vector<vec3> way; for (int e = 0; e <= 20; e++) { const float u = e / 20.f; way.push_back(drapePt(X(i) + w * u, .05f + deep * 4 * u * (1 - u))); } D.run(way, drapeOut); if (k + 1 == rows && JW.sfall) { const vec3 m = way[10]; D.ball(m); g_row.i = i; D.fall(m, drapeOut(m), drapePt(X(i) + w * .5f, deep + .15f) - m, .125f); } } }
}
static void drapeFringe(CrownWork& C) {   // one strand beside the other, long and short
    const float half = C.closed ? PI * CROWN_R : drapeSpan(); int n = (int)(2 * half / .52f); n = C.closed ? n & ~1 : n | 1; const float w = C.closed ? 2 * half / n : 2 * half / (n - 1); Drape D(C, n * JW.slen); rowOf(n);
    for (int i = 0; i < n; i++) { const float x = (i - n / 2) * w; if (JW.strap == HW_DROP && fabsf(x) < 3.05f) continue; const float L = JW.slen * ((i - n / 2) & 1 ? .75f : 1.2f); D.hook(x); std::vector<vec3> way; for (int e = 0; e <= 12; e++) way.push_back(drapePt(x, .05f + L * e / 12)); D.run(way, drapeOut); const vec3 p = way.back(); D.ball(p); g_row.i = i; D.fall(p, drapeOut(p), p - way[10], .11f); }
}
static void drapeTemples(CrownWork& C) {   // long strands beside the face
    const float a = C.closed ? 1.05f : JW.strap == HW_DIADEM ? 1.10f : 1.02f; const int n = JW.strap == HW_HEADBAND ? 4 : 5; Drape D(C, 2 * n * 2.8f * JW.slen); rowOf(n * 2); const float R = HEAD_R + .12f;
    for (int side = -1; side <= 1; side += 2) {
        if (JW.strap == HW_HEADBAND) {   // the band itself runs down there, so they fan out from one ball
            const vec3 h = D.hook(side * 1.30f * CROWN_R); const float az = atan2f(h.x, h.z); for (int k = 0; k < n; k++) { const float L = tmin(h.y - .85f, JW.slen * (2.0f - .22f * k)); std::vector<vec3> way(1, h); for (int e = 1; e <= 16; e++) { const float t = e / 16.f, y = h.y - L * t, r = y > HEAD_Y ? sqrtf(R * R - (y - HEAD_Y) * (y - HEAD_Y)) : R, b = az - side * k * .088f * smooth(0, .6f, t); way.push_back(V(sinf(b) * r, y, cosf(b) * r)); } D.run(way, drapeOut); const vec3 p = way.back(); D.ball(p); g_row.i = (side > 0) * n + k; D.fall(p, norm(V(p.x, 0, p.z)), V(0, -1, 0), .125f); } continue; }
        for (int k = 0; k < n; k++) { const float x = side * a * CROWN_R + (k - n / 2) * .46f, L = JW.slen * (3.0f - .30f * abs(k - n / 2)); D.hook(x); std::vector<vec3> way; for (int e = 0; e <= 16; e++) way.push_back(drapePt(x, .05f + L * e / 16)); D.run(way, drapeOut); const vec3 p = way.back(); D.ball(p); g_row.i = (side > 0) * n + k; D.fall(p, drapeOut(p), V(0, -1, 0), .125f); } }
}
static void drapeOver(CrownWork& C) {   // over the head to a disc on top of it. On a headband: down to a disc on the forehead
    MB& B = C.B; rowOf(2); if (JW.strap == HW_HEADBAND) {
        const float dm = 3.1f * JW.slen, x1 = .86f * CROWN_R; Drape D(C, 2 * x1 * 1.2f + dm); const vec3 m = drapePt(0, dm), out = drapeOut(m); for (int k = -1; k <= 1; k++) { D.hook(k * x1); std::vector<vec3> way; for (int e = 0; e <= 28; e++) { const float t = e / 28.f; way.push_back(drapePt(k * x1 * (1 - t), lerpf(.05f, dm, t) + (k ? .85f * sinf(t * PI) * (1 - t * .5f) : 0.f))); } D.run(way, drapeOut); }
        X3 f; f.z = out; f.x = V(1, 0, 0); f.y = cross(f.z, f.x); f.p = m; const X3 g = { f.x, f.z, f.y * -1.f, f.p }; B.at(g); B.cyl(.34f, -.05f, .05f, 36, .02f); B.torus(V(0, .045f, 0), V(0, 1, 0), .29f, .022f, 36); f.p = m + out * (.03f + cupDeep(.19f)); smallRound(f, .19f, true); B.at(xid()); const vec3 dn = f.y * -1.f, p = m + dn * .36f; D.ball(p); D.fall(p, out, dn, .15f); return; }
    const float up = crownY(JW) - CROWN_Y, e = JW.bw * .08f; const int n = C.closed ? 6 : 5; Drape D(C, n * 6.8f); const float side = bandSpan(JW) * .93f; const vec3 top = V(0, 3.60f + up, 0); static const vec2 DOME[3] = { { 5.67f, 2.28f }, { 4.65f, 2.945f }, { 2.63f, 3.445f } };
    for (int i = 0; i < n; i++) { const float a = C.closed ? i * TAU / 6 : (i - 2) * side * .5f, x = a * CROWN_R, rise = bandRise(JW, wrapAngle(a)), q = tmin(crownLip(JW, x) - .05f, (.30f - rise * .5f) / (1 + rise / (2 * e))); const vec3 d = V(sinf(a), 0, cosf(a)), h = crownPt(V2(x, q), -.09f - D.rb * .3f); B.at(xid()); B.rod(crownPt(V2(x, q), -.05f), h, .03f, .03f, 8); D.ball(h); /* on the inside of the band */
        std::vector<vec3> way(1, h); vec3 was = h; for (int k = 0; k < 4; k++) { const vec3 to = k < 3 ? d * DOME[k].x + V(0, DOME[k].y + up, 0) : d * .34f + top; for (int j = 1; j <= 6; j++) way.push_back(mix(was, to, j / 6.f)); was = to; } D.run(way, [up](vec3 v) { return norm(norm(V(v.x, 0, v.z)) + V(0, 1, 0) * (4.f * smooth(1.9f, 3.3f, v.y - up))); }); }
    B.at(xid()); const X3 g = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1), top }; B.at(g); B.cyl(.46f, -.05f, .05f, 40, .02f); B.torus(V(0, .045f, 0), V(0, 1, 0), .39f, .026f, 40); X3 f; f.z = V(0, 1, 0); f.x = V(1, 0, 0); f.y = cross(f.z, f.x); f.p = top + V(0, .03f + cupDeep(.24f), 0); smallRound(f, .24f, true); B.at(xid());
}
static void drapeBetween(CrownWork& C, int rows) {   // from the top of one shape to the next. The shapes are all different, so each hook looks for metal near the top of its own, away from the stones. Comes before finish(), which then leaves the hooks free
    struct Hook { float x; vec3 a, u, t, p, q; float top = 0, cost = .8f, y = 0; bool used = false; }; std::vector<Hook> H; const float step = crownStep(JW); const int lo = crownFirst(JW), hi = lo + C.M, every = tmax(1, (int)ceilf(1.15f / step)); Drape D(C, C.M * step * rows * 1.12f); const float rb = D.rb, high = crownReach(JW) + .4f;
    for (int i = lo; i < hi; i++) if (i % every == 0 && !(crownPart(JW, i) & PT_GONE)) { Hook h; h.x = i * step; const vec3 p1 = C.pt(V2(h.x, 1)); h.u = norm(C.pt(V2(h.x, 2)) - p1); h.a = p1 - h.u; H.push_back(h); } if (H.size() < 2) return;
    auto metal = [&](auto f) { for (const CrownWire& w : C.wires) for (size_t i = 0; i < w.p.size(); i++) f(w.p[i] + w.n[i] * (lerpf(w.r0, w.r1, i / (w.p.size() - 1.f)) * .7f), w.n[i]); std::vector<std::pair<size_t, size_t>> skip = g_notMetal; std::sort(skip.begin(), skip.end()); size_t s = 0; for (size_t t = 0; t < JB.v.size(); t++) { while (s < skip.size() && t >= skip[s].second) s++; if (s < skip.size() && t >= skip[s].first) { t = skip[s].second - 1; continue; } const Vtx& v = JB.v[t]; f(V(v.x, v.y, v.z), V(v.n[0], v.n[1], v.n[2]) * (1 / 32767.f)); } };
    const float near2 = tmax(.16f, step * .40f); metal([&](vec3 p, vec3) { for (Hook& h : H) { const vec3 d = p - h.a; const float t = dot(d, h.u); if (t > h.top && t < high && len(d - h.u * t) < near2) h.top = t; } });
    struct Round { vec3 p; float r; }; std::vector<Round> stones, bigs; for (auto& q : JB.sm) { const LabStone& L = JB.pr[q.kind].L; stones.push_back({ q.x.p + q.x.dir(V(L.mid.x, L.mid.y, 0)) * q.s, q.s * JB.pr[q.kind].R }); } if (C.bigR > 0) bigs.push_back({ C.pt(C.big, .1f), C.bigR }); for (int i = 0; i < JB.nbig; i++) { const BigStone& b = JB.big[i]; bigs.push_back({ b.x.p, b.s * (b.side >= 0 ? JB.pr[b.side].L.w : LB.st.w) + .14f }); } stones.insert(stones.end(), bigs.begin(), bigs.end());
    const FaceAt face = [](vec3 v) { return JW.strap == HW_HEADBAND ? crownOut(atan2f(v.x, v.y - HEAD_Y), 9) : norm(V(v.x, 0, v.z)); }; std::vector<std::vector<Round>> by(H.size()); for (size_t i = 0; i < H.size(); i++) { Hook& h = H[i]; h.t = h.a + h.u * (h.top - clampf(h.top * .16f, .12f, .40f)) + face(h.a + h.u * h.top) * .05f; for (auto& r : stones) if (len(r.p - h.t) < r.r + 1.1f) by[i].push_back(r); }
    metal([&](vec3 p, vec3 n) { for (size_t i = 0; i < H.size(); i++) { Hook& h = H[i]; const vec3 e = p - h.t; float c = dot(e, e); if (c >= h.cost * h.cost) continue; c = sqrtf(c); if (dot(n, face(p)) < .2f) c += .35f; if (c >= h.cost) continue; const vec3 q = p + n * (rb * .45f); for (auto& r : by[i]) { c += 3 * tmax(0.f, r.r + rb * .8f - len(q - r.p)); if (c >= h.cost) break; } if (c < h.cost) { h.cost = c; h.p = q; } } });
    for (size_t i = H.size(); i-- > 0;) { Hook& h = H[i]; if (h.top < .3f || h.cost >= .8f) { H.erase(H.begin() + i); continue; } h.y = dot(h.p - h.a, h.u); h.q = h.p - C.pt(V2(h.x, h.y)); } const int n = (int)H.size(); if (n < 2) return; rowOf(n);
    for (int i = 0; i + (C.closed ? 0 : 1) < n; i++) { Hook& h = H[i], & g = H[(i + 1) % n]; const float x1 = g.x + (i + 1 == n ? TAU * CROWN_R : 0.f), gap = x1 - h.x; if (gap > 10.5f || gap < .35f || (n == 2 && i)) continue; bool any = false; for (int k = 0; k < rows; k++) { const float sag = tmin(gap * (k ? .38f : .20f) * JW.slen, tmax(.05f, tmin(h.y, g.y) * .8f)); std::vector<vec3> way; bool free = true; for (int e = 0; e <= 20; e++) { const float u = e / 20.f; way.push_back(C.pt(V2(lerpf(h.x, x1, u), lerpf(h.y, g.y, u) - sag * 4 * u * (1 - u)), .13f * smooth(0, .10f, u) * smooth(1, .90f, u)) + mix(h.q, g.q, u)); /* well in front of any plate */ for (auto& r : bigs) free &= len(way.back() - r.p) > r.r + D.s; } if (!free) continue; /* not across the big stone */ D.run(way, face); any = true; if (k + 1 == rows && JW.sfall) { const float r = clampf(gap * .055f, .06f, .125f); const vec3 dn = norm(h.u * -.5f - g.u * .5f); auto clear = [&](int e) { const vec3 m = way[e], c = m + dn * (rb + .06f + r * 1.5f); for (auto& q : stones) if (len(m - q.p) < q.r + rb + .01f || len(c - q.p) < q.r + r * 1.5f) return false; return true; }; const bool two = !clear(10) && clear(6) && clear(14); /* rather one on each side than one in front of a jewel */ for (int e = two ? 6 : 10; e <= (two ? 14 : 10); e += 8) { D.ball(way[e]); g_row.i = i; D.fall(way[e], face(way[e]), dn, r); } } } if (any) h.used = g.used = true; }
    for (Hook& h : H) if (h.used) { D.ball(h.p); C.kept.push_back({ h.p, rb }); }
}
static void drapeBand(CrownWork& C) { switch (JW.slung) { case SL_UNDER: drapeSwags(C, 1); break; case SL_THREE: drapeSwags(C, 3); break; case SL_FRINGE: drapeFringe(C); break; case SL_TEMPLES: drapeTemples(C); break; case SL_OVER: drapeOver(C); break; default: break; } }
