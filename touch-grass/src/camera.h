// The camera body's control loops: metering -> auto exposure (with adaptation), auto white balance, autofocus
// (contrast detect with real focus hunting, phase detect, hybrid), the exposure triangle, and the shutter.
// CPU side; the GPU side is shaders/camera_stats.frag (measurements), dof_coc/dof_blur/optics.frag (focus you
// can see) and shutter.frag (motion blur over the exposure time + rolling shutter readout).
//
// How the loop works, like a real camera: a GPU pass measures the image the lens forms on the sensor (a 32x18
// meter grid and an 8x8 grid over the AF zone: brightness, colour, focus contrast, subject distance) into a tiny
// RGBA32F texture that is copied back to the CPU. The CPU reads it when that frame's fence has signalled (2 frames
// later, which is the camera's measurement latency: contrast AF overshoots because of it) and runs the controllers.
// Metering reads the image before exposure is applied, so the loop is open (no feedback oscillation).
//
// Temporal stability: every controller is a first-order low-pass in a perceptual unit (stops for exposure, mireds
// for white balance, dioptres for focus) with a dead band (ae_tolerance, awb_tolerance, af_tolerance /
// af_sensitivity) and a hold time (af_retrigger), so small changes in the scene don't make the picture breathe.
//
// Exposure triangle, relative to a reference exposure of 1/4000 s at f/2 (light = 1), through an ND filter:
//   light = (t / (1/4000)) * (2 / N)^2 * 2^-ND     picture gain = light * ISO / base ISO
// The sensor gets `light` (photons, so noise) and the ISO (gain); stage 9 applies the total picture gain.
// New camera bodies: another exposure program or AF method is a case in camUpdate.
#pragma once

static const int CAM_GX = 32, CAM_GY = 18, CAM_AFN = 8;   // meter grid, AF grid (CAM_AFN x CAM_AFN)
static const int CAM_STATS_W = 32, CAM_STATS_H = 20;      // rows 0-17 meter, rows 18-19 the 64 AF cells
// The reference exposure for light = 1: the default sunny scene at base ISO. 1/4000 s at f/2 is "sunny 16"
// (1/100 s at f/16, ISO 100) give or take a stop.
static const float CAM_REF_SHUTTER = 1.f / 4000.f, CAM_REF_FSTOP = 2.f;

enum { AF_LOCKED, AF_SEARCH, AF_RETURN, AF_TRACK };
static const char* AF_STATE_NAME[4] = {"LOCKED", "HUNTING", "SETTLING", "TRACKING"};

struct CameraState {
  bool init = false;
  // measurements (from the last readback)
  float meterLum = 0.18f, hiLum = 1.f, zoneLum = 0.18f, contrast = 0, subjectD = 0; bool subjectOk = false;
  // exposure
  float evTarget = 0, evHeld = 0, ev = 0; bool aeTracking = false;   // log2 of the picture gain
  float shutter = CAM_REF_SHUTTER, isoGain = 1, fstop = CAM_REF_FSTOP, light = 1, gain = 1, missStops = 0;
  // white balance
  float wbEstK = 6500, miredHeld = 1e6f / 6500, mired = 1e6f / 6500; bool awbTracking = false;
  float wbK = 6500, wbTint = 0;
  // focus (dioptres = 1 / distance in metres; 0 = infinity)
  float focusD = 0.1f, motorTarget = 0.1f, maxD = 4;
  int afState = AF_SEARCH, afDir = 1, afRev = 0, afEnds = 0, afSettle = 0;
  float afStep = 0.35f, afPrevC = -1, afBestC = -1, afBestD = 0, afLockC = 0, afLockLum = 0, afTimer = 0;
  // derived for the GPU this frame
  float fMm = 18, pxPerD = 0, cocMax = 0, zone[4] = {0.44f, 0.4f, 0.56f, 0.6f};
};
static CameraState CAM;
static float CAM_LAST[CAM_STATS_H][CAM_STATS_W][4];   // the last measurements, for the debug overlay

// ---- white balance helpers ----------------------------------------------------------------------------------------
// A camera set to `kelvin` assumes light of that colour and divides it out. Blackbody colour from Tanner Helland's
// fit, made linear; gains normalised to keep brightness, so 6500 K + 0 tint = no change.
static void kelvinRGB(float k, float o[3]) {
  float t = k / 100.f, r, g, b;
  r = t <= 66 ? 255.f : 329.698727446f * powf(t - 60, -0.1332047592f);
  g = t <= 66 ? 99.4708025861f * logf(t) - 161.1195681661f : 288.1221695283f * powf(t - 60, -0.0755148492f);
  b = t >= 66 ? 255.f : t <= 19 ? 0.f : 138.5177312231f * logf(t - 10) - 305.0447927307f;
  float c[3] = {r, g, b};
  for (int i = 0; i < 3; i++) o[i] = powf(clampf(c[i], 8.f, 255.f) / 255.f, 2.2f);
}
static void whiteBalance(float kelvin, float tint, float g[3]) {
  float ref[3], cam[3];
  kelvinRGB(6500, ref); kelvinRGB(kelvin, cam);
  for (int i = 0; i < 3; i++) g[i] = ref[i] / cam[i];
  g[1] *= 1.f - 0.3f * tint;
  float l = g[0] * 0.2126f + g[1] * 0.7152f + g[2] * 0.0722f;
  for (int i = 0; i < 3; i++) g[i] = clampf(g[i] / l, 0.05f, 8.f);
}
// The colour temperature whose blue/red balance matches an estimated illuminant (blackbody locus only: the
// green-magenta axis is left to wb_tint, so a lawn filling the frame can't turn the picture magenta).
static float kelvinOf(const float rgb[3]) {
  float target = logf(tmax(rgb[2], 1e-6f) / tmax(rgb[0], 1e-6f));
  float lo = 1e6f / 2000.f, hi = 1e6f / 12000.f;   // mireds (hot = small)
  for (int i = 0; i < 24; i++) {
    float m = (lo + hi) * 0.5f, c[3];
    kelvinRGB(1e6f / m, c);
    if (logf(c[2] / c[0]) < target) lo = m; else hi = m;   // too red -> hotter
  }
  return 1e6f / ((lo + hi) * 0.5f);
}

// Exponential approach with a time constant (frame-rate independent).
static float camApproach(float cur, float target, float tau, float dt) { return cur + (target - cur) * (1.f - expf(-dt / tmax(tau, 1e-3f))); }
// Dead band + tracking: the held target only moves once the measurement leaves the band, then follows it until
// the output has caught up. This is what stops a camera's exposure/WB from twitching.
static void camHold(float measured, float& held, float output, bool& tracking, float band, float done) {
  if (fabsf(measured - held) > band) tracking = true;
  if (tracking) { held = measured; if (fabsf(output - held) < done) tracking = false; }
}

// ---- reading the statistics ----------------------------------------------------------------------------------------
static float camLuma(const float* p) { return p[0] * 0.2126f + p[1] * 0.7152f + p[2] * 0.0722f; }

static void camMeasure(const float* st /* CAM_STATS_W * CAM_STATS_H * 4 */) {
  CameraState& C = CAM;
  memcpy(CAM_LAST, st, sizeof CAM_LAST);
  int mode = (int)CV(ae_meter);
  // meter grid
  double lw = 0, lsum = 0, aw = 0, asum = 0;
  std::vector<float> lums;
  lums.reserve(CAM_GX * CAM_GY);
  float illum[3] = {0, 0, 0}; double iw = 0;
  for (int y = 0; y < CAM_GY; y++)
    for (int x = 0; x < CAM_GX; x++) {
      const float* p = st + (y * CAM_STATS_W + x) * 4;
      float L = tmax(camLuma(p), 1e-5f);
      float dx = (x + 0.5f) / CAM_GX - 0.5f, dy = (y + 0.5f) / CAM_GY - 0.5f, r2 = dx * dx + dy * dy;
      lums.push_back(L);
      // matrix: log average, gently centre-biased; centre-weighted: arithmetic, strongly centre-biased
      float wm = 1.f + 2.f * expf(-r2 / (2 * 0.3f * 0.3f));
      lw += wm * log2(L); lsum += wm;
      float wc = expf(-r2 / (2 * 0.18f * 0.18f));
      aw += wc * L; asum += wc;
      // grey-world on near-neutral cells (saturated grass and sky say little about the light's colour)
      float mx = tmax(p[0], tmax(p[1], p[2])), mn = tmin(p[0], tmin(p[1], p[2]));
      float sat = mx > 1e-5f ? (mx - mn) / mx : 1.f;
      float w = L * (1.f - sat) * (1.f - sat);
      for (int c = 0; c < 3; c++) illum[c] += p[c] * w;
      iw += w;
    }
  std::sort(lums.begin(), lums.end());
  C.hiLum = lums[(size_t)(lums.size() * 0.97f)];
  // AF zone
  float zl = 0, ctr = 0;
  std::vector<float> dio, all;
  for (int i = 0; i < CAM_AFN * CAM_AFN; i++) {
    const float* p = st + (CAM_GY * CAM_STATS_W + i) * 4;
    ctr += p[0]; zl += p[1];
    all.push_back(p[2]);
    if (p[0] > 0.002f) dio.push_back(p[2]);   // phase detection needs texture in the cell
    else if (p[3] > p[2] * 1.15f + 0.02f) dio.push_back(p[3]);   // or an outline: a silhouette's edge stays visible to it out of focus
  }
  C.zoneLum = tmax(zl / (CAM_AFN * CAM_AFN), 1e-5f);
  C.contrast = ctr / (CAM_AFN * CAM_AFN);
  // a plain surface filling the zone (a pill close up): phase pixels still pick up its faint shading, so the zone's
  // own distance is the best guess (the measure above runs on the defocused image, which washes that shading out)
  if (dio.size() < 3) dio = all;
  C.subjectOk = dio.size() >= 3;
  if (C.subjectOk) {   // nearest-biased: what the AF zone's subject is, not the background behind it
    std::sort(dio.begin(), dio.end());
    C.subjectD = dio[(size_t)(dio.size() * 0.75f)];
  }
  C.meterLum = mode == 2 ? C.zoneLum : mode == 1 ? (float)(aw / asum) : exp2f((float)(lw / lsum));
  if (iw > 1e-6) {
    float e[3] = {(float)(illum[0] / iw), (float)(illum[1] / iw), (float)(illum[2] / iw)};
    // the camera's current WB is not in these numbers (measured before stage 9), so this is the light itself
    C.wbEstK = kelvinOf(e);
  }
}

// ---- the controllers ------------------------------------------------------------------------------------------------
static void camExposure(float dt) {
  CameraState& C = CAM;
  int mode = (int)CV(ae_mode);
  float headroom = powf(2.f, CV(sensor_headroom));
  C.fstop = CV(lens_fstop);
  float apert = (CAM_REF_FSTOP / C.fstop) * (CAM_REF_FSTOP / C.fstop) * exp2f(-CV(lens_nd));
  float isoMax = tmax(CV(ae_max_iso) / CV(sensor_base_iso), 1.f);
  if (mode == 0) {   // manual: what the photographer set
    C.shutter = 1.f / CV(sensor_shutter);
    C.isoGain = tmax(CV(sensor_iso) / CV(sensor_base_iso), 0.01f);
    C.light = C.shutter / CAM_REF_SHUTTER * apert;
    C.gain = C.light * C.isoGain * powf(2.f, CV(exposure_ev));
    C.ev = C.evHeld = C.evTarget = log2f(C.gain);
    C.missStops = 0;
    return;
  }
  // what the meter wants: the scene's average at ae_key, plus compensation
  float g = log2f(CV(ae_key) / tmax(C.meterLum, 1e-5f)) + CV(exposure_ev);
  if (CV(ae_meter) < 0.5f) g = tmin(g, log2f(headroom * 1.4f / tmax(C.hiLum, 1e-5f)));   // matrix: hold highlights back
  C.evTarget = clampf(g, -14.f, 14.f);
  if (!C.init) C.ev = C.evHeld = C.evTarget;
  camHold(C.evTarget, C.evHeld, C.ev, C.aeTracking, CV(ae_tolerance), 0.02f);
  C.ev = camApproach(C.ev, C.evHeld, C.evHeld > C.ev ? CV(ae_speed_up) : CV(ae_speed_down), dt);
  // the program: split the gain into shutter and ISO at this aperture
  float G = exp2f(C.ev);
  float tFast = 1.f / 8000.f, tSlow = 1.f / CV(ae_min_shutter), tFloor = 1.f / 15.f;
  float perT = apert / CAM_REF_SHUTTER;   // gain per second of exposure at base ISO
  if (mode == 2) {   // shutter priority: the shutter is fixed, ISO follows
    C.shutter = 1.f / CV(sensor_shutter);
    C.isoGain = clampf(G / (perT * C.shutter), 1.f, isoMax);
  } else {           // program: shutter first (down to ae_min_shutter), then ISO, then slower still
    C.isoGain = 1.f;
    C.shutter = G / perT;
    if (C.shutter > tSlow) {
      C.shutter = tSlow;
      C.isoGain = G / (perT * C.shutter);
      if (C.isoGain > isoMax) { C.isoGain = isoMax; C.shutter = tmin(G / (perT * isoMax), tFloor); }
    }
    C.shutter = clampf(C.shutter, tFast, tFloor);
  }
  C.light = C.shutter * perT;
  C.gain = C.light * C.isoGain;
  C.missStops = C.ev - log2f(C.gain);   // + = the camera ran out of light (underexposed), - = out of fast shutter
}

static void camWhiteBalance(float dt) {
  CameraState& C = CAM;
  C.wbTint = CV(wb_tint);
  if (CV(awb_mode) < 0.5f) { C.wbK = CV(wb_temp); C.mired = C.miredHeld = 1e6f / C.wbK; return; }
  float m = 1e6f / 6500.f + (1e6f / C.wbEstK - 1e6f / 6500.f) * CV(awb_strength);
  if (!C.init) C.mired = C.miredHeld = m;
  camHold(m, C.miredHeld, C.mired, C.awbTracking, CV(awb_tolerance), 1.f);
  C.mired = camApproach(C.mired, C.miredHeld, CV(awb_speed), dt);
  C.wbK = 1e6f / C.mired;
}

static void camRefocus() {
  CameraState& C = CAM;
  C.afState = AF_SEARCH; C.afRev = 0; C.afEnds = 0; C.afSettle = 0; C.afPrevC = -1; C.afBestC = -1;
  C.afStep = CV(af_step); C.afTimer = 0;
  C.afDir = C.focusD < C.maxD * 0.5f ? 1 : -1;
  C.motorTarget = C.focusD;
}
static void camFocusMotor(float dt) {   // the lens's focus group moves at af_speed, easing in at the end
  CameraState& C = CAM;
  float err = C.motorTarget - C.focusD, v = tmin(CV(af_speed), fabsf(err) * 15.f + 0.05f) * dt;
  C.focusD = fabsf(err) <= v ? C.motorTarget : C.focusD + (err > 0 ? v : -v);
  if (fabsf(C.motorTarget - C.focusD) < 1e-4f) C.afSettle++; else C.afSettle = 0;
}
// Contrast detect: the camera can't tell which way focus is, only whether the picture got sharper. It steps the
// lens, waits for a fresh measurement, and climbs the contrast hill; passing the peak reverses with a smaller
// step. On a low-contrast subject the hill is flat, so it sweeps the whole range end to end: focus hunting.
static void camContrastStep() {
  CameraState& C = CAM;
  if (C.afSettle < 3) return;   // the stats in hand were taken while the lens was still moving
  float c = C.contrast;
  if (C.afState == AF_RETURN) { C.afState = AF_LOCKED; C.afLockC = c; C.afLockLum = C.zoneLum; C.afTimer = 0; return; }
  if (c > C.afBestC) { C.afBestC = c; C.afBestD = C.focusD; }
  if (C.afPrevC >= 0) {
    float rel = (c - C.afPrevC) / tmax(C.afPrevC, 1e-6f);
    if (rel < -0.015f) {   // got worse: wrong way, or just past the peak
      C.afDir = -C.afDir; C.afRev++;
      if (C.afRev > 1) C.afStep *= 0.45f;
    }
  }
  C.afPrevC = c;
  float next = C.focusD + C.afDir * C.afStep;
  if (next < 0.f || next > C.maxD) {   // hit the end stop
    next = clampf(next, 0.f, C.maxD);
    if (fabsf(next - C.focusD) < 1e-4f) { C.afDir = -C.afDir; C.afEnds++; next = clampf(C.focusD + C.afDir * C.afStep, 0.f, C.maxD); }
  }
  if (C.afStep < 0.02f || C.afRev >= 6 || C.afEnds >= 2) {   // found it (or gave up after a full sweep): go to the best seen
    C.afState = AF_RETURN; C.motorTarget = C.afBestD;
    C.afSettle = 0;
    return;
  }
  C.motorTarget = next; C.afSettle = 0;
}
static void camFocus(float dt) {
  CameraState& C = CAM;
  C.maxD = 1.f / CV(lens_min_focus);
  int mode = (int)CV(af_mode);
  if (mode == 0) { C.motorTarget = clampf(1.f / CV(lens_focus), 0.f, C.maxD); C.afState = AF_LOCKED; camFocusMotor(dt); return; }
  if (!C.init) camRefocus();
  bool phase = mode >= 2;
  if (C.afState == AF_LOCKED || C.afState == AF_TRACK) {
    // what would make it refocus: the subject moved (phase), or the picture went soft / the scene changed (contrast)
    bool trigger;
    if (phase && C.subjectOk) trigger = fabsf(C.subjectD - C.motorTarget) > CV(af_tolerance) + 0.03f * C.subjectD;
    else trigger = C.contrast < C.afLockC * (1.f - CV(af_sensitivity)) || fabsf(log2f(C.zoneLum / tmax(C.afLockLum, 1e-5f))) > 1.f;
    C.afTimer = trigger ? C.afTimer + dt : 0.f;
    if (C.afState == AF_TRACK) {   // phase detect follows the subject continuously once it has started moving
      if (C.subjectOk) C.motorTarget = clampf(C.subjectD, 0.f, C.maxD);
      if (C.afSettle >= 2 && !trigger) {
        if (mode == 3) { camRefocus(); C.afStep = CV(af_step) * 0.15f; C.afRev = 2; }   // hybrid: contrast fine-tune
        else { C.afState = AF_LOCKED; C.afLockC = C.contrast; C.afLockLum = C.zoneLum; }
      }
    } else if (C.afTimer >= CV(af_retrigger)) {
      C.afTimer = 0;
      if (phase && C.subjectOk) { C.afState = AF_TRACK; C.motorTarget = clampf(C.subjectD, 0.f, C.maxD); }
      else if (!phase || mode == 3) camRefocus();
    }
  }
  if (C.afState == AF_SEARCH || C.afState == AF_RETURN) {
    if (phase && C.subjectOk && C.afState == AF_SEARCH && C.afPrevC < 0 && C.afRev == 0) {   // phase knows where to go
      C.afState = AF_TRACK; C.motorTarget = clampf(C.subjectD, 0.f, C.maxD);
    } else if (phase && mode == 2 && !C.subjectOk) {
      C.afState = AF_LOCKED;   // nothing for phase detection to see: it just holds
    } else camContrastStep();
  }
  camFocusMotor(dt);
}

// ---- per frame ------------------------------------------------------------------------------------------------------
// stats: the readback (or null if none arrived), dt: frame time, fovDeg/W/H: the output image, lensF: the lens's
// focal length in half sensor widths (0 if the lens stage is off).
static void camUpdate(const float* stats, float dt, float fovDeg, float W, float H, float lensF) {
  CameraState& C = CAM;
  dt = clampf(dt, 0.f, 0.1f);
  if (stats) camMeasure(stats);
  camExposure(dt);
  camWhiteBalance(dt);
  camFocus(dt);
  if (stats) C.init = true;   // until the first measurement arrives, everything snaps instead of adapting
  // AF zone in output UV (square)
  float a = CV(af_area) * 0.5f, ay = a * W / H;
  C.zone[0] = 0.5f - a; C.zone[1] = 0.5f - ay; C.zone[2] = 0.5f + a; C.zone[3] = 0.5f + ay;
  // thin lens: blur circle on the sensor c = A f |1/S - 1/d| / (1 - f/S), A = f/N; to output pixels
  float sw = CV(lens_sensor);
  C.fMm = lensF > 0 ? lensF * sw * 0.5f : sw * 0.5f / tanf(fovDeg * 0.5f * 3.14159265f / 180.f);
  float fm = C.fMm * 0.001f, A = C.fMm / C.fstop;
  C.pxPerD = A * fm / tmax(1.f - fm * C.focusD, 0.05f) / sw * W;
  float lim = CV(lens_dof_max) * H / 1080.f;
  C.cocMax = tmin(lim, C.pxPerD * tmax(C.focusD, 1.f / 0.3f - C.focusD));   // nearest ~0.3 m .. infinity
  if (CV(lens_dof) < 0.5f) C.cocMax = 0.f;
  if (CV(lens_sweet) > 0.f) C.cocMax = tmax(C.cocMax, CV(lens_sweet_blur) * H / 1080.f);   // the Lensbaby's blur ring
}
static void camUBO(float dt, float W, float H, float c[4][4]) {
  const CameraState& C = CAM;
  dt = tmax(dt, 1e-4f);
  bool sens = CV(stage_sensor) > 0.5f;
  float blur = sens ? CV(shutter_blur) * C.shutter / dt : 0.f;
  float roll = sens ? CV(sensor_readout) * 0.001f / dt : 0.f;
  float v[4][4] = {{CV(lens_dof) > 0.5f ? C.pxPerD : 0.f, C.focusD, C.cocMax, CV(lens_dof_res)},
                   {blur, roll, CV(shutter_taps), CV(camera_debug)},
                   {C.zone[0], C.zone[1], C.zone[2], C.zone[3]},
                   {W, H, 0, 0}};
  memcpy(c, v, sizeof v);
}
static bool camDofOn() { return (CV(lens_dof) > 0.5f || CV(lens_sweet) > 0.f) && CAM.cocMax > 0.5f; }
static bool camShutterOn() { return CV(stage_sensor) > 0.5f && (CV(shutter_blur) > 0.f || CV(sensor_readout) > 0.f); }
