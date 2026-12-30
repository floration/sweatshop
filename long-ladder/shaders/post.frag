#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// light to picture, the way OPERAND does it: corners darkened, glow, tone. p: blur behind menus, 0, fade, 0
void main() {
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float sc = 1.0 / px.y / 1080.0, b = p.x * 14.0 * sc; vec3 c = texture(sceneTex, uv).rgb;
    { vec2 h = 1. / vec2(textureSize(thumbTex, 0)); float z = texture(thumbTex, uv).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(thumbTex, uv + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.05 + abs(q.y - z)); s += q.x * e; k += e; } c *= mix(.30, 1., s / k); }
    if (b > .35) { float w = 1.; for (int i = 1; i < 32; i++) { float a = float(i) * 2.39996, r = sqrt(float(i) / 32.0) * b; c += min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * px).rgb, vec3(4)); w += 1.0; } c /= w; }
    vec3 glow = vec3(0); float wt = 0., j = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))); for (int i = 0; i < 24; i++) { float r = (float(i) + j) / 24., a = float(i) * 2.39996 + j * 6.2832, w = (1. - r) * (1. - r) + .02; glow += max(min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * 26. * sc * px).rgb, vec3(3)) - 1.05, 0.) * w; wt += w; } c += glow / wt * .60;
    c = tone(c * .60);   // its sun stands lower than ours, so there is more light here to take away
vec2 v = uv - .5; c *= 1. - dot(v, v) * .28; c *= 1. - p.z;
    vec2 q = gl_FragCoord.xy; float r1 = fract(52.9829189 * fract(dot(q, vec2(.06711056, .00583715)))), r2 = fract(52.9829189 * fract(dot(q + 61.7, vec2(.00583715, .06711056)))); o = vec4(c + (r1 + r2 - 1.) / 255., 1);
}
