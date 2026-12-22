// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to run.
// Per frame: sun shadow map -> HDR scene (opaque, sky, transparent; view distance in alpha) -> post pass -> UI -> blit to window.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

static const int ATLAS_W = 2048, ATLAS_H = 2048, MAT_TOTAL = 72;

struct Vtx { float x, y, z; i8 nx, ny, nz, pad; u8 r, g, b, a; float u, v; u8 mat, tex, flags, pad2; };
struct UiV { float x, y, u, v; u8 r, g, b, a; u8 mode, p1, p2, p3; };
struct ViewUbo {
    float vp[16], shadow[16], cam[4], camR[4], camU[4], camF[4], fogCol[4], fogP[4], skyTop[4], skyHor[4], sun[4], sunCol[4], ambCol[4], misc[4];
    float spotPos[4], spotDir[4], spotCol[4], clouds[4], lp[16][4], lc[16][4], mat[MAT_TOTAL * 4][4], post[8][4];
};
struct Frame {
    ViewUbo u; vec3 cam, r, up, f; float tx, ty; vec3 shadowC; float shadowR;
    std::vector<Vtx> opaque, trans; std::vector<UiV> ui;
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

static bool (*g_onShot)(const u8* rgba, int w, int h) = 0;   // the self-test sets this to gather small pictures onto one sheet; true means no file is wanted
static bool writePngFile(const char* path, int w, int h, const u8* rgba) {   // uncompressed PNG (stored deflate blocks)
    std::vector<u8> raw; raw.reserve((size_t)(w * 4 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgba + y * w * 4, rgba + (y + 1) * w * 4); }
    static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
    auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
    std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
    while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
    u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
    FILE* f = fopen(path, "wb"); if (!f) return false;
    auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
    auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 6, 0, 0, 0 };
    chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); return true;
}

struct Renderer {
    static const int FIF = 2, SHADOW = 2048;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize VB_BYTES = 40 * 1024 * 1024, UI_BYTES = 12 * 1024 * 1024;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf ubo[FIF], vb[FIF], uib[FIF], stage[FIF], readback;
    Img color, depth, final_, shadow, atlas, bloomA, bloomB; bool atlasLive;
    int BW, BH, W, H, scale, targetLines; std::vector<u8> atlasPx; int dirtyY0, dirtyY1;
    VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkPipelineLayout pl; VkSampler sampN, sampL, sampShadow;
    VkPipeline pWorld, pTrans, pSky, pShadow, pPost, pUi, pBloomH, pBloomV; char shotPath[512]; u32 lastVerts, lastUi;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use) {   // host visible, kept mapped
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // blend: 0 off, 1 premultiplied (UI), 2 scene transparency (destination alpha, which holds distance, is kept)
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, bool depthTest, bool depthWrite, int blend, int layout, bool bias = false) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[5] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[5] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16},{3,0,VK_FORMAT_R32G32_SFLOAT,20},{4,0,VK_FORMAT_R8G8B8A8_UINT,28} }; memcpy(at, a, sizeof a); na = 5; }
        if (layout == 2) { bd.stride = sizeof(Vtx); at[0].format = VK_FORMAT_R32G32B32_SFLOAT; na = 1; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,8},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16},{3,0,VK_FORMAT_R8G8B8A8_UINT,20} }; memcpy(at, a, sizeof a); na = 4; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        if (bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.5f; rs.depthBiasSlopeFactor = 2.0f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = depthTest; dss.depthWriteEnable = depthWrite; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
        if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = blend == 2 ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = blend == 2 ? VK_BLEND_FACTOR_ZERO : VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = blend == 2 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        if (cf == VK_FORMAT_UNDEFINED) ri.depthAttachmentFormat = DF; else { ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = depthTest ? DF : VK_FORMAT_UNDEFINED; }
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    void touchAtlas(int y0, int y1) { dirtyY0 = tmin(dirtyY0, tmax(0, y0)); dirtyY1 = tmax(dirtyY1, tmin(ATLAS_H, y1)); }

    void init(HWND w, HINSTANCE hi, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; sc = 0; dirty = false; atlasLive = false; lastVerts = lastUi = 0;
        memset(&color, 0, sizeof color); depth = final_ = shadow = atlas = bloomA = bloomB = color; memset(&readback, 0, sizeof readback);
        atlasPx.assign((size_t)ATLAS_W * ATLAS_H * 4, 0); dirtyY0 = 0; dirtyY1 = ATLAS_H;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
        if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "TWILIGHT"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        atlas = makeImg(ATLAS_W, ATLAS_H, CF, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &sampN));
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; VKC(vkCreateSampler(dev, &sm, 0, &sampL));
        sm.compareEnable = VK_TRUE; sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &sm, 0, &sampShadow));
        VkDescriptorSetLayoutBinding b[7] = {}; for (int i = 0; i < 7; i++) { b[i].binding = i; b[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 7; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps[2] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF * 6} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); }
        VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), SF, true, true, 0, 1); pTrans = makePipe(SPV(world_vert), SPV(world_frag), SF, true, false, 2, 1);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), SF, true, false, 0, 0); pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), VK_FORMAT_UNDEFINED, true, true, 0, 2, true);
        pBloomH = makePipe(SPV(post_vert), SPV(bloomh_frag), SF, false, false, 0, 0); pBloomV = makePipe(SPV(post_vert), SPV(bloomv_frag), SF, false, false, 0, 0);
        pPost = makePipe(SPV(post_vert), SPV(post_frag), CF, false, false, 0, 0); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), CF, false, false, 1, 3);
        for (int i = 0; i < FIF; i++) {
            ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT); vb[i] = makeBuf(VB_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uib[i] = makeBuf(UI_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); stage[i] = makeBuf((VkDeviceSize)ATLAS_W * ATLAS_H * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0);
            setTex(i, 1, sampShadow, shadow.v); setTex(i, 3, sampN, atlas.v); setTex(i, 4, sampL, atlas.v);
        }
        makeSwap();
    }
    void setTex(int i, int bind, VkSampler s, VkImageView v) {
        VkDescriptorImageInfo ii = { s, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = ds[i]; w.dstBinding = bind; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
    }
    bool makeSwap() {   // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e;
        semOld.insert(semOld.end(), semDone.begin(), semDone.end()); semDone.clear();   // a present may still wait on these; destroyed at shutdown
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        freeImg(color); freeImg(depth); freeImg(final_); freeImg(bloomA); freeImg(bloomB); freeBuf(readback); BW = tmax(1, W / 4); BH = tmax(1, H / 4);
        for (Img* b : { &bloomA, &bloomB }) *b = makeImg(BW, BH, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        color = makeImg(W, H, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        for (int i = 0; i < FIF; i++) { setTex(i, 2, sampN, color.v); setTex(i, 5, sampL, bloomA.v); setTex(i, 6, sampL, bloomB.v); }
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d", e.width, e.height, W, H, scale); return true;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 dst, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = dst; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void matrices(Frame& f) {
        const float zn = 0.05f, zf = 900.0f; ViewUbo& u = f.u; float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn);
        memset(u.vp, 0, sizeof u.vp); memset(u.shadow, 0, sizeof u.shadow);
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = f.r[c] * ix; u.vp[c * 4 + 1] = f.up[c] * iy; u.vp[c * 4 + 2] = f.f[c] * A; u.vp[c * 4 + 3] = f.f[c]; } u.vp[14] = B;
        vec3 sn = norm(V(u.sun[0], u.sun[1], u.sun[2])), fwd = -sn, rt = norm(cross(fwd, fabsf(fwd.y) > 0.99f ? V(1, 0, 0) : V(0, 1, 0))), u2 = cross(rt, fwd); float R = tmax(f.shadowR, 1.0f), D = R + 60;
        float tex = 2 * R / SHADOW; vec3 C = f.shadowC; C = rt * (floorf(dot(C, rt) / tex) * tex) + u2 * (floorf(dot(C, u2) / tex) * tex) + fwd * dot(C, fwd);   // texel snap: no shimmer
        float row[3][4] = { { rt.x / R, rt.y / R, rt.z / R, -dot(rt, C) / R }, { u2.x / R, u2.y / R, u2.z / R, -dot(u2, C) / R }, { fwd.x / (2 * D), fwd.y / (2 * D), fwd.z / (2 * D), 0.5f - dot(fwd, C) / (2 * D) } };
        for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) u.shadow[c * 4 + r] = row[r][c]; u.shadow[15] = 1;
        memcpy(u.cam, &f.cam, 12); memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.up, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12);
        u.misc[0] = (float)W; u.misc[1] = (float)H; u.misc[2] = ATLAS_W; u.misc[3] = ATLAS_H; u.post[7][0] = (float)W; u.post[7][1] = (float)H;
    }
    void pass(VkCommandBuffer c, VkImageView col, VkImageView dep, int w, int h, VkAttachmentLoadOp load) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = col; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = load; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = dep; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; if (col) { ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; } if (dep) ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)w, (u32)h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
    }
    void draw(Frame& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        matrices(f); memcpy(ubo[fr].p, &f.u, sizeof f.u);
        u32 maxV = (u32)(VB_BYTES / sizeof(Vtx)), no = tmin((u32)f.opaque.size(), maxV) / 3 * 3, nt = tmin((u32)f.trans.size(), maxV - no) / 3 * 3, nu = tmin((u32)f.ui.size(), (u32)(UI_BYTES / sizeof(UiV))) / 3 * 3;
        if (no) memcpy(vb[fr].p, f.opaque.data(), no * sizeof(Vtx)); if (nt) memcpy(vb[fr].p + no * sizeof(Vtx), f.trans.data(), nt * sizeof(Vtx)); if (nu) memcpy(uib[fr].p, f.ui.data(), nu * sizeof(UiV)); lastVerts = no + nt; lastUi = nu;
        const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        const VkAccessFlags2 DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        VkDeviceSize zero = 0;
        if (dirtyY1 > dirtyY0) {
            size_t off = (size_t)dirtyY0 * ATLAS_W * 4; memcpy(stage[fr].p + off, atlasPx.data() + off, (size_t)(dirtyY1 - dirtyY0) * ATLAS_W * 4);
            bar(c, atlas.i, atlasLive ? RO : UN, TD, FS, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkBufferImageCopy bc = {}; bc.bufferOffset = off; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageOffset.y = dirtyY0; bc.imageExtent.width = ATLAS_W; bc.imageExtent.height = dirtyY1 - dirtyY0; bc.imageExtent.depth = 1;
            vkCmdCopyBufferToImage(c, stage[fr].b, atlas.i, TD, 1, &bc); bar(c, atlas.i, TD, RO, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, FS, SR); atlasLive = true; dirtyY0 = ATLAS_H; dirtyY1 = 0;
        }
        bar(c, shadow.i, UN, DA, FS, 0, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        pass(c, 0, shadow.v, SHADOW, SHADOW, VK_ATTACHMENT_LOAD_OP_DONT_CARE); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow); vkCmdBindVertexBuffers(c, 0, 1, &vb[fr].b, &zero); if (no && f.u.sunCol[3] > 0) vkCmdDraw(c, no, 1, 0, 0); vkCmdEndRendering(c);
        bar(c, shadow.i, DA, RO, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, FS, SR, VK_IMAGE_ASPECT_DEPTH_BIT);
        bar(c, color.i, UN, CA, FS, 0, CO, CW); bar(c, depth.i, UN, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        pass(c, color.v, depth.v, W, H, VK_ATTACHMENT_LOAD_OP_DONT_CARE); vkCmdBindVertexBuffers(c, 0, 1, &vb[fr].b, &zero);
        if (no) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); vkCmdDraw(c, no, 1, 0, 0); }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
        if (nt) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTrans); vkCmdDraw(c, nt, 1, no, 0); }
        vkCmdEndRendering(c);
        bar(c, color.i, CA, RO, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR);
        for (int k = 0; k < 2; k++) { Img& b = k ? bloomB : bloomA; bar(c, b.i, UN, CA, FS, 0, CO, CW); pass(c, b.v, 0, BW, BH, VK_ATTACHMENT_LOAD_OP_DONT_CARE); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, k ? pBloomV : pBloomH); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, b.i, CA, RO, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, SR); }
        bar(c, final_.i, UN, CA, TR, 0, CO, CW);
        pass(c, final_.v, 0, W, H, VK_ATTACHMENT_LOAD_OP_DONT_CARE); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdDraw(c, 3, 1, 0, 0);
        if (nu) { float res[4] = { (float)W, (float)H, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &uib[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); }
        vkCmdEndRendering(c);
        bar(c, final_.i, CA, TS, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, TR, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, final_.i, TS, readback.b, 1, &bc); }
        bar(c, scImg[im], UN, TD, TR, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        // whole-number upscale, with the partial last row and column handled on their own
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale; VkImageBlit bl[4] = {}; int nb = 0;
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue; VkImageBlit& b = bl[nb++]; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[0].x = x ? cw : 0; b.srcOffsets[0].y = y ? ch : 0; b.srcOffsets[1].x = x ? cw + 1 : cw; b.srcOffsets[1].y = y ? ch + 1 : ch; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = x ? cw * scale : 0; b.dstOffsets[0].y = y ? ch * scale : 0; b.dstOffsets[1].x = x ? scExt.width : cw * scale; b.dstOffsets[1].y = y ? scExt.height : ch * scale; b.dstOffsets[1].z = 1; }
        vkCmdBlitImage(c, final_.i, TS, scImg[im], TD, nb, bl, VK_FILTER_NEAREST);
        bar(c, scImg[im], TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); std::vector<u8> px(readback.p, readback.p + (size_t)W * H * 4); for (size_t i = 3; i < px.size(); i += 4) px[i] = 255; if (!g_onShot || !g_onShot(px.data(), W, H)) { writePngFile(shotPath, W, H, px.data()); LOG("screenshot %s", shotPath); } shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(color); freeImg(depth); freeImg(final_); freeImg(shadow); freeImg(atlas); freeImg(bloomA); freeImg(bloomB); freeBuf(readback);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(vb[i]); freeBuf(uib[i]); freeBuf(stage[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pWorld, pTrans, pSky, pPost, pUi, pShadow, pBloomH, pBloomV }; for (VkPipeline x : p) vkDestroyPipeline(dev, x, 0); vkDestroyPipelineLayout(dev, pl, 0); vkDestroySampler(dev, sampN, 0); vkDestroySampler(dev, sampL, 0); vkDestroySampler(dev, sampShadow, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dsl, 0);
        for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0); for (VkSemaphore s : semOld) vkDestroySemaphore(dev, s, 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
static Renderer R;
