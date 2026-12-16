#version 450
// Exposure, bloom, a radial speed blur, filmic tone map and a warm console-era grade.
layout(set=0,binding=0) uniform sampler2D img;
layout(set=0,binding=1) uniform sampler2D b0;
layout(set=0,binding=2) uniform sampler2D b1;
layout(set=0,binding=3) uniform sampler2D b2;
layout(set=0,binding=4) uniform sampler2D b3;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; } p;   // a: W H time fade   b: exposure bloom vignette saturation   c: flash rgb, amount   d: speed blur
layout(location=0) out vec4 o;
vec3 aces(vec3 x) { const float A = 2.51, B = 0.03, C = 2.43, D = 0.59, E = 0.14; return clamp((x * (A * x + B)) / (x * (C * x + D) + E), 0.0, 1.0); }
vec3 tent(sampler2D s, vec2 uv) {
    vec2 t = 1.0 / vec2(textureSize(s, 0));
    return (texture(s, uv + vec2(-t.x, -t.y) * 0.5).rgb + texture(s, uv + vec2(t.x, -t.y) * 0.5).rgb + texture(s, uv + vec2(-t.x, t.y) * 0.5).rgb + texture(s, uv + vec2(t.x, t.y) * 0.5).rgb) * 0.25;
}
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy); vec2 uv = gl_FragCoord.xy / p.a.xy; ivec2 mx = ivec2(p.a.xy) - 1;
    vec3 col = texelFetch(img, px, 0).rgb;
    if (p.d.x > 0.001) {   // speed blur: smear toward the centre, more at the edges
        vec2 dv = uv - vec2(0.5, 0.45); float k = p.d.x * smoothstep(0.08, 0.6, length(dv));
        vec3 acc = col; float w = 1.0;
        for (int i = 1; i < 8; i++) { vec2 q = uv - dv * k * float(i) * 0.03; acc += texelFetch(img, clamp(ivec2(q * p.a.xy), ivec2(0), mx), 0).rgb; w += 1.0; }
        col = acc / w;
    }
    col *= p.b.x;
    vec3 bl = tent(b0, uv) * 0.35 + tent(b1, uv) * 0.45 + tent(b2, uv) * 0.6 + tent(b3, uv) * 0.8;
    col += bl * p.b.y;
    col = aces(col);
    // grade: a touch of contrast, warm highlights, cool shadows
    float l = dot(col, vec3(0.299, 0.587, 0.114)); col = mix(vec3(l), col, p.b.w);
    col = col * col * (3.0 - 2.0 * col) * 0.25 + col * 0.75;
    col *= mix(vec3(0.82, 0.98, 1.08), vec3(1.1, 0.98, 0.84), smoothstep(0.08, 0.7, l));   // noir: teal shadows, amber light
    col = max(col - 0.012, 0.0) * 1.012;                                                     // crush the blacks a touch
    vec2 dv = uv - 0.5; col *= 1.0 - p.b.z * dot(dv, dv) * 1.6;
    col = mix(col, p.c.rgb, p.c.a);
    col *= 1.0 - p.a.w;
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    float g = fract(sin(dot(gl_FragCoord.xy + p.a.z * 61.0, vec2(12.9898, 78.233))) * 43758.5453);
    col += (g - 0.5) * (4.0 / 255.0);   // film grain
    o = vec4(clamp(col, 0.0, 1.0), 1.0);
}
