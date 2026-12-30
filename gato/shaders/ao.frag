#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// how much of the near surroundings a point can see, from the depth picture, at half size. p: 1 / tan(half the view), the same over the aspect, near, far
float Z(vec2 t) { float d = texture(depthTex, t).r; return p.z * p.w / (p.w - d * (p.w - p.z)); }
vec3 at(vec2 t) { float z = Z(t); return vec3((t.x * 2. - 1.) / p.y * z, (t.y * 2. - 1.) / p.x * z, z); }
void main() {
    vec2 s = 1. / vec2(textureSize(depthTex, 0)); vec3 c = at(uv); if (c.z > 45.) { o = vec4(1, c.z, 0, 1); return; }
    vec3 a = at(uv + vec2(s.x, 0)) - c, a2 = c - at(uv - vec2(s.x, 0)), b = at(uv + vec2(0, s.y)) - c, b2 = c - at(uv - vec2(0, s.y)); if (abs(a2.z) < abs(a.z)) a = a2; if (abs(b2.z) < abs(b.z)) b = b2; vec3 n = normalize(cross(a, b)); if (n.z > 0.) n = -n;
    ivec2 g = ivec2(gl_FragCoord.xy) & 3; float t = float((g.x * 5 + g.y * 11 + (g.x ^ g.y) * 3) & 15) / 16., sum = 0.; float R = mix(.10, .5, smoothstep(1.5, 9., c.z));
    for (int i = 0; i < 14; i++) { float r = sqrt((float(i) + t) / 14.), an = (float(i) + t) * 2.39996 + t * 6.283; vec2 q = vec2(cos(an), sin(an)) * r * R; vec3 d = at(uv + vec2(q.x * p.y, q.y * p.x) * .5 / c.z) - c; float l = length(d); sum += max(0., dot(d, n) / max(l, 1e-4) - .12) * smoothstep(R * 1.6, R * .3, l); }
    o = vec4(clamp(1. - sum / 14. * 1.75, 0., 1.), c.z, 0, 1);
}
