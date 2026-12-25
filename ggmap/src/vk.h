// vk.h - the Vulkan side: textured brushes, lines, the grid and the interface picture, drawn into an offscreen target that is copied to
// the window, so the self test can run without a window
#pragma once
#include "base.h"
#define VK_NO_PROTOTYPES
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"

static const u32 S_WV[] =
#include "spv/world.vert.inc"
;
static const u32 S_WF[] =
#include "spv/world.frag.inc"
;
static const u32 S_LV[] =
#include "spv/line.vert.inc"
;
static const u32 S_LF[] =
#include "spv/line.frag.inc"
;
static const u32 S_UV[] =
#include "spv/ui.vert.inc"
;
static const u32 S_UF[] =
#include "spv/ui.frag.inc"
;
static const u32 S_SV[] =
#include "spv/sky.vert.inc"
;
static const u32 S_SB[] =
#include "spv/skyback.vert.inc"
;
static const u32 S_SF[] =
#include "spv/sky.frag.inc"
;

#define VKF(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) X(vkCreateDevice) X(vkGetDeviceQueue) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCreateShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
    X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkBindImageMemory) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) \
    X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage) X(vkCmdBindVertexBuffers) \
    X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCreateSemaphore) \
    X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkDeviceWaitIdle)
#define VKW(X) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkCreateWin32SurfaceKHR)
#define X(n) static PFN_##n n;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr; static PFN_vkCreateInstance vkCreateInstance;
VKF(X) VKW(X)
#undef X

struct WVert { float p[3], n[3], uv[2]; u32 tint; }; struct LVert { float p[3]; u32 c; };
struct PushC { float m[16]; float cam[4]; float p[4]; };
struct Batch { int mat; u32 first, count; bool clear_; int sky = -1; };   // sky: which one shows through these faces
struct PushSky { float m[16], cam[4], a[4], b[4], c[4]; };   // 128 bytes, what every card has to allow
struct SkyDraw { float kind, a[4], b[4], c[4]; int src, dst, pic; }; struct SkyPass { std::vector<SkyDraw> d; };   // the layers of a sky at one moment, from back to front
struct GImg { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; int w = 0, h = 0, mips = 1; };
struct GBuf { VkBuffer buf = 0; VkDeviceMemory mem = 0; void* map = 0; size_t size = 0; };
struct GTex { GImg img; VkDescriptorSet ds = 0; bool nearest = false; };
struct Vk {
    VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkSwapchainKHR sc = 0; VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = {}; std::vector<VkImage> imgs; std::vector<VkSemaphore> done; VkSemaphore acq = 0;
    VkRenderPass rp = 0; VkFramebuffer fb = 0; VkPipelineLayout pl = 0; VkPipeline world = 0, glass = 0, grid = 0, line = 0, lineBack = 0, uip = 0; VkDescriptorSetLayout dsl = 0; std::vector<VkDescriptorPool> pools; int poolLeft = 0; VkSampler sNear = 0, sTexNear = 0, sLin = 0, sClamp = 0; std::vector<GTex> sky; std::vector<int> skyFree; std::map<int, VkPipeline> skyPipe; VkCommandPool cp = 0; VkCommandBuffer cb = 0;
    GImg target, color, depth; GTex ui; std::vector<GTex> tex; GBuf stg, back, vb, lb; bool ok = false;
} V;
static std::string g_vkErr;
static bool vkFail(const char* m) { g_vkErr = m; LOG("vulkan: %s", m); return false; }
static const VkSampleCountFlagBits MSAA = VK_SAMPLE_COUNT_4_BIT;

static u32 memType(u32 bits, VkMemoryPropertyFlags want) { VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(V.pd, &mp); for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return ~0u; }
static void imgFree(GImg& g) { if (g.view) vkDestroyImageView(V.dev, g.view, 0); if (g.img) vkDestroyImage(V.dev, g.img, 0); if (g.mem) vkFreeMemory(V.dev, g.mem, 0); g = GImg(); }
static bool imgMake(GImg& g, int w, int h, bool mip, VkImageUsageFlags use, VkFormat fmt = VK_FORMAT_R8G8B8A8_UNORM, VkSampleCountFlagBits ms = VK_SAMPLE_COUNT_1_BIT) {
    imgFree(g); g.w = w; g.h = h; if (mip) while ((std::max(w, h) >> g.mips) > 0) g.mips++; VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = fmt; ii.extent = { (u32)w, (u32)h, 1 }; ii.mipLevels = g.mips; ii.arrayLayers = 1; ii.samples = ms; ii.usage = use; if (vkCreateImage(V.dev, &ii, 0, &g.img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, g.img, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &g.mem) != VK_SUCCESS) return false; vkBindImageMemory(V.dev, g.img, g.mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = g.img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = fmt; vi.subresourceRange = { (VkImageAspectFlags)(fmt == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, (u32)g.mips, 0, 1 }; return vkCreateImageView(V.dev, &vi, 0, &g.view) == VK_SUCCESS;
}
static bool bufNeed(GBuf& b, size_t n, VkBufferUsageFlags use) {
    if (b.size >= n) return true; n = n * 3 / 2 + 4096; if (b.buf) vkDestroyBuffer(V.dev, b.buf, 0); if (b.mem) vkFreeMemory(V.dev, b.mem, 0); b = GBuf(); VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = n; bi.usage = use; if (vkCreateBuffer(V.dev, &bi, 0, &b.buf) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, b.buf, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &b.mem) != VK_SUCCESS) return false;
    vkBindBufferMemory(V.dev, b.buf, b.mem, 0); if (vkMapMemory(V.dev, b.mem, 0, n, 0, &b.map) != VK_SUCCESS) return false; b.size = n; return true;
}
static void barrier(VkImage img, u32 mip, u32 nmip, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, mip, nmip, 0, 1 }; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT; vkCmdPipelineBarrier(V.cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, 0, 0, 0, 1, &b);
}
static void cmdBegin() { VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(V.cb, &bi); }
static void cmdEnd() { vkEndCommandBuffer(V.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; vkQueueSubmit(V.q, 1, &si, 0); vkQueueWaitIdle(V.q); }
static bool setFor(GTex& t, VkSampler s) {
    if (!t.ds) { if (!V.poolLeft) { VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 512 }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 512; dp.poolSizeCount = 1; dp.pPoolSizes = &ps; VkDescriptorPool p; if (vkCreateDescriptorPool(V.dev, &dp, 0, &p) != VK_SUCCESS) return false; V.pools.push_back(p); V.poolLeft = 512; } VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = V.pools.back(); da.descriptorSetCount = 1; da.pSetLayouts = &V.dsl; if (vkAllocateDescriptorSets(V.dev, &da, &t.ds) != VK_SUCCESS) return false; V.poolLeft--; }
    VkDescriptorImageInfo ii = { s, t.img.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = t.ds; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0); return true;
}
static bool uploadTo(GTex& t, int w, int h, const u32* px, VkSampler sampler) {
    if (!V.ok) return false; size_t n = (size_t)w * h * 4; const auto SR = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; if (!bufNeed(V.stg, n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of memory");
    if (t.img.w != w || t.img.h != h) if (!imgMake(t.img, w, h, true, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of video memory"); memcpy(V.stg.map, px, n); GImg& g = t.img; cmdBegin(); barrier(g.img, 0, g.mips, VK_IMAGE_LAYOUT_UNDEFINED, TD); VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyBufferToImage(V.cb, V.stg.buf, g.img, TD, 1, &c);
    for (int m = 1; m < g.mips; m++) { barrier(g.img, m - 1, 1, TD, TS); VkImageBlit b = {}; b.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m - 1, 0, 1 }; b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m, 0, 1 }; b.srcOffsets[1] = { std::max(1, w >> (m - 1)), std::max(1, h >> (m - 1)), 1 }; b.dstOffsets[1] = { std::max(1, w >> m), std::max(1, h >> m), 1 }; vkCmdBlitImage(V.cb, g.img, TS, g.img, TD, 1, &b, VK_FILTER_LINEAR); } if (g.mips > 1) barrier(g.img, 0, g.mips - 1, TS, SR); barrier(g.img, g.mips - 1, 1, TD, SR); cmdEnd(); return setFor(t, sampler);
}
static bool uploadTex(int slot, int w, int h, const u32* px, bool nearest) { if (!V.ok) return false; if ((int)V.tex.size() <= slot) V.tex.resize(slot + 1); V.tex[slot].nearest = nearest; return uploadTo(V.tex[slot], w, h, px, nearest ? V.sTexNear : V.sLin); }
static void swapMake() {
    vkDeviceWaitIdle(V.dev); VkSurfaceCapabilitiesKHR cap; V.imgs.clear(); if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &cap) != VK_SUCCESS) return; V.ext = cap.currentExtent; if (!V.ext.width || !V.ext.height) return;
    u32 n = cap.minImageCount + 1; if (cap.maxImageCount) n = std::min(n, cap.maxImageCount); VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = V.ext; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = cap.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = 1; ci.oldSwapchain = V.sc;
    VkSwapchainKHR sc = 0; if (vkCreateSwapchainKHR(V.dev, &ci, 0, &sc) != VK_SUCCESS) return; if (V.sc) vkDestroySwapchainKHR(V.dev, V.sc, 0); V.sc = sc; vkGetSwapchainImagesKHR(V.dev, sc, &n, 0); V.imgs.resize(n); vkGetSwapchainImagesKHR(V.dev, sc, &n, V.imgs.data()); while (V.done.size() < n) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VkSemaphore s; vkCreateSemaphore(V.dev, &si, 0, &s); V.done.push_back(s); }
}
static VkPipeline makePipe(const u32* v, size_t vn, const u32* f, size_t fn, int kind, int src = -1, int dst = -1) {   // 0 world, 1 see-through, 2 grid, 3 line, 4 hidden line, 5 interface, 6 sky layer on faces, 7 sky layer behind everything
    VkShaderModule vs, fs; VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = vn; mi.pCode = v; vkCreateShaderModule(V.dev, &mi, 0, &vs); mi.codeSize = fn; mi.pCode = f; vkCreateShaderModule(V.dev, &mi, 0, &fs);
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } }; st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[0].pName = st[1].pName = "main"; bool ln = kind == 3 || kind == 4;
    VkVertexInputBindingDescription bd = { 0, ln ? (u32)sizeof(LVert) : (u32)sizeof(WVert), VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription wa[4] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32_SFLOAT, 24 }, { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, 32 } }, la[2] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_UNORM, 12 } };
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (kind != 5 && kind != 7) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = ln ? 2 : 4; vi.pVertexAttributeDescriptions = ln ? la : wa; }
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = ln ? VK_PRIMITIVE_TOPOLOGY_LINE_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; rs.cullMode = kind <= 1 || kind == 6 ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = MSAA;
    VkPipelineDepthStencilStateCreateInfo dd = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dd.depthTestEnable = kind != 5; dd.depthWriteEnable = kind == 0 || (kind == 6 && src == 1 && dst == 0); dd.depthCompareOp = kind == 4 ? VK_COMPARE_OP_LESS : VK_COMPARE_OP_GREATER_OR_EQUAL;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; ba.blendEnable = kind != 0; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; if (kind >= 6) { ba.srcColorBlendFactor = (VkBlendFactor)src; ba.dstColorBlendFactor = (VkBlendFactor)dst; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; } VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
    VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; ds.dynamicStateCount = 2; ds.pDynamicStates = dy;
    VkGraphicsPipelineCreateInfo gp = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp; gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pDepthStencilState = &dd; gp.pColorBlendState = &bs; gp.pDynamicState = &ds; gp.layout = V.pl; gp.renderPass = V.rp; VkPipeline p = 0; if (vkCreateGraphicsPipelines(V.dev, 0, 1, &gp, 0, &p) != VK_SUCCESS) return 0; return p;
}
static bool vkInit(HWND hwnd) {   // hwnd null: offscreen only
    HMODULE lib = LoadLibraryA("vulkan-1.dll"); if (!lib) return vkFail("vulkan-1.dll was not found. Update your graphics driver."); vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr) return vkFail("broken Vulkan loader"); vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "ggmap"; ai.apiVersion = VK_API_VERSION_1_0; const char* ie[] = { "VK_KHR_surface", "VK_KHR_win32_surface" }; VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ci.pApplicationInfo = &ai; ci.enabledExtensionCount = hwnd ? 2 : 0; ci.ppEnabledExtensionNames = ie; if (!vkCreateInstance || vkCreateInstance(&ci, 0, &V.inst) != VK_SUCCESS) return vkFail("vkCreateInstance failed");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(V.inst, #n); if (!n) return vkFail("missing " #n);
    VKF(X) if (hwnd) { VKW(X) }
#undef X
    if (hwnd) { VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = GetModuleHandleW(0); si.hwnd = hwnd; if (vkCreateWin32SurfaceKHR(V.inst, &si, 0, &V.surf) != VK_SUCCESS) return vkFail("could not create a surface"); }
    u32 np = 0; vkEnumeratePhysicalDevices(V.inst, &np, 0); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(V.inst, &np, pds.data()); int best = -1;
    for (auto pd : pds) { u32 nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, 0); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data()); for (u32 i = 0; i < nq; i++) { VkBool32 pr = 1; if (hwnd) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pr); if (!(qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !pr) continue; VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); int sc = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1; if (sc > best) { best = sc; V.pd = pd; V.qf = i; LOG("gpu: %s", pp.deviceName); } break; } }
    if (!V.pd) return vkFail("no usable graphics card"); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = V.qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; const char* de[] = { "VK_KHR_swapchain" }; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = hwnd ? 1 : 0; di.ppEnabledExtensionNames = de; VkPhysicalDeviceFeatures have, want = {}; vkGetPhysicalDeviceFeatures(V.pd, &have); want.samplerAnisotropy = have.samplerAnisotropy; di.pEnabledFeatures = &want; if (vkCreateDevice(V.pd, &di, 0, &V.dev) != VK_SUCCESS) return vkFail("vkCreateDevice failed"); vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);
    if (hwnd) { u32 nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, 0); std::vector<VkSurfaceFormatKHR> f(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, f.data()); if (nf) V.fmt = f[0].format; for (auto& x : f) if (x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = x.format; break; } if (V.fmt == VK_FORMAT_UNDEFINED) V.fmt = VK_FORMAT_B8G8R8A8_UNORM; }
    VkAttachmentDescription ad[3] = {}; for (int i = 0; i < 3; i++) { ad[i].format = i == 1 ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM; ad[i].samples = i == 2 ? VK_SAMPLE_COUNT_1_BIT : MSAA; ad[i].loadOp = i == 2 ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : VK_ATTACHMENT_LOAD_OP_CLEAR; ad[i].storeOp = i == 2 ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE; ad[i].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad[i].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad[i].finalLayout = i == 1 ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; }
    VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL }, dr = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL }, rr = { 2, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL }; VkSubpassDescription sd = {}; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar; sd.pDepthStencilAttachment = &dr; sd.pResolveAttachments = &rr; VkRenderPassCreateInfo rp = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rp.attachmentCount = 3; rp.pAttachments = ad; rp.subpassCount = 1; rp.pSubpasses = &sd; if (vkCreateRenderPass(V.dev, &rp, 0, &V.rp) != VK_SUCCESS) return vkFail("render pass failed");
    VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; vkCreateSampler(V.dev, &sm, 0, &V.sNear); sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; sm.maxLod = 16; sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; vkCreateSampler(V.dev, &sm, 0, &V.sTexNear); sm.magFilter = VK_FILTER_LINEAR; sm.anisotropyEnable = have.samplerAnisotropy; sm.maxAnisotropy = 8; vkCreateSampler(V.dev, &sm, 0, &V.sLin); sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; vkCreateSampler(V.dev, &sm, 0, &V.sClamp);
    VkDescriptorSetLayoutBinding lb = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 1; dl.pBindings = &lb; vkCreateDescriptorSetLayout(V.dev, &dl, 0, &V.dsl);
    VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushSky) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &V.dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; vkCreatePipelineLayout(V.dev, &li, 0, &V.pl);
    V.world = makePipe(S_WV, sizeof S_WV, S_WF, sizeof S_WF, 0); V.glass = makePipe(S_WV, sizeof S_WV, S_WF, sizeof S_WF, 1); V.grid = makePipe(S_WV, sizeof S_WV, S_WF, sizeof S_WF, 2); V.line = makePipe(S_LV, sizeof S_LV, S_LF, sizeof S_LF, 3); V.lineBack = makePipe(S_LV, sizeof S_LV, S_LF, sizeof S_LF, 4); V.uip = makePipe(S_UV, sizeof S_UV, S_UF, sizeof S_UF, 5); if (!V.world || !V.glass || !V.grid || !V.line || !V.lineBack || !V.uip) return vkFail("pipeline failed");
    VkCommandPoolCreateInfo cp = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cp.queueFamilyIndex = V.qf; vkCreateCommandPool(V.dev, &cp, 0, &V.cp); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = V.cp; ca.commandBufferCount = 1; vkAllocateCommandBuffers(V.dev, &ca, &V.cb); VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.acq); V.ok = true; return true;
}

struct FrameIn { const u32* ui; int uw, uh, w, h; int vx, vy, vw, vh; const std::vector<WVert>* wv; const std::vector<Batch>* batches; const std::vector<LVert>* lv; bool newVerts; PushC pc; int gridFirst; bool gridOn, lit, faceGrid; float gridFar; bool flatGrid; float bg[3]; bool drawOn; float drawHalf[2], drawFade; const std::vector<SkyPass>* sky; int skyBack; };   // the six vertices after the floor grid are the drawing grid, they change every frame
static VkPipeline skyPipe(bool back, int src, int dst) { VkPipeline& p = V.skyPipe[back * 256 + src * 16 + dst]; if (!p) p = back ? makePipe(S_SB, sizeof S_SB, S_SF, sizeof S_SF, 7, src, dst) : makePipe(S_SV, sizeof S_SV, S_SF, sizeof S_SF, 6, src, dst); return p; }   // factor 1 over 0 comes first and is the one that writes depth
static void drawSkies(const FrameIn& f) {
    const VkShaderStageFlags SS = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; const auto GP = VK_PIPELINE_BIND_POINT_GRAPHICS; PushSky pc = {}; memcpy(pc.m, f.pc.m, sizeof pc.m); memcpy(pc.cam, f.pc.cam, sizeof pc.cam);
    auto layer = [&](const SkyDraw& d, bool back, u32 first, u32 count) { VkPipeline p = skyPipe(back, d.src, d.dst); if (!p) return; const VkDescriptorSet ds = d.pic >= 0 && d.pic < (int)V.sky.size() && V.sky[d.pic].ds ? V.sky[d.pic].ds : V.ui.ds; pc.cam[3] = d.kind; memcpy(pc.a, d.a, 16); memcpy(pc.b, d.b, 16); memcpy(pc.c, d.c, 16); vkCmdBindPipeline(V.cb, GP, p); vkCmdBindDescriptorSets(V.cb, GP, V.pl, 0, 1, &ds, 0, 0); vkCmdPushConstants(V.cb, V.pl, SS, 0, sizeof pc, &pc); vkCmdDraw(V.cb, count, 1, first, 0); };
    SkyDraw black = {}, tint = {}; black.src = 1; black.pic = tint.pic = -1; tint.kind = 1; tint.src = 6; tint.dst = 7;
    for (auto& b : *f.batches) if (b.sky >= 0 && b.sky < (int)f.sky->size() && b.count) { layer(black, false, b.first, b.count); for (auto& d : (*f.sky)[b.sky].d) layer(d, false, b.first, b.count); layer(tint, false, b.first, b.count); }
    if (f.skyBack >= 0 && f.skyBack < (int)f.sky->size()) { layer(black, true, 0, 36); for (auto& d : (*f.sky)[f.skyBack].d) layer(d, true, 0, 36); }
}
static bool vkFrame(const FrameIn& f, std::vector<u32>* shot) {
    if (!V.ok) return false; const auto UN = VK_IMAGE_LAYOUT_UNDEFINED, SR = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; int w = f.w, h = f.h;
    if (V.ui.img.w != f.uw || V.ui.img.h != f.uh) if (!imgMake(V.ui.img, f.uw, f.uh, false, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT) || !setFor(V.ui, V.sNear)) return vkFail("out of video memory");
    if (V.target.w != w || V.target.h != h) { if (!imgMake(V.target, w, h, false, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT) || !imgMake(V.color, w, h, false, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_FORMAT_R8G8B8A8_UNORM, MSAA) || !imgMake(V.depth, w, h, false, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_FORMAT_D32_SFLOAT, MSAA)) return vkFail("out of video memory"); if (V.fb) vkDestroyFramebuffer(V.dev, V.fb, 0); VkImageView av[3] = { V.color.view, V.depth.view, V.target.view }; VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fi.renderPass = V.rp; fi.attachmentCount = 3; fi.pAttachments = av; fi.width = w; fi.height = h; fi.layers = 1; vkCreateFramebuffer(V.dev, &fi, 0, &V.fb); }
    size_t un = (size_t)f.uw * f.uh * 4, wn = f.wv->size() * sizeof(WVert), ln = f.lv->size() * sizeof(LVert); if (!bufNeed(V.stg, un, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of memory"); memcpy(V.stg.map, f.ui, un); bool grown = V.vb.size < std::max<size_t>(wn, 64); if (!bufNeed(V.vb, std::max<size_t>(wn, 64), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) || !bufNeed(V.lb, std::max<size_t>(ln, 64), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)) return vkFail("out of memory"); if (wn && (f.newVerts || grown)) memcpy(V.vb.map, f.wv->data(), wn); else if (f.drawOn) memcpy((WVert*)V.vb.map + f.gridFirst + 6, f.wv->data() + f.gridFirst + 6, 6 * sizeof(WVert)); if (ln) memcpy(V.lb.map, f.lv->data(), ln); if (shot && !bufNeed(V.back, (size_t)w * h * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT)) return false;
    u32 idx = 0; bool win = false; if (V.surf) { if (V.imgs.empty() || (int)V.ext.width != w || (int)V.ext.height != h) swapMake(); if (V.imgs.empty()) return false; VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, ~0ull, V.acq, 0, &idx); if (r == VK_ERROR_OUT_OF_DATE_KHR) { swapMake(); return false; } if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false; win = true; }
    cmdBegin(); barrier(V.ui.img.img, 0, 1, UN, TD); VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (u32)f.uw, (u32)f.uh, 1 }; vkCmdCopyBufferToImage(V.cb, V.stg.buf, V.ui.img.img, TD, 1, &c); barrier(V.ui.img.img, 0, 1, TD, SR);
    VkClearValue cv[3] = {}; cv[0].color = { { f.bg[0], f.bg[1], f.bg[2], 1 } }; cv[1].depthStencil = { 0, 0 }; VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rb.renderPass = V.rp; rb.framebuffer = V.fb; rb.renderArea.extent = { (u32)w, (u32)h }; rb.clearValueCount = 3; rb.pClearValues = cv; vkCmdBeginRenderPass(V.cb, &rb, VK_SUBPASS_CONTENTS_INLINE); const VkShaderStageFlags SS = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; const auto GP = VK_PIPELINE_BIND_POINT_GRAPHICS; VkDeviceSize zero = 0;
    if (f.vw > 0 && f.vh > 0) {
        VkViewport vp = { (float)f.vx, (float)f.vy, (float)f.vw, (float)f.vh, 0, 1 }; VkRect2D sc = { { f.vx, f.vy }, { (u32)f.vw, (u32)f.vh } }; vkCmdSetViewport(V.cb, 0, 1, &vp); vkCmdSetScissor(V.cb, 0, 1, &sc); PushC pc = f.pc; auto push = [&](float a, float b, float g, float d) { pc.p[0] = a; pc.p[1] = b; pc.p[2] = g; pc.p[3] = d; vkCmdPushConstants(V.cb, V.pl, SS, 0, sizeof pc, &pc); };
        vkCmdBindVertexBuffers(V.cb, 0, 1, &V.vb.buf, &zero); auto draw = [&](bool glass) { for (auto& b : *f.batches) if (b.clear_ == glass && b.sky < 0 && b.count && b.mat < (int)V.tex.size() && V.tex[b.mat].ds) { vkCmdBindDescriptorSets(V.cb, GP, V.pl, 0, 1, &V.tex[b.mat].ds, 0, 0); vkCmdDraw(V.cb, b.count, 1, b.first, 0); } };
        vkCmdBindPipeline(V.cb, GP, V.world); push(0, f.faceGrid, f.lit, 1); draw(false); if (f.sky && !f.sky->empty()) drawSkies(f); if (f.gridOn) { vkCmdBindPipeline(V.cb, GP, V.grid); vkCmdBindDescriptorSets(V.cb, GP, V.pl, 0, 1, &V.ui.ds, 0, 0); push(1, f.gridFar, f.flatGrid, f.drawOn ? .4f : 1.f); vkCmdDraw(V.cb, 6, 1, f.gridFirst, 0); } if (f.drawOn) { vkCmdBindPipeline(V.cb, GP, V.grid); vkCmdBindDescriptorSets(V.cb, GP, V.pl, 0, 1, &V.ui.ds, 0, 0); push(2, f.drawHalf[0], f.drawHalf[1], f.drawFade); vkCmdDraw(V.cb, 6, 1, f.gridFirst + 6, 0); } vkCmdBindPipeline(V.cb, GP, V.glass); push(0, f.faceGrid, f.lit, .5f); draw(true);
        if (ln) { vkCmdBindVertexBuffers(V.cb, 0, 1, &V.lb.buf, &zero); vkCmdBindPipeline(V.cb, GP, V.lineBack); push(.0008f, 0, 0, .28f); vkCmdDraw(V.cb, (u32)f.lv->size(), 1, 0, 0); vkCmdBindPipeline(V.cb, GP, V.line); push(.0008f, 0, 0, 1); vkCmdDraw(V.cb, (u32)f.lv->size(), 1, 0, 0); }
    }
    { VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sc = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetViewport(V.cb, 0, 1, &vp); vkCmdSetScissor(V.cb, 0, 1, &sc); vkCmdBindPipeline(V.cb, GP, V.uip); vkCmdBindDescriptorSets(V.cb, GP, V.pl, 0, 1, &V.ui.ds, 0, 0); vkCmdDraw(V.cb, 3, 1, 0, 0); }
    vkCmdEndRenderPass(V.cb); barrier(V.target.img, 0, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, TS);
    if (win) { barrier(V.imgs[idx], 0, 1, UN, TD); VkImageBlit b = {}; b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; b.srcOffsets[1] = { w, h, 1 }; b.dstOffsets[1] = { (int)V.ext.width, (int)V.ext.height, 1 }; vkCmdBlitImage(V.cb, V.target.img, TS, V.imgs[idx], TD, 1, &b, VK_FILTER_NEAREST); barrier(V.imgs[idx], 0, 1, TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); } if (shot) { c.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyImageToBuffer(V.cb, V.target.img, TS, V.back.buf, 1, &c); }
    vkEndCommandBuffer(V.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; VkPipelineStageFlags ws = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT; if (win) { si.waitSemaphoreCount = 1; si.pWaitSemaphores = &V.acq; si.pWaitDstStageMask = &ws; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx]; } if (vkQueueSubmit(V.q, 1, &si, 0) != VK_SUCCESS) return vkFail("the graphics device was lost");
    if (win) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx; VkResult r = vkQueuePresentKHR(V.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) V.imgs.clear(); } vkQueueWaitIdle(V.q); if (shot) { shot->resize((size_t)w * h); memcpy(shot->data(), V.back.map, (size_t)w * h * 4); } return true;
}
