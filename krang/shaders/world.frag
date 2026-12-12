#version 450
layout(location = 0) in vec3 vN;
layout(location = 1) in vec4 vC;
layout(location = 2) in vec3 vW;
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 sun; vec4 fog; vec4 cam; } pc;
layout(location = 0) out vec4 outC;
void main() {
    float mode = pc.a.y;
    if (mode > 0.5 && mode < 1.5) { outC = vC; return; }   // UI: premultiplied already
    float dist = length(vW - pc.cam.xyz);
    float f = smoothstep(pc.a.z, pc.a.w, dist);
    if (mode > 1.5) { outC = vC * (1.0 - f); return; }    // glow
    vec3 n = normalize(vN);
    vec3 c = vC.rgb;
    float m = vC.a;
    if (m > 0.75) {
        float d = max(dot(n, pc.sun.xyz), 0.0);
        float hemi = 0.5 + 0.5 * n.y;
        c *= 0.34 + 0.26 * hemi + 0.62 * d;
    } else if (m > 0.25) {
        // sea: bands of light that drift, darker further out
        float t = pc.a.x;
        float w1 = sin(vW.x * 0.9 + vW.z * 0.35 + t * 0.8);
        float w2 = sin(vW.z * 1.4 - vW.x * 0.25 - t * 1.1);
        float glint = smoothstep(0.93, 1.0, w1 * w2);
        c = c * (0.93 + 0.07 * w1) + vec3(0.55, 0.75, 0.8) * glint * 0.22;
    }
    c = mix(c, pc.fog.rgb, f);
    outC = vec4(c, 1.0);
}
