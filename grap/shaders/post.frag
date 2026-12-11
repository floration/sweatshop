#version 450
// The look of a 2001 console: glow bleeding off bright things, ghost trails from frame feedback,
// a soft interlace shimmer, and colour crushed to 5 bits a channel with an ordered dither.
layout(set=0,binding=0) uniform sampler2D scene; layout(set=0,binding=1) uniform sampler2D hist;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p;   // a: width, height, time, trail   b: flash, black, hurt, glow
layout(location=0) out vec4 acc; layout(location=1) out vec4 o;
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
void main() {
    vec2 f = gl_FragCoord.xy, res = p.a.xy; ivec2 px = ivec2(f);
    vec3 c = texelFetch(scene, px, 0).rgb;
    vec3 bl = vec3(0); float ws = 0.0;
    for (int y = -3; y <= 3; y++) for (int x = -3; x <= 3; x++) { vec2 d = vec2(x, y) * 2.6; float w = exp(-dot(d, d) / 40.0); vec3 s = texture(scene, (f + d) / res).rgb; bl += max(s - 0.5, 0.0) * w; ws += w; }
    c += bl / ws * 1.9;
    if (p.a.w > 0.0) { vec3 h = texture(hist, (f - (f - res*0.5)*0.006) / res).rgb; c = max(mix(c, h, p.a.w*0.3), h * p.a.w); }
    acc = vec4(c, 1);
    vec2 q = f/res - 0.5; float vig = 1.0 - smoothstep(0.3, 0.9, length(q*vec2(1.2, 1.0))) * 0.55;
    c *= vig; float l = dot(c, vec3(0.3, 0.59, 0.11)); c = mix(vec3(l), c, 1.18); c = c*1.08 - 0.015;
    c += vec3(1.0, 0.92, 0.85) * p.b.x * 0.35; c = mix(c, vec3(l*1.2, l*0.25, l*0.2), p.b.z*0.6);
    c *= 1.0 - 0.05*float((px.y + int(p.a.z*60.0)) & 1);
    float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0 - 0.5;
    c = floor(clamp(c, 0.0, 1.0)*31.0 + 0.5 + bay)/31.0;
    o = vec4(c*(1.0 - p.b.y), 1);
}
