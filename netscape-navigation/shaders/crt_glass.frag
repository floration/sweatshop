#version 450
#extension GL_GOOGLE_include_directive : require
// The glass in front of the screen: what gets through it, and what it reflects. texA = the screen, texB = the baked glass:
// rgb is the light that comes from its surface, a is how much of the screen it lets through.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    vec4 g = texture(texB, gl_FragCoord.xy / m.win.xy);
    vec3 c = texelFetch(texA, ivec2(gl_FragCoord.xy), 0).rgb;
    if (m.qual.w > 0.5) { o = vec4(c, 1); return; }                         // the self test takes the glass off
    o = vec4(c * g.a * mix(vec3(1.0), vec3(0.955, 1.0, 0.950), m.glow.w) + g.rgb, 1);
}
