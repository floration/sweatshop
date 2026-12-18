// zphoto.h - zombie texture sheets made the way late-90s PS1 survival horror made theirs: from photographs. There are no
// photos here, so each surface is built as a photo would see it - an albedo (skin with pores, blotches, veins and stubble;
// fabric with weave, grime and wear; wet and dried blood) over a relief (brow, sunken sockets, nose, lips, cheekbones,
// finger cylinders, knuckles, cloth folds, pockets, buttons) - then lit once by a soft key light from above, with cavity
// darkening and a wet specular, exactly the baked-in light those sheets carry. It is rendered at 3x and averaged down, then
// median-cut to the 8-bit CLUT. No pixel art: every edge is soft; the low-fi look comes from the resolution, the 256
// colours, affine mapping, dithering and the filters, not from the texture.
// Included from actor.h after the ARect / ZA_* / ZK_* definitions.
#pragma once

namespace zp {
static inline float g2(float dx, float dy, float rx, float ry) { return expf(-(dx * dx) / (rx * rx) - (dy * dy) / (ry * ry)); }
static inline float sat(float x) { return clampf(x, 0, 1); }
static inline float band(float x, float a, float b, float s) { return smooth(a - s, a + s, x) * (1 - smooth(b - s, b + s, x)); }   // 1 between a and b, soft edges
}

struct ZPhoto {
    static const int S = 3, W = 256 * S, H = 128 * S;
    struct Px { vec3 c; float h, s; };   // albedo, height (atlas pixels), wet/shine
    std::vector<vec3> alb; std::vector<float> ht, sp; std::vector<u8> rid; u32 sd; int nid = 0;
    explicit ZPhoto(u32 seed) : alb((size_t)W * H, V(.5f, .5f, .5f)), ht((size_t)W * H, 0), sp((size_t)W * H, 0), rid((size_t)W * H, 0), sd(seed) {}
    float N(float x, float y, float s, u32 k, int o = 4) const { return fbm(x * s, y * s, sd * 131 + k, o); }
    float Hs(int x, int y, u32 k) const { return hashf(x, y, sd * 977 + k); }
    // runs f(lx, ly, px) over every sub-pixel of a region (lx, ly in atlas pixels, region-local). fresh: a new surface,
    // which starts flat and is lit on its own (heights never leak across region borders)
    template <class F> void paint(ARect r, F f, bool fresh = false) {
        int id = fresh ? ++nid : 0;
        for (int y = r.y * S; y < (r.y + r.h) * S; y++) for (int x = r.x * S; x < (r.x + r.w) * S; x++) {
            size_t i = (size_t)y * W + x; Px p = { alb[i], fresh ? 0.0f : ht[i], fresh ? 0.0f : sp[i] };
            f((x + .5f) / S - r.x, (y + .5f) / S - r.y, p); alb[i] = p.c; ht[i] = p.h; sp[i] = p.s; if (fresh) rid[i] = (u8)id; }
    }

    // ---- materials ----
    // dead skin: grey-green with blotches, bruising, yellowing, faint veins and pores
    void skin(float x, float y, Px& p, vec3 base, u32 k, float bruise = 1) const {
        float lo = N(x, y, .06f, k), mid = N(x, y, .21f, k + 1, 3), fine = N(x, y, 1.2f, k + 2, 2);
        vec3 c = base * (.80f + .40f * lo + .14f * (mid - .5f));
        c = mix(c, c * V(1.16f, .90f, .88f), zp::sat((mid - .5f) * 3) * .45f);                        // raw, reddened patches
        c = mix(c, V(.62f, .58f, .36f) * (.7f + .4f * lo), zp::sat((lo - .62f) * 4) * .35f);           // yellowed
        float b = N(x, y, .085f, k + 3); c = mix(c, V(.30f, .22f, .30f) * (.8f + .4f * mid), zp::sat((b - .58f) * 5) * .55f * bruise);   // livid bruises
        float v = fabsf(N(x, y, .13f, k + 4, 3) - .47f), w = 1 - smooth(.004f, .02f, v); c = mix(c, V(.28f, .30f, .42f), w * .38f);       // veins under the skin
        p.c = c; p.h += (fine - .5f) * .28f + w * .1f; p.s = .10f;
    }
    // cloth: woven, folded (ridged noise stretched along ang), grimy, worn pale on the high spots
    void cloth(float x, float y, Px& p, vec3 base, u32 k, float fold = 1, float ang = 1.5708f, float dirt = 1) const {
        float ca = cosf(ang), sa = sinf(ang), u = x * ca + y * sa, v = -x * sa + y * ca, wv = N(x, y, .045f, k + 9) * 5;
        float r = N(u * .028f + wv * .06f, v * .1f + wv * .2f, 1, k, 2), ridge = 1 - fabsf(r * 2 - 1);
        float soft = N(x, y, .045f, k + 1, 2);
        p.h += fold * (3.2f * ridge * ridge * ridge + 2.0f * soft) + (N(x, y, 1.4f, k + 2, 2) - .5f) * .08f;
        vec3 c = base * (.84f + .26f * N(x, y, .05f, k + 3) + .06f * (N(x, y, .9f, k + 4, 2) - .5f));
        float g = N(x, y, .07f, k + 5); c = c * (1 - zp::sat((g - .52f) * 3) * .38f * dirt);              // grime
        c = mix(c, c * V(.86f, .80f, .70f), zp::sat((N(x, y, .2f, k + 6, 2) - .6f) * 4) * .5f * dirt);    // brown stains
        c = mix(c, base * 1.12f, zp::sat((ridge - .8f) * 4) * .25f);                                      // worn on the creases
        p.c = c; p.s = .04f;
    }
    // blood: soaked patches, runs down from them, a few droplets; fresh = wet and bright, old = dark and crusted
    void blood(float x, float y, Px& p, float amt, u32 k, float rh) const {
        if (amt <= 0) return;
        float b = N(x, y, .09f, k) + .25f * N(x, y, .45f, k + 1, 2) - .12f, th = 1 - amt * .55f, cov = smooth(th, th + .07f, b);
        int cell = (int)floorf(x / 5.5f); float hc = Hs(cell, 7, k + 2), cx = (cell + .25f + .5f * Hs(cell, 8, k + 2)) * 5.5f;
        if (hc < amt * .45f) { float y0 = Hs(cell, 9, k + 2) * rh * .5f, len = 4 + Hs(cell, 10, k + 2) * rh * .4f, t = (y - y0) / len, wob = (N(cell * 7.0f, y, .25f, k + 11, 2) - .5f) * 1.6f;
            float w0 = .7f + Hs(cell, 11, k + 2) * .8f;
            if (t > 0 && t < 1) { float w = w0 * (1 - t * .55f); cov = tmax(cov, (1 - smooth(w * .5f, w, fabsf(x - cx - wob))) * (1 - t * .3f)); }
            float dd = hypotf(x - cx - wob, (y - y0 - len) * 1.1f); cov = tmax(cov, 1 - smooth(w0 * .45f, w0 * .8f, dd)); }
        int gx = (int)floorf(x / 4), gy = (int)floorf(y / 4);
        if (Hs(gx, gy, k + 3) < amt * .1f) { float dx = (gx + Hs(gx, gy, k + 4)) * 3 - x, dy = (gy + Hs(gx, gy, k + 5)) * 3 - y, r = .3f + Hs(gx, gy, k + 6) * .7f; cov = tmax(cov, 1 - smooth(r * .6f, r, hypotf(dx, dy))); }
        if (cov <= 0) return;
        float dry = N(x, y, .3f, k + 7, 2); vec3 bc = mix(V(.50f, .045f, .035f), V(.16f, .025f, .02f), zp::sat(dry * 1.5f - .25f));
        p.c = mix(p.c, bc, cov * .93f); p.s = lerpf(p.s, .6f * (1 - dry), cov); p.h += cov * .06f;
    }
    // an open wound: a crater of raw flesh, a dark core, a swollen yellowish rim, a bruised halo
    void wound(float x, float y, Px& p, float cx, float cy, float rx, float ry, u32 k) const {
        float d = sqrtf(((x - cx) / rx) * ((x - cx) / rx) + ((y - cy) / ry) * ((y - cy) / ry)) + (N(x, y, .7f, k, 2) - .5f) * .35f;
        if (d > 1.7f) return;
        if (d < 1.7f) p.c = mix(p.c, V(.36f, .09f, .09f), zp::sat((1.7f - d) / .7f) * .55f);
        p.h += .7f * expf(-((d - 1) / .2f) * ((d - 1) / .2f));
        p.c = mix(p.c, V(.60f, .48f, .28f), expf(-((d - 1.02f) / .12f) * ((d - 1.02f) / .12f)) * .5f);
        if (d < 1) { float f = N(x, y, 1.0f, k + 1, 2); vec3 raw = mix(V(.80f, .20f, .14f), V(.24f, .02f, .02f), zp::sat(1.1f - d + (f - .5f)));
            if (f > .62f) raw = mix(raw, V(.88f, .45f, .36f), (f - .62f) * 3);
            float e = smooth(1, .85f, d); p.c = mix(p.c, raw, e); p.h -= 1.4f * (1 - d * d) + (f - .5f) * .5f; p.s = lerpf(p.s, .8f, e); }
    }
    // a soft dark stitched seam at each region edge
    void seam(float x, float y, Px& p, ARect r, float k = .3f) const { float e = tmin(tmin(x, r.w - x), tmin(y, r.h - y)); p.c = p.c * (1 - k * (1 - smooth(0, 1.3f, e))); p.h -= .4f * (1 - smooth(0, 1.2f, e)); }

    // ---- light it like a photograph and bring it down to the atlas ----
    std::vector<vec3> finish() const {
        std::vector<float> tmp((size_t)W * H), bl((size_t)W * H); const int R = 4 * S;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; float s = 0; int n = 0;
            for (int d = -R; d <= R; d++) { int xx = x + d; if (xx < 0 || xx >= W) continue; size_t j = (size_t)y * W + xx; if (rid[j] != rid[i]) continue; s += ht[j]; n++; } tmp[i] = s / n; }
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x; float s = 0; int n = 0;
            for (int d = -R; d <= R; d++) { int yy = y + d; if (yy < 0 || yy >= H) continue; size_t j = (size_t)yy * W + x; if (rid[j] != rid[i]) continue; s += tmp[j]; n++; } bl[i] = s / n; }
        vec3 L = norm(V(-.32f, .62f, .72f)), Hh = norm(L + V(0, 0, 1));
        std::vector<vec3> hi((size_t)W * H);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { size_t i = (size_t)y * W + x;
            auto hAt = [&](int xx, int yy) { xx = tclamp(xx, 0, W - 1); yy = tclamp(yy, 0, H - 1); size_t j = (size_t)yy * W + xx; return rid[j] == rid[i] ? ht[j] : ht[i]; };
            float dx = (hAt(x + 1, y) - hAt(x - 1, y)) * .5f * S, dy = (hAt(x, y + 1) - hAt(x, y - 1)) * .5f * S;
            vec3 n = norm(V(-dx, dy, 1)); float dif = tmax(0.0f, dot(n, L)), cav = bl[i] - ht[i];
            float ao = clampf(1 - cav * .2f, .3f, 1.12f), spec = sp[i] * powf(tmax(0.0f, dot(n, Hh)), 26);
            hi[i] = alb[i] * ((.48f + .66f * dif) * ao) + V(1, .96f, .9f) * (spec * .6f); }
        std::vector<vec3> out(256 * 128);
        for (int y = 0; y < 128; y++) for (int x = 0; x < 256; x++) { vec3 s = V(0, 0, 0); for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) s += hi[(size_t)(y * S + j) * W + x * S + i];
            float gr = 1 + (hashf(x, y, sd + 5) - .5f) * .04f; out[(size_t)y * 256 + x] = s * (gr / (S * S)); }
        return out;
    }

    // ---- the zombie ----
    void zombie(int kind) {
        vec3 skinC, shirt, pants, shoe, hair; bool bald = false;
        switch (kind) {
        case ZK_GUARD:   skinC = V(.58f, .60f, .52f); shirt = V(.56f, .62f, .74f); pants = V(.20f, .22f, .29f); shoe = V(.06f, .06f, .07f); hair = V(.66f, .58f, .40f); break;
        case ZK_CLERK:   skinC = V(.63f, .63f, .64f); shirt = V(.80f, .77f, .70f); pants = V(.42f, .31f, .23f); shoe = V(.15f, .10f, .07f); hair = V(.18f, .13f, .10f); break;
        case ZK_DRIFTER: skinC = V(.66f, .62f, .52f); shirt = V(.30f, .34f, .18f); pants = V(.19f, .13f, .11f); shoe = V(.09f, .07f, .06f); hair = skinC; bald = true; break;
        default:         skinC = V(.56f, .57f, .51f); shirt = V(.30f, .40f, .42f); pants = V(.30f, .40f, .42f); shoe = V(.08f, .10f, .08f); hair = V(.50f, .50f, .48f); break;
        }
        headSheet(kind, skinC, hair, bald);
        hands(kind, skinC);
        body(kind, skinC, shirt, pants, shoe);
    }

    void headSheet(int kind, vec3 skinC, vec3 hair, bool bald) {
        float mw = kind == ZK_DRIFTER ? 8.5f : 6.5f, my = 45.5f, mo = kind == ZK_DRIFTER ? 2.1f : 1.4f;   // mouth half-width, centre, half-opening
        paint(ZA_HEAD, [&](float x, float y, Px& p) {
            float fx = x - 64, ax = fabsf(fx), sg = fx < 0 ? -1.0f : 1.0f, ex = ax - 9, ey = y - 27.2f;
            skin(x, y, p, skinC, 40);
            float h = 0;
            // ---- relief ----
            h += 1.1f * zp::g2(fx, y - 14, 17, 8);                                   // forehead
            h += 1.3f * zp::g2(ax - 8, y - 21.6f, 7.5f, 1.9f);                       // brow ridge
            h -= 2.3f * zp::g2(ex, ey, 5.4f, 3.7f);                                  // sunken sockets
            h += 1.1f * zp::g2(ex, ey, 3.0f, 1.7f);                                  // the eyeballs
            float nt = zp::sat((y - 23) / 13);
            h += (1.0f + 2.0f * nt) * zp::g2(fx, 0, 1.5f + nt * 1.4f, 1) * zp::band(y, 23, 36.5f, 1.5f);   // nose bridge, widening
            h += 1.6f * zp::g2(fx, y - 35.2f, 2.7f, 2.1f) + .9f * zp::g2(ax - 3.3f, y - 36.3f, 1.8f, 1.4f);  // tip, wings
            h -= 1.3f * zp::g2(ax - 2.0f, y - 37.7f, .95f, .6f);                     // nostrils
            h += 1.0f * zp::g2(ax - 13, y - 31, 5, 3.4f);                            // cheekbones
            h -= (kind == ZK_DRIFTER ? 1.8f : 1.1f) * zp::g2(ax - 12.5f, y - 40.5f, 4.5f, 4.2f);   // hollow cheeks
            { float t = zp::sat((y - 36) / 9); h -= .8f * zp::g2(ax - (4.2f + t * 5.5f), 0, .9f, 1) * zp::band(y, 36.5f, 45, 1); }   // nasolabial folds
            float lipU = zp::g2(fx / mw, y - (my - mo - .9f), .78f, .95f), lipL = zp::g2(fx / mw, y - (my + mo + 1.0f), .72f, 1.2f);
            float mouth = (1 - smooth(.78f, 1.0f, ax / mw)) * (1 - smooth(mo * .6f, mo, fabsf(y - my)));
            h += .9f * lipU + 1.1f * lipL - 2.2f * mouth;
            h += 1.3f * zp::g2(fx, y - 51, 6, 2.8f);                                 // chin
            float jawY = 53.5f + ax * .05f; h -= 1.1f * smooth(jawY - 1.5f, jawY + 3.0f, y) * (1 - smooth(20, 28, ax));   // the jaw line over the neck
            h *= 1.6f;
            float erx = ax - 31.75f; h += 1.5f * zp::g2(erx, y - 30, 2.6f, 5.6f) - 1.0f * zp::g2(erx, y - 30.5f, 1.1f, 2.8f);   // ears
            h += (N(x, y, .3f, 41, 2) - .5f) * .4f * zp::sat((y - 8) / 10) * (1 - zp::sat((y - 20) / 4)) ;   // forehead lines
            p.h += h;
            // ---- colour ----
            vec3 c = p.c;
            c = c * (.86f + .14f * cosf(fx / 64 * PI));                               // baked roundness: the sides of the head fall away
            c = mix(c, c * V(.55f, .45f, .55f), zp::g2(ex, ey, 6.2f, 4.4f) * .85f);   // dark, livid sockets
            c = mix(c, c * V(.8f, .72f, .7f), zp::sat((y - 50) / 6) * (1 - smooth(18, 26, ax)) * .6f + zp::g2(ax - 12.5f, y - 41, 5, 4) * .3f);   // shadowed jaw, hollow cheeks
            c = mix(c, V(.58f, .22f, .22f), zp::g2(ex, ey, 4.6f, 2.8f) * (1 - zp::g2(ex, ey, 3.0f, 1.6f)) * .6f);   // sore red rims
            c = mix(c, c * V(1.15f, .92f, .9f), zp::g2(fx, y - 35.5f, 3.2f, 2.5f) * .5f + zp::g2(erx, y - 30, 2.6f, 5) * .4f);   // nose tip, ears flushed
            // stubble on the jaw, chin and upper lip
            if (!bald || kind == ZK_DRIFTER) { float st = zp::band(y, 38.5f, 54.5f, 1.5f) * (1 - smooth(20, 26, ax)) * (1 - lipU * .9f) * (1 - lipL * .9f) * (1 - mouth) * (1 - zp::g2(fx, y - 36, 4, 2.5f));
                if (st > 0 && Hs((int)(x * 3), (int)(y * 3), 42) > .5f) c = mix(c, c * V(.58f, .60f, .66f), st * (kind == ZK_CLERK ? .3f : .55f)); }
            // lips: dead, bluish
            c = mix(c, V(.38f, .20f, .24f), tmax(lipU, lipL) * .7f);
            // inside the mouth: dark, gums, teeth with gaps and a few gone
            if (mouth > 0) { vec3 in = V(.09f, .02f, .02f); float top = my - mo, bot = my + mo;
                int ti = (int)floorf((fx + mw) / 1.55f); float tf = (fx + mw) / 1.55f - ti; bool gone = Hs(ti, 0, 43 + (y > my)) < (kind == ZK_DRIFTER ? .3f : .15f);
                float tU = zp::band(y, top - .2f, top + 1.3f, .25f), tL = zp::band(y, bot - 1.1f, bot + .2f, .25f), gap = zp::sat(1 - fabsf(tf - .5f) * 2.4f);
                float teeth = (y < my ? tU : tL) * (gone ? 0 : smooth(.05f, .25f, gap)); vec3 tc = V(.80f, .72f, .52f) * (.8f + .3f * N(x, y, .8f, 44, 2));
                in = mix(in, V(.30f, .06f, .06f), zp::band(y, top - .6f, top + .1f, .2f) * .7f);   // gums
                c = mix(c, mix(in, tc, teeth), mouth); p.h += teeth * .5f; p.s = lerpf(p.s, .5f, mouth); }
            // eyes: wet, cloudy, bloodshot
            float er = hypotf(ex / 3.0f, (ey + .1f) / 1.3f);
            bool lost = kind == ZK_CLERK && fx < 0;
            if (!lost) { float in = 1 - smooth(.82f, 1.0f, er);
                if (in > 0) { float vein = 1 - smooth(.01f, .05f, fabsf(N(x * 1.5f, y * 1.5f, .5f, 45, 3) - .5f)); vec3 scl = mix(V(.74f, .70f, .56f), V(.66f, .20f, .18f), vein * .6f + zp::sat(er - .5f) * .3f);
                    float ir = hypotf(ex + sg * .4f, (ey + .1f) * 1.1f); vec3 iris = mix(V(.66f, .70f, .70f), V(.48f, .52f, .54f), 1 - smooth(.3f, 1.1f, ir));
                    vec3 e = mix(scl, iris, 1 - smooth(1.1f, 1.45f, ir)); c = mix(c, e, in); p.s = lerpf(p.s, 1.0f, in); }
                c = c * (1 - .5f * expf(-((er - 1) / .2f) * ((er - 1) / .2f)) * (ey < .4f ? 1.0f : .5f)); }   // lid lines, heavier above
            p.c = c;
            if (lost) wound(x, y, p, 55, 27.2f, 3.6f, 2.4f, 50);
            // blood out of the mouth, down the chin
            { int cell = (int)floorf((fx + mw) / 1.8f); if (fabsf(fx) < mw && Hs(cell, 0, 46) < .7f) { float cx = cell * 1.8f - mw + .9f + (Hs(cell, 1, 46) - .5f), len = 4 + Hs(cell, 2, 46) * 14, t = (y - my) / len, w = .75f * (1 - t * .6f);
                if (t > 0 && t < 1) { float cov = 1 - smooth(w * .5f, w, fabsf(fx - cx - sinf(y * .6f + cell) * .3f)); p.c = mix(p.c, mix(V(.46f, .04f, .03f), V(.22f, .03f, .02f), t), cov * .9f); p.s = lerpf(p.s, .6f, cov); } } }
            // hair, or a mottled bald scalp
            float hl = ax < 14 ? 11 : ax < 30 ? 11 + (ax - 14) * .8f : ax < 44 ? 23.8f : 23.8f + (ax - 44) * .9f;
            hl += (N(x, 0, .35f, 70, 3) - .5f) * 4;
            if (kind == ZK_CLERK) hl += ax < 20 ? 3 + 4 * N(x, 0, .5f, 71, 2) : 2;
            if (kind == ZK_JANITOR) { if (ax < 18) hl = 3 + ax * .3f; }
            if (bald) { if (y < hl + 2) { float s = N(x, y, .2f, 72); p.c = mix(p.c, V(.42f, .33f, .27f), zp::sat((s - .58f) * 4) * .55f); p.c = mix(p.c, p.c * V(.85f, .85f, .9f), zp::sat((N(x, y, .5f, 74, 2) - .55f) * 3) * .4f); } }
            else { float edge = hl + (N(x * 2, y, 1.5f, 73, 2) - .5f) * 2.2f, cov = 1 - smooth(edge - 1.4f, edge + .6f, y);
                if (cov > 0) { float sw = (N(x, y, .1f, 78, 2) - .5f) * 6, st = N((x + sw) * 1.3f, y * .3f, .9f, 75, 3), st2 = N((x + sw) * 3, y * .5f, .9f, 76, 2), cl = N(x, y, .18f, 79, 3);
                    vec3 hc = hair * (.35f + .55f * cl + .5f * st + .2f * (st2 - .5f)); hc = mix(hc, hair * .3f, zp::sat((N(x, y, .12f, 77) - .55f) * 3) * .5f);   // clumped, matted
                    p.c = mix(p.c, hc, cov); p.h += cov * (1.6f + st * .7f); p.s = lerpf(p.s, .22f, cov); } }
            // wounds of each kind
            if (kind == ZK_GUARD) { wound(x, y, p, 70, 15, 5, 4, 80); wound(x, y, p, 82, 37, 2.5f, 2, 81); }
            if (kind == ZK_CLERK) wound(x, y, p, 80, 41, 4, 1.6f, 82);
            if (kind == ZK_DRIFTER) { wound(x, y, p, 56, 12, 4, 3, 83); wound(x, y, p, 90, 24, 3, 5, 84); }
            if (kind == ZK_JANITOR) { wound(x, y, p, 40, 58, 6, 4, 85); wound(x, y, p, 96, 26, 2, 4, 86); }
            blood(x, y, p, kind == ZK_GUARD ? .25f : .15f, 87, 64);
        }, true);
    }

    void hands(int kind, vec3 skinC) {
        // the back of a hand: tendons fanning to the knuckles, four fingers (cylinders) with creases and filthy nails
        paint(ZA_HAND, [&](float x, float y, Px& p) {
            skin(x, y, p, skinC * V(.86f, .74f, .68f), 41, .6f); float h = 0; vec3 c = p.c;
            c = mix(c, V(.30f, .16f, .12f), zp::sat((N(x, y, .15f, 49) - .45f) * 2.5f) * .5f);   // grime worked into the skin
            float fw = 3.6f, near_ = 1e9f; int fi = 0; for (int f = 0; f < 4; f++) { float cx = 4.3f + f * 7.8f; if (fabsf(x - cx) < fabsf(near_)) { near_ = x - cx; fi = f; } }
            float fing = smooth(10.5f, 13.5f, y), cyl = sqrtf(zp::sat(1 - (near_ / fw) * (near_ / fw)));
            h += fing * (2.2f * cyl - 1.6f * (1 - smooth(.7f, 1.0f, cyl)) * 0);
            c = mix(c, c * .45f, fing * (1 - smooth(.0f, .35f, cyl)));                                   // the gaps between fingers
            h += 1.3f * zp::g2(near_, y - 12, 2.6f, 2.0f);                                               // knuckles
            h -= .5f * zp::g2(0, y - 21.5f, 1, .6f) * fing * cyl; c = c * (1 - .25f * zp::g2(0, y - 21.5f, 1, .5f) * fing);   // joint creases
            float tipY = 31.5f - (fi == 0 || fi == 3 ? 1.5f : 0); c = c * (1 - .45f * smooth(tipY - 1.5f, tipY, y));  // fingertips curl away
            float nail = zp::band(y, tipY - 4.6f, tipY - 1.5f, .4f) * (1 - smooth(fw * .5f, fw * .7f, fabsf(near_)));
            c = mix(c, mix(V(.44f, .38f, .30f), V(.20f, .10f, .07f), smooth(tipY - 3, tipY - 1.5f, y)), nail * .85f); h += nail * .4f; p.s = lerpf(p.s, .45f, nail);
            for (int f = 0; f < 4; f++) { float kx = 4.3f + f * 7.8f, t = zp::sat(y / 12), lx = 16 + (kx - 16) * t; h += .6f * expf(-((x - lx) / .9f) * ((x - lx) / .9f)) * (1 - fing) * (y < 12 ? 1.0f : 0.0f); }   // tendons
            p.c = c; p.h += h; blood(x, y, p, .8f, 43, 32);
        }, true);
        paint(ZA_SKIN, [&](float x, float y, Px& p) { skin(x, y, p, skinC, 42); }, true);
    }

    void body(int kind, vec3 skinC, vec3 shirt, vec3 pants, vec3 shoe) {
        float jdirt = kind == ZK_JANITOR ? 1.5f : 1;
        auto arm = [&](float x, float y, Px& p, ARect r) { skin(x, y, p, skinC, 44); p.h += 1.4f * zp::g2(x - r.w * .5f, y - r.h * .35f, r.w * .3f, r.h * .3f) - .8f * zp::g2(x - r.w * .5f, y - r.h * .8f, r.w * .5f, r.h * .2f); };   // muscle, the wrist narrowing
        // ---- chest front ----
        const ARect F = ZA_CHF;
        paint(F, [&](float x, float y, Px& p) {
            float cx = 32, dx = x - cx, ax = fabsf(dx);
            cloth(x, y, p, shirt, 100, 1, 1.25f + (dx < 0 ? .35f : -.35f), jdirt);   // folds hang in from the shoulders
            p.h += 1.2f * zp::g2(ax - 13, y - 24, 10, 8) ;                           // the chest
            // the throat in a V of collar
            float vw = 6.5f - y * .45f; if (kind != ZK_DRIFTER) { if (ax < vw + .5f) { Px q = p; skin(x, y, q, skinC * .9f, 45); float a = 1 - smooth(vw - .5f, vw + .5f, ax); p.c = mix(p.c, q.c, a); p.h = lerpf(p.h, -1.0f, a); }
                float col = zp::band(ax, vw, vw + 6.5f - y * .1f, .5f) * (1 - smooth(9, 12, y)); p.h += col * 1.3f; p.c = p.c * (1 - .35f * expf(-((ax - vw - 6.4f + y * .1f) / .7f) * ((ax - vw - 6.4f + y * .1f) / .7f)) * (1 - smooth(9, 12, y))); }
            if (kind == ZK_GUARD) {
                p.h += .8f * expf(-(dx / 1.2f) * (dx / 1.2f)) * (y > 9 ? 1.0f : 0.0f); p.c = p.c * (1 - .3f * expf(-((dx - 1.3f) / .5f) * ((dx - 1.3f) / .5f)) * (y > 9 ? 1.0f : 0.0f));   // button placket
                for (int b = 0; b < 6; b++) { float by = 14 + b * 9.0f, d = hypotf(dx, y - by); if (d < 1.4f) { p.c = mix(p.c, V(.78f, .78f, .80f), 1 - smooth(1.0f, 1.4f, d)); p.h += 1.0f * (1 - d * d / 2); p.s = .6f; } }
                for (int s = -1; s <= 1; s += 2) { float px = cx + s * 15, lx = x - px;   // pockets with buttoned flaps
                    float pk = zp::band(lx, -6.5f, 6.5f, .4f) * zp::band(y, 16.5f, 29, .4f), flap = zp::band(lx, -6.8f, 6.8f, .4f) * zp::band(y, 16, 20.5f, .35f);
                    p.h += pk * .6f + flap * .9f; p.c = p.c * (1 - .3f * (zp::band(y, 20.4f, 21.3f, .3f) * zp::band(lx, -6.8f, 6.8f, .4f)));
                    if (pk > 0) p.c = p.c * (1 - .25f * (1 - smooth(0, .8f, tmin(fabsf(fabsf(lx) - 6.5f), fabsf(y - 29)))));
                    float d = hypotf(lx, y - 19); if (d < 1.1f) { p.c = mix(p.c, V(.74f, .74f, .76f), 1 - smooth(.8f, 1.1f, d)); p.h += .7f; p.s = .6f; } }
                { float d = hypotf((dx - 15) / 3.2f, (y - 12.5f) / 3.6f); if (d < 1.0f) { float a = 1 - smooth(.85f, 1.0f, d);   // a brass badge: a ringed disc with an emblem
                    vec3 bc = mix(V(.86f, .70f, .30f), V(.45f, .30f, .10f), zp::sat(N(x, y, .9f, 47, 2) - .3f)); bc = mix(bc, V(.25f, .28f, .50f), (1 - smooth(.35f, .45f, d)) * .8f);
                    p.c = mix(p.c, bc, a); p.h += a * (1.2f - d * .6f); p.s = lerpf(p.s, .95f, a); } }
                { float nb = zp::band(dx, -21, -12, .3f) * zp::band(y, 12, 14.4f, .3f); p.c = mix(p.c, V(.80f, .80f, .76f), nb); p.h += nb * .5f; p.s = lerpf(p.s, .5f, nb); }   // name bar
                blood(x, y, p, .78f, 120, 64);
            }
            if (kind == ZK_CLERK) {
                float tw = 2.3f + (y - 6) * .055f;                                         // a silk tie with diagonal stripes
                if (y > 5) { float a = 1 - smooth(tw - .4f, tw + .3f, ax); if (a > 0) { float st = sinf((x + y) * 1.05f); vec3 tc = mix(V(.40f, .08f, .10f), V(.58f, .45f, .22f), smooth(.55f, .8f, st));
                    p.c = mix(p.c, tc * (.85f + .25f * N(x, y, .4f, 48)), a); p.h = lerpf(p.h, 1.0f + (1 - ax / tw) * .6f, a); p.s = lerpf(p.s, .35f, a); } }
                { float d = hypotf(dx / 3.2f, (y - 7) / 2.2f); float a = 1 - smooth(.8f, 1, d); p.c = mix(p.c, V(.36f, .07f, .09f), a); p.h += a * 1.3f; }   // knot
                { float lx = x - (cx + 15); float pk = zp::band(lx, -5.5f, 5.5f, .4f) * zp::band(y, 17, 29, .4f); p.h += pk * .4f; p.c = p.c * (1 - .25f * zp::band(y, 16.6f, 17.6f, .3f) * zp::band(lx, -5.5f, 5.5f, .4f));
                    float pen1 = zp::band(lx, -3, -2, .2f) * zp::band(y, 11.5f, 19, .3f), pen2 = zp::band(lx, .5f, 1.5f, .2f) * zp::band(y, 12, 19, .3f);   // two pens
                    p.c = mix(p.c, V(.12f, .16f, .45f), pen1); p.c = mix(p.c, V(.06f, .06f, .06f), pen2); p.h += (pen1 + pen2) * 1.0f; p.s = lerpf(p.s, .7f, pen1 + pen2); }
                wound(x, y, p, cx - 12, 34, 7, 5, 127); blood(x, y, p, .85f, 130, 64);
            }
            if (kind == ZK_DRIFTER) {   // an open army jacket over a rotted chest: the ribs and breastbone push through
                float edge = 15.5f - (y < 20 ? (20 - y) * .2f : 0) + (N(0, y, .3f, 141) - .5f) * 3;
                if (ax < edge + 1.5f) { Px q = p; skin(x, y, q, V(.50f, .40f, .34f), 142); vec3 c = q.c * V(.95f, .85f, .8f);
                    float rib = 0; for (int r = 0; r < 5; r++) { float ry = 20 + r * 5 + ax * ax * .03f; rib += .75f * expf(-((y - ry) / 1.3f) * ((y - ry) / 1.3f)) * smooth(1.5f, 3.0f, ax) * (1 - smooth(10, 12, ax)); }
                    float sternum = expf(-(dx / 1.3f) * (dx / 1.3f)) * zp::band(y, 17, 46, 1);
                    c = mix(c, V(.66f, .58f, .48f), zp::sat(rib + sternum) * .5f); c = mix(c, V(.30f, .06f, .05f), zp::sat(N(x, y, .2f, 143) - .45f) * 1.2f * (1 - rib));
                    float a = 1 - smooth(edge - .3f, edge + .3f, ax); p.c = mix(p.c, c, a); p.h = lerpf(p.h, -1.0f + 1.4f * (rib + sternum) + (q.h), a); p.s = lerpf(p.s, .45f, a);
                    float lip = expf(-((ax - edge - .6f) / .6f) * ((ax - edge - .6f) / .6f)); p.h += lip * 1.6f; }   // the jacket's thick edge
                blood(x, y, p, .55f, 150, 64);
            }
            if (kind == ZK_JANITOR) {
                if (y > 7) { float z = expf(-(dx / .9f) * (dx / .9f)); p.c = mix(p.c, V(.58f, .60f, .60f) * (.75f + .35f * (0.5f + .5f * sinf(y * 3.0f))), z * .9f); p.h += z * .6f; p.s = lerpf(p.s, .7f, z); p.h -= .4f * expf(-((ax - 1.8f) / .5f) * ((ax - 1.8f) / .5f)); }   // zip
                { float lx = x - (cx - 15); float pt = zp::band(lx, -7, 7, .4f) * zp::band(y, 14, 21, .4f); vec3 pc = V(.84f, .82f, .76f) * (.9f + .15f * N(x, y, .5f, 160));
                    float scrawl = 1 - smooth(.04f, .1f, fabsf(sinf(lx * 1.7f + sinf(lx * .6f) * 2) * 1.4f - (y - 17.5f))); pc = mix(pc, V(.15f, .15f, .32f), scrawl * zp::band(lx, -5.5f, 5.5f, .2f) * .9f);
                    p.c = mix(p.c, pc, pt); p.h += pt * .4f; }   // a name patch with a scrawled name
                { float lx = x - (cx + 14); float pk = zp::band(lx, -6, 6, .4f) * zp::band(y, 18, 28, .4f); p.h += pk * .5f; p.c = p.c * (1 - .25f * zp::band(y, 17.6f, 18.6f, .3f) * zp::band(lx, -6, 6, .4f)); }
                blood(x, y, p, .5f, 170, 64);
            }
            seam(x, y, p, F);
        }, true);
        // ---- chest back and sides ----
        paint(ZA_CHB, [&](float x, float y, Px& p) { if (kind == ZK_DRIFTER) cloth(x, y, p, shirt, 101, 1.2f, 1.6f, 1); else cloth(x, y, p, shirt, 101, 1, 1.5f, jdirt);
            p.h += .8f * zp::g2(fabsf(x - 32) - 12, y - 14, 9, 7);   // shoulder blades
            blood(x, y, p, kind == ZK_GUARD ? .3f : .22f, 121, 64); seam(x, y, p, ZA_CHB); }, true);
        paint(ZA_CHS, [&](float x, float y, Px& p) { cloth(x, y, p, shirt, 102, 1, 1.4f, jdirt); blood(x, y, p, .35f, 122, 64); seam(x, y, p, ZA_CHS); }, true);
        // ---- upper arms: sleeves (the guard's are short, with a shoulder patch) ----
        paint(ZA_SLV, [&](float x, float y, Px& p) { cloth(x, y, p, shirt, 110, 1.1f, 2.6f, jdirt);
            if (kind == ZK_GUARD) { float hem = 19; if (y > hem) { Px q = p; arm(x, y, q, ZA_SLV); float a = smooth(hem, hem + .6f, y); p.c = mix(p.c, q.c, a); p.h = lerpf(p.h, q.h - 1.2f, a); p.s = lerpf(p.s, q.s, a); }
                p.c = p.c * (1 - .35f * expf(-((y - hem - .3f) / .6f) * ((y - hem - .3f) / .6f))); p.h += 1.0f * zp::band(y, hem - 2.5f, hem, .4f);
                float d = hypotf((x - 16) / 5.5f, (y - 8) / 6.2f); if (d < 1) { float a = 1 - smooth(.88f, 1.0f, d); vec3 pc = mix(V(.14f, .16f, .32f), V(.80f, .64f, .25f), zp::band(d, .62f, .8f, .05f));   // a stitched shoulder patch
                    pc = mix(pc, V(.70f, .70f, .72f), (1 - smooth(.25f, .35f, d)) * .8f); p.c = mix(p.c, pc * (.85f + .25f * N(x, y, .8f, 111, 2)), a); p.h += a * .7f; } }
            blood(x, y, p, kind == ZK_CLERK ? .45f : .32f, 123, 32); seam(x, y, p, ZA_SLV); }, true);
        // ---- forearms ----
        paint(ZA_FARM, [&](float x, float y, Px& p) { arm(x, y, p, ZA_FARM);
            auto sleeve = [&](float y0, float y1, float roll) { if (y < y0 || y > y1 + .6f) return; Px q = p; cloth(x, y, q, shirt, 112, 1, 2.8f, jdirt); float a = zp::band(y, y0, y1, .3f);
                if (roll > 0) { q.h += 1.2f + .6f * sinf((y - y0) / (y1 - y0) * PI * roll); q.c = q.c * (.85f + .15f * sinf((y - y0) / (y1 - y0) * PI * roll)); }
                p.c = mix(p.c, q.c, a); p.h = lerpf(p.h, q.h, a); p.c = p.c * (1 - .35f * expf(-((y - y1 - .3f) / .6f) * ((y - y1 - .3f) / .6f))); };
            if (kind == ZK_CLERK) sleeve(0, 7, 2); if (kind == ZK_JANITOR) sleeve(0, 6, 2); if (kind == ZK_DRIFTER) sleeve(0, 25, 0);
            blood(x, y, p, kind == ZK_GUARD ? .6f : .45f, 124, 32); seam(x, y, p, ZA_FARM, .15f); }, true);
        // ---- belt and hips ----
        paint(ZA_PELV, [&](float x, float y, Px& p) { cloth(x, y, p, pants, 111, .8f, 1.6f, 1);
            if (kind == ZK_JANITOR) { Px q = p; cloth(x, y, q, shirt, 111, .8f, 1.6f, jdirt); p = q; }
            else { float bt = zp::band(y, 0, 7, .35f); if (bt > 0) { vec3 lc = V(.09f, .07f, .06f) * (.75f + .5f * N(x, y, .5f, 51)); lc = mix(lc, V(.25f, .20f, .16f), zp::sat(N(x * 3, y, 1, 52, 2) - .6f) * 2);   // cracked leather
                    p.c = mix(p.c, lc, bt); p.h += bt * 1.2f; p.s = lerpf(p.s, .3f, bt);
                    float bk = zp::band(x, 13.5f, 18.5f, .3f) * zp::band(y, 1, 6.2f, .3f), hole = zp::band(x, 14.6f, 17.4f, .3f) * zp::band(y, 2.2f, 5, .3f); vec3 m = V(.64f, .62f, .56f);   // buckle
                    p.c = mix(p.c, mix(m, lc, hole), bk); p.h += bk * (.8f - hole * .6f); p.s = lerpf(p.s, 1.0f, bk * (1 - hole)); }
                for (int l = 0; l < 3; l++) { float lx = 4 + l * 12.0f; float lp = zp::band(x, lx, lx + 1.6f, .2f) * zp::band(y, 0, 8, .3f); p.h += lp * .5f; } }   // belt loops
            blood(x, y, p, .25f, 136, 32); seam(x, y, p, ZA_PELV); }, true);
        // ---- legs ----
        paint(ZA_THIGH, [&](float x, float y, Px& p) { cloth(x, y, p, pants, 112, 1.1f, 1.45f, 1);
            p.h += 1.0f * expf(-((x - 16) / 1.6f) * ((x - 16) / 1.6f)) * (kind == ZK_DRIFTER ? .3f : 1.0f);   // the pressed crease
            p.h += .9f * sinf(y * .5f + N(x, y, .1f, 113) * 6) * (1 - smooth(4, 12, y));                  // bunching at the hip
            blood(x, y, p, kind == ZK_GUARD ? .25f : .3f, 125, 64); seam(x, y, p, ZA_THIGH); }, true);
        paint(ZA_SHIN, [&](float x, float y, Px& p) { cloth(x, y, p, pants, 113, 1.2f, 1.5f, 1.3f);
            p.h += 1.3f * sinf(y * .8f + N(x, y, .12f, 114) * 7) * (1 - smooth(3, 10, y));                   // folds behind the knee
            p.h += 1.0f * sinf(y * .9f + x * .2f + N(x, y, .1f, 115) * 5) * smooth(50, 58, y);                // the break at the ankle
            p.h += .8f * expf(-((x - 16) / 1.6f) * ((x - 16) / 1.6f)) * (kind == ZK_DRIFTER ? .3f : 1.0f);
            if (kind == ZK_JANITOR && y > 44) { float a = smooth(44, 45.5f, y); vec3 rc = V(.09f, .11f, .09f) * (.8f + .4f * N(x, y, .3f, 175)); p.c = mix(p.c, rc, a); p.h = lerpf(p.h, 1.5f + (N(x, y, .2f, 176) - .5f) * 1.5f, a); p.s = lerpf(p.s, .45f, a); }   // rubber boots
            if (kind == ZK_DRIFTER) { float rag = 57 + N(x, 0, .6f, 144, 2) * 6; if (y > rag) { Px q = p; skin(x, y, q, skinC * .7f, 145); p.c = mix(V(.05f, .04f, .04f), q.c, smooth(rag + .5f, rag + 2.5f, y)); p.h -= 1.0f; } }   // torn hems, bare ankles
            blood(x, y, p, kind == ZK_JANITOR ? .3f : .15f, 126, 64); seam(x, y, p, ZA_SHIN); }, true);
        // ---- shoes ----
        paint(ZA_SHOE, [&](float x, float y, Px& p) { p.c = shoe * (.8f + .4f * N(x, y, .2f, 114)); p.h = 1.5f * zp::g2(x - 16, y - 12, 13, 10) + (N(x, y, .8f, 115, 2) - .5f) * .2f;
            p.h -= .6f * expf(-((y - 9 - sinf(x * .4f)) / .8f) * ((y - 9 - sinf(x * .4f)) / .8f));   // a crease across the toes
            p.s = .55f;
            if (kind == ZK_GUARD || kind == ZK_CLERK) for (int l = 0; l < 4; l++) { float ly = 2 + l * 2.2f, d = fabsf(y - ly - (x - 16) * .1f); float a = (1 - smooth(.35f, .7f, d)) * zp::band(x, 11, 21, .3f); p.c = mix(p.c, V(.10f, .10f, .10f), a); p.h += a * .5f; }   // laces
            float sole = smooth(25.5f, 26.5f, y); p.c = mix(p.c, V(.05f, .045f, .04f), sole); p.h -= sole * 1.0f; p.s = lerpf(p.s, .1f, sole);
            p.c = p.c * (1 - .4f * zp::band(y, 25.3f, 26.2f, .3f)); }, true);
    }
};
