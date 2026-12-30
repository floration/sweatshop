// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime. Works without a window too, for thumbnails, exports and the self-test.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "grow.h"
#include "looks.h"
#include <initializer_list>

struct Inst {
    float r[12], tint[4], misc[4];
};
struct FxV {
    vec3 p;
    float u, v, shape, r, g, b, a;
};
struct UiV {
    float x, y, u, v, mode, r, g, b, a;
};
struct ViewDesc {
    vec3 cam, r, u, f;
    float tx, ty;
    bool round = false; // glows face the eye instead of the picture, so they match where two sides of a cube meet
};
struct TileDraw {
    float off[4]; // x, 0 or the size of its blocks, z, slot
    float cut[4];
    float water[4]; // level, red and green in one number, blue, and 0 the ground itself / 1 water / 2 lava / 3 the roof of a cave / 4 clear water
};
struct FrameDesc {
    float time;
    ViewDesc view;
    vec3 pal[10], sun;
    float night, sunPower, haze, side, base, wind, ledge;
    int nOrb = 0, nLight = 0;  // more suns and planets
    float orb[MAXORB][6][4], sunSize = 1, sunStrength = 1, eclipse = 0;
    float wx[4][4] = {}; // weather: see common.glsl
    float cave[2][4] = {}, sea[3][4] = {}, slots[28] = {}; // under a roof and under water: deep.glsl
    float rock[2][4] = {}; // and what the rock is like: rock.glsl
    float st[13][4] = {}, px[4][4] = { {}, {}, { 1 }, { 0, 1, 1, 0 } }; // how the light and the finished picture are styled: style.h
    float shine = 0;           // how much bright things glow without any style: post.frag
    float cloudLow, cloudHigh; // levels
    bool below, above, stars, equirect, hdr, bright;
    bool roundStars = false; // where there is no air
    float cloudAmount, hdrTurn, hdrExposure;
    float walkX, walkZ; // meters walked over whole tiles, so the clouds do not jump at a border
    Surface surf;
    std::vector<std::vector<Inst>> inst; // one list per library mesh
    std::vector<Inst> plinth;
    std::vector<TileDraw> tiles;
    std::vector<u64> seen; // for each of them: which of its 8 x 8 parts are in sight. Only for blocks
    std::vector<FxV> fx;
    struct Globe { // the Earth, 1 to 1,000: planet.h
        bool on = false;
        float v[8][4] = {};
        std::vector<Inst> sq; // the squares it is made of this time
    } globe;
    struct Mark { // a painting on the rock: paint.glsl
        float d2, v[4][4];
    };
    std::vector<Mark> marks;
    Looks lk;                       // how it is lit and developed: off for everything but the picture in the window
    float shade = 0, shadeSize = 1; // how dark the sun's shadows are now; how far its maps reach
    struct Cast { // something that throws a shadow
        Inst in;
        int mesh, far_, maps; // which of the sun's maps it belongs in
    };
    struct LandCast { // a tile of the ground does too
        TileDraw t;
        u64 seen;
        vec3 rel;
        float half, tall;
    };
    std::vector<Cast> cast;
    std::vector<LandCast> landCast;
    bool casts() const { return lk.on && shade > 0; }
    float reachOf(int k) const {
        static const float R[4] = { 15, 60, 250, 1100 };
        return R[k] * shadeSize;
    }
    vec3 sunX = {}, sunY = {}, sunL = {}; // how the sun's maps lie: Renderer::aimSun
    float sunC[4][4] = {}, sunD[4] = {};
    int castMask = 0;
    size_t castKey = 0;
    bool inSun(int k, vec3 rel, float rad) const { // does it throw a shadow into this map that no finer one has?
        const vec3 q = rel - V(sunC[k][0], sunC[k][1], sunC[k][2]);
        if (tmax(fabsf(dot(q, sunX)), fabsf(dot(q, sunY))) > sunC[k][3] + rad || fabsf(dot(q, sunL)) > sunD[k] + rad) return false;
        if (!k) return true;
        const vec3 p = rel - V(sunC[k - 1][0], sunC[k - 1][1], sunC[k - 1][2]);
        return tmax(fabsf(dot(p, sunX)), fabsf(dot(p, sunY))) + rad > sunC[k - 1][3] * .70f; // the finer one may have moved on a little since
    }
    void add(int mesh, const Inst& q) {
        if (mesh >= (int)inst.size()) inst.resize(mesh + 1); // grown since this frame began
        inst[mesh].push_back(q);
    }
    void clear() {
        inst.resize(lib().n);
        for (auto& i : inst) i.clear();
        plinth.clear();
        tiles.clear();
        seen.clear();
        fx.clear();
        marks.clear();
        cast.clear();
        landCast.clear();
        lk = Looks();
        shade = 0;
        globe.on = false;
        memset(globe.v, 0, sizeof globe.v);
        globe.sq.clear();
        equirect = bright = false;
        memset(cave, 0, sizeof cave);
        memset(sea, 0, sizeof sea);
        walkX = walkZ = 0;
        sunPower = 1;
        surf = Surface::flat();
    }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X)                                                                                                               \
    X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2)          \
    X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr)  \
    X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR)                                    \
    X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X)                                                                                                                \
    X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateCommandPool) X(vkAllocateCommandBuffers)                \
    X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences)     \
    X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements)             \
    X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage)                  \
    X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler)           \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines)                      \
    X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets)               \
    X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdDraw)               \
    X(vkCmdDrawIndexed) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering)                      \
    X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer)                 \
    X(vkCmdCopyBufferToImage) X(vkQueueSubmit2) X(vkCmdClearColorImage) X(vkCreateQueryPool) X(vkGetQueryPoolResults)            \
    X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkCmdClearAttachments)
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
static u16 toHalf(float f) {
    union {
        float f;
        u32 u;
    } q = { f };
    int e = (int)(q.u >> 23 & 255) - 112;
    u32 s = q.u >> 16 & 0x8000;
    if (e <= 0) return (u16)s;
    if (e > 30) return (u16)(s | 0x7bff);
    return (u16)(s | e << 10 | (q.u >> 13 & 1023));
}
static float fromHalf(u16 h) {
    int e = h >> 10 & 31;
    float m = (h & 1023) / 1024.0f, v = e ? ldexpf(1 + m, e - 15) : ldexpf(m, -14);
    return h & 0x8000 ? -v : v;
}

struct HdrChain { // a picture in linear light with ever smaller ones for haze, the way the graphics card wants it
    int w = 0, h = 0;
    std::vector<u16> px;
    std::vector<size_t> at;
    void make(int w_, int h_, const float* rgb) {
        w = w_;
        h = h_;
        px.clear();
        at.clear();
        px.reserve((size_t)w * h * 4 * 4 / 3 + 64);
        std::vector<float> cur(rgb, rgb + (size_t)w * h * 3), nx;
        int mw = w, mh = h;
        for (;;) {
            at.push_back(px.size());
            for (size_t i = 0; i < (size_t)mw * mh; i++) {
                for (int k = 0; k < 3; k++) px.push_back(toHalf(cur[i * 3 + k]));
                px.push_back(0x3c00);
            }
            if (mw == 1 && mh == 1) break;
            int nw = tmax(1, mw / 2), nh = tmax(1, mh / 2);
            nx.assign((size_t)nw * nh * 3, 0);
            for (int y = 0; y < nh; y++)
                for (int x = 0; x < nw; x++)
                    for (int k = 0; k < 3; k++) {
                        float a = 0;
                        for (int j = 0; j < 4; j++) a += cur[((size_t)tmin(y * 2 + (j >> 1), mh - 1) * mw + tmin(x * 2 + (j & 1), mw - 1)) * 3 + k];
                        nx[((size_t)y * nw + x) * 3 + k] = a * .25f;
                    }
            cur.swap(nx);
            mw = nw;
            mh = nh;
        }
    }
};
#ifdef _MSC_VER
#pragma optimize("st", off) // the graphics card does the work here: small rather than fast
#pragma optimize("gs", on)
#endif
struct Renderer {
    static const int MARKS = 16; // paintings on the rock at once: the nearest ones
    static const int FIF = 2, RES = FIF + 1, SLOTS = 40, ATLAS_W = 5264, ATLAS_H = 16352;
    static const u32 MAX_INST = 240000, MAX_EXTRA = 200000;
    static const u32 POOL = 3000000; // corners of grown models that can be on the card at once
    static const VkDeviceSize DYN = 8 << 20;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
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
    struct Target {
        Img color, depth;
        int w, h;
        VkDescriptorSet ds;
        int gen; // counts up with every new size
    };
    struct Ubo {
        float vp[16], cam[4], right[4], up[4], fwd[4], env[4], pal[10][4], sun[4], sky[4], hdr[4], surf[4], misc[4], walk[4], bodies[4], orb[MAXORB][6][4], wx[4][4], cave[2][4], sea[3][4], slots[28], st[13][4], rock[2][4], globe[8][4], mark[MARKS * 4 + 1][4], lk[4], lk2[4], shX[4], shY[4], shL[4], shD[4], shC[4][4];
    };
    static const size_t INFO = (size_t)GW * GW * 12; // bytes for each tile in caves: see deep.glsl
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
    std::vector<VkImage> scImg;
    std::vector<VkSemaphore> semDone;
    HWND hwnd;
    bool dirty;
    int W, H; // the window
    VkCommandPool pool[RES];
    VkCommandBuffer cb[RES];
    VkFence fence[FIF];
    VkSemaphore semAcq[FIF];
    int fr;
    Buf ubo[RES], instb[RES], dyn[RES], verts, extra, index, heights, caves, readback, square, rivers;
    u32 extraN, nIndex;
    Img final_, atlas, font, hdr, earth[3]; // the last: the maps in earth.h, once somebody looks at the Earth
    bool earthOn, fineOn;
    float hdrMips;
    Target view, thumb;
    VkDescriptorSetLayout dslScene, dslTex;
    VkDescriptorPool dpool;
    VkDescriptorSet dsScene[RES], dsUi;
    VkPipelineLayout plScene, plPost, plUi;
    VkSampler nearest, linear, repeat;
    VkPipeline pSky, pGround, pBlocks, pBlockWater, pClear, pBlockClear, pMesh, pFx, pPost, pUi, pPlanet;
    static const int SIDE = 35, SQUARE = 34 * 34 * 6; // corners along a square of the Earth with its skirt
    u32 drawnInst, drawnTris;
    struct Held { // a grown model on the card
        u32 first, count, gen, frame;
        bool on;
    };
    std::vector<Held> held;
    std::vector<int> heldList;
    Buf grown;
    u32 poolAt, frameNo, sent;
#include "renderlook.inc"

    // Bring the grown models a frame shows onto the card. To be called before anything of the frame is recorded.
    void fetch(const FrameDesc& f) {
        frameNo++;
        if (f.globe.on) {
            if (!earthOn) setEarth();
            if (!fineOn) setFine();
        }
        if (held.size() < lib().m.size()) held.resize(lib().m.size());
        struct New {
            int mesh;
            grow::Verts v;
        };
        std::vector<New> news;
        size_t bytes = 0;
        std::vector<u8> cast(f.cast.empty() ? 0 : lib().m.size());
        for (const FrameDesc::Cast& a : f.cast) cast[a.mesh] = cast[a.far_] = 1;
        for (size_t m = grow::shop().first; m < tmax(f.inst.size(), cast.size()); m++) {
            if ((m >= f.inst.size() || f.inst[m].empty()) && (m >= cast.size() || !cast[m])) continue;
            Held& h = held[m];
            h.frame = frameNo;
            if (lib().m[m].earth && !earthOn) setEarth();
            if (h.on && h.gen == lib().m[m].gen) continue;
            New n = { (int)m, grow::vertsOf((int)m) };
            if (!n.v.n || n.v.n > POOL) continue;
            bytes += n.v.n * sizeof(Vtx);
            news.push_back(n);
        }
        if (news.empty()) return;
        Buf s = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        std::vector<VkBufferCopy> cp;
        size_t at = 0;
        for (New& n : news) {
            Held& h = held[n.mesh];
            h.on = false;
            int wraps = 0;
            for (bool again = true; again;) { // the next free stretch, over models that this frame does without
                again = false;
                if (poolAt + n.v.n > POOL) {
                    poolAt = 0;
                    if (++wraps > 1) break;
                }
                for (size_t i = heldList.size(); i-- > 0;) {
                    Held& o = held[heldList[i]];
                    if (o.on && (o.first >= poolAt + n.v.n || o.first + o.count <= poolAt)) continue;
                    if (o.on && o.frame == frameNo && o.gen == lib().m[heldList[i]].gen) {
                        poolAt = o.first + o.count;
                        again = true;
                        break;
                    }
                    o.on = false;
                    heldList.erase(heldList.begin() + i);
                }
            }
            if (wraps > 1) continue; // more than fits: this one is left out
            memcpy(s.p + at, n.v.p, n.v.n * sizeof(Vtx));
            VkBufferCopy r = { at, (VkDeviceSize)poolAt * sizeof(Vtx), n.v.n * sizeof(Vtx) };
            cp.push_back(r);
            at += n.v.n * sizeof(Vtx);
            h.first = poolAt;
            h.count = n.v.n;
            h.gen = lib().m[n.mesh].gen;
            h.on = true;
            heldList.push_back(n.mesh);
            poolAt += n.v.n;
            sent++;
        }
        if (!cp.empty()) now([&](VkCommandBuffer c) { vkCmdCopyBuffer(c, s.b, grown.b, (u32)cp.size(), cp.data()); });
        else VKC(vkDeviceWaitIdle(dev));
        freeBuf(s);
    }

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++)
            if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type");
        return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host, bool cached = false, bool onCard = false) {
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
        bool got = false;
        if (onCard) // read many times for each pixel: on the card itself, if the processor can write there
            for (u32 i = 0; i < mp.memoryTypeCount && !got; i++) {
                const VkMemoryPropertyFlags all = f | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
                if (!(r.memoryTypeBits >> i & 1) || (mp.memoryTypes[i].propertyFlags & all) != all || (mp.memoryTypes[i].propertyFlags & ~(all | VK_MEMORY_PROPERTY_HOST_CACHED_BIT))) continue;
                VkMemoryAllocateInfo a2 = ai;
                a2.memoryTypeIndex = i;
                got = vkAllocateMemory(dev, &a2, 0, &b.m) == VK_SUCCESS;
            }
        if (!got) VKC(vkAllocateMemory(dev, &ai, 0, &b.m));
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
        ci.extent = { (u32)w, (u32)h, 1 };
        ci.mipLevels = mips;
        ci.arrayLayers = 1;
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
        vi.subresourceRange = { asp, 0, (u32)mips, 0, 1 };
        VKC(vkCreateImageView(dev, &vi, 0, &m.v));
        return m;
    }
    void freeImg(Img& m) {
        if (m.i) {
            vkDestroyImageView(dev, m.v, 0);
            vkDestroyImage(dev, m.i, 0);
            vkFreeMemory(dev, m.m, 0);
        }
        memset(&m, 0, sizeof m);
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
        m.subresourceRange = { asp, 0, VK_REMAINING_MIP_LEVELS, 0, 1 };
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        d.imageMemoryBarrierCount = 1;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(c, &d);
    }
    // Record and run something now, on the spare set of buffers.
    template <class F> void now(F f) {
        VKC(vkDeviceWaitIdle(dev));
        VKC(vkResetCommandPool(dev, pool[FIF], 0));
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
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, data, (size_t)n);
        dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        now([&](VkCommandBuffer c) {
            VkBufferCopy r = { 0, 0, n };
            vkCmdCopyBuffer(c, s.b, dst.b, 1, &r);
        });
        freeBuf(s);
    }
    void fillImg(Img& m, const void* data, size_t bytes, const std::vector<VkBufferImageCopy>& regions) {
        Buf s = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, data, bytes);
        now([&](VkCommandBuffer c) {
            bar(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(c, s.b, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)regions.size(), regions.data());
            bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        freeBuf(s);
    }
    static VkBufferImageCopy region(VkDeviceSize at, int mip, int w, int h) {
        VkBufferImageCopy r = {};
        r.bufferOffset = at;
        r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)mip, 0, 1 };
        r.imageExtent = { (u32)w, (u32)h, 1 };
        return r;
    }

    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, bool scene, bool write, bool blend, int layout, int kind = 0) { // kind 1: into a picture in floats, 2: into a map of the sun's
        VkShaderModule m[2];
        VkPipelineShaderStageCreateInfo st[2] = {};
        const int stages = fs ? 2 : 1;
        for (int i = 0; i < stages; i++) {
            VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
            mi.codeSize = i ? fn : vn;
            mi.pCode = i ? fs : vs;
            VKC(vkCreateShaderModule(dev, &mi, 0, &m[i]));
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        static const VkVertexInputAttributeDescription AT[4][3] = {
            {},
            { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_SNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 } },
            { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 24 } },
            { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 8 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 20 } },
        };
        static const u32 STRIDE[4] = { 0, sizeof(Vtx), sizeof(FxV), sizeof(UiV) };
        VkVertexInputBindingDescription bd = { 0, STRIDE[layout], VK_VERTEX_INPUT_RATE_VERTEX };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (layout) {
            vi.vertexBindingDescriptionCount = 1;
            vi.pVertexBindingDescriptions = &bd;
            vi.vertexAttributeDescriptionCount = 3;
            vi.pVertexAttributeDescriptions = AT[layout];
        }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
        vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
        rs.lineWidth = 1;
        if (kind == 2) { // a little away from the sun, more where it is steep
            rs.depthBiasEnable = VK_TRUE;
            rs.depthBiasSlopeFactor = -1.2f;
        }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
        ds.depthTestEnable = scene;
        ds.depthWriteEnable = write;
        ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL; // 1 is at the eye, 0 is infinitely far
        VkPipelineColorBlendAttachmentState ba = {};
        ba.colorWriteMask = scene && blend ? 7 : 15; // how far away it is stays that of what lies behind
        if (blend) {
            ba.blendEnable = VK_TRUE;
            ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
            ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
        bs.attachmentCount = kind == 2 ? 0 : 1;
        bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
        dn.dynamicStateCount = 2;
        dn.pDynamicStates = dy;
        VkFormat cf = scene || kind == 1 ? SF : CF;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        ri.colorAttachmentCount = kind == 2 ? 0 : 1;
        ri.pColorAttachmentFormats = &cf;
        ri.depthAttachmentFormat = scene ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
        ci.pNext = &ri;
        ci.stageCount = stages;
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
        for (int i = 0; i < stages; i++) vkDestroyShaderModule(dev, m[i], 0);
        return p;
    }

    void init(HWND w, HINSTANCE hi, bool validate) { // w = 0: no window
        memset((void*)this, 0, sizeof *this);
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
        ai.pApplicationName = "ggscapes";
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
            if (!f13.dynamicRendering || !f13.synchronization2 || !f13.shaderDemoteToHelperInvocation) continue;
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
        f13.dynamicRendering = f13.synchronization2 = f13.maintenance4 = f13.shaderDemoteToHelperInvocation = VK_TRUE; // the last is for "discard"
        const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
        di.pNext = &f13;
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
        for (int i = 0; i < RES; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
            pi.queueFamilyIndex = qf;
            VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
            ca.commandPool = pool[i];
            ca.commandBufferCount = 1;
            VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            if (i == FIF) break;
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
            fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            VKC(vkCreateFence(dev, &fi, 0, &fence[i]));
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
            VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutBinding b[10] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VF, 0 },
                                              { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 },
                                              { 2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 },
                                              { 3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 },
                                              { 4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 },
                                              { 5, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 },
                                              { 6, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 },
                                              { 7, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 },
                                              { 8, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VF, 0 },
                                              { 9, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 10;
        dl.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding tb[2] = { { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VF, 0 } };
        dl.bindingCount = 2;
        dl.pBindings = tb;
        VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslTex));
        const u32 sets = RES * 5, passes = RES * 2 + 7; // the scene as you see it and as the sun does; renderlook.inc
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sets + passes }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, sets * 4 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sets * 5 + passes * 8 + 12 } };
        VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
        dp.maxSets = sets + passes + 6;
        dp.poolSizeCount = 3;
        dp.pPoolSizes = ps;
        VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        for (int i = 0; i < RES; i++) dsScene[i] = newSet(dslScene);
        view.ds = newSet(dslTex);
        thumb.ds = newSet(dslTex);
        dsUi = newSet(dslTex);
        plScene = newLayout(dslScene, sizeof(TileDraw));
        plPost = newLayout(dslTex, 128);
        plUi = newLayout(dslTex, 16);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        VKC(vkCreateSampler(dev, &sm, 0, &nearest));
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        VKC(vkCreateSampler(dev, &sm, 0, &linear));
        sm.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        sm.maxLod = 16;
        VKC(vkCreateSampler(dev, &sm, 0, &repeat));
#define SPV(n) shaderCode(n).p, shaderCode(n).bytes
        pSky = makePipe(SPV(SH_SKY_V), SPV(SH_SKY_F), plScene, true, false, false, 0);
        pGround = makePipe(SPV(SH_TERRAIN_V), SPV(SH_TERRAIN_F), plScene, true, true, false, 0);
        pBlocks = makePipe(SPV(SH_VOXEL_V), SPV(SH_VOXEL_F), plScene, true, true, false, 0);
        pBlockWater = makePipe(SPV(SH_VOXEL_V), SPV(SH_TERRAIN_F), plScene, true, true, false, 0);
        pClear = makePipe(SPV(SH_TERRAIN_V), SPV(SH_TERRAIN_F), plScene, true, false, true, 0);
        pBlockClear = makePipe(SPV(SH_VOXEL_V), SPV(SH_TERRAIN_F), plScene, true, false, true, 0);
        pMesh = makePipe(SPV(SH_MESH_V), SPV(SH_MESH_F), plScene, true, true, false, 1);
        pFx = makePipe(SPV(SH_FX_V), SPV(SH_FX_F), plScene, true, false, true, 2);
        pPost = makePipe(SPV(SH_POST_V), SPV(SH_POST_F), plPost, false, false, false, 0);
        pPlanet = makePipe(SPV(SH_PLANET_V), SPV(SH_PLANET_F), plScene, true, true, false, 0);
        pUi = makePipe(SPV(SH_UI_V), SPV(SH_UI_F), plUi, false, false, true, 3);
#undef SPV
        for (int i = 0; i < RES; i++) {
            ubo[i] = makeBuf(sizeof(Ubo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
            instb[i] = makeBuf(MAX_INST * sizeof(Inst), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, false, true);
            dyn[i] = makeBuf(DYN, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
        }
        upload(verts, lib().v.data(), lib().v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        extra = makeBuf(MAX_EXTRA * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
        grown = makeBuf((VkDeviceSize)POOL * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        std::vector<u32> ix;
        ix.reserve(GN * GN * 6);
        for (int z = 0; z < GN; z++)
            for (int x = 0; x < GN; x++) {
                u32 a = z * GW + x, t[6] = { a, a + 1, a + GW, a + 1, a + GW + 1, a + GW };
                ix.insert(ix.end(), t, t + 6);
            }
        nIndex = (u32)ix.size();
        upload(index, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        ix.clear();
        for (int z = 0; z < SIDE - 1; z++)
            for (int x = 0; x < SIDE - 1; x++) {
                u32 a = z * SIDE + x, t[6] = { a, a + 1, a + SIDE, a + 1, a + SIDE + 1, a + SIDE };
                ix.insert(ix.end(), t, t + 6);
            }
        upload(square, ix.data(), ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        const u32 none[4] = { 1, 1, 4, 0 };
        upload(rivers, none, sizeof none, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        heights = makeBuf((VkDeviceSize)SLOTS * 2 * GW * GW * sizeof(GroundV), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); // the second half: roofs of caves
        caves = makeBuf((VkDeviceSize)SLOTS * INFO, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true, false, true);
        atlas = makeImg(ATLAS_W, ATLAS_H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        now([&](VkCommandBuffer c) {
            VkClearColorValue k = { { .16f, .20f, .22f, 1 } };
            VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            bar(c, atlas.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdClearColorImage(c, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &k, 1, &r);
            bar(c, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        float grey[12] = { .2f, .2f, .2f, .2f, .2f, .2f, .2f, .2f, .2f, .2f, .2f, .2f };
        const std::vector<u8> dot(4, 100);
        for (Img& e : earth) e = makeMap(dot, 1, 1);
        lookInit();
        setHdr(2, 2, grey);
    }
    template <class P> Img makeMap(const std::vector<P>& rgba, int w, int h) { // with ever smaller ones for further away
        std::vector<P> px = rgba;
        std::vector<VkBufferImageCopy> regs;
        px.reserve(px.size() * 4 / 3 + 64);
        size_t at = 0;
        int mw = w, mh = h;
        for (;;) {
            regs.push_back(region(at * sizeof(P), (int)regs.size(), mw, mh));
            if (mw == 1 && mh == 1) break;
            const int nw = tmax(1, mw / 2), nh = tmax(1, mh / 2);
            const size_t to = px.size();
            px.resize(to + (size_t)nw * nh * 4);
            for (int y = 0; y < nh; y++) {
                const P *a = &px[at + (size_t)tmin(y * 2, mh - 1) * mw * 4], *b = &px[at + (size_t)tmin(y * 2 + 1, mh - 1) * mw * 4];
                P* o = &px[to + (size_t)y * nw * 4];
                for (int x = 0; x < nw; x++) {
                    const int i = tmin(x * 2, mw - 1) * 4, j = tmin(x * 2 + 1, mw - 1) * 4;
                    for (int k = 0; k < 4; k++) o[x * 4 + k] = (P)((a[i + k] + a[j + k] + b[i + k] + b[j + k] + 2) / 4);
                }
            }
            at = to, mw = nw, mh = nh;
        }
        if (sizeof(P) == 2)
            for (P& x : px) x = (P)toHalf(x / (256.0f * 255));
        Img m = makeImg(w, h, sizeof(P) == 2 ? SF : CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, (int)regs.size());
        fillImg(m, px.data(), px.size() * sizeof(P), regs);
        return m;
    }
    void setEarth() {
        const EarthMaps& e = earthMaps();
        VKC(vkDeviceWaitIdle(dev));
        for (int i = 0; i < 2; i++) freeImg(earth[i]);
        earth[0] = makeMap(e.look, e.w, e.h);
        earth[1] = makeMap(e.lay, e.w2, e.h2);
        earthOn = true;
        sceneSets();
    }
    void setFine() { // coasts and rivers for the Earth, 1 to 1,000
        const EarthFine& e = earthFine();
        VKC(vkDeviceWaitIdle(dev));
        std::vector<u8> px((size_t)e.w * e.h);
        px.reserve(px.size() * 4 / 3 + 64);
        for (int y = 0; y < e.h; y++) { // a little blurred, or the coast would go up and down in steps
            const size_t row = e.w / 8;
            const u8 *a = &e.bits[tmax(0, y - 1) * row], *b = &e.bits[y * row], *c = &e.bits[tmin(e.h - 1, y + 1) * row];
            auto col = [&](int x) { return (a[x / 8] >> (x & 7) & 1) + 6 * (b[x / 8] >> (x & 7) & 1) + (c[x / 8] >> (x & 7) & 1); };
            int l = col(e.w - 1), m = col(0);
            for (int x = 0; x < e.w; x++) {
                const int n = col(x + 1 < e.w ? x + 1 : 0);
                px[(size_t)y * e.w + x] = (u8)(((l + 6 * m + n) * 255 + 32) / 64);
                l = m, m = n;
            }
        }
        std::vector<VkBufferImageCopy> regs;
        size_t at = 0;
        for (int w = e.w, h = e.h;;) {
            regs.push_back(region(at, (int)regs.size(), w, h));
            if (w == 1 && h == 1) break;
            const int nw = tmax(1, w / 2), nh = tmax(1, h / 2);
            size_t to = (px.size() + 3) & ~(size_t)3; // where a picture starts has to be a multiple of 4
            px.resize(to + (size_t)nw * nh);
            for (int y = 0; y < nh; y++) {
                const u8 *a = &px[at + (size_t)tmin(y * 2, h - 1) * w], *b = &px[at + (size_t)tmin(y * 2 + 1, h - 1) * w];
                for (int x = 0; x < nw; x++) {
                    const int i = tmin(x * 2, w - 1), j = tmin(x * 2 + 1, w - 1);
                    px[to + (size_t)y * nw + x] = (u8)((a[i] + a[j] + b[i] + b[j] + 2) / 4);
                }
            }
            at = to, w = nw, h = nh;
        }
        freeImg(earth[2]);
        earth[2] = makeImg(e.w, e.h, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, (int)regs.size());
        fillImg(earth[2], px.data(), px.size(), regs);
        freeBuf(rivers);
        upload(rivers, e.riv.data(), e.riv.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        fineOn = true;
        sceneSets();
    }
    VkDescriptorSet newSet(VkDescriptorSetLayout l) {
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        da.descriptorPool = dpool;
        da.descriptorSetCount = 1;
        da.pSetLayouts = &l;
        VkDescriptorSet s;
        VKC(vkAllocateDescriptorSets(dev, &da, &s));
        return s;
    }
    VkPipelineLayout newLayout(VkDescriptorSetLayout l, u32 push) {
        VkPushConstantRange r = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, push };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        li.setLayoutCount = 1;
        li.pSetLayouts = &l;
        li.pushConstantRangeCount = 1;
        li.pPushConstantRanges = &r;
        VkPipelineLayout p;
        VKC(vkCreatePipelineLayout(dev, &li, 0, &p));
        return p;
    }
    void setTex(VkDescriptorSet s, int binding, VkImageView v, VkSampler smp) {
        VkDescriptorImageInfo ii = { smp, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = s;
        w.dstBinding = binding;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &ii;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
    }
    void sceneSets() {
        for (int i = 0; i < RES; i++) {
            VkDescriptorBufferInfo bi[5] = { { ubo[i].b, 0, VK_WHOLE_SIZE }, { instb[i].b, 0, VK_WHOLE_SIZE }, { heights.b, 0, VK_WHOLE_SIZE }, { caves.b, 0, VK_WHOLE_SIZE }, { rivers.b, 0, VK_WHOLE_SIZE } };
            for (int k = 0; k < 5; k++) {
                VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
                w.dstSet = dsScene[i];
                w.dstBinding = k < 3 ? k : k == 3 ? 4 : 8;
                w.descriptorCount = 1;
                w.descriptorType = k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
                w.pBufferInfo = &bi[k];
                vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
            }
            setTex(dsScene[i], 3, hdr.v, repeat);
            for (int k = 0; k < 3; k++) setTex(dsScene[i], 5 + k, earth[k].v, repeat);
            setTex(dsScene[i], 9, sunMap.v, compare);
            for (int j = 0; j < 4; j++) { // the same as the sun sees it
                bi[0] = { castUbo[i].b, uboStep() * j, sizeof(Ubo) };
                bi[1] = { castInst[i].b, 0, VK_WHOLE_SIZE };
                for (int k = 0; k < 5; k++) {
                    VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
                    w.dstSet = dsCast[i][j];
                    w.dstBinding = k < 3 ? k : k == 3 ? 4 : 8;
                    w.descriptorCount = 1;
                    w.descriptorType = k ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
                    w.pBufferInfo = &bi[k];
                    vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
                }
                setTex(dsCast[i][j], 3, hdr.v, repeat);
                for (int k = 0; k < 3; k++) setTex(dsCast[i][j], 5 + k, earth[k].v, repeat);
                setTex(dsCast[i][j], 9, sunMap.v, compare);
            }
        }
    }
    void setSlot(int s, const GroundV* g) { memcpy(heights.p + (size_t)s * GW * GW * sizeof(GroundV), g, GW * GW * sizeof(GroundV)); }
    void setSlot(int s, const TileData& d) { // corners of a smooth ground, or columns of blocks
        if (d.col.empty()) setSlot(s, d.gpu.data());
        else memcpy(heights.p + (size_t)s * GW * GW * sizeof(GroundV), d.col.data(), d.col.size() * 4); // 1 m blocks still fit
        if (d.roof.empty()) return;
        if (d.roofCol.empty()) setSlot(SLOTS + s, d.roofGpu.data());
        else memcpy(heights.p + (size_t)(SLOTS + s) * GW * GW * sizeof(GroundV), d.roofCol.data(), d.roofCol.size() * 4);
    }
    void setCave(int s, const std::vector<u32>& k) { memcpy(caves.p + (size_t)s * INFO, k.data(), INFO); }
    void setExtra(const std::vector<Vtx>& v) {
        VKC(vkDeviceWaitIdle(dev));
        extraN = tmin((u32)v.size(), MAX_EXTRA);
        if (extraN) memcpy(extra.p, v.data(), extraN * sizeof(Vtx));
    }
    void setFont(int w, int h, const u8* px) {
        VKC(vkDeviceWaitIdle(dev));
        freeImg(font);
        font = makeImg(w, h, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        fillImg(font, px, (size_t)w * h, { region(0, 0, w, h) });
        setTex(dsUi, 0, font.v, nearest);
        setTex(dsUi, 1, atlas.v, linear);
    }
    void setHdr(const HdrChain& c) {
        VKC(vkDeviceWaitIdle(dev));
        freeImg(hdr);
        std::vector<VkBufferImageCopy> regs;
        for (size_t i = 0, mw = c.w, mh = c.h; i < c.at.size(); i++, mw = tmax((size_t)1, mw / 2), mh = tmax((size_t)1, mh / 2)) regs.push_back(region(c.at[i] * 2, (int)i, (int)mw, (int)mh));
        hdr = makeImg(c.w, c.h, SF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, (int)regs.size());
        fillImg(hdr, c.px.data(), c.px.size() * 2, regs);
        hdrMips = tmax(0.0f, regs.size() - 4.0f);
        sceneSets();
    }
    void setHdr(int w, int h, const float* rgb) {
        HdrChain c;
        c.make(w, h, rgb);
        setHdr(c);
    }
    void sizeTarget(Target& t, int w, int h) {
        if (t.w == w && t.h == h) return;
        VKC(vkDeviceWaitIdle(dev));
        freeImg(t.color);
        freeImg(t.depth);
        t.w = w;
        t.h = h;
        t.color = makeImg(w, h, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        t.depth = makeImg(w, h, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        t.gen++;
        if (t.ds) {
            setTex(t.ds, 0, t.color.v, nearest);
            setTex(t.ds, 1, t.color.v, nearest);
        }
    }
    void sizeWindow(int w, int h) {
        if (final_.i && W == w && H == h) return;
        VKC(vkDeviceWaitIdle(dev));
        W = w;
        H = h;
        freeImg(final_);
        freeBuf(readback);
        final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true);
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

    void fillUbo(int res, const FrameDesc& f, int h) {
        Ubo u;
        memset(&u, 0, sizeof u);
        const ViewDesc& d = f.view;
        const float ZN = .15f;
        const float *r = &d.r.x, *up = &d.u.x, *fw = &d.f.x;
        for (int c = 0; c < 3; c++) {
            u.vp[c * 4 + 0] = r[c] / d.tx + jit[0] * fw[c];
            u.vp[c * 4 + 1] = -up[c] / d.ty + jit[1] * fw[c];
            u.vp[c * 4 + 3] = fw[c];
        }
        u.vp[14] = ZN;
        auto put = [](float* o, vec3 a, float w) {
            o[0] = a.x;
            o[1] = a.y;
            o[2] = a.z;
            o[3] = w;
        };
        put(u.cam, d.cam, f.time);
        put(u.right, d.r, d.tx);
        put(u.up, d.u, d.ty);
        put(u.fwd, d.f, f.equirect ? 1.0f : f.bright ? 2.0f : 0.0f);
        put(u.env, V(f.haze, f.base, f.cloudLow), f.side);
        for (int i = 0; i < 10; i++) put(u.pal[i], f.pal[i], i ? 0 : f.night);
        put(u.sun, f.sun, f.sunPower);
        put(u.sky, V(f.below, f.above, f.cloudAmount), f.cloudHigh);
        put(u.hdr, V(f.hdr, f.hdrTurn, f.hdrExposure), hdrMips);
        put(u.surf, V((float)f.surf.shape, f.surf.side, f.surf.rho), f.surf.base);
        put(u.misc, V(f.wind, 2 * d.ty / h, f.ledge), f.stars ? 1.0f : f.roundStars ? .25f : 0.0f);
        put(u.walk, V(f.walkX, 0, f.walkZ), f.eclipse);
        put(u.bodies, V((float)f.nOrb, f.sunSize, f.sunStrength), (float)f.nLight);
        memcpy(u.orb, f.orb, sizeof u.orb[0] * f.nOrb);
        memcpy(u.wx, f.wx, sizeof u.wx);
        memcpy(u.cave, f.cave, sizeof u.cave);
        memcpy(u.sea, f.sea, sizeof u.sea);
        memcpy(u.slots, f.slots, sizeof u.slots);
        memcpy(u.st, f.st, sizeof u.st);
        memcpy(u.rock, f.rock, sizeof u.rock);
        if (f.globe.on) memcpy(u.globe, f.globe.v, sizeof u.globe);
        for (const FrameDesc::Mark& m : f.marks) {
            int no = 0;
            for (const FrameDesc::Mark& o : f.marks) no += o.d2 < m.d2 || (o.d2 == m.d2 && &o < &m);
            if (no < MARKS) memcpy(u.mark[no * 4 + 1], m.v, sizeof m.v);
        }
        u.mark[0][0] = (float)tmin((int)f.marks.size(), (int)MARKS);
        if (f.lk.on) {
            const float* K = f.lk.v;
            put(u.lk, V(K[LK_DETAIL], K[LK_ROOTS], K[LK_LEAVES]), K[LK_SHORE]);
            if (f.lk.taa) u.misc[1] *= .7f; // several frames together show more than one of them
            put(u.lk2, V(f.surf.shape < 0 ? K[LK_WATER] : 0, f.shade, K[LK_SOFT]), 0);
            if (f.casts()) {
                put(u.shX, f.sunX, 0);
                put(u.shY, f.sunY, 0);
                put(u.shL, f.sunL, 0);
                memcpy(u.shD, f.sunD, sizeof u.shD);
                memcpy(u.shC, f.sunC, sizeof u.shC);
            }
        }
        memcpy(ubo[res].p, &u, sizeof u);
        last = u;
    }
    static void begin(VkCommandBuffer c, VkImageView col, VkImageView dep, int w, int h, bool keep) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca;
        ca.imageView = col;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = keep ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = dep;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
        ri.renderArea.extent = { (u32)w, (u32)h };
        ri.layerCount = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments = &ca;
        if (dep) ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        port(c, 0, 0, w, h);
    }
    static void port(VkCommandBuffer c, int x, int y, int w, int h) {
        VkViewport vp = { (float)x, (float)y, (float)w, (float)h, 0, 1 };
        VkRect2D sr = { { x, y }, { (u32)w, (u32)h } };
        vkCmdSetViewport(c, 0, 1, &vp);
        vkCmdSetScissor(c, 0, 1, &sr);
    }
    static const VkShaderStageFlags PC = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    // Returns how much of the frame's vertex buffer it used.
    VkDeviceSize scene(VkCommandBuffer c, int res, const FrameDesc& f, Target& t) {
        fillUbo(res, f, t.h);
        if (f.casts()) shadows(c, res, f);
        stamp(c, res, 1);
        bar(c, t.color.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        bar(c, t.depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
        begin(c, t.color.v, t.depth.v, t.w, t.h, false);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[res], 0, 0);
        VkDeviceSize zero = 0;
        Inst* ip = (Inst*)instb[res].p;
        u32 at = 0;
        drawnTris = 0;
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh);
        vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
        bool onPool = false;
        for (size_t m = 0; m <= f.inst.size(); m++) {
            bool own = m == f.inst.size(); // the plinth comes last
            const std::vector<Inst>& in = own ? f.plinth : f.inst[m];
            u32 n = tmin((u32)in.size(), MAX_INST - at);
            if (!n) continue;
            u32 count = own ? extraN : lib().m[m].count, first = own ? 0 : lib().m[m].first;
            if (!own && lib().m[m].grown) {
                if (m >= held.size() || !held[m].on) continue;
                count = held[m].count;
                first = held[m].first;
                if (!onPool) vkCmdBindVertexBuffers(c, 0, 1, &grown.b, &zero);
                onPool = true;
            }
            if (!count) continue;
            if (own) vkCmdBindVertexBuffers(c, 0, 1, &extra.b, &zero);
            memcpy((void*)(ip + at), in.data(), n * sizeof(Inst));
            vkCmdDraw(c, count, n, first, at);
            at += n;
            drawnTris += count / 3 * n;
        }
        if (f.globe.on) {
            const u32 n = tmin((u32)f.globe.sq.size(), MAX_INST - at);
            if (n) {
                memcpy((void*)(ip + at), f.globe.sq.data(), n * sizeof(Inst));
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPlanet);
                vkCmdBindIndexBuffer(c, square.b, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(c, SQUARE, n, 0, 0, at);
                at += n;
                drawnTris += SQUARE / 3 * n;
            }
        }
        drawnInst = at;
        vkCmdBindIndexBuffer(c, index.b, 0, VK_INDEX_TYPE_UINT32);
        for (int pass = 0; pass < 2; pass++) { // clear water comes after everything it lies over
        VkPipeline on = VK_NULL_HANDLE;
        for (size_t i = 0; i < f.tiles.size(); i++) {
            const TileDraw& d = f.tiles[i];
            const bool clear = d.water[3] > 3.5f, sheet = d.water[3] > .5f && d.water[3] < 2.5f;
            if (clear != (pass == 1)) continue;
            VkPipeline want = clear ? (d.off[1] <= 0 ? pClear : pBlockClear) : d.off[1] <= 0 ? pGround : sheet ? pBlockWater : pBlocks;
            if (want != on) vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, on = want);
            vkCmdPushConstants(c, plScene, PC, 0, sizeof d, &d);
            if (d.off[1] > 0) {
                const u32 n = (u32)(TILE / d.off[1] + .5f), per = (n / 8) * (n / 8) * 18;
                const u64 in = f.seen[i];
                for (u32 a = 0; a < 64; a++) {
                    u32 k = 0;
                    while (a + k < 64 && in >> (a + k) & 1) k++;
                    if (!k) continue;
                    vkCmdDraw(c, per * k, 1, per * a, 0);
                    drawnTris += per * k / 3;
                    a += k;
                }
                if (!clear && !sheet && d.cut[3] < .5f) vkCmdDraw(c, n * 12, 1, per * 64, 0);
                continue;
            }
            vkCmdDrawIndexed(c, nIndex, 1, 0, 0, 0);
            drawnTris += nIndex / 3;
        }
        if (pass) break;
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky);
        vkCmdDraw(c, 3, 1, 0, 0);
        }
        VkDeviceSize nb = f.fx.size() * sizeof(FxV);
        if (nb > DYN / 2) nb = 0;
        if (nb) {
            memcpy(dyn[res].p, f.fx.data(), (size_t)nb);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFx);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[res].b, &zero);
            vkCmdDraw(c, (u32)f.fx.size(), 1, 0, 0);
        }
        vkCmdEndRendering(c);
        bar(c, t.color.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        return nb;
    }
    void post(VkCommandBuffer c, const FrameDesc& f, Target& t, int x, int y, int w, int h, bool pixels, VkDescriptorSet ds = VK_NULL_HANDLE) {
        port(c, x, y, w, h);
        float pc[32] = { (float)x, (float)y, (float)t.w, (float)t.h, t.w / (float)w, pixels ? 1.0f : 0.0f, (float)h, f.st[2][1] };
        if (t.w == w * 2) pc[4] = 2;
        memcpy(pc + 8, f.px, sizeof f.px);
        if (f.shine > pc[23]) pc[23] = f.shine;
        pc[24] = f.time;
        pc[25] = (float)w;
        if (f.lk.on) pc[28] = (float)f.lk.curve, pc[29] = powf(2, f.lk.v[LK_EXPOSURE]), pc[30] = f.lk.v[LK_RANGE], pc[31] = f.lk.v[LK_CONTRAST];
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, ds ? &ds : &t.ds, 0, 0);
        vkCmdPushConstants(c, plPost, PC, 0, sizeof pc, pc);
        vkCmdDraw(c, 3, 1, 0, 0);
    }
    void record(VkCommandBuffer c, int res, const FrameDesc* f, const std::vector<UiV>& ui, int x, int y, int w, int h, bool pixels) {
        const bool look = f && f->lk.on;
        jit[0] = jit[1] = 0;
        if (look) {
            sizeLook(f->lk.taa);
            jitter(*f);
        }
        if (!look || !f->lk.taa) histN = 0;
        vkCmdResetQueryPool(c, times, res * TIMES, TIMES);
        timing = f != 0;
        stamp(c, res, 0);
        VkDeviceSize at = f ? scene(c, res, *f, view) : 0;
        stamp(c, res, 2);
        const VkDescriptorSet done = look ? looks(c, res, *f) : VK_NULL_HANDLE;
        stamp(c, res, 3);
        jit[0] = jit[1] = 0;
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        begin(c, final_.v, 0, W, H, false);
        if (f) post(c, *f, view, x, y, w, h, pixels, done);
        VkDeviceSize nb = ui.size() * sizeof(UiV);
        if (nb && at + nb <= DYN) {
            memcpy(dyn[res].p + at, ui.data(), (size_t)nb);
            port(c, 0, 0, W, H);
            float r[4] = { (float)W, (float)H, 0, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plUi, 0, 1, &dsUi, 0, 0);
            vkCmdPushConstants(c, plUi, PC, 0, 16, r);
            vkCmdBindVertexBuffers(c, 0, 1, &dyn[res].b, &at);
            vkCmdDraw(c, (u32)ui.size(), 1, 0, 0);
        }
        vkCmdEndRendering(c);
        stamp(c, res, 4);
        timed[res] = timing;
        timing = false;
        bar(c, final_.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    }
    void draw(const FrameDesc* f, const std::vector<UiV>& ui, int x, int y, int w, int h, bool pixels) {
        if (f) fetch(*f);
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        u32 im = 0;
        VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) {
            dirty = true;
            return;
        }
        if (r != VK_SUBOPTIMAL_KHR) VKC(r);
        readTimes(fr);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0));
        VkCommandBuffer c = cb[fr];
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        VKC(vkBeginCommandBuffer(c, &bi));
        record(c, fr, f, ui, x, y, w, h, pixels);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit b = {};
        b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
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
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR)
            dirty = true;
        else
            VKC(r);
        fr = (fr + 1) % FIF;
    }
    // The whole window as bytes (rgba), without showing it.
    const u8* grab(const FrameDesc* f, const std::vector<UiV>& ui, int x, int y, int w, int h, bool pixels, bool still = true) { // still: as good as it gets once nothing moves any more
        if (f) fetch(*f);
        if (f && f->lk.on && f->lk.taa && still)
            for (int i = 0; i < 24; i++) now([&](VkCommandBuffer c) { record(c, FIF, f, ui, x, y, w, h, pixels); });
        now([&](VkCommandBuffer c) {
            record(c, FIF, f, ui, x, y, w, h, pixels);
            VkBufferImageCopy r = region(0, 0, W, H);
            vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &r);
        });
        readTimes(FIF);
        return readback.p;
    }
    void putAtlas(int x, int y, int w, int h, int across, int n, const u8* rgba) { // n pictures of w x h, one after the other
        Buf s = makeBuf((VkDeviceSize)w * h * 4 * n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        memcpy(s.p, rgba, (size_t)w * h * 4 * n);
        std::vector<VkBufferImageCopy> r;
        for (int i = 0; i < n; i++) {
            r.push_back(region((VkDeviceSize)w * h * 4 * i, 0, w, h));
            r.back().imageOffset = { x + i % across * w, y + i / across * h, 0 };
        }
        now([&](VkCommandBuffer c) {
            bar(c, atlas.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(c, s.b, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)r.size(), r.data());
            bar(c, atlas.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        freeBuf(s);
    }
    void drawThumb(const FrameDesc& f, int x, int y, int w, int h) {
        sizeTarget(thumb, w * 2, h * 2);
        fetch(f);
        now([&](VkCommandBuffer c) {
            scene(c, FIF, f, thumb);
            bar(c, atlas.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            begin(c, atlas.v, 0, ATLAS_W, ATLAS_H, true);
            post(c, f, thumb, x, y, w, h, false);
            vkCmdEndRendering(c);
            bar(c, atlas.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
    }
    // The scene at any size as floats, r g b, before it is squeezed into a screen's range.
    void drawFloat(const FrameDesc& f, int w, int h, std::vector<float>& rgb) {
        rgb.resize((size_t)w * h * 3);
        drawHalf(f, w, h, [&](const u16* p) {
            for (size_t i = 0; i < (size_t)w * h; i++)
                for (int k = 0; k < 3; k++) rgb[i * 3 + k] = fromHalf(p[i * 4 + k]);
        });
    }
    template <class F> void drawHalf(const FrameDesc& f, int w, int h, F got) { // got: rgba, half floats
        Target t;
        memset(&t, 0, sizeof t);
        sizeTarget(t, w, h);
        fetch(f);
        Buf b =makeBuf((VkDeviceSize)w * h * 8, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true);
        now([&](VkCommandBuffer c) {
            scene(c, FIF, f, t);
            bar(c, t.color.i, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy r = region(0, 0, w, h);
            vkCmdCopyImageToBuffer(c, t.color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b.b, 1, &r);
        });
        got((const u16*)b.p);
        freeBuf(b);
        freeImg(t.color);
        freeImg(t.depth);
    }
};
