#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 lp; layout(location=3) in vec4 c; layout(location=4) flat in vec4 misc; layout(location=5) flat in vec2 fl;
layout(location=0) out vec4 o;
#include "rooms.glsl"
#include "city.glsl"
// Three steps: what it's made of, the light on it, and the two put together. Every big function (roomSet, steel, grimy, concrete, darkLights, skyCol) is called in exactly
// ONE place, because the compiler pastes a function in wherever it's called: with them all over this file the driver needed 25 seconds for it, on a black window
void main() {
    float d = length(rel); vec3 N = normalize(n), V_ = -rel/d, wp = v.cam.xyz + rel; const vec3 L = normalize(vec3(-0.52, 0.75, -0.42)), UP = normalize(vec3(-0.30, 0.90, -0.30));
    ivec3 t = ivec3(floor(lp*misc.z)) + 4096, t2 = ivec3(floor(lp*misc.z*0.31)) + 4096;
    float a = hash(t), b = hash(t2); bool glow = fl.x > 0.5, th = thermal(), dk = dark();
    const int PLAIN = 0, ROOM = 1, CAVE = 2, WALL = 3, CLAY = 4, LENS = 5, TOWN = 6; int kind = PLAIN, set = -1; bool isSteel = false, isGrimy = false, isConcrete = false;
    vec3 q = c.rgb, base = c.rgb; float wet = 0.0, gl = 0.0, rust = 0.0, k = 1.0, fine = 1.0;   // fine: how much finer the dirt is than usual

    // ---- what it's made of
    if (misc.w < -29.5) { kind = TOWN; q = townMat(vec3(lp.x, wp.y, lp.z), N, c, fl.x, wet); }   // the buildings of a city (city.glsl). Through the thermal scope too: it has to see into the open windows
    else if (!th) {
        if (misc.w < -5.5) {   // inside buildings and tunnels (rooms.glsl). -6 to -11 the texture sets, -20 painted steel, -21 a grating, -22 whatever stands around, and its lit parts as bright as misc.y
            int m = int(0.5 - misc.w); kind = ROOM;
            if (m > 21 && glow) { o = vec4(mix(c.rgb*misc.y, vec3(0.0), fogAmt(rel, 1.3)), 1); return; }
            if (m < 20) { built = true; set = m - 5; } else if (m == 24) wet = 0.8; /* clean and wet: an eye */ else if (m > 21) { isGrimy = true; rust = c.a; if (m == 23) fine = 3.0; /* what you get close to */ } else isSteel = true;
            if (m == 21) { vec2 g = abs(fract(wp.xz/vec2(0.034, 0.10)) - 0.5); k = near_(wp.xz, 0.034); if (abs(n.y) > 0.5 && k > 0.35 && g.x < 0.33 && g.y < 0.42) discard; k = mix(0.62, 1.0, k); } }
        else if (misc.w < -4.5) {   // what's dug out under the ground: dirt with stones in it, eaten smooth and shiny by the acid. c.a: how much daylight gets there
            kind = CAVE; vec3 p = wp; float l0 = lump(p*0.55), l1 = lump(p*1.9 + 7.0), l2 = lump(p*6.5 + 21.0), g = hash(ivec3(floor(p*9.0)) + 4096), st = smoothstep(0.58, 0.66, l1*0.6 + l2*0.4), lay = 0.5 + 0.5*sin(p.y*5.0 + l0*7.0);
            q = mix(vec3(0.100, 0.082, 0.062), vec3(0.165, 0.140, 0.108), l0*0.6 + lay*0.4)*(0.62 + 0.34*g + 0.36*l2); q = mix(q, vec3(0.21, 0.21, 0.20)*(0.55 + 0.6*l2), st*0.75);
            N = normalize(N + (vec3(l1, l2, lump(p*1.9 + 33.0)) - 0.5)*0.75); }
        else if (misc.w < -0.5) {   // concrete walls, pillars and ceilings (-1) and the crates (-2)
            kind = WALL; if (!dk) isConcrete = true; else { built = true; gl = 14.0; if (misc.w < -1.5) isGrimy = true; else { isConcrete = true; set = 0; } } }
        else if (fl.x > 0.15 && fl.x < 0.5) {   // clay. Thumb dents bend the light, and on the living a few of them move 8 times a second, like a model touched between frames
            kind = CLAY; gl = clamp((fl.x*127.0 - 24.0)/36.0, 0.0, 1.0); float tick = misc.y > 0.0 ? mod(floor(v.cam.w*8.0), 64.0)*7.0 : 0.0; vec3 p = lp*34.0, p2 = lp*24.0 + tick;
            vec3 dent = vec3(lump(p), lump(p.yzx + 40.0), lump(p.zxy + 90.0)) - 0.5, boil = vec3(lump(p2), lump(p2.yzx + 40.0), lump(p2.zxy + 90.0)) - 0.5; N = normalize(N + dent*0.75 + boil*0.22); q = c.rgb*(0.86 + 0.32*lump(lp*70.0)); }
        else if (glow && c.a > 0.91 && c.a < 0.93) {   // the gas mask's lenses (heat .92; drones and such glow at .9). misc.y: 1 + the player's colour slot when they glow, a sixteenth of that when they're only coloured glass, 0 when he's dead
            const vec3 EC[8] = vec3[](vec3(1,0,0), vec3(0,1,0.8), vec3(0,1,0), vec3(1,0,1), vec3(1,1,0), vec3(0,0.15,1), vec3(1,0.5,0), vec3(0.55,0,1));
            bool lit = misc.y > 0.9; int e = int((lit ? misc.y : misc.y*16.0) + 0.5) - 1; vec3 ec = (e >= 0 && e < 8) ? EC[e] : vec3(1.0,0.16,0.10); kind = LENS; q = misc.y > 0.0 ? ec*0.75 + 0.03 : vec3(0.20); if (lit) { kind = -1; q = ec*(0.92+0.08*a); } }
        if (isConcrete) base = concrete(dk ? wp : wp + vec3(0.0, 14.0, 0.0), N); else if (isGrimy && kind == WALL) base = planks(lp, wp, N, c.rgb)*1.15;
        if (set >= 0) q = roomSet(set, wp, N, base, wet); else if (isSteel) q = steel(wp, N, c.rgb, wet)*k; else if (isGrimy) q = grimy(wp*fine, N, base, rust, wet); else if (isConcrete) q = base*1.15;
    }

    // ---- the light on it: li from the lamps, sp its shine (only in the dark), dl the daylight
    vec3 sp = vec3(0.0), li; if (kind == ROOM) gl = mix(10.0, 46.0, wet); float shine = kind == CLAY ? mix(5.0, 24.0, gl) : kind == LENS ? 30.0 : gl, dl = daylight(N);
    if (dk) li = darkLights(rel, N, shine, sp); else li = lamps(rel, N);

    // ---- and together
    if (th) {
        float T = 0.15 + 0.05*b + 0.04*N.y; if (c.a > 0.99) T += 0.06 + misc.x*0.75; else T = mix(T, 0.40 + 0.58*c.a + 0.06*(a-0.5) + 0.06*N.y, fl.y * step(0.02, c.a));   // murk's own heat values
        o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + li.r*0.1), 1); return; }
    float fogK = 1.0;
    if (kind == ROOM) {
        if (dk) q = expose(q*(li*3.0 + dl*DIM) + sp*(0.03 + 0.55*wet*wet));
        else { if (v.air.g < 0.0055) q *= 0.45; q *= 1.5; q = q*dl + q*li*3.0 + vec3(0.05, 0.055, 0.055)*pow(max(dot(reflect(-V_, N), UP), 0.0), 14.0)*wet*max(dl, 0.0); } }   // outside (yard.h): the same things by daylight
    else if (kind == CAVE) { vec3 s = vec3(0.0); for (int i = 0; i < 8; i++) { if (v.lp[i].w <= 0.0) break; vec3 e = v.lp[i].xyz - rel; float l = length(e), a_ = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb*a_*a_*cone(i, rel)*pow(max(dot(reflect(-V_, N), e/max(l, 1e-3)), 0.0), 14.0); }
        q = q*dl*min(1.0, c.a*1.27) + q*li*5.0 + s*0.16; }
    else if (kind == WALL) {
        if (dk) q = expose(q*(li*3.0 + dl*DIM) + sp*0.04);
        else { if (heaven()) { q = mix(q, vec3(dot(q, vec3(0.33))), 0.6)*vec3(1.02, 1.08, 1.16); if (abs(N.y) < 0.5) q *= 0.72 + 0.30*vnoise(vec2((abs(N.x) > 0.5 ? wp.z : wp.x)*1.7, (wp.y + 14.0)*0.09), 256, 67) + 0.10*N.x; else if (N.y < 0.0) q *= 0.62; }   // up in the clouds: blue gray, streaked by the rain, dark from below
            if (v.air.g < 0.0055) q *= 0.45;   // down in a hollow it's damp and dirty
            q = q*dl + q*li*4.0; } }
    else if (kind == CLAY) {
        float rim = pow(1.0 - max(dot(N, V_), 0.0), 3.0);
        if (dk) q = expose(q*(li*4.0 + dl*1.4) + sp*(0.10 + 0.40*gl) + li*c.rgb*rim);
        else { q = q*dl + c.rgb*li*4.0 + (0.02 + 0.10*gl)*max(dl, 0.0)*pow(max(dot(reflect(-V_, N), L), 0.0), mix(5.0, 22.0, gl)) + c.rgb*0.30*rim;   // the shine on rubber, a faint soft edge
            if (c.a > 0.99) q += vec3(0.8, 0.16, 0.03)*misc.x*misc.x*0.35; } }   // a gun barrel, hot from shooting
    else if (kind == LENS) {
        if (dk) q = expose(q*(li*4.0 + dl*1.4) + sp*0.6);
        else q = q*(dl + li*4.0) + max(dl, 0.0)*(0.35*pow(max(dot(reflect(-V_, N), L), 0.0), 20.0) + 0.12*pow(1.0 - max(dot(N, V_), 0.0), 3.0)); }
    else if (kind == TOWN) { q = q*dl*1.15 + q*li*4.5 + vec3(0.05, 0.055, 0.055)*pow(max(dot(reflect(-V_, N), UP), 0.0), 10.0)*wet*max(dl, 0.0); }
    else if (kind < 0) fogK = v.fog.y;  // glowing lenses
    else if (misc.y > 6.5) {   // the steel hail: dark and polished, with the sky in it, and bright points
        vec3 R = reflect(-V_, N); float tip = smoothstep(0.90, 1.35, length(lp)); q = c.rgb*dl*0.45 + c.rgb*li*3.0 + v.air.rgb*smoothstep(-0.25, 0.80, R.y)*(0.30 + 0.85*tip) + vec3(0.85, 0.90, 1.0)*max(dl, 0.0)*pow(max(dot(R, L), 0.0), 18.0)*0.9; }
    else { q = c.rgb*(0.70 + 0.34*a + 0.30*b)*dl + c.rgb*li*4.0; if (c.a > 0.99) q += vec3(0.8,0.16,0.03)*misc.x*misc.x*0.35; }
    if (!dk && v.wet.z > 0.01 && N.y > 0.6 && (kind == WALL || kind == ROOM || kind == PLAIN)) { float w_ = wp.y < v.wet.w + 1.5 ? wetAt(wp.xz) : v.wet.z; q = q*(1.0 - 0.22*w_) + v.air.rgb*w_*0.22*pow(1.0 - max(dot(N, V_), 0.0), 3.0); }   // rain on top of it
    if (kind >= 0) q *= v.day.rgb;   // the color of the daylight
    o = vec4(mix(q, skyCol(rel/d), fogAmt(rel, fogK)), 1);
}
