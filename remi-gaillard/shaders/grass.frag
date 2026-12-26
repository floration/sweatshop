#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(set = 0, binding = 3) uniform sampler2DArray texBlade;      // the scanned blades of touch-grass: color and shape
layout(set = 0, binding = 4) uniform sampler2DArray texBladeN;     // normal xy, roughness, thickness
layout(location = 0) in vec2 vUv;
layout(location = 1) in vec3 vCol;
layout(location = 2) in vec3 vShine;
layout(location = 3) flat in float vLayer;
layout(location = 4) in vec3 vPos;
layout(location = 0) out vec4 o;
void main() {
    vec4 t = texture(texBlade, vec3(vUv, vLayer)); float a = clamp((t.a - 0.5) / max(fwidth(t.a), 0.05) + 0.5, 0.0, 1.0);
    a = mix(a, 0.85, smoothstep(0.08, 0.60, fwidth(vUv.x)));      // a blade of only a pixel or two has no outline any more, only how much of it there is
    if (a <= 0.02) discard;
    vec4 n = texture(texBladeN, vec3(vUv, vLayer)); float grain = clamp(dot(t.rgb, vec3(0.3, 0.6, 0.1)) / 0.20, 0.5, 1.6), rib = 1.0 + (n.x - 0.5) * 0.9;      // only the scan's light and dark: the color is the fiber's
    o = vec4(screen(finish(vCol * mix(1.0, grain, 0.45) * rib + vShine * (1.3 - n.z * 0.6), vPos)), clamp(a, 0.0, 1.0));
}
