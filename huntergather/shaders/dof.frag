#version 450
#extension GL_GOOGLE_include_directive : require
// Half size: every point gathers its neighbors whose blur reaches it. Alpha says how much of this replaces the sharp picture
#include "common.glsl"
#include "lens.glsl"
layout(location = 0) out vec4 o;
void main() {
    vec2 size = u.dof.zw, px = min(gl_FragCoord.xy * 2.0, size - 0.5); float z0 = depthAt(px), b0 = abs(blurAt(z0, px)), R = b0;
    for (int i = 0; i < 12; i++) { float a = float(i) * 0.5236; vec2 p = clamp(px + vec2(cos(a), sin(a)) * u.dof.y * (i % 2 == 0 ? 1.0 : 0.5), vec2(0.5), size - 0.5); float b = blurAt(depthAt(p), p); if (b < 0.0) R = max(R, -b); }      // something blurred in front may spill over this point
    vec3 sum = lin(texture(sharpTex, px / size).rgb); float ws = 1.0, over = 0.0; if (R < 0.4) { o = vec4(enc(sum), 0.0); return; }
    const int N = 56;
    for (int i = 0; i < N; i++) {
        float d = sqrt((float(i) + 0.5) / float(N)) * R, a = float(i) * 2.399963; vec2 p = clamp(px + vec2(cos(a), sin(a)) * d, vec2(0.5), size - 0.5); float z = depthAt(p), b = blurAt(z, p), r = abs(b);
        if (z > z0 * 1.03) r = min(r, b0);      // what lies behind does not spread over what is in front
        float w = clamp((r - d) * 0.7 + 0.9, 0.0, 1.0); vec3 c = lin(texture(sharpTex, p / size).rgb); float l = dot(c, vec3(0.3, 0.59, 0.11)); if (b < 0.0 && z < z0 * 0.97) over += w; w *= 1.0 + 2.0 * l * l; sum += c * w; ws += w;
    }
    o = vec4(enc(sum / ws), max(smoothstep(0.4, 2.0, b0), clamp(over / float(N) * 2.0, 0.0, 1.0)));
}
