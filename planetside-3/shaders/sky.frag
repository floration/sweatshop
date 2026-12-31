#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 D;
layout(location = 0) out vec4 o;
// a moon that hangs low and pale in the daylight
void moon(inout vec3 c, vec3 d, vec3 at, float size, vec3 tint) {
    float k = dot(d, at);
    if (k < cos(size * 1.05)) return;
    vec3 r = normalize(cross(at, vec3(0, 1, 0))), u = cross(r, at);
    vec2 q = vec2(dot(d, r), dot(d, u)) / sin(size);
    float l = length(q);
    if (l > 1.02) return;
    vec3 n = normalize(r * q.x + u * q.y - at * sqrt(max(1. - l * l, 0.)));
    float lit = smoothstep(-.10, .55, dot(n, g.sun.xyz));
    float cr = fbm(n * 3.2 + 4.) * .6 + smoothstep(.55, .62, noise(n * 6.)) * .22;
    c = mix(c, mix(c * 1.04, tint * (.62 + .5 * cr) + .12, lit), smoothstep(1.02, .985, l) * .85);
}
void main() {
    vec3 d = normalize(D);
    if (studio()) {
        o = vec4(mix(vec3(.10, .105, .115), vec3(.26, .27, .29), smoothstep(-.5, .6, d.y)), 1);
        return;
    }
    vec3 c = skyBase(vec3(d.x, max(d.y, 0.), d.z));
    moon(c, d, normalize(vec3(-.62, .30, .72)), .115, vec3(.92, .84, .74));
    moon(c, d, normalize(vec3(-.36, .47, .80)), .038, vec3(.72, .86, .88));
    if (d.y > .015) { // long torn streaks of cloud, high up
        vec2 p = d.xz / (d.y + .08) * 1.15 + g.cam.w * .0022;
        float s = fbm(vec3(p.x * .9 + p.y * .35, p.y * 2.6 - p.x * .5, 1.)) * .65 + fbm(vec3(p * vec2(2.4, 6.) + 11., 4.)) * .35;
        float k = smoothstep(.50, .74, s) * smoothstep(.015, .16, d.y);
        float sun = pow(max(dot(d, g.sun.xyz), 0.), 5.);
        c = mix(c, mix(vec3(.95, .86, .77), g.sunCol.rgb * 1.1, sun), k * .62);
    }
    float s = dot(d, g.sun.xyz);
    c += g.sunCol.rgb * smoothstep(.99955, .99985, s) * 14.;
    o = vec4(c, 1);
}
