// vk.h - minimal Vulkan presenter: uploads the CPU canvas into a texture every frame and draws it letterboxed
// with a "sharp bilinear" filter so pixels stay crisp at any window size. vulkan-1.dll is loaded at runtime.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#include "base.h"

static const uint32_t SPV_PRESENT_VERT[] =
#include "spv/present.vert.inc"
;
static const uint32_t SPV_PRESENT_FRAG[] =
#include "spv/present.frag.inc"
;

#define VK_GLOBAL(X) X(vkCreateInstance)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) \
  X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit) X(vkCreateImageView) X(vkDestroyImageView) \
  X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) X(vkCreateShaderModule) X(vkDestroyShaderModule) \
  X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) \
  X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkBindImageMemory) \
  X(vkCreateBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkMapMemory) X(vkCreateCommandPool) X(vkAllocateCommandBuffers) \
  X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkResetCommandBuffer) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) \
  X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdPushConstants) X(vkCmdDraw) \
  X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCreateSemaphore) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences)

#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X

#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan error %d at %s:%d\n%s", (int)r_, __FILE__, __LINE__, #e); } while (0)

struct Presenter {
    HMODULE dll = 0; VkInstance inst = 0; VkSurfaceKHR surf = 0; VkPhysicalDevice phys = 0; VkDevice dev = 0; VkQueue q = 0; u32 qfam = 0;
    VkSwapchainKHR sc = 0; VkFormat scFmt = VK_FORMAT_B8G8R8A8_UNORM; VkExtent2D ext = { 0, 0 };
    std::vector<VkImage> scImg; std::vector<VkImageView> scView; std::vector<VkFramebuffer> fb; std::vector<VkSemaphore> doneSem;
    VkRenderPass rp = 0; VkPipelineLayout pl = 0; VkPipeline pipe = 0; VkDescriptorSetLayout dsl = 0; VkDescriptorPool dp = 0; VkDescriptorSet ds = 0;
    VkImage tex = 0; VkImageView texView = 0; VkSampler samp = 0; VkCommandPool pool = 0;
    static const int NF = 2;
    VkBuffer stage[NF]; void* stageMap[NF]; VkCommandBuffer cmd[NF]; VkFence fence[NF]; VkSemaphore acqSem[NF]; int fi = 0;
    int texW = 0, texH = 0; HWND hwnd = 0; bool needRecreate = false;
    // letterbox result, for mapping mouse coordinates
    float vx = 0, vy = 0, vw = 1, vh = 1;

    u32 memType(u32 bits, VkMemoryPropertyFlags want) {
        VkPhysicalDeviceMemoryProperties mp; vkGetPhysicalDeviceMemoryProperties(phys, &mp);
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
        fatal("No suitable Vulkan memory type"); return 0;
    }

    void init(HWND h, int tw, int th) {
        hwnd = h; texW = tw; texH = th;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!gipa) fatal("vulkan-1.dll has no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "operation-copulation"; ai.apiVersion = VK_API_VERSION_1_0;
        const char* iext[] = { "VK_KHR_surface", "VK_KHR_win32_surface" };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = iext;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR sci = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; sci.hinstance = GetModuleHandleA(0); sci.hwnd = hwnd;
        VKC(vkCreateWin32SurfaceKHR(inst, &sci, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); if (!n) fatal("No Vulkan GPU found");
        std::vector<VkPhysicalDevice> pds(n); vkEnumeratePhysicalDevices(inst, &n, pds.data());
        int best = -1, bestScore = -1;
        for (u32 i = 0; i < n; i++) {
            u32 qn = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &qn, 0); std::vector<VkQueueFamilyProperties> qp(qn); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &qn, qp.data());
            for (u32 j = 0; j < qn; j++) {
                VkBool32 sup = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &sup);
                if ((qp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT) && sup) {
                    VkPhysicalDeviceProperties pp; vkGetPhysicalDeviceProperties(pds[i], &pp);
                    int sc_ = pp.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 2 : 1;
                    if (sc_ > bestScore) { bestScore = sc_; best = i; qfam = j; }
                    break;
                }
            }
        }
        if (best < 0) fatal("No Vulkan GPU can present to this window");
        phys = pds[best];
        float prio = 1; VkDeviceQueueCreateInfo qci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qci.queueFamilyIndex = qfam; qci.queueCount = 1; qci.pQueuePriorities = &prio;
        const char* dext[] = { "VK_KHR_swapchain" };
        VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci; dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = dext;
        VKC(vkCreateDevice(phys, &dci, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qfam, 0, &q);

        u32 fc = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &fc, 0); std::vector<VkSurfaceFormatKHR> sf(fc); vkGetPhysicalDeviceSurfaceFormatsKHR(phys, surf, &fc, sf.data());
        scFmt = sf[0].format; for (auto& f : sf) if (f.format == VK_FORMAT_B8G8R8A8_UNORM) scFmt = f.format;
        if (scFmt == VK_FORMAT_UNDEFINED) scFmt = VK_FORMAT_B8G8R8A8_UNORM;

        VkAttachmentDescription ad = {}; ad.format = scFmt; ad.samples = VK_SAMPLE_COUNT_1_BIT; ad.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ad.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ad.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ad.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; ad.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; ad.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        VkAttachmentReference ar = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkSubpassDescription sd = {}; sd.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS; sd.colorAttachmentCount = 1; sd.pColorAttachments = &ar;
        VkSubpassDependency dep = {}; dep.srcSubpass = VK_SUBPASS_EXTERNAL; dep.dstSubpass = 0; dep.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dep.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT; dep.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        VkRenderPassCreateInfo rci = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO }; rci.attachmentCount = 1; rci.pAttachments = &ad; rci.subpassCount = 1; rci.pSubpasses = &sd; rci.dependencyCount = 1; rci.pDependencies = &dep;
        VKC(vkCreateRenderPass(dev, &rci, 0, &rp));

        // texture
        VkImageCreateInfo ii = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_B8G8R8A8_UNORM; ii.extent = { (u32)tw, (u32)th, 1 };
        ii.mipLevels = 1; ii.arrayLayers = 1; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        VKC(vkCreateImage(dev, &ii, 0, &tex));
        VkMemoryRequirements mr; vkGetImageMemoryRequirements(dev, tex, &mr);
        VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; mai.allocationSize = mr.size; mai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkDeviceMemory tm; VKC(vkAllocateMemory(dev, &mai, 0, &tm)); VKC(vkBindImageMemory(dev, tex, tm, 0));
        VkImageViewCreateInfo vci = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vci.image = tex; vci.viewType = VK_IMAGE_VIEW_TYPE_2D; vci.format = VK_FORMAT_B8G8R8A8_UNORM;
        vci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; VKC(vkCreateImageView(dev, &vci, 0, &texView));
        VkSamplerCreateInfo smi = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; smi.magFilter = VK_FILTER_LINEAR; smi.minFilter = VK_FILTER_LINEAR;
        smi.addressModeU = smi.addressModeV = smi.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; smi.maxLod = 0; VKC(vkCreateSampler(dev, &smi, 0, &samp));

        for (int i = 0; i < NF; i++) {
            VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; bi.size = (VkDeviceSize)tw * th * 4; bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            VKC(vkCreateBuffer(dev, &bi, 0, &stage[i])); VkMemoryRequirements br; vkGetBufferMemoryRequirements(dev, stage[i], &br);
            VkMemoryAllocateInfo ba = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ba.allocationSize = br.size; ba.memoryTypeIndex = memType(br.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            VkDeviceMemory bm; VKC(vkAllocateMemory(dev, &ba, 0, &bm)); VKC(vkBindBufferMemory(dev, stage[i], bm, 0)); VKC(vkMapMemory(dev, bm, 0, bi.size, 0, &stageMap[i]));
        }

        VkDescriptorSetLayoutBinding b = {}; b.binding = 0; b.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b.descriptorCount = 1; b.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = 1; dli.pBindings = &b; VKC(vkCreateDescriptorSetLayout(dev, &dli, 0, &dsl));
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
        VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = 1; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps; VKC(vkCreateDescriptorPool(dev, &dpi, 0, &dp));
        VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &dai, &ds));
        VkDescriptorImageInfo dii = { samp, texView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = ds; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &dii;
        vkUpdateDescriptorSets(dev, 1, &w, 0, 0);

        VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32 };
        VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
        VKC(vkCreatePipelineLayout(dev, &pli, 0, &pl));
        VkShaderModule vs, fs;
        VkShaderModuleCreateInfo smc = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
        smc.codeSize = sizeof SPV_PRESENT_VERT; smc.pCode = SPV_PRESENT_VERT; VKC(vkCreateShaderModule(dev, &smc, 0, &vs));
        smc.codeSize = sizeof SPV_PRESENT_FRAG; smc.pCode = SPV_PRESENT_FRAG; VKC(vkCreateShaderModule(dev, &smc, 0, &fs));
        VkPipelineShaderStageCreateInfo st[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
        st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vs; st[0].pName = "main"; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fs; st[1].pName = "main";
        VkPipelineVertexInputStateCreateInfo vin = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = 1; vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState cba = {}; cba.colorWriteMask = 0xF;
        VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; cb.attachmentCount = 1; cb.pAttachments = &cba;
        VkDynamicState dyn[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dsi = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dsi.dynamicStateCount = 2; dsi.pDynamicStates = dyn;
        VkGraphicsPipelineCreateInfo gpi = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; gpi.stageCount = 2; gpi.pStages = st; gpi.pVertexInputState = &vin; gpi.pInputAssemblyState = &ia;
        gpi.pViewportState = &vp; gpi.pRasterizationState = &rs; gpi.pMultisampleState = &ms; gpi.pColorBlendState = &cb; gpi.pDynamicState = &dsi; gpi.layout = pl; gpi.renderPass = rp;
        VKC(vkCreateGraphicsPipelines(dev, 0, 1, &gpi, 0, &pipe));
        vkDestroyShaderModule(dev, vs, 0); vkDestroyShaderModule(dev, fs, 0);

        VkCommandPoolCreateInfo cpi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; cpi.queueFamilyIndex = qfam;
        VKC(vkCreateCommandPool(dev, &cpi, 0, &pool));
        VkCommandBufferAllocateInfo cai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; cai.commandPool = pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = NF;
        VKC(vkAllocateCommandBuffers(dev, &cai, cmd));
        for (int i = 0; i < NF; i++) {
            VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fci, 0, &fence[i]));
            VkSemaphoreCreateInfo sci2 = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &sci2, 0, &acqSem[i]));
        }
        createSwapchain();
    }

    void destroySwapchain() {
        for (auto f : fb) vkDestroyFramebuffer(dev, f, 0);
        for (auto v : scView) vkDestroyImageView(dev, v, 0);
        fb.clear(); scView.clear(); scImg.clear();
        if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = 0;
    }
    bool createSwapchain() {
        VkSurfaceCapabilitiesKHR caps; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(phys, surf, &caps));
        VkExtent2D e = caps.currentExtent;
        if (e.width == 0xFFFFFFFF) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (e.width == 0 || e.height == 0) return false;
        ext = e;
        u32 count = tmax(2u, caps.minImageCount + 1); if (caps.maxImageCount && count > caps.maxImageCount) count = caps.maxImageCount;
        VkSwapchainCreateInfoKHR s = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; s.surface = surf; s.minImageCount = count; s.imageFormat = scFmt;
        s.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR; s.imageExtent = ext; s.imageArrayLayers = 1; s.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        s.preTransform = caps.currentTransform; s.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; s.presentMode = VK_PRESENT_MODE_FIFO_KHR; s.clipped = 1;
        VKC(vkCreateSwapchainKHR(dev, &s, 0, &sc));
        u32 n = 0; vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data());
        scView.resize(n); fb.resize(n);
        while (doneSem.size() < n) { VkSemaphore sm; VkSemaphoreCreateInfo sci2 = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &sci2, 0, &sm)); doneSem.push_back(sm); }
        for (u32 i = 0; i < n; i++) {
            VkImageViewCreateInfo vci = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vci.image = scImg[i]; vci.viewType = VK_IMAGE_VIEW_TYPE_2D; vci.format = scFmt;
            vci.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; VKC(vkCreateImageView(dev, &vci, 0, &scView[i]));
            VkFramebufferCreateInfo fci = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO }; fci.renderPass = rp; fci.attachmentCount = 1; fci.pAttachments = &scView[i];
            fci.width = ext.width; fci.height = ext.height; fci.layers = 1; VKC(vkCreateFramebuffer(dev, &fci, 0, &fb[i]));
        }
        // letterbox: whole-number scale whenever 2x or more fits (every canvas pixel becomes an exact
        // block, so text stays crisp); between 1x and 2x a fractional scale with sharp-bilinear edges
        float s0 = tmin((float)ext.width / texW, (float)ext.height / texH);
        float si = floorf(s0); float sc_ = si >= 2 ? si : (si >= 1 && si / s0 > 0.92f) ? si : s0;
        vw = texW * sc_; vh = texH * sc_; vx = floorf((ext.width - vw) * 0.5f); vy = floorf((ext.height - vh) * 0.5f);
        return true;
    }
    void recreate() {
        vkDeviceWaitIdle(dev); destroySwapchain(); createSwapchain(); needRecreate = false;
    }

    void present(const u32* pixels) {
        if (needRecreate || !sc) { RECT r; GetClientRect(hwnd, &r); if (r.right == 0 || r.bottom == 0) return; recreate(); if (!sc) return; }
        VKC(vkWaitForFences(dev, 1, &fence[fi], 1, UINT64_MAX));
        u32 idx = 0;
        VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, acqSem[fi], 0, &idx);
        if (ar == VK_ERROR_OUT_OF_DATE_KHR) { needRecreate = true; return; }
        if (ar < 0) fatal("vkAcquireNextImageKHR failed %d", (int)ar);
        VKC(vkResetFences(dev, 1, &fence[fi]));
        memcpy(stageMap[fi], pixels, (size_t)texW * texH * 4);
        VkCommandBuffer c = cmd[fi]; vkResetCommandBuffer(c, 0);
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; vkBeginCommandBuffer(c, &bi);
        VkImageMemoryBarrier ib = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER }; ib.srcQueueFamilyIndex = ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; ib.image = tex;
        ib.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }; ib.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; ib.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &ib);
        VkBufferImageCopy bic = {}; bic.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bic.imageExtent = { (u32)texW, (u32)texH, 1 };
        vkCmdCopyBufferToImage(c, stage[fi], tex, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bic);
        ib.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; ib.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; ib.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; ib.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &ib);
        VkClearValue cv; cv.color.float32[0] = 0.012f; cv.color.float32[1] = 0.016f; cv.color.float32[2] = 0.03f; cv.color.float32[3] = 1;
        VkRenderPassBeginInfo rbi = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO }; rbi.renderPass = rp; rbi.framebuffer = fb[idx]; rbi.renderArea.extent = ext; rbi.clearValueCount = 1; rbi.pClearValues = &cv;
        vkCmdBeginRenderPass(c, &rbi, VK_SUBPASS_CONTENTS_INLINE);
        VkViewport v = { vx, vy, vw, vh, 0, 1 }; vkCmdSetViewport(c, 0, 1, &v);
        VkRect2D scis = { { (int)vx, (int)vy }, { (u32)vw, (u32)vh } }; vkCmdSetScissor(c, 0, 1, &scis);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0);
        float pc[8] = { (float)texW, (float)texH, vw / texW, vh / texH, 0, 0, 0, 0 };
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 32, pc);
        vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRenderPass(c);
        vkEndCommandBuffer(c);
        VkPipelineStageFlags wst = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT;
        VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &acqSem[fi]; si.pWaitDstStageMask = &wst;
        si.commandBufferCount = 1; si.pCommandBuffers = &c; si.signalSemaphoreCount = 1; si.pSignalSemaphores = &doneSem[idx];
        VKC(vkQueueSubmit(q, 1, &si, fence[fi]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &doneSem[idx]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &idx;
        VkResult pr = vkQueuePresentKHR(q, &pi);
        if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) needRecreate = true;
        fi = (fi + 1) % NF;
    }
};
