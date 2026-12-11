#version 450
// crisp hard pixels with a little glow, 6-bit ordered dither, white flash, red fail tint, black fade, and a
// speed-up warp that bends the screen when the tempo rises
layout(set=0,binding=0) uniform sampler2D scene; layout(set=0,binding=1) uniform sampler2D hist;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p;   // a: width, height, time, trail   b: flash, black, hurt, warp
layout(location=0) out vec4 acc; layout(location=1) out vec4 o;
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
void main() {
    vec2 f = gl_FragCoord.xy, res = p.a.xy; ivec2 px = ivec2(f);
    vec2 uv = f / res; float wp = p.b.w;
    if (wp > 0.0) { vec2 q = uv - 0.5; float r = length(q); uv = 0.5 + q * (1.0 - wp*0.25*sin(r*14.0 - p.a.z*12.0)*r); }
    vec3 c = texture(scene, uv).rgb;
    vec3 bl = vec3(0); float ws = 0.0;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { vec2 d = vec2(x, y) * 2.5; float w = exp(-dot(d, d) / 30.0); vec3 s = texture(scene, uv + d / res).rgb; bl += max(s - 0.8, 0.0) * w; ws += w; }
    c += bl / ws * 1.2;
    if (p.a.w > 0.0) { vec3 h = texture(hist, uv).rgb; c = mix(c, h, p.a.w*0.5); }
    acc = vec4(c, 1);
    vec2 q = f/res - 0.5; float vig = 1.0 - smoothstep(0.45, 0.95, length(q*vec2(1.2, 1.0))) * 0.3;
    c *= vig; float l = dot(c, vec3(0.3, 0.59, 0.11)); c = mix(vec3(l), c, 1.15);
    c += vec3(1.0) * p.b.x * 0.5; c = mix(c, vec3(l*1.1 + 0.25, l*0.2, l*0.25), p.b.z*0.55);
    float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5;
    c = floor(clamp(c, 0.0, 1.0)*63.0 + 0.5 + bay)/63.0;
    o = vec4(c*(1.0 - p.b.y), 1);
}
