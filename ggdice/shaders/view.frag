#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// view.frag - what the camera sees, a few samples per pixel, blended into everything gathered so far
layout(location = 0) out vec4 o;

// how much light gets through from p toward d
float open_(vec3 p, vec3 d, float far) {
    PHit h; if (hitProps(p, d, far, true, h)) return 0.0; float s = 1.0;
    for (int i = 0; i < cnt.x; i++) {
        vec3 q = p - dice[i].pos.xyz; float b = dot(q, d), r = dice[i].pos.w, c = dot(q, q) - r * r, tn, tf; if (b * b < c || (c > 0.0 && b > 0.0) || (c > 0.0 && -b - r > far)) continue;
        if (sharpHit(i, toL(i, q), toL(i, d), tn, tf) && tn > 0.0 && tn < far) s *= caged(i) ? 0.5 : sv(i, S_METAL) > 0.5 || max(sv(i, S_OPA_A), sv(i, S_OPA_B)) > 0.6 ? 0.0 : 0.4;
    }
    return s;
}
vec3 propLight(vec3 p, vec3 n) {   // one shadow ray to every lamp, one more for everything around
    vec3 c = vec3(0); int nb = cnt.y, no = cnt.z; p += n * 2e-3; bool sw = pc.fr.z == 2;
    for (int k = 0; k <= nb + no; k++) {
        vec3 d, e; float far = 1e9, base = 0.0;
        if (sw && k < nb) { float A = lampArea(k); d = lit[k * 4].xyz; e = lit[k * 4 + 1].rgb * (A / (1.0 + 0.6 * A)) * 0.8 / PI * max(0.0, dot(n, d)); }
        else if (sw && k < nb + no) { int j = k - nb; float r = orb[j].p.w; vec3 v = orb[j].p.xyz - p; float l = length(v); d = v / l; far = max(0.0, l - r * 1.1); e = orb[j].c.rgb * r * r / max(l * l, r * r) * max(0.0, dot(n, d)); }
        else if (sw) { d = normalize(n + vec3(0.0, 0.35, 0.0)); e = d.y < -0.01 ? tableCol(p.xz + d.xz * (p.y / -d.y)) : skyBase(d); base = 0.3; }
        else if (k < nb) { float A = lampArea(k); d = normalize(lit[k * 4].xyz + lit[k * 4 + 2].xyz * (rnd() * 1.6 - 0.8) * lit[k * 4].w + lit[k * 4 + 3].xyz * (rnd() * 1.6 - 0.8) * lit[k * 4 + 1].w); e = lit[k * 4 + 1].rgb * (A / (1.0 + 0.6 * A)) * 0.8 / PI * max(0.0, dot(n, d)); }
        else if (k < nb + no) { int j = k - nb; float r = orb[j].p.w; vec3 v = orb[j].p.xyz + rndBall() * r * 0.8 - p; float l = length(v); d = v / l; far = max(0.0, l - r * 1.1); e = orb[j].c.rgb * r * r / max(l * l, r * r) * max(0.0, dot(n, d)); }
        else { d = normalize(n + normalize(rndBall()) * 0.999); e = d.y < -0.01 ? tableCol(p.xz + d.xz * (p.y / -d.y)) : skyBase(d); base = 0.1; }
        if (e.r + e.g + e.b < 1e-4) continue; c += e * max(base, open_(p, d, far));
    }
    return c;
}
vec3 look(vec3 ro, vec3 rd, int ch) {
    vec3 col = vec3(0), thr = vec3(1); int from = 0, mir = 0;   // from: 0 the eye, 1 off the table, 2 off a prop
    for (int k = 0; k < 14; k++) {
        int id; float t, tt = rd.y < -1e-4 ? -ro.y / rd.y : 1e9; vec3 lp, g, oc; bool hit = hitDice(ro, rd, -1, id, t, lp, g) && t < tt; float far = hit ? t : tt; PHit h; bool pr = cnt.w > 0 && hitProps(ro, rd, far, false, h); if (pr) far = h.t;
        if (cnt.z > 0 && hitOrb(ro, rd, far, true, oc)) return col + thr * (from == 2 ? min(oc, vec3(12.0)) : oc);   // capped, or rough props sparkle while things move
        if (pr) {
            int m; float gl; vec3 a = propAlbedo(h, m, gl), p = ro + rd * h.t; float c = max(0.0, -dot(rd, h.n)), F;
            if (m == M_CLEAR) { F = schlick(c, 0.045); col += thr * F * env(reflect(rd, h.n)); thr *= mix(vec3(1), a, 0.22) * (1.0 - F); ro = p + rd * 2e-3; continue; }
            if (m == M_NEON) return col + thr * mix(a, vec3(1), 0.08 * c * c) * (0.45 + 0.95 * c);   // brightest where it faces the eye, like a lit tube
            vec3 L = propLight(p, h.n); if (m == M_WAX) { float top = part[h.part].y.w - h.lp.y; col += thr * a * vec3(1.0, 0.5, 0.2) * exp(-top * 1.5) * gl; gl = 0.3; }
            vec3 f0 = m == M_METAL ? a : vec3(0.045); vec3 S = (f0 + (1.0 - f0) * pow(1.0 - c, 5.0)) * (m == M_METAL ? 1.0 : smoothstep(0.02, 0.4, gl)); col += thr * (m == M_METAL ? a * 0.18 : a) * L; thr *= S;
            if (++mir > 2 || max(thr.r, max(thr.g, thr.b)) < 0.02) return col; rd = normalize(reflect(rd, h.n) + rndBall() * (1.0 - gl) * (pc.fr.z == 2 ? 0.1 : 0.4)); if (dot(rd, h.n) < 0.01) rd = normalize(rd + h.n * 0.1); ro = p + h.n * 2e-3; from = 2; continue;
        }
        if (hit) return col + thr * shadeDie(id, ro + rd * t, lp, g, rd, ch);
        if (tt > 1e8) return col + thr * (from == 0 ? sky[3].rgb : from == 2 ? min(env(rd), vec3(12.0)) : skyBase(rd) * 0.12 + env(rd) * 0.05);
        vec3 p = ro + rd * tt; col += thr * tableCol(p.xz); float gl = g_gloss, away = smoothstep(9.0, 26.0, length(p.xz) / FAR_); if (gl < 0.01 || ++mir > 1 || away > 0.99) return col;
        float F = schlick(-rd.y, 0.045) * smoothstep(0.0, 0.25, gl) * (1.0 - away); thr *= F; rd = reflect(rd, vec3(0, 1, 0)); if (pc.fr.z == 2) { thr *= mix(0.65, 1.0, gl); rd = normalize(rd + rndBall() * (1.0 - gl) * 0.09); } else rd = normalize(rd + rndBall() * (1.0 - gl) * 0.35); if (rd.y < 0.001) rd.y = 0.001; ro = vec3(p.x, 1e-3, p.z); from = 1;
    }
    return col;
}
#ifndef LITE
// a window into a fractal die: the picture dives along the path the roll chose. false when this spot belongs to the room
bool paneAt(vec2 uv, out vec3 c) {
    for (int k = 0; k < cnt2.y; k++) {
        vec4 r = pane[k * 3 + 2]; if (uv.x < r.x || uv.x > r.z || uv.y < r.y || uv.y > r.w) continue;
        vec2 px = vec2(r.z - r.x, r.w - r.y) * pc.res.xy, q = ((uv - r.xy) / (r.zw - r.xy) * 2.0 - 1.0) * vec2(px.x / px.y, -1.0); vec2 bd = min(uv - r.xy, r.zw - uv) * pc.res.xy; if (min(bd.x, bd.y) < 2.0) { c = vec3(0.9, 0.75, 0.4); return true; }
        vec3 ro = pane[k * 3].xyz, f = normalize(pane[k * 3 + 1].xyz), rt = normalize(cross(f, abs(f.y) > 0.9 ? vec3(1, 0, 0) : vec3(0, 1, 0))), up = cross(rt, f), rd = normalize(f + (rt * q.x + up * q.y) * 0.55); float dist = max(pane[k * 3].w, 1e-5), lv = pane[k * 3 + 1].w;
        int it = clamp(7 + int(log2(2.6 / dist) * 0.7), 7, 14); float t = 0.0, trap = 1.0, e = 1.0; int n = 0; bool hit = false; for (; n < 90; n++) { e = bulb(ro + rd * t, it, trap); if (e < 0.0012 * max(t, dist * 0.05)) { hit = true; break; } t += e; if (t > 6.0) break; }
        if (!hit) { c = mix(vec3(0.010, 0.012, 0.030), vec3(0.05, 0.03, 0.10), 0.5 + 0.5 * rd.y); return true; }
        vec3 p = ro + rd * t; float h = max(e, 2e-6) , tr; vec2 o2 = vec2(1, -1) * h; vec3 nn = normalize(o2.xyy * bulb(p + o2.xyy, it, tr) + o2.yyx * bulb(p + o2.yyx, it, tr) + o2.yxy * bulb(p + o2.yxy, it, tr) + o2.xxx * bulb(p + o2.xxx, it, tr));
        vec3 base = 0.5 + 0.5 * cos(6.2832 * (trap * 1.3 + lv * 0.11 + vec3(0.0, 0.33, 0.62))); float ao = 1.0 - float(n) / 90.0, df = max(0.0, dot(nn, normalize(vec3(0.5, 0.8, 0.3) - f * 0.6)));
        c = base * (0.10 + 0.9 * df) * ao * ao + vec3(0.9) * pow(max(0.0, dot(reflect(rd, nn), normalize(vec3(0.5, 0.8, 0.3)))), 24.0) * ao * 0.5; return true;
    }
    return false;
}
#endif
layout(binding = 5) uniform sampler2D uiT;
// true where a panel of the interface lies here and 40 of its pixels around: the picture is only seen there through frosted glass
// (post.frag blurs it over 32 pixels and more) or not at all. One ray is enough there, and while everything is new each frame, every fourth pixel
bool covered() {
    ivec2 sz = textureSize(uiT, 0), at = ivec2(gl_FragCoord.xy / pc.res.xy * vec2(sz));
    for (int k = 0; k < 9; k++) if (texelFetch(uiT, clamp(at + ivec2(k % 3 - 1, k / 3 - 1) * 40, ivec2(0), sz - 1), 0).a <= 0.3) return false;
    return true;
}
void main() {
    bool cov = pc.res.w > 0.5 && covered(); if (cov && pc.res.z > 0.999 && ((int(gl_FragCoord.x) + 2 * int(gl_FragCoord.y) + pc.fr.x) & 3) != 0) discard; int rays = cov ? 1 : pc.fr.y;
    seedRnd(uvec2(gl_FragCoord.xy), uint(pc.fr.x)); vec3 c = vec3(0);
#ifndef LITE
    if (cnt2.y > 0) { vec2 j = vec2(rnd(), rnd()) - 0.5; vec3 pc_; if (paneAt((gl_FragCoord.xy + j) / pc.res.xy, pc_)) { o = vec4(pc_, pc.res.z); return; } }
#endif
    for (int s = 0; s < rays; s++) {
        vec2 j = vec2(rnd() + rnd(), rnd() + rnd()) - 1.0, q = ((gl_FragCoord.xy + j * 0.75) / pc.res.xy * 2.0 - 1.0) * vec2(1, -1); float tf = cam[2].w;
        vec3 rd = cam[3].xyz + cam[1].xyz * q.x * tf * cam[1].w + cam[2].xyz * q.y * tf, ro = cam[0].xyz; float lens = tab[3].x;
        if (lens > 0.0 && pc.fr.z != 2) { float a = rnd() * 2.0 * PI, r = sqrt(rnd()) * lens; vec3 off = (cam[1].xyz * cos(a) + cam[2].xyz * sin(a)) * r; vec3 f = ro + rd * cam[3].w; ro += off; rd = f - ro; }
        vec3 v = look(ro, normalize(rd), (s + pc.fr.w) % 3); if (any(isnan(v)) || any(isinf(v))) v = vec3(0); c += min(v, vec3(pc.fr.z == 2 ? 14.0 : 45.0));   /* single sparks are what flickers most while things move */
    }
    o = vec4(c / float(rays), pc.res.z);
}
