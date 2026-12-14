#version 450
// The entire world in one pass: black sky, grey ground plane (faint grid so you can feel your speed),
// tennis-ball yellow cylinders (analytic ray hits) and bright blue lightning beams (ray-to-segment glow).
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(std140, set = 0, binding = 0) uniform U {
  vec4 cam;   // xyz eye, w tan(fovY/2)
  vec4 rt;    // xyz right, w aspect
  vec4 up;
  vec4 fw;
  vec4 cyl[8];  // xyz foot centre, w 1 = player, 2 = player being hit
  vec4 ba[8];   // beam start
  vec4 bb[8];   // beam end
  vec4 info;    // x cylinders, y beams
} u;

const float R = 0.5, H = 1.8;
const vec3 L = vec3(0.4472, 0.7746, 0.4472);

void main() {
  vec3 ro = u.cam.xyz;
  vec3 rd = normalize(u.fw.xyz + uv.x * u.cam.w * u.rt.w * u.rt.xyz - uv.y * u.cam.w * u.up.xyz);

  float tg = rd.y < -1e-5 ? -ro.y / rd.y : 1e9;
  vec2 gp = (ro.xz + rd.xz * min(tg, 1e5)) * 0.5;   // 2 m grid
  vec2 fw2 = fwidth(gp);
  vec2 g = abs(fract(gp) - 0.5);
  vec2 l2 = 1.0 - clamp((0.5 - g) / max(fw2, vec2(1e-6)), 0.0, 1.0);
  float line = max(l2.x, l2.y) * clamp(1.0 - max(fw2.x, fw2.y) * 4.0, 0.0, 1.0);
  float tb = tg;
  vec3 col = tg < 1e8 ? vec3(0.5 - 0.1 * line) : vec3(0.0);

  int nc = int(u.info.x);
  for (int i = 0; i < nc; i++) {
    vec3 c = u.cyl[i].xyz;
    vec2 oc = ro.xz - c.xz;
    float a = dot(rd.xz, rd.xz), b = dot(oc, rd.xz), cc = dot(oc, oc) - R * R;
    float h = b * b - a * cc;
    if (h < 0.0) continue;
    float t = -1.0;
    vec3 n = vec3(0, 1, 0);
    if (a > 1e-9) {
      float ts = (-b - sqrt(h)) / a;
      float y = ro.y + rd.y * ts - c.y;
      if (ts > 0.0 && y >= 0.0 && y <= H) { t = ts; vec2 q = (oc + rd.xz * ts) / R; n = vec3(q.x, 0.0, q.y); }
    }
    if (t < 0.0 && abs(rd.y) > 1e-9) {
      float tc = (c.y + H - ro.y) / rd.y;
      vec2 q = oc + rd.xz * tc;
      if (tc > 0.0 && dot(q, q) <= R * R) t = tc;
    }
    if (t > 0.0 && t < tb) {
      tb = t;
      col = vec3(0.86, 1.0, 0.27) * (0.42 + 0.58 * max(dot(n, L), 0.0));
      if (u.cyl[i].w > 1.5) col = mix(col, vec3(1.0), 0.45);
    }
  }

  int nb = int(u.info.y);
  for (int i = 0; i < nb; i++) {
    vec3 A = u.ba[i].xyz, ab = u.bb[i].xyz - A, w = ro - A;
    float b = dot(rd, ab), c = dot(ab, ab), d = dot(rd, w), e = dot(ab, w);
    float den = c - b * b;
    float s = den > 1e-7 ? clamp((e - b * d) / den, 0.0, 1.0) : 0.0;
    vec3 P = A + ab * s;
    float t = dot(P - ro, rd);
    if (t <= 0.0 || t > tb + 0.05) continue;
    float dist = length(ro + rd * t - P);
    float core = exp(-dist * dist * 1100.0);
    float halo = exp(-dist * 9.0) * 0.55;
    col += vec3(0.05, 0.35, 1.0) * halo + vec3(0.55, 0.85, 1.0) * core;
  }
  o = vec4(col, 1.0);
}
