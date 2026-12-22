#version 460
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
layout(set = 1, binding = 0) uniform sampler2D src;
layout(push_constant) uniform Push { vec4 a; vec4 b; vec4 c; vec4 d; };   // a: texel size, first pass, strength
void main() {
    vec3 s = texture(src, uv).rgb * 4.0; for (int i = 0; i < 4; i++) { vec2 e = vec2(i & 1, i >> 1) * 2.0 - 1.0; s += texture(src, uv + e * a.xy).rgb * 2.0 + texture(src, uv + vec2(e.x, 0) * a.xy * 2.0 * float(i >> 1) + vec2(0, e.y) * a.xy * 2.0 * float(1 - (i >> 1))).rgb; }
    s /= 16.0; if (a.z > 0.5) { float l = max(s.r, max(s.g, s.b)); s = min(s, 12.0) * smoothstep(1.0, 2.2, l); } o = vec4(s * a.w, 1);
}
