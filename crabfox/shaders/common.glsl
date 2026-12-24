layout(set=0,binding=0) uniform View {
    mat4 vp;            // camera-relative: no translation in here
    vec4 cam;           // xyz eye, w time
    vec4 camR, camU, camF;   // w: tan half fov x, tan half fov y, -
    vec4 fogCol;        // horizon colour, w: fog distance
    vec4 skyTop;        // zenith colour
    vec4 sun;           // w: ambient level
    vec4 misc;          // x: how far the world has scrolled
    vec4 lp[16];        // light pos relative to the eye, w radius
    vec4 lc[16];        // colour
    vec4 mask;          // the world map's peephole round the crab: xyz centre (eye-relative), w radius (0 none)
    vec4 ext;           // the open-air sky: x stars, y cool (no sunset warmth: night and caves), z a big moon, w which sky (sunsetSky lists them)
} v;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i.x, i.y, sd)), b = hash(ivec3(i.x+1, i.y, sd)), c = hash(ivec3(i.x, i.y+1, sd)), d = hash(ivec3(i.x+1, i.y+1, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}

// where the light comes from: low on the vanishing point (no sun disc is drawn there, goochie's rule)
vec3 sunDir() { return normalize(vec3(0.0, 0.055, -1.0)); }

float uwAmt() { return v.misc.y; }
float nightAmt() { return v.sun.x * v.misc.y; }   // goochie: the title's dreamy night sea (cloudy x under water: unused otherwise)
float darkAmt() { return v.misc.w; }   // 1 in the pillar level: the same water, deeper and darker   // 1 in level 1 (under water), 0 above, in between while surfacing

// a moving net of light lines, like sunlight focused by waves onto the sea bed
float causticRaw(vec2 p, float t) {
    vec2 q = p * 0.22;
    q += vec2(sin(q.y*1.3 + t*0.8), sin(q.x*1.1 - t*0.6)) * 0.9;
    q += vec2(sin(q.y*2.3 - t*0.5), sin(q.x*2.1 + t*0.7)) * 0.35;
    float w = min(abs(sin(q.x*2.0)), abs(sin(q.y*2.0)));
    return pow(1.0 - w, 4.0);
}
// goochie: N64-style, as if read from a small, low-res texture: sampled on a coarse texel grid, bilinear-blurred between texels, and stepped in time
float caustic(vec2 p, float t) {
    const float TX = 1.15;   // world units per texel
    t = floor(t * 12.0) / 12.0;
    vec2 g = p / TX - 0.5, i = floor(g), f = fract(g);
    float a = causticRaw((i + vec2(0.5, 0.5)) * TX, t), b = causticRaw((i + vec2(1.5, 0.5)) * TX, t);
    float c = causticRaw((i + vec2(0.5, 1.5)) * TX, t), d = causticRaw((i + vec2(1.5, 1.5)) * TX, t);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y) * 1.25;
}

// the water itself: dark below, the fog colour level with you, bright toward the surface, with rays fanning down from above
vec3 waterCol(vec3 d) {
    float h = d.y, t = v.cam.w;
    vec3 c = mix(v.fogCol.rgb, vec3(0.005, 0.03, 0.08), smoothstep(0.0, -0.55, h));
    c = mix(c, mix(vec3(0.28, 0.72, 0.84), vec3(0.20, 0.32, 0.78), darkAmt()), smoothstep(0.04, 0.75, h));   // toward the surface: navy in the canyon
    float a = d.x / (1.25 - h);   // constant along lines through a point above the top of the screen
    float r = vnoise(vec2(a*7.0 + t*0.12, t*0.15), 3)*0.6 + vnoise(vec2(a*19.0 - t*0.22, 3.0 + t*0.1), 4)*0.4;
    r = smoothstep(0.45, 0.9, r) * smoothstep(-0.35, 0.45, h);
    c += mix(vec3(0.40, 0.80, 0.85), vec3(0.35, 0.45, 0.95), darkAmt()) * r * 0.32 * (1.0 - 0.6 * darkAmt());
    c = mix(c, mix(v.fogCol.rgb, vec3(0.10, 0.12, 0.42), smoothstep(0.02, 0.8, h)) + vec3(0.30, 0.30, 0.85) * r * 0.25, nightAmt());   // night: indigo deepening up to a moonlit violet
    return c * (1.0 - 0.58 * darkAmt());   // the pillar level: deeper, darker water
}

// two layers of twinkling stars
float starsOn = 1.0;   // while skytex.frag paints: 0 leaves them out, 2 is a star everywhere, to find out how much of them shows
vec3 starPts(vec3 d) {
    vec3 c = vec3(0.0); if (starsOn < 0.5) return c; if (starsOn > 1.5) return vec3(1.0);
    for (int L = 0; L < 2; L++) {
        float sc = L == 0 ? 55.0 : 120.0;
        vec3 p = d * sc; ivec3 ip = ivec3(floor(p)); vec3 f = p - vec3(ip);
        float h = hash(ivec3(ip.x, ip.y, ip.z + L * 977));
        if (h > (L == 0 ? 0.93 : 0.95)) {
            vec3 sp = vec3(hash(ip + ivec3(7, 0, 0)), hash(ip + ivec3(0, 7, 0)), hash(ip + ivec3(0, 0, 7))) * 0.6 + 0.2;
            float tw = 0.55 + 0.45 * sin(v.cam.w * (2.0 + h * 3.0) + h * 400.0);
            vec3 sc2 = mix(vec3(0.7, 0.8, 1.0), vec3(1.0, 0.7, 0.95), fract(h * 37.0));
            c += sc2 * smoothstep(0.28, 0.0, length(f - sp)) * tw * (L == 0 ? 1.3 : 0.7);
        }
    }
    return c;
}
// goochie: Volcano Core's sky: no sunset. A furnace red-orange haze under rolling heaps of ash smoke, charcoal on top,
// their bellies lit by the lava, with now and then a glow welling up inside them
float ashN(vec2 q) {
    q += vec2(vnoise(q * 0.9 + 4.0, 81), vnoise(q * 0.9 + 9.0, 82)) * 1.3;
    return vnoise(q, 83) * 0.52 + vnoise(q * 2.1 + 3.0, 84) * 0.28 + vnoise(q * 4.4, 85) * 0.14 + vnoise(q * 9.0, 86) * 0.06;
}
vec3 ashSky(vec3 d) {
    float h = d.y, t = v.cam.w;
    vec3 c = mix(v.fogCol.rgb, v.skyTop.rgb, smoothstep(0.0, 0.55, h));
    c += vec3(1.0, 0.32, 0.05) * exp(-abs(h) * 12.0) * 0.10;
    if (h > 0.0) {
        float ih = 1.0 / (h + 0.32);
        vec2 q = vec2(d.x * ih * 2.3 + t * 0.012, ih * 2.6 + t * 0.03);   // rolling toward you
        float n = ashN(q), under = ashN(q + vec2(0.0, 0.22));   // a step nearer the horizon: thinner there means this is a lit belly
        float m = smoothstep(0.40, 0.60, n) * smoothstep(0.01, 0.14, h);
        float lit = clamp((n - under) * 4.5 + 0.30, 0.0, 1.0);
        vec3 cl = mix(vec3(0.045, 0.014, 0.012), vec3(0.42, 0.105, 0.022), lit * (1.0 - 0.55 * smoothstep(0.1, 0.6, h)));
        float well = smoothstep(0.62, 0.85, vnoise(q * 0.8 + 20.0, 87)) * (0.6 + 0.4 * sin(t * 0.7 + q.x * 2.0));
        cl += vec3(0.75, 0.18, 0.03) * well * 0.22;
        c = mix(c, cl, m * 0.88);
    }
    return c;
}
float fbm3(vec2 q, int sd) { return vnoise(q, sd) * 0.55 + vnoise(q * 2.2 + 3.7, sd + 1) * 0.29 + vnoise(q * 4.7 + 1.3, sd + 2) * 0.16; }
// heaps of cumulus standing on the horizon: x how solid, y how brightly lit from above
vec2 heaps(vec3 d, float drift, float top, int sd) {
    vec2 q = vec2(d.x / max(-d.z, 0.2) * 3.2 + drift, d.y * 6.5);
    float n = fbm3(q, sd), up = fbm3(q + vec2(0.10, 0.45), sd);
    float big = vnoise(vec2(q.x * 0.55 + 5.0, 0.5), sd + 5);   // where they tower and where there's a gap
    float cut = mix(0.30, 0.86, clamp(d.y / (top * (0.35 + 1.1 * big)), 0.0, 1.0));
    return vec2(smoothstep(cut, cut + 0.09, n), clamp((n - up) * 2.6 + 0.62, 0.0, 1.0));
}
// goochie: every island level gets a sky of its own. Palm Beach: a bright tropical day, clear blue over turquoise haze,
// white heaps of cumulus standing along the horizon and a few loose puffs above
vec3 daySky(vec3 d) {
    float h = d.y, t = v.cam.w;
    vec3 c = mix(v.fogCol.rgb, v.skyTop.rgb, smoothstep(0.0, 0.55, h));
    if (h > 0.0) {
        float ih = 1.0 / (h + 0.22); vec2 q = vec2(d.x * ih * 1.5 + t * 0.01, ih * 1.5);
        float n = fbm3(q * 1.3, 91), m = smoothstep(0.62, 0.74, n) * smoothstep(0.16, 0.30, h);
        c = mix(c, mix(vec3(0.78, 0.88, 0.98), vec3(1.0), smoothstep(0.62, 0.80, n)), m * 0.8);
        vec2 k = heaps(d, t * 0.006 + 2.0, 0.40, 94);
        c = mix(c, mix(vec3(0.60, 0.74, 0.92), vec3(1.0, 0.99, 0.95), k.y), k.x * 0.95 * smoothstep(0.0, 0.05, h));
    }
    return c;
}
// Mango Falls: ripe gold-green morning haze, light fanning down through it from high on the left, slow veils of mist. No clouds
vec3 mangoSky(vec3 d) {
    float h = d.y, t = v.cam.w;
    vec3 c = mix(v.fogCol.rgb, v.skyTop.rgb, smoothstep(0.02, 0.60, h));
    vec3 S = normalize(vec3(-0.34, 0.62, -1.0)); float a = max(dot(d, S), 0.0);
    vec2 r = vec2(d.x / max(-d.z, 0.2) + 0.34, 0.78 - d.y / max(-d.z, 0.2)); float an = r.x / max(r.y, 0.08), fine = smoothstep(0.10, 0.45, r.y);   // the narrow rays fade out where they'd get thinner than a texel
    float ray = vnoise(vec2(an * 4.0 + t * 0.03, 1.5), 101) * 0.6 + mix(0.5, vnoise(vec2(an * 8.0 - t * 0.05, 4.5), 102), fine) * 0.4; ray = mix(0.55, ray, smoothstep(0.04, 0.28, r.y));
    float veil = fbm3(vec2(d.x * 2.2 + t * 0.02, h * 3.4 - t * 0.01), 103);
    c = mix(c, vec3(0.93, 0.90, 0.62), smoothstep(0.45, 0.80, veil) * 0.38 * smoothstep(0.0, 0.12, h));
    c += vec3(0.95, 0.80, 0.32) * (pow(a, 9.0) * 0.32 + smoothstep(0.48, 0.80, ray) * pow(a, 4.0) * 0.30);
    return c;
}
// Vine Canopy: a honey-gold horizon through rose into violet, the first stars, and a mackerel sky: flocks of little puffs
// running away to the horizon, lit gold from underneath
vec3 mackerelSky(vec3 d) {
    float h = d.y, t = v.cam.w;
    vec3 c = mix(v.fogCol.rgb, vec3(0.86, 0.32, 0.38), smoothstep(0.0, 0.20, h)); c = mix(c, v.skyTop.rgb, smoothstep(0.14, 0.52, h));
    float a = max(dot(d, sunDir()), 0.0); c += vec3(1.0, 0.62, 0.20) * pow(a, 22.0) * 0.38;
    float m = 0.0; vec3 cl = vec3(0.0);
    if (h > 0.0) {
        float ih = 1.0 / (h + 0.13); vec2 q = vec2(d.x * ih * 4.2, ih * 3.4 + t * 0.05);
        q += (vec2(vnoise(q * 0.5, 111), vnoise(q * 0.5 + 7.0, 112)) - 0.5) * 0.7;
        vec2 g = q * 1.35, gi = floor(g), gf = g - gi; float dm = 9.0;   // round puffs: the distance to the nearest of a jumble of points
        for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { ivec2 k = ivec2(gi) + ivec2(x, y); vec2 p = vec2(x, y) + 0.15 + 0.7 * vec2(hash(ivec3(k, 116)), hash(ivec3(k, 117))) - gf; dm = min(dm, dot(p, p) / (0.55 + 0.7 * hash(ivec3(k, 118)))); }
        float n = 1.0 - sqrt(dm) * 0.95 + (vnoise(q * 4.6, 114) - 0.5) * 0.34, flock = smoothstep(0.36, 0.62, vnoise(q * 0.16 + 2.0, 115));
        m = smoothstep(0.44, 0.64, n) * flock * smoothstep(0.05, 0.16, h) * (1.0 - smoothstep(0.42, 0.62, h));
        cl = mix(vec3(1.0, 0.70, 0.34), vec3(0.88, 0.42, 0.50), smoothstep(0.08, 0.40, h)); cl = mix(cl * vec3(0.86, 0.76, 0.88), cl * 1.12, smoothstep(0.45, 0.90, n));
    }
    if (v.ext.x > 0.001) c += starPts(d) * v.ext.x * smoothstep(0.12, 0.34, h) * (1.0 - m);
    return mix(c, cl, m * 0.8);
}
#include "skies.glsl"
// the colour the low light gives the haze ahead and the edges of things, per sky
vec3 sunTint() {
    float k = v.ext.w; if (k > 5.5) return vec3(0.0);   // the other islands' skies meet the ground in the plain fog colour
    return k < 0.5 ? vec3(1.0, 0.45, 0.25) : k < 1.5 ? vec3(0.6, 0.20, 0.03) : k < 2.5 ? vec3(0.30, 0.26, 0.14) : k < 3.5 ? vec3(0.42, 0.36, 0.08) : vec3(0.85, 0.50, 0.14);
}
vec3 duskSky(vec3 d, float kind) {   // kinds 0 and 5
    float h = d.y, warm = 1.0 - v.ext.y, moonM = 0.0;
    vec3 hor = v.fogCol.rgb, zen = v.skyTop.rgb;
    vec3 c = mix(hor, zen, smoothstep(0.0, 0.5, h));
    c += vec3(1.0, 0.42, 0.30) * exp(-abs(h)*16.0) * 0.30 * warm;
    if (v.ext.z > 0.001) {   // goochie: a big moon, high on the right: pale, blotched with dark seas, a wide blue halo. Never banded
        vec3 M = normalize(vec3(0.40, 0.25, -1.0)), rx = normalize(cross(vec3(0.0, 1.0, 0.0), M)), ry = cross(M, rx);
        vec2 q = vec2(dot(d, rx), dot(d, ry)) / 0.115; float r = length(q);
        if (dot(d, M) > 0.0) {
            moonM = smoothstep(1.04, 0.93, r) * v.ext.z;
            float sea = smoothstep(0.42, 0.68, vnoise(q * 1.9 + 5.3, 61) * 0.7 + vnoise(q * 4.6 + 2.0, 62) * 0.3);
            float pit = smoothstep(0.62, 0.85, vnoise(q * 7.5 + 11.0, 63));
            vec3 body = mix(vec3(0.90, 0.95, 1.0), vec3(0.56, 0.66, 0.84), sea) - pit * 0.10; body *= 1.0 - 0.28 * r * r * r;
            c += vec3(0.30, 0.48, 0.95) * (exp(-max(r - 1.0, 0.0) * 1.7) * 0.42 + exp(-max(r - 1.0, 0.0) * 0.45) * 0.16) * v.ext.z;
            c = mix(c, body, moonM);
        }
    }
    if (v.ext.x > 0.001) c += starPts(d) * v.ext.x * smoothstep(0.06, 0.30, h) * (1.0 - moonM);
    vec3 sd = sunDir(); float a = dot(d, sd);
    // goochie's rule: never a retrowave sun anywhere. No disc, no bands: just a soft warm glow low in the sky
    float sunK = (1.0 - clamp(max(v.sun.x, v.misc.z) * 4.0, 0.0, 1.0)) * warm;
    c += vec3(1.0, 0.50, 0.25) * pow(max(a, 0.0), 30.0) * 0.40 * sunK;
    if (kind > 4.5) {   // Canopy King: the Milky Way climbing up the left, and a bank of cloud along the horizon edged with moonlight
        float b = dot(d, vec3(-0.58, 0.81, 0.0)) - 0.46, al = dot(d, vec3(0.81, 0.58, 0.0));
        float dust = fbm3(vec2(al * 5.0, b * 9.0) + 4.0, 121), band = exp(-b * b * 55.0) * (0.35 + 0.9 * dust), lane = smoothstep(0.50, 0.72, fbm3(vec2(al * 4.0 + 9.0, b * 16.0), 124)) * exp(-b * b * 260.0);
        c += (mix(vec3(0.22, 0.30, 0.66), vec3(0.52, 0.40, 0.74), dust) * band * (1.0 - 0.75 * lane) * 0.55 + starPts(d * 1.7) * band * 0.9) * smoothstep(0.04, 0.22, h) * (1.0 - moonM);
        if (h > 0.0) {
            vec2 k = heaps(d, v.cam.w * 0.004 + 20.0, 0.17, 127); float nearM = pow(max(dot(d, normalize(vec3(0.40, 0.25, -1.0))), 0.0), 10.0);
            c = mix(c, mix(vec3(0.05, 0.09, 0.24), mix(vec3(0.16, 0.27, 0.55), vec3(0.55, 0.70, 0.95), nearM), k.y * k.y), k.x * 0.85 * smoothstep(0.0, 0.04, h) * (1.0 - moonM));
        }
    } else if (h > 0.0) {   // long thin clouds
        float ih = 1.0 / (h + 0.06);
        vec2 q = vec2(d.x * ih * 0.9 + v.cam.w * 0.004, ih * 0.5);
        float n = vnoise(q * vec2(1.0, 7.0), 7) * 0.65 + vnoise(q * vec2(2.7, 15.0), 8) * 0.35;
        float m = smoothstep(0.55, 0.78, n) * smoothstep(0.0, 0.08, h) * (1.0 - smoothstep(0.35, 0.7, h));
        vec3 cl = mix(vec3(0.55, 0.22, 0.42), vec3(1.0, 0.55, 0.45), pow(max(a, 0.0), 6.0));
        cl = mix(cl, mix(vec3(0.72, 0.62, 0.95), vec3(0.88, 0.80, 1.0), pow(max(a, 0.0), 6.0)), v.skyTop.w);   // goochie: light purple clouds (skyTop.w, the hidden grotto)
        cl = mix(cl, vec3(0.20, 0.31, 0.60), v.ext.y);   // night: moonlit blue
        c = mix(c, cl, m * mix(0.75, 0.5, v.ext.y) * (1.0 - moonM));   // (they pass behind the moon: across it they'd look like stripes)
    }
    return c;
}
// which sky: 0 the sunset, 1 ash, 2 day, 3 mango haze, 4 mackerel, 5 the night with the Milky Way, 6.. the other islands (skies.glsl).
// Only skytex.frag may call this, and only once: every sky there is gets copied in wherever it's called, and the graphics driver has to
// compile all of it while the game starts (24 copies made it hang at boot)
vec3 skyRaw(vec3 d) {
    float kind = v.ext.w; if (kind > 5.5) return islandSky(d, kind);
    if (kind > 0.5 && kind < 4.5) return kind < 1.5 ? ashSky(d) : kind < 2.5 ? daySky(d) : kind < 3.5 ? mangoSky(d) : mackerelSky(d);
    return duskSky(d, kind);
}
// goochie: the level skies are a small texture, painted once a frame by skytex.frag: SKY_N texels of SKY_TX each on a plane in front of the
// eye (about 120 to the height of the screen, so shapes in a sky need edges at least 0.012 soft). rgb the sky, a how much of the stars shows
const float SKY_TX = 0.01167; const vec2 SKY_N = vec2(320.0, 160.0);   // (the size is in render.h too)
#ifdef USE_SKYTEX
layout(set=0, binding=2) uniform sampler2D skyTex;
// read with a filter a little crisper than plain bilinear. Stars stay sharp points, put on top here
vec3 sunsetSky(vec3 d) {
    float kind = v.ext.w; if (kind < 0.5) return duskSky(d, 0.0);
    vec2 g = d.xy / max(-d.z, 0.05) / SKY_TX + SKY_N * 0.5 - 0.5, i = floor(g), f = clamp((g - i - 0.5) * 1.7 + 0.5, 0.0, 1.0);
    vec4 s = textureLod(skyTex, (i + f + 0.5) / SKY_N, 0.0); vec3 c = s.rgb;
    if (s.a > 0.004) {
        if (kind > 4.5 && kind < 5.5) c += starPts(d) * min(s.a, v.ext.x) + starPts(d * 1.7) * max(s.a - v.ext.x, 0.0);   // the Milky Way is full of small ones
        else if (kind > 25.5 && kind < 26.5) c += starPts(d) * s.a * 0.625 + starPts(d * 1.6) * s.a * 0.375;   // Star Field: two depths of them
        else c += starPts(d) * s.a;
    }
    return c;
}
#endif
float voidAmt() { return v.misc.z; }   // 1 inside the loading box between levels
// the loading box: black, two layers of twinkling stars, a faint neon glow along the horizon
vec3 starSky(vec3 d) {
    vec3 c = vec3(0.004, 0.0, 0.018) + starPts(d);
    c += vec3(0.10, 0.20, 0.75) * exp(-abs(d.y + 0.02) * 18.0) * 0.55;   // a navy glow along the horizon (goochie)
    // drifting veils of nebula
    float nb = vnoise(vec2(d.x * 2.6 + d.z * 1.3, d.y * 3.1) + 3.0, 21) * 0.6 + vnoise(vec2(d.x * 6.0 - d.z, d.y * 7.0) + 9.0, 22) * 0.4;
    nb = smoothstep(0.5, 0.95, nb);
    c += mix(vec3(0.35, 0.08, 0.45), vec3(0.05, 0.30, 0.45), vnoise(vec2(d.x * 1.5, d.y * 1.5) + 17.0, 23)) * nb * 0.35;
    // goochie: galaxies. Spirals seen at a slant: a bright core and two arms winding out of it
    const vec3 GD[4] = vec3[4](vec3(-0.55, 0.30, -0.78), vec3(0.62, 0.18, -0.76), vec3(0.20, -0.42, -0.88), vec3(-0.35, -0.25, -0.90));
    const vec3 GC[4] = vec3[4](vec3(0.75, 0.55, 1.0), vec3(1.0, 0.65, 0.45), vec3(0.45, 0.80, 1.0), vec3(1.0, 0.55, 0.85));
    const float GS[4] = float[4](0.15, 0.10, 0.12, 0.07);
    for (int i = 0; i < 4; i++) {
        vec3 cn = normalize(GD[i]); float dd = dot(d, cn); if (dd < 0.8) continue;
        vec3 rx = normalize(cross(vec3(0.3, 1.0, 0.2), cn)), ry = cross(cn, rx);
        vec2 q = vec2(dot(d, rx), dot(d, ry)) / GS[i]; float tl = 0.45 + 0.12 * float(i);
        float ca = cos(0.6 + float(i)), sa = sin(0.6 + float(i)); q = vec2(q.x * ca - q.y * sa, (q.x * sa + q.y * ca) / tl);
        float r = length(q); if (r > 1.4) continue;
        float a = atan(q.y, q.x) - v.cam.w * 0.03;
        float arms = pow(0.5 + 0.5 * cos(2.0 * a + log(r + 0.03) * 5.5), 2.5);
        float dust = vnoise(q * 9.0 + float(i) * 5.0, 24 + i);
        float disc = exp(-r * 3.2) * (0.25 + 0.75 * arms) * (0.7 + 0.5 * dust);
        c += GC[i] * disc * 0.9 + vec3(1.0, 0.95, 0.85) * exp(-r * r * 40.0) * 1.3;
    }
    return c;
}
// goochie: cloud island's sky: bright, white and cloudy all round, soft heaps of cloud rolling past
float cloudyAmt() { return v.sun.x; }
vec3 cloudSky(vec3 d) {
    vec3 c = mix(vec3(0.93, 0.94, 0.99), vec3(0.62, 0.74, 0.96), smoothstep(-0.1, 0.8, d.y));
    float t = v.cam.w;
    for (int L = 0; L < 2; L++) {
        float sc = L == 0 ? 1.6 : 3.4;
        vec2 q = vec2(d.x / (abs(d.y + 0.25) + 0.35), d.y * 1.5) * sc + vec2(t * (L == 0 ? 0.015 : 0.03), float(L) * 7.0);
        float n = vnoise(q, 31 + L) * 0.6 + vnoise(q * 2.3, 33 + L) * 0.3 + vnoise(q * 5.1, 35 + L) * 0.1;
        float m = smoothstep(0.42, 0.7, n);
        vec3 cl = mix(vec3(0.82, 0.83, 0.93), vec3(1.0, 1.0, 1.0), smoothstep(0.5, 0.85, n));
        c = mix(c, cl, m * (L == 0 ? 0.85 : 0.6));
    }
    // goochie: storm (camF.w): heavy grey rain clouds, darker underneath
    float st = v.camF.w;
    if (st > 0.001) c = mix(c, c * mix(vec3(0.42, 0.45, 0.50), vec3(0.62, 0.65, 0.70), smoothstep(-0.1, 0.5, d.y)), st);
    return c;
}
#ifdef USE_SKYTEX
vec3 skyCol(vec3 d) {
    float u = uwAmt(), vd = voidAmt(), cy = cloudyAmt(); vec3 s = vec3(0.0);
    if (u < 0.999) s = sunsetSky(d);
    if (u > 0.001) s = mix(s, waterCol(d), u >= 0.999 ? 1.0 : u);
    if (cy > 0.001) s = mix(s, cloudSky(d), cy * (1.0 - u));   // (under water, cloudy means the title's night instead)
    return vd <= 0.001 ? s : mix(s, starSky(d), vd);
}
#endif
vec3 haze(vec3 d) {
    vec3 air = v.fogCol.rgb + sunTint() * pow(max(dot(d, sunDir()), 0.0), 12.0) * 0.45 * (1.0 - cloudyAmt()) * (1.0 - v.ext.y);
    float u = uwAmt(); vec3 h = u <= 0.001 ? air : mix(air, waterCol(d), u);
    return mix(h, vec3(0.004, 0.0, 0.018), voidAmt());
}
float fogAmt(float d) { return 1.0 - exp(-pow(d / v.fogCol.w, 2.2)); }
vec3 lights(vec3 rel, vec3 n) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb * a*a * (0.35 + 0.65*max(0.0, dot(n, d/max(l,1e-3)))); }
    return s;
}
