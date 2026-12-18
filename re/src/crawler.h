// crawler.h - the ossuary crawler: a bare skeleton torso and skull carried on four long jointed legs, walking on its two
// bony hands in front, a knot of glowing red veins in its chest. Built PS1-style: rigid textured boxes and two small lathed
// meshes (skull, heart), one 8-bit 256x128 atlas, everything posed procedurally (2-bone IK to feet planted on a tripod gait).
#pragma once
#include "actor.h"
#include "model.h"

static inline mat3 colsMat(vec3 X, vec3 Y, vec3 Z) { mat3 r; r.m[0][0] = X.x; r.m[1][0] = X.y; r.m[2][0] = X.z; r.m[0][1] = Y.x; r.m[1][1] = Y.y; r.m[2][1] = Y.z; r.m[0][2] = Z.x; r.m[1][2] = Z.y; r.m[2][2] = Z.z; return r; }
// a frame whose +y runs along d, +z as close to 'hint' as it can get
static inline mat3 alongY(vec3 d, vec3 hint) {
    vec3 Y = norm(d); vec3 X = cross(Y, hint); if (len(X) < 1e-3f) X = cross(Y, V(1, 0, 0)); if (len(X) < 1e-3f) X = cross(Y, V(0, 0, 1)); X = norm(X); vec3 Z = cross(X, Y); return colsMat(X, Y, Z);
}
struct CMesh { std::vector<vec3> v, n; std::vector<HeadFace> f; };

// goochie's low-poly human skull (models\low_poly_human_skull.glb next to the exe, read at run time like the props):
// both monsters wear it. Scaled so its crown sits at 'top' and its chin at 'chin' (skull space: +y up, face toward -z),
// its colour texture resampled into the atlas rect r. False when the file isn't there (the lathed skull stays).
static const char* SKULL_GLB = "PSX_BoneSkull.obj";   /* StarkCrafts' PSX bone skull (goochie's pick), its 128px texture as PSX_BoneSkull.png */
// the skull model's bone colour: its texture sampled at every triangle's middle, weighted by area (only the texels the
// model actually uses, not the empty parts of the sheet). False when there's no skull model.
static bool skullTone(vec3& out) {
    const Model* md = g_models.get(SKULL_GLB); if (!md || !md->ok) return false; vec3 s = V(0, 0, 0); float wsum = 0;
    for (auto& t : md->tris) { if (t.img < 0) continue; float a = len(cross(t.p[1] - t.p[0], t.p[2] - t.p[0])); if (a <= 0) continue;
        for (int k = 0; k < 4; k++) { float b0 = k == 3 ? 1 / 3.0f : k == 0 ? .6f : .2f, b1 = k == 3 ? 1 / 3.0f : k == 1 ? .6f : .2f, b2 = 1 - b0 - b1;
            vec3 c = g_models.sample(t.img, t.uv[0][0] * b0 + t.uv[1][0] * b1 + t.uv[2][0] * b2, t.uv[0][1] * b0 + t.uv[1][1] * b1 + t.uv[2][1] * b2);
            if (c.x + c.y + c.z < .25f) continue; s += c * a; wsum += a; } }   // skip the black of sockets and gaps
    if (wsum <= 0) return false; out = s * (1 / wsum); return true;
}
static bool skullFromGlb(CMesh& m, ZPaint& P, ARect r, float chin, float top, vec3 eyes[2], float flip = 1) {
    const Model* md = g_models.get(SKULL_GLB); if (!md || !md->ok) return false;
    float H = md->mx.y - md->mn.y; if (H < 1e-6f) return false; float k = (top - chin) / H;
    int img = -1; for (auto& t : md->tris) if (t.img >= 0) { img = t.img; break; }
    for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) {
        vec3 c = img >= 0 ? g_models.sample(img, (x + .5f) / r.w, (y + .5f) / r.h) : md->tris[0].tint; P.at(r.x + x, r.y + y) = c; }
    m.v.clear(); m.n.clear(); m.f.clear();
    auto U = [&](float u) { u -= floorf(u); return (u8)tclamp((int)(r.x + u * r.w), r.x, r.x + r.w - 1); };
    auto Vv = [&](float v) { v -= floorf(v); return (u8)tclamp((int)(r.y + v * r.h), r.y, r.y + r.h - 1); };
    auto X = [&](vec3 p) { return V(p.x * k * flip, chin + p.y * k, p.z * k * flip); };   // flip -1: turned round so the face looks down -z
    for (auto& t : md->tris) { HeadFace f; f.n = 3; int b = (int)m.v.size();
        for (int j = 0; j < 3; j++) { m.v.push_back(X(t.p[j])); m.n.push_back(norm(V(t.n[j].x * flip, t.n[j].y, t.n[j].z * flip))); f.v[j] = b + j; f.u[j] = U(t.uv[j][0]); f.vv[j] = Vv(t.uv[j][1]); }
        f.v[3] = f.v[2]; f.u[3] = f.u[2]; f.vv[3] = f.vv[2];
        vec3 a = m.v[b], bb = m.v[b + 1], c = m.v[b + 2]; vec3 nn = cross(bb - a, c - a); if (len(nn) < 1e-12f) continue; nn = norm(nn);
        if (dot(nn, m.n[b] + m.n[b + 1] + m.n[b + 2]) < 0) { std::swap(f.v[1], f.v[2]); std::swap(f.u[1], f.u[2]); std::swap(f.vv[1], f.vv[2]); f.v[3] = f.v[2]; f.u[3] = f.u[2]; f.vv[3] = f.vv[2]; nn = nn * -1.0f; }
        f.nrm = nn; m.f.push_back(f); }
    // the eye sockets: about 60% up from the chin, a little in from the sides, near the front of the face
    float w = (md->mx.x - md->mn.x) * k, d = (md->mx.z - md->mn.z) * k; for (int s = 0; s < 2; s++) eyes[s] = V((s ? 1 : -1) * w * .2f, chin + (top - chin) * .6f, -d * .34f);
    return true;
}

static const ARect CR_SKULL = { 0, 0, 128, 64 }, CR_BONE = { 128, 0, 32, 64 }, CR_RIB = { 160, 0, 32, 32 }, CR_JAW = { 160, 32, 32, 32 }, CR_CORE = { 192, 0, 64, 64 },
    CR_VERT = { 0, 64, 32, 32 }, CR_HAND = { 32, 64, 32, 32 }, CR_PELV = { 64, 64, 32, 32 }, CR_CLAW = { 96, 64, 32, 32 }, CR_STERN = { 128, 64, 32, 64 };

struct Crawler {
    psx::Tex atlas; CMesh skull, heart; float skullTop = .26f; static constexpr float SKS = 1.38f;   // the skull is oversized, as in the drawing
    // per-draw context
    psx::OT* ot = 0; psx::Gte* g = 0; const psx::LightRig* L = 0;
    vec3 eye[2], eyeFwd;   // where the eyes were on the last draw (the engine lights them)
    bool glb = false; vec3 glbEye[2];   // wearing the skull model (it has its own jaw): where its sockets are in skull space
    static constexpr float SKULL_FLIP = -1;   // -1 turns the model round (its face has to look down -z)

    // a lathed mesh: rings bottom to top (y, rx, rz, z offset), SEG around, a pole on top; UVs wrap the cylinder into r
    template <class Tweak> static void lathe(CMesh& m, const float (*rg)[4], int nr, int SEG, float poleY, ARect r, Tweak tweak) {
        m.v.clear(); m.n.clear(); m.f.clear(); float y0 = rg[0][0], y1 = poleY;
        for (int i = 0; i < nr; i++) for (int j = 0; j < SEG; j++) { float th = -PI + j * 2 * PI / SEG; vec3 p = V(sinf(th) * rg[i][1], rg[i][0], -cosf(th) * rg[i][2] + rg[i][3]); tweak(i, j, th, p); m.v.push_back(p); }
        m.v.push_back(V(0, poleY, rg[nr - 1][3])); int pole = (int)m.v.size() - 1;
        auto U = [&](int j) { float th = -PI + j * 2 * PI / SEG; return (u8)tclamp((int)(r.x + r.w / 2 + th / PI * (r.w / 2 - .5f)), r.x, r.x + r.w - 1); };
        auto Vv = [&](float y) { return (u8)tclamp((int)(r.y + (1 - (y - y0) / (y1 - y0)) * (r.h - 1)), r.y, r.y + r.h - 1); };
        for (int i = 0; i + 1 < nr; i++) for (int j = 0; j < SEG; j++) { HeadFace f; f.n = 4; int j1 = (j + 1) % SEG; f.v[0] = (i + 1) * SEG + j; f.v[1] = (i + 1) * SEG + j1; f.v[2] = i * SEG + j; f.v[3] = i * SEG + j1;
            f.u[0] = U(j); f.u[1] = U(j + 1); f.u[2] = U(j); f.u[3] = U(j + 1); f.vv[0] = f.vv[1] = Vv(rg[i + 1][0]); f.vv[2] = f.vv[3] = Vv(rg[i][0]); m.f.push_back(f); }
        for (int j = 0; j < SEG; j++) { HeadFace f; f.n = 3; int j1 = (j + 1) % SEG; f.v[0] = pole; f.v[1] = (nr - 1) * SEG + j; f.v[2] = (nr - 1) * SEG + j1; f.v[3] = pole;
            f.u[0] = (u8)((U(j) + U(j + 1)) / 2); f.u[1] = U(j); f.u[2] = U(j + 1); f.u[3] = f.u[0]; f.vv[0] = (u8)r.y; f.vv[1] = f.vv[2] = Vv(rg[nr - 1][0]); f.vv[3] = (u8)r.y; m.f.push_back(f); }
        vec3 ctr = V(0, (y0 + y1) * .5f, 0); m.n.assign(m.v.size(), V(0, 0, 0));
        for (auto& f : m.f) { vec3 a = m.v[f.v[0]], b = m.v[f.v[1]], c = m.v[f.v[2]]; vec3 nn = cross(b - a, c - a); if (len(nn) < 1e-9f) nn = (a - ctr); nn = norm(nn); vec3 mid = (a + b + c) * (1.0f / 3); if (dot(nn, mid - ctr) < 0) nn = nn * -1.0f; f.nrm = nn; for (int q = 0; q < f.n; q++) m.n[f.v[q]] += nn; }
        for (auto& v : m.n) v = norm(v);
    }

    void build(psx::TexMgr& tm, int tpx, int tpy) {
        // the skull: a big cranium, the face narrowing to the upper jaw, deep sockets, cheekbones
        static const float SK[8][4] = { { 0, .052f, .07f, .02f }, { .035f, .058f, .082f, -.012f }, { .07f, .076f, .094f, -.008f }, { .11f, .084f, .1f, 0 },
            { .15f, .09f, .106f, .01f }, { .19f, .092f, .112f, .02f }, { .225f, .076f, .094f, .025f }, { .25f, .042f, .052f, .025f } };
        lathe(skull, SK, 8, 12, skullTop, CR_SKULL, [](int i, int j, float th, vec3& p) {
            if (cosf(th) > 0 && i >= 3 && i <= 6) p.z += .012f;                         // the back of the skull bulges
            if ((j == 5 || j == 7) && i == 3) p.z += .016f;                             // eye sockets set in
            if ((j == 4 || j == 8) && i == 2) p.x *= 1.1f;                              // cheekbones
            if (j == 6 && i == 4) p.z -= .006f;                                         // brow ridge
            if (i <= 1) p.x *= .86f; });
        for (auto& v : skull.v) v = v * SKS;   // scaled after the UVs are laid out
        // the heart: a knot of meat behind the breastbone
        static const float HT[6][4] = { { -.12f, .02f, .02f, 0 }, { -.08f, .07f, .055f, 0 }, { 0, .095f, .07f, -.01f }, { .07f, .085f, .065f, -.005f }, { .12f, .06f, .045f, 0 }, { .15f, .025f, .02f, 0 } };
        lathe(heart, HT, 6, 10, .16f, CR_CORE, [](int i, int j, float th, vec3& p) { float w = 1 + .18f * sinf(j * 2.3f + i * 1.7f); p.x *= w; p.z *= w; });
        { vec3 c; if (skullTone(c)) { boneCol = c; boneSoft = true; } }   // the bones take the skull model's colour and its smoother, cleaner look
        ZPaint P(91); paint(P);
        glb = skullFromGlb(skull, P, CR_SKULL, -.065f * SKS, skullTop * SKS, glbEye, SKULL_FLIP);   // goochie's skull model, when it's there
        std::vector<u8> idx; u16 pal[256]; medianCut(P.c, idx, pal); atlas = tm.upload8(tpx, tpy, 256, 128, idx.data(), pal);
        // the dying heart: the same atlas through greyer and greyer CLUTs. Only the reds (heart, veins) lose their colour;
        // the bone stays as it is
        for (int k = 0; k < GREYS; k++) { float f = (k + 1) / (float)GREYS; u16 gp[256];
            for (int i = 0; i < 256; i++) { int r = pal[i] & 31, g = pal[i] >> 5 & 31, b = pal[i] >> 10 & 31; bool red = r > 4 && r > g * 1.35f && r > b * 1.35f;
                if (!red) { gp[i] = pal[i]; continue; } float y = (.3f * r + .59f * g + .11f * b) * .85f; auto q = [&](int c) { return tclamp((int)lroundf(c + (y - c) * f), 0, 31); };
                gp[i] = (u16)(q(r) | q(g) << 5 | q(b) << 10 | (pal[i] & 0x8000)); if (gp[i] == 0 && pal[i] != 0) gp[i] = 1 << 10; }
            grey[k] = atlas; tm.clut(gp, 256, grey[k].clutx, grey[k].cluty); }
    }
    static constexpr int GREYS = 4; psx::Tex grey[GREYS]; int texSel = -1;   // -1: the normal atlas, k: grey[k]

    static inline vec3 boneCol = V(.74f, .68f, .54f); static inline bool boneSoft = false;   // set from the skull model when it's there
    static void boneFill(ZPaint& P, ARect r, u32 k, bool shaft) {
        vec3 bone = boneCol;
        for (int y = r.y; y < r.y + r.h; y++) for (int x = r.x; x < r.x + r.w; x++) { int lx = x - r.x, ly = y - r.y;
            float a = P.n((float)x, (float)y, .1f, k), b = P.n((float)x, (float)y, .5f, k + 1, 3);
            vec3 c = boneSoft ? bone * (1.02f + .26f * (a - .5f) + .06f * (b - .45f)) : bone * (.74f + .4f * a + .16f * (b - .45f));   // the skull's bone is smooth: soft blotches, little grain
            float st = P.n((float)x, (float)y, .06f, k + 2); if (st > .56f) c = mix(c, boneSoft ? bone * .62f : V(.36f, .26f, .15f), clampf((st - .56f) * 3, 0, boneSoft ? .45f : .7f));   // staining (darker bone, not brown, to match the skull)
            if (!boneSoft && fabsf(P.n((float)x, (float)y, .2f, k + 3, 3) - .47f) < .008f) c = c * .45f;                                       // hairline cracks
            if (!boneSoft && P.h(x, y, k + 4) > .988f) c = c * .82f;                                                                          // pores
            if (shaft) { c = c * (.72f + .38f * sinf(PI * (lx + .5f) / r.w)); if (ly < 5 || ly > r.h - 6) c = c * 1.12f; else if (ly < 8 || ly > r.h - 9) c = c * .8f; }   // round shaft, knobbed ends
            P.at(x, y) = c; }
    }
    static void line(ZPaint& P, float x0, float y0, float x1, float y1, vec3 col, float a) { int n = (int)(tmax(fabsf(x1 - x0), fabsf(y1 - y0)) + 1); for (int i = 0; i <= n; i++) { float t = (float)i / n; int x = (int)(x0 + (x1 - x0) * t), y = (int)(y0 + (y1 - y0) * t); P.at(x, y) = mix(P.at(x, y), col, a); } }
    void paint(ZPaint& P) {
        boneFill(P, CR_SKULL, 10, false); boneFill(P, CR_BONE, 20, true); boneFill(P, CR_RIB, 30, true); boneFill(P, CR_JAW, 40, false); boneFill(P, CR_VERT, 50, false);
        boneFill(P, CR_HAND, 60, true); boneFill(P, CR_PELV, 70, false); boneFill(P, CR_CLAW, 80, true); boneFill(P, CR_STERN, 90, false);
        auto vOf = [&](float y) { return (1 - y / skullTop) * 63; };
        // skull face (front at u=64)
        for (int s = -1; s <= 1; s += 2) {
            P.mul(64 + s * 25.0f, vOf(.13f), 6, 7, .72f);                                                      // temples
            P.mul(64 + s * 14.0f, vOf(.072f), 6, 3, 1.18f);                                                    // cheekbones catch the light
            P.mul(64 + s * 10.0f, vOf(.125f), 9.5f, 8, .55f);                                                  // socket rims
            P.ell(64 + s * 10.0f, vOf(.125f), 6.5f, 6, V(.05f, .035f, .03f), 1, .45f);                         // the sockets
            P.ell(64 + s * 10.5f, vOf(.12f), 3, 2.6f, V(.01f, .01f, .01f), 1, .4f);
        }
        P.ell(64, vOf(.08f), 2.6f, 4.2f, V(.04f, .03f, .03f), 1, .4f); P.ell(62.5f, vOf(.09f), 1.6f, 2, V(.05f, .04f, .03f), 1, .3f); P.ell(65.5f, vOf(.09f), 1.6f, 2, V(.05f, .04f, .03f), 1, .3f);   // nasal cavity
        { int vg = (int)vOf(.05f), vt0 = (int)vOf(.045f), vt1 = (int)vOf(.012f); for (int x = 50; x <= 78; x++) P.at(x, vg) = P.at(x, vg) * .5f;
          for (int x = 51; x <= 77; x++) for (int y = vt0; y <= vt1; y++) { bool gap = (x - 51) % 3 == 2; float shade = 1 - fabsf(x - 64.0f) / 22; P.at(x, y) = gap ? V(.06f, .04f, .03f) : V(.86f, .80f, .64f) * (.6f + .45f * shade) * (y == vt1 ? .8f : 1.0f); } }   // upper teeth
        for (float x = 18; x < 110; x += .5f) { int y = (int)(9 + 1.6f * sinf(x * 1.9f) + 2 * sinf(x * .13f)); P.at((int)x, y) = P.at((int)x, y) * .5f; }   // a suture across the crown
        line(P, 70, 14, 76, 22, V(.12f, .08f, .05f), .8f); line(P, 76, 22, 74, 28, V(.12f, .08f, .05f), .8f); line(P, 76, 22, 82, 25, V(.12f, .08f, .05f), .6f);   // a crack through the brow
        for (int i = 0; i < 7; i++) { int x = 54 + (int)(P.h(i, 1, 5) * 20), L = 3 + (int)(P.h(i, 2, 5) * 6), y0 = (int)vOf(.012f); for (int j = 0; j < L; j++) P.at(x, y0 + j) = mix(P.at(x, y0 + j), V(.32f, .06f, .04f), .7f); }   // old blood off the teeth
        // jaw: lower teeth along the top
        for (int x = CR_JAW.x + 2; x < CR_JAW.x + 30; x++) for (int y = CR_JAW.y; y < CR_JAW.y + 7; y++) { bool gap = (x % 3) == 0; P.at(x, y) = gap ? V(.06f, .04f, .03f) : V(.84f, .78f, .62f) * (y == CR_JAW.y + 6 ? .7f : 1.0f); }
        // ribs: a groove along the underside
        for (int x = CR_RIB.x; x < CR_RIB.x + 32; x++) P.at(x, CR_RIB.y + 26) = P.at(x, CR_RIB.y + 26) * .6f;
        // vertebrae: the body band and the joints between
        for (int x = CR_VERT.x; x < CR_VERT.x + 32; x++) { for (int y = CR_VERT.y; y < CR_VERT.y + 4; y++) P.at(x, y) = P.at(x, y) * .5f; for (int y = CR_VERT.y + 28; y < CR_VERT.y + 32; y++) P.at(x, y) = P.at(x, y) * .5f; }
        // claws: blackened, dirt-caked tips
        for (int y = CR_CLAW.y; y < CR_CLAW.y + 32; y++) for (int x = CR_CLAW.x; x < CR_CLAW.x + 32; x++) { float t = smooth(10, 31, (float)(y - CR_CLAW.y)); P.at(x, y) = mix(P.at(x, y), V(.12f, .09f, .06f), t * .85f); }
        // the heart: dark meat, a net of veins burning red
        for (int y = CR_CORE.y; y < CR_CORE.y + 64; y++) for (int x = CR_CORE.x; x < CR_CORE.x + 64; x++) {
            float m = P.n((float)x, (float)y, .12f, 100); vec3 c = V(.20f, .04f, .04f) * (.6f + .8f * m);
            float v1 = fabsf(P.n((float)x, (float)y, .09f, 101, 3) - .47f), v2 = fabsf(P.n((float)x, (float)y, .2f, 102, 3) - .47f);
            if (v1 < .022f) c = mix(V(1.0f, .30f, .10f), V(.85f, .08f, .04f), v1 / .022f); else if (v2 < .012f) c = V(.80f, .10f, .05f);
            P.at(x, y) = c; }
        // breastbone: bone with the veins crawling over it
        for (int y = CR_STERN.y; y < CR_STERN.y + 64; y++) for (int x = CR_STERN.x; x < CR_STERN.x + 32; x++) {
            float v1 = fabsf(P.n((float)x, (float)y, .11f, 110, 3) - .47f); if (v1 < .03f) P.at(x, y) = mix(V(.95f, .22f, .08f), V(.45f, .04f, .03f), v1 / .03f);
            else if (fabsf(P.n((float)x, (float)y, .25f, 111, 2) - .47f) < .015f) P.at(x, y) = V(.55f, .06f, .04f); }
        ARect all[] = { CR_BONE, CR_RIB, CR_JAW, CR_VERT, CR_HAND, CR_PELV, CR_CLAW, CR_STERN }; for (auto& r : all) P.seams(r, .82f);
    }

    // ---- drawing ----
    void emit(psx::Prim& p, int n, float zs) { using namespace psx; if (!psx::sane(p)) return; p.flags = PF_3D | (S.gouraud ? PF_GOUR : 0); applyTex(p, texSel >= 0 ? grey[texSel] : atlas, false); int z = (int)(zs / n); p.maskZ = (u16)tclamp(z, 0, 65534); ot->add(z, p); }
    void col(psx::Vert& v, vec3 c, float emis) { using namespace psx; c = c + V(emis, emis * .7f, emis * .7f); v.r = (u8)tclamp((int)(c.x * 128), 0, 255); v.g = (u8)tclamp((int)(c.y * 128), 0, 255); v.b = (u8)tclamp((int)(c.z * 128), 0, 255); fogVert(*L, v); }
    // a textured box in the frame (R, P); t0 / t1 shrink its bottom / top end
    void box(const mat3& R, vec3 P, vec3 mn, vec3 mx, float t0, float t1, ARect r, float emis = 0) {
        using namespace psx; vec3 vt[8], vn[8]; float cx = (mn.x + mx.x) * .5f, cz = (mn.z + mx.z) * .5f; vec3 c = (mn + mx) * .5f, hs = (mx - mn) * .5f;
        for (int i = 0; i < 8; i++) { float x = i & 1 ? mx.x : mn.x, y = i & 2 ? mx.y : mn.y, z = i & 4 ? mx.z : mn.z; float tp = (i & 2) ? t1 : t0; vt[i] = V(cx + (x - cx) * tp, y, cz + (z - cz) * tp); vec3 q = vt[i] - c; vn[i] = norm(V(q.x / hs.x, q.y / hs.y * .6f, q.z / hs.z)); }
        static const int F[6][4] = { {2, 3, 0, 1}, {7, 6, 5, 4}, {6, 2, 4, 0}, {3, 7, 1, 5}, {6, 7, 2, 3}, {0, 1, 4, 5} }; const vec3 N[6] = { V(0,0,-1), V(0,0,1), V(-1,0,0), V(1,0,0), V(0,1,0), V(0,-1,0) };
        g->setObject(R, P); Vert sv[8]; bool ok[8]; for (int i = 0; i < 8; i++) { ok[i] = g->rtp(vt[i], sv[i]); maxUp = tmax(maxUp, (P + mvec(R, vt[i])).y - groundY); }
        u8 uu[4], vv[4]; Character::rectUV(r, uu, vv);
        for (int f = 0; f < 6; f++) { vec3 nw = mvec(R, N[f]); vec3 c0 = P + mvec(R, vt[F[f][0]]); if (dot(nw, g->camPos - c0) <= 0) continue;
            Prim p; p.n = 4; bool good = true; float zs = 0; vec3 fl = lightNormal(*L, nw);
            for (int q = 0; q < 4; q++) { int vi = F[f][q]; if (!ok[vi]) { good = false; break; } p.v[q] = sv[vi]; zs += sv[vi].z; col(p.v[q], S.gouraud ? lightNormal(*L, mvec(R, vn[vi])) : fl, emis); p.v[q].u = uu[q]; p.v[q].v = vv[q]; }
            if (good) emit(p, 4, zs); }
    }
    // a bone from a to b, th thick
    void bone(vec3 a, vec3 b, float th, ARect r, float t1 = .8f, float emis = 0, vec3 hint = V(0, 0, 1)) { vec3 d = b - a; float l = len(d); if (l < 1e-4f) return; box(alongY(d, hint), a, V(-th, 0, -th * .8f), V(th, l, th * .8f), 1, t1, r, emis); }
    void mesh(const mat3& R, vec3 P, const CMesh& m, float emis = 0) {
        using namespace psx; g->setObject(R, P); size_t nv = m.v.size(); std::vector<Vert> sv(nv); std::vector<char> ok(nv); std::vector<vec3> lc(nv);
        for (size_t i = 0; i < nv; i++) { ok[i] = g->rtp(m.v[i], sv[i]); lc[i] = lightNormal(*L, mvec(R, m.n[i])); }
        for (auto& f : m.f) { vec3 nw = mvec(R, f.nrm); vec3 c0 = P + mvec(R, m.v[f.v[0]]); if (dot(nw, g->camPos - c0) <= 0) continue;
            Prim p; p.n = (u8)f.n; bool good = true; float zs = 0; vec3 fl = lightNormal(*L, nw);
            for (int q = 0; q < f.n; q++) { int vi = f.v[q]; if (!ok[vi]) { good = false; break; } p.v[q] = sv[vi]; zs += sv[vi].z; col(p.v[q], S.gouraud ? lc[vi] : fl, emis); p.v[q].u = f.u[q]; p.v[q].v = f.vv[q]; }
            if (good) emit(p, f.n, zs); }
    }
    static vec3 ik(vec3 A, vec3 T, float l1, float l2, vec3 pole, vec3& end) {
        vec3 d = T - A; float Ld = len(d); vec3 dn = Ld > 1e-4f ? d * (1 / Ld) : V(0, -1, 0); Ld = tclamp(Ld, fabsf(l1 - l2) + .01f, l1 + l2 - .01f);
        float a = (l1 * l1 - l2 * l2 + Ld * Ld) / (2 * Ld), h = sqrtf(tmax(0.0f, l1 * l1 - a * a)); vec3 pl = pole - dn * dot(pole, dn); if (len(pl) < 1e-4f) pl = V(0, 1, 0); pl = norm(pl);
        end = A + dn * Ld; return A + dn * a + pl * h;
    }
    // a bony hand planted at the wrist W, fingers reaching along 'fw' and curling to the ground
    float groundY = 0;   // set by draw(): the height of the floor under it
    float maxUp = 0;     // the highest any bone reached above that floor (the self test checks nothing shoots up)
    void hand(vec3 W, vec3 fw, vec3 side, float curl, int fingers, float size) {
        vec3 dn = V(0, -1, 0); float S_ = size;
        for (int i = 0; i < fingers; i++) { float o = fingers == 1 ? 0 : (i / (float)(fingers - 1) - .5f); vec3 sp = side * (o * .075f * S_);
            vec3 k = W + fw * (.085f * S_) + sp * 1.25f + dn * (.03f * S_); bone(W + sp * .4f, k, .007f * S_, CR_HAND, .8f);
            float fl = (i == 0 || i == fingers - 1) ? .8f : 1.0f; vec3 m = k + fw * (.05f * S_ * fl) + sp * .3f + V(0, .012f * S_ * (1 - curl), 0); m.y = tmax(m.y, groundY + (W.y - groundY) * .5f);
            vec3 tip = m + fw * (.035f * S_ * fl) + dn * (.04f * S_ + curl * .02f); tip.y = tmax(tip.y, groundY);   // the floor it stands on (not world zero: the yard is 40 m down)
            bone(k, m, .0065f * S_, CR_HAND, .85f); bone(m, tip, .0055f * S_, CR_CLAW, .45f); }
        vec3 tb = W + side * (-.045f * S_) + fw * (.03f * S_); bone(W, tb, .007f * S_, CR_HAND); bone(tb, tb + fw * (.04f * S_) + dn * (.025f * S_) + side * (-.01f * S_), .006f * S_, CR_CLAW, .5f);   // thumb
    }

    // pose from the AI state; returns the heart's world position (the engine hangs a red glow on it)
    vec3 draw(psx::OT& ot_, psx::Gte& g_, const psx::LightRig& L_, vec3 pos, float yaw, int st, float t, float seed, float gait) {
        ot = &ot_; g = &g_; L = &L_; groundY = pos.y; mat3 Yw = yawMat(yaw); auto W = [&](vec3 p) { return pos + mvec(Yw, p); };
        float bodyY = 0, pitch = -.12f, roll = 0, hp = 0, hy = 0, hr = 0, jaw = .06f, spread = 1, lift = 1, walk = st == Z_WALK ? 1.0f : 0.0f;
        vec3 armT[2] = { V(-.34f, 0, -.36f), V(.34f, 0, -.36f) };
        // idle life: breathing sway, the head turning, the jaw chattering now and then
        pitch += .03f * sinf(t * 1.4f + seed); hy = .32f * sinf(t * .5f + seed) * (1 - walk * .6f); hr = .22f * sinf(t * .33f + seed * 2); if (fmodf(t * .3f + seed, 1.0f) < .25f) jaw += .14f * tmax(0.0f, sinf(t * 22));
        bodyY += walk * .035f * sinf(gait * 4 * PI); roll += walk * .05f * sinf(gait * 2 * PI); hp += walk * .06f * sinf(gait * 4 * PI + 1);
        if (st == Z_ATTACK) { float rear = smooth(0, .35f, t) * (1 - smooth(.45f, .6f, t)), strike = smooth(.45f, .6f, t) * (1 - smooth(.9f, 1.2f, t));
            pitch += .38f * rear - .42f * strike; bodyY += .14f * rear - .05f * strike; jaw += .5f * tmax(rear, strike); hp -= .3f * rear;
            for (int s = 0; s < 2; s++) { vec3 up = V(s ? .26f : -.26f, .95f, -.5f), hit = V(s ? .16f : -.16f, .05f, -1.15f); armT[s] = mix(mix(armT[s], up, rear), hit, strike); } }
        if (st == Z_HURT) { float r = sinf(tmin(t / .55f, 1.0f) * PI); pitch += .4f * r; jaw += .3f * r; bodyY += .05f * r; }
        if (st == Z_DEAD) { float f = smooth(0, .9f, t); bodyY -= .36f * f; roll += .45f * f; hr += .55f * f; hp += .3f * f; jaw += .4f * f; spread = 1 + .3f * f; lift = 0; pitch += .25f * f;
            for (int s = 0; s < 2; s++) armT[s] = mix(armT[s], V(s ? .7f : -.7f, 0, -.2f), f); }
        // torso: hinged at the hips, leaning forward over its hands
        vec3 pivotL = V(0, .5f + bodyY, .2f); mat3 Rt = mmul(Yw, mmul(rotX(pitch), rotZ(roll))); vec3 Pt = W(pivotL); auto T = [&](vec3 p) { return Pt + mvec(Rt, p); };
        // spine: hips to neck
        vec3 sp[9]; for (int i = 0; i < 9; i++) { float u = i / 8.0f; sp[i] = V(0, u * .64f, .05f * sinf(u * PI) - .03f * u); }
        for (int i = 0; i < 8; i++) { vec3 a = T(sp[i]), b = T(sp[i + 1]); bone(a, a + (b - a) * .78f, .032f - i * .002f, CR_VERT, .9f); vec3 back = mvec(Rt, V(0, -.01f, .06f)); bone(a + (b - a) * .4f, a + (b - a) * .4f + back, .009f, CR_VERT, .5f); }
        // pelvis: two flared wings and the sacrum, the spine's stub of a tail
        for (int s = -1; s <= 1; s += 2) { bone(T(V(0, .02f, .06f)), T(V(s * .14f, .1f, .02f)), .03f, CR_PELV, .6f); bone(T(V(s * .14f, .1f, .02f)), T(V(s * .09f, -.06f, -.04f)), .025f, CR_PELV, .7f); }
        bone(T(V(0, .02f, .06f)), T(V(0, -.14f, .14f)), .022f, CR_VERT, .3f);
        // ribs: twelve curved bands, barrel-shaped, sloping down to the breastbone; the lowest float free
        for (int i = 0; i < 7; i++) { float yb = .53f - i * .062f, k = sinf((i + 1) / 8.0f * PI), rx = .14f + .1f * k, rz = .1f + .045f * k; float amax = i >= 5 ? PI * .72f : PI * .96f;
            for (int s = -1; s <= 1; s += 2) { vec3 prev = T(V(0, yb, rz * .9f)); const int SEGS = 5;
                for (int q = 1; q <= SEGS; q++) { float a = amax * q / SEGS; vec3 lp = V(s * rx * sinf(a), yb - .08f * (a / PI) - .02f * sinf(a), rz * cosf(a) - .02f); vec3 cur = T(lp);
                    bone(prev, cur, .011f, CR_RIB, 1, 0, mvec(Rt, V(s * sinf(a), 0, cosf(a)))); prev = cur; } } }
        // dead: the heart and its veins go grey over two seconds (greyer CLUTs) and stop glowing
        float grayF = st == Z_DEAD ? smooth(0, 2.0f, t) : 0; texSel = grayF > .1f ? tmin(GREYS - 1, (int)(grayF * GREYS - .4f)) : -1; float ge = 1 - grayF;
        bone(T(V(0, .54f, -.13f)), T(V(0, .2f, -.15f)), .026f, CR_STERN, .85f, .55f * ge);                        // the breastbone, veins burning over it
        vec3 heartP = T(V(0, .33f, -.03f)); mesh(Rt, heartP, heart, .75f * ge);
        for (int i = 0; i < 4; i++) { float s = i < 2 ? -1.0f : 1.0f; bone(T(V(s * .03f, .2f, -.03f)), T(V(s * (.04f + .03f * (i & 1)), .05f + .03f * (i & 1), .03f)), .008f, CR_CORE, .6f, .6f * ge); }   // veins trailing down to the hips
        texSel = -1;
        // collarbones, shoulder blades
        vec3 sh[2]; for (int s = 0; s < 2; s++) { float sg = s ? 1.0f : -1.0f; sh[s] = T(V(sg * .3f, .53f, -.02f)); bone(T(V(sg * .02f, .56f, -.13f)), sh[s], .016f, CR_BONE, .9f);
            box(mmul(Rt, rotY(sg * .5f)), T(V(sg * .12f, .32f, .12f)), V(-.06f, 0, -.008f), V(.06f, .2f, .008f), .6f, 1, CR_PELV); }
        // skull and jaw
        mat3 Rh = mmul(Rt, mmul(rotY(hy), mmul(rotX(hp - .05f), rotZ(hr)))); vec3 Ph = T(V(0, .63f, -.05f)); mesh(Rh, Ph, skull);
        for (int s = 0; s < 2; s++) eye[s] = Ph + mvec(Rh, glb ? glbEye[s] : V(s ? .056f : -.056f, .152f, -.092f));   // deep in the sockets
        eyeFwd = mvec(Rh, V(0, 0, -1));
        if (!glb) { mat3 Rj = mmul(Rh, rotX(-jaw)); vec3 Pj = Ph + mvec(Rh, V(0, .045f, .015f));
          const float K = SKS; Pj = Ph + mvec(Rh, V(0, .045f, .015f) * K);
          box(Rj, Pj, V(-.042f, -.065f, -.1f) * K, V(.042f, -.035f, -.072f) * K, 1, 1, CR_JAW);
          for (int s = -1; s <= 1; s += 2) { box(Rj, Pj, V(s < 0 ? -.062f : .046f, -.06f, -.09f) * K, V(s < 0 ? -.046f : .062f, -.035f, -.01f) * K, 1, 1, CR_JAW); box(Rj, Pj, V(s < 0 ? -.066f : .052f, -.045f, -.025f) * K, V(s < 0 ? -.052f : .066f, .005f, .008f) * K, 1, 1, CR_JAW); } }
        // feet on a tripod gait: arm L + front leg R + back leg L, then the other three
        auto gaitOff = [&](int grp, float S_, float H) { float u = fmodf(gait + grp * .5f + 10, 1.0f); vec3 o; if (u < .62f) o = V(0, 0, -S_ * .5f + S_ * (u / .62f)); else { float w = (u - .62f) / .38f; o = V(0, H * sinf(PI * w), S_ * .5f - S_ * w); } return o * (walk * lift); };
        // arms: shoulder to elbow to wrist, two forearm bones, a full hand on the floor
        for (int s = 0; s < 2; s++) { float sg = s ? 1.0f : -1.0f; vec3 tgt = W(armT[s] + gaitOff(s, .34f, .12f)); vec3 wristT = tgt + V(0, .07f, 0) - fwdOf(yaw) * .1f;
            vec3 wr; vec3 el = ik(sh[s], wristT, .55f, .6f, mvec(Yw, V(sg * .8f, .25f, .6f)), wr);
            bone(sh[s], el, .03f, CR_BONE, .72f); box(alongY(el - sh[s], V(0, 0, 1)), el, V(-.032f, -.03f, -.032f), V(.032f, .03f, .032f), .8f, .8f, CR_VERT);   // humerus, a knobbed elbow
            vec3 off = mvec(Yw, V(sg * .016f, 0, 0)); bone(el + off, wr + off, .016f, CR_BONE, .8f); bone(el - off, wr - off, .013f, CR_BONE, .8f);
            vec3 fw = tgt - sh[s]; fw.y = 0; fw = len(fw) > 1e-3f ? norm(fw) : fwdOf(yaw); vec3 side = norm(cross(V(0, 1, 0), fw)) * -1.0f; hand(wr, fw, side, st == Z_DEAD ? 1.0f : .3f, 4, 1.55f); }
        // the four spider legs: hip joints on the ribcage and pelvis, knees high and out, bony claws for feet
        for (int i = 0; i < 4; i++) { float sg = (i & 1) ? 1.0f : -1.0f; bool front = i < 2; int grp = (front ? (i & 1) : !(i & 1)) ^ 1;
            vec3 root = T(front ? V(sg * .21f, .38f, .03f) : V(sg * .15f, .12f, .1f)); vec3 rest = front ? V(sg * 1.0f * spread, 0, -.3f) : V(sg * .92f * spread, 0, .75f);
            vec3 foot = W(rest + gaitOff(grp, .5f, .22f)) + V(0, .07f, 0); vec3 end; vec3 kn = ik(root, foot, front ? .8f : .7f, front ? 1.05f : .95f, mvec(Yw, V(sg * .5f, 1, front ? -.1f : .2f)), end);
            bone(root, kn, .026f, CR_BONE, .7f); bone(kn, end, .02f, CR_BONE, .55f); box(alongY(kn - root, V(0, 0, 1)), kn, V(-.03f, -.03f, -.03f), V(.03f, .03f, .03f), .8f, .8f, CR_VERT);   // a knuckled knee
            vec3 fw = end - root; fw.y = 0; fw = len(fw) > 1e-3f ? norm(fw) : V(1, 0, 0); vec3 side = norm(cross(V(0, 1, 0), fw)); hand(end, fw, side, .6f, 3, 1.1f); }
        return heartP;
    }
};
