// render.h - raw Vulkan 1.3, or 1.2 with the dynamic rendering and synchronization2 extensions (after murk / mindfuck-sp). vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed.
// Per frame: a sun shadow map, the scene into a small HDR target (view depth kept in alpha), then the post pass
// (ink outlines, grade, dither) with the HUD on top, blown up to the window by a whole number with nearest filtering.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

// Paths are kept as UTF-8 and handed to Windows as UTF-16, so the game works from a folder with any name in it.
static std::wstring widen(const char* s) { int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0); std::wstring w(n > 1 ? n - 1 : 0, L'\0'); if (n > 1) MultiByteToWideChar(CP_UTF8, 0, s, -1, &w[0], n); return w; }
static std::string narrow(const wchar_t* w) { int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, 0, 0, 0, 0); std::string s(n > 1 ? n - 1 : 0, '\0'); if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w, -1, &s[0], n, 0, 0); return s; }
static FILE* ufopen(const char* path, const char* mode) { return _wfopen(widen(path).c_str(), widen(mode).c_str()); }

struct Vtx { float x, y, z; i8 nx, ny, nz, pad; u8 r, g, b, m; };
struct UiV { float x, y; float r, g, b, a; };
struct Light { vec3 pos; float radius; vec3 col; };

struct FrameDesc {
    float time; vec3 cam, r, u, f; float tx, ty;
    vec3 fogCol, skyTop; float fogD, night; vec3 sun; float amb; vec3 sunCol; float shadowK; vec3 ground; float clouds;
    vec3 shadowC; float shadowR;
    float fade, outline, vignette, sat; vec3 flashCol; float flash; int dither; float irisX, irisY, irisR;
    std::vector<Light> lights; std::vector<Vtx> dyn; std::vector<UiV> ui;
    void clear() { lights.clear(); dyn.clear(); ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkEnumerateDeviceExtensionProperties)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer)
// core in 1.3, the same functions with a KHR on the end in 1.2
#define VK_DEV13(X) X(vkQueueSubmit2) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X) VK_DEV13(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SHADOW = 2048;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], shadow[16], cam[4], camR[4], camU[4], camF[4], fogCol[4], skyTop[4], sun[4], sunCol[4], ground[4], misc[4], lp[16][4], lc[16][4]; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf ubo[FIF], dyn[FIF], world, readback; u32 worldCount;
    Img color, depth, final_, shadow; int W, H, scale, targetLines;
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost; VkPipelineLayout plScene, plPost, plUi; VkSampler samp, sampShadow;
    VkPipeline pWorld, pSky, pPost, pUi, pShadow; char shotPath[1100]; int shotK; bool force12 = false;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 8 * 1024 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // cf UNDEFINED = depth only (the shadow pass)
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depthTest, bool depthWrite, int blend, int layout, bool bias = false) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16} }; memcpy(at, a, sizeof a); na = 3; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        if (bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.5f; rs.depthBiasSlopeFactor = 2.0f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthTest; ds.depthWriteEnable = depthWrite; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        if (cf == VK_FORMAT_UNDEFINED) { ri.colorAttachmentCount = 0; ri.depthAttachmentFormat = DF; } else { ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = cf == SF ? DF : VK_FORMAT_UNDEFINED; }
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; shotK = 2; fr = 0; sc = 0; dirty = false; memset(&color, 0, sizeof(Img)); depth = final_ = shadow = color; memset(&readback, 0, sizeof readback); memset(&world, 0, sizeof world); worldCount = 0;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_2) fatal("Vulkan 1.2 or newer is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "CLAUDETTE"; ai.apiVersion = ver >= VK_API_VERSION_1_3 && !force12 ? VK_API_VERSION_1_3 : VK_API_VERSION_1_2;   // --vulkan12 tries the 1.2 path on a 1.3 driver
        const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0; bool core13 = false;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); u32 eff = tmin(p.apiVersion, ai.apiVersion); if (eff < VK_API_VERSION_1_2) continue;
            bool is13 = false;
            if (eff >= VK_API_VERSION_1_3) { VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); is13 = f13.dynamicRendering && f13.synchronization2; }
            if (!is13) {   // Vulkan 1.2: the two extensions this renderer leans on
                u32 ne = 0; vkEnumerateDeviceExtensionProperties(pds[i], 0, &ne, 0); std::vector<VkExtensionProperties> ex(ne + 1); vkEnumerateDeviceExtensionProperties(pds[i], 0, &ne, ex.data()); bool dr = false, s2 = false;
                for (u32 e = 0; e < ne; e++) { if (!strcmp(ex[e].extensionName, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)) dr = true; if (!strcmp(ex[e].extensionName, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME)) s2 = true; }
                if (!dr || !s2) continue;
                VkPhysicalDeviceDynamicRenderingFeaturesKHR fd = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR }; VkPhysicalDeviceSynchronization2FeaturesKHR fs = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR }; fd.pNext = &fs;
                VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &fd; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!fd.dynamicRendering || !fs.synchronization2) continue; }
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = (p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1) * 2 + (is13 ? 1 : 0); if (score > best) { best = score; pd = pds[i]; qf = j; props = p; core13 = is13; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 (or 1.2 with dynamic rendering) found.\nUpdate the graphics driver.");
        LOG("gpu: %s, %s", props.deviceName, core13 ? "Vulkan 1.3" : "Vulkan 1.2 + KHR_dynamic_rendering + KHR_synchronization2"); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE;
        VkPhysicalDeviceDynamicRenderingFeaturesKHR fd = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES_KHR }; VkPhysicalDeviceSynchronization2FeaturesKHR fs = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES_KHR }; fd.dynamicRendering = fs.synchronization2 = VK_TRUE; fd.pNext = &fs;
        const char* dx[3] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME, VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME };
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = core13 ? (void*)&f13 : (void*)&fd; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = core13 ? 1 : 3; di.ppEnabledExtensionNames = dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, core13 ? #n : #n "KHR"); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV13(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        VkSamplerCreateInfo ss = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; ss.magFilter = ss.minFilter = VK_FILTER_LINEAR; ss.addressModeU = ss.addressModeV = ss.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER; ss.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        ss.compareEnable = VK_TRUE; ss.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &ss, 0, &sampShadow));
        VkDescriptorSetLayoutBinding b[2] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 2; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; dl.bindingCount = 1; dl.pBindings = &pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[2] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF + 1} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 1; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i])); da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64 }, pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.pSetLayouts = &dslPost; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.setLayoutCount = 0; li.pPushConstantRanges = &pr2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, true, true, 0, 1); pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0);
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, 0, 1, true);
        pPost = makePipe(SPV(post_vert), SPV(post_frag), plPost, CF, false, false, 0, 0); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3);
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkDescriptorImageInfo ii = { sampShadow, shadow.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
            VkWriteDescriptorSet wd[2] = { { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }, { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET } };
            wd[0].dstSet = dsScene[i]; wd[0].descriptorCount = 1; wd[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd[0].pBufferInfo = &bi;
            wd[1].dstSet = dsScene[i]; wd[1].dstBinding = 1; wd[1].descriptorCount = 1; wd[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[1].pImageInfo = &ii;
            vkUpdateDescriptorSets(dev, 2, wd, 0, 0); }
        makeSwap();
    }
    void setWorld(const std::vector<Vtx>& v) {
        VKC(vkDeviceWaitIdle(dev)); freeBuf(world); worldCount = (u32)v.size(); if (!worldCount) return; VkDeviceSize n = v.size() * sizeof(Vtx);
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, v.data(), (size_t)n); world = makeBuf(n, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); VkBufferCopy c = { 0, 0, n }; vkCmdCopyBuffer(cb[0], s.b, world.b, 1, &c); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s);
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; } curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        // a present on the old swapchain may still be waiting on these: retire them, and destroy only at shutdown
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]); semDone.clear();
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        freeImg(color); freeImg(depth); freeImg(final_); freeBuf(readback);
        color = makeImg(W, H, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        VkDescriptorImageInfo ii = { samp, color.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = dsPost; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d", e.width, e.height, W, H, scale); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    float zn = 0.05f, zf = 600.0f;
    void fillUbo(u8* dst, const FrameDesc& f) {
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[14] = B;
        // the sun's orthographic view, centred on the hole
        vec3 fwd = -norm(f.sun), rt = norm(cross(fwd, fabsf(fwd.y) > 0.99f ? V(1, 0, 0) : V(0, 1, 0))), u2 = cross(rt, fwd); float R = tmax(f.shadowR, 1.0f), D = R + 40;
        vec3 C = f.shadowC; float row[3][4] = { { rt.x / R, rt.y / R, rt.z / R, -dot(rt, C) / R }, { u2.x / R, u2.y / R, u2.z / R, -dot(u2, C) / R }, { fwd.x / (2 * D), fwd.y / (2 * D), fwd.z / (2 * D), 0.5f - dot(fwd, C) / (2 * D) } };
        for (int rr = 0; rr < 3; rr++) for (int c = 0; c < 4; c++) u.shadow[c * 4 + rr] = row[rr][c]; u.shadow[15] = 1;
        memcpy(u.cam, &f.cam, 12); u.cam[3] = f.time; memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.u, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12);
        memcpy(u.fogCol, &f.fogCol, 12); u.fogCol[3] = f.fogD; memcpy(u.skyTop, &f.skyTop, 12); u.skyTop[3] = f.night; vec3 sn = norm(f.sun); memcpy(u.sun, &sn, 12); u.sun[3] = f.amb;
        memcpy(u.sunCol, &f.sunCol, 12); u.sunCol[3] = f.shadowK; memcpy(u.ground, &f.ground, 12); u.misc[0] = f.clouds; u.misc[2] = (float)W; u.misc[3] = (float)H;
        std::vector<std::pair<float, int>> order; for (size_t i = 0; i < f.lights.size(); i++) { vec3 d = f.lights[i].pos - f.cam; float dd = len(d) - f.lights[i].radius; if (dd < 80) order.push_back(std::make_pair(dd, (int)i)); }
        std::sort(order.begin(), order.end()); for (size_t k = 0; k < order.size() && k < 16; k++) { const Light& L = f.lights[order[k].second]; vec3 rel = L.pos - f.cam; memcpy(u.lp[k], &rel, 12); u.lp[k][3] = L.radius; memcpy(u.lc[k], &L.col, 12); }
        memcpy(dst, &u, sizeof u);
    }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(ubo[fr].p, f);
        VkDeviceSize dynAt = 0, uiAt = 0; size_t nb = f.dyn.size() * sizeof(Vtx), nu = f.ui.size() * sizeof(UiV); bool haveDyn = nb && nb <= DYN_BYTES / 2, haveUi = nu && nu <= DYN_BYTES / 2;
        if (haveDyn) memcpy(dyn[fr].p, f.dyn.data(), nb); uiAt = DYN_BYTES / 2; if (haveUi) memcpy(dyn[fr].p + uiAt, f.ui.data(), nu);
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        VkDeviceSize zero = 0;
        // ---- sun shadow map
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shadow.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = SHADOW; ri.renderArea.extent.height = SHADOW; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)SHADOW, (float)SHADOW, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)SHADOW, (u32)SHADOW} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow);
            if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }
            if (haveDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
        }
        bar(c, shadow.i, DA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // ---- the scene
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld);
            if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }
            if (haveDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
        }
        bar(c, color.i, CA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = final_.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            float pc[16] = { (float)W, (float)H, f.time, f.fade, f.outline, f.dither ? 1.0f : 0.0f, f.vignette, f.sat, f.flashCol.x, f.flashCol.y, f.flashCol.z, f.flash, f.irisX, f.irisY, f.irisR, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64, pc); vkCmdDraw(c, 3, 1, 0, 0);
            if (haveUi) { float res[4] = { (float)W, (float)H, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &uiAt); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
        }
        bar(c, final_.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale; VkImageBlit bl[4] = {}; int nbk = 0;
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue; VkImageBlit& b = bl[nbk++]; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[0].x = x ? cw : 0; b.srcOffsets[0].y = y ? ch : 0; b.srcOffsets[1].x = x ? cw + 1 : cw; b.srcOffsets[1].y = y ? ch + 1 : ch; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = x ? cw * scale : 0; b.dstOffsets[0].y = y ? ch * scale : 0; b.dstOffsets[1].x = x ? scExt.width : cw * scale; b.dstOffsets[1].y = y ? scExt.height : ch * scale; b.dstOffsets[1].z = 1; }
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nbk, bl, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks), scaled up by shotK so it is readable
        const int K = shotK; int w = W * K, h = H * K; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); bool bgr = false; (void)bgr;
        for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((y / K) * W + x / K) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = ufopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(color); freeImg(depth); freeImg(final_); freeImg(shadow); freeBuf(readback); freeBuf(world);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(dyn[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pWorld, pSky, pPost, pUi, pShadow }; for (int i = 0; i < 5; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroySampler(dev, samp, 0); vkDestroySampler(dev, sampShadow, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); for (size_t i = 0; i < semOld.size(); i++) vkDestroySemaphore(dev, semOld[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
