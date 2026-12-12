#version 450
// One shader pair for everything. mode (a.y): 0 lit world, 1 screen-space UI/sky, 2 glow (premultiplied, unlit)
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNrm;
layout(location = 2) in vec4 inCol;   // rgb, a = material: 1 lit, 0.5 water, 0 emissive (in UI: alpha)
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 sun; vec4 fog; vec4 cam; } pc;
layout(location = 0) out vec3 vN;
layout(location = 1) out vec4 vC;
layout(location = 2) out vec3 vW;
void main() {
    vec3 p = inPos;
    if (pc.a.y > 0.5 && pc.a.y < 1.5) { gl_Position = vec4(p.xy, 0.0, 1.0); }
    else {
        if (inCol.a > 0.25 && inCol.a < 0.75 && pc.a.y < 0.5) {   // water: a slow swell
            p.y += 0.035 * sin(p.x * 1.7 + pc.a.x * 1.3) * cos(p.z * 1.3 + pc.a.x * 0.9);
        }
        gl_Position = pc.vp * vec4(p, 1.0);
    }
    vN = inNrm; vC = inCol; vW = p;
}
