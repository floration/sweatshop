// Video settings (the VIDEO menu, Shift+F10): multisampling, anti-aliasing, quality presets, display mode, frame cap.
//
// Anti-aliasing is two layers:
//   msaa   the scene is rendered with 2/4/8 samples per pixel (the grass needs at least 2: its blades fade out with
//          alpha-to-coverage). Changing it rebuilds the 4 scene pipelines (sky, ground, grass, pills); the render
//          graph makes the new multisampled targets and lets the old ones expire.
//   aa     after the scene (stage 5, before the camera chain, so grain/codec/OSD aren't smeared):
//            1 FXAA  single frame, finds edges by luma and blends across them (fxaa.frag)
//            2 TAA   the scene is rendered half a pixel off in a different direction every frame (Halton 2,3, 8
//                    frames) and taa.frag accumulates it: sub-pixel blades, specular glints and the shadow map's
//                    stair-steps stop shimmering. History is reprojected by the velocity buffer and clipped to
//                    the new frame's colours, then a light CAS sharpen (taa_sharpen.frag) runs on a copy.
//
// quality 0-3 sets the expensive cvars together (table below); touching any of them by hand makes it 4 (custom).

static VkSampleCountFlagBits videoMsaaWanted() {
  static const VkSampleCountFlagBits C[3] = {VK_SAMPLE_COUNT_2_BIT, VK_SAMPLE_COUNT_4_BIT, VK_SAMPLE_COUNT_8_BIT};
  for (int i = (int)CV(msaa); i >= 0; i--) if (V.msaaOk & C[i]) return C[i];
  return VK_SAMPLE_COUNT_1_BIT;
}

// the scene pipelines, against a render pass with the current sample count
static void buildScenePipes() {
  if (R.pSky) {
    vkDeviceWaitIdle(V.dev);
    for (VkPipeline* p : {&R.pSky, &R.pGround, &R.pGrass, &R.pPill}) { vkDestroyPipeline(V.dev, *p, 0); *p = 0; }
  }
  RGShape s; s.colors = {HDR_FMT, VEL_FMT}; s.samples = V.msaa; s.resolve = true; s.depth = DEPTH_FMT;
  VkRenderPass rp = rgCompatPass(s);
  auto opt = [&](bool depthWrite, bool a2c, bool strip) {
    PipeOpt o; o.depthTest = true; o.depthWrite = depthWrite; o.a2c = a2c; o.strip = strip;
    o.rp = rp; o.samples = V.msaa; o.layout = R.pl; o.colors = 2;
    return o;
  };
  R.pSky    = makePipeline(spv_sky_vert, sizeof spv_sky_vert, spv_sky_frag, sizeof spv_sky_frag, opt(false, false, false));
  R.pGround = makePipeline(spv_ground_vert, sizeof spv_ground_vert, spv_ground_frag, sizeof spv_ground_frag, opt(true, false, false));
  R.pGrass  = makePipeline(spv_grass_vert, sizeof spv_grass_vert, spv_grass_frag, sizeof spv_grass_frag, opt(true, true, true));
  R.pPill   = makePipeline(spv_pill_vert, sizeof spv_pill_vert, spv_pill_frag, sizeof spv_pill_frag, opt(true, false, false));
}

struct VideoState {
  bool msaaDirty = false;
  bool applying = false;         // quality preset being applied (its own cvSets don't flip it to custom)
  int taaParity = 0; bool taaOk = false; u32 taaW = 0, taaH = 0;
  float jit[2] = {0, 0};         // this frame's jitter, scene pixels
};
static VideoState VID;

static void videoUpdateMsaa() {   // start of a frame, before the graph
  if (!VID.msaaDirty) return;
  VID.msaaDirty = false;
  VkSampleCountFlagBits w = videoMsaaWanted();
  if (w == V.msaa || w == VK_SAMPLE_COUNT_1_BIT) return;
  V.msaa = w;
  buildScenePipes();
  VID.taaOk = false;
}

static bool taaOn() { return CV(aa) > 1.5f; }
static bool fxaaOn() { return CV(aa) > 0.5f && CV(aa) < 1.5f; }

static float halton(int i, int b) { float f = 1.f, r = 0.f; for (; i > 0; i /= b) { f /= b; r += f * (i % b); } return r; }
// sub-pixel jitter in scene NDC for this frame (sceneW/H: the scene's render size)
static void videoJitter(u32 frame, u32 sceneW, u32 sceneH, float out[4]) {
  out[0] = out[1] = out[2] = out[3] = 0.f;
  VID.jit[0] = VID.jit[1] = 0.f;
  if (!taaOn()) return;
  int i = (int)(frame % 8) + 1;
  VID.jit[0] = halton(i, 2) - 0.5f; VID.jit[1] = halton(i, 3) - 0.5f;
  out[0] = VID.jit[0] * 2.f / tmax(1u, sceneW);
  out[1] = VID.jit[1] * 2.f / tmax(1u, sceneH);
}

// ---- quality presets --------------------------------------------------------------------------------------------
struct QualityRow { int id; float v[4]; };   // low, medium, high (the defaults), ultra
static const QualityRow QUALITY[] = {
  {CV_grass_density,    {400.f, 650.f, 900.f, 1300.f}},
  {CV_grass_lod_dist,   {5.f, 7.f, 9.f, 14.f}},
  {CV_shadow_res,       {1024.f, 2048.f, 2048.f, 4096.f}},
  {CV_shadow_taps,      {4.f, 8.f, 16.f, 16.f}},
  {CV_contact_shadows,  {0.f, 1.f, 1.f, 1.f}},
  {CV_ssr,              {0.f, 1.f, 1.f, 1.f}},
  {CV_ssr_steps,        {12.f, 16.f, 24.f, 40.f}},
  {CV_gi,               {0.f, 0.f, 1.f, 1.f}},
  {CV_gi_steps,         {6.f, 8.f, 10.f, 16.f}},
  {CV_cloud_res,        {0.125f, 0.125f, 0.25f, 0.375f}},
  {CV_cloud_steps,      {24.f, 32.f, 48.f, 72.f}},
  {CV_vol_march,        {0.f, 1.f, 1.f, 1.f}},
  {CV_vol_steps,        {12.f, 20.f, 32.f, 48.f}},
  {CV_vol_res,          {0.25f, 0.25f, 0.5f, 0.5f}},
  {CV_msaa,             {0.f, 1.f, 1.f, 2.f}},
  {CV_aa,               {1.f, 2.f, 2.f, 2.f}},
};
static const int NQUALITY = sizeof QUALITY / sizeof QUALITY[0];
static const char* QUALITY_NAME[5] = {"low", "medium", "high", "ultra", "custom"};

static void qualityApply(int q) {
  if (q < 0 || q > 3) return;
  VID.applying = true;
  for (int i = 0; i < NQUALITY; i++) cvSet(QUALITY[i].id, QUALITY[i].v[q]);
  VID.applying = false;
}

static void videoOnCvar(int id) {
  if (id == CV_msaa) VID.msaaDirty = true;
  if (id == CV_aa) VID.taaOk = false;
  if (id == CV_quality) { qualityApply((int)CV(quality)); return; }
  if (VID.applying) return;
  for (int i = 0; i < NQUALITY; i++)
    if (QUALITY[i].id == id && (int)CV(quality) < 4 && cv[id] != QUALITY[i].v[(int)CV(quality)]) { cv[CV_quality] = 4.f; break; }
}
