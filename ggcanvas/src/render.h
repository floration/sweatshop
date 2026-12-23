// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime; nothing is linked.
// The painting lives in one 14-layer half-float image, normally 4096 x 2304 cells of 0.1 mm. Compute passes change it in place; a small raster pass shows it.
// Only the painted parts of that image have memory behind them (see chunks.h).
#pragma once
#include "base.h"
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "shaders_spv.h"

// UW, UH: the full sheet in units of 0.2 mm. Work is handed out in square tiles of TC cells, and the brush patch is BRUSH cells wide.
// Layers past NLAYER are those of the second image: pigments 16 to 31 (four layers wet, then four dry), then 32 to 39 (two and two).
// Past those come the ten of the technique image (see common.glsl). USE_TECH marks it in the list of what is in use. The last sixteen
// hold paint that was covered while still wet: ten, then six for the pigments from 16 on.
static const int UW = 2048, UH = 1152, NLAYER = 14, NMORE = 8, NMOST = 12, NTECH = 10, FTECH = NLAYER + NMOST, FUND = FTECH + NTECH, NUND = 16, NALL = FUND + NUND, NUNIT = NALL + 3,USE_TECH = 1 << 10, BLKX = 32, BLKY = 18, STAT0 = 64; static int TC = 64, TX = 0, TY = 0, NTILE = 0, BRUSH = 512;
struct Glob { // mirrors common.glsl
    float K[80][4], pg[40][4], drier[10][4], dens[10][4], W[6][4], sup[4][4], supR[4][4]; int reg[2][4]; float sim[4], loadP[10][4], loadF0[4], loadF1[4], br0[4], br1[4], br2[4], cv[4], pv[4], light[4], scr[4], grid[4]; int use[4]; float tl[4], ex[4], lt[12][4], rm[4], fr[4][4];
};
struct Push { float a[4], b[4]; int i[4], j[4]; };
struct UiV { float x, y, u, v; u32 c; float b[4]; };

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion) X(vkEnumerateInstanceLayerProperties)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceProperties2) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceMemoryProperties2) X(vkGetPhysicalDeviceImageFormatProperties) X(vkEnumerateDeviceExtensionProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateComputePipelines) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdClearColorImage) X(vkCmdFillBuffer) X(vkCmdCopyBuffer) X(vkCmdCopyImage) \
 X(vkCmdDraw) X(vkCmdDispatch) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage) X(vkGetImageSparseMemoryRequirements) X(vkQueueBindSparse)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2; static const VkDeviceSize UI_BYTES = 10 << 20;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; }; struct Img { VkImage i; VkDeviceMemory m; VkImageView v; int w, h, layers, mips; VkImageView all; };
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd; VkDeviceSize vram = 0, piece = 1ull << 30;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkColorSpaceKHR scCs; VkExtent2D scExt = {}; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool dirty = true;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0;
    Buf ubo[FIF], tileB[FIF] = {}, uiB[FIF], statR[FIF] = {}, hairB[FIF], hairMap = {}, stat = {}, stage = {}, tableB[FIF] = {}; static const int HSTEPS = 512, HMAX = 3072, MIPS = 3; Img canvas = {}, brush = {}, surfI = {}, hgt = {}, surfM = {}, hgtM = {}, font = {}, scr = {}, extra = {}, tech = {}, scratch = {}, under = {}; bool extraOn = false, underOn = false; // surfM, hgtM: the picture at a quarter of the size, always there
    // tech: 0 there is no technique image, 1 it only keeps older coats for the sandpaper, 2 the special tools are in play
    int techOn = 0; int moreLayers() const { return extraOn ? xLayers : 0; }
    static const VkImageUsageFlags IU = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    float uiS = 1; // size of the interface, for the grain of its stone
    VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler sLin; VkPipeline pInit, pStroke, pHair, pBrush, pFlow, pDry, pResolve, pCraft = 0, pWarp, pView, pUi;
    static const VkFormat HF = VK_FORMAT_R16G16B16A16_SFLOAT, CF = VK_FORMAT_R8G8B8A8_UNORM; static const VkImageLayout GEN = VK_IMAGE_LAYOUT_GENERAL;
    bool check = false; int complaints = 0; float want = 0; // want: cells per unit to start with; 0 picks a grid to suit the card

    int findMem(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return (int)i; return -1; }
    u32 memType(u32 bits, VkMemoryPropertyFlags f) { int i = findMem(bits, f); if (i < 0) fatal("No suitable graphics memory"); return (u32)i; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host, bool cached = false) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        const VkMemoryPropertyFlags HV = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT; int t = cached ? findMem(r.memoryTypeBits, HV | VK_MEMORY_PROPERTY_HOST_CACHED_BIT) : -1;
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = t >= 0 ? (u32)t : memType(r.memoryTypeBits, host ? HV : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = {}; }
    bool tryImg(Img& m, int w, int h, int layers, VkFormat f, VkImageUsageFlags use, bool view = true, int mips = 1) {
        m = {}; m.mips = mips; m.w = w; m.h = h; m.layers = layers; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 }; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        if (vkCreateImage(dev, &ci, 0, &m.i) < 0) return false; VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        if (vkAllocateMemory(dev, &ai, 0, &m.m) < 0) { vkDestroyImage(dev, m.i, 0); m = {}; return false; } VKC(vkBindImageMemory(dev, m.i, m.m, 0)); if (!view) return true;
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, (u32)layers }; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); if (mips > 1) { vi.subresourceRange.levelCount = mips; VKC(vkCreateImageView(dev, &vi, 0, &m.all)); } return true;
    }
    Img makeImg(int w, int h, int layers, VkFormat f, VkImageUsageFlags use) { Img m; if (!tryImg(m, w, h, layers, f, use)) fatal("Not enough graphics memory for the painting"); return m; }
    void freeImg(Img& m) { if (m.i) { if (m.v) vkDestroyImageView(dev, m.v, 0); if (m.all) vkDestroyImageView(dev, m.all, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = {}; }
    VkShaderModule mod(const u32* c, size_t n) { VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = n; mi.pCode = c; VkShaderModule m; VKC(vkCreateShaderModule(dev, &mi, 0, &m)); return m; }
    // groups: how many groups of 4 pigments this version of the pass handles; level: how much of the technique image it knows
    VkPipeline compute(const u32* c, size_t n, int groups = 4, int level = 0, int below = 0) {
        int val[3] = { groups, level, below }; VkSpecializationMapEntry me[3] = { { 0, 0, 4 }, { 1, 4, 4 }, { 2, 8, 4 } }; VkSpecializationInfo sp = { 3, me, 12, val }; VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod(c, n); ci.stage.pName = "main"; if (groups > 4 || level || below) ci.stage.pSpecializationInfo = &sp; ci.layout = pl;
        VkPipeline p; VKC(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, ci.stage.module, 0); return p;
    }
    VkPipeline raster(const u32* vs, size_t vn, const u32* fs, size_t fn, bool ui, VkFormat cf = CF) {
        VkShaderModule m[2] = { mod(vs, vn), mod(fs, fn) }; VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, sizeof(UiV), VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32_SFLOAT, 8 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 }, { 3, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 20 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (ui) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = 4; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (ui) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); for (VkShaderModule k : m) vkDestroyShaderModule(dev, k, 0); return p;
    }
    // Full memory barrier; the passes are all large, so finer tracking would buy nothing
    static void sync(VkCommandBuffer c) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    static void syncCS(VkCommandBuffer c) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; m.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    static void layout(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS };
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void begin(int f) { VKC(vkResetCommandPool(dev, pool[f], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[f], &bb)); }
    // One-off work: waits for the card, records, submits, waits again.
    template <class F> void now(F fn) {
        VKC(vkDeviceWaitIdle(dev)); begin(fr); sync(cb[fr]); fn(cb[fr]); sync(cb[fr]); VKC(vkEndCommandBuffer(cb[fr])); VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[fr]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev));
    }

    static VKAPI_ATTR VkBool32 VKAPI_CALL complain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void* u) { Renderer* r = (Renderer*)u; if (r->complaints++ < 10) LOG("     vulkan: %.900s", d->pMessage); return VK_FALSE; }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "ggcanvas"; ai.apiVersion = VK_API_VERSION_1_3; const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME }; const char* val = "VK_LAYER_KHRONOS_validation";
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
        if (check) { u32 k = 0; vkEnumerateInstanceLayerProperties(&k, 0); std::vector<VkLayerProperties> lp(k + 1); vkEnumerateInstanceLayerProperties(&k, lp.data()); check = false; for (u32 i = 0; i < k; i++) if (!strcmp(lp[i].layerName, val)) check = true; if (check) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &val; ici.enabledExtensionCount = 3; } }
        VKC(vkCreateInstance(&ici, 0, &inst));
        if (check) { PFN_vkCreateDebugUtilsMessengerEXT mk = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT mi = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT; mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mi.pfnUserCallback = complain; mi.pUserData = this; VkDebugUtilsMessengerEXT h; if (mk) VKC(mk(inst, &mi, 0, &h)); }
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); const VkQueueFlags need = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT; if (!ok || (fp[j].queueFlags & need) != need) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); vkGetPhysicalDeviceMemoryProperties(pd, &mp); for (u32 i = 0; i < mp.memoryHeapCount; i++) if (mp.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) vram = tmax(vram, mp.memoryHeaps[i].size);
        VkPhysicalDeviceVulkan11Properties p11 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_PROPERTIES }; VkPhysicalDeviceProperties2 p2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 }; p2.pNext = &p11; vkGetPhysicalDeviceProperties2(pd, &p2); piece = p11.maxMemoryAllocationSize;
        {   // can memory be put behind parts of an image, and does the rest read as 0?
            VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; vkGetPhysicalDeviceFeatures2(pd, &f2); u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pd, &k, fp.data());
            sparse = !noSparse && f2.features.sparseBinding && f2.features.sparseResidencyImage2D && props.sparseProperties.residencyNonResidentStrict && (fp[qf].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT);
        }
        // the 0.1 mm grid needs 1.3 GB, and up to 3 GB with every color and tool in use
        if (want <= 0) want = vram > (5500ull << 20) && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2.0f : 1.0f;
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx[2] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME }; { u32 k = 0; vkEnumerateDeviceExtensionProperties(pd, 0, &k, 0); std::vector<VkExtensionProperties> ep(k + 1); vkEnumerateDeviceExtensionProperties(pd, 0, &k, ep.data()); for (u32 i = 0; i < k; i++) if (!strcmp(ep[i].extensionName, dx[1])) budgetKnown = true; }
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = budgetKnown ? 2 : 1; di.ppEnabledExtensionNames = dx; VkPhysicalDeviceFeatures ft = {}; ft.sparseBinding = ft.sparseResidencyImage2D = sparse; di.pEnabledFeatures = &ft; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q); const VkBufferUsageFlags SB = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, TD = VK_BUFFER_USAGE_TRANSFER_DST_BIT, TS = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            ubo[i] = makeBuf(sizeof(Glob), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); uiB[i] = makeBuf(UI_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); hairB[i] = makeBuf(16 * HSTEPS * HMAX, SB, true);
        }
        clothB = makeBuf(CLOTH_BYTES, SB | TD, false); clothUp = makeBuf(CLOTH_BYTES, TS, true);
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; scCs = f[0].colorSpace; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; scCs = f[i].colorSpace; break; } }
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = VK_LOD_CLAMP_NONE; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &sLin));
        const VkDescriptorType* DT = types();
        VkDescriptorSetLayoutBinding b[NB] = {}; for (int i = 0; i < NB; i++) { b[i].binding = i; b[i].descriptorCount = 1; b[i].descriptorType = DT[i]; b[i].stageFlags = i == 0 ? VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT : (i >= 7 && i < 10) || (i >= 15 && i < 18) || (i >= 20 && i < 28) || i == 29 ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_COMPUTE_BIT; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = NB; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps[4] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 * FIF }, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 10 * FIF }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 6 * FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 12 * FIF } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 4; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); }
        VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        passes(); pHair = compute(SPV(hair_comp)); pWarp = compute(SPV(warp_comp)); pView = raster(SPV(full_vert), SPV(view_frag), false); pUi = raster(SPV(ui_vert), SPV(ui_frag), true);
        photoStart(); makeGrid(want, blockFor(want)); const u8 gray[4] = { 128, 128, 128, 255 }; if (!setPicture(gray, 1, 1)) fatal("Not enough graphics memory");
    }

    // The passes that handle pigment come in versions for 16, 32 and 40 of them, and for each level of the technique image. Every
    // version is built when it is first needed. Most passes are the same at levels 0 and 1.
    VkPipeline kit[2][3][3][7] = {};
    void passes() {
        const int g = !extraOn ? 0 : xLayers > NMORE ? 2 : 1, n = g == 2 ? 10 : g ? 8 : 4; const u32* code[7] = { spv_init_comp, spv_dry_comp, spv_stroke_comp, spv_flow_comp, spv_resolve_comp, spv_brush_comp, spv_craft_comp }; const size_t size[7] = { sizeof spv_init_comp, sizeof spv_dry_comp, sizeof spv_stroke_comp, sizeof spv_flow_comp, sizeof spv_resolve_comp, sizeof spv_brush_comp, sizeof spv_craft_comp };
        VkPipeline p[7]; for (int i = 0; i < 7; i++) { const int l = i < 2 ? techOn : i == 5 || techOn < 2 ? 0 : 2; p[i] = 0; if (i == 6 && l < 2) continue; const int b = underOn && (i < 3 || i == 6); VkPipeline& k = kit[b][g][l][i]; if (!k) k = compute(code[i], size[i], n, l, b); p[i] = k; }
        pInit = p[0]; pDry = p[1]; pStroke = p[2]; pFlow = p[3]; pResolve = p[4]; pBrush = p[5]; pCraft = p[6];
    }
    void bindImg(int binding, VkImageView v) { for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { 0, v, GEN }; VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; ws.dstSet = ds[i]; ws.dstBinding = binding; ws.descriptorCount = 1; ws.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &ws, 0, 0); } }
    static void clear(VkCommandBuffer c, const Img& m) { VkClearColorValue z = {}; VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS }; vkCmdClearColorImage(c, m.i, GEN, &z, 1, &r); }
    double addedMB() const { return moreMB(g_B, moreLayers()) + (techOn ? moreMB(g_B, NTECH) : 0) + (underOn ? moreMB(g_B, NUND) : 0); }
    bool fits(double more) const { return paintMB(g_B) + addedMB() + more <= (double)(vram >> 20) * .85 - 500; }
    // Makes room for pigments 16 to 31 on the canvas and in the brush, or with 12 layers for 32 to 39 too. False when the card has
    // none left; nothing has changed then.
    bool addExtra(int layers = NMORE) {
        if (moreLayers() >= layers) return true;
        if (sparse) {
            // the canvas side of it takes no memory until such a color lands somewhere
            Img b; if (!tryImg(b, BRUSH, BRUSH, layers > NMORE ? 48 : 40, HF, IU)) return false; now([&](VkCommandBuffer c) { layout(c, b.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); clear(c, b); sync(c); VkImageCopy q_ = {}; q_.srcSubresource = q_.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, (u32)brush.layers }; q_.extent = { (u32)BRUSH, (u32)BRUSH, 1 }; vkCmdCopyImage(c, brush.i, GEN, b.i, GEN, 1, &q_); }); freeImg(brush); brush = b; bindImg(2, brush.v); extraOn = true; xLayers = layers; passes(); return true;
        }
        if (!fits(moreMB(g_B, layers))) return false; VKC(vkDeviceWaitIdle(dev)); Img x, b; if (!tryImg(x, canvas.w, canvas.h, layers, HF, IU)) return false; if (!tryImg(b, BRUSH, BRUSH, layers > NMORE ? 48 : 40, HF, IU)) { freeImg(x); return false; }
        now([&](VkCommandBuffer c) { for (Img* m : { &x, &b }) { layout(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); clear(c, *m); } sync(c); VkImageCopy q = {}; q.srcSubresource = q.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, (u32)brush.layers }; q.extent = { (u32)BRUSH, (u32)BRUSH, 1 }; vkCmdCopyImage(c, brush.i, GEN, b.i, GEN, 1, &q);
            if (extraOn) { q.srcSubresource.layerCount = q.dstSubresource.layerCount = (u32)extra.layers; q.extent = { (u32)canvas.w, (u32)canvas.h, 1 }; vkCmdCopyImage(c, extra.i, GEN, x.i, GEN, 1, &q); } });
        freeImg(extra); freeImg(brush); extra = x; brush = b; bindImg(2, brush.v); bindImg(12, extra.v); extraOn = true; xLayers = layers; passes(); return true;
    }
    // Makes room for what the special tools need, or puts it to use when it is there already
    bool addTech(int level) {
        if (techOn >= level) return true; if (!techOn && !sparse) {
            if (!fits(moreMB(g_B, NTECH + 1))) return false; VKC(vkDeviceWaitIdle(dev)); Img x, s; if (!tryImg(x, canvas.w, canvas.h, NTECH, HF, IU)) return false; if (!tryImg(s, canvas.w, canvas.h, 1, HF, IU)) { freeImg(x); return false; }
            now([&](VkCommandBuffer c) { for (Img* m : { &x, &s }) { layout(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); clear(c, *m); } }); freeImg(tech); freeImg(scratch); tech = x; scratch = s; bindImg(13, tech.v); bindImg(14, scratch.v);
        }
        techOn = level; passes(); return true;
    }
    // Room to remember wet paint under wet paint. Without it, covered paint counts as set. On sparse images only the chunks that get
    // heaped paint take memory for it. Ordinary ones take it whole, but leave room for all the colors first.
    bool noUnder = false; bool addUnder() {
        if (underOn) return true; if (noUnder) return false; if (!sparse) {
            if (!fits(moreMB(g_B, NUND + NMOST - moreLayers()))) { noUnder = true; return false; } VKC(vkDeviceWaitIdle(dev)); Img x; if (!tryImg(x, canvas.w, canvas.h, NUND, HF, IU)) { noUnder = true; return false; }
            now([&](VkCommandBuffer c) { layout(c, x.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); clear(c, x); }); freeImg(under); under = x; bindImg(28, under.v);
        }
        underOn = true; passes(); return true;
    }
    // Older coats can only be found again if they were kept while painting, so it is done from the start, unless that would leave no
    // room for the rest of the colors
    bool roomy() const { return sparse || allMB(g_B) <= (double)(vram >> 20) * .85 - 500; }

#include "chunks.h"
    static const VkDeviceSize PHOTO_BYTES = (256 + 17) * 16; // the camera's block, see photo.glsl
#include "photo.h"

    // ---- the grid ----------------------------------------------------------------------------------------------------
    static const VkDeviceSize CLOTH_BYTES = 99 * 99 * 16; Buf clothB = {}, clothUp = {}; // how the canvas lies on its stretcher (stretch.h)
    void giveCloth(const std::vector<float>& v) { VKC(vkDeviceWaitIdle(dev)); const VkDeviceSize n = tmin<VkDeviceSize>(v.size() * 4, CLOTH_BYTES); if (!n) return; memcpy(clothUp.p, v.data(), n); now([&](VkCommandBuffer c) { VkBufferCopy b = { 0, 0, n }; vkCmdCopyBuffer(c, clothUp.b, clothB.b, 1, &b); }); }
    static const int NB = 30; // 9 is the font, 20 the reference picture, and 21 to 27 are those of photo.h: none of them depend on the grid
    static const VkDescriptorType* types() { static const VkDescriptorType DT[NB] = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER }; return DT; }
    // Megabytes of graphics memory: the painting itself, its largest image, and the painting with every color and tool in use
    static double paintMB(int b) { return BLKX * BLKY * (double)b * b * (b >= 192 ? 134 : 128) / 1048576; }
    static double pieceMB(int b) { return BLKX * BLKY * (double)b * b * 8 * NLAYER / 1048576; }
    static double allMB(int b) { return paintMB(b) + moreMB(b, NMOST + NTECH + 1); }
    static double moreMB(int b, int layers) { return BLKX * BLKY * (double)b * b * 8 * layers / 1048576; } // what so many more layers add to each
    // Without sparse images: the largest block, in cells, that leaves room for every color and tool and for other programs. The painting
    // then has to fit in one piece of memory, and most drivers allow no piece over 4 GB.
    int blockMax() const { double mb = (double)(vram >> 20) * .85 - 500; int b = 128; while (b < 384 && allMB(b + 32) <= mb && pieceMB(b + 32) * 1.004 <= (double)(piece >> 20) &&(b + 32) * BLKX <= (int)props.limits.maxImageDimension2D) b += 32; return b; }
    static int even(float n) { return n < 192 ? 2 * (int)(n / 2 + .5f) : 16 * (int)(n / 16 + .01f); } // so that portrait canvases and mips come out whole
    static int up(int v) { return (v + CH - 1) / CH * CH; }
    // the picture at a quarter of the size, which is always there, in megabytes
    static double looksMB(const Lay& l) { return tmax(l.B, l.P) >= 192 ? (double)l.w * l.h * 1.3125 / 1048576 : 0; }
    // Lays canvas and palette out in one image, side by side, or the palette below a very wide canvas. B is 0 when they do not fit.
    Lay layFor(float z, int B) const {
        Lay l = {}; l.z = z; l.B = B; const int D = tmin(32768, (int)props.limits.maxImageDimension2D) / CH * CH, W = up(24 * B), H = up(18 * B); l.P = sparse ? even(64 * z) : B; if (W > D || H > D) { l.B = 0; return l; }
        if (W + 8 * l.P > D) { l.py = H; int p = tmin((D - H) / 10, D / 8); if (p < l.P) l.P = p < 192 ? p / 2 * 2 : p / 32 * 32; if (l.P < 24 * z) { l.B = 0; return l; } } else l.px = W;
        l.w = tmax(W, up(l.px + 8 * l.P)); l.h = tmax(H, up(l.py + 10 * l.P)); if (l.w > D || l.h > D) l.B = 0; return l;
    }
    bool fitsLay(const Lay& l) const { const VkDeviceSize one = (VkDeviceSize)l.w * l.h * 8; return l.B > 0 && one * (NALL + 3) < props.limits.sparseAddressSpaceSize / 10 * 9 && looksMB(l) < ((double)(vram >> 20) * .85 - 500) * .3; }
    // How much larger than the normal sheet the canvas is to be, and how many cells its blocks then have at z cells per unit
    float sheetS = 1; int blockFor(float z) const { return blockFor(z, sheetS); }
    int blockFor(float z, float s) const { int b = even(64 * z * s); if (!sparse) return tmin(b, blockMax()); while (b > 32 && !fitsLay(layFor(z, b))) b -= b > 192 ? 32 : 2; return b; }

    void freeGrid() { VKC(vkDeviceWaitIdle(dev)); for (Img* m : { &canvas, &brush, &surfI, &hgt, &surfM, &hgtM, &extra, &tech, &scratch, &under }) freeImg(*m); freeChunks(); extraOn = underOn = noUnder = false; xLayers = techOn = 0; freeBuf(stat); freeBuf(hairMap); freeBuf(stage); for (int i = 0; i < FIF; i++) { freeBuf(tileB[i]); freeBuf(statR[i]); freeBuf(tableB[i]); } }
    // Makes every image that depends on the grid, all of it blank. Too big for the card: a smaller sheet of the same cells.
    void makeGrid(float z, int block) {
        freeGrid(); passes(); const VkBufferUsageFlags SB = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, TD = VK_BUFFER_USAGE_TRANSFER_DST_BIT, TS = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        for (g_Z = z, g_B = block;; g_B -= g_B > 64 ? 32 : 8) {
            // a card that says it can do sparse images but cannot do these goes on with ordinary ones
            if (g_B < 24 && sparse) { sparse = false; g_B = tmin(block, blockMax()); } if (g_B < 24) fatal("Not enough graphics memory for the painting"); g_L = layFor(z, g_B); if (!g_L.B) continue; const int w = g_L.w, h = g_L.h; const bool far_ = tmax(g_B, g_L.P) >= 192; BRUSH = clampv((int)(256 * z / 8 + .5f) * 8, 64, 1024); poolBits = ~0u;
            const bool main_ = sparse ? trySparse(canvas, w, h, NLAYER) && trySparse(extra, w, h, NMOST) && trySparse(tech, w, h, NTECH) && trySparse(under, w, h, NUND) && trySparse(scratch, w, h, 1) && trySparse(surfI, w, h, 1) && trySparse(hgt, w, h, 1) : tryImg(canvas, w, h, NLAYER, HF, IU) && tryImg(surfI, w, h, 1, HF, IU) && tryImg(hgt, w, h, 1, HF, IU);
            if (main_ && tryImg(surfM, far_ ? w / 4 : 8, far_ ? h / 4 : 8, 1, HF, IU, true, far_ ? MIPS : 1) && tryImg(hgtM, far_ ? w / 4 : 8, far_ ? h / 4 : 8, 1, HF, IU, true, far_ ? MIPS : 1) && tryImg(brush, BRUSH, BRUSH, 24, HF, IU)) break; for (Img* m : { &canvas, &brush, &surfI, &hgt, &surfM, &hgtM, &extra, &tech, &scratch, &under }) freeImg(*m);
        }
        const int w = g_L.w, h = g_L.h; TC = tmax(g_B, g_L.P) >= 192 ? 128 : 64; TX = w / TC; TY = h / TC; NTILE = TX * TY; const VkDeviceSize sb = 4 * (STAT0 + NTILE);
        // on ordinary images, tiny stand-ins take the place of the second pigment image and of the technique image until they are needed
        if (!sparse) { extra = makeImg(8, 8, NMORE, HF, IU); tech = makeImg(8, 8, NTECH, HF, IU); scratch = makeImg(8, 8, 1, HF, IU); under = makeImg(8, 8, NUND, HF, IU); } makeChunks(); LOG("gpu: %s, %d MB, %d x %d cells of %.3g mm, canvas %.0f x %.0f mm, %s", props.deviceName, (int)(vram >> 20), canvas.w, canvas.h, .2 / g_Z, 24 * g_B / g_Z / 5, 18 * g_B / g_Z / 5, sparse ? "memory only where there is paint" : "all of it in memory");
        stat = makeBuf(sb, SB | TD | TS, false); hairMap = makeBuf(4 * BRUSH * BRUSH, SB | TD, false); for (int i = 0; i < FIF; i++) { tileB[i] = makeBuf(4 * 5 * NTILE, SB, true); tableB[i] = makeBuf(4 * ck.size(), SB, true); statR[i] = makeBuf(sb, TD, true, true); memset(statR[i].p, 0, sb); }
        const VkDescriptorType* DT = types(); for (int i = 0; i < FIF; i++) {
            VkDescriptorBufferInfo bi[NB] = {}; bi[10] = { hairB[i].b, 0, VK_WHOLE_SIZE }; bi[11] = { hairMap.b, 0, VK_WHOLE_SIZE }; bi[0] = { ubo[i].b, 0, VK_WHOLE_SIZE }; bi[5] = { tileB[i].b, 0, VK_WHOLE_SIZE }; bi[6] = { stat.b, 0, VK_WHOLE_SIZE }; VkDescriptorImageInfo ii[NB] = {}; ii[1] = { 0, canvas.v, GEN }; ii[2] = { 0, brush.v, GEN }; ii[3] = { 0, surfI.v, GEN }; ii[4] = { 0, hgt.v, GEN }; ii[12] = { 0, extra.v, GEN }; ii[13] = { 0, tech.v, GEN }; ii[14] = { 0, scratch.v, GEN }; ii[7] = { sLin, surfI.v, GEN }; ii[8] = { sLin, hgt.v, GEN }; bi[15] = { tableB[i].b, 0, VK_WHOLE_SIZE }; bi[29] = { clothB.b, 0, VK_WHOLE_SIZE }; ii[16] = { sLin, surfM.all ? surfM.all : surfM.v, GEN }; ii[17] = { sLin, hgtM.all ? hgtM.all : hgtM.v, GEN }; ii[18] = { 0, surfM.v, GEN }; ii[19] = { 0, hgtM.v, GEN }; ii[28] = { 0, under.v, GEN };
            VkWriteDescriptorSet ws[NB - 1] = {}; int m = 0; for (int k = 0; k < NB; k++) { if (k == 9 || (k >= 20 && k < 28)) continue; VkWriteDescriptorSet& e = ws[m++]; e.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; e.dstSet = ds[i]; e.dstBinding = k; e.descriptorCount = 1; e.descriptorType = DT[k]; e.pBufferInfo = &bi[k]; e.pImageInfo = &ii[k]; } vkUpdateDescriptorSets(dev, m, ws, 0, 0);
        }
        // a sheet with few cells always has its full size picture in memory
        if (sparse && surfM.mips < 2) { std::vector<int> ks, back; for (int k = 0; k < (int)ck.size(); k++) if (ck[k].region >= 0) ks.push_back(k); if (!needLook(ks, back)) fatal("Not enough graphics memory for the painting"); }
        now([&](VkCommandBuffer c) { for (Img* m : { &canvas, &brush, &surfI, &hgt, &surfM, &hgtM, &extra, &tech, &scratch, &under }) { layout(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); if (!sparse || m == &brush || m == &surfM || m == &hgtM) clear(c, *m); } vkCmdFillBuffer(c, stat.b, 0, VK_WHOLE_SIZE, 0); vkCmdFillBuffer(c, hairMap.b, 0, VK_WHOLE_SIZE, 0); });
    }
    void setFont(const std::vector<u8>& bits, int w, int h) {
        VKC(vkDeviceWaitIdle(dev)); freeImg(font); font = makeImg(w, h, 1, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT); Buf s = makeBuf(bits.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, bits.data(), bits.size());
        now([&](VkCommandBuffer c) { layout(c, font.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageExtent = { (u32)w, (u32)h, 1 }; vkCmdCopyBufferToImage(c, s.b, font.i, GEN, 1, &r); }); freeBuf(s);
        for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { sLin, font.v, GEN }; VkWriteDescriptorSet ws = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; ws.dstSet = ds[i]; ws.dstBinding = 9; ws.descriptorCount = 1; ws.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; ws.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &ws, 0, 0); }
    }
    // The reference picture, 4 bytes a pixel, with smaller copies for showing it small. When there is no memory for it the old one stays.
    Img pic = {};
    bool setPicture(const u8* px, int w, int h) {
        VKC(vkDeviceWaitIdle(dev)); std::vector<std::vector<u8>> lv(1, std::vector<u8>(px, px + (size_t)w * h * 4)); std::vector<int> ws(1, w), hs(1, h);
        while (ws.back() > 1 || hs.back() > 1) { const int W = ws.back(), H = hs.back(), x1 = tmax(1, W / 2), y1 = tmax(1, H / 2); std::vector<u8> o((size_t)x1 * y1 * 4); const std::vector<u8>& s = lv.back(); for (int y = 0; y < y1; y++) for (int x = 0; x < x1; x++) for (int k = 0; k < 4; k++) { const int a = tmin(2 * x + 1, W - 1), b = tmin(2 * y + 1, H - 1); o[((size_t)y * x1 + x) * 4 + k] = (u8)((s[((size_t)2 * y * W + 2 * x) * 4 + k] + s[((size_t)2 * y * W + a) * 4 + k] + s[((size_t)b * W + 2 * x) * 4 + k] + s[((size_t)b * W + a) * 4 + k] + 2) / 4); } lv.push_back(std::move(o)); ws.push_back(x1); hs.push_back(y1); }
        Img m; if (!tryImg(m, w, h, 1, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, true, (int)lv.size())) return false; size_t all = 0; for (auto& l : lv) all += l.size(); Buf s = makeBuf(all, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); std::vector<VkBufferImageCopy> rs; size_t at = 0;
        for (size_t l = 0; l < lv.size(); l++) { memcpy(s.p + at, lv[l].data(), lv[l].size()); VkBufferImageCopy r = {}; r.bufferOffset = at; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l, 0, 1 }; r.imageExtent = { (u32)ws[l], (u32)hs[l], 1 }; rs.push_back(r); at += lv[l].size(); }
        now([&](VkCommandBuffer c) { layout(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); vkCmdCopyBufferToImage(c, s.b, m.i, GEN, (u32)rs.size(), rs.data()); }); freeBuf(s); freeImg(pic); pic = m;
        for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { sLin, pic.all ? pic.all : pic.v, GEN }; VkWriteDescriptorSet e = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; e.dstSet = ds[i]; e.dstBinding = 20; e.descriptorCount = 1; e.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; e.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &e, 0, 0); } return true;
    }
    // The color of the paint around cell x, y, before any light and shadow: linear, an average over n x n cells. Where the full size
    // picture is not in memory, it is taken from the small one.
    void colorAt(int x, int y, int n, float o[3]) {
        const Chunk& k = ck[(size_t)(clampv(y, 0, g_L.h - 1) / CH) * CX + clampv(x, 0, g_L.w - 1) / CH]; const bool full = surfM.mips < 2 || k.look; const Img& m = full ? surfI : surfM; const int d = full ? 1 : 4, c = full ? CH : CH / 4; if (!full) n = tmax(1, n / 4); n = tmin(n, c);
        // the patch stays inside one chunk, as the next one may not be there
        const int cx = clampv(x, 0, g_L.w - 1) / d, cy = clampv(y, 0, g_L.h - 1) / d, x0 = clampv(cx - n / 2, cx / c * c, cx / c * c + c - n), y0 = clampv(cy - n / 2, cy / c * c, cy / c * c + c - n); Buf b = makeBuf((VkDeviceSize)n * n * 8, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        now([&](VkCommandBuffer q_) { VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageOffset = { x0, y0, 0 }; r.imageExtent = { (u32)n, (u32)n, 1 }; vkCmdCopyImageToBuffer(q_, m.i, GEN, b.b, 1, &r); });
        const u16* p = (const u16*)b.p; for (int j = 0; j < 3; j++) { o[j] = 0; for (int i = 0; i < n * n; i++) o[j] += halfToFloat(p[i * 4 + j]) / (n * n); } freeBuf(b);
    }
    void setScreen(int w, int h) { if (scr.i && scr.w == w && scr.h == h) return; VKC(vkDeviceWaitIdle(dev)); freeImg(scr); scr = makeImg(w, h, 1, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); now([&](VkCommandBuffer c) { layout(c, scr.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); }); }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e = { (u32)r.right, (u32)r.bottom }; } if (!e.width || !e.height) return false;
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This graphics driver cannot copy to the window"); VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount);
        ci.imageFormat = scFmt; ci.imageColorSpace = scCs; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
        VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e; for (auto s : semDone) vkDestroySemaphore(dev, s, 0); u32 n = 0; vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        semDone.resize(n); for (auto& s : semDone) { VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &si, 0, &s)); } dirty = false; return true;
    }
    // Pigment layers that were never used hold nothing. use: one bit for each group of 4 pigments.
    static bool idle(int layer, int use) { const int x = layer - NLAYER, k = layer < 4 ? layer : layer >= 6 && layer < 10 ? layer - 6 : x < 0 ? -1 : x < 8 ? 4 + x % 4 : x < NMOST ? 8 + x % 2 : 10; return k >= 0 && !(use >> k & 1); }
    // Smaller copies of the finished picture, each half the size of the last, for looking at a very fine grid from far off.
    // Only the tiles that changed are done again. The first one, a quarter of the full size, is made by resolve.comp.
    void shrink(VkCommandBuffer c, const std::vector<int>& tiles) {
        if (surfM.mips < 2 || tiles.empty()) return; const bool whole = (int)tiles.size() * 2 > NTILE; const int T4 = TC / 4; std::vector<VkImageBlit> r(whole ? 1 : tiles.size());
        for (int l = 1; l < surfM.mips; l++) {
            for (size_t i = 0; i < r.size(); i++) { int x = whole ? 0 : tiles[i] % TX * T4, y = whole ? 0 : tiles[i] / TX * T4, X = whole ? surfM.w : tmin(x + T4, surfM.w), Y = whole ? surfM.h : tmin(y + T4, surfM.h); VkImageBlit& b = r[i]; b = {}; b.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l - 1, 0, 1 }; b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l, 0, 1 }; b.srcOffsets[0] = { x >> (l - 1), y >> (l - 1), 0 }; b.srcOffsets[1] = { X >> (l - 1), Y >> (l - 1), 1 }; b.dstOffsets[0] = { x >> l, y >> l, 0 }; b.dstOffsets[1] = { X >> l, Y >> l, 1 }; }
            sync(c); for (Img* m : { &surfM, &hgtM }) vkCmdBlitImage(c, m->i, GEN, m->i, GEN, (u32)r.size(), r.data(), VK_FILTER_LINEAR);
        }
        sync(c);
    }
    // Reads or writes one whole layer of an image (8 bytes a texel for the half-float ones, 4 for the screen)
    void layerIO(const Img& m, int layer, std::vector<u8>& px, bool write, int bpp = 8) {
        VkDeviceSize n = (VkDeviceSize)m.w * m.h * bpp; if (stage.size < n) { VKC(vkDeviceWaitIdle(dev)); freeBuf(stage); stage = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true); } if (write) memcpy(stage.p, px.data(), (size_t)n);
        now([&](VkCommandBuffer c) { VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)layer, 1 }; r.imageExtent = { (u32)m.w, (u32)m.h, 1 }; if (write) vkCmdCopyBufferToImage(c, stage.b, m.i, GEN, 1, &r); else vkCmdCopyImageToBuffer(c, m.i, GEN, stage.b, 1, &r); }); if (!write) px.assign(stage.p, stage.p + n);
    }
    // shrink: averages squares of that many pixels into one
    bool grab(const char* path, const Img& m, int shrink = 1) { std::vector<u8> px; layerIO(m, 0, px, false, 4);
        if (shrink > 1) { const int w = m.w / shrink, h = m.h / shrink; std::vector<u8> o((size_t)w * h * 3); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 3; k++) { int t = 0; for (int j = 0; j < shrink; j++) for (int i = 0; i < shrink; i++) t += px[((size_t)(y * shrink + j) * m.w + x * shrink + i) * 4 + k]; o[((size_t)y * w + x) * 3 + k] = (u8)((t + shrink * shrink / 2) / (shrink * shrink)); } return writePng(path, o.data(), w, h); }
        std::vector<u8> rgb((size_t)m.w * m.h * 3); for (size_t i = 0; i < (size_t)m.w * m.h; i++) for (int k = 0; k < 3; k++) rgb[i * 3 + k] = px[i * 4 + k]; return writePng(path, rgb.data(), m.w, m.h); }
    void bind(VkCommandBuffer c, VkPipeline p, bool gfx = false) { VkPipelineBindPoint bp = gfx ? VK_PIPELINE_BIND_POINT_GRAPHICS : VK_PIPELINE_BIND_POINT_COMPUTE; vkCmdBindPipeline(c, bp, p); vkCmdBindDescriptorSets(c, bp, pl, 0, 1, &ds[fr], 0, 0); }
    void push(VkCommandBuffer c, const Push& p) { vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof p, &p); }
    void waitFrame() { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); }
    // plain: only the canvas, with per pixels to a cell each way, starting at pixel x0, y0
    void draw(VkCommandBuffer c, const Img& to, const std::vector<UiV>& ui, bool plain, int x0 = 0, int y0 = 0, int per = 1) {
        tellHere(); VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = to.v; ca.imageLayout = GEN; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)to.w, (u32)to.h }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)to.w, (float)to.h, 0, 1 }; VkRect2D sr = { { 0, 0 }, ri.renderArea.extent }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); Push p = {}; p.a[0] = plain ? 1.0f : 0.0f; p.a[1] = (float)x0; p.a[2] = (float)y0; p.a[3] = (float)per; bind(c, pView, true); push(c, p); vkCmdDraw(c, 3, 1, 0, 0);
        size_t n = tmin(ui.size(), (size_t)(UI_BYTES / sizeof(UiV))); if (n && !plain) { memcpy(uiB[fr].p, ui.data(), n * sizeof(UiV)); p.a[0] = (float)to.w; p.a[1] = (float)to.h; p.a[2] = uiS; bind(c, pUi, true); push(c, p); VkDeviceSize z = 0; vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &z); vkCmdDraw(c, (u32)n, 1, 0, 0); }
        vkCmdEndRendering(c);
    }
    bool boxed = false;
    // Submits the frame's commands. With a visible window the finished picture is copied to it.
    void finish(bool present) {
        VkCommandBuffer c = cb[fr]; u32 img = 0; if (present && (dirty || !sc)) present = makeSwap(); if (present) { VkResult r = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; present = false; } else VKC(r); }
        if (present) { layout(c, scImg[img], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL); VkImageBlit b = {}; b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; b.srcOffsets[1] = { scr.w, scr.h, 1 }; b.dstOffsets[1] = { (int)scExt.width, (int)scExt.height, 1 };
            // a frame of a video keeps its own shape inside the window
            if (boxed) { const float k = tmin((float)scExt.width / scr.w, (float)scExt.height / scr.h); const int w = tmax(1, (int)(scr.w * k)), h = tmax(1, (int)(scr.h * k)), x = ((int)scExt.width - w) / 2, y = ((int)scExt.height - h) / 2; b.dstOffsets[0] = { x, y, 0 }; b.dstOffsets[1] = { x + w, y + h, 1 }; VkClearColorValue z = { { .03f, .03f, .03f, 1 } }; VkImageSubresourceRange all = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; vkCmdClearColorImage(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &z, 1, &all); sync(c); }
            vkCmdBlitImage(c, scr.i, GEN, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, boxed ? VK_FILTER_LINEAR : VK_FILTER_NEAREST); layout(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); }
        VKC(vkEndCommandBuffer(c)); VKC(vkResetFences(dev, 1, &fence[fr])); VkSemaphoreSubmitInfo wa = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, sa = wa; wa.semaphore = semAcq[fr]; wa.stageMask = sa.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci;
        if (present) { sa.semaphore = semDone[img]; si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wa; si.pSignalSemaphoreInfos = &sa; } VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (present) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); }
        fr = (fr + 1) % FIF;
    }
};
