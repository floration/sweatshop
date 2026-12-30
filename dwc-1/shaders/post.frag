#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {   // p: blur, how much it just hurt, fade, 0
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float sc = 1.0 / px.y / 1080.0, b = p.x * 11.0 * sc; vec3 c = texture(sceneTex, uv).rgb, g = vec3(0); float w = 0.;
    // near shade, smoothed over its 4x4 pattern without crossing from one thing to the next
    { vec2 h = 1. / vec2(textureSize(thumbTex, 0)); float z = texture(thumbTex, uv).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(thumbTex, uv + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.02 + abs(q.y - z)); s += q.x * e; k += e; } float a = s / k; c *= mix(mix(vec3(.05, .055, .055), vec3(1), a), vec3(1), smoothstep(1.2, 2.4, dot(c, vec3(.3, .59, .11)))); }
    if (b > .35) { w = 1.; for (int i = 1; i < 28; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 28.0) * b; c += min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); w += 1.0; } c /= w; }
    w = 0.; for (int i = 1; i < 41; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 40.) * 40. * sc, q = 1.1 - float(i) / 40.; vec3 s = min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(2.2)); g += s * smoothstep(1.15, 2.0, dot(s, vec3(.3, .59, .11))) * q; w += q; } c += g / w * .30;
    float e = length((uv - .5) * vec2(1.15, 1.0)), v = smoothstep(.42 - .12 * p.y, 1.0, e * 1.25); c *= 1.0 - .30 * v; c = mix(c, vec3(.55, .02, .01), clamp(p.y, 0., 1.) * (v * .9 + .06));
    c = tone(c * 1.05); float l = dot(c, vec3(.3, .59, .11)); c = mix(vec3(l), c, 1.10); c = c * vec3(.985, 1.0, .965) + vec3(.008, .012, .010); c *= 1.0 - p.z;
    c += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - .5) / 255.0 * 4.; o = vec4(c, 1);
}
