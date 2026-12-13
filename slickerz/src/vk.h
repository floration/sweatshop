// Minimal Vulkan renderer: vulkan-1.dll loaded at runtime, one pipeline drawing coloured triangles into a native
// half-window-sized offscreen image (palette-quantised and dithered in the fragment shader), then a nearest-neighbour
// 2x blit to the window, so every pixel is exactly 2x2 screen pixels at any resolution.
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
  X(vkGetSwapchainImagesKHR) X(vkCreateImageView) X(vkCreateImage) \
  X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateRenderPass) X(vkCreateFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) \
  X(vkCreateGraphicsPipelines) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkCreateSemaphore) \
  X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) \
  X(vkResetCommandBuffer) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdBeginRenderPass) \
  X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) \
  X(vkCmdPushConstants) X(vkCmdDraw) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkDeviceWaitIdle) X(vkCreateBuffer) \
  X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCmdPipelineBarrier) X(vkCmdClearColorImage) X(vkCmdBlitImage) \
  X(vkDestroyImage) X(vkDestroyImageView) X(vkDestroyFramebuffer) X(vkFreeMemory)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

// The offscreen target is always half the window, so every rendered pixel is a 2x2 block on screen.
static uint32_t g_offW = 0, g_offH = 0;
static const int MAXV = 900000;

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
  VkRenderPass rp;
  VkPipelineLayout pl;
  VkPipeline pipe;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0;
  VkExtent2D ext = {0, 0};
  std::vector<VkImage> imgs;
  std::vector<VkSemaphore> done;
  VkImage off; VkDeviceMemory offMem; VkImageView offView; VkFramebuffer offFb;
  struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; VkDeviceMemory vm; void* map; } fr[2];
  int fi = 0;
  bool dirty = false;
};
static Renderer R;

static void fatal(const char* m) { MessageBoxA(0, m, "slickerz", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
  for (uint32_t i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}

static void ensureOffscreen(uint32_t w, uint32_t h) {
  if (w < 1) w = 1;
  if (h < 1) h = 1;
  if (w == g_offW && h == g_offH) return;
  vkDeviceWaitIdle(R.dev);
  if (g_offW) {
    vkDestroyFramebuffer(R.dev, R.offFb, 0); vkDestroyImageView(R.dev, R.offView, 0);
    vkDestroyImage(R.dev, R.off, 0); vkFreeMemory(R.dev, R.offMem, 0);
  }
  g_offW = w; g_offH = h;
  VkImageCreateInfo ic = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ic.imageType = VK_IMAGE_TYPE_2D; ic.format = R.fmt; ic.extent = {w, h, 1}; ic.mipLevels = 1;
  ic.arrayLayers = 1; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_OPTIMAL;
  ic.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  VKC(vkCreateImage(R.dev, &ic, 0, &R.off));
  VkMemoryRequirements imr; vkGetImageMemoryRequirements(R.dev, R.off, &imr);
  VkMemoryAllocateInfo iai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  iai.allocationSize = imr.size; iai.memoryTypeIndex = memType(imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(R.dev, &iai, 0, &R.offMem));
  VKC(vkBindImageMemory(R.dev, R.off, R.offMem, 0));
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = R.off; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = R.fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VKC(vkCreateImageView(R.dev, &vi, 0, &R.offView));
  VkFramebufferCreateInfo fc = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
  fc.renderPass = R.rp; fc.attachmentCount = 1; fc.pAttachments = &R.offView;
  fc.width = w; fc.height = h; fc.layers = 1;
  VKC(vkCreateFramebuffer(R.dev, &fc, 0, &R.offFb));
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
  ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
  ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
  VkSwapchainKHR ns;
  VKC(vkCreateSwapchainKHR(R.dev, &ci, 0, &ns));
  for (auto s : R.done) vkDestroySemaphore(R.dev, s, 0);
  R.done.clear();
  if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
  R.sc = ns; R.ext = e;
  uint32_t cnt = 0;
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, 0);
  R.imgs.resize(cnt);
  vkGetSwapchainImagesKHR(R.dev, R.sc, &cnt, R.imgs.data());
  for (uint32_t i = 0; i < cnt; i++) {
    VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkSemaphore s; VKC(vkCreateSemaphore(R.dev, &si, 0, &s)); R.done.push_back(s);
  }
  R.dirty = false;
  ensureOffscreen(e.width / 2, e.height / 2);
  return true;
}

static VkShaderModule shaderModule(const uint32_t* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}

static void rendererInit(HINSTANCE hi, HWND hwnd) {
  R.hwnd = hwnd;
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "slickerz"; app.apiVersion = VK_API_VERSION_1_3;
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
  // glslc turns `discard` into OpDemoteToHelperInvocation for Vulkan 1.3; that feature is core but must be enabled.
  VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
  f13.shaderDemoteToHelperInvocation = VK_TRUE;
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.pNext = &f13;
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
  VKC(vkCreateDevice(R.pd, &dci, 0, &R.dev));
  vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);

  uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0);
  std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
  R.fmt = fs[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : fs[0].format;
  for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }

  // (the half-window offscreen target itself is made in ensureOffscreen, from createSwapchain)
  VkAttachmentDescription ad = {};
  ad.format = R.fmt; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  ad.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
  VkAttachmentReference c0 = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sp = {};
  sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sp.colorAttachmentCount = 1; sp.pColorAttachments = &c0;
  VkSubpassDependency dep[2] = {};
  dep[0].srcSubpass = VK_SUBPASS_EXTERNAL; dep[0].dstSubpass = 0;
  dep[0].srcStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  dep[0].srcAccessMask = 0; dep[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].srcSubpass = 0; dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  dep[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
  dep[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; dep[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
  VkRenderPassCreateInfo rpi = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.subpassCount = 1; rpi.pSubpasses = &sp;
  rpi.dependencyCount = 2; rpi.pDependencies = dep;
  VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rp));

  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 16};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.pl));

  VkShaderModule vs = shaderModule(spv_flat_vert, sizeof(spv_flat_vert));
  VkShaderModule fsm = shaderModule(spv_flat_frag, sizeof(spv_flat_frag));
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[2] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 8}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb;
  vii.vertexAttributeDescriptionCount = 2; vii.pVertexAttributeDescriptions = va;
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
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb; gp.pDynamicState = &ds;
  gp.layout = R.pl; gp.renderPass = R.rp;
  VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &R.pipe));
  vkDestroyShaderModule(R.dev, vs, 0); vkDestroyShaderModule(R.dev, fsm, 0);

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
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = sizeof(Vtx) * MAXV; bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    VKC(vkCreateBuffer(R.dev, &bi, 0, &f.vb));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, f.vb, &mr);
    VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VKC(vkAllocateMemory(R.dev, &ai, 0, &f.vm));
    VKC(vkBindBufferMemory(R.dev, f.vb, f.vm, 0));
    VKC(vkMapMemory(R.dev, f.vm, 0, VK_WHOLE_SIZE, 0, &f.map));
  }
  createSwapchain();
}

// Make sure the swapchain and the half-window target match the window before the frame is built.
static bool rendererPrepare() {
  if (R.dirty || !R.sc) return createSwapchain();
  return true;
}

static void imgBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da,
                       VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
  b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &b);
}

static void renderFrame() {
  if (R.dirty || !R.sc) { if (!createSwapchain()) return; }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  uint32_t idx;
  VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
  vkResetFences(R.dev, 1, &f.fence);
  uint32_t nv = (uint32_t)V.size();
  if (nv > (uint32_t)MAXV) nv = MAXV - MAXV % 3;
  if (nv) memcpy(f.map, V.data(), nv * sizeof(Vtx));

  vkResetCommandBuffer(f.cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(f.cb, &bi);
  VkClearValue cv = {};
  VkRenderPassBeginInfo rbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  const float VW = (float)g_offW, VH = (float)g_offH;
  rbi.renderPass = R.rp; rbi.framebuffer = R.offFb; rbi.renderArea = {{0, 0}, {g_offW, g_offH}};
  rbi.clearValueCount = 1; rbi.pClearValues = &cv;
  vkCmdBeginRenderPass(f.cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
  VkViewport v = {0, 0, VW, VH, 0, 1};
  VkRect2D sc = {{0, 0}, {g_offW, g_offH}};
  vkCmdSetViewport(f.cb, 0, 1, &v);
  vkCmdSetScissor(f.cb, 0, 1, &sc);
  vkCmdBindPipeline(f.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pipe);
  float pc[4] = {VW, VH, 0, 0};
  vkCmdPushConstants(f.cb, R.pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, pc);
  VkDeviceSize off = 0;
  vkCmdBindVertexBuffers(f.cb, 0, 1, &f.vb, &off);
  if (nv) vkCmdDraw(f.cb, nv, 1, 0, 0);
  vkCmdEndRenderPass(f.cb);

  // Clear the window black and blit the native image up with nearest filtering.
  VkImage dst = R.imgs[idx];
  imgBarrier(f.cb, dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkClearColorValue black = {};
  VkImageSubresourceRange rng = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdClearColorImage(f.cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &rng);
  imgBarrier(f.cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  float ox = 0, oy = 0, s = 2;
  VkImageBlit bl = {};
  bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  bl.srcOffsets[1] = {(int32_t)VW, (int32_t)VH, 1};
  bl.dstSubresource = bl.srcSubresource;
  int32_t x0 = (int32_t)ox, y0 = (int32_t)oy, x1 = x0 + (int32_t)(VW * s), y1 = y0 + (int32_t)(VH * s);
  if (x0 < 0) x0 = 0;
  if (y0 < 0) y0 = 0;
  if (x1 > (int32_t)R.ext.width) x1 = R.ext.width;
  if (y1 > (int32_t)R.ext.height) y1 = R.ext.height;
  bl.dstOffsets[0] = {x0, y0, 0}; bl.dstOffsets[1] = {x1, y1, 1};
  if (x1 > x0 && y1 > y0)
    vkCmdBlitImage(f.cb, R.off, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST);
  imgBarrier(f.cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, 0,
             VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
  vkEndCommandBuffer(f.cb);

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_TRANSFER_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &f.cb;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(R.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi ^= 1;
}
