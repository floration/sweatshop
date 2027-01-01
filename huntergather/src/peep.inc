// peep.inc - included inside struct Game: the peephole. When something tall stands between the camera and the player, a bubbly hole
// with a white rim pops open in it (the one crabfox cuts into its clouds). Here: is the player covered, and how big is the hole. shaders\peep.glsl has its outline
float peepK = 0, peepV = 0, peepR = 0, peepAt = 0; bool peepOn = false;      // how far open (a spring, so it pops a little too far), its speed, the full radius in meters at the player, when it was last looked at
static constexpr float PEEP_R = 1.12f, PEEP_Y = 0.80f;      // PEEP_Y: how high above the feet its middle is, the same number as in shaders\peep.glsl and lens.glsl
// how far along the way from a to b the first triangle of a model is, 0 to 1, or 2 when there is none
float firstHit(const DrawCmd& c, vec3 a, vec3 b) const {
    const Model& m = P->models[c.model]; auto back = [&](vec3 p) { p = p - c.m.t; return V(dot(p, c.m.x) / dot(c.m.x, c.m.x), dot(p, c.m.y) / dot(c.m.y, c.m.y), dot(p, c.m.z) / dot(c.m.z, c.m.z)); };
    const vec3 o = back(a), d = back(b) - o; float best = 2, t0 = 0, t1 = 1; const float *po = &o.x, *pd = &d.x;
    for (int k = 0; k < 3; k++) { if (fabsf(pd[k]) < 1e-7f) { if (po[k] < m.lo[k] || po[k] > m.hi[k]) return 2; continue; } float u = (m.lo[k] - po[k]) / pd[k], v = (m.hi[k] - po[k]) / pd[k]; if (u > v) { const float s = u; u = v; v = s; } t0 = tmax(t0, u); t1 = tmin(t1, v); }
    if (t0 > t1) return 2;
    for (u32 i = 0; i + 2 < m.in; i += 3) {
        const Vtx &A = P->v[m.vo + P->idx[m.io + i]], &B = P->v[m.vo + P->idx[m.io + i + 1]], &C = P->v[m.vo + P->idx[m.io + i + 2]]; const vec3 p0 = V(A.x, A.y, A.z), e1 = V(B.x, B.y, B.z) - p0, e2 = V(C.x, C.y, C.z) - p0, h = cross(d, e2); const float det = dot(e1, h); if (fabsf(det) < 1e-12f) continue;
        const vec3 s = o - p0; const float u = dot(s, h) / det; if (u < 0 || u > 1) continue; const vec3 q = cross(s, e1); const float v = dot(d, q) / det; if (v < 0 || u + v > 1) continue; const float t = dot(e2, q) / det; if (t > 0 && t < best) best = t;
    }
    return best;
}
void peephole(FrameDesc& f) {
    f.peep = 0; if (menu == M_TITLE || act == A_PHOTO || act == A_SAUCER || menu == M_CLEAN || menu == M_CASE || workMenu()) { peepOn = false; peepK = peepV = 0; peepAt = time; return; }
    // five points on the player: covered when two of them are out of sight, in the open again when none is
    static const float AT[5][2] = { { 0, 1.35f }, { 0, 0.85f }, { -0.24f, 0.95f }, { 0.24f, 0.95f }, { 0, 0.35f } }; float hit[5] = { 2, 2, 2, 2, 2 };
    for (DrawCmd& c : f.draws) {
        if (c.model >= SKIN0 || c.fade > 99 || c.fade < 0.5f || fmodf(c.fade, 2) < 0.5f) continue; const Model& m = P->models[c.model]; if (!strncmp(m.name, "cwl", 3)) continue; /* see leafCover() */ const float R = m.r * len(c.m.x); if (R < 0.5f) continue;
        // the camera sits in the leaves of this one: in the dense forest that happens all the time, so all that stays of it is the shadow
        if (!inside && !freeCam && ((c.fade > 3.5f && c.fade < 35.5f) || !strncmp(m.name, "pine", 4))) { const vec3 e = (camP - mPt(c.m, V(m.c[0], m.c[1], m.c[2]))) * (1 / len(c.m.x)); if (hypotf(e.x, e.z) < 0.42f * (m.hi[0] - m.lo[0]) + 0.7f && e.y < m.hi[1] - m.c[1] + 0.3f && e.y > m.lo[1] - m.c[1]) { c.unseen = true; continue; } }
        const vec3 a = pos + V(0, PEEP_Y, 0) - camP, q = mPt(c.m, V(m.c[0], m.c[1], m.c[2])) - camP; const float k = clampf(dot(q, a) / dot(a, a), 0, 1); if (len(q - a * k) > R + 0.7f) continue;
        for (int i = 0; i < 5; i++) hit[i] = tmin(hit[i], firstHit(c, camP, pos + fr * AT[i][0] + V(0, AT[i][1], 0)));
    }
    { float u = 1; const int c = leafCover(u); if (c >= (peepOn ? 2 : 4)) hit[0] = hit[1] = tmin(hit[0], u); } int n = 0; float close = 1; for (float h : hit) if (h < 0.99f) { n++; close = tmin(close, h); } if (n >= 2) peepOn = true; if (!n) peepOn = false;
    const bool wall = inWing(); const float full = peepOn ? clampf((wall ? 0.95f : 0.5f) / tmax(close, 0.05f), PEEP_R, wall ? 5.0f : 3.2f) : peepR;      // something right in front of the camera needs a bigger hole. A wall of the museum fills the whole picture, so there it opens until nothing of it is left
    float dt = time - peepAt; peepAt = time; if (freeCam || dt < 0 || dt > 0.5f) { peepK = peepOn; peepV = 0; peepR = full; } else {
        peepR = peepK < 0.05f ? full : damp(peepR, full, 6, dt); for (dt = tmin(dt, 0.1f); dt > 0; dt -= 1 / 120.0f) { const float s = tmin(dt, 1 / 120.0f); peepV += ((peepOn ? 1.0f : 0.0f) - peepK) * 260 * s; peepV *= expf(-17 * s); peepK += peepV * s; } if (!peepOn && peepK < 0.02f) peepK = peepV = 0; }
    f.peep = peepR * tmax(0.0f, peepK);
}
