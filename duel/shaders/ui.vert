#version 450
// Screen-space 2D: positions in pixels, misc.xy = framebuffer size.
// inN.x = 1: draw only every other pixel (a 1x1 checkerboard dither, see ui.frag)
// inN.y > 0: TV static (random grey per 2x2 pixel block, inN.y = the frame's noise seed), times the colour
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(location = 0) in vec3 inP;
layout(location = 1) in vec3 inN;
layout(location = 2) in vec4 inC;
layout(location = 3) in vec2 inUV;
layout(location = 0) out vec4 vC;
layout(location = 1) out vec2 vUV;
layout(location = 2) out float vDither;
layout(location = 3) out float vNoise;
layout(location = 4) out float vGrain;  // misc.z: film grain strength mixed into every element (the HUD)
void main() {
  vC = inC; vUV = inUV; vDither = inN.x; vNoise = inN.y; vGrain = pc.misc.z;
  gl_Position = vec4(inP.xy / pc.misc.xy * 2.0 - 1.0, 0.0, 1.0);
}
