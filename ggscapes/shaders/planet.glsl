// planet.glsl - the Earth, 1 to 1,000: how high the ground is, its air and its clouds. src/planet.h works the ground out in the same way for
// whoever stands on it: change both. All of it is in the globe's own meters (a real kilometer), x y z from its middle, y to the north pole.
// v.globe: up from the eye, how much bigger it was made. v.gx, gy, gz: where its axes point in the world.
// v.gair: how cloudy, mountains times as high, 1 without water + 2 lights + 4 map lines, how high the eye is over the sea
layout(set=0,binding=5) uniform sampler2D earthLook; // r g b, open water
layout(set=0,binding=6) uniform sampler2D earthLay;  // height, clouds, lights
layout(set=0,binding=7) uniform sampler2D earthWet;  // open water, finer
layout(std430,set=0,binding=8) readonly buffer Rivers { uint riv[]; };
#include "planetnear.glsl"
// v.cityM: the middle of the nearest city, and how far it reaches (0: none near). v.cityX, cityY: which way its streets run

float earthKm(float a) {
    a = a*255.0 - 100.0;
    return a > 0.0 ? a*a/24025.0*8.85 : -a*a/10000.0*11.0;
}
vec2 geoUv(vec3 d) {
    float lon = atan(-d.z, d.x) + 0.534;
    return vec2(fract(lon/(2.0*PI) + 0.5), 0.5 - asin(clamp(d.y, -1.0, 1.0))/PI);
}
vec4 noised(vec3 x) { // 0 to 1, and which way it rises
    vec3 fi = floor(x), f = x - fi, u = f*f*f*(f*(f*6.0 - 15.0) + 10.0), du = 30.0*f*f*(f*(f - 2.0) + 1.0);
    ivec3 i = ivec3(fi);
    float a = hash(i), b = hash(i + ivec3(1,0,0)), c = hash(i + ivec3(0,1,0)), d = hash(i + ivec3(1,1,0));
    float e = hash(i + ivec3(0,0,1)), g = hash(i + ivec3(1,0,1)), h = hash(i + ivec3(0,1,1)), k = hash(i + ivec3(1,1,1));
    float k1 = b - a, k2 = c - a, k3 = e - a, k4 = a - b - c + d, k5 = a - c - e + h, k6 = a - b - e + g, k7 = -a + b + c - d + e - g - h + k;
    return vec4(a + k1*u.x + k2*u.y + k3*u.z + k4*u.x*u.y + k5*u.y*u.z + k6*u.z*u.x + k7*u.x*u.y*u.z,
                du*vec3(k1 + k4*u.y + k6*u.z + k7*u.y*u.z, k2 + k5*u.z + k4*u.x + k7*u.z*u.x, k3 + k6*u.x + k5*u.y + k7*u.x*u.y));
}
float noise1(vec3 x) {
    vec3 fi = floor(x), f = x - fi;
    f = f*f*(3.0 - 2.0*f);
    ivec3 i = ivec3(fi);
    return mix(mix(mix(hash(i), hash(i + ivec3(1,0,0)), f.x), mix(hash(i + ivec3(0,1,0)), hash(i + ivec3(1,1,0)), f.x), f.y),
               mix(mix(hash(i + ivec3(0,0,1)), hash(i + ivec3(1,0,1)), f.x), mix(hash(i + ivec3(0,1,1)), hash(i + ivec3(1,1,1)), f.x), f.y), f.z);
}
float layAt(vec2 uv) { // the height map without its corners
    const vec2 S = vec2(2048, 1024);
    vec2 x = uv*S - 0.5, f = fract(x), i = x - f, f2 = f*f, f3 = f2*f;
    vec2 w0 = (1.0 - f)*(1.0 - f)*(1.0 - f)/6.0, w1 = (4.0 - 6.0*f2 + 3.0*f3)/6.0, w3 = f3/6.0, w2 = 1.0 - w0 - w1 - w3;
    vec2 a = w0 + w1, b = w2 + w3, p = (i - 0.5 + w1/a)/S, q = (i + 1.5 + w3/b)/S;
    return (textureLod(earthLay, p, 0.0).r*a.x + textureLod(earthLay, vec2(q.x,p.y), 0.0).r*b.x)*a.y + (textureLod(earthLay, vec2(p.x,q.y), 0.0).r*a.x + textureLod(earthLay, q, 0.0).r*b.x)*b.y;
}
vec3 meander(vec3 p) { // the lines of the rivers have a point every 5 m or so: they are bent in between
    return noised(p/9.0 + 3.1).yzw*1.1 + noised(p/3.1 + 8.7).yzw*0.38 + noised(p/1.1).yzw*0.12;
}
void axes(vec3 d, out vec3 E, out vec3 U, out float cs);
vec3 flatAt(vec3 p, float L) { // the ground in patches of about L, each laid out its own way: where one is in it, and its number
    vec3 c = floor(p/L), m = (c + 0.5)*L, E, U;
    float k = hash(ivec3(c)), cs, a = k*1.5;
    axes(normalize(m), E, U, cs);
    vec2 e = vec2(dot(p - m, E), dot(p - m, U));
    return vec3(e.x*cos(a) + e.y*sin(a), e.y*cos(a) - e.x*sin(a), k);
}
vec3 riverAt(vec2 uv, float cs) { // how far the nearest river is, up to 9 m, and which way: to the east and to the south
    ivec2 g = ivec2(riv[0], riv[1]), c = clamp(ivec2(uv*vec2(g)), ivec2(0), g - 1);
    uint k = 2u + uint(c.y*g.x + c.x)*2u, at = riv[k], n = min(riv[k + 1u], 48u);
    float best = 81.0;
    vec2 m = vec2(2.0*PI*ER*cs, PI*ER), to = vec2(0);
    for (uint i = 0u; i < n; i++) {
        uint a = riv[at + i*2u], b = riv[at + i*2u + 1u];
        vec2 p = vec2(a & 65535u, a >> 16)/65536.0 - uv, q = vec2(b & 65535u, b >> 16)/65536.0 - uv;
        p.x -= floor(p.x + 0.5), q.x -= floor(q.x + 0.5);
        p *= m, q *= m;
        vec2 e = q - p, r = p + e*clamp(-dot(p, e)/max(dot(e, e), 1e-9), 0.0, 1.0);
        float l = dot(r, r);
        if (l < best) best = l, to = r;
    }
    best = sqrt(best);
    return vec3(best, to/max(best, 1e-4));
}
// The map of heights has a point every 20 m, so it knows no peaks. These are measured
#define PK(la, lo, h) vec4(cos(radians(la))*cos(radians(lo) - 0.534)*ER, sin(radians(la))*ER, -cos(radians(la))*sin(radians(lo) - 0.534)*ER, h)
const int PEAKS = 24;
const vec4 PEAK[PEAKS] = vec4[](PK(27.988,86.925,8.849), PK(35.881,76.514,8.611), PK(27.703,88.147,8.586), PK(28.596,83.820,8.091), PK(28.697,83.487,8.167), PK(28.549,84.560,8.163), PK(35.237,74.589,8.126), PK(45.833,6.865,4.808),
    PK(45.976,7.658,4.478), PK(46.537,7.962,4.158), PK(46.382,9.908,4.049), PK(35.361,138.728,3.776), PK(-3.066,37.359,5.895), PK(63.069,-151.006,6.190), PK(-32.653,-70.011,6.961), PK(46.853,-121.760,4.392),
    PK(43.349,42.445,5.642), PK(39.702,44.298,5.137), PK(40.822,14.426,1.281), PK(37.751,14.993,3.357), PK(-0.684,-78.437,5.897), PK(-1.469,-78.817,6.263), PK(-43.595,170.142,3.724), PK(19.023,-98.622,5.426));
float cliffs(float r) { // the Grand Canyon, from its river to its rim, in steps
    float t = (1.0 - smoothstep(0.0, 7.0, r))*6.0;
    return (floor(t) + smoothstep(0.35, 1.0, fract(t)))/6.0;
}
const vec4 CANYON = PK(36.15, -112.35, 1.45);
struct Land {
    float h, sd, river, km, rough, coast, cut; // height, over 0 on land, meters to a river, what the map says, how rugged, noise, how far down a canyon
    vec2 slope;                           // to the east and to the north
    vec3 warp;                            // noise to push a map about with
    vec2 uv;
};
void axes(vec3 d, out vec3 E, out vec3 U, out float cs) {
    cs = sqrt(max(dot(d.xz, d.xz), 1e-6));
    E = vec3(d.z, 0, -d.x)/cs;
    U = vec3(-d.x*d.y, cs*cs, -d.z*d.y)/cs;
}
// d: from the middle. p: the same on the ground, in meters. cut: what is smaller than this is left out. px: how much a point of the picture covers
Land landAt(vec3 d, vec3 p, float cut, float px) {
    Land o;
    vec3 E, U;
    float cs;
    axes(d, E, U, cs);
    const bool dry = (int(v.gair.z + 0.5) & 1) != 0;
    vec2 uv = o.uv = geoUv(d);
    float code = layAt(uv), far = textureLod(earthLay, uv, 3.0).r*255.0;
    vec2 st = vec2(1.0/2048.0/max(cs, 0.04), 1.0/1024.0);
    float e0 = earthKm(textureLod(earthLay, uv - vec2(st.x,0), 0.0).r), e1 = earthKm(textureLod(earthLay, uv + vec2(st.x,0), 0.0).r);
    float n0 = earthKm(textureLod(earthLay, uv + vec2(0,st.y), 0.0).r), n1 = earthKm(textureLod(earthLay, uv - vec2(0,st.y), 0.0).r);
    o.km = earthKm(code);
    if (!dry) { e0 = max(e0, 0.0); e1 = max(e1, 0.0); n0 = max(n0, 0.0); n1 = max(n1, 0.0); }
    vec2 lie = vec2(e1 - e0, n1 - n0)/(4.0*PI*ER/2048.0);
    float ice = smoothstep(0.70, 0.86, dot(textureLod(earthLook, uv, 1.0).rgb, vec3(0.30,0.59,0.11)));
    o.rough = (0.05 + 0.95*smoothstep(0.0012, 0.020, length(lie)))*(1.0 - 0.8*ice);
    float hr = 0.0, f = 0.0, L = 24.0, A = 1.65, c = 0.16;
    vec3 g = vec3(0);
    o.warp = vec3(0);
    for (int i = 0; i < 9; i++) {
        float w = smoothstep(1.0, 2.0, L/cut);
        if (w <= 0.0) break;
        vec4 n = noised(p/L + float(i)*vec3(17.3, 5.9, 31.7));
        float s = n.x*2.0 - 1.0, a = A*w/(1.0 + 1.6*dot(g, g));
        hr += a*(0.62 - abs(s));
        g -= a*sign(s)*2.0*n.yzw/L;
        if (i > 1) f += s*c*w, c *= 0.62;
        if (i > 0 && i < 6) o.warp += n.yzw*L*w;
        L *= 0.5, A *= 0.5*0.93;
    }
    o.coast = f;
    float m = textureLod(earthWet, uv, max(log2(px/4.63), 0.0)).r;
    o.sd = dry ? 1.0 : 0.5 - m + f;
    float shore = smoothstep(0.0, 0.35, o.sd), sea = smoothstep(104.0, 96.0, far);
    vec3 rv = vec3(9, 0, 0);
    if (cut < 30.0 && !dry) {
        vec3 b = meander(p);
        rv = riverAt(uv + vec2(dot(b, E)/(2.0*PI*max(cs, 0.04)), -dot(b, U)/PI)/ER, cs);
    }
    o.river = rv.x;
    float vale = 0.12 + 0.88*smoothstep(0.0, 6.0, o.river);
    float base = dry ? o.km : max(o.km, 0.0)*mix(1.0, shore, sea);
    o.h = base + (o.rough*hr*vale + (dry ? 0.0 : 0.012))*shore;
    vec2 gg = vec2(dot(g, E), dot(g, U));
    o.slope = (lie + gg*o.rough*vale)*shore;
    for (int i = 0; i < PEAKS; i++) {
        vec3 q = p - PEAK[i].xyz;
        float r = dot(q, q);
        if (r > 196.0) continue;
        r = sqrt(r);
        float H = PEAK[i].w, k = clamp(0.9 - 0.45*hr, 0.55, 1.5), s = H*0.05 + 0.10;
        vec2 e = vec2(dot(q, E), dot(q, U)), way = e/max(r, 0.02);
        if (!(i == 11 || i == 12 || (i > 14 && i != 22))) { // no volcano: it has three faces, and ridges between them
            vec2 f = vec2(0);
            float m = -1e9;
            for (int j = 0; j < 3; j++) {
                float a = float(i)*1.7 + float(j)*2.0944, x = e.x*cos(a) + e.y*sin(a);
                if (x > m) m = x, f = vec2(cos(a), sin(a));
            }
            r = mix(r, m*1.4, 0.55), way = mix(way, f*1.4, 0.55), s *= 1.1;
        }
        float own = 0.65*o.rough*smoothstep(0.0, 1.6, r), t = H - r*s*k + (hr - 0.4)*own, x = t - o.h, w = clamp(0.5 + x/1.4, 0.0, 1.0), y = max(0.7 - abs(x), 0.0);
        o.slope = mix(o.slope, gg*(r*s*0.45 + own) - way*s*k, w);
        o.h = max(o.h, t) + y*y/2.8*smoothstep(0.0, 1.0, r);
    }
    o.cut = 0.0;
    vec3 q = p - CANYON.xyz;
    float in_ = dry ? 0.0 : 1.0 - smoothstep(60.0, 95.0, length(q));
    if (in_ > 0.0) {
        float r = o.river - 0.2 + 1.5*(hr - 0.35)*smoothstep(0.3, 2.5, o.river), a = cliffs(r), b = cliffs(r + 0.03);
        o.cut = a*in_;
        o.h -= o.cut*CANYON.w;
        o.slope += (gg*1.5*smoothstep(0.3, 2.5, o.river) + vec2(-rv.y, rv.z))*(a - b)/0.03*in_*CANYON.w;
    }
    o.h *= v.gair.y;
    if (!dry) o.h = max(o.h, 0.0);
    o.slope *= v.gair.y;
    return o;
}

// ---- the air, all of it
float overSea(float t, float b) { float h = v.gair.w, q = h*(2.0*ER + h) + 2.0*b*t + t*t; return q/(ER + sqrt(max(ER*ER + q, 0.0))); }
vec2 shell(float r, float b) { // where a line of sight goes through a ball r higher than the sea. x > y: nowhere
    float h = v.gair.w, c = (h - r)*(2.0*ER + h + r), q = b*b - c;
    if (q < 0.0) return vec2(1, -1);
    q = sqrt(q);
    float s = b > 0.0 ? -b - q : -b + q, o = abs(s) > 1e-6 ? c/s : 0.0;
    return vec2(min(s, o), max(s, o));
}
float cloudAt(vec3 d, float px, bool fine) {
    vec2 uv = geoUv(d);
    float m = smoothstep(0.03, 0.85, textureLod(earthLay, uv, max(log2(px/19.5), 0.0)).g), n = 0.0, a = 0.5, L = 34.0, sum = 0.0;
    if (m <= 0.002) return 0.0;
    vec3 p = d*ER + vec3(0.05, 0.0, 0.03)*v.cam.w;
    for (int i = 0; i < (fine ? 7 : 4); i++) {
        float w = smoothstep(0.7, 2.0, L/px);
        n += a*mix(0.5, noise1(p/L + float(i)*7.7), w);
        sum += a;
        a *= 0.56, L *= 0.43;
    }
    n = n/sum - 0.5;
    return smoothstep(0.10, 0.95, m + n*1.9*smoothstep(0.0, 0.25, m))*v.gair.x;
}
// What the sky, or a place on the ground t away (below 0: nothing there), looks like through all of it. ray: into the world
vec3 planetAir(vec3 ray, float t, vec3 col, int steps) {
    vec3 up = v.globe.xyz, d = normalize(toGeo(ray)/OVAL), S = normalize(toGeo(v.sun.xyz)/OVAL);
    float b = (ER + v.gair.w)*dot(up, d), far = t < 0.0 ? 1e6 : t;
    vec3 lin = pow(max(col, vec3(0)), vec3(2.2)), light = vec3(0), gone = vec3(1), eye = up*(ER + v.gair.w);
    vec2 top = shell(AIR_TOP, b);
    float t0 = max(top.x, 0.0), t1 = min(top.y, far);
    // clouds: a sheet at 5 m, and thin ice at 10
    float at[2], cover[2];
    vec3 white[2];
    for (int i = 0; i < 2; i++) {
        at[i] = 1e7, cover[i] = 0.0, white[i] = vec3(0);
        if (v.gair.x < 0.01) continue;
        float H = i == 0 ? 5.0 : 10.0;
        vec2 s = shell(H, b);
        if (s.x > s.y) continue;
        float w = s.x > 0.0 ? s.x : s.y;
        if (w <= 0.0 || w > far) continue;
        vec3 q = normalize(eye + d*w);
        float mu = dot(q, d), px = w*v.misc.y/max(abs(mu), 0.12), k = cloudAt(i == 0 ? q : normalize(q + vec3(0.03,0.01,0.02)), px, true);
        if (i == 1) k = smoothstep(0.35, 1.0, k)*0.35*(0.6 + 0.4*noise1(q*ER/vec3(9.0,1.5,4.0)));
        k *= smoothstep(0.0, 0.7, abs(v.gair.w - H))*(1.0 - exp(-1.0/max(1.0 - abs(mu), 0.001)));
        k = 1.0 - pow(1.0 - min(k, 0.995), min(1.0/max(abs(mu), 0.25), 3.0));
        if (k < 0.003) continue;
        float sm = dot(q, S), lean = i == 0 ? cloudAt(normalize(q + (S - q*sm)*0.0009), px*2.0, false) : k;
        vec3 sun = sunAt(H, sm);
        float lit = clamp(0.75 + (k - lean)*1.3, 0.25, 1.15);
        bool under = v.gair.w < H;
        lit *= under ? 1.0 - 0.55*k : 1.0;
        white[i] = sun*lit*0.82*smoothstep(-0.10, 0.10, sm) + vec3(0.10,0.14,0.21)*smoothstep(-0.12, 0.35, sm);
        at[i] = w, cover[i] = k;
    }
    if (t1 > t0) {
        float near_ = t0 > 0.0 ? 0.0 : 1.0;
        vec2 ph = phases(dot(d, S));
        vec3 dep = vec3(0), sumR = vec3(0), sumM = vec3(0);
        float last = 0.0;
        bool passed[2];
        passed[0] = passed[1] = false;
        vec3 mulA = vec3(1);
        for (int i = 0; i < steps; i++) {
            float e = float(i + 1)/float(steps), s1 = mix(e, e*e, near_), dt = (s1 - last)*(t1 - t0), tt = t0 + (last + s1)*0.5*(t1 - t0);
            last = s1;
            float h = max(overSea(tt, b), 0.0), dr = exp(-h/8.0)*dt, dm = exp(-h/1.3)*dt;
            vec3 here = BLUE*dr + MILK*1.1*dm;
            vec3 trans = exp(-dep - here*0.5);
            for (int k = 0; k < 2; k++)
                if (!passed[k] && tt >= at[k]) {
                    passed[k] = true;
                    light += white[k]*exp(-dep)*cover[k]*mulA;
                    mulA *= 1.0 - cover[k];
                }
            vec3 q = normalize(eye + d*tt), sun = sunAt(h, dot(q, S));
            sumR += (sun + vec3(0.05)*smoothstep(-0.15, 0.25, dot(q, S)))*trans*dr*mulA;
            sumM += sun*trans*dm*mulA;
            dep += here;
        }
        for (int k = 0; k < 2; k++)
            if (!passed[k]) {
                light += white[k]*exp(-dep)*cover[k]*mulA;
                mulA *= 1.0 - cover[k];
            }
        gone = exp(-dep)*mulA;
        light += 1.0 - exp(-(sumR*BLUE*ph.x + sumM*MILK*ph.y)*airLight(t));
        if (t < 0.0) lin *= mix(1.0, 0.2, smoothstep(-0.1, 0.1, dot(up, S))*(1.0 - smoothstep(35.0, 74.0, v.gair.w))*(1.0 - smoothstep(0.99990, 0.99996, dot(d, S))))*mix(1.0/(1.0 + mix(60.0, 6.0, smoothstep(40.0, 300.0, v.gair.w))*dot(light, vec3(0.3,0.6,0.1))), 1.0, smoothstep(0.992, 0.9998, dot(d, S))); // no stars by day
    }
    return pow(lin*gone + light, vec3(1.0/2.2));
}
