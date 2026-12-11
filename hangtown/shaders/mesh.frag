#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 lp; layout(location=3) flat in vec4 c; layout(location=4) flat in vec4 misc; layout(location=5) flat in vec4 fl; layout(location=6) flat in vec3 ln;
layout(location=0) out vec4 o;
void main() {
    float d = length(rel); vec3 N = normalize(n), V = rel/d; float y = v.cam.y + rel.y; int mat = int(misc.x + 0.5), sd = int(misc.w); vec3 hs = fl.yzw;
    vec3 L = daylight(N, y); vec3 q = c.rgb; vec3 glow = vec3(0); bool side = abs(ln.y) < 0.5; float u = abs(ln.x) > 0.5 ? lp.z : lp.x, hu = abs(ln.x) > 0.5 ? hs.z : hs.x;
    if (mat == 1 && side) {            // facade: windows, floor bands, corner piers
        float cols = max(1.0, floor((hu*2.0-1.2)/2.4)), cw = (hu*2.0-1.2)/cols, fu = (u + hu - 0.6)/cw, fv = (hs.y - lp.y)/3.4; vec2 id = floor(vec2(fu,fv)), f = fract(vec2(fu,fv)); float aa = clamp(d*0.0045, 0.02, 0.5);
        float in_ = step(0.0,fu)*step(fu,cols)*step((id.y+1.0)*3.4, hs.y*2.0); int fs = sd*7 + int(dot(ln, vec3(1,0,3)) + 5.0); float h = hash(ivec3(ivec2(id), fs)), style = hash(ivec3(sd,1,2)); vec2 lo = mix(vec2(0.14,0.22), vec2(0.04,0.34), step(0.6,style)), hi = 1.0 - mix(vec2(0.14,0.20), vec2(0.04,0.16), step(0.6,style));
        vec2 w2 = smoothstep(lo-aa, lo+aa, f)*(1.0 - smoothstep(hi-aa, hi+aa, f)); float w = w2.x*w2.y*in_; vec3 R = reflect(V, N); vec3 gl = air(R)*0.50 + vec3(0.02,0.04,0.06); gl *= 0.75 + 0.45*hash(ivec3(ivec2(id), fs+1));
        float on = step(0.74 - 0.24*v.pal[0].w, h); vec3 lamp = mix(vec3(1.0,0.78,0.42), vec3(0.70,0.92,0.95), step(0.94,h)); q *= 0.94 + 0.10*hash(ivec3(0,int(id.y),fs)); q *= 1.0 - 0.20*(1.0-smoothstep(0.0,0.06+aa,f.y));
        q = q*L; q += c.rgb*lights(rel,N)*3.0; q = mix(q, mix(gl, lamp*(0.92+0.12*v.pal[0].w), on*(0.85+0.12*v.pal[0].w)), w); 
    } else {
        if (mat == 1) { vec2 e = hs.xz - abs(lp.xz); float rim = 1.0 - smoothstep(0.5, 0.6+d*0.004, min(e.x,e.y)); q = mix(q*0.72, q*1.08, rim); }             // an upside-down roof
        if (mat == 2) { vec2 e = hs.xz - abs(lp.xz); float rim = side ? 1.0 - smoothstep(0.16, 0.2+d*0.004, hs.y-lp.y) : (ln.y > 0.0 ? 1.0 - smoothstep(0.28, 0.32+d*0.004, min(e.x,e.y)) : 0.0); q *= 0.93 + 0.12*hash(ivec3(floor(lp*0.5)+512.0)); q = mix(q, vec3(0.98,0.66,0.26), rim*0.85); glow += vec3(0.98,0.56,0.18)*rim*0.28; }  // anything with an orange lip can be stood on
        if (mat == 3) { float k = side ? hash(ivec3(ivec2(floor(vec2(u*1.6, lp.y*0.8)+64.0)), sd)) : 0.0; float big = max(hs.x,hs.z); float on = step(0.42,k)*step(abs(u),hu-0.25)*step(abs(lp.y),hs.y-0.35); float fli = step(0.04, hash(ivec3(int(v.cam.w*9.0), sd, 4))); glow += q*(0.18 + on*0.95)*fli*step(0.4,hu); q *= 0.25; }
        if (mat == 0 && misc.z > 0.0) { float a = hash(ivec3(floor(lp*misc.z)+4096.0)), b = hash(ivec3(floor(lp*misc.z*0.31)+4096.0)); q *= 0.82 + 0.22*a + 0.14*b; }
        if (mat == 5) { float s1 = hash(ivec3(floor(lp*vec3(0.9,1.6,0.9))+512.0)), s2 = vnoise(vec2(lp.y*0.55 + 0.25*sin(lp.x*0.7+lp.z*0.5), 3.0), sd); q *= 0.74 + 0.24*s1 + 0.34*s2; q = mix(q, vec3(0.45,0.52,0.25)*(0.8+0.35*s1), smoothstep(0.55,0.75,N.y)); }   // rock, turf where it faces up
        if (mat == 6) { float a = atan(lp.z, lp.x)*2.0, f = vnoise(vec2(a*3.0 + sd, lp.y*0.16 + v.cam.w*3.2), 8)*0.6 + vnoise(vec2(a*9.0, lp.y*0.5 + v.cam.w*7.0), 9)*0.4; float fade = smoothstep(-hs.y, -hs.y*0.1, lp.y); ivec2 px = ivec2(gl_FragCoord.xy); if (f*0.75 + 0.35*fade < 0.40 + 0.32*hash(ivec3(px&3, 1))) discard; o = vec4(mix(mix(vec3(0.62,0.74,0.78), vec3(1.0,0.93,0.85), f), air(V), haze(d)), 1); return; }   // falling water
        if (fl.x > 0.5) { o = vec4(mix(c.rgb*1.15 + misc.y*0.5, air(V), haze(d)*0.6), 1); return; }
        q = q*L + c.rgb*lights(rel,N)*3.0; if (mat == 4) q = c.rgb;
    }
    q += glow; q = mix(q, vec3(1.0,0.97,0.9), clamp(misc.y,0.0,1.0)); o = vec4(mix(q, air(V), haze(d)), 1);
}
