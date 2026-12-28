// shared by every shader: the view, noise, the sky, and the finishing touches every pixel gets
layout(set = 0, binding = 0) uniform View {
    mat4 vp;
    mat4 svp;       // the sun's view of the level, for the shadow map
    vec4 cam;       // xyz eye, w time
    vec4 camR;      // xyz right, w tan(half fov x)
    vec4 camU;      // xyz up, w tan(half fov y)
    vec4 camF;      // xyz forward, w level
    vec4 fog;       // x start, y end, zw picture size
    vec4 skyTop;    // rgb
    vec4 skyHor;    // rgb
    vec4 sun;       // xyz direction to the sun, w sky light
    vec4 sunCol;    // rgb
    vec4 sh;        // x one texel in uv, y one texel in meters, z 1 = turf without its stripes, for the self-test, w 1 = there is a picture of the shade in corners, -1 = this is the picture in the wet floor
    vec4 grass;     // x full density out to here, y blades end here, z amount (0 = off), w blade length scale
    vec4 press[8];  // balls and boots that bend the blades: xyz, w radius
    vec4 knock[4];  // where the mesh fence was hit: xyz, w how far it stands out there right now, toward the pitch
    vec4 bone[192]; // the reading man: three rows for each of his bones, from the bone's own space to the world
    vec4 volA;      // where the box of open sky starts, w how far off a surface to look it up
    vec4 volB;      // one over its size, w 1 = there is one
} U;
layout(set = 0, binding = 10) uniform sampler3D sky3;      // how much of the sky is seen from everywhere in the level, worked out once when it loads (open.comp)

uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float h01(uint v) { return float(pcg(v)) * (1.0 / 4294967296.0); }
float h21(vec2 t) { uvec2 q = uvec2(ivec2(floor(t)) + 32768); return h01(q.x * 73856093u ^ q.y * 19349663u); }
float vnoise(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(h21(i), h21(i + vec2(1, 0)), f.x), mix(h21(i + vec2(0, 1)), h21(i + vec2(1, 1)), f.x), f.y); }
float fbm(vec2 p) { return vnoise(p) * 0.55 + vnoise(p * 2.07 + 13.1) * 0.3 + vnoise(p * 4.13 + 7.7) * 0.15; }

vec3 lin(vec3 c) { return pow(c, vec3(2.2)); }      // colors are picked as they look, light is added up as it is
vec3 skyBase(vec3 d) { vec3 c = mix(lin(U.skyHor.rgb), lin(U.skyTop.rgb), pow(clamp(d.y, 0.0, 1.0), 0.55)) * 1.5; float s = max(dot(d, U.sun.xyz), 0.0); return c + U.sunCol.rgb * (pow(s, 10.0) * 0.045 + pow(s, 90.0) * 0.10); }
// what a shiny thing sees: the sky above, green ground below
bool under() { return abs(U.camF.w - 4.0) < 0.5; }                    // the skate park below the bridges. It rains there
bool hof() { return U.camF.w > 4.5; }                                    // the courtyard
bool favela() { return abs(U.camF.w - 2.0) < 0.5 || under(); }      // there the ground is concrete and brick, not grass
float open_(vec3 p) { float x = abs(p.x) + (vnoise(p.xz * 1.3) - 0.5) * 0.7 + (vnoise(p.xz * 5.0) - 0.5) * 0.25; return under() && p.y < 6.4 ? 1.0 - smoothstep(1.35, 1.75, x) * smoothstep(12.45, 12.05, x) : under() ? 1.0 : 0.0; }      // does the rain get here
// the open sky seen from p, and from it how much of its light falls on a surface looking along n: 1 on an open field, a half on an open wall
vec4 openAt(vec3 p) {
    vec3 q = (p - U.volA.xyz) * U.volB.xyz; if (under()) q.z = clamp(q.z, 0.041, 0.959);      // the bridges go on the same past the end of the box
    vec3 e = abs(q - 0.5); float k = U.volB.w * smoothstep(0.5, 0.46, max(e.x, e.z)) * smoothstep(1.0, 0.92, q.y); return mix(vec4(0.0, 0.5, 0.0, 0.5), textureLod(sky3, q, 0.0), k);
}
float skyOn(vec4 v, vec3 n) { return clamp(v.w + dot(v.xyz, n), 0.0, 1.0); }
float deckVis(vec3 p) { if (!under() || p.y > 6.4) return 1.0; float x = abs(p.x + U.sun.x * (6.4 - p.y) / U.sun.y); return 1.0 - smoothstep(1.45, 1.55, x) * smoothstep(12.25, 12.15, x); }      // and whether the sun gets past them, where the shadow map has ended
vec3 around(vec3 d, float rough) { if (under()) return mix(vec3(0.16, 0.155, 0.145), vec3(0.80, 0.84, 0.88), smoothstep(-0.05 - rough * 0.5, 0.12 + rough * 0.5, d.y)); return mix((favela() ? vec3(0.075, 0.065, 0.055) : vec3(0.045, 0.085, 0.025)) *(U.sunCol.r + 0.6), skyBase(vec3(d.x, max(d.y, 0.0), d.z)), smoothstep(-0.10 - rough * 0.5, 0.10 + rough * 0.5, d.y)); }
// the light that comes from everywhere: blue-white from above, green from the grass below
vec3 skyLight() { return (under() ? vec3(0.80, 0.85, 0.90) : hof() ? vec3(0.66, 0.79, 1.0) : vec3(0.62, 0.78, 1.0)) * U.sun.w; }
vec3 floorLight() { return (under() ? vec3(0.27, 0.27, 0.26) : hof() ? vec3(0.33, 0.32, 0.26) : favela() ? vec3(0.33, 0.28, 0.23) : vec3(0.25, 0.29, 0.17)) * U.sun.w; }
vec3 ambient(vec3 n) { return mix(floorLight(), skyLight(), n.y * 0.5 + 0.5); }
// the same where things stand in the way: what is missing from the sky comes back off walls and floor, which are darker themselves the deeper in you are
// under the bridges nearly all of the light comes back off the ground, most of it off the bright strips beside them: what looks down or towards the nearer
// opening gets more of it than what looks away, and up between the girders there is less. Without this they would all be one flat grey
float bounced(vec3 p, vec3 n) {
    if (!under() || p.y > 7.4) return 1.0; float a = abs(p.x), side = n.x * sign(p.x) * (exp(-max(12.2 - a, 0.0) * 0.28) - exp(-max(a - 1.5, 0.0) * 0.28)); float in_ = smoothstep(0.9, 1.6, a) * smoothstep(12.8, 12.1, a);
    return mix(1.0, max(1.0 + 0.65 * side - 0.15 * abs(n.x) - 0.10 * abs(n.z), 0.55) * (1.0 + 0.30 * max(-n.y, 0.0)) * (1.0 - 0.38 * smoothstep(6.35, 7.35, p.y)), in_ * smoothstep(1.5, 5.5, p.y) * step(n.y, 0.7));      // only up there: ramps and ledges are lit from everywhere
}
vec3 ambientAt(vec4 v, vec3 n) { float E = skyOn(v, n), o = clamp(v.w * 2.0, 0.0, 1.0); return skyLight() * E + (under() ? vec3(0.36, 0.34, 0.31) * U.sun.w : floorLight()) * (1.0 - E) * mix(0.42, 1.0, o); }

vec3 finish(vec3 c, vec3 p) {
    vec3 v = p - U.cam.xyz; float d = length(v), f = clamp((d - U.fog.x) / max(U.fog.y - U.fog.x, 1.0), 0.0, 1.0);
    return mix(c, skyBase(normalize(vec3(v.x, max(v.y, 0.0) + 0.02 * d, v.z))), f * f * 0.85);
}
vec3 screen(vec3 c) {      // light to picture: a film-like curve, straight in the shader that draws the thing. Nothing after this changes a color
    if (U.sh.w < -0.5) return c;      // the picture in the wet floor stays plain light, it is added to the floor's own
    c *= 0.47; c =(c * (2.51 * c + 0.03)) / (c * (2.43 * c + 0.59) + 0.14); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2));
}
