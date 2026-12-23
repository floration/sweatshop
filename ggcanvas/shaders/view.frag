#version 460
// view.frag - the studio: canvas and palette under the lights of the scene.
#include "common.glsl"
#include "look.glsl"
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc;
#include "stone.glsl"
// Behind the easel: nothing but a soft gradient
vec3 sky(vec2 p) {
    const float y = p.y / g.scr.y; return mix(mix(vec3(0.735, 0.745, 0.835), vec3(0.850, 0.790, 0.840), smoothstep(0.0, 0.45, y)), vec3(0.945, 0.845, 0.800), smoothstep(0.35, 0.92, y)) + grain(p);
}
void main() {
    vec2 p = gl_FragCoord.xy; vec3 col; bool plain = pc.a.x > 0.5;
    // a piece of the picture for a file, starting at pixel pc.a.yz, with pc.a.w pixels to a cell each way
    if (plain) { near = pc.a.w > 1.5 ? 1.0 : 0.0; soften = 1.0 / pc.a.w; const vec2 c = (p + pc.a.yz) / pc.a.w; lean(c / Z); col = shade(c + vec2(g.reg[0].xy), 0); }
    else {
        vec2 c = (p - g.cv.yz) / g.cv.x, e = vec2(g.reg[0].zw - g.reg[0].xy) / Z, q = (p - g.pv.yz) / g.pv.x, pe = vec2(g.reg[1].zw - g.reg[1].xy) / Z;
        col = pow(sky(p), vec3(2.2)); float f = pe.x / 512.0; const bool fr = framed(); float sd = 1e9, cover = 0.0; vec2 w;
        if (fr) { // it stands off the wall by the depth of its bars, and its shadow falls away from the lamp
            const vec2 q0 = onSheet(c); sd = rimOf(q0, w); cover = clamp(0.5 - sd * g.cv.x, 0.0, 1.0);
            if (cover < 1.0) { const float D = max(g.fr[1].y, 12.0); vec2 to = g.light.xy / max(g.light.z, 0.25) * D * 0.8; to *= min(1.0, 70.0 * f / max(length(to), 1e-3)); const float s = 10.0 + 0.22 * D, a = rimOf(q0 + to, w), b = rimOf(q0 + to * 0.5, w); col *= 1.0 - 0.40 * (1.0 - smoothstep(-s, s, min(a, b) + 0.3 * s)); col *= 1.0 - 0.42 * exp(-max(sd, 0.0) / (4.0 + 0.13 * D)); }
            c = q0;
        } else { vec2 d = max(abs(c - e * 0.5 - vec2(10.0, 14.0) * 1.2 * f) - e * 0.5, 0.0); col *= 1.0 - 0.55 * exp(-length(d) / (26.0 * f)); cover = all(greaterThanEqual(c, vec2(0))) && all(lessThan(c, e)) ? 1.0 : 0.0; }
        if (g.light.w < 0.5) col *= vec3(0.16, 0.10, 0.34);
        if (cover > 0.0) { lean(c); col = mix(col, area(c * Z + vec2(g.reg[0].xy), 0, Z / g.cv.x), cover); }
        if (all(greaterThanEqual(q, vec2(0))) && all(lessThan(q, pe))) col = area(q * Z + vec2(g.reg[1].xy), 1, Z / g.pv.x);
    }
    o = vec4(encode(col), 1.0); o.rgb += (hash2(ivec2(p)) - 0.5) / 255.0;
}
