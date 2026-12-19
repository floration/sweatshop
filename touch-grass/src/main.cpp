// touch grass - a small PvP FPS, starting from the ground up: a 100 x 100 m lawn of textured grass blades (millions,
// built on the GPU from nothing), pill-shaped players, rudimentary FPS movement and a bot that stands around.
// Grass after GPU Gems ch.7 ("Rendering Countless Blades of Waving Grass") and Pixelant's UE/Niagara write-up:
// textured blade cards from a scanned blade (albedo + generated normal and roughness), instanced per tile with
// distance LOD, alpha-to-coverage on 4x MSAA, sine-wave + gust wind, players push the grass aside.
// The debug console (` or F1) has a slider for every grass, wind and light setting.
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

static void movePlayer(Player& pl, float wx, float wz, bool jump, bool sprint, bool crouch) {
  float dt = SIM_DT;
  pl.crouch = clampf(pl.crouch + (crouch ? dt : -dt) * 8.f, 0.f, 1.f);
  float wl = sqrtf(wx * wx + wz * wz);
  if (wl > 0) { wx /= wl; wz /= wl; }
  float maxs = CV(move_speed) * (sprint && !crouch ? 1.6f : 1.f) * (pl.crouch > 0.5f ? 0.5f : 1.f);
  if (pl.onGround) {
    if (jump) { pl.v[1] = CV(jump); pl.onGround = false; }
    else {
      float sp = sqrtf(pl.v[0] * pl.v[0] + pl.v[2] * pl.v[2]);
      if (sp > 0) {
        float ns = sp - tmax(sp, 2.5f) * 7.f * dt;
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

static void simTick() {
  Player& m = P[me];
  float wx = 0, wz = 0;
  bool jump = false, sprint = false, crouch = false;
  if (captured && !con.open) {
    float fx = sinf(gYaw), fz = cosf(gYaw), rx = -fz, rz = fx;
    if (keys['W']) { wx += fx; wz += fz; }
    if (keys['S']) { wx -= fx; wz -= fz; }
    if (keys['D']) { wx += rx; wz += rz; }
    if (keys['A']) { wx -= rx; wz -= rz; }
    jump = keys[VK_SPACE]; sprint = keys[VK_SHIFT]; crouch = keys[VK_CONTROL] || keys['C'];
  }
  m.yaw = gYaw; m.pitch = gPitch;
  movePlayer(m, wx, wz, jump, sprint, crouch);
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
// Vulkan
#define VK_INST(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
  X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) \
  X(vkGetPhysicalDeviceFormatProperties) X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define VK_DEV(X) \
  X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
  X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
  X(vkBindImageMemory) X(vkFreeMemory) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
  X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkFreeCommandBuffers) X(vkCreateSemaphore) X(vkDestroySemaphore) \
  X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) X(vkBeginCommandBuffer) \
  X(vkEndCommandBuffer) X(vkResetCommandBuffer) X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) \
  X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdPushConstants) X(vkCmdDraw) \
  X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkQueueWaitIdle) X(vkDeviceWaitIdle) X(vkCreateBuffer) X(vkDestroyBuffer) \
  X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) \
  X(vkCmdBindDescriptorSets) X(vkCreateSampler) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) \
  X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VK_INST(VKDECL)
VK_DEV(VKDECL)

static void fatal(const char* m) { MessageBoxA(0, m, "touch grass", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

struct UBO {
  float viewProj[16];
  float camPos[4], camRight[4], camUp[4], camFwd[4], sunDir[4], sunCol[4], fogP[4];
  float gA[4], gB[4], gC[4], gD[4], gE[4], w0[4], w1[4], tr[4];
  float players[8][4];
  float post[4][4];
};
struct Tex { VkImage img; VkDeviceMemory mem; VkImageView view; };
struct Target { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; };
static const int MAXIMG = 8, NFRAMES = 2, MAXUIV = 200000, MAXTS = 16;
static const int PILL_VERTS = 32 * 17 * 6;

// ---- The pipeline -------------------------------------------------------------------------------------------------
//  scene pass (stages 1-4 in the scene shaders, see lighting.glsl) -> HDR scene buffer (stage 5)
//  -> post stages 6-11, each its own fullscreen pass ping-ponging between two RGBA16F images, skipped when off
//  -> stage 12 grade/output pass into the swapchain, UI drawn on top in the same pass.
enum PostStage { ST_LENS, ST_OPTICS, ST_SENSOR, ST_EXPOSURE, ST_DIP, ST_CODEC, NPOST };
static const int STAGE_CV[NPOST] = {CV_stage_lens, CV_stage_optics, CV_stage_sensor, CV_stage_exposure, CV_stage_dip, CV_stage_codec};
enum { GT_SCENE = NPOST, GT_FINAL, NGT };   // GPU timing groups: one per post stage, plus scene and final
static const char* STAGE_NAME[12] = {
  "GEOMETRY & MATERIAL", "PHYSICALLY BASED LIGHTING", "GLOBAL ILLUMINATION & REFLECTIONS", "VOLUMETRICS & ATMOSPHERE",
  "HDR SCENE BUFFER", "CAMERA LENS SIMULATION", "OPTICAL ABERRATIONS", "SENSOR SIMULATION", "EXPOSURE & WHITE BALANCE",
  "DIGITAL IMAGE PROCESSING", "VIDEO COMPRESSION SIMULATION", "COLOR GRADING & OUTPUT"};
static const char* STAGE_NOTE[12] = {
  "scene shaders fill a Surface", "sun: wrapped diffuse, GGX, translucency", "sky light + sky reflection (placeholder)",
  "analytic sky + distance fog", "RGBA16F radiance + R16F distance, 4x MSAA resolved", "placeholder", "placeholder",
  "placeholder", "EV + white balance gains", "ACES filmic tone curve", "placeholder", "contrast, saturation, sRGB out"};
static double gpuMs[NGT];
static bool gpuRan[NGT];
static bool gpuTimed = false;

struct Renderer {
  VkInstance inst; VkSurfaceKHR surf; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf;
  VkPhysicalDeviceMemoryProperties mp; VkFormat fmt; VkSampleCountFlagBits msaa = VK_SAMPLE_COUNT_1_BIT;
  bool aniso = false; float maxAniso = 1;
  bool pmMailbox = false, pmImmediate = false;
  bool timestamps = false; float tsPeriod = 1;
  VkRenderPass rpScene, rpPost, rpFinal;
  VkDescriptorSetLayout dsl, dslPost; VkPipelineLayout pl, plPost; VkDescriptorPool dpool;
  VkPipeline pSky, pGround, pGrass, pPill, pUI, pPost[NPOST], pGrade;
  VkSampler sLin, sNear, sPost;
  Tex grassAlb, grassNrm, font;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0; VkExtent2D ext = {0, 0};
  u32 nimg = 0; VkImage imgs[MAXIMG]; VkImageView views[MAXIMG]; VkFramebuffer fbs[MAXIMG]; VkSemaphore done[MAXIMG];
  // stage 5 and the post chain
  Target colMS, depMS, distMS, hdr, dist, ping[2];
  VkFramebuffer fbScene = 0, fbPing[2] = {0, 0};
  VkDescriptorSet setHdr, setPing[2];
  struct Frame {
    VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer ubo, vb; VkDeviceMemory uboMem, vbMem; u8* uboMap; u8* vbMap; VkDescriptorSet ds;
    VkQueryPool qp; int nts; int tsWhat[MAXTS];
  } fr[NFRAMES];
  int fi = 0; bool dirty = true;
};
static Renderer R;
static const VkFormat DEPTH_FMT = VK_FORMAT_D32_SFLOAT, HDR_FMT = VK_FORMAT_R16G16B16A16_SFLOAT, DIST_FMT = VK_FORMAT_R16_SFLOAT;

static u32 memType(u32 bits, VkMemoryPropertyFlags want) {
  for (u32 i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}
static VkShaderModule shaderModule(const u32* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}
static void makeBuffer(VkDeviceSize size, VkBufferUsageFlags use, VkMemoryPropertyFlags props, VkBuffer* b, VkDeviceMemory* m) {
  VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bi.size = size; bi.usage = use;
  VKC(vkCreateBuffer(R.dev, &bi, 0, b));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, *b, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, props);
  VKC(vkAllocateMemory(R.dev, &ai, 0, m));
  VKC(vkBindBufferMemory(R.dev, *b, *m, 0));
}
static void makeImage(VkFormat fmt, u32 w, u32 h, u32 mips, u32 layers, VkSampleCountFlagBits samples, VkImageUsageFlags use,
                      VkImage* img, VkDeviceMemory* mem) {
  VkImageCreateInfo ii = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_2D; ii.format = fmt; ii.extent = {w, h, 1}; ii.mipLevels = mips; ii.arrayLayers = layers;
  ii.samples = samples; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = use; ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VKC(vkCreateImage(R.dev, &ii, 0, img));
  VkMemoryRequirements mr; vkGetImageMemoryRequirements(R.dev, *img, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(R.dev, &ai, 0, mem));
  VKC(vkBindImageMemory(R.dev, *img, *mem, 0));
}
static VkImageView makeView(VkImage img, VkFormat fmt, VkImageViewType vt, VkImageAspectFlags aspect, u32 mips, u32 layers) {
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = img; vi.viewType = vt; vi.format = fmt;
  vi.subresourceRange = {aspect, 0, mips, 0, layers};
  VkImageView v; VKC(vkCreateImageView(R.dev, &vi, 0, &v));
  return v;
}

// Uploads a texture: levels[m] holds mip m of every layer, layer after layer.
static void uploadTex(Tex& t, VkFormat fmt, u32 w, u32 h, u32 layers, const std::vector<std::vector<u8>>& levels, u32 bpp) {
  u32 mips = (u32)levels.size();
  makeImage(fmt, w, h, mips, layers, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, &t.img, &t.mem);
  size_t total = 0; for (auto& l : levels) total += l.size();
  VkBuffer sb; VkDeviceMemory sm;
  makeBuffer(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &sb, &sm);
  u8* map; VKC(vkMapMemory(R.dev, sm, 0, VK_WHOLE_SIZE, 0, (void**)&map));
  std::vector<VkBufferImageCopy> cp;
  size_t off = 0;
  for (u32 m = 0; m < mips; m++) {
    memcpy(map + off, levels[m].data(), levels[m].size());
    VkBufferImageCopy c = {};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, layers};
    c.imageExtent = {tmax(1u, w >> m), tmax(1u, h >> m), 1};
    cp.push_back(c);
    off += levels[m].size();
  }
  (void)bpp;
  VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
  VkCommandBuffer cb; VKC(vkAllocateCommandBuffers(R.dev, &cai, &cb));
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VKC(vkBeginCommandBuffer(cb, &bi));
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = t.img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, layers};
  b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
  vkCmdCopyBufferToImage(cb, sb, t.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)cp.size(), cp.data());
  b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b);
  VKC(vkEndCommandBuffer(cb));
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);
  vkFreeCommandBuffers(R.dev, R.pool, 1, &cb);
  vkDestroyBuffer(R.dev, sb, 0); vkFreeMemory(R.dev, sm, 0);
  t.view = makeView(t.img, fmt, layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, mips, layers);
}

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

struct PipeOpt {
  bool uiVerts = false, depthTest = false, depthWrite = false, blend = false, a2c = false, strip = false;
  VkCullModeFlags cull = VK_CULL_MODE_NONE;
  VkRenderPass rp = 0; VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT; VkPipelineLayout layout = 0; int colors = 1;
};
static PipeOpt sceneOpt(bool depthWrite, bool a2c = false, bool strip = false) {
  PipeOpt o; o.depthTest = true; o.depthWrite = depthWrite; o.a2c = a2c; o.strip = strip;
  o.rp = R.rpScene; o.samples = R.msaa; o.layout = R.pl; o.colors = 2;
  return o;
}
static PipeOpt postOpt(VkRenderPass rp) { PipeOpt o; o.rp = rp; o.layout = R.plPost; return o; }
static VkPipeline makePipeline(const u32* vs, size_t vsz, const u32* fs, size_t fsz, PipeOpt o) {
  VkShaderModule vm = shaderModule(vs, vsz), fm = shaderModule(fs, fsz);
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vm; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(UIV), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[2] = {{0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0}, {1, 0, VK_FORMAT_R8G8B8A8_UNORM, 16}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if (o.uiVerts) { vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb; vii.vertexAttributeDescriptionCount = 2; vii.pVertexAttributeDescriptions = va; }
  VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = o.strip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1; vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = o.cull; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1;
  VkPipelineMultisampleStateCreateInfo msi = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  msi.rasterizationSamples = o.samples; msi.alphaToCoverageEnable = o.a2c ? VK_TRUE : VK_FALSE;
  VkPipelineDepthStencilStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  ds.depthTestEnable = o.depthTest; ds.depthWriteEnable = o.depthWrite; ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;   // reverse Z
  VkPipelineColorBlendAttachmentState ba[2] = {};
  ba[0].colorWriteMask = ba[1].colorWriteMask = 0xF;
  if (o.blend) {
    ba[0].blendEnable = VK_TRUE;
    ba[0].srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba[0].dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba[0].colorBlendOp = VK_BLEND_OP_ADD;
    ba[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba[0].alphaBlendOp = VK_BLEND_OP_ADD;
  }
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = (u32)o.colors; cb.pAttachments = ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dy = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dy.dynamicStateCount = 2; dy.pDynamicStates = dyn;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pDepthStencilState = &ds; gp.pColorBlendState = &cb;
  gp.pDynamicState = &dy; gp.layout = o.layout; gp.renderPass = o.rp;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &p));
  vkDestroyShaderModule(R.dev, vm, 0); vkDestroyShaderModule(R.dev, fm, 0);
  return p;
}

static void makeTarget(Target& t, VkFormat f, VkSampleCountFlagBits s, VkImageUsageFlags use, VkImageAspectFlags asp) {
  makeImage(f, R.ext.width, R.ext.height, 1, 1, s, use, &t.img, &t.mem);
  t.view = makeView(t.img, f, VK_IMAGE_VIEW_TYPE_2D, asp, 1, 1);
}
static void freeTarget(Target& t) {
  if (!t.view) return;
  vkDestroyImageView(R.dev, t.view, 0); vkDestroyImage(R.dev, t.img, 0); vkFreeMemory(R.dev, t.mem, 0);
  t = Target();
}
static VkFramebuffer makeFB(VkRenderPass rp, const VkImageView* att, u32 n) {
  VkFramebufferCreateInfo fc = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
  fc.renderPass = rp; fc.attachmentCount = n; fc.pAttachments = att; fc.width = R.ext.width; fc.height = R.ext.height; fc.layers = 1;
  VkFramebuffer fb; VKC(vkCreateFramebuffer(R.dev, &fc, 0, &fb));
  return fb;
}
static void postSet(VkDescriptorSet s, VkImageView color) {
  VkDescriptorImageInfo di[2] = {{R.sPost, color, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {R.sPost, R.dist.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
  VkWriteDescriptorSet wd[2] = {};
  for (int i = 0; i < 2; i++) {
    wd[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wd[i].dstSet = s; wd[i].dstBinding = i; wd[i].descriptorCount = 1;
    wd[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[i].pImageInfo = &di[i];
  }
  vkUpdateDescriptorSets(R.dev, 2, wd, 0, 0);
}
static void destroyTargets() {
  for (u32 i = 0; i < R.nimg; i++) { vkDestroyFramebuffer(R.dev, R.fbs[i], 0); vkDestroyImageView(R.dev, R.views[i], 0); vkDestroySemaphore(R.dev, R.done[i], 0); }
  R.nimg = 0;
  if (R.fbScene) { vkDestroyFramebuffer(R.dev, R.fbScene, 0); R.fbScene = 0; }
  for (int i = 0; i < 2; i++) if (R.fbPing[i]) { vkDestroyFramebuffer(R.dev, R.fbPing[i], 0); R.fbPing[i] = 0; }
  freeTarget(R.colMS); freeTarget(R.depMS); freeTarget(R.distMS); freeTarget(R.hdr); freeTarget(R.dist);
  freeTarget(R.ping[0]); freeTarget(R.ping[1]);
}
// Stage 5 and the post chain's images, sized to the window.
static void createTargets() {
  VkImageUsageFlags msU = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
  VkImageUsageFlags rtU = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  makeTarget(R.colMS, HDR_FMT, R.msaa, msU, VK_IMAGE_ASPECT_COLOR_BIT);
  makeTarget(R.depMS, DEPTH_FMT, R.msaa, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
  makeTarget(R.distMS, DIST_FMT, R.msaa, msU, VK_IMAGE_ASPECT_COLOR_BIT);
  makeTarget(R.hdr, HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rtU, VK_IMAGE_ASPECT_COLOR_BIT);
  makeTarget(R.dist, DIST_FMT, VK_SAMPLE_COUNT_1_BIT, rtU, VK_IMAGE_ASPECT_COLOR_BIT);
  for (int i = 0; i < 2; i++) makeTarget(R.ping[i], HDR_FMT, VK_SAMPLE_COUNT_1_BIT, rtU, VK_IMAGE_ASPECT_COLOR_BIT);
  VkImageView sa[5] = {R.colMS.view, R.depMS.view, R.distMS.view, R.hdr.view, R.dist.view};
  R.fbScene = makeFB(R.rpScene, sa, 5);
  for (int i = 0; i < 2; i++) R.fbPing[i] = makeFB(R.rpPost, &R.ping[i].view, 1);
  postSet(R.setHdr, R.hdr.view);
  for (int i = 0; i < 2; i++) postSet(R.setPing[i], R.ping[i].view);
}

static bool createSwapchain() {
  vkDeviceWaitIdle(R.dev);
  VkSurfaceCapabilitiesKHR caps;
  VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps));
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(hwnd, &rc); e.width = rc.right; e.height = rc.bottom; }
  if (e.width == 0 || e.height == 0) return false;
  u32 n = tmax(3u, caps.minImageCount);
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  if (n > (u32)MAXIMG) n = MAXIMG;
  VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
  if (CV(vsync) < 0.5f) pm = R.pmMailbox ? VK_PRESENT_MODE_MAILBOX_KHR : R.pmImmediate ? VK_PRESENT_MODE_IMMEDIATE_KHR : VK_PRESENT_MODE_FIFO_KHR;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca))
    for (u32 b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
  ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca;
  ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(R.dev, &ci, 0, &ns));
  destroyTargets();
  if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
  R.sc = ns; R.ext = e;
  u32 cnt = 0;
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, 0);
  if (cnt > (u32)MAXIMG) fatal("too many swapchain images");
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, R.imgs);
  R.nimg = cnt;
  createTargets();
  for (u32 i = 0; i < cnt; i++) {
    R.views[i] = makeView(R.imgs[i], R.fmt, VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1);
    R.fbs[i] = makeFB(R.rpFinal, &R.views[i], 1);
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(R.dev, &si, 0, &R.done[i]));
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
  if (vkCreateInstance(&ici, 0, &R.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOADI(f) f = (PFN_##f)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_INST(VKLOADI)
  VkWin32SurfaceCreateInfoKHR sci = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
  sci.hinstance = hi; sci.hwnd = hwnd;
  VKC(vkCreateWin32SurfaceKHR(R.inst, &sci, 0, &R.surf));

  u32 n = 0; vkEnumeratePhysicalDevices(R.inst, &n, 0);
  std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(R.inst, &n, pds.data());
  int bestScore = -1;
  for (auto pd : pds) {
    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
    u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
    for (u32 i = 0; i < qn; i++) {
      VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, R.surf, &pres);
      if ((qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) {
        int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
        if (s > bestScore) { bestScore = s; R.pd = pd; R.qf = i; }
        break;
      }
    }
  }
  if (bestScore < 0) fatal("No Vulkan GPU that can draw to a window was found.");
  vkGetPhysicalDeviceMemoryProperties(R.pd, &R.mp);
  VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(R.pd, &pp);
  VkPhysicalDeviceFeatures feat; vkGetPhysicalDeviceFeatures(R.pd, &feat);
  VkSampleCountFlags sc = pp.limits.framebufferColorSampleCounts & pp.limits.framebufferDepthSampleCounts;
  R.msaa = (sc & VK_SAMPLE_COUNT_4_BIT) ? VK_SAMPLE_COUNT_4_BIT : (sc & VK_SAMPLE_COUNT_2_BIT) ? VK_SAMPLE_COUNT_2_BIT : VK_SAMPLE_COUNT_1_BIT;
  if (R.msaa == VK_SAMPLE_COUNT_1_BIT) fatal("This GPU has no multisampling, which the grass needs.");
  R.aniso = feat.samplerAnisotropy != 0; R.maxAniso = tmin(8.f, pp.limits.maxSamplerAnisotropy);

  float prio = 1;
  VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qci.queueFamilyIndex = R.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
  const char* dext[1] = {"VK_KHR_swapchain"};
  VkPhysicalDeviceFeatures en = {};
  en.samplerAnisotropy = R.aniso ? VK_TRUE : VK_FALSE;
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
  dci.pEnabledFeatures = &en;
  VKC(vkCreateDevice(R.pd, &dci, 0, &R.dev));
#define VKLOADD(f) f = (PFN_##f)vkGetDeviceProcAddr(R.dev, #f); if (!f) fatal("missing Vulkan function " #f);
  VK_DEV(VKLOADD)
  vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);

  u32 fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0);
  std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
  R.fmt = VK_FORMAT_UNDEFINED;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) { R.fmt = f.format; break; }
  if (R.fmt == VK_FORMAT_UNDEFINED) fatal("This GPU can't present an sRGB swapchain.");
  u32 pmn = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, 0);
  std::vector<VkPresentModeKHR> pms(pmn); vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, pms.data());
  for (auto m : pms) { if (m == VK_PRESENT_MODE_MAILBOX_KHR) R.pmMailbox = true; if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) R.pmImmediate = true; }

  {
    VkPhysicalDeviceProperties pp2; vkGetPhysicalDeviceProperties(R.pd, &pp2);
    u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(R.pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(R.pd, &qn, qp.data());
    R.timestamps = qp[R.qf].timestampValidBits > 0 && pp2.limits.timestampPeriod > 0;
    R.tsPeriod = pp2.limits.timestampPeriod;
  }

  // Render passes. Every pass waits for earlier passes' colour writes and shader reads, and hands its colour
  // output on to the next pass's fragment shaders.
  VkSubpassDependency dep[2] = {};
  dep[0].srcSubpass = VK_SUBPASS_EXTERNAL; dep[0].dstSubpass = 0;
  dep[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  dep[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
  dep[0].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  dep[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT |
                         VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
  dep[1].srcSubpass = 0; dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  dep[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  dep[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; dep[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  VkAttachmentDescription base = {};
  base.samples = VK_SAMPLE_COUNT_1_BIT; base.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; base.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  base.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; base.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  base.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; base.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  VkRenderPassCreateInfo rpi = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rpi.subpassCount = 1; rpi.dependencyCount = 2; rpi.pDependencies = dep;
  {  // scene (stages 1-4) -> stage 5: MSAA radiance + depth + distance, resolved to RGBA16F + R16F
    VkAttachmentDescription ad[5] = {base, base, base, base, base};
    ad[0].format = HDR_FMT; ad[1].format = DEPTH_FMT; ad[2].format = DIST_FMT; ad[3].format = HDR_FMT; ad[4].format = DIST_FMT;
    for (int i = 0; i < 3; i++) {
      ad[i].samples = R.msaa; ad[i].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ad[i].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
      ad[i].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    }
    ad[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentReference cr[2] = {{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}};
    VkAttachmentReference rr[2] = {{3, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}, {4, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL}};
    VkAttachmentReference dr = {1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sp = {};
    sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 2; sp.pColorAttachments = cr;
    sp.pResolveAttachments = rr; sp.pDepthStencilAttachment = &dr;
    rpi.attachmentCount = 5; rpi.pAttachments = ad; rpi.pSubpasses = &sp;
    VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rpScene));
  }
  {  // one post stage: RGBA16F in, RGBA16F out
    VkAttachmentDescription ad = base; ad.format = HDR_FMT;
    VkAttachmentReference cr = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription sp = {};
    sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 1; sp.pColorAttachments = &cr;
    rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.pSubpasses = &sp;
    VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rpPost));
    ad.format = R.fmt; ad.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;   // stage 12 + UI -> swapchain
    VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rpFinal));
  }

  VkDescriptorSetLayoutBinding lb[4] = {
    {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0},
    {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0},
    {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0},
    {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = 4; dli.pBindings = lb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.dsl));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.pl));
  // post stages: set 0 as above, set 1 = the previous stage's image + the scene distance
  VkDescriptorSetLayoutBinding pb[2] = {
    {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0},
    {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}};
  dli.bindingCount = 2; dli.pBindings = pb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.dslPost));
  VkDescriptorSetLayout two[2] = {R.dsl, R.dslPost};
  pli.setLayoutCount = 2; pli.pSetLayouts = two;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.plPost));

  // stages 1-4 (scene)
  R.pSky    = makePipeline(spv_sky_vert, sizeof spv_sky_vert, spv_sky_frag, sizeof spv_sky_frag, sceneOpt(false));
  R.pGround = makePipeline(spv_ground_vert, sizeof spv_ground_vert, spv_ground_frag, sizeof spv_ground_frag, sceneOpt(true));
  R.pGrass  = makePipeline(spv_grass_vert, sizeof spv_grass_vert, spv_grass_frag, sizeof spv_grass_frag, sceneOpt(true, true, true));
  R.pPill   = makePipeline(spv_pill_vert, sizeof spv_pill_vert, spv_pill_frag, sizeof spv_pill_frag, sceneOpt(true));
  // stages 6-11
  const u32* pf[NPOST] = {spv_lens_frag, spv_optics_frag, spv_sensor_frag, spv_exposure_frag, spv_dip_frag, spv_codec_frag};
  size_t pfs[NPOST] = {sizeof spv_lens_frag, sizeof spv_optics_frag, sizeof spv_sensor_frag, sizeof spv_exposure_frag, sizeof spv_dip_frag, sizeof spv_codec_frag};
  for (int i = 0; i < NPOST; i++) R.pPost[i] = makePipeline(spv_post_vert, sizeof spv_post_vert, pf[i], pfs[i], postOpt(R.rpPost));
  // stage 12 and the UI
  R.pGrade = makePipeline(spv_post_vert, sizeof spv_post_vert, spv_grade_frag, sizeof spv_grade_frag, postOpt(R.rpFinal));
  PipeOpt uo; uo.uiVerts = true; uo.blend = true; uo.rp = R.rpFinal; uo.layout = R.pl;
  R.pUI = makePipeline(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, uo);

  VkCommandPoolCreateInfo cpi = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = R.qf;
  VKC(vkCreateCommandPool(R.dev, &cpi, 0, &R.pool));

  // Textures
  std::vector<std::vector<u8>> la, ln;
  grassMips(la, ln);
  uploadTex(R.grassAlb, VK_FORMAT_R8G8B8A8_SRGB, GRASS_W, GRASS_H, GRASS_LAYERS, la, 4);
  uploadTex(R.grassNrm, VK_FORMAT_R8G8B8A8_UNORM, GRASS_W, GRASS_H, GRASS_LAYERS, ln, 4);
  std::vector<std::vector<u8>> lf(1, std::vector<u8>(fontAtlas, fontAtlas + sizeof fontAtlas));
  uploadTex(R.font, VK_FORMAT_R8_UNORM, FA_W, FA_H, 1, lf, 1);
  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  smi.maxLod = 16; smi.anisotropyEnable = R.aniso ? VK_TRUE : VK_FALSE; smi.maxAnisotropy = R.aniso ? R.maxAniso : 1.f;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.sLin));
  smi.magFilter = smi.minFilter = VK_FILTER_NEAREST; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; smi.anisotropyEnable = VK_FALSE; smi.maxAnisotropy = 1;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.sNear));
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR; smi.maxLod = 0;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.sPost));

  VkDescriptorPoolSize ps[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, NFRAMES}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, NFRAMES * 3 + 6}};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = NFRAMES + 3; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps;
  VKC(vkCreateDescriptorPool(R.dev, &dpi, 0, &R.dpool));
  {
    VkDescriptorSetLayout l3[3] = {R.dslPost, R.dslPost, R.dslPost};
    VkDescriptorSet s3[3];
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = R.dpool; dai.descriptorSetCount = 3; dai.pSetLayouts = l3;
    VKC(vkAllocateDescriptorSets(R.dev, &dai, s3));
    R.setHdr = s3[0]; R.setPing[0] = s3[1]; R.setPing[1] = s3[2];
  }
  for (auto& f : R.fr) {
    f.nts = 0;
    if (R.timestamps) {
      VkQueryPoolCreateInfo qi = {VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
      qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = MAXTS;
      VKC(vkCreateQueryPool(R.dev, &qi, 0, &f.qp));
    }
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    VKC(vkAllocateCommandBuffers(R.dev, &cai, &f.cb));
    VkFenceCreateInfo fci = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VKC(vkCreateFence(R.dev, &fci, 0, &f.fence));
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(R.dev, &si, 0, &f.acq));
    VkMemoryPropertyFlags hv = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    makeBuffer(sizeof(UBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, hv, &f.ubo, &f.uboMem);
    makeBuffer(sizeof(UIV) * MAXUIV, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, hv, &f.vb, &f.vbMem);
    VKC(vkMapMemory(R.dev, f.uboMem, 0, VK_WHOLE_SIZE, 0, (void**)&f.uboMap));
    VKC(vkMapMemory(R.dev, f.vbMem, 0, VK_WHOLE_SIZE, 0, (void**)&f.vbMap));
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = R.dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
    VKC(vkAllocateDescriptorSets(R.dev, &dai, &f.ds));
    VkDescriptorBufferInfo dbi = {f.ubo, 0, sizeof(UBO)};
    VkDescriptorImageInfo di[3] = {{R.sLin, R.grassAlb.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                   {R.sLin, R.grassNrm.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                   {R.sNear, R.font.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
    VkWriteDescriptorSet wd[4] = {};
    for (int i = 0; i < 4; i++) { wd[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wd[i].dstSet = f.ds; wd[i].dstBinding = i; wd[i].descriptorCount = 1; }
    wd[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd[0].pBufferInfo = &dbi;
    for (int i = 1; i < 4; i++) { wd[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[i].pImageInfo = &di[i - 1]; }
    vkUpdateDescriptorSets(R.dev, 4, wd, 0, 0);
  }
}

// ---------------------------------------------------------------------------------------------------------------
// Frame
static int fpsShown = 0;
static double bladesShown = 0, hintUntil = 0;
static double timeSec = 0;

struct TileDraw { float x0, z0, idx, count, segs, dist; };
static u32 frameNo = 0;

// Stage 9 white balance: a camera set to `kelvin` assumes light of that colour and divides it out. Blackbody colour
// from Tanner Helland's fit, made linear; gains normalised to keep brightness, so 6500 K + 0 tint = no change.
static void kelvinRGB(float k, float o[3]) {
  float t = k / 100.f, r, g, b;
  r = t <= 66 ? 255.f : 329.698727446f * powf(t - 60, -0.1332047592f);
  g = t <= 66 ? 99.4708025861f * logf(t) - 161.1195681661f : 288.1221695283f * powf(t - 60, -0.0755148492f);
  b = t >= 66 ? 255.f : t <= 19 ? 0.f : 138.5177312231f * logf(t - 10) - 305.0447927307f;
  float c[3] = {r, g, b};
  for (int i = 0; i < 3; i++) o[i] = powf(clampf(c[i], 8.f, 255.f) / 255.f, 2.2f);
}
static void whiteBalance(float kelvin, float tint, float g[3]) {
  float ref[3], cam[3];
  kelvinRGB(6500, ref); kelvinRGB(kelvin, cam);
  for (int i = 0; i < 3; i++) g[i] = ref[i] / cam[i];
  g[1] *= 1.f - 0.3f * tint;
  float l = g[0] * 0.2126f + g[1] * 0.7152f + g[2] * 0.0722f;
  for (int i = 0; i < 3; i++) g[i] = clampf(g[i] / l, 0.05f, 8.f);
}

// One line per pipeline stage: number, name, what it does now, on/off, GPU time.
static bool stageInfo(int i, char* t, size_t n) {   // returns on/off, writes the GPU time (or "") into t
  t[0] = 0;
  int g = i < 5 ? GT_SCENE : i < 11 ? i - 5 : GT_FINAL;
  bool on = i < 5 || i == 11 || cv[STAGE_CV[i - 5]] > 0.5f;
  if (i >= 1 && i <= 4) snprintf(t, n, "(scene)");
  else if (on && gpuTimed && gpuRan[g]) snprintf(t, n, "%.2f MS", gpuMs[g]);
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
}

static void buildUI(int W, int H, double now) {
  ui.clear();
  uiK = H >= 1400 ? 2 : 1;
  int k = uiK;
  float cx = floorf(W * 0.5f), cy = floorf(H * 0.5f);
  if (!con.open) {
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
  if (CV(show_pipeline) > 0.5f && !con.open) {
    float y = 30.f * k;
    uiRect(4.f * k, y - 6.f * k, 520.f * k, 13.f * k * 12 + 10.f * k, rgba(0, 0, 0, 120));
    for (int i = 0; i < 12; i++) {
      char tm[32];
      bool off = !stageInfo(i, tm, sizeof tm);
      char num[48]; snprintf(num, sizeof num, "%2d %s", i + 1, STAGE_NAME[i]);
      u32 c = off ? rgba(130, 130, 130) : rgba(255, 255, 255);
      uiText(10.f * k, y, c, num);
      uiText(10.f * k + 230.f * k, y, off ? rgba(200, 90, 80) : rgba(140, 220, 120), off ? "OFF" : "ON");
      uiText(10.f * k + 260.f * k, y, c, tm);
      uiText(10.f * k + 320.f * k, y, rgba(170, 180, 165), STAGE_NOTE[i]);
      y += 13.f * k;
    }
  }
  if (now < hintUntil && !con.open) {
    const char* h1 = "WASD move   SPACE jump   SHIFT sprint   CTRL crouch";
    const char* h2 = "` or F1 debug console   F11 fullscreen   ESC free the mouse";
    uiText(cx - textW(h1) / 2, H - 46.f * k, rgba(255, 255, 255), h1);
    uiText(cx - textW(h2) / 2, H - 30.f * k, rgba(255, 255, 255), h2);
  }
  if (!captured && !con.open) {
    const char* t = "CLICK TO PLAY";
    uiText(cx - textW(t) / 2, cy + 24.f * k, rgba(255, 255, 255), t);
  }
  if (con.open) conDraw(W, H, mouse, now, stats);
  mouse.pressed = mouse.rpressed = false; mouse.wheel = 0;
  if (ui.size() > (size_t)MAXUIV) ui.resize(MAXUIV / 6 * 6);
}

static void renderFrame(double now) {
  if (R.dirty || !R.sc) { if (!createSwapchain()) return; }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  if (R.timestamps && f.nts > 0) {   // GPU time per stage from the last time this frame slot ran
    uint64_t ts[MAXTS];
    if (vkGetQueryPoolResults(R.dev, f.qp, 0, f.nts + 1, sizeof ts, ts, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
      bool ran[NGT] = {};
      for (int i = 0; i < f.nts; i++) {
        int w = f.tsWhat[i];
        double ms = (double)(ts[i + 1] - ts[i]) * R.tsPeriod * 1e-6;
        gpuMs[w] = gpuRan[w] ? gpuMs[w] * 0.9 + ms * 0.1 : ms;
        ran[w] = true;
      }
      memcpy(gpuRan, ran, sizeof ran);
      gpuTimed = true;
    }
  }
  u32 idx;
  VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
  vkResetFences(R.dev, 1, &f.fence);

  frameNo++;
  float W = (float)R.ext.width, H = (float)R.ext.height, aspect = W / H;
  Player& m = P[me];
  float eyeH = EYE + (CROUCH_EYE - EYE) * m.crouch;
  float eye[3] = {m.p[0], m.p[1] + eyeH, m.p[2]};
  float cp = cosf(gPitch);
  float fw[3] = {cp * sinf(gYaw), sinf(gPitch), cp * cosf(gYaw)};
  float rt[3] = {-cosf(gYaw), 0, sinf(gYaw)};
  float up[3] = {rt[1] * fw[2] - rt[2] * fw[1], rt[2] * fw[0] - rt[0] * fw[2], rt[0] * fw[1] - rt[1] * fw[0]};
  float thx = tanf(CV(fov) * 0.5f * 3.14159265f / 180.f), thy = thx / aspect;
  float fx = 1.f / thx, fy = 1.f / thy, nearZ = 0.03f;
  auto dot3 = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
  // reverse-Z infinite projection, Vulkan clip space (y down)
  float row[4][4] = {
    {fx * rt[0], fx * rt[1], fx * rt[2], -fx * dot3(rt, eye)},
    {-fy * up[0], -fy * up[1], -fy * up[2], fy * dot3(up, eye)},
    {0, 0, 0, nearZ},
    {fw[0], fw[1], fw[2], -dot3(fw, eye)}};
  UBO u = {};
  for (int c = 0; c < 4; c++) for (int rr = 0; rr < 4; rr++) u.viewProj[c * 4 + rr] = row[rr][c];
  u.camPos[0] = eye[0]; u.camPos[1] = eye[1]; u.camPos[2] = eye[2]; u.camPos[3] = (float)timeSec;
  memcpy(u.camRight, rt, 12); u.camRight[3] = thx;
  memcpy(u.camUp, up, 12); u.camUp[3] = thy;
  memcpy(u.camFwd, fw, 12); u.camFwd[3] = (float)(frameNo & 0xFFFFFF);
  float sy = CV(sun_yaw) * 3.14159265f / 180.f, sp = CV(sun_pitch) * 3.14159265f / 180.f;
  u.sunDir[0] = cosf(sp) * sinf(sy); u.sunDir[1] = sinf(sp); u.sunDir[2] = cosf(sp) * cosf(sy); u.sunDir[3] = CV(sun_intensity);
  u.sunCol[0] = 1.0f; u.sunCol[1] = 0.93f; u.sunCol[2] = 0.82f; u.sunCol[3] = CV(ambient);
  u.fogP[0] = CV(fog); u.fogP[1] = W; u.fogP[2] = H;
  u.gA[0] = CV(grass_length); u.gA[1] = CV(grass_length_var); u.gA[2] = CV(grass_width); u.gA[3] = CV(grass_density);
  u.gB[0] = CV(grass_lod_dist); u.gB[1] = CV(grass_lod_min); u.gB[2] = CV(grass_far_width); u.gB[3] = CV(grass_lean);
  u.gC[0] = CV(grass_mow); u.gC[1] = CV(grass_tint_var); u.gC[2] = CV(grass_patch); u.gC[3] = CV(grass_ao);
  u.gD[0] = CV(grass_translucency); u.gD[1] = CV(grass_spec); u.gD[2] = CV(grass_normal); u.gD[3] = CV(grass_roughness);
  u.gE[0] = CV(grass_blade); u.gE[1] = CV(grass_bright); u.gE[2] = TILE; u.gE[3] = FIELD;
  float wd = CV(wind_dir) * 3.14159265f / 180.f;
  u.w0[0] = sinf(wd); u.w0[1] = cosf(wd); u.w0[2] = CV(wind_strength); u.w0[3] = CV(wind_speed);
  u.w1[0] = CV(wind_wavelength); u.w1[1] = CV(wind_gust); u.w1[2] = CV(wind_gust_scale); u.w1[3] = CV(wind_flutter);
  u.tr[0] = CV(trample_radius); u.tr[1] = CV(trample_strength); u.tr[2] = CV(grass_saturation); u.tr[3] = CV(sky_reflect);
  // stage 9: exposure gain and white balance gains
  float wb[3]; whiteBalance(CV(wb_temp), CV(wb_tint), wb);
  u.post[0][0] = powf(2.f, CV(exposure_ev)); u.post[0][1] = wb[0]; u.post[0][2] = wb[1]; u.post[0][3] = wb[2];
  // stage 12
  u.post[1][0] = CV(grade_contrast); u.post[1][1] = CV(grade_saturation);
  int np = 0;
  for (int s = 0; s < MAXP; s++)
    if (P[s].active) { u.players[np][0] = P[s].p[0]; u.players[np][1] = P[s].p[1]; u.players[np][2] = P[s].p[2]; u.players[np][3] = PR; np++; }
  u.fogP[3] = (float)np;
  memcpy(f.uboMap, &u, sizeof u);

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

  buildUI((int)W, (int)H, now);
  memcpy(f.vbMap, ui.data(), ui.size() * sizeof(UIV));

  VkCommandBuffer cb = f.cb;
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VKC(vkBeginCommandBuffer(cb, &bi));
  f.nts = 0;
  if (R.timestamps) {
    vkCmdResetQueryPool(cb, f.qp, 0, MAXTS);
    vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, f.qp, 0);
  }
  auto stamp = [&](int what) {
    if (!R.timestamps || f.nts + 1 >= MAXTS) return;
    f.tsWhat[f.nts++] = what;
    vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, f.qp, f.nts);
  };
  // Stages 1-4: the scene pass.
  VkClearValue cv2[5] = {};
  cv2[1].depthStencil.depth = 0.f;
  cv2[2].color.float32[0] = 1e4f;
  VkRenderPassBeginInfo rbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  rbi.renderPass = R.rpScene; rbi.framebuffer = R.fbScene; rbi.renderArea = {{0, 0}, R.ext};
  rbi.clearValueCount = 5; rbi.pClearValues = cv2;
  vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
  VkViewport vpt = {0, 0, W, H, 0, 1};
  VkRect2D scis = {{0, 0}, R.ext};
  vkCmdSetViewport(cb, 0, 1, &vpt);
  vkCmdSetScissor(cb, 0, 1, &scis);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &f.ds, 0, 0);
  VkShaderStageFlags pcs = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
  // pills
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pPill);
  for (int s = 0; s < MAXP; s++) {
    if (!P[s].active || s == me) continue;
    float h = PH + (CROUCH_H - PH) * P[s].crouch;
    float pc[12] = {P[s].p[0], P[s].p[1], P[s].p[2], P[s].yaw, P[s].col[0], P[s].col[1], P[s].col[2], 1, PR, h, 0, 0};
    vkCmdPushConstants(cb, R.pl, pcs, 0, sizeof pc, pc);
    vkCmdDraw(cb, PILL_VERTS, 1, 0, 0);
  }
  // grass, nearest tiles first
  if (!tiles.empty()) {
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
  vkCmdEndRenderPass(cb);   // stage 5: the HDR scene buffer is resolved
  stamp(GT_SCENE);

  // Stages 6-11: each switched-on stage reads the previous image and writes the other ping-pong image.
  int cur = -1;   // -1 = the HDR scene buffer
  rbi.clearValueCount = 0; rbi.pClearValues = 0;
  for (int st = 0; st < NPOST; st++) {
    if (cv[STAGE_CV[st]] < 0.5f) continue;
    int dst = cur == 0 ? 1 : 0;
    rbi.renderPass = R.rpPost; rbi.framebuffer = R.fbPing[dst];
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pPost[st]);
    VkDescriptorSet sets[2] = {f.ds, cur < 0 ? R.setHdr : R.setPing[cur]};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.plPost, 0, 2, sets, 0, 0);
    vkCmdDraw(cb, 3, 1, 0, 0);
    vkCmdEndRenderPass(cb);
    stamp(st);
    cur = dst;
  }

  // Stage 12: grade and output into the swapchain image, then the UI on top.
  rbi.renderPass = R.rpFinal; rbi.framebuffer = R.fbs[idx];
  vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pGrade);
  {
    VkDescriptorSet sets[2] = {f.ds, cur < 0 ? R.setHdr : R.setPing[cur]};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.plPost, 0, 2, sets, 0, 0);
  }
  vkCmdDraw(cb, 3, 1, 0, 0);
  if (!ui.empty()) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pUI);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &f.ds, 0, 0);
    VkDeviceSize off = 0;
    vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
    vkCmdDraw(cb, (u32)ui.size(), 1, 0, 0);
  }
  vkCmdEndRenderPass(cb);
  stamp(GT_FINAL);
  VKC(vkEndCommandBuffer(cb));

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(R.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi = (R.fi + 1) % NFRAMES;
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
  case WM_CHAR: if (con.open) conChar((unsigned)wp); return 0;
  case WM_KEYDOWN: case WM_SYSKEYDOWN:
    if (wp == VK_OEM_3 || wp == VK_F1) { if (!(lp & (1 << 30))) toggleConsole(); }
    else if (wp == VK_ESCAPE) { if (con.open) toggleConsole(); setCapture(false); }
    else if (wp == VK_F10) running = false;
    else if (wp == VK_F11 || (wp == VK_RETURN && (GetKeyState(VK_MENU) & 0x8000))) { fullscreen = !fullscreen; applyWindowMode(); }
    else if (con.open) conKey(wp);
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

static void onCvar(int id) { if (id == CV_vsync) R.dirty = true; }

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  {  // run from the exe's folder so touchgrass.cfg sits next to it
    char path[MAX_PATH]; GetModuleFileNameA(0, path, MAX_PATH);
    char* sl = strrchr(path, '\\'); if (sl) { *sl = 0; SetCurrentDirectoryA(path); }
  }
  QueryPerformanceFrequency(&qpf);
  timeBeginPeriod(1);
  SetProcessDPIAware();
  cvLoad();
  cvChanged = onCvar;
  conSpawnBot = spawnBot;
  conPipeline = printPipeline;
  fontBuild();
  conPrint("touch grass. Type help, or drag the sliders on the right.");
  conPrint("Settings save to touchgrass.cfg when the console closes.");

  WNDCLASSA wc = {};
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.lpszClassName = "touchgrass";
  wc.hCursor = LoadCursor(0, IDC_ARROW); wc.hIcon = LoadIcon(0, IDI_APPLICATION);
  RegisterClassA(&wc);
  hwnd = CreateWindowA("touchgrass", "touch grass", WS_OVERLAPPEDWINDOW, winRect.left, winRect.top, winRect.right - winRect.left,
                       winRect.bottom - winRect.top, 0, 0, hi, 0);
  RAWINPUTDEVICE rid = {1, 2, 0, hwnd};
  RegisterRawInputDevices(&rid, 1, sizeof rid);
  rendererInit(hi);
  applyWindowMode();
  SetForegroundWindow(hwnd);
  setCapture(true);
  resetGame();

  double t0 = nowMs(), simClock = t0, fpsT = t0;
  hintUntil = t0 + 12000;
  int frames = 0;
  while (running && !wantQuit) {
    MSG msg;
    while (PeekMessage(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    double now = nowMs();
    int steps = 0;
    while (now - simClock >= SIM_DT * 1000.0) {
      simClock += SIM_DT * 1000.0;
      simTick();
      if (++steps > 50) { simClock = now; break; }
    }
    timeSec = (now - t0) / 1000.0;
    frames++;
    if (now - fpsT >= 500) { fpsShown = (int)(frames * 1000.0 / (now - fpsT) + 0.5); frames = 0; fpsT = now; }
    if (minimized) { Sleep(5); continue; }
    renderFrame(now);
  }
  setCapture(false);
  if (cvDirty) cvSave();
  if (R.dev) vkDeviceWaitIdle(R.dev);
  timeEndPeriod(1);
  return 0;
}
