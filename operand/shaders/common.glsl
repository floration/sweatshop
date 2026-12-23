// what every shader of the scene shares: the frame's numbers, the way up on each world, and the light
const int NL = 16;
layout(set = 0, binding = 0) uniform Frame {
    mat4 vp, sh;
    vec4 cam;    // w: time
    vec4 right;  // w: tan of half the width
    vec4 up;     // w: tan of half the height
    vec4 fwd;    // w: world shape: 0 planet, 1 torus, 2 halo, 3 the studio
    vec4 sun;    // w: how far the sky has turned
    vec4 sunCol;
    vec4 air;    // w: how much of it there is
    vec4 geo;    // R, r, W, water
    vec4 low, mid, top, cliff, wat; // land; low.w height, wat.w lava, mid.w show how fertile the soil is
    vec4 misc;   // x: which half of the shadow map, y: no shadows, z: danger
    vec4 lp[NL], lc[NL];
} g;
#ifdef FRAG
layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap;
layout(set = 0, binding = 3) uniform sampler2D skyMap;
#endif

vec3 upAt(vec3 p) {
    if (g.fwd.w > 2.5) return vec3(0, 1, 0);
    if (g.fwd.w < .5) return normalize(p);
    float q = max(length(p.xz), 1e-3);
    if (g.fwd.w > 1.5) return vec3(-p.x / q, 0, -p.z / q);
    return normalize(vec3(p.x - p.x / q * g.geo.x, p.y, p.z - p.z / q * g.geo.x));
}
float hash(vec3 p) {
    p = fract(p * vec3(.1031, .1030, .0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.x + p.y) * p.z);
}
float noise(vec3 p) {
    vec3 i = floor(p), f = p - i;
    f = f * f * (3. - 2. * f);
    return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float fbm(vec3 p) { return noise(p) * .5 + noise(p * 2.03 + 7.1) * .27 + noise(p * 4.1 + 3.7) * .15 + noise(p * 8.3) * .08; }

// 1: the sun is up here, 0: night
float dayAt(vec3 p, vec3 up) {
    if (g.fwd.w > 2.5) return 1.;
    float e = dot(up, g.sun.xyz), k = smoothstep(-.10, .20, e);
    if (g.fwd.w > 1.5) { // the far side of the ring stands in the way
        float q = max(dot(g.sun.xz, g.sun.xz), 1e-4), t = -2. * dot(p.xz, g.sun.xz) / q, y = p.y + t * g.sun.y;
        k *= smoothstep(g.geo.z * .5 - 8., g.geo.z * .5 + 14., abs(y));
        k = max(k, .0);
    }
    return k;
}
#ifdef FRAG
vec2 skyUv(vec3 d) {
    float c = cos(g.sun.w), s = sin(g.sun.w);
    d = vec3(d.x * c - d.z * s, d.y, d.x * s + d.z * c);
    return vec2(atan(d.x, -d.z) / 6.2831853 + .5, .5 - asin(clamp(d.y, -1., 1.)) / 3.14159265);
}
vec3 airGlow(vec3 d, vec3 up, float day) { // the light of the air itself
    float e = dot(d, up), rim = pow(1. - clamp(abs(e), 0., 1.), 3.), s = max(dot(d, g.sun.xyz), 0.);
    float low = 1. - smoothstep(.0, .55, abs(dot(up, g.sun.xyz)));
    vec3 c = g.air.rgb * (.16 + .55 * rim) + g.sunCol.rgb * (pow(s, 12.) * .30 + pow(s, 90.) * .5);
    c = mix(c, c * vec3(1.35, .72, .45), low * (.35 + .65 * s) * .8);
    return c * g.air.w * (day * .95 + .05);
}
float shadowAt(vec3 p, vec3 n) {
    if (g.misc.y > .5) return 1.;
    vec4 q = g.sh * vec4(p + n * .10, 1.);
    if (any(greaterThan(abs(q.xy), vec2(.985))) || q.z > 1.) return 1.;
    vec2 uv = q.xy * .5 + .5;
    float s = 0.;
    const float t = 1. / 2048.;
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            vec2 o = clamp(uv + vec2(x, y) * t * 1.1, t * 2., 1. - t * 2.);
            s += texture(shadowMap, vec3((o.x + g.misc.x) * .5, o.y, q.z - .0009));
        }
    s /= 9.;
    float edge = max(abs(q.x), abs(q.y));
    return mix(s, 1., smoothstep(.85, .985, edge));
}
// light on a matte surface
vec3 lightAt(vec3 p, vec3 n, vec3 up, float occ, out float sunK) {
    float day = dayAt(p, up), nl = max(dot(n, g.sun.xyz), 0.);
    sunK = day * shadowAt(p, n);
    vec3 dir = p - g.cam.xyz;
    float dl = length(dir), hemi = .5 + .5 * dot(n, up);
    vec3 warm = mix(g.sunCol.rgb * vec3(1., .62, .36), g.sunCol.rgb, smoothstep(.0, .45, dot(up, g.sun.xyz)));
    vec3 c = warm * (nl * sunK * 1.62);
    vec3 skyc = mix(vec3(.17, .19, .27), g.air.rgb * .34 + vec3(.17), day), gnd = mix(vec3(.10, .10, .12), g.mid.rgb * .5 + .08, day);
    c += mix(gnd, skyc, hemi) * occ * (g.fwd.w > 2.5 ? 1.2 : 1.);
    // the commander's lamp, for the night side
    float lamp = max(dot(n, -dir / max(dl, .01)), 0.) * .75 + .25;
    c += vec3(.62, .66, .74) * lamp * (1. - day) * .62 / (1. + dl * dl * .00025);
    for (int i = 0; i < NL; i++) {
        if (g.lp[i].w <= 0.) break;
        vec3 l = g.lp[i].xyz - p;
        float q = length(l), k = clamp(1. - q / g.lp[i].w, 0., 1.);
        c += g.lc[i].rgb * (k * k * (.35 + .65 * max(dot(n, l / max(q, .01)), 0.)));
    }
    return c;
}
vec3 haze(vec3 c, vec3 p, vec3 up) {
    if (g.fwd.w > 2.5) return c;
    vec3 v = p - g.cam.xyz;
    float d = length(v);
    vec3 cu = upAt(g.cam.xyz);
    float day = dayAt(g.cam.xyz, cu), far_ = g.fwd.w > 1.5 ? .0014 : .0026, k = (1. - exp(-d * far_)) * g.air.w;
    vec3 a = g.air.rgb * (.55 * day + .05) + g.sunCol.rgb * pow(max(dot(v / d, g.sun.xyz), 0.), 8.) * .2 * day;
    return mix(c, a, k);
}
vec3 veil(vec3 c, float seen, float known) { // what nobody of yours is looking at, or ever has
    float l = dot(c, vec3(.3, .55, .15));
    vec3 old = mix(vec3(l), c, .45) * .42, dark = mix(vec3(l) * vec3(.10, .115, .15), vec3(.012, .014, .02), .35);
    return mix(mix(dark, old, known), c, seen);
}
#endif
