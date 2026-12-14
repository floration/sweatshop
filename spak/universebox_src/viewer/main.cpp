// UniverseBox viewer: Win32 + raw Vulkan, no other dependencies.
//
// Renders the portable core per pixel in a compute shader, tonemaps, and blits
// to the swapchain. Also bakes the same scene on the GPU and on the CPU so the
// two paths can be compared from inside the viewer.
//
//   ubx_viewer.exe [scene.ubx] [--bake-height N]
//
// Controls
//   Left-drag        look around            Mouse wheel   field of view
//   Up / Down        sun elevation (Shift = x5)
//   Left / Right     sun azimuth
//   PgUp / PgDn      observer altitude x2 / /2 (ground to deep space)
//   + / -            exposure (switches to manual)    E  toggle auto exposure
//   1..5             toggle atmosphere, sun, galaxy, stars, ground
//   G                next random seed       R  reload scene file
//   [ / ]            render resolution scale         V  toggle vsync
//   F9               GPU bake  -> ubx_gpu_bake.hdr / .exr
//   F10              CPU bake  -> ubx_cpu_bake.hdr, then compare with the GPU bake
//   Esc              quit
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <cstdarg>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "ubx/core/sky.h"
#include "ubx/host/bake.h"
#include "ubx/host/config.h"
#include "vk_common.h"

using namespace ubx;

namespace {

constexpr double kDeg = 3.14159265358979 / 180.0;

struct Viewer {
    // window
    HWND hwnd = nullptr;
    bool running = true;
    bool resized = false;
    bool minimized = false;

    // vulkan
    ubxvk::Context ctx;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    VkFormat swapFormat = VK_FORMAT_UNDEFINED;
    VkExtent2D extent{0, 0};
    std::vector<VkImage> swapImages;
    std::vector<VkSemaphore> renderDone;  // one per swapchain image
    VkSemaphore imageReady = VK_NULL_HANDLE;
    VkFence frameFence = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    bool vsync = true;

    ubxvk::Image display;
    ubxvk::Image bake;
    ubxvk::Buffer ubo;
    ubxvk::SkyPipeline sky;
    std::vector<uint32_t> spirv;

    // scene & camera
    Config cfg;
    std::string scenePath;
    uint32_t bakeHeight = 1024;
    double yaw = 0.0, pitch = 10.0 * kDeg, fovY = 70.0 * kDeg;
    float ev100 = 0.0f;
    bool autoEv = true;
    uint32_t layers = UBX_LAYER_ALL;
    float renderScale = 1.0f;
    bool paramsDirty = true;
    bool exposureDirty = true;

    // input
    bool dragging = false;
    POINT lastMouse{0, 0};

    // stats
    double frameMs = 0.0;
    std::chrono::steady_clock::time_point lastTitle = std::chrono::steady_clock::now();
};

Viewer* g_app = nullptr;

void vlog(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    std::fputs(buf, stdout);
    std::fflush(stdout);
    OutputDebugStringA(buf);
}

void camera_basis(const Viewer& v, vec3& right, vec3& up, vec3& fwd) {
    fwd = vec3(float(std::cos(v.pitch) * std::sin(v.yaw)), float(std::sin(v.pitch)),
               float(-std::cos(v.pitch) * std::cos(v.yaw)));
    right = normalize(cross(fwd, vec3(0.0f, 1.0f, 0.0f)));
    up = cross(right, fwd);
}

// Auto exposure: evaluate the *same* core on the CPU over a sparse grid of the
// current view, take the log-average luminance (sun disk excluded), and map it
// to EV100 with the standard reflected-light calibration (K = 12.5).
void update_auto_exposure(Viewer& v) {
    if (!v.autoEv) return;
    UbxParams P = pack_params(v.cfg, 0.01);
    vec3 right, up, fwd;
    camera_basis(v, right, up, fwd);
    double aspect = double(v.extent.width) / std::max(1u, v.extent.height);
    double ty = std::tan(v.fovY * 0.5), tx = ty * aspect;
    double sumLog = 0.0;
    int n = 0;
    const uint32_t mask = v.layers & ~UBX_LAYER_SUN;
    for (int j = 0; j < 6; ++j)
        for (int i = 0; i < 8; ++i) {
            float x = float(((i + 0.5) / 8.0 * 2.0 - 1.0) * tx);
            float y = float(((j + 0.5) / 6.0 * 2.0 - 1.0) * ty);
            vec3 d = normalize(fwd + right * x - up * y);
            float L = ubx_luminance(ubx_sky_layers(P, d, mask));
            sumLog += std::log(std::max(L, 1e-7f));
            ++n;
        }
    double Lavg = std::exp(sumLog / n);
    v.ev100 = float(std::log2(Lavg * 100.0 / 12.5));
}

// ---------------------------------------------------------------------------
// swapchain
// ---------------------------------------------------------------------------

void destroy_swapchain(Viewer& v) {
    for (VkSemaphore s : v.renderDone) vkDestroySemaphore(v.ctx.device, s, nullptr);
    v.renderDone.clear();
    ubxvk::destroy_image(v.ctx, v.display);
    if (v.swapchain) vkDestroySwapchainKHR(v.ctx.device, v.swapchain, nullptr);
    v.swapchain = VK_NULL_HANDLE;
    v.swapImages.clear();
}

void create_swapchain(Viewer& v) {
    VkSurfaceCapabilitiesKHR caps;
    VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(v.ctx.phys, v.surface, &caps));
    if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) {
        vlog("Swapchain images cannot be transfer destinations on this device\n");
        std::abort();
    }
    RECT rc;
    GetClientRect(v.hwnd, &rc);
    VkExtent2D ext = caps.currentExtent;
    if (ext.width == 0xFFFFFFFFu) {
        ext.width = uint32_t(std::max<LONG>(1, rc.right - rc.left));
        ext.height = uint32_t(std::max<LONG>(1, rc.bottom - rc.top));
    }
    ext.width = std::clamp(ext.width, caps.minImageExtent.width, caps.maxImageExtent.width);
    ext.height = std::clamp(ext.height, caps.minImageExtent.height, caps.maxImageExtent.height);
    if (ext.width == 0 || ext.height == 0) {
        v.minimized = true;
        return;
    }
    v.extent = ext;

    // We tonemap and sRGB-encode in the shader, so pick a UNORM format.
    uint32_t nf = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(v.ctx.phys, v.surface, &nf, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(nf);
    vkGetPhysicalDeviceSurfaceFormatsKHR(v.ctx.phys, v.surface, &nf, formats.data());
    VkSurfaceFormatKHR fmt = formats[0];
    for (auto& f : formats)
        if ((f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            fmt = f;
            break;
        }
    v.swapFormat = fmt.format;

    uint32_t np = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(v.ctx.phys, v.surface, &np, nullptr);
    std::vector<VkPresentModeKHR> modes(np);
    vkGetPhysicalDeviceSurfacePresentModesKHR(v.ctx.phys, v.surface, &np, modes.data());
    VkPresentModeKHR mode = VK_PRESENT_MODE_FIFO_KHR;
    if (!v.vsync) {
        for (auto m : modes)
            if (m == VK_PRESENT_MODE_MAILBOX_KHR) mode = m;
        if (mode == VK_PRESENT_MODE_FIFO_KHR)
            for (auto m : modes)
                if (m == VK_PRESENT_MODE_IMMEDIATE_KHR) mode = m;
    }

    uint32_t count = caps.minImageCount + 1;
    if (caps.maxImageCount && count > caps.maxImageCount) count = caps.maxImageCount;

    VkSwapchainCreateInfoKHR sci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sci.surface = v.surface;
    sci.minImageCount = count;
    sci.imageFormat = fmt.format;
    sci.imageColorSpace = fmt.colorSpace;
    sci.imageExtent = ext;
    sci.imageArrayLayers = 1;
    sci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    sci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    sci.preTransform = caps.currentTransform;
    sci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sci.presentMode = mode;
    sci.clipped = VK_TRUE;
    VK_CHECK(vkCreateSwapchainKHR(v.ctx.device, &sci, nullptr, &v.swapchain));

    uint32_t ni = 0;
    vkGetSwapchainImagesKHR(v.ctx.device, v.swapchain, &ni, nullptr);
    v.swapImages.resize(ni);
    vkGetSwapchainImagesKHR(v.ctx.device, v.swapchain, &ni, v.swapImages.data());
    VkSemaphoreCreateInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    v.renderDone.resize(ni);
    for (auto& s : v.renderDone) VK_CHECK(vkCreateSemaphore(v.ctx.device, &si, nullptr, &s));

    // Internal render target at (possibly) reduced resolution; the blit upscales.
    uint32_t w = std::max(1u, uint32_t(ext.width * v.renderScale));
    uint32_t h = std::max(1u, uint32_t(ext.height * v.renderScale));
    v.display = ubxvk::create_image(v.ctx, w, h, VK_FORMAT_R8G8B8A8_UNORM,
                                    VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    ubxvk::write_sky_descriptors(v.ctx, v.sky, v.ubo, v.display.view, v.bake.view);
    v.minimized = false;
    v.paramsDirty = true;
    v.exposureDirty = true;
}

void recreate_swapchain(Viewer& v) {
    vkDeviceWaitIdle(v.ctx.device);
    destroy_swapchain(v);
    create_swapchain(v);
}

// ---------------------------------------------------------------------------
// baking
// ---------------------------------------------------------------------------

void upload_params(Viewer& v, double pixelAngle) {
    UbxParams P = pack_params(v.cfg, pixelAngle);
    std::memcpy(v.ubo.mapped, &P, sizeof(P));
}

void gpu_bake(Viewer& v) {
    vkDeviceWaitIdle(v.ctx.device);
    upload_params(v, 3.14159265358979 / v.bake.height);
    auto t0 = std::chrono::steady_clock::now();
    ImageF img = ubxvk::gpu_bake_equirect(v.ctx, v.sky, v.bake, v.layers);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    write_hdr("ubx_gpu_bake.hdr", img);
    write_exr("ubx_gpu_bake.exr", img);
    vlog("GPU bake %ux%u in %.2f s -> ubx_gpu_bake.hdr / .exr\n", v.bake.width, v.bake.height, secs);
    v.paramsDirty = true;
}

void cpu_bake_and_compare(Viewer& v) {
    BakeOptions opt;
    opt.layers = v.layers;
    vlog("CPU bake %ux%u running...\n", v.bake.width, v.bake.height);
    auto t0 = std::chrono::steady_clock::now();
    ImageF cpu = bake_equirect(v.cfg, int(v.bake.height), opt);
    double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    write_hdr("ubx_cpu_bake.hdr", cpu);
    vlog("CPU bake done in %.2f s -> ubx_cpu_bake.hdr\n", secs);

    ImageF gpu;
    std::string err;
    if (!read_hdr("ubx_gpu_bake.hdr", gpu, err) || gpu.width != cpu.width || gpu.height != cpu.height) {
        vlog("No matching GPU bake to compare against yet (press F9 first with the same scene).\n");
        return;
    }
    // compare after the same RGBE quantisation on both sides
    ImageF cpuQ;
    read_hdr("ubx_cpu_bake.hdr", cpuQ, err);
    double se = 0, sr = 0;
    for (size_t i = 0; i < cpuQ.rgb.size(); ++i) {
        double d = double(cpuQ.rgb[i]) - gpu.rgb[i];
        se += d * d;
        sr += double(cpuQ.rgb[i]) * cpuQ.rgb[i];
    }
    double rms = std::sqrt(se / std::max(sr, 1e-30));
    vlog("CPU vs GPU relative RMS error: %.6f %s\n", rms, rms < 0.01 ? "(match)" : "(MISMATCH)");
    char title[256];
    std::snprintf(title, sizeof(title), "UniverseBox | CPU vs GPU relative RMS %.6f", rms);
    SetWindowTextA(v.hwnd, title);
}

void reload_scene(Viewer& v) {
    if (v.scenePath.empty()) return;
    Config c;
    std::string err;
    if (!load_config(v.scenePath, c, err)) {
        vlog("reload failed: %s\n", err.c_str());
        return;
    }
    v.cfg = c;
    v.paramsDirty = v.exposureDirty = true;
    vlog("reloaded %s\n", v.scenePath.c_str());
}

// ---------------------------------------------------------------------------
// frame
// ---------------------------------------------------------------------------

void draw_frame(Viewer& v) {
    if (v.minimized) {
        Sleep(16);
        create_swapchain(v);
        return;
    }
    if (v.resized) {
        v.resized = false;
        recreate_swapchain(v);
        if (v.minimized) return;
    }
    auto t0 = std::chrono::steady_clock::now();
    VK_CHECK(vkWaitForFences(v.ctx.device, 1, &v.frameFence, VK_TRUE, UINT64_MAX));

    if (v.paramsDirty) {
        // star PSF tracks the on-screen pixel size so stars stay crisp at any zoom
        upload_params(v, 2.0 * std::tan(v.fovY * 0.5) / v.display.height);
        v.paramsDirty = false;
    }
    if (v.exposureDirty) {
        update_auto_exposure(v);
        v.exposureDirty = false;
    }

    uint32_t idx = 0;
    VkResult acq = vkAcquireNextImageKHR(v.ctx.device, v.swapchain, UINT64_MAX, v.imageReady, VK_NULL_HANDLE, &idx);
    if (acq == VK_ERROR_OUT_OF_DATE_KHR) {
        recreate_swapchain(v);
        return;
    }
    if (acq != VK_SUCCESS && acq != VK_SUBOPTIMAL_KHR) VK_CHECK(acq);
    VK_CHECK(vkResetFences(v.ctx.device, 1, &v.frameFence));

    VkCommandBuffer cb = v.cmd;
    VK_CHECK(vkResetCommandBuffer(cb, 0));
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_CHECK(vkBeginCommandBuffer(cb, &bi));

    ubxvk::image_barrier(cb, v.display.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0,
                         VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    vec3 right, up, fwd;
    camera_basis(v, right, up, fwd);
    float ty = float(std::tan(v.fovY * 0.5));
    float tx = ty * float(v.extent.width) / float(v.extent.height);
    ubxvk::SkyPush pc{};
    pc.right[0] = right.x, pc.right[1] = right.y, pc.right[2] = right.z;
    pc.up[0] = up.x, pc.up[1] = up.y, pc.up[2] = up.z;
    pc.fwd[0] = fwd.x, pc.fwd[1] = fwd.y, pc.fwd[2] = fwd.z;
    pc.proj[0] = tx, pc.proj[1] = ty, pc.proj[2] = v.ev100, pc.proj[3] = 0.0f;
    pc.info[0] = v.display.width, pc.info[1] = v.display.height, pc.info[2] = v.layers, pc.info[3] = 0;
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, v.sky.pipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, v.sky.layout, 0, 1, &v.sky.set, 0, nullptr);
    vkCmdPushConstants(cb, v.sky.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
    vkCmdDispatch(cb, (v.display.width + 7) / 8, (v.display.height + 7) / 8, 1);

    ubxvk::image_barrier(cb, v.display.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkImage swapImg = v.swapImages[idx];
    ubxvk::image_barrier(cb, swapImg, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0,
                         VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.srcOffsets[1] = {int32_t(v.display.width), int32_t(v.display.height), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    blit.dstOffsets[1] = {int32_t(v.extent.width), int32_t(v.extent.height), 1};
    vkCmdBlitImage(cb, v.display.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, swapImg,
                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &blit, VK_FILTER_LINEAR);
    ubxvk::image_barrier(cb, swapImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                         VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
    VK_CHECK(vkEndCommandBuffer(cb));

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.waitSemaphoreCount = 1;
    si.pWaitSemaphores = &v.imageReady;
    si.pWaitDstStageMask = &waitStage;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &v.renderDone[idx];
    VK_CHECK(vkQueueSubmit(v.ctx.queue, 1, &si, v.frameFence));

    VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    pi.waitSemaphoreCount = 1;
    pi.pWaitSemaphores = &v.renderDone[idx];
    pi.swapchainCount = 1;
    pi.pSwapchains = &v.swapchain;
    pi.pImageIndices = &idx;
    VkResult pr = vkQueuePresentKHR(v.ctx.queue, &pi);
    if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) v.resized = true;
    else if (pr != VK_SUCCESS) VK_CHECK(pr);

    // Frame time = CPU time between fence waits, a fine proxy with one frame in flight.
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    v.frameMs = v.frameMs * 0.9 + ms * 0.1;
    auto now = std::chrono::steady_clock::now();
    if (now - v.lastTitle > std::chrono::milliseconds(400)) {
        v.lastTitle = now;
        char title[512];
        std::snprintf(title, sizeof(title),
                      "UniverseBox | %.1f ms | %ux%u | EV100 %.1f%s | alt %.0f m | sun %.1f / %.1f deg | fov %.0f | "
                      "layers %c%c%c%c%c | seed %u",
                      v.frameMs, v.display.width, v.display.height, v.ev100, v.autoEv ? " auto" : "", v.cfg.altitude_m,
                      v.cfg.sun_elevation_deg, v.cfg.sun_azimuth_deg, v.fovY / kDeg,
                      (v.layers & UBX_LAYER_ATMOSPHERE) ? 'A' : '-', (v.layers & UBX_LAYER_SUN) ? 'S' : '-',
                      (v.layers & UBX_LAYER_GALAXY) ? 'G' : '-', (v.layers & UBX_LAYER_STARS) ? '*' : '-',
                      (v.layers & UBX_LAYER_GROUND) ? 'P' : '-', v.cfg.seed);
        SetWindowTextA(v.hwnd, title);
    }
}

// ---------------------------------------------------------------------------
// input
// ---------------------------------------------------------------------------

void on_key(Viewer& v, WPARAM key) {
    bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    double step = shift ? 5.0 : 1.0;
    switch (key) {
        case VK_ESCAPE: v.running = false; break;
        case VK_UP: v.cfg.sun_elevation_deg = std::min(90.0, v.cfg.sun_elevation_deg + step); break;
        case VK_DOWN: v.cfg.sun_elevation_deg = std::max(-90.0, v.cfg.sun_elevation_deg - step); break;
        case VK_LEFT: v.cfg.sun_azimuth_deg -= 2.0 * step; break;
        case VK_RIGHT: v.cfg.sun_azimuth_deg += 2.0 * step; break;
        case VK_PRIOR: v.cfg.altitude_m = std::min(1e9, std::max(1.0, v.cfg.altitude_m) * 2.0); break;
        case VK_NEXT: v.cfg.altitude_m = std::max(1.0, v.cfg.altitude_m * 0.5); break;
        case VK_ADD:
        case VK_OEM_PLUS: v.autoEv = false; v.ev100 += 0.5f; return;
        case VK_SUBTRACT:
        case VK_OEM_MINUS: v.autoEv = false; v.ev100 -= 0.5f; return;
        case 'E': v.autoEv = !v.autoEv; break;
        case '1': v.layers ^= UBX_LAYER_ATMOSPHERE; break;
        case '2': v.layers ^= UBX_LAYER_SUN; break;
        case '3': v.layers ^= UBX_LAYER_GALAXY; break;
        case '4': v.layers ^= UBX_LAYER_STARS; break;
        case '5': v.layers ^= UBX_LAYER_GROUND; break;
        case 'G': v.cfg.seed += 1; break;
        case 'R': reload_scene(v); break;
        case 'V': v.vsync = !v.vsync; v.resized = true; break;
        case VK_OEM_4: v.renderScale = std::max(0.25f, v.renderScale - 0.25f); v.resized = true; break;
        case VK_OEM_6: v.renderScale = std::min(1.0f, v.renderScale + 0.25f); v.resized = true; break;
        case VK_F9: gpu_bake(v); return;
        case VK_F10: cpu_bake_and_compare(v); return;
        default: return;
    }
    v.paramsDirty = true;
    v.exposureDirty = true;
}

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Viewer* v = g_app;
    if (!v) return DefWindowProcA(hwnd, msg, wp, lp);
    switch (msg) {
        case WM_CLOSE: v->running = false; return 0;
        case WM_SIZE:
            v->resized = true;
            v->minimized = (wp == SIZE_MINIMIZED);
            return 0;
        case WM_KEYDOWN: on_key(*v, wp); return 0;
        case WM_LBUTTONDOWN:
            v->dragging = true;
            v->lastMouse = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:
            v->dragging = false;
            ReleaseCapture();
            v->exposureDirty = true;
            return 0;
        case WM_MOUSEMOVE:
            if (v->dragging) {
                POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                double k = v->fovY / std::max(1u, v->extent.height);  // one pixel = one pixel of view
                v->yaw -= (p.x - v->lastMouse.x) * k;
                v->pitch = std::clamp(v->pitch + (p.y - v->lastMouse.y) * k, -89.0 * kDeg, 89.0 * kDeg);
                v->lastMouse = p;
            }
            return 0;
        case WM_MOUSEWHEEL: {
            double notches = GET_WHEEL_DELTA_WPARAM(wp) / double(WHEEL_DELTA);
            v->fovY = std::clamp(v->fovY * std::pow(0.85, notches), 1.0 * kDeg, 140.0 * kDeg);
            v->paramsDirty = v->exposureDirty = true;
            return 0;
        }
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

std::string exe_dir() {
    char buf[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::string s(buf, n);
    size_t p = s.find_last_of("\\/");
    return p == std::string::npos ? "." : s.substr(0, p);
}

}  // namespace

int main(int argc, char** argv) {
    Viewer v;
    g_app = &v;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--bake-height" && i + 1 < argc) v.bakeHeight = uint32_t(std::atoi(argv[++i]));
        else v.scenePath = a;
    }
    if (!v.scenePath.empty()) {
        std::string err;
        if (!load_config(v.scenePath, v.cfg, err)) {
            vlog("%s\n", err.c_str());
            return 1;
        }
    }
    std::string spvPath = exe_dir() + "\\sky.comp.spv";
    if (!ubxvk::load_spirv(spvPath, v.spirv)) {
        vlog("Cannot load %s\n", spvPath.c_str());
        return 1;
    }

    HINSTANCE inst = GetModuleHandleA(nullptr);
    WNDCLASSA wc{};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "UniverseBoxViewer";
    RegisterClassA(&wc);
    RECT r{0, 0, 1600, 900};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    v.hwnd = CreateWindowA(wc.lpszClassName, "UniverseBox", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                           r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, nullptr);
    ShowWindow(v.hwnd, SW_SHOW);

    ubxvk::create_context(
        v.ctx, {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME}, {VK_KHR_SWAPCHAIN_EXTENSION_NAME},
        [&](VkInstance instance) {
            VkWin32SurfaceCreateInfoKHR sci{VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR};
            sci.hinstance = inst;
            sci.hwnd = v.hwnd;
            VkSurfaceKHR s;
            VK_CHECK(vkCreateWin32SurfaceKHR(instance, &sci, nullptr, &s));
            return s;
        },
        &v.surface);
    vlog("UniverseBox viewer on %s\n", v.ctx.props.deviceName);

    v.ubo = ubxvk::create_host_buffer(v.ctx, sizeof(UbxParams), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    v.bake = ubxvk::create_image(v.ctx, v.bakeHeight * 2, v.bakeHeight, VK_FORMAT_R32G32B32A32_SFLOAT,
                                 VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    // The bake image must be in GENERAL layout whenever the shader may touch it.
    ubxvk::run_once(v.ctx, [&](VkCommandBuffer cb) {
        ubxvk::image_barrier(cb, v.bake.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0,
                             VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                             VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    });
    v.sky = ubxvk::create_sky_pipeline(v.ctx, v.spirv);

    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = v.ctx.pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1;
    VK_CHECK(vkAllocateCommandBuffers(v.ctx.device, &cai, &v.cmd));
    VkSemaphoreCreateInfo semi{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VK_CHECK(vkCreateSemaphore(v.ctx.device, &semi, nullptr, &v.imageReady));
    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    VK_CHECK(vkCreateFence(v.ctx.device, &fi, nullptr, &v.frameFence));

    create_swapchain(v);
    v.resized = false;

    while (v.running) {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!v.running) break;
        if (v.dragging) v.exposureDirty = true;
        draw_frame(v);
    }

    vkDeviceWaitIdle(v.ctx.device);
    destroy_swapchain(v);
    vkDestroyFence(v.ctx.device, v.frameFence, nullptr);
    vkDestroySemaphore(v.ctx.device, v.imageReady, nullptr);
    ubxvk::destroy_sky_pipeline(v.ctx, v.sky);
    ubxvk::destroy_image(v.ctx, v.bake);
    ubxvk::destroy_buffer(v.ctx, v.ubo);
    vkDestroySurfaceKHR(v.ctx.instance, v.surface, nullptr);
    ubxvk::destroy_context(v.ctx);
    DestroyWindow(v.hwnd);
    return 0;
}
