#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) flat in vec4 c; layout(location=4) flat in int mat;
layout(location=0) out vec4 o;
// materials: 0 matte, 1 glow, 2 sea, 3 board-formed concrete, 4 ground, 5 leaves, 6 metal, 7 crt screen, 8 dark glass,
//            9 floor tiles, 10 hazard stripes, 11 blinking red, 12 sodium lamp (only lit with the power on), 13 rust, 14 sand
void main() {
    float d = length(rel); vec3 N = normalize(n); if (dot(N, rel) > 0.0 && mat != 2) N = -N;   // thin double-sided things light from the side you see
    vec3 base = c.rgb; float t = v.cam.w;
    // blocky world-space texture, like murk: hashed cells at two scales
    vec3 ap = abs(N); vec2 uv = ap.y > 0.7 ? wp.xz : (ap.x > ap.z ? wp.zy : wp.xy);
    float a = hash(ivec3(floor(wp*4.0)) + 4096), b = hash(ivec3(floor(wp*1.3)) + 4096);
    float tex = 0.78 + 0.26*a + 0.22*b;
    bool glow = false; float glowFog = 1.0; float spec = 0.0;
    if (mat == 19) { o = vec4(mix(base*1.5, skyCol(rel/d), fogAmt(rel, 3.0)*0.6), 0.0); return; }   // eyes: alpha 0 tells the post pass to keep their real colour
    if (mat == 1) glow = true;
    else if (mat == 2) {
        float w = vnoise(wp.xz*0.35 + vec2(t*0.3, t*0.17), 5)*0.6 + vnoise(wp.xz*1.1 - vec2(t*0.21, -t*0.4), 6)*0.4;
        base *= 0.75 + 0.5*w; spec = 0.6; tex = 1.0;
    }
    else if (mat == 3) {   // board-formed concrete: plank marks, tie holes, rain streaks
        float plank = fract(uv.y*3.3); float ph = hash(ivec3(int(floor(uv.y*3.3)), int(floor(uv.x*0.5)), 11));
        tex = 0.86 + 0.10*ph + 0.08*a - 0.10*smoothstep(0.92, 1.0, plank);
        vec2 tie = fract(uv*vec2(0.5, 0.75)); tex -= 0.25*step(length((tie - 0.5)*vec2(2.0, 1.33)), 0.05);
        if (ap.y < 0.7) tex -= 0.16*vnoise(vec2(uv.x*3.0, uv.y*0.25), 12)*smoothstep(0.0, 6.0, wp.y + 100.0);
    }
    else if (mat == 4) { float g = vnoise(wp.xz*0.18, 21)*0.5 + vnoise(wp.xz*0.9, 22)*0.3; base *= 0.8 + 0.45*g; tex = 0.85 + 0.25*a; }
    else if (mat == 5) { tex = 0.6 + 0.6*a*b + 0.2*hash(ivec3(floor(wp*9.0))); }
    else if (mat == 6) { spec = 0.5; tex = 0.88 + 0.14*a; }
    else if (mat == 7) {   // a CRT: scanlines, roll bar, phosphor noise
        float sl = 0.65 + 0.35*step(0.5, fract(uv.y*28.0)); float roll = 0.8 + 0.2*sin(uv.y*3.0 - t*3.0);
        float nz = hash(ivec3(floor(uv*40.0), int(t*20.0)));
        base = base*(0.6 + 0.4*nz)*sl*roll*(0.85 + 0.15*sin(t*31.0)); glow = true; glowFog = 2.0;
    }
    else if (mat == 8) { spec = 0.9; tex = 0.5; }
    else if (mat == 9) { vec2 q = floor(wp.xz*1.25); float ch = mod(q.x + q.y, 2.0); tex = 0.82 + 0.16*ch + 0.08*a; float grout = min(fract(wp.x*1.25), fract(wp.z*1.25)); tex *= 0.8 + 0.2*step(0.06, grout); }
    else if (mat == 10) { float s = step(0.5, fract((uv.x + uv.y)*1.2)); base = mix(vec3(0.06), vec3(0.85, 0.62, 0.08), s); }
    else if (mat == 11) { float bl = step(0.55, fract(t*0.7 + c.b*7.0)); if (bl > 0.5) { base = vec3(1.0, 0.08, 0.04); glow = true; glowFog = 3.0; } else base = vec3(0.18, 0.02, 0.02); }
    else if (mat == 12) { if (v.misc.w > 0.5) { base = c.rgb*1.6; glow = true; glowFog = 1.6; } else base = c.rgb*0.12; }
    else if (mat == 15) { if (v.misc.w < 0.5) { base = vec3(1.0, 0.10, 0.05)*(0.75 + 0.25*sin(t*3.0 + c.b*20.0)); glow = true; glowFog = 2.0; } else base = vec3(0.15, 0.03, 0.02); }
    else if (mat == 16) { base = c.rgb*(0.85 + 0.15*sin(t*4.0 + wp.x)); glow = true; glowFog = 2.5; }   // neon
    else if (mat == 17) {   // chain link: a diamond mesh cut out of the panel
        vec2 q = (ap.x > ap.z ? wp.zy : wp.xy)*4.0; float d1 = abs(fract(q.x + q.y) - 0.5), d2 = abs(fract(q.x - q.y) - 0.5);
        if (min(d1, d2) > 0.11 && d < 40.0) discard; spec = 0.3;
    }
    else if (mat == 18) {   // painted jungle: three layers of leaf blades over deep shadow, a ragged canopy line, sky above it
        float along = ap.x > ap.z ? wp.z : wp.x; vec2 q = vec2(along, wp.y);
        float canopy = 43.0 + 4.5*vnoise(vec2(along*0.09, 0.0), 51) + 2.5*vnoise(vec2(along*0.35, 3.0), 52) + 1.2*vnoise(vec2(along*1.3, 7.0), 53);
        if (wp.y > canopy) discard;
        vec3 col = base*0.28*(0.7 + 0.3*vnoise(q*0.4, 54)); tex = 1.0;
        for (int ii = 0; ii < 3; ii++) { int i = 2 - ii;   // back layer first, front layer last
            float sc = 0.9 + 0.55*float(i); vec2 p = q*sc + vec2(float(i)*13.7, float(i)*5.1);
            for (int j = 0; j < 2; j++) {
                vec2 pp = p + vec2(0.5*float(j), 0.37*float(j)); vec2 cell = floor(pp); vec2 f = fract(pp) - 0.5;
                float h = hash(ivec3(ivec2(cell), 600 + i*7 + j)); float ang = h*6.283; vec2 r = mat2(cos(ang), sin(ang), -sin(ang), cos(ang))*f;
                float leaf = length(r*vec2(2.7, 1.0)); float near_ = float(2 - i);   // i=0 is the front layer
                if (leaf < 0.46) { float g = 0.55 + 0.45*hash(ivec3(ivec2(cell), 700 + i)); vec3 lc = base*(0.55 + 0.3*near_)*g; if (abs(r.x) < 0.025) lc *= 0.6; col = lc*(0.85 + 0.3*(0.46 - leaf)); }
            }
        }
        float edge = smoothstep(canopy - 4.0, canopy, wp.y); col = mix(col, col*1.3, edge);
        base = col*(0.75 + 0.25*smoothstep(30.0, 40.0, wp.y));
    }
    else if (mat == 13) { float r = vnoise(uv*2.0, 31); base = mix(base, vec3(0.32, 0.13, 0.06), smoothstep(0.35, 0.75, r)); }
    else if (mat == 14) { float g = vnoise(wp.xz*0.5, 41); base *= 0.9 + 0.2*g; tex = 0.92 + 0.12*a; }
    vec3 q;
    if (glow) {
        q = base;
        o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, glowFog)*0.85), 1); return;
    }
    float amb = v.sun.w;
    float day = under() ? amb : amb*(0.62 + 0.38*N.y + 0.25*max(0.0, dot(N, v.sun.xyz)));
    vec3 lit = vec3(day) + lights(rel, N)*2.2 + torchLight(rel, N);
    if (under()) lit += vec3(0.03, 0.025, 0.02)*(0.5 + 0.5*N.y);
    q = base*tex*lit;
    if (spec > 0.0) {   // a hint of sheen from the sky and the torch
        vec3 r = reflect(rel/d, N);
        q += spec * (under() ? vec3(0.0) : skyCol(r)*0.25*smoothstep(0.0, 0.5, r.y)) + spec*torchLight(rel, N)*0.25*pow(max(0.0, dot(r, -v.torch.xyz)), 8.0);
    }
    o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
