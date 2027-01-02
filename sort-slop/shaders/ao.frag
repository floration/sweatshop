#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// how much of its surroundings a point can see, from the depth picture alone, at half size: once for grains, once for furniture.
// p.p: 1 / tan(half the view), 1 / the same times the aspect, near, far
float Z(vec2 t) { float d = texture(depthTex, t).r; return p.z * p.w / (p.w - d * (p.w - p.z)); }
vec3 at(vec2 t) { float z = Z(t); return vec3((t.x * 2. - 1.) / p.y * z, (t.y * 2. - 1.) / p.x * z, z); }
void main() {
    vec2 s = 1. / vec2(textureSize(depthTex, 0)); vec3 c = at(uv); if (c.z > 40.) { o = vec4(1, c.z, 0, 1); return; }
    vec3 a = at(uv + vec2(s.x, 0)) - c, a2 = c - at(uv - vec2(s.x, 0)), b = at(uv + vec2(0, s.y)) - c, b2 = c - at(uv - vec2(0, s.y)); if (abs(a2.z) < abs(a.z)) a = a2; if (abs(b2.z) < abs(b.z)) b = b2; vec3 n = normalize(cross(a, b)); if (n.z > 0.) n = -n;
    ivec2 g = ivec2(gl_FragCoord.xy) & 3; float t = float((g.x * 5 + g.y * 11 + (g.x ^ g.y) * 3) & 15) / 16.; float sum[2] = float[2](0., 0.);
    for (int k = 0; k < 2; k++) { float R = k == 0 ? max(.011, c.z * .008) : .16; for (int i = 0; i < 11; i++) { float r = sqrt((float(i) + t) / 11.), an = (float(i) + t) * 2.39996 + t * 6.283 + float(k); vec2 q = vec2(cos(an), sin(an)) * r * R; vec3 d = at(uv + vec2(q.x * p.y, q.y * p.x) * .5 / c.z) - c; float l = length(d); sum[k] += max(0., dot(d, n) / max(l, 1e-5) - .12) * smoothstep(R * 1.8, R * .3, l); } }
    o = vec4(clamp(1. - sum[0] / 11. * 1.7, 0., 1.) * clamp(1. - sum[1] / 11. * 1.5, 0., 1.), c.z, 0, 1);
}
