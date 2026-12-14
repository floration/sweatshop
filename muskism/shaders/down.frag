#version 450
// Bloom step 1: quarter-resolution downsample that keeps only what is brighter than 1.0 (HDR emissive).
layout(set = 0, binding = 0) uniform sampler2D src;
layout(push_constant) uniform PC { vec4 a; } pc;   // a.xy: source texel size, a.z: threshold
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
void main() {
    vec2 d = pc.a.xy;
    vec3 c = texture(src, uv + vec2(-d.x, -d.y)).rgb + texture(src, uv + vec2(d.x, -d.y)).rgb + texture(src, uv + vec2(-d.x, d.y)).rgb + texture(src, uv + vec2(d.x, d.y)).rgb;
    c *= 0.25;
    o = vec4(max(c - vec3(pc.a.z), vec3(0.0)), 1.0);
}
