#version 450
#extension GL_GOOGLE_include_directive : enable
#define NO_DEEP
#include "common.glsl"
#include "surface.glsl"
struct Inst { vec4 r0, r1, r2, tint, misc; };  // misc: material, how it moves, texel density, seed
layout(std430,set=0,binding=1) readonly buffer Insts { Inst I[]; };
layout(location=0) in vec3 pos0;
layout(location=1) in vec4 nrm;
layout(location=2) in vec4 col;
layout(location=0) out vec3 rel;
layout(location=1) out vec3 n;
layout(location=2) out vec3 lp;
layout(location=3) out vec4 c;         // the same all over a triangle, except where rust runs out
layout(location=4) flat out vec4 misc;
layout(location=5) flat out vec4 fl;   // glows, half size
layout(location=6) flat out vec3 ln;
layout(location=7) out vec3 tn;        // normal before bending
layout(location=8) out vec3 wp;        // where it is before bending
layout(location=9) flat out float upright;
layout(location=10) flat out int which;
vec3 moved(vec3 q, float code, float L, float seed, float s, vec2 at) { // what is alive moves. L: how big the model is. It looks toward +z
    float ph = fract(seed*0.137)*6.283 + seed, w = 9.0/sqrt(max(L*s, 0.05)), t = v.cam.w;
    if (code < 2.5) {                  // weeds sway, more toward their tips
        float a = clamp(q.y/L, 0.0, 1.0);
        a *= a*L*0.13;
        q.x += a*(sin(t*0.8 + ph + q.y/L*2.4) + 0.4*sin(t*1.9 + ph*2.0));
        q.z += a*0.8*sin(t*0.63 + ph*1.7 + q.y/L*2.0);
    } else if (code < 3.5) {           // a jellyfish: the bell closes and opens, the arms trail after it
        float up = q.y/L, b = sin(t*min(w*0.5, 3.0) + ph), bell = smoothstep(0.45, 0.70, up);
        q.xz *= 1.0 - bell*(1.0 - 0.6*smoothstep(0.7, 1.0, up))*0.17*b;
        q.y += bell*0.03*L*b;
        q.xz += (1.0 - bell)*(1.0 - up)*0.07*L*vec2(sin(t*1.1 + ph + up*6.0), cos(t*0.9 + ph + up*5.0));
    } else if (code < 4.5) {           // a fish
        float a = clamp(0.5 - q.z/L, 0.0, 1.0);
        q.x += L*(0.02 + 0.11*a*a)*sin(t*min(w, 14.0) + ph + q.z/L*5.0);
    } else if (code < 5.5) {           // wings
        float a = abs(q.x)/L;
        q.y += L*0.55*pow(a, 1.35)*sin(t*min(w*0.75, 16.0) + ph - a*2.2);
    } else if (code > 6.5) {           // flowers and grass in the wind: a gust that goes over the land, and a flutter
        float a = clamp(q.y/L, 0.0, 1.0), blow = min(v.misc.x, 6.0), g = t*(0.9 + 0.25*blow);
        a *= a*L*(0.006 + 0.020*blow)/(1.0 + 0.08*L);
        float gust = 0.6 + 0.4*sin(g*0.55 - at.x*0.09 - at.y*0.05);
        q.x += a*gust*(sin(g*1.7 + ph) + 0.35*sin(g*4.3 + ph*2.0 + q.y/L*2.0));
        q.z += a*gust*0.7*sin(g*1.3 + ph*1.6 + 1.0);
    } else {                           // a whale beats up and down
        float a = clamp(0.5 - q.z/L, 0.0, 1.0);
        q.y += L*(0.01 + 0.09*a*a)*sin(t*w*0.6 + ph + q.z/L*4.0);
    }
    return q;
}
void main() {
    Inst k = I[gl_InstanceIndex];
    vec3 s = vec3(length(vec3(k.r0.x,k.r1.x,k.r2.x)), length(vec3(k.r0.y,k.r1.y,k.r2.y)), length(vec3(k.r0.z,k.r1.z,k.r2.z)));
    vec3 pos = pos0;
    bool globe = k.misc.y > 7999.5;    // the Earth: globe.glsl
    if (k.misc.y > 1500.0 && !globe) pos = moved(pos, floor(k.misc.y/1000.0 + 1e-3), mod(k.misc.y, 1000.0), mod(k.misc.w, 977.0), s.y, vec2(k.r0.w, k.r2.w));
    vec3 w = vec3(dot(k.r0,vec4(pos,1)), dot(k.r1,vec4(pos,1)), dot(k.r2,vec4(pos,1)));
    globe = globe && col.a < 0.995;
    vec3 q = (globe ? normalize(pos - vec3(0, k.misc.z, 0)) : nrm.xyz)/(s*s);
    tn = vec3(dot(k.r0.xyz,q), dot(k.r1.xyz,q), dot(k.r2.xyz,q));
    n = tn;
    wp = w;
    rel = bend(w, n) - v.cam.xyz;
    if (nrm.w < 0.0) // wires and thin bars: never narrower than a pixel, or they would fall apart into dots
        rel += normalize(n)*max(0.0, length(rel)*v.misc.y*0.67 + nrm.w*0.5*s.y);
    lp = pos*s;
    ln = nrm.xyz;
    c = vec4(col.rgb*mix(k.tint.rgb, vec3(1), step(0.5, col.a)), col.a);
    if (globe) c.rgb = k.tint.rgb;     // the shader knows the color better
    else if (styled() && k.tint.w > 0.5) c.rgb = dyed(c.rgb);
    if (v.lk.y > 0.0 && k.misc.y > 6999.5 && !globe && k.misc.y < 7999.5 && !(nrm.w > 0.08 && nrm.w < 0.24)) { // little light gets down between the stalks
        float L = mod(k.misc.y, 1000.0)*s.y, up = max(lp.y, 0.0);
        c.rgb *= mix(1.0, 0.50 + 0.50*smoothstep(0.0, min(0.55*L, 0.45), up), v.lk.y*smoothstep(4.0, 1.5, L));
    }
    misc = k.misc;
    which = gl_InstanceIndex;
    fl = vec4(nrm.w, s*0.5);
    upright = k.r1.y < 0.0 ? -1.0 : 1.0;
    gl_Position = shiver(v.vp*vec4(rel,1));
}
