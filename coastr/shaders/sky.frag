#version 450
// r/u/f: camera right, up (pre-scaled by the fov) and forward   misc: time, stars, clouds, -
// sun: dir + intensity   top / hor: sky colours
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 r; vec4 u; vec4 f; vec4 misc; vec4 sun; vec4 top; vec4 hor; vec4 d; } pc;

float h21(vec2 p) {
  p = fract(p * vec2(123.34, 456.21));
  p += dot(p, p + 45.32);
  return fract(p.x * p.y);
}
float vn(vec2 p) {
  vec2 i = floor(p), f = fract(p);
  f = f * f * (3.0 - 2.0 * f);
  return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y);
}
void main() {
  vec3 dir = normalize(pc.f.xyz + uv.x * pc.r.xyz - uv.y * pc.u.xyz);
  float t = dir.y;
  vec3 col = mix(pc.hor.rgb, pc.top.rgb, pow(clamp(t, 0.0, 1.0), 0.5));
  if (t < 0.0) col = mix(pc.hor.rgb, pc.hor.rgb * 0.8, clamp(-t * 4.0, 0.0, 1.0));
  float sI = pc.sun.w;
  float sd = max(dot(dir, pc.sun.xyz), 0.0);
  col += vec3(1.0, 0.82, 0.55) * (pow(sd, 6.0) * 0.25 + pow(sd, 90.0) * 0.4) * sI;
  float disc = smoothstep(0.9990, 0.9994, sd);
  col = mix(col, vec3(1.0, 0.97, 0.9) * max(sI, 0.75) + 0.15, disc);
  if (pc.misc.y > 0.01 && t > 0.0) {
    vec2 sp = vec2(atan(dir.z, dir.x), asin(clamp(dir.y, -1.0, 1.0))) * 140.0;
    vec2 cell = floor(sp);
    float h = h21(cell);
    if (h > 0.982) {
      vec2 cc = fract(sp) - 0.5;
      float s = smoothstep(0.16, 0.0, length(cc));
      col += vec3(0.9, 0.9, 1.0) * s * (h - 0.982) * 55.0 * pc.misc.y * clamp(t * 5.0, 0.0, 1.0);
    }
  }
  if (pc.misc.z > 0.01 && t > 0.015) {
    vec2 cp = dir.xz / t * 0.8 + vec2(pc.misc.x * 0.004, pc.misc.x * 0.0015);
    float n = vn(cp * 1.1) * 0.5 + vn(cp * 2.7) * 0.3 + vn(cp * 5.9) * 0.2;
    float th = 1.0 - pc.misc.z * 0.6;
    float c = smoothstep(th, th + 0.22, n) * clamp(t * 7.0, 0.0, 1.0);
    vec3 cc = mix(pc.hor.rgb, vec3(1.0), 0.7) * (0.8 + 0.25 * sI);
    col = mix(col, cc, c * 0.8);
  }
  o = vec4(col, 1.0);
}
