// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
// One multisampled pass: ground, blob shadows, toys, their outlines, the sky, then the HUD. Resolved, then blitted to the window.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "mesh.h"
#include "shaders_spv.h"

struct Inst { float r[12]; float col[4]; float prm[4]; };
struct UiV { float x, y; float r, g, b, a; };
struct ScenePC { float vp[16]; float cam[4]; float fog[4]; float par[4]; };
struct SkyPC { float right[4], up[4], fwd[4], top[4], hor[4], sun[4]; };

struct FrameDesc {
    vec3 camR, camU, camF; float tanX, tanY, zn, zf;   // camera axes; positions are already camera-relative
    vec3 camWorld; float time;
    float fogCol[3], fogEnd, outline, patScale, patBlend, curve = 0;
    float skyTop[3], skyHor[3]; vec3 sunDir; float horizonDip = 0, skyStyle = 0;   // how far below eye level the curved ground's edge is (sine of the angle)
    std::vector<Inst> ground, shadows, decals[PR_COUNT], opaque[PR_COUNT], detail[PR_COUNT], front[PR_COUNT];   // front: drawn over everything (the Mayor)
    std::vector<UiV> ui;
    void clear() { ground.clear(); shadows.clear(); for (int i = 0; i < PR_COUNT; i++) { decals[i].clear(); opaque[i].clear(); detail[i].clear(); front[i].clear(); } ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

static int g_validationErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) { if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) g_validationErrors++; LOG("[validation] %s", d->pMessage); }
    return VK_FALSE;
}

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    HMODULE dll; VkInstance inst; VkDebugUtilsMessengerEXT dbg; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool vsync, dirty; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf instb[FIF], uib[FIF], verts, readback; Img msC, msD, res; int W, H; VkSampleCountFlagBits samples;
    VkPipelineLayout pl; VkPipeline pMesh, pOutline, pShadow, pSky, pUi; MeshRange range[PR_COUNT];
    char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;
    static const u32 MAX_INST = 120000, MAX_UI = 400000;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits s) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = s; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // layout: 0 none (fullscreen triangle), 1 mesh + instances, 2 ui. blend: 0 off, 1 premultiplied, 2 straight alpha
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, bool depthTest, bool depthWrite, int blend, int layout) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd[2] = { { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } }; VkVertexInputAttributeDescription at[8] = {}; int na = 0, nb = 0;
        if (layout == 1) { bd[0].stride = sizeof(Vtx); nb = 2;
            VkVertexInputAttributeDescription a[8] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},{2,0,VK_FORMAT_R32G32B32_SFLOAT,24},
                {3,1,VK_FORMAT_R32G32B32A32_SFLOAT,0},{4,1,VK_FORMAT_R32G32B32A32_SFLOAT,16},{5,1,VK_FORMAT_R32G32B32A32_SFLOAT,32},{6,1,VK_FORMAT_R32G32B32A32_SFLOAT,48},{7,1,VK_FORMAT_R32G32B32A32_SFLOAT,64} }; memcpy(at, a, sizeof a); na = 8; }
        if (layout == 2) { bd[0].stride = sizeof(UiV); nb = 1; VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; vi.vertexBindingDescriptionCount = nb; vi.pVertexBindingDescriptions = nb ? bd : 0; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = na ? at : 0;
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = samples;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthTest; ds.depthWriteEnable = depthWrite; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
        if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = blend == 1 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = ba.alphaBlendOp = VK_BLEND_OP_ADD; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkFormat cf = CF; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool validate, bool vs) {
        hwnd = w; vsync = vs; shotPath[0] = 0; fr = 0; sc = 0; dbg = 0; dirty = false; memset(&msC, 0, sizeof(Img)); msD = res = msC; memset(&readback, 0, sizeof readback);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "KARAMATI"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME }; const char* lay = "VK_LAYER_KHRONOS_validation"; bool haveLayer = false;
        if (validate) { u32 n = 0; vkEnumerateInstanceLayerProperties(&n, 0); std::vector<VkLayerProperties> l(n + 1); vkEnumerateInstanceLayerProperties(&n, l.data()); for (u32 i = 0; i < n; i++) if (!strcmp(l[i].layerName, lay)) haveLayer = true; LOG("validation layer: %s", haveLayer ? "on" : "not installed"); }
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = haveLayer ? 3 : 2; ici.ppEnabledExtensionNames = ext; if (haveLayer) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &lay; }
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (haveLayer) { PFN_vkCreateDebugUtilsMessengerEXT f = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; d.messageSeverity = 0x1100; d.messageType = 7; d.pfnUserCallback = vkDebug; if (f) f(inst, &d, 0, &dbg); }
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
        VkSampleCountFlags sc4 = props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts; samples = (sc4 & VK_SAMPLE_COUNT_4_BIT) ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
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
            instb[i] = makeBuf(MAX_INST * sizeof(Inst), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uib[i] = makeBuf(MAX_UI * sizeof(UiV), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        }
        VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 128 };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), true, true, 0, 1);
        pOutline = makePipe(SPV(mesh_vert), SPV(mesh_frag), true, true, 0, 1);
        pShadow = makePipe(SPV(mesh_vert), SPV(mesh_frag), false, false, 1, 1);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), true, false, 0, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), false, false, 2, 2);
        MeshBuilder mb; mb.build(); memcpy(range, mb.range, sizeof range);
        verts = makeBuf(mb.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); memcpy(verts.p, mb.v.data(), mb.v.size() * sizeof(Vtx));
        LOG("primitives: %u vertices, %d samples", (u32)mb.v.size(), (int)samples);
        makeSwap();
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height;
        freeImg(msC); freeImg(msD); freeImg(res); freeBuf(readback);
        if (samples != VK_SAMPLE_COUNT_1_BIT) { msC = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, samples); }
        res = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT);
        msD = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, samples);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        dirty = false; LOG("swapchain %ux%u, present mode %d", e.width, e.height, (int)pm); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }

    void draw(const FrameDesc& f) {
        if (dirty) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        const VkPipelineStageFlags2 COL = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT;
        bool ms = samples != VK_SAMPLE_COUNT_1_BIT;
        if (ms) bar(c, msC.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, COL, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, COL, CW);
        bar(c, res.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, COL | VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, COL, CW);
        bar(c, msD.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca;
        ca.imageView = ms ? msC.v : res.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = ms ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color.float32[0] = f.fogCol[0]; ca.clearValue.color.float32[1] = f.fogCol[1]; ca.clearValue.color.float32[2] = f.fogCol[2]; ca.clearValue.color.float32[3] = 1;
        if (ms) { ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = res.v; ca.resolveImageLayout = CA; }
        da.imageView = msD.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)W, (float)H, 0.03f, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        VkViewport vpFront = vp; vpFront.minDepth = 0; vpFront.maxDepth = 0.03f;

        ScenePC pc; memset(&pc, 0, sizeof pc);
        { float ix = 1 / f.tanX, iy = -1 / f.tanY, A = f.zf / (f.zf - f.zn), B = -f.zn * f.zf / (f.zf - f.zn); const float* rr = &f.camR.x; const float* up = &f.camU.x; const float* fw = &f.camF.x;
          for (int k = 0; k < 3; k++) { pc.vp[k * 4 + 0] = rr[k] * ix; pc.vp[k * 4 + 1] = up[k] * iy; pc.vp[k * 4 + 2] = fw[k] * A; pc.vp[k * 4 + 3] = fw[k]; } pc.vp[14] = B; }
        pc.cam[0] = f.camWorld.x; pc.cam[1] = f.camWorld.y; pc.cam[2] = f.camWorld.z; pc.cam[3] = f.time;
        pc.fog[0] = f.fogCol[0]; pc.fog[1] = f.fogCol[1]; pc.fog[2] = f.fogCol[2]; pc.fog[3] = f.fogEnd; pc.par[0] = 0; pc.par[1] = f.patScale; pc.par[2] = f.patBlend; pc.par[3] = f.curve;
        const VkShaderStageFlags PS = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        Inst* ip = (Inst*)instb[fr].p; u32 at = 0; VkDeviceSize zero = 0;
        auto put = [&](const std::vector<Inst>& a, int prim) { u32 nn = tmin((u32)a.size(), MAX_INST - at); if (!nn) return; memcpy(ip + at, a.data(), nn * sizeof(Inst)); vkCmdDraw(c, range[prim].count, nn, range[prim].first, at); at += nn; };
        VkBuffer vb[2] = { verts.b, instb[fr].b }; VkDeviceSize vo[2] = { 0, 0 };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh); vkCmdBindVertexBuffers(c, 0, 2, vb, vo); vkCmdPushConstants(c, pl, PS, 0, sizeof pc, &pc);
        put(f.ground, PR_PLANE);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow); for (int p = 0; p < PR_COUNT; p++) put(f.decals[p], p); put(f.shadows, PR_CYL);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh);
        u32 first[PR_COUNT], cnt[PR_COUNT], ffirst[PR_COUNT], fcnt[PR_COUNT];
        for (int p = 0; p < PR_COUNT; p++) { first[p] = at; put(f.opaque[p], p); cnt[p] = at - first[p]; }
        for (int p = 0; p < PR_COUNT; p++) put(f.detail[p], p);
        vkCmdSetViewport(c, 0, 1, &vpFront);
        for (int p = 0; p < PR_COUNT; p++) { ffirst[p] = at; put(f.front[p], p); fcnt[p] = at - ffirst[p]; }
        pc.par[0] = f.outline; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pOutline); vkCmdPushConstants(c, pl, PS, 0, sizeof pc, &pc);
        for (int p = 0; p < PR_COUNT; p++) if (fcnt[p]) vkCmdDraw(c, range[p].count, fcnt[p], range[p].first, ffirst[p]);
        vkCmdSetViewport(c, 0, 1, &vp);
        for (int p = 0; p < PR_COUNT; p++) if (cnt[p]) vkCmdDraw(c, range[p].count, cnt[p], range[p].first, first[p]);
        SkyPC sp; memset(&sp, 0, sizeof sp); memcpy(sp.right, &f.camR, 12); sp.right[3] = f.tanX; memcpy(sp.up, &f.camU, 12); sp.up[3] = f.tanY; memcpy(sp.fwd, &f.camF, 12); sp.fwd[3] = f.time;
        memcpy(sp.top, f.skyTop, 12); memcpy(sp.hor, f.skyHor, 12); memcpy(sp.sun, &f.sunDir, 12); sp.sun[3] = f.horizonDip; sp.top[3] = f.skyStyle;
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdPushConstants(c, pl, PS, 0, sizeof sp, &sp); vkCmdDraw(c, 3, 1, 0, 0);
        u32 nu = tmin((u32)f.ui.size(), MAX_UI); nu -= nu % 3;
        if (nu) { memcpy(uib[fr].p, f.ui.data(), nu * sizeof(UiV)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindVertexBuffers(c, 0, 1, &uib[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); }
        vkCmdEndRendering(c);

        bar(c, res.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, COL, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0;
        if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, res.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
        b.srcOffsets[1].x = W; b.srcOffsets[1].y = H; b.srcOffsets[1].z = 1; b.dstOffsets[1].x = scExt.width; b.dstOffsets[1].y = scExt.height; b.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, res.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks), no zlib needed
        int w = W, h = H; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((size_t)y * W + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> cc(t, t + 4); cc.insert(cc.end(), d.begin(), d.end()); fwrite(cc.data(), 1, cc.size(), f); be(crc(cc.data(), cc.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(msC); freeImg(msD); freeImg(res); freeBuf(readback); freeBuf(verts);
        for (int i = 0; i < FIF; i++) { freeBuf(instb[i]); freeBuf(uib[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pMesh, pOutline, pShadow, pSky, pUi }; for (int i = 0; i < 5; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, pl, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0);
        if (dbg) { PFN_vkDestroyDebugUtilsMessengerEXT d = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkDestroyDebugUtilsMessengerEXT"); if (d) d(inst, dbg, 0); } vkDestroyInstance(inst, 0);
    }
};
