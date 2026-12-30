#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    vec3 c = texture(sceneTex, uv).rgb;
    { vec2 h = 1. / vec2(textureSize(aoTex, 0)); float z = texture(aoTex, uv).g, s = 0., k = 0.; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) { vec2 q = texture(aoTex, uv + (vec2(x, y) - 1.5) * h).rg; float e = 1. / (.02 + abs(q.y - z)); s += q.x * e; k += e; } c *= mix(vec3(.13, .10, .26), vec3(1), s / k); }
    c *= 1.05; c = c * (1. + c * .18) / (1. + c * .62) * 1.22; c = enc(c); vec2 v = uv * 2. - 1.; float q = clamp(v.x * v.x * .7 + v.y * v.y * .6 - .25, 0., 1.); c *= 1. - .13 * q; c *= 1. - p.x;
    c += (ign(gl_FragCoord.xy) - .5) / 255.; o = vec4(c, 1);
}
