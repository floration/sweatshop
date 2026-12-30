// march.glsl - rays through the volume. Places and lengths are in mm.
bool boxHit(vec3 o, vec3 inv, vec3 hi, out float a, out float b) { vec3 t0 = -o * inv, t1 = (hi - o) * inv, l = min(t0, t1), h = max(t0, t1); a = max(max(l.x, l.y), l.z); b = min(min(h.x, h.y), h.z); return b > max(a, 0.0); }
float cellExit(vec3 g, vec3 inv, float s) { vec3 lo = floor(g / s) * s, t = max((lo - g) * inv, (lo + s - g) * inv); return min(min(t.x, t.y), t.z); }
vec3 safeInv(vec3 d) { return 1.0 / mix(d, vec3(1e-7), lessThan(abs(d), vec3(1e-7))); }
// From the air to the surface
bool marchOut(vec3 ro, vec3 rd, float far_, out float hit) {
    const float vs = U.org.w; vec3 o = toCell(ro), inv = safeInv(rd), hi = vec3(U.dim.xyz * 8); float a, b; hit = far_; if (!boxHit(o, inv, hi, a, b)) return false; b = min(b, far_ / vs); float t = max(a, 0.0) + 1e-3, last = t, dl = 9.0; const ivec3 d1 = l1dim(), d2 = l2dim(); const int base = d1.x * d1.y * d1.z;
    for (int i = 0; i < 420 && t < b; i++) {
        vec3 g = o + rd * t; ivec3 c = ivec3(floor(g / 8.0)); uint e = pageAt(c);
        if (e == 0u) {
            ivec3 c2 = c >> 4, c1 = c >> 2; float s = 8.0; if (all(greaterThanEqual(c, ivec3(0))) && all(lessThan(c, U.dim.xyz))) { if (occ[base + c2.x + d2.x * (c2.y + d2.y * c2.z)] == 0u) s = 128.0; else if (occ[c1.x + d1.x * (c1.y + d1.y * c1.z)] == 0u) s = 32.0; }
            t += cellExit(g, inv, s) + 2e-3; last = t; dl = 9.0; continue;
        }
        if ((e & SLOT) == 0u) { hit = t * vs; return true; }
        float d = sdf(g); if (d < .012) { if (dl < 8.0 && dl > d + 1e-4) t = mix(last, t, clamp(dl / (dl - d), 0.0, 1.0)); hit = t * vs; return true; } last = t; dl = d; t += max(d * .88, .03);
    }
    return false;
}
// From inside the material to where it ends. bottom: that is the table
bool marchIn(vec3 ro, vec3 rd, float far_, out float hit, out bool bottom) {
    const float vs = U.org.w; vec3 o = toCell(ro), inv = safeInv(rd), hi = vec3(U.dim.xyz * 8); float a, b; hit = far_; bottom = false; if (!boxHit(o, inv, hi, a, b)) { hit = 0.0; return true; } const float lim = far_ / vs; float t = 0.0, last = 0.0, dl = 9.0;
    for (int i = 0; i < 300; i++) {
        if (t >= lim) return false; if (t >= b) { hit = max(b, 0.0) * vs; bottom = rd.y < 0.0 && (o.y + rd.y * b) < .5; return true; }
        vec3 g = o + rd * t; uint e = pageAt(ivec3(floor(g / 8.0))); if (e == 0u) { hit = t * vs; return true; } if ((e & SLOT) == 0u) { t += cellExit(g, inv, 8.0) + 2e-3; last = t; dl = 9.0; continue; }
        float d = -sdf(g); if (d < .012) { if (dl < 8.0 && dl > d + 1e-4) t = mix(last, t, clamp(dl / (dl - d), 0.0, 1.0)); hit = t * vs; return true; } last = t; dl = d; t += max(d * .88, .03);
    }
    hit = t * vs; return t < lim;
}
vec3 surfN(vec3 p, vec3 back) { vec3 g = toCell(p); return safeN(gradAt(g, 1.0) + gradAt(g, .5), back); }
