#version 450
// One layer of a sky. src\sky.h has the same code for the previews, keep them alike.
layout(set = 0, binding = 0) uniform sampler2D tex;
layout(push_constant) uniform PC { mat4 m; vec4 cam; vec4 a; vec4 b; vec4 c; } pc;   // cam.w: which kind of layer
layout(location = 0) in vec3 vDir;
layout(location = 1) in vec4 vTint;
layout(location = 0) out vec4 o;
float hash(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float noise(vec2 p) { vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f); return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y); }
void main() {
    float kind = pc.cam.w; if (kind < 0.5) { o = vec4(pc.c.rgb, 1.0); return; } if (kind < 1.5) { o = vTint; return; }
    if (kind < 30.0) {   // one side of a box: +x +y -x -y +z -z. a, b, c turn the direction. From 20 on the six pictures are laid out as in a cube map
        vec3 d = vec3(dot(pc.a.xyz, vDir), dot(pc.b.xyz, vDir), dot(pc.c.xyz, vDir)), m = abs(d); bool cube = kind > 19.5; int f = int(kind + 0.5) - (cube ? 20 : 10); vec2 uv;
        if (f == 0) uv = vec2(-d.y, -d.z) / m.x; else if (f == 1) uv = vec2(d.x, -d.z) / m.y; else if (f == 2) uv = vec2(d.y, -d.z) / m.x; else if (f == 3) uv = vec2(-d.x, -d.z) / m.y; else if (f == 4) uv = vec2(-d.y, d.x) / m.z; else uv = vec2(-d.y, -d.x) / m.z;
        if (cube) { if (f == 0) uv = vec2(-d.z, -d.y) / m.x; else if (f == 1) uv = vec2(d.x, d.z) / m.y; else if (f == 2) uv = vec2(d.z, -d.y) / m.x; else if (f == 3) uv = vec2(d.x, -d.z) / m.y; else if (f == 4) uv = vec2(d.x, -d.y) / m.z; else uv = vec2(-d.x, -d.y) / m.z; }
        uv = uv * 0.5 + 0.5; if (pc.a.w > 0.5) uv.y = min(uv.y * 2.0, 1.0); vec4 t = texture(tex, uv);
        int side = m.z >= m.x && m.z >= m.y ? (d.z > 0.0 ? 4 : 5) : m.x >= m.y ? (d.x > 0.0 ? 0 : 2) : (d.y > 0.0 ? 1 : 3); if (side != f) discard; o = vec4(t.rgb, 1.0); return;
    }
    vec3 d = normalize(vDir);
    if (kind < 31.0) {   // clouds as Cocaine Diesel has them: nearly black, drifting, in front of a dull gray, with one bright spot
        vec2 p = d.xy / max(d.z, 0.02) * 0.9, w = vec2(0.09, -0.07) * pc.a.x; float v = 0.0, k = 0.5, s = 1.4; for (int i = 0; i < 5; i++) { v += k * noise(p * s + w * (1.0 + float(i) * 0.35) + v * 2.6); k *= 0.5; s *= 2.03; }
        float sun = pow(max(dot(d, pc.b.xyz), 0.0), 66.0); vec3 c = mix(vec3(0.27), vec3(0.95), min(sun * 1.6, 1.0)); float cover = smoothstep(0.30, 0.66, v) * smoothstep(0.0, 0.35, d.z); o = vec4(mix(c, vec3(0.10), cover * 0.92), 1.0); return;
    }
    vec2 st; if (kind < 41.0) { vec3 q = d * vec3(1.0, 1.0, 3.0); st = q.xy * (378.0 / length(q)); }   // Quake: two layers on a flattened dome
    else { if (d.z < 0.0 && -d.z >= max(abs(d.x), abs(d.y))) discard; float R = 4096.0, h = kind - 100.0, z = d.z * R; vec3 q = d * (sqrt(z * z + 2.0 * R * h + h * h) - z); q.z += R; q = normalize(q); st = acos(clamp(q.xy, -1.0, 1.0)); }   // Quake 3: clouds on a huge sphere h above the ground
    vec2 uv = vec2(dot(pc.a.xyz, vec3(st, 1.0)), dot(pc.b.xyz, vec3(st, 1.0))); if (pc.a.w != 0.0) uv += sin(vec2(d.x + d.z, d.y) * 12.566 + pc.b.w) * pc.a.w;
    vec4 t = texture(tex, uv); o = t * pc.c;
}
