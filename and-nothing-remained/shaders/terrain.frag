#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec2 wxz; layout(location=2) in vec3 nrm;
layout(location=0) out vec4 o;
#include "rooms.glsl"
void main() {
    if (mouth(vec3(wxz.x, v.cam.y + rel.y, wxz.y))) discard;
    vec3 n = normalize(nrm); float d = length(rel);
    int W = int(WORLD);   // every pattern repeats exactly once across the map, whichever size it is
    float big = vnoise(wxz/8.0, W/8, 1), med = vnoise(wxz, W, 2);
    ivec2 t = ivec2(floor(wxz*8.0)) & (W*8 - 1); float tex = mix(hash(ivec3(t, 3)), 0.5, smoothstep(6.0, 30.0, d));
    ivec2 t2 = ivec2(floor(wxz*2.0)) & (W*2 - 1); float tex2 = mix(hash(ivec3(t2, 5)), 0.5, smoothstep(15.0, 60.0, d));
    if (thermal()) { float T = 0.12 + 0.06*big + 0.05*med + 0.04*tex2 + 0.10*dot(n, vec3(-0.6,0.35,-0.72)); o = vec4(vec3(mix(T, 0.10, fogAmt(rel,1.0)) + lights(rel,n).r*0.15), 1); return; }
    if (dark()) {   // blackout: a poured floor, damp in patches, so a flash skids across it
        if (v.air.w < -0.5) {   // the ground floor of a room made of something else (there's no wind in there: the number says which)
            built = true; vec3 N = vec3(0.0, 1.0, 0.0), s_, q; float we; q = roomSet(int(0.5 - v.air.w), vec3(wxz.x, 0.0, wxz.y), N, we); vec3 li = darkLights(rel, N, mix(10.0, 46.0, we), s_); o = vec4(mix(expose(q*(li*3.0 + daylight(N)*DIM) + s_*(0.03 + 0.55*we*we)), vec3(0.0), fogAmt(rel, 1.0)), 1); return; }
        built = true; n = vec3(0.0, 1.0, 0.0); vec3 wp = v.cam.xyz + rel, c, sp; float dry = 0.0, w = vnoise(wxz*0.55, 128, 67)*0.60 + rough(wxz*1.9, 170)*0.40, wet = smoothstep(0.54, 0.58, w); c = aged(wp, n, concrete(wp, n)*0.80, dry);
        vec3 nn = normalize(n + vec3(tex2 - 0.5, 0.0, tex - 0.5)*0.05*(1.0 - wet)), li = darkLights(rel, nn, mix(10.0, 90.0, wet), sp); c *= 1.0 - 0.45*wet;
        o = vec4(mix(expose(c*li*3.0 + c*daylight(n)*DIM + sp*(0.05 + 0.75*wet)), vec3(0.0), fogAmt(rel, 1.0)), 1); return;
    }
    if (hell()) {   // a lava sea: slow rivers of melt between cooling black crust
        float tt = v.cam.w; float h = vnoise(wxz/8.0 + vec2(tt*0.030, tt*0.018), 64, 11)*0.6 + vnoise(wxz/2.0 - vec2(tt*0.07, -tt*0.05), 256, 12)*0.4;
        vec3 rock = vec3(0.075, 0.035, 0.03) * (0.7 + 0.5*tex) * daylight(n);
        vec3 lav = mix(vec3(0.75, 0.12, 0.02), vec3(1.6, 0.72, 0.12), smoothstep(0.6, 0.82, h)); lav = mix(lav, vec3(1.9, 1.4, 0.5), smoothstep(0.84, 0.95, h));
        vec3 c = mix(rock, lav, smoothstep(0.46, 0.58, h));
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0) * 0.85), 1); return;
    }
    if (tox()) {   // punchbowl: the acid (flat at y = 0) and the island standing in it
        float y = v.cam.y + rel.y, tt = v.cam.w;
        if (y < 0.02) {
            vec2 q = wxz + vec2(vnoise(wxz*0.35 + tt*0.10, 256, 41), vnoise(wxz*0.35 - tt*0.08, 256, 42))*3.0;
            float a = vnoise(q*0.5 + vec2(tt*0.10, -tt*0.06), 256, 43)*0.6 + vnoise(q*1.7 - vec2(tt*0.16, tt*0.12), 512, 44)*0.4, vein = 1.0 - smoothstep(0.0, 0.07, abs(a - 0.5));
            vec3 c = mix(vec3(0.06, 0.34, 0.03), vec3(0.28, 0.80, 0.08), smoothstep(0.25, 0.75, a)) + vec3(0.30, 0.55, 0.10)*vein*0.55;
            float shore = smoothstep(-0.75, -0.02, heightAt(wxz) + (vnoise(wxz*2.0 + tt*0.35, 512, 45) - 0.5)*0.35); c = mix(c, vec3(0.78, 1.05, 0.38), shore*(0.65 + 0.15*sin(tt*2.0 + wxz.x + wxz.y)));   // froth where it eats at the shore
            float gz = pow(1.0 - clamp(-rel.y/d, 0.0, 1.0), 4.0); c = mix(c, skyCol(rel/d)*1.4, gz*0.30);
            o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.15)), 1); return;
        }
        vec3 dirt = mix(vec3(0.19, 0.15, 0.19), vec3(0.33, 0.28, 0.31), big*0.4 + med*0.6), moss = vec3(0.20, 0.27, 0.11);
        vec3 c = mix(dirt, moss, smoothstep(0.52, 0.72, med*0.6 + big*0.4)*step(0.8, n.y)*0.8) * (0.66 + 0.36*tex + 0.24*tex2);
        c = mix(c, vec3(0.12, 0.10, 0.13)*(0.7 + 0.6*tex), smoothstep(0.88, 0.70, n.y));   // bare rock down the sides
        c *= daylight(n); c += c*lights(rel, n)*4.0; c += vec3(0.10, 0.42, 0.04)*smoothstep(1.1, 0.0, y)*(0.75 + 0.4*tex2);   // stained and lit by the acid
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return;
    }
    if (room()) {   // panoptik: clean white floor panels, 2 m square, hairline seams, a heavier joint every 8 m, a faint sheen toward the horizon
        vec2 q = wxz/2.0, e = 0.5 - abs(fract(q) - 0.5), w = max(fwidth(q), vec2(1e-4)); ivec2 id = ivec2(floor(q));
        vec2 q8 = wxz/8.0, e8 = 0.5 - abs(fract(q8) - 0.5), w8 = max(fwidth(q8), vec2(1e-4));
        vec2 s = (1.0 - smoothstep(vec2(0.006), vec2(0.006) + w*1.2, e)) * min(vec2(1.0), 0.012/w), s8 = (1.0 - smoothstep(vec2(0.0035), vec2(0.0035) + w8*1.2, e8)) * min(vec2(1.0), 0.007/w8);   // thinner than a pixel: fade it, don't shimmer
        vec3 c = vec3(0.865, 0.880, 0.895) + (hash(ivec3(id & (W/2 - 1), 61)) - 0.5)*0.022;
        c += 0.018*(1.0 - smoothstep(0.012, 0.05, min(e.x, e.y))) * (1.0 - smoothstep(4.0, 16.0, d));   // a soft bevel up close
        c = mix(c, vec3(0.62, 0.66, 0.70), max(s.x, s.y)*0.75); c = mix(c, vec3(0.44, 0.48, 0.53), max(s8.x, s8.y)*0.85);
        vec2 bolt = abs(abs(fract(q) - 0.5) - 0.44); c = mix(c, vec3(0.66, 0.69, 0.72), (1.0 - smoothstep(0.006, 0.010, length(bolt)))*(1.0 - smoothstep(3.0, 9.0, d)));   // a small fixing in each corner
        c = c*roomTint(); c += c*lights(rel, n)*0.5; float gz = pow(1.0 - clamp(-rel.y/d, 0.0, 1.0), 5.0); c = mix(c, vec3(0.97, 0.98, 1.0)*roomTint(), gz*0.6);
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return;
    }
    if (desert()) {   // freight: the desert going by under the train. Everything is sampled where the ground was, so it all slides toward +z
        float sc = mod(v.cam.w * TRAIN_SPEED, WORLD); vec2 q = wxz - vec2(0.0, sc); float dx = abs(q.x - TRAIN_X);
        float b1 = vnoise(q/8.0, 64, 21), b2 = vnoise(q/2.0, 256, 22), b3 = vnoise(q, 512, 23);
        ivec2 tq = ivec2(floor(q*4.0)) & 2047; float grain = mix(hash(ivec3(tq, 24)), 0.5, smoothstep(4.0, 24.0, d));   // coarse grain: at 80 km/h anything finer just shimmers
        vec3 sand = mix(vec3(0.60, 0.38, 0.21), vec3(0.80, 0.56, 0.33), b1*0.6 + b2*0.4) * (0.86 + 0.22*grain);
        sand = mix(sand, vec3(0.47, 0.29, 0.16), smoothstep(0.62, 0.76, b2*0.7 + b3*0.3)*0.6);           // darker hardpan
        sand = mix(sand, vec3(0.88, 0.66, 0.42), smoothstep(0.70, 0.85, b1*0.5 + b3*0.5)*0.4);           // pale drifts
        float bal = 1.0 - smoothstep(2.7, 3.5, dx + (b3 - 0.5)*0.6);
        vec3 c = mix(sand, vec3(0.36, 0.31, 0.27) * (0.7 + 0.5*grain), bal);                              // the ballast bed
        float tz = fract(q.y / 0.64); if (dx < 1.65 && tz < 0.4) c = vec3(0.24, 0.16, 0.10) * (0.8 + 0.35*grain);   // sleepers, 800 to the loop so the scroll wraps cleanly
        if (abs(dx - 0.93) < 0.05) c = vec3(0.58, 0.53, 0.50);                                          // the rails
        c *= daylight(n) * vec3(1.08, 1.0, 0.92); c += c*lights(rel, n)*5.0;
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return;
    }
    if (lot()) {   // poplot: asphalt, painted stalls back to back, a dashed line down each aisle, a kerbed island under each lamp. Repeats every 32 m
        vec2 w = wxz; float px = mod(w.x, 32.0), pz = mod(w.y, 16.0), sx = mod(w.x, 32.0/12.0);
        float b1 = vnoise(w/6.0, 128, 31), b2 = vnoise(w*0.7, 512, 32);
        vec3 c = vec3(0.17, 0.17, 0.18) * (0.82 + 0.25*tex + 0.12*tex2 + 0.18*b1);
        c = mix(c, vec3(0.24, 0.24, 0.245), smoothstep(0.66, 0.78, b2*0.6 + b1*0.4) * 0.6);                    // patched, paler tarmac
        float fw = max(fwidth(px), 0.002), paint = 0.0;
        if (pz < 11.0) {
            paint = max(paint, 1.0 - smoothstep(0.05, 0.05 + fw*1.5, min(sx, 32.0/12.0 - sx)));                    // stall lines
            paint = max(paint, 1.0 - smoothstep(0.05, 0.05 + fw*1.5, abs(pz - 5.5)));                              // the line down the middle
            float oil = vnoise(w*1.3, 512, 33); c *= 1.0 - smoothstep(0.72, 0.85, oil) * 0.35 * (1.0 - smoothstep(1.2, 2.0, abs(mod(pz, 5.5) - 2.75)));   // oil where engines sat
        } else {
            float dash = step(fract(w.x / 4.0), 0.5); paint = max(paint, dash * (1.0 - smoothstep(0.06, 0.06 + fw*1.5, abs(pz - 13.5))));   // dashed down the aisle
        }
        vec3 pc = mod(floor(w.y / 16.0), 2.0) < 0.5 ? vec3(0.78, 0.78, 0.74) : vec3(0.80, 0.68, 0.22);           // alternate rows white and yellow
        c = mix(c, pc * (0.75 + 0.3*tex), paint * (0.85 - 0.4*smoothstep(0.55, 0.75, b2)));                    // worn paint
        float isl = step(min(px, 32.0 - px), 0.55) * step(abs(mod(w.y, 32.0) - 5.5), 1.5);
        if (isl > 0.5) c = vec3(0.46, 0.45, 0.42) * (0.85 + 0.25*tex);
        c *= daylight(n) * 0.85; c += c*lights(rel, n)*6.0;
        o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1); return;
    }
    float grass = smoothstep(0.30, 0.62, big*0.65 + med*0.35 + (n.y-0.9)*0.9);
    vec3 soil = vec3(0.105, 0.098, 0.088), turf = vec3(0.150, 0.158, 0.118);
    if (frost()) { float rock = smoothstep(0.80, 0.70, n.y) * 0.8 + smoothstep(0.62, 0.78, med*0.7 + big*0.3)*0.25; soil = vec3(0.17, 0.17, 0.18); turf = vec3(0.40, 0.42, 0.45); grass = 1.0 - rock; }   // snow, with dark rock showing where it's steep
    vec3 c = mix(soil, turf, grass) * (0.66 + 0.40*tex + 0.20*tex2 + 0.12*med);
    c *= daylight(n); c += c*lights(rel, n)*5.0;
    o = vec4(mix(c, skyCol(rel/d), fogAmt(rel, 1.0)), 1);
}
