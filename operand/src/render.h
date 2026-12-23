// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
// A frame has one or two views (two for a split screen), each with its own camera, its own half of the shadow map and its own fog of war.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "models.h"
#include "world.h"
#define SPVFILE(n) static const u32 spv_##n[] =
SPVFILE(mesh_vert)
#include "spv/mesh.vert.inc"
    ;
SPVFILE(mesh_frag)
#include "spv/mesh.frag.inc"
    ;
SPVFILE(shadow_vert)
#include "spv/shadow.vert.inc"
    ;
SPVFILE(shadow_frag)
#include "spv/shadow.frag.inc"
    ;
SPVFILE(landshadow_vert)
#include "spv/landshadow.vert.inc"
    ;
SPVFILE(land_vert)
#include "spv/land.vert.inc"
    ;
SPVFILE(land_frag)
#include "spv/land.frag.inc"
    ;
SPVFILE(water_frag)
#include "spv/water.frag.inc"
    ;
SPVFILE(sky_vert)
#include "spv/sky.vert.inc"
    ;
SPVFILE(sky_frag)
#include "spv/sky.frag.inc"
    ;
SPVFILE(fx_vert)
#include "spv/fx.vert.inc"
    ;
SPVFILE(fx_frag)
#include "spv/fx.frag.inc"
    ;
SPVFILE(full_vert)
#include "spv/full.vert.inc"
    ;
SPVFILE(post_frag)
#include "spv/post.frag.inc"
    ;
SPVFILE(smooth_frag)
#include "spv/smooth.frag.inc"
    ;
SPVFILE(ui_vert)
#include "spv/ui.vert.inc"
    ;
SPVFILE(ui_frag)
#include "spv/ui.frag.inc"
    ;

struct Inst {
    float r[12];
    float tint[4];
    float misc[4]; // flash, cut off above, seen, ghost
};
struct TV { // a corner of the land
    float p[3];
    int8_t n[4], up[4];
    float h;
};
struct FxV {
    vec3 p;
    float u, v, shape;
    float r, g, b, a;
}; // premultiplied, a=0 is additive
struct UiV {
    float x, y, u, v;
    float r, g, b, a, kind;
};
struct Light {
    vec3 p;
    float radius;
    vec3 col;
};
struct View {
    vec3 cam, r, u, f;
    float tx, ty, zn, zf;
    int x, y, w, h;
    bool fert, grid, shadows;
    float hurt;
    std::vector<Inst> near_[M_COUNT], far_[M_COUNT], ghost[M_COUNT];
    std::vector<FxV> fx;
    std::vector<Light> lights;
    const std::vector<u32>* fog; // a color for every corner of the land
    void clear() {
        for (int m = 0; m < M_COUNT; m++) near_[m].clear(), far_[m].clear(), ghost[m].clear();
        fx.clear(), lights.clear();
        fert = grid = false, shadows = true, hurt = 0, fog = 0;
    }
};
struct FrameDesc {
    float time, turn, danger, blur, fade;
    int nviews, shape; // shape 3: a studio for looking at models
    View view[2];
    vec3 sun, sunCol;
    const World* world;
    std::vector<UiV> ui;
    const u32* map[2]; // new pictures for the minimaps
    void clear() {
        view[0].clear(), view[1].clear();
        ui.clear();
        nviews = 1, danger = blur = fade = 0;
        map[0] = map[1] = 0;
    }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X)                                                                                                                                                                                                                                       \
    X(vkDestroyInstance)                                                                                                                                                                                                                                 \
    X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) \
        X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X)                                                                                                                                                                                                                         \
    X(vkDestroyDevice)                                                                                                                                                                                                                    \
    X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) X(vkCreateCommandPool) X(vkDestroyCommandPool)      \
        X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore)                  \
            X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements)              \
                X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout)               \
                    X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets)                      \
                        X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport)             \
                            X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X)
VK_INST(X) VK_DEV(X)
#undef X
    static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e)                                                                                                    \
    do {                                                                                                          \
        VkResult r_ = (e);                                                                                        \
        if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__);                 \
    } while (0)

static int g_validationErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) g_validationErrors++;
        if (g_validationErrors < 12) LOG("[validation] %s", d->pMessage);
    }
    return VK_FALSE;
}

struct Renderer {
    static const int FIF = 2, MAPW = 512, MAPH = 256;
    struct Buf {
        VkBuffer b;
        VkDeviceMemory m;
        u8* p;
        VkDeviceSize size;
    };
    struct Img {
        VkImage i;
        VkDeviceMemory m;
        VkImageView v, all; // the first mip, every mip
    };
    static const int NLIGHT = 16, MIPS = 6, SHADOW = 2048;
    struct ViewUbo {
        float vp[16], sh[16], cam[4], right[4], up[4], fwd[4], sun[4], sunCol[4], air[4], geo[4], low[4], mid[4], top[4], cliff[4], wat[4], misc[4], lp[NLIGHT][4], lc[NLIGHT][4];
    };
    bool headless, vsync, dirty, curVsync, haveWorld;
    HMODULE dll;
    VkInstance inst;
    VkDebugUtilsMessengerEXT dbg;
    VkPhysicalDevice pd;
    VkDevice dev;
    VkQueue q;
    u32 qf;
    VkSurfaceKHR surf;
    VkPhysicalDeviceProperties props;
    VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc;
    VkExtent2D scExt;
    std::vector<VkImage> scImg;
    std::vector<VkSemaphore> semDone;
    HWND hwnd;
    VkCommandPool pool[FIF];
    VkCommandBuffer cb[FIF];
    VkFence fence[FIF];
    VkSemaphore semAcq[FIF];
    int fr;
    Buf ubo[FIF], instb[FIF], dyn[FIF], mapb[FIF], fogb[FIF], verts, index, land, readback;
    Img color, depth, ldr, final_, shadow, sky, font, icons, maps[2];
    int W, H;
    VkDescriptorSetLayout dslScene, dslTex;
    VkDescriptorPool dpool;
    VkDescriptorSet dsScene[FIF], dsPost, dsUi;
    VkPipelineLayout plScene, plPost, plUi;
    VkSampler samp, sampShadow, sampSky;
    VkPipeline pSky, pLand, pWater, pMesh, pGhost, pFx, pPost, pSmooth, pUi, pShadow, pLandShadow;
    MeshRange range[M_COUNT], lo[M_COUNT];
    u32 nIndex, nLand;
    VkDeviceSize uboStride;
    char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize INST_BYTES = 60000 * sizeof(Inst), DYN_BYTES = 16 * 1024 * 1024, FOG_BYTES = 2 * 70000 * 4;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++)
            if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type");
        return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host) {
        Buf b = {};
        b.size = size;
        VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
        ci.size = size;
        ci.usage = use;
        VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m));
        VKC(vkBindBufferMemory(dev, b.b, b.m, 0));
        if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p));
        return b;
    }
    void freeBuf(Buf& b) {
        if (b.b) vkDestroyBuffer(dev, b.b, 0), vkFreeMemory(dev, b.m, 0);
        memset(&b, 0, sizeof b);
    }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int mips = 1) {
        Img m = {};
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = f;
        ci.extent.width = w, ci.extent.height = h, ci.extent.depth = 1;
        ci.arrayLayers = 1;
        ci.mipLevels = mips;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(dev, m.i, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m));
        VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        vi.image = m.i;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = f;
        vi.subresourceRange.aspectMask = asp;
        vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1;
        VKC(vkCreateImageView(dev, &vi, 0, &m.v));
        vi.subresourceRange.levelCount = mips;
        VKC(vkCreateImageView(dev, &vi, 0, &m.all));
        return m;
    }
    void freeImg(Img& m) {
        if (m.i) {
            vkDestroyImageView(dev, m.v, 0);
            vkDestroyImageView(dev, m.all, 0);
            vkDestroyImage(dev, m.i, 0);
            vkFreeMemory(dev, m.m, 0);
        }
        memset(&m, 0, sizeof m);
    }

    // layout: 0 nothing, 1 models, 2 fx, 3 ui, 4 land with fog, 5 land for the shadow map
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depthTest, bool depthWrite, int blend, int layout) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
        VkShaderModule m[2];
        mi.codeSize = vn, mi.pCode = vs;
        VKC(vkCreateShaderModule(dev, &mi, 0, &m[0]));
        mi.codeSize = fn, mi.pCode = fs;
        VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) {
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        VkVertexInputBindingDescription bd[2] = { { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }, { 1, 4, VK_VERTEX_INPUT_RATE_VERTEX } };
        std::vector<VkVertexInputAttributeDescription> at;
        if (layout == 1) bd[0].stride = sizeof(Vtx), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 } };
        if (layout == 2) bd[0].stride = sizeof(FxV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24 } };
        if (layout == 3) bd[0].stride = sizeof(UiV), at = { { 0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 }, { 2, 0, VK_FORMAT_R32_SFLOAT, 32 } };
        if (layout == 4) bd[0].stride = sizeof(TV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_SNORM, 16 }, { 3, 0, VK_FORMAT_R32_SFLOAT, 20 }, { 4, 1, VK_FORMAT_R8G8B8A8_UNORM, 0 } };
        if (layout == 5) bd[0].stride = sizeof(TV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (layout) {
            vi.vertexBindingDescriptionCount = layout == 4 ? 2 : 1;
            vi.pVertexBindingDescriptions = bd;
            vi.vertexAttributeDescriptionCount = (u32)at.size();
            vi.pVertexAttributeDescriptions = at.data();
        }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
        vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE;
        rs.lineWidth = 1;
        const bool only = cf == VK_FORMAT_UNDEFINED; // the shadow map has depth and nothing else
        if (only) rs.depthBiasEnable = VK_TRUE, rs.depthBiasConstantFactor = 2, rs.depthBiasSlopeFactor = 2;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
        ds.depthTestEnable = depthTest;
        ds.depthWriteEnable = depthWrite;
        ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {};
        ba.colorWriteMask = 15;
        if (blend) {
            ba.blendEnable = VK_TRUE;
            ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
            ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
        bs.attachmentCount = only ? 0 : 1;
        bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
        dn.dynamicStateCount = 2;
        dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        ri.colorAttachmentCount = only ? 0 : 1;
        ri.pColorAttachmentFormats = &cf;
        ri.depthAttachmentFormat = cf == SF || only ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
        ci.pNext = &ri;
        ci.stageCount = 2;
        ci.pStages = st;
        ci.pVertexInputState = &vi;
        ci.pInputAssemblyState = &ia;
        ci.pViewportState = &vp;
        ci.pRasterizationState = &rs;
        ci.pMultisampleState = &ms;
        ci.pDepthStencilState = &ds;
        ci.pColorBlendState = &bs;
        ci.pDynamicState = &dn;
        ci.layout = pl;
        VkPipeline p;
        VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p));
        vkDestroyShaderModule(dev, m[0], 0);
        vkDestroyShaderModule(dev, m[1], 0);
        return p;
    }

    // no window: pictures only, of the size W x H set beforehand
    void init(HWND w, HINSTANCE hi, bool validate, bool vs) {
        hwnd = w;
        headless = !w;
        surf = 0, sc = 0, dbg = 0, fr = 0;
        vsync = vs;
        shotPath[0] = 0;
        dirty = haveWorld = false;
        memset(&color, 0, sizeof(Img));
        depth = ldr = final_ = shadow = sky = font = icons = maps[0] = maps[1] = color;
        memset(&readback, 0, sizeof readback);
        verts = index = land = readback;
        nIndex = nLand = 0;
        memset(range, 0, sizeof range), memset(lo, 0, sizeof lo);
        dll = LoadLibraryA("vulkan-1.dll");
        if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0;
        if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
        if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
        ai.pApplicationName = "OPERAND";
        ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME };
        const char* lay = "VK_LAYER_KHRONOS_validation";
        bool haveLayer = false;
        if (validate) {
            u32 n = 0;
            vkEnumerateInstanceLayerProperties(&n, 0);
            std::vector<VkLayerProperties> l(n + 1);
            vkEnumerateInstanceLayerProperties(&n, l.data());
            for (u32 i = 0; i < n; i++)
                if (!strcmp(l[i].layerName, lay)) haveLayer = true;
            LOG("validation layer: %s", haveLayer ? "on" : "not installed");
        }
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
        ici.pApplicationInfo = &ai;
        ici.enabledExtensionCount = haveLayer ? 3 : 2;
        ici.ppEnabledExtensionNames = ext;
        if (haveLayer) ici.enabledLayerCount = 1, ici.ppEnabledLayerNames = &lay;
        VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT vf = { VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT };
        vf.enabledValidationFeatureCount = 1;
        vf.pEnabledValidationFeatures = &sync;
        if (haveLayer) ici.pNext = &vf;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n)                                                     \
    n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n);               \
    if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (haveLayer) {
            PFN_vkCreateDebugUtilsMessengerEXT f = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT");
            VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
            d.messageSeverity = 0x1100;
            d.messageType = 7;
            d.pfnUserCallback = vkDebug;
            if (f) f(inst, &d, 0, &dbg);
        }
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
        si.hinstance = hi;
        si.hwnd = w;
        if (!headless) VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0;
        vkEnumeratePhysicalDevices(inst, &n, 0);
        std::vector<VkPhysicalDevice> pds(n + 1);
        vkEnumeratePhysicalDevices(inst, &n, pds.data());
        int best = -1;
        pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(pds[i], &p);
            if (p.apiVersion < VK_API_VERSION_1_3) {
                LOG("skip %s: no Vulkan 1.3", p.deviceName);
                continue;
            }
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
            VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
            f2.pNext = &f13;
            vkGetPhysicalDeviceFeatures2(pds[i], &f2);
            if (!f13.dynamicRendering || !f13.synchronization2 || !f13.shaderDemoteToHelperInvocation) continue;
            u32 k = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0);
            std::vector<VkQueueFamilyProperties> fp(k + 1);
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) {
                VkBool32 ok = headless;
                if (!headless) vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok);
                if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1;
                if (score > best) best = score, pd = pds[i], qf = j, props = p;
                break;
            }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s, Vulkan %u.%u.%u", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion));
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1;
        VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
        qi.queueFamilyIndex = qf;
        qi.queueCount = 1;
        qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
        f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE; // the last is for "discard"
        f13.maintenance4 = VK_TRUE;
        const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
        di.pNext = &f13;
        di.queueCreateInfoCount = 1;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = 1;
        di.ppEnabledExtensionNames = &dx;
        VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n)                                         \
    n = (PFN_##n)vkGetDeviceProcAddr(dev, #n);       \
    if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
            pi.queueFamilyIndex = qf;
            VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
            ca.commandPool = pool[i];
            ca.commandBufferCount = 1;
            VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
            fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            VKC(vkCreateFence(dev, &fi, 0, &fence[i]));
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        const VkShaderStageFlags VS = VK_SHADER_STAGE_VERTEX_BIT, FS = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutBinding b[4] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VS | FS, 0 }, { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VS, 0 }, { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 4;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding tb[4];
        for (u32 i = 0; i < 4; i++) tb[i] = { i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 };
        dl.pBindings = tb;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslTex));
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, FIF }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF * 2 + 8 } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        dp.maxSets = FIF + 2;
        dp.poolSizeCount = 3;
        dp.pPoolSizes = ps;
        VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        da.descriptorPool = dpool;
        da.descriptorSetCount = 1;
        da.pSetLayouts = &dslScene;
        for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i]));
        da.pSetLayouts = &dslTex;
        VKC(vkAllocateDescriptorSets(dev, &da, &dsPost));
        VKC(vkAllocateDescriptorSets(dev, &da, &dsUi));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        VkPushConstantRange r1 = { VS, 0, 16 }, r2 = { FS, 0, 64 };
        li.setLayoutCount = 1;
        li.pSetLayouts = &dslScene;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &r1;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        li.pSetLayouts = &dslTex;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        li.pPushConstantRanges = &r2;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        sm.maxLod = 0;
        sm.compareEnable = VK_TRUE;
        sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VKC(vkCreateSampler(dev, &sm, 0, &sampShadow));
        sm.compareEnable = VK_FALSE;
        sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sm.maxLod = (float)MIPS;
        VKC(vkCreateSampler(dev, &sm, 0, &samp));
        sm.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT, sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sm.maxLod = 0;
        VKC(vkCreateSampler(dev, &sm, 0, &sampSky));
        shadow = makeImg(SHADOW * 2, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
#define SPV(n) spv_##n, sizeof spv_##n
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, 0, 1);
        pLandShadow = makePipe(SPV(landshadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, 0, 5);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0);
        pLand = makePipe(SPV(land_vert), SPV(land_frag), plScene, SF, true, true, 0, 4);
        pWater = makePipe(SPV(land_vert), SPV(water_frag), plScene, SF, true, true, 1, 4);
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1);
        pGhost = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, false, 1, 1);
        pFx = makePipe(SPV(fx_vert), SPV(fx_frag), plScene, SF, true, false, 1, 2);
        pPost = makePipe(SPV(full_vert), SPV(post_frag), plPost, CF, false, false, 0, 0);
        pSmooth = makePipe(SPV(full_vert), SPV(smooth_frag), plPost, CF, false, false, 0, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3);
        VkDeviceSize al = props.limits.minUniformBufferOffsetAlignment;
        uboStride = (sizeof(ViewUbo) + al - 1) / al * al;
        for (int i = 0; i < FIF; i++) {
            ubo[i] = makeBuf(uboStride * 2, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            instb[i] = makeBuf(INST_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
            dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            mapb[i] = makeBuf(MAPW * MAPH * 4 * 2, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
            fogb[i] = makeBuf(FOG_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
        }
        std::vector<u32> black(MAPW * MAPH, 0xff000000u);
        setTex(maps[0], MAPW, MAPH, CF, black.data(), 4);
        setTex(maps[1], MAPW, MAPH, CF, black.data(), 4);
        setTex(font, 4, 4, VK_FORMAT_R8_UNORM, black.data(), 1);
        setTex(icons, 4, 4, CF, black.data(), 4);
        setTex(sky, 4, 4, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, black.data(), 4);
        makeSwap();
    }
    void once(void (*f)(Renderer&, VkCommandBuffer, void*), void* arg) { // run some commands and wait for them
        VKC(vkDeviceWaitIdle(dev));
        VKC(vkResetCommandPool(dev, pool[0], 0));
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(cb[0], &bi));
        f(*this, cb[0], arg);
        VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = cb[0];
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos = &ci;
        VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE));
        VKC(vkDeviceWaitIdle(dev));
    }
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        VKC(vkDeviceWaitIdle(dev));
        freeBuf(dst);
        struct A {
            Buf s, d;
            VkDeviceSize n;
        } a;
        a.s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(a.s.p, data, (size_t)n);
        a.d = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        a.n = n;
        once([](Renderer&, VkCommandBuffer c, void* p) {
            A& a = *(A*)p;
            VkBufferCopy r = { 0, 0, a.n };
            vkCmdCopyBuffer(c, a.s.b, a.d.b, 1, &r);
        }, &a);
        freeBuf(a.s);
        dst = a.d;
    }
    static void copyIn(VkCommandBuffer c, VkBuffer from, VkDeviceSize at, VkImage to, int w, int h) {
        const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT, F = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        bar(c, to, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, F, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy r = {};
        r.bufferOffset = at;
        r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        r.imageSubresource.layerCount = 1;
        r.imageExtent.width = w, r.imageExtent.height = h, r.imageExtent.depth = 1;
        vkCmdCopyBufferToImage(c, from, to, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
        bar(c, to, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, F, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    void setTex(Img& m, int w, int h, VkFormat f, const void* data, int bytes) {
        VKC(vkDeviceWaitIdle(dev));
        freeImg(m);
        m = makeImg(w, h, f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        struct A {
            Buf s;
            VkImage i;
            int w, h;
        } a;
        a.s = makeBuf((VkDeviceSize)w * h * bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(a.s.p, data, (size_t)w * h * bytes);
        a.i = m.i, a.w = w, a.h = h;
        once([](Renderer&, VkCommandBuffer c, void* p) {
            A& a = *(A*)p;
            copyIn(c, a.s.b, 0, a.i, a.w, a.h);
        }, &a);
        freeBuf(a.s);
        writeSets();
    }
    void writeTex(VkDescriptorSet s, u32 bind, VkSampler sm, VkImageView v) {
        if (!v) return;
        VkDescriptorImageInfo ii = { sm, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = s, w.dstBinding = bind, w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &ii;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
    }
    void writeSets() { // nothing may be running
        for (int i = 0; i < FIF; i++) {
            VkDescriptorBufferInfo bi[2] = { { ubo[i].b, 0, sizeof(ViewUbo) }, { instb[i].b, 0, VK_WHOLE_SIZE } };
            VkWriteDescriptorSet w[2] = {};
            for (int k = 0; k < 2; k++) {
                w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                w[k].dstSet = dsScene[i], w[k].dstBinding = k, w[k].descriptorCount = 1;
                w[k].descriptorType = k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
                w[k].pBufferInfo = &bi[k];
            }
            vkUpdateDescriptorSets(dev, 2, w, 0, 0);
            writeTex(dsScene[i], 2, sampShadow, shadow.v);
            writeTex(dsScene[i], 3, sampSky, sky.v);
        }
        writeTex(dsPost, 0, samp, color.all), writeTex(dsPost, 1, samp, depth.v), writeTex(dsPost, 2, samp, ldr.v);
        writeTex(dsPost, 3, samp, color.all);
        writeTex(dsUi, 0, samp, font.v), writeTex(dsUi, 1, samp, icons.v), writeTex(dsUi, 2, sampSky, maps[0].v), writeTex(dsUi, 3, sampSky, maps[1].v);
    }
    // a coarse copy of every model, for far away: corners are pulled together on a grid and what falls flat is left out
    static void coarse(const std::vector<Vtx>& in, const MeshRange& a, float cells, std::vector<Vtx>& out, MeshRange& b) {
        b.first = (u32)out.size();
        b.reach = a.reach;
        float g = a.reach / cells;
        auto key = [&](const Vtx& v, int k) { return (int)floorf(v.p[k] / g + .5f); };
        for (u32 i = a.first; i + 2 < a.first + a.count; i += 3) {
            int q[3][3];
            for (int c = 0; c < 3; c++)
                for (int k = 0; k < 3; k++) q[c][k] = key(in[i + c], k);
            bool same = false;
            for (int c = 0; c < 3; c++) {
                int d = (c + 1) % 3;
                if (q[c][0] == q[d][0] && q[c][1] == q[d][1] && q[c][2] == q[d][2]) same = true;
            }
            if (same) continue;
            for (int c = 0; c < 3; c++) {
                Vtx v = in[i + c];
                for (int k = 0; k < 3; k++) v.p[k] = q[c][k] * g;
                out.push_back(v);
            }
        }
        b.count = (u32)out.size() - b.first;
    }
    void setModels(const models::Builder& mb) {
        std::vector<Vtx> v = mb.v;
        memcpy(range, mb.range, sizeof range);
        for (int m = 0; m < M_COUNT; m++) {
            coarse(mb.v, range[m], m >= M_PROP0 ? 11.0f : 16.0f, v, lo[m]);
            if (m == M_HULL || m == M_BLOCK || lo[m].count < 60 || lo[m].count > range[m].count * 3 / 4) lo[m] = range[m];
        }
        upload(verts, v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    }
    void setWorld(const World& w) {
        std::vector<TV> t(w.nv);
        for (int i = 0; i < w.nv; i++) {
            vec3 p = w.vpos[i], n = w.vnor[i], u = w.vup[i];
            float f = w.fert[w.cellAt(p)];
            t[i] = { { p.x, p.y, p.z }, { (int8_t)(n.x * 127), (int8_t)(n.y * 127), (int8_t)(n.z * 127), 0 }, { (int8_t)(u.x * 127), (int8_t)(u.y * 127), (int8_t)(u.z * 127), (int8_t)(f * 63) }, w.vh[i] };
        }
        nLand = (u32)w.nv;
        upload(land, t.data(), t.size() * sizeof(TV), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        std::vector<u32> ix;
        for (int f = 0; f < w.faces; f++)
            for (int j = 0; j < w.NV; j++)
                for (int i = 0; i < w.NU; i++) {
                    u32 a = w.vert(f, i, j), b = a + 1, c = a + w.NU + 1, d = c + 1;
                    if (fabsf(w.vh[a] - w.vh[d]) < fabsf(w.vh[b] - w.vh[c])) { // fold along the flatter way
                        u32 q[6] = { a, b, d, a, d, c };
                        ix.insert(ix.end(), q, q + 6);
                    } else {
                        u32 q[6] = { a, b, c, b, d, c };
                        ix.insert(ix.end(), q, q + 6);
                    }
                }
        nIndex = (u32)ix.size();
        upload(index, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        haveWorld = true;
    }
    static void packSky(const std::vector<float>& rgb, std::vector<u32>& t) { // may run in another thread
        t.resize(rgb.size() / 3);
        for (size_t i = 0; i < t.size(); i++) t[i] = e5(&rgb[i * 3]);
    }
    void setSky(const std::vector<u32>& t, int w, int h) { setTex(sky, w, h, VK_FORMAT_E5B9G9R9_UFLOAT_PACK32, t.data(), 4); }
    void setSky(const std::vector<float>& rgb, int w, int h) {
        std::vector<u32> t;
        packSky(rgb, t);
        setSky(t, w, h);
    }
    static u32 e5(const float* c) {
        float m = tmax(c[0], tmax(c[1], c[2]));
        if (!(m > 1e-7f)) return 0;
        m = tmin(m, 60000.0f);
        int e;
        frexpf(m, &e);
        e = tmax(-15, e) + 15;
        float s = ldexpf(1, -(e - 15 - 9));
        if ((int)(m * s + .5f) == 512) e++, s *= .5f;
        u32 r = 0;
        for (int k = 0; k < 3; k++) r |= (u32)tmin(511, (int)(clampf(c[k], 0, 60000) * s + .5f)) << (9 * k);
        return r | (u32)e << 27;
    }

    void makeTargets() {
        freeImg(color), freeImg(depth), freeImg(ldr), freeImg(final_);
        freeBuf(readback);
        const VkImageUsageFlags A = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, S = VK_IMAGE_USAGE_SAMPLED_BIT, TS = VK_IMAGE_USAGE_TRANSFER_SRC_BIT, TD = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        color = makeImg(W, H, SF, A | S | TS | TD, VK_IMAGE_ASPECT_COLOR_BIT, MIPS);
        ldr = makeImg(W, H, CF, A | S, VK_IMAGE_ASPECT_COLOR_BIT);
        final_ = makeImg(W, H, CF, A | TS, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | S, VK_IMAGE_ASPECT_DEPTH_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        writeSets();
        dirty = false;
    }
    bool makeSwap() { // false while minimized
        VKC(vkDeviceWaitIdle(dev));
        curVsync = vsync;
        if (headless) {
            makeTargets();
            return true;
        }
        VkSurfaceCapabilitiesKHR c;
        VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c));
        VkExtent2D e = c.currentExtent;
        if (e.width == 0xffffffff) {
            RECT r;
            GetClientRect(hwnd, &r);
            e.width = r.right, e.height = r.bottom;
        }
        if (!e.width || !e.height) {
            dirty = true;
            return false;
        }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0);
        std::vector<VkSurfaceFormatKHR> f(n + 1);
        vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data());
        VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++)
            if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
                sf = f[i];
                break;
            }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR;
        vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0);
        std::vector<VkPresentModeKHR> m(n + 1);
        vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) {
            for (u32 i = 0; i < n; i++)
                if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i];
            for (u32 i = 0; i < n; i++)
                if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i];
        }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
        ci.surface = surf;
        ci.minImageCount = tmax(3u, c.minImageCount);
        if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount);
        ci.imageFormat = sf.format;
        ci.imageColorSpace = sf.colorSpace;
        ci.imageExtent = e;
        ci.imageArrayLayers = 1;
        ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform;
        ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        ci.presentMode = pm;
        ci.clipped = VK_TRUE;
        ci.oldSwapchain = sc;
        VkSwapchainKHR ns;
        VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns));
        if (sc) vkDestroySwapchainKHR(dev, sc, 0);
        sc = ns;
        scExt = e;
        for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0);
        scImg.resize(n);
        vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        semDone.resize(n);
        for (u32 i = 0; i < n; i++) {
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i]));
        }
        W = e.width, H = e.height;
        makeTargets();
        LOG("swapchain %ux%u, present mode %d", e.width, e.height, (int)pm);
        return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, int mip = 0, int mips = 1) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        m.srcStageMask = ss, m.srcAccessMask = sa, m.dstStageMask = ds, m.dstAccessMask = da;
        m.oldLayout = a, m.newLayout = b;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = i;
        m.subresourceRange.aspectMask = asp;
        m.subresourceRange.baseMipLevel = mip, m.subresourceRange.levelCount = mips;
        m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.imageMemoryBarrierCount = 1;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    static void set4(float* o, vec3 q, float w) { o[0] = q.x, o[1] = q.y, o[2] = q.z, o[3] = w; }
    void fillUbo(u8* dst, const FrameDesc& f, int vi) {
        const View& d = f.view[vi];
        ViewUbo u;
        memset(&u, 0, sizeof u);
        float ix = 1 / d.tx, iy = -1 / d.ty, A = d.zf / (d.zf - d.zn), B = -d.zn * d.zf / (d.zf - d.zn);
        const float *r = &d.r.x, *up = &d.u.x, *fw = &d.f.x;
        for (int c = 0; c < 3; c++) u.vp[c * 4] = r[c] * ix, u.vp[c * 4 + 1] = up[c] * iy, u.vp[c * 4 + 2] = fw[c] * A, u.vp[c * 4 + 3] = fw[c];
        u.vp[12] = -dot(d.r, d.cam) * ix, u.vp[13] = -dot(d.u, d.cam) * iy, u.vp[14] = -dot(d.f, d.cam) * A + B, u.vp[15] = -dot(d.f, d.cam);
        set4(u.cam, d.cam, f.time);
        set4(u.right, d.r, d.tx);
        set4(u.up, d.u, d.ty);
        set4(u.fwd, d.f, (float)f.shape);
        set4(u.sun, f.sun, f.turn);
        set4(u.sunCol, f.sunCol, 0);
        if (f.world) {
            const Theme& T = THEMES[f.world->theme];
            set4(u.air, T.air, T.airy);
            set4(u.geo, V(f.world->R, f.world->r, f.world->W), f.world->water);
            set4(u.low, T.low, T.high);
            set4(u.mid, T.mid, d.fert ? 1.0f : 0.0f);
            set4(u.top, T.top, 0);
            set4(u.cliff, T.cliff, 0);
            set4(u.wat, T.water, T.lava);
        } else {
            set4(u.air, V(.6f, .7f, .9f), .25f);
            set4(u.low, V(.3f, .3f, .3f), 5), set4(u.mid, V(.35f, .35f, .35f), 0), set4(u.top, V(.4f, .4f, .4f), 0);
        }
        u.misc[0] = (float)vi, u.misc[1] = d.shadows ? 0.0f : 1.0f, u.misc[2] = f.danger, u.misc[3] = d.grid ? 1.0f : 0.0f;
        { // the shadow map: a box around what is in front of you, moved in whole texels so edges do not crawl
            const float S = f.shape == 3 ? 22.0f : 78.0f, D = f.shape == 3 ? 40.0f : 170.0f, tx = 2 * S / SHADOW;
            vec3 lf = -norm(f.sun), lr = norm(cross(lf, fabsf(lf.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), lu = cross(lr, lf), w = f.shape == 3 ? V(0, 0, 0) : d.cam + d.f * (S * .62f);
            float ox = floorf(dot(w, lr) / tx) * tx, oy = floorf(dot(w, lu) / tx) * tx, oz = dot(w, lf);
            const float *R = &lr.x, *U = &lu.x, *F = &lf.x;
            for (int k = 0; k < 3; k++) u.sh[k * 4] = R[k] / S, u.sh[k * 4 + 1] = U[k] / S, u.sh[k * 4 + 2] = F[k] / (2 * D);
            u.sh[12] = -ox / S, u.sh[13] = -oy / S, u.sh[14] = .5f - oz / (2 * D), u.sh[15] = 1;
        }
        for (size_t i = 0; i < d.lights.size() && i < (size_t)NLIGHT; i++) set4(u.lp[i], d.lights[i].p, d.lights[i].radius), set4(u.lc[i], d.lights[i].col, 0);
        memcpy(dst, &u, sizeof u);
    }

    struct Batch {
        u32 at, n;
    };
    void putInst(const std::vector<Inst>* l, Batch* b, u32& at) {
        const u32 maxI = (u32)(INST_BYTES / sizeof(Inst));
        for (int m = 0; m < M_COUNT; m++) {
            b[m].at = at;
            b[m].n = tmin((u32)l[m].size(), maxI - at);
            if (b[m].n) memcpy((Inst*)instb[fr].p + at, l[m].data(), b[m].n * sizeof(Inst));
            at += b[m].n;
        }
    }
    void drawInst(VkCommandBuffer c, const Batch* b, const MeshRange* r) {
        VkDeviceSize zero = 0;
        if (!verts.b) return; // no models yet
        vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
        for (int m = 0; m < M_COUNT; m++)
            if (b[m].n && r[m].count) vkCmdDraw(c, r[m].count, b[m].n, r[m].first, b[m].at);
    }
    void bindScene(VkCommandBuffer c, int v) {
        u32 off = (u32)(uboStride * v);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 1, &off);
    }
    static void port(VkCommandBuffer c, int x, int y, int w, int h) {
        VkViewport vp = { (float)x, (float)y, (float)w, (float)h, 0, 1 };
        VkRect2D sr = { { x, y }, { (u32)w, (u32)h } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
    }
    void begin(VkCommandBuffer c, VkImageView col, VkImageView dep, int w, int h, bool clear = false) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca;
        ca.imageView = col;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = dep;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent.width = w, ri.renderArea.extent.height = h;
        ri.layerCount = 1;
        ri.colorAttachmentCount = col ? 1 : 0;
        ri.pColorAttachments = &ca;
        ri.pDepthAttachment = dep ? &da : 0;
        vkCmdBeginRendering(c, &ri);
    }
    // Halve the picture a few times: the small copies make the glow around bright things and the blur behind menus.
    void mipPass(VkCommandBuffer c) {
        const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        const VkImageLayout S = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, D = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        bar(c, color.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, S, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, T, VK_ACCESS_2_TRANSFER_READ_BIT);
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, D, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, MIPS - 1);
        for (int i = 1; i < MIPS; i++) {
            VkImageBlit b = {};
            b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcSubresource.mipLevel = i - 1, b.dstSubresource.mipLevel = i;
            b.srcOffsets[1] = { tmax(1, W >> (i - 1)), tmax(1, H >> (i - 1)), 1 };
            b.dstOffsets[1] = { tmax(1, W >> i), tmax(1, H >> i), 1 };
            vkCmdBlitImage(c, color.i, S, color.i, D, 1, &b, VK_FILTER_LINEAR);
            bar(c, color.i, D, S, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, T, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, i);
        }
        bar(c, color.i, S, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, MIPS);
    }
    void toTarget(VkCommandBuffer c, VkImage i, VkPipelineStageFlags2 after) {
        bar(c, i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, after | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    }
    void record(VkCommandBuffer c, const FrameDesc& f) {
        static Batch near_[2][M_COUNT], far_[2][M_COUNT], ghost[2][M_COUNT];
        const VkPipelineStageFlags2 FSH = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        const VkImageLayout DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        const VkAccessFlags2 DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DR = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        for (int k = 0; k < 2; k++)
            if (f.map[k]) {
                memcpy(mapb[fr].p + k * MAPW * MAPH * 4, f.map[k], MAPW * MAPH * 4);
                copyIn(c, mapb[fr].b, k * MAPW * MAPH * 4, maps[k].i, MAPW, MAPH);
            }
        u32 at = 0;
        const bool world = haveWorld && f.world && f.shape != 3;
        for (int v = 0; v < f.nviews; v++) {
            fillUbo(ubo[fr].p + uboStride * v, f, v);
            putInst(f.view[v].near_, near_[v], at);
            putInst(f.view[v].far_, far_[v], at);
            putInst(f.view[v].ghost, ghost[v], at);
            if (world && f.view[v].fog) memcpy(fogb[fr].p + v * (FOG_BYTES / 2), f.view[v].fog->data(), nLand * 4);
        }
        // shadows
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FSH | DS, DW, DS, DW | DR, VK_IMAGE_ASPECT_DEPTH_BIT);
        begin(c, 0, shadow.v, SHADOW * 2, SHADOW);
        for (int v = 0; v < f.nviews; v++) {
            if (!f.view[v].shadows) continue;
            port(c, v * SHADOW, 0, SHADOW, SHADOW);
            bindScene(c, v);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow);
            drawInst(c, near_[v], range);
            if (world) {
                VkDeviceSize zero = 0;
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLandShadow);
                vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero);
                vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
            }
        }
        vkCmdEndRendering(c);
        bar(c, shadow.i, DA, RO, DS, DW, FSH, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // the scene
        toTarget(c, color.i, FSH | VK_PIPELINE_STAGE_2_TRANSFER_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FSH | DS, DW, DS, DW | DR, VK_IMAGE_ASPECT_DEPTH_BIT);
        begin(c, color.v, depth.v, W, H, true);
        VkDeviceSize dynAt = 0;
        for (int v = 0; v < f.nviews; v++) {
            const View& w = f.view[v];
            port(c, w.x, w.y, w.w, w.h);
            bindScene(c, v);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh);
            drawInst(c, near_[v], range);
            drawInst(c, far_[v], lo);
            float water[4] = {};
            if (world) {
                VkBuffer lb[2] = { land.b, fogb[fr].b };
                VkDeviceSize lo_[2] = { 0, v * (FOG_BYTES / 2) };
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLand);
                vkCmdBindVertexBuffers(c, 0, 2, lb, lo_);
                vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
                vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, water);
                vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
            }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky);
            vkCmdDraw(c, 3, 1, 0, 0);
            if (world) {
                VkBuffer lb[2] = { land.b, fogb[fr].b };
                VkDeviceSize lo_[2] = { 0, v * (FOG_BYTES / 2) };
                water[0] = 1;
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWater);
                vkCmdBindVertexBuffers(c, 0, 2, lb, lo_);
                vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, water);
                vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
            }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGhost);
            drawInst(c, ghost[v], range);
            size_t nb = w.fx.size() * sizeof(FxV);
            if (nb && dynAt + nb <= DYN_BYTES) {
                memcpy(dyn[fr].p + dynAt, w.fx.data(), nb);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFx);
                vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt);
                vkCmdDraw(c, (u32)w.fx.size(), 1, 0, 0);
                dynAt += nb;
            }
        }
        vkCmdEndRendering(c);
        mipPass(c);
        bar(c, depth.i, DA, RO, DS, DW, FSH, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // tone, then smooth edges, then the interface on top
        toTarget(c, ldr.i, FSH);
        begin(c, ldr.v, 0, W, H);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0);
        for (int v = 0; v < f.nviews; v++) {
            const View& w = f.view[v];
            port(c, w.x, w.y, w.w, w.h);
            float pc[16] = { (float)w.x / W, (float)w.y / H, (float)w.w / W, (float)w.h / H, w.tx, w.ty, w.zn, w.zf, f.time, f.blur, f.fade, w.hurt, (float)W, (float)H, 1, 0 };
            vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64, pc);
            vkCmdDraw(c, 3, 1, 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, ldr.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, RO, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FSH, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        toTarget(c, final_.i, VK_PIPELINE_STAGE_2_TRANSFER_BIT);
        begin(c, final_.v, 0, W, H);
        port(c, 0, 0, W, H);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSmooth);
        vkCmdDraw(c, 3, 1, 0, 0);
        size_t nb = f.ui.size() * sizeof(UiV);
        if (nb && dynAt + nb <= DYN_BYTES) {
            memcpy(dyn[fr].p + dynAt, f.ui.data(), nb);
            float res[4] = { (float)W, (float)H, 0, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsUi, 0, 0);
            vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt);
            vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, final_.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    }
    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync)
            if (!makeSwap()) {
                Sleep(20);
                return;
            }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        u32 im = 0;
        VkResult r = headless ? VK_SUCCESS : vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {
            dirty = true;
            return;
        }
        if (r == VK_SUBOPTIMAL_KHR) dirty = true;
        else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0));
        VkCommandBuffer c = cb[fr];
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(c, &bi));
        record(c, f);
        bool shot = shotPath[0] != 0;
        if (shot) {
            VkBufferImageCopy bc = {};
            bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            bc.imageSubresource.layerCount = 1;
            bc.imageExtent.width = W, bc.imageExtent.height = H, bc.imageExtent.depth = 1;
            vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc);
        }
        if (!headless) {
            bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            VkImageBlit b = {};
            b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[1] = { W, H, 1 };
            b.dstOffsets[1] = { (int)scExt.width, (int)scExt.height, 1 };
            vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
            bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        }
        VKC(vkEndCommandBuffer(c));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos = &ci;
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws;
        if (!headless) {
            ws.semaphore = semAcq[fr];
            ws.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
            ss.semaphore = semDone[im];
            ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = 1;
            si.pWaitSemaphoreInfos = &ws;
            si.pSignalSemaphoreInfos = &ss;
        }
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot || headless) {
            VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
            if (shot) writePng(shotPath);
            shotPath[0] = 0;
        }
        fr = (fr + 1) % FIF;
        if (headless) return;
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &semDone[im];
        pi.swapchainCount = 1;
        pi.pSwapchains = &sc;
        pi.pImageIndices = &im;
        r = vkQueuePresentKHR(q, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true;
        else VKC(r);
    }
    void writePng(const char* path) { // not compressed, which keeps this short
        std::vector<u8> raw, o;
        raw.reserve((size_t)(W * 3 + 1) * H);
        for (int y = 0; y < H; y++) {
            raw.push_back(0);
            for (int x = 0; x < W; x++) {
                const u8* s = readback.p + ((size_t)y * W + x) * 4;
                raw.insert(raw.end(), s, s + 3);
            }
        }
        static u32 tab[256];
        for (u32 i = 0; i < 256; i++) {
            u32 k = i;
            for (int j = 0; j < 8; j++) k = k & 1 ? 0xEDB88320u ^ (k >> 1) : k >> 1;
            tab[i] = k;
        }
        auto be = [&](u32 a) {
            for (int i = 24; i >= 0; i -= 8) o.push_back((u8)(a >> i));
        };
        auto chunk = [&](const char* id, const std::vector<u8>& d) {
            be((u32)d.size());
            size_t at = o.size();
            o.insert(o.end(), id, id + 4);
            o.insert(o.end(), d.begin(), d.end());
            u32 k = ~0u;
            for (size_t i = at; i < o.size(); i++) k = tab[(k ^ o[i]) & 255] ^ (k >> 8);
            be(~k);
        };
        static const u8 SIG[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
        o.insert(o.end(), SIG, SIG + 8);
        std::vector<u8> h = { (u8)(W >> 24), (u8)(W >> 16), (u8)(W >> 8), (u8)W, (u8)(H >> 24), (u8)(H >> 16), (u8)(H >> 8), (u8)H, 8, 2, 0, 0, 0 }, z = { 0x78, 1 };
        chunk("IHDR", h);
        u32 a = 1, b = 0;
        for (size_t i = 0; i < raw.size(); i += 65535) {
            u32 n = (u32)tmin(raw.size() - i, (size_t)65535);
            u8 hd[5] = { (u8)(i + n >= raw.size()), (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) };
            z.insert(z.end(), hd, hd + 5);
            z.insert(z.end(), raw.begin() + i, raw.begin() + i + n);
        }
        for (u8 q8 : raw) a = (a + q8) % 65521, b = (b + a) % 65521;
        u32 ad = b << 16 | a;
        for (int i = 24; i >= 0; i -= 8) z.push_back((u8)(ad >> i));
        chunk("IDAT", z);
        chunk("IEND", std::vector<u8>());
        FILE* f = fopen(path, "wb");
        if (!f) {
            LOG("cannot write %s", path);
            return;
        }
        fwrite(o.data(), o.size(), 1, f);
        fclose(f);
    }
    void shutdown() { // the driver cleans up after a process that ends; only what is still running has to be waited for
        vkDeviceWaitIdle(dev);
        if (sc) vkDestroySwapchainKHR(dev, sc, 0);
        if (surf) vkDestroySurfaceKHR(inst, surf, 0);
    }
};
