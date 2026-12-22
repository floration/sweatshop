#version 450
// Antialiased signed-distance shapes. prm.x picks one:
//   0 flat, 2 disc, 3 ring or arc (inner ratio, start angle, sweep), 4 soft glow, 5 round shadow (where it starts to fade), 6 arc that fades towards its start,
//   8 capsule (radius, half size), 10 rounded box with a border in the second color, 13 the map's dot grid (spacing, offset),
//   20 a letter (uv is in atlas pixels)
// Angles are clock angles: 0 is up, clockwise.
layout(set = 0, binding = 0) uniform sampler2D font;
layout(push_constant) uniform P { vec4 res; vec4 skyTop; vec4 skyBot; vec4 sun; } p;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 2) flat in vec4 col2;
layout(location = 3) flat in vec4 prm;
layout(location = 0) out vec4 o;

const float TAU = 6.28318530718;
float box(vec2 q, vec2 b, float r) { vec2 d = abs(q) - b + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }

void main() {
    int t = int(prm.x + 0.5);
    float a = 1.0;
    vec3 c = col.rgb;
    if (t == 13) {
        vec2 q = gl_FragCoord.xy - prm.zw;
        vec2 d = (fract(q / prm.y + 0.5) - 0.5) * prm.y;
        vec2 big = (fract(q / (prm.y * 5.0) + 0.5) - 0.5) * prm.y * 5.0;
        float r = length(big) < prm.y * 0.5 ? 1.9 * p.res.w : 1.0 * p.res.w;
        a = clamp(r - length(d) + 0.5, 0.0, 1.0);
        c = mix(col2.rgb, col.rgb, a); o = vec4(c, 1.0); return;
    }
    if (t == 20) { a = textureLod(font, uv / vec2(textureSize(font, 0)), 0.0).r * col.a; o = vec4(c * a, a); return; }
    float R = 1.0 / max(length(vec2(dFdx(uv.x), dFdy(uv.x))), 1e-6);
    float r = length(uv);
    if (t == 2) a = clamp((1.0 - r) * R + 0.5, 0.0, 1.0);
    else if (t == 3 || t == 6) {
        a = clamp(min(1.0 - r, r - prm.y) * R + 0.5, 0.0, 1.0);
        if (prm.w < TAU - 0.001) {
            float g = atan(uv.x, -uv.y) - prm.z; g -= floor(g / TAU) * TAU;
            float over = g > prm.w ? min(g - prm.w, TAU - g) : -min(g, prm.w - g);
            a *= clamp(0.5 - over * r * R, 0.0, 1.0);
            if (t == 6) a *= g > prm.w ? (g - prm.w < TAU - g ? 1.0 : 0.0) : pow(g / prm.w, 1.7);
        }
    }
    else if (t == 5) { a = 1.0 - smoothstep(prm.y, 1.0, r); a *= a; }
    else if (t == 4) { a = max(0.0, 1.0 - r); a = a * a; }
    else if (t == 8) a = clamp(0.5 - box(uv * prm.zw, prm.zw, prm.y), 0.0, 1.0);
    else if (t == 10) {
        float d = box(uv * prm.zw, prm.zw, prm.y);
        a = clamp(0.5 - d, 0.0, 1.0);
        c = mix(c, col2.rgb, col2.a * clamp(d + p.res.w + 0.5, 0.0, 1.0));
    }
    a *= col.a;
    o = vec4(c * a, a);
}
