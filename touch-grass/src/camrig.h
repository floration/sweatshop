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
//   tremor      hand tremor (~8-12 Hz) and breathing (~0.25 Hz) as smooth sums of sines on the target, so it's
//               temporally coherent (no per-frame randomness)
//   wind        buffeting from wind_strength and the gusts
// Mounts (rig_mode) are presets of those parameters. The aim (gameplay) stays the head's; the crosshair is drawn
// where the head points, so the picture can sway without the aim drifting.
#pragma once

struct RigProfile { const char* name; float rotF, rotD, posF, posD, shake, step, land, wind; };
static const RigProfile RIG_PROFILES[] = {
  //  name            rot Hz  damp  pos Hz  damp  shake  step  land  wind
  {"locked",          0,      0,    0,      0,    0,     0,    0,    0},
  {"handheld",        9,      0.55f,6,      0.45f,0.12f, 1,    1,    0.5f},
  {"shoulder rig",    5,      0.7f, 4,      0.6f, 0.05f, 0.7f, 0.8f, 0.3f},
  {"helmet cam",      18,     0.35f,14,     0.3f, 0.03f, 1.8f, 1.5f, 0.8f},
  {"gimbal",          2.5f,   1.1f, 3,      0.9f, 0.01f, 0.35f,0.4f, 0.1f},
};
static const int NRIG = sizeof RIG_PROFILES / sizeof RIG_PROFILES[0];   // rig_mode NRIG = custom
static bool rigApplying = false;
static void rigApplyProfile(int i) {
  if (i < 1 || i >= NRIG) return;   // locked keeps the numbers, it just switches the rig off
  const RigProfile& p = RIG_PROFILES[i];
  rigApplying = true;
  cvSet(CV_rig_rot_freq, p.rotF); cvSet(CV_rig_rot_damp, p.rotD); cvSet(CV_rig_pos_freq, p.posF); cvSet(CV_rig_pos_damp, p.posD);
  cvSet(CV_rig_shake, p.shake); cvSet(CV_rig_step, p.step); cvSet(CV_rig_land, p.land); cvSet(CV_rig_wind, p.wind);
  rigApplying = false;
}
static void rigOnCvar(int id) {
  if (id == CV_rig_mode) { rigApplyProfile((int)cv[id]); return; }
  if (rigApplying) return;
  static const int own[] = {CV_rig_rot_freq, CV_rig_rot_damp, CV_rig_pos_freq, CV_rig_pos_damp, CV_rig_shake, CV_rig_step, CV_rig_land, CV_rig_wind};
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
  // targets: the head plus tremor, breathing and wind
  float sh = CV(rig_shake) * D2R;
  float wind = CV(rig_wind) * CV(wind_strength) * (0.6f + 0.4f * CV(wind_gust)) * 0.15f * D2R;
  float trem[3] = {
    sh * (0.35f * rigWobble(t, 53.f, 71.f, 89.f, 0.3f) + 0.25f * rigWobble(t, 1.3f, 2.1f, 0.7f, 1.1f)) + wind * rigWobble(t, 3.1f, 5.3f, 8.9f, 2.f),
    sh * (0.35f * rigWobble(t, 61.f, 47.f, 83.f, 1.9f) + 0.6f * (float)sin(t * 1.57)) + wind * rigWobble(t, 2.7f, 4.9f, 7.7f, 3.f),
    sh * 0.4f * rigWobble(t, 0.9f, 1.7f, 2.3f, 0.5f) + wind * 1.5f * rigWobble(t, 1.9f, 3.7f, 6.1f, 4.f)};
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
      float a = -wp * wp * S.off[i] - 2.f * zp * wp * S.offV[i] - headAcc[i] * 0.25f;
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
