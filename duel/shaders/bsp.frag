#version 450
// Quake 3 map surfaces. Everything samples one texture array (surface textures, then the lightmaps).
//   vUV  = texture coords      vC.xy = lightmap coords      vC.z = texture layer
//   vC.w = mode * 256 + lightmap layer
// modes: 0 lightmapped, 1 vertex lit (colour rides in vN), 2 fullbright (teleporter wobble, beams),
//        3 sky (two scrolling cloud layers), 4 lightmapped light fixture (adds its own glow)
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
void main() {
  float mode = floor(vC.w / 256.0 + 0.001);
  float lml = vC.w - mode * 256.0;
  float t = pc.cam.w;
  vec3 col;
  if (mode > 2.5 && mode < 3.5) {
    vec3 d = normalize(vP - pc.cam.xyz);
    vec2 st = d.xy / (abs(d.z) + 0.35) * 0.6;
    vec3 a = texture(tex, vec3(st * 2.0 + t * 0.01, vC.z)).rgb;
    vec3 b = texture(tex, vec3(st * 3.0 + t * 0.02, vC.z + 1.0)).rgb;
    col = a + b;
  } else if (pc.lcol.w > 0.5 && mode < 1.5 || mode > 3.5 && pc.lcol.w > 0.5) {
    // world matcap (hughsk/matcap's matcap.frag): reflect the eye ray off the normal in view space, the texel is the
    // colour. Lit and vertex-lit surfaces and light fixtures; sky and fullbright effects keep their own look.
    vec3 n = (mode > 0.5 && mode < 1.5) ? vec3(0.0, 0.0, 1.0) : normalize(vN);
    vec3 Rt = normalize(vec3(pc.vp[0][0], pc.vp[1][0], pc.vp[2][0]));
    vec3 Up = -normalize(vec3(pc.vp[0][1], pc.vp[1][1], pc.vp[2][1]));
    vec3 Fw = normalize(vec3(pc.vp[0][3], pc.vp[1][3], pc.vp[2][3]));
    vec3 V = normalize(vP - pc.cam.xyz);
    vec3 eye = vec3(dot(V, Rt), dot(V, Up), -dot(V, Fw));
    vec3 nv = normalize(vec3(dot(n, Rt), dot(n, Up), -dot(n, Fw)));
    vec3 r = reflect(eye, nv);
    float m = 2.8284271247461903 * sqrt(r.z + 1.0);
    vec2 muv = r.xy / max(m, 1e-4) + 0.5;
    muv.y = 1.0 - muv.y;
    o = vec4(texture(tex, vec3(muv, pc.lcol.w - 1.0)).rgb, 1.0);
    return;
  } else {
    vec2 uv = vUV;
    if (mode > 1.5 && mode < 2.5) uv += 0.03 * sin(uv.yx * 6.2832 + t * 1.3);
    vec3 base = texture(tex, vec3(uv, vC.z)).rgb;
    vec3 light;
    vec3 n = vec3(0.0, 0.0, 1.0);
    if (mode > 0.5 && mode < 1.5) light = vN;
    else if (mode > 1.5 && mode < 2.5) light = vec3(1.0);
    else {
      vec2 lu = clamp(vC.xy, vec2(1.0 / 512.0), vec2(1.0 - 1.0 / 512.0));
      light = texture(tex, vec3(lu, lml)).rgb * 2.8;
      n = normalize(vN);
    }
    col = base * (light + 0.08);
    if (mode > 3.5) col += base * 0.7;
    // rocket / rail flashes
    vec3 dl = pc.lpos.xyz - vP;
    float dd = max(length(dl), 1.0);
    float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
    float lam = (mode > 0.5 && mode < 1.5) ? 0.8 : max(dot(n, dl / dd), 0.0);
    col += base * pc.lcol.rgb * att * att * (0.25 + 0.75 * lam) * 1.6;
  }
  float d = length(vP - pc.cam.xyz);
  col = mix(col, pc.misc.yzw, 1.0 - exp(-d * pc.misc.x));
  o = vec4(col, 1.0);
}
