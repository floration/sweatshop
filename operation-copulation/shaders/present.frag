#version 450
// "Sharp bilinear": every screen pixel samples the centre of its canvas texel, except the thin
// strip (half a screen pixel) at a texel's edge, which blends with the neighbour so fractional
// scales don't shimmer. At whole-number scales the result is exactly nearest-neighbour.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;
layout(binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { vec2 texSize; vec2 scale; } pc;
void main() {
    vec2 px = uv * pc.texSize;
    vec2 i = floor(px);
    vec2 d = px - i - 0.5;
    vec2 region = max(vec2(0.0), 0.5 - 0.5 / pc.scale);
    vec2 f = (d - clamp(d, -region, region)) * pc.scale + 0.5;
    vec3 c = texture(tex, (i + f) / pc.texSize).rgb;
    outColor = vec4(c, 1.0);
}
