#pragma once
// Minimal Vulkan presenter: the CPU framebuffer is copied into a texture whenever it has changed and drawn as one fullscreen
// triangle into the swapchain, scaled to fit and letterboxed. The crosshair goes on top of that in real pixels.
// A frame has two halves, so that nothing waits between looking at the mouse and showing the result: vkBegin waits until there is an
// image to draw into, then the game reads the input and draws, then vkShow sends it off.
#define VK_NO_PROTOTYPES
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"

static const uint32_t SPV_BLIT_VERT[] =
#include "spv/blit.vert.inc"
;
static const uint32_t SPV_BLIT_FRAG[] =
#include "spv/blit.frag.inc"
;
static const uint32_t SPV_CROSS_VERT[] =
#include "spv/cross.vert.inc"
;
static const uint32_t SPV_CROSS_FRAG[] =
#include "spv/cross.frag.inc"
;
struct Cross { float dark[4], bright[4], x, y, sw, sh, size; };   // what the two shaders of the crosshair get; x, y: the upper left corner of its middle

#define VK_FUNCS(X) \
    X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceSurfaceSupportKHR) \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) \
    X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
    X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
    X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkBindImageMemory) \
    X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) \
    X(vkEndCommandBuffer) X(vkResetCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) \
    X(vkCmdBindDescriptorSets) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdPushConstants) X(vkCmdDraw) X(vkCmdCopyImageToBuffer) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) \
    X(vkResetFences) X(vkQueueSubmit) X(vkDeviceWaitIdle)
#define VK_DECL(n) static PFN_##n n;
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
VK_FUNCS(VK_DECL)

struct Vk {
    HMODULE dll = 0; VkInstance inst = 0; VkSurfaceKHR surf = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; uint32_t qf = 0;
    VkSwapchainKHR sc = 0; VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = { 0, 0 };
    std::vector<VkImage> imgs; std::vector<VkImageView> views; std::vector<VkFramebuffer> fbs; std::vector<VkSemaphore> done;
    VkRenderPass rp = 0; VkPipelineLayout pl = 0; VkPipeline pipe = 0, cross = 0; VkDescriptorSetLayout dsl = 0; VkDescriptorPool dp = 0; VkDescriptorSet ds = 0;
    VkImage tex = 0; VkDeviceMemory texMem = 0; VkImageView texView = 0; VkSampler samp = 0;
    VkBuffer stg = 0; VkDeviceMemory stgMem = 0; void* stgMap = 0;
    VkCommandPool cp = 0; VkCommandBuffer cb = 0; VkSemaphore acq = 0; VkFence fence = 0;
    bool texInit = false, ok = false, got = false; uint32_t idx = 0; HWND hwnd = 0;   // got: image idx is ours to draw into
    int shows = 0, uploads = 0;   // frames so far, and how many of them had a new picture
    bool queue = false;   // the self-test wants it to be as on PCs without mailbox
    bool vsync = true, redo = false, tear = false;   // vsync: the setting; redo: it has just been changed. tear: without it, every picture is shown at once, in the middle of another one if need be
    bool mailbox = false; // a newer picture replaces the one that is waiting for the monitor, instead of lining up behind it
    float vpx = 0, vpy = 0, vps = 1;
};
static Vk V;
static char g_vkErr[256] = "";

static uint32_t vkMemType(uint32_t bits, VkMemoryPropertyFlags want) {
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(V.pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0;
}

static void vkComputeViewport() {
    float sw = (float)V.ext.width, sh = (float)V.ext.height;
    float s = tmin(sw / W, sh / H);
    if (s >= 1) s = floorf(s);
    V.vps = s; V.vpx = floorf((sw - W * s) / 2); V.vpy = floorf((sh - H * s) / 2);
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
    if (e.width == 0xFFFFFFFFu) { RECT r; GetClientRect(V.hwnd, &r); e.width = r.right - r.left; e.height = r.bottom - r.top; }
    if (e.width == 0 || e.height == 0) return false;
    uint32_t nm = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &nm, 0); std::vector<VkPresentModeKHR> modes(nm); vkGetPhysicalDeviceSurfacePresentModesKHR(V.pd, V.surf, &nm, modes.data());
    V.mailbox = V.tear = false; for (auto m : modes) { V.mailbox |= m == VK_PRESENT_MODE_MAILBOX_KHR && !V.queue; V.tear |= m == VK_PRESENT_MODE_IMMEDIATE_KHR && !V.vsync; } if (V.tear) V.mailbox = false;
    uint32_t n = V.mailbox ? tmax(3u, caps.minImageCount + 1) : tmax(2u, caps.minImageCount); if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
    VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & ca)) { for (int b = 0; b < 4; b++) if (caps.supportedCompositeAlpha & (1u << b)) { ca = (VkCompositeAlphaFlagBitsKHR)(1u << b); break; } }
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    ci.surface = V.surf; ci.minImageCount = n; ci.imageFormat = V.fmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e;
    ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = V.tear ? VK_PRESENT_MODE_IMMEDIATE_KHR : V.mailbox ? VK_PRESENT_MODE_MAILBOX_KHR : VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = V.sc;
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
    vkComputeViewport();
    return true;
}

static bool vkFail(const char* m) { snprintf(g_vkErr, sizeof g_vkErr, "%s", m); LOG("vulkan: %s", m); return false; }

static bool vkPipe(const uint32_t* vert, size_t vn, const uint32_t* frag, size_t fn, VkPipeline* out) {
    VkShaderModule vs, fs; VkShaderModuleCreateInfo smc = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
    smc.codeSize = vn; smc.pCode = vert; vkCreateShaderModule(V.dev, &smc, 0, &vs); smc.codeSize = fn; smc.pCode = frag; vkCreateShaderModule(V.dev, &smc, 0, &fs);
    VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
    st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main"; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[1].pName = "main";
    VkPipelineVertexInputStateCreateInfo vin = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vps = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vps.viewportCount = 1; vps.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba = {}; cba.colorWriteMask = 0xf;
    VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = 1; cb.pAttachments = &cba;
    VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dsi = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dsi.dynamicStateCount = 2; dsi.pDynamicStates = dyn;
    VkGraphicsPipelineCreateInfo gpi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gpi.stageCount = 2; gpi.pStages = st; gpi.pVertexInputState = &vin; gpi.pInputAssemblyState = &ia;
    gpi.pViewportState = &vps; gpi.pRasterizationState = &rs; gpi.pMultisampleState = &ms; gpi.pColorBlendState = &cb; gpi.pDynamicState = &dsi; gpi.layout = V.pl; gpi.renderPass = V.rp;
    bool ok = vkCreateGraphicsPipelines(V.dev, 0, 1, &gpi, 0, out) == VK_SUCCESS; vkDestroyShaderModule(V.dev, vs, 0); vkDestroyShaderModule(V.dev, fs, 0); return ok;
}

static bool vkInit(HINSTANCE hi, HWND hwnd) {
    V.hwnd = hwnd;
    V.dll = LoadLibraryA("vulkan-1.dll"); if (!V.dll) return vkFail("vulkan-1.dll not found (update your GPU driver)");
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)GetProcAddress(V.dll, "vkGetInstanceProcAddr");
    vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    if (!vkCreateInstance) return vkFail("no vkCreateInstance");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "moles"; ai.apiVersion = VK_API_VERSION_1_0;
    const char* iext[] = { "VK_KHR_surface", "VK_KHR_win32_surface" };
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
    if (vkCreateInstance(&ici, 0, &V.inst) != VK_SUCCESS) return vkFail("vkCreateInstance failed");
#define VK_LOAD(n) n = (PFN_##n)vkGetInstanceProcAddr(V.inst, #n); if (!n) return vkFail("missing " #n);
    VK_FUNCS(VK_LOAD)
    VkWin32SurfaceCreateInfoKHR sci = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; sci.hinstance = hi; sci.hwnd = hwnd;
    if (vkCreateWin32SurfaceKHR(V.inst, &sci, 0, &V.surf) != VK_SUCCESS) return vkFail("surface failed");
    uint32_t np = 0; vkEnumeratePhysicalDevices(V.inst, &np, 0); std::vector<VkPhysicalDevice> pds(np); vkEnumeratePhysicalDevices(V.inst, &np, pds.data());
    int bestScore = -1;
    for (auto pd : pds) {
        uint32_t nq = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, 0); std::vector<VkQueueFamilyProperties> qs(nq); vkGetPhysicalDeviceQueueFamilyProperties(pd, &nq, qs.data());
        for (uint32_t i = 0; i < nq; i++) {
            VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, V.surf, &pres);
            if (!(qs[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !pres) continue;
            VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
            int score = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
            if (score > bestScore) { bestScore = score; V.pd = pd; V.qf = i; }
            break;
        }
    }
    if (!V.pd) return vkFail("no GPU that can present to a window");
    float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qci.queueFamilyIndex = V.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
    const char* dext[] = { "VK_KHR_swapchain" };
    VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
    if (vkCreateDevice(V.pd, &dci, 0, &V.dev) != VK_SUCCESS) return vkFail("vkCreateDevice failed");
    vkGetDeviceQueue(V.dev, V.qf, 0, &V.q);

    uint32_t nf = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, 0); std::vector<VkSurfaceFormatKHR> fs(nf); vkGetPhysicalDeviceSurfaceFormatsKHR(V.pd, V.surf, &nf, fs.data());
    V.fmt = nf ? fs[0].format : VK_FORMAT_B8G8R8A8_UNORM;
    for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { V.fmt = f.format; break; }
    if (V.fmt == VK_FORMAT_UNDEFINED) V.fmt = VK_FORMAT_B8G8R8A8_UNORM;

    VkAttachmentDescription ad = {}; ad.format = V.fmt; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ad.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    VkSubpassDescription sd = {}; sd.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar;
    VkSubpassDependency dep = {}; dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0; dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo rpi = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.subpassCount = 1; rpi.pSubpasses = &sd; rpi.dependencyCount = 1; rpi.pDependencies = &dep;
    if (vkCreateRenderPass(V.dev, &rpi, 0, &V.rp) != VK_SUCCESS) return vkFail("render pass failed");

    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8G8B8A8_UNORM; ii.extent = { (uint32_t)W, (uint32_t)H, 1 };
    ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    if (vkCreateImage(V.dev, &ii, 0, &V.tex) != VK_SUCCESS) return vkFail("texture failed");
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, V.tex, &mr);
    VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; mai.allocationSize = mr.size; mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    vkAllocateMemory(V.dev, &mai, 0, &V.texMem); vkBindImageMemory(V.dev, V.tex, V.texMem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = V.tex; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = VK_FORMAT_R8G8B8A8_UNORM; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCreateImageView(V.dev, &vi, 0, &V.texView);
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = (VkDeviceSize)W * H * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    vkCreateBuffer(V.dev, &bi, 0, &V.stg); vkGetBufferMemoryRequirements(V.dev, V.stg, &mr);
    mai.allocationSize = mr.size; mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vkAllocateMemory(V.dev, &mai, 0, &V.stgMem); vkBindBufferMemory(V.dev, V.stg, V.stgMem, 0); vkMapMemory(V.dev, V.stgMem, 0, bi.size, 0, &V.stgMap);
    VkSamplerCreateInfo smi = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smi.magFilter = VK_FILTER_NEAREST; smi.minFilter = VK_FILTER_NEAREST;
    smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; smi.maxLod = 0;
    vkCreateSampler(V.dev, &smi, 0, &V.samp);

    VkDescriptorSetLayoutBinding lb = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
    VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = 1; dli.pBindings = &lb;
    vkCreateDescriptorSetLayout(V.dev, &dli, 0, &V.dsl);
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
    VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 1; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
    vkCreateDescriptorPool(V.dev, &dpi, 0, &V.dp);
    VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = V.dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &V.dsl;
    vkAllocateDescriptorSets(V.dev, &dai, &V.ds);
    VkDescriptorImageInfo dii = { V.samp, V.texView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
    VkWriteDescriptorSet wds = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wds.dstSet = V.ds; wds.descriptorCount = 1; wds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wds.pImageInfo = &dii;
    vkUpdateDescriptorSets(V.dev, 1, &wds, 0, 0);

    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &V.dsl;
    VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Cross) }; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
    vkCreatePipelineLayout(V.dev, &pli, 0, &V.pl);
    if (!vkPipe(SPV_BLIT_VERT, sizeof SPV_BLIT_VERT, SPV_BLIT_FRAG, sizeof SPV_BLIT_FRAG, &V.pipe) || !vkPipe(SPV_CROSS_VERT, sizeof SPV_CROSS_VERT, SPV_CROSS_FRAG, sizeof SPV_CROSS_FRAG, &V.cross)) return vkFail("pipeline failed");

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

static void vkRecreate() {
    vkDeviceWaitIdle(V.dev); if (V.got) { V.got = false; vkDestroySemaphore(V.dev, V.acq, 0); VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(V.dev, &si, 0, &V.acq); }
    vkDestroySwap(); vkCreateSwap();
}
// Waits until there is an image to draw into. false: not right now, because the window is minimized or hidden or has just changed its size
static bool vkBegin() {
    if (!V.ok) return false; if (V.redo) { V.redo = false; vkRecreate(); } if (V.got) return true; if (!V.sc || V.imgs.empty()) { vkRecreate(); if (V.imgs.empty()) return false; }
    vkWaitForFences(V.dev, 1, &V.fence, VK_TRUE, UINT64_MAX); VkResult r = vkAcquireNextImageKHR(V.dev, V.sc, 50000000, V.acq, 0, &V.idx);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { vkRecreate(); return false; } return V.got = r == VK_SUCCESS || r == VK_SUBOPTIMAL_KHR;
}
// Copies FB into the texture
static void vkUpload(VkCommandBuffer cb) {
    memcpy(V.stgMap, FB, sizeof FB); VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = V.tex; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.oldLayout = V.texInit ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.srcAccessMask = VK_ACCESS_SHADER_READ_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
    VkBufferImageCopy cp = {}; cp.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; cp.imageExtent = { (uint32_t)W, (uint32_t)H, 1 };
    vkCmdCopyBufferToImage(cb, V.stg, V.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
    b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b);
    V.texInit = true;
}
// The picture and on top of it the crosshair. mx, my: the real pixel of the window its middle is on
static void vkDraw(VkCommandBuffer cb, VkFramebuffer fb, int mx, int my) {
    VkClearValue cv = {}; cv.color.float32[3] = 1;
    VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rbi.renderPass = V.rp; rbi.framebuffer = fb; rbi.renderArea.extent = V.ext; rbi.clearValueCount = 1; rbi.pClearValues = &cv;
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp = { V.vpx, V.vpy, W * V.vps, H * V.vps, 0, 1 }; vkCmdSetViewport(cb, 0, 1, &vp);
    VkRect2D sc = { { 0, 0 }, V.ext }; vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pipe);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.pl, 0, 1, &V.ds, 0, 0);
    vkCmdDraw(cb, 3, 1, 0, 0);
    Cross c; for (int i = 0; i < 4; i++) { c.dark[i] = i < 3 ? (PAL8[0][0] >> i * 8 & 255) / 255.f : 1; c.bright[i] = i < 3 ? (PAL8[0][7] >> i * 8 & 255) / 255.f : 1; } c.size = V.vps; c.x = (float)(mx - (int)V.vps / 2); c.y = (float)(my - (int)V.vps / 2); c.sw = (float)V.ext.width; c.sh = (float)V.ext.height;
    vp = { 0, 0, c.sw, c.sh, 0, 1 }; vkCmdSetViewport(cb, 0, 1, &vp); vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, V.cross); vkCmdPushConstants(cb, V.pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof c, &c); vkCmdDraw(cb, 6, 1, 0, 0);
    vkCmdEndRenderPass(cb);
}
static void vkStart() { vkResetFences(V.dev, 1, &V.fence); vkResetCommandBuffer(V.cb, 0); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(V.cb, &bi); }
// Only after a vkBegin that returned true. fresh: FB is another picture than last time
static void vkShow(bool fresh, int mx, int my) {
    V.got = false; V.shows++; V.uploads += fresh; const uint32_t idx = V.idx; VkCommandBuffer cb = V.cb; vkStart(); if (fresh || !V.texInit) vkUpload(cb); vkDraw(cb, V.fbs[idx], mx, my); vkEndCommandBuffer(cb);
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &V.acq; si.pWaitDstStageMask = &ws;
    si.commandBufferCount = 1; si.pCommandBuffers = &cb; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &V.done[idx];
    vkQueueSubmit(V.q, 1, &si, V.fence);
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &V.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &V.sc; pi.pImageIndices = &idx;
    VkResult r = vkQueuePresentKHR(V.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) vkRecreate();
}
// For the self-test: the same drawing into a picture of w x h instead of the window
static bool vkPicture(int w, int h, int mx, int my, std::vector<uint32_t>& out) {
    vkWaitForFences(V.dev, 1, &V.fence, VK_TRUE, UINT64_MAX); VkImage img; VkDeviceMemory mem, bmem; VkImageView view; VkFramebuffer fb; VkBuffer buf; void* map = 0; const VkExtent2D was = V.ext; V.ext = { (uint32_t)w, (uint32_t)h }; vkComputeViewport();
    VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = V.fmt; ii.extent = { (uint32_t)w, (uint32_t)h, 1 }; ii.mipLevels = ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (vkCreateImage(V.dev, &ii, 0, &img) != VK_SUCCESS) return false; VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, img, &mr); VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; mai.allocationSize = mr.size; mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); vkAllocateMemory(V.dev, &mai, 0, &mem); vkBindImageMemory(V.dev, img, mem, 0);
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = V.fmt; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; vkCreateImageView(V.dev, &vi, 0, &view);
    VkFramebufferCreateInfo fi = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fi.renderPass = V.rp; fi.attachmentCount = 1; fi.pAttachments = &view; fi.width = w; fi.height = h; fi.layers = 1; vkCreateFramebuffer(V.dev, &fi, 0, &fb);
    VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = (VkDeviceSize)w * h * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; vkCreateBuffer(V.dev, &bi, 0, &buf); vkGetBufferMemoryRequirements(V.dev, buf, &mr); mai.allocationSize = mr.size; mai.memoryTypeIndex = vkMemType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); vkAllocateMemory(V.dev, &mai, 0, &bmem); vkBindBufferMemory(V.dev, buf, bmem, 0); vkMapMemory(V.dev, bmem, 0, bi.size, 0, &map);
    vkStart(); vkUpload(V.cb); vkDraw(V.cb, fb, mx, my); VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.oldLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT; vkCmdPipelineBarrier(V.cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
    VkBufferImageCopy cp = {}; cp.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; cp.imageExtent = { (uint32_t)w, (uint32_t)h, 1 }; vkCmdCopyImageToBuffer(V.cb, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &cp); vkEndCommandBuffer(V.cb);
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &V.cb; vkQueueSubmit(V.q, 1, &si, V.fence); vkDeviceWaitIdle(V.dev);
    out.assign((uint32_t*)map, (uint32_t*)map + (size_t)w * h); for (auto& c : out) { if (V.fmt == VK_FORMAT_B8G8R8A8_UNORM) c = (c & 0xFF00) | (c >> 16 & 255) | (c & 255) << 16; c &= 0xFFFFFF; }
    vkDestroyFramebuffer(V.dev, fb, 0); vkDestroyImageView(V.dev, view, 0); V.ext = was; vkComputeViewport(); return true;   // the rest goes with the process
}
