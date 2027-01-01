const int HN = 256;
layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    vec4 cam;           // xyz eye, w time
    vec4 right, up, fwd;// w: tan(half fov x), tan(half fov y), thermal?1:0
    vec4 fog;           // x: fog distance, y: eye-glow reach, z: pixel angle, w: grass radius
    vec4 lp[16];        // light pos relative to eye, w radius. Outside only the first 8 are used
    vec4 lc[16];
    vec4 env;           // x: map (0 hills, 1 frost/snow, 2 the potark cube), y: lightning lighting up the fog, z: slope tilt, w: vertex jitter (pixels)
    vec4 ex;            // x: fog start (m), y: the map's size (512, or 256 for murk and skiibal), zw: target size in pixels
    vec4 men[8];        // blackout: everyone who can throw a shadow, feet relative to eye, w their height (0: nobody)
    vec4 air;           // rgb: the color of the zone's fog, which the sky and the daylight follow
    vec4 day;           // rgb: what color the daylight is (white where there's fog), w: 1 in a zone without fog, whose sky is in sk
    vec4 sun;           // xyz: where the light on the ground comes from, w: how many more copies of the zone are drawn on each side of you
    vec4 sk[50];        // everything about that sky, only for sky.frag (packSky in skyprops.h)
    vec4 torch;         // xyz: where the lamp on your shoulder points, w: how wide its beam is, 1 is usual
    vec4 town;          // x: this high up the mist has swallowed the buildings of a city, 0: it isn't one. y: how much snow lies there, 0..1
    vec4 wet;           // rain on the ground. xy: the corner of the squares in dry (50 cm each, 64 by 64), z: how wet it is, 0..1, w: how high you stand
    uvec4 dry[32];      // a bit for every one of them that has a roof over it
} v;
float dryBit(ivec2 i) { return float(v.dry[i.y >> 1][(i.y & 1)*2 + (i.x >> 5)] >> (i.x & 31) & 1u); }
bool city() { return v.town.x > 0.5; }
bool open() { return v.day.w > 0.5; }
#define WORLD (v.ex.y)
#define CELL (v.ex.y / 256.0)
float wetAt(vec2 w) {   // how wet the ground is there
    vec2 q = w - v.wet.xy; q -= WORLD*floor(q/WORLD); q = q*2.0 - 0.5; if (v.wet.z < 0.01 || any(lessThan(q, vec2(0.0))) || any(greaterThanEqual(q, vec2(63.0)))) return v.wet.z;
    ivec2 i = ivec2(q); vec2 f = smoothstep(0.0, 1.0, q - vec2(i)); return v.wet.z*(1.0 - mix(mix(dryBit(i), dryBit(i + ivec2(1,0)), f.x), mix(dryBit(i + ivec2(0,1)), dryBit(i + ivec2(1,1)), f.x), f.y)); }
layout(std430,set=0,binding=1) readonly buffer Heights { float H[]; };
bool thermal() { return v.fwd.w > 0.5; }
// The maps this game doesn't have say false right here, so the compiler throws everything out that's only for them: it all has to be translated by the driver at startup
bool hell() { return false; }   // 4: spires - a lava floor, orange-red fog
bool desert() { return false; }   // 5: freight - sand and ballast sliding past the train, dusty orange haze
const float TRAIN_SPEED = 22.0, TRAIN_X = 256.0;           // must match game.h
bool lot() { return false; }      // 6: poplot - an endless parking lot under a pale grey overcast
bool tox() { return false; }      // 7: punchbowl - an island in a glowing acid pool (surface at y = 0), deep purple fog, deep blue sky
bool room() { return false; }     // 8: panoptik - a huge white room, white fog (v.lc[0].w: its sudden death, 0..1)
bool dark() { return v.env.x > 8.5 && v.env.x < 9.5; }     // 9: blackout - a sealed concrete room, no light but the lamps and muzzle flashes in lp/lc (v.lc[0].w: a faint glow for the dead, 0..1)
bool jungle() { return false; }  // 10: canopy - giant trees over a void (v.lc[0].w: the height of its surface)
bool space() { return false; }  // 11: moons - deep space. v.men: 0 the ringed giant (xyz where, w its size), 1 the small planet, 2 the ring's axis (w: which colours, 0-2), 3 the galaxy's plane, 4 its core, 5 the sun
bool heaven() { return v.env.x > 11.5 && v.env.x < 12.5; } // 12: concrete hanging in the sky - heavy clouds above it and a sea of cloud far below. Everything takes its color from the zone's fog
vec3 spaceCol(vec3 a, vec3 b, vec3 c) { return v.men[2].w < 0.5 ? a : v.men[2].w < 1.5 ? b : c; }   // the three sets of colours: pink and turquoise, gold and aqua, emerald and pink
vec3 spaceBase() { return spaceCol(vec3(0.010, 0.026, 0.034), vec3(0.034, 0.014, 0.022), vec3(0.012, 0.022, 0.030)); }
float gloom = 1.0;  // canopy: how much of what little light there is gets down this far (mesh.frag sets it)
vec3 roomTint() { return mix(vec3(1.0), vec3(1.0, 0.80, 0.79), v.lc[0].w * (0.45 + 0.35*sin(v.cam.w*5.0))); }   // sudden death: the light throbs red
bool night() { return false; }   // 3: the title screen's snowfield under black fog
bool frost() { return (v.env.x > 0.5 && v.env.x < 1.5) || night(); }
bool cube() { return false; }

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
bool mouth(vec3 w) {   // is there a hole in the ground there: the way into a hollow or an acid tunnel. They're stored behind the heights (setWorld in render.h)
    int n = int(H[HN*HN]); for (int i = 0; i < n; i++) { int k = HN*HN + 4 + i*4; vec2 d = w.xz - vec2(H[k], H[k+1]); d -= WORLD*floor(d/WORLD + 0.5); if (w.y > H[k+3] && dot(d, d) < H[k+2]*H[k+2]) return true; }
    return false; }
float dayl() { return clamp(0.12 + 0.88*dot(v.air.rgb, vec3(0.2126, 0.7152, 0.0722))/0.456, 0.12, 1.5); }   // how light the day is: under black fog the ground goes dark too. 1 in murk
vec3 skyCol(vec3 d) {
    float h = d.y;
    if (cube()) {   // potark: a Bryce dusk, violet overhead, a hot band at the horizon
        vec3 c = h > 0.0 ? mix(vec3(0.95, 0.55, 0.38), vec3(0.20, 0.13, 0.36), smoothstep(0.0, 0.7, h)) : mix(vec3(0.95, 0.55, 0.38), vec3(0.10, 0.08, 0.20), smoothstep(0.0, 0.6, -h));
        return c + v.env.y * vec3(0.6);
    }
    if (space()) return spaceBase();
    if (night() || dark()) return vec3(0.0);
    if (jungle()) return h > 0.0 ? mix(vec3(0.108, 0.152, 0.136), vec3(0.165, 0.222, 0.198), smoothstep(0.0, 0.9, h)) : mix(vec3(0.108, 0.152, 0.136), vec3(0.012, 0.018, 0.018), smoothstep(0.0, 0.65, -h));   // canopy: damp green-black murk, a little paler overhead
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
    if (heaven()) return v.air.rgb*(h > 0.0 ? mix(vec3(1.0), vec3(0.66, 0.70, 0.78), smoothstep(0.0, 0.8, h)) : mix(vec3(1.0), vec3(0.72, 0.75, 0.80), smoothstep(0.0, 0.7, -h))) + v.env.y*vec3(0.35, 0.38, 0.50);   // only the haze: sky.frag puts the clouds in it
    if (city() && !open()) return v.air.rgb*(h > 0.0 ? mix(1.0, 1.30, smoothstep(0.0, 0.85, h)) : mix(1.0, 0.70, smoothstep(0.0, 0.6, -h))) + v.env.y*vec3(0.35, 0.38, 0.50);   // nothing but mist, lighter further up
    vec3 hor = v.air.rgb, zen =hor*vec3(0.4945, 0.5066, 0.5341), low = hor*vec3(0.6593, 0.6594, 0.6545);
    float st = v.lc[0].w;   // murk's sudden death: the storm, 0..1
    if (st > 0.0) { hor = mix(hor, vec3(0.200, 0.215, 0.225), st); zen = mix(zen, vec3(0.040, 0.045, 0.062), st); low = mix(low, vec3(0.120, 0.125, 0.130), st); }
    vec3 c = h > 0.0 ? mix(hor, zen, smoothstep(0.02, 0.75, h)) : mix(hor, low, smoothstep(0.0, 0.5, -h));
    if (h > 0.03) {
        vec2 q = d.xz / (h + 0.22) * 2.2 + vec2(v.cam.w*0.012, v.cam.w*0.007);
        float n = vnoise(q, 256, 91)*0.6 + vnoise(q*2.3, 256, 92)*0.3 + vnoise(q*5.1, 256, 93)*0.15;
        c += (n - 0.52) * 0.33 * hor * smoothstep(0.03, 0.4, h) * (1.0 - 0.7*st);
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
    float dens = cube() || space() ? 1.0 : mix(1.14, 0.88, smoothstep(-14.0, 14.0, v.cam.y + rel.y*0.5)) * (1.0 + 0.10*bank);
    float f = exp(-pow(d * dens / (v.fog.x * scale), 1.7));
    if (city() && !dark()) { float y = v.cam.y + rel.y + bank*2.5; f *= 1.0 - smoothstep(v.town.x*0.12, v.town.x, y)*clamp(rel.y/6.0, 0.0, 1.0); }   // the higher, the thicker it gets, until there's nothing left of the walls
    return 1.0 - f;
}
vec3 voidCol(vec3 d) {   // canopy: the void looking along d, black with a slow swirl of mist lying on it. Under its surface there is nothing at all
    float up = v.cam.y - v.lc[0].w; if (up < 0.0) return vec3(0.0); float t = up/max(-d.y, 1e-3), k = 32.0/WORLD, w = v.cam.w; vec2 p = (v.cam.xz + d.xz*min(t, 300.0))*k;
    float a = vnoise(p + vec2(w*0.06, -w*0.04), 32, 51), b = vnoise(p*2.0 + a*2.2 - vec2(w*0.09, w*0.05), 64, 52), c = vnoise(p*4.0 + b*2.0 + w*0.05, 128, 53);
    vec3 q = vec3(0.085, 0.118, 0.112)*smoothstep(0.40, 0.85, a*0.45 + b*0.40 + c*0.25); return mix(q, skyCol(d), 1.0 - exp(-pow(t/v.fog.x, 1.7))); }
// ---- blackout's shadows. Everything standing in the room fills whole one-metre cells, and the height samples under it carry its height
// (-0.1 mm a metre, see dark.inl), so a ray to the light only has to step through the cells between: exact, and hard-edged like a real flash
// Rooms with several floors also have a number for every cell (World::solid): bits 0-3 which floors of it are solid, 4-6 which have a closed floor under them, 7-10 a thin wall on its north side, 11-14 on its west
int solidAt(int so, ivec2 c) { c -= 100; return so == 0 || any(lessThan(c, ivec2(0))) || any(greaterThan(c, ivec2(55))) ? 0 : int(H[so + c.y*56 + c.x]); }
float boxShade(vec3 a, vec3 b) {   // world space. 1: a sees b
    int so = H[HN*HN + 1] > 0.0 ? HN*HN + 4 + int(H[HN*HN])*4 : 0;
    vec2 d = b.xz - a.xz; d = mix(d, vec2(1e-5), lessThan(abs(d), vec2(1e-5))); ivec2 c = ivec2(floor(a.xz)), st = ivec2(sign(d)); vec2 inv = 1.0/d, tD = abs(inv), tM = (vec2(c) + max(vec2(st), 0.0) - a.xz)*inv; float t = 0.0;
    for (int i = 0; i < 72; i++) {
        float t1 = min(min(tM.x, tM.y), 1.0), top = -1e4*max(max(hAt(c), hAt(c + ivec2(1,0))), max(hAt(c + ivec2(0,1)), hAt(c + ivec2(1,1))));   // a cell is filled only if all four of its corners are
        if (top > 0.2 && min(mix(a.y, b.y, t), mix(a.y, b.y, t1)) < top) return 0.0;
        float y0 = mix(a.y, b.y, t), y1 = mix(a.y, b.y, t1), lo = min(y0, y1), hi = max(y0, y1); int q = solidAt(so, c);
        if (q != 0) for (int l = 0; l < 4; l++) { float f = float(l)*3.0; if ((q >> l & 1) != 0 && hi > f + 0.02 && lo < f + 2.98) return 0.0; if (l > 0 && (q >> (3 + l) & 1) != 0 && lo < f - 0.15 && hi > f - 0.15) return 0.0; }
        if (t1 >= 1.0) return 1.0; t = t1; bool ex = tM.x < tM.y; ivec2 e = c; if (ex) { c.x += st.x; tM.x += tD.x; } else { c.y += st.y; tM.y += tD.y; }
        if (so != 0) { if ((ex ? st.x : st.y) > 0) e = c; int l = clamp(int(floor(y1/3.0)), 0, 3); if ((solidAt(so, e) >> ((ex ? 11 : 7) + l) & 1) != 0) return 0.0; }
    }
    return 1.0; }
float menShade(vec3 rel, vec3 L) {   // people: a head on shoulders on legs, softer the further the shadow falls
    float s = 1.0; vec3 d = L - rel; float dd = max(dot(d.xz, d.xz), 1e-4);
    for (int i = 0; i < 8; i++) {
        float h = v.men[i].w; if (h <= 0.0) break; vec3 m = v.men[i].xyz; vec2 p = rel.xz - m.xz; if (dot(p, p) < 0.30 && rel.y > m.y + 0.04 && rel.y < m.y + h + 0.3) continue;   // nobody shades themselves
        float t = clamp(-dot(p, d.xz)/dd, 0.0, 1.0), y = (rel.y + d.y*t - m.y)/h, soft = 0.012 + 0.10*t; if (y < -0.02 || y > 1.02) continue;
        float hd = (y - 0.90)/0.10, r = max(0.13*sqrt(max(0.0, 1.0 - hd*hd)), y > 0.84 ? 0.0 : y > 0.48 ? 0.26*sqrt(clamp((0.84 - y)/0.07, 0.0, 1.0)) : 0.17); if (r < 0.01) continue; s *= smoothstep(r - soft, r + soft, length(p + d.xz*t)); }
    return s; }
const vec3 DIM = vec3(0.72, 0.90, 1.16);   // the color of the little light there is in the dark corners inside (GameP::amb)
bool built = false;  // set for the room itself, whose surfaces lie right on the shadow cells; anything else that close to the eye is in your hands, and never sits inside a pillar
vec3 expose(vec3 c) { float m = max(c.r, max(c.g, c.b)); if (m < 1e-4) return c; float k = 1.25*(1.0 - exp(-m*0.95)); return mix(c*(k/m), vec3(k), 0.35*smoothstep(1.2, 5.0, m)); }   // a flash up close burns out like film, without going neon
vec3 torchOff = vec3(0.0);   // bill.frag: where on your weapon this pixel is, only for the beam
float cone(int i, vec3 rel) { if (i == 0 || v.lc[i].w <= 0.0) return 1.0; float a = acos(clamp(dot(normalize(rel + torchOff - v.lp[i].xyz), v.torch.xyz), -1.0, 1.0))/v.torch.w; return 0.012 + 0.50*(1.0 - smoothstep(0.25, 0.42, a)) + 0.95*(1.0 - smoothstep(0.07, 0.22, a)); }   // the lamp on your shoulder: a ring, and a bright middle
vec3 darkLights(vec3 rel, vec3 n, float gl, out vec3 sp) {   // every light with its shadows, a breath of bounce off the walls, and the shine (gl: how tight)
    vec3 s = vec3(0.0), V_ = -normalize(rel), a = v.cam.xyz + rel*(built ? 1.0 : mix(0.15, 1.0, smoothstep(0.6, 1.2, length(rel)))) + n*(built ? 0.08 : 0.04); sp = vec3(0.0);
    for (int i = 0; i < 16; i++) {
        if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d), k = max(0.0, 1.0 - l/v.lp[i].w); k *= k*cone(i, rel); if (k*max(v.lc[i].r, v.lc[i].g) < 0.003) continue; d /= max(l, 1e-3);
        float vis = boxShade(a, v.cam.xyz + v.lp[i].xyz); if (vis > 0.0) vis *= menShade(rel, v.lp[i].xyz);
        s += v.lc[i].rgb*k*(vis*(0.10 + 0.90*max(0.0, dot(n, d))) + 0.055); if (gl > 0.0) sp += v.lc[i].rgb*k*vis*pow(max(dot(reflect(-V_, n), d), 0.0), gl); }
    return s; }
vec3 concrete(vec3 wp, vec3 n) {   // cast in panels, bolt holes and all, with institutional green up to the chest
    bool up = abs(n.y) > 0.5; vec2 q = up ? wp.xz : abs(n.x) > 0.5 ? wp.zy : wp.xy, pn = up ? vec2(2.0) : vec2(2.0, 1.4);
    float big = vnoise(q*0.45, 256, 61), med = vnoise(q*2.1, 256, 62), run = up ? med : vnoise(vec2(q.x*5.0, q.y*0.35), 256, 63), gr = hash(ivec3(ivec2(floor(q*24.0)) & 4095, 64));
    vec3 c = vec3(0.40, 0.39, 0.37)*(0.62 + 0.36*big + 0.20*med + 0.10*gr); c *= 1.0 - 0.28*smoothstep(0.55, 0.80, run*0.6 + big*0.4);
    vec2 e = 0.5 - abs(fract(q/pn) - 0.5); e *= pn; float seam = 1.0 - smoothstep(0.012, 0.030, min(e.x, e.y)); c *= 1.0 - 0.55*seam;
    vec2 hole = abs(e - vec2(0.36, 0.34)); if (!up) c *= 1.0 - 0.75*(1.0 - smoothstep(0.028, 0.040, length(hole)));
    if (!up && wp.y < 1.24) { float chip = step(0.575, vnoise(q*2.9, 256, 65)*0.32 + vnoise(q*8.0, 256, 66)*0.26 + vnoise(q*19.0, 256, 67)*0.23 + vnoise(q*43.0, 256, 68)*0.19 + 0.16*(big - 0.5) + 0.22*exp(-max(wp.y, 0.0)*7.0)); vec3 p = wp.y > 1.16 ? vec3(0.09, 0.10, 0.09) : vec3(0.16, 0.27, 0.21)*(0.80 + 0.30*big + 0.08*gr); c = mix(p, c, chip); }
    return c; }
vec3 planks(vec3 p, vec3 wp, vec3 n, vec3 c) {   // blackout's crates: rough boards, a different one every hand's width. p: in the crate's own space, 1.3 m a side
    bool up = abs(n.y) > 0.5, lip = c.r < 0.36; vec2 q = up ? p.xz : vec2(abs(n.x) > 0.5 ? p.z : p.x, p.y); float w = lip ? 9.0 : 0.186, id = floor(q.y/w), f = fract(q.y/w)*w; int k = (int(id) + 40)*7 + (up ? 3 : abs(n.x) > 0.5 ? 1 : 2) + int(floor(wp.x*0.25) + floor(wp.z*0.25)*13.0)*31;
    float tone = hash(ivec3(k, 70, 1)), grain = vnoise(vec2(q.x*3.0 + tone*40.0, q.y*46.0), 256, 71), blot = vnoise(wp.xz*1.3 + wp.y, 256, 72);
    vec3 b = mix(vec3(0.33, 0.245, 0.165), vec3(0.27, 0.22, 0.17), tone)*(lip ? 0.62 : 0.70 + 0.35*tone)*(0.62 + 0.50*grain)*(0.75 + 0.4*blot);
    if (!lip) { b *= 1.0 - 0.80*(1.0 - smoothstep(0.004, 0.011, min(f, w - f))); vec2 nl = vec2(abs(abs(q.x) - 0.56), abs(f - w*0.5) - 0.045); b *= 1.0 - 0.7*(1.0 - smoothstep(0.007, 0.012, length(nl))); }   // the gaps, and two nails at each end
    return b; }
vec3 lamps(vec3 rel, vec3 n) {   // outside: no shadows
    vec3 s = vec3(0);
    for (int i = 0; i < 8; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb * a*a * cone(i, rel) * (0.35 + 0.65*max(0.0, dot(n, d/max(l,1e-3)))); }
    return s;
}
vec3 lights(vec3 rel, vec3 n) { if (dark()) { vec3 sp; return darkLights(rel, n, 0.0, sp); } return lamps(rel, n); }
float daylight(vec3 n) { if (space()) return 0.56 + 0.80*max(dot(n, v.men[5].xyz), 0.0) + 0.22*max(dot(n, v.men[0].xyz), 0.0); if (dark()) return v.lc[0].w*(0.26 + 0.10*n.y + 0.07*n.x); if (jungle()) return max(0.08, 0.50 + 0.42*n.y + 0.30*dot(n, vec3(-0.52, 0.45, -0.72)))*gloom; return dayl() * (0.66 +0.34*n.y + 0.34*dot(n, v.sun.xyz)) * (1.0 - 0.30*v.lc[0].w) * (1.0 +v.env.y*(0.8 + 0.8*max(n.y, 0.0))); }
