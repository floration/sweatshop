#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {   // p: blur behind menus, 0, fade, 0
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float sc = 1.0 / px.y / 1080.0, b = p.x * 14.0 * sc; vec3 c = texture(sceneTex, uv).rgb;
    { vec2 h = 1. / vec2(textureSize(thumbTex, 0)); float z = texture(thumbTex, uv).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(thumbTex, uv + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.05 + abs(q.y - z)); s += q.x * e; k += e; } c *= mix(vec3(.30, .27, .34), vec3(1), s / k); }
    if (b > .35) { float w = 1.; for (int i = 1; i < 32; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 32.0) * b; c += min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); w += 1.0; } c /= w; }
    float e = length((uv - .5) * vec2(1.1, 1.0)); c *= 1.0 - .16 * smoothstep(.45, .95, e * 1.2);
    c = tone(c * .82); float l = dot(c, vec3(.3, .59, .11)); c = mix(vec3(l), c, 1.10); c *= 1.0 - p.z;
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 255.0 * 1.5; o = vec4(c, 1);
}
