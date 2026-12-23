#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The board itself: lacquered tiles and black glass walls that reflect the room, each other and the mercury.
layout(location = 0) centroid in vec3 p; layout(location = 1) centroid in vec3 n0; layout(location = 2) centroid in vec4 c; layout(location = 3) flat in uint m;   // m: kind | same bits << 8 | bevel bits << 12 | tile << 16
layout(location = 0) out vec4 o;
void main() {
    int kind = int(m & 255u), same = int(m >> 8 & 15u), bev = int(m >> 12 & 15u), ti = int(m >> 16); vec3 n = normalize(n0), v = normalize(p - u.cam.xyz); Tile T = tb.t[ti]; ivec2 tc = ivec2(ti % int(u.dim.x), ti / int(u.dim.x)); Surf s;
    if (kind == 3) { // the machinery that holds the board up; it fades into the backdrop with depth
        if (dot(n, v) > 0) n = -n; float y = toRoom(p - u.rot[3].xyz).y, fog = smoothstep(-1.5, -10.0, y); vec3 e = env(toRoom(reflect(v, n)), 0.35), up = toRoom(n), k = c.rgb * (u.thB.rgb * 0.8 + 0.05 + u.thC.rgb * 0.18 * max(up.y, 0)) + e * c.rgb * 0.55 + u.thC.rgb * c.a * 1.6;
        vec2 q = gl_FragCoord.xy / u.dim.zw; vec3 bg = mix(u.thB.rgb * 1.15, u.thA.rgb, smoothstep(0.0, 1.0, length((q - vec2(0.62, 0.30)) * vec2(0.9, 1.15)))); o = vec4(mix(k, bg, fog), 1); return; }
    if (kind == 0) { // a tile top
        vec2 f = clamp(p.xz - vec2(tc), 0, 1); s = tileTop(T, tc, f, same, false); vec4 d = vec4(f.y, 1 - f.x, 1 - f.y, f.x); vec3 b = vec3(0); const float R = 0.045;
        if ((bev & 1) != 0) b.z -= smoothstep(R, 0.0, d.x); if ((bev & 2) != 0) b.x += smoothstep(R, 0.0, d.y); if ((bev & 4) != 0) b.z += smoothstep(R, 0.0, d.z); if ((bev & 8) != 0) b.x -= smoothstep(R, 0.0, d.w);
        float e = max(max((bev & 1) != 0 ? smoothstep(R, 0.0, d.x) : 0, (bev & 2) != 0 ? smoothstep(R, 0.0, d.y) : 0), max((bev & 4) != 0 ? smoothstep(R, 0.0, d.z) : 0, (bev & 8) != 0 ? smoothstep(R, 0.0, d.w) : 0)); n = normalize(n + b * 0.8 + vec3(s.bump.x, 0, s.bump.z)); s.alb = mix(s.alb, s.alb * 1.15 + 0.03, e);
    } else if (kind == 1) { // a side
        int ty = int(T.s.x); bool dark = ty == T_WALL || ty == T_POST; s.alb = dark ? vec3(0.022, 0.024, 0.030) : vec3(0.30, 0.31, 0.33); s.emi = vec3(0); s.gloss = 0.9; s.metal = 0; float h = p.y - ((c.r * 65280 + c.g * 255) / 65535 * 8 - 2); // c.rg: this side's top edge, in 16 bits
        float px = fwidth(p.y) * 1.2, w0 = max(0.02, px), w1 = max(0.012, px);   // a line thinner than a pixel gets wider and dimmer, or it breaks into dashes
        if (dark) s.emi = u.thC.rgb * smoothstep(w0, 0.0, abs(h + 0.10)) * 0.55 * 0.02 / w0; else { s.alb *= 0.7 + 0.3 * smoothstep(0.0, -0.05, h); s.emi = u.thC.rgb * smoothstep(w1, 0.0, abs(h + 0.19)) * 0.8 * 0.012 / w1; }
        if (ty == T_DOOR) { float w = (p.x + p.z + p.y) * 2; float q = smoothstep(0.1, 0.0, abs(fract(w) - 0.5) - 0.2); vec3 k = doorColor(T.s.z); s.alb = mix(vec3(0.05), k * 0.7, q); s.emi = k * q * 0.25; }
        if (ty == T_SPRING) s.emi = vec3(1, .78, .12) * (0.25 + 2 * T.s.y) * smoothstep(0.1, 0.0, abs(fract((p.y - c.b) * 14) - 0.5) - 0.2);
        n = normalize(n + vec3(0, 0.6, 0) * smoothstep(-0.03, 0.0, h));
    } else { s.alb = c.rgb; s.emi = c.rgb * c.a * 4; s.gloss = 0.8; s.metal = 1; } // metal fittings
    float ao = kind == 2 ? 0.9 : contact(p, n0), nl = dot(n0, u.sun.xyz), sh = nl > 0 ? shadow(p, n0, gl_FragCoord.xy) : 0; vec3 col = light(p, n, s.alb * (1 - s.metal * 0.7), sh, ao) + s.emi;
    vec3 r = reflect(v, n); if (dot(r, n0) < 0.02) r = normalize(r + n0 * (0.04 - dot(r, n0))); vec3 F0 = mix(vec3(0.045), s.alb, s.metal); vec3 F = F0 + (1 - F0) * pow(1 - clamp(-dot(v, n), 0, 1), 5) * s.gloss;
    vec3 rc; if (kind == 2) rc = env(toRoom(r), 0.3); else { Hit h = trace(p + n0 * 0.012, r, 14, false); rc = shadeHit(p + n0 * 0.012, r, h, 0.10); if (h.kind == 0) rc *= 0.55; }
    col += rc * F * s.gloss * mix(1.0, ao, 0.5); vec3 hv = normalize(u.sun.xyz - v); col += vec3(1, .96, .9) * pow(max(dot(n, hv), 0), 900) * 0.8 * sh * s.gloss; o = vec4(col, 1);
}
