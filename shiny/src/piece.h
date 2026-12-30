// piece.h - the thing being made. A ring (or a pendant's hoop) is a grid of surface cells: each has its own polish and
// grime, each of its 128 sections has its own temperature, out-of-roundness and leftover solder. Units are centimeters.
#pragma once
#include "gem.h"
#include "ui.h"

struct Metal { const char* name; vec3 c; int price, tier, tone; float flow, melt; };   // tone: 0 white, 1 yellow, 2 rose
static const Metal METALS[] = {
    { "Sterling silver", { .93f, .92f, .89f }, 14, 0, 0, 720, 893 }, { "Yellow gold", { 1.0f, .73f, .30f }, 90, 1, 1, 750, 905 }, { "Rose gold", { .97f, .60f, .45f }, 85, 1, 2, 740, 900 },
    { "White gold", { .80f, .77f, .71f }, 110, 2, 0, 780, 960 }, { "Platinum", { .74f, .73f, .72f }, 210, 2, 0, 1400, 1768 },
};
static const int NMETAL = 5; static const char* TONE_NAME[3] = { "white", "yellow", "rose" };
enum { PR_COURT, PR_FLAT, PR_KNIFE, PR_ROUND, PR_TWIST, NPROF }; static const char* PROF_NAME[NPROF] = { "Court", "Flat", "Knife edge", "Round wire", "Twist" };
enum { SET_4, SET_6, SET_BEZEL, NSET }; static const char* SET_NAME[NSET] = { "Four claw", "Six claw", "Bezel" };
static const int RN = 128, RM = 18, MAXBURN = 420, NSTRAY = 120;

struct Piece {
    int pendant, metal, profile, setting, gem, cut; float size, w, t, rg; char eng[12];
    bool hasGem, hasHead; float gap; float bend[8], worn[8]; float tiltX, tiltY; float dirtGem;
    float dev[RN], bump[RN], heat[RN]; u8 rough[RN][RM], grime[RN][RM]; u8 burn[MAXBURN]; float stray[NSTRAY][2]; int nstray; Stone stone; float q;
};
static float ringID(float size) { return 1.163f + .08128f * size; }                  // US size to inside diameter, cm
static float blankLen(float size, float t) { return PI * (ringID(size) + t) * 10; }   // the strip you need, mm
static float innerR(const Piece& p) { return p.pendant ? p.rg + .30f : ringID(p.size) * .5f; }
static float outerR(const Piece& p) { return innerR(p) + p.t; }

static void profileAt(int prof, float a, float& u, float& v) {   // cross-section, a = 0 is outward, both in -1..1
    float c = cosf(a), s = sinf(a), pu = 2, pv = 2; switch (prof) { case PR_COURT: pu = c > 0 ? 2.3f : 3.5f; pv = pu; break; case PR_FLAT: pu = pv = 7; break; case PR_KNIFE: pu = pv = c > 0 ? 1.15f : 4; break; case PR_TWIST: pu = pv = 5; break; }
    float k = powf(powf(fabsf(c), pu) + powf(fabsf(s), pv), -1 / pu); u = c * k; v = s * k;
}
static void sectionDims(const Piece& p, float th, float& hw, float& ht) { hw = p.w * .5f; ht = p.t * .5f; if (p.profile == PR_ROUND || p.profile == PR_TWIST) hw = ht = p.t * .62f; else if (!p.pendant) { float k = .5f + .5f * cosf(th); hw *= lerpf(.80f, 1.0f, k); } }
struct RingGrid { vec3 p[RN + 1][RM + 1], n[RN + 1][RM + 1]; };
static vec3 ringPoint(const Piece& p, float th, float a, float dev, float bump) {
    static float tab[NPROF][RM][2]; static bool made = false; if (!made) { made = true; for (int q = 0; q < NPROF; q++) for (int k = 0; k < RM; k++) profileAt(q, k * TAU / RM, tab[q][k][0], tab[q][k][1]); }   // a is always one of the RM grid angles
    int ka = (int)(a / TAU * RM + .5f) % RM; float u = tab[p.profile][ka][0], v = tab[p.profile][ka][1], hw, ht; sectionDims(p, th, hw, ht); u *= ht; v *= hw; if (p.profile == PR_TWIST) { float q = th * 7, c = cosf(q), s = sinf(q), uu = u * c - v * s; v = u * s + v * c; u = uu; }
    float grow = bump * smooth(-.2f, .5f, cosf(a)) + bump * .25f; float r = innerR(p) + p.t * .5f + dev + u + grow; return V(sinf(th) * r, cosf(th) * r, v * (1 + bump * 1.5f));
}
static void buildGrid(const Piece& p, RingGrid& g) {
    for (int i = 0; i <= RN; i++) for (int k = 0; k <= RM; k++) { int ii = i % RN; g.p[i][k] = ringPoint(p, i * TAU / RN, k * TAU / RM, p.dev[ii], p.bump[ii]); }
    for (int i = 0; i <= RN; i++) for (int k = 0; k <= RM; k++) { int a = (i + 1) % RN, b = (i + RN - 1) % RN, c = (k + 1) % RM, d = (k + RM - 1) % RM, ii = i % RN, kk = k % RM; g.n[i][k] = norm(cross(g.p[a][kk] - g.p[b][kk], g.p[ii][c] - g.p[ii][d])) * -1.f; }
}
static float thetaDist(float a, float b) { return fabsf(wrapAngle(a - b)); }

// ---------------------------------------------------------------- the setting. Head space: z up through the stone, origin on the band
struct HeadInfo { X3 x; float hg; int n; };
static float outlineR(int cut, float az) { if (cut == CUT_STEP) { static const float D[8] = { .74f, 1.06f, 1.0f, 1.06f, .74f, 1.06f, 1.0f, 1.06f }; float r = 9; for (int i = 0; i < 8; i++) { float c = cosf(az - i * TAU / 8); if (c > .05f) r = tmin(r, D[i] / c); } return r; } if (cut == CUT_TRILL) { float r = 9; for (int i = 0; i < 6; i++) { float c = cosf(az - i * TAU / 6); if (c > .05f) r = tmin(r, (i & 1 ? 1.0f : .62f) / c); } return r; } return 1; }
static int prongCount(const Piece& p) { return p.setting == SET_BEZEL ? 8 : p.cut == CUT_TRILL ? (p.setting == SET_6 ? 6 : 3) : p.setting == SET_6 ? 6 : 4; }
static float prongAz(const Piece& p, int k) { int n = prongCount(p); if (p.setting == SET_BEZEL) return k * TAU / 8; if (p.cut == CUT_TRILL) return n == 3 ? (k + .5f) * TAU / 3 : (k + .5f) * TAU / 6; if (p.cut == CUT_STEP && n == 4) { static const float A[4] = { .87f, PI - .87f, PI + .87f, -.87f }; return A[k]; } return (k + .5f) * TAU / n; }
static float pavDepth(const Piece& p) { return p.cut == CUT_ROSE ? .12f : p.cut == CUT_STEP ? .82f : p.cut == CUT_TRILL ? .75f : .94f; }
static HeadInfo headOf(const Piece& p) { HeadInfo h; h.n = prongCount(p); h.hg = pavDepth(p) * p.rg + (p.cut == CUT_ROSE ? .12f : .06f); if (p.pendant) { h.x = xid(); h.x.p = V(0, 0, -h.hg * .45f); } else { h.x.x = V(1, 0, 0); h.x.y = V(0, 0, -1); h.x.z = V(0, 1, 0); h.x.p = V(0, outerR(p) - .02f, 0); } return h; }
static X3 stoneX(const Piece& p) { HeadInfo h = headOf(p); X3 l = xmul(xrx(p.tiltY), xry(p.tiltX)); l.p = V(0, 0, h.hg); return xmul(h.x, l); }
static void prongPath(const Piece& p, int k, vec3* q) { HeadInfo h = headOf(p); float a = prongAz(p, k), R = outlineR(p.cut, a) * p.rg, b = p.bend[k], hw = 1 - .75f * p.worn[k]; vec3 d = V(cosf(a), sinf(a), 0), z = V(0, 0, 1); q[0] = d * (p.rg * .30f) + z * -.04f; q[1] = d * (R * .72f) + z * (h.hg * .52f); q[2] = d * (R + .022f) + z * (h.hg - .01f); float t = b * 1.12f - .10f; vec3 e = z * cosf(t) - d * sinf(t); q[3] = q[2] + z * .035f * hw + e * (.05f * hw); float t2 = b * 1.30f - .10f; q[4] = q[3] + (z * cosf(t2) - d * sinf(t2)) * (.075f * hw); }

static vec3 oldMetal(vec3 c) { return c * .35f + V(.02f, .018f, .015f); }
// draws the whole piece in frame x. hot: show the temperatures
static void drawPiece(FrameDesc& F, MB& m, const Piece& p, const X3& x, bool hot = false, int hlProng = -1, bool gemShield = false) {
    static RingGrid g; buildGrid(p, g); const vec3 mc = METALS[p.metal].c; float gapI = p.gap / TAU * RN; float s = len(x.x);
    static Vtx vv[RN + 1][RM + 1]; for (int i = 0; i <= RN; i++) for (int k = 0; k <= RM; k++) { int ii = i % RN, kk = k % RM; float gr = p.grime[ii][kk] / 255.f, ro = p.rough[ii][kk] / 255.f; vec3 c = mix(mc * (1 - .22f * ro), V(.055f, .045f, .03f), gr * .93f); float T = hot ? clampf((p.heat[ii] - 520) / 900, 0, 1) : 0; if (hot && p.metal != 4) T = clampf((p.heat[ii] - 430) / 560, 0, 1);
        vv[i][k] = MB::raw(x.pt(g.p[i][k]), norm(x.dir(g.n[i][k])), c, clampf(.045f + ro * .62f + gr * .35f, 0, 1), 1 - gr * .8f, T, K_METAL, i * TAU / RN * outerR(p), k * TAU / RM * .12f); }
    for (int i = 0; i < RN; i++) { float d = fabsf(i + .5f - RN * .5f); if (d < gapI) continue; for (int k = 0; k < RM; k++) m.quad(vv[i][k], vv[i + 1][k], vv[i + 1][k + 1], vv[i][k + 1]); }
    if (gapI > .5f) for (int side = -1; side <= 1; side += 2) { int i = clampi((int)floorf(RN * .5f + side * gapI + (side > 0 ? .5f : .49f)), 0, RN); Vtx c = vv[i][0]; vec3 ce = V(0, 0, 0); for (int k = 0; k < RM; k++) ce += g.p[i][k] * (1.f / RM); vec3 n = norm(x.dir(V(cosf(i * TAU / RN), -sinf(i * TAU / RN), 0))); auto Q = [&](vec3 q) { Vtx r = MB::raw(x.pt(q), n, mc * .85f, .4f, 1, 0, K_METAL, q.x, q.y); return r; }; (void)c; for (int k = 0; k < RM; k++) m.tri(Q(ce), Q(g.p[i][k]), Q(g.p[i][k + 1])); }
    // engraving: the strokes the laser really burned
    if (p.eng[0]) {
        float hgt = p.w * .42f, u = hgt * .1f, tw = Ui::strokes(p.eng, hgt), X = -tw / 2; int bi = 0; float R = outerR(p); auto on = [&](float px, float py) { float th = PI - px / R, hw, ht, best = 1; sectionDims(p, th, hw, ht); float v = clampf(py / hw, -.98f, .98f); float e = p.profile == PR_COURT ? 2.3f : p.profile == PR_FLAT ? 7.f : 1.15f; best = powf(1 - powf(fabsf(v), e), 1 / e); int ii = ((int)(th / TAU * RN + .5f) + RN) % RN; float r = innerR(p) + p.t * .5f + ht * best + p.dev[ii] + p.bump[ii] + .003f; return V(sinf(th) * r, cosf(th) * r, py); };
        for (const char* t = p.eng; *t; t++) { const Glyph* G; float k = glyphOf(*t, G) * u; for (auto& S : G->s) for (size_t i = 0; i + 1 < S.p.size(); i++) { vec2 a = S.p[i], b = S.p[i + 1]; float L = sqrtf((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y)); int n = tmax(1, (int)(L / 1.3f + .5f)); for (int j = 0; j < n; j++) { float d = bi < MAXBURN ? p.burn[bi] / 100.f : 0; bi++; if (d < .12f) continue; auto P2 = [&](float f) { return V2(X + lerpf(a.x, b.x, f) * k, lerpf(a.y, b.y, f) * k - hgt * .5f); }; vec2 q0 = P2(j / (float)n), q1 = P2((j + 1.f) / n); float dx = q1.x - q0.x, dy = q1.y - q0.y, l = sqrtf(dx * dx + dy * dy) + 1e-6f, w = .0055f * tmin(1.7f, .6f + .5f * d); dx *= w / l; dy *= w / l; m.t = mat(mix(mc * .16f, V(.012f, .009f, .007f), clampf(d, 0, 1)), .7f, .3f); X3 km = m.m; m.m = x; m.quad(m.mk(on(q0.x - dx + dy, q0.y - dy - dx), V(0, 0, 1), 0, 0), m.mk(on(q1.x + dx + dy, q1.y + dy - dx), V(0, 0, 1), 0, 0), m.mk(on(q1.x + dx - dy, q1.y + dy + dx), V(0, 0, 1), 0, 0), m.mk(on(q0.x - dx - dy, q0.y - dy + dx), V(0, 0, 1), 0, 0)); m.m = km; } } X += (G->w * k + 2.5f * u); }
        m.t = mat(V(.05f, .035f, .025f), .8f, .2f); X3 km = m.m; m.m = x; for (int i = 0; i < p.nstray; i++) { float a = p.stray[i][0], b = p.stray[i][1], e = .007f; m.quad(m.mk(on(a - e, b - e), V(0, 0, 1), 0, 0), m.mk(on(a + e, b - e), V(0, 0, 1), 0, 0), m.mk(on(a + e, b + e), V(0, 0, 1), 0, 0), m.mk(on(a - e, b + e), V(0, 0, 1), 0, 0)); } m.m = km;   // scorch marks from firing off the line
    }
    float Ro = 0, Gr = 0; for (int k = 0; k < RM; k++) for (int i = 0; i < 6; i++) { Ro += p.rough[i][k]; Gr += p.grime[i][k]; } Ro /= 255.f * 6 * RM; Gr /= 255.f * 6 * RM; Mat pm = mat(mix(mc, V(.055f, .045f, .03f), Gr * .8f), .06f + .5f * Ro + .3f * Gr, 1 - Gr * .7f, K_METAL, hot ? clampf((p.heat[0] - 430) / (p.metal == 4 ? 1100.f : 560.f), 0, 1) : 0); X3 keep = m.m;
    if (p.pendant) { m.m = x; m.use(pm); float R = outerR(p); m.torus(V(0, R + .10f, 0), V(1, 0, 0), .12f, .032f, 28); m.torus(V(0, R + .01f, 0), V(0, 0, 1), .05f, .025f, 20); }
    if (p.hasHead) {
        HeadInfo h = headOf(p); m.m = xmul(x, h.x); m.use(pm); if (p.setting == SET_BEZEL) {
            const int S = 48; auto row = [&](int j, int r, vec3& P) { float a = j * TAU / S, R = outlineR(p.cut, a) * p.rg + .012f, fk = a / TAU * 8; int k0 = (int)fk % 8, k1 = (k0 + 1) % 8; float b = lerpf(p.bend[k0], p.bend[k1], smooth(0, 1, fk - floorf(fk))), worn = lerpf(p.worn[k0], p.worn[k1], fk - floorf(fk)); vec3 d = V(cosf(a), sinf(a), 0); float L = .10f * (1 - .7f * worn), t0 = b * 1.15f; switch (r) { case 0: P = d * (R * .45f) + V(0, 0, -.05f); break; case 1: P = d * (R + .035f) + V(0, 0, h.hg * .45f); break; case 2: P = d * (R + .038f) + V(0, 0, h.hg); break; case 3: P = d * (R + .038f - sinf(t0) * L) + V(0, 0, h.hg + cosf(t0) * L); break; case 4: P = d * (R + .004f - sinf(t0) * L) + V(0, 0, h.hg + cosf(t0) * L - .004f); break; default: P = d * R + V(0, 0, h.hg); } };
            for (int r = 0; r < 5; r++) for (int j = 0; j < S; j++) { vec3 a, b, c, d; row(j, r, a); row(j + 1, r, b); row(j + 1, r + 1, c); row(j, r + 1, d); vec3 a0, d0, b1, c1; row(j + S - 1, r, a0); row(j + S - 1, r + 1, d0); row(j + 2, r, b1); row(j + 2, r + 1, c1); vec3 n0 = norm(cross(b - a0, d - a)), n1 = norm(cross(b1 - a, c - b)); m.quad(m.mk(a, n0, 0, 0), m.mk(b, n1, .1f, 0), m.mk(c, n1, .1f, .1f), m.mk(d, n0, 0, .1f)); }
        } else { m.torus(V(0, 0, h.hg * .42f), V(0, 0, 1), p.rg * .60f, .024f, 36); for (int k = 0; k < h.n; k++) { vec3 q[5]; prongPath(p, k, q); float r0 = .036f, rr[5] = { r0 * .9f, r0, r0, r0 * (.95f), r0 * .85f }; Mat mm = pm; if (k == hlProng) { mm.c = mix(mm.c, V(1, .8f, .4f), .5f); mm.heat = tmax(mm.heat, .12f); } m.use(mm); m.tube(q, 5, rr, 10); } }
        if (p.pendant) { m.use(pm); m.m = x; int n = p.setting == SET_BEZEL ? 4 : h.n; for (int k = 0; k < n; k++) { float a = p.setting == SET_BEZEL ? k * TAU / 4 + .785f : prongAz(p, k); vec3 d = V(cosf(a), sinf(a), 0); m.rod(d * (p.rg * .55f) + V(0, 0, h.x.p.z + h.hg * .42f), d * (innerR(p) + p.t * .4f), .030f, .036f); } }
    }
    m.m = keep;
    if (p.hasGem) { X3 sx = xmul(x, stoneX(p)); drawStone(F, p.stone, X3{ norm(sx.x), norm(sx.y), norm(sx.z), sx.p }, p.rg * s, -1, 0, p.dirtGem); if (gemShield) { m.m = X3{ norm(sx.x), norm(sx.y), norm(sx.z), sx.p }; m.use(mat(V(.75f, .80f, .82f), .5f)); m.sphere(V(0, 0, .03f), p.rg * 1.12f * s, 18); m.m = keep; } }
}
static void setAll(Piece& p, float rough, float grime, u32 seed) { for (int i = 0; i < RN; i++) for (int k = 0; k < RM; k++) { float a = i * TAU / RN, n = vnoise(cosf(a) * 4 + 9, sinf(a) * 4 + 9 + k * .55f, seed) * .7f + vnoise(i * .7f, k * 1.3f, seed + 5) * .3f; p.rough[i][k] = (u8)(clampf(rough * (.75f + .5f * n), 0, 1) * 255); p.grime[i][k] = (u8)(clampf(grime * smooth(.25f, .70f, n) + grime * .15f, 0, 1) * 255); } }
static Piece blankPiece() { Piece p; memset(&p, 0, sizeof p); p.size = 7; p.w = .40f; p.t = .17f; p.rg = .36f; return p; }
static int burnPoints(const char* eng) { int n = 0; for (const char* t = eng; *t; t++) { const Glyph* G; glyphOf(*t, G); for (auto& S : G->s) for (size_t i = 0; i + 1 < S.p.size(); i++) { float dx = S.p[i + 1].x - S.p[i].x, dy = S.p[i + 1].y - S.p[i].y; n += tmax(1, (int)(sqrtf(dx * dx + dy * dy) / 1.3f + .5f)); } } return n; }
