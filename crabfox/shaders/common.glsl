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
} v;

uint hashu(uvec3 p) { uint h = p.x*0x27d4eb2du ^ p.y*0x165667b1u ^ p.z*0x9e3779b1u; h ^= h>>15; h *= 0x85ebca6bu; h ^= h>>13; h *= 0xc2b2ae35u; h ^= h>>16; return h; }
float hash(ivec3 p) { return float(hashu(uvec3(p)) >> 8) / 16777216.0; }
float vnoise(vec2 p, int sd) {
    ivec2 i = ivec2(floor(p)); vec2 f = p - vec2(i); f = f*f*(3.0-2.0*f);
    float a = hash(ivec3(i.x, i.y, sd)), b = hash(ivec3(i.x+1, i.y, sd)), c = hash(ivec3(i.x, i.y+1, sd)), d = hash(ivec3(i.x+1, i.y+1, sd));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}

// the sun sits on the vanishing point, half sunk into the sea
vec3 sunDir() { return normalize(vec3(0.0, 0.055, -1.0)); }

float uwAmt() { return v.misc.y; }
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
    return c * (1.0 - 0.58 * darkAmt());   // the pillar level: deeper, darker water
}

vec3 sunsetSky(vec3 d) {
    float h = d.y;
    vec3 hor = v.fogCol.rgb, zen = v.skyTop.rgb;
    vec3 c = mix(hor, zen, smoothstep(0.0, 0.5, h));
    c += vec3(1.0, 0.42, 0.30) * exp(-abs(h)*16.0) * 0.30;
    vec3 sd = sunDir(); float a = dot(d, sd);
    c += vec3(1.0, 0.50, 0.25) * pow(max(a, 0.0), 30.0) * 0.55;
    float R = 0.12, ang = acos(clamp(a, -1.0, 1.0));
    if (ang < R + 0.01) {   // the disc, with bands cut through its lower half that slide down
        float k = (sd.y - d.y) / R;
        vec3 sc = mix(vec3(1.0, 0.93, 0.50), vec3(1.0, 0.32, 0.50), clamp(0.45 + k*0.6, 0.0, 1.0));
        float cut = 0.0;
        if (k > 0.0) { float s = fract(k * 5.0 - v.cam.w * 0.35); if (s < 0.12 + k*0.40) cut = 1.0; }
        float edge = smoothstep(R, R - 0.006, ang);
        c = mix(c, sc * 1.7, edge * (1.0 - cut));
    }
    if (h > 0.0) {   // long thin clouds
        float ih = 1.0 / (h + 0.06);
        vec2 q = vec2(d.x * ih * 0.9 + v.cam.w * 0.004, ih * 0.5);
        float n = vnoise(q * vec2(1.0, 7.0), 7) * 0.65 + vnoise(q * vec2(2.7, 15.0), 8) * 0.35;
        float m = smoothstep(0.55, 0.78, n) * smoothstep(0.0, 0.08, h) * (1.0 - smoothstep(0.35, 0.7, h));
        vec3 cl = mix(vec3(0.55, 0.22, 0.42), vec3(1.0, 0.55, 0.45), pow(max(a, 0.0), 6.0));
        c = mix(c, cl, m * 0.75);
    }
    return c;
}
float voidAmt() { return v.misc.z; }   // 1 inside the loading box between levels
// the loading box: black, two layers of twinkling stars, a faint neon glow along the horizon
vec3 starSky(vec3 d) {
    vec3 c = vec3(0.004, 0.0, 0.018);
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
    c += vec3(0.10, 0.20, 0.75) * exp(-abs(d.y + 0.02) * 18.0) * 0.55;   // a navy glow along the horizon (goochie)
    return c;
}
vec3 skyCol(vec3 d) {
    float u = uwAmt(), vd = voidAmt(); vec3 s;
    if (u >= 0.999) s = waterCol(d);
    else if (u <= 0.001) s = sunsetSky(d);
    else s = mix(sunsetSky(d), waterCol(d), u);
    return vd <= 0.001 ? s : mix(s, starSky(d), vd);
}
vec3 haze(vec3 d) {
    vec3 air = v.fogCol.rgb + vec3(1.0, 0.45, 0.25) * pow(max(dot(d, sunDir()), 0.0), 12.0) * 0.45;
    float u = uwAmt(); vec3 h = u <= 0.001 ? air : mix(air, waterCol(d), u);
    return mix(h, vec3(0.004, 0.0, 0.018), voidAmt());
}
float fogAmt(float d) { return 1.0 - exp(-pow(d / v.fogCol.w, 2.2)); }
vec3 lights(vec3 rel, vec3 n) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l/v.lp[i].w); s += v.lc[i].rgb * a*a * (0.35 + 0.65*max(0.0, dot(n, d/max(l,1e-3)))); }
    return s;
}
