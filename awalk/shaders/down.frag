#version 460
layout(set = 0, binding = 0) uniform sampler2D src; layout(location = 0) in vec2 q; layout(location = 0) out vec4 o;
layout(push_constant) uniform P { vec4 a; } pc;   // source texel, first step, exposure
void main() {
    vec2 uv = q * 0.5 + 0.5, t = pc.a.xy; vec3 c = texture(src, uv).rgb * 4.0;
    c += texture(src, uv + t * vec2(-1.5, -1.5)).rgb * 2.0 + texture(src, uv + t * vec2(1.5, -1.5)).rgb * 2.0 + texture(src, uv + t * vec2(-1.5, 1.5)).rgb * 2.0 + texture(src, uv + t * vec2(1.5, 1.5)).rgb * 2.0;
    c += texture(src, uv + t * vec2(-3.0, 0.0)).rgb + texture(src, uv + t * vec2(3.0, 0.0)).rgb + texture(src, uv + t * vec2(0.0, -3.0)).rgb + texture(src, uv + t * vec2(0.0, 3.0)).rgb; c /= 16.0;
    if (pc.a.z > 0.5) { c = min(max(c, vec3(0.0)), vec3(30.0)); float l = max(c.r, max(c.g, c.b)) * pc.a.w; c *= smoothstep(0.75, 2.2, l); }
    o = vec4(c, 1.0);
}
