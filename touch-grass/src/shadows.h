// The sun's shadows and the screen-space lighting's CPU half (GPU side: shaders/lighting.glsl, gi.frag,
// scene_hist.frag, vol_light.frag, glass.frag):
//   - sun shadow map: one orthographic depth map (shadow_res^2) looking down the sun's direction, covering
//     shadow_range metres around the camera. Its centre moves in whole texels in light space, so shadow edges don't
//     crawl as you walk (temporally stable). Depth is 0.5 + (distance toward the sun) / (2 x range), so like the
//     scene's reverse Z, bigger = nearer the light. Pills, the props and (shadow_grass) the blades cast; filtering is
//     in the receivers (PCF / PCSS from the sun's real angular size).
//   - scene history: last frame's finished HDR scene + linear depth at gi_res, for contact shadows, reflections
//     and GI. Reprojected with last frame's view-projection, so static surfaces line up exactly.
//   - screen-space GI: ping-pong images at the history's size, accumulated over frames.
//   - the UBO blocks for all of it, plus the materials and the volumetric fog march.
#pragma once

struct ShadowState {
  VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; int res = 0; bool needClear = true;
  float vp[16];                 // world -> shadow clip
  float texel = 0, half = 0, range = 0;
  Tex hist; u32 histW = 0, histH = 0; bool histOk = false, histClear = true;
  Tex gi[2]; int giParity = 0; bool giOk = false;
};
static ShadowState SH;

static void cross3(const float a[3], const float b[3], float o[3]) {
  o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0];
}
static void norm3(float v[3]) { float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (l > 1e-9f) { v[0] /= l; v[1] /= l; v[2] /= l; } }

// The sun's view: an orthographic box around the camera, its centre snapped to the texel grid.
static void shadowSetup(const float eye[3], const float sun[3]) {
  ShadowState& S = SH;
  S.half = CV(shadow_range);
  S.range = S.half + 30.f;
  S.texel = 2.f * S.half / (float)tmax(S.res, 1);
  float lz[3] = {sun[0], sun[1], sun[2]};
  norm3(lz);
  float up[3] = {0, 1, 0}, lx[3], ly[3];
  if (fabsf(lz[1]) > 0.999f) { up[0] = 1; up[1] = 0; }
  cross3(up, lz, lx); norm3(lx);
  cross3(lz, lx, ly);
  auto dot3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
  float sx = floorf(dot3(eye, lx) / S.texel + 0.5f) * S.texel, sy = floorf(dot3(eye, ly) / S.texel + 0.5f) * S.texel;
  float sz = dot3(eye, lz);
  float row[4][4] = {
    {lx[0] / S.half, lx[1] / S.half, lx[2] / S.half, -sx / S.half},
    {ly[0] / S.half, ly[1] / S.half, ly[2] / S.half, -sy / S.half},
    {lz[0] / (2.f * S.range), lz[1] / (2.f * S.range), lz[2] / (2.f * S.range), 0.5f - sz / (2.f * S.range)},
    {0, 0, 0, 1}};
  for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) S.vp[c * 4 + r] = row[r][c];
}
static bool shadowsOn() { return CV(shadows) > 0.5f; }
// the UBO: shadowVP, shd0-2, ss0-1, gi0-1, brdf0, mat0-2, vol0-1 (common.glsl)
static void shadowUBO(float sunRadius, const float glassPos[3], float vp[16], float shd[3][4], float ss[2][4], float gi[2][4],
                      float brdf[4], float mat[3][4], float vol[2][4]) {
  memcpy(vp, SH.vp, sizeof SH.vp);
  float a[3][4] = {{shadowsOn() ? 1.f : 0.f, SH.texel, CV(shadow_filter), tanf(sunRadius) * CV(shadow_softness)},
                   {CV(shadow_bias), SH.half, SH.range, CV(shadow_taps)},
                   {CV(contact_shadows), CV(contact_length), CV(contact_steps), CV(contact_grass)}};
  memcpy(shd, a, sizeof a);
  float b[2][4] = {{CV(ssr), CV(ssr_max_rough), CV(ssr_steps), CV(ssr_thickness)},
                   {CV(ssr_dist), SH.histOk ? 1.f : 0.f, (float)tmax(SH.histW, 1u), (float)tmax(SH.histH, 1u)}};
  memcpy(ss, b, sizeof b);
  float g[2][4] = {{CV(gi), CV(gi_strength), CV(gi_occlusion), CV(gi_rays)},
                   {CV(gi_steps), CV(gi_dist), SH.giOk ? CV(gi_history) : 0.f, CV(gi_thickness)}};
  memcpy(gi, g, sizeof g);
  brdf[0] = CV(brdf_multiscatter); brdf[1] = CV(spec_occlusion); brdf[2] = CV(ao_multibounce); brdf[3] = CV(light_debug);
  float m[3][4] = {{CV(pill_roughness), CV(pill_metalness), CV(pill_sss), CV(pill_emissive)},
                   {CV(sss_radius), CV(glass_ior), CV(glass_roughness), CV(glass_absorption)},
                   {glassPos[0], glassPos[1], glassPos[2], CV(props)}};
  memcpy(mat, m, sizeof m);
  float v[2][4] = {{CV(vol_march), CV(vol_steps), CV(vol_dist), CV(fog_noise)},
                   {CV(fog_noise_size), CV(fog_drift), 0.f, 0.f}};
  memcpy(vol, v, sizeof v);
}
