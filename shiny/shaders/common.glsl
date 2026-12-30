// shared by every scene shader: the frame constants and the jeweler's studio that metal and stones reflect
layout(set = 0, binding = 0) uniform U { mat4 vp; mat4 shadow; vec4 cam; vec4 camR; vec4 camU; vec4 camF; vec4 sun; vec4 misc; vec4 lamp; vec4 tab; vec4 wt; vec4 wb; vec4 vn; vec4 fl; } u;   // the last four: see wall.glsl

float hash1(vec3 p) { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
vec3 hash3(vec3 p) { return vec3(hash1(p), hash1(p + 17.3), hash1(p + 41.7)); }
float vnoise(vec3 p) {
    vec3 i = floor(p), f = fract(p); f = f * f * (3. - 2. * f);
    return mix(mix(mix(hash1(i), hash1(i + vec3(1, 0, 0)), f.x), mix(hash1(i + vec3(0, 1, 0)), hash1(i + vec3(1, 1, 0)), f.x), f.y),
               mix(mix(hash1(i + vec3(0, 0, 1)), hash1(i + vec3(1, 0, 1)), f.x), mix(hash1(i + vec3(0, 1, 1)), hash1(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float softRect(vec3 d, vec3 a, vec2 h, float s, float bar) {
    float z = dot(d, a); if (z <= 0.02) return 0.;
    vec3 r = normalize(cross(vec3(0, 1, 0), a)), t = cross(a, r); vec2 p = vec2(dot(d, r), dot(d, t)) / z; vec2 q = abs(p) - h;
    float w = 1. - smoothstep(-s, s, max(q.x, q.y));
    float b = max(1. - smoothstep(.02, .02 + s, abs(p.x)), 1. - smoothstep(.02, .02 + s, abs(p.y)));
    return w * (1. - bar * b);
}
// a dim workshop: a paned window up left, a warm bench lamp up right, a cool strip light behind, and a card of light overhead
vec3 env(vec3 d, float r) {
    float s = .02 + r * .8, k = 1. / (1. + r * 1.5);
    vec3 c = mix(vec3(.050, .032, .022), vec3(.17, .16, .165), smoothstep(-.5, .9, d.y));
    c += vec3(3.3, 3.8, 4.4) * softRect(d, normalize(vec3(-.75, .62, .60)), vec2(.50, .42), s, .85 * clamp(1. - r * 2.5, 0., 1.)) * k;
    c += vec3(6.5, 4.6, 2.7) * softRect(d, normalize(vec3(.80, .66, .30)), vec2(.24, .24), s, 0.) * k;
    c += vec3(1.7, 2.0, 2.5) * softRect(d, normalize(vec3(.10, .42, -.90)), vec2(1.1, .10), s, 0.) * k;
    c += vec3(2.3, 2.2, 2.0) * softRect(d, normalize(vec3(.05, .99, .12)), vec2(.45, .30), s, 0.) * k;
    return c;
}
// what a stone sees: the same room, plus the little lights that make it scintillate, minus the head of whoever is looking
// misc.w picks the light in the cut lab: 0 the workshop, 1 daylight, 2 candles, 3 a map of where the light came from, 4 a black light
vec3 envGem(vec3 d, vec3 toEye) {
    int mode = int(u.misc.w + .5); float head = mix(1., .25, smoothstep(.93, .985, dot(d, toEye)));
    if (mode == 3) { float e = dot(d, toEye); return e > .966 ? vec3(.05, .16, 1.) : e > .707 ? vec3(1.1, .07, .05) : e > .0 ? vec3(.05, .62, .14) : vec3(.012); }
    if (mode == 1) {
        vec3 c = mix(vec3(.13, .12, .10), mix(vec3(1.25, 1.35, 1.45), vec3(.50, .85, 1.55), smoothstep(.1, 1., d.y)), smoothstep(-.06, .10, d.y));
        c *= mix(.55, 1.25, smoothstep(.35, .65, vnoise(d * 3.2 + 4.))); c += vec3(26., 24., 20.) * smoothstep(.985, .993, dot(d, normalize(vec3(-.42, .78, .46)))); return c * head;
    }
    if (mode == 4) return (vec3(.030, .010, .085) + vec3(.55, .12, 2.3) * (softRect(d, normalize(vec3(-.5, .8, .3)), vec2(.75, .07), .03, 0.) + softRect(d, normalize(vec3(.6, .7, .2)), vec2(.75, .07), .03, 0.))) * head;
    if (mode == 2) {
        vec3 c = mix(vec3(.045, .024, .014), vec3(.34, .20, .12), smoothstep(-.4, .9, d.y)); vec3 q = d * 6.; vec3 i = floor(q); float h = hash1(i + 11.); float t = length(fract(q) - .5 - (hash3(i + 5.) - .5) * .5);
        return (c + step(.52, h) * smoothstep(.20, .06, t) * smoothstep(-.15, .15, d.y) * vec3(17., 9.5, 3.8) * (.6 + .8 * fract(h * 91.))) * head;
    }
    vec3 c = env(d, .03);
    vec3 q = d * 5.; vec3 i = floor(q); float h = hash1(i + 3.); vec3 o = (hash3(i) - .5) * .5; float t = length(fract(q) - .5 - o);
    c += step(.80, h) * smoothstep(.17, .05, t) * smoothstep(-.1, .3, d.y) * mix(vec3(9., 7., 5.), vec3(6., 8., 10.), fract(h * 57.)) * .8;
    return c * head;
}
vec3 heatGlow(float t) { return vec3(3.4, .62, .07) * t * t * 1.4 + vec3(2.4, 1.7, .8) * smoothstep(.65, 1., t) * 1.6; }
