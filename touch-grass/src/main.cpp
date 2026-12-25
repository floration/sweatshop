// touch grass - a small PvP FPS, starting from the ground up: a 100 x 100 m lawn of textured grass blades (millions,
// built on the GPU from nothing), pill-shaped players, rudimentary FPS movement and a bot that stands around.
// Grass after GPU Gems ch.7 ("Rendering Countless Blades of Waving Grass") and Pixelant's UE/Niagara write-up:
// textured blade cards from a scanned blade (albedo + generated normal and roughness), instanced per tile with
// distance LOD, alpha-to-coverage on 4x MSAA, sine-wave + gust wind, players push the grass aside.
// The debug console (`, or one category per F key) has a slider for every grass, wind and light setting.
// Rendering goes through a render graph (rgraph.h) that follows the 12-stage camera pipeline in README.txt.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "shaders_spv.h"
#include "grass_tex.inc"

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
template <class T> static inline T tmin(T a, T b) { return a < b ? a : b; }
template <class T> static inline T tmax(T a, T b) { return a > b ? a : b; }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

#include "console.h"

static LARGE_INTEGER qpf;
static double nowMs() { LARGE_INTEGER c; QueryPerformanceCounter(&c); return (double)c.QuadPart * 1000.0 / (double)qpf.QuadPart; }

// ---------------------------------------------------------------------------------------------------------------
// Game
static const int MAXP = 8;
static const float PR = 0.35f, PH = 1.8f, EYE = 1.62f, CROUCH_H = 1.2f, CROUCH_EYE = 1.05f;
static const float FIELD = 50.f;        // half size of the 100 m plane
static const float TILE = 4.f;          // grass tile size
static const int NTILE = (int)(FIELD * 2 / TILE);
static const float SIM_DT = 1.f / 250.f;

struct Player {
  bool active, bot, onGround;
  float p[3], v[3], yaw, pitch, crouch;   // crouch 0..1
  float col[3];
};
static Player P[MAXP];
static int me = 0;
// The material test props by the spawn (props cvar): pills that stand still. Kind as in pill.vert: 2 gold
// (metal), 3 jade (subsurface scattering), 4 glass (glass.frag).
struct Prop { float p[3]; int kind; };
static const Prop PROPS[3] = {{{1.6f, 0.f, -3.4f}, 4}, {{-1.6f, 0.f, -3.4f}, 2}, {{-3.0f, 0.f, -2.4f}, 3}};
static float gYaw = 0, gPitch = 0;

static HWND hwnd;
static bool running = true, captured = false, minimized = false, fullscreen = true;
static bool keys[256];
static RECT winRect = {100, 100, 1380, 820};
static UiMouse mouse;

static void spawnBot() {
  Player& b = P[1];
  memset(&b, 0, sizeof b);
  b.active = b.bot = true;
  float fx = sinf(gYaw), fz = cosf(gYaw);
  b.p[0] = clampf(P[me].p[0] + fx * 7.f, -FIELD + 1, FIELD - 1);
  b.p[2] = clampf(P[me].p[2] + fz * 7.f, -FIELD + 1, FIELD - 1);
  b.yaw = atan2f(P[me].p[0] - b.p[0], P[me].p[2] - b.p[2]);
  b.onGround = true;
  b.col[0] = 0.75f; b.col[1] = 0.12f; b.col[2] = 0.10f;
}

static void resetGame() {
  memset(P, 0, sizeof P);
  Player& m = P[me];
  m.active = true; m.p[0] = 0; m.p[2] = -8; m.onGround = true;
  m.col[0] = 0.15f; m.col[1] = 0.35f; m.col[2] = 0.8f;
  gYaw = 0; gPitch = -0.12f;
  spawnBot();
}

static void movePlayer(Player& pl, float wx, float wz, bool jump, bool sprint, bool crouch, bool walk = false) {
  float dt = SIM_DT;
  pl.crouch = clampf(pl.crouch + (crouch ? dt : -dt) * 8.f, 0.f, 1.f);
  float wl = sqrtf(wx * wx + wz * wz);
  if (wl > 0) { wx /= wl; wz /= wl; }
  float maxs = walk ? CV(walk_speed) : CV(move_speed) * (sprint && !crouch ? 1.6f : 1.f);
  maxs *= pl.crouch > 0.5f ? 0.5f : 1.f;
  if (pl.onGround) {
    if (jump) { pl.v[1] = CV(jump); pl.onGround = false; }
    else {
      float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[2] * pl.v[2]);
      if (sp > 0) {
        // friction stops slow motion outright (the 2.5 m/s floor), but never below half the target speed, so
        // walking (and slow crouching) can still get going
        float ns = sp - tmax(sp, wl > 0 ? tmin(2.5f, maxs * 0.5f) : 2.5f) * 7.f * dt;
        if (ns < 0) ns = 0;
        pl.v[0] *= ns / sp; pl.v[2] *= ns / sp;
      }
    }
  }
  if (wl > 0) {
    float cur = pl.v[0] * wx + pl.v[2] * wz, add = maxs - cur;
    if (add > 0) {
      float as = (pl.onGround ? 12.f : 1.5f) * dt * maxs;
      if (as > add) as = add;
      pl.v[0] += as * wx; pl.v[2] += as * wz;
    }
  }
  if (!pl.onGround) pl.v[1] -= CV(gravity) * dt;
  for (int i = 0; i < 3; i++) pl.p[i] += pl.v[i] * dt;
  if (pl.p[1] <= 0) { pl.p[1] = 0; if (pl.v[1] < 0) pl.v[1] = 0; pl.onGround = true; }
  else pl.onGround = false;
  for (int i = 0; i < 3; i += 2) {
    float lim = FIELD - PR;
    if (pl.p[i] > lim) { pl.p[i] = lim; pl.v[i] = 0; }
    if (pl.p[i] < -lim) { pl.p[i] = -lim; pl.v[i] = 0; }
  }
}

static bool shotInput = false;   // --shots: keys[] is driven by the test, not the keyboard
static void simTick() {
  Player& m = P[me];
  float wx = 0, wz = 0;
  bool jump = false, sprint = false, crouch = false, walk = false;
  if ((captured || shotInput) && !con.open) {
    float fx = sinf(gYaw), fz = cosf(gYaw), rx = -fz, rz = fx;
    if (keys['W']) { wx += fx; wz += fz; }
    if (keys['S']) { wx -= fx; wz -= fz; }
    if (keys['D']) { wx += rx; wz += rz; }
    if (keys['A']) { wx -= rx; wz -= rz; }
    jump = keys[VK_SPACE]; sprint = keys[VK_SHIFT]; crouch = keys[VK_CONTROL] || keys['C'];
    walk = keys[VK_MENU];
  }
  m.yaw = gYaw; m.pitch = gPitch;
  movePlayer(m, wx, wz, jump, sprint, crouch, walk);
  if (CV(props) > 0.5f)
    for (const Prop& pr : PROPS) {   // the props are solid
      float dx = m.p[0] - pr.p[0], dz = m.p[2] - pr.p[2], d = sqrtf(dx * dx + dz * dz);
      if (d < PR * 2 && m.p[1] < PH) {
        if (d < 1e-4f) { dx = 1; dz = 0; d = 1; }
        m.p[0] += dx / d * (PR * 2 - d); m.p[2] += dz / d * (PR * 2 - d);
        float vn = (m.v[0] * dx + m.v[2] * dz) / d;
        if (vn < 0) { m.v[0] -= vn * dx / d; m.v[2] -= vn * dz / d; }
      }
    }
  for (int s = 0; s < MAXP; s++) {
    Player& o = P[s];
    if (s == me || !o.active) continue;
    if (o.bot) movePlayer(o, 0, 0, false, false, false);   // the bot does nothing yet
    // pills don't overlap
    float dx = m.p[0] - o.p[0], dz = m.p[2] - o.p[2], d = sqrtf(dx * dx + dz * dz);
    if (d < PR * 2 && fabsf(m.p[1] - o.p[1]) < PH) {
      if (d < 1e-4f) { dx = 1; dz = 0; d = 1; }
      float push = PR * 2 - d;
      m.p[0] += dx / d * push; m.p[2] += dz / d * push;
      float vn = (m.v[0] * dx + m.v[2] * dz) / d;
      if (vn < 0) { m.v[0] -= vn * dx / d; m.v[2] -= vn * dz / d; }
    }
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Vulkan + the render graph
#include "vkcore.h"
#include "rgraph.h"
#include "lens.h"
#include "sensor.h"
#include "camera.h"
#include "process.h"
#include "env.h"
#include "camrig.h"
#include "sky.h"
#include "clouds.h"
#include "shadows.h"

struct UBO {
  float viewProj[16], prevViewProj[16];
  float camPos[4], camRight[4], camUp[4], camFwd[4], sunDir[4], sunCol[4], fogP[4];
  float gA[4], gB[4], gC[4], gD[4], gE[4], w0[4], w1[4], tr[4];
  float players[8][4];
  float post[4][4];
  float tm[4], dbg[4];
  float lens[4][4];
  float sens[4][4];
  float cam[4][4];
  float dip[5][4], cod[2][4], grd[5][4];
  float env[6][4];
  float sky[4][4];
  float cld[6][4];
  float sky2[3][4];
  float shadowVP[16];
  float shd[3][4], ss[2][4], gi[2][4], brdf[4], mat[3][4], vol[2][4];
  float opt[2][4], lk[6][4], osdL[4], osdS[8][4];   // look.h
  float taa[4];                                     // video.h: TAA jitter
};
static const int MAXIMG = 8, NFRAMES = 2, MAXUIV = 200000, MAXTS = 96;
static const int PILL_VERTS = 32 * 17 * 6;
static const float NEAR_Z = 0.03f;
// Frame buffer formats. Everything up to stage 11 is floating point; only the swapchain is 8-bit.
static const VkFormat DEPTH_FMT = VK_FORMAT_D32_SFLOAT;          // scene depth, reverse Z, MSAA
static const VkFormat HDR_FMT = VK_FORMAT_R16G16B16A16_SFLOAT;   // radiance and every post stage's image
static const VkFormat VEL_FMT = VK_FORMAT_R16G16_SFLOAT;         // motion vectors
static const VkFormat LDEPTH_FMT = VK_FORMAT_R32_SFLOAT;         // resolved linear depth

// ---- The pipeline --------------------------------------------------------------------------------------------------
static const char* STAGE_NAME[12] = {
  "GEOMETRY & MATERIAL", "PHYSICALLY BASED LIGHTING", "GLOBAL ILLUMINATION & REFLECTIONS", "VOLUMETRICS & ATMOSPHERE",
  "HDR SCENE BUFFER", "CAMERA LENS SIMULATION", "OPTICAL ABERRATIONS", "SENSOR SIMULATION", "EXPOSURE & WHITE BALANCE",
  "DIGITAL IMAGE PROCESSING", "VIDEO COMPRESSION SIMULATION", "COLOR GRADING & OUTPUT"};
static const char* STAGE_NOTE[12] = {
  "metal/rough Surface, SSS, emissive, glass", "sun: GGX+Smith+multiscatter, PCSS map, contact", "IBL, SSR, screen-space GI (multi-bounce)",
  "sky, clouds, aerial persp., fog march, IBL", "RGBA16F color + RG16F velocity + depth", "projection, distortion, CA, vignette, softness", "DoF; lens dirt, bloom, halation (pre-sensor)",
  "shutter/rolling, photosites, Bayer", "auto exposure + auto WB", "GT7 tone map, sharpen", "Y'CbCr, chroma sub., DCT, I/P frames",
  "format (tape/film/pixels, OSD), grade, dither"};

// The fullscreen post-processing framework: stages 6-11 as a list of effects, run in this order. Each is one
// fragment shader (see shaders/post_common.glsl) and says which stage 5 buffers it reads; the render graph gives
// each a fresh RGBA16F target, recycles images, and leaves a switched-off effect out of the frame. Adding an
// effect = a shader in shaders/, a line in shaders_spv.h and a line here. An effect that moves pixels around
// (FX_WARP) also gets the depth and velocity buffers warped the same way for everything after it (lens_depth /
// lens_velocity.frag); those passes only run if something later reads them. FX_SENSOR is the sensor's own
// little sub-graph (photosites -> demosaic -> optional debug view), FX_DOF the depth of field's
// (CoC + downsample -> blur at lens_dof_res -> composite). Before stage 8 (addStats in renderFrame): the shutter,
// the lens surface + glare (dirt, bloom, halation from one pyramid), then the camera statistics pass that measures
// the image for auto exposure / WB / AF (camera.h).
enum { PR_DEPTH = 1, PR_VEL = 2, PR_HDR = 4 };
// FX_DIP: tone curve -> sharpen; FX_CODEC: the encoder/decoder chain with its reference frame.
enum { FX_PLAIN, FX_WARP, FX_SENSOR, FX_DOF, FX_DIP, FX_CODEC };
struct PostFx { const char* name; int stage; int cvar; const u32* spv; size_t bytes; u32 reads; int kind; VkPipeline pipe; };
static PostFx POST_FX[] = {
  {"lens",     6,  CV_stage_lens,     spv_lens_frag,     sizeof spv_lens_frag,     0,      FX_WARP,   0},
  {"optics",   7,  CV_stage_optics,   spv_optics_frag,   sizeof spv_optics_frag,   0,      FX_DOF,    0},
  {"sensor",   8,  CV_stage_sensor,   spv_sensor_frag,   sizeof spv_sensor_frag,   0,      FX_SENSOR, 0},
  {"exposure", 9,  CV_stage_exposure, spv_exposure_frag, sizeof spv_exposure_frag, 0,      FX_PLAIN,  0},
  {"dip",      10, CV_stage_dip,      spv_dip_frag,      sizeof spv_dip_frag,      0,      FX_DIP,    0},
  {"codec",    11, CV_stage_codec,    spv_codec_frag,    sizeof spv_codec_frag,    PR_VEL, FX_CODEC,  0},   // motion-compensated prediction
};
static LensState gLens;     // this frame's lens setup, for the readouts
static SensorState gSensor; // and the sensor's
static const int NPOSTFX = sizeof POST_FX / sizeof POST_FX[0];

// GPU time per stage (index = stage number, 0 = the UI pass) and per graph pass.
static double stageMs[13];
static bool stageRan[13];
static bool gpuTimed = false;
static std::vector<std::pair<std::string, double>> passMs;

struct Renderer {
  VkFormat fmt;
  bool pmMailbox = false, pmImmediate = false;
  VkDescriptorSetLayout dsl, dslPost; VkPipelineLayout pl, plPost; VkDescriptorPool dpool;
  VkPipeline pSky, pGround, pGrass, pPill, pUI, pGrade, pDepthResolve, pBufView, pLensDepth, pLensVel, pSensorRaw, pDemosaic, pSensorView;
  VkPipeline pStats, pDofCoc, pDofBlur, pShutter;
  VkPipeline pBloomPre, pBloomDown, pBloomUp, pSharpen, pCodecEnc, pDctR, pDctC, pIdctC, pIdctR, pCodecDec, pCodecView, pCopy;
  Tex codecHist; u32 histW = 0, histH = 0; bool histOk = false;   // stage 11's reference frame (persists across frames)
  VkPipeline pLensSim, pLensDirt, pVolShafts, pVol;
  Tex lensMap[2]; u32 mapW = 0, mapH = 0;                         // the lens surface simulation (ping-pong)
  VkPipeline pSkyTrans, pSkyMs, pSkyView, pSkyAmb;
  Tex skyTrans, skyMs, skyView, skyAmb;                           // the sky's tables (persistent, in set 0)
  VkPipeline pCloudShadow, pClouds, pCloudResolve, pIblCapture, pIblFilter;
  Tex cloudNoiseT, cloudShadowT, cloudHist[2];                    // noise (3D), shadow map, on-screen history (ping-pong)
  VkImage iblImg = 0; VkDeviceMemory iblMem = 0; VkImageView iblArray = 0, iblLayer[IBL_LAYERS];   // the sky capture + levels
  VkSampler sRepeat = 0, sIbl = 0, sShadow = 0;
  VkPipeline pShadowPill = 0, pShadowGrass = 0, pGlass = 0, pSceneHist = 0, pGi = 0, pVolLight = 0;   // shadows.h
  VkPipeline pLook = 0, pStreak = 0, pStreakApply = 0;                                               // look.h
  VkPipeline pTaa = 0, pTaaSharpen = 0, pFxaa = 0; Tex taaHist[2];                                   // video.h
  VkSampler sLin, sNear, sPost;
  Tex grassAlb, grassNrm, font, dummy;
  VkSwapchainKHR sc = 0; VkExtent2D ext = {0, 0};
  u32 nimg = 0; VkImage imgs[MAXIMG]; VkImageView views[MAXIMG]; VkSemaphore done[MAXIMG];
  struct Frame {
    VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer ubo, vb; VkDeviceMemory uboMem, vbMem; u8* uboMap; u8* vbMap;
    VkDescriptorSet ds;           // set 0: UBO + textures
    VkDescriptorPool postPool;    // set 1 of every post pass, reset each frame
    VkQueryPool qp = 0; int nts = 0; int tsStage[MAXTS]; std::string tsName[MAXTS];
    VkBuffer stats; VkDeviceMemory statsMem; float* statsMap; bool statsPending = false;   // camera measurements
  } fr[NFRAMES];
  int fi = 0; bool dirty = true;
  bool canCapture = false; VkBuffer capBuf = 0; VkDeviceMemory capMem = 0; u8* capMap = 0; VkDeviceSize capSize = 0;   // --shots
};
static Renderer R;
#include "video.h"
// --shots (build.bat test mode): the next frame is copied out of the swapchain into shotPath (PNG)
static bool shotWant = false;
static std::string shotPath;
static std::vector<u8> shotRgb; static int shotW = 0, shotH = 0;   // the last frame taken

// Grass mip chains. Colour is averaged weighted by alpha (no dark fringes); alpha is rescaled per mip so the blade
// keeps the same coverage at the 0.5 threshold (otherwise distant blades thin away to nothing).
static void grassMips(std::vector<std::vector<u8>>& alb, std::vector<std::vector<u8>>& nrm) {
  const int W0 = GRASS_W, H0 = GRASS_H, NL = GRASS_LAYERS;
  alb.push_back(std::vector<u8>(GRASS_ALBEDO, GRASS_ALBEDO + sizeof GRASS_ALBEDO));
  nrm.push_back(std::vector<u8>(GRASS_NRM, GRASS_NRM + sizeof GRASS_NRM));
  float cov0[8] = {};
  for (int l = 0; l < NL; l++) {
    int c = 0;
    for (int i = 0; i < W0 * H0; i++) if (GRASS_ALBEDO[(l * W0 * H0 + i) * 4 + 3] > 127) c++;
    cov0[l] = c / (float)(W0 * H0);
  }
  int w = W0, h = H0;
  while (w > 1 || h > 1) {
    int nw = tmax(1, w / 2), nh = tmax(1, h / 2);
    const std::vector<u8>& pa = alb.back();
    const std::vector<u8>& pn = nrm.back();
    std::vector<u8> na(nw * nh * NL * 4), nn(nw * nh * NL * 4);
    std::vector<float> fa(nw * nh);
    for (int l = 0; l < NL; l++) {
      for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) {
        float r = 0, g = 0, b = 0, a = 0, wsum = 0, n0 = 0, n1 = 0, n2 = 0, n3 = 0; int cnt = 0;
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
          int sx = tmin(x * 2 + dx, w - 1), sy = tmin(y * 2 + dy, h - 1);
          const u8* s = &pa[((l * h + sy) * w + sx) * 4];
          const u8* q = &pn[((l * h + sy) * w + sx) * 4];
          float wa = s[3] / 255.f + 0.004f;
          r += s[0] * wa; g += s[1] * wa; b += s[2] * wa; wsum += wa; a += s[3] / 255.f;
          n0 += q[0]; n1 += q[1]; n2 += q[2]; n3 += q[3]; cnt++;
        }
        u8* d = &na[((l * nh + y) * nw + x) * 4];
        d[0] = (u8)(r / wsum + 0.5f); d[1] = (u8)(g / wsum + 0.5f); d[2] = (u8)(b / wsum + 0.5f);
        fa[y * nw + x] = a / cnt;
        u8* e = &nn[((l * nh + y) * nw + x) * 4];
        e[0] = (u8)(n0 / cnt + 0.5f); e[1] = (u8)(n1 / cnt + 0.5f); e[2] = (u8)(n2 / cnt + 0.5f); e[3] = (u8)(n3 / cnt + 0.5f);
      }
      float lo = 0.5f, hi = 8.f;
      for (int it = 0; it < 16; it++) {
        float s = (lo + hi) * 0.5f; int c = 0;
        for (float v : fa) if (v * s > 0.5f) c++;
        if (c / (float)fa.size() < cov0[l]) lo = s; else hi = s;
      }
      float s = (lo + hi) * 0.5f;
      for (int i = 0; i < nw * nh; i++) na[(l * nh * nw + i) * 4 + 3] = (u8)(clampf(fa[i] * s, 0.f, 1.f) * 255.f + 0.5f);
    }
    alb.push_back(na); nrm.push_back(nn);
    w = nw; h = nh;
  }
}

static void destroySwapViews() {
  rgForgetFramebuffers();
  for (u32 i = 0; i < R.nimg; i++) { vkDestroyImageView(V.dev, R.views[i], 0); vkDestroySemaphore(V.dev, R.done[i], 0); }
  R.nimg = 0;
}

static bool createSwapchain() {
  vkDeviceWaitIdle(V.dev);
  VkSurfaceCapabilitiesKHR caps;
  VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &caps));
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(hwnd, &rc); e.width = rc.right; e.height = rc.bottom; }
  if (e.width == 0 || e.height == 0) return false;
  // Latency: with vsync, two images (one on screen, one being drawn) so no finished frame ever waits in a queue
  // behind another; without vsync, immediate (the newest frame goes straight out), mailbox if that's missing.
  VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
  if (CV(vsync) < 0.5f) pm = R.pmImmediate ? VK_PRESENT_MODE_IMMEDIATE_KHR : R.pmMailbox ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR;
  u32 n = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, caps.minImageCount);
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  if (n > (u32)MAXIMG) n = MAXIMG;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca))
    for (u32 b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = R.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
  ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  R.canCapture = (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0;   // the --shots test mode copies frames out
  if (R.canCapture) ci.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca;
  ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(V.dev, &ci, 0, &ns));
  destroySwapViews();
  if (R.sc) vkDestroySwapchainKHR(V.dev, R.sc, 0);
  R.sc = ns; R.ext = e;
  u32 cnt = 0;
  vkGetSwapchainImagesKHR(V.dev, R.sc, &cnt, 0);
  if (cnt > (u32)MAXIMG) fatal("too many swapchain images");
  vkGetSwapchainImagesKHR(V.dev, R.sc, &cnt, R.imgs);
  R.nimg = cnt;
  for (u32 i = 0; i < cnt; i++) {
    R.views[i] = makeView(R.imgs[i], R.fmt, VK_IMAGE_VIEW_TYPE_2D, 1, 1);
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(V.dev, &si, 0, &R.done[i]));
  }
  R.dirty = false;
  return true;
}

static void rendererInit(HINSTANCE hi) {
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[2] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "touch grass"; app.apiVersion = VK_API_VERSION_1_0;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
  if (vkCreateInstance(&ici, 0, &V.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOADI(f) f = (PFN_##f)vkGetInstanceProcAddr(V.inst, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_INST(VKLOADI)
  VkWin32SurfaceCreateInfoKHR sci = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
  sci.hinstance = hi; sci.hwnd = hwnd;
  VKC(vkCreateWin32SurfaceKHR(V.inst, &sci, 0, &V.surf));

  u32 n = 0; vkEnumeratePhysicalDevices(V.inst, &n, 0);
  std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(V.inst, &n, pds.data());
  int bestScore = -1;
  for (auto pd : pds) {
    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
    u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
    for (u32 i = 0; i < qn; i++) {
      VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pres);
      if ((qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) {
        int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
        if (s > bestScore) { bestScore = s; V.pd = pd; V.qf = i; }
        break;
      }
    }
  }
  if (bestScore < 0) fatal("No Vulkan GPU that can draw to a window was found.");
  vkGetPhysicalDeviceMemoryProperties(V.pd, &V.mp);
  vkGetPhysicalDeviceProperties(V.pd, &V.props);
  const VkPhysicalDeviceLimits& lim = V.props.limits;
  VkPhysicalDeviceFeatures feat; vkGetPhysicalDeviceFeatures(V.pd, &feat);
  // MSAA count the scene can use: colour + depth attachments, and the depth must be readable by the resolve pass
  VkSampleCountFlags sc = lim.framebufferColorSampleCounts & lim.framebufferDepthSampleCounts & lim.sampledImageDepthSampleCounts;
  V.msaaOk = sc;
  V.msaa = videoMsaaWanted();
  if (V.msaa == VK_SAMPLE_COUNT_1_BIT) fatal("This GPU has no multisampling, which the grass needs.");
  if (!formatHas(DEPTH_FMT, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT))
    fatal("This GPU can't sample a 32-bit float depth buffer.");
  V.aniso = feat.samplerAnisotropy != 0; V.maxAniso = tmin(8.f, lim.maxSamplerAnisotropy);

  float prio = 1;
  VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qci.queueFamilyIndex = V.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
  const char* dext[1] = {"VK_KHR_swapchain"};
  VkPhysicalDeviceFeatures en = {};
  en.samplerAnisotropy = V.aniso ? VK_TRUE : VK_FALSE;
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
  dci.pEnabledFeatures = &en;
  VKC(vkCreateDevice(V.pd, &dci, 0, &V.dev));
#define VKLOADD(f) f = (PFN_##f)vkGetDeviceProcAddr(V.dev, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_DEV(VKLOADD)
  vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);

  u32 fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &fn, 0);
  std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &fn, fs.data());
  R.fmt = VK_FORMAT_UNDEFINED;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) { R.fmt = f.format; break; }
  if (R.fmt == VK_FORMAT_UNDEFINED) fatal("This GPU can't present an sRGB swapchain.");
  u32 pmn = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &pmn, 0);
  std::vector<VkPresentModeKHR> pms(pmn); vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &pmn, pms.data());
  for (auto m : pms) { if (m == VK_PRESENT_MODE_MAILBOX_KHR) R.pmMailbox = true; if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) R.pmImmediate = true; }
  {
    u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(V.pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(V.pd, &qn, qp.data());
    V.timestamps = qp[V.qf].timestampValidBits > 0 && lim.timestampPeriod > 0;
    V.tsPeriod = lim.timestampPeriod;
  }
  VkCommandPoolCreateInfo cpi = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = V.qf;
  VKC(vkCreateCommandPool(V.dev, &cpi, 0, &V.pool));

  // Layouts. Set 0 (every pass): UBO, grass albedo, grass normal/roughness, font, sky transmittance / sky view /
  // sky light tables. Push constants up to 64 bytes.
  // sky light tables, cloud noise (3D), cloud shadow map, IBL (2D array), sun shadow map (compare + raw), scene
  // history, screen-space GI (shadows.h). Push constants up to 64 bytes.
  const u32 NSET0 = 14;
  VkDescriptorSetLayoutBinding lb[NSET0];
  for (u32 i = 0; i < NSET0; i++) lb[i] = {i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  lb[0] = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = NSET0; dli.pBindings = lb;
  VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &R.dsl));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &R.pl));
  // Set 1 (fullscreen passes): chain image, depth, velocity, HDR scene (see post_common.glsl)
  VkDescriptorSetLayoutBinding pb[4];
  for (int i = 0; i < 4; i++) pb[i] = {(u32)i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  dli.bindingCount = 4; dli.pBindings = pb;
  VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &R.dslPost));
  VkDescriptorSetLayout two[2] = {R.dsl, R.dslPost};
  pli.setLayoutCount = 2; pli.pSetLayouts = two;
  VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &R.plPost));

  // Pipelines, against render passes shaped like the graph's (rgCompatPass).
  buildScenePipes();
  RGShape postS; postS.colors = {HDR_FMT};
  RGShape depthS; depthS.colors = {LDEPTH_FMT};
  RGShape finalS; finalS.colors = {R.fmt};
  RGShape velS; velS.colors = {VEL_FMT};
  RGShape statS; statS.colors = {VK_FORMAT_R32G32B32A32_SFLOAT};
  VkRenderPass rpPost = rgCompatPass(postS), rpDepth = rgCompatPass(depthS), rpFinal = rgCompatPass(finalS);
  VkRenderPass rpVel = rgCompatPass(velS);
  auto postOpt = [&](VkRenderPass rp) { PipeOpt o; o.rp = rp; o.layout = R.plPost; return o; };
  // stage 5 depth resolve, stages 6-11, stage 12, buffer view, UI
  R.pDepthResolve = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_depth_resolve_frag, sizeof spv_depth_resolve_frag, postOpt(rpDepth));
  for (auto& fx : POST_FX) fx.pipe = makePipeline(spv_post_vert, sizeof spv_post_vert, fx.spv, fx.bytes, postOpt(rpPost));
  R.pLensDepth = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_lens_depth_frag, sizeof spv_lens_depth_frag, postOpt(rpDepth));
  R.pLensVel = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_lens_velocity_frag, sizeof spv_lens_velocity_frag, postOpt(rpVel));
  R.pSensorRaw = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_sensor_frag, sizeof spv_sensor_frag, postOpt(rpDepth));   // Bayer mosaic into R32F
  R.pDemosaic = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_demosaic_frag, sizeof spv_demosaic_frag, postOpt(rpPost));
  R.pSensorView = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_sensor_view_frag, sizeof spv_sensor_view_frag, postOpt(rpPost));
  R.pStats = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_camera_stats_frag, sizeof spv_camera_stats_frag, postOpt(rgCompatPass(statS)));
  R.pDofCoc = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_dof_coc_frag, sizeof spv_dof_coc_frag, postOpt(rpPost));
  R.pDofBlur = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_dof_blur_frag, sizeof spv_dof_blur_frag, postOpt(rpPost));
  R.pShutter = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_shutter_frag, sizeof spv_shutter_frag, postOpt(rpPost));
  VkRenderPass rp32 = rgCompatPass(statS);   // RGBA32F: the codec's transform coefficients
  auto fsPipe = [&](const u32* spv, size_t bytes, VkRenderPass rp) { return makePipeline(spv_post_vert, sizeof spv_post_vert, spv, bytes, postOpt(rp)); };
  R.pBloomPre = fsPipe(spv_bloom_prefilter_frag, sizeof spv_bloom_prefilter_frag, rpPost);
  R.pBloomDown = fsPipe(spv_bloom_down_frag, sizeof spv_bloom_down_frag, rpPost);
  R.pBloomUp = fsPipe(spv_bloom_up_frag, sizeof spv_bloom_up_frag, rpPost);
  R.pSharpen = fsPipe(spv_sharpen_frag, sizeof spv_sharpen_frag, rpPost);
  R.pCodecEnc = fsPipe(spv_codec_encode_frag, sizeof spv_codec_encode_frag, rp32);
  R.pDctR = fsPipe(spv_codec_dct_rows_frag, sizeof spv_codec_dct_rows_frag, rp32);
  R.pDctC = fsPipe(spv_codec_dct_cols_frag, sizeof spv_codec_dct_cols_frag, rp32);
  R.pIdctC = fsPipe(spv_codec_idct_cols_frag, sizeof spv_codec_idct_cols_frag, rp32);
  R.pIdctR = fsPipe(spv_codec_idct_rows_frag, sizeof spv_codec_idct_rows_frag, rp32);
  R.pCodecDec = fsPipe(spv_codec_decode_frag, sizeof spv_codec_decode_frag, rpPost);
  R.pCodecView = fsPipe(spv_codec_view_frag, sizeof spv_codec_view_frag, rpPost);
  R.pCopy = fsPipe(spv_copy_frag, sizeof spv_copy_frag, rpPost);
  R.pLensSim = fsPipe(spv_lens_sim_frag, sizeof spv_lens_sim_frag, rpPost);
  R.pLensDirt = fsPipe(spv_lens_dirt_frag, sizeof spv_lens_dirt_frag, rpPost);
  R.pVolShafts = fsPipe(spv_vol_shafts_frag, sizeof spv_vol_shafts_frag, rpPost);
  R.pVol = fsPipe(spv_volumetrics_frag, sizeof spv_volumetrics_frag, rpPost);
  R.pSkyTrans = fsPipe(spv_sky_transmittance_frag, sizeof spv_sky_transmittance_frag, rpPost);
  R.pSkyMs = fsPipe(spv_sky_multiscatter_frag, sizeof spv_sky_multiscatter_frag, rpPost);
  R.pSkyView = fsPipe(spv_sky_view_frag, sizeof spv_sky_view_frag, rpPost);
  R.pSkyAmb = fsPipe(spv_sky_ambient_frag, sizeof spv_sky_ambient_frag, rpPost);
  R.pCloudShadow = fsPipe(spv_cloud_shadow_frag, sizeof spv_cloud_shadow_frag, rpPost);
  R.pClouds = fsPipe(spv_clouds_frag, sizeof spv_clouds_frag, rpPost);
  R.pCloudResolve = fsPipe(spv_cloud_resolve_frag, sizeof spv_cloud_resolve_frag, rpPost);
  R.pIblCapture = fsPipe(spv_ibl_capture_frag, sizeof spv_ibl_capture_frag, rpPost);
  R.pIblFilter = fsPipe(spv_ibl_filter_frag, sizeof spv_ibl_filter_frag, rpPost);
  R.pGrade = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_grade_frag, sizeof spv_grade_frag, postOpt(rpFinal));
  R.pBufView = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_bufview_frag, sizeof spv_bufview_frag, postOpt(rpFinal));
  PipeOpt uo; uo.uiVerts = true; uo.blend = true; uo.rp = rpFinal; uo.layout = R.pl;
  R.pUI = makePipeline(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, uo);
  {  // shadows.h: the sun shadow map (depth only), the glass (over the resolved scene), history, GI, fog march
    RGShape shS; shS.depth = DEPTH_FMT;
    PipeOpt so; so.depthTest = true; so.depthWrite = true; so.rp = rgCompatPass(shS); so.layout = R.pl; so.colors = 0;
    R.pShadowPill = makePipeline(spv_pill_vert, sizeof spv_pill_vert, spv_shadow_depth_frag, sizeof spv_shadow_depth_frag, so);
    so.strip = true;
    R.pShadowGrass = makePipeline(spv_grass_vert, sizeof spv_grass_vert, spv_grass_shadow_frag, sizeof spv_grass_shadow_frag, so);
    PipeOpt go = postOpt(rpPost); go.blend = true;
    R.pGlass = makePipeline(spv_pill_vert, sizeof spv_pill_vert, spv_glass_frag, sizeof spv_glass_frag, go);
    R.pSceneHist = fsPipe(spv_scene_hist_frag, sizeof spv_scene_hist_frag, rpPost);
    R.pGi = fsPipe(spv_gi_frag, sizeof spv_gi_frag, rpPost);
    R.pVolLight = fsPipe(spv_vol_light_frag, sizeof spv_vol_light_frag, rpPost);
  }
  R.pLook = fsPipe(spv_look_frag, sizeof spv_look_frag, rpPost);
  R.pStreak = fsPipe(spv_streak_frag, sizeof spv_streak_frag, rpPost);
  R.pStreakApply = fsPipe(spv_streak_apply_frag, sizeof spv_streak_apply_frag, rpPost);
  R.pTaa = fsPipe(spv_taa_frag, sizeof spv_taa_frag, rpPost);
  R.pTaaSharpen = fsPipe(spv_taa_sharpen_frag, sizeof spv_taa_sharpen_frag, rpPost);
  R.pFxaa = fsPipe(spv_fxaa_frag, sizeof spv_fxaa_frag, rpPost);

  // Textures
  std::vector<std::vector<u8>> la, ln;
  grassMips(la, ln);
  uploadTex(R.grassAlb, VK_FORMAT_R8G8B8A8_SRGB, GRASS_W, GRASS_H, GRASS_LAYERS, la);
  uploadTex(R.grassNrm, VK_FORMAT_R8G8B8A8_UNORM, GRASS_W, GRASS_H, GRASS_LAYERS, ln);
  std::vector<std::vector<u8>> lf(1, std::vector<u8>(fontAtlas, fontAtlas + sizeof fontAtlas));
  uploadTex(R.font, VK_FORMAT_R8_UNORM, FA_W, FA_H, 1, lf);
  std::vector<std::vector<u8>> ld(1, std::vector<u8>(4, 0));
  uploadTex(R.dummy, VK_FORMAT_R8G8B8A8_UNORM, 1, 1, 1, ld);   // bound where a pass doesn't read a buffer
  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  smi.maxLod = 16; smi.anisotropyEnable = V.aniso ? VK_TRUE : VK_FALSE; smi.maxAnisotropy = V.aniso ? V.maxAniso : 1.f;
  VKC(vkCreateSampler(V.dev, &smi, 0, &R.sLin));
  smi.magFilter = smi.minFilter = VK_FILTER_NEAREST; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; smi.anisotropyEnable = VK_FALSE; smi.maxAnisotropy = 1;
  smi.maxLod = 0;
  VKC(vkCreateSampler(V.dev, &smi, 0, &R.sNear));
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR;
  VKC(vkCreateSampler(V.dev, &smi, 0, &R.sPost));

  // the sky's tables: fixed sizes, made once (the graph writes them; set 0 samples them)
  auto skyImg = [](Tex& t, u32 w, u32 h) {
    makeImage(HDR_FMT, w, h, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &t.img, &t.mem);
    t.view = makeView(t.img, HDR_FMT, VK_IMAGE_VIEW_TYPE_2D, 1, 1);
  };
  skyImg(R.skyTrans, SKY_TRANS_W, SKY_TRANS_H); skyImg(R.skyMs, SKY_MS_W, SKY_MS_W);
  skyImg(R.skyView, SKY_VIEW_W, SKY_VIEW_H); skyImg(R.skyAmb, 2, 1);
  skyImg(R.cloudShadowT, CLOUD_SHADOW, CLOUD_SHADOW);
  {  // the IBL capture: one 2D array, a view per layer to render into, an array view to sample
    makeImage(HDR_FMT, IBL_W, IBL_H, 1, IBL_LAYERS, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
              &R.iblImg, &R.iblMem);
    for (u32 i = 0; i < IBL_LAYERS; i++) R.iblLayer[i] = makeLayerView(R.iblImg, HDR_FMT, i, 1, false);
    R.iblArray = makeLayerView(R.iblImg, HDR_FMT, 0, IBL_LAYERS, true);
  }
  {  // cloud noise: generated once (src/clouds.h)
    std::vector<u8> n = cloudNoise();
    uploadTex3D(R.cloudNoiseT, VK_FORMAT_R8G8B8A8_UNORM, CLOUD_NOISE, CLOUD_NOISE, CLOUD_NOISE, n);
  }
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  VKC(vkCreateSampler(V.dev, &smi, 0, &R.sRepeat));
  smi.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;   // equirect: wraps around, not over the poles
  VKC(vkCreateSampler(V.dev, &smi, 0, &R.sIbl));
  {  // the sun shadow map's comparison sampler: lit where the reference depth >= the map's (reverse, like the scene)
    VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(V.pd, DEPTH_FMT, &fp);
    bool lin = (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0;
    VkSamplerCreateInfo sc = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sc.magFilter = sc.minFilter = lin ? VK_FILTER_LINEAR : VK_FILTER_NEAREST; sc.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sc.addressModeU = sc.addressModeV = sc.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sc.compareEnable = VK_TRUE; sc.compareOp = VK_COMPARE_OP_GREATER_OR_EQUAL; sc.maxLod = 0;
    VKC(vkCreateSampler(V.dev, &sc, 0, &R.sShadow));
  }
  VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, NFRAMES}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, NFRAMES * (NSET0 - 1)}};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = NFRAMES; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps;
  VKC(vkCreateDescriptorPool(V.dev, &dpi, 0, &R.dpool));
  for (auto& f : R.fr) {
    VkDescriptorPoolSize pps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 128 * 4};   // up to 128 fullscreen passes a frame
    VkDescriptorPoolCreateInfo ppi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    ppi.maxSets = 128; ppi.poolSizeCount = 1; ppi.pPoolSizes = &pps;
    VKC(vkCreateDescriptorPool(V.dev, &ppi, 0, &f.postPool));
    if (V.timestamps) {
      VkQueryPoolCreateInfo qi = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
      qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = MAXTS;
      VKC(vkCreateQueryPool(V.dev, &qi, 0, &f.qp));
    }
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = V.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    VKC(vkAllocateCommandBuffers(V.dev, &cai, &f.cb));
    VkFenceCreateInfo fci = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VKC(vkCreateFence(V.dev, &fci, 0, &f.fence));
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(V.dev, &si, 0, &f.acq));
    VkMemoryPropertyFlags hv = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    makeBuffer(sizeof(UBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, hv, &f.ubo, &f.uboMem);
    makeBuffer(sizeof(UIV) * MAXUIV, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, hv, &f.vb, &f.vbMem);
    VKC(vkMapMemory(V.dev, f.uboMem, 0, VK_WHOLE_SIZE, 0, (void**)&f.uboMap));
    VKC(vkMapMemory(V.dev, f.vbMem, 0, VK_WHOLE_SIZE, 0, (void**)&f.vbMap));
    makeBuffer(CAM_STATS_W * CAM_STATS_H * 16, VK_BUFFER_USAGE_TRANSFER_DST_BIT, hv, &f.stats, &f.statsMem);
    VKC(vkMapMemory(V.dev, f.statsMem, 0, VK_WHOLE_SIZE, 0, (void**)&f.statsMap));
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = R.dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
    VKC(vkAllocateDescriptorSets(V.dev, &dai, &f.ds));
    VkDescriptorBufferInfo dbi = {f.ubo, 0, sizeof(UBO)};
    VkImageLayout ro = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkDescriptorImageInfo di[NSET0 - 1] = {{R.sLin, R.grassAlb.view, ro}, {R.sLin, R.grassNrm.view, ro}, {R.sNear, R.font.view, ro},
                                   {R.sPost, R.skyTrans.view, ro}, {R.sPost, R.skyView.view, ro}, {R.sPost, R.skyAmb.view, ro},
                                   {R.sRepeat, R.cloudNoiseT.view, ro}, {R.sPost, R.cloudShadowT.view, ro}, {R.sIbl, R.iblArray, ro},
                                   {R.sPost, R.dummy.view, ro}, {R.sNear, R.dummy.view, ro}, {R.sPost, R.dummy.view, ro}, {R.sPost, R.dummy.view, ro}};
    VkWriteDescriptorSet wd[NSET0] = {};
    for (u32 i = 0; i < NSET0; i++) { wd[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wd[i].dstSet = f.ds; wd[i].dstBinding = i; wd[i].descriptorCount = 1; }
    wd[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd[0].pBufferInfo = &dbi;
    for (u32 i = 1; i < NSET0; i++) { wd[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[i].pImageInfo = &di[i - 1]; }
    vkUpdateDescriptorSets(V.dev, NSET0, wd, 0, 0);
  }
}

// An image that lives across frames (outside the graph's pool), imported into the graph each frame.
static void makePersistent(Tex& t, VkFormat fmt, u32 w, u32 h) {
  vkDeviceWaitIdle(V.dev);
  rgForgetFramebuffers();
  if (t.img) { vkDestroyImageView(V.dev, t.view, 0); vkDestroyImage(V.dev, t.img, 0); vkFreeMemory(V.dev, t.mem, 0); }
  makeImage(fmt, w, h, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &t.img, &t.mem);
  t.view = makeView(t.img, fmt, VK_IMAGE_VIEW_TYPE_2D, 1, 1);
}

// Point a set 0 image binding somewhere else, in every frame's set (or one frame's: its fence has signalled).
static void set0Image(u32 binding, VkSampler s, VkImageView v, int frame = -1) {
  for (int i = 0; i < NFRAMES; i++) {
    if (frame >= 0 && i != frame) continue;
    VkDescriptorImageInfo di = {s, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = R.fr[i].ds; w.dstBinding = binding; w.descriptorCount = 1;
    w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &di;
    vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0);
  }
}
// shadows.h's persistent images, (re)made when their size changes. Each is cleared by the graph before first use.
static void makeShadowMap(int res) {
  vkDeviceWaitIdle(V.dev);
  rgForgetFramebuffers();
  if (SH.img) { vkDestroyImageView(V.dev, SH.view, 0); vkDestroyImage(V.dev, SH.img, 0); vkFreeMemory(V.dev, SH.mem, 0); }
  makeImage(DEPTH_FMT, res, res, 1, 1, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, &SH.img, &SH.mem);
  SH.view = makeView(SH.img, DEPTH_FMT, VK_IMAGE_VIEW_TYPE_2D, 1, 1);
  SH.res = res; SH.needClear = true;
  set0Image(10, R.sShadow, SH.view);
  set0Image(11, R.sNear, SH.view);
}
static void makeHistory(u32 w, u32 h) {
  makePersistent(SH.hist, HDR_FMT, w, h);
  for (auto& t : SH.gi) makePersistent(t, HDR_FMT, w, h);
  SH.histW = w; SH.histH = h; SH.histOk = false; SH.giOk = false; SH.histClear = true;
  set0Image(12, R.sPost, SH.hist.view);
  set0Image(13, R.sPost, R.dummy.view);
}

// Set 1 for a fullscreen pass: graph textures (or -1 for "not read", which binds a dummy).
static VkDescriptorSet fullscreenSet(Renderer::Frame& f, int color, int depth, int vel, int hdr) {
  VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dai.descriptorPool = f.postPool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dslPost;
  VkDescriptorSet s;
  VKC(vkAllocateDescriptorSets(V.dev, &dai, &s));
  int t[4] = {color, depth, vel, hdr};
  VkDescriptorImageInfo di[4];
  VkWriteDescriptorSet wd[4] = {};
  for (int i = 0; i < 4; i++) {
    // depth and 32-bit float data (codec coefficients): never filtered (RGBA32F needn't support linear filtering)
    bool exact = t[i] >= 0 && (isDepthFormat(RG.tex[t[i]].fmt) || RG.tex[t[i]].fmt == LDEPTH_FMT || RG.tex[t[i]].fmt == VK_FORMAT_R32G32B32A32_SFLOAT);
    bool eq = t[i] >= 0 && RG.tex[t[i]].name.compare(0, 4, "ibl ") == 0;   // equirect maps wrap around in azimuth
    di[i] = {exact ? R.sNear : eq ? R.sIbl : R.sPost, t[i] >= 0 ? rgView(t[i]) : R.dummy.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    wd[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wd[i].dstSet = s; wd[i].dstBinding = i; wd[i].descriptorCount = 1;
    wd[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[i].pImageInfo = &di[i];
  }
  vkUpdateDescriptorSets(V.dev, 4, wd, 0, 0);
  return s;
}

// ---------------------------------------------------------------------------------------------------------------
// Frame
static int fpsShown = 0;
static double bladesShown = 0, hintUntil = 0;
static double timeSec = 0;

struct TileDraw { float x0, z0, idx, count, segs, dist; };
static u32 frameNo = 0;
// last frame's camera and pills, for the velocity buffer
static float prevVP[16];
static double prevTime = 0;
static bool havePrev = false;
static float prevPill[MAXP][4];
static bool prevPillOk[MAXP];
#include "look.h"

// One line per pipeline stage: number, name, what it does now, on/off, GPU time.
static bool stageOn(int i) {   // i = 0..11
  if (i >= 5 && i <= 10) return cv[POST_FX[i - 5].cvar] > 0.5f;
  return true;
}
static bool stageInfo(int i, char* t, size_t n) {   // returns on/off, writes the GPU time (or "") into t
  t[0] = 0;
  int st = i + 1;
  bool on = stageOn(i);
  if (st >= 2 && st <= 4) snprintf(t, n, "(scene)");
  else if (on && gpuTimed && stageRan[st]) snprintf(t, n, "%.2f MS", stageMs[st]);
  else if (on && st == 5) snprintf(t, n, "(resolve)");
  return on;
}
static void pipelineLine(int i, char* b, size_t n) {
  char t[32];
  bool on = stageInfo(i, t, sizeof t);
  snprintf(b, n, "%2d %-34s %-4s %-9s %s", i + 1, STAGE_NAME[i], on ? "ON" : "OFF", t, STAGE_NOTE[i]);
}
static void printPipeline() {
  conPrint("the pipeline, in render order (stages 1-4 share the scene pass, times in GPU ms):");
  for (int i = 0; i < 12; i++) { char b[160]; pipelineLine(i, b, sizeof b); conPrint("%s", b); }
  conPrint("switch stages 6-11 with stage_lens, stage_optics, stage_sensor, stage_exposure, stage_dip, stage_codec");
  conPrint("type graph to see the render graph's passes and textures");
}
static void printGraph() {
  rgDescribe(conPrint);
  if (gpuTimed) {
    std::string s = "  GPU ms:";
    for (auto& pm : passMs) { char b[64]; snprintf(b, sizeof b, "  %s %.2f", pm.first.c_str(), pm.second); s += b; }
    conPrint("%s", s.c_str());
  }
}

static double passTime(const char* name) {
  for (auto& pm : passMs) if (pm.first == name) return pm.second;
  return -1;
}
// The lens readout: what the settings work out to, and what it costs.
static void lensLines(std::vector<std::string>& out) {
  char b[160];
  const LensState& L = gLens;
  if (!L.on) { out.push_back("LENS OFF (stage_lens 0): plain rectilinear render"); return; }
  float sw = CV(lens_sensor);
  snprintf(b, sizeof b, "LENS %s: %s, %.1f MM ON A %.1f MM SENSOR (%.0f MM FULL-FRAME EQUIV), F/%.1f",
           lensProfileName(), LENS_PROJ_NAME[L.proj], L.f * sw * 0.5f, sw, L.f * 18.f, CV(lens_fstop));
  out.push_back(b);
  snprintf(b, sizeof b, "FOV %.1f DEG OUT, SCENE RENDERED AT %.1f DEG, %ux%u (RENDER_SCALE %.2f)", L.outHFov, L.renderHFov,
           (u32)(R.ext.width * CV(render_scale)), (u32)(R.ext.height * CV(render_scale)), CV(render_scale));
  out.push_back(b);
  snprintf(b, sizeof b, "K1 %.3f K2 %.3f  CA %.1f PERMILLE  VIGNETTE %.2f + %.2f OPTICAL  SOFTNESS %.1f PX  %d TAPS",
           L.k1, L.k2, CV(lens_ca), L.vigNat, L.vigOpt, L.soft, (int)L.taps);
  out.push_back(b);
  double ms = passTime("lens"), md = passTime("lens depth"), mv = passTime("lens velocity");
  if (ms >= 0) {
    snprintf(b, sizeof b, "GPU: LENS %.3f MS%s", ms, (md >= 0 || mv >= 0) ? "  (+ WARPED DEPTH/VELOCITY)" : "");
    out.push_back(b);
  }
}
static void printLens() {
  conPrint("lens profiles (lens_profile N):");
  for (int i = 0; i < NLENS; i++) {
    const LensProfile& p = LENS_PROFILES[i];
    conPrint("  %d %-15s %-20s %s", i, p.name, LENS_PROJ_NAME[p.proj], p.focal > 0 ? "" : "(focal follows fov)");
  }
  conPrint("  %d custom (any lens_* edit)", NLENS);
  std::vector<std::string> l;
  lensLines(l);
  for (auto& s : l) conPrint("%s", s.c_str());
  conPrint("debug: lens_debug 1 grid, 2 vignetting, 3 CA, 4 split; show_buffer 1/2 shows the lens-warped depth/velocity");
}

// The sensor readout: what the settings work out to physically, and what it costs.
static void sensorLines(std::vector<std::string>& out) {
  char b[200];
  const SensorState& S = gSensor;
  if (!S.on) { out.push_back("SENSOR OFF (stage_sensor 0): no photosites, no noise"); return; }
  snprintf(b, sizeof b, "SENSOR %s: ISO %d (BASE %d, GAIN X%.2f), %s, %ux%u PHOTOSITES", sensorProfileName(), (int)(S.isoGain * CV(sensor_base_iso) + 0.5f),
           (int)CV(sensor_base_iso), S.isoGain, S.cfa ? "BAYER RGGB" : "RGB PER SITE",
           (u32)(R.ext.width * S.res), (u32)(R.ext.height * S.res));
  out.push_back(b);
  snprintf(b, sizeof b, "FULL WELL %.0f E-, CLIPS AT %.0f E-, %.1f E- PER SCENE UNIT (GREEN), %d-BIT ADC, DYNAMIC RANGE %.1f STOPS",
           CV(sensor_fwc), S.clipE, S.K * SENSOR_QE[1], (int)CV(sensor_bits), S.drStops);
  out.push_back(b);
  snprintf(b, sizeof b, "READ NOISE %.2f E- (%.2f UPSTREAM + %.2f ADC), MID GREY: %.0f E-, SNR %.1f (%.1f DB)", S.readSigma,
           CV(sensor_read_noise), CV(sensor_adc_noise) / S.isoGain, S.eGrey, S.snrGrey, 20.f * log10f(tmax(S.snrGrey, 1e-4f)));
  out.push_back(b);
  snprintf(b, sizeof b, "1/%d S AT %.0f C: DARK %.3f E-, HOT PIXELS ~%.0f AT ~%.0f E- EACH%s", (int)(1.f / S.shutter + 0.5f), CV(sensor_temp),
           S.darkE, S.hotFrac * R.ext.width * R.ext.height * S.res * S.res, S.hotE, S.freeze > 0.5f ? "  (TEMPORAL NOISE FROZEN)" : "");
  out.push_back(b);
  double ms = passTime("sensor"), md = passTime("demosaic");
  if (ms >= 0) {
    snprintf(b, sizeof b, "GPU: SENSOR %.3f MS%s", ms + tmax(md, 0.0), md >= 0 ? " (PHOTOSITES + DEMOSAIC)" : "");
    out.push_back(b);
  }
}
static void printSensor() {
  conPrint("sensor profiles (sensor_profile N; also sets lens_sensor, the sensor width):");
  for (int i = 0; i < NSENSOR; i++) {
    const SensorProfile& p = SENSOR_PROFILES[i];
    conPrint("  %d %-13s %6.0f e- full well, %.1f + %.1f e- read noise, %d bit, %.1f mm wide", i, p.name, p.fwc, p.read, p.adc, (int)p.bits, p.width);
  }
  conPrint("  %d custom (any sensor_* edit)", NSENSOR);
  std::vector<std::string> l;
  sensorLines(l);
  for (auto& s : l) conPrint("%s", s.c_str());
  conPrint("debug: sensor_debug 1 raw mosaic, 2 noise only, 3 SNR map, 4 fixed pattern, 5 hot pixels; sensor_freeze 1");
}

static float gFrameDt = 1.f / 60.f;   // smoothed frame time, for the readouts
static float gAimUV[2] = {0.5f, 0.5f};  // where the head's aim lands in the camera's picture (crosshair)
// The camera readout: what the exposure program, white balance and focus are doing.
static const char* AE_MODE_NAME[3] = {"MANUAL", "PROGRAM", "SHUTTER PRIORITY"};
static const char* AE_METER_NAME[3] = {"MATRIX", "CENTRE-WEIGHTED", "SPOT"};
static const char* AF_MODE_NAME[4] = {"MANUAL FOCUS", "CONTRAST AF", "PHASE AF", "HYBRID AF"};
static void shutterText(float t, char* b, size_t n) {
  if (t >= 0.25f) snprintf(b, n, "%.1fS", t); else snprintf(b, n, "1/%d", (int)(1.f / t + 0.5f));
}
static void focusText(float d, char* b, size_t n) {
  if (d < 0.01f) snprintf(b, n, "INF"); else snprintf(b, n, "%.2fM", 1.f / d);
}
static void cameraLines(std::vector<std::string>& out) {
  const CameraState& C = CAM;
  char b[200], sh[16], fd[16], sd[16];
  shutterText(C.shutter, sh, sizeof sh);
  snprintf(b, sizeof b, "%s, %s METERING: %s F/%.1f ISO %d, PICTURE GAIN %+.2f EV, METER %.3f (TARGET %+.2f EV%s)%s",
           AE_MODE_NAME[tmin(2, (int)CV(ae_mode))], AE_METER_NAME[tmin(2, (int)CV(ae_meter))], sh, C.fstop,
           (int)(C.isoGain * CV(sensor_base_iso) + 0.5f), log2f(C.gain), C.meterLum, C.evTarget, C.aeTracking ? ", ADAPTING" : ", HELD",
           fabsf(C.missStops) > 0.05f ? (C.missStops > 0 ? "  OUT OF LIGHT" : "  TOO BRIGHT") : "");
  out.push_back(b);
  snprintf(b, sizeof b, "WHITE BALANCE %s %.0f K (LIGHT ESTIMATE %.0f K), TINT %+.2f", CV(awb_mode) > 0.5f ? "AUTO" : "MANUAL", C.wbK,
           C.wbEstK, C.wbTint);
  out.push_back(b);
  focusText(C.focusD, fd, sizeof fd);
  focusText(C.subjectD, sd, sizeof sd);
  snprintf(b, sizeof b, "%s %s: FOCUS %s, SUBJECT %s%s, CONTRAST %.4f, %.1f MM LENS, BLUR %.1f PX/DIOPTRE (MAX %.1f PX)",
           AF_MODE_NAME[tmin(3, (int)CV(af_mode))], CV(af_mode) > 0.5f ? AF_STATE_NAME[C.afState] : "", fd, sd,
           C.subjectOk ? "" : " (NO DETAIL)", C.contrast, C.fMm, C.pxPerD, camDofOn() ? C.cocMax : 0.f);
  out.push_back(b);
  snprintf(b, sizeof b, "SHUTTER %s: MOTION BLUR OVER %.2f FRAMES, ROLLING READOUT %.1f MS = %.2f FRAMES (%s)", sh,
           CV(shutter_blur) * C.shutter / gFrameDt, CV(sensor_readout), CV(sensor_readout) * 0.001f / gFrameDt,
           CV(sensor_readout) > 0.f ? "ROLLING" : "GLOBAL SHUTTER");
  out.push_back(b);
  double ms = passTime("camera stats"), dc = passTime("dof coc"), dbl = passTime("dof blur"), dco = passTime("dof"), sht = passTime("shutter");
  snprintf(b, sizeof b, "GPU: STATS %.3f MS, DOF %.3f MS, SHUTTER %.3f MS", tmax(ms, 0.0), tmax(dc, 0.0) + tmax(dbl, 0.0) + tmax(dco, 0.0),
           tmax(sht, 0.0));
  out.push_back(b);
}
static void weatherLines(std::vector<std::string>& out) {
  const EnvState& E = ENV;
  char b[220];
  snprintf(b, sizeof b, "AIR %.1f C, RH %.0f%%, DEW POINT %.1f C; LENS %.1f C %s; RAIN %.2f (LENS FACING %.0f%% OF THE FLUX), DUST %.2f",
           CV(env_air_temp), clampf(CV(env_humidity) + CV(env_rain) * 0.35f, 0.f, 1.f) * 100.f, E.dewPoint, E.lensT,
           E.condRate > 0.f ? "FOGGING" : "CLEAR", CV(env_rain), CV(env_rain) > 0.f ? E.spawn / tmax(CV(env_rain) * 0.6f, 1e-4f) * 100.f : 0.f, CV(env_dust));
  out.push_back(b);
  snprintf(b, sizeof b, "AIR EXTINCTION %.3f /KM (VISIBILITY ~%.1f KM), SUN %.0f%% (CLOUD), SUN ON SCREEN %.2f, DRYING %.3f /S",
           E.sigma * 1000.f, 3.912f / tmax(E.sigma, 1e-7f) / 1000.f, E.sunScale * 100.f, E.sunOn, E.evap);
  out.push_back(b);
  const float R2D = 180.f / 3.14159265f;
  float dy = RIG.yaw - gYaw;
  if (dy > 3.14159265f) dy -= 6.2831853f;
  if (dy < -3.14159265f) dy += 6.2831853f;
  snprintf(b, sizeof b, "RIG %s: %.1f/%.1f HZ, OFF THE HEAD BY YAW %+.2f PITCH %+.2f ROLL %+.2f DEG, %+.0f/%+.0f/%+.0f MM",
           rigName(), CV(rig_rot_freq), CV(rig_pos_freq), dy * R2D, (RIG.pitch - gPitch) * R2D, RIG.roll * R2D,
           RIG.off[0] * 1000.f, RIG.off[1] * 1000.f, RIG.off[2] * 1000.f);
  out.push_back(b);
  double vs = passTime("vol shafts"), vv = passTime("volumetrics"), ls = passTime("lens surface"), ld = passTime("lens glare"), dg = 0;
  for (auto& pm : passMs) if (pm.first.compare(0, 6, "bloom ") == 0) dg += pm.second;
  snprintf(b, sizeof b, "GPU: VOLUMETRICS %.3f MS, LENS SURFACE SIM %.3f MS, GLARE PYRAMID %.3f MS + COMPOSITE %.3f MS (DIRT, BLOOM, HALATION)",
           tmax(vs, 0.0) + tmax(vv, 0.0), tmax(ls, 0.0), dg, tmax(ld, 0.0));
  out.push_back(b);
}
static void printSky() {
  conPrint("sky: sky_model 1 physical (Rayleigh + Mie + ozone, multiple scattering), sky_rayleigh, sky_mie, sky_mie_g,");
  conPrint("sky_ozone, sky_ground_albedo, sky_altitude, sky_multiscatter, sky_ambient, sky_sun_disc, sky_sun_clamp; sun_pitch -10..90");
  const float* t = SKY.sunT;
  float l = t[0] * 0.2126f + t[1] * 0.7152f + t[2] * 0.0722f;
  conPrint("sun at %.1f deg: %.0f%% of its light reaches the camera, colour %.2f %.2f %.2f (~%.0f K); aerosols x%.2f (sky_mie with humidity/rain)",
           CV(sun_pitch), l * 100.f, t[0] / tmax(l, 1e-6f), t[1] / tmax(l, 1e-6f), t[2] / tmax(l, 1e-6f),
           l > 1e-4f ? kelvinOf(t) : 0.f, SKY.mieScale);
  double g = 0, gc = 0, gi = 0;
  for (auto& pm : passMs) {
    if (pm.first.compare(0, 4, "sky ") == 0) g += pm.second;
    if (pm.first.compare(0, 5, "cloud") == 0) gc += pm.second;
    if (pm.first.compare(0, 4, "ibl ") == 0) gi += pm.second;
  }
  if (CV(sky_time) >= 0.f)
    conPrint("time %02d:%02d, latitude %.1f, day %d (sky_time_speed %.0f game h per real min)", (int)CV(sky_time),
             (int)(fmodf(CV(sky_time), 1.f) * 60.f), CV(sky_latitude), (int)CV(sky_day), CV(sky_time_speed));
  conPrint("clouds %s: coverage %.0f%% (%s), base %.0f m, tops %.0f m, sun through the layer ~%.0f%%, wind %.1f m/s",
           cloudsOn() ? "on" : "off", CLD.coverage * 100.f, CV(weather_dynamic) > 0.5f ? "dynamic weather" : "fixed",
           CV(cloud_bottom), CV(cloud_top), CLD.sunVisCam * 100.f, CV(cloud_wind) * (0.5f + CV(wind_strength)));
  conPrint("GPU: sky tables %.3f ms, clouds + shadows %.3f ms, IBL %.3f ms", g, gc, gi);
  conPrint("debug: sky_debug 1 shows the tables, cloud_debug 1 clouds only / 2 cloud shadows");
}
static void printWeather() {
  conPrint("weather: env_rain, env_humidity, env_air_temp, env_dust, env_haze, wind_*; lens: lens_smudge, wipe, chill;");
  conPrint("rig_mode 0 locked, 1 handheld, 2 shoulder rig, 3 helmet cam, 4 gimbal");
  std::vector<std::string> l;
  weatherLines(l);
  for (auto& s : l) conPrint("%s", s.c_str());
  conPrint("debug: lens_dirt_debug 1 shows the lens surface");
}
static void printCamera() {
  conPrint("camera: ae_mode 0 manual / 1 program / 2 shutter priority, ae_meter 0 matrix / 1 centre / 2 spot,");
  conPrint("        awb_mode 0/1, af_mode 0 manual / 1 contrast / 2 phase / 3 hybrid, af restarts focus");
  std::vector<std::string> l;
  cameraLines(l);
  for (auto& s : l) conPrint("%s", s.c_str());
  conPrint("debug: camera_debug 1 meter + AF zones, 2 depth of field, 3 shutter timing; camera_hud 0/1");
}

// Stages 10-12 readout.
static const char* TM_NAME[4] = {"GT7 (POLYPHONY DIGITAL)", "ACES FIT", "VIDEO KNEE", "HARD CLIP"};
static void imageLines(std::vector<std::string>& out) {
  char b[220];
  double bl = 0;
  for (auto& pm : passMs) if (pm.first.compare(0, 5, "bloom") == 0) bl += pm.second;
  snprintf(b, sizeof b, "TONE CURVE %s: SCENE 1.0 = %.0f CD/M2, TARGET %.0f CD/M2; BLOOM %.3f (%d LEVELS), HALATION %.2f ABOVE %.1f",
           TM_NAME[tmin(3, (int)CV(tm_curve))], CV(tm_scene_nits), CV(tm_target_nits), CV(bloom_strength), (int)CV(bloom_levels),
           CV(halation_strength), CV(halation_threshold));
  out.push_back(b);
  snprintf(b, sizeof b, "SHARPEN %.2f AT %.1f PX, CORING %.3f, HALO %.2f   GPU: BLOOM %.3f MS, CURVE %.3f MS, SHARPEN %.3f MS",
           CV(sharpen_amount), CV(sharpen_radius), CV(sharpen_coring), CV(sharpen_halo), bl, tmax(passTime("dip"), 0.0), tmax(passTime("sharpen"), 0.0));
  out.push_back(b);
  if (CV(stage_codec) < 0.5f) { out.push_back("CODEC OFF (stage_codec 0)"); return; }
  double cm = 0;
  for (auto& pm : passMs) if (pm.first.compare(0, 5, "codec") == 0) cm += pm.second;
  snprintf(b, sizeof b, "CODEC %s: Q %d, %s, %d-BIT, GOP %d, %s FRAME %u, QUANTISER X%.2f, MOTION %.2f RAD/S, DEBLOCK %.2f   GPU %.3f MS",
           codecProfileName(), (int)CV(codec_quality), CHROMA_NAME[tmin(3, (int)CV(codec_chroma))], (int)CV(codec_bits), (int)CV(codec_gop),
           CODEC.key ? "I" : "P", CODEC.frame, CODEC.qScale, CODEC.motion, CV(codec_deblock), cm);
  out.push_back(b);
}
static void printImage() {
  conPrint("image processing: tm_curve 0 GT7 / 1 ACES / 2 video knee / 3 clip, bloom_*, halation_*, sharpen_*;");
  conPrint("codec profiles (codec_profile N):");
  for (int i = 0; i < NCODEC; i++) {
    const CodecProfile& p = CODEC_PROFILES[i];
    conPrint("  %d %-17s quality %2.0f, %s, gop %3.0f, %2.0f bit", i, p.name, p.quality, CHROMA_NAME[(int)p.chroma], p.gop, p.bits);
  }
  conPrint("  %d custom (any codec_* edit)", NCODEC);
  std::vector<std::string> l;
  imageLines(l);
  for (auto& s : l) conPrint("%s", s.c_str());
  conPrint("debug: dip_debug 1 bloom, 2 halation, 3 tone curve plot, 4 sharpening; codec_debug 1 blocks, 2 prediction error, 3 chroma");
}

static bool gShots = false;   // --shots: the pictures without the UI, just a label for the contact sheet
static std::string shotLabel;
static void buildUI(int W, int H, double now) {
  ui.clear();
  if (gShots) {
    if (!shotLabel.empty()) {
      uiK = 4;
      float w = (float)textW(shotLabel.c_str()), lh = (float)(uiLineH() * uiK);
      uiRect(0, (float)H - lh - 16, w + 24, lh + 16, rgba(0, 0, 0, 200));
      uiText(12, (float)H - lh - 6, rgba(255, 235, 150), shotLabel.c_str(), false);
      uiK = 1;
    }
    return;
  }
  uiK = 1;   // the font at its native pixel size, never scaled up
  int k = uiK;
  const float LHk = uiLineH() * (float)k;   // one line of debug text
  const float BOT = H - bindBarH();         // the bottom of the free screen, above the key binds
  float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f);
  {  // the crosshair sits where the head aims, which the camera rig may have swayed off centre
    float s = 1.f;   // render UV -> output (the lens renders wider than it shows); near the centre this is enough
    if (gLens.on && gLens.outHFov < 170.f) s = gLens.thx / tanf(gLens.outHFov * 0.5f * 3.14159265f / 180.f);
    cx = floorf(W * (0.5f + (gAimUV[0] - 0.5f) * s));
    cy = floorf(H * (0.5f + (gAimUV[1] - 0.5f) * s));
  }
  bool aimShown = !rigDetached() && !(gLens.on && gLens.proj == LP_PLANET);   // no crosshair off the head's view
  if (!con.open && aimShown) {
    u32 c = rgba(255, 255, 255, 220);
    uiRect(cx - k, cy - k, 2.f * k, 2.f * k, c);
    uiRect(cx - 8.f * k, cy - 0.5f * k, 4.f * k, (float)k, c);
    uiRect(cx + 4.f * k, cy - 0.5f * k, 4.f * k, (float)k, c);
    uiRect(cx - 0.5f * k, cy - 8.f * k, (float)k, 4.f * k, c);
    uiRect(cx - 0.5f * k, cy + 4.f * k, (float)k, 4.f * k, c);
  }
  char stats[96];
  snprintf(stats, sizeof stats, "%d FPS  %.2fM BLADES", fpsShown, bladesShown / 1e6);
  if (CV(show_fps) > 0.5f && !con.open) uiText(10.f * k, 10.f * k, rgba(255, 255, 255), stats);
  int sb = (int)(CV(show_buffer) + 0.5f);
  if (sb > 0 && !con.open) {
    static const char* BN[5] = {"", "DEPTH BUFFER", "VELOCITY BUFFER", "RAW HDR SCENE", "HDR OVEREXPOSURE (RED > 1, MAGENTA > 16)"};
    char b[96]; snprintf(b, sizeof b, "SHOW_BUFFER %d: %s", sb, BN[sb]);
    uiText(cx - textW(b) / 2, 10.f * k, rgba(255, 230, 120), b);
  }
  if (CV(lens_debug) > 0.5f && !con.open) {
    static const char* LD[5] = {"", "DISTORTION GRID (RED = IMAGE CIRCLE EDGE)", "VIGNETTING (CONTOURS EVERY 10%)",
                                "LATERAL CA (RED-BLUE SPLIT, WHITE = 4 PX)", "SPLIT: LEFT NO LENS, RIGHT LENS"};
    std::vector<std::string> l;
    l.push_back(LD[tmin(4, (int)CV(lens_debug))]);
    lensLines(l);
    float y = BOT - 30.f * k - LHk * (l.size() + 1);
    for (auto& s : l) { uiText(10.f * k, y, rgba(255, 230, 120), s.c_str()); y += LHk; }
  }
  if (CV(sensor_debug) > 0.5f && !con.open) {
    static const char* SD[6] = {"", "RAW BAYER MOSAIC", "NOISE ONLY (X SENSOR_DEBUG_GAIN, AROUND MID GREY)",
                                "SNR OF GREEN PHOTOSITES (BLACK 0 DB, RED 10, YELLOW 20, WHITE 40, BLUE LINES EVERY 10 DB)",
                                "FIXED PATTERN ONLY (PRNU, DSNU, COLUMNS, DARK)", "HOT PIXEL MAP"};
    std::vector<std::string> l;
    l.push_back(SD[tmin(5, (int)CV(sensor_debug))]);
    sensorLines(l);
    float y = 30.f * k + (CV(show_pipeline) > 0.5f ? LHk * 13 : 0.f);
    for (auto& s : l) { uiText(10.f * k, y, rgba(150, 220, 255), s.c_str()); y += LHk; }
  }
  int cd = (int)(CV(camera_debug) + 0.5f);
  auto outline = [&](float x, float y, float w, float h, u32 c) {
    uiRect(x, y, w, (float)k, c); uiRect(x, y + h - k, w, (float)k, c); uiRect(x, y, (float)k, h, c); uiRect(x + w - k, y, (float)k, h, c);
  };
  if (!con.open && (cd == 1 || (CV(af_mode) > 0.5f && CV(camera_hud) > 0.5f))) {   // the AF zone, like a viewfinder
    const CameraState& C = CAM;
    float x0 = C.zone[0] * W, y0 = C.zone[1] * H, x1 = C.zone[2] * W, y1 = C.zone[3] * H;
    u32 zc = C.afState == AF_LOCKED ? rgba(120, 255, 120, 200) : C.afState == AF_TRACK ? rgba(120, 220, 255, 200) : rgba(255, 210, 80, 200);
    if (cd == 1) {   // each AF cell's measured contrast
      float cw = (x1 - x0) / CAM_AFN, ch = (y1 - y0) / CAM_AFN, mx = 1e-6f;
      for (int i = 0; i < CAM_AFN * CAM_AFN; i++) mx = tmax(mx, CAM_LAST[CAM_GY + i / CAM_STATS_W][i % CAM_STATS_W][0]);
      for (int i = 0; i < CAM_AFN * CAM_AFN; i++) {
        float e = CAM_LAST[CAM_GY + i / CAM_STATS_W][i % CAM_STATS_W][0] / mx;
        outline(x0 + (i % CAM_AFN) * cw, y0 + (i / CAM_AFN) * ch, cw, ch, rgba(255, 255, 255, (int)(30 + 200 * sqrtf(e))));
      }
    } else {   // corner brackets
      float L = 10.f * k;
      uiRect(x0, y0, L, (float)k, zc); uiRect(x0, y0, (float)k, L, zc); uiRect(x1 - L, y0, L, (float)k, zc); uiRect(x1 - k, y0, (float)k, L, zc);
      uiRect(x0, y1 - k, L, (float)k, zc); uiRect(x0, y1 - L, (float)k, L, zc); uiRect(x1 - L, y1 - k, L, (float)k, zc); uiRect(x1 - k, y1 - L, (float)k, L, zc);
    }
    if (cd == 1) outline(x0, y0, x1 - x0, y1 - y0, zc);
  }
  if (cd == 1 && !con.open) {   // the meter grid as the camera sees it, stops around the meter reading
    float cs = 6.f * k, gx = W - 10.f * k - cs * CAM_GX, gy = 30.f * k;
    for (int y = 0; y < CAM_GY; y++)
      for (int x = 0; x < CAM_GX; x++) {
        const float* p = CAM_LAST[y][x];
        float st = log2f(tmax(camLuma(p), 1e-5f) / tmax(CAM.meterLum, 1e-5f));
        float v = clampf(0.5f + st / 6.f, 0.f, 1.f);
        u32 c = st > 2.5f ? rgba(255, 60, 60) : rgba((int)(v * 255), (int)(v * 255), (int)(v * 255));
        uiRect(gx + x * cs, gy + y * cs, cs, cs, c);
      }
    uiText(gx, gy + cs * CAM_GY + 4.f * k, rgba(255, 255, 255), "METER GRID: +-3 STOPS AROUND THE READING, RED = 2.5+ STOPS OVER");
  }
  if (cd == 3 && !con.open) {   // rolling shutter timing: when each band of rows is exposed
    const CameraState& C = CAM;
    float ro = CV(sensor_readout) * 0.001f, tot = ro + C.shutter, pw = 260.f * k, gx = W - 10.f * k - pw, gy = 30.f * k;
    int bands = 18;
    uiRect(gx - 4.f * k, gy - 4.f * k, pw + 8.f * k, bands * 8.f * k + 30.f * k, rgba(0, 0, 0, 140));
    for (int j = 0; j < bands; j++) {
      float t0 = ro * j / (bands - 1);
      uiRect(gx + t0 / tot * pw, gy + j * 8.f * k, tmax(C.shutter / tot * pw, (float)k), 6.f * k, rgba(255, 210, 80));
    }
    char b[96], sh[16]; shutterText(C.shutter, sh, sizeof sh);
    snprintf(b, sizeof b, "ROWS TOP->BOTTOM: %s EXPOSURE, %.1f MS READOUT", sh, CV(sensor_readout));
    uiText(gx, gy + bands * 8.f * k + 6.f * k, rgba(255, 255, 255), b);
  }
  if (cd > 0 && !con.open) {
    static const char* CD[4] = {"", "METERING + AF ZONE (CELL BRIGHTNESS = FOCUS CONTRAST)",
                                "DEPTH OF FIELD: ORANGE IN FRONT OF FOCUS, BLUE BEHIND, GREEN SHARP", "SHUTTER TIMING"};
    std::vector<std::string> l;
    l.push_back(CD[tmin(3, cd)]);
    cameraLines(l);
    weatherLines(l);
    float y = BOT - 30.f * k - LHk * (l.size() + 1) -(CV(lens_debug) > 0.5f ? LHk * 6 : 0.f);
    for (auto& s : l) { uiText(10.f * k, y, rgba(200, 255, 170), s.c_str()); y += LHk; }
  }
  if ((CV(dip_debug) > 0.5f || CV(codec_debug) > 0.5f) && !con.open) {
    static const char* DD[5] = {"", "BLOOM ONLY", "HALATION ONLY (X4)", "TONE CURVE: X = SCENE STOPS AROUND MID GREY, Y = OUTPUT (BLUE = CLIP)", "SHARPENING DETAIL"};
    static const char* CDD[4] = {"", "CODEC BLOCKS: 8X8 TRANSFORM, 16X16 MACROBLOCKS (GREEN I FRAME, BLUE-RED P QUANTISER)",
                                 "CODEC PREDICTION ERROR", "CODEC CHROMA ONLY"};
    std::vector<std::string> l;
    if (CV(dip_debug) > 0.5f) l.push_back(DD[tmin(4, (int)CV(dip_debug))]);
    if (CV(codec_debug) > 0.5f) l.push_back(CDD[tmin(3, (int)CV(codec_debug))]);
    imageLines(l);
    float y = 30.f * k + (CV(show_pipeline) > 0.5f ? LHk * 13 : 0.f) + (CV(sensor_debug) > 0.5f ? LHk * 7 : 0.f);
    for (auto& s : l) { uiText(10.f * k, y, rgba(255, 190, 230), s.c_str()); y += LHk; }
  }
  if (CV(camera_hud) > 0.5f && !con.open) {   // the viewfinder line
    const CameraState& C = CAM;
    char b[160], sh[16], fd[16];
    shutterText(C.shutter, sh, sizeof sh);
    focusText(C.focusD, fd, sizeof fd);
    const char* af = CV(af_mode) < 0.5f ? "MF" : C.afState == AF_LOCKED ? "AF OK" : C.afState == AF_TRACK ? "AF TRACK" : "AF ...";
    snprintf(b, sizeof b, "%s   F%.1f   ISO %d   %+.1f   %s%.0fK   %s %s%s", sh, C.fstop, (int)(C.isoGain * CV(sensor_base_iso) + 0.5f),
             CV(ae_mode) > 0.5f ? CV(exposure_ev) - C.missStops : log2f(C.gain), CV(awb_mode) > 0.5f ? "AWB " : "", C.wbK, af, fd,
             fabsf(C.missStops) > 0.05f && CV(ae_mode) > 0.5f ? "   !" : "");
    uiText(W - textW(b) - 10.f * k, BOT - 20.f * k, rgba(255, 255, 255, 230), b);
  }
  if (CV(show_pipeline) > 0.5f && !con.open) {
    float y = 30.f * k;
    // columns sized from the font: stage name, ON/OFF, GPU time, note
    float c1 = 0, c3 = 0;
    for (int i = 0; i < 12; i++) {
      char num[48]; snprintf(num, sizeof num, "%2d %s", i + 1, STAGE_NAME[i]);
      c1 = tmax(c1, (float)textW(num)); c3 = tmax(c3, (float)textW(STAGE_NOTE[i]));
    }
    float x1 = 10.f * k + c1 + 12.f * k, x2 = x1 + textW("OFF") + 12.f * k, x3 = x2 + textW("00.000 MS") + 12.f * k;
    uiRect(4.f * k, y - 6.f * k, x3 + c3 + 2.f * k, LHk * 12 + 10.f * k, rgba(0, 0, 0, 120));
    for (int i = 0; i < 12; i++) {
      char tm[32];
      bool off = !stageInfo(i, tm, sizeof tm);
      char num[48]; snprintf(num, sizeof num, "%2d %s", i + 1, STAGE_NAME[i]);
      u32 c = off ? rgba(130, 130, 130) : rgba(255, 255, 255);
      uiText(10.f * k, y, c, num);
      uiText(x1, y, off ? rgba(200, 90, 80) : rgba(140, 220, 120), off ? "OFF" : "ON");
      uiText(x2, y, c, tm);
      uiText(x3, y, rgba(170, 180, 165), STAGE_NOTE[i]);
      y += LHk;
    }
  }
  if (now < presetToastUntil && !con.open) {   // which camera preset just came on (look.h)
    float y = 30.f * k + (CV(show_pipeline) > 0.5f ? LHk * 13 : 0.f);
    float w = (float)textW(presetToast);
    uiRect(cx - w / 2 - 6.f * k, y - 5.f * k, w + 12.f * k, LHk + 6.f * k, rgba(0, 0, 0, 150));
    uiText(cx - w / 2, y, rgba(255, 235, 150), presetToast);
  }
  if (now < hintUntil && !con.open) {
    const char* h1 = "WASD move   SPACE jump   SHIFT sprint   ALT walk   CTRL crouch";
    const char* h2 = "` console   F keys: menus (below)   1-9 0 - = camera presets (again: next)   [ ] rig presets   BACKSPACE default camera   F11 fullscreen   ESC free the mouse";
    float hy = H - bindBarH();
    uiText(cx - textW(h1) / 2, hy - 46.f * k, rgba(255, 255, 255), h1);
    uiText(cx - textW(h2) / 2, hy - 30.f * k, rgba(255, 255, 255), h2);
  }
  if (!captured && !con.open) {
    const char* t = "CLICK TO PLAY";
    uiText(cx - textW(t) / 2, cy + 24.f * k, rgba(255, 255, 255), t);
  }
  if (con.open) conDraw(W, H, mouse, now, stats);
  bindBarDraw(W, H);
  mouse.pressed = mouse.rpressed = false; mouse.wheel = 0;
  if (ui.size() > (size_t)MAXUIV) ui.resize(MAXUIV / 6 * 6);
}

// Input and the simulation are read as late as possible: after the waits for the GPU and for a swapchain image,
// right before the camera is built, so what's drawn is the mouse and keys of this instant (not of before a wait).
static double gT0 = 0, gSimClock = 0;
static void pumpMessages() {
  MSG msg;
  while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); }
}
static double stepSim() {
  pumpMessages();
  double now = nowMs();
  int steps = 0;
  while (now - gSimClock >= SIM_DT * 1000.0) {
    gSimClock += SIM_DT * 1000.0;
    simTick();
    if (++steps > 50) { gSimClock = now; break; }
  }
  timeSec = (now - gT0) / 1000.0;
  return now;
}

// PNG, 8-bit grey (ch 1) or RGB (ch 3), stored (uncompressed) deflate: for the build's checks
static bool writePng(const char* path, int W, int H, int ch, const u8* px) {
  std::vector<u8> raw;
  raw.reserve((size_t)(W * ch + 1) * H);
  for (int y = 0; y < H; y++) { raw.push_back(0); raw.insert(raw.end(), px + (size_t)y * W * ch, px + (size_t)(y + 1) * W * ch); }
  std::vector<u8> z = {0x78, 0x01};
  for (size_t o = 0; o < raw.size(); o += 65535) {
    size_t n = tmin((size_t)65535, raw.size() - o);
    z.push_back(o + n == raw.size() ? 1 : 0); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
    z.insert(z.end(), raw.begin() + o, raw.begin() + o + n);
  }
  u32 a = 1, b = 0;
  for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
  u32 ad = b << 16 | a;
  for (int i = 3; i >= 0; i--) z.push_back((ad >> (i * 8)) & 255);
  static u32 crcT[256];
  for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcT[n] = c; }
  FILE* f = fopen(path, "wb");
  if (!f) return false;
  auto be = [&](u32 v) { u8 q[4] = {(u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v}; fwrite(q, 1, 4, f); };
  auto chunk = [&](const char* t, const std::vector<u8>& d) {
    be((u32)d.size()); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f);
    u32 c = 0xFFFFFFFFu;
    for (int i = 0; i < 4; i++) c = crcT[(c ^ (u8)t[i]) & 255] ^ (c >> 8);
    for (u8 v : d) c = crcT[(c ^ v) & 255] ^ (c >> 8);
    be(c ^ 0xFFFFFFFFu);
  };
  const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  fwrite(sig, 1, 8, f);
  std::vector<u8> ih = {(u8)(W >> 24), (u8)(W >> 16), (u8)(W >> 8), (u8)W, (u8)(H >> 24), (u8)(H >> 16), (u8)(H >> 8), (u8)H, 8,
                        (u8)(ch == 3 ? 2 : 0), 0, 0, 0};
  chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {});
  fclose(f);
  return true;
}

static void renderFrame() {
  if (R.dirty || !R.sc) { if (!createSwapchain()) { stepSim(); return; } }
  auto& f = R.fr[R.fi];
  if (CV(low_latency) > 0.5f) {   // one frame in flight: the previous frame has to finish before this one's input
    VkFence all[NFRAMES];
    for (int i = 0; i < NFRAMES; i++) all[i] = R.fr[i].fence;
    vkWaitForFences(V.dev, NFRAMES, all, VK_TRUE, UINT64_MAX);
  } else vkWaitForFences(V.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  videoUpdateMsaa();   // video.h: a new MSAA count rebuilds the scene pipelines
  if (CV(fps_max) > 0.5f && !gShots) {   // frame cap: waits here, before this frame's input is read
    static double next = 0;
    double now = nowMs(), per = 1000.0 / CV(fps_max);
    if (next - now > per || next < now - per) next = now;   // first frame, or after a stall: no catching up
    while (now < next) { if (next - now > 1.5) Sleep(1); else YieldProcessor(); now = nowMs(); }
    next += per;
  }
  if (V.timestamps && f.nts > 0) {   // GPU time per pass from the last time this frame slot ran
    uint64_t ts[MAXTS];
    if (vkGetQueryPoolResults(V.dev, f.qp, 0, f.nts + 1, sizeof ts, ts, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
      double sum[13] = {}; bool ran[13] = {};
      std::vector<std::pair<std::string, double>> pm;
      for (int i = 0; i < f.nts; i++) {
        double ms = (double)(ts[i + 1] - ts[i]) * V.tsPeriod * 1e-6;
        int s = f.tsStage[i];
        sum[s] += ms; ran[s] = true;
        double old = -1;
        for (auto& o : passMs) if (o.first == f.tsName[i]) old = o.second;
        pm.push_back({f.tsName[i], old >= 0 ? old * 0.9 + ms * 0.1 : ms});
      }
      for (int s = 0; s < 13; s++) if (ran[s]) stageMs[s] = stageRan[s] ? stageMs[s] * 0.9 + sum[s] * 0.1 : sum[s];
      memcpy(stageRan, ran, sizeof ran);
      passMs.swap(pm);
      gpuTimed = true;
    }
  }
  u32 idx;
  VkResult r = vkAcquireNextImageKHR(V.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; stepSim(); return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) { stepSim(); return; }
  double now = stepSim();   // the freshest mouse + keys, now that nothing else will block before the submit
  vkResetFences(V.dev, 1, &f.fence);
  vkResetDescriptorPool(V.dev, f.postPool, 0);
  // the camera measurements this slot's last frame copied back (its fence has signalled)
  const float* camStats = f.statsPending ? f.statsMap : 0;
  f.statsPending = false;

  frameNo++;
  float W = (float)R.ext.width, H = (float)R.ext.height, aspect = W / H;
  Player& m = P[me];
  float eyeH = EYE + (CROUCH_EYE - EYE) * m.crouch;
  float head[3] = {m.p[0], m.p[1] + eyeH, m.p[2]};
  // the camera body on its mount follows the head through springs (camrig.h); the aim stays the head's
  rigUpdate(head, gYaw, gPitch, m.v, m.onGround, m.crouch, timeSec, (float)(timeSec - prevTime));
  rigMount(m.p, gYaw, gPitch, clampf((float)(timeSec - prevTime), 0.f, 0.1f));   // chest / low / security camera
  bool planet = CV(stage_lens) > 0.5f && (int)CV(lens_projection) == LP_PLANET;
  if (planet) RIG.pitch = -1.5703f;   // the little planet is centred on the ground below
  float eye[3] = {RIG.pos[0], RIG.pos[1], RIG.pos[2]};
  float cp = cosf(RIG.pitch);
  float fw[3] = {cp * sinf(RIG.yaw), sinf(RIG.pitch), cp * cosf(RIG.yaw)};
  float rt[3] = {-cosf(RIG.yaw), 0, sinf(RIG.yaw)};
  float up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
  {  // roll about the view axis
    float cr = cosf(RIG.roll), sr = sinf(RIG.roll), r0[3], u0[3];
    memcpy(r0, rt, sizeof r0); memcpy(u0, up, sizeof u0);
    for (int i = 0; i < 3; i++) { rt[i] = r0[i] * cr + u0[i] * sr; up[i] = u0[i] * cr - r0[i] * sr; }
  }
  float aimDir[3] = {cosf(gPitch) * sinf(gYaw), sinf(gPitch), cosf(gPitch) * cosf(gYaw)};
  // the lens decides how wide the (rectilinear) scene has to be rendered
  gLens = lensSetup(CV(fov), W, H);
  (void)aspect;
  float thx = gLens.thx, thy = gLens.thy;
  float fx = 1.f / thx, fy = 1.f / thy;
  auto dot3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
  // reverse-Z infinite projection, Vulkan clip space (y down)
  float row[4][4] = {
    {fx * rt[0], fx * rt[1], fx * rt[2], -fx * dot3(rt, eye)},
    {-fy * up[0], -fy * up[1], -fy * up[2], fy * dot3(up, eye)},
    {0, 0, 0, NEAR_Z},
    {fw[0], fw[1], fw[2], -dot3(fw, eye)}};
  UBO u = {};
  for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) u.viewProj[c * 4 + rr] = row[rr][c];
  if (!havePrev) { memcpy(prevVP, u.viewProj, sizeof prevVP); prevTime = timeSec; havePrev = true; }
  memcpy(u.prevViewProj, prevVP, sizeof prevVP);
  u.camPos[0] = eye[0]; u.camPos[1] = eye[1]; u.camPos[2] = eye[2]; u.camPos[3] = (float)timeSec;
  memcpy(u.camRight, rt, 12); u.camRight[3] = thx;
  memcpy(u.camUp, up, 12); u.camUp[3] = thy;
  memcpy(u.camFwd, fw, 12); u.camFwd[3] = (float)(frameNo & 0xFFFFFF);
  // the time of day (the sun's position), the weather's drift and the clouds' wind (clouds.h)
  cloudsUpdate((float)(timeSec - prevTime), eye);
  float sy = CV(sun_yaw) * 3.14159265f / 180.f, sp = CV(sun_pitch) * 3.14159265f / 180.f;
  u.sunDir[0] = cosf(sp) * sinf(sy); u.sunDir[1] = sinf(sp); u.sunDir[2] = cosf(sp) * cosf(sy); u.sunDir[3] = CV(sun_intensity);
  // the weather and what it does to the camera (env.h); rain is overcast (with volumetric clouds: the clouds are)
  envUpdate((float)(timeSec - prevTime), fw, rt, up, m.v, u.viewProj);
  {  // the sun's spot in the scene render (fisheye lenses render in angle space)
    float x = ENV.sunUV[0] * 2.f - 1.f, y = ENV.sunUV[1] * 2.f - 1.f;
    lensWarpNdc(gLens, x, y);
    ENV.sunUV[0] = x * 0.5f + 0.5f; ENV.sunUV[1] = y * 0.5f + 0.5f;
  }
  if (!cloudsOn()) u.sunDir[3] *= ENV.sunScale;
  {  // where the head (the gun) points, for the crosshair
    float c[4];
    for (int r = 0; r < 4; r++) c[r] = u.viewProj[0 * 4 + r] * aimDir[0] + u.viewProj[1 * 4 + r] * aimDir[1] + u.viewProj[2 * 4 + r] * aimDir[2];
    if (c[3] > 1e-4f) { gAimUV[0] = c[0] / c[3] * 0.5f + 0.5f; gAimUV[1] = c[1] / c[3] * 0.5f + 0.5f; }
  }
  u.sunCol[0] = 1.0f; u.sunCol[1] = 0.93f; u.sunCol[2] = 0.82f; u.sunCol[3] = CV(ambient);
  // the physical sky: the sun's light is what gets through the atmosphere to the camera (sky.h)
  skyUpdate(u.sunDir[1]);
  if (skyOn()) memcpy(u.sunCol, SKY.sunT, 12);
  else if (u.sunDir[1] < 0.017f) {   // the gradient sky has no planet to set behind: keep its sun above the horizon
    u.sunDir[1] = 0.017f; float n = sqrtf(u.sunDir[0] * u.sunDir[0] + u.sunDir[2] * u.sunDir[2]) / sqrtf(1.f - 0.017f * 0.017f);
    u.sunDir[0] /= n; u.sunDir[2] /= n;
  }
  skyUBO(u.sky);
  if (cloudsOn()) u.sky[0][1] = CV(sun_intensity);   // the clouds darken the sky themselves
  cloudsUBO(frameNo, u.cld);
  if (!CLD.histOk) u.cld[3][3] = 0.f;
  skyUBO2(u.sky2);
  {  // shadows.h: the sun's shadow map (its size from shadow_res) and the screen-space history at gi_res
    int sres = tmax(512, tmin(4096, ((int)(CV(shadow_res) + 256.f) / 512) * 512));
    if (sres != SH.res) makeShadowMap(sres);
    shadowSetup(eye, u.sunDir);
    float hs = CV(render_scale) * CV(gi_res);
    u32 hw = tmax(16u, (u32)(R.ext.width * hs)), hh = tmax(16u, (u32)(R.ext.height * hs));
    if (hw != SH.histW || hh != SH.histH) makeHistory(hw, hh);
    // the GI this frame's scene reads: the one written last frame
    set0Image(13, R.sPost, SH.giOk ? SH.gi[1 - SH.giParity].view : R.dummy.view, R.fi);
    shadowUBO(u.cld[5][0], PROPS[0].p, u.shadowVP, u.shd, u.ss, u.gi, u.brdf, u.mat, u.vol);
    if (CV(props) < 0.5f) u.mat[2][3] = 0.f;
  }
  // the physical sky's fog is ground fog in the stage 4 composite (volumetrics.frag), not in the scene shaders
  u.fogP[0] = skyOn() ? 0.f : CV(fog); u.fogP[1] = W; u.fogP[2] = H;
  u.gA[0] = CV(grass_length); u.gA[1] = CV(grass_length_var); u.gA[2] = CV(grass_width); u.gA[3] = CV(grass_density);
  u.gB[0] = CV(grass_lod_dist); u.gB[1] = CV(grass_lod_min); u.gB[2] = CV(grass_far_width); u.gB[3] = CV(grass_lean);
  u.gC[0] = CV(grass_mow); u.gC[1] = CV(grass_tint_var); u.gC[2] = CV(grass_patch); u.gC[3] = CV(grass_ao);
  u.gD[0] = CV(grass_translucency); u.gD[1] = CV(grass_spec); u.gD[2] = CV(grass_normal); u.gD[3] = CV(grass_roughness);
  u.gE[0] = CV(grass_blade); u.gE[1] = CV(grass_bright); u.gE[2] = TILE; u.gE[3] = FIELD;
  float wd = CV(wind_dir) * 3.14159265f / 180.f;
  u.w0[0] = sinf(wd); u.w0[1] = cosf(wd); u.w0[2] = CV(wind_strength); u.w0[3] = CV(wind_speed);
  u.w1[0] = CV(wind_wavelength); u.w1[1] = CV(wind_gust); u.w1[2] = CV(wind_gust_scale); u.w1[3] = CV(wind_flutter);
  u.tr[0] = CV(trample_radius); u.tr[1] = CV(trample_strength); u.tr[2] = CV(grass_saturation); u.tr[3] = CV(sky_reflect);
  // the camera body: metering -> exposure triangle, white balance, focus (camera.h)
  float frameDt = (float)(timeSec - prevTime);
  if (frameDt > 0.f) gFrameDt = gFrameDt * 0.95f + tmin(frameDt, 0.1f) * 0.05f;
  camUpdate(camStats, frameDt, CV(fov), W, H, gLens.on ? gLens.f : 0.f);
  camUBO(frameDt, W, H, u.cam);
  lookUpdate(frameDt, timeSec);
  lookUBO(CAM.shutter, W, H, u.opt, u.lk, u.osdL, u.osdS);
  // stage 9: the picture gain the exposure works out to, and the white balance gains
  float wb[3]; whiteBalance(CAM.wbK, CAM.wbTint, wb);
  u.post[0][0] = CAM.gain; u.post[0][1] = wb[0]; u.post[0][2] = wb[1]; u.post[0][3] = wb[2];
  // stage 12
  u.post[1][0] = CV(grade_contrast); u.post[1][1] = CV(grade_saturation);
  u.tm[0] = (float)prevTime; u.tm[1] = (float)(timeSec - prevTime); u.tm[2] = CV(motion_wind); u.tm[3] = NEAR_Z;
  int showBuf = (int)(CV(show_buffer) + 0.5f);
  u.dbg[0] = (float)showBuf; u.dbg[1] = CV(velocity_view_scale);
  lensUBO(gLens, u.lens);
  // the sensor collects the light the shutter and aperture let in, at the ISO the camera picked
  gSensor = sensorSetup(CAM.light, CAM.isoGain * CV(sensor_base_iso), CAM.shutter);
  sensorUBO(gSensor, u.sens);
  int np = 0;
  for (int s = 0; s < MAXP; s++)
    if (P[s].active) { u.players[np][0] = P[s].p[0]; u.players[np][1] = P[s].p[1]; u.players[np][2] = P[s].p[2]; u.players[np][3] = PR; np++; }
  u.fogP[3] = (float)np;
  // stages 10-12: this frame's codec decisions (I or P frame, quantiser from the rate control) and the parameters
  bool codecRun = CV(stage_codec) > 0.5f && showBuf == 0;
  {
    // the motion the encoder sees is the camera's (rig sway and roll included), not the head's
    static float pyaw = RIG.yaw, ppitch = RIG.pitch, proll = RIG.roll;
    float dy = RIG.yaw - pyaw;
    if (dy > 3.14159265f) dy -= 6.2831853f;
    if (dy < -3.14159265f) dy += 6.2831853f;
    float dp = RIG.pitch - ppitch, dr = RIG.roll - proll;
    float turn = sqrtf(dy * dy + dp * dp + dr * dr * 0.5f) / tmax(frameDt, 1e-4f);
    float travel = sqrtf(m.v[0] * m.v[0] + m.v[1] * m.v[1] + m.v[2] * m.v[2]);
    pyaw = RIG.yaw; ppitch = RIG.pitch; proll = RIG.roll;
    if (codecRun) {
      if (R.histW != R.ext.width || R.histH != R.ext.height) {   // the reference frame, sized to the screen
        makePersistent(R.codecHist, HDR_FMT, R.ext.width, R.ext.height);
        R.histW = R.ext.width; R.histH = R.ext.height; R.histOk = false;
      }
      codecUpdate(turn + travel * 0.15f, frameDt, frameNo, R.histOk);   // motion in "rad/s" (travel at ~7 m per rad)
    }
  }
  processUBO(u.dip, u.cod, u.grd);
  // the lens surface simulation's two persistent images
  bool dirtRun = CV(stage_optics) > 0.5f && showBuf == 0;
  if (dirtRun) {
    u32 mw = tmax(16u, (u32)(R.ext.width * CV(lens_sim_res))), mh = tmax(16u, (u32)(R.ext.height * CV(lens_sim_res)));
    if (mw != R.mapW || mh != R.mapH) {
      for (auto& t : R.lensMap) makePersistent(t, HDR_FMT, mw, mh);
      R.mapW = mw; R.mapH = mh; ENV.wipe = true;
    }
  }
  if (dirtRun) envFlow(frameDt, R.mapW, R.mapH);
  envUBO(frameDt, dirtRun, u.env);
  // bloom + halation are scattered light: they're applied at the end of the optics, before the sensor clips
  bool glareBloom = (CV(stage_dip) > 0.5f && bloomOn()) || streakOn() || smearOn();
  u.dip[4][2] = CAM.gain; u.dip[4][3] = CV(stage_dip) > 0.5f && bloomOn() ? 1.f : 0.f;
  bool lensReset = ENV.wipe;
  if (dirtRun) ENV.wipe = false;
  videoJitter(frameNo, tmax(1u, (u32)(R.ext.width * CV(render_scale))), tmax(1u, (u32)(R.ext.height * CV(render_scale))), u.taa);
  memcpy(f.uboMap, &u, sizeof u);
  memcpy(prevVP, u.viewProj, sizeof prevVP);
  prevTime = timeSec;

  // Grass tiles: frustum cull (side planes + behind), then instance count from the nearest point's LOD.
  static std::vector<TileDraw> tiles;
  tiles.clear();
  double blades = 0;
  float maxN = CV(grass_density) * TILE * TILE;
  if (CV(grass_show) > 0.5f && maxN >= 1) {
    float hmax = CV(grass_length) * (1 + CV(grass_length_var)) + 0.05f;
    float pl[5][4];
    for (int i = 0; i < 4; i++) {
      pl[0][i] = row[3][i] + row[0][i]; pl[1][i] = row[3][i] - row[0][i];
      pl[2][i] = row[3][i] + row[1][i]; pl[3][i] = row[3][i] - row[1][i];
      pl[4][i] = row[3][i];
    }
    float lod = CV(grass_lod_dist), lodMin = CV(grass_lod_min);
    for (int tz = 0; tz < NTILE; tz++)
      for (int tx = 0; tx < NTILE; tx++) {
        float x0 = -FIELD + tx * TILE, z0 = -FIELD + tz * TILE;
        float mn[3] = {x0 - 0.3f, -0.05f, z0 - 0.3f}, mx[3] = {x0 + TILE + 0.3f, hmax, z0 + TILE + 0.3f};   // margin for bent blades
        bool vis = true;
        for (int p = 0; p < 5 && vis; p++) {
          float px = pl[p][0] >= 0 ? mx[0] : mn[0], py = pl[p][1] >= 0 ? mx[1] : mn[1], pz = pl[p][2] >= 0 ? mx[2] : mn[2];
          if (pl[p][0] * px + pl[p][1] * py + pl[p][2] * pz + pl[p][3] < 0) vis = false;
        }
        if (!vis) continue;
        float dx = tmax(tmax(x0 - eye[0], eye[0] - (x0 + TILE)), 0.f);
        float dz = tmax(tmax(z0 - eye[2], eye[2] - (z0 + TILE)), 0.f);
        float dy = tmax(eye[1] - hmax, 0.f);
        float d = sqrtf(dx * dx + dy * dy + dz * dz);
        float keep = clampf(lod * lod / tmax(d * d, 1e-4f), lodMin, 1.f);
        float cnt = ceilf(keep * maxN);
        float segs = d < 6.f ? 4.f : d < 20.f ? 2.f : 1.f;
        tiles.push_back({x0, z0, (float)(tz * NTILE + tx), cnt, segs, d});
        blades += cnt;
      }
    std::sort(tiles.begin(), tiles.end(), [](const TileDraw& a, const TileDraw& b) { return a.dist < b.dist; });
  }
  bladesShown = bladesShown * 0.9 + blades * 0.1;
  // The shadow map's grass: every tile the map covers (no view frustum: blades behind you shade what's in front),
  // with the same blade count as the view would draw there (the blades decide by their distance to the camera),
  // so the shadows belong to the blades you see. Fewer segments: a shadow doesn't need the curve.
  static std::vector<TileDraw> shadowTiles;
  shadowTiles.clear();
  if (shadowsOn() && CV(shadow_grass) > 0.5f && CV(grass_show) > 0.5f && maxN >= 1) {
    float reach = SH.half * 1.45f, lod = CV(grass_lod_dist), lodMin = CV(grass_lod_min);
    for (int tz = 0; tz < NTILE; tz++)
      for (int tx = 0; tx < NTILE; tx++) {
        float x0 = -FIELD + tx * TILE, z0 = -FIELD + tz * TILE;
        float dx = tmax(tmax(x0 - eye[0], eye[0] - (x0 + TILE)), 0.f), dz = tmax(tmax(z0 - eye[2], eye[2] - (z0 + TILE)), 0.f);
        float dh = sqrtf(dx * dx + dz * dz);
        if (dh > reach) continue;
        float dy = tmax(eye[1] - CV(grass_length) * 1.5f, 0.f);
        float d = sqrtf(dh * dh + dy * dy);
        float keep = clampf(lod * lod / tmax(d * d, 1e-4f), lodMin, 1.f);
        shadowTiles.push_back({x0, z0, (float)(tz * NTILE + tx), ceilf(keep * maxN), d < 6.f ? 2.f : 1.f, d});
      }
  }

  buildUI((int)W, (int)H, now);
  memcpy(f.vbMap, ui.data(), ui.size() * sizeof(UIV));

  // ---- The frame's render graph -----------------------------------------------------------------------------------
  VkShaderStageFlags pcs = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
  rgBegin(R.ext.width, R.ext.height);
  int back   = rgImport("backbuffer", R.views[idx], R.fmt, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
  float rs = CV(render_scale);   // the scene and its stage 5 buffers; the post chain runs at screen size
  int colMS  = rgCreate("scene MS", HDR_FMT, V.msaa, rs);
  int velMS  = rgCreate("velocity MS", VEL_FMT, V.msaa, rs);
  int depMS  = rgCreate("depth MS", DEPTH_FMT, V.msaa, rs);
  int hdr    = rgCreate("HDR scene", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
  int vel    = rgCreate("velocity", VEL_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
  int depth  = rgCreate("depth", LDEPTH_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
  // A fullscreen pass: binds set 0 + a set 1 of graph textures, draws one triangle.
  auto fullscreen = [&f](VkPipeline pipe, int c, int d, int v, int h) {
    return [&f, pipe, c, d, v, h](VkCommandBuffer cb, const RGPass&) {
      VkDescriptorSet sets[2] = {f.ds, fullscreenSet(f, c, d, v, h)};
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.plPost, 0, 2, sets, 0, 0);
      vkCmdDraw(cb, 3, 1, 0, 0);
    };
  };
  if (skyOn()) {   // stage 4: the sky's tables, before the scene samples them (set 0); see sky.h
    auto imp = [](const char* n, const Tex& t, u32 w, u32 h) {
      int i = rgImport(n, t.view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
      RG.tex[i].w = w; RG.tex[i].h = h;
      return i;
    };
    int tT = imp("sky transmittance", R.skyTrans, SKY_TRANS_W, SKY_TRANS_H), tM = imp("sky multiscatter", R.skyMs, SKY_MS_W, SKY_MS_W);
    int tV = imp("sky view", R.skyView, SKY_VIEW_W, SKY_VIEW_H), tA = imp("sky ambient", R.skyAmb, 2, 1);
    if (SKY.rebuild) {
      { RGPass& p = rgAddPass("sky transmittance", 4); p.colors = {rgAtt(tT, RG_DONTCARE)}; p.exec = fullscreen(R.pSkyTrans, -1, -1, -1, -1); }
      { RGPass& p = rgAddPass("sky multiscatter", 4); p.colors = {rgAtt(tM, RG_DONTCARE)}; p.exec = fullscreen(R.pSkyMs, -1, -1, -1, -1); }
      SKY.rebuild = false;
    }
    { RGPass& p = rgAddPass("sky view", 4); p.colors = {rgAtt(tV, RG_DONTCARE)}; p.reads = {tM}; p.exec = fullscreen(R.pSkyView, tM, -1, -1, -1); }
    if (cloudsOn()) {   // sunlight through the cloud layer, for the scene, the air and the sky capture (clouds.h)
      int tS = imp("cloud shadow", R.cloudShadowT, CLOUD_SHADOW, CLOUD_SHADOW);
      RGPass& p = rgAddPass("cloud shadow", 4); p.colors = {rgAtt(tS, RG_DONTCARE)}; p.exec = fullscreen(R.pCloudShadow, -1, -1, -1, -1);
    }
    { RGPass& p = rgAddPass("sky ambient", 4); p.colors = {rgAtt(tA, RG_DONTCARE)}; p.exec = fullscreen(R.pSkyAmb, -1, -1, -1, -1); }
    if (iblOn()) {   // image based lighting: capture the sky + clouds, prefilter for GGX, convolve to irradiance
      static const char* IBLN[IBL_LAYERS] = {"ibl capture", "ibl rough 0.25", "ibl rough 0.5", "ibl rough 0.75", "ibl rough 1", "ibl irradiance"};
      int L[IBL_LAYERS];
      for (u32 i = 0; i < IBL_LAYERS; i++) {
        L[i] = rgImport(IBLN[i],R.iblLayer[i], HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        RG.tex[L[i]].w = IBL_W; RG.tex[L[i]].h = IBL_H;
      }
      { RGPass& p = rgAddPass("ibl capture", 4); p.colors = {rgAtt(L[0], RG_DONTCARE)}; p.exec = fullscreen(R.pIblCapture, -1, -1, -1, -1); }
      auto filt = [&](const char* name, int src, int dst, float rough, float irr) {
        RGPass& p = rgAddPass(name, 4);
        p.colors = {rgAtt(dst, RG_DONTCARE)}; p.reads = {src};
        auto base = fullscreen(R.pIblFilter, src, -1, -1, -1);
        p.exec = [base, rough, irr](VkCommandBuffer cb, const RGPass& rp) {
          float pc[4] = {rough, irr, 0, 0};
          vkCmdPushConstants(cb, R.plPost, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, pc);
          base(cb, rp);
        };
      };
      // each level blurs the one before by the extra roughness: GGX alphas (rough^2) add roughly in quadrature
      for (int k = 1; k <= 4; k++) {
        float a1 = (0.25f * k) * (0.25f * k), a0 = (0.25f * (k - 1)) * (0.25f * (k - 1));
        float inc = sqrtf(sqrtf(tmax(a1 * a1 - a0 * a0, 1e-6f)));
        filt(IBLN[k], L[k - 1], L[k], inc, 0.f);
      }
      filt(IBLN[5], L[2], L[5], 1.f, 1.f);
    }
  }
  // shadows.h: the persistent images (first use: cleared), then the sun's shadow map (stage 2)
  VkImageLayout roL = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  int tShadow = rgImport("sun shadow map", SH.view, DEPTH_FMT, roL);
  RG.tex[tShadow].w = RG.tex[tShadow].h = (u32)SH.res;
  int tHist = rgImport("scene history", SH.hist.view, HDR_FMT, roL);
  int tGi[2] = {rgImport("gi a", SH.gi[0].view, HDR_FMT, roL), rgImport("gi b", SH.gi[1].view, HDR_FMT, roL)};
  for (int t : {tHist, tGi[0], tGi[1]}) { RG.tex[t].w = SH.histW; RG.tex[t].h = SH.histH; }
  if (SH.histClear) {
    RGPass& p = rgAddPass("history clear", 5);
    p.colors = {rgAtt(tHist, RG_CLEAR), rgAtt(tGi[0], RG_CLEAR), rgAtt(tGi[1], RG_CLEAR)};
    SH.histClear = false;
  }
  bool propsOn = CV(props) > 0.5f;
  if (shadowsOn() || SH.needClear) {
    RGPass& p = rgAddPass("sun shadow map", 2);
    p.depth = rgDepth(tShadow, RG_CLEAR, 0.f);   // 0 = as far from the sun as the map goes
    SH.needClear = false;
    if (shadowsOn()) p.exec = [&](VkCommandBuffer cb, const RGPass&) {
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &f.ds, 0, 0);
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pShadowPill);
      for (int s = 0; s < MAXP; s++) {   // every pill, your own too (you see its shadow)
        const Player& pl = P[s];
        if (!pl.active) continue;
        float h = PH + (CROUCH_H - PH) * pl.crouch;
        float pc[16] = {pl.p[0], pl.p[1], pl.p[2], pl.yaw, 0, 0, 0, 1, PR, h, 1, PR, pl.p[0], pl.p[1], pl.p[2], pl.yaw};
        vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
        vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
      }
      if (propsOn)
        for (const Prop& pr : PROPS) {
          if (pr.kind == 4) continue;   // the glass's shadow is analytic and coloured (lighting.glsl glassShadow)
          float pc[16] = {pr.p[0], pr.p[1], pr.p[2], 0, 0, 0, 0, (float)pr.kind, PR, PH, 1, PR, pr.p[0], pr.p[1], pr.p[2], 0};
          vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
          vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
        }
      if (!shadowTiles.empty()) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pShadowGrass);
        for (const TileDraw& t : shadowTiles) {
          float pc[8] = {t.x0, t.z0, t.idx, maxN, t.segs, 1, 0, 0};
          vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
          vkCmdDraw(cb, (u32)(2 * (t.segs + 1)), (u32)t.count, 0, 0);
        }
      }
    };
  }
  {  // stages 1-4 -> stage 5: everything drawn once into MSAA radiance + velocity + depth, colour resolved at the end
    RGPass& p = rgAddPass("scene", 1);
    p.colors = {rgAtt(colMS, RG_CLEAR), rgAtt(velMS, RG_CLEAR)};
    p.resolves = {hdr, vel};
    p.depth = rgDepth(depMS, RG_CLEAR, 0.f);   // reverse Z: 0 is infinitely far
    p.exec = [&](VkCommandBuffer cb, const RGPass&) {
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &f.ds, 0, 0);
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pPill);
      for (int s = 0; s < MAXP; s++) {
        Player& pl = P[s];
        if (!pl.active) { prevPillOk[s] = false; continue; }
        float cur[4] = {pl.p[0], pl.p[1], pl.p[2], pl.yaw};
        if (!prevPillOk[s]) memcpy(prevPill[s], cur, sizeof cur);
        if (s != me || rigDetached()) {   // your own pill too when the camera isn't on you
          float h = PH + (CROUCH_H - PH) * pl.crouch;
          float pc[16] = {cur[0], cur[1], cur[2], cur[3], pl.col[0], pl.col[1], pl.col[2], 1, PR, h, 0, 0,
                          prevPill[s][0], prevPill[s][1], prevPill[s][2], prevPill[s][3]};
          vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
          vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
        }
        memcpy(prevPill[s], cur, sizeof cur); prevPillOk[s] = true;
      }
      if (propsOn)   // the gold and jade props (the glass comes after the resolve)
        for (const Prop& pr : PROPS) {
          if (pr.kind == 4) continue;
          float pc[16] = {pr.p[0], pr.p[1], pr.p[2], 0, 1, 1, 1, (float)pr.kind, PR, PH, 0, PR, pr.p[0], pr.p[1], pr.p[2], 0};
          vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
          vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
        }
      if (!tiles.empty()) {   // grass, nearest tiles first
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pGrass);
        for (const TileDraw& t : tiles) {
          float pc[8] = {t.x0, t.z0, t.idx, maxN, t.segs, 0, 0, 0};
          vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
          vkCmdDraw(cb, (u32)(2 * (t.segs + 1)), (u32)t.count, 0, 0);
        }
      }
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pGround);
      vkCmdDraw(cb, 6, 1, 0, 0);
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pSky);
      vkCmdDraw(cb, 3, 1, 0, 0);
    };
  }
  {  // stage 5: the MSAA depth resolved to linear depth (only runs if a later pass reads depth)
    RGPass& p = rgAddPass("depth resolve", 5);
    p.colors = {rgAtt(depth, RG_DONTCARE)};
    p.reads = {depMS};
    p.exec = fullscreen(R.pDepthResolve, depMS, -1, -1, -1);
  }
  if (propsOn) {   // the glass pill: over the resolved scene, refracting a copy of it (glass.frag)
    int cp = rgCreate("scene copy", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
    { RGPass& p = rgAddPass("glass copy", 1); p.colors = {rgAtt(cp, RG_DONTCARE)}; p.reads = {hdr}; p.exec = fullscreen(R.pCopy, hdr, -1, -1, -1); }
    RGPass& p = rgAddPass("glass", 1);
    p.colors = {rgAtt(hdr, RG_LOAD)}; p.reads = {cp, depth};
    p.exec = [&f, cp, depth, pcs](VkCommandBuffer cb, const RGPass&) {
      VkDescriptorSet sets[2] = {f.ds, fullscreenSet(f, cp, depth, -1, -1)};
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pGlass);
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.plPost, 0, 2, sets, 0, 0);
      const Prop& g = PROPS[0];
      // the mesh is a little fatter than the glass (the shader traces the true capsule and antialiases its edge)
      float rm = PR * 1.04f + 0.01f, hm = PH + 2.f * (rm - PR), y = g.p[1] - (rm - PR);
      float pc[16] = {g.p[0], y, g.p[2], 0, 1, 1, 1, 4, rm, hm, 0, PR, g.p[0], y, g.p[2], 0};
      vkCmdPushConstants(cb, R.plPost, pcs, 0, sizeof pc, pc);
      vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
    };
  }
  // shadows.h: the finished scene packed for next frame (contact shadows, reflections), then this frame's GI
  bool histUse = CV(ssr) > 0.5f || CV(contact_shadows) > 0.5f || CV(gi) > 0.5f;
  if (histUse) {
    RGPass& p = rgAddPass("scene history", 5);
    p.colors = {rgAtt(tHist, RG_DONTCARE)}; p.reads = {hdr, depth};
    p.exec = fullscreen(R.pSceneHist, hdr, depth, -1, -1);
    SH.histOk = true;
  } else SH.histOk = false;
  if (histUse && CV(gi) > 0.5f) {
    int w = SH.giParity;
    RGPass& p = rgAddPass("gi", 3);
    p.colors = {rgAtt(tGi[w], RG_DONTCARE)}; p.reads = {tHist, tGi[1 - w]};
    p.exec = fullscreen(R.pGi, SH.giOk ? tGi[1 - w] : -1, -1, -1, -1);
    SH.giParity = 1 - w; SH.giOk = true;
  } else SH.giOk = false;
  // stages 6-11: the post chain
  int cur = hdr, depthCur = depth, velCur = vel;   // the chain image, and the depth/velocity that match it
  int cloudsT = -1;
  if (cloudsOn()) {   // stage 4: the clouds on screen at cloud_res, accumulated over frames (clouds.h)
    float cr = rs * CV(cloud_res);
    u32 cw = tmax(8u, (u32)(R.ext.width * cr)), ch = tmax(8u, (u32)(R.ext.height * cr));
    if (cw != CLD.histW || ch != CLD.histH) {
      for (auto& t : R.cloudHist) makePersistent(t, HDR_FMT, cw, ch);
      CLD.histW = cw; CLD.histH = ch; CLD.histOk = false;
      u.cld[3][3] = 0.f; memcpy(f.uboMap, &u, sizeof u);
    }
    int raw = rgCreateSized("clouds", HDR_FMT, cw, ch);
    {
      RGPass& p = rgAddPass("clouds", 4);
      p.colors = {rgAtt(raw, RG_DONTCARE)};
      p.exec = fullscreen(R.pClouds, -1, -1, -1, -1);
    }
    int hr = rgImport("clouds history a", R.cloudHist[CLD.histParity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    int hw = rgImport("clouds history b", R.cloudHist[1 - CLD.histParity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    for (int t : {hr, hw}) { RG.tex[t].w = cw; RG.tex[t].h = ch; }
    CLD.histParity = 1 - CLD.histParity;
    RGPass& p = rgAddPass("clouds resolve", 4);
    p.colors = {rgAtt(hw, RG_DONTCARE)}; p.reads = {raw};
    if (CLD.histOk) p.reads.push_back(hr);
    p.exec = fullscreen(R.pCloudResolve, raw, -1, -1, CLD.histOk ? hr : -1);
    CLD.histOk = true;
    cloudsT = hw;
  } else CLD.histOk = false;
  bool volMarch = CV(vol_march) > 0.5f;
  if (skyOn() || volMarch || (CV(vol_strength) > 0.f && ENV.sigma > 0.f)) {   // stage 4: clouds, aerial perspective, fog, haze
    int sh = -1;
    if (volMarch) {   // the near air ray marched (shadow-mapped light, uneven fog); takes the shafts' slot
      sh = rgCreate("vol light", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs * CV(vol_res));
      RGPass& p = rgAddPass("vol light", 4);
      p.colors = {rgAtt(sh, RG_DONTCARE)}; p.reads = {depth};
      p.exec = fullscreen(R.pVolLight, -1, depth, -1, -1);
    } else if (ENV.sunOn > 0.f && CV(vol_shafts) > 0.f) {
      sh = rgCreate("vol shafts", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs * 0.5f);
      RGPass& p = rgAddPass("vol shafts", 4);
      p.colors = {rgAtt(sh, RG_DONTCARE)}; p.reads = {depth};
      if (cloudsT >= 0) p.reads.push_back(cloudsT);
      p.exec = fullscreen(R.pVolShafts, -1, depth, -1, cloudsT);
    }
    int vo = rgCreate("volumetrics", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
    RGPass& p = rgAddPass("volumetrics", 4);
    p.colors = {rgAtt(vo, RG_DONTCARE)}; p.reads = {hdr, depth};
    if (sh >= 0) p.reads.push_back(sh);
    if (cloudsT >= 0) p.reads.push_back(cloudsT);
    p.exec = fullscreen(R.pVol, hdr, depth, sh, cloudsT);
    cur = vo;
  }
  // stage 5 anti-aliasing (video.h): on the finished scene, before the camera, so grain and codec blocks aren't touched
  if (taaOn() && showBuf == 0) {
    u32 tw = RG.tex[hdr].w, th = RG.tex[hdr].h;
    if (tw != VID.taaW || th != VID.taaH) {
      for (auto& t : R.taaHist) makePersistent(t, HDR_FMT, tw, th);
      VID.taaW = tw; VID.taaH = th; VID.taaOk = false;
    }
    int hr = rgImport("taa history a", R.taaHist[VID.taaParity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    int hw = rgImport("taa history b", R.taaHist[1 - VID.taaParity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    for (int t : {hr, hw}) { RG.tex[t].w = tw; RG.tex[t].h = th; }
    VID.taaParity = 1 - VID.taaParity;
    {
      RGPass& p = rgAddPass("taa", 5);
      p.colors = {rgAtt(hw, RG_DONTCARE)}; p.reads = {cur, depth, vel};
      if (VID.taaOk) p.reads.push_back(hr);
      auto base = fullscreen(R.pTaa, cur, depth, vel, VID.taaOk ? hr : -1);
      float pc[4] = {VID.taaOk ? 1.f : 0.f, CV(taa_blend), 0.f, 0.f};
      p.exec = [base, pc, pcs](VkCommandBuffer cb, const RGPass& rp) { vkCmdPushConstants(cb, R.plPost, pcs, 0, sizeof pc, pc); base(cb, rp); };
    }
    VID.taaOk = true;
    cur = hw;
    if (CV(taa_sharpen) > 0.f) {
      int o = rgCreate("taa sharpen", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
      RGPass& p = rgAddPass("taa sharpen", 5);
      p.colors = {rgAtt(o, RG_DONTCARE)}; p.reads = {cur};
      auto base = fullscreen(R.pTaaSharpen, cur, -1, -1, -1);
      float pc[4] = {CV(taa_sharpen), 0.f, 0.f, 0.f};
      p.exec = [base, pc, pcs](VkCommandBuffer cb, const RGPass& rp) { vkCmdPushConstants(cb, R.plPost, pcs, 0, sizeof pc, pc); base(cb, rp); };
      cur = o;
    }
  } else VID.taaOk = false;
  if (fxaaOn() && showBuf == 0) {
    int o = rgCreate("fxaa", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rs);
    RGPass& p = rgAddPass("fxaa", 5);
    p.colors = {rgAtt(o, RG_DONTCARE)}; p.reads = {cur};
    p.exec = fullscreen(R.pFxaa, cur, -1, -1, -1);
    cur = o;
  }
  bool statsDone = false;
  // Between the optics and the sensor, in the order the light goes through them:
  //   shutter     motion blur + rolling shutter integrate the image the lens forms, so they come before anything
  //               fixed to the camera (dirt on the front element doesn't smear when the camera turns)
  //   lens glare  the front element's surface (simulated), bloom and halation: all scattered light, from one shared
  //               blur pyramid, before the sensor clips it
  //   stats       the camera meters / focuses on what reaches the sensor
  auto addStats = [&]() {
    statsDone = true;
    if (camShutterOn()) {
      int sh = rgCreate("shutter", HDR_FMT);
      RGPass& p = rgAddPass("shutter", 8);
      p.colors = {rgAtt(sh, RG_DONTCARE)}; p.reads = {cur, velCur};
      p.exec = fullscreen(R.pShutter, cur, -1, velCur, -1);
      cur = sh;
    }
    int surfT = -1;
    if (dirtRun) {   // the lens surface simulation: last frame's state -> this frame's (env.h)
      int rd = rgImport("lens surface a", R.lensMap[ENV.parity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
      int wr = rgImport("lens surface b", R.lensMap[1 - ENV.parity].view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
      for (int t : {rd, wr}) { RG.tex[t].w = R.mapW; RG.tex[t].h = R.mapH; }
      ENV.parity = 1 - ENV.parity;
      RGPass& p = rgAddPass("lens surface", 7);
      p.colors = {rgAtt(wr, RG_DONTCARE)};
      if (!lensReset) p.reads = {rd};
      p.exec = fullscreen(R.pLensSim, lensReset ? -1 : rd, -1, -1, -1);
      surfT = wr;
    }
    if (dirtRun || glareBloom) {   // the point spread pyramid (down, then summed back up), then the glare composite
      static const char* DN[8] = {"bloom 1/2", "bloom 1/4", "bloom 1/8", "bloom 1/16", "bloom 1/32", "bloom 1/64", "bloom 1/128", "bloom 1/256"};
      static const char* UN[8] = {"bloom up 1/2", "bloom up 1/4", "bloom up 1/8", "bloom up 1/16", "bloom up 1/32", "bloom up 1/64", "bloom up 1/128", ""};
      int n = (int)clampf(CV(bloom_levels), 2.f, 8.f), down[8], prev = cur;
      for (int i = 0; i < n; i++) {
        down[i] = rgCreate(DN[i], HDR_FMT, VK_SAMPLE_COUNT_1_BIT, 1.f / (float)(2 << i));
        RGPass& p = rgAddPass(DN[i], 7);
        p.colors = {rgAtt(down[i], RG_DONTCARE)}; p.reads = {prev};
        p.exec = fullscreen(i == 0 ? R.pBloomPre : R.pBloomDown, prev, -1, -1, -1);
        prev = down[i];
      }
      int upT = down[n - 1];
      for (int i = n - 2; i >= 0; i--) {
        int o = rgCreate(UN[i], HDR_FMT, VK_SAMPLE_COUNT_1_BIT, 1.f / (float)(2 << i));
        RGPass& p = rgAddPass(UN[i], 7);
        p.colors = {rgAtt(o, RG_DONTCARE)}; p.reads = {upT, down[i]};
        p.exec = fullscreen(R.pBloomUp, upT, -1, -1, down[i]);
        upT = o;
      }
      int out = rgCreate("lens glare", HDR_FMT);
      RGPass& p = rgAddPass("lens glare", 7);
      p.colors = {rgAtt(out, RG_DONTCARE)}; p.reads = {cur, down[1], upT};
      if (surfT >= 0) p.reads.push_back(surfT);
      p.exec = fullscreen(R.pLensDirt, cur, surfT, down[1], upT);
      cur = out;
      if (streakOn() || smearOn()) {   // look.h: anamorphic streaks, CCD smear (streak.frag chains at 1/4 res)
        float tx = 4.f / R.ext.width, ty = 4.f / R.ext.height;   // one 1/4 res texel in UV
        auto chain = [&](const char* const nm[3], bool vert) {
          int in = down[1];
          for (int s = 0; s < 3; s++) {
            int o = rgCreate(nm[s], HDR_FMT, VK_SAMPLE_COUNT_1_BIT, 0.25f);
            RGPass& q = rgAddPass(nm[s], 7);
            q.colors = {rgAtt(o, RG_DONTCARE)}; q.reads = {in};
            auto base = fullscreen(R.pStreak, in, -1, -1, -1);
            float st = s == 0 ? 1.f : s == 1 ? 9.f : 81.f;
            float pc[4] = {vert ? 0.f : tx * st, vert ? ty * st : 0.f, vert ? 1.f : 0.f, 0.f};
            q.exec = [base, pc](VkCommandBuffer cb, const RGPass& rp) {
              vkCmdPushConstants(cb, R.plPost, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, pc);
              base(cb, rp);
            };
            in = o;
          }
          return in;
        };
        static const char* SN[3] = {"streak 1", "streak 2", "streak 3"};
        static const char* MN[3] = {"smear 1", "smear 2", "smear 3"};
        int st = streakOn() ? chain(SN, false) : -1, sm = smearOn() ? chain(MN, true) : -1;
        int o = rgCreate("streaks", HDR_FMT);
        RGPass& q = rgAddPass("streaks", 7);
        q.colors = {rgAtt(o, RG_DONTCARE)}; q.reads = {cur};
        if (st >= 0) q.reads.push_back(st);
        if (sm >= 0) q.reads.push_back(sm);
        q.exec = fullscreen(R.pStreakApply, cur, st, sm, -1);
        cur = o;
      }
    }
    // the camera's measurements of the image on the sensor: a 32x20 RGBA32F grid copied back to the CPU
    int st = rgCreateSized("camera stats", VK_FORMAT_R32G32B32A32_SFLOAT, CAM_STATS_W, CAM_STATS_H);
    RGPass& p = rgAddPass("camera stats", 8);
    p.colors = {rgAtt(st, RG_DONTCARE)}; p.reads = {cur, depthCur};
    p.sideEffect = true; p.readback = f.stats;
    p.exec = fullscreen(R.pStats, cur, depthCur, -1, -1);
    f.statsPending = true;
  };
  for (auto& fx : POST_FX) {
    if (!statsDone && fx.stage >= 8) addStats();
    if (cv[fx.cvar] < 0.5f) continue;
    if (fx.kind == FX_DIP) {   // tone curve -> sharpening (bloom + halation were applied before the sensor)
      int d = rgCreate("dip", HDR_FMT);
      {
        RGPass& p = rgAddPass("dip", fx.stage);
        p.colors = {rgAtt(d, RG_DONTCARE)}; p.reads = {cur};
        p.exec = fullscreen(fx.pipe, cur, -1, -1, -1);
      }
      cur = d;
      if (sharpenOn()) {
        int s = rgCreate("sharpen", HDR_FMT);
        RGPass& p = rgAddPass("sharpen", fx.stage);
        p.colors = {rgAtt(s, RG_DONTCARE)}; p.reads = {cur};
        p.exec = fullscreen(R.pSharpen, cur, -1, -1, -1);
        cur = s;
      }
      continue;
    }
    if (fx.kind == FX_CODEC) {   // encoder -> decoder; the decoded frame is kept as the next frame's reference
      if (!codecRun) continue;
      const VkFormat F32 = VK_FORMAT_R32G32B32A32_SFLOAT;
      int hist = rgImport("codec reference", R.codecHist.view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
      int hr = CODEC.histOk ? hist : -1;
      auto step = [&](const char* name, VkPipeline pipe, VkFormat fmt, int in, bool pred) {
        int o = rgCreate(name, fmt);
        RGPass& p = rgAddPass(name, fx.stage);
        p.colors = {rgAtt(o, RG_DONTCARE)}; p.reads = {in};
        if (pred) { p.reads.push_back(velCur); if (hr >= 0) p.reads.push_back(hr); }
        p.exec = fullscreen(pipe, in, -1, pred ? velCur : -1, pred ? hr : -1);
        return o;
      };
      int res = step("codec encode", R.pCodecEnc, F32, cur, true);
      int dr = step("codec dct rows", R.pDctR, F32, res, false);
      int dc = step("codec dct cols", R.pDctC, F32, dr, false);
      int ic = step("codec idct cols", R.pIdctC, F32, dc, false);
      int ir = step("codec idct rows", R.pIdctR, F32, ic, true);
      int dec = step("codec decode", R.pCodecDec, HDR_FMT, ir, false);
      {
        RGPass& p = rgAddPass("codec reference", fx.stage);
        p.colors = {rgAtt(hist, RG_DONTCARE)}; p.reads = {dec};
        p.exec = fullscreen(R.pCopy, dec, -1, -1, -1);
      }
      R.histOk = true;
      cur = dec;
      if (CV(codec_debug) > 0.5f) {
        int v = rgCreate("codec view", HDR_FMT);
        RGPass& p = rgAddPass("codec view", fx.stage);
        p.colors = {rgAtt(v, RG_DONTCARE)}; p.reads = {dec, ir};
        p.exec = fullscreen(R.pCodecView, dec, -1, -1, ir);
        cur = v;
      }
      continue;
    }
    if (fx.kind == FX_DOF) {   // depth of field: CoC + downsample -> gather blur, both at lens_dof_res -> composite
      if (camDofOn()) {        // (the dirty front element follows the shutter, in addStats)
      float dr = CV(lens_dof_res);
      int coc = rgCreate("dof coc", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, dr), blr = rgCreate("dof blur", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, dr);
      int out = rgCreate(fx.name, HDR_FMT);
      {
        RGPass& p = rgAddPass("dof coc", fx.stage);
        p.colors = {rgAtt(coc, RG_DONTCARE)}; p.reads = {cur, depthCur};
        p.exec = fullscreen(R.pDofCoc, cur, depthCur, -1, -1);
      }
      {
        RGPass& p = rgAddPass("dof blur", fx.stage);
        p.colors = {rgAtt(blr, RG_DONTCARE)}; p.reads = {coc};
        p.exec = fullscreen(R.pDofBlur, coc, -1, -1, -1);
      }
      {
        RGPass& p = rgAddPass("dof", fx.stage);
        p.colors = {rgAtt(out, RG_DONTCARE)}; p.reads = {cur, depthCur, blr};
        p.exec = fullscreen(fx.pipe, cur, depthCur, -1, blr);
      }
      cur = out;
      }
      continue;
    }
    if (fx.kind == FX_SENSOR) {   // photosites (at sensor_res) -> demosaic -> optional debug view (shutter: addStats)
      float ss = gSensor.res;
      int raw = -1, out;
      if (gSensor.cfa) {
        raw = rgCreate("sensor raw", LDEPTH_FMT, VK_SAMPLE_COUNT_1_BIT, ss);
        out = rgCreate("demosaic", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, ss);
        {
          RGPass& p = rgAddPass("sensor", fx.stage);
          p.colors = {rgAtt(raw, RG_DONTCARE)}; p.reads = {cur};
          p.exec = fullscreen(R.pSensorRaw, cur, -1, -1, -1);
        }
        {
          RGPass& p = rgAddPass("demosaic", fx.stage);
          p.colors = {rgAtt(out, RG_DONTCARE)}; p.reads = {raw};
          p.exec = fullscreen(R.pDemosaic, raw, -1, -1, -1);
        }
      } else {
        out = rgCreate("sensor", HDR_FMT, VK_SAMPLE_COUNT_1_BIT, ss);
        RGPass& p = rgAddPass("sensor", fx.stage);
        p.colors = {rgAtt(out, RG_DONTCARE)}; p.reads = {cur};
        p.exec = fullscreen(fx.pipe, cur, -1, -1, -1);
      }
      if (gSensor.debug > 0.5f) {
        int view = rgCreate("sensor view", HDR_FMT);
        RGPass& p = rgAddPass("sensor view", fx.stage);
        p.colors = {rgAtt(view, RG_DONTCARE)};
        p.reads = {out, cur};
        if (raw >= 0) p.reads.push_back(raw);
        p.exec = fullscreen(R.pSensorView, out, raw, -1, cur);
        out = view;
      }
      cur = out;
      continue;
    }
    int out = rgCreate(fx.name, HDR_FMT);
    {
      RGPass& p = rgAddPass(fx.name, fx.stage);
      p.colors = {rgAtt(out, RG_DONTCARE)};
      p.reads = {cur};
      int d = -1, v = -1, h = -1;
      if (fx.reads & PR_DEPTH) { d = depthCur; p.reads.push_back(depthCur); }
      if (fx.reads & PR_VEL) { v = velCur; p.reads.push_back(velCur); }
      if (fx.reads & PR_HDR) { h = hdr; p.reads.push_back(hdr); }
      p.exec = fullscreen(fx.pipe, cur, d, v, h);
    }
    cur = out;
    if (fx.kind == FX_WARP) {   // depth and velocity through the same lens, for whoever reads them later
      int dW = rgCreate("lens depth", LDEPTH_FMT), vW = rgCreate("lens velocity", VEL_FMT);
      {
        RGPass& p = rgAddPass("lens depth", fx.stage);
        p.colors = {rgAtt(dW, RG_DONTCARE)}; p.reads = {depthCur};
        p.exec = fullscreen(R.pLensDepth, -1, depthCur, -1, -1);
      }
      {
        RGPass& p = rgAddPass("lens velocity", fx.stage);
        p.colors = {rgAtt(vW, RG_DONTCARE)}; p.reads = {velCur};
        p.exec = fullscreen(R.pLensVel, -1, -1, velCur, -1);
      }
      depthCur = dW; velCur = vW;
    }
  }
  if (!statsDone) addStats();
  if (lookOn() && showBuf == 0) {   // stage 12: the recording medium (look.h); look_fps holds frames in "look hold"
    if (LOOK.holdW != R.ext.width || LOOK.holdH != R.ext.height) {
      makePersistent(LOOK.hold, HDR_FMT, R.ext.width, R.ext.height);
      LOOK.holdW = R.ext.width; LOOK.holdH = R.ext.height; LOOK.holdOk = false;
    }
    int hold = rgImport("look hold", LOOK.hold.view, HDR_FMT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    bool holdUse = CV(look_fps) > 0.5f;
    if (!holdUse || LOOK.newFrame || !LOOK.holdOk) {
      int lo = rgCreate("look", HDR_FMT);
      {
        RGPass& p = rgAddPass("look", 12);
        p.colors = {rgAtt(lo, RG_DONTCARE)}; p.reads = {cur, velCur};
        p.exec = fullscreen(R.pLook, cur, -1, velCur, -1);
      }
      if (holdUse) {
        RGPass& p = rgAddPass("look hold", 12);
        p.colors = {rgAtt(hold, RG_DONTCARE)}; p.reads = {lo};
        p.exec = fullscreen(R.pCopy, lo, -1, -1, -1);
        LOOK.holdOk = true;
      }
      cur = lo;
    } else cur = hold;
  } else LOOK.holdOk = false;
  if (showBuf > 0) {   // debug: a buffer straight to the screen (the post chain above gets culled)
    RGPass& p = rgAddPass("buffer view", 12);
    p.colors = {rgAtt(back, RG_DONTCARE)};
    if (showBuf == 1) { p.reads = {depthCur}; p.exec = fullscreen(R.pBufView, -1, depthCur, -1, -1); }
    else if (showBuf == 2) { p.reads = {velCur}; p.exec = fullscreen(R.pBufView, -1, -1, velCur, -1); }
    else { p.reads = {hdr}; p.exec = fullscreen(R.pBufView, -1, -1, -1, hdr); }
  } else {             // stage 12: grade and output into the swapchain image
    RGPass& p = rgAddPass("grade", 12);
    p.colors = {rgAtt(back, RG_DONTCARE)};
    p.reads = {cur};
    p.exec = fullscreen(R.pGrade, cur, -1, -1, -1);
  }
  {  // the UI, on top of the finished picture
    RGPass& p = rgAddPass("ui", 0);
    p.colors = {rgAtt(back, RG_LOAD)};
    p.sideEffect = true;
    p.exec = [&](VkCommandBuffer cb, const RGPass&) {
      if (ui.empty()) return;
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pUI);
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &f.ds, 0, 0);
      VkDeviceSize off = 0;
      vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
      vkCmdDraw(cb, (u32)ui.size(), 1, 0, 0);
    };
  }
  rgCompile();

  VkCommandBuffer cb = f.cb;
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VKC(vkBeginCommandBuffer(cb, &bi));
  if (V.timestamps) vkCmdResetQueryPool(cb, f.qp, 0, MAXTS);
  f.nts = rgExecute(cb, V.timestamps ? f.qp : 0, MAXTS, f.tsStage, f.tsName);
  bool cap = shotWant && R.canCapture;
  if (cap) {   // --shots: copy the finished frame (UI included) into a host buffer
    VkDeviceSize sz = (VkDeviceSize)R.ext.width * R.ext.height * 4;
    if (sz != R.capSize) {
      if (R.capBuf) { vkDestroyBuffer(V.dev, R.capBuf, 0); vkFreeMemory(V.dev, R.capMem, 0); }
      makeBuffer(sz, VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &R.capBuf, &R.capMem);
      VKC(vkMapMemory(V.dev, R.capMem, 0, VK_WHOLE_SIZE, 0, (void**)&R.capMap));
      R.capSize = sz;
    }
    VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = R.imgs[idx]; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
    VkBufferImageCopy rc = {};
    rc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    rc.imageExtent = {R.ext.width, R.ext.height, 1};
    vkCmdCopyImageToBuffer(cb, R.imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, R.capBuf, 1, &rc);
    b.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; b.dstAccessMask = 0;
    b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, 0, 0, 0, 1, &b);
  }
  VKC(vkEndCommandBuffer(cb));

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(V.q, 1, &si, f.fence));
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(V.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi = (R.fi + 1) % NFRAMES;
  if (cap) {
    vkQueueWaitIdle(V.q);
    u32 w = R.ext.width, h = R.ext.height;
    std::vector<u8> rgb((size_t)w * h * 3);
    bool bgr = R.fmt == VK_FORMAT_B8G8R8A8_SRGB;
    for (size_t i = 0; i < (size_t)w * h; i++) {
      const u8* s = R.capMap + i * 4;
      rgb[i * 3 + 0] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2];
    }
    writePng(shotPath.c_str(), (int)w, (int)h, 3, rgb.data());
    shotRgb.swap(rgb); shotW = (int)w; shotH = (int)h;
    shotWant = false;
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Window
static void setCapture(bool on) {
  if (on == captured) return;
  captured = on;
  if (on) {
    RECT rc; GetClientRect(hwnd, &rc);
    POINT a = {rc.left, rc.top}, b = {rc.right, rc.bottom};
    ClientToScreen(hwnd, &a); ClientToScreen(hwnd, &b);
    RECT clip = {a.x, a.y, b.x, b.y};
    ClipCursor(&clip);
    while (ShowCursor(FALSE) >= 0) {}
  } else {
    ClipCursor(0);
    while (ShowCursor(TRUE) < 0) {}
    memset(keys, 0, sizeof keys);
  }
}

// While the pointer is hidden it stays inside the window. Checked every frame: Windows drops the lock whenever another
// window pops up.
static void keepPointer(HWND w, bool hidden) {
  static bool on = false;
  if (GetForegroundWindow() != w || IsIconic(w)) hidden = false;
  if (!hidden) { if (on) ClipCursor(0); on = false; return; }
  RECT r, c; GetClientRect(w, &r); MapWindowPoints(w, 0, (POINT*)&r, 2);
  if (!on || !GetClipCursor(&c) || !EqualRect(&c, &r)) ClipCursor(&r);
  on = true;
}

static void applyWindowMode() {
  if (fullscreen) {
    GetWindowRect(hwnd, &winRect);
    MONITORINFO mi = {sizeof mi};
    GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi);
    SetWindowLongPtr(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowPos(hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  } else {
    SetWindowLongPtr(hwnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
    SetWindowPos(hwnd, HWND_NOTOPMOST, winRect.left, winRect.top, winRect.right - winRect.left, winRect.bottom - winRect.top,
                 SWP_FRAMECHANGED | SWP_SHOWWINDOW);
  }
  R.dirty = true;
  if (captured) { setCapture(false); setCapture(true); }
}

static void toggleConsole() {
  con.open = !con.open;
  if (con.open) { setCapture(false); con.openedAt = nowMs(); }
  else { setCapture(true); if (cvDirty) cvSave(); }
}
// m = a category menu (F keys), -1 = the full console (`). The same key again closes it; another switches.
static void openMenu(int m) {
  if (con.open && con.menu == m) { toggleConsole(); return; }
  if (con.menu != m) { con.scroll = 0; con.drag = -1; }
  con.menu = m;
  if (!con.open) toggleConsole();
}

static LRESULT CALLBACK wndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
  case WM_INPUT: {
    RAWINPUT ri; UINT sz = sizeof ri;
    if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE) {
      if (captured && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
        const float rad = 0.022f * 3.14159265f / 180.f * CV(sens);
        gYaw -= ri.data.mouse.lLastX * rad;
        if (gYaw > 3.14159265f) gYaw -= 6.2831853f;
        if (gYaw < -3.14159265f) gYaw += 6.2831853f;
        gPitch = clampf(gPitch - ri.data.mouse.lLastY * rad, -1.55f, 1.55f);
      }
    }
    return DefWindowProc(h, msg, wp, lp);
  }
  case WM_MOUSEMOVE: mouse.x = (float)(short)LOWORD(lp); mouse.y = (float)(short)HIWORD(lp); return 0;
  case WM_LBUTTONDOWN:
    mouse.x = (float)(short)LOWORD(lp); mouse.y = (float)(short)HIWORD(lp);
    if (con.open) { mouse.down = mouse.pressed = true; SetCapture(h); }
    else if (!captured) setCapture(true);
    return 0;
  case WM_LBUTTONUP: mouse.down = false; ReleaseCapture(); return 0;
  case WM_RBUTTONDOWN: if (con.open) mouse.rpressed = true; return 0;
  case WM_MOUSEWHEEL: if (con.open) mouse.wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA; return 0;
  case WM_CHAR: if (con.open && con.menu < 0) conChar((unsigned)wp); return 0;
  case WM_KEYDOWN: case WM_SYSKEYDOWN: {
    int menu = menuFromKey(wp, (GetKeyState(VK_SHIFT) & 0x8000) != 0, (GetKeyState(VK_CONTROL) & 0x8000) != 0);
    if (wp == VK_OEM_3) { if (!(lp & (1 << 30))) openMenu(-1); }
    else if (menu >= 0) { if (!(lp & (1 << 30))) openMenu(menu); }
    else if (wp == VK_ESCAPE) { if (con.open) toggleConsole(); setCapture(false); }
    else if (wp == 'Q' && (GetKeyState(VK_CONTROL) & 0x8000)) running = false;
    else if (wp == VK_F11 || (wp == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { cvSet(CV_display_mode, fullscreen ? 0.f : 1.f); }
    else if (con.open && con.menu < 0) conKey(wp);
    else if (presetCatFromKey(wp) >= 0) { if (!(lp & (1 << 30))) presetKey(presetCatFromKey(wp)); }   // camera presets (look.h)
    else if (wp == VK_BACK) { if (!(lp & (1 << 30))) presetApply(-1); }
    else if (wp == VK_OEM_4 || wp == VK_OEM_6) { if (!(lp & (1 << 30))) rigPresetStep(wp == VK_OEM_6 ? 1 : -1); }   // [ ] rig presets
  }
    if (wp < 256 && !con.open) keys[wp] = true;
    if (msg == WM_SYSKEYDOWN && wp != VK_F4) return 0;
    break;
  case WM_KEYUP: case WM_SYSKEYUP: if (wp < 256) keys[wp] = false; return 0;
  case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) setCapture(false); return 0;
  case WM_KILLFOCUS: setCapture(false); return 0;
  case WM_SIZE: minimized = wp == SIZE_MINIMIZED; R.dirty = true; if (captured) { setCapture(false); setCapture(true); } return 0;
  case WM_ERASEBKGND: return 1;
  case WM_CLOSE: case WM_DESTROY: running = false; return 0;
  }
  return DefWindowProc(h, msg, wp, lp);
}

static void onCvar(int id) {
  if (id == CV_vsync) R.dirty = true;
  if (id == CV_display_mode && hwnd && !gShots && fullscreen != (CV(display_mode) > 0.5f)) { fullscreen = !fullscreen; applyWindowMode(); }
  videoOnCvar(id);
  lensOnCvar(id);
  sensorOnCvar(id);
  if (id == CV_af_mode || id == CV_lens_min_focus) camRefocus();
  codecOnCvar(id);
  rigOnCvar(id);
}

// build check (build.bat runs "touchgrass.exe --fontdump", no window): the UI font as the game draws it, 4x, into
// obj\font_preview.png, and its metrics into obj\font_info.txt
static void fontDump() {
  fontBuild();
  const char* lines[] = {"SETTINGS  drag, wheel to nudge, right click resets", "grass_length   0.12   F1 GRASS  SHIFT+F2 CLOUDS",
                         "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"};
  const int NL = 5, S = 4, LH = uiLineH();
  int w = 4, h = NL * LH + 4;
  for (auto l : lines) { int x = 0; for (const char* p = l; *p; p++) x += FI.adv[(u8)*p - 32]; w = tmax(w, x + 4); }
  std::vector<u8> img((size_t)w * S * h * S, 24);
  for (int li = 0; li < NL; li++) {
    int x0 = 2, y0 = 2 + li * LH - FI.top + 1;
    for (const char* p = lines[li]; *p; p++) {
      int c = (u8)*p - 32, cx = (c % 16) * FA_CELL, cy = (c / 16) * FA_CELL;
      for (int y = 0; y < FI.h + 2; y++) for (int x = 0; x < FI.adv[c]; x++) {
        if (!fontAtlas[(cy + y) * FA_W + cx + x]) continue;
        int X = x0 + x, Y = y0 + y;
        if (X < 0 || Y < 0 || X >= w || Y >= h) continue;
        for (int sy = 0; sy < S; sy++) for (int sx = 0; sx < S; sx++) img[(size_t)(Y * S + sy) * w * S + X * S + sx] = 255;
      }
      x0 += FI.adv[c];
    }
  }
  // PNG, 8-bit grey, stored (uncompressed) deflate
  int W = w * S, H = h * S;
  std::vector<u8> raw;
  for (int y = 0; y < H; y++) { raw.push_back(0); raw.insert(raw.end(), img.begin() + (size_t)y * W, img.begin() + (size_t)(y + 1) * W); }
  std::vector<u8> z = {0x78, 0x01};
  for (size_t o = 0; o < raw.size(); o += 65535) {
    size_t n = tmin((size_t)65535, raw.size() - o);
    z.push_back(o + n == raw.size() ? 1 : 0); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
    z.insert(z.end(), raw.begin() + o, raw.begin() + o + n);
  }
  u32 a = 1, b = 0;
  for (u8 c : raw) { a = (a + c) % 65521; b = (b + a) % 65521; }
  u32 ad = b << 16 | a;
  for (int i = 3; i >= 0; i--) z.push_back((ad >> (i * 8)) & 255);
  static u32 crcT[256];
  for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; crcT[n] = c; }
  FILE* f = fopen("obj\\font_preview.png", "wb");
  if (!f) return;
  auto be = [&](u32 v) { u8 q[4] = {(u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v}; fwrite(q, 1, 4, f); };
  auto chunk = [&](const char* t, const std::vector<u8>& d) {
    be((u32)d.size()); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f);
    u32 c = 0xFFFFFFFFu;
    for (int i = 0; i < 4; i++) c = crcT[(c ^ (u8)t[i]) & 255] ^ (c >> 8);
    for (u8 v : d) c = crcT[(c ^ v) & 255] ^ (c >> 8);
    be(c ^ 0xFFFFFFFFu);
  };
  const u8 sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  fwrite(sig, 1, 8, f);
  std::vector<u8> ih = {(u8)(W >> 24), (u8)(W >> 16), (u8)(W >> 8), (u8)W, (u8)(H >> 24), (u8)(H >> 16), (u8)(H >> 8), (u8)H, 8, 0, 0, 0, 0};
  chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {});
  fclose(f);
  if (FILE* t = fopen("obj\\font_info.txt", "w")) {
    fprintf(t, "cell height %d, cap top %d, baseline %d, cap height %d, line height %d, adv H %d i %d M %d\n", FI.h, FI.top, FI.base,
            FI.base - FI.top, uiLineH(), FI.adv['H' - 32], FI.adv['i' - 32], FI.adv['M' - 32]);
    fclose(t);
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Test mode (build.bat runs "touchgrass.exe --shots" when obj\shots.txt has lines): renders into a window that is
// never shown (no focus taken, no input read: the PC stays the user's) and saves a frame per line to
// obj\shots\<name>.png, plus obj\shots\log.txt (average fps, GPU ms per pass, anything the console printed).
// A line: <name> <settings...>, settings as in presets ("cvar value" pairs), plus
//   preset N    apply camera preset N (1 = the first, as "presets" lists them)
//   yaw D / pitch D   where the player looks (degrees)     walk S   walk forward at S (0..1) the whole time
//   warm MS     how long to run before the frame is taken (default 2500; auto exposure, AF, history settle)
static DWORD WINAPI shotWatchdog(LPVOID) { Sleep(15 * 60 * 1000); ExitProcess(3); return 0; }
static void runShots() {
  CreateDirectoryA("obj", 0); CreateDirectoryA("obj\\shots", 0);
  FILE* in = fopen("obj\\shots.txt", "r");
  if (!in) return;
  FILE* log = fopen("obj\\shots\\log.txt", "w");
  // contact sheets: every shot at a quarter size, 4 x 3 per sheet (obj\shots\sheet_N.png, ~4.7 MB each)
  const int SC = 4, SR = 3, TW = 480, TH = 270, SW = SC * TW, SH = SR * TH;
  std::vector<u8> sheet((size_t)SW * SH * 3, 0);
  int slot = 0, sheetNo = 0;
  auto flushSheet = [&]() {
    if (!slot) return;
    char p[64]; snprintf(p, sizeof p, "obj\\shots\\sheet_%d.png", ++sheetNo);
    writePng(p, SW, (slot + SC - 1) / SC * TH, 3, sheet.data());
    std::fill(sheet.begin(), sheet.end(), (u8)0); slot = 0;
  };
  char line[2048];
  while (fgets(line, sizeof line, in) && running) {
    char name[96];
    int n0 = 0;
    if (sscanf(line, "%95s%n", name, &n0) != 1 || name[0] == '#') continue;
    for (int i = 0; i < CV_COUNT; i++) cvSet(i, CVDEF[i].def);
    presetCur = -1; presetSavedTime = -2.f;
    resetGame();
    RIG = RigState(); MOUNT.anchored = false;
    shotInput = false; memset(keys, 0, sizeof keys);
    cv[CV_rig_mode] = CVDEF[CV_rig_mode].def;
    rigApplyProfile((int)cv[CV_rig_mode]); CAM.init = false; LOOK.holdOk = false;
    float walk = 0.f, turn = 0.f; double warm = 2500;
    const char* s = line + n0;
    char k[64]; float v; int n = 0;
    con.log.clear();
    size_t logStart = 0;
    while (sscanf(s, "%63s %f%n", k, &v, &n) == 2) {
      if (!strcmp(k, "preset")) presetApply((int)v - 1);
      else if (!strcmp(k, "yaw")) gYaw = v * 3.14159265f / 180.f;
      else if (!strcmp(k, "pitch")) gPitch = v * 3.14159265f / 180.f;
      else if (!strcmp(k, "walk")) walk = v;
      else if (!strcmp(k, "turn")) turn = v;   // keep turning at v degrees a second
      else if (!strcmp(k, "run")) { shotInput = true; keys['W'] = v > 0.f; }                          // hold W
      else if (!strcmp(k, "crouch")) { shotInput = true; keys['C'] = v > 0.f; }
      else if (!strcmp(k, "walkkey")) { shotInput = true; keys['W'] = v > 0.f; keys[VK_MENU] = v > 0.f; }   // hold W + Alt
      else if (!strcmp(k, "sprint")) { shotInput = true; keys['W'] = v > 0.f; keys[VK_SHIFT] = v > 0.f; }   // hold W + Shift
      else if (!strcmp(k, "warm")) warm = v;
      else { int id = cvFind(k); if (id < 0) conPrint("shots: no cvar %s", k); else cvSet(id, v); }
      s += n;
    }
    if (presetCur >= 0) {
      char b[128];
      snprintf(b, sizeof b, "%c %s: %s", PRESET_KEY[PRESETS[presetCur].cat], PRESET_CAT[PRESETS[presetCur].cat], PRESETS[presetCur].name);
      shotLabel = b;
    } else shotLabel = name;
    presetToastUntil = 0;
    double t0 = nowMs();
    int frames = 0;
    // the rig's motion (camrig.h), measured after the first half second: RMS / peak of its angles (deg) and offset (cm)
    double ss[4] = {0, 0, 0, 0}; float pk[4] = {0, 0, 0, 0}; int ns = 0; bool nan = false;
    float vlo = 1e9f, vhi = -1e9f, llo = 1e9f, lhi = -1e9f, spdSum = 0; u32 step0 = 0; double tStep0 = 0;
    double tPrev = nowMs();
    while (nowMs() - t0 < warm && running) {
      double tn = nowMs(); float fdt = (float)((tn - tPrev) / 1000.0); tPrev = tn;
      if (turn != 0.f) gYaw += turn * 3.14159265f / 180.f * fdt;
      if (walk > 0.f) { P[me].v[0] = sinf(gYaw) * walk * CV(move_speed); P[me].v[2] = cosf(gYaw) * walk * CV(move_speed); }
      pumpMessages();
      renderFrame();
      frames++;
      if (nowMs() - t0 > 500) {
        float m[4] = {RIG.ang[0] * 57.3f, RIG.ang[1] * 57.3f, RIG.ang[2] * 57.3f,
                      sqrtf(RIG.off[0] * RIG.off[0] + RIG.off[1] * RIG.off[1] + RIG.off[2] * RIG.off[2]) * 100.f};
        for (int i = 0; i < 4; i++) { if (m[i] != m[i]) nan = true; ss[i] += m[i] * m[i]; pk[i] = tmax(pk[i], fabsf(m[i])); }
        if (!ns) { step0 = RIG.stepN; tStep0 = nowMs(); }
        float lat = RIG.off[0] * cosf(gYaw) - RIG.off[2] * sinf(gYaw);
        vlo = tmin(vlo, RIG.off[1]); vhi = tmax(vhi, RIG.off[1]); llo = tmin(llo, lat); lhi = tmax(lhi, lat);
        spdSum += sqrtf(P[me].v[0] * P[me].v[0] + P[me].v[2] * P[me].v[2]);
        ns++;
      }
    }
    if (log && ns) {
      fprintf(log, "   rig %s: yaw rms %.3f pk %.3f | pitch rms %.3f pk %.3f | roll rms %.3f pk %.3f deg | offset rms %.2f pk %.2f cm | winded %.2f%s\n",
              rigName(), sqrt(ss[0] / ns), pk[0], sqrt(ss[1] / ns), pk[1], sqrt(ss[2] / ns), pk[2], sqrt(ss[3] / ns), pk[3], RIG.exert,
              nan ? "  NaN!" : "");
      double st = (nowMs() - tStep0) / 1000.0;
      fprintf(log, "   gait: speed %.2f m/s, %.2f steps/s, bob up/down %.1f cm, side %.1f cm, run blend %.2f\n", spdSum / ns,
              st > 0 ? (RIG.stepN - step0) / st : 0.0, (vhi - vlo) * 100.f, (lhi - llo) * 100.f, RIG.runW);
    }
    double el = nowMs() - t0;
    shotPath = std::string("obj\\shots\\") + name + ".png";
    shotW = 0;
    shotWant = true;
    for (int tries = 0; tries < 20 && shotWant && running; tries++) renderFrame();
    if (log) {
      fprintf(log, "%s: %s, %.0f fps over %.1f s, look %s\n", name, shotWant ? "NO FRAME" : "ok", frames * 1000.0 / tmax(el, 1.0), el / 1000.0,
              presetName());
      std::string pm = "   GPU ms:";
      double tot = 0;
      for (auto& p : passMs) { char b[64]; snprintf(b, sizeof b, " %s %.2f", p.first.c_str(), p.second); pm += b; tot += p.second; }
      fprintf(log, "   GPU total %.2f ms\n%s\n", tot, pm.c_str());
      for (size_t i = logStart; i < con.log.size(); i++) fprintf(log, "   console: %s\n", con.log[i].c_str());
      fflush(log);
    }
    if (!shotWant && shotW > 0) {   // box-filter the frame into the sheet
      int ox = slot % SC * TW, oy = slot / SC * TH;
      for (int y = 0; y < TH; y++)
        for (int x = 0; x < TW; x++) {
          int x0 = x * shotW / TW, x1 = tmax(x0 + 1, (x + 1) * shotW / TW), y0 = y * shotH / TH, y1 = tmax(y0 + 1, (y + 1) * shotH / TH);
          u32 acc[3] = {0, 0, 0}, cnt = 0;
          for (int yy = y0; yy < y1; yy++)
            for (int xx = x0; xx < x1; xx++) { const u8* p = &shotRgb[((size_t)yy * shotW + xx) * 3]; acc[0] += p[0]; acc[1] += p[1]; acc[2] += p[2]; cnt++; }
          u8* d = &sheet[((size_t)(oy + y) * SW + ox + x) * 3];
          for (int c = 0; c < 3; c++) d[c] = (u8)(acc[c] / cnt);
        }
      if (++slot == SC * SR) flushSheet();
    }
    shotWant = false;
  }
  flushSheet();
  fclose(in);
  if (log) fclose(log);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  {  // run from the exe's folder so touchgrass.cfg sits next to it
    char path[MAX_PATH]; GetModuleFileNameA(0, path, MAX_PATH);
    char* sl = strrchr(path, '\\'); if (sl) { *sl = 0; SetCurrentDirectoryA(path); }
  }
  if (strstr(GetCommandLineA(), "--fontdump")) { fontDump(); return 0; }
  bool shots = strstr(GetCommandLineA(), "--shots") != 0;
  QueryPerformanceFrequency(&qpf);
  timeBeginPeriod(1);
  SetProcessDPIAware();
  if (shots) { for (int i = 0; i < CV_COUNT; i++) cv[i] = CVDEF[i].def; CreateThread(0, 0, shotWatchdog, 0, 0, 0); }   // never the user's cfg
  else cvLoad();
  fullscreen = CV(display_mode) > 0.5f;
  menusBuild();
  cvChanged = onCvar;
  conSpawnBot = spawnBot;
  conPipeline = printPipeline;
  conGraph = printGraph;
  conLens = printLens;
  conSensor = printSensor;
  conCamera = printCamera;
  conRefocus = camRefocus;
  conImage = printImage;
  conWipe = envWipe;
  conChill = envChill;
  conWeather = printWeather;
  conSky = printSky;
  conPreset = presetCommand;
  fontBuild();
  conPrint("touch grass. Type help, or drag the sliders on the right.");
  conPrint("Settings save to touchgrass.cfg when the console closes.");

  WNDCLASSA wc = {};
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "touchgrass";
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  if (shots) {   // a window that's never shown: no focus, no input, nothing on the user's screen
    fullscreen = false; gShots = true;
    hwnd = CreateWindowExA(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, "touchgrass", "touch grass test", WS_POPUP, 0, 0, 1280, 720, 0, 0, hi, 0);
    rendererInit(hi);
    gT0 = gSimClock = nowMs();
    runShots();
    if (V.dev) vkDeviceWaitIdle(V.dev);
    timeEndPeriod(1);
    return 0;
  }
  hwnd = CreateWindowA("touchgrass", "touch grass", WS_OVERLAPPEDWINDOW, winRect.left, winRect.top, winRect.right - winRect.left,
                       winRect.bottom - winRect.top, 0, 0, hi, 0);
  RAWINPUTDEVICE rid = {1, 2, 0, hwnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  rendererInit(hi);
  applyWindowMode();
  SetForegroundWindow(hwnd);
  setCapture(true);
  resetGame();

  double t0 = nowMs(), fpsT = t0;
  gT0 = gSimClock = t0;
  hintUntil = t0 + 12000;
  int frames = 0;
  while (running && !wantQuit) {
    pumpMessages();
    if (!running || wantQuit) break;
    keepPointer(hwnd, captured);
    if (minimized) { stepSim(); Sleep(5); continue; }
    renderFrame();   // steps the simulation itself, after its waits
    double now = nowMs();
    frames++;
    if (now - fpsT >= 500) { fpsShown = (int)(frames * 1000.0 / (now - fpsT) + 0.5); frames = 0; fpsT = now; }
  }
  setCapture(false);
  if (cvDirty) cvSave();
  if (V.dev) vkDeviceWaitIdle(V.dev);
  timeEndPeriod(1);
  return 0;
}
