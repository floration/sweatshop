// What the rock of a cave is like from close by: layers, scallops, cracks, flowstone, pebbles, veins, damp and moss, all out of where it is.
// Included by terrain.frag and mesh.frag, after common.glsl. The knobs are those of the Cave roof node.
// v.rock   kind, how rough, how many veins, moss      v.vein  their color, how much they glow
const int RO_LIME = 0, RO_LAVA = 1, RO_CRYSTAL = 2, RO_HEWN = 3, RO_SAND = 4, RO_ICE = 5, RO_DRIP = 6; // the last: what water built, not a kind to choose
struct Stone { vec3 c, n, glow; float wet; };
float g_peb, g_pebId, g_flow, g_crack, g_lay, g_cellId, g_pool; // what stoneH came across on its way

vec3 rnd3At(ivec3 c) { uint h = hashu(uvec3(c)); return vec3(h&1023u, h>>10&1023u, h>>20&1023u)/1023.0; }
vec4 near3(vec3 p) { // the nearest of scattered points: the way from it, and a number of its own
    ivec3 b = ivec3(floor(p - 0.5));
    float best = 9.0;
    vec4 o = vec4(0);
    for (int i = 0; i < 8; i++) {
        ivec3 c = b + ivec3(i&1, i>>1&1, i>>2);
        uint h = hashu(uvec3(c));
        vec3 d = p - (vec3(c) + 0.2 + 0.6*vec3(h&1023u, h>>10&1023u, h>>20&1023u)/1023.0);
        float l = dot(d, d);
        if (l < best) best = l, o = vec4(d, float(h>>7&4095u)/4095.0);
    }
    return o;
}
vec3 near2(vec2 p, int sd) {
    ivec2 b = ivec2(floor(p - 0.5));
    float best = 9.0;
    vec3 o = vec3(0);
    for (int i = 0; i < 4; i++) {
        ivec2 c = b + ivec2(i&1, i>>1);
        uint h = hashu(uvec3(ivec3(c, sd)));
        vec2 d = p - (vec2(c) + 0.2 + 0.6*vec2(h&1023u, h>>10&1023u)/1023.0);
        float l = dot(d, d);
        if (l < best) best = l, o = vec3(d, float(h>>14&4095u)/4095.0);
    }
    return o;
}
float shelf(float s, int sd) { // layer upon layer, each standing out as far as it likes
    float i = floor(s), f = s - i;
    return mix(hash(ivec3(int(i), sd, 1)), hash(ivec3(int(i) + 1, sd, 1)), smoothstep(0.70, 1.0, f));
}
float seam(vec3 p, out vec4 a, out vec4 b) { // the two nearest of them, and how far it is to the border between
    ivec3 o = ivec3(floor(p - 0.5));
    float l1 = 9.0, l2 = 9.0;
    a = b = vec4(1, 0, 0, 0);
    for (int i = 0; i < 8; i++) {
        ivec3 c = o + ivec3(i&1, i>>1&1, i>>2);
        uint h = hashu(uvec3(c));
        vec3 d = p - (vec3(c) + 0.2 + 0.6*vec3(h&1023u, h>>10&1023u, h>>20&1023u)/1023.0);
        float l = dot(d, d);
        vec4 q = vec4(d, float(h>>7&4095u)/4095.0);
        if (l < l1) l2 = l1, b = a, l1 = l, a = q;
        else if (l < l2) l2 = l, b = q;
    }
    return max(-0.5*dot(a.xyz + b.xyz, normalize(a.xyz - b.xyz + 1e-5)), 0.0);
}
vec3 leanOf(float w) { return vec3(w, fract(w*7.3), fract(w*31.7))*2.0 - 1.0; }
float facet(vec3 p, vec3 s, float tilt) { // broken or hewn: every piece is a plane of its own, and runs into the next one at a worn edge
    vec4 a, b;
    float e = seam(p*s, a, b);
    g_cellId = a.w;
    return mix(dot(a.xyz/s, leanOf(a.w)), dot(b.xyz/s, leanOf(b.w)), 0.5 - 0.5*smoothstep(0.0, 0.20, e))*tilt;
}
float crackAt(vec3 p, float w, float few) { // a net of lines with most of its threads missing
    vec4 a, b;
    float e = seam(p, a, b);
    return (1.0 - smoothstep(w*0.35, w, e))*smoothstep(few, few + 0.1, fract((a.w + b.w)*43.7));
}
// How far the surface stands out at p, in meters. side, flat_, over: is it a wall, a floor, a ceiling. mid, fine: how much of the small things can be seen
float stoneH(vec3 p, int kind, float side, float flat_, float over, float mid, float fine) {
    float a = noise3(p/2.9 + 11.0), b = noise3(p/0.83 + 3.0), h = (a - 0.5)*0.80 + (b - 0.5)*0.22*mid;
    g_peb = g_flow = g_crack = g_pool = 0.0;
    g_pebId = g_cellId = 0.5;
    g_lay = (p.y + 1.5*a + 0.30*b);
    if (kind == RO_DRIP) {
        h = (noise3(vec3(p.x*2.2, p.y*0.9, p.z*2.2)) - 0.5)*0.10*mid;
        h += (noise3(vec3(p.x*1.6, p.y*7.0, p.z*1.6)) - 0.5)*0.030*mid;
        return fine > 0.0 ? h + (noise3(p*13.0) - 0.5)*0.012*fine : h;
    }
    if (kind == RO_LIME) {
        float ho = 1.0 - flat_;
        h += shelf(g_lay*1.25, 5)*0.30*side;
        if (mid > 0.0) {
            vec4 k = near3(p*vec3(1.45, 1.9, 1.45));                       // scallops the water left
            h += dot(k.xyz, k.xyz)*0.20*ho*mid*smoothstep(0.75, 0.45, a);
            g_cellId = k.w;
            g_flow = smoothstep(0.52, 0.66, noise3(p/vec3(5.5, 16.0, 5.5) + 40.0))*side;
            h = mix(h, (a - 0.5)*0.8 + 0.55*noise3(vec3(p.x*1.9, p.y*0.16, p.z*1.9)) + 0.10*noise3(vec3(p.x*5.5, p.y*0.5, p.z*5.5)) + 0.05*sin(p.y*7.0 + 5.0*b), g_flow*0.85);
        }
    } else if (kind == RO_LAVA) {
        h += shelf((p.y + 0.5*a)*1.7, 6)*0.20*side;                        // how high the lava stood, time after time
        float w = noise3(p/vec3(3.7, 3.7, 3.7) + 60.0)*9.0 + b*2.2;
        h += (0.5 + 0.5*sin((p.x*0.8 + p.z*0.6)*5.0 + w*2.6))*0.13*flat_*mid*smoothstep(0.35, 0.6, a); // ropes
        h += noise3(vec3(p.x*3.2, p.y*0.5, p.z*3.2))*0.16*side*mid;        // it ran down
    } else if (kind == RO_CRYSTAL) {
        h += facet(p + 0.5*b, vec3(1.0, 0.42, 1.0), 0.55);
        float id = g_cellId;
        if (fine > 0.0) h += facet(p + 7.0, vec3(3.6, 1.7, 3.6), 0.34)*fine;
        g_cellId = id;
    } else if (kind == RO_HEWN) {
        h = h*0.8 + facet(p + 0.6*b, vec3(0.9, 0.6, 0.9), 0.36*(1.0 - 0.7*flat_));
        if (mid > 0.0) {
            float id = g_cellId;
            h += facet(p + 3.0, vec3(4.6, 1.9, 4.6), 0.30)*mid*(1.0 - 0.8*flat_)*smoothstep(0.25, 0.6, a); // where the pick went in
            g_cellId = id;
        }
    } else if (kind == RO_SAND) {
        h += shelf(g_lay*2.4, 7)*0.16*(0.35 + side) + 0.035*sin(g_lay*31.0)*mid;
        vec4 k = near3(p*0.8);
        h -= smoothstep(0.32, 0.10, length(k.xyz))*0.22*step(0.55, k.w);   // holes
    } else {
        h = h*0.6 + (noise3(vec3(p.x*1.1, p.y*0.4, p.z*1.1)) - 0.5)*0.4 + (mid > 0.0 ? dot(near3(p*1.2).xyz, vec3(0.05)) : 0.0);
    }
    if (mid > 0.0) {                       // cracks that wander
        float j = noise3(p*2.7 + 9.0);
        g_crack = crackAt(p/2.4 + vec3(b, j, -b)*0.20 + vec3(j, -b, j)*0.07, (0.014 + 0.022*b) + 0.03*(1.0 - mid), 0.45)*mid*(1.0 - g_flow)*smoothstep(0.32, 0.55, noise3(p/4.3 + 17.0));
        h -= g_crack*0.045;
    }
    if (flat_ > 0.0 && kind != RO_ICE) {   // what lies about on a floor: stones, pebbles, and mud between them
        float lots = noise3(vec3(p.x/3.4, 2.0, p.z/3.4));
        g_pool = smoothstep(0.62, 0.70, noise3(vec3(p.x/4.7, 9.0, p.z/4.7)))*smoothstep(0.25, 0.6, v.cave2.y)*smoothstep(0.96, 0.995, flat_);
        float s = 0.0;
        if (mid > 0.0) {
            vec3 k = near2(p.xz*2.1, 81);
            float r = 0.16 + 0.32*k.z, u = r*r - dot(k.xy, k.xy);
            if (u > 0.0 && fract(k.z*13.0) < 0.15 + lots) s = sqrt(u)*0.36*mid, g_pebId = fract(k.z*57.0);
        }
        if (fine > 0.0) {
            vec3 k = near2(p.xz*7.0, 82);
            float r = 0.20 + 0.28*k.z, u = r*r - dot(k.xy, k.xy);
            if (u > 0.0 && fract(k.z*13.0) < 0.35 + lots && s <= 0.0) s = sqrt(u)*0.13*fine, g_pebId = fract(k.z*57.0);
        }
        g_peb = smoothstep(0.0, 0.03, s)*flat_;
        h = mix(h, h*0.35, flat_) + s*flat_;
        h = mix(h, 0.02, g_pool*0.9*(1.0 - g_peb));
    }
    if (fine > 0.0) h += ((noise3(p*4.6 + 5.0) - 0.5)*0.06 + (noise3(p*13.0) - 0.5)*0.022)*fine*(1.0 - g_pool*0.95);
    return h;
}
// c: the color it is painted, N: which way it looks there. much: 0 leaves everything as it was
Stone stoneAt(vec3 P, vec3 N, vec3 c, float px, int kind, float much) {
    Stone o = Stone(c, N, vec3(0), 0.3);
    vec3 p = P + (v.surf.x < 0.0 ? vec3(mod(v.walk.x, 8192.0), 0.0, mod(v.walk.z, 8192.0)) : vec3(0)); // it stays where it is when the eye starts over
    float ny = N.y*-v.env.w;
    float flat_ = smoothstep(0.62, 0.90, ny), over = smoothstep(0.35, 0.7, -ny), side = 1.0 - smoothstep(0.45, 0.85, abs(ny));
    float mid = 1.0 - smoothstep(0.10, 0.42, px), fine = 1.0 - smoothstep(0.018, 0.075, px), e = clamp(px*1.2, 0.018, 0.30);
    vec3 g = vec3(stoneH(p + vec3(e,0,0), kind, side, flat_, over, mid, fine), stoneH(p + vec3(0,e,0), kind, side, flat_, over, mid, fine), stoneH(p + vec3(0,0,e), kind, side, flat_, over, mid, fine));
    float h = stoneH(p, kind, side, flat_, over, mid, fine);
    g = (g - h)/e;
    g -= N*dot(g, N);
    float l = length(g);
    g *= 1.0/(1.0 + 0.45*l);               // nothing leans so far that it looks away
    o.n = normalize(N - g*much*1.15*(1.0 - smoothstep(0.5, 1.6, px)*0.7));
    // ---- color
    float a = noise3(p/6.3), b = noise3(p/1.3 + 5.0), damp = v.cave2.y;
    vec3 k = c*(0.72 + 0.34*a + 0.24*b);
    float deep_ = clamp(h*1.5 + 0.55, 0.0, 1.0);
    k *= mix(0.66, 1.12, deep_);           // light does not get into the hollows
    if (kind == RO_DRIP) {
        float ring = noise3(vec3(p.x*0.7, p.y*5.5, p.z*0.7));
        k = c*(0.70 + 0.30*b + 0.30*ring)*mix(0.80, 1.10, clamp(h*9.0 + 0.5, 0.0, 1.0));
        k = mix(k, k*vec3(1.10, 0.92, 0.74), smoothstep(0.50, 0.75, a)*0.6);
        o.wet = 0.7 + 0.6*damp;
    } else if (kind == RO_LIME || kind == RO_SAND) {
        float s = g_lay*(kind == RO_SAND ? 2.4 : 1.25), q = shelf(s, 9), th = shelf(s*3.7, 10);
        vec3 band = mix(vec3(0.74, 0.70, 0.68), vec3(1.26, 1.18, 1.04), q)*(0.90 + 0.20*th);
        if (kind == RO_SAND) band *= mix(vec3(1), mix(vec3(1.18, 0.86, 0.66), vec3(0.96, 1.0, 1.02), th), 0.8);
        k *= mix(vec3(1), band, (0.30 + 0.70*side)*(1.0 - 0.8*flat_));
        float ribs = noise3(vec3(p.x*1.9, p.y*0.16, p.z*1.9));
        vec3 cream = mix(c, vec3(0.86, 0.78, 0.64)*(0.45 + 0.75*dot(c, vec3(0.33))*1.6), 0.55)*(0.62 + 0.85*ribs);
        cream *= mix(vec3(1), vec3(1.12, 0.84, 0.60), smoothstep(0.45, 0.8, noise3(vec3(p.x*2.7, p.y*0.10, p.z*2.7) + 20.0))*0.75);
        k = mix(k, cream, g_flow*0.9);
        o.wet = 0.25 + damp*(0.3 + 1.1*g_flow);
    } else if (kind == RO_LAVA) {
        k *= mix(vec3(1.08, 0.98, 0.94), vec3(0.78, 0.80, 0.86), smoothstep(0.4, 0.7, noise3(p/3.1 + 90.0)));
        k = mix(k, k*vec3(1.9, 1.05, 0.72), smoothstep(0.60, 0.78, noise3(p/2.3 + 45.0))*0.6);                     // rust
        o.wet = 0.5;                       // it glazed over as it cooled
    } else if (kind == RO_CRYSTAL) {
        k *= 0.86 + 0.30*g_cellId;
        k = mix(k, k*vec3(1.10, 0.86, 1.22), fract(g_cellId*5.0)*0.6);
        o.wet = 0.8;
    } else if (kind == RO_HEWN) {
        k *= 0.88 + 0.20*g_cellId*(1.0 - flat_) + 0.10*flat_;
        o.wet = 0.2 + 0.7*damp;
    } else {
        k = mix(k, vec3(0.90, 0.97, 1.0)*(0.5 + 0.6*b), smoothstep(0.55, 0.8, a)*0.5);
        o.wet = 1.4;
    }
    k *= 1.0 - 0.55*g_crack;
    if (kind != RO_DRIP) {
        float run = smoothstep(0.54, 0.74, noise3(vec3(p.x*1.3, p.y*0.09, p.z*1.3) + 60.0))*side*(0.15 + damp);          // streaks where water runs down
        k *= 1.0 - 0.42*run;
        o.wet += run*0.9;
        k = mix(k, c*mix(vec3(0.62, 0.60, 0.60), vec3(1.42, 1.34, 1.22), g_pebId)*(0.82 + 0.3*b), g_peb*0.85);            // every stone its own color
        k *= 1.0 - 0.52*g_pool*(1.0 - g_peb);
        o.wet += 2.6*g_pool*(1.0 - g_peb);
    }
    // ---- veins
    if (v.rock.z > 0.0 && kind != RO_DRIP && kind != RO_ICE) {
        float j = noise3(p*1.9 + 60.0), j2 = noise3(p*4.3 + 80.0);
        vec3 q = p + vec3(b, j, b - j)*0.55 + vec3(j2, -j2, j2)*0.12;
        float w = (0.016 + 0.045*v.rock.z)*(0.35 + 1.3*b), where = smoothstep(0.72 - 0.42*v.rock.z, 0.86 - 0.42*v.rock.z, noise3(p/7.7 + 130.0)), aa = clamp(px*0.4, 0.0, 0.10);
        float vn = max(crackAt(q/3.4 + 21.0, w + aa, 0.30), 0.75*crackAt(q/1.3 + 25.0, w*1.2 + aa*2.0, 0.55))*where*(1.0 - g_peb)*(1.0 - 0.9*g_flow)*(1.0 - 0.6*flat_);
        float spark = fine > 0.0 ? mix(1.0, 0.55 + 0.9*noise3(p*17.0), fine) : 1.0;
        k = mix(k, v.vein.rgb*(0.55 + 0.6*b)*spark, vn*0.92);
        float beat = 0.75 + 0.25*sin(v.cam.w*0.9 + a*20.0);
        o.glow += v.vein.rgb*vn*v.vein.w*spark*beat;
        o.wet += vn*1.2;
    }
    if (kind == RO_CRYSTAL && fine > 0.0) { // grains that catch the light, each from one side only
        vec3 d = normalize(rnd3At(ivec3(floor(p*9.0))) - 0.5);
        o.glow += v.vein.rgb*pow(max(dot(d, normalize(v.cam.xyz - P)), 0.0), 40.0)*0.5*fine*(0.25 + v.cave.z);
    }
    // ---- what grows on it
    if (v.rock.w > 0.0 && kind != RO_ICE) {
        float t = noise3(p/2.7 + 170.0)*0.62 + noise3(p*1.9 + 180.0)*0.26 + (fine > 0.0 ? mix(0.5, noise3(p*7.0), fine) : 0.5)*0.12;
        float m = smoothstep(0.70 - 0.42*v.rock.w, 0.78 - 0.42*v.rock.w, t + 0.12*ny)*(1.0 - 0.8*over)*(1.0 - g_pool);
        vec3 green = mix(vec3(0.15, 0.19, 0.08), vec3(0.33, 0.36, 0.17), noise3(p*1.3 + 9.0))*(0.70 + 0.6*(fine > 0.0 ? mix(0.5, noise3(p*21.0), fine) : 0.5));
        k = mix(k, green, m*0.85);
        float li = smoothstep(0.66, 0.70, noise3(p*1.05 + 300.0))*step(0.5, noise3(p*5.0 + 310.0))*(1.0 - m)*mid*v.rock.w; // and lichen
        k = mix(k, mix(vec3(0.72, 0.74, 0.60), vec3(0.78, 0.52, 0.22), step(0.55, a)), li*0.7);
        o.wet *= 1.0 - 0.8*m;
    }
    o.c = mix(c, k, clamp(much*1.6, 0.0, 1.0));
    return o;
}
