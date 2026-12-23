// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed.
// Per frame: a shadow map; the scene in HDR at 4x MSAA (metal and wood, then the ray-traced stones, then glow and smoke);
// a quarter-size bloom; the grade; and the interface on top at full resolution.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

struct Vtx { float x, y, z; i16 n[4]; u8 c[4]; u8 m[4]; float u, v; };
struct UiV { float x, y, a[4], b[4]; u8 c[4]; };
struct GemInst { float r0[4], r1[4], r2[4], ab[4], info[4], ex[4], fx[4], c2[4], gl[4], sell[4], band[3][4]; };
struct FrameDesc {
    float time; vec3 cam, r, u, f; float tx, ty; vec3 sun, shadowC; float shadowR, fade; int gemRays, light, real = 0;   // real: rays per pixel for the lab's traced stone (gem 0), or 0
    int nreal = 0;   // set in jewelry: how many of the first gems are traced, with metal in front of them and behind
    int photons = 0, view = 0; vec3 lamp; float lampDist = 12, split = 0;   // photons: how many to send through the stone onto the things around it, or 0 for no table. view, split: see table.glsl
    std::vector<Vtx> world, gem, fx; std::vector<GemInst> gems; std::vector<float> planes; std::vector<UiV> ui;
    void clear() { world.clear(); gem.clear(); fx.clear(); gems.clear(); planes.clear(); ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceFormatProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdFillBuffer) X(vkCmdCopyBuffer) \
 X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SHADOW = 2048;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct Ubo { float vp[16], shadow[16], cam[4], camR[4], camU[4], camF[4], sun[4], misc[4], lamp[4], tab[4]; };
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf ubo[FIF], vtx[FIF], gemB[FIF], planeB[FIF], readback; Img msc, msd, color, bloom[2], final_, shadow; int W, H, bw, bh;
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost[4]; VkPipelineLayout plScene, plPost, plUi; VkSampler samp, sampShadow;
    VkPipeline pWorld, pGem, pFx, pSky, pBloom, pPost, pUi, pShadow, pTrace, pReal; char shotPath[512];
    Img acc[2]; VkDescriptorSet dsAcc[2]; VkPipelineLayout plTrace; int accK, accN; VkQueryPool clock[FIF]; bool canTime, timed[FIF]; int timedRays[FIF], gpuRays; u64 clockMask; u32 gpuN; float gpuTrace, gpuScene, gpuAll;   // the card's own stopwatch: milliseconds for tracing, for drawing the scene and for everything, in the newest finished frame, and the rays it had
    double accFirst; bool accFresh; u32 accKey, accScene, accSeed; double accRays;  // the traced stone's running average: accK is the newer image, accN the frames it has held still
    static const int TROWS = 6, TBINS = 32; static const VkDeviceSize TBYTES = TROWS * TBINS * 4; VkDescriptorSetLayout dslAcc; Img tacc[2], phot; VkFormat photF; Buf tal, talR[FIF]; u32 talGen[FIF], gen; bool canTable; VkPipeline pPhoton, pTable; double tally[TROWS][TBINS];   // the table view: its running average, this frame's photons, and where they ended up, by wavelength (rows as in photon.vert)
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize VBYTES = 48 * 1024 * 1024, GBYTES = 256 * 1024, PBYTES = 512 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool read = false) {   // read: the CPU reads it back, which is very slow unless the memory is cached
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        if (read) { const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT; for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & want) == want) { ai.memoryTypeIndex = i; break; } }
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    Buf makeLocal(VkDeviceSize size, VkBufferUsageFlags use) { Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); return b; }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int samples = 1) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = (VkSampleCountFlagBits)samples; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // layout: 0 none, 1 scene vertices, 2 interface vertices, 3 none but points. blend: 0 off, 1 premultiplied, 2 sum. depth: 0 off, 1 test, 2 test and write
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, int depth, int blend, int layout, int samples, bool bias = false) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[5] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[5] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R16G16B16A16_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_UNORM,24},{4,0,VK_FORMAT_R32G32_SFLOAT,28} }; memcpy(at, a, sizeof a); na = 5; }
        if (layout == 2) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8},{2,0,VK_FORMAT_R32G32B32A32_SFLOAT,24},{3,0,VK_FORMAT_R8G8B8A8_UNORM,40} }; memcpy(at, a, sizeof a); na = 4; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = layout == 3 ? VK_PRIMITIVE_TOPOLOGY_POINT_LIST : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        if (bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.5f; rs.depthBiasSlopeFactor = 2.0f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = (VkSampleCountFlagBits)samples;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depth > 0; ds.depthWriteEnable = depth > 1; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = blend == 2 ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; if (cf != VK_FORMAT_UNDEFINED) { ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; } ri.depthAttachmentFormat = (samples > 1 || cf == VK_FORMAT_UNDEFINED) ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs) {
        hwnd = w; vsync = vs; shotPath[0] = 0; fr = 0; sc = 0; dirty = false; memset(&color, 0, sizeof(Img)); msc = msd = final_ = shadow = bloom[0] = bloom[1] = acc[0] = acc[1] = color; accK = accN = 0; accKey = accScene = accSeed = 0; accFresh = true; accRays = accFirst = 0; canTime = false; gpuN = 0; gpuRays = 0; gpuTrace = gpuScene = gpuAll = 0; clockMask = 0; memset(&readback, 0, sizeof readback); tacc[0] = tacc[1] = phot = color; talGen[0] = talGen[1] = 0; gen = 1; memset(tally, 0, sizeof tally);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "SHINY"; ai.apiVersion = VK_API_VERSION_1_3; const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; const u32 bits = fp[j].timestampValidBits; clockMask = bits >= 64 ? ~0ull : (1ull << bits) - 1; canTime = bits > 0 && p.limits.timestampPeriod > 0; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx;
        VkPhysicalDeviceFeatures2 have = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; vkGetPhysicalDeviceFeatures2(pd, &have); VkPhysicalDeviceFeatures want = {}; want.vertexPipelineStoresAndAtomics = have.features.vertexPipelineStoresAndAtomics; want.largePoints = have.features.largePoints; di.pEnabledFeatures = &want; canTable = want.vertexPipelineStoresAndAtomics && want.largePoints;
        { VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(pd, VK_FORMAT_R32G32B32A32_SFLOAT, &fp); photF = fp.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT ? VK_FORMAT_R32G32B32A32_SFLOAT : SF; } VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            timed[i] = false; clock[i] = VK_NULL_HANDLE; if (canTime) { VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = 4; VKC(vkCreateQueryPool(dev, &qc, 0, &clock[i])); }
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER; sm.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE; sm.compareEnable = VK_TRUE; sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &sm, 0, &sampShadow));
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutBinding b[5] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VF, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 }, { 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 }, { 3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 }, { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 5; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding ab[4]; for (u32 i = 0; i < 4; i++) { ab[i] = b[1]; ab[i].binding = i; ab[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; } dl.bindingCount = 4; dl.pBindings = ab; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslAcc));
        VkDescriptorSetLayoutBinding pb[2] = { { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 } }; dl.bindingCount = 2; dl.pBindings = pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[3] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF + 16}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 3} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 6; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i])); da.pSetLayouts = &dslPost; for (int i = 0; i < 4; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsPost[i])); da.pSetLayouts = &dslAcc; for (int i = 0; i < 2; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsAcc[i]));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange r1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 }, r2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.pSetLayouts = &dslPost; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &r1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.setLayoutCount = 0; li.pPushConstantRanges = &r2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        VkDescriptorSetLayout two[2] = { dslScene, dslAcc }; VkPushConstantRange r3 = { VF, 0, 32 }; li.setLayoutCount = 2; li.pSetLayouts = two; li.pPushConstantRanges = &r3; VKC(vkCreatePipelineLayout(dev, &li, 0, &plTrace));
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, 2, 0, 1, 4); pGem = makePipe(SPV(gem_vert), SPV(gem_frag), plScene, SF, 2, 0, 1, 4); pFx = makePipe(SPV(world_vert), SPV(fx_frag), plScene, SF, 1, 1, 1, 4); pSky = makePipe(SPV(post_vert), SPV(sky_frag), plScene, SF, 1, 0, 0, 4);
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, 2, 0, 1, 1, true); pBloom = makePipe(SPV(post_vert), SPV(bloom_frag), plPost, SF, 0, 0, 0, 1); pPost = makePipe(SPV(post_vert), SPV(post_frag), plPost, CF, 0, 0, 0, 1); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, 0, 1, 2, 1);
        pTrace = makePipe(SPV(post_vert), SPV(trace_frag), plTrace, VK_FORMAT_R32G32B32A32_SFLOAT, 0, 0, 0, 1); pReal = makePipe(SPV(post_vert), SPV(real_frag), plTrace, SF, 1, 1, 0, 4); pTable = makePipe(SPV(post_vert), SPV(table_frag), plTrace, VK_FORMAT_R32G32B32A32_SFLOAT, 0, 0, 0, 1); pPhoton = canTable ? makePipe(SPV(photon_vert), SPV(photon_frag), plTrace, photF, 0, 2, 3, 1) : VK_NULL_HANDLE;
        tal = makeLocal(TBYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT); for (int i = 0; i < FIF; i++) talR[i] = makeBuf(TBYTES, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(Ubo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT); vtx[i] = makeBuf(VBYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); gemB[i] = makeBuf(GBYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); planeB[i] = makeBuf(PBYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
            VkDescriptorBufferInfo bi[4] = { { ubo[i].b, 0, VK_WHOLE_SIZE }, { gemB[i].b, 0, VK_WHOLE_SIZE }, { planeB[i].b, 0, VK_WHOLE_SIZE }, { tal.b, 0, VK_WHOLE_SIZE } }; VkDescriptorImageInfo ii = { sampShadow, shadow.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet wd[5] = {};
            for (int k = 0; k < 5; k++) { wd[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; wd[k].dstSet = dsScene[i]; wd[k].dstBinding = k; wd[k].descriptorCount = 1; wd[k].descriptorType = b[k].descriptorType; if (k == 1) wd[k].pImageInfo = &ii; else wd[k].pBufferInfo = &bi[k == 0 ? 0 : k - 1]; }
            vkUpdateDescriptorSets(dev, 5, wd, 0, 0); }
        makeSwap();
    }
    bool makeSwap() {   // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]);
        semDone.clear(); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height; bw = tmax(1, W / 4); bh = tmax(1, H / 4); freeImg(msc); freeImg(msd); freeImg(color); freeImg(bloom[0]); freeImg(bloom[1]); freeImg(final_); freeBuf(readback);
        const VkImageUsageFlags CS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        msc = makeImg(W, H, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 4); msd = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, 4); color = makeImg(W, H, SF, CS, VK_IMAGE_ASPECT_COLOR_BIT); for (int i = 0; i < 2; i++) bloom[i] = makeImg(bw, bh, SF, CS, VK_IMAGE_ASPECT_COLOR_BIT);
        final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        VkImageView vs[4][2] = { { color.v, color.v }, { bloom[0].v, bloom[0].v }, { bloom[1].v, bloom[1].v }, { color.v, bloom[0].v } };
        for (int s = 0; s < 4; s++) for (int k = 0; k < 2; k++) { VkDescriptorImageInfo ii = { samp, vs[s][k], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = dsPost[s]; w.dstBinding = k; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
        for (int k = 0; k < 2; k++) { freeImg(acc[k]); acc[k] = makeImg(W, H, VK_FORMAT_R32G32B32A32_SFLOAT, CS, VK_IMAGE_ASPECT_COLOR_BIT); freeImg(tacc[k]); tacc[k] = makeImg(W, H, VK_FORMAT_R32G32B32A32_SFLOAT, CS, VK_IMAGE_ASPECT_COLOR_BIT); } freeImg(phot); phot = makeImg(W, H, photF, CS, VK_IMAGE_ASPECT_COLOR_BIT);
        for (int k = 0; k < 2; k++) { VkImageView av[4] = { acc[k].v, tacc[1 - k].v, tacc[k].v, phot.v }; VkDescriptorImageInfo ii[4]; for (int b = 0; b < 4; b++) {   // set k: the stone so far, the table being drawn this frame, the table so far, this frame's photons
                ii[b].sampler = samp; ii[b].imageView = av[b]; ii[b].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = dsAcc[k]; w.dstBinding = b; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii[b]; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); } } accFresh = true;
        dirty = false; LOG("swapchain %ux%u", e.width, e.height); return true;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void view(VkCommandBuffer c, int w, int h) { VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)w, (u32)h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
    static void mem(VkCommandBuffer c, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) { VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.memoryBarrierCount = 1; d.pMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d); }
    void begin(VkCommandBuffer c, VkImageView v, int w, int h, bool clear = false) { VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri); view(c, w, h); }
    void fillUbo(u8* dst, const FrameDesc& f) {
        Ubo u; memset(&u, 0, sizeof u); const float zn = .1f, zf = 80; float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); vec3 rel = -f.cam; const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[12] = dot(rel, f.r) * ix; u.vp[13] = dot(rel, f.u) * iy; u.vp[14] = dot(rel, f.f) * A + B; u.vp[15] = dot(rel, f.f);
        vec3 fwd = -norm(f.sun), rt = norm(cross(fwd, V(0, 1, 0))), u2 = cross(rt, fwd); float R = f.shadowR, D = R + 12; vec3 C = f.shadowC; float row[3][4] = { { rt.x / R, rt.y / R, rt.z / R, -dot(rt, C) / R }, { u2.x / R, u2.y / R, u2.z / R, -dot(u2, C) / R }, { fwd.x / (2 * D), fwd.y / (2 * D), fwd.z / (2 * D), .5f - dot(fwd, C) / (2 * D) } };
        for (int rr = 0; rr < 3; rr++) for (int c = 0; c < 4; c++) u.shadow[c * 4 + rr] = row[rr][c]; u.shadow[15] = 1;
        memcpy(u.cam, &f.cam, 12); u.cam[3] = f.time; memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.u, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12); memcpy(u.sun, &f.sun, 12); u.misc[0] = (float)f.gemRays; u.misc[1] = (float)W; u.misc[2] = (float)H; u.misc[3] = (float)f.light; u.tab[3] = (float)f.nreal; if (f.photons > 0) { memcpy(u.lamp, &f.lamp, 12); u.lamp[3] = f.lampDist; u.tab[0] = 1; u.tab[1] = (float)f.view; u.tab[2] = f.split; } memcpy(dst, &u, sizeof u);
    }
    void readTally(int i) { if (talGen[i] == gen) { const u32* p = (const u32*)talR[i].p; for (auto& row : tally) for (double& x : row) x += *p++; } talGen[i] = 0; }   // once that frame's fence has been waited for
    void readClock(int i) {   // likewise
        if (!timed[i]) return; timed[i] = false; u64 t[4]; if (vkGetQueryPoolResults(dev, clock[i], 0, 4, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) return;
        auto ms = [&](int a, int b) { return (float)(((t[b] - t[a]) & clockMask) * (double)props.limits.timestampPeriod * 1e-6); }; gpuTrace = ms(0, 1); gpuScene = ms(1, 2); gpuAll = ms(0, 3); gpuRays = timedRays[i]; gpuN++;
    }
    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(ubo[fr].p, f); VkDeviceSize at[4]; u32 cnt[4]; VkDeviceSize pos = 0;
        const void* src[4] = { f.world.data(), f.gem.data(), f.fx.data(), f.ui.data() }; size_t num[4] = { f.world.size(), f.gem.size(), f.fx.size(), f.ui.size() }, sz[4] = { sizeof(Vtx), sizeof(Vtx), sizeof(Vtx), sizeof(UiV) };
        for (int i = 0; i < 4; i++) { size_t nb = num[i] * sz[i]; at[i] = pos; cnt[i] = 0; if (nb && pos + nb <= VBYTES) { memcpy(vtx[fr].p + pos, src[i], nb); pos = (pos + nb + 255) & ~255ull; cnt[i] = (u32)num[i]; } }
        if (f.gems.size() * sizeof(GemInst) > GBYTES || f.planes.size() * 4 > PBYTES) cnt[1] = 0; else { memcpy(gemB[fr].p, f.gems.data(), f.gems.size() * sizeof(GemInst)); memcpy(planeB[fr].p, f.planes.data(), f.planes.size() * 4); }
        const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        const VkAccessFlags2 DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        auto drawV = [&](VkPipeline p, int k) { if (!cnt[k]) return; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdBindVertexBuffers(c, 0, 1, &vtx[fr].b, &at[k]); vkCmdDraw(c, cnt[k], 1, 0, 0); };
        readClock(fr); auto stamp = [&](u32 k) { if (canTime) vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, clock[fr], k); }; if (canTime) vkCmdResetQueryPool(c, clock[fr], 0, 4); stamp(0); timed[fr] = canTime; timedRays[fr] = 0;
        readTally(fr); const bool real = f.real > 0 && !f.gems.empty(), table = real && f.photons > 0 && canTable;
        if (real) {   // one more helping of rays for the traced stone: averaged evenly while nothing moves, blended like a slow shutter while it does
            auto fnv = [](u32 h, const void* p, size_t n) { const u8* b = (const u8*)p; for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u; return h; }; const GemInst& g = f.gems[0]; u32 scene = fnv(fnv(fnv(2166136261u, g.ab, sizeof g - sizeof(float) * 12), f.planes.data(), f.planes.size() * 4), &f.light, 4), key = fnv(scene, g.r0, sizeof(float) * 12); if (f.nreal) { const float c[7] = { f.cam.x, f.cam.y, f.cam.z, f.f.x, f.f.y, f.f.z, f.ty }; key = fnv(key, c, sizeof c); for (int i = 1; i < f.nreal; i++) { scene = fnv(scene, f.gems[i].ab, sizeof g - sizeof(float) * 12); key = fnv(key ^ scene, f.gems[i].r0, sizeof(float) * 12); } } if (table) { float t[3] = { 1, (float)f.view, 0 }, l[9] = { f.lamp.x, f.lamp.y, f.lamp.z, f.split, f.ty, f.cam.x, f.cam.y, f.cam.z, f.lampDist }; scene = fnv(scene, t, sizeof t); key = fnv(fnv(key, t, sizeof t), l, sizeof l); }
            if (accFresh || scene != accScene) memset(tally, 0, sizeof tally); else if (key != accKey) for (auto& row : tally) for (double& x : row) x *= .9; if (accFresh || key != accKey) gen++;
            bool same = !accFresh && key == accKey; float w = same ? (float)(f.real / (accRays + accFirst + f.real)) : !accFresh && scene == accScene ? .45f : 1.f; if (same) accN++; else { accN = 0; accRays = 0; accFirst = f.real; } /* every ray counts the same, however many came with it */ accKey = key; accScene = scene;
            if (!same || accN < 4000) {
                int k = 1 - accK; const VkPipelineStageFlags2 VS = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT; const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; if (accFresh) for (VkImage i : { acc[0].i, acc[1].i, tacc[0].i, tacc[1].i, phot.i }) bar(c, i, UN, RO, FS, 0, FS, SR); accFresh = false;
                if (table) {   // photons first, then the table they fall on; the stone comes last, because it shows both
                    VkDescriptorSet s[2] = { dsScene[fr], dsAcc[accK] }; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plTrace, 0, 2, s, 0, 0); const float sd = (float)((accSeed + 1) & 0xfffff);
                    mem(c, VS | TR, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); vkCmdFillBuffer(c, tal.b, 0, VK_WHOLE_SIZE, 0); mem(c, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VS, VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                    bar(c, phot.i, UN, CA, FS, 0, CO, CW); begin(c, phot.v, W, H, true); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPhoton); float pp[8] = { w, (float)f.photons, sd, same && accN > 2 ? 1.f : 3.f }; vkCmdPushConstants(c, plTrace, VF, 0, 32, pp); vkCmdDraw(c, f.photons, 1, 0, 0); vkCmdEndRendering(c); bar(c, phot.i, CA, RO, CO, CW, FS, SR);
                    mem(c, VS, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, TR, VK_ACCESS_2_TRANSFER_READ_BIT); VkBufferCopy bc = { 0, 0, TBYTES }; vkCmdCopyBuffer(c, tal.b, talR[fr].b, 1, &bc); mem(c, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT); talGen[fr] = gen;
                    bar(c, tacc[k].i, UN, CA, FS, 0, CO, CW); begin(c, tacc[k].v, W, H); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTable); float tp[8] = { same || w >= 1 ? w : .2f, (float)f.real, sd }; vkCmdPushConstants(c, plTrace, VF, 0, 32, tp); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, tacc[k].i, CA, RO, CO, CW, FS, SR); }
                bar(c, acc[k].i, UN, CA, FS, 0, CO, CW); begin(c, acc[k].v, W, H); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTrace); VkDescriptorSet s[2] = { dsScene[fr], dsAcc[accK] }; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plTrace, 0, 2, s, 0, 0);
                float pc[8] = { w, (float)f.real, (float)(++accSeed & 0xfffff) }; vkCmdPushConstants(c, plTrace, VF, 0, 32, pc); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, acc[k].i, CA, RO, CO, CW, FS, SR); accK = k; accRays += f.real; timedRays[fr] = f.real; }
        }
        stamp(1);
        bar(c, shadow.i, UN, DA, FS, 0, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        { VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shadow.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
          VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = ri.renderArea.extent.height = SHADOW; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); view(c, SHADOW, SHADOW); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); drawV(pShadow, 0); vkCmdEndRendering(c); }
        bar(c, shadow.i, DA, RO, DS, DW, FS, SR, VK_IMAGE_ASPECT_DEPTH_BIT); bar(c, msc.i, UN, CA, CO, CW, CO, CW); bar(c, color.i, UN, CA, FS, 0, CO, CW); bar(c, msd.i, UN, DA, DS, DW, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        { VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = msc.v; ca.imageLayout = CA; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = color.v; ca.resolveImageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.imageView = msd.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
          VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); view(c, W, H);
          vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); drawV(pWorld, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
          drawV(pGem, 1); if (real) { VkDescriptorSet s[2] = { dsScene[fr], dsAcc[accK] }; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plTrace, 0, 2, s, 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pReal); vkCmdDraw(c, 3, 1, 0, 0); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); }
          drawV(pFx, 2); vkCmdEndRendering(c); }
        stamp(2); bar(c, color.i, CA, RO, CO, CW, FS, SR);
        for (int k = 0; k < 3; k++) { Img& d = bloom[k == 1 ? 1 : 0]; bar(c, d.i, UN, CA, FS, 0, CO, CW); begin(c, d.v, bw, bh); float pc[8] = { k == 0 ? 1.f / W : k == 1 ? 1.f / bw : 0, k == 0 ? 1.f / H : k == 2 ? 1.f / bh : 0, k ? 1.f : 0.f, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pBloom); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost[k], 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, d.i, CA, RO, CO, CW, FS, SR); }
        bar(c, final_.i, UN, CA, TR, 0, CO, CW); begin(c, final_.v, W, H);
        { float pc[8] = { f.fade }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost[3], 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc); vkCmdDraw(c, 3, 1, 0, 0);
          float res[4] = { (float)W, (float)H, 0, 0 }; vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); drawV(pUi, 3); } vkCmdEndRendering(c);
        bar(c, final_.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, TR, VK_ACCESS_2_TRANSFER_READ_BIT);
        stamp(3); bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], UN, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TR, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkImageBlit bl = {}; bl.srcSubresource.aspectMask = bl.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bl.srcSubresource.layerCount = bl.dstSubresource.layerCount = 1; bl.srcOffsets[1].x = bl.dstOffsets[1].x = W; bl.srcOffsets[1].y = bl.dstOffsets[1].y = H; bl.srcOffsets[1].z = bl.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST); bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0); VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks)
        int w = W, h = H; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(msc); freeImg(msd); freeImg(color); freeImg(bloom[0]); freeImg(bloom[1]); freeImg(final_); freeImg(shadow); freeImg(acc[0]); freeImg(acc[1]); freeImg(tacc[0]); freeImg(tacc[1]); freeImg(phot); freeBuf(tal); for (Buf& b : talR) freeBuf(b); vkDestroyDescriptorSetLayout(dev, dslAcc, 0); vkDestroyPipeline(dev, pTable, 0); if (pPhoton) vkDestroyPipeline(dev, pPhoton, 0); freeBuf(readback); vkDestroyPipeline(dev, pTrace, 0); vkDestroyPipeline(dev, pReal, 0); vkDestroyPipelineLayout(dev, plTrace, 0);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(vtx[i]); freeBuf(gemB[i]); freeBuf(planeB[i]); if (clock[i]) vkDestroyQueryPool(dev, clock[i], 0); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pWorld, pGem, pFx, pSky, pBloom, pPost, pUi, pShadow }; for (VkPipeline x : p) vkDestroyPipeline(dev, x, 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroySampler(dev, samp, 0); vkDestroySampler(dev, sampShadow, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0);
        for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0); for (VkSemaphore s : semOld) vkDestroySemaphore(dev, s, 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
