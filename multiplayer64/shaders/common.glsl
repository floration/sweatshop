const int HN = 256;
layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    vec4 cam;           // xyz eye, w time
    vec4 right, up, fwd;// w: tan(half fov x), tan(half fov y), thermal?1:0
    vec4 fog;           // x: fog distance, y: eye-glow reach, z: pixel angle, w: grass radius
    vec4 lp[8];         // light pos relative to eye, w radius
    vec4 lc[8];
    vec4 env;           // x: map (0 hills, 1 frost/snow, 2 the potark cube), y: lightning lighting up the fog, z: slope tilt, w: vertex jitter (pixels)
    vec4 ex;            // x: fog start (m), y: the map's size (512, or 256 for murk and skiibal), zw: target size in pixels
} v;
#define WORLD (v.ex.y)
#define CELL (v.ex.y / 256.0)
layout(std430,set=0,binding=1) readonly buffer Heights { float H[]; };
bool thermal() { return v.fwd.w > 0.5; }
bool hell() { return v.env.x > 3.5 && v.env.x < 4.5; }    // 4: spires - a lava floor, orange-red fog
bool desert() { return v.env.x > 4.5 && v.env.x < 5.5; }   // 5: freight - sand and ballast sliding past the train, dusty orange haze
const float TRAIN_SPEED = 22.0, TRAIN_X = 256.0;           // must match game.h
bool lot() { return v.env.x > 5.5 && v.env.x < 6.5; }      // 6: poplot - an endless parking lot under a pale grey overcast
bool tox() { return v.env.x > 6.5 && v.env.x < 7.5; }      // 7: punchbowl - an island in a glowing acid pool (surface at y = 0), deep purple fog, deep blue sky
bool room() { return v.env.x > 7.5 && v.env.x < 8.5; }     // 8: panoptik - a huge white room, white fog (v.lc[0].w: its sudden death, 0..1)
vec3 roomTint() { return mix(vec3(1.0), vec3(1.0, 0.80, 0.79), v.lc[0].w * (0.45 + 0.35*sin(v.cam.w*5.0))); }   // sudden death: the light throbs red
bool night() { return v.env.x > 2.5 && v.env.x < 3.5; }   // 3: the title screen's snowfield under black fog
bool frost() { return (v.env.x > 0.5 && v.env.x < 1.5) || night(); }
bool cube() { return v.env.x > 1.5 && v.env.x < 2.5; }

// The ski run is stored flattened (heights wrap); the picture tilts it back down the hill around the eye.
vec3 shear(vec3 r) { r.y -= v.env.z * r.z; return r; }
// Clip position, with the PSX vertex snap (settings > visuals > vertex jitter).
vec4 proj(vec3 rel) {
    vec4 p = v.vp * vec4(rel, 1);
    if (v.env.w > 0.0 && p.w > 0.0) { vec2 g = v.ex.zw * 0.5 / v.env.w; p.xy = floor(p.xy / p.w * g + 0.5) / g * p.w; }
    return p;
}

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
// value noise that repeats every `per` cells (power of two) so ground texture wraps with the map
float vnoise(vec2 p, int per, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f); int m = per-1;
    float a = hash(ivec3(i.x&m, i.y&m, sd)), b = hash(ivec3((i.x+1)&m, i.y&m, sd)), c = hash(ivec3(i.x&m, (i.y+1)&m, sd)), d = hash(ivec3((i.x+1)&m, (i.y+1)&m, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}
float hAt(ivec2 c) { c &= HN-1; return H[c.y*HN + c.x]; }
float heightAt(vec2 w) {
    vec2 g = w / CELL; ivec2 i = ivec2(floor(g)); vec2 f = g - vec2(i);
    float b = hAt(i+ivec2(1,0)), c = hAt(i+ivec2(0,1));
    if (f.x + f.y <= 1.0) { float a = hAt(i); return a + (b-a)*f.x + (c-a)*f.y; }
    float d = hAt(i+ivec2(1,1)); return d + (c-d)*(1.0-f.x) + (b-d)*(1.0-f.y);
}
vec3 skyCol(vec3 d) {
    float h = d.y;
    if (cube()) {   // potark: a Bryce dusk, violet overhead, a hot band at the horizon
        vec3 c = h > 0.0 ? mix(vec3(0.95, 0.55, 0.38), vec3(0.20, 0.13, 0.36), smoothstep(0.0, 0.7, h)) : mix(vec3(0.95, 0.55, 0.38), vec3(0.10, 0.08, 0.20), smoothstep(0.0, 0.6, -h));
        return c + v.env.y * vec3(0.6);
    }
    if (night()) return vec3(0.0);
    if (tox()) return mix(vec3(0.200, 0.055, 0.340), vec3(0.150, 0.045, 0.300), smoothstep(0.0, 0.5, abs(h)));   // the fog; sky.frag puts the blue above it
    if (room()) return mix(vec3(0.925, 0.940, 0.955), vec3(0.870, 0.895, 0.925), smoothstep(0.0, 0.9, abs(h))) * roomTint();
    if (hell()) {   // smoke lit from below: orange-red at the horizon, near black overhead
        vec3 hh = vec3(0.78, 0.20, 0.05), hz = vec3(0.14, 0.02, 0.02), hl = vec3(0.62, 0.13, 0.03);
        return (h > 0.0 ? mix(hh, hz, smoothstep(0.0, 0.6, h)) : mix(hh, hl, smoothstep(0.0, 0.4, -h))) + v.env.y * vec3(0.6, 0.3, 0.1);
    }
    if (desert()) {   // dust hanging in hot air: a bright tan-orange horizon, a hazy sun-bleached blue-brown overhead
        vec3 dh = vec3(0.86, 0.58, 0.34), dz = vec3(0.52, 0.46, 0.42), dl = vec3(0.70, 0.46, 0.27);
        vec3 c = h > 0.0 ? mix(dh, dz, smoothstep(0.02, 0.8, h)) : mix(dh, dl, smoothstep(0.0, 0.4, -h));
        vec3 sd = normalize(vec3(0.45, 0.32, -0.83)); c += vec3(1.0, 0.75, 0.45) * pow(max(dot(d, sd), 0.0), 24.0) * 0.5 + vec3(1.0, 0.9, 0.7) * pow(max(dot(d, sd), 0.0), 600.0) * 1.2;   // a white-hot sun in the haze
        return c;
    }
    if (lot()) {   // a flat light-grey overcast, the fog the same grey, a little brighter at the horizon
        return mix(vec3(0.70, 0.71, 0.72), vec3(0.58, 0.60, 0.63), smoothstep(0.0, 0.7, h)) * (h < 0.0 ? 0.97 : 1.0);
    }
    vec3 hor = vec3(0.455, 0.458, 0.440), zen = vec3(0.225, 0.232, 0.235), low = vec3(0.300, 0.302, 0.288);
    if (frost()) { hor = vec3(0.66, 0.75, 0.87); zen = vec3(0.45, 0.58, 0.80); low = vec3(0.55, 0.66, 0.82); }
    float st = v.lc[0].w;   // murk's sudden death: the storm, 0..1
    if (st > 0.0) { hor = mix(hor, vec3(0.200, 0.215, 0.225), st); zen = mix(zen, vec3(0.040, 0.045, 0.062), st); low = mix(low, vec3(0.120, 0.125, 0.130), st); }
    vec3 c = h > 0.0 ? mix(hor, zen, smoothstep(0.02, 0.75, h)) : mix(hor, low, smoothstep(0.0, 0.5, -h));
    if (h > 0.03) {
        vec2 q = d.xz / (h + 0.22) * 2.2 + vec2(v.cam.w*0.012, v.cam.w*0.007);
        float n = vnoise(q, 256, 91)*0.6 + vnoise(q*2.3, 256, 92)*0.3 + vnoise(q*5.1, 256, 93)*0.15;
        c += (n - 0.52) * 0.15 * smoothstep(0.03, 0.4, h) * (1.0 - 0.7*st);
        if (st > 0.0) {   // torn black clouds racing over, boiling as they go, with sheet lightning going off inside them
            float t = v.cam.w, up = smoothstep(0.03, 0.28, h); vec2 s = d.xz / (h + 0.16) * 1.6 + t*vec2(0.34, 0.19);
            float a = vnoise(s, 256, 94), b = vnoise(s*2.1 + vec2(a, -a)*2.6 - t*vec2(0.25, -0.31), 256, 95), m = a*0.5 + b*0.35 + vnoise(s*4.9 + b*2.2, 256, 96)*0.22;
            c *= mix(1.0, 0.22 + 1.75*smoothstep(0.28, 0.80, m), st*up);
            for (int k = 0; k < 2; k++) {
                float T = t*(1.9 + float(k)*1.3) + float(k)*0.37; int id = int(floor(T)); float f = fract(T);
                if (hash(ivec3(id, k, 77)) < 0.45) continue;
                vec3 L = normalize(vec3(hash(ivec3(id, k, 78)) - 0.5, 0.10 + 0.35*hash(ivec3(id, k, 79)), hash(ivec3(id, k, 80)) - 0.5));
                float pulse = exp(-f*7.0) + 0.6*exp(-abs(f - 0.28)*22.0);   // a flash, and a flicker after it
                c += st * up * pulse * pow(max(dot(d, L), 0.0), 9.0) * vec3(0.50, 0.55, 0.85) * (0.15 + 1.1*m);
            }
        }
    }
    c += v.env.y * vec3(0.50, 0.53, 0.66) * (0.55 + 0.45*smoothstep(-0.2, 0.6, h));
    return c;
}
float fogAmt(vec3 rel, float scale) {
    float d = max(0.0, length(rel) - v.ex.x);
    if (thermal()) return 1.0 - exp(-pow(d / v.fog.x, 6.0));
    vec2 w = v.cam.xz + rel.xz*0.5; float k = 6.2831853 / WORLD, t = v.cam.w;
    float bank = sin(w.x*k*7.0 + t*0.11) * sin(w.y*k*6.0 - t*0.08) + 0.5*sin((w.x+w.y)*k*13.0 + t*0.17);
    float dens = cube() ? 1.0 : mix(1.14, 0.88, smoothstep(-14.0, 14.0, v.cam.y + rel.y*0.5)) * (1.0 + 0.10*bank);
    return 1.0 - exp(-pow(d * dens / (v.fog.x * scale), 1.7));
}
vec3 lights(vec3 rel, vec3 n) {
    vec3 s = vec3(0);
    for (int i = 0; i < 8; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb * a*a * (0.35 + 0.65*max(0.0, dot(n, d/max(l,1e-3)))); }
    return s;
}
float daylight(vec3 n) { return (0.66 + 0.34*n.y + 0.34*dot(n, vec3(-0.52, 0.45, -0.72))) * (1.0 - 0.30*v.lc[0].w) * (1.0 +v.env.y*(0.8 + 0.8*max(n.y, 0.0))); }
