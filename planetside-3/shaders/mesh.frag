#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#include "common.glsl"
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 iN;
layout(location = 2) in vec4 C;
layout(location = 3) in vec3 M; // flash, cloaked, edge or for sculpted models which texture
layout(location = 5) in vec2 U;
layout(set = 0, binding = 9) uniform sampler2DArray paints; // the sculpted models' own: color, the owner's part
layout(set = 0, binding = 10) uniform sampler2DArray forms; // normal x and y, roughness, metal
layout(location = 4) in vec3 L; // the place on the model itself, where its texture is laid on
layout(location = 0) out vec4 o;
layout(set = 0, binding = 8) uniform sampler2DArray skins; // see skins.h: slope, lightness, wear
// plain, armor, hull, cloth, camo, rubber, steel, concrete, sheet, tread plate, stripes, gun, burlap, bark, rock, machinery
const float TILE[16] = float[16](1.2, .5, 2.6, .30, 1.1, .36, .5, 4., 2.4, .9, 1.1, .20, .5, 1.5, 6., 2.4); // meters a picture covers
const float ROUGH[16] = float[16](.7, .48, .50, .95, .95, .80, .34, .92, .62, .46, .55, .50, 1., 1., .92, .52);
const float METAL[16] = float[16](0., .10, .10, 0., 0., 0., .95, 0., .25, .75, 0., .35, 0., 0., 0., .4);
const float WEARS[16] = float[16](.0, .8, .8, 0., 0., 0., 0., 0., .8, .6, 0., .8, 0., 0., 0., .4);
layout(location = 6) flat in uint K; // a gun's skin, as lookBits() in looks.h packs it
vec3 four(uint q) { vec3 v = vec3(q >> 8 & 15u, q >> 4 & 15u, q & 15u) / 15.; return v * v; }
vec2 shards(vec2 p, out float edge) { // the nearest of scattered points; edge: how far it is to the border of its cell
    vec2 i = floor(p), best = vec2(0);
    float a = 9., b = 9.;
    for (int y = -1; y < 2; y++)
        for (int x = -1; x < 2; x++) {
            vec2 c = i + vec2(x, y), q = c + vec2(hash(vec3(c, 1.)), hash(vec3(c, 2.))) - p;
            float d = dot(q, q);
            if (d < a) b = a, a = d, best = c;
            else if (d < b) b = d;
        }
    edge = sqrt(b) - sqrt(a);
    return best;
}
// the skins. p is the place on the gun in meters, one and the same for the whole gun, so a pattern runs on from piece to piece
vec3 skinned(int zone, vec3 p, inout float rough, inout float metal, inout float wear, out float shine) {
    int pat = int(K & 15u), fin = int(K >> 4 & 3u);
    vec3 A = four(K >> 8 & 4095u), B = four(K >> 20);
    shine = 0.;
    if ((K >> 6 & 1u) == 0u) A = mix(vec3(dot(A, vec3(.3, .6, .1))), A, .74) * .84, B = mix(vec3(dot(B, vec3(.3, .6, .1))), B, .74) * .84; // paint that has been outside for a while
    if (zone == 3) return mix(A, B, .45) * .75; // cloth is dyed, and stays cloth
    rough = fin == 0 ? .78 : fin == 1 ? .46 : fin == 2 ? .20 : .32, metal = fin == 3 ? .95 : 0., wear *= fin == 3 ? 0. : .55;
    bool line = pat >= 9 && pat != 13 && pat != 14; // where b is only an accent
    if (zone == 2) return line || pat == 6 ? A * .45 + .006 : B;
    vec2 s = vec2(p.z, p.y + abs(p.x) * .8);
    float f = 0., k = 1., e = 1.;
    if (pat == 2) {
        float m = noise(p * vec3(34, 34, 24)) * .74 + noise(p * 95.) * .26;
        f = smoothstep(.52, .535, m);
        if (noise(p * vec3(30, 30, 20) + 9.) * .78 + noise(p * 80. + 5.) * .22 > .63) f = 0., k = .30;
    } else if (pat == 3) {
        float h = hash(vec3(shards(s * vec2(26, 34), e), 5.));
        f = h > .62 ? 1. : 0., k = h < .25 ? .55 : 1.;
    } else if (pat == 4) {
        float w = sin(s.x * 95. + s.y * 38. + 7. * noise(p * 24.));
        f = smoothstep(.0, .12, w - .10 - .9 * (noise(p * 30. + 3.) - .35));
    } else if (pat == 5) {
        vec2 q = floor(s * 210.);
        float m = noise(vec3(q / 6.5, 2.)) * .8 + hash(vec3(q, 1.)) * .2;
        f = m > .55 ? 1. : 0., k = m < .36 ? 1.55 : 1.;
    } else if (pat == 6) f = fract(s.x * 4.3 + .15) < .36 ? smoothstep(-.06, .06, abs(fract((s.x + s.y) * 24.) - .5) - .25) : 0.;
    else if (pat == 7) k = .72 + .5 * noise(vec3(p.z * 9., p.y * 900., p.x * 900.)), f = .0;
    else if (pat == 8) f = smoothstep(.46, .62, noise(p * 21.) * .62 + noise(p * 75.) * .38), metal *= 1. - f, rough = mix(rough, .9, f), k = .8 + .4 * noise(p * 50.);
    else if (pat == 9) {
        vec2 q = s * 230.;
        float t = mod(floor(q.x) + floor(q.y), 4.) < 2. ? fract(q.x) : fract(q.y);
        k = (mod(floor(q.x) + floor(q.y), 4.) < 2. ? .55 : 1.25) * (.75 + .5 * sin(t * 3.14)), f = 1. - smoothstep(.0025, .0035, abs(p.y - .046 - p.z * .03));
    } else if (pat == 10) f = 3. - smoothstep(.0058, .0065, abs(s.y - .083)) - smoothstep(.0016, .0022, abs(s.y - .0965)) - smoothstep(.0020, .0026, abs(s.y - .0705));
    else if (pat == 11) {
        float h = (noise(p * vec3(18, 18, 13)) * .8 + noise(p * 40.) * .2) * 11.;
        f = mix(1. - smoothstep(.07, .15, abs(fract(h) - .5)), .22, smoothstep(.25, .8, fwidth(h))); // lines finer than a pixel would only flicker
    } else if (pat == 12) {
        shards(s * 30. + noise(p * 60.) * .5, e);
        f = 1. - smoothstep(.025, .085, e), k = .8 + .4 * hash(vec3(shards(s * 30., e), 3.));
    } else if (pat == 13) {
        vec2 q = s * vec2(95, 120);
        q.x += mod(floor(q.y), 2.) * .5;
        vec2 c = vec2(fract(q.x) - .5, fract(q.y));
        f = smoothstep(.38, .62, length(c * vec2(1, .8))), k = 1.25 - .6 * c.y;
    } else if (pat == 14) f = smoothstep(-.06, .42, p.z + (noise(p * 70.) - .5) * .10 + (hash(floor(p * 900.)) - .5) * .05);
    else if (pat == 15) {
        vec2 q = s * 74. + (noise(p * 130.) - .5) * .35, c = floor(q);
        float h = hash(vec3(c, 4.)), e1 = length(fract(q) - .5 - .3 * (vec2(hash(vec3(c, 5.)), hash(vec3(c, 6.))) - .5)) - .30 * hash(vec3(c, 7.)) - .05;
        f = (1. - smoothstep(-.03, .05, e1)) * step(.40, h);
    }
    f = clamp(f, 0., 1.);
    if ((K >> 6 & 1u) != 0u) shine = f;
    return mix(A * k, B, f);
}
void main() {
    vec3 n = normalize(iN), v = normalize(g.cam.xyz - P), px = dFdx(P), py = dFdy(P), ng = cross(px, py);
    if (dot(ng, v) < 0.) ng = -ng;
    int mat = int(C.w * 127. + .5);
    bool large = mat >= 32 && mat < 48; // a giant: the same materials, in plates as big as a door
    bool craft = mat >= 48 && mat < 64; // a vehicle built in code: the same plates, only smaller
    if (large) mat -= 32;
    if (craft) mat -= 48;
    if (mat != 100 && dot(n, ng) < 0.) n = -n;
    if (M.y > .5) { // cloaked: a shimmer that lets most of the picture through
        ivec2 q = ivec2(gl_FragCoord.xy);
        float f = pow(1. - abs(dot(n, v)), 2.);
        if (((q.x + q.y * 2) & 3) != 0 && f < .55) discard;
        o = vec4(haze(skyBase(reflect(-v, n)) * (.55 + .5 * f), P), 1);
        return;
    }
    vec3 c = C.rgb, r;
    if (mat > 100) {
        r = c * 2.3;
    } else {
        float rough = .06, metal = 0., wear = 0., lamp = 0., shine = 0.;
        if (mat == 100) {
            float k = floor(M.z + .5);
            vec2 dx = dFdx(U), dy = dFdy(U);
            vec4 t = textureGrad(paints, vec3(U, k), dx, dy), s = textureGrad(forms, vec3(U, k), dx, dy);
            c = t.rgb * mix(vec3(1), C.rgb / .16, t.a), rough = s.z, metal = s.w;
            if (K != 0u && t.a > .02) { // a vehicle or an armor in a skin: where it would have the army's color. Bit 7: the pattern is as big as a vehicle needs it
                float R = .5, Me = 0., We = 0.;
                vec3 q = skinned(1, L * ((K >> 7 & 1u) != 0u ? .08 : .36), R, Me, We, shine);
                c = mix(c, q * clamp(t.r / .16, .35, 1.6), t.a), rough = mix(rough, max(R, .2), t.a), metal = mix(metal, Me, t.a), shine *= t.a;
            }
            // the same sum as in tools/kit.py, turned round
            float side = dot(n, cross(px, py)) < 0. ? -1. : 1.;
            vec3 ta = cross(py, n) * side, tb = cross(n, px) * side, T = ta * dx.x + tb * dy.x, B = ta * dx.y + tb * dy.y;
            float q = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20));
            vec2 b = s.xy * 2. - 1.;
            if (dot(b, b) < .0004) b = vec2(0);
            vec3 m = n * sqrt(max(1. - dot(b, b), .02)) + (T * b.x + B * b.y) * q;
            // threads and grain are finer than the texture
            vec3 lx = dFdx(L), ly = dFdy(L), a = abs(cross(lx, ly));
            int w = a.x > a.y && a.x > a.z ? 0 : a.y > a.z ? 1 : 2;
            vec2 g2 = w == 0 ? L.zy : w == 1 ? L.xz : L.xy, gx = w == 0 ? lx.zy : w == 1 ? lx.xz : lx.xy, gy = w == 0 ? ly.zy : w == 1 ? ly.xz : ly.xy;
            bool cloth = rough > .86;
            float f = cloth ? 5. : 9.;
            if (rough > .12) {
                vec4 d = textureGrad(skins, vec3(g2 * f, cloth ? 3. : 0.), gx * f, gy * f);
                vec2 e = (d.xy * 2. - 1.) * (cloth ? .55 : .22);
                vec3 Tg = ta * gx.x + tb * gy.x, Bg = ta * gx.y + tb * gy.y;
                m += (Tg * e.x + Bg * e.y) * inversesqrt(max(max(dot(Tg, Tg), dot(Bg, Bg)), 1e-20));
                c *= mix(1., d.z * 2., cloth ? .7 : .3);
            }
            n = normalize(m);
            if (dot(n, v) < .02) n = normalize(n + v * (.02 - dot(n, v)));
            if (!studio()) {
                float d = .20 * smoothstep(.55, .98, n.y) * (.4 + .9 * noise(L * 2.3 + 3.));
                c = mix(c, vec3(g.pal[0].w, g.pal[1].w, g.pal[2].w), d), rough = mix(rough, .95, d), metal *= 1. - d;
            }
            if (rough < .12) mat = 80, c *= .7;
        } else if (mat < 16) {
            vec3 lx = dFdx(L), ly = dFdy(L), a = abs(cross(lx, ly)); // laid on from the side the surface faces most
            int k = a.x > a.y && a.x > a.z ? 0 : a.y > a.z ? 1 : 2;
            float s = 1. / (large ? TILE[mat] * 7. : craft ? 2.6 : TILE[mat]);
            vec2 uv, dx, dy;
            if (k == 0) uv = L.zy, dx = lx.zy, dy = ly.zy;
            else if (k == 1) uv = L.xz, dx = lx.xz, dy = ly.xz;
            else uv = L.xy, dx = lx.xy, dy = ly.xy;
            dx *= s, dy *= s;
            vec4 t = textureGrad(skins, vec3(uv * s + float(k) * .37, mat), dx, dy);
            vec2 b = t.xy * 2. - 1.;
            if (mat == 4) b += (textureGrad(skins, vec3(uv * 4., 3), dx * 4. / s, dy * 4. / s).xy * 2. - 1.) * .45;
            vec3 ta = cross(py, n), tb = cross(n, px), T = ta * dx.x + tb * dy.x, B = ta * dx.y + tb * dy.y;
            float q = inversesqrt(max(max(dot(T, T), dot(B, B)), 1e-20));
            bool hull = (large || craft) && (mat == 1 || mat == 2); // its own small panels would read as bricks at this size: only a hint of them stays
            n = normalize(n + (T * b.x + B * b.y) * q * (hull ? .22 : 1.15));
            c *= hull ? mix(1., t.z * 2., .28) : t.z * 2.;
            rough = ROUGH[mat], metal = METAL[mat], wear = t.w * WEARS[mat];
            if (mat == 4) c *= .38 + 1.2 * t.w; // four tones of camouflage
            else if (mat == 10) c = mix(vec3(.025), c, t.w);
            else if (mat == 15) lamp = smoothstep(.75, .95, t.w), wear = 0.;
            float near_ = 1. - smoothstep(10., 60., length(P - g.cam.xyz)), dirt = noise(L * 1.7 + 3.);
            if (M.z > .5 && WEARS[mat] > 0.) wear = max(wear, smoothstep(.42, .62, noise(L * 34.) * .55 + noise(L * 7.) * .45) * .75 * near_);
            int zone = K != 0u ? int(U.x * 65535. + .5) : 0;
            if (zone > 0) c = skinned(min(zone, 9) > 3 ? 1 : zone, L * (zone <= 3 ? 1. : large ? .018 : (K >> 7 & 1u) != 0u ? .08 : .36), rough, metal, wear, shine) * mix(1., t.z * 2., .7), lamp = 0.;
            if (hull) { // long welded plates, rivets along them, rust and soot running down
                const vec2 PL = vec2(11.5, 4.6);
                float big = craft ? .24 : 1.;
                vec3 L_ = L / big;
                uv /= big;
                vec2 w2 = (abs(dx) + abs(dy)) / (s * big) + 1e-4, q = uv / PL, cell;
                q.x += hash(vec3(floor(q.y * .5), float(k), 4.)) * 3.; // two rows share their joints, or it would look like a brick wall
                cell = floor(q);
                float h = hash(vec3(cell, 7. + float(k)));
                if (h > .72) q.x *= 2., cell.x = floor(q.x) + 91.; // some are only half as long
                vec2 e = min(fract(q), 1. - fract(q)) * vec2(h > .72 ? PL.x * .5 : PL.x, PL.y);
                float tone = hash(vec3(cell, 3.)), seam = 1. - smoothstep(.02, .035 + max(w2.x, w2.y), min(e.x, e.y));
                float sharp_ = 1. - smoothstep(.05, .25, max(w2.x, w2.y));
                vec2 r1 = abs(fract(uv * 2.9) - .5);
                float rivet = (1. - smoothstep(.10, .16, length(r1))) * (1. - smoothstep(.02, .05, abs(min(e.x, e.y) - .15))) * sharp_;
                float vent = hash(vec3(cell, 11.)) > .90 ? step(1.3, e.x) * step(1.2, e.y) *(.35 + .65 * step(.5, fract(uv.y * 5.))) : 0.;
                float run = k == 1 ? 0. : smoothstep(.45, .85, noise(vec3(uv.x * 2.2, uv.y * .22, float(k) * 9.))) * .5;
                c *= .90 + .17 * tone, c *= 1. - .55 * seam, c *= 1. + .5 * rivet, c = mix(c, vec3(.018), vent * .85);
                c = mix(c, vec3(.085, .05, .03), run * .55), rough = clamp(rough + .25 * run + .1 * (tone - .5), .1, 1.);
                float chip = noise(L_ * 1.1) * .45 + noise(L_ * 4.3) * .55; // paint comes off along the seams first
                wear = max(wear * .05, smoothstep(.62, .72, chip) * (1. - smoothstep(.04, .16, min(e.x, e.y))) * .35);
                c *= .78 * mix(.80, 1.06, smoothstep(.35, .65, noise(L_ * .16 + 5.)));
            }
            c = mix(c, vec3(.33, .32, .31), wear), metal = mix(metal, .9, wear), rough = mix(rough, .38, wear);
            c *= .80 + .38 * dirt;
            if (!studio()) { // dust settles on what lies flat
                float d = .34 * smoothstep(.45, .95, n.y) * (.4 + .9 * dirt) + .07;
                c = mix(c, vec3(g.pal[0].w, g.pal[1].w, g.pal[2].w), d), rough = mix(rough, .95, d), metal *= 1. - d;
            }
        } else if (mat == 90) { // leaves, needles and blades of grass
            rough = .78;
            c *= .78 + .44 * noise(P * 1.3);
        }
        if (!studio() && (mat < 16 || mat == 90)) {
            float sn = settled(normalize(iN).y, P.xz) * (mat == 90 ? .8 : .9);
            c = mix(c, vec3(.62, .66, .74), sn), rough = mix(rough, .9, sn), metal *= 1. - sn;
        }
        if (!studio()) c *= 1. - .25 * g.wx[1].z * (1. - metal), rough *= 1. - .35 * g.wx[1].z;
        float sk, nv = max(dot(n, v), 0.);
        vec3 l = lightAt(P, n, .9, sk), rf = reflect(-v, n), h = normalize(g.sun.xyz + v);
        vec3 sharp = rf.y > 0. ? skyBase(rf) : mix(skyBase(vec3(rf.x, .02, rf.z)), ambient(0.) * .7, smoothstep(0., .35, -rf.y));
        if (studio()) sharp = mix(vec3(.12), vec3(.75), smoothstep(-.3, .8, rf.y));
        vec3 soft = studio() ? mix(vec3(.24, .20, .17), vec3(.42, .52, .60), .5 + .5 * rf.y) : mix(ambient(0.) * .8, ambient(1.) * 1.1, .5 + .5 * rf.y), env = mix(sharp, soft, smoothstep(.1, .75, rough));
        if (mat == 80) env = mix(env, vec3(dot(env, vec3(.3, .6, .1))), .6); // dark glass does not turn into a blue sheet under a blue sky
        float a2 = rough * rough;
        a2 *= a2;
        float nh = max(dot(n, h), 0.), d = nh * nh * (a2 - 1.) + 1., gl = min(a2 / (3.14 * d * d) * .25, 9.) * max(dot(n, g.sun.xyz), 0.) * sk;
        if (mat == 80) {
            float fr = pow(1. - nv, 4.);
            r = c * l * .35 + env * (.22 + .9 * fr) + g.sunCol.rgb * pow(nh, 260.) * 5. * sk;
        } else {
            vec3 F0 = mix(vec3(.04), c, metal), F = F0 + (1. - F0) * pow(1. - nv, 5.) * (1. - rough) * .8;
            r = c * (1. - metal * .85) * l + env * F + g.sunCol.rgb * F0 * gl * 3.;
            r += lampLight * F0 * (metal * .6); // bare metal has little color of its own, but it throws lamps back
            r += lamp * vec3(1.6, 1.1, .5) + shine * c * 1.6;
            if (mat == 90) { // the sun shines through
                float back = max(dot(-n, g.sun.xyz), 0.);
                if (back > 0.) r += c * vec3(1.05, 1.1, .6) * g.sunCol.rgb * (back * .7 * shadowAt(P, -n) * clouded(P));
            }
        }
    }
    r = mix(r, vec3(2.2, 2.0, 1.8) * (studio() ? 1. : mix(1., .30, g.wx[3].z)), M.x * .5); // whoever is hit lights up; at night it takes far less to see it
    r = haze(r, P);
    if (!studio() && max(P.y, g.cam.y) > g.wx[3].y && abs(P.y - g.cam.y) > 20.) { // the tower stands through the clouds, and ships fly above them
        vec3 w = P - g.cam.xyz;
        vec4 k = overcast(normalize(w), length(w));
        r = mix(r, k.rgb, k.a);
    }
    o = vec4(r, 1);
}
