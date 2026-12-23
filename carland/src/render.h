// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed.
// Per frame: a sun shadow map around the car, the scene into an HDR target (view depth kept in alpha), a bloom chain
// (four half-size steps), then the post pass (tone map, bloom, speed blur, grade) with the HUD on top.
// Everything is drawn camera-relative: chunk meshes keep chunk-local vertices and get their offset from the camera
// as a push constant, so the world can go on for ever without float precision running out.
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

struct GpuBuf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
struct GpuMesh { GpuBuf buf; u32 count; };
struct MeshDraw { const GpuMesh* m; float off[3]; float texo[3]; bool shadow; };

struct FrameDesc {
    float time; vec3 r, u, f; float tx, ty; vec3 camTex;      // camera basis, tan half fov, wrapped world position for texturing
    vec3 fogCol, skyTop; float fogD, night; vec3 sun; float amb; vec3 sunCol; float shadowK; vec3 ground; float clouds;
    vec3 shadowC; float shadowR; float drawDist;
    float fade, vignette, sat, exposure, blur, bloom; vec3 flashCol; float flash; float palette = 1; float vertexLit = 1; float normal = 0;   /* normal: 1 = none of the N64 passes */
    float wet = 0, snow = 0, flood = 0;   // what the weather has left on the ground
    vec3 hlPos[2], hlDir[2]; float hlOn;
    std::vector<Light> lights; std::vector<Vtx> dyn, glow; std::vector<UiV> ui; std::vector<MeshDraw> meshes;
    size_t dynShadowN;   // only the first this many dynamic vertices cast shadows (billboard sprites don't)
    void clear() { lights.clear(); dyn.clear(); glow.clear(); ui.clear(); meshes.clear(); dynShadowN = (size_t)-1; }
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
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SHADOW = 4096, NB = 4;
    typedef GpuBuf Buf;
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; int w, h; };
    struct ViewUbo { float vp[16], shadow[16], cam[4], camR[4], camU[4], camF[4], fogCol[4], skyTop[4], sun[4], sunCol[4], ground[4], misc[4], hlp[2][4], hld[2][4], lp[16][4], lc[16][4]; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr; u64 frameNo;
    Buf ubo[FIF], dyn[FIF], readback;
    // N64 pipeline: the world at W x H (360 lines) -> post -> final_ -> RDP (16-bit dither) -> rdp -> VI scale-up to the
    // window (out), with the UI layer (UW x UH, up to 900 lines) laid over it softened. out is blitted to the swapchain.
    Img colorMs; VkSampleCountFlagBits msaa;   // the scene is drawn with 4 samples a pixel (where the card can) and averaged into color
    Img color, depth, final_, shadow, bloom[NB], rdp, uiL, out; int W, H, scale, targetLines, UW, UH, OW, OH; float uiK;
    VkDescriptorSetLayout dslScene, dslPost, dslOne, dslTwo; VkDescriptorPool dpool; VkDescriptorSet dsScene[FIF], dsPost, dsDown[NB], dsRdp, dsVi;
    VkPipelineLayout plScene, plPost, plUi, plDown, plTwo; VkSampler samp, sampLin, sampShadow;
    VkPipeline pWorld, pCars, pSky, pPost, pUi, pShadow, pGlow, pDown, pRdp, pVi; char shotPath[512];
    struct Dead { Buf b; u64 at; }; std::vector<Dead> graveyard;
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, SF = VK_FORMAT_R16G16B16A16_SFLOAT, DF = VK_FORMAT_D32_SFLOAT;
    static const VkDeviceSize DYN_BYTES = 48 * 1024 * 1024;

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
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
        Img m = {}; m.w = w; m.h = h; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = ci.arrayLayers = 1; ci.samples = samples; ci.usage = use;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // blend: 0 none, 1 premultiplied alpha (rgb only). depthFmt: attach a depth buffer
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, VkFormat cf, bool hasDepth, bool depthTest, bool depthWrite, int blend, int layout, bool bias = false, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[3] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R8G8B8A8_SNORM,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,16} }; memcpy(at, a, sizeof a); na = 3; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        if (bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 2.0f; rs.depthBiasSlopeFactor = 2.5f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = samples;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; ds.depthTestEnable = depthTest; ds.depthWriteEnable = depthWrite; ds.depthCompareOp = cf == VK_FORMAT_UNDEFINED ? VK_COMPARE_OP_LESS_OR_EQUAL : VK_COMPARE_OP_GREATER_OR_EQUAL;   // only the shadow map has 0 nearest
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
        if (blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = ba.alphaBlendOp = VK_BLEND_OP_ADD; if (blend == 2) ba.colorWriteMask = 7; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = cf == VK_FORMAT_UNDEFINED ? 0 : 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        if (cf == VK_FORMAT_UNDEFINED) { ri.colorAttachmentCount = 0; ri.depthAttachmentFormat = DF; } else { ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &cf; ri.depthAttachmentFormat = hasDepth ? DF : VK_FORMAT_UNDEFINED; }
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &ds; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs, int lines) {
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; frameNo = 0; sc = 0; dirty = false;
        memset(&color, 0, sizeof(Img)); colorMs = depth = final_ = shadow = rdp = uiL = out = color; for (int i = 0; i < NB; i++) bloom[i] = color; memset(&readback, 0, sizeof readback); uiK = 1;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "CARLAND"; ai.apiVersion = VK_API_VERSION_1_3;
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
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp); msaa = (props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts & VK_SAMPLE_COUNT_4_BIT) ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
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
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; VKC(vkCreateSampler(dev, &sm, 0, &sampLin));
        VkSamplerCreateInfo ss = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; ss.magFilter = ss.minFilter = VK_FILTER_LINEAR; ss.addressModeU = ss.addressModeV = ss.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER; ss.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        ss.compareEnable = VK_TRUE; ss.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; VKC(vkCreateSampler(dev, &ss, 0, &sampShadow));
        VkDescriptorSetLayoutBinding b[2] = { { 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0 }, { 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 } };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 2; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslScene));
        VkDescriptorSetLayoutBinding pb[1 + NB]; for (int i = 0; i <= NB; i++) { VkDescriptorSetLayoutBinding x = { (u32)i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 }; pb[i] = x; }
        dl.bindingCount = 1 + NB; dl.pBindings = pb; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslPost));
        dl.bindingCount = 1; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslOne));
        dl.bindingCount = 2; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dslTwo));
        VkDescriptorPoolSize ps[2] = { {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF + 1 + NB + NB + 3} }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF + 1 + NB + 2; dp.poolSizeCount = 2; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dslScene; for (int i = 0; i < FIF; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsScene[i]));
        da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost)); da.pSetLayouts = &dslOne; for (int i = 0; i < NB; i++) VKC(vkAllocateDescriptorSets(dev, &da, &dsDown[i]));
        VKC(vkAllocateDescriptorSets(dev, &da, &dsRdp)); da.pSetLayouts = &dslTwo; VKC(vkAllocateDescriptorSets(dev, &da, &dsVi));
        VkPushConstantRange prS = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dslScene; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &prS; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr1 = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64 }, pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 };
        li.pSetLayouts = &dslPost; li.pPushConstantRanges = &pr1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plPost));
        li.pSetLayouts = &dslOne; VKC(vkCreatePipelineLayout(dev, &li, 0, &plDown));
        li.pSetLayouts = &dslTwo; VKC(vkCreatePipelineLayout(dev, &li, 0, &plTwo));
        li.setLayoutCount = 0; li.pPushConstantRanges = &pr2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
#define SPV(n) spv_##n, sizeof spv_##n
        pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, SF, true, true, true, 0, 1, false, msaa); pCars = makePipe(SPV(world_vert), SPV(cars_frag), plScene, SF, true, true, true, 0, 1, false, msaa);
        pGlow = makePipe(SPV(glow_vert), SPV(glow_frag), plScene, SF, true, true, false, 2, 1, false, msaa);
        pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, SF, true, true, false, 0, 0, false, msaa);
        pShadow = makePipe(SPV(shadow_vert), SPV(shadow_frag), plScene, VK_FORMAT_UNDEFINED, true, true, true, 0, 1, true);
        pDown = makePipe(SPV(post_vert), SPV(down_frag), plDown, SF, false, false, false, 0, 0);
        pPost = makePipe(SPV(post_vert), SPV(post_frag), plPost, CF, false, false, false, 0, 0);
        pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, CF, false, false, false, 1, 3);
        pRdp = makePipe(SPV(post_vert), SPV(rdp_frag), plDown, CF, false, false, false, 0, 0);
        pVi = makePipe(SPV(post_vert), SPV(vi_frag), plTwo, CF, false, false, false, 0, 0);
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkDescriptorImageInfo ii = { sampShadow, shadow.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
            VkWriteDescriptorSet wd[2] = { { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }, { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET } };
            wd[0].dstSet = dsScene[i]; wd[0].descriptorCount = 1; wd[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd[0].pBufferInfo = &bi;
            wd[1].dstSet = dsScene[i]; wd[1].dstBinding = 1; wd[1].descriptorCount = 1; wd[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd[1].pImageInfo = &ii;
            vkUpdateDescriptorSets(dev, 2, wd, 0, 0); }
        makeSwap();
    }

    // chunk meshes: host-visible vertex buffers. Freed ones wait until no frame in flight can still be reading them.
    GpuMesh upload(const std::vector<Vtx>& v) {
        GpuMesh m = {}; m.count = (u32)v.size(); if (!m.count) return m; VkDeviceSize n = v.size() * sizeof(Vtx);
        m.buf = makeBuf(n, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(m.buf.p, v.data(), (size_t)n); return m;
    }
    void retire(GpuMesh& m) { if (m.buf.b) { Dead d = { m.buf, frameNo }; graveyard.push_back(d); } memset(&m, 0, sizeof m); }
    void bury() { for (size_t i = 0; i < graveyard.size();) { if (graveyard[i].at + FIF + 1 <= frameNo) { freeBuf(graveyard[i].b); graveyard[i] = graveyard.back(); graveyard.pop_back(); } else i++; } }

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
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]); semDone.clear();
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = targetLines <= 0 ? 1 : tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = (e.width + scale - 1) / scale; H = (e.height + scale - 1) / scale;
        OW = (int)e.width; OH = (int)e.height; UH = tmin(OH, 900); UW = tmax(1, (int)(OW * (float)UH / OH + 0.5f)); uiK = OH / (float)UH;
        freeImg(colorMs); freeImg(color); freeImg(depth); freeImg(final_); freeImg(rdp); freeImg(uiL); freeImg(out); freeBuf(readback); for (int i = 0; i < NB; i++) freeImg(bloom[i]);
        const VkImageUsageFlags AS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        color = makeImg(W, H, SF, AS, VK_IMAGE_ASPECT_COLOR_BIT); final_ = makeImg(W, H, CF, AS, VK_IMAGE_ASPECT_COLOR_BIT); rdp = makeImg(W, H, CF, AS, VK_IMAGE_ASPECT_COLOR_BIT);
        uiL = makeImg(UW, UH, CF, AS, VK_IMAGE_ASPECT_COLOR_BIT); out = makeImg(OW, OH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        if (msaa != VK_SAMPLE_COUNT_1_BIT) colorMs = makeImg(W, H, SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, msaa);
        depth = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, msaa); readback = makeBuf((VkDeviceSize)OW * OH * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        for (int i = 0; i < NB; i++) bloom[i] = makeImg(tmax(1, W >> (i + 1)), tmax(1, H >> (i + 1)), SF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        VkDescriptorImageInfo ii[1 + NB]; ii[0].sampler = samp; ii[0].imageView = color.v; ii[0].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        for (int i = 0; i < NB; i++) { ii[1 + i].sampler = sampLin; ii[1 + i].imageView = bloom[i].v; ii[1 + i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; }
        VkWriteDescriptorSet w[1 + NB + NB]; int nw = 0;
        for (int i = 0; i <= NB; i++) { VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = dsPost; x.dstBinding = i; x.descriptorCount = 1; x.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; x.pImageInfo = &ii[i]; w[nw++] = x; }
        VkDescriptorImageInfo di[NB]; for (int i = 0; i < NB; i++) { di[i].sampler = sampLin; di[i].imageView = i == 0 ? color.v : bloom[i - 1].v; di[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = dsDown[i]; x.dstBinding = 0; x.descriptorCount = 1; x.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; x.pImageInfo = &di[i]; w[nw++] = x; }
        vkUpdateDescriptorSets(dev, nw, w, 0, 0);
        VkDescriptorImageInfo ni[3] = { { sampLin, final_.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { samp, rdp.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { sampLin, uiL.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
        VkWriteDescriptorSet nw3[3]; for (int i = 0; i < 3; i++) { VkWriteDescriptorSet x = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; x.dstSet = i == 0 ? dsRdp : dsVi; x.dstBinding = i == 2 ? 1 : 0; x.descriptorCount = 1; x.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; x.pImageInfo = &ni[i]; nw3[i] = x; }
        vkUpdateDescriptorSets(dev, 3, nw3, 0, 0);
        dirty = false; LOG("swapchain %ux%u, internal %dx%d x%d, ui layer %dx%d", e.width, e.height, W, H, scale, UW, UH); return true;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    float zn = 0.25f, zf = 4000.0f;
    void fillUbo(u8* dst, const FrameDesc& f) {
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = -zn / (zf - zn), B = zn * zf / (zf - zn);   /* depth runs backwards, 1 near to 0 far: floats are finest near 0, so it stays exact right out to the horizon */ const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; } u.vp[14] = B;
        // the sun's orthographic view (camera-relative), centred near the car; snapped to whole texels so shadows don't crawl
        vec3 fwd = -norm(f.sun), rt = norm(cross(fwd, fabsf(fwd.y) > 0.99f ? V(1, 0, 0) : V(0, 1, 0))), u2 = cross(rt, fwd); float R = tmax(f.shadowR, 1.0f), D = R + 300;
        vec3 C = f.shadowC; float texel = 2 * R / SHADOW; float cr = dot(rt, C), cu = dot(u2, C); cr = floorf(cr / texel) * texel; cu = floorf(cu / texel) * texel;
        float row[3][4] = { { rt.x / R, rt.y / R, rt.z / R, -cr / R }, { u2.x / R, u2.y / R, u2.z / R, -cu / R }, { fwd.x / (2 * D), fwd.y / (2 * D), fwd.z / (2 * D), 0.5f - dot(fwd, C) / (2 * D) } };
        for (int rr = 0; rr < 3; rr++) for (int c = 0; c < 4; c++) u.shadow[c * 4 + rr] = row[rr][c]; u.shadow[15] = 1;
        memcpy(u.cam, &f.camTex, 12); u.cam[3] = f.time; memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.u, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12);
        memcpy(u.fogCol, &f.fogCol, 12); u.fogCol[3] = f.fogD; memcpy(u.skyTop, &f.skyTop, 12); u.skyTop[3] = f.night; vec3 sn = norm(f.sun); memcpy(u.sun, &sn, 12); u.sun[3] = f.amb;
        memcpy(u.sunCol, &f.sunCol, 12); u.sunCol[3] = f.shadowK; memcpy(u.ground, &f.ground, 12); u.ground[3] = tmax(f.drawDist, 50.0f); u.misc[0] = f.clouds; u.misc[1] = R; u.misc[2] = (float)W; u.misc[3] = (float)H;
        for (int i = 0; i < 2; i++) { memcpy(u.hlp[i], &f.hlPos[i], 12); u.hlp[i][3] = f.hlOn; memcpy(u.hld[i], &f.hlDir[i], 12); } u.camF[3] = f.wet; u.hld[0][3] = f.snow; u.hld[1][3] = f.flood;
        std::vector<std::pair<float, int>> order; for (size_t i = 0; i < f.lights.size(); i++) { float dd = len(f.lights[i].pos) - f.lights[i].radius; if (dd < 250) order.push_back(std::make_pair(dd, (int)i)); }
        std::sort(order.begin(), order.end()); for (size_t k = 0; k < order.size() && k < 16; k++) { const Light& L = f.lights[order[k].second]; memcpy(u.lp[k], &L.pos, 12); u.lp[k][3] = L.radius; memcpy(u.lc[k], &L.col, 12); }
        memcpy(dst, &u, sizeof u);
    }
    void drawMeshes(VkCommandBuffer c, const FrameDesc& f, bool shadowPass) {
        VkDeviceSize zero = 0;
        for (const MeshDraw& d : f.meshes) { if (!d.m || !d.m->count || (shadowPass && !d.shadow)) continue;
            float pc[8] = { d.off[0], d.off[1], d.off[2], 0, d.texo[0], d.texo[1], d.texo[2], shadowPass ? 0.0f : f.vertexLit }; vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc);
            vkCmdBindVertexBuffers(c, 0, 1, &d.m->buf.b, &zero); vkCmdDraw(c, d.m->count, 1, 0, 0); }
    }
    void pushCam(VkCommandBuffer c, const FrameDesc& f) { float pc[8] = { 0, 0, 0, 0, f.camTex.x, f.camTex.y, f.camTex.z, f.vertexLit }; vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc); }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); frameNo++; bury();
        u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        fillUbo(ubo[fr].p, f);
        // dynamic vertex data: opaque, then glow, then the HUD, each in its own third of the buffer
        const VkDeviceSize third = DYN_BYTES / 3; VkDeviceSize dynAt = 0, glowAt = third, uiAt = third * 2;
        size_t nb = f.dyn.size() * sizeof(Vtx), ng = f.glow.size() * sizeof(Vtx), nu = f.ui.size() * sizeof(UiV);
        bool haveDyn = nb && nb <= third, haveGlow = ng && ng <= third, haveUi = nu && nu <= third;
        { static bool warned; if (nu > third && !warned) { warned = true; LOG("render: the HUD has %u vertices, more than fit; not drawn", (unsigned)f.ui.size()); } }
        if (haveDyn) memcpy(dyn[fr].p + dynAt, f.dyn.data(), nb); if (haveGlow) memcpy(dyn[fr].p + glowAt, f.glow.data(), ng); if (haveUi) memcpy(dyn[fr].p + uiAt, f.ui.data(), nu);
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        // ---- sun shadow map
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shadow.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = SHADOW; ri.renderArea.extent.height = SHADOW; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)SHADOW, (float)SHADOW, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)SHADOW, (u32)SHADOW} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow);
            if (f.shadowK > 0.01f) { drawMeshes(c, f, true); if (haveDyn) { pushCam(c, f); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); u32 ns = (u32)tmin(f.dyn.size(), f.dynShadowN); if (ns) vkCmdDraw(c, ns, 1, 0, 0); } }
            vkCmdEndRendering(c);
        }
        bar(c, shadow.i, DA, RO, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        // ---- the scene
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        const bool ms = msaa != VK_SAMPLE_COUNT_1_BIT; if (ms) bar(c, colorMs.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = color.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 0;
            if (ms) { ca.imageView = colorMs.v; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = color.v; ca.resolveImageLayout = CA; }
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene[fr], 0, 0);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); drawMeshes(c, f, false);
            if (haveDyn) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pCars); pushCam(c, f); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
            if (haveGlow) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGlow); pushCam(c, f); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &glowAt); vkCmdDraw(c, (u32)f.glow.size(), 1, 0, 0); }
            vkCmdEndRendering(c);
        }
        bar(c, color.i, CA, RO, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        // ---- bloom: each step halves the one before
        for (int i = 0; i < NB; i++) {
            Img& d = bloom[i]; bar(c, d.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = d.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = d.w; ri.renderArea.extent.height = d.h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)d.w, (float)d.h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)d.w, (u32)d.h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            int sw = i == 0 ? W : bloom[i - 1].w, sh = i == 0 ? H : bloom[i - 1].h; float pc[16] = { 1.0f / sw, 1.0f / sh, i == 0 ? 1.0f : 0.0f, f.exposure };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pDown); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plDown, 0, 1, &dsDown[i], 0, 0); vkCmdPushConstants(c, plDown, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64, pc); vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
            bar(c, d.i, CA, RO, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
        }
        bar(c, final_.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = final_.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            float pc[16] = { (float)W, (float)H, f.time, f.fade, f.exposure, f.bloom, f.vignette, f.sat, f.flashCol.x, f.flashCol.y, f.flashCol.z, f.flash, f.blur, f.palette, f.normal, 0 };
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0); vkCmdPushConstants(c, plPost, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64, pc); vkCmdDraw(c, 3, 1, 0, 0);
            vkCmdEndRendering(c);
        }
        const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, SR = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        // a full-screen pass (or the UI) into one image
        auto pass = [&](Img& d, bool clear, VkPipeline pp, VkPipelineLayout pl, VkDescriptorSet* ds, const float* pc, bool ui) {
            bar(c, d.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT | FS, 0, CO, CW | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = d.v; ca.imageLayout = CA; ca.loadOp = clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = d.w; ri.renderArea.extent.height = d.h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
            VkViewport vp = { 0, 0, (float)d.w, (float)d.h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)d.w, (u32)d.h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pp);
            if (ui) { if (haveUi) { float res[4] = { (float)d.w, (float)d.h, 0, 0 }; vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &uiAt); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); } }
            else { vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, ds, 0, 0); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64, pc); vkCmdDraw(c, 3, 1, 0, 0); }
            vkCmdEndRendering(c);
        };
        bar(c, final_.i, CA, RO, CO, CW, FS, SR);
        const float plain = f.normal > 0.5f && W == OW && H == OH ? 1.0f : 0.0f;
        { float pc[16] = { (float)W, (float)H, plain }; pass(rdp, false, pRdp, plDown, &dsRdp, pc, false); bar(c, rdp.i, CA, RO, CO, CW, FS, SR); }   // the RDP: 16-bit dither
        pass(uiL, true, pUi, plUi, 0, 0, true); bar(c, uiL.i, CA, RO, CO, CW, FS, SR);                                                       // the paper UI layer
        { float pc[16] = { (float)OW, (float)OH, (float)W, (float)H, plain }; pass(out, false, pVi, plTwo, &dsVi, pc, false); }                        // the VI: scale up, lay the UI over
        bar(c, out.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, CO, CW, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = OW; bc.imageExtent.height = OH; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        { VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
          b.srcOffsets[1].x = OW; b.srcOffsets[1].y = OH; b.srcOffsets[1].z = 1; b.dstOffsets[1].x = (int)scExt.width; b.dstOffsets[1].y = (int)scExt.height; b.dstOffsets[1].z = 1;
          vkCmdBlitImage(c, out.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks); halved if the picture is large
        int K = OW > 1920 ? 2 : 1;   /* full size up to 1080p, so the N64 dither and VI blur show */ int w = OW / K, h = OH / K; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); bool bgr = false; (void)bgr;
        for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((size_t)(y * K) * OW + x * K) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        encodePng(path, w, h, raw);
    }
    // a small copy of the last screenshot (a quarter each way), pasted into a bigger picture at tile (tx, ty) of cols across
    void pasteThumb(std::vector<u8>& sheet, int cols, int tx, int ty) { int w = OW / 4, h = OH / 4, sw = w * cols; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int c = 0; c < 3; c++) { int s = 0; for (int k = 0; k < 16; k++) s += readback.p[((size_t)(y * 4 + k / 4) * OW + x * 4 + k % 4) * 4 + c]; size_t at = (size_t)(ty * h + y) * (sw * 3 + 1) + 1 + (tx * w + x) * 3 + c; if (at < sheet.size()) sheet[at] = (u8)(s / 16); } }
    void encodePng(const char* path, int w, int h, const std::vector<u8>& raw) {   // raw: a 0 before each row, then its RGB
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
        vkDeviceWaitIdle(dev); freeImg(colorMs); freeImg(color); freeImg(depth); freeImg(final_); freeImg(rdp); freeImg(uiL); freeImg(out); freeImg(shadow); for (int i = 0; i < NB; i++) freeImg(bloom[i]); freeBuf(readback);
        vkDestroyPipeline(dev, pRdp, 0); vkDestroyPipeline(dev, pVi, 0); vkDestroyPipelineLayout(dev, plTwo, 0); vkDestroyDescriptorSetLayout(dev, dslTwo, 0);
        for (size_t i = 0; i < graveyard.size(); i++) freeBuf(graveyard[i].b); graveyard.clear();
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(dyn[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        VkPipeline p[] = { pWorld, pCars, pSky, pPost, pUi, pShadow, pGlow, pDown }; for (int i = 0; i < 8; i++) vkDestroyPipeline(dev, p[i], 0);
        vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plPost, 0); vkDestroyPipelineLayout(dev, plUi, 0); vkDestroyPipelineLayout(dev, plDown, 0);
        vkDestroySampler(dev, samp, 0); vkDestroySampler(dev, sampLin, 0); vkDestroySampler(dev, sampShadow, 0); vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dslScene, 0); vkDestroyDescriptorSetLayout(dev, dslPost, 0); vkDestroyDescriptorSetLayout(dev, dslOne, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); for (size_t i = 0; i < semOld.size(); i++) vkDestroySemaphore(dev, semOld[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
