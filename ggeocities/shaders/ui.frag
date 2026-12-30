#version 450
layout(set=0,binding=0) uniform sampler2D font;
layout(set=0,binding=1) uniform sampler2D thumbs;
layout(set=0,binding=2) uniform sampler2D view;
layout(location=0) in vec3 uv;
layout(location=1) in vec4 c;
layout(location=0) out vec4 o;
// uv.z: 0 plain, 1 text, 2 a small picture from the sheet, 3 a line with soft edges (uv.x across, uv.y its half width),
// 4 the big picture over a checkerboard, 5 a round dot (uv from -1 to 1, c.a below 0: a ring)
void main() {
    float a = c.a;
    vec3 k = c.rgb;
    if (uv.z > 4.5) {
        float r = length(uv.xy), e = fwidth(r);
        a = (1.0 - smoothstep(1.0 - e, 1.0, r)) * (c.a < 0.0 ? smoothstep(0.55 - e, 0.55, r) : 1.0) * abs(c.a);
    } else if (uv.z > 3.5) {
        vec4 v = textureLod(view, uv.xy, 0.0);
        vec2 q = floor(gl_FragCoord.xy / 12.0);
        k = clamp(v.rgb + (mod(q.x + q.y, 2.0) < 0.5 ? 0.13 : 0.17) * (1.0 - clamp(v.a, 0.0, 1.0)), 0.0, 1.0);
        a = 1.0;
    } else if (uv.z > 2.5) a *= clamp(uv.y + 0.5 - abs(uv.x), 0.0, 1.0);
    else if (uv.z > 1.5) k *= textureLod(thumbs, uv.xy, 0.0).rgb;
    else if (uv.z > 0.5) a *= textureLod(font, uv.xy, 0.0).r;
    o = vec4(k*a, a);
}
