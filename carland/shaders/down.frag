#version 450
// One bloom step: a 13-tap filter that halves the picture. The first step keeps only what's brighter than white.
layout(set=0,binding=0) uniform sampler2D src;
layout(push_constant) uniform P { vec4 a; } p;   // a: source texel size xy, first step, exposure
layout(location=0) out vec4 o;
vec3 s(vec2 uv) { return texture(src, uv).rgb; }
void main() {
    vec2 t = p.a.xy; vec2 uv = gl_FragCoord.xy * 2.0 * t;
    vec3 c = s(uv) * 0.125;
    c += (s(uv + vec2(-1, -1) * t) + s(uv + vec2(1, -1) * t) + s(uv + vec2(-1, 1) * t) + s(uv + vec2(1, 1) * t)) * 0.125;
    c += (s(uv + vec2(-2, -2) * t) + s(uv + vec2(2, -2) * t) + s(uv + vec2(-2, 2) * t) + s(uv + vec2(2, 2) * t)) * 0.03125;
    c += (s(uv + vec2(-2, 0) * t) + s(uv + vec2(2, 0) * t) + s(uv + vec2(0, -2) * t) + s(uv + vec2(0, 2) * t)) * 0.0625;
    if (p.a.z > 0.5) {
        c = min(c * p.a.w, vec3(60.0));
        float l = max(c.r, max(c.g, c.b)); float k = max(l - 0.9, 0.0); k = k * k / (k + 0.6);
        c *= k / max(l, 1e-4);
    }
    o = vec4(c, 1.0);
}
