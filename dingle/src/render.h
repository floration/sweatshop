// render.h - raw Vulkan: one raymarched scene pass (low res) + one post/UI pass to the swapchain
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"

static const uint32_t spv_fs_vert[] =
#include "spv/fs.vert.inc"
;
static const uint32_t spv_scene_frag[] =
#include "spv/scene.frag.inc"
;
static const uint32_t spv_post_frag[] =
#include "spv/post.frag.inc"
;

static void fatal(const char* m) { MessageBoxA(0, m, "The Dingle", MB_OK | MB_ICONERROR); ExitProcess(1); }

#define VKFN_GLOBAL X(vkCreateInstance) X(vkEnumerateInstanceExtensionProperties)
#define VKFN_INST \
 X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) \
 X(vkGetPhysicalDeviceMemoryProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkDestroySurfaceKHR) X(vkCreateWin32SurfaceKHR) \
 X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) \
 X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkEnumerateDeviceExtensionProperties)
#define VKFN_DEV \
 X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) \
 X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkQueueWaitIdle) X(vkDeviceWaitIdle) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) X(vkDestroyImage) \
 X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkFreeMemory) X(vkBindImageMemory) X(vkCreateBuffer) X(vkDestroyBuffer) \
 X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateRenderPass) X(vkDestroyRenderPass) X(vkCreateFramebuffer) \
 X(vkDestroyFramebuffer) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkResetCommandBuffer) \
 X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdDraw) X(vkCmdSetViewport) \
 X(vkCmdSetScissor) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) X(vkCmdCopyImageToBuffer) X(vkCreateFence) X(vkWaitForFences) \
 X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore)

#define X(n) static PFN_##n n;
VKFN_GLOBAL VKFN_INST VKFN_DEV
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;

#define VKC(x) do { VkResult r_ = (x); if (r_ != VK_SUCCESS) { char b_[256]; sprintf(b_, "Vulkan error %d at\n%s", (int)r_, #x); fatal(b_); } } while (0)

// Mirrors the uniform block in scene.frag / post.frag (std140, vec4 only).
static const int MAXPROP = 96;
struct Uniforms {
    float cam[4];      // xyz, time
    float right[4];    // xyz, tan(half fov y)*aspect
    float up[4];       // xyz, tan(half fov y)
    float fwd[4];      // xyz, unused
    float res[4];      // scene w,h, screen w,h
    float world[4];    // K, depth, fog density, sky brightness
    float sun[4];      // dir xyz, flat light (0 = clear morning, 1 = flat noon)
    float fx[4];       // scope 0..1, fade 0..1, white-out, grain
    float fx2[4];      // ui alpha, shake, frame, rim fog radius
    float tint[4];     // grade rgb, overcast
    float counts[4];   // prop count, hollis index, -,-
    float prop[MAXPROP][4];  // xyz, type
    float prop2[MAXPROP][4]; // size params / rotation
};

struct Renderer {
    HMODULE dll = 0;
    VkInstance inst = 0; VkSurfaceKHR surf = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; uint32_t qf = 0;
    VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; VkFormat scFmt; VkExtent2D ext = { 0, 0 };
    std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkFramebuffer> scFb; std::vector<VkSemaphore> renderDone;
    VkRenderPass rpScene = 0, rpPost = 0;
    VkImage sceneImg = 0; VkDeviceMemory sceneMem = 0; VkImageView sceneView = 0; VkFramebuffer sceneFb = 0; uint32_t sw = 0, sh = 0;
    VkImage uiImg = 0; VkDeviceMemory uiMem = 0; VkImageView uiView = 0; VkBuffer uiBuf = 0; VkDeviceMemory uiBufMem = 0; void* uiMap = 0;
    VkBuffer ub = 0; VkDeviceMemory ubMem = 0; Uniforms* ubMap = 0;
    VkBuffer shotBuf = 0; VkDeviceMemory shotMem = 0; void* shotMap = 0; size_t shotSize = 0;
    VkSampler samp = 0;
    VkDescriptorSetLayout dslScene = 0, dslPost = 0; VkDescriptorPool dpool = 0; VkDescriptorSet dsScene = 0, dsPost = 0;
    VkPipelineLayout plScene = 0, plPost = 0; VkPipeline pipeScene = 0, pipePost = 0;
    VkCommandPool cpool = 0; VkCommandBuffer cmd = 0; VkFence fence = 0; VkSemaphore acquired = 0;
    bool uiDirty = true, uiFirst = true;
    float renderScale = 0.5f;
    static const int UIW = 1600, UIH = 900;

    uint32_t memType(uint32_t bits, VkMemoryPropertyFlags f) {
        for (uint32_t i = 0; i < mp.memoryTypeCount; i++) if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    void makeBuffer(VkDeviceSize size, VkBufferUsageFlags use, VkBuffer& b, VkDeviceMemory& m, void** map) {
        VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = size; bi.usage = use;
        VKC(vkCreateBuffer(dev, &bi, 0, &b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m)); VKC(vkBindBufferMemory(dev, b, m, 0));
        VKC(vkMapMemory(dev, m, 0, size, 0, map));
    }
    void makeImage(uint32_t w, uint32_t h, VkFormat f, VkImageUsageFlags use, VkImage& img, VkDeviceMemory& m, VkImageView& v) {
        VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = f;
        ii.extent = { w, h, 1 }; ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = use;
        VKC(vkCreateImage(dev, &ii, 0, &img));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, img, &r);
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m)); VKC(vkBindImageMemory(dev, img, m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = img; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f;
        vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        VKC(vkCreateImageView(dev, &vi, 0, &v));
    }
    VkRenderPass makePass(VkFormat f, VkImageLayout finalLayout) {
        VkAttachmentDescription a = {}; a.format = f; a.samples = VK_SAMPLE_COUNT_1_BIT; a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; a.finalLayout = finalLayout;
        VkAttachmentReference ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkSubpassDescription s = {}; s.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; s.colorAttachmentCount = 1; s.pColorAttachments = &ref;
        VkSubpassDependency d[2] = {};
        d[0].srcSubpass = VK_SUBPASS_EXTERNAL; d[0].dstSubpass = 0;
        d[0].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        d[0].dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; d[0].srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT; d[0].dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        d[1].srcSubpass = 0; d[1].dstSubpass = VK_SUBPASS_EXTERNAL;
        d[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; d[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        d[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; d[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_READ_BIT;
        VkRenderPassCreateInfo ri = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; ri.attachmentCount = 1; ri.pAttachments = &a; ri.subpassCount = 1; ri.pSubpasses = &s; ri.dependencyCount = 2; ri.pDependencies = d;
        VkRenderPass rp; VKC(vkCreateRenderPass(dev, &ri, 0, &rp)); return rp;
    }
    VkShaderModule shader(const uint32_t* code, size_t bytes) {
        VkShaderModuleCreateInfo si = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; si.codeSize = bytes; si.pCode = code;
        VkShaderModule m; VKC(vkCreateShaderModule(dev, &si, 0, &m)); return m;
    }
    VkPipeline makePipe(VkPipelineLayout pl, VkRenderPass rp, const uint32_t* frag, size_t fragBytes) {
        VkShaderModule vs = shader(spv_fs_vert, sizeof spv_fs_vert), fs = shader(frag, fragBytes);
        VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
        st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main";
        st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[1].pName = "main";
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = 1; vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 0xf;
        VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = 1; cb.pAttachments = &ba;
        VkDynamicState dyn[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; ds.dynamicStateCount = 2; ds.pDynamicStates = dyn;
        VkGraphicsPipelineCreateInfo gi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gi.stageCount = 2; gi.pStages = st; gi.pVertexInputState = &vi; gi.pInputAssemblyState = &ia;
        gi.pViewportState = &vp; gi.pRasterizationState = &rs; gi.pMultisampleState = &ms; gi.pColorBlendState = &cb; gi.pDynamicState = &ds; gi.layout = pl; gi.renderPass = rp;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, 0, 1, &gi, 0, &p));
        vkDestroyShaderModule(dev, vs, 0); vkDestroyShaderModule(dev, fs, 0);
        return p;
    }

    void init(HINSTANCE hi, HWND hwnd) {
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll has no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n); if (!n) fatal("Missing " #n);
        VKFN_GLOBAL
#undef X
        const char* iext[2] = { "VK_KHR_surface", "VK_KHR_win32_surface" };
        VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; app.pApplicationName = "dingle"; app.apiVersion = VK_API_VERSION_1_0;
        VkInstanceCreateInfo ic = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ic.pApplicationInfo = &app; ic.enabledExtensionCount = 2; ic.ppEnabledExtensionNames = iext;
        VKC(vkCreateInstance(&ic, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing " #n);
        VKFN_INST
#undef X
        VkWin32SurfaceCreateInfoKHR wsi = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; wsi.hinstance = hi; wsi.hwnd = hwnd;
        VKC(vkCreateWin32SurfaceKHR(inst, &wsi, 0, &surf));
        uint32_t n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); if (!n) fatal("No Vulkan GPU found.");
        std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(inst, &n, pds.data());
        int best = -1;
        for (uint32_t i = 0; i < n; i++) {
            uint32_t qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &qn, 0);
            std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &qn, qp.data());
            for (uint32_t j = 0; j < qn; j++) {
                VkBool32 pres = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &pres);
                if ((qp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) && pres) {
                    VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(pds[i], &pr);
                    int score = pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
                    if (score > best) { best = score; pd = pds[i]; qf = j; }
                    break;
                }
            }
        }
        if (!pd) fatal("No GPU can present to this window.");
        vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float prio = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &prio;
        const char* dext[1] = { "VK_KHR_swapchain" };
        VkDeviceCreateInfo dc = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dc.queueCreateInfoCount = 1; dc.pQueueCreateInfos = &qi; dc.enabledExtensionCount = 1; dc.ppEnabledExtensionNames = dext;
        VKC(vkCreateDevice(pd, &dc, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing " #n);
        VKFN_DEV
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);

        // surface format
        uint32_t fn = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &fn, 0);
        std::vector<VkSurfaceFormatKHR> fmts(fn); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &fn, fmts.data());
        scFmt = fmts[0].format;
        for (auto& f : fmts) if (f.format == VK_FORMAT_B8G8R8A8_UNORM || f.format == VK_FORMAT_R8G8B8A8_UNORM) { scFmt = f.format; break; }
        if (scFmt == VK_FORMAT_UNDEFINED) scFmt = VK_FORMAT_B8G8R8A8_UNORM;

        rpScene = makePass(VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        rpPost = makePass(scFmt, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);

        VkSamplerCreateInfo sci = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sci.magFilter = VK_FILTER_LINEAR; sci.minFilter = VK_FILTER_LINEAR;
        sci.addressModeU = sci.addressModeV = sci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; sci.maxLod = 0;
        VKC(vkCreateSampler(dev, &sci, 0, &samp));

        makeBuffer(sizeof(Uniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, ub, ubMem, (void**)&ubMap);
        memset(ubMap, 0, sizeof(Uniforms));
        makeImage(UIW, UIH, VK_FORMAT_B8G8R8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, uiImg, uiMem, uiView);
        makeBuffer((VkDeviceSize)UIW * UIH * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, uiBuf, uiBufMem, &uiMap);
        memset(uiMap, 0, (size_t)UIW * UIH * 4);

        // descriptor layouts
        VkDescriptorSetLayoutBinding b[3] = {};
        b[0].binding = 0; b[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; b[0].descriptorCount = 1; b[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        b[1].binding = 1; b[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[1].descriptorCount = 1; b[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        b[2].binding = 2; b[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[2].descriptorCount = 1; b[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; li.bindingCount = 1; li.pBindings = b;
        VKC(vkCreateDescriptorSetLayout(dev, &li, 0, &dslScene));
        li.bindingCount = 3; VKC(vkCreateDescriptorSetLayout(dev, &li, 0, &dslPost));
        VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 2 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2 } };
        VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; pi.maxSets = 2; pi.poolSizeCount = 2; pi.pPoolSizes = ps;
        VKC(vkCreateDescriptorPool(dev, &pi, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1;
        da.pSetLayouts = &dslScene; VKC(vkAllocateDescriptorSets(dev, &da, &dsScene));
        da.pSetLayouts = &dslPost; VKC(vkAllocateDescriptorSets(dev, &da, &dsPost));
        VkDescriptorBufferInfo dbi = { ub, 0, sizeof(Uniforms) };
        VkWriteDescriptorSet w[2] = { { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }, { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET } };
        w[0].dstSet = dsScene; w[0].dstBinding = 0; w[0].descriptorCount = 1; w[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[0].pBufferInfo = &dbi;
        w[1] = w[0]; w[1].dstSet = dsPost;
        vkUpdateDescriptorSets(dev, 2, w, 0, 0);

        VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1;
        pli.pSetLayouts = &dslScene; VKC(vkCreatePipelineLayout(dev, &pli, 0, &plScene));
        pli.pSetLayouts = &dslPost; VKC(vkCreatePipelineLayout(dev, &pli, 0, &plPost));
        pipeScene = makePipe(plScene, rpScene, spv_scene_frag, sizeof spv_scene_frag);
        pipePost = makePipe(plPost, rpPost, spv_post_frag, sizeof spv_post_frag);

        VkCommandPoolCreateInfo cpi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = qf;
        VKC(vkCreateCommandPool(dev, &cpi, 0, &cpool));
        VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; cai.commandPool = cpool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
        VKC(vkAllocateCommandBuffers(dev, &cai, &cmd));
        VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence));
        VkSemaphoreCreateInfo smi = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &smi, 0, &acquired));
    }

    void destroySwap() {
        for (auto f : scFb) vkDestroyFramebuffer(dev, f, 0);
        for (auto v : scView) vkDestroyImageView(dev, v, 0);
        for (auto s : renderDone) vkDestroySemaphore(dev, s, 0);
        scFb.clear(); scView.clear(); scImg.clear(); renderDone.clear();
        if (sceneFb) { vkDestroyFramebuffer(dev, sceneFb, 0); vkDestroyImageView(dev, sceneView, 0); vkDestroyImage(dev, sceneImg, 0); vkFreeMemory(dev, sceneMem, 0); sceneFb = 0; }
    }
    bool createSwap(uint32_t w, uint32_t h) {
        VkSurfaceCapabilitiesKHR caps; vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &caps);
        VkExtent2D e = caps.currentExtent;
        if (e.width == 0xFFFFFFFF) { e.width = w; e.height = h; }
        if (e.width == 0 || e.height == 0) return false;
        VkSwapchainKHR old = sc;
        VkSwapchainCreateInfoKHR si = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; si.surface = surf;
        si.minImageCount = caps.minImageCount + 1; if (caps.maxImageCount && si.minImageCount > caps.maxImageCount) si.minImageCount = caps.maxImageCount;
        si.imageFormat = scFmt; si.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; si.imageExtent = e; si.imageArrayLayers = 1;
        si.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | (caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        si.preTransform = caps.currentTransform; si.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; si.presentMode = VK_PRESENT_MODE_FIFO_KHR; si.clipped = 1; si.oldSwapchain = old;
        VKC(vkCreateSwapchainKHR(dev, &si, 0, &sc));
        if (old) vkDestroySwapchainKHR(dev, old, 0);
        ext = e;
        uint32_t n = 0; vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        for (uint32_t i = 0; i < n; i++) {
            VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = scImg[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt;
            vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
            VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); scView.push_back(v);
            VkFramebufferCreateInfo fb = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fb.renderPass = rpPost; fb.attachmentCount = 1; fb.pAttachments = &v; fb.width = e.width; fb.height = e.height; fb.layers = 1;
            VkFramebuffer f; VKC(vkCreateFramebuffer(dev, &fb, 0, &f)); scFb.push_back(f);
            VkSemaphoreCreateInfo smi = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VkSemaphore s; VKC(vkCreateSemaphore(dev, &smi, 0, &s)); renderDone.push_back(s);
        }
        sw = (uint32_t)(e.width * renderScale); sh = (uint32_t)(e.height * renderScale); if (sw < 64) sw = 64; if (sh < 36) sh = 36;
        makeImage(sw, sh, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, sceneImg, sceneMem, sceneView);
        VkFramebufferCreateInfo fb = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fb.renderPass = rpScene; fb.attachmentCount = 1; fb.pAttachments = &sceneView; fb.width = sw; fb.height = sh; fb.layers = 1;
        VKC(vkCreateFramebuffer(dev, &fb, 0, &sceneFb));
        VkDescriptorImageInfo ii[2] = { { samp, sceneView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }, { samp, uiView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } };
        VkWriteDescriptorSet wr[2] = { { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }, { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET } };
        for (int i = 0; i < 2; i++) { wr[i].dstSet = dsPost; wr[i].dstBinding = 1 + i; wr[i].descriptorCount = 1; wr[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr[i].pImageInfo = &ii[i]; }
        vkUpdateDescriptorSets(dev, 2, wr, 0, 0);
        size_t need = (size_t)e.width * e.height * 4;
        if (need > shotSize) {
            if (shotBuf) { vkDestroyBuffer(dev, shotBuf, 0); vkFreeMemory(dev, shotMem, 0); }
            makeBuffer(need, VK_BUFFER_USAGE_TRANSFER_DST_BIT, shotBuf, shotMem, &shotMap); shotSize = need;
        }
        return true;
    }
    bool resize(uint32_t w, uint32_t h) { vkDeviceWaitIdle(dev); destroySwap(); return createSwap(w, h); }

    void barrier(VkImage img, VkImageLayout from, VkImageLayout to, VkAccessFlags sa, VkAccessFlags da, VkPipelineStageFlags ss, VkPipelineStageFlags ds) {
        VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; b.oldLayout = from; b.newLayout = to; b.srcAccessMask = sa; b.dstAccessMask = da;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = img; b.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCmdPipelineBarrier(cmd, ss, ds, 0, 0, 0, 0, 0, 1, &b);
    }

    // Wait for the previous frame so the UBO and UI staging buffer can be written safely.
    void waitFrame() { vkWaitForFences(dev, 1, &fence, 1, UINT64_MAX); }

    // returns false if the swapchain needs recreating; if shot != null, copies the final image into it (BGRA, w*h)
    bool frame(std::vector<uint8_t>* shot) {
        uint32_t idx;
        VkResult r = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, acquired, 0, &idx);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) return false;
        vkResetFences(dev, 1, &fence);
        vkResetCommandBuffer(cmd, 0);
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cmd, &bi);
        if (uiDirty) {
            barrier(uiImg, uiFirst ? VK_IMAGE_LAYOUT_UNDEFINED : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { (uint32_t)UIW, (uint32_t)UIH, 1 };
            vkCmdCopyBufferToImage(cmd, uiBuf, uiImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
            barrier(uiImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                    VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
            uiDirty = false; uiFirst = false;
        }
        VkRenderPassBeginInfo rb = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rb.renderPass = rpScene; rb.framebuffer = sceneFb; rb.renderArea.extent = { sw, sh };
        vkCmdBeginRenderPass(cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
        VkViewport vp = { 0, 0, (float)sw, (float)sh, 0, 1 }; VkRect2D sr = { { 0, 0 }, { sw, sh } };
        vkCmdSetViewport(cmd, 0, 1, &vp); vkCmdSetScissor(cmd, 0, 1, &sr);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeScene);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &dsScene, 0, 0);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRenderPass(cmd);
        rb.renderPass = rpPost; rb.framebuffer = scFb[idx]; rb.renderArea.extent = ext;
        vkCmdBeginRenderPass(cmd, &rb, VK_SUBPASS_CONTENTS_INLINE);
        vp = { 0, 0, (float)ext.width, (float)ext.height, 0, 1 }; sr = { { 0, 0 }, ext };
        vkCmdSetViewport(cmd, 0, 1, &vp); vkCmdSetScissor(cmd, 0, 1, &sr);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipePost);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, plPost, 0, 1, &dsPost, 0, 0);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRenderPass(cmd);
        if (shot) {
            barrier(scImg[idx], VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                    VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            VkBufferImageCopy c = {}; c.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; c.imageExtent = { ext.width, ext.height, 1 };
            vkCmdCopyImageToBuffer(cmd, scImg[idx], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, shotBuf, 1, &c);
            barrier(scImg[idx], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_READ_BIT, 0,
                    VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
        }
        vkEndCommandBuffer(cmd);
        VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &acquired; si.pWaitDstStageMask = &ws;
        si.commandBufferCount = 1; si.pCommandBuffers = &cmd; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &renderDone[idx];
        VKC(vkQueueSubmit(q, 1, &si, fence));
        if (shot) {
            vkWaitForFences(dev, 1, &fence, 1, UINT64_MAX);
            shot->resize((size_t)ext.width * ext.height * 4);
            memcpy(shot->data(), shotMap, shot->size());
            if (scFmt == VK_FORMAT_R8G8B8A8_UNORM) for (size_t i = 0; i < shot->size(); i += 4) { uint8_t t = (*shot)[i]; (*shot)[i] = (*shot)[i + 2]; (*shot)[i + 2] = t; }
        }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &renderDone[idx]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &idx;
        r = vkQueuePresentKHR(q, &pi);
        return !(r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR);
    }
};
