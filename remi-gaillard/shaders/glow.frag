#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// The neon itself. No blur over the picture: every pixel works out how near it passes to the tube, and that is the glow.
layout(location = 0) flat in vec3 vCol;
layout(location = 1) flat in vec3 vMid;
layout(location = 2) flat in int vWhat;
layout(location = 3) in vec3 vWorld;
layout(location = 4) in vec2 vAlong;
layout(location = 0) out vec4 o;      // color already multiplied by alpha

const int FIRST[7] = int[7](0, 15, 19, 21, 37, 39, 42);
const vec4 TUBE[42] = vec4[42](
    vec4(-0.20, -0.34, -0.20, 0.34), vec4(-0.20, 0.34, 0.05, 0.34), vec4(0.05, 0.34, 0.094, 0.334), vec4(0.094, 0.334, 0.135, 0.317), vec4(0.135, 0.317, 0.170, 0.290), vec4(0.170, 0.290, 0.197, 0.255), vec4(0.197, 0.255, 0.214, 0.214), vec4(0.214, 0.214, 0.22, 0.17),
    vec4(0.22, 0.17, 0.214, 0.126), vec4(0.214, 0.126, 0.197, 0.085), vec4(0.197, 0.085, 0.170, 0.050), vec4(0.170, 0.050, 0.135, 0.023), vec4(0.135, 0.023, 0.094, 0.006), vec4(0.094, 0.006, 0.05, 0.0), vec4(0.05, 0.0, -0.20, 0.0),      // P
    vec4(-0.20, -0.34, -0.20, 0.34), vec4(-0.20, 0.34, 0.20, 0.34), vec4(-0.20, 0.0, 0.14, 0.0), vec4(-0.20, -0.34, 0.20, -0.34),      // E
    vec4(-0.18, 0.34, -0.18, -0.34), vec4(-0.18, -0.34, 0.20, -0.34),      // L
    vec4(0.24, 0.0, 0.222, 0.130), vec4(0.222, 0.130, 0.170, 0.240), vec4(0.170, 0.240, 0.092, 0.314), vec4(0.092, 0.314, 0.0, 0.34), vec4(0.0, 0.34, -0.092, 0.314), vec4(-0.092, 0.314, -0.170, 0.240), vec4(-0.170, 0.240, -0.222, 0.130), vec4(-0.222, 0.130, -0.24, 0.0),
    vec4(-0.24, 0.0, -0.222, -0.130), vec4(-0.222, -0.130, -0.170, -0.240), vec4(-0.170, -0.240, -0.092, -0.314), vec4(-0.092, -0.314, 0.0, -0.34), vec4(0.0, -0.34, 0.092, -0.314), vec4(0.092, -0.314, 0.170, -0.240), vec4(0.170, -0.240, 0.222, -0.130), vec4(0.222, -0.130, 0.24, 0.0),      // O
    vec4(-0.24, 0.34, 0.24, 0.34), vec4(0.0, 0.34, 0.0, -0.34),      // T
    vec4(-0.24, -0.34, 0.0, 0.34), vec4(0.0, 0.34, 0.24, -0.34), vec4(-0.155, -0.10, 0.155, -0.10));      // A
const float R = 0.021;

void main() {
    if (vWhat == 100) { float a = vCol.r * (1.0 - vAlong.x * vAlong.x) * smoothstep(0.0, 0.25, vAlong.y) * smoothstep(1.0, 0.55, vAlong.y); o = vec4(vec3(0.86, 0.90, 0.95) * a, a); return; }
    int k = vWhat & 7; float a = U.cam.w * 1.4; vec3 X = vec3(cos(a), 0.0, sin(a)), eye = U.cam.xyz, d = normalize(vWorld - eye);
    if (vWhat >= 8) {      // a tube of light seen from the ground
        float s = 0.0; for (int i = FIRST[k]; i < FIRST[k + 1]; i++) { vec4 t = TUBE[i]; vec3 v = vMid + X * (t.x + t.z) * 0.5 + vec3(0.0, (t.y + t.w) * 0.5, 0.0) - vWorld; float q = dot(v, v); s += length(t.zw - t.xy) * v.y / (q * sqrt(q)); }
        float g = min(s * 0.075, 0.6); g *= smoothstep(1.3, 0.6, distance(vMid.xz, vWorld.xz)); o = vec4(vCol * g, g * 0.55); return;
    }
    float m = 9.0; for (int i = FIRST[k]; i < FIRST[k + 1]; i++) {      // everything looked at along the view, where a distance to the ray is a distance to a point
        vec4 t = TUBE[i]; vec3 p = vMid + X * t.x + vec3(0.0, t.y, 0.0) - eye, q = vMid + X * t.z + vec3(0.0, t.w, 0.0) - eye; p -= d * dot(p, d); q -= d * dot(q, d); vec3 e = q - p; m = min(m, length(p + e * clamp(-dot(p, e) / max(dot(e, e), 1e-8), 0.0, 1.0)));
    }
    float px = distance(eye, vMid) * 2.0 * U.camU.w / U.fog.w, tube = clamp((R - m) / px + 0.5, 0.0, 1.0) * min(1.0, 2.0 * R / px), out_ = max(m - R, 0.0);
    float g = (0.72 * exp(-out_ / 0.026) + 0.42 * exp(-out_ / 0.12)) * smoothstep(0.52, 0.14, out_); vec4 halo = vec4(vCol * g, g * 0.72);
    vec3 heart = mix(mix(vCol, vec3(1.0), 0.40), vec3(1.0), 1.0 - smoothstep(R * 0.25, R * 0.95, m)); o = mix(halo, vec4(heart, 1.0), tube);
}
