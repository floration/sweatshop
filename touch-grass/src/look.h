// Camera looks: the recording medium (stage 12, shaders/look.frag), the optics extras (anamorphic, Petzval swirl,
// Lensbaby sweet spot: dof_*.frag; streaks and CCD smear: streak*.frag), the on-camera flash (lighting.glsl), and
// the presets on the number keys that set the whole camera up as one kind of camera.
//
// A preset is a list of settings applied over the defaults of every camera setting (lens, sensor, exposure, focus,
// shutter, camera, rig, processing, codec, grade, look, fov and the stage switches), so a preset never inherits
// another's leftovers. Pressing a preset's key again goes to its next variant (VHS -> Hi8 -> MiniDV...);
// Backspace goes back to the default camera. The world isn't touched, except Nightlife's time of day, which is put
// back when you leave it.
// New presets: a line in PRESETS (any cvar, in the order written; profile switches first, then their overrides).
#pragma once

// ---- the recording format --------------------------------------------------------------------------------------
struct LookState {
  double acc = 0;          // time since the last recorded frame (look_fps)
  u32 seed = 1;            // recorded frame counter (the shader's randomness)
  bool newFrame = true;    // this frame is recorded (else the held one is shown)
  float weave[2] = {0, 0}, flicker = 1;
  Tex hold; u32 holdW = 0, holdH = 0; bool holdOk = false;   // the last recorded frame
  double tapeT0 = 0;       // the tape counter's start
};
static LookState LOOK;

static bool lookOn() {
  return CV(look_format) > 0.5f || CV(look_aspect) > 0.f || CV(look_fps) > 0.f || CV(look_osd) > 0.5f || CV(look_mono) > 0.f ||
         CV(look_palette) > 0.5f || CV(look_grain) > 0.f || CV(look_flicker) > 0.f || CV(look_weave) > 0.f || CV(look_gate_round) > 0.f;
}
static bool streakOn() { return CV(lens_streak) > 0.f; }
static bool smearOn() { return CV(sensor_smear) > 0.f && CV(stage_sensor) > 0.5f; }

// once per frame: is this a recorded frame, and its weave and flicker
static void lookUpdate(float dt, double t) {
  LookState& L = LOOK;
  float fps = CV(look_fps);
  if (fps > 0.5f) {
    L.acc += dt;
    double fd = 1.0 / fps;
    L.newFrame = L.acc >= fd || !L.holdOk;
    if (L.newFrame) L.acc = L.acc >= fd ? fmod(L.acc, fd) : 0.0;
  } else { L.newFrame = true; L.acc = 0; }
  if (!L.newFrame) return;
  L.seed++;
  auto rnd = [&](u32 k) { u32 s = L.seed * 747796405u + k * 2891336453u; s ^= s >> 16; s *= 0x7feb352du; s ^= s >> 15; return (s & 0xFFFFFF) / 16777216.f; };
  float wv = CV(look_weave);
  // the frame's position in the gate: mostly a slow drift (the claw and the pressure plate), plus a jitter per frame
  L.weave[0] = wv * (0.6f * rigWobble(t, 1.7f, 2.9f, 4.3f, 0.2f) + 0.4f * (rnd(1) * 2.f - 1.f)) * 0.35f;
  L.weave[1] = wv * (0.6f * rigWobble(t, 1.3f, 3.1f, 5.1f, 1.4f) + 0.4f * (rnd(2) * 2.f - 1.f));
  L.flicker = exp2f(CV(look_flicker) * (rnd(3) * 2.f - 1.f));
}

// the burned-in text for this frame
static void lookOsd(int style, std::string s[4]) {
  for (int i = 0; i < 4; i++) s[i].clear();
  SYSTEMTIME lt, ut; GetLocalTime(&lt); GetSystemTime(&ut);
  static const char* MON[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
  char b[64];
  int h12 = lt.wHour % 12 == 0 ? 12 : lt.wHour % 12;
  switch (style) {
  case 1:   // camcorder recording
    s[0] = "\x01 REC";
    s[1] = "SP";
    snprintf(b, sizeof b, "%s %2d %d", MON[(lt.wMonth + 11) % 12], lt.wDay, lt.wYear); s[2] = b;
    snprintf(b, sizeof b, "%2d:%02d:%02d %s", h12, lt.wMinute, lt.wSecond, lt.wHour < 12 ? "AM" : "PM"); s[3] = b;
    break;
  case 2:   // security camera
    snprintf(b, sizeof b, "CAM %02d", MOUNT.camNo); s[0] = b;
    snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d", lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond); s[1] = b;
    s[2] = "LAWN";
    break;
  case 3:   // body camera: UTC, a unit number
    s[0] = "BODY CAMERA";
    snprintf(b, sizeof b, "%04d-%02d-%02d T%02d:%02d:%02dZ", ut.wYear, ut.wMonth, ut.wDay, ut.wHour, ut.wMinute, ut.wSecond); s[1] = b;
    s[3] = "UNIT 4471";
    break;
  case 4:   // the date a compact camera prints into the corner
    snprintf(b, sizeof b, "'%02d %2d %2d", lt.wYear % 100, lt.wMonth, lt.wDay); s[3] = b;
    break;
  case 5: {  // a tape playing back, with its counter
    double c = tmax(0.0, timeSec - LOOK.tapeT0);
    int sec = (int)c;
    s[0] = "PLAY \x02";
    snprintf(b, sizeof b, "SP %d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60); s[3] = b;
    break;
  }
  default: break;
  }
  for (int i = 0; i < 4; i++) if (s[i].size() > 24) s[i].resize(24);
}

// UBO blocks opt[2][4], lk[6][4], osdL[4], osdS[8][4] (common.glsl). shutter: this frame's exposure time (s);
// fH: the frame's height in screen pixels (for the OSD's size), H the screen height.
static void lookUBO(float shutter, float W, float H, float opt[2][4], float lk[6][4], float osdL[4], float osdS[8][4]) {
  // flash: sunny 16 says the sun (3 scene units on a white card) is exposed right at ISO 100, f/16, 1/100 s; a flash
  // of guide number GN is exposed right at GN / 16 m at f/16. So its light per picture at d metres is the sun's
  // over 1/100 s x (GN / 16 / d)^2, and as a light shining for the whole shutter time it's that over the shutter.
  float gn = CV(flash_gn), fl = CV(flash) > 0.5f ? 3.f * 0.01f * gn * gn / 256.f / tmax(shutter, 1e-4f) : 0.f;
  float o[2][4] = {{CV(lens_anamorphic), CV(lens_streak), CV(lens_swirl), CV(lens_sweet)},
                   {CV(lens_sweet_blur) * H / 1080.f, smearOn() ? CV(sensor_smear) : 0.f, fl, CV(lens_sweet) > 0.f ? 1.f : 0.f}};
  memcpy(opt, o, sizeof o);
  float A = W / H, F = CV(look_aspect) > 0.f ? CV(look_aspect) : A;
  float fH = F < A ? H : W / F;
  float k1080 = H / 1080.f;
  int style = (int)CV(look_osd);
  float osdPx = (float)tmax(1, (int)lroundf(fH / (style == 2 || style == 3 ? 300.f : 230.f)));
  float snr = CV(look_snr);
  float sigma = snr > 0.f ? powf(10.f, -snr / 20.f) : 0.f;
  // dropouts: per second -> a chance per line per recorded frame (at ~30 frames a second)
  float lines = CV(look_lines) > 0.5f ? CV(look_lines) : fH;
  float drop = CV(look_dropouts) / 30.f / tmax(lines, 1.f);
  float l[6][4] = {{CV(look_format), CV(look_lines), CV(look_aspect), CV(look_interlace)},
                   {CV(look_luma_tvl), CV(look_chroma_tvl), CV(look_chroma_delay) * 0.01f, sigma},
                   {CV(look_tracking), drop, CV(look_grain), CV(look_grain_size) * k1080},
                   {LOOK.weave[0] * k1080, LOOK.weave[1] * k1080, LOOK.flicker, CV(look_gate_round)},
                   {CV(look_mono), CV(look_palette), CV(look_levels), CV(look_dither)},
                   {(float)style, (float)(LOOK.seed % 65536), CV(look_debug), osdPx}};
  memcpy(lk, l, sizeof l);
  std::string s[4];
  lookOsd(style, s);
  memset(osdS, 0, sizeof(float) * 32);
  float* f = &osdS[0][0];
  for (int i = 0; i < 4; i++) {
    osdL[i] = (float)s[i].size();
    for (size_t c = 0; c < s[i].size(); c++) {
      u32 v = (u32)(u8)s[i][c];
      float& slot = f[i * 8 + c / 3];
      slot = (float)((u32)slot | v << (8 * (c % 3)));
    }
  }
}

// ---- presets ---------------------------------------------------------------------------------------------------
struct Preset { int cat; const char* name; const char* set; };
static const char* PRESET_CAT[12] = {"SKATE", "POLICE POV", "SURVEILLANCE", "VINTAGE DIGITAL", "OLD VIDEO", "LANDSCAPE",
                                     "CINEMATIC", "VINTAGE FILM", "EXPERIMENTAL", "NIGHTLIFE", "DOCUMENTARY", "RETRO GAMING"};
static const char PRESET_KEY[12] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '='};
static const Preset PRESETS[] = {
  // 1 skate: a 3-CCD MiniDV camcorder with a fisheye adapter, filmed low from a board: the adapter's image circle
  //   leaves the 4:3 frame's corners black, DV is 4:1:1 intra-frame and interlaced
  {0, "VX1000 + DEATH LENS", "sensor_profile 3 sensor_cfa 0 sensor_smear 0.5 sensor_readout 0 lens_projection 1 fov 125 lens_max_angle 52 "
     "lens_ca 3 lens_vignette 0.5 lens_vignette_optical 0.4 lens_softness 1.5 lens_fstop 2.8 lens_wide_open 1.6 ae_meter 1 tm_curve 2 "
     "tm_knee 0.82 sharpen_amount 1.3 sharpen_halo 0.8 codec_quality 78 codec_chroma 3 codec_gop 1 codec_deblock 0 look_format 3 "
     "look_lines 480 look_aspect 1.333 look_interlace 1 look_luma_tvl 500 grade_contrast 1.08 grade_saturation 1.1 rig_mount 2 "
     "rig_mode 1 rig_shake 0.2 rig_step 1.4"},
  // 2 police POV: a chest-mounted body camera: wide fixed lens, small rolling-shutter sensor, auto everything, low
  //   bitrate, oversharpened, UTC timestamp, 30 fps
  {1, "BODY CAM", "sensor_profile 3 sensor_readout 28 lens_profile 3 fov 120 lens_ca 3.5 lens_softness 1.8 ae_min_shutter 30 "
     "ae_speed_up 0.4 ae_speed_down 0.2 awb_speed 0.6 tm_curve 2 tm_knee 0.75 sharpen_amount 1.6 sharpen_halo 0.9 codec_quality 48 "
     "codec_gop 60 codec_motion_cost 1.6 codec_deblock 0.8 grade_saturation 0.82 grade_contrast 1.08 look_fps 30 look_osd 3 rig_mount 1 "
     "rig_mode 3 rig_step 2.2 rig_shake 0.06"},
  // 3 surveillance: a 420 TVL analog security camera on a pole, watching you: barrel distortion, D1 4:3 interlaced,
  //   12 fps recorder, heavy compression, washed-out colour, camera name + clock
  {2, "CCTV", "sensor_profile 4 sensor_res 0.5 rig_mount 3 rig_mode 0 fov 92 lens_k1 0.16 lens_ca 2.5 lens_vignette 0.5 lens_softness 1.8 "
     "lens_fstop 1.6 lens_wide_open 1.4 ae_meter 1 tm_curve 2 sharpen_amount 0.9 codec_quality 32 codec_gop 50 codec_motion_cost 2.2 "
     "codec_deblock 0.6 look_format 2 look_lines 480 look_aspect 1.333 look_interlace 1 look_luma_tvl 420 look_chroma_tvl 70 look_snr 46 "
     "look_fps 12 look_mono 0.6 look_osd 2"},
  // 4 vintage digital: a 2000s CCD compact: small CCD (vertical smear from the sun), purple fringing, clipped
  //   highlights, punchy JPEG, 1024x768, the date in the corner; then a 1997 VGA camera
  {3, "CCD DIGICAM", "sensor_profile 2 sensor_smear 0.8 sensor_readout 0 sensor_base_iso 64 sensor_hot_ppm 120 fov 62 lens_k1 0.05 "
     "lens_ca 5 lens_vignette 0.45 lens_softness 1.2 lens_fstop 2.8 lens_wide_open 2.8 ae_meter 0 awb_strength 0.6 tm_curve 3 "
     "sharpen_amount 1.1 codec_quality 72 codec_chroma 1 codec_gop 1 grade_saturation 1.25 grade_contrast 1.1 look_format 1 "
     "look_lines 768 look_aspect 1.333 look_osd 4"},
  {3, "EARLY DIGITAL (VGA)", "sensor_profile 4 sensor_smear 1 sensor_readout 0 sensor_res 0.5 fov 58 lens_k1 0.07 lens_ca 7 "
     "lens_vignette 0.5 lens_softness 2.5 lens_fstop 2.8 lens_wide_open 2.8 tm_curve 3 sharpen_amount 1.2 codec_quality 45 "
     "codec_chroma 2 codec_gop 1 grade_saturation 1.1 look_format 1 look_lines 480 look_aspect 1.333"},
  // 5 old video: consumer tape. VHS: 240 TVL luma, ~30 TVL colour that lags, 42 dB, tracking + dropouts; Hi8 is
  //   sharper and cleaner; MiniDV is digital (DV compression, no tape noise)
  {4, "VHS", "sensor_profile 3 sensor_smear 0.3 sensor_readout 0 lens_ca 2 lens_softness 1 tm_curve 2 tm_knee 0.78 sharpen_amount 1 "
     "sharpen_halo 1.4 sharpen_radius 1.6 codec_quality 100 codec_chroma 0 codec_gop 1 codec_deblock 0 look_format 2 look_lines 480 "
     "look_aspect 1.333 look_interlace 1 look_luma_tvl 240 look_chroma_tvl 30 look_chroma_delay 0.35 look_snr 42 look_tracking 1 "
     "look_dropouts 2 look_osd 5 grade_saturation 0.85 grade_lift 0.02 grade_contrast 0.95"},
  {4, "HI8", "sensor_profile 3 sensor_smear 0.3 sensor_readout 0 lens_ca 1.8 lens_softness 0.9 tm_curve 2 tm_knee 0.8 sharpen_amount 1 "
     "sharpen_halo 1 sharpen_radius 1.3 codec_quality 100 codec_chroma 0 codec_gop 1 codec_deblock 0 look_format 2 look_lines 480 "
     "look_aspect 1.333 look_interlace 1 look_luma_tvl 400 look_chroma_tvl 45 look_chroma_delay 0.15 look_snr 45 look_tracking 0.35 "
     "look_dropouts 0.6 look_osd 1 grade_saturation 0.95 grade_lift 0.012"},
  {4, "MINIDV", "sensor_profile 3 sensor_cfa 0 sensor_smear 0.4 sensor_readout 0 lens_ca 1.6 lens_softness 0.8 tm_curve 2 tm_knee 0.82 "
     "sharpen_amount 1.2 sharpen_halo 0.7 codec_quality 80 codec_chroma 3 codec_gop 1 codec_deblock 0 look_format 3 look_lines 480 "
     "look_aspect 1.333 look_interlace 1 look_luma_tvl 500 look_osd 1"},
  // 6 landscape: a 14 mm on full frame stopped down to f/11 on a tripod head; then a 400 mm, where distance
  //   flattens and the air's haze builds up
  {5, "ULTRA-WIDE", "sensor_profile 0 lens_focal 14 lens_k1 0.03 lens_k2 -0.01 lens_ca 1.2 lens_vignette 0.6 lens_vignette_optical 0.35 "
     "lens_softness 0.6 lens_fstop 11 lens_wide_open 2.8 ae_meter 0 ae_key 0.16 sharpen_amount 0.6 codec_quality 98 codec_gop 1 "
     "grade_vibrance 0.35 grade_contrast 1.06 rig_mode 4 rig_shake 0.01"},
  {5, "TELEPHOTO", "sensor_profile 0 lens_focal 400 lens_k1 -0.01 lens_ca 0.8 lens_vignette 0.3 lens_vignette_optical 0.2 lens_softness 0.4 "
     "lens_fstop 8 lens_wide_open 5.6 lens_dof_max 32 af_mode 2 sharpen_amount 0.6 codec_quality 98 codec_gop 1 grade_vibrance 0.2 "
     "rig_mode 4 rig_shake 0.03"},
  // 7 cinematic: Super 35 at 24 fps with a 180 degree shutter (1/48 s, ND to get there in daylight). Anamorphic:
  //   2x squeeze (oval bokeh, blue streaks), 2.39:1; spherical: 1.85:1
  {6, "ANAMORPHIC", "sensor_profile 1 lens_anamorphic 2 lens_streak 1 lens_focal 40 lens_sensor 44 lens_fstop 2.8 lens_wide_open 2.3 "
     "lens_k1 0.02 lens_ca 1.2 lens_vignette 0.5 lens_vignette_optical 0.5 lens_softness 0.8 ae_mode 2 sensor_shutter 48 lens_nd 6 "
     "tm_curve 1 bloom_strength 0.06 halation_strength 0.25 sharpen_amount 0.2 grade_shadow_hue 195 grade_shadow_amt 0.035 "
     "grade_highlight_hue 35 grade_highlight_amt 0.025 grade_contrast 1.05 grade_saturation 0.95 codec_quality 98 codec_gop 1 "
     "codec_bits 10 look_aspect 2.39 look_fps 24 rig_mode 4"},
  {6, "SPHERICAL", "sensor_profile 1 lens_focal 32 lens_fstop 2 lens_wide_open 1.4 lens_ca 0.8 lens_vignette 0.4 lens_vignette_optical 0.35 "
     "lens_softness 0.4 ae_mode 2 sensor_shutter 48 lens_nd 7 tm_curve 1 bloom_strength 0.05 halation_strength 0.15 sharpen_amount 0.2 "
     "grade_shadow_hue 200 grade_shadow_amt 0.025 grade_highlight_hue 38 grade_highlight_amt 0.02 grade_contrast 1.04 codec_quality 98 "
     "codec_gop 1 codec_bits 10 look_aspect 1.85 look_fps 24 rig_mode 4"},
  // 8 vintage film: 35 mm, 16 mm and Super 8 (smaller film: bigger grain, more weave, softer lenses, rounder gate)
  {7, "35MM", "sensor_profile 0 sensor_read_noise 0.5 sensor_adc_noise 1 ae_mode 2 sensor_shutter 48 lens_nd 7tm_curve 1 sharpen_amount 0 "
     "codec_quality 100 codec_chroma 0 codec_gop 1 bloom_strength 0.06 fov 60 lens_ca 1.2 lens_vignette 0.45 lens_softness 0.6 "
     "halation_strength 0.45 halation_threshold 1.2 look_format 4 look_aspect 1.375 look_fps 24 look_grain 0.025 look_grain_size 0.7 "
     "look_weave 0.6 look_flicker 0.02 grade_lift 0.025 grade_saturation 0.88 grade_temp 0.12 grade_highlight_hue 45 "
     "grade_highlight_amt 0.02 rig_mode 2"},
  {7, "16MM", "sensor_profile 0 sensor_read_noise 0.5 sensor_adc_noise 1 ae_mode 2 sensor_shutter 48 lens_nd 7tm_curve 1 sharpen_amount 0 "
     "codec_quality 100 codec_chroma 0 codec_gop 1 bloom_strength 0.06 fov 70 lens_ca 2 lens_vignette 0.55 lens_softness 1.2 "
     "halation_strength 0.6 halation_threshold 1 look_format 4 look_aspect 1.37 look_fps 24 look_grain 0.045 look_grain_size 1.2 "
     "look_weave 1.2 look_flicker 0.04 look_gate_round 0.02 grade_lift 0.035 grade_saturation 0.8 grade_temp 0.15 grade_contrast 1.08 "
     "rig_mode 1"},
  {7, "SUPER 8", "sensor_profile 0 sensor_read_noise 0.5 sensor_adc_noise 1 ae_mode 2 sensor_shutter 36 lens_nd 7tm_curve 1 sharpen_amount 0 "
     "codec_quality 100 codec_chroma 0 codec_gop 1 bloom_strength 0.07 fov 75 lens_ca 3 lens_vignette 0.7 lens_vignette_optical 0.5 "
     "lens_softness 2.5 halation_strength 0.8 halation_threshold 0.9 look_format 4 look_aspect 1.36 look_fps 18 look_grain 0.08 "
     "look_grain_size 2.2 look_weave 2.5 look_flicker 0.08 look_gate_round 0.07 grade_lift 0.05 grade_saturation 1.05 grade_temp 0.3 "
     "grade_contrast 1.12 grade_highlight_hue 40 grade_highlight_amt 0.05 rig_mode 1 rig_shake 0.18"},
  // 9 experimental: the little planet, a Lensbaby (sharp spot, everything round it blurred), a Petzval portrait
  //   lens (swirling bokeh, soft field)
  {8, "TINY PLANET", "lens_projection 5 fov 90 lens_ca 0.5 lens_vignette 0 lens_vignette_optical 0 lens_softness 0.3 lens_fstop 8 "
     "rig_mode 4 grade_vibrance 0.25"},
  {8, "LENSBABY", "fov 55 lens_sweet 0.25 lens_sweet_blur 18 lens_fstop 2.8 lens_ca 2.5 lens_vignette 0.5 lens_vignette_optical 0.4 "
     "grade_vibrance 0.15"},
  {8, "PETZVAL", "sensor_profile 0 lens_swirl 0.85 lens_focal 85 lens_fstop 2.2 lens_wide_open 2.2 lens_vignette 0.7 "
     "lens_vignette_optical 0.8 lens_softness 4 lens_ca 1.5 af_mode 2 grade_saturation 0.9 grade_contrast 1.05"},
  // 10 nightlife: a point-and-shoot's direct flash at night, the shutter dragged to 1/20 s (sharp flash-lit
  //   faces, light trails behind), clipped highlights, the date in the corner
  {9, "DIRECT FLASH", "sky_time 23 sensor_profile 2 flash 1 flash_gn 8 ae_mode 0 sensor_shutter 20 sensor_iso 200 lens_fstop 3.5 "
     "lens_wide_open 2.8 fov 72 lens_k1 0.04 lens_ca 2 lens_vignette 0.5 lens_softness 1 awb_mode 0 wb_temp 5600 tm_curve 3 "
     "sharpen_amount 0.9 codec_quality 82 codec_gop 1 grade_contrast 1.15 grade_saturation 1.15 look_osd 4 rig_mode 1 rig_shake 0.2"},
  // 11 documentary: handheld Super 35 at 25p, slow exposure + hybrid AF; then a shoulder-mounted 2/3" 3-CCD ENG
  //   broadcast camera (video knee, detail enhancement, interlaced)
  {10, "HANDHELD", "sensor_profile 1 lens_focal 24 lens_fstop 4 lens_wide_open 2.8 lens_ca 1 lens_vignette 0.4 lens_softness 0.5 "
     "ae_mode 2 sensor_shutter 50 lens_nd 5 ae_speed_up 1.6 ae_speed_down 1 af_mode 3 af_speed 2.5 sharpen_amount 0.4 codec_profile 1 "
     "look_fps 25 rig_mode 1 rig_shake 0.22 rig_rot_freq 6 grade_saturation 0.95"},
  {10, "ENG CAMERA", "sensor_profile 3 lens_sensor 9.6 sensor_cfa 0 sensor_smear 0.25 lens_focal 9 lens_k1 0.02 lens_ca 2.2 "
     "lens_vignette 0.35 lens_softness 0.8 lens_fstop 4 ae_meter 1 tm_curve 2 tm_knee 0.85 sharpen_amount 1.3 sharpen_radius 1.2 "
     "codec_profile 1 look_format 3 look_interlace 1 rig_mode 2"},
  // 12 retro gaming: the Game Boy Camera (128x112, 4 greens, dithered, edge enhanced), then a generic pixel
  //   camera (320x180, 6 levels per channel)
  {11, "GAME BOY CAMERA", "sensor_profile 4 sensor_res 0.25 sensor_cfa 0 fov 55 lens_ca 0 lens_vignette 0.35 lens_softness 1.5 "
     "sharpen_amount 2.2 sharpen_halo 1.5 tm_curve 3 grade_contrast 1.25 codec_quality 100 codec_chroma 0 codec_gop 1 look_format 1 "
     "look_lines 112 look_aspect 1.143 look_palette 1 look_dither 1 look_fps 12"},
  {11, "PIXEL CAMERA", "look_format 1 look_lines 180 look_palette 3 look_levels 6 look_dither 1 sharpen_amount 0.8 grade_saturation 1.2"},
};
static const int NPRESET = sizeof PRESETS / sizeof PRESETS[0];

static const char* PRESET_GROUPS[] = {"LENS", "SENSOR", "EXPOSURE", "FOCUS", "SHUTTER", "CAMERA", "RIG", "PROCESS", "CODEC", "GRADE", "LOOK"};
static int presetCur = -1;            // the preset in use (-1 = the default camera)
static float presetSavedTime = -2.f;  // sky_time before a preset that sets it (-2 = none saved)
static char presetToast[160] = "";
static double presetToastUntil = 0;

// every camera setting back to its default (the world and the UI settings are left alone)
static void presetResetCamera() {
  if (presetSavedTime > -1.5f) { cvSet(CV_sky_time, presetSavedTime); presetSavedTime = -2.f; }
  rigApplying = true;   // the rig's members reset with it, so the rig reads as its preset, not "custom"
  for (int i = 0; i < CV_COUNT; i++) {
    const char* g = CVDEF[i].group;
    bool cam = !strncmp(CVDEF[i].name, "stage_", 6) || i == CV_fov;
    for (const char* pg : PRESET_GROUPS) if (!strcmp(g, pg)) cam = true;
    if (cam && i != CV_camera_hud) cvSet(i, CVDEF[i].def);
  }
  rigApplying = false;
  cv[CV_rig_mode] = CVDEF[CV_rig_mode].def;
  rigApplyProfile((int)cv[CV_rig_mode]);
}
static int presetApplyString(const char* s) {   // "name value name value ..."; returns how many names weren't found
  int bad = 0;
  char name[64]; float v; int n = 0;
  while (sscanf(s, "%63s %f%n", name, &v, &n) == 2) {
    int id = cvFind(name);
    if (id < 0) { conPrint("preset: no cvar %s", name); bad++; }
    else {
      if (id == CV_sky_time && presetSavedTime < -1.5f) presetSavedTime = CV(sky_time);
      cvSet(id, v);
    }
    s += n;
  }
  return bad;
}
static void presetApply(int i) {
  presetResetCamera();
  presetCur = i;
  LOOK.holdOk = false; LOOK.tapeT0 = timeSec;
  if (i < 0) {
    snprintf(presetToast, sizeof presetToast, "DEFAULT CAMERA");
  } else {
    const Preset& p = PRESETS[i];
    presetApplyString(p.set);
    int nv = 0, k = 0;
    for (int j = 0; j < NPRESET; j++) if (PRESETS[j].cat == p.cat) { if (j == i) k = nv; nv++; }
    if (nv > 1) {
      int nx = i + 1 < NPRESET && PRESETS[i + 1].cat == p.cat ? i + 1 : i - k;
      snprintf(presetToast, sizeof presetToast, "%c  %s: %s   (%d/%d, %c AGAIN: %s)", PRESET_KEY[p.cat], PRESET_CAT[p.cat], p.name, k + 1, nv,
               PRESET_KEY[p.cat], PRESETS[nx].name);
    } else snprintf(presetToast, sizeof presetToast, "%c  %s: %s", PRESET_KEY[p.cat], PRESET_CAT[p.cat], p.name);
  }
  presetToastUntil = nowMs() + 3500;
}
// a category's key: its first variant, or the next one if a variant of it is already on
static void presetKey(int cat) {
  int first = -1;
  for (int j = 0; j < NPRESET; j++) if (PRESETS[j].cat == cat) { first = j; break; }
  if (first < 0) return;
  int i = first;
  if (presetCur >= 0 && PRESETS[presetCur].cat == cat)
    i = presetCur + 1 < NPRESET && PRESETS[presetCur + 1].cat == cat ? presetCur + 1 : first;
  presetApply(i);
}
static int presetCatFromKey(WPARAM vk) {
  for (int c = 0; c < 12; c++) {
    char k = PRESET_KEY[c];
    if ((k >= '0' && k <= '9' && vk == (WPARAM)k) || (k == '-' && vk == VK_OEM_MINUS) || (k == '=' && vk == VK_OEM_PLUS)) return c;
  }
  return -1;
}
// [ and ]: the rig presets (camrig.h), on top of whatever camera preset is on
static void rigPresetStep(int dir) {
  int n = NRIG, i = (int)CV(rig_mode);
  if (i >= n) i = dir > 0 ? 0 : n;   // from custom: to the ends
  i = ((i + dir) % n + n) % n;
  cvSet(CV_rig_mode, (float)i);
  snprintf(presetToast, sizeof presetToast, "RIG %d/%d: %s   ([ ] to change)", i, n - 1, rigName());
  for (char* p = presetToast; *p; p++) if (*p >= 'a' && *p <= 'z') *p -= 32;
  presetToastUntil = nowMs() + 2500;
}
static const char* presetName() { return presetCur >= 0 ? PRESETS[presetCur].name : "DEFAULT"; }
// console: "presets" lists them, "presets N" applies number N (0 = the default camera)
static void presetCommand(const char* arg) {
  if (arg && *arg) {
    int i = atoi(arg);
    if (i >= 0 && i <= NPRESET) { presetApply(i - 1); conPrint("%s", presetToast); return; }
  }
  conPrint("camera presets (keys 1-9, 0, -, =; the same key again: its next variant; Backspace: default):");
  for (int i = 0; i < NPRESET; i++)
    conPrint("  %2d  %c %-16s %s%s", i + 1, PRESET_KEY[PRESETS[i].cat], PRESET_CAT[PRESETS[i].cat], PRESETS[i].name, i == presetCur ? "   (on)" : "");
  conPrint("presets N applies one (0 = default camera). They reset every camera setting first, then set their own.");
}
