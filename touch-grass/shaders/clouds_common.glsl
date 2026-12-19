// The cloud layer (src/clouds.h), shared by the cloud shadow map, the on-screen ray march and the sky capture.
// Needs common.glsl + sky_common.glsl. Units: metres, world space (y up, ground at 0). The layer is a spherical
// shell around the planet's centre below the camera, so it curves down to the horizon.
float remap(float v, float l0, float h0, float l1, float h1) { return l1 + (v - l0) * (h1 - l1) / (h0 - l0); }
float cloudAltM() { return max(u.sky2.x, 0.0) * 1000.0; }
vec3 planetC() { return vec3(u.camPos.x, -(R_BOT * 1000.0 + cloudAltM()), u.camPos.z); }
float heightAt(vec3 p) { return length(p - planetC()) - (R_BOT * 1000.0 + cloudAltM()); }   // above the ground

// density 0..1 at p; cheap = no detail erosion (shadows, lighting rays, the sky capture)
float cloudDensity(vec3 p, bool cheap) {
  float h = heightAt(p), b = u.cld0.z, t = u.cld0.w;
  float hf = (h - b) / max(t - b, 1.0);
  if (hf <= 0.0 || hf >= 1.0) return 0.0;
  vec3 q = p + vec3(u.cld1.x, 0.0, u.cld1.y);
  // coverage: the setting, varied regionally by a slow field (cells ~16 km)
  float field = texture(cloudNoise, vec3(q.xz / 16000.0, 0.37)).r;
  float cov = clamp(u.cld0.x + (field - 0.5) * 0.7, 0.0, 1.0);
  if (cov <= 0.001) return 0.0;
  // height profile: flat bases, rounded tops; heavier cover builds taller clouds
  float top = mix(0.45, 1.0, cov);
  float prof = smoothstep(0.0, 0.07, hf) * (1.0 - smoothstep(top * 0.55, top, hf));
  vec4 n = texture(cloudNoise, q / 3600.0);
  float wf = n.g * 0.625 + n.b * 0.25 + n.a * 0.125;
  float base = clamp(remap(n.r, wf - 1.0, 1.0, 0.0, 1.0), 0.0, 1.0) * prof;
  base = clamp(remap(base, 1.0 - cov, 1.0, 0.0, 1.0), 0.0, 1.0) * cov;
  if (cheap || base <= 0.0 || u.cld1.z <= 0.0) return base;
  // erosion: wispy at the base, billowy higher up; the detail drifts a little faster than the shapes
  vec3 dq = q / 700.0 + vec3(0.0, -u.camPos.w * 0.004, u.camPos.w * 0.002);
  vec3 dn = texture(cloudNoise, dq).gba;
  float df = dn.x * 0.625 + dn.y * 0.25 + dn.z * 0.125;
  float dm = mix(df, 1.0 - df, clamp(hf * 4.0, 0.0, 1.0));
  return clamp(remap(base, dm * 0.35 * u.cld1.z, 1.0, 0.0, 1.0), 0.0, 1.0);
}
// distances along a ray (from o, unit d) where it is inside the cloud shell, within maxD; false if never
bool cloudSpan(vec3 o, vec3 d, float maxD, out float t0, out float t1) {
  vec3 c = planetC();
  float Rg = R_BOT * 1000.0 + cloudAltM();
  vec3 oc = o - c;
  float r = length(oc), mu = dot(oc / r, d);
  float rb = Rg + u.cld0.z, rt = Rg + u.cld0.w;
  float b = r * mu;
  float dB = b * b - (r * r - rb * rb), dT = b * b - (r * r - rt * rt), dG = b * b - (r * r - Rg * Rg);
  if (r < rb) {                                  // below the clouds: from the base up to the tops
    if (dG > 0.0 && -b - sqrt(dG) > 0.0) return false;   // the ray hits the ground first
    t0 = -b + sqrt(max(dB, 0.0)); t1 = -b + sqrt(max(dT, 0.0));
  } else if (r < rt) {                           // inside the layer
    t0 = 0.0;
    float tb = (dB > 0.0 && -b - sqrt(dB) > 0.0) ? -b - sqrt(dB) : 1e30;
    t1 = min(-b + sqrt(max(dT, 0.0)), tb);
  } else {                                       // above: from the tops down to the base (or out again)
    if (dT <= 0.0 || -b - sqrt(dT) < 0.0) return false;
    t0 = -b - sqrt(dT);
    t1 = (dB > 0.0 && -b - sqrt(dB) > 0.0) ? -b - sqrt(dB) : -b + sqrt(dT);
  }
  if (t0 > maxD) return false;
  t1 = min(t1, maxD);
  return t1 > t0;
}
float hgPhase(float c, float g) { float g2 = g * g; return (1.0 - g2) / (12.566371 * pow(max(1.0 + g2 - 2.0 * g * c, 1e-4), 1.5)); }
// optical depth toward the sun from p (cone march, steps growing outward)
float cloudSunDepth(vec3 p, vec3 L, int n) {
  float tau = 0.0, t = 0.0, st = (u.cld0.w - u.cld0.z) / float(n) * 0.35;
  for (int i = 0; i < n; i++) {
    float dt = st * (1.0 + float(i) * 0.6);
    t += dt * 0.5;
    tau += cloudDensity(p + L * t, true) * dt;
    t += dt * 0.5;
  }
  return tau * u.cld0.y;
}
// The march: returns in-scattered light (rgb, per unit sun irradiance already applied) and transmittance (a).
// jitter offsets the first sample (0..1 of a step); avgT receives the transmittance-weighted mean distance.
vec4 marchClouds(vec3 o, vec3 d, int steps, int lsteps, float jitter, bool cheap, out float avgT) {
  avgT = 0.0;
  float t0, t1;
  if (u.cld1.w < 0.5 || !cloudSpan(o, d, u.cld4.z, t0, t1)) return vec4(0.0, 0.0, 0.0, 1.0);
  float dt = (t1 - t0) / float(steps);
  vec3 L = u.sunDir.xyz;
  float c = dot(d, L);
  // dual-lobe phase: forward silver lining + some back scatter; octaves for multiple scattering (Wrenninge)
  float ph[3];
  for (int k = 0; k < 3; k++) { float s = pow(0.5, float(k)); ph[k] = mix(hgPhase(c, 0.8 * s), hgPhase(c, -0.25 * s), 0.25); }
  vec3 E = vec3(u.sunDir.w);                         // the sun at the top of the atmosphere
  vec3 ambUp = skyAmbient(1.0), ambDn = skyAmbient(-1.0);
  vec3 Ls = vec3(0.0);
  float T = 1.0, wsum = 0.0;
  for (int i = 0; i < steps; i++) {
    float t = t0 + (float(i) + jitter) * dt;
    vec3 p = o + d * t;
    float dens = cloudDensity(p, cheap);
    if (dens <= 0.001) continue;
    float sig = dens * u.cld0.y;
    float h = heightAt(p), hf = clamp((h - u.cld0.z) / max(u.cld0.w - u.cld0.z, 1.0), 0.0, 1.0);
    vec3 up = normalize(p - planetC());
    vec3 sunT = sunTransmittance(R_BOT + (cloudAltM() + h) / 1000.0, dot(up, L));
    float tau = cloudSunDepth(p, L, lsteps);
    float sunS = 0.0;
    for (int k = 0; k < 3; k++) { float s = pow(0.5, float(k)); sunS += s * exp(-tau * s) * ph[k]; }
    vec3 amb = ambUp * mix(0.45, 1.0, hf) + ambDn * (1.0 - hf) * 0.5;
    vec3 S = sig * (E * sunT * sunS + amb);
    float stepT = exp(-sig * dt);
    Ls += T * S * (1.0 - stepT) / sig;
    avgT += t * T * (1.0 - stepT); wsum += T * (1.0 - stepT);
    T *= stepT;
    if (T < 0.01) break;
  }
  avgT = wsum > 0.0 ? avgT / wsum : t0;
  return vec4(Ls, T);
}
// Distant clouds sink into the haze: the air between camera and cloud (Rayleigh + Mie at a mid height) dims them
// and adds the sky's own light in front.
vec4 cloudAerial(vec4 cl, vec3 d, float dist) {
  if (cl.a >= 0.999) return cl;
  Medium m = mediumAt(R_BOT + (cloudAltM() + u.cld0.z * 0.5) / 1000.0);
  vec3 Ta = exp(-m.ext * dist / 1000.0);
  vec3 sky = skyColor(d);
  return vec4(cl.rgb * Ta + sky * (1.0 - Ta) * (1.0 - cl.a), cl.a);
}
