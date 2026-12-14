#version 450
layout(set=0,binding=0) uniform sampler2D scene;
// a: res, time, glitch (the watcher is near)   b: blackout, gradient map, posterize levels, dither on
// c: contrast, brightness, tape wobble, white flash   d: red wash, -, -, -
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; } p;
layout(location=0) out vec4 o;
float h(vec2 q, float t) { uvec2 u = uvec2(q); uint x = u.x*1597334677u ^ u.y*3812015801u ^ uint(t*60.0)*2798796415u; x ^= x>>15; x *= 0x85ebca6bu; x ^= x>>13; return float(x>>8)/16777216.0; }
const float B[16] = float[](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
vec3 g4(vec3 a, vec3 b, vec3 c, vec3 d, float t) { t = clamp(t,0.0,1.0)*3.0; return t < 1.0 ? mix(a,b,t) : t < 2.0 ? mix(b,c,t-1.0) : mix(c,d,t-2.0); }
vec3 gradient(int i, float t) {
    if (i == 1) return g4(vec3(0.02,0.03,0.02), vec3(0.06,0.22,0.08), vec3(0.30,0.70,0.25), vec3(0.85,1.00,0.70), t);   // night vision
    if (i == 2) return g4(vec3(0.08,0.05,0.03), vec3(0.35,0.22,0.12), vec3(0.72,0.56,0.38), vec3(0.98,0.92,0.80), t);   // sepia
    if (i == 3) return g4(vec3(0.0), vec3(0.15,0.0,0.0), vec3(0.85,0.10,0.05), vec3(1.0,0.95,0.90), t);                 // blood
    if (i == 4) return g4(vec3(0.02,0.03,0.08), vec3(0.10,0.22,0.45), vec3(0.45,0.70,0.90), vec3(0.95,0.98,1.00), t);   // cold
    return vec3(clamp(t,0.0,1.0));                                                                                   // mono
}
void main() {
    vec2 f = gl_FragCoord.xy; vec2 res = p.a.xy; float t = p.a.z, gl = p.a.w;
    vec2 s = f;
    // tape wobble + the watcher's interference: whole lines slip sideways
    float line = floor(f.y);
    float slip = (h(vec2(3.0, line), t) - 0.5)*gl*gl*28.0*step(1.0 - gl*0.6, h(vec2(7.0, floor(f.y/6.0)), t));
    slip += sin(f.y*0.05 + t*2.0)*p.c.z*1.5;
    s.x += slip;
    float band = fract(t*0.13); if (gl > 0.05 && abs(f.y/res.y - band) < 0.02) s.x += 6.0*gl;
    ivec2 px = ivec2(clamp(s, vec2(0.0), res - 1.0));
    vec4 sc = texelFetch(scene, px, 0); vec3 c = sc.rgb; bool keep = sc.a < 0.5;   // keep: glowing eyes ignore the gradient map
    if (gl > 0.01) {   // colour channels pull apart
        float sh = 1.0 + gl*3.0;
        c.r = texelFetch(scene, ivec2(clamp(s + vec2(sh, 0.0), vec2(0.0), res - 1.0)), 0).r;
        c.b = texelFetch(scene, ivec2(clamp(s - vec2(sh, 0.0), vec2(0.0), res - 1.0)), 0).b;
        c = mix(c, vec3(h(f, t)), gl*gl*0.35*step(0.6, h(vec2(1.0, floor(f.y/3.0)), t)));
    }
    vec2 q = (f/res - 0.5); q.x *= min(res.x/res.y, 1.9)/1.6; float vig = 1.0 - smoothstep(0.22, 0.85, length(q))*0.66;
    c *= vig; c += (h(f, t) - 0.5)*0.03;
    c = mix(c, vec3(dot(c, vec3(0.5, 0.3, 0.2)))*vec3(1.0, 0.25, 0.2)*1.6, p.d.x);
    c = (c - 0.5)*p.c.x + 0.5 + p.c.y;
    c += vec3(p.c.w);
    int gm = int(p.b.y + 0.5), lv = int(p.b.z + 0.5); bool dith = p.b.w > 0.5;
    float bay = (B[(px.y&3)*4 + (px.x&3)] + 0.5)/16.0;
    if (gm > 0 && !keep) { float l = clamp(dot(c, vec3(0.3,0.59,0.11)), 0.0, 1.0); if (lv >= 2) { float L = float(lv) - 1.0; l = min(floor(l*L + (dith ? bay : 0.5)), L)/L; } c = gradient(gm, l); }
    else if (lv >= 2) { float L = float(lv) - 1.0; c = min(floor(clamp(c,0.0,1.0)*L + (dith ? bay : 0.5)), vec3(L))/L; }
    else c = floor(clamp(c,0.0,1.0)*36.0 + 0.5 + (bay - 0.5)*0.95)/36.0;   // murk's crushed colour depth
    o = vec4(clamp(c,0.0,1.0)*(1.0 - p.b.x), 1);
}
