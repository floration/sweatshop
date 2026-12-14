#version 450
// Bloom step 2: separable 9-tap gaussian using linear filtering (5 fetches).
layout(set = 0, binding = 0) uniform sampler2D src;
layout(push_constant) uniform PC { vec4 a; } pc;   // a.xy: texel step in the blur direction
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec2 d = pc.a.xy;
    vec3 c = texture(src, uv).rgb * 0.2270270270;
    c += (texture(src, uv + d * 1.3846153846).rgb + texture(src, uv - d * 1.3846153846).rgb) * 0.3162162162;
    c += (texture(src, uv + d * 3.2307692308).rgb + texture(src, uv - d * 3.2307692308).rgb) * 0.0702702703;
    o = vec4(c, 1.0);
}
