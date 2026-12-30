// render.h - raw Vulkan 1.3, vulkan-1.dll opened at runtime (nothing linked, no SDK needed).
// One 4x multisampled pass per frame: the course, the moving things, the sky dome and the HUD. Every number a shader needs
// fits in 128 bytes of push constants, so there are no descriptors at all.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#undef near
#undef far
#undef NEAR
#undef FAR
#define NEAR
#define FAR
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

enum Mat { M_FLAT, M_ROAD, M_TUBE, M_INK, M_TONE, M_SEA, M_GROUND, M_STRIPE, M_SKY };      // see world.frag
struct Vtx { float x, y, z, u, v; u8 r, g, b, m; i8 nx, ny, nz, pad; };
struct UiV { float x, y, r, g, b, a; };
struct Inst { float p[3], s, q[4]; };            // where a thing stands, how large, how turned
struct IDraw { u32 first, count, ifirst, icount; }; struct TDraw { u32 first, count; int base; };
struct FrameDesc { std::vector<Inst> inst; std::vector<IDraw> idraw; std::vector<TDraw> tdraw; std::vector<Vtx> smoke; vec3 cam, r, u, f; float tx, ty, time, fogK, clouds; vec3 fog, ink; std::vector<Vtx> dyn; std::vector<UiV> ui; };

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdBindIndexBuffer) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct Push { float vp[16], cam[4], fog[4], ink[4], res[4]; };
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;
    static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT;
    static const VkDeviceSize DYN = 16 * 1024 * 1024, UIB = 24 * 1024 * 1024, INB = 2 * 1024 * 1024, SMB = 6 * 1024 * 1024;

    HWND hwnd = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; VkExtent2D ext = { 0, 0 }; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool dirty = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0;
    Buf dyn[FIF], uib[FIF], inb[FIF], smb[FIF], land = {}, landIx = {}, models = {}, readback = {}; Img color = {}, resolved = {}, depth = {}; int W = 0, H = 0;
    VkPipelineLayout pl = 0; VkPipeline pWorld = 0, pUi = 0, pInst = 0, pSmoke = 0; std::string shotPath;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool card = false) {      // card: on the card itself if it lets us write there
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VkResult got = VK_ERROR_OUT_OF_DEVICE_MEMORY; if (card) for (u32 i = 0; i < mp.memoryTypeCount && got; i++) if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 7) == 7) { VkMemoryAllocateInfo a2 = ai; a2.memoryTypeIndex = i; got = vkAllocateMemory(dev, &a2, 0, &b.m); } if (got) VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits s) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = W; ci.extent.height = H; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = s; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, int kind) { const bool ui = kind == 1, inst = kind == 2, smoke = kind == 3;
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd[2] = { { 0, (u32)(ui ? sizeof(UiV) : sizeof(Vtx)), VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } };
        VkVertexInputAttributeDescription aw[6] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_SNORM,24},{4,1,VK_FORMAT_R32G32B32A32_SFLOAT,0},{5,1,VK_FORMAT_R32G32B32A32_SFLOAT,16} }, au[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; vi.vertexBindingDescriptionCount = inst ? 2 : 1; vi.pVertexBindingDescriptions = bd; vi.vertexAttributeDescriptionCount = ui ? 2 : inst ? 6 : 4; vi.pVertexAttributeDescriptions = ui ? au : aw;
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = MS;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = !ui; ds.depthWriteEnable = !ui && !smoke; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (ui || smoke) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkFormat cf = CF; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gipa) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "diggy"; ai.apiVersion = VK_API_VERSION_1_3; const char* ex[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ex; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; std::string name;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; name = p.deviceName; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", name.c_str()); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            dyn[i] = makeBuf(DYN, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uib[i] = makeBuf(UIB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); inb[i] = makeBuf(INB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); smb[i] = makeBuf(SMB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        }
        VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        pWorld = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, 0); pInst = makePipe(spv_inst_vert, sizeof spv_inst_vert, spv_world_frag, sizeof spv_world_frag, 2); pSmoke = makePipe(spv_world_vert, sizeof spv_world_vert, spv_smoke_frag, sizeof spv_smoke_frag, 3); pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, 1); makeSwap();
    }
    void setWorld(const std::vector<Vtx>& ground, const std::vector<u32>& ix, const std::vector<Vtx>& things) {
        land = makeBuf(ground.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(land.p, ground.data(), ground.size() * sizeof(Vtx)); landIx = makeBuf(ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true); memcpy(landIx.p, ix.data(), ix.size() * 4);
        models = makeBuf(things.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(models.p, things.data(), things.size() * sizeof(Vtx));
    }
    bool makeSwap() {      // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i];
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e;
        for (VkSemaphore s : semDone) semOld.push_back(s); semDone.clear(); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height; freeImg(color); freeImg(resolved); freeImg(depth); freeBuf(readback); color = makeImg(CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, MS); resolved = makeImg(CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT); depth = makeImg(DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, MS);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT); dirty = false; LOG("swapchain %dx%d", W, H); return true;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void draw(const FrameDesc& f) {
        if (dirty && !makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        Push P; { const float zn = 0.3f, zf = 9000; float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float *rr = &f.r.x, *uu = &f.u.x, *ff = &f.f.x; for (int k = 0; k < 3; k++) { P.vp[k * 4] = rr[k] * ix; P.vp[k * 4 + 1] = uu[k] * iy; P.vp[k * 4 + 2] = ff[k] * A; P.vp[k * 4 + 3] = ff[k]; } P.vp[12] = -dot(f.r, f.cam) * ix; P.vp[13] = -dot(f.u, f.cam) * iy; P.vp[14] = -dot(f.f, f.cam) * A + B; P.vp[15] = -dot(f.f, f.cam); }
        memcpy(P.cam, &f.cam, 12); P.cam[3] = f.time; memcpy(P.fog, &f.fog, 12); P.fog[3] = f.fogK; memcpy(P.ink, &f.ink, 12); P.ink[3] = 0; P.res[0] = (float)W; P.res[1] = (float)H; P.res[2] = f.clouds; P.res[3] = 0;
        u32 nd = (u32)tmin(f.dyn.size(), (size_t)(DYN / sizeof(Vtx)) / 3 * 3), nu = (u32)tmin(f.ui.size(), (size_t)(UIB / sizeof(UiV)) / 3 * 3); if (nd) memcpy(dyn[fr].p, f.dyn.data(), nd * sizeof(Vtx)); if (nu) memcpy(uib[fr].p, f.ui.data(), nu * sizeof(UiV));
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT); bar(c, resolved.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, TR, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT); bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = resolved.v; ca.resolveImageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; memcpy(ca.clearValue.color.float32, &f.fog, 12); ca.clearValue.color.float32[3] = 1; da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, ext }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof P, &P); VkDeviceSize zero = 0; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld);
        if (nd) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &zero); vkCmdDraw(c, nd, 1, 0, 0); } if (land.b) { vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero); vkCmdBindIndexBuffer(c, landIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.tdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
        if (!f.inst.empty() && f.inst.size() * sizeof(Inst) <= INB) { memcpy(inb[fr].p, f.inst.data(), f.inst.size() * sizeof(Inst)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pInst); VkBuffer two[2] = { models.b, inb[fr].b }; VkDeviceSize zz[2] = { 0, 0 }; vkCmdBindVertexBuffers(c, 0, 2, two, zz); for (const IDraw& t : f.idraw) vkCmdDraw(c, t.count, t.icount, t.first, t.ifirst); }
        { u32 ns = (u32)tmin(f.smoke.size(), (size_t)(SMB / sizeof(Vtx)) / 3 * 3); if (ns) { memcpy(smb[fr].p, f.smoke.data(), ns * sizeof(Vtx)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSmoke); vkCmdBindVertexBuffers(c, 0, 1, &smb[fr].b, &zero); vkCmdDraw(c, ns, 1, 0, 0); } }
        if (nu) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindVertexBuffers(c, 0, 1, &uib[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); } vkCmdEndRendering(c);
        bar(c, resolved.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, TR, VK_ACCESS_2_TRANSFER_READ_BIT); bool shot = !shotPath.empty();
        if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, resolved.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TR, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkImageBlit bl = {}; bl.srcSubresource.aspectMask = bl.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bl.srcSubresource.layerCount = bl.dstSubresource.layerCount = 1; bl.srcOffsets[1].x = bl.dstOffsets[1].x = W; bl.srcOffsets[1].y = bl.dstOffsets[1].y = H; bl.srcOffsets[1].z = bl.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, resolved.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST); bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0); VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath.c_str()); shotPath.clear(); }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {      // PNG with stored (uncompressed) blocks
        std::vector<u8> raw; raw.reserve((size_t)(W * 3 + 1) * H); for (int y = 0; y < H; y++) { raw.push_back(0); for (int x = 0; x < W; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.insert(raw.end(), s, s + 3); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        std::vector<u8> z = { 0x78, 1 }; size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); u8 h[5] = { (u8)(at + n == raw.size()), (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) }; z.insert(z.end(), h, h + 5); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8))); FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); u32 c = ~0u; for (int i = 0; i < 4; i++) c = tab[(c ^ (u8)t[i]) & 255] ^ (c >> 8); for (u8 x : d) c = tab[(c ^ x) & 255] ^ (c >> 8); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); be(~c); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { 0, 0, (u8)(W >> 8), (u8)W, 0, 0, (u8)(H >> 8), (u8)H, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(color); freeImg(resolved); freeImg(depth); freeBuf(readback); freeBuf(land); freeBuf(landIx); freeBuf(models); vkDestroyPipeline(dev, pInst, 0); vkDestroyPipeline(dev, pSmoke, 0); for (int i = 0; i < FIF; i++) { freeBuf(inb[i]); freeBuf(smb[i]); freeBuf(dyn[i]); freeBuf(uib[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        vkDestroyPipeline(dev, pWorld, 0); vkDestroyPipeline(dev, pUi, 0); vkDestroyPipelineLayout(dev, pl, 0); for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0); for (VkSemaphore s : semOld) vkDestroySemaphore(dev, s, 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
