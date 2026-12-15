#version 450
// Composite: the slate bench, lit by the photon buffer (every traced ray drawn as a 1px additive line),
// a soft 3x3 to hide line aliasing, a spiral bloom, then a filmic-ish exposure curve.
layout(set = 0, binding = 0) uniform sampler2D lightTex;
layout(push_constant) uniform P { vec4 res; vec4 board; vec4 misc; vec4 tint; } pc;
layout(location = 0) out vec4 o;

float h12(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

void main() {
    vec2 fc = gl_FragCoord.xy;
    vec2 px = 1.0 / pc.res.xy;
    vec2 uv = fc * px;
    vec3 L = texture(lightTex, uv).rgb * 0.36;
    L += (texture(lightTex, uv + vec2(px.x, 0)).rgb + texture(lightTex, uv - vec2(px.x, 0)).rgb
        + texture(lightTex, uv + vec2(0, px.y)).rgb + texture(lightTex, uv - vec2(0, px.y)).rgb) * 0.16;
    vec3 G = vec3(0);
    float k = pc.res.y / 1080.0;
    for (int i = 0; i < 20; i++) {
        float a = float(i) * 2.39996;
        float r = (2.0 + float(i) * 1.5) * k;
        G += texture(lightTex, uv + vec2(cos(a), sin(a)) * r * px).rgb;
    }
    G /= 20.0;

    vec2 w = (fc - pc.board.xy) / pc.board.z;
    bool inb = w.x >= 0.0 && w.y >= 0.0 && w.x <= pc.board.w && w.y <= pc.board.w * 0.5625;
    vec3 base = pc.tint.rgb;
    vec2 g = abs(fract(w + 0.5) - 0.5) * pc.board.z;
    float gl = 1.0 - smoothstep(0.0, 1.1, min(g.x, g.y));
    vec2 g4 = abs(fract(w / 4.0 + 0.5) - 0.5) * pc.board.z * 4.0;
    float gl4 = 1.0 - smoothstep(0.0, 1.4, min(g4.x, g4.y));
    float n = h12(floor(fc * 0.5));
    vec3 col = base * (0.88 + 0.12 * n) + base * (gl * pc.tint.a + gl4 * pc.tint.a * 1.6);
    if (!inb) col *= 0.4;
    vec3 alb = vec3(0.56, 0.6, 0.66);
    col += L * alb + G * 0.5 + L * 0.25 * (gl + gl4);
    col *= pc.misc.x;
    col = 1.0 - exp(-col);
    vec2 q = uv - 0.5;
    col *= 1.0 - dot(q, q) * pc.misc.w;
    col *= pc.misc.z;
    col += (h12(fc + pc.res.z) - 0.5) / 255.0;
    o = vec4(col, 1.0);
}
