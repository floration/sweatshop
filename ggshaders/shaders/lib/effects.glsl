//# module fx
// Things drawn in the air: particles, fire and energy, liquids, signals, and light and fog over a scene.
// Colors come out premultiplied: alpha 0 only adds light.

const float FXPI = 3.14159265;
const float FXTAU = 6.2831853;

float fxHash(vec2 q) { return fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453); }
float fxHash12(vec2 q) { vec3 a = fract(vec3(q.xyx) * 0.1031); a += dot(a, a.yzx + 33.33); return fract((a.x + a.y) * a.z); }
float fxHash13(vec3 q) { q = fract(q * 0.1031); q += dot(q, q.zyx + 31.32); return fract((q.x + q.y) * q.z); }
float fxNoise(vec2 q) {
    vec2 i = floor(q), f = fract(q);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(fxHash12(i), fxHash12(i + vec2(1.0, 0.0)), f.x), mix(fxHash12(i + vec2(0.0, 1.0)), fxHash12(i + vec2(1.0, 1.0)), f.x), f.y);
}
float fxFbm(vec2 q, int n) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < n; i++) { s += fxNoise(q) * a; a *= 0.5; q = mat2(1.6, 1.2, -1.2, 1.6) * q + 7.3; }
    return s;
}
// noise with its slope: x value, yz slope
vec3 fxNd(vec2 q) {
    vec2 i = floor(q), f = q - i, u = f * f * (3.0 - 2.0 * f), du = 6.0 * f * (1.0 - f);
    float a = fxHash12(i), b = fxHash12(i + vec2(1.0, 0.0)), c = fxHash12(i + vec2(0.0, 1.0)), d = fxHash12(i + vec2(1.0, 1.0)), k = a - b - c + d;
    return vec3(a + (b - a) * u.x + (c - a) * u.y + k * u.x * u.y, du * (vec2(b - a, c - a) + k * u.yx));
}
vec3 fxFd(vec2 q) {
    vec3 a = fxNd(q), b = fxNd(q * 2.03 + 7.1), c = fxNd(q * 4.1 + 3.7);
    return vec3(a.x * 0.55 + b.x * 0.3 + c.x * 0.15, a.yz * 0.55 + b.yz * 0.61 + c.yz * 0.61);
}
// clay lit by one warm lamp at the top left
const vec3 FXLAMP = vec3(-0.505, 0.615, 0.606);
vec3 fxLit(vec3 alb, vec3 nn, float gloss, float spec) {
    nn = normalize(nn);
    float dif = max(dot(nn, FXLAMP), 0.0);
    vec3 amb = mix(vec3(0.17, 0.12, 0.15), vec3(0.34, 0.31, 0.35), clamp(0.5 + 0.5 * nn.y, 0.0, 1.0));
    vec3 c = alb * (amb + vec3(1.42, 1.27, 1.05) * dif);
    return c + vec3(1.0, 0.92, 0.78) * spec * pow(max(dot(nn, normalize(FXLAMP + vec3(0.0, 0.0, 1.0))), 0.0), gloss);
}
vec2 fxPix(vec2 q) { return floor((q + 0.5 * vec2(res.x / res.y, 1.0)) / px); }
float fxIgn(vec2 q) { return fract(52.9829189 * fract(dot(q, vec2(0.06711056, 0.00583715)))); }
float fxBayer(vec2 q) {
    const float B[16] = float[16](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0, 3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);
    ivec2 i = ivec2(mod(q, 4.0));
    return (B[i.y * 4 + i.x] + 0.5) / 16.0;
}
float fxPhase(float c, float g) { float g2 = g * g; return (1.0 - g2) / (12.566371 * pow(max(1.0 + g2 - 2.0 * g * c, 1e-4), 1.5)); }
// the sun as seen from the camera: x right, y up, z towards the eye
vec3 fxSunView() { return normalize(vec3(dot(sunDir, camRight), dot(sunDir, camUp), -dot(sunDir, camFwd)) + vec3(0.0, 0.0, 1e-4)); }
float fxFade() { return clamp(1.0 - gAge, 0.0, 1.0); }

// ==================================================== sprites

//# node soft_dot | Soft dot | Sprites | hangtown
//# about A round light that fades softly to its edge.
//# use sprite
//# knob bright Brightness 0 6 1.5
//# knob sharp Sharpness 0.5 8 2
//# knob cover Covers_what_is_behind 0 1 0
//# color tint Color 1 0.7 0.35
vec4 soft_dot(vec3 p, float bright, float sharp, float cover, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float r = dot(u, u);
    float a = pow(max(1.0 - r, 0.0), sharp) * fxFade();
    return vec4(tint * a * bright, a * cover);
}

//# node streak | Streak | Sprites | hangtown
//# about A thin line of light, for sparks, rain and tracers.
//# use sprite
//# knob wide Width 0.02 1 0.12
//# knob len Length 0.1 1 0.9
//# knob ang Angle 0 1 0
//# knob bright Brightness 0 6 1.8
//# knob cover Covers_what_is_behind 0 1 0
//# color tint Color 1 0.78 0.4
vec4 streak(vec3 p, float wide, float len, float ang, float bright, float cover, vec3 tint) {
    vec2 u = turn(p.xy, ang * FXTAU) * 2.0 / vec2(wide, len);
    float a = max(1.0 - u.x * u.x, 0.0) * smoothstep(1.0, 0.5, abs(u.y)) * fxFade();
    return vec4(tint * a * bright, a * cover);
}

//# node soft_ring | Growing ring | Sprites | grap
//# about A soft ring that grows and fades as it gets older.
//# use sprite
//# knob from Size_at_the_start 0.05 1 0.45
//# knob thick Thickness 0.05 1 0.35
//# knob bright Brightness 0 5 1.3
//# knob cover Covers_what_is_behind 0 1 0
//# color tint Color 0.5 0.85 1
vec4 soft_ring(vec3 p, float from, float thick, float bright, float cover, vec3 tint) {
    float d = length(p.xy * 2.0) / mix(from, 1.0, sqrt(clamp(gAge, 0.0, 1.0)));
    float a = smoothstep(1.0 - thick, 1.0 - thick * 0.343, d) * (1.0 - smoothstep(1.0 - thick * 0.286, 1.0, d)) * fxFade();
    return vec4(tint * a * bright, a * cover);
}

//# node bead | Shiny bead | Sprites | multiplayer64
//# about A small lit ball with a highlight, like a bead or a pellet.
//# use sprite
//# knob size Size 0.1 1 0.8
//# knob dark Shadow_side 0 1 0.3
//# knob shine Highlight 0 2 0.55
//# knob gloss Highlight_sharpness 2 80 14
//# color tint Color 0.85 0.2 0.15
vec4 bead(vec3 p, float size, float dark, float shine, float gloss, vec3 tint) {
    vec2 u = p.xy * 2.0 / size;
    float r = dot(u, u);
    if (r >= 1.0) return vec4(0.0);
    vec3 n = vec3(u, sqrt(1.0 - r));
    float l = clamp(dot(n, normalize(vec3(-0.45, 0.65, 0.62))), 0.0, 1.0);
    float a = clamp((1.0 - sqrt(r)) * 0.5 * size / px, 0.0, 1.0) * (1.0 - smoothstep(0.75, 1.0, gAge));
    return vec4((tint * (dark + (1.0 - dark) * l) + vec3(1.0, 0.945, 0.873) * shine * pow(l, gloss)) * a, a);
}

//# node chunky_blob | Chunky blob | Sprites | murk
//# about A round blob made of a few big square pixels, lighter on top.
//# use sprite
//# knob grid Pixels_across 3 24 6 1
//# knob hi Lighter_on_top 0 1 0.12
//# knob lo Darker_below 0 1 0.18
//# color tint Color 0.55 0.5 0.42
vec4 chunky_blob(vec3 p, float grid, float hi, float lo, vec3 tint) {
    vec2 g = (floor((p.xy + 0.5) * grid) + 0.5) / grid * 2.0 - 1.0;
    float limit = 0.95 * mix(1.0, 0.15, clamp(gAge, 0.0, 1.0));
    if (dot(g, g) > limit || max(abs(p.x), abs(p.y)) > 0.5) return vec4(0.0);
    float sh = g.y > 0.3 ? 1.0 + hi : (g.y < -0.4 ? 1.0 - lo : 1.0);
    return vec4(tint * sh, 1.0);
}

//# node smoke_puff | Smoke puff | Sprites | awalk
//# about A soft ragged puff of tire smoke or dust.
//# use sprite
//# knob rough Raggedness 0 2 0.9
//# knob detail Detail 0.5 8 2.4
//# knob dens Thickness 0 1 0.75
//# knob grow Growth 0 1 0.35
//# color tint Color 0.62 0.61 0.6
vec4 smoke_puff(vec3 p, float rough, float detail, float dens, float grow, vec3 tint) {
    vec2 u = p.xy * 2.0 / mix(1.0 - grow, 1.0, clamp(gAge, 0.0, 1.0));
    float n = fbm(vec3(u * detail * 0.5 + gSeed * 37.0, gAge * 0.7 + gSeed * 7.0), 4);
    float a = (1.0 - smoothstep(0.15, 1.0, length(u) + (n - 0.5) * rough)) * dens * fxFade();
    a *= 1.0 - smoothstep(0.42, 0.5, length(p.xy));
    vec3 c = tint * (0.82 + 0.32 * clamp(0.5 + 0.5 * u.y, 0.0, 1.0));
    return vec4(c * a, a);
}

//# node flame_puff | Flame puff | Sprites | awalk
//# about One lick of exhaust flame, white in the middle and colored outside.
//# use sprite
//# knob soft Softness 0.5 5 1.5
//# knob core Hot_middle 0 1 0.6
//# knob bright Brightness 0 8 2.5
//# color tint Color 1 0.38 0.06
//# color hot Hot_color 1 0.95 0.9
vec4 flame_puff(vec3 p, float soft, float core, float bright, vec3 tint, vec3 hot) {
    float r = length(p.xy) * 2.0 / mix(1.0, 0.45, clamp(gAge, 0.0, 1.0));
    float a = pow(max(1.0 - r, 0.0), soft) * fxFade();
    vec3 c = mix(tint, hot, (1.0 - smoothstep(0.0, max(core, 0.001), r)) * fxFade()) * bright;
    return vec4(c * a, 0.0);
}

//# node hot_spark | Hot spark | Sprites | crabfox
//# about A colored glow with a tiny white hot middle.
//# use sprite
//# knob glow Glow_sharpness 1 20 5
//# knob core Core_sharpness 10 200 40
//# knob bright Glow_brightness 0 6 2
//# knob white Core_brightness 0 3 1
//# color tint Color 0.2 0.65 1
vec4 hot_spark(vec3 p, float glow, float core, float bright, float white, vec3 tint) {
    float r = length(p.xy) * 2.0;
    float i = exp(-r * r * glow) * (1.0 - smoothstep(0.75, 1.0, r));
    return vec4((tint * i * bright + vec3(1.0) * exp(-r * r * core) * white) * fxFade(), 0.0);
}

//# node plasma_bolt | Plasma bolt | Sprites | crabfox
//# about A round enemy shot with a white core, a colored body and a dark rim.
//# use sprite
//# knob size Size 0.1 1 0.8
//# knob core Core_size 0 0.6 0.22
//# knob rim Rim_starts_at 0.4 1 0.78
//# knob bright Brightness 0.2 3 1.35
//# color tint Color 1 0.2 0.55
//# color edge Rim_color 0.03 0 0.04
vec4 plasma_bolt(vec3 p, float size, float core, float rim, float bright, vec3 tint, vec3 edge) {
    float r = length(p.xy) * 2.0 / size;
    vec3 body = mix(vec3(1.0), tint, smoothstep(core, core + 0.33, r)) * bright;
    float a = clamp((1.0 - r) * 0.5 * size / px, 0.0, 1.0) * (1.0 - smoothstep(0.8, 1.0, gAge));
    return vec4(mix(body, edge, smoothstep(rim, rim + 0.08, r)) * a, a);
}

float fxStar5(vec2 q, float r, float rf) {
    const vec2 k1 = vec2(0.809016994375, -0.587785252292);
    const vec2 k2 = vec2(-0.809016994375, -0.587785252292);
    q.x = abs(q.x);
    q -= 2.0 * max(dot(k1, q), 0.0) * k1;
    q -= 2.0 * max(dot(k2, q), 0.0) * k2;
    q.x = abs(q.x);
    q.y -= r;
    vec2 ba = rf * vec2(-k1.y, k1.x) - vec2(0.0, 1.0);
    float h = clamp(dot(q, ba) / dot(ba, ba), 0.0, r);
    return length(q - ba * h) * sign(q.y * ba.x - q.x * ba.y);
}

//# node star_shot | Star shot | Sprites | shmup
//# about A spinning five pointed star with a white middle and a dark edge.
//# use sprite
//# knob size Size 0.1 1 0.9
//# knob inner Point_depth 0.15 0.8 0.45
//# knob spin Spin -4 4 0.6
//# knob white White_middle 0 1 0.9
//# color tint Color 1 0.72 0.2
vec4 star_shot(vec3 p, float size, float inner, float spin, float white, vec3 tint) {
    vec2 u = turn(p.xy, time * spin + gSeed * FXTAU) * 2.0 / size;
    float d = fxStar5(u, 0.95, inner);
    float body = 1.0 - smoothstep(-0.06, 0.0, d);
    vec3 c = mix(tint * 0.3, tint, 1.0 - smoothstep(-0.14, -0.02, d));
    c = mix(c, vec3(1.0), (1.0 - smoothstep(-0.34, -0.22, d)) * white);
    body *= 1.0 - smoothstep(0.8, 1.0, gAge);
    return vec4(c * body, body);
}

//# node cartridge | Bullet cartridge | Sprites | shmup
//# about A shiny round nosed bullet in its case, flying to the right.
//# use sprite
//# knob ang Angle 0 1 0
//# knob len Length 0.2 1 0.9
//# knob fat Thickness 0.1 1 0.45
//# knob shine Highlight 0 1 0.6
//# color tint Color 0.95 0.65 0.22
vec4 cartridge(vec3 p, float ang, float len, float fat, float shine, vec3 tint) {
    vec2 u = turn(p.xy, -ang * FXTAU) * 2.0 / vec2(len, fat);
    float x = u.x, y = abs(u.y);
    float w = x < 0.1 ? 0.62 : 0.62 * sqrt(max(0.0, (1.0 - x) / 0.9));
    if (y > w || x < -1.0) return vec4(0.0);
    float e = y / max(w, 0.01);
    vec3 c = x < 0.1 ? tint : mix(tint, vec3(1.0), 0.45);
    c *= 1.0 - 0.6 * smoothstep(0.55, 1.0, e);
    c = mix(c, vec3(1.0), (1.0 - smoothstep(0.0, 0.25, abs(u.y - w * 0.35))) * shine);
    if (abs(x - 0.1) < 0.06) c *= 0.6;
    return vec4(c, 1.0) * (1.0 - smoothstep(0.85, 1.0, gAge));
}

//# node muzzle_flash | Muzzle flash | Sprites | divers
//# about A burst of light with uneven points, for a gun going off.
//# use sprite
//# knob points Points 3 16 7 1
//# knob spiky Spikiness 0 1 0.8
//# knob sharp Sharpness 0.8 6 2.2
//# knob bright Brightness 0 10 3
//# color tint Color 1 0.72 0.35
vec4 muzzle_flash(vec3 p, float points, float spiky, float sharp, float bright, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float g = pow(max(0.0, 1.0 - length(u)), sharp);
    float st = 1.0 + spiky * sin(atan(u.y, u.x + 1e-6) * points + gSeed * 30.0);
    return vec4(tint * bright * g * st * fxFade(), 0.0);
}

// density of a rising puff and the noise in it, used by the two puffs below. x density, y noise, z noise a step towards the sun
vec3 fxPuff(vec2 u, float t, float rough, vec2 toSun) {
    vec2 q = u * 1.6 + gSeed * 37.0 + vec2(0.0, -t * 0.7);
    float n = fbm(vec3(q, 3.0), 4), n2 = fbm(vec3(q + toSun * 0.22, 3.0), 4);
    float d = (1.0 - smoothstep(0.15, 1.0, length(u) + (n - 0.5) * rough)) * smoothstep(-0.15, 0.35, n * 1.5 - t * 0.75);
    return vec3(d * (1.0 - smoothstep(0.85, 1.0, length(u))), n, n2);
}
vec3 fxPuffNormal(vec2 u, vec3 q, vec3 s) { return normalize(vec3(u, sqrt(max(0.0, 1.0 - dot(u, u)))) + (q.z - q.y) * s * -1.5); }

//# node lit_smoke | Sunlit smoke | Sprites | divers
//# about A lumpy cloud of smoke that the sun lights from its side.
//# use sprite
//# knob rough Raggedness 0 2 1.1
//# knob dens Thickness 0 1.5 0.9
//# knob sun Sun 0 3 1
//# knob glow Sun_shining_through 0 1 0.12
//# color tint Color 0.72 0.68 0.62
//# color sky Shadow_light 0.55 0.65 0.82
vec4 lit_smoke(vec3 p, float rough, float dens, float sun, float glow, vec3 tint, vec3 sky) {
    vec2 u = p.xy * 2.0;
    vec3 s = fxSunView();
    vec3 q = fxPuff(u, gAge, rough, s.xy);
    float a = clamp(q.x * dens, 0.0, 1.0);
    vec3 n = fxPuffNormal(u, q, s);
    float back = pow(max(-s.z, 0.0), 4.0);
    float l = clamp(dot(n, s) * 0.5 + 0.5, 0.0, 1.0);
    vec3 c = tint * (vec3(1.0, 0.95, 0.86) * sun * (l * 0.7 + back * glow) + sky * 0.45 * (0.7 + 0.3 * n.y));
    return vec4(c * a, a);
}

//# node fireball | Fireball | Sprites | divers
//# about A ball of fire that burns out into dark smoke.
//# use sprite
//# knob start Already_burned 0 0.8 0.25
//# knob rough Raggedness 0 2 1.1
//# knob heat Heat 0 3 1.25
//# knob bright Exposure 0.02 1 0.3
//# color fire Fire_color 1 0.344 0.061
//# color tint Smoke_color 0.3 0.27 0.25
vec4 fireball(vec3 p, float start, float rough, float heat, float bright, vec3 fire, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float t = mix(start, 1.0, clamp(gAge, 0.0, 1.0)), r = length(u);
    vec3 s = fxSunView();
    vec3 q = fxPuff(u, t, rough, s.xy);
    vec3 n = fxPuffNormal(u, q, s);
    vec3 c = tint * (0.45 + 0.55 * clamp(dot(n, s) * 0.5 + 0.5, 0.0, 1.0));
    float h = clamp(heat - t * 1.9 + (q.y - 0.5) * 1.3 - r * 0.35, 0.0, 1.0);
    vec3 hot = fire * 27.0 * h * h + vec3(18.0, 15.0, 9.0) * pow(h, 5.0);
    c = mix(c * 0.45, 1.0 - exp(-hot * bright), smoothstep(0.02, 0.3, h));
    float a = clamp(q.x * 1.4, 0.0, 1.0);
    return vec4(c * a, a);
}

//# node water_drop | Water drop | Sprites | divers
//# about A clear drop that is bright at its far side and mirrors the sun.
//# use sprite
//# knob size Size 0.1 1 0.7
//# knob clear Clearness 0 1 0.8
//# knob shine Sun_glint 0 3 1
//# color tint Color 0.7 0.86 0.95
//# color sky Sky_color 0.6 0.75 0.95
vec4 water_drop(vec3 p, float size, float clear, float shine, vec3 tint, vec3 sky) {
    vec2 u = p.xy * 2.0 / size;
    float r = length(u);
    if (r > 1.0) return vec4(0.0);
    vec3 n = vec3(u, sqrt(max(0.0, 1.0 - r * r))), s = fxSunView();
    float f = 0.03 + 0.35 * pow(1.0 - n.z, 4.0), back = pow(max(-s.z, 0.0), 6.0);
    vec3 body = tint * (sky * (0.7 + 0.3 * n.y) * mix(0.6, 0.3, clear) + vec3(0.05 + 0.35 * back) + 0.25);
    float lens = (1.0 - smoothstep(-0.9, 0.2, u.y)) * 0.5 + 0.5;
    vec3 half_ = normalize(vec3(0.0, 0.0, 1.0) + s + 1e-4);
    vec3 c = body * mix(1.0, lens * 1.5, clear) + sky * f + vec3(1.0, 0.97, 0.9) * pow(max(dot(n, half_), 0.0), 120.0) * shine;
    float a = (1.0 - smoothstep(0.55, 1.0, r)) * (1.0 - smoothstep(0.85, 1.0, gAge));
    return vec4(c * a, a * mix(0.9, 0.28, clear));
}

//# node glint | Glint | Sprites | mercury
//# about A four pointed sparkle.
//# use sprite
//# knob thin Thinness 5 80 26
//# knob len Ray_shortness 0.5 10 2.6
//# knob core Middle 0 3 1
//# knob bright Brightness 0 5 1
//# knob ang Angle 0 1 0
//# color tint Color 0.85 0.95 1
vec4 glint(vec3 p, float thin, float len, float core, float bright, float ang, vec3 tint) {
    vec2 q = turn(p.xy, ang * FXTAU) * 2.0;
    float d = length(q);
    float s = exp(-abs(q.x) * thin) * exp(-abs(q.y) * len) + exp(-abs(q.y) * thin) * exp(-abs(q.x) * len) + exp(-d * 9.0) * core;
    return vec4(tint * s * bright * max(0.0, 1.0 - d) * fxFade(), 0.0);
}

//# node out_of_focus | Out of focus light | Sprites | mercury
//# about A pale disc with a brighter rim, like a lamp the lens is not focused on.
//# use sprite
//# knob size Size 0.1 1 0.9
//# knob rim Brighter_rim 0 1 0.6
//# knob soft Edge_softness 0.02 0.6 0.15
//# knob bright Brightness 0 3 0.6
//# color tint Color 1 0.8 0.5
vec4 out_of_focus(vec3 p, float size, float rim, float soft, float bright, vec3 tint) {
    float d = length(p.xy) * 2.0 / size;
    float a = (1.0 - smoothstep(1.0 - soft, 1.0, d)) * (1.0 - rim + rim * smoothstep(0.5, 0.95, d));
    return vec4(tint * a * bright * fxFade(), 0.0);
}

//# node mist_puff | Mist puff | Sprites | mercury
//# about A thin wisp of cold mist that keeps moving inside.
//# use sprite
//# knob bright Brightness 0 3 1
//# knob detail Detail 0.5 10 3
//# knob speed Speed 0 5 1
//# knob cover Covers_what_is_behind 0 1 0.25
//# color tint Color 0.65 0.9 1
vec4 mist_puff(vec3 p, float bright, float detail, float speed, float cover, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float d = length(u), t = time * speed;
    float g = max(0.0, exp(-d * d * 3.0) - 0.05) * (1.0 - smoothstep(0.85, 1.0, d));
    g *= 0.55 + 0.9 * fxNoise(u * detail * 0.7 + gSeed * 40.0 + vec2(-t * 0.4, t * 0.3));
    g *= fxFade();
    return vec4(tint * g * bright, g * cover);
}

//# node danger_circle | Danger circle | Sprites | zonkers
//# about A striped circle on the ground that fills up before something lands.
//# use sprite
//# knob full How_full_at_the_start 0 1 0.35
//# knob stripes Stripes 1 12 4
//# knob speed Stripe_speed -5 5 1.5
//# knob rim Rim_brightness 0 2 0.9
//# color tint Color 1 0.2 0.12
vec4 danger_circle(vec3 p, float full, float stripes, float speed, float rim, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float r = length(u);
    if (r >= 1.0) return vec4(0.0);
    float q = mix(full, 1.0, clamp(gAge, 0.0, 1.0));
    float a = 0.16 + 0.34 * step(r, q) + rim * smoothstep(0.90, 0.94, r) + 0.1 * step(0.5, fract((u.x + u.y) * stripes - time * speed));
    a = clamp(a, 0.0, 1.0);
    return vec4(tint * a, a);
}

//# node splat | Splat | Sprites | zonkers
//# about A wobbly puddle with a darker rim and slow bubbles in it.
//# use sprite
//# knob size Size 0.3 1.2 1
//# knob rough Uneven_edge 0 2 1
//# knob bubbles Bubbles 0 1 0.25
//# knob speed Speed 0 4 1
//# color tint Color 0.35 0.72 0.12
vec4 splat(vec3 p, float size, float rough, float bubbles, float speed, vec3 tint) {
    vec2 u = p.xy * 2.0 / size;
    float r = length(u), q = gSeed;
    float e = 0.86 + (0.24 * fxNoise(u * 2.6 + q * 91.0) - 0.12 + 0.10 * fxNoise(u * 7.0 + q * 37.0) - 0.05) * rough;
    if (r > e) return vec4(0.0);
    float k = 0.80 + 0.35 * smoothstep(e - 0.12, e - 0.03, r) + bubbles * smoothstep(0.62, 0.70, fxNoise(u * 3.0 + vec2(time * speed * 0.25, q * 50.0)));
    float a = 0.92 * (1.0 - smoothstep(0.7, 1.0, gAge));
    return vec4(tint * k * a, a);
}

//# node rolling_smoke | Rolling smoke | Sprites | zonkers
//# about A dense cartoonish cloud that keeps boiling.
//# use sprite
//# knob soft Edge_softness 0.05 1 0.55
//# knob holes Raggedness 0 1 0.42
//# knob speed Speed 0 5 1
//# knob dens Thickness 0 1 0.9
//# color tint Color 0.5 0.48 0.5
vec4 rolling_smoke(vec3 p, float soft, float holes, float speed, float dens, vec3 tint) {
    vec2 u = p.xy * 2.0;
    float r = length(u), q = gSeed;
    if (r >= 1.0) return vec4(0.0);
    float n = fxNoise(u * 2.1 + q * 60.0 + vec2(0.0, -time * speed * 0.3)) * 0.65 + fxNoise(u * 5.0 + q * 20.0) * 0.35;
    float a = smoothstep(0.0, soft, (1.0 - r) - (1.0 - n) * holes) * dens * fxFade();
    return vec4(tint * (0.85 + 0.3 * n) * a, a);
}

//# node burn_away | Burning away | Sprites | duel
//# about A blot that is eaten away in square blocks with a hot edge.
//# use sprite
//# knob start Already_gone 0 1 0.2
//# knob blocks Blocks_across 6 80 28 1
//# knob edge Hot_edge 0 0.6 0.15
//# knob rough Uneven_edge 0 1 0.5
//# color tint Color 0.92 0.05 0.09
//# color hot Edge_color 1 0.45 0.25
vec4 burn_away(vec3 p, float start, float blocks, float edge, float rough, vec3 tint, vec3 hot) {
    vec2 u = p.xy * 2.0;
    float shape = 0.92 - rough * fxNoise(u * 2.6 + gSeed * 91.0) * 0.7;
    float cov = 1.0 - smoothstep(shape - 0.03, shape, length(u));
    if (cov <= 0.0) return vec4(0.0);
    float dis = mix(start, 1.0, clamp(gAge, 0.0, 1.0));
    float h = fxHash(floor((p.xy + 0.5) * blocks) + gSeed * 97.0);
    if (h < dis) return vec4(0.0);
    vec3 c = tint;
    if (h < dis + edge * min(dis * 8.0, 1.0)) c = mix(c, hot, 0.8);
    return vec4(c * cov, cov);
}

//# node neon_rod | Neon rod | Sprites | beamr
//# about A glowing bar with round ends.
//# use sprite
//# knob len Length 0 0.45 0.28
//# knob thick Thickness 0.002 0.15 0.02
//# knob halo Glow_size 0 0.3 0.11
//# knob glow Glow_strength 0 3 1
//# knob ang Angle 0 1 0
//# color tint Color 0.2 1 0.75
vec4 neon_rod(vec3 p, float len, float thick, float halo, float glow, float ang, vec3 tint) {
    vec2 u = turn(p.xy, ang * FXTAU);
    float d = length(vec2(max(abs(u.x) - len, 0.0), u.y)) - thick;
    float a = clamp(0.5 - d / px, 0.0, 1.0), g = 0.0;
    if (halo > 0.0) {
        float e = max(d, 0.0) / halo;
        g = (exp(-e * e * 2.2) * 0.6 + exp(-e * 3.0) * 0.25) * (1.0 - a);
        g *= 1.0 - smoothstep(0.42, 0.5, max(abs(p.x), abs(p.y)));
    }
    return vec4(tint * (a + g * glow), a) * fxFade();
}

//# node pixel_puff | Dithered puff | Sprites | slickerz
//# about A soft puff turned into hard pixels in 32 fixed colors.
//# use sprite
//# knob grid Pixels_across 8 128 32 1
//# knob dens Thickness 0 2 1.2
//# knob mixing Color_mixing 0 60 18
//# color tint Middle_color 1 0.81 0.29
//# color rim Outer_color 0.76 0.15 0.29
vec4 pixel_puff(vec3 p, float grid, float dens, float mixing, vec3 tint, vec3 rim) {
    const vec3 PAL[32] = vec3[32](
        vec3(11.0, 10.0, 18.0), vec3(26.0, 26.0, 46.0), vec3(43.0, 45.0, 66.0), vec3(61.0, 64.0, 91.0),
        vec3(87.0, 90.0, 122.0), vec3(141.0, 143.0, 168.0), vec3(201.0, 203.0, 217.0), vec3(244.0, 244.0, 240.0),
        vec3(29.0, 43.0, 83.0), vec3(41.0, 88.0, 184.0), vec3(74.0, 140.0, 255.0), vec3(143.0, 211.0, 255.0),
        vec3(58.0, 26.0, 46.0), vec3(126.0, 37.0, 83.0), vec3(195.0, 38.0, 75.0), vec3(255.0, 84.0, 104.0),
        vec3(90.0, 42.0, 18.0), vec3(171.0, 82.0, 54.0), vec3(255.0, 138.0, 61.0), vec3(255.0, 207.0, 74.0),
        vec3(255.0, 243.0, 168.0), vec3(16.0, 51.0, 31.0), vec3(31.0, 107.0, 58.0), vec3(79.0, 184.0, 74.0),
        vec3(166.0, 227.0, 107.0), vec3(232.0, 183.0, 150.0), vec3(154.0, 106.0, 79.0), vec3(107.0, 63.0, 160.0),
        vec3(179.0, 122.0, 230.0), vec3(19.0, 74.0, 74.0), vec3(42.0, 161.0, 152.0), vec3(255.0, 119.0, 168.0));
    vec2 id = floor((p.xy + 0.5) * grid), u = (id + 0.5) / grid * 2.0 - 1.0;
    float t = fxBayer(id), r = length(u);
    if (max(1.0 - r, 0.0) * dens * fxFade() < t) return vec4(0.0);
    vec3 c = mix(tint, rim, clamp(r, 0.0, 1.0)) * 255.0 + (t - 0.5) * mixing;
    float best = 1e9;
    vec3 bc = PAL[0];
    for (int i = 0; i < 32; i++) {
        vec3 d = c - PAL[i];
        float e = dot(d * d, vec3(0.30, 0.55, 0.15));
        if (e < best) { best = e; bc = PAL[i]; }
    }
    return vec4(bc / 255.0, 1.0);
}

//# node bullet_trail | Bullet trail | Sprites | crabfox
//# about A solid streak that thins out towards its tail on the left.
//# use sprite
//# knob wide Width 0.02 1 0.14
//# knob fall Fades_how_fast 0.5 6 2
//# knob soft Edge_softness 0 1 0.45
//# knob ang Angle 0 1 0
//# color tint Color 1 0.86 0.45
vec4 bullet_trail(vec3 p, float wide, float fall, float soft, float ang, vec3 tint) {
    vec2 u = turn(p.xy, -ang * FXTAU);
    float k = clamp(u.x + 0.5, 0.0, 1.0) * step(u.x, 0.5), y = abs(u.y) * 2.0 / wide;
    float a = pow(k, fall) * (1.0 - smoothstep(1.0 - soft - 0.01, 1.0, y)) * fxFade();
    return vec4(tint * a, a);
}

//# node light_shaft | Light shaft | Sprites | crabfox
//# about One ray of light falling from the top and dying out below.
//# use sprite
//# knob wide Width 0.05 1 0.5
//# knob fall Fades_how_fast 0.2 5 1.6
//# knob lean Lean -1 1 0.2
//# knob bright Brightness 0 4 1
//# color tint Color 0.55 0.9 0.95
vec4 light_shaft(vec3 p, float wide, float fall, float lean, float bright, vec3 tint) {
    float down = clamp(0.5 - p.y, 0.0, 1.0);
    float x = abs(p.x + lean * (down - 0.5) * 0.6) * 2.0 / wide;
    float i = exp(-x * x * 2.5) * max(1.0 - x, 0.0) * smoothstep(0.0, 0.08, down) * pow(1.0 - down, fall);
    i *= 1.0 - smoothstep(0.42, 0.5, abs(p.x));
    return vec4(tint * i * bright * fxFade(), 0.0);
}

// ==================================================== fire and energy

//# node energy_beam | Energy beam | Fire and energy | crabfox
//# about A straight beam of light with a white core running across the picture.
//# use picture
//# knob wide Width 0.02 1 0.3
//# knob glow Glow_brightness 0 5 1.8
//# knob core Core_brightness 0 4 1.2
//# knob pulse Pulsing 0 1 0.12
//# knob speed Speed -10 10 3
//# color tint Color 0.15 0.6 1
vec4 energy_beam(vec3 p, float wide, float glow, float core, float pulse, float speed, vec3 tint) {
    float x = abs(p.y) * 2.0 / wide;
    float i = exp(-x * x * 6.0), c = exp(-x * x * 70.0), k = 1.0 + pulse * sin(p.x * 18.0 - time * speed * 4.0);
    return vec4((tint * i * glow * k + vec3(1.0) * c * core) * mix(1.0, k, 0.5), 0.0);
}

float fxJag(float x, float id) {
    float i = floor(x), f = x - i;
    return mix(fxHash12(vec2(i, id)), fxHash12(vec2(i + 1.0, id)), f) - 0.5;
}

//# node lightning_bolt | Lightning bolt | Fire and energy | crabfox
//# about Jagged bolts that jump to a new path many times a second.
//# use picture
//# knob bolts Bolts 1 5 2 1
//# knob wide Thickness 0.005 0.2 0.045
//# knob jag Jaggedness 0 1 0.35
//# knob kinks Kinks 2 30 8
//# knob rate Jumps_per_second 0 30 10
//# color tint Color 0.35 0.65 1
//# color hot Middle_color 1 1 0.92
vec4 lightning_bolt(vec3 p, float bolts, float wide, float jag, float kinks, float rate, vec3 tint, vec3 hot) {
    vec4 sum = vec4(0.0);
    int n = int(bolts + 0.5);
    for (int i = 0; i < n; i++) {
        float id = mod(floor(time * rate + float(i) * 0.37), 512.0) + float(i) * 517.0, w = wide / (1.0 + float(i) * 0.7);
        float e = 0.004, y0 = (fxJag(p.x * kinks, id) + 0.4 * fxJag(p.x * kinks * 3.1, id + 71.0)) * jag;
        float y1 = (fxJag((p.x + e) * kinks, id) + 0.4 * fxJag((p.x + e) * kinks * 3.1, id + 71.0)) * jag;
        float sl = (y1 - y0) / e, x = abs(p.y - y0) / sqrt(1.0 + sl * sl) * 2.0 / w;
        float a = (1.0 - smoothstep(0.45, 1.0, x)) * (1.0 - 0.35 * float(i) / float(n));
        vec4 b = vec4(mix(tint, hot, exp(-x * x * 14.0) * 0.55) * a, a);
        sum = sum + b * (1.0 - sum.a);
    }
    return sum;
}

//# node sunburst | Sunburst | Fire and energy | shmup
//# about Turning rays behind a boss or a prize.
//# use picture
//# knob rays Rays 2 40 12 1
//# knob speed Speed -5 5 0.6
//# knob size Size 0.2 2.5 1
//# knob soft Ray_softness 0.01 1 0.15
//# knob dark Dark_ray_brightness 0 1 0.45
//# color tint Color 1 0.42 0.25
vec4 sunburst(vec3 p, float rays, float speed, float size, float soft, float dark, vec3 tint) {
    vec2 u = p.xy * 2.0 / size;
    float a = atan(u.y, u.x + 1e-6), k = 1.0 - smoothstep(0.15, 1.0, length(u));
    vec3 c = mix(tint * dark, tint, smoothstep(-soft, soft, sin(a * rays + time * speed)));
    return vec4(c * k, k);
}

//# node light_gate | Light gate | Fire and energy | mercury
//# about A thin sheet of light standing up like a force field.
//# use picture
//# knob lines Lines 5 200 60
//# knob speed Speed -4 4 1
//# knob foot Brightness_at_the_foot 0 2 0.55
//# knob top Bright_top_edge 0 3 0.9
//# knob hit Just_touched 0 1 0
//# knob cover Covers_what_is_behind 0 1 0.1
//# color tint Color 0.3 1 0.6
vec4 light_gate(vec3 p, float lines, float speed, float foot, float top, float hit, float cover, vec3 tint) {
    float y = p.y + 0.5, x = p.x * 4.0, t = time * speed;
    if (y < 0.0 || y > 1.0) return vec4(0.0);
    float l = 0.5 + 0.5 * sin(y * lines - t * 5.0), e = pow(1.0 - y, 2.5), w = 0.6 + 0.4 * sin(x * 5.0 + t * 1.5 + y * 4.0);
    float s = (0.10 + 0.10 * l * w + foot * e + smoothstep(0.96, 1.0, y) * top) * (1.0 + hit * 2.0);
    return vec4(tint * s, cover);
}

//# node rising_light | Rising light | Fire and energy | mercury
//# about Light that rises from the floor and wavers.
//# use picture
//# knob fall Fades_how_fast 0.5 6 1.8
//# knob waves Waves 1 40 14
//# knob wobble Wavering 0 1 0.25
//# knob speed Speed -5 5 1
//# knob bright Brightness 0 3 1
//# color tint Color 0.3 0.62 1
vec4 rising_light(vec3 p, float fall, float waves, float wobble, float speed, float bright, vec3 tint) {
    float x = p.x * 3.0, t = time * speed, y = p.y + 0.5;
    float e = pow(clamp(1.0 - y, 0.0, 1.0), fall) * step(0.0, y);
    float l = 1.0 - wobble + wobble * sin(x * waves + t * 1.2) * sin(x * waves * 0.357 - t);
    return vec4(tint * e * l * bright, 0.0);
}

//# node portal_whirl | Portal | Fire and energy | mercury
//# about A dark round hole with glowing arms that spiral into it.
//# use picture
//# knob size Size 0.2 1.5 0.9
//# knob arms Arms 1 12 3 1
//# knob twist Twist -20 20 7
//# knob speed Speed -12 12 4
//# knob rim Rim_brightness 0 4 1.8
//# knob open_ Open 0 1 1
//# color tint Color 0.5 0.32 1
vec4 portal_whirl(vec3 p, float size, float arms, float twist, float speed, float rim, float open_, vec3 tint) {
    vec2 v = p.xy * 2.0 / size;
    float r = length(v) + 1e-3, d = 1.0 - r;
    float disc = smoothstep(0.0, 0.02, d), in1 = smoothstep(0.05, 0.08, d);
    float arm = 0.5 + 0.5 * sin(atan(v.y, v.x + 1e-6) * arms + twist * log(r + 0.12) + time * speed);
    arm = pow(arm, 3.0);
    vec3 c = vec3(0.012, 0.012, 0.02) * disc;
    c += tint * in1 * (arm * (1.0 - smoothstep(0.2, 1.15, r)) * 1.3 + 0.9 * exp(-r * r * 14.0)) * (0.35 + 0.65 * open_);
    c += tint * (1.0 - smoothstep(0.0, 0.035, abs(d - 0.08))) * rim;
    return vec4(c, disc);
}

//# node heat_coil | Heating coil | Fire and energy | mercury
//# about Red hot wires on a dark plate, like a stove.
//# use picture
//# knob wires Wires 1 20 4
//# knob wave Waviness 0 5 1.5
//# knob bright Brightness 0 5 3
//# knob flicker Flicker 0 0.5 0.2
//# color tint Color 1 0.17 0.015
//# color plate Plate_color 0.05 0.04 0.04
vec4 heat_coil(vec3 p, float wires, float wave, float bright, float flicker, vec3 tint, vec3 plate) {
    vec2 w = p.xy + 0.5;
    float coil = smoothstep(0.35, 0.85, sin(w.y * FXTAU * wires + wave * sin(w.x * FXPI)));
    float k = 1.0 - flicker + flicker * sin(time * 2.3 + w.x);
    return vec4(plate + tint * coil * bright * k + vec3(1.0, 0.25, 0.03) * 0.10, 1.0);
}

//# node pixel_fire | Pixel fire | Fire and energy | ggmusic
//# about Flames in five flat colors and big square pixels.
//# use picture
//# knob grid Pixels_high 16 256 72 1
//# knob speed Speed 0 4 1
//# knob shrink Dies_out_upward 0 1.5 0.55
//# knob wide Flame_width 0.2 4 1
//# color dark Dark_color 0.45 0.02 0
//# color tint Middle_color 1 0.5 0
//# color hot Hot_color 1 1 0.75
vec4 pixel_fire(vec3 p, float grid, float speed, float shrink, float wide, vec3 dark, vec3 tint, vec3 hot) {
    vec2 q = floor(p.xy * grid) * vec2(1.0 / wide, -1.0);
    float t = time * speed;
    float f = fxNoise(q * vec2(0.16, 0.1) + vec2(0.0, t * 5.0)) * 0.7 + fxNoise(q * 0.31 + vec2(t, t * 8.0)) * 0.3;
    float up = clamp(floor(p.y * grid) / grid + 0.5, 0.0, 1.0);
    f += shrink * (0.35 - up);
    if (shrink > 0.0 && f < 0.2) return vec4(0.0);
    vec3 c = f < 0.3 ? dark : f < 0.45 ? mix(dark, tint, 0.72) * vec3(1.0, 0.33, 1.0) : f < 0.6 ? tint : f < 0.75 ? mix(tint, hot, 0.7) * vec3(1.0, 1.0, 0.29) : hot;
    return vec4(c, 1.0);
}

//# node black_hole | Black hole | Fire and energy | globular
//# about A black ball that bends the picture around it, with a glowing ring.
//# use picture
//# in back field.color 0.02 0.022 0.05
//# knob size Size 0.02 0.4 0.12
//# knob bend Bending 0 4 1.3
//# knob ring Ring_brightness 0 3 0.85
//# knob wide Ring_width 0.01 0.5 0.06
//# color tint Ring_color 1 0.62 0.28
vec4 black_hole(vec3 p, float size, float bend, float ring, float wide, vec3 tint) {
    float cd = max(length(p.xy), 1e-4);
    vec2 q = p.xy - p.xy / cd * min(size * size * bend / cd, size * 2.5);
    vec4 b = back(vec3(q, p.z));
    float mask = 1.0 - smoothstep(size - 1.5 * px, size + 1.5 * px, cd);
    float e = (cd - size * 1.1) / (0.0018 + size * wide), g = exp(-e * e) * ring * (1.0 - mask);
    return vec4(b.rgb * (1.0 - mask) + tint * g, max(b.a, mask));
}

//# node photon_table | Light table | Fire and energy | caustica
//# about Spreads the light of a picture over a slate drawing board.
//# use picture
//# in light picture
//# knob bright Exposure 0 4 1.2
//# knob bloom Bloom 0 2 0.5
//# knob size Bloom_size 0.2 5 1
//# knob lines Grid_lines 0 1 0.25
//# knob grid Squares_high 2 40 12
//# knob vig Darker_corners 0 2 0.5
//# color tint Board_color 0.07 0.085 0.105
vec4 photon_table(vec3 p, float bright, float bloom, float size, float lines, float grid, float vig, vec3 tint) {
    vec2 q = p.xy;
    vec3 l = light(q).rgb * 0.36;
    l += (light(q + vec2(px, 0.0)).rgb + light(q - vec2(px, 0.0)).rgb + light(q + vec2(0.0, px)).rgb + light(q - vec2(0.0, px)).rgb) * 0.16;
    vec3 g = vec3(0.0);
    for (int i = 0; i < 20; i++) {
        float a = float(i) * 2.39996, r = (2.0 + float(i) * 1.5) / 1080.0 * size;
        g += light(q + vec2(cos(a), sin(a)) * r).rgb;
    }
    g /= 20.0;
    vec2 w = (q + 0.5) * grid;
    vec2 g1 = abs(fract(w + 0.5) - 0.5) / grid / px, g4 = abs(fract(w / 4.0 + 0.5) - 0.5) * 4.0 / grid / px;
    float gl = 1.0 - smoothstep(0.0, 1.1, min(g1.x, g1.y)), gl4 = 1.0 - smoothstep(0.0, 1.4, min(g4.x, g4.y));
    vec3 c = tint * (0.88 + 0.12 * fxHash(floor(fxPix(q) * 0.5))) + tint * (gl * lines + gl4 * lines * 1.6);
    c += l * vec3(0.56, 0.6, 0.66) + g * bloom + l * 0.25 * (gl + gl4);
    c = 1.0 - exp(-c * bright);
    c *= max(1.0 - dot(q, q) * vig, 0.0);
    return vec4(c, 1.0);
}

// ==================================================== liquid

//# node liquid_drops | Liquid drops | Liquid | globular
//# about Colored drops that drift and flow into each other, clear like syrup or shiny like metal.
//# use picture
//# in back field.color 0.955 0.93 0.865
//# knob count Drops 1 16 8 1
//# knob size Drop_size 0.05 0.5 0.24
//# knob spread Spread 0 0.8 0.32
//# knob speed Speed 0 4 0.6
//# knob join Flows_together_at 0.05 0.8 0.3
//# knob metal Metal 0 1 0
//# knob glow Glow 0 2 0
//# color tintA First_color 0.95 0.3 0.2
//# color tintB Second_color 0.2 0.55 0.9
vec4 liquid_drops(vec3 p, float count, float size, float spread, float speed, float join, float metal, float glow, vec3 tintA, vec3 tintB) {
    float f = 0.0, fsh = 0.0, rad = 0.0;
    vec2 grad = vec2(0.0), so = vec2(-4.0, 6.0) / 1080.0;
    vec3 tc = vec3(0.0);
    int n = int(count + 0.5);
    for (int i = 0; i < n; i++) {
        float fi = float(i), h1 = fxHash12(vec2(fi, 3.0)), h2 = fxHash12(vec2(fi, 11.0)), h3 = fxHash12(vec2(fi, 23.0)), t = time * speed;
        vec2 c = vec2(1.4 * sin(t * (0.3 + 0.5 * h1) + h2 * FXTAU), cos(t * (0.3 + 0.5 * h3) + h1 * FXTAU)) * spread;
        float R = size * (0.6 + 0.8 * h2);
        vec2 q = (p.xy - c) / R, qs = (p.xy + so - c) / R;
        float k = max(1.0 - dot(q, q), 0.0), v = k * k * k, ks = max(1.0 - dot(qs, qs), 0.0);
        f += v;
        fsh += ks * ks * ks;
        grad += -6.0 * k * k * q / R;
        tc += mix(tintA, tintB, step(0.5, h3)) * v;
        rad += R * v;
    }
    const vec2 L2 = vec2(-0.6, 0.8);
    float fs = max(f, 1e-5);
    tc = clamp(tc / fs, 0.0, 1.0);
    rad = max(rad / fs, 0.01);
    float gl = length(grad), w = max(gl * px * 0.8, 1e-4), inside = smoothstep(join - w, join + w, f), h = clamp((f - join) / (1.0 - join), 0.0, 1.0);
    vec3 nn = normalize(vec3(-grad * rad * 2.4, 1.0));
    // see through: what is behind, bent and tinted by how thick the drop is
    float th = sqrt(h) * rad * 31.8;
    vec2 refr = -nn.xy * (6.0 / 1080.0 + rad * 0.45) * (0.4 + 0.6 * sqrt(h));
    vec3 liquid = back(vec3(p.xy + refr, p.z)).rgb * pow(max(tc, vec3(0.02)), vec3(0.6 + min(th, 20.0) * 0.15));
    liquid += tc * pow(max(0.0, dot(nn.xy, -L2)), 1.5) * h * 0.45;
    // metal: a studio mirrored in a dome
    vec2 gdir = gl > 1e-6 ? -grad / gl : vec2(0.0);
    float rho = clamp(1.0 - h, 0.0, 0.98);
    vec3 nm = normalize(mix(nn, vec3(gdir * rho, sqrt(1.0 - rho * rho)), 0.85)), rr = reflect(vec3(0.0, 0.0, -1.0), nm);
    float env = smoothstep(-0.5, 0.5, rr.y * 0.8 - rr.x * 0.35 + 0.2), eb = (0.25 - rr.y) * 9.0;
    vec3 envc = mix(vec3(0.13, 0.14, 0.17), vec3(1.0), env) + vec3(0.45) * exp(-eb * eb);
    vec3 col = mix(liquid, envc * mix(vec3(1.0), tc, 0.85), metal);
    col += tc * glow * (0.35 + 0.65 * h) * 0.9;
    float nh = max(dot(nn, normalize(normalize(vec3(-0.43, 0.59, 0.68)) + vec3(0.0, 0.0, 1.0))), 0.0);
    col += vec3(1.0) * (pow(nh, 120.0) * 1.3 + pow(nh, 14.0) * 0.10) * (1.0 - 0.3 * metal);
    col = mix(col, col * 0.55, (1.0 - smoothstep(0.0, 0.14, h)) * 0.6);
    vec4 b = back(p);
    vec3 fl = b.rgb * (1.0 - 0.17 * smoothstep(join * 0.45, join * 1.2, fsh)) + tc * glow * smoothstep(0.0, join, f) * 0.5;
    return vec4(mix(fl, col, inside), max(b.a, inside));
}

float fxBox2(vec2 q, vec2 c, vec2 h, float s) { vec2 d = 1.0 - smoothstep(h - s, h + s, abs(q - c)); return d.x * d.y; }
// a dark studio with soft boxes overhead. y is up, rough blurs it
vec3 fxStudio(vec3 d, float rough, vec3 light3) {
    const vec3 A = vec3(0.004, 0.010, 0.030), B = vec3(0.020, 0.085, 0.26);
    float s = 0.03 + rough * 0.7, y = d.y;
    vec3 c = mix(B * 0.9, A * 1.5, smoothstep(-0.1, 0.75, abs(y)));
    c += B * exp(-abs(y - 0.06) * (9.0 - 5.0 * rough)) * 1.3;
    if (y < 0.0) c *= exp(y * 1.4);
    float az = atan(d.x, d.z + 1e-5);
    for (int i = 0; i < 3; i++) {
        float w = 0.16 + 0.10 * float(i) + 0.07 * sin(az * 2.0 + time * 0.22 + float(i) * 1.7) + 0.03 * sin(az * 5.0 - time * 0.31 + float(i));
        c += light3 * exp(-abs(y - w) * mix(70.0, 10.0, rough)) * mix(0.55, 0.12, rough);
    }
    if (y > 0.02) {
        vec2 q0 = d.xz / (y + 0.12), q = q0 - vec2(-0.55, -0.55);
        float fade = 1.0 / (1.0 + rough * 3.0);
        float panes = max(1.0 - smoothstep(0.0, 0.03 + s, abs(abs(q.x) - 0.14)), 1.0 - smoothstep(0.0, 0.03 + s, abs(q.y))) * (1.0 - rough);
        c += vec3(1.0, 0.98, 0.95) * (fxBox2(q, vec2(0.0), vec2(0.42, 0.30), s) * (1.0 - 0.93 * panes) * 3.4 * (0.65 + 0.6 * smoothstep(-0.4, 0.4, -q.x - q.y)) + fxBox2(q0, vec2(0.75, -0.2), vec2(0.13, 0.75), s) * 4.0) * fade;
        c += (light3 * 0.7 + 0.3) * fxBox2(q0, vec2(0.0, 1.35), vec2(1.1, 0.10), s) * 3.0 * fade;
    }
    return c;
}

//# node liquid_metal | Liquid metal | Liquid | mercury
//# about Pools of mercury that mirror a studio, with dye, frost or rainbow colors.
//# use picture
//# knob count Pools 1 12 6 1
//# knob size Size 0.1 0.6 0.32
//# knob speed Speed 0 4 0.7
//# knob ice Frozen 0 1 0
//# toggle rainbow Rainbow_colors 0
//# color tint Metal_color 0.8 0.86 0.92
//# color glow Room_light 0.3 0.62 1
vec4 liquid_metal(vec3 p, float count, float size, float speed, float ice, float rainbow, vec3 tint, vec3 glow) {
    float f = 0.0;
    vec2 g = vec2(0.0);
    int cnt = int(count + 0.5);
    for (int i = 0; i < cnt; i++) {
        float fi = float(i), h1 = fxHash12(vec2(fi, 5.0)), h2 = fxHash12(vec2(fi, 17.0)), t = time * speed * (1.0 - ice);
        vec2 c = vec2(0.5 * sin(t * (0.3 + 0.4 * h1) + h2 * FXTAU + fi), 0.28 * cos(t * (0.4 + 0.4 * h2) + h1 * FXTAU + fi * 2.0));
        float R = size * (0.6 + 0.8 * h1);
        vec2 q = (p.xy - c) / R;
        float k = max(1.0 - dot(q, q), 0.0);
        f += k * k * k;
        g += -6.0 * k * k * q / R;
    }
    const float T = 0.22;
    float gl = length(g), a = smoothstep(T - gl * px, T + gl * px + 1e-5, f);
    if (a <= 0.0) return vec4(0.0);
    float rho = clamp(1.0 - (f - T) / 0.6, 0.0, 1.0);
    rho = rho * rho * 0.96;
    vec2 gd = gl > 1e-6 ? -g / gl : vec2(0.0);
    vec3 n = vec3(gd * rho, sqrt(1.0 - rho * rho)), v = vec3(0.0, 0.0, -1.0);
    float fr = 0.0;
    if (ice > 0.0) {
        vec2 q = p.xy * 40.0;
        float n1 = fxNoise(q * 1.7), n2 = fxNoise(q * 1.7 + 31.0);
        float v1 = pow(1.0 - abs(2.0 * fxNoise(q * 0.8 + 7.0) - 1.0), 6.0), v2 = pow(1.0 - abs(2.0 * fxNoise(q * 2.3 + 3.0) - 1.0), 8.0);
        fr = clamp(0.35 + 0.5 * v1 + 0.45 * v2, 0.0, 1.0) * ice;
        n = normalize(n + (vec3(n1, n2, 0.5) - 0.5) * 0.35 * ice);
    }
    vec3 r = reflect(v, n), room = vec3(r.x, r.z, -r.y);
    float fz = pow(1.0 - clamp(n.z, 0.0, 1.0), 5.0);
    vec3 F = tint + (1.0 - tint) * fz, col = fxStudio(room, 0.35 * ice, glow) * F * 1.12 + tint * 0.018;
    vec3 sun = normalize(vec3(-0.45, 0.5, 0.74));
    col += vec3(1.0, 0.97, 0.92) * pow(max(dot(r, sun), 0.0), mix(900.0, 60.0, ice)) * mix(14.0, 1.2, ice);
    if (ice > 0.0) {
        vec3 alb = mix(vec3(0.62, 0.78, 0.88), tint * 0.75 + 0.12, 0.55);
        vec3 fc = alb * (vec3(0.30) + vec3(1.0, 0.96, 0.90) * max(dot(n, sun), 0.0) * 0.9) + vec3(0.3, 0.75, 1.0) * pow(1.0 - clamp(n.z, 0.0, 1.0), 3.0) * 0.55;
        float sp = step(0.985, fxHash12(floor(p.xy * 200.0))) * (0.5 + 0.5 * sin(time * 3.0 + p.x * 180.0));
        col = mix(col, fc, 0.35 * ice + 0.45 * fr) + sp * 2.5 * ice;
    }
    if (rainbow > 0.5) {
        vec3 ir = 0.5 + 0.5 * cos(6.28 * (vec3(0.0, 0.33, 0.67) + dot(n, vec3(0.7, 0.9, 0.5)) * 1.1 + time * 0.12));
        col = col * mix(vec3(1.0), ir * 1.5, 0.35) + ir * 0.16 + 0.10;
    }
    return vec4(col * a, a);
}

//# node lava_sea | Lava sea | Liquid | multiplayer64
//# about Slow rivers of melt between cooling black crust.
//# use picture
//# knob scale Size_of_the_view 5 150 40
//# knob speed Speed 0 10 2
//# knob melt How_much_is_molten 0 1 0.5
//# knob bright Brightness 0 2 1
//# color cool Cooler_melt 0.75 0.12 0.02
//# color hot Hotter_melt 1.6 0.72 0.12
//# color rock Crust_color 0.075 0.035 0.03
vec4 lava_sea(vec3 p, float scale, float speed, float melt, float bright, vec3 cool, vec3 hot, vec3 rock) {
    vec2 w = p.xy * scale;
    float t = time * speed;
    float h = fxNoise(w / 8.0 + vec2(t * 0.030, t * 0.018)) * 0.6 + fxNoise(w / 2.0 - vec2(t * 0.07, -t * 0.05)) * 0.4 + (melt - 0.5) * 0.5;
    vec3 r = rock * (0.7 + 0.5 * fxHash12(floor(w * 8.0)));
    vec3 lav = mix(cool, hot, smoothstep(0.6, 0.82, h));
    lav = mix(lav, vec3(1.9, 1.4, 0.5), smoothstep(0.84, 0.95, h)) * bright;
    return vec4(mix(r, lav, smoothstep(0.46, 0.58, h)), 1.0);
}

//# node cracked_lava | Cracked lava | Liquid | timmy
//# about Lava glowing through the cracks of a lumpy crust.
//# use picture
//# knob scale Scale 60 900 320
//# knob speed Speed 0 5 1
//# knob cracks Crack_width 0.3 3 1
//# knob bumps Crust_bumps 0 2 0.8
//# color rock Crust_color 0.16 0.1 0.09
//# color tint Lava_color 0.85 0.2 0.04
//# color hot Hot_color 1 0.78 0.28
vec4 cracked_lava(vec3 p, float scale, float speed, float cracks, float bumps, vec3 rock, vec3 tint, vec3 hot) {
    vec2 w = p.xy * scale;
    float t = time * speed;
    float a = abs(fxNoise(w * 0.030 + vec2(t * 0.10, t * 0.06)) - 0.5), b = abs(fxNoise(w * 0.055 - t * 0.08 + 5.0) - 0.5);
    float k = (1.0 - smoothstep(0.0, 0.16 * cracks, a)) * 0.8 + (1.0 - smoothstep(0.0, 0.10 * cracks, b)) * 0.4;
    vec3 n = fxFd(w * 0.06);
    vec3 crust = fxLit(rock, vec3(-n.yz * bumps, 1.0), 10.0, 0.0);
    return vec4(mix(mix(crust, tint, smoothstep(0.02, 0.35, k)), hot, smoothstep(0.35, 0.95, k)), 1.0);
}

//# node acid_pool | Acid pool | Liquid | multiplayer64
//# about Glowing green acid with bright veins drifting through it.
//# use picture
//# knob scale Size_of_the_view 3 60 14
//# knob speed Speed 0 8 1.5
//# knob swirl Swirl 0 8 3
//# knob veins Veins 0 2 0.55
//# color dark Dark_color 0.06 0.34 0.03
//# color tint Light_color 0.28 0.8 0.08
//# color vein Vein_color 0.3 0.55 0.1
vec4 acid_pool(vec3 p, float scale, float speed, float swirl, float veins, vec3 dark, vec3 tint, vec3 vein) {
    vec2 w = p.xy * scale;
    float t = time * speed;
    vec2 q = w + vec2(fxNoise(w * 0.35 + t * 0.10), fxNoise(w * 0.35 - t * 0.08 + 41.0)) * swirl;
    float a = fxNoise(q * 0.5 + vec2(t * 0.10, -t * 0.06)) * 0.6 + fxNoise(q * 1.7 - vec2(t * 0.16, t * 0.12)) * 0.4;
    float v = 1.0 - smoothstep(0.0, 0.07, abs(a - 0.5));
    return vec4(mix(dark, tint, smoothstep(0.25, 0.75, a)) + vein * v * veins, 1.0);
}

//# node block_water | Block water | Liquid | satisfy
//# about Water drawn in square pixels: standing, flowing or falling.
//# use picture
//# choice kind Kind Standing|Flowing|Falling 2
//# knob grid Blocks_high 1 16 4
//# knob speed Speed 0 4 1
//# knob streaks Streak_brightness 0 1 0.34
//# knob amount Amount_of_streaks 0 1 0.32
//# color tint Water_color 0.1 0.34 0.55
vec4 block_water(vec3 p, float kind, float grid, float speed, float streaks, float amount, vec3 tint) {
    vec2 w = p.xy * grid;
    float t = time * speed, k;
    if (kind < 0.5) k = 0.05 + 0.3 * streaks * step(1.0 - amount * 0.19, fxHash13(vec3(floor(w * 8.0), mod(floor(t * 3.0), 997.0))));
    else if (kind < 1.5) k = streaks * step(1.0 - amount * 0.375, fxHash13(vec3(floor(vec2(w.x + w.y, w.x - w.y) * 4.0 + vec2(t * 2.0, 0.0)), 7.0)));
    else k = streaks * step(1.0 - amount, fxHash13(vec3(floor(vec2(w.x * 8.0, (w.y + t * 5.0) * 2.0)), 7.0)));
    return vec4(tint + k, 1.0);
}

//# node black_water | Dark water | Liquid | timmy
//# about Dark water with slow lazy ripples that catch a lamp.
//# use picture
//# knob scale Scale 60 900 300
//# knob speed Speed 0 5 1
//# knob waves Wave_height 0 3 1
//# knob shine Shine 0 2 0.55
//# knob gloss Shine_sharpness 5 150 60
//# color dark Dark_color 0.05 0.09 0.13
//# color tint Light_color 0.1 0.2 0.25
vec4 black_water(vec3 p, float scale, float speed, float waves, float shine, float gloss, vec3 dark, vec3 tint) {
    vec2 w = p.xy * scale;
    float t = time * speed;
    vec3 a = fxNd(w * 0.035 + vec2(t * 0.16, t * 0.10)), b = fxNd(w * 0.080 - vec2(t * 0.14, -t * 0.19) + 5.0), e = fxNd(w * 0.19 + t * 0.2);
    vec3 n = vec3(-(a.yz * 0.30 + b.yz * 0.26 + e.yz * 0.14) * waves, 1.0);
    vec3 c = fxLit(mix(dark, tint, fxFd(w * 0.012 + 3.0).x), n, gloss, shine);
    c += c * smoothstep(0.55, 0.9, a.x) * 0.4;
    return vec4(c, 1.0);
}

//# node rain_rings | Rain on water | Liquid | ggscapes
//# about Rings spreading where drops fall into a puddle.
//# use picture
//# knob scale Size_of_the_view 2 40 8
//# knob rain Rain 0 1 0.7
//# knob speed Speed 0 5 1.4
//# knob rings Ring_fineness 10 120 46
//# knob bright Ring_brightness 0 4 1
//# color tint Water_color 0.07 0.11 0.14
//# color sky Sky_color 0.62 0.72 0.8
vec4 rain_rings(vec3 p, float scale, float rain, float speed, float rings, float bright, vec3 tint, vec3 sky) {
    vec2 n = vec2(0.0), w = p.xy * scale;
    for (int k = 0; k < 2; k++) {
        float fk = float(k);
        vec2 q = w * (k == 0 ? 1.7 : 2.6) + fk * 7.3, id = floor(q);
        float h = fxHash12(id + 81.0 + fk), t = time * speed + h;
        float on = step(fxHash13(vec3(id, 83.0 + fk + mod(floor(t), 64.0) * 2.0)), 0.25 * step(0.001, rain) + 0.75 * rain);
        vec2 e = fract(q) - 0.5 - 0.3 * (vec2(fxHash12(id + 185.0 + fk), fxHash12(id + 287.0 + fk)) - 0.5);
        float l = length(e), r = fract(t) * 0.36;
        n += e / max(l, 1e-3) * sin(clamp((l - r) * rings, -FXPI, FXPI)) * (1.0 - fract(t)) * on;
    }
    n *= 0.30 * bright;
    float up = 0.22 + 0.10 * p.y + dot(n, vec2(-0.6, 0.8)) * 1.2;
    return vec4(mix(tint, sky, clamp(up, 0.0, 1.0)), 1.0);
}

float fxNetRaw(vec2 p, float t) {
    vec2 q = p * 0.22;
    q += vec2(sin(q.y * 1.3 + t * 0.8), sin(q.x * 1.1 - t * 0.6)) * 0.9;
    q += vec2(sin(q.y * 2.3 - t * 0.5), sin(q.x * 2.1 + t * 0.7)) * 0.35;
    float w = min(abs(sin(q.x * 2.0)), abs(sin(q.y * 2.0)));
    return pow(1.0 - w, 4.0);
}

//# node sea_floor | Sea floor light | Liquid | crabfox
//# about Rippled sand with a blurry net of sunlight crawling over it, like an old game console.
//# use picture
//# knob scale Size_of_the_view 10 150 45
//# knob speed Speed 0 5 1
//# knob net Light_strength 0 2 0.6
//# knob texel Blur 0.1 5 1.15
//# color dark Dark_sand 0.22 0.26 0.26
//# color sand Light_sand 0.42 0.44 0.36
//# color tint Light_color 0.35 0.8 0.9
vec4 sea_floor(vec3 p, float scale, float speed, float net, float texel, vec3 dark, vec3 sand, vec3 tint) {
    vec2 q = p.xy * scale;
    float rip = sin(q.y * 0.45 + sin(q.x * 0.07) * 2.5) * 0.5 + 0.5, t = floor(time * speed * 12.0) / 12.0;
    vec3 c = mix(dark, sand, rip * (0.6 + 0.4 * fxNoise(q * 0.05)));
    vec2 g = q / texel - 0.5, i = floor(g), f = fract(g);
    float a = fxNetRaw((i + vec2(0.5, 0.5)) * texel, t), b = fxNetRaw((i + vec2(1.5, 0.5)) * texel, t);
    float d = fxNetRaw((i + vec2(0.5, 1.5)) * texel, t), e = fxNetRaw((i + vec2(1.5, 1.5)) * texel, t);
    c += tint * mix(mix(a, b, f.x), mix(d, e, f.x), f.y) * 1.25 * net;
    return vec4(c, 1.0);
}

//# node open_sea | Under the sea | Liquid | crabfox
//# about Open water, dark below and bright above, with rays fanning down.
//# use picture
//# knob rays Rays 0 2 0.32
//# knob fine Ray_fineness 0.2 4 1
//# knob speed Speed 0 8 1
//# knob tall How_far_up_and_down 0.3 2 1.1
//# color deep Color_below 0.005 0.03 0.08
//# color tint Color_in_the_middle 0.05 0.3 0.46
//# color top Color_above 0.28 0.72 0.84
//# color ray Ray_color 0.4 0.8 0.85
vec4 open_sea(vec3 p, float rays, float fine, float speed, float tall, vec3 deep, vec3 tint, vec3 top, vec3 ray) {
    vec3 d = normalize(vec3(p.xy * tall * 1.6, -1.0));
    float h = d.y, t = time * speed;
    vec3 c = mix(deep, tint, smoothstep(-0.55, 0.0, h));
    c = mix(c, top, smoothstep(0.04, 0.75, h));
    float a = d.x / (1.25 - h) * fine;
    float r = fxNoise(vec2(a * 7.0 + t * 0.12, t * 0.15)) * 0.6 + fxNoise(vec2(a * 19.0 - t * 0.22, 3.0 + t * 0.1)) * 0.4;
    r = smoothstep(0.45, 0.9, r) * smoothstep(-0.35, 0.45, h);
    return vec4(c + ray * r * rays, 1.0);
}

// ==================================================== signals

//# node hologram_ball | Hologram | Signals | spak
//# about A see-through ball of light with scan lines and a bright rim.
//# use picture
//# knob size Size 0.1 1 0.8
//# knob lines Scan_lines 5 200 40
//# knob speed Speed -20 20 6
//# knob body Body_strength 0 1 0.18
//# knob rim Rim_strength 0 2 0.7
//# knob glitch Flicker 0 1 0
//# color tint Color 0.3 0.8 1
vec4 hologram_ball(vec3 p, float size, float lines, float speed, float body, float rim, float glitch, vec3 tint) {
    float slip = glitch * 0.05 * step(0.85, fxHash12(vec2(floor(p.y * 24.0), floor(mod(time, 100.0) * 12.0))));
    vec2 u = (p.xy + vec2(slip, 0.0)) * 2.0 / size;
    float r = dot(u, u);
    if (r >= 1.0) return vec4(0.0);
    float f = pow(1.0 - sqrt(1.0 - r), 2.0), scan = 0.75 + 0.25 * sin(u.y * lines - time * speed);
    float a = clamp((body + f * rim) * scan * (1.0 - glitch * 0.4 * fxHash12(vec2(floor(mod(time, 100.0) * 20.0), 5.0))), 0.0, 1.0);
    return vec4(tint * (0.7 + f) * a, a);
}

//# node hologram_map | Hologram map | Signals | warr
//# about Glowing height lines of a landscape on a dark plate.
//# use picture
//# knob scale Size_of_the_land 0.5 10 2.2
//# knob levels Height_lines 2 40 11
//# knob speed Drift 0 1 0.06
//# knob water Water_level 0 0.6 0.32
//# knob bright Brightness 0 4 1.2
//# color tint Line_color 0.4 1 0.9
//# color sea Water_color 0.2 0.5 1
//# color plate Plate_color 0.02 0.06 0.075
vec4 hologram_map(vec3 p, float scale, float levels, float speed, float water, float bright, vec3 tint, vec3 sea, vec3 plate) {
    vec3 q = vec3(p.xy * scale + vec2(time * speed, 0.0), 2.5);
    float e = px * scale, h = fbm(q, 4) * levels, hx = fbm(q + vec3(e, 0.0, 0.0), 4) * levels, hy = fbm(q + vec3(0.0, e, 0.0), 4) * levels;
    float fw = max(abs(hx - h) + abs(hy - h), 0.001), d = abs(fract(h + 0.5) - 0.5) / fw;
    float major = mod(floor(h + 0.5), 4.0) < 0.5 ? 0.55 : 0.3, k = (1.0 - smoothstep(0.4, 1.2, d)) * major;
    vec3 ink = tint;
    if (h < water * levels) {
        vec2 u = q.xy * 45.0;
        if (sin(u.y * 1.6 + sin(u.x * 0.6) * 1.5) > 0.85) k = max(k, 0.35);
        ink = sea;
    }
    return vec4(plate + ink * k * bright, 1.0);
}

//# node build_grid | Building grid | Signals | spak
//# about Thin blue squares that fade away from the middle.
//# use picture
//# knob grid Squares_high 2 60 14
//# knob wide Line_width 0.005 0.2 0.018
//# knob reach Reach 0.1 2 0.7
//# knob bright Brightness 0 3 1
//# color tint Color 0.35 0.75 1
vec4 build_grid(vec3 p, float grid, float wide, float reach, float bright, vec3 tint) {
    vec2 f = abs(fract(p.xy * grid) - 0.5);
    float d = 0.5 - max(f.x, f.y), w = px * grid;
    float l = 1.0 - smoothstep(wide - w, wide + w, d), fade = clamp(1.0 - length(p.xy) / reach, 0.0, 1.0);
    float a = clamp(l * fade * fade * bright, 0.0, 1.0);
    return vec4(tint * a, a);
}

//# node running_arrows | Running arrows | Signals | mercury
//# about Arrows that run along a conveyor belt.
//# use picture
//# knob count Arrows 0.5 12 2
//# knob speed Speed -10 10 3
//# knob bend Pointedness -4 4 1.3
//# knob thick Thickness 0.05 0.9 0.34
//# knob bright Glow 0 2 0.55
//# color tint Arrow_color 0.3 0.62 1
//# color plate Belt_color 0.07 0.075 0.085
vec4 running_arrows(vec3 p, float count, float speed, float bend, float thick, float bright, vec3 tint, vec3 plate) {
    float ch = fract(p.x * count - time * speed + abs(p.y) * bend);
    float a = smoothstep(0.0, 0.08, ch) * (1.0 - smoothstep(thick, thick + 0.08, ch)) * (1.0 - smoothstep(0.40, 0.48, abs(p.y)));
    return vec4(mix(plate, tint, a * 0.6) + tint * a * bright, 1.0);
}

//# node magnet_rings | Magnet rings | Signals | mercury
//# about Rings that run inward to pull or outward to push, with a plus or minus.
//# use picture
//# choice way Direction Pull|Push 0
//# knob rings Rings 1 20 5
//# knob speed Speed 0 6 1.3
//# knob sharp Ring_sharpness 1 20 4
//# knob sign_ Sign_brightness 0 4 2.2
//# color pull Pull_color 0.45 0.8 1
//# color push Push_color 1 0.3 0.1
vec4 magnet_rings(vec3 p, float way, float rings, float speed, float sharp, float sign_, vec3 pull, vec3 push) {
    vec2 g = p.xy;
    bool out1 = way > 0.5;
    vec3 k = out1 ? push : pull;
    float r = length(g), disc = 1.0 - smoothstep(0.45, 0.47, r), q = 0.5 + 0.5 * cos((r * rings - (out1 ? time : -time) * speed) * FXTAU);
    q = pow(q, sharp) * smoothstep(0.17, 0.24, r) * (1.0 - smoothstep(0.36, 0.47, r));
    float bars = (1.0 - smoothstep(0.11, 0.12, abs(g.x))) * (1.0 - smoothstep(0.025, 0.035, abs(g.y)));
    if (out1) bars = max(bars, (1.0 - smoothstep(0.11, 0.12, abs(g.y))) * (1.0 - smoothstep(0.025, 0.035, abs(g.x))));
    vec3 c = vec3(0.03) * disc + k * (q * 0.9 + bars * sign_ + (1.0 - smoothstep(0.0, 0.025, abs(r - 0.445))) * 1.2);
    return vec4(c, disc);
}

//# node fading_arc | Fading arc | Signals | ggtracker
//# about A turning arc with a bright head and a tail that fades out.
//# use picture
//# knob size Size 0.1 1 0.8
//# knob inner Hole 0 0.98 0.82
//# knob sweep Length 0.05 1 0.7
//# knob fall Tail_fades_how_fast 0.2 6 1.7
//# knob speed Turns_per_second -4 4 0.5
//# color tint Color 0.3 0.75 1
vec4 fading_arc(vec3 p, float size, float inner, float sweep, float fall, float speed, vec3 tint) {
    vec2 u = p.xy * 2.0 / size;
    float R = 0.5 * size / px, r = length(u), sw = sweep * FXTAU;
    float a = clamp(min(1.0 - r, r - inner) * R + 0.5, 0.0, 1.0);
    float g = atan(u.x, u.y + 1e-6) - time * speed * FXTAU;
    g -= floor(g / FXTAU) * FXTAU;
    a *= g > sw ? clamp(0.5 - min(g - sw, FXTAU - g) * r * R, 0.0, 1.0) * step(g - sw, FXTAU - g) : pow(g / sw, fall);
    return vec4(tint * a, a);
}

//# node afterimage | Afterimage | Signals | hearsay
//# about Whatever was bright stays for a while, spreads a little and turns cold.
//# use picture
//# in light picture
//# history 1
//# knob keep How_long_it_stays 0.5 0.999 0.95
//# knob bleed Spreading 0 1 0.3
//# knob cold Turns_cold 0 0.3 0.04
//# color tint Cold_color 0.42 0.78 1
vec4 afterimage(vec3 p, float keep, float bleed, float cold, vec3 tint) {
    vec2 q = p.xy;
    vec4 s = light(q), o = last(q);
    vec4 nb = (last(q + vec2(px, 0.0)) + last(q - vec2(px, 0.0)) + last(q + vec2(0.0, px)) + last(q - vec2(0.0, px))) * 0.25;
    o = mix(o, nb, bleed * 0.5);
    vec3 w = vec3(0.3, 0.5, 0.2), old = o.rgb * keep;
    old = mix(old, dot(old, w) * tint * 0.85, cold);
    return vec4(max(s.rgb, old), max(s.a, o.a * keep));
}

// ==================================================== air and light, over a scene

//# node ground_fog | Ground fog | Air and light | touch-grass
//# about Fog that lies on the ground, thins out with height and glows towards the sun.
//# use screen
//# in scene field.color 0.35 0.4 0.42
//# knob dens Thickness 0 0.3 0.03
//# knob high Height 0.2 60 5
//# knob level Ground_level -20 20 0
//# knob ahead Glow_towards_the_sun 0 0.95 0.7
//# knob sun Sun_strength 0 20 4
//# color sunC Sun_color 1 0.85 0.65
//# color amb Sky_light 0.5 0.6 0.72
vec4 ground_fog(vec3 p, float dens, float high, float level, float ahead, float sun, vec3 sunC, vec3 amb) {
    vec4 s = scene(p);
    vec3 dir = rayDir(p.xy);
    float d = clamp(distAt(p.xy), 0.0, 4000.0), k = dir.y / high, e = dens * exp(clamp(-(camPos.y - level) / high, -20.0, 4.0));
    float o = abs(k * d) < 1e-4 ? e * d : e * (1.0 - exp(clamp(-k * d, -60.0, 12.0))) / k;
    float t = exp(-max(o, 0.0));
    vec3 j = 0.95 * (sunC * sun * fxPhase(dot(dir, sunDir), ahead) + amb);
    return vec4(s.rgb * t + j * (1.0 - t), s.a * t + 1.0 - t);
}

//# node rolling_fog | Rolling fog | Air and light | touch-grass
//# about Uneven fog with thick and thin banks that drift past in the wind.
//# use screen
//# in scene field.color 0.35 0.4 0.42
//# knob dens Thickness 0 0.3 0.05
//# knob high Height 0.2 60 6
//# knob uneven Unevenness 0 2 1
//# knob size Size_of_the_banks 1 60 12
//# knob wind Wind 0 10 1.5
//# knob reach Reach 10 400 90
//# knob steps Quality 8 48 24 1
//# color sunC Sun_color 1 0.85 0.65
//# color amb Sky_light 0.5 0.6 0.72
vec4 rolling_fog(vec3 p, float dens, float high, float uneven, float size, float wind, float reach, float steps, vec3 sunC, vec3 amb) {
    vec4 s = scene(p);
    vec3 dir = rayDir(p.xy), ins = vec3(0.0), drift = vec3(0.8, 0.15, 0.5) * wind * time;
    float tEnd = clamp(distAt(p.xy), 0.0, reach), dt = tEnd / steps, j = fxIgn(fxPix(p.xy)), T = 1.0;
    vec3 src = 0.95 * (sunC * 4.0 * fxPhase(dot(dir, sunDir), 0.7) + amb);
    int n = int(steps + 0.5);
    for (int i = 0; i < n; i++) {
        vec3 Q = camPos + dir * ((float(i) + j) * dt);
        float f = dens * exp(-max(Q.y, 0.0) / high);
        float k = fbm((Q - drift) / size * 3.0, 3) * 0.65 + vnoise((Q - drift * 1.7) / (size * 0.37) * 3.0) * 0.35;
        f *= max(1.0 + uneven * (k * 2.0 - 1.0) * 1.6, 0.0);
        float e = exp(-f * dt);
        ins += T * src * (1.0 - e);
        T *= e;
        if (T < 0.01) break;
    }
    return vec4(s.rgb * T + ins, s.a * T + 1.0 - T);
}

//# node patchy_haze | Patchy haze | Air and light | duel
//# about Loose patches of colored haze hanging in a room, plus thick fog far away.
//# use screen
//# in scene field.color 0.35 0.4 0.42
//# knob haze Haze 0 3 0.8
//# knob scale Patch_size 0.2 5 1
//# knob speed Drift 0 5 1
//# knob far Fog_distance 5 500 70
//# knob steps Quality 4 40 12 1
//# color tint Haze_color 0.55 0.5 0.62
//# color fogC Far_fog_color 0.12 0.1 0.16
vec4 patchy_haze(vec3 p, float haze, float scale, float speed, float far, float steps, vec3 tint, vec3 fogC) {
    vec4 s = scene(p);
    float d = clamp(distAt(p.xy), 0.0, 4000.0), k = d / far, away = 1.0 - exp(-k * k);
    vec4 c = vec4(mix(s.rgb, fogC, away), mix(s.a, 1.0, away));
    float st = min(d, 50.0) / steps, j = fxIgn(fxPix(p.xy)), T = 1.0;
    vec3 dir = rayDir(p.xy), wind = vec3(0.56, 0.08, 0.22) * time * speed, S = vec3(0.0);
    int n = int(steps + 0.5);
    for (int i = 0; i < n; i++) {
        vec3 q = (camPos + dir * ((float(i) + j) * st) + wind) * 0.176 / scale;
        float v = vnoise(q) * 0.65 + vnoise(q * 2.3 + vec3(7.1, 3.7, 1.3)) * 0.35;
        float a = 1.0 - exp(-haze * 0.112 * smoothstep(0.32, 0.8, v) * st);
        S += T * a * tint * 1.08;
        T *= 1.0 - a;
    }
    return vec4(c.rgb * T + S, c.a * T + 1.0 - T);
}

//# node forest_light | Light through trees | Air and light | mee-channel
//# about Beams of sun that fall through gaps in the leaves into misty air.
//# use screen
//# in scene field.color 0.2 0.24 0.16
//# knob dens Thickness 0 0.05 0.012
//# knob gaps Gaps_in_the_leaves 0 1 0.45
//# knob size Size_of_the_gaps 0.3 10 2
//# knob sun Sun_strength 0 6 2
//# knob reach Reach 20 420 150
//# knob steps Quality 8 48 30 1
//# color sunC Sun_color 1 0.86 0.6
//# color fogC Air_color 0.32 0.4 0.42
vec4 forest_light(vec3 p, float dens, float gaps, float size, float sun, float reach, float steps, vec3 sunC, vec3 fogC) {
    vec4 s = scene(p);
    vec3 d = rayDir(p.xy), I0 = vec3(0.0);
    float L = clamp(distAt(p.xy), 0.0, reach), j = fxIgn(fxPix(p.xy)), T = 1.0, prev = 0.0;
    float mu = dot(d, sunDir), g = 0.72, ph = (1.0 - g * g) / pow(1.0 + g * g - 2.0 * g * mu, 1.5) * 0.30 + 0.20;
    int n = int(steps + 0.5);
    for (int i = 0; i < n; i++) {
        float f = (float(i) + j) / steps, t = L * f * f;
        f = (float(i) + 1.0) / steps;
        float ds = L * f * f - prev;
        prev = L * f * f;
        vec3 q = camPos + d * t;
        float den = dens * (0.25 + exp(-max(q.y, 0.0) / 16.0)) * (t < 60.0 ? 0.65 + 0.7 * vnoise(q * 0.22 + vec3(time * 0.12, 0.0, 0.0)) : 1.0);
        vec2 c = (q.xz - sunDir.xz * q.y / max(sunDir.y, 0.15)) / size;
        float lit = smoothstep(0.75 - gaps * 0.5, 0.87 - gaps * 0.5, fxNoise(c) * 0.7 + fxNoise(c * 2.7 + time * 0.05) * 0.3);
        float a = 1.0 - exp(-den * ds);
        I0 += T * a * (fogC + sunC * sun * lit * ph);
        T *= 1.0 - a;
    }
    return vec4(s.rgb * T + I0, s.a * T + 1.0 - T);
}

//# node sun_shafts | Sun shafts | Air and light | touch-grass
//# about Rays around the sun, cut by whatever stands in front of it.
//# use screen
//# in scene field.color 0.35 0.45 0.6
//# knob haze Haze 0 0.05 0.006
//# knob sun Sun_strength 0 30 8
//# knob ahead Gathered_around_the_sun 0 0.95 0.75
//# knob decay Ray_length 0.85 1 0.96
//# knob far Sky_begins_at 50 5000 800
//# knob steps Quality 8 48 40 1
//# color sunC Sun_color 1 0.86 0.66
vec4 sun_shafts(vec3 p, float haze, float sun, float ahead, float decay, float far, float steps, vec3 sunC) {
    vec4 s = scene(p);
    vec3 dir = rayDir(p.xy), top = rayDir(vec2(0.0, 0.5));
    float k = dot(top, camUp) / max(dot(top, camFwd), 1e-3), z = dot(sunDir, camFwd), shaft = 1.0;
    float on = smoothstep(0.05, 0.3, z);
    if (z > 0.05) {
        vec2 at = vec2(dot(sunDir, camRight), dot(sunDir, camUp)) / z * 0.5 / max(k, 1e-3), to = at - p.xy;
        float acc = 0.0, wsum = 0.0, w = 1.0, wide = 0.5 * res.x / res.y;
        int n = int(steps + 0.5);
        for (int i = 0; i < n; i++) {
            vec2 q = p.xy + to * (float(i) + 0.5) / steps;
            bool off = abs(q.x) > wide || abs(q.y) > 0.5;
            acc += (off ? 1.0 : step(far, distAt(q))) * w;
            wsum += w;
            w *= decay;
        }
        shaft = acc / wsum;
    }
    float T = exp(-haze * min(max(distAt(p.xy), 0.0), far));
    vec3 ins = (1.0 - T) * 0.9 * sunC * sun * fxPhase(dot(dir, sunDir), ahead) * mix(0.0, shaft, on);
    return vec4(s.rgb * mix(1.0, T, 0.5) + ins, s.a);
}

vec3 fxDeepLight(float depth, float reach) { return exp(-max(depth, 0.0) / reach * vec3(2.8, 1.55, 1.2)); }
float fxRipple(vec2 p, float t0) {
    float t = t0 * 0.45 + 23.0;
    vec2 q = mod(p * 0.72, FXTAU) - 250.0, i = q;
    float c = 1.0;
    for (int n = 0; n < 4; n++) {
        float a = t * (1.0 - 3.5 / float(n + 1));
        i = q + vec2(cos(a - i.x) + sin(a + i.y), sin(a - i.y) + cos(a + i.x));
        c += 1.0 / length(vec2(q.x / (sin(i.x + a) / 0.005), q.y / (cos(i.y + a) / 0.005)));
    }
    c = 1.17 - pow(c / 4.0, 1.4);
    return clamp(pow(abs(c), 8.0), 0.0, 1.6);
}

//# node under_water | Under water | Air and light | ggscapes
//# about Puts the scene under the sea: red goes first, far things vanish, rays move with the waves.
//# use screen
//# in scene field.color 0.4 0.4 0.36
//# knob level Water_level -20 60 12
//# knob clear How_far_one_sees 5 200 45
//# knob deep How_deep_light_goes 5 150 40
//# knob rays Rays 0 3 1
//# knob speed Speed 0 4 1
//# color tint Water_color 0.08 0.36 0.46
//# color sunC Sun_color 1 0.95 0.82
vec4 under_water(vec3 p, float level, float clear, float deep, float rays, float speed, vec3 tint, vec3 sunC) {
    vec4 s = scene(p);
    vec3 V = rayDir(p.xy);
    float a = 0.0, b = clamp(distAt(p.xy), 0.0, 2000.0), y = camPos.y - level;
    if (abs(V.y) < 1e-5) { if (y > 0.0) return s; }
    else {
        float t = -y / V.y;
        if (y > 0.0 && V.y > 0.0) return s;
        if (V.y < 0.0) a = max(a, t); else b = min(b, t);
    }
    float path = max(b - a, 0.0);
    if (path <= 0.0) return s;
    float mu = max(dot(V, sunDir), 0.0);
    vec3 l = fxDeepLight(level - (camPos.y + V.y * (a + min(path, clear * 0.55))), deep), body = tint * l * 1.25 + sunC * l * l * pow(mu, 6.0) * 0.22;
    vec3 c = s.rgb * exp(-path / clear * vec3(0.95, 0.40, 0.30));
    float keep = exp(-pow(path * 1.3 / clear, 1.4));
    c = mix(body, c, keep);
    float sum = 0.0, ds = min(path, clear * 1.1) / 10.0, j = fxIgn(fxPix(p.xy)), tt = time * speed;
    for (int i = 0; i < 10; i++) {
        vec3 q3 = camPos + V * (a + ds * (float(i) + j));
        float dep = level - q3.y;
        vec2 q = q3.xz + sunDir.xz * dep / max(sunDir.y, 0.25);
        float n = fxNoise(q * 0.55 + tt * vec2(0.30, 0.21)) * fxNoise(q * 0.23 - tt * vec2(0.11, 0.17) + 92.0);
        sum += smoothstep(0.30, 0.62, n) * fxDeepLight(dep * 1.3, deep).g;
    }
    c += sunC * (tint * 0.7 + 0.25) * sum * ds / clear * 0.55 * (0.35 + 0.65 * mu * mu) * rays;
    return vec4(c, 1.0 - keep * (1.0 - s.a));
}

//# node water_caustics | Water caustics | Air and light | ggscapes
//# about The bright moving net that waves throw on everything below the water.
//# use screen
//# in scene field.color 0.45 0.45 0.4
//# knob level Water_level -20 60 6
//# knob scale Net_size 0.1 10 1
//# knob bright Net_brightness 0 5 1.9
//# knob dark Between_the_net 0 1 0.5
//# knob speed Speed 0 5 1
//# color tint Color 1 1 1
vec4 water_caustics(vec3 p, float level, float scale, float bright, float dark, float speed, vec3 tint) {
    vec4 s = scene(p);
    vec3 w = posAt(p.xy);
    float dep = level - w.y, d = distAt(p.xy);
    if (dep <= 0.0) return s;
    float close_ = 1.0 - smoothstep(0.03, 0.30, d * px / scale);
    float k = close_ * smoothstep(0.0, 0.7, dep) * exp(-dep / 28.0);
    if (k <= 0.001) return s;
    vec2 q = (w.xz + sunDir.xz * dep / max(sunDir.y, 0.25)) / scale;
    return vec4(s.rgb * mix(vec3(0.92), dark + bright * fxRipple(q, time * speed) * tint, k), s.a);
}

//# node rain_streaks | Rain streaks | Air and light | cooking-hanma
//# about Thin streaks of rain falling in front of the scene.
//# use screen
//# in scene field.color 0.1 0.12 0.16
//# knob dens Rain 0 1 0.4
//# knob fine Fineness 20 400 90
//# knob len Streak_length 0.01 0.6 0.08
//# knob speed Speed 0 30 9
//# knob dim Darker_scene 0 1 0
//# color tint Color 0.25 0.28 0.35
vec4 rain_streaks(vec3 p, float dens, float fine, float len, float speed, float dim, vec3 tint) {
    vec4 s = scene(p);
    vec3 d = rayDir(p.xy);
    vec2 q = vec2(atan(d.x, -d.z) * fine, d.y * 14.0 + mod(time * speed, 1024.0));
    float r = fxHash12(vec2(floor(q.x), 7.0)), k = smoothstep(1.0 - len, 1.0, fract(q.y + r * 13.0)) * step(1.0 - dens, r);
    return vec4(s.rgb * (1.0 - dim * 0.7) + tint * k, s.a);
}

//# node pixel_rain | Pixel rain | Air and light | shmup
//# about Slanted rain in square pixels, like an old arcade game.
//# use screen
//# in scene field.color 0.34 0.38 0.26
//# knob rows Pixels_high 100 800 448 1
//# knob amount Rain 0 0.3 0.025
//# knob slant Slant -1 1 0.35
//# knob speed Speed 0 3 1
//# knob strong Drop_strength 0 1 0.55
//# knob dim Darker_scene 0 1 0.18
//# color tint Drop_color 0.7 0.76 0.85
vec4 pixel_rain(vec3 p, float rows, float amount, float slant, float speed, float strong, float dim, vec3 tint) {
    vec4 s = scene(p);
    vec2 q = floor(p.xy * rows);
    vec2 id = floor(vec2(q.x / 3.0, (q.y + mod(time * speed, 512.0) * 520.0 - q.x * slant) / 12.0));
    float on = step(1.0 - amount, fxHash12(id + 5.0)) * strong;
    return vec4(mix(s.rgb, tint, on) * (1.0 - dim), max(s.a, on));
}

//# node northern_lights | Northern lights | Air and light | skiibal
//# about Curtains of green and violet light hanging in the sky behind the scene.
//# use screen
//# in scene field.color 0.01 0.015 0.04
//# knob bright Brightness 0 4 1
//# knob speed Speed 0 10 1
//# knob bend Winding 0 8 3.4
//# knob far Sky_begins_at 50 5000 800
//# knob steps Quality 8 48 32 1
//# color low Color_at_the_bottom 0.1 1 0.42
//# color mid Color_in_the_middle 0.2 0.55 0.95
//# color top Color_at_the_top 0.75 0.18 0.8
vec4 northern_lights(vec3 p, float bright, float speed, float bend, float far, float steps, vec3 low, vec3 mid, vec3 top) {
    vec4 s = scene(p);
    vec3 d = rayDir(p.xy), acc = vec3(0.0);
    if (d.y < 0.03 || distAt(p.xy) < far) return s;
    float j = fxHash12(fxPix(p.xy)), t = time * speed;
    int n = int(steps + 0.5);
    for (int i = 0; i < n; i++) {
        float k = (float(i) + j) / steps, h = 1.0 + 1.25 * k;
        vec2 q = d.xz * h / (d.y + 0.10);
        q.y -= 1.4;
        float b = (fxFbm(q * 0.55 + vec2(t * 0.020, -t * 0.012), 3) - 0.45) * bend, y = q.y * 0.85 + b;
        float cell = fract(y * 0.62 + 0.5) - 0.5;
        float line = exp(-cell * cell * 380.0) + 0.22 * exp(-cell * cell * 40.0);
        float rays = 0.25 + 1.25 * fxNoise(vec2(q.x * 7.0 + b * 2.0 + t * 0.35, floor(y * 0.62 + 0.5) * 9.0 + t * 0.10));
        float patchy = 0.12 + 0.88 * smoothstep(0.20, 0.50, fxFbm(q * 0.33 + vec2(-t * 0.016, 4.0), 2));
        float fade = exp(-k * 2.6) * smoothstep(0.0, 0.06, k + 0.02);
        vec3 c = mix(low, mid, smoothstep(0.10, 0.45, k));
        c = mix(c, top, smoothstep(0.35, 0.90, k));
        acc += c * line * rays * patchy * fade;
    }
    acc *= 13.0 / steps * smoothstep(0.03, 0.22, d.y) * bright;
    float m = max(acc.r, max(acc.g, acc.b));
    if (m > 0.30) acc *= (0.30 + 0.50 * (1.0 - exp(-(m - 0.30) / 0.50))) / m;
    return vec4(s.rgb + acc * (1.0 - min(s.rgb, vec3(1.0)) * 0.6), s.a);
}

//# node sonar_ping | Sonar ping | Air and light | hearsay
//# about A ring of cold light runs outward from you and shows the shape of the scene.
//# use screen
//# in scene field.color 0.3 0.3 0.3
//# knob speed Speed 1 60 12
//# knob reach Reach 5 200 40
//# knob wide Ring_width 0.05 5 0.5
//# knob bright Brightness 0 8 2.5
//# knob dim Darkness 0 1 0.85
//# knob lines Lines_per_meter 0 20 5
//# color tint Color 0.22 0.8 1
vec4 sonar_ping(vec3 p, float speed, float reach, float wide, float bright, float dim, float lines, vec3 tint) {
    vec4 s = scene(p);
    vec3 w = posAt(p.xy);
    float r = distAt(p.xy), R = mod(time * speed, reach), x = (r - R) / wide;
    float band = (exp(-min(x * x, 60.0)) + (x < 0.0 ? exp(x * 0.5) * 0.05 : 0.0)) * (1.0 - R / reach) * step(r, reach * 1.2);
    vec3 n = cross(posAt(p.xy + vec2(px, 0.0)) - w, posAt(p.xy + vec2(0.0, px)) - w);
    n /= max(length(n), 1e-9);
    float rim = 0.3 + 0.7 * pow(1.0 - min(abs(dot(n, rayDir(p.xy))), 1.0), 2.0), stripe = 0.75 + 0.25 * step(0.5, fract(w.y * lines));
    vec3 e = tint * band * rim * stripe * bright;
    return vec4(s.rgb * (1.0 - dim) + e * (0.5 + 0.8 * dot(s.rgb, vec3(0.33))), s.a);
}
