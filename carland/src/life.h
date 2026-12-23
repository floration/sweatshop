// life.h - work and trouble: accidents on the road and the crews that come out to them, the five careers you can drive for
// (delivery, trucking, towing, ambulance, fire), spike strips, flat tyres, and the gauges for all that. Included by main.cpp.
#pragma once

// ------------------------------------------------------------------ cars standing by the road
static void lookBattered(Car& c, float how) { for (int i = 0; i < PT_COUNT; i++) c.part[i] = clampf(1 - how * rnd(0.5f, 1.3f), 0, 1); c.part[PT_ENGINE] = 0.05f; c.hp = 25; vec3 f = c.fwd(); dentCar(c, c.p + f * 2 + c.right() * rnd(-0.7f, 0.7f), 14); dentCar(c, c.p + f * 2, 10); }
static Agent* taggedCar(int tag) { for (Agent& a : g_ag) if (a.role == ROLE_PARKED && a.tag == tag) return &a; return 0; }
static void dropTagged(int tag) { for (size_t i = 0; i < g_ag.size();) { if (g_ag[i].role == ROLE_PARKED && g_ag[i].tag == tag) { g_ag[i] = g_ag.back(); g_ag.pop_back(); } else i++; } }
static bool parkCar(double x, double z, float prefYaw, int id, int tag, float how, float aside) {   // on the nearest road's edge. false: that bit of the world isn't there yet
    double ox, oz; float yaw, oy; if (!WLD.fineAt(x, z) || !roadSpot(x, z, prefYaw, ox, oz, yaw, oy)) return false; Agent a = Agent(); a.role = ROLE_PARKED; a.tag = tag; Tune t; vec3 col = trafficPaint(id); a.car.init(id, t, col); a.model = modelFor(id, col, t);
    placeCar(a.car, ox + cosf(yaw) * aside, oz + sinf(yaw) * aside, yaw, oy); if (how > 0) lookBattered(a.car, how); snprintf(a.name, sizeof a.name, "PARKED"); g_ag.push_back(a); return true; }

// ------------------------------------------------------------------ accidents, and who comes to them
enum { TAG_CRASH = 1, TAG_JOB = 2 };
struct Incident { bool on, fire, crew; double x, z; float y, t, workT; };
static Incident g_inc; static float g_incNext = 50;
// a crew that drives there by road with its siren going, from somewhere you can't see
static bool dispatch(int id, double tx, double tz, float ty) {
    GraphCache gc; NodeId s, t; if (!nearestNode(tx, tz, t, ty)) return false;
    for (int k = 0; k < 8; k++) {
        float an = rnd(0, 2 * PI), r = rnd(230, 430); if (!nearestNode(tx + cosf(an) * r, tz + sinf(an) * r, s) || s == t || s.t == 0) continue; DP sp = nodePos(s); float dp = len2d((float)(sp.x - pWX()), (float)(sp.z - pWZ())); if (dp < 90 || dp > 480 || dist2d(sp, DP{ tx, tz }) < 170) continue;   /* the nearest junction can be a lot nearer than asked for */
        std::unordered_map<u64, Visit> vis; search(s, 1800, vis, 0, &t, 3000, true); if (!vis.count(nkey(t))) continue; Agent a = Agent(); a.role = ROLE_TRAFFIC; a.respond = a.siren = true; edgesTo(vis, nkey(t), a.edges); if (a.edges.empty()) continue; edgesToPath(a.edges, a.path, &a.lim); if (a.path.p.size() < 12) continue;
        a.node = t; a.prevNode = a.edges.size() > 1 ? a.edges[a.edges.size() - 2].to : s; DP p = a.path.at(6), q = a.path.at(10); float yw = yawOf(V((float)(q.x - p.x), 0, (float)(q.z - p.z))); bool busy = false; for (Agent& o : g_ag) { vec3 d = o.car.p - toLocal(p.x, 0, p.z); if (len2d(d.x, d.z) < 14) busy = true; } if (busy) continue;
        Tune tn; a.car.init(id, tn, CARS[id].paint); a.model = modelFor(id, CARS[id].paint, tn); a.drv.idx = a.path.nearest(p.x, p.z, 0, (int)a.path.p.size()); a.drv.lane = laneFor(a.lim[a.drv.idx]); placeCar(a.car, p.x + cosf(yw) * a.drv.lane, p.z + sinf(yw) * a.drv.lane, yw, p.y); a.drv.skill = 0.8f; a.baseSkill = 1; a.drv.limit = 15; snprintf(a.name, sizeof a.name, "CREW"); g_ag.push_back(a); return true;
    }
    return false;
}
static void startIncident(double x, double z, float y, bool fire) { g_inc = Incident(); g_inc.on = true; g_inc.fire = fire; g_inc.x = x; g_inc.z = z; g_inc.y = y; g_inc.crew = dispatch(fire ? 15 : 11, x, z, y); float d = len2d((float)(x - pWX()), (float)(z - pWZ())); if (d < 400) { char b[48]; char ds[24]; distStr(ds, sizeof ds, d); snprintf(b, sizeof b, "%s away", ds); toast(fire ? "CAR ON FIRE" : "ACCIDENT", b, ORANGE, 0, 2.4f); } LOG("incident: %s %.0f m away, crew %s", fire ? "fire" : "crash", d, g_inc.crew ? "on its way" : "not available"); }
static bool makeCrash() {   // somebody in traffic isn't paying attention
    GraphCache gc; for (size_t i = 0; i < g_ag.size(); i++) { Agent& a = g_ag[i]; if (a.role != ROLE_TRAFFIC || a.siren || a.respond || a.burnT > 0 || isHeavy(a.car.id) || a.car.st.bike) continue; vec3 d = a.car.p - g_pc.p; float r = len2d(d.x, d.z); if (r < 90 || r > 330) continue; double x = wX(a.car.p.x), z = wZ(a.car.p.z); NodeId n; if (!WLD.fineAt(x, z) || !nearestNode(x, z, n, a.car.p.y) || n.t == 0 || dist2d(nodePos(n), DP{ x, z }) > 45) continue;
        float y = a.car.p.y; vec3 f = a.car.fwd(); a.role = ROLE_PARKED; a.tag = TAG_CRASH; a.siren = false; a.car.v = a.car.v * 0.2f; lookBattered(a.car, 0.6f); sparks(a.car.p, V(0, 1, 0), 20); A.at(S_HIT, a.car.p - g_cam.pos, F.r, 0.5f);
        Agent b = Agent(); b.role = ROLE_PARKED; b.tag = TAG_CRASH; int id = trafficPick(false, false); if (isHeavy(id) || CARS[id].style == BS_BIKE) id = 1; Tune t; vec3 col = trafficPaint(id); b.car.init(id, t, col); b.model = modelFor(id, col, t); placeCar(b.car, x + f.x * 4.9 - f.z * 0.9, z + f.z * 4.9 + f.x * 0.9, yawOf(f) + rnd(1.0f, 1.9f), y); lookBattered(b.car, 0.6f); snprintf(b.name, sizeof b.name, "PARKED"); g_ag.push_back(b); startIncident(x, z, y, false); return true; }
    return false;
}
static void incidentUpdate(float dt) {
    if (g_race.on) return;
    if (!g_inc.on) { g_incNext -= dt * (1 + g_gnd.wet + g_gnd.snow * 2) * (cfg.traffic == 2 ? 1.6f : 1);   /* more of them on bad roads */ if (g_incNext <= 0 && cfg.traffic) { g_incNext = makeCrash() ? rnd(110, 220) : 4; }
        for (Agent& a : g_ag) if (a.role == ROLE_TRAFFIC && a.burnT > 0.5f && a.burnT < 2) { startIncident(wX(a.car.p.x), wZ(a.car.p.z), a.car.p.y, true); break; }   // and whatever you set alight
        return; }
    Incident& I = g_inc; I.t += dt; vec3 at = toLocal(I.x, I.y, I.z); float dp = len2d(at.x - g_pc.p.x, at.z - g_pc.p.z); bool working = false;
    for (Agent& a : g_ag) if (a.respond) { vec3 d = a.car.p - at; if (len2d(d.x, d.z) < 34 && a.car.speed() < 2) working = true; }
    if (working) I.workT += dt; if (rnd() < dt * 3 && dp < 200) for (Agent& a : g_ag) if (a.role == ROLE_PARKED && a.tag == TAG_CRASH && rnd() < 0.5f) spawnPart(0, bonnet(a.car), V(rnd(-0.3f, 0.3f), rnd(0.6f, 1.4f), rnd(-0.3f, 0.3f)), 1.6f, 0.35f, V(0.75f, 0, 0));
    if (I.workT > 14 || I.t > 100 || dp > 560) {   // cleared up: the crew drives off, the wrecks are gone once you aren't looking
        for (Agent& a : g_ag) if (a.respond) { a.respond = a.siren = false; a.baseSkill = 0.85f; } vec3 to = norm(at - g_cam.pos); if (dp > 70 || dot(to, F.f) < 0 || I.t > 160) { dropTagged(TAG_CRASH); I.on = false; } }
}
static float rushHour() {   // how busy the roads are at this time of day
    if (noirOn()) return 1; float t = todNow(); return 0.55f + 0.95f * tmax(smooth(6, 7.6f, t) * (1 - smooth(9, 10.5f, t)), smooth(15.5f, 17, t) * (1 - smooth(18.5f, 20, t))) + 0.45f * smooth(6, 9, t) * (1 - smooth(19, 22, t)); }

// ------------------------------------------------------------------ the careers
struct JobType { const char* name; const char* what; int car; };
static const JobType JOBS[NJOB] = { { "DELIVERY", "parcels across town, any car. Vans get more", -1 }, { "TRUCKING", "long hauls in an eighteen wheeler", 16 }, { "TOWING", "fetch broken-down cars, any car with a hitch", -1 }, { "AMBULANCE", "reach the patient, then the hospital, gently", 11 }, { "FIRE CREW", "put burning cars out before they're lost", 15 } };
struct Job { bool on; int kind, stage; double x, z; float t, limit, dist, hold, hp0, wait, made; int pay, streak; bool placed; char goal[48]; };
static Job g_job; static bool g_jobMenu; static int g_jobSel;
static bool jobPlace(double fx, double fz, float r0, float r1, double& ox, double& oz) { GraphCache gc; for (int k = 0; k < 24; k++) { float a = rnd(0, 2 * PI), r = rnd(r0, r1); NodeId n; if (!nearestNode(fx + cosf(a) * r, fz + sinf(a) * r, n) || n.t == 0) continue; DP p = nodePos(n); float d = len2d((float)(p.x - fx), (float)(p.z - fz)); if (d < r0 * 0.7f || d > r1 * 1.3f || roadY(p.x, p.z) < 1) continue; ox = p.x; oz = p.z; return true; } return false; }
static void jobGoal(double x, double z, const char* what) { g_job.x = x; g_job.z = z; g_job.hold = 0; g_job.dist = len2d((float)(x - pWX()), (float)(z - pWZ())); snprintf(g_job.goal, sizeof g_job.goal, "%s", what); setWaypoint(x, z, what); }
static float jobBonus(int k) { return 1 + 0.06f * tmin(SV.jobs[k], 20); }
static void jobEnd(const char* why) {
    if (!g_job.on) return; for (Agent& a : g_ag) a.towed = false; g_pc.towM = 0; dropTagged(TAG_JOB); clearWaypoint(); g_job.on = false; if (why) toast("OFF SHIFT", why, GREY, 0, 2.4f);
    if (g_hire >= 0) { g_hire = -1; g_condLive = false; setPlayerCar(); } g_siren = false; }
static bool jobNext() {   // the next call of the same kind
    Job& J = g_job; J.stage = 0; J.t = J.wait = 0; J.limit = 0; J.placed = false; J.hp0 = g_pc.hp; double x, z; static const float R0[NJOB] = { 250, 400, 350, 400, 400 }, R1[NJOB] = { 700, 1000, 1000, 1000, 1000 }; if (!jobPlace(pWX(), pWZ(), R0[J.kind], R1[J.kind], x, z)) return false;
    static const char* G1[NJOB] = { "PICK UP THE PARCEL", "COLLECT THE LOAD", "BROKEN-DOWN CAR", "PATIENT", "CAR ON FIRE" }; jobGoal(x, z, G1[J.kind]); if (J.kind >= JK_AMBO) { J.limit = J.dist / 13 + 30; g_siren = hasSiren(g_pc.id); } return true; }
static bool jobStart(int k) {
    int id = JOBS[k].car; if (k == JK_TOW && g_pc.st.bike) { toast("NOT ON A BIKE", "you need something with a hitch", GREY, 0, 2); return false; } stopPursuit(); bool hire = id >= 0 && SV.car != id;
    g_job = Job(); g_job.on = true; g_job.kind = k; if (hire) { storeCond(); g_hire = id; vec3 p = g_pc.p; float yw = yawOf(g_pc.fwd()); double wx = wX(p.x), wz = wZ(p.z); g_condLive = false; Tune t; g_pc.init(id, t, CARS[id].paint); g_pmodel = modelFor(id, CARS[id].paint, t); placeCar(g_pc, wx, wz, yw, p.y); toast("ON HIRE", CARS[id].name, CYAN, 0, 2.4f); }
    if (!jobNext()) { jobEnd("no work round here"); return false; } toast(JOBS[k].name, g_job.goal, ORANGE, 1, 3); A.ui(S_CHECK, 0.5f); return true; }
static void jobPaid(int pay, const char* what) {
    Job& J = g_job; float late = J.limit > 0 && J.t > J.limit ? 0.5f : 1.0f, care = J.kind == JK_TOW ? 1.0f : clampf(1 - (J.hp0 - g_pc.hp) * 0.015f, 0.4f, 1); pay = (int)(pay * jobBonus(J.kind) * late * care * (g_hire >= 0 ? 0.7f : 1.0f)) / 10 * 10;
    SV.jobs[J.kind]++; J.streak++; J.made += pay; if (!g_cruise) { earn(pay, what); addRep(40 + pay / 40, JOBS[J.kind].name); } else toast(what, "", GOLD, 0, 2); LOG("job done: %s, %d after %.0f s (limit %.0f)", JOBS[J.kind].name, pay, J.t, J.limit); J.stage = 9; J.wait = 3; clearWaypoint(); }
static void towUpdate(float dt) {   // the car on your hook rolls along behind, pointing at it
    for (Agent& a : g_ag) if (a.towed) { Car& c = a.car; vec3 h = g_pc.p - g_pc.fwd() * (tailOf(g_pc.id) + 0.5f), to = h - c.p; to.y = 0; float l = len(to), want = noseOf(c.id) + 0.4f; if (l < 0.1f) continue; vec3 d = to * (1 / l), n = V(h.x - d.x * want, 0, h.z - d.z * want); vec3 was = c.p; GroundHit g; groundAt(WLD, wX(n.x), wZ(n.z), g, g_pc.p.y); c.p = V(n.x, g.h + c.st.cgH, n.z); if (dt > 1e-5f) c.v = (c.p - was) * (1 / dt); if (len(c.v) > 60) c.v = V(0, 0, 0);
        c.q = c.vq = basisQ(norm(d - g.n * dot(d, g.n)), g.n); c.yaw = atan2f(-d.x, -d.z); c.w = V(0, 0, 0); float roll = dot(c.v, d) * dt / c.st.wheelR; for (int i = 0; i < 4; i++) { c.wheelRot[i] += roll; c.comp[i] = c.st.Ls * 0.38f; } } }
static void jobUpdate(float dt) {
    Job& J = g_job; if (!J.on) return; if (g_race.on) { jobEnd(0); return; } if (J.stage == 9) { J.wait -= dt; if (J.wait <= 0) { if (jobNext()) toast("NEXT CALL", J.goal, ORANGE, 0, 2.4f); else jobEnd("no more work round here"); } return; }
    J.t += dt; vec3 at = toLocal(J.x, 0, J.z); float d = len2d(at.x - g_pc.p.x, at.z - g_pc.p.z), spd = g_pc.speed(); bool here = d < 18 && spd < 2.0f; int k = J.kind; float vanK = CARS[g_pc.id].style == BS_VAN ? 1.4f : CARS[g_pc.id].style == BS_BOX ? 1.6f : 1.0f; double x, z;
    if ((k == JK_TOW || k == JK_FIRE) && J.stage == 0) {   // there's a real car there once that bit of the world is loaded
        if (!J.placed && d < 330) { static const int BR[4] = { 0, 1, 2, 3 }; if (parkCar(J.x, J.z, 0, BR[(int)(rnd() * 4) & 3], TAG_JOB, 0.5f, 1.2f)) J.placed = true; }
        if (Agent* a = taggedCar(TAG_JOB)) { if (k == JK_FIRE) a->burnT = 1; J.x = wX(a->car.p.x); J.z = wZ(a->car.p.z); } else if (J.placed) { J.placed = false; }
        here = J.placed && d < (k == JK_FIRE ? 24.0f : 13.0f) && spd < 1.5f;
    }
    if (J.limit > 0 && J.t > J.limit && k >= JK_AMBO) { toast(k == JK_AMBO ? "TOO LATE" : "IT BURNED OUT", "take the next one", RED, 1, 2.6f); A.ui(S_LOSE, 0.5f); dropTagged(TAG_JOB); J.stage = 9; J.wait = 4; J.streak = 0; clearWaypoint(); return; }
    if (!here) { J.hold = 0; return; } J.hold += dt; if (k == JK_FIRE) for (int i = 0; i < 3; i++) { vec3 to = at - g_pc.p; to.y = 0; spawnPart(3, g_pc.p + V(0, 2.3f, 0), norm(to) * (6 + len(to) * 0.75f) + V(rnd(-0.6f, 0.6f), rnd(3, 5), rnd(-0.6f, 0.6f)), 1.2f, 0.2f, V(0, 0, 0)); }
    if (J.hold < (k == JK_FIRE ? 5.0f : k == JK_AMBO ? 2.5f : 1.0f)) return; A.ui(S_CHECK, 0.45f);
    if (k == JK_FIRE) { if (Agent* a = taggedCar(TAG_JOB)) { a->burnT = 0; a->car.hp = 5; } dropTagged(TAG_JOB); jobPaid(700 + (int)(tmax(0.0f, J.limit - J.t) * 14), "fire's out"); return; }
    if (J.stage == 1) { int base = k == JK_DELIVERY ? (int)((140 + J.dist * 0.3f) * vanK) : k == JK_TRUCK ? (int)(900 + J.dist * 0.42f) : k == JK_TOW ? (int)(300 + J.dist * 0.35f) : 650 + (int)(tmax(0.0f, J.limit - J.t) * 12); if (k == JK_TOW) { for (Agent& a : g_ag) a.towed = false; g_pc.towM = 0; dropTagged(TAG_JOB); }
        static const char* DONE[NJOB] = { "parcel delivered", "load delivered", "towed in", "patient delivered", "" }; jobPaid(base, DONE[k]); return; }
    // picked up: where to?
    J.stage = 1; J.t = 0; J.hp0 = g_pc.hp; bool ok = false; const char* to = k == JK_AMBO ? "HOSPITAL" : k == JK_TOW ? "TOW IT IN" : k == JK_TRUCK ? "DEPOT" : "DROP IT OFF";
    if (k == JK_TOW) { double bd = 1e18; for (const Poi& p : g_pois) if (p.type == POI_GARAGE) { double q = (p.x - pWX()) * (p.x - pWX()) + (p.z - pWZ()) * (p.z - pWZ()); if (q > 200 * 200 && q < bd) { bd = q; x = p.x; z = p.z; ok = true; } } if (Agent* a = taggedCar(TAG_JOB)) { a->towed = true; g_pc.towM = a->car.st.mass; } }
    if (!ok) ok = jobPlace(pWX(), pWZ(), k == JK_TRUCK ? 3500.0f : k == JK_AMBO ? 600.0f : 900.0f, k == JK_TRUCK ? 8000.0f : k == JK_AMBO ? 1300.0f : 2400.0f, x, z); if (!ok) { jobEnd("the customer changed their mind"); return; }
    jobGoal(x, z, to); J.limit = k == JK_TOW ? 0 : J.dist * 1.35f / (k == JK_TRUCK ? 15.0f : k == JK_AMBO ? 15.0f : 13.0f) + 30; toast(to, k == JK_TOW ? "take it easy with that behind you" : "", ORANGE, 0, 2.6f);
}
static void jobMarker() { const Job& J = g_job; if (!J.on || J.stage == 9) return; vec3 b = toLocal(J.x, 0, J.z); b.y = groundY(b.x, b.z); if (len2d(b.x - g_pc.p.x, b.z - g_pc.p.z) < 260) glowRing(b + V(0, 0.2f, 0), 9, 10.2f, V(1.0f, 0.55f, 0.15f), 24, g_t * 0.6f); }

// ------------------------------------------------------------------ spike strips: the police put one down ahead of you at three stars and up
struct Strip { double x, z; float y, yaw, t; }; static std::vector<Strip> g_strips; static float g_stripT = 14;
static bool layStrip(double x, double z, float yaw0) { double ox, oz; float yaw, oy; if (!WLD.fineAt(x, z) || !roadSpot(x, z, yaw0, ox, oz, yaw, oy, g_pc.p.y)) return false; Strip s = { ox, oz, oy, yaw, 0 }; g_strips.push_back(s); return true; }
static void stripUpdate(float dt) {
    if (g_heat.pursuit && heatStars() >= 3 && g_pc.speed() > 13) { g_stripT -= dt; if (g_stripT <= 0) { vec3 p = g_pc.p + norm(V(g_pc.v.x, 0, g_pc.v.z)) * 135.0f; if (layStrip(wX(p.x), wZ(p.z), yawOf(g_pc.v))) { g_stripT = rnd(18, 30); toast("SPIKE STRIP AHEAD", "go round it", RED, 0, 2.2f); } else g_stripT = 1; } }
    for (size_t i = 0; i < g_strips.size();) { Strip& s = g_strips[i]; s.t += dt; vec3 b = toLocal(s.x, s.y, s.z), f = dirFrom(s.yaw, 0), r = V(-f.z, 0, f.x); if (s.t > 45 || len2d(b.x - g_pc.p.x, b.z - g_pc.p.z) > 500) { g_strips[i] = g_strips.back(); g_strips.pop_back(); continue; }
        for (int w = 0; w < 4; w++) { vec3 e = g_pc.p + qrot(g_pc.q, g_pc.wheelLocal(w)) - b; if (g_pc.contact[w] && fabsf(e.y) < 2 && fabsf(dot(e, f)) < 0.3f + g_pc.speed() * dt * 0.6f && fabsf(dot(e, r)) < 2.4f && !g_god && !g_pc.flat(w)) { g_pc.part[PT_TYRE + w] = 0; A.ui(S_POP, 0.8f, 0.6f); } } i++; } }
static void drawStrips() { for (const Strip& s : g_strips) { vec3 b = toLocal(s.x, s.y + 0.05f, s.z) - g_camL; if (len(b) > 220) continue; quat q = qyaw(s.yaw); vec3 r = qrot(q, V(1, 0, 0)); obox(b, q, V(2.4f, 0.025f, 0.2f), col3(0.05f, 0.05f, 0.06f), 13); for (int i = -11; i <= 11; i++) obox(b + r * (i * 0.21f) + V(0, 0.06f, 0), q, V(0.02f, 0.06f, 0.02f), col3(0.7f, 0.7f, 0.72f), 12); } }

static void lifeReset() { g_inc = Incident(); g_incNext = 50; g_job = Job(); g_jobMenu = false; g_strips.clear(); g_stripT = 14; g_hire = -1; g_pc.towM = 0; }   // a new world

// ------------------------------------------------------------------ the state of your car: warnings, the spare, the gauges
static float g_spareT;
static int flatWheel() { for (int i = 0; i < 4; i++) if (g_pc.flat(i) && !(g_pc.st.bike && (i & 1))) return i; return -1; }
static bool spareReady() { return flatWheel() >= 0 && g_pc.speed() < 0.8f && !g_heat.pursuit && !g_race.on; }
static void careUpdate(float dt) {   // tell you once when something goes
    static float seen[PT_COUNT]; static int who = -1; if (who != g_pc.id) { who = g_pc.id; for (int i = 0; i < PT_COUNT; i++) seen[i] = g_pc.part[i]; }
    static const char* BAD[PT_COUNT] = { "it's losing power", "watch the temperature", "slow shifts, and the top gears are going", "it pulls to one side", "it wallows, and the grip suffers", "they need longer to stop", "", "", "", "" };
    for (int i = 0; i < PT_COUNT; i++) { float a = seen[i], b = g_pc.part[i]; seen[i] = b; if (i >= PT_TYRE) { if (a > 0.02f && b <= 0.02f) { bool told = false; for (const Toast& q : g_toasts) told = told || !strcmp(q.text, "FLAT TYRE"); if (!told) toast("FLAT TYRE", "stop and press T to fit the spare", RED, 0, 3); A.ui(S_POP, 0.6f, 0.5f); } } else if (a >= 0.5f && b < 0.5f) { char t[40]; snprintf(t, sizeof t, "%s DAMAGED", PART_NAME[i]); toast(t, BAD[i], ORANGE, 0, 2.8f); } }
    static float hotT; hotT -= dt; if (g_pc.temp > 116 && hotT <= 0) { hotT = 20; toast("OVERHEATING", "ease off, or the engine goes next", RED, 0, 3); } if (g_pc.temp > 112 && rnd() < dt * 7) spawnPart(0, bonnet(g_pc), g_pc.v * 0.5f + V(rnd(-0.4f, 0.4f), rnd(1, 2), rnd(-0.4f, 0.4f)), 1.0f, 0.3f, V(0.95f, 0, 0));
    if (spareReady() && (g_key['T'] || g_spareT > 0)) { g_spareT += dt; if (g_spareT > 3.5f) { g_spareT = 0; g_pc.part[PT_TYRE + flatWheel()] = 0.6f; toast("SPARE FITTED", "get a proper one at a garage", LIME, 0, 2); A.ui(S_CHECK, 0.4f); } } else g_spareT = 0;
    if (g_condLive && g_hire < 0 && SV.cars[g_pc.id].own) SV.cars[g_pc.id].c.km += g_pc.speed() * dt / 1000; }
static void drawCare(float x, float y) {   // four little tyres: how tall the bar is is the load on that wheel, the color its health
    float s = (float)S1; if (!g_pc.st.bike) { U.paper(x, y, 62 * s, 86 * s, C(0, 0, 0, 0)); for (int i = 0; i < 4; i++) { float px = x + (i & 1 ? 38 : 12) * s, py = y + (i < 2 ? 10 : 48) * s, w = 12 * s, h = 28 * s, k = clampf(g_pc.load[i] / 10.5f, 0, 1), hl = g_pc.part[PT_TYRE + i]; Col c = g_pc.flat(i) ? RED : hl < 0.35f ? inkOf(ORANGE) : INKP; U.rect(px, py, w, h, C(0, 0, 0, 0.16f)); U.rect(px, py + h * (1 - k), w, h * k, c); if (g_pc.slip[i] > 0.36f) U.rect(px - 2 * s, py + h + 1 * s, w + 4 * s, 2 * s, inkOf(RED)); } }
    float ty = y - 14 * s; auto warn = [&](const char* t, Col c) { U.textf(x + 60 * s, ty, c, S1, 2, "%s", t); ty -= 13 * s; }; if (g_pc.temp > 108) warn("HOT", RED); static const char* W[PT_TYRE] = { "ENGINE", "RADIATOR", "GEARBOX", "STEERING", "SUSPENSION", "BRAKES" }; for (int i = 0; i < PT_TYRE; i++) if (g_pc.part[i] < 0.5f) warn(W[i], g_pc.part[i] < 0.25f ? RED : ORANGE); if (g_wx.kind != WX_CLEAR || g_gnd.wet + g_gnd.snow > 0.1f) warn(g_gnd.flood > 0.6f ? "FLOODED" : g_gnd.snow > 0.3f ? "SNOW" : g_gnd.wet > 0.4f ? "WET ROAD" : WX_NAME[g_wx.kind], CYAN);
    if (spareReady()) { char b[48]; if (g_spareT > 0) snprintf(b, sizeof b, "FITTING THE SPARE %d%%", (int)(g_spareT / 3.5f * 100)); else snprintf(b, sizeof b, "T: FIT THE SPARE"); U.label(U.W / 2, U.H * 0.6f, b, ORANGE, 2 * S1, ORANGE); } }
static void drawJob() {
    const Job& J = g_job; if (!J.on || g_race.on) return; float s = (float)S1, x = 16 * s, y = 74 * s, w = 236 * s; U.slant(x, y, w, 46 * s, PANEL, ORANGE); U.text(x + 14 * s, y + 6 * s, J.stage == 9 ? "WAITING FOR A CALL" : J.goal, WHITE, S1); char d[24], t[24]; distStr(d, sizeof d, len2d((float)(J.x - pWX()), (float)(J.z - pWZ()))); float left = J.limit - J.t; timeStr(t, sizeof t, tmax(0.0f, left));
    if (J.stage != 9) { U.textf(x + 14 * s, y + 24 * s, GREY, S1, 0, "%s", d); if (J.limit > 0) U.textf(x + 100 * s, y + 24 * s, left < 12 ? RED : GOLD, S1, 0, "%s", left > 0 ? t : "LATE"); } U.textf(x + w - 12 * s, y + 24 * s, DIM, S1, 2, "J: END SHIFT"); }
static void jobMenu() {
    float s = (float)S1, w = 460 * s, h = 330 * s, x = (U.W - w) / 2, y = (U.H - h) / 2; U.paper(x, y, w, h, ORANGE); U.text(x + 24 * s, y + 16 * s, "WORK", WHITE, 3 * S1); const char* n[NJOB + 1]; std::string v[NJOB + 1]; char b[48];
    for (int i = 0; i < NJOB; i++) { n[i] = JOBS[i].name; snprintf(b, sizeof b, "%d DONE  +%d%%", SV.jobs[i], (int)(jobBonus(i) * 100 - 99.5f)); v[i] = b; } n[NJOB] = "NOT NOW"; int c = menu(n, v, NJOB + 1, g_jobSel, x + 24 * s, y + 58 * s, w - 48 * s, 32 * s, true, 0, 0, 0);
    if (g_jobSel < NJOB) { int id = JOBS[g_jobSel].car; U.text(x + 24 * s, y + 258 * s, JOBS[g_jobSel].what, GREY, S1); U.text(x + 24 * s, y + 276 * s, id < 0 ? "in the car you're in" : SV.car == id ? "in your own, for full pay" : "you'd get one on hire, for 70% of the pay", GREY, S1); }
    if (c == NJOB || menuBack() || hitAny('J')) { g_jobMenu = false; g_hit[VK_ESCAPE] = false; return; } if (c >= 0) { g_jobMenu = false; jobStart(c); } }
