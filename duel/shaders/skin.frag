#version 450
// Textured character: diffuse map lit like the world, plus a rim glow in the player's colour (vC.rgb, strength vC.a)
// so you can pick the opponent out at a glance.
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
void main() {
  vec3 n = normalize(vN);
  vec3 base = texture(tex, vUV).rgb * 1.35;
  vec3 L = normalize(vec3(0.35, 0.25, 0.9));
  float dif = max(dot(n, L), 0.0);
  float hemi = 0.5 + 0.5 * n.z;
  vec3 col = base * (0.45 + 0.35 * hemi + 0.55 * dif);
  vec3 dl = pc.lpos.xyz - vP;
  float dd = max(length(dl), 1.0);
  float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
  col += base * pc.lcol.rgb * att * att * (0.35 + 0.65 * max(dot(n, dl / dd), 0.0));
  vec3 V = normalize(pc.cam.xyz - vP);
  float rim = pow(1.0 - max(dot(n, V), 0.0), 2.5);
  col += vC.rgb * vC.a * rim;
  float d = length(vP - pc.cam.xyz);
  col = mix(col, pc.misc.yzw, 1.0 - exp(-d * pc.misc.x));
  o = vec4(col, 1.0);
}
