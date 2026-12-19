// The sky: a procedural physical atmosphere (Rayleigh + Mie scattering, ozone absorption, multiple scattering),
// after Hillaire 2020, "A Scalable and Production Ready Sky and Atmosphere Rendering Technique". GPU side:
// shaders/sky_common.glsl and the sky_*.frag passes; this file is the CPU half:
//   - which tables need rebuilding: transmittance + multiple scattering only when the atmosphere's settings
//     change (density scales, ground albedo, the weather's aerosols), the sky view + sky light every frame
//     (they follow the sun), all at fixed low resolution (~0.05 ms together)
//   - the sun's colour at the camera: the same transmittance integral along the sun's direction on the CPU, so
//     direct light reddens at sunset and goes out when the planet shadows it
//   - the UBO block and the "sky" readout
// The weather feeds in: humidity swells the aerosols and rain thickens them (more Mie: a whiter, hazier sky).
#pragma once

static const unsigned SKY_TRANS_W = 256, SKY_TRANS_H = 64, SKY_MS_W = 32, SKY_VIEW_W = 192, SKY_VIEW_H = 108;
static const int SKY_KEYS = 13;
struct SkyState {
  float key[SKY_KEYS] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};   // the settings the static tables were built with
  bool rebuild = true;
  float sunT[3] = {1, 1, 1};                 // transmittance from the top of the atmosphere to the camera, toward the sun
  float mieScale = 1;
};
static SkyState SKY;

static float skyMieScale() {   // the column's aerosols: the sky_mie setting, swollen by humidity, thickened by rain
  return CV(sky_mie) * (0.5f + CV(env_humidity) * 0.9f) * (1.f + 3.f * CV(env_rain));
}
// Same model as sky_common.glsl (km).
static void skySunTransmittance(float sunY, float out[3]) {
  const float RB = CV(sky_planet_radius), RT = RB + CV(sky_thickness);
  const float RS[3] = {5.802e-3f, 13.558e-3f, 33.1e-3f}, OZ[3] = {0.650e-3f, 1.881e-3f, 0.085e-3f};
  const float MEXT = 4.44e-3f;
  float r = RB + tmax(CV(sky_altitude), 0.f) + 0.002f, mu = sunY;
  float b = r * mu, dG = b * b - (r * r - RB * RB);
  if (dG >= 0.f && -b - sqrtf(dG) > 0.f) { out[0] = out[1] = out[2] = 0.f; return; }   // below the horizon
  float dT = b * b - (r * r - RT * RT);
  float len = -b + sqrtf(tmax(dT, 0.f));
  const int N = 64;
  float dt = len / N, od[3] = {0, 0, 0};
  for (int i = 0; i < N; i++) {
    float t = (i + 0.5f) * dt;
    float h = sqrtf(r * r + t * t + 2.f * r * mu * t) - RB;
    float dR = expf(-h / CV(sky_rayleigh_height)) * CV(sky_rayleigh), dM = expf(-h / CV(sky_mie_height)) * SKY.mieScale;
    float dO = tmax(0.f, 1.f - fabsf(h - CV(sky_ozone_height)) / CV(sky_ozone_width)) * CV(sky_ozone);
    for (int c = 0; c < 3; c++) od[c] += (RS[c] * dR + MEXT * dM + OZ[c] * dO) * dt;
  }
  for (int c = 0; c < 3; c++) out[c] = expf(-od[c]);
}
static void skyUpdate(float sunY) {
  SkyState& S = SKY;
  S.mieScale = skyMieScale();
  float k[SKY_KEYS] = {CV(sky_rayleigh), S.mieScale, CV(sky_ozone), CV(sky_ground_albedo), CV(sky_model), 0,
                       CV(sky_planet_radius), CV(sky_thickness), CV(sky_rayleigh_height), CV(sky_mie_height),
                       CV(sky_ozone_height), CV(sky_ozone_width), CV(sky_mie_absorb)};
  // (0.5% steps: the weather nudges the aerosols every frame; rebuilding for less would gain nothing visible)
  for (int i = 0; i < SKY_KEYS; i++) if (fabsf(k[i] - S.key[i]) > 5e-3f * tmax(1.f, fabsf(k[i]))) S.rebuild = true;
  if (S.rebuild) memcpy(S.key, k, sizeof k);
  skySunTransmittance(sunY, S.sunT);
}
static bool skyOn() { return CV(sky_model) > 0.5f; }
// sky4-6 (common.glsl): the planet, the layers, the night
static void skyUBO2(float o[3][4]) {
  float v[3][4] = {{CV(sky_planet_radius), CV(sky_thickness), CV(sky_rayleigh_height), CV(sky_mie_height)},
                   {CV(sky_ozone_height), CV(sky_ozone_width), CV(sky_mie_absorb), CV(sky_night)},
                   {CV(sky_limb), CV(sky_stars), CV(sky_star_twinkle), 0.f}};
  memcpy(o, v, sizeof v);
}
// sky0-3 (common.glsl)
static void skyUBO(float o[4][4]) {
  float skyIllum = CV(sun_intensity) * (1.f - 0.6f * CV(env_rain));   // the cloud deck still glows when it rains
  float v[4][4] = {{skyOn() ? 1.f : 0.f, skyIllum, CV(sky_mie_g), CV(sky_ambient)},
                   {CV(sky_rayleigh), SKY.mieScale, CV(sky_ozone), CV(sky_ground_albedo)},
                   {CV(sky_altitude), CV(sky_multiscatter), CV(sky_sun_disc), CV(sky_debug)},
                   {SKY.sunT[0], SKY.sunT[1], SKY.sunT[2], CV(sky_sun_clamp)}};
  memcpy(o, v, sizeof v);
}
