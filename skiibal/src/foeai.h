// foeai.h - what the big cast does: how they get about, what they do to you and what becomes of them when you shoot them. The bosses are
// in foeboss.h, who turns up when in foespawn.h. One rule throughout: nothing in here adds to EN while the enemies are being stepped;
// whoever has to join in goes on a list (CALLED) and comes out of it afterwards. Included by game.h, before killEnemy.
#pragma once

static bool blastAt(vec3 at, float R, float dmg, int cause, const char* name, const char* why); static void ignite(Enemy& e);
struct Later { vec3 p; float R, dmg; int cause; const char *name, *why; }; static std::vector<Later> LATER;   // bangs that go off at the end of the step, when nobody is in the middle of a list
struct Called { int t; vec3 at; int st; u32 link; }; static std::vector<Called> CALLED;
struct Past { vec3 p; float h, t; int shots; bool air; }; static Past PAST[256]; static int g_pastN = 0;   // where you've been lately
static vec3 g_pf = { 0, 0, 1 }, g_pr = { 1, 0, 0 }; static bool g_foeWar = false; static float g_foeRate = 1;
static const vec3 C_FOE = { 1.0f, 0.72f, 0.25f };

static Enemy* foeById(u32 id) { if (id) for (auto& e : EN) if (e.id == id && e.alive) return &e; return 0; }
static int foeCount(int t) { int n = 0; for (auto& e : EN) n += e.alive && e.type == t; return n; }
static vec3 laneAt(float z, float lat) { if (const Site* s = caveIn(z, 20)) { const float w = caveW(*s, z) - 2.2f; lat = clampf(lat, -w, w); } const Site& s = siteAt(z); if (s.kind == H_BRIDGE && fabsf(z - s.z) < GORGEW + 5) lat = clampf(lat, -1.5f, 1.5f); const float x = pathX(z) + lat; return V(x, groundH(x, z), z); }
static float skyH(float x, float z) { const Site* s = caveIn(z, 12); return groundH(x, z) + (s ? caveH(*s, z) + 5 : 0); }   // the lowest something big can hang: over the top of an ice cave
static bool foeLive() { return !P.dead && P.crashT <= 0; }
static bool foeHit(float dmg, const char* why, float st, vec3 from, int size = 2) { if (!foeLive() || g_attract) return false; popup(why, C_RED, size); hurtPlayer(dmg, why); stumble(st, from); g_shake = tmax(g_shake, 0.4f + st); return true; }
static bool jumpedIt() { return P.pos.y - groundH(P.pos.x, P.pos.z) > 0.6f || g_playT - g_jumpAt < 0.25f || P.jumpBuf > 0; }
static void iceBits(vec3 at, vec3 v, int n, float sz, vec3 col) { for (int i = 0; i < n; i++) addGib(at + rndSphere() * 0.4f, v + rndSphere() * rnd(3, 8) + V(0, rnd(1, 4), 0), V(rnd(0.05f, 0.16f), rnd(0.05f, 0.18f), rnd(0.05f, 0.14f)) * sz, col * rnd(0.85f, 1.1f), 5, 0); for (int i = 0; i < n; i++) part(at + rndSphere() * 0.4f, v + rndSphere() * 5 + V(0, 2, 0), rnd(0.4f, 0.9f), rnd(0.03f, 0.08f), V(0.75f, 0.92f, 1.0f), 4); }
static Prop& addProp(int kind, vec3 p, vec3 v, float r, float life, u32 owner = 0) { Prop q = {}; q.kind = kind; q.p = p; q.v = v; q.r = r; q.life = life; q.owner = owner; if (PROPS.size() > 90) PROPS.erase(PROPS.begin()); PROPS.push_back(q); return PROPS.back(); }

// ---------------------------------------------------------------- being shot
// how much of a hit gets through, 0: none of it
static float foeGuard(const Enemy& e, vec3 dir, int cause) {
    const bool gun = cause == 0 || cause == 8 || cause == 4;
    switch (e.type) {
    case F_SHIELD: { if (!gun || (cause != 4 && e.part == 1)) return 1; const vec3 f = flatv(dir), s = V(sinf(e.ta), 0, cosf(e.ta)); return dot(norm(f + V(1e-4f, 0, 0)), s) < -0.35f ? 0.0f : 1.0f; }
    case F_SKATER: return gun && e.st == 1 ? 0.0f : 1.0f;
    case F_TWIN: return e.st ? 1.0f : 0.0f;
    case F_CHAMP: return 0;
    case F_MOLE: return e.st != 2 && gun ? 0.0f : 1.0f;
    case F_WORM: return e.st == 2 ? 1.0f : 0.0f;
    case F_DRAGON: return e.st == 2 ? 1.6f : cause == 3 || e.part ? 1.0f : 0.4f;
    case F_PLOW: return gun && e.part == 1 ? 0.0f : e.part == 2 && e.tb > 0 ? 2.5f : cause == 7 ? 4.0f : 0.5f;
    case F_LIFTOP: return e.st == 2 ? 1.4f : (e.part > 0 && e.lg[e.part - 1] > 0) || !gun ? 1.0f : 0.0f;
    case F_FACE: return e.part > 0 || cause == 3 ? 1.0f : 0.0f;
    case F_SANTA: return e.part == 3 ? 0.4f : e.part == 4 ? 0.5f : 1.0f;
    case F_GOLEM: return 0.5f; }
    return 1;
}
static void foeBlock(const Enemy& e, vec3 dir, int cause) {   // it bounces off
    if (cause == 0 || cause == 8) weakNo(e); if (e.type == F_CHAMP || cause == 4) return; const vec3 at = e.pos + V(0, 1.1f * enScale(e.type), 0) - dir * (0.5f * enScale(e.type)); if (e.type == F_MOLE || e.type == F_WORM) { snowPuff(e.pos + V(0, 0.3f, 0), V(0, 3, 0), 5, 2); return; }
    sparksAt(at, e.vel * 0.9f, cause == 8 ? 3 : 12); sfxAt(S_CHOP, at, cause == 8 ? 0.35f : 0.8f, 20, rnd(1.7f, 2.2f));
}
// b off its health, wherever that hit it
static void foeHurt(Enemy& e, float b, vec3 dir, int cause) {
    const FootRig g = rareRig(e);
    if (e.type == F_LIFTER) {   // three on a chair: each has his own, and the cable has everybody's
        if (e.part == 5) { e.lg[3] += b; if (e.lg[3] >= 2) { e.lg[3] = 99; e.hp = 0; } return; }
        const int i = clampf((float)e.part, 0, 2) == e.part ? e.part : 0; int k = i; if (e.st >> k & 1) for (k = 0; k < 2 && (e.st >> k & 1); k++) {} e.lg[k] += b; if (e.lg[k] < 1) return; e.st |= 1 << k; e.hp -= 1; crewGore(e, rigAt(g, (k - 1) * 0.62f, 0, 0), dir, 1.0f); sfxAt(S_GIB, e.pos, 0.9f, 25); if (e.hp > 0 && !g_attract) event("OFF THE CHAIR", 160, C_RED); return; }
    if (e.type == F_BOB) { const int was = (int)ceilf(e.hp); e.hp -= cause == 3 || cause == 9 ? 4.0f : cause == 8 ? b * 0.45f : cause == 4 ? b * 0.12f : 1.0f; for (int i = tmax(0, (int)ceilf(e.hp)); i < was; i++) { crewGore(e, rigAt(g, 0, 0.2f, 0.78f - 0.62f * i), dir + V(0, 0.8f, 0), 1.0f); sfxAt(S_GIB, e.pos, 0.9f, 25); if (e.hp > 0 && !g_attract) event("ONE OFF THE BOB", 160, C_RED); } return; }
    if (e.type == F_SANTA && e.part == 3 && cause != 9 && g_playT - e.lg[0] > 2.2f) { e.lg[0] = g_playT; ammoFromKill(0.8f); const vec3 at = rigAt(g, 0, 2.6f, -1.4f); for (int i = 0; i < 7; i++) addGib(at, e.vel * 0.7f + rndSphere() * 6 + V(0, 5, 0), V(0.14f, 0.12f, 0.14f), i & 1 ? V(0.15f, 0.45f, 0.85f) : V(0.20f, 0.65f, 0.25f), 5, 0); if (!g_attract) popup("SACK SHOT: AMMO", C_GREEN, 1); }
    const bool limbs = e.type == F_LIFTOP || e.type == F_FACE || e.type == F_DRAGON;
    if (limbs && e.st != 2) { int i = e.part - 1; const int n = e.type == F_LIFTOP ? 4 : 2; if (i < 0 || i >= n || e.lg[i] <= 0) { i = -1; if (cause == 3 || e.type == F_FACE) for (int k = 0; k < n; k++) if (e.lg[k] > 0) i = k; }
        if (i >= 0) { b = tmin(b, e.lg[i]); e.lg[i] -= b; if (e.lg[i] <= 0) { g_shake = tmax(g_shake, 0.8f); vec3 at = e.pos;
            if (e.type == F_LIFTOP) { vec3 h, k, f; liftopLeg(e, g, i, h, k, f); at = k; metalBits(k, e.vel, V(0.45f, 0.47f, 0.52f), 12, 1.8f); } else if (e.type == F_FACE) at = faceEye(e, i, P.pos.z > e.pos.z); else at = rigAt(g, i ? 3.0f : -3.0f, 0.5f, 0);
            boomFx(at, 0.5f); sfxAt(S_CRASH, at, 1.2f, 60, 0.6f); if (e.type == F_DRAGON) iceBits(at, e.vel, 14, 2.2f, V(0.62f, 0.84f, 0.95f)); if (!g_attract) event(e.type == F_LIFTOP ? "LEG SHOT OUT" : e.type == F_FACE ? "EYE OUT" : "WING SHOT OFF", 500, C_GOLD, 2); } } }
    e.hp -= b;
}
// what comes off the ones that don't bleed
static void foeBits(const Enemy& e, vec3 dir, float power) {
    const float sc = enScale(e.type); const vec3 at = e.pos + V(0, 0.9f * sc, 0), v = e.vel * 0.8f + dir * (5 * power);
    switch (e.type) {
    case F_GINGER: for (int i = 0; i < 16; i++) addGib(e.pos + V(rnd(-.3f, .3f), rnd(0.2f, 1.7f), rnd(-.2f, .2f)), v + rndSphere() * 5 + V(0, 3, 0), V(rnd(0.06f, 0.17f), rnd(0.06f, 0.16f), 0.05f), e.jacket * rnd(0.8f, 1.15f), 5, 0); for (int i = 0; i < 26; i++) part(at + rndSphere() * 0.5f, v * 0.6f + rndSphere() * 5 + V(0, 2, 0), rnd(0.6f, 1.3f), rnd(0.03f, 0.08f), i % 4 ? e.jacket * rnd(0.7f, 1.1f) : V(0.97f, 0.96f, 0.93f), 4); sfxAt(S_BONES, at, 1.0f, 20, 0.7f); break;
    case F_SNOWMAN: snowPuff(at, dir * 6, 60, 5, 0.4f); for (int i = 0; i < 4; i++) addGib(at, v + rndSphere() * 4 + V(0, 5, 0), V(0.05f, 0.04f, 0.04f), i ? V(0.07f, 0.07f, 0.08f) : V(1, 0.45f, 0.05f), 5, 0); sfxAt(S_PUFF, at, 1.0f, 20); break;
    case F_DRONE: metalBits(at, e.vel, V(0.25f, 0.26f, 0.30f), 4, 0.5f); sparksAt(at, e.vel, 10); sfxAt(S_CHOP, at, 0.7f, 20, 1.8f); break;
    case F_WISP: for (int i = 0; i < 18; i++) part(at, rndSphere() * 4, rnd(0.3f, 0.7f), rnd(0.03f, 0.06f), V(0.5f, 1.1f, 1.8f), 3); sfxAt(S_ICE, at, 0.7f, 18, 2.2f); break;
    default: iceBits(at, v, 22, 1.1f * sc, e.jacket); sfxAt(S_ICE, at, 1.1f, 25, 0.9f); }
}
static void foeReturnGun(const char* say) { if (g_stolen < 0) return; g_stolen = -1; popup(say, C_GREEN, 1); g_au.ui(S_SWITCH, 0.6f, 1.2f); }
// what an ordinary one's death sets off, once it's dead
static void foeGone(Enemy& e, int cause) {
    const float d = len(e.pos - P.pos); if (g_attract) return;
    switch (e.type) {
    case F_GINGER: if (d < 16 && !envKill(cause)) { P.hp = tmin(MAXHP, P.hp + 10); event("TASTY", 60, V(0.95f, 0.70f, 0.40f), 0); } break;
    case F_THIEF: foeReturnGun("GOT YOUR GUN BACK"); break;
    case F_TEACH: event("SCHOOL'S OUT", 200, C_GOLD); break;
    case F_DRUMMER: popup("THE BEAT STOPS", C_FOE, 1); break;
    case F_SNOWMAN: if (e.st < 2 && !envKill(cause)) event("IT WAS ALIVE", 120, C_WHITE); break;
    case F_MIRROR: if (cause == 2 || cause == 9) { event("STEERED IT IN", 700, C_CYAN, 2); ammoFromKill(1); } break;
    case F_GLIDER: if (e.st) event("GROUNDED", 200, C_CYAN); break; }
}
static void bossDown(Enemy& e, vec3 dir, bool head, int cause, float power) {
    e.alive = false; const vec3 at = e.pos + V(0, 1.5f * enScale(e.type), 0);
    if (isMetal(e.type)) { metalBits(at, e.vel, e.jacket, 34, 2.6f); boomFx(at, 2.4f); crewGore(e, at, dir + V(0, 1, 0), 1.6f); }
    else if (e.type == F_DRAGON || e.type == F_CHAMP || e.type == F_FACE) { iceBits(at, e.vel, 60, 2.6f, e.type == F_FACE ? e.jacket : V(0.62f, 0.84f, 0.95f)); snowPuff(at, V(0, 4, 0), 90, 9, 0.6f); sfxAt(S_ICE, at, 1.4f, 90, 0.4f); }
    else { gore(e, dir, head, power * 1.6f); gore(e, V(0, 1, 0), true, 2.2f); }
    sfxAt(S_GIB, at, 1.4f, 60, 0.6f); sfxAt(S_BOOM, at, 1.0f, 80, 0.6f); if (g_attract) return;
    char b[64]; snprintf(b, sizeof b, "%s %s DEAD", bossTitle(e), e.type == F_TWIN ? "ARE" : "IS"); if (e.type == F_CHAMP) snprintf(b, sizeof b, "YOU BEAT THE OLD CHAMPION"); if (e.type == F_FACE) snprintf(b, sizeof b, "YOU BLINDED THE MOUNTAIN");
    g_noRefill = envKill(cause); special(b, 4000 + 1500 * g_bossN, 3, V(1.0f, 0.85f, 0.3f)); g_noRefill = false;
    P.hp = MAXHP; S.kills++; g_runBosses++; goalCount("BOSS"); g_hitstop = tmax(g_hitstop, 0.25f); if (T_PERKS > 0.5f) g_perkPending = true; g_shake = tmax(g_shake, 1.6f); if (!envKill(cause)) ammoFromKill(15);
    if (e.type == F_TWIN) for (auto& o : EN) if (o.alive && o.type == F_TWIN && &o != &e) { o.alive = false; gore(o, dir, false, 1.6f); }
}
static void toughDown(Enemy& e, vec3 dir, bool head, int cause, float power) {
    e.alive = false; const FootRig g = rareRig(e); const vec3 mid = rigAt(g, 0, 1.0f, 0); const char* say = "DOWN"; int pts = 900, lvl = 1; const bool ours = !envKill(cause);
    switch (e.type) {
    case F_GUNSLED: metalBits(mid, e.vel, e.jacket, 14, 1.0f); boomFx(mid, 0.45f); crewGore(e, mid, dir + V(0, 0.8f, 0), 1.1f); say = "MACHINE GUN SCRAPPED"; break;
    case F_LIFTER: if (e.lg[3] >= 2) { for (int i = 0; i < 3; i++) if (!(e.st >> i & 1)) { const float x = (i - 1) * 0.62f; Called c = { E_SKIER, rigAt(g, x, 0, 0), 77, 0 }; CALLED.push_back(c); } sfxAt(S_CRASH, mid, 1.0f, 60, 1.4f); metalBits(mid, V(0, 0, 0), V(0.4f, 0.4f, 0.44f), 8, 1.0f); say = "CABLE CUT"; pts = 1200; } else say = "ROW CLEARED"; break;
    case F_GOLEM: iceBits(mid + V(0, 1, 0), e.vel, 40, 2.0f, e.jacket); snowPuff(mid, V(0, 3, 0), 50, 6, 0.5f); sfxAt(S_ICE, mid, 1.3f, 40, 0.6f); say = "GOLEM SHATTERED"; pts = 1200; break;
    case F_BEAR: gore(e, dir, head, 1.5f); gore(e, V(0, 1, 0), false, 1.2f); say = "BEAR DOWN"; pts = 1200; break;
    case F_MOOSE: gore(e, dir, head, 1.6f); gore(e, V(0, 1, 0), false, 1.4f); say = "MOOSE DOWN"; pts = 700; break;
    case F_CANNON: { metalBits(mid, e.vel, e.jacket, 20, 1.3f); const Later l = { mid, 8.5f, 20, ours ? 3 : 9, "SNOWED UNDER", "CAUGHT IN THE BANG" }; LATER.push_back(l); say = "CANNON BLOWN"; break; }
    case F_BOB: metalBits(mid, e.vel, e.jacket, 14, 1.1f); boomFx(mid, 0.4f); say = "BOBSLEIGH WIPED OUT"; pts = 1200; break;
    case F_CATAPULT: woodChips(mid, dir, 60); for (int i = 0; i < 10; i++) addGib(mid + rndSphere() * 0.8f, rndSphere() * 6 + V(0, 5, 0), V(0.07f, rnd(0.3f, 0.8f), 0.07f), e.jacket, 5, 0); for (int i = -1; i <= 1; i += 2) crewGore(e, rigAt(g, 1.45f * i, 0, -0.7f), dir + V(0, 0.8f, 0), 1.0f); sfxAt(S_TREE, mid, 1.2f, 40, 0.7f); say = "CATAPULT DOWN"; pts = 1100; break;
    case F_SNAKE: for (int i = 0; i < SNAKEN; i += 2) crewGore(e, snakeAt(e, i) - V(0, 0.8f, 0), dir + V(0, 0.6f, 0), 0.5f); say = "SNAKE SKINNED"; pts = 1000; break;
    case F_GONDOLA: { metalBits(mid, e.vel, e.jacket, 26, 1.6f); for (int i = 0; i < 3; i++) crewGore(e, mid + rndSphere(), dir + V(0, 1, 0), 1.2f); const Later l = { mid + V(0, 0.5f, 0), 8.0f, 20, ours ? 3 : 9, "HIT BY A GONDOLA", "CAUGHT IN THE BANG" }; LATER.push_back(l); say = "GONDOLA DOWN"; pts = 1800; lvl = 2; break; } }
    sfxAt(S_GIB, mid, 1.1f, 40, 0.8f); if (g_attract) return; (void)power;
    g_noRefill = !ours; special(say, pts, lvl, C_FOE); g_noRefill = false; S.kills++; P.hp = tmin(MAXHP, P.hp + 12); g_hitstop = tmax(g_hitstop, 0.09f); if (ours) ammoFromKill(3); else goalCount("BY NATURE");
}
// a hit on one of them. 0 it shrugged that off, 1 dead and dealt with, 2 dead like anybody else: carry on in killEnemy
static int hitFoe(Enemy& e, vec3 dir, bool head, int cause, float power) {
    if (offGround(e.type) && (cause == 2 || cause == 6)) return 0;
    if (cause == 9 && isBoss(e.type) && (e.type == F_CHAMP || e.type == F_TWIN)) return 0;
    const float g = foeGuard(e, dir, cause); if (g <= 0) { foeBlock(e, dir, cause); return 0; }
    if (tough(e.type)) {
        const float k = clampf((power - 1.4f) / 0.9f, 0, 1), was = e.hp; const bool boss = isBoss(e.type), solo = e.type == F_LIFTER || e.type == F_BOB;
        if (e.hp > 0) { const float b = cause == 0 ? (head ? 16.0f : 7.0f) : cause == 3 ? (boss ? 7 + 12 * k : 14 + 22 * k) : cause == 5 ? 4.5f : cause == 6 ? 14.0f : cause == 1 ? 5.0f : cause == 9 ? (boss ? 14.0f : 40.0f) : 3.0f; if (cause == 3 && solo) e.part = 5; foeHurt(e, b * g, dir, cause); }
        if (e.hp > 0) {
            e.flinch = 1; g_hitmark = tmax(g_hitmark, 0.18f); const float sc = enScale(e.type); const vec3 at = e.pos + V(0, (e.type == F_LIFTOP ? 0.6f : 1.0f) * sc, 0);
            if (e.type == F_GOLEM) { iceBits(at + dir * 0.6f, e.vel, 12, 1.5f, e.jacket); sfxAt(S_ICE, at, 1.1f, 30, 0.8f); const float q = tmax(1.0f, e.maxHp) * 0.25f; if ((int)(was / q) != (int)(e.hp / q)) for (int i = 0; i < 2; i++) { Prop& c = addProp(PR_CHUNK, at + rndSphere() * 0.6f, e.vel * 0.8f + rndSphere() * 5 + V(0, 5, 0), rnd(0.32f, 0.45f), 9, e.id); c.a = rnd(0, 6); } }
            else if (isMetal(e.type)) { sparksAt(at - dir * 0.8f, e.vel * 0.9f, 16); if (rnd() < 0.5f) metalBits(at, e.vel, e.jacket, 1, 0.9f); sfxAt(S_CHOP, at, 1.0f, 30, rnd(1.4f, 1.8f)); }
            else if (!solo) { sfxAt(S_FLESH, at, 0.9f, 30, rnd(0.6f, 0.75f)); for (int i = 0, m = fxN(26, T_BLOOD); i < m; i++) part(at + rndSphere() * 0.4f * sc, e.vel * 0.8f + dir * rnd(2, 7) + rndSphere() * 4, rnd(0.6f, 1.4f), rnd(0.06f, 0.14f), e.type == F_DRAGON || e.type == F_FACE ? V(0.45f, 0.85f, 1.1f) : bloodCol(), 0); }
            if (e.type == F_BEAR && e.st == 0) e.st = 1;
            return 0;
        }
        if (isBoss(e.type)) bossDown(e, dir, head, cause, power); else toughDown(e, dir, head, cause, power); return 1;
    }
    if (e.type == F_GLIDER && e.st == 0 && e.part == 1 && (cause == 0 || cause == 8)) { e.st = 1; e.hp = e.maxHp; e.ta = 0; for (int i = 0; i < 12; i++) addGib(e.pos + V(rnd(-2.5f, 2.5f), 5.6f, rnd(-.5f, .5f)), rndSphere() * 3 + V(0, 2, 0), V(0.35f, 0.01f, 0.3f), i & 1 ? e.hat : e.jacket, 5, 0); sfxAt(S_PUFF, e.pos, 1.2f, 40, 1.4f); if (!g_attract) event("CUT DOWN", 350, C_CYAN, 2); return 0; }
    if (e.type == F_FISHER && e.part == 5 && e.st == 1 && (cause == 0 || cause == 8)) { e.st = 0; e.hp = e.maxHp; e.throwT = rnd(3, 5); sfxAt(S_BOLT, P.pos, 0.9f, 20, 2.0f); if (!g_attract) event("LINE CUT", 300, C_CYAN, 2); return 0; }
    if (e.type == F_GINGER && e.st == 0 && !head && cause != 3 && cause != 4 && cause != 9 && cause != 5) {   // a bite out of him: an arm gone, and he's still coming
        e.st = 1; e.hp = e.maxHp; e.flinch = 1; const vec3 at = e.pos + V(0, 1.1f, 0); for (int i = 0; i < 5; i++) addGib(at, e.vel * 0.8f + dir * 5 + rndSphere() * 4 + V(0, 3, 0), V(rnd(0.06f, 0.14f), rnd(0.06f, 0.14f), 0.05f), e.jacket, 5, 0); for (int i = 0; i < 14; i++) part(at, e.vel * 0.7f + rndSphere() * 4 + dir * 4, rnd(0.5f, 1.0f), rnd(0.03f, 0.07f), e.jacket, 4); sfxAt(S_BONES, at, 0.9f, 20, 0.8f); g_hitmark = tmax(g_hitmark, 0.18f); return 0; }
    return 2;
}

// ---------------------------------------------------------------- getting about
enum { MV_NOTREE = 1, MV_SMASH = 2, MV_NOSEP = 4, MV_NOHEAD = 8, MV_SAFE = 16 };   // through trees as if they weren't there; straight through them, flattening them; no elbow room; the caller turns him; trees only bump him
static vec3 packTo(const Enemy& e, vec3 target, float k = 0.85f, float cap = 24) { vec3 c = flatv(target - e.pos) * k; const float l = len(c); if (l > cap) c = c * (cap / l); return flatv(P.vel) + c; }
static vec3 lane(float lat, float fwd, float wide = 17) { vec3 t = P.pos + g_pr * lat + g_pf * fwd; const float px = pathX(t.z); t.x = clampf(t.x, px - wide, px + wide); return t; }
static vec3 ramWant(const Enemy& e, float k = 1) { const vec3 to = flatv(P.pos + flatv(P.vel) * 0.3f - e.pos); return to * ((len(flatv(P.vel)) + T_RAMSPD * k) / tmax(len(to), 0.01f)); }
static void foeFace(Enemy& e, float yaw, float k, float dt) { e.heading += wrapAngle(yaw - e.heading) * tmin(1.0f, dt * k); }
static float yawTo(vec3 from, vec3 to) { return atan2f(to.x - from.x, to.z - from.z); }
// one step over the snow, going for the velocity `want`. False: the forest got him
static bool foeMove(Enemy& e, float dt, vec3 want, float maxS, float acc = 1, int fl = 0) {
    vec3 vh = flatv(e.vel); const vec3 vd = len(vh) > 1 ? norm(vh) : g_pf, vr = V(vd.z, 0, -vd.x); const float look = 7 + len(vh) * 0.55f, sc = enScale(e.type); bool killed = false;
    if (!(fl & MV_NOTREE)) { std::vector<Tree> down; forTrees(e.pos.x, e.pos.z, look + 2, [&](const Tree& t) {
        if (killed) return; const vec3 d = V(t.x - e.pos.x, 0, t.z - e.pos.z); const float dist = len(d); if (fl & MV_SMASH) { if (dist < t.r + 0.6f * sc) down.push_back(t); return; }
        if (dist < t.r + 0.3f && e.pos.y < t.y + t.h * 0.9f) { if (!(fl & MV_SAFE) && len(vh) > 16 && rnd() < T_TIMBER) { killed = true; if (t.r < 0.5f) down.push_back(t); return; } const vec3 out = dist > 1e-3f ? d * (-1.0f / dist) : V(1, 0, 0); e.pos = e.pos + out * (t.r + 0.35f - dist); vh = vh * 0.5f + out * 3; return; }
        const float ah = dot(d, vd); if (ah < -1 || ah > look) return; const float lt = dot(d, vr); if (fabsf(lt) < 2.8f) want = want + vr * ((lt > 0 ? -1.0f : 1.0f) * (look + 1 - ah) * (2.0f + len(vh) * 0.08f)); }); for (auto& t : down) fellTree(t, vh, false); }
    if (killed) { sfxAt(S_TREE, e.pos + V(0, 1, 0), 0.9f, 15); if (killEnemy(e, vd, false, 2, 0.6f)) { if (!g_attract && len(e.pos - P.pos) < 90) event("TIMBER!", 60, C_GREEN); return false; } }
    if (!(fl & MV_NOSEP)) { for (auto& o : EN) if (&o != &e && o.alive && !offGround(o.type) && o.link != e.id && e.link != o.id) { const vec3 d = flatv(e.pos - o.pos); const float l = len(d); if (l < 4 && l > 1e-3f) want = want + d * ((4 - l) * 2.5f / l); } if (e.mode != 2) { const vec3 d = flatv(e.pos - P.pos); const float l = len(d); if (l < 4.5f && l > 1e-3f) want = want + d * ((4.5f - l) * 3.0f / l); } }
    const float wl = len(want); if (wl > maxS) want = want * (maxS / wl); vec3 dv = want - vh; const float dl = len(dv), a = T_ENACC * dt * acc; if (dl > a) dv = dv * (a / dl); vh = vh + dv;
    e.lean += ((-dot(dv, vr) / tmax(dt, 1e-4f)) * 0.02f - e.lean) * tmin(1.0f, dt * 5); e.lean = clampf(e.lean, -0.5f, 0.5f); if (e.burnT > 0) e.lean = sinf(e.anim * 19) * 0.45f; else if (e.flinch > 0 && !tough(e.type)) e.lean += sinf(e.anim * 40) * e.flinch * 0.5f;
    const float oldH = groundH(e.pos.x, e.pos.z);
    if (!e.air) { const Site& s = siteAt(e.pos.z); if (s.kind == H_BRIDGE && e.pos.z > s.z - GORGEW - 5 && e.pos.z < s.z - GORGEW - 2.5f && len(vh) > 17 && gorgeCut(s, e.pos.x, s.z) > 5) { float y; if (!deckAt(e.pos.x, s.z - GORGEW + 2, y) || brGone(s.k)) { e.air = true; e.vy = e.dhdt + 7.5f; e.pos.y = oldH + 0.03f; } } }
    e.pos.x += vh.x * dt; e.pos.z += vh.z * dt; caveKeep(e, vh); e.vel.x = vh.x; e.vel.z = vh.z; const float h = groundH(e.pos.x, e.pos.z), dhdt = (h - oldH) / dt;
    if (!e.air) { if (dhdt < e.dhdt - GRAV * dt * 2.5f && len(vh) > 12) { e.air = true; e.vy = e.dhdt; e.pos.y = oldH + e.vy * dt; } else { e.pos.y = h; e.vy = clampf(dhdt, -60.0f, 30.0f); /* (the far lip of a gorge is a cliff) */ } e.dhdt = tmin(dhdt, 7.0f); }
    if (e.air) { e.vy -= GRAV * dt; e.pos.y += e.vy * dt; if (e.pos.y <= h && !inGorge(e.pos.x, e.pos.y, e.pos.z)) { e.pos.y = h; e.air = false; e.dhdt = tmin(dhdt, 7.0f); if (len(e.pos - P.pos) < 60) snowPuff(e.pos, e.vel * 0.3f, (int)(6 * sc), 1.5f * sc); } }
    e.vel.y = e.air ? e.vy : clampf(dhdt, -60.0f, 30.0f);
    if (!(fl & MV_NOHEAD)) { if (len(vh) > 2) foeFace(e, atan2f(vh.x, vh.z), 6, dt); else foeFace(e, yawTo(e.pos, P.pos), 4, dt); }
    const float wide = isQuad(e.type) || runsOn(e.type) ? 0.12f * sc : e.type == F_GUNSLED || e.type == F_BOB || e.type == F_SANTA ? 0.35f : e.type == F_PLOW ? 1.6f : e.type == F_GONDOLA || e.type == F_CANNON ? 0.9f : e.type == F_GOLEM ? 0.35f : e.type == F_SNAKE ? 0.4f : boardsOn(e.type) ? 0.15f : 0.0f;
    trackStep(e.pos, e.heading, !e.air && len(vh) > 1.5f, wide, e.trk, e.trkS, e.trkOn); if (len(vh) > 15 && !e.air && rnd() < 0.25f * sc && len(e.pos - P.pos) < 80) part(e.pos, e.vel * 0.5f + V(rnd(-1, 1), rnd(0.5f, 2), rnd(-1, 1)), rnd(0.3f, 0.6f), rnd(0.1f, 0.2f) * sc, V(0.96f, 0.98f, 1), 1);
    return true;
}
// one step through the air
static void foeFly(Enemy& e, float dt, vec3 to, float k, float cap, float acc, bool face = true, bool withYou = true) {
    vec3 c = (to - e.pos) * k; const float l = len(c); if (l > cap) c = c * (cap / l); vec3 want = (withYou ? flatv(P.vel) + V(0, P.ground ? P.vel.y : e.vel.y * 0.7f, 0) : V(0, 0, 0)) + c, dv = want - e.vel; const float dl = len(dv), a = acc * dt; if (dl > a) dv = dv * (a / dl); e.vel = e.vel + dv; e.pos = e.pos + e.vel * dt; e.air = true;
    const float gy = groundH(e.pos.x, e.pos.z) + 0.4f; if (e.pos.y < gy) { e.pos.y = gy; e.vel.y = tmax(0.0f, e.vel.y); } if (face && len(flatv(e.vel)) > 2) foeFace(e, atan2f(e.vel.x, e.vel.z), 4, dt);
    const vec3 F = V(sinf(e.heading), 0, cosf(e.heading)), R = V(F.z, 0, -F.x), q = dv * (1 / tmax(dt, 1e-4f)); e.pit += (clampf(e.vel.y * 0.03f, -0.5f, 0.4f) - e.pit) * tmin(1.0f, dt * 4); e.rol += (clampf(dot(q, R) * 0.025f, -0.7f, 0.7f) + 0.3f * e.flinch * sinf(e.anim * 30) - e.rol) * tmin(1.0f, dt * 4);
}
// throwing: base is how it flies (0 lobbed, 1 straight and fast, 2 heavy), look what it is, fan how far apart a volley lands
static void foeShot(Enemy& e, float side, int base, int look, float dmg) { enemyThrow(e, side, base); Ball& b = BALLS.back(); b.kind = look; if (dmg > 0) b.dmg = dmg; }
static bool foeThrows(Enemy& e, float dt, float lo, float hi, int vol, float gap, int base, int look, float dmg, float fan = 0, float reach = 85) {
    if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { foeShot(e, (e.volley - (vol + 1) * 0.5f) * fan, base, look, dmg); if (--e.volley > 0) e.windT = gap; else e.throwT = rnd(lo, hi); } return true; }
    if (g_foeWar && e.burnT <= 0 && e.mode == 0) { const float d = len(P.pos - e.pos); e.throwT -= dt * DF.throwR * g_foeRate * T_ENTHROW; if (e.throwT <= 0 && d > 6 && d < reach) { e.windT = 0.45f; e.volley = vol; } }
    return false;
}
// a charge, once e.mode is 1 (gathering) or 2 (going). 1: got you, 2: missed
static int foeRam(Enemy& e, float dt, float R, float dmg, const char* why, const char* dodge, int pts, float st) {
    const float dP = len(flatv(P.pos - e.pos)); e.modeT -= dt; if (e.mode == 1) { if (e.modeT <= 0) { e.mode = 2; e.modeT = 2.3f; e.minD = 1e9f; e.cur = 0; } return 0; } if (e.mode != 2) return 0;
    e.minD = tmin(e.minD, dP); if (dP < R && fabsf(P.pos.y - e.pos.y) < R + 0.6f && foeHit(dmg, why, st, e.pos - P.pos)) { e.mode = 0; e.throwT = rnd(3.5f, 5.0f); return 1; }
    if (e.modeT <= 0 || (e.minD < dP - 4 && dP > 6)) { e.mode = 0; e.throwT = rnd(2.6f, 4.4f); if (e.minD < R * 3.2f && !P.dead && !g_attract) event(dodge, pts, C_CYAN); return 2; } return 0;
}
static bool foeWants(Enemy& e, float dt, float near_, float far_, float tell) {   // time for the next charge
    if (!g_foeWar || e.mode || e.burnT > 0) return false; e.throwT -= dt * DF.throwR * g_foeRate; const float dP = len(flatv(P.pos - e.pos)); if (e.throwT > 0 || dP > far_ || dP < near_) return false; e.mode = 1; e.modeT = tell * DF.tell; return true;
}
// something swung round at knee height, seen coming for modeT seconds (mode 5). True when it lands
static bool foeWhip(Enemy& e, float dt, float reach, float dmg, const char* why, const char* say) {
    if (e.mode != 5) return false; e.modeT -= dt; if (e.modeT > 0) return false; e.mode = 0; e.an.slam = 0.45f; e.an.fol = 0.5f; sfxAt(S_SWING, e.pos + V(0, 1, 0), 1.2f, 40, 0.5f); sfxAt(S_BOLT, e.pos, 1.0f, 40, 0.5f);
    for (int i = 0; i < 26; i++) { const float a = rnd(0, 2 * PI), r = rnd(3, reach); vec3 q = e.pos + V(sinf(a), 0, cosf(a)) * r; q.y = groundH(q.x, q.z) + 0.3f; part(q, V(cosf(a), 0.3f, -sinf(a)) * 7 + e.vel * 0.6f, rnd(0.3f, 0.5f), rnd(0.15f, 0.35f), V(0.95f, 0.97f, 1), 1); }
    if (len(flatv(P.pos - e.pos)) < reach && foeLive() && !g_attract) { if (!jumpedIt()) foeHit(dmg, why, 0.9f, P.pos - e.pos); else event(say, 350, C_CYAN); } return true;
}
static void callIn(int t, vec3 at, int st = 0, u32 link = 0) { Called c = { t, at, st, link }; CALLED.push_back(c); }
static void bringDown(Enemy& e, float dt) {   // carried off, or dropped
    if (Enemy* h = foeById(e.held)) if (h->st == 2) { e.pos = h->pos - V(0, 2.0f, 0); e.vel = h->vel; e.air = true; e.vy = h->vel.y; e.lean = 0.3f * sinf(e.anim * 9); e.an.tw.v += rnd(-8, 8) * dt; animEnemy(e, dt); return; }
    e.vel.y -= GRAV * 0.9f * dt; e.pos = e.pos + e.vel * dt; e.air = true; e.vy = e.vel.y; e.lean = sinf(e.anim * 11) * 0.5f; animEnemy(e, dt);
    const vec3 d = e.pos + V(0, 0.8f, 0) - (P.pos + V(0, 1, 0)); if (len(d) < 1.5f && foeHit(18, "HIT BY A FALLING SKIER", 1.0f, d)) { e.held = 0; e.armor = 0; killEnemy(e, V(0, 1, 0), false, 9, 1.2f); return; }
    if (e.pos.y <= groundH(e.pos.x, e.pos.z)) { e.pos.y = groundH(e.pos.x, e.pos.z); e.held = 0; e.armor = 0; e.hitT = 0; const bool near_ = len(e.pos - P.pos) < 70; if (killEnemy(e, V(0, 1, 0), false, 9, 1.3f) && near_ && !g_attract) event("DROPPED", 90, C_CYAN); }
}

// ---------------------------------------------------------------- what they leave lying about
static void propBang(const Prop& p, bool ours) { const Later l = { propMid(p), p.kind == PR_GATE ? 4.5f : 4.6f, p.kind == PR_HEAD ? 17.0f : 15.0f, ours ? 3 : 9, ours ? "RETURN TO SENDER" : "BAD PRESENT", p.kind == PR_HEAD ? "HEADBUTTED BY A BOMB" : p.kind == PR_GATE ? "THAT WASN'T A GATE" : "UNWRAPPED" }; LATER.push_back(l); }
static void propBreak(size_t i) {   // shot
    Prop p = PROPS[i]; const vec3 m = propMid(p);
    if (p.kind == PR_STONE) { Prop& q = PROPS[i]; q.n = 1; q.v = V(0, 0, len(flatv(P.vel)) + 30); q.t = 0; q.life = 5; Enemy* o = foeById(p.owner); if (o) q.v = norm(flatv(o->pos + o->vel * 0.8f - p.p)) * (len(flatv(P.vel)) + 32); sparksAt(m, V(0, 0, 0), 14); sfxAt(S_CHOP, m, 1.2f, 25, 0.7f); if (!g_attract) event("SENT BACK", 150, C_CYAN); return; }
    if (p.kind == PR_GIANT) { Prop& q = PROPS[i]; q.n++; q.r = tmax(0.7f, q.r - 0.35f); snowPuff(m, V(0, 3, 0), 40, 5, 0.5f); sfxAt(S_PUFF, m, 1.0f, 25, 0.7f); if (q.n < 4) return; snowPuff(m, V(0, 3, 0), 90, 8, 0.6f); if (!g_attract) event("BROKE THE BIG ONE", 400, C_WHITE, 2); }
    else if (p.kind == PR_CHUNK) { iceBits(m, p.v * 0.5f, 8, 0.8f, V(0.6f, 0.84f, 0.96f)); sfxAt(S_ICE, m, 0.8f, 20, 1.4f); if (!g_attract) event("CHUNK SHOT", 60, C_CYAN, 0); }
    else if (p.kind == PR_FLAG) { woodChips(m, V(0, 1, 0), 10); if (!g_attract) event("FLAG DOWN", 120, C_CYAN); }
    else propBang(p, true);
    PROPS.erase(PROPS.begin() + i);
}
static bool propShot(vec3 eye, vec3 dir, float block) {
    int best = -1; float bt = block; for (size_t i = 0; i < PROPS.size(); i++) { if (!propShootable(PROPS[i].kind)) continue; const Prop& p = PROPS[i]; float t = -1; if (p.kind == PR_GATE) { for (int s = -1; s <= 1; s += 2) { const float q = raySphere(eye, dir, propMid(p) + V(s * (p.r + 0.7f), 0, 0), 1.1f); if (q >= 0 && (t < 0 || q < t)) t = q; } } else t = raySphere(eye, dir, propMid(p), propR(p)); if (t >= 0 && t < bt) { bt = t; best = (int)i; } }
    if (best < 0) return false; propBreak(best); return true;
}
static void propBoom(vec3 at, float R) { for (size_t i = PROPS.size(); i-- > 0;) if (propShootable(PROPS[i].kind) && len(propMid(PROPS[i]) - at) < R) propBreak(i); }
static void coalAt(vec3 p) { p.y = groundH(p.x, p.z); if (!caveIn(p.z, 0)) addProp(PR_COAL, p, V(0, 0, 0), 1.1f, 5); }

static void updateProps(float dt) {
    const bool live = foeLive() && !g_attract; const vec3 pc = P.pos + V(0, 0.9f, 0); const float above = P.pos.y - groundH(P.pos.x, P.pos.z);
    for (size_t i = 0; i < PROPS.size();) {
        Prop& p = PROPS[i]; p.t += dt; p.life -= dt; bool gone = p.life <= 0 || p.p.z < P.pos.z - 90; const vec3 d = pc - propMid(p); const float dd = len(d), h = groundH(p.p.x, p.p.z);
        switch (p.kind) {
        case PR_PRESENT: case PR_HEAD:
            if (!p.hit) { p.v.y -= GRAV * dt; p.p = p.p + p.v * dt; p.a += dt * 7; if (p.p.y <= h) { p.p.y = h; p.hit = true; snowPuff(p.p, V(0, 1, 0), 8, 2); if (p.kind == PR_HEAD) p.life = tmin(p.life, 0.12f); } }
            if (p.kind == PR_PRESENT && fmodf(p.t, p.life < 0.8f ? 0.14f : 0.34f) < dt) sfxAt(S_UI, p.p, 0.7f, 16, 1.6f); if (p.kind == PR_HEAD && rnd() < 0.6f) part(p.p + V(0, 0.35f, 0), V(0, 1.5f, 0) + rndSphere(), 0.3f, 0.05f, V(1.7f, 0.9f, 0.3f), 3);
            if (dd < 1.0f && live) p.life = 0; if (p.life <= 0) { propBang(p, false); gone = true; } break;
        case PR_STONE: { if (!p.n) { const float want = tmax(9.0f, len(flatv(P.vel)) - 13); p.v.z += clampf(want - p.v.z, -9 * dt, 9 * dt); float sw = 0; for (auto& e : EN) if (e.alive && e.type == F_CURLER && e.st == 1 && e.link == p.owner) sw += 1.6f; p.v.x += clampf(clampf(P.pos.x - p.p.x, -1, 1) * sw + (pathX(p.p.z + 5) - pathX(p.p.z)) / 5 * p.v.z - p.v.x, -8 * dt, 8 * dt); }
            p.p = p.p + p.v * dt; p.p.y = groundH(p.p.x, p.p.z); p.a += dt * 2.5f; if (rnd() < 0.3f) part(p.p, p.v * 0.4f + rndSphere(), 0.4f, 0.12f, V(0.96f, 0.98f, 1), 1);
            if (p.n) { for (auto& e : EN) if (e.alive && !offGround(e.type) && e.hitT <= 0 && len(e.pos + V(0, 0.4f, 0) - p.p) < 1.5f * tmax(1.0f, enScale(e.type))) { if (killEnemy(e, norm(p.v) + V(0, 0.5f, 0), false, 7, 1.4f)) event("BULLSEYE", 350, C_GOLD, 2); else e.hitT = 0.6f; } }
            else if (live && !p.hit && len(flatv(d)) < 0.95f && above < 0.45f) { p.hit = true; foeHit(16, "CURLED", 0.8f, p.p - P.pos); } else if (!p.hit && live && P.pos.z > p.p.z + 1) { p.hit = true; if (len(flatv(d)) < 2.6f) event(above > 0.4f ? "STONE HOP" : "STONE DODGED", 90, C_CYAN); } break; }
        case PR_FLAG: if (fmodf(p.t, 0.5f) < dt) { int n = 0; for (auto& e : EN) if (e.alive && !foeIs(e.type, FB_SMALL) && len(e.pos - p.p) < 22) { if (tough(e.type)) { if (e.type != F_CHAMP) e.hp = tmin(e.maxHp, e.hp + e.maxHp * 0.02f); } else if (!isFoe(e.type) && !isRare(e.type) && e.type != E_RIVAL && !e.armor && n < 1 && p.n < 2) { e.elite = true; e.armor = 1; p.n++; n++; for (int k = 0; k < 12; k++) part(e.pos + V(0, 1, 0), e.vel + rndSphere() * 3, 0.4f, 0.05f, V(0.8f, 0.5f, 1.5f), 3); } } }
            if (live && len(flatv(d)) < 1.7f && above < 2.5f) { gone = true; woodChips(propMid(p), norm(P.vel + V(0, 0.01f, 0)), 14); sfxAt(S_TREE, p.p, 0.6f, 10, 1.7f); event("FLAG DOWN", 180, C_CYAN); } break;
        case PR_GATE: if (!p.hit && P.pos.z > p.p.z) { p.hit = true; if (live && fabsf(P.pos.x - p.p.x) < p.r + 0.3f && above < 3) { Later l = { P.pos + V(0, 0.2f, 1.2f), 4.5f, 17, 9, "BAD GATE", "THAT WASN'T A GATE" }; LATER.push_back(l); gone = true; } else if (live && fabsf(P.pos.x - p.p.x) < 12) event("SPOTTED THE FAKE", 150, C_CYAN); } break;
        case PR_GIANT: { p.r = tmin(2.9f, p.r + 0.16f * dt * (p.v.y == 0 ? 1.0f : 0.0f)); if (p.p.y > h + 0.05f || p.v.y > 0) { p.v.y -= GRAV * dt; p.p = p.p + p.v * dt; if (p.p.y <= groundH(p.p.x, p.p.z)) { p.v = V(p.v.x * 0.3f, 0, tmax(12.0f, len(flatv(P.vel)) - 9)); snowPuff(p.p, V(0, 3, 0), 60, 7, 0.6f); g_shake = tmax(g_shake, 0.5f); sfxAt(S_LAND, p.p, 1.3f, 40, 0.4f); } }
            else { p.v.y = 0; p.v.x += clampf(clampf(P.pos.x - p.p.x, -4, 4) + (pathX(p.p.z + 5) - pathX(p.p.z)) / 5 * p.v.z - p.v.x, -5 * dt, 5 * dt); p.p = p.p + p.v * dt; p.a += dt * len(p.v) / p.r; if (rnd() < 0.7f) snowPuff(p.p, p.v * 0.4f + V(0, 2, 0), 1, 2, 0.4f); } if (p.v.y == 0) p.p.y = groundH(p.p.x, p.p.z);
            for (auto& e : EN) if (e.alive && !offGround(e.type) && e.hitT <= 0 && len(e.pos + V(0, 0.8f, 0) - propMid(p)) < p.r + 0.5f && p.v.y == 0) { if (killEnemy(e, norm(p.v + V(0, 0.1f, 0)) + V(0, 0.4f, 0), false, 9, 1.2f)) event("ROLLED UP", 160, C_WHITE); else e.hitT = 1; }
            if (live && !p.hit && dd < p.r + 0.55f) { p.hit = true; foeHit(22, "ROLLED OVER", 1.1f, p.v); snowPuff(pc, P.vel * 0.7f, 40, 4, 0.4f); } if (!p.hit && P.pos.z > p.p.z + p.r + 0.5f) { p.hit = true; if (live && len(flatv(d)) < p.r + 3) event("PAST THE BIG ONE", 200, C_CYAN); } break; }
        case PR_CHUNK: { p.v.y -= GRAV * dt; const vec3 w = flatv(P.vel) + norm(flatv(P.pos - p.p) + V(1e-4f, 0, 0)) * 9.0f; p.v.x += clampf(w.x - p.v.x, -16 * dt, 16 * dt); p.v.z += clampf(w.z - p.v.z, -16 * dt, 16 * dt); p.p = p.p + p.v * dt; p.a += dt * 9; const float h2 = groundH(p.p.x, p.p.z); if (p.p.y < h2) { p.p.y = h2; p.v.y = dd < 7 ? 5.5f : 2.6f; if (rnd() < 0.5f) sfxAt(S_ICE, p.p, 0.25f, 10, 1.8f); }
            if (live && dd < 0.95f && p.t > 0.7f) { foeHit(6, "CHUNKED", 0.25f, d, 1); iceBits(p.p, P.vel * 0.7f, 8, 0.8f, V(0.6f, 0.84f, 0.96f)); gone = true; } break; }
        case PR_HOLE: if (live && !p.hit && P.ground && !P.grind && len(flatv(d)) < p.r * 0.8f) { p.hit = true; foeHit(13, "DOWN A WORM HOLE", 0.8f, V(0, 0, 1)); if (!P.dead) { P.vel.y = 7; P.pos.y += 0.1f; P.ground = false; P.airT = 0; P.flip = 0; P.grabT = 0; } } else if (!p.hit && P.pos.z > p.p.z + p.r) { p.hit = true; if (live && fabsf(P.pos.x - p.p.x) < p.r && above > 0.3f) event("HOLE JUMPED", 150, C_CYAN); } break;
        case PR_COAL: if (rnd() < 0.7f) part(p.p + V(rnd(-.7f, .7f), 0.1f, rnd(-.7f, .7f)), V(0, rnd(1.5f, 3), 0), rnd(0.3f, 0.6f), rnd(0.15f, 0.35f), V(1.6f, rnd(0.5f, 0.9f), 0.15f), 5); if (live && !p.hit && above < 0.8f && len(flatv(d)) < p.r) { p.hit = true; foeHit(8, "HOT COAL", 0.3f, d, 1); } break;
        case PR_WALL: { p.p.z += p.v.z * dt; p.p.x = pathX(p.p.z); p.p.y = groundH(p.p.x, p.p.z); for (int k = 0; k < 5; k++) { const float x = p.p.x + rnd(-p.r, p.r); part(V(x, groundH(x, p.p.z) + rnd(0, 0.8f), p.p.z), V(rnd(-1, 1), rnd(1.5f, 4), p.v.z * 0.6f), rnd(0.3f, 0.6f), rnd(0.25f, 0.5f), V(0.95f, 0.97f, 1), 1); }
            if (!p.hit && P.pos.z >= p.p.z - 0.4f) { p.hit = true; if (live && fabsf(P.pos.x - p.p.x) < p.r) { if (!jumpedIt()) foeHit(15, "SNOWPLOWED", 0.8f, V(0, 0, -1)); else event("CLEARED THE SNOW", 200, C_CYAN); } } break; }
        case PR_ICE: if (live && P.ground && len(flatv(d)) < p.r) P.slideT = tmax(P.slideT, 0.12f); break; }
        if (gone) PROPS.erase(PROPS.begin() + i); else i++;
    }
    for (size_t i = 0; i < LATER.size(); i++) { const Later l = LATER[i]; blastAt(l.p, l.R, l.dmg, l.cause, l.name, l.why); } LATER.clear();
}

// ---------------------------------------------------------------- one at a time
static bool foeBossStep(Enemy& e, float dt);   // foeboss.h
static void foeLie(Enemy& e, bool down, float dt) { e.lie += ((down ? 1.0f : 0.0f) - e.lie) * tmin(1.0f, dt * 6); if (e.lie < 0.005f) e.lie = 0; }
static void foeStep(Enemy& e, float dt) {
    if (isBoss(e.type)) { foeBossStep(e, dt); return; }
    const bool war = g_foeWar, live = foeLive() && !g_attract; const vec3 to = P.pos - e.pos; const float dP = len(flatv(to)), ps = len(flatv(P.vel)), gap = e.pos.z - P.pos.z, sw = sinf(e.wob * 0.6f + (float)(e.id % 7)), keep = war ? 1.0f : 1.5f; const float cap = tmin(58.0f, ps + T_ENCATCH) * T_ENSPEED; e.ta += dt;
    const bool leave = e.anim > (war ? 85.0f : 50.0f) && !e.mode; float lat = e.lat * keep + 3.5f * sw, fw = e.fwd + 5 * sinf(e.wob * 0.37f + (float)(e.id % 5)); if (leave) fw = -260;
    auto glide = [&](int fl = 0) { return foeMove(e, dt, packTo(e, lane(lat, fw)), cap, 1, fl); };
    switch (e.type) {
    // ---- the Christmas crew
    case F_ELF: { if (!glide()) return;
        if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { e.an.fol = 0.35f; e.throwT = rnd(3.2f, 5.5f); const float fuse = rnd(1.9f, 2.4f); const vec3 from = e.pos + V(0, 1.7f, 0); vec3 at = P.pos + flatv(P.vel) * fuse * 0.96f; at.x += rnd(-3, 3); at.y = groundH(at.x, at.z); Prop& p = addProp(PR_PRESENT, from, (at - from) * (1 / 1.1f) + V(0, 0.5f * GRAV * 1.1f, 0), 0.3f, fuse, e.id); p.n = rand() % 4; sfxAt(S_THROW, from, 0.6f, 14, 1.4f); } }
        else if (war && e.burnT <= 0) { e.throwT -= dt * DF.throwR * g_foeRate * 0.8f; if (e.throwT <= 0 && dP < 70) e.windT = 0.45f; } break; }
    case F_GINGER: if (!glide()) return; foeThrows(e, dt, 2.4f, 4.2f, 2, 0.2f, 0, 3, T_BALLDMG * 0.7f); break;
    case F_DEER: case F_GOAT: {
        if (e.type == F_GOAT && e.st == 0) {   // up on its rock until you come by
            e.vel = V(0, 0, 0); foeFace(e, yawTo(e.pos, P.pos), 3, dt); if (war && gap > 0 && gap < tmax(9.0f, ps * 0.62f) && live) { e.st = 1; const float T = 0.6f; const vec3 at = P.pos + P.vel * T; e.vel = flatv(at - e.pos) * (1 / T); e.air = true; e.vy = (at.y - e.pos.y) / T + 0.5f * GRAV * T; e.minD = 1e9f; sfxAt(S_GROWL, e.pos, 0.8f, 25, 2.1f); } else if (gap < -3) e.st = 3; break; }
        if (e.type == F_GOAT && e.st == 1) { e.vy -= GRAV * dt; e.pos.x += e.vel.x * dt; e.pos.z += e.vel.z * dt; e.pos.y += e.vy * dt; e.vel.y = e.vy; foeFace(e, atan2f(e.vel.x, e.vel.z), 9, dt); const float d3 = len(to + V(0, 0.2f, 0));
            if (d3 < 1.5f && foeHit(9, "BUTTED BY A GOAT", 0.4f, to)) { const vec3 side = norm(flatv(e.vel - P.vel) + g_pr * (to.x > 0 ? 0.3f : -0.3f)); P.vel = P.vel + side * 11.0f; P.slideT = 0.4f; e.st = 3; } if (e.pos.y <= groundH(e.pos.x, e.pos.z)) { e.pos.y = groundH(e.pos.x, e.pos.z); e.air = false; e.dhdt = 0; snowPuff(e.pos, V(0, 1, 0), 12, 2); if (e.st == 1 && dP < 6 && live) event("GOAT DODGED", 150, C_CYAN); e.st = 3; e.anim = 40; } break; }
        if (e.type == F_GOAT) { lat = e.lat < 0 ? -9.0f : 9.0f; fw = e.anim > 60 ? -260.0f : 12.0f; }
        if (e.mode) { foeRam(e, dt, 1.5f, e.type == F_DEER ? 16.0f : 10.0f, e.type == F_DEER ? "GORED BY A REINDEER" : "BUTTED BY A GOAT", "DODGED", 150, 0.8f); if (e.mode == 2 && e.cur == 0 && dP < 9 && !e.air) { e.cur = 1; e.air = true; e.vy = e.dhdt + 3.8f; e.pos.y += 0.05f; } }
        else if (foeWants(e, dt, 6, 48, 0.7f)) sfxAt(S_GROWL, e.pos + V(0, 1, 0), 0.8f, 22, 1.8f);
        if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.9f) : packTo(e, lane(lat, fw)), e.mode == 2 ? ps + T_RAMSPD : cap, e.mode == 2 ? 2.4f : 1.2f)) return; break; }
    // ---- on skis
    case F_PATROL: {   // brings the last one back, unless you stop them
        if (e.st == 0 && war && g_deadMan.type >= 0 && g_playT - g_deadMan.t < 6 && e.throwT < 1 && len(e.pos - P.pos) < 90) { e.st = 1; e.tb = 2.6f * DF.tell; e.cur = g_deadMan.type; g_deadMan.type = -1; if (!g_attract) popup("SKI PATROL IS REVIVING HIM", C_FOE, 1); }
        if (e.st == 1) { fw = 16; e.tb -= dt; e.windT = 0; if (fmodf(e.tb, 0.4f) < dt) sfxAt(S_BELL, e.pos + V(0, 1, 0), 0.5f, 25, 2.0f); if (rnd() < 0.4f) part(e.pos + V(rnd(-.6f, .6f), 1.2f, -1), e.vel + V(0, 1.5f, 0), 0.4f, 0.05f, V(1.8f, 0.3f, 0.3f), 3); if (e.tb <= 0) { e.st = 0; e.throwT = rnd(5, 7); callIn(e.cur, e.pos - g_pf * 2.0f + g_pr * (e.lat < 0 ? 2.0f : -2.0f), 0, 0); for (int i = 0; i < 24; i++) part(e.pos + V(0, 1, 0) - g_pf * 2, e.vel + rndSphere() * 4, 0.6f, 0.06f, V(0.5f, 1.8f, 0.6f), 3); if (!g_attract) popup("HE'S BACK", C_RED, 1); } } else if (war) e.throwT -= dt;
        if (!glide(MV_SAFE)) return; break; }
    case F_TANDEM: { Enemy* o = foeById(e.link);
        if (!o && e.st < 2) { e.st = 2; e.tb = 6; if (!g_attract && dP < 90) popup("HE'S LOST HIS OTHER HALF", C_FOE, 1); }
        if (e.st == 1) { const vec3 F = V(sinf(o->heading), 0, cosf(o->heading)); e.pos = o->pos - F * 0.72f; e.pos.y = o->air ? o->pos.y : groundH(e.pos.x, e.pos.z); e.vel = o->vel; e.heading = o->heading; e.lean = o->lean; e.air = o->air; e.vy = o->vy; foeThrows(e, dt, 2.2f, 3.8f, 1, 0.2f, 0, 0, 0); break; }
        if (e.st == 2) { e.tb -= dt; e.windT = 0; e.flinch = tmax(e.flinch, 0.35f); lat = 15 * sinf(e.wob * 3.2f); fw = 8; if (e.tb < 0) fw = -260; if (!foeMove(e, dt, packTo(e, lane(lat, fw), 1.6f, 34), cap + 6, 2.2f, MV_NOSEP)) return; break; }
        if (!glide()) return; foeThrows(e, dt, 2.2f, 3.8f, 1, 0.2f, 0, 0, 0); break; }
    case F_SHIELD: { const float want = yawTo(e.pos, P.pos); if (e.told == false) { e.told = true; e.ta = want; } e.ta -= dt; e.ta += clampf(wrapAngle(want - e.ta), -1.5f * dt, 1.5f * dt);   // the door turns to face you, but not quickly
        if (e.mode) foeRam(e, dt, 1.6f, 15, "DOOR IN THE FACE", "DODGED THE DOOR", 180, 0.9f); else if ((e.atk & 1) && foeWants(e, dt, 6, 42, 0.8f)) { e.atk++; sfxAt(S_SWING, e.pos, 0.8f, 18, 0.5f); }
        if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, lane(lat * 0.7f, fw)), e.mode == 2 ? ps + T_RAMSPD : cap, e.mode == 2 ? 2.2f : 1.0f, MV_NOHEAD)) return; { const float vy = len(flatv(e.vel)) > 1 ? atan2f(e.vel.x, e.vel.z) : e.heading, off = fabsf(wrapAngle(e.ta - vy)); if (off > 1.95f) e.st = 1; else if (off < 1.2f) e.st = 0; foeFace(e, vy + (e.st ? PI : 0.0f), 5, dt); }   // skis backwards rather than wring his own neck
            if (!e.mode && !(e.atk & 1)) { const float t0 = e.throwT; foeThrows(e, dt, 2.2f, 3.6f, 1, 0.2f, 0, 0, 0); if (e.throwT > t0) e.atk++; } break; }
    case F_TEACH: lat = 11 * sinf(e.wob * 0.8f); fw = 20; if (leave) fw = -260; if (!glide(MV_SAFE)) return; foeThrows(e, dt, 2.4f, 4.0f, 1, 0.2f, 0, 0, 0); break;
    case F_PUPIL: { Enemy* o = foeById(e.link); if (!o) { if (!e.st) { e.st = 1; e.tb = rnd(4, 7); e.lat = rnd(-16, 16); e.windT = 0; } e.tb -= dt; lat = e.lat + 9 * sinf(e.wob * (2.5f + (e.id % 3))); fw = e.tb < 0 ? -260.0f : (float)(int)(e.id % 9) * 3; e.flinch = tmax(e.flinch, 0.3f); if (!foeMove(e, dt, packTo(e, lane(lat, fw), 1.2f), cap, 1.5f)) return; break; }
        const float k = 2.7f * (e.cur + 1); const vec3 F = V(sinf(o->heading), 0, cosf(o->heading)), R = V(F.z, 0, -F.x); if (!foeMove(e, dt, flatv(o->vel) + flatv(o->pos - F * k + R * (1.6f * sinf(e.wob * 1.5f - e.cur * 0.7f)) - e.pos) * 2.0f, cap + 8, 2.5f, MV_NOSEP | MV_SAFE)) return; foeThrows(e, dt, 5, 9, 1, 0.2f, 0, 0, T_BALLDMG * 0.6f); break; }
    case F_BIATH: {   // beside you, then down on his front: five, quick and straight
        if (e.st == 0) { fw = leave ? -260.0f : war ? 46.0f : 20.0f; if (!glide()) return; foeLie(e, false, dt); if (war) e.throwT -= dt * DF.throwR * g_foeRate; if (e.throwT <= 0 && gap > 30 && gap < 95 && !e.air && live) { e.st = 1; e.tb = 0.9f * DF.tell; e.volley = 5; if (!g_attract) popup("GET MOVING, HE'S TAKING AIM", C_FOE, 1); } break; }
        foeLie(e, true, dt); if (!foeMove(e, dt, V(0, 0, 0), 60, 2.6f, MV_NOSEP | MV_NOHEAD | MV_SAFE)) return; foeFace(e, yawTo(e.pos, P.pos), 6, dt); e.tb -= dt; e.mode = 0;
        if (e.tb <= 0 && gap > 2 && live) { foeShot(e, 0, 1, 1, T_SNIPDMG * 0.42f); BALLS.back().p = e.pos + V(0, 0.5f, 0) + norm(to) * 0.9f; e.tb = 0.26f; if (--e.volley <= 0) { e.st = 0; e.throwT = rnd(5, 8); } } if (gap < 2) { e.st = 0; e.throwT = rnd(4, 7); } break; }
    case F_GUNSLED: { int tow = 0; for (auto& o : EN) tow += o.alive && o.type == F_TOWER && o.link == e.id; if (!tow && e.st == 0) { e.st = 1; e.tb = 2.4f; e.windT = 0; if (!g_attract) event("RUNAWAY GUN", 300, C_CYAN, 2); }
        if (e.st == 1) { e.tb -= dt; e.rol += dt * 0.35f; if (!foeMove(e, dt, flatv(e.vel) + g_pr * (e.lat < 0 ? -9.0f : 9.0f), 60, 0.8f, MV_NOSEP | MV_SMASH | MV_NOHEAD)) return; e.heading += dt * 2.4f; if (e.tb <= 0) { e.hp = 0; killEnemy(e, V(0, 1, 0), false, 1, 1.2f); return; } break; }
        lat = e.lat * 0.8f + 3 * sw; fw = leave ? -260.0f : 26.0f; if (!foeMove(e, dt, packTo(e, lane(lat, fw)), cap, 1, MV_SMASH)) return; foeThrows(e, dt, 2.4f, 3.6f, 14, 0.085f, 0, 0, T_BALLDMG * 0.5f, 0.30f); break; }
    case F_TOWER: { Enemy* o = foeById(e.link); if (!o || o->st) { e.type = E_SKIER; break; } const vec3 F = V(sinf(o->heading), 0, cosf(o->heading)), R = V(F.z, 0, -F.x); if (!foeMove(e, dt, flatv(o->vel) + flatv(o->pos + F * 4.6f + R * (e.cur ? 1.1f : -1.1f) - e.pos) * 3.0f, cap + 12, 3, MV_NOSEP | MV_SAFE)) return; break; }
    case F_ROPER: { Enemy* o = foeById(e.link); if (!o) { if (!e.st) { e.st = 1; e.throwT = 1.5f; } if (!glide()) return; foeThrows(e, dt, 2.2f, 3.8f, 1, 0.2f, 0, 0, 0); break; }
        // the two of them hold it across your line and let you come to them, then go round again
        const float s = e.cur ? 1.0f : -1.0f; if (war) e.tb -= dt; const bool set = war && e.tb < 0; fw = leave ? -260.0f : set ? tmax(-14.0f, 30 + e.tb * 9) : 38.0f; const float mid = set ? clampf(P.pos.x - pathX(P.pos.z), -8, 8) : 0; vec3 at = P.pos + g_pf * fw; at.x = clampf(mid + s * 4.6f, -14, 14) + pathX(at.z);
        if (set && e.tb < -4.8f) e.tb = rnd(3, 5); if (!foeMove(e, dt, packTo(e, at, 1.6f), cap + 6, 2.0f, MV_NOSEP | MV_SAFE)) return;
        if (e.cur == 0 && e.st == 0) { const float side0 = dot(P.pos - e.pos, g_pf), side1 = dot(P.pos - o->pos, g_pf); const bool was = e.lg[0] > 0; e.lg[0] = side0 + side1 > 0 ? 1.0f : 0.0f; if (e.lg[0] > 0 && !was && e.lg[1] > 0 && live) { const float k = clampf((P.pos.x - e.pos.x) / tmax(0.5f, o->pos.x - e.pos.x), -1, 2); if (k > 0 && k < 1) { if (P.pos.y < lerpf(e.pos.y, o->pos.y, k) + 0.85f && g_playT - g_jumpAt > 0.25f) foeHit(14, "CLOTHESLINED", 1.0f, g_pf * -1.0f); else event("OVER THE ROPE", 350, C_CYAN, 2); } } e.lg[1] = 1; } break; }
    case F_JUMPER: if (e.st == 0) { e.air = true; e.vy -= GRAV * 0.42f * dt; vec3 want = flatv(P.vel) * 1.04f; const vec3 at = P.pos + g_pf * 6.0f; want.x += clampf((at.x - e.pos.x) * 0.8f, -14, 14); want.z += clampf((at.z - e.pos.z) * 0.6f, -10, 16); e.vel.x += clampf(want.x - e.vel.x, -18 * dt, 18 * dt); e.vel.z += clampf(want.z - e.vel.z, -18 * dt, 18 * dt); e.vel.y = e.vy; e.pos = e.pos + e.vel * dt; foeFace(e, atan2f(e.vel.x, e.vel.z), 5, dt); const float h = groundH(e.pos.x, e.pos.z);
            if (war && dP < 14 && (e.throwT -= dt) <= 0 && e.volley < 5) { e.volley++; e.throwT = 0.28f; foeShot(e, rnd(-1.5f, 1.5f), 0, 0, T_BALLDMG * 0.8f); BALLS.back().v = e.vel * 0.96f + V(rnd(-1, 1), -4, rnd(-1, 1)); BALLS.back().p = e.pos; }
            if (e.pos.y < h + 0.4f || caveIn(e.pos.z, 4)) { e.pos.y = tmax(e.pos.y, h); e.type = E_SKIER; e.dhdt = e.vy; e.hp = e.maxHp = T_ENHP; snowPuff(e.pos, e.vel * 0.3f, 20, 3); } } break;
    case F_GLIDER: { if (e.st == 1) { e.vel = e.vel * (1 - 0.4f * dt); e.vel.y -= GRAV * 0.8f * dt; e.pos = e.pos + e.vel * dt; e.heading += dt * 7; e.pit = 0.5f; if (e.pos.y < groundH(e.pos.x, e.pos.z)) { e.pos.y = groundH(e.pos.x, e.pos.z); killEnemy(e, V(0, 1, 0), false, 1, 1.3f); return; } break; }
        const float a = e.wob * 0.55f * (e.lat < 0 ? -1.0f : 1.0f); vec3 at = P.pos + g_pf * (17 + 13 * cosf(a)) + g_pr * (15 * sinf(a)); if (leave) at = at + V(0, 60, -120); at.y = skyH(at.x, at.z) + (leave ? 70.0f : 9.5f); foeFly(e, dt, at, 0.8f, 26, 22); if (caveIn(P.pos.z, 6)) { e.windT = 0; break; } foeThrows(e, dt, 2.0f, 3.4f, 3, 0.25f, 0, 4, T_BALLDMG, 1.6f, 70); break; }
    case F_LIFTER: { e.pos.z -= 2.4f * dt; e.pos.x = liftX(e.pos.z); const float zk = floorf(e.pos.z / PYL) * PYL, k = (e.pos.z - zk) / PYL; e.pos.x -= e.lat; e.pos.y = lerpf(groundH(liftX(zk), zk), groundH(liftX(zk + PYL), zk + PYL), k) + PYLH - 2.75f; e.pos.y = tmax(e.pos.y, groundH(e.pos.x, e.pos.z) + 4); e.vel = V(0, 0, -2.4f); foeFace(e, yawTo(e.pos, P.pos), 2, dt); e.rol = 0.05f * sinf(e.wob * 1.7f); foeThrows(e, dt, 0.9f, 1.8f, 3 - ((e.st & 1) + (e.st >> 1 & 1) + (e.st >> 2 & 1)), 0.22f, 0, 0, 0, 2.0f, 110); break; }
    case F_EAGLE: {
        if (e.st == 0) { e.tb += dt; vec3 at = P.pos + g_pf * 20.0f + g_pr * (14 * sinf(e.wob * 0.7f)); at.y = skyH(at.x, at.z) + 11; foeFly(e, dt, at, 0.8f, 26, 24); if (!war) break; if (leave) { e.st = 3; break; } if (e.tb > 1.6f) { float bd = 60; for (auto& o : EN) if (o.alive && !isFoe(o.type) && !tough(o.type) && !isRare(o.type) && o.type != E_RIVAL && !standsBy(o.type) && !o.held && !o.elite) { const float q = len(o.pos - e.pos); if (q < bd) { bd = q; e.link = o.id; e.st = 1; } } if (e.st == 1) { e.ta = 0; sfxAt(S_GROWL, e.pos, 1.0f, 40, 2.6f); } else if (e.tb > 7) { e.st = 4; e.ta = 0; sfxAt(S_GROWL, e.pos, 1.0f, 40, 2.6f); } } break; }
        if (e.st == 1) { Enemy* o = foeById(e.link); if (!o || e.ta > 6) { e.st = 0; e.tb = 0; break; } foeFly(e, dt, o->pos + V(0, 2.0f, 0) + o->vel * 0.1f, 3.0f, 34, 60); if (len(o->pos + V(0, 2, 0) - e.pos) < 1.4f) { o->held = e.id; e.st = 2; e.ta = 0; sfxAt(S_PUFF, e.pos, 0.8f, 25, 1.2f); } break; }
        if (e.st == 2) { vec3 at = P.pos + g_pf * 7.0f; at.y = skyH(at.x, at.z) + 10; foeFly(e, dt, at, 1.6f, 30, 40); if ((dP < 9 && e.ta > 1) || e.ta > 7) { if (Enemy* o = foeById(e.link)) { const float T = sqrtf(tmax(0.4f, 2 * (e.pos.y - P.pos.y - 2) / (GRAV * 0.9f))); const vec3 v = (P.pos + P.vel * T - o->pos) * (1 / T); o->vel = V(v.x, 0, v.z); if (!g_attract) popup("INCOMING", C_RED, 1); } e.st = 0; e.tb = -4; } break; }
        if (e.st == 4) { foeFly(e, dt, P.pos + V(0, 1.4f, 0) + P.vel * 0.15f, 2.6f, 30, 46); if (len(P.pos + V(0, 1.2f, 0) - e.pos) < 1.3f) { foeHit(11, "CLAWED BY AN EAGLE", 0.4f, to, 1); e.st = 0; e.tb = -3; } else if (e.ta > 4) { e.st = 0; e.tb = -2; } break; }
        foeFly(e, dt, P.pos + V(0, 90, -160), 0.5f, 40, 20); break; }
    // ---- creatures
    case F_MOLE: {
        if (e.st == 0) { vec3 at = P.pos + flatv(P.vel) * 0.95f + g_pf * 5.0f; foeMove(e, dt, packTo(e, at, 1.4f, 30), 62, 2.4f, MV_NOTREE | MV_NOSEP); if (rnd() < 0.8f) snowPuff(e.pos + V(rnd(-.4f, .4f), 0.2f, 0), e.vel * 0.3f + V(0, 2.5f, 0), 1, 1.5f, 0.3f); if (e.anim > 60) { e.alive = false; return; } if (war && e.ta > 3.2f * DF.tell && dP < 45 && gap > 6 && live) { e.st = 1; e.ta = 0; e.spot = e.pos; sfxAt(S_RUMBLE, e.pos, 0.7f, 20, 1.6f); } break; }
        if (e.st == 1) { e.vel = V(0, 0, 0); e.pos = e.spot + V(rnd(-.05f, .05f), 0, rnd(-.05f, .05f)); e.pos.y = groundH(e.pos.x, e.pos.z); if (rnd() < 0.6f) part(e.pos + rndSphere() * 0.6f, V(0, rnd(2, 5), 0), 0.4f, 0.2f, V(0.95f, 0.97f, 1), 1); if (gap < ps * 0.10f + 1.6f || e.ta > 4) { e.st = 2; e.ta = 0; e.air = true; e.vy = 9; snowPuff(e.pos, V(0, 6, 0), 50, 5, 0.5f); sfxAt(S_GROWL, e.pos, 1.0f, 25, 1.9f); if (dP < 2.0f && P.pos.y < e.pos.y + 1.6f) { if (foeHit(15, "MOLED", 0.8f, V(0, 1, 0)) && !P.dead) { P.vel.y = tmax(P.vel.y, 6.0f); P.ground = false; P.airT = 0; P.flip = 0; P.pos.y += 0.05f; } } else if (dP < 6 && live) event("MOLE MISSED", 150, C_CYAN); } break; }
        e.vy -= GRAV * dt; e.pos.y += e.vy * dt; e.pos = e.pos + flatv(P.vel) * (0.55f * dt); foeFace(e, yawTo(e.pos, P.pos), 6, dt); { const float h = groundH(e.pos.x, e.pos.z); if (e.pos.y < h) { e.pos.y = h; if (e.ta > 1.6f) { e.st = 0; e.ta = rnd(-1, 0.5f); e.air = false; e.vel = flatv(P.vel) * 0.6f; snowPuff(e.pos, V(0, 3, 0), 26, 4, 0.4f); } else e.vy = 3; } } break; }
    case F_SNOWMAN: { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); if (e.st == 0) { if (war && gap > 3 && gap < 20 + ps * 0.5f && dP < 60 && live) { e.st = 1; e.ta = 0; sfxAt(S_GROWL, e.pos + V(0, 1, 0), 0.9f, 25, 0.7f); } } else foeFace(e, yawTo(e.pos, P.pos), 9, dt);
        if (e.st == 1 && e.ta > 0.55f * DF.tell) { e.st = 2; const vec3 from = e.pos + V(0, 1.75f, 0); const float T = clampf(dP / (ps + 14), 0.45f, 1.3f); const vec3 at = P.pos + V(0, 0.8f, 0) + P.vel * T; Prop& p = addProp(PR_HEAD, from, (at - from) * (1 / T) + V(0, 0.5f * GRAV * T, 0), 0.3f, 3.5f, e.id); p.a = 0; snowPuff(from, V(0, 2, 0), 16, 2); sfxAt(S_THROW, from, 0.8f, 18, 0.7f); } break; }
    case F_GOLEM: { if (e.mode) foeRam(e, dt, 2.2f, 24, "GOLEM SMASH", "DODGED THE GOLEM", 300, 1.1f); else if (foeWants(e, dt, 7, 40, 0.9f)) sfxAt(S_GROWL, e.pos, 1.1f, 35, 0.45f); lat = e.lat * 0.6f + 4 * sw; fw = leave ? -260.0f : 20.0f; if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.7f) : packTo(e, lane(lat, fw)), e.mode == 2 ? ps + 18 : cap + 4, 1.4f, MV_SMASH)) return; break; }
    case F_CLIMBER: {
        if (e.st == 0) { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); foeFace(e, yawTo(e.pos, P.pos), 2, dt); if (war && gap > 1 && gap < tmax(10.0f, ps * 0.75f) && dP < 34 && live) { e.st = 1; e.ta = 0; iceBits(e.pos + V(0, 1, 0), V(0, 0, 0), 16, 1.1f, V(0.70f, 0.90f, 1.0f)); sfxAt(S_ICE, e.pos, 1.0f, 20, 0.9f); e.vel = flatv(P.vel) * 0.45f; } break; }
        if (e.st == 1) { if (!foeMove(e, dt, flatv(P.vel) * 0.86f + norm(flatv(to) + V(1e-4f, 0, 0)) * 8.0f, ps + 9, 3.5f, MV_NOSEP)) return; if (dP < 1.7f && fabsf(to.y) < 1.2f && live) { e.st = 2; e.ta = 0; e.tb = rnd(-0.5f, 0.5f); popup("HE'S GOT YOUR SKIS", C_RED, 1); sfxAt(S_CHOP, P.pos, 0.8f, 10, 0.8f); } else if (e.ta > 5) { e.st = 3; } break; }
        if (e.st == 2) { foeLie(e, true, dt); vec3 at = P.pos - V(sinf(P.heading), 0, cosf(P.heading)) * 1.25f + g_pr * e.tb; at.y = tmax(groundH(at.x, at.z), P.pos.y - 0.1f); e.pos = at; e.vel = P.vel; e.heading = P.heading; e.air = false; g_clings++; if (rnd() < 0.5f) snowPuff(at, P.vel * 0.3f, 1, 2, 0.3f); if (!live || P.pos.y - groundH(P.pos.x, P.pos.z) > 0.7f || P.stomp || e.ta > 6) { e.st = 3; e.air = true; e.vy = 4; e.vel = P.vel * 0.7f; if (live) event("SHAKEN OFF", 150, C_CYAN); } break; }
        foeLie(e, false, dt); if (!foeMove(e, dt, flatv(e.vel) * 0.5f, 20, 0.6f, MV_NOSEP)) return; break; }
    case F_BEAR: {
        if (e.st == 0) { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); if (dP < 55 && (g_warT < 0.15f || dP < 5) && !g_attract) { e.st = 1; e.ta = 0; sfxAt(S_GROWL, e.pos, 1.4f, 60, 0.5f); popup("YOU WOKE THE BEAR", C_RED, 2); snowPuff(e.pos, V(0, 3, 0), 50, 5, 0.5f); } break; }
        Enemy* prey = 0; float bd = dP * 0.8f; for (auto& o : EN) if (o.alive && &o != &e && !tough(o.type) && !offGround(o.type) && o.type != E_RIVAL && !o.held) { const float q = len(o.pos - e.pos); if (q < bd && q < 26) { bd = q; prey = &o; } }   // whoever's nearest. He's not on anybody's side
        if (prey && e.mode == 0) { if (!foeMove(e, dt, flatv(prey->vel) + norm(flatv(prey->pos - e.pos) + V(1e-4f, 0, 0)) * 15.0f, 60, 2.2f, MV_SMASH | MV_NOSEP)) return; if (bd < 2.0f) { prey->armor = 0; prey->hitT = 0; e.an.fol = 0.35f; if (killEnemy(*prey, norm(flatv(prey->pos - e.pos) + V(0, 0.6f, 0)), false, 9, 1.4f) && dP < 90 && !g_attract) event("BEAR FOOD", 120, C_CYAN); sfxAt(S_FLESH, e.pos, 1.0f, 25, 0.7f); } break; }
        if (e.mode) foeRam(e, dt, 2.1f, 24, "MAULED BY A BEAR", "DODGED THE BEAR", 300, 1.1f); else if (foeWants(e, dt, 5, 45, 0.6f)) sfxAt(S_GROWL, e.pos, 1.2f, 40, 0.55f); if (e.anim > 70 && !e.mode) fw = -260; else fw = 9; if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, lane(e.lat * 0.5f, fw)), e.mode == 2 ? ps + 18 : cap + 4, 1.7f, MV_SMASH)) return; break; }
    case F_CANNON: {   // nobody's driving. The white it throws hides everything
        lat = 7 * sinf(e.wob * 0.7f); const float want = tmax(11.0f, ps - 6 - 2 * sinf(e.wob)); const vec3 at = laneAt(e.pos.z + 12, lat); if (!foeMove(e, dt, norm(flatv(at - e.pos)) * want, 46, 1.2f, MV_SMASH | MV_NOSEP | MV_NOHEAD)) return; foeFace(e, yawTo(e.pos, P.pos) + 0.9f * sinf(e.wob * 1.3f), 1.8f, dt); const vec3 F = V(sinf(e.heading), 0, cosf(e.heading)); const vec3 muz = e.pos + V(0, 2.0f, 0) + F * 1.5f;
        for (int i = 0; i < 2; i++) part(muz + rndSphere() * 0.3f, e.vel + F * rnd(16, 26) + rndSphere() * 3 + V(0, 3, 0), rnd(0.5f, 0.9f), rnd(0.3f, 0.7f), V(0.95f, 0.97f, 1), 1); if (dP < 24 && dot(norm(to), F) > 0.72f && live) g_foeFog = 1; if (dP < 1.9f && P.pos.y < e.pos.y + 1.8f && e.hitT <= 0 && live) { e.hitT = 1.5f; foeHit(17, "HIT A SNOW CANNON", 0.9f, e.pos - P.pos); } if (gap < -25) e.alive = false; if (e.sndT <= 0) { e.sndT = 0.15f; sfxAt(S_ROTOR, e.pos, 0.6f, 16, 1.7f); } break; }
    // ---- more on skis
    case F_MIRROR: { const Past* q = 0; for (int i = 1; i < 250 && i <= g_pastN; i++) { const Past& p = PAST[(g_pastN - i) & 255]; if (p.t <= g_playT - 1.05f) { q = &p; break; } } if (!q) break; const vec3 was = e.pos; const float s = e.lat < 0 ? -3.2f : 3.2f; vec3 at = q->p + V(cosf(q->h), 0, -sinf(q->h)) * s; const float h = groundH(at.x, at.z); at.y = q->air ? tmax(h, q->p.y) : h; const float k = tmin(1.0f, dt * 9 * tmin(1.0f, e.anim * 0.5f)); e.pos = mix(e.pos, at, k); e.air = q->air; if (!e.air) e.pos.y = groundH(e.pos.x, e.pos.z); e.vel = (e.pos - was) * (1 / tmax(dt, 1e-4f)); { const float v = len(e.vel); if (v > 70) e.vel = e.vel * (70 / v); } e.vy = e.vel.y; e.heading = q->h; e.lean = P.roll * -0.6f;
        if (e.cur == 0) e.cur = q->shots + 1; if (q->shots + 1 > e.cur) { e.cur = q->shots + 1; if (war && live) { foeShot(e, 0, 1, 1, T_SNIPDMG * 0.6f); } } bool dead = false; if (e.anim > 1.5f) forTrees(e.pos.x, e.pos.z, 3, [&](const Tree& t) { if (hypotf(t.x - e.pos.x, t.z - e.pos.z) < t.r + 0.45f && e.pos.y < t.y + t.h) dead = true; }); if (dead) { killEnemy(e, norm(e.vel + V(0, 0.1f, 0)), false, 2, 1.0f); return; } trackStep(e.pos, e.heading, !e.air, 0, e.trk, e.trkS, e.trkOn); if (e.anim > 60) { foeBits(e, V(0, 1, 0), 0.4f); e.alive = false; return; } break; }
    case F_BOB: { const float crew = ceilf(e.hp), k = 0.45f + 0.14f * crew; lat = 15 * sinf(e.wob * 0.9f); fw = leave ? -260.0f : 10 + 10 * cosf(e.wob * 0.45f); if (e.mode) foeRam(e, dt, 1.7f, 13 + 3 * crew, "BOBSLEIGHED", "DODGED THE BOB", 250, 1.0f); else if (fabsf(e.pos.x - pathX(e.pos.z)) > 10 && foeWants(e, dt, 7, 45, 0.5f)) sfxAt(S_ENGINE, e.pos, 0.8f, 25, 2.2f); if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, k) : packTo(e, lane(lat, fw, 21), 1.1f * k), (e.mode == 2 ? ps + T_RAMSPD * k : cap + 6) * (0.82f + 0.045f * crew), 1.5f * k + 0.4f, MV_SMASH)) return; if (e.sndT <= 0) { e.sndT = 0.2f; sfxAt(S_GRIND, e.pos, 0.35f, 12, 0.6f); } break; }
    case F_CURLER: { Enemy* o = e.st ? foeById(e.link) : 0; fw = leave ? -260.0f : e.st ? 30.0f : 38.0f; if (e.st) { lat = (o ? o->lat : e.lat) * 0.5f + (e.cur ? 1.6f : -1.6f); for (auto& p : PROPS) if (p.kind == PR_STONE && !p.n && p.owner == e.link && p.p.z > P.pos.z + 5) { const vec3 at = p.p + V((e.cur ? 1.0f : -1.0f) * 1.3f, 0, 2.2f); if (!foeMove(e, dt, p.v + flatv(at - e.pos) * 2.5f, cap + 8, 3, MV_NOSEP | MV_SAFE)) return; goto curled; } } else lat = e.lat * 0.5f; if (!glide()) return;
        if (!e.st && war && e.burnT <= 0) { if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { e.an.fol = 0.35f; e.throwT = rnd(3.5f, 5.5f); addProp(PR_STONE, e.pos - g_pf * 1.4f, V(0, 0, e.vel.z * 0.8f), 0.42f, 9, e.id); sfxAt(S_GRIND, e.pos, 0.8f, 25, 0.5f); } } else if ((e.throwT -= dt * DF.throwR * g_foeRate) <= 0 && gap > 18 && gap < 70) e.windT = 0.45f; } curled: break; }
    case F_SKATER: { const Site& s = siteOf(e.cur); const float a = e.wob * 0.9f; vec3 at = V(pathX(s.z), 0, s.z) + V(13 * sinf(a), 0, 22 * sinf(a * 0.5f) + 6); if (gap > 0 && live) at.x += clampf(P.pos.x - at.x, -5, 5); e.tb -= dt; if (e.tb <= 0) { e.st ^= 1; e.tb = e.st ? 1.7f : 1.5f; if (e.st) e.volley = 5; } const vec3 w = flatv(at - e.pos) * 1.6f; e.vel = mix(e.vel, w, tmin(1.0f, dt * 2)); e.pos.x += e.vel.x * dt; e.pos.z += e.vel.z * dt; e.pos.y = groundH(e.pos.x, e.pos.z); e.vel.y = 0; if (len(w) > 2) foeFace(e, atan2f(e.vel.x, e.vel.z), 4, dt);
        if (e.st == 1) { e.spin += dt * 22; if (rnd() < 0.7f) part(e.pos + V(0, 0.1f, 0), rndSphere() * 5 + V(0, 1, 0), 0.4f, 0.05f, V(0.8f, 0.95f, 1.1f), 4); if (war && gap > 4 && dP < 60 && e.volley > 0 && fmodf(e.tb, 0.3f) < dt) { e.volley--; foeShot(e, rnd(-2, 2), 1, 1, T_SNIPDMG * 0.35f); } if (dP < 1.6f && e.hitT <= 0) { e.hitT = 1; foeHit(12, "SPUN INTO", 0.5f, to); } } else e.spin += wrapAngle(-e.spin) * tmin(1.0f, dt * 10); if (gap < -40) e.alive = false; break; }
    case F_DRUMMER: { lat = e.lat < 0 ? -15.0f : 15.0f; fw = leave ? -260.0f : 14.0f; if (!glide(MV_SAFE)) return; if (war && dP < 50) g_drum = 1; e.tb -= dt; if (e.tb <= 0) { static const float B[8] = { 0.30f, 0.15f, 0.15f, 0.30f, 0.30f, 0.15f, 0.15f, 0.45f }; e.tb = B[e.cur++ & 7] * (war ? 1.0f : 2.0f); e.an.fol = 0.14f; sfxAt(S_LAND, e.pos + V(0, 1, 0), 1.0f, 30, (e.cur & 1) ? 0.55f : 0.8f); } break; }
    case F_THIEF: {   // the rifle is yours for good: he only wants the interesting ones
        if (e.st == 0) { const bool can = war && g_stolen < 0 && anyGun(); fw = leave || (e.anim > 45) ? -260.0f : can ? -3.0f : 12.0f; if (can) lat = e.lat * tmax(0.0f, 1 - e.anim * 0.12f); if (!foeMove(e, dt, packTo(e, lane(lat, fw), 1.2f), cap + 6, 1.6f, MV_SAFE | (can ? MV_NOSEP : 0))) return;
            if (can && dP < 2.4f && fabsf(to.y) < 1.8f && live && e.anim > 3) { int w = P.weapon != W_RIFLE && weaponOpen(P.weapon) ? P.weapon : -1; if (w < 0) for (int i = W_COUNT - 1; i > 0; i--) if (weaponOpen(i)) { w = i; break; } if (w > 0) { g_stolen = w; if (P.weapon == w) { P.weapon = W_RIFLE; P.lastWeapon = W_RIFLE; P.switchT = 0.22f; P.reloadT = P.boltT = P.zoom = 0; } e.st = 1; e.cur = w; e.ta = 0; char b[64]; snprintf(b, sizeof b, "HE'S GOT YOUR %s", WD[w].name); popup(b, C_RED, 2); g_au.ui(S_SWITCH, 0.8f, 0.7f); } } break; }
        if (g_stolen < 0) { e.st = 0; e.anim = 40; break; } fw = e.ta < 6 ? 28.0f : tmax(4.0f, 28 - (e.ta - 6) * 2.4f); lat = 11 * sinf(e.wob * 1.1f); if (!foeMove(e, dt, packTo(e, lane(lat, fw)), ps + 16, 1.6f, MV_SAFE | MV_NOSEP)) return; if (dP < 2.6f || e.ta > 16) { foeReturnGun(dP < 2.6f ? "SNATCHED IT BACK" : "HE DROPPED YOUR GUN"); if (dP < 2.6f) event("GUN BACK", 400, C_GOLD, 2); e.st = 0; e.anim = 40; } break; }
    case F_FLAG: { fw = leave ? -260.0f : 30.0f; lat = e.lat * 0.6f + 5 * sw; if (!glide(MV_SAFE)) return; if (war) { e.tb -= dt; int n = 0; for (auto& p : PROPS) n += p.kind == PR_FLAG && p.p.z > P.pos.z - 5; if (e.tb <= 0 && n < 2 && gap > 12) { e.tb = rnd(4.5f, 6.5f); e.an.fol = 0.35f; addProp(PR_FLAG, V(e.pos.x, groundH(e.pos.x, e.pos.z), e.pos.z), V(0, 0, 0), 0.4f, 30, e.id); sfxAt(S_CHOP, e.pos, 0.7f, 20, 0.8f); } } break; }
    case F_FAKER: { fw = leave || e.cur >= 5 ? 90.0f : 55.0f; lat = 6 * sinf(e.wob * 1.1f); if (!foeMove(e, dt, packTo(e, lane(lat, fw), 1.0f, 30), cap + 8, 1.5f, MV_SAFE)) return; if (e.cur < 5 && war && (e.tb -= dt) <= 0 && gap > 25 && !caveIn(e.pos.z, 15) && siteAt(e.pos.z).kind != H_BRIDGE && !siteBusy(e.pos.z, 5)) { e.tb = 0.95f; e.cur++; Prop& p = addProp(PR_GATE, V(e.pos.x, groundH(e.pos.x, e.pos.z), e.pos.z), V(0, 0, 0), 2.4f, 40, e.id); p.n = e.cur; } if (e.cur >= 5 && gap > 85) e.type = E_SKIER; break; }
    case F_SURFER: { if (HV.kind != EV_AVAL || HV.caught || HV.t > HV.dur) { e.type = E_BOARD; e.air = true; e.vy = 2; e.hp = e.maxHp = T_ENHP; break; } const float z = HV.z + 3.5f, x = pathX(z) + e.lat + 8 * sinf(e.wob * 0.9f); const vec3 was = e.pos; e.pos = V(x, groundH(x, z) + 3.4f + 0.5f * sinf(e.wob * 4), z); e.vel = e.anim < 0.1f ? V(0, 0, HV.sp) : (e.pos - was) * (1 / tmax(dt, 1e-4f)); foeFace(e, 0.5f * cosf(e.wob * 0.9f), 6, dt); e.lean = -0.35f * cosf(e.wob * 0.9f); e.air = false; foeThrows(e, dt, 1.4f, 2.6f, 2, 0.2f, 0, 0, 0, 2.0f); break; }
    case F_LUMBER: { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); foeFace(e, yawTo(e.pos, e.st == 0 && e.v2.x != 0 ? e.v2 : P.pos), 5, dt); if (e.st == 0) { e.tb -= dt; if (e.tb <= 0 && dP < 120) { e.tb = 0.55f; e.an.fol = 0.35f; if (e.v2.x != 0) { woodChips(e.v2 + V(0, 1, 0), norm(e.pos - e.v2), 5); sfxAt(S_CHOP, e.v2, 0.7f, 30, 0.9f); } }
            if (war && gap > 4 && gap < ps * 1.35f + 6 && live) { e.st = 1; if (e.v2.x != 0) { Tree best; bool got = false; forTrees(e.v2.x, e.v2.z, 2, [&](const Tree& t) { if (hypotf(t.x - e.v2.x, t.z - e.v2.z) < 0.4f) { best = t; got = true; } }); if (got) { fellTree(best, V(pathX(best.z) - best.x, 0, 0.5f), false); auto it = g_felled.find(best.id); if (it != g_felled.end()) it->second.wild = true; if (!g_attract) popup("TIMBER! LOOK OUT", C_FOE, 1); } } } } else if (gap > 2) foeThrows(e, dt, 1.6f, 2.6f, 1, 0.2f, 0, 6, T_LOBDMG); break; }
    case F_FISHER: { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); foeFace(e, yawTo(e.pos, P.pos), 6, dt); if (e.st == 0) { if (war) e.throwT -= dt * 1.5f; if (e.throwT <= 0 && gap > 4 && dP < 34 && live && P.ground) { e.st = 1; e.ta = 0; sfxAt(S_SWING, e.pos, 0.9f, 25, 1.5f); popup("HOOKED! SHOOT THE LINE", C_RED, 1); } } else { if (dP > 2.4f) P.vel = P.vel + norm(flatv(e.pos - P.pos)) * (17 * dt); if (dP < 2.4f) { foeHit(13, "REELED IN", 0.7f, to); e.st = 0; e.throwT = 9; } else if (e.ta > 3.5f || dP > 45 || !live || gap < -9) { e.st = 0; e.throwT = 4; if (live) event("OFF THE HOOK", 200, C_CYAN); } } break; }
    case F_OWNER: { e.vel = V(0, 0, 0); foeFace(e, yawTo(e.pos, P.pos), 7, dt); if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { for (int i = 0; i < 6; i++) { foeShot(e, rnd(-3.5f, 3.5f), 1, 1, T_SNIPDMG * 0.22f); BALLS.back().v = BALLS.back().v * rnd(0.9f, 1.1f) + rndSphere() * 1.5f; } sfxAt(S_RIFLE, e.pos, 1.1f, 45, 0.7f); e.throwT = 1.5f; e.volley++; } } else if (war && live && dP < 60 && (e.throwT -= dt * DF.throwR) <= 0) e.windT = 0.45f; if (gap < -45) e.alive = false; break; }
    // ---- contraptions, and things that fly
    case F_CATAPULT: { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); foeFace(e, yawTo(e.pos, P.pos), 1.6f, dt); if (e.windT > 0) { e.windT -= dt; if (e.windT <= 0) { e.an.fol = 0.5f; const float T = 1.7f, r = 0.9f; vec3 at = P.pos + flatv(P.vel) * (T + 0.9f); at.x = pathX(at.z) + clampf(P.pos.x - pathX(P.pos.z), -7, 7); at.y = groundH(at.x, at.z); const vec3 from = e.pos + V(0, 4.0f, 0); addProp(PR_GIANT, from, (at - from) * (1 / T) + V(0, 0.5f * GRAV * T, 0), r, 16, e.id); sfxAt(S_SWING, from, 1.4f, 60, 0.4f); sfxAt(S_TREE, from, 0.8f, 50, 0.7f); e.throwT = rnd(3.5f, 5); if (!g_attract) popup("BIG ONE COMING", C_FOE, 1); } } else if (war && live && gap > 25 && gap < 170 && (e.throwT -= dt * DF.throwR) <= 0) e.windT = 1.0f * DF.tell; if (dP < 2.4f && P.pos.y < e.pos.y + 2 && e.hitT <= 0) { e.hitT = 2; foeHit(16, "HIT THE CATAPULT", 1.0f, to); } break; }
    case F_BAT: { const float a = e.wob * (3 + (e.id % 4) * 0.4f) + e.id; const vec3 at = P.pos + V(0, 1.6f, 0) + (e.ta > 7 ? V(0, 30, -60) : g_pr * (3.2f * sinf(a)) + g_pf * (3 + 4 * cosf(a * 0.7f)) + V(0, 1.0f * sinf(a * 1.7f), 0)); foeFly(e, dt, at, 3, 26, 60); if (caveSolid(e.pos)) e.pos = mix(e.pos, P.pos + V(0, 2, 6), 0.1f); if (len(P.pos + V(0, 1.4f, 0) - e.pos) < 0.9f && e.hitT <= 0 && e.ta > 0.6f) { e.hitT = 2.5f; foeHit(3, "BAT BITE", 0.1f, to, 1); } if (e.ta > 11) e.alive = false; if (e.sndT <= 0) { e.sndT = rnd(0.3f, 0.9f); sfxAt(S_ICE, e.pos, 0.18f, 10, 3.4f); } break; }
    case F_OWL: { if (e.st == 0) { vec3 at = P.pos + g_pf * 24.0f + g_pr * (e.lat < 0 ? -12.0f : 12.0f); at.y = skyH(at.x, at.z) + 6; foeFly(e, dt, at, 0.9f, 26, 24); if (war && e.ta > 4 && g_lampOut <= 0 && live) { e.st = 1; e.ta = 0; } if (e.anim > 45) e.st = 2; } else if (e.st == 1) { foeFly(e, dt, P.pos + V(0, 1.9f, 0) + P.vel * 0.12f, 2.6f, 26, 44); if (len(P.pos + V(0, 1.7f, 0) - e.pos) < 1.1f && live) { g_lampOut = 11; g_white = tmax(g_white, 0.2f); foeHit(4, "LAMP KNOCKED OUT", 0.1f, to, 1); sfxAt(S_BONES, P.pos, 0.8f, 10, 1.7f); e.st = 2; } else if (e.ta > 4) { e.st = 0; e.ta = 0; } } else { foeFly(e, dt, P.pos + V(40, 45, -60), 0.6f, 40, 24); if (dP > 90) e.alive = false; } break; }
    case F_MOOSE: { e.vel = V(0, 0, 0); e.pos.y = groundH(e.pos.x, e.pos.z); const vec3 F = V(sinf(e.heading), 0, cosf(e.heading)), R = V(F.z, 0, -F.x); const float lf = dot(flatv(to), F), lr = dot(flatv(to), R); if (!e.told && P.pos.z > e.pos.z - 1 && live && fabsf(lf) < 2.0f && fabsf(lr) < 3) { e.told = true; if (P.pos.y > e.pos.y + 2.6f) event("OVER THE MOOSE", 900, C_CYAN, 3); else if (P.charging || P.tuckK > 0.5f) { event("UNDER THE MOOSE", 700, C_GOLD, 3); g_au.ui(S_STREAK, 0.4f); } else { foeHit(20, "MOOSED", 1.2f, to); sfxAt(S_FLESH, e.pos, 1.0f, 20, 0.5f); } } if (gap < -60) e.alive = false; if (e.sndT <= 0) { e.sndT = rnd(3, 6); sfxAt(S_HORN, e.pos + V(0, 2, 0), 0.4f, 25, 0.55f); } break; }
    case F_WISP: { const float a = e.wob * 0.8f + e.id * 1.3f; vec3 at; if (war) at = P.pos + g_pf * (tmax(-6.0f, 26 - e.ta * 3.2f) + 3 * cosf(a)) + g_pr * (6.5f * sinf(a * 0.7f + e.id)); else at = P.pos + g_pf * 26.0f + g_pr * (9 * sinf(a)); if (e.ta > 11) e.ta = 0; at.y = groundH(at.x, at.z) + 1.4f + 0.5f * sinf(a * 2.1f); foeFly(e, dt, at, 1.4f, 20, 30); if (len(P.pos + V(0, 1.1f, 0) - e.pos) < 1.35f && live) { g_gunIce = 2.6f; popup("GUN FROZEN", V(0.5f, 0.9f, 1.4f), 2); g_au.ui(S_ICE, 0.9f, 0.8f); foeBits(e, V(0, 1, 0), 0.5f); e.alive = false; return; } if (leave) e.alive = false; if (rnd() < 0.35f) part(e.pos + rndSphere() * 0.2f, e.vel * 0.7f + V(0, -0.5f, 0), rnd(0.4f, 0.8f), rnd(0.02f, 0.04f), V(0.4f, 0.9f, 1.6f), 3); break; }
    case F_SNAKE: { const Rail r = snakeRail(e);
        if (e.st == 0) { e.vel = V(0, 0, 0); const vec3 h0 = snakeAt(e, 0); e.pos = V(h0.x, groundH(h0.x, h0.z), h0.z); if (P.grind && P.rail.id == r.id) { e.tb += dt; if (e.tb > 0.5f && !e.told) { e.told = true; styleEvent("SNAKE GRIND", 700, C_GOLD, 3); } } if ((e.tb > 0 && !(P.grind && P.rail.id == r.id)) || (war && P.pos.z > r.z + 6 && !(P.grind && P.rail.id == r.id)) || e.flinch > 0.5f) { e.st = 1; e.heading = atan2f(r.dx, r.dz); e.vel = flatv(P.vel) * 0.8f; e.anim = 0; e.throwT = 1.4f; sfxAt(S_GROWL, e.pos, 1.1f, 40, 1.5f); if (!g_attract) popup("IT WASN'T A RAIL", C_RED, 1); } if (gap < -60) e.alive = false; break; }
        if (e.mode) foeRam(e, dt, 1.6f, 15, "SNAKE BITE", "DODGED THE SNAKE", 250, 0.7f); else if (foeWants(e, dt, 5, 40, 0.6f)) sfxAt(S_GROWL, e.pos, 0.9f, 30, 1.7f); if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, lane(e.lat * 0.6f + 6 * sw, e.anim > 50 ? -260.0f : 12.0f)), e.mode == 2 ? ps + 18 : cap + 5, 1.7f, MV_SAFE)) return; break; }
    case F_DRONE: { const int i = e.cur, c = i % 3 - 1, r = i / 3; vec3 at; if (e.ta < 13) { at = P.pos + g_pf * tmax(1.0f, 26 - tmax(0.0f, e.ta - 4) * (war ? 3.4f : 0.0f)) + g_pr * (c * 1.5f); at.y = groundH(at.x, at.z) + 0.9f + r * 1.15f + 0.12f * sinf(e.wob * 5 + i); } else at = P.pos + V((c + 0.5f) * 40, 60, 50); foeFly(e, dt, at, 2.6f, 32, 60, false); foeFace(e, yawTo(e.pos, P.pos), 6, dt); if (len(P.pos + V(0, 1.1f, 0) - e.pos) < 1.0f && e.hitT <= 0 && live) { e.hitT = 2; foeHit(5, "DRONED", 0.2f, to, 1); foeBits(e, V(0, 1, 0), 0.5f); e.alive = false; return; } if (e.ta > 17 || gap < -12) e.alive = false; if (e.sndT <= 0) { e.sndT = 0.12f; if (i == 0) sfxAt(S_SPIN, e.pos, 0.35f, 14, 2.2f); } break; }
    case F_GONDOLA: { if (e.st == 0) { e.vy -= GRAV * dt; e.pos = e.pos + e.vel * dt; e.pos.y += e.vy * dt; e.air = true; e.rol = 0.5f * sinf(e.ta * 5); const float h = groundH(e.pos.x, e.pos.z); if (e.pos.y <= h) { e.pos.y = h; e.air = false; e.st = 1; e.dhdt = 0; snowPuff(e.pos, V(0, 3, 0), 90, 8, 0.6f); g_shake = tmax(g_shake, 0.9f); sfxAt(S_CRASH, e.pos, 1.4f, 60, 0.5f); } break; }
        if (e.mode) foeRam(e, dt, 2.3f, 24, "HIT BY A GONDOLA", "DODGED THE GONDOLA", 350, 1.2f); else if ((e.atk & 1) && foeWants(e, dt, 8, 45, 0.9f)) { e.atk++; sfxAt(S_HORN, e.pos, 0.8f, 40, 1.4f); } lat = e.lat * 0.5f + 5 * sw; fw = leave ? -260.0f : 17.0f; if (!foeMove(e, dt, e.mode == 2 ? ramWant(e, 0.8f) : packTo(e, lane(lat, fw)), e.mode == 2 ? ps + 18 : cap + 5, 1.3f, MV_SMASH)) return; if (!e.mode && !(e.atk & 1)) { const float t0 = e.throwT; foeThrows(e, dt, 1.8f, 3.0f, 6, 0.16f, 0, 0, T_BALLDMG * 0.7f, 1.4f); if (e.throwT > t0) e.atk++; } if (e.sndT <= 0) { e.sndT = 0.25f; sfxAt(S_GRIND, e.pos, 0.5f, 16, 0.4f); } break; }
    default: if (!glide()) return; foeThrows(e, dt, 2, 4, 1, 0.2f, 0, 0, 0); break; }
    animEnemy(e, dt);
}
