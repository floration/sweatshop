#pragma once
// The picture behind the main menu: a look down a throat of flesh that never ends. It is a row of rings of meat, each one a layer
// of its own: they come closer and pass, they squeeze one after the other, and each shifts with the mouse by as much as it is near.
// On them: eyes deep between folds that blink and follow the mouse, mouths that open, and threads of slime.
// Three planes of value: the rings right in front are nearly black, those in the middle have the light (from the upper left), the far
// ones sink into one dull glow. Only the reds and bones of SPIDER_PAL, dithered, with stains and grit on everything. Made 24 times a second at most and kept in between.
static u32 g_tunnel[W * H]; static float g_tunMX = 0, g_tunMY = 0; static double g_tunAt = -9;
struct TRing { int id; float z, cx, cy, fog, hz, lo, hi, rad[258], fa[3], fs[3], fo[3], sx[3], sl[3]; int ft[3]; u32 fh[3]; };
static inline float th01(u32 h) { return (h & 0xFFFF) / 65535.f; }
static float tunN1(float x, int K, u32 seed) { int i = (int)floorf(x); float f = x - i; f = f * f * (3 - 2 * f); int a = ((i % K) + K) % K, b = (a + 1) % K; return lerpf(th01(hash2(a, (int)seed)), th01(hash2(b, (int)seed)), f); }
static float tunN2(float x, float y, int K, u32 seed) { int j = (int)floorf(y); float g = y - j; g = g * g * (3 - 2 * g); return lerpf(tunN1(x, K, seed + j * 131), tunN1(x, K, seed + (j + 1) * 131), g); }
enum { TF_NONE, TF_EYE, TF_MOUTH, TF_FACE };
static void makeTunnel(float time, float mx, float my) {
    const float DZ = .23f, ZN = .2f, ZF = 3.4f, R0 = 112, WIDE = 1.25f, flow = time * .045f;
    static TRing ring[20]; int n = 0;
    for (int i = (int)ceilf((ZN + flow) / DZ); n < 20; i++) {
        const float z = i * DZ - flow; if (z > ZF) break; TRing& r = ring[n++]; r.id = i; r.z = z;
        const float b = z - .3f, sq = 1 + .06f * sinf(time * 1.1f - i * .85f) + .03f * sinf(time * 2.3f + i * 1.7f);
        r.cx = W / 2 - mx * 5.5f / z + sinf(time * .13f + z * .7f) * 10 * b; r.cy = H / 2 - my * 4 / z + cosf(time * .1f + z * .9f) * 7 * b;
        // three planes of value: what is right in front is nearly black, the middle has all the light, and far away everything sinks into one dull red
        const float near_ = sat((z - .2f) / .8f), far_ = smooth01(1.0f, ZF, z); r.fog = lerpf(.15f, 1.f, powf(near_, 1.5f)) * (1 - .35f * far_); r.hz = far_ * .82f;
        for (int a = 0; a < 258; a++) { float t = (a & 255) / 256.f; r.rad[a] = R0 / z * sq * (.82f + .32f * tunN1(t * 5, 5, i * 7 + 1) + .12f * tunN1(t * 13, 13, i * 7 + 2) + .04f * sinf(t * TAU * 3 + time * .8f + i)); }
        r.lo = 1e9f; r.hi = 0; for (float v : r.rad) { r.lo = tmin(r.lo, v); r.hi = tmax(r.hi, v); }
        for (int j = 0; j < 3; j++) {
            u32 h = hash2(i, 40 + j); r.fh[j] = h; int k = h % 7; r.ft[j] = k < 2 ? TF_EYE : k < 3 ? TF_MOUTH : TF_NONE;   // no faces any more: three holes in a bump looked like a mask stuck on
            r.fa[j] = j * TAU / 3 + th01(h >> 8) * 1.5f; r.fs[j] = (r.ft[j] == TF_EYE ? .15f : .2f) + .09f * th01(h >> 13);
            const float ph = time * (.35f + .3f * th01(h >> 5)) + th01(h >> 3) * 9;
            if (r.ft[j] == TF_EYE) { float bl = ph * .4f - floorf(ph * .4f); r.fo[j] = bl < .04f ? .08f : bl < .08f ? .45f : (h >> 20 & 3) == 0 ? .4f : .85f; }
            else r.fo[j] = .5f + .5f * sinf(ph * 1.6f) * (.6f + .4f * sinf(ph * .37f));
            u32 g = hash2(i, 60 + j); r.sx[j] = th01(g) * 1.5f - .75f; r.sl[j] = (g >> 16 & 3) ? .2f + .75f * th01(g >> 7) : 0;
        }
    }
    const float beat = powf(.5f + .5f * sinf(time * 4.4f), 6) + .5f * powf(.5f + .5f * sinf(time * 4.4f - .9f), 6);
    const float HAZE = .30f + .10f * beat;   // what the far end glows in
    const float ex = W / 2 - mx * 1.2f + sinf(time * .13f + 2.6f) * 30, ey = H / 2 - my + cosf(time * .1f + 3.3f) * 21;
    float lid = time * .17f - floorf(time * .17f); lid = lid < .02f ? .1f : lid < .05f ? .5f : lid > .8f ? tmax(.12f, 1 - (lid - .8f) * 9) : 1;
    par(H / 20, [&](int part) { for (int y = part * 20; y < part * 20 + 20; y++) for (int x = 0; x < W; x++) {
        float v = -1; int bone = 0;
        for (int k = 0; k < n && v < 0; k++) {
            const TRing& q = ring[k]; const float dx = (x + .5f - q.cx) / WIDE, dy = y + .5f - q.cy, r = sqrtf(dx * dx + dy * dy); float ang = 0, R = q.hi;
            if (r >= q.lo) { ang = atan2f(dy, dx); if (ang < 0) ang += TAU; const float fa = ang / TAU * 256; const int ia = (int)fa; R = lerpf(q.rad[ia], q.rad[ia + 1], fa - ia); }
            if (r < R) {   // through its opening: only a thread of slime can be in the way
                const float px = dx / q.hi, py = dy / q.hi;
                if (fabsf(px) < .85f) for (int j = 0; j < 3; j++) {
                    if (q.sl[j] <= 0) continue; const float top = -sqrtf(tmax(0.f, 1 - q.sx[j] * q.sx[j])), pr = (py - top) / q.sl[j]; if (pr < -.2f || pr > 1.08f) continue;
                    const float x0 = q.sx[j] + sinf(time * .7f + q.id * 1.3f + j * 2) * .035f * sat(pr) + sinf(pr * 5 + time + j) * .012f, w = tmax(.9f / q.hi, .011f) * (1 + 2.2f * (1 - sat(pr)) * (1 - sat(pr))), d = fabsf(px - x0);
                    const float drop = sqrtf((px - x0) * (px - x0) + (py - top - q.sl[j]) * (py - top - q.sl[j]));
                    if ((pr <= 1 && d < w) || drop < w * 2.6f) { v = lerpf((px < x0 ? .5f : .26f) * q.fog, HAZE, q.hz); break; }
                }
                continue;
            }
            const float t = sat((r / R - 1) * tmax(q.z - DZ, q.z * .45f) / DZ), a01 = ang / TAU;
            // the wall is a bundle of wet cords that run into the depth, in folds that go around
            const float fold = tunN2(a01 * 9, t * 2.5f + q.id * 1.7f, 9, q.id * 13 + 5), fine = tunN2(a01 * 31, t * 5 + 3, 31, q.id * 13 + 6);
            const int NT = 104 + (q.id * 7 & 3) * 12; const float fx = a01 * NT + fold * 2.6f + fine * .9f; const int fi = (int)floorf(fx); const float ff = fx - fi;
            const float girth = th01(hash2(((fi % NT) + NT) % NT, q.id * 3 + 1)), tube = powf(tmax(0.f, sinf(PI * ff)), .45f + girth), rib = tunN1(t * (7 + girth * 9) + girth * 40 + fold * 3, 64, (u32)fi * 2654435761u + q.id) * 2.6f - 1.3f;
            const float tex = tube;
            // the light comes from the upper left: a lip is only bright on that side, on the other it is a dark edge. Each ring lies in the shadow of the one before it
            const float side = .5f + .5f * cosf(ang - 4.07f); float b = t < .05f ? .3f + .75f * side : lerpf(.72f, .06f, powf((t - .05f) / .95f, .6f)); b *= .62f + .5f * side;
            b *= (.74f + .3f * rib) * (.3f + .7f * tube) * (.7f + .55f * girth); if (tube > .93f && rib > .45f && t < .7f) b += .2f; if (ff < .08f || ff > .92f) b *= .4f;
            // dirt: big stains, and grit that sits on the flesh and moves with it
            b *= .5f + .8f * tunN2(a01 * 6 + q.id, t * 1.6f + q.id * .37f, 6, q.id * 13 + 11); { const u32 g = hash2((int)(a01 * NT * 3) + q.id * 977, (int)(t * 46)); if ((g & 7) == 0) b *= .45f; else if ((g & 15) == 1) b = b * 1.3f + .03f; }
            const float vein = fabsf(tunN2(a01 * 17, t * 2.6f + 7, 17, q.id * 13 + 9) - .5f); if (vein < .022f && t > .08f) b = b * .3f; else if (vein < .05f && t > .08f) b = b * 1.25f + .05f;
            { const float gx = a01 * NT * .33f + fold, gy = t * 7 + fine * 2; const int cx = (int)floorf(gx), cy = (int)floorf(gy); const u32 h = hash2(cx + q.id * 31, cy); if ((h & 15) < 2) { const float ox = gx - cx - .3f - .4f * th01(h >> 4), oy = gy - cy - .3f - .4f * th01(h >> 12), d = sqrtf(ox * ox + oy * oy * .6f); if (d < .17f) b *= .12f; else if (d < .27f) b = b * 1.35f + .08f; } }
            const bool mid = q.fog > .6f && q.hz < .25f;   // only there anything glistens
            if (tube > .97f && rib > .88f && t < .45f && mid && side > .5f && ((x * 7 + y * 13) & 7) == 0) bone = 2;
            for (int j = 0; j < 3; j++) {
                if (q.ft[j] == TF_NONE) continue; const float u = wrapAngle(ang - q.fa[j]) / q.fs[j], w = (t - .5f) / .4f; if (fabsf(u) > 1.4f || fabsf(w) > 1.3f) continue; const float o = q.fo[j];
                if (q.ft[j] == TF_EYE) {
                    const float e = 1 - u * u; if (e <= 0) continue; const float half = o * e * .8f;
                    // an eye deep between two folds: bloodshot and dull, the upper fold throws its shadow on it, and the folds are the cords themselves
                    if (fabsf(w) < half) { const float du = u - tclamp(mx * .3f, -.3f, .3f), dw = w - tclamp(my * .25f, -.25f, .25f), p = sqrtf(du * du + dw * dw), shut = sat((w + half) / tmax(.05f, half * .9f)), red = tunN2(u * 9 + 30, w * 9 + 30, 64, q.fh[j]);
                        b = p < .17f ? 0 : p < .23f ? .10f : p < .5f ? (.30f + .30f * tunN1(atan2f(dw, du) * 3 + 20, 19, q.fh[j])) * (.55f + .45f * sat((p - .23f) * 6)) : .16f + .16f * tex + (red > .62f ? -.1f : .06f); b *= .35f + .65f * shut; if (p < .4f && du < -.2f && dw < -.2f && p > .33f && mid && ((x + y) & 1)) bone = 2; }
                    else if (fabsf(w) < half + .22f) b = w < 0 ? b * 1.2f + .05f : b * .55f; else if (fabsf(w) < half + .34f) b *= w < 0 ? .5f : .8f;
                } else if (q.ft[j] == TF_MOUTH) {
                    // a maw: long thin teeth of different lengths all around, dirty ones
                    const float ry = .35f + .75f * o, p = sqrtf(u * u / .2f + w * w / (ry * ry));
                    if (p < 1) { float sa = atan2f(w / ry, u / .45f) / TAU * 19; const int ti = (int)floorf(sa); float saw = fabsf(sa - ti - .5f) * 2; const float len = (.25f + .6f * th01(hash2(ti, (int)q.fh[j]))) * tmin(1.f, o * 2.5f); if (saw < .7f && p > 1 - len * (1 - saw / .7f)) { const float root = sat((1 - p) / tmax(.05f, len)), dirty = th01(hash2(ti * 7 + (int)(root * 5), (int)q.fh[j] + 3)); b = (.34f + .4f * root) * (1 - .5f * saw) * (.6f + .5f * dirty); } else b = p < .55f ? 0 : .05f; }
                    else if (p < 1.25f) b = b * (.7f + .6f * side) + .03f; else if (p < 1.45f) b *= .55f;
                } else {
                    // a face that pushes through from behind: the cords stretch over brow, cheeks and an open jaw, nothing is outlined
                    const float p = sqrtf(u * u * 1.7f + w * w); if (p > 1.1f) continue; const float k = sat((1.1f - p) * 2.2f), hu = fabsf(u) - .3f, hv = w + .2f - hu * .6f, sock = sqrtf(hu * hu * 1.3f + hv * hv * 3.2f), my2 = .2f + .26f * o, mo = sqrtf(u * u / .032f + (w - .46f) * (w - .46f) / (my2 * my2));
                    float f = b * .4f + .44f * (1 - p * p) + .16f * (.3f - fabsf(w + .42f)) + (fabsf(hu) < .2f && w > .02f && w < .3f ? .1f : 0);
                    if (sock < .2f) f *= .1f + .5f * sat(hv * 4 + .5f); else if (sock < .3f && hv < 0) f += .22f; if (mo < 1) f *= .08f; else if (mo < 1.35f) f += .12f;
                    if (fabsf(u) < .05f && w > -.2f && w < .12f) f += .12f; if (fabsf(hu + .02f) < .1f && w > .34f && w < .8f) f *= .6f;
                    b = lerpf(b, f, k);
                }
            }
            v = lerpf(tmin(1.f, tmax(0.f, b) * 1.75f) * q.fog, HAZE, q.hz); if (!mid) bone = 0;
        }
        u32 c;
        if (v < 0) {   // the end of it: something looks back
            const float dx = x + .5f - ex, dy = y + .5f - ey, d = sqrtf(dx * dx + dy * dy), open = lid * 11 * sqrtf(tmax(0.f, 1 - dx * dx / 324));
            v = .16f + .3f * beat; v *= tmax(0.f, 1 - d / 64); v *= v * 2.2f;
            if (fabsf(dx) < 18 && fabsf(dy) < open) { const float px = dx - mx * 4, py = dy - my * 3, p = sqrtf(px * px + py * py); v = p > 9.5f ? .2f : fabsf(px) < 2.4f * (1 - py * py / 80) ? 0 : .55f + .4f * tunN1(atan2f(py, px) * 4 + 30, 25, 77) + .2f * beat; }
            else if (fabsf(dx) < 19 && fabsf(dy) < open + 1.5f) v = .34f;
        }
        if (bone) c = SPIDER_PAL[bone]; else c = ramp(SPIDER_PAL + 3, 9, tmin(v, .999f), x, y, 1.25f);
        g_tunnel[y * W + x] = c;
    } });
}
// into the picture; in: the mouse, each way from -1 to 1
static void drawTunnel(double time, float mx, float my) {
    if (fabs(time - g_tunAt) >= 1 / 24.) { const float k = g_tunAt < 0 ? 1 : .18f; g_tunMX += (mx - g_tunMX) * k; g_tunMY += (my - g_tunMY) * k; g_tunAt = time; makeTunnel((float)time, g_tunMX, g_tunMY); }
    memcpy(FB, g_tunnel, sizeof g_tunnel);
}
