#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 nIn;
layout(location = 2) in vec4 vcol;
layout(location = 3) in vec4 vlight;
layout(location = 4) flat in uint type;
layout(location = 0) out vec4 o;

// must match world.h
const ivec3 N = ivec3(512, 64, 256);
const uint PLANK = 1u, PAPER = 2u, WAINS = 3u, PLASTER = 4u, VOIDST = 5u, BRICK = 6u, ASH = 7u, BONEB = 8u, RUG = 9u, TILE = 10u, LAMP = 11u, REDLAMP = 12u, PALELAMP = 13u,
    WINDOW = 14u, GRASS = 15u, GATE = 16u, GRATE = 17u, PAPER2 = 18u, HUSH = 19u, EMBER = 20u, SLABV = 21u, SLABP = 22u, CANDLET = 23u,
    FLAT = 40u, EMIS = 41u, LODGER = 42u, INK = 43u, GLOWC = 44u;

bool solid(ivec3 c) { if (any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, N))) return false; uint i = uint((c.y * N.z + c.z) * N.x + c.x); return ((occ[i >> 5] >> (i & 31u)) & 1u) != 0u; }

// walks the voxel grid from a to b: 0 if a block is in the way. This is what gives the lantern its hard shadows.
float trace(vec3 a, vec3 b) {
    vec3 d = b - a; ivec3 c = ivec3(floor(a)), e = ivec3(floor(b)); ivec3 st = ivec3(sign(d));
    vec3 inv = 1.0 / max(abs(d), vec3(1e-5)); vec3 t = mix(a - vec3(c), vec3(c) + 1.0 - a, greaterThan(d, vec3(0))) * inv;
    for (int i = 0; i < 40; i++) {
        if (c == e) return 1.0;
        if (t.x < t.y && t.x < t.z) { if (t.x > 1.0) return 1.0; c.x += st.x; t.x += inv.x; }
        else if (t.y < t.z) { if (t.y > 1.0) return 1.0; c.y += st.y; t.y += inv.y; }
        else { if (t.z > 1.0) return 1.0; c.z += st.z; t.z += inv.z; }
        if (solid(c)) return 0.0;
    }
    return 1.0;
}

vec3 material(uint t, vec2 uv, vec3 n, out float emis) {
    emis = 0.0; vec2 px = floor(uv * 16.0), b = floor(uv), q = mod(px, 16.0); float h = hash21(px), big = vnoise(uv * 0.6), stain = vnoise(uv * 1.7 + 9.0);
    bool top = abs(n.y) > 0.5;
    if (t == PLANK || t == SLABP) {
        float row = floor(px.y / 4.0); float off = floor(hash21(vec2(row, 3.0)) * 16.0); float seg = floor((px.x + off) / 22.0); float tone = hash21(vec2(row, seg));
        vec3 c = mix(vec3(0.15, 0.085, 0.045), vec3(0.24, 0.14, 0.075), tone); c *= 0.82 + 0.3 * hash21(vec2(floor(px.x / 5.0), px.y));
        if (mod(px.y, 4.0) == 3.0 || mod(px.x + off, 22.0) == 0.0) c *= 0.4; return c * (0.7 + 0.5 * big);
    }
    if (t == PAPER || t == PAPER2) {
        bool bad = t == PAPER2; vec3 a = bad ? vec3(0.17, 0.11, 0.10) : vec3(0.155, 0.19, 0.115), d = bad ? vec3(0.10, 0.055, 0.055) : vec3(0.105, 0.135, 0.085);
        vec3 c = mod(floor(px.x / 4.0), 2.0) == 0.0 ? a : d; vec2 m = mod(px + vec2(0.0, 8.0 * mod(floor(px.x / 8.0), 2.0)), vec2(8.0, 16.0)); if (bad) m.y = 15.0 - m.y;
        // the motif is a keyhole
        vec2 k = m - vec2(1.5, 9.5); if (length(k) < 1.9 || (abs(k.x) < 0.8 + (-k.y) * 0.15 && k.y < 0.0 && k.y > -5.0)) c *= bad ? 0.35 : 1.75;
        float damp = smoothstep(0.55, 0.85, stain); c = mix(c, c * vec3(0.45, 0.38, 0.28), damp); return c * (0.85 + 0.25 * h);
    }
    if (t == WAINS) { vec3 c = vec3(0.13, 0.07, 0.04) * (0.8 + 0.35 * hash21(vec2(px.x, floor(px.y / 6.0)))); if (q.y >= 14.0) c *= 1.7; else if (q.y == 13.0) c *= 0.4; else if (q.x == 0.0 || q.x == 8.0) c *= 0.45; if (q.y < 2.0) c *= 0.6; return c; }
    if (t == PLASTER) { vec3 c = vec3(0.25, 0.235, 0.20) * (0.75 + 0.35 * big + 0.08 * h); float cr = abs(vnoise(uv * 1.3 + 4.0) - 0.5); if (cr < 0.012) c *= 0.45; return mix(c, c * vec3(0.6, 0.45, 0.3), smoothstep(0.6, 0.9, stain)); }
    if (t == VOIDST || t == SLABV) { vec3 c = vec3(0.058, 0.060, 0.075) * (0.7 + 0.6 * h); float v = abs(vnoise(floor(uv * 16.0) / 16.0 * 1.9) - 0.5); if (v < 0.03) c = vec3(0.13, 0.115, 0.17); if (q.x == 0.0 || q.y == 0.0) c *= 0.55; return c; }
    if (t == BRICK) { float row = floor(px.y / 4.0); float x = px.x + 4.0 * mod(row, 2.0); vec3 c = mix(vec3(0.14, 0.075, 0.06), vec3(0.10, 0.07, 0.065), hash21(vec2(floor(x / 8.0), row))) * (0.75 + 0.4 * h); if (mod(px.y, 4.0) == 0.0 || mod(x, 8.0) == 0.0) c = vec3(0.045, 0.042, 0.04); return c; }
    if (t == ASH) return vec3(0.20, 0.20, 0.205) * (0.65 + 0.3 * h + 0.45 * big);
    if (t == BONEB) { vec3 c = vec3(0.33, 0.29, 0.22) * (0.75 + 0.25 * h + 0.2 * big); if (hash21(px + 7.0) > 0.94) c *= 0.4; if (q.x == 0.0 || q.y == 0.0) c *= 0.6; return c; }
    if (t == RUG) { if (!top) return vec3(0.15, 0.085, 0.045); vec3 c = vec3(0.20, 0.028, 0.03); if (q.y < 2.0 || q.y > 13.0) c = vec3(0.24, 0.17, 0.07); else if (abs(q.x - 7.5) + abs(q.y - 7.5) < 4.0) c = vec3(0.055, 0.03, 0.05); return c * (0.75 + 0.4 * h); }
    if (t == TILE) { bool w = mod(floor(px.x / 8.0) + floor(px.y / 8.0), 2.0) == 0.0; vec3 c = w ? vec3(0.27, 0.27, 0.24) : vec3(0.055, 0.06, 0.06); if (mod(px.x, 8.0) == 0.0 || mod(px.y, 8.0) == 0.0) c = vec3(0.07, 0.06, 0.05); return c * (0.6 + 0.4 * h + 0.3 * big); }
    if (t == LAMP || t == REDLAMP || t == PALELAMP) {
        bool rim = q.x < 2.0 || q.y < 2.0 || q.x > 13.0 || q.y > 13.0; if (rim) return vec3(0.06, 0.05, 0.04);
        emis = 1.0; float core = 1.0 - length(q - 7.5) / 11.0; return (t == LAMP ? vec3(1.9, 1.15, 0.5) : t == REDLAMP ? vec3(1.7, 0.10, 0.06) : vec3(0.55, 0.85, 1.05)) * (0.5 + core);
    }
    if (t == WINDOW) { bool bar = q.x < 1.0 || q.y < 1.0 || q.x > 14.0 || q.y > 14.0 || q.x == 7.0 || q.x == 8.0 || q.y == 8.0; if (bar) return vec3(0.14, 0.13, 0.11);
        float ti = views[pc.view].cam.w; float rn = step(0.93, hash21(vec2(px.x, floor(px.y * 0.25 + ti * 14.0 + hash21(vec2(px.x, 1.0)) * 20.0)))); emis = 1.0; return vec3(0.05, 0.075, 0.12) * (0.7 + 0.6 * q.y / 16.0) + rn * vec3(0.10, 0.13, 0.17); }
    if (t == GRASS) { if (!top && q.y < 13.0) return vec3(0.13, 0.085, 0.05) * (0.7 + 0.5 * h); return mix(vec3(0.12, 0.20, 0.06), vec3(0.26, 0.28, 0.09), big) * (0.7 + 0.5 * h); }
    if (t == GATE) { vec3 c = vec3(0.10, 0.15, 0.20) * (0.75 + 0.3 * hash21(vec2(px.x, floor(px.y / 5.0)))); if (q.x < 1.0 || q.y < 1.0 || q.x > 14.0 || q.y > 14.0) c *= 1.7; if (abs(q.x - q.y) < 1.0) c *= 0.5; return c; }
    if (t == GRATE) { if (!top) return vec3(0.06); return (mod(px.x, 4.0) < 2.0 && q.y > 1.0 && q.y < 14.0) ? vec3(0.004) : vec3(0.10, 0.10, 0.11) * (0.7 + 0.5 * h); }
    if (t == CANDLET) { vec3 c = vec3(0.20, 0.17, 0.12) * (0.7 + 0.4 * h); if (length(q - 7.5) < 5.0) c = vec3(0.26, 0.21, 0.12); return c; }
    return vcol.rgb;
}

void main() {
    View v = views[pc.view]; vec3 n = normalize(nIn); float time = v.cam.w; bool on = v.misc.x > 0.5; bool block = type < 40u;
    vec3 ip = wp - n * 0.001; vec2 uv = abs(n.y) > 0.5 ? ip.xz : (abs(n.x) > 0.5 ? ip.zy : ip.xy);
    if (type == GLOWC && on) discard;
    float alpha = 1.0, emis = 0.0; vec3 alb;
    if (type == HUSH || type == EMBER) {
        bool isSolid = (type == HUSH) != on; if ((pc.flag == 0u) != isSolid) discard;
        vec2 f = fract(uv), q = floor(f * 16.0); float edge = min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)); vec2 px = floor(uv * 16.0);
        if (isSolid) {
            if (type == HUSH) { // pale wax with shut eyes in it
                alb = vec3(0.10, 0.15, 0.17) * (0.6 + 0.5 * hash21(px)); vec2 cell = floor(uv * 2.0), g = fract(uv * 2.0) * 8.0; float r = hash21(cell);
                if (r > 0.45 && floor(g.y) == 3.0 + floor(r * 9.0 - 4.0) * 0.0 && g.x > 1.5 && g.x < 6.5) alb *= 0.15; if (q.x == 0.0 || q.y == 0.0) alb *= 1.6;
                emis = 1.0; alb *= 1.0 + 0.25 * sin(time * 1.3 + uv.x + uv.y); }
            else { float c = vnoise(floor(uv * 16.0) / 16.0 * 3.0 + vec2(0.0, time * 0.15)); alb = mix(vec3(0.16, 0.05, 0.03), vec3(0.6, 0.15, 0.03), smoothstep(0.5, 0.75, c)) * (0.7 + 0.4 * hash21(px)); if (q.x == 0.0 || q.y == 0.0) alb *= 0.5; emis = 0.35; }
        } else { // what it leaves behind when it is not there
            float dash = step(0.35, hash21(px + floor(time * 3.0))); alpha = edge < 0.035 ? 0.30 * dash : 0.02; alb = type == HUSH ? vec3(0.10, 0.17, 0.20) : vec3(0.35, 0.05, 0.02); emis = 1.0;
        }
    } else if (type == LODGER) {
        // not lit by anything
        vec2 s = floor(gl_FragCoord.xy / 3.0); float st = hash21(s + floor(time * 14.0)); float rim = pow(1.0 - abs(dot(n, normalize(v.cam.xyz - wp))), 3.0);
        alb = vec3(0.0035) + step(0.94, st) * vec3(0.03, 0.03, 0.035) + rim * vec3(0.018, 0.02, 0.026); emis = 1.0;
    } else if (type == FLAT) alb = vcol.rgb * (0.88 + 0.2 * hash31(floor(wp * 24.0 + 0.5)));
    else if (type == INK) { alb = vcol.rgb; if (hash31(floor(wp * 40.0)) > 0.85) alb *= 0.5; }
    else if (type == EMIS || type == GLOWC) { alb = vcol.rgb * (type == EMIS ? vcol.a * 4.0 : 0.6 + 0.3 * sin(time * 2.0 + wp.x * 4.0)); emis = 1.0; }
    else alb = material(type, uv, n, emis);

    vec3 lit = vlight.rgb * 2.0 * v.lampCol.w; float ao = vlight.a; lit *= mix(0.35, 1.0, ao);
    if (v.lamp.w > 0.001 && emis < 0.9) {
        vec3 P = wp; if (block) P = (floor(wp * 16.0) + 0.5) / 16.0 * (1.0 - abs(n)) + wp * abs(n);
        P += n * 0.03; vec3 L = v.lamp.xyz - P; float d = length(L);
        if (d < 17.0) {
            float at = v.lamp.w / (1.0 + 0.24 * d * d) * smoothstep(17.0, 9.0, d); float nl = max(dot(n, L / d), 0.0) * 0.9 + 0.06; vec3 end = v.lamp.xyz; float sh = 1.0;
            if (v.misc.w >= 0.0) { // the lantern is on the other side of a doorway: it only shines through the opening
                float dp = dot(v.clip, vec4(P, 1.0)), dl = dot(v.clip, vec4(end, 1.0));
                if (dl < 0.0) { vec3 X = mix(P, end, dp / max(dp - dl, 1e-4)); vec3 r = X - v.pc.xyz; float lat = abs(dot(r, v.pr.xyz)); sh = (lat < v.pc.w && r.y > -0.02 && r.y < v.pr.w) ? smoothstep(0.05, 0.8, v.misc.w) : 0.0; end = X; }
            }
            if (sh > 0.0) sh *= trace(P, end);
            lit += v.lampCol.rgb * at * nl * sh * mix(0.5, 1.0, ao);
        }
    }
    vec3 c = alb * mix(lit, vec3(1.0), clamp(emis, 0.0, 1.0));
    float dist = length(wp - v.cam.xyz); float f = 1.0 - exp(-pow(dist * v.fog.w, 1.4)); if (type == LODGER) f *= 0.35;
    if (pc.flag == 1u) { o = vec4(mix(c, v.fog.rgb, f), alpha * (1.0 - f)); return; }
    o = vec4(mix(c, v.fog.rgb, f), 1.0);
}
