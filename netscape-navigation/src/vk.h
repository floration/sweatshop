// vk.h - Vulkan: uploads the painted desktop and shows it, flat or through the television in crt.h. vulkan-1.dll is loaded at runtime (needs 1.3).
#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
static const uint32_t SPV_VERT[] =
#include "spv/present.vert.inc"
;
static const uint32_t SPV_FRAG[] =
#include "spv/present.frag.inc"
;
#define VKFUNCS(X) \
  X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceSurfaceSupportKHR) \
  X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceMemoryProperties) \
  X(vkGetPhysicalDeviceProperties) X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) \
  X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) \
  X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
  X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) \
  X(vkResetFences) X(vkAcquireNextImageKHR) X(vkResetCommandBuffer) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
  X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdBindPipeline) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdPushConstants) \
  X(vkCmdDraw) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkCreateBuffer) \
  X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) X(vkCmdPipelineBarrier) \
  X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCreateSampler) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
  X(vkDestroyImage) X(vkDestroyBuffer) X(vkFreeMemory) X(vkDestroyPipeline) X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

#include "hdr.h"
struct Vkr {
    VkFormat plain; VkColorSpaceKHR space = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; bool wide = false, look = true; HdrInfo hdr;   // plain: the format of an ordinary monitor. wide: Windows can be given HDR pictures. look: see again what the monitor can do
    float tick = 0; uint64_t tickMask = ~0ull;   // nanoseconds in one step of the graphics card's clock, 0 = it has none
    HWND hwnd; VkInstance inst; VkSurfaceKHR surf; VkPhysicalDevice pd; VkDevice dev; VkQueue q; uint32_t qf;
    VkPhysicalDeviceMemoryProperties mp; VkFormat fmt; VkPipelineLayout pl; VkPipeline pipe; VkDescriptorSetLayout dsl; VkDescriptorSet set;
    VkCommandPool pool; VkSwapchainKHR sc = 0; VkExtent2D ext = { 0, 0 };
    std::vector<VkImage> imgs; std::vector<VkImageView> views; std::vector<VkSemaphore> done; VkImage pic = 0; VkImageView picView; VkDeviceMemory picMem; int pw = 0, ph = 0; VkSampler sm;   // pic: the desktop, pw x ph
    struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer buf; void* map; } fr[2];
    int fi = 0; bool dirty = false, fresh = true, got = false; uint32_t idx = 0; VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
};
static Vkr V;
struct PresentPC { float win[2], off[2], size[2], res[2], hdr; };
static bool g_hdr = true;   // use HDR when the monitor is in HDR mode
static bool g_quiet = false; static float g_time = 0, g_on = 1; static bool g_crt = true;
static void fatal(const char* m) { if (g_quiet) { FILE* f = fopen("test_results\\test.log", "a"); if (f) { fprintf(f, "FATAL %s\n", m); fclose(f); } } else MessageBoxA(0, m, "NETSCAPE NAVIGATION", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) { for (uint32_t i = 0; i < V.mp.memoryTypeCount; i++) if ((bits & (1u << i)) && (V.mp.memoryTypes[i].propertyFlags & want) == want) return i; fatal("no suitable Vulkan memory type"); return 0; }
static void makeImage(uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags use, VkImage& img, VkImageView& view, VkDeviceMemory* keep = nullptr) {
    VkImageCreateInfo ic = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ic.imageType = VK_IMAGE_TYPE_2D; ic.format = f; ic.extent = { w, h, 1 }; ic.mipLevels = 1; ic.arrayLayers = 1; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_OPTIMAL; ic.usage = use; VKC(vkCreateImage(V.dev, &ic, 0, &img));
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, img, &mr); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; VkDeviceMemory mem; ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(V.dev, &ai, 0, &mem)); VKC(vkBindImageMemory(V.dev, img, mem, 0)); if (keep) *keep = mem;
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; VKC(vkCreateImageView(V.dev, &vi, 0, &view));
}
static void makeBuffer(VkDeviceSize sz, VkBufferUsageFlags use, VkBuffer& b, void** map, VkDeviceMemory* keep = nullptr) {
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = sz; bi.usage = use; VKC(vkCreateBuffer(V.dev, &bi, 0, &b)); VkDeviceMemory m; VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, b, &mr); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); VKC(vkAllocateMemory(V.dev, &ai, 0, &m)); VKC(vkBindBufferMemory(V.dev, b, m, 0)); VKC(vkMapMemory(V.dev, m, 0, VK_WHOLE_SIZE, 0, map)); if (keep) *keep = m;
}
static void imgBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da, VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &b);
}
static void vkrFormat(VkFormat f);
// An HDR monitor gets linear light as 16 bit floats (scRGB: 1.0 is 80 nits, the colors are those of sRGB), every other one the usual 8 bits
static void hdrLook() {
    V.look = false; V.hdr = HdrInfo(); if (V.wide && g_hdr && !g_quiet) V.hdr = hdrOf(V.hwnd); V.space = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; VkFormat want = V.plain;
    if (V.hdr.on) { uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &n, 0); std::vector<VkSurfaceFormatKHR> fs(n); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &n, fs.data()); V.hdr.on = false; for (auto& f : fs) if (f.format == VK_FORMAT_R16G16B16A16_SFLOAT && f.colorSpace == VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT) { V.hdr.on = true; want = f.format; V.space = f.colorSpace; } }
    if (want != V.fmt) vkrFormat(want);
}
static bool createSwapchain() {
    vkDeviceWaitIdle(V.dev); if (V.look) hdrLook(); VkSurfaceCapabilitiesKHR caps; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &caps)); VkExtent2D e = caps.currentExtent;
    if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(V.hwnd, &rc); e.width = rc.right; e.height = rc.bottom; } if (!e.width || !e.height) return false;
    // no queue of old pictures: the newest one replaces whatever is waiting. Only where that does not exist, wait in line, but in the shortest one
    uint32_t mn = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &mn, 0); std::vector<VkPresentModeKHR> pm(mn); vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &mn, pm.data()); V.mode = VK_PRESENT_MODE_FIFO_KHR; for (auto m : { VK_PRESENT_MODE_IMMEDIATE_KHR, VK_PRESENT_MODE_MAILBOX_KHR }) if (std::find(pm.begin(), pm.end(), m) != pm.end()) V.mode = m;
    uint32_t n = V.mode == VK_PRESENT_MODE_FIFO_KHR ? std::max(2u, caps.minImageCount) : std::max(3u, caps.minImageCount + 1); if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount; VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; if (!(caps.supportedCompositeAlpha & ca)) for (uint32_t b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = V.space; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = V.mode; ci.clipped = VK_TRUE; ci.oldSwapchain = V.sc;
    VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(V.dev, &ci, 0, &ns)); for (auto s : V.done) vkDestroySemaphore(V.dev, s, 0); for (auto v : V.views) vkDestroyImageView(V.dev, v, 0); V.done.clear(); V.views.clear(); if (V.sc) vkDestroySwapchainKHR(V.dev, V.sc, 0);
    V.sc = ns; V.ext = e; uint32_t cnt_ = 0; vkGetSwapchainImagesKHR(V.dev, V.sc, &cnt_, 0); V.imgs.resize(cnt_); vkGetSwapchainImagesKHR(V.dev, V.sc, &cnt_, V.imgs.data());
    for (uint32_t i = 0; i < cnt_; i++) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VkSemaphore s; VKC(vkCreateSemaphore(V.dev, &si, 0, &s)); V.done.push_back(s); VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = V.imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = V.fmt; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; VkImageView v; VKC(vkCreateImageView(V.dev, &vi, 0, &v)); V.views.push_back(v); }
    V.dirty = false; return true;
}
static VkShaderModule shaderModule(const uint32_t* code, size_t bytes) { VkShaderModuleCreateInfo ci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; ci.codeSize = bytes; ci.pCode = code; VkShaderModule m; VKC(vkCreateShaderModule(V.dev, &ci, 0, &m)); return m; }
// Every pipeline here covers its whole target with one triangle. blend: 0 replaces, 2 is a layer with a as its cover
static VkPipeline makePipe(const uint32_t* frag, size_t bytes, std::initializer_list<VkFormat> fmts, VkPipelineLayout pl, int blend = 0) {
    static VkShaderModule vert = shaderModule(SPV_VERT, sizeof SPV_VERT); VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } }; st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vert; st[0].pName = "main"; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = shaderModule(frag, bytes); st[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vii = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT; VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 0xF;
    if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; }
    const std::vector<VkPipelineColorBlendAttachmentState> bas(fmts.size(), ba); VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = (uint32_t)bas.size(); cb.pAttachments = bas.data(); VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; ds.dynamicStateCount = 2; ds.pDynamicStates = dyn; VkPipelineRenderingCreateInfo rci = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; rci.colorAttachmentCount = (uint32_t)fmts.size(); rci.pColorAttachmentFormats = fmts.begin();
    VkGraphicsPipelineCreateInfo gp = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gp.pNext = &rci; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp; gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pColorBlendState = &cb; gp.pDynamicState = &ds; gp.layout = pl; VkPipeline p; VKC(vkCreateGraphicsPipelines(V.dev, 0, 1, &gp, 0, &p)); return p;
}
static void beginDraw(VkCommandBuffer cb, const VkImageView* to, uint32_t n, VkExtent2D e, bool keep = false) {
    VkRenderingAttachmentInfo ca[4] = {}; for (uint32_t i = 0; i < n; i++) { ca[i].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca[i].imageView = to[i]; ca[i].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca[i].loadOp = keep ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR; ca[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE; } VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea = { { 0, 0 }, e }; ri.layerCount = 1; ri.colorAttachmentCount = n; ri.pColorAttachments = ca; vkCmdBeginRendering(cb, &ri);
    VkViewport v = { 0, 0, (float)e.width, (float)e.height, 0, 1 }; vkCmdSetViewport(cb, 0, 1, &v); vkCmdSetScissor(cb, 0, 1, &ri.renderArea);
}
// where the picture sits in a window of w x h; with the television on there is room around it for the cabinet
static void fitPicture(float w, float h, float& ox, float& oy, float& sw, float& sh) { float m = g_crt ? .92f : 1.f, k = std::min(w * m / SW, h * m / SH); sw = floorf(SW * k + .5f); sh = floorf(SH * k + .5f); ox = floorf((w - sw) / 2); oy = floorf((h - sh) / 2); }
#include "crt.h"
// Only the two passes that draw for the monitor itself know its format
static void vkrFormat(VkFormat f) { V.fmt = f; if (V.pipe) vkDestroyPipeline(V.dev, V.pipe, 0); V.pipe = makePipe(SPV_FRAG, sizeof SPV_FRAG, { f }, V.pl); if (C.pl) crtOutputPipe(); }
// The picture of the desktop, again whenever the desktop has changed its size. Nothing may be on the graphics card
static void vkrDesktop() {
    if (V.pic) { vkDestroyImageView(V.dev, V.picView, 0); vkDestroyImage(V.dev, V.pic, 0); vkFreeMemory(V.dev, V.picMem, 0); }
    makeImage(SW, SH, VK_FORMAT_B8G8R8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, V.pic, V.picView, &V.picMem); V.pw = SW; V.ph = SH; V.fresh = true;
    VkDescriptorImageInfo ii = { V.sm, V.picView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = V.set; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0);
}

static void vkrInit(HINSTANCE hi, HWND hwnd) {
    V.hwnd = hwnd; HMODULE lib = LoadLibraryA("vulkan-1.dll"); if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr"); vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    const char* iext[] = { "VK_KHR_surface", "VK_KHR_win32_surface", VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME }; auto list = (PFN_vkEnumerateInstanceExtensionProperties)vkGetInstanceProcAddr(0, "vkEnumerateInstanceExtensionProperties"); if (list) { uint32_t k = 0; list(0, &k, 0); std::vector<VkExtensionProperties> xs(k); list(0, &k, xs.data()); for (auto& x : xs) V.wide |= !strcmp(x.extensionName, iext[2]); } VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.pApplicationName = "netnav"; app.apiVersion = VK_API_VERSION_1_3; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &app; ici.enabledExtensionCount = V.wide ? 3 : 2; ici.ppEnabledExtensionNames = iext; if (vkCreateInstance(&ici, 0, &V.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOAD(f) f = (PFN_##f)vkGetInstanceProcAddr(V.inst, #f); if (!f) fatal("missing Vulkan function " #f);
    VKFUNCS(VKLOAD)
    VkWin32SurfaceCreateInfoKHR sci = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; sci.hinstance = hi; sci.hwnd = hwnd; VKC(vkCreateWin32SurfaceKHR(V.inst, &sci, 0, &V.surf));
    uint32_t n = 0; vkEnumeratePhysicalDevices(V.inst, &n, 0); std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(V.inst, &n, pds.data()); int best = -1;
    for (auto pd : pds) {
        VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); if (pp.apiVersion < VK_API_VERSION_1_3) continue; uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0); std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
        for (uint32_t i = 0; i < qn; i++) { VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pres); if ((qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) { int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1; if (s > best) { best = s; V.pd = pd; V.qf = i; const uint32_t bits = qp[i].timestampValidBits; V.tick = bits ? pp.limits.timestampPeriod : 0; V.tickMask = bits >= 64 ? ~0ull : (1ull << bits) - 1; } break; } }
    }
    if (best < 0) fatal("No Vulkan 1.3 GPU that can draw to a window was found."); vkGetPhysicalDeviceMemoryProperties(V.pd, &V.mp);
    float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qci.queueFamilyIndex = V.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio; const char* dext[] = { "VK_KHR_swapchain" }; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = VK_TRUE;
    VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dci.pNext = &f13; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext; VKC(vkCreateDevice(V.pd, &dci, 0, &V.dev)); vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);
    uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &fn, 0); std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &fn, fs.data()); V.fmt = fs[0].format; for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = f.format; break; } V.plain = V.fmt;
    VkSamplerCreateInfo smi = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smi.magFilter = smi.minFilter = VK_FILTER_LINEAR; smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(V.dev, &smi, 0, &V.sm));
    VkDescriptorSetLayoutBinding lb = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = 1; dli.pBindings = &lb; VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &V.dsl));
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 1; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps; VkDescriptorPool dp; VKC(vkCreateDescriptorPool(V.dev, &dpi, 0, &dp)); VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &V.dsl; VKC(vkAllocateDescriptorSets(V.dev, &dai, &V.set));
    VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PresentPC) }; VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &V.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &V.pl));
    vkrFormat(V.fmt);
    VkCommandPoolCreateInfo cpi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = V.qf; VKC(vkCreateCommandPool(V.dev, &cpi, 0, &V.pool));
    for (auto& f : V.fr) { VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; cai.commandPool = V.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(V.dev, &cai, &f.cb)); VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(V.dev, &fci, 0, &f.fence)); VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(V.dev, &si, 0, &f.acq)); makeBuffer(MODES[NMODE - 1].w * MODES[NMODE - 1].h * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, f.buf, &f.map); }   // large enough for every size of the desktop
    vkrDesktop(); crtInit(V.sm);
}
// ------------------------------------------------------------------ the mouse
// From a dot of the window to a place on the picture, -1..1, through the same glass the picture is seen through
static void onPic(float w, float h, int x, int y, float& a, float& b) { float ox, oy, sw, sh; fitPicture(w, h, ox, oy, sw, sh); a = (x + .5f - ox) / sw * 2 - 1; b = (y + .5f - oy) / sh * 2 - 1; if (g_crt) tubeAt(a * TUBE_ASP, b, a, b); }
static void toPic(float w, float h, int& x, int& y) { float a, b; onPic(w, h, x, y, a, b); x = (int)floorf((a * .5f + .5f) * SW); y = (int)floorf((b * .5f + .5f) * SH); }
static bool inPic(float w, float h, int x, int y) { float a, b; onPic(w, h, x, y, a, b); return fabsf(a) < 1 && fabsf(b) < 1; }
// The nearest dot of the window that is on the picture. tubeAt() is nearly the identity, so correcting by the error finds the way back through it
static void intoPic(float w, float h, int& x, int& y) {
    if (inPic(w, h, x, y)) return; float ox, oy, sw, sh, a, b; fitPicture(w, h, ox, oy, sw, sh); onPic(w, h, x, y, a, b); const float ta = clampv(a, -1 + 3 / sw, 1 - 3 / sw), tb = clampv(b, -1 + 3 / sh, 1 - 3 / sh); float p = ta, q = tb;
    if (g_crt) for (int i = 0; i < 12; i++) { float u, v; tubeAt(p * TUBE_ASP, q, u, v); p = clampv(p + ta - u, -1.f, 1.f); q = clampv(q + tb - v, -1.f, 1.f); } x = (int)floorf(ox + (p * .5f + .5f) * sw); y = (int)floorf(oy + (q * .5f + .5f) * sh);
}
// Is the power button there? Only a pointer that was let go gets that far; everybody else presses F12
static bool onPower(float w, float h, int x, int y) {
    if (!g_crt || TV.show_cabinet < .5f || inPic(w, h, x, y)) return false;
    const Spot s = powerSpot(w, h);
    return x >= s.x0 && x <= s.x1 && y >= s.y0 && y <= s.y1;
}

static void record(VkCommandBuffer cb, Vkr::Frame& f, const u32* px, VkImage dst, VkImageView dv, VkExtent2D e) {
    if (V.pw != SW || V.ph != SH) { vkrDesktop(); crtDesktop(); }
    memcpy(f.map, px, (size_t)SW * SH * 4); imgBarrier(cb, V.pic, V.fresh ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT); V.fresh = false;
    VkBufferImageCopy bc = {}; bc.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bc.imageExtent = { (u32)SW, (u32)SH, 1 }; vkCmdCopyBufferToImage(cb, f.buf, V.pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
    imgBarrier(cb, V.pic, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    imgBarrier(cb, dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
    if (g_crt) { crtRecord(cb, dv, e); return; } C.held = false;   // the phosphor forgets while the television is away
    beginDraw(cb, &dv, 1, e); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &V.set, 0, 0);
    PresentPC pc = { { (float)e.width, (float)e.height } }; pc.hdr = V.hdr.on ? V.hdr.white / 80 : 0; pc.res[0] = (float)SW; pc.res[1] = (float)SH; fitPicture(pc.win[0], pc.win[1], pc.off[0], pc.off[1], pc.size[0], pc.size[1]); vkCmdPushConstants(cb, V.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc); vkCmdDraw(cb, 3, 1, 0, 0); vkCmdEndRendering(cb);
}
// All the waiting happens in here, before the mouse is read; vkrFrame() then shows what was painted without waiting for anything.
static bool vkrReady() {
    if (V.got) return true; if (V.dirty || !V.sc) { if (!createSwapchain()) return false; } VkFence both[2] = { V.fr[0].fence, V.fr[1].fence }; vkWaitForFences(V.dev, 2, both, VK_TRUE, UINT64_MAX); VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, UINT64_MAX, V.fr[V.fi].acq, 0, &V.idx);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { V.dirty = true; return false; } return V.got = r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR;
}
static void vkrFrame(const u32* px) {
    if (!V.got) return; V.got = false; auto& f = V.fr[V.fi]; const uint32_t idx = V.idx; VkResult r;
    vkResetFences(V.dev, 1, &f.fence); vkResetCommandBuffer(f.cb, 0); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; vkBeginCommandBuffer(f.cb, &bi); record(f.cb, f, px, V.imgs[idx], V.views[idx], V.ext);
    imgBarrier(f.cb, V.imgs[idx], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT); vkEndCommandBuffer(f.cb);
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws; si.commandBufferCount = 1; si.pCommandBuffers = &f.cb; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx]; VKC(vkQueueSubmit(V.q, 1, &si, f.fence));
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx; r = vkQueuePresentKHR(V.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) V.dirty = true; V.fi ^= 1;
}
// the self test's camera: the same pass into a picture that can be read back
static std::vector<u32> vkrShot(const u32* px, u32 w, u32 h, std::vector<uint16_t>* halves = nullptr) {   // halves: an HDR picture, 4 half floats for each dot
    VkImage img; VkImageView view; VkBuffer buf; void* map; VkDeviceMemory im, bm; const u32 bytes = halves ? 8 : 4; makeImage(w, h, V.fmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, img, view, &im); makeBuffer((VkDeviceSize)w * h * bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, buf, &map, &bm);
    auto& f = V.fr[0]; vkQueueWaitIdle(V.q); vkResetCommandBuffer(f.cb, 0); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; vkBeginCommandBuffer(f.cb, &bi); record(f.cb, f, px, img, view, { w, h });
    imgBarrier(f.cb, img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy bc = {}; bc.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bc.imageExtent = { w, h, 1 }; vkCmdCopyImageToBuffer(f.cb, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &bc); vkEndCommandBuffer(f.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &f.cb; VKC(vkQueueSubmit(V.q, 1, &si, 0)); vkQueueWaitIdle(V.q);
    std::vector<u32> out; if (halves) halves->assign((uint16_t*)map, (uint16_t*)map + (size_t)w * h * 4); else out.assign((u32*)map, (u32*)map + w * h); vkDestroyBuffer(V.dev, buf, 0); vkFreeMemory(V.dev, bm, 0); vkDestroyImageView(V.dev, view, 0); vkDestroyImage(V.dev, img, 0); vkFreeMemory(V.dev, im, 0); for (u32& c : out) { if (V.fmt != VK_FORMAT_B8G8R8A8_UNORM) c = (c & 0xFF00FF00) | (c >> 16 & 255) | (c & 255) << 16; c &= 0xFFFFFF; } return out;
}
