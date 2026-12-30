#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// light to picture: a lens that is sharp at one distance, glow round the lights, tone, dark corners, a little grain.
// p: blur behind menus, how much the lens blurs, fade, the distance that is sharp
float coc(float z) { return p.y * clamp((abs(z / p.w - 1.) - .13) * 2.6, 0., 1.); }
float shade(vec2 t) { vec2 h = 1. / vec2(textureSize(nearTex, 0)); float z = texture(nearTex, t).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(nearTex, t + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.05 + abs(q.y - z)); s += q.x * e; k += e; } return mix(.30, 1., s / k); }
void main() {
    vec2 px = 1.0 / vec2(textureSize(sceneTex, 0)); float sc = 1.0 / px.y / 1080.0, b = p.x * 14.0 * sc; vec3 c = texture(sceneTex, uv).rgb;
    c *= mix(shade(uv), 1., smoothstep(.8, 1.6, max(c.r, max(c.g, c.b))));
    float me = p.y > 0. ? coc(texture(nearTex, uv).g) * 11. * sc : 0.;
    if (b > .35 || me > .5) { float R = max(b, me), w = 1., jt = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))); int N = b > .35 ? 64 : 28; for (int i = 1; i < N; i++) { float a = float(i) * 2.39996 + (b > .35 ? jt * 6.2832 : jt * .8), r = sqrt((float(i) - .5) / float(N)) * R; vec2 t = uv + vec2(cos(a), sin(a)) * r * px; float k = b > .35 ? 1. : smoothstep(r * .5, r + .5, coc(texture(nearTex, t).g) * 11. * sc + .4); vec3 q = min(texture(sceneTex, t).rgb, vec3(5)); k *= 1. + .6 * max(q.r, max(q.g, q.b)); c += q * k; w += k; } c /= w; }
    vec3 glow = vec3(0); float wt = 0., j = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(.06711056, .00583715)))); for (int i = 0; i < 40; i++) { float r = (float(i) + j) / 40., a = float(i) * 2.39996 + j * 6.2832, w = (1. - r) * (1. - r) + .02; glow += max(min(texture(sceneTex, uv + vec2(cos(a), sin(a)) * r * 46. * sc * px).rgb, vec3(3)) - .70, 0.) * w; wt += w; } c += glow / wt * .50;
    c *= 1.12; float y = dot(c, vec3(.3, .59, .11)); c = mix(vec3(y), c, .92); c *= mix(vec3(.88, .97, 1.10), vec3(1.04, 1., .95), smoothstep(.0, .22, y));   // cool in the dark, warm in the light
    c = tone(c); vec2 v = uv - .5; c *= 1. - smoothstep(.12, .62, dot(v, v)) * .75; c *= 1. - p.z;
    vec2 q = gl_FragCoord.xy; float r1 = fract(52.9829189 * fract(dot(q, vec2(.06711056, .00583715)))), r2 = fract(52.9829189 * fract(dot(q + 61.7, vec2(.00583715, .06711056)))); o = vec4(c + (r1 + r2 - 1.) * 1.6 / 255., 1);
}
