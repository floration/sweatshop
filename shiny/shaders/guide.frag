#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "optics.glsl"
// For the smoothing: which facet every pixel looks into, and which three the light behind it visits next, without any chance involved.
// Neighbors with the same four facets look at the same piece of the room through the same mirrors, so their light may be shared.
layout(location = 0) out vec4 ids;
void main() {
    vec3 dw = normalize(u.camF.xyz + u.camR.xyz * ((2. * gl_FragCoord.x / u.misc.y - 1.) * u.camR.w) + u.camU.xyz * ((1. - 2. * gl_FragCoord.y / u.misc.z) * u.camU.w)); int who = -1, hit = -1; float best = 1e9, t0 = 0., t;
    for (int k = 0; k < max(int(u.tab.w + .5), 1); k++) { vec3 v = u.cam.xyz - vec3(g[k].r0.w, g[k].r1.w, g[k].r2.w); if (length(cross(v, dw)) > g[k].sell.w * g[k].info.w * 1.01) continue; loadStone(k); int e = enter(toLocal(v) / q.info.w, toLocal(dw), t); if (e >= 0 && t * q.info.w < best) { best = t * q.info.w; t0 = t; hit = e; who = k; } }
    ids = vec4(1); if (hit < 0) return; loadStone(who); ids.x = float(hit) / 255.; vec3 N = pl[(base + hit) * 2].xyz; if (q.fx.x > float(FX_METAL) - .5 || backed(N)) return;
    setLam(560.); float n = index(); vec3 d = toLocal(dw), p = toLocal(u.cam.xyz - center()) / q.info.w + d * t0, k = d - N * dot(d, N) + grooves(hit); d = normalize(k - N * q.sell.z * sqrt(max(n * n - dot(k, k), 1e-4))); if (q.sell.z < 0.) d = -d;
    rs = 1u; for (int i = 1; i < 4; i++) { hit = leave(p, d, t); if (hit < 0) return; vec3 m; int pk = int(q.fx.w + .5); if (pk != 0 && pk != PK_GRID && pk != PK_SHIFT && pocketHit(p, d, d * n, t, m) > 0) { ids[i] = 200. / 255.; return; } ids[i] = float(hit) / 255.; p += d * t; m = pl[(base + hit) * 2].xyz; d = normalize(reflect(d, m)); }
}
