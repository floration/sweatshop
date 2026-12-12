#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 lit; layout(location=1) in vec3 lp; layout(location=2) in vec3 nl; layout(location=3) in vec4 fog; layout(location=4) flat in vec4 c; layout(location=5) flat in vec4 misc; layout(location=6) flat in vec4 ext;
layout(location=0) out vec4 o;
float seg(vec2 p, vec2 a, vec2 b) { vec2 pa = p-a, ba = b-a; float h = clamp(dot(pa,ba)/dot(ba,ba),0.0,1.0); return length(pa - ba*h); }
void main() {
    vec3 N = normalize(nl), an = abs(N); float T = v.cam.w + misc.w;
    // coordinates across the face, in metres, and the face's half size: everything is textured at a coarse 12 texels per metre
    vec2 fc = an.x > 0.5 ? lp.zy : an.y > 0.5 ? lp.xz : lp.xy; vec2 fe = an.x > 0.5 ? ext.zy : an.y > 0.5 ? ext.xz : ext.xy;
    vec2 tq = floor(fc*12.0); float h1 = hash(ivec3(ivec2(tq)+4096, int(N.x*3.0+N.y*7.0+N.z*11.0))), h2 = hash(ivec3(ivec2(floor(fc*3.0))+4096, 5));
    float edge = min(fe.x - abs(fc.x), fe.y - abs(fc.y)); float bev = 0.55 + 0.45*smoothstep(0.0, 0.07, edge);
    int m = int(misc.x + 0.5); vec3 alb = c.rgb * (0.85 + 0.3*h1); vec3 emi = vec3(0);
    if (m == 1) { alb = vec3(0.40,0.38,0.39) * (0.7 + 0.25*h1 + 0.25*h2) * bev; float cr = abs(vnoise(fc*3.0 + vec2(misc.w*13.0)) - 0.5); alb *= 0.65 + 0.35*smoothstep(0.0, 0.05, cr); }
    else if (m == 2) { float r = vnoise(fc*2.2 + misc.w*7.0); alb = mix(vec3(0.20,0.11,0.07), vec3(0.58,0.27,0.08), smoothstep(0.3,0.8,r)) * (0.75 + 0.35*h1) * bev;
        vec2 rv = abs(fc) - (fe - 0.09); if (rv.x > -0.035 && rv.y > -0.035 && rv.x < 0.035 && rv.y < 0.035) alb = vec3(0.45,0.36,0.30); }
    else if (m == 3) { alb = vec3(0.80,0.74,0.58) * (0.82 + 0.18*h1) * bev; float ln = abs(fract(fc.x*2.5 + vnoise(fc*4.0)*0.6) - 0.5); alb *= 0.75 + 0.25*smoothstep(0.0, 0.08, ln); }
    else if (m == 4) { alb = vec3(0.07,0.05,0.05) * (0.8 + 0.4*h1) * bev; vec2 q = fc / max(min(fe.x,fe.y), 0.05); float r = length(q);
        float rune = max(smoothstep(0.09, 0.03, abs(r - 0.66)), max(step(abs(q.x), 0.07) * step(abs(q.y + 0.05), 0.55), step(abs(q.y + 0.32), 0.06) * step(abs(q.x), 0.32)));
        float pulse = 0.55 + 0.45*sin(T*3.0) + misc.y*(2.0 + 2.0*sin(T*40.0)); emi = vec3(1.0,0.12,0.04) * rune * pulse * 1.4; }
    else if (m == 5) { alb = vec3(0.04,0.10,0.09) * (0.7 + 0.5*h1); float vein = abs(sin(lp.x*9.0 + sin(lp.y*7.0)*1.5 + lp.z*6.0) + sin(lp.y*11.0 - lp.z*5.0)*0.6);
        emi = vec3(0.25,1.0,0.55) * smoothstep(0.22, 0.0, vein) * (0.8 + 0.4*sin(T*2.3)) * 1.3 + vec3(0.02,0.1,0.06); }
    else if (m == 6) {
        if (N.y > 0.5) { vec2 tc = fc/1.1; vec2 g = abs(fract(tc) - 0.5); float grout = max(g.x, g.y); float tile = hash(ivec3(ivec2(floor(tc))+64, 3));
            alb = vec3(0.17,0.15,0.16) * (0.75 + 0.3*tile + 0.18*h1); alb *= 0.6 + 0.4*smoothstep(0.5, 0.44, grout);
            float r = length(fc), sig = smoothstep(0.07, 0.0, abs(r - 4.4)) + smoothstep(0.05, 0.0, abs(r - 4.05));
            for (int i = 0; i < 5; i++) { float a0 = 1.5708 + float(i)*2.5133, a1 = a0 + 2.5133; sig = max(sig, smoothstep(0.06, 0.0, seg(fc, vec2(cos(a0),sin(a0))*4.05, vec2(cos(a1),sin(a1))*4.05))); }
            emi = v.th[5].rgb * sig * (0.55 + 0.25*sin(T*1.3)) * v.fog.z + v.th[5].rgb*0.66*smoothstep(0.47,0.5,grout)*0.25; }
        else alb = vec3(0.16,0.12,0.12) * (0.7 + 0.3*h1 + 0.3*vnoise(vec2(fc.x*2.0, fc.y*0.4)));
    }
    else if (m == 7) { alb = c.rgb * (0.75 + 0.2*h1 + 0.2*h2) * bev; alb *= 0.8 + 0.2*sin(atan(lp.z, lp.x)*8.0); }
    int id = themeId();
    if (c.a < 0.5 && m >= 1 && m <= 7 && m != 5) {
        vec2 wp = (lp.xz + ext.xz) * 3.0 + vec2(misc.w*17.0);
        if (id == 1) { float s = smoothstep(0.35, 0.75, N.y + (vnoise(wp)-0.5)*0.5); alb = mix(alb, vec3(0.78,0.84,0.95) * (0.9 + 0.1*h1), s); alb = mix(alb, alb*vec3(0.75,0.85,1.1), 0.5); }
        else if (id == 2) { float s = smoothstep(0.55, 0.8, vnoise(wp*0.8)) * smoothstep(-0.2, 0.6, N.y); alb = mix(alb*vec3(0.85,0.95,0.7), vec3(0.16,0.24,0.05), s); emi += v.th[5].rgb * 0.08 * s * (0.5 + 0.5*sin(T*2.0 + wp.x)); }
        else if (id == 3) { alb *= vec3(0.8,0.75,0.95); }
        else if (id == 4) { alb *= vec3(0.7,0.78,0.82) * (0.9 + 0.2*smoothstep(0.5, 0.8, vnoise(wp*0.5))); emi += vec3(0.5,0.6,0.7) * pow(max(N.y,0.0), 4.0) * 0.04 * (1.0 + 4.0*v.fog.y); }
    }
    vec3 col = c.a > 0.5 ? c.rgb * (1.5 + misc.y) : alb * lit + emi;
    if (m == 8 && c.a > 0.5) { float l = dot(c.rgb, vec3(0.4,0.45,0.15)); col = mix(ext.rgb, vec3(1.0), l*l*0.5) * l * (2.4 + misc.y*1.5); }   // a flame recoloured for the arena
    col += misc.z * vec3(1.0,0.85,0.7);
    o = vec4(mix(col, fog.rgb, fog.a), 1);
}
