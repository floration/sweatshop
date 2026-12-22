// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// One frame: upload changed voxel chunks, flood light through them in compute, ray-march the world, draw entities, bloom, UI.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "world.h"
#include "art.h"
#include "shaders_spv.h"

struct EV { vec3 p; float u, v; u32 tag, c, n; };
struct UiV { float x, y, u, v; u32 layer, c; };
struct Cam { vec3 pos, r, u, f; float tx, ty, zn, zf; };
struct Uni { float vp[16], cam[4], right[4], up[4], fwd[4], win[4], sun[4], fog[4], target[4], amb[4], skyA[4], skyB[4], post[4], lp[16][4], lc[16][4]; u32 info[256][4]; };

static void writePng(const char* path, const u8* rgb, int w, int h) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    auto crc = [&](const u8* d, size_t n, u32 c) { c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; };
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); }; auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc((const u8*)ty, 4, 0); c = crc(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion) X(vkEnumerateInstanceLayerProperties)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateComputePipelines) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdClearColorImage) \
 X(vkCmdDraw) X(vkCmdDispatch) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCmdBlitImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, MAXUP = 72, MIPS = 6; static const VkDeviceSize ENT_BYTES = 24 << 20, UI_BYTES = 6 << 20, UPSZ = CV + 512;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; }; struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp; HWND hwnd;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D scExt = {}, in = {}; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, vsync = true; int pixel = 1;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; u64 frameNo = 0;
    Buf entB[FIF], uiB[FIF], ubo[FIF], upB[FIF], readback = {}; Img depth = {}, scene = {}, vol, coarse, light, tex; VkImageView sceneM0 = 0; char shotPath[512] = ""; bool canGrab = false;
    VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler sNear, sLight, sLin; VkPipeline pWorld, pEnt, pTrans, pPost, pUi, pLight;
    static const VkFormat DF = VK_FORMAT_D32_SFLOAT, HF = VK_FORMAT_R16G16B16A16_SFLOAT;
    struct Up { int x, y, z; }; std::vector<Up> ups; int slab = 0;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    VkImageView view(VkImage i, VkFormat f, VkImageViewType t, VkImageAspectFlags a, int mips, int layers) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = i; vi.viewType = t; vi.format = f; vi.subresourceRange.aspectMask = a; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = layers; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); return v; }
    Img makeImg(int w, int h, int d, int layers, int mips, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = d > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = d; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0)); m.v = view(m.i, f, d > 1 ? VK_IMAGE_VIEW_TYPE_3D : layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, asp, mips, layers); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }
    VkShaderModule mod(const u32* c, size_t n) { VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = n; mi.pCode = c; VkShaderModule m; VKC(vkCreateShaderModule(dev, &mi, 0, &m)); return m; }
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, bool dep, bool dw, VkCompareOp op, bool blend, int layout) {
        VkShaderModule m[2] = { mod(vs, vn), mod(fs, fn) }; VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[5] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(EV); VkVertexInputAttributeDescription a[5] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R32_UINT,20},{3,0,VK_FORMAT_R8G8B8A8_UNORM,24},{4,0,VK_FORMAT_R8G8B8A8_SNORM,28} }; memcpy(at, a, sizeof a); na = 5; }
        if (layout == 2) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,8},{2,0,VK_FORMAT_R32_UINT,16},{3,0,VK_FORMAT_R8G8B8A8_UNORM,20} }; memcpy(at, a, sizeof a); na = 4; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = dep; dss.depthWriteEnable = dw; dss.depthCompareOp = op;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = dep ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 dst, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, int mip = 0, int mips = VK_REMAINING_MIP_LEVELS) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = dst; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.baseMipLevel = mip; m.subresourceRange.levelCount = mips; m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    static void mem(VkCommandBuffer c, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 dst, VkAccessFlags2 da) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = dst; m.dstAccessMask = da; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    void begin(VkCommandBuffer c, VkCommandPool p) { VKC(vkResetCommandPool(dev, p, 0)); VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb)); }

    // Test mode only: listen to the Khronos validation layer, if this PC has it.
    bool check = false; int complaints = 0;
    static VKAPI_ATTR VkBool32 VKAPI_CALL complain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void* u) { Renderer* r = (Renderer*)u; if (r->complaints++ < 12) LOG("     vulkan: %.700s", d->pMessage); return VK_FALSE; }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "SATISFY"; ai.apiVersion = VK_API_VERSION_1_3; const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext; const char* val = "VK_LAYER_KHRONOS_validation"; const char* ext3[3] = { ext[0], ext[1], VK_EXT_DEBUG_UTILS_EXTENSION_NAME };
        if (check) { u32 k = 0; vkEnumerateInstanceLayerProperties(&k, 0); std::vector<VkLayerProperties> lp(k + 1); vkEnumerateInstanceLayerProperties(&k, lp.data()); check = false; for (u32 i = 0; i < k; i++) if (!strcmp(lp[i].layerName, val)) check = true; if (check) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &val; ici.enabledExtensionCount = 3; ici.ppEnabledExtensionNames = ext3; } }
        VKC(vkCreateInstance(&ici, 0, &inst));
        if (check) { PFN_vkCreateDebugUtilsMessengerEXT mk = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT mi = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT; mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT; mi.pfnUserCallback = complain; mi.pUserData = this; VkDebugUtilsMessengerEXT ms_; if (mk) VKC(mk(inst, &mi, 0, &ms_)); }
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) { VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !(fp[j].queueFlags & VK_QUEUE_COMPUTE_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; } }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            entB[i] = makeBuf(ENT_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uiB[i] = makeBuf(UI_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); ubo[i] = makeBuf(sizeof(Uni), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT); upB[i] = makeBuf(MAXUP * UPSZ, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        VkDescriptorSetLayoutBinding b[7] = {}; for (int i = 0; i < 7; i++) { b[i].binding = i; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_ALL_GRAPHICS | VK_SHADER_STAGE_COMPUTE_BIT; b[i].descriptorType = i == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : i == 5 ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; } b[5].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 7; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl)); VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 10 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 }, { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2 } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool)); for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); }
        VkPushConstantRange pr3 = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 32 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr3; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_NEAREST; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; sm.maxLod = 8; VKC(vkCreateSampler(dev, &sm, 0, &sNear)); sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &sLight)); sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &sLin));
        VkImageUsageFlags su = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; VkImageAspectFlags ca = VK_IMAGE_ASPECT_COLOR_BIT; vol = makeImg(256, 256, 256, 1, 1, VK_FORMAT_R8_UINT, su, ca); coarse = makeImg(64, 64, 64, 1, 1, VK_FORMAT_R8_UINT, su, ca); light = makeImg(256, 256, 256, 1, 1, VK_FORMAT_R8G8B8A8_UNORM, su | VK_IMAGE_USAGE_STORAGE_BIT, ca); tex = makeImg(16, 16, 1, NLAYER, 5, VK_FORMAT_R8G8B8A8_UNORM, su, ca);
        initImages();
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(full_vert), SPV(world_frag), HF, true, true, VK_COMPARE_OP_ALWAYS, false, 0); pEnt = makePipe(SPV(ent_vert), SPV(ent_frag), HF, true, true, VK_COMPARE_OP_LESS_OR_EQUAL, true, 1); pTrans = makePipe(SPV(ent_vert), SPV(ent_frag), HF, true, false, VK_COMPARE_OP_LESS_OR_EQUAL, true, 1);
        pPost = makePipe(SPV(full_vert), SPV(post_frag), scFmt, false, false, VK_COMPARE_OP_ALWAYS, false, 0); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), scFmt, false, false, VK_COMPARE_OP_ALWAYS, true, 2);
        { VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = mod(SPV(light_comp)); ci.stage.pName = "main"; ci.layout = pl; VKC(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &pLight)); }
        makeSwap();
    }
    void initImages() {
        // pack every texture with its mip chain
        std::vector<u8> px; std::vector<VkBufferImageCopy> rg; std::vector<u32> cur(NLAYER * 256); memcpy(cur.data(), g_tex, NLAYER * 1024); int w = 16;
        for (int m = 0; m < 5; m++) { VkBufferImageCopy r = {}; r.bufferOffset = px.size(); r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.mipLevel = m; r.imageSubresource.layerCount = NLAYER; r.imageExtent.width = r.imageExtent.height = w; r.imageExtent.depth = 1; rg.push_back(r); px.insert(px.end(), (u8*)cur.data(), (u8*)(cur.data() + (size_t)NLAYER * w * w)); if (w == 1) break;
            int h = w / 2; std::vector<u32> nx((size_t)NLAYER * h * h); for (int l = 0; l < NLAYER; l++) for (int y = 0; y < h; y++) for (int x = 0; x < h; x++) { float s[3] = {}, a = 0; for (int k = 0; k < 4; k++) { u32 c = cur[(size_t)l * w * w + (y * 2 + (k >> 1)) * w + x * 2 + (k & 1)]; float al = (c >> 24) / 255.0f; a += al; for (int e = 0; e < 3; e++) s[e] += (c >> (e * 8) & 255) * al; } nx[(size_t)l * h * h + y * h + x] = a > 0 ? rgba((int)(s[0] / a), (int)(s[1] / a), (int)(s[2] / a), (int)(a * 63.75f)) : 0; } cur.swap(nx); w = h; }
        Buf s = makeBuf(px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(s.p, px.data(), px.size()); VkCommandBuffer c = cb[0]; begin(c, pool[0]);
        VkImage im[4] = { vol.i, coarse.i, light.i, tex.i }; for (VkImage i : im) bar(c, i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkClearColorValue z = {}; VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; for (int i = 0; i < 3; i++) vkCmdClearColorImage(c, im[i], VK_IMAGE_LAYOUT_GENERAL, &z, 1, &r); vkCmdCopyBufferToImage(c, s.b, tex.i, VK_IMAGE_LAYOUT_GENERAL, (u32)rg.size(), rg.data());
        VKC(vkEndCommandBuffer(c)); VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s);
    }
    void writeSets() {
        for (int i = 0; i < FIF; i++) { VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(Uni) }; const VkImageLayout G = VK_IMAGE_LAYOUT_GENERAL; VkDescriptorImageInfo ii[7] = { {}, { sNear, vol.v, G }, { sNear, coarse.v, G }, { sLight, light.v, G }, { sNear, tex.v, G }, { 0, light.v, G }, { sLin, scene.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } }; VkWriteDescriptorSet w[7] = {};
            for (int k = 0; k < 7; k++) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = ds[i]; w[k].dstBinding = k; w[k].descriptorCount = 1; w[k].descriptorType = k == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : k == 5 ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; if (k) w[k].pImageInfo = &ii[k]; else w[k].pBufferInfo = &bi; } vkUpdateDescriptorSets(dev, 7, w, 0, 0); }
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); if (!vsync) for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i];
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; canGrab = (c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) != 0; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (canGrab ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0);
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e;
        for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); scView[i] = view(scImg[i], scFmt, VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1); }
        if (sceneM0) vkDestroyImageView(dev, sceneM0, 0); freeImg(depth); freeImg(scene); in.width = tmax(64u, (e.width + pixel - 1) / pixel); in.height = tmax(64u, (e.height + pixel - 1) / pixel); depth = makeImg(in.width, in.height, 1, 1, 1, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        scene = makeImg(in.width, in.height, 1, 1, MIPS, HF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT); sceneM0 = view(scene.i, HF, VK_IMAGE_VIEW_TYPE_2D, VK_IMAGE_ASPECT_COLOR_BIT, 1, 1); writeSets(); dirty = false; return true;
    }
    // Stage one 32^3 chunk for upload this frame. top is the 32x32 sky map for it (null = all open sky).
    bool queueChunk(int cx, int ly, int cz, const u8* b, const i16* top) {
        if ((int)ups.size() >= MAXUP) return false; u8* d = upB[fr].p + ups.size() * UPSZ; u8* co = d + CV; if (!b) { memset(d, 1, CV); memset(co, 0, 512); }
        else { memset(co, 0, 512); static bool vis[256]; static bool init = false; if (!init) { init = true; for (int i = 0; i < 256; i++) vis[i] = (BD[i].fl & F_RAY) != 0; }
            for (int z = 0; z < 32; z++) for (int y = 0; y < 32; y++) { const u8* s = b + y * 32 + z * 1024; u8* o = d + y * 32 + z * 1024; int wy = ly * 32 + y; const i16* t = top + (cz * 32 + z) * 256 + cx * 32; u8* cc = co + (y >> 2) * 8 + (z >> 2) * 64; for (int x = 0; x < 32; x++) { u8 v = s[x]; o[x] = v ? v : (wy > t[x] ? 1 : 0); if (vis[v]) cc[x >> 2] = 1; } } }
        Up u = { cx, ly & 7, cz }; ups.push_back(u); return true;
    }
    bool ready = false;
    // Waits for this frame's buffers; must come before queueChunk.
    // waited: milliseconds spent standing still for the graphics card or the desktop, so the test can tell our own cost apart
    double waited = 0; static double tick() { LARGE_INTEGER t, f; QueryPerformanceCounter(&t); QueryPerformanceFrequency(&f); return t.QuadPart * 1000.0 / f.QuadPart; }
    bool beginFrame() { if (dirty && !makeSwap()) return false; if (!ready) { double t0 = tick(); VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); waited += tick() - t0; ups.clear(); ready = true; } return true; }
    void frame(const Uni& U, const std::vector<EV>& ent, const std::vector<EV>& trans, const std::vector<UiV>& ui, bool world) {
        u32 img; double t0 = tick(); VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); waited += tick() - t0; if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (ar < 0) VKC(ar);
        VKC(vkResetFences(dev, 1, &fence[fr])); ready = false; frameNo++; VkCommandBuffer c = cb[fr]; begin(c, pool[fr]); memcpy(ubo[fr].p, &U, sizeof U); const auto T = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT; const auto CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; const auto FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        const VkAccessFlags2 RW = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        if (!ups.empty()) {
            mem(c, CS | FS, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT); std::vector<VkBufferImageCopy> a, b; for (size_t i = 0; i < ups.size(); i++) { VkBufferImageCopy r = {}; r.bufferOffset = i * UPSZ; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageOffset.x = ups[i].x * 32; r.imageOffset.y = ups[i].y * 32; r.imageOffset.z = ups[i].z * 32; r.imageExtent.width = r.imageExtent.height = r.imageExtent.depth = 32; a.push_back(r); r.bufferOffset += CV; r.imageOffset.x /= 4; r.imageOffset.y /= 4; r.imageOffset.z /= 4; r.imageExtent.width = r.imageExtent.height = r.imageExtent.depth = 8; b.push_back(r); }
            vkCmdCopyBufferToImage(c, upB[fr].b, vol.i, VK_IMAGE_LAYOUT_GENERAL, (u32)a.size(), a.data()); vkCmdCopyBufferToImage(c, upB[fr].b, coarse.i, VK_IMAGE_LAYOUT_GENERAL, (u32)b.size(), b.data()); mem(c, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, CS | FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); ups.clear();
        }
        if (world) {
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pLight); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &ds[fr], 0, 0); mem(c, FS | CS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | RW, CS, RW);
            auto disp = [&](int x, int y, int z, int w, int h, int d) { int p[8] = { x, y, z, 0, w, h, d, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 32, p); vkCmdDispatch(c, (w + 7) / 8, (h + 3) / 4, (d + 7) / 8); mem(c, CS, RW, CS | FS, RW | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); };
            int x = (int)U.cam[0] - 48, y = (int)U.cam[1] - 36, z = (int)U.cam[2] - 48; for (int i = 0; i < 3; i++) disp(x, y, z, 96, 72, 96); int lo = (int)U.win[0], hi = (int)U.win[1], n = tmax(1, (hi - lo) / 16); slab = (slab + 1) % n; disp(0, lo + slab * 16, 0, 256, 16, 256);
        }
        VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; const auto CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; const auto CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT; const auto ZS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const auto ZA = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        bar(c, scene.i, UN, CA, FS | T, 0, CO, CW | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1); bar(c, depth.i, UN, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, ZS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, ZS, ZA, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneM0; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depth.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = in; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); VkDeviceSize zero = 0;
        VkViewport vp = { 0, 0, (float)in.width, (float)in.height, 0, 1 }; VkRect2D sr = { {0, 0}, in }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
        if (world) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); vkCmdDraw(c, 3, 1, 0, 0); size_t cap = ENT_BYTES / sizeof(EV), n1 = tmin(ent.size(), cap), n2 = tmin(trans.size(), cap - n1); if (n1) memcpy(entB[fr].p, ent.data(), n1 * sizeof(EV)); if (n2) memcpy(entB[fr].p + n1 * sizeof(EV), trans.data(), n2 * sizeof(EV)); vkCmdBindVertexBuffers(c, 0, 1, &entB[fr].b, &zero);
            if (n1) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pEnt); vkCmdDraw(c, (u32)n1, 1, 0, 0); } if (n2) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTrans); vkCmdDraw(c, (u32)n2, 1, (u32)n1, 0); } }
        vkCmdEndRendering(c);
        // bloom comes from the scene's own mip chain
        bar(c, scene.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, T, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1); int w = in.width, h = in.height;
        for (int m = 1; m < MIPS; m++) { bar(c, scene.i, UN, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, FS | T, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, m, 1); VkImageBlit bl = {}; bl.srcSubresource.aspectMask = bl.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bl.srcSubresource.mipLevel = m - 1; bl.dstSubresource.mipLevel = m; bl.srcSubresource.layerCount = bl.dstSubresource.layerCount = 1; bl.srcOffsets[1].x = w; bl.srcOffsets[1].y = h; bl.srcOffsets[1].z = 1; w = tmax(1, w / 2); h = tmax(1, h / 2); bl.dstOffsets[1].x = w; bl.dstOffsets[1].y = h; bl.dstOffsets[1].z = 1;
            vkCmdBlitImage(c, scene.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scene.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_LINEAR); bar(c, scene.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, T, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, m, 1); }
        bar(c, scene.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        bar(c, scImg[img], UN, CA, CO, 0, CO, CW); ca.imageView = scView[img]; ri.renderArea.extent = scExt; ri.pDepthAttachment = 0; vkCmdBeginRendering(c, &ri); vp.width = (float)scExt.width; vp.height = (float)scExt.height; sr.extent = scExt; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdDraw(c, 3, 1, 0, 0); size_t nu = tmin(ui.size(), (size_t)(UI_BYTES / sizeof(UiV)));
        if (nu) { memcpy(uiB[fr].p, ui.data(), nu * sizeof(UiV)); float sz[8] = { (float)scExt.width, (float)scExt.height }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 32, sz); vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &zero); vkCmdDraw(c, (u32)nu, 1, 0, 0); }
        vkCmdEndRendering(c); bool grab = shotPath[0] && canGrab;
        if (grab) { VkDeviceSize need = (VkDeviceSize)scExt.width * scExt.height * 4; if (readback.size < need) { freeBuf(readback); readback = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT); }
            bar(c, scImg[img], CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, T, VK_ACCESS_2_TRANSFER_READ_BIT); VkBufferImageCopy rg = {}; rg.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; rg.imageSubresource.layerCount = 1; rg.imageExtent.width = scExt.width; rg.imageExtent.height = scExt.height; rg.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &rg); bar(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, T, 0, VK_PIPELINE_STAGE_2_NONE, 0); }
        else bar(c, scImg[img], CA, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, CO, CW, VK_PIPELINE_STAGE_2_NONE, 0);
        VKC(vkEndCommandBuffer(c)); VkSemaphoreSubmitInfo wsi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; wsi.semaphore = semAcq[fr]; wsi.stageMask = CO; VkSemaphoreSubmitInfo ssi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ssi.semaphore = semDone[img]; ssi.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wsi; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ssi; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; t0 = tick(); VkResult r = vkQueuePresentKHR(q, &pi); waited += tick() - t0; if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r);
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); int W = scExt.width, H = scExt.height; std::vector<u8> rgb((size_t)W * H * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < (size_t)W * H; i++) { const u8* s = readback.p + i * 4; rgb[i * 3] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2]; } writePng(shotPath, rgb.data(), W, H); shotPath[0] = 0; }
        fr = (fr + 1) % FIF;
    }
};
static void makeUniCam(Uni& p, const Cam& c, float time) {
    float ix = 1 / c.tx, iy = -1 / c.ty, A = c.zf / (c.zf - c.zn), B = -c.zn * c.zf / (c.zf - c.zn); const float* r = &c.r.x; const float* up = &c.u.x; const float* fw = &c.f.x;
    for (int k = 0; k < 3; k++) { p.vp[k * 4 + 0] = r[k] * ix; p.vp[k * 4 + 1] = up[k] * iy; p.vp[k * 4 + 2] = fw[k] * A; p.vp[k * 4 + 3] = fw[k]; } p.vp[12] = p.vp[13] = 0; p.vp[14] = B; p.vp[15] = 0;
    p.cam[0] = c.pos.x; p.cam[1] = c.pos.y; p.cam[2] = c.pos.z; p.cam[3] = time; vec3 R = c.r * c.tx, U = c.u * c.ty; p.right[0] = R.x; p.right[1] = R.y; p.right[2] = R.z; p.up[0] = U.x; p.up[1] = U.y; p.up[2] = U.z; p.fwd[0] = c.f.x; p.fwd[1] = c.f.y; p.fwd[2] = c.f.z; p.fwd[3] = c.zn; p.win[3] = c.zf;
}
