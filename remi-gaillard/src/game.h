// game.h - the player: twin-stick running, and four ways of handling the ball that the shoulder buttons and triggers switch
// between. The feet never move the ball by decree. They plan a contact point and a foot velocity and then hit it (Phys::strike)
// or press on it (Phys::press), and what the ball does after that is up to ball.h.
#pragma once
#include "bins.h"
#include "boot.h"
#include "ui.h"
#include "audio.h"

struct Pad { float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0; bool a = 0, b = 0, x = 0, y = 0, lb = 0, rb = 0, l3 = 0, r3 = 0, start = 0, back = 0, up = 0, down = 0, left = 0, right = 0; bool on = false, sony = false; };
// L2 and R2 of a PlayStation pad: each is a button and also one of two axes, and drivers do not agree on which axis is whose. The first pull
// of one alone tells. Until then, and on pads whose triggers are only buttons, a pull counts as a full one
struct Triggers {
    int order = 0;      // 1: u is L2 and v is R2, 2: the other way round, 0: not known
    void read(float u, float v, bool l2, bool r2, float& lt, float& rt) {
        if (l2 != r2 && (u > 0.02f) != (v > 0.02f)) order = (u > 0.02f) == l2 ? 1 : 2;
        auto pull = [&](bool on, float a) { return !on ? 0.0f : !order ? 1.0f : clampf(a / 0.92f, 0.15f, 1); }; lt = pull(l2, order == 2 ? v : u); rt = pull(r2, order == 2 ? u : v);
    }
};
struct Tune { const char* name; double* v; double lo, hi, step, def; const char* fmt; int kind; };      // kind 0 number, 1 heading, 2 which surface is being edited, 3 quit, 4 retry, 5 the page with the controls, 6 back to the level select

struct Feel {
    double jog = 5.2, sprint = 8.2, closeSpeed = 2.6, soleSpeed = 2.2, accel = 15, lookX = 210, lookY = 120, curve = 1.7, invert = 0, deadzone = 0.15, turnAssist = 0.9, camBall = 0.8, watch = 1;
    double fov = 125, bend = 0.4, rise = 0.8, sharp = 1, bob = 1, act = 1, physics = 0;      // the eye: see struct Lens and headcam.inc
    double leadJog = 0.50, leadSprint = 0.90, reach = 0.95, touchLine = 0.72, closeRest = 0.16, magnet = 1, kickMax = 27, offset = 0.88, charge = 0.60, vary = 1, wild = 1, lefty = 0, volume = 0.8, rumble = 0.6, grass = 1, limit = 120;
};

struct Game {
    enum Mode { RUN, CLOSE, SOLE, STRIKE };
    enum Swing { NONE, PUSH, KICK, SCOOP };
    Phys W; Feel K; Audio* A = 0; char cfg[512] = ""; bool pausedByPad = false, quit = false, fullscreenReq = false;
    vec3 pos = { 0, 0, 24 }, vel = { 0, 0, 0 }, ppos = { 0, 0, 24 }; float yaw = 0, pitch = -0.42f, pyaw = 0, ppitch = -0.42f, vy = 0, lookVx = 0, lookVy = 0, phase = 0, bobT = 0, speedAmt = 0; vec3 wish = { 0, 0, 0 };
    int cur = 0, mode = RUN, station = 0; float cool = 0, power = 0, aimX = 0, aimY = 0, buffer = 0, bufPower = 0, now = 0, own = 0; bool charging = false, soling = false, soleOn = false, passOn = false; Pad pad, was; bool stillLooks = false; float heldX = 0, heldY = 0, lookT = 0, baseX = 0, baseY = 0, baseT = 0, calm = 9, inBush = 0, rustle = 0;      // the right thumb, see tick; how deep in a bush
    struct Kick { int kind = NONE, foot = 0; float t = 0, pre = 0.07f, post = 0.16f, power = 0; d3 c = { 0, 0, 1 }; vec3 at = { 0, 0, 0 }; d3 v = { 0, 0, 0 }, vf = { 0, 0, 0 }; bool done = false; } sw; int lastFoot = 0; vec3 spot = { 0, 0, 0 }; int spotBall = -1; float mine = 0;      // where the last strike was taken, and with which ball; how much longer the ball counts as being dribbled
    vec3 foot[2], pfoot[2]; float footPitch[2] = { 0, 0 }; std::vector<Ball> prev;
    bool view = false, slow = false, menu = false; int level = -1; bool newWorld = false; enum { MAXB = 36 }; float outT[MAXB] = {}, highT[MAXB] = {}; bool many = false; int sel = 0, top = 0, surfSel = 0, page = 0; float held = 0, rumLo = 0, rumHi = 0, label = 0; Impact lastHit = {}; bool haveHit = false; std::vector<vec3> trail; float trailT = 0; int touches = 0; char toast[64] = "";
    std::vector<Tune> tunes; struct Knock { vec3 p = { 0, 0, 0 }; float a = 0, t = 9; } knock[4]; int knockAt = 0; std::vector<Mesh> netMesh; Guy him; Mesh body;      // where the fence is still shaking; the nets as last drawn

    // R1 strikes and R2 passes, and a face button pressed during the windup says how. Spot on the ball (x: towards the inside of the foot that hits it),
    // least and most power, how steeply it goes up (below 0: whatever the spot gives)
    enum Type { SHOOT, PASS, LOFT }; enum Mod { PLAIN, CURLED, OUTSIDE, CHIP, LOW }; struct Spec { float x, y, lo, hi, rise; }; int type = SHOOT, mod = PLAIN; bool aimed = false; float modAt[5] = { 0, 0, 0, 0, 0 }, yT = -1;
    Spec spec(int foot_) const {
        static const Spec S[3][5] = { { { 0, 0, 0.04f, 1, -1 }, { 0.53f, -0.53f, 0.04f, 0.92f, -1 }, { -0.58f, -0.30f, 0.04f, 0.92f, -1 }, { 0.10f, -0.70f, 0.14f, 0.56f, 0.70f }, { 0.28f, 0.04f, 0.06f, 1, 0.03f } },
            { { 0.40f, 0.05f, 0.08f, 0.50f, 0 }, { 0.62f, -0.10f, 0.10f, 0.55f, 0 }, { -0.62f, -0.05f, 0.10f, 0.55f, 0 }, { 0.10f, -0.65f, 0.12f, 0.36f, 0.60f }, { 0.40f, 0.05f, 0.08f, 0.50f, 0 } },
            { { 0.20f, -0.60f, 0.26f, 0.74f, 0.50f }, { 0.55f, -0.50f, 0.28f, 0.80f, 0.42f }, { -0.55f, -0.45f, 0.28f, 0.80f, 0.42f }, { 0.10f, -0.70f, 0.22f, 0.66f, 0.75f }, { 0.20f, -0.60f, 0.26f, 0.74f, 0.50f } } };
        Spec q = S[type][mod]; if (!foot_) q.x = -q.x; return q;
    }
    // which one it is, by button: L1 the plain one, square, circle, triangle, cross. Cross keeps a strike low and makes a pass a long one, which can still be curled
    void pick(int i) { if (i == 0) { mod = PLAIN; if (type == LOFT) type = PASS; } else if (i < 4) mod = i; else if (type == SHOOT) mod = LOW; else type = LOFT; }
    float force() const { const Spec q = spec(1); return q.lo + (q.hi - q.lo) * powf(power, 1.25f); }
    // Letting go of the ball. 1: for a moment, it rolls on ahead and is yours again when you catch up with it. 2: altogether
    int loose = 0, looseBall = 0; float looseT = 0, pullT = 0; bool wasFar = false; vec3 heading = { 0, 0, -1 };
    void letBall(int how) { loose = how; looseBall = cur; looseT = pullT = 0; wasFar = false; own = mine = 0; heading = len(vel) > 0.1f ? norm(vel) : fwd(); if (sw.kind != KICK || !sw.done) sw = Kick(); }

    vec3 fwd() const { return V(sinf(yaw), 0, -cosf(yaw)); }
    vec3 right() const { return V(cosf(yaw), 0, sinf(yaw)); }
    Ball& ball() { return W.balls[cur]; }

    // ------------------------------------------------------------------ settings
    void list() {
        BallParams d; Feel f; tunes.clear(); BallParams& P = W.P;
        auto H = [&](const char* n) { Tune t = { n, 0, 0, 0, 0, 0, "", 1 }; tunes.push_back(t); };
#define TP(n, m, lo, hi, st, fm) { Tune t = { n, &P.m, lo, hi, st, d.m, fm, 0 }; tunes.push_back(t); }
#define TF(n, m, lo, hi, st, fm) { Tune t = { n, &K.m, lo, hi, st, f.m, fm, 0 }; tunes.push_back(t); }
        if (screen == PLAY && run.on) { Tune t = { "Retry", 0, 0, 0, 0, 0, "", 4 }; tunes.push_back(t); } if (screen == PLAY) { Tune t = { "Level select", 0, 0, 0, 0, 0, "", 6 }; tunes.push_back(t); } { Tune t = { "All the buttons and modes", 0, 0, 0, 0, 0, "", 5 }; tunes.push_back(t); }
        H("CAREER"); TF("Time limit", limit, 30, 600, 10, "%.0f s")
        H("VIEW"); TF("Field of view, sideways", fov, 90, 130, 1, "%.0f deg") TF("Edge compression, sides", bend, 0, 1, 0.05, "%.2f") TF("Edge compression, up and down", rise, 0, 1, 0.05, "%.2f") TF("Sharpness", sharp, 0.5, 1.25, 0.05, "%.2f") TF("Head motion", bob, 0, 2, 0.1, "%.1f") TF("Head motion, playing the ball", act, 0, 2, 0.1, "%.1f") TF("Show the physics", physics, 0, 1, 1, "%.0f")
        H("CONTROLS"); TF("Look speed, sideways", lookX, 60, 420, 10, "%.0f deg/s") TF("Look speed, up and down", lookY, 40, 300, 10, "%.0f deg/s") TF("Look curve", curve, 1, 3, 0.1, "%.1f") TF("Invert up and down", invert, 0, 1, 1, "%.0f") TF("Stick dead zone", deadzone, 0.02, 0.4, 0.01, "%.2f") TF("Turn into the run", turnAssist, 0, 3, 0.1, "%.1f") TF("Camera follows the ball", camBall, 0, 2, 0.1, "%.1f") TF("Watch the ball you struck", watch, 0, 1, 1, "%.0f") TF("Rumble", rumble, 0, 1, 0.1, "%.1f") TF("Volume", volume, 0, 1, 0.05, "%.2f") TF("Grass blades", grass, 0, 1.5, 0.1, "%.1f")
        H("DRIBBLING"); TF("Jog speed", jog, 2, 8, 0.1, "%.1f m/s") TF("Sprint speed", sprint, 4, 11, 0.1, "%.1f m/s") TF("Close control speed", closeSpeed, 1, 5, 0.1, "%.1f m/s") TF("Sole speed", soleSpeed, 1, 5, 0.1, "%.1f m/s") TF("Acceleration", accel, 4, 40, 1, "%.0f m/s2") TF("Touch length, jog", leadJog, 0.25, 1.2, 0.05, "%.2f s") TF("Touch length, sprint", leadSprint, 0.3, 2, 0.05, "%.2f s") TF("Legs run to the ball", magnet, 0, 1, 0.1, "%.1f") TF("Reach of the foot", reach, 0.6, 1.4, 0.05, "%.2f m") TF("Time between close touches", closeRest, 0.06, 0.5, 0.01, "%.2f s") TF("Fastest foot", kickMax, 8, 40, 1, "%.0f m/s") TF("Stick reaches round the ball", offset, 0, 0.94, 0.02, "%.2f R") TF("Time to a full strike", charge, 0.3, 1.5, 0.05, "%.2f s") TF("Windups vary by", vary, 0, 3, 0.1, "%.1f") TF("Strike inaccuracy", wild, 0, 3, 0.1, "%.1f") TF("Left-footed", lefty, 0, 1, 1, "%.0f")
        H("BALL"); TP("Radius", radius, 0.05, 0.4, 0.005, "%.3f m") TP("Mass", mass, 0.05, 5, 0.01, "%.2f kg") TP("Casing thickness", casing, 0.001, 0.4, 0.001, "%.3f m") TP("Valve imbalance", valve, 0, 0.5, 0.002, "%.3f") TP("Stiffness", stiffness, 5000, 200000, 1000, "%.0f N/m") TP("Bounce lost per m/s", bounceLoss, 0, 0.03, 0.001, "%.3f") TP("No bounce below", restSpeed, 0.05, 1, 0.05, "%.2f m/s") TP("Sideways bounce", tangentBounce, 0, 0.8, 0.02, "%.2f") TP("Foot mass", footMass, 0.3, 10, 0.1, "%.1f kg")
        H("AIR"); TP("Gravity", gravity, 0, 25, 0.1, "%.2f m/s2") TP("Air density", airDensity, 0, 10, 0.05, "%.2f kg/m3") TP("Drag, slow", dragSlow, 0, 1.5, 0.01, "%.2f") TP("Drag, fast", dragFast, 0, 1.5, 0.01, "%.2f") TP("Drag crisis at", crisis, 2, 40, 0.5, "%.1f m/s") TP("Drag from spin", dragSpin, 0, 1, 0.01, "%.2f") TP("Magnus lift, curl", magnus, 0, 4, 0.05, "%.2f") TP("Spin decay", spinDecay, 0, 0.2, 0.001, "%.3f") TP("Knuckleball flutter", knuckle, 0, 1, 0.01, "%.2f") TP("Buoyancy", buoyancy, 0, 1, 1, "%.0f") TP("Wind, east", windX, -20, 20, 0.5, "%.1f m/s") TP("Wind, south", windZ, -20, 20, 0.5, "%.1f m/s") TP("Gusts", gust, 0, 15, 0.5, "%.1f m/s") TP("Physics steps per tick", substeps, 1, 16, 1, "%.0f (x 120 Hz)")
        H("SURFACES"); { Tune t = { "Surface", 0, 0, 0, 0, 0, "", 2 }; tunes.push_back(t); } Surf& s = W.surf[surfSel]; const Surf& s0 = SURF0[surfSel];
#define TS(n, m, lo, hi, st) { Tune t = { n, &s.m, lo, hi, st, s0.m, "%.3f", 0 }; tunes.push_back(t); }
        TS("  Bounce", bounce, 0, 1, 0.01) TS("  Static friction", grip, 0, 2, 0.01) TS("  Kinetic friction", slide, 0, 2, 0.01) TS("  Rolling resistance", roll, 0, 1, 0.002) TS("  Drag on the ball", drag, 0, 5, 0.05) TS("  Eats vertical spin", drill, 0, 10, 0.1)
        { Tune t = { "Quit", 0, 0, 0, 0, 0, "", 3 }; tunes.push_back(t); }
    }
    void save() { if (!cfg[0]) return; FILE* f = fopen(cfg, "w"); if (!f) return; for (int c = 0; c < NCAREER; c++) { const char* k = SAVED[c]; fprintf(f, "%scareer=%u\n%skings=%d\n%sdown=%u\n", k, prog[c].done, k, (int)prog[c].kinged, k, prog[c].down); if (c == 2) fprintf(f, "%sglass=%llu\n", k, (unsigned long long)prog[c].glass); } for (const Tune& t : tunes) if (t.kind == 0 && t.name[0] != ' ') fprintf(f, "%s=%.9g\n", t.name, *t.v); for (int i = 0; i < SF_COUNT; i++) { const Surf& s = W.surf[i]; fprintf(f, "surface %d=%.9g %.9g %.9g %.9g %.9g %.9g\n", i, s.bounce, s.grip, s.slide, s.roll, s.drag, s.drill); } fclose(f); }
    void load() { FILE* f = cfg[0] ? fopen(cfg, "r") : 0; if (!f) return; char l[256]; while (fgets(l, sizeof l, f)) { char* e = strchr(l, '='); if (!e) continue; *e++ = 0; int i; { const int c = !strncmp(l, SAVED[1], 6) ? 1 : !strncmp(l, SAVED[2], 4) ? 2 : 0; const char* k = l + strlen(SAVED[c]); if (c == 2 && !strcmp(k, "glass")) { prog[c].glass = strtoull(e, 0, 10) & allGlass(); continue; } if (!strcmp(k, "career")) { prog[c].done = (u32)atoi(e) & full(c); continue; } if (!strcmp(k, "kings")) { prog[c].kinged = atoi(e) != 0; continue; } if (!strcmp(k, "down")) { prog[c].down = (u32)atoi(e) & allDown(c); continue; } } if (!strcmp(l, "targets")) { const u32 m = (u32)atoi(e); prog[0].down = (m & 0x1FFF) | (m >> 15 & 1) << 13; continue; } if (sscanf(l, "surface %d", &i) == 1 && i >= 0 && i < SF_COUNT) { Surf s = W.surf[i]; if (sscanf(e, "%lf %lf %lf %lf %lf %lf", &s.bounce, &s.grip, &s.slide, &s.roll, &s.drag, &s.drill) == 6) W.surf[i] = s; continue; } for (Tune& t : tunes) if (t.kind == 0 && !strcmp(t.name, l)) *t.v = clampd(atof(e), t.lo, t.hi); } fclose(f); for (int c = 0; c < 2; c++) { prog[c].done &= ~(1u << G_TARGETS); if (prog[c].down == allDown(c)) prog[c].done |= 1u << G_TARGETS; } }      // "targets" is from when there were 21, some of them gone now, and before that there were only four

    // ------------------------------------------------------------------ setup
    void init(Audio* a) { A = a; W.balls.clear(); for (int i = 0; i < 4; i++) W.add(D(0, 1, 0)); list(); load(); go(station); }
    static int firstOf(int lv) { for (int i = 0; i < NSTATIONS; i++) if (STATIONS[i].level == lv) return i; return 0; }
    void enter(int lv) { if (lv == level) return; level = lv; buildLevel(lv, W); him.sit(W, lv); bins.clear(); if (lv == LV_UNDER) for (int i = 0; i < 3; i++) { bins.push_back(Bin()); bins.back().add(W, Under::bins()[i]); } setGlass(0); for (Knock& k : knock) k = Knock(); newWorld = true; }      // newWorld: the picture has to be rebuilt too
    void worldMesh(Mesh& m) { m.clear(); meshLevel(level, W, m); newWorld = false; }
    void go(int s) {
        station = (s + NSTATIONS) % NSTATIONS; const Station& S = STATIONS[station]; enter(S.level); for (Bin& b : bins) b.stand(W); setGlass(0); memset(outT, 0, sizeof outT); memset(highT, 0, sizeof highT); memset(binT, 0, sizeof binT); pos = ppos = V(S.x, 0, S.z); yaw = pyaw = S.yaw; pitch = ppitch = -0.58f; vel = V(0, 0, 0); vy = lookVx = lookVy = own = 0; head = Head(); seek = Seek(); eyes = Watching(); soleOn = false; loose = 0; yT = -1; dropStrike(); stillLooks = false; lookT = baseX = baseY = inBush = 0; calm = 9; place(0, 0.9f); cur = 0; spotBall = -1; mine = 0; had = 1; poss = near_ = rollS = 0; for (Tap& t : tap) t = Tap();
        scatter(); snprintf(toast, sizeof toast, "%s", S.name); label = 2; sw = Kick(); charging = false; W.sole.on = false; standStill(); prev = W.balls; trail.clear();
    }
    void scatter() {      // the other balls, lying about all over the level. many off: only the three the self-tests know
        static const float T[3][2] = { { 6, 4 }, { 7.2f, 4.12f }, { 7.2f, 3.88f } }; const std::vector<vec3> at_ = many ? ballSpots(level) : std::vector<vec3>(); const int n = many ? tmin((int)at_.size(), MAXB - 1) : 3; W.balls.resize(1); prev.resize(1); while ((int)W.balls.size() < 1 + n) W.add(D(0, 1, 0)); u32 s = 77; prev = W.balls;
        for (int i = 0; i < n; i++) { if (!many) { put(1 + i, V(T[i][0], (float)W.P.radius, T[i][1])); continue; } W.balls[1 + i].q = qnorm({ rnd01(s) - 0.5, rnd01(s) - 0.5, rnd01(s) - 0.5, rnd01(s) - 0.5 }); home(1 + i, at_[i]); }
    }
    bool onGoal(const Ball& b) const { for (const Net& N : W.net) if (b.p.x > N.lo.x - 0.15f && b.p.x < N.hi.x + 0.15f && b.p.z > N.lo.z - 0.15f && b.p.z < N.hi.z + 0.15f && b.p.y > N.hi.y - 0.35f && b.p.y < N.hi.y + 0.5f) return true; return false; }      // lies on top of one
    void home(int i, vec3 p) { p.y = Yard::floorAt(W, V(p.x, 0, p.z), p.y + 0.3f) + (float)W.P.radius + 0.001f; put(i, p); }
    void giveBack(int i) {      // a ball nobody can get at any more. The one you play comes to your feet, any other goes back to where it lay
        outT[i] = highT[i] = 0; if (i == looseBall) loose = 0; if (many && i && i != cur) { const std::vector<vec3> at_ = ballSpots(level); if (i <= (int)at_.size()) { home(i, at_[i - 1]); return; } } place(i, 1);
    }
    void put(int i, vec3 p) { Ball& b = W.balls[i]; quat q = b.q; memset(&b, 0, sizeof b); b.q = q; b.p = D(p); b.sqN = b.tn = D(0, 1, 0); b.hit.surf = -1; if (i < (int)prev.size()) prev[i] = b; if (i < MAXB) run.shot[i].on = false; }
    void place(int i, float ahead) { vec3 p = pos + fwd() * ahead; Bounds o = boundsOf(level); p.x = clampf(p.x, o.x0 + 0.3f, o.x1 - 0.3f); p.z = clampf(p.z, o.z0 + 0.3f, o.z1 - 0.3f); p.y = Yard::floorAt(W, p, 1.0f) + (float)W.P.radius + 0.001f; put(i, p); }

    void again() {      // the ball you last struck lies still where you struck it, on the ground if that was a volley. You stay where you are
        if (spotBall < 0) { snprintf(toast, sizeof toast, "NO STRIKE YET"); label = 1.2f; return; }
        cur = spotBall; vec3 p = spot; p.y = Yard::floorAt(W, p, 0.05f) + (float)W.P.radius + 0.001f; put(cur, p); outT[cur] = own = mine = 0; loose = 0; charging = false; dropStrike(); sw = Kick(); trail.clear();
    }

    // ------------------------------------------------------------------ the feet and the ball
    float ballDist(const Ball& b) const { return len2d(F(b.p) - pos); }
    bool reachable(const Ball& b, float r) const { return ballDist(b) < r && b.p.y - pos.y < 0.55 + W.P.radius && b.p.y > pos.y - 0.2 && !binned(b); }
    // where the ball will be, seen from you, once a swing of t seconds gets there; and whether a boot can meet it. A volley reaches up to the hip
    vec3 later(const Ball& b, float t) const { vec3 p = F(b.p) + F(b.v) * t; if (!b.touch) p.y -= 0.5f * (float)W.P.gravity * t * t; if (b.p.y > pos.y) p.y = tmax(p.y, pos.y + (float)W.P.radius); return p - (pos + vel * t); }
    bool meets(vec3 r, float extra = 0) const { return len2d(r) < K.reach + extra && r.y < 1.15f + extra && r.y > -0.2f; }
    float closing(const Ball& b) const { vec3 r = flat(F(b.p) - pos); float d = len(r); return d > 0.01f ? dot(vel - F(b.v), r) * (1 / d) : 0; }      // how fast it gets nearer
    // While you strike, only a ball you are already dribbling gets touches. One that is flying or coming at you is left alone for the boot
    bool keeps(const Ball& b) const { vec3 r = flat(F(b.p) - pos); float d = len(r); return (mine > 0 || ((b.touch || b.asleep) && len(b.v) < 1.5 && d < 1.6f && buffer <= 0)) && b.p.y - pos.y < 0.35 && !(d > 0.05f && dot(F(b.v), r) < -1.0f * d); }      // or one that lies in your way: running over it you take it along
    // the velocity (once it rolls) that brings the ball to where the next touch will be, when it will be
    d3 wantRun(const Ball& b, bool sharp) const {
        vec3 p = F(b.p); if (len(wish) < 0.3f) { vec3 e = flat(pos + fwd() * 0.52f - p); vec3 v = e * 2.0f + vel * 0.5f; float l = len(v); return D(l > 2.5f ? v * (2.5f / l) : v); }
        // legs take time to turn, so the ball is played to where they will be by then, not to where they would be if they turned at once
        vec3 dir = norm(wish), vp = mix(vel, wish, 0.7f), dv = wish - vel; float sp = len(vp), turnT = len(dv) / (float)K.accel, T = lerpf((float)K.leadJog, (float)K.leadSprint, clampf((sp - (float)K.jog) / tmax(0.5f, (float)(K.sprint - K.jog)), 0, 1)); if (sp < 3) T = tmin(T, 0.38f); if (charging) T = tmin(T, (float)K.leadJog); const bool taps = !sharp && fast(); if (taps) T = tapTime(T); if (sharp) T = tmin(T, 0.36f); T = tmax(T, turnT + 0.15f);
        vec3 d = flat(pos + wish * T - dv * (turnT * 0.5f) + dir * (float)K.touchLine - p); float L = len(d); if (L < 0.01f) return D(vp); float v = L / T; v += 0.5f * T * (float)W.rollDecel(W.groundSurf(p.x, p.z), v); if (taps && len(dv) < 2) v = tmax(v * 0.8f, dot(vel, dir) + ahead_(dot(flat(p - pos), dir) - (float)K.touchLine - 0.005f, slowsBy(p, v), T - 0.075f)); return D(d * (tmin(v, 13.0f) / L));
    }
    vec3 closeSpot(float side, float along) const { return right() * (pad.rx * side) + fwd() * ((soling ? 0.42f : 0.50f) + pad.ry * along); }
    d3 wantClose(const Ball& b) const { vec3 e = flat(pos + closeSpot(0.45f, 0.30f) - F(b.p)), v = mix(vel, wish, 0.4f) + e * (1 / 0.22f); float l = len(v); return D(l > 6.5f ? v * (6.5f / l) : v); }
    d3 pushC(const Ball& b, d3 want, d3& vf) const { d3 dv = W.pushFor(b, want), c; if (!b.touch) dv.y = -b.v.y * 0.8; vf = W.footFor(b, dv, 0.12, c); return c; }

    void startSwing(int kind, float pre, d3 c) {
        vec3 at = F(ball().p + c * W.P.radius) - pos; float side = dot(at, right()); const int f = kind == KICK ? side > 0 : touchFoot(at); sw = Kick(); sw.kind = kind; sw.pre = pre; sw.c = c; sw.foot = lastFoot = f;
    }
    // Where the right stick says the ball is hit, and the swing that sends it off the way you look. A ball hit on its right goes off to the left, so
    // the whole approach is turned, the way a player runs up from the side. One that is going to curl is started wide enough to come back in after BACK
    // meters. The body only makes up for a spot up to FAIR of the way out: beyond that the boot slices round the ball, which goes wide and bends more
    static constexpr double FAIR = 0.75, BACK = 20;
    d3 kickAim(d3& vf, float pw) {
        Ball& b = ball(); const double m = sqrt((double)aimX * aimX + (double)aimY * aimY), fair = m > FAIR ? FAIR / m : 1, low = tmax(0.0, -aimY * fair), sp = 4 + (K.kickMax - 4) * pw, set = spec(1).rise, rise = set >= 0 ? set : 0.045 + 0.16 * low + 0.45 * low * low * low + 0.11 * fabs(aimX) * fair; double turn = 0, tilt = 0; d3 lead = D(0, 0, 0);
        const auto from = [&](double k) { const double a = yaw + turn, sx = aimX * k * K.offset, sy = aimY * k * K.offset; const d3 dir = D(sin(a) * cos(tilt), sin(tilt), -cos(a) * cos(tilt)), r = D(cos(a), 0, sin(a)), u = cross(r, dir); vf = dir * sp; return norm(dir * -sqrt(tmax(0.05, 1 - sx * sx - sy * sy)) + r * sx + u * sy); };
        for (int i = 0; i < 14; i++) { const d3 c = from(fair); if (dot(vf - b.v, -c) <= 0.1) break; const Ball keep = b; W.strike(cur, c, vf, false); const double got = atan2(b.v.x, -b.v.z), high = atan2(b.v.y, len(flat(b.v))); if (i == 7) lead = bends(b); b = keep; turn = clampd(turn - remainder(got - yaw + lead.x * (type == PASS ? 0.4 : 0.9), 2 * PI), -0.9, 0.9); tilt = clampd(tilt - (high - tmax(0.02, set >= 0 ? set : rise - lead.y)) * 0.8, -0.8, set > 0 ? 1.1 : 0.8); }
        return from(1);
    }
    d3 bends(Ball q) {      // how far a struck ball will have curled to the right (x) and up (y) after BACK meters, as angles. Played through beforehand, without the ground
        const BallParams P0 = W.P; W.P.knuckle = W.P.gravity = W.P.buoyancy = 0; const d3 p0 = q.p, f = norm(flat(q.v)), r = D(-f.z, 0, f.x); const double v0 = atan2(q.v.y, len(flat(q.v))); double way = 0; for (int i = 0; i < 90 && way < BACK; i++) { W.kick(q, 1 / 60.0); q.p += q.v * (1 / 60.0); way = dot(q.p - p0, f); } W.P = P0; return way > 1 ? D(atan2(dot(q.p - p0, r), way), clampd(atan2(q.p.y - p0.y, way) - v0, -0.15, 0.25), 0) : D(0, 0, 0);
    }
    // Nobody hits the exact spot they aim at. How far off, in ball radii: mostly too low, and worse when sprinting, from an off angle, with the weaker foot
    // or with the outside of the boot. The inside of the foot, low and three quarters of the way out, is what a leg does best
    int strong() const { return K.lefty > 0.5 ? 0 : 1; }
    u32 luck = 20261226; float missX = 0, missY = 0, wildness = 0, shown = 0, shownX[2] = { 0, 0 }, shownY[2] = { 0, 0 };
    void slipUp(int foot_, vec3 r) {
        const float side = foot_ ? 1.0f : -1.0f, run = smooth((float)K.jog * 0.85f, (float)K.sprint * 0.97f, tmin(pace, len(vel) + 2)), a = len(flat(r)) > 0.1f ? fabsf(wrapAngle(yawOf(flat(r)) - yaw)) : 0, b = len(vel) > 2 ? fabsf(wrapAngle(yawOf(vel) - yaw)) : 0, ax = aimX * side;
        const float sweet = 1 - smooth(0.12f, 0.45f, len(V(ax - 0.53f, aimY + 0.53f, 0))); wildness = 0.065f * (float)K.wild * (type == PASS ? 0.45f : type == LOFT ? 0.6f : 1.0f) * (1 + 1.2f * run + 1.0f * smooth(0.35f, 1.3f, tmax(a, b)) + (foot_ == strong() ? 0 : 0.8f) + 0.5f * smooth(0.15f, 0.8f, -ax)) * (1 - 0.4f * sweet);
        const auto bell = [&] { const float p = rnd01(luck), q = rnd01(luck); return (p + q - 1) * 2.45f; }; missX = bell() * wildness; missY = (bell() * 0.8f - 0.9f) * wildness;
    }
    // moves the contact point by that much. In the very middle it is the tip of the boot with everything behind it: harder, and it takes the spin off the ball
    void spoil(d3& c, d3& vf, float pw) {
        const Ball& b = ball(); const double sp = len(vf); const d3 dir = norm(vf), r = norm(cross(dir, D(0, 1, 0)), D(right())), u = cross(r, dir); double x = dot(c, r) + missX, y = dot(c, u) + missY, m = sqrt(x * x + y * y); if (m > 0.91) { x *= 0.91 / m; y *= 0.91 / m; m = 0.91; } c = dir * -sqrt(1 - m * m) + r * x + u * y; shownX[1] = (float)x; shownY[1] = (float)y;
        const d3 n = -c, skin = cross(b.w, c * W.P.radius), past = b.v - n * dot(b.v, n), still = past - skin * 0.6; double tip = 1 - smoothd(0.10, 0.32, m); vf = vf * (1 + 0.30 * tip * pw); tip *= 1 - smoothd(1, 3, len(past)); const d3 along = vf - n * dot(vf, n); vf = n * dot(vf, n) + along * (1 - 0.85 * tip) + still * (0.85 * tip);
        const double v0 = dot(vf - b.v, n), least = tmin(2.5, sp * 0.4); if (v0 < least) vf += n * (least - v0);
    }
    void hit() {
        Ball& b = ball(); sw.done = true; if (sw.kind != KICK && !reachable(b, (float)K.reach + 0.12f)) return; d3 vf, c = sw.c;
        if (sw.kind == PUSH) { d3 want = mode == CLOSE ? wantClose(b) : wantRun(b, false); c = pushC(b, want, vf); double l = len(vf); if (l > 18) vf = vf * (18 / l); }
        else if (sw.kind == KICK) { cool = 0.45f; if (len(flat(b.v - sw.v)) > 2.0) vf = sw.vf; else { c = kickAim(vf, sw.power); spoil(c, vf, sw.power); } blow = blowOf(c, vf, sw.power, sw.at); if (!meetBall(b, c, vf)) { blow.miss = true; misses++; return; } blow = blowOf(c, vf, sw.power, F(b.p)); strikes++; shown = 1.3f; shownX[0] = aimX * (float)K.offset; shownY[0] = aimY * (float)K.offset; spot = F(b.p); spotBall = cur; struck(!b.touch && b.p.y - Yard::floorAt(W, spot, 0.05f) > W.P.radius + 0.08); }
        else { vec3 f = vel * 1.05f + fwd() * 0.8f; d3 dv = D(f) - flat(b.v); dv.y = 3.6 - b.v.y; vf = W.footFor(b, dv, 0, c); cool = 0.5f; }
        if (sw.kind != KICK) run.shot[cur].on = false; W.strike(cur, c, vf); sw.c = c; loose = 0; touches++; own = mine = had = sw.kind == KICK ? 0 : 1.8f; if (sw.kind == KICK) watchBall(); else eyes.on = false;
    }
    // Running with the ball: the stick says where to take it, the legs see to it that you get there with it. After a turn that means
    // running to the ball first and taking it along the new way, and when you let go, catching up with it before stopping
    float hang = 0, noPull = 0;      // the ball lies behind a fence or up on a hedge: the legs do not get to it, so after a moment they stop trying and go where the stick says
    vec3 legs(float dt) {
        const Ball& b = ball(); vec3 rel = flat(F(b.p) - pos), bv = F(W.rollSpeed(b)); float d = len(rel), ws = len(wish); own = tmax(0.0f, own - dt); if (d < 1.3f && len(bv - vel) < 3) own = tmax(own, 0.5f); if (soling) own = 1.8f; if (buffer > 0 && (chase || plan.on) && d < 4.6f) return runUp(b);
        if (noPull > 0) { noPull -= dt; own = 0; return wish; } if (loose) { own = 0; return wish; }
        if (b.touch && b.p.y - pos.y > 0.5 && len(bv) < 0.6f && dot(wish, rel) < 0) { own = 0; return wish; }      // it lies on top of something, a hedge for one, and you walk away from it: leave it there
        if (own <= 0 || d > 4.5f || b.p.y - pos.y > 1 || K.magnet <= 0) return wish; vec3 g = wish; float lim = tmax(ws, 0.1f);
        if (ws < 0.3f) { bool far = d > (mode == SOLE ? (soling ? 0.95f : 0.62f) : dot(bv, rel) > 0.4f ? 0.60f : 0.80f);      // one that rolls away has to be caught up with before a foot can stop it
 if (!far || ((mode == RUN || mode == STRIKE) && len(bv) < 0.6f)) return wish; lim = tmin((float)K.jog, len(bv) + 1.5f); g = norm(rel + bv * 0.15f) * lim; }
        else if (mode == CLOSE || mode == SOLE) { if (d > 0.8f) g = wish + rel * (1.6f / d); lim = ws + 0.8f; }
        else { vec3 dir = norm(wish), e = rel + bv * 0.20f - dir * 0.55f; float al = dot(e, dir); vec3 lat = e - dir * al; bool coming = d < 2.5f && dot(bv, dir) > 0.5f && dot(bv, dir) > 0.6f * len(bv); if (al > -0.3f || coming) { g = wish + lat * 4.0f; lim = ws + tmin(1.5f, len(lat) * 3); } else { lim = clampf(len(bv) + 2.0f, ws, tmax(ws, (float)K.sprint)); g = norm(rel + bv * 0.25f) * lim; } }
        float l = len(g); if (l > lim) g = g * (lim / l); return mix(wish, g, (float)K.magnet);
    }
    // is it yours? Dribbled a moment ago and still near, or the one you are going for with a strike
    bool has() const {
        const Ball& b = W.balls[cur]; const float d = ballDist(b); if (binned(b) || loose == 2) return false; if (sw.kind || plan.on || soling) return true; if (loose == 1) return d < 3;
        if (charging || buffer > 0) return d < (had > 0 ? 3.5f : 1.2f) || (buffer > 0 && chase) || (d < 12 && closing(b) > 2 && dot(F(b.v), flat(F(b.p) - pos)) < 0); return had > 0 && d < 3.5f && b.p.y - pos.y < 1.2;
    }
    float had = 0, poss = 0, near_ = 0;      // how much longer the ball you touched last counts as yours; what the sign on the display shows: that you have it, and that one is in reach
    void keepTrack(float dt) {
        const Ball& b = W.balls[cur]; const float d = ballDist(b); had = tmax(0.0f, had - dt); if (soling) had = 1.8f; if (had > 0 && d < 1.3f && len(flat(F(b.v) - vel)) < 3) had = tmax(had, 0.5f); if (loose == 2) had = 0; const bool yours = had > 0 && loose != 2 && b.p.y - pos.y < 1.2;
        const float up = tmax(0.0f, (float)b.p.y - pos.y - 0.6f); poss = damp(poss, yours ? 1 - smooth(1.4f, 3.4f, d + up) : 0, yours ? 14.0f : 6.0f, dt); near_ = damp(near_, 1 - smooth(1.0f, 3.0f, d + up), 8, dt);
    }
    void handle(float dt) {
        // the ball you have stays the one you play, however many others lie around your feet, until it is really gone. Without one it is the closest you could reach
        int best = cur; float bd = has() ? -1 : ballDist(W.balls[cur]) - 0.4f; for (int i = 0; i < (int)W.balls.size(); i++) { float d = ballDist(W.balls[i]); if (d < 1.4f && d < bd) { bd = d; best = i; } } if (best != cur && sw.kind == NONE && !soling) cur = best;
        Ball& b = ball(); cool = tmax(0.0f, cool - dt); W.sole.on = false; bool wasSole = soling; soling = false;
        // a strike comes before everything else the feet might be doing
        const bool striking = charging || buffer > 0; mine = wasSole ? 1.8f : tmax(0.0f, mine - dt); if (!striking && ballDist(b) < 1.1f && b.p.y - pos.y < 0.35 && len(F(b.v) - vel) < 1) mine = tmax(mine, 0.3f);
        if (loose) {      // you have let go of it: no touches until it has been away from you and you get to it again, or until you ask for it
            own = mine = 0; looseT += dt; const float d = ballDist(b); if (d > (loose == 1 ? 1.25f : 1.5f)) wasFar = true; const bool ask = !striking && pad.lt > 0.3f && was.lt <= 0.3f; if (cur != looseBall || ask || (!striking && d < K.reach && (wasFar || (loose == 1 && looseT > 1)))) loose = 0; }
        const bool leave = striking && !keeps(b); if (sw.kind != KICK && (buffer > 0 || (leave && !sw.done))) sw = Kick();
        if (sw.kind) { sw.t += dt; if (sw.kind == KICK && !sw.done) follow_(sw.at, willBe(b, tmax(sw.pre - sw.t, 0.0f)), 2 * dt); if (!sw.done && sw.t >= sw.pre) hit(); if (sw.t >= sw.pre + sw.post) sw = Kick(); else if (!sw.done) return; }
        if (buffer > 0) { tryStrike(dt); return; } if (loose) return;
        if (leave && len(flat(F(b.p) - pos)) > 0.4f) return; if (leave && (b.p.y - pos.y > 0.35 || closing(b) > 3)) return;      // charging: hands off, unless you are about to run past a ball that lies there
        if (mode == SOLE && pad.rt > 0.3f && was.rt <= 0.3f && sw.kind == NONE && reachable(b, (float)K.reach)) { startSwing(SCOOP, 0.07f, norm(D(-fwd()) * 0.5 + D(0, -1, 0))); return; }
        if (mode == SOLE) {
            if (!reachable(b, wasSole ? 1.10f : 0.98f) || !b.touch && !wasSole && !b.asleep || len(F(b.v) - vel) > 7 || sw.kind) return;
            soling = true; vec3 e = flat(pos + closeSpot(0.45f, 0.45f) - F(b.p)), v = mix(vel, wish, 0.3f) + e * 6.0f; float l = len(v); if (l > 5) v = v * (5 / l); W.sole.on = true; W.sole.ball = cur; W.sole.vTop = D(v * 2); return;
        }
        { vec3 bw = F(W.rollSpeed(b)); bool cut = mode == RUN && len(wish) > 1 && len(bw) > 1 && dot(bw, wish) < 0.75f * len(bw) * len(wish); if (sw.kind || cool > 0 || !reachable(b, (float)K.reach + (cut ? 0.12f : 0))) return; }      // on a change of direction the leg stretches for it
        vec3 rel = flat(F(b.p) - pos), bv = F(W.rollSpeed(b)); d3 vf;
        if (mode == CLOSE) {
            vec3 e = flat(pos + closeSpot(0.45f, 0.30f)) - flat(F(b.p)); if (len(e) < 0.10f && len(bv - vel) < 0.6f) return; if (len(wish) < 0.2f && len(e) < 0.16f && len(bv) < 0.3f) return;
            d3 c = pushC(b, wantClose(b), vf); startSwing(PUSH, 0.045f, c); cool = (float)K.closeRest; return;
        }
        if (len(wish) < 0.3f) { vec3 e = flat(pos + fwd() * 0.52f) - flat(F(b.p)); if (len(bv) < 0.45f || (len(e) < 0.5f && len(bv) < 0.6f)) return; if (dot(bv, rel) > 0.5f && len(rel) > 0.75f) return; startSwing(PUSH, 0.05f, pushC(b, wantRun(b, false), vf)); cool = 0.25f; return; }      // standing: take the pace off it
        vec3 dir = norm(wish); float along = dot(rel, dir), side = len(rel - dir * along), gain = dot(bv - vel, dir), sp = len(bv), off = sp > 0.5f ? acosf(clampf(dot(bv, dir) / sp, -1, 1)) : 0; bool sharp = off > 0.7f;
        // it is time for a touch when the ball has let you catch up, or when it is going somewhere you are not
        bool caught = along < K.touchLine + 0.04f && gain < 0.25f, stray = (off > 0.40f && sp > 0.8f) || (side > 0.26f && along < 0.9f && gain < 1.0f); if (stray && waits(off, side)) stray = false; if (!caught && !stray && !sooner(along, 0.06f)) return;
        startSwing(PUSH, 0.06f, pushC(b, wantRun(b, sharp), vf)); cool = sharp ? 0.20f : 0.24f;
    }

    // ------------------------------------------------------------------ one tick of 1/120 s
    static void stick(float& x, float& y, float dead, float curve) { float l = sqrtf(x * x + y * y); if (l <= dead) { x = y = 0; return; } float k = clampf((l - dead) / (0.96f - dead), 0, 1); k = powf(k, curve) / l; x *= k; y *= k; }
    // R1 and R2: hold to charge, let go to go for it, and the right thumb is free to aim. A press or a hold of a face button at any time until the leg swings
    // picks the kind of strike and stays picked. The last one counts, and a press of sprint goes back to the plain one
    // A strike gathers speed while you hold it: slowly at first, so a soft one is still easy to dose, then faster and faster. No two windups are quite alike:
    // how long this one takes and how late it comes is drawn when it starts. A pass goes up evenly, that one is about measuring
    static constexpr float SLOW = 0.45f; float windT = 0.6f, windA = SLOW;      // seconds to full power, and how fast it starts, 1 being evenly
    void newWindup() { const float p = rnd01(luck), q = rnd01(luck), r = rnd01(luck); windT = (float)K.charge * (1 + (p + q - 1) * 0.18f * (float)K.vary); windA = clampf(SLOW + (r - 0.5f) * 0.24f * (float)K.vary, 0.1f, 1); }
    void gather(float dt) { const bool s = type == SHOOT; const float a = s ? windA : 1; power = tmin(1.0f, power + dt / (s ? windT : 0.85f) * sqrtf(a * a + 4 * (1 - a) * power)); }
    static int ticksFor(float p) { return p >= 1 ? 90 : (int)((sqrtf(SLOW * SLOW + 4 * (1 - SLOW) * p) - SLOW) / (2 * (1 - SLOW)) * 0.6f * 120 + 0.5f); }      // about how long to hold for that much, for the tests and the videos
    void windUp(float dt) {
        const bool on[5] = { pad.lb, pad.x, pad.b, pad.y, pad.a }, had[5] = { was.lb, was.x, was.b, was.y, was.a }, r2 = pad.rt > (passOn ? 0.12f : 0.3f); const int press = pad.rb && !was.rb ? SHOOT : r2 && !passOn && was.rt <= 0.3f && mode != SOLE ? PASS : -1; passOn = r2; for (int i = 0; i < 5; i++) if (on[i] && !had[i]) modAt[i] = now;
        const bool fresh = press >= 0 && !charging; if (press >= 0) { type = press; if (type == PASS && mod == LOW) mod = PLAIN; }
        if (fresh) { charging = true; aimed = false; power = shown = 0; newWindup(); dropStrike(); pace = clampf(len(vel), (float)K.jog * 0.75f, (float)K.sprint); mod = PLAIN; bool did[5] = {}; for (;;) { int k = 0; for (int i = 1; i < 5; i++) if (on[i] && !did[i] && (!k || modAt[i] < modAt[k])) k = i; if (!k) break; did[k] = true; pick(k); } }      // those already held count too, in the order they were pressed
        else if (charging || buffer > 0) for (int i = 0; i < 5; i++) if (on[i] && !had[i]) { pick(i); if (!charging) aimed = false; }
        if (charging) { pace = tmax(pace, pad.lb ? (float)K.sprint : (float)K.jog * 0.75f); gather(dt); if (!(type == SHOOT ? pad.rb : passOn)) { charging = false; letGo(); } }      // you keep the speed you had
    }
    // Pulling the stick away from the ball at a sprint: you ease off and it rolls on ahead. Keep pulling and you sprint off that way without it
    void easeOff(float dt) {
        const vec3 push = right() * pad.lx + fwd() * pad.ly, rel = flat(F(ball().p) - pos); const float l = len(push), v = len(vel), d = len(rel);
        if (!loose && mode == RUN && buffer <= 0 && sw.kind != KICK && mine > 0 && pad.lb && v > 6 && l > 0.5f && d < 2 && dot(push, vel) < -0.5f * l * v) letBall(1);
        if (loose == 1) {      // slower than the ball, however fast that is
            const float ease = clampf(dot(F(W.rollSpeed(ball())), heading) - 2.8f, 1.5f, (float)K.jog); if (l > 0.4f && dot(push, heading) < -0.3f * l) { pullT += dt; if (pullT > 0.28f) loose = 2; else wish = heading * tmin(ease, (float)K.jog * 0.7f); } else { pullT = 0; const float w = len(wish); if (!charging && d < 2.2f && looseT < 0.8f && w > ease) wish = wish * (ease / w); } }
        if (loose && charging && d < 1.1f && dot(wish, rel) > 0) { const float w = len(wish), most = tmax(1.0f, len(flat(F(ball().v)))); if (w > most) wish = wish * (most / w); }      // charging you stay behind it
    }
    void tick(float dt, Pad in) {
        if (screen != PLAY) return; was = pad; stick(in.lx, in.ly, (float)K.deadzone, 1.15f); stick(in.rx, in.ry, (float)K.deadzone, 1); pad = in; now += dt; label = tmax(0.0f, label - dt); shown = tmax(0.0f, shown - dt);
        ppos = pos; pyaw = yaw; ppitch = pitch; for (int i = 0; i < 2; i++) { pfoot[i] = foot[i]; pfootPitch[i] = footPitch[i]; ptoe[i] = toe[i]; pfootYaw[i] = footYaw[i]; proll[i] = roll[i]; } prev = W.balls; for (Net& n : W.net) n.mark(); for (Knock& k : knock) k.t += dt;
        auto hitB = [&](bool Pad::* m) { return pad.*m && !(was.*m); };
        if (!run.on) { if (hitB(&Pad::left)) { go(station - 1); return; } if (hitB(&Pad::right)) { go(station + 1); return; } if (hitB(&Pad::down)) { slow = !slow; } }
        if (hitB(&Pad::up)) { charging = false; dropStrike(); place(cur, 0.8f); sw = Kick(); loose = 0; yT = 0; had = 1; } else if (!pad.up) yT = -1; else if (yT >= 0 && (yT += dt) > 0.4f) { yT = -1; place(cur, 1.3f); W.balls[cur].p.y += 2.0; prev[cur] = W.balls[cur]; W.balls[cur].v = D(vel); sw = Kick(); }      // held down, it drops from above
        if (hitB(&Pad::back)) again(); windUp(dt); if (hitB(&Pad::r3)) { charging = false; dropStrike(); letBall(2); }
        // L2 is close control, and L1 on top of it puts the sole on the ball. Pulled while you are already sprinting L2 just means close control
        const bool lt_ = pad.lt > 0.08f; if (!lt_ || !pad.lb) soleOn = false; else if (!was.lb || (was.lt <= 0.08f && now - modAt[0] < 0.1f)) soleOn = true;
        const bool going = buffer > 0 || (sw.kind == KICK && !sw.done); const int before = mode; mode = charging ? STRIKE : going ? RUN : soleOn ? SOLE : lt_ ? CLOSE : RUN; if (hitB(&Pad::l3)) lookAtBall();
        // A thumb that was busy looking round when the charge began goes on doing that. It aims once it has been back in the middle or goes somewhere else
        const float push_ = sqrtf(pad.rx * pad.rx + pad.ry * pad.ry); if (mode == STRIKE && before != STRIKE) { stillLooks = lookT > 0.15f; heldX = pad.rx; heldY = pad.ry; } if (mode != STRIKE || push_ < 0.25f || pad.rx * heldX + pad.ry * heldY < 0.64f * push_ * sqrtf(heldX * heldX + heldY * heldY)) stillLooks = false;
        if (charging || buffer > 0) {      // where the boot will meet the ball: the right stick, or else what the buttons ask for
            if (charging) aimed = !stillLooks && push_ > 0; const Spec q = spec(strong()); if (charging || (!aimed && (type || mod))) { aimX = damp(aimX, aimed ? pad.rx : q.x, 22, dt); aimY = damp(aimY, aimed ? pad.ry : q.y, 22, dt); } if (buffer > 0) bufPower = force(); } else if (sw.kind != KICK) aimX = aimY = 0;

        // looking. The right stick turns the head only while no button has given it to a foot; then the left stick turns you
        float tx = 0, ty = 0; Ball& b = ball(); vec3 rel = flat(F(b.p) - pos); bool near = len(rel) < 3; float moving = clampf(len(vel) / 3, 0, 1);
        // Where the stick was when it stopped working the foot counts as its middle, so a thumb still pushed over does not swing the view round, but any
        // movement from there looks, at once. That middle goes home with the stick, or by itself a moment after the strike
        const bool looks = mode == RUN || stillLooks; if (!looks) { baseX = pad.rx; baseY = pad.ry; baseT = 0; } else { if (sw.kind != KICK && buffer <= 0 && (baseT += dt) > 0.35f) { baseX = damp(baseX, 0, 6, dt); baseY = damp(baseY, 0, 6, dt); } const auto home = [](float a, float r) { return a > 0 ? tmin(a, tmax(r, 0.0f)) : tmax(a, tmin(r, 0.0f)); }; baseX = home(baseX, pad.rx); baseY = home(baseY, pad.ry); }
        float ex = looks ? pad.rx - baseX : 0, ey = looks ? pad.ry - baseY : 0, m = sqrtf(ex * ex + ey * ey); if (m < ((baseX != 0 || baseY != 0) ? 0.10f : 1e-4f)) m = ex = ey = 0; if (m > 1) { ex /= m; ey /= m; m = 1; } lookT = m > 0.25f ? lookT + dt : 0; calm = fabsf(ey) > 0.05f ? 0 : calm + dt;
        if (looks) { const float k = m > 0 ? powf(m, (float)K.curve) / m : 0; tx = ex * k * (float)K.lookX * PI / 180; ty = ey * k * (float)K.lookY * PI / 180 * (K.invert > 0.5 ? -1 : 1); if (mode == RUN && fabsf(ex) < 0.05f) tx += pad.lx * (float)K.turnAssist * moving; }
        if (mode != RUN) { tx += pad.lx * (mode == STRIKE ? 1.5f : 1.9f); if (near && mode != STRIKE) { float a = wrapAngle(yawOf(rel) - yaw) - pad.rx * 0.6f; if (fabsf(a) > 0.35f) tx += (a - (a > 0 ? 0.35f : -0.35f)) * (float)K.camBall * 2; } }
        {   // the view only leans toward the ball, and not at all for a moment after you looked up or down yourself
            const float want = mode == RUN ? lerpf(-0.58f, -0.48f, clampf(((float)len(vel) - 4) / 4, 0, 1)) : mode == CLOSE ? -0.80f : mode == SOLE ? -0.92f : -0.50f, rate = mode == RUN ? (near ? 0.8f * moving : 0) : mode == STRIKE ? 1.2f : 2.5f; ty += (want - pitch) * rate * smooth(0.7f, 1.9f, calm); }
        if (looks && m > 0) seek.on = eyes.on = false; if (seek.on || charging || soleOn || pad.r3 || (lt_ && was.lt <= 0.08f)) eyes.on = false; if (seek.on) seekOn(dt); else if (eyes.on) watchOn(dt); else { lookVx = damp(lookVx, tx, 30, dt); lookVy = damp(lookVy, ty, 30, dt); yaw += lookVx * dt; pitch += lookVy * dt; } if (yaw > 2 * PI) { yaw -= 2 * PI; pyaw -= 2 * PI; } if (yaw < -2 * PI) { yaw += 2 * PI; pyaw += 2 * PI; } pitch = clampf(pitch, -1.45f, 1.3f);

        // running
        float top_ = mode == RUN ? (float)(pad.lb ? K.sprint : K.jog) : mode == CLOSE ? lerpf((float)K.jog * 0.75f, (float)K.closeSpeed, pad.lt) : mode == SOLE ? (float)K.soleSpeed : pace; if (buffer > 0 && mode == RUN) top_ = tmax(top_, pace); wish = (right() * pad.lx + fwd() * pad.ly) * top_; easeOff(dt);
        vec3 to = legs(dt); inBush = Yard::inBush(W, pos); if (inBush > 0) { const float l = len(to), most = lerpf(tmax(l, 1.7f), 1.7f, inBush); if (l > most) to = to * (most / l); if ((rustle -= len(vel) * dt) < 0) { rustle = 0.55f; if (A && len(vel) > 0.3f) A->play(S_NET, 0.22f * inBush, him.rn(0.45f, 0.62f), him.rn(-0.3f, 0.3f)); } }      // through a bush, but not fast
        vec3 dv = to - vel; float dl = len(dv), am = (float)K.accel * dt; vel = dl > am ? vel + dv * (am / dl) : to; pos += vel * dt; shoveBins(); Yard::pushOut(W, pos, vel, 0.28f); if (own > 0 && len(wish) > 1 && len(flat(pos - ppos)) < 0.2f * lerpf(len(wish), 1.7f, inBush) * dt) hang += dt; else hang = tmax(0.0f, hang - 2 * dt); if (hang > 0.25f) { hang = 0; noPull = 1.2f; }
        float fl = Yard::floorAt(W, pos, 0.42f); if (pos.y > fl + 0.02f) { vy -= 9.81f * dt; pos.y = tmax(fl, pos.y + vy * dt); if (pos.y > fl + 0.25f) {} else pos.y = damp(pos.y, fl, 14, dt); } else { vy = 0; pos.y = damp(pos.y, fl, 18, dt); }

        handle(dt); keepTrack(dt); W.body.on = sw.kind != KICK;      // a ball that is being volleyed does not bounce off you first
        W.body.a =D(pos + V(0, 0.3f, 0)); W.body.b = D(pos + V(0, 1.55f, 0)); W.body.v = D(vel); W.body.low = pos.y + 0.6;
        W.step(dt); happen(); binTick(dt); feet(dt); him.tick(dt, W, pos + V(0, 1.62f, 0), foot); runTick(dt); splinterTick(dt); hear(); moveHead(dt);
        for (int i = 0; i < (int)W.balls.size(); i++) { Ball& q = W.balls[i]; const bool sane = len(q.p) < 300 && q.p.y > -1, in = inside(level, F(q.p)); outT[i] = in ? 0 : outT[i] + dt; highT[i] = in && (q.p.y > highest(level) || onGoal(q)) && len(q.v) < 0.9 && (q.touch || q.asleep) && !binned(q) ? highT[i] + dt : 0; if (!sane || outT[i] > 1.5f || highT[i] > 2.5f) giveBack(i); }      // over the fence: you see it go, then somebody throws it back. The same if it stays on top of something
        if (!view && K.physics < 0.5) trail.clear(); else if ((trailT -= dt) <= 0) { trailT = 1 / 40.0f; trail.push_back(F(b.p)); if (trail.size() > 100) trail.erase(trail.begin()); }
        rumLo = tmax(0.0f, rumLo - dt * 5); rumHi = tmax(0.0f, rumHi - dt * 7);
    }
    // A dribbled ball hops along in dozens of little bounces a second, and every one of them used to be heard, one on top of the other. Now a small one is as
    // quiet as it is small, and the same ball on the same thing is only heard again after a moment, unless it hits a good deal harder
    struct Tap { float t = 9, v = 0; int surf = -1; } tap[MAXB]; float rollS = 0; int sounds = 0, heardOn[SF_COUNT] = {};
    bool audible(const Impact& h, float& g) {
        const float v = (float)h.speed; if (h.surf == SF_BOOT) { sounds++; heardOn[SF_BOOT]++; return true; } if (h.n.y > 0.7 && h.surf != SF_NET) { if (v < (h.ball == cur && had > 0 ? 1.2f + 0.12f * (float)len(flat(ball().v)) : 0.8f)) return false; g *= smooth(0.6f, 2.6f, v); } if (h.ball < 0 || h.ball >= MAXB) return true;
        Tap& q = tap[h.ball]; const float gap = v < 2.5f ? 0.30f : v < 5 ? 0.11f : 0.05f; if (q.surf == h.surf && q.t < gap && v < q.v * 1.6f + 0.5f) return false; q.t = 0; q.v = v; q.surf = h.surf; sounds++; if (h.surf >= 0 && h.surf < SF_COUNT) heardOn[h.surf]++; return true;
    }
    void happen() {      // what was heard and felt
        for (Tap& t : tap) t.t += 1 / 120.0f;
        for (const Impact& h : W.events) { if (h.surf == SF_BIN) knockBin(h); const u64 whole = glass; smash(h); if (glass != whole) { if (h.ball == cur) { lastHit = h; haveHit = true; } continue; } if (run.on) runImpact(h); if (h.ball == cur) { lastHit = h; haveHit = true; } float g = clampf((float)h.speed / 14, 0, 1.2f), d = len(F(h.p) - pos), at = 1 / (1 + d * 0.08f), pan = d > 1 ? clampf(dot(F(h.p) - pos, right()) / d, -1, 1) * 0.6f : 0, rate = 0.94f + 0.12f * fmodf((float)fabs(h.p.x * 7.3 + h.p.z * 3.1), 1.0f);
            int s = S_HARD; switch (h.surf) { case SF_BOOT: s = h.speed > 9 ? S_KICK : S_TOUCH; g = 0.16f + g; if (h.ball == cur) { rumLo = tmax(rumLo, clampf((float)h.speed / 24, 0.06f, 1)); rumHi = tmax(rumHi, 0.25f + 0.5f * clampf((float)h.speed / 20, 0, 1)); } break; case SF_GRASS: s = S_TURF; break; case SF_GUY: if (h.speed > 0.6) him.hit(F(h.n), (float)h.speed); s = S_SOFT; g *= 1.3f; break; case SF_BODY: if (h.speed > 2 && len2d(F(h.p) - pos) < 0.6f) { head.jolt = tmax(head.jolt, (float)h.speed); joltD = F(h.n) * -1.0f; } s = S_SOFT; break; case SF_SAND: case SF_MUD: s = S_SOFT; break; case SF_WOOD: case SF_RUBBER: s = S_WOOD; break; case SF_METAL: s = S_POST; g *= 0.8f; break; case SF_BIN: s = S_POST; g *= 0.7f; rate *= 0.7f; break; case SF_FENCE: s = S_POST; g *= 0.45f; rate *= 0.62f; break; case SF_HEDGE: s = S_NET; break; case SF_NET: { const float hard = smooth(8, 32, (float)h.speed); s = S_NET; g *= 1 + 0.7f * hard; rate *= 1.05f - 0.35f * hard; } break; }      // a hard one booms
            if (h.surf == SF_FENCE) { Knock& k = knock[knockAt++ & 3]; k.p = F(h.p); k.t = 0; k.a = tmin(0.13f, (float)h.speed * 0.007f) * (dot(h.n, flat(h.p)) < 0 ? -1.0f : 1.0f); }      // hit from inside it goes out first
            if (audible(h, g)) { if (A) A->play(s, g * at * 0.8f, rate, pan); } }
        W.events.clear(); const Ball& b = ball(); const bool soft = b.surf == SF_GRASS || b.surf == SF_MUD; { const float low = (float)(b.p.y - W.P.radius) - Yard::floorAt(W, F(b.p), 0.1f); const bool on = !b.asleep && low < 0.03f; rollS = damp(rollS, on ? clampf((len(F(b.v)) - 0.4f) / 8, 0, 1) / (1 + 0.25f * ballDist(b)) : 0, on ? 9.0f : 5.0f, 1 / 120.0f); }      // a ball that only just hops keeps rolling for the ear
        if (A) { A->rollK = rollS * (soft ? 1.0f : 0.8f); A->rollHi = soft ? 0.25f : 0.45f; A->windK = clampf((len(vel) - 3) / 8, 0, 1) * 0.5f; }
    }

    void hear() {      // the rain, the man with the book, his things and what he has to say
        hearRain();
        auto from = [&](vec3 p, float& at, float& pan) { float d = len(p - pos); at = 1 / (1 + d * 0.10f); pan = d > 0.6f ? clampf(dot(p - pos, right()) / d, -1, 1) * 0.6f : 0; }; float at, pan;
        if (A) { for (const Heard& h : him.heard) { from(h.p, at, pan); A->play(h.id, h.gain * at, h.rate, pan); } if (him.sayNow >= 0 && him.voice.ready) { from(him.eyeMid, at, pan); A->play(him.voice.line[him.sayNow], 0.95f * at, 1, pan); } } him.heard.clear(); him.sayNow = -1;
    }

#include "strike.inc"
#include "feet.inc"
#include "swing.inc"
#include "headcam.inc"
#include "career.inc"
#include "windows.inc"

    // ------------------------------------------------------------------ the settings panel. Works with the pad, and with the arrow keys if there is none
    void menuMove(int dy, int dx, bool reset, float dt) {
        int n = (int)tunes.size(); if (dy) { do sel = (sel + dy + n) % n; while (tunes[sel].kind == 1); if (A) A->play(S_UI, 0.3f); }
        Tune& t = tunes[sel]; if (t.kind == 3 && reset) { quit = true; return; } if (t.kind == 5 && (reset || dx > 0)) { page = 1; return; } if (t.kind == 2 && dx) { surfSel = (surfSel + dx + SF_COUNT) % SF_COUNT; list(); return; }
        if (t.kind == 4 && reset) { startRun(); return; } if (t.kind == 6 && reset) { leave(); return; }
        if (t.kind == 0) { if (dx) { held += dt; *t.v = clampd(floor(*t.v / t.step + 0.5 + dx * (held > 1.5f ? 5 : 1)) * t.step, t.lo, t.hi); } if (reset) *t.v = t.def; for (Ball& b : W.balls) { W.setSpin(b, b.w); b.asleep = false; b.still = 0; } if (A) A->volume = (float)K.volume; }
    }

#include "draw.inc"
};
// builds the picture of the level the game is in, with its shadows
static void showLevel(Renderer& R, Game& G) { Mesh m; G.worldMesh(m); const u32 seen = (u32)m.size(); G.him.still(G.body, m); const Light l = lightOf(G.level); R.setWorld(m, seen, l.sun, V(l.x, 0, l.z), l.half); LOG("%s: %d vertices, %d shapes", LEVELS[G.level], (int)m.size(), (int)G.W.shapes.size()); }
