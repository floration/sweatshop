#version 450
// Textured character. Layer 0 of the array is the diffuse map, layers 1-2 are matcaps (1 enemy green, 2 friendly
// purple). vC.a >= 0: diffuse lit like the world plus a rim glow in the player's colour (vC.rgb, strength vC.a).
// vC.a < 0: matcap layer -vC.a, looked up by the normal in view space, with a little of the texture's detail kept.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
void main() {
  vec3 n = normalize(vN);
  vec3 base = texture(tex, vec3(vUV, 0.0)).rgb * 1.35;
  vec3 V = normalize(pc.cam.xyz - vP);
  vec3 dl = pc.lpos.xyz - vP;
  float dd = max(length(dl), 1.0);
  float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
  vec3 col;
  if (vC.a < 0.0) {
    // view basis per fragment (z up world): right = forward x up, up = right x forward
    vec3 F = -V;
    vec3 Rt = cross(F, vec3(0.0, 0.0, 1.0));
    Rt = length(Rt) < 1e-4 ? vec3(1.0, 0.0, 0.0) : normalize(Rt);
    vec3 Up = cross(Rt, F);
    vec2 muv = vec2(dot(n, Rt), -dot(n, Up)) * 0.49 + 0.5;
    vec3 mc = texture(tex, vec3(muv, -vC.a)).rgb;
    float luma = dot(base, vec3(0.299, 0.587, 0.114));
    col = mc * (0.6 + 0.6 * luma);
    col += mc * pc.lcol.rgb * att * att * 0.5;
  } else {
    vec3 L = normalize(vec3(0.35, 0.25, 0.9));
    float dif = max(dot(n, L), 0.0);
    float hemi = 0.5 + 0.5 * n.z;
    col = base * (0.45 + 0.35 * hemi + 0.55 * dif);
    col += base * pc.lcol.rgb * att * att * (0.35 + 0.65 * max(dot(n, dl / dd), 0.0));
    float rim = pow(1.0 - max(dot(n, V), 0.0), 2.5);
    col += vC.rgb * vC.a * rim;
  }
  float d = length(vP - pc.cam.xyz);
  col = mix(col, pc.misc.yzw, 1.0 - exp(-d * pc.misc.x));
  o = vec4(col, 1.0);
}
