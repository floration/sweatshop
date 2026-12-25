#pragma once
// Vulkan presenter. Each frame: upload the UI image and any dirty layer rectangles, then one fullscreen
// triangle composites the layers (with live shader paints) under the UI. vulkan-1.dll / libvulkan is loaded at runtime.
#define VK_NO_PROTOTYPES
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#ifdef _WIN32
#include "vulkan/vulkan_win32.h"
#else
typedef VkFlags VkXlibSurfaceCreateFlagsKHR;
typedef struct VkXlibSurfaceCreateInfoKHR { VkStructureType sType; const void* pNext; VkXlibSurfaceCreateFlagsKHR flags; Display* dpy; Window window; } VkXlibSurfaceCreateInfoKHR;
typedef VkResult(VKAPI_PTR* PFN_vkCreateXlibSurfaceKHR)(VkInstance, const VkXlibSurfaceCreateInfoKHR*, const VkAllocationCallbacks*, VkSurfaceKHR*);
#endif
#include "codec.h"

static const uint32_t SPV_SCREEN_VERT[] =
#include "spv/screen.vert.inc"
;
static const uint32_t SPV_SCREEN_FRAG[] =
#include "spv/screen.frag.inc"
;

#define VK_FUNCS(X) \
    X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceSurfaceSupportKHR) \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) \
    X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
    X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
    X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkFreeMemory) X(vkBindImageMemory) \
    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) \
    X(vkEndCommandBuffer) X(vkResetCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) \
    X(vkCmdBindDescriptorSets) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdDraw) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) \
    X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults) \
    X(vkResetFences) X(vkQueueSubmit) X(vkDeviceWaitIdle) X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkDestroyPipelineCache)
#define VK_DECL(n) static PFN_##n n;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
VK_FUNCS(VK_DECL)


struct GpuImg { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; int w = 0, h = 0, layers = 0; bool init = false; };
struct GpuBuf { VkBuffer buf = 0; VkDeviceMemory mem = 0; void* map = 0; size_t size = 0; };

struct Vk {
    void* lib = 0; VkInstance inst = 0; VkSurfaceKHR surf = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; uint32_t qf = 0;
    VkSwapchainKHR sc = 0; VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = { 0, 0 }; bool canShot = false;
    std::vector<VkImage> imgs; std::vector<VkImageView> views; std::vector<VkFramebuffer> fbs; std::vector<VkSemaphore> done;
    VkRenderPass rp = 0; VkPipelineLayout pl = 0; VkPipeline pipe = 0; VkDescriptorSetLayout dsl = 0; VkDescriptorPool dp = 0; VkDescriptorSet ds = 0;
    VkSampler samp = 0;
    GpuImg ui, col, fx, fr;   // fr: Layer::ov, what's in front of the balloons (a single pixel until a layer has any)
    GpuBuf uiStg, layStg, ubo, shot, bal, skin;   // bal: the balloons and their tiles; skin: the paint splattered on them
    size_t maxSsbo = (size_t)128 << 20;
    VkCommandPool cp = 0; VkCommandBuffer cb = 0; VkSemaphore acq = 0; VkFence fence = 0;
    bool ok = false, descDirty = true;
    uint32_t maxDim = 4096, maxLayers = 256;
    bool perf = false; VkQueryPool qp = 0; float tick = 1; double cpuMs = 0, gpuMs = 0;   // perftest.h: how long the last frame took to prepare and to draw
};
static Vk V;
static char g_vkErr[256] = "";
static bool vkFail(const char* m) { snprintf(g_vkErr, sizeof g_vkErr, "%s", m); LOG("vulkan: %s", m); return false; }

#ifdef _WIN32
static bool platCreateSurface(void* inst, void* gp, void* out) {
    PFN_vkCreateWin32SurfaceKHR f = (PFN_vkCreateWin32SurfaceKHR)((PFN_vkGetInstanceProcAddr)gp)((VkInstance)inst, "vkCreateWin32SurfaceKHR");
    if (!f) return false;
    VkWin32SurfaceCreateInfoKHR ci = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; ci.hinstance = g_hinst; ci.hwnd = g_hwnd;
    return f((VkInstance)inst, &ci, 0, (VkSurfaceKHR*)out) == VK_SUCCESS;
}
#else
static bool platCreateSurface(void* inst, void* gp, void* out) {
    PFN_vkCreateXlibSurfaceKHR f = (PFN_vkCreateXlibSurfaceKHR)((PFN_vkGetInstanceProcAddr)gp)((VkInstance)inst, "vkCreateXlibSurfaceKHR");
    if (!f) return false;
    VkXlibSurfaceCreateInfoKHR ci = {}; ci.sType = (VkStructureType)1000004000; ci.dpy = g_dpy; ci.window = g_win;
    return f((VkInstance)inst, &ci, 0, (VkSurfaceKHR*)out) == VK_SUCCESS;
}
#endif

static uint32_t vkMemType(uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(V.pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return UINT32_MAX;
}

static bool gbufCreate(GpuBuf& b, size_t size, VkBufferUsageFlags usage) {
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = size; bi.usage = usage;
    if (vkCreateBuffer(V.dev, &bi, 0, &b.buf) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, b.buf, &mr);
    VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; mai.allocationSize = mr.size;
    mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (mai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(V.dev, &mai, 0, &b.mem) != VK_SUCCESS) { vkDestroyBuffer(V.dev, b.buf, 0); b.buf = 0; return false; }
    vkBindBufferMemory(V.dev, b.buf, b.mem, 0); vkMapMemory(V.dev, b.mem, 0, size, 0, &b.map); b.size = size;
    return true;
}
static void gbufFree(GpuBuf& b) { if (b.buf) vkDestroyBuffer(V.dev, b.buf, 0); if (b.mem) vkFreeMemory(V.dev, b.mem, 0); b = GpuBuf(); }

static bool gimgCreate(GpuImg& g, int w, int h, int layers) {
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = { (uint32_t)w, (uint32_t)h, 1 }; ii.mipLevels = 1; ii.arrayLayers = (uint32_t)layers; ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(V.dev, &ii, 0, &g.img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, g.img, &mr);
    VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; mai.allocationSize = mr.size; mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mai.memoryTypeIndex == UINT32_MAX || vkAllocateMemory(V.dev, &mai, 0, &g.mem) != VK_SUCCESS) { vkDestroyImage(V.dev, g.img, 0); g.img = 0; return false; }
    vkBindImageMemory(V.dev, g.img, g.mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = g.img;
    vi.viewType = layers > 1 || &g != &V.ui ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
    if (&g == &V.ui) vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, (uint32_t)layers };
    vkCreateImageView(V.dev, &vi, 0, &g.view);
    g.w = w; g.h = h; g.layers = layers; g.init = false;
    V.descDirty = true;
    return true;
}
static void gimgFree(GpuImg& g) {
    if (g.view) vkDestroyImageView(V.dev, g.view, 0); if (g.img) vkDestroyImage(V.dev, g.img, 0); if (g.mem) vkFreeMemory(V.dev, g.mem, 0);
    g = GpuImg();
}

static void vkDestroySwap() {
    for (auto f : V.fbs) vkDestroyFramebuffer(V.dev, f, 0);
    for (auto v : V.views) vkDestroyImageView(V.dev, v, 0);
    for (auto s : V.done) vkDestroySemaphore(V.dev, s, 0);
    V.fbs.clear(); V.views.clear(); V.done.clear(); V.imgs.clear();
}
static bool vkCreateSwap() {
    VkSurfaceCapabilitiesKHR caps; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &caps);
    VkExtent2D e = caps.currentExtent;
    if (e.width == 0xFFFFFFFFu) { int w, h; platWindowSize(w, h); e.width = (uint32_t)w; e.height = (uint32_t)h; }
    if (e.width == 0 || e.height == 0) return false;
    uint32_t n = caps.minImageCount + 1; if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
    VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & ca)) { for (int b = 0; b < 4; b++) if (caps.supportedCompositeAlpha & (1u << b)) { ca = (VkCompositeAlphaFlagBitsKHR)(1u << b); break; } }
    V.canShot = (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0;
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e;
    ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (V.canShot ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0); ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = V.sc;
    VkSwapchainKHR sc;
    if (vkCreateSwapchainKHR(V.dev, &ci, 0, &sc) != VK_SUCCESS) return false;
    if (V.sc) vkDestroySwapchainKHR(V.dev, V.sc, 0);
    V.sc = sc; V.ext = e;
    uint32_t cnt = 0; vkGetSwapchainImagesKHR(V.dev, V.sc, &cnt, 0); V.imgs.resize(cnt); vkGetSwapchainImagesKHR(V.dev, V.sc, &cnt, V.imgs.data());
    V.views.resize(cnt); V.fbs.resize(cnt); V.done.resize(cnt);
    for (uint32_t i = 0; i < cnt; i++) {
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = V.imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = V.fmt;
        vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCreateImageView(V.dev, &vi, 0, &V.views[i]);
        VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fi.renderPass = V.rp; fi.attachmentCount = 1; fi.pAttachments = &V.views[i];
        fi.width = e.width; fi.height = e.height; fi.layers = 1;
        vkCreateFramebuffer(V.dev, &fi, 0, &V.fbs[i]);
        VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.done[i]);
    }
    return true;
}
static void vkRecreate() { vkDeviceWaitIdle(V.dev); vkDestroySwap(); vkCreateSwap(); }

static bool vkInit() {
    V.lib = platVulkanLib(); if (!V.lib) return vkFail("The Vulkan loader was not found. Update your graphics driver.");
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)platVulkanSym(V.lib, "vkGetInstanceProcAddr");
    if (!vkGetInstanceProcAddr) return vkFail("no vkGetInstanceProcAddr");
    vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    if (!vkCreateInstance) return vkFail("no vkCreateInstance");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "ggpaint"; ai.apiVersion = VK_API_VERSION_1_0;
    const char* iext[] = { "VK_KHR_surface", platSurfaceExt() };
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
    if (vkCreateInstance(&ici, 0, &V.inst) != VK_SUCCESS) return vkFail("vkCreateInstance failed");
#define VK_LOAD(n) n = (PFN_##n)vkGetInstanceProcAddr(V.inst, #n); if (!n) return vkFail("missing " #n);
    VK_FUNCS(VK_LOAD)
    if (!platCreateSurface(V.inst, (void*)vkGetInstanceProcAddr, &V.surf)) return vkFail("could not create a window surface");
    uint32_t np = 0; vkEnumeratePhysicalDevices(V.inst, &np, 0); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(V.inst, &np, pds.data());
    int bestScore = -1;
    for (auto pd : pds) {
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, 0); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data());
        for (uint32_t i = 0; i < nq; i++) {
            VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pres);
            if (!(qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !pres) continue;
            VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
            int score = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
            if (score > bestScore) { bestScore = score; V.pd = pd; V.qf = i; V.maxDim = pp.limits.maxImageDimension2D; V.maxLayers = pp.limits.maxImageArrayLayers; V.maxSsbo = pp.limits.maxStorageBufferRange; V.tick = pp.limits.timestampPeriod; LOG("gpu: %s", pp.deviceName); }
            break;
        }
    }
    if (!V.pd) return vkFail("no GPU that can draw to a window");
    float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qci.queueFamilyIndex = V.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    const char* dext[] = { "VK_KHR_swapchain" };
    VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
    if (vkCreateDevice(V.pd, &dci, 0, &V.dev) != VK_SUCCESS) return vkFail("vkCreateDevice failed");
    vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);

    uint32_t nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, 0); std::vector<VkSurfaceFormatKHR> fs(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, fs.data());
    V.fmt = nf ? fs[0].format : VK_FORMAT_B8G8R8A8_UNORM;
    for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = f.format; break; }
    if (V.fmt == VK_FORMAT_UNDEFINED) V.fmt = VK_FORMAT_B8G8R8A8_UNORM;

    VkAttachmentDescription ad = {}; ad.format = V.fmt; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ad.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sd = {}; sd.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar;
    VkSubpassDependency dep = {}; dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0; dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.subpassCount = 1; rpi.pSubpasses = &sd; rpi.dependencyCount = 1; rpi.pDependencies = &dep;
    if (vkCreateRenderPass(V.dev, &rpi, 0, &V.rp) != VK_SUCCESS) return vkFail("render pass failed");

    VkSamplerCreateInfo smi = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smi.magFilter = VK_FILTER_NEAREST; smi.minFilter = VK_FILTER_NEAREST;
    smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; smi.maxLod = 0;
    vkCreateSampler(V.dev, &smi, 0, &V.samp);

    VkDescriptorSetLayoutBinding lb[7] = {
        { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 3, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
        { 6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
    VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = 7; dli.pBindings = lb;
    vkCreateDescriptorSetLayout(V.dev, &dli, 0, &V.dsl);
    VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2 } };
    VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 1; dpi.poolSizeCount = 3; dpi.pPoolSizes = ps;
    vkCreateDescriptorPool(V.dev, &dpi, 0, &V.dp);
    VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = V.dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &V.dsl;
    vkAllocateDescriptorSets(V.dev, &dai, &V.ds);
    if (!gbufCreate(V.ubo, sizeof(UBOData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)) return vkFail("uniform buffer failed");

    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &V.dsl;
    vkCreatePipelineLayout(V.dev, &pli, 0, &V.pl);
    VkShaderModule vs, fsm;
    VkShaderModuleCreateInfo smc = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    smc.codeSize = sizeof SPV_SCREEN_VERT; smc.pCode = SPV_SCREEN_VERT; vkCreateShaderModule(V.dev, &smc, 0, &vs);
    smc.codeSize = sizeof SPV_SCREEN_FRAG; smc.pCode = SPV_SCREEN_FRAG; vkCreateShaderModule(V.dev, &smc, 0, &fsm);
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
    st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
    st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vin = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vps.viewportCount = 1; vps.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba = {}; cba.colorWriteMask = 0xf;
    VkPipelineColorBlendStateCreateInfo cbs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cbs.attachmentCount = 1; cbs.pAttachments = &cba;
    VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dsi = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dsi.dynamicStateCount = 2; dsi.pDynamicStates = dyn;
    VkGraphicsPipelineCreateInfo gpi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gpi.stageCount = 2; gpi.pStages = st; gpi.pVertexInputState = &vin; gpi.pInputAssemblyState = &ia;
    gpi.pViewportState = &vps; gpi.pRasterizationState = &rs; gpi.pMultisampleState = &ms; gpi.pColorBlendState = &cbs; gpi.pDynamicState = &dsi; gpi.layout = V.pl; gpi.renderPass = V.rp;
    double t0 = platTime();
    // the big shader takes the driver seconds to build, so its result is kept next to the settings: only the first start waits.
    // The file begins with a checksum; a damaged one is ignored, and one from another card or driver is refused by Vulkan itself.
    const std::string pcPath = platConfigDir() + platPathSep() + "ggpaint_shaders.bin";
    auto sum = [](const u8* p, size_t n) { u64 h = 1469598103934665603ull; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull; return h; };
    std::vector<u8> pcOld; bool pcOk = readFile(pcPath, pcOld) && pcOld.size() > 8; if (pcOk) { u64 h; memcpy(&h, pcOld.data(), 8); pcOk = h == sum(&pcOld[8], pcOld.size() - 8); }
    VkPipelineCacheCreateInfo pci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO }; if (pcOk) { pci.initialDataSize = pcOld.size() - 8; pci.pInitialData = &pcOld[8]; }
    VkPipelineCache pc = 0; if (vkCreatePipelineCache(V.dev, &pci, 0, &pc) != VK_SUCCESS) pc = 0;
    if (vkCreateGraphicsPipelines(V.dev, pc, 1, &gpi, 0, &V.pipe) != VK_SUCCESS) return vkFail("pipeline failed");
    LOG("screen shader: %d KB, built in %.0f ms (%s)", (int)(sizeof SPV_SCREEN_FRAG / 1024), (platTime() - t0) * 1000, pcOk ? "with the kept one" : "nothing kept yet");
    if (pc) {
        size_t n = 0; std::vector<u8> o;
        if (vkGetPipelineCacheData(V.dev, pc, &n, 0) == VK_SUCCESS && n) { o.resize(n + 8); if (vkGetPipelineCacheData(V.dev, pc, &n, &o[8]) == VK_SUCCESS) { o.resize(n + 8); u64 h = sum(&o[8], n); memcpy(o.data(), &h, 8); if (!pcOk || o != pcOld) writeFileSafe(pcPath, o); } }
        vkDestroyPipelineCache(V.dev, pc, 0);
    }
    vkDestroyShaderModule(V.dev, vs, 0); vkDestroyShaderModule(V.dev, fsm, 0);

    VkCommandPoolCreateInfo cpi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = V.qf;
    vkCreateCommandPool(V.dev, &cpi, 0, &V.cp);
    VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; cai.commandPool = V.cp; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    vkAllocateCommandBuffers(V.dev, &cai, &V.cb);
    VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.acq);
    VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT; vkCreateFence(V.dev, &fci, 0, &V.fence);
    vkCreateSwap();
    V.ok = true;
    return true;
}

// The balloons for this frame (see BalBuf in screen.frag): tile size, tiles across, tiles down, how many; then one record
// each (room for MAX_BALLOONS), then the tile lists. Splattered paint goes to its own buffer, and only what changed is sent.
struct BalloonGpu { float cx, cy, r, phase; u32 col, col2, paint, seed; u32 skin, hw, hh; float skinR; };
static bool vkRoom(GpuBuf& b, size_t need) {   // at least this big (the old contents are lost when it grows); the GPU must be idle
    if (b.buf && b.size >= need) return true;
    GpuBuf n; if (!gbufCreate(n, need + need / 2, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)) return false;
    gbufFree(b); b = n; V.descDirty = true; return true;
}
static std::vector<SkinP> g_skinHave; static std::vector<u32> g_skinVer, g_skinAt;   // the skins in V.skin, in balloon order
static bool vkBalloons(const Doc& d, float t) {
    const size_t head = 16 + MAX_BALLOONS * sizeof(BalloonGpu);
    if (!V.skin.buf && !vkRoom(V.skin, 1 << 16)) return false;
    int n = tmin((int)d.balloons.size(), MAX_BALLOONS);
    if (!n) { if (!V.bal.buf && !vkRoom(V.bal, head + (1 << 16))) return false; memset(V.bal.map, 0, 16); g_skinHave.clear(); return true; }
    std::vector<SkinP> now; for (int i = 0; i < n; i++) if (d.balloons[i].skin) now.push_back(d.balloons[i].skin);
    bool same = now.size() == g_skinHave.size(); for (size_t i = 0; same && i < now.size(); i++) same = now[i]->col.size() == g_skinHave[i]->col.size();
    if (!same) {   // lay them out anew
        size_t px = 0; g_skinAt.clear(); for (auto& s : now) { bool fits = (px + s->col.size()) * 8 <= V.maxSsbo; g_skinAt.push_back(fits ? (u32)px + 1 : 0); if (fits) px += s->col.size(); }
        if (px && !vkRoom(V.skin, tmin(px * 8, V.maxSsbo))) { for (auto& a : g_skinAt) a = 0; }
        g_skinVer.assign(now.size(), 0);
    }
    for (size_t i = 0; i < now.size(); i++) {
        const BalloonSkin& s = *now[i]; if (!g_skinAt[i] || (same && now[i] == g_skinHave[i] && s.ver == g_skinVer[i])) continue;
        u32* o = (u32*)V.skin.map + (size_t)(g_skinAt[i] - 1) * 2; for (size_t k = 0; k < s.col.size(); k++) { o[k * 2] = s.col[k]; o[k * 2 + 1] = s.fx[k]; }
        g_skinVer[i] = s.ver;
    }
    g_skinHave.swap(now);
    static BalloonTiles T; balloonTiles(d, t, T);
    if (!vkRoom(V.bal, head + T.list.size() * 4)) return false;
    u32 g[4] = { (u32)T.ts, (u32)T.tx, (u32)T.ty, (u32)n }; memcpy(V.bal.map, g, 16);
    BalloonGpu* o = (BalloonGpu*)((u8*)V.bal.map + 16); size_t sk = 0;
    for (int i = 0; i < n; i++) {
        const Balloon& b = d.balloons[i]; BalloonGpu k = { T.cx[i], T.cy[i], b.r, b.phase, b.col, b.col2, b.paint, (b.seed & 255) | b.born << 8, 0, 0, 0, 0.f };
        if (b.skin) { k.skin = g_skinAt[sk++]; k.hw = (u32)b.skin->hw; k.hh = (u32)b.skin->hh; k.skinR = b.skin->r; }
        o[i] = k;
    }
    memcpy((u8*)V.bal.map + head, T.list.data(), T.list.size() * 4);
    return true;
}

// make sure the GPU images match the UI size and the document (size and layer capacity)
static bool vkEnsure(int uiw, int uih, const Doc& d) {
    if (V.ui.w != uiw || V.ui.h != uih) {
        vkDeviceWaitIdle(V.dev); gimgFree(V.ui); gbufFree(V.uiStg);
        if (!gimgCreate(V.ui, uiw, uih, 1) || !gbufCreate(V.uiStg, (size_t)uiw * uih * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of video memory (UI)");
    }
    int need = tmax(4, (int)d.layers.size());
    if (V.col.w != d.w || V.col.h != d.h || V.col.layers < need) {
        vkDeviceWaitIdle(V.dev);
        int cap = 4; while (cap < need) cap *= 2;
        cap = tmin(cap, (int)V.maxLayers);
        gimgFree(V.col); gimgFree(V.fx); gimgFree(V.fr); gbufFree(V.layStg);
        if (!gimgCreate(V.col, d.w, d.h, cap) || !gimgCreate(V.fx, d.w, d.h, cap)) return vkFail("out of video memory (layers)");
        size_t stg = tmax((size_t)d.w * d.h * 12, (size_t)4 << 20);
        if (!gbufCreate(V.layStg, stg, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of memory (staging)");
        for (auto& l : d.layers) { l->gpuDirty = mkRect(0, 0, d.w, d.h); }
        for (size_t i = 0; i < d.layers.size(); i++) d.layers[i]->gpuSlot = -1;
    }
    bool front = false; for (auto& l : d.layers) if (!l->ov.empty()) front = true;
    if (!V.fr.img || (front && (V.fr.w != d.w || V.fr.h != d.h || V.fr.layers != V.col.layers))) {
        vkDeviceWaitIdle(V.dev); gimgFree(V.fr);
        if (!gimgCreate(V.fr, front ? d.w : 1, front ? d.h : 1, front ? V.col.layers : 1)) return vkFail("out of video memory (layers)");
        if (front) for (auto& l : d.layers) if (!l->ov.empty()) l->gpuDirty = mkRect(0, 0, d.w, d.h);
    }
    if (V.descDirty) {
        VkDescriptorImageInfo fi = { V.samp, V.fr.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkDescriptorImageInfo ii[3] = { { V.samp, V.ui.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { V.samp, V.col.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { V.samp, V.fx.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
        VkDescriptorBufferInfo bi = { V.ubo.buf, 0, sizeof(UBOData) };
        VkDescriptorBufferInfo sb[2] = { { V.bal.buf, 0, tmin(V.bal.size, V.maxSsbo) }, { V.skin.buf, 0, tmin(V.skin.size, V.maxSsbo) } };
        VkWriteDescriptorSet w[7] = {};
        for (int i = 0; i < 7; i++) { w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[i].dstSet = V.ds; w[i].dstBinding = (uint32_t)i; w[i].descriptorCount = 1; }
        for (int i = 0; i < 3; i++) { w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &ii[i]; }
        w[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[3].pBufferInfo = &bi;
        for (int i = 0; i < 2; i++) { w[4 + i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[4 + i].pBufferInfo = &sb[i]; }
        w[6].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[6].pImageInfo = &fi;
        vkUpdateDescriptorSets(V.dev, 7, w, 0, 0);
        V.descDirty = false;
    }
    return true;
}

static void imgBarrier(VkCommandBuffer cb, VkImage img, uint32_t layers, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da, VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, layers };
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
    vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &b);
}

static std::vector<u32> g_shotPixels; static int g_shotW = 0, g_shotH = 0;

// draw one frame. Layers are uploaded into GPU slots 0..n-1 in document order (bottom first).
static bool vkFrame(const u32* ui, int uiw, int uih, const UBOData& ubo, Doc& d, bool wantShot) {
    if (!V.ok) return false;
    if (!V.sc || V.imgs.empty()) { vkRecreate(); if (V.imgs.empty()) return false; }
    vkWaitForFences(V.dev, 1, &V.fence, VK_TRUE, UINT64_MAX);
    if (!vkBalloons(d, ubo.view[3])) return vkFail("out of memory (balloons)");
    if (!vkEnsure(uiw, uih, d)) return false;
    uint32_t idx = 0;
    VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, UINT64_MAX, V.acq, 0, &idx);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { vkRecreate(); return false; }
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false;
    vkResetFences(V.dev, 1, &V.fence);
    const double c0 = platTime();
    memcpy(V.uiStg.map, ui, (size_t)uiw * uih * 4);
    memcpy(V.ubo.map, &ubo, sizeof ubo);
    bool shot = wantShot && V.canShot;
    if (shot && V.shot.size < (size_t)V.ext.width * V.ext.height * 4) { gbufFree(V.shot); if (!gbufCreate(V.shot, (size_t)V.ext.width * V.ext.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT)) shot = false; }

    VkCommandBuffer cb = V.cb; vkResetCommandBuffer(cb, 0);
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &bi);
    if (V.perf) {
        if (!V.qp) { VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = 2; vkCreateQueryPool(V.dev, &qi, 0, &V.qp); }
        vkCmdResetQueryPool(cb, V.qp, 0, 2); vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, V.qp, 0);
    }
    // UI
    imgBarrier(cb, V.ui.img, 1, V.ui.init ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy cp = {}; cp.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; cp.imageExtent = { (uint32_t)uiw, (uint32_t)uih, 1 };
    vkCmdCopyBufferToImage(cb, V.uiStg.buf, V.ui.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
    imgBarrier(cb, V.ui.img, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
               VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    V.ui.init = true;
    // layers: a layer whose slot changed (reordered / added) is uploaded whole
    std::vector<VkBufferImageCopy> cc, cf, co; size_t used = 0, cap = V.layStg.size;
    for (size_t i = 0; i < d.layers.size(); i++) {
        Layer& L = *d.layers[i];
        if (L.gpuSlot != (int)i) { L.gpuDirty = mkRect(0, 0, d.w, d.h); L.gpuSlot = (int)i; }
        if (L.gpuDirty.empty()) continue;
        IRect R = L.gpuDirty.clipped(d.w, d.h);
        if (R.empty()) { L.gpuDirty = IRect(); continue; }
        // upload as many whole rows as fit this frame; the rest stays dirty for the next frame
        const bool ov = !L.ov.empty(); const size_t planes = ov ? 3 : 2;
        size_t rowB = (size_t)R.w() * 4; size_t room = used < cap ? cap - used : 0; int rows = (int)tmin((size_t)R.h(), room / (rowB * planes));
        if (rows <= 0) break;
        IRect part = R; part.y1 = R.y0 + rows;
        u8* base = (u8*)V.layStg.map + used;
        if (R.x0 == 0 && R.y0 == 0 && R.w() == d.w && R.h() == d.h) L.grass = false;   // a whole upload re-checks for grass
        std::atomic<bool> grass{ L.grass };
        parRows(part.y0, part.y1, part.w(), [&](int ya, int yb) { for (int y = ya; y < yb; y++) {
            if (!grass) { const u32* fr = &L.fx[(size_t)y * d.w + part.x0]; for (int k = 0; k < part.w(); k++) if (isGrassSrc(fr[k])) { grass = true; break; } }
            memcpy(base + (size_t)(y - part.y0) * rowB, &L.col[(size_t)y * d.w + part.x0], rowB);
            memcpy(base + rowB * rows + (size_t)(y - part.y0) * rowB, &L.fx[(size_t)y * d.w + part.x0], rowB);
            if (ov) memcpy(base + rowB * rows * 2 + (size_t)(y - part.y0) * rowB, &L.ov[(size_t)y * d.w + part.x0], rowB);
        } });
        L.grass = grass;
        VkBufferImageCopy c = {}; c.bufferOffset = used; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (uint32_t)i, 1 };
        c.imageOffset = { part.x0, part.y0, 0 }; c.imageExtent = { (uint32_t)part.w(), (uint32_t)rows, 1 };
        cc.push_back(c); c.bufferOffset = used + rowB * rows; cf.push_back(c);
        if (ov) { c.bufferOffset = used + rowB * rows * 2; co.push_back(c); }
        used += rowB * rows * planes; used = (used + 15) & ~(size_t)15;
        if (rows == R.h()) L.gpuDirty = IRect(); else { L.gpuDirty = R; L.gpuDirty.y0 = part.y1; }
    }
    if (!cc.empty() || !V.col.init) {
        VkImageLayout from = V.col.init ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
        imgBarrier(cb, V.col.img, V.col.layers, from, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        imgBarrier(cb, V.fx.img, V.fx.layers, from, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        if (!cc.empty()) {
            vkCmdCopyBufferToImage(cb, V.layStg.buf, V.col.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)cc.size(), cc.data());
            vkCmdCopyBufferToImage(cb, V.layStg.buf, V.fx.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)cf.size(), cf.data());
        }
        imgBarrier(cb, V.col.img, V.col.layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        imgBarrier(cb, V.fx.img, V.fx.layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        V.col.init = V.fx.init = true;
    }
    if (!co.empty() || !V.fr.init) {
        imgBarrier(cb, V.fr.img, V.fr.layers, V.fr.init ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        if (!co.empty()) vkCmdCopyBufferToImage(cb, V.layStg.buf, V.fr.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)co.size(), co.data());
        imgBarrier(cb, V.fr.img, V.fr.layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        V.fr.init = true;
    }

    VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rbi.renderPass = V.rp; rbi.framebuffer = V.fbs[idx]; rbi.renderArea.extent = V.ext;
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp = { 0, 0, (float)V.ext.width, (float)V.ext.height, 0, 1 }; vkCmdSetViewport(cb, 0, 1, &vp);
    VkRect2D sc = { { 0, 0 }, V.ext }; vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pipe);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &V.ds, 0, 0);
    vkCmdDraw(cb, 3, 1, 0, 0);
    vkCmdEndRenderPass(cb);
    if (V.perf) vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, V.qp, 1);
    V.cpuMs = (platTime() - c0) * 1000;
    if (shot) {
        imgBarrier(cb, V.imgs[idx], 1, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { V.ext.width, V.ext.height, 1 };
        vkCmdCopyImageToBuffer(cb, V.imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, V.shot.buf, 1, &c);
        imgBarrier(cb, V.imgs[idx], 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_READ_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    }
    vkEndCommandBuffer(cb);
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &V.acq; si.pWaitDstStageMask = &ws;
    si.commandBufferCount = 1; si.pCommandBuffers = &cb; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx];
    vkQueueSubmit(V.q, 1, &si, V.fence);
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx;
    r = vkQueuePresentKHR(V.q, &pi);
    if (V.perf) {
        vkWaitForFences(V.dev, 1, &V.fence, VK_TRUE, UINT64_MAX); u64 q[2] = {};
        if (vkGetQueryPoolResults(V.dev, V.qp, 0, 2, sizeof q, q, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) V.gpuMs = (double)(q[1] - q[0]) * V.tick / 1e6;
    }
    if (shot) {
        vkWaitForFences(V.dev, 1, &V.fence, VK_TRUE, UINT64_MAX);
        g_shotW = (int)V.ext.width; g_shotH = (int)V.ext.height; g_shotPixels.resize((size_t)g_shotW * g_shotH);
        const u8* s = (const u8*)V.shot.map; bool bgr = V.fmt == VK_FORMAT_B8G8R8A8_UNORM || V.fmt == VK_FORMAT_B8G8R8A8_SRGB;
        for (size_t i = 0; i < g_shotPixels.size(); i++) g_shotPixels[i] = bgr ? RGBA(s[i * 4 + 2], s[i * 4 + 1], s[i * 4], 255) : RGBA(s[i * 4], s[i * 4 + 1], s[i * 4 + 2], 255);
    }
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) vkRecreate();
    return true;
}
