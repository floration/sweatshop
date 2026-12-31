// what every shader of the scene shares: the frame's numbers, the light, the sky and the haze over the basin
const int NL = 16;
layout(set = 0, binding = 0) uniform Frame {
    mat4 vp, sh[2];
    vec4 cam;    // w: time
    vec4 right;  // w: tan of half the width
    vec4 up;     // w: tan of half the height
    vec4 fwd;    // w: 3 is the studio
    vec4 sun;
    vec4 sunCol;
    vec4 lp[NL], lc[NL];
} g;
#ifdef FRAG
layout(set = 0, binding = 2) uniform sampler2DShadow shadowMap;
#endif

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

#ifdef FRAG
bool studio() { return g.fwd.w > 2.5; }
// the sky without its clouds; haze and reflections use it too
vec3 skyBase(vec3 d) {
    float h = clamp(d.y, 0., 1.), s = max(dot(d, g.sun.xyz), 0.);
    vec3 c = mix(vec3(.93, .74, .55), vec3(.42, .66, .68), smoothstep(.0, .28, h));
    c = mix(c, vec3(.10, .27, .42), smoothstep(.18, .95, h));
    c += g.sunCol.rgb * (pow(s, 6.) * .10 + pow(s, 48.) * .22);
    return c;
}
float shadowIn(int k, vec3 p, vec3 n, float push) {
    vec4 q = g.sh[k] * vec4(p + n * push, 1.);
    vec2 uv = q.xy * .5 + .5;
    float s = 0.;
    const float t = 1. / 2048.;
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            vec2 o = clamp(uv + vec2(x, y) * t * 1.1, t * 2., 1. - t * 2.);
            s += texture(shadowMap, vec3((o.x + float(k)) * .5, o.y, q.z - (k == 0 ? .0002 : .0007)));
        }
    return s / 9.;
}
float shadowAt(vec3 p, vec3 n) {
    vec4 a = g.sh[0] * vec4(p, 1.), b = g.sh[1] * vec4(p, 1.);
    float ea = max(abs(a.x), abs(a.y)), eb = max(abs(b.x), abs(b.y));
    float far_ = eb < .985 && b.z < 1. ? mix(shadowIn(1, p, n, .35), 1., smoothstep(.86, .985, eb)) : 1.;
    if (ea > .97) return far_;
    return mix(shadowIn(0, p, n, .05), far_, smoothstep(.80, .97, ea));
}
vec3 lightAt(vec3 p, vec3 n, float occ, out float sunK) {
    sunK = shadowAt(p, n);
    float hemi = .5 + .5 * n.y;
    vec3 c = g.sunCol.rgb * (max(dot(n, g.sun.xyz), 0.) * sunK * 1.55);
    c += mix(vec3(.30, .25, .20), vec3(.36, .47, .54), hemi) * occ * (studio() ? 1.3 : .92);
    for (int i = 0; i < NL; i++) {
        if (g.lp[i].w <= 0.) break;
        vec3 l = g.lp[i].xyz - p;
        float q = length(l), k = clamp(1. - q / g.lp[i].w, 0., 1.);
        c += g.lc[i].rgb * (k * k * (.35 + .65 * max(dot(n, l / max(q, .01)), 0.)));
    }
    return c;
}
vec3 haze(vec3 c, vec3 p) { // salt dust: thick low over the ground, thin up high
    if (studio()) return c;
    vec3 v = p - g.cam.xyz;
    float d = length(v);
    vec3 r = v / max(d, .01);
    const float H = 95.;
    float a = exp(-max(g.cam.y + 20., 0.) / H), t = r.y * d / H;
    float m = abs(t) > 1e-3 ? (1. - exp(-t)) / t : 1.;
    float k = 1. - exp(-d * (.00022 + .00085 * a * m));
    return mix(c, skyBase(normalize(vec3(r.x, max(r.y, .02), r.z))) * .92, min(k, .97));
}
#endif
