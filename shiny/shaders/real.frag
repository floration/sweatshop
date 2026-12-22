#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
// lays the traced stone over the scene, or over the lit table. Colors purer than a screen can show are eased toward gray until they fit
layout(set = 1, binding = 0) uniform sampler2D acc;
layout(set = 1, binding = 2) uniform sampler2D table;
layout(location = 0) out vec4 o;
void main() {
    vec4 s = texelFetch(acc, ivec2(gl_FragCoord.xy), 0); if (u.tab.x > .5) { vec3 t = texelFetch(table, ivec2(gl_FragCoord.xy), 0).rgb; if (u.misc.w > 1.5 && u.misc.w < 2.5) t = toRGB(vec3(.827, 1., 3.7) * (inverse(SCREEN) * (t * WHITE))); s = vec4(s.rgb + t * (1. - min(s.a, 1.)), 1.); }   // the same candlelight adaptation the stone got
    if (s.a <= 0.) discard; vec3 c = s.rgb; float y = max(dot(c, vec3(.2126, .7152, .0722)), 0.), lo = min(c.r, min(c.g, c.b)); if (lo < 0.) c = mix(vec3(y), c, y / max(y - lo, 1e-6));
    c = max(c, 0.); float top = max(c.r, max(c.g, c.b)); c = mix(c, vec3(top), .55 * smoothstep(1.2, 14., top));   // a flash too bright to hold its color burns out toward white, as on film
    o = vec4(c, min(s.a, 1.));
}
