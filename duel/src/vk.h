// Vulkan renderer: vulkan-1.dll loaded at runtime, Vulkan 1.3 dynamic rendering. Every frame the game refills its
// vertex lists; they are copied into one host-visible buffer and drawn as: world (lit, depth) -> glow (additive) ->
// depth clear -> view model + its glow, all into an offscreen scene image; then the colour-grading pass
// (post.frag, gPost) copies it onto the swapchain image and the 2D HUD goes on top, ungraded.
#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>

static const uint32_t spv_world_vert[] =
#include "spv/world.vert.inc"
;
static const uint32_t spv_world_frag[] =
#include "spv/world.frag.inc"
;
static const uint32_t spv_fx_frag[] =
#include "spv/fx.frag.inc"
;
static const uint32_t spv_skin_frag[] =
#include "spv/skin.frag.inc"
;
static const uint32_t spv_bsp_frag[] =
#include "spv/bsp.frag.inc"
;
static const uint32_t spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const uint32_t spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
static const uint32_t spv_post_vert[] =
#include "spv/post.vert.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;

#define VKFUNCS(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceMemoryProperties) \
  X(vkGetPhysicalDeviceProperties) \
  X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) \
  X(vkGetSwapchainImagesKHR) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) X(vkDestroyImage) \
  X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkFreeMemory) X(vkDestroyBuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) \
  X(vkCreateGraphicsPipelines) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkCreateSemaphore) \
  X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) \
  X(vkResetCommandBuffer) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdBeginRendering) \
  X(vkCmdEndRendering) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) \
  X(vkCmdPushConstants) X(vkCmdDraw) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) \
  X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCreateSampler) X(vkCreateDescriptorSetLayout) \
  X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets) \
  X(vkCmdClearAttachments) X(vkCmdBindIndexBuffer) X(vkCmdDrawIndexed)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

static const uint32_t MAXV = 400000;
static const VkFormat DEPTH_FMT = VK_FORMAT_D32_SFLOAT;

struct PushC { float vp[16]; float cam[4]; float misc[4]; float lpos[4]; float lcol[4]; };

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
  VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
  VkPipelineLayout pl;
  VkPipeline world, fx, ui, skin, bsp, bspAdd, post;
  VkPipeline worldNoZ;  // the world shader with no depth test or write (gZapBg: over the world, under the players)
  VkPipeline fxNoZ;     // the effects shader (glow blend) the same way (gZapFx: the zig-zags' beam-like lines)
  VkDescriptorSetLayout dsl;
  VkDescriptorPool dpool;
  VkDescriptorSet fontSet, skinSet = 0, mapSet = 0, postSet = 0;
  VkImage scene = 0; VkDeviceMemory sceneMem = 0; VkImageView sceneView = 0;  // the 3D frame before grading
  VkSampler nearest, linear;
  VkImage skinTex = 0; VkDeviceMemory skinMem; VkImageView skinView;
  VkImage mapTex = 0; VkDeviceMemory mapMem; VkImageView mapView;
  VkBuffer mapVb = 0, mapIb = 0; VkDeviceMemory mapVm = 0, mapIm = 0; uint32_t mapOpaque = 0, mapAdd = 0;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0;
  VkExtent2D ext = {0, 0};
  std::vector<VkImage> imgs;
  std::vector<VkImageView> views;
  std::vector<VkSemaphore> done;
  VkImage depth = 0; VkDeviceMemory depthMem = 0; VkImageView depthView = 0;
  // the view model gets its own depth buffer, so the world's survives for the outline pass (post.frag samples both)
  VkImage vmDepth = 0; VkDeviceMemory vmDepthMem = 0; VkImageView vmDepthView = 0;
  VkImage font; VkDeviceMemory fontMem; VkImageView fontView;
  struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; VkDeviceMemory vm; void* map; } fr[2];
  int fi = 0;
  bool dirty = false;
};
static Renderer R;

static void fatal(const char* m) { MessageBoxA(0, m, "duel", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
  for (uint32_t i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}

static void makeImage(uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags aspect, VkImage& img,
                      VkDeviceMemory& mem, VkImageView& view) {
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
  vi.subresourceRange = {aspect, 0, 1, 0, 1};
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

static void imgBarrier(VkCommandBuffer cb, VkImage img, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to,
                       VkAccessFlags sa, VkAccessFlags da, VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
  b.subresourceRange = {aspect, 0, 1, 0, 1};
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
  ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);  // copy-out for -shot
  ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = R.presentMode;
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
  if (R.depth) { vkDestroyImageView(R.dev, R.depthView, 0); vkDestroyImage(R.dev, R.depth, 0); vkFreeMemory(R.dev, R.depthMem, 0); }
  makeImage(e.width, e.height, DEPTH_FMT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT,
            R.depth, R.depthMem, R.depthView);
  if (R.vmDepth) { vkDestroyImageView(R.dev, R.vmDepthView, 0); vkDestroyImage(R.dev, R.vmDepth, 0); vkFreeMemory(R.dev, R.vmDepthMem, 0); }
  makeImage(e.width, e.height, DEPTH_FMT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT,
            R.vmDepth, R.vmDepthMem, R.vmDepthView);
  if (R.scene) { vkDestroyImageView(R.dev, R.sceneView, 0); vkDestroyImage(R.dev, R.scene, 0); vkFreeMemory(R.dev, R.sceneMem, 0); }
  makeImage(e.width, e.height, R.fmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
            R.scene, R.sceneMem, R.sceneView);
  if (R.postSet) {
    VkDescriptorImageInfo ii[3] = {{R.nearest, R.sceneView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL},
                                   {R.nearest, R.depthView, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL},
                                   {R.nearest, R.vmDepthView, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL}};
    VkWriteDescriptorSet w[3];
    for (int k = 0; k < 3; k++) {
      w[k] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
      w[k].dstSet = R.postSet; w[k].dstBinding = k; w[k].descriptorCount = 1;
      w[k].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[k].pImageInfo = &ii[k];
    }
    vkUpdateDescriptorSets(R.dev, 3, w, 0, 0);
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

// blend: 0 opaque, 1 additive, 2 alpha
static VkPipeline makePipeline(VkShaderModule vs, VkShaderModule fsm, bool depthTest, bool depthWrite, int blend) {
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[4] = {{0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12},
                                             {2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24}, {3, 0, VK_FORMAT_R32G32_SFLOAT, 40}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb;
  vii.vertexAttributeDescriptionCount = 4; vii.pVertexAttributeDescriptions = va;
  VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1; vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
  VkPipelineMultisampleStateCreateInfo msi = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  VkPipelineDepthStencilStateCreateInfo dss = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  dss.depthTestEnable = depthTest; dss.depthWriteEnable = depthWrite; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
  VkPipelineColorBlendAttachmentState ba = {};
  ba.colorWriteMask = 0xF;
  ba.blendEnable = blend ? VK_TRUE : VK_FALSE;
  if (blend == 1 || blend == 3) {
    // 3: premultiplied (dst x (1 - src alpha) + src): alpha 0 is purely additive like 1, alpha > 0 darkens what's
    // behind (the effects pass: glows add, player blob shadows darken)
    ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstColorBlendFactor = blend == 3 ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE;
    ba.colorBlendOp = VK_BLEND_OP_ADD;
    ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.alphaBlendOp = VK_BLEND_OP_ADD;
  } else {
    ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
    ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD;
  }
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
  VkPipelineRenderingCreateInfo rci = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
  rci.colorAttachmentCount = 1; rci.pColorAttachmentFormats = &R.fmt; rci.depthAttachmentFormat = DEPTH_FMT;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.pNext = &rci;
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pDepthStencilState = &dss; gp.pColorBlendState = &cb;
  gp.pDynamicState = &ds; gp.layout = R.pl;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &p));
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
  app.pApplicationName = "duel"; app.apiVersion = VK_API_VERSION_1_3;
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
  // lowest latency present mode we can get: mailbox, then immediate, then plain vsync
  uint32_t pmn = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, 0);
  std::vector<VkPresentModeKHR> pms(pmn); vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &pmn, pms.data());
  bool hasMail = false, hasImm = false;
  for (auto m : pms) { if (m == VK_PRESENT_MODE_MAILBOX_KHR) hasMail = true; if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) hasImm = true; }
  R.presentMode = hasMail ? VK_PRESENT_MODE_MAILBOX_KHR : hasImm ? VK_PRESENT_MODE_IMMEDIATE_KHR : VK_PRESENT_MODE_FIFO_KHR;

  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = smi.minFilter = VK_FILTER_NEAREST; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; smi.maxLod = 0;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.nearest));
  // binding 0: the texture every pass samples; 1 and 2 only the post pass uses (world depth, view-model depth)
  VkDescriptorSetLayoutBinding lb[3] = {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0},
                                        {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0},
                                        {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}};
  VkDescriptorSetLayoutCreateInfo dli = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dli.bindingCount = 3; dli.pBindings = lb;
  VKC(vkCreateDescriptorSetLayout(R.dev, &dli, 0, &R.dsl));
  smi.magFilter = smi.minFilter = VK_FILTER_LINEAR; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; smi.maxLod = 16;
  smi.anisotropyEnable = VK_FALSE;
  // repeat, not clamp: Q3 surfaces tile their textures (st well outside 0..1); clamping smeared the edge texels
  // across whole faces. Lightmap lookups clamp themselves in bsp.frag.
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  VKC(vkCreateSampler(R.dev, &smi, 0, &R.linear));
  VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 12};
  VkDescriptorPoolCreateInfo dpi = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = 4; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
  VKC(vkCreateDescriptorPool(R.dev, &dpi, 0, &R.dpool));
  VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dai.descriptorPool = R.dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
  VKC(vkAllocateDescriptorSets(R.dev, &dai, &R.fontSet));
  VKC(vkAllocateDescriptorSets(R.dev, &dai, &R.postSet));  // filled in by createSwapchain (the scene image)

  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushC)};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl;
  pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.pl));
  VkShaderModule wv = shaderModule(spv_world_vert, sizeof spv_world_vert), wf = shaderModule(spv_world_frag, sizeof spv_world_frag);
  VkShaderModule ff = shaderModule(spv_fx_frag, sizeof spv_fx_frag);
  VkShaderModule sf = shaderModule(spv_skin_frag, sizeof spv_skin_frag);
  VkShaderModule uv = shaderModule(spv_ui_vert, sizeof spv_ui_vert), uf = shaderModule(spv_ui_frag, sizeof spv_ui_frag);
  R.world = makePipeline(wv, wf, true, true, 0);
  R.worldNoZ = makePipeline(wv, wf, false, false, 0);
  R.fx = makePipeline(wv, ff, true, false, 3);
  R.fxNoZ = makePipeline(wv, ff, false, false, 3);
  R.ui = makePipeline(uv, uf, false, false, 2);
  R.skin = makePipeline(wv, sf, true, true, 0);
  vkDestroyShaderModule(R.dev, sf, 0);
  VkShaderModule bf = shaderModule(spv_bsp_frag, sizeof spv_bsp_frag);
  R.bsp = makePipeline(wv, bf, true, true, 0);
  R.bspAdd = makePipeline(wv, bf, true, false, 1);
  vkDestroyShaderModule(R.dev, bf, 0);
  VkShaderModule pvs = shaderModule(spv_post_vert, sizeof spv_post_vert), pfs = shaderModule(spv_post_frag, sizeof spv_post_frag);
  R.post = makePipeline(pvs, pfs, false, false, 0);
  vkDestroyShaderModule(R.dev, pvs, 0); vkDestroyShaderModule(R.dev, pfs, 0);
  vkDestroyShaderModule(R.dev, wv, 0); vkDestroyShaderModule(R.dev, wf, 0); vkDestroyShaderModule(R.dev, ff, 0);
  vkDestroyShaderModule(R.dev, uv, 0); vkDestroyShaderModule(R.dev, uf, 0);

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

  makeImage(FONT_W, FONT_H, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT,
            R.font, R.fontMem, R.fontView);
  VkBuffer sb; VkDeviceMemory sm; void* smap;
  makeBuffer(FONT_W * FONT_H, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &smap);
  memcpy(smap, g_fontPix.data(), FONT_W * FONT_H);
  VkCommandBuffer cb = R.fr[0].cb;
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  imgBarrier(cb, R.font, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkBufferImageCopy bc = {};
  bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {FONT_W, FONT_H, 1};
  vkCmdCopyBufferToImage(cb, sb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
  imgBarrier(cb, R.font, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  vkEndCommandBuffer(cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);

  // glyphs are drawn one texel per pixel, so nearest sampling keeps them exactly as GDI rasterised them
  VkDescriptorImageInfo fii = {R.nearest, R.fontView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  w.dstSet = R.fontSet; w.dstBinding = 0; w.descriptorCount = 1;
  w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &fii;
  vkUpdateDescriptorSets(R.dev, 1, &w, 0, 0);

  createSwapchain();
}

// an RGBA8 texture (or texture array when array = true) with its whole mip chain: levels[i] holds mip i of every
// layer back to back. Returns a descriptor set that samples it with the linear, repeating sampler.
static VkDescriptorSet uploadTexture(uint32_t w, uint32_t h, uint32_t layers, bool array, const std::vector<std::vector<uint8_t>>& levels,
                                     VkImage& img, VkDeviceMemory& mem, VkImageView& view, VkDescriptorSet reuse = 0) {
  uint32_t nl = (uint32_t)levels.size();
  VkImageCreateInfo ic = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ic.imageType = VK_IMAGE_TYPE_2D; ic.format = VK_FORMAT_R8G8B8A8_UNORM; ic.extent = {w, h, 1}; ic.mipLevels = nl;
  ic.arrayLayers = layers; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_OPTIMAL;
  ic.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  VKC(vkCreateImage(R.dev, &ic, 0, &img));
  VkMemoryRequirements mr; vkGetImageMemoryRequirements(R.dev, img, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(R.dev, &ai, 0, &mem));
  VKC(vkBindImageMemory(R.dev, img, mem, 0));
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = img; vi.viewType = array ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = VK_FORMAT_R8G8B8A8_UNORM;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, nl, 0, layers};
  VKC(vkCreateImageView(R.dev, &vi, 0, &view));
  size_t total = 0;
  for (auto& l : levels) total += l.size();
  VkBuffer sb; VkDeviceMemory sm; void* smap;
  makeBuffer(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &smap);
  std::vector<VkBufferImageCopy> regions(nl);
  size_t off = 0;
  for (uint32_t i = 0; i < nl; i++) {
    memcpy((uint8_t*)smap + off, levels[i].data(), levels[i].size());
    VkBufferImageCopy& bc = regions[i];
    bc = {};
    bc.bufferOffset = off;
    bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, i, 0, layers};
    bc.imageExtent = {w >> i ? w >> i : 1, h >> i ? h >> i : 1, 1};
    off += levels[i].size();
  }
  VkCommandBuffer cb = R.fr[0].cb;
  vkDeviceWaitIdle(R.dev);  // (a level loaded mid-game: frame 0's command buffer may still be in flight)
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  b.srcAccessMask = 0; b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
  b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, nl, 0, layers};
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
  vkCmdCopyBufferToImage(cb, sb, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nl, regions.data());
  b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b);
  vkEndCommandBuffer(cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);
  vkDestroyBuffer(R.dev, sb, 0); vkFreeMemory(R.dev, sm, 0);
  VkDescriptorSet set = reuse;
  if (!set) {
    VkDescriptorSetAllocateInfo dai = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = R.dpool; dai.descriptorSetCount = 1; dai.pSetLayouts = &R.dsl;
    VKC(vkAllocateDescriptorSets(R.dev, &dai, &set));
  }
  VkDescriptorImageInfo ii = {R.linear, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet wd = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  wd.dstSet = set; wd.dstBinding = 0; wd.descriptorCount = 1;
  wd.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd.pImageInfo = &ii;
  vkUpdateDescriptorSets(R.dev, 1, &wd, 0, 0);
  return set;
}
static void rendererSkinTexture(uint32_t w, uint32_t h, uint32_t layers, const std::vector<std::vector<uint8_t>>& levels) {
  R.skinSet = uploadTexture(w, h, layers, true, levels, R.skinTex, R.skinMem, R.skinView);
}
static void rendererMapTexture(uint32_t w, uint32_t h, uint32_t layers, const std::vector<std::vector<uint8_t>>& levels) {
  // (another level: the old texture goes, its descriptor set is pointed at the new one)
  if (R.mapTex) { vkDeviceWaitIdle(R.dev); vkDestroyImageView(R.dev, R.mapView, 0); vkDestroyImage(R.dev, R.mapTex, 0); vkFreeMemory(R.dev, R.mapMem, 0); }
  R.mapSet = uploadTexture(w, h, layers, true, levels, R.mapTex, R.mapMem, R.mapView, R.mapSet);
}
// the map's vertex buffer stays mapped (host visible) so flat colours can be rewritten in place
static Vtx* gMapVtxMapped = nullptr;
static Vtx* rendererMapVerts() { return gMapVtxMapped; }
static void rendererWaitIdle() { if (R.dev) vkDeviceWaitIdle(R.dev); }
// the map's static geometry: indices [0, nOpaque) are solid, the next nAdd are additive (beams)
static void rendererMapMesh(const Vtx* v, uint32_t nv, const uint32_t* idx, uint32_t nOpaque, uint32_t nAdd) {
  void* p;
  if (R.mapVb) {
    vkDeviceWaitIdle(R.dev);
    vkDestroyBuffer(R.dev, R.mapVb, 0); vkFreeMemory(R.dev, R.mapVm, 0);
    vkDestroyBuffer(R.dev, R.mapIb, 0); vkFreeMemory(R.dev, R.mapIm, 0);
    R.mapVb = R.mapIb = 0; gMapVtxMapped = nullptr;
  }
  makeBuffer(sizeof(Vtx) * nv, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, R.mapVb, R.mapVm, &p);
  memcpy(p, v, sizeof(Vtx) * nv);
  gMapVtxMapped = (Vtx*)p;
  makeBuffer(4 * (size_t)(nOpaque + nAdd) + 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, R.mapIb, R.mapIm, &p);
  memcpy(p, idx, 4 * (size_t)(nOpaque + nAdd));
  R.mapOpaque = nOpaque; R.mapAdd = nAdd;
}

// -shot: when set, the next frame is copied into *gGrabOut as RGBA (then it's cleared)
static std::vector<uint8_t>* gGrabOut = nullptr;
static uint32_t gGrabW = 0, gGrabH = 0;
// the background behind everything (the distance fog colour)
static float gClearCol[3] = {0.72f, 0.74f, 0.78f};
// colour grading constants for post.frag (see there); the defaults leave the image untouched
static float gPost[32] = {1, 1, 1, 0,  1, 1, 1, 0,  1, 1, 0, 0,  0.5f, 0.5f, 0.5f, 0,  0.5f, 0.5f, 0.5f, 0};
// the font atlas again, after font.h rasterised a new text size into it (waits for the GPU; only happens when a
// size is first used)
static void fontReupload() {
  static VkBuffer sb = 0; static VkDeviceMemory sm; static void* smap; static VkCommandBuffer ucb;
  if (!sb) {
    makeBuffer((VkDeviceSize)FONT_W * FONT_H, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &smap);
    VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
    VKC(vkAllocateCommandBuffers(R.dev, &cai, &ucb));
  }
  vkDeviceWaitIdle(R.dev);
  memcpy(smap, g_fontPix.data(), (size_t)FONT_W * FONT_H);
  vkResetCommandBuffer(ucb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(ucb, &bi);
  imgBarrier(ucb, R.font, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
             VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkBufferImageCopy bc = {};
  bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {FONT_W, FONT_H, 1};
  vkCmdCopyBufferToImage(ucb, sb, R.font, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
  imgBarrier(ucb, R.font, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  vkEndCommandBuffer(ucb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &ucb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);
  gFontDirty = false;
}

// world = camera push constants for the scene, vm = the same for the view model (narrower fov)
static void renderFrame(const PushC& world, const PushC& vm) {
  if (gFontDirty) fontReupload();
  if (R.dirty || !R.sc) { if (!createSwapchain()) return; }
  auto& f = R.fr[R.fi];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  uint32_t idx;
  VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
  if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
  if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
  vkResetFences(R.dev, 1, &f.fence);

  std::vector<Vtx>* lists[9] = {&gW, &gFx, &gVm, &gVmFx, &gUi, &gSk, &gTop, &gZapBg, &gZapFx};
  uint32_t first[9], count[9], at = 0;
  for (int i = 0; i < 9; i++) {
    uint32_t n = (uint32_t)lists[i]->size();
    if (at + n > MAXV) n = (MAXV - at) / 3 * 3;
    first[i] = at; count[i] = n;
    if (n) memcpy((Vtx*)f.map + at, lists[i]->data(), n * sizeof(Vtx));
    at += n;
  }

  VkCommandBuffer cb = f.cb;
  vkResetCommandBuffer(cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  VkImage dst = R.imgs[idx];
  imgBarrier(cb, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0,
             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
  imgBarrier(cb, R.scene, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
             VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
  imgBarrier(cb, R.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
             VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT);
  VkRenderingAttachmentInfo ca = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  ca.imageView = R.sceneView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
  ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  ca.clearValue.color = {{gClearCol[0], gClearCol[1], gClearCol[2], 1}};
  VkRenderingAttachmentInfo da = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
  da.imageView = R.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
  da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  da.clearValue.depthStencil = {1.0f, 0};
  VkRect2D full = {{0, 0}, R.ext};
  VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO};
  ri.renderArea = full; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
  vkCmdBeginRendering(cb, &ri);
  VkViewport v = {0, 0, (float)R.ext.width, (float)R.ext.height, 0, 1};
  vkCmdSetViewport(cb, 0, 1, &v);
  vkCmdSetScissor(cb, 0, 1, &full);
  VkDeviceSize off = 0;
  vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  const VkShaderStageFlags PS = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

  vkCmdPushConstants(cb, R.pl, PS, 0, sizeof(PushC), &world);
  bool map = R.mapSet && R.mapOpaque;
  if (map) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.bsp);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.mapSet, 0, 0);
    vkCmdBindVertexBuffers(cb, 0, 1, &R.mapVb, &off);
    vkCmdBindIndexBuffer(cb, R.mapIb, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, R.mapOpaque, 1, 0, 0, 0);
    vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  }
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.world);
  if (count[0]) vkCmdDraw(cb, count[0], 1, first[0], 0);
  auto drawMapAdd = [&]() {
    if (!(map && R.mapAdd)) return;
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.bspAdd);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.mapSet, 0, 0);
    vkCmdBindVertexBuffers(cb, 0, 1, &R.mapVb, &off);
    vkCmdBindIndexBuffer(cb, R.mapIb, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, R.mapAdd, 1, R.mapOpaque, 0, 0);
    vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  };
  bool zapLists = count[7] || count[8];
  if (zapLists) {
    // the shaft's zig-zag rings: painted over the whole world (its glowing surfaces too, so those come first this
    // frame) in list order with no depth test, so the player models drawn next (depth-tested against the world
    // only) always come out in front of them. The fill (solid) first, then the lines, glowing like the beam.
    drawMapAdd();
    if (count[7]) {
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.worldNoZ);
      vkCmdDraw(cb, count[7], 1, first[7], 0);
    }
    if (count[8]) {
      vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.fxNoZ);
      if (R.skinSet) vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.skinSet, 0, 0);
      vkCmdDraw(cb, count[8], 1, first[8], 0);
      vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
    }
  }
  if (count[5] && R.skinSet) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.skin);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.skinSet, 0, 0);
    vkCmdDraw(cb, count[5], 1, first[5], 0);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  }
  if (!zapLists) drawMapAdd();
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.fx);
  // effects sample the skin texture array (its layer 3 holds the blood splats)
  if (R.skinSet) vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.skinSet, 0, 0);
  if (count[1]) vkCmdDraw(cb, count[1], 1, first[1], 0);
  vkCmdEndRendering(cb);
  // the view model, over the same scene image but with its own (cleared) depth buffer: the world's depth is kept
  // for the outline pass
  imgBarrier(cb, R.vmDepth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
             VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT);
  ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
  da.imageView = R.vmDepthView; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  vkCmdBeginRendering(cb, &ri);
  vkCmdSetViewport(cb, 0, 1, &v);
  vkCmdSetScissor(cb, 0, 1, &full);
  vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  if (count[6]) {
    // over everything: world camera, tested only against itself (this pass's depth starts cleared), then that
    // depth is cleared again so the view model doesn't sort against it
    vkCmdPushConstants(cb, R.pl, PS, 0, sizeof(PushC), &world);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.world);
    vkCmdDraw(cb, count[6], 1, first[6], 0);
    VkClearAttachment cl = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, {}};
    cl.clearValue.depthStencil = {1.0f, 0};
    VkClearRect cr = {full, 0, 1};
    vkCmdClearAttachments(cb, 1, &cl, 1, &cr);
  }
  if (count[2] || count[3]) {
    vkCmdPushConstants(cb, R.pl, PS, 0, sizeof(PushC), &vm);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.world);
    if (count[2]) vkCmdDraw(cb, count[2], 1, first[2], 0);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.fx);
    if (R.skinSet) vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.skinSet, 0, 0);
    if (count[3]) vkCmdDraw(cb, count[3], 1, first[3], 0);
  }
  vkCmdEndRendering(cb);
  // both depth buffers become readable by the post pass
  VkImage depths[2] = {R.depth, R.vmDepth};
  for (VkImage di : depths)
    imgBarrier(cb, di, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
               VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
               VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT);
  // colour grading: the scene image, graded, onto the swapchain image; the HUD follows in the same pass
  imgBarrier(cb, R.scene, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
             VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
  ca.imageView = R.views[idx]; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  // a read-only depth attachment (nothing here tests or writes depth) while the post shader samples it
  da.imageView = R.vmDepthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
  da.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_NONE;
  vkCmdBeginRendering(cb, &ri);
  vkCmdSetViewport(cb, 0, 1, &v);
  vkCmdSetScissor(cb, 0, 1, &full);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.post);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.postSet, 0, 0);
  vkCmdPushConstants(cb, R.pl, PS, 0, sizeof(PushC), gPost);
  vkCmdDraw(cb, 3, 1, 0, 0);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.fontSet, 0, 0);
  PushC up = {};
  up.misc[0] = (float)R.ext.width; up.misc[1] = (float)R.ext.height;
  up.misc[2] = gHudGrain;  // (ui.frag: the menu's film grain mixed into every HUD element, this strong)
  vkCmdPushConstants(cb, R.pl, PS, 0, sizeof(PushC), &up);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.ui);
  if (count[4]) vkCmdDraw(cb, count[4], 1, first[4], 0);
  vkCmdEndRendering(cb);
  // -shot: copy the finished frame into a host buffer (read back after the submit below)
  static VkBuffer grabB = 0; static VkDeviceMemory grabM = 0; static void* grabP = 0;
  bool grab = gGrabOut != nullptr;
  if (grab) {
    if (!grabB) makeBuffer((VkDeviceSize)R.ext.width * R.ext.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, grabB, grabM, &grabP);
    imgBarrier(cb, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
               VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy bc = {};
    bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {R.ext.width, R.ext.height, 1};
    vkCmdCopyImageToBuffer(cb, dst, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, grabB, 1, &bc);
    imgBarrier(cb, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_TRANSFER_READ_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
  } else {
    imgBarrier(cb, dst, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
  }
  vkEndCommandBuffer(cb);

  VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &ws;
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx];
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  if (grab) {
    vkQueueWaitIdle(R.q);
    gGrabW = R.ext.width; gGrabH = R.ext.height;
    gGrabOut->resize((size_t)gGrabW * gGrabH * 4);
    const uint8_t* s = (const uint8_t*)grabP;
    bool bgr = R.fmt == VK_FORMAT_B8G8R8A8_UNORM || R.fmt == VK_FORMAT_B8G8R8A8_SRGB;
    for (size_t i = 0; i < gGrabOut->size(); i += 4) {
      (*gGrabOut)[i] = s[i + (bgr ? 2 : 0)]; (*gGrabOut)[i + 1] = s[i + 1]; (*gGrabOut)[i + 2] = s[i + (bgr ? 0 : 2)]; (*gGrabOut)[i + 3] = 255;
    }
    gGrabOut = nullptr;
  }
  VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
  pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx];
  pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
  r = vkQueuePresentKHR(R.q, &pi);
  if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
  R.fi ^= 1;
}
