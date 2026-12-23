#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
// lays the traced stone over the scene, or over the lit table. Colors purer than a screen can show are eased toward gray until they fit
layout(set = 1, binding = 0) uniform sampler2D acc;
layout(set = 1, binding = 2) uniform sampler2D table;
layout(set = 1, binding = 8) uniform sampler2D smoothed;
layout(push_constant) uniform PC { float smoothing; } pc;
layout(location = 0) out vec4 o;
float depthHere() {   // set in jewelry, the stone has claws in front of it and metal behind: how far away is it at this pixel?
    int n = int(u.tab.w + .5); if (n < 1) return 0.; vec3 dw = normalize(u.camF.xyz + u.camR.xyz * ((2. * gl_FragCoord.x / u.misc.y - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * gl_FragCoord.y / u.misc.z) * u.camU.w)); float best = 1e9, side = 1e9, edge_ = 0.;
    for (int i = 0; i < n; i++) { loadStone(i); vec3 v = u.cam.xyz - center(); float t, off = length(cross(v, dw)) / (q.sell.w * q.info.w); if (enter(toLocal(v) / q.info.w, toLocal(dw), t) >= 0) best = min(best, t * q.info.w); if (off < side) { side = off; edge_ = -dot(v, dw); } }
    float w = (best < 1e8 ? best : edge_) * dot(dw, u.camF.xyz); return clamp((80. / 79.9) * (1. - .1 / w), 0., 1.);   // the outermost pixels only graze the stone, so they take the depth of its middle
}
void main() {
    vec4 s = texelFetch(acc, ivec2(gl_FragCoord.xy), 0); if (pc.smoothing > 0. && s.a > .02) s.rgb = mix(s.rgb, texelFetch(smoothed, ivec2(gl_FragCoord.xy), 0).rgb * s.a, pc.smoothing); if (u.tab.x > .5) { vec3 t = texelFetch(table, ivec2(gl_FragCoord.xy), 0).rgb; if (u.misc.w > 1.5 && u.misc.w < 2.5) t = toRGB(vec3(.827, 1., 3.7) * (inverse(SCREEN) * (t * WHITE))); s = vec4(s.rgb + t * (1. - min(s.a, 1.)), 1.); }   // the same candlelight adaptation the stone got
    if (s.a <= 0.) discard; vec3 c = s.rgb; float y = max(dot(c, vec3(.2126, .7152, .0722)), 0.), lo = min(c.r, min(c.g, c.b)); if (lo < 0.) c = mix(vec3(y), c, y / max(y - lo, 1e-6));
    c = max(c, 0.); float top = max(c.r, max(c.g, c.b)); c = mix(c, vec3(top), .55 * smoothstep(1.2, 14., top));   // a flash too bright to hold its color burns out toward white, as on film
    o = vec4(c, min(s.a, 1.)); gl_FragDepth = depthHere();
}
