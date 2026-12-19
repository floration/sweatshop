// The physical camera: the camera is a body with mass, held to the player's head by springs, not glued to it.
// Each rotation axis and each position axis is a damped spring (natural frequency + damping ratio) pulling the
// camera toward the head, integrated in small substeps:
//   rotation: off'' = w^2 (tremor - off) - 2 zeta w off'   plus the kicks below; with rig_drag 1 (default) the
//   head's turns come off the offset, so the camera's mass drags behind the mouse; rig_drag 0 = no drag
// The forces on it are physical events, not canned shake curves:
//   footsteps   an impulse per step (vertical, plus an alternating left/right roll and yaw), stepping rate and
//               strength from the walking speed; the spring's response is the bob
//   landing     an impulse from the vertical speed at touchdown
//   inertia     the head accelerating drags the camera behind it (position)
//   tremor      physiological hand tremor (rig_tremor_freq, ~10 Hz) and a slow hand drift, as smooth sums of
//               sines on the target, so it's temporally coherent (no per-frame randomness)
//   breathing   an integrated breathing cycle (rig_breath_rate per minute; a quick inhale, a longer exhale) lifts
//               and tilts the camera with the chest
//   exertion    sprinting winds you (rig_exertion): breathing gets faster and deeper and the tremor grows, then it
//               recovers with a ~10 s time constant
//   sway        postural sway while standing (rig_sway): the slow 0.1-0.5 Hz wander of a body balancing
//   gait sway   walking shifts the body over each planted foot (rig_gait_sway), side to side at half the step rate
//   bank        the camera rolls into fast turns (rig_bank)
//   correction  the operator notices the framing drifting and re-aims with a small quick move every second or
//               two (rig_correct); the springs turn each into a flick with the rig's own overshoot
//   wind        buffeting from wind_strength and the gusts
// Rig presets (rig_mode, [ and ] in game) are sets of those parameters. The aim (gameplay) stays the head's; the
// crosshair is drawn where the head points, so the picture can sway without the aim drifting.
#pragma once

struct RigProfile {
  const char* name;
  float rotF, rotD, posF, posD, shake, step, land, wind;
  float tremF, breath, breathRate, exert, sway, gait, bank, correct;
};
static const RigProfile RIG_PROFILES[] = {
  //  name           rot Hz damp  pos Hz damp  shake step  land  wind | trem Hz breath /min exert sway gait  bank correct
  {"locked",          0,    0,    0,    0,    0,    0,    0,    0,      10,     0,     14,  0,    0,    0,    0,   0},
  {"handheld",        9,    0.55f,6,    0.45f,0.12f,1,    1,    0.5f,   10,     0.25f, 14,  1,    0.15f,0.5f, 0.3f,0.15f},
  {"shoulder rig",    5,    0.7f, 4,    0.6f, 0.05f,0.7f, 0.8f, 0.3f,   10,     0.15f, 14,  0.8f, 0.1f, 0.3f, 0.2f,0.1f},
  {"helmet cam",      18,   0.35f,14,   0.3f, 0.03f,1.8f, 1.5f, 0.8f,   10,     0.05f, 14,  1,    0.05f,1,    0.6f,0},
  {"gimbal",          2.5f, 1.1f, 3,    0.9f, 0.01f,0.35f,0.4f, 0.1f,   10,     0.05f, 14,  0.5f, 0.05f,0.15f,0,   0},
  // a fluid head on legs: stiff, only the wind gets through
  {"tripod",          30,   1,    30,   1,    0,    0,    0,    0.15f,  10,     0,     14,  0,    0,    0,    0,   0},
  // a sprung arm on a vest: the camera floats, lags the body and drifts on long slow swings
  {"steadicam",       1.6f, 0.75f,2,    0.65f,0.01f,0.2f, 0.3f, 0.2f,   10,     0.03f, 14,  0.5f, 0.35f,0.4f, 0.4f,0.05f},
  // documentary run-and-gun: light camera, moving fast, constantly reframing
  {"run and gun",     7,    0.4f, 7,    0.35f,0.22f,1.6f, 1.4f, 0.6f,   10,     0.4f,  16,  1.6f, 0.3f, 1,    0.5f,0.35f},
  // braced and holding still: the tremor is tiny, the breathing is what moves the picture
  {"braced",          12,   0.8f, 10,   0.8f, 0.04f,0.5f, 0.6f, 0.2f,   9,      0.5f,  10,  1.5f, 0.05f,0.2f, 0.1f,0.05f},
  // tense hands: fast big tremor, quick breathing, jumpy corrections
  {"nervous",         11,   0.4f, 8,    0.4f, 0.35f,1.2f, 1,    0.5f,   11.5f,  0.45f, 22,  1.2f, 0.25f,0.6f, 0.4f,0.6f},
  // no balance: big slow sway and roll, heavy lurching steps, late corrections
  {"drunk",           2,    0.3f, 1.5f, 0.3f, 0.1f, 1.4f, 1.2f, 0.5f,   8,      0.4f,  16,  0.5f, 2.5f, 2,    1.5f,0.25f},
  // out of breath: deep fast breathing, a slower bigger tremor
  {"exhausted",       6,    0.5f, 5,    0.45f,0.3f, 1.3f, 1.2f, 0.5f,   7.5f,   1.2f,  30,  2.5f, 0.4f, 0.8f, 0.4f,0.2f},
};
static const int NRIG = sizeof RIG_PROFILES / sizeof RIG_PROFILES[0];   // rig_mode NRIG = custom
static bool rigApplying = false;
static void rigApplyProfile(int i) {
  if (i < 1 || i >= NRIG) return;   // locked keeps the numbers, it just switches the rig off
  const RigProfile& p = RIG_PROFILES[i];
  rigApplying = true;
  cvSet(CV_rig_rot_freq, p.rotF); cvSet(CV_rig_rot_damp, p.rotD); cvSet(CV_rig_pos_freq, p.posF); cvSet(CV_rig_pos_damp, p.posD);
  cvSet(CV_rig_shake, p.shake); cvSet(CV_rig_step, p.step); cvSet(CV_rig_land, p.land); cvSet(CV_rig_wind, p.wind);
  cvSet(CV_rig_tremor_freq, p.tremF); cvSet(CV_rig_breath, p.breath); cvSet(CV_rig_breath_rate, p.breathRate);
  cvSet(CV_rig_exertion, p.exert); cvSet(CV_rig_sway, p.sway); cvSet(CV_rig_gait_sway, p.gait); cvSet(CV_rig_bank, p.bank);
  cvSet(CV_rig_correct, p.correct);
  rigApplying = false;
}
static void rigOnCvar(int id) {
  if (id == CV_rig_mode) { rigApplyProfile((int)cv[id]); return; }
  if (rigApplying) return;
  static const int own[] = {CV_rig_rot_freq, CV_rig_rot_damp, CV_rig_pos_freq, CV_rig_pos_damp, CV_rig_shake, CV_rig_step, CV_rig_land,
                            CV_rig_wind, CV_rig_tremor_freq, CV_rig_breath, CV_rig_breath_rate, CV_rig_exertion, CV_rig_sway,
                            CV_rig_gait_sway, CV_rig_bank, CV_rig_correct};
  for (int o : own) if (o == id && (int)cv[CV_rig_mode] != 0) cv[CV_rig_mode] = (float)NRIG;
}
static const char* rigName() { int i = (int)CV(rig_mode); return i < NRIG ? RIG_PROFILES[i].name : "custom"; }

struct RigState {
  bool init = false;
  double headYaw = 0;                 // unwrapped
  float lastYaw = 0, headPitch = 0;
  float ang[3] = {0, 0, 0}, angV[3] = {0, 0, 0};   // camera yaw, pitch, roll (rad) and rates
  float off[3] = {0, 0, 0}, offV[3] = {0, 0, 0};   // camera position minus head position (m)
  float lastHeadV[3] = {0, 0, 0};
  float gait = 0; int foot = 1; bool wasGround = true; float lastVy = 0;
  double breathPh = 0; float exert = 0;               // breathing cycle (rad), how winded (0..1)
  float corr[2] = {0, 0}, corrT = 0.5f; u32 corrN = 0; // the operator's current re-aim target (rad), time to the next
  float bank = 0;                                     // smoothed roll into turns (rad)
  // results
  float yaw = 0, pitch = 0, roll = 0, pos[3] = {0, 0, 0};
};
static RigState RIG;

// smooth pseudo-random motion: sums of incommensurate sines (deterministic, frame-rate independent)
static float rigWobble(double t, float a, float b, float c, float ph) {
  return (float)(sin(t * a + ph) * 0.5 + sin(t * b + ph * 1.7) * 0.3 + sin(t * c + ph * 2.9) * 0.2);
}
// head: eye position, yaw, pitch; v: the player's velocity; onGround; t: time (s)
static void rigUpdate(const float eye[3], float yaw, float pitch, const float v[3], bool onGround, double t, float dt) {
  RigState& S = RIG;
  dt = clampf(dt, 0.f, 0.05f);
  float dy = yaw - S.lastYaw;
  if (dy > 3.14159265f) dy -= 6.2831853f;
  if (dy < -3.14159265f) dy += 6.2831853f;
  double y0 = S.headYaw, y1 = S.headYaw + dy;
  float p0 = S.headPitch, p1 = pitch;
  S.headYaw = y1; S.lastYaw = yaw; S.headPitch = pitch;
  if (!S.init || CV(rig_mode) < 0.5f || dt <= 0.f) {
    S.init = true;
    S.ang[0] = 0; S.ang[1] = 0; S.ang[2] = 0;
    for (int i = 0; i < 3; i++) { S.angV[i] = 0; S.off[i] = 0; S.offV[i] = 0; S.lastHeadV[i] = v[i]; }
    S.wasGround = onGround; S.lastVy = v[1];
    S.yaw = yaw; S.pitch = pitch; S.roll = 0; memcpy(S.pos, eye, sizeof S.pos);
    return;
  }
  const float D2R = 3.14159265f / 180.f;
  float wr = 6.2831853f * CV(rig_rot_freq), zr = CV(rig_rot_damp), wp = 6.2831853f * CV(rig_pos_freq), zp = CV(rig_pos_damp);
  // impulses (velocity changes) from this frame's events
  float sp = sqrtf(v[0] * v[0] + v[2] * v[2]);
  if (onGround && sp > 0.5f) {
    float stride = 0.75f + sp * 0.06f;                  // metres per step, longer when running
    S.gait += sp / stride * dt;
    if (S.gait >= 1.f) {                                  // a foot hits the ground
      S.gait -= floorf(S.gait);
      S.foot = -S.foot;
      float k = CV(rig_step) * clampf(sp / 6.f, 0.2f, 1.6f);
      S.offV[1] -= 0.35f * k;
      S.angV[2] += S.foot * 0.9f * D2R * k * wr * 0.15f;  // roll toward the planted foot
      S.angV[0] += S.foot * 0.4f * D2R * k * wr * 0.15f;
      S.angV[1] -= 0.5f * D2R * k * wr * 0.15f;
    }
  } else S.gait = 0.5f;
  if (onGround && !S.wasGround && S.lastVy < -1.5f) {     // landing
    float k = CV(rig_land) * clampf(-S.lastVy / 6.f, 0.f, 2.f);
    S.offV[1] -= 0.6f * k;
    S.angV[1] -= 6.f * D2R * k * wr * 0.15f;
  }
  S.wasGround = onGround; S.lastVy = v[1];
  float headAcc[3];
  for (int i = 0; i < 3; i++) { headAcc[i] = (v[i] - S.lastHeadV[i]) / dt; S.lastHeadV[i] = v[i]; }
  // exertion: sprinting (and to a small degree walking) winds you; recovery ~10 s
  {
    float run = CV(move_speed), r = sp / tmax(run, 0.1f);
    float work = sp > run * 1.15f ? 0.09f : sp > 0.5f ? 0.025f * r * r : 0.f;   // sprint ~0.9 after a while, running ~0.25
    S.exert = clampf(S.exert + work * CV(rig_exertion) * dt - S.exert * dt / 10.f, 0.f, 1.f);
  }
  float ex = S.exert;
  // breathing: the cycle runs at the breathing rate (rising with exertion); a quick inhale, a slower exhale
  float bRate = CV(rig_breath_rate) * (1.f + 1.6f * ex) / 60.f;
  S.breathPh += 6.2831853 * bRate * dt;
  if (S.breathPh > 6.2831853 * 64) S.breathPh -= 6.2831853 * 64;
  float bph = (float)S.breathPh;
  float br = sinf(bph) + 0.3f * sinf(2.f * bph - 0.6f);      // chest height, -1..1 ish
  float bAmp = CV(rig_breath) * (1.f + 2.f * ex) * D2R;
  // the operator's corrections: a new small aim error to settle on every 0.6-2.4 s (hashed, so deterministic)
  S.corrT -= dt;
  if (S.corrT <= 0.f) {
    S.corrN++;
    auto hs = [&](u32 k) { u32 s = S.corrN * 2654435761u + k * 40503u; s ^= s >> 15; s *= 0x2c1b3c6du; s ^= s >> 12; return (s & 0xFFFF) / 65535.f; };
    float c = CV(rig_correct) * (1.f + ex) * D2R;
    S.corr[0] = (hs(1) * 2.f - 1.f) * c; S.corr[1] = (hs(2) * 2.f - 1.f) * c * 0.7f;
    S.corrT = 0.6f + 1.8f * hs(3);
  }
  // bank: roll into the turn, eased so a mouse flick doesn't snap it
  float yawRate = (float)(y1 - y0) / dt;
  float bankT = clampf(-yawRate * CV(rig_bank) * 0.03f, -0.12f, 0.12f);
  S.bank += (bankT - S.bank) * (1.f - expf(-dt * 6.f));
  // targets: the head plus tremor, breathing, sway, corrections and wind
  float sh = CV(rig_shake) * (1.f + 1.5f * ex) * D2R;
  float tw = 6.2831853f * CV(rig_tremor_freq);
  float sw = CV(rig_sway) * D2R;
  float wind = CV(rig_wind) * CV(wind_strength) * (0.6f + 0.4f * CV(wind_gust)) * 0.15f * D2R;
  float trem[3] = {
    sh * (0.35f * rigWobble(t, tw * 0.93f, tw * 1.11f, tw * 1.29f, 0.3f) + 0.25f * rigWobble(t, 1.3f, 2.1f, 0.7f, 1.1f)) +
      sw * 0.5f * rigWobble(t, 0.71f, 1.37f, 2.23f, 5.1f) + S.corr[0] + wind * rigWobble(t, 3.1f, 5.3f, 8.9f, 2.f),
    sh * 0.35f * rigWobble(t, tw * 1.03f, tw * 0.79f, tw * 1.37f, 1.9f) + bAmp * 0.5f * br +
      sw * 0.3f * rigWobble(t, 0.83f, 1.61f, 2.71f, 6.3f) + S.corr[1] + wind * rigWobble(t, 2.7f, 4.9f, 7.7f, 3.f),
    sh * 0.4f * rigWobble(t, 0.9f, 1.7f, 2.3f, 0.5f) + bAmp * 0.12f * br + sw * 0.6f * rigWobble(t, 0.57f, 1.19f, 1.93f, 7.7f) + S.bank +
      wind * 1.5f * rigWobble(t, 1.9f, 3.7f, 6.1f, 4.f)};
  // position targets: the chest rising, postural sway (cm), the body over the planted foot
  float fyaw = yaw, rx = cosf(fyaw), rz = -sinf(fyaw);   // the head's right
  float swCm = CV(rig_sway) * 0.015f;
  float lat = onGround && sp > 0.5f ? S.foot * sinf(3.14159265f * S.gait) * 0.022f * CV(rig_gait_sway) : 0.f;
  float sx = swCm * rigWobble(t, 0.63f, 1.29f, 2.07f, 8.2f) + lat, sz = swCm * rigWobble(t, 0.77f, 1.43f, 2.41f, 9.4f);
  float ptg[3] = {rx * sx + sinf(fyaw) * sz, bAmp * 0.35f * br, rz * sx + cosf(fyaw) * sz};   // the chest: ~6 mm per degree of tilt
  int n = tmax(1, (int)ceilf(dt * 480.f));
  float h = dt / n;
  // Rotation: ang[] is the camera's offset from the head; the spring pulls it to the tremor / breathing / wind
  // target, kicked by footsteps and landings.
  //   rig_drag 1 (default): the camera body has inertia: when the head turns, the camera is left behind (the
  //     head's turn comes off the offset, spread over the substeps) and the spring drags it after the mouse, with
  //     the overshoot of the mount's damping. The crosshair stays where the head aims.
  //   rig_drag 0: the view is exactly the mouse's (no drag); the spring only carries the rig's own motion.
  bool drag = CV(rig_drag) > 0.5f;
  float turn[2] = {(float)(y1 - y0) / n, (p1 - p0) / n};
  for (int s = 0; s < n; s++) {
    if (drag) { S.ang[0] -= turn[0]; S.ang[1] -= turn[1]; }
    for (int i = 0; i < 3; i++) {
      float a = wr * wr * (trem[i] - S.ang[i]) - 2.f * zr * wr * S.angV[i];
      S.angV[i] += a * h; S.ang[i] += S.angV[i] * h;
    }
    for (int i = 0; i < 3; i++) {
      // the body takes most of an acceleration; the hands/mount let a quarter of it through as lag
      float a = wp * wp * (ptg[i] - S.off[i]) - 2.f * zp * wp * S.offV[i] - headAcc[i] * 0.25f;
      S.offV[i] += a * h; S.off[i] += S.offV[i] * h;
    }
  }
  for (int i = 0; i < 3; i++) S.off[i] = clampf(S.off[i], -0.25f, 0.25f);
  S.yaw = yaw + S.ang[0];
  S.pitch = clampf(pitch + S.ang[1], -1.56f, 1.56f);
  S.roll = S.ang[2];
  for (int i = 0; i < 3; i++) S.pos[i] = eye[i] + S.off[i];
}

// Where the camera is mounted (rig_mount), applied to the rig's result:
//   1 chest   a body camera clipped 33 cm under the eyes, 15 cm out: it points where the torso faces (the head's
//             turn, a quarter of its up/down look), still on the rig's springs
//   2 low     held at the hip, 0.8 m up (a skate filmer riding behind): aimed like the head
//   3 pole    a security camera on a pole rig_mount_height up, behind you: a pan/tilt head turns it toward you at a
//             motor's speed. Walk out of its view (28 m) and the next camera along picks you up.
struct MountState { int last = 0; bool anchored = false; float pos[3] = {0, 0, 0}, yaw = 0, pitch = 0; int camNo = 3; };
static MountState MOUNT;
static bool rigDetached() { return (int)CV(rig_mount) == 3; }
static void rigMount(const float feet[3], float headYaw, float headPitch, float dt) {
  RigState& S = RIG;
  MountState& M = MOUNT;
  int m = (int)CV(rig_mount);
  if (m != M.last) { M.anchored = false; M.last = m; }
  float fx = sinf(headYaw), fz = cosf(headYaw);
  if (m == 1) {
    S.pos[1] -= 0.33f; S.pos[0] += fx * 0.15f; S.pos[2] += fz * 0.15f;
    S.pitch = clampf(S.pitch - headPitch * 0.75f - 0.05f, -1.5f, 1.5f);
  } else if (m == 2) {
    S.pos[1] += feet[1] + 0.8f - (S.pos[1] - S.off[1]);
    S.pos[0] += fx * 0.25f; S.pos[2] += fz * 0.25f;
  } else if (m == 3) {
    float tg[3] = {feet[0], feet[1] + 1.1f, feet[2]};
    float dx = tg[0] - M.pos[0], dz = tg[2] - M.pos[2];
    if (!M.anchored || sqrtf(dx * dx + dz * dz) > 28.f) {
      float lim = 49.f;
      M.pos[0] = clampf(feet[0] - fx * 7.f - fz * 3.f, -lim, lim);
      M.pos[2] = clampf(feet[2] - fz * 7.f + fx * 3.f, -lim, lim);
      M.pos[1] = CV(rig_mount_height);
      dx = tg[0] - M.pos[0]; dz = tg[2] - M.pos[2];
      M.yaw = atan2f(dx, dz); M.pitch = atan2f(tg[1] - M.pos[1], sqrtf(dx * dx + dz * dz));
      if (M.anchored) M.camNo = M.camNo % 16 + 1;
      M.anchored = true;
    }
    M.pos[1] = CV(rig_mount_height);
    float ay = atan2f(dx, dz), ap = atan2f(tg[1] - M.pos[1], sqrtf(dx * dx + dz * dz));
    float ey = ay - M.yaw;
    while (ey > 3.14159265f) ey -= 6.2831853f;
    while (ey < -3.14159265f) ey += 6.2831853f;
    float ep = ap - M.pitch;
    const float RATE = 45.f * 3.14159265f / 180.f;   // the pan/tilt motor's top speed, eased in near the target
    M.yaw += clampf(ey * 3.f, -RATE, RATE) * dt;
    M.pitch += clampf(ep * 3.f, -RATE, RATE) * dt;
    memcpy(S.pos, M.pos, sizeof S.pos);
    S.yaw = M.yaw; S.pitch = M.pitch; S.roll = 0;
  }
}
