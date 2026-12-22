#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {   // p: tilt-shift strength, evening, fade, 0
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float d = abs(uv.y - .52); float b = smoothstep(.22, .62, d) * p.x * 7.0 * (1.0 / px.y / 1080.0);
    vec4 s = texture(sceneTex, uv); if (b > .35) { float w = 1.0; for (int i = 1; i < 22; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 22.0) * b; vec4 t = texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px); t.rgb = min(t.rgb, vec3(4)); s += t; w += 1.0; } s /= w; }
    vec2 q = uv - vec2(.5, .42); float g = exp(-dot(q, q) * 3.2); vec3 day = mix(vec3(.018, .030, .032), vec3(.115, .150, .142), g), eve = mix(vec3(.010, .011, .020), vec3(.060, .055, .085), g);
    vec3 c = s.rgb + mix(day, eve, p.y) * (1.0 - clamp(s.a, 0.0, 1.0)); c *= 1.0 - .5 * smoothstep(.45, 1.0, length((uv - .5) * vec2(1.15, 1.0)) * 1.25); c = tone(c * 1.05) * (1.0 - p.z);
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 255.0; o = vec4(c, 1);
}
