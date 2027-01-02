// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
// One frame: two shadow maps (near and wide), the land in chunks, every model as instances, sky, sparks, then tone, smoothing and the interface.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "models.h"
#include "skins.h"
#include <algorithm>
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
SPVFILE(crowd_vert)
#include "spv/crowd.vert.inc"
    ;
SPVFILE(crowdshadow_vert)
#include "spv/crowdshadow.vert.inc"
    ;
SPVFILE(cull_comp)
#include "spv/cull.comp.inc"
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
    u32 tint, misc, spare[2]; // misc: flash, and cloaked in the upper half; spare[0]: a soldier's first bone in View::bones, plus one
};
struct Man { // one of the crowd, as the card gets it once a tick
    float a[4], b[4]; // place and turn at the last tick and at this one
    u32 pose, tint, misc, spare;
};
static inline u32 packTint(vec3 c) {
    auto q = [](float x) { return (u32)(clampf(x, 0, 1) * 255 + .5f); };
    return q(c.x) | q(c.y) << 8 | q(c.z) << 16 | 0xff000000u;
}
static inline u32 packMisc(float flash, float cloak) { return (u32)(clampf(flash, 0, 1) * 65535) | (cloak > .5f ? 0xffff0000u : 0); }
struct TV { // a corner of the land
    float p[3];
    int8_t n[4]; // w: how much this is a road
    u8 c[4];     // its color; a: how much grows here
};
struct Chunk { // a square of the land, 33 by 33 corners and a skirt, drawn only when it can be seen, and coarser the further away it is
    u32 first; // its first corner
    vec3 c;
    float r, cell;
};
struct Land {
    static const int N = 32, CORNERS = (N + 1) * (N + 1) + 4 * (N + 1), FINE = 5;
    std::vector<TV> v;
    std::vector<Chunk> chunk;
    static u32 pattern(std::vector<u32>* ix, u32* first, u32* count) { // the same corners in steps of 1, 2, 4, 8 and 16; every square is cut the way World::heightAt cuts it
        for (int l = 0; l < FINE; l++) {
            const int s = 1 << l;
            first[l] = (u32)ix->size();
            auto at = [](int i, int j) { return (u32)(j * (N + 1) + i); };
            for (int j = 0; j < N; j += s)
                for (int i = 0; i < N; i += s)
                    for (u32 k : { at(i, j), at(i + s, j), at(i + s, j + s), at(i, j), at(i + s, j + s), at(i, j + s) }) ix->push_back(k);
            const u32 low = (N + 1) * (N + 1);
            for (int e = 0; e < 4; e++)
                for (int i = 0; i < N; i += s) {
                    const u32 a = e == 0 ? at(i, 0) : e == 1 ? at(i, N) : e == 2 ? at(0, i) : at(N, i), b = e == 0 ? at(i + s, 0) : e == 1 ? at(i + s, N) : e == 2 ? at(0, i + s) : at(N, i + s);
                    const u32 c = low + e * (N + 1) + i, d = c + s;
                    for (u32 k : { a, b, d, a, d, c }) ix->push_back(k);
                }
            count[l] = (u32)ix->size() - first[l];
        }
        return (u32)ix->size();
    }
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
    float hurt;
    // whole, coarse and very coarse models; hands: always in front of the world. The crowd is not in here: the card sorts it out by itself
    static const int LODS = 3;
    std::vector<Inst> lod[LODS][M_COUNT], hands[M_COUNT], bones;
    std::vector<FxV> fx;
    static const int LAMPS = 32; // as many as the shaders look at, NL in common.glsl
    std::vector<Light> lights;
    struct { vec3 p, d, col; float reach = 0, edge = .9f, core = .98f; } torch; // your flashlight; reach 0: off
    void choose(size_t most) { // of all the lamps the ones that matter most in this picture
        lights.erase(std::remove_if(lights.begin(), lights.end(), [&](const Light& q) { return !sees(q.p, q.radius); }), lights.end());
        if (lights.size() <= most) return;
        auto worth = [&](const Light& q) { return tmax(q.col.x, tmax(q.col.y, q.col.z)) * q.radius / (len(q.p - cam) + 8); };
        std::partial_sort(lights.begin(), lights.begin() + most, lights.end(), [&](const Light& a, const Light& b) { return worth(a) > worth(b); });
        lights.resize(most);
    }
    void clear() {
        torch.reach = 0;
        for (int m = 0; m < M_COUNT; m++) lod[0][m].clear(), lod[1][m].clear(), lod[2][m].clear(), hands[m].clear();
        fx.clear(), lights.clear(), bones.clear();
        hurt = 0;
    }
    bool sees(vec3 p, float rad) const { // is a ball inside the picture?
        vec3 d = p - cam;
        float z = dot(d, f);
        if (z < -rad || z > zf + rad) return false;
        return fabsf(dot(d, r)) < z * tx + rad * sqrtf(1 + tx * tx) && fabsf(dot(d, u)) < z * ty + rad * sqrtf(1 + ty * ty);
    }
};
struct FrameDesc {
    float time, blur, fade;
    int shape; // 0 the basin, 3 a studio for looking at models
    View view;
    vec3 sun, sunCol;
    float pal[10][4], wx[4][4], disc = 1, moon = 0; // the sky and the weather, see day.h
    std::vector<UiV> ui;
    const u32* map; // a new picture for the map
    const std::vector<Man>* men; // the crowd; sent again when menKey changes
    u64 menKey;
    float mixed, close; // how far between its two ticks we are; nearer than `close` the crowd is posed bone by bone and not the card's business
    void clear() {
        view.clear();
        ui.clear();
        blur = fade = 0, shape = 0, map = 0, men = 0, menKey = 0, mixed = 1, close = 48;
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
                            X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) X(vkCmdCopyBufferToImage) \
                                X(vkCreateComputePipelines) X(vkCmdDispatch) X(vkCmdDrawIndexedIndirect) X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults)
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
    static const int FIF = 2, MAPW = 512, MAPH = 512;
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
    static const int NLIGHT = View::LAMPS, MIPS = 6, SHADOW = 2048;
    struct ViewUbo {
        float vp[16], sh[2][16], cam[4], right[4], up[4], fwd[4], sun[4], sunCol[4], lp[NLIGHT][4], lc[NLIGHT][4], pal[10][4], wx[4][4], tp[4], td[4], tc[4];
    };
    std::vector<Chunk> chunk;
    u32 landFirst[Land::FINE], landCount[Land::FINE];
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
    // the crowd: MENS copies of what the war sends, then what the card makes of it every frame
    static const u32 KINDS = CREWS * POSES, DRAWS = KINDS * CROWD_LODS * 2, MENS = FIF + 1; // as in crowd.glsl; the second half of the draws is for the wide shadow map
    static constexpr float CLOSE = 48; // nearer than this they move bone by bone
    u32 menCap = 0, slot = 0; // fighters there is room for, and how many of them one draw can show; both grow with the war
    Buf menb, shown, ids, args, args0;
    u64 menHave = 0;
    u32 menAt = 0, menCount = 0;
    VkPipeline pCull, pCrowd, pCrowdShadow;
    MeshRange crowd[CROWD_LODS][KINDS];
    Buf ubo[FIF], instb[FIF], dyn[FIF], mapb[FIF], verts, vindex, index, land, readback;
    Img color, depth, ldr, final_, shadow, grain, font, icons, maps[2], skins, paints, forms;
    int W, H;
    VkDescriptorSetLayout dslScene, dslTex;
    VkDescriptorPool dpool;
    VkDescriptorSet dsScene[FIF], dsPost, dsUi;
    VkPipelineLayout plScene, plPost, plUi;
    VkSampler samp, sampShadow, sampSky, sampSkin;
    VkPipeline pSky, pLand, pMesh, pGhost, pFx, pPost, pSmooth, pUi, pShadow, pLandShadow;
    MeshRange range[View::LODS][M_COUNT]; // counted in corners of the index
    u32 nIndex, nLand;
    VkDeviceSize uboStride;
    char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize INST_BYTES = 220000 * sizeof(Inst), DYN_BYTES = 24 * 1024 * 1024;

    // how long the card works on each part of a frame, for the speed test only
    enum { Q_SHADOW, Q_MODELS, Q_LAND, Q_SKY, Q_FX, Q_MIPS, Q_POST, Q_SMOOTH, Q_UI, Q_PARTS };
    bool timing = false, loose = false; // loose: pictures without a window are not waited for one by one
    VkQueryPool qp[2] = {};
    bool asked[2] = {};
    double spent[Q_PARTS] = {}, whole = 0, hand[3] = {}; // hand: the processor waiting for the card, writing the frame down, handing it over
    int counted = 0;
    std::vector<double> each, part[Q_PARTS];
    void openTiming() {
        timing = loose = true;
        VkQueryPoolCreateInfo ci = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
        ci.queryType = VK_QUERY_TYPE_TIMESTAMP, ci.queryCount = Q_PARTS + 1;
        for (auto& p : qp) VKC(vkCreateQueryPool(dev, &ci, 0, &p));
    }
    void readTiming() { // the fence of this frame has been waited for
        if (!timing || !asked[fr]) return;
        u64 t[Q_PARTS + 1];
        if (vkGetQueryPoolResults(dev, qp[fr], 0, Q_PARTS + 1, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) return;
        const double k = props.limits.timestampPeriod * 1e-6;
        for (int i = 0; i < Q_PARTS; i++) spent[i] += (t[i + 1] - t[i]) * k, part[i].push_back((t[i + 1] - t[i]) * k);
        whole += (t[Q_PARTS] - t[0]) * k, counted++, each.push_back((t[Q_PARTS] - t[0]) * k);
    }
    void stamp(VkCommandBuffer c, int i) {
        if (!timing) return;
        if (!i) vkCmdResetQueryPool(c, qp[fr], 0, Q_PARTS + 1), asked[fr] = true;
        vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp[fr], i);
    }

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++)
            if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type");
        return 0;
    }
    // direct: written by the processor every frame, but kept in the card's own memory where the PC allows it. Never read from it
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host, bool direct = false) {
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
        const VkMemoryPropertyFlags best = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        const u32 plain = ai.memoryTypeIndex;
        for (u32 i = 0; i < mp.memoryTypeCount && direct; i++)
            if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & best) == best) { ai.memoryTypeIndex = i; break; }
        if (ai.memoryTypeIndex == plain || vkAllocateMemory(dev, &ai, 0, &b.m) < 0) ai.memoryTypeIndex = plain, direct = false;
        if (!direct) VKC(vkAllocateMemory(dev, &ai, 0, &b.m));
        VKC(vkBindBufferMemory(dev, b.b, b.m, 0));
        if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p));
        return b;
    }
    void freeBuf(Buf& b) {
        if (b.b) vkDestroyBuffer(dev, b.b, 0), vkFreeMemory(dev, b.m, 0);
        memset(&b, 0, sizeof b);
    }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int mips = 1, int deep = 1, int layers = 1) {
        Img m = {};
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ci.imageType = deep > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
        ci.format = f;
        ci.extent.width = w, ci.extent.height = h, ci.extent.depth = deep;
        ci.arrayLayers = layers;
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
        vi.viewType = deep > 1 ? VK_IMAGE_VIEW_TYPE_3D : layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
        vi.format = f;
        vi.subresourceRange.aspectMask = asp;
        vi.subresourceRange.levelCount = 1, vi.subresourceRange.layerCount = layers;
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
        mi.codeSize = fn, mi.pCode = fs, m[1] = 0;
        if (fs) VKC(vkCreateShaderModule(dev, &mi, 0, &m[1])); // depth alone needs none
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) {
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        VkVertexInputBindingDescription bd[2] = { { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }, { 1, 4, VK_VERTEX_INPUT_RATE_VERTEX } };
        std::vector<VkVertexInputAttributeDescription> at;
        if (layout == 1) bd[0].stride = sizeof(Vtx), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 }, { 3, 0, VK_FORMAT_R16G16_UNORM, 20 } };
        if (layout == 7) bd[0].stride = sizeof(Vtx), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 } };
        if (layout == 2) bd[0].stride = sizeof(FxV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24 } };
        if (layout == 3) bd[0].stride = sizeof(UiV), at = { { 0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 }, { 2, 0, VK_FORMAT_R32_SFLOAT, 32 } };
        if (layout == 4) bd[0].stride = sizeof(TV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 } };
        if (layout == 5) bd[0].stride = sizeof(TV), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 } };
        if (layout == 6) bd[0].stride = sizeof(Vtx), at = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (layout) {
            vi.vertexBindingDescriptionCount = 1;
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
        ds.depthCompareOp = only ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL; // the view's depth runs backwards, which keeps it sharp for kilometers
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
        ci.stageCount = fs ? 2 : 1;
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
        depth = ldr = final_ = shadow = grain = font = icons = maps[0] = maps[1] = skins = paints = forms = color;
        memset(&readback, 0, sizeof readback);
        verts = vindex = index = land = menb = shown = ids = args = args0 = readback;
        nIndex = nLand = 0;
        memset(range, 0, sizeof range), memset(crowd, 0, sizeof crowd);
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
        ai.pApplicationName = "LAST ASCENT";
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
            if (!f13.dynamicRendering || !f13.synchronization2 || !f13.shaderDemoteToHelperInvocation || !f2.features.multiDrawIndirect || !f2.features.drawIndirectFirstInstance) continue;
            u32 k = 0;
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0);
            std::vector<VkQueueFamilyProperties> fp(k + 1);
            vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) {
                VkBool32 ok = headless;
                if (!headless) vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok);
                if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) || !(fp[j].queueFlags & VK_QUEUE_COMPUTE_BIT)) continue;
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
        VkPhysicalDeviceFeatures ef = {};
        VkPhysicalDeviceFeatures2 can = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
        vkGetPhysicalDeviceFeatures2(pd, &can);
        ef.multiDrawIndirect = ef.drawIndirectFirstInstance = VK_TRUE, ef.samplerAnisotropy = can.features.samplerAnisotropy;
        di.pEnabledFeatures = &ef;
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
        const VkShaderStageFlags VS = VK_SHADER_STAGE_VERTEX_BIT, FS = VK_SHADER_STAGE_FRAGMENT_BIT, CS = VK_SHADER_STAGE_COMPUTE_BIT;
        const VkDescriptorType SB = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        VkDescriptorSetLayoutBinding b[11] = { { 9, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 10, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 8, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, VS | FS | CS, 0 }, { 1, SB, 1, VS, 0 }, { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 }, { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1, CS, 0 }, { 5, SB, 1, CS | VS, 0 }, { 6, SB, 1, CS | VS, 0 }, { 7, SB, 1, CS, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 11;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        dl.bindingCount = 4;
        VkDescriptorSetLayoutBinding tb[4];
        for (u32 i = 0; i < 4; i++) tb[i] = { i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, FS, 0 };
        dl.pBindings = tb;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslTex));
        VkDescriptorPoolSize ps[4] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, FIF }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 4 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF * 5 + 8 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, FIF } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        dp.maxSets = FIF + 2;
        dp.poolSizeCount = 4;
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
        VkPushConstantRange r1 = { VS | CS, 0, 32 }, r2 = { FS, 0, 64 };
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
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sm.maxLod = 0;
        VKC(vkCreateSampler(dev, &sm, 0, &sampSky));
        sm.maxLod = 16, sm.anisotropyEnable = ef.samplerAnisotropy, sm.maxAnisotropy = tmin(4.0f, props.limits.maxSamplerAnisotropy);
        VKC(vkCreateSampler(dev, &sm, 0, &sampSkin));
        shadow = makeImg(SHADOW * 2, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
#define SPV(n) spv_##n, sizeof spv_##n
        pShadow = makePipe(SPV(shadow_vert), 0, 0, plScene, VK_FORMAT_UNDEFINED, true, true, 0, 7);
        pCrowdShadow = makePipe(SPV(crowdshadow_vert), 0, 0, plScene, VK_FORMAT_UNDEFINED, true, true, 0, 6);
        pLandShadow = makePipe(SPV(landshadow_vert), 0, 0, plScene, VK_FORMAT_UNDEFINED, true, true, 0, 5);
        pCrowd = makePipe(SPV(crowd_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1);
        {
            VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
            mi.codeSize = sizeof spv_cull_comp, mi.pCode = spv_cull_comp;
            VkComputePipelineCreateInfo cp = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
            cp.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, cp.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT, cp.stage.pName = "main", cp.layout = plScene;
            VKC(vkCreateShaderModule(dev, &mi, 0, &cp.stage.module));
            VKC(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp, 0, &pCull));
            vkDestroyShaderModule(dev, cp.stage.module, 0);
        }
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0);
        pLand = makePipe(SPV(land_vert), SPV(land_frag), plScene, SF, true, true, 0, 4);
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1);
        pGhost = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, false, 1, 1);
        pFx = makePipe(SPV(fx_vert), SPV(fx_frag), plScene, SF, true, false, 1, 2);
        pPost = makePipe(SPV(full_vert), SPV(post_frag), plPost, CF, false, false, 0, 0);
        pSmooth = makePipe(SPV(full_vert), SPV(smooth_frag), plPost, CF, false, false, 0, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3);
        VkDeviceSize al = props.limits.minUniformBufferOffsetAlignment;
        uboStride = (sizeof(ViewUbo) + al - 1) / al * al;
        for (int i = 0; i < FIF; i++) {
            ubo[i] = makeBuf(uboStride * 2, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true, true);
            instb[i] = makeBuf(INST_BYTES, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, true);
            dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true, true);
            mapb[i] = makeBuf(MAPW * MAPH * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        }
        const VkBufferUsageFlags ST = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, TD_ = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        args =makeBuf(DRAWS * sizeof(VkDrawIndexedIndirectCommand), ST | TD_ | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, false);
        args0 = makeBuf(DRAWS * sizeof(VkDrawIndexedIndirectCommand), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memset(args0.p, 0, (size_t)args0.size);
        makeRoom(3000);
        {
            const int N = 128;
            std::vector<u8> t((size_t)N * N * N);
            u32 r = 20260731;
            for (size_t i = 0; i + 4 <= t.size(); i += 4) rnd32(r), memcpy(&t[i], &r, 4);
            setTex(grain, N, N, VK_FORMAT_R8_UNORM, t.data(), 1, N);
        }
        setSkins();
        std::vector<u32> black(MAPW * MAPH, 0xff000000u);
        setTex(maps[0], MAPW, MAPH, CF, black.data(), 4);
        setTex(maps[1], MAPW, MAPH, CF, black.data(), 4);
        setTex(font, 4, 4, VK_FORMAT_R8_UNORM, black.data(), 1);
        setTex(icons, 4, 4, CF, black.data(), 4);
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
    static void copyIn(VkCommandBuffer c, VkBuffer from, VkDeviceSize at, VkImage to, int w, int h, int deep = 1) {
        const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT, F = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        bar(c, to, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, F, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkBufferImageCopy r = {};
        r.bufferOffset = at;
        r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        r.imageSubresource.layerCount = 1;
        r.imageExtent.width = w, r.imageExtent.height = h, r.imageExtent.depth = deep;
        vkCmdCopyBufferToImage(c, from, to, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
        bar(c, to, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, F, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    void setTex(Img& m, int w, int h, VkFormat f, const void* data, int bytes, int deep = 1) {
        VKC(vkDeviceWaitIdle(dev));
        freeImg(m);
        m = makeImg(w, h, f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 1, deep);
        struct A {
            Buf s;
            VkImage i;
            int w, h, deep;
        } a;
        a.s = makeBuf((VkDeviceSize)w * h * deep * bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(a.s.p, data, (size_t)w * h * deep * bytes);
        a.i = m.i, a.w = w, a.h = h, a.deep = deep;
        once([](Renderer&, VkCommandBuffer c, void* p) {
            A& a = *(A*)p;
            copyIn(c, a.s.b, 0, a.i, a.w, a.h, a.deep);
        }, &a);
        freeBuf(a.s);
        writeSets();
    }
    void setSkins() { // the textures of skins.h, every layer in every size
        static Skins k;
        const double t0 = clockMs();
        k.make();
        LOG("textures: %d of %d x %d in %.0f ms", Skins::LAYERS, Skins::N, Skins::N, clockMs() - t0);
        skins = makeImg(Skins::N, Skins::N, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, Skins::MIPS, 1, Skins::LAYERS);
        struct A {
            Buf s;
            VkImage i;
        } a;
        a.s = makeBuf(k.px.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true), a.i = skins.i;
        memcpy(a.s.p, k.px.data(), k.px.size());
        once([](Renderer&, VkCommandBuffer c, void* p) {
            A& a = *(A*)p;
            const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT, F = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            bar(c, a.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, F, 0, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, Skins::MIPS);
            VkBufferImageCopy r[Skins::MIPS] = {};
            for (int m = 0; m < Skins::MIPS; m++) {
                r[m].bufferOffset = k.at[m];
                r[m].imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m, 0, (u32)Skins::LAYERS };
                r[m].imageExtent = { (u32)(Skins::N >> m), (u32)(Skins::N >> m), 1 };
            }
            vkCmdCopyBufferToImage(c, a.s.b, a.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, Skins::MIPS, r);
            bar(c, a.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, F, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, Skins::MIPS);
        }, &a);
        freeBuf(a.s);
        k.px = std::vector<u8>();
    }
    void setSheets(const std::vector<Sheet>& l) { // the sculpted models' textures; the card makes the smaller sizes itself
        const int n = l[0].n, L = (int)l.size(), STEP = 4;
        int mips = 1;
        while (n >> mips) mips++;
        for (const Sheet& s : l)
            if (s.n != n) fatal("Textures of different sizes");
        const VkImageUsageFlags U = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        struct A {
            Buf s;
            VkImage i;
            int n, L, mips, first, count;
        } a;
        const VkDeviceSize one = (VkDeviceSize)n * n * 4;
        a.s = makeBuf(one * STEP, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true), a.n = n, a.L = L, a.mips = mips;
        for (int k = 0; k < 2; k++) {
            Img& m = k ? forms : paints;
            m = makeImg(n, n, k ? CF : VK_FORMAT_R8G8B8A8_SRGB, U, VK_IMAGE_ASPECT_COLOR_BIT, mips, 1, L);
            a.i = m.i;
            for (a.first = 0; a.first < L; a.first += STEP) {
                a.count = tmin(STEP, L - a.first);
                for (int q = 0; q < a.count; q++) memcpy(a.s.p + one * q, (k ? l[a.first + q].form : l[a.first + q].color).data(), (size_t)one);
                once([](Renderer&, VkCommandBuffer c, void* p) {
                    A& a = *(A*)p;
                    const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT, F = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
                    const VkAccessFlags2 TR = VK_ACCESS_2_TRANSFER_READ_BIT, TW = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                    const VkImageLayout S = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, D = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                    if (!a.first) bar(c, a.i, VK_IMAGE_LAYOUT_UNDEFINED, D, T, 0, T, TW, VK_IMAGE_ASPECT_COLOR_BIT, 0, a.mips);
                    VkBufferImageCopy r = {};
                    r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)a.first, (u32)a.count };
                    r.imageExtent = { (u32)a.n, (u32)a.n, 1 };
                    vkCmdCopyBufferToImage(c, a.s.b, a.i, D, 1, &r);
                    if (a.first + a.count < a.L) return;
                    for (int m = 1; m <= a.mips; m++) {
                        bar(c, a.i, D, S, T, TW, T, TR, VK_IMAGE_ASPECT_COLOR_BIT, m - 1);
                        if (m == a.mips) break;
                        VkImageBlit b = {};
                        b.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m - 1, 0, (u32)a.L };
                        b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)m, 0, (u32)a.L };
                        b.srcOffsets[1] = { a.n >> (m - 1), a.n >> (m - 1), 1 }, b.dstOffsets[1] = { a.n >> m, a.n >> m, 1 };
                        vkCmdBlitImage(c, a.i, S, a.i, D, 1, &b, VK_FILTER_LINEAR);
                    }
                    bar(c, a.i, S, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, 0, F, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_COLOR_BIT, 0, a.mips);
                }, &a);
            }
        }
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
    void makeRoom(u32 n) { // for a war of n fighters. Nothing may be running
        freeBuf(menb), freeBuf(shown), freeBuf(ids);
        menCap = (n + 1023) / 1024 * 1024, slot = tmin(menCap, 32768u); // a draw never shows more than that, or the lists would take gigabytes
        const VkBufferUsageFlags ST = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        menb = makeBuf((VkDeviceSize)MENS * menCap * sizeof(Man), ST, true, true);
        shown = makeBuf((VkDeviceSize)menCap * 32, ST, false), ids = makeBuf((VkDeviceSize)DRAWS * slot * 4, ST, false);
        VkDrawIndexedIndirectCommand* d = (VkDrawIndexedIndirectCommand*)args0.p;
        for (u32 i = 0; i < DRAWS; i++) d[i].firstInstance = i * slot;
        menHave = 0;
        LOG("room for %u fighters", menCap);
    }
    void writeSets() { // nothing may be running
        for (int i = 0; i < FIF; i++) {
            VkDescriptorBufferInfo bi[6] = { { ubo[i].b, 0, sizeof(ViewUbo) }, { instb[i].b, 0, VK_WHOLE_SIZE }, { menb.b, 0, menCap * sizeof(Man) }, { shown.b, 0, VK_WHOLE_SIZE }, { ids.b, 0, VK_WHOLE_SIZE }, { args.b, 0, VK_WHOLE_SIZE } };
            static const u32 at[6] = { 0, 1, 4, 5, 6, 7 };
            VkWriteDescriptorSet w[6] = {};
            for (int k = 0; k < 6; k++) {
                w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                w[k].dstSet = dsScene[i], w[k].dstBinding = at[k], w[k].descriptorCount = 1;
                w[k].descriptorType = k == 2 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC : k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
                w[k].pBufferInfo = &bi[k];
            }
            vkUpdateDescriptorSets(dev, 6, w, 0, 0);
            writeTex(dsScene[i], 2, sampShadow, shadow.v);
            writeTex(dsScene[i], 3, sampSky, grain.v);
            writeTex(dsScene[i], 8, sampSkin, skins.all);
            writeTex(dsScene[i], 9, sampSkin, paints.all), writeTex(dsScene[i], 10, sampSkin, forms.all);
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
        memcpy(range[0], mb.range, sizeof range[0]);
        memcpy(crowd, mb.crowd, sizeof crowd);
        setSheets(mb.sheet);
        for (int m = 0; m < M_COUNT; m++) {
            const MeshRange& a = range[0][m];
            if (m < M_BAKED || m >= M_SCAPE0) { range[1][m] = mb.low[0][m], range[2][m] = mb.low[1][m]; continue; }
            if (m == M_PROP0 + P_TOWER) { range[1][m] = range[2][m] = a; continue; }
            if (m >= M_HULL0 && m < M_PROP0) { // machines and giants: big things, seen from far
                coarse(mb.v, a, m >= M_GIANT0 && m < M_WORK0 ? 60.0f : 44.0f, v, range[1][m]);
                if (range[1][m].count < 60 || range[1][m].count > a.count * 3 / 4) range[1][m] = a;
                coarse(mb.v, a, m >= M_GIANT0 && m < M_WORK0 ? 26.0f : 20.0f, v, range[2][m]);
                if (range[2][m].count < 60 || range[2][m].count > range[1][m].count * 3 / 4) range[2][m] = range[1][m];
                continue;
            }
            const bool place = m >= M_SITE0; // a stronghold is only made coarser by what no longer fills a pixel where it is used
            coarse(mb.v, a, place ? a.reach / .35f : m >= M_KIT0 && m < M_PART0 ? 52.0f : 24.0f, v, range[1][m]);
            if (range[1][m].count < 60 || range[1][m].count > a.count * 3 / 4) range[1][m] = a;
            coarse(mb.v, a, place ? a.reach / .7f : m >= M_KIT0 && m < M_PART0 ? 26.0f : 11.0f, v, range[2][m]);
            if (range[2][m].count < 60 || range[2][m].count > range[1][m].count * 3 / 4) range[2][m] = range[1][m];
        }
        // the same corner is worked out once: an index into the different ones
        std::vector<Vtx> one;
        std::vector<u32> ix(v.size()), tab;
        std::vector<char> done(v.size() + 1, 0);
        auto weld = [&](const MeshRange& r) {
            if (!r.count || done[r.first]) return;
            done[r.first] = 1;
            u32 size = 64;
            while (size < r.count * 2) size *= 2;
            tab.assign(size, ~0u);
            for (u32 i = r.first; i < r.first + r.count; i++) {
                u32 h = 2166136261u, w[sizeof(Vtx) / 4];
                memcpy(w, &v[i], sizeof(Vtx));
                for (u32 x : w) h = (h ^ x) * 16777619u, h ^= h >> 15;
                u32 at = h & (size - 1);
                while (tab[at] != ~0u && memcmp(&one[tab[at]], &v[i], sizeof(Vtx))) at = (at + 1) & (size - 1);
                if (tab[at] == ~0u) tab[at] = (u32)one.size(), one.push_back(v[i]);
                ix[i] = tab[at];
            }
        };
        for (auto& l : range)
            for (const MeshRange& r : l) weld(r);
        for (auto& l : crowd)
            for (const MeshRange& r : l) weld(r);
        LOG("corners: %d million, %d million different", (int)(v.size() / 1000000), (int)(one.size() / 1000000));
        upload(verts, one.data(), one.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        upload(vindex, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        VkDrawIndexedIndirectCommand* d = (VkDrawIndexedIndirectCommand*)args0.p;
        for (u32 i = 0; i < DRAWS; i++) {
            const MeshRange& r = crowd[i / KINDS % CROWD_LODS][i % KINDS];
            d[i] = { r.count, 0, r.first, 0, i * slot };
        }
    }
    void setLand(const Land& l) {
        upload(land, l.v.data(), l.v.size() * sizeof(TV), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        std::vector<u32> ix;
        Land::pattern(&ix, landFirst, landCount);
        if (!index.b) upload(index, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        chunk = l.chunk;
        haveWorld = true;
    }
    static int landStep(const Chunk& k, vec3 cam) { // how coarse a square of the land may be from here
        const float d = tmax(0.0f, len(k.c - cam) - k.r) / k.cell;
        return d < 70 ? 0 : d < 150 ? 1 : d < 330 ? 2 : d < 800 ? 3 : 4;
    }
    void drawLand(VkCommandBuffer c, const Chunk& k, vec3 cam) {
        const int l = landStep(k, cam);
        vkCmdDrawIndexed(c, landCount[l], 1, landFirst[l], (int)k.first, 0);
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
        m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.imageMemoryBarrierCount = 1;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    static void set4(float* o, vec3 q, float w) { o[0] = q.x, o[1] = q.y, o[2] = q.z, o[3] = w; }
    void fillUbo(u8* dst, const FrameDesc& f, int vi) {
        const View& d = f.view;
        ViewUbo u;
        memset(&u, 0, sizeof u);
        float ix = 1 / d.tx, iy = -1 / d.ty, A = -d.zn / (d.zf - d.zn), B = d.zn * d.zf / (d.zf - d.zn);
        const float *r = &d.r.x, *up = &d.u.x, *fw = &d.f.x;
        for (int c = 0; c < 3; c++) u.vp[c * 4] = r[c] * ix, u.vp[c * 4 + 1] = up[c] * iy, u.vp[c * 4 + 2] = fw[c] * A, u.vp[c * 4 + 3] = fw[c];
        u.vp[12] = -dot(d.r, d.cam) * ix, u.vp[13] = -dot(d.u, d.cam) * iy, u.vp[14] = -dot(d.f, d.cam) * A + B, u.vp[15] = -dot(d.f, d.cam);
        set4(u.cam, d.cam, f.time);
        set4(u.right, d.r, d.tx);
        set4(u.up, d.u, d.ty);
        set4(u.fwd, d.f, (float)f.shape);
        (void)vi;
        set4(u.sun, f.sun, f.disc);
        set4(u.sunCol, f.sunCol, f.shape == 3 ? 0 : f.moon);
        for (int q = 0; q < 2; q++) { // two shadow maps, a sharp one near you and a wide one: boxes in front of you, moved in whole texels so edges do not crawl
            const float S = f.shape == 3 ? (q ? 24.0f : 12.0f) : q ? 210.0f : 34.0f, D = f.shape == 3 ? 60.0f : 420.0f, tx = 2 * S / SHADOW;
            vec3 lf = -norm(f.sun), lr = norm(cross(lf, fabsf(lf.y) > .95f ? V(1, 0, 0) : V(0, 1, 0))), lu = cross(lr, lf), w = f.shape == 3 ? V(0, 0, 0) : d.cam + d.f * (S * .72f);
            float ox = floorf(dot(w, lr) / tx) * tx, oy = floorf(dot(w, lu) / tx) * tx, oz = dot(w, lf);
            const float *R = &lr.x, *U = &lu.x, *F = &lf.x;
            sunBox[q] = { lr, lu, ox, oy, S };
            float* o = u.sh[q];
            for (int k = 0; k < 3; k++) o[k * 4] = R[k] / S, o[k * 4 + 1] = U[k] / S, o[k * 4 + 2] = F[k] / (2 * D);
            o[12] = -ox / S, o[13] = -oy / S, o[14] = .5f - oz / (2 * D), o[15] = 1;
        }
        for (size_t i = 0; i < d.lights.size() && i < (size_t)NLIGHT; i++) set4(u.lp[i], d.lights[i].p, d.lights[i].radius), set4(u.lc[i], d.lights[i].col, 0);
        if (d.torch.reach > 0) set4(u.tp, d.torch.p, d.torch.reach), set4(u.td, d.torch.d, d.torch.edge), set4(u.tc, d.torch.col, d.torch.core);
        memcpy(u.pal, f.pal, sizeof u.pal), memcpy(u.wx, f.wx, sizeof u.wx);
        memcpy(dst, &u, sizeof u);
    }

    struct Sunny { // what a shadow map covers
        vec3 r, u;
        float x, y, S;
        bool has(vec3 p, float rad) const { return fabsf(dot(p, r) - x) < S + rad && fabsf(dot(p, u) - y) < S + rad; }
    } sunBox[2];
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
    void putShaded(const std::vector<Inst>* l, Batch* b, u32& at, const Sunny& box) { // only what can throw a shadow into this map
        const u32 maxI = (u32)(INST_BYTES / sizeof(Inst));
        Inst* o = (Inst*)instb[fr].p;
        for (int m = 0; m < M_COUNT; m++) {
            b[m].at = at;
            const float reach = range[0][m].reach;
            for (const Inst& i : l[m]) {
                const float s = sqrtf(i.r[0] * i.r[0] + i.r[4] * i.r[4] + i.r[8] * i.r[8]);
                if (at < maxI && !(i.misc >> 16) && box.has(V(i.r[3], i.r[7], i.r[11]), reach * s)) o[at++] = i;
            }
            b[m].n = at - b[m].at;
        }
    }
    void bindModels(VkCommandBuffer c) {
        VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
        vkCmdBindIndexBuffer(c, vindex.b, 0, VK_INDEX_TYPE_UINT32);
    }
    void drawInst(VkCommandBuffer c, const Batch* b, const MeshRange* r) {
        if (!verts.b) return; // no models yet
        for (int m = 0; m < M_COUNT; m++)
            if (b[m].n && r[m].count) vkCmdDrawIndexed(c, r[m].count, b[m].n, r[m].first, 0, b[m].at);
    }
    void bindScene(VkCommandBuffer c, VkPipelineBindPoint to = VK_PIPELINE_BIND_POINT_GRAPHICS) {
        u32 off[2] = { 0, menAt * menCap * (u32)sizeof(Man) };
        vkCmdBindDescriptorSets(c, to, plScene, 0, 1, &dsScene[fr], 2, off);
    }
    static void memBar(VkCommandBuffer c, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
        VkMemoryBarrier2 m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 };
        m.srcStageMask = ss, m.srcAccessMask = sa, m.dstStageMask = ds, m.dstAccessMask = da;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.memoryBarrierCount = 1, d.pMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    bool pickCrowd(VkCommandBuffer c, const FrameDesc& f) { // the card looks through the thousands: who is in the picture, who throws a shadow, how coarse
        if (!f.men || f.men->empty() || !verts.b) return false;
        if (f.menKey != menHave) { // the frame still being drawn may read the last two copies, never the third
            menHave = f.menKey, menAt = (menAt + 1) % MENS, menCount = tmin((u32)f.men->size(), menCap);
            memcpy(menb.p + (size_t)menAt * menCap * sizeof(Man), f.men->data(), menCount * sizeof(Man));
        }
        const VkPipelineStageFlags2 CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, T = VK_PIPELINE_STAGE_2_TRANSFER_BIT, VI = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
        const VkAccessFlags2 SR = VK_ACCESS_2_SHADER_STORAGE_READ_BIT, SW = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        memBar(c, VI | CS, SW, T | CS, VK_ACCESS_2_TRANSFER_WRITE_BIT | SW);
        VkBufferCopy r = { 0, 0, args0.size };
        vkCmdCopyBuffer(c, args0.b, args.b, 1, &r);
        memBar(c, T, VK_ACCESS_2_TRANSFER_WRITE_BIT, CS, SR | SW);
        struct {
            float mixed, zoom, fine, close;
            u32 count, slot, none[2];
        } pc = { f.mixed, tmin(1.0f, f.view.tx), 1600.0f / tmax(1, f.view.w), f.close, menCount, slot, {} };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pCull);
        bindScene(c, VK_PIPELINE_BIND_POINT_COMPUTE);
        vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 32, &pc);
        vkCmdDispatch(c, (menCount + 63) / 64, 1, 1);
        memBar(c, CS, SW, VI, SR | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
        return true;
    }
    void drawCrowd(VkCommandBuffer c, int half) { vkCmdDrawIndexedIndirect(c, args.b, half * (DRAWS / 2) * sizeof(VkDrawIndexedIndirectCommand), DRAWS / 2, sizeof(VkDrawIndexedIndirectCommand)); }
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
        da.clearValue.depthStencil.depth = col ? 0.0f : 1.0f;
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
        const int L = View::LODS;
        const View& w = f.view;
        static Batch seen[L][M_COUNT], shade[2][L][M_COUNT], hands[M_COUNT];
        const VkPipelineStageFlags2 FSH = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        const VkImageLayout DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        const VkAccessFlags2 DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DR = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        if (f.map) {
            memcpy(mapb[fr].p, f.map, MAPW * MAPH * 4);
            copyIn(c, mapb[fr].b, 0, maps[0].i, MAPW, MAPH);
        }
        u32 at = (u32)w.bones.size(); // the bones come first, so their numbers hold
        if (at > INST_BYTES / sizeof(Inst) / 2) fatal("Too many bones");
        if (at) memcpy(instb[fr].p, w.bones.data(), at * sizeof(Inst));
        const bool world = haveWorld && f.shape != 3;
        VkDeviceSize zero = 0;
        fillUbo(ubo[fr].p, f, 0);
        putInst(w.hands, hands, at);
        for (int l = 0; l < L; l++) {
            putInst(w.lod[l], seen[l], at);
            for (int v = 0; v < 2; v++) putShaded(w.lod[l], shade[v][l], at, sunBox[v]);
        }
        static std::vector<std::pair<float, u32>> near_; // the land from here outward, so what lies behind is never shaded
        near_.clear();
        if (world)
            for (u32 i = 0; i < chunk.size(); i++)
                if (w.sees(chunk[i].c, chunk[i].r)) near_.push_back({ len(chunk[i].c - w.cam) - chunk[i].r, i });
        std::sort(near_.begin(), near_.end());
        // shadows
        stamp(c, Q_SHADOW);
        const bool many = pickCrowd(c, f);
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FSH | DS, DW, DS, DW | DR, VK_IMAGE_ASPECT_DEPTH_BIT);
        begin(c, 0, shadow.v, SHADOW * 2, SHADOW);
        for (int v = 0; v < 2; v++) {
            float which[4] = { (float)v, 0, 0, 0 };
            port(c, v * SHADOW, 0, SHADOW, SHADOW);
            bindScene(c);
            vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, which);
            if (verts.b) {
                bindModels(c);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow);
                for (int l = 0; l < L; l++) drawInst(c, shade[v][l], range[tmin(L - 1, l + v)]); // the wide map is too coarse for more
                if (v && many) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pCrowdShadow), drawCrowd(c, 1);
            }
            if (world) {
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLandShadow);
                vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero);
                vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
                for (const Chunk& k : chunk)
                    if (k.cell < 5 && sunBox[v].has(k.c, k.r)) drawLand(c, k, w.cam);
            }
        }
        vkCmdEndRendering(c);
        bar(c, shadow.i, DA, RO, DS, DW, FSH, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // the scene
        stamp(c, Q_MODELS);
        toTarget(c, color.i, FSH | VK_PIPELINE_STAGE_2_TRANSFER_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FSH | DS, DW, DS, DW | DR, VK_IMAGE_ASPECT_DEPTH_BIT);
        begin(c, color.v, depth.v, W, H, true);
        VkDeviceSize dynAt = 0;
        {
            port(c, w.x, w.y, w.w, w.h);
            bindScene(c);
            if (verts.b) { // what you hold: a slice of depth of its own, so it never sinks into a wall
                VkViewport vp = { (float)w.x, (float)w.y, (float)w.w, (float)w.h, .9f, 1 };
                bindModels(c);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh);
                vkCmdSetViewport(c, 0, 1, &vp);
                drawInst(c, hands, range[0]); // first of all: it covers a good part of the rest
                port(c, w.x, w.y, w.w, w.h);
                for (int l = 0; l < L; l++) drawInst(c, seen[l], range[l]);
                if (many) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pCrowd), drawCrowd(c, 0);
            }
            stamp(c, Q_LAND);
            if (world) {
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLand);
                vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero);
                vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
                for (auto& k : near_) drawLand(c, chunk[k.second], w.cam);
            }
            stamp(c, Q_SKY);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky);
            vkCmdDraw(c, 3, 1, 0, 0);
            stamp(c, Q_FX);
            size_t nb = tmin(w.fx.size(), (size_t)(DYN_BYTES / 2 / sizeof(FxV)) / 3 * 3) * sizeof(FxV);
            if (nb) {
                memcpy(dyn[fr].p + dynAt, w.fx.data(), nb);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFx);
                vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt);
                vkCmdDraw(c, (u32)(nb / sizeof(FxV)), 1, 0, 0);
                dynAt += nb;
            }
        }
        vkCmdEndRendering(c);
        stamp(c, Q_MIPS);
        mipPass(c);
        stamp(c, Q_POST);
        bar(c, depth.i, DA, RO, DS, DW, FSH, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // tone, then smooth edges, then the interface on top
        toTarget(c, ldr.i, FSH);
        begin(c, ldr.v, 0, W, H);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0);
        {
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
        stamp(c, Q_SMOOTH);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSmooth);
        vkCmdDraw(c, 3, 1, 0, 0);
        stamp(c, Q_UI);
        size_t nb = f.ui.size() * sizeof(UiV);
        if (nb && dynAt + nb <= DYN_BYTES) {
            memcpy(dyn[fr].p + dynAt, f.ui.data(), nb);
            float res[4] = { (float)W, (float)H, 0, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsUi, 0, 0);
            vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, res);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt);
            vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0);
        }
        vkCmdEndRendering(c);
        stamp(c, Q_PARTS);
        bar(c, final_.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    }
    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync)
            if (!makeSwap()) {
                Sleep(20);
                return;
            }
        if (f.men && f.men->size() > menCap) { // a bigger war than any before
            VKC(vkDeviceWaitIdle(dev));
            makeRoom((u32)f.men->size()), writeSets();
        }
        const double t0 = clockMs();
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        const double t1 = clockMs();
        readTiming();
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
        const double t2 = clockMs();
        VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        hand[0] += t1 - t0, hand[1] += t2 - t1, hand[2] += clockMs() - t2;
        if (shot || (headless && !loose)) {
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
