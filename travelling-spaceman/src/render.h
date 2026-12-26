// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// A frame: sun shadows, the world in HDR with 4x antialiasing (and next to it how far each spot is out of focus), the blur of what is, glow, then the letters on top.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "font_satellite.h"
#include "shaders_spv.h"

struct Vtx { vec3 p, n; float ao, m; };
struct UiV { float x, y, u, v; u32 c; float m, a, b, r; };
struct vec4 { float x, y, z, w; };
static inline vec4 v4(vec3 a, float w = 0) { vec4 r = { a.x, a.y, a.z, w }; return r; }
struct Inst { vec4 w[3], tint, misc; };
struct Glob { float vp[16], sh[16]; vec4 cam, sun, up, man, sa, sb, sc, rx, ry, rz, fix, foc; };
struct Cmd { int pipe; u32 first, count, inst; bool shadow; };
struct FrameIn { std::vector<Inst> inst; std::vector<Cmd> cmd; std::vector<UiV> ui; Glob g; float fade = 0, blur = 0; };   // blur: how far what is out of focus is smeared, in pixels on a screen 720 high
enum { P_SOLID, P_BLEND, P_SKY, P_SHADOW, P_BLOOM, P_DOF, P_POST, P_UI, P_N };

static u32 crc32b(const u8* d, size_t n, u32 c = 0) { static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; } c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; }
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    // deflate, one block with the fixed codes: whatever came up in the last 32 KB is written as a pointer back to it
    u32 acc = 0; int nb = 0; auto put = [&](u32 v, int n) { acc |= v << nb; nb += n; while (nb >= 8) { z.push_back((u8)acc); acc >>= 8; nb -= 8; } }; auto code = [&](u32 v, int n) { u32 r = 0; for (int i = 0; i < n; i++) r |= (v >> i & 1) << (n - 1 - i); put(r, n); };
    auto sym = [&](int s) { if (s < 144) code(0x30 + s, 8); else if (s < 256) code(0x190 + s - 144, 9); else if (s < 280) code(s - 256, 7); else code(0xC0 + s - 280, 8); };
    static const int LB[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }, DB[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    put(1, 1); put(1, 2); const int N = (int)raw.size(); std::vector<int> seen(1 << 16, -1); auto slot = [&](int p) { return ((raw[p] | raw[p + 1] << 8 | raw[p + 2] << 16 | (u32)raw[p + 3] << 24) * 0x9E3779B1u) >> 16; };
    for (int p = 0; p < N;) {
        int best = 0, dist = 0; if (p + 4 <= N) { int& s = seen[slot(p)]; const int row = w * 3 + 1; for (int q : { s, p - row, p - 3 }) if (q >= 0 && q < p && p - q <= 32768) { int n = 0; while (n < 258 && p + n < N && raw[q + n] == raw[p + n]) n++; if (n > best) { best = n; dist = p - q; } } s = p; }
        if (best < 4) { sym(raw[p++]); continue; } int l = 28, d = 29; while (LB[l] > best) l--; while (DB[d] > dist) d--; sym(257 + l); put(best - LB[l], l < 8 || l == 28 ? 0 : l / 4 - 1); code(d, 5); put(dist - DB[d], d < 4 ? 0 : d / 2 - 1); for (int k = 1; k < best; k += 3) if (p + k + 4 <= N) seen[slot(p + k)] = p + k; p += best;
    }
    sym(256); if (nb) put(0, 8 - nb);
    u32 ad = (b << 16) | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc32b((const u8*)ty, 4); c = crc32b(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); LOG("%d KB: %s", (int)(z.size() / 1024), path); fclose(f);
}

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
 X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) \
 X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SHADOW = 2048; static const VkFormat SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT, CF = VK_FORMAT_R8_UNORM; static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; }; struct Img { VkImage i; VkDeviceMemory m; VkImageView v; }; struct Push { vec4 a, b; };
    static const u32 MAX_INST = 30000, MAX_UI = 60000;
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D ext, bl, df; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, headless = false, canGrab = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0;
    Buf instB[FIF], globB[FIF], uiB[FIF], mesh = {}, readback = {}; Img depth = {}, color = {}, scene = {}, blA = {}, blB = {}, cocM = {}, coc = {}, dfA = {}, dfB = {}, own = {}, font = {}, shad = {}; char shotPath[512] = ""; int shotW = 1280, shotH = 720;
    VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler samp, sampCmp; VkPipeline pipes[P_N];

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool gpu = false) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, gpu ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (!gpu) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits ms = VK_SAMPLE_COUNT_1_BIT) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = 1; ci.arrayLayers = 1; ci.samples = ms; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0)); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }
    VkPipeline makePipe(int id, const u32* vs, size_t vn, const u32* fs, size_t fn) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2] = {}; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); if (fs) { mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1])); }
        const bool w3 = id <= P_SKY, blend = id == P_BLEND || id == P_UI, sha = id == P_SHADOW;
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
        if (id <= P_BLEND || sha) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},{2,0,VK_FORMAT_R32G32_SFLOAT,24} }; memcpy(at, a, sizeof a); na = sha ? 1 : 3; }
        if (id == P_UI) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32A32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_UNORM,16},{2,0,VK_FORMAT_R32G32B32A32_SFLOAT,20} }; memcpy(at, a, sizeof a); na = 3; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = w3 ? MS : VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dz = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dz.depthTestEnable = id <= P_BLEND || sha; dz.depthWriteEnable = id == P_SOLID || sha; dz.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; } const VkPipelineColorBlendAttachmentState bas[2] = { ba, ba };
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = sha ? 0 : w3 ? 2 : 1; bs.pAttachments = bas; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        const VkFormat cf[2] = { w3 || id == P_BLOOM || id == P_DOF ? SF : scFmt, CF }; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = bs.attachmentCount; ri.pColorAttachmentFormats = cf; if (w3 || sha) ri.depthAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = fs ? 2 : 1; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dz; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); if (m[1]) vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS; m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    template<class F> void once(F f) {
        VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bb)); f(cb[0]); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));
    }
    Img upload(const std::vector<u8>& px, int w, int h, VkFormat f) {
        Img im = makeImg(w, h, f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT); Buf s = makeBuf(px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(s.p, px.data(), px.size()); VkBufferImageCopy r = {}; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageExtent.width = w; r.imageExtent.height = h; r.imageExtent.depth = 1;
        once([&](VkCommandBuffer c) { bar(c, im.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); vkCmdCopyBufferToImage(c, s.b, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r); bar(c, im.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); }); freeBuf(s); return im;
    }
    void setMesh(const std::vector<Vtx>& v) {
        VkDeviceSize n = v.size() * sizeof(Vtx); Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(s.p, v.data(), n); mesh = makeBuf(n, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        once([&](VkCommandBuffer c) { VkBufferCopy r = { 0, 0, n }; vkCmdCopyBuffer(c, s.b, mesh.b, 1, &r); VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT; m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; m.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT; m.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }); freeBuf(s);
    }
    void init(HWND w, HINSTANCE hi, const Font& fo) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "Travelling Spaceman"; ai.apiVersion = VK_API_VERSION_1_3; const char* xt[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME }; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = xt; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf)); u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME; VkPhysicalDeviceFeatures fe = {}; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; di.pEnabledFeatures = &fe; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i])); VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            instB[i] = makeBuf(sizeof(Inst) * MAX_INST, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); globB[i] = makeBuf(sizeof(Glob), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); uiB[i] = makeBuf(sizeof(UiV) * MAX_UI, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp)); sm.compareEnable = VK_TRUE; sm.compareOp = VK_COMPARE_OP_GREATER_OR_EQUAL; VKC(vkCreateSampler(dev, &sm, 0, &sampCmp));
        font = upload(fo.px, Font::AW, Font::AH, VK_FORMAT_R8_UNORM); shad = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; VkDescriptorSetLayoutBinding b[10]; for (int i = 0; i < 10; i++) { VkDescriptorSetLayoutBinding x = { (u32)i, i < 2 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 }; b[i] = x; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 10; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl)); VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 * FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8 * FIF } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); VkDescriptorBufferInfo bi[2] = { { instB[i].b, 0, VK_WHOLE_SIZE }, { globB[i].b, 0, VK_WHOLE_SIZE } }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.descriptorCount = 2; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wd.pBufferInfo = bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); setTex(i, 2, samp, font.v); setTex(i, 3, sampCmp, shad.v); }
        VkPushConstantRange pr3 = { VF, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr3; li.setLayoutCount = 1; li.pSetLayouts = &dsl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        pipes[P_SOLID] = makePipe(P_SOLID, SPV(world_vert), SPV(world_frag)); pipes[P_BLEND] = makePipe(P_BLEND, SPV(world_vert), SPV(world_frag)); pipes[P_SKY] = makePipe(P_SKY, SPV(full_vert), SPV(sky_frag)); pipes[P_SHADOW] = makePipe(P_SHADOW, SPV(shadow_vert), 0, 0); pipes[P_BLOOM] = makePipe(P_BLOOM, SPV(full_vert), SPV(bloom_frag)); pipes[P_DOF] = makePipe(P_DOF, SPV(full_vert), SPV(dof_frag)); pipes[P_POST] =makePipe(P_POST, SPV(full_vert), SPV(post_frag)); pipes[P_UI] = makePipe(P_UI, SPV(ui_vert), SPV(ui_frag)); makeSwap();
    }
    void setTex(int i, int bind, VkSampler s, VkImageView v) { VkDescriptorImageInfo ii = { s, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.dstBinding = bind; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
    void targets() {
        freeImg(depth); freeImg(color); freeImg(scene); freeImg(blA); freeImg(blB); bl.width = tmax(1u, ext.width / 4); bl.height = tmax(1u, ext.height / 4); const VkImageUsageFlags CA = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, SA = VK_IMAGE_USAGE_SAMPLED_BIT; const VkImageAspectFlags AC = VK_IMAGE_ASPECT_COLOR_BIT;
        depth = makeImg(ext.width, ext.height, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, MS); color = makeImg(ext.width, ext.height, SF, CA, AC, MS); scene = makeImg(ext.width, ext.height, SF, CA | SA, AC); blA = makeImg(bl.width, bl.height, SF, CA | SA, AC); blB = makeImg(bl.width, bl.height, SF, CA | SA, AC); for (int i = 0; i < FIF; i++) { setTex(i, 4, samp, scene.v); setTex(i, 5, samp, blA.v); setTex(i, 6, samp, blB.v); }
        for (Img* m : { &cocM, &coc, &dfA, &dfB }) freeImg(*m); df.width = tmax(1u, ext.width / 2); df.height = tmax(1u, ext.height / 2); cocM = makeImg(ext.width, ext.height, CF, CA, AC, MS); coc = makeImg(ext.width, ext.height, CF, CA | SA, AC); dfA = makeImg(df.width, df.height, SF, CA | SA, AC); dfB = makeImg(df.width, df.height, SF, CA | SA, AC); for (int i = 0; i < FIF; i++) { setTex(i, 7, samp, coc.v); setTex(i, 8, samp, dfA.v); setTex(i, 9, samp, dfB.v); }
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev)); if (headless) { freeImg(own); ext.width = shotW; ext.height = shotH; own = makeImg(shotW, shotH, scFmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT); scImg.assign(1, own.i); scView.assign(1, own.v); canGrab = true; targets(); dirty = false; return true; }
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; canGrab = (c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (canGrab ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0);
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e;
        for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = scImg[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &scView[i])); } targets(); dirty = false; return true;
    }
    void frame(const FrameIn& in, float time) {
        if (dirty && !makeSwap()) return; VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX));
        u32 img = 0; const VkImageLayout endL = headless ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; VkResult ar = headless ? VK_SUCCESS : vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (ar < 0) VKC(ar); VKC(vkResetFences(dev, 1, &fence[fr]));
        VkCommandBuffer c = cb[fr]; VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb));
        size_t ni = tmin(in.inst.size(), (size_t)MAX_INST); memcpy(instB[fr].p, in.inst.data(), ni * sizeof(Inst)); memcpy(globB[fr].p, &in.g, sizeof(Glob)); const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT; const VkImageLayout UL = VK_IMAGE_LAYOUT_UNDEFINED, CL = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, RL = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, ZL = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0); VkDeviceSize zero = 0; vkCmdBindVertexBuffers(c, 0, 1, &mesh.b, &zero);
        auto att = [&](VkImageView v, VkImageLayout l, VkAttachmentLoadOp lo, VkAttachmentStoreOp st) { VkRenderingAttachmentInfo a = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; a.imageView = v; a.imageLayout = l; a.loadOp = lo; a.storeOp = st; return a; };
        auto begin = [&](u32 w, u32 h, const VkRenderingAttachmentInfo* ca, const VkRenderingAttachmentInfo* da, u32 many = 1) { VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = ca ? many : 0; ri.pColorAttachments = ca; ri.pDepthAttachment = da; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D rc = { { 0, 0 }, { w, h } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &rc); };
        auto push = [&](float x, float y, float z, float w) { Push p = {}; p.a.x = x; p.a.y = y; p.a.z = z; p.a.w = w; vkCmdPushConstants(c, pl, VF, 0, sizeof p, &p); }; push(0, 0, 0, 0);
        // sun
        bar(c, shad.i, UL, ZL, DT | FS, DW, DT, DW | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); { VkRenderingAttachmentInfo da = att(shad.v, ZL, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE); begin(SHADOW, SHADOW, 0, &da); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_SHADOW]); for (const Cmd& k : in.cmd) if (k.shadow && k.inst < ni) vkCmdDraw(c, k.count, 1, k.first, k.inst); vkCmdEndRendering(c); }
        bar(c, shad.i, ZL, RL, DT, DW, FS, SR, VK_IMAGE_ASPECT_DEPTH_BIT);
        // world
        bar(c, scene.i, UL, CL, CO | FS, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW); bar(c, color.i, UL, CL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW); bar(c, depth.i, UL, ZL, DT, DW, DT, DW | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        for (VkImage i : { coc.i, cocM.i }) bar(c, i, UL, CL, CO | FS, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW);
        { VkRenderingAttachmentInfo ca[2] = { att(color.v, CL, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE), att(cocM.v, CL, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE) }, da = att(depth.v, ZL, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE); for (int k = 0; k < 2; k++) { ca[k].resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca[k].resolveImageView = k ? coc.v : scene.v; ca[k].resolveImageLayout = CL; } begin(ext.width, ext.height, ca, &da, 2);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_SKY]); vkCmdDraw(c, 3, 1, 0, 0); for (int pass = 0; pass < 2; pass++) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[pass]); for (const Cmd& k : in.cmd) if (k.pipe == pass && k.inst < ni) vkCmdDraw(c, k.count, 1, k.first, k.inst); } vkCmdEndRendering(c); }
        bar(c, scene.i, CL, RL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR);
        bar(c, coc.i, CL, RL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR);
        // out of focus: half as big, then smeared over a disc
        const float soft = in.blur * ext.height / 720.0f; if (soft > 0) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_DOF]); for (int k = 0; k < 2; k++) { Img& t = k ? dfB : dfA; if (soft <= 0) { bar(c, t.i, UL, RL, FS, 0, FS, SR); continue; } bar(c, t.i, UL, CL, CO | FS, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW); VkRenderingAttachmentInfo ca = att(t.v, CL, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE); begin(df.width, df.height, &ca, 0); push((float)k, soft / ext.width, soft / ext.height, 0); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, t.i, CL, RL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR); }
        // glow: pick the bright parts, blur across, blur down
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_BLOOM]); for (int k = 0; k < 3; k++) { Img& t = k == 1 ? blB : blA; bar(c, t.i, UL, CL, CO | FS, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW); VkRenderingAttachmentInfo ca = att(t.v, CL, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE); begin(bl.width, bl.height, &ca, 0); push((float)k, k == 1 ? 1.4f / bl.width : 0, k == 2 ? 1.4f / bl.height : 0, 0); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, t.i, CL, RL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR); }
        bar(c, scImg[img], UL, CL, CO, 0, CO, CW); { VkRenderingAttachmentInfo ca = att(scView[img], CL, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE); begin(ext.width, ext.height, &ca, 0); }
        push(in.fade, ext.width / (float)ext.height, time, soft); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_POST]); vkCmdDraw(c, 3, 1, 0, 0);
        size_t nu = tmin(in.ui.size(), (size_t)MAX_UI); if (nu) { memcpy(uiB[fr].p, in.ui.data(), nu * sizeof(UiV)); push((float)ext.width, (float)ext.height, 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[P_UI]); vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &zero); vkCmdDraw(c, (u32)nu, 1, 0, 0); }
        vkCmdEndRendering(c); bool grab = shotPath[0] && canGrab; const VkImageLayout TL = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        if (grab) { VkDeviceSize need = (VkDeviceSize)ext.width * ext.height * 4; if (readback.size < need) { freeBuf(readback); readback = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT); } bar(c, scImg[img], CL, TL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            VkBufferImageCopy rg = {}; rg.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; rg.imageSubresource.layerCount = 1; rg.imageExtent.width = ext.width; rg.imageExtent.height = ext.height; rg.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, scImg[img], TL, readback.b, 1, &rg); bar(c, scImg[img], TL, endL, VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_NONE, 0);
        } else bar(c, scImg[img], CL, endL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
        VKC(vkEndCommandBuffer(c)); VkSemaphoreSubmitInfo wsi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; wsi.semaphore = semAcq[fr]; wsi.stageMask = CO; VkSemaphoreSubmitInfo ssi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ssi.semaphore = headless ? VK_NULL_HANDLE : semDone[img]; ssi.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi; if (!headless) { si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wsi; si.pSignalSemaphoreInfos = &ssi; } VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (!headless) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r); }
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); int w2 = ext.width, h2 = ext.height; std::vector<u8> rgb((size_t)w2 * h2 * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < (size_t)w2 * h2; i++) { const u8* s = readback.p + i * 4; rgb[i * 3] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2]; } writePng(shotPath, rgb.data(), w2, h2); shotPath[0] = 0; }
        fr = (fr + 1) % FIF;
    }
};
