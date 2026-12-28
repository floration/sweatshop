#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// pc.m.x: where from (-1: the picture itself), pc.m.y: 0 on the way down, 1 on the way up, pc.m.z: which old frame is the new one
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 oC;
vec3 src(vec2 u) { return pc.m.x < 0 ? min(textureLod(tHist[int(pc.m.z)], u, 0).rgb, vec3(24)) : textureLod(tBloom[int(pc.m.x)], u, 0).rgb; }
void main() {
    vec2 px = 1.0 / vec2(pc.m.x < 0 ? textureSize(tHist[0], 0) : textureSize(tBloom[int(pc.m.x)], 0));
    vec3 c = vec3(0);
    if (pc.m.y < .5) {
        for (int i = 0; i < 4; i++) { vec3 s = src(vUv + (vec2(i & 1, i >> 1) * 2 - 1) * px); if (pc.m.x < 0) s = max(s * FR.windv.z - .75, 0.0) / FR.windv.z; c += s * .25; }
    } else {
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) c += src(vUv + vec2(x, y) * px) * float((2 - abs(x)) * (2 - abs(y))) / 16.0;
        c *= .82;
    }
    oC = vec4(c, 1);
}
