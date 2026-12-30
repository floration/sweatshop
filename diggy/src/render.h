// render.h - raw Vulkan 1.3, vulkan-1.dll opened at runtime (nothing linked, no SDK needed).
// Per frame: two shadow maps seen from the sun (close by every frame, further away every fourth), then one 4x multisampled pass
// with the ground, plants, machines, sky, dust and the HUD.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#undef near
#undef far
#undef NEAR
#undef FAR
#define NEAR
#define FAR
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"

enum Mat { M_FLAT, M_ROAD, M_TUBE, M_INK, M_TONE, M_SEA, M_GROUND, M_STRIPE, M_SKY };      // see world.frag
struct Vtx { float x, y, z, u, v; u8 r, g, b, m; i8 nx, ny, nz, pad; };
struct UiV { float x, y, r, g, b, a; };
struct Inst { float p[3], s, q[4], c[4]; };            // where a thing stands, how large, how turned, its tint and how much wind moves it
struct IDraw { u32 first, count, ifirst, icount; }; struct TDraw { u32 first, count; int base; };
struct FrameDesc { std::vector<Inst> inst; std::vector<IDraw> idraw, sdraw[2]; std::vector<TDraw> tdraw, fdraw; vec3 sun, focus; size_t casters = 0;      // sdraw: what throws shadows close by and far away, fdraw: the fine ground, casters: how much of dyn throws shadows
 std::vector<Vtx> smoke; vec3 cam, r, u, f; float tx, ty, time, fogK, clouds; vec3 fog, ink; std::vector<Vtx> dyn; std::vector<UiV> ui; };

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdBindIndexBuffer) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets) X(vkCreateSampler) X(vkDestroySampler)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct Push { float vp[16], cam[4], fog[4], ink[4], res[4]; };
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;
    static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT;
    static const VkDeviceSize DYN = 16 * 1024 * 1024, UIB = 24 * 1024 * 1024, INB = 6 * 1024 * 1024, SMB = 6 * 1024 * 1024;

    HWND hwnd = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; VkExtent2D ext = { 0, 0 }; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool dirty = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0;
    Buf dyn[FIF], uib[FIF], inb[FIF], smb[FIF], land = {}, landIx = {}, models = {}, readback = {}; Img color = {}, resolved = {}, depth = {}; int W = 0, H = 0;
    static const u32 SHN = 2048; struct Light { float sh[2][16], sun[4]; } light = {}; Buf fine = {}, fineIx = {}, lub[FIF]; VkImage shImg = 0; VkDeviceMemory shMem = 0; VkImageView shAll = 0, shOne[2] = {}; VkSampler shSam = 0; VkDescriptorSetLayout dsl = 0; VkDescriptorPool dpool = 0; VkDescriptorSet dset[FIF]; u32 frames = 0; VkPipeline pShW = 0, pShI = 0;
    VkPipelineLayout pl = 0; VkPipeline pWorld = 0, pUi = 0, pInst = 0, pSmoke = 0; std::string shotPath;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i; fatal("No suitable GPU memory type"); return 0; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool card = false) {      // card: on the card itself if it lets us write there
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VkResult got = VK_ERROR_OUT_OF_DEVICE_MEMORY; if (card) for (u32 i = 0; i < mp.memoryTypeCount && got; i++) if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 7) == 7) { VkMemoryAllocateInfo a2 = ai; a2.memoryTypeIndex = i; got = vkAllocateMemory(dev, &a2, 0, &b.m); } if (got) VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits s) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = W; ci.extent.height = H; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = s; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, int kind) { const bool ui = kind == 1, inst = kind == 2 || kind == 5, smoke = kind == 3, sha = kind >= 4;      // 4, 5: only depth, for the shadow maps
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd[2] = { { 0, (u32)(ui ? sizeof(UiV) : sizeof(Vtx)), VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } };
        VkVertexInputAttributeDescription aw[7] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_SNORM,24},{4,1,VK_FORMAT_R32G32B32A32_SFLOAT,0},{5,1,VK_FORMAT_R32G32B32A32_SFLOAT,16},{6,1,VK_FORMAT_R32G32B32A32_SFLOAT,32} }, au[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; vi.vertexBindingDescriptionCount = inst ? 2 : 1; vi.pVertexBindingDescriptions = bd; vi.vertexAttributeDescriptionCount = ui ? 2 : inst ? 7 : 4; vi.pVertexAttributeDescriptions = ui ? au : aw;
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1; if (sha) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 2; rs.depthBiasSlopeFactor = 1.8f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = sha ? VK_SAMPLE_COUNT_1_BIT : MS;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = !ui; ds.depthWriteEnable = !ui && !smoke; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (ui || smoke) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = sha ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkFormat cf = CF; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = sha ? 0 : 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = DF;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = sha ? 1 : 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gipa) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "diggy"; ai.apiVersion = VK_API_VERSION_1_3; const char* ex[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ex; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; std::string name;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; name = p.deviceName; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", name.c_str()); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            dyn[i] = makeBuf(DYN, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uib[i] = makeBuf(UIB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); inb[i] = makeBuf(INB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); smb[i] = makeBuf(SMB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        }
        VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pc; makeShadow(); li.setLayoutCount = 1; li.pSetLayouts = &dsl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl)); pShW = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, 4); pShI = makePipe(spv_inst_vert, sizeof spv_inst_vert, spv_world_frag, sizeof spv_world_frag, 5);
        pWorld = makePipe(spv_world_vert, sizeof spv_world_vert, spv_world_frag, sizeof spv_world_frag, 0); pInst = makePipe(spv_inst_vert, sizeof spv_inst_vert, spv_world_frag, sizeof spv_world_frag, 2); pSmoke = makePipe(spv_world_vert, sizeof spv_world_vert, spv_smoke_frag, sizeof spv_smoke_frag, 3); pUi = makePipe(spv_ui_vert, sizeof spv_ui_vert, spv_ui_frag, sizeof spv_ui_frag, 1); makeSwap();
    }
    void makeShadow() {
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = DF; ci.extent = { SHN, SHN, 1 }; ci.mipLevels = 1; ci.arrayLayers = 2; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; VKC(vkCreateImage(dev, &ci, 0, &shImg));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, shImg, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); VKC(vkAllocateMemory(dev, &ai, 0, &shMem)); VKC(vkBindImageMemory(dev, shImg, shMem, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = shImg; vi.format = DF; vi.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY; vi.subresourceRange = { VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 2 }; VKC(vkCreateImageView(dev, &vi, 0, &shAll)); vi.viewType = VK_IMAGE_VIEW_TYPE_2D; for (u32 i = 0; i < 2; i++) { vi.subresourceRange.baseArrayLayer = i; vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &shOne[i])); }
        VkSamplerCreateInfo si = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; si.magFilter = si.minFilter = VK_FILTER_LINEAR; si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; si.compareEnable = VK_TRUE; si.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &si, 0, &shSam));
        VkDescriptorSetLayoutBinding b[2] = {}; b[0].binding = 0; b[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; b[1].binding = 1; b[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; for (auto& e : b) { e.descriptorCount = 1; e.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; } VkDescriptorSetLayoutCreateInfo lc = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; lc.bindingCount = 2; lc.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &lc, 0, &dsl));
        VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF } }; VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; pi.maxSets = FIF; pi.poolSizeCount = 2; pi.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &pi, 0, &dpool));
        for (int i = 0; i < FIF; i++) { lub[i] = makeBuf(sizeof(Light), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT); VkDescriptorSetAllocateInfo a = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; a.descriptorPool = dpool; a.descriptorSetCount = 1; a.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &a, &dset[i])); VkDescriptorBufferInfo bi = { lub[i].b, 0, sizeof(Light) }; VkDescriptorImageInfo ii = { shSam, shAll, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w[2] = {}; for (u32 k = 0; k < 2; k++) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = dset[i]; w[k].dstBinding = k; w[k].descriptorCount = 1; w[k].descriptorType = b[k].descriptorType; } w[0].pBufferInfo = &bi; w[1].pImageInfo = &ii; vkUpdateDescriptorSets(dev, 2, w, 0, 0); }
    }
    void shadows(VkCommandBuffer c, const FrameDesc& f, const Push& P0, u32 nc) {
        const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const float R[2] = { 24, 130 }; memcpy(light.sun, &f.sun, 12); VkDeviceSize zero = 0;
        for (int k = 0; k < 2; k++) {
            if (k == 1 && frames % 4 && shotPath.empty()) continue; vec3 r = norm(cross(f.sun, UP)), u = cross(r, f.sun), at = f.focus; if (k) at = V(f.cam.x, f.focus.y, f.cam.z) + flat(f.f) * 70; float tex = 2 * R[k] / SHN, a = floorf(dot(at, r) / tex) * tex, b = floorf(dot(at, u) / tex) * tex, e = dot(at, f.sun), D = k ? 260.f : 90.f; float* m = light.sh[k]; const float *rr = &r.x, *uu = &u.x, *ss = &f.sun.x;
            for (int i = 0; i < 3; i++) { m[i * 4] = rr[i] / R[k]; m[i * 4 + 1] = uu[i] / R[k]; m[i * 4 + 2] = -ss[i] / (2 * D); m[i * 4 + 3] = 0; } m[12] = -a / R[k]; m[13] = -b / R[k]; m[14] = .5f + e / (2 * D); m[15] = 1;
            bar(c, shImg, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, k);
            VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shOne[k]; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { SHN, SHN }; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)SHN, (float)SHN, 0, 1 }; VkRect2D sr = { { 0, 0 }, { SHN, SHN } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); Push P = P0; memcpy(P.vp, m, 64); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof P, &P); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShW);
            if (nc) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &zero); vkCmdDraw(c, nc, 1, 0, 0); } if (k) { vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero); vkCmdBindIndexBuffer(c, landIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.tdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
            if (fine.b && !f.fdraw.empty()) { vkCmdBindVertexBuffers(c, 0, 1, &fine.b, &zero); vkCmdBindIndexBuffer(c, fineIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.fdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
            if (!f.sdraw[k].empty() && f.inst.size() * sizeof(Inst) <= INB) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShI); VkBuffer two[2] = { models.b, inb[fr].b }; VkDeviceSize zz[2] = { 0, 0 }; vkCmdBindVertexBuffers(c, 0, 2, two, zz); for (const IDraw& t : f.sdraw[k]) vkCmdDraw(c, t.count, t.icount, t.first, t.ifirst); }
            vkCmdEndRendering(c); bar(c, shImg, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, k);
        }
        frames++; memcpy(lub[fr].p, &light, sizeof light);
    }
    void setFine(const std::vector<u32>& ix, size_t verts) { fine = makeBuf(verts * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memset(fine.p, 0, verts * sizeof(Vtx)); fineIx = makeBuf(ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true); memcpy(fineIx.p, ix.data(), ix.size() * 4); }
    void setWorld(const std::vector<Vtx>& ground, const std::vector<u32>& ix, const std::vector<Vtx>& things) {
        land = makeBuf(ground.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(land.p, ground.data(), ground.size() * sizeof(Vtx)); landIx = makeBuf(ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true); memcpy(landIx.p, ix.data(), ix.size() * 4);
        models = makeBuf(things.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(models.p, things.data(), things.size() * sizeof(Vtx));
    }
    bool makeSwap() {      // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i];
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; ext = e;
        for (VkSemaphore s : semDone) semOld.push_back(s); semDone.clear(); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height; freeImg(color); freeImg(resolved); freeImg(depth); freeBuf(readback); color = makeImg(CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, MS); resolved = makeImg(CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT); depth = makeImg(DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, MS);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT); dirty = false; LOG("swapchain %dx%d", W, H); return true;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, u32 layer = 0) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1; m.subresourceRange.baseArrayLayer = layer;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    void draw(const FrameDesc& f) {
        if (dirty && !makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        Push P; { const float zn = 0.12f, zf = 9000; float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float *rr = &f.r.x, *uu = &f.u.x, *ff = &f.f.x; for (int k = 0; k < 3; k++) { P.vp[k * 4] = rr[k] * ix; P.vp[k * 4 + 1] = uu[k] * iy; P.vp[k * 4 + 2] = ff[k] * A; P.vp[k * 4 + 3] = ff[k]; } P.vp[12] = -dot(f.r, f.cam) * ix; P.vp[13] = -dot(f.u, f.cam) * iy; P.vp[14] = -dot(f.f, f.cam) * A + B; P.vp[15] = -dot(f.f, f.cam); }
        memcpy(P.cam, &f.cam, 12); P.cam[3] = f.time; memcpy(P.fog, &f.fog, 12); P.fog[3] = f.fogK; memcpy(P.ink, &f.ink, 12); P.ink[3] = 0; P.res[0] = (float)W; P.res[1] = (float)H; P.res[2] = f.clouds; P.res[3] = 0;
        u32 nd = (u32)tmin(f.dyn.size(), (size_t)(DYN / sizeof(Vtx)) / 3 * 3), nu = (u32)tmin(f.ui.size(), (size_t)(UIB / sizeof(UiV)) / 3 * 3); if (nd) memcpy(dyn[fr].p, f.dyn.data(), nd * sizeof(Vtx)); if (nu) memcpy(uib[fr].p, f.ui.data(), nu * sizeof(UiV)); bool insts = !f.inst.empty() && f.inst.size() * sizeof(Inst) <= INB; if (insts) memcpy(inb[fr].p, f.inst.data(), f.inst.size() * sizeof(Inst)); else if (!f.inst.empty()) LOG("too many things: %d", (int)f.inst.size()); shadows(c, f, P, tmin(nd, (u32)f.casters));
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, TR = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT); bar(c, resolved.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, TR, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT); bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = resolved.v; ca.resolveImageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; memcpy(ca.clearValue.color.float32, &f.fog, 12); ca.clearValue.color.float32[3] = 1; da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, ext }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof P, &P); VkDeviceSize zero = 0; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dset[fr], 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld);
        if (nd) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &zero); vkCmdDraw(c, nd, 1, 0, 0); } if (land.b) { vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero); vkCmdBindIndexBuffer(c, landIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.tdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
        if (fine.b && !f.fdraw.empty()) { vkCmdBindVertexBuffers(c, 0, 1, &fine.b, &zero); vkCmdBindIndexBuffer(c, fineIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.fdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
        if (insts) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pInst); VkBuffer two[2] = { models.b, inb[fr].b }; VkDeviceSize zz[2] = { 0, 0 }; vkCmdBindVertexBuffers(c, 0, 2, two, zz); for (const IDraw& t : f.idraw) vkCmdDraw(c, t.count, t.icount, t.first, t.ifirst); }
        { u32 ns = (u32)tmin(f.smoke.size(), (size_t)(SMB / sizeof(Vtx)) / 3 * 3); if (ns) { memcpy(smb[fr].p, f.smoke.data(), ns * sizeof(Vtx)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSmoke); vkCmdBindVertexBuffers(c, 0, 1, &smb[fr].b, &zero); vkCmdDraw(c, ns, 1, 0, 0); } }
        if (nu) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindVertexBuffers(c, 0, 1, &uib[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); } vkCmdEndRendering(c);
        bar(c, resolved.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, TR, VK_ACCESS_2_TRANSFER_READ_BIT); bool shot = !shotPath.empty();
        if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, resolved.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, TR, 0, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT); VkImageBlit bl = {}; bl.srcSubresource.aspectMask = bl.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bl.srcSubresource.layerCount = bl.dstSubresource.layerCount = 1; bl.srcOffsets[1].x = bl.dstOffsets[1].x = W; bl.srcOffsets[1].y = bl.dstOffsets[1].y = H; bl.srcOffsets[1].z = bl.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, resolved.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST); bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, TR, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0); VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath.c_str()); shotPath.clear(); }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {      // PNG with stored (uncompressed) blocks
        std::vector<u8> raw; raw.reserve((size_t)(W * 3 + 1) * H); for (int y = 0; y < H; y++) { raw.push_back(0); for (int x = 0; x < W; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.insert(raw.end(), s, s + 3); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        std::vector<u8> z = { 0x78, 1 }; size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); u8 h[5] = { (u8)(at + n == raw.size()), (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) }; z.insert(z.end(), h, h + 5); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8))); FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); u32 c = ~0u; for (int i = 0; i < 4; i++) c = tab[(c ^ (u8)t[i]) & 255] ^ (c >> 8); for (u8 x : d) c = tab[(c ^ x) & 255] ^ (c >> 8); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); be(~c); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { 0, 0, (u8)(W >> 8), (u8)W, 0, 0, (u8)(H >> 8), (u8)H, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); freeImg(color); freeImg(resolved); freeImg(depth); freeBuf(readback); freeBuf(land); freeBuf(landIx); freeBuf(models); freeBuf(fine); freeBuf(fineIx); for (int i = 0; i < FIF; i++) freeBuf(lub[i]); vkDestroyPipeline(dev, pShW, 0); vkDestroyPipeline(dev, pShI, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dsl, 0); vkDestroySampler(dev, shSam, 0); vkDestroyImageView(dev, shAll, 0); for (VkImageView v : shOne) vkDestroyImageView(dev, v, 0); vkDestroyImage(dev, shImg, 0); vkFreeMemory(dev, shMem, 0); vkDestroyPipeline(dev, pInst, 0); vkDestroyPipeline(dev, pSmoke, 0); for (int i = 0; i < FIF; i++) { freeBuf(inb[i]); freeBuf(smb[i]); freeBuf(dyn[i]); freeBuf(uib[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        vkDestroyPipeline(dev, pWorld, 0); vkDestroyPipeline(dev, pUi, 0); vkDestroyPipelineLayout(dev, pl, 0); for (VkSemaphore s : semDone) vkDestroySemaphore(dev, s, 0); for (VkSemaphore s : semOld) vkDestroySemaphore(dev, s, 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
