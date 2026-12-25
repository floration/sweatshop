// dark.inl - included inside struct Game (game.h). BLACKOUT: a closed concrete room, revolvers, and no light at all but the muzzle flashes.
// The house lights are on while everyone finds their feet, then they go out, and nobody can fire before that. From there every shot lights
// the whole room for a moment, with real shadows, and shows everyone where you are. One bullet kills. Sudden death: the emergency strobes.
// Who sees what isn't sent: flashes come from the shots, and the lamps are a function of the round's clock, so every machine lights the same room.
static constexpr float DARK_C = 128;   // the middle of the room, x and z (this map is 256 m, so one height sample is one metre)
int darkHalf = 12, darkPulseN = -1; float darkH = 4.2f, darkEndT = 0; bool darkWasOn = true;
struct DLight { vec3 p; float r; vec3 c; float k; };   // k: how bright, for picking the ones that matter

// ---- the room. Everything standing in it sits on whole metres, and the height samples under it hold its height, hidden as a hair's
// breadth below the floor (-0.1 mm a metre): that is the map the shader walks through to throw the shadows (boxShade in common.glsl)
void darkBox(int mesh, float x0, float z0, float x1, float z1, float y0, float y1, bool shade) {
    Prop q = {}; q.mesh = (u8)mesh; q.shape = 3; q.pos = V(DARK_C + (x0 + x1) * .5f, y0, DARK_C + (z0 + z1) * .5f); q.half = V((x1 - x0) * .5f, (y1 - y0) * .5f, (z1 - z0) * .5f); q.scale = mesh == M_CRATE ? (y1 - y0) / 1.3f : 1.0f; q.bound = len(q.half) * 1.15f; world.addProp(q);
    if (shade) for (int z = (int)z0; z <= (int)z1; z++) for (int x = (int)x0; x <= (int)x1; x++) world.h[(z + (int)DARK_C) * HN + x + (int)DARK_C] = -1e-4f * y1;
}
vec3 darkLamp(int k) const { float a = floorf(darkHalf * .5f); return V(DARK_C + ((k == 0 || k == 3) ? -a : a), darkH - .30f, DARK_C + ((k & 2) ? a : -a)); }   // round the room in order
void darkGenerate(u32 seed) {
    World& w = world; mapId = MAP_HILLS; w.seed = seed; w.map = MAP_HILLS; w.props.clear(); w.isl.clear(); w.wires.clear(); w.pools.clear(); for (int i = 0; i < World::BN * World::BN; i++) w.bucket[i].clear();
    for (int i = 0; i < HN * HN; i++) w.h[i] = 0;
    int n = (int)clampf((float)(seed & 15u), 2, MAXP); darkHalf = (int)clampf(floorf((T(T_D_SIZE) + T(T_D_GROW) * (n - 2)) * .5f + .5f), 6, 24); darkH = 4.2f; darkEndT = 0; darkPulseN = -1; darkWasOn = true; const float h = (float)darkHalf;
    for (float a = -h; a < h; a += 8) { float b = tmin(a + 8, h);   // the shell, in pieces small enough for the collision grid
        darkBox(M_BLOCK, a, -h - 1, b, -h, 0, darkH, false); darkBox(M_BLOCK, a, h, b, h + 1, 0, darkH, false); darkBox(M_BLOCK, -h - 1, a, -h, b, 0, darkH, false); darkBox(M_BLOCK, h, a, h + 1, b, 0, darkH, false);
        for (float c = -h; c < h; c += 8) darkBox(M_BLOCK, a, c, b, tmin(c + 8, h), darkH, darkH + .5f, false); }
    u32 r = seed * 2654435761u + 40503u; if (!r) r = 1; struct Rc { int x0, z0, x1, z1; }; std::vector<Rc> put; int want = (int)(4 * h * h * T(T_D_STUFF) / 100), la = (int)floorf(h * .5f);
    for (int tries = 0; tries < 600 && (int)put.size() < want; tries++) {   // pillars, short walls and crates, always two clear metres apart
        float u = rnd01(r); int kind = u < .30f ? 0 : u < .55f ? 1 : u < .85f ? 2 : 3, sx = kind == 3 ? 1 : 2, sz = sx; if (kind == 1) { sx = 1; sz = 3 + (int)(rnd32(r) % 3); if (rnd01(r) < .5f) { int t = sx; sx = sz; sz = t; } }
        int lo = -darkHalf + 2, spanX = 2 * darkHalf - 4 - sx, spanZ = 2 * darkHalf - 4 - sz; if (spanX < 1 || spanZ < 1) continue; Rc q; q.x0 = lo + (int)(rnd32(r) % (u32)(spanX + 1)); q.z0 = lo + (int)(rnd32(r) % (u32)(spanZ + 1)); q.x1 = q.x0 + sx; q.z1 = q.z0 + sz;
        bool ok = true; for (size_t k = 0; k < put.size() && ok; k++) ok = q.x1 + 2 <= put[k].x0 || put[k].x1 + 2 <= q.x0 || q.z1 + 2 <= put[k].z0 || put[k].z1 + 2 <= q.z0;
        for (int k = 0; k < 4 && ok; k++) { int lx = (k & 1) ? la : -la, lz = (k & 2) ? la : -la; ok = q.x1 < lx || q.x0 > lx || q.z1 < lz || q.z0 > lz; }   // never up against a lamp
        if (!ok) continue; put.push_back(q); darkBox(kind >= 2 ? M_CRATE : M_BLOCK, (float)q.x0, (float)q.z0, (float)q.x1, (float)q.z1, 0, kind == 2 ? 2.0f : kind == 3 ? 1.0f : darkH, true);
    }
}
vec3 darkSpawn(int self) const {   // evenly round the walls, the first spot decided by the seed
    float L = darkHalf - 1.1f, u = fmodf((slotOf(self) + (roundSeed >> 4 & 255) / 256.0f) / usedCount(), 1.0f) * 4; int s = (int)u; float f = (u - s) * 2 * L - L;
    return V(DARK_C + (s == 0 ? f : s == 1 ? L : s == 2 ? -f : -L), 0, DARK_C + (s == 0 ? -L : s == 1 ? f : s == 2 ? L : -f));
}

// ---- the light
bool darkLive() const { return rstate == RS_PLAY && playT >= T(T_D_LIGHTS); }   // the lamps are out: now you may shoot
float darkHouse() const {   // the house lights, 0..1: on at the start, a stutter, out; and back on when it's over, so you can see what happened
    auto stutter = [&](float t) { return (hash2((int)(t * 17), roundNo, 5) & 1) ? 1.0f : .08f; };
    if (rstate == RS_RESULT || rstate == RS_MATCHEND) return darkEndT < .3f ? 0.0f : darkEndT < .9f ? stutter(darkEndT) : 1.0f;
    if (rstate != RS_PLAY) return 1; float l = T(T_D_LIGHTS) - playT; return l <= 0 ? 0.0f : l < .45f ? stutter(playT) : 1.0f;
}
float darkPulse(int& n) const {   // sudden death: one emergency lamp at a time, faster and faster
    n = -1; if (rstate != RS_PLAY) return 0; float s = suddenT(); if (s <= 0) return 0; float m = T(T_D_STROBE), N = m * (s < 37.5f ? .5f * s + .02f * s * s : 46.875f + 2 * (s - 37.5f)), rate = m * tmin(2.0f, .5f + .04f * s);
    n = (int)N; return expf(-(N - n) / tmax(.05f, rate) * 5);
}
static float flashK(float age) { return expf(-age * 16) + .30f * expf(-age * 5); }   // the bang, then what's left on your eyes
int darkLights(DLight* o, int mx) const {   // the brightest few, brightest first
    int n = 0; auto put = [&](vec3 p, float r, vec3 c, float k) { if (k < .004f) return; int i = n < mx ? n++ : mx; if (i == mx) { if (o[mx - 1].k >= k) return; i = mx - 1; } while (i > 0 && o[i - 1].k < k) { o[i] = o[i - 1]; i--; } DLight l = { p, r, c * k, k }; o[i] = l; };
    float hs = darkHouse(); if (hs > 0) for (int k = 0; k < 4; k++) put(darkLamp(k), 26, V(.84f, .92f, .86f), hs * 1.25f);
    int pn; float pk = darkPulse(pn); if (pn >= 0) put(darkLamp(pn & 3), 34, V(1.7f, .20f, .12f), pk * .75f);
    for (size_t i = 0; i < flashes.size(); i++) put(flashes[i].p, 48, V(1.5f, 1.04f, .62f), flashes[i].size * flashK(flashes[i].age) * T(T_D_FLASH));
    return n;
}
float darkLit(vec3 at) const {   // how well lit a spot is, for the bots: they see by the same light you do
    DLight l[8]; int n = darkLights(l, 8); float s = 0; for (int i = 0; i < n; i++) { float a = tmax(0.0f, 1 - len(l[i].p - at) / l[i].r); a = a * a * l[i].k; if (a > .02f && world.sees(at, l[i].p)) s += a; } return s;
}
void darkStep(float dt) {
    darkEndT = rstate == RS_RESULT || rstate == RS_MATCHEND ? darkEndT + dt : 0.0f; bool on = darkHouse() > .5f;
    if (on != darkWasOn) { darkWasOn = on; if (au && rstate != RS_INTRO) { au->ui(S_THUD, on ? .35f : .8f, on ? 1.5f : .7f); if (!on) au->ui(S_MAGOUT, .4f, .5f); else au->ui(S_ZAP, .12f, 1.6f); } }   // a breaker thrown
    int n; darkPulse(n); if (n != darkPulseN) { darkPulseN = n; if (n >= 0) sound(S_BUZZ, darkLamp(n & 3), .8f, 14, .5f); }
}

// ---- people
void darkKeep(int i) {   // the ceiling is low enough to bang your head on
    Player& p = pl[i]; float top = darkH - 1.85f, h = darkHalf - .34f; if (p.pos.y > top) { p.pos.y = top; p.vel.y = tmin(p.vel.y, 0.0f); } p.pos.x = clampf(p.pos.x, DARK_C - h, DARK_C + h); p.pos.z = clampf(p.pos.z, DARK_C - h, DARK_C + h);
}
void darkMove(int i, Cmd c, float dt) {
    c.hook = c.reel = c.ski = false; c.weapon = W_REVOLVER; c.stance = tmin(c.stance, 1); float l = sqrtf(c.fwd * c.fwd + c.side * c.side), k = T(T_D_WALK) / tmax(1.0f, T(T_M_WALK)); if (l > 1) k /= l; if (c.stance) k = 1 / tmax(1.0f, l); c.fwd *= k; c.side *= k;
    move(i, c, dt); darkKeep(i);
}
void darkLocal(int i, const Cmd& c, float dt) {
    Player& p = pl[i]; darkMove(i, c, dt); bool trig = c.fire && !p.fireLatch; if (!c.fire) p.fireLatch = false; if (!trig || !darkLive()) return;
    p.fireLatch = true; if (tryFire(i, 0)) { recoil += WPN[p.weapon].kick * (p.stanceF > .5f ? .8f : 1.0f); recoilYaw += WPN[p.weapon].kick * rnd(-.35f, .35f); shake = tmax(shake, .6f); }
}
void darkNotice(int i, int j, vec3 at, float err) {   // a bot learns where somebody is, or was
    Brain& b = pl[i].b; static const float E0[3] = { .10f, .065f, .035f }, REACT[3] = { .30f, .20f, .12f };
    if (b.target != j || b.lostT > .7f) { b.onT = 0; b.react = REACT[skill] * T(T_BOTREACT) * rnd(.7f, 1.5f); b.offY = rnd(-1, 1) * E0[skill] * T(T_BOTAIM); b.offP = rnd(-1, 1) * E0[skill] * T(T_BOTAIM) * .5f; b.strafe = rnd() < .5f ? -1.0f : 1.0f; }
    b.target = j; b.lostT = 0; b.lastSeen = at + V(rnd(-err, err), 0, rnd(-err, err));
}
void darkHear(int i, int owner, vec3 from) {   // a shot goes off: everyone knows roughly where, unless they're busy with somebody else
    Player& p = pl[i]; float d = len(from - p.pos); if (p.b.target >= 0 && p.b.lostT < .4f && rnd() < .7f) return; if (rnd() < .2f) return; darkNotice(i, owner, V(from.x, pl[owner].pos.y, from.z), .3f + d * .06f);
}
void darkBot(int i, float dt) {
    static const float MEM[3] = { .9f, 1.3f, 1.7f }, TAU[3] = { .35f, .25f, .16f }; Player& p = pl[i]; Brain& b = p.b; vec3 e = eye(p), f0 = dirFrom(p.yaw, p.pitch); Cmd c; memset(&c, 0, sizeof c); b.senseT -= dt; b.modeT -= dt; b.cool -= dt; b.lostT += dt; b.onT += dt; b.strafeT -= dt; bool live = darkLive();
    if (b.target >= 0 && (!pl[b.target].used || !pl[b.target].alive)) b.target = -1;
    if (b.senseT <= 0) { b.senseT = .1f + .003f * i; int best = -1; float bd = 1e9f, err = 0;
        if (live) for (int j = 0; j < MAXP; j++) { const Player& q = pl[j]; if (j == i || !q.used || !q.alive) continue; vec3 at = q.pos + V(0, 1.0f - .3f * q.stanceF, 0), d = at - e; float L = len(d), er = -1;
            if (L < 1.7f) er = .15f;   // close enough to hear them breathe
            else if (dot(d, f0) > .5f * L && darkLit(at) > .09f && world.sees(e, at)) er = .05f + .012f * L;   // in view, and there's light on them
            else if (q.grounded && len(q.vel) > 3 && L < 9 && b.lostT > .8f && rnd() < .10f) er = .5f + L * .12f;   // footsteps
            if (er >= 0 && L < bd) { bd = L; best = j; err = er; } }
        if (best >= 0) darkNotice(i, best, pl[best].pos, err); }
    float wy = p.yaw, wp = 0, turn = 3.5f; bool fire = false;
    if (live && b.target >= 0 && b.lostT < MEM[skill]) {   // shoot at where they were
        vec3 at = b.lastSeen + V(0, 1.0f, 0), d = at - e; float L = len(d), k = expf(-dt / (TAU[skill] * T(T_BOTREACT))); b.offY *= k; b.offP *= k; wy = yawOf(d) + b.offY; wp = pitchOf(d) + b.offP; turn = 8;
        float er = fabsf(wrapAngle(wy - p.yaw)) + fabsf(wp - p.pitch); fire = b.onT > b.react && er < .03f + .15f / tmax(L, 1.0f) && now >= p.nextFire && world.sees(e, at);
        if (b.strafeT < 0) { b.strafe = -b.strafe; b.strafeT = rnd(.5f, 1.3f); } c.side = b.strafe; c.fwd = L > 7 ? .5f : L < 3 ? -.4f : 0.0f;
    } else {   // feel your way about, quietly or not, and now and then waste a bullet to have a look
        vec3 d = b.goal - p.pos; d.y = 0; if (len(d) < 1.2f || b.modeT <= 0) { float h = darkHalf - 1.5f; for (int k = 0; k < 10; k++) { b.goal = V(DARK_C + rnd(-h, h), 0, DARK_C + rnd(-h, h)); d = b.goal - p.pos; d.y = 0; if (len(d) > 4 && world.sees(p.pos + V(0, .6f, 0), b.goal + V(0, .6f, 0))) break; } b.modeT = len(d) / 3 + 1.5f; b.wantStance = rnd() < .4f ? 1 : 0; }
        wy = yawOf(d) + sinf(now * .8f + i * 2) * .7f; float df = wrapAngle(yawOf(d) - p.yaw); c.fwd = cosf(df); c.side = sinf(df); c.stance = b.wantStance;
        if (p.ammo[W_REVOLVER] <= 2) c.reload = true; else if (live && b.cool < 0 && rnd() < dt * .22f) { fire = true; b.cool = rnd(2.5f, 6); }
        b.stuckT += dt; if (b.stuckT > .8f) { b.stuckT = 0; if (len(p.pos - b.last) < .5f) b.modeT = 0; b.last = p.pos; }
    }
    float mt = turn * dt, g = 1 - expf(-14 * dt); c.yaw = p.yaw + clampf(wrapAngle(wy - p.yaw) * g, -mt, mt); c.pitch = p.pitch + clampf((wp - p.pitch) * g, -mt, mt); darkMove(i, c, dt);
    if (fire && tryFire(i, 0)) { b.offY += rnd(-1, 1) * .03f; b.offP += rnd(0, 1) * .03f; b.onT = b.react - .15f; if (b.cool < 1.5f) b.cool = 1.5f; }
}
