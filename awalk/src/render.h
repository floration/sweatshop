// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed.
// Per frame: two sun shadow cascades in one atlas, the scene in HDR with 4x MSAA, a bloom chain, the HUD into its own
// MSAA layer, then one post pass (speed blur, sun shafts, tone map, grade) that lays the HUD on top.
// With no window (hwnd 0) it runs headless and only writes screenshots: that is how the self test looks at the game.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include <atomic>
#include <thread>
#include "base.h"
#include "shaders_spv.h"
#include "skybake.h"

static SkyLut gLut;     // UniverseBox's skies. Not baked in the tests that never draw

struct Vtx { float x, y, z; i8 nx, ny, nz, ao; u8 r, g, b, m; float u, v; };
struct Inst { float x, y, z, yaw, s, sy, wind, seed; u8 r, g, b, a; };
struct CarVtx { float x, y, z; short nx, ny, nz, m; short f[8]; };
struct FxV { float x, y, z; u8 r, g, b, a; float u, v, kind, add; };
struct UiV { float x, y, u, v; u8 r, g, b, a; };
struct Light { vec3 pos; float radius; vec3 col; };

struct GpuBuf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
struct GpuMesh { GpuBuf buf; u32 count; };
struct MeshDraw { const GpuMesh* m; const GpuBuf* inst; u32 first, n; };                 // inst 0: one copy at the origin
struct CarPush { float r[3][4]; float paint[4], paint2[4], p0[4], p1[4]; };
struct CarDraw { const GpuMesh* m; CarPush pc; bool shadow; };

struct FrameDesc {
    float time; vec3 cam, r, u, f; float tx, ty;
    vec3 sun, sunCol, skyTop, horizon, ground; float amb, shadowK, night, fogD, tunnel; float region, clouds, wet, studio, snow, rain;
    vec3 skyTint, glow; float skyLayer, stars, disc;      // which of UniverseBox's skies (-1: a painted one, for storms), town or lava light on the horizon, 0 nothing 1 sun 2 moon
    vec3 hlPos, hlDir, hlCol; float hlOn; vec3 shadowC;
    float wrath;      // how far into a disaster we are, 0..1 (the volcano in the sky goes off with it)
    float fade, exposure, bloom, vignette, sat, blur, glitch, shafts, contrast, dim; vec3 flashCol; float flash; vec3 tint;
    std::vector<Light> lights; std::vector<MeshDraw> world, shadow[2]; std::vector<CarDraw> cars; std::vector<FxV> fx; std::vector<UiV> ui;
    void clear() { lights.clear(); world.clear(); shadow[0].clear(); shadow[1].clear(); cars.clear(); fx.clear(); ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

static bool pngHalf = false;   // the self test saves its shots at half size
static bool writePngFile(const char* path, int w, int h, const u8* rgba, int stride) {   // uncompressed PNG (stored deflate blocks)
    std::vector<u8> sm; if (pngHalf) { int W = w / 2, H = h / 2; sm.resize((size_t)W * H * 4); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) for (int c = 0; c < 4; c++) { const u8* s = rgba + (size_t)y * 2 * stride + x * 8 + c; sm[((size_t)y * W + x) * 4 + c] = (u8)((s[0] + s[4] + s[stride] + s[stride + 4] + 2) / 4); } rgba = sm.data(); w = W; h = H; stride = W * 4; }
    std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = rgba + (size_t)y * stride + x * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
    static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
    auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
    while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
    u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return false; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); return true;
}

struct Renderer {
    static const int FIF = 2, SHADOW = 2048, NB = 5; typedef GpuBuf Buf;
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; int w, h; };
    struct ViewUbo { float vp[16], sh[2][16], cam[4], camR[4], camU[4], camF[4], sun[4], sunCol[4], skyTop[4], horizon[4], ground[4], misc[4], misc2[4], hlp[4], hld[4], hlc[4], sky[4], glow[4], sky2[4], lp[24][4], lc[24][4]; };
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF], upPool; VkCommandBuffer cb[FIF], upCb; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr; u64 frameNo; float renderScale, curScale; int msaa, curMsaa;
    Buf ubo[FIF], dyn[FIF], readback, identity;
    Img msC, msD, color, bloom[NB], uiMs, uiL, out, shadow, texNoise, texCard, texMat, texFont, texSky, texStar; StarMap* star; bool starUp; int W, H, OW, OH;
    VkDescriptorSetLayout dslScene, dslPost, dslOne; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost, dsDown[NB], dsUi; VkPipelineLayout plScene, plPost, plOne; VkSampler samp, sampRep, sampShadow;
    VkPipeline pWorld, pCar, pSky, pFx, pShadow, pCarShadow, pDown, pPost, pUi; char shotPath[512]; bool sceneReady;
    enum { NMAT = 24, NCARD = 14 }; VkPipeline pBake[NMAT + NCARD];
    struct Dead { Buf b; u64 at; }; std::vector<Dead> graveyard;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 24 * 1024 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int samples = 1, int mips = 1, int layers = 1) {
        Img m = {}; m.w = w; m.h = h; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = (VkSampleCountFlagBits)samples; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = layers; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, int mips = 1, int mip0 = 0) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.baseMipLevel = mip0; m.subresourceRange.levelCount = mips; m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    template<class F> void once(F fn) {
        VKC(vkResetCommandPool(dev, upPool, 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(upCb, &bi)); fn(upCb); VKC(vkEndCommandBuffer(upCb));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = upCb; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));
    }
    Buf uploadBuf(const void* p, size_t n) {
        Buf st = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(st.p, p, n); Buf b = makeBuf(n, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        once([&](VkCommandBuffer c) { VkBufferCopy k = { 0, 0, n }; vkCmdCopyBuffer(c, st.b, b.b, 1, &k); VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; m.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT; m.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); });
        freeBuf(st); return b;
    }
    template<class T> GpuMesh upload(const std::vector<T>& v) { GpuMesh m = {}; m.count = (u32)v.size(); if (m.count) m.buf = uploadBuf(v.data(), v.size() * sizeof(T)); return m; }
    // frames still in flight may be using it, so it goes once they're done. The tests that never draw free it on the spot
    bool noDraw = false;
    void retire(GpuBuf& b) { if (noDraw) { freeBuf(b); return; } if (b.b) { Dead d = { b, frameNo }; graveyard.push_back(d); } memset(&b, 0, sizeof b); }
    void retire(GpuMesh& m) { retire(m.buf); m.count = 0; }
    void bury() { for (size_t i = 0; i < graveyard.size();) { if (graveyard[i].at + FIF + 1 <= frameNo) { freeBuf(graveyard[i].b); graveyard[i] = graveyard.back(); graveyard.pop_back(); } else i++; } }
    // the surfaces and the plants, painted on the GPU by bake.frag. A few strips per submit, so a slow card is never busy long enough for Windows to reset it
    Img bakeArray(bool card, int N) {
        const VkFormat F = VK_FORMAT_R8G8B8A8_SRGB; const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, TW = VK_ACCESS_2_TRANSFER_WRITE_BIT, TRD = VK_ACCESS_2_TRANSFER_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT; const VkImageAspectFlags C = VK_IMAGE_ASPECT_COLOR_BIT;
        int layers = card ? NCARD : NMAT, mips = 1; while (N >> mips) mips++; Img im = makeImg(N, N, F, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, C, 1, mips, layers);
        if (N < 64) { once([&](VkCommandBuffer c) { bar(c, im.i, UN, RO, 0, 0, FS, SR, C, mips); }); return im; }   // the tests that never draw
        const VkPipeline* pb = pBake + (card ? NMAT : 0); once([&](VkCommandBuffer c) { bar(c, im.i, UN, CA, 0, 0, CO, CW, C, 1); bar(c, im.i, UN, TD, 0, 0, TR, TW, C, mips - 1, 1); });
        for (int l = 0; l < layers; l++) {
            VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = im.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = F; vi.subresourceRange.aspectMask = C; vi.subresourceRange.levelCount = 1; vi.subresourceRange.baseArrayLayer = l; vi.subresourceRange.layerCount = 1; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); const int ST = card ? 8 : 2;
            for (int s = 0; s < ST; s++) once([&](VkCommandBuffer c) { VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.offset.y = N * s / ST; ri.renderArea.extent.width = N; ri.renderArea.extent.height = N / ST; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
                VkViewport vp = { 0, 0, (float)N, (float)N, 0, 1 }; VkRect2D sc2 = { { 0, N * s / ST }, { (u32)N, (u32)(N / ST) } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sc2); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pb[l]); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); });
            vkDestroyImageView(dev, v, 0); }
        once([&](VkCommandBuffer c) { bar(c, im.i, CA, TS, CO, CW, TR, TRD, C, 1); for (int m = 1; m < mips; m++) { VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = C; b.srcSubresource.layerCount = b.dstSubresource.layerCount = layers; b.srcSubresource.mipLevel = m - 1; b.dstSubresource.mipLevel = m; b.srcOffsets[1].x = b.srcOffsets[1].y = tmax(1, N >> (m - 1)); b.dstOffsets[1].x = b.dstOffsets[1].y = tmax(1, N >> m); b.srcOffsets[1].z = b.dstOffsets[1].z = 1; vkCmdBlitImage(c, im.i, TS, im.i, TD, 1, &b, VK_FILTER_LINEAR); bar(c, im.i, TD, TS, TR, TW, TR, TRD, C, 1, m); } bar(c, im.i, TS, RO, TR, TRD, FS, SR, C, mips); });
        return im; }
    // every texture gets its own little program, cut out of bake.frag by its two constants and compiled on all the cores at once:
    // as one big program the driver took seconds over it
    void makeBakers() { std::atomic<int> next(0); auto work = [&]() { for (int i; (i = next++) < NMAT + NCARD;) { int k[2] = { i < NMAT ? i : i - NMAT, i < NMAT ? 0 : 1 }; pBake[i] = makePipe(spv_sky_vert, sizeof spv_sky_vert, spv_bake_frag, sizeof spv_bake_frag, plOne, VK_FORMAT_R8G8B8A8_SRGB, false, false, false, false, VL_NONE, 1, false, false, k); } };
        std::vector<std::thread> th; int n = tmin(12, tmax(2, (int)std::thread::hardware_concurrency())); for (int i = 1; i < n; i++) th.emplace_back(work); work(); for (auto& t : th) t.join(); }
    void dumpArray(Img& im, int layers, int cols, const char* path) {   // for the self test: every layer side by side, a quarter size, cut-outs on pink
        const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; int S = im.w >> 1, rows = (layers + cols - 1) / cols; Buf b = makeBuf((VkDeviceSize)S * S * 4 * layers, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); once([&](VkCommandBuffer c) { bar(c, im.i, RO, TS, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1); VkBufferImageCopy k = {}; k.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; k.imageSubresource.mipLevel = 1; k.imageSubresource.layerCount = layers; k.imageExtent.width = k.imageExtent.height = S; k.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, im.i, TS, b.b, 1, &k); bar(c, im.i, TS, RO, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1); });
        std::vector<u8> px((size_t)S * cols * S * rows * 4, 0); bool cut = layers == NCARD; for (int l = 0; l < layers; l++) for (int y = 0; y < S; y++) for (int x = 0; x < S; x++) { const u8* s = b.p + ((size_t)l * S * S + (size_t)y * S + x) * 4; u8* d = &px[(((size_t)(l / cols) * S + y) * S * cols + (l % cols) * S + x) * 4]; if (cut && s[3] < 110) { d[0] = 210; d[1] = 170; d[2] = 200; } else memcpy(d, s, 3); } writePngFile(path, S * cols, S * rows, px.data(), S * cols * 4); freeBuf(b); }
    // a texture with a full CPU-made mip chain. keepAlpha rescales each mip's alpha so cut-out leaves don't thin out far away
    Img makeTex(int w, int h, int ch, const std::vector<u8>& px, bool keepAlpha) {
        std::vector<std::vector<u8>> lv; lv.push_back(px); int mw = w, mh = h; auto cover = [&](const std::vector<u8>& p) { size_t n = 0, t = 0; for (size_t i = 3; i < p.size(); i += 4) { t++; n += p[i] > 107; } return n / (float)t; }; float c0 = keepAlpha ? cover(px) : 0;
        while (mw > 1 || mh > 1) { int nw = tmax(1, mw / 2), nh = tmax(1, mh / 2); const std::vector<u8>& s = lv.back(); std::vector<u8> d((size_t)nw * nh * ch);
            for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) { int x0 = tmin(x * 2, mw - 1), x1 = tmin(x * 2 + 1, mw - 1), y0 = tmin(y * 2, mh - 1), y1 = tmin(y * 2 + 1, mh - 1); for (int k = 0; k < ch; k++) d[(y * nw + x) * ch + k] = (u8)((s[(y0 * mw + x0) * ch + k] + s[(y0 * mw + x1) * ch + k] + s[(y1 * mw + x0) * ch + k] + s[(y1 * mw + x1) * ch + k] + 2) / 4); }
            mw = nw; mh = nh; lv.push_back(d); }
        if (keepAlpha) for (size_t l = 1; l < lv.size(); l++) { float lo = 0.5f, hi = 4; for (int it = 0; it < 12; it++) { float m = (lo + hi) / 2; std::vector<u8> t = lv[l]; for (size_t i = 3; i < t.size(); i += 4) t[i] = (u8)tmin(255.0f, t[i] * m); if (cover(t) < c0) lo = m; else hi = m; } for (size_t i = 3; i < lv[l].size(); i += 4) lv[l][i] = (u8)tmin(255.0f, lv[l][i] * lo); }
        int mips = (int)lv.size(); size_t tot = 0; for (auto& l : lv) tot += (l.size() + 15) & ~15; Buf st = makeBuf(tot, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::vector<VkBufferImageCopy> rg; size_t at = 0;
        for (int l = 0; l < mips; l++) { memcpy(st.p + at, lv[l].data(), lv[l].size()); VkBufferImageCopy b = {}; b.bufferOffset = at; b.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.imageSubresource.mipLevel = l; b.imageSubresource.layerCount = 1; b.imageExtent.width = tmax(1, w >> l); b.imageExtent.height = tmax(1, h >> l); b.imageExtent.depth = 1; rg.push_back(b); at += (lv[l].size() + 15) & ~15; }
        Img im = makeImg(w, h, ch == 4 ? CF : VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, mips);
        once([&](VkCommandBuffer c) { bar(c, im.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, mips);
            vkCmdCopyBufferToImage(c, st.b, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, mips, rg.data()); bar(c, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, mips); });
        freeBuf(st); return im;
    }
    void fillTex(Img& im, const void* p, size_t n, int layers) {   // plain pixels, no mips, into an image made with makeImg
        Buf st = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(st.p, p, n); VkBufferImageCopy k = {}; k.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; k.imageSubresource.layerCount = layers; k.imageExtent.width = im.w; k.imageExtent.height = im.h; k.imageExtent.depth = 1;
        once([&](VkCommandBuffer c) { bar(c, im.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); vkCmdCopyBufferToImage(c, st.b, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &k); bar(c, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); });
        freeBuf(st);
    }
    // the stars take a second longer than the rest, so they're worked out behind the title screen. The self test waits for them when a picture needs them
    void stars(float want) {
        if (starUp) return; if (!star) { if (want <= 0) return; star = new StarMap; starMapStart(star); } if (!hwnd && want > 0) while (!star->done) Sleep(5); if (!star->done) return;
        VKC(vkDeviceWaitIdle(dev)); fillTex(texStar, star->px.data(), star->px.size(), 1); LOG("stars: baked in %.2f s, %.2f of it the Milky Way", star->seconds, star->band); std::vector<uint8_t>().swap(star->px); starUp = true;
    }
    void writeTex(VkDescriptorSet s, int bind, VkSampler sm, VkImageView v) { VkDescriptorImageInfo ii = { sm, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = s; x.dstBinding = bind; x.descriptorCount = 1; x.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; x.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &x, 0, 0); }

    enum { VL_NONE, VL_WORLD, VL_CAR, VL_FX, VL_UI };
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depth, bool dtest, bool dwrite, bool blend, int layout, int samples, bool a2c = false, bool bias = false, const int* spec = 0) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkSpecializationMapEntry se[2] = { { 0, 0, 4 }, { 1, 4, 4 } }; VkSpecializationInfo sp = { 2, se, 8, spec }; if (spec) st[1].pSpecializationInfo = &sp;
        VkVertexInputBindingDescription bd[2] = { { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } }; std::vector<VkVertexInputAttributeDescription> at; int nb = 1;
        const VkFormat F3 = VK_FORMAT_R32G32B32_SFLOAT, F4 = VK_FORMAT_R32G32B32A32_SFLOAT, F2 = VK_FORMAT_R32G32_SFLOAT, S8 = VK_FORMAT_R8G8B8A8_SNORM, S16 = VK_FORMAT_R16G16B16A16_SNORM; auto add = [&](u32 l, u32 b, VkFormat f, u32 o) { VkVertexInputAttributeDescription a = { l, b, f, o }; at.push_back(a); };
        if (layout == VL_WORLD) { bd[0].stride = sizeof(Vtx); nb = 2; add(0, 0, F3, 0); add(1, 0, S8, 12); add(2, 0, CF, 16); add(3, 0, F2, 20); add(4, 1, F4, 0); add(5, 1, F4, 16); add(6, 1, CF, 32); }
        if (layout == VL_CAR) { bd[0].stride = sizeof(CarVtx); add(0, 0, F3, 0); add(1, 0, S16, 12); add(2, 0, S16, 20); add(3, 0, S16, 28); }
        if (layout == VL_FX) { bd[0].stride = sizeof(FxV); add(0, 0, F3, 0); add(1, 0, CF, 12); add(2, 0, F4, 16); }
        if (layout == VL_UI) { bd[0].stride = sizeof(UiV); add(0, 0, F2, 0); add(1, 0, F2, 8); add(2, 0, CF, 16); }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (at.size()) { vi.vertexBindingDescriptionCount = nb; vi.pVertexBindingDescriptions = bd; vi.vertexAttributeDescriptionCount = (u32)at.size(); vi.pVertexAttributeDescriptions = at.data(); }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1; if (bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.5f; rs.depthBiasSlopeFactor = 2.2f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = (VkSampleCountFlagBits)samples; ms.alphaToCoverageEnable = a2c && samples > 1;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = dtest; ds.depthWriteEnable = dwrite; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = depth ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
#define SPV(n) spv_##n, sizeof spv_##n
    void makeScenePipes() {
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, true, true, true, false, VL_WORLD, msaa, true);
        pCar = makePipe(SPV(car_vert), SPV(car_frag), plScene, SF, true, true, true, false, VL_CAR, msaa);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, true, false, false, VL_NONE, msaa);
        pFx = makePipe(SPV(fx_vert), SPV(fx_frag), plScene, SF, true, true, false, true, VL_FX, msaa);
    }
    void freeScenePipes() { vkDestroyPipeline(dev, pWorld, 0); vkDestroyPipeline(dev, pCar, 0); vkDestroyPipeline(dev, pSky, 0); vkDestroyPipeline(dev, pFx, 0); }

    void init(HWND w, HINSTANCE hi, bool vs, int hw, int hh, const std::vector<u8>& noise, const std::vector<u8>& font, int fw, int fh) {
        hwnd = w; vsync = vs; shotPath[0] = 0; fr = 0; frameNo = 0; sc = 0; surf = 0; dirty = false; sceneReady = false; renderScale = 1; msaa = curMsaa = 4; OW = hw; OH = hh; Img z = {}; msC = msD = color = uiMs = uiL = out = shadow = z; for (int i = 0; i < NB; i++) bloom[i] = z; memset(&readback, 0, sizeof readback); star = 0; starUp = false; std::thread skies([=] { if (w || hw != 64) skyLutBake(gLut); });
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "HEATLINE"; ai.apiVersion = VK_API_VERSION_1_3; const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (w) { VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf)); }
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 1; if (surf) vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        VkPhysicalDeviceFeatures2 have = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; vkGetPhysicalDeviceFeatures2(pd, &have);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceFeatures en = {}; en.samplerAnisotropy = have.features.samplerAnisotropy;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; di.pEnabledFeatures = &en; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandBufferCount = 1;
        for (int i = 0; i < FIF; i++) { VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); ca.commandPool = pool[i]; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i])); }
        VKC(vkCreateCommandPool(dev, &pi, 0, &upPool)); ca.commandPool = upPool; VKC(vkAllocateCommandBuffers(dev, &ca, &upCb));
        shadow = makeImg(SHADOW * 2, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 16; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        VkSamplerCreateInfo sr = sm; sr.addressModeU = sr.addressModeV = sr.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; if (en.samplerAnisotropy) { sr.anisotropyEnable = VK_TRUE; sr.maxAnisotropy = tmin(8.0f, props.limits.maxSamplerAnisotropy); } VKC(vkCreateSampler(dev, &sr, 0, &sampRep));
        VkSamplerCreateInfo ss = sm; ss.maxLod = 0; ss.compareEnable = VK_TRUE; ss.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &ss, 0, &sampShadow));
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; VkDescriptorSetLayoutBinding b[7]; for (u32 i = 0; i < 7; i++) { VkDescriptorSetLayoutBinding x = { i, i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VF, 0 }; b[i] = x; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 7; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb[NB + 2]; for (u32 i = 0; i < NB + 2; i++) { VkDescriptorSetLayoutBinding x = { i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; pb[i] = x; }
        dl.pBindings = pb; dl.bindingCount = NB + 2; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost)); dl.bindingCount = 1; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslOne));
        VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64 } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 32; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i]));
        da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost)); da.pSetLayouts = &dslOne; for (int i = 0; i < NB; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsDown[i])); VKC(vkAllocateDescriptorSets(dev, &da, &dsUi));
        VkPushConstantRange prg = { VF, 0, 128 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &prg;
        li.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene)); li.pSetLayouts = &dslPost; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.pSetLayouts = &dslOne; VKC(vkCreatePipelineLayout(dev, &li, 0, &plOne));
        makeScenePipes();
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, true, false, VL_WORLD, 1, false, true); pCarShadow = makePipe(SPV(carshadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, true, false, VL_CAR, 1, false, true);
        pDown = makePipe(SPV(sky_vert), SPV(down_frag), plOne, SF, false, false, false, false, VL_NONE, 1); pPost = makePipe(SPV(sky_vert), SPV(post_frag), plPost, CF, false, false, false, false, VL_NONE, 1); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plOne, CF, false, false, false, true, VL_UI, 4);
        texNoise = makeTex(512, 512, 4, noise, false); texFont = makeTex(fw, fh, 1, font, false); { int N = !w && hw == 64 ? 16 : props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 1024 : 512; ULONGLONG t0 = GetTickCount64(); if (N >= 64) makeBakers(); int t1 = (int)(GetTickCount64() - t0); texMat = bakeArray(false, N); texCard = bakeArray(true, N); if (N >= 64) for (VkPipeline p : pBake) vkDestroyPipeline(dev, p, 0); LOG("textures: %d px, painted in %d ms, %d of it compiling", N, (int)(GetTickCount64() - t0), t1); }
        { ULONGLONG t0 = GetTickCount64(); skies.join(); const VkImageUsageFlags SU = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; texSky = makeImg(LUT_AZ, LUT_EL, SF, SU, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1, LUT_N); texStar = makeImg(STAR_W, STAR_H, CF, SU, VK_IMAGE_ASPECT_COLOR_BIT);
          once([&](VkCommandBuffer c) { bar(c, texSky.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); bar(c, texStar.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); });
          if (gLut.ready) { fillTex(texSky, gLut.px.data(), gLut.px.size() * 2, LUT_N); LOG("skies: baked in %.2f s, waited %d ms for them", gLut.seconds, (int)(GetTickCount64() - t0)); } if (w) { star = new StarMap; starMapStart(star); } }
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = dsScene[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0);
            writeTex(dsScene[i], 1, sampShadow, shadow.v); writeTex(dsScene[i], 2, sampRep, texNoise.v); writeTex(dsScene[i], 3, samp, texCard.v); writeTex(dsScene[i], 4, sampRep, texMat.v); writeTex(dsScene[i], 5, samp, texSky.v); writeTex(dsScene[i], 6, sampRep, texStar.v); }
        writeTex(dsUi, 0, samp, texFont.v); Inst id = {}; id.s = id.sy = 1; id.r = id.g = id.b = id.a = 255; identity = uploadBuf(&id, sizeof id);
        if (w) makeSwap(); else makeTargets();
    }
    void makeTargets() {
        W = tmax(16, (int)(OW * renderScale)); H = tmax(16, (int)(OH * renderScale)); curScale = renderScale; if (msaa != curMsaa) { freeScenePipes(); makeScenePipes(); curMsaa = msaa; }
        freeImg(msC); freeImg(msD); freeImg(color); freeImg(uiMs); freeImg(uiL); freeImg(out); freeBuf(readback); for (int i = 0; i < NB; i++) freeImg(bloom[i]);
        const VkImageUsageFlags CA = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, SA = VK_IMAGE_USAGE_SAMPLED_BIT; const VkImageAspectFlags C = VK_IMAGE_ASPECT_COLOR_BIT;
        color = makeImg(W, H, SF, CA | SA, C); if (msaa > 1) msC = makeImg(W, H, SF, CA, C, msaa); msD = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, msaa);
        uiMs = makeImg(OW, OH, CF, CA, C, 4); uiL = makeImg(OW, OH, CF, CA | SA, C); out = makeImg(OW, OH, CF, CA | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, C); readback = makeBuf((VkDeviceSize)OW * OH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        writeTex(dsPost, 0, samp, color.v); for (int i = 0; i < NB; i++) { bloom[i] = makeImg(tmax(1, W >> (i + 1)), tmax(1, H >> (i + 1)), SF, CA | SA, C); writeTex(dsPost, 1 + i, samp, bloom[i].v); writeTex(dsDown[i], 0, samp, i ? bloom[i - 1].v : color.v); } writeTex(dsPost, NB + 1, samp, uiL.v);
        LOG("targets: %dx%d scene, %dx%d window, %dx msaa", W, H, OW, OH, msaa);
    }
    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; } if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]); semDone.clear();
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        OW = (int)e.width; OH = (int)e.height; makeTargets(); dirty = false; return true;
    }
    float zn = 0.2f, zf = 5000.0f; float cascR[2] = { 34, 190 };
    static void set4(float* d, vec3 v, float w) { d[0] = v.x; d[1] = v.y; d[2] = v.z; d[3] = w; }
    void fillUbo(u8* dst, const FrameDesc& f) {
        static ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[14] = B;
        vec3 sd = norm(f.sun), fwd = -sd, rt = norm(cross(fwd, fabsf(fwd.y) > 0.99f ? V(1, 0, 0) : V(0, 1, 0))), u2 = cross(rt, fwd);
        for (int k = 0; k < 2; k++) { float R = cascR[k], D = R + 260; vec3 C = f.shadowC - f.cam; if (k == 1) C = C + V(f.f.x, 0, f.f.z) * 120.0f; else C = C + V(f.f.x, 0, f.f.z) * 14.0f; float texel = 2 * R / SHADOW;
            double wr = dot(rt, C + f.cam), wu = dot(u2, C + f.cam); float cr = dot(rt, C) - (float)(wr - floor(wr / texel) * texel), cu = dot(u2, C) - (float)(wu - floor(wu / texel) * texel);
            float row[3][4] = { { rt.x / R, rt.y / R, rt.z / R, -cr / R }, { u2.x / R, u2.y / R, u2.z / R, -cu / R }, { fwd.x / (2 * D), fwd.y / (2 * D), fwd.z / (2 * D), 0.5f - dot(fwd, C) / (2 * D) } };
            for (int rr = 0; rr < 3; rr++) for (int c = 0; c < 4; c++) u.sh[k][c * 4 + rr] = row[rr][c]; u.sh[k][15] = 1; }
        set4(u.cam, f.cam, f.time); set4(u.camR, f.r, f.tx); set4(u.camU, f.u, f.ty); set4(u.camF, f.f, 0); set4(u.sun, sd, f.amb); set4(u.sunCol, f.sunCol, f.shadowK); set4(u.skyTop, f.skyTop, f.night); set4(u.horizon, f.horizon, f.fogD); set4(u.ground, f.ground, f.tunnel);
        std::vector<std::pair<float, int>> ord; for (size_t i = 0; i < f.lights.size(); i++) { float dd = len(f.lights[i].pos - f.cam) - f.lights[i].radius; if (dd < 400) ord.push_back(std::make_pair(dd, (int)i)); } std::sort(ord.begin(), ord.end()); int nl = (int)tmin((size_t)24, ord.size());
        for (int k = 0; k < nl; k++) { const Light& L = f.lights[ord[k].second]; set4(u.lp[k], L.pos - f.cam, L.radius); set4(u.lc[k], L.col, 0); }
        u.misc[0] = f.region; u.misc[1] = f.clouds; u.misc[2] = f.wet; u.misc[3] = (float)nl; u.misc2[0] = f.studio; u.misc2[1] = f.snow; u.misc2[2] = f.rain; u.misc2[3] = f.wrath;set4(u.hlp, f.hlPos - f.cam, f.hlOn); set4(u.hld, norm(f.hlDir), 0); set4(u.hlc, f.hlCol, 0); set4(u.sky, f.skyTint, gLut.ready ? f.skyLayer : -1); set4(u.glow, f.glow, f.disc); u.sky2[0] = starUp ? f.stars : 0; memcpy(dst, &u, sizeof u);
    }
    void view(VkCommandBuffer c, int x, int y, int w, int h) { VkViewport vp = { (float)x, (float)y, (float)w, (float)h, 0, 1 }; VkRect2D sr = { { x, y }, { (u32)w, (u32)h } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
    void begin(VkCommandBuffer c, VkImageView col, VkImageView res, VkImageView dep, int w, int h, bool clear) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = col; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = res ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
        if (res) { ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = res; ca.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; }
        da.imageView = dep; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = col ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = col ? 1 : 0; ri.pColorAttachments = &ca; if (dep) ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); view(c, 0, 0, w, h);
    }
    void drawWorld(VkCommandBuffer c, const std::vector<MeshDraw>& v) { VkDeviceSize z[2] = { 0, 0 }; for (const MeshDraw& d : v) { if (!d.m || !d.m->count) continue; VkBuffer b[2] = { d.m->buf.b, d.inst ? d.inst->b : identity.b }; vkCmdBindVertexBuffers(c, 0, 2, b, z); vkCmdDraw(c, d.m->count, d.inst ? d.n : 1, 0, d.inst ? d.first : 0); } }

    void draw(const FrameDesc& f) {
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; const VkPipelineBindPoint GP = VK_PIPELINE_BIND_POINT_GRAPHICS;
        if (hwnd) { if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; } } if (renderScale != curScale || msaa != curMsaa) { VKC(vkDeviceWaitIdle(dev)); makeTargets(); }
        stars(f.stars); VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); frameNo++; bury(); u32 im = 0;
        if (hwnd) { VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); }
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(ubo[fr].p, f); VkDeviceSize fxAt = 0, uiAt = DYN_BYTES / 2; size_t nf = tmin(f.fx.size() * sizeof(FxV), (size_t)DYN_BYTES / 2), nu = tmin(f.ui.size() * sizeof(UiV), (size_t)DYN_BYTES / 2); if (nf) memcpy(dyn[fr].p + fxAt, f.fx.data(), nf); if (nu) memcpy(dyn[fr].p + uiAt, f.ui.data(), nu);
        const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT; const VkImageAspectFlags DP = VK_IMAGE_ASPECT_DEPTH_BIT;
        // ---- the sun's shadows, near and far
        bar(c, shadow.i, UN, DA, FS, 0, DS, DW, DP); begin(c, 0, 0, shadow.v, SHADOW * 2, SHADOW, true); vkCmdBindDescriptorSets(c, GP, plScene, 0, 1, &dsScene[fr], 0, 0);
        if (f.shadowK > 0.01f) for (int k = 0; k < 2; k++) { view(c, k * SHADOW, 0, SHADOW, SHADOW); CarPush pc; memset(&pc, 0, sizeof pc); pc.p1[3] = (float)k; vkCmdBindPipeline(c, GP, pShadow); vkCmdPushConstants(c, plScene, VF, 0, sizeof pc, &pc); drawWorld(c, f.shadow[k]);
            vkCmdBindPipeline(c, GP, pCarShadow); VkDeviceSize z = 0; for (const CarDraw& d : f.cars) { if (!d.shadow || !d.m->count) continue; pc = d.pc; pc.p1[3] = (float)k; vkCmdPushConstants(c, plScene, VF, 0, sizeof pc, &pc); vkCmdBindVertexBuffers(c, 0, 1, &d.m->buf.b, &z); vkCmdDraw(c, d.m->count, 1, 0, 0); } }
        vkCmdEndRendering(c); bar(c, shadow.i, DA, RO, DS, DW, FS, SR, DP);
        // ---- the scene
        bar(c, color.i, UN, CA, FS, 0, CO, CW); if (msaa > 1) bar(c, msC.i, UN, CA, CO, CW, CO, CW); bar(c, msD.i, UN, DA, DS, DW, DS, DW, DP);
        begin(c, msaa > 1 ? msC.v : color.v, msaa > 1 ? color.v : 0, msD.v, W, H, true); vkCmdBindDescriptorSets(c, GP, plScene, 0, 1, &dsScene[fr], 0, 0); VkDeviceSize z = 0;
        vkCmdBindPipeline(c, GP, pCar); for (const CarDraw& d : f.cars) { if (!d.m->count) continue; vkCmdPushConstants(c, plScene, VF, 0, sizeof d.pc, &d.pc); vkCmdBindVertexBuffers(c, 0, 1, &d.m->buf.b, &z); vkCmdDraw(c, d.m->count, 1, 0, 0); }
        vkCmdBindPipeline(c, GP, pWorld); drawWorld(c, f.world); vkCmdBindPipeline(c, GP, pSky); vkCmdDraw(c, 3, 1, 0, 0);
        if (nf) { vkCmdBindPipeline(c, GP, pFx); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &fxAt); vkCmdDraw(c, (u32)(nf / sizeof(FxV) / 3 * 3), 1, 0, 0); }
        vkCmdEndRendering(c); bar(c, color.i, CA, RO, CO, CW, FS, SR);
        for (int i = 0; i < NB; i++) { Img& d = bloom[i]; int sw = i ? bloom[i - 1].w : W, sh = i ? bloom[i - 1].h : H; bar(c, d.i, UN, CA, FS, 0, CO, CW); begin(c, d.v, 0, 0, d.w, d.h, false); float pc[4] = { 1.0f / sw, 1.0f / sh, i ? 0.0f : 1.0f, f.exposure };
            vkCmdBindPipeline(c, GP, pDown); vkCmdBindDescriptorSets(c, GP, plOne, 0, 1, &dsDown[i], 0, 0); vkCmdPushConstants(c, plOne, VF, 0, 16, pc); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, d.i, CA, RO, CO, CW, FS, SR); }
        // ---- the HUD in its own layer, then everything together
        bar(c, uiMs.i, UN, CA, CO, CW, CO, CW); bar(c, uiL.i, UN, CA, FS, 0, CO, CW); begin(c, uiMs.v, uiL.v, 0, OW, OH, true);
        if (nu) { float res[4] = { (float)OW, (float)OH, 0, 0 }; vkCmdBindPipeline(c, GP, pUi); vkCmdBindDescriptorSets(c, GP, plOne, 0, 1, &dsUi, 0, 0); vkCmdPushConstants(c, plOne, VF, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &uiAt); vkCmdDraw(c, (u32)(nu / sizeof(UiV) / 3 * 3), 1, 0, 0); }
        vkCmdEndRendering(c); bar(c, uiL.i, CA, RO, CO, CW, FS, SR);
        bar(c, out.i, UN, CA, TR, 0, CO, CW); begin(c, out.v, 0, 0, OW, OH, false);
        { vec3 s = norm(f.sun); float dz = dot(s, f.f), sx = 0.5f, sy = 0.5f, k = 0; if (dz > 0.05f) { sx = 0.5f + 0.5f * dot(s, f.r) / dz / f.tx; sy = 0.5f - 0.5f * dot(s, f.u) / dz / f.ty; float off = tmax(fabsf(sx - 0.5f), fabsf(sy - 0.5f)); k = f.shafts * (1 - smooth(0.45f, 1.1f, off)); }
          float pc[24] = { (float)OW, (float)OH, f.time, f.fade, f.exposure, f.bloom, f.vignette, f.sat, f.flashCol.x, f.flashCol.y, f.flashCol.z, f.flash, f.blur, f.glitch, sx, sy, k, f.contrast, f.dim, 0, f.tint.x, f.tint.y, f.tint.z, 0 };
          vkCmdBindPipeline(c, GP, pPost); vkCmdBindDescriptorSets(c, GP, plPost, 0, 1, &dsPost, 0, 0); vkCmdPushConstants(c, plPost, VF, 0, sizeof pc, pc); vkCmdDraw(c, 3, 1, 0, 0); }
        vkCmdEndRendering(c); bar(c, out.i, CA, TS, CO, CW, TR, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = OW; bc.imageExtent.height = OH; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, out.i, TS, readback.b, 1, &bc); }
        if (hwnd) { const VkImageLayout TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; bar(c, scImg[im], UN, TD, TR, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1; b.srcOffsets[1].x = OW; b.srcOffsets[1].y = OH; b.srcOffsets[1].z = 1; b.dstOffsets[1].x = (int)scExt.width; b.dstOffsets[1].y = (int)scExt.height; b.dstOffsets[1].z = 1;
            vkCmdBlitImage(c, out.i, TS, scImg[im], TD, 1, &b, VK_FILTER_NEAREST); bar(c, scImg[im], TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0); }
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci;
        if (hwnd) { ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; }
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr])); if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePngFile(shotPath, OW, OH, readback.p, OW * 4); shotPath[0] = 0; }
        if (hwnd) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); }
        fr = (fr + 1) % FIF;
    }
    void shutdown() { vkDeviceWaitIdle(dev); if (sc) vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); if (surf) vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0); }   // the driver frees the rest with the device
};
