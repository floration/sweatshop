#version 450
// The 2007 look: edge smoothing, depth of field, a wide soft bloom, filmic tonemap, a warm grade, film grain.
// Horror pulls the grade towards a sick red-green, adds chromatic fringing, VHS tearing and a bloody vignette.
layout(set=0,binding=0) uniform sampler2D img;
layout(push_constant) uniform P { vec4 a; vec4 b; vec4 c; vec4 d; vec4 e; } p;
// a: W H time fade   b: bloom exposure vignette saturation   c: flash rgb, amount   d: focus dofK aberration grain   e: horror bloodVig glitch warmth
layout(location=0) out vec4 o;

float hsh(vec2 q) { return fract(sin(dot(q, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 aces(vec3 x) { return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0); }

void main() {
    vec2 res = p.a.xy; vec2 px = gl_FragCoord.xy; vec2 uv = px / res; float t = p.a.z;
    float hor = p.e.x, glitch = p.e.z;
    // VHS tearing
    if (glitch > 0.0) {
        float band = floor(uv.y * 40.0 + floor(t * 12.0) * 7.0);
        float r = hsh(vec2(band, floor(t * 20.0)));
        if (r > 1.0 - glitch * 0.35) uv.x += (hsh(vec2(band, 3.0)) - 0.5) * glitch * 0.08;
        uv.y += sin(t * 50.0 + uv.x * 3.0) * glitch * 0.002;
    }
    vec2 tx = 1.0 / res;
    vec4 s0 = textureLod(img, uv, 0.0); vec3 col = s0.rgb; float z = s0.a;
    // edge smoothing: blend towards the neighbours where luminance jumps
    {
        vec3 n1 = textureLod(img, uv + vec2(tx.x, 0), 0.0).rgb, n2 = textureLod(img, uv - vec2(tx.x, 0), 0.0).rgb, n3 = textureLod(img, uv + vec2(0, tx.y), 0.0).rgb, n4 = textureLod(img, uv - vec2(0, tx.y), 0.0).rgb;
        vec3 W = vec3(0.3, 0.59, 0.11); float lc = dot(col, W), l1 = dot(n1, W), l2 = dot(n2, W), l3 = dot(n3, W), l4 = dot(n4, W);
        float mn = min(lc, min(min(l1, l2), min(l3, l4))), mx = max(lc, max(max(l1, l2), max(l3, l4)));
        float ct = (mx - mn) / (mx + 0.08);
        float k = smoothstep(0.15, 0.6, ct) * 0.5;
        col = mix(col, (n1 + n2 + n3 + n4) * 0.25, k);
    }
    // depth of field: the cook's eye sits on the work, far things go soft
    if (p.d.y > 0.0) {
        float coc = clamp(abs(z - p.d.x) / max(z, 0.05) * p.d.y, 0.0, 1.0);
        if (coc > 0.02) {
            vec3 acc = col; float wsum = 1.0; float R = coc * 9.0;
            for (int i = 0; i < 16; i++) {
                float a = float(i) * 2.39996; float rr = sqrt((float(i) + 0.5) / 16.0) * R;
                vec2 o2 = vec2(cos(a), sin(a)) * rr * tx; vec4 s = textureLod(img, uv + o2, 0.0);
                float sc = clamp(abs(s.a - p.d.x) / max(s.a, 0.05) * p.d.y, 0.0, 1.0);
                float w = s.a < z ? sc : 1.0;   // nearer, sharp things don't smear over the blur
                acc += s.rgb * w; wsum += w;
            }
            col = acc / wsum;
        }
    }
    // chromatic fringing towards the corners
    if (p.d.z > 0.0) {
        vec2 dv = (uv - 0.5); float k = p.d.z * dot(dv, dv) * 4.0;
        col.r = mix(col.r, textureLod(img, uv - dv * k * 0.03, 0.0).r, 0.85);
        col.b = mix(col.b, textureLod(img, uv + dv * k * 0.03, 0.0).b, 0.85);
    }
    // bloom: two golden spirals over the bright parts
    if (p.b.x > 0.0) {
        vec3 bl = vec3(0.0); float aspect = res.x / res.y;
        for (int ring = 0; ring < 2; ring++) {
            float R = ring == 0 ? 0.018 : 0.07; vec3 acc = vec3(0.0);
            for (int i = 0; i < 20; i++) {
                float a = float(i) * 2.39996 + float(ring) * 1.3; float rr = sqrt((float(i) + 0.5) / 20.0) * R;
                vec2 o2 = vec2(cos(a) / aspect, sin(a)) * rr; vec3 s = textureLod(img, uv + o2, 0.0).rgb;
                acc += max(s - vec3(0.9), vec3(0.0)) * (1.0 - rr / R * 0.6);
            }
            bl += acc / 20.0 * (ring == 0 ? 1.0 : 0.8);
        }
        col += bl * p.b.x;
    }
    col *= p.b.y;
    col = aces(col);
    col = pow(col, vec3(1.0 / 2.2));
    // grade
    float l = dot(col, vec3(0.299, 0.587, 0.114));
    col = mix(vec3(l), col, p.b.w);
    col *= mix(vec3(1.0), vec3(1.04, 1.0, 0.93), p.e.w);   // kitchen warmth
    col = mix(col, vec3(l) * vec3(1.15, 0.82, 0.72) + vec3(0.0, 0.015, 0.0), hor * 0.55);
    col = mix(col, col * col * 1.4, hor * 0.25);   // crushed, contrasty
    vec2 dv = uv - 0.5; float vg = dot(dv, dv);
    col *= 1.0 - p.b.z * vg * 1.8;
    col = mix(col, vec3(0.25, 0.0, 0.0), clamp(p.e.y * smoothstep(0.08, 0.35, vg) * 1.4, 0.0, 0.9));
    col = mix(col, p.c.rgb, p.c.a);
    col *= 1.0 - p.a.w;
    col += (hsh(px + fract(t * 7.3) * 100.0) - 0.5) * p.d.w;
    o = vec4(clamp(col, 0.0, 1.0), 1.0);
}
