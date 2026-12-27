#pragma once
#include "render.h"
#include "game.h"
// Pictures. A discount balloon factory: glum plastic staff, office machines, and far too many balloons.
// Towers face you; what they hold is drawn with "forward" pointing up and turned toward the target. Every upgrade on every path leaves something you can see.
//   faces.h what is on each balloon   troop.h towers, heroes, mergers, drones   foes.h balloons, floats, bosses   stage.h the break room and scenery  maps.h the maps   shots.h projectiles and effects
static const float OW = 1.5f;  // outline width at normal size
// All card is dyed a little unevenly: every color is faded on its way in. Balloons fade least, they have to be told apart.
static float g_vivid = 0.45f;
struct Vivid { float old; Vivid(float v) { old = g_vivid; g_vivid = v; } ~Vivid() { g_vivid = old; } };
static Col K(int h, float a = 1) {
    if (shareware()) return rgb(h, a);  // plastic doesn't fade
    float r = (float)(h >> 16 & 255), g = (float)(h >> 8 & 255), b = (float)(h & 255), l = r * 0.3f + g * 0.59f + b * 0.11f, s = lerpf(0.52f, 0.92f, g_vivid), v = lerpf(0.70f, 0.94f, g_vivid);
    r = lerpf(l, r, s) * v; g = lerpf(l, g, s) * v * lerpf(0.94f, 1, g_vivid); b = lerpf(l, b, s) * v * lerpf(0.88f, 1, g_vivid); auto c = [](float x) { return (int)tclamp(x, 0.f, 255.f); }; return rgb(c(r) << 16 | c(g) << 8 | c(b), a);
}
#include "faces.h"
// The mug, cut open so you can see how much coffee is left. That is how many lives you have.
static void mugPic(float x, float y, float r, float fill = 1) {
    ring(x + r * 0.84f, y, r * 0.44f, r * 0.26f, rgb(0xFFFFFF), 4, 0, 1.4f); box(x, y, r * 0.80f, r * 0.96f, r * 0.24f, rgb(0xFFFFFF), rgb(0xC0C8DC), 0, 1.5f); box(x, y, r * 0.56f, r * 0.72f, r * 0.12f, rgb(0x282430), rgb(0x3C3444)); const float h = r * 0.72f * tclamp(fill, 0.f, 1.f); if (h > 0.3f) box(x, y + r * 0.72f - h, r * 0.56f, h, tmin(h, r * 0.12f), rgb(0xA8622C), rgb(0x6C3818));
}
static void token(float x, float y, float r) { ell(x, y, r, r, rgb(0x70C8FF), rgb(0x2058A8), 0, 1.4f); star(x, y, r * 0.66f, 5, 2.5f, rgb(0xFFFFFF), rgb(0xD8E8F8)); }  // what the Prize Counter takes
static void warn(float x, float y, float r) { glow(x, y, r * 2.6f, rgb(0xFF3010, 0.9f)); tri(x, y, r * 1.1f, r, rgb(0xFF5038), rgb(0xB81818), 0, 1.6f); box(x, y + r * 0.10f, r * 0.13f, r * 0.34f, 0.5f, rgb(0xFFFFFF), rgb(0xFFFFFF)); box(x, y + r * 0.68f, r * 0.13f, r * 0.12f, 0.5f, rgb(0xFFFFFF), rgb(0xFFFFFF)); }
static void boneHand(float x, float y, float s, float rot);
static void pip(float x, float y, int col, float r = 4) { star(x, y, r, 5, 2.6f, light(K(col), 0.25f), K(col), M_FOLD, 1); }
static void gold(float x, float y, float r) { ell(x, y, r, r, rgb(0xFFE468), rgb(0xD89020), 0, 1.1f); if (r > 2.2f) ell(x, y, r * 0.42f, r * 0.42f, rgb(0xFFF8C0), rgb(0xFFC840), M_CUT); }
static void banana(float x, float y, float r, float rot) { ring(x, y, r, r * 0.66f, K(0xFFE070), 1.0f, rot, 1.2f); }
static void flame(float x, float y, float s, float time, float rot = 0) {  // three tongues of tissue in front of a lamp
    const float w = 1 + sinf(time * 13 + x) * 0.14f, lx = -sinf(rot), ly = cosf(rot); glow(x, y, s * 2.0f, rgb(0xF07020, 0.5f));
    for (int i = -1; i <= 1; i += 2) tri(x + cosf(rot) * i * s * 0.34f + lx * s * 0.25f, y + sinf(rot) * i * s * 0.34f + ly * s * 0.25f, s * 0.30f, s * 0.62f * (2 - w), rgb(0xE84820), rgb(0xB02410), 0, 0.7f, rot + i * 0.22f); tri(x, y, s * 0.52f, s * w, rgb(0xFF9030), rgb(0xE85018), M_FOLD, 0.7f, rot); tri(x + lx * s * 0.28f, y + ly * s * 0.28f, s * 0.27f, s * 0.58f * w, rgb(0xFFF4A8), rgb(0xFFCC48), 0, 0, rot);
}
#include "troop.h"
#include "foes.h"
#include "stage.h"
#include "maps.h"
#include "dress.h"
#include "shots.h"

// ---------------------------------------------------------------- the whole scene
static void drawWorld(float time, int sel, bool ranges) {
    float sx = G.shake > 0 ? sinf(time * 71) * G.shake * 5 : 0, sy = G.shake > 0 ? cosf(time * 57) * G.shake * 5 : 0; Push sh(at(sx, sy));
    drawMapGround(time); if (!g_thumb) drawDress(time); const MapDef& m = MD[G.map]; drawCamp(m.baseX, m.baseY, (float)G.lives / G.livesMax, time, G.leakT);
    if (ranges && sel >= 0) { Tower& t = G.tw[sel]; if (t.s.range < 1000 && t.type != T_FRUIT) { ell(t.x, t.y, t.s.range, t.s.range, K(0xFFFFFF, 0.16f), K(0xFFFFFF, 0.16f)); ring(t.x, t.y, t.s.range, 2, K(0xFFFFFF, 0.7f)); } }
    if (G.hero == H_TALLOW) if (Tower* h = hero()) { float R1 = h->s.range + sinf(time * 5) * 1.5f, m = G.massT > 0 ? 2.6f : 1; ell(h->x, h->y, R1, R1, rgb(0xE8B050, 0.10f * m), rgb(0xE8A040, 0.05f * m)); ring(h->x, h->y, R1, 1.6f, rgb(0xF0C870, 0.35f * tmin(m, 2.f))); }  // who stands in the light is a rule, so the light has an edge
    for (auto& p : G.pr) if (p.kind == PK_SPIKES || p.kind == PK_WALL || (p.kind == PK_GATE && p.pierce)) drawProj(p, time);
    static std::vector<int> ord; ord.resize(G.tw.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { return G.tw[a].y < G.tw[b].y; });
    for (auto& t : G.tw) if (t.alive) glow(t.x, t.y, TD[t.type].r * 3.4f, rgb(0xE8C088, 0.85f));  // a little lamplight, so dark fur stands out from dark ground
    int toll = -1; if (const int e = tollEvery()) { const int r = G.round + (G.active ? 0 : 1), next = (r + e - 1) / e * e; if (next < finalRound() && next - r < 2) toll = tollVictim(); }  // marked, so nobody is surprised
    for (int i : ord) { Tower& t = G.tw[i]; if (!t.alive) continue; Push p(at(t.x, t.y)); if (i == sel) ring(0, 0, TD[t.type].r + 7, 3, K(0xFFE060)); if (G.vigilT > 0) { glow(0, 0, TD[t.type].r * 2.4f, rgb(0xF0D080, 0.8f)); ring(0, 0, TD[t.type].r + 5, 1.8f, rgb(0xF4E0A8, 0.9f)); } if (t.curse > 0) { glow(0, 0, TD[t.type].r * 2.8f, rgb(0x8038C8, 0.95f)); ring(0, 0, TD[t.type].r + 5, 2, rgb(0x9850D8, 0.9f)); } if (t.wakeT > 0) { glow(0, 0, TD[t.type].r * 2.6f, rgb(0xE8B840, 0.8f)); ring(0, 0, TD[t.type].r + 5, 1.8f, rgb(0xF4DC90, 0.9f)); }
        const int left = misFlag(MF_ROT) && t.type != T_HERO ? ROT_ROUNDS - t.age : 0; const bool last = left == 1 && G.round < finalRound() - (G.active ? 0 : 1); if (last) shadow(0, 4, TD[t.type].r * 1.5f, TD[t.type].r * 1.3f, 0.5f);
        { Push w(at(0, 0, last ? 0.27f + sinf(time * 5 + i) * 0.04f : 0)); drawFull(t.type, t.up, t.ang, t.kick, time, t.lv, t.type == T_MAW ? (float)t.locks.size() / tmax(1, t.s.shots) : (float)i, false, t.legend, t.horror); }
        if (left > 0) for (int k = 0; k < left; k++) { const float x = (k - (left - 1) * 0.5f) * 5.5f, y = -TD[t.type].r - 13; box(x, y, 2, 3, 0.4f, last ? rgb(0xFF6048) : rgb(0xFFFFFF), last ? rgb(0xC02018) : rgb(0xC8D0E0), 0, 1.1f); }  // a page of the contract for every round it has left
        if (t.asleep) { ell(0, 0, TD[t.type].r + 6, TD[t.type].r + 5, rgb(0x141028, 0.62f), rgb(0x141028, 0.62f)); for (int k = 0; k < 3; k++) { const float f = fmodf(time * 0.4f + k / 3.f, 1.f); zed(8 + f * 14 + sinf(f * 6) * 3, -14 - f * 26, 2.4f + f * 2, rgb(0xFFFFFF, sinf(f * PI)), rgb(0x303858, sinf(f * PI))); } } if (i == toll) warn(0, -TD[t.type].r - 20 + sinf(time * 4) * 2, 9); if (t.curse > 0) for (int k = 0; k < 2; k++) zed(-5.f + k * 11, -TD[t.type].r - 12.f - k * 6 + sinf(time * 2 + k), 3.4f + k, rgb(0xFFFFFF), rgb(0x40186C)); if (t.stun > 0) for (int k = 0; k < 3; k++) { float a = time * 5 + k * TAU / 3; star(cosf(a) * 15, -16 + sinf(a) * 5, 3.4f, 4, 2.2f, rgb(0xF0DCA0), rgb(0xC09848), M_FOLD, 0.5f); } }
    // back of the queue first, so the leaders draw on top; blimps above the small ones
    ord.resize(G.b.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i; std::sort(ord.begin(), ord.end(), [](int a, int b) { bool x = isBlimp(G.b[a].type), y = isBlimp(G.b[b].type); return x != y ? !x : G.b[a].s < G.b[b].s; });
    if (g_theme == 3) for (auto& b : G.b) if (!b.dead && !b.hidden) { Vivid v(1); const float r = BD[b.type].r; const bool dim = b.type == B_BLACK || b.type == B_METAL || b.type == B_STONE; glow(b.x, b.y + r * 0.3f, r * (isBlimp(b.type) ? 3.2f : 5.5f), mixc(K(BCOL[b.type], 1), rgb(0xFFB060), dim ? 0.6f : 0.25f)); }  // lanterns light the road under them
    for (int i : ord) {
        Balloon& b = G.b[i];
        if (!b.dead && b.type == B_EEL && b.shut && !inTun(MD[G.map], b.s, G.path[b.path].len)) for (int k = 5; k >= 0; k--) { float x, y; pathAt(b.path, tmax(0.f, b.s - k * 13), x, y); float w = (k ? 12.f - k * 1.2f : 14.f) + sinf(time * 14 + k * 2) * 1.2f; ell(x, y, w, w * 0.9f, K(0x787078), K(0x3C383C), M_PLEAT, 1.5f).seed = k * 0.3f; }  // the road bulges where it crawls along underneath
        const bool ghost = b.type == B_WISP && b.shut && !inTun(MD[G.map], b.s, G.path[b.path].len);  // gone, but you can still see where it is
        if (b.dead || (b.hidden && !ghost)) continue; bool big = isBlimp(b.type); float r = BD[b.type].r, x2, y2, bx, by, ah = big ? r * 0.6f : 8; pathAt(b.path, tmin(b.s + ah, G.path[b.path].len), x2, y2); pathAt(b.path, big ? tmax(0.f, b.s - ah) : b.s, bx, by); Push p(at(b.x, b.y, 0, 1, ghost ? 0.30f : 1));
        shadow(big ? 9.f : 3.f, r * 0.9f + (big ? 12 : 4), r * (big ? 1.0f : 0.8f), r * 0.42f, 0.24f); if (b.dashT > 0) { glow(0, r * 1.6f, r * 1.5f, K(0xFF8020, 0.8f)); flame(0, r * 1.5f, r * 0.8f, time, PI); }
        if (b.type == B_LANTERN) { ell(0, 0, 140, 140, rgb(0x50C8B8, 0.10f), rgb(0x50C8B8, 0.10f)); ring(0, 0, 140, 2, rgb(0x90F0E0, 0.45f)); }
        if (b.shade) { glow(0, 0, r * 1.9f, rgb(0x60E0D0, 0.7f)); ring(0, 0, r * 1.3f, 1.6f, rgb(0xA0FFF0, 0.6f)); }
        if (b.rageT > 0) { glow(0, 0, r * 2.4f, rgb(0xFF4010, 0.8f)); for (int k = 0; k < 2; k++) flame((k - 0.5f) * r, r * 0.9f, r * 0.6f, time + k, PI); }
        if (b.type == B_PIPER && b.stunT <= 0) for (int k = 0; k < 2; k++) { const float f = fmodf(time * 0.5f + k * 0.5f + b.wob, 1.f); ring(0, 0, r + (PIPE_R - r) * f, 1.8f, rgb(0xC8D890, 0.55f * (1 - f))); }  // as far as you can hear it
        if (b.hurry) { const float an = atan2f(y2 - by, x2 - bx); for (int k = -1; k <= 1; k++) { const float ox = -sinf(an) * k * r * 0.6f, oy = cosf(an) * k * r * 0.6f, d0 = r * 1.1f, d1 = r * (k ? 1.7f : 2.1f); line(ox - cosf(an) * d0, oy - sinf(an) * d0, ox - cosf(an) * d1, oy - sinf(an) * d1, 2.2f, rgb(0xD8E4A0, 0.8f)); } }
        { Push hop(at(0, b.hopT > 0 ? -26 * sinf(PI * tclamp(b.hopT / 0.45f, 0.f, 1.f)) : 0)); drawBalloon(b.type, b.bareT > 0 ? b.mods & ~MOD_CAMO : b.mods, r, b.wob, time, b.hp / b.maxHp, b.type == B_HEX ? (int)ceilf(b.ward * 4 / HEX_WARD) : (b.type == B_FLEA && b.hopT > 0) || (b.type == B_ROCKET && b.lit) ? 0 : b.seg, atan2f(y2 - by, x2 - bx)); }
        if (G.markT > 0 && big) { float y = -r - 26 + sinf(time * 5) * 2; warn(0, y, 10); }
        if (b.linked) { float lx = b.lx - b.x, ly = b.ly - b.y; if (len2(lx, ly) > 14 * 14) chainTo(lx, ly); }  // over this one, under the one in front
        if (b.glueT > 0) { Col c = K(b.dotT > 0 ? 0xA8E068 : 0xFFC850, 0.92f); for (int k = 0; k < 3; k++) ell((k - 1) * r * 0.45f, r * (0.62f + 0.12f * (k % 2)), r * 0.22f, r * 0.34f, c, c, 0, 0.9f); }
        if (b.slowT > 0 || b.stunT > 0) { if (b.slowT > 0) for (int k = 0; k < 3; k++) star(cosf(k * 2.1f + time) * r * 0.9f, sinf(k * 2.1f + time) * r * 0.9f, 4.6f, 6, 3, K(0xFFFFFF), K(0xC8E8FF), M_FOLD, 0.8f); if (b.stunT > 0 && !big) ell(0, 0, r * 1.05f, r * 1.12f, K(0xA8DCFF, 0.35f), K(0xD8F0FF, 0.5f)); }
        if (b.cloakT > 0 && b.bareT <= 0) { float al = tmin(1.f, b.cloakT * 2) * 0.72f; for (int k = 0; k < 4; k++) put(S_ELL, M_SMOKE, cosf(k * 1.6f + time * 0.8f) * r * 0.62f, sinf(k * 1.6f + time * 0.8f) * r * 0.6f, r * 0.95f, r * 0.9f, rgb(0x9188B4, al), 0).seed = k * 0.4f; }
        if (b.bub) { ell(0, 0, r * 1.38f, r * 1.38f, K(0xE8FCFF, 0.30f), K(0x80DCF8, 0.38f)); ring(0, 0, r * 1.36f, 2, K(0xE8FCFF, 0.95f)); ell(-r * 0.6f, -r * 0.75f, r * 0.24f, r * 0.13f, K(0xFFFFFF, 0.95f), K(0xFFFFFF, 0.95f), 0, 0, -0.7f); }
        if (big && !isBoss(b.type) && b.hp < b.maxHp) { box(0, -r - 10, 24, 3.5f, 3, INK, INK, 0, 1); float f = b.hp / b.maxHp; box(-23 * (1 - f), -r - 10, 23 * f, 2.5f, 2, K(0x7CE070), K(0x48B048)); }
    }
    for (auto& t : G.tw) if (t.alive && t.type == T_OMEN && G.active) for (auto& l : t.locks) for (auto& b : G.b) if (b.id == l.id && !b.dead && !b.hidden) {  // the look goes from sickly to furious
        const float h = tmin(1.f, l.heat / 5), r = BD[b.type].r, R1 = r * (1.9f - 0.5f * h); const Col c = mixc(rgb(0xA8C050), rgb(0xE03018), h); line(t.x, t.y, b.x, b.y, 1.2f + h * 3.4f, fade(c, 0.16f + 0.22f * h)); glow(b.x, b.y, r * (1.6f + h), fade(c, 0.35f + 0.5f * h)); ring(b.x, b.y, R1, 1.4f + h, fade(c, 0.85f));
        for (int k = 0; k < 4; k++) { const float an = k * PI / 2 + time * (0.6f + h * 3); tri(b.x + cosf(an) * R1, b.y + sinf(an) * R1, 1.8f, 3.4f + h * 2, c, dark(c, 0.3f), 0, 0.9f, an - PI / 2); } break; }
    drawMapOver();
    for (auto& t : G.tw) if (t.alive && t.type == T_RANG && t.up[0] >= 3) for (int k = 0; k < (t.up[0] >= 4 ? 3 : 1); k++) for (int j = 0; j < t.s.shots; j++) { float x, y; orbitPos(t, k, j, x, y); ell(x, y, t.s.r, t.s.r, K(0xFFFFFF, 0.18f), K(0xFFFFFF, 0.18f)); rang(x, y, t.s.r * 0.85f, K(k == 0 ? 0xF88020 : k == 1 ? 0x40B0F0 : 0xFFD040), time * 18 * (k == 1 ? -1 : 1), t.up[1] >= 3); }
    for (auto& p : G.pr) { if (p.kind == PK_SPIKES || p.kind == PK_WALL || (p.kind == PK_GATE && p.pierce) || p.src < 0) continue; drawProj(p, time); }
    for (auto& t : G.tw) if (t.alive && t.type == T_PLANE) { bool up = t.px != 0 || t.py != 0; float x = up ? t.px : t.x, y = up ? t.py : t.y; shadow(x + 12, y + 26, 16, 10, 0.2f); Push p(at(x, y, 0, t.horror ? 1.9f : 1)); if (t.horror) { glow(0, 0, 60, rgb(0xFF2010, 0.6f)); for (int k = 0; k < 6; k++) { float an = t.ang + PI + (k - 2.5f) * 0.32f; tentacle(cosf(an) * 8, sinf(an) * 8, an, 26, time + k, K(0x404858)); } } drawPlane(t.up[0], t.up[1], t.ang, time); if (t.up[2] >= 1) { Push g(at(0, 0, t.ang + PI / 2)); for (int k = 0; k < tmin(t.up[2], 4); k++) { const float gx = (k & 1 ? 1 : -1) * (5.f + k / 2 * 6); stapler(gx, -10, 0.42f, -PI / 2); } } }
    g_booms = 0; for (auto& f : G.fx) g_booms += f.kind == FX_BOOM; for (auto& f : G.fx) drawFx(f);
    if (G.map == 3 && !g_thumb) for (int i = 0; i < 40; i++) { float t = fmodf(time * (0.05f + i % 3 * 0.015f) + i * 0.0731f, 1.f); ell(fmodf(i * 173.3f + sinf(time * 0.5f + i) * 14 + 1000, 1000), t * 720, 1.6f + i % 3 * 0.5f, 1.6f + i % 3 * 0.5f, K(0xFFFFFF, 0.8f), K(0xFFFFFF, 0.8f)); }
    if (G.map == 7) for (int i = 0; i < 7; i++) { float x = fmodf(i * 211.f + time * (5 + i % 3 * 2), 1400) - 200; put(S_ELL, M_SMOKE, x, 90 + (i * 173 % 560), 190, 62, rgb(0x5C6C60, 0.20f), 0).seed = i * 0.61f; }  // mist, thin enough to see through
    if (G.map == 16) for (int i = 0; i < 6; i++) { float x = fmodf(i * 241.f + time * (6 + i % 3 * 2), 1400) - 200; put(S_ELL, M_SMOKE, x, 80 + (i * 197 % 580), 180, 54, rgb(0x6C6078, 0.18f), 0).seed = i * 0.4f; }
    drawAir(time);
    if (!g_thumb) box(500, 360, 500, 360, 0, rgb(0x08050A, G.map == 10 || G.map == M_PIT ? 0.52f : 0.30f), 0, M_VIGN);  /* light enough that nothing hides where the path comes in */
    if (G.rallyT > 0) box(500, 360, 498, 358, 0, K(0xFFD040, 0.07f), K(0xFF8020, 0.07f));
    if (G.robT > 0) box(500, 360, 498, 358, 0, K(0xFFE060, 0.08f), K(0xC89020, 0.08f));
}
