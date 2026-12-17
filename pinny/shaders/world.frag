#version 450
// Table lighting. Coordinates: x across the table (0..52 cm), y up the table (-6..107), z up off the playfield.
// Light = dim ambient + a cool key light from above the player + warm "general illumination" bulbs along the
// side rails + one dynamic flash light (bumpers, jackpots) from the push constants. The playfield is clear-coated
// (Fresnel reflection of the cabinet), chrome and the ball reflect the cabinet and the playfield art itself.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 lpos; vec4 lcol; vec4 misc; } pc;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec4 vc;
layout(location = 3) in vec2 vuv;
layout(location = 4) flat in float vm;
layout(location = 0) out vec4 o;

vec2 fieldUv(vec2 p) { return vec2(p.x / 52.0, 1.0 - (p.y + 6.0) / 113.0); }

const vec3 KEY = normalize(vec3(0.25, -0.55, 1.0));

vec3 giLight(vec3 p, vec3 n) {
  const vec3 L[10] = vec3[10](vec3(1.0, 8.0, 3.5), vec3(47.0, 8.0, 3.5), vec3(1.0, 30.0, 3.5), vec3(47.0, 30.0, 3.5),
                              vec3(1.0, 52.0, 3.5), vec3(47.0, 52.0, 3.5), vec3(3.0, 76.0, 3.5), vec3(45.0, 76.0, 3.5),
                              vec3(14.0, 98.0, 3.5), vec3(38.0, 98.0, 3.5));
  vec3 sum = vec3(0.0);
  for (int i = 0; i < 10; i++) {
    vec3 d = L[i] - p;
    float d2 = dot(d, d);
    float nl = max(dot(n, d * inversesqrt(d2)), 0.0) * 0.75 + 0.25;
    sum += nl * (55.0 / (d2 + 30.0));
  }
  return sum * vec3(1.0, 0.78, 0.55) * pc.misc.y;
}
vec3 flashLight(vec3 p, vec3 n) {
  vec3 d = pc.lpos.xyz - p;
  float d2 = dot(d, d);
  float nl = max(dot(n, d * inversesqrt(d2 + 1e-4)), 0.0) * 0.8 + 0.2;
  return pc.lcol.rgb * pc.lpos.w * nl * (60.0 / (d2 + 25.0));
}
// the inside of the cabinet as seen in reflections: dark, a bright light strip across the top of the backbox,
// a magenta glow from the backglass and a faint cool fill
vec3 env(vec3 r) {
  float up = r.z;
  vec3 c = mix(vec3(0.03, 0.03, 0.05), vec3(0.16, 0.15, 0.2), clamp(up * 0.5 + 0.5, 0.0, 1.0));
  c += vec3(4.0, 3.8, 3.5) * pow(max(dot(r, normalize(vec3(0.0, 0.35, 1.0))), 0.0), 40.0);
  c += vec3(2.0, 1.9, 1.8) * pow(max(dot(r, normalize(vec3(0.6, -0.2, 1.0))), 0.0), 120.0);
  c += vec3(2.0, 1.9, 1.8) * pow(max(dot(r, normalize(vec3(-0.6, -0.2, 1.0))), 0.0), 120.0);
  c += vec3(1.0, 0.25, 0.8) * pow(max(dot(r, normalize(vec3(0.0, 1.0, 0.25))), 0.0), 6.0) * 0.7;
  c += vec3(0.2, 0.6, 1.0) * pow(max(dot(r, normalize(vec3(-1.0, 0.1, 0.2))), 0.0), 8.0) * 0.25;
  c += vec3(0.2, 0.6, 1.0) * pow(max(dot(r, normalize(vec3(1.0, 0.1, 0.2))), 0.0), 8.0) * 0.25;
  return c;
}
// what a reflective surface at p sees along r: the playfield (if r points down onto it) or the cabinet
vec3 reflectScene(vec3 p, vec3 r) {
  vec3 e = env(r);
  if (r.z < -0.02 && p.z > 0.01) {
    float t = -p.z / r.z;
    vec3 h = p + r * t;
    if (h.x > -1.0 && h.x < 53.0 && h.y > -7.0 && h.y < 108.0) {
      vec3 fc = textureLod(tex, fieldUv(h.xy), 2.0).rgb;
      fc *= fc;
      vec3 lit = fc * (0.35 + giLight(h, vec3(0, 0, 1)) + flashLight(h, vec3(0, 0, 1)));
      float fade = clamp(1.0 - t / 40.0, 0.25, 1.0);
      return mix(e, lit * 1.3, fade);
    }
  }
  return e;
}

void main() {
  vec3 n = normalize(wn);
  vec3 V = normalize(pc.cam.xyz - wp);
  if (dot(n, V) < 0.0 && vm != 4.0) n = -n;
  int m = int(vm + 0.5);
  float amb = pc.misc.x;
  if (m == 2) { o = vec4(vc.rgb, 1.0); return; }
  if (m == 7) {
    float d = length(vuv * 2.0 - 1.0);
    o = vec4(0.0, 0.0, 0.0, vc.a * (1.0 - smoothstep(0.35, 1.0, d)));
    return;
  }
  vec3 H = normalize(KEY + V);
  float ndl = max(dot(n, KEY), 0.0);
  vec3 light = vec3(amb) + vec3(0.55, 0.6, 0.75) * ndl * pc.misc.z + giLight(wp, n) + flashLight(wp, n);
  float fres = pow(1.0 - max(dot(n, V), 0.0), 5.0);
  vec3 R = reflect(-V, n);
  if (m == 1) {
    vec3 alb = texture(tex, fieldUv(wp.xy)).rgb;
    alb *= alb;  // stored square-rooted (more 8-bit steps in the darks)
    vec3 c = alb * light;
    c += env(R) * (0.04 + 0.5 * fres);
    c += vec3(1.0) * pow(max(dot(n, H), 0.0), 120.0) * 0.4 * pc.misc.z;
    o = vec4(c, 1.0);
    return;
  }
  if (m == 3) {
    vec3 c = reflectScene(wp, R) * vc.rgb;
    c += vc.rgb * light * 0.12;
    c += pow(max(dot(n, H), 0.0), 60.0) * 1.2 * pc.misc.z;
    o = vec4(c, vc.a);
    return;
  }
  if (m == 4) {
    // the ball: polished steel. The reflection of the playfield under it gives it its colour.
    vec3 c = reflectScene(wp, R) * vec3(0.92, 0.94, 1.0);
    c += pow(max(dot(n, H), 0.0), 220.0) * 3.0 * pc.misc.z;
    c += flashLight(wp, n) * 0.25;
    c *= 0.6 + 0.6 * smoothstep(-0.9, 0.2, n.z);
    c += vec3(0.5, 0.55, 0.7) * pow(1.0 - max(dot(n, V), 0.0), 3.0) * 0.35;
    o = vec4(c, 1.0);
    return;
  }
  if (m == 5) {
    vec3 c = vc.rgb * light;
    c += pow(max(dot(n, H), 0.0), 16.0) * 0.06;
    o = vec4(c, 1.0);
    return;
  }
  if (m == 6) {
    float g = sin(wp.x * 0.9 + sin(wp.y * 0.21) * 3.0 + sin(wp.z * 1.7) * 0.6) * 0.5 + 0.5;
    g = g * 0.25 + 0.75 * (sin(wp.y * 2.3 + wp.x * 0.3) * 0.15 + 0.85);
    vec3 c = vc.rgb * g * light;
    c += env(R) * (0.02 + 0.1 * fres);
    o = vec4(c, 1.0);
    return;
  }
  // painted plastic (0) and clear plastic (8)
  vec3 c = vc.rgb * light;
  c += reflectScene(wp, R) * (0.05 + 0.6 * fres);
  c += pow(max(dot(n, H), 0.0), 50.0) * 0.5 * pc.misc.z;
  float a = vc.a;
  if (m == 8) a = clamp(vc.a + fres * 0.5, 0.0, 1.0);
  o = vec4(c, a);
}
