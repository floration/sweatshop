// Paintings on rock: not things in front of it but color in it, worked out where the rock is. Included after rock.glsl; src/scene.h says where they are.
// v.mark[0].x: how many. Then four for each: middle and size, which way is right, which way is up, red, black, a number of its own, how many hands
vec3 un24(float f) { uint u = uint(f + 0.5); return vec3(u >> 16, u >> 8 & 255u, u & 255u)/255.0; }
float limb(vec2 p, vec2 a, vec2 b, float ra, float rb) {
    vec2 d = b - a;
    float t = clamp(dot(p - a, d)/dot(d, d), 0.0, 1.0);
    return length(p - a - d*t) - mix(ra, rb, t);
}
float melt(float a, float b, float k) { float h = max(k - abs(a - b), 0.0)/k; return min(a, b) - h*h*k*0.25; }
float handAt(vec2 p, vec3 own) { // 1 long from the wrist to the tip of the middle finger. Its thumb is on the right
    vec2 c = abs(p - vec2(0.0, -0.21)) - vec2(0.105, 0.095);
    float d = length(max(c, 0.0)) + min(max(c.x, c.y), 0.0) - 0.095;
    for (int i = 0; i < 4; i++) {
        float x = float(i) - 1.5, L = i == 0 ? 0.31 : i == 1 ? 0.44 : i == 2 ? 0.48 : 0.41;
        vec2 a = vec2(x*0.115, -0.09), b = vec2(x*(0.165 + 0.05*own.x) + 0.03*sin(own.y*9.0 + float(i)*2.0), a.y + L*(0.95 + 0.10*own.z));
        d = melt(d, limb(p, a, b, 0.052, 0.040), 0.035);
    }
    return melt(d, limb(p, vec2(0.11, -0.24), vec2(0.36 + 0.05*own.y, -0.01 + 0.08*own.z), 0.070, 0.045), 0.05);
}
const vec2 BEAST[25] = vec2[](vec2(-0.50,0.10), vec2(-0.47,0.19), vec2(-0.32,0.22), vec2(-0.12,0.21), vec2(0.05,0.33), vec2(0.17,0.36), vec2(0.29,0.31), vec2(0.38,0.24), vec2(0.46,0.13), vec2(0.50,0.00),
    vec2(0.45,-0.05), vec2(0.38,-0.11), vec2(0.29,-0.09), vec2(0.25,-0.20), vec2(0.265,-0.36), vec2(0.215,-0.36), vec2(0.18,-0.20), vec2(0.10,-0.12), vec2(-0.12,-0.07), vec2(-0.25,-0.07),
    vec2(-0.29,-0.20), vec2(-0.26,-0.36), vec2(-0.31,-0.36), vec2(-0.38,-0.19), vec2(-0.45,-0.03));
float beastAt(vec2 p) { // an aurochs, looking to the right
    float d = 9.0, s = 1.0;
    for (int i = 0, j = 24; i < 25; j = i, i++) {
        vec2 a = BEAST[i], e = BEAST[j] - a, w = p - a, q = w - e*clamp(dot(w, e)/dot(e, e), 0.0, 1.0);
        d = min(d, dot(q, q));
        bvec3 c = bvec3(p.y >= a.y, p.y < BEAST[j].y, e.x*w.y > e.y*w.x);
        if (all(c) || !any(c)) s = -s;
    }
    return s*sqrt(d) - 0.012;
}
vec3 stain(vec3 c, vec3 base, vec3 pig, float a) { // the rock keeps its light and dark under it
    float k = clamp(dot(c, vec3(0.34))/max(dot(base, vec3(0.34)), 0.03), 0.35, 1.5);
    pig = mix(pig, vec3(dot(pig, vec3(0.34))), 0.18);
    return mix(c, (styled() ? dyed(pig) : pig)*(0.16 + 0.62*k), a*0.92);
}
// c: what the rock looks like there, base: its color without grain, crack: how deep in a crack it is
vec3 painted(vec3 c, vec3 base, vec3 P, vec3 N, float px, float crack) {
    for (int i = 0; i < int(v.mark[0].x + 0.5); i++) {
        vec4 at = v.mark[i*4 + 1], X = v.mark[i*4 + 2], Y = v.mark[i*4 + 3], K = v.mark[i*4 + 4];
        vec3 r = P - at.xyz, Z = cross(X.xyz, Y.xyz);
        vec2 q = vec2(dot(r, X.xyz), dot(r, Y.xyz))/at.w;
        if (max(abs(q.x), abs(q.y)) > 0.62) continue;
        float n1 = noise3(P*4.3), n2 = noise3(P*21.0 + 7.0), near_ = 1.0 - smoothstep(0.01, 0.05, px), aa = max(px/at.w, 0.0015);
        float hold = (1.0 - smoothstep(0.35, 0.60, abs(dot(r, Z))/at.w))*smoothstep(0.10, 0.40, dot(N, Z))*(1.0 - 0.75*crack);
        hold *= (0.50 + 0.50*smoothstep(0.30, 0.58, n1))*mix(0.86, smoothstep(0.16, 0.50, n2), near_*0.8)*0.94; // time took some of it
        if (hold <= 0.01) continue;
        q += (vec2(noise3(P*6.0 + 3.0), noise3(P*6.0 + 30.0)) - 0.5)*0.012;
        vec3 red = un24(K.x), black = un24(K.y), ochre = mix(red, vec3(0.80, 0.50, 0.16), 0.65);
        int sd = int(K.z);
        bool beast = fract(K.z*0.381) < 0.5;
        if (beast) {
            vec2 p = (q - vec2(0.0, 0.10))/0.80;
            if (fract(K.z*0.713) < 0.5) p.x = -p.x;
            float ab = aa/0.80, d = beastAt(p), w = 0.001 + 0.022*smoothstep(0.25, 0.75, noise3(P*3.1 + 60.0));
            float fill = smoothstep(ab, -0.03 - ab, d)*(0.30 + 0.70*smoothstep(-0.16, 0.22, p.y + 0.25*(n1 - 0.5)));
            c = stain(c, base, fract(K.z*0.217) < 0.5 ? ochre : red, fill*hold*0.85);
            float line = min(abs(d) - w, limb(p, vec2(0.14,-0.12), vec2(0.12,-0.33), 0.022, 0.012));
            line = min(line, limb(p, vec2(-0.37,-0.10), vec2(-0.42,-0.32), 0.022, 0.012));
            line = min(line, min(limb(p, vec2(0.37,0.26), vec2(0.47,0.33), 0.013, 0.010), limb(p, vec2(0.47,0.33), vec2(0.45,0.42), 0.010, 0.003)));
            line = min(line, min(limb(p, vec2(-0.50,0.12), vec2(-0.57,-0.10), 0.008, 0.013), length(p - vec2(0.385,0.15)) - 0.011));
            c = stain(c, base, black, (1.0 - smoothstep(-ab, ab + 0.004, line))*hold);
        } else {
            vec2 p = q - vec2(0.34, 0.20);               // a spiral, and a row of dots a finger made
            float l = length(p), turn = abs(fract(l/0.028 - atan(p.y, p.x)/(2.0*PI)) - 0.5)*0.028;
            c = stain(c, base, black, (1.0 - smoothstep(0.0055 - aa, 0.0055 + aa, turn))*(1.0 - smoothstep(0.082, 0.088, l))*hold);
            float k = floor((q.x + 0.42)/0.052), on = step(0.0, k)*step(k, 9.0);
            l = length(q - vec2(-0.394 + k*0.052, 0.345 + 0.018*sin(k*0.9 + K.z)));
            c = stain(c, base, red, (1.0 - smoothstep(0.013 - aa, 0.013 + aa, l))*on*hold);
        }
        int many = min(int(K.w), beast ? 5 : 9);
        for (int h = 0; h < many; h++) {
            vec3 a = rnd3At(ivec3(sd, h, 7)), b = rnd3At(ivec3(sd, h, 8));
            vec2 m = beast ? vec2(-0.36 + 0.18*float(h), -0.30) : vec2(-0.34 + 0.21*float(h%4), -0.27 + 0.21*float(h/4));
            float L = 0.155*(0.80 + 0.35*a.z), t = (b.x - 0.5)*0.9, ah = aa/L;
            vec2 p = q - m - (a.xy - 0.5)*0.055;
            if (dot(p, p) > L*L*1.3) continue;
            p = vec2(p.x*cos(t) - p.y*sin(t), p.x*sin(t) + p.y*cos(t))/L;
            if (b.y < 0.4) p.x = -p.x;
            float d = handAt(p, a);
            vec3 pig = b.z < 0.25 ? black : b.z < 0.45 ? ochre : red;
            if (fract(b.z*7.0) < 0.42)                   // held to the wall and blown around: the rock shows where the hand was
                c = stain(c, base, pig, smoothstep(-0.012 - ah, 0.012 + ah, d)*(1.0 - smoothstep(0.03, 0.44, d + 0.34*(n1 - 0.5) + 0.22*(n2 - 0.5)*near_))*hold);
            else                                         // dipped in paint and pressed on: thin where the palm is hollow
                c = stain(c, base, pig, (1.0 - smoothstep(-0.012 - ah, 0.012 + ah, d))*mix(1.0, 0.45 + 0.55*smoothstep(0.02, 0.13, length(p - vec2(0.01, -0.20))), near_)*hold);
        }
    }
    return c;
}
