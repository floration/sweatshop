#version 460
// view.frag - the studio: canvas and palette under the lights of the scene.
#include "common.glsl"
#include "look.glsl"
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc;
void main() {
    vec2 p = gl_FragCoord.xy; vec3 col; bool plain = pc.a.x > 0.5;
    // a piece of the picture for a file, starting at pixel pc.a.yz, with pc.a.w pixels to a cell each way
    if (plain) { near = pc.a.w > 1.5 ? 1.0 : 0.0; col = shade((p + pc.a.yz) / pc.a.w + vec2(g.reg[0].xy), 0); }
    else {
        vec2 c = (p - g.cv.yz) / g.cv.x, e = vec2(g.reg[0].zw - g.reg[0].xy) / Z, q = (p - g.pv.yz) / g.pv.x, pe = vec2(g.reg[1].zw - g.reg[1].xy) / Z;
        // neutral grey wall, the colour painters pick so it does not fool the eye
        col = vec3(0.165, 0.163, 0.16) * (1.0 - 0.25 * length(p / g.scr.xy - vec2(0.45, 0.4)));
        float f = pe.x / 512.0; vec2 d = max(abs(c - e * 0.5 - vec2(10.0, 14.0) * 1.2 * f) - e * 0.5, 0.0); col *= 1.0 - 0.55 * exp(-length(d) / (26.0 * f)); if (g.light.w < 0.5) col *= vec3(0.16, 0.10, 0.34);
        if (all(greaterThanEqual(c, vec2(0))) && all(lessThan(c, e))) col = area(c * Z + vec2(g.reg[0].xy), 0, Z / g.cv.x);
        if (all(greaterThanEqual(q, vec2(0))) && all(lessThan(q, pe))) col = area(q * Z + vec2(g.reg[1].xy), 1, Z / g.pv.x);
    }
    o = vec4(encode(col), 1.0); o.rgb += (hash2(ivec2(p)) - 0.5) / 255.0;
}
