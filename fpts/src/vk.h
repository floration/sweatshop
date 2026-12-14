// Vulkan renderer: vulkan-1.dll loaded at runtime, dynamic rendering (1.3). One pass: SDF shape quads straight onto
// the swapchain image at window resolution, so every edge stays sharp at any window size.
#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "shaders_spv.h"
#include "draw.h"

#define VKFUNCS(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) \
  X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) \
  X(vkGetSwapchainImagesKHR) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) X(vkDestroyImage) \
  X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkFreeMemory) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) \
  X(vkCreateGraphicsPipelines) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkCreateSemaphore) \
  X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) \
  X(vkResetCommandBuffer) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdBeginRendering) \
  X(vkCmdEndRendering) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) \
  X(vkCmdPushConstants) X(vkCmdDraw) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) \
  X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCreateSampler) X(vkCreateDescriptorSetLayout) \
  X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

static const int MAXV = 600000;

struct Renderer {
  HWND hwnd;
  VkInstance inst;
  VkSurfaceKHR surf;
  VkPhysicalDevice pd;
  VkDevice dev;
  VkQueue q;
  uint32_t qf;
  VkPhysicalDeviceMemoryProperties mp;
  VkFormat fmt;
  VkPipelineLayout shapePL, blitPL;
  VkPipeline shape, blit;
  VkDescriptorSetLayout fontDSL;
  VkDescriptorPool dpool;
  VkDescriptorSet fontSet, sceneSet;
  VkImage scene; VkDeviceMemory sceneMem; VkImageView sceneView;
  VkSampler linClamp;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0;
  VkExtent2D ext = {0, 0};
  std::vector<VkImage> imgs;
  std::vector<VkImageView> views;
  std::vector<VkSemaphore> done;
  VkImage font; VkDeviceMemory fontMem; VkImageView fontView;
  struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; VkDeviceMemory vm; void* map; } fr[2];
  int fi = 0;
  bool dirty = false;
};
static Renderer R;

static void fatal(const char* m) { MessageBoxA(0, m, "fpts", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
  for (uint32_t i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}

static void makeImage(uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags use, VkImage& img, VkDeviceMemory& mem, VkImageView& view) {
  VkImageCreateInfo ic = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ic.imageType = VK_IMAGE_TYPE_2D; ic.format = f; ic.extent = {w, h, 1}; ic.mipLevels = 1;
  ic.arrayLayers = 1; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_OPTIMAL; ic.usage = use;
  VKC(vkCreateImage(R.dev, &ic, 0, &img));
  VkMemoryRequirements mr; vkGetImageMemoryRequirements(R.dev, img, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(R.dev, &ai, 0, &mem));
  VKC(vkBindImageMemory(R.dev, img, mem, 0));
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VKC(vkCreateImageView(R.dev, &vi, 0, &view));
}

static void makeBuffer(VkDeviceSize sz, VkBufferUsageFlags use, VkBuffer& b, VkDeviceMemory& m, void** map) {
  VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bi.size = sz; bi.usage = use;
  VKC(vkCreateBuffer(R.dev, &bi, 0, &b));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, b, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size;
  ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  VKC(vkAllocateMemory(R.dev, &ai, 0, &m));
  VKC(vkBindBufferMemory(R.dev, b, m, 0));
  VKC(vkMapMemory(R.dev, m, 0, VK_WHOLE_SIZE, 0, map));
}

static void imgBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da,
                       VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
  b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &b);
}

static bool createSwapchain() {
  vkDeviceWaitIdle(R.dev);
  VkSurfaceCapabilitiesKHR caps;
  VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps));
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) {
    RECT rc; GetClientRect(R.hwnd, &rc);
    e.width = rc.right - rc.left; e.height = rc.bottom - rc.top;
  }
  if (e.width == 0 || e.height == 0) return false;
  uint32_t n = caps.minImageCount + 1;
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca)) {
    for (uint32_t b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt;
  ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e; ci.imageArrayLayers = 1;
  ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(R.dev, &ci, 0, &ns));
  for (auto s : R.done) vkDestroySemaphore(R.dev, s, 0);
  for (auto v : R.views) vkDestroyImageView(R.dev, v, 0);
  R.done.clear(); R.views.clear();
  if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
  R.sc = ns; R.ext = e;
  uint32_t cnt = 0;
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, 0);
  R.imgs.resize(cnt);
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, R.imgs.data());
  for (uint32_t i = 0; i < cnt; i++) {
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkSemaphore s; VKC(vkCreateSemaphore(R.dev, &si, 0, &s)); R.done.push_back(s);
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = R.imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = R.fmt;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VkImageView v; VKC(vkCreateImageView(R.dev, &vi, 0, &v)); R.views.push_back(v);
  }
  R.dirty = false;
  return true;
}

static VkShaderModule shaderModule(const uint32_t* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}

static const VkFormat SCENE_FMT = VK_FORMAT_R8G8B8A8_UNORM;
static VkPipeline makePipeline(VkPipelineLayout pl, VkFormat target, bool shapes) {
  VkShaderModule vs = shapes ? shaderModule(spv_shape_vert, sizeof(spv_shape_vert)) : shaderModule(spv_blit_vert, sizeof(spv_blit_vert));
  VkShaderModule fsm = shapes ? shaderModule(spv_shape_frag, sizeof(spv_shape_frag)) : shaderModule(spv_blit_frag, sizeof(spv_blit_frag));
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[4] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
                                             {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16}, {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 32}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if (shapes) {
    vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb;
    vii.vertexAttributeDescriptionCount = 4; vii.pVertexAttributeDescriptions = va;
  }
  VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1; vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
  VkPipelineMultisampleStateCreateInfo msi = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  VkPipelineColorBlendAttachmentState ba = {};
  ba.colorWriteMask = 0xF;
  ba.blendEnable = shapes ? VK_TRUE : VK_FALSE;
  ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
  ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD;
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
  VkPipelineRenderingCreateInfo rci = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rci.colorAttachmentCount = 1; rci.pColorAttachmentFormats = &target;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.pNext = &rci;
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb; gp.pDynamicState = &ds;
  gp.layout = pl;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &p));
  vkDestroyShaderModule(R.dev, vs, 0); vkDestroyShaderModule(R.dev, fsm, 0);
  return p;
}

static void rendererInit(HINSTANCE hi, HWND hwnd) {
  R.hwnd = hwnd;
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "fpts"; app.apiVersion = VK_API_VERSION_1_3;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
  if (vkCreateInstance(&ici, 0, &R.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOAD(f) f = (PFN_##f)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
  VKFUNCS(VKLOAD)

  VkWin32SurfaceCreateInfoKHR sci = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
  sci.hinstance = hi; sci.hwnd = hwnd;
  VKC(vkCreateWin32SurfaceKHR(R.inst, &sci, 0, &R.surf));

  uint32_t n = 0; vkEnumeratePhysicalDevices(R.inst, &n, 0);
  std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(R.inst, &n, pds.data());
  int bestScore = -1;
  for (auto pd : pds) {
    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
    if (pp.apiVersion < VK_API_VERSION_1_3) continue;
    uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
    for (uint32_t i = 0; i < qn; i++) {
      VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, R.surf, &pres);
      if ((qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) {
        int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
        if (s > bestScore) { bestScore = s; R.pd = pd; R.qf = i; }
        break;
      }
    }
  }
  if (bestScore < 0) fatal("No Vulkan 1.3 GPU that can draw to a window was found.");
  vkGetPhysicalDeviceMemoryProperties(R.pd, &R.mp);

  float prio = 1;
  VkDeviceQueueCreateInfo qci = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
  qci.queueFamilyIndex = R.qf; qci.queueCount = 1; qci.pQueuePriorities = &prio;
  const char* dext[] = {"VK_KHR_swapchain"};
  VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  f13.dynamicRendering = VK_TRUE;
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.pNext = &f13;
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
  VKC(vkCreateDevice(R.pd, &dci, 0, &R.dev));
  vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);

  uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0);
  std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
  R.fmt = fs[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : fs[0].format;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }

  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = smi.minFilter = VK_FILTER_NEAREST; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; smi.maxLod = 0;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.linClamp));
  VkDescriptorSetLayoutBinding lb = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = 1; dli.pBindings = &lb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.fontDSL));
  VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = 2; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
  VKC(vkCreateDescriptorPool(R.dev, &dpi, 0, &R.dpool));
  VkDescriptorSetLayout sl2[2] = {R.fontDSL, R.fontDSL};
  VkDescriptorSet sets[2];
  VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dai.descriptorPool = R.dpool; dai.descriptorSetCount = 2; dai.pSetLayouts = sl2;
  VKC(vkAllocateDescriptorSets(R.dev, &dai, sets));
  R.fontSet = sets[0]; R.sceneSet = sets[1];

  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 16};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.fontDSL;
  pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.shapePL));
  VkPushConstantRange pcr2 = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32};
  pli.pPushConstantRanges = &pcr2;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.blitPL));
  R.shape = makePipeline(R.shapePL, SCENE_FMT, true);
  R.blit = makePipeline(R.blitPL, R.fmt, false);
  makeImage(SW, SH, SCENE_FMT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, R.scene, R.sceneMem, R.sceneView);

  VkCommandPoolCreateInfo cpi = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
  cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = R.qf;
  VKC(vkCreateCommandPool(R.dev, &cpi, 0, &R.pool));
  for (auto& f : R.fr) {
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    VKC(vkAllocateCommandBuffers(R.dev, &cai, &f.cb));
    VkFenceCreateInfo fci = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VKC(vkCreateFence(R.dev, &fci, 0, &f.fence));
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VKC(vkCreateSemaphore(R.dev, &si, 0, &f.acq));
    makeBuffer(sizeof(Vtx) * MAXV, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, f.vb, f.vm, &f.map);
  }

  makeImage(FONT_W, FONT_H, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, R.font, R.fontMem, R.fontView);
  VkBuffer sb; VkDeviceMemory sm; void* smap;
  makeBuffer(FONT_W * FONT_H, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &smap);
  memcpy(smap, g_fontPix.data(), FONT_W * FONT_H);
  VkCommandBuffer cb = R.fr[0].cb;
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  imgBarrier(cb, R.font, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkBufferImageCopy bc = {};
  bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {FONT_W, FONT_H, 1};
  vkCmdCopyBufferToImage(cb, sb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
  imgBarrier(cb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  vkEndCommandBuffer(cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);

  VkDescriptorImageInfo fii[2] = {{R.linClamp, R.fontView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                  {R.linClamp, R.sceneView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}};
  VkWriteDescriptorSet w[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
  for (int i = 0; i < 2; i++) {
    w[i].dstSet = i ? R.sceneSet : R.fontSet; w[i].dstBinding = 0; w[i].descriptorCount = 1;
    w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &fii[i];
  }
  vkUpdateDescriptorSets(R.dev, 2, w, 0, 0);

  createSwapchain();
}

// dst = where the picture lands in the window (x, y, w, h px); opt = palette on/off, LCD grid strength
static void renderFrame(const float dstR[4], const float opt[4]) {
  if (R.dirty || !R.sc) { if (!createSwapchain()) return; }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  uint32_t idx;
  VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
  vkResetFences(R.dev, 1, &f.fence);

  uint32_t nv = (uint32_t)VB.size();
  if (nv > MAXV) nv = MAXV - MAXV % 3;
  if (nv) memcpy(f.map, VB.data(), nv * sizeof(Vtx));

  VkCommandBuffer cb = f.cb;
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  // pass 1: shapes into the low-res picture
  VkExtent2D se = {(uint32_t)SW, (uint32_t)SH};
  VkViewport v = {0, 0, (float)SW, (float)SH, 0, 1};
  VkRect2D sc = {{0, 0}, se};
  imgBarrier(cb, R.scene, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
  VkRenderingAttachmentInfo ca = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  ca.imageView = R.sceneView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  ca.clearValue.color = {{0.094f, 0.078f, 0.145f, 1}};
  VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO};
  ri.renderArea = sc; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
  vkCmdBeginRendering(cb, &ri);
  vkCmdSetViewport(cb, 0, 1, &v);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.shape);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.shapePL, 0, 1, &R.fontSet, 0, 0);
  float pc[4] = {(float)SW, (float)SH, 0, 0};
  vkCmdPushConstants(cb, R.shapePL, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, pc);
  VkDeviceSize off = 0;
  vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
  // draw in scissor batches so games can clip to a panel
  uint32_t start = 0;
  for (size_t k = 0; k <= g_clips.size(); k++) {
    uint32_t end = k < g_clips.size() ? tmin_u(g_clips[k].at, nv) : nv;
    VkRect2D s = sc;
    if (k > 0 && g_clips[k - 1].on) {
      const Clip& c = g_clips[k - 1];
      int x0 = (int)c.x0, y0 = (int)c.y0, x1 = (int)c.x1, y1 = (int)c.y1;
      if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0;
      if (x1 > SW) x1 = SW; if (y1 > SH) y1 = SH;
      if (x1 < x0) x1 = x0; if (y1 < y0) y1 = y0;
      s.offset = {x0, y0}; s.extent = {(uint32_t)(x1 - x0), (uint32_t)(y1 - y0)};
    }
    vkCmdSetScissor(cb, 0, 1, &s);
    if (end > start) vkCmdDraw(cb, end - start, 1, start, 0);
    start = end > start ? end : start;
  }
  vkCmdEndRendering(cb);
  imgBarrier(cb, R.scene, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

  // pass 2: blow it up onto the swapchain image
  VkImage dst = R.imgs[idx];
  imgBarrier(cb, dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
  VkViewport wv = {0, 0, (float)R.ext.width, (float)R.ext.height, 0, 1};
  VkRect2D wsc = {{0, 0}, R.ext};
  ca.imageView = R.views[idx]; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  ri.renderArea = wsc;
  vkCmdBeginRendering(cb, &ri);
  vkCmdSetViewport(cb, 0, 1, &wv); vkCmdSetScissor(cb, 0, 1, &wsc);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.blit);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.blitPL, 0, 1, &R.sceneSet, 0, 0);
  float bpc[8] = {dstR[0], dstR[1], dstR[2], dstR[3], opt[0], opt[1], opt[2], opt[3]};
  vkCmdPushConstants(cb, R.blitPL, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, bpc);
  vkCmdDraw(cb, 3, 1, 0, 0);
  vkCmdEndRendering(cb);
  imgBarrier(cb, dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
  vkEndCommandBuffer(cb);

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(R.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi ^= 1;
}
