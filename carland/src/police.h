// police.h - the police: who they can see, how they chase, and when they give up. Included by sandbox.h.
// They work from what they can see. A cop sees you if you're near enough and no building or hill is in the way. In a chase
// they share what they know: the line you've driven (g_trail), which they follow round the corners instead of through the
// houses, and the last place anybody saw you. Every other car heads for a junction in front of you instead, to cut you off.
// How fast they will go depends on the stars; nobody goes faster than it takes to catch up, and all of them brake for bends.
#pragma once

struct Heat { float heat, bustT, lostT, freezeT, msgCool, speedT; bool pursuit; u64 lastJ; };
static Heat g_heat;
static Path g_trail; static DP g_lastSeen;                 // the way you went, a point every 4 m, for as long as they could see you
static const float LOSE_T = 12;                            // seconds out of sight that end a chase
static bool copsOn() { return cfg.cops != 0; }
static int heatStars() { return g_heat.pursuit ? tmin(5, tmax(1, (int)g_heat.heat)) : 0; }
static float copTop() { return 27.0f + 3.5f * heatStars(); }   // m/s: about 110 km/h at one star, 160 at five
static bool copLive(const Agent& a) { return a.role == ROLE_COP && a.burnT <= 0 && a.car.hp > 0; }
static bool copSees(float range) { for (const Agent& a : g_ag) if (copLive(a) && a.sees) { vec3 d = a.car.p - g_pc.p; if (len2d(d.x, d.z) < range) return true; } return false; }
// nothing in the way between two points: no ground, and no building
static bool clearView(vec3 a, vec3 b) {
    vec3 d = b - a; int n = (int)tmin(len2d(d.x, d.z) / 3 + 1, 80.0f);
    for (int k = 1; k < n; k++) {
        vec3 p = a + d * (k / (float)n); double x = wX(p.x), z = wZ(p.z); const ChunkData* c = WLD.fineAt(x, z); if (!c) continue;
        float lx = (float)(x - c->cx * (double)CHUNK), lz = (float)(z - c->cz * (double)CHUNK); if (gridH(c, lx, lz) > p.y + 0.4f) return false;
        for (const Box2& q : c->boxes) { if (p.y > q.y1) continue; float ex = lx - (q.x0 + q.x1) * 0.5f, ez = lz - (q.z0 + q.z1) * 0.5f; if (fabsf(ex * q.c + ez * q.s) < (q.x1 - q.x0) * 0.5f && fabsf(-ex * q.s + ez * q.c) < (q.z1 - q.z0) * 0.5f) return false; }
    }
    return true;
}
static void offence(const char* what, float amt) {
    if (!copsOn() || g_heat.freezeT > 0) return; if (!copSees(g_heat.pursuit ? 220.0f : 95.0f)) return;
    g_heat.heat = tmin(5.99f, g_heat.heat + amt); g_heat.lostT = 0;
    if (!g_heat.pursuit && g_heat.heat >= 1) { g_heat.pursuit = true; g_trail = Path(); toast("POLICE PURSUIT", what, RED, 1, 3.0f); A.ui(S_LOSE, 0.4f, 1.3f); }
    else if (g_heat.msgCool <= 0) { toast(what, g_heat.pursuit ? "the heat is rising" : "a cop saw that", RED, 0, 1.6f); g_heat.msgCool = 3; }
}
static void stopPursuit() { g_heat.heat = 0; g_heat.pursuit = false; g_heat.bustT = g_heat.lostT = 0; g_trail = Path(); for (Agent& a : g_ag) if (a.role == ROLE_COP) a.chasing = false; }

// ------------------------------------------------------------------ getting about
static bool spawnCop(bool pursuit) {
    GraphCache gc; float ang = rnd(0, 2 * PI), r = pursuit ? rnd(150, 260) : rnd(180, 380);
    double x = pWX() + cosf(ang) * r, z = pWZ() + sinf(ang) * r; NodeId n; if (!nearestNode(x, z, n)) return false;
    DP np = nodePos(n); if (len2d((float)(np.x - pWX()), (float)(np.z - pWZ())) < 120) return false;
    Agent a = Agent(); a.role = ROLE_COP; NodeId e, ep; walkEdges(n, n, false, 5, a.edges, e, ep); if (a.edges.empty()) return false; a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); if (a.path.p.size() < 8) return false;
    DP p = a.path.at(4), q = a.path.at(8); for (Agent& o : g_ag) { vec3 d = o.car.p - toLocal(p.x, 0, p.z); if (len2d(d.x, d.z) < 14) return false; }
    int id = heatStars() >= 4 ? 6 : 1; Tune t; memset(&t, 0, sizeof t); t.up[UP_TIRES] = 1; vec3 paint = COP_PAINT;   // the ordinary patrol car; the fast one only comes out for the most wanted
    a.car.init(id, t, paint); a.model = modelFor(id, paint, t);
    float yw = yawOf(V((float)(q.x - p.x), 0, (float)(q.z - p.z))); int idx = a.path.nearest(p.x, p.z, 0, (int)a.path.p.size()); float lane = laneFor(a.lim[idx]);
    placeCar(a.car, p.x + cosf(yw) * lane, p.z + sinf(yw) * lane, yw, p.y);
    a.drv.idx = idx; a.drv.lane = lane; a.drv.skill = 0.8f; a.drv.limit = a.lim[idx]; a.baseSkill = 0.88f; a.chasing = pursuit; snprintf(a.name, sizeof a.name, "POLICE"); g_ag.push_back(a); return true;
}
// a road route from the cop to wherever you are, or to the junction you'll reach next if it's cutting you off, or to where you were last seen
static void copRoute(Agent& a) {
    GraphCache gc; NodeId s, t; a.routed = false; double tx = pWX(), tz = pWZ(); float ty = g_pc.p.y;
    if (g_heat.lostT > 1.5f) { tx = g_lastSeen.x; tz = g_lastSeen.z; ty = g_lastSeen.y; } else if ((a.slot & 1) && g_pc.speed() > 6) { float k = 5.0f + (a.slot >> 1) * 2.5f; tx += g_pc.v.x * k; tz += g_pc.v.z * k; }
    double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); if (!nearestNode(wx, wz, s, a.car.p.y) || !nearestNode(tx, tz, t, ty) || s == t) return;
    bool up = s.t == 0 || t.t == 0; std::unordered_map<u64, Visit> vis; vec3 d = g_pc.p - a.car.p; search(s, len2d(d.x, d.z) * 2.5 + (up ? 5000 : 600), vis, 0, &t, 5000); if (!vis.count(nkey(t))) return;   /* motorway junctions are a long way apart */
    std::vector<GEdge> es; edgesTo(vis, nkey(t), es); a.edges = es; edgesToPath(es, a.path, &a.lim); if (a.path.p.size() < 3) return;
    if (s.t == 0) { std::vector<DP> pre; mwTo(wx, wz, s, pre); a.path.p.insert(a.path.p.begin(), pre.begin(), pre.end()); a.lim.insert(a.lim.begin(), pre.size(), speedLimit(RD_MOTORWAY)); a.path.finish(); }
    a.drv.idx = a.path.nearest(wx, wz, 0, (int)a.path.p.size(), a.car.p.y); a.routed = true;
}
// back to patrolling the streets from wherever the chase left it
static void repatrol(Agent& a) {
    GraphCache gc; NodeId n; if (!nearestNode(wX(a.car.p.x), wZ(a.car.p.z), n, a.car.p.y)) return; a.edges.clear(); NodeId e, ep;
    if (n.t == 0) { MwRef r = mwRef(n.i); n.j -= r.side; }   // up on a motorway: start from the junction it last passed, so its route runs through where it is
    walkEdges(n, n, false, 5, a.edges, e, ep); a.node = e; a.prevNode = ep;
    edgesToPath(a.edges, a.path, &a.lim); a.drv.idx = a.path.nearest(wX(a.car.p.x), wZ(a.car.p.z), 0, (int)a.path.p.size(), a.car.p.y); a.routed = false; a.drv.skill = 0.8f;
}

// ------------------------------------------------------------------ driving in a chase
// steer for a point and hold a speed
static CarInput copDrive(const Car& c, vec3 aim, float want) {
    CarInput in = { 0, 0, 0, 0, false }; vec3 to = aim - c.p, f = c.fwd(), r = c.right(); f.y = r.y = 0; f = norm(f); r = norm(r); float ang = atan2f(dot(to, r), dot(to, f)), spd = c.speed();
    in.steer = clampf(ang * 2.2f, -1, 1); want = tmin(want, lerpf(60.0f, 7.0f, smooth(0.25f, 1.3f, fabsf(ang))));
    if (spd < want - 0.5f) in.throttle = clampf((want - spd) / 4, 0.3f, 1); else if (spd > want + 1) in.brake = clampf((spd - want) / 6, 0.2f, 1);
    if (fabsf(ang) > 2.0f && spd < 6) { in.throttle = 0; in.brake = 1; in.steer = -in.steer; }   // facing the wrong way: back up round
    return in;
}
static float limAt(const Agent& a, float none) { return a.lim.empty() ? none : a.lim[(size_t)clampf((float)a.drv.idx, 0, (float)a.lim.size() - 1)]; }
// a.slot: its place in the pack. 0, 2 and 4 stay behind you; 1 and 3 try to get in front
static CarInput chaseInput(Agent& a, float dt) {
    vec3 d = g_pc.p - a.car.p; float dist = len2d(d.x, d.z), spd = a.car.speed(), pv = len2d(g_pc.v.x, g_pc.v.z), top = copTop(); int st = heatStars(), sl = a.slot & 3; bool cutter = (a.slot & 1) != 0;
    static const float LANE[4] = { 0, 1.7f, -1.7f, 0.8f }; CarInput in = { 0, 0, 0, 0, false }; bool level = fabsf(d.y) < 5; vec3 pf = g_pc.fwd(); pf.y = 0; pf = norm(pf); vec3 pr = V(-pf.z, 0, pf.x);
    float want = tmin(top, tmax(pv, 9.0f) + 2 + clampf((dist - 25) / 7, 0, 13)), lane = LANE[sl]; a.drv.skill = 0.88f + 0.018f * st;
    // where it could pick up your trail from here, if it can: the latest part of it, in case you went in circles
    int on = -1; double wx = wX(a.car.p.x), wz = wZ(a.car.p.z); if (g_trail.p.size() > 3) for (int k = (int)g_trail.p.size() - 1; k >= 0 && on < 0; k--) if (g_trail.d2(k, wx, wz) < 13 * 13 && fabsf(g_trail.p[k].y - a.car.p.y) < 4) on = k;
    float left = on >= 0 ? g_trail.length() - g_trail.s[on] : 0, togo = a.routed && a.path.p.size() > 3 ? a.path.length() - a.path.s[a.drv.idx] : 0; bool onPath = false;
    if (a.sees && level && dist < 30) {   // right on you
        float ahead = -dot(d, pf);
        if (pv < 4) {   // stopped, or nearly: box you in, front, back and sides, and don't ram
            static const float BX[4] = { 0, 0, -3.8f, 3.8f }, BZ[4] = { -7.0f, 7.5f, 1.5f, 1.5f }; vec3 aim = g_pc.p + pr * BX[sl] + pf * BZ[sl]; float g = len2d(aim.x - a.car.p.x, aim.z - a.car.p.z); bool there = g < 2.2f || dist < 5.2f;
            in = copDrive(a.car, aim, clampf(g * 0.8f, 2.5f, 11)); if (there) { in.throttle = 0; in.brake = spd > 0.4f ? 1.0f : 0.0f; in.hand = 1; }
        } else if (ahead > 4) in = copDrive(a.car, a.car.p + pf * 20 + pr * clampf(dot(d, pr), -3, 3), tmax(pv - (st >= 2 ? 5.0f : 2.0f), 4.0f));   // in front already: stay in your way, and slow down
        else if (st >= 3) {   // hard cases get leaned on: come up beside the back wheel, and push
            float sd = cutter ? 1.0f : -1.0f; bool beside = ahead > -5.5f; in = copDrive(a.car, g_pc.p + g_pc.v * 0.35f + pr * (sd * (beside ? 0.6f : 2.1f)) - pf * (beside ? 0.0f : 2.0f), tmin(top, pv + clampf(-ahead * 0.5f, 1.5f, 7)));
        } else in = copDrive(a.car, g_pc.p + g_pc.v * 0.3f + pr * (lane * 0.7f), tmin(top, pv + clampf((dist - 9.0f - a.slot * 4.0f) * 0.5f, -7, 7)));   // otherwise it stays on your tail with its lights on
    } else if (a.searching) { a.drv.limit = limAt(a, 13) * 1.1f; lane = laneFor(limAt(a, 13)); onPath = true; }   // out of sight: a look round the streets where you were last seen
    else if (on >= 0 && left > 6 && !(cutter && togo > 40 && dist > 70)) { Driver v = a.drv; v.idx = on; v.limit = g_heat.lostT < 1.5f ? want : 17.0f; in = drivePath(a.car, v, g_trail, g_ox, g_oz, false); }   // follow your line
    else if (togo > 14) { float l = limAt(a, 15); a.drv.limit = tmin(top, tmin(tmax(want, l), l + 8.0f + 3.0f * st)); onPath = true; }   // by road
    else if (a.sees && level) { bool wait = cutter && pv > 8 && dot(d, pf) < -dist * 0.6f; in = copDrive(a.car, g_pc.p, tmin(want, 20.0f)); if (wait) { in.throttle = 0; in.brake = spd > 0.4f ? 1.0f : 0.0f; in.hand = 1; } }   // in front of you with nowhere left to go: stop there and be in the way
    else { in.brake = spd > 6 ? 0.5f : 0; in.throttle = spd < 4 ? 0.3f : 0; a.routeT = tmin(a.routeT, 0.4f); }
    // keep off the others, cops and traffic alike
    vec3 f = a.car.fwd(); f.y = 0; f = norm(f); vec3 r = V(-f.z, 0, f.x); float reach = 7 + spd * 0.75f, gap = 1e9f, side = 0, slow = 0;
    for (const Agent& o : g_ag) { if (&o == &a) continue; vec3 e = o.car.p - a.car.p; if (fabsf(e.y) > 4) continue; float al = dot(e, f), lt = dot(e, r); if (al < 0.5f || fabsf(lt) > 2.7f) continue; al -= tailOf(o.car.id) - 2.3f; if (al > reach || al >= gap) continue; gap = al; side = lt; slow = dot(o.car.v, f); }
    bool dodge = gap < reach; a.drv.lane = approach(a.drv.lane, dodge ? clampf(lane + (side > 0 ? -2.8f : 2.8f), -3.6f, 3.6f) : lane, dt * 3.5f);
    if (onPath) in = drivePath(a.car, a.drv, a.path, g_ox, g_oz, false);
    if (dodge) { in.steer = clampf(in.steer + (side > 0 ? -0.3f : 0.3f) * (1 - tmax(gap, 0.0f) / reach), -1, 1); float closing = spd - slow; if (closing > 0 && gap < 4 + closing * 0.8f) { in.throttle = 0; in.brake = tmax(in.brake, clampf(closing * 0.1f, 0.2f, 1.0f)); } }
    in.nitro = false; return in;
}

// ------------------------------------------------------------------ how it ends
static void busted() {
    int s = heatStars(); long long fine = g_cruise ? 0 : tmin(SV.money, (long long)(250 * s + 250)); SV.money -= fine;
    char b[64]; if (fine > 0) snprintf(b, sizeof b, "fined %s", money(fine).c_str()); else snprintf(b, sizeof b, "let off with a warning");
    toast("BUSTED!", b, RED, 1, 3.4f); A.ui(S_LOSE, 0.6f); if (!g_cruise) SV.busts++; stopPursuit(); g_heat.freezeT = 3;
}
static void escaped() {
    int s = heatStars(); toast("ESCAPED", "the police lost you", LIME, 1, 3.2f); A.ui(S_WIN, 0.45f);
    if (!g_cruise) { SV.escapes++; SV.bestStars = tmax(SV.bestStars, s); earn(300 * s, "escaped the police"); addRep(80 * s, "got away"); checkChallenges(); }
    stopPursuit();
}

// ------------------------------------------------------------------ every frame
static Agent* g_nearCop; static float g_nearCopD;
static void copUpdate(float dt) {
    Heat& H = g_heat; int want = copsOn() ? (H.pursuit ? tmin(5, 1 + heatStars()) : 2) : 0, have = 0; bool seen = false;
    if (!copsOn() && H.pursuit) stopPursuit();
    for (size_t i = 0; i < g_ag.size();) {
        Agent& a = g_ag[i]; if (a.role != ROLE_COP) { i++; continue; }
        vec3 d = a.car.p - g_pc.p; float dist = len(d); if (a.burnT > 0) a.burnT += dt;
        if (a.car.hp <= 0 && a.burnT <= 0) { a.burnT = 0.001f; sparks(a.car.p, V(0, 1, 0), 30); A.at(S_HIT, a.car.p - g_cam.pos, F.r, 0.8f); for (int k = 0; k < 10; k++) spawnPart(0, a.car.p + V(rnd(-1, 1), rnd(0, 1), rnd(-1, 1)), V(rnd(-2, 2), rnd(2, 6), rnd(-2, 2)), rnd(1.2f, 2.2f), rnd(0.8f, 1.2f), V(0.22f, 0, 0)); if (H.pursuit) toast("COP CAR WRECKED", "", ORANGE, 0, 1.6f); }
        bool gone = (a.burnT > 9 && dist > 60) || a.burnT > 25 || dist > (H.pursuit ? 600.0f : 520.0f) || (a.stuckT > 14 && dist > 80) || (a.car.upsideT > 4 && dist > 60) || a.car.p.y < -20 || (have >= want && dist > 220);
        if (gone) { g_ag[i] = g_ag.back(); g_ag.pop_back(); continue; }
        bool live = a.burnT <= 0 && a.car.hp > 0; a.chasing = H.pursuit && live; a.seeT -= dt;
        if (a.seeT <= 0) { a.seeT = 0.2f + rnd() * 0.1f; vec3 up = V(0, 0.9f, 0); a.sees = live && (dist < 16 || (dist < (H.pursuit ? 220.0f : 100.0f) && clearView(a.car.p + up, g_pc.p + up))); }
        if (a.sees && live) seen = true;
        if (a.chasing) {
            a.slot = have; a.routeT -= dt; vec3 l = toLocal(g_lastSeen.x, 0, g_lastSeen.z) - a.car.p;
            if (H.lostT < 0.5f) a.searching = false; else if (H.lostT > 2 && !a.searching && len2d(l.x, l.z) < 45) { a.searching = true; repatrol(a); }
            if (a.searching) { if (a.path.p.size() > 1 && a.path.length() - a.path.s[a.drv.idx] < 100) extendTraffic(a); }
            else if (a.routeT <= 0 && dist > 32) { a.routeT = 1.4f + rnd() * 0.6f; copRoute(a); }
            if (a.stuckT > 7 && a.routed && dist > 90 && !a.sees) respawnRacer(a);   // wedged somewhere you can't see: put it back on the road
        }
        else if (a.routed || a.searching) { a.searching = false; repatrol(a); }
        else if (a.path.p.size() > 1 && a.path.length() - a.path.s[a.drv.idx] < 170) extendTraffic(a);
        if (live) have++;
        i++;
    }
    static float spT; spT -= dt; if (have < want && spT <= 0) { spT = H.pursuit ? 1.5f : 2.0f; spawnCop(H.pursuit); }
    g_nearCop = 0; g_nearCopD = 1e9f; for (Agent& a : g_ag) if (copLive(a)) { float q = len(a.car.p - g_pc.p); if (q < g_nearCopD) { g_nearCopD = q; g_nearCop = &a; } }
    H.msgCool -= dt; H.freezeT = tmax(0.0f, H.freezeT - dt);
    if (H.pursuit) {
        if (seen || H.lostT < 1.0f || g_trail.p.empty()) {   // somebody has eyes on you (or did a moment ago): remember the way you're going
            DP p = { pWX(), pWZ(), g_pc.p.y }; g_lastSeen = p; Path& T = g_trail; float g = T.p.empty() ? 1e9f : (float)dist2d(T.p.back(), p); if (g > 60) { T.p.clear(); T.s.clear(); }
            if (g > 4) { T.s.push_back(T.s.empty() ? 0 : T.s.back() + g); T.p.push_back(p); } if (T.p.size() > 260) { T.p.erase(T.p.begin(), T.p.begin() + 80); T.finish(); } }
        if (seen) H.heat = tmin(5.99f, H.heat + dt * 0.012f);
        if (g_nearCop && g_nearCopD < 11 && g_pc.speed() < 3.5f) H.bustT += dt; else H.bustT = tmax(0.0f, H.bustT - dt);
        if (H.bustT > 2.2f) busted();
        else { if (!seen) H.lostT += dt; else H.lostT = tmax(0.0f, tmin(H.lostT, 2.0f) - dt * 4); if (H.lostT > LOSE_T) escaped(); }
    }
    if (g_heat.pursuit && g_nearCop) { A.sirenK = clampf(1 - g_nearCopD / 320, 0, 1) * 0.9f; vec3 rel = g_nearCop->car.p - g_cam.pos; float l = len(rel); A.sirenPan = l > 0.1f ? clampf(dot(rel * (1 / l), F.r), -1, 1) : 0; }
    else A.sirenK = 0;
}
