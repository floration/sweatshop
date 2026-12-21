#version 450
#include "common.glsl"
layout(location = 0) in vec2 vUV;
layout(location = 1) in vec4 vC;
layout(location = 2) flat in uvec4 vM;
layout(location = 0) out vec4 o;
// mode 0 solid, 1 atlas texel (nearest), 2 distance-field text/icon, 3 atlas linear
void main() {
    vec4 c = vC; uint mode = vM.x;
    if (mode == 1u) c *= texelFetch(atlasN, ivec2(vUV), 0);
    else if (mode == 3u) c *= texture(atlasL, vUV / U.misc.zw);
    else if (mode == 2u) {
        float d = texture(atlasL, vUV / U.misc.zw).a;
        float thr = 0.5 - (float(vM.y) - 128.0) / 255.0 * 0.6;
        float soft = max(float(vM.z) / 255.0 * 0.5, 0.0) + fwidth(d) * 0.75;
        c.a *= smoothstep(thr - soft, thr + soft, d);
    }
    o = vec4(c.rgb * c.a, c.a);
}
