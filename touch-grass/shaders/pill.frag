#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
// Capsules: the players (coloured plastic with a glowing visor) and the material test props by the spawn:
// polished gold (metal) and jade (subsurface scattering). The glass one is glass.frag.
layout(push_constant) uniform PC { vec4 pos; vec4 col; vec4 size; vec4 prev; } pc;
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vN;
layout(location = 2) in vec3 vLocal;
layout(location = 3) in vec4 vCur;
layout(location = 4) in vec4 vPrev;
layout(location = 0) out vec4 outC;
layout(location = 1) out vec2 outVel;
void main() {
  float r = pc.size.x;
  int kind = int(pc.col.a + 0.5);
  Surface s = surfaceDefault(pc.col.rgb, normalize(vN));
  vec3 pa = pc.pos.xyz + vec3(0.0, r, 0.0), pb = pc.pos.xyz + vec3(0.0, pc.size.y - r, 0.0);
  if (kind == 2) {          // gold: F0 is the measured colour of gold, no diffuse at all
    s.albedo = vec3(1.0, 0.766, 0.336); s.metal = 1.0; s.rough = 0.22;
  } else if (kind == 3) {   // jade: green stone that light wanders through
    s.albedo = vec3(0.32, 0.72, 0.42); s.rough = 0.28; s.sss = 1.0;
    s.sssMfp = u.mat1.x * 3.0 * (vec3(0.25) + 0.75 * s.albedo);
  } else {                  // a player: coloured plastic
    s.rough = u.mat0.x; s.metal = u.mat0.y; s.sss = u.mat0.z;
    s.sssMfp = u.mat1.x * (vec3(0.3) + 0.7 * s.albedo);
    // a dark glossy visor band at eye height on the front, so you can tell which way a pill faces; it glows
    bool visor = vLocal.z > 0.0 && vLocal.y > pc.size.y * 0.5 - r * 1.25 && vLocal.y < pc.size.y * 0.5 - r * 0.55 && abs(vLocal.x) < r * 0.75;
    if (visor) {
      s.albedo = vec3(0.02, 0.025, 0.03); s.rough = 0.12; s.metal = 0.0; s.sss = 0.0;
      s.emissive = mix(pc.col.rgb, vec3(1.0), 0.35) * u.mat0.w;
    }
  }
  s.ao = mix(0.55, 1.0, smoothstep(0.0, 0.5, vPos.y - pc.pos.y));
  if (s.sss > 0.0) {   // how far the sun's light has to go through the body to come out here
    vec3 L = u.sunDir.xyz;
    if (dot(s.N, L) < 0.3) {
      s.thick = capExit(vPos - s.N * 0.003, L, pa, pb, r);
      vec3 entry = vPos + L * s.thick;
      s.thickShadow = sunShadowMap(entry, capNormal(entry, pa, pb, r), 1.0);
    }
  }
  outC = vec4(shadeScene(s, vPos), 1.0);
  outVel = motionVector(vCur, vPrev);
}
