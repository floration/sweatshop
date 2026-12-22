// Vulkan renderer. vulkan-1.dll is loaded at runtime. Each frame is drawn into our own image (the universe shader, then
// the 2D shapes) and copied to the window. Self tests skip the window part and save the image as a PNG instead.
#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "draw.h"

static const uint32_t spv_shape_vert[] =
#include "spv/shape.vert.inc"
;
static const uint32_t spv_shape_frag[] =
#include "spv/shape.frag.inc"
;
static const uint32_t spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const uint32_t spv_cosmos_frag[] =
#include "spv/cosmos.frag.inc"
;

#define VKFUNCS(X_) \
  X_(vkEnumeratePhysicalDevices) X_(vkGetPhysicalDeviceQueueFamilyProperties) \
  X_(vkGetPhysicalDeviceSurfaceSupportKHR) X_(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X_(vkGetPhysicalDeviceSurfaceFormatsKHR) X_(vkGetPhysicalDeviceMemoryProperties) X_(vkGetPhysicalDeviceProperties) \
  X_(vkCreateWin32SurfaceKHR) X_(vkCreateDevice) X_(vkGetDeviceQueue) X_(vkCreateSwapchainKHR) X_(vkDestroySwapchainKHR) \
  X_(vkGetSwapchainImagesKHR) X_(vkCreateImageView) X_(vkDestroyImageView) X_(vkCreateImage) X_(vkDestroyImage) \
  X_(vkGetImageMemoryRequirements) X_(vkBindImageMemory) X_(vkFreeMemory) X_(vkCreateShaderModule) X_(vkDestroyShaderModule) \
  X_(vkCreatePipelineLayout) X_(vkCreateGraphicsPipelines) X_(vkCreateCommandPool) X_(vkAllocateCommandBuffers) X_(vkCreateSemaphore) \
  X_(vkDestroySemaphore) X_(vkCreateFence) X_(vkWaitForFences) X_(vkResetFences) X_(vkAcquireNextImageKHR) \
  X_(vkResetCommandBuffer) X_(vkBeginCommandBuffer) X_(vkEndCommandBuffer) X_(vkCmdBeginRendering) \
  X_(vkCmdEndRendering) X_(vkCmdBindPipeline) X_(vkCmdBindVertexBuffers) X_(vkCmdSetViewport) X_(vkCmdSetScissor) \
  X_(vkCmdPushConstants) X_(vkCmdDraw) X_(vkQueueSubmit) X_(vkQueuePresentKHR) X_(vkDeviceWaitIdle) X_(vkQueueWaitIdle) \
  X_(vkCreateBuffer) X_(vkDestroyBuffer) X_(vkGetBufferMemoryRequirements) X_(vkAllocateMemory) X_(vkBindBufferMemory) X_(vkMapMemory) \
  X_(vkCmdPipelineBarrier) X_(vkCmdCopyBufferToImage) X_(vkCmdCopyImageToBuffer) X_(vkCmdBlitImage) X_(vkCreateSampler) \
  X_(vkCreateDescriptorSetLayout) X_(vkCreateDescriptorPool) X_(vkAllocateDescriptorSets) X_(vkUpdateDescriptorSets) X_(vkCmdBindDescriptorSets)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

static const uint32_t MAXV = 240000;
static const VkFormat FRAME_FMT = VK_FORMAT_R8G8B8A8_UNORM;

struct CosmosPC { float a[4], b[4], c[4], d[4], e[4], f[4], g[4], h[4]; };

struct Renderer {
  HWND hwnd; bool offscreen = false;
  VkInstance inst; VkSurfaceKHR surf; VkPhysicalDevice pd; VkDevice dev; VkQueue q; uint32_t qf;
  VkPhysicalDeviceMemoryProperties mp;
  VkFormat fmt;
  VkPipelineLayout shapePL, cosmosPL;
  VkPipeline shapePipe, cosmosPipe;
  VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet fontSet; VkSampler samp;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0;
  VkExtent2D ext = {0, 0};
  std::vector<VkImage> imgs; std::vector<VkSemaphore> done;
  VkImage frame = 0, font = 0; VkDeviceMemory frameMem = 0, fontMem = 0; VkImageView frameView = 0, fontView = 0;
  struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; VkDeviceMemory vm; void* map; } fr[2];
  int fi = 0;
  bool dirty = false;
};
static Renderer R;

static void fatal(const char* m) {
  if (R.offscreen) { FILE* f = fopen("obj\\fatal.txt", "w"); if (f) { fprintf(f, "%s\n", m); fclose(f); } }
  else MessageBoxA(0, m, "PLANNET", MB_ICONERROR);
  ExitProcess(1);
}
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
  VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  if (use & VK_BUFFER_USAGE_TRANSFER_DST_BIT) {  // read by the CPU: uncached memory would take seconds per picture
    VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(R.pd, &mp);
    VkMemoryPropertyFlags cached = want | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
      if ((mr.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & cached) == cached) { want = cached; break; }
  }
  ai.memoryTypeIndex = memType(mr.memoryTypeBits, want);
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
static void makeFrameImage(uint32_t w, uint32_t h) {
  if (R.frame) { vkDestroyImageView(R.dev, R.frameView, 0); vkDestroyImage(R.dev, R.frame, 0); vkFreeMemory(R.dev, R.frameMem, 0); }
  makeImage(w, h, FRAME_FMT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, R.frame, R.frameMem, R.frameView);
  R.ext = {w, h};
}
static bool createSwapchain() {
  vkDeviceWaitIdle(R.dev);
  VkSurfaceCapabilitiesKHR caps;
  if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps) != VK_SUCCESS) return false;
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(R.hwnd, &rc); e.width = rc.right - rc.left; e.height = rc.bottom - rc.top; }
  if (e.width == 0 || e.height == 0) return false;
  uint32_t n = caps.minImageCount + 1;
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca)) for (uint32_t b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt;
  ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e; ci.imageArrayLayers = 1;
  ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(R.dev, &ci, 0, &ns));
  for (auto s : R.done) vkDestroySemaphore(R.dev, s, 0);
  R.done.clear();
  if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
  R.sc = ns;
  uint32_t cnt = 0;
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, 0);
  R.imgs.resize(cnt);
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, R.imgs.data());
  for (uint32_t i = 0; i < cnt; i++) {
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkSemaphore s; VKC(vkCreateSemaphore(R.dev, &si, 0, &s)); R.done.push_back(s);
  }
  makeFrameImage(e.width, e.height);
  R.dirty = false;
  return true;
}
static VkShaderModule shaderModule(const uint32_t* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}
static VkPipeline makePipeline(bool shape, VkPipelineLayout pl, const uint32_t* vsc, size_t vsz, const uint32_t* fsc, size_t fsz) {
  VkShaderModule vs = shaderModule(vsc, vsz), fsm = shaderModule(fsc, fsz);
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[4] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
                                             {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16}, {3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 32}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if (shape) { vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb; vii.vertexAttributeDescriptionCount = 4; vii.pVertexAttributeDescriptions = va; }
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
  if (shape) {  // premultiplied alpha
    ba.blendEnable = VK_TRUE;
    ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
  }
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
  VkPipelineRenderingCreateInfo rci = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rci.colorAttachmentCount = 1; rci.pColorAttachmentFormats = &FRAME_FMT;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.pNext = &rci;
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb; gp.pDynamicState = &ds; gp.layout = pl;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &p));
  vkDestroyShaderModule(R.dev, vs, 0); vkDestroyShaderModule(R.dev, fsm, 0);
  return p;
}

static void rendererInit(HINSTANCE hi, HWND hwnd, bool offscreen) {
  R.hwnd = hwnd; R.offscreen = offscreen;
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  if (!vkGetInstanceProcAddr) fatal("vulkan-1.dll has no vkGetInstanceProcAddr.");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "plannet"; app.apiVersion = VK_API_VERSION_1_3;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
  if (vkCreateInstance(&ici, 0, &R.inst) != VK_SUCCESS) fatal("Could not start Vulkan 1.3. Update your graphics driver.");
#define VKLOAD(f) f = (PFN_##f)(void*)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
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
  if (bestScore < 0) fatal("No graphics card with Vulkan 1.3 was found.");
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
  R.fmt = fs.empty() || fs[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : fs[0].format;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }

  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.samp));
  VkDescriptorSetLayoutBinding lb = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = 1; dli.pBindings = &lb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.dsl));
  VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = 1; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
  VKC(vkCreateDescriptorPool(R.dev, &dpi, 0, &R.dpool));
  VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dai.descriptorPool = R.dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
  VKC(vkAllocateDescriptorSets(R.dev, &dai, &R.fontSet));
  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 16};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.shapePL));
  VkPushConstantRange pcr2 = {VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(CosmosPC)};
  pli.setLayoutCount = 0; pli.pPushConstantRanges = &pcr2;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.cosmosPL));
  R.shapePipe = makePipeline(true, R.shapePL, spv_shape_vert, sizeof spv_shape_vert, spv_shape_frag, sizeof spv_shape_frag);
  R.cosmosPipe = makePipeline(false, R.cosmosPL, spv_full_vert, sizeof spv_full_vert, spv_cosmos_frag, sizeof spv_cosmos_frag);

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
  bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {(uint32_t)FONT_W, (uint32_t)FONT_H, 1};
  vkCmdCopyBufferToImage(cb, sb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
  imgBarrier(cb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  vkEndCommandBuffer(cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);
  vkDestroyBuffer(R.dev, sb, 0); vkFreeMemory(R.dev, sm, 0);
  VkDescriptorImageInfo fii = {R.samp, R.fontView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = R.fontSet; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &fii;
  vkUpdateDescriptorSets(R.dev, 1, &w, 0, 0);
  if (!offscreen) createSwapchain();
}

// ---- PNG writer (stored, no compression) for the self tests ----
static uint32_t crc32buf(const uint8_t* p, size_t n) {
  static uint32_t tab[256]; static bool init = false;
  if (!init) { for (uint32_t i = 0; i < 256; i++) { uint32_t k = i; for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1; tab[i] = k; } init = true; }
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8);
  return c ^ 0xFFFFFFFFu;
}
static void be32(std::vector<uint8_t>& v, uint32_t x) { for (int s = 24; s >= 0; s -= 8) v.push_back((uint8_t)(x >> s)); }
static void pngChunk(FILE* f, const char* type, const std::vector<uint8_t>& data) {
  std::vector<uint8_t> c, td(type, type + 4), cc;
  be32(c, (uint32_t)data.size()); fwrite(c.data(), 1, 4, f);
  td.insert(td.end(), data.begin(), data.end()); fwrite(td.data(), 1, td.size(), f);
  be32(cc, crc32buf(td.data(), td.size())); fwrite(cc.data(), 1, 4, f);
}
static void writePNG(const char* path, const uint8_t* rgba, uint32_t w, uint32_t h) {
  FILE* f = fopen(path, "wb");
  if (!f) return;
  static const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr; be32(ihdr, w); be32(ihdr, h);
  for (int v : {8, 2, 0, 0, 0}) ihdr.push_back((uint8_t)v);
  pngChunk(f, "IHDR", ihdr);
  std::vector<uint8_t> raw; raw.reserve((size_t)(w * 3 + 1) * h);
  for (uint32_t y = 0; y < h; y++) {
    raw.push_back(0);
    for (uint32_t x = 0; x < w; x++) { const uint8_t* p = rgba + ((size_t)y * w + x) * 4; raw.push_back(p[0]); raw.push_back(p[1]); raw.push_back(p[2]); }
  }
  std::vector<uint8_t> z = {0x78, 0x01};
  uint32_t a = 1, b = 0;
  for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
  for (size_t pos = 0; pos < raw.size();) {
    size_t n = std::min<size_t>(65535, raw.size() - pos);
    z.push_back(pos + n >= raw.size() ? 1 : 0);
    z.push_back(n & 255); z.push_back((uint8_t)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
    z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
    pos += n;
  }
  be32(z, (b << 16) | a);
  pngChunk(f, "IDAT", z); pngChunk(f, "IEND", {});
  fclose(f);
}

static void renderFrame(const CosmosPC& pc, const char* shotPath = 0) {
  if (!R.offscreen && (R.dirty || !R.sc)) { if (!createSwapchain()) { Sleep(10); return; } }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  uint32_t idx = 0;
  if (!R.offscreen) {
    VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
    if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) { R.dirty = true; Sleep(5); return; }
  }
  vkResetFences(R.dev, 1, &f.fence);
  uint32_t nv = std::min((uint32_t)VO.size(), MAXV);
  if (nv) memcpy(f.map, VO.data(), nv * sizeof(Vtx));

  VkCommandBuffer cb = f.cb;
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  // the frame image is shared by both frames in flight, so wait for the last copy out of it
  imgBarrier(cb, R.frame, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT,
             VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
  VkViewport v = {0, 0, (float)R.ext.width, (float)R.ext.height, 0, 1};
  VkRect2D sc = {{0, 0}, R.ext};
  VkRenderingAttachmentInfo ca = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  ca.imageView = R.frameView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO};
  ri.renderArea = sc; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
  vkCmdBeginRendering(cb, &ri);
  vkCmdSetViewport(cb, 0, 1, &v); vkCmdSetScissor(cb, 0, 1, &sc);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.cosmosPipe);
  vkCmdPushConstants(cb, R.cosmosPL, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
  vkCmdDraw(cb, 3, 1, 0, 0);
  if (nv) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.shapePipe);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.shapePL, 0, 1, &R.fontSet, 0, 0);
    float res[4] = {(float)R.ext.width, (float)R.ext.height, 0, 0};
    vkCmdPushConstants(cb, R.shapePL, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res);
    VkDeviceSize off = 0;
    vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
    vkCmdDraw(cb, nv, 1, 0, 0);
  }
  vkCmdEndRendering(cb);
  imgBarrier(cb, R.frame, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkBuffer rb = 0; VkDeviceMemory rm = 0; void* rmap = 0;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_TRANSFER_BIT;
  if (R.offscreen) {
    if (shotPath) {
      makeBuffer((VkDeviceSize)R.ext.width * R.ext.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, rb, rm, &rmap);
      VkBufferImageCopy bc = {};
      bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {R.ext.width, R.ext.height, 1};
      vkCmdCopyImageToBuffer(cb, R.frame, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb, 1, &bc);
    }
  } else {
    VkImage dst = R.imgs[idx];
    imgBarrier(cb, dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkImageBlit bl = {};
    bl.srcSubresource = bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    bl.srcOffsets[1] = bl.dstOffsets[1] = {(int32_t)R.ext.width, (int32_t)R.ext.height, 1};
    vkCmdBlitImage(cb, R.frame, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST);
    imgBarrier(cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
    si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  }
  vkEndCommandBuffer(cb);
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  if (R.offscreen) {
    vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
    if (rb) { writePNG(shotPath, (const uint8_t*)rmap, R.ext.width, R.ext.height); vkDestroyBuffer(R.dev, rb, 0); vkFreeMemory(R.dev, rm, 0); }
  } else {
    VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
    pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
    VkResult r = vkQueuePresentKHR(R.q, &pi);
    if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  }
  R.fi ^= 1;
}
