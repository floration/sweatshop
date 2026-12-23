// harness.cpp - part of the self-test, and an example of using exported effects: it knows nothing of ggshaders, only the exported headers.
// Draws them without a window, writes pictures, and compares with what the program itself had drawn.
#define VK_NO_PROTOTYPES
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include "campfire/campfire.h"
#include "lava_ball/lava_ball.h"
#include "rain_on_glass/rain_on_glass.h"
#include "scan_pulse/scan_pulse.h"
#include "light_trails/light_trails.h"
#include "sunset/sunset.h"

static int g_bad;
static void die(const char* s) {
    printf("harness: %s\n", s);
    exit(1);
}
#define VKC(e) \
    if ((e) < 0) die(#e)
#define FN(X)                                                                                                                                                \
    X(vkGetDeviceQueue) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkQueueSubmit2) X(vkDeviceWaitIdle) \
    X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkBindImageMemory) X(vkCreateImageView) X(vkCreateBuffer)                          \
    X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCmdPipelineBarrier2) X(vkCmdBeginRendering) X(vkCmdEndRendering)                \
    X(vkCmdCopyImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBufferToImage) X(vkCmdBindVertexBuffers) X(vkResetCommandPool)
#define X(n) static PFN_##n n;
FN(X)
#undef X
static VkDevice dev;
static VkPhysicalDeviceMemoryProperties mp;
static VkBool32 VKAPI_CALL debug(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (g_bad++ < 6) printf("[validation] %s\n", d->pMessage);
    return 0;
}
static uint32_t kind(uint32_t bits, VkMemoryPropertyFlags f) {
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
        if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
    die("no memory");
    return 0;
}
struct Img {
    VkImage i;
    VkImageView v;
};
static Img image(int w, int h, VkFormat f, VkImageUsageFlags u, VkImageAspectFlags a = VK_IMAGE_ASPECT_COLOR_BIT) {
    Img m;
    VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = f;
    ci.extent = { (uint32_t)w, (uint32_t)h, 1 };
    ci.mipLevels = ci.arrayLayers = 1;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.usage = u;
    VKC(vkCreateImage(dev, &ci, 0, &m.i));
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(dev, m.i, &r);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, r.size, kind(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
    VkDeviceMemory mem;
    VKC(vkAllocateMemory(dev, &ai, 0, &mem));
    VKC(vkBindImageMemory(dev, m.i, mem, 0));
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    vi.image = m.i;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = f;
    vi.subresourceRange = { a, 0, 1, 0, 1 };
    VKC(vkCreateImageView(dev, &vi, 0, &m.v));
    return m;
}
static VkBuffer buffer(size_t n, VkBufferUsageFlags u, void** p) {
    VkBuffer b;
    VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    ci.size = n;
    ci.usage = u;
    VKC(vkCreateBuffer(dev, &ci, 0, &b));
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(dev, b, &r);
    VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, r.size, kind(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) };
    VkDeviceMemory mem;
    VKC(vkAllocateMemory(dev, &ai, 0, &mem));
    VKC(vkBindBufferMemory(dev, b, mem, 0));
    VKC(vkMapMemory(dev, mem, 0, VK_WHOLE_SIZE, 0, p));
    return b;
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
static void begin(VkCommandBuffer c, VkImageView col, VkImageView dep, int w, int h, bool keep) {
    VkRenderingAttachmentInfo a = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, z = a;
    a.imageView = col;
    a.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    a.loadOp = keep ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    z.imageView = dep;
    z.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    z.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; // to 0, which is far away
    z.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    VkRenderingInfo r = { VK_STRUCTURE_TYPE_RENDERING_INFO };
    r.renderArea.extent = { (uint32_t)w, (uint32_t)h };
    r.layerCount = r.colorAttachmentCount = 1;
    r.pColorAttachments = &a;
    if (dep) r.pDepthAttachment = &z;
    vkCmdBeginRendering(c, &r);
}
static float half(uint16_t h) {
    int e = h >> 10 & 31;
    float m = (h & 1023) / 1024.0f, v = e ? ldexpf(1 + m, e - 15) : ldexpf(m, -14);
    return h & 0x8000 ? -v : v;
}
static uint16_t toHalf(float f) { // 0 to 1 is all that is needed here
    if (f < 1e-4f) return 0;
    int e;
    float m = frexpf(f, &e);
    return (uint16_t)((e + 14) << 10 | ((int)(m * 2048) & 1023));
}
struct Ref { // what the program left behind for comparing
    int w, h, warm;
    float dt;
    ggfx::Frame f;
};

int main() {
    HMODULE dll = LoadLibraryA("vulkan-1.dll");
    if (!dll) die("no vulkan-1.dll");
    PFN_vkGetInstanceProcAddr gip = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
    ai.apiVersion = VK_API_VERSION_1_3;
    const char *lay = "VK_LAYER_KHRONOS_validation", *ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    VkInstanceCreateInfo ii = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
    ii.pApplicationInfo = &ai;
    ii.enabledLayerCount = ii.enabledExtensionCount = 1;
    ii.ppEnabledLayerNames = &lay;
    ii.ppEnabledExtensionNames = &ext;
    VkInstance inst;
    PFN_vkCreateInstance ci = (PFN_vkCreateInstance)gip(0, "vkCreateInstance");
    if (ci(&ii, 0, &inst)) {
        ii.enabledLayerCount = ii.enabledExtensionCount = 0;
        VKC(ci(&ii, 0, &inst));
        printf("harness: no validation layer\n");
    } else {
        VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
        d.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        d.messageType = 7;
        d.pfnUserCallback = debug;
        VkDebugUtilsMessengerEXT m;
        ((PFN_vkCreateDebugUtilsMessengerEXT)gip(inst, "vkCreateDebugUtilsMessengerEXT"))(inst, &d, 0, &m);
    }
    uint32_t n = 1;
    VkPhysicalDevice pd = 0;
    ((PFN_vkEnumeratePhysicalDevices)gip(inst, "vkEnumeratePhysicalDevices"))(inst, &n, &pd);
    if (!pd) die("no graphics card");
    ((PFN_vkGetPhysicalDeviceMemoryProperties)gip(inst, "vkGetPhysicalDeviceMemoryProperties"))(pd, &mp);
    float one = 1;
    VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
    qi.queueCount = 1;
    qi.pQueuePriorities = &one;
    VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
    f13.dynamicRendering = f13.synchronization2 = VK_TRUE;
    VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
    di.pNext = &f13;
    di.queueCreateInfoCount = 1;
    di.pQueueCreateInfos = &qi;
    VKC(((PFN_vkCreateDevice)gip(inst, "vkCreateDevice"))(pd, &di, 0, &dev));
    PFN_vkGetDeviceProcAddr gdp = (PFN_vkGetDeviceProcAddr)gip(inst, "vkGetDeviceProcAddr");
#define X(f) f = (PFN_##f)gdp(dev, #f);
    FN(X)
#undef X
    VkQueue q;
    vkGetDeviceQueue(dev, 0, 0, &q);
    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    VkCommandPool pool;
    VKC(vkCreateCommandPool(dev, &pi, 0, &pool));
    VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    ca.commandPool = pool;
    ca.commandBufferCount = 1;
    VkCommandBuffer c;
    VKC(vkAllocateCommandBuffers(dev, &ca, &c));

    const int W = 480, H = 300;
    const VkImageUsageFlags U = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    Img world = image(W, H, VK_FORMAT_R16G16B16A16_SFLOAT, U), out = image(W, H, VK_FORMAT_R16G16B16A16_SFLOAT, U), dist = image(W, H, VK_FORMAT_R32_SFLOAT, U);
    Img depth = image(W, H, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    uint16_t *rb, *bg;
    float *vb, *ds;
    VkBuffer back = buffer((size_t)W * H * 8, VK_BUFFER_USAGE_TRANSFER_DST_BIT, (void**)&rb), backdrop = buffer((size_t)W * H * 8, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, (void**)&bg),
             dists = buffer((size_t)W * H * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, (void**)&ds);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) { // something for screen effects to look at: a checkered floor, 0.8 m below the eye
            float py = 0.5f - (y + .5f) / H, px = (x + .5f - W * .5f) / H, z = py < -.02f ? .8f / -py : 1e4f;
            bool k = z < 1e4f && (((int)floorf(px * z * 2 + 1000) + (int)floorf(z)) & 1);
            uint16_t* o = bg + (y * W + x) * 4;
            o[0] = toHalf(z >= 1e4f ? .35f : k ? .75f : .2f);
            o[1] = toHalf(z >= 1e4f ? .45f : k ? .7f : .22f);
            o[2] = toHalf(z >= 1e4f ? .6f : k ? .6f : .25f);
            o[3] = toHalf(1);
            ds[y * W + x] = z;
        }
    const int NU = 160, NV = 100, VN = NU * NV * 6;
    VkBuffer ball = buffer((size_t)VN * 32, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, (void**)&vb);
    float* o = vb;
    static const int CX[6] = { 0, 1, 1, 0, 1, 0 }, CY[6] = { 0, 0, 1, 0, 1, 1 };
    for (int j = 0; j < NV; j++)
        for (int i = 0; i < NU; i++)
            for (int k = 0; k < 6; k++) {
                float u = (i + CX[k]) / (float)NU, w = (j + CY[k]) / (float)NV, a = u * 6.2831853f, b = w * 3.14159265f;
                float p[3] = { -cosf(a) * sinf(b), -cosf(b), sinf(a) * sinf(b) };
                for (int s = 0; s < 6; s++) *o++ = p[s % 3];
                *o++ = u;
                *o++ = 1 - w;
            }

    ggfx::Setup s;
    s.instance = inst;
    s.gpu = pd;
    s.device = dev;
    s.instanceProc = gip;
    s.color = VK_FORMAT_R16G16B16A16_SFLOAT;
    s.depth = VK_FORMAT_D32_SFLOAT;
    s.width = W;
    s.height = H;
    auto draw = [&](const char* id, const ggfx::Desc& desc, const void* knobs, bool behind) {
        std::string dir = "obj\\test_results\\";
        Ref ref;
        std::vector<float> want((size_t)W * H * 4), got(want);
        FILE* f = fopen((dir + "ref_" + id + ".raw").c_str(), "rb");
        const bool has = f && fread(&ref, sizeof ref, 1, f) == 1 && ref.w == W && ref.h == H && fread(want.data(), 4, want.size(), f) == want.size();
        if (f) fclose(f);
        if (!has) {
            printf("harness: nothing to compare %s with\n", id);
            g_bad++;
            return;
        }
        ggfx::Effect fx;
        if (!fx.create(s, desc)) {
            printf("harness: %s could not be made: %s\n", id, fx.error());
            g_bad++;
            return;
        }
        fx.setScene(world.v);
        fx.setDistance(dist.v);
        const float model[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
        for (int i = ref.warm; i >= 0; i--) {
            ggfx::Frame fr = ref.f;
            fr.time -= i * ref.dt;
            VKC(vkResetCommandPool(dev, pool, 0));
            VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
            VKC(vkBeginCommandBuffer(c, &bi));
            fx.before(c, fr, knobs);
            VkBufferImageCopy r = {};
            r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
            r.imageExtent = { (uint32_t)W, (uint32_t)H, 1 };
            bar(c, dist.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(c, dists, dist.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
            bar(c, dist.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            if (behind) {
                bar(c, world.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(c, backdrop, world.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
                bar(c, world.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            } else
                bar(c, world.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
            begin(c, world.v, depth.v, W, H, behind);
            fx.sky(c);
            VkDeviceSize zero = 0;
            vkCmdBindVertexBuffers(c, 0, 1, &ball, &zero);
            fx.surface(c, model, VN);
            fx.particles(c, model);
            vkCmdEndRendering(c);
            bar(c, world.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            bar(c, out.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkImageCopy cp = {};
            cp.srcSubresource = cp.dstSubresource = r.imageSubresource;
            cp.extent = r.imageExtent;
            vkCmdCopyImage(c, world.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &cp);
            bar(c, world.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            fx.after(c);
            bar(c, out.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            begin(c, out.v, 0, W, H, true);
            fx.screen(c);
            vkCmdEndRendering(c);
            bar(c, out.i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(c, out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, back, 1, &r);
            VKC(vkEndCommandBuffer(c));
            VkCommandBufferSubmitInfo cs = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO };
            cs.commandBuffer = c;
            VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 };
            si.commandBufferInfoCount = 1;
            si.pCommandBufferInfos = &cs;
            VKC(vkQueueSubmit2(q, 1, &si, 0));
            VKC(vkDeviceWaitIdle(dev));
        }
        double sum = 0, lit = 0;
        for (size_t i = 0; i < got.size(); i++) {
            got[i] = half(rb[i]);
            float d = fabsf(got[i] - want[i]);
            sum += d < 1 ? d : 1;
            lit += got[i] > .02f;
        }
        sum /= got.size();
        // screen effects that look at what is behind them have another picture behind them here: those are only looked at
        printf("harness: %-14s %s, mean difference %.5f%s, %.0f%% lit\n", id, behind ? "drawn" : sum < .004 ? "the same" : "DIFFERENT", sum, behind ? " (other background)" : "", lit * 100 / got.size());
        if ((!behind && sum >= .004) || lit == 0) g_bad++;
        BITMAPFILEHEADER fh = {};
        BITMAPINFOHEADER ih = {};
        fh.bfType = 0x4d42;
        fh.bfOffBits = sizeof fh + sizeof ih;
        fh.bfSize = fh.bfOffBits + W * H * 4;
        ih.biSize = sizeof ih;
        ih.biWidth = W;
        ih.biHeight = -H;
        ih.biPlanes = 1;
        ih.biBitCount = 32;
        std::vector<uint8_t> px((size_t)W * H * 4, 255);
        for (size_t i = 0; i < px.size(); i += 4)
            for (int k = 0; k < 3; k++) {
                float v = got[i + k];
                px[i + 2 - k] = (uint8_t)((v < 0 ? 0 : v > 1 ? 1 : v) * 255 + .5f);
            }
        if (FILE* w = fopen((dir + "harness_" + id + ".bmp").c_str(), "wb")) {
            fwrite(&fh, sizeof fh, 1, w);
            fwrite(&ih, sizeof ih, 1, w);
            fwrite(px.data(), 1, px.size(), w);
            fclose(w);
        }
        fx.destroy();
    };
    fx_campfire::Knobs k1;
    fx_lava_ball::Knobs k2;
    fx_rain_on_glass::Knobs k3;
    fx_scan_pulse::Knobs k4;
    fx_light_trails::Knobs k5;
    fx_sunset::Knobs k6;
    draw("campfire", fx_campfire::EFFECT, &k1, false);
    draw("lava_ball", fx_lava_ball::EFFECT, &k2, false);
    draw("light_trails", fx_light_trails::EFFECT, &k5, false);
    draw("sunset", fx_sunset::EFFECT, &k6, false);
    draw("rain_on_glass", fx_rain_on_glass::EFFECT, &k3, true);
    draw("scan_pulse", fx_scan_pulse::EFFECT, &k4, true);
    printf("harness: %s\n", g_bad ? "THERE ARE FAILURES" : "all good");
    return g_bad != 0;
}
