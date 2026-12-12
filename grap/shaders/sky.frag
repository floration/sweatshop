#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// the sky and, far below everything, the abyss. Each theme bends both: fire, black ice, acid, a starfield that looks back, a sea.
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.fwd.xyz + v.right.xyz*ndc.x*v.right.w - v.up.xyz*ndc.y*v.up.w); float T = v.cam.w; int id = themeId();
    vec3 acc = v.th[5].rgb, lo = v.th[6].rgb, hi = v.th[7].rgb;
    vec3 c = fogCol(d);
    if (d.y > 0.0) {
        float starAmt = id == 4 ? 0.0 : id == 3 ? 2.0 : id == 2 ? 0.3 : 1.0;
        vec3 s = d*160.0; float h = hash(ivec3(floor(s))); if (h > 0.986) { vec3 f = fract(s) - 0.5; c += mix(vec3(0.9,0.75,0.7), vec3(0.8,0.85,1.0), float(id==1)) * smoothstep(0.32, 0.0, length(f)) * (h - 0.986) * 70.0 * starAmt * (0.6 + 0.4*sin(T*2.0 + h*90.0)) * smoothstep(0.05, 0.3, d.y); }
        vec2 cp = d.xz / (d.y + 0.12); float spd = id == 4 ? 4.0 : 1.0; float cl = vnoise(cp*1.3 + vec2(T*0.02*spd, 0.0)) * 0.6 + vnoise(cp*3.1 - vec2(T*0.035*spd, T*0.01)) * 0.4;
        vec3 cloud = id == 0 ? vec3(0.16,0.02,0.03) : id == 4 ? v.th[0].rgb*0.55 : v.th[0].rgb*0.6 + v.th[1].rgb;
        float cover = id == 4 ? 1.0 : id == 3 ? 0.25 : 0.8; float c0 = id == 4 ? 0.25 : 0.45;
        c = mix(c, cloud + vec3(0.5,0.55,0.8)*v.fog.y*0.6, smoothstep(c0, 0.85, cl) * smoothstep(0.55, 0.05, d.y) * cover + (id == 4 ? smoothstep(0.1, 0.6, d.y)*0.6*cl : 0.0));
        if (id == 1) {   // aurora: slow curtains near the horizon
            float x = atan(d.z, d.x); float band = vnoise(vec2(x*3.0 + T*0.05, T*0.03)) ; float curtain = smoothstep(0.08, 0.2, d.y) * smoothstep(0.55, 0.22, d.y + band*0.12);
            float ray = 0.5 + 0.5*sin(x*60.0 + vnoise(vec2(x*8.0, T*0.2))*6.0);
            c += mix(vec3(0.1,0.9,0.6), vec3(0.4,0.3,1.0), smoothstep(0.15, 0.4, d.y)) * curtain * ray * band * 0.45;
        }
        if (id == 2) c += acc * smoothstep(0.6, 0.95, vnoise(cp*0.6 + T*0.01)) * smoothstep(0.4, 0.05, d.y) * 0.12;   // sick glow in the clouds
    }
    vec3 M = normalize(v.moon.xyz); float a = acos(clamp(dot(d, M), -1.0, 1.0)), R = 0.095;
    if (id == 3) {   // the eye: a huge slitted iris where the moon should be
        float RE = 0.2; vec3 tu = normalize(cross(M, vec3(0,1,0))), tv = cross(tu, M); vec2 e = vec2(dot(d, tu), dot(d, tv)) / RE;
        float lid = 1.0 - (0.85 + 0.15*smoothstep(0.96, 1.0, sin(T*0.37))) ; float open = abs(e.y) < sqrt(max(0.0, 1.0 - e.x*e.x)) * (0.55 - lid*3.0) ? 1.0 : 0.0;
        if (dot(d, M) > 0.0 && length(e) < 1.0 && open > 0.0) {
            vec2 look = vec2(sin(T*0.21), sin(T*0.13)*0.5) * 0.12; float r = length(e - look);
            vec3 iris = mix(vec3(0.9,0.25,1.0), vec3(1.0,0.85,0.4), smoothstep(0.3, 0.0, r)) * (0.6 + 0.4*vnoise(vec2(atan(e.y-look.y, e.x-look.x)*8.0, r*10.0)));
            vec3 white = vec3(0.35,0.25,0.4) + vec3(0.6,0.05,0.1)*pow(vnoise(e*14.0),3.0);
            c = r < 0.42 ? (abs(e.x - look.x) < 0.06*(1.0 - r*1.5) ? vec3(0.0) : iris) : white;
        } else if (dot(d, M) > 0.0) { float k = max(length(e) - 1.0, 0.0); c += acc * exp(-k*6.0) * 0.35; }
    } else if (id == 4) {   // drowned moon behind cloud
        c += vec3(0.8,0.85,0.9) * exp(-max(a - R, 0.0)*12.0) * 0.25;
    } else if (a < R) {
        c = id == 0 ? vec3(0.012,0.0,0.004) + vec3(0.25,0.03,0.02)*smoothstep(R*0.7, R, a)
          : id == 1 ? vec3(0.85,0.9,1.0) * (0.85 + 0.15*vnoise(d.xy*90.0))
          : vec3(0.35,0.45,0.15) * (0.6 + 0.4*vnoise(d.xz*70.0));
    } else { float k = a - R; vec3 halo = id == 0 ? vec3(1.0,0.30,0.12) : id == 1 ? vec3(0.4,0.6,1.0) : vec3(0.5,0.8,0.2); c += halo * exp(-k*20.0) * (id == 0 ? 0.9 : 0.5) + (id == 0 ? vec3(1.0,0.85,0.6) * exp(-k*110.0) * 1.4 : vec3(0.0)); }
    if (d.y < 0.0) {
        vec2 p = d.xz / max(-d.y, 0.04) * 40.0; float n = vnoise(p*0.07 + vec2(T*0.03, -T*0.02)) * 0.65 + vnoise(p*0.21 - vec2(T*0.05, T*0.04)) * 0.35;
        float vein = 1.0 - abs(vnoise(p*0.11 + vec2(-T*0.02, T*0.03)) - 0.5)*2.0; vein = pow(vein, 8.0);
        vec3 ab;
        if (id == 0) { float crack = smoothstep(0.6, 0.78, n) * 0.7 + vein * 0.8; ab = mix(lo, hi, clamp(crack,0.0,1.0)) + vec3(1.0,0.8,0.4)*smoothstep(0.82, 0.92, n)*0.6; }
        else if (id == 1) { float sv = 1.0 - abs(vnoise(p*0.05) - 0.5)*2.0; float crack = pow(sv, 18.0) * 0.55 + vein*0.12; ab = mix(lo, hi, clamp(crack,0.0,1.0)) + vec3(0.6,0.7,0.8)*pow(vnoise(p*0.9),6.0)*0.15; }
        else if (id == 2) { float bub = smoothstep(0.7, 0.75, vnoise(p*0.3 + vec2(0.0, T*0.15))) - smoothstep(0.75, 0.8, vnoise(p*0.3 + vec2(0.0, T*0.15))); ab = mix(lo, hi*0.3, smoothstep(0.5, 0.95, n)) + hi*bub*0.5 + hi*vein*0.12; }
        else if (id == 3) { vec3 s = vec3(p*0.25, 0.0); float h = hash(ivec3(floor(s.xy), 3)); vec2 f = fract(s.xy) - 0.5; ab = lo + hi * smoothstep(0.25, 0.0, length(f)) * step(0.93, h) * (0.6 + 0.4*sin(T*3.0 + h*50.0)) + hi*0.25*pow(vein,0.5)*smoothstep(0.5,0.9,n); }
        else { float wv = vnoise(p*0.18 + vec2(T*0.25, T*0.1)) * 0.6 + vnoise(p*0.5 - vec2(T*0.4, 0.0)) * 0.4; ab = mix(lo, hi*0.5, smoothstep(0.35, 0.8, wv)) + vec3(0.8,0.9,1.0) * smoothstep(0.78, 0.86, wv) * 0.25 + vec3(0.7,0.75,1.0)*v.fog.y*0.4; }
        float depth = smoothstep(0.02, 0.4, -d.y); c = mix(c * (1.0 - depth*0.6), ab * v.fog.z, depth * 0.92);
    }
    o = vec4(c, 1);
}
