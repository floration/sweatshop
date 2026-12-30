// Clouds of every kind but the flat sheet, fog, rainbow, northern lights, wet and snowed-on ground. Included by common.glsl.
// v.wx[0] kind of clouds, thickness, how much they shade the land, lying snow     v.wx[1] fog, its height, wetness, rain
// v.wx[2] rainbow, aurora, lightning right now, gloom
vec2 drift() { return v.cam.xz + v.walk.xz + vec2(3.0,1.7)*v.cam.w*v.misc.x; }
float heap(vec2 p) { // how high the clouds reach here, 0 to 1 of their thickness
    bool big = v.wx[0].x > 1.5;
    p /= big ? 2.1 : 1.0;
    float a = vnoise(p/150.0,1)*0.58 + vnoise(p/62.0,2)*0.28 + vnoise(p/26.0,3)*0.14, th = mix(0.74, 0.20, v.sky.z);
    float k = clamp((a - th)/(big ? 0.34 : 0.30), 0.0, 1.0);
    return big ? k*k*(3.0-2.0*k) : sqrt(k)*0.95;
}
// Puffs and towers: marched through. The layer lies between lo and hi; far: where something solid is in the way
vec4 heaps(vec3 d, float lo, float hi, float far) {
    float y = v.cam.y, a, b;
    if (abs(d.y) < 1e-4) {
        if (y <= lo || y >= hi) return vec4(0);
        a = 0.0; b = 3000.0;
    } else {
        float t0 = (lo - y)/d.y, t1 = (hi - y)/d.y;
        a = max(min(t0,t1), 0.0); b = max(t0,t1);
    }
    float H = hi - lo, big = v.wx[0].x > 1.5 ? 1.0 : 0.0;
    b = min(min(b, a + H*5.0 + 320.0), min(far, 4200.0));
    if (b <= a) return vec4(0);
    const int N = 40;
    float ds = min((b - a)/float(N), (6.0 + H*0.045)*(1.0 + a/700.0)), t = a + ds*hash(ivec3(floor(d*3000.0))), T = 1.0, s = max(dot(d, v.sun.xyz), 0.0); // short steps near by, or they turn to mush
    vec2 o = drift();
    float white = max(v.pal[6].r, max(v.pal[6].g, v.pal[6].b));
    vec3 lit = mix(v.pal[6].rgb, vec3(white), 0.45*(1.0 - v.wx[2].w)*(1.0 - v.pal[0].w))*1.05, dark = mix(v.pal[5].rgb, lit, 0.10), sum = vec3(0), rim = v.pal[4].rgb*(pow(s, 10.0)*0.30 + pow(s, 80.0)*0.5)*(1.0 - v.wx[2].w);
    for (int i = 0; i < N && T > 0.02; i++, t += ds) {
        vec3 p = vec3(d.x*t, y + d.y*t, d.z*t);
        float h = (p.y - lo)/H, top = heap(p.xz + o);
        if (top <= h || h <= 0.0) continue;
        vec3 q = vec3(p.x + o.x, p.y, p.z + o.y);
        float n = noise3(q/(27.0 + 21.0*big))*0.55 + noise3(q/(11.0 + 5.0*big) + 7.0)*0.30 + noise3(q/4.6 + 3.0)*0.15*smoothstep(900.0, 300.0, t);
        float den = clamp(((top - h)*2.4 - (1.0 - n)*1.75 + 0.42)*(2.2 + big), 0.0, 1.0)*smoothstep(0.0, 0.05, h - 0.05*n); // eaten away from outside, in lumps
        if (den <= 0.0) continue;
        float over = heap(p.xz + o + v.sun.xz*40.0) - h - max(v.sun.y, 0.0)*40.0/H, sun = exp(-2.4*max(over, 0.0));
        vec3 k = mix(dark, lit, clamp(sun*0.60 + h*0.45 + (n - 0.5)*0.55, 0.0, 1.0)) + rim*(1.0 - den)*sun;
        float al = (1.0 - exp(-den*ds*0.075))*exp(-t/1700.0);
        sum += k*al*T;
        T *= 1.0 - al;
    }
    return vec4(sum/max(1.0 - T, 1e-4), 1.0 - T);
}
vec4 thin(vec3 d, float level, float far) { // wisps, ripples and the gray blanket have no height of their own
    if (abs(d.y) < 0.004) return vec4(0);
    float t = (level - v.cam.y)/d.y, s = max(dot(d, v.sun.xyz), 0.0);
    if (t <= 0.0 || t > far) return vec4(0);
    vec2 p = drift() + d.xz*t;
    float am = v.sky.z;
    if (v.wx[0].x > 4.5) {
        float a = vnoise(p/210.0,1)*0.5 + vnoise(p/90.0,2)*0.3 + vnoise(p/34.0,3)*0.14 + vnoise(p/12.0,4)*0.06*smoothstep(900.0, 200.0, t);
        vec3 k = mix(v.pal[5].rgb, v.pal[6].rgb, clamp(smoothstep(0.24, 0.74, a)*0.62 + 0.10, 0.0, 1.0)) + v.pal[4].rgb*pow(s, 14.0)*0.16*(1.0 - v.wx[2].w);
        return vec4(k, smoothstep(1.0 - am*1.25, 1.24 - am*1.25, a)*exp(-t/3200.0));
    }
    vec3 lit = v.pal[6].rgb + v.pal[4].rgb*(pow(s, 8.0)*0.16 + pow(s, 60.0)*0.25);
    if (v.wx[0].x > 3.5) {
        float w = vnoise(p/60.0,3), fine = 1.0 - smoothstep(900.0, 3000.0, t), a = (0.5 + 0.5*sin(p.x/9.0 + p.y/31.0 + 8.0*w))*0.45 + vnoise(p/vec2(12.0,15.0),4)*0.55;
        float where = smoothstep(0.86 - am*0.62, 1.12 - am*0.62, vnoise(p/260.0,1)*0.6 + vnoise(p/95.0,2)*0.4 + 0.12), k = mix(0.45, smoothstep(0.36, 0.68, a), fine);
        return vec4(mix(v.pal[5].rgb, lit, 0.45 + 0.55*k), k*where*0.92*exp(-t/3000.0));
    }
    vec2 q = vec2(dot(p, vec2(0.86,0.51)), dot(p, vec2(-0.51,0.86)));
    q.y += 90.0*vnoise(q/240.0, 5);
    float a = vnoise(q/vec2(360.0,52.0),1)*0.50 + vnoise(q/vec2(150.0,19.0),2)*0.30 + vnoise(q/vec2(70.0,7.0),3)*0.20*smoothstep(2500.0, 600.0, t), e = vnoise(p/350.0,6);
    return vec4(mix(v.pal[5].rgb, lit, 0.85), smoothstep(0.66 - am*0.42, 1.0 - am*0.42, a*0.72 + e*0.36)*0.80*exp(-t/3600.0));
}
vec4 overcast(vec3 d, float far) { // both layers, the nearer one in front
    vec4 r = vec4(0);
    bool tall = v.wx[0].x < 2.5;
    if (v.sky.y > 0.5) r = tall ? heaps(d, v.sky.w, v.sky.w + v.wx[0].y, far) : thin(d, v.sky.w, far);
    if (v.sky.x > 0.5) {
        vec4 k = tall ? heaps(d, v.env.z - v.wx[0].y, v.env.z, far) : thin(d, v.env.z, far);
        float al = r.a + k.a*(1.0 - r.a);
        r = vec4((r.rgb*r.a + k.rgb*k.a*(1.0 - r.a))/max(al, 1e-4), al);
    }
    return r;
}
#ifndef NO_DEEP
float mapped(int k, vec3 p) { // how much of the sun gets past everything else, in one of its maps
    vec3 q = p - v.shC[k].xyz;
    vec2 u = vec2(dot(q, v.shX.xyz), dot(q, v.shY.xyz))/v.shC[k].w*0.5 + 0.5;
    float z = 0.5 + dot(q, v.shL.xyz)/(2.0*v.shD[k]), s = 0.0, w = 0.0;
    vec2 cell = vec2(k&1, k>>1);
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            float a = float((2 - abs(x))*(2 - abs(y)));
            s += a*textureLod(sunMap, vec3((cell + clamp(u + vec2(x,y)*v.lk2.z/2048.0, vec2(0.0008), vec2(0.9992)))*0.5, z), 0.0);
            w += a;
        }
    return s/w;
}
float inMap(int k, vec3 p) { vec3 q = p - v.shC[k].xyz; return max(abs(dot(q, v.shX.xyz)), abs(dot(q, v.shY.xyz)))/v.shC[k].w; }
float sunShadow(vec3 rel) {
    if (v.lk2.y <= 0.0) return 1.0;
    vec3 g = cross(dFdx(rel), dFdy(rel));
    float l = length(g);
    g = l > 1e-20 ? g/l : -normalize(rel);
    if (dot(g, rel) > 0.0) g = -g;
    float lean = 1.0 - clamp(dot(g, v.shL.xyz), 0.0, 1.0);
    for (int k = 0; k < 4; k++) {
        float e = inMap(k, rel);
        if (e > 0.97) continue;
        float T = v.shC[k].w/1024.0;
        float s = mapped(k, rel + g*T*(0.6 + 1.6*lean) + v.shL.xyz*T*0.8), t = smoothstep(0.84, 0.97, e);
        if (t > 0.0) { // over into the next one
            float o = 1.0;
            if (k < 3) {
                T = v.shC[k+1].w/1024.0;
                o = mapped(k + 1, rel + g*T*(0.6 + 1.6*lean) + v.shL.xyz*T*0.8);
            }
            s = mix(s, o, t);
        }
        return mix(1.0, s, v.lk2.y);
    }
    return 1.0;
}
#endif
float clouded(vec3 rel) { // less than 1 in the shadow of a cloud
    if (v.wx[0].z <= 0.0 || v.sky.y < 0.5 || v.sun.y < 0.03) return 1.0;
    float up = v.sky.w - (v.cam.y + rel.y);
    if (up < 0.0) return 1.0;
    vec2 p = drift() + rel.xz + v.sun.xz*min(up/v.sun.y, 1200.0);
    float k = v.wx[0].x < 2.5 ? smoothstep(0.05, 0.55, heap(p)) : smoothstep(0.35, 0.65, vnoise(p/120.0,1)*0.6 + vnoise(p/50.0,2)*0.4)*v.sky.z;
    return 1.0 - v.wx[0].z*k;
}
#ifndef NO_DEEP
float sunlit(vec3 rel) { return clouded(rel)*sunShadow(rel); }
#endif

// ---- fog: thickest at the ground, on whichever side that is
float fogAt(vec3 d, float far) {
    if (v.wx[1].x <= 0.0 || v.surf.x >= 0.0) return 0.0;
    float H = v.wx[1].y, up = -v.env.w, h0 = max((v.cam.y - v.env.y)*up, -H*1.2)/H, s = d.y*up/H, L = min(far, 6000.0);
    float x = s*L, path = abs(x) < 1e-3 ? L : (1.0 - exp(-clamp(x, -9.0, 60.0)))/s;
    vec2 p = v.cam.xz + v.walk.xz + d.xz*min(L, 140.0) + vec2(3.0,1.7)*v.cam.w*(0.4 + v.misc.x*0.6);
    float patchy = 0.55 + 0.9*(vnoise(p/75.0, 41)*0.65 + vnoise(p/27.0, 42)*0.35);
    return 1.0 - exp(-v.wx[1].x*v.wx[1].x*0.034*exp(-h0)*path*patchy);
}
vec3 fogColor(vec3 d) {
    if (v.hdr.x > 0.5) return air(normalize(vec3(d.x, 0.02, d.z)));
    float s = max(0.0, dot(normalize(vec3(d.x, d.y*0.4, d.z)), v.sun.xyz));
    return mix(mix(v.pal[0].rgb, v.pal[2].rgb, 0.12), v.pal[1].rgb, pow(s, 2.5)) + v.pal[1].rgb*pow(s, 16.0)*0.14*(1.0 - v.wx[2].w);
}

// ---- lights in the sky
vec3 rainbow(vec3 d) {
    if (v.wx[2].x <= 0.0 || v.sun.y < -0.03) return vec3(0);
    float a = acos(clamp(-dot(d, v.sun.xyz), -1.0, 1.0))*180.0/PI, sum = 0.0;
    vec3 c = vec3(0);
    for (int two = 0; two < 2; two++) {
        float x = two == 0 ? (a - 39.6)/3.4 : (54.4 - a)/5.0;       // 0 violet, 1 red. The second one is the other way round
        vec3 k = vec3(exp(-pow((x-0.80)/0.17, 2.0)) + 0.35*exp(-pow((x-0.12)/0.10, 2.0)), exp(-pow((x-0.55)/0.17, 2.0)), exp(-pow((x-0.26)/0.15, 2.0)));
        c += k*(two == 0 ? 0.25 : 0.07);
    }
    return (c + 0.035*smoothstep(40.5, 34.0, a))*v.wx[2].x*smoothstep(-0.30, 0.04, d.y);
}
vec3 aurora(vec3 d) {
    if (v.wx[2].y <= 0.0 || d.y < 0.03) return vec3(0);
    float t = v.cam.w*0.035;
    vec3 sum = vec3(0);
    const int N = 20;
    float j = hash(ivec3(floor(d*2500.0)) + 77);
    for (int i = 0; i < N; i++) {
        float h = (float(i) + j)/float(N);
        vec2 p = d.xz/(d.y + 0.05)*(1.0 + 0.75*h);
        float w = vnoise(p*0.55 + vec2(t, 3.0), 51)*3.2 + vnoise(p*1.7 - vec2(t*0.7, 0.0), 52)*0.7, line = abs(fract(p.y*0.30 + w*0.42 + 0.2*sin(t)) - 0.5);
        float ray = 0.45 + 0.9*vnoise(vec2(p.x*5.0 + w*2.0, t*3.0), 53), k = exp(-line*line*260.0)*ray;
        vec3 c = mix(vec3(0.16,1.0,0.48), mix(vec3(0.20,0.55,0.95), vec3(0.72,0.24,0.85), smoothstep(0.45, 1.0, h)), smoothstep(0.10, 0.60, h));
        sum += c*k*smoothstep(0.0, 0.08, h)*pow(1.0 - h, 1.3);
    }
    float day = dot(air(vec3(0,1,0)), vec3(0.30,0.59,0.11));
    return sum/float(N)*3.6*v.wx[2].y*(1.0 - smoothstep(0.15, 0.55, day))*smoothstep(0.03, 0.22, d.y);
}

// ---- the ground
float settled(float up, vec2 p) { // how much of this spot lies under snow
    float s = v.wx[0].w;
    if (s <= 0.0) return 0.0;
    float n = vnoise(p/9.0, 61)*0.6 + vnoise(p/2.3, 62)*0.4;
    float lies = smoothstep(mix(0.96, 0.30, s), mix(1.0, 0.62, s), up)*s; // more of it holds on to steeper places
    return smoothstep(n - 0.16, n + 0.16, lies*1.55 - 0.16);
}
const vec3 SNOW = vec3(0.90,0.93,0.98);
vec3 dropsOn(vec2 p, float px) { // rings where drops fall into water: how the surface leans
    if (v.wx[1].w <= 0.0) return vec3(0);
    vec2 n = vec2(0);
    float keep = 1.0 - smoothstep(0.02, 0.09, px);
    if (keep <= 0.0) return vec3(0);
    for (int k = 0; k < 2; k++) {
        vec2 q = p*(k == 0 ? 1.7 : 2.6) + float(k)*7.3;
        ivec2 id = ivec2(floor(q));
        float h = hash(ivec3(id&1023, 81+k)), t = v.cam.w*1.4 + h, on = step(hash(ivec3(id&1023, 83+k+int(floor(t))%64*2)), 0.25 + 0.75*v.wx[1].w);
        vec2 e = fract(q) - 0.5 - 0.3*(vec2(hash(ivec3(id&1023, 85+k)), hash(ivec3(id&1023, 87+k))) - 0.5);
        float l = length(e), r = fract(t)*0.36;
        n += e/max(l, 1e-3)*sin(clamp((l - r)*46.0, -PI, PI))*(1.0 - fract(t))*on;
    }
    return vec3(n.x, 0.0, n.y)*0.30*keep;
}
// The last step for everything solid: haze, whatever clouds and fog are in between, and the rainbow in front of it
#ifndef NO_DEEP
vec3 throughAir(vec3 c, vec3 V, float d, float hz) {
    if (v.sea.w > 0.5) {
        c = inSea(c, V, d);
        if (v.sea.w > 1.5) return c;
    }
    if (v.cave2.x > 0.5) return inCaveAir(mix(c, air(V)*v.cave.y*0.35, hz), V, d);
    c = mix(c, air(V), hz);
    if (v.surf.x < 0.0 && v.wx[0].x > 0.5 && v.hdr.x < 0.5) {
        float y0 = v.cam.y, y1 = y0 + V.y*d;
        bool up = v.sky.y > 0.5 && max(y0,y1) > v.sky.w, dn = v.sky.x > 0.5 && min(y0,y1) < v.env.z;
        if (up || dn) { vec4 k = overcast(V, d); c = mix(c, k.rgb, k.a); }
    }
    if (v.wx[1].x > 0.0) c = mix(c, fogColor(V), fogAt(V, d));
    if (v.wx[2].x > 0.0) c += rainbow(V)*smoothstep(80.0, 420.0, d)*0.7;
    return c;
}
#endif
