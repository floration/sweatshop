// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
// Three passes: the scene (black unless something lights it: a muzzle flash for one frame, your sonar's ring), then the
// "retina" pass that keeps the brightest of this frame and a fading, bleeding copy of every frame before it, then the
// screen (tone, film grain, the HUD). Light never leaks through walls: the shader walks the wall grid toward each light.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "arena.h"
#include "shaders_spv.h"

struct Vtx { float p[3], n[3], c[3], m; };
struct UiV { float x, y; float r, g, b, a; };
enum MeshId { MS_ARENA, MS_BODY, MS_STONE, MS_FLASH, MS_COUNT };
struct DrawItem { int mesh; float xf[4]; float tint[4]; };
struct LightD { vec3 pos; float radius; vec3 col; };
struct PingD { vec3 o; float r, strength, width; };
struct FrameDesc {
    float time, dt; vec3 cam; float yaw, pitch, fovy; std::vector<LightD> lights; std::vector<PingD> pings; vec3 amb; float decay, red, grain, exposure;
    std::vector<DrawItem> draws; std::vector<UiV> ui;
    void clear() { lights.clear(); pings.clear(); draws.clear(); ui.clear(); amb = V(0, 0, 0); red = 0; grain = 0.035f; exposure = 1.4f; decay = 1.6f; }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkEnumerateDeviceExtensionProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) X(vkCmdClearColorImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

static int g_validationErrors = 0;
static VKAPI_ATTR VkBool32 VKAPI_CALL vkDebug(VkDebugUtilsMessageSeverityFlagBitsEXT sev, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) { if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) g_validationErrors++; LOG("[validation] %s", d->pMessage); }
    return VK_FALSE;
}

struct Renderer {
    static const int FIF = 2, MAXL = 6, MAXP = 4;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], cam[4], amb[4], lp[MAXL][4], lc[MAXL][4], pg[MAXP][4], pc[MAXP][4], info[4]; u32 grid[32]; };
    struct Range { u32 first, count; };

    HMODULE dll; VkInstance inst; VkDebugUtilsMessengerEXT dbg; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr; u32 frameNo;
    Buf ubo[FIF], dyn[FIF], verts, readback; Img scene, depth, hist[2], final_; int W, H, scale, targetLines; bool histClear;
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsEcho[2], dsFinal[2]; VkPipelineLayout plScene, plPost, plUi; VkSampler samp;
    VkPipeline pScene, pEcho, pFinal, pUi; Range range[MS_COUNT]; u32 grid[32]; char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 2 * 1024 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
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

    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depth_, int blend, int layout) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},{2,0,VK_FORMAT_R32G32B32_SFLOAT,24},{3,0,VK_FORMAT_R32_SFLOAT,36} }; memcpy(at, a, sizeof a); na = 4; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depth_; ds.depthWriteEnable = depth_; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = depth_ ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool validate, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; frameNo = 0; sc = 0; dbg = 0; dirty = false; histClear = true; memset(&scene, 0, sizeof(Img)); depth = hist[0] = hist[1] = final_ = scene; memset(&readback, 0, sizeof readback); memset(&verts, 0, sizeof verts); memset(grid, 0, sizeof grid);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "HEARSAY"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[3] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME }; const char* lay = "VK_LAYER_KHRONOS_validation"; bool haveLayer = false;
        if (validate) { u32 n = 0; vkEnumerateInstanceLayerProperties(&n, 0); std::vector<VkLayerProperties> l(n + 1); vkEnumerateInstanceLayerProperties(&n, l.data()); for (u32 i = 0; i < n; i++) if (!strcmp(l[i].layerName, lay)) haveLayer = true; LOG("validation layer: %s", haveLayer ? "on" : "not installed"); }
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = haveLayer ? 3 : 2; ici.ppEnabledExtensionNames = ext; if (haveLayer) { ici.enabledLayerCount = 1; ici.ppEnabledLayerNames = &lay; }
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        if (haveLayer) { PFN_vkCreateDebugUtilsMessengerEXT f = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkCreateDebugUtilsMessengerEXT"); VkDebugUtilsMessengerCreateInfoEXT d = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT }; d.messageSeverity = 0x1100; d.messageType = 7; d.pfnUserCallback = vkDebug; if (f) f(inst, &d, 0, &dbg); }
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s, Vulkan %u.%u.%u", props.deviceName, VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion), VK_API_VERSION_PATCH(props.apiVersion)); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 1; dl.pBindings = &b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb[2] = { {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0}, {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0} }; dl.bindingCount = 2; dl.pBindings = pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[2] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 8} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 4; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i]));
        da.pSetLayouts = &dslPost; for (int i = 0; i < 2; i++) { VKC(vkAllocateDescriptorSets(dev, &da, &dsEcho[i])); VKC(vkAllocateDescriptorSets(dev, &da, &dsFinal[i])); }
        VkPushConstantRange prS = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 }, prP = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 }, prU = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &prS; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        li.pSetLayouts = &dslPost; li.pPushConstantRanges = &prP; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.setLayoutCount = 0; li.pPushConstantRanges = &prU; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
#define SPV(n) spv_##n, sizeof spv_##n
        pScene = makePipe(SPV(scene_vert), SPV(scene_frag), plScene, SF, true, 0, 1); pEcho = makePipe(SPV(post_vert), SPV(echo_frag), plPost, SF, false, 0, 0);
        pFinal = makePipe(SPV(post_vert), SPV(final_frag), plPost, CF, false, 0, 0); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, 1, 3);
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wr = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wr.dstSet = dsScene[i]; wr.descriptorCount = 1; wr.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wr.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wr, 0, 0); }
        makeSwap();
    }
    // Device must be idle or the target unused.
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, data, (size_t)n); dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); VkBufferCopy c = { 0, 0, n }; vkCmdCopyBuffer(cb[0], s.b, dst.b, 1, &c); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s);
    }

    // ------------------------------------------------------------ geometry
    static void quad(std::vector<Vtx>& v, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, float m) { vec3 p[6] = { a, b, c, a, c, d }; for (int i = 0; i < 6; i++) { Vtx x = { { p[i].x, p[i].y, p[i].z }, { n.x, n.y, n.z }, { col.x, col.y, col.z }, m }; v.push_back(x); } }
    static void box(std::vector<Vtx>& v, vec3 lo, vec3 hi, vec3 col, float m) {
        vec3 a = lo, b = hi; quad(v, V(a.x, a.y, b.z), V(b.x, a.y, b.z), V(b.x, b.y, b.z), V(a.x, b.y, b.z), V(0, 0, 1), col, m); quad(v, V(b.x, a.y, a.z), V(a.x, a.y, a.z), V(a.x, b.y, a.z), V(b.x, b.y, a.z), V(0, 0, -1), col, m);
        quad(v, V(b.x, a.y, b.z), V(b.x, a.y, a.z), V(b.x, b.y, a.z), V(b.x, b.y, b.z), V(1, 0, 0), col, m); quad(v, V(a.x, a.y, a.z), V(a.x, a.y, b.z), V(a.x, b.y, b.z), V(a.x, b.y, a.z), V(-1, 0, 0), col, m);
        quad(v, V(a.x, b.y, b.z), V(b.x, b.y, b.z), V(b.x, b.y, a.z), V(a.x, b.y, a.z), V(0, 1, 0), col, m); quad(v, V(a.x, a.y, a.z), V(b.x, a.y, a.z), V(b.x, a.y, b.z), V(a.x, a.y, b.z), V(0, -1, 0), col, m);
    }
    void setArena(const Arena& ar) {
        std::vector<Vtx> v; v.reserve(60000);
        // the other one: a long coat, a head, an arm with the revolver out in front (model faces -z)
        range[MS_BODY].first = (u32)v.size(); vec3 coat = V(.42f, .40f, .38f), skin = V(.62f, .56f, .50f), iron = V(.2f, .2f, .22f);
        box(v, V(-.2f, 0, -.09f), V(-.05f, .9f, .09f), coat, M_BODY); box(v, V(.05f, 0, -.09f), V(.2f, .9f, .09f), coat, M_BODY); box(v, V(-.26f, .55f, -.16f), V(.26f, 1.5f, .16f), coat, M_BODY);
        box(v, V(-.2f, 1.42f, -.13f), V(.2f, 1.52f, .13f), coat * .8f, M_BODY); box(v, V(-.11f, 1.52f, -.12f), V(.11f, 1.8f, .12f), skin, M_BODY); box(v, V(-.13f, 1.72f, -.14f), V(.13f, 1.84f, .14f), coat * .6f, M_BODY);
        box(v, V(-.36f, .85f, -.08f), V(-.26f, 1.45f, .08f), coat, M_BODY); box(v, V(.26f, 1.28f, -.56f), V(.36f, 1.4f, .02f), coat, M_BODY); box(v, V(.28f, 1.3f, -.82f), V(.34f, 1.4f, -.52f), iron, M_BODY);
        range[MS_BODY].count = (u32)v.size() - range[MS_BODY].first;
        range[MS_STONE].first = (u32)v.size(); box(v, V(-.06f, -.05f, -.06f), V(.06f, .05f, .06f), V(.5f, .48f, .45f), M_STONE); range[MS_STONE].count = (u32)v.size() - range[MS_STONE].first;
        range[MS_FLASH].first = (u32)v.size(); for (int k = 0; k < 3; k++) { float a = k * PI / 3; vec3 r = V(cosf(a) * .22f, sinf(a) * .22f, 0); quad(v, -r + V(0, 0, .02f), r + V(0, 0, .02f), r + V(0, 0, -.4f), -r + V(0, 0, -.4f), V(0, 0, 1), V(1, .8f, .5f), M_FLASH); }
        quad(v, V(-.14f, -.14f, -.05f), V(.14f, -.14f, -.05f), V(.14f, .14f, -.05f), V(-.14f, .14f, -.05f), V(0, 0, 1), V(1, .9f, .7f), M_FLASH); range[MS_FLASH].count = (u32)v.size() - range[MS_FLASH].first;
        // the room
        range[MS_ARENA].first = (u32)v.size();
        static const vec3 FC[4] = { V(.42f, .41f, .39f), V(.36f, .34f, .31f), V(.16f, .2f, .22f), V(.45f, .47f, .48f) };
        for (int z = 0; z < GN; z++) for (int x = 0; x < GN; x++) {
            int c = z * GN + x; float x0 = x * CELL, x1 = x0 + CELL, z0 = z * CELL, z1 = z0 + CELL;
            if (!ar.wall[c]) { int m = ar.mat[c]; quad(v, V(x0, 0, z1), V(x1, 0, z1), V(x1, 0, z0), V(x0, 0, z0), V(0, 1, 0), FC[m], (float)m); quad(v, V(x0, CEIL, z0), V(x1, CEIL, z0), V(x1, CEIL, z1), V(x0, CEIL, z1), V(0, -1, 0), V(.25f, .25f, .25f), M_CEIL); continue; }
            bool border = x == 0 || z == 0 || x == GN - 1 || z == GN - 1; float wm = border ? M_WALL : ((x * 7 + z * 13) % 5 == 0 ? M_SHELF : M_WALL); vec3 wc = V(.5f, .48f, .45f);
            if (!ar.isWall(x + 1, z)) quad(v, V(x1, 0, z1), V(x1, 0, z0), V(x1, CEIL, z0), V(x1, CEIL, z1), V(1, 0, 0), wc, wm);
            if (!ar.isWall(x - 1, z)) quad(v, V(x0, 0, z0), V(x0, 0, z1), V(x0, CEIL, z1), V(x0, CEIL, z0), V(-1, 0, 0), wc, wm);
            if (!ar.isWall(x, z + 1)) quad(v, V(x0, 0, z1), V(x1, 0, z1), V(x1, CEIL, z1), V(x0, CEIL, z1), V(0, 0, 1), wc, wm);
            if (!ar.isWall(x, z - 1)) quad(v, V(x1, 0, z0), V(x0, 0, z0), V(x0, CEIL, z0), V(x1, CEIL, z0), V(0, 0, -1), wc, wm);
        }
        // landmarks you can see in a flash: the fan's cage, the clock, the dead tube
        for (int a = 0; a < A_COUNT; a++) { vec3 p = ar.amb[a]; vec3 s = a == A_FAN ? V(.45f, .12f, .45f) : a == A_CLOCK ? V(.2f, .2f, .2f) : a == A_BUZZ ? V(.6f, .06f, .1f) : V(.05f, .05f, .05f); box(v, p - s, p + s, a == A_BUZZ ? V(.8f, .8f, .75f) : V(.35f, .33f, .3f), M_STONE); }
        range[MS_ARENA].count = (u32)v.size() - range[MS_ARENA].first;
        VKC(vkDeviceWaitIdle(dev)); freeBuf(verts); upload(verts, v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); LOG("arena mesh: %u triangles", range[MS_ARENA].count / 3);
        memset(grid, 0, sizeof grid); for (int i = 0; i < GN * GN; i++) if (ar.wall[i]) grid[i >> 5] |= 1u << (i & 31); histClear = true;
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
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        freeImg(scene); freeImg(depth); freeImg(hist[0]); freeImg(hist[1]); freeImg(final_); freeBuf(readback);
        VkImageUsageFlags cu = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; scene = makeImg(W, H, SF, cu, VK_IMAGE_ASPECT_COLOR_BIT); for (int i = 0; i < 2; i++) hist[i] = makeImg(W, H, SF, cu | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        final_ = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT); depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        for (int i = 0; i < 2; i++) {
            VkDescriptorImageInfo e2[2] = { {samp, scene.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {samp, hist[1 - i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL} }, f2[2] = { {samp, hist[i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL}, {samp, hist[i].v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL} };
            VkWriteDescriptorSet w[2] = { { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }, { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET } }; w[0].dstSet = dsEcho[i]; w[1].dstSet = dsFinal[i]; w[0].pImageInfo = e2; w[1].pImageInfo = f2; for (int k = 0; k < 2; k++) { w[k].descriptorCount = 2; w[k].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; } vkUpdateDescriptorSets(dev, 2, w, 0, 0);
        }
        histClear = true; dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d, present mode %d", e.width, e.height, W, H, scale, (int)pm); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void fillUbo(const FrameDesc& f) {
        ViewUbo u; memset(&u, 0, sizeof u); float ty = tanf(f.fovy * 0.5f), tx = ty * W / (float)H, zn = 0.05f, zf = 200; vec3 fw = dirFrom(f.yaw, f.pitch), rt = rightOf(f.yaw), up = cross(rt, fw);
        float ix = 1 / tx, iy = -1 / ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float* r = &rt.x; const float* uu = &up.x; const float* ff = &fw.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = uu[c] * iy; u.vp[c * 4 + 2] = ff[c] * A; u.vp[c * 4 + 3] = ff[c]; } u.vp[14] = B;
        u.cam[0] = f.cam.x; u.cam[1] = f.cam.y; u.cam[2] = f.cam.z; u.cam[3] = f.time; u.amb[0] = f.amb.x; u.amb[1] = f.amb.y; u.amb[2] = f.amb.z;
        int nl = (int)tmin(f.lights.size(), (size_t)MAXL), np = (int)tmin(f.pings.size(), (size_t)MAXP);
        for (int i = 0; i < nl; i++) { const LightD& l = f.lights[i]; u.lp[i][0] = l.pos.x; u.lp[i][1] = l.pos.y; u.lp[i][2] = l.pos.z; u.lp[i][3] = l.radius; u.lc[i][0] = l.col.x; u.lc[i][1] = l.col.y; u.lc[i][2] = l.col.z; }
        for (int i = 0; i < np; i++) { const PingD& p = f.pings[i]; u.pg[i][0] = p.o.x; u.pg[i][1] = p.o.y; u.pg[i][2] = p.o.z; u.pg[i][3] = p.r; u.pc[i][0] = p.strength; u.pc[i][1] = p.width; }
        u.info[0] = (float)nl; u.info[1] = (float)np; u.info[2] = (float)GN; u.info[3] = CELL; memcpy(u.grid, grid, sizeof grid); memcpy(ubo[fr].p, &u, sizeof u);
    }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(f); const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, SR = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, SRD = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        int cur = frameNo & 1;
        if (histClear) { VkClearColorValue z = {}; VkImageSubresourceRange rg = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            for (int i = 0; i < 2; i++) { bar(c, hist[i].i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, FS, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); vkCmdClearColorImage(c, hist[i].i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &z, 1, &rg);
                bar(c, hist[i].i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, SR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, FS, SRD); } histClear = false; }
        VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; VkDeviceSize zero = 0;
        // 1. the scene
        bar(c, scene.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS | CO, 0, CO, CW | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = scene.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
        vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        if (verts.b) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pScene); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero);
            float id[8] = { 0, 0, 0, 0, 1, 1, 1, 0 }; vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, id); vkCmdDraw(c, range[MS_ARENA].count, 1, range[MS_ARENA].first, 0);
            for (size_t i = 0; i < f.draws.size(); i++) { const DrawItem& d = f.draws[i]; float pc[8]; memcpy(pc, d.xf, 16); memcpy(pc + 4, d.tint, 16); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc); vkCmdDraw(c, range[d.mesh].count, 1, range[d.mesh].first, 0); } }
        vkCmdEndRendering(c);
        bar(c, scene.i, CA, SR, CO, CW, FS, SRD);
        // 2. the retina: this frame against the fading last one
        bar(c, hist[cur].i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS, 0, CO, CW);
        ca.imageView = hist[cur].v; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ri.pDepthAttachment = 0; vkCmdBeginRendering(c, &ri); vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        float ek[8] = { expf(-f.decay * f.dt), expf(-3.0f * f.dt), tmin(1.0f, f.dt * 5), 0, (float)W, (float)H, f.time, 0 };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pEcho); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsEcho[cur], 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, ek); vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRendering(c);
        bar(c, hist[cur].i, CA, SR, CO, CW, FS, SRD);
        // 3. the screen
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, CO, CW | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        ca.imageView = final_.v; vkCmdBeginRendering(c, &ri); vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        float fk[8] = { f.time, f.red, f.grain, f.exposure, (float)W, (float)H, 0, 0 };
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pFinal); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsFinal[cur], 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, fk); vkCmdDraw(c, 3, 1, 0, 0);
        size_t nb = f.ui.size() * sizeof(UiV); if (nb && nb <= DYN_BYTES) { memcpy(dyn[fr].p, f.ui.data(), nb); float res[4] = { (float)W, (float)H, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &zero); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
        vkCmdEndRendering(c);
        bar(c, final_.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale; VkImageBlit bl[4] = {}; int nbk = 0;
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue; VkImageBlit& b = bl[nbk++]; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[0].x = x ? cw : 0; b.srcOffsets[0].y = y ? ch : 0; b.srcOffsets[1].x = x ? cw + 1 : cw; b.srcOffsets[1].y = y ? ch + 1 : ch; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = x ? cw * scale : 0; b.dstOffsets[0].y = y ? ch * scale : 0; b.dstOffsets[1].x = x ? scExt.width : cw * scale; b.dstOffsets[1].y = y ? scExt.height : ch * scale; b.dstOffsets[1].z = 1; }
        vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nbk, bl, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF; frameNo++;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks): bigger than it needs to be, but no zlib
        int w = W, h = H; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> c(t, t + 4); c.insert(c.end(), d.begin(), d.end()); fwrite(c.data(), 1, c.size(), f); be(crc(c.data(), c.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(scene); freeImg(depth); freeImg(hist[0]); freeImg(hist[1]); freeImg(final_); freeBuf(readback); freeBuf(verts);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(dyn[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pScene, pEcho, pFinal, pUi }; for (int i = 0; i < 4; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroySampler(dev, samp, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0);
        if (dbg) { PFN_vkDestroyDebugUtilsMessengerEXT d = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkDestroyDebugUtilsMessengerEXT"); if (d) d(inst, dbg, 0); } vkDestroyInstance(inst, 0);
    }
};
