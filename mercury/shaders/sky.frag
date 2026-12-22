#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The backdrop: a deep gradient with slow silk ribbons, dust, and a soft light behind the board.
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    float t = u.misc.x, asp = pc.a.x; vec2 p = uv; vec3 c = mix(u.thB.rgb * 1.15, u.thA.rgb, smoothstep(0.0, 1.0, length((p - vec2(0.62, 0.30)) * vec2(0.9, 1.15))));
    c += u.thC.rgb * 0.05 * exp(-dot((p - vec2(0.5, 0.42)) * vec2(1.6, 2.6), (p - vec2(0.5, 0.42)) * vec2(1.6, 2.6)));
    for (int i = 0; i < 7; i++) {
        float k = float(i), x = p.x * asp;
        float y = 0.60 + 0.012 * k + (0.075 + 0.006 * k) * sin(x * 1.55 + t * 0.21 + k * 0.23) + 0.035 * sin(x * 3.3 - t * 0.33 + k * 0.42) + 0.012 * sin(x * 7.1 + t * 0.5 + k * 0.9);
        float d = p.y - y, th = 0.0016 + 0.0012 * (1 + sin(x * 2.2 + k * 1.3 + t * 0.4)); float crest = 0.45 + 0.55 * sin(x * 1.9 - t * 0.27 + k * 0.8);
        c += u.thC.rgb * exp(-abs(d) / th) * 0.10 * crest; c += u.thC.rgb * (d > 0 ? exp(-d * 13) : exp(d * 90)) * 0.020 * (0.6 + 0.4 * crest);
    }
    for (int i = 0; i < 2; i++) { vec2 q = p * vec2(asp, 1) * (9.0 + 7.0 * float(i)) + vec2(t * 0.09, -t * (0.05 + 0.03 * float(i))); vec2 id = floor(q), f = fract(q) - 0.5; float h = hash(id + float(i) * 37); vec2 off = (vec2(hash(id + 5), hash(id + 9)) - 0.5) * 0.7; float d = length(f - off); c += u.thC.rgb * smoothstep(0.045, 0.0, d) * step(0.80, h) * (0.5 + 0.5 * sin(t * (0.6 + h) + h * 60)) * 0.35; }
    o = vec4(max(c, 0), 1);
}
