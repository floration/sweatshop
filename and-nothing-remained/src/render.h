// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "meshes.h"
#include "shaders_spv.h"
#include "loading.h"
#include "noise3.h"

struct Inst { float r[12]; float tint[4]; float misc[4]; };
struct FxV { vec3 p; float u, v, shape; float r, g, b, a; };     // premultiplied, a=0 is additive
struct UiV { float x, y; float r, g, b, a; };
struct Light { vec3 rel; float radius; vec3 col; float spot = 0; };   // spot 1: only a cone, along the way you're looking (never the first of the list: its slot is taken)
struct ViewDesc { vec3 cam, r, u, f; float tx, ty, zn, zf; bool thermal; };

static const int CRT_W = 224, CRT_H = 168, CRT_N = 6;   // must match fx.frag
struct FrameDesc {
    float time; ViewDesc view[2];            // 0 the eye, 1 the thermal scope
    bool scope; float scopeX, scopeY; int palette; float snow;
    float tv[4] = { 0, 0, 0, 0 };   // the TV station between games (mosh > 1.5): picture (0 snow, 1 READY?, 2 FIGHT!), glitch 0..1, word lit, tape counter in seconds
    float men[8][4] = {};   // blackout: everyone who can throw a shadow, feet relative to the eye, w their height (0: nobody)
    vec3 air = { .455f, .458f, .440f }; float wind = 0;   // the color of the fog. wind: how hard and which way it blows, packed (grass.vert takes it apart)
    bool caves = true;
    float hit = 0, sick = 0, tvs = 0;   // what being shot does to your eyes, being nearly dead, and the TV static that comes with it. All 0..1
    int uiK = 0;       // 0: the HUD's units are the small picture's pixels. Otherwise one unit is this many real pixels (the editor)
    float storm = 0;   // murk's sudden death, 0..1: a black, churning, flickering sky
    bool open = false; int copies = 0; vec3 day = { 1, 1, 1 }, sun = { -.52f, .45f, -.72f }; float sk[SK_N][4] = {}, torch[4] = { 0, 0, -1, 1 }, town[4] = {}, wet[4] = {}; u32 dry[128] = {};   /* wet: the corner of the squares in dry, how wet it is out there, how high you stand. dry: a bit for every square the rain doesn't get to */   /* town: a city. How high its buildings go until the mist has them (0: it isn't one), and whether there's snow on them. torch: where the lamp on your shoulder points, and how wide */   // a zone without fog: its sky (packSky in skyprops.h), the color of the daylight and where it comes from, and how many more copies of the zone there are on each side of you
    float death, flash, black, mosh, zap; int map; float sky;  // sky: lightning lighting up the fog
    const u32* crt[CRT_N] = {};   // what is on the screens (crt.h), CRT_W by CRT_H, one color each: 0xBBGGRR. 0: nobody looks at that one
    float post[8];   // settings: depth view, gradient, dither, cell, contrast, brightness, posterize levels, (spare)
    float tilt, jitter, fogStart; bool noTerrain;   // tilt: the ski run's slope; jitter: PSX vertex snap in pixels; noTerrain: the potark cube has no ground
    std::vector<Inst> inst[3][M_COUNT];      // 0 world, 1 scope, 2 first-person hands
    std::vector<FxV> fx[2], bill[2], gun; std::vector<UiV> ui; std::vector<Light> lights[2];   // bill: the enemies, gun: yours, both out of the sprite buffer (bill.vert, bill.frag)
    void clear() { memset(men, 0, sizeof men); memset(crt, 0, sizeof crt); for (int i = 0; i < 3; i++) for (int m = 0; m < M_COUNT; m++) inst[i][m].clear(); fx[0].clear(); fx[1].clear(); bill[0].clear(); bill[1].clear(); gun.clear(); ui.clear(); lights[0].clear(); lights[1].clear(); scope = false; uiK = 0; death = flash = black = snow = sky = mosh = zap = hit = sick = tvs = wind = 0; tilt = jitter = fogStart = 0; noTerrain = false; open = false; copies = 0; day = { 1, 1, 1 }; sun = { -.52f, .45f, -.72f }; }
};

static const float FOG_D = 27.0f, FOG_EYES = 1.28f, FOG_THERMAL = 218.0f;   // fog swallows a man at ~50 m, his eyes ~13 m later
static const float FOG_FROST = 38.0f;                                       // thinner, blue, so you can see where to swing
static float g_fogD = FOG_D;

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkDestroyPipelineCache)\
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) \
 X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) \
 X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

static int g_validationErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) { if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) g_validationErrors++; LOG("[validation] %s", d->pMessage); }
    return VK_FALSE;
}

struct Renderer {
    static const int FIF = 2, GRASS_G = 112, GRASS_V = 15;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], cam[4], right[4], up[4], fwd[4], fog[4], lp[16][4], lc[16][4], env[4], ex[4], men[8][4], air[4], day[4], sun[4], sk[SK_N][4], torch[4], town[4], wet[4]; u32 dry[128]; };

    HMODULE dll; VkInstance inst; VkDebugUtilsMessengerEXT dbg; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr; VkQueryPool qp; bool qpValid[FIF]; float gpuMs;
    Buf ubo[FIF], instb[FIF], dyn[FIF], crtb[FIF], verts, index, heights, readback; Buf hudBack = {}; VkDeviceSize hudBackN = 0; Buf sprites = {}; const void* spriteData = 0; VkDeviceSize spriteN = 0; /* set before init */ bool shotHud = false;   // shotHud: screenshots with the HUD on, at the window's size
    Img color, depth, scopeC, scopeD, final_, hist, hud; bool histFresh = true; ViewDesc prevV; bool havePrev = false; int W, H, scale, SR, UK, UW, UH; int targetLines; /* UK, UW, UH: a unit of the HUD in real pixels, and the screen in those. Always the coarse picture's, whatever the pixel setting */   // hist: last frame's post output, for the death datamosh
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost; VkPipelineLayout plScene, plPost, plUi; VkSampler samp, sampN; Img noise = {}; u32 farIx[2] = { 0, 0 };   // noise: noise3.h, for the skies. farIx: a coarser copy of the terrain, for the zone's far copies
    VkPipeline pSky, pTerrain, pMesh, pGrass, pFx, pPost, pUi, pBill, pGun; MeshRange range[M_COUNT]; u32 ringIndex[HN / 2 + 1];
    VkDeviceSize uboStride; char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize INST_BYTES = 40000 * sizeof(Inst), DYN_BYTES = 32 * 1024 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int deep = 1) {   // deep: more than 1 makes it a cube of points
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = deep > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = deep; ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = deep > 1 ? VK_IMAGE_VIEW_TYPE_3D : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // What the driver made of the shaders is kept in a file next to the game, so only the first start after an update (of the game or the driver) has to translate them. The file can be deleted any time
    std::string cachePath; VkPipelineCache pcache = VK_NULL_HANDLE; std::vector<u8> cacheWas;
    static u64 sum64(const u8* p, size_t n) { u64 h = 1469598103934665603ull; for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull; return h; }
    void loadCache() {
        cacheWas.clear(); if (!cachePath.empty()) if (FILE* f = fopen(cachePath.c_str(), "rb")) { u64 h = 0; std::vector<u8> d; u8 b[16384]; if (fread(&h, 8, 1, f) == 1) for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) d.insert(d.end(), b, b + n); fclose(f); if (!d.empty() && sum64(d.data(), d.size()) == h) cacheWas = d; else LOG("shader cache: broken, made again"); }
        VkPipelineCacheCreateInfo ci = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO }; ci.initialDataSize = cacheWas.size(); ci.pInitialData = cacheWas.data();   /* another card's or driver's is ignored by the driver */
        if (vkCreatePipelineCache(dev, &ci, 0, &pcache) < 0) { ci.initialDataSize = 0; if (vkCreatePipelineCache(dev, &ci, 0, &pcache) < 0) pcache = VK_NULL_HANDLE; } }
    void saveCache() {
        if (!pcache) return; size_t n = 0; std::vector<u8> d; if (!cachePath.empty() && vkGetPipelineCacheData(dev, pcache, &n, 0) == VK_SUCCESS && n) { d.resize(n); if (vkGetPipelineCacheData(dev, pcache, &n, d.data()) != VK_SUCCESS) n = 0; d.resize(n); } vkDestroyPipelineCache(dev, pcache, 0); pcache = VK_NULL_HANDLE;
        if (d.empty() || d == cacheWas) return; const std::string tmp = cachePath + ".new"; const u64 h = sum64(d.data(), d.size()); FILE* f = fopen(tmp.c_str(), "wb"); if (!f) { LOG("shader cache: can't be written here"); return; }
        const bool ok = fwrite(&h, 8, 1, f) == 1 && fwrite(d.data(), 1, d.size(), f) == d.size(); if (fclose(f) == 0 && ok) MoveFileExA(tmp.c_str(), cachePath.c_str(), MOVEFILE_REPLACE_EXISTING); else DeleteFileA(tmp.c_str()); LOG("shader cache: %u KB written", (u32)(d.size() / 1024)); }
    bool cold = false; std::function<void()> picturesReady;  // cold: the self-test "bootcold", which wants every shader translated from scratch. picturesReady: waits for spriteData
    static std::vector<u32> stranger(const u32* s, size_t n) {   // the same shader with a text nobody reads in it, a new one every time, so the driver can't have seen it before
        std::vector<u32> o(s, s + n / 4); size_t at = 5, end = 5; while (at < o.size() && (o[at] >> 16)) { const u32 op = o[at] & 0xffff; at += o[at] >> 16; if (op == 14 || op == 15 || op == 16 || op == 331) end = at; if (op == 54) break; }
        const u32 t[4] = { 4u << 16 | 7, o[3]++, (u32)(nowMs() * 977) & 0x3f3f3f3f | 0x40404040, 0 }; o.insert(o.begin() + end, t, t + 4); return o; }
    VkPipeline makePipe(const char* name, const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depthTest, bool depthWrite, int blend, int layout) {
        std::vector<u32> cv, cf_; if (cold) { cv = stranger(vs, vn); cf_ = stranger(fs, fn); vs = cv.data(); vn = cv.size() * 4; fs = cf_.data(); fn = cf_.size() * 4; } const double t0 = nowMs();
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16} }; memcpy(at, a, sizeof a); na = 3; }
        if (layout == 2) { bd.stride = sizeof(FxV); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},{2,0,VK_FORMAT_R32G32B32A32_SFLOAT,24} }; memcpy(at, a, sizeof a); na = 3; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthTest; ds.depthWriteEnable = depthWrite; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = cf == SF ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, pcache, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); g_loadPart += LOAD_PIPE; LOG("shader %s: %u KB, %d ms", name, (u32)(fn / 1024), (int)(nowMs() - t0)); return p;
    }

    void init(HWND w, HINSTANCE hi, bool validate, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; sc = 0; dbg = 0; dirty = false; gpuMs = 0; memset(&color, 0, sizeof(Img)); depth = scopeC = scopeD = final_ = color; memset(&readback, 0, sizeof readback);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "and nothing remained"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME }; const char* lay = "VK_LAYER_KHRONOS_validation"; bool haveLayer = false;
        if (validate) { u32 n = 0; vkEnumerateInstanceLayerProperties(&n, 0); std::vector<VkLayerProperties> l(n + 1); vkEnumerateInstanceLayerProperties(&n, l.data()); for (u32 i = 0; i < n; i++) if (!strcmp(l[i].layerName, lay)) haveLayer = true; LOG("validation layer: %s", haveLayer ? "on" : "not installed"); }
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = haveLayer ? 3 : 2; ici.ppEnabledExtensionNames = ext; if (haveLayer) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &lay; }
        VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT; VkValidationFeaturesEXT vf = { VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT }; vf.enabledValidationFeatureCount = 1; vf.pEnabledValidationFeatures = &sync; if (haveLayer) ici.pNext = &vf;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (haveLayer) { PFN_vkCreateDebugUtilsMessengerEXT f = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; d.messageSeverity = 0x1100; d.messageType = 7; d.pfnUserCallback = vkDebug; if (f) f(inst, &d, 0, &dbg); }
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) { LOG("skip %s: no Vulkan 1.3", p.deviceName); continue; }
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s, Vulkan %u.%u.%u, driver 0x%x", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion), props.driverVersion); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; f13.maintenance4 = f13.shaderDemoteToHelperInvocation = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i])); qpValid[i] = false;
        }
        VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = FIF * 2; VKC(vkCreateQueryPool(dev, &qc, 0, &qp));

        VkDescriptorSetLayoutBinding b[6] = { {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, 0}, {3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {4, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {5, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0} };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 6; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb[4] = { {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0} }; dl.bindingCount = 4; dl.pBindings = pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[3] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, FIF}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 4}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4 + FIF} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 1; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i])); da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 128 }, pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.pSetLayouts = &dslPost; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.pSetLayouts = &dslScene; li.pPushConstantRanges = &pr2;   /* the interface reads the sprite buffer too: the items' pictures */ VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp)); sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; VKC(vkCreateSampler(dev, &sm, 0, &sampN));
#define SPV(n) spv_##n, sizeof spv_##n
        std::vector<u8> nz; std::thread nt([&] { const double t0 = nowMs(); nz = makeNoise3(); LOG("noise for the skies: %d ms", (int)(nowMs() - t0)); }); loadCache(); std::vector<std::thread> pt; const double pt0 = nowMs();  // side by side: a driver that hasn't seen them before takes seconds for the big ones
        pt.emplace_back([&] { pMesh = makePipe("mesh", SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1); }); pt.emplace_back([&] { pTerrain = makePipe("terrain", SPV(terrain_vert), SPV(terrain_frag), plScene, SF, true, true, 0, 0); });
        pt.emplace_back([&] { pSky = makePipe("sky", SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0); }); pt.emplace_back([&] { pFx = makePipe("fx", SPV(fx_vert), SPV(fx_frag), plScene, SF, true, false, 1, 2); }); pt.emplace_back([&] { pPost = makePipe("post", SPV(post_vert), SPV(post_frag), plPost, CF, false, false, 0, 0); });
        pt.emplace_back([&] { pBill = makePipe("bill", SPV(bill_vert), SPV(bill_frag), plScene, SF, true, true, 0, 2); pGun = makePipe("gun", SPV(bill_vert), SPV(bill_frag), plScene, SF, false, false, 0, 2); });
        pt.emplace_back([&] { pGrass = makePipe("grass", SPV(grass_vert), SPV(grass_frag), plScene, SF, true, true, 0, 0); pUi = makePipe("ui", SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3); }); for (auto& t : pt) t.join(); LOG("shaders: all of them in %d ms", (int)(nowMs() - pt0)); saveCache();

        VkDeviceSize al = props.limits.minUniformBufferOffsetAlignment; uboStride = (sizeof(ViewUbo) + al - 1) / al * al;
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(uboStride * 2, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); instb[i] = makeBuf(INST_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); crtb[i] = makeBuf(CRT_W * CRT_H * CRT_N * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); memset(crtb[i].p, 0, CRT_W * CRT_H * CRT_N * 4); }
        MeshBuilder mb; mb.build(); bakeHulls(mb); memcpy(range, mb.range, sizeof range); LOG("models: %u triangles", (u32)mb.v.size() / 3); upload(verts, mb.v.data(), mb.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        // Terrain cells ordered in square rings from the eye outward, so the fogged view can draw just the first few rings.
        std::vector<u32> ix; ix.reserve(HN * HN * 6); ringIndex[0] = 0;
        for (int r = 0; r < HN / 2; r++) { for (int z = -r - 1; z <= r; z++) for (int x = -r - 1; x <= r; x++) { if (x != -r - 1 && x != r && z != -r - 1 && z != r) continue; u32 a = (z + HN / 2) * (HN + 1) + (x + HN / 2); u32 t[6] = { a, a + 1, a + HN + 1, a + 1, a + HN + 2, a + HN + 1 }; ix.insert(ix.end(), t, t + 6); } ringIndex[r + 1] = (u32)ix.size(); }
        farIx[0] = (u32)ix.size(); { const u32 S = 4; for (u32 z = 0; z < HN; z += S) for (u32 x = 0; x < HN; x += S) { const u32 a = z * (HN + 1) + x, t[6] = { a, a + S, a + S * (HN + 1), a + S, a + S * (HN + 1) + S, a + S * (HN + 1) }; ix.insert(ix.end(), t, t + 6); } } farIx[1] = (u32)ix.size() - farIx[0];
        upload(index, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        std::vector<float> zero(HN * HN + 4, 0.0f); upload(heights, zero.data(), zero.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); if (picturesReady) picturesReady(); upload(sprites, spriteData, spriteN, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); nt.join(); uploadNoise(nz); writeSceneSets(); makeSwap();
    }
    void uploadNoise(const std::vector<u8>& d) {
        noise = makeImg(NOISE_N, NOISE_N, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, NOISE_N); Buf s = makeBuf(d.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, d.data(), d.size()); VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi));
        bar(cb[0], noise.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkBufferImageCopy c = {}; c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; c.imageSubresource.layerCount = 1; c.imageExtent.width = c.imageExtent.height = c.imageExtent.depth = NOISE_N; vkCmdCopyBufferToImage(cb[0], s.b, noise.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        bar(cb[0], noise.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s); }
    void writeSceneSets() {
        for (int i = 0; i < FIF; i++) { VkDescriptorBufferInfo bi[4] = { {ubo[i].b, 0, sizeof(ViewUbo)}, {heights.b, 0, VK_WHOLE_SIZE}, {instb[i].b, 0, VK_WHOLE_SIZE}, {sprites.b, 0, VK_WHOLE_SIZE} }; VkWriteDescriptorSet w[6] = {}; const VkDescriptorBufferInfo ci = { crtb[i].b, 0, VK_WHOLE_SIZE };
            for (int k = 0; k < 4; k++) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = dsScene[i]; w[k].dstBinding = k; w[k].descriptorCount = 1; w[k].descriptorType = k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC; w[k].pBufferInfo = &bi[k]; } VkDescriptorImageInfo ni = { sampN, noise.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; w[4] = w[3]; w[4].dstBinding = 4; w[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[4].pBufferInfo = 0; w[4].pImageInfo = &ni; w[5] = w[3]; w[5].dstBinding = 5; w[5].pBufferInfo = &ci; vkUpdateDescriptorSets(dev, 6, w, 0, 0); }
    }
    // Device must be idle or the target unused.
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, data, (size_t)n); dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); VkBufferCopy c = { 0, 0, n }; vkCmdCopyBuffer(cb[0], s.b, dst.b, 1, &c); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s);
    }
    std::vector<World::CaveBit> caveBits; Buf caveV = {};   // the walls of what's dug out under the ground (caves.h)
    void setWorld(const World& w) {   // behind the heights: how many holes the ground has, and where (mouth() in common.glsl)
        VKC(vkDeviceWaitIdle(dev)); freeBuf(heights); std::vector<float> h(w.h, w.h + HN * HN); const size_t n = tmin((size_t)64, w.mouths.size()); h.push_back((float)n); h.push_back((float)w.solid.size()); for (int i = 0; i < 2; i++) h.push_back(0); for (size_t i = 0; i < n; i++) { h.push_back(w.mouths[i].x); h.push_back(w.mouths[i].z); h.push_back(w.mouths[i].r); h.push_back(w.mouths[i].y); } h.insert(h.end(), w.solid.begin(), w.solid.end()); upload(heights, h.data(), h.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); writeSceneSets();
        if (caveV.b) { freeBuf(caveV); caveV = {}; } caveBits = w.caveBits; static_assert(sizeof(World::CaveV) == sizeof(Vtx), "the same corners"); if (!caveBits.empty()) upload(caveV, w.caveV.data(), w.caveV.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        // Render small, scale up by a whole number: square pixels at every window size.
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale; SR = tmax(16, (int)(H * 0.295f)); UK = tmax(1, (int)(e.height / 270.0f + 0.5f)); UW = (e.width + UK - 1) / UK; UH = (e.height + UK - 1) / UK;
        freeImg(color); freeImg(depth); freeImg(scopeC); freeImg(scopeD); freeImg(final_); freeImg(hist); freeImg(hud); freeBuf(readback);
        hud = makeImg(e.width, e.height, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);   // the window-sized picture: the game scaled up, then the HUD drawn on at full resolution
        hist =makeImg(W, H, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT); histFresh = true;
        VkImageUsageFlags cu = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; color = makeImg(W, H, SF, cu, VK_IMAGE_ASPECT_COLOR_BIT); scopeC = makeImg(SR * 2, SR * 2, SF, cu, VK_IMAGE_ASPECT_COLOR_BIT); final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); scopeD = makeImg(SR * 2, SR * 2, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        VkDescriptorImageInfo ii[4] = { {samp, color.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {samp, scopeC.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {samp, depth.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {samp, hist.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL} }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = dsPost; w.descriptorCount = 4; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d, present mode %d", e.width, e.height, W, H, scale, (int)pm); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void fillUbo(u8* dst, const ViewDesc& d, const FrameDesc& f, int which) {
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / d.tx, iy = -1 / d.ty, A = d.zf / (d.zf - d.zn), B = -d.zn * d.zf / (d.zf - d.zn); const float* r = &d.r.x; const float* up = &d.u.x; const float* fw = &d.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[14] = B;
        memcpy(u.cam, &d.cam, 12); u.cam[3] = f.time; memcpy(u.right, &d.r, 12); u.right[3] = d.tx; memcpy(u.up, &d.u, 12); u.up[3] = d.ty; memcpy(u.fwd, &d.f, 12); u.fwd[3] = d.thermal ? 1.0f : 0.0f;
        u.fog[0] = d.thermal ? FOG_THERMAL * WORLD / 512 : g_fogD; u.fog[1] = FOG_EYES; u.env[0] = (float)f.map; u.env[1] = f.sky; u.env[2] = f.tilt; u.env[3] = d.thermal ? 0 : f.jitter; u.ex[0] = d.thermal ? 0 : f.fogStart; u.ex[1] = WORLD; u.ex[2] = (float)(which ? SR * 2 : W); u.ex[3] = (float)(which ? SR * 2 : H); u.fog[2] = d.ty / (H * 0.5f); u.fog[3] = GRASS_G * 0.25f - 1.0f;   // the scope's cold-air fade is murk's, scaled to the map, and no PSX snap in the glass
        const std::vector<Light>& L = f.lights[which]; for (size_t i = 0; i < L.size() && i < 16; i++) { memcpy(u.lp[i], &L[i].rel, 12); u.lp[i][3] = L[i].radius; memcpy(u.lc[i], &L[i].col, 12); u.lc[i][3] = L[i].spot; } u.lc[0][3] = d.thermal ? 0 : f.storm; /* a spare slot */ memcpy(u.men, f.men, sizeof u.men); memcpy(u.air, &f.air, 12); u.air[3] = f.wind; memcpy(u.day, &f.day, 12); u.day[3] = f.open ? 1.0f : 0.0f; memcpy(u.sun, &f.sun, 12); u.sun[3] = (float)f.copies; if (f.open) memcpy(u.sk, f.sk, sizeof u.sk); memcpy(u.torch, f.torch, sizeof u.torch); memcpy(u.town, f.town, sizeof u.town); memcpy(u.wet, f.wet, sizeof u.wet); memcpy(u.dry, f.dry, sizeof u.dry); memcpy(dst, &u, sizeof u);
    }

    static bool blockSeen(const ViewDesc& d, const World::CaveBit& b, float far_) {   // a piece of a city, as a round tower that goes all the way up
        vec3 m = delta(b.at, d.cam); m.y = 0; if (m.x * m.x + m.z * m.z > (far_ + b.r) * (far_ + b.r)) return false; if (m.x * m.x + m.z * m.z < b.r * b.r) return true; const vec3 lo = m - V(0, d.cam.y + 8, 0), hi = m + V(0, 260, 0);
        for (int k = -1; k <= 1; k += 2) { const vec3 n = d.r * (float)k - d.f * d.tx; const float R_ = b.r * sqrtf(1 + d.tx * d.tx); if (dot(lo, n) > R_ && dot(hi, n) > R_) return false; } return dot(lo, d.f) > -b.r || dot(hi, d.f) > -b.r; }
    void scenePass(VkCommandBuffer c, const FrameDesc& f, int which, Img& col, Img& dep, int w, int h, u32& instAt, VkDeviceSize& dynAt) {
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        bar(c, col.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, dep.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = col.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.imageView = dep.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = which ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)w, (float)h, which ? 0.0f : 0.08f, 1 }; VkRect2D sr = { {0, 0}, {(u32)w, (u32)h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        u32 off = (u32)(uboStride * which); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 1, &off); VkDeviceSize zero = 0;
        Inst* ip = (Inst*)instb[fr].p; const u32 maxI = (u32)(INST_BYTES / sizeof(Inst));
        for (int layer = 0; layer < (which ? 1 : 2); layer++) {   // the hands get the nearest slice of the depth range so they never poke into a hill
            int li = which ? 1 : (layer == 0 ? 2 : 0); VkViewport v2 = vp; if (li == 2) { v2.minDepth = 0; v2.maxDepth = 0.08f; } vkCmdSetViewport(c, 0, 1, &v2);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh); vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
            for (int m = 0; m < M_COUNT; m++) { const std::vector<Inst>& a = f.inst[li][m]; u32 n = tmin((u32)a.size(), maxI - instAt); if (!n) continue; memcpy(ip + instAt, a.data(), n * sizeof(Inst)); vkCmdDraw(c, range[m].count, n, range[m].first, instAt); instAt += n; }
            if (li < 2 && !caveBits.empty() && f.caves) { vkCmdBindVertexBuffers(c, 0, 1, &caveV.b, &zero); for (auto& q : caveBits) { if (instAt >= maxI) break; if (q.r > 0 && !blockSeen(f.view[which], q, which ? 260.0f : f.fogStart + g_fogD * 2.6f)) continue; Inst k = {}; k.r[0] = k.r[5] = k.r[10] = 1; const vec3 ca_ = f.view[which].cam, at_ = f.copies ? ca_ + delta(q.at, ca_) : q.at; k.r[3] = at_.x; k.r[7] = at_.y; k.r[11] = at_.z; k.tint[0] = k.tint[1] = k.tint[2] = 1; k.misc[2] = 4; k.misc[3] = f.town[0] > 0 ? -30.0f : -5.0f; memcpy(ip + instAt, &k, sizeof k); vkCmdDraw(c, q.count, 1, q.first, instAt++); } }
        }
        if (!f.noTerrain) {
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTerrain); vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32); const int side = f.copies * 2 + 1; const ViewDesc& vd = f.view[which];
            for (int i = 0; i < side * side; i++) { const int x = i % side - f.copies, z = i / side - f.copies; if (!x && !z) continue; const vec3 m = V(x * WORLD, 0, z * WORLD); const float r = WORLD * .75f; if (dot(m, vd.f) < -r || fabsf(dot(m, vd.r)) - r * sqrtf(1 + vd.tx * vd.tx) > tmax(0.0f, dot(m, vd.f)) * vd.tx) continue;   /* the zone's other copies. The coarser ones are far enough away for that */
                const bool fine = abs(x) < 2 && abs(z) < 2; vkCmdDrawIndexed(c, fine ? farIx[0] : farIx[1], 1, fine ? 0 : farIx[0], 0, i); }
            vkCmdDrawIndexed(c, ringIndex[which ? HN / 2 : tmin(HN / 2, (int)(tmax(108.0f, f.fogStart + g_fogD * 1.6f) / CELL))], 1, 0, 0, side * side / 2);
            if (!which && f.map == 0) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGrass); vkCmdDraw(c, GRASS_V, GRASS_G * GRASS_G, 0, 0); }   /* no grass under the snow */
        }
        { const std::vector<FxV>& b = f.bill[which]; size_t nb = b.size() * sizeof(FxV); if (nb && dynAt + nb <= DYN_BYTES) { memcpy(dyn[fr].p + dynAt, b.data(), nb); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pBill); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)b.size(), 1, 0, 0); dynAt += nb; } }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
        const std::vector<FxV>& x = f.fx[which]; size_t nb = x.size() * sizeof(FxV); if (nb && dynAt + nb <= DYN_BYTES) { memcpy(dyn[fr].p + dynAt, x.data(), nb); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFx); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)x.size(), 1, 0, 0); dynAt += nb; }
        { const std::vector<FxV>& b = f.gun; size_t ng = which ? 0 : b.size() * sizeof(FxV); if (ng && dynAt + ng <= DYN_BYTES) { memcpy(dyn[fr].p + dynAt, b.data(), ng); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGun); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)b.size(), 1, 0, 0); dynAt += ng; } }
        vkCmdEndRendering(c);
        bar(c, col.i, CA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        if (!which) bar(c, dep.i, DA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); for (int i = 0; i < CRT_N; i++) if (f.crt[i]) memcpy((u32*)crtb[fr].p + i * CRT_W * CRT_H, f.crt[i], CRT_W * CRT_H * 4);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        if (qpValid[fr]) { u64 t[2]; if (vkGetQueryPoolResults(dev, qp, fr * 2, 2, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) gpuMs = lerpf(gpuMs, (float)((t[1] - t[0]) * (double)props.limits.timestampPeriod * 1e-6), 0.1f); }
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        vkCmdResetQueryPool(c, qp, fr * 2, 2); vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, qp, fr * 2);
        fillUbo(ubo[fr].p, f.view[0], f, 0); fillUbo(ubo[fr].p + uboStride, f.view[1], f, 1); u32 ia = 0; VkDeviceSize da = 0;
        scenePass(c, f, 0, color, depth, W, H, ia, da);
        if (f.scope) scenePass(c, f, 1, scopeC, scopeD, SR * 2, SR * 2, ia, da); else bar(c, scopeC.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        if (histFresh) bar(c, hist.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = final_.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        float pc[24] = { floorf(f.scopeX), floorf(f.scopeY), (float)SR, f.scope ? 1.0f : 0.0f, (float)W, (float)H, f.time, (float)f.palette, f.death, f.flash, f.black, f.snow,
            f.post[0], f.post[1], f.post[2], f.post[3], f.post[4], f.post[5], f.post[6], f.view[0].zn, f.view[0].zf, histFresh && f.mosh < 1.5f ? 0.0f : f.mosh, f.view[0].tx, f.view[0].ty };
        float pcx[8] = { 0, 0, 0, 1, 0, 0, 0, 0 };   // camera motion since last frame, for the datamosh's motion vectors: a rotation (quaternion) and a shift, both in last frame's view axes
        if (havePrev) { const ViewDesc& a = f.view[0]; const ViewDesc& b = prevV; vec3 Bp[3] = { b.r, b.u, b.f }, Bc[3] = { a.r, a.u, a.f }; float M[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) M[i][j] = dot(Bp[i], Bc[j]);
            float tr = M[0][0] + M[1][1] + M[2][2], qx, qy, qz, qw;
            if (tr > 0) { float s = sqrtf(tr + 1) * 2; qw = .25f * s; qx = (M[2][1] - M[1][2]) / s; qy = (M[0][2] - M[2][0]) / s; qz = (M[1][0] - M[0][1]) / s; }
            else if (M[0][0] > M[1][1] && M[0][0] > M[2][2]) { float s = sqrtf(1 + M[0][0] - M[1][1] - M[2][2]) * 2; qw = (M[2][1] - M[1][2]) / s; qx = .25f * s; qy = (M[0][1] + M[1][0]) / s; qz = (M[0][2] + M[2][0]) / s; }
            else if (M[1][1] > M[2][2]) { float s = sqrtf(1 + M[1][1] - M[0][0] - M[2][2]) * 2; qw = (M[0][2] - M[2][0]) / s; qx = (M[0][1] + M[1][0]) / s; qy = .25f * s; qz = (M[1][2] + M[2][1]) / s; }
            else { float s = sqrtf(1 + M[2][2] - M[0][0] - M[1][1]) * 2; qw = (M[1][0] - M[0][1]) / s; qx = (M[0][2] + M[2][0]) / s; qy = (M[1][2] + M[2][1]) / s; qz = .25f * s; }
            vec3 d = delta(a.cam, b.cam); pcx[0] = qx; pcx[1] = qy; pcx[2] = qz; pcx[3] = qw; pcx[4] = dot(Bp[0], d); pcx[5] = dot(Bp[1], d); pcx[6] = dot(Bp[2], d); }
        if (f.mosh > 1.5f) memcpy(pcx, f.tv, sizeof f.tv);   // no datamosh now: the slot carries the TV station's state
        if (f.mosh == 0) { pcx[0] = f.hit; pcx[1] = f.sick; pcx[2] = f.tvs; pcx[3] = 0; }   // nor then
        pcx[7] = f.zap;  // t.w: the air charging up before a lightning strike
        prevV = f.view[0]; havePrev = true;
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 96, pc); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 96, 32, pcx); vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRendering(c);
        {   // keep this frame's picture (before the HUD goes on) for next frame's datamosh
            const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, SR_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            bar(c, final_.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            bar(c, hist.i, SR_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1; b.srcOffsets[1].x = b.dstOffsets[1].x = W; b.srcOffsets[1].y = b.dstOffsets[1].y = H; b.srcOffsets[1].z = b.dstOffsets[1].z = 1;
            vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, hist.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
            bar(c, hist.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, SR_, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
            histFresh = false;
        }
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, hud.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        // whole-number upscale into the window-sized picture; when the window is not an exact multiple the last column/row is stretched
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale; VkImageBlit bl[4] = {}; int nbk = 0;
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue; VkImageBlit& b = bl[nbk++]; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[0].x = x ? cw : 0; b.srcOffsets[0].y = y ? ch : 0; b.srcOffsets[1].x = x ? cw + 1 : cw; b.srcOffsets[1].y = y ? ch + 1 : ch; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = x ? cw * scale : 0; b.dstOffsets[0].y = y ? ch * scale : 0; b.dstOffsets[1].x = x ? scExt.width : cw * scale; b.dstOffsets[1].y = y ? scExt.height : ch * scale; b.dstOffsets[1].z = 1; }
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, hud.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nbk, bl, VK_FILTER_NEAREST);
        {   // the HUD, drawn at the window's own resolution: one unit is UK real pixels
            bar(c, hud.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
            VkRenderingAttachmentInfo ha = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ha.imageView = hud.v; ha.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ha.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ha.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo hr = { VK_STRUCTURE_TYPE_RENDERING_INFO }; hr.renderArea.extent = scExt; hr.layerCount = 1; hr.colorAttachmentCount = 1; hr.pColorAttachments = &ha; vkCmdBeginRendering(c, &hr);
            VkViewport hv = { 0, 0, (float)(UW * UK), (float)(UH * UK), 0, 1 }; if (f.uiK) { hv.width = (float)scExt.width; hv.height = (float)scExt.height; } VkRect2D hs = { {0, 0}, scExt }; vkCmdSetViewport(c, 0, 1, &hv); vkCmdSetScissor(c, 0, 1, &hs);
            size_t nb = f.ui.size() * sizeof(UiV); if (nb && da + nb <= DYN_BYTES) { memcpy(dyn[fr].p + da, f.ui.data(), nb); float res[4] = { f.uiK ? scExt.width / (float)f.uiK : (float)UW, f.uiK ? scExt.height / (float)f.uiK : (float)UH, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); { const u32 off = 0; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsScene[fr], 1, &off); } vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &da); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
            bar(c, hud.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            if (shot && shotHud) { const VkDeviceSize need = (VkDeviceSize)scExt.width * scExt.height * 4; if (!hudBack.b || need > hudBackN) { if (hudBack.b) { vkDeviceWaitIdle(dev); freeBuf(hudBack); } hudBack = makeBuf(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); hudBackN = need; }   // self-tests: the picture with the HUD on it
                if (need <= hudBackN) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = scExt.width; bc.imageExtent.height = scExt.height; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, hud.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, hudBack.b, 1, &bc); } }
            bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1; b.srcOffsets[1].x = b.dstOffsets[1].x = (int)scExt.width; b.srcOffsets[1].y = b.dstOffsets[1].y = (int)scExt.height; b.srcOffsets[1].z = b.dstOffsets[1].z = 1;
            vkCmdBlitImage(c, hud.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, fr * 2 + 1); qpValid[fr] = true; VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writeBmp(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks): bigger than it needs to be, but no zlib
        int w = W, h = H; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void (*frameHook)(const u8* rgba, int w, int h) = 0;   // the video recorder: a shot path of "*" hands the frame here instead of writing a file
    void writeBmp(const char* path) {   // 2x so it is readable
        if (path[0] == '*') { if (frameHook) frameHook(readback.p, W, H); return; }
        size_t pl = strlen(path); if (pl > 4 && !strcmp(path + pl - 4, ".png")) { writePng(path); return; }
        const bool hb = shotHud && hudBack.b; const int K = hb ? 1 : 2, sw = hb ? (int)scExt.width : W; const u8* src = hb ? hudBack.p : readback.p; int w = sw * K, h = (hb ? (int)scExt.height : H) * K, pitch = (w * 3 + 3) & ~3; std::vector<u8> o(pitch * h); for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const u8* s = src + ((h - 1 - y) / K * sw + x / K) * 4; u8* d = &o[y * pitch + x * 3]; d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; }
        BITMAPFILEHEADER fh = {}; BITMAPINFOHEADER ih = {}; ih.biSize = sizeof ih; ih.biWidth = w; ih.biHeight = h; ih.biPlanes = 1; ih.biBitCount = 24; ih.biSizeImage = (DWORD)o.size(); fh.bfType = 0x4D42; fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + ih.biSizeImage;
        FILE* f = fopen(path, "wb"); if (!f) { LOG("cannot write %s", path); return; } fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f); fwrite(o.data(), o.size(), 1, f); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); if (hudBack.b) freeBuf(hudBack); freeImg(color); freeImg(depth); freeImg(scopeC); freeImg(scopeD); freeImg(final_); freeImg(hist); freeImg(hud); freeBuf(readback); freeBuf(verts); freeBuf(index); freeBuf(heights); if (caveV.b) freeBuf(caveV); freeBuf(sprites);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(instb[i]); freeBuf(dyn[i]); freeBuf(crtb[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pSky, pTerrain, pMesh, pGrass, pFx, pPost, pUi, pBill, pGun }; for (int i = 0; i < 9; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        freeImg(noise); vkDestroySampler(dev, sampN, 0); vkDestroySampler(dev, samp, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0); vkDestroyQueryPool(dev, qp, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0);
        if (dbg) { PFN_vkDestroyDebugUtilsMessengerEXT d = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkDestroyDebugUtilsMessengerEXT"); if (d) d(inst, dbg, 0); } vkDestroyInstance(inst, 0);
    }
};
