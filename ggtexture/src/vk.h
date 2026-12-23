// vk.h - the Vulkan side: 24 mipmapped texture images (8 textures, 3 maps each), a UI image and one fullscreen pass.
// Everything is drawn into an offscreen image which is then copied to the window, so the self test can run without one.
#pragma once
#include "base.h"
#define VK_NO_PROTOTYPES
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"

static const u32 SPV_VERT[] =
#include "spv/full.vert.inc"
;
static const u32 SPV_FRAG[] =
#include "spv/view.frag.inc"
;

#define VKF(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) X(vkCreateDevice) X(vkGetDeviceQueue) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCreateShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
    X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkBindImageMemory) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) \
    X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage) \
    X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCreateSemaphore) \
    X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkDeviceWaitIdle)
#define VKW(X) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkCreateWin32SurfaceKHR)
#define X(n) static PFN_##n n;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr; static PFN_vkCreateInstance vkCreateInstance;
VKF(X) VKW(X)
#undef X

struct PushC { float vp[4]; float pan[2]; float zoom, ang; float size[2]; int mode, map; int slot, flags, count, uik; float cam[4]; float pitch, fov; };
struct GImg { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; int w = 0, h = 0, mips = 1; };
struct GBuf { VkBuffer buf = 0; VkDeviceMemory mem = 0; void* map = 0; size_t size = 0; };
struct Vk {
    VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkSwapchainKHR sc = 0; VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = {}; std::vector<VkImage> imgs; std::vector<VkSemaphore> done; VkSemaphore acq = 0;
    VkRenderPass rp = 0; VkFramebuffer fb = 0; VkPipelineLayout pl = 0; VkPipeline pipe = 0; VkDescriptorSetLayout dsl = 0; VkDescriptorSet ds = 0; VkSampler near_ = 0, rep = 0; VkCommandPool cp = 0; VkCommandBuffer cb = 0; GImg ui, target, tex[24]; GBuf stg, back; bool ok = false, descDirty = true;
} V;
static std::string g_vkErr;
static bool vkFail(const char* m) { g_vkErr = m; LOG("vulkan: %s", m); return false; }

static u32 memType(u32 bits, VkMemoryPropertyFlags want) { VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(V.pd, &mp); for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i; return ~0u; }
static void imgFree(GImg& g) { if (g.view) vkDestroyImageView(V.dev, g.view, 0); if (g.img) vkDestroyImage(V.dev, g.img, 0); if (g.mem) vkFreeMemory(V.dev, g.mem, 0); g = GImg(); }
static bool imgMake(GImg& g, int w, int h, bool mip, VkImageUsageFlags use) {
    imgFree(g); g.w = w; g.h = h; g.mips = 1; if (mip) while ((std::max(w, h) >> g.mips) > 0) g.mips++;
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = { (u32)w, (u32)h, 1 }; ii.mipLevels = g.mips; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.usage = use; if (vkCreateImage(V.dev, &ii, 0, &g.img) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, g.img, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &g.mem) != VK_SUCCESS) return false; vkBindImageMemory(V.dev, g.img, g.mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = g.img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = ii.format; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)g.mips, 0, 1 }; V.descDirty = true; return vkCreateImageView(V.dev, &vi, 0, &g.view) == VK_SUCCESS;
}
static bool bufNeed(GBuf& b, size_t n, VkBufferUsageFlags use) {
    if (b.size >= n) return true; if (b.buf) vkDestroyBuffer(V.dev, b.buf, 0); if (b.mem) vkFreeMemory(V.dev, b.mem, 0); b = GBuf(); VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = n; bi.usage = use; if (vkCreateBuffer(V.dev, &bi, 0, &b.buf) != VK_SUCCESS) return false;
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, b.buf, &mr); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = mr.size; ma.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); if (ma.memoryTypeIndex == ~0u || vkAllocateMemory(V.dev, &ma, 0, &b.mem) != VK_SUCCESS) return false;
    vkBindBufferMemory(V.dev, b.buf, b.mem, 0); if (vkMapMemory(V.dev, b.mem, 0, n, 0, &b.map) != VK_SUCCESS) return false; b.size = n; return true;
}
static void barrier(VkImage img, u32 mip, u32 nmip, VkImageLayout from, VkImageLayout to) {
    VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, mip, nmip, 0, 1 }; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; b.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    vkCmdPipelineBarrier(V.cb, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, 0, 0, 0, 1, &b);
}
static void cmdBegin() { VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(V.cb, &bi); }
static void cmdEnd() { vkEndCommandBuffer(V.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; vkQueueSubmit(V.q, 1, &si, 0); vkQueueWaitIdle(V.q); }

static bool uploadTex(int slot, int w, int h, const u32* const data[3]) {   // three maps plus their mip chains
    size_t n = (size_t)w * h * 4; if (!V.ok || !bufNeed(V.stg, n * 3, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return false; const auto SR = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    for (int k = 0; k < 3; k++) { GImg& g = V.tex[slot * 3 + k]; if (g.w != w || g.h != h) if (!imgMake(g, w, h, true, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of video memory"); memcpy((u8*)V.stg.map + n * k, data[k], n); }
    cmdBegin();
    for (int k = 0; k < 3; k++) {
        GImg& g = V.tex[slot * 3 + k]; barrier(g.img, 0, g.mips, VK_IMAGE_LAYOUT_UNDEFINED, TD); VkBufferImageCopy c = {}; c.bufferOffset = n * k; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyBufferToImage(V.cb, V.stg.buf, g.img, TD, 1, &c);
        for (int m = 1; m < g.mips; m++) { barrier(g.img, m - 1, 1, TD, TS); VkImageBlit b = {}; b.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m - 1, 0, 1 }; b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m, 0, 1 }; b.srcOffsets[1] = { std::max(1, w >> (m - 1)), std::max(1, h >> (m - 1)), 1 }; b.dstOffsets[1] = { std::max(1, w >> m), std::max(1, h >> m), 1 }; vkCmdBlitImage(V.cb, g.img, TS, g.img, TD, 1, &b, VK_FILTER_LINEAR); }
        if (g.mips > 1) barrier(g.img, 0, g.mips - 1, TS, SR); barrier(g.img, g.mips - 1, 1, TD, SR);
    }
    cmdEnd(); return true;
}
static void swapMake() {
    vkDeviceWaitIdle(V.dev); VkSurfaceCapabilitiesKHR cap; if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(V.pd, V.surf, &cap) != VK_SUCCESS) return; V.imgs.clear(); V.ext = cap.currentExtent; if (!V.ext.width || !V.ext.height) return;
    u32 n = cap.minImageCount + 1; if (cap.maxImageCount) n = std::min(n, cap.maxImageCount); VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = V.ext; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = cap.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = 1; ci.oldSwapchain = V.sc;
    VkSwapchainKHR sc = 0; if (vkCreateSwapchainKHR(V.dev, &ci, 0, &sc) != VK_SUCCESS) return; if (V.sc) vkDestroySwapchainKHR(V.dev, V.sc, 0); V.sc = sc; vkGetSwapchainImagesKHR(V.dev, sc, &n, 0); V.imgs.resize(n); vkGetSwapchainImagesKHR(V.dev, sc, &n, V.imgs.data()); while (V.done.size() < n) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VkSemaphore s; vkCreateSemaphore(V.dev, &si, 0, &s); V.done.push_back(s); }
}
static bool vkInit(HWND hwnd) {   // hwnd null: offscreen only
    HMODULE lib = LoadLibraryA("vulkan-1.dll"); if (!lib) return vkFail("vulkan-1.dll was not found. Update your graphics driver."); vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr) return vkFail("broken Vulkan loader"); vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "ggtexture"; ai.apiVersion = VK_API_VERSION_1_0; const char* ie[] = { "VK_KHR_surface", "VK_KHR_win32_surface" }; VkInstanceCreateInfo ci = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ci.pApplicationInfo = &ai; ci.enabledExtensionCount = hwnd ? 2 : 0; ci.ppEnabledExtensionNames = ie; if (!vkCreateInstance || vkCreateInstance(&ci, 0, &V.inst) != VK_SUCCESS) return vkFail("vkCreateInstance failed");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr(V.inst, #n); if (!n) return vkFail("missing " #n);
    VKF(X) if (hwnd) { VKW(X) }
#undef X
    if (hwnd) { VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = GetModuleHandleW(0); si.hwnd = hwnd; if (vkCreateWin32SurfaceKHR(V.inst, &si, 0, &V.surf) != VK_SUCCESS) return vkFail("could not create a surface"); }
    u32 np = 0; vkEnumeratePhysicalDevices(V.inst, &np, 0); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(V.inst, &np, pds.data()); int best = -1;
    for (auto pd : pds) { u32 nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, 0); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data()); for (u32 i = 0; i < nq; i++) { VkBool32 pr = 1; if (hwnd) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pr); if (!(qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !pr) continue; VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); int sc = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1; if (sc > best) { best = sc; V.pd = pd; V.qf = i; LOG("gpu: %s", pp.deviceName); } break; } }
    if (!V.pd) return vkFail("no usable graphics card"); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = V.qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; const char* de[] = { "VK_KHR_swapchain" }; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = hwnd ? 1 : 0; di.ppEnabledExtensionNames = de; VkPhysicalDeviceFeatures have, want = {}; vkGetPhysicalDeviceFeatures(V.pd, &have); want.samplerAnisotropy = have.samplerAnisotropy; di.pEnabledFeatures = &want; if (vkCreateDevice(V.pd, &di, 0, &V.dev) != VK_SUCCESS) return vkFail("vkCreateDevice failed"); vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);
    if (hwnd) { u32 nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, 0); std::vector<VkSurfaceFormatKHR> f(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, f.data()); if (nf) V.fmt = f[0].format; for (auto& x : f) if (x.format == VK_FORMAT_B8G8R8A8_UNORM || x.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = x.format; break; } if (V.fmt == VK_FORMAT_UNDEFINED) V.fmt = VK_FORMAT_B8G8R8A8_UNORM; }
    VkAttachmentDescription ad = {}; ad.format = VK_FORMAT_R8G8B8A8_UNORM; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL }; VkSubpassDescription sd = {}; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar; VkRenderPassCreateInfo rp = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rp.attachmentCount = 1; rp.pAttachments = &ad; rp.subpassCount = 1; rp.pSubpasses = &sd; if (vkCreateRenderPass(V.dev, &rp, 0, &V.rp) != VK_SUCCESS) return vkFail("render pass failed");
    VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; vkCreateSampler(V.dev, &sm, 0, &V.near_); sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 16; sm.anisotropyEnable = have.samplerAnisotropy; sm.maxAnisotropy = 8; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; vkCreateSampler(V.dev, &sm, 0, &V.rep);
    VkDescriptorSetLayoutBinding lb[2] = { { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 24, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } }; VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 2; dl.pBindings = lb; vkCreateDescriptorSetLayout(V.dev, &dl, 0, &V.dsl);
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 25 }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps; VkDescriptorPool pool; vkCreateDescriptorPool(V.dev, &dp, 0, &pool); VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = pool; da.descriptorSetCount = 1; da.pSetLayouts = &V.dsl; if (vkAllocateDescriptorSets(V.dev, &da, &V.ds) != VK_SUCCESS) return vkFail("descriptor set failed");
    VkPushConstantRange pc = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushC) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &V.dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; vkCreatePipelineLayout(V.dev, &li, 0, &V.pl);
    VkShaderModule vs, fs; VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = sizeof SPV_VERT; mi.pCode = SPV_VERT; vkCreateShaderModule(V.dev, &mi, 0, &vs); mi.codeSize = sizeof SPV_FRAG; mi.pCode = SPV_FRAG; vkCreateShaderModule(V.dev, &mi, 0, &fs);
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } }; st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main"; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1; VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; ds.dynamicStateCount = 2; ds.pDynamicStates = dy;
    VkGraphicsPipelineCreateInfo gp = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp; gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pColorBlendState = &bs; gp.pDynamicState = &ds; gp.layout = V.pl; gp.renderPass = V.rp; if (vkCreateGraphicsPipelines(V.dev, 0, 1, &gp, 0, &V.pipe) != VK_SUCCESS) return vkFail("pipeline failed");
    VkCommandPoolCreateInfo cp = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cp.queueFamilyIndex = V.qf; vkCreateCommandPool(V.dev, &cp, 0, &V.cp); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = V.cp; ca.commandBufferCount = 1; vkAllocateCommandBuffers(V.dev, &ca, &V.cb); VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.acq);
    V.ok = true; const u32 z[16] = {}; const u32* d[3] = { z, z, z }; for (int i = 0; i < 8; i++) if (!uploadTex(i, 4, 4, d)) return false; return true;
}
// w, h: window pixels; the UI image is w/k by h/k. shot: also read the picture back
static bool vkFrame(const u32* ui, int uw, int uh, int w, int h, const PushC& pc, std::vector<u32>* shot) {
    if (!V.ok) return false; const auto UN = VK_IMAGE_LAYOUT_UNDEFINED, SR = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    if (V.ui.w != uw || V.ui.h != uh) if (!imgMake(V.ui, uw, uh, false, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) return vkFail("out of video memory");
    if (V.target.w != w || V.target.h != h) { if (!imgMake(V.target, w, h, false, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return vkFail("out of video memory"); if (V.fb) vkDestroyFramebuffer(V.dev, V.fb, 0); VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fi.renderPass = V.rp; fi.attachmentCount = 1; fi.pAttachments = &V.target.view; fi.width = w; fi.height = h; fi.layers = 1; vkCreateFramebuffer(V.dev, &fi, 0, &V.fb); }
    if (V.descDirty) { VkDescriptorImageInfo ii[25]; ii[0] = { V.near_, V.ui.view, SR }; for (int i = 0; i < 24; i++) ii[i + 1] = { V.rep, V.tex[i].view, SR }; VkWriteDescriptorSet wr[2] = {}; for (int i = 0; i < 2; i++) { wr[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wr[i].dstSet = V.ds; wr[i].dstBinding = i; wr[i].descriptorCount = i ? 24 : 1; wr[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[i].pImageInfo = ii + i; } vkUpdateDescriptorSets(V.dev, 2, wr, 0, 0); V.descDirty = false; }
    size_t un = (size_t)uw * uh * 4; if (!bufNeed(V.stg, un, VK_BUFFER_USAGE_TRANSFER_SRC_BIT)) return false; memcpy(V.stg.map, ui, un); if (shot && !bufNeed(V.back, (size_t)w * h * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT)) return false;
    u32 idx = 0; bool win = false; if (V.surf) { if (V.imgs.empty() || (int)V.ext.width != w || (int)V.ext.height != h) swapMake(); if (V.imgs.empty()) return false; VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, ~0ull, V.acq, 0, &idx); if (r == VK_ERROR_OUT_OF_DATE_KHR) { swapMake(); return false; } if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return false; win = true; }
    cmdBegin(); barrier(V.ui.img, 0, 1, UN, TD); VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (u32)uw, (u32)uh, 1 }; vkCmdCopyBufferToImage(V.cb, V.stg.buf, V.ui.img, TD, 1, &c); barrier(V.ui.img, 0, 1, TD, SR);
    VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rb.renderPass = V.rp; rb.framebuffer = V.fb; rb.renderArea.extent = { (u32)w, (u32)h }; vkCmdBeginRenderPass(V.cb, &rb, VK_SUBPASS_CONTENTS_INLINE); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sc = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetViewport(V.cb, 0, 1, &vp); vkCmdSetScissor(V.cb, 0, 1, &sc);
    vkCmdBindPipeline(V.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pipe); vkCmdBindDescriptorSets(V.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &V.ds, 0, 0); vkCmdPushConstants(V.cb, V.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc); vkCmdDraw(V.cb, 3, 1, 0, 0); vkCmdEndRenderPass(V.cb); barrier(V.target.img, 0, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, TS);
    if (win) { barrier(V.imgs[idx], 0, 1, UN, TD); VkImageBlit b = {}; b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; b.srcOffsets[1] = { w, h, 1 }; b.dstOffsets[1] = { (int)V.ext.width, (int)V.ext.height, 1 }; vkCmdBlitImage(V.cb, V.target.img, TS, V.imgs[idx], TD, 1, &b, VK_FILTER_NEAREST); barrier(V.imgs[idx], 0, 1, TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); }
    if (shot) { c.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyImageToBuffer(V.cb, V.target.img, TS, V.back.buf, 1, &c); }
    vkEndCommandBuffer(V.cb); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; VkPipelineStageFlags ws = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT; if (win) { si.waitSemaphoreCount = 1; si.pWaitSemaphores = &V.acq; si.pWaitDstStageMask = &ws; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx]; }
    if (vkQueueSubmit(V.q, 1, &si, 0) != VK_SUCCESS) return vkFail("the graphics device was lost");
    if (win) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx; VkResult r = vkQueuePresentKHR(V.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) V.imgs.clear(); }
    vkQueueWaitIdle(V.q); if (shot) { shot->resize((size_t)w * h); memcpy(shot->data(), V.back.map, (size_t)w * h * 4); } return true;
}
