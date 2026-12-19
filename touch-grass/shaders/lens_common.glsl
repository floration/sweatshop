// Stage 6 lens mapping, shared by lens.frag (colour) and lens_depth/lens_velocity.frag (the stage 5 buffers
// warped the same way, so later stages still line up). Model and units: see src/lens.h.
//   output uv -> sensor position q (half-width units) -> r -> undo distortion -> ideal radius -> ray angle theta
//   (inverse projection) -> direction -> uv in the rectilinear scene render.
const int LP_RECT = 0, LP_EQUIDIST = 1, LP_EQUISOLID = 2, LP_STEREO = 3, LP_ORTHO = 4, LP_PLANET = 5;

float lensInv(int p, float x) {   // ideal radius / f -> ray angle, -1 = outside what the lens can form
  if (p == LP_EQUIDIST) return x;
  if (p == LP_EQUISOLID) return x * 0.5 <= 1.0 ? 2.0 * asin(x * 0.5) : -1.0;
  if (p == LP_STEREO || p == LP_PLANET) return 2.0 * atan(x * 0.5);
  if (p == LP_ORTHO) return x <= 1.0 ? asin(x) : -1.0;
  return atan(x);
}
// Natural illumination falloff for the projection: E = cos t * sin t / (x * dx/dt), which is cos^4 for a
// rectilinear lens. 1 on the axis.
float lensNaturalVignette(int p, float t) {
  float c = cos(t);
  if (p == LP_EQUIDIST) return t > 1e-4 ? c * sin(t) / t : 1.0;
  if (p == LP_EQUISOLID) return c;
  if (p == LP_STEREO) { float h = cos(t * 0.5); return c * h * h * h * h; }
  if (p == LP_ORTHO || p == LP_PLANET) return 1.0;   // the planet is a stitched panorama: no lens falloff
  return c * c * c * c;
}

// theta = the ray angle, capped at the widest rendered one; raw = uncapped (the little planet's sky past it)
struct LensSample { vec2 uv; float theta; float valid; float raw; vec2 dir; };

vec2 lensSensor(vec2 uv) { vec2 o = uv * 2.0 - 1.0; return vec2(o.x, o.y * u.lens3.y); }

// caScale scales the ideal radius (per wavelength, for lateral chromatic aberration).
LensSample lensMap(vec2 uv, float caScale) {
  LensSample s;
  int p = int(u.lens0.x + 0.5);
  vec2 q = lensSensor(uv);
  float r = length(q), r2 = r * r;
  float ri = max(r * (1.0 + u.lens0.z * r2 + u.lens0.w * r2 * r2), 0.0) * caScale;
  float t = lensInv(p, ri / u.lens0.y);
  float tMax = u.lens3.x;
  s.raw = t < 0.0 ? 3.14159265 : t;
  s.valid = t < 0.0 ? 0.0 : 1.0 - smoothstep(tMax - 0.006, tMax, t);   // soft edge of the image circle
  if (p == LP_PLANET) s.valid = 1.0;
  t = t < 0.0 ? tMax : min(t, tMax);
  s.theta = t;
  vec2 dir = r > 1e-7 ? q / r : vec2(0.0);
  s.dir = dir;
  if (u.lens3.z > 0.0) s.uv = dir * t / u.lens3.zw * 0.5 + 0.5;   // fisheye: the scene is rendered in angle space
  else { float tn = tan(t); s.uv = vec2(tn * dir.x / u.lens1.x, tn * dir.y / u.lens1.y) * 0.5 + 0.5; }
  return s;
}
// 0 on the axis, 1 in the image corners
float lensCornerRadius(vec2 uv) { return length(lensSensor(uv)) * inversesqrt(1.0 + u.lens3.y * u.lens3.y); }
