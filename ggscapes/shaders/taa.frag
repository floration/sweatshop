#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "passes.glsl"
// Smooth edges out of several frames. T0 this one, T1 its depth, T2 what there was until now
layout(set=1,binding=8) uniform Was { mat4 vp; vec4 moved; } was; // the last frame's view, how far the eye has come since; w: 1 there was one
layout(location=0) out vec4 o;
vec3 squeezed(vec3 c) { c = max(c, vec3(0)); return c/(1.0 + max(c.r, max(c.g, c.b))); } // so one glaring dot does not outweigh the rest
vec3 loose(vec3 c) { return c/max(1.0 - max(c.r, max(c.g, c.b)), 1e-3); }
vec3 ycc(vec3 c) { return vec3(dot(c, vec3(0.25,0.5,0.25)), c.r*0.5 - c.b*0.5, -0.25*c.r + 0.5*c.g - 0.25*c.b); }
vec3 rgb(vec3 y) { return vec3(y.x + y.y - y.z, y.x + y.z, y.x - y.y - y.z); }
vec3 sharp(vec2 uv) { // Catmull-Rom in five reads: the picture must not get softer each time it is moved
    vec2 n = vec2(textureSize(T2, 0)), p = uv*n, c = floor(p - 0.5) + 0.5, f = p - c;
    vec2 w0 = f*(-0.5 + f*(1.0 - 0.5*f)), w1 = 1.0 + f*f*(-2.5 + 1.5*f), w2 = f*(0.5 + f*(2.0 - 1.5*f)), w3 = f*f*(-0.5 + 0.5*f), w12 = w1 + w2;
    vec2 a = (c - 1.0)/n, b = (c + w2/w12)/n, d = (c + 2.0)/n;
    float k0 = w12.x*w0.y, k1 = w0.x*w12.y, k2 = w12.x*w12.y, k3 = w3.x*w12.y, k4 = w12.x*w3.y;
    return (textureLod(T2, vec2(b.x,a.y), 0.0).rgb*k0 + textureLod(T2, vec2(a.x,b.y), 0.0).rgb*k1 + textureLod(T2, b, 0.0).rgb*k2 + textureLod(T2, vec2(d.x,b.y), 0.0).rgb*k3 + textureLod(T2, vec2(b.x,d.y), 0.0).rgb*k4)/(k0 + k1 + k2 + k3 + k4);
}
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy), mx = textureSize(T0, 0) - 1;
    vec2 uv = gl_FragCoord.xy*q.size.xy;
    vec4 s = texelFetch(T0, p, 0);
    vec3 m = vec3(0), mm = vec3(0), lo = vec3(1e9), hi = vec3(-1e9);
    float near_ = 0.0;
    for (int i = 0; i < 9; i++) {
        ivec2 t = clamp(p + ivec2(i%3 - 1, i/3 - 1), ivec2(0), mx);
        vec3 c = ycc(squeezed(texelFetch(T0, t, 0).rgb));
        m += c;
        mm += c*c;
        lo = min(lo, c);
        hi = max(hi, c);
        near_ = max(near_, texelFetch(T1, t, 0).r);   // what stands in front takes its edge along
    }
    vec3 c = ycc(squeezed(s.rgb));
    if (was.moved.w < 0.5) { o = s; return; }
    m /= 9.0;
    vec3 dev = sqrt(max(mm/9.0 - m*m, vec3(0)))*1.25;
    vec3 ray = rayAt(uv + q.now.xy*0.5);              // where this lies without the shift
    vec4 w = near_ > 0.0 ? was.vp*vec4(ray*zOf(near_) + was.moved.xyz, 1) : was.vp*vec4(ray*1e6, 1);
    vec2 old = w.xy/w.w*0.5 + 0.5;
    if (w.w <= 0.0 || old.x < 0.0 || old.y < 0.0 || old.x > 1.0 || old.y > 1.0) { o = s; return; }
    vec3 h = clamp(ycc(squeezed(sharp(old))), max(lo, m - dev), min(hi, m + dev));
    float fast = length((old - uv)*vec2(textureSize(T0, 0))), k = mix(0.08, 0.20, clamp(fast/24.0, 0.0, 1.0));
    k = max(k, 1.0/(q.now.w + 1.0));
    o = vec4(loose(rgb(mix(h, c, k))), s.a);
}
