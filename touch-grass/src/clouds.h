// Clouds, weather over time, the sun's position, and how they light the scene. GPU side: shaders/clouds_common.glsl,
// cloud_shadow.frag, clouds.frag, cloud_resolve.frag, ibl_*.frag, volumetrics.frag.
//
//   noise         a tiling 64^3 RGBA8 texture made once at startup: R Perlin-Worley (billowy base shapes), G/B/A
//                 inverted Worley at 3 frequencies (erosion detail), as in Schneider's "Nubis" (HZD, 2015/2017)
//   cloud layer   a spherical shell (cloud_bottom..cloud_top above the ground, following the planet's curve).
//                 Density = base shape x height profile, cut by coverage (a regional coverage field varies it),
//                 eroded by detail. Extinction cloud_density per metre, single-scattering albedo ~1.
//   lighting      Beer-Lambert along a short cone march toward the sun; the sun's light at the cloud's altitude
//                 comes from the atmosphere's transmittance LUT (so clouds stay pink after the ground's sunset);
//                 dual-lobe Henyey-Greenstein phase (silver lining + back scatter); multiple scattering by
//                 Wrenninge's octave approximation; sky light from above and ground bounce from below
//   on screen     ray marched at cloud_res with a per-frame jittered start, then accumulated over frames with
//                 reprojection and a neighbourhood clamp (temporally stable, converges to the full-step result);
//                 aerial perspective fades distant clouds into the sky
//   shadows       a 256^2 map of sunlight through the cloud layer around the camera (snapped to its texels so it
//                 doesn't crawl), used by the sun on every surface, by the air's in-scattering, and by sky light
//   IBL           every frame the sky + clouds are captured into a 128x64 equirect map, prefiltered for GGX
//                 roughness (4 levels) and convolved to irradiance: the scene's sky light and reflections
//   weather       weather_dynamic: coverage drifts over time (smooth, deterministic), and drives rain, humidity
//                 and the wind at cloud height
//   sun           sky_time: the sun's position from the time of day, latitude and day of year
#pragma once

static const unsigned CLOUD_NOISE = 64, CLOUD_SHADOW = 256, IBL_W = 128, IBL_H = 64, IBL_LAYERS = 6;

// ---- the noise texture ----------------------------------------------------------------------------------------------
static u32 cnHash(int x, int y, int z, int s) {
  u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)z * 2147483647u + (u32)s * 144665u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
static float cnPerlin(float x, float y, float z, int period, int seed) {   // tiling gradient noise, -1..1
  int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
  float fx = x - ix, fy = y - iy, fz = z - iz;
  auto fade = [](float t) { return t * t * t * (t * (t * 6.f - 15.f) + 10.f); };
  auto grad = [&](int i, int j, int k, float dx, float dy, float dz) {
    u32 h = cnHash(((i % period) + period) % period, ((j % period) + period) % period, ((k % period) + period) % period, seed) & 15u;
    float u = h < 8 ? dx : dy, v = h < 4 ? dy : (h == 12 || h == 14) ? dx : dz;
    return ((h & 1) ? -u : u) + ((h & 2) ? -v : v);
  };
  float u = fade(fx), v = fade(fy), w = fade(fz);
  float r = 0;
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = (c >> 1) & 1, d = c >> 2;
    float g = grad(ix + a, iy + b, iz + d, fx - a, fy - b, fz - d);
    r += g * (a ? u : 1 - u) * (b ? v : 1 - v) * (d ? w : 1 - w);
  }
  return r;
}
static float cnWorley(float x, float y, float z, int period, int seed) {   // tiling cellular noise, 1 - F1, 0..1
  int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
  float best = 9;
  for (int k = -1; k <= 1; k++)
    for (int j = -1; j <= 1; j++)
      for (int i = -1; i <= 1; i++) {
        int cx = ix + i, cy = iy + j, cz = iz + k;
        u32 h = cnHash(((cx % period) + period) % period, ((cy % period) + period) % period, ((cz % period) + period) % period, seed);
        float px = cx + (h & 1023) / 1023.f, py = cy + ((h >> 10) & 1023) / 1023.f, pz = cz + ((h >> 20) & 1023) / 1023.f;
        float d = (px - x) * (px - x) + (py - y) * (py - y) + (pz - z) * (pz - z);
        best = tmin(best, d);
      }
  return clampf(1.f - sqrtf(best), 0.f, 1.f);
}
static std::vector<u8> cloudNoise() {
  const int N = CLOUD_NOISE;
  std::vector<u8> out((size_t)N * N * N * 4);
  for (int z = 0; z < N; z++)
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float p[3] = {(x + 0.5f) / N, (y + 0.5f) / N, (z + 0.5f) / N};
        float pf = 0, amp = 1, norm = 0;
        for (int o = 0; o < 3; o++) {
          int f = 4 << o;
          pf += cnPerlin(p[0] * f, p[1] * f, p[2] * f, f, 11 + o) * amp; norm += amp; amp *= 0.5f;
        }
        pf = clampf(pf / norm * 0.7f + 0.5f, 0.f, 1.f);
        float w[3];
        for (int o = 0; o < 3; o++) { int f = 4 << o; w[o] = cnWorley(p[0] * f, p[1] * f, p[2] * f, f, 31 + o); }
        float wf = w[0] * 0.625f + w[1] * 0.25f + w[2] * 0.125f;
        float pw = clampf((pf - (wf - 1.f)) / (2.f - wf), 0.f, 1.f);   // Perlin dilated by Worley: billows
        u8* t = &out[(((size_t)z * N + y) * N + x) * 4];
        t[0] = (u8)(pw * 255.f + 0.5f);
        for (int o = 0; o < 3; o++) {
          int f = 8 << o;
          t[1 + o] = (u8)(cnWorley(p[0] * f, p[1] * f, p[2] * f, f, 51 + o) * 255.f + 0.5f);
        }
      }
  return out;
}

// ---- weather and the sun over time -----------------------------------------------------------------------------------
struct CloudState {
  double windX = 0, windZ = 0;       // how far the cloud field has drifted (m)
  float coverage = 0.4f;             // this moment's coverage (cloud_coverage, or the weather's)
  double weatherT = 0;
  float shadowC[2] = {0, 0};         // the shadow map's centre (m), snapped to its texels
  float tauAvg = 0;                  // the layer's average optical depth toward the sun (readout)
  float sunVisCam = 1;               // the sun through the clouds at the camera (readout, approximate)
  int histParity = 0; bool histOk = false; u32 histW = 0, histH = 0;
};
static CloudState CLD;

static float cloudsWobble(double t, float a, float b, float c, float ph) {   // smooth 0..1 drift
  return (float)(0.5 + 0.25 * sin(t * a + ph) + 0.15 * sin(t * b + ph * 2.3) + 0.1 * sin(t * c + ph * 4.1));
}
static void solarPosition(float hours, float latDeg, float day, float& pitchDeg, float& yawDeg) {
  const float D2R = 3.14159265f / 180.f;
  float decl = 23.44f * D2R * sinf(2.f * 3.14159265f * (284.f + day) / 365.f);
  float H = 15.f * D2R * (hours - 12.f), lat = latDeg * D2R;
  float sAlt = sinf(lat) * sinf(decl) + cosf(lat) * cosf(decl) * cosf(H);
  float alt = asinf(clampf(sAlt, -1.f, 1.f));
  float az = atan2f(sinf(H), cosf(H) * sinf(lat) - tanf(decl) * cosf(lat)) + 3.14159265f;   // from north, toward east
  pitchDeg = alt / D2R; yawDeg = fmodf(az / D2R + 360.f, 360.f);
}
static void cloudsUpdate(float dt, const float eye[3]) {
  CloudState& C = CLD;
  dt = clampf(dt, 0.f, 0.1f);
  // time of day -> the sun
  if (CV(sky_time) >= 0.f) {
    float t = CV(sky_time);
    if (CV(sky_time_speed) > 0.f) { t = fmodf(t + dt / 60.f * CV(sky_time_speed), 24.f); cvSet(CV_sky_time, t); }
    float p, y;
    solarPosition(t, CV(sky_latitude), CV(sky_day), p, y);
    cvSet(CV_sun_pitch, clampf(p, -10.f, 90.f)); cvSet(CV_sun_yaw, y);
  }
  // dynamic weather: coverage wanders; heavy cover rains; humidity follows
  C.coverage = CV(cloud_coverage);
  if (CV(weather_dynamic) > 0.5f) {
    C.weatherT += dt * CV(weather_speed) * 0.01;   // weather_speed 1: a front every ~10 minutes
    float drift = cloudsWobble(C.weatherT, 1.0f, 2.7f, 6.1f, 0.4f) - 0.5f;
    C.coverage = clampf(CV(cloud_coverage) + drift * 1.1f, 0.f, 1.f);
    float rain = clampf((C.coverage - 0.72f) / 0.2f, 0.f, 1.f);
    cvSet(CV_env_rain, rain * rain * (3.f - 2.f * rain));
    cvSet(CV_env_humidity, clampf(0.4f + 0.55f * C.coverage, 0.05f, 1.f));
  }
  // the wind at cloud height (stronger than at the ground) carries the field
  float wd = CV(wind_dir) * 3.14159265f / 180.f, ws = CV(cloud_wind) * (0.5f + CV(wind_strength));
  C.windX += sin(wd) * ws * dt; C.windZ += cos(wd) * ws * dt;
  C.windX = fmod(C.windX, 3.0e5); C.windZ = fmod(C.windZ, 3.0e5);   // keep floats precise (the noise tiles anyway)
  float texel = CV(cloud_shadow_extent) / CLOUD_SHADOW;
  C.shadowC[0] = floorf(eye[0] / texel) * texel; C.shadowC[1] = floorf(eye[2] / texel) * texel;
  // the layer's average optical depth toward the sun, for the readout and the overcast light estimate
  float sunY = sinf(CV(sun_pitch) * 3.14159265f / 180.f);
  float thick = tmax(CV(cloud_top) - CV(cloud_bottom), 1.f);
  C.tauAvg = CV(clouds) > 0.5f ? C.coverage * C.coverage * 0.25f * CV(cloud_density) * thick / tmax(sunY, 0.05f) : 0.f;
  C.sunVisCam = expf(-C.tauAvg);
}
static bool cloudsOn() { return CV(clouds) > 0.5f && CV(sky_model) > 0.5f; }
static bool iblOn() { return CV(sky_ibl) > 0.5f && CV(sky_model) > 0.5f; }
// cld0-5 (common.glsl)
static void cloudsUBO(u32 frame, float o[6][4]) {
  const CloudState& C = CLD;
  float jit = fmodf(frame * 0.61803398875f, 1.f);
  float v[6][4] = {{C.coverage, CV(cloud_density), CV(cloud_bottom), CV(cloud_top)},
                   {(float)C.windX, (float)C.windZ, CV(cloud_detail), cloudsOn() ? 1.f : 0.f},
                   {C.shadowC[0], C.shadowC[1], CV(cloud_shadow_extent), CV(cloud_shadows)},
                   {CV(fog), CV(fog_height), CV(fog_phase_g), CV(cloud_history)},
                   {CV(cloud_steps), CV(cloud_light_steps), CV(cloud_max_dist) * 1000.f, CV(cloud_debug)},
                   {0.004654f * CV(sun_size), iblOn() ? 1.f : 0.f, CV(sky_reflect), jit}};
  memcpy(o, v, sizeof v);
}
