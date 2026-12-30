#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel;
layout(location=1) in vec3 n;
layout(location=2) in vec3 lp;
layout(location=3) in vec4 c;
layout(location=4) flat in vec4 misc;
layout(location=5) flat in vec4 fl;
layout(location=6) flat in vec3 ln;
layout(location=7) in vec3 tn;
layout(location=8) in vec3 wp;
layout(location=9) flat in float upright;
layout(location=10) flat in int which;
layout(location=0) out vec4 o;
#include "globe.glsl"
#include "rock.glsl"
#include "paint.glsl"
#include "planetnear.glsl"
vec3 rolled(vec3 q) { // too bright keeps its color
    float m = max(q.r, max(q.g, q.b));
    return m > 0.55 ? q*(0.55 + 0.40*(1.0 - exp((0.55 - m)/0.5)))/m : q;
}
vec3 flowing(vec3 V, vec3 N, vec3 T, float px) { // water that runs, in the air too. Its color says where on it this is: src/growmarvel.h
    float u = clamp((c.r - 0.25)/0.4, 0.0, 1.0), foam = clamp((c.g - 0.72)/0.28, 0.0, 1.0), w = max((c.b - 0.7)/0.3*40.0, 0.5), U = u*w, ph = (c.a*255.0 - 128.0)/127.0*2.0*PI - v.cam.w*(1.0 + 0.9*foam);
    vec2 q = vec2(cos(ph), sin(ph));
    float a = noise3(vec3(U*0.6 + 3.0, q*1.3)), b = noise3(vec3(U*2.1 + 40.0, q*2.4 + 9.0)), e = noise3(vec3(U*6.0 + 80.0, q*5.0 + 30.0)), near_ = 1.0 - smoothstep(0.10, 0.6, px);
    float s = a*0.45 + b*0.35 + mix(0.5, e, near_)*0.20, rim = min(u, 1.0 - u)*2.0;
    if (rim*1.6 + (s - 0.5)*1.3 + 0.12 < 0.22*hash(ivec3(ivec2(gl_FragCoord.xy)&3, 1))*(1.0 + foam) || s < smoothstep(0.86, 1.0, foam)*0.95) discard; // it frays out
    vec3 side = normalize(cross(N, vec3(0.31,0.9,0.27))), n2 = normalize(N + side*(b - 0.5)*0.55 + cross(N, side)*(a - 0.5)*0.5 + side*(e - 0.5)*0.4*near_), S = v.sun.xyz, R = reflect(V, n2);
    float fr = 0.05 + 0.75*pow(1.0 - abs(dot(V, n2)), 3.5), to = max(dot(V, S), 0.0);
    vec3 L = daylight(n2, T, wp.y), body = mix(vec3(0.05,0.36,0.52), vec3(0.34,0.86,0.92), 0.25 + 0.75*a);
    if (fl.x > 0.17) body = mix(vec3(0.30,0.40,0.42), vec3(0.62,0.72,0.74), 0.25 + 0.75*a); // plain water, on its way down a rock
    vec3 o_ = body*(L*0.60 + 0.34) + body*v.pal[4].rgb*(pow(to, 5.0)*0.5 + 0.06);
    o_ = mix(o_, air(R), fr);
    float white = smoothstep(0.80 - 0.50*foam, 1.02 - 0.42*foam, s + 0.30*(1.0 - smoothstep(0.0, 0.35, rim)));
    o_ = mix(o_, vec3(0.86,0.97,1.0)*(L*0.50 + 0.46), white*0.88);
    return rolled(o_) + v.pal[4].rgb*(pow(max(dot(R, S), 0.0), 90.0)*0.6 + pow(max(dot(R, S), 0.0), 14.0)*0.06)*g_sun;
}
vec3 opal(vec3 V, vec3 N, vec3 T, float px) { // stone and petals that let light through, with a sheen that changes as one goes by
    float k = 1.0 - smoothstep(0.08, 0.8, px), k2 = 1.0 - smoothstep(0.02, 0.2, px);
    vec3 p1 = mat3(0.48,0.60,-0.64, -0.80,0.60,-0.04, 0.36,0.53,0.77)*wp*vec3(0.95,0.8,0.7), p2 = mat3(0.77,-0.62,0.15, 0.36,0.62,0.70, -0.53,-0.48,0.70)*wp*3.3;
    vec3 g = vec3(noise3(p1), noise3(p1 + 31.0), noise3(p1 + 57.0)) - 0.5, g2 = vec3(noise3(p2 + 7.0), noise3(p2 + 71.0), noise3(p2 + 97.0)) - 0.5;
    N = normalize(N + g*0.42*k + g2*0.34*k2);
    vec3 S = v.sun.xyz, R = reflect(V, N);
    float edge = pow(1.0 - abs(dot(V, N)), 2.6), back = max(-dot(N, S), 0.0), to = max(dot(V, S), 0.0), a = noise3(wp*0.03 + 11.0);
    vec3 q = c.rgb*(0.92 + 0.30*g.x*k + 0.26*g2.y*k2);
    vec3 hue = 0.5 + 0.5*cos(2.0*PI*(edge*0.8 + a*0.9 + dot(N, vec3(0.35,0.55,0.25))*0.5 + vec3(0.0,0.33,0.67)));
    vec3 o_ = q*(daylight(N, T, wp.y)*0.80 + 0.05) + q*q*v.pal[4].rgb*(back*0.42 + pow(to, 5.0)*0.40);
    o_ = mix(o_, o_*(0.60 + 0.8*hue), 0.16);
    o_ += hue*edge*(0.05 + 0.14*v.pal[1].rgb) + air(R)*(0.02 + 0.10*edge) + v.pal[4].rgb*pow(max(dot(R, S), 0.0), 40.0)*0.20*g_sun + c.rgb*clamp(1.0 - c.a, 0.0, 0.5)*1.15;
    return rolled(o_);
}
vec3 leafy(vec3 V, vec3 N, vec3 T, float px) { // real leaves, blossom and grass: the sun comes through them, and that is all
    vec3 S = v.sun.xyz;
    float back = max(-dot(N, S), 0.0), to = max(dot(V, S), 0.0), g = noise3(wp*0.9 + 5.0), k = 1.0 - smoothstep(0.05, 0.6, px);
    vec3 q = c.rgb*(1.0 + (g - 0.5)*0.24*k), L = daylight(N, T, wp.y);
    return rolled(q*(L*1.02 + 0.09) + q*sqrt(q)*v.pal[4].rgb*(back*0.34 + pow(to, 4.0)*0.35)*(0.35 + 0.65*g_sun) + c.rgb*clamp(1.0 - c.a, 0.0, 0.5)*(0.35 + 0.65*g_sun));
}
void main() {
    float d = length(rel), px = d*v.misc.y;
    vec3 N = facing(normalize(n), rel), T = normalize(tn), V = rel/max(d,1e-4);
    int mat = int(misc.x + 0.5), sd = int(misc.w);
    g_sun = sunlit(rel);
    float flies = misc.y;              // 1: it is in the air, and nothing settles on it
    vec3 own = c.rgb, veins = vec3(0);
    g_wet = 0.5;
    if (mat == 0 && misc.z < -2.5) {   // a painting that stands somewhere by itself, on a slab of rock
        vec3 base = un24(misc.w);
        float a = noise3(lp*2.3 + 20.0), b = noise3(lp*9.0 + 50.0), e = noise3(lp*31.0 + 90.0);
        own = v.mark[0].x > 0.5 ? painted(base*(0.62 + 0.34*a + 0.26*b + 0.16*e), base, wp, T, px, 0.0) : c.rgb;
    } else if (mat == 0 && misc.z < -0.5 && fl.x < 0.5 && v.rock.y > 0.0) { // stone in a cave: the rock of its walls goes on over it. stoneOf in src/deep.h
        Stone k = stoneAt(wp, T, c.rgb, px, misc.z < -1.5 ? RO_DRIP : int(v.rock.x + 0.5), v.rock.y*(misc.z < -1.5 ? 0.9 : 0.8)*(styled() ? 1.0 - 0.8*v.st[0].x : 1.0));
        N = v.surf.x < 0.0 ? k.n : normalize(N + k.n - T);
        g_face = T;
        T = k.n;
        own = v.mark[0].x > 0.5 ? painted(k.c, c.rgb, wp, normalize(tn), px, g_crack) : k.c;
        veins = k.glow;
        g_wet = k.wet;
    }
    wetOrDark(wp, rel, T, V);
    if (misc.y > 7999.5 && c.a < 0.995) {
        o = vec4(throughAir(globe(lp/(2.0*fl.yzw), V, N, T, wp.y), V, d, haze(d)), away(d));
        return;
    }
    if (v.globe.w > 0.0) {             // a building on the Earth, 1 to 1,000: 4 m of it are 4 mm
        vec3 S = normalize(v.sun.xyz), U = toWorld(v.globe.xyz);
        float t = d/v.globe.w, day = dot(U, S), fine = 1.0 - smoothstep(0.004, 0.014, t*v.misc.y), up = step(0.5, abs(ln.y));
        vec3 e = floor((lp + 8.0)/vec3(0.011,0.008,0.011));
        float h = mix(0.5, hash(ivec3(e)), fine*(1.0 - up));
        vec3 a = pow(max(c.rgb*(0.80 + 0.30*h)*mix(1.0, 0.85, up), vec3(0)), vec3(2.2));
        a *= 1.5*sunAt(0.1, day)*v.bodies.z*max(dot(T, S), 0.0)*smoothstep(-0.02, 0.03, day) + 1.5*skyFill(day)*(0.72 + 0.28*dot(T, U)) + vec3(0.004,0.005,0.009);
        if ((int(v.gair.z + 0.5) & 2) != 0) a += vec3(1.0,0.66,0.32)*mix(mix(0.45, step(0.55, h), fine), 0.05, up)*(1.0 - smoothstep(-0.16, 0.02, day))*1.1;
        a = pow(planetNear(V, t, shoulder(a)), vec3(1.0/2.2));
        o = vec4(v.st[2].y > 0.5 ? finish(a, N, T, V) : a, away(d));
        return;
    }
    if (mat == 0 && fl.x > 0.08 && fl.x < 0.5) {
        vec3 a = fl.x < 0.24 ? flowing(V, N, T, px) : fl.x > 0.35 ? leafy(V, N, T, px) : opal(V, N, T, px);
        o =vec4(throughAir(finish(a, N, T, V), V, d, haze(d)), away(d));
        return;
    }
    vec3 hs = fl.yzw, L = daylight(N, T, wp.y), q = own, glow = veins;
    bool side = abs(ln.y) < 0.5;
    float u = abs(ln.x) > 0.5 ? lp.z : lp.x, hu = abs(ln.x) > 0.5 ? hs.z : hs.x;
    if (mat == 1 && side) {            // facade: windows, floor bands, corner piers. src/export.h builds the same windows for models
        float cols = max(1.0, floor((hu*2.0-1.2)/2.4)), cw = (hu*2.0-1.2)/cols, fu = (u + hu - 0.6)/cw, fv = (hs.y - lp.y)/3.4;
        vec2 id = floor(vec2(fu,fv)), f = fract(vec2(fu,fv));
        float aa = clamp(px*0.65, 0.003, 0.5), in_ = step(0.0,fu)*step(fu,cols)*step((id.y+1.0)*3.4, hs.y*2.0);
        int fs = sd*7 + int(dot(ln, vec3(1,0,3)) + 5.0);
        float h = hash(ivec3(ivec2(id), fs)), style = hash(ivec3(sd,1,2));
        vec2 lo = mix(vec2(0.14,0.22), vec2(0.04,0.34), step(0.6,style)), hi = 1.0 - mix(vec2(0.14,0.20), vec2(0.04,0.16), step(0.6,style));
        vec2 w2 = smoothstep(lo-aa, lo+aa, f)*(1.0 - smoothstep(hi-aa, hi+aa, f));
        float w = w2.x*w2.y*in_;
        vec3 R = reflect(V, N), gl = air(R)*0.50 + vec3(0.02,0.04,0.06);
        gl *= 0.75 + 0.45*hash(ivec3(ivec2(id), fs+1));
        float on = step(0.74 - 0.24*v.pal[0].w, h);
        vec3 lamp = mix(vec3(1.0,0.78,0.42), vec3(0.70,0.92,0.95), step(0.94,h));
        q *= 0.94 + 0.10*hash(ivec3(0,int(id.y),fs));
        q *= 1.0 - 0.20*(1.0-smoothstep(0.0,0.06+aa,f.y));
        float dd = px*700.0, det = 1.0 - smoothstep(16.0, 75.0, dd), made = hash(ivec3(sd,3,9));
        vec3 trim = mix(c.rgb*1.25, vec3(0.86,0.80,0.70), 0.35);
        vec2 b = vec2(u*2.4 + 64.0, lp.y*5.2 + 640.0);
        b.x += 0.5*mod(floor(b.y), 2.0);
        vec2 bf = fract(b);
        float joint = max(step(bf.x, 0.09), step(bf.y, 0.16)), one = hash(ivec3(ivec2(floor(b)), fs));
        if (made < 0.45) {             // bricks, with bigger stones up the corners
            q *= mix(1.0, (0.88 + 0.22*one)*(1.0 - 0.16*joint), det);
            float pier = 1.0 - in_*step(-0.25,fu)*step(fu,cols+0.25), st = step(0.5, fract(lp.y*0.62));
            q = mix(q, trim*(0.90 + 0.12*st), pier*step(hu-0.34-0.26*st, abs(u)));
        } else if (made < 0.72) {      // cast panels, a seam round every window
            vec2 e = min(f, 1.0-f)*vec2(cw,3.4);
            q *= 1.0 - 0.28*(1.0 - smoothstep(0.03, 0.07+aa, min(e.x,e.y)))*(0.35+0.65*det);
            q *= 0.95 + 0.09*hash(ivec3(ivec2(id)+7, fs));
        } else {                       // plaster that has come off here and there
            float bare = smoothstep(0.66, 0.72, vnoise(vec2(u*0.55 + float(sd), lp.y*0.42), sd)*0.75 + 0.25*vnoise(vec2(u*2.5, lp.y*2.5), sd+3));
            q = mix(q, vec3(0.50,0.30,0.24)*(0.8 + 0.3*mix(0.5,one,det))*(1.0 - 0.2*det*joint), bare*0.85);
        }
        q *= 0.90 + 0.16*vnoise(vec2(u*2.7 + float(sd), lp.y*0.23), sd+1);      // what the rain left
        vec2 fl0 = lo - vec2(0.055,0.045), fh0 = hi + vec2(0.055,0.045), fr = smoothstep(fl0-aa, fl0+aa, f)*(1.0 - smoothstep(fh0-aa, fh0+aa, f));
        q = mix(q, trim, fr.x*fr.y*(1.0-w)*in_*0.8);
        float sill = in_*step(lo.x-0.09, f.x)*step(f.x, hi.x+0.09)*step(lo.y-0.105, f.y)*step(f.y, lo.y-0.04);
        q = mix(q, trim*1.15, sill*(0.3+0.7*det));
        float near_ = 1.0 - smoothstep(35.0, 95.0, dd), inX = (f.x-lo.x)/(hi.x-lo.x), inY = (f.y-lo.y)/(hi.y-lo.y);
        float h2 = hash(ivec3(ivec2(id), fs+2)), h3 = hash(ivec3(ivec2(id), fs+3));
        float cover = h2 < 0.30 ? step(1.0 - (0.2 + 0.6*h3), inY) : h2 < 0.58 ? step(0.5 - (0.16 + 0.2*h3), abs(inX-0.5)) : 0.0;
        vec3 cloth = mix(vec3(0.72,0.66,0.56), mix(vec3(0.60,0.34,0.30), vec3(0.40,0.50,0.52), step(0.5,h3)), step(0.6, fract(h3*7.0)))*(0.86 + 0.20*step(0.5, fract(h2 < 0.30 ? inY*9.0 : inX*11.0)));
        float bars = style < 0.6 ? max(1.0 - smoothstep(0.02, 0.035+aa*0.4, abs(f.x-0.5)), 1.0 - smoothstep(0.02, 0.03+aa*0.4, abs(inY-0.62)*(hi.y-lo.y))) : 1.0 - smoothstep(0.015, 0.03+aa*0.4, abs(fract(inX*3.0+0.5)-0.5)/3.0);
        float deep = 1.0 - 0.45*(1.0 - smoothstep(0.0, 0.10, min(inX, 1.0-inY)));
        vec3 lit = lamp*(0.92+0.12*v.pal[0].w)*(1.06 - 0.22*inY*near_);
        lit = mix(lit, lit*cloth*1.25, cover*near_);
        gl = mix(gl, cloth*L*0.62, cover*near_*0.9)*mix(1.0, deep, near_);
        vec3 win = mix(gl, lit, on*(0.85+0.12*v.pal[0].w));
        win = mix(win, trim*L*0.75, bars*near_*0.9);
        q = mix(q*L, win, w);
    } else {
        if (mat == 1) { vec2 e = hs.xz - abs(lp.xz); float rim = 1.0 - smoothstep(0.5, 0.52+px, min(e.x,e.y)); q = mix(q*0.72, q*1.08, rim); }
        if (mat == 2) {                // hangtown's ledges: anything with an orange lip can be stood on
            vec2 e = hs.xz - abs(lp.xz);
            float rim = side ? 1.0 - smoothstep(0.16, 0.17+px, hs.y - lp.y*upright) : (ln.y*upright > 0.0 ? 1.0 - smoothstep(0.28, 0.29+px, min(e.x,e.y)) : 0.0);
            rim *= v.misc.z;
            q *= 0.93 + 0.12*hash(ivec3(floor(lp*0.5)+512.0));
            q = mix(q, vec3(0.98,0.66,0.26), rim*0.85);
            glow += vec3(0.98,0.56,0.18)*rim*0.28;
        }
        if (mat == 3) {                // neon
            float k = side ? hash(ivec3(ivec2(floor(vec2(u*1.6, lp.y*0.8)+64.0)), sd)) : 0.0;
            float on = step(0.42,k)*step(abs(u),hu-0.25)*step(abs(lp.y),hs.y-0.35), fli = step(0.04, hash(ivec3(int(v.cam.w*9.0), sd, 4)));
            glow += q*(0.18 + on*0.95)*fli*step(0.4,hu);
            q *= 0.25;
        }
        if (mat == 0 && misc.z > 0.0 && misc.y < 7999.5) {
            float a = hash(ivec3(floor(lp*misc.z)+4096.0)), b = hash(ivec3(floor(lp*misc.z*0.31)+4096.0));
            float f = 1.0 - smoothstep(0.3, 1.2, px*misc.z); // too small to be seen: only what they are together
            if (v.lk.x > 0.0) {        // the same without the squares, and finer still
                float k2 = 1.0 - smoothstep(0.3, 1.2, px*misc.z*4.1);
                a = mix(a, clamp((noise3(lp*misc.z + 9.0) - 0.5)*1.7 + 0.5, 0.0, 1.0)*0.6 + 0.4*mix(0.5, noise3(lp*misc.z*4.1 + 31.0), k2), v.lk.x);
                b = mix(b, clamp((noise3(lp*misc.z*0.31 + 3.0) - 0.5)*1.7 + 0.5, 0.0, 1.0), v.lk.x);
            }
            q *= 0.82 + 0.22*mix(0.5, a, f) + 0.14*mix(0.5, b, 1.0 - smoothstep(0.3, 1.2, px*misc.z*0.31));
        }
        if (v.lk.z > 0.0 && mat == 0 && misc.y < 7999.5) { // leaves let light through, on the older plants too
            float green = smoothstep(0.02, 0.10, min(c.g - c.r*0.92, c.g - c.b*1.15))*step(fl.x, 0.08);
            if (misc.y > 6999.5) green = max(green, 0.6);
            float thin = pow(max(dot(V, v.sun.xyz), 0.0), 4.0)*0.45 + max(-dot(N, v.sun.xyz), 0.0)*0.38;
            glow += c.rgb*sqrt(max(c.rgb, vec3(0)))*v.pal[7].rgb*vec3(1.05,1.0,0.55)*thin*green*g_sun*g_sunC*v.lk.z;
        }
        if (mat == 7) {                // built of blocks: src/voxel.h. misc.z of them to a meter
            vec3 g = lp*misc.z, m = g - ln*0.5;
            vec2 f = fract(abs(ln.x) > 0.5 ? g.zy : side ? g.xy : g.xz), e = min(f, 1.0-f);
            float pb = px*misc.z, det = 1.0 - smoothstep(0.03, 0.18, pb);
            q *= 0.91 + 0.17*mix(0.5, hash(ivec3(floor(m)) + ivec3(4096 + (sd&63))), 1.0 - smoothstep(0.4, 1.4, pb));
            q *= 1.0 - 0.15*det*(1.0 - smoothstep(0.03, 0.03 + pb, min(e.x, e.y)));
        }
        if (mat == 5) {                // rock, turf where it faces up
            float s1 = hash(ivec3(floor(lp*vec3(0.9,1.6,0.9))+512.0)), s2 = vnoise(vec2(lp.y*0.55 + 0.25*sin(lp.x*0.7+lp.z*0.5), 3.0), sd);
            if (v.lk.x > 0.0) s1 = mix(s1, noise3(lp*vec3(1.4,3.0,1.4) + 40.0)*0.6 + noise3(lp*vec3(6.0,9.0,6.0) + 70.0)*0.4, v.lk.x);
            q *= 0.74 + 0.24*s1 + 0.34*s2;
            q = mix(q, vec3(0.45,0.52,0.25)*(0.8+0.35*s1), smoothstep(0.55,0.75,T.y));
            if (T.y > 0.6) {           // blades and petals on the islands
                float k = 1.0 - smoothstep(14.0, 60.0, px*700.0), s = hash(ivec3(floor(vec3(lp.x*5.0, 3.0, lp.z*5.0))+512.0));
                q *= mix(1.0, 0.84 + 0.32*hash(ivec3(floor(vec3(lp.x*9.0, 7.0, lp.z*3.0))+512.0)), k);
                q = mix(q, vec3(0.90,0.80,0.52), k*0.8*step(0.985, s));
            }
        }
        if (mat == 6) {                // falling water
            float a = atan(lp.z, lp.x)*2.0, f = vnoise(vec2(a*3.0 + sd, lp.y*0.16 + v.cam.w*3.2), 8)*0.6 + vnoise(vec2(a*9.0, lp.y*0.5 + v.cam.w*7.0), 9)*0.4;
            float fade = smoothstep(-hs.y, -hs.y*0.1, lp.y);
            ivec2 p2 = ivec2(gl_FragCoord.xy);
            if (f*0.75 + 0.35*fade < 0.40 + 0.32*hash(ivec3(p2&3, 1))) discard;
            o = vec4(throughAir(mix(vec3(0.62,0.74,0.78), vec3(1.0,0.93,0.85), f), V, d, haze(d)), away(d));
            return;
        }
        if (fl.x > 0.5) { o = vec4(throughAir(c.rgb*1.15, V, d, haze(d)*0.6), away(d)); return; }
        if (mat != 4) q = surfaceOf(q, lp + 64.0, ln, px, glow);
        if (mat != 4 && mat != 3 && v.wx[0].w + v.wx[1].z > 0.0 && flies < 0.5) {
            float white = settled(T.y, rel.xz + v.cam.xz + v.walk.xz)*g_out, wet = v.wx[1].z*(1.0 - white)*smoothstep(-0.2, 0.7, T.y)*g_out;
            q = mix(q, SNOW, white)*(1.0 - 0.30*wet);
            glow = mix(glow, vec3(0), white) + air(reflect(V, N))*wet*(0.05 + 0.45*pow(1.0 - max(dot(-V, N), 0.0), 4.0))*0.6;
        }
        q = mat == 4 ? c.rgb : q*L + g_shine;
    }
    if (mat != 4) q = finish(q, N, T, V);
    o = vec4(throughAir(q + glow, V, d, haze(d)), away(d));
}
