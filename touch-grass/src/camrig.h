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
//   running     the chest heaves with the breath, locked to the steps (rig_run_heave), the camera swings onto
//               each planted foot (rig_run_sway), and every footfall lands as a hard short hit (rig_step_accent)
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
  float bob, gaze, var, lean;
  float heave, rsway, accent;
};
static const RigProfile RIG_PROFILES[] = {
  //  name           rot Hz damp  pos Hz damp  shake step  land  wind | trem Hz breath /min exert sway gait  bank correct | bob  gaze var   lean | heave rsway accent
  {"locked",          0,    0,    0,    0,    0,    0,    0,    0,      10,     0,     14,  0,    0,    0,    0,   0,        0,   0,   0,    0,      0,    0,    0},
  {"handheld",        9,    0.55f,6,    0.45f,0.12f,1,    1,    0.5f,   10,     0.25f, 14,  1,    0.15f,0.5f, 0.3f,0.15f,    1,   0.5f,0.06f,1,      0.3f, 0.3f, 0.3f},
  {"shoulder rig",    5,    0.7f, 4,    0.6f, 0.05f,0.7f, 0.8f, 0.3f,   10,     0.15f, 14,  0.8f, 0.1f, 0.3f, 0.2f,0.1f,     0.8f,0.6f,0.05f,0.8f,   0.25f,0.2f, 0.2f},
  {"helmet cam",      18,   0.35f,14,   0.3f, 0.03f,1.8f, 1.5f, 0.8f,   10,     0.05f, 14,  1,    0.05f,1,    0.6f,0,        1.2f,0.3f,0.06f,1,      0.4f, 0.5f, 0.6f},
  // a gimbal holds the angle but not the position: the bob comes through, its rotation doesn't
  {"gimbal",          2.5f, 1.1f, 3,    0.9f, 0.01f,0.35f,0.4f, 0.1f,   10,     0.05f, 14,  0.5f, 0.05f,0.15f,0,   0,        0.6f,1,   0.04f,0.2f,   0,    0,    0.1f},
  // a fluid head on legs: stiff, only the wind gets through
  {"tripod",          30,   1,    30,   1,    0,    0,    0,    0.15f,  10,     0,     14,  0,    0,    0,    0,   0,        0,   0,   0,    0,      0,    0,    0},
  // a sprung arm on a vest: the camera floats, lags the body and drifts on long slow swings
  {"steadicam",       1.6f, 0.75f,2,    0.65f,0.01f,0.2f, 0.3f, 0.2f,   10,     0.03f, 14,  0.5f, 0.35f,0.4f, 0.4f,0.05f,    0.35f,0.9f,0.04f,0.4f,  0.1f, 0.1f, 0},
  // documentary run-and-gun: light camera, moving fast, constantly reframing; running, the whole body heaves
  // with each breath and the camera swings onto every footfall with a hard hit
  {"run and gun",     7,    0.4f, 7,    0.35f,0.22f,1.6f, 1.4f, 0.6f,   10,     0.4f,  16,  1.6f, 0.3f, 1,    0.5f,0.35f,    1.3f,0.4f,0.08f,1.2f,   1.6f, 1.2f, 1.2f},
  // braced and holding still: the tremor is tiny, the breathing is what moves the picture
  {"braced",          12,   0.8f, 10,   0.8f, 0.04f,0.5f, 0.6f, 0.2f,   9,      0.5f,  10,  1.5f, 0.05f,0.2f, 0.1f,0.05f,    0.6f,0.6f,0.04f,0.6f,   0.3f, 0.2f, 0.3f},
  // tense hands: fast big tremor, quick breathing, jumpy corrections
  {"nervous",         11,   0.4f, 8,    0.4f, 0.35f,1.2f, 1,    0.5f,   11.5f,  0.45f, 22,  1.2f, 0.25f,0.6f, 0.4f,0.6f,     1.1f,0.4f,0.1f, 1,      0.6f, 0.5f, 0.6f},
  // no balance: big slow sway and roll, heavy lurching irregular steps, late corrections
  {"drunk",           2,    0.3f, 1.5f, 0.3f, 0.1f, 1.4f, 1.2f, 0.5f,   8,      0.4f,  16,  0.5f, 2.5f, 2,    1.5f,0.25f,    1.4f,0.2f,0.3f, 1.5f,   0.6f, 1.5f, 0.4f},
  // out of breath: deep fast breathing, a slower bigger tremor, heavy feet
  {"exhausted",       6,    0.5f, 5,    0.45f,0.3f, 1.3f, 1.2f, 0.5f,   7.5f,   1.2f,  30,  2.5f, 0.4f, 0.8f, 0.4f,0.2f,     1.4f,0.3f,0.15f,1.3f,   1.2f, 0.6f, 0.8f},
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
  cvSet(CV_rig_bob, p.bob); cvSet(CV_rig_gaze, p.gaze); cvSet(CV_rig_stride_var, p.var); cvSet(CV_rig_lean, p.lean);
  cvSet(CV_rig_run_heave, p.heave); cvSet(CV_rig_run_sway, p.rsway); cvSet(CV_rig_step_accent, p.accent);
  rigApplying = false;
}
static void rigOnCvar(int id) {
  if (id == CV_rig_mode) { rigApplyProfile((int)cv[id]); return; }
  if (rigApplying) return;
  static const int own[] = {CV_rig_rot_freq, CV_rig_rot_damp, CV_rig_pos_freq, CV_rig_pos_damp, CV_rig_shake, CV_rig_step, CV_rig_land,
                            CV_rig_wind, CV_rig_tremor_freq, CV_rig_breath, CV_rig_breath_rate, CV_rig_exertion, CV_rig_sway,
                            CV_rig_gait_sway, CV_rig_bank, CV_rig_correct, CV_rig_bob, CV_rig_gaze, CV_rig_stride_var, CV_rig_lean,
                            CV_rig_run_heave, CV_rig_run_sway, CV_rig_step_accent};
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
  // gait: stride phase (0..1 = two steps, left foot down at 0, right at 0.5), the gait's strength (fades in and
  // out with walking), this step's random strength and this stride's timing, steps taken, run blend, lean
  float stride = 0, gaitA = 0, stepAmp = 1, strideJit = 1, runW = 0, lean = 0; u32 stepN = 0;
  // running: the breath heave's phase (locked to the steps), the last footstep accent (time since, strength, foot)
  double heavePh = 0; float accT = 1, accK = 0, accFoot = 1;
  // results
  float yaw = 0, pitch = 0, roll = 0, pos[3] = {0, 0, 0};
};
static RigState RIG;

// smooth pseudo-random motion: sums of incommensurate sines (deterministic, frame-rate independent)
static float rigWobble(double t, float a, float b, float c, float ph) {
  return (float)(sin(t * a + ph) * 0.5 + sin(t * b + ph * 1.7) * 0.3 + sin(t * c + ph * 2.9) * 0.2);
}
static float rigSmooth(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0.f, 1.f); return t * t * (3.f - 2.f * t); }
// head: eye position, yaw, pitch; v: the player's velocity; onGround; crouch 0..1; t: time (s)
static void rigUpdate(const float eye[3], float yaw, float pitch, const float v[3], bool onGround, float crouch, double t, float dt) {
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
  // ---- gait -------------------------------------------------------------------------------------------------
  // The head's path over a stride, from human locomotion measurements, as a target the springs follow (so a
  // helmet cam shows all of it, a steadicam isolates it):
  //   walking   an inverted pendulum: the body vaults over the stance leg, highest at mid-stance, dropping
  //             sharply into each heel strike (~4 cm up/down at 1.4 m/s), shifting 2-3 cm over the stance foot,
  //             slowing after each strike; cadence ~1.9 steps/s
  //   running   a bouncing spring: the leg compresses through the short stance (lowest at mid-stance), then a
  //             flight phase (highest mid-flight), ~6-9 cm up/down, narrower side-to-side, ~3 steps/s rising
  //             slowly with speed (faster running = longer strides), torso leaned forward
  //   both      the head yaws and rolls a little with the shoulders and the stance leg; the eyes hold their
  //             target so the head counter-tilts against the bob (rig_gaze); a foot strike is a jolt (soft when
  //             walking, hard when running); every step is a little different (rig_stride_var); the gait fades
  //             in over the first steps and settles out over the last
  float fwdX = sinf(yaw), fwdZ = cosf(yaw), rgtX = cosf(yaw), rgtZ = -sinf(yaw);
  float vf = v[0] * fwdX + v[2] * fwdZ;
  float var = CV(rig_stride_var) * (1.f + S.exert);
  auto hsh = [&](u32 n, u32 k) { u32 s = n * 2246822519u + k * 3266489917u; s ^= s >> 15; s *= 0x2c1b3c6du; s ^= s >> 12; s *= 0x297a2d39u; s ^= s >> 15; return (s & 0xFFFF) / 65535.f * 2.f - 1.f; };
  bool moving = onGround && sp > 0.4f;
  float runT = rigSmooth(1.8f, 2.8f, sp) * (1.f - crouch);
  S.runW += (runT - S.runW) * (1.f - expf(-dt * 4.f));   // the gait changes over a step or two
  float rw = S.runW;
  float fsWalk = 1.2f + 0.45f * sp, fsRun = 2.55f + 0.075f * sp;                 // steps per second
  float fs = clampf(fsWalk + (fsRun - fsWalk) * rw, 0.8f, 3.6f) * (vf < -0.3f * sp ? 1.12f : 1.f) * (1.f + 0.12f * crouch);
  S.gaitA += ((moving ? 1.f : 0.f) - S.gaitA) * (1.f - expf(-dt * (moving ? 4.f : 6.f)));
  float gaitW[3] = {0, 0, 0}, gaitR[3] = {0, 0, 0};   // head-frame offset (right, up, forward m), yaw/pitch/roll rad
  if (S.gaitA > 0.003f) {
    float prev = S.stride;
    S.stride += fs * 0.5f * S.strideJit * dt;
    bool strike = floorf(prev * 2.f) != floorf(S.stride * 2.f);
    if (S.stride >= 1.f) { S.stride -= 1.f; S.strideJit = 1.f + 0.5f * var * hsh(S.stepN, 7); }
    if (strike && moving) {                              // a foot hits the ground
      S.stepN++;
      S.foot = -S.foot;
      S.stepAmp = clampf(1.f + var * 1.5f * hsh(S.stepN, 1), 0.4f, 1.8f);
      float k = CV(rig_step) * (0.3f + 0.7f * rw) * clampf(sp / 6.f, 0.25f, 1.6f) * S.stepAmp * (1.f + 0.5f * S.exert) * (1.f - 0.4f * crouch);
      S.offV[1] -= 0.3f * k;
      S.angV[2] += S.foot * 0.7f * D2R * k * wr * 0.15f;  // roll toward the planted foot
      S.angV[0] += S.foot * 0.3f * D2R * k * wr * 0.15f;
      S.angV[1] -= (0.4f + 0.5f * (1.f - CV(rig_gaze))) * D2R * k * wr * 0.15f;   // the nod the eyes don't catch
      // the accent: the impact itself, too quick for the springs (added after them, below)
      S.accT = 0.f; S.accFoot = (float)S.foot;
      S.accK = CV(rig_step_accent) * (0.25f + 0.75f * rw) * clampf(sp / 5.f, 0.3f, 1.5f) * S.stepAmp * (1.f + 0.6f * S.exert) * (1.f - 0.5f * crouch);
    }
    float s = S.stride * 2.f - floorf(S.stride * 2.f);   // within this step: 0 = foot strike
    const float PI = 3.14159265f;
    // vertical: walking arcs over the leg; running compresses through stance (contact fraction c) then flies
    float hw = clampf(0.02f + 0.015f * sp, 0.f, 0.055f);
    float yW = hw * (sinf(PI * s) - 0.6366f);
    float c = clampf(0.45f - 0.02f * sp, 0.26f, 0.45f);
    // the bounce is biggest jogging and drops off toward a sprint (stiffer legs, longer flat strides)
    float dn = clampf(0.038f - 0.0015f * sp, 0.02f, 0.035f), up = clampf(0.03f - 0.0012f * sp, 0.015f, 0.027f);
    float yR = s < c ? -dn * sinf(PI * s / c) : up * 4.f * ((s - c) / (1.f - c)) * (1.f - (s - c) / (1.f - c));
    yR -= -dn * c * 0.6366f + up * (1.f - c) * 0.6667f;   // zero mean
    float A = S.gaitA * CV(rig_bob) * S.stepAmp * (1.f - 0.4f * crouch);
    float y = (yW + (yR - yW) * rw) * A;
    // side to side over the stance foot (once per stride), surge: braking after each strike
    float lat = (0.025f + (0.01f - 0.025f) * rw) * sinf(2.f * PI * S.stride) * S.gaitA * CV(rig_gait_sway) * (1.f + 0.5f * crouch);
    float surge = -(0.008f + (0.006f - 0.008f) * rw) * sinf(2.f * PI * s) * A;
    gaitW[0] = lat; gaitW[1] = y; gaitW[2] = surge;
    // rotation: shoulder counter-rotation (yaw), lean over the stance leg (roll), and the eyes holding the target
    // ~4 m ahead (pitch against the bob)
    float gz = CV(rig_gaze);
    gaitR[0] = (0.5f + 0.6f * rw) * D2R * (1.f - 0.5f * gz) * sinf(2.f * PI * S.stride + 0.6f) * A;
    gaitR[1] = gz * y / 4.f + (1.f - gz) * (-0.35f * D2R) * sinf(2.f * PI * s) * A;
    gaitR[2] = -(0.6f + 0.3f * rw) * D2R * sinf(2.f * PI * S.stride) * S.gaitA * CV(rig_gait_sway);
    // Running only (fades in with the run blend):
    //   heave  the breathing's rise and tilt, big and locked to the feet (runners breathe in step: one breath
    //          per 4 steps, a quicker inhale than exhale), the chest lifting the camera and tipping it up
    //   sway   the camera swings onto each planted foot: a sine sharpened so it snaps across at the strike and
    //          hangs over the foot through the stance (yaw, roll and a few cm sideways)
    float ra = rw * S.gaitA * (1.f - 0.5f * crouch);
    if (ra > 0.001f) {
      S.heavePh += 6.2831853 * fs * 0.25 * dt;
      if (S.heavePh > 6.2831853 * 64) S.heavePh -= 6.2831853 * 64;
      float hp = (float)S.heavePh;
      float hv = (sinf(hp) + 0.3f * sinf(2.f * hp - 0.6f)) * CV(rig_run_heave) * ra * (1.f + 0.8f * S.exert);
      gaitR[1] += hv * 0.8f * D2R;
      gaitW[1] += hv * 0.012f;
      float sn = sinf(2.f * PI * S.stride);
      float sharp = (sn < 0.f ? -1.f : 1.f) * powf(fabsf(sn), 0.35f);
      float rsw = CV(rig_run_sway) * ra * sharp;
      gaitR[0] += rsw * 0.6f * D2R;
      gaitR[2] -= rsw * 1.0f * D2R;
      gaitW[0] += rsw * 0.015f;
    }
  } else { S.stride = 0.f; S.stepAmp = 1.f; }
  S.accT += dt;
  if (onGround && !S.wasGround && S.lastVy < -1.5f) {     // landing
    float k = CV(rig_land) * clampf(-S.lastVy / 6.f, 0.f, 2.f);
    S.offV[1] -= 0.6f * k;
    S.angV[1] -= 6.f * D2R * k * wr * 0.15f;
  }
  S.wasGround = onGround; S.lastVy = v[1];
  float headAcc[3];
  for (int i = 0; i < 3; i++) { headAcc[i] = (v[i] - S.lastHeadV[i]) / dt; S.lastHeadV[i] = v[i]; }
  // lean: the torso tips forward to accelerate and back to brake, and stays forward a little while running
  {
    float aF = headAcc[0] * fwdX + headAcc[2] * fwdZ;
    float leanT = onGround ? clampf(-aF * 0.0016f, -0.05f, 0.05f) - (0.5f + 0.15f * sp) * D2R * rw * S.gaitA : 0.f;
    S.lean += (leanT * CV(rig_lean) - S.lean) * (1.f - expf(-dt * 5.f));
  }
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
  trem[0] += gaitR[0]; trem[1] += gaitR[1] + S.lean; trem[2] += gaitR[2];
  // position targets: the chest rising, postural sway (cm, fading out while walking), the gait's path
  float swCm = CV(rig_sway) * 0.015f * (1.f - 0.7f * S.gaitA);
  float sx = swCm * rigWobble(t, 0.63f, 1.29f, 2.07f, 8.2f) + gaitW[0], sz = swCm * rigWobble(t, 0.77f, 1.43f, 2.41f, 9.4f) + gaitW[2];
  float ptg[3] = {rgtX * sx + fwdX * sz, bAmp * 0.35f * br + gaitW[1], rgtZ * sx + fwdZ * sz};   // the chest: ~6 mm per degree of tilt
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
  // the footstep accent: a hit that peaks 20 ms after the strike and is gone in ~100 ms, straight onto the
  // camera (the springs would round it off): down, nodding, rolling and kicking toward the planted foot
  float acc = 0.f;
  if (S.accK > 0.f && S.accT < 0.25f) { float x = S.accT / 0.02f; acc = S.accK * x * expf(1.f - x); }
  S.yaw = yaw + S.ang[0] + acc * S.accFoot * 0.25f * D2R;
  S.pitch = clampf(pitch + S.ang[1] - acc * 0.7f * D2R, -1.56f, 1.56f);
  S.roll = S.ang[2] + acc * S.accFoot * 0.5f * D2R;
  for (int i = 0; i < 3; i++) S.pos[i] = eye[i] + S.off[i];
  S.pos[1] -= acc * 0.012f;
  S.pos[0] += rgtX * acc * S.accFoot * 0.004f; S.pos[2] += rgtZ * acc * S.accFoot * 0.004f;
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
