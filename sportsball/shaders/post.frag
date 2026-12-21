#version 450
// The look of a 2008 sports broadcast on a console: HDR bloom off the light towers (from a mip chain of the frame),
// a filmic curve, a slightly cool grade with warm highlights, a soft vignette and a whisper of grain.
layout(set=0,binding=0) uniform sampler2D scene;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; } p;   // a: width, height, time, bloom   b: flash, black, replay, mips
layout(location=0) out vec4 o;
vec3 aces(vec3 x) { return clamp((x*(2.51*x + 0.03))/(x*(2.43*x + 0.59) + 0.14), 0.0, 1.0); }
float h21(vec2 q) { return fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453); }
void main() {
    vec2 f = gl_FragCoord.xy, res = p.a.xy; vec2 uv = f / res;
    vec3 c = texelFetch(scene, ivec2(f), 0).rgb;
    vec3 bl = vec3(0); float mips = p.b.w; float wsum = 0.0;
    for (int i = 1; i <= 7; i++) { float l = float(i); if (l > mips - 1.0) break; vec2 px = exp2(l) / res;
        vec3 s = textureLod(scene, uv + vec2(-0.5,-0.5)*px, l).rgb + textureLod(scene, uv + vec2(0.5,-0.5)*px, l).rgb + textureLod(scene, uv + vec2(-0.5,0.5)*px, l).rgb + textureLod(scene, uv + vec2(0.5,0.5)*px, l).rgb;
        float w = 0.6 + l*0.25; bl += max(s*0.25 - 0.75, 0.0) * w; wsum += w; }
    if (wsum > 0.0) c += bl / wsum * p.a.w;
    c *= 1.05;
    c = aces(c);
    float l = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(l), c, 1.12);
    c = c * vec3(0.97, 1.0, 1.04) + vec3(0.03, 0.015, -0.01) * smoothstep(0.4, 1.0, l);
    vec2 q = uv - 0.5; float vig = 1.0 - smoothstep(0.35, 0.95, length(q*vec2(1.25, 1.0))) * 0.45; c *= vig;
    if (p.b.z > 0.0) { c = mix(c, vec3(l)*vec3(1.05,1.0,0.9), 0.35*p.b.z); c *= 1.0 - 0.06*p.b.z*float(int(f.y) & 1); }
    c += vec3(1.0, 0.97, 0.9) * p.b.x;
    c += (h21(f + fract(p.a.z)*vec2(91.0, 37.0)) - 0.5) * 0.025;
    o = vec4(clamp(c, 0.0, 1.0) * (1.0 - p.b.y), 1);
}
