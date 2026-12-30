// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime. Runs the shaders the graph turned into, in a window or without one.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "gen.h"
#include <atomic>
#include <functional>
#include <memory>

static const u32 spv_ui_vert[] =
#include "spv/ui.vert.inc"
;
static const u32 spv_ui_frag[] =
#include "spv/ui.frag.inc"
;
static const u32 spv_full_vert[] =
#include "spv/full.vert.inc"
;
static const u32 spv_stage_frag[] =
#include "spv/stage.frag.inc"
;
static const u32 spv_prop_vert[] =
#include "spv/prop.vert.inc"
;
static const u32 spv_prop_frag[] =
#include "spv/prop.frag.inc"
;

struct UiV {
    float x, y, u, v, mode, r, g, b, a;
};
struct MeshV {
    vec3 p, n;
    float u, v;
};
struct FrameUbo { // the block "Frame" that every shader gets
    float res[2], time, frame;
    vec3 camPos;
    float aspect;
    vec3 camRight;
    float pxSize;
    vec3 camUp;
    float tanHalf;
    vec3 camFwd;
    float zA;
    vec3 sunDir;
    float zB;
};
static_assert(sizeof(FrameUbo) == 96, "Frame block");
static_assert(sizeof(PropV) == sizeof(MeshV), "both kinds of corner lie in one buffer");

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X)                                                                                                               \
    X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2)                               \
    X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr)  \
    X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR)                                                           \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X)                                                                                                                \
    X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateCommandPool) X(vkAllocateCommandBuffers)                                   \
    X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences)     \
    X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements)             \
    X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage)                  \
    X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler)           \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines)                      \
    X(vkDestroyPipeline) X(vkCreatePipelineCache) X(vkResetDescriptorPool)                                                       \
    X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets)               \
    X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdDraw)                                       \
    X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering)                                          \
    X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) \
    X(vkCmdCopyBufferToImage) X(vkQueueSubmit2) X(vkCmdClearColorImage)
#define VK_SWAP(X)                                                                                                               \
    X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR)
#define X(n) static PFN_##n n;
VK_GLOBAL(X)
VK_INST(X)
VK_DEV(X)
VK_SWAP(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e)                                                                                                                   \
    do {                                                                                                                         \
        VkResult r_ = (e);                                                                                                       \
        if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__);                                \
    } while (0)

static int g_vkErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT,
                                              const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT && g_vkErrors++ < 12) LOG("[validation] %s", d->pMessage);
    return VK_FALSE;
}
static float fromHalf(u16 h) {
    int e = h >> 10 & 31;
    float m = (h & 1023) / 1024.0f, v = e ? ldexpf(1 + m, e - 15) : ldexpf(m, -14);
    return h & 0x8000 ? -v : v;
}
struct Buf {
    VkBuffer b;
    VkDeviceMemory m;
    u8* p;
    VkDeviceSize size;
};
struct Img {
    VkImage i;
    VkDeviceMemory m;
    VkImageView v;
};
enum { PG_WAIT, PG_READY, PG_BAD };
struct Program { // a graph on the graphics card
    Shader sh;
    std::vector<VkPipeline> pipe;
    std::atomic<int> state{ PG_WAIT };
    double ms = 0;
};
typedef std::shared_ptr<Program> ProgramP;
struct Buffers { // the pictures between its steps, for one size
    struct One {
        Img img[2];
        int cur, ran, w, h; // cur: the newest. ran: how often it was drawn in this frame
    };
    std::vector<One> b;
    const Program* of = 0;
    int w = 0, h = 0, frame = 0;
};
struct View {
    Img scene, dist, depth, out;
    int w, h;
};
struct Camera {
    float yaw = .6f, pitch = .22f, far_ = 3.4f, fov = 38;
    vec3 at = { 0, 0, 0 };
};
enum { ST_NONE, ST_TABLE, ST_STREET, ST_VALLEY, ST_STUDIO, ST_PHOTO, ST_FLOOR };
struct Shot { // everything about one frame of one effect
    ProgramP p;
    const Graph* g;
    Camera cam;
    float time = 0, turn = 0, sunYaw = -2.2f, sunHigh = .75f;
    int stage = ST_STUDIO, tile = 512;
    std::string photo;
};
struct Picture {
    Img img;
    int w, h;
};

struct Renderer {
    static const int FIF = 2, RES = FIF + 1, ATLAS_W = 2048, ATLAS_H = 4096;
    static const VkDeviceSize DYN = 12 << 20, UB = 4 << 20;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, RF = VK_FORMAT_R32_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkImageUsageFlags ALL = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    static const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    VkInstance inst = 0;
    VkDebugUtilsMessengerEXT dbg = 0;
    VkPhysicalDevice pd = 0;
    VkDevice dev = 0;
    VkQueue q = 0;
    u32 qf = 0;
    VkSurfaceKHR surf = 0;
    VkPhysicalDeviceProperties props;
    VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0;
    std::vector<VkImage> scImg;
    std::vector<VkSemaphore> semDone;
    HWND hwnd = 0;
    bool dirty = false;
    int W = 0, H = 0; // the window
    VkCommandPool pool[RES];
    VkCommandBuffer cb[RES];
    VkFence fence[FIF];
    VkSemaphore semAcq[FIF];
    int fr = 0;
    u64 count = 0; // frames sent off
    Buf ubo[RES], dyn[RES], readback = {}, verts = {};
    VkDeviceSize uboAt[RES] = {};
    std::vector<VkDescriptorPool> dp[RES];
    size_t dpAt[RES] = {};
    Img final_ = {}, atlas = {}, font = {}, dummy = {};
    VkDescriptorSetLayout dslFx = 0, dslUi = 0;
    VkDescriptorPool uiPool = 0;
    VkDescriptorSet dsUi[RES];
    VkPipelineLayout plFx = 0, plUi = 0;
    VkSampler nearest = 0, linear = 0, repeat = 0;
    VkPipeline pUi = 0, pStage = 0, pProp = 0;
    VkPipelineCache cache = 0;
    struct MeshR {
        u32 first, count;
        vec3 lo, hi; // the box around it, for clicking
    } mesh[PS_SHAPES];
    std::map<std::string, Picture> pics;
    std::function<const Picture*(const std::string&)> picture; // finds or loads a picture file

    struct Dead { // thrown away once no frame uses it any more
        u64 at;
        std::vector<VkPipeline> p;
        std::vector<Img> i;
    };
    std::vector<Dead> dead;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++)
            if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type");
        return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host, bool cached = false) {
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
        VkMemoryPropertyFlags f = host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        if (cached) // read back by the processor: much faster from cached memory, if there is any
            for (u32 i = 0; i < mp.memoryTypeCount; i++)
                if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & (f | VK_MEMORY_PROPERTY_HOST_CACHED_BIT)) == (f | VK_MEMORY_PROPERTY_HOST_CACHED_BIT)) {
                    f |= VK_MEMORY_PROPERTY_HOST_CACHED_BIT;
                    break;
                }
        ai.memoryTypeIndex = memType(r.memoryTypeBits, f);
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
        b = Buf();
    }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        Img m = {};
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = f;
        ci.extent = { (u32)w, (u32)h, 1 };
        ci.mipLevels = ci.arrayLayers = 1;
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
        vi.subresourceRange = { asp, 0, 1, 0, 1 };
        VKC(vkCreateImageView(dev, &vi, 0, &m.v));
        return m;
    }
    void freeImg(Img& m) {
        if (m.i) {
            vkDestroyImageView(dev, m.v, 0);
            vkDestroyImage(dev, m.i, 0);
            vkFreeMemory(dev, m.m, 0);
        }
        m = Img();
    }
    void bury(Buffers& b) {
        Dead d;
        d.at = count;
        for (auto& o : b.b)
            for (Img& i : o.img)
                if (i.i) d.i.push_back(i);
        b = Buffers();
        if (!d.i.empty()) dead.push_back(d);
    }
    void bury(View& v) {
        Dead d;
        d.at = count;
        for (Img* i : { &v.scene, &v.dist, &v.depth, &v.out })
            if (i->i) d.i.push_back(*i);
        v = View();
        if (!d.i.empty()) dead.push_back(d);
    }
    void bury(ProgramP& p) {
        if (p && p.use_count() == 1 && p->state != PG_WAIT) {
            Dead d;
            d.at = count;
            d.p = p->pipe;
            if (!d.p.empty()) dead.push_back(d);
        }
        p.reset();
    }
    void sweep(bool all = false) {
        for (size_t i = 0; i < dead.size(); i++) {
            if (!all && dead[i].at + RES + 1 > count) continue;
            for (VkPipeline p : dead[i].p) vkDestroyPipeline(dev, p, 0);
            for (Img& m : dead[i].i) freeImg(m);
            dead.erase(dead.begin() + i--);
        }
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
        m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
        m.oldLayout = a;
        m.newLayout = b;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = i;
        m.subresourceRange = { asp, 0, 1, 0, 1 };
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.imageMemoryBarrierCount = 1;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    // Record and run something now, on the spare set of buffers.
    template <class F> void now(F f) {
        VKC(vkDeviceWaitIdle(dev));
        sweep(true);
        VKC(vkResetCommandPool(dev, pool[FIF], 0));
        fresh(FIF);
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(cb[FIF], &bi));
        f(cb[FIF]);
        VKC(vkEndCommandBuffer(cb[FIF]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = cb[FIF];
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.commandBufferInfoCount = 1;
        si.pCommandBufferInfos = &ci;
        VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE));
        VKC(vkDeviceWaitIdle(dev));
    }
    void fresh(int r) {
        uboAt[r] = 0;
        for (size_t i = 0; i < dp[r].size() && i <= dpAt[r]; i++) VKC(vkResetDescriptorPool(dev, dp[r][i], 0));
        dpAt[r] = 0;
    }
    static VkBufferImageCopy region(int w, int h) {
        VkBufferImageCopy r = {};
        r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        r.imageExtent = { (u32)w, (u32)h, 1 };
        return r;
    }
    void fillImg(Img& m, const void* data, size_t bytes, int w, int h) {
        Buf s = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, data, bytes);
        now([&](VkCommandBuffer c) {
            VkBufferImageCopy r = region(w, h);
            bar(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(c, s.b, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
            bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        freeBuf(s);
    }
    void addPicture(const std::string& name, int w, int h, const u8* rgba) {
        Picture p;
        p.w = w;
        p.h = h;
        p.img = makeImg(w, h, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        fillImg(p.img, rgba, (size_t)w * h * 4, w, h);
        pics[name] = p;
    }

    // kind: one of PS_, or -1 the interface, or -2 the stage, or -3 a prop. Safe to call from several threads.
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, int kind) {
        VkShaderModule m[2] = {};
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) {
            VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
            mi.codeSize = i ? fn : vn;
            mi.pCode = i ? fs : vs;
            VKC(vkCreateShaderModule(dev, &mi, 0, &m[i]));
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        const bool world = kind == PS_SKY || kind == PS_SURFACE || kind == PS_PARTICLES || kind == -2 || kind == -3, solid = kind == PS_SURFACE || kind == -3;
        VkVertexInputAttributeDescription at[3] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 8 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 20 } };
        VkVertexInputBindingDescription bd = { 0, sizeof(UiV), VK_VERTEX_INPUT_RATE_VERTEX };
        if (solid) {
            bd.stride = sizeof(MeshV);
            at[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 };
            at[1] = { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 };
            at[2] = { 2, 0, VK_FORMAT_R32G32_SFLOAT, 24 };
        }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (kind == -1 || solid) {
            vi.vertexBindingDescriptionCount = 1;
            vi.pVertexBindingDescriptions = &bd;
            vi.vertexAttributeDescriptionCount = 3;
            vi.pVertexAttributeDescriptions = at;
        }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
        vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
        rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
        ds.depthTestEnable = solid || kind == PS_PARTICLES || kind == -2;
        ds.depthWriteEnable = solid || kind == -2;
        ds.depthCompareOp = kind == -2 ? VK_COMPARE_OP_ALWAYS : VK_COMPARE_OP_GREATER_OR_EQUAL; // 1 is at the eye, 0 is infinitely far
        VkPipelineColorBlendAttachmentState ba[2] = {};
        ba[0].colorWriteMask = ba[1].colorWriteMask = 15;
        if (solid || kind == PS_PARTICLES || kind == PS_SCREEN || kind == -1) {
            ba[0].blendEnable = VK_TRUE;
            ba[0].srcColorBlendFactor = ba[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
            ba[0].dstColorBlendFactor = ba[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        }
        if (kind == PS_PARTICLES) ba[1].colorWriteMask = 0;
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
        bs.attachmentCount = world ? 2 : 1;
        bs.pAttachments = ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
        dn.dynamicStateCount = 2;
        dn.pDynamicStates = dy;
        VkFormat cf[2] = { kind == -1 ? CF : SF, RF };
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        ri.colorAttachmentCount = world ? 2 : 1;
        ri.pColorAttachmentFormats = cf;
        ri.depthAttachmentFormat = world ? DF : VK_FORMAT_UNDEFINED;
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
        ci.layout = kind == -1 ? plUi : plFx;
        VkPipeline p = 0;
        VkResult r = vkCreateGraphicsPipelines(dev, cache, 1, &ci, 0, &p);
        vkDestroyShaderModule(dev, m[0], 0);
        vkDestroyShaderModule(dev, m[1], 0);
        return r < 0 ? VK_NULL_HANDLE : p;
    }
    // From a graph to something that can be drawn. Runs on any thread.
    void build(Program& p, const Graph& g) {
        LARGE_INTEGER a, b, f;
        QueryPerformanceCounter(&a);
        generate(g, p.sh);
        if (!compileAll(p.sh, true)) {
            p.state = PG_BAD;
            return;
        }
        for (Pass& s : p.sh.pass) {
            VkPipeline k = makePipe(s.cv.data(), s.cv.size() * 4, s.cf.data(), s.cf.size() * 4, s.kind);
            if (!k) {
                p.sh.error = "The graphics driver could not take this shader (" + s.name + ")";
                p.sh.errorNode = s.node;
                p.state = PG_BAD;
                return;
            }
            p.pipe.push_back(k);
        }
        QueryPerformanceCounter(&b);
        QueryPerformanceFrequency(&f);
        p.ms = (b.QuadPart - a.QuadPart) * 1000.0 / f.QuadPart;
        p.state = PG_READY;
    }

    void init(HWND w, HINSTANCE hi, bool validate) { // w = 0: no window
        hwnd = w;
        HMODULE dll = LoadLibraryA("vulkan-1.dll");
        if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0;
        if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
        if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
        ai.pApplicationName = "ggshaders";
        ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME };
        const char* lay = "VK_LAYER_KHRONOS_validation";
        bool layer = false;
        if (validate) {
            u32 n = 0;
            vkEnumerateInstanceLayerProperties(&n, 0);
            std::vector<VkLayerProperties> l(n + 1);
            vkEnumerateInstanceLayerProperties(&n, l.data());
            for (u32 i = 0; i < n; i++) layer = layer || !strcmp(l[i].layerName, lay);
            LOG("validation layer: %s", layer ? "on" : "not installed");
        }
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
        ici.pApplicationInfo = &ai;
        ici.enabledExtensionCount = layer ? 3 : 2;
        ici.ppEnabledExtensionNames = ext;
        ici.enabledLayerCount = layer ? 1 : 0;
        ici.ppEnabledLayerNames = &lay;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n)                                                                                                                     \
    n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n);                                                                               \
    if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (layer) {
            auto f = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT");
            VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
            d.messageSeverity = 0x1100;
            d.messageType = 7;
            d.pfnUserCallback = vkDebug;
            if (f) f(inst, &d, 0, &dbg);
        }
        if (w) {
            VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
            si.hinstance = hi;
            si.hwnd = w;
            VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        }
        u32 n = 0;
        vkEnumeratePhysicalDevices(inst, &n, 0);
        std::vector<VkPhysicalDevice> pds(n + 1);
        vkEnumeratePhysicalDevices(inst, &n, pds.data());
        int best = -1;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p;
            vkGetPhysicalDeviceProperties(pds[i], &p);
            if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
            VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
            f2.pNext = &f13;
            vkGetPhysicalDeviceFeatures2(pds[i], &f2);
            if (!f13.dynamicRendering || !f13.synchronization2 || !f2.features.independentBlend) continue;
            u32 k = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0);
            std::vector<VkQueueFamilyProperties> fp(k + 1);
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) {
                VkBool32 ok = 1;
                if (w) vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok);
                if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1;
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
        LOG("gpu: %s", props.deviceName);
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1;
        VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
        qi.queueFamilyIndex = qf;
        qi.queueCount = 1;
        qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
        f13.dynamicRendering = f13.synchronization2 = f13.maintenance4 = f13.shaderDemoteToHelperInvocation = VK_TRUE; // 1.3 always has them
        VkPhysicalDeviceFeatures ef = {};
        ef.independentBlend = VK_TRUE;
        const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
        di.pNext = &f13;
        di.pEnabledFeatures = &ef;
        di.queueCreateInfoCount = 1;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = w ? 1 : 0;
        di.ppEnabledExtensionNames = &dx;
        VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n)                                                                                                                     \
    n = (PFN_##n)vkGetDeviceProcAddr(dev, #n);                                                                                   \
    if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
        if (w) {
            VK_SWAP(X)
        }
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        VkDescriptorPoolSize ups = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, RES * 3 };
        VkDescriptorPoolCreateInfo upi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        upi.maxSets = RES;
        upi.poolSizeCount = 1;
        upi.pPoolSizes = &ups;
        VKC(vkCreateDescriptorPool(dev, &upi, 0, &uiPool));
        VkDescriptorSetLayoutBinding b[2 + MAX_TEX];
        for (u32 i = 0; i < 2 + MAX_TEX; i++) b[i] = { i, i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, (VkShaderStageFlags)VF, 0 };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 2 + MAX_TEX;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslFx));
        for (u32 i = 0; i < 3; i++) b[i] = { i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, (VkShaderStageFlags)VF, 0 };
        dl.bindingCount = 3;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslUi));
        plFx = newLayout(dslFx, 64);
        plUi = newLayout(dslUi, 16);
        for (int i = 0; i < RES; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
            pi.queueFamilyIndex = qf;
            VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
            ca.commandPool = pool[i];
            ca.commandBufferCount = 1;
            VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            ubo[i] = makeBuf(UB, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            dyn[i] = makeBuf(DYN, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
            da.descriptorPool = uiPool;
            da.descriptorSetCount = 1;
            da.pSetLayouts = &dslUi;
            VKC(vkAllocateDescriptorSets(dev, &da, &dsUi[i]));
            if (i == FIF) break;
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
            fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            VKC(vkCreateFence(dev, &fi, 0, &fence[i]));
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        VKC(vkCreateSampler(dev, &sm, 0, &nearest));
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        VKC(vkCreateSampler(dev, &sm, 0, &linear));
        sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        VKC(vkCreateSampler(dev, &sm, 0, &repeat));
        VkPipelineCacheCreateInfo pc = { VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO };
        VKC(vkCreatePipelineCache(dev, &pc, 0, &cache));
        pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, -1);
        pStage = makePipe(spv_full_vert, sizeof spv_full_vert, spv_stage_frag, sizeof spv_stage_frag, -2);
        pProp = makePipe(spv_prop_vert, sizeof spv_prop_vert, spv_prop_frag, sizeof spv_prop_frag, -3);
        if (!pUi || !pStage || !pProp) fatal("The graphics driver refused the program's own shaders.\nUpdate the graphics driver.");
        u8 white[4] = { 128, 128, 128, 255 };
        dummy = makeImg(1, 1, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        fillImg(dummy, white, 4, 1, 1);
        atlas = makeImg(ATLAS_W, ATLAS_H, CF, ALL);
        now([&](VkCommandBuffer c) { wipe(c, atlas.i, .05f, .13f, .1f, 1, false); });
        meshes();
    }
    static void wipe(VkCommandBuffer c, VkImage i, float r, float g, float b, float a, bool known) {
        VkClearColorValue k = { { r, g, b, a } };
        VkImageSubresourceRange s = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        bar(c, i, known ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdClearColorImage(c, i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &k, 1, &s);
        bar(c, i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    VkPipelineLayout newLayout(VkDescriptorSetLayout l, u32 push) {
        VkPushConstantRange r = { (VkShaderStageFlags)VF, 0, push };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        li.setLayoutCount = 1;
        li.pSetLayouts = &l;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &r;
        VkPipelineLayout p;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &p));
        return p;
    }
    void meshes() { // ball, cube, donut, knot, pillar, tile: in the order of the choice in the Surface node
        std::vector<MeshV> v;
        auto grid = [&](int nu, int nv, std::function<vec3(float, float)> f) {
            auto at = [&](int i, int j) {
                float u = i / (float)nu, w = j / (float)nv, e = .002f;
                MeshV m;
                m.p = f(u, w);
                vec3 n = cross(f(u, w + e) - f(u, w - e), f(u + e, w) - f(u - e, w));
                m.n = len(n) > 1e-9f ? norm(n) : norm(m.p);
                m.u = u;
                m.v = 1 - w;
                return m;
            };
            for (int j = 0; j < nv; j++)
                for (int i = 0; i < nu; i++) {
                    MeshV a = at(i, j), b = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1);
                    for (const MeshV& k : { a, b, c, a, c, d }) v.push_back(k);
                }
        };
        auto done = [&](int k, u32 first) {
            vec3 lo = V(1e9f, 1e9f, 1e9f), hi = lo * -1.0f;
            for (size_t i = first; i < v.size(); i++) {
                const vec3 p = v[i].p;
                lo = V(tmin(lo.x, p.x), tmin(lo.y, p.y), tmin(lo.z, p.z));
                hi = V(tmax(hi.x, p.x), tmax(hi.y, p.y), tmax(hi.z, p.z));
            }
            mesh[k] = { first, (u32)v.size() - first, lo, hi };
            if (k > 5) return; // these see to their normals themselves
            float out = 0; // normals have to point outward, however the surface was wound
            for (size_t i = first; i + 2 < v.size(); i += 3) out += (k == 5 ? v[i].n.y : dot(v[i].n, v[i].p)) * len(cross(v[i + 1].p - v[i].p, v[i + 2].p - v[i].p));
            if (out < 0)
                for (size_t i = first; i < v.size(); i++) v[i].n = v[i].n * -1.0f;
        };
        const float T = 2 * PI;
        u32 a = 0;
        grid(160, 100, [&](float u, float w) { return V(-cosf(u * T) * sinf(w * PI), -cosf(w * PI), sinf(u * T) * sinf(w * PI)); });
        done(0, a);
        a = (u32)v.size();
        for (int s = 0; s < 6; s++)
            grid(48, 48, [&](float u, float w) {
                float x = (u * 2 - 1) * .8f, y = (w * 2 - 1) * .8f, z = .8f;
                return s == 0 ? V(x, y, z) : s == 1 ? V(-x, y, -z) : s == 2 ? V(z, y, -x) : s == 3 ? V(-z, y, x) : s == 4 ? V(x, z, -y) : V(x, -z, y);
            });
        done(1, a);
        a = (u32)v.size();
        grid(180, 80, [&](float u, float w) { return V(-cosf(u * T) * (.72f - .32f * cosf(w * T)), -.32f * sinf(w * T), sinf(u * T) * (.72f - .32f * cosf(w * T))); });
        done(2, a);
        a = (u32)v.size();
        auto kn = [&](float u) {
            float t = u * T, r = .55f + .22f * cosf(3 * t);
            return V(r * cosf(2 * t), r * sinf(2 * t), .34f * sinf(3 * t));
        };
        grid(360, 36, [&](float u, float w) {
            vec3 p = kn(u), t = norm(kn(u + .001f) - kn(u - .001f)), n = norm(cross(t, V(0, 0, 1))), b = cross(t, n);
            return p + n * (.17f * cosf(w * T)) - b * (.17f * sinf(w * T));
        });
        done(3, a);
        a = (u32)v.size();
        grid(120, 60, [&](float u, float w) { return V(-cosf(u * T) * .55f, (w * 2 - 1) * .95f, sinf(u * T) * .55f); });
        grid(120, 24, [&](float u, float w) { return V(-cosf(u * T) * .55f * (1 - w), .95f, sinf(u * T) * .55f * (1 - w)); });
        grid(120, 24, [&](float u, float w) { return V(-cosf(u * T) * .55f * w, -.95f, sinf(u * T) * .55f * w); });
        done(4, a);
        a = (u32)v.size();
        grid(160, 160, [&](float u, float w) { return V((u * 2 - 1) * 1.1f, 0, (1 - w * 2) * 1.1f); });
        done(5, a);
        for (int k = 6; k < PS_SHAPES; k++) {
            std::vector<PropV> more;
            propShape(k, more);
            a = (u32)v.size();
            v.resize(a + more.size());
            memcpy((void*)&v[a], more.data(), more.size() * sizeof(MeshV));
            done(k, a);
        }
        Buf s = makeBuf(v.size() * sizeof(MeshV), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, v.data(), v.size() * sizeof(MeshV));
        verts = makeBuf(s.size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, false);
        now([&](VkCommandBuffer c) {
            VkBufferCopy r = { 0, 0, s.size };
            vkCmdCopyBuffer(c, s.b, verts.b, 1, &r);
        });
        freeBuf(s);
    }
    void setFont(int w, int h, const u8* px) {
        VKC(vkDeviceWaitIdle(dev));
        freeImg(font);
        font = makeImg(w, h, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        fillImg(font, px, (size_t)w * h, w, h);
    }
    void writeTex(VkDescriptorSet s, int binding, VkImageView v, VkSampler smp) {
        VkDescriptorImageInfo ii = { smp, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = s;
        w.dstBinding = binding;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &ii;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
    }
    void sizeWindow(int w, int h) {
        if (final_.i && W == w && H == h) return;
        VKC(vkDeviceWaitIdle(dev));
        W = w;
        H = h;
        freeImg(final_);
        freeBuf(readback);
        final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true);
    }
    void sizeView(View& v, int w, int h) {
        if (v.scene.i && v.w == w && v.h == h) return;
        bury(v);
        v.w = w;
        v.h = h;
        v.scene = makeImg(w, h, SF, ALL);
        v.out = makeImg(w, h, SF, ALL);
        v.dist = makeImg(w, h, RF, ALL);
        v.depth = makeImg(w, h, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    }
    bool makeSwap() { // false while minimized
        VKC(vkDeviceWaitIdle(dev));
        VkSurfaceCapabilitiesKHR c;
        VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c));
        VkExtent2D e = c.currentExtent;
        if (e.width == 0xffffffff) {
            RECT r;
            GetClientRect(hwnd, &r);
            e.width = r.right;
            e.height = r.bottom;
        }
        dirty = true;
        if (!e.width || !e.height) return false;
        u32 n = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0);
        std::vector<VkSurfaceFormatKHR> f(n + 1);
        vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data());
        VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++)
            if (f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) {
                sf = f[i];
                break;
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
        ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        ci.clipped = VK_TRUE;
        ci.oldSwapchain = sc;
        VkSwapchainKHR ns;
        VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns));
        if (sc) vkDestroySwapchainKHR(dev, sc, 0);
        sc = ns;
        for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0);
        scImg.resize(n);
        vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        semDone.resize(n);
        for (u32 i = 0; i < n; i++) {
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i]));
        }
        sizeWindow(e.width, e.height);
        dirty = false;
        return true;
    }

    // ---- drawing an effect
    static void begin(VkCommandBuffer c, std::initializer_list<VkImageView> col, VkImageView dep, int w, int h, bool keep) {
        VkRenderingAttachmentInfo ca[2] = {}, da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
        int n = 0;
        for (VkImageView v : col) {
            ca[n].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            ca[n].imageView = v;
            ca[n].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca[n].loadOp = keep && !n ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
            ca[n].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            if (n) ca[n].clearValue.color = { { 10000, 0, 0, 0 } };
            n++;
        }
        da.imageView = dep;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent = { (u32)w, (u32)h };
        ri.layerCount = 1;
        ri.colorAttachmentCount = n;
        ri.pColorAttachments = ca;
        if (dep) ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 };
        VkRect2D sr = { { 0, 0 }, { (u32)w, (u32)h } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
    }
    VkDescriptorBufferInfo put(int res, const void* d, size_t n) {
        VkDeviceSize at = uboAt[res];
        if (at + n > UB) at = 0; // far more than any frame needs; better a wrong color than a crash
        memcpy(ubo[res].p + at, d, n);
        uboAt[res] = (at + n + 255) / 256 * 256;
        return { ubo[res].b, at, n };
    }
    struct TexBind {
        VkImageView v;
        VkSampler s;
    };
    void bind(VkCommandBuffer c, int res, const VkDescriptorBufferInfo& f, const VkDescriptorBufferInfo& k, const std::vector<TexBind>& t) {
        VkDescriptorSet s = 0;
        for (;;) {
            if (dpAt[res] >= dp[res].size()) {
                VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 * 256 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, MAX_TEX * 256 } };
                VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
                pi.maxSets = 256;
                pi.poolSizeCount = 2;
                pi.pPoolSizes = ps;
                VkDescriptorPool np;
                VKC(vkCreateDescriptorPool(dev, &pi, 0, &np));
                dp[res].push_back(np);
            }
            VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
            da.descriptorPool = dp[res][dpAt[res]];
            da.descriptorSetCount = 1;
            da.pSetLayouts = &dslFx;
            if (vkAllocateDescriptorSets(dev, &da, &s) == VK_SUCCESS) break;
            dpAt[res]++;
        }
        VkDescriptorImageInfo ii[MAX_TEX];
        for (size_t i = 0; i < MAX_TEX; i++) ii[i] = { i < t.size() ? t[i].s : linear, i < t.size() && t[i].v ? t[i].v : dummy.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w[3] = {};
        for (int i = 0; i < 3; i++) {
            w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            w[i].dstSet = s;
            w[i].dstBinding = i;
            w[i].descriptorCount = i < 2 ? 1 : (u32)MAX_TEX;
            w[i].descriptorType = i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        }
        w[0].pBufferInfo = &f;
        w[1].pBufferInfo = &k;
        w[2].pImageInfo = ii; // runs on over the bindings that follow
        w[2].dstBinding = 2;
        vkUpdateDescriptorSets(dev, 3, w, 0, 0);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plFx, 0, 1, &s, 0, 0);
    }
    static FrameUbo frameOf(const Shot& s, int w, int h, int frame) {
        FrameUbo u;
        memset(&u, 0, sizeof u);
        const Camera& c = s.cam;
        vec3 f = V(-sinf(c.yaw) * cosf(c.pitch), -sinf(c.pitch), -cosf(c.yaw) * cosf(c.pitch)), r = norm(cross(f, V(0, 1, 0)));
        u.res[0] = (float)w;
        u.res[1] = (float)h;
        u.time = s.time;
        u.frame = (float)frame;
        u.camPos = c.at - f * c.far_;
        u.aspect = w / (float)h;
        u.camRight = r;
        u.camUp = cross(r, f);
        u.camFwd = f;
        u.pxSize = 1.0f / h;
        u.tanHalf = tanf(c.fov * PI / 360);
        u.zA = 0;
        u.zB = .02f;
        u.sunDir = V(cosf(s.sunHigh) * sinf(s.sunYaw), sinf(s.sunHigh), cosf(s.sunHigh) * cosf(s.sunYaw));
        return u;
    }
    void sizeBuffers(VkCommandBuffer c, Buffers& b, const Program& p, int w, int h, int tile) {
        if (b.of == &p && b.w == w && b.h == h) return;
        bury(b);
        b.of = &p;
        b.w = w;
        b.h = h;
        for (const Pass& s : p.sh.pass) {
            Buffers::One o = {};
            if (s.kind == PS_BUFFER) {
                o.w = s.tile ? tile : w;
                o.h = s.tile ? tile : h;
                for (int i = 0; i < (s.twice ? 2 : 1); i++) {
                    o.img[i] = makeImg(o.w, o.h, SF, ALL);
                    wipe(c, o.img[i].i, 0, 0, 0, 0, false);
                }
            }
            b.b.push_back(o);
        }
    }
    void restart(VkCommandBuffer c, Buffers& b) {
        for (auto& o : b.b)
            for (Img& i : o.img)
                if (i.i) wipe(c, i.i, 0, 0, 0, 0, true);
        b.frame = 0;
    }
    // One frame into v.out (which can be sampled afterward). Alpha says how much of the picture is covered.
    void effect(VkCommandBuffer c, int res, const Shot& s, Buffers& b, View& v) {
        const Program& p = *s.p;
        const Shader& sh = p.sh;
        sizeBuffers(c, b, p, v.w, v.h, s.tile);
        b.frame++;
        FrameUbo fu = frameOf(s, v.w, v.h, b.frame), ft = frameOf(s, s.tile, s.tile, b.frame);
        std::vector<u8> kv(sh.size, 0);
        sh.fill(*s.g, kv.data());
        VkDescriptorBufferInfo uf = put(res, &fu, sizeof fu), ut = put(res, &ft, sizeof ft), uk = put(res, kv.data(), kv.size());
        for (auto& o : b.b) o.ran = 0;
        auto use = [&](int i, bool tileFrame) {
            std::vector<TexBind> t;
            const Pass& ps = sh.pass[i];
            for (const TexRef& r : ps.tex) {
                TexBind k = { 0, ps.tile ? repeat : linear };
                if (r.kind == TX_SCENE) k.v = v.scene.v;
                if (r.kind == TX_DIST) k = { v.dist.v, nearest };
                if (r.kind == TX_IMAGE && picture)
                    if (const Picture* pc = picture(r.file)) k.v = pc->img.v;
                if (r.kind == TX_NOW || r.kind == TX_LAST) {
                    Buffers::One& o = b.b[r.pass];
                    int at = o.cur;
                    if (r.kind == TX_LAST && r.pass != i && o.ran && o.img[1].i) at = 1 - at;
                    k.v = o.img[at].v;
                }
                t.push_back(k);
            }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p.pipe[i]);
            bind(c, res, tileFrame ? ut : uf, uk, t);
        };
        auto buffers = [&](bool tile) {
            for (int i : sh.order) {
                if (sh.pass[i].tile != tile) continue;
                Buffers::One& o = b.b[i];
                for (int k = 0; k < sh.pass[i].steps; k++) {
                    int to = o.img[1].i ? 1 - o.cur : 0;
                    bar(c, o.img[to].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                    begin(c, { o.img[to].v }, 0, o.w, o.h, false);
                    use(i, tile);
                    vkCmdDraw(c, 3, 1, 0, 0);
                    vkCmdEndRendering(c);
                    bar(c, o.img[to].i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
                    o.cur = to;
                    o.ran++;
                }
            }
        };
        buffers(true);
        bar(c, v.scene.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        bar(c, v.dist.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        bar(c, v.depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
        int sky = sh.find(PS_SKY), mesh_ = sh.find(PS_SURFACE), scr = sh.find(PS_SCREEN);
        const bool props_ = s.g->anyProp(), behind = props_ && scr >= 0 && !sh.scene && sky < 0 && mesh_ < 0; // a Screen effect that does not look at the picture hangs behind the props
        if (behind) {
            buffers(false);
            begin(c, { v.scene.v }, 0, v.w, v.h, false);
            use(scr, false);
            vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
            bar(c, v.scene.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        }
        begin(c, { v.scene.v, v.dist.v }, v.depth.v, v.w, v.h, behind);
        if (behind && s.stage != ST_FLOOR) {
        } else if (sky >= 0) {
            use(sky, false);
            vkCmdDraw(c, 3, 1, 0, 0);
        } else if (s.stage) {
            float kd[4 + 32 * 4] = { (float)s.stage, 1, behind ? 1.0f : 0.0f, 0 };
            int blobs = 0;
            for (const Prop& q : s.g->props) {
                if (q.mat() == 15 || q.mat() == 21) continue; // light throws no shadow
                const MeshR& b2 = mesh[q.shape()];
                for (int i = 0; i < q.copies() && blobs < 32; i++) {
                    float m[16];
                    propModel(q, i, s.time, m);
                    const vec3 mid = (b2.lo + b2.hi) * .5f, half = (b2.hi - b2.lo) * .5f;
                    float* to = kd + 4 + 4 * blobs++;
                    for (int k = 0; k < 3; k++) to[k] = m[k] * mid.x + m[4 + k] * mid.y + m[8 + k] * mid.z + m[12 + k];
                    const float ex = fabsf(m[0]) * half.x + fabsf(m[4]) * half.y + fabsf(m[8]) * half.z, ez = fabsf(m[2]) * half.x + fabsf(m[6]) * half.y + fabsf(m[10]) * half.z, ey = fabsf(m[1]) * half.x + fabsf(m[5]) * half.y + fabsf(m[9]) * half.z;
                    to[3] = tmax(.05f, (ex + ez) * .5f);
                    to[1] = tmax(-1.0f, to[1] - ey); // its underside
                }
            }
            kd[3] = props_ ? tmax(1.0f, (float)blobs) : 0;
            std::vector<TexBind> t;
            if (s.stage == ST_PHOTO) {
                const Picture* pc = picture ? picture(s.photo) : 0;
                if (pc) {
                    t.push_back({ pc->img.v, linear });
                    kd[1] = pc->w / (float)pc->h;
                } else
                    kd[0] = ST_TABLE;
            }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pStage);
            bind(c, res, uf, put(res, kd, sizeof kd), t);
            vkCmdDraw(c, 3, 1, 0, 0);
        }
        float cs = cosf(s.turn), sn = sinf(s.turn);
        float model[16] = { cs, 0, -sn, 0, 0, 1, 0, 0, sn, 0, cs, 0, 0, 0, 0, 1 }, still[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
        auto knob = [&](int node, const char* id) {
            const Node* n = s.g->find(node);
            if (n && n->def)
                for (size_t i = 0; i < n->def->kn.size(); i++)
                    if (n->def->kn[i].id == id) return n->kn[i][0];
            return 0.0f;
        };
        bool worn = false; // a prop wears the Surface effect: then the ball it is shown on otherwise goes away
        for (const Prop& q : s.g->props) worn = worn || (q.mat() == PM_SURFACE && q.copies());
        if (mesh_ >= 0 && !worn) {
            use(mesh_, false);
            vkCmdPushConstants(c, plFx, VF, 0, 64, knob(sh.pass[mesh_].node, "spin") > .5f ? model : still);
            const MeshR& m = mesh[(int)clampf(knob(sh.pass[mesh_].node, "shape") + .5f, 0, 5)];
            VkDeviceSize zero = 0;
            vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
            vkCmdDraw(c, m.count, 1, m.first, 0);
        }
        for (int pass = 0; pass < 2 && props_; pass++) // what can be seen through comes last
            for (const Prop& q : s.g->props) {
                const int mt = q.mat();
                if ((mt == 11 || mt == 14 || mt == 15 || mt == 20 || mt == 21) != (pass == 1) || !q.copies()) continue;
                VkDeviceSize zero = 0;
                vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
                if (mt == PM_SURFACE && mesh_ >= 0) use(mesh_, false);
                else {
                    const float* w = q.v;
                    const float k[16] = { w[PV_R], w[PV_G], w[PV_B], w[PV_ROUGH], w[PV_R2], w[PV_G2], w[PV_B2], w[PV_METAL], w[PV_GLOW], w[PV_SCALE], (float)(mt == PM_SURFACE ? 0 : mt), 0, (float)s.stage, 0, 0, 0 };
                    vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pProp);
                    bind(c, res, uf, put(res, k, sizeof k), {});
                }
                const MeshR& m = mesh[q.shape()];
                for (int i = 0; i < q.copies(); i++) {
                    float at[16];
                    propModel(q, i, s.time, at);
                    vkCmdPushConstants(c, plFx, VF, 0, 64, at);
                    vkCmdDraw(c, m.count, 1, m.first, 0);
                }
            }
        for (int i = sh.find(PS_PARTICLES); i >= 0; i = sh.find(PS_PARTICLES, i + 1)) {
            use(i, false);
            vkCmdPushConstants(c, plFx, VF, 0, 64, still);
            vkCmdDraw(c, 6, (u32)clampf(knob(sh.pass[i].node, "count"), 1, 20000), 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, v.dist.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        bar(c, v.scene.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        bar(c, v.out.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy cp = {};
        cp.srcSubresource = cp.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        cp.extent = { (u32)v.w, (u32)v.h, 1 };
        vkCmdCopyImage(c, v.scene.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
        bar(c, v.scene.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        if (!behind) buffers(false);
        if (scr >= 0 && !behind) {
            bar(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            begin(c, { v.out.v }, 0, v.w, v.h, true);
            use(scr, false);
            vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
            bar(c, v.out.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        } else
            bar(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    void toAtlas(VkCommandBuffer c, View& v, int x, int y, int w, int h) {
        bar(c, v.out.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        bar(c, atlas.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit b = {};
        b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        b.srcOffsets[1] = { v.w, v.h, 1 };
        b.dstOffsets[0] = { x, y, 0 };
        b.dstOffsets[1] = { x + w, y + h, 1 };
        vkCmdBlitImage(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
        bar(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        bar(c, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    // The finished frame as floats, r g b a. warm: how many frames to run first, for what builds up over time
    void take(Shot s, Buffers& b, View& v, int warm, float dt, std::vector<float>& px) {
        Buf rb = makeBuf((VkDeviceSize)v.w * v.h * 8, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true);
        float end = s.time;
        for (int i = warm; i > 0; i--) {
            s.time = end - i * dt;
            now([&](VkCommandBuffer c) { effect(c, FIF, s, b, v); });
        }
        s.time = end;
        now([&](VkCommandBuffer c) {
            effect(c, FIF, s, b, v);
            bar(c, v.out.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy r = region(v.w, v.h);
            vkCmdCopyImageToBuffer(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, rb.b, 1, &r);
            bar(c, v.out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        px.resize((size_t)v.w * v.h * 4);
        const u16* h = (const u16*)rb.p;
        for (size_t i = 0; i < px.size(); i++) px[i] = fromHalf(h[i]);
        freeBuf(rb);
    }

    // ---- the window
    void record(VkCommandBuffer c, int res, const std::vector<UiV>& ui, VkImageView view) {
        writeTex(dsUi[res], 0, font.v, nearest);
        writeTex(dsUi[res], 1, atlas.v, linear);
        writeTex(dsUi[res], 2, view ? view : dummy.v, linear);
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        begin(c, { final_.v }, 0, W, H, false);
        size_t n = tmin(ui.size(), (size_t)(DYN / sizeof(UiV) / 3 * 3));
        if (n) {
            memcpy(dyn[res].p, ui.data(), n * sizeof(UiV));
            float r[4] = { (float)W, (float)H, 0, 0 };
            VkDeviceSize zero = 0;
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsUi[res], 0, 0);
            vkCmdPushConstants(c, plUi, VF, 0, 16, r);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[res].b, &zero);
            vkCmdDraw(c, (u32)n, 1, 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, final_.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    }
    template <class F> void draw(const std::vector<UiV>& ui, F pre) { // pre(commands, which set) draws the effects and returns the big picture
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        u32 im = 0;
        VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {
            dirty = true;
            return;
        }
        if (r != VK_SUBOPTIMAL_KHR) VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0));
        fresh(fr);
        VkCommandBuffer c = cb[fr];
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(c, &bi));
        VkImageView view = pre(c, fr);
        record(c, fr, ui, view);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit b = {};
        b.srcSubresource = b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        b.srcOffsets[1] = b.dstOffsets[1] = { W, H, 1 };
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws;
        ws.semaphore = semAcq[fr];
        ws.stageMask = ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        ss.semaphore = semDone[im];
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
        ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
        si.waitSemaphoreInfoCount = si.signalSemaphoreInfoCount = si.commandBufferInfoCount = 1;
        si.pWaitSemaphoreInfos = &ws;
        si.pCommandBufferInfos = &ci;
        si.pSignalSemaphoreInfos = &ss;
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores = &semDone[im];
        pi.swapchainCount = 1;
        pi.pSwapchains = &sc;
        pi.pImageIndices = &im;
        r = vkQueuePresentKHR(q, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true;
        else VKC(r);
        fr = (fr + 1) % FIF;
        count++;
        sweep();
    }
    // The whole window as bytes (rgba), without showing it.
    template <class F> const u8* grab(const std::vector<UiV>& ui, F pre) {
        now([&](VkCommandBuffer c) {
            VkImageView view = pre(c, (int)FIF);
            record(c, FIF, ui, view);
            VkBufferImageCopy r = region(W, H);
            vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &r);
        });
        count++;
        sweep();
        return readback.p;
    }
};
