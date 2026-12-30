// render.h - raw Vulkan 1.3, vulkan-1.dll opened at runtime (nothing linked, no SDK needed).
// One pass per frame into a small 240-line target: world (Gouraud, affine "texture" patterns, snapped vertices),
// sky, the same again from the drone into a corner, then the HUD on top. The target is blown up to the window by a whole number with nearest filtering.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

// material byte: low 7 bits pick a pattern in world.frag, bit 7 = unlit (glows, ignores the sun)
enum Mat { M_FLAT, M_GRASS, M_ROWSU, M_ROWSV, M_SAND, M_ROCK, M_SNOW, M_WATER, M_ROAD, M_WINDOWS, M_ROOF, M_TARGET, M_STRIPES, M_LEAVES, M_CLOUD, M_CHECK, M_FALL, M_GLOW, M_LAMP, M_GRANITE, M_UNLIT = 128 };      // FALL: falling water, its color is how thick it is. GLOW: shines at night. LAMP: dark glass by day, lit at night

struct Vtx { float x, y, z, u, v; u8 r, g, b, m; i8 nx, ny, nz, pad; };
struct UiV { float x, y; float r, g, b, a; };

struct FrameDesc {
    float time; vec3 cam, r, u, f; float tx, ty;
    vec3 fogCol; float fogStart, fogEnd; vec3 skyTop, skyHor; vec3 sun; float amb; vec3 sunCol;
    float cloudAlt, cloudCover, night, dark = 0, suit = 0, mist = 0, mistY = 0, mistH = 1; int snap, dither;
    vec3 shO, shR, shD, shL, caC, caS, caF; float shDark = 0, shPic = 0, shMax = 0; bool caOn = false; vec3 him = { 1, 1, 1 }; float himSat = 1;      // the shadow, see common.glsl
    std::vector<Vtx> dyn, spr; std::vector<UiV> ui, txt;   // txt: the words, in window pixels. spr: cards made by drawDiverSprite
    bool pip = false; int px, py, pw, ph; vec3 pcam, pr, pu, pf; float ptx, pty; size_t pipDyn; float fish = 0, tv = 0; std::vector<Vtx> spr2;   // the second camera: its rectangle in pixels, where it is, how much of dyn it sees, its own card. fish: half the angle across for a fisheye, 0 for none, ptx and pty are then how wide its flat picture has to be. tv: how much snow is on it
};
#include "sprites.h"

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdClearAttachments) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], cam[4], camR[4], camU[4], camF[4], fogCol[4], misc[4], skyTop[4], skyHor[4], sun[4], sunCol[4], cloud[4], shO[4], shR[4], shD[4], shL[4], caC[4], caS[4], caF[4], mist[4], him[4]; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf ubo[FIF], ubo2[FIF], dyn[FIF], words[FIF], world, readback, sprites; u32 worldCount;
    Img color, depth, full; int W, H, scale, targetLines;
    VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF], ds2[FIF]; VkPipelineLayout plScene, plUi;
    static const int LW = 348, LH = 222; Img lens, lensZ; VkDescriptorSetLayout dslLens; VkDescriptorSet dsLens; VkPipelineLayout plLens; VkPipeline pLens;      // the helmet camera's flat picture, three times as fine as the window it is bent into
    // a world that is made while the old one is still on the screen: stage() may run on any thread, then the copy to the card is spread over some frames
    struct Load { Buf from, to; u32 count; VkDeviceSize size, done; }; Load next = {}; bool nextOn = false; struct Old { Buf b; int left; }; std::vector<Old> olds;
    VkPipeline pWorld, pSprite, pSky, pUi, pText; char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 12 * 1024 * 1024, TXT_BYTES = 8 * 1024 * 1024;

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

    // layout: 0 none, 1 Vtx, 3 UiV
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, bool depthTest, bool depthWrite, bool blend, int layout, bool flat = false) {      // flat: drawn where there is no depth
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_SNORM,24} }; memcpy(at, a, sizeof a); na = 4; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = depthTest; dss.depthWriteEnable = depthWrite; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkFormat cf = CF; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = flat ? VK_FORMAT_UNDEFINED : DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; sc = 0; dirty = false; memset(&color, 0, sizeof(Img)); depth = full = color; memset(&readback, 0, sizeof readback); memset(&world, 0, sizeof world); memset(&sprites, 0, sizeof sprites); worldCount = 0;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "DIVERS"; ai.apiVersion = VK_API_VERSION_1_3;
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
        VkDescriptorSetLayoutBinding b[2] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 2; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF * 2 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 2 }, { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1 } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF * 2 + 1; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; for (int i = 0; i < FIF; i++) { VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); VKC(vkAllocateDescriptorSets(dev, &da, &ds2[i])); }
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.setLayoutCount = 0; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, true, true, false, 1);
        pSprite = makePipe(SPV(sprite_vert), SPV(sprite_frag), plScene, true, true, false, 1);
        { std::vector<u32> sd = buildSpriteData(); upload(sprites, sd.data(), sd.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); }
        { VkDescriptorSetLayoutBinding lb = { 0, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; VkDescriptorSetLayoutCreateInfo l1 = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; l1.bindingCount = 1; l1.pBindings = &lb; VKC(vkCreateDescriptorSetLayout(dev, &l1, 0, &dslLens));
          VkDescriptorSetAllocateInfo d1 = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; d1.descriptorPool = dpool; d1.descriptorSetCount = 1; d1.pSetLayouts = &dslLens; VKC(vkAllocateDescriptorSets(dev, &d1, &dsLens));
          lens = makeImg(LW, LH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); lensZ = makeImg(LW, LH, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
          VkDescriptorImageInfo ii = { VK_NULL_HANDLE, lens.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w1 = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w1.dstSet = dsLens; w1.descriptorCount = 1; w1.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w1.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &w1, 0, 0);
          VkPushConstantRange p1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48 }; VkPipelineLayoutCreateInfo l2 = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; l2.setLayoutCount = 1; l2.pSetLayouts = &dslLens; l2.pushConstantRangeCount = 1; l2.pPushConstantRanges = &p1; VKC(vkCreatePipelineLayout(dev, &l2, 0, &plLens));
          pLens = makePipe(SPV(sky_vert), SPV(lens_frag), plLens, false, false, true, 0); }
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, true, false, false, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, false, false, true, 3); pText = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, false, false, true, 3, true);
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); ubo2[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); words[i] = makeBuf(TXT_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            for (int k = 0; k < 2; k++) { VkDescriptorBufferInfo bi = { k ? ubo2[i].b : ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            wd.dstSet = k ? ds2[i] : ds[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0);
            VkDescriptorBufferInfo si2 = { sprites.b, 0, VK_WHOLE_SIZE }; wd.dstBinding = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wd.pBufferInfo = &si2; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); } }
        makeSwap();
    }
    void setWorld(const std::vector<Vtx>& v) {
        VKC(vkDeviceWaitIdle(dev)); if (nextOn) { drop(next); nextOn = false; } freeBuf(world); worldCount = (u32)v.size(); if (worldCount) upload(world, v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    }
    void stage(const std::vector<Vtx>& v, Load& l) { l = {}; l.count = (u32)v.size(); l.size = v.size() * sizeof(Vtx); if (!l.size) return; l.from = makeBuf(l.size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(l.from.p, v.data(), (size_t)l.size); l.to = makeBuf(l.size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false); }
    void drop(Load& l) { freeBuf(l.from); freeBuf(l.to); l = {}; }      // only one the card has not seen, or after waiting for it
    void begin(Load& l) { next = l; nextOn = true; l = {}; }
    bool nextReady() const { return nextOn && next.done >= next.size; }
    void takeNext() { olds.push_back({ world, FIF + 1 }); olds.push_back({ next.from, FIF + 1 }); world = next.to; worldCount = next.count; next = {}; nextOn = false; }
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, data, (size_t)n); dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); VkBufferCopy c = { 0, 0, n }; vkCmdCopyBuffer(cb[0], s.b, dst.b, 1, &c); VKC(vkEndCommandBuffer(cb[0]));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); freeBuf(s);
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        // lowest latency first: mailbox (no tearing, no queue), else FIFO with as few images as allowed
        if (!vsync) for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i];
        for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]); semDone.clear();
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        freeImg(color); freeImg(depth); freeImg(full); freeBuf(readback);
        full = makeImg(e.width, e.height, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        color = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); readback = makeBuf((VkDeviceSize)e.width * e.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d", e.width, e.height, W, H, scale); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds_, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds_; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    float zn = 0.6f, zf = 12000.0f;
    struct Eye { vec3 cam, r, u, f; float tx, ty; int w, h; };
    void fillUbo(u8* dst, const FrameDesc& f0, const Eye& f) {
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; }
        u.vp[12] = -dot(f.r, f.cam) * ix; u.vp[13] = -dot(f.u, f.cam) * iy; u.vp[14] = -dot(f.f, f.cam) * A + B; u.vp[15] = -dot(f.f, f.cam);
        memcpy(u.cam, &f.cam, 12); u.cam[3] = f0.time; memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.u, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12);
        memcpy(u.fogCol, &f0.fogCol, 12); u.fogCol[3] = f0.fogStart; u.misc[0] = f0.fogEnd; u.misc[1] = (float)f.w; u.misc[2] = (float)f.h; u.misc[3] = f0.snap ? 1.0f : 0.0f;
        memcpy(u.skyTop, &f0.skyTop, 12); u.skyTop[3] = f0.dither ? 1.0f : 0.0f; memcpy(u.skyHor, &f0.skyHor, 12); u.skyHor[3] = f0.night;
        vec3 sn = norm(f0.sun); memcpy(u.sun, &sn, 12); u.sun[3] = f0.amb; memcpy(u.sunCol, &f0.sunCol, 12); u.cloud[0] = f0.cloudAlt; u.cloud[1] = f0.cloudCover; u.cloud[2] = f0.suit; u.cloud[3] = f0.dark; memcpy(u.him, &f0.him, 12); u.him[3] = f0.himSat; u.mist[0] = f0.mist; u.mist[1] = f0.mistY; u.mist[2] = f0.mistH;
        memcpy(u.shO, &f0.shO, 12); u.shO[3] = f0.shDark; memcpy(u.shR, &f0.shR, 12); u.shR[3] = f0.shPic; memcpy(u.shD, &f0.shD, 12); u.shD[3] = f0.shMax; memcpy(u.shL, &f0.shL, 12); u.shL[3] = f0.caOn ? 1.0f : 0.0f; memcpy(u.caC, &f0.caC, 12); memcpy(u.caS, &f0.caS, 12); memcpy(u.caF, &f0.caF, 12);
        memcpy(dst, &u, sizeof u);
    }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        Eye e0 = { f.cam, f.r, f.u, f.f, f.tx, f.ty, W, H }, e1 = { f.pcam, f.pr, f.pu, f.pf, f.ptx, f.pty, f.fish > 0 ? LW : f.pw, f.fish > 0 ? LH : f.ph }; fillUbo(ubo[fr].p, f, e0);
        bool pip = f.pip && f.pw > 0 && f.ph > 0 && f.px >= 0 && f.py >= 0 && f.px + f.pw <= W && f.py + f.ph <= H; if (pip) fillUbo(ubo2[fr].p, f, e1);
        VkDeviceSize dynAt = 0, uiAt = DYN_BYTES / 2; size_t nb = f.dyn.size() * sizeof(Vtx), nu = f.ui.size() * sizeof(UiV); bool haveDyn = nb && nb <= DYN_BYTES / 2, haveUi = nu && nu <= DYN_BYTES / 2;
        size_t ns = f.spr.size() * sizeof(Vtx); VkDeviceSize sprAt = haveDyn ? nb : 0; bool haveSpr = ns && sprAt + ns <= DYN_BYTES / 2; if (haveSpr) memcpy(dyn[fr].p + sprAt, f.spr.data(), ns);
        size_t ns2 = f.spr2.size() * sizeof(Vtx); VkDeviceSize spr2At = sprAt + (haveSpr ? ns : 0); bool haveSpr2 = pip && ns2 && spr2At + ns2 <= DYN_BYTES / 2; if (haveSpr2) memcpy(dyn[fr].p + spr2At, f.spr2.data(), ns2);
        if (haveDyn) memcpy(dyn[fr].p, f.dyn.data(), nb); if (haveUi) memcpy(dyn[fr].p + uiAt, f.ui.data(), nu);
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        VkDeviceSize zero = 0; for (size_t i = 0; i < olds.size();) if (--olds[i].left <= 0) { freeBuf(olds[i].b); olds.erase(olds.begin() + i); } else i++;
        if (nextOn && next.done < next.size) { VkDeviceSize n = tmin(next.size - next.done, (VkDeviceSize)12 << 20); VkBufferCopy bc = { next.done, next.done, n }; vkCmdCopyBuffer(c, next.from.b, next.to.b, 1, &bc); next.done += n;
            VkMemoryBarrier2 mb = { VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 }; mb.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT; mb.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT; mb.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT; VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; di.memoryBarrierCount = 1; di.pMemoryBarriers = &mb; vkCmdPipelineBarrier2(c, &di); }
        const bool fish = pip && f.fish > 0, glass = pip && (fish || f.tv > 0); const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        if (fish) {   // what the camera on his helmet sees, flat and very wide. It is bent when it goes into its window
            bar(c, lens.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT); bar(c, lensZ.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = lens.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; memcpy(ca.clearValue.color.float32, &f.fogCol, 12); ca.clearValue.color.float32[3] = 1; da.imageView = lensZ.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = LW; ri.renderArea.extent.height = LH; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)LW, (float)LH, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &ri.renderArea);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds2[fr], 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); } if (haveDyn && f.pipDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.pipDyn, 1, 0, 0); }
            if (haveSpr2) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSprite); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &spr2At); vkCmdDraw(c, (u32)f.spr2.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, lens.i, CA, RO, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT); }
        else if (glass) bar(c, lens.i, VK_IMAGE_LAYOUT_UNDEFINED, RO, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            ca.clearValue.color.float32[0] = f.fogCol.x; ca.clearValue.color.float32[1] = f.fogCol.y; ca.clearValue.color.float32[2] = f.fogCol.z; ca.clearValue.color.float32[3] = 1;
            da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[fr], 0, 0);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld);
            if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }
            if (haveDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            if (haveSpr) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSprite); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &sprAt); vkCmdDraw(c, (u32)f.spr.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
            if (pip && !fish) {   // the drone's picture: wipe the depth under it and draw everything once more
                VkRect2D pr = { { f.px, f.py }, { (u32)f.pw, (u32)f.ph } }; VkClearAttachment cl = {}; cl.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; cl.clearValue.depthStencil.depth = 1; VkClearRect cr = { pr, 0, 1 }; vkCmdClearAttachments(c, 1, &cl, 1, &cr);
                VkViewport pv = { (float)f.px, (float)f.py, (float)f.pw, (float)f.ph, 0, 1 }; vkCmdSetViewport(c, 0, 1, &pv); vkCmdSetScissor(c, 0, 1, &pr); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds2[fr], 0, 0);
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }
                if (haveDyn && f.pipDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.pipDyn, 1, 0, 0); }
                if (haveSpr2) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSprite); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &spr2At); vkCmdDraw(c, (u32)f.spr2.size(), 1, 0, 0); }
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0); vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            }
            if (glass) { VkRect2D pr = { { f.px, f.py }, { (u32)f.pw, (u32)f.ph } }; VkViewport pv = { (float)f.px, (float)f.py, (float)f.pw, (float)f.ph, 0, 1 }; vkCmdSetViewport(c, 0, 1, &pv); vkCmdSetScissor(c, 0, 1, &pr); float pc[12] = { pv.x, pv.y, pv.width, pv.height, f.ptx, f.pty, f.fish, fish ? 1.0f : 0.0f, f.tv, f.time, 0, 0 };
                vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLens); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plLens, 0, 1, &dsLens, 0, 0); vkCmdPushConstants(c, plLens, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48, pc); vkCmdDraw(c, 3, 1, 0, 0); vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
            if (haveUi) { float res[4] = { (float)W, (float)H, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &uiAt); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
        }
        bar(c, color.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bar(c, full.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        int cw = scExt.width / scale, ch = scExt.height / scale, rw = scExt.width - cw * scale, rh = scExt.height - ch * scale; VkImageBlit bl[4] = {}; int nbk = 0;
        for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) { if ((x && !rw) || (y && !rh) || (!x && !cw) || (!y && !ch)) continue; VkImageBlit& b = bl[nbk++]; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
            b.srcOffsets[0].x = x ? cw : 0; b.srcOffsets[0].y = y ? ch : 0; b.srcOffsets[1].x = x ? cw + 1 : cw; b.srcOffsets[1].y = y ? ch + 1 : ch; b.srcOffsets[1].z = 1; b.dstOffsets[0].x = x ? cw * scale : 0; b.dstOffsets[0].y = y ? ch * scale : 0; b.dstOffsets[1].x = x ? scExt.width : cw * scale; b.dstOffsets[1].y = y ? scExt.height : ch * scale; b.dstOffsets[1].z = 1; }
        vkCmdBlitImage(c, color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, full.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, nbk, bl, VK_FILTER_NEAREST);
        // the words go on top of the blown up picture
        bar(c, full.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        size_t nt = tmin(f.txt.size(), (size_t)(TXT_BYTES / sizeof(UiV)) / 6 * 6); if (nt) { memcpy(words[fr].p, f.txt.data(), nt * sizeof(UiV));
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = full.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = scExt; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)scExt.width, (float)scExt.height, 0, 1 }; VkRect2D sr = { {0, 0}, scExt }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            float res[4] = { (float)scExt.width, (float)scExt.height, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pText); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &words[fr].b, &zero); vkCmdDraw(c, (u32)nt, 1, 0, 0); vkCmdEndRendering(c); }
        bar(c, full.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = scExt.width; bc.imageExtent.height = scExt.height; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, full.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkImageBlit one = {}; one.srcSubresource.aspectMask = one.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; one.srcSubresource.layerCount = one.dstSubresource.layerCount = 1; one.srcOffsets[1].x = one.dstOffsets[1].x = scExt.width; one.srcOffsets[1].y = one.dstOffsets[1].y = scExt.height; one.srcOffsets[1].z = one.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, full.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &one, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks), what the window shows
        int w = scExt.width, h = scExt.height; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
        for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + (y * w + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> cc(t, t + 4); cc.insert(cc.end(), d.begin(), d.end()); fwrite(cc.data(), 1, cc.size(), f); be(crc(cc.data(), cc.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); if (nextOn) drop(next); for (Old& o : olds) freeBuf(o.b); freeImg(lens); freeImg(lensZ); vkDestroyPipeline(dev, pLens, 0); vkDestroyPipelineLayout(dev, plLens, 0); vkDestroyDescriptorSetLayout(dev, dslLens, 0); freeImg(color); freeImg(depth); freeImg(full); freeBuf(readback); freeBuf(world); freeBuf(sprites);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(ubo2[i]); freeBuf(dyn[i]); freeBuf(words[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pWorld, pSprite, pSky, pUi, pText }; for (int i = 0; i < 5; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dsl, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); for (size_t i = 0; i < semOld.size(); i++) vkDestroySemaphore(dev, semOld[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
