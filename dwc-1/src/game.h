// game.h - your place on the line: the belt and what falls on it, two hands, the press, the lathe, the grinder, the orders, the shift.
// The coworkers and everything that happens to them is crew.h; both are parts of one struct Game.
// You look toward -z at the belt. The press is on your left, the bench on your right, the lathe and the grinder behind you.
#pragma once
#include "people.h"
#include "orders.h"
#include "ui.h"
#include "audio.h"

static const float SHIFT = 210, BZ = -1.0f, BY = .86f, BEND = 2.48f, LATHEZ = 1.85f, AXIS = 1.12f, RAMUP = 1.52f;
static const vec3 JIG = { 1.55f, .974f, .10f }, SHIPB = { 1.50f, 1.02f, .62f }, BED = { -1.70f, .95f, -.05f }, CHUCKED = { .25f, AXIS, LATHEZ }, HOLE = { -1.55f, .92f, 1.25f }, SAMPLE = { 2.55f, .60f, .15f };
enum { ST_TITLE, ST_PLAY, ST_SLIP };
enum { W_FREE, W_HAND, W_JIG, W_CHUCK, W_DEAD };
enum { T_NONE, T_THING, T_JIG, T_SHIP, T_PRESS, T_CHUCK, T_WHEEL, T_GRIND, T_PUT, T_AIR };
enum { H_REST, H_OUT, H_STAY, H_BACK, H_JAM };
struct Thing { int kind = 0, where = W_FREE, slot = -1, id = 0; vec3 p = { 0, 0, 0 }, v = { 0, 0, 0 }, w = { 0, 0, 0 }; M34 R = mI(), loc = mI(); bool flat = false, still = false; float t = 0, fuse = -1, floor = 0; };
struct Fx { int mesh; vec3 p, v; float size, grow, t, life, rot, spin; u32 c; int kind; float g; };
struct Tgt { int kind = T_NONE, id = -1; vec3 p = { 0, 0, 0 }; };
// one of your hands: 0 left, 1 right. repl: the thing that is stapled on instead of it.
struct PHand { int st = H_REST, held = -1, repl = -1; bool stump = false; float t = 0, dur = .16f, flat = 0, pull = 0, fuse = -1, kick = 0; vec3 p = { 0, 0, 0 }, from = { 0, 0, 0 }, F = { 0, 0, -1 }, N = { 0, -1, 0 }; Tgt g; int jam = 0; };
struct Save { int magic = 0x5A49; int day = 1, best = 0, incidents = 0, money = 0, over = 0; float sens = .5f, vol = .8f, mus = .5f; };

struct Game {
    FrameIn fi; Input in; UI ui; Renderer* r = 0; Audio* a = 0; Save sv; char savePath[MAX_PATH] = ""; bool quit = false, isFull = false, wantFull = false, paused = false; int st = ST_TITLE, drag = 0; float time = 0; Rng rn;
    // you
    float px = 0, pz = .25f, duck = 0, yaw = PI, pitch = -.42f, roll = 0, bob = 0, hurt = 0, shake = 0; vec3 eye = { 0, 1.62f, .55f }, cf = { 0, 0, -1 }, cr = { 1, 0, 0 }, cu = { 0, 1, 0 }; PHand h[2]; float ko = -1, spun = -1; int spunHand = 0; bool koDone = false; std::string koWhy;
    // the line
    std::vector<Thing> th; std::vector<Fx> fx; int nextId = 1, order = 0, lastOrder = -1; std::vector<bool> got; int wrong = 0; Built built; float orderT = 0, belt = 0, beltV = .35f, spitT = 0, spitShake = 0, shipT = -1, btn = 0, stampT = 9, stampPay = 0; std::string stampMsg; int boxes = 0, burst = 0; float runaway = 0;
    float ramY = RAMUP, pressT = 3, sparkT = 0; int pressSt = 0; float chuckV = 0, chuckA = 0, prog = 0, over = 0, chuckT = 0; float rollA = 0, hungry = -12;
    // the shift
    float left = SHIFT, earned = 0, quota = 0, fines = 0; int shipped = 0, perfect = 0, incidents = 0, handsLost = 0, naps = 0, scraps = 0; bool bot = false; float hintT = 0; int hint = 0; float bell = 0;

    // ---- small helpers
    void snd(int id, float gain = .5f, float rate = 1) { if (a) a->play(id, gain, rate); }
    void sndAt(int id, vec3 p, float gain = .8f, float rate = 1) { if (!a) return; vec3 d = p - eye; float l = len(d); a->play(id, gain / (1 + l * l * .035f), rate, clampf(dot(d, cr) / tmax(1.f, l), -.8f, .8f)); }
    void puff(vec3 p, int n, float size, u32 c, float up = .5f) { for (int i = 0; i < n && fx.size() < 260; i++) { Fx f = { M_PUFF, p + V(rn.f(-1, 1), rn.f(-.5f, 1), rn.f(-1, 1)) * (size * .5f), V(rn.f(-.5f, .5f), rn.f(.2f, 1) * up, rn.f(-.5f, .5f)), size * rn.f(.5f, 1.1f), size * .9f, 0, rn.f(.7f, 1.7f), rn.f(0, 6), rn.f(-1, 1), c, KPUFF, -.2f }; fx.push_back(f); } }
    void bits(vec3 p, int n, float v, u32 c, int kind = 0, float size = 1) { for (int i = 0; i < n && fx.size() < 260; i++) { Fx f = { kind == KSPARK ? (int)M_BOLT : (int)I_SHARD, p, V(rn.f(-v, v), rn.f(.1f, 1.1f) * v, rn.f(-v, v)), size * rn.f(.5f, 1.3f), 0, 0, rn.f(.5f, 1.4f), rn.f(0, 6), rn.f(-14, 14), c, kind, 9.8f }; fx.push_back(f); } }
    vec3 halfOf(const Thing& t) const { return r->mdl.half(t.kind); }
    vec3 ext(const Thing& t) const { return boxOf(t.R, halfOf(t)); }
    Thing* find(int id) { for (Thing& t : th) if (t.id == id && t.where != W_DEAD) return &t; return 0; }
    Thing& add(int kind, vec3 p, vec3 v) { Thing t; t.kind = kind; t.p = p; t.v = v; t.id = nextId++; t.R = mRY(rn.f(0, 6.28f)); t.w = V(rn.f(-5, 5), rn.f(-5, 5), rn.f(-5, 5)); if (kind == I_DYNAMITE) t.fuse = rn.f(9, 13); th.push_back(t); return th.back(); }
    static const char* nameOf(const Thing& t) { return INAME[t.kind]; }

    // ---- what one can stand things on
    struct Flat3 { float x0, x1, z0, z1, y; int what; };
    enum { F_FLOOR, F_BELT, F_SOLID, F_HOLE };
    static const Flat3* tops(int& n) { static const Flat3 T[] = { { -3.75f, BEND, BZ - .32f, BZ + .32f, BY, F_BELT }, { 1.26f, 1.98f, -.47f, .97f, .92f, F_SOLID }, { -2.04f, -1.40f, -.41f, .31f, .95f, F_SOLID }, { -1.0f, 1.0f, 1.52f, 2.18f, .74f, F_SOLID }, { -2.0f, -1.10f, .83f, 1.67f, .62f, F_HOLE }, { 2.24f, 2.86f, -.15f, .45f, .60f, F_SOLID }, { -1.6f, 4.7f, -6.92f, -6.28f, BY, F_SOLID } }; n = 7; return T; }
    static float topAt(float x, float z, float below, int& what) { int n; const Flat3* T = tops(n); float y = 0; what = F_FLOOR; for (int i = 0; i < n; i++) if (x > T[i].x0 && x < T[i].x1 && z > T[i].z0 && z < T[i].z1 && T[i].y <= below && T[i].y > y) { y = T[i].y; what = T[i].what; } return y; }

    void physics(float dt) {
        const float bv = beltV; for (size_t ti = 0; ti < th.size(); ti++) {   // by number: the grinder may add to the list
            Thing& t = th[ti]; t.t += dt; if (t.fuse > 0 && t.where != W_DEAD) { t.fuse -= dt; if (rn.f() < dt * 30) bits(t.p + V(0, ext(t).y, 0), 1, .7f, HEX(0xffd070), KSPARK, .05f); if (t.fuse <= 0) { t.where = W_DEAD; if (t.slot != -9) boom(t.p); continue; } }
            if (t.where != W_FREE) continue; int what; vec3 e = ext(t); float bottom = t.p.y - e.y; if (t.still) { topAt(t.p.x, t.p.z, bottom + .10f, what); if (what == F_FLOOR) { t.floor += dt; if (t.floor > 45) t.where = W_DEAD; } if (what != F_BELT) continue; }
            t.v.y -= 9.8f * dt; t.p = t.p + t.v * dt; float wl = len(t.w); if (wl > .02f) { M34 q = rotAxis(t.w * (1 / wl), wl * dt); t.R.x = mdir(q, t.R.x); t.R.y = mdir(q, t.R.y); t.R.z = mdir(q, t.R.z); }
            // walls and roof
            auto wall = [&](float& p, float& v, float lo, float hi) { if (p < lo) { p = lo; v = fabsf(v) * .4f; } if (p > hi) { p = hi; v = -fabsf(v) * .4f; } }; wall(t.p.x, t.v.x, -HX + .3f, HX - .3f); wall(t.p.z, t.v.z, HZ0 + .3f, HZ1 - .3f); if (t.p.y > CEIL - .2f) { t.p.y = CEIL - .2f; t.v.y = -fabsf(t.v.y) * .4f; }
            e = ext(t); float was = t.p.y - t.v.y * dt - e.y, top = topAt(t.p.x, t.p.z, tmax(was, t.p.y - e.y) + .12f, what), over2 = t.p.y - e.y - top; if (what == F_HOLE && over2 < .04f) { eat(t); continue; }
            if (over2 <= 0) {
                float hit = -t.v.y; t.p.y = top + e.y; if (hit > 1.4f) { sndAt(t.kind == I_HORN ? S_HONK : t.kind == I_DUCK || t.kind == I_CHICKEN ? S_SQUEAK : t.kind == I_GEAR || t.kind == I_BAR || t.kind == I_WRENCH || t.kind == I_BUCKET || t.kind == I_FAUCET ? S_SNAP : isLimb(t.kind) || t.kind == I_FISH ? S_SPLAT : S_THUD, t.p, .12f * tmin(4.0f, hit), rn.f(.85f, 1.15f)); t.v.y = hit * .24f; } else t.v.y = 0;
                float fr = expf(-dt * 9), to = what == F_BELT ? bv : 0; t.v.x = to + (t.v.x - to) * fr; t.v.z *= fr; settle(t, dt); if (what == F_BELT) { t.floor = 0; if (fabsf(t.p.z - BZ) > .2f) t.v.z += (BZ - t.p.z) * dt * 3; } else if (what == F_SOLID) t.floor = 0;
                if (what != F_BELT && fabsf(t.v.x) + fabsf(t.v.z) + fabsf(t.v.y) < .02f && len(t.w) < .1f && t.t > .6f) t.still = true; else t.still = false;
            }
        }
        // they push each other aside
        size_t n = th.size(); for (size_t i = 0; i < n; i++) { Thing& A = th[i]; if (A.where != W_FREE) continue; vec3 ha = halfOf(A); float ra = (ha.x + ha.y + ha.z) / 3; for (size_t j = i + 1; j < n; j++) { Thing& B = th[j]; if (B.where != W_FREE || (A.still && B.still)) continue; vec3 d = B.p - A.p; float dd = dot(d, d); if (dd > .16f || dd < 1e-8f) continue; vec3 hb = halfOf(B); float R = (ra + (hb.x + hb.y + hb.z) / 3) * .95f; if (dd > R * R) continue; float l = sqrtf(dd); vec3 q = d * (1 / l); q.y *= .6f; float k = tmin(R - l, .04f) * .35f; if (!A.still) A.p = A.p - q * k; if (!B.still) B.p = B.p + q * k; A.v = A.v - q * (k * 5); B.v = B.v + q * (k * 5); if (k > .004f) A.still = B.still = false; } }
        int alive = 0; for (Thing& t : th) alive += t.where == W_FREE; for (Thing& t : th) if (alive > 95 && t.where == W_FREE && t.floor > 1) { t.where = W_DEAD; alive--; }
        th.erase(std::remove_if(th.begin(), th.end(), [](const Thing& t) { return t.where == W_DEAD; }), th.end());
    }
    // lies down on the side it is nearest to and can balance on
    void settle(Thing& t, float dt) {
        vec3 hf = halfOf(t), X[3] = { t.R.x, t.R.y, t.R.z }; float l[3] = { len(X[0]), len(X[1]), len(X[2]) }, H[3] = { hf.x * l[0], hf.y * l[1], hf.z * l[2] }, best = -99; int k = 1; for (int i = 0; i < 3; i++) { float o = tmax(H[(i + 1) % 3], H[(i + 2) % 3]), s = fabsf(X[i].y) / l[i] + .8f * tmin(0.0f, 1.25f - H[i] / o) + (i == 1 && X[1].y > 0 ? .15f : 0); if (s > best) { best = s; k = i; } }
        vec3 q = X[k] * ((X[k].y >= 0 ? 1.f : -1.f) / l[k]), c = cross(q, V(0, 1, 0)); float s = len(c), g = atan2f(s, q.y); t.w = t.w * expf(-dt * 12); if (s < 1e-4f) return; M34 m = rotAxis(c * (1 / s), g * tmin(1.0f, dt * 11)); for (int i = 0; i < 3; i++) X[i] = mdir(m, X[i]); X[k] = norm(X[k]) * l[k]; int b = (k + 1) % 3, d = (k + 2) % 3; vec3 u = norm(X[k]), v = norm(X[b] - u * dot(u, X[b])); X[b] = v * l[b]; X[d] = cross(u, v) * l[d]; t.R.x = X[0]; t.R.y = X[1]; t.R.z = X[2]; if (g < .03f && len(t.w) < .5f) t.w = V(0, 0, 0);
    }
    void squash(Thing& t) { if (t.flat) return; t.R = t.R * flatten(t.R, V(0, 0, 0)); t.flat = true; t.still = false; }
    void eat(Thing& t) { vec3 c = V(HOLE.x, .85f, HOLE.z); if (t.kind == I_DYNAMITE) { t.where = W_DEAD; t.slot = -9; boom(c); return; } t.where = W_DEAD; sndAt(S_CRUNCH, c, .8f, rn.f(.85f, 1.15f)); bits(c, 8, 2.2f, isLimb(t.kind) ? HEX(0xeab08c) : cmix(HEX(0xb0b4b0), HEX(0xf0b030), rn.f())); shake = tmax(shake, .15f); scraps++; pay(1); hungry = tmin(hungry, -6.0f); if (rn.f() < .12f) { add(rn.f() < .5f ? I_SPRING : I_TEETH, c + V(0, .2f, 0), V(rn.f(-1, 1), 5, rn.f(-2, 0))); sndAt(S_SPIT, c, .8f); } }   // it burps
    void pay(float d) { earned += d; }

    // ---- an explosion. Nobody minds.
    void boom(vec3 p) {
        sndAt(S_BOOM, p, 1.6f); puff(p, 14, .7f, HEX(0x4a4642), 1.6f); bits(p, 26, 6, HEX(0xffc040), KSPARK, .10f); bits(p, 14, 5, HEX(0x5a5450)); shake = tmax(shake, 1.4f / (1 + len(p - eye) * .25f)); for (Thing& t : th) { vec3 d = t.p - p; float l = len(d); if (l > 2.6f || t.where == W_HAND || t.where == W_DEAD) continue; if (t.where == W_JIG) { vec3 dj = JIG - p; if (len(dj) > 1.1f) continue; if (t.slot >= 0) got[t.slot] = false; else wrong--; t.slot = -1; } if (t.where == W_CHUCK) continue; t.where = W_FREE; t.still = false; t.v = t.v + norm(d + V(0, .4f, 0)) * (6 / (.5f + l)); t.w = V(rn.f(-9, 9), rn.f(-9, 9), rn.f(-9, 9)); }
        relayout(); incident(); hitMen(p, 2.3f, V(0, 5, 0), true); if (len(p - (eye - V(0, .4f, 0))) < 1.75f && ko < 0) knock("YOU WERE NEAR SOMETHING LOUD", norm(eye - p) * 3 + V(0, 2, 0));
    }

    // ---- orders
    const Order& ord() const { return orders()[order]; }
    int maxOrder() const { int d = sv.day; return d <= 1 ? 4 : d == 2 ? 7 : d == 3 ? 10 : d == 4 ? 12 : (int)orders().size(); }
    void newOrder() { int n = maxOrder(), lo = sv.day <= 1 ? 0 : sv.day == 2 ? 2 : sv.day == 3 ? 4 : 0, o = order; do o = lo + rn.i(n - lo); while (o == lastOrder); lastOrder = order = o; if (sv.day == 1 && shipped == 0) lastOrder = order = 2; got.assign(ord().s.size(), false); wrong = 0; built = assemble(ord(), r->mdl); orderT = 0; for (Thing& t : th) if (t.where == W_JIG) t.where = W_DEAD; }
    int gotN() const { int n = 0; for (bool b : got) n += b; return n; }
    // the parts that are on the turntable sit as if the missing ones were left out, so nothing hangs in the air
    void relayout() { Order o; o.name = o.note = ""; std::vector<int> at; for (size_t i = 0; i < got.size(); i++) if (got[i]) { o.s.push_back(ord().s[i]); at.push_back((int)i); } if (o.s.empty()) { built.hi = V(.05f, .02f, .05f); return; } Built b = assemble(o, r->mdl); for (Thing& t : th) if (t.where == W_JIG && t.slot >= 0) for (size_t k = 0; k < at.size(); k++) if (at[k] == t.slot) t.loc = b.at[k]; built.lo = b.lo; built.hi = b.hi; }
    int slotFor(const Thing& t) const { const Order& o = ord(); for (size_t i = 0; i < o.s.size(); i++) if (!got[i] && o.s[i].kind == t.kind && o.s[i].flat == t.flat) return (int)i; return -1; }
    // is this one of the parts we still want? 1: as it is, 2: after the press or the lathe
    int wanted(const Thing& t) const { if (slotFor(t) >= 0) return 1; const Order& o = ord(); for (size_t i = 0; i < o.s.size(); i++) if (!got[i]) { if (o.s[i].kind == t.kind && o.s[i].flat && !t.flat) return 2; if (o.s[i].kind == I_SPINDLE && t.kind == I_BAR && !t.flat) return 2; } return 0; }
    void attach(Thing& t) {
        int s = slotFor(t); t.where = W_JIG; t.still = false; t.v = t.w = V(0, 0, 0); if (s >= 0) { got[s] = true; t.slot = s; relayout(); snd(S_SNAP, .7f, rn.f(.95f, 1.1f)); bits(JIG + t.loc.t, 5, 1.2f, HEX(0xffd070), KSPARK, .04f); if (gotN() == (int)got.size()) snd(S_DING, .4f); }
        else { t.slot = -1; wrong++; float g = rn.f(0, 6.28f); vec3 e = ext(t), c = V(sinf(g), 0, cosf(g)); float rad = tmin(.16f, tmax(built.hi.x, built.hi.z) * .7f + .02f); M34 q = mRY(rn.f(0, 6)) * mRZ(rn.f(-.5f, .5f)); t.R.x = mdir(q, t.R.x); t.R.y = mdir(q, t.R.y); t.R.z = mdir(q, t.R.z); e = ext(t); t.loc = t.R; t.loc.t = V(c.x * (rad + tmin(e.x, .06f)), tmax(e.y, built.hi.y * rn.f(.3f, .9f)), c.z * (rad + tmin(e.z, .06f))); snd(S_WRONG, .7f); }
    }
    void ship() {
        if (shipT >= 0) return; btn = 1; snd(S_CLICK, .8f); shipT = 0; const Order& o = ord(); int n = (int)o.s.size(), g = gotN(); float val = 0, full = 0; for (int i = 0; i < n; i++) { float w = o.s[i].flat || o.s[i].kind == I_SPINDLE ? 16.f : 9.f; full += w; if (got[i]) val += w; } val -= wrong * 5.f; if (val < 0) val = 0; bool perf = g == n && !wrong; if (perf) { val += 6 + tmax(0.0f, 12 - orderT * .20f); perfect++; } if (g + wrong == 0) val = 0;
        stampPay = floorf(val + .5f); stampMsg = perf ? "EXACTLY AS DRAWN" : g + wrong == 0 ? "ONE BOX OF AIR" : wrong && g == n ? fmt("WITH %d FREE EXTRA%s", wrong, wrong > 1 ? "S" : "") : fmt("%d OF %d PARTS%s", g, n, wrong ? ", MORE OR LESS" : ""); pay(stampPay); shipped++; say(perf || !(g + wrong) ? SAY_SHIP : SAY_BAD, perf || !(g + wrong) ? 5 : 4, .5f);
    }

    // ---- the machines
    bool inPress(vec3 p) const { return p.x > BED.x - .37f && p.x < BED.x + .33f && p.z > BED.z - .34f && p.z < BED.z + .34f && p.y > .85f && p.y < 1.6f; }
    void machines(float dt) {
        // the belt and the parts machine
        beltV += ((runaway > 0 ? 1.15f : .35f) - beltV) * tmin(1.0f, dt * 2); runaway = tmax(0.0f, runaway - dt); belt = fmodf(belt + beltV * dt, 240.0f); if (spitShake > 0) spitShake -= dt; spitT -= dt * (runaway > 0 ? 2.4f : 1); if (burst > 0 && spitT > .16f) spitT = .16f;
        if (spitT <= 0 && st == ST_PLAY) { spitT = rn.f(1.15f, 1.75f); int k; if (burst > 0) { burst--; k = I_HAND + rn.i(5); } else k = nextKind(); spit(k); }
        // the press goes when it likes, but it always breathes in first
        float bottom = ramY; pressT -= dt; bool bedFull = false; for (Thing& t : th) if (t.where == W_FREE && inPress(t.p)) bedFull = true;
        if (pressSt == 0 && pressT <= 0) { pressSt = 1; pressT = .50f; sndAt(S_HISS, BED, .8f); } else if (pressSt == 1) { ramY = RAMUP + .012f * sinf(time * 90); if (pressT <= 0) { pressSt = 2; pressT = .09f; } }
        else if (pressSt == 2) { float low = .96f; for (Thing& t : th) if (t.where == W_FREE && inPress(t.p)) low = tmax(low, .95f + ext(t).y * 2 * (t.flat ? 1 : .24f)); for (PHand& q : h) if (q.st == H_JAM && q.jam == 0) low = 1.0f; ramY = tmax(low, ramY - dt * 7.5f); for (int i = 0; i < 2; i++) { PHand& q = h[i]; vec3 tip = q.p + q.F * .10f; if (q.st != H_JAM && inPress(tip) && ramY < tip.y + .10f && ko < 0) jam(i, 0, V(tip.x, 1.0f, tip.z)); }
            if (ramY <= low + .001f) { pressSt = 3; pressT = .4f; ramY = low; bool any = false; for (Thing& t : th) if (t.where == W_FREE && inPress(t.p)) { if (t.kind == I_DYNAMITE) t.fuse = .001f; else if (!t.flat) { squash(t); any = true; if (t.kind == I_DUCK || t.kind == I_CHICKEN) sndAt(S_SQUEAK, BED, .9f, .7f); if (isLimb(t.kind) || t.kind == I_BANANA || t.kind == I_FISH || t.kind == I_SANDWICH) sndAt(S_SPLAT, BED, .9f); } } sndAt(S_CLANG, BED, any ? 1.f : .7f, any ? 1.f : 1.1f); puff(V(BED.x + .1f, 1.0f, BED.z), 4, .2f, HEX(0xd8d8d0)); shake = tmax(shake, .22f); } }
        else if (pressSt == 3) { bool held = false; for (PHand& q : h) held |= q.st == H_JAM && q.jam == 0; if (pressT <= 0 && !held) pressSt = 4; } else if (pressSt == 4) { ramY = tmin(RAMUP, ramY + dt * 1.1f); if (ramY >= RAMUP) { pressSt = 0; pressT = rn.f() < .16f ? .35f : bedFull ? rn.f(2.4f, 3.4f) : rn.f(3.0f, 5.5f); } } (void)bottom;
        // the lathe: a bar gets turned while you hold the wheel; anything else gets thrown
        Thing* c = chucked(); bool onWheel = false; for (PHand& q : h) onWheel |= q.st == H_STAY && q.g.kind == T_WHEEL;
        if (c) { chuckT += dt; bool bar = c->kind == I_BAR && !c->flat, done = c->kind == I_SPINDLE; float want = chuckT < .45f ? 0 : done && !onWheel ? 0 : 1; chuckV = approach(chuckV, want, dt * (want > chuckV ? 1.2f : 1.0f)); if (bar && onWheel && chuckV > .5f) { prog += dt / 2.3f; if (rn.f() < dt * 60) bits(V(slideX(), AXIS + .03f, LATHEZ - .04f), 1, 1.6f, HEX(rn.f() < .5f ? 0xffe0a0 : 0xffa040), KSPARK, .05f); if (prog >= 1) { c->kind = I_SPINDLE; over = 0; snd(S_DING, .8f); } }
            if (done && onWheel) { over += dt; if (over > 1.15f) for (int i = 0; i < 2; i++) if (h[i].st == H_STAY && h[i].g.kind == T_WHEEL) { grabbedByLathe(i); break; } }
            if (!bar && !done && chuckV > .85f) { Thing& t = *c; t.where = W_FREE; t.still = false; float g = rn.f(); vec3 v = g < .22f ? norm(eye - t.p) * 8.5f : V(rn.f(-4, 4), rn.f(4, 8), rn.f(-9, -5)); t.v = v; t.w = V(30, 8, 0); if (t.kind == I_DYNAMITE) t.fuse = tmin(t.fuse, 1.2f); snd(S_WHOOSH, 1, 1.2f); snd(S_WRONG, .5f); shake = tmax(shake, .3f); } }
        else { chuckV = approach(chuckV, 0, dt); if (!onWheel) prog = approach(prog, 0, dt * .8f); chuckT = 0; } chuckA = fmodf(chuckA + chuckV * dt * 26, 2 * PI);
        // the grinder: gets hungry now and then, and says so
        hungry += dt; if (hungry > 5) hungry = -rn.f(10, 18); rollA += dt * (hungry > 0 ? 9 : 4); if (hungry > 0 && rn.f() < dt * 20) shake = tmax(shake, .05f);
        if (btn > 0) btn = tmax(0.0f, btn - dt * 3); if (shipT >= 0) { float b = shipT; shipT += dt; if (b < .28f && shipT >= .28f) { snd(S_THUD, .9f); for (Thing& t : th) if (t.where == W_JIG) t.where = W_DEAD; puff(JIG, 3, .2f, HEX(0xc8b890)); } if (b < .62f && shipT >= .62f) { snd(S_STAMP, 1); stampT = 0; } if (b < .95f && shipT >= .95f && stampPay > 0) snd(S_CASH, .6f); if (shipT > 1.55f) { shipT = -1; boxes = boxes >= 6 ? 1 : boxes + 1; sndAt(S_THUD, V(2.6f, .5f, 1.4f), .8f); newOrder(); } } stampT += dt; orderT += dt;
    }
    Thing* chucked() { for (Thing& t : th) if (t.where == W_CHUCK) return &t; return 0; }
    float slideX() const { return lerpf(.06f, .35f, smooth(0, 1, prog)); }   // world x of the tool
    vec3 wheelAt() const { return V(slideX(), .845f, LATHEZ - .345f); }
    int nextKind() {
        std::vector<int> want; const Order& o = ord(); for (size_t i = 0; i < o.s.size(); i++) if (!got[i]) { int k = o.s[i].kind == I_SPINDLE ? I_BAR : o.s[i].kind, have = 0, need = 0; for (size_t j = 0; j < o.s.size(); j++) need += !got[j] && o.s[j].kind == o.s[i].kind; for (Thing& t : th) have += (t.kind == k || t.kind == o.s[i].kind) && (t.where == W_HAND || t.where == W_CHUCK || (t.where == W_FREE && t.p.y > .7f && t.p.x < 1.4f)); if (have < need) want.push_back(k); }
        if (!want.empty() && rn.f() < .56f) return want[rn.i((int)want.size())]; float g = rn.f(); if (g < .20f) return I_HAND + rn.i(5); if (g < .235f && sv.day > 1) return I_DYNAMITE; if (g < .60f) { static const int J[8] = { I_FISH, I_BANANA, I_BRICK, I_WRENCH, I_CHICKEN, I_GNOME, I_SANDWICH, I_TEETH }; return J[rn.i(8)]; } return rn.i(I_SPINDLE);
    }
    void spit(int k) { Thing& t = add(k, V(-3.34f, 1.20f + rn.f(-.03f, .03f), BZ + rn.f(-.08f, .08f)), V(rn.f(1.0f, 1.7f), rn.f(.2f, 1.2f), rn.f(-.25f, .25f))); t.slot = -1; sndAt(S_SPIT, t.p, .8f, rn.f(.85f, 1.2f)); spitShake = .18f; if (rn.f() < .3f) puff(t.p, 2, .22f, HEX(0x6a6a62)); }

    // ---- your hands
    vec3 shoulder(int i) const { return eye - V(0, .30f, 0) + cr * (i ? .19f : -.19f) - cu * .02f - cf * .06f; }
    void restAt(int i, vec3& p, vec3& F, vec3& N) const { float s = i ? 1.f : -1.f; bool full = h[i].held >= 0; float b = sinf(bob * 2) * .006f; p = eye + cf * (full ? .40f : .37f) + cr * (s * (full ? .27f : .25f)) - cu * (full ? .235f : .25f) + cu * (b + sinf(time * 1.7f + i) * .003f); F = norm(cf + cu * .18f - cr * (s * .30f)); N = norm(cr * -s - cu * .15f + cf * .15f); }
    M34 handFrame(int i) const { M34 m; m.y = norm(h[i].F); m.z = norm(h[i].N - m.y * dot(h[i].N, m.y)); m.x = cross(m.y, m.z) * (i ? 1.f : -1.f); m.t = h[i].p; return m; }
    Tgt aim(bool full) {
        Tgt g; float best = 1.0f; auto ball = [&](vec3 c, float R, int kind, int id) { vec3 d = c - eye; float t = dot(d, cf); if (t < .1f || t > 2.05f) return; float q = len(d - cf * t) / R; if (q > 1) return; q += t * .06f; if (q < best) { best = q; g.kind = kind; g.id = id; g.p = c; } }; best = 1.3f;
        ball(SHIPB, .12f, T_SHIP, 0); if (full) { ball(JIG + V(0, .13f, 0), .27f, T_JIG, 0); ball(BED + V(0, .12f, 0), .33f, T_PRESS, 0); if (!chucked()) ball(CHUCKED, .24f, T_CHUCK, 0); ball(HOLE, .40f, T_GRIND, 0); } if (chucked() || !full) ball(wheelAt(), .15f, T_WHEEL, 0);
        if (!full) for (Thing& t : th) { if (t.where != W_FREE && t.where != W_CHUCK && t.where != W_JIG) continue; vec3 e = ext(t); ball(t.p, clampf((e.x + e.y + e.z) * .42f, .07f, .20f) + .025f, T_THING, t.id); }
        if (g.kind == T_NONE && full) { for (float t = .3f; t < 2.0f; t += .025f) { vec3 p = eye + cf * t; int what; float y = topAt(p.x, p.z, 1.3f, what); if (p.y <= y) { g.kind = what == F_HOLE ? T_GRIND : T_PUT; g.p = what == F_HOLE ? HOLE : V(p.x, y, p.z); break; } if (t > 1.95f) break; } } if (g.kind == T_NONE) g.kind = T_AIR; return g;
    }
    void click(int i) {
        PHand& q = h[i]; if (q.st == H_JAM) { q.pull += .075f; snd(S_CREAK, .25f, 1.3f); return; } if (q.st != H_REST && q.st != H_BACK) return; if (shipT >= 0 && shipT < .6f) return;
        Tgt g = aim(q.held >= 0); if (g.kind == T_AIR && q.held >= 0) { throwIt(i); return; } if (g.kind == T_AIR) { g.p = eye + cf * .85f; } q.g = g; q.from = q.p; q.st = H_OUT; q.t = 0; q.dur = clampf(.10f + len(g.p - q.p) * .075f, .12f, .24f); snd(S_WHOOSH, .10f, 1.5f);
    }
    void throwIt(int i) { PHand& q = h[i]; Thing* t = find(q.held); q.held = -1; if (!t) return; t->where = W_FREE; t->still = false; t->t = 0; t->floor = 0; t->v = cf * 7.5f + V(0, 1.6f, 0); t->w = V(rn.f(-9, 9), rn.f(-9, 9), rn.f(-9, 9)); t->slot = -2; q.kick = 1; snd(S_WHOOSH, .5f); }
    void let(int i, vec3 at) { PHand& q = h[i]; Thing* t = find(q.held); q.held = -1; if (!t) return; t->where = W_FREE; t->still = false; t->t = 0; t->floor = 0; vec3 e = ext(*t); t->p = at + V(0, e.y + .02f, 0); t->v = t->w = V(0, 0, 0); }
    void arrive(int i) {
        PHand& q = h[i]; q.st = H_BACK; q.t = 0; q.from = q.p; q.dur = .15f; Thing* t = find(q.held);
        switch (q.g.kind) {
        case T_THING: { Thing* w = find(q.g.id); if (!w || w->where == W_DEAD || w->where == W_HAND || len(w->p - q.p) > .55f) return; if (w->where == W_CHUCK && chuckV > .22f) { grabbedByLathe(i); return; }
            if (w->where == W_JIG) { if (w->slot >= 0) got[w->slot] = false; else wrong--; w->slot = -1; w->R = w->loc; w->R.t = V(0, 0, 0); relayout(); }
            if (q.stump && q.repl < 0) { q.repl = w->kind; q.fuse = w->fuse; q.flat = 0; w->where = W_DEAD; if (q.repl == I_HAND) { q.repl = -1; q.stump = false; } snd(S_STAPLE, .9f); staple = .45f; snd(q.repl == I_DUCK || q.repl == I_CHICKEN ? S_SQUEAK : q.repl == I_HORN ? S_HONK : S_POP, .4f); incident(); return; }
            q.held = w->id; w->where = W_HAND; w->still = false; w->slot = -1; float y = atan2f(cf.x, cf.z); M34 k = mRY(-y); w->loc.x = mdir(k, w->R.x); w->loc.y = mdir(k, w->R.y); w->loc.z = mdir(k, w->R.z); snd(w->kind == I_DUCK || w->kind == I_CHICKEN ? S_SQUEAK : w->kind == I_HORN ? S_HONK : isLimb(w->kind) || w->kind == I_FISH ? S_SPLAT : S_GRAB, .35f, rn.f(.9f, 1.1f));
            if ((q.flat > .5f && rn.f() < .30f) || ((q.repl == I_FISH || q.repl == I_BANANA) && rn.f() < .25f)) q.fuse = -2;   // it slips out again on the way back
            if (q.repl == I_DUCK || q.repl == I_CHICKEN) snd(S_SQUEAK, .3f, 1.2f); if (q.repl == I_HORN) snd(S_HONK, .3f); return; }
        case T_JIG: if (t && shipT < 0) { q.held = -1; attach(*t); } return;
        case T_SHIP: ship(); return;
        case T_PRESS: if (t) { vec3 e = ext(*t); int what; (void)what; let(i, V(BED.x + .02f, BED.y, BED.z)); (void)e; } q.st = H_STAY; q.t = 0; return;
        case T_CHUCK: if (t && !chucked()) { q.held = -1; t->where = W_CHUCK; t->p = CHUCKED; if (t->kind == I_BAR || t->kind == I_SPINDLE || true) { M34 R = mRY(PI); if (t->flat) R = R * flatten(t->R, V(0, 0, 0)); t->loc = R; } chuckT = 0; prog = t->kind == I_SPINDLE ? 1.f : 0; over = 0; snd(S_SNAP, .8f, .8f); } return;
        case T_WHEEL: q.st = H_STAY; q.t = 0; snd(S_GRAB, .4f, .8f); return;
        case T_GRIND: if (t) { bool bad = hungry > 0; let(i, V(HOLE.x, .74f, HOLE.z)); if (bad) jam(i, 1, V(HOLE.x, .80f, HOLE.z)); } return;
        case T_PUT: if (t) { let(i, q.g.p); snd(S_PUT, .3f); } return;
        default: snd(S_WHOOSH, .1f); return; }
    }
    void rip(int i) { PHand& q = h[i]; if (q.repl >= 0) { Thing& t = add(q.repl, q.p + cf * .1f, cf * 1.8f + V(0, 1.4f, 0)); t.fuse = q.fuse > 0 ? q.fuse : t.fuse; q.repl = -1; q.fuse = -1; q.held = -1; snd(S_TEAR, .8f); } else if (!q.stump) { hint = 9; hintT = 0; } }
    void dropAll() { for (PHand& q : h) if (q.held >= 0) { if (Thing* t = find(q.held)) { t->where = W_FREE; t->still = false; t->v = V(0, 0, 0); } q.held = -1; } }
    void jam(int i, int where, vec3 at) { PHand& q = h[i]; q.st = H_JAM; q.jam = where; q.pull = 0; q.p = at - q.F * .10f; q.from = q.p; hurt = 1; shake = tmax(shake, .5f); if (q.held >= 0) { if (Thing* t = find(q.held)) { t->where = W_FREE; t->still = false; t->p = at; } q.held = -1; } snd(where ? S_CHEW : S_SPLAT, 1); snd(S_OOF, .7f); incident(); if (hint < 4) { hint = 4; hintT = 0; } }
    void popHand(int i, bool off) {
        PHand& q = h[i]; vec3 at = q.p + q.F * .1f; q.st = H_BACK; q.t = 0; q.from = q.p; q.dur = .30f; q.kick = -1; snd(S_POP, 1); if (q.repl >= 0) { q.repl = -1; q.fuse = -1; say(SAY_HURT, 5, .4f); return; } if (q.stump) return;
        if (off) { q.stump = true; q.flat = 0; handsLost++; Thing& t = add(I_HAND, at + V(0, .1f, 0), V(rn.f(-1, 1), 3.2f, .8f)); if (q.jam == 0) squash(t); bits(at, 6, 2, HEX(0xffffff)); if (hint < 5) { hint = 5; hintT = 0; } } else { q.flat = 1; } say(SAY_HURT, 5, .4f);
    }
    void grabbedByLathe(int i) { if (spun >= 0 || ko >= 0) return; spun = 0; spunHand = i; dropAll(); for (PHand& q : h) { q.st = H_REST; } snd(S_TEAR, .9f); snd(S_OOF, .6f); hurt = .8f; incident(); }
    vec3 fly = { 0, 0, 0 }; float staple = 0;
    void knock(const char* why, vec3 v) { if (ko >= 0 || st != ST_PLAY) return; ko = 0; koDone = false; koWhy = why; fly = v; dropAll(); for (PHand& q : h) { q.st = H_REST; q.pull = 0; } hurt = 1; snd(S_OOF, .9f); snd(S_THUD, 1); naps++; incident(); }
    void incident() { incidents++; sv.incidents++; }
    void hands(float dt) {
        if (staple > 0) { float b = staple; staple -= dt; if ((b > .30f && staple <= .30f) || (b > .15f && staple <= .15f)) snd(S_STAPLE, .9f, rn.f(.9f, 1.1f)); }
        for (int i = 0; i < 2; i++) {
            PHand& q = h[i]; bool down = i ? in.rd : in.ld; vec3 rp, rF, rN; restAt(i, rp, rF, rN); q.t += dt; q.kick *= expf(-dt * 9); if (q.flat > 0 && q.flat < 1.5f) { q.flat -= dt / 14; if (q.flat <= .05f) { q.flat = 0; snd(S_POP, .5f, 1.4f); } }
            if (q.fuse > 0) { q.fuse -= dt; if (rn.f() < dt * 30) bits(q.p + q.F * .2f, 1, .6f, HEX(0xffd070), KSPARK, .05f); if (q.fuse <= 0) { q.repl = -1; q.fuse = -1; boom(q.p + q.F * .2f); return; } }
            vec3 gp = q.g.p; if (q.g.kind == T_THING) { if (Thing* w = find(q.g.id)) gp = w->p; } if (q.g.kind == T_WHEEL) gp = wheelAt(); vec3 dir = norm(gp - shoulder(i)), palm = q.g.kind == T_WHEEL ? V(0, -.2f, 1) : V(0, -1, 0); if (q.g.kind == T_WHEEL) { float g = time * 5; gp = gp + V(cosf(g) * .075f, sinf(g) * .075f, 0); dir = norm(dir + V(0, .2f, .3f)); }
            float off = q.g.kind == T_SHIP ? .15f : q.g.kind == T_WHEEL ? .085f : q.held >= 0 ? .16f : .13f; vec3 goal = gp - dir * off + V(0, q.g.kind == T_WHEEL ? 0.f : q.g.kind == T_SHIP ? .045f : .035f, 0);
            if (q.st == H_OUT) { float e = smooth(0, 1, q.t / q.dur); q.p = mixv(q.from, goal, e); q.F = norm(mixv(rF, dir, e)); q.N = norm(mixv(rN, palm, e)); if (q.t >= q.dur) arrive(i); }
            else if (q.st == H_STAY) { q.p = q.p + (goal - q.p) * tmin(1.0f, dt * 25); q.F = dir; q.N = palm; if (!down || (q.g.kind == T_WHEEL && !chucked())) { q.st = H_BACK; q.t = 0; q.from = q.p; q.dur = .16f; } }
            else if (q.st == H_BACK) { float e = smooth(0, 1, q.t / q.dur); if (q.kick < -.2f) e = e + sinf(e * PI * 3) * .10f * (1 - e); q.p = mixv(q.from, rp, e); q.F = norm(mixv(q.F, rF, e)); q.N = norm(mixv(q.N, rN, e)); if (q.t >= q.dur) q.st = H_REST; if (q.fuse == -2 && q.t > q.dur * .5f) { q.fuse = -1; if (Thing* t = find(q.held)) { t->where = W_FREE; t->v = V(rn.f(-1, 1), 2, rn.f(-1, 1)); t->w = V(6, 3, 4); q.held = -1; snd(S_WHOOSH, .4f, 1.6f); } } }
            else if (q.st == H_JAM) { q.pull = tmax(0.0f, q.pull - dt * .10f); vec3 at = q.from + V(0, 0, 0); if (q.jam == 1) at = at + V(sinf(time * 60) * .012f, sinf(time * 47) * .015f, 0); q.p = at; q.F = norm(q.p - shoulder(i)); q.N = V(0, -1, 0); if (q.jam == 1 && rn.f() < dt * 7) snd(S_CHEW, .5f, rn.f(.9f, 1.2f)); if (q.pull >= 1) popHand(i, q.jam == 1 || handsLost + (int)(incidents & 1) > 0 ? rn.f() < (q.jam ? .8f : .55f) : false); }
            else { q.p = rp + cf * (q.kick * .25f); q.F = rF; q.N = rN; }
            if (Thing* t = find(q.held)) { M34 m = handFrame(i); float y = atan2f(cf.x, cf.z); M34 k = mRY(y); t->R.x = mdir(k, t->loc.x); t->R.y = mdir(k, t->loc.y); t->R.z = mdir(k, t->loc.z); vec3 N = m.z, hf = halfOf(*t); float e = fabsf(dot(t->R.x, N)) * hf.x + fabsf(dot(t->R.y, N)) * hf.y + fabsf(dot(t->R.z, N)) * hf.z; t->p = q.p + m.y * .115f + N * (tmin(e, .12f) * .85f + .014f); t->v = V(0, 0, 0); } else q.held = -1;
        }
        for (Thing& t : th) { if (t.where == W_JIG) { t.R = t.loc; t.R.t = V(0, 0, 0); t.p = JIG + t.loc.t; } if (t.where == W_CHUCK) { M34 q = mRX(chuckA); t.R.x = mdir(q, t.loc.x); t.R.y = mdir(q, t.loc.y); t.R.z = mdir(q, t.loc.z); t.p = CHUCKED + V(.13f - boxOf(t.loc, halfOf(t)).x, 0, 0); } }
    }
    bool capture() const { return st == ST_PLAY && !paused; }
    void you(float dt) {
        const float k = .0006f + .0024f * sv.sens; bool jammed = h[0].st == H_JAM || h[1].st == H_JAM, out = ko >= 0 || spun >= 0; float mx = in.rx, my = in.ry;
        if (!out) { if (jammed) { for (PHand& q : h) if (q.st == H_JAM) { float p = q.pull; q.pull += (fabsf(mx) + fabsf(my)) * .00055f; if ((int)(p * 7) != (int)(q.pull * 7)) snd(S_CREAK, .4f, 1 + q.pull * .5f); } mx *= .35f; my *= .35f; } yaw -= mx * k; pitch = clampf(pitch - my * k, -1.25f, 1.1f); yaw = wrapAngle(yaw); }
        vec3 f = flatDir(yaw), R = V(-f.z, 0, f.x); float gx = 0, gz = 0; if (!out && !jammed) { float fw = (in.key['W'] || in.key[VK_UP] ? 1.f : 0) - (in.key['S'] || in.key[VK_DOWN] ? 1.f : 0), sd = (in.key['D'] || in.key[VK_RIGHT] ? 1.f : 0) - (in.key['A'] || in.key[VK_LEFT] ? 1.f : 0); vec3 w = f * fw + R * sd; float l = len(w); if (l > 1) w = w * (1 / l); gx = w.x; gz = w.z; }
        float sp = 2.0f * (1 - .4f * duck), ox = px, oz = pz; px = clampf(px + gx * sp * dt, -.95f, .95f); pz = clampf(pz + gz * sp * dt, -.40f, 1.05f); float mv = fabsf(px - ox) + fabsf(pz - oz); float b0 = bob; bob += mv * 5; if ((int)(b0 / PI) != (int)(bob / PI)) snd(S_STEP, .16f, rn.f(.9f, 1.1f)); bool dk = !out && (in.key['C'] || in.key[VK_CONTROL] || in.key[VK_SPACE]); duck = approach(duck, dk ? 1.f : 0.f, dt * 6);
        eye = V(px, 1.62f - .72f * smooth(0, 1, duck) + sinf(bob * 2) * .012f, pz); roll = 0; float cy = yaw, cp = pitch;
        if (spun >= 0) {   // round and round, then off
            float b = spun; spun += dt; const float L = 1.9f; if (spun < L) { float g = spun * spun * 7.5f; if ((int)(b * b * 7.5f / PI) != (int)(g / PI)) snd(S_WHOOSH, .5f, .9f + spun * .3f); vec3 c = V(.05f, AXIS, LATHEZ), e = V(px * .3f, 0, -.72f); eye = c + mdir(mRX(g), e + V(0, .25f, 0)); cy = 0; cp = -g; } else { if (b < L) { snd(S_POP, .9f); if (rn.f() < .6f && !h[spunHand].stump) { h[spunHand].p = CHUCKED; popHand(spunHand, true); h[spunHand].st = H_REST; } spun = -1; knock("THE LATHE HAS FINISHED WITH YOU", V(rn.f(-2, 2), 6.5f, -3)); } } }
        if (ko >= 0) {
            float b = ko; ko += dt; float g = tmin(ko, .75f); eye = eye + fly * g + V(0, -4.9f * g * g, 0); eye.y = clampf(eye.y, .22f, CEIL - .3f); roll = sinf(tmin(1.0f, ko * 1.6f) * 1.4f) * (fly.x >= 0 ? 1.2f : -1.2f); if (ko > .75f) { eye.y = tmax(.22f, eye.y - (ko - .75f) * 5); }
            if (b < 1.5f && ko >= 1.5f) { fines += 10; earned -= 10; px = 0; pz = .25f; yaw = PI; pitch = .9f; for (PHand& q : h) q.fuse = -1; say(SAY_KO, 4, 1.6f); } if (ko > 1.5f) { float u = smooth(2.1f, 3.3f, ko); eye = V(px, lerpf(.28f, 1.62f, u), pz); roll = .5f * (1 - u); pitch = lerpf(.9f, -.35f, u); cy = yaw; cp = pitch; if (ko > 3.3f) ko = -1; } }
        cf = V(sinf(cy) * cosf(cp), sinf(cp), cosf(cy) * cosf(cp)); cr = V(-cosf(cy), 0, sinf(cy)); cu = cross(cr, cf); if (roll != 0) { vec3 x = cr * cosf(roll) + cu * sinf(roll); cu = cu * cosf(roll) - cr * sinf(roll); cr = x; }
    }
#include "crew.h"
#include "draw.h"
#include "screens.h"
    // ---- the shift
    float quotaFor(int d) const { return d <= 5 ? 90 + d * 20.f : 190 + (d - 5) * 10.f; }
    void startDay() {
        st = ST_PLAY; paused = false; th.clear(); fx.clear(); for (PHand& q : h) { q = PHand(); } px = 0; pz = .25f; yaw = PI; pitch = -.42f; duck = roll = hurt = shake = 0; ko = spun = -1; left = SHIFT; earned = fines = 0; shipped = perfect = incidents = handsLost = naps = scraps = boxes = burst = 0; runaway = 0; spitT = .6f; pressSt = 0; pressT = 6; ramY = RAMUP; chuckV = prog = 0; hungry = -20; shipT = -1; stampT = 9; quota = quotaFor(sv.day); hintT = 0; hint = sv.day == 1 ? 0 : 99; bell = 0; order = 0; got.clear(); newOrder(); resetCrew(); say(SAY_START, 5, 1.2f); snd(S_BELL, .5f);
    }
    void endDay() { st = ST_SLIP; dropAll(); snd(S_BELL, .5f, .8f); bool ok = earned >= quota; sv.best = tmax(sv.best, (int)earned); if (ok) { sv.money += (int)earned; sv.day++; } made = ok; save(); }
    bool made = false;
    void save() { if (!savePath[0]) return; if (FILE* f = fopen(savePath, "wb")) { fwrite(&sv, sizeof sv, 1, f); fclose(f); } }
    void init(Renderer* R, Audio* A) { r = R; a = A; rn.s = A ? (u32)GetTickCount() | 1 : 77; if (savePath[0]) if (FILE* f = fopen(savePath, "rb")) { Save s; if (fread(&s, sizeof s, 1, f) == 1 && s.magic == Save().magic && s.day > 0) { sv = s; sv.sens = clampf(sv.sens, 0, 1); sv.vol = clampf(sv.vol, 0, 1); sv.mus = clampf(sv.mus, 0, 1); } fclose(f); } order = 0; newOrder(); resetCrew(); }
    void step(float dt) {
        physics(dt); machines(dt); if (st == ST_PLAY) { you(dt); hands(dt); } crew(dt); hurt = tmax(0.0f, hurt - dt * .9f); shake = tmax(0.0f, shake - dt * 1.6f);
        for (size_t i = 0; i < fx.size();) { Fx& f = fx[i]; f.t += dt; f.v.y -= f.g * dt; f.p = f.p + f.v * dt; f.size += f.grow * dt; f.rot += f.spin * dt; if (f.g > 1 && f.p.y < .02f) { f.p.y = .02f; f.v = f.v * .3f; f.spin *= .5f; } if (f.t > f.life) { fx[i] = fx.back(); fx.pop_back(); } else i++; }
    }
    void update(float dt, float W, float H) {
        fi.W = W / (H / 720); fi.H = 720; in.mx *= 720 / H; in.my *= 720 / H; ui.begin(&fi.ui, &r->font, &in, fi.W, H / 720); fi.ui.clear(); time += paused ? 0 : dt;
        if (st == ST_PLAY && in.hit[VK_ESCAPE]) { paused = !paused; in.hit[VK_ESCAPE] = false; } if (st == ST_PLAY && !paused) { if (in.lh) click(0); if (in.rh) click(1); if (in.hit['Q']) rip(0); if (in.hit['E']) rip(1); }
        if (!paused) { int n = (int)ceilf(dt / .0085f); for (int i = 0; i < n; i++) { step(dt / n); in.rx = in.ry = 0; } if (st == ST_PLAY) { left -= dt; if (left < 15 && (int)left != (int)(left + dt)) snd(S_CLICK, .4f); if (left <= 0 && shipT < 0 && ko < 0 && spun < 0) endDay(); } if (st == ST_TITLE) { for (Thing& t : th) if (t.where == W_FREE && t.fuse > 0) t.fuse = 9; } }
        if (a) { bool on = st == ST_PLAY && !paused; a->volSfx = sv.vol; a->volMus = sv.mus * .55f; a->room = on ? 1.f : st == ST_TITLE ? .35f : .1f; a->belt = clampf(beltV * .9f, 0, 1); a->lathe = chuckV; a->grind = hungry > 0 ? 1.f : .25f; a->say = bubble > 0 ? 1.f : 0.f; }
        camera(dt, W, H); draw(); screens(dt); if (ui.snd >= 0) snd(S_CLICK, .5f); in.mx *= H / 720; in.my *= H / 720; in.lh = in.rh = false; memset(in.hit, 0, sizeof in.hit); in.rx = in.ry = 0;
    }
};
