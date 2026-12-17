// The rules: scoring, the skill shot, top lanes and the bonus multiplier, drop targets that light the lock,
// two-ball lock into multiball with a growing jackpot on the ramp, ramp/orbit combos, kickback, extra ball, ball
// save, tilt. Plus the dot-matrix display's show queue, the autopilot (attract demo, -shot, -selftest), particles
// and the lamp/flash timers the renderer reads.
#pragma once

enum { GS_ATTRACT, GS_PLAY, GS_BALLEND, GS_OVER };
enum { ST_BIG = 1, ST_RAYS = 2, ST_FLASH = 4, ST_FRAME = 8, ST_SCROLL = 16, ST_SPARK = 32, ST_STRIPES = 64, ST_HUGE = 128 };
struct Show { std::string a, b; float dur, t; int style, prio; };

struct Part { V3 p, v; float life, max, size; float r, g, b; };
static std::vector<Part> gParts;

struct Game {
  int state = GS_ATTRACT;
  long long score = 0, high = 2500000, last = 0;
  int ball = 1, ballsPer = 3, extraBalls = 0;
  int bonusX = 1;
  bool lanes[3] = {false, false, false};
  int skillLane = 1; bool skillLive = false; float skillT = 0;
  int locks = 0; bool lockLit = false;
  bool multiball = false; long long jackpot = 0; int jackpots = 0;
  int ramps = 0, rampsBall = 0, orbitsBall = 0, orbits = 0, bumpsBall = 0, spinsBall = 0, lanesBall = 0;
  float comboT = 0; int combo = 0;
  bool ebLit = false, ebGiven = false;
  float saveT = 0; bool saveArmed = false;
  float tiltMeter = 0; bool tilted = false;
  float t = 0, stateT = 0;
  bool ai = true;
  int toServe = 0; bool autoLaunch = false; float serveDelay = 0;
  int autoPlunge = 0; float plungeT = 0, plungeTarget = 0.8f;
  bool plungeKey = false;
  int lockedVirtual = 0;            // balls sitting in the lock (not on the table)
  int saucerExtra = 0;              // balls still to come out of the saucer (multiball start)
  float saucerExtraT = 0;
  long long bonusTotal = 0, bonusShown = 0; float bonusT = 0; int bonusTick = 0;
  int lastSpinHalf = 0;
  std::deque<Show> shows;
  // lamp and flash timers (seconds of glow left)
  float fBump[3] = {0, 0, 0}, fSling[2] = {0, 0}, fDrop[3] = {0, 0, 0}, fRamp = 0, fSaucer = 0, fKick = 0, fLane[3] = {0, 0, 0};
  float fOrbit = 0, fJack = 0, white = 0, shake = 0, fFlip[3] = {0, 0, 0}, fGate = 0, fSpin = 0;
  V3 lightPos = {24, 50, 6}; Col lightCol = {1, 1, 1, 1}; float lightAmt = 0;
  // stats for -selftest
  long long statJackpots = 0, statRamps = 0, statRampFails = 0, statOrbits = 0, statLocks = 0, statMultiballs = 0, statSkill = 0;
  long long statDrains = 0, statSaves = 0, statBumps = 0, statKickbacks = 0, statOutlanes = 0, statSaucer = 0, statLaunch = 0;
};
static Game G;

static void show(const char* a, const char* b, float dur, int style, int prio = 1) {
  Show s = {a, b ? b : "", dur, 0, style, prio};
  if (!G.shows.empty() && prio > G.shows.front().prio) { G.shows.push_front(s); return; }
  if (G.shows.size() > 4) G.shows.pop_back();
  G.shows.push_back(s);
}
static void flashAt(V3 p, Col c, float amt) {
  if (amt >= G.lightAmt * 0.6f) { G.lightPos = p; G.lightCol = c; G.lightAmt = amt; }
}
static void sparks(V3 p, int n, float spd, float r, float g, float b, float up = 1) {
  for (int i = 0; i < n; i++) {
    float a = frand() * 2 * PI, s = spd * (0.3f + frand() * 0.7f);
    Part q = {p, {cosf(a) * s, sinf(a) * s, (frand() * 0.8f + 0.2f) * spd * 0.8f * up}, 0, 0.35f + frand() * 0.4f, 0.18f + frand() * 0.18f, r, g, b};
    gParts.push_back(q);
  }
}
static void add(long long pts) { if (G.state == GS_PLAY && !G.tilted) G.score += pts; }

static void serveBall(bool autoLaunch) { G.toServe++; G.autoLaunch = G.autoLaunch || autoLaunch; }

static void resetBallState() {
  G.bonusX = 1; G.rampsBall = 0; G.orbitsBall = 0; G.bumpsBall = 0; G.spinsBall = 0; G.lanesBall = 0;
  G.tilted = false; gTilted = false; G.tiltMeter = 0;
  G.saveArmed = true; G.saveT = 0;
  G.skillLane = (int)(frand() * 3) % 3; G.skillLive = true; G.skillT = 0;
  for (auto& l : G.lanes) l = false;
}
static void startGame(bool ai) {
  G.state = GS_PLAY; G.stateT = 0; G.ai = ai;
  G.score = 0; G.ball = 1; G.extraBalls = 0;
  G.locks = 0; G.lockLit = false; G.multiball = false; G.jackpot = 0; G.jackpots = 0;
  G.ramps = 0; G.orbits = 0; G.ebLit = false; G.ebGiven = false; G.lockedVirtual = 0; G.saucerExtra = 0;
  for (auto& d : gDropDown) d = false;
  gKickbackLit = true;
  gBalls.clear(); gSaucerBusy = false;
  G.shows.clear();
  resetBallState();
  G.toServe = 0; G.autoLaunch = false;
  serveBall(false);
  show("PLAYER 1", "BALL 1", 1.6f, ST_BIG | ST_FRAME, 2);
  sndStart();
}

static void endOfBall() {
  G.state = GS_BALLEND; G.stateT = 0;
  long long b = G.bumpsBall * 150LL + G.rampsBall * 7500LL + G.orbitsBall * 5000LL + G.spinsBall * 40LL + G.lanesBall * 1500LL + 5000;
  if (G.tilted) b = 0;
  G.bonusTotal = b * G.bonusX; G.bonusShown = 0; G.bonusT = 0; G.bonusTick = 0;
  G.multiball = false;
  setRoll(0, 0, 100, 0); setRoll(1, 0, 100, 0); setRoll(2, 0, 100, 0);
}
static void nextBallOrOver() {
  if (G.extraBalls > 0) {
    G.extraBalls--;
    show("SHOOT AGAIN", "SAME PLAYER", 1.8f, ST_BIG | ST_FLASH, 3);
  } else if (G.ball >= G.ballsPer) {
    G.state = GS_OVER; G.stateT = 0;
    G.last = G.score;
    bool hi = G.score > G.high;
    if (hi) G.high = G.score;
    G.shows.clear();
    if (hi) show("NEW HIGH SCORE", commas(G.score).c_str(), 3.5f, ST_BIG | ST_RAYS | ST_FLASH, 5);
    show("GAME OVER", commas(G.score).c_str(), 3.0f, ST_FRAME, 4);
    return;
  } else {
    G.ball++;
    char b[32]; snprintf(b, sizeof b, "BALL %d", G.ball);
    show(b, "", 1.4f, ST_BIG | ST_FRAME, 2);
  }
  G.state = GS_PLAY; G.stateT = 0;
  gBalls.clear(); gSaucerBusy = false;
  G.lockedVirtual = G.lockedVirtual;  // locked balls stay locked between balls
  resetBallState();
  serveBall(false);
}

static void startMultiball(int saucerBall) {
  G.multiball = true; G.locks = 0; G.lockLit = false; G.lockedVirtual = 0;
  G.jackpot = 250000 + G.jackpots * 100000LL;
  G.saveT = 15; G.saveArmed = false;
  G.statMultiballs++;
  // the ball in the saucer waits, one more pops out of the saucer after it, one is auto-launched
  gBalls[saucerBall].hold = 2.2f;
  G.saucerExtra = 1; G.saucerExtraT = 3.4f;
  serveBall(true);
  G.white = 0.9f; G.shake = 0.6f;
  show("MULTIBALL", "SHOOT THE RAMP", 3.0f, ST_HUGE | ST_RAYS | ST_FLASH | ST_STRIPES, 6);
  sndMultiball();
  for (int i = 0; i < 4; i++) for (int k = 0; k < 3; k++) sparks(v3(kBumper[k], 4), 6, 60, 1.0f, 0.3f + 0.2f * i, 0.9f);
}

static void comboCheck(const char* what) {
  if (G.comboT > 0) {
    G.combo++;
    char b[32]; snprintf(b, sizeof b, "%dX COMBO", G.combo + 1);
    long long v = 25000LL * G.combo;
    add(v);
    show(b, commas(v).c_str(), 1.4f, ST_BIG | ST_SPARK, 2);
    sndAward();
  } else G.combo = 0;
  G.comboT = 4.0f;
  (void)what;
}

static void handleEvents() {
  for (auto& e : gEv) {
    float x = e.p.x;
    switch (e.type) {
      case EV_HIT: sndHit(x, clampf(e.speed / 300, 0.1f, 1)); break;
      case EV_RUBBER: sndRubber(x, clampf(e.speed / 250, 0.15f, 1)); add(10); break;
      case EV_FLIPHIT: break;
      case EV_SLING:
        add(110); sndSling(x); G.fSling[e.idx] = 0.15f;
        flashAt(v3(e.idx == 0 ? 10.5f : 37.5f, 25, 3), col(1.0f, 0.4f, 0.1f), 1.0f);
        sparks(v3(e.p, 1.2f), 6, 40, 1.0f, 0.6f, 0.2f);
        G.skillLive = false;
        break;
      case EV_BUMPER:
        add(G.multiball ? 2500 : 1000); G.bumpsBall++; G.statBumps++;
        if (G.multiball) G.jackpot += 5000;
        sndBumper(x); G.fBump[e.idx] = 0.18f;
        flashAt(v3(kBumper[e.idx], 4), e.idx == 0 ? col(0.2f, 0.7f, 1.0f) : e.idx == 1 ? col(1.0f, 0.25f, 0.7f) : col(1.0f, 0.8f, 0.2f), 2.2f);
        sparks(v3(e.p, 1.4f), 10, 70, 1.0f, 0.85f, 0.5f);
        G.shake = maxf(G.shake, 0.08f);
        G.skillLive = false;
        break;
      case EV_DROP:
        if (!gDropDown[e.idx]) {
          gDropDown[e.idx] = true; G.fDrop[e.idx] = 0.4f;
          add(2500); sndDrop(x);
          sparks(v3(kDropX[e.idx], kDropY, 1.5f), 8, 50, 0.4f, 1.0f, 0.5f);
          if (gDropDown[0] && gDropDown[1] && gDropDown[2]) {
            add(15000);
            if (!G.multiball) {
              G.lockLit = true;
              show("LOCK IS LIT", "SHOOT THE SAUCER", 2.0f, ST_BIG | ST_FRAME | ST_FLASH, 3);
            } else {
              show("TARGETS", "+50,000 JACKPOT", 1.6f, ST_FRAME, 2);
              G.jackpot += 50000;
              for (auto& d : gDropDown) d = false;
            }
            sndAward();
          }
        }
        G.skillLive = false;
        break;
      case EV_LANE:
        G.fLane[e.idx] = 0.5f; sndLane(x); G.lanesBall++;
        add(500);
        if (G.skillLive && G.state == GS_PLAY) {
          G.skillLive = false;
          if (e.idx == G.skillLane) {
            add(75000); G.statSkill++;
            show("SKILL SHOT", "75,000", 2.2f, ST_HUGE | ST_RAYS | ST_FLASH, 4);
            sndSkill(); G.white = 0.35f;
            sparks(v3(kLaneX[e.idx], kLaneY, 2), 30, 80, 0.5f, 1.0f, 0.8f);
          }
        }
        G.lanes[e.idx] = true;
        if (G.lanes[0] && G.lanes[1] && G.lanes[2]) {
          for (auto& l : G.lanes) l = false;
          for (auto& f : G.fLane) f = 0.8f;
          if (G.bonusX < 6) {
            G.bonusX++;
            char b[32]; snprintf(b, sizeof b, "BONUS %dX", G.bonusX);
            show(b, "", 1.6f, ST_HUGE | ST_SPARK, 2);
          } else { add(25000); show("LANES", "25,000", 1.4f, ST_BIG, 2); }
          sndAward();
        }
        break;
      case EV_INLANE: add(1000); sndLane(x); break;
      case EV_OUTLANE: add(2500); G.statOutlanes++; break;
      case EV_KICKBACK_ZONE:
        gKickbackLit = false; G.fKick = 0.6f; G.statKickbacks++;
        sndKick(); show("KICKBACK", "", 1.2f, ST_BIG | ST_FLASH, 3);
        flashAt(v3(1.8f, 17, 2), col(1, 0.2f, 0.1f), 2.0f);
        sparks(v3(e.p, 1), 16, 60, 1, 0.3f, 0.1f);
        break;
      case EV_ORBIT:
        add(7500); G.orbitsBall++; G.orbits++; G.statOrbits++; G.fOrbit = 0.8f;
        comboCheck("ORBIT");
        if (G.orbits % 2 == 0 && !gKickbackLit) { gKickbackLit = true; show("KICKBACK", "IS LIT", 1.6f, ST_FRAME, 2); }
        else if (G.combo == 0) show("ORBIT", "7,500", 1.0f, ST_SCROLL, 1);
        sndAward();
        break;
      case EV_RAMP_ENTER: sndRampEnter(); G.fRamp = 0.3f; break;
      case EV_RAMP_FAIL: G.statRampFails++; break;
      case EV_RAMP_MADE: {
        G.statRamps++;
        G.ramps++; G.rampsBall++;
        G.fRamp = 1.0f;
        sndRampMade();
        if (G.multiball) {
          long long v = G.jackpot * (G.comboT > 0 ? 2 : 1);
          add(v); G.jackpots++; G.statJackpots++;
          show(G.comboT > 0 ? "DOUBLE JACKPOT" : "JACKPOT", commas(v).c_str(), 2.8f, ST_HUGE | ST_RAYS | ST_FLASH, 7);
          G.jackpot += 50000;
          G.white = 1.0f; G.shake = 0.8f; G.fJack = 1.5f;
          sndJackpot();
          flashAt(v3(20, 86, 10), col(1.0f, 0.9f, 0.5f), 4.0f);
          for (int k = 0; k < 6; k++) sparks(rampAt(gRampLen * (0.3f + k * 0.12f)) + V3{0, 0, 1}, 10, 90, 1.0f, 0.8f, 0.3f);
          G.comboT = 4.0f;
        } else {
          long long v = 10000 + 5000LL * (G.rampsBall - 1);
          add(v);
          comboCheck("RAMP");
          if (G.ramps == 3 && !G.ebGiven) {
            G.ebLit = true; show("EXTRA BALL", "IS LIT", 2.0f, ST_BIG | ST_FRAME | ST_FLASH, 3);
          } else if (G.combo == 0) {
            char b[32]; snprintf(b, sizeof b, "RAMP %d", G.ramps);
            show(b, commas(v).c_str(), 1.2f, ST_BIG | ST_SCROLL, 1);
          }
          sparks(gRampP.back() + V3{0, 0, 1.5f}, 12, 50, 0.2f, 0.9f, 1.0f);
        }
        break;
      }
      case EV_SAUCER: {
        G.statSaucer++;
        sndSaucer(); G.fSaucer = 1.0f;
        Ball& b = gBalls[e.ball];
        b.hold = 1.0f;
        if (G.ebLit) {
          G.ebLit = false; G.ebGiven = true; G.extraBalls++;
          show("EXTRA BALL", "", 2.5f, ST_HUGE | ST_RAYS | ST_FLASH, 6);
          sndExtraBall(); G.white = 0.5f; b.hold = 2.0f;
        }
        if (G.lockLit && !G.multiball && G.state == GS_PLAY) {
          G.lockLit = false; G.locks++; G.statLocks++;
          for (auto& d : gDropDown) d = false;
          if (G.locks >= 2) startMultiball(e.ball);
          else {
            show("BALL 1 LOCKED", "1 MORE FOR MULTIBALL", 2.2f, ST_BIG | ST_FRAME | ST_FLASH, 4);
            sndLock();
            // the ball stays in the lock; a new one comes to the plunger
            b.mode = BM_GONE; gSaucerBusy = false; G.lockedVirtual++;
            serveBall(false);
          }
        } else if (!G.ebGiven || G.extraBalls == 0) {
          add(5000);
          if (G.shows.empty()) show("SAUCER", "5,000", 1.0f, ST_FRAME, 1);
        }
        G.skillLive = false;
        break;
      }
      case EV_DRAIN: {
        G.statDrains++;
        if (G.state != GS_PLAY) break;
        int live = 0;
        for (auto& b : gBalls) if (b.mode != BM_GONE) live++;
        live += G.saucerExtra;
        if (G.toServe > 0) live++;
        if (G.saveT > 0 && !G.tilted) {
          G.statSaves++;
          show("BALL SAVED", "", 1.6f, ST_BIG | ST_FLASH, 4);
          sndBallSave();
          serveBall(true);
          break;
        }
        if (G.multiball && live <= 1) {
          G.multiball = false;
          show("MULTIBALL OVER", "", 1.4f, ST_FRAME, 3);
        }
        if (live == 0) { sndDrain(); endOfBall(); }
        break;
      }
      case EV_LAUNCHED:
        G.statLaunch++;
        if (G.saveArmed) { G.saveT = 10; G.saveArmed = false; }
        G.fGate = 0.3f;
        break;
    }
  }
  gEv.clear();
}

// ---- the autopilot ----------------------------------------------------------------------------------------------------
struct AiFlip { float hold, cool, wait, trig; };
static AiFlip gAi[3] = {{0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}};
static void aiFlippers(float dt) {
  for (int fi = 0; fi < 3; fi++) {
    Flipper& f = gFl[fi];
    AiFlip& a = gAi[fi];
    a.cool -= dt;
    if (a.hold > 0) {
      a.hold -= dt; f.held = true;
      if (a.hold <= 0) { f.held = false; a.cool = 0.22f; }
      continue;
    }
    f.held = false;
    if (a.cool > 0) continue;
    V2 rtip = f.piv + V2{cosf(f.rest), sinf(f.rest)} * f.len;
    bool cradling = false, go = false;
    for (auto& b : gBalls) {
      if (b.mode != BM_TABLE) continue;
      float t;
      V2 q = closestOnSeg(b.p, f.piv, rtip, &t);
      float rad = f.r0 + (f.r1 - f.r0) * t;
      float d = len(b.p - q) - rad - BR;
      V2 ax = rtip - f.piv, rel = b.p - f.piv;
      float cr = ax.x * rel.y - ax.y * rel.x;
      bool above = (f.up > f.rest) ? cr > 0 : cr < 0;
      if (!above || t <= 0.02f) continue;
      if (d < 0.4f && len(b.v) < 25) cradling = true;
      else if (d < a.trig && b.v.y < -15) go = true;
    }
    if (cradling) {
      a.wait += dt;
      if (a.wait > 0.5f + frand() * 0.02f * 30) go = true;
    } else a.wait = 0;
    if (go) {
      a.hold = 0.16f + frand() * 0.08f; f.held = true; a.wait = 0;
      a.trig = 0.2f + frand() * 2.6f;
      sndFlipUp(f.piv.x);
    }
  }
}

static void nudge() {
  if (G.state != GS_PLAY || G.tilted) return;
  float dx = frand2() * 25;
  for (auto& b : gBalls) if (b.mode == BM_TABLE && !ballInShooter(b)) b.v += V2{dx, 35};
  G.shake = maxf(G.shake, 0.25f);
  sndNudge();
  G.tiltMeter += 1.0f;
  if (G.tiltMeter > 3.2f) {
    G.tilted = true; gTilted = true;
    show("TILT", "", 3.0f, ST_HUGE | ST_FLASH, 9);
    sndTilt();
    for (auto& f : gFl) f.held = false;
  } else if (G.tiltMeter > 2.1f) {
    show("DANGER", "", 1.0f, ST_BIG | ST_FLASH, 8);
  }
}

static void rotateLanes(int dir) {
  bool l[3] = {G.lanes[0], G.lanes[1], G.lanes[2]};
  for (int i = 0; i < 3; i++) G.lanes[i] = l[(i - dir + 3) % 3];
  if (G.skillLive && G.state == GS_PLAY) {
    bool launched = false;
    for (auto& b : gBalls) if (b.mode == BM_TABLE && !ballInShooter(b)) launched = true;
    if (!launched) G.skillLane = (G.skillLane + dir + 3) % 3;
  }
}

// ---- per-frame rules update ---------------------------------------------------------------------------------------------
static void gameUpdate(float dt, bool plungeHeld) {
  G.t += dt; G.stateT += dt;
  // serving balls into the shooter lane, one at a time
  if (G.toServe > 0) {
    bool laneBusy = false;
    for (auto& b : gBalls) if (b.mode == BM_TABLE && b.p.x > 48.4f && b.p.y < 30) laneBusy = true;
    G.serveDelay -= dt;
    if (!laneBusy && G.serveDelay <= 0) {
      addBall(kShooterRest + V2{0, 1.5f}, {0, 0});
      G.toServe--; G.serveDelay = 0.8f;
      if (G.autoLaunch) { G.autoPlunge = 1; G.plungeT = 0; G.plungeTarget = 0.62f + frand() * 0.15f; }
      G.autoLaunch = G.toServe > 0 && G.autoLaunch;
    }
  }
  // plunger: the player's key, the autopilot, or an automatic launch (ball save / multiball)
  bool ballReady = false;
  for (auto& b : gBalls) if (ballOnPlunger(b)) ballReady = true;
  bool wantPull = false;
  if (G.autoPlunge) wantPull = true;
  else if (G.ai && (G.state == GS_PLAY || G.state == GS_ATTRACT) && ballReady) {
    if (G.plungeT == 0) G.plungeTarget = 0.15f + frand() * 0.85f;
    wantPull = true;
  } else if (!G.ai) wantPull = plungeHeld;
  if (wantPull) {
    if (G.plungeT == 0) sndPlungerPull();
    G.plungeT += dt;
    gPlunger = minf(1.0f, gPlunger + dt * 1.3f);
    bool release = false;
    if ((G.autoPlunge || G.ai) && gPlunger >= G.plungeTarget) release = true;
    if (release) wantPull = false;
  }
  if (!wantPull && gPlunger > 0) {
    float pull = gPlunger;
    if (pull > 0.05f) {
      for (auto& b : gBalls)
        if (ballOnPlunger(b)) { b.v.y = launchSpeed(pull) + frand() * 2; b.p.y += 0.2f; }
      sndLaunch(pull);
    }
    gPlunger = 0; G.plungeT = 0; G.autoPlunge = 0;
  }
  if (G.ai) aiFlippers(dt);
  // saucer: count down and kick
  for (size_t i = 0; i < gBalls.size(); i++) {
    Ball& b = gBalls[i];
    if (b.mode != BM_SAUCER) continue;
    b.hold -= dt;
    if (b.hold <= 0) {
      b.mode = BM_TABLE; b.p = kSaucer + V2{0, 0.3f};
      b.v = norm(V2{-0.18f, 1}) * (230 + frand() * 30);
      gSaucerBusy = false; gSaucerCool = 2.0f;
      sndKick(); G.fSaucer = 0.5f;
      sparks(v3(kSaucer, 0.5f), 12, 40, 1, 0.9f, 0.4f);
      flashAt(v3(kSaucer, 3), col(1, 0.7f, 0.2f), 1.5f);
    }
  }
  if (G.saucerExtra > 0) {
    G.saucerExtraT -= dt;
    if (G.saucerExtraT <= 0 && !gSaucerBusy) {
      int i = addBall(kSaucer, {0, 0});
      gBalls[i].mode = BM_SAUCER; gBalls[i].hold = 0.4f; gSaucerBusy = true;
      G.saucerExtra--; G.saucerExtraT = 1.0f;
    }
  }
  // spinner scoring
  int half = (int)floorf(gSpinAng / PI);
  if (half != G.lastSpinHalf) {
    int n = abs(half - G.lastSpinHalf);
    G.lastSpinHalf = half;
    add(300LL * n); G.spinsBall += n; G.fSpin = 0.15f;
    sndSpin(2.5f);
  }
  // timers
  if (G.saveT > 0 && !G.multiball) G.saveT -= dt;
  else if (G.saveT > 0) G.saveT -= dt;
  if (G.comboT > 0) G.comboT -= dt;
  G.tiltMeter = maxf(0, G.tiltMeter - dt * 0.45f);
  if (G.skillLive) { bool launched = false; for (auto& b : gBalls) if (b.mode == BM_TABLE && !ballInShooter(b)) launched = true; if (launched) { G.skillT += dt; if (G.skillT > 5) G.skillLive = false; } }
  float* tm[] = {&G.fBump[0], &G.fBump[1], &G.fBump[2], &G.fSling[0], &G.fSling[1], &G.fDrop[0], &G.fDrop[1], &G.fDrop[2],
                 &G.fRamp, &G.fSaucer, &G.fKick, &G.fLane[0], &G.fLane[1], &G.fLane[2], &G.fOrbit, &G.fJack, &G.fFlip[0],
                 &G.fFlip[1], &G.fFlip[2], &G.fGate, &G.fSpin};
  for (float* p : tm) *p = maxf(0, *p - dt);
  G.white = maxf(0, G.white - dt * 2.5f);
  G.shake = maxf(0, G.shake - dt * 1.8f);
  G.lightAmt = maxf(0, G.lightAmt - dt * 9.0f);
  // particles
  for (auto& p : gParts) {
    p.life += dt;
    p.v.z -= 160 * dt; p.v.y -= GY * 0.3f * dt;
    p.p += p.v * dt;
    if (p.p.z < 0.1f) { p.p.z = 0.1f; p.v.z = -p.v.z * 0.4f; p.v.x *= 0.7f; p.v.y *= 0.7f; }
  }
  gParts.erase(std::remove_if(gParts.begin(), gParts.end(), [](const Part& p) { return p.life >= p.max; }), gParts.end());
  // shows
  if (!G.shows.empty()) {
    G.shows.front().t += dt;
    if (G.shows.front().t >= G.shows.front().dur) G.shows.pop_front();
    // small announcements that waited too long behind a big one are stale: drop them
    for (size_t i = 1; i < G.shows.size();) {
      G.shows[i].t -= dt;
      if (G.shows[i].prio <= 2 && G.shows[i].t < -2.0f) G.shows.erase(G.shows.begin() + i);
      else i++;
    }
    if (!G.shows.empty() && G.shows.front().t < 0) G.shows.front().t = 0;
  }
  // state machine
  if (G.state == GS_BALLEND) {
    G.bonusT += dt;
    if (G.bonusT > 1.0f && G.bonusShown < G.bonusTotal) {
      long long step = maxf(1.0f, G.bonusTotal / 40.0f);
      G.bonusShown = std::min(G.bonusTotal, G.bonusShown + step);
      if (++G.bonusTick % 2 == 0) sndBonus(G.bonusTick / 2);
      if (G.bonusShown >= G.bonusTotal) { G.score += G.bonusTotal; G.bonusT = 0.0f; G.bonusTotal = -1; }
    }
    if (G.bonusTotal == -1 && G.bonusT > 1.2f) nextBallOrOver();
    if (G.bonusTotal == 0 && G.bonusT > 2.0f) nextBallOrOver();
  } else if (G.state == GS_OVER) {
    if (G.stateT > 7.0f) { G.state = GS_ATTRACT; G.stateT = 0; }
  } else if (G.state == GS_ATTRACT) {
    // demo play keeps running in the background
    if (liveBalls() == 0 && G.toServe == 0) { serveBall(false); }
  }
  // music intensity
  g_musLevel = G.state == GS_ATTRACT ? 0 : G.multiball ? 2 : 1;
  // rolling sounds
  int ri = 0;
  for (auto& b : gBalls) {
    if (ri > 2) break;
    if (b.mode == BM_TABLE || b.mode == BM_RAMP) {
      float sp = b.mode == BM_RAMP ? fabsf(b.sv) : len(b.v);
      float vol = clampf(sp / 400.0f, 0, 1) * (b.mode == BM_RAMP ? 0.10f : 0.06f);
      setRoll(ri++, vol, b.mode == BM_RAMP ? 900 + sp * 3 : 180 + sp * 1.2f, panX(b.p.x));
    }
  }
  for (; ri < 3; ri++) setRoll(ri, 0, 200, 0);
  // drop drained balls from the list (event indices are only used within a frame)
  gBalls.erase(std::remove_if(gBalls.begin(), gBalls.end(), [](const Ball& b) { return b.mode == BM_GONE; }), gBalls.end());
}
