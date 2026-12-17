// The table and its physics. Units are centimetres and seconds; the playfield is the plane z = 0 with x across
// (0..52, the shooter lane is x > 48.4) and y up the table (0 at the flippers' end, 106 at the top of the arch).
// The ball moves in 2D on the playfield (gravity along -y, the table's slope) and is checked against capsule walls,
// circles and the flippers (tapered capsules that rotate, so their contact point has a velocity) about 1500 times a
// second. On the wire ramp it switches to a 1D ride along a 3D path with real climb and drop.
#pragma once

static const float BR = 1.35f;      // ball radius (a 27 mm ball)
static const float GY = 165.0f;     // gravity along the playfield (about 9.7 degrees of slope)
static const float GZ = 967.0f;     // gravity into the playfield (for the ramp's climb)
static const float HZ = 1500.0f;    // physics rate
static const float MIDX = 24.0f;    // centre line of the playfield (the shooter lane takes the right 3.6 cm)

enum {  // what a wall is, for sound, score and looks
  K_WALL, K_RAIL, K_RUBBER, K_SLING, K_POST, K_DROP, K_GATE, K_RAMPWALL, K_ORBIT, K_BUMPER
};
struct Seg { V2 a, b; float r, e; int kind; int side; int drop; bool oneway; };
struct Circ { V2 c; float r, e; int kind; int idx; };
static std::vector<Seg> gSegs;
static std::vector<Circ> gCircs;

struct Flipper {
  V2 piv; float len, r0, r1, rest, up;
  float ang, w; bool held; bool wasUp;
};
static Flipper gFl[3];  // left, right, upper right

static const V2 kBumper[3] = {{16.5f, 70.0f}, {27.5f, 73.5f}, {21.5f, 62.0f}};
static const float kBumperR = 2.4f;
static const float kDropX[3] = {20.4f, 24.0f, 27.6f};
static const float kDropY = 42.0f;
static const V2 kSaucer = {24.0f, 47.6f};
static const float kLaneX[3] = {17.0f, 23.0f, 29.0f};
static const float kPostX[4] = {14.0f, 20.0f, 26.0f, 32.0f};
static const float kLaneY = 89.0f;
static const float kSpinY = 63.0f;
static const float kOrbitX = 5.6f;
static const float kRampX0 = 32.6f, kRampX1 = 38.9f, kRampTrigY = 54.6f;
static const V2 kShooterRest = {50.2f, 6.0f};
static const float kPlungerRest = 4.65f;

// ---- the ramp path --------------------------------------------------------------------------------------------------
static std::vector<V3> gRampP;     // dense points along the ramp centre line (z = the ball's lowest point)
static std::vector<float> gRampS;  // arc length at each point
static float gRampLen = 0;
static V3 rampAt(float s, V3* dir = nullptr) {
  if (s <= 0) { if (dir) *dir = norm(gRampP[1] - gRampP[0]); return gRampP[0]; }
  for (size_t i = 1; i < gRampP.size(); i++)
    if (gRampS[i] >= s) {
      float t = (s - gRampS[i - 1]) / maxf(1e-5f, gRampS[i] - gRampS[i - 1]);
      if (dir) *dir = norm(gRampP[i] - gRampP[i - 1]);
      return lerp3(gRampP[i - 1], gRampP[i], t);
    }
  size_t n = gRampP.size();
  if (dir) *dir = norm(gRampP[n - 1] - gRampP[n - 2]);
  return gRampP[n - 1];
}
static void buildRamp() {
  static const V3 ctl[] = {{35.75f, 54.6f, 0.0f}, {35.75f, 61.0f, 2.2f}, {35.6f, 69.0f, 4.6f}, {34.6f, 77.0f, 6.4f},
                           {31.5f, 83.5f, 7.6f}, {26.0f, 86.8f, 8.2f}, {19.0f, 87.0f, 8.2f}, {12.8f, 84.2f, 7.8f},
                           {8.6f, 78.0f, 7.0f}, {6.6f, 70.0f, 6.0f}, {5.8f, 60.0f, 4.8f}, {5.7f, 50.0f, 3.5f},
                           {5.7f, 41.0f, 2.0f}, {5.7f, 35.0f, 0.7f}};
  int n = sizeof ctl / sizeof ctl[0];
  gRampP.clear();
  for (int i = 0; i < n - 1; i++) {
    V3 p0 = ctl[i > 0 ? i - 1 : 0], p1 = ctl[i], p2 = ctl[i + 1], p3 = ctl[i + 2 < n ? i + 2 : n - 1];
    for (int k = 0; k < 10; k++) {
      float t = k / 10.0f, t2 = t * t, t3 = t2 * t;
      V3 q = (p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) * 0.5f;
      gRampP.push_back(q);
    }
  }
  gRampP.push_back(ctl[n - 1]);
  gRampS.assign(gRampP.size(), 0);
  for (size_t i = 1; i < gRampP.size(); i++) gRampS[i] = gRampS[i - 1] + len(gRampP[i] - gRampP[i - 1]);
  gRampLen = gRampS.back();
}

// ---- building the walls ---------------------------------------------------------------------------------------------
static void seg(V2 a, V2 b, float r, float e, int kind, int side = 0) { gSegs.push_back({a, b, r, e, kind, side, -1, false}); }
static V2 mir(V2 p) { return {2 * MIDX - p.x, p.y}; }
static void segM(V2 a, V2 b, float r, float e, int kind) { seg(a, b, r, e, kind, 0); seg(mir(b), mir(a), r, e, kind, 1); }

// the top arch: a half circle from (0,80) over to (52,80)
static const V2 kArcC = {26.0f, 80.0f};
static const float kArcR = 26.0f;

static void buildTable() {
  gSegs.clear(); gCircs.clear();
  // outer walls
  seg({0, -12}, {0, 80}, 0.25f, 0.45f, K_WALL);
  seg({52, 80}, {52, -2}, 0.25f, 0.45f, K_WALL);
  const int AN = 48;
  for (int i = 0; i < AN; i++) {
    float a0 = PI - PI * i / AN, a1 = PI - PI * (i + 1) / AN;
    seg(kArcC + V2{cosf(a0), sinf(a0)} * kArcR, kArcC + V2{cosf(a1), sinf(a1)} * kArcR, 0.25f, 0.4f, K_WALL);
  }
  // shooter lane wall and the one-way gate at its top
  seg({48.2f, -2}, {48.2f, 78.5f}, 0.2f, 0.4f, K_RAIL);
  {
    Seg g = {{48.2f, 78.5f}, {52.0f, 80.3f}, 0.15f, 0.3f, K_GATE, 0, -1, true};
    gSegs.push_back(g);
  }
  // lower playfield, mirrored: outlane/inlane divider, inlane guide down to the flipper, slingshot
  segM({3.6f, 22.0f}, {3.6f, 33.0f}, 0.4f, 0.5f, K_RAIL);
  segM({3.6f, 22.0f}, {14.6f, 15.6f}, 0.4f, 0.3f, K_RAIL);
  segM({8.0f, 31.0f}, {8.0f, 24.0f}, 0.6f, 0.6f, K_RUBBER);
  segM({8.0f, 24.0f}, {13.8f, 20.6f}, 0.6f, 0.6f, K_RUBBER);
  {
    Seg s = {{13.8f, 20.6f}, {8.0f, 31.0f}, 0.6f, 0.7f, K_SLING, 0, -1, false};
    gSegs.push_back(s);
    s.a = mir({8.0f, 31.0f}); s.b = mir({13.8f, 20.6f}); s.side = 1;
    gSegs.push_back(s);
  }
  // left orbit lane wall (with a rubber post at its foot), and a one-way gate at its top: shots up the orbit pass,
  // balls coming round the arch from the plunger are turned onto the playfield instead of down to the outlane
  seg({kOrbitX, 54.0f}, {kOrbitX, 77.0f}, 0.35f, 0.4f, K_ORBIT);
  {
    Seg g = {{0.25f, 79.8f}, {kOrbitX + 0.9f, 77.3f}, 0.15f, 0.3f, K_GATE, 1, -1, true};
    gSegs.push_back(g);
  }
  gCircs.push_back({{kOrbitX, 54.0f}, 0.75f, 0.7f, K_POST, 0});
  // top lane guides
  for (int i = 0; i < 4; i++) seg({kPostX[i], 86.5f}, {kPostX[i], 91.5f}, 0.5f, 0.6f, K_POST);
  // ramp entrance pocket
  seg({kRampX0, 51.0f}, {kRampX0, 57.6f}, 0.35f, 0.4f, K_RAMPWALL);
  seg({kRampX1, 51.0f}, {kRampX1, 57.6f}, 0.35f, 0.4f, K_RAMPWALL);
  // the back of the ramp is peaked so nothing can come to rest on it
  seg({kRampX0, 57.6f}, {(kRampX0 + kRampX1) * 0.5f, 59.4f}, 0.35f, 0.3f, K_RAMPWALL);
  seg({(kRampX0 + kRampX1) * 0.5f, 59.4f}, {kRampX1, 57.6f}, 0.35f, 0.3f, K_RAMPWALL);
  // drop targets
  for (int i = 0; i < 3; i++) {
    Seg s = {{kDropX[i] - 1.55f, kDropY}, {kDropX[i] + 1.55f, kDropY}, 0.45f, 0.35f, K_DROP, 0, i, false};
    gSegs.push_back(s);
  }
  // pop bumpers
  for (int i = 0; i < 3; i++) gCircs.push_back({kBumper[i], kBumperR, 0.4f, K_BUMPER, i});
  // flippers
  float L = 7.0f, a = 0.52f;
  gFl[0] = {{16.0f, 14.0f}, L, 1.1f, 0.55f, -a, a, -a, 0, false, false};
  gFl[1] = {{32.0f, 14.0f}, L, 1.1f, 0.55f, PI + a, PI - a, PI + a, 0, false, false};
  gFl[2] = {{46.6f, 50.5f}, 5.2f, 0.95f, 0.5f, PI + 0.45f, PI - 0.55f, PI + 0.45f, 0, false, false};
  buildRamp();
}

// ---- balls ----------------------------------------------------------------------------------------------------------
enum { BM_TABLE, BM_RAMP, BM_SAUCER, BM_GONE };
struct Ball {
  int mode;
  V2 p, v;
  float z;                 // height above the playfield (ramp)
  float s, sv;             // ramp: distance along the path and speed
  float hold;              // saucer: time left before the kick
  V2 last;                 // position at the previous step
  float still;             // seconds spent nearly motionless (stuck detection, AI)
  float roll[9];           // orientation for the specular sparkle (unused by physics)
  int id;
};
static std::vector<Ball> gBalls;

// events reported by the physics for the rules and the sound
enum { EV_HIT, EV_RUBBER, EV_SLING, EV_BUMPER, EV_DROP, EV_FLIPHIT, EV_LANE, EV_INLANE, EV_OUTLANE, EV_SPIN,
       EV_ORBIT, EV_RAMP_ENTER, EV_RAMP_FAIL, EV_RAMP_MADE, EV_SAUCER, EV_DRAIN, EV_KICKBACK_ZONE, EV_GATE, EV_LAUNCHED };
struct Ev { int type, idx; float speed; V2 p; int ball; };
static std::vector<Ev> gEv;
static void ev(int type, int idx, float speed, V2 p, int ball) { gEv.push_back({type, idx, speed, p, ball}); }

// table state the physics needs from the rules
static bool gDropDown[3] = {false, false, false};
static bool gKickbackLit = false;
static bool gTilted = false;
static float gPlunger = 0;            // 0..1 how far the plunger is pulled back
static float gBumpCool[3] = {0, 0, 0};
static float gSlingCool[2] = {0, 0};
static float gSpinAng = 0, gSpinW = 0;
static bool gSaucerBusy = false;
static float gSaucerCool = 0;      // seconds before the saucer can catch a ball again
static float launchSpeed(float pull) { return 158.0f + pull * 90.0f; }

static V2 closestOnSeg(V2 p, V2 a, V2 b, float* tOut) {
  V2 ab = b - a;
  float t = clampf(dot(p - a, ab) / maxf(dot(ab, ab), 1e-8f), 0, 1);
  if (tOut) *tOut = t;
  return a + ab * t;
}
static V2 flipTip(const Flipper& f) { return f.piv + V2{cosf(f.ang), sinf(f.ang)} * f.len; }

// resolve a contact between ball b and a surface point q (radius rad) moving at sv; returns the closing speed
static float contact(Ball& b, V2 q, float rad, V2 sv, float e, V2* nOut) {
  V2 d = b.p - q;
  float rs = BR + rad, d2 = dot(d, d);
  if (d2 >= rs * rs) return -1;
  float dl = sqrtf(d2);
  V2 n = dl > 1e-6f ? d * (1.0f / dl) : V2{0, 1};
  b.p = q + n * rs;
  V2 vr = b.v - sv;
  float vn = dot(vr, n);
  if (nOut) *nOut = n;
  if (vn >= 0) return 0;
  float ee = -vn < 6 ? 0.0f : e;
  V2 vt = vr - n * vn;
  float fr = -vn > 20 ? 0.03f : 0.0f;
  vr = vt * (1 - fr) - n * (vn * ee);
  b.v = vr + sv;
  return -vn;
}

static void stepFlippers(float dt) {
  for (int i = 0; i < 3; i++) {
    Flipper& f = gFl[i];
    bool held = f.held && !gTilted;
    float target = held ? f.up : f.rest;
    float dir = target > f.ang ? 1.0f : -1.0f;
    float speed = held ? 40.0f : 22.0f;
    float d = target - f.ang;
    float stepA = speed * dt;
    if (fabsf(d) <= stepA) { f.w = 0; f.ang = target; }
    else { f.w = dir * speed; f.ang += dir * stepA; }
  }
}

static void ballRampStep(Ball& b, int bi, float dt) {
  V3 dir;
  rampAt(b.s, &dir);
  float a = -(GY * dir.y + GZ * dir.z);
  a -= (b.sv > 0 ? 1.0f : -1.0f) * 18.0f;  // rolling resistance on the wires
  b.sv += a * dt;
  b.s += b.sv * dt;
  V3 p = rampAt(b.s);
  b.p = {p.x, p.y}; b.z = p.z;
  if (b.s < 0) {
    // rolled back out of the entrance
    b.mode = BM_TABLE; b.z = 0;
    b.p = {35.75f, kRampTrigY - 0.2f};
    b.v = {0, minf(b.sv, -20.0f)};
    ev(EV_RAMP_FAIL, 0, 0, b.p, bi);
  } else if (b.s >= gRampLen) {
    V3 e = gRampP.back(), d2 = norm(gRampP.back() - gRampP[gRampP.size() - 3]);
    b.mode = BM_TABLE; b.z = 0;
    b.p = {e.x, e.y};
    float sp = maxf(b.sv, 60.0f);
    b.v = norm(V2{d2.x, d2.y}) * sp;
    ev(EV_RAMP_MADE, 0, sp, b.p, bi);
  }
}

static void ballTableStep(Ball& b, int bi, float dt) {
  V2 prev = b.p;
  b.v.y -= GY * dt;
  b.v = b.v * (1 - 0.06f * dt);
  float sp = len(b.v);
  if (sp > 900) b.v = b.v * (900 / sp);
  b.p += b.v * dt;
  // walls
  for (auto& s : gSegs) {
    if (s.drop >= 0 && gDropDown[s.drop]) continue;
    float t;
    V2 q = closestOnSeg(b.p, s.a, s.b, &t);
    V2 d = b.p - q;
    float rs = BR + s.r;
    if (dot(d, d) >= rs * rs) continue;
    if (s.oneway) {
      V2 nn = perp(norm(s.b - s.a));
      if (dot(b.p - s.a, nn) < 0) continue;
    }
    V2 n;
    float hit = contact(b, q, s.r, {0, 0}, s.e, &n);
    if (hit < 0) continue;
    if (s.kind == K_SLING && hit > 18 && gSlingCool[s.side] <= 0 && !gTilted) {
      // the kick sets the outgoing speed instead of adding to it, so sling-to-sling ping-pong can't gain energy
      float vn = dot(b.v, n);
      V2 vt = b.v - n * vn;
      b.v = vt * 0.8f + n * (120.0f + frand() * 15.0f);
      gSlingCool[s.side] = 0.12f;
      ev(EV_SLING, s.side, hit, b.p, bi);
    } else if (s.kind == K_DROP && hit > 22) {
      ev(EV_DROP, s.drop, hit, b.p, bi);
    } else if (hit > 30) {
      ev(s.kind == K_RUBBER || s.kind == K_POST || s.kind == K_SLING ? EV_RUBBER : EV_HIT, s.kind, hit, b.p, bi);
    }
  }
  for (auto& c : gCircs) {
    V2 n;
    float hit = contact(b, c.c, c.r, {0, 0}, c.e, &n);
    if (hit < 0) continue;
    if (c.kind == K_BUMPER) {  // pop bumper: fires on any touch
      if (gBumpCool[c.idx] <= 0 && !gTilted) {
        float vn = dot(b.v, n);
        V2 vt = b.v - n * vn;
        b.v = vt * 0.85f + n * (maxf(vn, 0.0f) * 0.3f + 165.0f + frand() * 20.0f);
        gBumpCool[c.idx] = 0.07f;
        ev(EV_BUMPER, c.idx, hit, b.p, bi);
      }
    } else if (hit > 30) ev(EV_RUBBER, c.kind, hit, b.p, bi);
  }
  // flippers
  for (int fi = 0; fi < 3; fi++) {
    Flipper& f = gFl[fi];
    V2 tip = flipTip(f);
    float t;
    V2 q = closestOnSeg(b.p, f.piv, tip, &t);
    float rad = f.r0 + (f.r1 - f.r0) * t;
    V2 d = b.p - q;
    if (dot(d, d) >= (BR + rad) * (BR + rad)) continue;
    V2 n = norm(d);
    V2 cp = q + n * rad;
    V2 sv = perp(cp - f.piv) * f.w;
    // low restitution while the flipper swings: the ball stays on the rubber and is carried (and slides outward),
    // so where it sits on the flipper decides the angle it leaves at
    float hit = contact(b, q, rad, sv, f.w != 0 ? 0.22f : 0.3f, &n);
    if (hit > 40) ev(EV_FLIPHIT, fi, hit, b.p, bi);
  }
  // plunger
  if (b.p.x > 48.4f) {
    float py = kPlungerRest - gPlunger * 2.8f;
    if (b.p.y - BR < py) {
      b.p.y = py + BR;
      if (b.v.y < 0) b.v.y = -b.v.y * 0.2f;
      if (fabsf(b.v.y) < 4) b.v.y = 0;
      b.v.x = 0;
      b.p.x = clampf(b.p.x, 48.4f + BR + 0.1f, 52 - BR - 0.25f);
    }
  }
  // switches crossed
  if (prev.y >= kLaneY && b.p.y < kLaneY)
    for (int i = 0; i < 3; i++) if (fabsf(b.p.x - kLaneX[i]) < 2.6f) ev(EV_LANE, i, 0, b.p, bi);
  if (b.p.x < kOrbitX - 0.3f && ((prev.y < kSpinY) != (b.p.y < kSpinY))) {
    gSpinW += fabsf(b.v.y) * 0.22f;
    ev(EV_SPIN, 0, fabsf(b.v.y), b.p, bi);
  }
  if (b.p.x < kOrbitX - 0.3f && prev.y < 74.0f && b.p.y >= 74.0f && b.v.y > 60) ev(EV_ORBIT, 0, b.v.y, b.p, bi);
  if (prev.y >= 27.0f && b.p.y < 27.0f) {
    if (b.p.x < 3.4f) ev(EV_OUTLANE, 0, 0, b.p, bi);
    else if (b.p.x < 7.4f) ev(EV_INLANE, 0, 0, b.p, bi);
    else if (b.p.x > 44.6f && b.p.x < 48.2f) ev(EV_OUTLANE, 1, 0, b.p, bi);
    else if (b.p.x > 40.6f && b.p.x <= 44.6f) ev(EV_INLANE, 1, 0, b.p, bi);
  }
  if (prev.y >= 17.0f && b.p.y < 17.0f && b.p.x < 3.4f && gKickbackLit && !gTilted) {
    b.v = {frand2() * 6, 330.0f + frand() * 30};
    b.p.y = 17.0f;
    ev(EV_KICKBACK_ZONE, 0, 0, b.p, bi);
  }
  if (prev.x > 48.4f && prev.y < 78.5f && b.p.y >= 78.5f) ev(EV_LAUNCHED, 0, b.v.y, b.p, bi);
  // ramp entrance
  if (b.v.y > 0 && prev.y < kRampTrigY && b.p.y >= kRampTrigY && b.p.x > kRampX0 + 0.3f && b.p.x < kRampX1 - 0.3f) {
    b.mode = BM_RAMP; b.s = 0.01f; b.sv = b.v.y * 0.92f; b.z = 0;
    ev(EV_RAMP_ENTER, 0, b.v.y, b.p, bi);
    return;
  }
  // saucer
  V2 ds = b.p - kSaucer;
  if (!gSaucerBusy && gSaucerCool <= 0 && dot(ds, ds) < 1.3f * 1.3f && len(b.v) < 160) {
    b.mode = BM_SAUCER; b.p = kSaucer; b.v = {0, 0}; b.hold = 1.0f;
    gSaucerBusy = true;
    ev(EV_SAUCER, 0, 0, b.p, bi);
    return;
  } else if (gSaucerCool <= 0 && dot(ds, ds) < 1.8f * 1.8f) {
    // the lip of the hole pulls the ball in a little
    b.v -= ds * (40.0f * dt);
  }
  if (b.p.y < -4) { b.mode = BM_GONE; ev(EV_DRAIN, 0, 0, b.p, bi); }
}

static void ballBallStep() {
  for (size_t i = 0; i < gBalls.size(); i++)
    for (size_t j = i + 1; j < gBalls.size(); j++) {
      Ball &a = gBalls[i], &b = gBalls[j];
      if (a.mode != BM_TABLE || b.mode != BM_TABLE) continue;
      V2 d = b.p - a.p;
      float d2 = dot(d, d);
      if (d2 >= 4 * BR * BR || d2 < 1e-8f) continue;
      float dl = sqrtf(d2);
      V2 n = d * (1 / dl);
      float pen = 2 * BR - dl;
      a.p -= n * (pen * 0.5f); b.p += n * (pen * 0.5f);
      float vn = dot(b.v - a.v, n);
      if (vn < 0) {
        float j2 = -vn * (1 + 0.9f) * 0.5f;
        a.v -= n * j2; b.v += n * j2;
        if (-vn > 30) ev(EV_HIT, -1, -vn, (a.p + b.p) * 0.5f, (int)i);
      }
    }
}

// advance everything by dt (any length; split into fixed steps)
static float gPhysAcc = 0;
static void physics(float dt) {
  gPhysAcc += dt;
  float h = 1.0f / HZ;
  int guard = 0;
  while (gPhysAcc >= h && guard++ < 400) {
    gPhysAcc -= h;
    stepFlippers(h);
    for (size_t i = 0; i < gBalls.size(); i++) {
      Ball& b = gBalls[i];
      if (b.mode == BM_TABLE) ballTableStep(b, (int)i, h);
      else if (b.mode == BM_RAMP) ballRampStep(b, (int)i, h);
    }
    ballBallStep();
    for (int i = 0; i < 3; i++) gBumpCool[i] -= h;
    for (int i = 0; i < 2; i++) gSlingCool[i] -= h;
    gSaucerCool -= h;
  }
  // the spinner keeps spinning on its own and slows down
  gSpinAng += gSpinW * dt;
  gSpinW *= expf(-1.6f * dt);
  if (gSpinW < 0.5f) gSpinW = 0;
  for (auto& b : gBalls) {
    float sp = len(b.p - b.last) / maxf(dt, 1e-4f);
    if (b.mode == BM_TABLE && sp < 3) b.still += dt; else b.still = 0;
    b.last = b.p;
  }
}

static int liveBalls() {
  int n = 0;
  for (auto& b : gBalls) if (b.mode != BM_GONE) n++;
  return n;
}
static int addBall(V2 p, V2 v) {
  Ball b = {};
  b.mode = BM_TABLE; b.p = p; b.v = v; b.last = p;
  static int nextId = 1;
  b.id = nextId++;
  gBalls.push_back(b);
  return (int)gBalls.size() - 1;
}
static bool ballInShooter(const Ball& b) { return b.mode == BM_TABLE && b.p.x > 48.4f && b.p.y < 78; }
static bool ballOnPlunger(const Ball& b) {
  return b.mode == BM_TABLE && b.p.x > 48.4f && b.p.y - BR - (kPlungerRest - gPlunger * 2.8f) < 0.5f && fabsf(b.v.y) < 30;
}
