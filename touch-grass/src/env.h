// The environment the camera is in, and what it does to the camera. CPU side; GPU side is shaders/lens_sim.frag
// (the front element's surface, simulated), lens_dirt.frag (looking through it), vol_shafts.frag and
// volumetrics.frag (light scattered by the air between the camera and the scene).
//
// Weather: env_rain, env_humidity, env_air_temp, env_dust, env_haze, plus the wind settings. Rain makes it
// overcast (less sun), wetter (dew point) and hazier.
//
// The lens surface is a persistent RGBA16F map at lens_sim_res (two images, ping-ponged every frame):
//   R water: drops land at a rate from the rain falling through the lens's area *relative to the camera*
//     (look up or run into it: more drops; look down: none). Small drops stick; heavy ones run "down" the glass,
//     and down is world gravity projected onto the lens, so it follows the camera's pitch and roll. Water
//     evaporates by temperature and humidity and wipes off condensation and dust where it runs.
//   G film: what running water and dried drops leave behind (scatters a little)
//   B dust: specks land with a rate from airborne dust and wind; rain washes them off
//   A condensation: the lens has its own temperature, following the air with lens_thermal_tau. Below the dew
//     point (Magnus formula from air temperature and humidity) it fogs, edges first; above it, it clears.
//     "chill" makes the camera 15 C colder than the air, like bringing it out of air conditioning.
// Smudges (grease, fingerprints) are a fixed pattern on the glass scaled by lens_smudge.
// All of that sits on the front element, far out of focus: it shows as refraction (water), and as scattered
// light (veiling glare) that grows with how much is on the glass and how bright the scene around is.
//
// Volumetric scattering: a homogeneous medium of air + aerosol + rain + dust. Extinction from the weather;
// in-scattering of the sun with a Henyey-Greenstein phase function (forward scattering: haze glows around the
// sun) and of the sky (isotropic); transmittance exp(-sigma * distance) on the scene behind. Light shafts come from
// a screen-space march toward the sun over the sky mask (what blocks the sun from that part of the air).
#pragma once

struct EnvState {
  float lensT = 18.f;                // lens temperature, C
  bool lensTInit = false, wipe = true;
  float dewPoint = 10.f, condRate = 0.f, spawn = 0.f, evap = 0.f, dustRate = 0.f;
  float sigma = 0.f;                 // extinction, 1/m
  float sunScale = 1.f;              // cloud cover
  float sunUV[2] = {0.5f, 0.5f}, sunOn = 0.f;
  float grav[2] = {0, 1}, gravMag = 1;
  float flowAcc[2] = {0, 0}, flowStep[2] = {0, 0};   // drop flow in map texels: accumulated, and this frame's whole steps
  int parity = 0;
};
static EnvState ENV;
// Heavy drops move in whole map texels (lens_sim.frag), so the result doesn't depend on the frame rate.
static void envFlow(float dt, u32 mapW, u32 mapH) {
  EnvState& E = ENV;
  float sp = 0.25f * CV(lens_drop_flow) * E.gravMag;   // UV per second
  float g = tmax(sqrtf(E.grav[0] * E.grav[0] + E.grav[1] * E.grav[1]), 1e-5f);
  float d[2] = {E.grav[0] / g * sp * clampf(dt, 0.f, 0.1f) * mapW, E.grav[1] / g * sp * clampf(dt, 0.f, 0.1f) * mapH};
  for (int i = 0; i < 2; i++) {
    E.flowAcc[i] += d[i];
    float s = clampf(roundf(E.flowAcc[i]), -3.f, 3.f);
    E.flowStep[i] = s; E.flowAcc[i] = clampf(E.flowAcc[i] - s, -1.f, 1.f);
  }
}
static void envWipe() { ENV.wipe = true; }
static void envChill() { ENV.lensT = CV(env_air_temp) - 15.f; ENV.lensTInit = true; }

static float dewPointC(float T, float rh) {   // Magnus-Tetens
  float g = logf(clampf(rh, 0.01f, 1.f)) + 17.62f * T / (243.12f + T);
  return 243.12f * g / (17.62f - g);
}
// Per frame. fw/rt/up: the camera's axes; camV: its velocity (m/s); viewProj: this frame's (column major).
static void envUpdate(float dt, const float fw[3], const float rt[3], const float up[3], const float camV[3], const float* viewProj) {
  EnvState& E = ENV;
  dt = clampf(dt, 0.f, 0.1f);
  float rain = CV(env_rain), rh = clampf(CV(env_humidity) + rain * 0.35f, 0.f, 1.f), Ta = CV(env_air_temp);
  if (!E.lensTInit) { E.lensT = Ta; E.lensTInit = true; }
  E.lensT += (Ta - E.lensT) * (1.f - expf(-dt / CV(lens_thermal_tau)));
  E.dewPoint = dewPointC(Ta, rh);
  E.condRate = (E.dewPoint - E.lensT) * 0.08f;   // coverage per second per degree below the dew point (clears above)
  // rain flux through the lens: rain falls at ~7 m/s, pushed by the wind; what matters is its velocity relative
  // to the camera, against the lens's facing direction
  float wd = CV(wind_dir) * 3.14159265f / 180.f, ws = CV(wind_strength) * 3.f;
  float vr[3] = {sinf(wd) * ws - camV[0], -7.f - camV[1], cosf(wd) * ws - camV[2]};
  float flux = tmax(0.f, -(vr[0] * fw[0] + vr[1] * fw[1] + vr[2] * fw[2])) / 7.f;   // 1 = lens facing straight up
  E.spawn = clampf(rain * flux * 0.6f, 0.f, 1.f);
  // drying: faster when warm, dry and sunny
  float sunUp = clampf(sinf(CV(sun_pitch) * 3.14159265f / 180.f), 0.f, 1.f) * (1.f - rain);
  E.evap = 0.02f * (1.05f - rh) * expf((tmax(E.lensT, -10.f) - 20.f) / 18.f) * (1.f + sunUp);
  E.dustRate = CV(env_dust) * (0.3f + CV(wind_strength) * 0.7f) * (1.f - rain) * 0.000002f;   // per texel per second (~15 specks a minute by default)
  // the air: haze (aerosols swell with humidity), rain, dust; per metre
  E.sigma = CV(env_haze) * 1e-3f * (1.f + 3.f * rh * rh * rh) + rain * 2.5e-3f + CV(env_dust) * 3e-4f;
  E.sunScale = 1.f - 0.85f * rain;
  // gravity on the lens: world down projected onto the image plane (UV: y points down)
  E.grav[0] = -rt[1]; E.grav[1] = up[1];
  E.gravMag = sqrtf(E.grav[0] * E.grav[0] + E.grav[1] * E.grav[1]);
  // where the sun is on screen
  float sp = CV(sun_pitch) * 3.14159265f / 180.f, sy = CV(sun_yaw) * 3.14159265f / 180.f;
  float sd[3] = {cosf(sp) * sinf(sy), sinf(sp), cosf(sp) * cosf(sy)};
  float c[4];
  for (int r = 0; r < 4; r++) c[r] = viewProj[0 * 4 + r] * sd[0] + viewProj[1 * 4 + r] * sd[1] + viewProj[2 * 4 + r] * sd[2];   // direction: w = 0
  float facing = sd[0] * fw[0] + sd[1] * fw[1] + sd[2] * fw[2];
  if (c[3] > 1e-4f) { E.sunUV[0] = c[0] / c[3] * 0.5f + 0.5f; E.sunUV[1] = c[1] / c[3] * 0.5f + 0.5f; }
  float edge = tmax(fabsf(E.sunUV[0] - 0.5f), fabsf(E.sunUV[1] - 0.5f));
  E.sunOn = c[3] > 1e-4f ? clampf(facing * 2.f, 0.f, 1.f) * clampf(1.5f - edge * 1.6f, 0.f, 1.f) : 0.f;
}
static void envUBO(float dt, bool dirtOn, float o[6][4]) {
  const EnvState& E = ENV;
  float defocus = 1.5f + 3.f * CV(lens_wide_open) / tmax(CV(lens_fstop), 0.5f);   // stopping down sharpens the dirt
  float v[6][4] = {{CV(env_rain), CV(env_humidity), CV(env_dust), E.sigma},
                   {E.sunUV[0], E.sunUV[1], E.sunOn, 0.75f},
                   {E.flowStep[0], E.flowStep[1], dirtOn ? 1.f : 0.f, dt},
                   {E.spawn, E.evap, E.condRate, E.dustRate},
                   {CV(lens_smudge), CV(lens_refraction), defocus, E.wipe ? 1.f : 0.f},
                   {CV(vol_strength), CV(vol_shafts), CV(vol_sky_dist), CV(lens_dirt_debug)}};
  memcpy(o, v, sizeof v);
}
