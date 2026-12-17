// present.h - the display path. Everything is drawn in software into a small RGBA picture (the PS1 GPU emulation, or the
// editor canvas); Vulkan only uploads it and blows it up by a whole number with nearest filtering. vulkan-1.dll is opened at
// runtime so nothing is linked. If Vulkan is missing, GDI's StretchDIBits shows the same picture.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"

#define PV_GLOBAL(X) X(vkCreateInstance)
#define PV_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceFormatProperties)
#define PV_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) \
 X(vkCreateSemaphore) X(vkDestroySemaphore) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) \
 X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdBlitImage) X(vkCmdClearColorImage)
#define X(n) static PFN_##n n;
PV_GLOBAL(X) PV_INST(X) PV_DEV(X)
#undef X

struct Presenter {
    static const int FIF = 2;
    HWND hwnd = 0; bool vk = false;
    HMODULE dll = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D scExt = { 0, 0 }; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool dirty = true;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0;
    VkImage img = 0; VkDeviceMemory imgMem = 0; int iw = 0, ih = 0;
    VkBuffer stg[FIF] = {}; VkDeviceMemory stgMem[FIF] = {}; u8* stgP[FIF] = {}; size_t stgSize = 0;
    std::string why;

    bool fail(const char* s) { why = s; return false; }
    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; return 0; }

    bool init(HWND w, HINSTANCE hi) {
        hwnd = w; vk = initVk(hi); if (!vk) LOG("vulkan unavailable (%s), using GDI", why.c_str()); return vk;
    }
    bool initVk(HINSTANCE hi) {
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) return fail("vulkan-1.dll not found");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gipa) return fail("no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n); if (!n) return fail(#n);
        PV_GLOBAL(X)
#undef X
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "re"; ai.apiVersion = VK_API_VERSION_1_0;
        const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
        if (vkCreateInstance(&ici, 0, &inst) != VK_SUCCESS) return fail("vkCreateInstance");
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) return fail(#n);
        PV_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = hwnd; if (vkCreateWin32SurfaceKHR(inst, &si, 0, &surf) != VK_SUCCESS) return fail("surface");
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p);
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; } break; }
        }
        if (!pd) return fail("no device");
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx;
        if (vkCreateDevice(pd, &di, 0, &dev) != VK_SUCCESS) return fail("vkCreateDevice");
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) return fail(#n);
        PV_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; if (vkCreateCommandPool(dev, &pi, 0, &pool[i])) return fail("pool");
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; if (vkAllocateCommandBuffers(dev, &ca, &cb[i])) return fail("cb");
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; vkCreateFence(dev, &fi, 0, &fence[i]);
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(dev, &s, 0, &semAcq[i]);
        }
        VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(pd, VK_FORMAT_R8G8B8A8_UNORM, &fp);
        if (!(fp.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT)) return fail("RGBA8 cannot be blitted");
        return makeSwap() || dirty;
    }
    bool makeSwap() {
        vkDeviceWaitIdle(dev); VkSurfaceCapabilitiesKHR c; if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)) return false; VkExtent2D e = c.currentExtent;
        if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) { vk = false; why = "surface cannot be copied to"; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount);
        ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
        VkSwapchainKHR ns; if (vkCreateSwapchainKHR(dev, &ci, 0, &ns) != VK_SUCCESS) { dirty = true; return false; } if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n);
        for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; vkCreateSemaphore(dev, &s, 0, &semDone[i]); }
        dirty = false; return true;
    }
    void makeImage(int w, int h) {
        vkDeviceWaitIdle(dev);
        if (img) { vkDestroyImage(dev, img, 0); vkFreeMemory(dev, imgMem, 0); }
        for (int i = 0; i < FIF; i++) if (stg[i]) { vkDestroyBuffer(dev, stg[i], 0); vkFreeMemory(dev, stgMem[i], 0); stg[i] = 0; }
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = VK_FORMAT_R8G8B8A8_UNORM; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1;
        ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT; vkCreateImage(dev, &ci, 0, &img);
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        vkAllocateMemory(dev, &ai, 0, &imgMem); vkBindImageMemory(dev, img, imgMem, 0);
        stgSize = (size_t)w * h * 4;
        for (int i = 0; i < FIF; i++) {
            VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = stgSize; bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT; vkCreateBuffer(dev, &bi, 0, &stg[i]);
            VkMemoryRequirements br; vkGetBufferMemoryRequirements(dev, stg[i], &br); ai.allocationSize = br.size; ai.memoryTypeIndex = memType(br.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            vkAllocateMemory(dev, &ai, 0, &stgMem[i]); vkBindBufferMemory(dev, stg[i], stgMem[i], 0); vkMapMemory(dev, stgMem[i], 0, VK_WHOLE_SIZE, 0, (void**)&stgP[i]);
        }
        iw = w; ih = h;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkAccessFlags sa, VkAccessFlags da) {
        VkImageMemoryBarrier m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; m.srcAccessMask = sa; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = i; m.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &m);
    }
    // where the picture lands in the client area (integer scale, centred); used to map the mouse too
    void placement(int cw, int ch, int w, int h, int& s, int& ox, int& oy) { s = tmax(1, tmin(cw / w, ch / h)); ox = (cw - w * s) / 2; oy = (ch - h * s) / 2; }

    void present(const u32* px, int w, int h) {
        if (!vk) { presentGdi(px, w, h); return; }
        if (dirty) if (!makeSwap()) { if (!vk) presentGdi(px, w, h); Sleep(10); return; }
        if (w != iw || h != ih) makeImage(w, h);
        vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull); u32 im = 0;
        VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else if (r < 0) { dirty = true; return; }
        vkResetFences(dev, 1, &fence[fr]); memcpy(stgP[fr], px, stgSize);
        vkResetCommandPool(dev, pool[fr], 0); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(c, &bi);
        bar(c, img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = w; bc.imageExtent.height = h; bc.imageExtent.depth = 1;
        vkCmdCopyBufferToImage(c, stg[fr], img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
        bar(c, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkClearColorValue cc = {}; VkImageSubresourceRange rr = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; vkCmdClearColorImage(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cc, 1, &rr);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
        int s, ox, oy; placement(scExt.width, scExt.height, w, h, s, ox, oy);
        VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
        b.srcOffsets[1].x = w; b.srcOffsets[1].y = h; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = tmax(0, ox); b.dstOffsets[0].y = tmax(0, oy);
        b.dstOffsets[1].x = tmin((int)scExt.width, ox + w * s); b.dstOffsets[1].y = tmin((int)scExt.height, oy + h * s); b.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT, 0);
        vkEndCommandBuffer(c);
        VkPipelineStageFlags ws = VK_PIPELINE_STAGE_TRANSFER_BIT; VkSubmitInfo sub = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; sub.waitSemaphoreCount = 1; sub.pWaitSemaphores = &semAcq[fr]; sub.pWaitDstStageMask = &ws;
        sub.commandBufferCount = 1; sub.pCommandBuffers = &c; sub.signalSemaphoreCount = 1; sub.pSignalSemaphores = &semDone[im]; vkQueueSubmit(q, 1, &sub, fence[fr]);
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im;
        r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true;
        fr = (fr + 1) % FIF;
    }
    void presentGdi(const u32* px, int w, int h) {
        RECT rc; GetClientRect(hwnd, &rc); int s, ox, oy; placement(rc.right, rc.bottom, w, h, s, ox, oy);
        std::vector<u32> bgr((size_t)w * h); for (size_t i = 0; i < bgr.size(); i++) { u32 c = px[i]; bgr[i] = (c & 0xff) << 16 | (c & 0xff00) | (c >> 16 & 0xff); }
        BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
        HDC dc = GetDC(hwnd); PatBlt(dc, 0, 0, rc.right, rc.bottom, BLACKNESS); SetStretchBltMode(dc, COLORONCOLOR);
        StretchDIBits(dc, ox, oy, w * s, h * s, 0, 0, w, h, bgr.data(), &bi, DIB_RGB_COLORS, SRCCOPY); ReleaseDC(hwnd, dc);
    }
};
