#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "rock.glsl"
#include "paint.glsl"
layout(push_constant) uniform P { vec4 off; vec4 cut; vec4 water; } p;
layout(location=0) in vec3 rel;
layout(location=1) in vec2 txz;
layout(location=2) in vec3 nrm;
layout(location=3) in vec3 land;   // meters to the road, town, wood
layout(location=4) in vec3 tn;
layout(location=5) in vec4 own;
layout(location=6) in float deep;
layout(location=7) in float wy;    // how high it is before the land was bent
layout(location=0) out vec4 o;
const vec3 BARE = vec3(0.155,0.140,0.135); // rock that is cut open
float pn(vec2 q, int per, int sd) {
    ivec2 i = ivec2(floor(q));
    vec2 f = q - vec2(i);
    f = f*f*(3.0-2.0*f);
    int m = per-1;
    return mix(mix(hash(ivec3(i&m,sd)), hash(ivec3((i+ivec2(1,0))&m,sd)), f.x), mix(hash(ivec3((i+ivec2(0,1))&m,sd)), hash(ivec3((i+ivec2(1,1))&m,sd)), f.x), f.y);
}
void roofOf(vec3 P, vec3 V, float d, float px) { // the underside of a cave's roof
    vec3 n = normalize(nrm), t = normalize(tn), g = cross(dFdx(rel), dFdy(rel));
    if (dot(g, n) < 0.0) g = -g;
    if (dot(g, rel) > 0.0 || land.x > 0.5) discard; // from above one looks through it, and where there is a hole
    float much = v.rock.y*(styled() ? 1.0 - 0.8*v.st[0].x : 1.0);
    if (much > 0.02 && p.off.y < 0.5) {
        Stone k = stoneAt(P, t, own.rgb, px, int(v.rock.x + 0.5), much);
        n = v.surf.x < 0.0 ? k.n : normalize(n + k.n - t);
        g_wet = k.wet;
        g_face = t;
        wetOrDark(P, rel, k.n, V);
        o = vec4(throughAir(k.c*daylight(n, k.n, v.env.y - 26.0*v.env.w)*1.05 + g_shine + k.glow, V, d, haze(d)), away(d));
        return;
    }
    vec3 q = P*vec3(1.0, 0.8, 1.0);
    float a = noise3(q/6.3), b = noise3(q/1.9 + 5.0), e = noise3(q*2.1 + 9.0), k = 1.0 - smoothstep(0.02, 0.12, px), s = 0.35;
    vec3 gr = vec3(noise3((q + vec3(s,0,0))/1.9 + 5.0), noise3((q + vec3(0,s,0))/1.9 + 5.0), noise3((q + vec3(0,0,s))/1.9 + 5.0)) - b;
    vec3 fine = vec3(noise3((q + vec3(0.12,0,0))*2.1 + 9.0), noise3((q + vec3(0,0.12,0))*2.1 + 9.0), noise3((q + vec3(0,0,0.12))*2.1 + 9.0)) - e;
    vec3 bump = gr*1.5*(1.0 - smoothstep(0.1, 0.6, px)) + fine*1.3*k;
    n = normalize(n - (bump - n*dot(bump, n)));
    t = normalize(t - (bump - t*dot(bump, t)));
    vec3 c = own.rgb*(0.62 + 0.40*a + 0.30*b + 0.16*mix(0.5, e, k));
    c *= 0.91 + 0.18*mix(0.5, hash(ivec3(floor(P*4.0)) + ivec3(4096)), 1.0 - smoothstep(0.3, 1.2, px*4.0)); // the same grain the ground has
    c *= 1.0 - 0.35*v.cave2.y*smoothstep(0.45, 0.75, a);           // where water runs down it is darker
    wetOrDark(P, rel, t, V);
    c = c*daylight(n, t, v.env.y - 26.0*v.env.w)*1.05 + g_shine;
    o = vec4(throughAir(c, V, d, haze(d)), away(d));
}
void clearWater(vec3 V, float d, float px) { // only what the surface adds: what lies in it has the color of the water already
    if (p.cut.w > 0.5) {
        vec2 e = abs(txz - p.cut.xy);
        if (p.cut.w > 1.5 ? dot(e,e) > p.cut.z*p.cut.z : max(e.x,e.y) > p.cut.z) discard;
    }
    float tm = v.cam.w, calm = 1.0 - smoothstep(0.02, 0.5, px);
    vec2 w = v.surf.x < 0.0 ? txz : txz;
    float w1 = pn(w/4.0 + vec2(tm*0.10, tm*0.06), 128, 31) - 0.5, w2 = pn(w/4.0 + vec2(-tm*0.07, tm*0.11) + 17.0, 128, 32) - 0.5, w3 = pn(w*2.0 + vec2(tm*0.6, -tm*0.5), 1024, 33) - 0.5, w4 = pn(w*2.0 + vec2(-tm*0.5, -tm*0.6) + 9.0, 1024, 34) - 0.5;
    vec3 lean = vec3(w1*0.10 + w3*0.09*calm, 0.0, w2*0.10 + w4*0.09*calm);
    vec2 at = txz + p.off.xz;
    float in_ = indoors(at);
    g_sun = sunlit(rel);
    if (v.cave.x > 0.5) g_sun *= through(vec3(at.x, p.water.x, at.y));
    if (v.sea.w > 1.5) {               // from below: the whole sky in a round window, and around it a mirror
        vec3 N = normalize(vec3(0,-1,0) + lean*3.2), R = refract(V, N, 1.33);
        vec3 back = reflect(V, N), deepc = seaAt(normalize(vec3(back.x, -abs(back.y), back.z)), 0.0, v.sea.y)*1.15, c = deepc;
        if (dot(R,R) > 0.1) {
            float fr = 0.03 + 0.97*pow(1.0 - clamp(dot(R, -N), 0.0, 1.0), 5.0);
            R.y = max(R.y, 0.02);
            vec3 up = skyCol(normalize(R))*in_*0.95 + v.pal[4].rgb*pow(max(dot(normalize(R), v.sun.xyz), 0.0), 60.0)*g_sun*0.8;
            c = mix(up, deepc, fr);
        }
        o = vec4(throughAir(c, V, d, 0.0), 1);
        return;
    }
    if (deep < 0.0) discard;
    vec3 N = normalize(normalize(nrm) + lean + dropsOn(txz, px)*g_out), R = reflect(V, N);
    if (v.surf.x < 0.0) R.y = abs(R.y);
    float fr = 0.03 + 0.85*pow(1.0 - max(dot(-V, N), 0.0), 4.5), gl = max(dot(R, v.sun.xyz), 0.0);
    vec3 above = air(R)*in_, glint = v.pal[4].rgb*(pow(gl, 220.0)*0.9 + pow(gl, 30.0)*0.10)*(1.0 - v.pal[0].w)*v.bodies.z*g_sun*in_;
    if (v.bodies.x > 0.5) {
        float none;
        above = orbsOver(above, R, false, none);
        for (int i = 0; i < int(v.bodies.x + 0.5); i++) glint += v.orb[i*6+1].rgb*v.orb[i*6+2].w*(pow(max(dot(R, v.orb[i*6].xyz), 0.0), 220.0)*0.9)*in_;
    }
    if (v.cave.x > 0.5) above += spotAt(at + R.xz*5.0).light*0.35;                                        // lights on the walls lie in it
    if (v.cave.z > 0.0 && v.cave2.x > 0.5) glint += vec3(1.0,0.94,0.84)*v.cave.z*0.5*pow(max(dot(R, -V), 0.0), 60.0);
    float edge = (1.0 - smoothstep(0.0, 0.20, abs(deep - 0.08 - 0.08*sin(tm*0.9 + w1*14.0))))*smoothstep(1.4, 0.2, px)*0.30;
    vec3 c = above*fr + glint + v.pal[6].rgb*in_*edge;
    float a = clamp(fr + edge, 0.0, 1.0), hz = v.cave2.x > 0.5 ? 0.0 : haze(d);
    o = vec4(mix(c, air(V)*a, hz), a);
}
void main() {   // src/export.h paints the same ground into a texture
    if (p.cut.w > 0.5 && p.off.y < 0.5) { // in blocks, whole columns were left out already
        vec2 e = abs(txz - p.cut.xy);
        if (p.cut.w > 1.5 ? dot(e,e) > p.cut.z*p.cut.z : max(e.x,e.y) > p.cut.z) discard;
    }
    vec3 n = normalize(nrm), t = normalize(tn), P = vec3(txz.x + p.off.x, wy, txz.y + p.off.z);
    g_sun = sunlit(rel);
    if (p.water.w > 2.5) {
        float dd = length(rel);
        if (p.water.w > 3.5) clearWater(rel/max(dd,1e-4), dd, dd*v.misc.y);
        else roofOf(P, rel/max(dd,1e-4), dd, dd*v.misc.y);
        return;
    }
    float d = length(rel), px = d*v.misc.y, aa = px*0.9 + 0.01, det = 1.0 - smoothstep(0.3, 1.2, px*4.0), up = abs(t.y);
    float big = pn(txz/8.0,64,1), med = pn(txz,512,2);
    float tex = mix(0.5, hash(ivec3(ivec2(floor(txz*4.0))&2047,3)), det), tx2 = mix(0.5, hash(ivec3(ivec2(floor(txz))&511,5)), 1.0 - smoothstep(0.3,1.2,px));
    float grit = 0.0;                  // finer than the squares of 25 cm, where one is close enough
    if (v.lk.x > 0.0) {
        float k1 = 1.0 - smoothstep(0.25, 1.0, px*2.5), k2 = 1.0 - smoothstep(0.25, 1.0, px*9.0), k3 = 1.0 - smoothstep(0.25, 1.0, px*34.0);
        vec3 s = P;
        float a = mix(0.5, noise3(s*2.5), k1), b = mix(0.5, noise3(s*9.0 + 20.0), k2), e = mix(0.5, noise3(s*34.0 + 50.0), k3);
        grit = (a*0.45 + b*0.35 + e*0.20 - 0.5)*v.lk.x;
        tex = mix(tex, clamp(0.5 + grit*2.2, 0.0, 1.0), v.lk.x);
        tx2 = mix(tx2, mix(0.5, noise3(s*0.9 + 80.0), 1.0 - smoothstep(0.3, 1.2, px)), v.lk.x);
        if (p.water.w < 0.5 && p.off.y < 0.5 && k2 > 0.0) { // and it catches the light
            vec3 q3 = s*9.0 + 20.0, g3 = vec3(noise3(q3 + vec3(0.45,0,0)), noise3(q3 + vec3(0,0.45,0)), noise3(q3 + vec3(0,0,0.45))) - noise3(q3);
            vec3 f3 = s*34.0 + 50.0, g4 = k3 > 0.0 ? (vec3(noise3(f3 + vec3(0.6,0,0)), noise3(f3 + vec3(0,0.6,0)), noise3(f3 + vec3(0,0,0.6))) - noise3(f3))*k3 : vec3(0);
            vec3 bump = (g3*0.55*k2 + g4*0.30)*v.lk.x*mix(0.35, 1.0, smoothstep(3.6, 4.4, land.x));
            n = normalize(n - (bump - n*dot(bump, n)));
        }
    }
    vec3 grass = mix(vec3(0.40,0.47,0.24), vec3(0.58,0.53,0.28), big), wood = vec3(0.25,0.33,0.22), rock = vec3(0.45,0.39,0.37)*(0.8+0.4*med), pave = vec3(0.52,0.48,0.44);
    vec3 c = mix(grass, wood, smoothstep(0.40,0.62,land.z+0.2*(med-0.5)));
    c = mix(c, rock, smoothstep(0.84,0.70,up+0.08*(med-0.5)));
    c = mix(c, pave*(0.9+0.15*tx2), smoothstep(0.52,0.66,land.y+0.12*(med-0.5))*smoothstep(0.7,0.85,up));
    c = mix(c, own.rgb, own.a);
    float grain = styled() ? 1.0 - 0.85*v.st[0].x : 1.0; // a style has a surface of its own
    float rocky = 0.0;                 // in a cave: bare rock that is worked out from close by
    if (v.cave.x > 0.5 && v.rock.y > 0.0 && p.water.w < 0.5 && p.off.y < 0.5) {
        Spot s = spotAt(P.xz);
        if (s.h < 9e4) rocky = v.rock.y*grain*(1.0 - smoothstep(0.4, 0.9, s.hole));
    }
    vec3 plain = c;
    c *= mix(1.0, 0.84 + 0.18*tex + 0.14*tx2, grain);
    if (p.water.w > 0.5) {             // a sheet of water or lava, over the ground it hides
        if (deep < -0.4) discard;
        vec3 wc = vec3(mod(p.water.y, 2.0), floor(p.water.y*0.5)/255.0, p.water.z), V = rel/max(d,1e-4), N = normalize(nrm);
        float tm = v.cam.w, dd = max(deep, 0.0);
        bool alive = p.water.w > 1.5 && wc.b > wc.r + 0.2; // blue water that glows is no lava: something lives in it, and lights up where waves break
        if (p.water.w > 1.5 && !alive) {
            float a = pn(txz/8.0 + tm*0.02, 64, 21), b = pn(txz/2.0 - tm*0.03, 256, 22), e = pn(txz*2.0, 1024, 23), k = smoothstep(0.42, 0.62, a*0.6 + b*0.3 + e*0.1 + 0.10*sin(tm*0.6 + a*9.0));
            vec3 hot = mix(wc*0.42, min(wc*1.15 + vec3(0.12,0.10,0.04), vec3(1.0)), k);
            hot = mix(hot, vec3(1.0,0.93,0.70)*max(wc + 0.25, vec3(0.6)), smoothstep(0.75, 1.0, k)*smoothstep(1.2, 0.0, dd)*0.7);
            o = vec4(throughAir(hot, V, d, haze(d)*0.8), away(d));
            return;
        }
        float w1 = pn(txz/4.0 + vec2(tm*0.10, tm*0.06), 128, 31) - 0.5, w2 = pn(txz/4.0 + vec2(-tm*0.07, tm*0.11) + 17.0, 128, 32) - 0.5, w3 = pn(txz*2.0 + vec2(tm*0.6, -tm*0.5), 1024, 33) - 0.5, w4 = pn(txz*2.0 + vec2(-tm*0.5, -tm*0.6) + 9.0, 1024, 34) - 0.5;
        float calm = 1.0 - smoothstep(0.02, 0.5, px);
        vec3 R = reflect(V, normalize(N + vec3(w1*0.10 + w3*0.09*calm, 0.0, w2*0.10 + w4*0.09*calm) + dropsOn(txz, px)));
        if (v.surf.x < 0.0) R.y = abs(R.y);
        float fr = 0.06 + 0.80*pow(1.0 - max(dot(-V, N), 0.0), 4.0), gl = max(dot(R, v.sun.xyz), 0.0);
        if (styled()) fr *= 1.0 - 0.6*v.st[0].x; // more of its own color, less of the sky's
        vec3 body = mix(c*mix(vec3(1.0), wc, 0.35), wc*(0.92 + 0.10*tex), 1.0 - exp(-dd*0.55));
        wetOrDark(P, rel, vec3(0,1,0), V);
        body *= daylight(N, tn, v.env.y - 40.0*v.env.w)*1.05;
        float edge = (1.0 - smoothstep(0.0, 0.28, abs(dd - 0.12 - 0.12*sin(tm*0.9 + w1*14.0))))*smoothstep(1.4, 0.2, px);
        if (v.lk.w > 0.0) {            // foam in threads that come and go, and no hard edge where it runs out
            float n1 = pn(txz*2.0 + vec2(tm*0.15, -tm*0.1), 1024, 41), n2 = pn(txz*4.0 - vec2(tm*0.12, tm*0.2), 2048, 42);
            float net = smoothstep(0.42, 0.72, n1*0.55 + n2*0.45), run = 0.5 + 0.5*sin(tm*0.9 - dd*7.0 + w1*12.0);
            float foam = (smoothstep(0.45, 0.0, dd)*(0.35 + 0.65*net) + smoothstep(1.1, 0.2, dd)*net*run*0.7)*smoothstep(1.4, 0.2, px);
            edge = mix(edge, clamp(foam, 0.0, 1.0), v.lk.w);
            fr *= mix(1.0, smoothstep(0.0, 0.30, dd), v.lk.w);
        }
        body = mix(body, v.pal[6].rgb*0.95, edge*0.45);
        vec3 above = air(R), glint = v.pal[4].rgb*(pow(gl, 220.0)*0.9 + pow(gl, 30.0)*0.10)*(1.0 - v.pal[0].w)*v.bodies.z;
        if (v.bodies.x > 0.5) {        // the planets lie in it upside down, and every sun leaves its own path of light
            float none;
            above = orbsOver(above, R, false, none);
            for (int i = 0; i < int(v.bodies.x + 0.5); i++) {
                float g = max(dot(R, v.orb[i*6].xyz), 0.0);
                glint += v.orb[i*6+1].rgb*v.orb[i*6+2].w*(pow(g, 220.0)*0.9 + pow(g, 30.0)*0.10);
            }
        }
        if (v.cave.x > 0.5) {
            float in_ = indoors(P.xz);
            above = above*in_ + spotAt(P.xz + R.xz*5.0).light*0.35;
            glint *= in_*g_sun;
        }
        body = mix(body, above, fr) + glint;
        if (alive) {
            float roll = sin(dd*2.6 + tm*0.8 + w1*7.0 + (pn(txz/16.0, 32, 35) - 0.5)*9.0), crest = smoothstep(0.55, 1.0, roll)*smoothstep(3.6, 0.3, dd);
            float bits = 0.55 + 0.9*pn(txz*2.0 + vec2(tm*0.2, 0.0), 1024, 36), swirl = smoothstep(0.58, 0.80, pn(txz/8.0 + tm*0.015, 64, 37))*smoothstep(12.0, 1.0, dd);
            body += wc/max(wc.b, 0.1)*vec3(1.0, 1.15, 1.0)*bits*(1.15*edge + 0.95*crest + 0.16*swirl) + vec3(0.30, 0.55, 0.55)*edge*edge*bits*0.6;
        }
        o = vec4(throughAir(body, V, d, haze(d)), away(d));
        if (v.lk2.x > 0.0 && !styled() && v.cave.x < 0.5) o.a = 0.7*clamp(fr*(1.0 - haze(d)), 0.0, 1.0); // for mix.frag: what stands around it lies in it too
        return;
    }
    float r = land.x, town = smoothstep(0.35,0.5,land.y);
    c = mix(c, pave*1.08, town*(1.0-smoothstep(5.4-aa,5.4+aa,r)));
    vec3 tar = mix(vec3(0.47,0.39,0.31), vec3(0.17,0.185,0.205), smoothstep(0.2,0.4,land.y))*(0.92 + 0.16*tex);
    c = mix(c, tar, 1.0-smoothstep(3.9-aa,3.9+aa,r));
    float near_ = 1.0 - smoothstep(14.0, 60.0, px*700.0), kerb = smoothstep(3.9-aa,3.95,r)*(1.0-smoothstep(4.12,4.17+aa,r)), walk = step(4.0,r)*(1.0-step(5.4,r))*town,
          wild = (1.0-smoothstep(0.42,0.56,land.y))*smoothstep(4.4,6.0,r), cliff = smoothstep(0.84,0.70,up);
    vec2 gm = min(fract(txz), 1.0-fract(txz));
    c *= 1.0 - 0.22*near_*max(walk, smoothstep(0.60,0.70,land.y)*step(5.4,r)*0.8)*step(min(gm.x,gm.y), 0.045);                 // paving, slab by slab
    c = mix(c, vec3(0.70,0.66,0.60), kerb*town);
    c *= 1.0 - 0.13*step(0.80, hash(ivec3(ivec2(floor(txz*0.5))&255, 11)))*(1.0-step(3.2,r))*near_;                            // mended asphalt
    c *= mix(1.0, 0.86 + 0.28*hash(ivec3(ivec2(floor(txz*vec2(9.0,3.0)))&8191, 13)), near_*wild*(1.0-cliff)*grain);
    vec3 spot = mix(vec3(0.90,0.80,0.52), vec3(0.62,0.36,0.22), smoothstep(0.40,0.62,land.z));                                 // petals in the open, dead leaves in the woods
    c = mix(c, spot, near_*wild*(1.0-cliff)*(1.0-own.a)*step(0.986, hash(ivec3(ivec2(floor(txz*5.0))&4095, 12)))*0.7);
    c = mix(c, vec3(0.84,0.78,0.62), 0.8*town*(smoothstep(3.25-aa,3.3,r)-smoothstep(3.5,3.55+aa,r)));
    vec3 V = rel/max(d,1e-4), lit = vec3(0), way = t;
    g_crack = 0.0;
    if (rocky <= 0.02) plain = c;
    else {
        Stone k = stoneAt(P, t, plain, px, int(v.rock.x + 0.5), rocky);
        n = v.surf.x < 0.0 ? k.n : normalize(n + k.n - t);
        g_face = t;
        t = k.n;
        c = k.c;
        lit = k.glow;
        g_wet = k.wet;
    }
    if (v.mark[0].x > 0.5 && p.off.y < 0.5) c = painted(c, plain, P, way, px, g_crack);
    wetOrDark(P, rel, t, V);
    if (g_rock) {                      // the roof is off: this is what the walls are made of
        o = vec4(throughAir(BARE*(0.85 + 0.2*tex + 0.15*med)*(0.6 + 0.6*max(v.pal[9].g, 0.2)), V, d, haze(d)), away(d));
        return;
    }
    vec2 wp = v.surf.x < 0.0 ? rel.xz + v.cam.xz + v.walk.xz : txz; // so that it does not end at the edge of a tile
    float white = settled(t.y, wp)*(1.0 - 0.45*(1.0-smoothstep(3.0-aa,3.6+aa,r))*step(v.wx[0].w, 0.85))*g_out, wet = v.wx[1].z*(1.0 - white)*max(t.y, 0.0)*g_out;
    c = surfaceOf(c, vec3(txz.x, wy, txz.y), t, px, g_shine);
    n = facing(n, rel);
    c = mix(c, SNOW*(0.95 + 0.05*tex + 0.03*med), white);
    c *= 1.0 - 0.38*wet;
    if (v.lk.w > 0.0 && p.water.w < 0.5 && p.water.y > 0.5) { // the ground is dark and wet a little way up from the water
        float over = (wy - p.water.x)*-v.env.w;
        c *= 1.0 - 0.42*v.lk.w*(1.0 - smoothstep(0.05, 0.40 + 0.5*grit, over))*(1.0 - white);
    }
    c *= daylight(n, t, v.env.y - 26.0*v.env.w)*1.05;
    if (wet > 0.0) {                   // it shines, and stands in the hollows
        float pool = smoothstep(0.76 - 0.14*wet, 0.80 - 0.11*wet, vnoise(wp/11.0, 71)*0.62 + vnoise(wp/3.1, 72)*0.38)*smoothstep(0.93, 0.985, t.y)*wet;
        vec3 R = reflect(V, normalize(mix(n, vec3(0,1,0), pool) + dropsOn(txz, px)*pool));
        R.y = v.surf.x < 0.0 ? abs(R.y) : R.y;
        float fr = 0.05 + 0.95*pow(1.0 - max(dot(-V, n), 0.0), 4.0);
        c = mix(c, air(R), clamp(pool*(0.30 + 0.65*fr) + 0.30*wet*fr*(1.0-pool), 0.0, 0.9));
        c += v.pal[4].rgb*pow(max(dot(R, v.sun.xyz), 0.0), 160.0)*pool*0.8*(1.0 - v.wx[2].w)*(1.0 - v.pal[0].w)*g_sun;
    }
    o = vec4(throughAir(finish(c, n, t, V) + g_shine + lit, V, d, haze(d)), away(d));
}
