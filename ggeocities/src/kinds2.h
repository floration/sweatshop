// kinds2.h - the second half of the drawing department: arrangements, five more kinds, extra layouts, borders, extras and whole-picture effects
#pragma once

static const char* const HEART_D = "M50 92C8 62 2 42 8 24C16 4 42 6 50 28C58 6 84 4 92 24C98 42 92 62 50 92Z";
static const char* const TAG_D = "M2 50L26 10H92Q98 10 98 16V84Q98 90 92 90H26Z";
static const char* const CLOUD_D = "M22 84Q2 82 4 62Q6 46 22 46Q22 20 46 18Q60 2 76 20Q96 22 92 46Q100 58 94 72Q88 84 76 84Z";
static Path fitBox(const char* d, float x, float y, float w, float h) { return svg(d).xf({ w / 100, 0, 0, h / 100, x, y }); }

template <class F> void Fx::each(float x, float y, float w, float h, F f) {   // every finished-size position that already has something on it
    for (int j = std::max(0, (int)(y * S)); j < std::min(cv.h, (int)((y + h) * S)); j++) for (int i = std::max(0, (int)(x * S)); i < std::min(cv.w, (int)((x + w) * S)); i++) { C4& c = cv.p[(size_t)j * cv.w + i]; if (c.a > .3f) f(c, (float)i / S, (float)j / S); }
}
void Fx::erase(float cx, float cy, float rad) { for (int j = (int)((cy - rad) * S); j <= (int)((cy + rad) * S); j++) for (int i = (int)((cx - rad) * S); i <= (int)((cx + rad) * S); i++) { float dx = (i + .5f) / S - cx, dy = (j + .5f) / S - cy; if (i >= 0 && j >= 0 && i < cv.w && j < cv.h && dx * dx + dy * dy < rad * rad) cv.p[(size_t)j * cv.w + i] = { 0, 0, 0, 0 }; } }
Fx Fx::sub(int w, int h) const { Fx f; f.r = r; f.W = w; f.H = h; f.S = S; memcpy(f.pal, pal, sizeof pal); f.t = t; f.fi = fi; f.fn = fn; f.cv = Cv(w * S, h * S); return f; }
void Fx::paste(const Fx& f, float x, float y, float x0, float x1) { int X = (int)(x * S), Y = (int)(y * S); for (int j = 0; j < f.cv.h; j++) for (int i = std::max(0, (int)(x0 * S)); i < std::min(f.cv.w, (int)(x1 * S)); i++) { C4 c = f.cv.p[(size_t)j * f.cv.w + i]; if (c.a > .01f) { c.r /= c.a; c.g /= c.a; c.b /= c.a; cv.put(X + i, Y + j, c); } } }

// one motif, or a little composition of them, inside a square of size s
void Fx::group(float x, float y, float s, int look, int mv) {
    int a = r[R_ARR], A = r[R_MOTIF], B = r[R_MOTIF2]; if (s < 34) a = AR_ONE;
    switch (a) {
    case AR_MIRROR: one(A, x - s * .245f, y, s * .54f, look, mv); one(A, x + s * .245f, y, s * .54f, look, mv, true); break;
    case AR_PAIR: one(A, x - s * .245f, y, s * .54f, look, mv); one(B, x + s * .245f, y, s * .54f, look, mv); break;
    case AR_TRIO: one(A, x, y - s * .23f, s * .52f, look, mv); one(B, x - s * .25f, y + s * .25f, s * .48f, look, mv); one(B, x + s * .25f, y + s * .25f, s * .48f, look, mv, true); break;
    case AR_FOUR: for (int i = 0; i < 4; i++) one(i == 0 || i == 3 ? A : B, x + (i & 1 ? .25f : -.25f) * s, y + (i & 2 ? .25f : -.25f) * s, s * .48f, look, mv); break;
    case AR_ROW: one(A, x - s * .34f, y + s * .04f, s * .32f, look, mv); one(A, x + s * .34f, y + s * .04f, s * .32f, look, mv, true); one(A, x, y, s * .46f, look, mv); break;
    case AR_STACK: for (int i = 0; i < 3; i++) one(A, x + (i - 1) * s * .05f * W_(t + i / 3.f), y + (1 - i) * s * .27f, s * .44f, look, mv); break;
    case AR_RING: for (int i = 0; i < 6; i++) { float q = TAU * (i + t) / 6; one(A, x + s * .37f * cosf(q), y + s * .37f * sinf(q), s * .25f, look, 0); } one(B, x, y, s * .44f, look, mv); break;
    case AR_ORBIT: { float q = TAU * t, ox = x + s * .4f * cosf(q), oy = y + s * .17f * sinf(q), z = s * (.26f + .05f * sinf(q)); if (sinf(q) < 0) one(B, ox, oy, z, look, 0); one(A, x, y, s * .62f, look, mv); if (sinf(q) >= 0) one(B, ox, oy, z, look, 0); break; }
    case AR_KALEIDO: for (int i = 0; i < 6; i++) { float q = (i + t) / 6; one(A, x + s * .29f * sinf(q * TAU), y - s * .29f * cosf(q * TAU), s * .38f, look, 0, i & 1, q); } break;
    case AR_ECHO: for (int i = 3; i >= 1; i--) one(A, x + (i - 1.5f) * s * .085f, y + (i - 1.5f) * s * .06f, s * .74f, F_FLAT, mv, false, 0, i & 1 ? TM_CUT : TM_TWO); one(A, x - s * .13f, y - s * .09f, s * .74f, look, mv); break;
    case AR_PARADE: for (int i = 0; i < 4; i++) { float q = fractf((2 * t + i) / 4), z = sat(std::min(q, 1 - q) * 5); one(i & 1 ? B : A, x + (q - .5f) * s * .95f, y - fabsf(W_(t * 2 + i * .25f)) * s * .05f, s * .34f * std::max(.05f, z), look, 0); } break;
    case AR_SWAP: { float q = fractf(t * 2), k = std::min(1.f, std::min(q, 1 - q) * 6 + .15f); one(t < .5f ? A : B, x, y, s * k, look, 0); break; }
    case AR_CARD: one(A, x, y - s * .245f, s * .5f, look, mv); one(A, x, y + s * .245f, s * .5f, look, mv, false, .5f); break;
    case AR_CORNER: one(A, x - s * .06f, y - s * .06f, s * .86f, look, mv); one(B, x + s * .31f, y + s * .31f, s * .38f, look, 0); break;
    case AR_SCATTER: for (int i = 0; i < 9; i++) { int c = i % 3, rw = i / 3; float z = s * (.25f + .1f * hs(700 + i)); one(i & 1 ? B : A, x + ((c - 1) * .33f + (hs(720 + i) - .5f) * .08f) * s, y + ((rw - 1) * .33f + (hs(740 + i) - .5f) * .08f) * s, z, look, 0, hs(760 + i) < .5f, (hs(780 + i) - .5f) * .25f); } break;
    case AR_BEHIND: one(B, x, y, s, F_FLAT, 0, false, 0, TM_CUT); one(A, x, y + s * .06f, s * .66f, look, mv); break;
    default: one(A, x, y, s, look, mv);
    }
}

// colors for the borders added later; false leaves the pixel alone
bool Fx::border2(int b, int i, int j, int e, int a, int w, int h, C4& c) {
    static const char* const HE[] = { ".xx.xx.", "xxxxxxx", "xxxxxxx", ".xxxxx.", "..xxx..", "...x..." }, * const ST[] = { "...x...", "..xxx..", "xxxxxxx", ".xxxxx.", ".xx.xx.", "x.....x" }, * const KE[] = { "xxxxxxxx", "x.......", "x.xxxx..", "x....x..", "xxxxxx.x" };
    C4 wt = hex(0xFFFFFF), k = lum(pal[5]) < .3f ? pal[5] : hex(0x101010); int q = a % 8;
    switch (b) {
    case BR_LACE: c = e < 2 || (e == 2 && q > 0 && q < 6) || (e == 3 && q > 1 && q < 5) ? (e == 1 && q == 3 ? pal[1] : wt) : c; return e < 2 || (e == 2 && q > 0 && q < 6) || (e == 3 && q > 1 && q < 5);
    case BR_ROPE: { int z = imod(a + e, 6); c = z == 0 ? hex(0x603810) : z < 3 ? hex(0xF0D098) : hex(0xC09050); if (e == 0 || e == 3) c = mulc(c, .7f); return true; }
    case BR_CHECK: c = ((i / 2 + j / 2) & 1) ? pal[1] : pal[4]; return true;
    case BR_STITCH: c = e == 1 && a % 6 < 4 ? pal[4] : pal[1]; return true;
    case BR_BEADS: { float dx = a % 6 - 2.5f, dy = e - 2.f, d = dx * dx + dy * dy; c = d < 5.2f ? ((a / 6) & 1 ? pal[1] : pal[3]) : k; if (d < 5.2f && dx < 0 && dy < 0 && d > .4f) c = mixc(c, wt, .6f); return true; }
    case BR_ZIGZAG: c = e < abs(q - 4) ? pal[1] : pal[4]; return true;
    case BR_CANDY: c = imod((int)floorf((i + j) / 4.f - t * 2), 2) ? wt : hex(0xD81020); if (e == 0) c = mulc(c, .8f); return true;
    case BR_FILM: c = hex(0x101010); if (e > 1 && e < 5 && imod(a - (int)(t * 8), 8) < 5 && imod(a - (int)(t * 8), 8) > 0) c = hex(0xE8E8E0); return true;
    case BR_NEON: { C4 g = lum(pal[1]) < .3f ? pal[3] : pal[1]; c = e == 1 || e == 2 ? mixc(g, wt, .6f) : mulc(g, .45f); return true; }
    case BR_GROOVE: { bool tl = i == e || j == e; bool lit = tl == (e >= 2); C4 m = mixc(pal[0], hex(0xB0B0B0), .4f); c = lit ? mixc(m, wt, .6f) : mulc(m, .5f); return true; }
    case BR_CORNERS: c = pal[1]; return std::min(i, w - 1 - i) < 12 && std::min(j, h - 1 - j) < 12;
    case BR_WOOD: { bool hz = j == e || h - 1 - j == e; float n = hashf(hz ? e : i, hz ? j : e, 3) * .3f + hashf((hz ? i : j) / 9, e, 4) * .3f; c = mulc(hex(0xB07038), e == 0 || e == 4 ? .5f : .7f + n); return true; }
    case BR_KEY: c = KE[e][q] == 'x' ? pal[1] : pal[4]; return true;
    case BR_HEARTS: c = a % 9 < 7 && HE[e][a % 9] == 'x' ? pal[1] : pal[4]; if (lum(pal[1]) > .75f && lum(pal[4]) > .75f && c.r == pal[1].r && c.g == pal[1].g) c = pal[3]; return true;
    case BR_STARS: c = a % 9 < 7 && ST[e][a % 9] == 'x' ? (((a / 9) + (int)(t * 2)) & 1 ? pal[3] : pal[4]) : k; return true;
    case BR_PIXEL: c = pal[1]; return e < (q < 4 ? 2 : 4);
    case BR_WHIP: { const float y1 = 3.5f + 2.7f * sinf(a * TAU / 30), y2 = 3.5f - 2.2f * sinf(a * TAU / 30 + .5f); const int z = a % 15; const float dx = z - 7.5f, dy = e - ((a / 15) & 1 ? 1.8f : 5.2f); c = fabsf(e - y1) < 1.1f ? pal[1] : dx * dx * .5f + dy * dy < 2.3f ? pal[3] : fabsf(e - y2) < .6f ? mixc(pal[1], k, .45f) : e == 0 || e == 7 ? pal[1] : k; return true; }
    case BR_SHROOM: { static const char* const M[] = { "...xxxx...", "..xxoxxx..", ".xxxxxxox.", ".xoxxxxxx.", "..xxxxxx..", "....ss....", "....ss....", "...ssss..." }; const int z = a % 13; const char m = z < 10 ? M[std::min(e, 7)][z] : '.'; c = m == 'x' ? ((a / 13) & 1 ? pal[3] : pal[1]) : m == 'o' || m == 's' ? pal[4] : e == 7 && z > 10 ? pal[2] : k; return true; }
    case BR_FLAMES: { const float y = 3.4f + 1.9f * sinf(TAU * (a / 11.f + t)) + 1.5f * sinf(TAU * (a / 7.f - t)); c = e < y - 3.4f ? pal[4] : e < y - 1.6f ? pal[3] : pal[1]; return e < y; }
    case BR_DIAMOND: { const int z = a % 10; const float d = fabsf(z - 4.5f) + fabsf(e - 2.f) * 2; c = d < 1.6f ? pal[4] : d < 4.9f ? ((a / 10) & 1 ? pal[3] : pal[1]) : k; return true; }
    case BR_BARCODE: c = e > 0 && hashf(a, 5, 41) < .5f ? hex(0x101010) : wt; return true;
    case BR_TRIPLE: c = e & 1 ? pal[4] : pal[1 + (e / 2) % 3]; return true;
    case BR_SCALLOP: { const float dx = a % 10 - 4.5f, d = dx * dx + e * e; c = d < 5 ? pal[3] : d > 16 ? pal[4] : pal[1]; return d < 29; }
    case BR_EYES: { const int z = a % 13; const float dx = z - 6.f, dy = e - 2.5f; const bool shut = ((a / 13) + (int)(t * 8)) % 8 == 0; c = dx * dx / 30 + dy * dy / 7 >= 1 ? pal[1] : shut ? (e == 3 ? k : pal[3]) : dx * dx + dy * dy < 2.8f ? k : dx * dx + dy * dy < 6.6f ? pal[3] : wt; return true; }
    case BR_SPIKES: c = e == 0 ? pal[3] : pal[1]; return e < 6.5f - fabsf(q - 3.5f) * 1.7f;
    case BR_DOTBAR: { const int z = a % 16; const float dx = z - 12.5f, dy = e - 2.f; c = (z > 0 && z < 9 && e > 0 && e < 4) || dx * dx + dy * dy < 3.6f ? (z < 9 ? pal[1] : pal[3]) : pal[4]; return true; }
    }
    return true;
}

void Fx::deco2(int d, float x, float y, float w, float h) {
    int n = clampv((int)(w * h / 1400), 3, 12); static const int LEAF = motifId("mapleleaf"), NOTE = motifId("notes"), CASH = motifId("money"); C4 wt = hex(0xFFFFFF);
    for (int i = 0; i < n; i++) {
        float px = x + w * (.06f + .88f * hs(100 + i)), dn = y + h * fractf(hs(120 + i) + t), up = y + h * fractf(hs(120 + i) - t), sw = 3 * W_(t + hs(140 + i)), ph = fractf(t + hs(140 + i)); auto dot = [&](float X, float Y, float q, C4 c) { shape(pEll(X, Y, q, q, 12), sty(F_FLAT, c, c, c, 0)); };
        switch (d) {
        case DC_RAIN: for (int k = 0; k < 2; k++) rect(floorf(x + w * hs(300 + i * 2 + k)), floorf(y + h * fractf(hs(340 + i * 2 + k) + t * 2)), 1, 4, hex(0xB0D8FF)); break;
        case DC_EMBERS: { float q = i & 1 ? 2.f : 1.f; rect(floorf(px + sw), floorf(up), q, q, ph < .5f ? hex(0xFFE060) : hex(0xFF7010)); break; }
        case DC_LEAVES: one(LEAF, px + sw * 2, dn, 12, F_FLAT, 0, i & 1, ph, TM_OWN); break;
        case DC_NOTES: one(NOTE, px + sw, up, 13, F_FLAT, 0, false, .03f * sw / 3, i & 1 ? TM_STYLE : TM_OWN); break;
        case DC_MONEY: if (i < 7) one(CASH, px + sw, dn, 17, F_FLAT, 0, false, .1f * sinf(TAU * ph), TM_OWN); break;
        case DC_PETALS: shape(pEll(0, 0, 2.6f, 1.4f, 12).xf({ cosf(ph * TAU), sinf(ph * TAU), -sinf(ph * TAU), cosf(ph * TAU), px + sw * 2, dn }), sty(F_FLAT, i & 1 ? hex(0xFFB0C8) : hex(0xFF80A8), wt, wt, 0)); break;
        case DC_SMOKE: { float q = fractf(hs(120 + i) + t); C4 c = hex(0xC8C8D0, .75f * (1 - q)); dot(x + w * (.3f + .4f * hs(100 + i)) + sw * q * 3, y + h * (.95f - .9f * q), 2 + 6 * q, c); break; }
        case DC_FIREFLY: { float k = std::max(0.f, sinf(ph * TAU)); if (k > .15f) { float X = px + 4 * W_(t + hs(160 + i)), Y = y + h * (.08f + .84f * hs(120 + i)) + 3 * cosf(TAU * (t + hs(170 + i))); dot(X, Y, 2.6f * k, hex(0xA0C020, .5f)); dot(X, Y, 1.2f, hex(0xF8FF90)); } break; }
        case DC_LONGSPARK: if (i < 5) { const float k = .35f + .65f * std::max(0.f, sinf(ph * TAU)), q = std::min(w, h) * (.1f + .09f * hs(160 + i)) * k, X = px, Y = y + h * (.08f + .84f * hs(120 + i)), n_ = q * .07f + .3f; Path p; p.c.push_back({ { X, Y - q }, { X + n_, Y - n_ }, { X + q * .5f, Y }, { X + n_, Y + n_ }, { X, Y + q }, { X - n_, Y + n_ }, { X - q * .5f, Y }, { X - n_, Y - n_ } }); shape(p, sty(F_FLAT, i % 3 == 2 ? pal[3] : wt, wt, wt, 0)); } break;
        case DC_FLIES: if (i < 6) { float q = TAU * (t + hs(160 + i)), X = floorf(x + w * (.2f + .6f * hs(100 + i)) + w * .14f * sinf(q * (1 + i % 2))), Y = floorf(y + h * (.2f + .6f * hs(120 + i)) + h * .14f * cosf(q)); rect(X - 1, Y - 1, 4, 1, hex(0xB0B8C0)); rect(X, Y, 2, 2, hex(0x101010)); } break;
        }
    }
    int F = fi;
    switch (d) {
    case DC_SCRATCH: { float a = x + w * hashf(F, 1, 31), b = x + w * hashf(F, 2, 31), br = .92f + .14f * hashf(F, 3, 31); each(x, y, w, h, [&](C4& c, float X, float Y) { float q = (int)X == (int)a || ((int)X == (int)b && hashf((int)(Y / 9), F, 4) > .4f) ? .5f : hashf((int)X, (int)Y, F * 7 + 3) > .994f ? .7f : 0; float g = (c.r + c.g + c.b) / 3; c.r = mixf(mixf(c.r, g * 1.08f, .35f) * br, c.a, q); c.g = mixf(mixf(c.g, g, .35f) * br, c.a, q); c.b = mixf(mixf(c.b, g * .85f, .35f) * br, c.a, q); }); break; }
    case DC_VIGNETTE: each(x, y, w, h, [&](C4& c, float X, float Y) { float a = (X - x) / w * 2 - 1, b = (Y - y) / h * 2 - 1, k = 1 - .75f * smooth(.55f, 1.35f, sqrtf(a * a + b * b)); c.r *= k; c.g *= k; c.b *= k; }); break;
    case DC_LASER: { float Y0 = y + h * (.5f - .46f * cosf(TAU * t)); C4 l = lum(pal[3]) > .85f ? hex(0xFF3030) : pal[3]; each(x, y, w, h, [&](C4& c, float, float Y) { float q = fabsf(Y - Y0); q = q < .6f ? 1.f : sat(.55f - q * .1f); c.r = mixf(c.r, l.r * c.a, q); c.g = mixf(c.g, l.g * c.a, q); c.b = mixf(c.b, l.b * c.a, q); }); break; }
    case DC_SHINE: { float q = -h + (w + 2 * h) * sat(t * 1.6f); each(x, y, w, h, [&](C4& c, float X, float Y) { float k = X - x + (Y - y) * .6f - q; k = fabsf(k) < 4 ? .75f : fabsf(k - 9) < 1.5f ? .5f : 0; c.r = mixf(c.r, c.a, k); c.g = mixf(c.g, c.a, k); c.b = mixf(c.b, c.a, k); }); break; }
    case DC_GRAIN: each(x, y, w, h, [&](C4& c, float X, float Y) { float k = .72f + .56f * hashf((int)X, (int)Y, F * 13 + 1); c.r = std::min(c.a, c.r * k); c.g = std::min(c.a, c.g * k); c.b = std::min(c.a, c.b * k); }); break;
    case DC_SPECKS: { const C4 lt = lum(pal[4]) > .6f ? pal[4] : wt; each(x, y, w, h, [&](C4& c, float X, float Y) { const int a = (int)X, b = (int)Y; const float q = hashf(a, b, 71), m = pnoise(X / 9, Y / 9, 512, 512, seed()); const float l = q > .992f - .09f * sat(m - .45f) * 2 ? .8f : q < .004f ? -.6f : 0; if (l > 0) { c.r = mixf(c.r, lt.r * c.a, l); c.g = mixf(c.g, lt.g * c.a, l); c.b = mixf(c.b, lt.b * c.a, l); } else if (l < 0) { c.r *= .4f; c.g *= .4f; c.b *= .4f; } }); break; }
    case DC_THINORB: for (int i = 0; i < 3; i++) { const float a = TAU * (.06f + .11f * hs(260 + i) + i / 6.f), cs = cosf(a), sn = sinf(a), rx = w * (.4f + .08f * i), ry = h * (.1f + .07f * i), q = TAU * (i & 1 ? 1 - t : t); const M23 m = { cs, sn, -sn, cs, x + w / 2, y + h / 2 }; const C4 c = i == 1 ? pal[3] : wt; shape(stroke(pEll(0, 0, rx, ry, 72), .8f, true).xf(m), sty(F_FLAT, c, c, c, 0)); const float ex = rx * cosf(q), ey = ry * sinf(q); dot2(x + w / 2 + ex * cs - ey * sn, y + h / 2 + ex * sn + ey * cs, 1.8f, c); } break;
    case DC_CROP: if (w > 30 && h > 30) { for (int i = 0; i < 4; i++) { const float X = i & 1 ? x + w - 4 : x + 3, Y = i & 2 ? y + h - 4 : y + 3; const C4 c = { 0, 0, 0, 1 }; for (int o = 1; o >= 0; o--) { const C4 q = o ? wt : c; rect(i & 1 ? X - 6 - o : X - o, Y - o, 7.f + 2 * o, 1.f + 2 * o, q); rect(X - o, i & 2 ? Y - 6 - o : Y - o, 1.f + 2 * o, 7.f + 2 * o, q); } } if (w > 70 && h > 60) { const float X = floorf(x + w / 2), Y = y + h - 8; dot2(X + .5f, Y + .5f, 5, wt); shape(stroke(pEll(X + .5f, Y + .5f, 3, 3, 20), 1, true), sty(F_FLAT, hex(0), hex(0), hex(0), 0)); rect(X - 4, Y, 9, 1, hex(0)); rect(X, Y - 4, 1, 9, hex(0)); for (int i = 0; i < 4; i++) { const C4 c[] = { hex(0x00A8E8), hex(0xE8108C), hex(0xF8E800), hex(0x101010) }; rect(X + 9 + i * 5, Y - 2, 5, 5, c[i]); } } } break;
    case DC_DATE: if (w > 44 && h > 18) { char b[24]; snprintf(b, sizeof b, "'%02d %d %d", 90 + hi(61, 10), 1 + hi(62, 12), 1 + hi(63, 28)); C4 k = hex(0x401000); Small m = smallText(b, 3, 10); tiny(b, 3, 10, x + w - m.w / 2.f - 5, y + h - 8, hex(0xFF9020), &k); } break;
    case DC_REC: if (w > 40 && h > 18) { C4 k = hex(0); if (t < .5f) dot2(x + 8, y + 8, 3, hex(0xFF1010)); tiny("REC", 2, 9, x + 14, y + 8, hex(0xFFFFFF), &k, -1); } break;
    case DC_NEW: if (w > 40 && h > 28) { float X = x + w - 15, Y = y + 11; Path p = pStar(0, 0, 11, 1, .74f, t / 11 * TAU).xf({ 15, 0, 0, 10.5f, X, Y }); shape(p, sty(F_FLAT, t < .5f ? hex(0xFFF000) : hex(0xFFA000), wt, hex(0xC00000), .9f)); tiny("NEW", 2, 9, X, Y, hex(0xC00000)); } break;
    }
}
void Fx::dot2(float x, float y, float q, C4 c) { shape(pEll(x, y, q, q, 16), sty(F_FLAT, c, c, c, 0)); }

// ------------------------------------------------------------------ dividers 17 and up
void Fx::divider2(int v) {
    float mid = H / 2.f; C4 K0 = { 0, 0, 0, 1 }, wt = hex(0xFFFFFF); auto curve = [&](std::function<float(float)> f, float w, C4 c, float ow) { Path p; Ring q; for (int i = 0; i <= W / 3 + 1; i++) q.push_back({ i * 3.f, f(i * 3.f) }); p.c.push_back(q); shape(stroke(p, w), sty(F_BEVEL, c, c, pal[5], ow)); };
    switch (v) {
    case 17: { float st = std::max(8.f, H * .9f); for (int k = 0; k < 2; k++) { Path p; Ring q; for (int i = -2; i * st / 2 < W + st * 2; i++) q.push_back({ (i + 2 * t) * st / 2 * 1.f, mid + (i & 1 ? -1 : 1) * H * .22f + (k ? 0 : H * .16f) }); p.c.push_back(q); shape(stroke(p, H * .2f), sty(F_FLAT, k ? pal[1] : pal[3], wt, K0, 0)); } break; }
    case 18: { float sz = std::min(12.f, H - 2.f), st = sz * 1.5f; for (int i = 0; i * st < W; i++) { float k = (imod(i - (int)(t * 4), 4) == 0 ? 1.f : .72f) * sz; if (i % 3 == 2) dot2((i + .5f) * st, mid, k * .2f, pal[3]); else shape(fitBox(HEART_D, (i + .5f) * st - k / 2, mid - k / 2, k, k), sty(F_BEVEL, pal[1], pal[2], pal[5], .6f)); } break; }
    case 19: { float h = std::min(9.f, H * .7f), st = h * .95f; rect(0, mid - h / 2, (float)W, h, hex(0x805020)); for (float x = -st; x < W + st; x += st) shape(pEll(0, 0, h * .62f, h * .3f, 18).xf({ .75f, .66f, -.66f, .75f, x + t * st, mid }), sty(F_BEVEL, hex(0xE0B878), wt, hex(0x503010), .6f)); break; }
    case 20: { rect(0, 0, (float)W, (float)H, hex(0x101010)); float q = std::max(2.f, floorf(H * .16f)), st = q * 2; for (float x = -st; x < W + st; x += st) for (float yy : { 1.f, H - 1 - q }) rect(floorf(x + t * st), yy, q, q, hex(0xE8E8E0)); float ih = H - 4 - 2 * q, iw = ih * 1.5f; if (ih > 5) for (float x = -iw - 3; x < W + iw; x += iw + 3) { float X = floorf(x + t * (iw + 3)); rect(X, 2 + q, iw, ih, pal[4]); one(r[R_MOTIF], X + iw / 2, 2 + q + ih / 2, ih, r[R_LOOK], 0); } break; }
    case 21: curve([&](float x) { return mid + H * .28f * W_(x / 40 - t); }, std::max(2.f, H * .28f), pal[1], .8f); curve([&](float x) { return mid - H * .28f * W_(x / 40 - t); }, std::max(1.5f, H * .16f), pal[3], .6f); break;
    default: { float d = std::min(9.f, H - 2.f); int n = (int)(W / (d * .92f)); for (int i = 0; i < n; i++) { float x = (i + .5f) * W / n; shape(pEll(x, mid, d / 2, d / 2, 20), sty(F_PEARL, hex(0xF0F0F8), wt, hex(0x707080), .5f)); } dot2(t * W, mid - d * .2f, 1.4f, wt); break; }
    }
}

// ------------------------------------------------------------------ popups 4 and up
void Fx::popup2(int v) {
    C4 g = hex(0xC0C0C0), k = hex(0), wt = hex(0xFFFFFF); auto bar = [&](float x, float y, float w, const std::string& s, C4 c) { rect(x, y, w, 14, c); std::string q = s; while (q.size() > 2 && smallText(q, 6, 11).w > w - 22) q.pop_back(); tiny(q, 6, 11, x + 4, y + 7, lum(c) > .55f ? k : wt, nullptr, -1); rect(x + w - 13, y + 2, 11, 10, g); bevel(x + w - 13, y + 2, 11, 10, 1, false, g); tiny("x", 6, 10, x + w - 7.5f, y + 6.5f, k); };
    if (v == 4) { int n = 4, on_ = 1 + (int)(t * n); float st = H < 125 ? 5.f : 10.f, w = W - 3 * st, h = H - 3 * st; for (int i = 0; i < on_; i++) { Fx f = sub((int)w, (int)h); f.r[R_LAYOUT] = 0; f.r[R_MOTION] = 0; f.t = 0; f.popup(); paste(f, i * st, i * st, 0, w); } return; }
    rect(0, 0, (float)W, (float)H, g); bevel(0, 0, (float)W, (float)H, 2, false, g); bar(3, 3, W - 6.f, v == 5 ? "Chat: " + r.text2 : r.text2, v == 5 ? pal[1] : hex(0x000080));
    if (v == 5) {
        static const char* const N[] = { "sk8r_boi", "~*angel*~", "Neo99", "webmistress", "xX_wolf_Xx", "guest4471" }, * const L[] = { "a/s/l?", "brb mom", "lol", "nice gif", "first!!", "check my page", "who is this", "ttyl", "rofl", "ok" }; float x = 5, y = 20, w = W - 10.f, h = H - 40.f; rect(x, y, w, h, wt); bevel(x, y, w, h, 1, true, g); int rows = (int)((h - 4) / 11), show = 1 + (int)(t * rows);
        for (int i = 0; i < std::min(rows, show); i++) { std::string who = std::string(N[hi(300 + i, 6)]) + ":", s = i == rows - 1 ? r.text : L[hi(320 + i, 10)]; Small m = smallText(who, 2, 9); tiny(who, 2, 9, x + 4, y + 8 + i * 11, i & 1 ? hex(0xC00000) : hex(0x0000C0), nullptr, -1); while (s.size() > 1 && m.w + 10 + smallText(s, 7, 9).w > w - 6) s.pop_back(); tiny(s, 7, 9, x + 8 + m.w, y + 8 + i * 11, k, nullptr, -1); }
        rect(5, H - 17.f, W - 50.f, 12, wt); bevel(5, H - 17.f, W - 50.f, 12, 1, true, g); if (fi & 1) rect(9, H - 15.f, 1, 8, k); rect(W - 42.f, H - 17.f, 37, 12, g); bevel(W - 42.f, H - 17.f, 37, 12, 1, false, g); tiny("Send", 1, 10, W - 24.f, H - 11.f, k); return;
    }
    float a = std::min(H * .36f, 44.f), cy = 20 + a / 2; static const int FO = motifId("folder"), GL = motifId("globe"); one(GL, 10 + a / 2, cy, a, r[R_LOOK], 0); one(FO, W - 10 - a / 2, cy, a, r[R_LOOK], 0); float u = fractf(t * 2), sx = mixf(10 + a * .8f, W - 10 - a * .8f, u); one(r[R_MOTIF], sx, cy - a * .5f * sinf(u * TAU / 2) + 4, a * .5f, r[R_LOOK], 0);
    float y = 24 + a; tinyFit("Saving " + r.text, W / 2.f, y + 5, W - 16.f, 12, k); y += 14; rect(8, y, W - 16.f, 13, wt); bevel(8, y, W - 16.f, 13, 1, true, g); float bw = (W - 20.f) * std::min(1.f, t + .06f); for (float x = 0; x + 7 <= bw; x += 9) rect(10 + x, y + 2, 7, 9, hex(0x000080)); char b[48]; snprintf(b, sizeof b, "%d min left at 28.8k", std::max(1, (int)((1 - t) * (4 + hi(330, 90))))); if (H - y > 26) tinyFit(b, W / 2.f, y + 22, W - 16.f, 11, k);
}

// ------------------------------------------------------------------ posters 8 and up
void Fx::poster2(int v) {
    float w = (float)W, h = (float)H, bo = (float)borderW(r[R_BORDER]) + 3; int look = r[R_LOOK], mv = r[R_MOTION], fl = r[R_FILL]; if (fl == F_FIRE || fl == F_BLOOD) fl = F_GRAD; C4 avg = bgAvg(r[R_BG]), a = on(avg), ink = edge(a), wt = hex(0xFFFFFF); float ow = 1.2f; int wm = lm(mv) ? mv : 0, im = lm(mv) ? 0 : mv;
    if (v == 11) { bg(B_PAPER, 0, 0, w, h); C4 k = hex(0x2A1408); C4 p5[6]; memcpy(p5, pal, sizeof p5); word("WANTED", bo, bo + 1, w - 2 * bo, h * .19f, F_FLAT, k, k, k, 0, 0, 0, wm, 0, 2); rect(bo, h * .25f, w - 2 * bo, 1, k); float q = std::min(w * .72f, h * .36f); rect(w / 2 - q / 2 - 2, h * .28f, q + 4, q + 4, k); rect(w / 2 - q / 2, h * .28f + 2, q, q, hex(0xD8B880)); group(w / 2, h * .28f + 2 + q / 2, q * .92f, look, im); word(r.text, bo, h * .32f + q, w - 2 * bo, h * .11f, F_FLAT, k, k, k, 0, 0, 0, 0, 0, 1.8f); char b[24]; snprintf(b, sizeof b, "$%d,000", 1 + hi(9, 99)); if (h * .57f + q < h) word(b, bo, h - bo - h * .13f, w - 2 * bo, h * .12f, F_FLAT, hex(0x801810), k, k, 0, 0, 0, 0, 0, 1.8f); return; }
    bg(r[R_BG], 0, 0, w, h);
    if (v == 8) { group(w / 2, h * .58f, std::min(w, h) * .78f, look, im); word(r.text, bo, bo, w - 2 * bo, h * .2f, fl, a, pal[2], ink, ow, 0, 0, wm, 0, 2.2f); C4 o = edge(a); for (int i = 0; i < 3; i++) { std::string s = i == 0 ? r.text2 : FINE[hi(50 + i, 20)]; tiny(s, 2, 9, bo + 1, h * (.38f + .14f * i), a, &o, -1); } float bx = w - bo - 26, by = h - bo - 16; rect(bx, by, 26, 16, wt); for (int i = 0; i < 11; i++) if (hs(400 + i) < .6f) rect(bx + 2 + i * 2, by + 2, hs(420 + i) < .4f ? 2.f : 1.f, 12, hex(0)); return; }
    if (v == 9) { std::string s = r.text; int n = std::min(8, (int)s.size()); if (n < 1) return; float rh = (h - 2 * bo) / n; for (int i = 0; i < n; i++) { bool f = (i + (int)(t * 2)) & 1; C4 c = f ? pal[1] : pal[3], d = on(c); rect(bo, bo + i * rh, w - 2 * bo, rh, c); std::string l(1, s[i]); word(l + l + l, bo + 3, bo + i * rh + 2, w - 2 * bo - 6, rh - 4, F_FLAT, d, d, d, 0, 0, 0, 0, 0, 3); } return; }
    const C4 card = lum(pal[4]) > .6f ? pal[4] : hex(0xF8F4E8), blk = lum(pal[5]) < .3f ? pal[5] : hex(0x101010); std::string said = "|"; auto small = [&](const std::string& s, float x, float y, float mw, C4 c, int al = -1) { std::string q = s; for (int k = 0; k < 20 && (smallText(q, 2, 9).w > mw || said.find("|" + q + "|") != std::string::npos); k++) q = FINE[(hi(57, 20) + k * 7) % 20]; said += q + "|"; if (smallText(q, 2, 9).w <= mw) tiny(q, 2, 9, x, y, c, nullptr, al); };   // what does not fit is swapped for something that does
    if (v == 12) {   // the pattern above, a quiet strip with the title below
        const float sh = floorf(h * .24f), y = h - sh; group(w / 2, y / 2, std::min(w, y) * .7f, look, im); rect(0, y, w, sh, card); rect(0, y, w, 2, blk); word(r.text, bo, y + 4, w * .66f - bo, sh - 7 - (bo - 3), F_FLAT, blk, blk, blk, 0, 0, 0, wm, -1, 1.7f); for (int i = 0; i < 3; i++) if (y + 9 + i * 10 < h - bo) small(i ? FINE[hi(50 + i, 20)] : r.text2, w * .7f, y + 9 + i * 10, w * .3f - bo, blk); return;
    }
    if (v == 13) {   // everything in one ink on one paper, photocopied
        group(w / 2, h * .5f, std::min(w, h) * .74f, look, im); const C4 pap = lum(pal[0]) > lum(pal[1]) ? pal[0] : lum(pal[1]) > .55f ? pal[1] : card, in_ = lum(pal[0]) > lum(pal[1]) ? pal[1] : pal[0]; const C4 dk = fabsf(lum(pap) - lum(in_)) > .25f ? in_ : blk;
        each(0, 0, w, h, [&](C4& c, float X, float Y) { const int x = (int)X, y = (int)Y; const float l = lum(c) + (pnoise(X / 14, Y / 14, 512, 512, seed()) - .5f) * .35f; const bool on_ = l * 64 > BAYER[y & 7][x & 7] * .8f + 6 + 6 * hashf(x, y, 5); const C4& q = on_ ? pap : dk; c = { q.r, q.g, q.b, 1 }; });
        const float th = h * .17f; rect(0, bo - 2, w, th + 4, dk); word(r.text, bo + 1, bo, w - 2 * bo - 2, th, F_FLAT, pap, pap, pap, 0, 0, 0, wm, 0, 2.4f); const float fy = h - bo - 24; rect(0, fy - 3, w, h - fy + 3, pap); rect(0, fy - 3, w, 1, dk); for (int i = 0; i < 4; i++) small(i ? FINE[hi(50 + i, 20)] : r.text2, i & 1 ? w / 2 + 2 : bo, fy + 5 + i / 2 * 11, w / 2 - bo - 3, dk); return;
    }
    if (v == 14) {   // a wall of signs, one of them wanders
        const int nx = w > h * 1.3f ? 5 : 3, ny = std::max(2, (int)roundf((h * .82f) / (w / nx))); const float cw = w / nx, ch = h * .82f / ny; const int hot = (int)(t * nx * ny); for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
            const int id = j * nx + i, z = hi(500 + id, 9); C4 g = z % 4 == 3 ? card : pal[z % 4]; if (id == hot) g = blk; const C4 f = on(g, .3f); const float X = i * cw, Y = j * ch, q = std::min(cw, ch), cx = X + cw / 2, cy = Y + ch / 2; rect(floorf(X), floorf(Y), ceilf(cw) + 1, ceilf(ch) + 1, g); const Sty s = sty(F_FLAT, f, f, f, 0);
            switch (z) { case 0: case 1: case 2: one(z == 1 ? r[R_MOTIF2] : r[R_MOTIF], cx, cy, q * .9f, look, 0); break; case 3: shape(pStar(cx, cy, 8 + hi(560 + id, 3) * 4, q * .44f, q * .2f), s); break; case 4: for (int e = 0; e < 4; e++) rect(X, Y + ch * e / 4, cw, ch / 8, f); break; case 5: shape(pEll(cx, cy, q * .4f, q * .4f), s); dot2(cx, cy, q * .2f, g); break; case 6: for (int e = 0; e < 4; e++) { Path p; p.c.push_back({ { X + cw * e / 4, Y + ch }, { X + cw * (e + 1) / 4, Y + ch }, { X + cw * (e + .5f) / 4, Y } }); shape(p, s); } break; case 7: { Path p; Ring u; u.push_back({ X, Y + ch }); for (int e = 0; e <= 16; e++) u.push_back({ X + cw * sinf(e / 64.f * TAU), Y + ch - ch * cosf(e / 64.f * TAU) }); p.c.push_back(u); shape(p, s); break; } default: { const std::string l = r.text.empty() ? "A" : r.text.substr(hi(540 + id, (int)r.text.size()), 1); word(l == " " ? "&" : l, X + cw * .12f, Y + ch * .08f, cw * .76f, ch * .84f, F_FLAT, f, f, f, 0, 0, 0, 0, 0, 1.5f); } } }
        rect(0, h * .82f, w, h * .18f + 1, blk); const C4 c = on(blk); word(r.text, bo, h * .83f, w - 2 * bo, h * .17f - bo, F_FLAT, c, c, c, 0, 0, 0, wm, -1, 1.9f); return;
    }
    if (v == 15) {   // a doorway with the star of the evening in it, the name arched over it
        const C4 f = pal[1], in_ = fabsf(lum(pal[3]) - lum(f)) > .15f ? pal[3] : pal[4]; auto door = [&](float g) { const float x0 = bo + 4 + g, x1 = w - bo - 4 - g, y1 = h * .82f - g, rx = (x1 - x0) / 2, cy = h * .46f, ry = h * .22f - g; Path p; Ring q; q.push_back({ x1, y1 }); q.push_back({ x0, y1 }); for (int i = 0; i <= 24; i++) { const float a = TAU / 2 + TAU / 2 * i / 24; q.push_back({ (x0 + x1) / 2 + rx * cosf(a), cy + ry * sinf(a) }); } p.c.push_back(q); return p; };
        shape(door(0), sty(F_FLAT, f, f, blk, 1)); shape(door(5), sty(F_FLAT, in_, in_, blk, .8f)); { const float y1 = h * .82f - 6; const C4 q = mixc(in_, f, .35f); for (int i = 0; i < 6; i++) { const float R = (w / 2 - bo - 12) * (i + 1) / 6; Path p; Ring u; for (int e = 0; e <= 20; e++) u.push_back({ w / 2 + R * cosf(TAU / 2 * (1 + e / 20.f)), y1 + R * sinf(TAU / 2 * (1 + e / 20.f)) }); p.c.push_back(u); shape(stroke(p, 1.2f), sty(F_FLAT, q, q, q, 0)); } }
        group(w / 2, h * .56f, std::min(w * .62f, h * .46f), look, im); word(r.text, bo, bo, w - 2 * bo, h * .24f, fl, a, pal[2], ink, ow, 0, WP_ARCH, wm, 0, 2.2f); rect(0, h * .84f, w, h * .16f, blk); small(r.text2, w / 2, h * .84f + 7, w - 2 * bo, card, 0); if (h * .16f - bo > 20) small(FINE[hi(50, 20)], w / 2, h * .84f + 17, w - 2 * bo, in_, 0); return;
    }
    if (v == 16) {   // a print in a wide mat, like the ones in the museum shop
        rect(0, 0, w, h, card); const float m = floorf(std::min(w, h) * .1f) + bo - 3, ih = h - 2 * m - h * .13f; bg(r[R_BG], m, m, w - 2 * m, ih); group(w / 2, m + ih / 2, std::min(w - 2 * m, ih) * .8f, look, im); const float y = m + ih + 4; word(r.text, m, y, (w - 2 * m) * .62f, h - y - m * .6f, F_FLAT, blk, blk, blk, 0, 0, 0, wm, -1, 1.5f); small(r.text2, w - m - (w - 2 * m) * .34f, y + 5, (w - 2 * m) * .34f, blk); if (h - y > 20) small(std::to_string(1957 + hi(51, 45)), w - m - (w - 2 * m) * .34f, y + 15, (w - 2 * m) * .34f, mixc(pal[1], blk, lum(pal[1]) > .4f ? .6f : .1f)); return;
    }
    if (v == 17) {   // one huge shape from the corner, the word standing on it
        C4 c = pal[1]; if (fabsf(lum(c) - lum(avg)) < .15f) c = pal[3]; const float R = std::max(w, h) * .72f; const int z = hi(52, 3); if (z == 0) shape(pEll(w, 0, R, R, 64), sty(F_FLAT, c, c, c, 0)); else if (z == 1) for (int i = 5; i >= 0; i--) { const C4 q = i & 1 ? c : card; shape(pEll(w, 0, R * (i + 1) / 6, R * (i + 1) / 6, 64), sty(F_FLAT, q, q, q, 0)); } else { Path p; p.c.push_back({ { w * .1f, 0 }, { w, 0 }, { w, h * .8f } }); shape(p, sty(F_FLAT, c, c, c, 0)); }
        one(r[R_MOTIF], w * .66f, h * .3f, std::min(w, h) * .54f, look, im); const C4 k = lum(avg) > .5f ? hex(0x101010) : hex(0xFFFFFF), o = lum(k) > .5f ? hex(0) : hex(0xFFFFFF); rect(bo, h * .62f, w * .3f, 3, k); word(r.text, bo, h * .65f, w - 2 * bo, h * .2f, fl, a, pal[2], ink, ow, 0, 0, wm, -1, 2); const float fy = h * .87f + 5; for (int i = 0; i < 2; i++) { const std::string s = i ? FINE[hi(50, 20)] : r.text2; std::string q = s; for (int e = 0; e < 20 && smallText(q, 2, 9).w > w / 2 - bo - 4; e++) q = FINE[(hi(57, 20) + i * 9 + e * 7) % 20]; tiny(q, 2, 9, i ? w / 2 : bo + 1, fy, k, &o, -1); } return;
    }
    Path p; p.c.push_back({ { 0, h * .7f }, { w, h * .26f }, { w, h }, { 0, h } }); C4 c = pal[1]; if (fabsf(lum(c) - lum(avg)) < .15f) c = pal[3]; shape(p, sty(F_FLAT, c, c, c, 0)); group(w * .36f, h * .32f, std::min(w, h) * .58f, look, im); float an = atan2f(-h * .44f, w), cs = cosf(an), sn = sinf(an); Fx f = sub((int)((w - 2 * bo) / cs - h * .2f * fabsf(sn)), (int)(h * .2f)); C4 d = on(c); f.word(r.text, 1, 1, f.W - 2.f, f.H - 2.f, F_FLAT, d, d, d, 0, 0, 0, wm, 0, 2); for (int y = 0; y < cv.h; y++) for (int x = 0; x < cv.w; x++) { float X = (float)x / S - bo, Y = (float)y / S - h * .735f, u = X * cs + Y * sn, q = Y * cs - X * sn; int ix = (int)(u * S), iy = (int)(q * S); if (u >= 0 && q >= 0 && ix < f.cv.w && iy < f.cv.h) { C4 e = f.cv.p[(size_t)iy * f.cv.w + ix]; if (e.a > .5f) cv.put(x, y, d); } } C4 o2 = d; tiny(r.text2, 2, 9, w - bo - 4 - smallText(r.text2, 2, 9).w, h - bo - 6, o2, nullptr, -1);
}

// ------------------------------------------------------------------ the five younger kinds
void Fx::loader() {
    int v = r[R_LAYOUT], look = r[R_LOOK], fl = r[R_FILL]; if (fl == F_FIRE || fl == F_BLOOD || fl == F_NEON) fl = F_BEVEL; float w = (float)W, h = (float)H, p = std::min(1.f, (fi + 1.f) / fn * 1.04f); bg(r[R_BG] == B_NONE ? B_SOLID : r[R_BG], 0, 0, w, h); bevel(0, 0, w, h, 1, false, pal[0]); C4 avg = bgAvg(r[R_BG] == B_NONE ? B_SOLID : r[R_BG]), a = on(avg), ink = edge(a), wt = hex(0xFFFFFF), k = hex(0x101010); C4 c = pal[1]; if (fabsf(lum(c) - lum(k)) < .2f) c = pal[3];
    char pc[8]; snprintf(pc, sizeof pc, "%d%%", (int)(p * 100 + .5f) > 100 ? 100 : (int)(p * 100 + .5f)); float by = h * .52f, bh = h * .34f, bx = 6, bw = w - 12; std::string label = r.text;
    if (v == 7) { word(r.text, 5, 4, w - 10, h - 8, F_FLAT, mixc(avg, a, .28f), a, ink, 0, 0, 0, 0, 0, 1.6f); Fx f = sub(W, H); f.word(r.text, 5, 4, w - 10, h - 8, fl, a, pal[2], ink, 0, 0, 0, 0, 0, 1.6f); paste(f, 0, 0, 0, w * p); return; }
    if (v == 5) { float q = h * .36f; for (int i = 0; i < 10; i++) { float an = TAU * i / 10, z = fractf(i / 10.f - t); dot2(h * .5f + q * sinf(an), h * .5f - q * cosf(an), h * .075f, mixc(avg, a, .15f + .85f * z * z)); } tinyFit(label + "...", h + (w - h) / 2 - 2, h / 2, w - h - 8, h - 8, a, &ink); return; }
    if (v == 6) { word(pc, 4, 3, w * .42f, h - 6, fl, a, pal[2], ink, 1, 0, 0, 0, 0, 1.6f); tinyFit(label, w * .72f, h * .32f, w * .48f, h * .4f, a, &ink); rect(w * .49f, h * .62f, w * .46f, 6, k); rect(w * .49f + 1, h * .62f + 1, (w * .46f - 2) * p, 4, c); return; }
    tinyFit(v == 3 ? label : label + " " + pc, w / 2, h * .28f, w - 12, h * .36f, a, &ink); if (v != 2) { rect(bx, by, bw, bh, k); bevel(bx, by, bw, bh, 1, true, hex(0xA0A0A0)); }
    switch (v) {
    case 0: for (float x = 0; x + 6 <= (bw - 4) * p + 1; x += 8) rect(bx + 2 + x, by + 2, 6, bh - 4, c); break;
    case 1: if (bw * p > 8) shape(pRect(bx + 2, by + 2, (bw - 4) * p, bh - 4, 2), sty(fl, c, pal[2], k, 0)); break;
    case 2: shape(pRect(bx, by, bw, bh, bh / 2), sty(F_CANDY, c, wt, k, 1)); break;
    case 3: { rect(bx + 1, by + bh - 3, bw - 2, 2, c); for (float x = 4; x < bw * p - bh; x += 7) rect(bx + x, by + bh * .5f, 3, 2, pal[3]); one(r[R_MOTIF], bx + bh * .8f + (bw - bh * 1.6f) * p, by + bh * .42f, std::min(h * .5f, bh * 1.5f), look, 0); break; }
    default: { int n = 14; for (int i = 0; i < n; i++) { bool on_ = i < p * n; C4 q = i < 8 ? hex(0x20E040) : i < 11 ? hex(0xF0E020) : hex(0xF02020); rect(bx + 2 + i * (bw - 4) / n, by + 2, (bw - 4) / n - 2, bh - 4, on_ ? q : mulc(q, .22f)); } }
    }
}
void Fx::webring() {
    int v = r[R_LAYOUT], look = r[R_LOOK], mv = lm(r[R_MOTION]) ? 0 : r[R_MOTION]; float w = (float)W, h = (float)H; int b = r[R_BG] == B_NONE ? B_SOLID : r[R_BG]; bg(b, 0, 0, w, h); C4 avg = bgAvg(b), a, ink, wt = hex(0xFFFFFF); float bo = (float)borderW(r[R_BORDER]) + 2, q = h - 2 * bo - 2; q = std::min(q, w * .22f);
    float x0 = bo + q + 2, x1 = w - bo - q - 2; if (v == 1) { rect(x0, bo + 1, x1 - x0, h - 2 * bo - 2, hex(0xD0D0D0)); bevel(x0, bo + 1, x1 - x0, h - 2 * bo - 2, 2, false, hex(0xD0D0D0)); avg = hex(0xD0D0D0); } a = on(avg); ink = edge(a);
    if (v == 2) { for (int s = 0; s < 2; s++) { float sg = s ? 1.f : -1.f, cx = s ? w - bo - q / 2 : bo + q / 2, k = 2 * W_(t); shape(svg("M-30 -14H6V-34L40 0L6 34V14H-30Z").xf({ sg * q / 92, 0, 0, q / 92, cx + sg * k, h / 2 }), sty(look == F_NEON || look == F_LINE ? F_BEVEL : look, pal[1], pal[2], edge(pal[1]), 1)); } one(r[R_MOTIF], w / 2, bo + h * .2f, h * .38f, look, mv); } else { one(r[R_MOTIF], bo + q / 2, h / 2, q, look, mv); one(r[R_MOTIF2], w - bo - q / 2, h / 2, q, look, mv); }
    float mid = (x0 + x1) / 2, tw = x1 - x0 - 6; tinyFit(v == 2 ? r.text + " RING" : "This site is part of the", mid, v == 2 ? h * .57f : h * .2f, tw, v == 2 ? 11 : 10, a, v == 1 ? nullptr : &ink); if (v != 2) tinyFit(r.text + " WEBRING", mid, h * .46f, tw, h * .28f, a, v == 1 ? nullptr : &ink);
    static const char* const L[] = { "Prev", "Random", "Next" }; C4 lk = lum(avg) > .45f ? hex(0x0000E0) : hex(0x80C8FF); int hot = (int)(t * 3); for (int i = 0; i < 3; i++) { float x = mid + (i - 1) * std::min(48.f, tw * .34f); C4 c = i == hot ? (lum(avg) > .45f ? hex(0xE00000) : hex(0xFFFF00)) : lk; Small m = smallText(L[i], 7, 10); if (m.w > tw * .36f) continue; float y = h - bo - h * .13f; tiny(L[i], 7, 10, x, y, c); rect(floorf(x - m.w / 2.f), y + 6, (float)m.w, 1, c); } border(r[R_BORDER], 0, 0, w, h);
}
void Fx::avatar() {
    int v = r[R_LAYOUT], look = r[R_LOOK], mv = r[R_MOTION], im = lm(mv) || mv == MV_BLINK ? 0 : mv; float w = (float)W, h = (float)H; int b = r[R_BG] == B_NONE ? B_GRAD : r[R_BG]; C4 wt = hex(0xFFFFFF);
    if (v == 3) { float q = std::min(w, h) / 2 - 1; Path p = pEll(w / 2, h / 2, q, q, 60); shape(p, sty(F_FLAT, pal[5], wt, pal[5], .5f)); Reg g = fillPath(p, out(), cv.w, cv.h, 0, false); if (g.ok()) drawBg(cv, S, b, 0, 0, (float)cv.w, (float)cv.h, t, pal, seed(), &g); group(w / 2, h / 2, q * 1.36f, look, im); Path ring = pEll(w / 2, h / 2, q - 2, q - 2, 60); shape(stroke(ring, 4, true), sty(F_BEVEL, pal[1], pal[2], edge(pal[1]), .5f)); return; }
    bg(b, 0, 0, w, h); float nh = v == 1 ? std::max(12.f, floorf(h * .2f)) : 0; if (v == 2) { Path p; p.c.push_back({ { w, 0 }, { w, h }, { 0, h } }); shape(p, sty(F_FLAT, pal[1], wt, wt, 0)); Path l; l.c.push_back({ { 0, h }, { w, 0 } }); shape(stroke(l, 2), sty(F_FLAT, pal[4], wt, wt, 0)); }
    group(w / 2, (h - nh) / 2, std::min(w, h - nh) * .84f, look, im); if (nh > 0) { rect(0, h - nh, w, nh, pal[1]); C4 c = on(pal[1]); if (mv != MV_BLINK || t < .6f) tinyFit(r.text, w / 2, h - nh / 2 - 1, w - 10, nh - 4, c); } else if (v == 0 && h >= 80) { C4 c = on(bgAvg(b)), o = edge(c); tinyFit(r.text, w / 2, h - 11, w - 14, 11, c, &o); } border(r[R_BORDER] == BR_NONE ? BR_LINE : r[R_BORDER], 0, 0, w, h);
}
void Fx::ticket() {
    int v = r[R_LAYOUT], look = r[R_LOOK], fl = r[R_FILL], mv = r[R_MOTION], im = lm(mv) || mv == MV_BLINK ? 0 : mv, wm = lm(mv) ? mv : 0; if (fl == F_FIRE || fl == F_BLOOD || fl == F_NEON) fl = F_FLAT; float w = (float)W, h = (float)H, cut_ = floorf(w * .74f); C4 paper = v == 1 ? pal[1] : v == 2 ? hex(0xF8F8F0) : mixc(pal[4], pal[3], .25f), a = on(paper), k = lum(paper) > .45f ? hex(0x181010) : hex(0xFFFFFF), ink = edge(a); char no[16]; snprintf(no, sizeof no, "%06d", hi(71, 999999));
    rect(1, 1, w - 2, h - 2, paper); if (v == 3) { bg(r[R_BG] == B_NONE ? B_GRAD : r[R_BG], 1, 1, cut_ - 1, h - 2); C4 av = bgAvg(r[R_BG] == B_NONE ? B_GRAD : r[R_BG]); a = on(av); ink = edge(a); k = a; } else if (v == 0 || v == 1) for (int e = 4; e < 7; e += 2) { rect(e + 3.f, (float)e, cut_ - 2 * e - 3, 1, k); rect(e + 3.f, h - 1 - e, cut_ - 2 * e - 3, 1, k); rect(e + 3.f, (float)e, 1, h - 2 * e, k); rect(cut_ - e, (float)e, 1, h - 2 * e, k); }
    for (float y = 4; y < h - 3; y += 5) rect(cut_, y, 1, 3, mulc(paper, .45f)); float in = v == 2 ? 6.f : 11.f, q = h - 2 * in - 2, tx = in + 2, tw = cut_ - 2 * in - 4;
    if (v == 0) { one(r[R_MOTIF], in + 2 + q / 2, h / 2, q, look, im); tx += q + 3; tw -= q + 3; tinyFit("ADMIT ONE", tx + tw / 2, h * .3f, tw, h * .2f, k); word(r.text, tx, h * .42f, tw, h * .38f, fl, a, mixc(a, paper, .3f), ink, fl == F_FLAT ? 0 : .8f, 0, 0, wm, 0, 1.7f); }
    else if (v == 1) { word(no, tx, h * .2f, tw, h * .36f, F_FLAT, k, k, k, 0, 0, 0, wm, 0, 1.6f); tinyFit(r.text, tx + tw / 2, h * .73f, tw, h * .2f, k); }
    else if (v == 2) { rect(1, 1, w - 2, h * .24f, pal[1]); C4 c = on(pal[1]); tinyFit("BOARDING PASS   " + r.text2, cut_ / 2, 1 + h * .12f, cut_ - 14, h * .2f, c); static const char* const F[] = { "GATE ", "SEAT " }; std::string s[2] = { std::to_string(1 + hi(72, 40)), std::to_string(1 + hi(73, 32)) + (char)('A' + hi(74, 6)) }; word(r.text, 8, h * .3f, cut_ - h * .42f - 14, h * .34f, fl, on(paper), pal[2], edge(on(paper)), 0, 0, 0, wm, -1, 1.6f); for (int i = 0; i < (W < 160 ? 1 : 2); i++) tiny(F[i] + s[i], 2, 9, 8 + i * (cut_ - h * .4f - 8) / 2, h * .8f, k, nullptr, -1); one(r[R_MOTIF], cut_ - h * .24f - 3, h * .62f, h * .5f, look, im); }
    else { one(r[R_MOTIF], cut_ - q * .55f - 4, h / 2, h * .8f, look, im); word(r.text, 9, h * .12f, cut_ - h * .8f - 12, h * .46f, fl, a, pal[2], ink, 1.1f, 0, 0, wm, -1, 1.7f); tiny("LIVE  " + std::string(FINE[hi(75, 20)]), 2, 9, 9, h * .8f, a, &ink, -1); }
    C4 ks = lum(paper) > .45f ? hex(0x181010) : hex(0xFFFFFF); float sx = (cut_ + w) / 2; tinyFit("NO.", sx, h * .24f, w - cut_ - 10, h * .2f, ks); tinyFit(no, sx, h * .46f, w - cut_ - 10, h * .22f, ks); for (int i = 0; i < 12; i++) if (hs(430 + i) < .65f) rect(floorf(sx - 14 + i * 2.4f), h * .64f, hs(450 + i) < .4f ? 2.f : 1.f, h * .22f, ks);
    for (float y : { 0.f, h }) erase(cut_ + .5f, y, 4.5f); if (v == 0 || v == 1) for (float x : { 0.f, w }) for (float y : { 0.f, h }) erase(x, y, 6); if (v == 3 || v == 1) for (float y = 5; y < h; y += 8) { erase(0, y, 2.2f); erase(w, y, 2.2f); }
}
void Fx::card() {
    int v = r[R_LAYOUT], look = r[R_LOOK], fl = r[R_FILL], mv = r[R_MOTION], im = lm(mv) || mv == MV_BLINK ? 0 : mv, wm = lm(mv) ? mv : 0; if (fl == F_FIRE || fl == F_BLOOD || fl == F_NEON) fl = F_BEVEL; float w = (float)W, h = (float)H; int b = r[R_BG] == B_NONE ? B_GRAD : r[R_BG]; C4 wt = hex(0xFFFFFF), k = hex(0x101010); auto pic = [&](float x, float y, float W2, float H2) { rect(x - 1, y - 1, W2 + 2, H2 + 2, k); bg(b, x, y, W2, H2); group(x + W2 / 2, y + H2 / 2, std::min(W2, H2) * .88f, look, im); };
    if (v == 3) { shape(pRect(1, 1, w - 2, h - 2, 6), sty(F_FLAT, hex(0xF4E8C8), wt, k, .6f)); C4 g = hex(0xB08020); shape(stroke(pRect(5, 5, w - 10, h - 10, 3), 1.2f, true), sty(F_FLAT, g, g, g, 0)); static const char* const RN[] = { "0", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII", "XIII", "XIV", "XV", "XVI", "XVII", "XVIII", "XIX", "XX", "XXI" }; tiny(RN[hi(81, 22)], 4, 12, w / 2, 14, k); pic(10, 22, w - 20, h - 46); word(r.text, 9, h - 22, w - 18, 13, F_FLAT, k, k, k, 0, 0, 0, wm, 0, 1.6f); return; }
    C4 fr = v == 2 ? hex(0xE0E0F0) : pal[1]; shape(pRect(1, 1, w - 2, h - 2, 6), sty(v == 2 ? F_HOLO : F_FLAT, fr, pal[2], k, .6f));
    if (v == 1) { pic(6, 6, w - 12, h - 12); Path p; p.c.push_back({ { 6, h * .76f }, { w - 6, h * .7f }, { w - 6, h * .87f }, { 6, h * .93f } }); C4 c = pal[3], a = on(c); shape(p, sty(F_FLAT, c, wt, k, .8f)); word(r.text, 11, h * .745f, w - 22, h * .14f, F_FLAT, a, a, a, 0, 0, 0, wm, 0, 1.7f); shape(pStar(w - 18, 19, 5, 11, 5, .1f), sty(F_GOLD, hex(0xF0C040), wt, k, .8f)); tiny(std::to_string(1 + hi(82, 99)), 2, 9, w - 18, 20, k); return; }
    C4 body = mixc(pal[4], pal[0], .15f), a = on(body), ink = edge(a); rect(6, 6, w - 12, h - 12, body); float ih = h * .46f; tinyFit(r.text, 8 + (w - 50) / 2, 14, w - 50, 12, a); tiny(std::to_string(30 + 10 * hi(83, 12)) + "HP", 2, 9, w - 21, 14, lum(body) > .45f ? hex(0xC01010) : hex(0xFFA0A0)); pic(9, 23, w - 18, ih); float y = 23 + ih + 8; int n = (int)((h - 12 - y) / 11); for (int i = 0; i < std::min(3, n); i++) { std::string s = i == 0 ? r.text2 : FINE[hi(84 + i, 20)]; while (s.size() > 2 && smallText(s, 7, 9).w > w - 42) s.pop_back(); tiny(s, 7, 9, 10, y + i * 11, a, nullptr, -1); tiny(std::to_string(10 * (1 + hi(90 + i, 12))), 2, 9, w - 17, y + i * 11, a); }
    if (v == 2) { float q = t * (w + h) * 1.2f - h * .1f; each(9, 23, w - 18, ih, [&](C4& c, float X, float Y) { float d = X + Y * .8f - q; C4 z = hsv((X - Y) / 40 + t, .7f, 1); float m = .16f + (fabsf(d) < 9 ? .4f : 0); c = { mixf(c.r, z.r, m), mixf(c.g, z.g, m), mixf(c.b, z.b, m), c.a }; }); }
}

// ------------------------------------------------------------------ effects on the finished frame
static void postFx(std::vector<u32>& o, int W, int H, int mv, int fi, float t, int seed) {
    std::vector<u32> q = o; auto at_ = [&](int x, int y) -> u32 { return x < 0 || y < 0 || x >= W || y >= H ? 0 : q[(size_t)y * W + x]; }; auto dim = [](u32 c, float k) { u32 v = c & 0xFF000000u; for (int s = 0; s < 24; s += 8) v |= (u32)std::min(255.f, (c >> s & 255) * k) << s; return v; };
    if (mv == MV_VHS || mv == MV_RGB) {   // these two only shift sideways, so they work row by row
        int d = 1 + (int)roundf(2.4f * fabsf(sinf(TAU * t)));
        for (int y = 0; y < H; y++) {
            const u32* row = &q[(size_t)y * W]; u32* out = &o[(size_t)y * W]; auto get = [&](int x) -> u32 { return x < 0 || x >= W ? 0u : row[x]; }; float band = fractf((float)y / H - t); bool torn = band < .1f; int dx = (int)roundf(1.2f * sinf(y * .23f + TAU * t)); if (torn) dx += (int)((hashf(y, fi, seed) - .3f) * 9);
            for (int x = 0; x < W; x++) {
                if (mv == MV_RGB) { u32 a = get(x - d), b = get(x), c = get(x + d); out[x] = (a | b | c) >> 24 ? 0xFF000000u | (a & 0xFF0000) | (b & 0xFF00) | (c & 0xFF) : 0u; continue; }
                u32 b = get(x + dx); if (b >> 24) { u32 e = get(x + dx + 2); if (e >> 24) b = (b & 0xFF00FFFFu) | (e & 0xFF0000); b = dim(b, y & 1 ? .8f : 1.f); if (torn && hashf(x / 3, y, fi + 9) > .72f) b = 0xFFE8E8E8u; } out[x] = b;
            }
        }
        return;
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        u32& p = o[(size_t)y * W + x];
        switch (mv) {
        case MV_PIXEL: { int n = 1 + (int)roundf(8 * std::max(0.f, cosf(TAU * t))); p = at_(std::min(W - 1, x / n * n + n / 2), std::min(H - 1, y / n * n + n / 2)); break; }
        case MV_RIPPLE: p = at_(x + (int)roundf(2.4f * sinf(TAU * (y / 20.f - t))), y + (int)roundf(1.6f * sinf(TAU * (x / 26.f + t)))); break;
        case MV_STROBE: if (t >= .5f && p >> 24) p ^= 0xFFFFFF; break;   // once per loop on purpose, faster flashing is no fun for anybody
        case MV_FADE: if (BAYER[y & 7][x & 7] >= 10 + 58 * (.5f + .5f * cosf(TAU * t))) p = 0; break;
        case MV_WIPE: { float k = smooth(-.05f, .6f, t) * (W + 14); if (x > k) p = 0; else if (x > k - 3 && p >> 24 && t < .6f) p = 0xFFFFFFFFu; break; }
        case MV_MELT: { float k = std::max(0.f, (t - .3f) / .7f); int dy = (int)(k * k * H * .85f * (.35f + hashf(x / 3, 1, seed))); p = at_(x, y - dy); break; }
        }
    }
}
