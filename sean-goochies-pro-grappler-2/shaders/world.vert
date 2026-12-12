#version 450
// PSX-style world vertex shader: vertex snapping to the low-res pixel grid ("jitter"),
// plus two copies of the UVs - one perspective-correct, one affine (noperspective) - that the
// fragment shader blends between. Affine UVs are what made PS1 textures swim and warp.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUVL;
layout(location = 2) in vec4 inCol;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 res; vec4 cam; } pc;
// fog: start, end, affine amount, jitter (pixel grid size)   res: w, h, dither on, color levels
layout(location = 0) out vec2 uvP;
layout(location = 1) noperspective out vec2 uvA;
layout(location = 2) flat out float layer;
layout(location = 3) out vec4 col;
layout(location = 4) out float dist;
void main() {
    vec4 c = pc.vp * vec4(inPos, 1.0);
    if (pc.fog.w > 0.0 && c.w > 0.05) {
        vec2 grid = pc.res.xy * 0.5 / pc.fog.w;
        c.xy = round(c.xy / c.w * grid) / grid * c.w;
    }
    gl_Position = c;
    uvP = inUVL.xy;
    uvA = inUVL.xy;
    layer = inUVL.z;
    col = inCol;
    dist = length(inPos - pc.cam.xyz);
}
