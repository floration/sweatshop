// jungle.inl - included inside struct Game (game.h): CANOPY. A dark jungle with no floor. Giant trunks stand in a void, their branches level enough to
// run along and hook on to. Everybody drops in from under the leaves with a grapple and a rocket launcher. Fall below the void's surface and it keeps you.
// The map loops. Everything comes from the round's seed, so only shots, ropes and deaths go over the net. Sudden death: the void rises.
struct Tree { vec3 c; float r, yaw; };
struct Limb { vec3 a; float yaw, len, r; };   // a: where it leaves the trunk, at the height of its flat top. It runs along limbDir
std::vector<Tree> trees; std::vector<Limb> limbs;
static constexpr float LIMB_TAPER = .43f;     // how thick the tip is next to the base (must match M_LIMB in meshes.h)
static vec3 limbDir(const Limb& l) { return V(-sinf(l.yaw), 0, cosf(l.yaw)); }
float voidY() const { float s = suddenT() - 1.0f; return mode == MODE_JUNGLE && s > 0 ? T(T_J_RISE) * (s < 2 ? s * s * .25f : s - 1) : 0.0f; }   // the surface: at 0 until sudden death, then on its way up
void jungleGenerate(u32 seed) {
    world.seed = seed; world.map = MAP_HILLS; for (int i = 0; i < HN * HN; i++) world.h[i] = -1000; world.props.clear(); world.isl.clear(); world.wires.clear(); world.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) world.bucket[i].clear();
    trees.clear(); limbs.clear(); u32 r = seed * 2654435761u + 1313u; if (!r) r = 1; const int n = WORLD < 140 ? 5 : 6; const float sp = WORLD / n, top = T(T_J_DROP) - 14;
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { Tree t; t.c = canon(V((i + .5f + (rnd01(r) - .5f) * .55f) * sp, 0, (j + .5f + (rnd01(r) - .5f) * .55f) * sp)); t.r = 1.2f + rnd01(r) * rnd01(r) * 1.5f; t.yaw = rnd01(r) * 2 * PI; trees.push_back(t);
        Prop q = {}; q.mesh = 255; q.shape = 1; q.pos = t.c - V(0, 80, 0); q.scale = 1; q.r = t.r; q.h = 80 + T(T_J_DROP) + 6; q.bound = 4; world.addProp(q); }
    for (size_t k = 0; k < trees.size(); k++) {
        const Tree& t = trees[k]; float az = rnd01(r) * 2 * PI;
        for (float y = 8 + rnd01(r) * 5; y < top; y += T(T_J_GAP) * (.7f + .6f * rnd01(r))) {
            Limb l; az += 2.0f + rnd01(r) * 1.4f; l.yaw = wrapAngle(az); l.len = 7.5f + rnd01(r) * 5.5f; l.r = .55f + rnd01(r) * .3f; vec3 d = limbDir(l); l.a = canon(t.c + d * (t.r * .8f)); l.a.y = y;
            for (size_t o = 0; o < trees.size(); o++) if (o != k) { vec3 e = delta(trees[o].c, l.a); float s = clampf(e.x * d.x + e.z * d.z, 0, l.len + 1); float dx = e.x - d.x * s, dz = e.z - d.z * s; if (dx * dx + dz * dz < (trees[o].r + 1.2f) * (trees[o].r + 1.2f)) l.len = tmax(4.0f, tmin(l.len, s - 2)); }   // stop short of the next trunk
            limbs.push_back(l); int np = (int)ceilf(l.len / 4.5f); float pl_ = l.len / np;   // solid in short pieces: the world only looks a few metres round a spot for things to bump into
            for (int s = 0; s < np; s++) { float R = l.r * lerpf(1, LIMB_TAPER, (s + .5f) / np); Prop q = {}; q.mesh = 255; q.shape = 3; q.scale = 1; q.yaw = l.yaw; q.half = V(R * .75f, R * .8f, pl_ * .5f + .05f); q.pos = l.a + d * ((s + .5f) * pl_) - V(0, q.half.y * 2, 0); q.bound = 4; world.addProp(q); } } }
    LOG("canopy: %.0f m, %d trees, %d branches", WORLD, (int)trees.size(), (int)limbs.size());
}
vec3 jungleSpawn(int self) {   // evenly over the looping map, up under the leaves, clear of the trunks
    float f[2]; spreadPoint(usedCount(), slotOf(self), 2, roundSeed, f); vec3 base = V(f[0] * WORLD, T(T_J_DROP), f[1] * WORLD), p = base;
    for (int k = 0; k < 200; k++) { float a = k * 2.39996f, rr = sqrtf((float)k) * .8f; p = canon(base + V(cosf(a) * rr, 0, sinf(a) * rr)); bool ok = true; for (size_t t = 0; t < trees.size() && ok; t++) { vec3 d = delta(p, trees[t].c); float c = trees[t].r + 3; ok = d.x * d.x + d.z * d.z > c * c; } if (ok) break; }
    return p;
}
int limbAt(vec3 p, float reach, float* along = 0, float* side = 0) const {   // the branch this spot is on (or nearly), how far out along it, and how far off its middle
    int best = -1; float bd = reach; for (size_t k = 0; k < limbs.size(); k++) { const Limb& l = limbs[k]; if (fabsf(p.y - l.a.y) > reach + 1) continue; vec3 e = delta(p, l.a), d = limbDir(l); float s = e.x * d.x + e.z * d.z; if (s < -.5f || s > l.len + .5f) continue; s = clampf(s, 0, l.len);
        vec3 q = e - d * s; float dd = len(q); if (dd < bd) { bd = dd; best = (int)k; if (along) *along = s; if (side) *side = q.x * d.z - q.z * d.x; } }
    return best;
}
bool limbClimb(int i) {   // reeled all the way in to a branch: up on top of it
    Player& p = pl[i]; float s; int k = limbAt(p.anchor, 1.6f, &s); if (k < 0) return false; const Limb& l = limbs[k]; vec3 at = l.a + limbDir(l) * clampf(s, .8f, l.len - .4f); vec3 q = at + V(0, .05f, 0), w = q; world.collide(w, .34f); if (len(delta(w, q)) > 1.2f) return false;
    p.pos = canon(V(w.x, l.a.y, w.z)); p.vel = V(p.vel.x * .15f, 0, p.vel.z * .15f); p.hooked = p.reeling = false; p.grounded = true; p.hookCd = .3f; sound(S_THUD, p.pos, .5f, 6); return true;
}
void jungleKnock(int j, int owner) { Player& p = pl[j]; if (owner == j || owner < 0) return; p.lastHit = owner; p.lastHitT = now; p.hooked = p.flying = p.reeling = false; p.hookCd = .45f; }   // somebody else's blast tears you off your rope, and the void remembers whose it was
void voidTake(int i) {
    Player& p = pl[i]; int k = now - p.lastHitT < 8 ? p.lastHit : -1; if (role != R_CLIENT) { hostKill(i, k, C_VOID, V(0, 0, 1), 0); return; }
    if (i != me || p.hazSent) return; p.hazSent = true; Msg m; m.w8(E_VOID); m.w8(k < 0 ? 255 : k); m.w16(roundNo); emitEvent(m, -1);
}
void voidGulp(vec3 at) {   // it closes over somebody: a deep thump and a slow crown of dark mist
    at.y = voidY(); sound(S_BOOM, at, 1.3f, 40, .38f); sound(S_DASH, at, 1.2f, 40, .28f);
    for (int k = 0; k < 34; k++) { Part q = {}; float a = rnd(0, 2 * PI), s = rnd(1, 4.5f); q.p = at + V(cosf(a) * .6f, rnd(0, .4f), sinf(a) * .6f); q.v = V(cosf(a) * s, rnd(1, 5), sinf(a) * s); q.life = rnd(1.2f, 2.6f); q.size = .5f; q.grow = 2.4f; q.grav = .8f; q.col = V(.055f, .075f, .07f); q.a = .6f; q.heat = .05f; parts.push_back(q); }
}
void jungleStep(float dt) {
    float vy = voidY(); if (rstate == RS_PLAY) for (int i = 0; i < MAXP; i++) if (pl[i].used && pl[i].alive && mine(i) && pl[i].pos.y + 1.0f < vy) voidTake(i);
    for (size_t k = 0; k < parts.size(); k++) if (parts[k].chunky && parts[k].p.y < vy) parts[k].age = parts[k].life + 1;   // it swallows everything else too
    for (size_t k = 0; k < gibs.size(); k++) if (gibs[k].p.y < vy - 2) gibs[k].age = 99;
    if (suddenT() > 0 && rstate == RS_PLAY) { float near_ = clampf(1 - (pl[me].pos.y - vy) / 40, 0, 1); shake = tmax(shake, .15f + .5f * near_); if ((rumbleT -= dt) <= 0) { rumbleT = 1.3f; if (au) au->ui(S_THUNDER, .16f + .3f * near_, rnd(.28f, .36f)); } }
}
void jungleLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; Cmd cc = c; cc.scope = cc.reload = cc.ski = false; cc.weapon = W_RIFLE; if (cc.stance == 2) cc.stance = 1; move(i, cc, dt); p.scoped = p.aiming = false;
    if (c.fire && now >= p.nextFire) fireRocket(i);   // hold to keep firing as it reloads
}
bool junglePick(int i, vec3& out) {   // bots: a branch worth hooking from here: in reach, in sight, well clear of the void, not too close to whoever they're after
    const Player& p = pl[i]; const Brain& b = p.b; vec3 e = eye(p); float vy = voidY(), top = T(T_J_DROP) - 16, want = tmin(top, tmax(vy + 30, 34.0f)); int who = b.target >= 0 && pl[b.target].alive ? b.target : -1; if (who < 0) { float bd = 1e9f; for (int j = 0; j < MAXP; j++) if (j != i && pl[j].used && pl[j].alive) { float L = len(delta(pl[j].pos, p.pos)); if (L < bd) { bd = L; who = j; } } } bool have = who >= 0; int here = p.grounded ? limbAt(p.pos, 1.5f) : -1;
    static std::vector<std::pair<float, vec3>> L; L.clear();
    for (size_t k = 0; k < limbs.size(); k++) { if ((int)k == here) continue; const Limb& l = limbs[k]; vec3 at = l.a + limbDir(l) * (l.len * rnd(.3f, .8f)) - V(0, l.r * .5f, 0), d = delta(at, e); float hd = sqrtf(d.x * d.x + d.z * d.z), D = len(d); if (D > 60 || D < 5 || hd < 2.5f || d.y > hd * 5 || (!p.grounded && d.y < 0) || l.a.y < vy + 5) continue;
        float sc = D * .45f + fabsf(l.a.y - want) * (l.a.y < want ? 1.0f : .25f) + rnd(0, 14); if (have) sc += fabsf(len(delta(at, pl[who].pos)) - 22) * .4f; L.push_back(std::make_pair(sc, at)); }
    for (int t = 0; t < 6 && !L.empty(); t++) { size_t m = 0; for (size_t k = 1; k < L.size(); k++) if (L[k].first < L[m].first) m = k; vec3 at = L[m].second, d = delta(at, e); if (world.trace(e, d * .93f, false, 0) > 1) { out = canon(at); return true; } L[m] = L.back(); L.pop_back(); }
    return false;
}
void jungleBot(int i, float dt) {   // b.wantStance 1: on the way to the branch at b.goal. b.cool: how long before a falling bot does something about it
    static const float E0[3] = { .07f, .045f, .028f }, REACT[3] = { 1.2f, .8f, .5f }, LAG[3] = { 1.1f, .7f, .4f };
    Player& p = pl[i]; Brain& b = p.b; b.senseT -= dt; b.strafeT -= dt; b.modeT -= dt; float vy = voidY(); bool busy = p.hooked || p.flying;
    if (b.senseT <= 0) { b.senseT = .25f + .01f * i; int tg = -1; float bd = 75; vec3 e = eye(p);
        for (int j = 0; j < MAXP; j++) { if (j == i || !pl[j].used || !pl[j].alive) continue; vec3 d = delta(eye(pl[j]) - V(0, .4f, 0), e); float L = len(d) * (j == b.target ? .7f : 1.0f); if (L < bd && world.sees(e, e + d)) { bd = L; tg = j; } }
        if (tg != b.target) { b.target = tg; b.onT = 0; b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); } }
    Cmd c; memset(&c, 0, sizeof c); c.weapon = W_RIFLE; float wy = p.yaw, wp = clampf(p.pitch, -.4f, .3f); bool fire = false; vec3 want = V(0, 0, 0);
    if (playT < .05f) { b.cool = rnd(.3f, 1.6f); b.modeT = rnd(4, 8); b.wantStance = 0; }   // everybody drops for a bit first
    if (busy) { b.hookT += dt; c.hook = b.hookT < 4.5f; c.reel = true; b.wantStance = 0; b.cool = .25f; vec3 d = delta(p.anchor, p.pos); want = V(d.x, 0, d.z); float l = len(want); want = l > .5f ? want * (1 / l) : V(0, 0, 0); }
    else if (p.grounded) {
        b.cool = LAG[skill] * rnd(.7f, 1.5f); float s, sd; int k = limbAt(p.pos, 1.5f, &s, &sd);
        if (k >= 0) { const Limb& l = limbs[k]; vec3 d = limbDir(l), sv = V(d.z, 0, -d.x); if (b.strafeT <= 0) { b.strafeT = rnd(.5f, 1.8f); b.strafe = rnd() < .35f ? 0.0f : rnd() < .5f ? -1.0f : 1.0f; } if (s < 1.8f) b.strafe = 1; if (s > l.len - 1.5f) b.strafe = -1; want = d * (b.strafe * .75f) - sv * clampf(sd * 2.5f, -1, 1); }   // up and down the branch, keeping to its middle
        if (!b.wantStance && (b.modeT <= 0 || (p.pos.y < vy + 13 && b.modeT < 90 && rnd() < dt * 2)) && junglePick(i, b.goal)) { b.wantStance = 1; b.react = 0; } if (b.modeT <= 0) b.modeT = rnd(4, 9);
    } else { b.cool -= dt; if (b.cool <= 0 && !b.wantStance) { if (junglePick(i, b.goal)) { b.wantStance = 1; b.react = 0; } else b.cool = .2f; } }
    if (b.wantStance && !busy) {   // look at the branch, and throw
        vec3 d = delta(b.goal, eye(p)); wy = yawOf(d); wp = pitchOf(d); b.react += dt; if (len(d) > 68 || b.react > 1.4f) { b.wantStance = 0; b.cool = .1f; } else if (fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < .05f) { c.hook = true; b.hookT = 0; }
    } else if (b.target >= 0 && pl[b.target].alive) {
        const Player& q = pl[b.target]; vec3 d = delta(q.pos + V(0, q.grounded ? .25f : .8f, 0), eye(p)); float L = len(d); d = d + q.vel * (L / tmax(1.0f, T(T_J_RSPEED))); b.onT += dt; float k = expf(-dt / (1.1f * T(T_BOTREACT))); b.offY *= k; b.offP *= k; wy = yawOf(d) + b.offY; wp = pitchOf(d) + b.offP;   // at their feet: the branch does the rest
        if (playT > 5 && b.onT > REACT[skill] * T(T_BOTREACT) * .6f && L < 62 && L > 5 && now >= p.nextFire && fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch) < 1.2f / L + .02f) fire = true;
    }
    float mt = (b.wantStance ? 6.5f : 4.0f) * dt; c.yaw = wrapAngle(p.yaw + clampf(wrapAngle(wy - p.yaw), -mt, mt)); c.pitch = clampf(p.pitch + clampf(wp - p.pitch, -mt, mt), -1.4f, 1.4f);
    vec3 f = dirFrom(c.yaw, 0), r = V(cosf(c.yaw), 0, sinf(c.yaw)); c.fwd = dot(want, f); c.side = dot(want, r); move(i, c, dt); p.scoped = p.aiming = false;
    if (fire) { fireRocket(i); b.onT = REACT[skill] * .4f; b.offY += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .7f; b.offP += rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .7f; }
}
