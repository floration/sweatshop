#version 450
// N64-style: lighting and fog are worked out per vertex (Gouraud) and just interpolated across the triangle.
layout(location=0) in vec3 pos;
layout(location=1) in vec3 nrm;
layout(location=2) in vec2 uv;
layout(location=3) in vec4 col;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 fogc; } pc;
layout(location=0) out vec4 c;     // lit vertex colour (alpha < 0 = additive)
layout(location=1) out vec2 t;
layout(location=2) out float fogf;
// cam.xyz = eye, cam.w = fog distance (0 = no fog, used for the UI)
// misc.zw = world-space xz offset (the map wraps, so terrain is drawn once per visible copy)
// fogc.rgb = fog colour, fogc.w = 1 underground (lit by a lamp at the eye instead of the sun)
void main() {
    vec3 wp = pos + vec3(pc.misc.z, 0.0, pc.misc.w);
    gl_Position = pc.vp * vec4(wp, 1.0);
    t = uv;
    c = col;
    if (dot(nrm, nrm) > 0.01) {
        vec3 N = normalize(nrm);
        float light;
        if (pc.fogc.w > 0.5) {
            vec3 Lv = pc.cam.xyz - wp;
            float dl = max(length(Lv), 0.001);
            float lamp = max(dot(N, Lv / dl), 0.0) * clamp(1.0 - dl / 120.0, 0.0, 1.0);
            light = 0.16 + 1.05 * lamp + 0.08 * max(N.y, 0.0);
        } else {
            vec3 L = normalize(vec3(0.45, 0.8, 0.3));
            float d = max(dot(N, L), 0.0);
            float sky = 0.5 + 0.5 * N.y;
            light = 0.22 + 0.2 * sky + 0.78 * d;
        }
        c.rgb *= light;
    }
    fogf = 0.0;
    if (pc.cam.w > 0.0) {
        float dist = length(wp - pc.cam.xyz);
        float f = clamp((dist - 30.0) / (pc.cam.w - 30.0), 0.0, 1.0);
        fogf = f * (2.0 - f);
    }
}
