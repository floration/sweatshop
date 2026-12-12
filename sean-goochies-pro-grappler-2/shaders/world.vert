#version 450
// PSX-style world vertex shader.
// Vertex snapping: clip-space xy is rounded to the internal render resolution's pixel grid (428x240).
// Affine mapping: the UVs are passed multiplied by w and w itself is passed alongside (both interpolated
// perspective-correct); dividing them in the fragment shader cancels the perspective correction, so the
// texture is interpolated linearly in screen space like the PS1 did.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUVL;
layout(location = 2) in vec4 inCol;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 res; vec4 cam; } pc;
// fog: start, end, affine amount, vertex snap size in pixels (0 = off)   res: viewport w, h
layout(location = 0) out vec2 uvP;
layout(location = 1) out vec3 uvA;
layout(location = 2) flat out float layer;
layout(location = 3) out vec4 col;
layout(location = 4) out float dist;
void main() {
    vec4 c = pc.vp * vec4(inPos, 1.0);
    if (pc.fog.w > 0.0 && c.w > 0.0) {
        vec2 grid = pc.res.xy * 0.5 / pc.fog.w;   // fog.w = 1: snap to the 428x240 pixel grid
        c.xy = round(c.xy / c.w * grid) / grid * c.w;
    }
    gl_Position = c;
    uvP = inUVL.xy;
    uvA = vec3(inUVL.xy * c.w, c.w);
    layer = inUVL.z;
    col = inCol;
    dist = length(inPos - pc.cam.xyz);
}
