#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Everything you can see through. Output is premultiplied: alpha 0 only adds light. n carries the pattern coordinates.
layout(location = 0) centroid in vec3 p; layout(location = 1) centroid in vec3 n; layout(location = 2) centroid in vec4 c; layout(location = 3) flat in uint m;
layout(location = 0) out vec4 o;
void main() {
    float t = u.misc.x; vec3 k = c.rgb; float a = c.a;
    if (m == 0u) { float d = length(n.xy); float g = exp(-d * d * 5) - 0.007; o = vec4(k * max(g, 0) * a * 3, 0); }   // spark
    else if (m == 1u) { // gate: a sheet of light, n.x along, n.y up 0..1, n.z how recently something passed
        float l = 0.5 + 0.5 * sin(n.y * 60 - t * 5), e = pow(clamp(1 - n.y, 0, 1), 2.5), w = 0.6 + 0.4 * sin(n.x * 5 + t * 1.5 + n.y * 4); float s = (0.10 + 0.10 * l * w + 0.55 * e + smoothstep(0.96, 1.0, n.y) * 0.9) * (1 + n.z * 2); o = vec4(k * s * a, 0.10 * a); }
    else if (m == 2u) { float e = pow(clamp(1 - n.y, 0, 1), 1.8), l = 0.75 + 0.25 * sin(n.x * 14 + t * 1.2) * sin(n.x * 5 - t); o = vec4(k * e * l * a, 0); }   // light rising from a basin
    else if (m == 3u) { float d = length(n.xy); o = vec4(k * a * smoothstep(n.z, n.z * 0.4, abs(d - 1 + n.z)) * 1.6, 0); }   // expanding ring
    else { float d = length(n.xy); vec2 q = n.xy; float s = exp(-abs(q.x) * 26) * exp(-abs(q.y) * 2.6) + exp(-abs(q.y) * 26) * exp(-abs(q.x) * 2.6) + exp(-d * 9); o = vec4(k * s * a * max(0, 1 - d), 0); }   // glint
}
