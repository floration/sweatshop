// Vulkan renderer: vulkan-1.dll loaded at runtime, one textured-sprite pipeline drawing into a native 640x360
// offscreen image, then a nearest-neighbour blit to the window at the largest whole-number scale that fits.
// All art lives in one mipmapped RGBA atlas; the shader picks the mip from screen derivatives, so a 128x64 tile
// drawn 64 px wide samples the 2x2 box-filtered level instead of aliasing.
#pragma once
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "shaders_spv.h"

#define VKFUNCS(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) \
  X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) \
  X(vkGetSwapchainImagesKHR) X(vkCreateImageView) X(vkCreateImage) \
  X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateRenderPass) X(vkCreateFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) \
  X(vkCreateGraphicsPipelines) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkFreeCommandBuffers) X(vkCreateSemaphore) \
  X(vkDestroySemaphore) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) \
  X(vkResetCommandBuffer) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCmdBeginRenderPass) \
  X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) \
  X(vkCmdPushConstants) X(vkCmdDraw) X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkCreateBuffer) \
  X(vkDestroyBuffer) X(vkFreeMemory) X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCmdPipelineBarrier) X(vkCmdClearColorImage) X(vkCmdBlitImage) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) \
  X(vkCreateSampler) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) \
  X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL)

static const int VW = 640, VH = 360;
static const int MAXV = 600000;
static const int ATLAS = 2048, ATLAS_MIPS = 5;

struct Vtx { float x, y, u, v; uint32_t col; float mode; };  // mode 1 = always sample mip 0 (UI, minimap)
static std::vector<Vtx> V;

struct Renderer {
  HWND hwnd;
  bool headless = false;
  VkInstance inst;
  VkSurfaceKHR surf = 0;
  VkPhysicalDevice pd;
  VkDevice dev;
  VkQueue q;
  uint32_t qf;
  VkPhysicalDeviceMemoryProperties mp;
  VkFormat fmt = VK_FORMAT_B8G8R8A8_UNORM;
  VkRenderPass rp;
  VkPipelineLayout pl;
  VkPipeline pipe;
  VkCommandPool pool;
  VkSwapchainKHR sc = 0;
  VkExtent2D ext = {0, 0};
  std::vector<VkImage> imgs;
  std::vector<VkSemaphore> done;
  VkImage off; VkDeviceMemory offMem; VkImageView offView; VkFramebuffer offFb;
  VkImage tex; VkDeviceMemory texMem; VkImageView texView; VkSampler samp;
  VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds;
  VkBuffer rbBuf; VkDeviceMemory rbMem; void* rbMap = 0;  // screenshot readback
  struct Frame { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; VkDeviceMemory vm; void* map; } fr[2];
  int fi = 0;
  bool dirty = false;
};
static Renderer R;

static void fatal(const char* m) { MessageBoxA(0, m, "rts", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static uint32_t memType(uint32_t bits, VkMemoryPropertyFlags want) {
  for (uint32_t i = 0; i < R.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (R.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}

static void makeBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer& b, VkDeviceMemory& m, void** map) {
  VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bi.size = size; bi.usage = usage;
  VKC(vkCreateBuffer(R.dev, &bi, 0, &b));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, b, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size;
  ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
  VKC(vkAllocateMemory(R.dev, &ai, 0, &m));
  VKC(vkBindBufferMemory(R.dev, b, m, 0));
  VKC(vkMapMemory(R.dev, m, 0, VK_WHOLE_SIZE, 0, map));
}

static bool createSwapchain() {
  if (R.headless) return true;
  vkDeviceWaitIdle(R.dev);
  VkSurfaceCapabilitiesKHR caps;
  VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps));
  VkExtent2D e = caps.currentExtent;
  if (e.width == 0xFFFFFFFF) {
    RECT rc; GetClientRect(R.hwnd, &rc);
    e.width = rc.right - rc.left; e.height = rc.bottom - rc.top;
  }
  if (e.width == 0 || e.height == 0) return false;
  // low latency: mailbox (newest frame wins at vblank, no queue of stale frames) when the driver has it
  VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
  {
    uint32_t nm = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &nm, 0);
    std::vector<VkPresentModeKHR> modes(nm); vkGetPhysicalDeviceSurfacePresentModesKHR(R.pd, R.surf, &nm, modes.data());
    for (auto m : modes) if (m == VK_PRESENT_MODE_MAILBOX_KHR) pm = m;
  }
  uint32_t n = pm == VK_PRESENT_MODE_MAILBOX_KHR ? caps.minImageCount + 1 : caps.minImageCount;
  if (n < 2) n = 2;
  if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
  VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
  if (!(caps.supportedCompositeAlpha & ca)) {
    for (uint32_t b = 1; b; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
  }
  VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt;
  ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e; ci.imageArrayLayers = 1;
  ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
  ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = pm;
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
  return true;
}

static VkShaderModule shaderModule(const uint32_t* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(R.dev, &ci, 0, &m));
  return m;
}

static void imgBarrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da,
                       VkPipelineStageFlags ss, VkPipelineStageFlags ds, uint32_t mips = 1) {
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
  b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, 1};
  vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &b);
}

static VkCommandBuffer oneShotBegin() {
  VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  cai.commandPool = R.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
  VkCommandBuffer cb; VKC(vkAllocateCommandBuffers(R.dev, &cai, &cb));
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(cb, &bi);
  return cb;
}
static void oneShotEnd(VkCommandBuffer cb) {
  vkEndCommandBuffer(cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(R.q, 1, &si, 0));
  vkQueueWaitIdle(R.q);
  vkFreeCommandBuffers(R.dev, R.pool, 1, &cb);
}

// Uploads the whole atlas (all mip levels). mips[l] is (ATLAS>>l)^2 pixels.
static void uploadAtlas(const std::vector<std::vector<u32>>& mips) {
  vkDeviceWaitIdle(R.dev);
  VkDeviceSize total = 0;
  for (auto& m : mips) total += m.size() * 4;
  VkBuffer sb; VkDeviceMemory sm; void* map;
  makeBuffer(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &map);
  std::vector<VkBufferImageCopy> regs;
  VkDeviceSize o = 0;
  for (size_t l = 0; l < mips.size(); l++) {
    memcpy((u8*)map + o, mips[l].data(), mips[l].size() * 4);
    VkBufferImageCopy r = {};
    r.bufferOffset = o; r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, (uint32_t)l, 0, 1};
    r.imageExtent = {(uint32_t)(ATLAS >> l), (uint32_t)(ATLAS >> l), 1};
    regs.push_back(r);
    o += mips[l].size() * 4;
  }
  VkCommandBuffer cb = oneShotBegin();
  imgBarrier(cb, R.tex, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, ATLAS_MIPS);
  vkCmdCopyBufferToImage(cb, sb, R.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (uint32_t)regs.size(), regs.data());
  imgBarrier(cb, R.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, ATLAS_MIPS);
  oneShotEnd(cb);
  vkDestroyBuffer(R.dev, sb, 0); vkFreeMemory(R.dev, sm, 0);
}

// Replaces one rectangle of mip 0 (the minimap picture after a new map is made).
static void uploadRegion(int x, int y, int w, int h, const u32* px) {
  vkDeviceWaitIdle(R.dev);
  VkBuffer sb; VkDeviceMemory sm; void* map;
  makeBuffer((VkDeviceSize)w * h * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, sb, sm, &map);
  memcpy(map, px, (size_t)w * h * 4);
  VkBufferImageCopy r = {};
  r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  r.imageOffset = {x, y, 0}; r.imageExtent = {(uint32_t)w, (uint32_t)h, 1};
  VkCommandBuffer cb = oneShotBegin();
  imgBarrier(cb, R.tex, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_SHADER_READ_BIT,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, ATLAS_MIPS);
  vkCmdCopyBufferToImage(cb, sb, R.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
  imgBarrier(cb, R.tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, ATLAS_MIPS);
  oneShotEnd(cb);
  vkDestroyBuffer(R.dev, sb, 0); vkFreeMemory(R.dev, sm, 0);
}

static void rendererInit(HINSTANCE hi, HWND hwnd, bool headless) {
  R.hwnd = hwnd; R.headless = headless;
  HMODULE lib = LoadLibraryA("vulkan-1.dll");
  if (!lib) fatal("vulkan-1.dll not found. Install or update your graphics driver.");
  vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
  vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
  const char* iext[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
  VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO};
  app.pApplicationName = "rts"; app.apiVersion = VK_API_VERSION_1_3;
  VkInstanceCreateInfo ici = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
  ici.pApplicationInfo = &app; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
  if (vkCreateInstance(&ici, 0, &R.inst) != VK_SUCCESS) fatal("Could not create a Vulkan instance.");
#define VKLOAD(f) f = (PFN_##f)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
  VKFUNCS(VKLOAD)

  if (!headless) {
    VkWin32SurfaceCreateInfoKHR sci = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
    sci.hinstance = hi; sci.hwnd = hwnd;
    VKC(vkCreateWin32SurfaceKHR(R.inst, &sci, 0, &R.surf));
  }

  uint32_t n = 0; vkEnumeratePhysicalDevices(R.inst, &n, 0);
  std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(R.inst, &n, pds.data());
  int bestScore = -1;
  for (auto pd : pds) {
    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp);
    if (pp.apiVersion < VK_API_VERSION_1_3) continue;
    uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0);
    std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
    for (uint32_t i = 0; i < qn; i++) {
      VkBool32 pres = headless ? 1 : 0;
      if (!headless) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, R.surf, &pres);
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
  f13.shaderDemoteToHelperInvocation = VK_TRUE;
  VkDeviceCreateInfo dci = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
  dci.pNext = &f13;
  dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
  dci.enabledExtensionCount = headless ? 0 : 1; dci.ppEnabledExtensionNames = dext;
  VKC(vkCreateDevice(R.pd, &dci, 0, &R.dev));
  vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);

  if (!headless) {
    uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0);
    std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
    R.fmt = fs[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : fs[0].format;
    for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }
  } else R.fmt = VK_FORMAT_R8G8B8A8_UNORM;

  // native-resolution offscreen target
  VkImageCreateInfo ic = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ic.imageType = VK_IMAGE_TYPE_2D; ic.format = R.fmt; ic.extent = {(uint32_t)VW, (uint32_t)VH, 1}; ic.mipLevels = 1;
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

  // the atlas
  ic.format = VK_FORMAT_R8G8B8A8_UNORM; ic.extent = {(uint32_t)ATLAS, (uint32_t)ATLAS, 1}; ic.mipLevels = ATLAS_MIPS;
  ic.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  VKC(vkCreateImage(R.dev, &ic, 0, &R.tex));
  vkGetImageMemoryRequirements(R.dev, R.tex, &imr);
  iai.allocationSize = imr.size; iai.memoryTypeIndex = memType(imr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(R.dev, &iai, 0, &R.texMem));
  VKC(vkBindImageMemory(R.dev, R.tex, R.texMem, 0));
  vi.image = R.tex; vi.format = VK_FORMAT_R8G8B8A8_UNORM; vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, ATLAS_MIPS, 0, 1};
  VKC(vkCreateImageView(R.dev, &vi, 0, &R.texView));
  VkSamplerCreateInfo smi = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  smi.magFilter = VK_FILTER_NEAREST; smi.minFilter = VK_FILTER_NEAREST; smi.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  smi.minLod = 0; smi.maxLod = (float)(ATLAS_MIPS - 1);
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
  VKC(vkAllocateDescriptorSets(R.dev, &dai, &R.ds));
  VkDescriptorImageInfo dii = {R.samp, R.texView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
  VkWriteDescriptorSet wds = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  wds.dstSet = R.ds; wds.dstBinding = 0; wds.descriptorCount = 1; wds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  wds.pImageInfo = &dii;
  vkUpdateDescriptorSets(R.dev, 1, &wds, 0, 0);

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
  dep[0].srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; dep[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  dep[1].srcSubpass = 0; dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  dep[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep[1].dstStageMask = VK_PIPELINE_STAGE_TRANSFER_BIT;
  dep[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; dep[1].dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
  VkRenderPassCreateInfo rpi = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rpi.attachmentCount = 1; rpi.pAttachments = &ad; rpi.subpassCount = 1; rpi.pSubpasses = &sp;
  rpi.dependencyCount = 2; rpi.pDependencies = dep;
  VKC(vkCreateRenderPass(R.dev, &rpi, 0, &R.rp));
  VkFramebufferCreateInfo fc = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
  fc.renderPass = R.rp; fc.attachmentCount = 1; fc.pAttachments = &R.offView;
  fc.width = (uint32_t)VW; fc.height = (uint32_t)VH; fc.layers = 1;
  VKC(vkCreateFramebuffer(R.dev, &fc, 0, &R.offFb));

  VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT, 0, 16};
  VkPipelineLayoutCreateInfo pli = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pli.setLayoutCount = 1; pli.pSetLayouts = &R.dsl;
  pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
  VKC(vkCreatePipelineLayout(R.dev, &pli, 0, &R.pl));

  VkShaderModule vs = shaderModule(spv_sprite_vert, sizeof(spv_sprite_vert));
  VkShaderModule fsm = shaderModule(spv_sprite_frag, sizeof(spv_sprite_frag));
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fsm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(Vtx), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[4] = {{0, 0, VK_FORMAT_R32G32_SFLOAT, 0}, {1, 0, VK_FORMAT_R32G32_SFLOAT, 8},
                                             {2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16}, {3, 0, VK_FORMAT_R32_SFLOAT, 20}};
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
  VkPipelineColorBlendAttachmentState ba = {};
  ba.blendEnable = VK_TRUE;
  ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
  ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD;
  ba.colorWriteMask = 0xF;
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = 1; cb.pAttachments = &ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dsi = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dsi.dynamicStateCount = 2; dsi.pDynamicStates = dyn;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pColorBlendState = &cb; gp.pDynamicState = &dsi;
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
    makeBuffer(sizeof(Vtx) * MAXV, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, f.vb, f.vm, &f.map);
  }
  makeBuffer((VkDeviceSize)VW * VH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, R.rbBuf, R.rbMem, &R.rbMap);
  createSwapchain();
}

// Where the 640x360 image lands in a W x H window: largest whole-number scale that fits, centred.
static void viewRect(float W, float H, float& ox, float& oy, float& s) {
  s = fminf(W / VW, H / VH);
  if (s >= 1) s = floorf(s);
  ox = floorf((W - VW * s) * 0.5f); oy = floorf((H - VH * s) * 0.5f);
}

static void recordScene(VkCommandBuffer cb, Renderer::Frame& f, uint32_t nv) {
  VkClearValue cv = {};
  cv.color.float32[0] = 0.05f; cv.color.float32[1] = 0.06f; cv.color.float32[2] = 0.08f; cv.color.float32[3] = 1;
  VkRenderPassBeginInfo rbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
  rbi.renderPass = R.rp; rbi.framebuffer = R.offFb; rbi.renderArea = {{0, 0}, {(uint32_t)VW, (uint32_t)VH}};
  rbi.clearValueCount = 1; rbi.pClearValues = &cv;
  vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
  VkViewport v = {0, 0, (float)VW, (float)VH, 0, 1};
  VkRect2D sc = {{0, 0}, {(uint32_t)VW, (uint32_t)VH}};
  vkCmdSetViewport(cb, 0, 1, &v);
  vkCmdSetScissor(cb, 0, 1, &sc);
  vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pipe);
  vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.ds, 0, 0);
  float pc[4] = {(float)VW, (float)VH, 0, 0};
  vkCmdPushConstants(cb, R.pl, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, pc);
  VkDeviceSize off = 0;
  vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off);
  if (nv) vkCmdDraw(cb, nv, 1, 0, 0);
  vkCmdEndRenderPass(cb);
}

// Headless: draws the frame and copies it back to memory as 0xAABBGGRR pixels.
static void renderToMemory(std::vector<u32>& out) {
  auto& f = R.fr[0];
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  vkResetFences(R.dev, 1, &f.fence);
  uint32_t nv = (uint32_t)V.size();
  if (nv > MAXV) nv = MAXV - MAXV % 3;
  if (nv) memcpy(f.map, V.data(), nv * sizeof(Vtx));
  vkResetCommandBuffer(f.cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  vkBeginCommandBuffer(f.cb, &bi);
  recordScene(f.cb, f, nv);
  VkBufferImageCopy r = {};
  r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  r.imageExtent = {(uint32_t)VW, (uint32_t)VH, 1};
  vkCmdCopyImageToBuffer(f.cb, R.off, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, R.rbBuf, 1, &r);
  vkEndCommandBuffer(f.cb);
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &f.cb;
  VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
  vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
  out.resize((size_t)VW * VH);
  memcpy(out.data(), R.rbMap, out.size() * 4);
  if (R.fmt == VK_FORMAT_B8G8R8A8_UNORM)
    for (auto& c : out) c = (c & 0xff00ff00u) | (c >> 16 & 0xff) | (c & 0xff) << 16;
}

// Wait until the GPU is done with the next frame slot. Called before reading the mouse, so the cursor drawn
// this frame is the freshest position, not one sampled before a wait.
static void waitFrame() {
  if (R.headless || !R.sc) return;
  vkWaitForFences(R.dev, 1, &R.fr[R.fi].fence, VK_TRUE, UINT64_MAX);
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
  if (nv > MAXV) nv = MAXV - MAXV % 3;
  if (nv) memcpy(f.map, V.data(), nv * sizeof(Vtx));

  vkResetCommandBuffer(f.cb, 0);
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  vkBeginCommandBuffer(f.cb, &bi);
  recordScene(f.cb, f, nv);

  VkImage dst = R.imgs[idx];
  imgBarrier(f.cb, dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  VkClearColorValue black = {};
  VkImageSubresourceRange rng = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  vkCmdClearColorImage(f.cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &black, 1, &rng);
  imgBarrier(f.cb, dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
             VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
  float ox, oy, s; viewRect((float)R.ext.width, (float)R.ext.height, ox, oy, s);
  VkImageBlit bl = {};
  bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  bl.srcOffsets[1] = {VW, VH, 1};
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
