#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
// the workshop behind the bench, out of focus: a dark wall and a few soft lamps
void main() {
    vec2 p = uv * 2. - 1.; vec3 c = mix(vec3(.030, .036, .034), vec3(.012, .010, .010), smoothstep(-1., 1., p.y)); vec2 q = p * vec2(u.misc.y / u.misc.z, 1);
    for (int i = 0; i < 9; i++) { vec3 h = hash3(vec3(i, 3, 7)); vec2 a = vec2(h.x * 3.6 - 1.8, -h.y * 1.1 + .1); float r = .07 + .10 * h.z; c += mix(vec3(.30, .17, .06), vec3(.08, .15, .17), step(.6, h.y)) * smoothstep(r, r * .8, length(q - a)) * .35; }
    o = vec4(c, 1);
}
