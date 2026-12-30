#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "wall.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// what is behind the bench: the wall of the UI theme, or the workshop out of focus, a dark wall and a few soft lamps. Its alpha is 0 where it must not bloom
void main() {
    int mode = int(u.misc.w + .5); if (mode == 3) { o = vec4(vec3(.016), 1); return; }
    if (u.wt.w > .5) { o = vec4(untone(wallHere(uv) * wallLight(mode), uv), 0); return; }
    if (mode == 1) { o = vec4(mix(vec3(.17, .21, .25), vec3(.075, .080, .085), smoothstep(0., 1., uv.y)), 1); return; }
    vec2 p = uv * 2. - 1.; vec3 c = mix(vec3(.030, .036, .034), vec3(.012, .010, .010), smoothstep(-1., 1., p.y)); vec2 q = p * vec2(u.misc.y / u.misc.z, 1);
    for (int i = 0; i < 9; i++) { vec3 h = hash3(vec3(i, 3, 7)); vec2 a = vec2(h.x * 3.6 - 1.8, -h.y * 1.1 + .1); float r = .07 + .10 * h.z; c += mix(vec3(.30, .17, .06), vec3(.08, .15, .17), step(.6, h.y)) * smoothstep(r, r * .8, length(q - a)) * .35; }
    if (mode == 4) c = vec3(dot(c, vec3(.3))) * vec3(.42, .12, 1.);
    if (mode == 2) c = vec3(dot(c, vec3(.4))) * vec3(1.0, .50, .22);
    o = vec4(c, 1);
}
