// gpu.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime; nothing is linked.
// One frame: new particles in, the per-frame fields, N physics steps, then splat, blur, height, shade, bloom, UI.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "font.h"
static const u32 spv_sim[] =
#include "spv/sim.comp.inc"
; static const u32 spv_full[] =
#include "spv/full.vert.inc"
; static const u32 spv_splatv[] =
#include "spv/splat.vert.inc"
; static const u32 spv_splatf[] =
#include "spv/splat.frag.inc"
; static const u32 spv_down[] =
#include "spv/down.frag.inc"
; static const u32 spv_height[] =
#include "spv/height.frag.inc"
; static const u32 spv_scene[] =
#include "spv/scene.frag.inc"
; static const u32 spv_grainv[] =
#include "spv/grain.vert.inc"
; static const u32 spv_grainf[] =
#include "spv/grain.frag.inc"
; static const u32 spv_post[] =
#include "spv/post.frag.inc"
; static const u32 spv_uiv[] =
#include "spv/ui.vert.inc"
; static const u32 spv_uif[] =
#include "spv/ui.frag.inc"
;
static const int GW = 384, GH = 216, NN = GW * GH, MAXP = 240000, MAXE = 65536, MAXQ = 4096, FW = GW * 4, FH = GH * 4;
struct Emit { vec2 x, v; vec4 K; u32 mat; float z, seed, pad; };
struct Quad { vec4 rect, a, col, b; };
struct UBO { vec4 grav, tool, toolv, view, res; i32 cnt[4]; vec4 mats[252], things[96]; };
struct Push { i32 i[4]; float f[4]; };

static void writePng(const char* path, const u8* px, int w, int h) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    auto crc = [&](const u8* d, size_t n, u32 c) { c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; };
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), px + (size_t)y * w * 3, px + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; for (int s = 24; s >= 0; s -= 8) z.push_back((u8)(ad >> s)); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); }; auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc((const u8*)ty, 4, 0); c = crc(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}
#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion) X(vkEnumerateInstanceLayerProperties)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateComputePipelines) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdFillBuffer) X(vkCmdCopyBuffer) \
 X(vkCmdDraw) X(vkCmdDispatch) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr gipa;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Gpu {
    static const int FIF = 2, BM = 6, SM = 6, KERN = 11; static const VkFormat HF = VK_FORMAT_R16G16B16A16_SFLOAT; struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize n; }; struct Img { VkImage i; VkDeviceMemory m; VkImageView v, mv[8]; int mips; };
    VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd; VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D ext = {}; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, vsync = true;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler sLin;
    Buf part, gi, gv, sol, wal, mi, mf, st, ubo[FIF], emB[FIF], uiB[FIF], walUp[FIF], stRd[FIF], readback = {}; Img F[3], blur, ht, scene = {}, font; VkPipeline kern[KERN], pSplat, pDown, pHeight, pScene, pGrain, pPost, pUi; bool canGrab = false, first = true, check = false; int complaints = 0; char shot[512] = "";
    i32 stats[16] = {}; int emitted = 0, head = 0;
    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize n, bool host) {
        Buf b = {}; b.n = n; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = n; ci.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b; }
    VkImageView view(VkImage i, VkFormat f, int base, int n) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)base, (u32)n, 0, 1 }; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); return v; }
    Img makeImg(int w, int h, int mips, VkFormat f) {
        Img m = {}; m.mips = mips; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 }; ci.mipLevels = mips; ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | (f == HF ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : 0); VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0)); m.v = view(m.i, f, 0, mips); for (int k = 0; k < mips; k++) m.mv[k] = view(m.i, f, k, 1); return m; }
    void freeImg(Img& m) { if (!m.i) return; vkDestroyImageView(dev, m.v, 0); for (int k = 0; k < m.mips; k++) vkDestroyImageView(dev, m.mv[k], 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); m = {}; }
    VkShaderModule mod(const u32* c, size_t n) { VkShaderModuleCreateInfo mi_ = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi_.codeSize = n; mi_.pCode = c; VkShaderModule m; VKC(vkCreateShaderModule(dev, &mi_, 0, &m)); return m; }
    VkPipeline pipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, int nc, int blend) { // blend: 0 off, 1 add, 2 alpha
        VkShaderModule m[2] = { mod(vs, vn), mod(fs, fn) }; VkPipelineShaderStageCreateInfo s[2] = {}; for (int i = 0; i < 2; i++) { s[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; s[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; s[i].module = m[i]; s[i].pName = "main"; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState ba[3] = {}; VkFormat cfs[3] = { cf, cf, cf }; for (auto& b : ba) { b.colorWriteMask = 15; b.blendEnable = blend != 0; b.srcColorBlendFactor = blend == 1 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA; b.dstColorBlendFactor = blend == 1 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; b.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; b.dstAlphaBlendFactor = b.dstColorBlendFactor; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = nc; bs.pAttachments = ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = nc; ri.pColorAttachmentFormats = cfs; VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = s; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p; }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b) { VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, VK_REMAINING_MIP_LEVELS, 0, 1 }; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    static void mem(VkCommandBuffer c, VkPipelineStageFlags2 a = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VkPipelineStageFlags2 b = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = a; m.dstStageMask = b; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    static VKAPI_ATTR VkBool32 VKAPI_CALL complain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void* u) { if (((Gpu*)u)->complaints++ < 12) LOG("vulkan: %.900s", d->pMessage); return VK_FALSE; }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gipa) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "BIGBOX"; ai.apiVersion = VK_API_VERSION_1_3; const char* ex[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME }; const char* val = "VK_LAYER_KHRONOS_validation"; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ex;
        if (check) { u32 k = 0; vkEnumerateInstanceLayerProperties(&k, 0); std::vector<VkLayerProperties> lp(k + 1); vkEnumerateInstanceLayerProperties(&k, lp.data()); check = false; for (u32 i = 0; i < k; i++) if (!strcmp(lp[i].layerName, val)) check = true; if (check) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &val; ici.enabledExtensionCount = 3; } LOG("validation layer: %s", check ? "on" : "not installed"); }
        VKC(vkCreateInstance(&ici, 0, &inst));
        if (check) { auto mk = (PFN_vkCreateDebugUtilsMessengerEXT)gipa(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT m = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT; m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; m.pfnUserCallback = complain; m.pUserData = this; VkDebugUtilsMessengerEXT h; if (mk) mk(inst, &m, 0, &h); }
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf)); u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) { VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data()); for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !(fp[j].queueFlags & VK_QUEUE_COMPUTE_BIT)) continue; int s = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (s > best) { best = s; pd = pds[i]; qf = j; props = p; } break; } }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp); float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q); part = makeBuf((VkDeviceSize)MAXP * 96, false); gi = makeBuf(NN * 16 + NN / 4 * 5 * 4 * 2, false); /* the grid, then two lists of big grains by cell */ gv = makeBuf(NN * 16, false); sol = makeBuf(NN * 16, false); wal = makeBuf(NN * 4, false); mi = makeBuf(NN * 48, false); mf = makeBuf(NN * 16 * 7, false); st = makeBuf(64, false);
        for (int i = 0; i < FIF; i++) { VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i])); VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            ubo[i] = makeBuf(sizeof(UBO), true); emB[i] = makeBuf(MAXE * sizeof(Emit), true); uiB[i] = makeBuf(MAXQ * sizeof(Quad), true); walUp[i] = makeBuf(NN * 4, true); stRd[i] = makeBuf(64, true); memset(stRd[i].p, 0, 64); }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        VkDescriptorSetLayoutBinding b[18] = {}; for (int i = 0; i < 18; i++) { b[i].binding = i; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_ALL_GRAPHICS | VK_SHADER_STAGE_COMPUTE_BIT; b[i].descriptorType = i == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : i <= 10 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 18; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl)); VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 14 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 20 } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool)); for (auto& d : ds) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &d)); }
        VkPushConstantRange pr3 = { VK_SHADER_STAGE_ALL_GRAPHICS | VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr3; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; sm.maxLod = 8; VKC(vkCreateSampler(dev, &sm, 0, &sLin));
        for (auto& f : F) f = makeImg(FW, FH, 1, HF); blur = makeImg(FW / 2, FH / 2, BM, HF); ht = makeImg(FW, FH, 1, HF); font = makeImg(Font::W, Font::H, 1, VK_FORMAT_R8_UNORM);
#define SPV(n) spv_##n, sizeof spv_##n
        VkShaderModule cm = mod(SPV(sim)); for (int k = 0; k < KERN; k++) { VkSpecializationMapEntry me = { 0, 0, 4 }; VkSpecializationInfo sp = { 1, &me, 4, &k }; VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = cm; ci.stage.pName = "main"; ci.stage.pSpecializationInfo = &sp; ci.layout = pl; VKC(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &kern[k])); }
        pSplat = pipe(SPV(splatv), SPV(splatf), HF, 3, 1); pDown = pipe(SPV(full), SPV(down), HF, 1, 0); pHeight = pipe(SPV(full), SPV(height), HF, 1, 0); pScene = pipe(SPV(full), SPV(scene), HF, 1, 0); pGrain = pipe(SPV(grainv), SPV(grainf), HF, 1, 2); pPost = pipe(SPV(full), SPV(post), scFmt, 1, 0); pUi = pipe(SPV(uiv), SPV(uif), scFmt, 1, 2); makeSwap();
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); if (!vsync) for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR || (m[i] == VK_PRESENT_MODE_MAILBOX_KHR && pm != VK_PRESENT_MODE_IMMEDIATE_KHR)) pm = m[i];
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; canGrab = (c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (canGrab ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0); ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
        VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e; for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); scView[i] = view(scImg[i], scFmt, 0, 1); }
        freeImg(scene); int sm = 1; while (sm < SM && (tmin(e.width, e.height) >> sm) > 0) sm++; scene = makeImg(e.width, e.height, sm, HF); sceneNew = true;
        for (int i = 0; i < FIF; i++) { VkWriteDescriptorSet w[18] = {}; VkDescriptorBufferInfo bi[11] = { { ubo[i].b }, { part.b }, { gi.b }, { gv.b }, { sol.b }, { wal.b }, { mi.b }, { mf.b }, { st.b }, { emB[i].b }, { uiB[i].b } }; for (auto& x : bi) x.range = VK_WHOLE_SIZE; bi[0].range = sizeof(UBO); VkImageView iv[7] = { F[0].v, F[1].v, F[2].v, blur.v, ht.v, scene.v, font.v }; VkDescriptorImageInfo ii[7];
            for (int k = 0; k < 18; k++) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = ds[i]; w[k].dstBinding = k; w[k].descriptorCount = 1; w[k].descriptorType = k == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : k <= 10 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; if (k <= 10) w[k].pBufferInfo = &bi[k]; else { ii[k - 11] = { sLin, iv[k - 11], VK_IMAGE_LAYOUT_GENERAL }; w[k].pImageInfo = &ii[k - 11]; } } vkUpdateDescriptorSets(dev, 18, w, 0, 0); }
        dirty = false; return true;
    }
    bool sceneNew = true;
    void pass(VkCommandBuffer c, VkImageView* v, int n, u32 w, u32 h, VkImageLayout l, bool clear) {
        VkRenderingAttachmentInfo a[3] = {}; for (int i = 0; i < n; i++) { a[i].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; a[i].imageView = v[i]; a[i].imageLayout = l; a[i].loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; a[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE; }
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { w, h }; ri.layerCount = 1; ri.colorAttachmentCount = n; ri.pColorAttachments = a; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { { 0, 0 }, { w, h } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
    void push(VkCommandBuffer c, const Push& p) { vkCmdPushConstants(c, pl, VK_SHADER_STAGE_ALL_GRAPHICS | VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof p, &p); }
    void run(VkCommandBuffer c, int k, int n, const Push& p) { if (n <= 0) return; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, kern[k]); push(c, p); vkCmdDispatch(c, (n + 255) / 256, 1, 1); mem(c, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT); }

    // sub: physics steps this frame. grainy: any sand, glitter or filings in the box. walls: hand-drawn walls when they changed.
    bool frame(UBO& U, std::vector<Emit>& em, const std::vector<Quad>& ui, int sub, bool wipe, const float* walls, const Font& ft) {
        if (dirty && !makeSwap()) return false; VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); u32 im; VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &im); if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return false; } if (ar < 0) VKC(ar); VKC(vkResetFences(dev, 1, &fence[fr])); memcpy(stats, stRd[fr].p, 64);
        VkCommandBuffer c = cb[fr]; VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb)); const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, GE = VK_IMAGE_LAYOUT_GENERAL; Buf fs = {};
        if (first) { VkImage a[6] = { F[0].i, F[1].i, F[2].i, blur.i, ht.i, font.i }; for (VkImage i : a) bar(c, i, UN, GE); fs = makeBuf(ft.px.size(), true); memcpy(fs.p, ft.px.data(), ft.px.size()); VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageExtent = { (u32)Font::W, (u32)Font::H, 1 }; vkCmdCopyBufferToImage(c, fs.b, font.i, GE, 1, &r); wipe = true; }
        if (sceneNew) { bar(c, scene.i, UN, GE); sceneNew = false; } mem(c);
        if (wipe) { vkCmdFillBuffer(c, part.b, 0, VK_WHOLE_SIZE, 0x1000); /* every slot starts out empty */ vkCmdFillBuffer(c, gi.b, 0, VK_WHOLE_SIZE, 0); vkCmdFillBuffer(c, gv.b, 0, VK_WHOLE_SIZE, 0); vkCmdFillBuffer(c, sol.b, 0, VK_WHOLE_SIZE, 0x42c80000); vkCmdFillBuffer(c, mi.b, 0, VK_WHOLE_SIZE, 0); vkCmdFillBuffer(c, mf.b, 0, VK_WHOLE_SIZE, 0); emitted = head = 0; }
        if (walls) { memcpy(walUp[fr].p, walls, NN * 4); VkBufferCopy r = { 0, 0, NN * 4 }; vkCmdCopyBuffer(c, walUp[fr].b, wal.b, 1, &r); } vkCmdFillBuffer(c, st.b, 0, VK_WHOLE_SIZE, 0); mem(c);
        int ne = tmin((int)em.size(), MAXE); if (sub == 0) ne = 0; if (ne) memcpy(emB[fr].p, em.data(), ne * sizeof(Emit)); Push e0 = { { ne, head, MAXP, 0 }, {} }; head = (head + ne) % MAXP; emitted = tmin(emitted + ne, MAXP); em.erase(em.begin(), em.begin() + ne);
        U.cnt[0] = emitted; memcpy(ubo[fr].p, &U, sizeof U); int nq = tmin((int)ui.size(), MAXQ); memcpy(uiB[fr].p, ui.data(), nq * sizeof(Quad)); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds[fr], 0, 0); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
        if (sub > 0) { Push z = {}; run(c, 3, emitted - ne > 0 ? emitted : 0, z); run(c, 0, ne, e0); run(c, 4, NN, z); run(c, 5, NN, z); run(c, 6, NN, z); run(c, 7, NN, z); for (int k = 0; k < 24; k++) { run(c, 8, NN, z); run(c, 9, NN, z); } run(c, 10, NN, z);
            float dt = U.grav.z; for (int s = 0; s < sub; s++) { Push p = { { s == 0, 0, 0, 0 }, { U.toolv.w - dt * (s + 1), dt * s, 0, 0 } }; run(c, 2, NN, p); run(c, 1, emitted, p); } }
        mem(c); { VkBufferCopy r = { 0, 0, 64 }; vkCmdCopyBuffer(c, st.b, stRd[fr].b, 1, &r); }
        const auto GP = VK_PIPELINE_BIND_POINT_GRAPHICS; VkImageView fv[3] = { F[0].v, F[1].v, F[2].v }; pass(c, fv, 3, FW, FH, GE, true); if (emitted) { vkCmdBindPipeline(c, GP, pSplat); vkCmdDraw(c, emitted * 6, 1, 0, 0); } vkCmdEndRendering(c); mem(c);
        vkCmdBindPipeline(c, GP, pDown); for (int k = 0; k < BM; k++) { Push p = { { k - 1, 0, 0, 0 }, {} }; push(c, p); pass(c, &blur.mv[k], 1, FW / 2 >> k, FH / 2 >> k, GE, false); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); mem(c); }
        pass(c, &ht.v, 1, FW, FH, GE, false); vkCmdBindPipeline(c, GP, pHeight); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); mem(c);
        pass(c, &scene.mv[0], 1, ext.width, ext.height, GE, false); vkCmdBindPipeline(c, GP, pScene); vkCmdDraw(c, 3, 1, 0, 0); if (emitted) { vkCmdBindPipeline(c, GP, pGrain); vkCmdDraw(c, emitted * 6, 2, 0, 0); } vkCmdEndRendering(c); mem(c);
        int w = ext.width, h = ext.height; for (int k = 1; k < scene.mips; k++) { VkImageBlit bl = {}; bl.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)k - 1, 0, 1 }; bl.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)k, 0, 1 }; bl.srcOffsets[1] = { w, h, 1 }; w = tmax(1, w / 2); h = tmax(1, h / 2); bl.dstOffsets[1] = { w, h, 1 }; vkCmdBlitImage(c, scene.i, GE, scene.i, GE, 1, &bl, VK_FILTER_LINEAR); mem(c); }
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; bar(c, scImg[im], UN, CA); pass(c, &scView[im], 1, ext.width, ext.height, CA, true); vkCmdBindPipeline(c, GP, pPost); vkCmdDraw(c, 3, 1, 0, 0); if (nq) { vkCmdBindPipeline(c, GP, pUi); vkCmdDraw(c, nq * 6, 1, 0, 0); } vkCmdEndRendering(c);
        bool grab = shot[0] && canGrab; if (grab) { VkDeviceSize need = (VkDeviceSize)ext.width * ext.height * 4; if (readback.n < need) { if (readback.b) { vkDestroyBuffer(dev, readback.b, 0); vkFreeMemory(dev, readback.m, 0); } readback = makeBuf(need, true); } bar(c, scImg[im], CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL); VkBufferImageCopy r = {}; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; r.imageExtent = { ext.width, ext.height, 1 }; vkCmdCopyImageToBuffer(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &r); bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); } else bar(c, scImg[im], CA, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        VKC(vkEndCommandBuffer(c)); VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkSemaphoreSubmitInfo ss = ws; ss.semaphore = semDone[im]; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r);
        if (first) { VKC(vkDeviceWaitIdle(dev)); vkDestroyBuffer(dev, fs.b, 0); vkFreeMemory(dev, fs.m, 0); first = false; }
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); size_t n = (size_t)ext.width * ext.height; std::vector<u8> px(n * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < n; i++) { const u8* s = readback.p + i * 4; px[i * 3] = s[bgr ? 2 : 0]; px[i * 3 + 1] = s[1]; px[i * 3 + 2] = s[bgr ? 0 : 2]; } writePng(shot, px.data(), ext.width, ext.height); } shot[0] = 0; fr = (fr + 1) % FIF; return true;
    }
};
