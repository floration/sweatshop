// what every shader of the scene shares: the frame's numbers, the light, the sky and the air
const int NL = 32;
layout(set = 0, binding = 0) uniform Frame {
    mat4 vp, sh[2];
    vec4 cam;    // w: time
    vec4 right;  // w: tan of half the width
    vec4 up;     // w: tan of half the height
    vec4 fwd;    // w: 3 is the studio
    vec4 sun;    // or the moon. w: how bright its disc is
    vec4 sunCol; // w: 1 is the moon
    vec4 lp[NL], lc[NL];
    vec4 pal[10]; // horizon away from and toward the sun, overhead, below, sun disc, cloud shade and lit, sunlight, bounce, top light
    vec4 wx[4];   // kind of clouds, thickness, shade they throw, lying snow | fog, level of the ground, wet, rain | rainbow, aurora, lightning, gloom | how many clouds, their level, night, wind
    vec4 tp, td, tc; // your flashlight or headlights. where, how far (0 off) | which way, edge of the cone | color, edge of its bright middle
} g;
float torchOn(vec3 p) { // how much of the flashlight arrives here
    if (g.tp.w <= 0.) return 0.;
    vec3 l = p - g.tp.xyz;
    float q = length(l);
    if (q >= g.tp.w) return 0.;
    float c = dot(l, g.td.xyz) / max(q, .01), s = smoothstep(g.td.w, g.tc.w, c), k = 1. - q / g.tp.w, far = q / g.tp.w;
    return (.25 * s + .75 * s * s + .5 * smoothstep(g.tc.w, 1., c)) * k * k / (1. + far * far * 14.) * smoothstep(.7, 2.2, q);
}
vec3 sway(vec3 p, float h) { // what grows gives way to the wind, the more the higher up it is
    float w = g.wx[3].w, t = g.cam.w * (.9 + .5 * w), a = sin(t * 1.1 + p.x * .11 + p.z * .07), b = sin(t * 3.7 + p.x * 1.3 + p.y * .9 + p.z * 1.7);
    return vec3(.8, -.08, .45) * (min(h, 14.) * .012 * (a + .6) * w + min(h, 1.) * .022 * b * w);
}
#ifdef FRAG
layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap;
layout(set = 0, binding = 3) uniform sampler3D grain; // 128 random numbers a side; one look into it is one noise()

float hash(vec3 p) {
    p = fract(p * vec3(.1031, .1030, .0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.x + p.y) * p.z);
}
float noise(vec3 p) {
    vec3 i = floor(p), f = p - i;
    f = f * f * (3. - 2. * f);
    return textureLod(grain, (i + f + .5) / 128., 0.).r;
}
float noise2(vec2 p, float layer) { return noise(vec3(p, layer * 7.)); }
float fbm(vec3 p) { return noise(p) * .5 + noise(p * 2.03 + 7.1) * .27 + noise(p * 4.1 + 3.7) * .15 + noise(p * 8.3) * .08; }

bool studio() { return g.fwd.w > 2.5; }
// ---- the sky of ggscapes, the landscape project next door: colors from a palette of ten, clouds of five kinds, fog, rainbow, northern lights
vec3 skyBase(vec3 d) { // without clouds or the disc of the sun; haze and reflections use it too
    float s = max(0., dot(d, g.sun.xyz)) * (1. - .7 * g.sunCol.w);
    vec3 hor = mix(g.pal[0].rgb, g.pal[1].rgb, pow(s, 2.5));
    vec3 c = d.y > 0. ? mix(hor, g.pal[2].rgb, smoothstep(0., .55, d.y)) : mix(hor, g.pal[3].rgb, smoothstep(0., .35, -d.y));
    return c + g.pal[1].rgb * vec3(1., .72, .5) * pow(s, 24.) * .4 * (1. - g.wx[2].w);
}
const float CS = 5.; // ggscapes' clouds are the size of a town; these hang over a country
vec2 drift() { return g.cam.xz / CS + vec2(3., 1.7) * g.cam.w * .22 * g.wx[3].w; }
float heap(vec2 p) { // how high the clouds reach here, 0 to 1 of their thickness
    bool big = g.wx[0].x > 1.5;
    p /= big ? 2.1 : 1.;
    float a = noise2(p / 150., 1.) * .58 + noise2(p / 62., 2.) * .28 + noise2(p / 26., 3.) * .14, th = mix(.74, .20, g.wx[3].x);
    float k = clamp((a - th) / (big ? .34 : .30), 0., 1.);
    return big ? k * k * (3. - 2. * k) : sqrt(k) * .95;
}
vec4 heaps(vec3 d, float far) { // puffs and towers: marched through. far: where something solid is in the way
    float y = g.cam.y / CS, lo = g.wx[3].y / CS, H = g.wx[0].y / CS, hi = lo + H, a, b;
    far /= CS;
    if (abs(d.y) < 1e-4) {
        if (y <= lo || y >= hi) return vec4(0);
        a = 0., b = 3000.;
    } else {
        float t0 = (lo - y) / d.y, t1 = (hi - y) / d.y;
        a = max(min(t0, t1), 0.), b = max(t0, t1);
    }
    float big = g.wx[0].x > 1.5 ? 1. : 0.;
    b = min(min(b, a + H * 5. + 320.), min(far, 4200.));
    if (b <= a) return vec4(0);
    const int N = 30;
    float ds = min((b - a) / float(N), (8. + H * .06) * (1. + a / 700.)), t = a + ds * hash(vec3(gl_FragCoord.xy, 3.)), T = 1., s = max(dot(d, g.sun.xyz), 0.);
    vec2 o = drift();
    float white = max(g.pal[6].r, max(g.pal[6].g, g.pal[6].b));
    vec3 lit = mix(g.pal[6].rgb, vec3(white), .45 * (1. - g.wx[2].w) * (1. - g.wx[3].z)) * 1.05, dark = mix(g.pal[5].rgb, lit, .10), sum = vec3(0), rim = g.pal[4].rgb * (pow(s, 10.) * .30 + pow(s, 80.) * .5) * (1. - g.wx[2].w);
    dark += vec3(.9, .95, 1.2) * g.wx[2].z * .8;
    for (int i = 0; i < N && T > .02; i++, t += ds) {
        vec3 p = vec3(d.x * t, y + d.y * t, d.z * t);
        float h = (p.y - lo) / H, top = heap(p.xz + o);
        if (top <= h || h <= 0.) continue;
        vec3 q = vec3(p.x + o.x, p.y, p.z + o.y);
        float n = noise(q / (27. + 21. * big)) * .55 + noise(q / (11. + 5. * big) + 7.) * .30 + noise(q / 4.6 + 3.) * .15 * smoothstep(900., 300., t);
        float den = clamp(((top - h) * 2.4 - (1. - n) * 1.75 + .42) * (2.2 + big), 0., 1.) * smoothstep(0., .05, h - .05 * n); // eaten away from outside, in lumps
        if (den <= 0.) continue;
        float over = heap(p.xz + o + g.sun.xz * 40.) - h - max(g.sun.y, 0.) * 40. / H, sun = exp(-2.4 * max(over, 0.));
        vec3 k = mix(dark, lit, clamp(sun * .60 + h * .45 + (n - .5) * .55, 0., 1.)) + rim * (1. - den) * sun;
        float al = (1. - exp(-den * ds * .075)) * exp(-t / 1700.);
        sum += k * al * T;
        T *= 1. - al;
    }
    return vec4(sum / max(1. - T, 1e-4), 1. - T);
}
vec4 thin(vec3 d, float far) { // wisps, ripples and the gray blanket have no height of their own
    if (abs(d.y) < .004) return vec4(0);
    float t = (g.wx[3].y - g.cam.y) / CS / d.y, s = max(dot(d, g.sun.xyz), 0.), am = g.wx[3].x;
    if (t <= 0. || t > far / CS) return vec4(0);
    vec2 p = drift() + d.xz * t;
    if (g.wx[0].x > 4.5) {
        float a = noise2(p / 210., 1.) * .5 + noise2(p / 90., 2.) * .3 + noise2(p / 34., 3.) * .14 + noise2(p / 12., 4.) * .06 * smoothstep(900., 200., t);
        vec3 k = mix(g.pal[5].rgb, g.pal[6].rgb, clamp(smoothstep(.24, .74, a) * .62 + .10, 0., 1.)) + g.pal[4].rgb * pow(s, 14.) * .16 * (1. - g.wx[2].w);
        k += vec3(.9, .95, 1.2) * g.wx[2].z * (.4 + a);
        return vec4(k, smoothstep(1. - am * 1.25, 1.24 - am * 1.25, a) * exp(-t / 3200.));
    }
    vec3 lit = g.pal[6].rgb + g.pal[4].rgb * (pow(s, 8.) * .16 + pow(s, 60.) * .25);
    if (g.wx[0].x > 3.5) {
        float w = noise2(p / 60., 3.), fine = 1. - smoothstep(900., 3000., t), a = (.5 + .5 * sin(p.x / 9. + p.y / 31. + 8. * w)) * .45 + noise2(p / vec2(12., 15.), 4.) * .55;
        float where = smoothstep(.86 - am * .62, 1.12 - am * .62, noise2(p / 260., 1.) * .6 + noise2(p / 95., 2.) * .4 + .12), k = mix(.45, smoothstep(.36, .68, a), fine);
        return vec4(mix(g.pal[5].rgb, lit, .45 + .55 * k), k * where * .92 * exp(-t / 3000.));
    }
    vec2 q = vec2(dot(p, vec2(.86, .51)), dot(p, vec2(-.51, .86)));
    q.y += 90. * noise2(q / 240., 5.);
    float a = noise2(q / vec2(360., 52.), 1.) * .50 + noise2(q / vec2(150., 19.), 2.) * .30 + noise2(q / vec2(70., 7.), 3.) * .20 * smoothstep(2500., 600., t), e = noise2(p / 350., 6.);
    return vec4(mix(g.pal[5].rgb, lit, .85), smoothstep(.66 - am * .42, 1. - am * .42, a * .72 + e * .36) * .80 * exp(-t / 3600.));
}
vec4 overcast(vec3 d, float far) { return g.wx[0].x < .5 ? vec4(0) : g.wx[0].x < 2.5 ? heaps(d, far) : thin(d, far); }
float clouded(vec3 p) { // less than 1 in the shadow of a cloud
    if (g.wx[0].z <= 0. || g.sun.y < .03) return 1.;
    float up = g.wx[3].y - p.y;
    if (up < 0.) return 1.;
    vec2 q = drift() + (p.xz - g.cam.xz + g.sun.xz * min(up / g.sun.y, 6000.)) / CS;
    float k = g.wx[0].x < 2.5 ? smoothstep(.05, .55, heap(q)) : smoothstep(.35, .65, noise2(q / 120., 1.) * .6 + noise2(q / 50., 2.) * .4) * g.wx[3].x;
    return 1. - g.wx[0].z * k;
}
vec3 rainbow(vec3 d) {
    if (g.wx[2].x <= 0. || g.sun.y < -.03) return vec3(0);
    float a = acos(clamp(-dot(d, g.sun.xyz), -1., 1.)) * 57.29578;
    vec3 c = vec3(0);
    for (int two = 0; two < 2; two++) {
        float x = two == 0 ? (a - 39.6) / 3.4 : (54.4 - a) / 5.; // 0 violet, 1 red. The second one is the other way round
        vec3 k = vec3(exp(-pow((x - .80) / .17, 2.)) + .35 * exp(-pow((x - .12) / .10, 2.)), exp(-pow((x - .55) / .17, 2.)), exp(-pow((x - .26) / .15, 2.)));
        c += k * (two == 0 ? .25 : .07);
    }
    return (c + .035 * smoothstep(40.5, 34., a)) * g.wx[2].x * smoothstep(-.30, .04, d.y);
}

// ---- light
float shadowIn(int k, vec3 p, vec3 n, float push) {
    vec4 q = g.sh[k] * vec4(p + n * push, 1.);
    vec2 uv = q.xy * .5 + .5;
    float s = 0.;
    const float t = 1. / 2048.;
    for (int j = 0; j < 4; j++) { // each look already blends four texels
        vec2 o = clamp(uv + (vec2(j & 1, j >> 1) - .5) * t * 1.9, t * 2., 1. - t * 2.);
        s += texture(shadowMap, vec3((o.x + float(k)) * .5, o.y, q.z - (k == 0 ? .0002 : .0007)));
    }
    return s * .25;
}
float shadowAt(vec3 p, vec3 n) {
    vec4 a = g.sh[0] * vec4(p, 1.);
    float ea = max(abs(a.x), abs(a.y));
    if (ea < .80) return shadowIn(0, p, n, .05);
    vec4 b = g.sh[1] * vec4(p, 1.);
    float eb = max(abs(b.x), abs(b.y));
    float far_ = eb < .985 && b.z < 1. ? mix(shadowIn(1, p, n, .35), 1., smoothstep(.86, .985, eb)) : 1.;
    if (ea > .97) return far_;
    return mix(shadowIn(0, p, n, .05), far_, smoothstep(.80, .97, ea));
}
vec3 ambient(float up) { // what the sky and the ground throw back
    if (studio()) return mix(vec3(.30, .25, .20), vec3(.36, .47, .54), up) * 1.3;
    return mix(g.pal[8].rgb, g.pal[9].rgb, up) + vec3(.55, .6, .8) * g.wx[2].z * up;
}
vec3 lamps(vec3 p, vec3 n) {
    vec3 c = vec3(0);
    for (int i = 0; i < NL; i++) {
        if (g.lp[i].w <= 0.) break;
        vec3 l = g.lp[i].xyz - p;
        float q2 = dot(l, l);
        if (q2 >= g.lp[i].w * g.lp[i].w) continue;
        float q = sqrt(q2), k = 1. - q / g.lp[i].w;
        c += g.lc[i].rgb * (k * k * (.35 + .65 * max(dot(n, l / max(q, .01)), 0.)));
    }
    float t = torchOn(p);
    if (t > 0.) c += g.tc.rgb * (t * (.10 + .90 * max(dot(n, normalize(g.tp.xyz - p)), 0.)));
    return c;
}
vec3 lampLight = vec3(0); // what the last lightAt got from lamps, for what shines
vec3 lightAt(vec3 p, vec3 n, float occ, out float sunK) {
    sunK = dot(n, g.sun.xyz) > 0. ? shadowAt(p, n) * (studio() ? 1. : clouded(p)) : 0.;
    lampLight = lamps(p, n);
    return g.sunCol.rgb * (max(dot(n, g.sun.xyz), 0.) * sunK * 1.55) + ambient(.5 + .5 * n.y) * occ + lampLight;
}
float settled(float up, vec2 p) { // how much of this spot lies under snow
    float s = g.wx[0].w;
    if (s <= 0.) return 0.;
    float n = noise2(p / 9., 61.) * .6 + noise2(p / 2.3, 62.) * .4, lies = smoothstep(mix(.96, .30, s), mix(1., .62, s), up) * s;
    return smoothstep(n - .16, n + .16, lies * 1.55 - .16);
}
float fogAt(vec3 r, float d) { // thick low over the ground, thin up high, in patches
    const float H = 130.;
    float a = exp(-max(g.cam.y - g.wx[1].y, -40.) / H), t = clamp(r.y * d / H, -5., 60.);
    float m = abs(t) > 1e-3 ? (1. - exp(-t)) / t : 1.;
    float patchy = .7 + .6 * noise2((g.cam.xz + r.xz * min(d, 260.)) / 90. + vec2(.05, .03) * g.cam.w, 41.);
    return 1. - exp(-d * (.000075 + (.00007 + g.wx[1].x * g.wx[1].x * .019 * patchy) * a * m));
}
vec3 haze(vec3 c, vec3 p) {
    if (studio()) return c;
    vec3 v = p - g.cam.xyz;
    float d = length(v);
    vec3 r = v / max(d, .01);
    vec3 air = skyBase(normalize(vec3(r.x, max(r.y * .6, .01), r.z)));
    return mix(c, air, min(fogAt(r, d), .985));
}
#endif
