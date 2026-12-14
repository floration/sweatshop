#version 450
// One shader pair for everything. mode (a.y): 0 lit world, 1 screen-space UI/sky, 2 glow (premultiplied, unlit)
// The look is a 1990s console's: vertices snap to the low-res pixel grid, and the procedural patterns are
// interpolated without perspective, so surfaces swim a little as the camera moves.
layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNrm;
layout(location = 2) in vec4 inCol;   // rgb, a = material: >=1 lit (1 plain, 2 grass, 3 dirt, 4 stone, 5 wood, 6 leaves, 7 cloth), 8 map paper, 9 holo map, 0.5 water, 0 emissive
layout(push_constant) uniform PC { mat4 vp; vec4 a; vec4 sun; vec4 fog; vec4 cam; } pc;   // sun.w, fog.w: viewport size in pixels
layout(location = 0) out vec3 vN;
layout(location = 1) out vec4 vC;
layout(location = 2) out vec3 vW;
layout(location = 3) noperspective out vec3 vA;
void main() {
    vec3 p = inPos;
    if (pc.a.y > 0.5 && pc.a.y < 1.5) { gl_Position = vec4(p.xy, 0.0, 1.0); }
    else {
        if (inCol.a > 0.25 && inCol.a < 0.75 && pc.a.y < 0.5) {   // water: a slow swell
            p.y += 0.06 * sin(p.x * 0.7 + pc.a.x * 1.3) * cos(p.z * 0.6 + pc.a.x * 0.9);
        }
        vec4 cp = pc.vp * vec4(p, 1.0);
        vec2 res = vec2(pc.sun.w, pc.fog.w) * 0.5;
        if (cp.w > 0.05 && res.x > 0.0) cp.xy = floor(cp.xy / cp.w * res + 0.5) / res * cp.w;   // snap to the pixel grid
        gl_Position = cp;
    }
    vN = inNrm; vC = inCol; vW = p; vA = p;
}
