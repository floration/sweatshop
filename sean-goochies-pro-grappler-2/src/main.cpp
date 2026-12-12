// Sean Goochie's Pro Grappler 2 - first-person PSX-style skate/grind prototype.
// Raw C++17 + Vulkan 1.3 (vulkan-1.dll loaded at runtime), Win32 window/input. No external libraries.
// Scene renders at 428x240, UI at 640x360, both composited (nearest) onto the window.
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
static float len(V3 a) { return sqrtf(dot(a, a)); }
static V3 norm(V3 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : v3(0, 0, 0); }
static float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static const float PI = 3.14159265f;
static float wrapAngle(float a) { while (a > PI) a -= 2 * PI; while (a < -PI) a += 2 * PI; return a; }
static V3 fwdOf(float yaw) { return { sinf(yaw), 0, cosf(yaw) }; }
static V3 rightOf(float yaw) { return { cosf(yaw), 0, -sinf(yaw) }; }

static u32 hash3(int a, int b, int c) {
    u32 h = (u32)a * 374761393u + (u32)b * 668265263u + (u32)c * 2147483647u + 0x9e3779b9u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
static float hashf(int a, int b, int c) { return (hash3(a, b, c) & 0xffffff) / 16777216.0f; }
struct Rng { u32 s; u32 next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (next() & 0xffffff) / 16777216.0f; } float r(float a, float b) { return a + (b - a) * f(); } };

// ---------------------------------------------------------------- debug parameters
struct Param { const char* name; float v, def, mn, mx, step; const char* fmt; };
enum { P_SPEED, P_PUSH, P_ACCEL, P_TURN, P_BRAKE, P_ROLLFRIC, P_JUMP, P_GRAV, P_AIRSTEER, P_LOCK, P_HOP, P_GFRIC,
       P_FOGNEAR, P_FOGFAR, P_FOV, P_AFFINE, P_JITTER, P_DITHER, P_COUNT };
static Param prm[P_COUNT] = {
    { "move speed",      8.0f,  8.0f, 0.5f, 40.0f, 0.5f,  "%.1f m/s" },
    { "push speed (W)", 12.0f, 12.0f, 0.5f, 60.0f, 0.5f,  "%.1f m/s" },
    { "accel time",      1.2f,  1.2f, 0.05f, 6.0f, 0.05f, "%.2f s" },
    { "turn speed",    140.0f, 140.0f, 10.0f, 720.0f, 5.0f, "%.0f deg/s" },
    { "brake to stop",   0.5f,  0.5f, 0.05f, 5.0f, 0.05f, "%.2f s" },
    { "roll friction",   1.5f,  1.5f, 0.0f, 20.0f, 0.1f,  "%.1f m/s2" },
    { "jump height",     1.2f,  1.2f, 0.1f, 8.0f, 0.05f,  "%.2f m" },
    { "gravity",        22.0f, 22.0f, 2.0f, 80.0f, 0.5f,  "%.1f m/s2" },
    { "air steer",       0.5f,  0.5f, 0.0f, 1.0f, 0.05f,  "%.2f" },
    { "grind lock range",1.5f,  1.5f, 0.2f, 6.0f, 0.1f,   "%.1f m" },
    { "grind hop height",0.9f,  0.9f, 0.1f, 6.0f, 0.05f,  "%.2f m" },
    { "grind friction",  0.3f,  0.3f, 0.0f, 10.0f, 0.1f,  "%.1f m/s2" },
    { "fog start",       4.0f,  4.0f, 0.0f, 200.0f, 0.5f, "%.1f m" },
    { "fog distance",   22.0f, 22.0f, 2.0f, 200.0f, 0.5f, "%.1f m" },
    { "fov",            75.0f, 75.0f, 30.0f, 130.0f, 1.0f, "%.0f deg" },
    { "affine warp",     1.0f,  1.0f, 0.0f, 1.0f, 0.05f,  "%.2f" },
    { "vertex jitter",   1.0f,  1.0f, 0.0f, 8.0f, 0.25f,  "%.2f px" },
    { "dither",          1.0f,  1.0f, 0.0f, 1.0f, 1.0f,   "%.0f" },
};
#define PV(i) prm[i].v
static char g_cfgPath[MAX_PATH];
static void saveCfg() {
    FILE* f = fopen(g_cfgPath, "w"); if (!f) return;
    for (int i = 0; i < P_COUNT; i++) fprintf(f, "%s=%g\n", prm[i].name, prm[i].v);
    fclose(f);
}
static void loadCfg() {
    FILE* f = fopen(g_cfgPath, "r"); if (!f) return; char line[256];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '='); if (!eq) continue; *eq = 0;
        for (int i = 0; i < P_COUNT; i++) if (!strcmp(line, prm[i].name)) prm[i].v = clampf((float)atof(eq + 1), prm[i].mn, prm[i].mx);
    }
    fclose(f);
}

// ---------------------------------------------------------------- world objects
// kind 0 = concrete ledge (coping on the long edges), 1 = rail, 2 = box/platform (hazard sides)
struct Obj { float cx, cz, y1, hl, hw, ang; int kind; int id; float tr, tg, tb; };
struct Edge { V3 a, b; int id; };
static const float CELL = 24.0f;
static std::vector<Obj> g_spawn;

static void addSpawn(int kind, float x, float z, float h, float hl, float hw, float angDeg, float tr = 1, float tg = 1, float tb = 1) {
    Obj o = { x, z, h, hl, hw, angDeg * PI / 180.0f, kind, (int)g_spawn.size() + 1, tr, tg, tb }; g_spawn.push_back(o);
}
static void buildSpawn() {
    addSpawn(0,   3.0f, 14.0f, 0.50f, 6.0f, 0.30f, 90);
    addSpawn(0,  -3.5f, 16.0f, 0.40f, 7.0f, 0.35f, 90, 1.0f, 0.55f, 0.5f);     // red curb
    addSpawn(1,   0.0f, 34.0f, 0.70f, 7.0f, 0.04f, 70);
    addSpawn(2,  10.0f, 30.0f, 0.60f, 2.0f, 2.0f, 0);
    addSpawn(1,   0.0f, 48.0f, 0.85f, 10.0f, 0.04f, 0);
    addSpawn(2, -11.0f, 26.0f, 0.90f, 3.0f, 3.0f, 15);
    addSpawn(0,  12.0f, 12.0f, 1.00f, 5.0f, 0.40f, 60, 0.6f, 0.75f, 1.0f);
    addSpawn(0,  -8.0f, 44.0f, 0.55f, 9.0f, 0.30f, 135);
    addSpawn(0,   0.0f, -10.0f, 0.30f, 8.0f, 0.25f, 0, 1.0f, 0.9f, 0.45f);
    addSpawn(1, -14.0f, 6.0f, 0.60f, 8.0f, 0.04f, 90);
    addSpawn(0,  20.0f, 30.0f, 0.45f, 10.0f, 0.30f, 90);
    addSpawn(1,  23.0f, 30.0f, 0.65f, 10.0f, 0.04f, 90);                      // rail beside a ledge
}
static void cellObjs(int cx, int cz, std::vector<Obj>& out) {
    if (abs(cx) <= 2 && abs(cz) <= 2) return;   // spawn area is hand placed
    Rng r = { hash3(cx, cz, 77) | 1 }; r.next(); r.next();
    int n = 1 + (int)(r.f() * 2.6f);
    for (int k = 0; k < n; k++) {
        Obj o = {}; o.id = (int)(hash3(cx, cz, k) & 0x0fffffff) + 1000; o.tr = o.tg = o.tb = 1;
        o.cx = cx * CELL + r.r(-8, 8); o.cz = cz * CELL + r.r(-8, 8); o.ang = r.r(0, PI);
        float t = r.f();
        if (t < 0.45f) { o.kind = 0; o.hl = r.r(2.5f, 8); o.hw = r.r(0.22f, 0.5f); o.y1 = r.r(0.3f, 0.9f);
            float c = r.f(); if (c < 0.2f) { o.tg = 0.55f; o.tb = 0.5f; } else if (c < 0.3f) { o.tb = 0.45f; o.tg = 0.9f; } else if (c < 0.4f) { o.tr = 0.6f; o.tg = 0.75f; } }
        else if (t < 0.8f) { o.kind = 1; o.hl = r.r(3, 9); o.hw = 0.04f; o.y1 = r.r(0.45f, 1.0f); }
        else { o.kind = 2; o.hl = r.r(1.5f, 4); o.hw = r.r(1.5f, 4); o.y1 = r.r(0.4f, 1.2f); }
        out.push_back(o);
    }
}
static void gather(float x, float z, int radius, std::vector<Obj>& out) {
    out = g_spawn;
    int cx = (int)floorf(x / CELL + 0.5f), cz = (int)floorf(z / CELL + 0.5f);
    for (int j = -radius; j <= radius; j++) for (int i = -radius; i <= radius; i++) cellObjs(cx + i, cz + j, out);
}
static void axes(const Obj& o, V3& ax, V3& az) { ax = v3(cosf(o.ang), 0, sinf(o.ang)); az = v3(-sinf(o.ang), 0, cosf(o.ang)); }
static void edgesOf(const Obj& o, std::vector<Edge>& out) {
    V3 ax, az; axes(o, ax, az); V3 c = v3(o.cx, o.y1, o.cz);
    if (o.kind == 1) { out.push_back({ c - ax * o.hl, c + ax * o.hl, o.id * 8 }); return; }
    V3 p[4] = { c - ax * o.hl - az * o.hw, c + ax * o.hl - az * o.hw, c + ax * o.hl + az * o.hw, c - ax * o.hl + az * o.hw };
    for (int i = 0; i < 4; i++) out.push_back({ p[i], p[(i + 1) & 3], o.id * 8 + i });
}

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
 X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\nline %d", (int)r_, #e, __LINE__); } while (0)

struct WV { float x, y, z, u, v, l; u8 r, g, b, a; };     // 28 bytes
struct UV { float x, y, u, v; u8 r, g, b, a; };          // 20 bytes
struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
struct WorldPC { float vp[16]; float fog[4]; float res[4]; float cam[4]; };

static const int SW = 428, SH = 240, UIW = 640, UIH = 360, FIF = 2, TEXN = 64, LAYERS = 5;
static const VkDeviceSize VBYTES = 12 * 1024 * 1024;
static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;

static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev; static VkQueue q; static u32 qf; static VkSurfaceKHR surf;
static VkPhysicalDeviceMemoryProperties mp;
static VkSwapchainKHR sc; static VkFormat scFmt; static VkExtent2D scExt; static std::vector<VkImage> scImg; static std::vector<VkImageView> scView; static std::vector<VkSemaphore> semDone;
static bool swapOk = false;
static VkCommandPool cpool; static VkCommandBuffer cb[FIF]; static VkFence fence[FIF]; static VkSemaphore semAcq[FIF]; static int fi = 0;
static VkBuffer vbuf[FIF]; static u8* vmap[FIF];
static Img sceneImg, depthImg, uiImg, texImg, fontImg;
static VkSampler sampRepeat, sampClamp; static VkDescriptorSetLayout dsl; static VkDescriptorSet dsWorld, dsComp; static VkPipelineLayout pl;
static VkPipeline pWorld, pUi, pComp;
static int fontCW = 8, fontCH = 12;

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
static VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, bool depth, bool blend, int layout) {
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
    VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = depth; dss.depthWriteEnable = depth; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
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
    };
    for (int L = 0; L < LAYERS; L++) {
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
            case 0: {
                t = 0.52f + (n - 0.5f) * 0.7f + sp * 0.18f;
                float stain = fbm(x + 17.0f, y + 5.0f, 300, 2); if (stain < 0.38f) t -= (0.38f - stain) * 1.6f;
                if (x == 0 || y == 0) t *= 0.25f; else if (x == 1 || y == 1 || x == 63 || y == 63) t *= 0.75f;
            } break;
            case 1: t = 0.55f + (n - 0.5f) * 0.6f + sp * 0.15f; if (y % 21 == 0) t -= 0.18f; if (hashf(x / 3, y, 5) > 0.97f) t -= 0.25f; break;
            case 2: { float wax = fbm(x * 0.25f, (float)y, 400, 8); t = 0.6f + (n - 0.5f) * 0.5f + sp * 0.12f - (wax > 0.55f ? (wax - 0.55f) * 1.8f : 0); } break;
            case 3: { float br = vnoise(x / 16.0f, (float)y, 64, 7); t = 0.55f + (br - 0.5f) * 0.35f + sp * 0.1f; float rust = fbm((float)x, (float)y, 500, 4);
                      if (rust < 0.4f) t = std::min(t, 0.08f + rust * 0.3f + sp * 0.1f); if (y < 6) t += 0.25f; } break;
            case 4: { bool s = ((x + y) / 16) & 1; t = s ? 0.88f : 0.08f; float wear = fbm((float)x, (float)y, 600, 4); if (wear < 0.4f) t = lerpf(t, 0.45f, 0.7f); t += sp * 0.12f; } break;
            }
            field[y * TEXN + x] = t;
        }
        if (L == 0) {   // a couple of cracks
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
    sceneImg = makeImg(SW, SH, 1, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    depthImg = makeImg(SW, SH, 1, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    uiImg = makeImg(UIW, UIH, 1, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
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
    pWorld = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, true, false, 1);
    pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, CF, false, true, 2);
    pComp = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_comp_frag, sizeof spv_comp_frag, scFmt, false, false, 0);
    createSwapchain();
}

// ---------------------------------------------------------------- mesh building
static std::vector<WV> g_wv; static std::vector<UV> g_uv;
static const V3 LIGHT = { 0.45f, 0.8f, -0.4f };
static u8 cb8(float v) { v = clampf(v, 0, 1); return (u8)(v * 255 + 0.5f); }
static void wvtx(V3 p, float u, float v, int layer, V3 c) { g_wv.push_back({ p.x, p.y, p.z, u, v, (float)layer, cb8(c.x), cb8(c.y), cb8(c.z), 255 }); }
// A quad subdivided into <=1.5m pieces (as PSX games did, to keep affine warping in check). shade: 0..1, 0.5 = texture as is.
static void quad(V3 o, V3 eu, V3 ev, float tpm, int layer, V3 tint, float shade, float aoBottom) {
    float lu = len(eu), lv = len(ev); int nu = std::max(1, (int)ceilf(lu / 1.5f)), nv = std::max(1, (int)ceilf(lv / 1.5f));
    auto P = [&](float s, float t) { return o + eu * s + ev * t; };
    auto C = [&](float t) { float k = shade * lerpf(aoBottom, 1.0f, t); return v3(tint.x * k, tint.y * k, tint.z * k); };
    for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
        float s0 = (float)i / nu, s1 = (float)(i + 1) / nu, t0 = (float)j / nv, t1 = (float)(j + 1) / nv;
        float u0 = s0 * lu * tpm, u1 = s1 * lu * tpm, v0 = t0 * lv * tpm, v1 = t1 * lv * tpm;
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
static void objMesh(const Obj& o, int highlightId, float time) {
    V3 ax, az; axes(o, ax, az); V3 c = v3(o.cx, 0, o.cz), tint = v3(o.tr, o.tg, o.tb), metal = v3(1, 1, 1);
    bool hl = highlightId / 8 == o.id; float glow = 1.0f + (hl ? 0.6f + 0.3f * sinf(time * 18) : 0);
    if (o.kind == 0) {
        box(c, ax, az, o.hl, o.hw, 0, o.y1, 2, 1, tint, 1.0f, 0.55f);
        for (int s = -1; s <= 1; s += 2) {   // metal coping along the long edges
            float g = (hl && highlightId % 8 == (s < 0 ? 0 : 2)) ? glow : 1.0f;
            box(c + az * (s * (o.hw - 0.03f)), ax, az, o.hl + 0.005f, 0.035f, o.y1 - 0.06f, o.y1 + 0.012f, 3, 3, metal * g, 1.0f, 0.8f);
        }
    } else if (o.kind == 1) {
        box(c, ax, az, o.hl, o.hw, o.y1 - 0.07f, o.y1, 3, 3, metal * (hl ? glow : 1.0f), 1.0f, 0.7f);
        int posts = std::max(2, (int)ceilf(o.hl * 2 / 3.0f) + 1);
        for (int i = 0; i < posts; i++) { float t = -o.hl + 0.2f + (2 * o.hl - 0.4f) * i / (posts - 1); box(c + ax * t, ax, az, 0.035f, 0.035f, 0, o.y1 - 0.07f, 3, 3, v3(0.7f, 0.7f, 0.75f), 1.0f, 0.5f); }
    } else {
        box(c, ax, az, o.hl, o.hw, 0, o.y1, 2, 4, tint * (hl ? std::min(glow, 1.3f) : 1.0f), 1.0f, 0.6f);
    }
}
static void groundMesh(V3 cam, float radius) {
    const float ts = 2.0f; int R = (int)(radius / ts) + 2; int gx = (int)floorf(cam.x / ts), gz = (int)floorf(cam.z / ts);
    for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) {
        if (dx * dx + dz * dz > (R + 1) * (R + 1)) continue;
        int ix = gx + dx, iz = gz + dz; float x0 = ix * ts, z0 = iz * ts;
        auto tintAt = [&](int a, int b) { float k = 0.5f * (0.78f + 0.22f * hashf(a, b, 3)); return v3(k, k * 0.99f, k * 0.97f); };
        V3 c00 = tintAt(ix, iz), c10 = tintAt(ix + 1, iz), c11 = tintAt(ix + 1, iz + 1), c01 = tintAt(ix, iz + 1);
        V3 p00 = v3(x0, 0, z0), p10 = v3(x0 + ts, 0, z0), p11 = v3(x0 + ts, 0, z0 + ts), p01 = v3(x0, 0, z0 + ts);
        // the slab texture spans one 2m tile, so the joints line up with the tiles
        wvtx(p00, 0, 0, 0, c00); wvtx(p10, 1, 0, 0, c10); wvtx(p11, 1, 1, 0, c11);
        wvtx(p00, 0, 0, 0, c00); wvtx(p11, 1, 1, 0, c11); wvtx(p01, 0, 1, 0, c01);
    }
}

// ---------------------------------------------------------------- UI
static void uiRect(float x, float y, float w, float h, u32 rgba) {
    float u = (fontCW * 0.5f) / (16 * fontCW), v = (fontCH * 0.5f) / (8 * fontCH);
    u8 r = rgba >> 24, g = rgba >> 16, b = rgba >> 8, a = rgba;
    UV q[6] = { { x, y, u, v, r, g, b, a }, { x + w, y, u, v, r, g, b, a }, { x + w, y + h, u, v, r, g, b, a }, { x, y, u, v, r, g, b, a }, { x + w, y + h, u, v, r, g, b, a }, { x, y + h, u, v, r, g, b, a } };
    g_uv.insert(g_uv.end(), q, q + 6);
}
static void uiText(float x, float y, const char* s, u32 rgba, bool shadow = true) {
    if (shadow) uiText(x + 1, y + 1, s, 0x000000ff, false);
    u8 r = rgba >> 24, g = rgba >> 16, b = rgba >> 8, a = rgba; float W = 16.0f * fontCW, H = 8.0f * fontCH;
    for (; *s; s++, x += fontCW) {
        int c = (u8)*s; if (c < 32 || c > 126) continue; if (c == 32) continue;
        float u0 = (c & 15) * fontCW / W, v0 = (c >> 4) * fontCH / H, u1 = u0 + fontCW / W, v1 = v0 + fontCH / H; float x1 = x + fontCW, y1 = y + fontCH;
        UV q[6] = { { x, y, u0, v0, r, g, b, a }, { x1, y, u1, v0, r, g, b, a }, { x1, y1, u1, v1, r, g, b, a }, { x, y, u0, v0, r, g, b, a }, { x1, y1, u1, v1, r, g, b, a }, { x, y1, u0, v1, r, g, b, a } };
        g_uv.insert(g_uv.end(), q, q + 6);
    }
}
static void uiTextf(float x, float y, u32 rgba, const char* fmt, ...) { char b[256]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a); uiText(x, y, b, rgba); }

// ---------------------------------------------------------------- player
enum { ST_GROUND, ST_AIR, ST_GRIND };
static const char* stName[3] = { "ROLLING", "AIR", "GRIND" };
struct Player {
    V3 p, v; float yaw, speed; int st;
    Edge ge; float gt, glen, gdir, gspeed, gtime;   // grind state: distance along edge, direction (+1/-1)
    float buffer, ignoreT; int ignoreId;            // grind input buffer, edge we just left
    V3 camOff; float dip, roll; float lastGrindTime, lastGrindDist, gdist;
} P;
static std::vector<Obj> g_near; static std::vector<Edge> g_edges;
static int g_candidate = -1;   // edge id the grind would lock to right now (for the prompt/highlight)
static const float RADIUS = 0.3f, EYE = 1.55f;

static void respawn() { memset(&P, 0, sizeof P); P.p = v3(0, 0, 0); P.yaw = 0; P.st = ST_GROUND; P.ge.id = -1; P.ignoreId = -1; }

static float supportHeight(V3 p, float maxTop) {
    float h = 0;
    for (auto& o : g_near) {
        if (o.kind == 1 || o.y1 > maxTop || o.y1 <= h) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(p.x - o.cx, 0, p.z - o.cz);
        if (fabsf(dot(d, ax)) <= o.hl && fabsf(dot(d, az)) <= o.hw) h = o.y1;
    }
    return h;
}
static bool collideWalls(float h) {   // pushes the player out of any box side the feet are below the top of; returns true on a hit
    bool hit = false;
    for (auto& o : g_near) {
        if (o.y1 <= P.p.y + 0.02f) continue;
        V3 ax, az; axes(o, ax, az); V3 d = v3(P.p.x - o.cx, 0, P.p.z - o.cz);
        float lx = dot(d, ax), lz = dot(d, az), ex = o.hl + RADIUS, ez = o.hw + RADIUS;
        if (fabsf(lx) >= ex || fabsf(lz) >= ez) continue;
        float px = ex - fabsf(lx), pz = ez - fabsf(lz); V3 n;
        if (px < pz) { n = ax * (lx < 0 ? -1.0f : 1.0f); P.p = P.p + n * px; } else { n = az * (lz < 0 ? -1.0f : 1.0f); P.p = P.p + n * pz; }
        float vn = dot(P.v, n); if (vn < 0) P.v = P.v - n * vn;
        if (P.st == ST_GROUND) { float fn = dot(fwdOf(P.yaw), n); if (fn < 0) P.speed = std::max(0.0f, P.speed + fn * 40.0f * h); }   // scrape: head-on stops fast, grazing barely slows
        hit = true;
    }
    return hit;
}
static int findGrind(Edge* out, float* outT) {
    float best = 1e9f; int bi = -1; float bt = 0; float range = PV(P_LOCK);
    for (int i = 0; i < (int)g_edges.size(); i++) {
        const Edge& e = g_edges[i]; if (P.ignoreT > 0 && e.id == P.ignoreId) continue;
        V3 d = e.b - e.a; d.y = 0; float L = len(d); if (L < 0.1f) continue; d = d * (1.0f / L);
        V3 rp = v3(P.p.x - e.a.x, 0, P.p.z - e.a.z); float t = clampf(dot(rp, d), 0, L);
        V3 qp = e.a + d * t; float dh = len(v3(P.p.x - qp.x, 0, P.p.z - qp.z)), dy = qp.y - P.p.y;
        if (dh > range || dy < -2.0f || dy > 1.0f) continue;
        if (t <= 0.05f || t >= L - 0.05f) { // at the very end of an edge only lock if moving onto it
            V3 vh = v3(P.v.x, 0, P.v.z); if (dot(vh, d) * (t <= 0.05f ? 1 : -1) <= 0.5f) continue;
        }
        float score = dh + fabsf(dy) * 0.5f;
        if (score < best) { best = score; bi = i; bt = t; }
    }
    if (bi >= 0 && out) { *out = g_edges[bi]; *outT = bt; }
    return bi;
}
static void startGrind(const Edge& e, float t) {
    V3 d = e.b - e.a; float L = len(d); V3 dn = d * (1.0f / L);
    V3 vh = v3(P.v.x, 0, P.v.z); float along = dot(vh, dn), spd = len(vh);
    float dir = fabsf(along) > 0.3f ? (along > 0 ? 1.0f : -1.0f) : (dot(fwdOf(P.yaw), dn) >= 0 ? 1.0f : -1.0f);
    V3 q = e.a + dn * t;
    P.camOff = P.camOff + (P.p - q); P.p = q;
    P.ge = e; P.gt = t; P.glen = L; P.gdir = dir; P.gspeed = std::max(spd, 2.0f); P.gtime = 0; P.gdist = 0; P.st = ST_GRIND; P.buffer = 0; P.v = v3(0, 0, 0);
    P.dip = std::min(0.12f, P.dip + 0.08f);
}
static void endGrind(float vy, float side) {
    V3 dn = norm(P.ge.b - P.ge.a) * P.gdir; dn.y = 0; dn = norm(dn);
    V3 sidev = v3(dn.z, 0, -dn.x);   // right of travel direction
    P.v = dn * P.gspeed + sidev * side + v3(0, vy, 0);
    P.st = ST_AIR; P.ignoreId = P.ge.id; P.ignoreT = 0.3f; P.lastGrindTime = P.gtime; P.lastGrindDist = P.gdist;
}

static void physicsStep(float h, float turnIn, bool brake, bool push) {
    float g = PV(P_GRAV), turn = PV(P_TURN) * PI / 180.0f;
    if (P.ignoreT > 0) P.ignoreT -= h;
    if (P.st == ST_GRIND) {
        P.gspeed = std::max(1.0f, P.gspeed - PV(P_GFRIC) * h - (brake ? PV(P_SPEED) / PV(P_BRAKE) * 0.5f * h : 0));
        P.gt += P.gdir * P.gspeed * h; P.gtime += h; P.gdist += P.gspeed * h;
        V3 dn = norm(P.ge.b - P.ge.a);
        if (P.gt < 0 || P.gt > P.glen) { P.gt = clampf(P.gt, 0, P.glen); P.p = P.ge.a + dn * P.gt; endGrind(1.5f, 0); return; }
        P.p = P.ge.a + dn * P.gt;
        V3 dir = dn * P.gdir; float target = atan2f(dir.x, dir.z);
        P.yaw += wrapAngle(target - P.yaw) * std::min(1.0f, 12.0f * h);
        return;
    }
    if (P.st == ST_GROUND) {
        P.yaw += turn * turnIn * h;
        float target = push ? PV(P_PUSH) : PV(P_SPEED);
        if (brake) P.speed = std::max(0.0f, P.speed - PV(P_SPEED) / PV(P_BRAKE) * h);
        else if (P.speed < target) P.speed = std::min(target, P.speed + PV(P_SPEED) / PV(P_ACCEL) * h);
        else P.speed = std::max(target, P.speed - PV(P_ROLLFRIC) * h);
        V3 f = fwdOf(P.yaw); P.v = f * P.speed; P.v.y = 0;
        P.p = P.p + P.v * h;
        collideWalls(h);
        float floor = supportHeight(P.p, P.p.y + 0.05f);
        if (floor < P.p.y - 0.08f) { P.st = ST_AIR; P.v = fwdOf(P.yaw) * P.speed; P.v.y = 0; }
        else P.p.y = floor;
        return;
    }
    // air
    float dy = turn * turnIn * h; P.yaw += dy;
    float a = dy * PV(P_AIRSTEER), ca = cosf(a), sa = sinf(a);
    float vx = P.v.x * ca + P.v.z * sa, vz = -P.v.x * sa + P.v.z * ca; P.v.x = vx; P.v.z = vz;
    P.v.y -= g * h;
    float prevY = P.p.y;
    P.p = P.p + P.v * h;
    float floor = supportHeight(P.p, prevY + 0.02f);
    if (P.p.y <= floor && P.v.y <= 0) {
        P.p.y = floor; P.dip = std::min(0.35f, P.dip + -P.v.y * 0.025f);
        V3 vh = v3(P.v.x, 0, P.v.z); float s = len(vh), c = s > 0.01f ? dot(vh * (1.0f / s), fwdOf(P.yaw)) : 1.0f;
        P.speed = s * (0.5f + 0.5f * std::max(0.0f, c)); P.st = ST_GROUND; P.v.y = 0;
    }
    collideWalls(h);
}

// ---------------------------------------------------------------- main
int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
    GetModuleFileNameA(0, g_cfgPath, MAX_PATH); { char* s = strrchr(g_cfgPath, '\\'); if (s) strcpy(s + 1, "grappler.cfg"); }
    loadCfg();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "ProGrappler2"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("ProGrappler2", "Sean Goochie's Pro Grappler 2", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    initVulkan(hi);
    buildSpawn(); respawn();

    bool showDebug = true; int sel = 0; float time = 0; bool cfgDirty = false; float cfgTimer = 0;
    LARGE_INTEGER freq, last, now; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&last);
    float fpsAcc = 0; int fpsN = 0; float fps = 0;
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&now); float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now; dt = clampf(dt, 0.0f, 1.0f / 20.0f); time += dt;
        fpsAcc += dt; fpsN++; if (fpsAcc > 0.5f) { fps = fpsN / fpsAcc; fpsAcc = 0; fpsN = 0; }

        // ---- input events
        bool jumpPressed = false;
        for (auto& e : g_ev) {
            bool shift = g_down[VK_SHIFT], ctrl = g_down[VK_CONTROL];
            if (e.vk == VK_ESCAPE) g_quit = true;
            if (e.repeat && e.vk != VK_LEFT && e.vk != VK_RIGHT && e.vk != VK_UP && e.vk != VK_DOWN) continue;
            if (e.vk == VK_SPACE) jumpPressed = true;
            if (e.vk == VK_F1) showDebug = !showDebug;
            if (e.vk == VK_F11) toggleFullscreen();
            if (e.vk == VK_BACK || e.vk == VK_F5) respawn();
            if (showDebug) {
                if (e.vk == VK_UP) sel = (sel + P_COUNT - 1) % P_COUNT;
                if (e.vk == VK_DOWN) sel = (sel + 1) % P_COUNT;
                if (e.vk == VK_LEFT || e.vk == VK_RIGHT) {
                    float st = prm[sel].step * (shift ? 10.0f : ctrl ? 0.1f : 1.0f) * (e.vk == VK_LEFT ? -1 : 1);
                    prm[sel].v = clampf(prm[sel].v + st, prm[sel].mn, prm[sel].mx); cfgDirty = true;
                }
                if (e.vk == 'R') { prm[sel].v = prm[sel].def; cfgDirty = true; }
                if (e.vk == VK_F2) { for (auto& p : prm) p.v = p.def; cfgDirty = true; }
            }
        }
        g_ev.clear();
        if (cfgDirty && (cfgTimer += dt) > 1.0f) { saveCfg(); cfgDirty = false; cfgTimer = 0; }

        // ---- gameplay
        float turnIn = (g_down['D'] ? 1.0f : 0.0f) - (g_down['A'] ? 1.0f : 0.0f);
        bool brake = g_down['S'], push = g_down['W'];
        gather(P.p.x, P.p.z, 1, g_near);
        g_edges.clear(); for (auto& o : g_near) edgesOf(o, g_edges);
        if (jumpPressed) {
            if (P.st == ST_GROUND) { P.v = fwdOf(P.yaw) * P.speed; P.v.y = sqrtf(2 * PV(P_GRAV) * PV(P_JUMP)); P.st = ST_AIR; P.buffer = 0; }
            else if (P.st == ST_AIR) P.buffer = 0.3f;   // grind: lock now, or as soon as an edge is in range
            else if (P.st == ST_GRIND) endGrind(sqrtf(2 * PV(P_GRAV) * PV(P_HOP)), turnIn * 3.0f);
        }
        int steps = std::max(1, (int)ceilf(dt / (1.0f / 240.0f))); float h = dt / steps;
        for (int i = 0; i < steps; i++) {
            if (P.st == ST_AIR && P.buffer > 0) { Edge e; float t; if (findGrind(&e, &t) >= 0) startGrind(e, t); }
            physicsStep(h, turnIn, brake, push);
        }
        if (P.buffer > 0) P.buffer -= dt;
        g_candidate = -1; if (P.st == ST_AIR) { int i = findGrind(0, 0); if (i >= 0) g_candidate = g_edges[i].id; }
        float k = expf(-12.0f * dt); P.camOff = P.camOff * k; P.dip *= expf(-7.0f * dt);
        float rollT = P.st == ST_GRIND ? turnIn * 0.10f + sinf(time * 7.0f) * 0.025f : P.st == ST_GROUND ? -turnIn * 0.035f * std::min(1.0f, P.speed / 8.0f) : 0;
        P.roll = lerpf(P.roll, rollT, std::min(1.0f, 8.0f * dt));
        if (P.p.y < -50 || !std::isfinite(P.p.x)) respawn();

        // ---- render setup
        if (g_resized) { g_resized = false; createSwapchain(); }
        if (!swapOk) { createSwapchain(); if (!swapOk) { Sleep(16); continue; } }
        VKC(vkWaitForFences(dev, 1, &fence[fi], VK_TRUE, UINT64_MAX));
        u32 img; VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fi], VK_NULL_HANDLE, &img);
        if (ar == VK_ERROR_OUT_OF_DATE_KHR) { createSwapchain(); continue; }
        if (ar < 0) fatal("vkAcquireNextImageKHR failed (%d)", (int)ar);
        VKC(vkResetFences(dev, 1, &fence[fi]));

        V3 eye = P.p + v3(0, EYE - P.dip, 0) + P.camOff;
        g_wv.clear(); g_uv.clear();
        float fogFar = PV(P_FOGFAR);
        groundMesh(eye, fogFar + 2);
        static std::vector<Obj> vis; gather(eye.x, eye.z, std::min(8, (int)ceilf((fogFar + 16) / CELL)), vis);
        for (auto& o : vis) { if (len(v3(o.cx - eye.x, 0, o.cz - eye.z)) - std::max(o.hl, o.hw) > fogFar + 2) continue; objMesh(o, g_candidate, time); }
        size_t maxW = (VBYTES - 1024 * 1024) / sizeof(WV); if (g_wv.size() > maxW) g_wv.resize(maxW / 3 * 3);

        // ---- HUD (640x360)
        uiTextf(8, 8, 0xffffffff, "%s  %.1f m/s", stName[P.st], P.st == ST_GRIND ? P.gspeed : P.st == ST_GROUND ? P.speed : len(v3(P.v.x, 0, P.v.z)));
        if (P.st == ST_GROUND && brake && P.speed <= 0.0f) uiText(8, 8 + fontCH, "STOPPED", 0xff6060ff);
        if (P.st == ST_GRIND) {
            char b[64]; snprintf(b, sizeof b, "GRIND  %.1fs  %.1fm", P.gtime, P.gdist);
            uiText(UIW / 2 - (float)strlen(b) * fontCW / 2, 240, b, 0xffd030ff);
            uiText(UIW / 2 - 13.0f * fontCW / 2, 240 + fontCH + 2, "SPACE to hop", 0xc0c0c0ff);
        } else if (P.st == ST_AIR && g_candidate >= 0) {
            uiText(UIW / 2 - 12.0f * fontCW / 2, 240, "SPACE: GRIND", (int)(time * 8) & 1 ? 0x60ff60ff : 0xffffffff);
        } else if (P.lastGrindTime > 0) {
            uiTextf(8, UIH - 8 - fontCH, 0xd0b060ff, "last grind %.1fs  %.1fm", P.lastGrindTime, P.lastGrindDist);
        }
        uiTextf(UIW - 8 - 7 * fontCW, UIH - 8 - fontCH, 0x808080ff, "%3.0f fps", fps);
        if (showDebug) {
            float bw = 33.0f * fontCW + 12, bx = UIW - bw - 6, by = 6, lh = (float)fontCH, bh = lh * (P_COUNT + 3) + 12;
            uiRect(bx, by, bw, bh, 0x000000b0); uiRect(bx, by, bw, 1, 0xffd030ff); uiRect(bx, by + bh - 1, bw, 1, 0xffd030ff); uiRect(bx, by, 1, bh, 0xffd030ff); uiRect(bx + bw - 1, by, 1, bh, 0xffd030ff);
            uiText(bx + 6, by + 6, "DEBUG  F1 hide  F2 reset all", 0xffd030ff);
            for (int i = 0; i < P_COUNT; i++) {
                float y = by + 6 + lh * (i + 1); char val[32]; snprintf(val, sizeof val, prm[i].fmt, prm[i].v);
                if (i == sel) uiRect(bx + 3, y - 1, bw - 6, lh + 1, 0xffd03050);
                uiText(bx + 6, y, i == sel ? ">" : " ", 0xffd030ff);
                uiText(bx + 6 + fontCW, y, prm[i].name, i == sel ? 0xffffffff : 0xb0b0b0ff);
                uiText(bx + bw - 6 - (float)strlen(val) * fontCW, y, val, i == sel ? 0xffffffff : 0xb0b0b0ff);
            }
            uiText(bx + 6, by + 6 + lh * (P_COUNT + 1) + 2, "up/dn pick  lt/rt adjust", 0x909090ff);
            uiText(bx + 6, by + 6 + lh * (P_COUNT + 2) + 2, "shift x10  ctrl x0.1  R reset", 0x909090ff);
        }
        size_t uiOff = (g_wv.size() * sizeof(WV) + 255) & ~(size_t)255; size_t maxU = (VBYTES - uiOff) / sizeof(UV); if (g_uv.size() > maxU) g_uv.resize(maxU / 6 * 6);
        memcpy(vmap[fi], g_wv.data(), g_wv.size() * sizeof(WV)); memcpy(vmap[fi] + uiOff, g_uv.data(), g_uv.size() * sizeof(UV));

        // camera matrices: x right, y up, z forward (depth 0..1, Vulkan y down)
        WorldPC pc = {};
        {
            V3 f = fwdOf(P.yaw), rr = rightOf(P.yaw), u = v3(0, 1, 0);
            float cr = cosf(P.roll), sr = sinf(P.roll); V3 r2 = rr * cr + u * sr, u2 = u * cr - rr * sr;
            float zn = 0.05f, zf = 400.0f, ty = tanf(PV(P_FOV) * PI / 360.0f), sy = 1.0f / ty, sx = sy / ((float)SW / SH);
            float A = zf / (zf - zn), B = -zf * zn / (zf - zn);
            float rows[4][4] = { { r2.x * sx, r2.y * sx, r2.z * sx, -dot(r2, eye) * sx }, { -u2.x * sy, -u2.y * sy, -u2.z * sy, dot(u2, eye) * sy },
                                 { f.x * A, f.y * A, f.z * A, -dot(f, eye) * A + B }, { f.x, f.y, f.z, -dot(f, eye) } };
            for (int c = 0; c < 4; c++) for (int rw = 0; rw < 4; rw++) pc.vp[c * 4 + rw] = rows[rw][c];
            pc.fog[0] = std::min(PV(P_FOGNEAR), fogFar - 0.5f); pc.fog[1] = fogFar; pc.fog[2] = PV(P_AFFINE); pc.fog[3] = PV(P_JITTER);
            pc.res[0] = SW; pc.res[1] = SH; pc.res[2] = PV(P_DITHER); pc.res[3] = 31; pc.cam[0] = eye.x; pc.cam[1] = eye.y; pc.cam[2] = eye.z; pc.cam[3] = time;
        }

        // ---- record
        VkCommandBuffer c = cb[fi]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        barrier(c, depthImg.i, VK_IMAGE_ASPECT_DEPTH_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, DT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DT,
                VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
        VkDeviceSize zero = 0, uoff = uiOff;
        {   // world at 428x240
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depthImg.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)SW, (u32)SH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
            vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)SW, (float)SH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)SW, (u32)SH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
            vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
            vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &zero); if (!g_wv.empty()) vkCmdDraw(c, (u32)g_wv.size(), 1, 0, 0);
            vkCmdEndRendering(c);
        }
        {   // UI at 640x360
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)UIW, (u32)UIH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)UIW, (float)UIH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)UIW, (u32)UIH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
            float sz[4] = { (float)UIW, (float)UIH, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof sz, sz);
            vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &uoff); if (!g_uv.empty()) vkCmdDraw(c, (u32)g_uv.size(), 1, 0, 0);
            vkCmdEndRendering(c);
        }
        barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        {   // composite, letterboxed to 16:9
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = scView[img]; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = scExt; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(c, &ri);
            float W = (float)scExt.width, H = (float)scExt.height, vw = W, vh = H;
            if (W / H > 16.0f / 9.0f) vw = floorf(H * 16.0f / 9.0f); else vh = floorf(W * 9.0f / 16.0f);
            VkViewport vp = { floorf((W - vw) / 2), floorf((H - vh) / 2), vw, vh, 0, 1 }; VkRect2D sr = { { 0, 0 }, scExt };
            vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pComp); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsComp, 0, 0);
            vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
        }
        barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
        VKC(vkEndCommandBuffer(c));
        VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &semAcq[fi]; si.pWaitDstStageMask = &ws; si.commandBufferCount = 1; si.pCommandBuffers = &c;
        si.signalSemaphoreCount = 1; si.pSignalSemaphores = &semDone[img]; VKC(vkQueueSubmit(q, 1, &si, fence[fi]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img;
        VkResult pr = vkQueuePresentKHR(q, &pi);
        if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) g_resized = true; else if (pr < 0) fatal("vkQueuePresentKHR failed (%d)", (int)pr);
        fi = (fi + 1) % FIF;
    }
    if (cfgDirty) saveCfg();
    if (dev) vkDeviceWaitIdle(dev);
    return 0;
}
