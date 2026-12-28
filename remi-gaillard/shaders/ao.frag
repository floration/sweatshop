#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// The shade where two things meet: under a sill, in the corner of a window, along the foot of a wall. Worked out from nothing but the distances of the
// standing things, drawn first in a picture half as wide and high. The big shade, below a bridge or a balcony, is in sky3 already
layout(set = 0, binding = 14) uniform sampler2D dep;
layout(location = 0) out vec2 o;
const float ZN = 0.05, ZF = 600.0, REACH = 0.55; const int TAPS = 12;
float zAt(ivec2 p) { float d = texelFetch(dep, p, 0).r; return ZN * ZF / (ZF - d * (ZF - ZN)); }
vec3 at(ivec2 p, float z) { vec2 n = (vec2(p) + 0.5) / (U.fog.zw * 0.5) * 2.0 - 1.0; return vec3(n.x * U.camR.w, -n.y * U.camU.w, 1.0) * z; }
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), hi = ivec2(U.fog.zw * 0.5) - 1; float z = zAt(p); if (z > 90.0) { o = vec2(1.0, z); return; } vec3 c = at(p, z);
    ivec2 X = ivec2(1, 0), Y = ivec2(0, 1); vec3 l = c - at(p - X, zAt(max(p - X, ivec2(0)))), r = at(p + X, zAt(min(p + X, hi))) - c, u = c - at(p - Y, zAt(max(p - Y, ivec2(0)))), d = at(p + Y, zAt(min(p + Y, hi))) - c;
    vec3 n = normalize(cross(abs(l.z) < abs(r.z) ? l : r, abs(u.z) < abs(d.z) ? u : d)); if (dot(n, c) > 0.0) n = -n;
    float size = min(REACH / (z * U.camU.w) * U.fog.w * 0.25, 110.0), spin = float((p.x & 3) * 4 + (p.y & 3)) * (6.2831853 / 16.0) * 5.0, sum = 0.0, R2 = REACH * REACH; if (size < 1.5) { o = vec2(1.0, z); return; }
    for (int i = 0; i < TAPS; i++) { float k = (float(i) + 0.5 + float((p.x + p.y) & 1) * 0.5) / (float(TAPS) + 0.5), a = spin + float(i) * 2.3999632; ivec2 q = clamp(p + ivec2(round(vec2(cos(a), sin(a)) * k * size)), ivec2(0), hi); vec3 v = at(q, zAt(q)) - c; float vv = dot(v, v), vn = dot(v, n) - 0.012 - 0.0022 * z, f = max(1.0 - vv / R2, 0.0); sum += f * f * max(vn, 0.0) / sqrt(vv + 1e-4) * (0.4 + k); }
    o = vec2(mix(clamp(1.0 - sum * 2.6 / float(TAPS), 0.0, 1.0), 1.0, smoothstep(50.0, 90.0, z)), z);
}
