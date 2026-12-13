#version 450
// PSX-style world vertex shader (same as Pro Grappler 2, plus the extra channel).
// Vertex snapping: clip-space xy is rounded to the 428x240 pixel grid.
// Affine mapping: UVs are passed multiplied by w and w alongside; dividing them in the fragment shader
// cancels perspective correction, so textures interpolate linearly in screen space like the PS1.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inUVL;
layout(location = 2) in vec4 inCol;
layout(location = 3) in vec4 inExt;   // specular, opacity, glow
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 res; vec4 cam; } pc;
layout(location = 0) out vec2 uvP;
layout(location = 1) out vec3 uvA;
layout(location = 2) flat out float layer;
layout(location = 3) out vec4 col;
layout(location = 4) out float dist;
layout(location = 5) out vec4 ext;
void main() {
    vec4 c = pc.vp * vec4(inPos, 1.0);
    if (pc.fog.w > 0.0 && c.w > 0.0) {
        vec2 grid = pc.res.xy * 0.5 / pc.fog.w;
        c.xy = round(c.xy / c.w * grid) / grid * c.w;
    }
    gl_Position = c;
    uvP = inUVL.xy;
    uvA = vec3(inUVL.xy * c.w, c.w);
    layer = inUVL.z;
    col = inCol;
    ext = inExt;
    dist = length(inPos - pc.cam.xyz);
}
