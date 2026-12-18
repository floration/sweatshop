#version 450
#extension GL_GOOGLE_include_directive : require
// Textured character. Layer 0 of the array is the diffuse map, layers 1-2 are matcaps (1 enemy shiny green, 2
// friendly orange). vC.a >= 0: diffuse lit like the world plus a rim glow in the player's colour (vC.rgb, strength vC.a).
// vC.a < 0: matcap layer -vC.a, exactly as hughsk/matcap's matcap.frag + matcap.glsl (the colour is the texel).
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 misc; vec4 lpos; vec4 lcol; } pc;
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(location = 0) in vec3 vP;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec4 vC_;
layout(location = 3) in vec2 vUV;
layout(location = 0) out vec4 o;
#include "fog.glsl"
void main() {
  // vC.a beyond +-10: the same body drawn colour-inverted (a photo negative) while the laser's x-ray skeleton shows
  // inside it (skel.h skelZapDraw); the real value is 10 nearer zero
  vec4 vC = vC_;
  // vC.a beyond +-20 first: this body is being electrocuted by the shaft, so its outline (post.frag) turns white;
  // marked by writing alpha 0.25 instead of 0
  bool zap = vC.a <= -20.0 || vC.a >= 20.0;
  if (zap) vC.a += vC.a < 0.0 ? 20.0 : -20.0;
  bool inv = vC.a <= -10.0 || vC.a >= 10.0;
  // goochie: the outline stays black, and inverts to white only on the frames the body is inverted
  float outA = inv ? 0.25 : 0.0;
  if (inv) vC.a += vC.a < 0.0 ? 10.0 : -10.0;
  // (solid: the skeleton is drawn over everything, so it no longer needs to show through)
  // gibs (model.h gibDraw): matcap (a < 0) or diffuse marked a >= 2 carry the dissolve in g (0..1) and the block size
  // in screen pixels + the chunk's seed in b. Whole screen-pixel blocks drop out by a hash of the block and the
  // chunk; the blocks next in line glow hot.
  bool gib = vC.a < 0.0 || vC.a >= 2.0;
  float dis = gib ? vC.g : 0.0;
  // goochie: no outlines on the dissolving gib chunks: alpha 0.4 tells post.frag to skip its outline on them
  if (gib) outA = 0.4;
  float edge = 0.0;
  if (dis > 0.0) {
    float cpx = max(floor(vC.b), 1.0);
    float seed = fract(vC.b);
    vec2 cell = floor(gl_FragCoord.xy / cpx);
    float h = fract(sin(dot(cell + seed * 97.0, vec2(12.9898, 78.233))) * 43758.5453);
    if (h < dis) discard;
    edge = h < dis + 0.15 * min(dis * 8.0, 1.0) ? 1.0 : 0.0;
  }
  vec3 n = normalize(vN);
  vec3 base = texture(tex, vec3(vUV, 0.0)).rgb * 1.35;
  vec3 V = normalize(pc.cam.xyz - vP);
  vec3 dl = pc.lpos.xyz - vP;
  float dd = max(length(dl), 1.0);
  float att = clamp(1.0 - dd / max(pc.lpos.w, 1.0), 0.0, 1.0);
  vec3 col;
  if (vC.a < 0.0) {
    // hughsk/matcap (matcap.glsl): reflect the eye ray off the normal, both in view space (x right, y up, z toward
    // the viewer), and map the reflection onto the sphere picture. The camera basis comes out of the view-projection
    // matrix rows (see viewProj): row 0 ~ right, row 1 ~ -up, row 3 = forward.
    vec3 Rt = normalize(vec3(pc.vp[0][0], pc.vp[1][0], pc.vp[2][0]));
    vec3 Up = -normalize(vec3(pc.vp[0][1], pc.vp[1][1], pc.vp[2][1]));
    vec3 Fw = normalize(vec3(pc.vp[0][3], pc.vp[1][3], pc.vp[2][3]));
    vec3 eye = vec3(dot(-V, Rt), dot(-V, Up), -dot(-V, Fw));
    vec3 nv = normalize(vec3(dot(n, Rt), dot(n, Up), -dot(n, Fw)));
    vec3 r = reflect(eye, nv);
    float m = 2.8284271247461903 * sqrt(r.z + 1.0);
    vec2 muv = r.xy / max(m, 1e-4) + 0.5;
    muv.y = 1.0 - muv.y;  // GL's v runs up the image, ours runs down
    // matcap.frag: the colour is the matcap texel (no diffuse or lights); the fog still swallows it at range
    // vC.r: hue rotation in turns (the enemy's ENEMY HUE knob), turned around the grey axis
    vec3 mc = texture(tex, vec3(muv, -vC.a)).rgb;
    float th = vC.r * 6.2831853;
    vec3 k = vec3(0.57735027);
    mc = mc * cos(th) + cross(k, mc) * sin(th) + k * dot(k, mc) * (1.0 - cos(th));
    mc = mix(clamp(mc, 0.0, 1.0), vec3(1.0, 0.95, 0.8), edge * 0.85);
    if (inv) mc = 1.0 - mc;
    o = vec4(applyModelFog(mc, vP), outA);  // alpha 0 marks player pixels: post.frag doesn't dither them
    return;
  } else {
    vec3 L = normalize(vec3(0.35, 0.25, 0.9));
    float dif = max(dot(n, L), 0.0);
    float hemi = 0.5 + 0.5 * n.z;
    col = base * (0.45 + 0.35 * hemi + 0.55 * dif);
    col += base * pc.lcol.rgb * att * att * (0.35 + 0.65 * max(dot(n, dl / dd), 0.0));
    float rim = pow(1.0 - max(dot(n, V), 0.0), 2.5);
    if (!gib) col += vC.rgb * vC.a * rim;
  }
  col = mix(col, vec3(1.0, 0.95, 0.8), edge * 0.85);
  if (inv) col = 1.0 - clamp(col, 0.0, 1.0);
  o = vec4(applyModelFog(col, vP), outA);  // alpha 0 marks player pixels: post.frag doesn't dither them
}
