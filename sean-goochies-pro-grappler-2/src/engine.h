// engine.h - math, Win32 input, raw Vulkan 1.3 renderer, procedural PSX textures, mesh + UI builders.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include "shaders_spv.h"

typedef uint8_t u8; typedef uint32_t u32;

static void fatal(const char* fmt, ...) {
    char b[1024]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    MessageBoxA(0, b, "Pro Grappler 2", MB_ICONERROR); ExitProcess(1);
}

// ---------------------------------------------------------------- math
struct V3 { float x, y, z; };
static V3 v3(float x, float y, float z) { return { x, y, z }; }
static V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static float len(V3 a) { return sqrtf(dot(a, a)); }
static V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : v3(0, 0, 0); }
static V3 flat(V3 a) { return { a.x, 0, a.z }; }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static const float PI = 3.14159265f;
static float wrapAngle(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static V3 fwdOf(float yaw) { return { sinf(yaw), 0, cosf(yaw) }; }
static V3 rightOf(float yaw) { return { cosf(yaw), 0, -sinf(yaw) }; }
static float headingOf(V3 d) { return atan2f(d.x, d.z); }

static u32 hash3(int a, int b, int c) {
    u32 h = (u32)a * 374761393u + (u32)b * 668265263u + (u32)c * 2147483647u + 0x9e3779b9u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
static float hashf(int a, int b, int c) { return (hash3(a, b, c) & 0xffffff) / 16777216.0f; }
struct Rng { u32 s; u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (next() & 0xffffff) / 16777216.0f; } float r(float a, float b) { return a + (b - a) * f(); } };

// ---------------------------------------------------------------- input
static bool g_down[256];
struct KeyEv { int vk; bool repeat; };
static std::vector<KeyEv> g_ev;
static bool g_quit = false, g_resized = false, g_fullscreen = false;
static HWND g_hwnd; static WINDOWPLACEMENT g_wp = { sizeof g_wp };

static void toggleFullscreen() {
    DWORD st = GetWindowLong(g_hwnd, GWL_STYLE);
    if (!g_fullscreen) {
        MONITORINFO mi = { sizeof mi };
        if (GetWindowPlacement(g_hwnd, &g_wp) && GetMonitorInfo(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLong(g_hwnd, GWL_STYLE, st & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(g_hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLong(g_hwnd, GWL_STYLE, st | WS_OVERLAPPEDWINDOW); SetWindowPlacement(g_hwnd, &g_wp);
        SetWindowPos(g_hwnd, 0, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g_fullscreen = !g_fullscreen; g_resized = true;
}

static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: g_resized = true; return 0;
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); return 0;
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && (l & (1 << 29))) { toggleFullscreen(); return 0; }
        if (w == VK_F10) { g_down[w] = true; g_ev.push_back({ (int)w, (l & (1 << 30)) != 0 }); return 0; }
        break;
    case WM_KEYDOWN: if (w < 256) { g_down[w] = true; g_ev.push_back({ (int)w, (l & (1 << 30)) != 0 }); } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_down[w] = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

// ---------------------------------------------------------------- vulkan
#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) \
 X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) \
 X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) \
 X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) \
 X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) \
 X(vkBindBufferMemory) X(vkAllocateMemory) X(vkMapMemory) X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCreateImageView) \
 X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) \
 X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) \
 X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage) X(vkCmdClearAttachments) X(vkCmdCopyImageToBuffer) X(vkFreeCommandBuffers)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\nline %d", (int)r_, #e, __LINE__); } while (0)

struct WV { float x, y, z, u, v, l; u8 r, g, b, a; };     // 28 bytes
struct UV { float x, y, u, v; u8 r, g, b, a; };          // 20 bytes
struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
struct WorldPC { float vp[16]; float fog[4]; float res[4]; float cam[4]; };

static const int SW = 428, SH = 240, UIW = 640, UIH = 360, FIF = 2, TEXN = 64, LAYERS = 12;
static const VkDeviceSize VBYTES = 24 * 1024 * 1024;
static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;

static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev; static VkQueue q; static u32 qf; static VkSurfaceKHR surf;
static VkPhysicalDeviceMemoryProperties mp;
static VkSwapchainKHR sc; static VkFormat scFmt; static VkExtent2D scExt; static std::vector<VkImage> scImg; static std::vector<VkImageView> scView; static std::vector<VkSemaphore> semDone;
static bool swapOk = false;
static VkCommandPool cpool; static VkCommandBuffer cb[FIF]; static VkFence fence[FIF]; static VkSemaphore semAcq[FIF]; static int fi = 0;
static VkBuffer vbuf[FIF]; static u8* vmap[FIF];
static Img sceneImg, depthImg, uiImg, texImg, fontImg;
static VkSampler sampRepeat, sampClamp; static VkDescriptorSetLayout dsl; static VkDescriptorSet dsWorld, dsComp; static VkPipelineLayout pl;
static VkPipeline pWorld, pFlat, pUi, pComp;
static int fontCW = 8, fontCH = 12; static std::vector<u8> g_fontBits; static int g_fontW = 0;

static u32 memType(u32 bits, VkMemoryPropertyFlags f) {
    for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
    fatal("No suitable GPU memory type"); return 0;
}
static VkBuffer makeBuf(VkDeviceSize size, VkBufferUsageFlags use, u8** map) {
    VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VkBuffer b; VKC(vkCreateBuffer(dev, &ci, 0, &b));
    VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
    ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory m; VKC(vkAllocateMemory(dev, &ai, 0, &m)); VKC(vkBindBufferMemory(dev, b, m, 0)); VKC(vkMapMemory(dev, m, 0, VK_WHOLE_SIZE, 0, (void**)map)); return b;
}
static Img makeImg(int w, int h, int layers, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
    Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 };
    ci.mipLevels = 1; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
    ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
    vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = 1; vi.subresourceRange.layerCount = layers; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
}
static void barrier(VkCommandBuffer c, VkImage img, VkImageAspectFlags asp, u32 layers, VkImageLayout from, VkImageLayout to,
                    VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
    b.subresourceRange.aspectMask = asp; b.subresourceRange.levelCount = 1; b.subresourceRange.layerCount = layers;
    VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.imageMemoryBarrierCount = 1; di.pImageMemoryBarriers = &b; vkCmdPipelineBarrier2(c, &di);
}
// depth: 0 = no depth attachment, 1 = test + write, 2 = attachment present but no test/write (ground drawn first, painter style)
static VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, int depth, bool blend, int layout) {
    VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2];
    mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
    VkPipelineShaderStageCreateInfo st[2] = {};
    for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
    VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
    if (layout == 1) { bd.stride = sizeof(WV); at[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }; at[2] = { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 24 }; na = 3; }
    if (layout == 2) { bd.stride = sizeof(UV); at[0] = { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R32G32_SFLOAT, 8 }; at[2] = { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 16 }; na = 3; }
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = depth == 1; dss.depthWriteEnable = depth == 1; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
    if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
                 ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD; }
    VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
    VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
    VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = depth ? DF : VK_FORMAT_UNDEFINED;
    VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia;
    ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
    VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
}

static void createSwapchain() {
    VkSurfaceCapabilitiesKHR caps; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &caps));
    VkExtent2D e = caps.currentExtent;
    if (e.width == 0xFFFFFFFFu) { RECT rc; GetClientRect(g_hwnd, &rc); e.width = rc.right - rc.left; e.height = rc.bottom - rc.top; }
    if (e.width == 0 || e.height == 0) { swapOk = false; return; }
    vkDeviceWaitIdle(dev);
    u32 n = std::max(caps.minImageCount, 3u); if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = n; ci.imageFormat = scFmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & ci.compositeAlpha)) for (u32 b = 1; b <= 8; b <<= 1) if (caps.supportedCompositeAlpha & b) { ci.compositeAlpha = (VkCompositeAlphaFlagBitsKHR)b; break; }
    ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
    VkSwapchainKHR nsc; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &nsc));
    for (auto v : scView) vkDestroyImageView(dev, v, 0); for (auto s : semDone) vkDestroySemaphore(dev, s, 0);
    if (sc) vkDestroySwapchainKHR(dev, sc, 0);
    sc = nsc; scExt = e; u32 k = 0; vkGetSwapchainImagesKHR(dev, sc, &k, 0); scImg.resize(k); vkGetSwapchainImagesKHR(dev, sc, &k, scImg.data());
    scView.resize(k); semDone.resize(k);
    for (u32 i = 0; i < k; i++) {
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = scImg[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt;
        vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &scView[i]));
        VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &si, 0, &semDone[i]));
    }
    swapOk = true;
}

// ---------------------------------------------------------------- textures (64x64, 16-colour CLUT, ordered dither)
enum { T_GROUND, T_LEDGESIDE, T_LEDGETOP, T_METAL, T_HAZARD, T_WINDOWS, T_BRICK, T_GRATE, T_FLAT, T_STATIC, T_BARS, T_CHECKER };
static const float BAYER4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static float vnoise(float x, float y, int period, int seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto h = [&](int a, int b) { return hashf(((a % period) + period) % period, ((b % period) + period) % period, seed); };
    return lerpf(lerpf(h(xi, yi), h(xi + 1, yi), fx), lerpf(h(xi, yi + 1), h(xi + 1, yi + 1), fx), fy);
}
static float fbm(float x, float y, int seed, int base = 4) {   // x,y in pixels 0..64, tileable
    float s = 0, a = 0.5f, t = 0;
    for (int o = 0, f = base; o < 4; o++, f *= 2) { s += vnoise(x * f / 64.0f, y * f / 64.0f, f, seed + o) * a; t += a; a *= 0.5f; }
    return s / t;
}
static void genTextures(std::vector<u8>& out) {
    out.assign(TEXN * TEXN * 4 * LAYERS, 255);
    struct Pal { float k[3][3]; } pals[LAYERS] = {
        { { { 0.10f, 0.10f, 0.11f }, { 0.42f, 0.41f, 0.40f }, { 0.74f, 0.73f, 0.69f } } },   // ground slab
        { { { 0.18f, 0.17f, 0.16f }, { 0.55f, 0.53f, 0.50f }, { 0.85f, 0.83f, 0.78f } } },   // ledge side
        { { { 0.20f, 0.19f, 0.18f }, { 0.58f, 0.57f, 0.54f }, { 0.90f, 0.89f, 0.85f } } },   // ledge top
        { { { 0.26f, 0.12f, 0.07f }, { 0.40f, 0.44f, 0.50f }, { 0.88f, 0.91f, 0.95f } } },   // metal / rust
        { { { 0.04f, 0.04f, 0.04f }, { 0.48f, 0.38f, 0.06f }, { 0.96f, 0.80f, 0.10f } } },   // hazard
        { { { 0.05f, 0.06f, 0.09f }, { 0.38f, 0.40f, 0.44f }, { 1.00f, 0.88f, 0.55f } } },   // facade with windows
        { { { 0.16f, 0.07f, 0.05f }, { 0.52f, 0.24f, 0.16f }, { 0.85f, 0.72f, 0.58f } } },   // brick
        { { { 0.03f, 0.03f, 0.035f }, { 0.35f, 0.37f, 0.40f }, { 0.75f, 0.78f, 0.80f } } },  // vent grate
        { { { 0.50f, 0.50f, 0.50f }, { 0.50f, 0.50f, 0.50f }, { 0.50f, 0.50f, 0.50f } } },   // flat: vertex colour only
        { { { 0.02f, 0.02f, 0.03f }, { 0.45f, 0.45f, 0.47f }, { 0.95f, 0.95f, 0.97f } } },   // TV static
        { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } },                                          // colour bars (written directly)
        { { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } } },                                          // UV checker (written directly)
    };
    for (int L = 0; L < LAYERS; L++) {
        if (L == T_BARS) {   // SMPTE-ish colour bars with scanlines, 5 bits per channel
            static const float bars[7][3] = { { .75f, .75f, .75f }, { .75f, .75f, 0 }, { 0, .75f, .75f }, { 0, .75f, 0 }, { .75f, 0, .75f }, { .75f, 0, 0 }, { 0, 0, .75f } };
            for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
                float c[3]; int b = x * 7 / TEXN;
                if (y < 44) { for (int k = 0; k < 3; k++) c[k] = bars[b][k]; }
                else if (y < 50) { int bb = 6 - b; for (int k = 0; k < 3; k++) c[k] = (b & 1) ? 0.05f : bars[bb][k]; }
                else { float g = x < 16 ? 0.0f : x < 32 ? 0.9f : x < 48 ? 0.15f : 0.05f; c[0] = c[1] = c[2] = g; }
                float sl = (y & 1) ? 0.7f : 1.0f;
                u8* p = &out[((L * TEXN + y) * TEXN + x) * 4];
                for (int k = 0; k < 3; k++) { int v5 = (int)(c[k] * sl * 31 + 0.5f); p[k] = (u8)(v5 * 255 / 31); }
            }
            continue;
        }
        if (L == T_CHECKER) {   // UV test checker: 8x8 cells, red rises along u, green along v, alternating bright/dark
            for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
                int cx = x / 8, cy = y / 8; bool on = (cx + cy) & 1; float k = on ? 1.0f : 0.25f;
                float c[3] = { (0.25f + 0.75f * cx / 7.0f) * k, (0.25f + 0.75f * cy / 7.0f) * k, (on ? 0.9f : 0.3f) * 0.6f };
                if (x % 8 == 0 || y % 8 == 0) c[0] = c[1] = c[2] = 0.05f;
                u8* p = &out[((L * TEXN + y) * TEXN + x) * 4];
                for (int k2 = 0; k2 < 3; k2++) { int v5 = (int)(clampf(c[k2], 0, 1) * 31 + 0.5f); p[k2] = (u8)(v5 * 255 / 31); }
            }
            continue;
        }
        // the 4-bit palette: a 16 step ramp through three key colours, snapped to 5 bits per channel
        u8 pal[16][3];
        for (int i = 0; i < 16; i++) {
            float t = i / 15.0f, s = t < 0.5f ? t * 2 : (t - 0.5f) * 2; const float* a = pals[L].k[t < 0.5f ? 0 : 1]; const float* b = pals[L].k[t < 0.5f ? 1 : 2];
            for (int c = 0; c < 3; c++) { int v5 = (int)(lerpf(a[c], b[c], s) * 31 + 0.5f); pal[i][c] = (u8)(v5 * 255 / 31); }
        }
        Rng r = { 1234u + L * 77u };
        std::vector<float> field(TEXN * TEXN);
        for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
            float t = 0.5f, n = fbm((float)x, (float)y, 10 + L * 13), sp = hashf(x, y, 99 + L) - 0.5f;
            switch (L) {
            case T_GROUND: {
                t = 0.52f + (n - 0.5f) * 0.7f + sp * 0.18f;
                float stain = fbm(x + 17.0f, y + 5.0f, 300, 2); if (stain < 0.38f) t -= (0.38f - stain) * 1.6f;
                if (x == 0 || y == 0) t *= 0.25f; else if (x == 1 || y == 1 || x == 63 || y == 63) t *= 0.75f;
            } break;
            case T_LEDGESIDE: t = 0.55f + (n - 0.5f) * 0.6f + sp * 0.15f; if (y % 21 == 0) t -= 0.18f; if (hashf(x / 3, y, 5) > 0.97f) t -= 0.25f; break;
            case T_LEDGETOP: { float wax = fbm(x * 0.25f, (float)y, 400, 8); t = 0.6f + (n - 0.5f) * 0.5f + sp * 0.12f - (wax > 0.55f ? (wax - 0.55f) * 1.8f : 0); } break;
            case T_METAL: { float br = vnoise(x / 16.0f, (float)y, 64, 7); t = 0.55f + (br - 0.5f) * 0.35f + sp * 0.1f; float rust = fbm((float)x, (float)y, 500, 4);
                      if (rust < 0.4f) t = std::min(t, 0.08f + rust * 0.3f + sp * 0.1f); if (y < 6) t += 0.25f; } break;
            case T_HAZARD: { bool s = ((x + y) / 16) & 1; t = s ? 0.88f : 0.08f; float wear = fbm((float)x, (float)y, 600, 4); if (wear < 0.4f) t = lerpf(t, 0.45f, 0.7f); t += sp * 0.12f; } break;
            case T_WINDOWS: {
                int wx = x % 32, wy = y % 32; bool lit = hashf(x / 32, y / 32, 55) > 0.45f;
                if (wx >= 6 && wx < 26 && wy >= 5 && wy < 27) t = lit ? 0.86f + sp * 0.15f - (wy - 5) * 0.004f : 0.1f + (wy - 5) * 0.008f + n * 0.12f + sp * 0.06f;
                else if (wx >= 4 && wx < 28 && wy >= 3 && wy < 29) t = 0.2f + sp * 0.06f;
                else t = 0.42f + (n - 0.5f) * 0.4f + sp * 0.1f;
            } break;
            case T_BRICK: {
                int row = y / 8, off = (row & 1) * 8, bx = (x + off) % 16;
                if (y % 8 == 7 || bx == 15) t = 0.8f + sp * 0.12f;
                else t = 0.42f + (hashf((x + off) / 16, row, 66) - 0.5f) * 0.3f + (n - 0.5f) * 0.3f + sp * 0.12f;
            } break;
            case T_GRATE: {
                if (x < 3 || x > 60 || y < 3 || y > 60) t = 0.62f + sp * 0.12f;
                else if (x % 6 < 3) t = 0.04f + sp * 0.05f;
                else t = 0.55f + (n - 0.5f) * 0.35f + sp * 0.1f;
            } break;
            case T_FLAT: t = 0.5f; break;
            case T_STATIC: t = hashf(x, y, 4242) * 0.9f + ((y & 1) ? 0.0f : 0.1f); break;
            }
            field[y * TEXN + x] = t;
        }
        if (L == T_GROUND) {   // a couple of cracks
            for (int c = 0; c < 3; c++) {
                float x = r.r(4, 60), y = r.r(4, 60), a = r.r(0, 2 * PI);
                for (int s = 0; s < 40; s++) { int ix = ((int)x + 64) & 63, iy = ((int)y + 64) & 63; field[iy * TEXN + ix] *= 0.35f; a += r.r(-0.6f, 0.6f); x += cosf(a); y += sinf(a); }
            }
        }
        for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
            float t = clampf(field[y * TEXN + x], 0, 1);
            int idx = (int)floorf(t * 15.0f + BAYER4[(y & 3) * 4 + (x & 3)] / 16.0f); idx = idx < 0 ? 0 : idx > 15 ? 15 : idx;
            u8* p = &out[((L * TEXN + y) * TEXN + x) * 4]; p[0] = pal[idx][0]; p[1] = pal[idx][1]; p[2] = pal[idx][2]; p[3] = 255;
        }
    }
}
static void genFont(std::vector<u8>& out, int& W, int& H) {
    HDC dc = CreateCompatibleDC(0);
    HFONT f = CreateFontA(12, 8, 0, 0, FW_NORMAL, 0, 0, 0, OEM_CHARSET, OUT_RASTER_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Terminal");
    SelectObject(dc, f); TEXTMETRICA tm; GetTextMetricsA(dc, &tm);
    fontCW = std::max(4, (int)tm.tmAveCharWidth); fontCH = std::max(6, (int)tm.tmHeight);
    W = 16 * fontCW; H = 8 * fontCH;
    BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void* bits = 0; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); SelectObject(dc, bm); SelectObject(dc, f);
    memset(bits, 0, W * H * 4); SetTextColor(dc, RGB(255, 255, 255)); SetBkColor(dc, RGB(0, 0, 0)); SetBkMode(dc, OPAQUE);
    for (int c = 32; c < 127; c++) { char ch = (char)c; TextOutA(dc, (c & 15) * fontCW, (c >> 4) * fontCH, &ch, 1); }
    GdiFlush();
    out.assign(W * H, 0); const u8* px = (const u8*)bits;
    for (int i = 0; i < W * H; i++) out[i] = px[i * 4 + 1] > 128 ? 255 : 0;
    g_fontBits = out; g_fontW = W;
    for (int y = 0; y < fontCH; y++) for (int x = 0; x < fontCW; x++) out[y * W + x] = 255;   // glyph 0 = solid block for rects
    DeleteObject(bm); DeleteObject(f); DeleteDC(dc);
}

static void uploadImage(Img& img, const void* data, size_t bytes, int w, int h, int layers) {
    u8* map; VkBuffer st = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &map); memcpy(map, data, bytes);
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = cpool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    VkCommandBuffer c; VKC(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, layers, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkBufferImageCopy r = {}; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = layers; r.imageExtent = { (u32)w, (u32)h, 1 };
    vkCmdCopyBufferToImage(c, st, img.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, layers, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    VKC(vkEndCommandBuffer(c)); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));   // staging buffer leaks; done twice at startup
}

// ---- screenshots: read the scene + UI images back, composite them like comp.frag does, write a PNG (stored deflate)
static u32 crc32b(const u8* d, size_t n, u32 c = 0) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (pos < raw.size() || pos == 0) {
        size_t n = std::min<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size();
        z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n; if (last) break;
    }
    u32 ad = (b << 16) | a; z.push_back(ad >> 24); z.push_back(ad >> 16); z.push_back(ad >> 8); z.push_back(ad);
    FILE* f = fopen(path, "wb"); if (!f) return;
    auto be = [&](u32 v) { u8 x[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(x, 1, 4, f); };
    auto chunk = [&](const char* ty, const u8* d, size_t n) { be((u32)n); fwrite(ty, 1, 4, f); if (n) fwrite(d, 1, n, f); u32 c = crc32b((const u8*)ty, 4); c = crc32b(d, n, c); be(c); };
    const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f);
    u8 ih[13] = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 };
    chunk("IHDR", ih, 13); chunk("IDAT", z.data(), z.size()); chunk("IEND", 0, 0); fclose(f);
}
// call after a frame was submitted: both images are in SHADER_READ_ONLY layout then
static void saveScreenshot(const char* path, bool dither) {
    VKC(vkDeviceWaitIdle(dev));
    static u8* map = 0; static VkBuffer buf; size_t sBytes = (size_t)SW * SH * 4, uBytes = (size_t)UIW * UIH * 4;
    if (!map) buf = makeBuf(sBytes + uBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &map);
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = cpool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    VkCommandBuffer c; VKC(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    Img* imgs[2] = { &sceneImg, &uiImg }; int ws[2] = { SW, UIW }, hs[2] = { SH, UIH }; VkDeviceSize offs[2] = { 0, sBytes };
    for (int i = 0; i < 2; i++) {
        barrier(c, imgs[i]->i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        VkBufferImageCopy r = {}; r.bufferOffset = offs[i]; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageExtent = { (u32)ws[i], (u32)hs[i], 1 };
        vkCmdCopyImageToBuffer(c, imgs[i]->i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &r);
        barrier(c, imgs[i]->i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    VKC(vkEndCommandBuffer(c)); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q)); vkFreeCommandBuffers(dev, cpool, 1, &c);
    const int W = 1280, H = 720; std::vector<u8> out((size_t)W * H * 3); const u8* s = map; const u8* u = map + sBytes;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        const u8* sp = s + ((size_t)(y * SH / H) * SW + x * SW / W) * 4; const u8* up = u + ((size_t)(y * UIH / H) * UIW + x * UIW / W) * 4;
        int sx = x * SW / W, sy = y * SH / H; static const int bay[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
        float d = (bay[(sy & 3) * 4 + (sx & 3)] + 0.5f) / 16.0f;
        for (int k = 0; k < 3; k++) {   // same post dither as comp.frag
            int sv = sp[k]; if (dither) sv = (int)(std::min(floorf(sv / 255.0f * 31 + d), 31.0f) / 31 * 255 + 0.5f);
            out[((size_t)y * W + x) * 3 + k] = (u8)std::min(255, sv * (255 - up[3]) / 255 + up[k]);
        }
    }
    writePng(path, out.data(), W, H);
}

static void initVulkan(HINSTANCE hi) {
    HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
    vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
    VK_GLOBAL(X)
#undef X
    u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
    if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "Pro Grappler 2"; ai.apiVersion = VK_API_VERSION_1_3;
    const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
    VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
    VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
    VK_INST(X)
#undef X
    VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = g_hwnd; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
    u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
    for (u32 i = 0; i < n; i++) {
        VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13;
        vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
        u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
        for (u32 j = 0; j < k; j++) {
            VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
            int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1;
            if (score > best) { best = score; pd = pds[i]; qf = j; } break;
        }
    }
    if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
    VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE;
    const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx;
    VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
    VK_DEV(X)
#undef X
    vkGetDeviceQueue(dev, qf, 0, &q);

    u32 fc = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &fc, 0); std::vector<VkSurfaceFormatKHR> fmts(fc + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &fc, fmts.data());
    scFmt = fc ? fmts[0].format : VK_FORMAT_B8G8R8A8_UNORM;
    for (u32 i = 0; i < fc; i++) if (fmts[i].format == VK_FORMAT_B8G8R8A8_UNORM || fmts[i].format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = fmts[i].format; break; }

    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &cpool));
    VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; cai.commandPool = cpool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = FIF; VKC(vkAllocateCommandBuffers(dev, &cai, cb));
    for (int i = 0; i < FIF; i++) {
        VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fci, 0, &fence[i]));
        VkSemaphoreCreateInfo sci = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &sci, 0, &semAcq[i]));
        vbuf[i] = makeBuf(VBYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, &vmap[i]);
    }
    sceneImg = makeImg(SW, SH, 1, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    depthImg = makeImg(SW, SH, 1, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    uiImg = makeImg(UIW, UIH, 1, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    std::vector<u8> tex; genTextures(tex);
    texImg = makeImg(TEXN, TEXN, LAYERS, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    uploadImage(texImg, tex.data(), tex.size(), TEXN, TEXN, LAYERS);
    std::vector<u8> font; int fw, fh; genFont(font, fw, fh);
    fontImg = makeImg(fw, fh, 1, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    uploadImage(fontImg, font.data(), font.size(), fw, fh, 1);

    VkSamplerCreateInfo smp = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smp.magFilter = smp.minFilter = VK_FILTER_NEAREST; smp.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    smp.addressModeU = smp.addressModeV = smp.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; VKC(vkCreateSampler(dev, &smp, 0, &sampRepeat));
    smp.addressModeU = smp.addressModeV = smp.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &smp, 0, &sampClamp));

    VkDescriptorSetLayoutBinding b[2] = {}; for (int i = 0; i < 2; i++) { b[i].binding = i; b[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; }
    VkDescriptorSetLayoutCreateInfo lci = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lci.bindingCount = 2; lci.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &lci, 0, &dsl));
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4 }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 2; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
    VkDescriptorPool dp; VKC(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
    VkDescriptorSetLayout ls[2] = { dsl, dsl }; VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 2; dai.pSetLayouts = ls;
    VkDescriptorSet sets[2]; VKC(vkAllocateDescriptorSets(dev, &dai, sets)); dsWorld = sets[0]; dsComp = sets[1];
    VkDescriptorImageInfo ii[4] = { { sampRepeat, texImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { sampClamp, fontImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
                                    { sampClamp, sceneImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { sampClamp, uiImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
    VkWriteDescriptorSet w[4] = {};
    for (int i = 0; i < 4; i++) { w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[i].dstSet = i < 2 ? dsWorld : dsComp; w[i].dstBinding = i & 1; w[i].descriptorCount = 1; w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &ii[i]; }
    vkUpdateDescriptorSets(dev, 4, w, 0, 0);
    VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC) };
    VkPipelineLayoutCreateInfo plci = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; plci.setLayoutCount = 1; plci.pSetLayouts = &dsl; plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &pcr;
    VKC(vkCreatePipelineLayout(dev, &plci, 0, &pl));
    pWorld = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 1, false, 1);
    pFlat = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 2, false, 1);
    pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, CF, 0, true, 2);
    pComp = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_comp_frag, sizeof spv_comp_frag, scFmt, 0, false, 0);
    createSwapchain();
}

// ---------------------------------------------------------------- cameras
static float g_fx[4] = { 0, 1, 1, 1 };   // per-camera PSX settings: affine, jitter, dither (filled from params each frame)
static WorldPC camPersp(V3 eye, float yaw, float pitch, float roll, float fovDeg, float fogNear, float fogFar, float aspect) {
    WorldPC pc = {};
    float cp = cosf(pitch);
    V3 f = v3(sinf(yaw) * cp, sinf(pitch), cosf(yaw) * cp), rr = rightOf(yaw), u = cross(f, rr);
    float cr = cosf(roll), sr = sinf(roll); V3 r2 = rr * cr + u * sr, u2 = u * cr - rr * sr;
    float zn = 0.05f, zf = 400.0f, sy = 1.0f / tanf(fovDeg * PI / 360.0f), sx = sy / aspect;
    float A = zf / (zf - zn), B = -zf * zn / (zf - zn);
    float rows[4][4] = { { r2.x * sx, r2.y * sx, r2.z * sx, -dot(r2, eye) * sx }, { -u2.x * sy, -u2.y * sy, -u2.z * sy, dot(u2, eye) * sy },
                         { f.x * A, f.y * A, f.z * A, -dot(f, eye) * A + B }, { f.x, f.y, f.z, -dot(f, eye) } };
    for (int c = 0; c < 4; c++) for (int rw = 0; rw < 4; rw++) pc.vp[c * 4 + rw] = rows[rw][c];
    pc.fog[0] = std::min(fogNear, fogFar - 0.5f); pc.fog[1] = fogFar; pc.fog[2] = g_fx[1]; pc.fog[3] = g_fx[2];
    pc.res[0] = SW; pc.res[1] = SH; pc.res[2] = g_fx[3]; pc.res[3] = 31; pc.cam[0] = eye.x; pc.cam[1] = eye.y; pc.cam[2] = eye.z;
    return pc;
}
// orthographic camera looking at c from yaw/pitch (pitch < 0 looks down); halfH in world units
static WorldPC camOrtho(V3 c, float yaw, float pitch, float halfH, float aspect) {
    WorldPC pc = {};
    float cp = cosf(pitch);
    V3 f = v3(sinf(yaw) * cp, sinf(pitch), cosf(yaw) * cp), r = rightOf(yaw), u = cross(f, r);
    float halfW = halfH * aspect, D = 300.0f;
    float rows[4][4] = { { r.x / halfW, r.y / halfW, r.z / halfW, -dot(r, c) / halfW }, { -u.x / halfH, -u.y / halfH, -u.z / halfH, dot(u, c) / halfH },
                         { f.x / (2 * D), f.y / (2 * D), f.z / (2 * D), 0.5f - dot(f, c) / (2 * D) }, { 0, 0, 0, 1 } };
    for (int k = 0; k < 4; k++) for (int rw = 0; rw < 4; rw++) pc.vp[k * 4 + rw] = rows[rw][k];
    pc.fog[0] = 9000; pc.fog[1] = 10000; pc.fog[2] = 0; pc.fog[3] = g_fx[2];
    pc.res[0] = SW; pc.res[1] = SH; pc.res[2] = g_fx[3]; pc.res[3] = 31; V3 e = c - f * D; pc.cam[0] = e.x; pc.cam[1] = e.y; pc.cam[2] = e.z;
    return pc;
}
static WorldPC camIdentity() {
    WorldPC pc = {}; pc.vp[0] = pc.vp[5] = pc.vp[10] = pc.vp[15] = 1; pc.fog[0] = 9000; pc.fog[1] = 10000; pc.res[0] = SW; pc.res[1] = SH; pc.res[2] = g_fx[3]; pc.res[3] = 31; return pc;
}
// world point -> UI pixel (640x360); false if behind the camera
static bool projectUI(const WorldPC& pc, V3 p, float& x, float& y) {
    float v[4] = { p.x, p.y, p.z, 1 }, o[4] = { 0, 0, 0, 0 };
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[r] += pc.vp[c * 4 + r] * v[c];
    if (o[3] <= 0.01f) return false;
    x = (o[0] / o[3] * 0.5f + 0.5f) * UIW; y = (o[1] / o[3] * 0.5f + 0.5f) * UIH; return true;
}

// ---------------------------------------------------------------- mesh building
static std::vector<WV> g_wv; static std::vector<UV> g_uv;
// A draw segment: one camera + viewport. flat = drawn without depth test/write, in order (for the ground and
// map layers that lie on y=0, so jittered vertices can never z-fight with what stands on them).
struct Seg { u32 first, count; WorldPC pc; int x, y, w, h; bool clear, flat; float cr, cg, cb; };
static std::vector<Seg> g_segs;
static void beginSeg(const WorldPC& pc, int x = 0, int y = 0, int w = SW, int h = SH, bool clear = false, V3 col = { 0, 0, 0 }) {
    Seg s = {}; s.first = (u32)g_wv.size(); s.pc = pc; s.pc.res[0] = (float)w; s.pc.res[1] = (float)h; s.x = x; s.y = y; s.w = w; s.h = h; s.clear = clear; s.cr = col.x; s.cg = col.y; s.cb = col.z; g_segs.push_back(s);
}
static void endSeg() { g_segs.back().count = (u32)g_wv.size() - g_segs.back().first; }
// end the current segment's flat part and continue with depth-tested geometry, same camera and viewport
static void flatDone() { endSeg(); Seg s = g_segs.back(); g_segs.back().flat = true; s.first = (u32)g_wv.size(); s.count = 0; s.clear = false; s.flat = false; g_segs.push_back(s); }

static float g_uo = 0, g_vo = 0;   // uv offset applied by quad() (animated screens)
static const V3 LIGHT = { 0.45f, 0.8f, -0.4f };
static u8 cb8(float v) { v = clampf(v, 0, 1); return (u8)(v * 255 + 0.5f); }
static void wvtx(V3 p, float u, float v, int layer, V3 c) { g_wv.push_back({ p.x, p.y, p.z, u, v, (float)layer, cb8(c.x), cb8(c.y), cb8(c.z), 255 }); }
// A quad subdivided into <=1.5m pieces (as PSX games did, to keep affine warping in check). shade: 0..1, 0.5 = texture as is.
static float g_quadMax = 1.5f;   // max piece size; raise it to see raw affine warping on big faces
static void quad(V3 o, V3 eu, V3 ev, float tpm, int layer, V3 tint, float shade, float aoBottom) {
    float lu = len(eu), lv = len(ev); int nu = std::max(1, (int)ceilf(lu / g_quadMax)), nv = std::max(1, (int)ceilf(lv / g_quadMax));
    auto P = [&](float s, float t) { return o + eu * s + ev * t; };
    auto C = [&](float t) { float k = shade * lerpf(aoBottom, 1.0f, t); return v3(tint.x * k, tint.y * k, tint.z * k); };
    for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
        float s0 = (float)i / nu, s1 = (float)(i + 1) / nu, t0 = (float)j / nv, t1 = (float)(j + 1) / nv;
        float u0 = s0 * lu * tpm + g_uo, u1 = s1 * lu * tpm + g_uo, v0 = t0 * lv * tpm + g_vo, v1 = t1 * lv * tpm + g_vo;
        wvtx(P(s0, t0), u0, v0, layer, C(t0)); wvtx(P(s1, t0), u1, v0, layer, C(t0)); wvtx(P(s1, t1), u1, v1, layer, C(t1));
        wvtx(P(s0, t0), u0, v0, layer, C(t0)); wvtx(P(s1, t1), u1, v1, layer, C(t1)); wvtx(P(s0, t1), u0, v1, layer, C(t1));
    }
}
static float faceShade(V3 n) { return 0.5f * (0.62f + 0.38f * std::max(0.0f, dot(n, norm(LIGHT)))); }
static void box(V3 c, V3 ax, V3 az, float hl, float hw, float y0, float y1, int layTop, int laySide, V3 tint, float tpm, float ao) {
    V3 up = v3(0, 1, 0), b = v3(c.x, y0, c.z), h = up * (y1 - y0);
    quad(b - ax * hl - az * hw + h, ax * (2 * hl), az * (2 * hw), tpm, layTop, tint, 0.5f, 1.0f);
    quad(b - ax * hl - az * hw, ax * (2 * hl), h, tpm, laySide, tint, faceShade(az * -1), ao);
    quad(b + ax * hl + az * hw, ax * (-2 * hl), h, tpm, laySide, tint, faceShade(az), ao);
    quad(b + ax * hl - az * hw, az * (2 * hw), h, tpm, laySide, tint, faceShade(ax), ao);
    quad(b - ax * hl + az * hw, az * (-2 * hw), h, tpm, laySide, tint, faceShade(ax * -1), ao);
}
// a thin box running from a to b in any 3D direction, with its top surface on the a-b line
static void bar(V3 a, V3 b, float w, int layer, V3 tint) {
    V3 d = b - a; if (len(d) < 1e-4f) return; V3 dn = norm(d);
    V3 side = norm(v3(dn.z, 0, -dn.x)); if (len(side) < 0.5f) side = v3(1, 0, 0);
    V3 up = norm(cross(side, dn)); if (up.y < 0) up = up * -1;
    quad(a - side * w, d, side * (2 * w), 1.0f, layer, tint, 0.5f, 1.0f);
    quad(a - side * w - up * (2 * w), d, side * (2 * w), 1.0f, layer, tint, 0.3f, 1.0f);
    quad(a - side * w - up * (2 * w), d, up * (2 * w), 1.0f, layer, tint, faceShade(side * -1), 1.0f);
    quad(a + side * w - up * (2 * w), d, up * (2 * w), 1.0f, layer, tint, faceShade(side), 1.0f);
}
static void tri(V3 a, V3 b, V3 c, int layer, V3 tint, float tpm) {
    auto uv = [&](V3 p, float& u, float& v) { u = (p.x + p.z) * tpm; v = p.y * tpm; };
    float u, v; uv(a, u, v); wvtx(a, u, v, layer, tint); uv(b, u, v); wvtx(b, u, v, layer, tint); uv(c, u, v); wvtx(c, u, v, layer, tint);
}
// flat-coloured triangle fan (colour is the final colour: T_FLAT is 0.5 grey and the shader doubles it)
static void fan(V3 c, const std::vector<V3>& ring, V3 col) {
    for (size_t i = 0; i < ring.size(); i++) { wvtx(c, 0, 0, T_FLAT, col); wvtx(ring[i], 0, 0, T_FLAT, col); wvtx(ring[(i + 1) % ring.size()], 0, 0, T_FLAT, col); }
}
static void flatQuad(V3 a, V3 b, V3 c, V3 d, V3 col) {
    wvtx(a, 0, 0, T_FLAT, col); wvtx(b, 0, 0, T_FLAT, col); wvtx(c, 0, 0, T_FLAT, col);
    wvtx(a, 0, 0, T_FLAT, col); wvtx(c, 0, 0, T_FLAT, col); wvtx(d, 0, 0, T_FLAT, col);
}

// ---------------------------------------------------------------- UI
static void uiRect(float x, float y, float w, float h, u32 rgba) {
    float u = (fontCW * 0.5f) / (16 * fontCW), v = (fontCH * 0.5f) / (8 * fontCH);
    u8 r = rgba >> 24, g = rgba >> 16, b = rgba >> 8, a = rgba;
    UV q[6] = { { x, y, u, v, r, g, b, a }, { x + w, y, u, v, r, g, b, a }, { x + w, y + h, u, v, r, g, b, a }, { x, y, u, v, r, g, b, a }, { x + w, y + h, u, v, r, g, b, a }, { x, y + h, u, v, r, g, b, a } };
    g_uv.insert(g_uv.end(), q, q + 6);
}
static void uiFrame(float x, float y, float w, float h, u32 bg, u32 border) {
    uiRect(x, y, w, h, bg); uiRect(x, y, w, 1, border); uiRect(x, y + h - 1, w, 1, border); uiRect(x, y, 1, h, border); uiRect(x + w - 1, y, 1, h, border);
}
static void uiText(float x, float y, const char* s, u32 rgba, int scale = 1, bool shadow = true) {
    if (shadow) uiText(x + scale, y + scale, s, 0x000000ff, scale, false);
    u8 r = rgba >> 24, g = rgba >> 16, b = rgba >> 8, a = rgba; float W = 16.0f * fontCW, H = 8.0f * fontCH; float cw = (float)fontCW * scale, ch = (float)fontCH * scale;
    for (; *s; s++, x += cw) {
        int c = (u8)*s; if (c <= 32 || c > 126) continue;
        float u0 = (c & 15) * fontCW / W, v0 = (c >> 4) * fontCH / H, u1 = u0 + fontCW / W, v1 = v0 + fontCH / H; float x1 = x + cw, y1 = y + ch;
        UV q[6] = { { x, y, u0, v0, r, g, b, a }, { x1, y, u1, v0, r, g, b, a }, { x1, y1, u1, v1, r, g, b, a }, { x, y, u0, v0, r, g, b, a }, { x1, y1, u1, v1, r, g, b, a }, { x, y1, u0, v1, r, g, b, a } };
        g_uv.insert(g_uv.end(), q, q + 6);
    }
}
static float textW(const char* s, int scale = 1) { return (float)strlen(s) * fontCW * scale; }
static void uiTextC(float y, const char* s, u32 rgba, int scale = 1) { uiText(floorf(UIW / 2 - textW(s, scale) / 2), y, s, rgba, scale); }
static void uiTextCx(float cx, float y, const char* s, u32 rgba, int scale = 1) { uiText(floorf(cx - textW(s, scale) / 2), y, s, rgba, scale); }
static void uiTextf(float x, float y, u32 rgba, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); uiText(x, y, b, rgba); }
static void uiPadlock(float x, float y, u32 col) {   // 12x14 padlock
    uiRect(x + 2, y, 8, 2, col); uiRect(x + 2, y, 2, 6, col); uiRect(x + 8, y, 2, 6, col);
    uiRect(x, y + 5, 12, 9, col); uiRect(x + 5, y + 8, 2, 3, 0x000000d0);
}
