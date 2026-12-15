#version 450
// "Sharp bilinear": nearest-neighbour look, but texel edges are antialiased so non-integer scales don't shimmer.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 outColor;
layout(binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { vec2 texSize; vec2 scale; } pc;
void main() {
    vec2 px = uv * pc.texSize;
    vec2 i = floor(px);
    vec2 f = px - i;
    f = clamp((f - 0.5) * pc.scale + 0.5, 0.0, 1.0);
    vec3 c = texture(tex, (i + f) / pc.texSize).rgb;
    outColor = vec4(c, 1.0);
}
