#version 450
#extension GL_GOOGLE_include_directive : require
// The light picture, 48 x 36: color and (in a) brightness of the finished screen, before the glass. It lights everything around it.
// texA = the screen as it was just drawn, with its lines and its mask. texB = this picture before.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    const vec2 SIZE = vec2(48.0, 36.0); vec2 cell = m.pic.yy * LITBOX / SIZE, at = m.win.zw + m.pic.xy * 0.5 + (gl_FragCoord.xy / SIZE - 0.5) * m.pic.yy * LITBOX;
    int n = m.qual.x < 1.5 ? 4 : 8; float k = 1.0 / float(n); vec3 c = vec3(0);
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) {          // no two taps share a column or a row, so the stripes of the mask cannot tint the light
        vec2 s = (vec2(i, j) + (vec2(j, i) + 0.5) * k) * k - 0.5;
        c += textureLod(texA, (at + s * cell) / m.win.xy, 0.0).rgb;
    }
    c = min(c * k * k, vec3(16.0)); vec4 now = vec4(c, luma(c));
    o = m.lamp.x >= 1.0 ? now : mix(texelFetch(texB, ivec2(gl_FragCoord.xy), 0), now, m.lamp.x);
}
