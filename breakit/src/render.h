// render.h - raw Vulkan 1.3, vulkan-1.dll opened at run time.
// Startup: paint the material textures, photograph the lot into a cube map, filter it for reflections and ambient light, take shop photos.
// Each frame: three sun shadow cascades, a depth pass, ambient occlusion, the scene in HDR at 4x MSAA, then glass (refracting what is
// behind it) and particles, bloom, film response, interface.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

struct Vtx { float x, y, z; int16_t n[4]; u8 d[4]; u32 c; };   // d: material, grain axis, random, flags (1 broken face, 2 cut-out card)
struct Inst { float r0[4], r1[4], r2[4], x[4]; };
struct PartG { float p[4], ax[4], c[4], m[4]; };
struct UiV { float x, y, a[4], b[4]; u8 c[4]; };
typedef VkDrawIndirectCommand Cmd;

static Inst instOf(const Xf& t, float wear = 0, int flags = 0) { Inst i = { { t.R.r[0].x, t.R.r[0].y, t.R.r[0].z, t.t.x }, { t.R.r[1].x, t.R.r[1].y, t.R.r[1].z, t.t.y }, { t.R.r[2].x, t.R.r[2].y, t.R.r[2].z, t.t.z }, { 0, 0, (float)flags, wear } }; return i; }

struct FrameDesc {
    vec3 cam, r, u, f; float ty = .8f, time = 0, exposure = 1, flash = 0, blur = 0; vec3 sun; float cas[3] = { 6, 20, 64 };
    std::vector<Cmd> opaque, cutout, glass, view, sh[3]; std::vector<Inst> inst; std::vector<PartG> parts; std::vector<UiV> ui;
    void clear() { opaque.clear(); cutout.clear(); glass.clear(); view.clear(); for (auto& s : sh) s.clear(); inst.clear(); parts.clear(); ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkDestroyPipelineCache) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdDrawIndirect) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) \
 X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SHADOW = 2048, TEX = 1024, LAYERS = 22, NBLOOM = 6, ICON = 256, NICON = 96, RAW = 512, PRE = 128; static const int MAXI = 24000, MAXC = 60000, MAXQ = 9000, NQ = 10;
    static const VkDeviceSize VBYTES = 144ull << 20, UBYTES = 6ull << 20;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct Ubo { float vp[16], ivp[16], sh[3][16], cam[4], sun[4], res[4], csm[4], mode[4]; };
    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync = true, dirty = false, curVsync = true, ok = false; HWND hwnd; float scale = 1, curScale = 1;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; u64 frameNo = 0; VkQueryPool qp[FIF]; bool qv[FIF] = {}; float gpuMs[NQ] = {}, cpuMs = 0;
    Buf ubo[FIF], ib[FIF], cmdB[FIF], partB[FIF], uiB[FIF], vb, readback; Img msc, msd, color, scene, depth, aoRaw, ao, final_, bloom[NBLOOM], shadow, alb, nrm, envRaw, env, icons; VkImageView shView[3]; std::vector<VkImageView> iconV;
    int W = 0, H = 0, iw = 0, ih = 0;
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsBlur[FIF], dsPost[NBLOOM * 2 + 2], dsUi, dsRaw; VkPipelineLayout plScene, plPost, plUi; VkSampler samp, sampRep, sampSh, sampNear;
    VkPipeline pWorld, pCut, pGlass, pSky, pPart, pShadow, pDepth, pAo, pPost, pPostF, pUi, pBake, pBakeS, pFilter; char shotPath[512] = {};
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT, AF = VK_FORMAT_R8_UNORM, TF = VK_FORMAT_R8G8B8A8_SRGB;

    // ---- memory helpers
    int memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return (int)i; return -1; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool local = false) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        const VkMemoryPropertyFlags HV = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT; int t = -1; if (local) t = memType(r.memoryTypeBits, HV | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; if (t >= 0) { ai.memoryTypeIndex = t; if (vkAllocateMemory(dev, &ai, 0, &b.m) != VK_SUCCESS) t = -1; }
        if (t < 0) { t = memType(r.memoryTypeBits, HV); if (t < 0) fatal("No suitable GPU memory type"); ai.memoryTypeIndex = t; VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); } VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    VkImageView view(VkImage i, VkFormat f, VkImageViewType t, u32 mip, u32 mips, u32 layer, u32 layers) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = i; vi.viewType = t; vi.format = f; vi.subresourceRange.aspectMask = f == DF ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.baseMipLevel = mip; vi.subresourceRange.levelCount = mips; vi.subresourceRange.baseArrayLayer = layer; vi.subresourceRange.layerCount = layers; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); return v; }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, int samples = 1, int layers = 1, int mips = 1, bool cube = false) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 }; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = (VkSampleCountFlagBits)samples; ci.usage = use; if (cube) ci.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; int t = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (t < 0) t = memType(r.memoryTypeBits, 0); ai.memoryTypeIndex = t; VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        m.v = view(m.i, f, cube ? VK_IMAGE_VIEW_TYPE_CUBE : layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, 0, mips, 0, layers); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }

    // ---- vertex memory: one big buffer, blocks in steps of 12 vertices, freed blocks wait until the GPU is done with them
    std::vector<int> freeV[128]; int topV = 0; struct Dead { u64 f; int at, n; }; std::vector<Dead> deadV;
    static int cls(int n) { return (n + 11) / 12; }
    int allocV(int n) { int c = cls(n), cap = (int)(VBYTES / sizeof(Vtx)); if (c < 128) for (int k = c; k < tmin(128, c * 2 + 1); k++) if (!freeV[k].empty()) { int a = freeV[k].back(); freeV[k].pop_back(); if (k > c) freeV[k - c].push_back(a + c * 12); return a; } if (topV + c * 12 > cap) return -1; int a = topV; topV += c * 12; return a; }
    void releaseV(int at, int n) { deadV.push_back({ frameNo + FIF + 1, at, cls(n) }); }
    void sweepV() { size_t k = 0; for (Dead& d : deadV) if (d.f > frameNo) deadV[k++] = d; else if (d.n < 128) freeV[d.n].push_back(d.at); deadV.resize(k); }
    int upload(const std::vector<Vtx>& v) { int a = allocV((int)v.size()); if (a >= 0) memcpy(vb.p + a * sizeof(Vtx), v.data(), v.size() * sizeof(Vtx)); return a; }

    // compiled shaders are kept in a file next to the exe, so only the first start has to wait for the driver
    std::string cachePath; VkPipelineCache pcache = VK_NULL_HANDLE; size_t cacheN = 0;
    void cacheLoad() {
        std::vector<char> d; if (FILE* f = fopen(cachePath.c_str(), "rb")) { fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); if (n > 32 && n < (64 << 20)) { d.resize(n); if (fread(d.data(), 1, n, f) != (size_t)n) d.clear(); } fclose(f); }
        VkPipelineCacheCreateInfo ci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO }; ci.initialDataSize = d.size(); ci.pInitialData = d.empty() ? 0 : d.data(); if (vkCreatePipelineCache(dev, &ci, 0, &pcache) != VK_SUCCESS) { ci.initialDataSize = 0; ci.pInitialData = 0; VKC(vkCreatePipelineCache(dev, &ci, 0, &pcache)); } cacheN = d.size();
    }
    void cacheSave() {
        size_t n = 0; if (vkGetPipelineCacheData(dev, pcache, &n, 0) == VK_SUCCESS && n && n != cacheN) { std::vector<char> d(n); if (vkGetPipelineCacheData(dev, pcache, &n, d.data()) == VK_SUCCESS) { std::string t = cachePath + std::to_string(GetCurrentProcessId()); if (FILE* f = fopen(t.c_str(), "wb")) { bool ok2 = fwrite(d.data(), 1, n, f) == n; fclose(f); if (!ok2 || !MoveFileExA(t.c_str(), cachePath.c_str(), MOVEFILE_REPLACE_EXISTING)) DeleteFileA(t.c_str()); } } }
        vkDestroyPipelineCache(dev, pcache, 0); pcache = VK_NULL_HANDLE;
    }
    // layout: 0 none, 1 scene, 2 interface. blend: 1 premultiplied. depth: 1 test, 2 test and write
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool hasDepth, int depthM, int blend, int layout, int samples, bool shadowP = false, bool a2c = false) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[4] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R16G16B16A16_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UINT, 20 }, { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, 24 } }; memcpy(at, a, sizeof a); na = 4; }
        if (layout == 2) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[4] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 8 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24 }, { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, 40 } }; memcpy(at, a, sizeof a); na = 4; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST; VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1; if (shadowP) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.2f; rs.depthBiasSlopeFactor = 1.6f; rs.depthClampEnable = VK_TRUE; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = (VkSampleCountFlagBits)samples; ms.alphaToCoverageEnable = a2c;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthM > 0; ds.depthWriteEnable = depthM > 1; ds.depthCompareOp = shadowP ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba; VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; if (cf != VK_FORMAT_UNDEFINED) { ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; } ri.depthAttachmentFormat = hasDepth ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, pcache, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi) {
        hwnd = w; memset(&readback, 0, sizeof readback); Img* im[] = { &msc, &msd, &color, &scene, &depth, &aoRaw, &ao, &final_, &shadow, &alb, &nrm, &envRaw, &env, &icons }; for (Img* i : im) *i = Img(); for (Img& b : bloom) b = Img();
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver."); vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "BREAK IT"; ai.apiVersion = VK_API_VERSION_1_3; const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME }; VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2 || !f2.features.multiDrawIndirect || !f2.features.drawIndirectFirstInstance || !f2.features.depthClamp) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 y = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &y); if (!y || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp); VkPhysicalDeviceFeatures2 have = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; vkGetPhysicalDeviceFeatures2(pd, &have);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; VkPhysicalDeviceFeatures ft = {}; ft.multiDrawIndirect = ft.drawIndirectFirstInstance = ft.depthClamp = VK_TRUE; ft.samplerAnisotropy = have.features.samplerAnisotropy; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; di.pEnabledFeatures = &ft; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i])); VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = NQ; VKC(vkCreateQueryPool(dev, &qc, 0, &qp[i]));
        }
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; sm.maxLod = 16; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        VkSamplerCreateInfo sn = sm; sn.magFilter = sn.minFilter = VK_FILTER_NEAREST; sn.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; VKC(vkCreateSampler(dev, &sn, 0, &sampNear)); VkSamplerCreateInfo sr = sm; sr.addressModeU = sr.addressModeV = sr.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; if (ft.samplerAnisotropy) { sr.anisotropyEnable = VK_TRUE; sr.maxAnisotropy = tmin(8.f, props.limits.maxSamplerAnisotropy); } VKC(vkCreateSampler(dev, &sr, 0, &sampRep)); sm.compareEnable = VK_TRUE; sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &sm, 0, &sampSh));
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; const VkDescriptorType UB = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, SB = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, CI = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        VkDescriptorSetLayoutBinding b[10]; for (u32 i = 0; i < 10; i++) b[i] = { i, i == 0 ? UB : i == 1 || i == 9 ? SB : CI, 1, VF, 0 }; VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 10; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene)); VkDescriptorSetLayoutBinding pb[2] = { { 0, CI, 1, VF, 0 }, { 1, CI, 1, VF, 0 } }; dl.bindingCount = 2; dl.pBindings = pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[3] = { { UB, 8 }, { CI, 96 }, { SB, 16 } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 32; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        auto alloc = [&](VkDescriptorSetLayout l) { VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &l; VkDescriptorSet s; VKC(vkAllocateDescriptorSets(dev, &da, &s)); return s; }; for (int i = 0; i < FIF; i++) { dsScene[i] = alloc(dslScene); dsBlur[i] = alloc(dslScene); } for (auto& s : dsPost) s = alloc(dslPost); dsUi = alloc(dslPost); dsRaw = alloc(dslPost);
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; VkPushConstantRange pc = { VF, 0, 32 }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene)); li.pSetLayouts = &dslPost; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
#define SPV(n) spv_##n, sizeof spv_##n
        // drivers take seconds over the big shaders, so every core gets one
        const VkFormat NO = VK_FORMAT_UNDEFINED; ULONGLONG tp = GetTickCount64(); std::function<void()> mk[] = {
            [&] { pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, true, 2, 0, 1, 4); }, [&] { pCut = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, true, 2, 0, 1, 4, false, true); }, [&] { pGlass = makePipe(SPV(world_vert), SPV(glass_frag), plScene, SF, true, 1, 1, 1, 4); }, [&] { pSky = makePipe(SPV(full_vert), SPV(sky_frag), plScene, SF, true, 1, 0, 0, 4); }, [&] { pPart = makePipe(SPV(part_vert), SPV(part_frag), plScene, SF, true, 1, 1, 0, 4); },
            [&] { pShadow = makePipe(SPV(depth_vert), SPV(depth_frag), plScene, NO, true, 2, 0, 1, 1, true); }, [&] { pDepth = makePipe(SPV(depth_vert), SPV(depth_frag), plScene, NO, true, 2, 0, 1, 1); }, [&] { pAo = makePipe(SPV(full_vert), SPV(ao_frag), plScene, AF, false, 0, 0, 0, 1); },
            [&] { pPost = makePipe(SPV(full_vert), SPV(post_frag), plPost, SF, false, 0, 0, 0, 1); }, [&] { pPostF = makePipe(SPV(full_vert), SPV(post_frag), plPost, CF, false, 0, 0, 0, 1); }, [&] { pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, 0, 1, 2, 1); }, [&] { pBake = makePipe(SPV(full_vert), SPV(bake_frag), plPost, TF, false, 0, 0, 0, 1); }, [&] { pBakeS = makePipe(SPV(full_vert), SPV(bake_frag), plPost, CF, false, 0, 0, 0, 1); }, [&] { pFilter = makePipe(SPV(full_vert), SPV(envfilter_frag), plPost, SF, false, 0, 0, 0, 1); } };
        const int NP = (int)(sizeof mk / sizeof mk[0]); int took[NP]; cacheLoad(); g_pool.parallelFor(NP, [&](int i, int) { ULONGLONG a = GetTickCount64(); mk[i](); took[i] = (int)(GetTickCount64() - a); }); cacheSave(); std::string ts; for (int k : took) ts += " " + std::to_string(k); LOG("pipelines %d ms:%s", (int)(GetTickCount64() - tp), ts.c_str());
        vb = makeBuf(VBYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(Ubo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); ib[i] = makeBuf(MAXI * sizeof(Inst), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); cmdB[i] = makeBuf(MAXC * sizeof(Cmd), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, true); partB[i] = makeBuf(MAXQ * sizeof(PartG), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); uiB[i] = makeBuf(UBYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); }
        const VkImageUsageFlags DS = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; shadow = makeImg(SHADOW, SHADOW, DF, DS, 1, 3); for (int i = 0; i < 3; i++) shView[i] = view(shadow.i, DF, VK_IMAGE_VIEW_TYPE_2D, 0, 1, i, 1);
        ok = true; tp = GetTickCount64(); bakeTextures(); LOG("textures %d ms", (int)(GetTickCount64() - tp)); const VkImageUsageFlags CS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; envRaw = makeImg(RAW, RAW, SF, CS, 1, 6, 8, true); env = makeImg(PRE, PRE, SF, CS, 1, 6, 6, true); icons = makeImg(ICON, ICON, SF, CS, 1, NICON); for (int i = 0; i < NICON; i++) iconV.push_back(view(icons.i, SF, VK_IMAGE_VIEW_TYPE_2D, 0, 1, i, 1));
        once([&](VkCommandBuffer c) { toRO(c, envRaw.i, 6, 8); toRO(c, env.i, 6, 6); toRO(c, icons.i, NICON, 1); toRO(c, shadow.i, 3, 1, VK_IMAGE_ASPECT_DEPTH_BIT); });
        makeSwap();
        for (int i = 0; i < FIF; i++) for (VkDescriptorSet s : { dsScene[i], dsBlur[i] }) { setB(s, 0, UB, ubo[i].b); setB(s, 1, SB, ib[i].b); setB(s, 9, SB, partB[i].b); setI(s, 2, sampRep, alb.v); setI(s, 3, sampRep, nrm.v); setI(s, 4, samp, env.v); setI(s, 5, sampSh, shadow.v); }
        setI(dsUi, 0, samp, icons.v); setI(dsUi, 1, samp, icons.v); setI(dsRaw, 0, samp, envRaw.v); setI(dsRaw, 1, samp, envRaw.v);
    }
    void setB(VkDescriptorSet s, u32 b, VkDescriptorType t, VkBuffer buf) { VkDescriptorBufferInfo bi = { buf, 0, VK_WHOLE_SIZE }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = s; w.dstBinding = b; w.descriptorCount = 1; w.descriptorType = t; w.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
    void setI(VkDescriptorSet s, u32 b, VkSampler sm, VkImageView v) { VkDescriptorImageInfo ii = { sm, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = s; w.dstBinding = b; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }

    // ---- barriers: blunt (all commands) but few
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, u32 mip = 0, u32 mips = 1, u32 layer = 0, u32 layers = 1) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; const VkPipelineStageFlags2 A = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcStageMask = m.dstStageMask = A; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange = { asp, mip, mips, layer, layers };
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    static const VkImageLayout UN = VK_IMAGE_LAYOUT_UNDEFINED, CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    void toRO(VkCommandBuffer c, VkImage i, u32 layers, u32 mips, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) { bar(c, i, UN, RO, asp, 0, mips, 0, layers); }
    template<class F> void once(F f) {
        VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); f(cb[0]); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev));
    }
    void vport(VkCommandBuffer c, int w, int h, float zn = 0, float zf = 1) { VkViewport vp = { 0, 0, (float)w, (float)h, zn, zf }; VkRect2D sr = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
    void begin(VkCommandBuffer c, int w, int h, VkImageView col, VkAttachmentLoadOp lo, VkImageView res, VkImageView dep, VkAttachmentLoadOp dl, float dclear) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = col; ca.imageLayout = CA; ca.loadOp = lo; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; if (res) { ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = res; ca.resolveImageLayout = CA; } da.imageView = dep; da.imageLayout = DA; da.loadOp = dl; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = dclear;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)w, (u32)h }; ri.layerCount = 1; if (col) { ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; } if (dep) ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); vport(c, w, h);
    }
    void mipsOf(VkCommandBuffer c, VkImage i, int size, int mips, int layers) {   // expects every mip in RO layout
        for (int m = 1; m < mips; m++) { bar(c, i, RO, TS, VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 1, 0, layers); bar(c, i, UN, TD, VK_IMAGE_ASPECT_COLOR_BIT, m, 1, 0, layers); VkImageBlit bl = {}; bl.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m - 1, 0, (u32)layers }; bl.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m, 0, (u32)layers }; int a = tmax(1, size >> (m - 1)), b = tmax(1, size >> m); bl.srcOffsets[1] = { a, a, 1 }; bl.dstOffsets[1] = { b, b, 1 }; vkCmdBlitImage(c, i, TS, i, TD, 1, &bl, VK_FILTER_LINEAR); bar(c, i, TS, RO, VK_IMAGE_ASPECT_COLOR_BIT, m - 1, 1, 0, layers); bar(c, i, TD, RO, VK_IMAGE_ASPECT_COLOR_BIT, m, 1, 0, layers); }
    }
    void bakeTextures() {
        const VkImageUsageFlags U_ = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; int mips = 1; while (TEX >> mips) mips++; alb = makeImg(TEX, TEX, TF, U_, 1, LAYERS, mips); nrm = makeImg(TEX, TEX, CF, U_, 1, LAYERS, mips);
        std::vector<VkImageView> vs; for (int l = 0; l < LAYERS; l++) { VkImageView a = view(alb.i, TF, VK_IMAGE_VIEW_TYPE_2D, 0, 1, l, 1), n = view(nrm.i, CF, VK_IMAGE_VIEW_TYPE_2D, 0, 1, l, 1); vs.push_back(a); vs.push_back(n);
            once([&](VkCommandBuffer c) { for (int p = 0; p < 2; p++) { VkImage im = p ? nrm.i : alb.i; bar(c, im, UN, CA, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, l, 1); begin(c, TEX, TEX, p ? n : a, VK_ATTACHMENT_LOAD_OP_DONT_CARE, 0, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p ? pBakeS : pBake); int pc[4] = { l, p, TEX, 0 }; vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, pc); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, im, CA, RO, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, l, 1); } }); }
        once([&](VkCommandBuffer c) { mipsOf(c, alb.i, TEX, mips, LAYERS); mipsOf(c, nrm.i, TEX, mips, LAYERS); }); for (VkImageView v : vs) vkDestroyImageView(dev, v, 0);
    }
    bool makeSwap() {   // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync; curScale = scale;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT; ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scExt = e;
        for (VkSemaphore s : semDone) semOld.push_back(s); semDone.clear(); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height; iw = tmax(16, (int)(W * scale)); ih = tmax(16, (int)(H * scale)); Img* im[] = { &msc, &msd, &color, &scene, &depth, &aoRaw, &ao, &final_ }; for (Img* i : im) freeImg(*i); for (Img& b : bloom) freeImg(b); freeBuf(readback);
        const VkImageUsageFlags CS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; msc = makeImg(iw, ih, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, 4); msd = makeImg(iw, ih, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 4); color = makeImg(iw, ih, SF, CS); scene = makeImg(iw, ih, SF, CS); depth = makeImg(iw, ih, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT); aoRaw = makeImg(iw, ih, AF, CS); ao = makeImg(iw, ih, AF, CS); for (int i = 0; i < NBLOOM; i++) bloom[i] = makeImg(tmax(1, iw >> (i + 1)), tmax(1, ih >> (i + 1)), SF, CS);
        final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        for (int i = 0; i < FIF; i++) { setI(dsScene[i], 6, sampNear, ao.v); setI(dsScene[i], 7, samp, scene.v); setI(dsScene[i], 8, sampNear, depth.v); setI(dsBlur[i], 6, sampNear, ao.v); setI(dsBlur[i], 7, sampNear, aoRaw.v); setI(dsBlur[i], 8, sampNear, depth.v); }
        for (int i = 0; i < NBLOOM * 2; i++) { VkImageView v = i < NBLOOM ? (i ? bloom[i - 1].v : color.v) : bloom[tmin(NBLOOM - 1, i - NBLOOM + 1)].v; setI(dsPost[i], 0, samp, v); setI(dsPost[i], 1, samp, v); } setI(dsPost[NBLOOM * 2], 0, samp, color.v); setI(dsPost[NBLOOM * 2], 1, samp, bloom[0].v);
        dirty = false; LOG("swapchain %ux%u, rendering at %dx%d", e.width, e.height, iw, ih); return true;
    }

    // ---- matrices. Camera depth is reversed and infinite: near / distance.
    static const float zn() { return .04f; }
    static void invert(const float* m, float* o) { double a[4][8]; for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) { a[r][c] = m[c * 4 + r]; a[r][c + 4] = r == c; } for (int c = 0; c < 4; c++) { int p = c; for (int r = c + 1; r < 4; r++) if (fabs(a[r][c]) > fabs(a[p][c])) p = r; for (int k = 0; k < 8; k++) std::swap(a[c][k], a[p][k]); double d = 1 / a[c][c]; for (int k = 0; k < 8; k++) a[c][k] *= d; for (int r = 0; r < 4; r++) if (r != c) { double f = a[r][c]; for (int k = 0; k < 8; k++) a[r][k] -= f * a[c][k]; } } for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[c * 4 + r] = (float)a[r][c + 4]; }
    void fillUbo(Ubo& u, vec3 cam, vec3 r, vec3 down, vec3 f, float tx, float ty, vec3 sun, const float* cas, vec3 casC, vec3 casF, int w, int h, float time, float mode, float expo) {
        memset(&u, 0, sizeof u); auto row = [&](float* m, int k, vec3 a, float d) { m[k] = a.x; m[4 + k] = a.y; m[8 + k] = a.z; m[12 + k] = d; }; row(u.vp, 0, r * (1 / tx), -dot(r, cam) / tx); row(u.vp, 1, down * (1 / ty), -dot(down, cam) / ty); row(u.vp, 2, V(0, 0, 0), zn()); row(u.vp, 3, f, -dot(f, cam)); invert(u.vp, u.ivp);
        vec3 fd = -norm(sun), rt = norm(cross(fd, V(0, 1, 0))), up = cross(rt, fd); for (int c = 0; c < 3; c++) { float R = cas[c], px = 2 * R / SHADOW, D = 90; vec3 C = casC + casF * (R * .72f); float a = floorf(dot(C, rt) / px) * px, b = floorf(dot(C, up) / px) * px, d = dot(C, fd); row(u.sh[c], 0, rt * (1 / R), -a / R); row(u.sh[c], 1, up * (1 / R), -b / R); row(u.sh[c], 2, fd * (1 / (2 * D)), .5f - d / (2 * D)); u.sh[c][15] = 1; u.csm[c] = px; }
        u.cam[0] = cam.x; u.cam[1] = cam.y; u.cam[2] = cam.z; u.cam[3] = time; vec3 s = norm(sun); u.sun[0] = s.x; u.sun[1] = s.y; u.sun[2] = s.z; u.sun[3] = 7.6f; u.res[0] = (float)w; u.res[1] = (float)h; u.res[2] = 1.f / w; u.res[3] = 1.f / h; u.mode[0] = mode; u.mode[1] = zn(); u.mode[2] = expo;
    }
    struct Lists { u32 at[9], n[9]; };
    Lists putDraws(int k, const std::vector<const std::vector<Cmd>*>& v) { Lists L = {}; u32 p = 0; for (size_t i = 0; i < v.size(); i++) { u32 n = tmin((u32)v[i]->size(), (u32)MAXC - p); memcpy(cmdB[k].p + p * sizeof(Cmd), v[i]->data(), n * sizeof(Cmd)); L.at[i] = p; L.n[i] = n; p += n; } return L; }
    void drawL(VkCommandBuffer c, int k, const Lists& L, int i, VkPipeline p) { if (!L.n[i]) return; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdDrawIndirect(c, cmdB[k].b, L.at[i] * sizeof(Cmd), L.n[i], sizeof(Cmd)); }
    void bindScene(VkCommandBuffer c, VkDescriptorSet s, int k) { (void)k; VkDeviceSize z = 0; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &s, 0, 0); vkCmdBindVertexBuffers(c, 0, 1, &vb.b, &z); }
    void push(VkCommandBuffer c, VkPipelineLayout l, const void* d, u32 n) { vkCmdPushConstants(c, l, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, n, d); }
    void shadows(VkCommandBuffer c, int k, const Lists& L, int first) { bar(c, shadow.i, UN, DA, VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 3); bindScene(c, dsScene[k], k); for (int s = 0; s < 3; s++) { begin(c, SHADOW, SHADOW, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0, shView[s], VK_ATTACHMENT_LOAD_OP_CLEAR, 1); push(c, plScene, &s, 4); drawL(c, k, L, first + s, pShadow); vkCmdEndRendering(c); } bar(c, shadow.i, DA, RO, VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 3); }

    // Renders a small square picture outside the frame loop: one face of the surroundings, or a shop photo.
    void photo(const FrameDesc& f, VkImage target, VkImageView tv, u32 layer, int size, bool sky, bool doShadow, vec3 r, vec3 d, vec3 fw, float t, float mode, vec3 sun, Img& tc, Img& td) {
        Ubo u; fillUbo(u, f.cam, r, d, fw, t, t, sun, f.cas, V(0, 0, 0), V(0, 0, 0), size, size, 0, mode, 1); memcpy(ubo[0].p, &u, sizeof u); memcpy(ib[0].p, f.inst.data(), tmin(f.inst.size(), (size_t)MAXI) * sizeof(Inst)); Lists L = putDraws(0, { &f.opaque, &f.cutout, &f.glass, &f.sh[0], &f.sh[1], &f.sh[2] });
        once([&](VkCommandBuffer c) { if (doShadow) shadows(c, 0, L, 3); bar(c, tc.i, UN, CA); bar(c, td.i, UN, DA, VK_IMAGE_ASPECT_DEPTH_BIT); bar(c, target, RO, CA, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, layer, 1); begin(c, size, size, tc.v, VK_ATTACHMENT_LOAD_OP_CLEAR, tv, td.v, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); bindScene(c, dsScene[0], 0); drawL(c, 0, L, 0, pWorld); drawL(c, 0, L, 1, pCut); if (sky) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0); } drawL(c, 0, L, 2, pGlass); vkCmdEndRendering(c); bar(c, target, CA, RO, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, layer, 1); });
    }
    static void faceAxes(int f, vec3& r, vec3& d, vec3& w) { static const vec3 F[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } }, Rr[6] = { { 0, 0, -1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 } }, D[6] = { { 0, -1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }, { 0, -1, 0 }, { 0, -1, 0 } }; r = Rr[f]; d = D[f]; w = F[f]; }
    void captureEnv(const FrameDesc& f) {
        Img tc = makeImg(RAW, RAW, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, 4), td = makeImg(RAW, RAW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, 4); std::vector<VkImageView> vs;
        for (int k = 0; k < 6; k++) { vec3 r, d, w; faceAxes(k, r, d, w); VkImageView v = view(envRaw.i, SF, VK_IMAGE_VIEW_TYPE_2D, 0, 1, k, 1); vs.push_back(v); photo(f, envRaw.i, v, k, RAW, true, k == 0, r, d, w, 1, 1, f.sun, tc, td); }
        once([&](VkCommandBuffer c) { mipsOf(c, envRaw.i, RAW, 8, 6); });
        for (int m = 0; m < 6; m++) once([&](VkCommandBuffer c) { bar(c, env.i, UN, CA, VK_IMAGE_ASPECT_COLOR_BIT, m, 1, 0, 6); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFilter); for (int k = 0; k < 6; k++) { VkImageView v = view(env.i, SF, VK_IMAGE_VIEW_TYPE_2D, m, 1, k, 1); vs.push_back(v); begin(c, PRE >> m, PRE >> m, v, VK_ATTACHMENT_LOAD_OP_DONT_CARE, 0, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); struct { int f; float r; int d; float p; } pc = { k, m / 4.f, m == 5, 0 }; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsRaw, 0, 0); push(c, plPost, &pc, 16); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); } bar(c, env.i, CA, RO, VK_IMAGE_ASPECT_COLOR_BIT, m, 1, 0, 6); });
        for (VkImageView v : vs) vkDestroyImageView(dev, v, 0); freeImg(tc); freeImg(td);
    }

    void stamp(VkCommandBuffer c, int i) { vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp[fr], i); }
    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync || scale != curScale) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        if (qv[fr]) { u64 t[NQ]; if (vkGetQueryPoolResults(dev, qp[fr], 0, 8, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) for (int i = 1; i < 8; i++) gpuMs[i] = (t[i] - t[i - 1]) * props.limits.timestampPeriod * 1e-6f; gpuMs[0] = 0; for (int i = 1; i < 8; i++) gpuMs[0] += gpuMs[i]; }
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi)); vkCmdResetQueryPool(c, qp[fr], 0, NQ); stamp(c, 0);
        Ubo u; fillUbo(u, f.cam, f.r, -f.u, f.f, f.ty * iw / ih, f.ty, f.sun, f.cas, f.cam, norm(V(f.f.x, f.f.y * .3f, f.f.z)), iw, ih, f.time, 0, f.exposure); memcpy(ubo[fr].p, &u, sizeof u); memcpy(ib[fr].p, f.inst.data(), tmin(f.inst.size(), (size_t)MAXI) * sizeof(Inst)); u32 np = (u32)tmin(f.parts.size(), (size_t)MAXQ); memcpy(partB[fr].p, f.parts.data(), np * sizeof(PartG)); u32 nu = (u32)tmin(f.ui.size(), (size_t)(UBYTES / sizeof(UiV))); memcpy(uiB[fr].p, f.ui.data(), nu * sizeof(UiV));
        Lists L = putDraws(fr, { &f.opaque, &f.cutout, &f.glass, &f.view, &f.sh[0], &f.sh[1], &f.sh[2] });
        shadows(c, fr, L, 4); stamp(c, 1); int m1 = -1; bar(c, depth.i, UN, DA, VK_IMAGE_ASPECT_DEPTH_BIT); begin(c, iw, ih, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0, depth.v, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); push(c, plScene, &m1, 4); drawL(c, fr, L, 0, pDepth); drawL(c, fr, L, 1, pDepth); vkCmdEndRendering(c); bar(c, depth.i, DA, RO, VK_IMAGE_ASPECT_DEPTH_BIT); stamp(c, 2);
        for (int k = 0; k < 2; k++) { Img& t = k ? ao : aoRaw; bar(c, t.i, UN, CA); begin(c, iw, ih, t.v, VK_ATTACHMENT_LOAD_OP_DONT_CARE, 0, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pAo); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsBlur[fr], 0, 0); push(c, plScene, &k, 4); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, t.i, CA, RO); } stamp(c, 3);
        bar(c, msc.i, UN, CA); bar(c, scene.i, UN, CA); bar(c, msd.i, UN, DA, VK_IMAGE_ASPECT_DEPTH_BIT); begin(c, iw, ih, msc.v, VK_ATTACHMENT_LOAD_OP_CLEAR, scene.v, msd.v, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); bindScene(c, dsScene[fr], fr); if (L.n[3]) { vport(c, iw, ih, .9f, 1); drawL(c, fr, L, 3, pWorld); vport(c, iw, ih); } drawL(c, fr, L, 0, pWorld); drawL(c, fr, L, 1, pCut); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, scene.i, CA, RO); bar(c, msc.i, CA, CA); bar(c, msd.i, DA, DA, VK_IMAGE_ASPECT_DEPTH_BIT); stamp(c, 4);
        bar(c, color.i, UN, CA); begin(c, iw, ih, msc.v, VK_ATTACHMENT_LOAD_OP_LOAD, color.v, msd.v, VK_ATTACHMENT_LOAD_OP_LOAD, 0); bindScene(c, dsScene[fr], fr); drawL(c, fr, L, 2, pGlass); if (np) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPart); vkCmdDraw(c, 6, np, 0, 0); } vkCmdEndRendering(c); bar(c, color.i, CA, RO); stamp(c, 5);
        for (int k = 0; k < NBLOOM * 2 - 1; k++) {   // down, then back up adding each level
            bool up = k >= NBLOOM; int dst = up ? NBLOOM * 2 - 2 - k : k; Img& d = bloom[dst]; int dw = tmax(1, iw >> (dst + 1)), dh = tmax(1, ih >> (dst + 1)); int s = up ? dst + 1 : dst; int sw = tmax(1, iw >> (up ? dst + 2 : dst)), sh2 = tmax(1, ih >> (up ? dst + 2 : dst)); (void)s; if (up) bar(c, d.i, RO, CA); else bar(c, d.i, UN, CA); begin(c, dw, dh, d.v, up ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE, 0, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0);
            float pc[8] = { up ? 2.f : k == 0 ? 0.f : 1.f, 1.f / sw, 1.f / sh2, .8f, 0, 0, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, up ? pUp() : pPost); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost[up ? NBLOOM + dst : dst], 0, 0); push(c, plPost, pc, 32); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, d.i, CA, RO);
        } stamp(c, 6);
        bar(c, final_.i, UN, CA); begin(c, W, H, final_.v, VK_ATTACHMENT_LOAD_OP_DONT_CARE, 0, 0, VK_ATTACHMENT_LOAD_OP_CLEAR, 0); { float pc[8] = { 3, 1.f / iw, 1.f / ih, 0, f.exposure, f.time, f.flash, f.blur }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPostF); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost[NBLOOM * 2], 0, 0); push(c, plPost, pc, 32); vkCmdDraw(c, 3, 1, 0, 0);
            if (nu) { float res[4] = { (float)W, (float)H, 0, 0 }; VkDeviceSize z = 0; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsUi, 0, 0); push(c, plUi, res, 16); vkCmdBindVertexBuffers(c, 0, 1, &uiB[fr].b, &z); vkCmdDraw(c, nu, 1, 0, 0); } } vkCmdEndRendering(c); bar(c, final_.i, CA, TS); stamp(c, 7);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bc.imageExtent = { (u32)W, (u32)H, 1 }; vkCmdCopyImageToBuffer(c, final_.i, TS, readback.b, 1, &bc); }
        bar(c, scImg[im], UN, TD); VkImageBlit bl = {}; bl.srcSubresource = bl.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bl.srcOffsets[1] = bl.dstOffsets[1] = { W, H, 1 }; vkCmdBlitImage(c, final_.i, TS, scImg[im], TD, 1, &bl, VK_FILTER_NEAREST); bar(c, scImg[im], TD, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR); VKC(vkEndCommandBuffer(c)); qv[fr] = true;
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr])); if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); fr = (fr + 1) % FIF; frameNo++; sweepV();
    }
    VkPipeline pAdd = 0; VkPipeline pUp() { if (!pAdd) pAdd = makePipe(SPV(full_vert), SPV(post_frag), plPost, SF, false, 0, 1, 0, 1); return pAdd; }
    void writePng(const char* path) {   // half-size, uncompressed PNG (stored deflate blocks)
        int s = W > 1700 ? 2 : 1, w = W / s, h = H / s; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) for (int k = 0; k < 3; k++) { int a = 0; for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) a += readback.p[((y * s + j) * W + x * s + i) * 4 + k]; raw.push_back((u8)(a / (s * s))); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n) { u32 c = 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; }; std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; } u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); }; auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size())); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
    }
    void shutdown() { if (ok) vkDeviceWaitIdle(dev); }   // the driver releases the rest with the process
};
static Renderer R;
