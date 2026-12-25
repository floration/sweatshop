#version 450
#extension GL_GOOGLE_include_directive : require
// Pass 2, picture size: how much light the phosphor gives now. texA = the beam, texB = this pass one frame ago.
// The three phosphors fade at their own speed, green the slowest. The bright part is gone in a frame or two, the last few
// percent take much longer. keep is made from the time that really passed, so it looks the same at 60 and at 240 pictures a second.
#include "crt_common.glsl"
layout(location = 0) out vec4 o;

void main() {
    ivec2 p = ivec2(gl_FragCoord.xy); vec3 c = texelFetch(texA, p, 0).rgb;
    if (m.keep.w > 0.0) {
        vec3 old = texelFetch(texB, p, 0).rgb, slow = m.keep.w * vec3(0.98, 1.0, 0.95);   // nearly the same for all three, or the dark after a white picture turns green
        c = max(c, old * mix(max(slow, m.keep.rgb), m.keep.rgb, smoothstep(0.0, 0.022, old)));
    }
    o = vec4(c, 1);
}
