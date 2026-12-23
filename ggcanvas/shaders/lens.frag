#version 460
// lens.frag - first step of a capture: the light that reaches each point of the picture, and how far out of focus it is (alpha).
#include "common.glsl"
#include "photo.glsl"
#define WEAR
#include "look.glsl"
layout(location = 0) out vec4 o;
// from a pixel of the picture to a place on the canvas, in units from its middle. False when the ray misses the wall.
bool toCanvas(vec2 p, out vec2 c, out float depth) {
    vec2 f = p / pc.win.zw * 2.0 - 1.0; f *= (1.0 + ph.az.w * dot(f, f) * 0.5) / (1.0 + ph.az.w); depth = 0.0;
    if (ph.eye.w < 0.5) { c = ph.fram.xy + f * ph.fram.zw; return true; }
    vec3 d = ph.az.xyz + ph.ax.xyz * (f.x * ph.ax.w) + ph.ay.xyz * (f.y * ph.ay.w); if (d.z > -1e-3) { c = vec2(0); return false; } depth = -ph.eye.z / d.z; c = ph.eye.xy + d.xy * depth; return true;
}
void main() {
    vec2 p = gl_FragCoord.xy + pc.win.xy, c, cx, cy, f = p / pc.win.zw * 2.0 - 1.0; float z, q; const vec2 E = 0.5 * vec2(g.reg[0].zw - g.reg[0].xy) / Z; if (!toCanvas(p, c, z)) { o = vec4(0.02, 0.02, 0.02, 0.0); return; }
    toCanvas(p + vec2(1, 0), cx, q); toCanvas(p + vec2(0, 1), cy, q); const float px = clamp(max(length(cx - c), length(cy - c)) * Z, 0.01, 64.0); eyeOn = ph.eye.w > 0.5; eyeP = ph.eye.xyz;
    const vec2 out_ = abs(c) - E; float cover = ph.rad.w > 0.5 ? 1.0 : clamp(0.5 - max(out_.x, out_.y) * Z / px, 0.0, 1.0); vec3 col = vec3(0);
    if (cover > 0.0 && eyeOn) { float up; const vec3 d = vec3(c, 0.0) - eyeP; c = clamp(relief(c, d, px, 0, up), -E, E); z *= 1.0 - up / eyeP.z; }
    aaMM = max(px / (5.0 * Z), 0.01); if (cover > 0.0) col = area((c + E) * Z + vec2(g.reg[0].xy), 0, px);
    if (cover < 1.0) { vec3 e = 0.5 * g.rm.rgb; for (int i = 0; i < int(g.rm.w); i++) { vec3 L; float a; const bool away = g.lt[i * 3].w < 0.5; vec3 k = fromLight(i, vec3(c, 0), L, a); e += 0.5 * k * (away ? 1.0 : max(L.z, 0.0)); } const vec2 d = max(out_ - 12.0, vec2(0)); col = mix(vec3(0.165, 0.163, 0.16) * e * (1.0 - 0.5 * exp(-length(d) / 30.0)), col, cover); }
    col *= badLight(f);
    // a real lens: what is not at the distance in focus spreads over a disc, and the corners are softer than the middle
    float blur = eyeOn ? ph.foc.x * abs(1.0 - ph.foc.y / max(z, 1.0)) : 0.0; const float r2 = dot(f, f) * 0.5; blur += ph.foc.w * r2 * r2; o = vec4(min(col, vec3(64)), min(blur, ph.foc.z));
}
