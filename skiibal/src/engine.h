// engine.h - Win32 window, keyboard + raw mouse, a raw Vulkan 1.3 renderer (640x360 scene + 640x360 UI composited onto
// the window), procedural detail textures, and the little mesh / UI builders everything else draws with.
#pragma once
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "base.h"
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include <algorithm>
#include <string>
#include "shaders_spv.h"
#include "skybake.h"
#include "ranges.h"

// ---------------------------------------------------------------- input
static bool g_down[256];
static std::vector<int> g_keys;            // presses this frame (no auto-repeat); mouse buttons arrive as VK_LBUTTON / VK_RBUTTON
static float g_mdx = 0, g_mdy = 0; static int g_wheel = 0;
static bool g_quit = false, g_resized = false, g_fullscreen = false, g_focus = true, g_capture = false;
static HWND g_hwnd; static WINDOWPLACEMENT g_wp = { sizeof g_wp };

// While it's ours the cursor is hidden and nailed to the middle of the window. (Locked to the whole window it still wandered about
// unseen in there, and a click landed on whatever lay over the edge of it: the taskbar, an overlay.) Looking around uses raw input.
// Windows forgets the clip whenever another window pops up, so this is done again every frame
static void holdCapture() {
    if (!g_hwnd || !g_capture || !g_focus) return;
    RECT rc, now, on; GetClientRect(g_hwnd, &rc); POINT a = { rc.left, rc.top }, b = { rc.right, rc.bottom }; ClientToScreen(g_hwnd, &a); ClientToScreen(g_hwnd, &b); if (b.x <= a.x || b.y <= a.y) return;
    const RECT r = { a.x, a.y, b.x, b.y }, desk = { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) };
    if (!IntersectRect(&on, &r, &desk)) return; const LONG x = (on.left + on.right) / 2, y = (on.top + on.bottom) / 2; const RECT want = { x, y, x + 2, y + 2 };
    if (!GetClipCursor(&now) || !EqualRect(&now, &want)) ClipCursor(&want);
    POINT p; if (GetCursorPos(&p) && (labs(p.x - x) > 4 || labs(p.y - y) > 4)) SetCursorPos(x, y);
}
static void applyCapture() {
    if (!g_hwnd) return;
    if (g_capture && g_focus) { while (ShowCursor(FALSE) >= 0) {} SetCursor(0); holdCapture(); } else { ClipCursor(0); while (ShowCursor(TRUE) < 0) {} }
}
static void setCapture(bool on) { if (on == g_capture) return; g_capture = on; applyCapture(); }
// are we really the window in front? (Windows doesn't always say: a game started from a launcher can open behind it)
static void checkFocus() {
    const HWND f = GetForegroundWindow(); if (!f || (f == g_hwnd) == g_focus) return;
    g_focus = f == g_hwnd; if (!g_focus) memset(g_down, 0, sizeof g_down); applyCapture();
}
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
    g_fullscreen = !g_fullscreen; g_resized = true; applyCapture();
}
static LRESULT CALLBACK wndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CLOSE: g_quit = true; return 0;
    case WM_SIZE: case WM_MOVE: g_resized = true; if (g_capture) applyCapture(); return 0;
    case WM_ACTIVATE: g_focus = LOWORD(w) != WA_INACTIVE; if (!g_focus) memset(g_down, 0, sizeof g_down); applyCapture(); return 0;
    case WM_SETCURSOR: if (g_capture && g_focus) { SetCursor(0); return TRUE; } break;
    case WM_INPUT: {
        RAWINPUT ri; UINT sz = sizeof ri;
        if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &ri, &sz, sizeof(RAWINPUTHEADER)) != (UINT)-1 && ri.header.dwType == RIM_TYPEMOUSE && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            g_mdx += (float)ri.data.mouse.lLastX; g_mdy += (float)ri.data.mouse.lLastY;
        }
        break;
    }
    case WM_LBUTTONDOWN: g_down[VK_LBUTTON] = true; g_keys.push_back(VK_LBUTTON); return 0;
    case WM_LBUTTONUP: g_down[VK_LBUTTON] = false; return 0;
    case WM_RBUTTONDOWN: g_down[VK_RBUTTON] = true; g_keys.push_back(VK_RBUTTON); return 0;
    case WM_RBUTTONUP: g_down[VK_RBUTTON] = false; return 0;
    case WM_MOUSEWHEEL: { static int part = 0; const int d = GET_WHEEL_DELTA_WPARAM(w); if (d * part < 0) part = 0; part += d; g_wheel += part / WHEEL_DELTA; part %= WHEEL_DELTA; return 0; }   // (smooth wheels send fractions of a notch)
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && (l & (1 << 29))) { toggleFullscreen(); return 0; }
        if (w == VK_F10 || w == VK_MENU) { g_down[w] = true; return 0; }
        break;
    case WM_KEYDOWN: if (w < 256) { if (!(l & (1 << 30))) g_keys.push_back((int)w); g_down[w] = true; } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_down[w] = false; return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
static bool pressed(int vk) { for (int k : g_keys) if (k == vk) return true; return false; }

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

struct WV { float x, y, z, u, v; u8 lk, nx, ny, nz; u8 r, g, b, a; };     // 28 bytes: position, uv, layer + kind << 4, normal, bare colour
struct UV { float x, y, u, v; u8 r, g, b, a; };          // 20 bytes
struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
struct WorldPC { float vp[16]; float fog[4]; float cam[4]; float extra[4]; };
// this frame's light, for sky.frag and world.frag (mirrors shaders/sky.glsl); filled in by daynight.h
static const int MAXL = 48;
struct Env { float camR[4], camU[4], camF[4], sun[4], sunCol[4], key[4], keyCol[4], amb[4], moon[4], night[4], aur[4], misc[4], lp[MAXL][4], lc[MAXL][4], cave[4][4], heat[4], volc[4]; };
static Env g_env = {};
struct BloomPC { float p[4], sun[4], sunCol[4]; }; static BloomPC g_bloom = {};   // sun: where it is on screen (0..1), z: shafts; p[1]: glow strength

static const int SW = 640, SH = 360, UIW = 640, UIH = 360, FIF = 2, TEXN = 128, TEXMIPS = 7;
enum { L_POWDER, L_CORD, L_FLAT, L_BARK, L_ROCK, L_WOOD, L_NEEDLE, L_PACKED, L_FIR, L_LOG, L_CLOTH, L_PUFF, L_FUR, L_METAL, L_GRIP, L_PAINT, LAYERS };   // (world.frag knows most of these by number; 16 is all that fits in a vertex)
static const VkDeviceSize VBYTES = 40 * 1024 * 1024;
static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;

static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev; static VkQueue q; static u32 qf; static VkSurfaceKHR surf;
static VkPhysicalDeviceMemoryProperties mp;
static VkSwapchainKHR sc; static VkFormat scFmt; static VkExtent2D scExt; static std::vector<VkImage> scImg; static std::vector<VkImageView> scView; static std::vector<VkSemaphore> semDone;
static bool swapOk = false;
static VkCommandPool cpool; static VkCommandBuffer cb[FIF]; static VkFence fence[FIF]; static VkSemaphore semAcq[FIF]; static int fi = 0;
static VkBuffer vbuf[FIF]; static u8* vmap[FIF];
static Img sceneImg, depthImg, uiImg, texImg, fontImg, lutImg, starImg, panImg, glowImg[2];
static const int GW_ = SW / 4, GH_ = SH / 4; static const VkFormat GF = VK_FORMAT_R16G16B16A16_SFLOAT; static const u32 ENVSTEP = 2048;
static VkBuffer envBuf; static u8* envMap; static SkyLut g_lut; static StarMap g_stars; static RangeMap g_ranges; static float g_rangeK = 0;   // g_rangeK: the mountains fade in when their survey arrives
static VkSampler sampRepeat, sampClamp, sampLin; static VkDescriptorSetLayout dsl; static VkDescriptorSet dsWorld, dsComp, dsGlow[3]; static VkPipelineLayout pl;
static VkPipeline pWorld, pUi, pComp, pSky, pGlow, pGlowAdd;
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
static Img makeImg(int w, int h, int layers, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, int mips = 1) {
    Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 };
    ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
    ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
    vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = layers; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
}
static void barrier(VkCommandBuffer c, VkImage img, VkImageAspectFlags asp, u32 layers, VkImageLayout from, VkImageLayout to,
                    VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
    b.subresourceRange.aspectMask = asp; b.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS; b.subresourceRange.layerCount = layers;
    VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.imageMemoryBarrierCount = 1; di.pImageMemoryBarriers = &b; vkCmdPipelineBarrier2(c, &di);
}
static VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, int depth, int blend, int layout) {   // depth 2: there's a depth buffer around, but ignore it; blend 2: added on
    VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2];
    mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
    VkPipelineShaderStageCreateInfo st[2] = {};
    for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
    VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
    if (layout == 1) { bd.stride = sizeof(WV); at[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R32G32_SFLOAT, 12 }; at[2] = { 2, 0, VK_FORMAT_R8G8B8A8_UNORM, 24 }; at[3] = { 3, 0, VK_FORMAT_R8G8B8A8_UINT, 20 }; na = 4; }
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
    if (blend == 2) { ba.srcColorBlendFactor = ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; }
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
    u32 n = tmax(caps.minImageCount, 3u); if (caps.maxImageCount && n > caps.maxImageCount) n = caps.maxImageCount;
    VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = n; ci.imageFormat = scFmt; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = caps.currentTransform;
    ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    if (!(caps.supportedCompositeAlpha & ci.compositeAlpha)) for (u32 b = 1; b <= 8; b <<= 1) if (caps.supportedCompositeAlpha & b) { ci.compositeAlpha = (VkCompositeAlphaFlagBitsKHR)b; break; }
    ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
    VkSwapchainKHR nsc; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &nsc));
    for (auto v : scView) vkDestroyImageView(dev, v, 0);
    for (auto s : semDone) vkDestroySemaphore(dev, s, 0);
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

// ---------------------------------------------------------------- textures: detail, multiplied by vertex colour. Mostly greyscale;
// the fir boughs bring their own green, snow and outline
static float tnoise(float x, float y, int period, int seed) {
    int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto h = [&](int a, int b) { a = ((a % period) + period) % period; b = ((b % period) + period) % period; return (hash2(a, b, (u32)seed * 7919u) & 0xffffff) / 16777216.0f; };
    return lerpf(lerpf(h(xi, yi), h(xi + 1, yi), fx), lerpf(h(xi, yi + 1), h(xi + 1, yi + 1), fx), fy);
}
static float tfbm(float x, float y, int seed, int base = 4) {
    float s = 0, a = 0.5f, t = 0;
    for (int o = 0, f = base; o < 4; o++, f *= 2) { s += tnoise(x * f / 64.0f, y * f / 64.0f, f, seed + o) * a; t += a; a *= 0.5f; }
    return s / t;
}
// noise stretched as you like: nx by ny cells to a tile, seamless both ways
static float anoise(float x, float y, int nx, int ny, u32 seed) {
    x *= nx / 64.0f; y *= ny / 64.0f; int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    auto h = [&](int a, int b) { return (hash2(((a % nx) + nx) % nx, ((b % ny) + ny) % ny, seed * 7919u) & 0xffffff) / 16777216.0f; };
    return lerpf(lerpf(h(xi, yi), h(xi + 1, yi), fx), lerpf(h(xi, yi + 1), h(xi + 1, yi + 1), fx), fy);
}
static void genTextures(std::vector<u8>& out) {
    out.assign(TEXN * TEXN * 4 * LAYERS, 255); const float S = 64.0f / TEXN;
    for (int L = 0; L < LAYERS; L++) for (int py = 0; py < TEXN; py++) for (int px = 0; px < TEXN; px++) {
        const float x = px * S, y = py * S; const int xi = (int)x, yi = (int)y;   // everything is laid out on a 64 x 64 tile
        float n = tfbm(x, y, 10 + L * 13), sp = (hash2(px, py, 99 + L) & 0xffff) / 65535.0f, v = 1, al = 1; vec3 tint = V(1, 1, 1);
        switch (L) {
        case L_POWDER: v = 0.95f + (n - 0.5f) * 0.08f + (sp - 0.5f) * 0.02f; break;
        case L_CORD: v = 0.985f + (n - 0.5f) * 0.04f + (sp - 0.5f) * 0.02f; break;   // (the grooves are in world.frag)
        case L_FLAT: v = 1; break;
        case L_BARK: { float st = tnoise(x / 3.0f + 0.6f * tnoise(x / 8.0f, y / 8.0f, 8, 6), y / 16.0f, 64, 5), pl = tnoise(x / 2.0f, y / 5.33f, 64, 8); v = 0.46f + st * 0.42f + (sp - 0.5f) * 0.12f; if (st < 0.34f) v *= 0.55f; if (pl > 0.78f) v *= 1.18f; tint = V(1.0f, 0.98f, 0.95f); } break;   // furrows and loose plates
        case L_ROCK: { v = 0.58f + n * 0.52f + (sp - 0.5f) * 0.12f; float cr = tfbm(x + 9.0f, y, 70, 3), cr2 = tfbm(x, y + 21.0f, 91, 6); if (fabsf(cr - 0.5f) < 0.014f) v *= 0.45f; else if (fabsf(cr2 - 0.5f) < 0.010f) v *= 0.7f;
            float li = tfbm(x + 30.0f, y + 11.0f, 55, 5); if (li > 0.63f) { tint = V(0.98f, 0.99f, 0.80f); v *= 1.10f; } else tint = V(1.0f, 0.985f, 0.97f); } break;   // cracks and a little lichen
        case L_WOOD: { float gr = tnoise(x / 16.0f, y * 1.0f + 1.6f * tnoise(x / 16.0f, y / 8.0f, 8, 31), 64, 32); v = 0.60f + gr * 0.32f + n * 0.14f + (sp - 0.5f) * 0.05f; } break;   // long grain
        case L_NEEDLE: v = 0.72f + n * 0.25f + (sp > 0.7f ? 0.12f : 0.0f); break;
        case L_PACKED: v = 0.9f + (n - 0.5f) * 0.1f; if (yi % 8 == 0) v *= 0.93f; break;
        case L_LOG: {   // walls of round logs, laid up with their gaps chinked
            float f = y / 8.0f, fy = f - floorf(f), r = fabsf(fy * 2 - 1); int row = (int)f; float gr = tnoise(x / 8.0f, y * 1.0f, 64, 40 + row % 3);
            if (r > 0.90f) { v = 0.95f; tint = V(0.70f, 0.78f, 0.90f); } else v = (0.42f + 0.50f * sqrtf(1 - r * r) + (fy < 0.5f ? 0.07f : -0.07f)) * (0.78f + 0.30f * gr) * (0.86f + 0.24f * ((hash2(row, 3, 41) & 255) / 255.0f));
            int kx = (int)(hash2(row, 5, 42) % 64); float dk = len(V((float)(xi - kx) * 0.7f, (fy - 0.5f) * 8, 0)); if (r <= 0.9f && dk < 1.6f) v *= 0.55f; } break;   // a knot here and there
        // what people wear and carry. On a limb x runs along it and y goes round
        case L_CLOTH: {   // a shell jacket: soft folds across the limb, sharp creases, a fine weave
            float wb = anoise(x, y, 4, 4, 201) * 9, f = anoise(x + wb, y, 9, 4, 202), f2 = anoise(x + wb * 0.6f, y, 17, 7, 203), cr = 1 - fabsf(f2 * 2 - 1);
            v = 0.60f + 0.42f * f + 0.10f * f2 - 0.16f * powf(cr, 9) + (((px + py) & 1) ? 0.018f : -0.018f) + (sp - 0.5f) * 0.05f; } break;
        case L_PUFF: {   // quilted down: four fat baffles, puckered along the stitching
            float f = x / 16.0f + (anoise(x, y, 4, 8, 211) - 0.5f) * 0.10f, r = fabsf((f - floorf(f)) * 2 - 1), pk = anoise(x, y, 16, 22, 212);
            v = 0.50f + 0.46f * sqrtf(tmax(0.0f, 1 - r * r * r)) + (pk - 0.5f) * (0.08f + 0.30f * r) + (n - 0.5f) * 0.12f; if (r > 0.93f) v = (py & 3) < 2 ? 0.34f : 0.44f; } break;
        case L_FUR: {   // hair lying along the limb, in clumps
            float cl = anoise(x + 5 * anoise(x, y, 5, 5, 221), y, 5, 14, 222), st = anoise(x, y, 7, 58, 223), st2 = anoise(x + 13, y, 14, 64, 224);
            v = 0.56f + 0.24f * cl + 0.26f * st + 0.14f * st2; if (cl < 0.28f) v *= 0.84f; } break;
        case L_METAL: {   // blued steel: brushed along its length, worn, scratched
            float br = anoise(x, y, 3, 64, 231), sc1 = anoise(x, y, 6, 61, 232), sc2 = anoise(x + y, y - x, 4, 64, 233), wr = tfbm(x, y, 234, 4);
            v = 0.66f + 0.13f * br + (n - 0.5f) * 0.22f; if (sc1 > 0.90f || sc2 > 0.945f) v += 0.24f; if (wr > 0.61f) v += 0.13f; if (wr < 0.36f) v -= 0.12f; } break;
        case L_GRIP: {   // glove leather, rubber: pebbled and creased
            float pb = anoise(x, y, 30, 30, 241), cr = 1 - fabsf(anoise(x, y, 7, 11, 242) * 2 - 1);
            v = 0.76f + 0.16f * pb + 0.12f * (n - 0.3f) - 0.12f * powf(cr, 10); } break;
        case L_PAINT: {   // painted steel that has seen some use: chips with a bright rim, grime
            float ch = anoise(x, y, 12, 12, 251) * 0.62f + anoise(x, y, 27, 27, 253) * 0.38f, gr = anoise(x, y, 3, 20, 252); v = 0.90f - 0.20f * gr * gr + (n - 0.5f) * 0.16f + (sp - 0.5f) * 0.04f;
            if (ch > 0.815f) v = 0.46f + 0.14f * sp; else if (ch > 0.785f) v = 1.0f; } break;
        case L_FIR: {   // four boughs side by side, hanging outwards: v 0 at the trunk, 1 at the tips
            float u = x / 16.0f, fu = u - floorf(u) - 0.5f, w = (y + 0.5f * S) / 64.0f; int bi = (int)u; float ln = 0.80f + 0.19f * ((hash2(bi, 7, 77) & 255) / 255.0f);
            float tw = w * 11.0f - fabsf(fu) * 5.0f + bi * 0.37f; tw = fabsf(tw - floorf(tw) - 0.5f) * 2;   // side twigs sweep back from the spine
            float hw = 0.60f - 0.60f * smooth(0.30f, ln, w); hw *= 0.66f + 0.52f * tw; float a = fabsf(fu), k = hw > 0.01f ? a / hw : 9; al = a < hw && w < ln ? 1.0f : 0.0f;
            float green = (0.40f + 0.75f * tw * (0.5f + n)) * (0.75f + 0.5f * sp) * (0.55f + 0.55f * w), sn = 1.05f - k * 0.95f + (n - 0.5f) * 1.5f + tw * 0.22f - 0.25f * smooth(0.75f, 1.0f, w / ln);   // snow lies along the spine and on the twigs
            if (sn > 0.70f && w > 0.10f) { v = 1; float sh = 0.88f + 0.12f * tnoise(x / 2.0f, y / 2.0f, 32, 78); tint = V(sh * 0.97f, sh * 0.985f, sh); if (sn < 0.80f) tint = tint * 0.80f; } else { v = 1; tint = V(0.115f, 0.255f, 0.165f) * green * 1.75f; } } break;
        }
        u8* p = &out[((L * TEXN + py) * TEXN + px) * 4];
        p[0] = (u8)(clampf(v * tint.x, 0, 1) * 255); p[1] = (u8)(clampf(v * tint.y, 0, 1) * 255); p[2] = (u8)(clampf(v * tint.z, 0, 1) * 255); p[3] = al > 0.5f ? 255 : 0;
    }
}
// all the textures and their smaller versions, so nothing far away shimmers. Colour is averaged over what's solid, and cut-outs are
// kept as full as they were (plain averaging would thin the forest out with distance)
static void uploadTextures(Img& img, std::vector<u8> lv) {
    std::vector<u8> all; std::vector<VkBufferImageCopy> rg; int n = TEXN;
    for (int m = 0; m < TEXMIPS; m++) {
        VkBufferImageCopy r = {}; r.bufferOffset = all.size(); r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.mipLevel = m; r.imageSubresource.layerCount = LAYERS; r.imageExtent = { (u32)n, (u32)n, 1 }; rg.push_back(r);
        size_t at = all.size(); all.insert(all.end(), lv.begin(), lv.end());
        if (m > 0) for (int i = 0; i < n * n; i++) { u8& a = all[at + ((size_t)L_FIR * n * n + i) * 4 + 3]; a = (u8)tmin(255, (int)(a * (1.0f + 0.16f * m))); }
        int h = n / 2; std::vector<u8> nx((size_t)h * h * 4 * LAYERS);
        for (int L = 0; L < LAYERS; L++) for (int y = 0; y < h; y++) for (int x = 0; x < h; x++) { float c[3] = { 0, 0, 0 }, a = 0;
            for (int k = 0; k < 4; k++) { const u8* s = &lv[(((size_t)L * n + y * 2 + (k >> 1)) * n + x * 2 + (k & 1)) * 4]; float w = s[3] + 0.01f; for (int q = 0; q < 3; q++) c[q] += s[q] * w; a += w; }
            u8* o = &nx[(((size_t)L * h + y) * h + x) * 4]; for (int q = 0; q < 3; q++) o[q] = (u8)(c[q] / a + 0.5f); o[3] = (u8)tmin(255.0f, a / 4 + 0.5f); }
        lv.swap(nx); n = h;
    }
    u8* map; VkBuffer st = makeBuf(all.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &map); memcpy(map, all.data(), all.size());
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = cpool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1; VkCommandBuffer c; VKC(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, LAYERS, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    vkCmdCopyBufferToImage(c, st, img.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)rg.size(), rg.data());
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, LAYERS, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    VKC(vkEndCommandBuffer(c)); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c; VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));
}
static void genFont(std::vector<u8>& out, int& W, int& H) {
    HDC dc = CreateCompatibleDC(0);
    HFONT f = CreateFontA(12, 8, 0, 0, FW_NORMAL, 0, 0, 0, OEM_CHARSET, OUT_RASTER_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Terminal");
    SelectObject(dc, f); TEXTMETRICA tm; GetTextMetricsA(dc, &tm);
    fontCW = tmax(4, (int)tm.tmAveCharWidth); fontCH = tmax(6, (int)tm.tmHeight);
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
    VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));
}

// ---- screenshots (for --shots): read scene + UI back, composite like comp.frag (without the flashes), write a PNG (stored deflate)
static u32 crc32b(const u8* d, size_t n, u32 c = 0) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (true) {
        size_t n = tmin<size_t>(65535, raw.size() - pos); bool last = pos + n >= raw.size();
        z.push_back(last ? 1 : 0); z.push_back(n & 255); z.push_back((u8)(n >> 8)); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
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
static std::vector<u8> SHEET; static int g_sheetC = 0, g_sheetR = 0;   // a contact sheet: many small pictures in one file
static void sheetStart(int cols, int rows) { g_sheetC = cols; g_sheetR = rows; SHEET.assign((size_t)cols * rows * 640 * 360 * 3, 0); }
static void sheetSave(const char* path) { writePng(path, SHEET.data(), g_sheetC * 640, g_sheetR * 360); }
static void saveScreenshot(const char* path, int tile = -1) {   // tile: into the sheet instead of a file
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
        for (int k = 0; k < 3; k++) out[((size_t)y * W + x) * 3 + k] = (u8)tmin(255, sp[k] * (255 - up[3]) / 255 + up[k]);
    }
    if (tile >= 0) { if (tile < g_sheetC * g_sheetR) for (int y = 0; y < 360; y++) for (int x = 0; x < 640; x++) memcpy(&SHEET[((size_t)(tile / g_sheetC * 360 + y) * g_sheetC * 640 + tile % g_sheetC * 640 + x) * 3], &out[((size_t)y * 2 * W + x * 2) * 3], 3); return; }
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
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "Skiibal"; ai.apiVersion = VK_API_VERSION_1_3;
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
    texImg = makeImg(TEXN, TEXN, LAYERS, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, TEXMIPS);
    uploadTextures(texImg, tex);
    std::vector<u8> font; int fw, fh; genFont(font, fw, fh);
    fontImg = makeImg(fw, fh, 1, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    uploadImage(fontImg, font.data(), font.size(), fw, fh, 1);

    VkSamplerCreateInfo smp = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smp.magFilter = smp.minFilter = VK_FILTER_NEAREST; smp.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    smp.addressModeU = smp.addressModeV = smp.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT; smp.maxLod = (float)TEXMIPS; smp.mipLodBias = -0.4f; VKC(vkCreateSampler(dev, &smp, 0, &sampRepeat)); smp.maxLod = smp.mipLodBias = 0;
    smp.addressModeU = smp.addressModeV = smp.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &smp, 0, &sampClamp));

    smp.magFilter = smp.minFilter = VK_FILTER_LINEAR; smp.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT; VKC(vkCreateSampler(dev, &smp, 0, &sampLin));   // round the sky, clamped at the poles

    // the sky: UniverseBox works out the air now (a fraction of a second); the stars follow from the background, long before it gets dark
    skyLutBake(g_lut); LOG("sky: air baked in %.2f s", g_lut.seconds);
    lutImg = makeImg(LUT_AZ, LUT_EL, LUT_SUN, GF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT); uploadImage(lutImg, g_lut.px.data(), g_lut.px.size() * 2, LUT_AZ, LUT_EL, LUT_SUN);
    starImg = makeImg(STAR_W, STAR_H, 1, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    { std::vector<u8> none((size_t)STAR_W * STAR_H * 4, 0); uploadImage(starImg, none.data(), none.size(), STAR_W, STAR_H, 1); }
    panImg = makeImg(PAN_W, PAN_H, PAN_LAYERS, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    { std::vector<u8> none((size_t)PAN_W * PAN_H * PAN_LAYERS * 4, 0); uploadImage(panImg, none.data(), none.size(), PAN_W, PAN_H, PAN_LAYERS); }
    rangesStart(&g_ranges); starMapStart(&g_stars, &g_ranges.done);   // the mountains first, then the stars
    for (auto& g : glowImg) g = makeImg(GW_, GH_, 1, GF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    static_assert(sizeof(Env) <= ENVSTEP, "Env outgrew its slot"); envBuf = makeBuf(ENVSTEP * FIF, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, &envMap);

    // every set has the same six things: two pictures (which ones depends on the pass), this frame's light, the air, the stars, the mountains
    const int NSET = 5; const VkDescriptorType CIS = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, UBD = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    VkDescriptorSetLayoutBinding b[6] = {}; for (int i = 0; i < 6; i++) { b[i].binding = i; b[i].descriptorType = i == 2 ? UBD : CIS; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; }
    VkDescriptorSetLayoutCreateInfo lci = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lci.bindingCount = 6; lci.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &lci, 0, &dsl));
    VkDescriptorPoolSize ps[2] = { { CIS, 5 * NSET }, { UBD, NSET } }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = NSET; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps;
    VkDescriptorPool dp; VKC(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
    VkDescriptorSetLayout ls[NSET] = { dsl, dsl, dsl, dsl, dsl }; VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = NSET; dai.pSetLayouts = ls;
    VkDescriptorSet sets[NSET]; VKC(vkAllocateDescriptorSets(dev, &dai, sets)); dsWorld = sets[0]; dsComp = sets[1]; for (int i = 0; i < 3; i++) dsGlow[i] = sets[2 + i];
    VkImageView v0[NSET] = { texImg.v, sceneImg.v, sceneImg.v, glowImg[0].v, glowImg[1].v }, v1[NSET] = { fontImg.v, uiImg.v, uiImg.v, uiImg.v, uiImg.v };
    for (int i = 0; i < NSET; i++) {
        const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; VkDescriptorImageInfo ii[6] ={ { i == 0 ? sampRepeat : i == 1 ? sampClamp : sampLin, v0[i], RO }, { sampClamp, v1[i], RO }, {}, { sampLin, lutImg.v, RO }, { sampLin, starImg.v, RO }, { sampLin, panImg.v, RO } };
        VkDescriptorBufferInfo dbi = { envBuf, 0, sizeof(Env) }; VkWriteDescriptorSet w[6] = {};
        for (int k = 0; k < 6; k++) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = sets[i]; w[k].dstBinding = k; w[k].descriptorCount = 1; w[k].descriptorType = k == 2 ? UBD : CIS; if (k == 2) w[k].pBufferInfo = &dbi; else w[k].pImageInfo = &ii[k]; }
        vkUpdateDescriptorSets(dev, 6, w, 0, 0);
    }
    VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC) };
    VkPipelineLayoutCreateInfo plci = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; plci.setLayoutCount = 1; plci.pSetLayouts = &dsl; plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &pcr;
    VKC(vkCreatePipelineLayout(dev, &plci, 0, &pl));
    pWorld = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 1, 0, 1);
    pSky = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_sky_frag, sizeof spv_sky_frag, CF, 2, 0, 0);
    pGlow = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_bloom_frag, sizeof spv_bloom_frag, GF, 0, 0, 0);
    pGlowAdd = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_bloom_frag, sizeof spv_bloom_frag, CF, 0, 2, 0);
    pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, CF, 0, 1, 2);
    pComp = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_comp_frag, sizeof spv_comp_frag, scFmt, 0, 0, 0);
    createSwapchain();
}

// ---------------------------------------------------------------- camera
struct Cam { vec3 eye, f, r, u; float fov, zn, zf; };   // r = cross(u, f): right-handed with y up, looking along f
static WorldPC camPC(const Cam& c, vec3 fogCol, float fogK) {
    WorldPC pc = {};
    float aspect = (float)SW / SH, sy = 1.0f / tanf(c.fov * PI / 360.0f), sx = sy / aspect, zn = c.zn, zf = c.zf;
    float A = zf / (zf - zn), B = -zf * zn / (zf - zn);
    float rows[4][4] = { { c.r.x * sx, c.r.y * sx, c.r.z * sx, -dot(c.r, c.eye) * sx }, { -c.u.x * sy, -c.u.y * sy, -c.u.z * sy, dot(c.u, c.eye) * sy },
                         { c.f.x * A, c.f.y * A, c.f.z * A, -dot(c.f, c.eye) * A + B }, { c.f.x, c.f.y, c.f.z, -dot(c.f, c.eye) } };
    for (int k = 0; k < 4; k++) for (int rw = 0; rw < 4; rw++) pc.vp[k * 4 + rw] = rows[rw][k];
    pc.fog[0] = fogCol.x; pc.fog[1] = fogCol.y; pc.fog[2] = fogCol.z; pc.fog[3] = fogK;
    pc.cam[0] = c.eye.x; pc.cam[1] = c.eye.y; pc.cam[2] = c.eye.z;
    return pc;
}
// world point -> UI pixel; false if behind the camera
static bool projectUI(const WorldPC& pc, vec3 p, float& x, float& y) {
    float v[4] = { p.x, p.y, p.z, 1 }, o[4] = { 0, 0, 0, 0 };
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[r] += pc.vp[c * 4 + r] * v[c];
    if (o[3] <= 0.05f) return false;
    x = (o[0] / o[3] * 0.5f + 0.5f) * UIW; y = (o[1] / o[3] * 0.5f + 0.5f) * UIH; return true;
}

// ---------------------------------------------------------------- mesh building
static std::vector<WV> g_wv; static std::vector<UV> g_uv;
struct Seg { u32 first, count; WorldPC pc; bool clearDepth; };
static std::vector<Seg> g_segs;
static vec3 g_clear = { 0.7f, 0.8f, 0.9f };
static void beginSeg(const WorldPC& pc, bool clearDepth) { Seg s = {}; s.first = (u32)g_wv.size(); s.pc = pc; s.clearDepth = clearDepth; g_segs.push_back(s); }
static void endSeg() { g_segs.back().count = (u32)g_wv.size() - g_segs.back().first; }

static vec3 g_sun = { 0.42f, 0.62f, -0.66f };   // towards whatever casts the shadows: the sun, or the moon at night (daynight.h moves it)
static inline u8 cb8(float v) { v = clampf(v, 0, 1); return (u8)(v * 255 + 0.5f); }
// what the next vertices are (see world.frag): K_LIT faces its normal to the light, K_PLAIN just takes the light around it, K_GLOW shines
// by itself, K_FIR a fir bough (alpha = how much sun gets in), K_SNOW the ground (alpha = how much sun reaches it),
// K_BODY people and what they carry: like K_LIT, but what it's made of shows (metal and lenses reflect, cloth doesn't), and alpha is the sun again
// K_ICE glacier ice (uv in metres, alpha = how much daylight comes through it). K_CAVE is added to any of them inside an ice cave
enum { K_LIT, K_PLAIN, K_GLOW, K_FIR, K_SNOW, K_BODY, K_ICE, K_LAVA, K_CAVE = 8 };   // K_LAVA: uv in metres across and along, colour = how fast it runs, how near its edge; alpha = how hot
static bool g_body = false; static float g_vis = 1;   // inside a Body everything lit is K_BODY, with this much sun on it
struct Body { bool was; float wv; Body(float vis) { was = g_body; wv = g_vis; g_body = true; g_vis = vis; } ~Body() { g_body = was; g_vis = wv; } };
static int g_kind = K_LIT; static vec3 g_nrm = { 0, 1, 0 }; static float g_shine = 0;   // g_shine > 0: everything drawn glows, this bright
struct Shine { float was; Shine(float k) { was = g_shine; g_shine = k; } ~Shine() { g_shine = was; } };
static inline WV mkv(vec3 p, float u, float v, int layer, vec3 c, float fogA, vec3 n, int kind) {   // pack one corner; meshes that share corners pack each once and copy it
    if (kind == K_GLOW) c = c * (1 / 3.0f);
    WV x = { p.x, p.y, p.z, u, v, (u8)(layer | kind << 4), (u8)(n.x * 127 + 127.5f), (u8)(n.y * 127 + 127.5f), (u8)(n.z * 127 + 127.5f), cb8(c.x), cb8(c.y), cb8(c.z), cb8(fogA) }; return x;
}
static inline void wv(vec3 p, float u, float v, int layer, vec3 c, float fogA = 1) { g_wv.push_back(mkv(p, u, v, layer, c, g_kind == K_BODY ? g_vis : fogA, g_nrm, g_kind)); }
static inline WV* wvGrow(size_t n) { size_t at = g_wv.size(); g_wv.resize(at + n); return &g_wv[at]; }
static inline void quadv(const WV& a, const WV& b, const WV& c, const WV& d) { WV* o = wvGrow(6); o[0] = a; o[1] = b; o[2] = c; o[3] = a; o[4] = c; o[5] = d; }   // corners in order round it
static inline vec3 cmul(vec3 a, vec3 b) { return V(a.x * b.x, a.y * b.y, a.z * b.z); }
static inline bool hot(vec3 c) { return tmax(c.x, tmax(c.y, c.z)) > 1.12f; }   // a colour brighter than white is a light
// the next vertices face n. (The light itself is worked out in world.frag, for the time of day.)
static inline vec3 lightN(vec3 n, vec3 col) {
    g_nrm = n; if (g_shine > 0) { g_kind = K_GLOW; return col * g_shine; }
    g_kind = hot(col) ? K_GLOW : g_body ? K_BODY : K_LIT; return col;
}
static inline vec3 plainC(vec3 col) { if (g_shine > 0) { g_kind = K_GLOW; return col * g_shine; } g_kind = hot(col) ? K_GLOW : K_PLAIN; return col; }
static void planarUV(vec3 p, vec3 n, float ts, float& u, float& v) {
    float ax = fabsf(n.x), ay = fabsf(n.y), az = fabsf(n.z);
    if (ay >= ax && ay >= az) { u = p.x * ts; v = p.z * ts; } else if (ax >= az) { u = p.z * ts; v = -p.y * ts; } else { u = p.x * ts; v = -p.y * ts; }
}
static void litTri(vec3 a, vec3 b, vec3 c, vec3 col, int layer = L_FLAT, float ts = 0.5f) {
    vec3 n = norm(cross(b - a, c - a)); if (n.y < -0.2f) n = -n;   // two-sided: light the side that faces up-ish
    vec3 lc = lightN(n, col); float u, v;
    planarUV(a, n, ts, u, v); wv(a, u, v, layer, lc); planarUV(b, n, ts, u, v); wv(b, u, v, layer, lc); planarUV(c, n, ts, u, v); wv(c, u, v, layer, lc);
}
static void faceTri(vec3 a, vec3 b, vec3 c, vec3 n, vec3 col) { col = lightN(n, col); wv(a, 0, 0, L_FLAT, col); wv(b, 0, 0, L_FLAT, col); wv(c, 0, 0, L_FLAT, col); }   // lit as if it faced n
static void flatTri(vec3 a, vec3 b, vec3 c, vec3 col, float fogA = 1) { col = plainC(col); wv(a, 0, 0, L_FLAT, col, fogA); wv(b, 0, 0, L_FLAT, col, fogA); wv(c, 0, 0, L_FLAT, col, fogA); }
// oriented box: centre c, half-axes X Y Z (not necessarily unit). Faces lit by their outward normal.
static void obox(vec3 c, vec3 X, vec3 Y, vec3 Z, vec3 col, int layer = L_FLAT, float ts = 1.0f) {
    vec3 ax[3] = { X, Y, Z };
    for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
        vec3 n = ax[a] * (float)s, e1 = ax[(a + 1) % 3], e2 = ax[(a + 2) % 3]; vec3 o = c + n;
        vec3 p0 = o - e1 - e2, p1 = o + e1 - e2, p2 = o + e1 + e2, p3 = o - e1 + e2;
        vec3 lc = lightN(norm(n), col); float u0, v0, u1, v1, u2, v2, u3, v3; vec3 nn = norm(n);
        planarUV(p0, nn, ts, u0, v0); planarUV(p1, nn, ts, u1, v1); planarUV(p2, nn, ts, u2, v2); planarUV(p3, nn, ts, u3, v3);
        wv(p0, u0, v0, layer, lc); wv(p1, u1, v1, layer, lc); wv(p2, u2, v2, layer, lc);
        wv(p0, u0, v0, layer, lc); wv(p2, u2, v2, layer, lc); wv(p3, u3, v3, layer, lc);
    }
}
// a tube round the axis F through o, its outline given at a few places along it; smooth all round, closed at both ends.
// R and U span the cross-section; hx, hy: half sizes there; y: how far it's shifted along U. sq: 1 round, lower is squarer
struct Ring { float z, y, hx, hy; };
static void loft(vec3 o, vec3 R, vec3 U, vec3 F, const Ring* r, int n, vec3 col, int layer = L_FLAT, float ts = 4, int seg = 8, float sq = 1, float caps = 1) {
    float cx[17], cy[17], nx[17], ny[17]; for (int i = 0; i <= seg; i++) { float a = 2 * PI * (i + 0.5f) / seg, c = cosf(a), s = sinf(a); cx[i] = (c < 0 ? -1 : 1) * powf(fabsf(c), sq); cy[i] = (s < 0 ? -1 : 1) * powf(fabsf(s), sq); nx[i] = c; ny[i] = s; }
    auto pt = [&](const Ring& q, int i) { return o + R * (cx[i] * q.hx) + U * (cy[i] * q.hy + q.y) + F * q.z; };
    auto nm = [&](const Ring& q, int i, float sl) { return norm(R * (nx[i] / tmax(q.hx, 1e-4f)) + U * (ny[i] / tmax(q.hy, 1e-4f)) - F * (sl / tmax(tmin(q.hx, q.hy), 1e-4f))); };
    for (int k = 0; k + 1 < n; k++) { const Ring &a = r[k], &b = r[k + 1]; float dz = b.z - a.z, sl = fabsf(dz) > 1e-5f ? clampf(((b.hx - a.hx) + (b.hy - a.hy)) * 0.5f / dz, -4, 4) : (b.hx > a.hx ? 4.0f : -4.0f);
        for (int i = 0; i < seg; i++) { float u0 = i / (float)seg * (a.hx + a.hy) * PI * ts, u1 = (i + 1) / (float)seg * (a.hx + a.hy) * PI * ts, v0 = a.z * ts, v1 = b.z * ts; vec3 p0 = pt(a, i), p1 = pt(a, i + 1), p2 = pt(b, i + 1), p3 = pt(b, i), n0 = nm(a, i, sl), n1 = nm(a, i + 1, sl), n2 = nm(b, i + 1, sl), n3 = nm(b, i, sl);
            // (grain runs along the tube: v across, u along)
            vec3 c = lightN(n0, col); wv(p0, v0, u0, layer, c); lightN(n1, col); wv(p1, v0, u1, layer, c); lightN(n2, col); wv(p2, v1, u1, layer, c); lightN(n0, col); wv(p0, v0, u0, layer, c); lightN(n2, col); wv(p2, v1, u1, layer, c); lightN(n3, col); wv(p3, v1, u0, layer, c); } }
    if (caps > 0) for (int e = 0; e < 2; e++) { const Ring& q = r[e ? n - 1 : 0]; vec3 c = lightN(e ? F : -F, col), m = o + U * q.y + F * q.z; for (int i = 0; i < seg; i++) { wv(m, 0, 0, layer, c); wv(pt(q, i), cx[i] * q.hx * ts, cy[i] * q.hy * ts, layer, c); wv(pt(q, i + 1), cx[i + 1] * q.hx * ts, cy[i + 1] * q.hy * ts, layer, c); } }
}
// a box with its edges rounded off, long way round its longest side. Even ends make it a cylinder
static void rbox(vec3 c, vec3 X, vec3 Y, vec3 Z, vec3 col, int layer = L_FLAT, float ts = 1, int seg = 8, float bevel = 0.35f) {
    vec3 ax[3] = { X, Y, Z }; float l[3] = { len(X), len(Y), len(Z) }; int a = l[0] >= l[1] && l[0] >= l[2] ? 0 : l[1] >= l[2] ? 1 : 2, b = (a + 1) % 3, d = (a + 2) % 3; if (l[a] < 1e-5f || l[b] < 1e-5f || l[d] < 1e-5f) return;
    float hx = l[b], hy = l[d], in = tmin(tmin(hx, hy) * bevel, l[a] * 0.5f), kx = (hx - in) / hx, ky = (hy - in) / hy; Ring r[4] = { { -l[a], 0, hx * kx, hy * ky }, { -l[a] + in, 0, hx, hy }, { l[a] - in, 0, hx, hy }, { l[a], 0, hx * kx, hy * ky } };
    loft(c, ax[b] * (1 / hx), ax[d] * (1 / hy), ax[a] * (1 / l[a]), r, 4, col, layer, ts, seg, fabsf(hx - hy) < 0.12f * tmax(hx, hy) ? 1.0f : 0.62f);
}
// a limb: a bent tube through a few knots, each with its own width (rx, along `side`) and depth (ry), smooth both ways. Knots
// drawn in to nothing close the ends. sq as in loft: 1 round, lower is squarer
struct Knot { vec3 p; float rx, ry; };
static void limb(const Knot* k, int n, vec3 side, vec3 col, int layer, float ts, int seg, float sq = 1) {
    if (n < 2) return; if (seg > 14) seg = 14; WV ring[2][15]; float cx[15], cy[15], nx[15], ny[15], big = 0, along = 0;
    for (int j = 0; j <= seg; j++) { float a = 2 * PI * (j % seg + 0.5f) / seg, c = cosf(a), s = sinf(a); nx[j] = c; ny[j] = s; cx[j] = sq == 1 ? c : (c < 0 ? -1 : 1) * powf(fabsf(c), sq); cy[j] = sq == 1 ? s : (s < 0 ? -1 : 1) * powf(fabsf(s), sq); }
    for (int i = 0; i < n; i++) big = tmax(big, tmax(k[i].rx, k[i].ry)); const float rep = tmax(1.0f, floorf(2 * PI * big * ts + 0.5f)); vec3 x = side;   // whole tiles round it, so there's no seam
    for (int i = 0; i < n; i++) {
        const Knot &a = k[tmax(0, i - 1)], &b = k[tmin(n - 1, i + 1)]; vec3 d = b.p - a.p; const float l = tmax(1e-4f, len(d)); vec3 t = d * (1 / l), q = side - t * dot(side, t); if (len(q) > 0.05f) x = norm(q); else x = norm(x - t * dot(x, t));
        vec3 y = cross(t, x); const float rx = tmax(k[i].rx, 1e-4f), ry = tmax(k[i].ry, 1e-4f), m = tmin(rx, ry), sl = clampf(((b.rx - a.rx) + (b.ry - a.ry)) * 0.5f / l, -4, 4); if (i) along += len(k[i].p - k[i - 1].p);
        for (int j = 0; j <= seg; j++) { vec3 nn = norm(x * (nx[j] * m / rx) + y * (ny[j] * m / ry) - t * sl), c = lightN(nn, col); ring[i & 1][j] = mkv(k[i].p + x * (cx[j] * rx) + y * (cy[j] * ry), along * ts, j * rep / seg, layer, c, g_kind == K_BODY ? g_vis : 1, nn, g_kind); }
        if (i) { const WV *p = ring[(i - 1) & 1], *c = ring[i & 1]; for (int j = 0; j < seg; j++) quadv(p[j], p[j + 1], c[j + 1], c[j]); }
    }
}
// a square-section box from a to b, w = half thickness (thick ones are round)
static void beam(vec3 a, vec3 b, float w, vec3 col, int layer = L_FLAT) {
    vec3 d = b - a; float L = len(d); if (L < 1e-4f) return; vec3 z = d * (1.0f / L);
    vec3 x = fabsf(z.y) < 0.9f ? norm(cross(V(0, 1, 0), z)) : V(1, 0, 0); vec3 y = cross(z, x);
    if (w > 0.09f) rbox((a + b) * 0.5f, x * w, y * w, z * (L * 0.5f), col, layer, 1, 8, 0.12f); else obox((a + b) * 0.5f, x * w, y * w, z * (L * 0.5f), col, layer);
}
// camera-facing square (unlit)
static void bill(vec3 p, float s, vec3 col, vec3 R, vec3 U, float fogA = 1) {
    col = plainC(col); vec3 a = p - R * s - U * s, b = p + R * s - U * s, c = p + R * s + U * s, d = p - R * s + U * s;
    wv(a, 0, 0, L_FLAT, col, fogA); wv(b, 0, 0, L_FLAT, col, fogA); wv(c, 0, 0, L_FLAT, col, fogA);
    wv(a, 0, 0, L_FLAT, col, fogA); wv(c, 0, 0, L_FLAT, col, fogA); wv(d, 0, 0, L_FLAT, col, fogA);
}
// the same but round, for anything big enough on screen to show its corners
static void disc(vec3 p, float s, vec3 col, vec3 R, vec3 U) {
    col = plainC(col); for (int i = 0; i < 8; i++) { const float a = i * PI / 4, b = a + PI / 4; wv(p, 0, 0, L_FLAT, col, 1); wv(p + R * (cosf(a) * s) + U * (sinf(a) * s), 0, 0, L_FLAT, col, 1); wv(p + R * (cosf(b) * s) + U * (sinf(b) * s), 0, 0, L_FLAT, col, 1); }
}
// ribbon from a to b facing the eye (tracers, cables)
static void ribbon(vec3 a, vec3 b, float w, vec3 col, vec3 eye, float fogA = 1) {
    vec3 d = b - a, s = cross(d, eye - a); float l = len(s); if (l < 1e-6f) return; s = s * (w / l); col = plainC(col);
    wv(a - s, 0, 0, L_FLAT, col, fogA); wv(a + s, 0, 0, L_FLAT, col, fogA); wv(b + s, 0, 0, L_FLAT, col, fogA);
    wv(a - s, 0, 0, L_FLAT, col, fogA); wv(b + s, 0, 0, L_FLAT, col, fogA); wv(b - s, 0, 0, L_FLAT, col, fogA);
}

// ---------------------------------------------------------------- UI (640x360 pixels, colours 0xRRGGBBAA)
static float g_uiAlpha = 1;   // multiplies every UI alpha (fades)
static void uiPush(float x, float y, float u, float v, u32 rgba) { u8 a = (u8)((rgba & 255) * g_uiAlpha); UV p = { x, y, u, v, (u8)(rgba >> 24), (u8)(rgba >> 16), (u8)(rgba >> 8), a }; g_uv.push_back(p); }
static void uiTri(float x0, float y0, float x1, float y1, float x2, float y2, u32 rgba) {
    float u = (fontCW * 0.5f) / (16 * fontCW), v = (fontCH * 0.5f) / (8 * fontCH);
    uiPush(x0, y0, u, v, rgba); uiPush(x1, y1, u, v, rgba); uiPush(x2, y2, u, v, rgba);
}
static void uiRect(float x, float y, float w, float h, u32 rgba) { uiTri(x, y, x + w, y, x + w, y + h, rgba); uiTri(x, y, x + w, y + h, x, y + h, rgba); }
static void uiFrame(float x, float y, float w, float h, u32 bg, u32 border) {
    uiRect(x, y, w, h, bg); uiRect(x, y, w, 1, border); uiRect(x, y + h - 1, w, 1, border); uiRect(x, y, 1, h, border); uiRect(x + w - 1, y, 1, h, border);
}
static void uiDisc(float cx, float cy, float r, u32 rgba, int n = 20) { for (int i = 0; i < n; i++) { float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n; uiTri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, rgba); } }
static void uiRing(float cx, float cy, float r0, float r1, u32 rgba, int n = 48) {
    for (int i = 0; i < n; i++) {
        float a0 = i * 2 * PI / n, a1 = (i + 1) * 2 * PI / n, c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        uiTri(cx + c0 * r0, cy + s0 * r0, cx + c1 * r0, cy + s1 * r0, cx + c1 * r1, cy + s1 * r1, rgba);
        uiTri(cx + c0 * r0, cy + s0 * r0, cx + c1 * r1, cy + s1 * r1, cx + c0 * r1, cy + s0 * r1, rgba);
    }
}
struct TextBox { float x, y, w, h; char s[40]; }; static std::vector<TextBox> g_texts; static bool g_textLog = false;   // where every line of text went this frame, for the test that nothing is written over anything else
static void uiText(float x, float y, const char* s, u32 rgba, int scale = 1, bool shadow = true) {
    x = floorf(x); y = floorf(y);   // (letters on half a pixel lose rows)
    if (g_textLog && shadow && s[0] && (rgba & 255) * g_uiAlpha > 24) { TextBox b = { x, y + scale, strlen(s) * (float)fontCW * scale, (fontCH - 2.0f) * scale, "" }; snprintf(b.s, sizeof b.s, "%s", s); g_texts.push_back(b); }
    if (shadow) uiText(x + scale, y + scale, s, 0x000000ffu & (0xffffff00u | (rgba & 255)), scale, false);
    float W = 16.0f * fontCW, H = 8.0f * fontCH; float cw = (float)fontCW * scale, ch = (float)fontCH * scale;
    for (; *s; s++, x += cw) {
        int c = (u8)*s; if (c <= 32 || c > 126) continue;
        float u0 = (c & 15) * fontCW / W, v0 = (c >> 4) * fontCH / H, u1 = u0 + fontCW / W, v1 = v0 + fontCH / H; float x1 = x + cw, y1 = y + ch;
        uiPush(x, y, u0, v0, rgba); uiPush(x1, y, u1, v0, rgba); uiPush(x1, y1, u1, v1, rgba);
        uiPush(x, y, u0, v0, rgba); uiPush(x1, y1, u1, v1, rgba); uiPush(x, y1, u0, v1, rgba);
    }
}
static float textW(const char* s, int scale = 1) { return (float)strlen(s) * fontCW * scale; }
static void uiTextC(float cx, float y, const char* s, u32 rgba, int scale = 1) { uiText(floorf(cx - textW(s, scale) / 2), y, s, rgba, scale); }
static void uiTextR(float rx, float y, const char* s, u32 rgba, int scale = 1) { uiText(floorf(rx - textW(s, scale)), y, s, rgba, scale); }
static u32 rgbaOf(vec3 c, float a) { return ((u32)cb8(c.x) << 24) | ((u32)cb8(c.y) << 16) | ((u32)cb8(c.z) << 8) | (u32)cb8(a); }

// ---------------------------------------------------------------- frame
static float g_post[4] = { 0, 0, 0.35f, 0 };   // comp.frag: red flash, white flash, vignette, speed smear
static void renderFrame() {
    if (g_resized) { g_resized = false; createSwapchain(); }
    if (!swapOk) { createSwapchain(); if (!swapOk) { Sleep(16); return; } }
    VKC(vkWaitForFences(dev, 1, &fence[fi], VK_TRUE, UINT64_MAX));
    u32 img; VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fi], VK_NULL_HANDLE, &img);
    if (ar == VK_ERROR_OUT_OF_DATE_KHR) { createSwapchain(); return; }
    if (ar < 0) fatal("vkAcquireNextImageKHR failed (%d)", (int)ar);
    VKC(vkResetFences(dev, 1, &fence[fi]));

    size_t maxW = (VBYTES - 2 * 1024 * 1024) / sizeof(WV); if (g_wv.size() > maxW) g_wv.resize(maxW / 3 * 3);
    for (auto& s : g_segs) { if (s.first > g_wv.size()) s.first = (u32)g_wv.size(); if (s.first + s.count > g_wv.size()) s.count = (u32)g_wv.size() - s.first; }
    size_t uiOff = (g_wv.size() * sizeof(WV) + 255) & ~(size_t)255; size_t maxU = (VBYTES - uiOff) / sizeof(UV); if (g_uv.size() > maxU) g_uv.resize(maxU / 3 * 3);
    memcpy(vmap[fi], g_wv.data(), g_wv.size() * sizeof(WV)); memcpy(vmap[fi] + uiOff, g_uv.data(), g_uv.size() * sizeof(UV));

    memcpy(envMap + ENVSTEP * fi, &g_env, sizeof g_env); const u32 envOff = ENVSTEP * fi;
    { static bool up = false; if (!up && g_stars.done) { up = true; vkDeviceWaitIdle(dev); uploadImage(starImg, g_stars.px.data(), g_stars.px.size(), STAR_W, STAR_H, 1); LOG("sky: stars baked in %.2f s", g_stars.seconds); std::vector<u8>().swap(g_stars.px); } }

    if (g_rangeK > 0) g_rangeK = tmin(1.0f, g_rangeK + 0.03f);
    else if (g_ranges.done) { g_rangeK = 0.01f; vkDeviceWaitIdle(dev); uploadImage(panImg, g_ranges.px.data(), g_ranges.px.size(), PAN_W, PAN_H, PAN_LAYERS); LOG("mountains: raised, eroded and surveyed in %.2f s", g_ranges.seconds); std::vector<u8>().swap(g_ranges.px); }

    VkCommandBuffer c = cb[fi]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, depthImg.i, VK_IMAGE_ASPECT_DEPTH_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, DT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    VkDeviceSize zero = 0, uoff = uiOff;
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color.float32[0] = g_clear.x; ca.clearValue.color.float32[1] = g_clear.y; ca.clearValue.color.float32[2] = g_clear.z; ca.clearValue.color.float32[3] = 1;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depthImg.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)SW, (u32)SH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 1, &envOff);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &zero);
        VkViewport vp = { 0, 0, (float)SW, (float)SH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)SW, (u32)SH } };
        vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld);
        for (auto& s : g_segs) {
            if (s.clearDepth) { VkClearAttachment cl = {}; cl.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; cl.clearValue.depthStencil.depth = 1; VkClearRect rc = { sr, 0, 1 }; vkCmdClearAttachments(c, 1, &cl, 1, &rc); }
            vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC), &s.pc);
            if (s.count) vkCmdDraw(c, s.count, 1, s.first, 0);
        }
        vkCmdEndRendering(c);
    }
    {   // the glow: what shines, shrunk, blurred both ways, and added back on
        const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, AT = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; const VkAccessFlags2 WR = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, RD = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, AT, RO, CO, WR, FS, RD);
        for (int i = 0; i < 4; i++) {
            Img& t = i == 3 ? sceneImg : glowImg[i == 1 ? 1 : 0]; int w = i == 3 ? SW : GW_, h = i == 3 ? SH : GH_;
            barrier(c, t.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, i == 3 ? RO : VK_IMAGE_LAYOUT_UNDEFINED, AT, FS, RD, CO, WR);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = t.v; ca.imageLayout = AT; ca.loadOp = i == 3 ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)w, (u32)h }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
            vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, i == 3 ? pGlowAdd : pGlow); VkDescriptorSet ds = dsGlow[i == 0 ? 0 : i == 2 ? 2 : 1]; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 1, &envOff);
            g_bloom.p[0] = (float)i; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof g_bloom, &g_bloom); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c);
            if (i < 3) barrier(c, t.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, AT, RO, CO, WR, FS, RD);
        }
    }
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)UIW, (u32)UIH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)UIW, (float)UIH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)UIW, (u32)UIH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 1, &envOff);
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
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pComp); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsComp, 1, &envOff);
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof g_post, g_post);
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
