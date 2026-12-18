#version 450
// pixel perfect: the viewport is a whole-number multiple of the canvas and the sampler is NEAREST,
// so every canvas pixel becomes an exact square block - no filtering anywhere
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D tex;
void main() {
    o = vec4(texture(tex, uv).rgb, 1.0);
}
