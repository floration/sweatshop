#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 dir; layout(location=0) out vec4 o;
float n3(vec3 p) {   // smooth noise in space
    vec3 i = floor(p), f = p - i; f = f*f*(3.0 - 2.0*f); ivec3 k = ivec3(i) + 4096; float s = 0.0;
    for (int q = 0; q < 8; q++) { ivec3 e = ivec3(q & 1, (q >> 1) & 1, q >> 2); vec3 w = mix(1.0 - f, f, vec3(e)); s += hash(k + e)*w.x*w.y*w.z; }
    return s; }
float fbm(vec3 p, int oct) { float s = 0.0, a = 0.5, t = 0.0; for (int i = 0; i < oct; i++) { s += n3(p)*a; t += a; a *= 0.55; p = p.yzx*2.07 + 3.7; } return s/t; }
vec3 turn(vec3 p, vec3 a, float r) { return p*cos(r) + cross(a, p)*sin(r) + a*dot(a, p)*(1.0 - cos(r)); }
float ringAt(float r) {   // how solid the rings are, r in planet radii: hundreds of ringlets, a wide gap and a narrow one
    if (r < 1.30 || r > 2.12) return 0.0; float n = 0.40 + 0.35*n3(vec3(r*34.0, 3.0, 5.0)) + 0.35*n3(vec3(r*110.0, 9.0, 1.0));
    n *= smoothstep(1.30, 1.42, r)*(1.0 - smoothstep(2.08, 2.12, r)); n *= 1.0 - 0.93*smoothstep(1.78, 1.80, r)*(1.0 - smoothstep(1.865, 1.885, r)); return clamp(n*(1.0 - 0.6*smoothstep(2.0, 2.01, r)*(1.0 - smoothstep(2.03, 2.04, r)))*1.1, 0.0, 1.0); }
vec3 galaxy(vec3 d) {   // a warped band of stars and gas right round the sky, a bright core, dust in front of it
    vec3 G = v.men[3].xyz, K = v.men[4].xyz, A = spaceCol(vec3(0.95, 0.20, 0.50), vec3(1.00, 0.70, 0.16), vec3(0.10, 0.78, 0.42)), B = spaceCol(vec3(0.05, 0.60, 0.66), vec3(0.06, 0.62, 0.52), vec3(0.88, 0.20, 0.48)), W = spaceCol(vec3(1.0, 0.90, 0.74), vec3(1.0, 0.95, 0.82), vec3(0.98, 1.0, 0.76));
    float w = fbm(d*2.3 + 11.0, 3), n = fbm(d*4.2 + w*2.4, 5), m = fbm(d*3.1 - w*2.0 + 31.0, 4), x = dot(d, G) + (w - 0.5)*0.42, core = exp(-(1.0 - dot(d, K))*7.0), band = exp(-x*x/(0.030 + 0.050*core)), wide = exp(-x*x/0.20);
    float lane = smoothstep(0.25, 0.80,1.0 - abs(fbm(d*5.0 + vec3(w*3.0) + 57.0, 4) - 0.5)*3.2 - abs(x)*1.1);   // dark dust, thickest along the middle
    vec3 c = spaceBase()*1.5 + A*band*smoothstep(0.22, 0.68, n)*(0.95 + 0.60*core) + B*(0.30 + 0.70*wide)*smoothstep(0.36, 0.72, m)*0.80 + A*(1.0 - band)*smoothstep(0.45, 0.80, n)*0.30 + W*band*(core*0.75 + 0.30*smoothstep(0.50, 0.78, n));
    c *= 1.0 - 0.74*lane*band; float s = n3(d*260.0); c += W*smoothstep(0.80, 0.97, s)*band*(1.0 - lane)*0.75; return 1.0 - exp(-c*mix(1.15, 0.85, band*core)); }   // rolled off like film, so the core keeps its colour
vec3 air(vec3 c, vec3 n, vec3 d, float lit, vec3 tint) { float rim = pow(1.0 - max(-dot(n, d), 0.0), 2.6); return c*lit + tint*rim*lit*0.75; }   // a lit planet with a glowing edge
vec4 giant(vec3 d) {   // the ringed gas giant: rgb and how much it covers. It hangs at distance 1, so its rings really come toward you
    vec3 P = v.men[0].xyz, R = v.men[2].xyz, S = v.men[5].xyz; float r = v.men[0].w, b = dot(d, P), off = sqrt(max(1.0 - b*b, 0.0)), px = v.fog.z*1.2, tp = 1e9; vec4 q = vec4(0.0);
    vec3 A = spaceCol(vec3(0.16, 0.60, 0.52), vec3(0.78, 0.22, 0.40), vec3(0.24, 0.62, 0.90)), B = spaceCol(vec3(0.93, 0.88, 0.70), vec3(1.0, 0.78, 0.72), vec3(0.92, 0.97, 1.0)), D = spaceCol(vec3(0.05, 0.27, 0.30), vec3(0.38, 0.07, 0.22), vec3(0.08, 0.24, 0.56));
    if (b > 0.0 && off < r + px) {
        tp = b - sqrt(max(r*r - off*off, 0.0)); vec3 n = normalize(d*tp - P), s = turn(n, R, v.cam.w*0.012); float la = dot(n, R), wob = (fbm(s*vec3(3.0) + 5.0, 3) - 0.5), y = la + wob*0.10, fine = fbm(vec3(s.xz*2.6, 0.0) + vec3(0.0, 0.0, y*26.0), 4);
        float k = n3(vec3(y*7.0 + 20.0, 1.5, 2.5))*0.75 + fine*0.35; vec3 c = mix(D, A, smoothstep(0.25, 0.52, k)); c = mix(c, B, smoothstep(0.52, 0.74, k));
        vec3 sp = normalize(turn(normalize(cross(R, vec3(0.3, 0.2, 0.9))), R, 0.0) - R*0.36); vec3 e = s - sp; float ey = dot(e, R), oval = length(vec2(ey*2.1, length(e - R*ey))); if (dot(s, sp) > 0.0) c = mix(c, mix(B, A*1.15, 0.5 + 0.5*sin(oval*46.0 + wob*7.0)), (1.0 - smoothstep(0.24, 0.32, oval))*0.85);   // a storm turning in it
        float lit = smoothstep(-0.10, 0.75, dot(n, S)); float sd = dot(S, R), tt = -la/(abs(sd) < 1e-3 ? 1e-3 : sd); if (tt > 0.0) lit *= 1.0 - 0.72*ringAt(length(n + S*tt));   // the rings' shadow across it
        q = vec4(air(c, n, d, 0.018 + 1.02*lit, mix(A, B, 0.45)), 1.0 - smoothstep(r - px, r + px, off)); }
    float dn = dot(d, R), t = dot(P, R)/(abs(dn) < 1e-4 ? 1e-4 : dn);
    if (t > 0.0) { vec3 k = (d*t - P)/r; float rr = length(k), a = ringAt(rr);
        if (a > 0.0) { float s = dot(k, S), sh = s < 0.0 ? smoothstep(0.96, 1.03, length(k - S*s)) : 1.0; vec3 c = mix(mix(A, B, 0.55), B, n3(vec3(rr*16.0, 7.0, 2.0)))*(0.05 + 0.85*sh); a *= 0.92;
            if (t < tp || q.a <= 0.0) q = vec4(mix(q.rgb*q.a, c, a)/max(a + q.a*(1.0 - a), 1e-3), a + q.a*(1.0 - a)); else q = vec4(mix(c, q.rgb, q.a), a + q.a*(1.0 - a)); } }
    return q; }
vec4 rocky(vec3 d) {   // the small one: seas and dry land under thin cloud
    vec3 P = v.men[1].xyz, S = v.men[5].xyz; float r = v.men[1].w, b = dot(d, P), off = sqrt(max(1.0 - b*b, 0.0)), px = v.fog.z*1.2; if (b < 0.0 || off > r + px) return vec4(0.0);
    vec3 n = normalize(d*(b - sqrt(max(r*r - off*off, 0.0))) - P), s = turn(n, v.men[3].xyz, v.cam.w*0.02), L = spaceCol(vec3(0.96, 0.46, 0.38), vec3(0.62, 0.86, 0.95), vec3(0.95, 0.84, 0.32)), M = spaceCol(vec3(0.46, 0.12, 0.20), vec3(0.14, 0.34, 0.50), vec3(0.56, 0.34, 0.10));
    float h = fbm(s*2.6 + 7.0, 5), cl = smoothstep(0.54, 0.70, fbm(s*vec3(3.0, 5.0, 3.0) + 40.0 + v.cam.w*0.01, 4)); vec3 c = mix(M, L, smoothstep(0.44, 0.56, h)); c = mix(c, vec3(1.0, 0.97, 0.94), max(cl*0.55, smoothstep(0.93, 0.97, abs(dot(s, v.men[3].xyz)) + (h - 0.5)*0.25)));
    return vec4(air(c, n, d, 0.018 + 1.05*smoothstep(-0.08, 0.6, dot(n, S)), mix(L, vec3(1.0), 0.35)), 1.0 - smoothstep(r - px, r + px, off)); }
void main() { vec3 d = normalize(dir);
    if (space() && !thermal()) {   // moons: a galaxy, a white sun, and two planets close by
        vec4 g = giant(d), k = rocky(d); vec3 c = vec3(0.0); float sd = max(dot(d, v.men[5].xyz), 0.0);
        if (g.a < 0.995 && k.a < 0.995) c = galaxy(d) + vec3(1.0, 0.97, 0.90)*(smoothstep(0.99930, 0.99965, sd)*2.0 + pow(sd, 900.0)*0.55 + pow(sd, 60.0)*0.16);
        c = mix(c, g.rgb, g.a); c = mix(c, k.rgb, k.a); o = vec4(c + (hash(ivec3(gl_FragCoord.xy, 5)) - 0.5)*0.035, 1); return; }   // a little grain, so the dark parts don't band
    if (tox() && !thermal()) {   // deep blue, the purple fog rising up into it from the horizon
        vec2 q = d.xz/(max(d.y, 0.0) + 0.25)*2.0 + vec2(v.cam.w*0.010, v.cam.w*0.006); float n = vnoise(q, 256, 91)*0.65 + vnoise(q*2.4, 256, 92)*0.35;
        vec3 blue = mix(vec3(0.030, 0.075, 0.420), vec3(0.012, 0.030, 0.230), smoothstep(0.25, 0.95, d.y)) * (0.85 + 0.3*n);
        o = vec4(mix(skyCol(d), blue, smoothstep(0.03, 0.34, d.y + (n - 0.5)*0.10)), 1); return; }
    if (room() && !thermal()) {   // panoptik: a ceiling of light panels 24 m up, dissolving into the white
        vec3 c = skyCol(d); if (d.y > 0.02) { vec2 q = (v.cam.xz + d.xz*((24.0 - v.cam.y)/d.y))/6.0, e = abs(fract(q) - 0.5), w = fwidth(q)*1.5 + 0.004; float dist = length(q*6.0 - v.cam.xz);
            float lit = (1.0 - smoothstep(0.36 - w.x, 0.36 + w.x, e.x))*(1.0 - smoothstep(0.42 - w.y, 0.42 + w.y, e.y)); c += (mix(vec3(-0.045, -0.035, -0.025), vec3(0.09, 0.07, 0.05), lit))*exp(-dist*dist/3600.0); }
        o = vec4(c, 1); return; }
    if (jungle() && !thermal()) {   // canopy: a roof of leaves with a few pale holes in it overhead, the void below
        if (d.y <= 0.0) { o = vec4(voidCol(d), 1); return; }
        vec3 c = skyCol(d); float t = max(118.0 - v.cam.y, 20.0)/max(d.y, 0.02), k = 32.0/WORLD; vec2 p = (v.cam.xz + d.xz*t)*k; float n = vnoise(p, 32, 54)*0.45 + vnoise(p*2.0, 64, 55)*0.30 + vnoise(p*8.0, 256, 56)*0.30, hole = smoothstep(0.60, 0.74, n), near = exp(-t/75.0);
        o = vec4(mix(c, mix(c*0.35, vec3(0.30, 0.39, 0.35), hole), near), 1); return; }
    if (heaven() && !thermal()) {   // two layers of torn clouds overhead, a pale break low in one direction, and the tops of the clouds underneath
        vec3 c = skyCol(d), A = v.air.rgb; float t = v.cam.w, up = abs(d.y); bool over = d.y > 0.0; float far_ = over ? 1.0 : clamp((v.cam.y + 95.0)/95.0, 0.35, 2.5); vec2 q = d.xz/(up + 0.10)*0.85*far_ + v.cam.xz*(over ? 0.0 : 0.0042) + t*vec2(0.010, 0.006) + 300.0;
        float a = vnoise(q, 256, 101), b = vnoise(q*2.1 + a*1.4, 256, 102), e = vnoise(q*4.7 + b*1.1, 256, 103), f = vnoise(q*10.3 + e, 256, 104), n = a*0.42 + b*0.30 + e*0.18 + f*0.10;
        float n2 = vnoise(q + vec2(-0.16, 0.12), 256, 101)*0.42 + vnoise((q + vec2(-0.16, 0.12))*2.1 + a*1.4, 256, 102)*0.30 + e*0.18 + f*0.10, lit = clamp((n - n2)*5.0 + 0.5, 0.0, 1.0);   // brighter on the side the light comes from
        vec3 dk = A*vec3(0.34, 0.38, 0.46), md = A*vec3(0.80, 0.85, 0.94), hi = A*vec3(1.75, 1.72, 1.66); vec3 k = over ? mix(hi*0.92, mix(md, dk, smoothstep(0.42, 0.70, n + (lit - 0.5)*-0.10)), smoothstep(0.30, 0.50, n)) : mix(dk*1.15, mix(md, hi*0.80, lit), smoothstep(0.32, 0.66, n));
        k += A*0.55*pow(max(dot(normalize(vec3(d.x, d.y*1.6, d.z)), normalize(vec3(-0.52, 0.20, -0.72))), 0.0), 7.0)*(over ? 1.0 : 0.5);
        o = vec4(mix(c, k, smoothstep(0.015, 0.26, up)) + v.env.y*vec3(0.25, 0.28, 0.38)*n + (hash(ivec3(gl_FragCoord.xy, 5)) - 0.5)*0.008, 1); return; }
    if (thermal()) { float n = vnoise(d.xz/(abs(d.y)+0.3)*3.0, 256, 7); o = vec4(vec3(0.05 + 0.03*n + 0.05*exp(-abs(d.y)*6.0)), 1); } else o = vec4(skyCol(d), 1); }
