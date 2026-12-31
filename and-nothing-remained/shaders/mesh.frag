#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 lp; layout(location=3) in vec4 c; layout(location=4) flat in vec4 misc; layout(location=5) flat in vec2 fl;
layout(location=0) out vec4 o;
#include "rooms.glsl"
void craters(vec3 s, float f, int sd, float deep, inout float k, inout vec3 nn) {   // about one crater to every other cell of a grid f cells to the moon's radius
    ivec3 i = ivec3(floor(s*f));
    for (int q = 0; q < 27; q++) { ivec3 e = i + ivec3(q % 3, (q/3) % 3, q/9) - 1; float h = hash(ivec3(e.x + 64, e.y + 64, (e.z + 64)*32 + sd)); if (h < 0.45) continue;
        vec3 at = vec3(e) + 0.5 + 0.35*(vec3(hash(ivec3(e.x + 64, e.y + 64, (e.z + 64)*32 + sd + 5)), hash(ivec3(e.y + 64, e.z + 64, (e.x + 64)*32 + sd)), h) - 0.5); if (abs(length(at) - f) > 0.5) continue;
        vec3 w = s*f - normalize(at)*f; float r = 0.16 + 0.55*(h - 0.45), t = length(w)/r; if (t > 1.6) continue; vec3 out_ = w/max(length(w), 1e-4);
        float wall = smoothstep(0.45, 0.80, t)*(1.0 - smoothstep(0.90, 1.0, t)), apron = smoothstep(0.98, 1.08, t)*(1.0 - smoothstep(1.1, 1.6, t));
        nn += out_*(apron*0.35 - wall*0.85)*deep; k *= 1.0 - 0.26*deep*(1.0 - smoothstep(0.70, 0.95, t)); k += 0.13*deep*smoothstep(0.86, 1.0, t)*(1.0 - smoothstep(1.0, 1.5, t)); } }
void shade() {
    float d = length(rel); vec3 N = normalize(n);
    ivec3 t = ivec3(floor(lp*misc.z)) + 4096, t2 = ivec3(floor(lp*misc.z*0.31)) + 4096;
    float a = hash(t), b = hash(t2); bool glow = fl.x > 0.5;
    if (thermal()) {
        float T = 0.15 + 0.05*b + 0.04*N.y;
        if (c.a > 0.99) T += 0.06 + misc.x*0.75; else T = mix(T, 0.40 + 0.58*c.a + 0.06*(a-0.5) + 0.06*N.y, fl.y * step(0.02, c.a));   // murk's own heat values
        o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + lights(rel,N).r*0.1), 1); return;
    }
    if (misc.w < -5.5) {   // inside buildings and tunnels (rooms.glsl). -6 to -11 the texture sets, -20 painted steel, -21 a grating, -22 whatever stands around, and its lit parts as bright as misc.y
        vec3 wp = v.cam.xyz + rel, sp, q; float wet = 0.0; int m = int(0.5 - misc.w);
        if (m == 22 && glow) { o = vec4(mix(c.rgb*misc.y, vec3(0.0), fogAmt(rel, 1.3)), 1); return; }
        if (m < 20) { built = true; q = roomSet(m - 5, wp, N, wet); }
        else if (m == 21) { vec2 g = abs(fract(wp.xz/vec2(0.034, 0.10)) - 0.5); float k = near_(wp.xz, 0.034); if (abs(n.y) > 0.5 && k > 0.35 && g.x < 0.33 && g.y < 0.42) discard; q = steel(wp, N, c.rgb, wet)*mix(0.62, 1.0, k); }
        else q = m == 20 ? steel(wp, N, c.rgb, wet) : grimy(wp, N, c.rgb, c.a, wet);
        if (!dark()) { vec3 V_ = -rel/d; float dl = daylight(N), sh = pow(max(dot(reflect(-V_, N), normalize(vec3(-0.30, 0.90, -0.30))), 0.0), 14.0); if (v.air.g < 0.0055) q *= 0.45; q *= 1.5; q = q*dl + q*lights(rel, N)*3.0 + vec3(0.05, 0.055, 0.055)*sh*wet*max(dl, 0.0); o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }   // outside (yard.h): the same things by daylight
        vec3 li = darkLights(rel, N, mix(10.0, 46.0, wet), sp); o = vec4(mix(expose(q*(li*3.0 + daylight(N)*DIM) + sp*(0.03 + 0.55*wet*wet)), vec3(0.0), fogAmt(rel, 1.0)), 1); return; }
    if (misc.w < -4.5) {   // what's dug out under the ground: dirt with stones in it, eaten smooth and shiny by the acid. c.a: how much daylight gets there
        vec3 w = v.cam.xyz + rel, p = vec3(w.x, w.y, w.z); float l0 = lump(p*0.55), l1 = lump(p*1.9 + 7.0), l2 = lump(p*6.5 + 21.0), g = hash(ivec3(floor(p*9.0)) + 4096), st = smoothstep(0.58, 0.66, l1*0.6 + l2*0.4), lay = 0.5 + 0.5*sin(w.y*5.0 + l0*7.0);
        vec3 q = mix(vec3(0.100, 0.082, 0.062), vec3(0.165, 0.140, 0.108), l0*0.6 + lay*0.4)*(0.62 + 0.34*g + 0.36*l2); q = mix(q, vec3(0.21, 0.21, 0.20)*(0.55 + 0.6*l2), st*0.75);
        N = normalize(N + (vec3(l1, l2, lump(p*1.9 + 33.0)) - 0.5)*0.75); vec3 V_ = -rel/d, s = vec3(0.0); for (int i = 0; i < 8; i++) { if (v.lp[i].w <= 0.0) break; vec3 e = v.lp[i].xyz - rel; float l = length(e), a_ = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb*a_*a_*cone(i, rel)*pow(max(dot(reflect(-V_, N), e/max(l, 1e-3)), 0.0), 14.0); }
        q = q*daylight(N)*min(1.0, c.a*1.27) + q*lights(rel, N)*5.0 + s*0.16; o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
    if (misc.w < -3.5) {   // canopy's bark: long furrows running up the trunk (misc.x 0) or out along the branch (1), wet, with moss on whatever faces up
        vec3 p = misc.x > 0.5 ? lp.xzy : vec3(lp.x, v.cam.y + rel.y, lp.z), s = p*vec3(5.5, 0.9, 5.5); float f0 = lump(s), f1 = lump(s*2.3 + 17.0), f2 = lump(p*vec3(26.0, 6.0, 26.0));
        float fur = 1.0 - abs(f0 - 0.5)*2.0, rut = smoothstep(0.72, 0.98, fur*0.7 + (1.0 - abs(f1 - 0.5)*2.0)*0.35); vec3 e = vec3(lump(s + vec3(0.35, 0.0, 0.0)) - f0, 0.0, lump(s + vec3(0.0, 0.0, 0.35)) - f0); if (misc.x > 0.5) e = e.xzy;
        N = normalize(N - e*1.1); float m = smoothstep(0.35, 0.75, (misc.x > 0.5 ? N.y*0.75 : 0.10 - 0.25*n.z) + (lump(p*vec3(1.3, 0.35, 1.3) + 5.0) - 0.5)*1.3 + f2*0.25); vec3 q = c.rgb*(0.55 + 0.75*f2 + 0.35*f1)*(1.0 - 0.70*rut); q = mix(q, vec3(0.085, 0.135, 0.050)*(0.55 + 0.9*f2), m);
        vec3 V_ = -rel/d; float sp = pow(max(dot(reflect(-V_, N), normalize(vec3(-0.30, 0.90, -0.30))), 0.0), 12.0)*(1.0 - m); q = q*daylight(N) + q*lights(rel, N)*4.0 + vec3(0.05, 0.065, 0.062)*sp*gloom;
        o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
    if (misc.w < -2.5) {   // the moon: craters on craters in fine dust, the light bent by their walls. lp is on the unit ball, and the ball is never turned, so it's the normal too
        vec3 s = normalize(lp), nn = s; float k = 1.0; vec2 dust = vec2(lump(s*12.0), lump(s*62.0)); k = 0.80 + 0.26*dust.x + 0.14*dust.y;
        craters(s, 3.4, 11, 1.0, k, nn); craters(s, 12.0, 12, 0.9, k, nn); craters(s, 38.0, 13, 0.7, k, nn); nn = normalize(nn + (vec3(lump(s*180.0), lump(s.yzx*180.0 + 9.0), lump(s.zxy*180.0 + 31.0)) - 0.5)*0.22);
        vec3 shine = spaceCol(vec3(0.35, 0.95, 0.80), vec3(1.0, 0.45, 0.62), vec3(0.42, 0.78, 1.0))*max(dot(nn, v.men[0].xyz), 0.0)*0.30;   // light off the giant planet
        o = vec4(mix(c.rgb*k*(0.90 + 0.16*a)*(daylight(nn) + shine),skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
    if (misc.w < -0.5) {   // blackout's walls, pillars and ceiling (-1) and its crates (-2)
        if (!dark()) {   // out in the open: the same concrete by daylight, without the green paint
            vec3 wq = v.cam.xyz + rel; wq.y += 14.0; vec3 cq = concrete(wq, N)*1.15; if (heaven()) { cq = mix(cq, vec3(dot(cq, vec3(0.33))), 0.6)*vec3(1.02, 1.08, 1.16); if (abs(N.y) < 0.5) cq *= 0.72 + 0.30*vnoise(vec2((abs(N.x) > 0.5 ? wq.z : wq.x)*1.7, wq.y*0.09), 256, 67) + 0.10*N.x; else if (N.y < 0.0) cq *= 0.62; }   /* up in the clouds: blue gray, streaked by the rain, dark from below */ if (v.air.g < 0.0055) cq *= 0.45;   /* down in a hollow it's damp and dirty */ cq =cq*daylight(N) + cq*lights(rel, N)*4.0; o = vec4(mix(cq, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
        built = true; float we = 0.10; vec3 wp = v.cam.xyz + rel, q = misc.w < -1.5 ? grimy(wp, N, planks(lp, wp, N, c.rgb)*1.15, 0.0, we) : aged(wp, N, concrete(wp, N), we), sp, li = darkLights(rel, N, 14.0, sp); o = vec4(mix(expose(q*(li*3.0 + daylight(N)*DIM) + sp*0.04), vec3(0.0), fogAmt(rel, 1.0)), 1); return; }
    if (glow && misc.y > 9.5) {   // lit from inside (street lantern heads): the vertex colour times misc.y - 9, barely touched by the fog
        o = vec4(mix(c.rgb*(misc.y - 9.0), skyCol(rel/d), fogAmt(rel, 1.6)), 1); return; }
    if (misc.y < -4.5) {   // punchbowl's sudden death: a boxing glove lit up like a hot coal, pulsing, with a white-hot rim. -5 just starting, -6 full
        float hot = clamp(-misc.y - 5.0, 0.0, 1.0), pu = 0.80 + 0.20*sin(v.cam.w*11.0 + misc.x); vec3 V_ = -rel/d, L = normalize(vec3(-0.52, 0.75, -0.42));
        float rim = pow(1.0 - max(dot(N, V_), 0.0), 2.0), sp = pow(max(dot(reflect(-V_, N), L), 0.0), 40.0);
        vec3 q = c.rgb * (0.55 + 0.45*max(dot(N, L), 0.0) + 0.20*N.y) + sp*0.9 + hot*pu*(c.rgb*0.85 + rim*vec3(1.6, 0.95, 0.35));
        o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0 + hot)), 1); return; }
    if (misc.y < -1.5) {   // glossy latex (balloons): -2 a party balloon, below -3 gold foil. A hot highlight, a rim, and the lamps caught in it
        float g = -misc.y - 2.0; vec3 V_ = -rel/d, L = normalize(vec3(-0.52, 0.75, -0.42)), R = reflect(-V_, N);
        float sp = pow(max(dot(R, L), 0.0), 40.0), rim = pow(1.0 - max(dot(N, V_), 0.0), 3.0), band = 0.5 + 0.5*sin(dot(R, vec3(7.0, 11.0, 5.0)) + v.cam.w*0.6);
        vec3 q = c.rgb * (0.5 + 0.55*max(dot(N, L), 0.0) + 0.25*N.y) * mix(1.0, 0.75 + 0.8*band, clamp(g, 0.0, 1.0));
        q += c.rgb*lights(rel,N)*3.0 + vec3(1.0)*sp*(0.9 + g*1.6) + c.rgb*rim*(0.35 + 0.5*g) + (g > 0.5 ? c.rgb*0.35 : vec3(0.0));
        o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
    if (misc.y < -0.5) {   // lava (spire pits): bright melt sliding under a dark crust, lit from inside
        vec2 w = v.cam.xz + rel.xz; float tt = v.cam.w;
        float h = vnoise(w*0.5 + vec2(tt*0.22, tt*0.09), 256, 7)*0.62 + vnoise(w*1.5 - vec2(tt*0.15, -tt*0.3), 512, 8)*0.38;
        vec3 lav = mix(vec3(0.6, 0.07, 0.01), vec3(1.5, 0.6, 0.1), smoothstep(0.38, 0.72, h)); lav = mix(lav, vec3(1.9, 1.35, 0.45), smoothstep(0.78, 0.92, h)); lav = mix(lav, vec3(0.09, 0.03, 0.02), smoothstep(0.34, 0.22, h) * 0.85);
        o = vec4(mix(lav, skyCol(rel/d), fogAmt(rel, 1.0) * 0.7), 1); return; }
    if (fl.x > 0.15 && fl.x < 0.5) {   // clay: the soldiers. Thumb dents bend the light, and on the living a few of them move 8 times a second, like a model touched between frames
        float gl = clamp((fl.x*127.0 - 24.0)/36.0, 0.0, 1.0), tick = misc.y > 0.0 ? mod(floor(v.cam.w*8.0), 64.0)*7.0 : 0.0; vec3 p = lp*34.0, p2 = lp*24.0 + tick;
        vec3 dent = vec3(lump(p), lump(p.yzx + 40.0), lump(p.zxy + 90.0)) - 0.5, boil = vec3(lump(p2), lump(p2.yzx + 40.0), lump(p2.zxy + 90.0)) - 0.5;
        bool hide = fl.x > 0.4764;   // the boxing glove's leather: stretched smooth, only a fine grain in it and a proper shine
        if (hide) gl = 1.0; N = normalize(N + (hide ? dent*0.07 + boil*0.04 : dent*0.75 + boil*0.22)); float m = hide ? 0.44 + 0.12*lump(lp*160.0) : lump(lp*70.0), dl = daylight(N); vec3 V_ = -rel/d, L = normalize(vec3(-0.52, 0.75, -0.42));
        if (dark()) {   // blackout: no daylight to rim him with, only whatever flash he's caught in
            vec3 sp, li = darkLights(rel, N, mix(5.0, 24.0, gl), sp), q = c.rgb*(0.86 + 0.32*m)*(li*4.0 + dl*1.4) + sp*(0.10 + 0.40*gl) + li*c.rgb*pow(1.0 - max(dot(N, V_), 0.0), 3.0);
            o = vec4(mix(expose(q), vec3(0.0), fogAmt(rel, 1.0)), 1); return; }
        vec3 q = c.rgb*(0.86 + 0.32*m)*dl + c.rgb*lights(rel, N)*4.0;
        q += (0.02 + 0.10*gl)*max(dl, 0.0)*pow(max(dot(reflect(-V_, N), L), 0.0), mix(5.0, 22.0, gl)) + c.rgb*0.30*pow(1.0 - max(dot(N, V_), 0.0), 3.0);   // the shine on rubber, a faint soft edge
        if (hide) q += 0.22*max(dl, 0.0)*pow(max(dot(reflect(-V_, N), L), 0.0), 34.0);
        if (c.a > 0.99) q += vec3(0.8, 0.16, 0.03)*misc.x*misc.x*0.35;   // a gun barrel, hot from shooting
        if (hell()) q = q*vec3(0.95, 0.72, 0.62) + c.rgb*vec3(0.55, 0.13, 0.03)*(0.35 + 0.65*max(0.0, -N.y));
        if (tox()) q = q*vec3(1.05, 0.98, 1.25) + c.rgb*vec3(0.25, 0.85, 0.12)*(0.25 + 0.75*max(0.0, -N.y));
        if (room()) q = (q*1.15 + c.rgb*0.35)*roomTint();
        o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
    if (glow && c.a > 0.91 && c.a < 0.93) {   // the gas mask's lenses (heat .92; drones and such glow at .9). misc.y: 1 + the player's colour slot when they glow, a sixteenth of that when they're only coloured glass, 0 when he's dead
        const vec3 EC[8] = vec3[](vec3(1,0,0), vec3(0,1,0.8), vec3(0,1,0), vec3(1,0,1), vec3(1,1,0), vec3(0,0.15,1), vec3(1,0.5,0), vec3(0.55,0,1));
        bool lit = misc.y > 0.9; int k = int((lit ? misc.y : misc.y*16.0) + 0.5) - 1; vec3 ec = (k >= 0 && k < 8) ? EC[k] : vec3(1.0,0.16,0.10);
        if (!lit) {   // unlit glass, with a shine: coloured on the living, grey on the dead
            vec3 V_ = -rel/d, g = misc.y > 0.0 ? ec*0.75 + 0.03 : vec3(0.20), sp = vec3(0.0), q; float rim = pow(1.0 - max(dot(N, V_), 0.0), 3.0);
            if (dark()) q = expose(g*(darkLights(rel, N, 30.0, sp)*4.0 + daylight(N)*1.4) + sp*0.6);
            else q = g*(daylight(N) + lights(rel, N)*4.0) + max(daylight(N), 0.0)*(0.35*pow(max(dot(reflect(-V_, N), normalize(vec3(-0.52, 0.75, -0.42))), 0.0), 20.0) + 0.12*rim);
            o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return; }
        o = vec4(mix(ec*(0.92+0.08*a), skyCol(rel/d), fogAmt(rel, v.fog.y)), 1); return; }
    vec3 q = c.rgb * (0.70 + 0.34*a + 0.30*b) * daylight(N); q += c.rgb*lights(rel,N)*4.0; if (c.a > 0.99) q += vec3(0.8,0.16,0.03)*misc.x*misc.x*0.35;
    if (hell()) q = q*vec3(0.95, 0.72, 0.62) + c.rgb*vec3(0.55, 0.13, 0.03)*(0.35 + 0.65*max(0.0, -N.y));   // hell: everything lit red from the lava below
    if (tox()) q = q*vec3(1.05, 0.98, 1.25) + c.rgb*vec3(0.25, 0.85, 0.12)*(0.25 + 0.75*max(0.0, -N.y));   // punchbowl: the acid's green coming up from under everything
    if (room()) q = (q*1.15 + c.rgb*0.35)*roomTint();   // panoptik: light from everywhere, off the floor too
    o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
void main() {
    if (!jungle() || thermal()) { shade(); return; }
    float y = v.cam.y + rel.y, up = y - v.lc[0].w; if (up < 0.0) { o = vec4(voidCol(normalize(rel)), 1); return; }   // canopy: whatever is under the void's surface is gone, and what's close to it is on its way
    gloom = mix(0.50, 1.20, smoothstep(0.0, 90.0, y)); shade(); o.rgb = mix(voidCol(normalize(rel)), o.rgb, smoothstep(0.0, 11.0, up));
}
