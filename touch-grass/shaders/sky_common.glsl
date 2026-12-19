// The physical atmosphere (src/sky.h): a planet with a spherical shell of air, units km.
//   Rayleigh   air molecules: scattering ~ 1/lambda^4 (blue sky, red sunsets), density exp(-h / 8 km), no absorption,
//              phase 3/(16pi) (1 + cos^2)
//   Mie        aerosols (dust, water droplets, pollution): grey, strongly forward (the bright glow around the sun,
//              the white horizon), density exp(-h / 1.2 km), absorbs ~10%, Cornette-Shanks phase with g
//   ozone      absorbs orange/red light in a layer around 25 km: it's what keeps the twilight sky blue
// Coefficients are the measured Earth values used by Bruneton 2017 / Hillaire 2020 ("A Scalable and Production
// Ready Sky and Atmosphere Rendering Technique"), scaled by the sky_* cvars. Precomputed into small tables:
//   transmittance LUT (256x64)  light lost between a point at height r and the top of the atmosphere along mu
//   multiple scattering (32x32) light scattered more than once, for a sun angle and height (Hillaire's
//                               isotropic approximation: second order / (1 - transfer), the infinite series)
//   sky view (192x108)          the sky seen from the camera per direction, every frame (sky_view.frag)
//   ambient (2x1)               cosine-weighted sky light for upward and downward normals (sky_ambient.frag)
// UBO: sky0 = model, sun illuminance (top of atmosphere), mie g, ambient scale
//      sky1 = rayleigh, mie, ozone scale, ground albedo;   sky2 = altitude km, multiple scattering, disc, debug
//      sky4 = planet radius km, atmosphere thickness km, Rayleigh scale height km, Mie scale height km
//      sky5 = ozone layer centre km, ozone layer half width km, Mie absorption fraction, night sky glow
const float PI = 3.14159265;
#define R_BOT (u.sky4.x)
#define R_TOP (u.sky4.x + u.sky4.y)
const vec3 RAY_S = vec3(5.802, 13.558, 33.1) * 1e-3;
const float MIE_EXT = 4.44e-3;   // Mie extinction at sea level; split into scattering and absorption by sky5.z (Earth ~0.1)
const vec3 OZONE_A = vec3(0.650, 1.881, 0.085) * 1e-3;

struct Medium { vec3 scatR; float scatM; vec3 ext; };
Medium mediumAt(float r) {
  float h = max(r - R_BOT, 0.0);
  Medium m;
  float dR = exp(-h / u.sky4.z) * u.sky1.x, dM = exp(-h / u.sky4.w) * u.sky1.y;
  float dO = max(0.0, 1.0 - abs(h - u.sky5.x) / u.sky5.y) * u.sky1.z;
  m.scatR = RAY_S * dR;
  m.scatM = MIE_EXT * (1.0 - u.sky5.z) * dM;
  m.ext = m.scatR + vec3(MIE_EXT * dM) + OZONE_A * dO;
  return m;
}
float phaseRayleigh(float c) { return 3.0 / (16.0 * PI) * (1.0 + c * c); }
float phaseMie(float c, float g) {   // Cornette-Shanks
  float g2 = g * g;
  return 3.0 / (8.0 * PI) * (1.0 - g2) * (1.0 + c * c) / ((2.0 + g2) * pow(max(1.0 + g2 - 2.0 * g * c, 1e-4), 1.5));
}
// distance along the ray to a sphere of radius R (from inside or outside), -1 if missed
float raySphere(float r, float mu, float R) {
  float b = r * mu, c = r * r - R * R, d = b * b - c;
  if (d < 0.0) return -1.0;
  float s = sqrt(d), t0 = -b - s, t1 = -b + s;
  return t0 >= 0.0 ? t0 : t1 >= 0.0 ? t1 : -1.0;
}
// transmittance LUT parametrisation (Bruneton): uv <-> (r, mu), more resolution near the horizon
vec2 transUV(float r, float mu) {
  float H = sqrt(R_TOP * R_TOP - R_BOT * R_BOT), rho = sqrt(max(r * r - R_BOT * R_BOT, 0.0));
  float disc = r * r * (mu * mu - 1.0) + R_TOP * R_TOP;
  float d = max(0.0, -r * mu + sqrt(max(disc, 0.0)));
  float dMin = R_TOP - r, dMax = rho + H;
  return vec2((d - dMin) / max(dMax - dMin, 1e-4), rho / H);
}
void transFromUV(vec2 uv, out float r, out float mu) {
  float H = sqrt(R_TOP * R_TOP - R_BOT * R_BOT), rho = H * uv.y;
  r = sqrt(rho * rho + R_BOT * R_BOT);
  float dMin = R_TOP - r, dMax = rho + H, d = dMin + uv.x * (dMax - dMin);
  mu = d == 0.0 ? 1.0 : clamp((H * H - rho * rho - d * d) / (2.0 * r * d), -1.0, 1.0);
}
// light reaching height r from the sun at cos(zenith) mu: the table, and the planet's shadow
vec3 sunTransmittance(float r, float mu) {
  if (raySphere(r, mu, R_BOT) > 0.0) return vec3(0.0);
  return texture(skyTransLUT, transUV(r, mu)).rgb;
}
