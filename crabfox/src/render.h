// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed.
// The picture is drawn small (360 lines by default) into a float target: lit meshes, then the sky, then the glow pass
// (bullets, lasers, sparks, premultiplied alpha). The post shader grades and dithers it, the HUD goes on at that size,
// and the result is blown up by a whole number with nearest filtering.
// The camera never turns: it always looks straight down -z, so the vanishing point sits in the middle of the screen.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

struct Vtx { float x, y, z; i8 nx, ny, nz, pad; u8 r, g, b, m; };
struct UiV { float x, y; float r, g, b, a; };
struct Light { vec3 pos; float radius; vec3 col; };

struct FrameDesc {
    float time; vec3 cam; float tx, ty;
    float uiW = 1280, uiH = 720;   // the HUD's own canvas (goochie: the UI at 720p, the game at its low base res)
    vec3 fogCol, skyTop; float fogD; float amb; float scroll; float uw = 0; float dark = 0; float vd = 0;   // dark: the pillar level's deeper, darker water. vd: the loading box between levels (black, stars), 0..1
    float flash, hurt, fade;
    float cloudy = 0;   // the map over cloud island: a white, cloudy sky, 0..1
    float cloudTint = 0;   // goochie: 1 turns the sky's long thin clouds light purple
    float storm = 0;   // goochie: 1 turns the cloudy sky into grey rain clouds (Monkey Temple)
    vec3 maskC = { 0, 0, 0 }; float maskR = 0;   // the world map's peephole: clouds in front of this camera-space point are cut away within maskR (0 none)
    std::vector<Light> lights; std::vector<Vtx> dyn, glow; std::vector<UiV> ui;
    float stars = 0, cool = 0, moon = 0, skyKind = 0;   // the open-air sky: stars over it, no sunset warmth anywhere (night, caves), a big moon, which sky it is (SKY_*)
    float dim = 0, bolt = 0;   // dim: how much weaker the main light is (night). bolt: a lightning flash going off, 0..1
    void clear() { lights.clear(); dyn.clear(); glow.clear(); ui.clear(); maskR = 0; cloudTint = 0; storm = 0; dim = bolt = 0; stars = cool = moon = skyKind = 0; }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
// the two matcaps, 256x256 RGB, baked from assets\matcap_*.png by build.bat
static const u8 MATCAP_CRAB[] = {
#include "matcap_crab.inc"
};
static const u8 MATCAP_BULLET[] = {
#include "matcap_red.inc"
};
static const u8 MATCAP_GOLD[] = {
#include "matcap_gold.inc"
};
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], cam[4], camR[4], camU[4], camF[4], fogCol[4], skyTop[4], sun[4], misc[4], lp[16][4], lc[16][4], mask[4], ext[4]; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf ubo[FIF], dyn[FIF], readback;
    // color: the lit scene (float). graded: after bloom/vignette/flash. final_: after the N64 RDP pass (16-bit dither,
    // anti-dither, divot). win: window-sized, the VI pass's horizontal interpolation + gamma, with the HUD on top.
    static const int SKY_W = 320, SKY_H = 160;   // the small sky texture (SKY_N in common.glsl)
    Img color, depth, graded, final_, win, matcap, uiImg, skyImg; int W, H, scale, targetLines, uiW = 1280, uiH = 720;   // uiImg: the 720p HUD layer
    VkDescriptorSetLayout dslScene, dslPost; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost, dsRdp, dsVi, dsUiB; VkPipelineLayout plScene, plPost, plUi; VkSampler samp, sampN;
    VkPipeline pMesh, pSky, pSkyTex, pGlow, pPost, pRdp, pVi, pUi, pUiB; char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 24 * 1024 * 1024;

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

    // blend: 0 none, 1 premultiplied alpha. layout: 0 no vertices, 1 Vtx, 3 UiV
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool depthTest, bool depthWrite, int blend, int layout, bool noDepth = false) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16} }; memcpy(at, a, sizeof a); na = 3; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthTest; ds.depthWriteEnable = depthWrite; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = cf == SF && !noDepth ? DF : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; sc = 0; dirty = false; memset(&color, 0, sizeof(Img)); depth = final_ = graded = win = matcap = uiImg = skyImg = color; memset(&readback, 0, sizeof readback);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "CRABFOX"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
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
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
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
        VkDescriptorSetLayoutBinding b[3] = { { 2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 3; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; dl.bindingCount = 1; dl.pBindings = &pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        VkDescriptorPoolSize ps[2] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF * 2 + 4} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 4; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i])); da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost)); VKC(vkAllocateDescriptorSets(dev, &da, &dsRdp)); VKC(vkAllocateDescriptorSets(dev, &da, &dsVi)); VKC(vkAllocateDescriptorSets(dev, &da, &dsUiB));
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 }, pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.pSetLayouts = &dslPost; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost)); li.setLayoutCount = 0; li.pPushConstantRanges = &pr2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        sm.magFilter = sm.minFilter = VK_FILTER_NEAREST; VKC(vkCreateSampler(dev, &sm, 0, &sampN));   // for the matcaps: the shader does N64 3-point filtering by hand
#define SPV(n) spv_##n, sizeof spv_##n
        DWORD t0 = GetTickCount(); pSkyTex = makePipe(SPV(sky_vert), SPV(skytex_frag), plScene, SF, false, false, 0, 0, true); DWORD t1 = GetTickCount();
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), plScene, SF, true, true, 0, 1); pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, false, 0, 0);
        pGlow = makePipe(SPV(glow_vert), SPV(glow_frag), plScene, SF, true, false, 1, 1);
        pRdp = makePipe(SPV(post_vert), SPV(rdp_frag), plPost, CF, false, false, 0, 0); pVi = makePipe(SPV(post_vert), SPV(vi_frag), plPost, CF, false, false, 0, 0);
        pPost = makePipe(SPV(post_vert), SPV(post_frag), plPost, CF, false, false, 0, 0); pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, 1, 3);
        pUiB = makePipe(SPV(post_vert), SPV(uiblur_frag), plPost, CF, false, false, 1, 0);   // lays the blurred HUD layer over the picture
        LOG("shaders: compiled in %u ms (the skies %u ms; next to nothing when the driver has them cached), %u KB", (u32)(GetTickCount() - t0), (u32)(t1 - t0), (u32)((sizeof spv_mesh_frag + sizeof spv_sky_frag + sizeof spv_skytex_frag) / 1024));
        skyImg = makeImg(SKY_W, SKY_H, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { samp, skyImg.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w2 = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w2.dstSet = dsScene[i]; w2.dstBinding = 2; w2.descriptorCount = 1; w2.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w2.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w2, 0, 0); }
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = dsScene[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
        uploadMatcaps();
        makeSwap();
    }

    // a 2-layer RGBA texture array: layer 0 the crab's matcap, layer 1 the bullets'. A plain grey sphere stands in if one is missing.
    void uploadMatcaps() {
        const int S = 256, NLY = 3; const u8* src[NLY] = { MATCAP_CRAB, MATCAP_BULLET, MATCAP_GOLD }; const size_t sz[NLY] = { sizeof MATCAP_CRAB, sizeof MATCAP_BULLET, sizeof MATCAP_GOLD };
        Buf st = makeBuf((VkDeviceSize)S * S * 4 * NLY, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        for (int l = 0; l < NLY; l++) { u8* d = st.p + (size_t)S * S * 4 * l; bool ok = sz[l] >= (size_t)S * S * 3; if (!ok) LOG("matcap %d missing, using grey", l);
            for (int i = 0; i < S * S; i++) { if (ok) { d[i * 4] = src[l][i * 3]; d[i * 4 + 1] = src[l][i * 3 + 1]; d[i * 4 + 2] = src[l][i * 3 + 2]; }
                else { float x = (i % S) / (S * .5f) - 1, y = (i / S) / (S * .5f) - 1, z = sqrtf(tmax(0.0f, 1 - x * x - y * y)); u8 g = (u8)(clampf(.25f + .7f * (z * .7f - x * .3f - y * .4f), 0, 1) * 255); d[i * 4] = d[i * 4 + 1] = d[i * 4 + 2] = g; }
                d[i * 4 + 3] = 255; } }
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = CF; ci.extent.width = ci.extent.height = S; ci.extent.depth = 1; ci.mipLevels = 1; ci.arrayLayers = NLY; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VKC(vkCreateImage(dev, &ci, 0, &matcap.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, matcap.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &matcap.m)); VKC(vkBindImageMemory(dev, matcap.i, matcap.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = matcap.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY; vi.format = CF; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = 1; vi.subresourceRange.layerCount = NLY; VKC(vkCreateImageView(dev, &vi, 0, &matcap.v));
        VkCommandBuffer c = cb[0]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT; m.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; m.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; m.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = matcap.i; m.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; m.subresourceRange.levelCount = 1; m.subresourceRange.layerCount = NLY;
        VkDependencyInfo dep = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; dep.imageMemoryBarrierCount = 1; dep.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &dep);
        VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = NLY; bc.imageExtent.width = bc.imageExtent.height = S; bc.imageExtent.depth = 1; vkCmdCopyBufferToImage(c, st.b, matcap.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
        m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; m.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT; m.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT; m.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; m.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; vkCmdPipelineBarrier2(c, &dep);
        VKC(vkEndCommandBuffer(c)); VKC(vkResetFences(dev, 1, &fence[0]));
        VkCommandBufferSubmitInfo csi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; csi.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &csi; VKC(vkQueueSubmit2(q, 1, &si, fence[0]));
        VKC(vkWaitForFences(dev, 1, &fence[0], VK_TRUE, ~0ull)); VKC(vkResetCommandPool(dev, pool[0], 0)); freeBuf(st);
        for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { sampN, matcap.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = dsScene[i]; w.dstBinding = 1; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        // goochie ("aiming seems a bit delayed"): FIFO queued up to 3 finished frames (~50 ms behind the mouse). Vsync now prefers
        // MAILBOX (no tearing, always shows the newest frame); vsync off prefers IMMEDIATE. Plain FIFO keeps the queue as short as allowed.
        if (vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; }
        else { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; }
        curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = pm == VK_PRESENT_MODE_FIFO_KHR ? tmax(2u, c.minImageCount) : tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        freeImg(color); freeImg(depth); freeImg(graded); freeImg(final_); freeImg(win); freeImg(uiImg); freeBuf(readback);
        uiH = 720; uiW = tmax(1, (int)(720.0f * e.width / e.height + .5f));
        const VkImageUsageFlags CS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        color = makeImg(W, H, SF, CS, VK_IMAGE_ASPECT_COLOR_BIT); graded = makeImg(W, H, CF, CS, VK_IMAGE_ASPECT_COLOR_BIT); final_ = makeImg(W, H, CF, CS, VK_IMAGE_ASPECT_COLOR_BIT);
        win = makeImg(e.width, e.height, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)e.width * e.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        uiImg = makeImg(uiW, uiH, CF, CS, VK_IMAGE_ASPECT_COLOR_BIT);
        VkDescriptorSet sets[4] = { dsPost, dsRdp, dsVi, dsUiB }; VkImageView views[4] = { color.v, graded.v, final_.v, uiImg.v };
        for (int i = 0; i < 4; i++) { VkDescriptorImageInfo ii = { samp, views[i], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = sets[i]; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d", e.width, e.height, W, H, scale); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    float zn = 0.1f, zf = 900.0f;
    void fillUbo(u8* dst, const FrameDesc& f) {
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn);
        const float r[3] = { 1, 0, 0 }, up[3] = { 0, 1, 0 }, fw[3] = { 0, 0, -1 };   // the camera never turns
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[14] = B;
        memcpy(u.cam, &f.cam, 12); u.cam[3] = f.time; u.camR[0] = 1; u.camR[3] = f.tx; u.camU[1] = 1; u.camU[3] = f.ty; u.camF[2] = -1; u.camF[3] = f.storm;
        memcpy(u.fogCol, &f.fogCol, 12); u.fogCol[3] = f.fogD; memcpy(u.skyTop, &f.skyTop, 12); u.skyTop[3] = f.cloudTint; u.sun[3] = f.amb; u.sun[0] = f.cloudy; u.sun[1] = f.dim; u.sun[2] = f.bolt; u.misc[0] = f.scroll; u.misc[1] = f.uw; u.misc[2] = f.vd; u.misc[3] = f.dark; memcpy(u.mask, &f.maskC, 12); u.mask[3] = f.maskR; u.ext[0] = f.stars; u.ext[1] = f.cool; u.ext[2] = f.moon; u.ext[3] = f.skyKind;
        std::vector<std::pair<float, int>> order; for (size_t i = 0; i < f.lights.size(); i++) { float dd = len(f.lights[i].pos - f.cam) - f.lights[i].radius; order.push_back(std::make_pair(dd, (int)i)); }
        std::sort(order.begin(), order.end()); for (size_t k = 0; k < order.size() && k < 16; k++) { const Light& L = f.lights[order[k].second]; vec3 rel = L.pos - f.cam; memcpy(u.lp[k], &rel, 12); u.lp[k][3] = L.radius; memcpy(u.lc[k], &L.col, 12); }
        memcpy(dst, &u, sizeof u);
    }

    // wait for the GPU before reading input, so the mouse is sampled as late as possible (less aim lag)
    void waitFrame() { if (dev && fence[fr]) VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); }
    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(ubo[fr].p, f); VkDeviceSize dynAt = 0;
        auto put = [&](const void* data, size_t nb, VkDeviceSize& at) -> bool { if (!nb || dynAt + nb > DYN_BYTES) return false; memcpy(dyn[fr].p + dynAt, data, nb); at = dynAt; dynAt += (nb + 255) & ~(VkDeviceSize)255; return true; };
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        {   // the level's sky into its small texture, which the sky pass and the sea's reflection read
            const VkPipelineStageFlags2 co = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, fs = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            bar(c, skyImg.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, fs, 0, co, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = skyImg.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = SKY_W; ri.renderArea.extent.height = SKY_H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            if (f.skyKind > .5f) { VkViewport vp = { 0, 0, (float)SKY_W, (float)SKY_H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)SKY_W, (u32)SKY_H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSkyTex); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); vkCmdDraw(c, 3, 1, 0, 0); }
            vkCmdEndRendering(c); bar(c, skyImg.i, CA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, co, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, fs, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        }
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); VkDeviceSize at = 0;
            if (put(f.dyn.data(), f.dyn.size() * sizeof(Vtx), at)) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &at); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
            if (put(f.glow.data(), f.glow.size() * sizeof(Vtx), at)) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGlow); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &at); vkCmdDraw(c, (u32)f.glow.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
        }
        const VkImageLayout SRO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CRW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        float pc[8] = { (float)W, (float)H, f.time, f.flash, f.hurt, f.fade, f.uw, 0 };
        auto fullPass = [&](const Img& dst, int w, int h, VkPipeline p, VkDescriptorSet ds, bool withUi) {   // one full-screen triangle into dst
            bar(c, dst.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS | VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, CO, CRW);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = dst.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)w, (u32)h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &ds, 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc); vkCmdDraw(c, 3, 1, 0, 0);
            if (withUi) {   // the 720p HUD layer (goochie: "draw only the ui at 720p"), laid over the finished N64 picture
                            // through a soft blur so it sits with the game rather than looking pin sharp
                float up[8] = { (float)w, (float)h, (float)uiW, (float)uiH, 0, 0, 0, 0 };
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUiB); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsUiB, 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, up); vkCmdDraw(c, 3, 1, 0, 0);
            }
            vkCmdEndRendering(c);
        };
        {   // the HUD into its own 720p layer, cleared to see-through (premultiplied alpha)
            bar(c, uiImg.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS, 0, CO, CRW);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = uiW; ri.renderArea.extent.height = uiH; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)uiW, (float)uiH, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)uiW, (u32)uiH} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            VkDeviceSize at = 0; if (put(f.ui.data(), f.ui.size() * sizeof(UiV), at)) { float res[4] = { f.uiW, f.uiH, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &at); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
            vkCmdEndRendering(c); bar(c, uiImg.i, CA, SRO, CO, CW, FS, SR);
        }
        bar(c, color.i, CA, SRO, CO, CW, FS, SR);
        fullPass(graded, W, H, pPost, dsPost, false); bar(c, graded.i, CA, SRO, CO, CW, FS, SR);   // bloom, vignette, flash
        fullPass(final_, W, H, pRdp, dsRdp, false); bar(c, final_.i, CA, SRO, CO, CW, FS, SR);    // N64 RDP: 16-bit dither, anti-dither, divot
        pc[0] = (float)(W * scale); pc[1] = (float)(H * scale);
        fullPass(win, scExt.width, scExt.height, pVi, dsVi, true);                                   // N64 VI: horizontal 5-bit interpolation, gamma; then the 720p HUD
        bar(c, win.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0 || grab; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = scExt.width; bc.imageExtent.height = scExt.height; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, win.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        { VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
          b.srcOffsets[1].x = b.dstOffsets[1].x = (int)scExt.width; b.srcOffsets[1].y = b.dstOffsets[1].y = (int)scExt.height; b.srcOffsets[1].z = b.dstOffsets[1].z = 1;
          vkCmdBlitImage(c, win.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); if (grab) grabFrame(); else writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    // goochie's test videos: the frame at half size as 15-bit colour (2x2 averaged) into *grab
    std::vector<unsigned short>* grab = nullptr; int grabW = 0, grabH = 0, grabDiv = 3;
    void grabFrame() {
        const int D = grabDiv, N = D * D; int w = (int)scExt.width, h = (int)scExt.height; grabW = w / D; grabH = h / D; grab->resize((size_t)grabW * grabH);
        for (int y = 0; y < grabH; y++) for (int x = 0; x < grabW; x++) { int c[3] = { 0, 0, 0 };
            for (int dy = 0; dy < D; dy++) for (int dx = 0; dx < D; dx++) { const u8* s = readback.p + ((size_t)(y * D + dy) * w + x * D + dx) * 4; c[0] += s[0]; c[1] += s[1]; c[2] += s[2]; }
            (*grab)[(size_t)y * grabW + x] = (unsigned short)(((c[0] + N / 2) / N >> 3) | (((c[1] + N / 2) / N >> 3) << 5) | (((c[2] + N / 2) / N >> 3) << 10)); }
    }
    std::vector<u8> sheetRaw; int sheet = 0;
    std::vector<u8> stacked; bool stackHold = false;   // stackHold: hold this shot and stack the next one under it
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks) of the internal picture
        int w = (int)scExt.width, h = (int)scExt.height; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((size_t)y * w + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        if (sheet) {   // a comparison sheet: the top 60% of each picture at half size, one under the other; 1 adds, 2 adds the last and writes
            int w2 = w / 2, h2 = h * 3 / 10; for (int y = 0; y < h2; y++) { sheetRaw.push_back(0); for (int x = 0; x < w2; x++) for (int k = 0; k < 3; k++) {
                const u8* s = readback.p + ((size_t)(y * 2) * w + x * 2) * 4 + k; sheetRaw.push_back((u8)((s[0] + s[4] + s[(size_t)w * 4] + s[(size_t)w * 4 + 4]) / 4)); } }
            bool last = sheet == 2; sheet = 0; if (!last) return; raw.swap(sheetRaw); sheetRaw.clear(); w = w2; h = (int)(raw.size() / (w * 3 + 1)); }
        if (stackHold) { stacked = raw; stackHold = false; return; }   // kept back: the next picture goes under this one, in one file
        if (stacked.size() == raw.size()) { raw.insert(raw.begin(), stacked.begin(), stacked.end()); h *= 2; }
        stacked.clear();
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
        vkDeviceWaitIdle(dev); freeImg(color); freeImg(depth); freeImg(graded); freeImg(final_); freeImg(win); freeImg(matcap); freeImg(uiImg); freeImg(skyImg); vkDestroyPipeline(dev, pSkyTex, 0); freeBuf(readback);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(dyn[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pMesh, pSky, pGlow, pPost, pRdp, pVi, pUi, pUiB }; for (int i = 0; i < 8; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroySampler(dev, samp, 0); vkDestroySampler(dev, sampN, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
