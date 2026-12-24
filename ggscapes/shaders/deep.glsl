// Under a roof and under water. Included by common.glsl; src/deep.h fills in what it reads.
// v.cave   0 no such thing / 1 the same tile everywhere / 2 a table of tiles, the least light there is, your lamp, dust
// v.cave2  1 the eye is under a roof, damp, how much daylight gets to the eye, the bottom of a sea that is cut out
// v.sea    level, how far one sees, how deep daylight goes, 0 none / 1 clear water / 2 and the eye is in it
// v.seaCol its color and how bright the sky over it is      v.seaCut what is cut out of it: middle, half, 0 nothing 1 square 2 round
layout(std430,set=0,binding=4) readonly buffer Cave { uint K[]; }; // three for each corner: height of the roof, light from things that glow, hole and daylight
struct Spot { float h; vec3 light; float hole, open; };
vec3 g_sunC = vec3(1);     // what is left of the sunlight
float g_open = 1.0;        // and of the light from everywhere
vec3 g_glow = vec3(0);     // light from close by
vec3 g_shine = vec3(0);    // and what a wet wall throws back of it
float g_wet = 1.0;         // how wet that wall is
vec3 g_face = vec3(0);     // which way it looks without its bumps, if it has any
float g_deep = 0.0;        // meters under water
float g_out = 1.0;         // rain and snow get here
bool g_rock = false;       // inside the rock: only seen when the roof is off
float g_slack = 0.6;       // so far above the roof it begins

int slotOf(ivec2 t) {
    if (v.cave.x < 1.5) return int(v.slots[0].x);
    if (max(abs(t.x), abs(t.y)) > 2) return -1;
    int i = (t.y + 2)*5 + t.x + 2;
    return int(v.slots[i >> 2][i & 3]);
}
uint cellOf(vec2 p, out vec2 f) { // 0xffffffff: nothing there
    ivec2 t = ivec2(floor(p/512.0));
    int s = slotOf(t);
    if (s < 0) return 0xffffffffu;
    vec2 q = clamp((p - vec2(t)*512.0)*0.5, vec2(0), vec2(255.999));
    ivec2 c = ivec2(q);
    f = q - vec2(c);
    return (uint(s)*66049u + uint(c.y*257 + c.x))*3u;
}
vec3 lightOf(uint b) { vec4 q = unpackUnorm4x8(K[b + 1u]); return q.rgb*q.a*8.0; }
Spot spotAt(vec2 p) {
    vec2 f;
    uint b = cellOf(p, f);
    if (b == 0xffffffffu) return Spot(1e5, vec3(0), 1.0, 1.0);
    uint e = b + 3u, g = b + 771u, h = g + 3u;
    vec4 w = vec4((1.0-f.x)*(1.0-f.y), f.x*(1.0-f.y), (1.0-f.x)*f.y, f.x*f.y);
    vec2 m = unpackUnorm2x16(K[b+2u])*w.x + unpackUnorm2x16(K[e+2u])*w.y + unpackUnorm2x16(K[g+2u])*w.z + unpackUnorm2x16(K[h+2u])*w.w;
    float y = uintBitsToFloat(K[b])*w.x + uintBitsToFloat(K[e])*w.y + uintBitsToFloat(K[g])*w.z + uintBitsToFloat(K[h])*w.w;
    return Spot(y, lightOf(b)*w.x + lightOf(e)*w.y + lightOf(g)*w.z + lightOf(h)*w.w, m.x, m.y);
}
float holeAt(vec2 p) {
    vec2 f;
    uint b = cellOf(p, f);
    if (b == 0xffffffffu) return 1.0;
    return mix(mix(unpackUnorm2x16(K[b+2u]).x, unpackUnorm2x16(K[b+5u]).x, f.x), mix(unpackUnorm2x16(K[b+773u]).x, unpackUnorm2x16(K[b+776u]).x, f.x), f.y);
}
float roofAt(vec2 p) { vec2 f; uint b = cellOf(p, f); return b == 0xffffffffu ? 1e5 : uintBitsToFloat(K[b]); }
float through(vec3 p) { // does the sun get to this place, by one of the holes?
    if (v.surf.x >= 0.0) return smoothstep(0.35, 0.65, holeAt(p.xz));
    float sy = max(v.sun.y, 0.05), h = roofAt(p.xz);
    if (h > 9e4) return 1.0;
    vec2 q = p.xz + v.sun.xz*max(h - p.y, 0.0)/sy;
    float h2 = roofAt(q);
    if (h2 > 9e4) h2 = h;
    q = p.xz + v.sun.xz*max(h2 - p.y, 0.0)/sy;
    return smoothstep(0.35, 0.60, holeAt(q))*smoothstep(0.12, 0.30, v.sun.y);
}

// ---- water
vec3 deepLight(float depth) { return exp(-max(depth, 0.0)/v.sea.z*vec3(2.8, 1.55, 1.2)); } // red goes first
float ripple(vec2 p) { // the bright net on the bottom
    float t = v.cam.w*0.45 + 23.0;
    vec2 q = mod(p*0.72, 2.0*PI) - 250.0, i = q;
    float c = 1.0;
    for (int n = 0; n < 4; n++) {
        float a = t*(1.0 - 3.5/float(n + 1));
        i = q + vec2(cos(a - i.x) + sin(a + i.y), sin(a - i.y) + cos(a + i.x));
        c += 1.0/length(vec2(q.x/(sin(i.x + a)/0.005), q.y/(cos(i.y + a)/0.005)));
    }
    c = 1.17 - pow(c/4.0, 1.4);
    return clamp(pow(abs(c), 8.0), 0.0, 1.6);
}
bool inCut(vec2 p) {
    if (v.seaCut.w < 0.5) return true;
    vec2 e = abs(p - v.seaCut.xy);
    return v.seaCut.w > 1.5 ? dot(e, e) <= v.seaCut.z*v.seaCut.z : max(e.x, e.y) <= v.seaCut.z;
}
void headLamp(vec3 rel, vec3 N, vec3 V) { // the light you carry
    float d2 = dot(rel, rel), cone = smoothstep(0.55, 0.95, dot(V, v.fwd.xyz)), at = v.cave.z*(0.25 + 0.75*cone)/(1.0 + d2/420.0);
    vec3 L = normalize(-V + v.right.xyz*0.42 + v.up.xyz*0.50); // held up and to one side, or nothing would throw a shadow
    float k = max(dot(N, L), 0.0);
    g_glow += vec3(1.0, 0.90, 0.74)*1.6*at*(0.14 + 0.98*k);
    g_shine += vec3(1.0, 0.94, 0.84)*at*pow(max(dot(N, normalize(L - V)), 0.0), 36.0)*v.cave2.y*0.55*g_wet;
}
float indoors(vec2 p) { // how much of the sky is mirrored here
    if (v.cave.x < 0.5) return 1.0;
    Spot s = spotAt(p);
    return s.h > 9e4 ? 1.0 : mix(v.cave.y*0.3, 1.0, s.open);
}
void wetOrDark(vec3 p, vec3 rel, vec3 N, vec3 V) { // before daylight(): p where it is before the land was bent, N likewise
    if (v.sea.w > 0.5 && p.y < v.sea.x && inCut(p.xz)) {
        float dep = v.sea.x - p.y;
        vec3 l = deepLight(dep);
        g_sunC = l;
        g_open = dot(l, vec3(0.15, 0.45, 0.40))*(1.0 + 0.9*smoothstep(0.0, 3.0, dep)); // water throws light everywhere, nothing in it has a dark side
        if (v.sun.y > 0.05 && l.g > 0.02) {
            float near_ = 1.0 - smoothstep(0.03, 0.30, length(rel)*v.misc.y);
            float k = near_*smoothstep(0.0, 0.7, dep)*exp(-dep/28.0);
            vec2 q = p.xz + v.walk.xz*step(v.surf.x, -0.5) + v.sun.xz*dep/max(v.sun.y, 0.25);
            g_sunC *= mix(0.92, 0.50 + 1.9*ripple(q), k);
        }
        g_deep = dep;
        g_out = 0.0;
    }
    if (v.cave.x < 0.5) {
        if (v.cave.z > 0.0 && v.sea.w > 1.5) headLamp(rel, N, V);
        return;
    }
    Spot s = spotAt(p.xz + (dot(g_face, g_face) > 0.5 ? g_face.xz : N.xz)*2.6), s0 = spotAt(p.xz);
    if (s0.h < 9e4 && p.y > s0.h + g_slack && s0.hole < 0.3) g_rock = true;
    if (s.h < min(s0.h, p.y + 0.8)) s = s0;           // that was into the wall
    g_glow = s.light*(0.72 + 0.28*abs(N.y));
    float lum = dot(s.light, vec3(0.34));
    if (lum > 0.012) {                                // where does it come from? Where it gets brighter
        vec2 g = vec2(dot(spotAt(p.xz + vec2(2.5, 0.0)).light, vec3(0.34)), dot(spotAt(p.xz + vec2(0.0, 2.5)).light, vec3(0.34))) - dot(s0.light, vec3(0.34));
        float sure = clamp(length(g)*5.0/(lum + 0.05), 0.0, 1.0), k = dot(N, normalize(vec3(g.x, 0.30*length(g) + 1e-4, g.y)));
        g_glow *= mix(1.0, 0.52 + 0.85*max(k, 0.0) + 0.12*k, sure);
        g_shine += s.light*pow(max(k, 0.0), 14.0)*sure*0.16*v.cave2.y*g_wet;
    }
    if (s.h < 9e4) {
        g_open *= mix(v.cave.y, 1.0, s.open);
        g_sun *= through(p);
        g_out *= smoothstep(0.3, 0.7, s.hole);
    }
    if (v.cave.z > 0.0 && (v.cave2.x > 0.5 || v.sea.w > 1.5)) headLamp(rel, N, V);
}
float seaPath(vec3 V, float far, out float from) { // how much of the way there leads through water
    from = 0.0;
    if (v.sea.w < 0.5 || v.surf.x >= 0.0) return 0.0;
    float a = 0.0, b = far, y = v.cam.y - v.sea.x;
    if (abs(V.y) < 1e-5) { if (y > 0.0) return 0.0; }
    else {
        float t = -y/V.y;
        if (V.y < 0.0) a = max(a, t); else b = min(b, t);
        if (y > 0.0 && V.y > 0.0) return 0.0;
    }
    if (v.seaCut.w > 0.5) {                        // a piece of the sea has a bottom
        float t = (v.cave2.w - v.cam.y)/(abs(V.y) < 1e-5 ? 1e-5 : V.y);
        if (V.y < 0.0) b = min(b, t); else a = max(a, t);
    }
    if (v.seaCut.w > 1.5) {
        vec2 o = v.cam.xz - v.seaCut.xy;
        float A = max(dot(V.xz, V.xz), 1e-6), B = dot(o, V.xz), C = dot(o, o) - v.seaCut.z*v.seaCut.z, D = B*B - A*C;
        if (D <= 0.0) return 0.0;
        D = sqrt(D);
        a = max(a, (-B - D)/A);
        b = min(b, (-B + D)/A);
    } else if (v.seaCut.w > 0.5) {
        vec2 iv = 1.0/(V.xz + step(abs(V.xz), vec2(1e-6))*1e-6), t0 = (v.seaCut.xy - v.seaCut.z - v.cam.xz)*iv, t1 = (v.seaCut.xy + v.seaCut.z - v.cam.xz)*iv;
        a = max(a, max(min(t0.x, t1.x), min(t0.y, t1.y)));
        b = min(b, min(max(t0.x, t1.x), max(t0.y, t1.y)));
    }
    from = a;
    return max(b - a, 0.0);
}
float jitter() { return fract(52.9829189*fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))); }
vec3 seaAt(vec3 V, float from, float path) { // what color the water itself has, that way
    vec3 p = v.cam.xyz + V*(from + min(path, v.sea.y*0.55));
    vec3 l = deepLight(v.sea.x - p.y);
    vec3 c = v.seaCol.rgb*v.seaCol.w*l*1.25;
    if (v.cave.x > 0.5) {
        Spot s = spotAt(p.xz);
        if (s.h < 9e4) c *= mix(v.cave.y, 1.0, s.open);
        vec3 near_ = vec3(0);
        for (int i = 0; i < 4; i++) near_ += min(spotAt(v.cam.xz + V.xz*(from + min(path, v.sea.y)*(float(i) + jitter())*0.25)).light, vec3(2.0))*0.25;
        c += (v.seaCol.rgb*0.6 + 0.10)*near_*0.20;
    }
    c += v.pal[7].rgb*l*l*pow(max(dot(V, v.sun.xyz), 0.0), 6.0)*0.22*g_sun;
    return c;
}
vec3 inSea(vec3 c, vec3 V, float far) {
    if (v.surf.x >= 0.0) {                         // on a rolled-up land only by how deep it is there
        if (g_deep <= 0.0) return c;
        return mix(v.seaCol.rgb*v.seaCol.w, c, exp(-g_deep*2.2/v.sea.y));
    }
    float from, path = seaPath(V, far, from);
    if (path <= 0.0) return c;
    vec3 body = seaAt(V, from, path);
    c *= exp(-path/v.sea.y*vec3(0.95, 0.40, 0.30));
    c = mix(body, c, exp(-pow(path*1.3/v.sea.y, 1.4))); // addTile() in src/scene.h leaves out what is gone by then
    if (v.sea.w > 1.5 && v.sun.y > 0.08) {         // rays of light that move with the waves
        float s = 0.0, L = min(path, v.sea.y*1.1), ds = L/10.0;
        for (int i = 0; i < 10; i++) {
            vec3 p = v.cam.xyz + V*(ds*(float(i) + jitter()));
            float dep = v.sea.x - p.y;
            vec2 q = p.xz + v.walk.xz + v.sun.xz*dep/max(v.sun.y, 0.25);
            float n = vnoise(q*0.55 + v.cam.w*vec2(0.30, 0.21), 91)*vnoise(q*0.23 - v.cam.w*vec2(0.11, 0.17), 92);
            float on = smoothstep(0.30, 0.62, n)*deepLight(dep*1.3).g;
            if (v.cave.x > 0.5) on *= through(p);
            s += on;
        }
        c += v.pal[7].rgb*(v.seaCol.rgb*0.7 + 0.25)*s*ds/v.sea.y*0.55*(0.35 + 0.65*pow(max(dot(V, v.sun.xyz), 0.0), 2.0));
    }
    return c;
}

// ---- the air in a cave: dust in the light
vec3 inCaveAir(vec3 c, vec3 V, float far) {
    if (v.cave.x < 0.5 || v.cave2.x < 0.5 || v.cave.w <= 0.0 || v.surf.x >= 0.0) return c;
    float L = min(far, 130.0), ds = L/14.0;
    vec3 sum = vec3(0);
    for (int i = 0; i < 14; i++) {
        vec3 p = v.cam.xyz + V*(ds*(float(i) + jitter()));
        vec2 f;
        uint b = cellOf(p.xz, f);
        if (b == 0xffffffffu) continue;
        sum += lightOf(b)*0.16 + v.pal[7].rgb*through(p)*1.1*(0.6 + 0.8*pow(max(dot(V, v.sun.xyz), 0.0), 3.0));
    }
    return c*exp(-L*v.cave.w*0.0035) + sum*ds*v.cave.w*0.011;
}
