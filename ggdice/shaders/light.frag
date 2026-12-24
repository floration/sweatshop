#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// light.frag - light arriving at the table, with shadows, colored light through the dice and caustics.
// It does not depend on the camera, so it keeps getting cleaner while you look around.
layout(location = 0) out vec4 o;

vec3 follow(vec3 ro, vec3 rd) {
    vec3 thr = vec3(1), add = vec3(0); int skip = -1;
    for (int b = 0; b < 4; b++) {
        int i; float t; vec3 lp, g; float tt = rd.y < -1e-4 ? max(ro.y, 0.0) / -rd.y : 1e9; bool hit = hitDice(ro, rd, skip, i, t, lp, g);
        if (!hit || t > tt) { if (tt > 1e8) return add + thr * env(rd); vec2 p = ro.xz + rd.xz * tt; return add + thr * tableCol(p); }
        vec3 wp = ro + rd * t, n = toW(i, g), gg = g; float ink = engraving(i, lp, gg); if (ink > 0.5) return add + thr * dice[i].c[C_INK].rgb * (irr(n) * 0.6 + sv(i, S_INKGLOW) * 3.0);
        if (sv(i, S_METAL) > 0.5) { thr *= dice[i].c[C_A].rgb; rd = reflect(rd, n); ro = wp; skip = i; continue; }
        float ior = sv(i, S_IOR), ds = sv(i, S_DISP), rough = sv(i, S_ROUGH); if (ds > 0.01) { int ch = int(rnd() * 2.999); thr *= vec3(ch == 0, ch == 1, ch == 2) * 3.0; ior += float(ch - 1) * ds * 0.09; }
        if (rnd() < fresnel(clamp(-dot(rd, n), 0.0, 1.0), ior)) { rd = reflect(rd, n); ro = wp; skip = i; continue; }
        vec3 d = refract(toL(i, rd), g, 1.0 / ior), p = lp - g * 2e-4; float R = dice[i].pos.w, gl = sv(i, S_GLIT), fo = sv(i, S_FOIL), rc = sv(i, S_CORE) > 0.5 ? sv(i, S_CORESZ) * R * 0.62 : 0.0; bool out_ = false;
        for (int s = 0; s < 6; s++) {
            float te = leave(i, p, d, g); if (rc > 0.0) { float bb = dot(p, d), q = bb * bb - dot(p, p) + rc * rc; if (q > 0.0 && -bb - sqrt(q) > 0.0) return add + thr * dice[i].c[C_CORE].rgb * irr(vec3(0, 1, 0)) * (sv(i, S_CORE) > 3.5 && sv(i, S_CORE) < 4.5 ? 3.0 : 0.3); }
            vec3 col = vec3(0); medium(i, p, d, te, 6, thr, col); add += col; float block = exp(-te / R * (gl * gl * 3.0 + fo * 1.1)); add += thr * (1.0 - block) * dice[i].c[gl > fo ? C_GLIT : C_FOIL].rgb * irr(vec3(0, 1, 0)) * 0.35; thr *= block;
            if (max(thr.r, max(thr.g, thr.b)) < 0.01) return add; p += d * te; gg = g; if (engraving(i, p, gg) > 0.5) return add + thr * dice[i].c[C_INK].rgb * (irr(toW(i, g)) * 0.5 + sv(i, S_INKGLOW) * 3.0);
            if (rough > 0.01) g = normalize(g + rndBall() * rough * 0.45); float c = clamp(dot(d, g), 0.0, 1.0); if (rnd() < fresnel(c, 1.0 / ior)) { d = reflect(d, g); p -= g * 1e-4 * R; continue; }
            rd = toW(i, refract(d, -g, ior)); ro = dice[i].pos.xyz + toW(i, p); skip = i; out_ = true; break;
        }
        if (!out_) return add;
    }
    return add;
}
void main() {
    seedRnd(uvec2(gl_FragCoord.xy), uint(pc.fr.x) ^ 0x51ed27u); vec3 sum = vec3(0); int nl = cnt.y; const float pc0 = 0.35;
    for (int s = 0; s < pc.fr.y; s++) {
        vec2 q = ((gl_FragCoord.xy + vec2(rnd(), rnd()) - 0.5) / pc.res.xy * 2.0 - 1.0) * LMH; vec3 d;
        if (nl == 0 || rnd() < pc0) { float a = rnd() * 2.0 * PI, r2 = rnd(), r = sqrt(r2); d = vec3(r * cos(a), sqrt(1.0 - r2), r * sin(a)); }
        else { int k = min(int(rnd() * float(nl)), nl - 1); vec3 L, R, U; boxBasis(k, L, R, U); d = normalize(L + R * (rnd() * 2.0 - 1.0) * lit[k * 2].w + U * (rnd() * 2.0 - 1.0) * lit[k * 2 + 1].w); }
        if (d.y <= 1e-3) continue; float pl = 0.0;
        for (int k = 0; k < nl; k++) { vec3 L, R, U; boxBasis(k, L, R, U); float z = dot(d, L); if (z <= 0.0) continue; vec2 e = abs(vec2(dot(d, R), dot(d, U))) / z; if (e.x < lit[k * 2].w && e.y < lit[k * 2 + 1].w) pl += 1.0 / (z * z * z * 4.0 * lit[k * 2].w * lit[k * 2 + 1].w); }
        float pdf = nl == 0 ? d.y / PI : pc0 * d.y / PI + (1.0 - pc0) * pl / float(nl); vec3 v = follow(vec3(q.x, 0, q.y), d) * d.y / PI / max(pdf, 1e-5); if (any(isnan(v)) || any(isinf(v))) v = vec3(0); sum += min(v, vec3(30.0));
    }
    o = vec4(sum / float(pc.fr.y), pc.res.z);
}
