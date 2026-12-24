#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "planet.glsl"
// The ground, the towns and the sea of the Earth, 1 to 1,000: what the maps say, and closer by what such a place looks like from above.
layout(location=0) in vec3 rel;
layout(location=1) in vec3 off;
layout(location=2) flat in vec3 mid;
layout(location=0) out vec4 o;
float mapLine(float a, float wide, float px) { return 1.0 - smoothstep(wide, wide + px, abs(a)); }
void main() {
    float dist = length(rel), s = dist/v.globe.w;
    vec3 V = rel/max(dist, 1e-4), p = mid + off, d = normalize(p), E, U;
    float cs;
    axes(d, E, U, cs);
    vec3 eye = normalize(toGeo(V)), S = normalize(toGeo(v.sun.xyz));
    float mu = clamp(-dot(eye, d), 0.0, 1.0), px = s*v.misc.y/max(sqrt(mu), 0.12);
    int code = int(v.gair.z + 0.5);
    bool dry = (code & 1) != 0;
    Land l = landAt(d, p, px*2.0, px);
    vec3 N = normalize(d - E*l.slope.x - U*l.slope.y);
    float steep = length(l.slope)/v.gair.y, day = dot(d, S);
    // the colors of the map, pushed about a little: up close its points would show
    vec2 push = vec2(dot(l.warp, E)/max(cs, 0.04)/(2.0*PI*ER), -dot(l.warp, U)/(PI*ER))*0.42;
    vec2 uv = l.uv + push;
    vec3 q = textureLod(earthLook, uv, max(log2(px/9.77), 0.0)).rgb;
    vec4 lay = textureLod(earthLay, uv, max(log2(px/19.5), 0.0));
    float lum = dot(q, vec3(0.30,0.59,0.11)), snow = smoothstep(0.66, 0.84, lum), green = clamp((q.g - max(q.r*0.94, q.b*1.05))*9.0, 0.0, 1.0)*(1.0 - snow);
    float sand = smoothstep(0.42, 0.60, lum)*smoothstep(0.06, 0.2, q.r - q.b)*(1.0 - snow), town = smoothstep(0.20, 0.62, lay.b + l.coast*0.35), farm = smoothstep(0.04, 0.15, lay.b)*smoothstep(0.05, 0.45, green)*(1.0 - smoothstep(0.6, 1.0, l.rough))*(1.0 - town)*(1.0 - snow)*(1.0 - smoothstep(0.10, 0.22, steep));
    float n0 = px < 16.0 ? mix(noise1(p/13.0), 0.5, smoothstep(5.0, 16.0, px)) : 0.5, n1 = px < 2.4 ? mix(noise1(p/1.7), 0.5, smoothstep(0.7, 2.4, px)) : 0.5, lamps = 1.0, n2 = px < 0.6 ? noise1(p/0.37) : 0.5, n3 = px < 0.12 ? noise1(p/0.07) : 0.5, n4 = px < 0.025 ? noise1(p/0.016) : 0.5;
    float small = 1.0 - smoothstep(0.02, 0.12, px), tiny = 1.0 - smoothstep(0.004, 0.025, px), mid_ = 1.0 - smoothstep(0.1, 0.6, px);
    if (!dry) {
        q *= mix(vec3(1), vec3(0.80,0.84,0.60), green); // the map's greens are paler than woods and meadows are
        q *= (0.90 + 0.20*n1)*(0.93 + 0.14*n0);
        q *= mix(1.0, 0.86 + 0.28*n2, mid_);
        // fields, each block of them laid out its own way
        if (farm > 0.01 && px < 0.8) {
            vec3 b = flatAt(p + l.warp*0.05, 7.0);
            vec2 e = b.xy/vec2(0.75, 0.45);
            ivec2 i = ivec2(floor(e));
            vec2 r = fract(e);
            float h = hash(ivec3(i, 5 + int(b.z*1000.0))), edge = 1.0 - smoothstep(0.02, 0.03 + px*1.5, min(min(r.x, 1.0 - r.x)*0.75, min(r.y, 1.0 - r.y)*0.45));
            vec3 crop = h < 0.45 ? q*vec3(0.86,1.02,0.78) : h < 0.72 ? mix(q, vec3(0.62,0.56,0.34), 0.5) : h < 0.88 ? q*vec3(1.10,1.02,0.86) : mix(q, vec3(0.42,0.33,0.24), 0.5);
            crop *= 1.0 + 0.05*sin(r.x*90.0)*tiny;
            crop = mix(crop, q*0.66, edge*0.8);
            q = mix(q, crop, farm*(1.0 - smoothstep(0.25, 0.8, px))*0.9);
        }
        // woods: crowns, seen from above
        float wood = green*(1.0 - farm*0.75)*smoothstep(0.32, 0.62, n1*0.6 + n2*0.4 + green*0.25)*(1.0 - town);
        q = mix(q, q*vec3(0.70,0.80,0.66), wood*0.6);
        q *= mix(1.0, 0.60 + 0.80*n3, wood*small);
        q *= mix(1.0, 0.72 + 0.56*n4, wood*tiny);
        q *= mix(1.0, 0.92 + 0.16*n3, small*(1.0 - wood));
        q *= mix(1.0, 0.90 + 0.20*n4, tiny*(1.0 - wood));
        // dunes
        if (sand > 0.01 && steep < 0.2 && px < 0.5) {
            float x = dot(p, vec3(0.62,0.23,-0.75))/0.9 + n1*2.6 + n2*0.5, w = abs(fract(x) - 0.5)*2.0, y = dot(p, vec3(-0.30,0.50,0.81))/0.06 + n2*3.0;
            q *= mix(1.0, 0.88 + 0.22*smoothstep(0.0, 1.0, w), sand*(1.0 - smoothstep(0.12, 0.5, px))*smoothstep(0.35, 0.6, noise1(p/9.0)));
            q *= mix(1.0, 0.97 + 0.06*sin(y*6.283), sand*tiny);
        }
        // bare rock where it is steep, snow over the line above which it stays
        vec3 rock = mix(vec3(0.40,0.36,0.32), q, 0.35)*(0.70 + 0.35*n2 + 0.25*n3);
        q = mix(q, rock, smoothstep(0.20, 0.46, steep)*(1.0 - 0.6*snow));
        if (l.cut > 0.0) { // the layers of the Grand Canyon
            float z = l.h/v.gair.y*7.0 + n1*0.5, band = noise1(vec3(floor(z*2.0), 3.0, 7.0));
            q = mix(q, mix(vec3(0.62,0.36,0.24), vec3(0.80,0.66,0.50), band)*(0.8 + 0.4*n2), smoothstep(0.02, 0.2, l.cut)*smoothstep(0.05, 0.35, steep + 0.12)*0.85);
        }
        float la = asin(clamp(abs(d.y), 0.0, 1.0))*180.0/PI, line = 4.9 + 0.5*smoothstep(0.0, 28.0, la) - 5.2*smoothstep(27.0, 76.0, la), high = l.h/v.gair.y + (n1 - 0.5)*0.35 + (n2 - 0.5)*0.12;
        float white = smoothstep(line - 0.12, line + 0.22, high)*(1.0 - 0.85*smoothstep(0.55 + 0.3*n2, 0.80 + 0.3*n2, steep))*step(0.02, l.h);
        q = mix(q, vec3(0.93,0.95,0.98)*(0.94 + 0.08*n3), max(white, snow*0.35));
        // towns: blocks between streets, coarser and finer
        vec3 fromC = p - v.cityM.xyz;
        float reach = v.cityM.w > 0.0 && px < 3.0 ? length(fromC)/v.cityM.w + (n1 - 0.5)*0.45 + (n2 - 0.5)*0.12 : 9.0;
        town = max(town, 1.0 - smoothstep(0.62, 1.05, reach));
        if (town > 0.01) {
            vec3 b = reach < 1.7 ? vec3(dot(fromC, v.cityX.xyz), dot(fromC, v.cityY.xyz), 0.37) : flatAt(p, 11.0), bl = mix(vec3(0.50,0.47,0.44), q, 0.30)*(0.88 + 0.24*n1);
            const float G = 0.11;                   // blocks as in town() in src/planet.h: 7 x 6 of them between avenues
            vec2 c = floor(b.xy/G + 0.5), f = abs(b.xy/G + 0.5 - c - 0.5)*G, a7 = mod(c, vec2(7,6)), big = floor(c/vec2(7,6));
            float seed = floor(b.z*1000.0), h = hash(ivec3(ivec2(c), int(seed))), hb = hash(ivec3(ivec2(big), int(seed) + 1)), aa = px*0.7;
            float near_ = 1.0 - smoothstep(0.02, 0.07, px), mid2 = 1.0 - smoothstep(0.15, 0.5, px);
            bl *= mix(1.0, 0.78 + 0.44*hb, mid2);
            if (hb > 0.90) bl = mix(bl, vec3(0.30,0.40,0.20), mid2*0.8);  // a park
            bool av = a7.x < 0.5 || a7.y < 0.5;
            float way = a7.x < 0.5 && a7.y < 0.5 ? min(f.x, f.y) : a7.x < 0.5 ? f.x : f.y;
            float avenue = av ? 1.0 - smoothstep(0.018, 0.018 + aa, way) : 0.0, street = av ? 0.0 : smoothstep(0.0475 - aa, 0.0475, max(f.x, f.y));
            vec3 lot = bl*(0.66 + 0.62*h);
            if (h > 0.62) lot = mix(lot, vec3(0.33,0.40,0.24)*(0.8 + 0.4*n3), 0.75);  // yards and trees
            vec2 yard = abs(fract(b.xy/0.0275) - 0.5);
            lot *= mix(1.0, 0.80 + 0.45*hash(ivec3(ivec2(floor(b.xy/0.0275)), 77))*step(max(yard.x, yard.y), 0.36), 1.0 - smoothstep(0.004, 0.014, px));
            bl = mix(bl, lot, near_);
            bl = mix(bl, vec3(0.30,0.30,0.31), max(avenue*mid2, street*near_)*0.85);
            lamps = mix(0.42 + 0.7*(hb - 0.5)*mid2, 0.05 + 1.3*avenue + (0.15 + 0.5*hb)*street + (0.4 + 1.2*n3)*step(0.72, h)*(1.0 - max(avenue, street))*step(max(yard.x, yard.y), 0.2), near_);
            q = mix(q, bl, town*0.88);
        }
    } else q = mix(q, mix(vec3(0.74,0.68,0.55), vec3(0.20,0.23,0.30), clamp(-l.km/7.0, 0.0, 1.0)), smoothstep(0.02, -0.05, l.km))*(0.86 + 0.28*n2);
    // water
    float edge = 0.012 + px*0.05, river = 0.0;
    if (!dry && px < 3.0) {
        float w = max(0.13 + 0.10*l.coast + 0.10*(n1 - 0.5), 0.04), soft = max(px*0.8, 0.012);
        river = (1.0 - smoothstep(w, w + soft, l.river))*min(1.0, 2.2*w/soft)*(1.0 - smoothstep(1.0, 3.0, px))*(1.0 - snow);
    }
    float wet = dry ? 0.0 : max(smoothstep(edge, -edge, l.sd), river), deep = max(-l.km, 0.0);
    wet *= 1.0 - 0.95*snow*step(l.sd, 0.0)*step(0.0, l.km); // it is frozen up there
    vec3 sea = mix(vec3(0.10,0.35,0.48), vec3(0.025,0.10,0.25), 1.0 - exp(-deep/0.9));
    sea = mix(vec3(0.20,0.50,0.52), sea, max(smoothstep(0.0, 0.30, -l.sd), 0.35));
    sea = mix(sea, vec3(0.13,0.27,0.30), river*step(0.0, l.sd));
    q = mix(q, sea, wet);
    if (!dry) q = mix(q, vec3(0.80,0.74,0.58), (1.0 - smoothstep(0.0, 0.03 + px*0.02, abs(l.sd - 0.018)))*0.55*(1.0 - snow)*(1.0 - smoothstep(0.1, 1.2, px))*(1.0 - smoothstep(0.2, 0.5, steep)));
    // light
    vec3 T = sunAt(max(l.h, 0.0), day);
    N = normalize(mix(N, d, wet));
    if (wet > 0.5 && px < 0.4) {
        vec4 w = noised(p/0.5 + v.cam.w*vec3(0.10,0.07,0.05)), w2 = noised(p/0.13 - v.cam.w*vec3(0.11,0.16,0.09));
        N = normalize(N + (w.yzw*0.03 + w2.yzw*0.025*small)*(1.0 - smoothstep(0.1, 0.4, px)));
    }
    float sun = max(dot(N, S), 0.0)*smoothstep(-0.02, 0.03, day), shade = 1.0;
    if (v.gair.x > 0.01 && day > 0.0) shade = 1.0 - 0.72*cloudAt(normalize(d + (S - d*day)/max(day, 0.15)*5.0/ER), px, px < 2.0);
    if (v.st[2].y > 0.5 && v.st[0].y > 0.5) sun = tones(sun);
    vec3 lit = T*v.bodies.z*sun*shade*1.28 + skyFill(day)*(0.65 + 0.35*dot(N, d)) + vec3(0.0035,0.0045,0.008);
    vec3 col = pow(max(q, vec3(0)), vec3(2.2))*lit*1.18;
    vec3 R = reflect(eye, N);
    float fres = 0.02 + 0.98*pow(1.0 - max(dot(-eye, N), 0.0), 5.0), rough = mix(420.0, 22.0, smoothstep(0.01, 0.8, px));
    col += wet*(fres*0.55*vec3(0.22,0.40,0.68)*smoothstep(-0.10, 0.3, day) + T*shade*pow(max(dot(R, S), 0.0), rough)*mix(2.4, 0.13, smoothstep(0.01, 0.8, px))*step(0.0, day));
    if ((code & 2) != 0 && !dry) {     // towns at night
        float glow = max(pow(smoothstep(0.06, 1.0, lay.b), 1.5), town*0.45), spread = smoothstep(0.15, 0.85, n0*0.55 + n1*0.45);
        spread = mix(0.45, spread, 1.0 - smoothstep(3.0, 16.0, px));
        col += mix(vec3(1.0,0.50,0.16), vec3(1.0,0.78,0.46), glow)*glow*mix(lamps, 1.0, smoothstep(0.1, 0.6, px))*mix(spread*2.0, 1.0, town*(1.0 - smoothstep(0.3, 1.5, px)))*(1.0 - smoothstep(-0.16, 0.02, day))*(1.0 - wet)*0.75;
    }
    col = pow(shoulder(col), vec3(1.0/2.2));
    if (v.st[2].y > 0.5) col = finish(col, toWorld(N), toWorld(d), V);
    if ((code & 4) != 0) {
        float la = asin(clamp(d.y, -1.0, 1.0))*180.0/PI, lo = l.uv.x*360.0 - 180.0, g = px/ER*180.0/PI, w = max(0.0015, g*0.5), step_ = px > 4.0 ? 15.0 : px > 0.5 ? 5.0 : 1.0;
        float k = max(mapLine((fract(la/step_ + 0.5) - 0.5)*step_, w, g), mapLine((fract(lo/step_ + 0.5) - 0.5)*step_*cs, w, g)*step(abs(la), 89.0))*0.4;
        k = max(k, max(mapLine(la, w*2.2, g), mapLine(lo*cs, w*2.2, g))*0.8);
        k = max(k, max(mapLine(abs(la) - 23.44, w*1.4, g), mapLine(abs(la) - 66.56, w*1.4, g))*step(0.5, fract(lo/3.0))*0.7);
        col = mix(col, vec3(0.98,0.95,0.84), k*(0.35 + 0.65*smoothstep(-0.1, 0.2, day)));
    }
    o = vec4(planetAir(V, s, col, 10), away(dist));
}
