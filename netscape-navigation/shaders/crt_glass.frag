#version 450
#extension GL_GOOGLE_include_directive : require
// The glass: drawn over the screen. It adds what it reflects (rgb) and lets the rest through (a), so it knows nothing about the screen.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

float soft(vec2 p, vec2 h, float s) { vec2 a = smoothstep(-h - s, -h + s, p) * smoothstep(h + s, h - s, p); return a.x * a.y; }
vec3 room(vec3 r) {                                                       // what is behind you, out of focus: a window with blinds, a lamp, a wall
    vec2 q = r.xy / max(r.z, 0.2);
    float w = soft(q - vec2(-0.47, -0.40), vec2(0.15, 0.19), 0.055), bars = 1.0 - 0.30 * smoothstep(0.020, 0.004, abs(q.x + 0.47)) - 0.30 * smoothstep(0.020, 0.004, abs(q.y + 0.40));
    float l = exp(-dot(q - vec2(0.62, -0.30), q - vec2(0.62, -0.30)) * 90.0);
    return mix(vec3(0.014, 0.013, 0.013), vec3(0.034, 0.032, 0.030), 0.5 - 0.5 * r.y) + vec3(0.62, 0.74, 1.0) * w * bars * 0.42 + vec3(1.0, 0.72, 0.42) * l * 0.55;
}
void main() {
    vec2 p = fromMiddle(gl_FragCoord.xy), b = tubeAt(p); float d = glassEdge(b);
    if (d > 0.02) { o = vec4(0, 0, 0, 1); return; }
    vec3 g = onGlass(p), n = normalize(vec3(g.xy, g.z)), at = g * m.tube.x - vec3(0, 0, m.tube.x), v = normalize(vec3(0, 0, m.tube.y) - at), r = reflect(-v, n);
    float c = clamp(dot(n, v), 0.0, 1.0), F = 0.045 + 0.955 * pow(1.0 - c, 5.0);
    float inside = sqrt(1.0 - (1.0 - c * c) / (1.52 * 1.52));                // the way through the glass is longer where you look at it from the side, and the glass is thicker there
    float way = (1.0 + 0.55 * dot(b, b) * 0.5) / inside - 1.0, rim = smoothstep(0.0, -0.045, d);
    o = vec4(room(r) * F * rim, (1.0 - F) * exp(-m.glow.w * way) * mix(0.55, 1.0, rim));
}
