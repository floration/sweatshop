#version 450
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
float n1(float x) { float i = floor(x), f = fract(x); return mix(h12(vec2(i, 1.7)), h12(vec2(i + 1.0, 1.7)), f * f * (3.0 - 2.0 * f)); }
// post[0] exposure contrast color sepia | [1] grain vignette flicker scratches | [2] bloom thresh ao dof
// [3] focus chroma curve scanlines | [4] weave letterbox fade spiral | [5] tint.rgb dither | [6] outline sharpen time pixelate | [7] W H debug 0
void main() {
    vec4 P0 = U.post[0], P1 = U.post[1], P2 = U.post[2], P3 = U.post[3], P4 = U.post[4], P5 = U.post[5], P6 = U.post[6], P7 = U.post[7];
    vec2 res = P7.xy; float t = P6.z; vec2 px = 1.0 / res; float k270 = res.y / 270.0;
    vec2 q = uv;
    float bar = P3.z;
    if (bar > 0.0) { vec2 cc = q * 2.0 - 1.0; cc *= 1.0 + bar * dot(cc, cc) * 0.12; q = cc * 0.5 + 0.5;
        if (q.x < 0.0 || q.x > 1.0 || q.y < 0.0 || q.y > 1.0) { o = vec4(0, 0, 0, 1); return; } }
    q += vec2(n1(t * 6.0) - 0.5, n1(t * 4.3 + 7.0) - 0.5) * P4.x * 0.004;
    if (P6.w > 1.0) q = (floor(q * res / P6.w) + 0.5) * P6.w / res;
    vec4 c0 = texture(sceneTex, q); float depth = c0.a; vec3 col = c0.rgb;
    if (P3.y > 0.0) { vec2 dir = (q - 0.5) * P3.y * 0.012; col.r = texture(sceneTex, q + dir).r; col.b = texture(sceneTex, q - dir).b; }
    if (P6.y > 0.0) { vec3 bl = texture(sceneTex, q + vec2(px.x, 0)).rgb + texture(sceneTex, q - vec2(px.x, 0)).rgb + texture(sceneTex, q + vec2(0, px.y)).rgb + texture(sceneTex, q - vec2(0, px.y)).rgb; col += (col - bl * 0.25) * P6.y; }
    if (P2.w > 0.0) {
        float coc = clamp(abs(depth - P3.x) / max(P3.x, 0.1), 0.0, 1.0) * P2.w * 4.0 * k270;
        if (coc > 0.3) { vec3 acc = col; float ws = 1.0;
            for (int i = 0; i < 16; i++) { float a = float(i) * 2.39996; float r = sqrt(float(i) + 0.5) / 4.0 * coc; vec4 s = texture(sceneTex, q + vec2(cos(a), sin(a)) * r * px);
                float w = s.a < depth - 0.5 ? clamp(abs(s.a - P3.x) / max(P3.x, 0.1) * 2.0, 0.0, 1.0) : 1.0; acc += s.rgb * w; ws += w; }
            col = acc / ws; }
    }
    if (P2.z > 0.0 && depth < 4000.0) {
        float occ = 0.0; float rad = clamp(10.0 / depth, 1.0, 7.0) * k270; float j = h12(q * res + fract(t) * 0.0);
        for (int i = 0; i < 8; i++) { float a = float(i) * 0.785 + j * 0.8; vec2 o2 = vec2(cos(a), sin(a)) * rad * (0.6 + float(i & 1)) * px;
            float d2 = texture(sceneTex, q + o2).a; float dz = depth - d2;
            occ += clamp(dz / (depth * 0.03 + 0.04), 0.0, 1.0) * (1.0 - clamp((dz - depth * 0.12) / (depth * 0.1 + 0.1), 0.0, 1.0)); }
        col *= 1.0 - P2.z * occ / 8.0 * 0.85;
    }
    if (P6.x > 0.0) {
        float dl = texture(sceneTex, q + vec2(px.x, 0)).a, dr = texture(sceneTex, q - vec2(px.x, 0)).a, du = texture(sceneTex, q + vec2(0, px.y)).a, dd = texture(sceneTex, q - vec2(0, px.y)).a;
        float e = abs(dl + dr + du + dd - 4.0 * depth) / max(depth, 0.5); col *= 1.0 - P6.x * smoothstep(0.06, 0.18, e);
    }
    if (P2.x > 0.0) {
        vec3 b = vec3(0);
        for (int i = 0; i < 20; i++) { float a = float(i) * 2.39996; float r = (1.5 + float(i) * 0.8) * k270; vec3 s = texture(sceneTex, q + vec2(cos(a), sin(a)) * r * px).rgb; b += max(s - P2.y, 0.0) / (1.0 + float(i) * 0.12); }
        col += b * P2.x * 0.09;
    }
    col *= P0.x;
    col = (col * (2.51 * col + 0.03)) / (col * (2.43 * col + 0.59) + 0.14);
    col = clamp(col, 0.0, 1.0);
    float l = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(vec3(l), col, P0.z);
    col = mix(col, l * vec3(1.08, 0.95, 0.76), P0.w);
    col *= P5.rgb;
    col = clamp((col - 0.5) * P0.y + 0.5, 0.0, 1.0);
    col *= 1.0 + (n1(t * 18.0) - 0.5) * P1.z * 0.3;
    if (P1.w > 0.0) {
        float fr = floor(t * 18.0);
        for (int kk = 0; kk < 3; kk++) { float hx = h12(vec2(fr, float(kk)));
            if (hx < P1.w * 0.5) { float x = h12(vec2(fr * 1.3, float(kk) + 5.0)); float w = abs(uv.x - x) * res.x;
                float on = step(h12(vec2(floor(uv.y * res.y / (5.0 * k270)), fr + float(kk))), 0.8);
                col = mix(col, vec3(h12(vec2(float(kk), fr)) > 0.4 ? 0.95 : 0.08), (1.0 - smoothstep(0.2, 1.0 * k270, w)) * 0.6 * on); } }
        float dust = h12(floor(uv * res / (1.5 * k270)) + fr * 7.13);
        if (dust > 1.0 - P1.w * 0.0012) col = vec3(h12(vec2(fr, 3.0)) > 0.5 ? 0.92 : 0.04);
    }
    col += (h12(floor(uv * res) + fract(t * 13.1) * 517.0) - 0.5) * P1.x * 0.35;
    vec2 vv = (uv - 0.5) * vec2(res.x / res.y, 1.0);
    col *= mix(1.0, smoothstep(1.25, 0.25, length(vv) * 1.35), P1.y);
    col *= 1.0 - P3.w * 0.35 * (0.5 + 0.5 * sin(uv.y * res.y * 3.14159));
    if (abs(uv.y - 0.5) > 0.5 - P4.y * 0.5) col = vec3(0);
    if (P4.w > 0.0) {
        vec2 sp = (uv - 0.5) * vec2(res.x / res.y, 1.0); float r = length(sp); float a = atan(sp.y, sp.x);
        float s = fract(a / 6.28318 + log(r + 0.002) * 1.1 - t * 0.5); float band = smoothstep(0.45, 0.5, s) - smoothstep(0.95, 1.0, s);
        float k = P4.w; col = mix(col, vec3(band), clamp(k * 1.6 - r * 0.6, 0.0, 1.0));
    }
    col *= 1.0 - P4.z;
    if (P5.w > 0.0) {
        int bx = int(mod(floor(uv.x * res.x), 4.0)), by = int(mod(floor(uv.y * res.y), 4.0));
        float B[16] = float[16](0., 8., 2., 10., 12., 4., 14., 6., 3., 11., 1., 9., 15., 7., 13., 5.);
        float lv = mix(255.0, 7.0, P5.w); col = floor(col * lv + B[by * 4 + bx] / 16.0) / lv;
    }
    int dv = int(P7.z + 0.5);
    if (dv == 1) col = vec3(clamp(depth / 80.0, 0.0, 1.0));
    if (dv == 2) col = c0.rgb / (1.0 + c0.rgb);
    o = vec4(clamp(col, 0.0, 1.0), 1.0);
}
