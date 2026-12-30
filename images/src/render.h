// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// One pass, 4x MSAA, two colors: heads, then the sheets, then everything that is pen strokes.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "bust.h"
#include "shaders_spv.h"

struct InkV { float x, y, z, ink; };
struct Globals { float vp[16], cam[4], right[4], up[4], fg[4], bg[4], misc[4], eyeP[4][4], eyeD[4][4], shC[8][4], shU[8][4], shV[8][4], head[2][16], gaze[4][4]; int cnt[4]; float frame[4], fwd[4], tab[4], paw[4], card[4][4], cardX[4][4]; };
struct PulpDraw { int i[4]; float f[4], h[4]; int n; bool write; };
struct HeadDraw { int slot, back; bool shut; float gx, gy; };
struct FrameIn { Globals g; std::vector<HeadDraw> heads; std::vector<InkV> world, over; bool creep = false; float pen = 3; int world3 = 0; std::vector<PulpDraw> pulp; };   // world3: 0 the diagram, 1 the cover, 2 the table

static u32 crc32b(const u8* d, size_t n, u32 c) { static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; } c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c; }
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (;;) { size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size(); z.push_back(last); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break; }
    u32 ad = (b << 16) | a; for (int i = 24; i >= 0; i -= 8) z.push_back((u8)(ad >> i)); FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc32b((const u8*)ty, 4, 0); if (n) c = crc32b(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}

#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) \
 X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetDepthWriteEnable) \
 X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBuffer) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
X(vkCreateInstance) X(vkEnumerateInstanceVersion) VK_INST(X) VK_DEV(X)
#undef X
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\nrender.h:%d", (int)r_, #e, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2; static const VkDeviceSize VB = 12 * 1024 * 1024;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; }; struct Img { VkImage i; VkDeviceMemory m; VkImageView v; }; struct Push { int i[4]; float f[4], h[4]; };
    HMODULE dll = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp; HWND hwnd = 0;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D ext; std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkSemaphore> semDone; bool dirty = false, headless = false; int headW = 1600, headH = 900;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; char shotPath[512] = "";
    Buf vb, ib, inkB[FIF], gB[FIF], readback = {}; Img color = {}, depth = {}, own = {}; VkPipelineLayout pl; VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkPipeline pMesh, pSheet, pInk, pOver, pPulp, pTable; Mesh mesh[2]; u32 first[2], count[2]; int base[2];

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool gpu = false) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, gpu ? VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT : VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (!gpu) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits s) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = s; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0)); m.v = view(m.i, f, asp); return m;
    }
    VkImageView view(VkImage i, VkFormat f, VkImageAspectFlags asp) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); return v; }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }

    enum { PS_MESH, PS_SHEET, PS_INK, PS_OVER, PS_PULP, PS_TABLE };
    VkPipeline makePipe(int kind, const u32* vs, size_t vn, const u32* fs, size_t fn) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, kind == PS_MESH ? (u32)sizeof(MV) : (u32)sizeof(InkV), VK_VERTEX_INPUT_RATE_VERTEX }; const VkVertexInputAttributeDescription A[3] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32_SFLOAT, 24 } }, I = { 0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0 };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (kind != PS_SHEET && kind < PS_PULP) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = kind == PS_MESH ? 3 : 1; vi.pVertexAttributeDescriptions = kind == PS_MESH ? A : &I; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1; VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
        VkPipelineDepthStencilStateCreateInfo dz = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dz.depthTestEnable = kind != PS_OVER && kind != PS_TABLE; dz.depthWriteEnable = kind == PS_MESH || kind == PS_PULP; dz.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (kind == PS_SHEET || kind == PS_PULP) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba; VkDynamicState dy[3] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = kind == PS_PULP ? 3 : 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &scFmt; ri.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dz; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, VkPipelineStageFlags2 src = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = src; m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccessMask = src == VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT ? VK_ACCESS_2_MEMORY_WRITE_BIT : 0; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void begin(VkCommandBuffer c) { VkCommandBufferBeginInfo bb = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bb.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bb)); }

    // both faces are sculpted here, one thread each
    void sculpt() { HANDLE h = CreateThread(0, 0, [](LPVOID p) -> DWORD { Bust b; b.shut = true; b.build(*(Mesh*)p); return 0; }, &mesh[1], 0, 0); Bust b; b.build(mesh[0]); WaitForSingleObject(h, INFINITE); CloseHandle(h); }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); PFN_vkGetInstanceProcAddr gip = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gip) fatal("vulkan-1.dll is broken");
        vkCreateInstance = (PFN_vkCreateInstance)gip(0, "vkCreateInstance"); vkEnumerateInstanceVersion = (PFN_vkEnumerateInstanceVersion)gip(0, "vkEnumerateInstanceVersion"); u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed. Update the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "BLIND SIDE"; ai.apiVersion = VK_API_VERSION_1_3; const char* xt[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME }; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = xt; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gip(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf)); u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; std::string name;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data()); for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int s = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (s > best) { best = s; pd = pds[i]; qf = j; name = p.deviceName; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", name.c_str()); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i])); VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            inkB[i] = makeBuf(VB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); gB[i] = makeBuf(sizeof(Globals), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        }
        { u32 k = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, 0); std::vector<VkSurfaceFormatKHR> f(k + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &k, f.data()); scFmt = f[0].format; for (u32 i = 0; i < k; i++) if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f[i].format; break; } }
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 }; VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 1; dl.pBindings = &b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF; dp.poolSizeCount = 1; dp.pPoolSizes = &ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < FIF; i++) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); VkDescriptorBufferInfo bi = { gB[i].b, 0, VK_WHOLE_SIZE }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
        VkPushConstantRange pc = { VF, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; li.setLayoutCount = 1; li.pSetLayouts = &dsl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        pMesh = makePipe(PS_MESH, SPV(mesh_vert), SPV(mesh_frag)); pSheet = makePipe(PS_SHEET, SPV(sheet_vert), SPV(sheet_frag)); pInk = makePipe(PS_INK, SPV(ink_vert), SPV(ink_frag)); pOver = makePipe(PS_OVER, SPV(ink_vert), SPV(ink_frag));
        { DWORD a = GetTickCount(); pPulp = makePipe(PS_PULP, SPV(pulp_vert), SPV(pulp_frag)); DWORD b = GetTickCount(); pTable = makePipe(PS_TABLE, SPV(table_vert), SPV(table_frag)); LOG("shaders: cover %d ms, table %d ms", (int)(b - a), (int)(GetTickCount() - b)); }
        DWORD t0 = GetTickCount(); sculpt(); LOG("sculpted in %d ms", (int)(GetTickCount() - t0)); VkDeviceSize vs = 0, is = 0; for (int k = 0; k < 2; k++) { base[k] = (int)(vs / sizeof(MV)); first[k] = (u32)(is / 4); count[k] = (u32)mesh[k].ix.size(); vs += mesh[k].v.size() * sizeof(MV); is += mesh[k].ix.size() * 4; }
        vb = makeBuf(vs, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); ib = makeBuf(is, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); Buf st = makeBuf(vs + is, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); for (int k = 0; k < 2; k++) { memcpy(st.p + base[k] * sizeof(MV), mesh[k].v.data(), mesh[k].v.size() * sizeof(MV)); memcpy(st.p + vs + first[k] * 4, mesh[k].ix.data(), mesh[k].ix.size() * 4); }
        VkCommandBuffer c = cb[0]; begin(c); VkBufferCopy r1 = { 0, 0, vs }, r2 = { vs, 0, is }; vkCmdCopyBuffer(c, st.b, vb.b, 1, &r1); vkCmdCopyBuffer(c, st.b, ib.b, 1, &r2); VKC(vkEndCommandBuffer(c)); VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c; VkSubmitInfo2 su = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; su.commandBufferInfoCount = 1; su.pCommandBufferInfos = &cbi; VKC(vkQueueSubmit2(q, 1, &su, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(st); makeSwap();
    }
    bool makeSwap() {
        VKC(vkDeviceWaitIdle(dev)); auto fin = [&]() { freeImg(color); freeImg(depth); color = makeImg(ext.width, ext.height, scFmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_4_BIT); depth = makeImg(ext.width, ext.height, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, VK_SAMPLE_COUNT_4_BIT); dirty = false; return true; };
        if (headless) { freeImg(own); ext.width = headW; ext.height = headH; own = makeImg(headW, headH, scFmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT); scImg.assign(1, own.i); scView.assign(1, own.v); return fin(); }
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if (f[i].format == scFmt) { sf = f[i]; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns));
        for (auto s : semDone) vkDestroySemaphore(dev, s, 0); for (auto v : scView) vkDestroyImageView(dev, v, 0); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e; vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); scView.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); scView[i] = view(scImg[i], scFmt, VK_IMAGE_ASPECT_COLOR_BIT); }
        return fin();
    }
    void frame(FrameIn& in) {
        if (dirty && !makeSwap()) return; VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); u32 img = 0; VkResult ar = headless ? VK_SUCCESS : vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fr], VK_NULL_HANDLE, &img); if (ar == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (ar < 0) VKC(ar);
        VKC(vkResetFences(dev, 1, &fence[fr])); VkCommandBuffer c = cb[fr]; VKC(vkResetCommandPool(dev, pool[fr], 0)); begin(c); *(Globals*)gB[fr].p = in.g;
        const u32 cap = (u32)(VB / sizeof(InkV)) / 3 * 3; u32 nw = tmin((u32)in.world.size(), cap), no = tmin((u32)in.over.size(), cap - nw); if (nw) memcpy(inkB[fr].p, in.world.data(), nw * sizeof(InkV)); if (no) memcpy(inkB[fr].p + nw * sizeof(InkV), in.over.data(), no * sizeof(InkV));
        bar(c, scImg[img], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT); bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL); bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = color.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = scView[img]; ca.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; for (int i = 0; i < 3; i++) ca.clearValue.color.float32[i] = in.g.bg[i]; ca.clearValue.color.float32[3] = 1;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depth.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)ext.width, (float)ext.height, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp); VkRect2D sr = { { 0, 0 }, ext }; vkCmdSetScissor(c, 0, 1, &sr); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
        auto push = [&](int a, int b, int d, float x = 0, float y = 0, float z = 0) { Push p = { { a, b, d, 0 }, { x, y, z, 0 }, {} }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof p, &p); }; VkDeviceSize zero = 0;
        if (in.world3 == 2) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTable); push(0, 0, 0); vkCmdDraw(c, 6, 1, 0, 0); }
        if (in.world3 == 1) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPulp);
        if (in.world3 == 1) for (const PulpDraw& d : in.pulp) { vkCmdSetDepthWriteEnable(c, d.write); Push p; memcpy(p.i, d.i, 16); memcpy(p.f, d.f, 16); memcpy(p.h, d.h, 16); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof p, &p); vkCmdDraw(c, d.n, 1, 0, 0); }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh); vkCmdBindVertexBuffers(c, 0, 1, &vb.b, &zero); vkCmdBindIndexBuffer(c, ib.b, 0, VK_INDEX_TYPE_UINT32);
        for (int pass = 1; pass >= 0; pass--) for (const HeadDraw& h : in.heads) { push(pass, h.slot, h.back, in.pen, h.gx, h.gy); int k = h.shut; vkCmdDrawIndexed(c, count[k], 1, first[k], base[k], 0); }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSheet); for (int i = 0; i < in.g.cnt[0]; i++) { push(i, 0, 0); vkCmdDraw(c, 6, 1, 0, 0); }
        vkCmdBindVertexBuffers(c, 0, 1, &inkB[fr].b, &zero); if (nw) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pInk); vkCmdDraw(c, nw, 1, 0, 0); }
        if (in.creep) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSheet); push(-1, 0, 0); vkCmdDraw(c, 6, 1, 0, 0); } if (no) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pOver); vkCmdDraw(c, no, 1, nw, 0); } vkCmdEndRendering(c);
        bool grab = shotPath[0] && headless; bar(c, scImg[img], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, headless ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        if (grab) { VkDeviceSize need = (VkDeviceSize)ext.width * ext.height * 4; if (readback.size < need) { freeBuf(readback); readback = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT); } VkBufferImageCopy rg = {}; rg.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; rg.imageSubresource.layerCount = 1; rg.imageExtent.width = ext.width; rg.imageExtent.height = ext.height; rg.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, scImg[img], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &rg); }
        VKC(vkEndCommandBuffer(c)); VkSemaphoreSubmitInfo wsi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; wsi.semaphore = semAcq[fr]; wsi.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; VkSemaphoreSubmitInfo ssi = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ssi.semaphore = headless ? VK_NULL_HANDLE : semDone[img]; ssi.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo cbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; cbi.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &cbi; if (!headless) { si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &wsi; si.pSignalSemaphoreInfos = &ssi; } VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (!headless) { VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img; VkResult r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) VKC(r); }
        if (grab) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, UINT64_MAX)); int w2 = ext.width, h2 = ext.height; std::vector<u8> rgb((size_t)w2 * h2 * 3); bool bgr = scFmt == VK_FORMAT_B8G8R8A8_UNORM; for (size_t i = 0; i < (size_t)w2 * h2; i++) { const u8* s = readback.p + i * 4; rgb[i * 3] = bgr ? s[2] : s[0]; rgb[i * 3 + 1] = s[1]; rgb[i * 3 + 2] = bgr ? s[0] : s[2]; } writePng(shotPath, rgb.data(), w2, h2); shotPath[0] = 0; }
        fr = (fr + 1) % FIF;
    }
};
