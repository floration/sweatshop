#version 450
#include "common.glsl"
layout(location = 0) in vec3 aP; layout(location = 1) in vec4 aN; layout(location = 2) in vec2 aUv; layout(location = 3) in vec4 aC; layout(location = 4) in uvec4 aM;   // color: path, sand, soil around 0.5; for water aUv.x is the depth, below zero on land. In the desert aUv.x, aC.a and aUv.y are how high the land stands towards the sun in the morning, at noon and in the evening
layout(location = 0) out vec3 vP; layout(location = 1) out vec3 vN; layout(location = 2) out vec4 vF; layout(location = 3) out float vD; layout(location = 4) out vec3 vR;
void main() {
    ivec2 k = ivec2(gl_InstanceIndex % 3, gl_InstanceIndex / 3); vP = aP; vP.xz += vec2(k.x == 2 ? -1 : k.x, k.y == 2 ? -1 : k.y) * 800.0;      // the squares of the desert stand where they are nearest to the camera, see Renderer::drawDunes
    vD = aUv.x; vR = vec3(aUv.x, (aC.a * 255.0 * 256.0 + float(aM.z)) / 65535.0, aUv.y); vN = aN.xyz; if (isAt(DESERT)) { vN.xz += vec2(aM.xy) / (256.0 * 127.0); vN.y = sqrt(max(1.0 - dot(vN.xz, vN.xz), 0.01)); } /* the dunes are so smooth that one would see the steps of a normal in bytes: what is behind the comma comes along */ vF = vec4(aC.rgb * 2.0 - 1.0, float(aM.w) / 255.0); gl_Position = u.vp * vec4(vP - u.cam.xyz, 1); }
