// vk.h - the Vulkan side. Passes: light on the table (gathers), the view (gathers), glare chain, then tone curve and interface.
// Everything ends in an offscreen picture that is copied to the window, so tests and exports run without one.
#pragma once
#include "base.h"
#define VK_NO_PROTOTYPES
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"

static const u32 SPV_VERT[] =
#include "spv/full.vert.inc"
;
static const u32 SPV_VIEW[] =
#include "spv/view.frag.inc"
;
static const u32 SPV_LIGHT[] =
#include "spv/light.frag.inc"
;
static const u32 SPV_RESOLVE[] =
#include "spv/resolve.frag.inc"
;
static const u32 SPV_POST[] =
#include "spv/post.frag.inc"
;

#define VKF(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkCreateDevice) X(vkGetDeviceQueue) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCreateShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
    X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkBindImageMemory) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) \
    X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage) X(vkCmdClearColorImage) \
    X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCreateSemaphore) \
    X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkDeviceWaitIdle)
#define VKW(X) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkCreateWin32SurfaceKHR)
#define X(n) static PFN_##n n;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr; static PFN_vkCreateInstance vkCreateInstance;
VKF(X) VKW(X)
#undef X

static const int ATL = 4096, CELL = 256, CELLS = 256, LMN = 1024, NOI = 64, MAXPART = 400, MAXGRP = 36, MAXORB = 8, MAXBOX = 8, MAXZONE = 8;
struct GDie { float ax[4], ay[4], az[4], pos[4], info[4], ext[4], s[44], c[10][4]; };
struct GFace { float n[4], c[4], u[4], v[4]; };
struct GOrb { float p[4], c[4]; };
struct GZone { float p[4], s[4], c[4], d[4]; };
struct GGroup { float s[4], i[4], ca[4], cb[4], da[4], db[4]; };
struct GPart { float a[4], x[4], y[4], z[4], m[4]; };
struct GScene { float cam[4][4], sky[4][4], lit[MAXBOX * 4][4], tab[4][4]; int cnt[4], cnt2[4]; GOrb orb[MAXORB]; GZone zone[MAXZONE]; GGroup grp[MAXGRP]; GPart part[MAXPART]; float pane[36][4], pcam[4][4], pdie[12][4][4]; GDie dice[12]; GFace faces[CELLS * 8 + 12 * 24 + 32]; };   // the extra planes are the ones without a number
struct PushC { float res[4]; int fr[4]; };
struct GImg { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; VkFramebuffer fb = 0; int w = 0, h = 0, mips = 1; bool fresh = true; };
struct GBuf { VkBuffer buf = 0; VkDeviceMemory mem = 0; void* map = 0; size_t size = 0; };
struct Vk {
    VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkSwapchainKHR sc = 0; VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = {}; std::vector<VkImage> imgs; std::vector<VkSemaphore> done; VkSemaphore acq = 0;
    VkPipelineCache cache = 0; std::string cacheFile;   // compiled shaders from last time, so only the first start is slow
    VkRenderPass rpAcc = 0, rpOut = 0; VkPipelineLayout pl = 0; VkPipeline pView = 0, pLight = 0, pPost = 0, pRes = 0; GImg res; float pcam[4][4] = {}, pdie[12][4][4] = {}; bool histOk = false, moved = false;   /* swift: the last camera, whether the last picture can be carried on, whether the last frame was one in motion */ VkDescriptorSetLayout dsl = 0; VkDescriptorSet ds = 0; VkSampler lin = 0, rep = 0; VkCommandPool cp = 0; VkCommandBuffer cb = 0;
    GImg acc, lm, lmS, hdr, out, ui, atlas, noise; GBuf scene, stg, atl, back; bool ok = false, descDirty = true; std::vector<int> dirtyCells; u32 seed = 1; float gpuMs = 0;
    std::atomic<VkPipeline> late{ 0 }; std::atomic<bool> lateDone{ false }; bool full = false;   // the shader with all effects: translated in the background while the simple one already draws
} V;
static bool vkLate(bool wait) {   // true once the full shader is in use
    if (V.full) return true; while (wait && !V.lateDone) Sleep(5); if (!V.lateDone) return false; if (V.late) V.pView = V.late; V.full = true; return true;
}
static std::string g_vkErr;
static bool vkFail(const char* m) { g_vkErr = m; LOG("vulkan: %s", m); return false; }
static const VkImageLayout L_GEN = VK_IMAGE_LAYOUT_GENERAL, L_UN = VK_IMAGE_LAYOUT_UNDEFINED;

static u32 memType(u32 bits, VkMemoryPropertyFlags want) { VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(V.pd, &mp); for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return ~0u; }
static void imgFree(GImg& g) { if (g.fb) vkDestroyFramebuffer(V.dev, g.fb, 0); if (g.view) vkDestroyImageView(V.dev, g.view, 0); if (g.img) vkDestroyImage(V.dev, g.img, 0); if (g.mem) vkFreeMemory(V.dev, g.mem, 0); g = GImg(); }
static bool imgMake(GImg& g, int w, int h, int mips, VkFormat f, VkRenderPass rp = 0, int depth = 1) {
    imgFree(g); g.w = w; g.h = h; g.mips = mips; VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = depth > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ii.format = f; ii.extent = { (u32)w, (u32)h, (u32)depth }; ii.mipLevels = mips; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | (rp ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0); if (vkCreateImage(V.dev, &ii, 0, &g.img) != VK_SUCCESS) { g.img = 0; return vkFail("could not create an image"); }
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, g.img, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &g.mem) != VK_SUCCESS) return vkFail("out of video memory"); vkBindImageMemory(V.dev, g.img, g.mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = g.img; vi.viewType = depth > 1 ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)mips, 0, 1 }; V.descDirty = true; if (vkCreateImageView(V.dev, &vi, 0, &g.view) != VK_SUCCESS) return vkFail("image view failed");
    if (rp) { VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fi.renderPass = rp; fi.attachmentCount = 1; fi.pAttachments = &g.view; fi.width = w; fi.height = h; fi.layers = 1; if (vkCreateFramebuffer(V.dev, &fi, 0, &g.fb) != VK_SUCCESS) return vkFail("framebuffer failed"); } return true;
}
static bool bufNeed(GBuf& b, size_t n, VkBufferUsageFlags use) {
    if (b.size >= n) return true; if (b.buf) vkDestroyBuffer(V.dev, b.buf, 0); if (b.mem) vkFreeMemory(V.dev, b.mem, 0); b = GBuf(); VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = n; bi.usage = use; if (vkCreateBuffer(V.dev, &bi, 0, &b.buf) != VK_SUCCESS) { b.buf = 0; return vkFail("buffer failed"); }
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, b.buf, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &b.mem) != VK_SUCCESS) return vkFail("out of memory");
    vkBindBufferMemory(V.dev, b.buf, b.mem, 0); if (vkMapMemory(V.dev, b.mem, 0, VK_WHOLE_SIZE, 0, &b.map) != VK_SUCCESS) return vkFail("map failed"); b.size = n; return true;
}
static void barrier(VkImage img, u32 mip, u32 nmip, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, mip, nmip, 0, 1 }; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(V.cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, 0, 0, 0, 1, &b);
}
static void sync(GImg& g) { barrier(g.img, 0, g.mips, L_GEN, L_GEN); }
static void wake(GImg& g) { if (!g.fresh) return; g.fresh = false; barrier(g.img, 0, g.mips, L_UN, L_GEN); VkClearColorValue z = {}; VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)g.mips, 0, 1 }; vkCmdClearColorImage(V.cb, g.img, L_GEN, &z, 1, &r); sync(g); }
static void cmdBegin() { VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(V.cb, &bi); }
static void blit(GImg& a, int am, int aw, int ah, GImg& b, int bm, int bw, int bh, VkFilter f) { VkImageBlit r = {}; r.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)am, 0, 1 }; r.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)bm, 0, 1 }; r.srcOffsets[1] = { aw, ah, 1 }; r.dstOffsets[1] = { bw, bh, 1 }; vkCmdBlitImage(V.cb, a.img, L_GEN, b.img, L_GEN, 1, &r, f); }

static void swapMake() {
    vkDeviceWaitIdle(V.dev); VkSurfaceCapabilitiesKHR cap; if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &cap) != VK_SUCCESS) return; V.imgs.clear(); V.ext = cap.currentExtent; if (!V.ext.width || !V.ext.height) return;
    u32 n = cap.minImageCount + 1; if (cap.maxImageCount) n = std::min(n, cap.maxImageCount); VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = V.ext; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = cap.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = 1; ci.oldSwapchain = V.sc;
    VkSwapchainKHR sc = 0; if (vkCreateSwapchainKHR(V.dev, &ci, 0, &sc) != VK_SUCCESS) return; if (V.sc) vkDestroySwapchainKHR(V.dev, V.sc, 0); V.sc = sc; vkGetSwapchainImagesKHR(V.dev, sc, &n, 0); V.imgs.resize(n); vkGetSwapchainImagesKHR(V.dev, sc, &n, V.imgs.data()); while (V.done.size() < n) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VkSemaphore s; vkCreateSemaphore(V.dev, &si, 0, &s); V.done.push_back(s); }
}
static VkRenderPass passMake(VkFormat f, bool keep) {
    VkAttachmentDescription ad = {}; ad.format = f; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = keep ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = ad.finalLayout = L_GEN;
    VkAttachmentReference ar = { 0, L_GEN }; VkSubpassDescription sd = {}; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar; VkRenderPassCreateInfo rp = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rp.attachmentCount = 1; rp.pAttachments = &ad; rp.subpassCount = 1; rp.pSubpasses = &sd; VkRenderPass r = 0; vkCreateRenderPass(V.dev, &rp, 0, &r); return r;
}
static VkShaderModule shader(const u32* c, size_t n) { VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = n; mi.pCode = c; VkShaderModule m = 0; vkCreateShaderModule(V.dev, &mi, 0, &m); return m; }
static VkPipeline pipeMake(VkShaderModule vs, VkShaderModule fs, VkRenderPass rp, bool blend, bool full = true) {
    VkSpecializationMapEntry me = { 0, 0, 4 }; VkBool32 fv = full; VkSpecializationInfo si = { 1, &me, 4, &fv };
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } }; st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main"; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[1].pName = "main"; if (!full) st[1].pSpecializationInfo = &si;
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1; VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; ba.blendEnable = blend; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
    VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; ds.dynamicStateCount = 2; ds.pDynamicStates = dy; VkGraphicsPipelineCreateInfo gp = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp; gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pColorBlendState = &bs; gp.pDynamicState = &ds; gp.layout = V.pl; gp.renderPass = rp;
    VkPipeline p = 0; return vkCreateGraphicsPipelines(V.dev, V.cache, 1, &gp, 0, &p) == VK_SUCCESS ? p : 0;
}
static void copyIn(VkBuffer b, size_t off, GImg& g, int x, int y, int w, int h, int d, int rowLen) { VkBufferImageCopy c = {}; c.bufferOffset = off; c.bufferRowLength = rowLen; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageOffset = { x, y, 0 }; c.imageExtent = { (u32)w, (u32)h, (u32)d }; vkCmdCopyBufferToImage(V.cb, b, g.img, L_GEN, 1, &c); }

static bool vkInit(HWND hwnd) {   // hwnd null: offscreen only
    HMODULE lib = LoadLibraryA("vulkan-1.dll"); if (!lib) return vkFail("vulkan-1.dll was not found. Update your graphics driver."); vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr) return vkFail("broken Vulkan loader"); vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "ggdice"; ai.apiVersion = VK_API_VERSION_1_1; const char* ie[] = { "VK_KHR_surface", "VK_KHR_win32_surface" }; VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ci.pApplicationInfo = &ai; ci.enabledExtensionCount = hwnd ? 2 : 0; ci.ppEnabledExtensionNames = ie; if (!vkCreateInstance || vkCreateInstance(&ci, 0, &V.inst) != VK_SUCCESS) return vkFail("vkCreateInstance failed");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(V.inst, #n); if (!n) return vkFail("missing " #n);
    VKF(X) if (hwnd) { VKW(X) }
#undef X
    if (hwnd) { VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = GetModuleHandleW(0); si.hwnd = hwnd; if (vkCreateWin32SurfaceKHR(V.inst, &si, 0, &V.surf) != VK_SUCCESS) return vkFail("could not create a surface"); }
    u32 np = 0; vkEnumeratePhysicalDevices(V.inst, &np, 0); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(V.inst, &np, pds.data()); int best = -1;
    for (auto pd : pds) { u32 nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, 0); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data()); for (u32 i = 0; i < nq; i++) { VkBool32 pr = 1; if (hwnd) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pr); if (!(qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !pr) continue; VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); int sc = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1; if (sc > best) { best = sc; V.pd = pd; V.qf = i; LOG("gpu: %s", pp.deviceName); } break; } }
    if (!V.pd) return vkFail("no usable graphics card"); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = V.qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; const char* de[] = { "VK_KHR_swapchain" }; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = hwnd ? 1 : 0; di.ppEnabledExtensionNames = de; if (vkCreateDevice(V.pd, &di, 0, &V.dev) != VK_SUCCESS) return vkFail("vkCreateDevice failed"); vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);
    if (hwnd) { u32 nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, 0); std::vector<VkSurfaceFormatKHR> f(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, f.data()); if (nf) V.fmt = f[0].format; for (auto& x : f) if (x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = x.format; break; } if (V.fmt == VK_FORMAT_UNDEFINED) V.fmt = VK_FORMAT_B8G8R8A8_UNORM; }
    V.rpAcc = passMake(VK_FORMAT_R32G32B32A32_SFLOAT, true); V.rpOut = passMake(VK_FORMAT_R8G8B8A8_UNORM, false); if (!V.rpAcc || !V.rpOut) return vkFail("render pass failed");
    VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 16; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; vkCreateSampler(V.dev, &sm, 0, &V.lin); sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; vkCreateSampler(V.dev, &sm, 0, &V.rep);
    VkDescriptorSetLayoutBinding lb[7] = {}; for (int i = 0; i < 7; i++) lb[i] = { (u32)i, i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 7; dl.pBindings = lb; vkCreateDescriptorSetLayout(V.dev, &dl, 0, &V.dsl);
    VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 6 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VkDescriptorPool pool; vkCreateDescriptorPool(V.dev, &dp, 0, &pool); VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = pool; da.descriptorSetCount = 1; da.pSetLayouts = &V.dsl; if (vkAllocateDescriptorSets(V.dev, &da, &V.ds) != VK_SUCCESS) return vkFail("descriptor set failed");
    VkPushConstantRange pc = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushC) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &V.dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; vkCreatePipelineLayout(V.dev, &li, 0, &V.pl);
    double tp = nowMs(); VkShaderModule vs = shader(SPV_VERT, sizeof SPV_VERT); std::vector<u8> was; if (!V.cacheFile.empty()) readFile(V.cacheFile, was); VkPipelineCacheCreateInfo pi = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO }; pi.initialDataSize = was.size(); pi.pInitialData = was.data(); if (vkCreatePipelineCache(V.dev, &pi, 0, &V.cache) != VK_SUCCESS) V.cache = 0;
    std::thread lt([&] { V.pLight = pipeMake(vs, shader(SPV_LIGHT, sizeof SPV_LIGHT), V.rpAcc, true); }); std::thread rt([&] { V.pRes = pipeMake(vs, shader(SPV_RESOLVE, sizeof SPV_RESOLVE), V.rpAcc, false); }); VkShaderModule vw = shader(SPV_VIEW, sizeof SPV_VIEW); V.pView = pipeMake(vs, vw, V.rpAcc, true, false); double tv = nowMs(); lt.join(); rt.join(); LOG("the simple view took %.0f ms, the light and the swift pass %.0f", tv - tp, nowMs() - tp); V.pPost = pipeMake(vs, shader(SPV_POST, sizeof SPV_POST), V.rpOut, false); if (!V.pView || !V.pLight || !V.pPost || !V.pRes) return vkFail("pipeline failed"); LOG("pipelines: %.0f ms, shaders %d KB", nowMs() - tp, (int)(sizeof SPV_VIEW + sizeof SPV_LIGHT) / 1024);
    std::thread([vs, vw, was] { double t = nowMs(); SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); V.late = pipeMake(vs, vw, V.rpAcc, true); LOG("the full shader took another %.0f ms", nowMs() - t); if (V.cache && !V.cacheFile.empty()) { size_t n = 0; vkGetPipelineCacheData(V.dev, V.cache, &n, 0); std::vector<u8> d(n); if (n && vkGetPipelineCacheData(V.dev, V.cache, &n, d.data()) == VK_SUCCESS && d != was) writeFile(V.cacheFile, d.data(), n); } V.lateDone = true; }).detach();
    VkCommandPoolCreateInfo cp = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cp.queueFamilyIndex = V.qf; vkCreateCommandPool(V.dev, &cp, 0, &V.cp); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = V.cp; ca.commandBufferCount = 1; vkAllocateCommandBuffers(V.dev, &ca, &V.cb); VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.acq);
    const VkFormat F16 = VK_FORMAT_R16G16B16A16_SFLOAT; if (!imgMake(V.lm, LMN, LMN, 1, VK_FORMAT_R32G32B32A32_SFLOAT, V.rpAcc) || !imgMake(V.lmS, LMN, LMN, 1, F16) || !imgMake(V.atlas, ATL, ATL, 1, VK_FORMAT_R8_UNORM) || !imgMake(V.noise, NOI, NOI, 1, VK_FORMAT_R8G8B8A8_UNORM, 0, NOI)) return false;
    if (!bufNeed(V.scene, sizeof(GScene), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) || !bufNeed(V.atl, ATL * ATL, VK_BUFFER_USAGE_TRANSFER_SRC_BIT) || !bufNeed(V.stg, NOI * NOI * NOI * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return false; memset(V.scene.map, 0, sizeof(GScene)); memset(V.atl.map, 0, ATL * ATL);
    // tiling value noise, three layers of detail, stretched to use the whole range
    { std::vector<float> f((size_t)NOI * NOI * NOI * 4); parallelFor(NOI, 2, [&](int a, int b) { for (int z = a; z < b; z++) for (int y = 0; y < NOI; y++) for (int x = 0; x < NOI; x++) for (int c = 0; c < 4; c++) { float s = 0, w = .6f; for (int o = 0; o < 3; o++, w *= .45f) { int n = 8 << o; float px = x * n / (float)NOI, py = y * n / (float)NOI, pz = z * n / (float)NOI; int iz = (int)pz; float fz = pz - iz; fz = fz * fz * (3 - 2 * fz); s += w * lerpf(tnoise(px, py, n, n, c * 971 + o * 77 + iz * 13 + 5), tnoise(px, py, n, n, c * 971 + o * 77 + (iz + 1) % n * 13 + 5), fz); } f[(((size_t)z * NOI + y) * NOI + x) * 4 + c] = s; } });
      u8* o = (u8*)V.stg.map; for (int c = 0; c < 4; c++) { float lo = 9, hi = -9; for (size_t i = c; i < f.size(); i += 4) { lo = std::min(lo, f[i]); hi = std::max(hi, f[i]); } for (size_t i = c; i < f.size(); i += 4) o[i] = (u8)(sat((f[i] - lo) / (hi - lo) * 1.24f - .12f) * 255 + .5f); } }
    cmdBegin(); wake(V.noise); wake(V.atlas); wake(V.lm); wake(V.lmS); copyIn(V.stg.buf, 0, V.noise, 0, 0, NOI, NOI, NOI, 0); sync(V.noise); vkEndCommandBuffer(V.cb); VkSubmitInfo su = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; su.commandBufferCount = 1; su.pCommandBuffers = &V.cb; vkQueueSubmit(V.q, 1, &su, 0); vkQueueWaitIdle(V.q); V.ok = true; return true;
}
static void drawPass(VkPipeline p, VkRenderPass rp, GImg& g, int w, int h, PushC pc) {
    VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rb.renderPass = rp; rb.framebuffer = g.fb; rb.renderArea.extent = { (u32)w, (u32)h }; vkCmdBeginRenderPass(V.cb, &rb, VK_SUBPASS_CONTENTS_INLINE); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sc = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetViewport(V.cb, 0, 1, &vp); vkCmdSetScissor(V.cb, 0, 1, &sc);
    vkCmdBindPipeline(V.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdBindDescriptorSets(V.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &V.ds, 0, 0); vkCmdPushConstants(V.cb, V.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc); vkCmdDraw(V.cb, 3, 1, 0, 0); vkCmdEndRenderPass(V.cb); sync(g);
}
// lightA / viewA: how much this frame counts against what was gathered so far (1 starts over, 0 skips the pass)
struct Job { int w = 0, h = 0, div = 1; float lightA = 0, viewA = 0; int lightSpp = 4, viewSpp = 2, chan = 0; float exposure = 1, bloom = 1; int uiK = 1; bool hideUi = false, present = true; int swift = 0; float swiftA = .1f; bool mask = false; };   // mask: leave out what lies under the solid parts of the interface   // swift: 0 everything gathered from scratch, 1 swift and standing still, 2 swift and something moves (swiftA: how much the new frame counts then)
static bool vkFrame(const GScene& sc, const u32* ui, int uw, int uh, const Job& j, std::vector<u32>* shot) {
    if (!V.ok) return false; const int w = j.w, h = j.h; const VkFormat F16 = VK_FORMAT_R16G16B16A16_SFLOAT; bool fresh = false;
    if (V.acc.w != w || V.acc.h != h) { int m = 1; while (m < 7 && (std::min(w, h) >> m) > 0) m++; if (!imgMake(V.acc, w, h, 1, VK_FORMAT_R32G32B32A32_SFLOAT, V.rpAcc) || !imgMake(V.hdr, w, h, m, F16) || !imgMake(V.out, w, h, 1, VK_FORMAT_R8G8B8A8_UNORM, V.rpOut) || !imgMake(V.res, w, h, 1, VK_FORMAT_R32G32B32A32_SFLOAT, V.rpAcc)) return false; fresh = true; V.histOk = V.moved = false; }
    if (V.ui.w != uw || V.ui.h != uh) if (!imgMake(V.ui, uw, uh, 1, VK_FORMAT_R8G8B8A8_UNORM)) return false;
    size_t un = (size_t)uw * uh * 4; if (!bufNeed(V.stg, un, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return false; memcpy(V.stg.map, ui, un); if (shot && !bufNeed(V.back, (size_t)w * h * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT)) return false; memcpy(V.scene.map, &sc, sizeof sc); memcpy(((GScene*)V.scene.map)->pcam, V.pcam, sizeof V.pcam); memcpy(V.pcam, sc.cam, sizeof V.pcam); memcpy(((GScene*)V.scene.map)->pdie, V.pdie, sizeof V.pdie); for (int i = 0; i < 12; i++) memcpy(V.pdie[i], &sc.dice[i], sizeof V.pdie[i]);   /* a GDie begins with its three axes and its place */
    if (V.descDirty) { VkDescriptorBufferInfo bi = { V.scene.buf, 0, VK_WHOLE_SIZE }; VkDescriptorImageInfo ii[7] = { {}, { V.lin, V.atlas.view, L_GEN }, { V.rep, V.noise.view, L_GEN }, { V.lin, V.lmS.view, L_GEN }, { V.lin, V.hdr.view, L_GEN }, { V.lin, V.ui.view, L_GEN }, { V.lin, V.acc.view, L_GEN } }; VkWriteDescriptorSet wr[7] = {}; for (int i = 0; i < 7; i++) { wr[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wr[i].dstSet = V.ds; wr[i].dstBinding = i; wr[i].descriptorCount = 1; wr[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wr[i].pBufferInfo = i ? 0 : &bi; wr[i].pImageInfo = i ? ii + i : 0; } vkUpdateDescriptorSets(V.dev, 7, wr, 0, 0); V.descDirty = false; }
    u32 idx = 0; bool win = false; if (V.surf && j.present) { if (V.imgs.empty() || (int)V.ext.width != w || (int)V.ext.height != h) swapMake(); if (V.imgs.empty()) return false; VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, ~0ull, V.acq, 0, &idx); if (r == VK_ERROR_OUT_OF_DATE_KHR) { swapMake(); return false; } if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false; win = true; }
    cmdBegin(); wake(V.acc); wake(V.hdr); wake(V.out); wake(V.ui); wake(V.res); copyIn(V.stg.buf, 0, V.ui, 0, 0, uw, uh, 1, 0); sync(V.ui);
    if (!V.dirtyCells.empty()) { for (int c : V.dirtyCells) { int x = c % 16 * CELL, y = c / 16 * CELL; copyIn(V.atl.buf, (size_t)y * ATL + x, V.atlas, x, y, CELL, CELL, 1, ATL); } sync(V.atlas); V.dirtyCells.clear(); }
    if (j.lightA > 0) { PushC p = { { LMN, LMN, j.lightA, 0 }, { (int)V.seed++, j.lightSpp, 0, 0 } }; drawPass(V.pLight, V.rpAcc, V.lm, LMN, LMN, p); blit(V.lm, 0, LMN, LMN, V.lmS, 0, LMN, LMN, VK_FILTER_NEAREST); sync(V.lmS); }
    const bool mv = j.swift == 2 && !fresh;   // swift, in motion: this frame alone, then laid over the last picture
    if (j.swift == 1 && V.moved && !fresh) { blit(V.hdr, 0, w, h, V.acc, 0, w, h, VK_FILTER_NEAREST); sync(V.acc); }   /* standing still again: gathering goes on from what is on screen, not from nothing */
    if (j.viewA > 0 || fresh || mv) { int vw = std::max(1, w / j.div), vh = std::max(1, h / j.div); PushC p = { { (float)vw, (float)vh, fresh || mv ? 1.f : j.viewA, j.mask ? 1.f : 0.f }, { (int)V.seed++, j.viewSpp, mv ? 2 : 0, j.chan } }; drawPass(V.pView, V.rpAcc, V.acc, vw, vh, p);
        if (mv) { PushC r = { { (float)w, (float)h, j.swiftA, V.histOk ? 1.f : 0.f }, { vw, vh, 0, 0 } }; drawPass(V.pRes, V.rpAcc, V.res, w, h, r); blit(V.res, 0, w, h, V.hdr, 0, w, h, VK_FILTER_NEAREST); } else blit(V.acc, 0, vw, vh, V.hdr, 0, w, h, VK_FILTER_NEAREST);
        sync(V.hdr); V.histOk = j.swift != 0; V.moved = mv; int a = w, b = h; for (int m = 1; m < V.hdr.mips; m++) { int c = std::max(1, a / 2), d = std::max(1, b / 2); blit(V.hdr, m - 1, a, b, V.hdr, m, c, d, VK_FILTER_LINEAR); sync(V.hdr); a = c; b = d; } }
    PushC p = { { (float)w, (float)h, j.exposure, j.bloom }, { j.uiK, j.hideUi, 0, 0 } }; drawPass(V.pPost, V.rpOut, V.out, w, h, p);
    if (win) { const auto TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier(V.imgs[idx], 0, 1, L_UN, TD); VkImageBlit b = {}; b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; b.srcOffsets[1] = { w, h, 1 }; b.dstOffsets[1] = { (int)V.ext.width, (int)V.ext.height, 1 }; vkCmdBlitImage(V.cb, V.out.img, L_GEN, V.imgs[idx], TD, 1, &b, VK_FILTER_NEAREST); barrier(V.imgs[idx], 0, 1, TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); }
    if (shot) { VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyImageToBuffer(V.cb, V.out.img, L_GEN, V.back.buf, 1, &c); }
    vkEndCommandBuffer(V.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; VkPipelineStageFlags ws = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT; if (win) { si.waitSemaphoreCount = 1; si.pWaitSemaphores = &V.acq; si.pWaitDstStageMask = &ws; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx]; }
    double t0 = nowMs(); if (vkQueueSubmit(V.q, 1, &si, 0) != VK_SUCCESS) return vkFail("the graphics device was lost"); if (vkQueueWaitIdle(V.q) != VK_SUCCESS) return vkFail("the graphics device was lost"); V.gpuMs = (float)(nowMs() - t0);
    if (win) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx; VkResult r = vkQueuePresentKHR(V.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) V.imgs.clear(); }
    if (shot) { shot->resize((size_t)w * h); memcpy(shot->data(), V.back.map, (size_t)w * h * 4); } return true;
}
