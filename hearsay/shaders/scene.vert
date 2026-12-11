#version 450
// Everything in the room: the arena (identity transform) and the few things that move, placed by a yaw and a position.
layout(set = 0, binding = 0) uniform U { mat4 vp; vec4 cam; vec4 amb; vec4 lp[6]; vec4 lc[6]; vec4 pg[4]; vec4 pc[4]; vec4 info; uvec4 grid[8]; } u;
layout(push_constant) uniform P { vec4 xf; vec4 tint; } pc;
layout(location = 0) in vec3 ip;
layout(location = 1) in vec3 inr;
layout(location = 2) in vec3 ic;
layout(location = 3) in float im;
layout(location = 0) out vec3 wp;
layout(location = 1) out vec3 wn;
layout(location = 2) out vec3 col;
layout(location = 3) flat out float mat;
void main() {
    float c = cos(pc.xf.w), s = sin(pc.xf.w);
    vec3 p = vec3(c * ip.x - s * ip.z, ip.y, s * ip.x + c * ip.z) + pc.xf.xyz;
    wn = vec3(c * inr.x - s * inr.z, inr.y, s * inr.x + c * inr.z);
    wp = p; col = ic * pc.tint.rgb; mat = im;
    gl_Position = u.vp * vec4(p - u.cam.xyz, 1.0);
}
