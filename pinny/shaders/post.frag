#version 450
// HDR scene -> screen: a wide two-ring bloom of everything brighter than ~1, filmic tone map, warm/cool split
// grade, vignette, a white flash for jackpots and a faint scanline shimmer.
// cam.xy = screen size, cam.z = time; misc.x = flash, misc.y = bloom strength, misc.z = saturation boost
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 lpos; vec4 lcol; vec4 misc; } pc;
layout(set = 0, binding = 0) uniform sampler2D scene;
layout(location = 0) out vec4 o;

vec3 bright(vec2 uv) {
  vec3 s = textureLod(scene, uv, 0.0).rgb;
  return max(s - vec3(1.0), vec3(0.0));
}
void main() {
  vec2 res = pc.cam.xy;
  vec2 uv = gl_FragCoord.xy / res;
  vec3 c = textureLod(scene, uv, 0.0).rgb;
  vec2 asp = vec2(res.y / res.x, 1.0);
  vec3 b = vec3(0.0);
  float wsum = 0.0;
  for (int ring = 1; ring <= 4; ring++) {
    float rad = 0.0045 * float(ring * ring);
    float w = 1.0 / float(ring);
    for (int k = 0; k < 10; k++) {
      float a = (float(k) + 0.5 * float(ring)) * 0.6283185;
      vec2 off = vec2(cos(a), sin(a)) * rad * asp;
      b += bright(uv + off) * w;
      wsum += w;
    }
  }
  b /= wsum;
  c += b * pc.misc.y * 1.5;
  // filmic curve
  c = max(c, vec3(0.0));
  c = (c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14);
  float l = dot(c, vec3(0.299, 0.587, 0.114));
  c = mix(vec3(l), c, 1.0 + pc.misc.z);
  c *= mix(vec3(1.0, 0.96, 1.04), vec3(1.04, 1.0, 0.95), smoothstep(0.1, 0.8, l));
  c = pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
  vec2 q = uv - 0.5;
  c *= 1.0 - dot(q, q) * 0.9;
  c += vec3(1.0, 0.95, 0.85) * pc.misc.x;
  o = vec4(clamp(c, 0.0, 1.0), 1.0);
}
