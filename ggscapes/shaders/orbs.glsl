// More suns, planets and moons. Included by common.glsl. Each is six vec4 in v.orb, filled in by applySky in src/scene.h:
// 0 direction, radius in radians   1 color, kind   2 second color, light it gives now   3 axis, how far it has turned
// 4 glow, brightness of its night, rings, lost in the air   5 seed, light it gives with nothing in front, cosine of how far out it reaches
float noise3(vec3 p) {
    ivec3 i = ivec3(floor(p));
    vec3 f = p - vec3(i);
    f = f*f*(3.0-2.0*f);
    vec4 a = vec4(hash(i), hash(i+ivec3(1,0,0)), hash(i+ivec3(0,1,0)), hash(i+ivec3(1,1,0))), b = vec4(hash(i+ivec3(0,0,1)), hash(i+ivec3(1,0,1)), hash(i+ivec3(0,1,1)), hash(i+ivec3(1,1,1)));
    a = mix(a, b, f.z);
    a.xy = mix(a.xy, a.zw, f.y);
    return mix(a.x, a.y, f.x);
}
float fbm3(vec3 p, float fw) { // fw: how much of it one pixel covers. What is finer than that is left out
    float s = 0.0, a = 0.5, f = 1.0;
    for (int i = 0; i < 5; i++) {
        float k = 1.0 - smoothstep(0.3, 0.8, fw*f);
        s += a*(k > 0.0 ? mix(0.5, noise3(p*f + float(i)*17.3), k) : 0.5);
        a *= 0.5;
        f *= 2.07;
    }
    return s/0.96875;
}
void craters(vec3 p, float f, float fw, int sd, inout vec3 n, inout vec3 q) {
    float keep = 1.0 - smoothstep(0.08, 0.30, fw*f);
    if (keep <= 0.0) return;
    p *= f;
    ivec3 b = ivec3(floor(p - 0.5));
    for (int i = 0; i < 8; i++) {
        ivec3 c = b + ivec3(i&1, i>>1&1, i>>2), h = c + ivec3(sd*31, sd*17, sd*7);
        if (hash(h + 401) > 0.7) continue;
        float r = 0.10 + 0.25*hash(h);
        vec3 w = p - vec3(c) - vec3(hash(h+101), hash(h+211), hash(h+307));
        float l = length(w), d = l/r;
        if (d > 1.4) continue;
        w /= max(l, 1e-4);
        float in_ = 1.0 - smoothstep(0.85, 1.05, d), out_ = smoothstep(0.85, 1.05, d)*(1.4-d)/0.4; // a bowl, and what was thrown out round it
        n += w*keep*(0.40*out_ - 0.62*in_*smoothstep(0.05, 0.85, d));
        q *= 1.0 + keep*(0.09*out_ - 0.16*in_);
    }
}
vec3 lightOn(vec3 T, vec3 P) { // where a planet gets its light from. Truly, all but those far from the sun would be thin crescents: they are turned to you a little, except close to it
    return normalize(T - P*0.95*smoothstep(0.08, 0.38, length(T - P)));
}
vec3 bandsOf(int k, vec3 a, vec3 b, vec3 s, float fw, int sd, out vec3 ember, inout vec3 n, out float wet) { // the ground of a planet. s: the spot, with its axis as y
    vec3 o = s + vec3(sd%97, sd%89, sd%83)*1.37, q = a;
    ember = vec3(0);
    wet = 0.0;
    if (k == 1) {
        float h = fbm3(o*2.2, fw*2.2), g = fbm3(o*7.0 + 5.0, fw*7.0);
        q = mix(b, a, smoothstep(0.38, 0.62, h*0.75 + g*0.25))*(0.82 + 0.36*g);
        craters(o, 3.0, fw, sd, n, q);
        q = mix(q, vec3(0.90,0.92,0.94), smoothstep(0.90, 0.95, abs(s.y) + 0.10*(g-0.5)));
    } else if (k == 2) {
        q = mix(b, a, smoothstep(0.40, 0.58, fbm3(o*1.7, fw*1.7)))*(0.86 + 0.28*fbm3(o*9.0, fw*9.0));
        craters(o, 1.7, fw, sd, n, q);
        craters(o, 4.3, fw, sd+3, n, q);
        craters(o, 10.0, fw, sd+5, n, q);
    } else if (k == 3) {
        float e = hash(ivec3(sd,5,1)), wob = fbm3(vec3(o.x*2.0, o.y*7.0, o.z*2.0), fw*4.0) - 0.5, y = s.y*(5.0 + 4.0*e) + float(sd) + wob*1.1;
        float t = noise3(vec3(y, 3.0, 1.0))*0.65 + noise3(vec3(y*2.7, 9.0, 4.0))*0.35, fine = fbm3(vec3(o.x*5.0, o.y*30.0 + wob*5.0, o.z*5.0), fw*18.0);
        q = mix(b, a, smoothstep(0.30, 0.70, t))*(0.86 + 0.28*fine);
        float lo = 6.2832*hash(ivec3(sd,7,2)), la = -0.42 + 0.30*hash(ivec3(sd,7,3));             // a storm that never ends
        vec3 at = vec3(cos(lo)*sqrt(1.0-la*la), la, sin(lo)*sqrt(1.0-la*la)), w = s - at;
        float r = length(vec3(w.x, w.y*1.9, w.z))/0.30, sw = noise3(vec3(r*7.0 - wob*4.0, 1.0, 1.0));
        q = mix(q, mix(b*vec3(1.15,0.80,0.70), a, sw*0.55), (1.0 - smoothstep(0.75, 1.0, r))*0.85);
        q *= 1.0 - 0.18*smoothstep(0.75, 1.0, abs(s.y));
    } else if (k == 4) {
        float h = fbm3(o*1.9, fw*1.9), g = fbm3(o*6.0 + 3.0, fw*6.0), e = max(fw*2.0, 0.012), land = smoothstep(0.52-e, 0.52+e, h);
        vec3 dry = mix(b, vec3(0.70,0.60,0.40), smoothstep(0.35, 0.05, abs(s.y) + 0.25*(g-0.4))*0.8);
        q = mix(a*(0.75 + 1.1*smoothstep(0.42, 0.52, h)), dry*(0.70 + 0.6*g), land);
        float ice = smoothstep(0.80, 0.86, abs(s.y) + 0.16*(g-0.5));
        q = mix(q, vec3(0.93,0.95,0.97), ice);
        vec3 cl = vec3(o.x, o.y*1.7, o.z)*2.3 + (g-0.5)*1.1;
        float cloud = smoothstep(0.52, 0.70, fbm3(cl + 11.0, fw*2.6));
        q = mix(q, vec3(0.97), cloud*0.92);
        wet = (1.0-land)*(1.0-ice)*(1.0-cloud);
    } else {
        float g = fbm3(o*4.0, fw*4.0), r1 = abs(fbm3(o*2.4 + (g-0.5)*0.9, fw*2.4) - 0.5), r2 = abs(fbm3(o*5.5 + 9.0, fw*5.5) - 0.5);
        float hot = max(1.0 - smoothstep(0.0, 0.035 + fw, r1), 0.6*(1.0 - smoothstep(0.0, 0.03 + fw, r2)));
        hot = max(hot, smoothstep(0.60, 0.68, fbm3(o*1.4 + 21.0, fw*1.4)));
        q = b*(0.6 + 0.8*g);
        ember = mix(a*0.8, a + vec3(0.25,0.30,0.12), hot)*hot;
    }
    return q;
}
// All of them over what lies behind. shine: how much of a sun is here, for the clouds. suns: false leaves those out
vec3 orbsOver(vec3 c, vec3 d, bool suns, out float shine) {
    shine = 0.0;
    int n = int(v.bodies.x + 0.5);
    if (n == 0) return c;
    vec3 sky = air(d), W = mix(vec3(1), v.pal[4].rgb, 0.4)*v.bodies.z;
    if (v.hdr.x > 0.5) sky = min(sky, c);                                         // a picture's air is a blur with its sun in it
    W /= max(1.0, max(W.r, max(W.g, W.b))/1.15);                                  // the sun of a picture can be any brightness
    float day = smoothstep(0.10, 0.50, dot(sky, vec3(0.30,0.59,0.11))), low = 0.65*(1.0 - smoothstep(0.0, 0.24, abs(d.y)))*mix(0.4, 1.0, day), px = v.misc.y;
    sky *= mix(0.72, 1.0, day)*(1.0 - 0.6*smoothstep(0.965, 0.999, dot(d,v.sun.xyz))*step(0.01, v.bodies.y)); // whatever stands before the sun is dark against it
    for (int i = 0; i < n; i++) {
        vec4 o0 = v.orb[i*6], o1 = v.orb[i*6+1], o2 = v.orb[i*6+2], o3 = v.orb[i*6+3], o4 = v.orb[i*6+4], o5 = v.orb[i*6+5];
        vec3 P = o0.xyz, A = o3.xyz, S = lightOn(v.sun.xyz, P), dim = sky*(1.0 - 0.45*shine);
        float cs = dot(d,P), r = o0.w, R = sin(r);
        int k = int(o1.w + 0.5), sd = int(o5.x + 0.5);
        if (cs < o5.z || (k == 0 && !suns)) continue;
        float ang = atan(length(cross(d,P)), cs), e = 1.0 - smoothstep(r - px*0.7, r + px*0.7, ang), fw = px/max(R,1e-4);
        float near_ = cs - sqrt(max(cs*cs - 1.0 + R*R, 0.0));                     // to a ball one away from here
        vec3 g = normalize(d*near_ - P), X = normalize(abs(A.y) < 0.9 ? cross(vec3(0,1,0), A) : cross(vec3(1,0,0), A)), Z = cross(X, A);
        float mu = max(dot(g,-d), 0.0), ct = cos(o3.w), st = sin(o3.w);
        mat3 B = mat3(X*ct + Z*st, A, Z*ct - X*st);
        vec3 s = g*B;                                                             // the same spot when it did not turn or lean
        if (k == 0) {
            float h = ang/r;
            vec3 glow = o1.rgb*o4.x*0.75*exp(-max(h-1.0, 0.0)*1.5)*(1.0 - smoothstep(3.5, 6.0, h));
            c += glow*(1.0 - 0.6*clamp(c, 0.0, 1.0));
            if (e <= 0.0) continue;
            float t = fbm3(s*5.0 + float(sd), fw*5.0)*0.6 + fbm3(s*14.0, fw*14.0)*0.4;
            vec3 q = mix(o2.rgb, o1.rgb, smoothstep(0.05, 0.80, mu + 0.9*(t-0.5)));
            c = mix(c, (q + 0.10*o1.rgb*mu)*mix(1.0, v.sun.w, clamp(o5.y*1.6, 0.0, 1.0)), e);
            shine = max(shine, e);
            continue;
        }
        float through = 1.0 - clamp(o4.w + low*(1.0-o4.w), 0.0, 1.0);
        if (k == 6) {                                                             // a black hole: nothing, and what falls into it on the way
            float h = ang/r, turn = dot(normalize(d - P*cs + 1e-6), cross(A,P));  // the side that comes toward you is brighter
            vec3 hot = mix(o1.rgb, vec3(1.0,0.97,0.90), 0.55);
            c = mix(c, sky*(1.0-through), e);
            float line = exp(-abs(h-1.03)*42.0)*1.25, arc = smoothstep(1.02, 1.10, h)*exp(-max(h-1.10, 0.0)*7.0)*(0.75 + 0.35*fbm3(vec3(h*16.0, dot(d-P,X)/R, dot(d-P,Z)/R), fw*16.0)); // light from behind it, bent round
            c += (hot*line + mix(o2.rgb, hot, exp(-max(h-1.05, 0.0)*5.0))*arc)*clamp(1.0 + 0.55*turn, 0.0, 2.0)*through*(0.35 + 0.65*o4.x);
            float dn6 = dot(d,A);
            if (o4.z > 0.0 && abs(dn6) > 1e-4) {
                float t = dot(P,A)/dn6;
                vec3 q = d*t - P;
                float rho = length(q)/R, u = (rho - 1.30)/(o4.z - 1.30);
                if (t > 0.0 && u > 0.0 && u < 1.0) {
                    float a = atan(dot(q,Z), dot(q,X)) + o3.w + 2.2/rho;
                    vec3 at = vec3(cos(a), sin(a), 0.0);
                    float f = fbm3(vec3(at.xy*1.6, rho*7.0), fw*8.0)*0.55 + fbm3(vec3(at.xy*3.7, rho*19.0), fw*20.0)*0.45;
                    float al = smoothstep(0.0, 0.05, u)*pow(1.0-u, 1.5)*clamp(3.2*(f - 0.22), 0.0, 1.4)*(1.0 - e*step(near_, t));
                    vec3 col = mix(o2.rgb, hot, pow(1.0-u, 3.0))*clamp(1.0 + 0.70*dot(normalize(q), cross(A,P)), 0.2, 1.8);
                    c = mix(c, col*1.15, clamp(al*1.3, 0.0, 1.0)*through) + col*al*0.22*through;
                }
            }
            continue;
        }
        vec3 haze_ = k == 4 ? vec3(0.45,0.68,1.0) : mix(o1.rgb, vec3(0.8), 0.3);
        if (e < 1.0 && o4.x > 0.0) {                                              // its air, on the side where it is day
            vec3 out_ = normalize(d - P*cs + 1e-6);
            c += haze_*o4.x*0.55*exp(-(max(ang - r, 0.0))/(r*0.045 + 1e-5))*smoothstep(-0.35, 0.5, dot(out_ - P*0.35, S))*(1.0-e)*through*v.bodies.z*(1.0 - 0.6*clamp(c, 0.0, 1.0));
        }
        if (e > 0.0) {
            vec3 ember, m = s, q;
            float wet;
            q = bandsOf(k, o1.rgb, o2.rgb, s, fw/max(mu, 0.25), sd, ember, m, wet);
            vec3 N = normalize(B*m);
            float l = smoothstep(-0.05, 0.12, dot(g,S))*pow(max(dot(N,S), 0.0), 0.75);
            if (o4.z > 0.0) {                                                     // the shadow of its rings
                float to = -dot(g,A)/(abs(dot(S,A)) > 1e-3 ? dot(S,A) : 1e-3), rho = length(g + S*to), u = (rho - 1.25)/(o4.z - 1.25);
                if (to > 0.0) l *= 1.0 - 0.6*smoothstep(0.0, 0.06, u)*(1.0 - smoothstep(0.94, 1.0, u));
            }
            vec3 sum = W*l + o4.y, open_ = W*smoothstep(-0.05, 0.40, dot(g,S)) + o4.y; // open_: without its craters, for where the day ends
            for (int j = 0; j < n; j++)
                if (j != i && v.orb[j*6+1].w < 0.5) {
                    vec3 T = lightOn(v.orb[j*6].xyz, P);
                    sum += v.orb[j*6+1].rgb*v.orb[j*6+5].y*smoothstep(-0.05, 0.12, dot(g,T))*pow(max(dot(N,T), 0.0), 0.75);
                    open_ += v.orb[j*6+1].rgb*v.orb[j*6+5].y*smoothstep(-0.05, 0.40, dot(g,T));
                }
            q *= sum;
            q += W*wet*pow(max(dot(reflect(S,g), d), 0.0), 40.0)*0.5*l;           // the sun on its seas
            q = mix(q, haze_*l*W, o4.x*0.75*pow(1.0-mu, 2.5)) + ember;
            float seen = clamp(smoothstep(0.0, 0.45, max(open_.r, max(open_.g, open_.b))) + max(ember.r, ember.g), 0.0, 1.0);
            c = mix(c, mix(dim, q, through*seen), e);                             // its night side is as blue as the sky before it
            shine *= 1.0 - e;
        }
        float dn = dot(d,A);
        if (o4.z > 0.0 && abs(dn) > 1e-4) {
            float t = dot(P,A)/dn;
            vec3 q = d*t - P;
            float u = (length(q)/R - 1.25)/(o4.z - 1.25), w = min(fw/abs(dn)/(o4.z - 1.25), 0.5);
            if (t > 0.0 && u > -w && u < 1.0 + w) {
                float kk = 1.0 - smoothstep(0.010, 0.05, w), f = mix(0.55, noise3(vec3(u*34.0, float(sd), 2.0))*0.6 + noise3(vec3(u*11.0, float(sd), 5.0))*0.5, kk);
                float al = smoothstep(-w, w, u)*(1.0 - smoothstep(1.0-w, 1.0+w, u))*clamp(0.25 + f*0.9, 0.0, 1.0);
                al *= 1.0 - 0.85*kk*smoothstep(0.018, 0.010, abs(u - 0.64));
                al *= 1.0 - e*step(near_, t);
                float side = dot(q,S), miss = length(q - S*side), dark = side < 0.0 ? smoothstep(R*0.96, R*1.04, miss) : 1.0;
                vec3 col = mix(o2.rgb, o1.rgb, 0.35 + 0.65*f)*(W*(0.45 + 0.55*sqrt(abs(dot(S,A))))*mix(0.22, 1.0, dark) + o4.y);
                c = mix(c, mix(dim, col, through*mix(0.6, 1.0, dark)), al);
            }
        }
    }
    return c;
}
