// Camera lens model (pipeline stage 6), CPU side. The GPU side is shaders/lens_common.glsl + lens.frag.
//
// How it works: the scene is always rendered as an ordinary rectilinear (pinhole) image. The lens pass then
// builds the final image pixel by pixel: output pixel -> distance from the optical centre on the sensor ->
// undo the radial distortion -> the lens projection gives the ray's angle off the axis -> look that ray up in
// the rectilinear render. So the projection (rectilinear, fisheye...) and the distortion are real ray
// mappings, not a screen warp. Since a lens can see wider than the plain fov, this module also tells the
// renderer how wide to render the scene so every output pixel has a ray to read (capped at lens_max_angle;
// past it is the dark edge of the image circle).
//
// Units: sensor positions are in half-widths (the left/right image edge is r = 1). The focal length in those
// units is f = focal_mm / (sensor_mm / 2). Projections give the ideal radius x = r / f for a ray angle theta:
//   rectilinear  x = tan t       equidistant  x = t         equisolid  x = 2 sin(t/2)
//   stereographic x = 2 tan(t/2) orthographic x = sin t
// Distortion (Brown-Conrady radial, written output -> ideal):  r_ideal = r (1 + k1 r^2 + k2 r^4).
// New camera models: add a projection here and in lens_common.glsl, or a profile to LENS_PROFILES.
#pragma once

// LP_PLANET, the "little planet": a stereographic projection of the whole sphere around the camera, centred on the
// ground straight below. The camera is turned to look straight down (main.cpp), the scene is rendered in angle
// space as wide as it goes (88 degrees off the axis), and every ray past that - the horizon and the sky, which ring
// the planet - is the sky model's own colour for that direction (lens.frag).
enum LensProj { LP_RECT, LP_EQUIDIST, LP_EQUISOLID, LP_STEREO, LP_ORTHO, LP_PLANET, LP_COUNT };
static const char* LENS_PROJ_NAME[LP_COUNT] = {"rectilinear", "equidistant fisheye", "equisolid fisheye", "stereographic", "orthographic", "little planet"};

// Presets. Selecting one (lens_profile) copies its values into the lens_* settings; editing any of those
// afterwards switches the profile to "custom". focal 0 = follow the player's fov setting.
struct LensProfile { const char* name; int proj; float focal, sensor, k1, k2, ca, vig, vigOpt, fstop, wideOpen, soft; };
static const LensProfile LENS_PROFILES[] = {
  //  name              projection    focal sensor  k1     k2     CA   vig   opt   f/    open  soft
  {"ideal",             LP_RECT,      0,    36,     0,     0,     0,   0,    0,    8,    1.8f, 0},
  {"35mm prime",        LP_RECT,      0,    36,     0.01f, 0,     0.6f,0.35f,0.15f,2,    1.8f, 0.3f},
  {"16mm wide zoom",    LP_RECT,      16,   36,     0.06f, 0.01f, 1.5f,0.5f, 0.3f, 4,    4,    0.8f},
  {"action cam",        LP_EQUIDIST,  3,    6.2f,   0,     0,     3,   0.4f, 0.2f, 2.8f, 2.8f, 1.5f},
  {"10mm fisheye",      LP_EQUISOLID, 10,   23.6f,  0,     0,     2,   0.6f, 0.1f, 3.5f, 3.5f, 1},
  {"cheap webcam",      LP_RECT,      0,    36,     0.12f, 0,     4,   0.7f, 0.5f, 2,    2,    2.5f},
};
static const int NLENS = sizeof LENS_PROFILES / sizeof LENS_PROFILES[0];   // lens_profile NLENS = custom

static bool lensApplying = false;
static void lensApplyProfile(int i) {
  if (i < 0 || i >= NLENS) return;
  const LensProfile& p = LENS_PROFILES[i];
  lensApplying = true;
  cvSet(CV_lens_projection, (float)p.proj); cvSet(CV_lens_focal, p.focal); cvSet(CV_lens_sensor, p.sensor);
  cvSet(CV_lens_k1, p.k1); cvSet(CV_lens_k2, p.k2); cvSet(CV_lens_ca, p.ca);
  cvSet(CV_lens_vignette, p.vig); cvSet(CV_lens_vignette_optical, p.vigOpt);
  cvSet(CV_lens_fstop, p.fstop); cvSet(CV_lens_wide_open, p.wideOpen); cvSet(CV_lens_softness, p.soft);
  lensApplying = false;
}
// Call from the cvar-changed hook: picks up profile changes, and marks hand edits as "custom".
static void lensOnCvar(int id) {
  if (id == CV_lens_profile) { lensApplyProfile((int)cv[id]); return; }
  if (lensApplying) return;
  static const int own[] = {CV_lens_projection, CV_lens_focal, CV_lens_sensor, CV_lens_k1, CV_lens_k2, CV_lens_ca,
                            CV_lens_vignette, CV_lens_vignette_optical, CV_lens_fstop, CV_lens_wide_open, CV_lens_softness};
  for (int o : own) if (o == id) cv[CV_lens_profile] = (float)NLENS;
}

static float lensFwd(int p, float t) {   // ray angle -> ideal radius / f
  switch (p) {
  case LP_EQUIDIST: return t;
  case LP_EQUISOLID: return 2.f * sinf(t * 0.5f);
  case LP_STEREO: case LP_PLANET: return 2.f * tanf(t * 0.5f);
  case LP_ORTHO: return sinf(t);
  default: return tanf(t);
  }
}
static float lensInv(int p, float x) {   // ideal radius / f -> ray angle, -1 if the lens can't form it
  switch (p) {
  case LP_EQUIDIST: return x;
  case LP_EQUISOLID: return x * 0.5f <= 1.f ? 2.f * asinf(x * 0.5f) : -1.f;
  case LP_STEREO: case LP_PLANET: return 2.f * atanf(x * 0.5f);
  case LP_ORTHO: return x <= 1.f ? asinf(x) : -1.f;
  default: return atanf(x);
  }
}

struct LensState {
  bool on; int proj; float f, k1, k2, thMax, aspect;
  float thx, thy;            // tan(half angle) of the rectilinear projection (viewProj, motion vectors)
  // Fisheye lenses: the scene is not rendered rectilinear (a 170 degree rectilinear image spends its pixels on
  // the corners and the middle comes out ~10x magnified: jagged). It's rendered in angle space instead: scene ndc
  // = direction * ray angle / (ax, ay), equidistant, so its pixels sit where the fisheye needs them.
  bool warp; float ax, ay;   // half extents in radians of the angle-space render
  float ca, taps, vigNat, vigOpt, soft, debug;
  float outHFov, renderHFov; // degrees, for the debug readout
};
static float lensDistort(const LensState& L, float r) { float r2 = r * r; return tmax(r * (1.f + L.k1 * r2 + L.k2 * r2 * r2), 0.f); }

static LensState lensSetup(float fovDeg, float W, float H) {
  LensState L = {};
  const float D2R = 3.14159265f / 180.f;
  L.aspect = H / W;
  L.on = CV(stage_lens) > 0.5f;
  if (!L.on) {
    L.thx = tanf(fovDeg * 0.5f * D2R); L.thy = L.thx * L.aspect;
    L.outHFov = L.renderHFov = fovDeg;
    return L;
  }
  L.proj = (int)CV(lens_projection);
  L.k1 = CV(lens_k1); L.k2 = CV(lens_k2);
  L.thMax = CV(lens_max_angle) * D2R;
  float edge = tmax(lensDistort(L, 1.f), 0.05f);
  if (L.proj == LP_PLANET) {   // the horizon (90 degrees from the nadir) at ~0.8 of the half height at fov 90
    L.thMax = 88.f * D2R;
    L.f = 0.24f / tanf(clampf(fovDeg, 30.f, 150.f) * 0.5f * D2R);
  } else if (CV(lens_focal) > 0.f) L.f = CV(lens_focal) / (CV(lens_sensor) * 0.5f);
  else {   // keep the player's horizontal fov exactly at the left/right edge
    float a = tmin(fovDeg * 0.5f * D2R, L.proj == LP_ORTHO ? 89.f * D2R : 89.5f * D2R);
    L.f = edge / tmax(lensFwd(L.proj, a), 1e-4f);
  }
  auto theta = [&](float r) {
    float t = lensInv(L.proj, lensDistort(L, r) / L.f);
    return (t < 0.f || t > L.thMax) ? L.thMax : t;
  };
  // how wide to render: the largest ray tangent along the edges and the diagonal (sampled: distortion can be wavy)
  // (angles capped just under 90 degrees: the render is a single forward view)
  const float AMAX = 88.f * D2R;
  float rc = sqrtf(1.f + L.aspect * L.aspect), tx = 0, ty = 0, ax = 0, ay = 0;
  for (int i = 1; i <= 24; i++) {
    float s = i / 24.f;
    float a0 = tmin(theta(s), AMAX), a1 = tmin(theta(s * L.aspect), AMAX), a2 = tmin(theta(s * rc), AMAX);
    tx = tmax(tx, tanf(a0)); ty = tmax(ty, tanf(a1));
    float tc = tanf(a2);
    tx = tmax(tx, tc / rc); ty = tmax(ty, tc * L.aspect / rc);
    ax = tmax(ax, tmax(a0, a2 / rc)); ay = tmax(ay, tmax(a1, a2 * L.aspect / rc));
  }
  L.ca = CV(lens_ca) * 0.0005f;   // per mille red-blue -> +-scale per channel
  L.soft = CV(lens_softness) * H / 1080.f;
  float margin = 1.f + L.ca * 2.f + (L.soft * 2.f + 1.f) / W;   // room for CA and blur taps past the edge
  L.thx = tx * margin; L.thy = ty * margin;
  L.warp = L.proj != LP_RECT;
  L.ax = tmin(ax * margin, AMAX); L.ay = tmin(ay * margin, AMAX);
  if (L.warp) {   // the rectilinear frustum only has to contain the view (culling, motion vectors)
    L.thx = tanf(L.ax); L.thy = tanf(L.ay);
    float tc = tanf(sqrtf(L.ax * L.ax + L.ay * L.ay) < AMAX ? sqrtf(L.ax * L.ax + L.ay * L.ay) : AMAX);
    L.thx = tmax(L.thx, tc); L.thy = tmax(L.thy, tc);
  }
  int q = (int)CV(lens_quality);
  L.taps = q <= 0 ? 3.f : q == 1 ? 7.f : 12.f;
  L.vigNat = CV(lens_vignette);
  float stops = 2.f * log2f(tmax(CV(lens_fstop), CV(lens_wide_open)) / CV(lens_wide_open));   // f-number ratio -> stops
  L.vigOpt = CV(lens_vignette_optical) * clampf(1.f - stops / 2.f, 0.f, 1.f);
  L.debug = CV(lens_debug);
  L.outHFov = 2.f * theta(1.f) / D2R;
  L.renderHFov = (L.warp ? 2.f * L.ax : 2.f * atanf(L.thx)) / D2R;
  return L;
}
static void lensUBO(const LensState& L, float lens[4][4]) {
  float v[4][4] = {{(float)L.proj, L.f, L.k1, L.k2}, {L.thx, L.thy, L.ca, L.taps},
                   {L.vigNat, L.vigOpt, L.soft, L.debug}, {L.thMax, L.aspect, L.warp ? L.ax : 0.f, L.warp ? L.ay : 0.f}};
  memcpy(lens, v, sizeof v);
}
// rectilinear ndc (as viewProj gives it) -> where it is in the scene render (the same as warpNdc in common.glsl)
static void lensWarpNdc(const LensState& L, float& x, float& y) {
  if (!L.warp) return;
  float tx = x * L.thx, ty = y * L.thy, r = sqrtf(tx * tx + ty * ty);
  if (r < 1e-7f) { x = y = 0.f; return; }
  float a = atanf(r) / r;
  x = tx * a / L.ax; y = ty * a / L.ay;
}
static const char* lensProfileName() {
  int i = (int)CV(lens_profile);
  return i < NLENS ? LENS_PROFILES[i].name : "custom";
}
