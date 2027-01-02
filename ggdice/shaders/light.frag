#version 450
#extension GL_GOOGLE_include_directive : require
#define LITE   // without the parts only an eye would notice
#include "common.glsl"
// light.frag - light arriving at the table, with shadows, colored light through the dice and caustics.
// It does not depend on the camera, so it keeps getting cleaner while you look around.
layout(location = 0) out vec4 o;

vec3 follow(vec3 ro, vec3 rd) {
    vec3 thr = vec3(1), add = vec3(0); int skip = -1;
    int panes = 0; for (int b = 0; b < 4; b++) {
        int i; float t; vec3 lp, g, oc; float tt = rd.y < -1e-4 ? max(ro.y, 0.0) / -rd.y : 1e9; bool hit = hitDice(ro, rd, skip, i, t, lp, g); float far = hit ? min(t, tt) : tt; PHit h; bool pr = cnt.w > 0 && hitProps(ro, rd, far, false, h); if (pr) far = h.t;
        if (cnt.z > 0 && hitOrb(ro, rd, far, false, oc)) return add + thr * oc;
        if (pr) { int m; float gl; vec3 a = propAlbedo(h, m, gl); if (m == M_CLEAR) { thr *= mix(vec3(1), a, 0.22) * 0.93; ro += rd * (h.t + 2e-3); if (++panes < 8) b--; continue; } if (m == M_NEON) return add + thr * a * 2.6; g_vis = 0.45; g_pos = ro + rd * h.t; return add + thr * a * irr(h.n); }
        g_vis = hit ? dice[i].c[0].w : 1.0; g_pos = hit ? dice[i].pos.xyz : ro;
        if (!hit || t > tt) { if (tt > 1e8) return add + thr * env(rd); vec2 p = ro.xz + rd.xz * tt; return add + thr * tableCol(p); }
        tones(i, 0.6); if (dot(g, g) > 1.5) { int ck = int(sv(i, S_CORE) + 0.5); return add + thr * dice[i].c[C_CORE].rgb * (irr(toW(i, g * 0.5)) * 0.5 + (ck == 4 || ck == 6 ? 3.0 : 0.0)); }
        vec3 wp = ro + rd * t, n = toW(i, g), gg = g; float ink = engraving(i, lp, gg); if (ink > 0.5) return add + thr * dice[i].c[C_INK].rgb * (irr(n) * 0.6 + sv(i, S_INKGLOW) * 3.0); add += thr * g_neon;
        if (sv(i, S_METAL) > 0.5) { if (sv(i, S_PGLOW) > 0.0 && sv(i, S_PATTERN) < 11.5) add += thr * g_B * pattern(i, lp) * sv(i, S_PGLOW) * 3.0; vec3 rn = toW(i, ripple(i, lp, g)); if (dot(rn, rd) < -0.03) n = rn; thr *= g_A; rd = reflect(rd, n); ro = wp; skip = i; continue; }
        if (solidLook(i)) return add + thr * (bodyGuess(i) * irr(n) + g_G);
        g_skin = bodyGuess(i); int pk = int(sv(i, S_PATTERN) + 0.5); float lead, dic = sv(i, S_DICHRO); if (pk == 22) { vec3 pane = stained(i, lp, lead); if (lead > 0.5) return add; thr *= pane; }
        float ior = sv(i, S_IOR), ds = sv(i, S_DISP), rough = sv(i, S_ROUGH); if (ds > 0.01) { int ch = int(rnd() * 2.999); thr *= vec3(ch == 0, ch == 1, ch == 2) * 3.0; ior += float(ch - 1) * ds * 0.09; }
        if (rnd() < fresnel(clamp(-dot(rd, n), 0.0, 1.0), ior)) { rd = reflect(rd, n); ro = wp; skip = i; continue; }
        vec3 d = refract(toL(i, rd), g, 1.0 / ior), p = lp - g * 2e-4; float R = dice[i].pos.w, gl = sv(i, S_GLIT), fo = sv(i, S_FOIL), inc = sv(i, S_INCL); int ck = int(sv(i, S_CORE) + 0.5); float rc = ck > 0 ? midR(i, ck) * (ck >= 14 ? 0.62 : ck == 9 ? 0.55 : ck == 10 ? 0.85 : ck == 11 ? 0.6 : 1.0) : 0.0; if (dic > 0.0) thr *= mix(vec3(1), vec3(1.12) - dichro(clamp(-dot(rd, n), 0.0, 1.0)), dic * 0.85); if (ck == 12) add += thr * dice[i].c[C_CORE].rgb * 0.8; rough = max(rough, sv(i, S_SOFT) * 0.8); bool out_ = false;
        for (int s = 0; s < 6; s++) {
            float te = leave(i, p, d, g); if (rc > 0.0) { float bb = dot(p, d), q = bb * bb - dot(p, p) + rc * rc; if (q > 0.0 && -bb - sqrt(q) > 0.0) { vec3 cc = dice[i].c[C_CORE].rgb; if (ck == 7 || ck == 8) { float l = 2.0 * sqrt(q) / rc; thr *= exp(log(clamp(cc, 0.02, 0.97)) * l * 0.8) * exp(-l * 0.45); add += thr * cc * irr(vec3(0, 1, 0)) * 0.15 * l; } else if (ck == 13) add += thr * cc * 1.2; else if (ck != 12) return add + thr * cc * irr(vec3(0, 1, 0)) * (ck == 6 || ck == 4 ? 3.0 : 0.3); } }
            vec3 col = vec3(0); medium(i, p, d, te, 6, thr, col); add += col; float block = exp(-te / R * (gl * gl * 3.0 + fo * 1.1)); add += thr * (1.0 - block) * dice[i].c[gl > fo ? C_GLIT : C_FOIL].rgb * irr(vec3(0, 1, 0)) * 0.35; thr *= block * exp(-te / R * inc * 0.5);
            if (max(thr.r, max(thr.g, thr.b)) < 0.01) return add; p += d * te; gg = g; if (engraving(i, p, gg) > 0.5) return add + thr * dice[i].c[C_INK].rgb * (irr(toW(i, g)) * 0.5 + sv(i, S_INKGLOW) * 3.0); add += thr * g_neon; if (pk == 22) { vec3 pane = stained(i, p, lead); if (lead > 0.5) return add; thr *= pane; }
            if (rough > 0.01) g = normalize(g + rndBall() * rough * 0.45); float c = clamp(dot(d, g), 0.0, 1.0); if (rnd() < fresnel(c, 1.0 / ior)) { d = reflect(d, g); p -= g * 1e-4 * R; continue; }
            rd = toW(i, refract(d, -g, ior)); ro = dice[i].pos.xyz + toW(i, p); skip = i; out_ = true; break;
        }
        if (!out_) return add;
    }
    return add;
}
void main() {
    seedRnd(uvec2(gl_FragCoord.xy), uint(pc.fr.x) ^ 0x51ed27u); vec3 sum = vec3(0); int nb = cnt.y, nl = nb + cnt.z; const float pc0 = 0.35;
    for (int s = 0; s < pc.fr.y; s++) {
        vec2 q = ((gl_FragCoord.xy + vec2(rnd(), rnd()) - 0.5) / pc.res.xy * 2.0 - 1.0) * LMH; vec3 d;
        if (nl == 0 || rnd() < pc0) { float a = rnd() * 2.0 * PI, r2 = rnd(), r = sqrt(r2); d = vec3(r * cos(a), sqrt(1.0 - r2), r * sin(a)); }
        else {
            int k = min(int(rnd() * float(nl)), nl - 1); if (k < nb) d = normalize(lit[k * 4].xyz + lit[k * 4 + 2].xyz * (rnd() * 2.0 - 1.0) * lit[k * 4].w + lit[k * 4 + 3].xyz * (rnd() * 2.0 - 1.0) * lit[k * 4 + 1].w);
            else { vec3 v = orb[k - nb].p.xyz - vec3(q.x, 0, q.y); float l = length(v), cm = sqrt(max(0.0, 1.0 - pow(min(orb[k - nb].p.w / l, 0.999), 2.0))), z = 1.0 - rnd() * (1.0 - cm), r = sqrt(max(0.0, 1.0 - z * z)), a = rnd() * 2.0 * PI; v /= l; vec3 X = normalize(cross(v, abs(v.y) > 0.9 ? vec3(1, 0, 0) : vec3(0, 1, 0))); d = v * z + (X * cos(a) + cross(v, X) * sin(a)) * r; }
        }
        if (d.y <= 1e-3) continue; float pl = 0.0;
        for (int k = 0; k < nb; k++) { float z = dot(d, lit[k * 4].xyz); if (z <= 0.0) continue; vec2 e = abs(vec2(dot(d, lit[k * 4 + 2].xyz), dot(d, lit[k * 4 + 3].xyz))) / z; if (e.x < lit[k * 4].w && e.y < lit[k * 4 + 1].w) pl += 1.0 / (z * z * z * 4.0 * lit[k * 4].w * lit[k * 4 + 1].w); }
        for (int k = 0; k < cnt.z; k++) { vec3 v = orb[k].p.xyz - vec3(q.x, 0, q.y); float l = length(v), cm = sqrt(max(0.0, 1.0 - pow(min(orb[k].p.w / l, 0.999), 2.0))); if (dot(d, v) / l >= cm - 1e-6) pl += 1.0 / (2.0 * PI * max(1.0 - cm, 1e-6)); }
        float pdf = nl == 0 ? d.y / PI : pc0 * d.y / PI + (1.0 - pc0) * pl / float(nl); vec3 v = follow(vec3(q.x, 0, q.y), d) * d.y / PI / max(pdf, 1e-5); if (any(isnan(v)) || any(isinf(v))) v = vec3(0); sum += min(v, vec3(30.0));
    }
    o = vec4(sum / float(pc.fr.y), pc.res.z);
}
