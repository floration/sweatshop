// Stages 10-12 on the CPU side: the camera's image processing (tone curve, bloom, halation, sharpening), the video
// encoder (codec profiles, I/P frame decisions, rate control) and the grade. GPU side: shaders/bloom_*.frag,
// dip.frag, tonemap.glsl, sharpen.frag, codec_*.frag, grade.frag.
//
// Stage 10 works on scene-referred light (after exposure): bloom and halation are light being scattered, so they
// happen before the tone curve. The curve (GT7 by default) then takes it to display-referred 0..1, and sharpening
// works on that, on luma in the gamma domain like a camera's processor does.
// Stage 11 is a block-transform video encoder + decoder: Y'CbCr, chroma subsampling, 8x8 DCT, JPEG-style
// quantisation, motion-compensated P frames against the last decoded frame, rate control that starves P frames when
// the camera moves fast, deblocking, bit depth. Its artefacts come out of that process, not out of an overlay.
// New codecs: another profile line, or another transform in shaders/codec_common.glsl.
#pragma once

struct CodecProfile { const char* name; float quality, chroma, gop, motion, bits, deblock; };
static const CodecProfile CODEC_PROFILES[] = {
  //  name                   quality chroma gop  motion bits deblock
  {"camera file",            92,     2,     30,  0.15f, 8,   0.5f},
  {"broadcast",              85,     1,     12,  0.3f,  10,  0.6f},
  {"streaming",              60,     2,     120, 1.0f,  8,   0.7f},
  {"phone video call",       42,     2,     90,  1.6f,  8,   0.8f},
  {"old webcam",             25,     2,     300, 2.5f,  8,   0.2f},
};
static const int NCODEC = sizeof CODEC_PROFILES / sizeof CODEC_PROFILES[0];   // codec_profile NCODEC = custom
static bool codecApplying = false;
static void codecApplyProfile(int i) {
  if (i < 0 || i >= NCODEC) return;
  const CodecProfile& p = CODEC_PROFILES[i];
  codecApplying = true;
  cvSet(CV_codec_quality, p.quality); cvSet(CV_codec_chroma, p.chroma); cvSet(CV_codec_gop, p.gop);
  cvSet(CV_codec_motion_cost, p.motion); cvSet(CV_codec_bits, p.bits); cvSet(CV_codec_deblock, p.deblock);
  codecApplying = false;
}
static void codecOnCvar(int id) {
  if (id == CV_codec_profile) { codecApplyProfile((int)cv[id]); return; }
  if (codecApplying) return;
  static const int own[] = {CV_codec_quality, CV_codec_chroma, CV_codec_gop, CV_codec_motion_cost, CV_codec_bits, CV_codec_deblock};
  for (int o : own) if (o == id) cv[CV_codec_profile] = (float)NCODEC;
}
static const char* codecProfileName() { int i = (int)CV(codec_profile); return i < NCODEC ? CODEC_PROFILES[i].name : "custom"; }
static const char* CHROMA_NAME[4] = {"4:4:4", "4:2:2", "4:2:0", "4:1:1"};

struct CodecState {
  u32 frame = 0;           // frames since the last keyframe
  bool key = true, histOk = false;
  float motion = 0;        // smoothed camera motion, rad/s
  float qScale = 1;        // quantiser scale this frame (x the JPEG tables)
  u32 lastRan = 0;
  int keyframes = 0;
};
static CodecState CODEC;

// JPEG quality -> table scale (IJG convention)
static float codecTableScale(float q) { q = clampf(q, 1.f, 100.f); return (q < 50.f ? 5000.f / q : 200.f - 2.f * q) / 100.f; }

// once per frame the codec runs: motion = how fast the picture moves (rad/s of camera turn + travel)
static void codecUpdate(float motion, float dt, u32 frameNo, bool histOk) {
  CodecState& C = CODEC;
  if (C.lastRan + 1 != frameNo) histOk = false;      // the codec was off last frame: nothing to predict from
  C.lastRan = frameNo;
  C.motion = camApproach(C.motion, motion, CV(codec_rate_speed), dt);
  C.frame++;
  C.key = !histOk || C.frame >= (u32)CV(codec_gop);
  if (C.key) { C.frame = 0; C.keyframes++; }
  C.histOk = histOk;
  float s = codecTableScale(CV(codec_quality));
  // keyframes get the bits; P frames get coarser the more the picture moves (fixed bitrate, more to describe)
  C.qScale = C.key ? s * 0.8f : s * (1.f + CV(codec_motion_cost) * C.motion);
  C.qScale = tmax(C.qScale, 0.01f);
}

// hue (degrees) -> an RGB offset with no luma, for split toning
static void hueOffset(float deg, float amt, float o[3]) {
  float h = deg / 60.f, c[3];
  for (int i = 0; i < 3; i++) {
    float k = fmodf((i == 0 ? 5.f : i == 1 ? 3.f : 1.f) + h, 6.f);   // HSV -> RGB, r g b
    c[i] = 1.f - clampf(tmin(k, 4.f - k), 0.f, 1.f);
  }
  float l = c[0] * 0.2126f + c[1] * 0.7152f + c[2] * 0.0722f;
  for (int i = 0; i < 3; i++) o[i] = (c[i] - l) * amt;
}

// UBO blocks: dip[5][4], codec[2][4], grade[5][4] (see common.glsl)
static void processUBO(float dip[5][4], float cod[2][4], float grd[5][4]) {
  float d[5][4] = {{CV(tm_curve), CV(tm_scene_nits) / 100.f, CV(tm_target_nits) / 100.f, CV(tm_knee)},
                   {CV(tm_gt7_alpha), CV(tm_gt7_gray), CV(tm_gt7_linear), CV(tm_gt7_toe)},
                   {CV(bloom_strength), CV(halation_strength), CV(halation_threshold), CV(tm_highlight_desat)},
                   {CV(sharpen_amount), CV(sharpen_radius), CV(sharpen_coring), CV(sharpen_halo)},
                   {CV(dip_debug), CV(bloom_levels), 0, 0}};
  memcpy(dip, d, sizeof d);
  float c[2][4] = {{CODEC.qScale, CV(codec_chroma), CODEC.key ? 1.f : 0.f, CV(codec_bits)},
                   {CODEC.histOk ? 1.f : 0.f, CV(codec_deblock), CV(codec_debug), 0}};
  memcpy(cod, c, sizeof c);
  // grade: warm/cool and tint as luma-neutral gains, split toning as offsets
  float t = CV(grade_temp) * 0.25f, ti = CV(grade_tint) * 0.15f;
  float gn[3] = {1.f + t, 1.f - ti, 1.f - t};
  float l = gn[0] * 0.2126f + gn[1] * 0.7152f + gn[2] * 0.0722f;
  float sh[3], hi[3];
  hueOffset(CV(grade_shadow_hue), CV(grade_shadow_amt), sh);
  hueOffset(CV(grade_highlight_hue), CV(grade_highlight_amt), hi);
  float g[5][4] = {{CV(grade_contrast), CV(grade_saturation), CV(grade_vibrance), CV(grade_dither)},
                   {CV(grade_lift), CV(grade_gamma), CV(grade_gain), 0},
                   {sh[0], sh[1], sh[2], 0},
                   {hi[0], hi[1], hi[2], 0},
                   {gn[0] / l, gn[1] / l, gn[2] / l, 0}};
  memcpy(grd, g, sizeof g);
}
static bool bloomOn() { return CV(bloom_strength) > 0.f || CV(halation_strength) > 0.f || CV(dip_debug) == 1.f || CV(dip_debug) == 2.f; }
static bool sharpenOn() { return CV(sharpen_amount) > 0.f || CV(dip_debug) == 4.f; }
