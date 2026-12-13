#version 450
// a: camera pos + fog density (0 = no fog, used by the UI)   b: sun dir + intensity
// c: fog colour + time                                       d: sky ambient + unused
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 nn;
layout(location = 2) in vec4 col;
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 b; vec4 c; vec4 d; } pc;
layout(location = 0) out vec4 o;
void main() {
  vec3 c = col.rgb;
  float nl = length(nn);
  vec3 V = normalize(pc.a.xyz - wp);
  if (nl > 0.5) {
    vec3 N = nn / nl;
    if (dot(N, V) < 0.0) N = -N;
    float dif = max(dot(N, pc.b.xyz), 0.0);
    vec3 hemi = mix(pc.c.rgb * 0.42, pc.d.rgb, N.y * 0.5 + 0.5);
    vec3 sunc = vec3(1.0, 0.93, 0.82) * pc.b.w;
    float spec = pow(max(dot(reflect(-pc.b.xyz, N), V), 0.0), 28.0) * 0.18 * pc.b.w;
    c = c * (hemi * 0.85 + sunc * dif * 0.85) + spec * col.a;
  }
  if (pc.a.w > 0.0) {
    float dist = length(wp - pc.a.xyz);
    float f = 1.0 - exp(-pow(dist * pc.a.w, 1.7));
    vec3 vd = -V;
    vec3 fc = pc.c.rgb + vec3(1.0, 0.78, 0.5) * pow(max(dot(vd, pc.b.xyz), 0.0), 6.0) * 0.22 * pc.b.w;
    c = mix(c, fc * col.a, f);
  }
  o = vec4(c, col.a);
}
