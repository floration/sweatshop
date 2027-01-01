// bgtile2.h - tile patterns that came later. Included inside struct Bt in bgtile.h; says no when the layout is one of the first ones.
bool late(float x, float y, float X, float Y, int i, int j, float px, float py, BtP& o) const {
    const float u = x - .5f, v_ = y - .5f, d = sqrtf(u * u + v_ * v_), an = atan2f(v_, u); o = BtP();
    auto set = [&](bool in, int id, int p) { o.v = in ? 1.f : 0.f; o.id = in ? id : 0; o.p = in ? p : 0; return true; };
    if (k == BK_SHAPES && L >= 14) switch (L) {
        case 14: { const float R = .24f + .2f * fabsf(cosf(an * 4 + cel(i, j, 3) * 6)); if (d < .1f * (.6f + .4f * w)) return set(true, 2, 1); return set(d < R * (.8f + .2f * w), 3 + (int)(fractf(an / TAU + .5f) * 8), cel(i, j) < .3f ? 2 : 0); }
        case 15: { const float q_ = fabsf(u) + fabsf(v_) * .55f; const bool in = q_ < .27f; if (in) return set(true, u < 0 ? 1 : 2, u < 0 ? 0 : 1); const float cx = .5f - fabsf(u), cy = .5f - fabsf(v_); return set(cx + cy * .55f < .1f * w, 3, 2); }
        case 16: { const int id = (x > y ? 1 : 0) + (x > 1 - y ? 2 : 0); const float in = std::max(fabsf(u), fabsf(v_)); if (in < .2f) return set(true, 9, 1); o.v = id == 0 ? .5f : id == 1 ? 1.f : id == 2 ? .2f : .75f; o.id = 1 + id; o.p = (i + j) & 1 ? 2 : 0; return true; }
        case 17: { if ((i + j) & 1) { const float e = hypotf(u - .11f, v_ + .03f); return set(d < .32f && e > .26f, 1, 1); } const float ray = .2f + .2f * btTri(an / TAU * 10); if (d < .17f) return set(true, 1, 0); return set(d > .21f && d < ray, 2, 2); }
        default: { const float lid = .25f * cosf(clampv(u * 1.06f, -.5f, .5f) * TAU / 2); if (fabsf(v_) > lid) { const float lash = fabsf(fractf(x * 9) - .5f); return set(v_ < -lid && v_ > -lid - .1f && lash < .16f * w, 4, 0); } if (d < .07f) return set(false, 0, 0); if (d < .17f) return set(true, 2, 1); return set(fabsf(v_) < lid - .035f, 1, 0); }
    }
    if (k == BK_MAZE && L >= 8) {   // waves of one length in all directions, which is how a brain coral looks; they fit the tile because they all go round it a whole number of times
        const int dirs = L == 8 ? 14 : 8; float s = 0; for (int e = 0; e < dirs; e++) { const float a = (e + .6f * hashf(e, 1, sd)) / dirs * TAU / 2, f = 1.15f + .2f * hashf(e, 2, sd); const int fx = (int)roundf(cosf(a) * f * nx), fy = (int)roundf(sinf(a) * f * ny); s += cosf(TAU * (fx * X / nx + fy * Y / ny + hashf(e, 3, sd))); }
        if (L == 8) { o.v = sat(.5f + s * .9f + (w - 1) * .6f); o.id = o.v > .5f; return true; }
        const float b = fabsf(s) / sqrtf((float)dirs); o.v = sat((.34f * w - b) * 9); o.id = o.v > .5f; o.p = o.v > .5f && s > 0 ? 1 : 0; return true;
    }
    if (k == BK_WEAVE && L >= 7) { const float t_ = .13f * w, a = fractf(x + y), b = fractf(x - y); const float da = fabsf(a - .5f), db = fabsf(b - .5f); const bool A = da < t_, B = db < t_, over = ((int)floorf(x + y) + (int)floorf(x - y + 8)) & 1; if (A && (!B || over)) return set(true, 1, 0); if (B && (!A || !over)) return set(true, 2, 1); return set(false, 0, 0); }
    if (k == BK_CHECKS && L >= 8) {
        if (L == 8) { const bool a = (x < .5f) != (y < .5f); const float fx = fractf(x * 2), fy = fractf(y * 2); const float e = std::max(fabsf(fx - .5f), fabsf(fy - .5f)); const bool in = e < .27f && e > .13f * (2 - w); return set(a != in, a ? 1 : 2, in ? 1 : 0); }
        const float bx = x + .09f * sinf(TAU * y), by = y + .09f * sinf(TAU * x); const bool a = (fractf(bx) < .5f) != (fractf(by) < .5f); return set(a, 1, 0);
    }
    if (k == BK_TECH && L >= 8) {
        if (L == 8) { const int a = (int)(x * 8), b = (int)(y * 8), n = nx * 8, m = ny * 8; const int A = imod(i * 8 + a, n), B = imod(j * 8 + b, m); const float den = pfbm(i + (a + .5f) / 8, j + (b + .5f) / 8, nx, ny, sd * 3 + 4, 3); const float z = hashf(A, B, sd); const bool in = z < den * 1.5f - .28f; const float gx = fractf(x * 8), gy = fractf(y * 8); return set(in && gx < .84f && gy < .84f, 1, z < .12f ? 1 : z < .2f ? 2 : 0); }
        const int a = (int)(x * 16), b = (int)(y * 16), row = b / 4, col = a / 4; if (b % 4 == 3) return set(false, 0, 0); const float z = hashf(imod(i, nx) * 4 + col, imod(j, ny) * 4 + row, sd); const bool dot = a % 4 != 3 && hashf(imod(i, nx) * 16 + a, imod(j, ny) * 16 + b, sd + 3) < .68f; return set(z > .25f && dot, 1, hashf(row + imod(j, ny) * 4, 4, sd) < .3f ? 1 : 0);
    }
    (void)px; (void)py; return false;
}
