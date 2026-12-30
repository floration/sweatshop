#version 460
layout(set = 0, binding = 0) uniform sampler2D a; layout(push_constant) uniform P { vec4 p[2]; } k;
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
void main() {
    vec2 px = k.p[0].xy; vec3 c = vec3(0);
    if (k.p[0].z < .5) { for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec4 t = texture(a, uv + vec2(x, y) * px * 1.4); vec3 s = min(t.rgb * clamp(t.a, 0., 1.), vec3(14)); float l = max(s.r, max(s.g, s.b)); c += s * max(l - 1.6, 0.) / max(l, .001); } c /= 9.; }
    else { float w = 0.; for (int i = -9; i <= 9; i++) { float g = exp(-float(i * i) / 26.); c += texture(a, uv + px * float(i) * 1.5).rgb * g; w += g; } c /= w; }
    o = vec4(c, 1);
}
