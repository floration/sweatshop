// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// One frame: two shadow maps, the scene in HDR with MSAA (how much of everything is in quality.h), light marched through the air at half size, bloom, tone map, UI.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "geom.h"
#include "quality.h"
#include "font_kerf.h"
#include "shaders_spv.h"

struct UiV { float x, y, u, v; u32 c; float k, a, b; };
struct SceneU { float vp[16], ivp[16], sh[2][16], cam[4], sunD[4], sunC[4], skyC[4], gndC[4], fogC[4], wind[4], misc[4]; };
struct Inst { float m[12]; float a[4], b[4]; };
struct GBuf { VkBuffer b = 0; VkDeviceMemory m = 0; u8* p = 0; VkDeviceSize size = 0; };
struct Draw { int pipe; VkBuffer vb, ib; u32 first, count, inst, ninst; };   // pipe 0 solid, 1 leaves, 2 the light on wood that still needs work. vb 0: the static buffer, ib 0: no indices
struct FrameIn { SceneU u; std::vector<Inst> inst; std::vector<Draw> main, sh[2]; Mesh leaf, fx; std::vector<UiV> ui; float time = 0, expo = 1, black = 0, blur = 0, tired = 0, hurt = 0, glow = 0; int w = 1, h = 1, gfx = GFX_HIGH; };

static u32 crc32b(const u8* d, size_t n, u32 c = 0) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc32b((const u8*)ty, 4); c = crc32b(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
 X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) \
 X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCreateQueryPool) X(vkGetQueryPoolResults) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, BL = 6; static const VkFormat SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT; static const u32 MAXI = 96000;
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; int w, h; }; struct Push { float a[4], b[4]; };
    static const VkDeviceSize DYN_BYTES = 12 * 1024 * 1024, UI_BYTES = 6 * 1024 * 1024;

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D ext; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, headless = false, canGrab = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; u64 frameNo = 0; GBuf dyn[FIF], uiB[FIF], ub[FIF], ib[FIF], stat, stage, fontS, atlasS, readback; std::vector<std::pair<GBuf, u64>> dead;
    Img fontI, atlasI, shadow = {}, ms = {}, dz = {}, dr = {}, scene = {}, air = {}, comp = {}, own = {}, bl[BL] = {}; bool uploaded = false; char shotPath[512] = ""; VkQueryPool qp = 0; float gpuMs[4] = {}; /* shadows, scene, air, the rest */ std::vector<VkBufferImageCopy> atlasRg;
    VkPipelineLayout pl; VkDescriptorSetLayout dsl, dsl1; VkDescriptorPool dpool; VkDescriptorSet ds[FIF], dsAir, dsComp, dsPost, dsBl[BL + 1]; VkSampler samp, sampA, sampS; VkPipeline pSky, pMesh, pLeaf, pShadow, pFx, pAir, pComp, pDown, pUp, pPost, pUi, pGlow[2]; Font font; VkSampleCountFlagBits SC = VK_SAMPLE_COUNT_4_BIT; int level = -1; /* of QUAL; -1: none yet, the first frame sets it */

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    GBuf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host = true) {
        GBuf b; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); bool have = false;
        if (host && !(use & (VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT))) { // straight into the card's own memory where the PC allows it; cut trunks are drawn several times a frame
            const VkMemoryPropertyFlags F = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT; for (u32 i = 0; i < mp.memoryTypeCount && !have; i++) if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & F) == F && mp.memoryHeaps[mp.memoryTypes[i].heapIndex].size > (1ull << 30)) { VkMemoryAllocateInfo a2 = ai; a2.memoryTypeIndex = i; have = vkAllocateMemory(dev, &a2, 0, &b.m) == VK_SUCCESS; } }
        if (!have) VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(GBuf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = GBuf(); }
    void retire(GBuf& b) { if (b.b) dead.push_back({ b, frameNo + FIF + 1 }); b = GBuf(); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, VkSampleCountFlagBits s = VK_SAMPLE_COUNT_1_BIT, int mips = 1) {
        Img m = {}; m.w = w; m.h = h; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 }; ci.mipLevels = mips; ci.arrayLayers = 1; ci.samples = s; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }

    struct PD { const u32* vs; size_t vn; const u32* fs; size_t fn; int layout; int depth; int blend; VkFormat cf; bool msaa; bool a2c; };   // depth: 0 none, 1 test, 2 test and write, 3 shadow map.  blend: 0 none, 1 premultiplied, 2 alpha, 3 add
    std::vector<std::pair<PD, VkPipeline*>> sceneP;   // the pipelines that depend on the number of samples, so on the graphics setting
    VkPipeline makePipe(const PD& d) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = d.vn; mi.pCode = d.vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = d.fn; mi.pCode = d.fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
        if (d.layout == 1) { bd.stride = sizeof(Vtx); at[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }; at[2] = { 2, 0, VK_FORMAT_R32G32_SFLOAT, 16 }; at[3] = { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, 24 }; na = 4; }
        if (d.layout == 2) { bd.stride = sizeof(UiV); at[0] = { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R32G32_SFLOAT, 8 }; at[2] = { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 }; at[3] = { 3, 0, VK_FORMAT_R32G32B32_SFLOAT, 20 }; na = 4; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1; if (d.depth == 3) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.5f; rs.depthBiasSlopeFactor = 2.0f; }
        VkPipelineMultisampleStateCreateInfo mm = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; mm.rasterizationSamples = d.msaa ? SC : VK_SAMPLE_COUNT_1_BIT; mm.alphaToCoverageEnable = d.a2c;
        VkPipelineDepthStencilStateCreateInfo zs = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; zs.depthTestEnable = d.depth > 0; zs.depthWriteEnable = d.depth >= 2; zs.depthCompareOp = d.depth == 3 ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (d.blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = d.blend == 2 ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = d.blend == 3 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = d.depth == 3 ? 0 : 1; bs.pAttachments = &ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = d.depth == 3 ? 0 : 1; ri.pColorAttachmentFormats = &d.cf; if (d.msaa || d.depth == 3) ri.depthAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &mm; ci.pDepthStencilState = &zs; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS; m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void setImg(VkDescriptorSet s, int bind, VkImageView v, VkSampler sm) { VkDescriptorImageInfo ii = { sm, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = s; w.dstBinding = bind; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }

    void init(HWND w, HINSTANCE hi, const Mesh& statics) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "HEARTWOOD"; ai.apiVersion = VK_API_VERSION_1_3; const char* xt[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = xt; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 5; sm.mipLodBias = -0.4f; VKC(vkCreateSampler(dev, &sm, 0, &sampA)); sm.mipLodBias = 0; sm.maxLod = 0; sm.compareEnable = VK_TRUE; sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &sm, 0, &sampS));
        font.bake(); fontS = makeBuf(font.px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(fontS.p, font.px.data(), font.px.size()); fontI = makeImg(Font::AW, Font::AH, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        { Atlas at; at.bake(); std::vector<std::vector<u8>> mips; at.mips(mips); size_t tot = 0; for (auto& l : mips) tot += l.size(); atlasS = makeBuf(tot, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); size_t o = 0; for (size_t l = 0; l < mips.size(); l++) { memcpy(atlasS.p + o, mips[l].data(), mips[l].size()); VkBufferImageCopy r = {}; r.bufferOffset = o; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l, 0, 1 }; r.imageExtent = { (u32)Atlas::W >> l, (u32)Atlas::H >> l, 1 }; atlasRg.push_back(r); o += mips[l].size(); } atlasI = makeImg(Atlas::W, Atlas::H, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, (int)mips.size()); }
        stage = makeBuf(statics.size() * sizeof(Vtx), VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(stage.p, statics.data(), statics.size() * sizeof(Vtx)); stat = makeBuf(stage.size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, false); LOG("static geometry: %.1f MB", stage.size / 1048576.0);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uiB[i] = makeBuf(UI_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); ub[i] = makeBuf(sizeof(SceneU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); ib[i] = makeBuf(sizeof(Inst) * MAXI, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; const VkDescriptorType SB = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, IS = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        VkDescriptorSetLayoutBinding b[5] = { { 0, SB, 1, VF, 0 }, { 1, SB, 1, VF, 0 }, { 2, IS, 1, VF, 0 }, { 3, IS, 1, VF, 0 }, { 4, IS, 1, VF, 0 } }, b1[3] = { { 0, IS, 1, VF, 0 }, { 1, IS, 1, VF, 0 }, { 2, IS, 1, VF, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 5; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl)); dl.bindingCount = 3; dl.pBindings = b1; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl1));
        VkDescriptorPoolSize ps[2] = { { SB, 2 * FIF }, { IS, 3 * FIF + 3 * (BL + 4) } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + BL + 4; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        auto alloc = [&](VkDescriptorSetLayout l) { VkDescriptorSet s; VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &l; VKC(vkAllocateDescriptorSets(dev, &da, &s)); return s; };
        for (int i = 0; i < FIF; i++) { ds[i] = alloc(dsl); VkDescriptorBufferInfo bi[2] = { { ub[i].b, 0, VK_WHOLE_SIZE }, { ib[i].b, 0, VK_WHOLE_SIZE } }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.descriptorCount = 2; wd.descriptorType = SB; wd.pBufferInfo = bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); setImg(ds[i], 2, fontI.v, samp); setImg(ds[i], 3, atlasI.v, sampA); }
        dsAir = alloc(dsl1); dsComp = alloc(dsl1); dsPost = alloc(dsl1); for (auto& s : dsBl) s = alloc(dsl1);
        VkPushConstantRange pr3 = { VF, 0, sizeof(Push) }; VkDescriptorSetLayout sl[2] = { dsl, dsl1 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr3; li.setLayoutCount = 2; li.pSetLayouts = sl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        PD d[13] = { { SPV(full_vert), SPV(sky_frag), 0, 1, 0, SF, true, false }, { SPV(mesh_vert), SPV(mesh_frag), 1, 2, 0, SF, true, false }, { SPV(leaf_vert), SPV(leaf_frag), 1, 2, 0, SF, true, true }, { SPV(shadow_vert), SPV(shadow_frag), 1, 3, 0, SF, false, false }, { SPV(fx_vert), SPV(fx_frag), 1, 1, 1, SF, true, false },
            { SPV(full_vert), SPV(air_frag), 0, 0, 0, SF, false, false }, { SPV(full_vert), SPV(comp_frag), 0, 0, 0, SF, false, false }, { SPV(full_vert), SPV(bloom_frag), 0, 0, 0, SF, false, false }, { SPV(full_vert), SPV(bloom_frag), 0, 0, 3, SF, false, false }, { SPV(full_vert), SPV(post_frag), 0, 0, 0, scFmt, false, false }, { SPV(ui_vert), SPV(ui_frag), 2, 0, 2, scFmt, false, false },
            { SPV(glow_vert), SPV(glow_frag), 1, 1, 1, SF, true, false }, { SPV(glow_vert), SPV(glow_frag), 1, 0, 1, SF, true, false } };
        VkPipeline* pp[13] = { &pSky, &pMesh, &pLeaf, &pShadow, &pFx, &pAir, &pComp, &pDown, &pUp, &pPost, &pUi, &pGlow[0], &pGlow[1] }; for (int i = 0; i < 13; i++) { *pp[i] = 0; if (d[i].msaa) sceneP.push_back({ d[i], pp[i] }); else *pp[i] = makePipe(d[i]); } dirty = true; /* the first frame makes the rest, once the saved setting is known */
    }
    void setLevel(int l) { // everything the graphics setting changes on this side: samples, shadow maps, size of the picture
        VKC(vkDeviceWaitIdle(dev)); level = l; const Quality& k = QUAL[l]; const VkSampleCountFlags can = props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts; SC = can & k.msaa ? (VkSampleCountFlagBits)k.msaa : VK_SAMPLE_COUNT_4_BIT; /* every card can do 4 */
        for (auto& p : sceneP) { if (*p.second) vkDestroyPipeline(dev, *p.second, 0); *p.second = makePipe(p.first); } int s = k.shadow; while ((u32)s * 2 > props.limits.maxImageDimension2D) s /= 2;
        freeImg(shadow); shadow = makeImg(s * 2, s, DF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); for (int i = 0; i < FIF; i++) setImg(ds[i], 4, shadow.v, sampS); if (!dirty) targets(); LOG("graphics: %s, picture %.0f%%, %d samples, shadows %d", k.name, k.scale * 100, (int)SC, s);
    }
    void targets() {
        freeImg(ms); freeImg(dz); freeImg(dr); freeImg(scene); freeImg(air); freeImg(comp); for (Img& b : bl) freeImg(b); const float k = QUAL[level].scale; int w = tmax(1, (int)(ext.width * k + 0.5f)), h = tmax(1, (int)(ext.height * k + 0.5f)); const VkImageUsageFlags U = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        ms = makeImg(w, h, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, SC); dz = makeImg(w, h, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, SC); dr = makeImg(w, h, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        scene = makeImg(w, h, SF, U); air = makeImg(tmax(1, w / 2), tmax(1, h / 2), SF, U); comp = makeImg(w, h, SF, U); for (Img& b : bl) { w = tmax(1, w / 2); h = tmax(1, h / 2); b = makeImg(w, h, SF, U); }
        auto set3 = [&](VkDescriptorSet s, VkImageView a, VkImageView b, VkImageView c) { setImg(s, 0, a, samp); setImg(s, 1, b, samp); setImg(s, 2, c, samp); }; set3(dsAir, dr.v, dr.v, dr.v); set3(dsComp, dr.v, scene.v, air.v); set3(dsPost, comp.v, bl[0].v, bl[0].v); set3(dsBl[0], comp.v, comp.v, comp.v); for (int i = 0; i < BL; i++) set3(dsBl[i + 1], bl[i].v, bl[i].v, bl[i].v);
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev));
        if (headless) { freeImg(own); ext.width = 1280; ext.height = 720; own = makeImg(1280, 720, scFmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); scImg.assign(1, own.i); scView.assign(1, own.v); canGrab = true; targets(); dirty = false; return true; }
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; canGrab = (c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (canGrab ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0);
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e;
        for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = scImg[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &scView[i])); }
        targets(); dirty = false; return true;
    }
    void upload(VkCommandBuffer c) { // once: fonts, foliage pictures and every static shape
        const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CP = VK_PIPELINE_STAGE_2_COPY_BIT; const VkImageLayout TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, RL = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        for (Img* m : { &fontI, &atlasI }) bar(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, TD, VK_PIPELINE_STAGE_2_NONE, 0, CP, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkBufferImageCopy rg = {}; rg.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; rg.imageExtent = { (u32)fontI.w, (u32)fontI.h, 1 }; vkCmdCopyBufferToImage(c, fontS.b, fontI.i, TD, 1, &rg); vkCmdCopyBufferToImage(c, atlasS.b, atlasI.i, TD, (u32)atlasRg.size(), atlasRg.data());
        for (Img* m : { &fontI, &atlasI }) bar(c, m->i, TD, RL, CP, VK_ACCESS_2_TRANSFER_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); VkBufferCopy bc = { 0, 0, stage.size }; vkCmdCopyBuffer(c, stage.b, stat.b, 1, &bc);
        VkMemoryBarrier2 mb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; mb.srcStageMask = CP; mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; mb.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT; mb.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &mb; vkCmdPipelineBarrier2(c, &d); retire(stage); retire(atlasS); uploaded = true;
    }
    void begin(VkCommandBuffer c, VkImageView color, int w, int h, VkAttachmentLoadOp load, VkImageView resolve = 0, VkImageView z = 0, VkImageView zres = 0, float zclear = 0) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = color; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = load; ca.storeOp = resolve ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE; if (resolve) { ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = resolve; ca.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; }
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = z; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = zres ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = zclear; if (zres) { da.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT; da.resolveImageView = zres; da.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; }
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)w, (u32)h }; ri.layerCount = 1; ri.colorAttachmentCount = color ? 1 : 0; ri.pColorAttachments = &ca; if (z) ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); view(c, 0, w, h);
    }
    static void view(VkCommandBuffer c, int x, int w, int h) { VkViewport vp = { (float)x, 0, (float)w, (float)h, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp); VkRect2D s = { { x, 0 }, { (u32)w, (u32)h } }; vkCmdSetScissor(c, 0, 1, &s); }
    void frame(const FrameIn& in) {
        if (in.gfx != level) setLevel(in.gfx); if (dirty && !makeSwap()) return; VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX));
        u32 img = 0; const VkImageLayout endL = headless ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; VkResult ar = headless ? VK_SUCCESS : vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (ar < 0) VKC(ar); VKC(vkResetFences(dev, 1, &fence[fr]));
        frameNo++; for (size_t i = 0; i < dead.size();) if (dead[i].second <= frameNo) { freeBuf(dead[i].first); dead[i] = dead.back(); dead.pop_back(); } else i++;
        VkCommandBuffer c = cb[fr]; VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb)); if (!uploaded) upload(c);
        memcpy(ub[fr].p, &in.u, sizeof in.u); memcpy(ib[fr].p, in.inst.data(), tmin<size_t>(in.inst.size(), MAXI) * sizeof(Inst)); size_t cap = DYN_BYTES / sizeof(Vtx), nl = tmin(in.leaf.size(), cap), nf = tmin(in.fx.size(), cap - nl); if (nl) memcpy(dyn[fr].p, in.leaf.data(), nl * sizeof(Vtx)); if (nf) memcpy(dyn[fr].p + nl * sizeof(Vtx), in.fx.data(), nf * sizeof(Vtx));
        const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        const VkImageLayout UL = VK_IMAGE_LAYOUT_UNDEFINED, CL = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, RL = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, ZL = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkImageAspectFlags DA = VK_IMAGE_ASPECT_DEPTH_BIT; const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; VkDeviceSize zero = 0;
        auto pipe = [&](VkPipeline p) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); }; auto push = [&](float a, float b, float d, float e, float f = 0, float g = 0) { Push p = { { a, b, d, e }, { f, g, 0, 0 } }; vkCmdPushConstants(c, pl, VF, 0, sizeof p, &p); }; auto set1 = [&](VkDescriptorSet s) { vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 1, 1, &s, 0, 0); };
        VkBuffer lastV = 0; auto draw = [&](const Draw& d) { VkBuffer v = d.vb ? d.vb : stat.b; if (v != lastV) { vkCmdBindVertexBuffers(c, 0, 1, &v, &zero); lastV = v; } if (!d.ninst || !d.count || d.inst + d.ninst > MAXI) return; if (d.ib) { vkCmdBindIndexBuffer(c, d.ib, 0, VK_INDEX_TYPE_UINT32); vkCmdDrawIndexed(c, d.count, d.ninst, d.first, 0, d.inst); } else vkCmdDraw(c, d.count, d.ninst, d.first, d.inst); };
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
        if (!qp) { VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 5 * FIF; VKC(vkCreateQueryPool(dev, &qc, 0, &qp)); } else if (frameNo > FIF) { u64 ts[5]; if (vkGetQueryPoolResults(dev, qp, fr * 5, 5, sizeof ts, ts, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) for (int i = 0; i < 4; i++) gpuMs[i] = (float)((ts[i + 1] - ts[i]) * (double)props.limits.timestampPeriod * 1e-6); }
        vkCmdResetQueryPool(c, qp, fr * 5, 5); auto stamp = [&](int i) { vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, fr * 5 + i); }; stamp(0);
        // shadows, both maps side by side in one picture
        bar(c, shadow.i, UL, ZL, FS, 0, DT, DW, DA); begin(c, 0, shadow.w, shadow.h, VK_ATTACHMENT_LOAD_OP_CLEAR, 0, shadow.v, 0, 1); pipe(pShadow); for (int s = 0; s < 2; s++) { view(c, s * shadow.h, shadow.h, shadow.h); int last = -1; for (const Draw& d : in.sh[s]) { if (d.pipe != last) { push((float)s, (float)d.pipe, 0, 0); last = d.pipe; } draw(d); } } vkCmdEndRendering(c); bar(c, shadow.i, ZL, RL, DT, DW, FS, SR, DA);
        stamp(1); // the scene
        bar(c, ms.i, UL, CL, CO, CW, CO, CW); bar(c, scene.i, UL, CL, CO | FS, CW, CO, CW); bar(c, dz.i, UL, ZL, DT, DW, DT, DW, DA); bar(c, dr.i, UL, ZL, FS | DT | CO, 0, DT | CO, DW | CW, DA);
        begin(c, ms.v, ms.w, ms.h, VK_ATTACHMENT_LOAD_OP_DONT_CARE, scene.v, dz.v, dr.v, 0); for (int p = 0; p < 2; p++) { pipe(p ? pLeaf : pMesh); for (const Draw& d : in.main) if (d.pipe == p) draw(d); } if (nl) { Draw d = { 1, dyn[fr].b, 0, 0, (u32)nl, 0, 1 }; draw(d); }
        pipe(pSky); vkCmdDraw(c, 3, 1, 0, 0); if (nf) { pipe(pFx); Draw d = { 1, dyn[fr].b, 0, (u32)nl, (u32)nf, 0, 1 }; draw(d); } if (in.glow > 0) for (int k = 0; k < 2; k++) { pipe(pGlow[k]); push((float)k, in.glow, 0, 0); for (const Draw& d : in.main) if (d.pipe == 2) draw(d); } vkCmdEndRendering(c); bar(c, scene.i, CL, RL, CO, CW, FS, SR); bar(c, dr.i, ZL, RL, DT | CO, DW | CW, FS, SR, DA);
        stamp(2); // light in the air, then put together
        auto full = [&](Img& t, VkPipeline p, VkDescriptorSet s, float a, float b, float d, float e) { bar(c, t.i, UL, CL, FS | CO, 0, CO, CW); begin(c, t.v, t.w, t.h, VK_ATTACHMENT_LOAD_OP_DONT_CARE); pipe(p); set1(s); push(a, b, d, e); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, t.i, CL, RL, CO, CW, FS, SR); };
        full(air, pAir, dsAir, 0, 0, 0, 0); full(comp, pComp, dsComp, 0, 0, 0, 0); stamp(3); for (int i = 0; i < BL; i++) { Img& s = i ? bl[i - 1] : comp; full(bl[i], pDown, dsBl[i], 1.0f / s.w, 1.0f / s.h, i ? 1.0f : 0.0f, 1); }
        for (int i = BL - 2; i >= 0; i--) { bar(c, bl[i].i, RL, CL, FS, SR, CO, CW); begin(c, bl[i].v, bl[i].w, bl[i].h, VK_ATTACHMENT_LOAD_OP_LOAD); pipe(pUp); set1(dsBl[i + 2]); push(1.0f / bl[i + 1].w, 1.0f / bl[i + 1].h, 2, 0.75f); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, bl[i].i, CL, RL, CO, CW, FS, SR); }
        bar(c, scImg[img], UL, CL, CO, 0, CO, CW); begin(c, scView[img], ext.width, ext.height, VK_ATTACHMENT_LOAD_OP_DONT_CARE); pipe(pPost); set1(dsPost); push(fmodf(in.time, 100), in.expo, in.black, in.blur, in.tired, in.hurt); vkCmdDraw(c, 3, 1, 0, 0);
        size_t nu = tmin(in.ui.size(), (size_t)(UI_BYTES / sizeof(UiV))); if (nu) { memcpy(uiB[fr].p, in.ui.data(), nu * sizeof(UiV)); pipe(pUi); push((float)in.w, (float)in.h, 0, 0); vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &zero); vkCmdDraw(c, (u32)nu, 1, 0, 0); } vkCmdEndRendering(c); bool grab = shotPath[0] && canGrab;
        if (grab) { VkDeviceSize need = (VkDeviceSize)ext.width * ext.height * 4; if (readback.size < need) { freeBuf(readback); readback = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT); }
            bar(c, scImg[img], CL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT); VkBufferImageCopy rg = {}; rg.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; rg.imageExtent = { ext.width, ext.height, 1 }; vkCmdCopyImageToBuffer(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &rg);
            bar(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, endL, VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_NONE, 0);
        } else bar(c, scImg[img], CL, endL, CO, CW, VK_PIPELINE_STAGE_2_NONE, 0);
        stamp(4); VKC(vkEndCommandBuffer(c)); VkSemaphoreSubmitInfo wsi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; wsi.semaphore = semAcq[fr]; wsi.stageMask = CO; VkSemaphoreSubmitInfo ssi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ssi.semaphore = headless ? VK_NULL_HANDLE : semDone[img]; ssi.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi; if (!headless) { si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wsi; si.pSignalSemaphoreInfos = &ssi; } VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (!headless) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r); }
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); int w2 = ext.width, h2 = ext.height; std::vector<u8> rgb((size_t)w2 * h2 * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < (size_t)w2 * h2; i++) { const u8* s = readback.p + i * 4; rgb[i * 3] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2]; } writePng(shotPath, rgb.data(), w2, h2); shotPath[0] = 0; }
        fr = (fr + 1) % FIF;
    }
};
