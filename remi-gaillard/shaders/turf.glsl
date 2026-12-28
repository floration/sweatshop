// the artificial turf, shared by the blades and the ground under them so that one turns into the other without a seam:
// which way the pile leans, where the white fibers are, and what a patch of it looks like from far away
const vec3 FIBER_A = vec3(0.040, 0.150, 0.030), FIBER_B = vec3(0.092, 0.215, 0.038), THATCH = vec3(0.15, 0.14, 0.055), PAINT = vec3(0.74, 0.77, 0.70), TURF = vec3(0.062, 0.172, 0.033);

float aline(float d, float w, float f) { float e = max(w, f * 0.6); return (1.0 - smoothstep(e - f * 0.5, e + f * 0.5, abs(d))) * min(1.0, w / max(f * 0.6, 1e-5)); }      // half width w, f = size of a pixel here. Never thinner than a pixel, only fainter
float arect(vec2 p, vec2 h, float w, float f) { vec2 q = abs(p) - h; return aline(max(q.x, q.y), w, f); }
float marks(vec2 p, bool park, float f) {
    if (park) {
        const vec2 H = vec2(8.0, 13.0); float l = arect(p, H, 0.05, f), g = H.y - abs(p.y);
        l = max(l, abs(p.x) < H.x ? aline(p.y, 0.05, f) : 0.0); l = max(l, g > 0.0 ? aline(length(vec2(p.x, g)) - 5.0, 0.05, f) : 0.0);
        return max(l, 1.0 - smoothstep(0.11 - f * 0.5, 0.11 + f * 0.5, length(p)));
    }
    const vec2 H = vec2(30.0, 45.0); const float W = 0.06; float l = arect(p, H, W, f);
    l = max(l, abs(p.x) < H.x ? aline(p.y, W, f) : 0.0); l = max(l, aline(length(p) - 8.0, W, f));
    vec2 q = vec2(p.x, H.y - abs(p.y));          // from the goal line inward
    if (q.y > 0.0) { l = max(l, arect(q, vec2(16.0, 13.0), W, f)); l = max(l, arect(q, vec2(8.0, 5.0), W, f)); }
    if (q.y > 13.0) l = max(l, aline(length(q - vec2(0.0, 9.0)) - 8.0, W, f));
    l = max(l, 1.0 - smoothstep(0.13 - f * 0.5, 0.13 + f * 0.5, length(q - vec2(0.0, 9.0)))); return max(l, 1.0 - smoothstep(0.15 - f * 0.5, 0.15 + f * 0.5, length(p)));
}
float pile(vec2 p, bool park, float f) { float w = park ? 2.6 : 6.0, s = abs(fract(p.y / w * 0.5) - 0.5) * 2.0; return clamp((s - 0.5) * w * 2.0 / max(f, 0.03), -1.0, 1.0) * (1.0 - U.sh.z) * (U.camF.w > 2.5 && U.camF.w < 3.5 ? 0.22 : 1.0); }      // the rolls it was laid in: every other one leans the other way. On the big pitch you can hardly tell
vec3 turfAlbedo(vec2 p, bool park, float f) { return mix(TURF * (0.90 + 0.20 * fbm(p * 0.35)), PAINT, marks(p, park, f)); }
// leaning away from you you see the lit sides of the fibers, leaning toward you the tips and the dark between them
float pileShade(vec3 v, float pl) { return 1.0 + 0.17 * pl * clamp(v.z * 3.0, -1.0, 1.0); }
vec3 turfFar(vec3 alb, vec3 p, float vis, float ao, float pl) {
    vec3 V = normalize(U.cam.xyz - p), L = U.sun.xyz; float k = pileShade(V, pl);
    vec3 c = alb * k * (U.sunCol.rgb * vis * (0.32 + 0.52 * L.y) + ambientAt(openAt(p + vec3(0.0, U.volA.w, 0.0)), vec3(0, 1, 0)) * 0.80 * ao);
    float s = pow(max(dot(reflect(-V, vec3(0, 1, 0)), L), 0.0), 6.0); return c + U.sunCol.rgb * vis * s * 0.016 * k + around(vec3(-V.x, V.y, -V.z), 1.0) * 0.008 * ao;
}

// grass that grew by itself: outside the pitch
vec3 lawnAlbedo(vec2 p) { float a = fbm(p * 0.45), b = fbm(p * 1.9 + 31.0); return mix(mix(vec3(0.060, 0.125, 0.022), vec3(0.135, 0.205, 0.040), a), vec3(0.24, 0.22, 0.085), smoothstep(0.58, 0.85, b) * 0.55); }
vec3 lawnFar(vec3 alb, vec3 p, vec3 n, float vis, float ao) { return alb * (U.sunCol.rgb * vis * (0.25 + 0.6 * max(dot(n, U.sun.xyz), 0.0)) + ambientAt(openAt(p + n * U.volA.w), n) * 0.8 * ao); }
