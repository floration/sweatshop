// fly.inc - part of Game (game.h): under the canopy. The hands, the gates, the landing, and the landing somebody else does. How the canopy flies is in canopy.h.

Canopy can = {}; bool flareOk = false, autoLanded = false; float skipT = 0, stallCool = 0;      // flareOk: he has let go of the button since the handle. skipT: the black between the sky and the ground
int canSq() const { return CAN_SQFT[set.canopy]; }
static constexpr float PULL_ROOM = 230, PULL_GOOD = 450, PULL_HIGH = 850;      // meters over the ground: an opening takes 120 to 190 of them

// what the keys do to his hands. A and D: a toggle all the way down, carefully with Shift. Shift with W or S: the front or the rear risers, and with A or D only the one on that side
CanIn hands(const Input& in, bool ready = false) const {
    CanIn c; memset(&c, 0, sizeof c); const float x = clampf(in.steer, -1, 1), y = clampf(in.pitch, -1, 1), r = tmax(x, 0.0f), l = tmax(-x, 0.0f), turn = fabsf(x);
    if (in.actHeld && (flareOk || ready)) { c.tog[0] = 1 - 0.25f * r; c.tog[1] = 1 - 0.25f * l; return c; }
    if (y > 0.3f && (in.tuck || turn < 0.2f)) { const float k = in.tuck ? y : 0.55f * y; c.fr[0] = k * (1 - 0.85f * r); c.fr[1] = k * (1 - 0.85f * l); return c; }
    if (in.tuck && y < -0.3f) { c.rr[0] = -y * lerpf(0.65f, 1.0f, l) * (1 - 0.95f * r); c.rr[1] = -y * lerpf(0.65f, 1.0f, r) * (1 - 0.95f * l); return c; }
    const float pull = in.tuck ? 0.38f : 0.92f, both = y < -0.3f ? -0.70f * y : 0.0f; c.tog[0] = both; c.tog[1] = both;
    if (both > 0) { c.tog[0] = lerpf(both, 0.95f, l) - 0.30f * r; c.tog[1] = lerpf(both, 0.95f, r) - 0.30f * l; } else { c.tog[0] = pull * l; c.tog[1] = pull * r; } return c; }

void canopyTick(float dt, const Input& in) {
    jumpT += dt; prevPos = pos; const Level& lvl = L(); hangTick(dt); for (float& g : gotT) g = tmax(0.0f, g - dt); if (!in.actHeld && can.flying) flareOk = true;
    if (can.flying && (set.autoLand || in.confirm)) { landForHim(); return; }
    CanIn c = hands(in); const bool was = can.flying;
    if (twist > 0) { memset(&c, 0, sizeof c); if (can.flying) { twist -= dt; c.tog[twist > 1.6f] = 0.22f; if (twist <= 0) pop("KICKED OUT OF THE TWISTS", C4(0.6f, 1, 0.6f)); } }
    can.step(c, lvl.wind, dt); pos = can.pos; vel = can.vel; yaw = can.yaw(); bank = can.bank; open = can.fill; brakes = (can.at.tog[0] + can.at.tog[1]) * 0.5f; front = (can.at.fr[0] + can.at.fr[1]) * 0.5f; steerS = can.at.tog[1] - can.at.tog[0]; flareT = in.actHeld && flareOk ? flareT + dt : 0; if (flareT > 0 && agl() < 25) flareDone = true;
    if (!was && can.flying) { A->play(S_LAND, 0.35f, 1.4f); shake = tmax(shake, 0.25f); }
    stallCool = tmax(0.0f, stallCool - dt); if (can.flying && can.stow <= 0 && can.stall > 0.6f && stallCool <= 0 && tmax(tmin(can.at.tog[0], can.at.tog[1]), tmin(can.at.rr[0], can.at.rr[1])) > 0.5f) { stallCool = 3; pop("STALLED! LET THEM UP", C4(1, 0.4f, 0.3f), 1); A->play(S_HARD, 0.45f, 1.2f); shake = tmax(shake, 0.4f); }
    checkFinds();
    for (Ring& g : rings) { if (!g.gate || g.state) continue;
        float s0 = dot(prevPos - g.p, g.n), s1 = dot(pos - g.p, g.n);
        if ((s0 < 0) != (s1 < 0)) { float t = s0 / (s0 - s1); vec3 cp = prevPos + (pos - prevPos) * t; if (len(cp - g.p) <= g.r) { g.state = 1; g.flash = 1; gatesHit++; gatePts += 150; score += 150; pop("GATE +150", C4(1, 0.6f, 0.9f)); A->play(S_GATE, 0.55f); if (gatesHit == lvl.gates) { gatePts += 200; score += 200; pop("ALL GATES +200", C4(1, 0.85f, 0.3f)); A->play(S_GOLD, 0.5f); } } }
        if (botOn && (s0 < 0) != (s1 < 0) && !g.state && len(pos - g.p) < 160) LOG("      past gate %d: %+.0f side %+.0f up, heading off %.0f", (int)(&g - &rings[0]) + 1, dot(pos - g.p, cross(g.n, V(0, 1, 0))), pos.y - g.p.y, acosf(clampf(dot(norm(flat(vel)), g.n), -1, 1)) * 57.3f);
        if (pos.y < g.p.y - g.r - 30 && g.state == 0) { g.state = 2; g.flash = 1; pop("GATE MISSED", C4(1, 0.4f, 0.4f)); A->play(S_MISS, 0.3f); } }
    if (world.hitTree(pos, 0.6f)) { pos.y = tmax(pos.y, world.ground(pos.x, pos.z)); land(false, false, true); return; }
    bool water = false, roof = false; const float gnd = world.ground(pos.x, pos.z, &water, &roof), prevGnd = world.ground(prevPos.x, prevPos.z);
    if (pos.y <= gnd) { const bool sideHit = roof && prevPos.y < gnd - 2.5f && prevGnd < gnd - 2.5f; pos.y = gnd; land(water, sideHit); } }

// he has flown what he came for: straight to the ground, standing next to the target. Everything from the air counts, nothing about the landing does
void landForHim() {
    const vec3 pad = world.padFor(pos), h = norm(flat(pos - pad) + world.out * 0.01f); vec3 q = pad - h * 1.5f; q.y = world.ground(q.x, q.z); pos = prevPos = q; vel = V(0, 0, 0); autoLanded = true; landSink = 0; landDist = 999; landPts = accPts = timePts = 0; bank = 0; twist = 0; ph = P_LANDED; phT = 0; skipT = 0.55f; for (Ring& g : rings) if (g.gate && !g.state) g.state = 3;
    camOff = V(cosf(yaw + 2.4f) * 11, 4.5f, sinf(yaw + 2.4f) * 11); lookOff = V(0, 1, 0); drone.reset(pos, yaw); pop("LANDED FOR YOU", C4(0.6f, 1, 0.6f), 1); A->play(S_LAND, 0.5f); }

// the gates: not in a row down to the target but a course back and forth across the slope below the last cliff, with half a turn after every one of them.
// It is laid out along a line a canopy can really fly, and every gate hangs where that line has come down to by then
void makeCourse() {
    const Level& lvl = L(); rings.clear(); nFree = (int)world.finds.size(); const int ng = lvl.gates; if (!ng) return; const float sg = hashf(3, 4, lvl.seed) < 0.5f ? -1.0f : 1.0f, a0 = world.outAt(world.lastEdge() + world.LAST + 2) + 40;
    // he comes out of the last cliff anywhere from 340 m left to 340 m right, so the first one is far enough out and down for everybody
    const float room = world.edgeA - a0, top = world.LAST + 125, end = 92;
    for (int i = 0; i < ng; i++) {      // the first one straight ahead, then left, right, left, always across, and the last one out of a turn toward the target
        const float side = i & 1 ? sg : -sg, t = i / (float)(ng - 1); const bool first = i == 0, last = i == ng - 1; const float a = a0 + room * lerpf(0.22f, 0.76f, t) + (first || last ? 0 : (hashf(i, 8, lvl.seed) - 0.5f) * 24), b = first ? sg * -25 : last ? side * 35 : side * lerpf(60, 85, hashf(i, 9, lvl.seed));
        vec3 p = world.out * (a - world.edgeA) + world.side * b, dir = first ? world.out : last ? norm(world.out + world.side * (-side * 0.6f)) : norm(world.side * side + world.out * (hashf(i, 10, lvl.seed) * 0.5f - 0.35f));
        p.y = tmax(world.targetY + lerpf(top, end, t), world.ground(p.x, p.z) + 48); Ring r; memset(&r, 0, sizeof r); r.p = p; r.n = dir; r.r = 22; r.gate = true; r.stage = i; rings.push_back(r); } }

float flareAt() const { return 0.6f + 0.66f * tmax(-vel.y, 0.0f); }      // how high over the ground the toggles have to go down, for how fast he sinks
bool pullNow() const { return !onCourse() && (agl() > PULL_ROOM || outBy() > world.outAt(world.lastEdge()) + 12); }      // the bots: clear of the last cliff

// ---- the bot under a canopy. The shortest way to a place that ends in a given direction is a turn, a straight line and another turn. When he is too
// high for it he flies out farther before he turns in, and when that isn't enough he spirals
struct Way2 { float l, turn; };      // how long it is all in all, and how far the first turn goes, right positive
static Way2 wayTo(vec3 p, float h0, vec3 q, float h1, float R) {
    Way2 best = { 1e9f, 0 }; auto m = [](float a) { a = fmodf(a, 2 * PI); return a < 0 ? a + 2 * PI : a; }; auto rt = [](float h) { return V(cosf(h), 0, sinf(h)); };
    for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) {      // which way around the first and the last turn go
        const vec3 c0 = p + rt(h0) * (a * R), c1 = q + rt(h1) * (b * R), d = flat(c1 - c0); const float l = len(d); if (l < 1e-3f && a != b) continue; float h = l > 1e-3f ? yawOf(d) : h0, s = l;
        if (a != b) { if (l < 2 * R) continue; h += a * asinf(2 * R / l); s = sqrtf(tmax(l * l - 4 * R * R, 0.0f)); }
        float t0 = m(a * (h - h0)), t1 = m(b * (h1 - h)); if (t0 > 2 * PI - 0.06f) t0 = 0; if (t1 > 2 * PI - 0.06f) t1 = 0; const float all = R * (t0 + t1) + s; if (all < best.l) best = { all, a * t0 }; }
    return best; }
// a plan: spin around first, go out to D meters before the place, turn in and fly through it, with the front risers down, hands off or a little brake on the straights.
// Every two seconds he tries a handful of them on a copy of the canopy, all the way to the place, and flies the one that ends closest
struct Plan { float D = 60, spin = 0, dir = 1; int mode = 0; bool final = false; float cost = 1e9f; };
struct Mark { vec3 p, n; bool gate; };
Input flyPlan(const Canopy& c, Plan& P, const Mark& m, float ag, float dt) const {
    Input in; memset(&in, 0, sizeof in); const float v0 = 13.7f * sqrtf(170.0f / c.sq), R = 7 + v0 * v0 * 0.13f, heavy = clampf(c.loading() - 1.1f, 0, 0.9f), rate = -dot(c.w, V(0, 1, 0)), hd = yawOf(flat(c.vel)), hn = yawOf(m.n), s = dot(flat(c.pos - m.p), m.n);
    if (!m.gate && ag < 0.6f + 0.66f * tmax(-c.vel.y, 0.0f)) { in.actHeld = true; return in; } if (P.spin > 0) { P.spin -= tmax(rate * P.dir, 0.0f) * dt; in.steer = P.dir; if (ag < 85 + 70 * heavy) P.spin = 0; return in; }
    const vec3 lat = flat(c.pos - m.p) - m.n * s; if (!P.final && s < -4 && s > -P.D - 20 && len(lat) < 14 && fabsf(wrapAngle(hn - hd)) < 0.7f) P.final = true; if (P.final && s > 4 && m.gate) P.final = false;
    const float turn = P.final ? wrapAngle(yawOf(flat(m.p + m.n * tmin(s + 38, m.gate ? 30.0f : 200.0f) - c.pos)) - hd) : wayTo(c.pos, hd, m.p - m.n * P.D, hn, R).turn, full = v0 / R, want = clampf(turn * 1.3f, -full, full);
    in.steer = clampf(want / full * 0.62f + (want - rate) * 1.1f, -1, 1); if (fabsf(in.steer) < 0.03f) in.steer = 0; const bool low = !m.gate && ag < 45 + 60 * heavy;
    if (!low && P.mode && fabsf(turn) < 0.25f) { if (P.mode == 1) { in.tuck = true; in.pitch = 1; in.steer *= 0.6f; } else in.pitch = -0.36f; } if (low) { const float k = 0.42f - 0.26f * heavy; in.steer = clampf(in.steer, -k, k); if (ag < 24 + 24 * heavy) in.steer = clampf(turn * 0.5f - c.bank * 0.7f, -0.3f, 0.3f); } return in; }
float tryPlan(Plan P, const Mark& m) const {      // how many meters it misses by
    Canopy c = can; const float dt = 1 / 30.0f; const vec3 wind = L().wind; const vec3 wall = world.out * (world.sheer ? -1e9f : world.outAt(world.lastEdge() + world.LAST) + 12 - world.edgeA); const float edge = dot(wall, world.out); float ag = 999, s0 = dot(c.pos - m.p, m.n);
    for (int i = 0; i < 30 * 55; i++) { if (i % 6 == 0 || ag < 15) { ag = c.pos.y - world.ground(c.pos.x, c.pos.z); if (ag < 3 && m.gate) return 900; } if (dot(c.pos, world.out) < edge && i > 60) return 800; const Input in = flyPlan(c, P, m, ag, dt); const CanIn h = hands(in, true); for (int k = 0; k < 4; k++) c.sub(h, wind, dt / 4);
        if (!m.gate) { if (ag < 0.2f) { return len2d(c.pos - m.p) * (len2d(c.pos - m.p) > 200 ? 3.0f : 1.0f) + (-c.vel.y > 3 ? 200 : 0) + (fabsf(c.bank) > 0.35f ? 60 : 0); } if (ag < 15 && world.hitTree(c.pos, 1)) return 700; continue; }
        const float s = dot(c.pos - m.p, m.n); if (s0 < 0 && s >= 0 && len2d(c.pos - m.p) < 60) return len(c.pos - m.p); s0 = s; if (c.pos.y < m.p.y - 22) return 100 + len2d(c.pos - m.p); }
    return m.gate ? 950 : 400 + len2d(c.pos - m.p); }
Plan plan1; int botGate = -2; float botWait = 0; vec3 botIn = V(0, 0, -1);      // botIn: which way he lands, into the wind
Mark markFor(int gi) { if (gi >= 0) return { rings[gi].p, rings[gi].n, true }; return { world.padFor(pos), botIn, false }; }
Input canopyBot() {
    Input in; memset(&in, 0, sizeof in); if (!can.flying || twist > 0) { botGate = -2; return in; } int gi = -1; for (int i = 0; i < (int)rings.size() && gi < 0; i++) if (rings[i].gate && !rings[i].state && pos.y > rings[i].p.y - 14) gi = i;
    botWait -= 1 / 60.0f; const bool other = gi != botGate && !(botGate > gi && gi >= 0); if (gi < 0 && botGate != -1) { const vec3 w = flat(L().wind); botIn = len(w) > 1.5f ? norm(-w) : dirFrom(yaw, 0); }
    if ((other || botWait <= 0) && (gi >= 0 || agl() > 30)) { botWait = 2; Plan top; int at = gi; for (int g = gi; ; g++) { const Mark m = markFor(g); Plan b; auto go = [&](Plan P) { P.cost = tryPlan(P, m); if (P.cost < b.cost) b = P; };
            if (!other && g == botGate) { go(plan1); for (float d : { -14.0f, 14.0f }) { Plan q = plan1; if (!q.final) { q.D = tmax(q.D + d, 20.0f); go(q); } } for (int k = 0; k < 3; k++) if (k != plan1.mode) { Plan q = plan1; q.mode = k; go(q); } }
            if (b.cost > 12) for (int k = 0; k < 3; k++) for (float d : { 22.0f, 50.0f, 85.0f, 130.0f, 190.0f }) { Plan q; q.D = d; q.mode = k; go(q); if (k < 2 && d < 100 && b.cost > 9) for (float t : { 0.55f, 1.0f, 2.0f }) for (float side : { -1.0f, 1.0f }) { Plan r = q; r.spin = t * 2 * PI; r.dir = side; go(r); } if (b.cost < 5) break; }
            if (b.cost < top.cost) { top = b; at = g; } if (top.cost < 16 || g < 0 || g + 1 >= (int)rings.size()) break; }
        plan1 = top; botGate = at; }
    return flyPlan(can, plan1, markFor(botGate), agl(), 1 / 60.0f); }

// ------------------------------------------------------------------ the picture: still plain boxes on purpose, until it flies the way it should
void canFrame(vec3& u, vec3& f, vec3& s) const { u = can.u; f = can.f; s = can.s; }
void drawCanopy(Mesh& M, bool collapsed) {
    const Level& lvl = L(); const vec3 up0 = V(0, 1, 0); const float k = sqrtf(tmax(can.S, 1.0f) / 15.8f);
    if (collapsed) { vec3 h = dirFrom(yaw, 0), S0 = V(cosf(yaw), 0, sinf(yaw));   // lying on the ground behind him
        for (int i = 0; i < 7; i++) { float a = (i - 3) * 0.45f; vec3 c = pos - h * (3.2f + 0.5f * cosf(a * 2)) + S0 * ((i - 3) * 0.55f * k) + V(0, 0.1f + 0.12f * (i & 1), 0); vec3 ax = norm(S0 * cosf(a) + h * sinf(a)); M.box(c, ax * (0.42f * k), V(0, 0.1f + 0.05f * (i % 3), 0), norm(cross(up0, ax)) * (0.9f * k), (i & 1) ? lvl.canB : lvl.canA, M_FLAT); } return; }
    vec3 u, f, s; canFrame(u, f, s); const vec3 hip = pos + up0 * 1.0f; vec3 sh[2] = { hip + u * 0.95f - s * 0.24f, hip + u * 0.95f + s * 0.24f }; const float L0 = can.line * lerpf(0.35f, 1.0f, can.bag);
    if (can.bag < 1) {   // the bag on its lines behind the small one that pulls it out
        vec3 c = hip + u * L0; M.box(c, s * 0.24f, u * 0.16f, f * 0.2f, V(0.12f, 0.13f, 0.17f), M_FLAT); M.rod(c, c + u * 2.2f, 0.02f, V(0.8f, 0.8f, 0.75f), M_FLAT | M_UNLIT); M.box(c + u * 2.4f, s * 0.4f, u * 0.16f, f * 0.4f, lvl.canA, M_FLAT); for (int i = 0; i < 2; i++) M.rod(sh[i], c, 0.02f, V(0.85f, 0.85f, 0.8f), M_FLAT | M_UNLIT); return; }
    const float fl = can.fill, wide = lerpf(0.13f, 0.30f, smooth(0, 0.55f, fl)) + 0.70f * smooth(0.55f, 1.0f, fl), deep = lerpf(0.55f, 1.0f, smooth(0.1f, 0.8f, fl)), slide = lerpf(0.97f, 0.12f, smooth(0.50f, 0.98f, fl)), flap = (1 - smooth(0.7f, 1.0f, fl)) * 0.16f; const int N = 9; const float half = can.span * 0.5f * 0.80f / can.line; vec3 e[2][2];
    for (int i = 0; i < N; i++) {
        const float x = (i - (N - 1) * 0.5f) / (N * 0.5f), a = x * half * wide, tw = clampf(0.5f + 1.6f * x, 0, 1), out = smooth(0.0f, 0.55f, fabsf(x)), tog = tmax(lerpf(can.at.tog[0], can.at.tog[1], tw), 0.42f * can.stow) * lerpf(0.5f, 1.0f, out), fr = lerpf(can.at.fr[0], can.at.fr[1], tw), rr = lerpf(can.at.rr[0], can.at.rr[1], tw), tip = Canopy::RIG + 0.12f * fr - 0.10f * rr;
        vec3 n = u * cosf(a) + s * sinf(a), t = s * cosf(a) - u * sinf(a), c = f * cosf(tip) - n * sinf(tip), up = n * cosf(tip) + f * sinf(tip); const float wob = flap * sinf(now * 23 + i * 1.7f) + 0.012f * sinf(now * 9 + i); const vec3 mid = hip + n * (L0 + wob * 2); const float w2 = can.span * 0.5f / N * wide * 1.02f, ch = can.chord * 0.5f * deep; const vec3 col = (i & 1) ? lvl.canB : lvl.canA;
        M.box(mid + c * (ch * 0.26f), t * w2, up * (0.085f * can.chord * lerpf(0.45f, 1, fl)), c * (ch * 0.74f), col, M_FLAT);      // the front three quarters
        const float dn = 0.15f + 0.95f * tog + 0.25f * rr; const vec3 hinge = mid - c * (ch * 0.48f), bk = norm(c * -cosf(dn) - up * sinf(dn)); M.box(hinge + bk * (ch * 0.26f), t * w2, norm(cross(t, bk)) * (0.045f * can.chord), bk * (ch * 0.27f), col * 0.92f, M_FLAT);      // the back edge, that the toggles pull down
        if (i == 0 || i == 2 || i == 4 || i == 6 || i == 8) { const int side = i < 4 ? 0 : i > 4 ? 1 : 2; for (int fb = 0; fb < 2; fb++) { const vec3 lp = mid - up * (0.07f * can.chord) + c * (ch * (fb ? 0.75f : -0.42f)); const vec3 from = sh[side == 2 ? fb : side]; M.rod(from, lp, 0.014f, V(0.85f, 0.85f, 0.8f), M_FLAT | M_UNLIT); } }
        if (i == 0 || i == N - 1) { const int q = i ? 1 : 0; const vec3 tail = hinge + bk * (ch * 0.5f); M.rod(sh[q] + f * -0.05f, tail, 0.012f, V(1, 0.85f, 0.3f), M_FLAT | M_UNLIT); }      // the steering lines
    }
    { const vec3 c = hip + u * tmax(L0 * slide, 1.02f); const float r = lerpf(0.75f, 0.28f, smooth(0.5f, 1, fl)); M.box(c, s * r, u * 0.02f, f * (r * 0.7f), lvl.canB * 0.8f, M_FLAT); } }      // the slider, coming down the lines
void drawHanging(Mesh& M) {      // him in the harness: he hangs along the lines, and his hands are where the controls are
    vec3 u, f, s; canFrame(u, f, s); float tw = twist > 0 ? sinf(now * 5) * 1.1f * smooth(0, 1, twist) : 0; { const vec3 f1 = f * cosf(tw) + s * sinf(tw); f = f1; s = cross(f, u); } const vec3 c = pos + V(0, 1.0f, 0), suit = set.suit ? V(0.16f, 0.36f, 0.66f) : V(0.85f, 0.38f, 0.16f), trim = V(0.15f, 0.21f, 0.31f), skin = V(0.9f, 0.7f, 0.55f);
    M.box(c, u * 0.32f, s * 0.2f, f * 0.12f, suit, M_FLAT); M.box(c - f * 0.17f + u * 0.04f, u * 0.24f, s * 0.16f, f * 0.06f, trim, M_FLAT); M.box(c + u * 0.52f, u * 0.13f, s * 0.12f, f * 0.13f, V(0.9f, 0.88f, 0.84f), M_FLAT); M.box(c + u * 0.52f + f * 0.11f, u * 0.05f, s * 0.09f, f * 0.03f, V(0.1f, 0.12f, 0.2f), M_FLAT);
    const float lift = flareT > 0 && agl() < 6 ? 0.5f : 0.12f; for (int k = 0; k < 2; k++) { const float sg = k ? 1.0f : -1.0f, tg = can.at.tog[k], ri = tmax(can.at.fr[k], can.at.rr[k]), fw = can.at.fr[k] - can.at.rr[k]; const vec3 a0 = c + u * 0.26f + s * (sg * 0.2f), hand = c + s * (sg * lerpf(0.26f, 0.34f, tg)) + u * lerpf(0.86f - 0.22f * ri, -0.16f, tg) + f * (0.05f + 0.10f * fw + 0.10f * tg), hip = c - u * 0.3f + s * (sg * 0.1f), ld = norm(-u + f * lift + s * (sg * 0.08f));
        M.rod(c + u * 0.24f + s * (sg * 0.15f) - f * 0.02f, c + u * 0.96f + can.s * (sg * 0.24f), 0.035f, trim, M_FLAT);      // the riser: from the harness on his shoulder up to where the lines start
        const vec3 el = (a0 + hand) * 0.5f + s * (sg * 0.12f) - f * 0.05f; M.rod(a0, el, 0.06f, suit * 0.9f, M_FLAT); M.rod(el, hand, 0.05f, suit * 0.9f, M_FLAT); M.box(hand, u * 0.05f, s * 0.05f, f * 0.05f, skin, M_FLAT); M.rod(hip, hip + ld * 0.92f, 0.08f, suit * 0.8f, M_FLAT); M.box(hip + ld * 0.95f, u * 0.05f, s * 0.06f, f * 0.12f, V(0.15f, 0.15f, 0.15f), M_FLAT); } }
void canopyHud(Ui& ui) {      // F3: what the wing is doing
    const Canopy& c = can; const Col k = C4(0.85f, 0.9f, 0.95f), o = C4(1, 0.65f, 0.15f); float y = 66; const float D = 180 / PI; auto row = [&](const char* n, const char* f, auto... v) { ui.text(W - 114, y, n, 1, o); ui.textf(W - 12, y, 1, k, 2, f, v...); y += 10; };
    row("CANOPY", "%d SQ FT", (int)c.sq); row("LOADING", "%.2f", c.loading()); row("AIRSPEED", "%.1f M/S", c.air); row("GLIDE", "%.2f", len2d(vel) / tmax(-vel.y, 0.1f)); row("ANGLE", "%.1f", c.alpha * D); row("BANK", "%d", (int)(c.bank * D)); row("LOAD", "%.1f G", c.load); row("STALL", "%d%%", (int)(c.stall * 100)); row("TOGGLES", "%d/%d", (int)(c.at.tog[0] * 100), (int)(c.at.tog[1] * 100)); row("FRONTS", "%d/%d", (int)(c.at.fr[0] * 100), (int)(c.at.fr[1] * 100)); row("REARS", "%d/%d", (int)(c.at.rr[0] * 100), (int)(c.at.rr[1] * 100)); }
