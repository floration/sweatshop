#pragma once
#include "font.h"
#define VK_NO_PROTOTYPES
#include <vulkan/vk_platform.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
static const uint32_t SPV_VERT[] =
#include "spv/prim.vert.inc"
;
static const uint32_t SPV_FRAG[] =
#include "spv/prim.frag.inc"
;

// ---------------------------------------------------------------- shapes: everything is one instanced quad
static const float VW = 1280, VH = 720;
enum { S_BOX, S_ELL, S_TRI, S_RING, S_STAR, S_HEART, S_BALLOON, S_PIE, S_GLYPH, S_TRAP };
enum { M_FLAT, M_RUBBER, M_PLASTIC, M_WOOD, M_FUR, M_METAL, M_GLOW, M_STRIPE, M_CLAY, M_WATER, M_GRASS, M_LAVA, M_LEAF, M_SAND,
       M_DOTS, M_ROCK, M_SNOW, M_FLAGS, M_DIRT };
struct Prim { float x, y, hw, hh, c, s, shape, mat, p[4], ow, soft, seed, ex; Col c0, c1, co; };
static std::vector<Prim> g_pr;
struct Xf { float x = 0, y = 0, c = 1, s = 0, k = 1, a = 1; };
static Xf X;
static const Col INK = 0xFF141A24;  // the one outline color: a very dark brown (0xAABBGGRR)

static Xf at(float x, float y, float rot = 0, float k = 1, float a = 1) {
    Xf o; float c = cosf(rot), s = sinf(rot);
    o.x = X.x + (x * X.c - y * X.s) * X.k; o.y = X.y + (x * X.s + y * X.c) * X.k;
    o.c = X.c * c - X.s * s; o.s = X.s * c + X.c * s; o.k = X.k * k; o.a = X.a * a; return o;
}
struct Push { Xf old; Push(Xf n) { old = X; X = n; } ~Push() { X = old; } };

static Prim& put(int shape, int mat, float x, float y, float hw, float hh, Col c0, Col c1, float ow = 0, float rot = 0, float p0 = 0, float p1 = 0, float p2 = 0) {
    float c = cosf(rot), s = sinf(rot); Prim q;
    q.x = X.x + (x * X.c - y * X.s) * X.k; q.y = X.y + (x * X.s + y * X.c) * X.k;
    q.hw = hw * X.k; q.hh = hh * X.k; q.c = X.c * c - X.s * s; q.s = X.s * c + X.c * s;
    q.shape = (float)shape; q.mat = (float)mat; q.p[0] = p0; q.p[1] = p1; q.p[2] = p2; q.p[3] = 0;
    q.ow = ow * X.k; q.soft = 0; q.seed = 0; q.ex = 0; q.c0 = fade(c0, X.a); q.c1 = fade(c1, X.a); q.co = fade(INK, X.a);
    g_pr.push_back(q); return g_pr.back();
}
static Prim& box(float x, float y, float hw, float hh, float r, Col a, Col b, int m = M_FLAT, float ow = 0, float rot = 0) { return put(S_BOX, m, x, y, hw, hh, a, b, ow, rot, r * X.k); }
static Prim& ell(float x, float y, float hw, float hh, Col a, Col b, int m = M_FLAT, float ow = 0, float rot = 0) { return put(S_ELL, m, x, y, hw, hh, a, b, ow, rot); }
static Prim& tri(float x, float y, float hw, float hh, Col a, Col b, int m = M_FLAT, float ow = 0, float rot = 0) { return put(S_TRI, m, x, y, hw, hh, a, b, ow, rot); }
static Prim& trap(float x, float y, float hw, float hh, float top, Col a, Col b, int m = M_FLAT, float ow = 0, float rot = 0) { return put(S_TRAP, m, x, y, hw, hh, a, b, ow, rot, top); }
static Prim& star(float x, float y, float r, float n, float sharp, Col a, Col b, int m = M_FLAT, float ow = 0, float rot = 0) { return put(S_STAR, m, x, y, r, r, a, b, ow, rot, n, sharp); }
static Prim& ring(float x, float y, float r, float th, Col a, float half = 4, float rot = 0, float ow = 0, int m = M_FLAT) { return put(S_RING, m, x, y, r, r, a, a, ow, rot, th * 0.5f * X.k, half); }
static Prim& pie(float x, float y, float r, float half, float rot, Col a, Col b, int m = M_FLAT, float ow = 0) { return put(S_PIE, m, x, y, r, r, a, b, ow, rot, 0, half); }
static Prim& line(float ax, float ay, float bx, float by, float w, Col a, int m = M_FLAT, float ow = 0) {
    float dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy);
    return box((ax + bx) / 2, (ay + by) / 2, L / 2 + w / 2, w / 2, w / 2, a, a, m, ow, atan2f(dy, dx));
}
static void glow(float x, float y, float r, Col a) { put(S_ELL, M_GLOW, x, y, r, r, a, a); }
static void shadow(float x, float y, float hw, float hh, float a = 0.30f, float soft = 4) { Prim& p = ell(x, y, hw, hh, rgb(0x101810, a), rgb(0x101810, a)); p.soft = soft * X.k; }
static void boxShadow(float x, float y, float hw, float hh, float r, float a = 0.35f, float soft = 7) { Prim& p = box(x, y, hw, hh, r, rgb(0x101810, a), rgb(0x101810, a)); p.soft = soft * X.k; }

// text: size = cap height. weight 0.75 thin .. 1.6 fat. align -1 left, 0 center, 1 right
static float textW(const char* s, float size, float weight = 1) {
    float u = size / 8, w = 0;
    for (; *s; s++) { if (*s == ' ') { w += 3.2f * u; continue; } int c = (unsigned char)*s; if (c > 127 || g_gl[c].cell < 0) continue; w += (g_gl[c].w + 1.9f + (weight - 1) * 1.5f) * u; }
    return w;
}
static void text(float x, float y, const char* s, float size, Col a, int align = -1, float weight = 1, float ow = 0, Col b = 0, float wob = 0) {
    float u = size / 8, w = textW(s, size, weight); if (!b) b = a;
    if (align == 0) x -= w / 2 - 0.9f * u; else if (align > 0) x -= w - 1.6f * u;
    // outlined text goes down in two passes, or each letter's outline would bite into the letter before it
    const char* s0 = s; float x0 = x;
    for (int pass = ow > 0 ? 0 : 1; pass < 2; pass++) { s = s0; x = x0; int i = 0;
    for (; *s; s++, i++) {
        if (*s == ' ') { x += 3.2f * u; continue; }
        int c = (unsigned char)*s; if (c > 127 || g_gl[c].cell < 0) continue;
        GlyphInfo g = g_gl[c]; float px = u / FU, hw = CELL_W / 2 * px, hh = CELL_H / 2 * px;
        float dy = wob ? sinf(i * 1.9f + wob) * size * 0.05f : 0, r = wob ? sinf(i * 2.7f + wob * 0.7f) * 0.05f : 0;
        Prim& p = put(S_GLYPH, M_FLAT, x + (CELL_W / 2 - FPAD) * px, y + dy + (CELL_H / 2 - FPAD) * px, hw, hh, a, b, pass ? 0 : ow, r);
        p.p[0] = (g.cell % 16 * CELL_W + CELL_W * 0.5f) / FONT_W; p.p[1] = (g.cell / 16 * CELL_H + CELL_H * 0.5f) / FONT_H;
        p.p[2] = CELL_W * 0.5f / FONT_W; p.p[3] = CELL_H * 0.5f / FONT_H; p.ex = 2.75f * weight;
        x += (g.w + 1.9f + (weight - 1) * 1.5f) * u;
    } }
}
// word wrap; returns the height used
static float textBox(float x, float y, float w, const char* s, float size, Col a, float lead = 1.75f, float weight = 1) {
    std::string ln, word; float y0 = y;
    for (const char* p = s;; p++) {
        if (*p && *p != ' ' && *p != '\n') { word += *p; continue; }
        std::string t = ln.empty() ? word : ln + " " + word;
        if (textW(t.c_str(), size, weight) > w && !ln.empty()) { text(x, y, ln.c_str(), size, a, -1, weight); y += size * lead; ln = word; } else ln = t;
        word.clear();
        if (*p == '\n') { text(x, y, ln.c_str(), size, a, -1, weight); y += size * lead; ln.clear(); }
        if (!*p) break;
    }
    if (!ln.empty()) { text(x, y, ln.c_str(), size, a, -1, weight); y += size * lead; }
    return y - y0;
}

// ---------------------------------------------------------------- Vulkan 1.3, loaded at runtime, one pipeline
#define VKFUNCS(F) F(vkEnumeratePhysicalDevices) F(vkGetPhysicalDeviceQueueFamilyProperties) F(vkGetPhysicalDeviceMemoryProperties) \
  F(vkGetPhysicalDeviceProperties) F(vkCreateDevice) F(vkGetDeviceQueue) F(vkCreateImageView) F(vkDestroyImageView) F(vkCreateImage) \
  F(vkGetImageMemoryRequirements) F(vkBindImageMemory) F(vkCreateShaderModule) F(vkCreatePipelineLayout) F(vkCreateGraphicsPipelines) \
  F(vkCreateCommandPool) F(vkAllocateCommandBuffers) F(vkCreateSemaphore) F(vkDestroySemaphore) F(vkCreateFence) F(vkWaitForFences) \
  F(vkResetFences) F(vkResetCommandBuffer) F(vkBeginCommandBuffer) F(vkEndCommandBuffer) F(vkCmdBeginRendering) F(vkCmdEndRendering) \
  F(vkCmdBindPipeline) F(vkCmdBindVertexBuffers) F(vkCmdSetViewport) F(vkCmdSetScissor) F(vkCmdPushConstants) F(vkCmdDraw) F(vkQueueSubmit) \
  F(vkDeviceWaitIdle) F(vkQueueWaitIdle) F(vkCreateBuffer) F(vkGetBufferMemoryRequirements) F(vkAllocateMemory) F(vkBindBufferMemory) \
  F(vkMapMemory) F(vkCmdPipelineBarrier) F(vkCmdCopyBufferToImage) F(vkCmdCopyImageToBuffer) F(vkCreateSampler) F(vkCreateDescriptorSetLayout) \
  F(vkCreateDescriptorPool) F(vkAllocateDescriptorSets) F(vkUpdateDescriptorSets) F(vkCmdBindDescriptorSets)
#define VKWSI(F) F(vkGetPhysicalDeviceSurfaceSupportKHR) F(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) F(vkGetPhysicalDeviceSurfaceFormatsKHR) \
  F(vkCreateWin32SurfaceKHR) F(vkCreateSwapchainKHR) F(vkDestroySwapchainKHR) F(vkGetSwapchainImagesKHR) F(vkAcquireNextImageKHR) F(vkQueuePresentKHR)
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VKFUNCS(VKDECL) VKWSI(VKDECL)

static const int MAXP = 120000;
struct Gpu {
    HWND hwnd = 0; VkInstance inst; VkSurfaceKHR surf = 0; VkPhysicalDevice pd; VkDevice dev; VkQueue q; uint32_t qf = 0;
    VkPhysicalDeviceMemoryProperties mp; VkFormat fmt = VK_FORMAT_R8G8B8A8_UNORM; VkPipelineLayout pl; VkPipeline pipe; VkDescriptorSet set;
    VkCommandPool pool; VkSwapchainKHR sc = 0; VkExtent2D ext = {0, 0};
    std::vector<VkImage> img; std::vector<VkImageView> view; std::vector<VkSemaphore> done;
    struct Fr { VkCommandBuffer cb; VkFence fence; VkSemaphore acq; VkBuffer vb; void* map; } fr[2];
    int fi = 0; bool dirty = true, offscreen = false; VkBuffer rb = 0; void* rbMap = 0; float scale = 1, ox = 0, oy = 0;
};
static Gpu R;
static void fatal(const char* m) { LOG("FATAL %s", m); if (!R.offscreen) MessageBoxA(0, m, "Pop Troop", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

static VkDeviceMemory vkAlloc(VkMemoryRequirements mr, VkMemoryPropertyFlags want) {
    for (uint32_t i = 0; i < R.mp.memoryTypeCount; i++) if ((mr.memoryTypeBits >> i & 1) && (R.mp.memoryTypes[i].propertyFlags & want) == want) {
        VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; ai.allocationSize = mr.size; ai.memoryTypeIndex = i;
        VkDeviceMemory m; VKC(vkAllocateMemory(R.dev, &ai, 0, &m)); return m;
    }
    fatal("no suitable Vulkan memory"); return 0;
}
static VkBuffer mkBuf(VkDeviceSize sz, VkBufferUsageFlags use, void** map) {
    VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = sz; bi.usage = use; VkBuffer b; VKC(vkCreateBuffer(R.dev, &bi, 0, &b));
    VkMemoryRequirements mr; vkGetBufferMemoryRequirements(R.dev, b, &mr);
    VkDeviceMemory m = vkAlloc(mr, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VKC(vkBindBufferMemory(R.dev, b, m, 0)); VKC(vkMapMemory(R.dev, m, 0, VK_WHOLE_SIZE, 0, map)); return b;
}
static VkImageView mkView(VkImage im, VkFormat f) {
    VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = im; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}; VkImageView v; VKC(vkCreateImageView(R.dev, &vi, 0, &v)); return v;
}
static VkImage mkImg(uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags use) {
    VkImageCreateInfo ic = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ic.imageType = VK_IMAGE_TYPE_2D; ic.format = f; ic.extent = {w, h, 1};
    ic.mipLevels = ic.arrayLayers = 1; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.usage = use; VkImage im; VKC(vkCreateImage(R.dev, &ic, 0, &im));
    VkMemoryRequirements mr; vkGetImageMemoryRequirements(R.dev, im, &mr);
    VKC(vkBindImageMemory(R.dev, im, vkAlloc(mr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT), 0)); return im;
}
static void barrier(VkCommandBuffer cb, VkImage im, VkImageLayout a, VkImageLayout b, VkAccessFlags sa, VkAccessFlags da, VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
    VkImageMemoryBarrier m = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}; m.oldLayout = a; m.newLayout = b; m.srcAccessMask = sa; m.dstAccessMask = da;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = im; m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cb, ss, ds, 0, 0, 0, 0, 0, 1, &m);
}
static bool mkSwap() {
    vkDeviceWaitIdle(R.dev);
    VkSurfaceCapabilitiesKHR caps; if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(R.pd, R.surf, &caps) != VK_SUCCESS) return false;
    VkExtent2D e = caps.currentExtent;
    if (e.width == 0xFFFFFFFF) { RECT rc; GetClientRect(R.hwnd, &rc); e = {(uint32_t)rc.right, (uint32_t)rc.bottom}; }
    if (!e.width || !e.height) return false;
    uint32_t n = caps.minImageCount + 1; if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
    VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & ca)) for (uint32_t b = 1; b < 16; b <<= 1) if (caps.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
    VkSwapchainCreateInfoKHR ci = {VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR}; ci.surface = R.surf; ci.minImageCount = n; ci.imageFormat = R.fmt;
    ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    ci.preTransform = caps.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = R.sc;
    VkSwapchainKHR ns; if (vkCreateSwapchainKHR(R.dev, &ci, 0, &ns) != VK_SUCCESS) return false;
    for (auto v : R.view) vkDestroyImageView(R.dev, v, 0);
    for (auto s : R.done) vkDestroySemaphore(R.dev, s, 0);
    if (R.sc) vkDestroySwapchainKHR(R.dev, R.sc, 0);
    R.view.clear(); R.done.clear(); R.sc = ns; R.ext = e; uint32_t c = 0; vkGetSwapchainImagesKHR(R.dev, ns, &c, 0); R.img.resize(c); vkGetSwapchainImagesKHR(R.dev, ns, &c, R.img.data());
    for (auto im : R.img) { R.view.push_back(mkView(im, R.fmt)); VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; VkSemaphore s; VKC(vkCreateSemaphore(R.dev, &si, 0, &s)); R.done.push_back(s); }
    R.dirty = false; return true;
}
// hwnd 0 = no window: draws into an image that can be read back (used by the self-test)
static void gpuInit(HINSTANCE hi, HWND hwnd, uint32_t offW = 0, uint32_t offH = 0) {
    R.hwnd = hwnd; R.offscreen = !hwnd;
    HMODULE lib = LoadLibraryA("vulkan-1.dll"); if (!lib) fatal("vulkan-1.dll not found. Update your graphics driver.");
    vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(lib, "vkGetInstanceProcAddr");
    vkCreateInstance = (PFN_vkCreateInstance)vkGetInstanceProcAddr(0, "vkCreateInstance");
    const char* ie[] = {"VK_KHR_surface", "VK_KHR_win32_surface"};
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.pApplicationName = "poptroop"; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ic = {VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo = &app; ic.enabledExtensionCount = hwnd ? 2 : 0; ic.ppEnabledExtensionNames = ie;
    if (vkCreateInstance(&ic, 0, &R.inst) != VK_SUCCESS) fatal("Could not start Vulkan.");
#define VKLOAD(f) f = (PFN_##f)vkGetInstanceProcAddr(R.inst, #f); if (!f) fatal("missing Vulkan function " #f);
    VKFUNCS(VKLOAD)
    if (hwnd) {
        VKWSI(VKLOAD)
        VkWin32SurfaceCreateInfoKHR si = {VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR}; si.hinstance = hi; si.hwnd = hwnd; VKC(vkCreateWin32SurfaceKHR(R.inst, &si, 0, &R.surf));
    }
    uint32_t n = 0; vkEnumeratePhysicalDevices(R.inst, &n, 0); std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(R.inst, &n, pds.data());
    int best = 0;
    for (auto pd : pds) {
        VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pd, &pp); if (pp.apiVersion < VK_API_VERSION_1_3) continue;
        uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, 0); std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qp.data());
        for (uint32_t i = 0; i < qn; i++) {
            VkBool32 ok = VK_TRUE; if (hwnd) vkGetPhysicalDeviceSurfaceSupportKHR(pd, i, R.surf, &ok);
            if (!ok || !(qp[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
            int s = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1; if (s > best) { best = s; R.pd = pd; R.qf = i; } break;
        }
    }
    if (!best) fatal("No Vulkan 1.3 graphics card was found.");
    vkGetPhysicalDeviceMemoryProperties(R.pd, &R.mp);
    float pr = 1; VkDeviceQueueCreateInfo qc = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; qc.queueFamilyIndex = R.qf; qc.queueCount = 1; qc.pQueuePriorities = &pr;
    VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES}; f13.dynamicRendering = VK_TRUE; f13.shaderDemoteToHelperInvocation = VK_TRUE;
    const char* de[] = {"VK_KHR_swapchain"};
    VkDeviceCreateInfo dc = {VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dc.pNext = &f13; dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &qc; dc.enabledExtensionCount = hwnd ? 1 : 0; dc.ppEnabledExtensionNames = de;
    VKC(vkCreateDevice(R.pd, &dc, 0, &R.dev)); vkGetDeviceQueue(R.dev, R.qf, 0, &R.q);
    if (hwnd) {
        uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, 0); std::vector<VkSurfaceFormatKHR> fs(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(R.pd, R.surf, &fn, fs.data());
        R.fmt = fs[0].format; for (auto& f : fs) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { R.fmt = f.format; break; }
    }
    VkDescriptorSetLayoutBinding lb = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0};
    VkDescriptorSetLayoutCreateInfo dl = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; dl.bindingCount = 1; dl.pBindings = &lb; VkDescriptorSetLayout dsl; VKC(vkCreateDescriptorSetLayout(R.dev, &dl, 0, &dsl));
    VkDescriptorPoolSize ps = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}; VkDescriptorPoolCreateInfo dp = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO}; dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps;
    VkDescriptorPool dpool; VKC(vkCreateDescriptorPool(R.dev, &dp, 0, &dpool));
    VkDescriptorSetAllocateInfo da = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO}; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(R.dev, &da, &R.set));
    VkPushConstantRange pcr = {VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32};
    VkPipelineLayoutCreateInfo pl = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pl.setLayoutCount = 1; pl.pSetLayouts = &dsl; pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(R.dev, &pl, 0, &R.pl));
    // pipeline
    VkPipelineShaderStageCreateInfo st[2] = {}; const uint32_t* code[2] = {SPV_VERT, SPV_FRAG}; size_t sz[2] = {sizeof SPV_VERT, sizeof SPV_FRAG};
    for (int i = 0; i < 2; i++) {
        VkShaderModuleCreateInfo mi = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; mi.codeSize = sz[i]; mi.pCode = code[i];
        st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].pName = "main"; VKC(vkCreateShaderModule(R.dev, &mi, 0, &st[i].module));
    }
    VkVertexInputBindingDescription vb = {0, sizeof(Prim), VK_VERTEX_INPUT_RATE_INSTANCE}; VkVertexInputAttributeDescription va[7];
    for (uint32_t i = 0; i < 7; i++) va[i] = {i, 0, i < 4 ? VK_FORMAT_R32G32B32A32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM, i < 4 ? i * 16 : 64 + (i - 4) * 4};
    VkPipelineVertexInputStateCreateInfo vi = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO}; vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &vb; vi.vertexAttributeDescriptionCount = 7; vi.pVertexAttributeDescriptions = va;
    VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState ba = {VK_TRUE, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA, VK_BLEND_OP_ADD, 15};
    VkPipelineColorBlendStateCreateInfo bs = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; bs.attachmentCount = 1; bs.pAttachments = &ba;
    VkDynamicState dy[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR}; VkPipelineDynamicStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO}; ds.dynamicStateCount = 2; ds.pDynamicStates = dy;
    VkPipelineRenderingCreateInfo rc = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO}; rc.colorAttachmentCount = 1; rc.pColorAttachmentFormats = &R.fmt;
    VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; gp.pNext = &rc; gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vi; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
    gp.pRasterizationState = &rs; gp.pMultisampleState = &ms; gp.pColorBlendState = &bs; gp.pDynamicState = &ds; gp.layout = R.pl; VKC(vkCreateGraphicsPipelines(R.dev, 0, 1, &gp, 0, &R.pipe));
    // frames
    VkCommandPoolCreateInfo cp = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; cp.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cp.queueFamilyIndex = R.qf; VKC(vkCreateCommandPool(R.dev, &cp, 0, &R.pool));
    for (auto& f : R.fr) {
        VkCommandBufferAllocateInfo ca = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; ca.commandPool = R.pool; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(R.dev, &ca, &f.cb));
        VkFenceCreateInfo fc = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fc.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(R.dev, &fc, 0, &f.fence));
        VkSemaphoreCreateInfo si = {VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO}; VKC(vkCreateSemaphore(R.dev, &si, 0, &f.acq));
        f.vb = mkBuf(sizeof(Prim) * MAXP, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &f.map);
    }
    // font atlas
    VkImage fi = mkImg(FONT_W, FONT_H, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    void* m; VkBuffer sb = mkBuf(FONT_W * FONT_H, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &m); memcpy(m, g_fontPix.data(), FONT_W * FONT_H);
    VkCommandBuffer cb = R.fr[0].cb; VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(cb, &bi);
    barrier(cb, fi, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy bc = {}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {FONT_W, FONT_H, 1}; vkCmdCopyBufferToImage(cb, sb, fi, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
    barrier(cb, fi, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    vkEndCommandBuffer(cb); VkSubmitInfo su = {VK_STRUCTURE_TYPE_SUBMIT_INFO}; su.commandBufferCount = 1; su.pCommandBuffers = &cb; VKC(vkQueueSubmit(R.q, 1, &su, 0)); vkQueueWaitIdle(R.q);
    VkSamplerCreateInfo sm = {VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO}; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VkSampler smp; VKC(vkCreateSampler(R.dev, &sm, 0, &smp));
    VkDescriptorImageInfo ii = {smp, mkView(fi, VK_FORMAT_R8_UNORM), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}; VkWriteDescriptorSet w = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}; w.dstSet = R.set; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(R.dev, 1, &w, 0, 0);
    if (!hwnd) {
        R.ext = {offW, offH}; R.img.push_back(mkImg(offW, offH, R.fmt, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)); R.view.push_back(mkView(R.img[0], R.fmt));
        R.rb = mkBuf(offW * offH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &R.rbMap); R.dirty = false;
    }
}
static int g_primPeak = 0;
static void gpuFrame(float time) {
    if (!R.offscreen && R.dirty && !mkSwap()) { Sleep(10); return; }
    R.scale = tmin(R.ext.width / VW, R.ext.height / VH); R.ox = (R.ext.width - VW * R.scale) / 2; R.oy = (R.ext.height - VH * R.scale) / 2;
    auto& f = R.fr[R.fi]; vkWaitForFences(R.dev, 1, &f.fence, VK_TRUE, UINT64_MAX);
    uint32_t idx = 0;
    if (!R.offscreen) {
        VkResult r = vkAcquireNextImageKHR(R.dev, R.sc, UINT64_MAX, f.acq, 0, &idx);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) { R.dirty = true; return; }
        if (r != VK_SUCCESS && r != VK_SUBOPTIMAL_KHR) return;
    }
    vkResetFences(R.dev, 1, &f.fence);
    uint32_t n = tmin((uint32_t)g_pr.size(), (uint32_t)MAXP); g_primPeak = tmax(g_primPeak, (int)g_pr.size()); if (n) memcpy(f.map, g_pr.data(), n * sizeof(Prim));
    VkCommandBuffer cb = f.cb; vkResetCommandBuffer(cb, 0); VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(cb, &bi);
    VkPipelineStageFlags CO = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    barrier(cb, R.img[idx], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, CO, CO);
    VkRenderingAttachmentInfo at = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}; at.imageView = R.view[idx]; at.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; at.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; at.storeOp = VK_ATTACHMENT_STORE_OP_STORE; at.clearValue.color = {{0.07f, 0.09f, 0.06f, 1}};
    VkRenderingInfo ri = {VK_STRUCTURE_TYPE_RENDERING_INFO}; ri.renderArea.extent = R.ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &at; vkCmdBeginRendering(cb, &ri);
    VkViewport v = {0, 0, (float)R.ext.width, (float)R.ext.height, 0, 1}; vkCmdSetViewport(cb, 0, 1, &v);
    VkRect2D sc = {{(int)R.ox, (int)R.oy}, {(uint32_t)(VW * R.scale + 0.5f), (uint32_t)(VH * R.scale + 0.5f)}};
    sc.extent.width = tmin(sc.extent.width, R.ext.width - sc.offset.x); sc.extent.height = tmin(sc.extent.height, R.ext.height - sc.offset.y); vkCmdSetScissor(cb, 0, 1, &sc);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pipe); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, R.pl, 0, 1, &R.set, 0, 0);
    float pc[8] = {R.scale * 2 / R.ext.width, R.scale * 2 / R.ext.height, R.ox * 2 / R.ext.width - 1, R.oy * 2 / R.ext.height - 1, 1 / R.scale, time, 0, 0};
    vkCmdPushConstants(cb, R.pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc);
    VkDeviceSize off = 0; vkCmdBindVertexBuffers(cb, 0, 1, &f.vb, &off); if (n) vkCmdDraw(cb, 4, n, 0, 0); vkCmdEndRendering(cb);
    VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cb;
    if (R.offscreen) {
        barrier(cb, R.img[0], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, CO, VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkBufferImageCopy bc = {}; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {R.ext.width, R.ext.height, 1}; vkCmdCopyImageToBuffer(cb, R.img[0], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, R.rb, 1, &bc);
        vkEndCommandBuffer(cb); VKC(vkQueueSubmit(R.q, 1, &si, f.fence)); vkQueueWaitIdle(R.q); return;
    }
    barrier(cb, R.img[idx], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, 0, CO, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    vkEndCommandBuffer(cb);
    si.waitSemaphoreCount = 1; si.pWaitSemaphores = &f.acq; si.pWaitDstStageMask = &CO; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &R.done[idx]; VKC(vkQueueSubmit(R.q, 1, &si, f.fence));
    VkPresentInfoKHR pi = {VK_STRUCTURE_TYPE_PRESENT_INFO_KHR}; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &R.done[idx]; pi.swapchainCount = 1; pi.pSwapchains = &R.sc; pi.pImageIndices = &idx;
    VkResult r = vkQueuePresentKHR(R.q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) R.dirty = true;
    R.fi ^= 1;
}

// ---------------------------------------------------------------- PNG writer (stored blocks, no compression)
static void writePNG(const char* path, const uint8_t* rgba, int w, int h) {
    static uint32_t T[256]; if (!T[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1; T[i] = c; }
    std::vector<uint8_t> raw; raw.reserve((w * 3 + 1) * h);
    for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) for (int c = 0; c < 3; c++) raw.push_back(rgba[(y * w + x) * 4 + c]); }
    FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [](std::vector<uint8_t>& v, uint32_t x) { for (int i = 24; i >= 0; i -= 8) v.push_back((uint8_t)(x >> i)); };
    auto chunk = [&](const char* id, const std::vector<uint8_t>& d) {
        std::vector<uint8_t> o; be(o, (uint32_t)d.size()); o.insert(o.end(), id, id + 4); o.insert(o.end(), d.begin(), d.end());
        uint32_t c = ~0u; for (size_t i = 4; i < o.size(); i++) c = T[(c ^ o[i]) & 255] ^ (c >> 8);
        be(o, ~c); fwrite(o.data(), 1, o.size(), f);
    };
    fwrite("\x89PNG\r\n\x1a\n", 1, 8, f); std::vector<uint8_t> d; be(d, w); be(d, h); d.insert(d.end(), {8, 2, 0, 0, 0}); chunk("IHDR", d);
    d.clear(); d.push_back(0x78); d.push_back(1); uint32_t a = 1, b = 0;
    for (size_t i = 0; i < raw.size(); i += 65535) {
        size_t n = tmin((size_t)65535, raw.size() - i); d.push_back(i + n == raw.size()); d.push_back(n & 255); d.push_back((uint8_t)(n >> 8)); d.push_back(~n & 255); d.push_back((uint8_t)(~n >> 8));
        d.insert(d.end(), raw.begin() + i, raw.begin() + i + n);
    }
    for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    be(d, b << 16 | a); chunk("IDAT", d); d.clear(); chunk("IEND", d); fclose(f);
}
