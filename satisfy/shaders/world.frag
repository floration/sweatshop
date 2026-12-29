#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The world is ray-marched straight out of a 256 x 256 x 256 window of voxels, with a 64^3 grid to skip empty space.
layout(location = 0) in vec2 ndc;
layout(location = 0) out vec4 o;

// wt, wlen: where the ray first meets water and how much of it it crosses. wax: the side it went in by. run: that water is flowing.
struct Hit { float t; ivec3 c; int axis; uint b; float wt; float wlen; int wax; bool run; };
ivec3 base;

uint blk(ivec3 c) { return texelFetch(vol, ivec3(c.x, c.y & 255, c.z), 0).r; }

vec2 faceUv(vec3 p, int ax) { vec3 f = p - floor(p); return ax == 0 ? vec2(f.z, 1.0 - f.y) : ax == 1 ? f.xz : vec2(f.x, 1.0 - f.y); }
float layerOf(uint b, int ax, float dir) { uint t = u.info[b].x; return float(ax == 1 ? (dir < 0.0 ? t & 1023u : (t >> 20) & 1023u) : (t >> 10) & 1023u); }

bool trace(vec3 ro, vec3 rd, float t, int maxSteps, bool shadow, out Hit h) {
    vec3 inv = 1.0 / rd; vec3 sp = step(0.0, rd); ivec3 st = ivec3(sign(rd));
    ivec3 c = ivec3(floor(ro + rd * t)); int ax = 1; h.wt = -1.0; h.wlen = 0.0; h.wax = 1; h.run = false; bool inW = false; h.axis = 1; h.b = 0u; h.t = 1e9; h.c = c;
    int lo = int(u.win.x) - base.y, hi = int(u.win.y) - base.y;
    for (int i = 0; i < maxSteps; i++) {
        ivec3 a = c + base;
        if (a.x < 0 || a.z < 0 || a.x > 255 || a.z > 255 || c.y < lo || c.y >= hi) { h.t = t; h.c = c; h.axis = ax; if (inW) h.wlen += t; return false; }
        uint co = texelFetch(coarse, ivec3(a.x >> 2, (a.y >> 2) & 63, a.z >> 2), 0).r;
        if (co == 0u) {
            if (inW) { h.wlen += t; inW = false; }
            ivec3 cc = c >> 2; vec3 tt = ((vec3(cc) + sp) * 4.0 - ro) * inv; ax = tt.x < tt.y ? (tt.x < tt.z ? 0 : 2) : (tt.y < tt.z ? 1 : 2); t = tt[ax];
            ivec3 nc = clamp(ivec3(floor(ro + rd * t)), cc * 4, cc * 4 + 3); nc[ax] = rd[ax] > 0.0 ? cc[ax] * 4 + 4 : cc[ax] * 4 - 1; c = nc; continue;
        }
        uint b = blk(a); uint f = b < 2u ? 0u : u.info[b].y;
        if ((f & F_RAY) != 0u) {
            if ((f & F_LIQ) != 0u && u.info[b].w != 0u) { // running: it only fills the bottom of its block
                if (inW) { h.wlen += t; inW = false; }
                vec3 te = (vec3(c) + sp - ro) * inv; float t0 = t, t1 = min(te.x, min(te.y, te.z)), ty = (float(c.y) + float(u.info[b].w) / 16.0 - ro.y) * inv.y; int from = ax;
                if (rd.y < 0.0) { if (ty > t0) { t0 = ty; from = 1; } } else t1 = min(t1, ty);
                if (t1 > t0) {
                    if (u.info[b].z != 0u) { h.t = t0; h.c = c; h.axis = from; h.b = b; return true; }
                    if (h.wt < 0.0) { h.wt = t0; h.wax = from; h.run = true; } h.wlen += t1 - t0;
                }
            }
            else if ((f & F_LIQ) != 0u && u.info[b].z == 0u) { if (!inW) { inW = true; if (h.wt < 0.0) { h.wt = t; h.wax = ax; } h.wlen -= t; } }
            else if (u.info[b].w != 0u) { // a slab, in the bottom half (256) or the top half (512) of its block
                if (inW) { h.wlen += t; inW = false; }
                float a0 = float(c.y) + (u.info[b].w == 512u ? 0.5 : 0.0), a1 = a0 + 0.5, y = ro.y + rd.y * t;
                if (y > a0 - 0.001 && y < a1 + 0.001) { h.t = t; h.c = c; h.axis = ax; h.b = b; return true; }
                vec3 te = (vec3(c) + sp - ro) * inv; float tf = y > a1 ? (rd.y < 0.0 ? (a1 - ro.y) * inv.y : 1e9) : (rd.y > 0.0 ? (a0 - ro.y) * inv.y : 1e9);
                if (tf <= te.x && tf <= te.z && tf < 1e8) { h.t = tf; h.c = c; h.axis = 1; h.b = b; return true; }
            }
            else {
                if (inW) { h.wlen += t; inW = false; }
                bool ok = true;
                if ((f & F_CUT) != 0u) { vec3 p = ro + rd * t; p[ax] += rd[ax] > 0.0 ? 0.001 : -0.001; ok = textureLod(tex, vec3(faceUv(p, ax), layerOf(b, ax, rd[ax])), 0.0).a > 0.5; }
                if (ok) { h.t = t; h.c = c; h.axis = ax; h.b = b; return true; }
            }
        } else if (inW) { h.wlen += t; inW = false; }
        vec3 tt = (vec3(c) + sp - ro) * inv; ax = tt.x < tt.y ? (tt.x < tt.z ? 0 : 2) : (tt.y < tt.z ? 1 : 2); t = tt[ax]; c[ax] += st[ax];
    }
    h.t = t; h.c = c; if (inW) h.wlen += t; return false;
}

void main() {
    vec3 rd = u.fwd.xyz + u.right.xyz * ndc.x - u.up.xyz * ndc.y; rd = normalize(rd); rd += vec3(equal(rd, vec3(0))) * 1e-5; rd = mix(rd, vec3(1e-5), lessThan(abs(rd), vec3(1e-5)));
    base = ivec3(floor(u.cam.xyz)) & ~3; vec3 ro = u.cam.xyz - vec3(base);
    Hit h; bool hit = trace(ro, rd, 0.0, 420, false, h); vec3 col; float time = u.cam.w; float z = 1e9;
    if (hit) {
        vec3 p = ro + rd * h.t; vec3 n = vec3(0); n[h.axis] = -sign(rd[h.axis]);
        vec3 inside = p; inside[h.axis] = float(h.c[h.axis]) + 0.5; vec2 uv = faceUv(inside, h.axis); if (h.axis == 0) uv = vec2(fract(p.z), 1.0 - fract(p.y)); else if (h.axis == 2) uv = vec2(fract(p.x), 1.0 - fract(p.y)); else uv = fract(p.xz);
        uint f = u.info[h.b].y; ivec3 cell = h.c + base;
        if ((f & F_LIQ) != 0u) uv = fract(uv + vec2(0.0, floor(time * 6.0) / 16.0 * 0.5));
        float px = h.t * length(u.up.xyz) * 2.0 / u.post.y; float lod = clamp(log2(px * 16.0 / max(abs(dot(n, rd)), 0.25)), 0.0, 4.0); if ((f & F_CUT) != 0u) lod = 0.0;
        vec4 tc = textureLod(tex, vec3(uv, layerOf(h.b, h.axis, rd[h.axis])), lod); vec3 alb = tc.rgb; float v = h31(vec3(cell)); alb *= 0.93 + 0.14 * v;
        vec3 wp = p + vec3(base); vec3 L = volumeLight(wp + n * 0.5);
        float fs = n.y > 0.5 ? 1.0 : n.y < -0.5 ? 0.55 : h.axis == 0 ? 0.82 : 0.70; L *= fs;
        if (u.sun.w > 0.02 && wp.y > u.win.z - 90.0) {
            float nl = dot(n, u.sun.xyz); float skyHere = texture(lightVol, (wp + n * 0.5) / 256.0).a;
            if (nl > 0.0 && skyHere > 0.55) { Hit s; vec3 q = p + n * 0.02; bool sh = trace(q, normalize(u.sun.xyz + vec3(1e-4)), 0.0, 110, true, s); if (!sh) L += vec3(0.92, 0.79, 0.60) * nl * u.sun.w * smoothstep(0.55, 0.95, skyHere) * smoothstep(0.0, 0.2, u.sun.y); }
        }
        L += pointLights(p + vec3(base) - u.cam.xyz, n) + u.amb.rgb;
        col = alb * L;
        uint e = u.info[h.b].z; vec3 em = vec3(float(e >> 16 & 255u), float(e >> 8 & 255u), float(e & 255u)) / 255.0;
        if (e != 0u) { if ((f & F_LIQ) != 0u) col = alb * 1.7; else col += alb * em * 1.5 * (0.35 + 1.1 * dot(alb, vec3(0.33))) * (0.85 + 0.15 * sin(time * 1.7 + v * 20.0)); }
        if ((f & F_ORE) != 0u) { vec2 g = floor(uv * 16.0); float tw = h31(vec3(g, v * 91.0)); float a = pow(max(0.0, sin(time * 1.3 + tw * 40.0 + v * 9.0)), 40.0); col += step(0.93, tw) * a * vec3(0.9, 0.85, 0.7) * exp(-h.t * 0.06); }
        if (u.target.w >= 0.0 && cell == ivec3(u.target.xyz)) {
            vec2 ou = uv; if (u.info[h.b].w >= 256u && h.axis != 1) ou.y = fract(uv.y * 2.0); vec2 e2 = min(ou, 1.0 - ou); if (ou.y != uv.y) e2.y *= 0.5; float edge = 1.0 - step(0.035, min(e2.x, e2.y)); col = mix(col, vec3(1.0, 0.96, 0.85) * (0.35 + dot(col, vec3(0.3))), edge * 0.75);
            if (u.target.w > 0.0) { vec2 g = floor(uv * 16.0) - 7.5; float an = atan(g.y, g.x) * 2.55 + h31(vec3(floor(length(g) * 0.7), h.axis, 1.0)) * 2.4; float cr = step(0.80, abs(sin(an))) * step(length(g) + h31(vec3(g, 2.0)) * 2.0, u.target.w * 11.0); col *= 1.0 - 0.72 * cr; }
        }
        col = applyFog(col, h.t); z = h.t * dot(rd, u.fwd.xyz);
    } else {
        ivec3 e = h.c + base; bool top = e.y >= int(u.win.y) - 1; float dep = max(u.win.z - u.cam.y, 0.0);
        vec3 sky = skyColor(rd); float open = e.y > int(u.win.z) - 40 ? 1.0 : 0.0;
        if (top && u.win.y < u.win.z) { ivec3 q = clamp(ivec3(e.x, int(u.win.y) - 1, e.z), ivec3(0, 0, 0), ivec3(255, 1 << 20, 255)); open = blk(q) == 1u ? exp(-(u.win.z - u.win.y) / 500.0) : 0.0; }
        col = mix(u.fog.rgb, sky, open);
    }
    if (h.wt >= 0.0) {
        float len = clamp(h.wlen, 0.0, 200.0); vec3 wp = u.cam.xyz + rd * h.wt; vec3 wl = volumeLight(wp + vec3(0, 0.4, 0)) + pointLights(rd * h.wt, vec3(0, 1, 0)) + u.amb.rgb; vec3 wc = vec3(0.10, 0.34, 0.55) * wl;
        vec2 g = floor(wp.xz * 8.0); float rip = h31(vec3(g, floor(time * 3.0))); float thick = 1.0 - exp(-len * 0.22);
        if (h.run) { // shallow or falling water would hardly show by thickness alone; streaks run down the sides of a fall
            thick = max(thick, h.wax == 1 ? 0.5 : 0.62); vec2 s = h.wax == 1 ? floor(vec2(wp.x + wp.z, wp.x - wp.z) * 4.0 + vec2(time * 2.0, 0.0)) : floor(vec2((h.wax == 0 ? wp.z : wp.x) * 8.0, (wp.y + time * 5.0) * 2.0)); wc += wl * 0.34 * step(h.wax == 1 ? 0.88 : 0.68, h31(vec3(s, 7.0)));
        }
        col = mix(col, wc, thick); if (u.amb.w < 0.5) col += wl * (0.05 + 0.10 * step(0.94, rip)); col = applyFog(col, h.wt * 0.3);
    }
    o = vec4(col, 1);
    float zn = u.fwd.w, zf = u.win.w; gl_FragDepth = z > zf ? 1.0 : clamp(zf / (zf - zn) * (1.0 - zn / max(z, zn)), 0.0, 1.0);
}
