// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// The game hands over a list of commands. Doorways are drawn with the stencil buffer: mark the opening, push it to the far
// plane, draw the other place inside it, then put the opening's own depth back.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "world.h"
#include "shaders_spv.h"

struct UiV { float x, y; u32 c; };
struct ViewU { float vp[16]; float cam[4], fog[4], lamp[4], lampCol[4], clip[4], pc[4], pr[4], misc[4], right[4], up[4], fwd[4]; };
enum Pipe { P_SKY, P_WORLD, P_BLEND, P_MARK, P_FAR, P_BACK, P_N };
struct Rect { int x, y, w, h; };
struct Cmd { int pipe, stencil, view, buf; u32 first, count; Rect sc; bool nearDepth; };   // buf: -1 this frame's geometry, else room*2+layer
struct FrameIn { std::vector<ViewU> views; std::vector<Cmd> cmds; std::vector<VV> dyn; std::vector<UiV> ui; float fade, fear, time, taken; int w, h; };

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
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceFormatProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
 X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetStencilReference) \
 X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBuffer) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, MAXV = 64; static const VkFormat SF = VK_FORMAT_R16G16B16A16_SFLOAT;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct Push { u32 view, flag; float f0, f1; float p[4]; };
    static const VkDeviceSize DYN_BYTES = 24 * 1024 * 1024, UI_BYTES = 6 * 1024 * 1024;

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd;
    VkSwapchainKHR sc = 0; VkFormat scFmt, DF; VkExtent2D ext; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, headless = false, canGrab = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; u64 frameNo = 0;
    Buf dynB[FIF], uiB[FIF], viewB[FIF], occS[FIF], occG = {}, readback = {}; Img depth = {}, scene = {}, own = {}; char shotPath[512] = "";
    VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler samp; VkPipeline pipes[P_N], pPost, pUi;
    struct Dead { Buf b; u64 at; }; std::vector<Dead> grave; Buf meshB[R_N * 2] = {}; u32 meshN[R_N * 2] = {}; int meshVer[R_N] = {};

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool gpu = false) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, gpu ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (!gpu) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0)); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }

    struct PD { const u32* vs; size_t vn; const u32* fs; size_t fn; int layout; bool dt, dw, color, blend; VkCompareOp cmp; bool sten; VkStencilOp pass; bool toSwap; };
    VkPipeline makePipe(const PD& d) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = d.vn; mi.pCode = d.vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = d.fn; mi.pCode = d.fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[5] = {}; int na = 0;
        if (d.layout == 1) { bd.stride = sizeof(VV); VkVertexInputAttributeDescription a[5] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16},{3,0,VK_FORMAT_R8G8B8A8_UNORM,20},{4,0,VK_FORMAT_R32_UINT,24} }; memcpy(at, a, sizeof a); na = 5; }
        if (d.layout == 2) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_UNORM,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dz = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dz.depthTestEnable = d.dt; dz.depthWriteEnable = d.dw; dz.depthCompareOp = d.cmp; dz.stencilTestEnable = d.sten;
        dz.front.compareOp = VK_COMPARE_OP_EQUAL; dz.front.failOp = dz.front.depthFailOp = VK_STENCIL_OP_KEEP; dz.front.passOp = d.pass; dz.front.compareMask = dz.front.writeMask = 255; dz.back = dz.front;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = d.color ? 15 : 0; if (d.blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_STENCIL_REFERENCE }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 3; dn.pDynamicStates = dy;
        VkFormat cf = d.toSwap ? scFmt : SF; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; if (!d.toSwap) ri.depthAttachmentFormat = ri.stencilAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dz; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }

    void init(HWND w, HINSTANCE hi) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "AJAR"; ai.apiVersion = VK_API_VERSION_1_3; const char* xt[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = xt; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2 || !f2.features.shaderClipDistance) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME; VkPhysicalDeviceFeatures fe = {}; fe.shaderClipDistance = VK_TRUE;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; di.pEnabledFeatures = &fe; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q); VkFormatProperties dfp; DF = VK_FORMAT_D32_SFLOAT_S8_UINT; vkGetPhysicalDeviceFormatProperties(pd, DF, &dfp); if (!(dfp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)) DF = VK_FORMAT_D24_UNORM_S8_UINT;
        VkDeviceSize occN = (VkDeviceSize)NX * NY * NZ / 8; occG = makeBuf(occN, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            dynB[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uiB[i] = makeBuf(UI_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); viewB[i] = makeBuf(sizeof(ViewU) * MAXV, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); occS[i] = makeBuf(occN, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutBinding b[3] = { { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 }, { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 }, { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 3; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 * FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i]));
            VkDescriptorBufferInfo bi[2] = { { viewB[i].b, 0, VK_WHOLE_SIZE }, { occG.b, 0, VK_WHOLE_SIZE } }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.descriptorCount = 2; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wd.pBufferInfo = bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
        VkPushConstantRange pr3 = { VF, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr3; li.setLayoutCount = 1; li.pSetLayouts = &dsl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
#define SPV(n) spv_##n, sizeof spv_##n
        const VkCompareOp LE = VK_COMPARE_OP_LESS_OR_EQUAL, AL = VK_COMPARE_OP_ALWAYS; const VkStencilOp KP = VK_STENCIL_OP_KEEP;
        PD d[P_N] = { { SPV(sky_vert), SPV(sky_frag), 0, false, false, true, false, AL, true, KP, false }, { SPV(world_vert), SPV(world_frag), 1, true, true, true, false, LE, true, KP, false }, { SPV(world_vert), SPV(world_frag), 1, true, false, true, true, LE, true, KP, false },
            { SPV(world_vert), SPV(mask_frag), 1, true, false, false, false, LE, true, VK_STENCIL_OP_INCREMENT_AND_CLAMP, false }, { SPV(world_vert), SPV(mask_frag), 1, true, true, false, false, AL, true, KP, false }, { SPV(world_vert), SPV(mask_frag), 1, true, true, false, false, AL, true, VK_STENCIL_OP_DECREMENT_AND_CLAMP, false } };
        for (int i = 0; i < P_N; i++) pipes[i] = makePipe(d[i]);
        PD p1 = { SPV(sky_vert), SPV(post_frag), 0, false, false, true, false, AL, false, KP, true }, p2 = { SPV(ui_vert), SPV(ui_frag), 2, false, false, true, true, AL, false, KP, true }; pPost = makePipe(p1); pUi = makePipe(p2); makeSwap();
    }
    void targets() {
        freeImg(depth); freeImg(scene); depth = makeImg(ext.width, ext.height, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT); scene = makeImg(ext.width, ext.height, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { samp, scene.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.dstBinding = 2; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev));
        if (headless) { freeImg(own); ext.width = 1280; ext.height = 720; own = makeImg(1280, 720, scFmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT); scImg.assign(1, own.i); scView.assign(1, own.v); canGrab = true; targets(); dirty = false; return true; }
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; canGrab = (c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (canGrab ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0);
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e;
        for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = scImg[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &scView[i])); }
        targets(); dirty = false; return true;
    }
    void syncWorld(World& w, VkCommandBuffer c) {
        for (int r = 0; r < R_N; r++) { if (meshVer[r] == w.rooms[r].meshVer) continue; meshVer[r] = w.rooms[r].meshVer; for (int k = 0; k < 2; k++) { Buf& b = meshB[r * 2 + k]; if (b.b) { Dead d = { b, frameNo }; grave.push_back(d); b = Buf(); } auto& v = w.rooms[r].mesh[k]; meshN[r * 2 + k] = (u32)v.size(); if (v.empty()) continue; b = makeBuf(v.size() * sizeof(VV), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); memcpy(b.p, v.data(), v.size() * sizeof(VV)); } }
        if (!w.occDirty) return; w.occDirty = false; memcpy(occS[fr].p, w.occ.data(), occG.size); auto mb = [&](VkPipelineStageFlags2 a, VkAccessFlags2 x, VkPipelineStageFlags2 b, VkAccessFlags2 y) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = a; m.srcAccessMask = x; m.dstStageMask = b; m.dstAccessMask = y; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); };
        mb(VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkBufferCopy rg = { 0, 0, occG.size }; vkCmdCopyBuffer(c, occS[fr].b, occG.b, 1, &rg); mb(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    }
    void frame(World& w, const FrameIn& in) {
        if (dirty && !makeSwap()) return; VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX));
        u32 img = 0; const VkImageLayout endL = headless ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; VkResult ar = headless ? VK_SUCCESS : vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (ar < 0) VKC(ar);
        VKC(vkResetFences(dev, 1, &fence[fr])); frameNo++; for (size_t i = 0; i < grave.size();) { if (grave[i].at + FIF + 1 <= frameNo) { freeBuf(grave[i].b); grave[i] = grave.back(); grave.pop_back(); } else i++; }
        VkCommandBuffer c = cb[fr]; VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb));
        syncWorld(w, c); memcpy(viewB[fr].p, in.views.data(), tmin(in.views.size(), (size_t)MAXV) * sizeof(ViewU)); size_t nd = tmin(in.dyn.size(), (size_t)(DYN_BYTES / sizeof(VV))); if (nd) memcpy(dynB[fr].p, in.dyn.data(), nd * sizeof(VV));
        const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        bar(c, scene.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, CW); bar(c, scImg[img], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO, 0, CO, CW);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, DT, DW, DT, DW | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = scene.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depth.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; ri.pStencilAttachment = &da; const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        vkCmdBeginRendering(c, &ri); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0); int curP = -1, curB = -9; bool nearD = false; VkViewport vp = { 0, 0, (float)ext.width, (float)ext.height, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp); VkDeviceSize zero = 0; float sx = ext.width / (float)in.w, sy = ext.height / (float)in.h;
        for (const Cmd& k : in.cmds) {
            VkBuffer vb = 0; u32 count = k.count; if (k.pipe != P_SKY) { if (k.buf >= 0) { count = meshN[k.buf]; vb = meshB[k.buf].b; } else { vb = dynB[fr].b; if (k.first + k.count > nd) continue; } if (!count) continue; }
            if (k.pipe != curP) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipes[k.pipe]); curP = k.pipe; } if (vb && k.buf != curB) { vkCmdBindVertexBuffers(c, 0, 1, &vb, &zero); curB = k.buf; }
            if (k.nearDepth != nearD) { nearD = k.nearDepth; vp.maxDepth = nearD ? 0.02f : 1.0f; vkCmdSetViewport(c, 0, 1, &vp); }
            VkRect2D sr; sr.offset.x = tmax(0, (int)(k.sc.x * sx)); sr.offset.y = tmax(0, (int)(k.sc.y * sy)); int x1 = tmin((int)ext.width, (int)ceilf((k.sc.x + k.sc.w) * sx)), y1 = tmin((int)ext.height, (int)ceilf((k.sc.y + k.sc.h) * sy)); if (x1 <= sr.offset.x || y1 <= sr.offset.y) continue; sr.extent.width = x1 - sr.offset.x; sr.extent.height = y1 - sr.offset.y; vkCmdSetScissor(c, 0, 1, &sr);
            Push p = {}; p.view = k.view; p.flag = k.pipe == P_BLEND ? 1 : k.pipe == P_FAR ? 2 : 0; vkCmdPushConstants(c, pl, VF, 0, sizeof p, &p); vkCmdSetStencilReference(c, VK_STENCIL_FACE_FRONT_AND_BACK, k.stencil); vkCmdDraw(c, k.pipe == P_SKY ? 3 : count, 1, k.buf >= 0 || k.pipe == P_SKY ? 0 : k.first, 0);
        }
        vkCmdEndRendering(c); bar(c, scene.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        ca.imageView = scView[img]; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ri.pDepthAttachment = ri.pStencilAttachment = 0; vkCmdBeginRendering(c, &ri); vp.maxDepth = 1; VkRect2D full = { { 0, 0 }, ext }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &full);
        Push p = {}; p.p[0] = in.fade; p.p[1] = in.fear; p.p[2] = in.time; p.p[3] = in.taken; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdPushConstants(c, pl, VF, 0, sizeof p, &p); vkCmdDraw(c, 3, 1, 0, 0);
        size_t nu = tmin(in.ui.size(), (size_t)(UI_BYTES / sizeof(UiV))); if (nu) { memcpy(uiB[fr].p, in.ui.data(), nu * sizeof(UiV)); p.f0 = (float)in.w; p.f1 = (float)in.h; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, pl, VF, 0, sizeof p, &p); vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &zero); vkCmdDraw(c, (u32)nu, 1, 0, 0); }
        vkCmdEndRendering(c); bool grab = shotPath[0] && canGrab;
        if (grab) { VkDeviceSize need = (VkDeviceSize)ext.width * ext.height * 4; if (readback.size < need) { freeBuf(readback); readback = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT); }
            bar(c, scImg[img], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            VkBufferImageCopy rg = {}; rg.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; rg.imageSubresource.layerCount = 1; rg.imageExtent.width = ext.width; rg.imageExtent.height = ext.height; rg.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &rg);
            bar(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, endL, VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_NONE, 0);
        } else bar(c, scImg[img], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, endL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo wsi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; wsi.semaphore = semAcq[fr]; wsi.stageMask = CO; VkSemaphoreSubmitInfo ssi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ssi.semaphore = headless ? VK_NULL_HANDLE : semDone[img]; ssi.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi; if (!headless) { si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wsi; si.pSignalSemaphoreInfos = &ssi; }
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (!headless) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r); }
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); int w2 = ext.width, h2 = ext.height; std::vector<u8> rgb((size_t)w2 * h2 * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < (size_t)w2 * h2; i++) { const u8* s = readback.p + i * 4; rgb[i * 3] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2]; } writePng(shotPath, rgb.data(), w2, h2); shotPath[0] = 0; }
        fr = (fr + 1) % FIF;
    }
};
