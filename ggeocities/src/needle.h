// needle.h - the shading of the tattoos: every colored piece bulges, throws a shadow on what lies under it, and is filled the way a parlor does it. Included inside struct Ink of tattoos.h.
#pragma once
    std::vector<u8> tn_, hg_;   // light from 0 to 255 and how high it stands, for every small dot of map_
    static void light(std::vector<u8>& tn, std::vector<u8>& hg, int W, int H, const std::vector<TtP>& P, float k) {   // k: small dots per unit, the picture is 100 wide
        const size_t N = (size_t)W * H; std::vector<float> h(N, 0), t(N, .8f); std::vector<u16> id(N, 0); int n = 0; M23 m; m.a = m.d = k; for (auto& q : P) { if (q.role == 9 || q.role == 0 || q.role == 6) continue; const Reg g = fillPath(q.p, m, W, H, 1, q.role != 5); if (!g.ok()) continue; n++; const float R = std::max(1.f, std::min(g.dmax, 8 * k)); for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) { const size_t a = (size_t)y * g.w + x; if (!g.m[a]) continue; const size_t o = (size_t)(y + g.y0) * W + x + g.x0; if (q.role == 5) { h[o] = 0; id[o] = 0; continue; } const float e = 1 - sat(g.d[a] / R); h[o] = R * sqrtf(std::max(0.f, 1 - e * e)); id[o] = (u16)n; } }
        boxBlur(h, W, H, std::max(1, (int)(k * .35f))); const int s = std::max(1, (int)(k * 1.3f)); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const size_t i_ = (size_t)y * W + x; if (!id[i_]) continue; const float gx = h[(size_t)y * W + std::max(0, x - 1)] - h[(size_t)y * W + std::min(W - 1, x + 1)], gy = h[(size_t)std::max(0, y - 1) * W + x] - h[(size_t)std::min(H - 1, y + 1) * W + x], l = 1 / sqrtf(gx * gx + gy * gy + 1.3f); float q = sat(.08f + .94f * sat((-gx * .5f - gy * .62f + .7f) * l)); for (int e = 1; e <= 2; e++) if (id[(size_t)std::max(0, y - s * e * 3 / 5) * W + std::max(0, x - s * e / 2)] > id[i_]) q *= .72f; t[i_] = q; }
        boxBlur(t, W, H, std::max(1, (int)(k * .18f))); tn.resize(N); hg.resize(N); for (size_t a = 0; a < N; a++) { tn[a] = (u8)(sat(t[a]) * 255); hg[a] = (u8)clampv(h[a] / k * 24, 0.f, 255.f); }
    }
    bool solid() const { const int k = r[R_KIND] - KD_TAT; return r[R_X1] == TK_BLACK && (k == 0 || k == 1 || k == 2 || k == 9 || k == 11); }   // tribal is black and that is that
    // fx, fy: the place in finished pixels. Returns false where the skin or the paper stays open.
    bool inked(int role, float u, float v, float s, float T, float hh, float fx, float fy, u32& c) const {
        c = tone(role, u, v, s); const int k = r[R_X1]; if (solid() || role == 5) return true; if (role == 0 || role == 6) { if (k == TK_BLACK) c = tone(0, u, v, s); return true; }
        const bool open = r[R_X2] != 0, night = r[R_X2] == 6; const u32 line = tone(0, u, v, s); const int X = (int)floorf(fx), Y = (int)floorf(fy); const float g = fractf(.7548777f * X + .5698403f * Y + .31f * hashf(X >> 1, Y >> 1, 5)), e = 1 - T, n = pnoise(fx * .1f, fy * .1f, 512, 512, 5); auto hatch = [&](float a, float b, float sp, float w) { return fractf((fx * a + fy * b - hh * .42f) / sp + .5f * n) < w; };
        switch (k) {
        case TK_BLACK: case TK_PEN: {   // one ink: the form is only lines, dots and a few solid blacks
            const bool pen = k == TK_PEN; const float add = role == 2 ? .16f : role == 1 ? .07f : role == 3 ? .03f : 0.f, d = e + add; const bool on = d > .95f || (d > .46f && hatch(.22f, 1, 2.7f, (d - .38f) * 1.25f)) || (d > .7f && hatch(.9f, -.45f, 2.9f, (d - .6f) * 1.4f)) || (pen ? d > .24f && hatch(.75f, .62f, 2.6f, d * .62f) : d > .2f && d < .62f && g < (d - .18f) * .8f); if (on) { c = line; return true; } c = night ? 0x181818 : pen ? 0xF4F4F0 : 0xFFFFFF; return !open; }
        case TK_GRAY: { const float q = sat(T * 1.15f - .1f) * (role == 4 ? 1.f : role == 3 ? .9f : role == 2 ? .62f : .74f) + (g - .5f) * .1f; c = pxMix(0x0E0E10, 0xF6F4F0, sat(q)); return !(open && !night && q > .82f); }
        case TK_CHROME: c = pxMix(pxMix(0x080810, c, sat(.35f + .8f * T)), 0xFFFFFF, sat((T - .9f) * 9)); return true;
        case TK_FIRE: case TK_RAINBOW: c = pxMix(pxMix(line, c, sat(.2f + 1.05f * T)), 0xFFFFFF, sat((T - .9f) * 7)); if (g < sat((.45f - T) * 2)) c = line; return true;
        default: {   // packed color, whip shading out of black dots, the light left open
            const float p = sat((.60f - T) * 2.1f); if (T < .1f || g < p * p * 1.3f) { c = line; return true; } const float lim = .86f + .07f * (n - .5f); if (T > lim || (T > lim - .09f && g < .5f)) { const bool gone = open && !night && T > lim && role != 4; c = pxMix(c, k == TK_GLOW ? 0xFFFFFF : 0xFFF2DA, role == 4 ? 1.f : .72f); return !gone; } return true; }
        }
    }
