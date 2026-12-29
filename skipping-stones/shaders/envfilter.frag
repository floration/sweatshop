#version 460
// Prefilters the captured surroundings: mips 0-4 for rougher and rougher reflections, mip 5 for diffuse light.
layout(set = 0, binding = 0) uniform samplerCube tRaw;
layout(push_constant) uniform P { int face; float rough; int diffuse; float pad; } p;
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
const float PI = 3.14159265;
vec3 dir(int f, vec2 s) { return normalize(f == 0 ? vec3(1., -s.y, -s.x) : f == 1 ? vec3(-1., -s.y, s.x) : f == 2 ? vec3(s.x, 1., s.y) : f == 3 ? vec3(s.x, -1., -s.y) : f == 4 ? vec3(s.x, -s.y, 1.) : vec3(-s.x, -s.y, -1.)); }
float vdc(uint b) { b = (b << 16u) | (b >> 16u); b = ((b & 0x55555555u) << 1u) | ((b & 0xAAAAAAAAu) >> 1u); b = ((b & 0x33333333u) << 2u) | ((b & 0xCCCCCCCCu) >> 2u); b = ((b & 0x0F0F0F0Fu) << 4u) | ((b & 0xF0F0F0F0u) >> 4u); b = ((b & 0x00FF00FFu) << 8u) | ((b & 0xFF00FF00u) >> 8u); return float(b) * 2.3283064365386963e-10; }
void main() {
  vec3 N = dir(p.face, vUv * 2. - 1.), T = normalize(cross(abs(N.y) < .9 ? vec3(0., 1., 0.) : vec3(1., 0., 0.), N)), B = cross(N, T), s = vec3(0.); float w = 0.;
  if (p.diffuse == 0 && p.rough < .01) { oC = vec4(min(textureLod(tRaw, N, 0.).rgb, vec3(40.)), 1.); return; }
  const uint K = 512u; float a = p.rough * p.rough;
  for (uint i = 0u; i < K; i++) {
    vec2 x = vec2((float(i) + .5) / float(K), vdc(i)); float ph = 2. * PI * x.x;
    if (p.diffuse != 0) { float r = sqrt(x.y); vec3 l = vec3(r * cos(ph), r * sin(ph), sqrt(1. - x.y)); s += min(textureLod(tRaw, T * l.x + B * l.y + N * l.z, 5.).rgb, vec3(12.)); w += 1.; }
    else { float ct = sqrt((1. - x.y) / (1. + (a * a - 1.) * x.y)), st = sqrt(1. - ct * ct); vec3 h = T * (st * cos(ph)) + B * (st * sin(ph)) + N * ct, l = reflect(-N, h); float nl = dot(N, l); if (nl > 0.) { s += min(textureLod(tRaw, l, 1. + p.rough * 4.).rgb, vec3(25.)) * nl; w += nl; } }
  }
  oC = vec4(s / max(w, 1e-4), 1.);
}
