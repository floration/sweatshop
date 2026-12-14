// models.h - every soldier, beast, engine and machine, built from a handful of boxes at draw time.
#pragma once
#include "mesh.h"
#include "data.h"

static const vec3 SIDE_COL[2] = { { 0.22f, 0.38f, 0.86f }, { 0.82f, 0.2f, 0.16f } };
static const vec3 SKIN[3] = { { 0.86f, 0.66f, 0.5f }, { 0.62f, 0.44f, 0.3f }, { 0.42f, 0.29f, 0.2f } };

struct Draw {
    Mesh m; Mesh g;   // solid and glow
    bool lowDetail = false;
    void B(const Fr& f, float x, float y, float z, float hx, float hy, float hz, vec3 c, float mat = 1) { m.obox(f.P(x, y, z), f.ax, f.ay, f.az, hx * f.s, hy * f.s, hz * f.s, c, mat); }
    void G(const Fr& f, float x, float y, float z, float hx, float hy, float hz, vec3 c) { g.obox(f.P(x, y, z), f.ax, f.ay, f.az, hx * f.s, hy * f.s, hz * f.s, c, 0); }
    // a box between two local points (a thin rod)
    void rod(const Fr& f, vec3 a, vec3 b, float w, vec3 c) {
        vec3 A = f.P(a.x, a.y, a.z), Bp = f.P(b.x, b.y, b.z); vec3 d = Bp - A; float L = len(d); if (L < 1e-4f) return; vec3 az = d * (1.0f / L); vec3 up = fabsf(az.y) > 0.9f ? V(1, 0, 0) : V(0, 1, 0); vec3 ax = norm(cross(up, az)), ay = cross(az, ax);
        m.obox((A + Bp) * 0.5f, ax, ay, az, w * f.s, w * f.s, L * 0.5f, c, 1);
    }
    void wheel(const Fr& f, float x, float y, float z, float r, float w, vec3 c, float spin) {
        Fr h = f; h.o = f.P(x, y, z); for (int k = 0; k < 3; k++) { float a = spin + k * PI / 3; vec3 ay = f.ay * cosf(a) + f.az * sinf(a), az = f.az * cosf(a) - f.ay * sinf(a); m.obox(h.o, f.ax, ay, az, w * f.s, r * 0.38f * f.s, r * f.s, c, 1); }
    }

    // ------------------------------------------------ people
    void helmet(const Fr& f, int h, vec3 side, vec3 trim) {
        vec3 bronze = V(0.75f, 0.55f, 0.25f), steel = V(0.62f, 0.64f, 0.68f), dark = V(0.2f, 0.2f, 0.18f);
        switch (h) {
        case H_HAIR: B(f, 0, 1.62f, -0.02f, 0.12f, 0.05f, 0.12f, V(0.25f, 0.16f, 0.1f)); break;
        case H_FUR: B(f, 0, 1.62f, 0, 0.14f, 0.07f, 0.14f, V(0.5f, 0.38f, 0.25f)); B(f, 0, 1.4f, -0.1f, 0.16f, 0.2f, 0.06f, V(0.45f, 0.34f, 0.22f)); break;
        case H_BRONZE: B(f, 0, 1.6f, 0, 0.13f, 0.08f, 0.13f, bronze); break;
        case H_CREST: B(f, 0, 1.58f, 0, 0.13f, 0.1f, 0.13f, bronze); B(f, 0, 1.76f, -0.02f, 0.03f, 0.07f, 0.14f, side); break;
        case H_GREAT: B(f, 0, 1.52f, 0, 0.14f, 0.16f, 0.14f, steel); B(f, 0, 1.52f, 0.142f, 0.1f, 0.015f, 0.005f, dark, 0); break;
        case H_KETTLE: B(f, 0, 1.6f, 0, 0.19f, 0.03f, 0.19f, steel); B(f, 0, 1.65f, 0, 0.11f, 0.06f, 0.11f, steel); break;
        case H_SHAKO: B(f, 0, 1.7f, 0, 0.11f, 0.14f, 0.11f, dark); B(f, 0, 1.86f, 0.04f, 0.03f, 0.04f, 0.03f, trim); break;
        case H_BICORNE: B(f, 0, 1.66f, 0, 0.2f, 0.08f, 0.06f, dark); B(f, 0.1f, 1.74f, 0, 0.03f, 0.04f, 0.03f, trim); break;
        case H_BRODIE: B(f, 0, 1.6f, 0, 0.18f, 0.02f, 0.18f, V(0.4f, 0.42f, 0.3f)); B(f, 0, 1.64f, 0, 0.11f, 0.05f, 0.11f, V(0.4f, 0.42f, 0.3f)); break;
        case H_STAHL: B(f, 0, 1.61f, 0, 0.14f, 0.08f, 0.14f, V(0.32f, 0.36f, 0.3f)); B(f, 0, 1.52f, -0.05f, 0.15f, 0.04f, 0.12f, V(0.32f, 0.36f, 0.3f)); break;
        case H_MODERN: B(f, 0, 1.61f, 0, 0.14f, 0.08f, 0.15f, trim * 0.8f); break;
        case H_VISOR: B(f, 0, 1.52f, 0, 0.14f, 0.15f, 0.14f, V(0.8f, 0.82f, 0.85f)); G(f, 0, 1.53f, 0.14f, 0.11f, 0.03f, 0.01f, V(0.2f, 0.8f, 1.0f)); break;
        case H_CROWN: B(f, 0, 1.64f, 0, 0.12f, 0.04f, 0.12f, V(0.95f, 0.78f, 0.2f)); break;
        case H_FEATHER: B(f, 0, 1.75f, -0.04f, 0.02f, 0.14f, 0.05f, V(0.9f, 0.9f, 0.85f)); B(f, 0, 1.62f, 0, 0.12f, 0.04f, 0.12f, V(0.6f, 0.2f, 0.15f)); break;
        }
    }
    void weapon(const Fr& f, int w, float swing, vec3 side, float t, bool aim) {
        vec3 wood = V(0.45f, 0.3f, 0.16f), steel = V(0.72f, 0.74f, 0.78f), dark = V(0.16f, 0.16f, 0.15f);
        Fr h = f.pitched(0.24f, 1.3f, 0.05f, aim ? -1.45f : swing);   // right hand frame (y points down the arm)
        switch (w) {
        case W_CLUB: rod(h, V(0, -0.5f, 0), V(0, -0.5f, 0.55f), 0.05f, wood); B(h, 0, -0.5f, 0.55f, 0.08f, 0.08f, 0.1f, wood * 0.8f); break;
        case W_SPEAR: rod(h, V(0, -0.5f, -0.8f), V(0, -0.5f, 1.2f), 0.025f, wood); B(h, 0, -0.5f, 1.25f, 0.035f, 0.035f, 0.1f, steel); break;
        case W_PIKE: rod(h, V(0, -0.5f, -1.0f), V(0, -0.5f, 2.4f), 0.025f, wood); B(h, 0, -0.5f, 2.45f, 0.035f, 0.035f, 0.1f, steel); break;
        case W_LANCE: rod(h, V(0, -0.5f, -0.6f), V(0, -0.5f, 2.2f), 0.035f, side); B(h, 0, -0.5f, 2.25f, 0.035f, 0.035f, 0.1f, steel); break;
        case W_SWORD: rod(h, V(0, -0.5f, 0), V(0, -0.5f, 0.7f), 0.025f, steel); B(h, 0, -0.5f, 0.02f, 0.08f, 0.02f, 0.02f, wood); break;
        case W_AXE: rod(h, V(0, -0.5f, -0.1f), V(0, -0.5f, 0.6f), 0.03f, wood); B(h, 0, -0.42f, 0.55f, 0.02f, 0.12f, 0.08f, V(0.75f, 0.55f, 0.3f)); break;
        case W_STAFF: rod(h, V(0, -0.5f, -0.8f), V(0, -0.5f, 0.9f), 0.03f, wood); B(h, 0, -0.5f, 0.95f, 0.07f, 0.07f, 0.07f, V(0.92f, 0.9f, 0.8f)); break;
        case W_SLING: rod(h, V(0, -0.5f, 0), V(0, -0.5f + 0.25f * sinf(t * 18), 0.35f + 0.2f * cosf(t * 18)), 0.015f, wood); break;
        case W_BANNER: { rod(h, V(0, -0.5f, -0.6f), V(0, -0.5f, 2.0f), 0.03f, wood); Fr fl = h; float wv = sinf(t * 4) * 0.15f; m.quad(h.P(0, -0.5f, 2.0f), h.P(0.6f, -0.5f + wv, 2.0f), h.P(0.6f, -0.5f + wv, 1.5f), h.P(0, -0.5f, 1.5f), h.ay * -1, side, 1); (void)fl; } break;
        default: {
            // held weapons: bows, guns, launchers point forward from the chest
            Fr c = f; c.o = f.P(0.12f, 1.22f, 0.18f);
            if (w == W_BOW) { rod(c, V(-0.05f, -0.45f, 0.18f), V(-0.05f, 0, 0.3f), 0.02f, wood); rod(c, V(-0.05f, 0, 0.3f), V(-0.05f, 0.45f, 0.18f), 0.02f, wood); }
            else if (w == W_XBOW) { rod(c, V(0, 0, -0.1f), V(0, 0, 0.55f), 0.035f, wood); B(c, 0, 0, 0.5f, 0.3f, 0.02f, 0.03f, steel); }
            else if (w == W_MUSKET || w == W_RIFLE) { rod(c, V(0, 0, -0.25f), V(0, 0.02f, 0.75f), 0.03f, wood); rod(c, V(0, 0.04f, 0.4f), V(0, 0.05f, 0.95f), 0.018f, dark); }
            else if (w == W_SMG) { B(c, 0, 0, 0.2f, 0.03f, 0.05f, 0.25f, dark); }
            else if (w == W_MG) { B(c, 0, 0, 0.3f, 0.06f, 0.07f, 0.45f, dark); rod(c, V(0, -0.05f, 0.6f), V(-0.2f, -0.5f, 0.7f), 0.015f, dark); rod(c, V(0, -0.05f, 0.6f), V(0.2f, -0.5f, 0.7f), 0.015f, dark); }
            else if (w == W_RPG) { Fr s = f; s.o = f.P(0.16f, 1.5f, 0.1f); B(s, 0, 0, 0.2f, 0.07f, 0.07f, 0.6f, V(0.3f, 0.34f, 0.22f)); }
            else if (w == W_LASER) { B(c, 0, 0, 0.25f, 0.05f, 0.07f, 0.35f, V(0.85f, 0.87f, 0.9f)); G(c, 0, 0.02f, 0.62f, 0.025f, 0.025f, 0.03f, V(0.2f, 0.9f, 1.0f)); }
        } break;
        }
    }
    void shield(const Fr& f, int s, vec3 side, vec3 trim) {
        Fr l = f; l.o = f.P(-0.27f, 1.05f, 0.16f);
        switch (s) {
        case S_ROUND: B(l, 0, 0, 0, 0.05f, 0.26f, 0.26f, side); B(l, 0.03f, 0, 0, 0.03f, 0.08f, 0.08f, trim); break;
        case S_TOWER: B(l, 0, 0, 0.05f, 0.05f, 0.42f, 0.24f, side); B(l, 0.03f, 0, 0.05f, 0.03f, 0.06f, 0.06f, trim); break;
        case S_KITE: B(l, 0, 0.05f, 0, 0.05f, 0.32f, 0.2f, side); B(l, 0, -0.3f, 0, 0.05f, 0.1f, 0.1f, side); B(l, 0.03f, 0.05f, 0, 0.02f, 0.25f, 0.04f, trim); break;
        case S_HIDE: B(l, 0, 0, 0, 0.04f, 0.24f, 0.18f, V(0.55f, 0.42f, 0.28f)); break;
        case S_PAVISE: { Fr b = f; b.o = f.P(0, 0.5f, 0.5f); B(b, 0, 0, 0, 0.35f, 0.5f, 0.04f, side); B(b, 0, 0.1f, 0.04f, 0.06f, 0.35f, 0.01f, trim); } break;
        }
    }
    // a person: anim is the stride phase, act 0..1 a strike or recoil
    void human(const Fr& f, const UnitDef& d, vec3 side, float anim, float act, bool moving, float t, int skin, bool seated = false, bool aim = false) {
        vec3 tunic = mix(d.col, side, 0.55f), trim = d.trim, legs = mix(d.col * 0.6f, V(0.25f, 0.22f, 0.2f), 0.4f), sk = SKIN[skin % 3];
        if (d.era >= E_GREATWAR) { tunic = mix(d.col, side, 0.3f); legs = d.col * 0.75f; }
        if (d.helm == H_VISOR) { tunic = mix(d.col, side, 0.35f); legs = d.col * 0.85f; sk = V(0.8f, 0.82f, 0.85f); }
        float sw = moving ? sinf(anim * 2.2f) * 0.6f : 0;
        if (lowDetail) { B(f, 0, seated ? 1.05f : 0.6f, 0, 0.18f, seated ? 0.3f : 0.6f, 0.1f, tunic); B(f, 0, 1.47f, 0, 0.11f, 0.11f, 0.11f, d.helm >= H_BRONZE ? trim * 0.9f : sk); if (d.weap == W_SPEAR || d.weap == W_PIKE || d.weap == W_LANCE || d.weap == W_BANNER) rod(f, V(0.24f, 0.2f, 0.3f), V(0.24f, 2.6f, 0.6f), 0.03f, V(0.4f, 0.3f, 0.2f)); return; }
        if (!seated) {
            Fr L = f.pitched(-0.1f, 0.8f, 0, sw), R = f.pitched(0.1f, 0.8f, 0, -sw);
            B(L, 0, -0.4f, 0, 0.075f, 0.4f, 0.085f, legs); B(R, 0, -0.4f, 0, 0.075f, 0.4f, 0.085f, legs);
            B(L, 0, -0.78f, 0.04f, 0.08f, 0.03f, 0.12f, legs * 0.6f); B(R, 0, -0.78f, 0.04f, 0.08f, 0.03f, 0.12f, legs * 0.6f);
        }
        B(f, 0, 1.08f, 0, 0.2f, 0.28f, 0.12f, tunic, 7);
        if (d.era >= E_MEDIEVAL && d.era <= E_GUNPOWDER && d.cls != C_RANGED) B(f, 0, 1.15f, 0.005f, 0.21f, 0.18f, 0.125f, d.era == E_GUNPOWDER ? trim : V(0.6f, 0.62f, 0.66f));
        if (d.era == E_GUNPOWDER) { B(f, 0.1f, 1.12f, 0.12f, 0.03f, 0.25f, 0.01f, V(0.9f, 0.9f, 0.88f)); B(f, -0.1f, 1.12f, 0.12f, 0.03f, 0.25f, 0.01f, V(0.9f, 0.9f, 0.88f)); }
        if (d.era >= E_MODERN) B(f, 0, 1.1f, 0.01f, 0.21f, 0.2f, 0.13f, trim * 0.9f);
        B(f, 0, 1.47f, 0, 0.11f, 0.11f, 0.11f, sk);
        helmet(f, d.helm, side, trim);
        Fr la = f.pitched(-0.26f, 1.32f, 0, -sw * 0.6f - 0.3f); B(la, 0, -0.25f, 0, 0.06f, 0.25f, 0.06f, tunic);
        float strike = -act * 1.8f + 0.2f;
        Fr ra = f.pitched(0.26f, 1.32f, 0, aim ? -1.45f : strike + sw * 0.4f); B(ra, 0, -0.25f, 0, 0.06f, 0.25f, 0.06f, tunic);
        weapon(f, d.weap, aim ? -1.45f : strike + sw * 0.4f - 0.9f, side, t, aim);
        shield(f, d.shield, side, trim);
    }

    // ------------------------------------------------ beasts
    void quadruped(const Fr& f, vec3 col, float L, float H, float W, float anim, bool moving, float legLen, vec3 legCol) {
        float sw = moving ? sinf(anim * 2.4f) * 0.55f : 0;
        B(f, 0, legLen + H * 0.5f, 0, W, H * 0.5f, L, col);
        float lx = W * 0.7f, lz = L * 0.75f; float sws[4] = { sw, -sw, -sw, sw };
        for (int k = 0; k < 4; k++) { Fr g = f.pitched((k & 1) ? lx : -lx, legLen + 0.05f, (k & 2) ? lz : -lz, sws[k]); B(g, 0, -legLen * 0.5f, 0, W * 0.28f, legLen * 0.5f, W * 0.3f, legCol); }
    }
    void horse(const Fr& f, vec3 col, float anim, bool moving, vec3 side, bool barding) {
        quadruped(f, col, 0.75f, 0.5f, 0.24f, anim, moving, 0.85f, col * 0.8f);
        Fr n = f.pitched(0, 1.5f, 0.7f, -0.7f); B(n, 0, 0.25f, 0, 0.12f, 0.3f, 0.14f, col); B(n, 0, 0.55f, 0.12f, 0.1f, 0.12f, 0.24f, col * 0.95f);
        B(f, 0, 1.2f, -0.82f, 0.05f, 0.25f, 0.05f, col * 0.5f);
        if (barding) B(f, 0, 1.25f, 0, 0.27f, 0.22f, 0.6f, side, 7); else B(f, 0, 1.4f, -0.05f, 0.26f, 0.05f, 0.25f, side);
    }

    // ------------------------------------------------ the whole thing
    // pose: anim phase; act: 0..1 attack; aim: holding a missile weapon on target; spin: wheels/rotors/tracks
    void unit(const UnitDef& d, int sideI, vec3 pos, float face, float anim, float act, bool moving, float t, int seed, float pitchDead = 0, bool aim = false, float alt = 0) {
        vec3 side = SIDE_COL[sideI]; Fr f = frameAt(pos, face, d.size); if (pitchDead != 0) f = f.pitched(0, 0.25f, 0, pitchDead);
        vec3 c = d.col, tr = d.trim; int sk = d.era == E_STONE ? 1 + (seed & 1) : seed % 3;
        switch (d.model) {
        case M_HUMAN: human(f, d, side, anim, act, moving, t, sk, false, aim); break;
        case M_HOUND: { Fr h = f; h.s = 0.8f; quadruped(h, c, 0.45f, 0.3f, 0.14f, anim * 1.4f, moving, 0.4f, c * 0.8f); B(h, 0, 0.85f, 0.55f, 0.11f, 0.11f, 0.17f, c); B(h, 0, 0.8f, 0.75f, 0.06f, 0.06f, 0.07f, c * 0.5f); B(h, 0, 0.85f, -0.5f, 0.03f, 0.03f, 0.18f, c); B(h, 0, 0.75f, 0.35f, 0.15f, 0.04f, 0.04f, side); } break;
        case M_HORSE: { horse(f, (seed & 1) ? V(0.35f, 0.22f, 0.12f) : V(0.22f, 0.15f, 0.1f), anim, moving, side, d.era == E_MEDIEVAL); Fr r = f; r.o = f.P(0, 0.75f, -0.05f); human(r, d, side, anim, act, false, t, sk, true, aim); if (!lowDetail) { Fr l1 = r.pitched(-0.24f, 0.85f, 0.05f, 0.4f), l2 = r.pitched(0.24f, 0.85f, 0.05f, 0.4f); B(l1, 0, -0.35f, 0, 0.07f, 0.35f, 0.08f, mix(d.col, side, 0.4f) * 0.6f); B(l2, 0, -0.35f, 0, 0.07f, 0.35f, 0.08f, mix(d.col, side, 0.4f) * 0.6f); } } break;
        case M_MAMMOTH: case M_ELEPHANT: {
            bool mam = d.model == M_MAMMOTH; vec3 hide = mam ? V(0.38f, 0.25f, 0.16f) : V(0.52f, 0.5f, 0.52f);
            quadruped(f, hide, 1.7f, 2.0f, 1.0f, anim * 0.7f, moving, 1.6f, hide * 0.9f);
            B(f, 0, 3.1f, 1.9f, 0.7f, 0.75f, 0.55f, hide); B(f, 0, 3.3f, 2.1f, 0.85f, 0.6f, 0.1f, hide * 0.85f);   // head, ears
            Fr tr_ = f.pitched(0, 2.5f, 2.4f, 0.35f + 0.15f * sinf(t * 1.5f + seed)); B(tr_, 0, -0.7f, 0, 0.16f, 0.75f, 0.16f, hide * 0.95f);
            vec3 ivory = V(0.95f, 0.92f, 0.8f); rod(f, V(-0.35f, 2.6f, 2.3f), V(-0.45f, 2.3f, 3.4f), 0.08f, ivory); rod(f, V(0.35f, 2.6f, 2.3f), V(0.45f, 2.3f, 3.4f), 0.08f, ivory);
            if (mam) { B(f, 0, 4.0f, -0.2f, 0.6f, 0.2f, 1.0f, hide * 0.8f); Fr r = f; r.o = f.P(0, 3.4f, 0.3f); r.s = 1; human(r, d, side, 0, act, false, t, sk, true); }
            else { B(f, 0, 4.0f, -0.1f, 0.8f, 0.05f, 1.0f, side); B(f, 0, 4.4f, -0.2f, 0.7f, 0.35f, 0.7f, V(0.5f, 0.35f, 0.2f), 5); B(f, 0, 4.0f, 0.95f, 0.8f, 0.3f, 0.05f, side); Fr r = f; r.o = f.P(0, 4.05f, -0.2f); human(r, d, side, 0, act, false, t, sk, true, aim); }
        } break;
        case M_CHARIOT: {
            vec3 wood = V(0.55f, 0.36f, 0.18f); B(f, 0, 0.9f, -0.6f, 0.6f, 0.06f, 0.5f, wood); B(f, 0, 1.25f, -0.15f, 0.6f, 0.3f, 0.05f, c, 5); B(f, 0.58f, 1.15f, -0.6f, 0.03f, 0.2f, 0.45f, c); B(f, -0.58f, 1.15f, -0.6f, 0.03f, 0.2f, 0.45f, c);
            wheel(f, 0.75f, 0.6f, -0.6f, 0.6f, 0.04f, wood * 0.8f, anim * 1.5f); wheel(f, -0.75f, 0.6f, -0.6f, 0.6f, 0.04f, wood * 0.8f, anim * 1.5f);
            rod(f, V(0, 0.9f, -0.2f), V(0, 1.1f, 1.6f), 0.04f, wood);
            Fr h1 = f; h1.o = f.P(-0.4f, 0, 2.0f); h1.s = 0.95f; Fr h2 = f; h2.o = f.P(0.4f, 0, 2.0f); h2.s = 0.95f;
            horse(h1, V(0.3f, 0.2f, 0.1f), anim, moving, side, false); horse(h2, V(0.85f, 0.8f, 0.72f), anim + 1, moving, side, false);
            Fr r1 = f; r1.o = f.P(-0.25f, 0.95f, -0.6f); r1.s = 0.9f; Fr r2 = f; r2.o = f.P(0.25f, 0.95f, -0.6f); r2.s = 0.9f;
            UnitDef dd = d; dd.weap = W_NONE; human(r1, dd, side, 0, 0, false, t, sk, true); human(r2, d, side, 0, act, false, t, sk, true, aim);
            if (!lowDetail) { B(r1, 0, 0.7f, 0, 0.12f, 0.4f, 0.1f, mix(d.col, side, .5f)); B(r2, 0, 0.7f, 0, 0.12f, 0.4f, 0.1f, mix(d.col, side, .5f)); }
        } break;
        case M_CATAPULT: { vec3 wood = V(0.5f, 0.34f, 0.18f); B(f, 0, 0.5f, 0, 0.8f, 0.15f, 1.4f, wood, 5); wheel(f, 0.9f, 0.45f, 0.9f, 0.45f, 0.06f, wood * 0.7f, 0); wheel(f, -0.9f, 0.45f, 0.9f, 0.45f, 0.06f, wood * 0.7f, 0); wheel(f, 0.9f, 0.45f, -0.9f, 0.45f, 0.06f, wood * 0.7f, 0); wheel(f, -0.9f, 0.45f, -0.9f, 0.45f, 0.06f, wood * 0.7f, 0);
            B(f, 0, 1.2f, 0.6f, 0.7f, 0.55f, 0.08f, wood); float arm = -0.3f - act * 1.4f; Fr a = f.pitched(0, 0.7f, -0.6f, arm); B(a, 0, 0.0f, 0.9f, 0.08f, 0.08f, 1.0f, wood); B(a, 0, 0.12f, 1.85f, 0.2f, 0.1f, 0.2f, wood * 0.7f);
            B(f, 0, 0.95f, 1.2f, 0.85f, 0.08f, 0.06f, side); Fr cr = f; cr.o = f.P(1.4f, 0, -0.5f); cr.s = 0.95f; UnitDef dd = d; dd.weap = W_NONE; dd.helm = H_NONE; human(cr, dd, side, 0, 0, false, t, sk); } break;
        case M_TREBUCHET: { vec3 wood = V(0.48f, 0.32f, 0.17f); B(f, 0, 0.3f, 0, 1.4f, 0.15f, 2.2f, wood, 5); rod(f, V(-1.1f, 0.3f, -1), V(-0.9f, 5, 0), 0.12f, wood); rod(f, V(-1.1f, 0.3f, 1), V(-0.9f, 5, 0), 0.12f, wood); rod(f, V(1.1f, 0.3f, -1), V(0.9f, 5, 0), 0.12f, wood); rod(f, V(1.1f, 0.3f, 1), V(0.9f, 5, 0), 0.12f, wood);
            float arm = 0.9f - act * 2.2f; Fr a = f.pitched(0, 5, 0, arm); B(a, 0, 0, -2.5f, 0.12f, 0.12f, 4.0f, wood); B(a, 0, -0.6f, 1.6f, 0.6f, 0.7f, 0.6f, V(0.4f, 0.4f, 0.42f), 4);
            B(f, 0, 2.5f, 0, 1.0f, 0.12f, 0.12f, side); } break;
        case M_CANNON: case M_FIELDGUN: case M_HOWITZER: {
            bool modern = d.model != M_CANNON; vec3 metal = modern ? c : V(0.25f, 0.25f, 0.26f), wood = modern ? c * 0.8f : V(0.45f, 0.3f, 0.16f);
            float el = d.model == M_HOWITZER ? 0.55f : 0.12f; float rec = act * 0.6f;
            wheel(f, 0.75f, 0.65f, 0, 0.65f, 0.06f, wood, 0); wheel(f, -0.75f, 0.65f, 0, 0.65f, 0.06f, wood, 0);
            rod(f, V(0, 0.6f, 0), V(0, 0.15f, -2.2f), 0.13f, wood); B(f, 0, 0.75f, 0, 0.6f, 0.1f, 0.15f, wood);
            Fr b = f.pitched(0, 0.95f, -rec, -el); B(b, 0, 0, 0.6f, 0.16f, 0.16f, modern ? 1.6f : 1.1f, metal); B(b, 0, 0, -0.5f, 0.2f, 0.2f, 0.3f, metal * 0.9f);
            if (modern) B(f, 0, 1.15f, 0.35f, 0.75f, 0.4f, 0.04f, c * 0.9f);
            B(f, 0, 0.9f, -1.2f, 0.25f, 0.05f, 0.3f, side);
            UnitDef dd = d; dd.weap = W_NONE; dd.helm = d.era >= E_GREATWAR ? (d.era == E_GREATWAR ? H_BRODIE : H_STAHL) : H_SHAKO; dd.col = d.era >= E_GREATWAR ? d.col : V(0.2f, 0.25f, 0.5f); Fr cr = f; cr.o = f.P(1.3f, 0, -1.0f); human(cr, dd, side, 0, act, false, t, sk); Fr cr2 = f; cr2.o = f.P(-1.3f, 0, -0.7f); human(cr2, dd, side, 0, 0, false, t, sk + 1);
        } break;
        case M_AAGUN: { bool fut = d.era == E_FUTURE; vec3 metal = c; B(f, 0, 0.3f, 0, 1.0f, 0.15f, 1.0f, metal * 0.8f); B(f, 0, 0.75f, 0, 0.5f, 0.3f, 0.5f, metal); Fr b = f.pitched(0, 1.0f, 0, -0.9f - 0.2f * sinf(t + seed)); B(b, 0.15f, 0, 1.0f, 0.06f, 0.06f, 1.1f, metal * 0.7f); B(b, -0.15f, 0, 1.0f, 0.06f, 0.06f, 1.1f, metal * 0.7f); if (fut) G(b, 0, 0, 2.1f, 0.12f, 0.12f, 0.12f, V(0.2f, 1.0f, 0.6f)); B(f, 0, 0.47f, 0.95f, 0.4f, 0.05f, 0.05f, side); } break;
        case M_MLRS: case M_COMMAND: {
            B(f, 0, 0.9f, 0, 1.0f, 0.4f, 2.4f, c); B(f, 0, 1.55f, 1.8f, 0.95f, 0.45f, 0.6f, c * 0.9f); G(f, 0, 1.65f, 2.41f, 0.7f, 0.15f, 0.01f, V(0.15f, 0.2f, 0.25f));
            for (int k = 0; k < 3; k++) { wheel(f, 1.0f, 0.5f, -1.6f + k * 1.5f, 0.5f, 0.12f, V(0.1f, 0.1f, 0.1f), anim); wheel(f, -1.0f, 0.5f, -1.6f + k * 1.5f, 0.5f, 0.12f, V(0.1f, 0.1f, 0.1f), anim); }
            if (d.model == M_MLRS) { Fr b = f.pitched(0, 1.4f, -0.6f, -0.45f - act * 0.1f); B(b, 0, 0.4f, 0, 0.9f, 0.4f, 1.6f, c * 0.75f); for (int k = 0; k < 6; k++) B(b, -0.6f + k * 0.24f, 0.4f, 1.61f, 0.08f, 0.25f, 0.01f, V(0.1f, 0.1f, 0.1f), 0); }
            else { B(f, 0, 1.6f, -0.8f, 0.9f, 0.35f, 1.4f, c * 0.95f); rod(f, V(0.6f, 1.9f, -1.6f), V(0.6f, 4.2f, -1.6f), 0.03f, V(0.2f, 0.2f, 0.2f)); rod(f, V(-0.6f, 1.9f, -1.6f), V(-0.6f, 3.4f, -1.6f), 0.03f, V(0.2f, 0.2f, 0.2f)); B(f, 0, 2.0f, -0.8f, 0.3f, 0.05f, 0.3f, side); G(f, 0.6f, 4.25f, -1.6f, 0.06f, 0.06f, 0.06f, (fmodf(t, 1) < 0.5f) ? V(1, 0.2f, 0.1f) : V(0.2f, 0.05f, 0.02f)); }
            B(f, 0, 1.32f, 0, 1.01f, 0.06f, 0.6f, side);
        } break;
        case M_RAILGUN: { B(f, 0, 0.5f, 0, 1.5f, 0.35f, 1.8f, c); B(f, 0, 1.1f, -0.3f, 0.8f, 0.3f, 0.8f, c * 0.9f); Fr b = f.pitched(0, 1.3f, 0, -0.5f - act * 0.05f); B(b, 0.25f, 0, 1.8f, 0.08f, 0.14f, 2.4f, c * 0.7f); B(b, -0.25f, 0, 1.8f, 0.08f, 0.14f, 2.4f, c * 0.7f); G(b, 0, 0, 1.8f, 0.1f, 0.04f, 2.3f, d.trim * (0.5f + 0.5f * sinf(t * 6 + seed))); B(f, 0, 0.9f, 1.81f, 1.0f, 0.1f, 0.01f, side); } break;
        case M_TANK1: {
            B(f, 0, 1.2f, 0, 1.0f, 0.7f, 2.2f, c, 4);
            Fr tl = f; tl.o = f.P(1.15f, 0, 0); Fr tr2 = f; tr2.o = f.P(-1.15f, 0, 0);
            for (int s = 0; s < 2; s++) { Fr& q = s ? tr2 : tl; B(q, 0, 1.0f, 0, 0.25f, 0.9f, 2.4f, c * 0.75f); Fr fr = q.pitched(0, 1.0f, 2.4f, -0.8f); B(fr, 0, 0, 0, 0.26f, 0.55f, 0.6f, c * 0.7f); Fr bk = q.pitched(0, 1.0f, -2.4f, 0.8f); B(bk, 0, 0, 0, 0.26f, 0.55f, 0.6f, c * 0.7f); }
            B(f, 1.45f, 1.0f, 0.3f, 0.3f, 0.35f, 0.5f, c * 0.9f); B(f, -1.45f, 1.0f, 0.3f, 0.3f, 0.35f, 0.5f, c * 0.9f); rod(f, V(1.6f, 1.0f, 0.4f), V(1.7f, 1.0f, 1.4f), 0.08f, V(0.2f, 0.2f, 0.2f)); rod(f, V(-1.6f, 1.0f, 0.4f), V(-1.7f, 1.0f, 1.4f), 0.08f, V(0.2f, 0.2f, 0.2f));
            B(f, 0, 1.95f, -0.6f, 0.5f, 0.12f, 0.5f, side);
        } break;
        case M_TANK2: case M_MBT: case M_IFV: case M_HOVER: {
            bool hov = d.model == M_HOVER, mbt = d.model == M_MBT, ifv = d.model == M_IFV; float hy = hov ? 0.9f + 0.12f * sinf(t * 2 + seed) : 0;
            float L = mbt ? 2.6f : ifv ? 2.3f : 2.2f, Wd = mbt ? 1.5f : 1.3f;
            if (!hov) { for (int s = -1; s <= 1; s += 2) { B(f, s * (Wd - 0.25f), 0.5f, 0, 0.28f, 0.45f, L, V(0.18f, 0.18f, 0.16f), 3); if (!lowDetail) for (int k = 0; k < 5; k++) wheel(f, s * (Wd + 0.04f), 0.45f, -L + 0.4f + k * (2 * L - 0.8f) / 4, 0.38f, 0.03f, c * 0.6f, anim); } }
            else { G(f, 0, 0.35f, 0, Wd * 0.8f, 0.05f, L * 0.8f, V(0.1f, 0.5f, 1.0f) * (0.6f + 0.4f * sinf(t * 9 + seed))); }
            B(f, 0, 1.0f + hy, 0, Wd, mbt ? 0.38f : 0.48f, L, c, 4);
            if (hov) { Fr n = f.pitched(0, 1.0f + hy, L, 0.6f); B(n, 0, 0, 0.2f, Wd * 0.9f, 0.3f, 0.5f, c * 0.95f); }
            else if (mbt) { Fr n = f.pitched(0, 1.2f, L - 0.2f, 0.9f); B(n, 0, 0, 0, Wd * 0.98f, 0.1f, 0.5f, c * 0.92f); }
            B(f, 0, 1.4f + hy, 0, Wd + 0.02f, 0.04f, 0.5f, side);
            float tw = ifv ? 0.55f : mbt ? 1.0f : 0.8f, th = ifv ? 0.3f : 0.35f; float tz = ifv ? 0.5f : -0.2f; float ty = (mbt ? 1.6f : 1.75f) + hy;
            Fr tu = f.yawed(0, ty, tz, act * 0); B(tu, 0, 0, 0, tw, th, tw * 1.1f, c * 0.95f, 4);
            float bl = mbt ? 3.2f : ifv ? 1.5f : 2.2f; float rec = act * 0.5f; B(tu, 0, 0.05f, tw + bl * 0.5f - rec, ifv ? 0.05f : 0.09f, ifv ? 0.05f : 0.09f, bl * 0.5f, V(0.22f, 0.23f, 0.2f));
            if (hov) G(tu, 0, 0.05f, tw + bl + 0.05f - rec, 0.08f, 0.08f, 0.06f, d.trim);
            if (!hov && !lowDetail) B(tu, 0.3f, th + 0.1f, -0.2f, 0.15f, 0.1f, 0.15f, c * 0.8f);
        } break;
        case M_TANK1 + 100: break;
        case M_MECH: {
            float sw = moving ? sinf(anim * 0.8f) * 0.45f : 0; vec3 m2 = c * 0.8f;
            for (int s = -1; s <= 1; s += 2) { Fr th = f.pitched(s * 1.1f, 5.0f, 0, s * sw); B(th, 0, -1.3f, 0, 0.35f, 1.3f, 0.45f, c); Fr sh = th.pitched(0, -2.6f, 0, 0.5f - s * sw * 0.5f); B(sh, 0, -1.2f, 0, 0.3f, 1.2f, 0.4f, m2); B(sh, 0, -2.5f, 0.3f, 0.5f, 0.15f, 0.8f, m2 * 0.8f); }
            B(f, 0, 6.2f, 0, 1.6f, 1.1f, 1.2f, c, 4); B(f, 0, 7.5f, 0.6f, 0.6f, 0.4f, 0.6f, c * 0.9f); G(f, 0, 7.55f, 1.21f, 0.45f, 0.08f, 0.01f, V(1.0f, 0.5f, 0.1f));
            for (int s = -1; s <= 1; s += 2) { Fr a = f.pitched(s * 2.0f, 6.8f, 0, -1.4f + act * 0.3f); B(a, 0, -1.2f, 0, 0.4f, 1.2f, 0.4f, m2); B(a, 0, -2.4f, 0, 0.3f, 0.5f, 0.3f, V(0.2f, 0.2f, 0.22f)); G(a, 0, -2.95f, 0, 0.2f, 0.06f, 0.2f, V(1.0f, 0.4f, 0.1f) * (0.4f + act)); }
            B(f, 0, 6.2f, 1.21f, 1.0f, 0.3f, 0.01f, side); B(f, 0, 7.0f, -1.2f, 0.4f, 0.8f, 0.2f, d.trim);
        } break;
        case M_BIPLANE: case M_PROP: case M_STUKA: {
            float bank = alt > 0 ? 0.35f : 0; Fr p = f.rolled(bank); vec3 w = c, ws = mix(c, side, 0.5f);
            B(p, 0, 0, 0, 0.35f, 0.38f, 2.0f, c, 7); B(p, 0, 0.35f, -0.2f, 0.25f, 0.15f, 0.4f, V(0.4f, 0.5f, 0.6f)); B(p, 0, 0.3f, -1.9f, 0.05f, 0.5f, 0.3f, c); B(p, 0, 0.05f, -1.9f, 1.1f, 0.04f, 0.3f, c);
            if (d.model == M_BIPLANE) { B(p, 0, -0.25f, 0.4f, 3.2f, 0.05f, 0.5f, ws); B(p, 0, 0.75f, 0.4f, 3.2f, 0.05f, 0.5f, ws); rod(p, V(2.4f, -0.25f, 0.4f), V(2.4f, 0.75f, 0.4f), 0.03f, V(0.3f, 0.25f, 0.2f)); rod(p, V(-2.4f, -0.25f, 0.4f), V(-2.4f, 0.75f, 0.4f), 0.03f, V(0.3f, 0.25f, 0.2f)); }
            else if (d.model == M_PROP) { B(p, 0, -0.15f, 0.3f, 3.6f, 0.05f, 0.55f, ws); }
            else { Fr lw = p.yawed(-0.9f, -0.15f, 0.3f, 0).rolled(-0.35f), rw = p.yawed(0.9f, -0.15f, 0.3f, 0).rolled(0.35f); B(lw, -0.6f, 0, 0, 0.9f, 0.05f, 0.55f, ws); B(rw, 0.6f, 0, 0, 0.9f, 0.05f, 0.55f, ws); Fr lo = p.yawed(-1.6f, -0.45f, 0.3f, 0); B(lo, -1.0f, 0.1f, 0, 1.2f, 0.05f, 0.5f, ws); Fr ro = p.yawed(1.6f, -0.45f, 0.3f, 0); B(ro, 1.0f, 0.1f, 0, 1.2f, 0.05f, 0.5f, ws); B(p, 0.6f, -0.7f, 0.5f, 0.08f, 0.3f, 0.15f, c * 0.6f); B(p, -0.6f, -0.7f, 0.5f, 0.08f, 0.3f, 0.15f, c * 0.6f); }
            float pr = t * 60; Fr pp = p; pp.o = p.P(0, 0, 2.05f); B(pp, 0, 0, 0, 0.9f * fabsf(cosf(pr)), 0.06f, 0.02f, V(0.15f, 0.15f, 0.15f)); B(pp, 0, 0, 0, 0.06f, 0.9f * fabsf(sinf(pr)), 0.02f, V(0.15f, 0.15f, 0.15f));
        } break;
        case M_HELI: {
            vec3 cc = c; Fr p = f.pitched(0, 0, 0, moving ? 0.18f : 0.05f); B(p, 0, 0, 0.3f, 0.45f, 0.55f, 1.3f, cc, 7); B(p, 0, 0.25f, 1.2f, 0.35f, 0.3f, 0.35f, V(0.25f, 0.3f, 0.35f)); B(p, 0, 0.2f, -1.8f, 0.12f, 0.15f, 1.6f, cc); B(p, 0, 0.6f, -3.3f, 0.05f, 0.5f, 0.25f, cc);
            B(p, 0, -0.1f, 0.2f, 1.2f, 0.06f, 0.25f, cc * 0.8f); B(p, 1.1f, -0.25f, 0.2f, 0.12f, 0.12f, 0.4f, V(0.2f, 0.2f, 0.2f)); B(p, -1.1f, -0.25f, 0.2f, 0.12f, 0.12f, 0.4f, V(0.2f, 0.2f, 0.2f));
            float rt = t * 25 + seed; for (int k = 0; k < 2; k++) { float a = rt + k * PI / 2; Fr r = p.yawed(0, 0.75f, 0.3f, a); B(r, 0, 0, 0, 0.12f, 0.02f, 3.4f, V(0.12f, 0.12f, 0.12f)); }
            B(p, 0, 0.56f, 0.3f, 0.46f, 0.02f, 0.5f, side);
        } break;
        case M_DRONE: { B(f, 0, 0, 0, 0.25f, 0.1f, 0.35f, c); rod(f, V(-0.5f, 0, -0.5f), V(0.5f, 0, 0.5f), 0.04f, c); rod(f, V(0.5f, 0, -0.5f), V(-0.5f, 0, 0.5f), 0.04f, c); G(f, 0, 0.05f, 0.36f, 0.06f, 0.06f, 0.02f, V(1, 0.15f, 0.05f) * (0.6f + 0.4f * sinf(t * 12 + seed))); B(f, 0, 0.12f, 0, 0.12f, 0.03f, 0.12f, side); } break;
        }
    }
};
