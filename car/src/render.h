// render.h - Win32 window/input and a small raw Vulkan 1.3 renderer (dynamic rendering).
// The scene is drawn into a fixed 1280x720 image, the pixel UI into a 640x360 image, and both are composited onto
// the window. Every vertex is streamed each frame (the car parts are transformed on the CPU).
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include "base.h"
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "shaders_spv.h"

// ---------------------------------------------------------------- input
static bool g_down[256];
struct KeyEv { int vk; bool repeat; };
static std::vector<KeyEv> g_ev;
static bool g_quit = false, g_resized = false, g_fullscreen = false;
static HWND g_hwnd; static WINDOWPLACEMENT g_wp = { sizeof g_wp };
static int g_mouseX = 0, g_mouseY = 0, g_wheel = 0; static bool g_mouseL = false, g_mouseR = false, g_mouseLClick = false;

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
    case WM_KILLFOCUS: memset(g_down, 0, sizeof g_down); g_mouseL = g_mouseR = false; return 0;
    case WM_SYSKEYDOWN:
        if (w == VK_RETURN && (l & (1 << 29))) { toggleFullscreen(); return 0; }
        if (w == VK_F10 || w == VK_MENU) { g_down[w] = true; g_ev.push_back({ (int)w, (l & (1 << 30)) != 0 }); return 0; }
        break;
    case WM_KEYDOWN: if (w < 256) { g_down[w] = true; g_ev.push_back({ (int)w, (l & (1 << 30)) != 0 }); } return 0;
    case WM_KEYUP: case WM_SYSKEYUP: if (w < 256) g_down[w] = false; return 0;
    case WM_MOUSEMOVE: g_mouseX = (short)LOWORD(l); g_mouseY = (short)HIWORD(l); return 0;
    case WM_LBUTTONDOWN: g_mouseL = true; g_mouseLClick = true; SetCapture(h); return 0;
    case WM_LBUTTONUP: g_mouseL = false; ReleaseCapture(); return 0;
    case WM_RBUTTONDOWN: g_mouseR = true; return 0;
    case WM_RBUTTONUP: g_mouseR = false; return 0;
    case WM_MOUSEWHEEL: g_wheel += GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA; return 0;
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
 X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkFreeCommandBuffers)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\nline %d", (int)r_, #e, __LINE__); } while (0)

// world vertex: position, normal, uv, colour, ext (x = shading mode)
struct WV { float x, y, z, nx, ny, nz, u, v; u8 r, g, b, a; u8 mode, e1, e2, e3; };   // 40 bytes
struct UV { float x, y; u8 r, g, b, a; };                                             // 12 bytes
struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
struct WorldPC { float vp[16]; float cam[4]; float sun[4]; float fog[4]; float sky[4]; };   // 128 bytes

static const int SW = 1280, SH = 720, UIW = 640, UIH = 360, FIF = 2;
static const VkDeviceSize VBYTES = 32 * 1024 * 1024;
static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;

static VkInstance inst; static VkPhysicalDevice pd; static VkDevice dev; static VkQueue q; static u32 qf; static VkSurfaceKHR surf;
static VkPhysicalDeviceMemoryProperties mp;
static VkSwapchainKHR sc; static VkFormat scFmt; static VkExtent2D scExt; static std::vector<VkImage> scImg; static std::vector<VkImageView> scView; static std::vector<VkSemaphore> semDone;
static bool swapOk = false;
static bool g_offscreen = false;   // --shots: render into the images only, never touch the window
static VkCommandPool cpool; static VkCommandBuffer cb[FIF]; static VkFence fence[FIF]; static VkSemaphore semAcq[FIF]; static int fi = 0;
static VkBuffer vbuf[FIF]; static u8* vmap[FIF];
static Img sceneImg, depthImg, uiImg, texImg;
static VkSampler sampNearest, sampLinear; static VkDescriptorSetLayout dsl; static VkDescriptorSet dsWorld, dsComp; static VkPipelineLayout pl;
static VkPipeline pOpaque, pAlpha, pOverlay, pUi, pComp;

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
static Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
    Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, 1 };
    ci.mipLevels = 1; ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
    ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
    vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = 1; vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
}
static void barrier(VkCommandBuffer c, VkImage img, VkImageAspectFlags asp, VkImageLayout from, VkImageLayout to,
                    VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da) {
    VkImageMemoryBarrier2 b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; b.srcStageMask = ss; b.srcAccessMask = sa; b.dstStageMask = ds; b.dstAccessMask = da;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img;
    b.subresourceRange.aspectMask = asp; b.subresourceRange.levelCount = 1; b.subresourceRange.layerCount = 1;
    VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.imageMemoryBarrierCount = 1; di.pImageMemoryBarriers = &b; vkCmdPipelineBarrier2(c, &di);
}
// depth: 0 none, 1 test + write, 2 attachment present but no test, 3 test only. layout: 0 none, 1 world, 2 ui
static VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkFormat cf, int depth, int blend, int layout) {
    VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2];
    mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
    VkPipelineShaderStageCreateInfo st[2] = {};
    for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
    VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[5] = {}; int na = 0;
    if (layout == 1) { bd.stride = sizeof(WV); at[0] = { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }; at[2] = { 2, 0, VK_FORMAT_R32G32_SFLOAT, 24 };
                       at[3] = { 3, 0, VK_FORMAT_R8G8B8A8_UNORM, 32 }; at[4] = { 4, 0, VK_FORMAT_R8G8B8A8_UNORM, 36 }; na = 5; }
    if (layout == 2) { bd.stride = sizeof(UV); at[0] = { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }; at[1] = { 1, 0, VK_FORMAT_R8G8B8A8_UNORM, 8 }; na = 2; }
    VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
    VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    dss.depthTestEnable = depth == 1 || depth == 3; dss.depthWriteEnable = depth == 1; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
    if (blend == 1) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
                      ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD; }
    if (blend == 2) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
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

static void uploadImage(Img& img, const void* data, size_t bytes, int w, int h) {
    u8* map; VkBuffer st = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &map); memcpy(map, data, bytes);
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = cpool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    VkCommandBuffer c; VKC(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkBufferImageCopy r = {}; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageExtent = { (u32)w, (u32)h, 1 };
    vkCmdCopyBufferToImage(c, st, img.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r);
    barrier(c, img.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    VKC(vkEndCommandBuffer(c)); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));   // the staging buffer leaks; done once at startup
}

// ---- screenshots (for --shots): read back scene + UI, composite, write a PNG with stored deflate
static u32 crc32b(const u8* d, size_t n, u32 c = 0) {
    static u32 t[256]; if (!t[1]) for (u32 i = 0; i < 256; i++) { u32 x = i; for (int k = 0; k < 8; k++) x = x & 1 ? 0xedb88320u ^ (x >> 1) : x >> 1; t[i] = x; }
    c = ~c; for (size_t i = 0; i < n; i++) c = t[(c ^ d[i]) & 255] ^ (c >> 8); return ~c;
}
static void writePng(const char* path, const u8* rgb, int w, int h) {
    std::vector<u8> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb + (size_t)y * w * 3, rgb + (size_t)(y + 1) * w * 3); }
    std::vector<u8> z = { 0x78, 0x01 }; size_t pos = 0; u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    while (true) {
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
static void saveScreenshot(const char* path) {
    VKC(vkDeviceWaitIdle(dev));
    static u8* map = 0; static VkBuffer buf; size_t sBytes = (size_t)SW * SH * 4, uBytes = (size_t)UIW * UIH * 4;
    if (!map) buf = makeBuf(sBytes + uBytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, &map);
    VkCommandBufferAllocateInfo ai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ai.commandPool = cpool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = 1;
    VkCommandBuffer c; VKC(vkAllocateCommandBuffers(dev, &ai, &c));
    VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    Img* imgs[2] = { &sceneImg, &uiImg }; int ws[2] = { SW, UIW }, hs[2] = { SH, UIH }; VkDeviceSize offs[2] = { 0, sBytes };
    for (int i = 0; i < 2; i++) {
        barrier(c, imgs[i]->i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        VkBufferImageCopy r = {}; r.bufferOffset = offs[i]; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageExtent = { (u32)ws[i], (u32)hs[i], 1 };
        vkCmdCopyImageToBuffer(c, imgs[i]->i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &r);
        barrier(c, imgs[i]->i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    VKC(vkEndCommandBuffer(c)); VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    VKC(vkQueueSubmit(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q)); vkFreeCommandBuffers(dev, cpool, 1, &c);
    std::vector<u8> out((size_t)SW * SH * 3); const u8* s = map; const u8* u = map + sBytes;
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) {
        const u8* sp = s + ((size_t)y * SW + x) * 4; const u8* up = u + ((size_t)(y * UIH / SH) * UIW + x * UIW / SW) * 4;
        for (int k = 0; k < 3; k++) out[((size_t)y * SW + x) * 3 + k] = (u8)std::min(255, sp[k] * (255 - up[3]) / 255 + up[k]);
    }
    writePng(path, out.data(), SW, SH);
}

static void initVulkan(HINSTANCE hi, const u8* tex, int tw, int th) {
    HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
    vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
    VK_GLOBAL(X)
#undef X
    u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
    if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
    VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "car"; ai.apiVersion = VK_API_VERSION_1_3;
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
    sceneImg = makeImg(SW, SH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    depthImg = makeImg(SW, SH, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    uiImg = makeImg(UIW, UIH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    texImg = makeImg(tw, th, CF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    uploadImage(texImg, tex, (size_t)tw * th * 4, tw, th);

    VkSamplerCreateInfo smp = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smp.magFilter = smp.minFilter = VK_FILTER_NEAREST; smp.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    smp.addressModeU = smp.addressModeV = smp.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &smp, 0, &sampNearest));
    smp.magFilter = smp.minFilter = VK_FILTER_LINEAR; VKC(vkCreateSampler(dev, &smp, 0, &sampLinear));

    VkDescriptorSetLayoutBinding b[2] = {}; for (int i = 0; i < 2; i++) { b[i].binding = i; b[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; }
    VkDescriptorSetLayoutCreateInfo lci = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lci.bindingCount = 2; lci.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &lci, 0, &dsl));
    VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4 }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 2; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
    VkDescriptorPool dp; VKC(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
    VkDescriptorSetLayout ls[2] = { dsl, dsl }; VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 2; dai.pSetLayouts = ls;
    VkDescriptorSet sets[2]; VKC(vkAllocateDescriptorSets(dev, &dai, sets)); dsWorld = sets[0]; dsComp = sets[1];
    VkDescriptorImageInfo ii[4] = { { sampNearest, texImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { sampNearest, texImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL },
                                    { sampLinear, sceneImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { sampNearest, uiImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
    VkWriteDescriptorSet w[4] = {};
    for (int i = 0; i < 4; i++) { w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[i].dstSet = i < 2 ? dsWorld : dsComp; w[i].dstBinding = i & 1; w[i].descriptorCount = 1; w[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[i].pImageInfo = &ii[i]; }
    vkUpdateDescriptorSets(dev, 4, w, 0, 0);
    VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC) };
    VkPipelineLayoutCreateInfo plci = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; plci.setLayoutCount = 1; plci.pSetLayouts = &dsl; plci.pushConstantRangeCount = 1; plci.pPushConstantRanges = &pcr;
    VKC(vkCreatePipelineLayout(dev, &plci, 0, &pl));
    pOpaque = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 1, 0, 1);
    pAlpha = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 3, 1, 1);
    pOverlay = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, CF, 2, 1, 1);
    pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, CF, 0, 2, 2);
    pComp = makePipe(spv_comp_vert, sizeof spv_comp_vert, spv_comp_frag, sizeof spv_comp_frag, scFmt, 0, 0, 0);
    if (!g_offscreen) createSwapchain();
}

// ---------------------------------------------------------------- camera matrix
static WorldPC camLookAt(V3 eye, V3 at, float fovDeg, float aspect) {
    WorldPC pc = {};
    V3 f = norm(at - eye), rr = norm(cross(f, v3(0, 1, 0))), u = cross(rr, f);
    float zn = 0.1f, zf = 2000.0f, sy = 1.0f / tanf(fovDeg * PI / 360.0f), sx = sy / aspect;
    float A = zf / (zf - zn), B = -zf * zn / (zf - zn);
    float rows[4][4] = { { rr.x * sx, rr.y * sx, rr.z * sx, -dot(rr, eye) * sx }, { -u.x * sy, -u.y * sy, -u.z * sy, dot(u, eye) * sy },
                         { f.x * A, f.y * A, f.z * A, -dot(f, eye) * A + B }, { f.x, f.y, f.z, -dot(f, eye) } };
    for (int c = 0; c < 4; c++) for (int rw = 0; rw < 4; rw++) pc.vp[c * 4 + rw] = rows[rw][c];
    pc.cam[0] = eye.x; pc.cam[1] = eye.y; pc.cam[2] = eye.z;
    return pc;
}
// world point -> UI pixel (640x360); false if behind the camera
static bool projectUI(const WorldPC& pc, V3 p, float& x, float& y) {
    float v[4] = { p.x, p.y, p.z, 1 }, o[4] = { 0, 0, 0, 0 };
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o[r] += pc.vp[c * 4 + r] * v[c];
    if (o[3] <= 0.05f) return false;
    x = (o[0] / o[3] * 0.5f + 0.5f) * UIW; y = (o[1] / o[3] * 0.5f + 0.5f) * UIH; return true;
}

// ---------------------------------------------------------------- draw lists
// The scene is three lists drawn in order: opaque, alpha (depth-tested, no write), overlay (no depth, on top).
static std::vector<WV> g_opaque, g_alpha, g_overlay; static std::vector<UV> g_uv;
static WorldPC g_pc; static float g_clear[3] = { 0.6f, 0.7f, 0.8f };

static inline u8 cb8(float v) { v = clampf(v, 0, 1); return (u8)(v * 255 + 0.5f); }
struct Col4 { float r, g, b, a; };
static inline Col4 rgba(float r, float g, float b, float a = 1) { return { r, g, b, a }; }
static inline void wvtx(std::vector<WV>& L, V3 p, V3 n, float u, float v, Col4 c, int mode) {
    L.push_back({ p.x, p.y, p.z, n.x, n.y, n.z, u, v, cb8(c.r), cb8(c.g), cb8(c.b), cb8(c.a), (u8)mode, 0, 0, 0 });
}
static void quad(std::vector<WV>& L, V3 a, V3 b, V3 c, V3 d, Col4 col, int mode, V3 n = { 0, 0, 0 }) {
    if (n.x == 0 && n.y == 0 && n.z == 0) n = norm(cross(b - a, d - a));
    wvtx(L, a, n, -1, -1, col, mode); wvtx(L, b, n, 1, -1, col, mode); wvtx(L, c, n, 1, 1, col, mode);
    wvtx(L, a, n, -1, -1, col, mode); wvtx(L, c, n, 1, 1, col, mode); wvtx(L, d, n, -1, 1, col, mode);
}
// axis-aligned or oriented box: centre, basis (unit axes) and half extents
static void boxMesh(std::vector<WV>& L, V3 c, const M3& m, V3 h, Col4 col, int mode = 1) {
    V3 ax[3] = { m.x, m.y, m.z }; float he[3] = { h.x, h.y, h.z };
    for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
        V3 n = ax[a] * (float)s; V3 u = ax[(a + 1) % 3] * he[(a + 1) % 3], v = ax[(a + 2) % 3] * he[(a + 2) % 3];
        V3 o = c + n * he[a];
        if (s > 0) quad(L, o - u - v, o + u - v, o + u + v, o - u + v, col, mode, n); else quad(L, o - u - v, o - u + v, o + u + v, o + u - v, col, mode, n);
    }
}
static void cylMesh(std::vector<WV>& L, V3 base, float r, float h, int seg, Col4 col, Col4 top, int mode = 1) {
    for (int i = 0; i < seg; i++) {
        float a0 = i * 2 * PI / seg, a1 = (i + 1) * 2 * PI / seg;
        V3 d0 = v3(cosf(a0), 0, sinf(a0)), d1 = v3(cosf(a1), 0, sinf(a1));
        V3 p0 = base + d0 * r, p1 = base + d1 * r, up = v3(0, h, 0);
        wvtx(L, p0, d0, 0, 0, col, mode); wvtx(L, p1, d1, 0, 0, col, mode); wvtx(L, p1 + up, d1, 0, 0, col, mode);
        wvtx(L, p0, d0, 0, 0, col, mode); wvtx(L, p1 + up, d1, 0, 0, col, mode); wvtx(L, p0 + up, d0, 0, 0, col, mode);
        wvtx(L, base + up, v3(0, 1, 0), 0, 0, top, mode); wvtx(L, p0 + up, v3(0, 1, 0), 0, 0, top, mode); wvtx(L, p1 + up, v3(0, 1, 0), 0, 0, top, mode);
    }
}
// a flat ribbon line between two points, facing the camera (for debug lines in 3D)
static void line3(std::vector<WV>& L, V3 a, V3 b, float w, Col4 col, int mode = 8) {
    V3 cam = v3(g_pc.cam[0], g_pc.cam[1], g_pc.cam[2]);
    V3 d = b - a; V3 side = norm(cross(d, (a + b) * 0.5f - cam)) * (w * 0.5f);
    quad(L, a - side, b - side, b + side, a + side, col, mode, v3(0, 1, 0));
}
// arrow lying flat-ish (ribbon facing the camera) with a head
static void arrow3(std::vector<WV>& L, V3 a, V3 b, float w, Col4 col) {
    V3 d = b - a; float l = len(d); if (l < 0.02f) return; V3 dn = d * (1 / l);
    float hl = std::min(l * 0.35f, w * 4.0f); V3 hb = b - dn * hl;
    line3(L, a, hb, w, col);
    V3 cam = v3(g_pc.cam[0], g_pc.cam[1], g_pc.cam[2]);
    V3 side = norm(cross(dn, (a + b) * 0.5f - cam)) * (w * 1.8f);
    wvtx(L, hb - side, v3(0, 1, 0), 0, 0, col, 8); wvtx(L, hb + side, v3(0, 1, 0), 0, 0, col, 8); wvtx(L, b, v3(0, 1, 0), 0, 0, col, 8);
}

// ---------------------------------------------------------------- frame
static void renderFrame() {
    u32 img = 0;
    if (!g_offscreen) {
        if (g_resized) { g_resized = false; createSwapchain(); }
        if (!swapOk) { createSwapchain(); if (!swapOk) { Sleep(16); return; } }
    }
    VKC(vkWaitForFences(dev, 1, &fence[fi], VK_TRUE, UINT64_MAX));
    if (!g_offscreen) {
        VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fi], VK_NULL_HANDLE, &img);
        if (ar == VK_ERROR_OUT_OF_DATE_KHR) { createSwapchain(); return; }
        if (ar < 0) fatal("vkAcquireNextImageKHR failed (%d)", (int)ar);
    }
    VKC(vkResetFences(dev, 1, &fence[fi]));

    // pack: opaque | alpha | overlay | ui
    size_t cap = VBYTES / sizeof(WV) - 300000;
    auto clip = [&](std::vector<WV>& v) { if (v.size() > cap / 3) v.resize(cap / 3 / 3 * 3); };
    clip(g_opaque); clip(g_alpha); clip(g_overlay);
    u32 n0 = (u32)g_opaque.size(), n1 = (u32)g_alpha.size(), n2 = (u32)g_overlay.size();
    WV* wv = (WV*)vmap[fi];
    memcpy(wv, g_opaque.data(), n0 * sizeof(WV)); memcpy(wv + n0, g_alpha.data(), n1 * sizeof(WV)); memcpy(wv + n0 + n1, g_overlay.data(), n2 * sizeof(WV));
    size_t uiOff = ((size_t)(n0 + n1 + n2) * sizeof(WV) + 255) & ~(size_t)255; size_t maxU = (VBYTES - uiOff) / sizeof(UV); if (g_uv.size() > maxU) g_uv.resize(maxU / 6 * 6);
    memcpy(vmap[fi] + uiOff, g_uv.data(), g_uv.size() * sizeof(UV));

    VkCommandBuffer c = cb[fi]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, depthImg.i, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, DT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    VkDeviceSize zero = 0, uoff = uiOff;
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color.float32[0] = g_clear[0]; ca.clearValue.color.float32[1] = g_clear[1]; ca.clearValue.color.float32[2] = g_clear[2]; ca.clearValue.color.float32[3] = 1;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depthImg.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)SW, (u32)SH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)SW, (float)SH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)SW, (u32)SH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &zero);
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC), &g_pc);
        if (n0) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pOpaque); vkCmdDraw(c, n0, 1, 0, 0); }
        if (n1) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pAlpha); vkCmdDraw(c, n1, 1, n0, 0); }
        if (n2) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pOverlay); vkCmdDraw(c, n2, 1, n0 + n1, 0); }
        vkCmdEndRendering(c);
    }
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)UIW, (u32)UIH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)UIW, (float)UIH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)UIW, (u32)UIH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        float sz[4] = { (float)UIW, (float)UIH, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof sz, sz);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &uoff); if (!g_uv.empty()) vkCmdDraw(c, (u32)g_uv.size(), 1, 0, 0);
        vkCmdEndRendering(c);
    }
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    if (g_offscreen) {
        VKC(vkEndCommandBuffer(c));
        VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.commandBufferCount = 1; si.pCommandBuffers = &c;
        VKC(vkQueueSubmit(q, 1, &si, fence[fi])); fi = (fi + 1) % FIF; return;
    }
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    {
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
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
    VKC(vkEndCommandBuffer(c));
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &semAcq[fi]; si.pWaitDstStageMask = &ws; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    si.signalSemaphoreCount = 1; si.pSignalSemaphores = &semDone[img]; VKC(vkQueueSubmit(q, 1, &si, fence[fi]));
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img;
    VkResult pr = vkQueuePresentKHR(q, &pi);
    if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) g_resized = true; else if (pr < 0) fatal("vkQueuePresentKHR failed (%d)", (int)pr);
    fi = (fi + 1) % FIF;
}

// window pixel -> UI pixel (the composite is letterboxed to 16:9)
static void windowToUI(int wx, int wy, float& ux, float& uy) {
    float W = (float)std::max(1u, scExt.width), H = (float)std::max(1u, scExt.height), vw = W, vh = H;
    if (W / H > 16.0f / 9.0f) vw = floorf(H * 16.0f / 9.0f); else vh = floorf(W * 9.0f / 16.0f);
    ux = (wx - floorf((W - vw) / 2)) / vw * UIW; uy = (wy - floorf((H - vh) / 2)) / vh * UIH;
}
