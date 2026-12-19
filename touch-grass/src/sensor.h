// Digital image sensor (pipeline stage 8), CPU side. The GPU side is shaders/sensor_common.glsl, sensor.frag,
// demosaic.frag and sensor_view.frag.
//
// The image the lens formed (linear HDR, "scene units") lands on a grid of photosites. Each photosite:
//   photons -> electrons:  e = scene * K * QE(channel) * PRNU(pixel)          (K = electrons per scene unit)
//   + dark current:        thermal electrons, rate doubling every 6.3 C, times the shutter time; a few
//                          photosites (hot pixels) leak far more than the rest
//   shot noise:            the arrivals are a Poisson process, so the noise is sqrt(electrons), signal and dark
//                          alike (Gaussian approximation)
//   read noise:            upstream (before the ISO gain, in e-) + downstream / ADC (after it, so in electrons
//                          it shrinks as ISO rises: sqrt(read^2 + (adc / isoGain)^2)), plus row noise
//   fixed pattern:         PRNU (gain), DSNU (offset) and column offsets, the same every frame
//   full well + ADC:       clips at the full well, or earlier at high ISO when the ADC runs out; quantised to
//                          sensor_bits
// A Bayer RGGB filter means each photosite sees one colour; demosaicing (Malvar-He-Cutler) rebuilds RGB, which is
// what turns per-photosite noise into real colour noise. Blue and red catch fewer photons (lower QE), so they are
// noisier than green, and green has twice the photosites.
//
// ISO: the exposure triangle (camera.h) decides how much light arrives (shutter, aperture) and how much gain is
// applied (ISO). The same picture brightness at a higher ISO means proportionally fewer photons, so more shot
// noise, while downstream read noise matters less. Everything is temporal except the fixed pattern and the hot pixels'
// positions; sensor_freeze 1 stops the temporal part to show what is fixed.
#pragma once

static const float SENSOR_QE[3] = {0.45f, 0.60f, 0.40f};   // relative quantum efficiency through the R, G, B filters

struct SensorProfile {
  const char* name;
  float fwc, baseIso, read, adc, row, bits, prnu, dsnu, col, dark, hotPpm, hotRate, width, readout;
};
static const SensorProfile SENSOR_PROFILES[] = {
  //  name           FWC e-  base  read  adc   row   bits prnu%  dsnu  col  dark   hot   hot e-/s  width mm  readout ms
  {"full frame",     50000,  100,  1.5f, 8,    0.3f, 14,  0.5f,  0.5f, 0.2f, 0.5f, 20,   2000,     36,       8},
  {"APS-C",          25000,  100,  2.0f, 10,   0.4f, 14,  0.6f,  0.8f, 0.3f, 1,    40,   3000,     23.6f,    12},
  {"phone",          6000,   50,   1.6f, 3.5f, 0.5f, 12,  1.0f,  1.0f, 0.5f, 3,    80,   4000,     7.6f,     20},
  {"action cam",     5000,   100,  2.2f, 5,    0.8f, 12,  1.2f,  1.5f, 0.8f, 5,    150,  5000,     6.2f,     15},
  {"cheap webcam",   3500,   100,  4,    15,   2.5f, 10,  2.5f,  4,    3,    20,   600,  8000,     4.8f,     33},
};
static const int NSENSOR = sizeof SENSOR_PROFILES / sizeof SENSOR_PROFILES[0];   // sensor_profile NSENSOR = custom

static bool sensorApplying = false;
static void sensorApplyProfile(int i) {
  if (i < 0 || i >= NSENSOR) return;
  const SensorProfile& p = SENSOR_PROFILES[i];
  sensorApplying = true;
  cvSet(CV_sensor_fwc, p.fwc); cvSet(CV_sensor_base_iso, p.baseIso); cvSet(CV_sensor_read_noise, p.read);
  cvSet(CV_sensor_adc_noise, p.adc); cvSet(CV_sensor_row_noise, p.row); cvSet(CV_sensor_bits, p.bits);
  cvSet(CV_sensor_prnu, p.prnu); cvSet(CV_sensor_dsnu, p.dsnu); cvSet(CV_sensor_column_fpn, p.col);
  cvSet(CV_sensor_dark_current, p.dark); cvSet(CV_sensor_hot_ppm, p.hotPpm); cvSet(CV_sensor_hot_rate, p.hotRate);
  cvSet(CV_sensor_readout, p.readout);
  // the body's sensor size is the lens's image width too (crop factor); not a lens edit
  lensApplying = true; cvSet(CV_lens_sensor, p.width); lensApplying = false;
  sensorApplying = false;
}
static void sensorOnCvar(int id) {
  if (id == CV_sensor_profile) { sensorApplyProfile((int)cv[id]); return; }
  if (sensorApplying) return;
  static const int own[] = {CV_sensor_fwc, CV_sensor_base_iso, CV_sensor_read_noise, CV_sensor_adc_noise, CV_sensor_row_noise,
                            CV_sensor_bits, CV_sensor_prnu, CV_sensor_dsnu, CV_sensor_column_fpn, CV_sensor_dark_current,
                            CV_sensor_hot_ppm, CV_sensor_hot_rate, CV_sensor_readout};
  for (int o : own) if (o == id) cv[CV_sensor_profile] = (float)NSENSOR;
}
static const char* sensorProfileName() {
  int i = (int)CV(sensor_profile);
  return i < NSENSOR ? SENSOR_PROFILES[i].name : "custom";
}

struct SensorState {
  bool on, cfa;
  float K, clipE, dnPerE, isoGain;      // e- per scene unit (before QE), clip in e-, DN per e-, analog gain
  float readSigma, rowSigma, darkE, hotE;
  float prnu, dsnu, col, hotFrac;
  float freeze, debug, debugGain, res;
  float shutter, tempFactor, drStops, eGrey, snrGrey;   // readouts
};
// light: how much light the exposure lets in relative to the reference (1/4000 s at f/2, see camera.h); iso and
// shutter (s) come from the camera's exposure program (or the manual settings).
static SensorState sensorSetup(float light, float iso, float shutterS) {
  SensorState S = {};
  S.on = CV(stage_sensor) > 0.5f;
  S.cfa = CV(sensor_cfa) > 0.5f;
  S.isoGain = iso / CV(sensor_base_iso);
  float fwc = CV(sensor_fwc);
  float clipScene = powf(2.f, CV(sensor_headroom));   // scene value that fills the well at base ISO, reference light
  S.K = fwc / clipScene * light;
  S.clipE = fwc / tmax(S.isoGain, 1.f);                  // above base ISO the ADC clips before the well
  S.dnPerE = (powf(2.f, CV(sensor_bits)) - 1.f) / fwc * S.isoGain;
  float adcE = CV(sensor_adc_noise) / S.isoGain;
  S.readSigma = sqrtf(CV(sensor_read_noise) * CV(sensor_read_noise) + adcE * adcE);
  S.rowSigma = CV(sensor_row_noise);
  S.shutter = shutterS;
  S.tempFactor = powf(2.f, (CV(sensor_temp) - 25.f) / 6.3f);
  S.darkE = CV(sensor_dark_current) * S.shutter * S.tempFactor;
  S.hotE = CV(sensor_hot_rate) * S.shutter * S.tempFactor;
  S.prnu = CV(sensor_prnu) * 0.01f;
  S.dsnu = CV(sensor_dsnu);
  S.col = CV(sensor_column_fpn);
  S.hotFrac = CV(sensor_hot_ppm) * 1e-6f;
  S.freeze = CV(sensor_freeze);
  S.debug = CV(sensor_debug);
  S.debugGain = CV(sensor_debug_gain);
  S.res = CV(sensor_res);
  S.drStops = log2f(S.clipE / tmax(S.readSigma, 1e-3f));
  S.eGrey = 0.18f * S.K * SENSOR_QE[1];
  S.snrGrey = S.eGrey / sqrtf(S.eGrey + S.darkE + S.readSigma * S.readSigma);
  return S;
}
static void sensorUBO(const SensorState& S, float s[4][4]) {
  float v[4][4] = {{S.K, S.clipE, S.dnPerE, S.isoGain}, {S.readSigma, S.rowSigma, S.darkE, S.hotE},
                   {S.prnu, S.dsnu, S.col, S.hotFrac}, {S.cfa ? 1.f : 0.f, S.freeze, S.debug, S.debugGain}};
  memcpy(s, v, sizeof v);
}
