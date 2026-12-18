#version 450
// "sharp bilinear": each canvas pixel stays a solid block, only the one screen pixel on a block edge is blended,
// so any window scale (whole or fractional) looks crisp without uneven pixel widths
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { vec2 texSize; vec2 scale; } pc;
void main() {
    vec2 t = uv * pc.texSize;
    vec2 i = floor(t);
    vec2 f = clamp((fract(t) - 0.5) * pc.scale + 0.5, 0.0, 1.0);
    o = vec4(texture(tex, (i + f) / pc.texSize).rgb, 1.0);
}
