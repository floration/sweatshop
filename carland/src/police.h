// police.h - patrol cars, heat and pursuits. Included into main.cpp just before the AI's input code.
//
// About one car in twelve on the road is a patrol car (dim light bar). If one of them sees you speeding, ramming
// someone or smashing things up, a pursuit starts. Heat (one to five stars) climbs the longer it lasts and with every
// new offence; more and faster police cars join in as it rises. Break line of sight for long enough and you escape
// with a bounty that grows with the heat. Get boxed in and held still and you're BUSTED: a fine, and the chain is lost.
#pragma once

struct Police { float heat, evadeT, bustT, spawnT, offCool, sirenT; bool chase; int escapes, busts; };
static Police g_pol;
static const float COP_SEE = 85.0f;      // how far a patrol car notices you
static const float COP_LOSE = 150.0f;    // a pursuing car this close still has eyes on you

static bool policeOn() { return cfg.police && !g_race.on && !g_visit; }
static vec3 COP_PAINT[2] = { { 0.06f, 0.08f, 0.16f }, { 0.04f, 0.04f, 0.045f } };   // patrol navy, interceptor black

// a police car for the current heat: it keeps up with whatever you drive, and gets quicker as the heat rises
static void copCar(float heat, int& id, Tune& t, vec3& paint) {
    int mine = perfIndex(SV.car, SV.cars[SV.car].t); int target = mine - 40 + (int)(heat * 18); memset(&t, 0, sizeof t);
    id = 1; for (int c = 1; c < NCARS; c++) { Tune z; memset(&z, 0, sizeof z); if (perfIndex(c, z) <= target + 30 && c != 2) id = c; }
    for (int k = 0; k < 12 && perfIndex(id, t) < target; k++) { int u = k % 4; if (t.up[u] < 3) t.up[u]++; }
    paint = heat >= 3 || id >= 4 ? COP_PAINT[1] : COP_PAINT[0];
}
static void makeCop(Agent& a, bool chasing) {
    a.cop = true; a.chasing = chasing; a.role = chasing ? ROLE_COP : ROLE_TRAFFIC; a.routeT = 0; snprintf(a.name, sizeof a.name, "POLICE");
}
// a route along the roads from the police car to just ahead of you
static bool copRoute(Agent& a) {
    GraphCache gc; double cx = wX(a.car.p.x), cz = wZ(a.car.p.z); vec3 lead = g_pc.v * 1.2f; double px = pWX() + lead.x, pz = pWZ() + lead.z;
    NodeId s, t; if (!nearestNode(cx, cz, s) || !nearestNode(px, pz, t)) return false;
    std::vector<GEdge> es; if (!(s == t)) { std::unordered_map<u64, Visit> vis; double d = sqrt((px - cx) * (px - cx) + (pz - cz) * (pz - cz)); search(s, d * 2.5 + 600, vis, 0, &t, 5000);
        if (!vis.count(nkey(t))) return false; edgesTo(vis, nkey(t), es); }
    Path p; edgesToPath(es, p, 0); DP me = { pWX(), pWZ() };
    if (p.p.empty()) { DP c0 = { cx, cz }; p.p.push_back(c0); } p.p.push_back(me); p.finish(); if (p.p.size() < 2) return false;
    a.path = p; a.drv.idx = a.path.nearest(cx, cz, 0, (int)a.path.p.size()); return true;
}
// driving a pursuit: follow the roads while you're far away, then go straight for you
static CarInput copInput(Agent& a, float dt) {
    CarInput in = { 0, 0, 0, 0, false }; vec3 d = g_pc.p - a.car.p; float dist = len2d(d.x, d.z), spd = a.car.speed();
    if (!a.chasing) { if (spd > 0.5f) in.brake = 1; in.hand = 1; return in; }   // called off: pull over and wait to be cleared away
    a.routeT -= dt;
    bool direct = dist < 45 && fabsf(d.y) < 6;
    if (!direct && a.routeT <= 0) { a.routeT = 1.3f + rnd() * 0.6f; if (!copRoute(a)) direct = true; }
    if (!direct && a.path.p.size() >= 3) {
        a.drv.lane = 0; a.drv.limit = 99; a.drv.skill = 1.04f + g_pol.heat * 0.025f;
        in = drivePath(a.car, a.drv, a.path, g_ox, g_oz, false);
        if (dist > 120 && in.throttle > 0.9f) in.nitro = a.car.st.nitroCap > 0;
        return in;
    }
    // straight at you: aim a little ahead of where you're going
    vec3 aim = g_pc.p + g_pc.v * clampf(dist / 30.0f, 0.1f, 0.9f) - a.car.p; aim.y = 0;
    vec3 f = a.car.fwd(); f.y = 0; f = norm(f); vec3 r = a.car.right(); r.y = 0; r = norm(r);
    float ang = atan2f(dot(aim, r), dot(aim, f)); in.steer = clampf(ang * 2.4f, -1, 1); in.throttle = 1;
    if (fabsf(ang) > 1.1f && spd > 12) { in.throttle = 0.2f; in.brake = 0.6f; }
    if (fabsf(ang) > 2.0f && spd < 6) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; }   // facing away: reverse round
    if (dist < 9 && g_pc.speed() < 4) { in.throttle = 0; in.steer = 0; if (spd > 0.5f) in.brake = 1; else in.hand = 1; }   // you've stopped: box you in, don't shove you free
    in.nitro = dist > 30 && fabsf(ang) < 0.1f && a.car.st.nitroCap > 0;
    return in;
}
static int copsChasing() { int n = 0; for (const Agent& a : g_ag) if (a.cop && a.chasing) n++; return n; }
// a pursuit car joins from the roads somewhere out of sight
static bool spawnCop() {
    GraphCache gc; vec3 v = g_pc.v; float yaw = len2d(v.x, v.z) > 3 ? yawOf(V(v.x, 0, v.z)) : yawOf(g_pc.fwd());
    float ang = rnd() < 0.5f ? yaw + rnd(-0.6f, 0.6f) : yaw + PI + rnd(-0.8f, 0.8f); float r = rnd(190, 320);
    double x = pWX() + sinf(ang) * r, z = pWZ() - cosf(ang) * r; NodeId n; if (!nearestNode(x, z, n)) return false;
    DP np = nodePos(n); float dd = len2d((float)(np.x - pWX()), (float)(np.z - pWZ())); if (dd < 140 || dd > 450) return false;
    for (Agent& o : g_ag) { vec3 e = o.car.p - toLocal(np.x, 0, np.z); if (len2d(e.x, e.z) < 12) return false; }
    Agent a = Agent(); int id; Tune t; vec3 paint; copCar(g_pol.heat, id, t, paint); a.car.init(id, t, paint); a.model = modelFor(id, paint, t); makeCop(a, true);
    std::vector<GEdge> ed; edgesOf(n, ed); float yw = yawOf(V((float)(pWX() - np.x), 0, (float)(pWZ() - np.z)));
    if (!ed.empty()) { std::vector<DP> pts; edgePts(ed[0], pts); if (pts.size() >= 2) yw = yawOf(V((float)(pts[1].x - pts[0].x), 0, (float)(pts[1].z - pts[0].z))); }
    placeCar(a.car, np.x, np.z, yw); a.baseSkill = 1; a.drv.skill = 1; a.drv.limit = 99;
    g_ag.push_back(a); copRoute(g_ag.back()); return true;
}
static void startPursuit(const char* why) {
    if (!g_pol.chase) { g_pol.chase = true; g_pol.heat = tmax(g_pol.heat, 1.0f); g_pol.evadeT = 0; g_pol.bustT = 0; g_pol.spawnT = 1.5f; toast("POLICE PURSUIT", why, CYAN, 1, 3.0f); A.ui(S_SIREN, 0.5f); LOG("pursuit: %s", why); }
    for (Agent& a : g_ag) if (a.cop && !a.chasing) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < 400) makeCop(a, true); }
}
static void endPursuit() { g_pol.chase = false; g_pol.heat = 0; g_pol.evadeT = g_pol.bustT = 0; for (Agent& a : g_ag) if (a.cop && a.chasing) a.chasing = false; }
// something the police would mind: only counts if a police car can see it, or a pursuit is already on
static void policeOffence(const char* what, float heat, vec3 where) {
    if (!policeOn()) return;
    if (g_pol.chase) { g_pol.heat = tmin(5.0f, g_pol.heat + heat); return; }
    for (const Agent& a : g_ag) { if (!a.cop) continue; vec3 d = a.car.p - where; if (len2d(d.x, d.z) < COP_SEE && fabsf(d.y) < 12) { startPursuit(what); g_pol.heat = tmin(5.0f, g_pol.heat + heat * 0.5f); return; } }
}
static void policeUpdate(float dt) {
    if (!policeOn()) { if (g_pol.chase) endPursuit(); A.sirenK = 0; for (Agent& a : g_ag) a.hitBy = 0; for (size_t i = 0; i < g_ag.size();) { if (g_ag[i].role == ROLE_COP) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; } return; }
    g_pol.offCool -= dt;
    // offences: speeding past a patrol car, ramming the police, hitting traffic
    double px = pWX(), pz = pWZ(); bool town = bioAt(px, pz).urban > SUB_T; float limit = town ? 30.0f : 43.0f, spd = g_pc.speed();
    for (Agent& a : g_ag) {
        vec3 d = a.car.p - g_pc.p; float dist = len2d(d.x, d.z);
        if (a.cop && a.hitBy > 2.5f) { if (!g_pol.chase) startPursuit("you rammed a police car"); g_pol.heat = tmin(5.0f, g_pol.heat + 0.6f); }
        else if (!a.cop && a.role == ROLE_TRAFFIC && a.hitBy > 5 && g_pol.offCool <= 0) { g_pol.offCool = 2; policeOffence("hit and run", 0.5f, g_pc.p); }
        if (a.cop && !g_pol.chase && dist < COP_SEE && spd > limit && g_pol.offCool <= 0) { g_pol.offCool = 1; char b[64]; snprintf(b, sizeof b, "clocked at %d %s", (int)kmh(spd), spdUnit()); startPursuit(b); }
        a.hitBy = 0;
    }
    // the pursuit
    float nearest = 1e9f; vec3 nearRel = V(0, 0, 0);
    for (const Agent& a : g_ag) if (a.cop && a.chasing) { vec3 d = a.car.p - g_pc.p; float l = len(d); if (l < nearest) { nearest = l; nearRel = a.car.p - g_cam.pos; } }
    if (g_pol.chase) {
        g_pol.heat = tmin(5.0f, g_pol.heat + dt * 0.02f);
        int want = tmin(6, 1 + (int)g_pol.heat); g_pol.spawnT -= dt; if (copsChasing() < want && g_pol.spawnT <= 0) { g_pol.spawnT = spawnCop() ? 3.0f : 0.4f; }
        if (nearest < COP_LOSE) g_pol.evadeT = tmax(0.0f, g_pol.evadeT - dt * 3); else g_pol.evadeT += dt;
        float need = 7 + g_pol.heat * 2.5f;
        if (g_pol.evadeT >= need) {
            long long bounty = ((long long)(250 * g_pol.heat * g_pol.heat) + 200) / 10 * 10; int stars = (int)g_pol.heat; g_pol.escapes++; endPursuit();
            char b[48]; snprintf(b, sizeof b, "%d-star pursuit", tmax(1, stars)); toast("ESCAPED", b, CYAN, 1, 3.0f); earn(bounty, "bounty for getting away"); A.ui(S_WIN, 0.45f);
        }
        if (nearest < 10 && spd < 3.5f && g_wreckT <= 0) g_pol.bustT += dt; else g_pol.bustT = tmax(0.0f, g_pol.bustT - dt * 1.5f);
        if (g_pol.bustT > 2.5f) {
            long long fine = tmin(SV.money, (long long)(300 * (int)ceilf(g_pol.heat))); SV.money -= fine; g_pol.busts++; endPursuit(); g_chain.pts = 0;
            char b[48]; snprintf(b, sizeof b, "fined %s", money(fine).c_str()); toast("BUSTED", b, RED, 1, 3.2f); A.ui(S_LOSE, 0.5f);
        }
    }
    // police cars that have given up or fallen far behind go away
    for (size_t i = 0; i < g_ag.size();) { Agent& a = g_ag[i]; if (a.role != ROLE_COP) { i++; continue; } vec3 d = a.car.p - g_pc.p; float dist = len2d(d.x, d.z);
        bool gone = (!a.chasing && dist > 160) || dist > 700 || (a.stuckT > 8 && dist > 60) || a.car.p.y < -20 || (a.car.upsideT > 4 && dist > 50);
        if (gone) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; }
    // the siren
    g_pol.sirenT += dt;
    if (g_pol.chase && nearest < 400) { A.sirenK = 0.32f * 25 / (25 + nearest); A.sirenPan = nearest > 0.5f ? clampf(dot(nearRel * (1 / tmax(len(nearRel), 0.01f)), F.r), -1, 1) * 0.7f : 0; } else A.sirenK = 0;
}
// light bars: dim when on patrol, flashing red and blue in a pursuit
static void drawLightBar(const Car& c, bool flashing) {
    vec3 u = c.up(), r = c.right(), f = c.fwd(); vec3 top = c.p + u * (CARS[c.id].hgt - c.st.cgH + 0.08f) + f * 0.15f;
    float ph = g_pol.sirenT * 6.5f; bool a = fmodf(ph, 2.0f) < 1.0f;
    if (!flashing) { glowDisc(top - r * 0.35f, 0.22f, V(1.0f, 0.1f, 0.08f), 4); glowDisc(top + r * 0.35f, 0.22f, V(0.15f, 0.3f, 1.0f), 4); return; }
    glowDisc(top - r * 0.35f, a ? 0.9f : 0.35f, V(1.0f, 0.1f, 0.08f), a ? 60 : 12); glowDisc(top + r * 0.35f, a ? 0.35f : 0.9f, V(0.15f, 0.3f, 1.0f), a ? 12 : 60);
    if (F.night > 0.3f) { Light L; L.pos = top + u * 0.6f - g_camL; L.radius = 16; L.col = a ? V(2.5f, 0.2f, 0.15f) : V(0.3f, 0.6f, 2.8f); F.lights.push_back(L); }
}
static void drawPoliceHud() {
    if (!g_pol.chase) return; float w = 240.0f * S1, x = (U.W - w) / 2, y = 14.0f * S1; bool blink = fmodf(g_pol.sirenT * 3, 2.0f) < 1.0f;
    U.slant(x, y, w, 58.0f * S1, PANEL, blink ? RED : CYAN); U.text(x + 18.0f * S1, y + 6.0f * S1, "PURSUIT", blink ? RED : CYAN, 2 * S1);
    for (int i = 0; i < 5; i++) { float sx = x + 130.0f * S1 + i * 19.0f * S1, sy = y + 14.0f * S1; float fill = clampf(g_pol.heat - i, 0, 1); Col c = fill >= 1 ? GOLD : fill > 0 ? fade(GOLD, 0.5f) : fade(WHITE, 0.15f);
        U.quad(sx, sy - 7.0f * S1, sx + 7.0f * S1, sy, sx, sy + 7.0f * S1, sx - 7.0f * S1, sy, c); }
    float need = 7 + g_pol.heat * 2.5f, ek = clampf(g_pol.evadeT / need, 0, 1); U.rect(x + 18.0f * S1, y + 36.0f * S1, w - 50.0f * S1, 5.0f * S1, C(1, 1, 1, 0.12f));
    U.rect(x + 18.0f * S1, y + 36.0f * S1, (w - 50.0f * S1) * ek, 5.0f * S1, LIME); U.text(x + 18.0f * S1, y + 44.0f * S1, ek > 0 ? "OUT OF SIGHT: KEEP GOING" : "LOSE THEM", ek > 0 ? LIME : GREY, S1);
    if (g_pol.bustT > 0.05f) { U.textf(U.W / 2, U.H * 0.36f, RED, 3 * S1, 1, "GETTING BUSTED"); U.rect(U.W / 2 - 80.0f * S1, U.H * 0.36f + 34.0f * S1, 160.0f * S1 * clampf(g_pol.bustT / 2.5f, 0, 1), 4.0f * S1, RED); }
}
