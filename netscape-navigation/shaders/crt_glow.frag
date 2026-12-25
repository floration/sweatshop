#version 450
#extension GL_GOOGLE_include_directive : require
// Passes 3 to 6: a wide blur in two steps, first across, then down, into smaller and smaller pictures. texA = what to blur.
#include "crt_common.glsl"
layout(push_constant) uniform PC { vec2 size, along, across; float sharp; } pc;   // size of the target; one step along the blur and to the side, in texture units
layout(location = 0) out vec4 o;

void main() {
    vec2 uv = gl_FragCoord.xy / pc.size; vec3 c = vec3(0); float w = 0.0;
    for (int i = -8; i <= 8; i++) {
        float k = exp(-pc.sharp * float(i * i)); w += k;
        vec2 p = uv + pc.along * float(i);
        c += k * 0.5 * (texture(texA, p + pc.across).rgb + texture(texA, p - pc.across).rgb);
    }
    o = vec4(c / w, 1);
}
