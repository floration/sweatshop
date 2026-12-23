// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "models.h"
#include "shaders_spv.h"

struct Inst {
    float r[12];
    float tint[4];
    float misc[4];
};
struct FxV {
    vec3 p;
    float u, v, shape;
    float r, g, b, a;
}; // premultiplied, a=0 is additive
struct UiV {
    float x, y;
    float r, g, b, a;
};
struct Light {
    vec3 rel;
    float radius;
    vec3 col;
};
struct ViewDesc {
    vec3 cam, r, u, f;
    float tx, ty, zn, zf;
};

// the hour, the weather and what color they make everything
struct Air {
    float fog, night, lamps, danger, rain, wind, feet, studio;
    vec3 key; // towards the sun or the moon, whichever does the lighting
    float keyShadow;
    vec3 keyCol, sky, gnd, sun, moon;
    float sunV, moonV;
    vec3 hor, horSun, zen, cloudA, cloudB;
    float cloudy;
};

struct FrameDesc {
    float time;
    ViewDesc view;
    float speed, hurt, low, fade, grey, blur;
    vec3 flash;
    Air air;
    bool ground, grass, shadows; // what to draw besides the models
    float uiW, uiH;
    std::vector<Inst> inst[4][M_COUNT]; // 0 world, 1 the weapons floating in front of you, 2 whatever casts a shadow, 3 world, far off
    std::vector<FxV> fx;
    std::vector<UiV> ui;
    std::vector<Light> lights;
    void clear() {
        for (int i = 0; i < 4; i++)
            for (int m = 0; m < M_COUNT; m++) inst[i][m].clear();
        fx.clear();
        ui.clear();
        lights.clear();
        speed = hurt = low = fade = grey = blur = 0;
        flash = V(0, 0, 0);
        ground = grass = shadows = true;
    }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X)                                                                                                               \
    X(vkDestroyInstance)                                                                                                         \
    X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2)                               \
        X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties)                                       \
            X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR)          \
                X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR)      \
                    X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X)                                                                                                                \
    X(vkDestroyDevice)                                                                                                           \
    X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR)          \
        X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) X(vkCreateCommandPool) X(vkDestroyCommandPool)           \
            X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence)     \
                X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore)                 \
                    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory)                  \
                        X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage)                    \
                            X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView)      \
                                X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule)          \
                                    X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines)            \
                                        X(vkDestroyPipeline) X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout)      \
                                            X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets)     \
                                                X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets)        \
                                                    X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw)               \
                                                        X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport)            \
                                                            X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering)       \
                                                                X(vkCmdPipelineBarrier2) X(vkCmdBlitImage)                       \
                                                                    X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer)                 \
                                                                        X(vkCreateQueryPool) X(vkDestroyQueryPool)               \
                                                                            X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2)       \
                                                                                X(vkGetQueryPoolResults)
#define X(n) static PFN_##n n;
VK_GLOBAL(X)
VK_INST(X) VK_DEV(X)
#undef X
    static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e)                                                                                                                   \
    do {                                                                                                                         \
        VkResult r_ = (e);                                                                                                       \
        if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__);                                \
    } while (0)

static int g_validationErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT,
                                              const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) g_validationErrors++;
        LOG("[validation] %s", d->pMessage);
    }
    return VK_FALSE;
}

struct Renderer {
    static const int FIF = 2, SPARE = 0;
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
    static const int NLIGHT = 24, MIPS = 6, SHADOW = 2048;
    struct ViewUbo {
        float vp[16], sh[16], cam[4], right[4], up[4], fwd[4], env[4], key[4], keyCol[4], sky[4], gnd[4], sun[4], moon[4], hor[4],
            horSun[4], zen[4], cloudA[4], cloudB[4], misc[4], lp[NLIGHT][4], lc[NLIGHT][4];
    };
    bool headless;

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
    VkFormat scFmt;
    VkExtent2D scExt;
    std::vector<VkImage> scImg;
    std::vector<VkSemaphore> semDone;
    bool vsync, dirty, curVsync;
    HWND hwnd;
    VkCommandPool pool[FIF];
    VkCommandBuffer cb[FIF];
    VkFence fence[FIF];
    VkSemaphore semAcq[FIF];
    int fr;
    VkQueryPool qp;
    bool qpValid[FIF];
    float gpuMs;
    Buf ubo[FIF], instb[FIF], dyn[FIF], verts, index, heights, readback;
    Img color, depth, final_, shadow;
    int W, H, scale;
    int targetLines;
    VkDescriptorSetLayout dslScene, dslPost;
    VkDescriptorPool dpool;
    VkDescriptorSet dsScene[FIF], dsPost;
    VkPipelineLayout plScene, plPost, plUi;
    VkSampler samp, sampShadow;
    VkPipeline pSky, pStreet, pMesh, pFx, pPost, pUi, pGrass, pShadow;
    MeshRange range[M_COUNT], lo[M_COUNT];
    u32 nIndex;
    VkDeviceSize uboStride;
    char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize INST_BYTES = 48000 * sizeof(Inst), DYN_BYTES = 12 * 1024 * 1024;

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
        ai.memoryTypeIndex =
            memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
                                           : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m));
        VKC(vkBindBufferMemory(dev, b.b, b.m, 0));
        if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p));
        return b;
    }
    void freeBuf(Buf& b) {
        if (b.b) {
            vkDestroyBuffer(dev, b.b, 0);
            vkFreeMemory(dev, b.m, 0);
        }
        memset(&b, 0, sizeof b);
    }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int mips = 1) {
        Img m = {};
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = f;
        ci.extent.width = w;
        ci.extent.height = h;
        ci.extent.depth = 1;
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

    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depthTest,
                        bool depthWrite, int blend, int layout) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
        VkShaderModule m[2];
        mi.codeSize = vn;
        mi.pCode = vs;
        VKC(vkCreateShaderModule(dev, &mi, 0, &m[0]));
        mi.codeSize = fn;
        mi.pCode = fs;
        VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) {
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX };
        VkVertexInputAttributeDescription at[3] = {};
        int na = 0;
        if (layout == 1) {
            bd.stride = sizeof(Vtx);
            VkVertexInputAttributeDescription a[3] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
                                                       { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 },
                                                       { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 } };
            memcpy(at, a, sizeof a);
            na = 3;
        }
        if (layout == 2) {
            bd.stride = sizeof(FxV);
            VkVertexInputAttributeDescription a[3] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 },
                                                       { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 },
                                                       { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24 } };
            memcpy(at, a, sizeof a);
            na = 3;
        }
        if (layout == 3) {
            bd.stride = sizeof(UiV);
            VkVertexInputAttributeDescription a[2] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 },
                                                       { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 8 } };
            memcpy(at, a, sizeof a);
            na = 2;
        }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (na) {
            vi.vertexBindingDescriptionCount = 1;
            vi.pVertexBindingDescriptions = &bd;
            vi.vertexAttributeDescriptionCount = na;
            vi.pVertexAttributeDescriptions = at;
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
        if (only) {
            rs.depthBiasEnable = VK_TRUE;
            rs.depthBiasConstantFactor = 2;
            rs.depthBiasSlopeFactor = 2;
        }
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
    void init(HWND w, HINSTANCE hi, bool validate, bool vs, int lines) {
        hwnd = w;
        headless = !w;
        surf = 0;
        scale = 1;
        vsync = vs;
        targetLines = lines;
        shotPath[0] = 0;
        fr = 0;
        sc = 0;
        dbg = 0;
        dirty = false;
        gpuMs = 0;
        memset(&color, 0, sizeof(Img));
        depth = final_ = color;
        memset(&readback, 0, sizeof readback);
        dll = LoadLibraryA("vulkan-1.dll");
        if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0;
        if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
        if (ver < VK_API_VERSION_1_3)
            fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver),
                  VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
        ai.pApplicationName = "ZONKERS";
        ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
                               VK_EXT_DEBUG_UTILS_EXTENSION_NAME };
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
        if (haveLayer) {
            ici.enabledLayerCount = 1;
            ici.ppEnabledLayerNames = &lay;
        }
        VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT vf = { VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT };
        vf.enabledValidationFeatureCount = 1;
        vf.pEnabledValidationFeatures = &sync;
        if (haveLayer) ici.pNext = &vf;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n)                                                                                                                     \
    n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n);                                                                               \
    if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (haveLayer) {
            PFN_vkCreateDebugUtilsMessengerEXT f =
                (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT");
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
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU     ? 3
                            : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2
                                                                                     : 1;
                if (score > best) {
                    best = score;
                    pd = pds[i];
                    qf = j;
                    props = p;
                }
                break;
            }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s, Vulkan %u.%u.%u, driver 0x%x", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion),
            VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion), props.driverVersion);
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
#define X(n)                                                                                                                     \
    n = (PFN_##n)vkGetDeviceProcAddr(dev, #n);                                                                                   \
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
            qpValid[i] = false;
        }
        VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
        qc.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qc.queryCount = FIF * 2;
        VKC(vkCreateQueryPool(dev, &qc, 0, &qp));

        VkDescriptorSetLayoutBinding b[4] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1,
                                                VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 },
                                              { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, 0 },
                                              { 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT, 0 },
                                              { 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 4;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb[1] = { { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT,
                                                 0 } };
        dl.bindingCount = 1;
        dl.pBindings = pb;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, FIF },
                                       { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 2 },
                                       { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF + 1 } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        dp.maxSets = FIF + 1;
        dp.poolSizeCount = 3;
        dp.pPoolSizes = ps;
        VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        da.descriptorPool = dpool;
        da.descriptorSetCount = 1;
        da.pSetLayouts = &dslScene;
        for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i]));
        da.pSetLayouts = &dslPost;
        VKC(vkAllocateDescriptorSets(dev, &da, &dsPost));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        li.setLayoutCount = 1;
        li.pSetLayouts = &dslScene;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48 }, pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 };
        li.pSetLayouts = &dslPost;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &pr1;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost));
        li.setLayoutCount = 0;
        li.pPushConstantRanges = &pr2;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        sm.maxLod = 0;
        sm.compareEnable = VK_TRUE;
        sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VKC(vkCreateSampler(dev, &sm, 0, &sampShadow));
        sm.compareEnable = VK_FALSE;
        sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        sm.maxLod = (float)MIPS;
        VKC(vkCreateSampler(dev, &sm, 0, &samp));
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                         VK_IMAGE_ASPECT_DEPTH_BIT);
#define SPV(n) spv_##n, sizeof spv_##n
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, 0, 1);
        pGrass = makePipe(SPV(grass_vert), SPV(grass_frag), plScene, SF, true, true, 0, 0);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0);
        pStreet = makePipe(SPV(terrain_vert), SPV(terrain_frag), plScene, SF, true, true, 0, 0);
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1);
        pFx = makePipe(SPV(fx_vert), SPV(fx_frag), plScene, SF, true, false, 1, 2);
        pPost = makePipe(SPV(post_vert), SPV(post_frag), plPost, CF, false, false, 0, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3);

        VkDeviceSize al = props.limits.minUniformBufferOffsetAlignment;
        uboStride = (sizeof(ViewUbo) + al - 1) / al * al;
        for (int i = 0; i < FIF; i++) {
            ubo[i] = makeBuf(uboStride * 2, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            instb[i] = makeBuf(INST_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
            dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
        }
        const ModelBuilder& mb = models();
        memcpy(range, mb.range, sizeof range);
        memcpy(lo, mb.lo, sizeof lo);
        LOG("models: %u triangles", (u32)mb.v.size() / 3);
        upload(verts, mb.v.data(), mb.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        std::vector<u32> ix;
        for (int z = 0; z < HN; z++)
            for (int x = 0; x < HN; x++) {
                u32 a = z * (HN + 1) + x;
                u32 t[6] = { a, a + 1, a + HN + 1, a + 1, a + HN + 2, a + HN + 1 };
                ix.insert(ix.end(), t, t + 6);
            }
        nIndex = (u32)ix.size();
        upload(index, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        std::vector<float> zero(HN * HN * 4, 0.0f);
        upload(heights, zero.data(), zero.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        writeSceneSets();
        makeSwap();
    }
    void writeSceneSets() {
        for (int i = 0; i < FIF; i++) {
            VkDescriptorBufferInfo bi[3] = { { ubo[i].b, 0, sizeof(ViewUbo) },
                                             { instb[i].b, 0, VK_WHOLE_SIZE },
                                             { heights.b, 0, VK_WHOLE_SIZE } };
            VkWriteDescriptorSet w[4] = {};
            VkDescriptorImageInfo si = { sampShadow, shadow.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
            w[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            w[3].dstSet = dsScene[i];
            w[3].dstBinding = 3;
            w[3].descriptorCount = 1;
            w[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            w[3].pImageInfo = &si;
            for (int k = 0; k < 3; k++) {
                w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                w[k].dstSet = dsScene[i];
                w[k].dstBinding = k;
                w[k].descriptorCount = 1;
                w[k].descriptorType = k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
                w[k].pBufferInfo = &bi[k];
            }
            vkUpdateDescriptorSets(dev, 4, w, 0, 0);
        }
    }
    // Device must be idle or the target unused.
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, data, (size_t)n);
        dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        VKC(vkDeviceWaitIdle(dev));
        VKC(vkResetCommandPool(dev, pool[0], 0));
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(cb[0], &bi));
        VkBufferCopy c = { 0, 0, n };
        vkCmdCopyBuffer(cb[0], s.b, dst.b, 1, &c);
        VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = cb[0];
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos = &ci;
        VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE));
        VKC(vkDeviceWaitIdle(dev));
        freeBuf(s);
    }
    void setLand(const float* four) {
        VKC(vkDeviceWaitIdle(dev));
        freeBuf(heights);
        upload(heights, four, HN * HN * 16, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        writeSceneSets();
    }

    static int pickScale(int w, int h, int lines) {
        int s = tmax(1, (int)(h / (float)lines + 0.5f));
        while (s > 1 && (w / s < 800 || h / s < 450)) s--;
        return s;
    }                 // never so coarse that the menus cannot fit
    int uiScale() const { return tmax(1, tmin(H / 450, W / 800)); }
    void makeTargets() {
        freeImg(color);
        freeImg(depth);
        freeImg(final_);
        freeBuf(readback);
        VkImageUsageFlags cu = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                               VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        color = makeImg(W, H, SF, cu, VK_IMAGE_ASPECT_COLOR_BIT, MIPS);
        final_ =
            makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        VkDescriptorImageInfo ii[1] = { { samp, color.all, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = dsPost;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = ii;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
        dirty = false;
    }
    bool makeSwap() { // false while minimized
        VKC(vkDeviceWaitIdle(dev));
        if (headless) {
            curVsync = vsync;
            makeTargets();
            return true;
        }
        VkSurfaceCapabilitiesKHR c;
        VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c));
        VkExtent2D e = c.currentExtent;
        if (e.width == 0xffffffff) {
            RECT r;
            GetClientRect(hwnd, &r);
            e.width = r.right;
            e.height = r.bottom;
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
            if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) &&
                f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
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
        curVsync = vsync;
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
        scFmt = sf.format;
        scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0);
        scImg.resize(n);
        vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        semDone.resize(n);
        for (u32 i = 0; i < n; i++) {
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i]));
        }
        // Render small, scale up by a whole number: square pixels at every window size.
        scale = pickScale(e.width, e.height, targetLines);
        W = (e.width + scale - 1) / scale;
        H = (e.height + scale - 1) / scale;
        makeTargets();
        LOG("swapchain %ux%u, internal %dx%d x%d, present mode %d", e.width, e.height, W, H, scale, (int)pm);
        return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa,
                    VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, int mip = 0,
                    int mips = 1) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        m.srcStageMask = ss;
        m.srcAccessMask = sa;
        m.dstStageMask = ds;
        m.dstAccessMask = da;
        m.oldLayout = a;
        m.newLayout = b;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = i;
        m.subresourceRange.aspectMask = asp;
        m.subresourceRange.baseMipLevel = mip;
        m.subresourceRange.levelCount = mips;
        m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.imageMemoryBarrierCount = 1;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    void fillUbo(u8* dst, const ViewDesc& d, const FrameDesc& f) {
        ViewUbo u;
        memset(&u, 0, sizeof u);
        float ix = 1 / d.tx, iy = -1 / d.ty, A = d.zf / (d.zf - d.zn), B = -d.zn * d.zf / (d.zf - d.zn);
        const float* r = &d.r.x;
        const float* up = &d.u.x;
        const float* fw = &d.f.x;
        for (int c = 0; c < 3; c++) {
            u.vp[c * 4 + 0] = r[c] * ix;
            u.vp[c * 4 + 1] = up[c] * iy;
            u.vp[c * 4 + 2] = fw[c] * A;
            u.vp[c * 4 + 3] = fw[c];
        }
        u.vp[14] = B;
        memcpy(u.cam, &d.cam, 12);
        u.cam[3] = f.time;
        memcpy(u.right, &d.r, 12);
        u.right[3] = d.tx;
        memcpy(u.up, &d.u, 12);
        u.up[3] = d.ty;
        memcpy(u.fwd, &d.f, 12);
        const Air& a = f.air;
        auto set4 = [](float* o, vec3 q, float w) {
            o[0] = q.x;
            o[1] = q.y;
            o[2] = q.z;
            o[3] = w;
        };
        set4(u.env, V(a.fog, a.night, a.lamps), a.danger);
        set4(u.key, a.key, f.shadows ? a.keyShadow : 0);
        set4(u.keyCol, a.keyCol, 0);
        set4(u.sky, a.sky, 0);
        set4(u.gnd, a.gnd, 0);
        set4(u.sun, a.sun, a.sunV);
        set4(u.moon, a.moon, a.moonV);
        set4(u.hor, a.hor, 0);
        set4(u.horSun, a.horSun, 0);
        set4(u.zen, a.zen, 0);
        set4(u.cloudA, a.cloudA, a.cloudy);
        set4(u.cloudB, a.cloudB, 0);
        set4(u.misc, V(a.rain, a.wind, a.feet), a.studio);
        { // the shadow map: a box around what is in front of you, moved in whole texels so edges do not crawl
            const float S = 80, D = 170, tx = 2 * S / SHADOW;
            vec3 lf = -norm(a.key), lr = norm(cross(lf, fabsf(lf.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), lu = cross(lr, lf),
                 c = norm(V(d.f.x, 0, d.f.z)) * (S * .55f), w = d.cam + c;
            float ox = dot(w, lr), oy = dot(w, lu);
            ox -= floorf(ox / tx) * tx;
            oy -= floorf(oy / tx) * tx;
            const float *R = &lr.x, *U = &lu.x, *F = &lf.x;
            for (int k = 0; k < 3; k++) {
                u.sh[k * 4 + 0] = R[k] / S;
                u.sh[k * 4 + 1] = U[k] / S;
                u.sh[k * 4 + 2] = F[k] / (2 * D);
            }
            u.sh[12] = (ox - dot(c, lr)) / S;
            u.sh[13] = (oy - dot(c, lu)) / S;
            u.sh[14] = .5f - dot(c, lf) / (2 * D);
            u.sh[15] = 1;
        }
        const std::vector<Light>& L = f.lights;
        for (size_t i = 0; i < L.size() && i < (size_t)NLIGHT; i++) {
            memcpy(u.lp[i], &L[i].rel, 12);
            u.lp[i][3] = L[i].radius;
            memcpy(u.lc[i], &L[i].col, 12);
        }
        memcpy(dst, &u, sizeof u);
    }

    void drawInst(VkCommandBuffer c, const FrameDesc& f, int li, u32& instAt) {
        Inst* ip = (Inst*)instb[fr].p;
        const u32 maxI = (u32)(INST_BYTES / sizeof(Inst));
        VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
        for (int m = 0; m < M_COUNT; m++) {
            const std::vector<Inst>& a = f.inst[li][m];
            u32 n = tmin((u32)a.size(), maxI - instAt);
            const MeshRange g = li >= 2 ? lo[m] : range[m];
            if (!n || !g.count) continue;
            memcpy(ip + instAt, a.data(), n * sizeof(Inst));
            vkCmdDraw(c, g.count, n, g.first, instAt);
            instAt += n;
        }
    }
    void shadowPass(VkCommandBuffer c, const FrameDesc& f, u32& instAt) {
        const VkImageLayout DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        const VkPipelineStageFlags2 DS =
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | DS,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
            VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        da.imageView = shadow.v;
        da.imageLayout = DA;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent.width = ri.renderArea.extent.height = SHADOW;
        ri.layerCount = 1;
        ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)SHADOW, (float)SHADOW, 0, 1 };
        VkRect2D sr = { { 0, 0 }, { (u32)SHADOW, (u32)SHADOW } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
        u32 off = 0;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 1, &off);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow);
        if (f.shadows) drawInst(c, f, 2, instAt);
        vkCmdEndRendering(c);
        bar(c, shadow.i, DA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    }
    // Halve the picture a few times: the small copies make the glow around bright things and the blur behind menus.
    void mipPass(VkCommandBuffer c) {
        const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        const VkImageLayout S = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, D = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        bar(c, color.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, S, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, T, VK_ACCESS_2_TRANSFER_READ_BIT);
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, D, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, T,
            VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, MIPS - 1);
        for (int i = 1; i < MIPS; i++) {
            VkImageBlit b = {};
            b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcSubresource.mipLevel = i - 1;
            b.dstSubresource.mipLevel = i;
            b.srcOffsets[1].x = tmax(1, W >> (i - 1));
            b.srcOffsets[1].y = tmax(1, H >> (i - 1));
            b.dstOffsets[1].x = tmax(1, W >> i);
            b.dstOffsets[1].y = tmax(1, H >> i);
            b.srcOffsets[1].z = b.dstOffsets[1].z = 1;
            vkCmdBlitImage(c, color.i, S, color.i, D, 1, &b, VK_FILTER_LINEAR);
            bar(c, color.i, D, S, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, T, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, i);
        }
        bar(c, color.i, S, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, MIPS);
    }

    void scenePass(VkCommandBuffer c, const FrameDesc& f, Img& col, Img& dep, int w, int h, u32& instAt, VkDeviceSize& dynAt) {
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        const VkPipelineStageFlags2 DS =
            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        bar(c, col.i, VK_IMAGE_LAYOUT_UNDEFINED, CA,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, dep.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
            VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca;
        ca.imageView = col.v;
        ca.imageLayout = CA;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = dep.v;
        da.imageLayout = DA;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent.width = w;
        ri.renderArea.extent.height = h;
        ri.layerCount = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments = &ca;
        ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)w, (float)h, 0.04f, 1 };
        VkRect2D sr = { { 0, 0 }, { (u32)w, (u32)h } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
        u32 off = 0;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 1, &off);
        for (int li = 1; li >= 0; li--) { // what floats in front of you gets the nearest slice of the depth range so they never poke into a wall
            VkViewport v2 = vp;
            if (li == 1) {
                v2.minDepth = 0;
                v2.maxDepth = 0.04f;
            }
            vkCmdSetViewport(c, 0, 1, &v2);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh);
            drawInst(c, f, li, instAt);
            if (!li) drawInst(c, f, 3, instAt);
        }
        if (f.ground) {
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pStreet);
            vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
            if (f.grass) {
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGrass);
                vkCmdDraw(c, 9, 260 * 260, 0, 0);
            }
        }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky);
        vkCmdDraw(c, 3, 1, 0, 0);
        const std::vector<FxV>& x = f.fx;
        size_t nb = x.size() * sizeof(FxV);
        if (nb && dynAt + nb <= DYN_BYTES) {
            memcpy(dyn[fr].p + dynAt, x.data(), nb);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFx);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt);
            vkCmdDraw(c, (u32)x.size(), 1, 0, 0);
            dynAt += nb;
        }
        vkCmdEndRendering(c);
        mipPass(c);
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
        if (r == VK_SUBOPTIMAL_KHR)
            dirty = true;
        else
            VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        if (qpValid[fr]) {
            u64 t[2];
            if (vkGetQueryPoolResults(dev, qp, fr * 2, 2, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS)
                gpuMs = lerpf(gpuMs, (float)((t[1] - t[0]) * (double)props.limits.timestampPeriod * 1e-6), 0.1f);
        }
        VKC(vkResetCommandPool(dev, pool[fr], 0));
        VkCommandBuffer c = cb[fr];
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(c, &bi));
        vkCmdResetQueryPool(c, qp, fr * 2, 2);
        vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, qp, fr * 2);
        fillUbo(ubo[fr].p, f.view, f);
        u32 ia = 0;
        VkDeviceSize da = 0;
        shadowPass(c, f, ia);
        scenePass(c, f, color, depth, W, H, ia, da);
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        ca.imageView = final_.v;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent.width = W;
        ri.renderArea.extent.height = H;
        ri.layerCount = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 };
        VkRect2D sr = { { 0, 0 }, { (u32)W, (u32)H } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
        float pc[12] = { (float)W, (float)H, f.time, f.speed, f.hurt, f.low, f.fade, f.grey, f.flash.x, f.flash.y, f.flash.z, f.blur };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0);
        vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48, pc);
        vkCmdDraw(c, 3, 1, 0, 0);
        size_t nb = f.ui.size() * sizeof(UiV);
        if (nb && da + nb <= DYN_BYTES) {
            memcpy(dyn[fr].p + da, f.ui.data(), nb);
            float res[4] = { (float)W / uiScale(), (float)H / uiScale(), 0, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi);
            vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &da);
            vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, final_.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0;
        if (shot) {
            VkBufferImageCopy bc = {};
            bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            bc.imageSubresource.layerCount = 1;
            bc.imageExtent.width = W;
            bc.imageExtent.height = H;
            bc.imageExtent.depth = 1;
            vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc);
        }
        if (headless) {
            VKC(vkEndCommandBuffer(c));
            VkCommandBufferSubmitInfo hc = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
            hc.commandBuffer = c;
            VkSubmitInfo2 hs = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
            hs.commandBufferInfoCount = 1;
            hs.pCommandBufferInfos = &hc;
            VKC(vkQueueSubmit2(q, 1, &hs, fence[fr]));
            VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
            if (shot) writePng(shotPath);
            shotPath[0] = 0;
            fr = (fr + 1) % FIF;
            return;
        }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0,
            VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        // whole-number upscale; when the window is not an exact multiple the last column/row is cropped
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale;
        VkImageBlit bl[4] = {};
        int nbk = 0;
        for (int y = 0; y < 2; y++)
            for (int x = 0; x < 2; x++) {
                if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue;
                VkImageBlit& b = bl[nbk++];
                b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
                b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
                b.srcOffsets[0].x = x ? cw : 0;
                b.srcOffsets[0].y = y ? ch : 0;
                b.srcOffsets[1].x = x ? cw + 1 : cw;
                b.srcOffsets[1].y = y ? ch + 1 : ch;
                b.srcOffsets[1].z = 1;
                b.dstOffsets[0].x = x ? cw * scale : 0;
                b.dstOffsets[0].y = y ? ch * scale : 0;
                b.dstOffsets[1].x = x ? scExt.width : cw * scale;
                b.dstOffsets[1].y = y ? scExt.height : ch * scale;
                b.dstOffsets[1].z = 1;
            }
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nbk,
                       bl, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT,
            VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, fr * 2 + 1);
        qpValid[fr] = true;
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws;
        ws.semaphore = semAcq[fr];
        ws.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        ss.semaphore = semDone[im];
        ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.waitSemaphoreInfoCount = 1;
        si.pWaitSemaphoreInfos = &ws;
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos = &ci;
        si.signalSemaphoreInfoCount = 1;
        si.pSignalSemaphoreInfos = &ss;
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) {
            VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
            writePng(shotPath);
            shotPath[0] = 0;
        }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &semDone[im];
        pi.swapchainCount = 1;
        pi.pSwapchains = &sc;
        pi.pImageIndices = &im;
        r = vkQueuePresentKHR(q, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR)
            dirty = true;
        else
            VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) { // not compressed, which keeps this short
        std::vector<u8> raw, o;
        raw.reserve((size_t)(W * 3 + 1) * H);
        for (int y = 0; y < H; y++) {
            raw.push_back(0);
            for (int x = 0; x < W; x++) {
                const u8* s = readback.p + (y * W + x) * 4;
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
        std::vector<u8> h = { (u8)(W >> 24), (u8)(W >> 16), (u8)(W >> 8), (u8)W, (u8)(H >> 24), (u8)(H >> 16), (u8)(H >> 8), (u8)H,
                              8, 2, 0, 0, 0 }, z = { 0x78, 1 };
        chunk("IHDR", h);
        u32 a = 1, b = 0;
        for (size_t i = 0; i < raw.size(); i += 65535) {
            u32 n = (u32)tmin(raw.size() - i, (size_t)65535);
            u8 hd[5] = { (u8)(i + n >= raw.size()), (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) };
            z.insert(z.end(), hd, hd + 5);
            z.insert(z.end(), raw.begin() + i, raw.begin() + i + n);
        }
        for (u8 q8 : raw) {
            a = (a + q8) % 65521;
            b = (b + a) % 65521;
        }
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
        LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev);
        freeImg(color);
        freeImg(depth);
        freeImg(final_);
        freeBuf(readback);
        freeBuf(verts);
        freeBuf(index);
        freeBuf(heights);
        for (int i = 0; i < FIF; i++) {
            freeBuf(ubo[i]);
            freeBuf(instb[i]);
            freeBuf(dyn[i]);
            vkDestroyCommandPool(dev, pool[i], 0);
            vkDestroyFence(dev, fence[i], 0);
            vkDestroySemaphore(dev, semAcq[i], 0);
        }
        freeImg(shadow);
        vkDestroySampler(dev, sampShadow, 0);
        VkPipeline p[] = { pSky, pStreet, pMesh, pFx, pPost, pUi, pGrass, pShadow };
        for (int i = 0; i < 8; i++) vkDestroyPipeline(dev, p[i], 0);
        vkDestroyPipelineLayout(dev, plScene, 0);
        vkDestroyPipelineLayout(dev, plPost, 0);
        vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroySampler(dev, samp, 0);
        vkDestroyDescriptorPool(dev, dpool, 0);
        vkDestroyDescriptorSetLayout(dev, dslScene, 0);
        vkDestroyDescriptorSetLayout(dev, dslPost, 0);
        vkDestroyQueryPool(dev, qp, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        if (sc) vkDestroySwapchainKHR(dev, sc, 0);
        vkDestroyDevice(dev, 0);
        if (surf) vkDestroySurfaceKHR(inst, surf, 0);
        if (dbg) {
            PFN_vkDestroyDebugUtilsMessengerEXT d =
                (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkDestroyDebugUtilsMessengerEXT");
            if (d) d(inst, dbg, 0);
        }
        vkDestroyInstance(inst, 0);
    }
};
