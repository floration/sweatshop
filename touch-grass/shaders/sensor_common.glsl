// Stage 8 photosite model, shared by sensor.frag and sensor_view.frag. The physics and units are in src/sensor.h.
// All randomness is a hash of the photosite's integer position: the fixed pattern (PRNU, DSNU, columns, which
// photosites are hot) never changes; the temporal part also hashes the frame number. Nothing is a texture
// overlay: every noise term is a number of electrons that follows from the signal, the ISO and the settings.
const vec3 SENSOR_QE = vec3(0.45, 0.60, 0.40);   // matches SENSOR_QE in sensor.h

uvec3 pcg3d(uvec3 v) {
  v = v * 1664525u + 1013904223u;
  v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
  v ^= v >> 16u;
  v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
  return v;
}
vec3 rand3(uvec3 v) { return vec3(pcg3d(v)) * (1.0 / 4294967296.0); }
vec2 gauss2(vec2 r) {   // two independent standard normals (Box-Muller)
  float m = sqrt(-2.0 * log(max(r.x, 1e-9)));
  return m * vec2(cos(6.2831853 * r.y), sin(6.2831853 * r.y));
}
uint sensorFrame() { return u.sens3.y > 0.5 ? 0u : uint(u.camFwd.w); }

int bayerChannel(ivec2 p) {   // RGGB
  return (p.y & 1) == 0 ? ((p.x & 1) == 0 ? 0 : 1) : ((p.x & 1) == 0 ? 1 : 2);
}

struct SiteFixed { float gain; float offsetE; float darkE; bool hot; };
// The fixed-pattern part of photosite p, channel c (the same every frame).
SiteFixed siteFixed(ivec2 p, int c) {
  SiteFixed f;
  uvec2 up = uvec2(p + 32768);
  vec3 a = rand3(uvec3(up, uint(c) * 0x9E37u + 17u));
  vec3 b = rand3(uvec3(up.yx, uint(c) * 0x85EBu + 0xC2B2u));
  vec2 g = gauss2(a.xy);
  f.gain = 1.0 + u.sens2.x * g.x;                                       // PRNU
  float colG = gauss2(rand3(uvec3(up.x, 0x5bd1u, uint(c))).xy).x;      // one value per column
  f.offsetE = u.sens2.y * g.y + u.sens2.z * colG;                      // DSNU + column FPN
  f.hot = b.x < u.sens2.w;
  // hot pixels leak at an exponentially distributed multiple of the typical hot rate
  f.darkE = u.sens1.z + (f.hot ? u.sens1.w * -log(max(b.y, 1e-6)) : 0.0);
  return f;
}

// One photosite: scene value s (linear, scene units) on channel c -> what the camera records, in scene units.
float photosite(float s, int c, ivec2 p) {
  SiteFixed f = siteFixed(p, c);
  float K = u.sens0.x * SENSOR_QE[c];
  float mean = max(s, 0.0) * K * f.gain + f.darkE;              // signal + dark electrons
  uint fr = sensorFrame();
  uvec2 up = uvec2(p + 32768);
  vec2 t = gauss2(rand3(uvec3(up, fr * 4u + uint(c))).xy);
  float rowN = gauss2(rand3(uvec3(0x2545u, up.y, fr * 4u + 3u)).xy).x * u.sens1.y;
  float sigma = sqrt(mean + u.sens1.x * u.sens1.x);             // shot (signal + dark) and read noise
  float e = mean + t.x * sigma + rowN + f.offsetE;
  e = min(e, u.sens0.y);                                        // full well / ADC full scale
  e = floor(e * u.sens0.z + 0.5) / u.sens0.z;                   // ADC quantisation
  return e / K;                                                 // back to scene units (black level subtracted)
}
// Expected signal-to-noise ratio of a photosite (no fixed pattern), for the SNR view.
float photositeSNR(float s, int c) {
  float e = max(s, 0.0) * u.sens0.x * SENSOR_QE[c];
  float n = sqrt(e + u.sens1.z + u.sens1.x * u.sens1.x + u.sens1.y * u.sens1.y + 1.0 / (12.0 * u.sens0.z * u.sens0.z));
  return min(e, u.sens0.y) / n;
}
