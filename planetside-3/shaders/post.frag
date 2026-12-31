#version 460
// light to picture: corners darkened where things meet (kept in alpha, blurred in the next pass), glow, tone
layout(set = 0, binding = 0) uniform sampler2D col;
layout(set = 0, binding = 1) uniform sampler2D dep;
layout(push_constant) uniform Push {
    vec4 rect; // of this view: from, size in uv
    vec4 proj; // tan x, tan y, near, far
    vec4 a;    // time, blur, fade, hurt
    vec4 b;    // screen size, ao on, -
} pc;
layout(location = 0) in vec2 U;
layout(location = 0) out vec4 o;
float zAt(vec2 uv) {
    float d = textureLod(dep, uv, 0.).r;
    return pc.proj.z * pc.proj.w / (pc.proj.z + d * (pc.proj.w - pc.proj.z)); // depth runs backwards: 1 is near, 0 is far
}
vec3 posAt(vec2 v, float z) { return vec3((v * 2. - 1.) * pc.proj.xy * z, z); }
vec3 tone(vec3 x) { return clamp((x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14), 0., 1.); }
void main() {
    vec2 uv = pc.rect.xy + U * pc.rect.zw;
    vec3 c = textureLod(col, uv, pc.a.y).rgb;
    float ao = 1.;
    float z = zAt(uv);
    if (pc.b.z > .5 && z < 220.) {
        vec3 p = posAt(U, z);
        vec2 px = 1. / (pc.b.xy * pc.rect.zw);
        float zx1 = zAt(uv + vec2(px.x, 0) * pc.rect.zw), zx0 = zAt(uv - vec2(px.x, 0) * pc.rect.zw), zy1 = zAt(uv + vec2(0, px.y) * pc.rect.zw), zy0 = zAt(uv - vec2(0, px.y) * pc.rect.zw);
        vec3 dx = abs(zx1 - z) < abs(zx0 - z) ? posAt(U + vec2(px.x, 0), zx1) - p : p - posAt(U - vec2(px.x, 0), zx0);
        vec3 dy = abs(zy1 - z) < abs(zy0 - z) ? posAt(U + vec2(0, px.y), zy1) - p : p - posAt(U - vec2(0, px.y), zy0);
        vec3 n = normalize(cross(dx, dy));
        if (n.z > 0.) n = -n;
        float R = .9 + z * .012, sr = R / (z * pc.proj.y * 2.), occ = 0.;
        ivec2 q = ivec2(gl_FragCoord.xy) & 3;
        float rot = float((q.x * 4 + q.y * 7) & 15) / 16. * 6.2832;
        float step_ = float((q.x * 5 + q.y * 3) & 3) * .25; // six looks a pixel; the next pass puts sixteen pixels together
        for (int i = 0; i < 6; i++) {
            float f = (float(i) + .125 + step_) / 6., an = rot + float(i) * 2.399;
            vec2 of = vec2(cos(an) * pc.proj.y / pc.proj.x, sin(an)) * f * sr, w = U + of;
            if (any(lessThan(w, vec2(0))) || any(greaterThan(w, vec2(1)))) continue;
            float zz = zAt(pc.rect.xy + w * pc.rect.zw);
            vec3 e = posAt(w, zz) - p;
            float l = length(e);
            occ += max(dot(n, e / max(l, 1e-3)) - .12, 0.) * smoothstep(R * 1.6, R * .3, l);
        }
        ao = clamp(1. - occ / 6. * 2.1, .25, 1.);
        ao = mix(ao, 1., smoothstep(120., 220., z));
    }
    vec3 glow = textureLod(col, uv, 2.).rgb * .4 + textureLod(col, uv, 3.).rgb * .35 + textureLod(col, uv, 4.).rgb * .25;
    c += max(glow - .85, 0.) * .55;
    c = tone(c * .60);
    c = max(mix(vec3(dot(c, vec3(.299, .587, .114))), c, 1.24), 0.);
    c = pow(c, vec3(1. / 2.2));
    vec2 v = U - .5;
    c *= 1. - dot(v, v) * .28;
    c = mix(c, vec3(.75, .06, .03), pc.a.w * smoothstep(.12, .5, dot(v, v)) * .7);
    // a grain of noise before the picture is rounded to 8 bits, or dark skies show steps
    vec2 q = gl_FragCoord.xy;
    float r1 = fract(52.9829189 * fract(dot(q, vec2(.06711056, .00583715)))), r2 = fract(52.9829189 * fract(dot(q + 61.7, vec2(.00583715, .06711056))));
    o = vec4(c * (1. - pc.a.z) + (r1 + r2 - 1.) / 255., ao);
}
