// render.h - raw Vulkan 1.3 with dynamic rendering. vulkan-1.dll is opened at runtime; nothing is linked.
// Two pipelines straight into the swapchain image: a fullscreen sky shader, then one alpha-blended
// triangle list that draws every shape and every letter (letters sample the GDI-baked font atlas).
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include "base.h"
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "font.h"
#include "spv/tri_vert.h"
#include "spv/tri_frag.h"
#include "spv/sky_vert.h"
#include "spv/sky_frag.h"

struct SkyPC { float vw, vh, time, alt, camx, camy, scale, warp; };

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR)
#define VK_DEV(X) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) \
 X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdCopyBufferToImage)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\nrender.h line %d", (int)r_, #e, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    static const VkDeviceSize DYN = 24u << 20;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; };
    HMODULE dll = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp; HWND hwnd = 0;
    VkSwapchainKHR sc = 0; VkFormat scFmt = VK_FORMAT_UNDEFINED, pipeFmt = VK_FORMAT_UNDEFINED; VkExtent2D ext = { 0, 0 };
    std::vector<VkImage> imgs; std::vector<VkImageView> views; std::vector<VkSemaphore> semDone; bool dirty = true;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; Buf dyn[FIF];
    VkImage fontImg = 0; VkDeviceMemory fontMem = 0; VkImageView fontView = 0; VkSampler samp = 0;
    VkDescriptorSetLayout dsl = 0; VkDescriptorPool dpool = 0; VkDescriptorSet ds = 0; VkPipelineLayout pl = 0; VkPipeline pSky = 0, pTri = 0;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf hostBuf(VkDeviceSize n, VkBufferUsageFlags use) {
        Buf b = {}; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = n; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 dsf, VkAccessFlags2 da) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = dsf; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; m.subresourceRange.levelCount = m.subresourceRange.layerCount = 1;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    VkPipeline pipe(const u32* vs, size_t vn, const u32* fs, size_t fn, bool tris) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2];
        mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, sizeof(Vx), VK_VERTEX_INPUT_RATE_VERTEX };
        VkVertexInputAttributeDescription at[3] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32_SFLOAT, 8 }, { 2, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 16 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (tris) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = 3; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
        if (tris) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.colorBlendOp = VK_BLEND_OP_ADD;
            ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.alphaBlendOp = VK_BLEND_OP_ADD; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = 1; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = 1; ri.pColorAttachmentFormats = &scFmt;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp;
        ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, const Font& font) {
        hwnd = w;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!gipa) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver);
        if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "MUSKISM"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext2[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext2;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1;
        VkPhysicalDeviceProperties props = {};
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13;
            vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) {
                VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1;
                if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break;
            }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx;
        VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i]));
            VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            dyn[i] = hostBuf(DYN, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        }
        // font atlas
        {
            VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = VK_FORMAT_R8_UNORM; ci.extent.width = Font::AW; ci.extent.height = Font::AH; ci.extent.depth = 1;
            ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; VKC(vkCreateImage(dev, &ci, 0, &fontImg));
            VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, fontImg, &r); VkMemoryAllocateInfo ma = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ma.allocationSize = r.size; ma.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            VKC(vkAllocateMemory(dev, &ma, 0, &fontMem)); VKC(vkBindImageMemory(dev, fontImg, fontMem, 0));
            VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = fontImg; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = VK_FORMAT_R8_UNORM; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1;
            VKC(vkCreateImageView(dev, &vi, 0, &fontView));
            Buf s = hostBuf(font.pix.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(s.p, font.pix.data(), font.pix.size());
            VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi));
            bar(cb[0], fontImg, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = Font::AW; bc.imageExtent.height = Font::AH; bc.imageExtent.depth = 1;
            vkCmdCopyBufferToImage(cb[0], s.b, fontImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
            bar(cb[0], fontImg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
            VKC(vkEndCommandBuffer(cb[0]));
            VkCommandBufferSubmitInfo csi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; csi.commandBuffer = cb[0]; VkSubmitInfo2 sub = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; sub.commandBufferInfoCount = 1; sub.pCommandBufferInfos = &csi;
            VKC(vkQueueSubmit2(q, 1, &sub, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); vkDestroyBuffer(dev, s.b, 0); vkFreeMemory(dev, s.m, 0);
        }
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; sm.magFilter = sm.minFilter = VK_FILTER_LINEAR; sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; VKC(vkCreateSampler(dev, &sm, 0, &samp));
        VkDescriptorSetLayoutBinding b0 = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 1; dl.pBindings = &b0; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = 1; dp.pPoolSizes = &ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; VKC(vkAllocateDescriptorSets(dev, &da, &ds));
        VkDescriptorImageInfo ii = { samp, fontView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet wr = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wr.dstSet = ds; wr.descriptorCount = 1; wr.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wr.pImageInfo = &ii;
        vkUpdateDescriptorSets(dev, 1, &wr, 0, 0);
        VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SkyPC) };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        makeSwap();
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev));
        VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent;
        if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkCompositeAlphaFlagBitsKHR ca = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        if (!(c.supportedCompositeAlpha & ca)) for (u32 b = 1; b <= 8; b <<= 1) if (c.supportedCompositeAlpha & b) { ca = (VkCompositeAlphaFlagBitsKHR)b; break; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount);
        ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = ca; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE; ci.oldSwapchain = sc;
        VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns));
        for (size_t i = 0; i < views.size(); i++) vkDestroyImageView(dev, views[i], 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        if (sc) vkDestroySwapchainKHR(dev, sc, 0);
        sc = ns; scFmt = sf.format; ext = e;
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); imgs.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, imgs.data()); views.resize(n); semDone.resize(n);
        for (u32 i = 0; i < n; i++) {
            VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = imgs[i]; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = scFmt; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1;
            VKC(vkCreateImageView(dev, &vi, 0, &views[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i]));
        }
        if (scFmt != pipeFmt) {
            if (pSky) vkDestroyPipeline(dev, pSky, 0); if (pTri) vkDestroyPipeline(dev, pTri, 0);
            pSky = pipe(spv_sky_vert, sizeof spv_sky_vert, spv_sky_frag, sizeof spv_sky_frag, false);
            pTri = pipe(spv_tri_vert, sizeof spv_tri_vert, spv_tri_frag, sizeof spv_tri_frag, true);
            pipeFmt = scFmt;
        }
        dirty = false; LOG("swapchain %ux%u format %d", e.width, e.height, (int)scFmt); return true;
    }

    void draw(const std::vector<Vx>& v, const SkyPC& pc) {
        if (dirty) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; }
        if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0));
        VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        bar(c, imgs[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = views[im]; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = ext; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)ext.width, (float)ext.height, 0, 1 }; VkRect2D sr = { { 0, 0 }, ext }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0);
        vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SkyPC), &pc);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
        size_t nv = tmin(v.size(), (size_t)(DYN / sizeof(Vx))); nv -= nv % 3;
        if (nv) { memcpy(dyn[fr].p, v.data(), nv * sizeof(Vx)); VkDeviceSize off = 0; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pTri); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &off); vkCmdDraw(c, (u32)nv, 1, 0, 0); }
        vkCmdEndRendering(c);
        bar(c, imgs[im], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        VkSemaphoreSubmitInfo ss = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        VkCommandBufferSubmitInfo csi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; csi.commandBuffer = c;
        VkSubmitInfo2 sub = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; sub.waitSemaphoreInfoCount = 1; sub.pWaitSemaphoreInfos = &ws; sub.commandBufferInfoCount = 1; sub.pCommandBufferInfos = &csi; sub.signalSemaphoreInfoCount = 1; sub.pSignalSemaphoreInfos = &ss;
        VKC(vkQueueSubmit2(q, 1, &sub, fence[fr]));
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im;
        r = vkQueuePresentKHR(q, &pi);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void idle() { if (dev) vkDeviceWaitIdle(dev); }
};
