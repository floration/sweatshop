#version 450
layout(set=0, binding=0) uniform sampler2D tex;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 fogc; } pc;
layout(location=0) in vec3 wp;
layout(location=1) in vec3 n;
layout(location=2) in vec2 t;
layout(location=3) in vec4 c;
layout(location=0) out vec4 o;
// cam.xyz = eye, cam.w = fog distance (0 = no fog, used for the UI)
// misc.x = alpha-test threshold (opaque pass), misc.y = time
// fogc.rgb = fog colour, fogc.w = 1 underground (lit by a lamp at the eye instead of the sun)
void main() {
    bool additive = c.a < 0.0;
    vec4 col = vec4(c.rgb, abs(c.a));
    if (t.x >= 0.0) col *= texture(tex, t);
    if (col.a < max(pc.misc.x, 0.004)) discard;
    if (dot(n, n) > 0.01) {
        vec3 N = normalize(n);
        if (pc.fogc.w > 0.5) {
            vec3 Lv = pc.cam.xyz - wp;
            float dl = max(length(Lv), 0.001);
            float lamp = max(dot(N, Lv / dl), 0.0) * clamp(1.0 - dl / 120.0, 0.0, 1.0);
            col.rgb *= 0.16 + 1.05 * lamp + 0.08 * max(N.y, 0.0);
        } else {
            vec3 L = normalize(vec3(0.45, 0.8, 0.3));
            float d = max(dot(N, L), 0.0);
            float sky = 0.5 + 0.5 * N.y;
            col.rgb *= 0.22 + 0.2 * sky + 0.78 * d;
        }
    }
    if (pc.cam.w > 0.0) {
        float dist = length(wp - pc.cam.xyz);
        float f = clamp((dist - 30.0) / (pc.cam.w - 30.0), 0.0, 1.0);
        f = f * (2.0 - f);
        if (additive) col.rgb *= 1.0 - f;
        else col.rgb = mix(col.rgb, pc.fogc.rgb, f);
    }
    o = vec4(col.rgb * col.a, additive ? 0.0 : col.a);
}
