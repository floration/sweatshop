// lighting.glsl - the light sources, shared by world.vert (per-vertex, N64 style) and world.frag (per-pixel).
// Needs common.glsl first (the frame uniforms, v).
vec3 pointLights(vec3 p, vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - p; float l = length(d); float a = max(0.0, 1.0 - l / v.lp[i].w); s += v.lc[i].rgb * a * a * (0.3 + 0.7 * max(0.0, dot(N, d / max(l, 1e-3)))); }
    return s;
}
vec3 headlights(vec3 p, vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 2; i++) {
        if (v.hlp[i].w <= 0.0) continue;
        vec3 d = v.hlp[i].xyz - p; float l = length(d); vec3 L = d / max(l, 1e-3);
        float cone = smoothstep(0.82, 0.97, dot(-L, v.hld[i].xyz));
        float att = 1.0 / (1.0 + l * l * 0.0016);
        s += vec3(1.0, 0.93, 0.8) * cone * att * v.hlp[i].w * 9.0 * (0.25 + 0.75 * max(dot(N, L), 0.0));
    }
    return s;
}
// everything but the sun: sky and ground bounce, street lamps, headlights, the noir fills
vec3 fillLight(vec3 p, vec3 N) {
    float night = v.skyTop.w;
    vec3 skyAmb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.6);
    vec3 L = mix(v.ground.rgb, skyAmb, N.y * 0.5 + 0.5) * v.sun.w + pointLights(p, N) + headlights(p, N);
    L += vec3(0.08, 0.5, 0.5) * max(dot(N, normalize(vec3(0.55, 0.2, -0.6))), 0.0) * 0.3 * night;   // a teal fill from across the street
    L += vec3(0.6, 0.12, 0.1) * max(-N.y * 0.3 + 0.2 * (1.0 - abs(N.y)), 0.0) * 0.15 * night;      // the red glow of the haze
    return L;
}
// the shininess each material's highlight uses (the vertex shader can't see the per-pixel window patterns, so
// facades get the glass value)
float shinOf(int m) { return m == 3 ? 18.0 : m == 4 ? 20.0 : (m == 6 || m == 7 || m == 21) ? 120.0 : m == 10 ? 220.0 : m == 11 || m == 27 ? 300.0 : m == 12 ? 160.0 : m == 13 ? 10.0 : m == 23 ? 100.0 : 24.0; }
