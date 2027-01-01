#version 450
#extension GL_GOOGLE_include_directive : require
// Clumps of five blades around the player. One record per clump, the blades are made up here. They bend out of the way, lie flat underfoot and swing back past the middle.
#include "common.glsl"
layout(location = 0) in vec4 aAt;      // place and size
layout(location = 0) out vec3 vP; layout(location = 1) flat out vec3 vRoot; layout(location = 2) out vec2 vUp;      // vUp: how far up the blade, and a number of its own
const int B = 5; const vec2 C[9] = vec2[9](vec2(-1, 0), vec2(1, 0), vec2(-0.86, 0.5), vec2(-0.86, 0.5), vec2(1, 0), vec2(0.86, 0.5), vec2(-0.86, 0.5), vec2(0.86, 0.5), vec2(0, 1));
void main() {
    int b = gl_VertexIndex / 9; vec2 c = C[gl_VertexIndex % 9]; vec3 root = aAt.xyz; float t = u.cam.w, far = length(root - u.cam.xyz), id = h21(floor(root.xz * 64.0) + float(b) * 13.0 + 4096.0), a = float(b) * 1.2566 + id * 1.1, lean = 0.20 + 0.32 * fract(id * 7.3);
    // further away there are fewer clumps, each one shrinks away when it is its turn, and the others get wider for it (Renderer::grassKeep does the same sum). In the end all of them sink into the ground
    float no = (floor(aAt.w) + 0.5) / 255.0, keep = far < 16.0 ? 1.12 : max(0.16, pow(16.0 / far, 1.35)) * 1.12, wide = 1.0 / sqrt(clamp(keep / 1.12, 0.1, 1.0));
    float size = fract(aAt.w) * smoothstep(0.0, 0.12, keep - no) * smoothstep(64.0, 34.0, far) *smoothstep(0.9, 2.2, far) * (1.0 - 0.8 * u.seas.w * (1.0 - island(root))) * (0.75 + 0.5 * fract(id * 31.0)); if (size < 0.02) { gl_Position = vec4(0, 0, -1, 1); vP = vRoot = root; vUp = vec2(0); return; }
    vec2 out2 = vec2(cos(a), sin(a)), side = vec2(-out2.y, out2.x); float H = size, W = (0.026 + 0.05 * H) * wide;
    // the wind comes in waves that run over the meadow
    float w = 0.10 + 0.30 * min(u.wx.w, 1.4), gust = 0.55 + 0.45 * sin(dot(root.xz, vec2(0.42, 0.25)) - t * (1.2 + u.wx.w)), slow = isAt(REEF) ? 0.45 : 1.0; vec2 bend = vec2(0.86, 0.5) * w * gust + vec2(sin(t * 2.3 * slow + root.x * 1.7 + id * 3.0), cos(t * 1.9 * slow + root.z * 1.9)) * 0.07;
    vec2 d = root.xz - u.who.xz; float l = length(d), k = max(0.0, 1.0 - l / 0.62) * step(abs(root.y - u.who.y), 0.8), flat_ = k; bend += d / max(l, 0.05) * k * 1.5;
    for (int i = 0; i < 12; i++) { vec4 q = u.trail[i]; if (q.w <= 0.0) continue; d = root.xz - q.xy; l = length(d); k = max(0.0, 1.0 - l / 0.58) * q.w; if (k <= 0.0) continue; float s = exp(-q.z * 2.6) * cos(q.z * 13.0); bend += d / max(l, 0.05) * k * s * 1.1; flat_ = max(flat_ - 0.0, k * s); }
    float bl = length(bend); if (bl > 1.25) bend *= 1.25 / bl; flat_ = clamp(flat_, -0.5, 1.0); H *= 1.0 - 0.45 * flat_; W *= 1.0 + 0.5 * flat_;      // squash and stretch: lower means wider
    float y = c.y; vec2 off = out2 * (0.045 + lean * H * y * y) + bend * H * y * y * 0.9; vec3 p = root + vec3(off.x, H * y * (1.0 - 0.32 * min(1.0, dot(bend, bend)) * y) - 0.015, off.y); p.xz += side * c.x * W * 0.5; vP = p; vRoot = root; vUp = vec2(y, id); gl_Position = u.vp * vec4(p - u.cam.xyz, 1);
}
