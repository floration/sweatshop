// render.h - raw Vulkan 1.3. vulkan-1.dll is opened at runtime, so nothing is linked and no SDK is needed to build.
// Per frame: a sun shadow map pass, a 4x MSAA HDR scene pass (parts, backdrop, holograms, glows), then a post pass
// (bloom, tonemap) with the UI on top, blitted to the window.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "mesh.h"
#include "font.h"
#include "skybake.h"
#include "shaders_spv.h"

struct Inst { float r[12]; float col[4]; float prm[4]; };
struct UiV { float x, y, u, v, r, g, b, a; };
struct Globals { float vp[16], lvp[16], cam[4], sun[4], sunCol[4], camR[4], camU[4], camF[4], misc[4], misc2[4]; };

struct FrameDesc {
    Globals G;
    std::vector<Inst> opaque[PR_COUNT], ghost[PR_COUNT], glow;
    std::vector<UiV> ui;
    void clear() { for (int i = 0; i < PR_COUNT; i++) { opaque[i].clear(); ghost[i].clear(); } glow.clear(); ui.clear(); }
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceLayerProperties) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) X(vkGetPhysicalDeviceFormatProperties)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) X(vkQueueWaitIdle) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCreateSampler) X(vkDestroySampler) \
 X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdBindDescriptorSets) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) \
 X(vkCmdCopyImageToBuffer) X(vkCmdCopyBufferToImage)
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
    static const int FIF = 2, SHADOW = 2048;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct PipeOpt { bool depthTest = true, depthWrite = true; int blend = 0; int layout = 1; VkFormat color = VK_FORMAT_R16G16B16A16_SFLOAT; VkFormat depth = VK_FORMAT_D32_SFLOAT; VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT; bool bias = false; };
    HMODULE dll; VkInstance inst; VkDebugUtilsMessengerEXT dbg; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone; bool vsync, dirty; HWND hwnd;
    VkCommandPool pool[FIF], upPool; VkCommandBuffer cb[FIF], upCb; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    Buf instb[FIF], uib[FIF], ubo[FIF], verts, readback; Img msC, msD, hdr, res, shadow, skyD, skyN, font; int W, H, skySize, skyMips; VkSampleCountFlagBits samples;
    VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF]; VkSampler sLin, sShadow;
    VkPipelineLayout pl; VkPipeline pMesh, pShadow, pGhost, pGlow, pSky, pPost, pUi; MeshRange range[PR_COUNT];
    FontAtlas atlas;
    char shotPath[512];
    static const VkFormat HF = VK_FORMAT_R16G16B16A16_SFLOAT, CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT;
    static const u32 MAX_INST = 200000, MAX_UI = 600000;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits s, int mips = 1, bool cube = false) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = 1; ci.mipLevels = mips; ci.arrayLayers = cube ? 6 : 1; ci.samples = s; ci.usage = use;
        if (cube) ci.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = cube ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = cube ? 6 : 1;
        VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, const PipeOpt& o) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2] = {}; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0]));
        int ns = 1; if (fs) { mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1])); ns = 2; }
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd[2] = { { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } }; VkVertexInputAttributeDescription at[8] = {}; int na = 0, nb = 0;
        if (o.layout == 1) { bd[0].stride = sizeof(Vtx); nb = 2;
            VkVertexInputAttributeDescription a[7] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},
                {2,1,VK_FORMAT_R32G32B32A32_SFLOAT,0},{3,1,VK_FORMAT_R32G32B32A32_SFLOAT,16},{4,1,VK_FORMAT_R32G32B32A32_SFLOAT,32},{5,1,VK_FORMAT_R32G32B32A32_SFLOAT,48},{6,1,VK_FORMAT_R32G32B32A32_SFLOAT,64} }; memcpy(at, a, sizeof a); na = 7; }
        if (o.layout == 2) { bd[0].stride = sizeof(UiV); nb = 1; VkVertexInputAttributeDescription a[3] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,8},{2,0,VK_FORMAT_R32G32B32A32_SFLOAT,16} }; memcpy(at, a, sizeof a); na = 3; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; vi.vertexBindingDescriptionCount = nb; vi.pVertexBindingDescriptions = nb ? bd : 0; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = na ? at : 0;
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1;
        if (o.bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasConstantFactor = 1.25f; rs.depthBiasSlopeFactor = 2.0f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = o.samples;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = o.depthTest; dss.depthWriteEnable = o.depthWrite; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15;
        if (o.blend) { ba.blendEnable = VK_TRUE; ba.colorBlendOp = ba.alphaBlendOp = VK_BLEND_OP_ADD; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            if (o.blend == 1) { ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
            if (o.blend == 2) { ba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
            if (o.blend == 3) { ba.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE; } }
        bool hasColor = o.color != VK_FORMAT_UNDEFINED;
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = hasColor ? 1 : 0; bs.pAttachments = hasColor ? &ba : 0;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkFormat cf = o.color; VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = hasColor ? 1 : 0; ri.pColorAttachmentFormats = hasColor ? &cf : 0; ri.depthAttachmentFormat = o.depth;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = ns; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); if (m[1]) vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 dst, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = dst; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS; m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    // one-shot upload of a whole image (every mip and layer) from host memory, ending in SHADER_READ_ONLY
    void upload(Img& img, const void* data, size_t bytes, const std::vector<VkBufferImageCopy>& regions) {
        Buf st = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(st.p, data, bytes);
        VKC(vkResetCommandPool(dev, upPool, 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(upCb, &bi));
        bar(upCb, img.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        vkCmdCopyBufferToImage(upCb, st.b, img.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)regions.size(), regions.data());
        bar(upCb, img.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
        VKC(vkEndCommandBuffer(upCb));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = upCb; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci;
        VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q)); freeBuf(st);
    }
    void writeImageDesc(int binding, VkImageView v, VkSampler s) {
        for (int i = 0; i < FIF; i++) {
            VkDescriptorImageInfo ii = { s, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
            VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = ds[i]; w.dstBinding = binding; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii;
            vkUpdateDescriptorSets(dev, 1, &w, 0, 0);
        }
    }
    // the backdrop: two cube maps of display-exposed half floats with a CPU-built mip chain (box filtered per face)
    void uploadSky(const std::vector<u16>& dayH, const std::vector<u16>& nightH, int S) {
        VKC(vkDeviceWaitIdle(dev));
        int mips = 1; while ((S >> mips) >= 1) mips++;
        if (S != skySize) { freeImg(skyD); freeImg(skyN);
            skyD = makeImg(S, S, HF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, mips, true);
            skyN = makeImg(S, S, HF, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, mips, true); }
        skySize = S; skyMips = mips;
        for (int which = 0; which < 2; which++) {
            const std::vector<u16>& src = which ? nightH : dayH;
            std::vector<u16> all; std::vector<VkBufferImageCopy> regs;
            std::vector<float> cur(src.size()); for (size_t i = 0; i < src.size(); i++) cur[i] = halfToFloat(src[i]);
            int s = S;
            for (int l = 0; l < mips; l++) {
                VkBufferImageCopy r = {}; r.bufferOffset = all.size() * 2; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.mipLevel = l; r.imageSubresource.layerCount = 6; r.imageExtent.width = s; r.imageExtent.height = s; r.imageExtent.depth = 1; regs.push_back(r);
                for (float x : cur) all.push_back(floatToHalf(x));
                if (s == 1) break;
                int ns = s / 2; std::vector<float> nx((size_t)6 * ns * ns * 4);
                for (int f = 0; f < 6; f++) for (int y = 0; y < ns; y++) for (int x = 0; x < ns; x++) for (int c = 0; c < 4; c++) {
                    auto at = [&](int xx, int yy) { return cur[(((size_t)f * s + yy) * s + xx) * 4 + c]; };
                    nx[(((size_t)f * ns + y) * ns + x) * 4 + c] = 0.25f * (at(2 * x, 2 * y) + at(2 * x + 1, 2 * y) + at(2 * x, 2 * y + 1) + at(2 * x + 1, 2 * y + 1)); }
                cur.swap(nx); s = ns;
            }
            upload(which ? skyN : skyD, all.data(), all.size() * 2, regs);
        }
        writeImageDesc(1, skyD.v, sLin); writeImageDesc(2, skyN.v, sLin);
        LOG("sky uploaded: %d px faces, %d mips", S, mips);
    }

    void init(HWND w, HINSTANCE hi, bool validate, bool vs) {
        hwnd = w; vsync = vs; shotPath[0] = 0; fr = 0; sc = 0; dbg = 0; dirty = false; skySize = 0; skyMips = 1;
        memset(&msC, 0, sizeof(Img)); msD = hdr = res = shadow = skyD = skyN = font = msC; memset(&readback, 0, sizeof readback);
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "SPAK"; ai.apiVersion = VK_API_VERSION_1_3;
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
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        VkSampleCountFlags sc4 = props.limits.framebufferColorSampleCounts & props.limits.framebufferDepthSampleCounts; samples = (sc4 & VK_SAMPLE_COUNT_4_BIT) ? VK_SAMPLE_COUNT_4_BIT : VK_SAMPLE_COUNT_1_BIT;
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            instb[i] = makeBuf(MAX_INST * sizeof(Inst), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); uib[i] = makeBuf(MAX_UI * sizeof(UiV), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); ubo[i] = makeBuf(sizeof(Globals), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        }
        { VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &upPool));
          VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = upPool; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &upCb)); }
        // samplers + descriptor set layout
        { VkSamplerCreateInfo s = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; s.magFilter = s.minFilter = VK_FILTER_LINEAR; s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; s.maxLod = 16; VKC(vkCreateSampler(dev, &s, 0, &sLin));
          s.compareEnable = VK_TRUE; s.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; s.maxLod = 0; s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER; s.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE; VKC(vkCreateSampler(dev, &s, 0, &sShadow)); }
        { VkDescriptorSetLayoutBinding b[6] = {}; for (int i = 0; i < 6; i++) { b[i].binding = i; b[i].descriptorCount = 1; b[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; }
          VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; li.bindingCount = 6; li.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &li, 0, &dsl));
          VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5 * FIF } };
          VkDescriptorPoolCreateInfo pci = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; pci.maxSets = FIF; pci.poolSizeCount = 2; pci.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &pci, 0, &dpool));
          VkDescriptorSetLayout ls[FIF]; for (int i = 0; i < FIF; i++) ls[i] = dsl; VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dpool; dai.descriptorSetCount = FIF; dai.pSetLayouts = ls; VKC(vkAllocateDescriptorSets(dev, &dai, ds));
          for (int i = 0; i < FIF; i++) { VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(Globals) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.dstBinding = 0; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); } }
        VkPushConstantRange pcr = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16 };
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
#define SPV(n) spv_##n, sizeof spv_##n
        PipeOpt o; o.samples = samples;
        pMesh = makePipe(SPV(mesh_vert), SPV(mesh_frag), o);
        { PipeOpt s = o; s.depthWrite = false; s.blend = 2; pGhost = makePipe(SPV(mesh_vert), SPV(mesh_frag), s); s.blend = 3; pGlow = makePipe(SPV(mesh_vert), SPV(mesh_frag), s); }
        { PipeOpt s = o; s.depthWrite = false; s.layout = 0; pSky = makePipe(SPV(sky_vert), SPV(sky_frag), s); }
        { PipeOpt s; s.color = VK_FORMAT_UNDEFINED; s.bias = true; pShadow = makePipe(SPV(mesh_vert), SPV(shadow_frag), s); }
        { PipeOpt s; s.color = CF; s.depth = VK_FORMAT_UNDEFINED; s.depthTest = s.depthWrite = false; s.layout = 0; pPost = makePipe(SPV(post_vert), SPV(post_frag), s); s.layout = 2; s.blend = 2; pUi = makePipe(SPV(ui_vert), SPV(ui_frag), s); }
        MeshBuilder mb; mb.build(); memcpy(range, mb.range, sizeof range);
        verts = makeBuf(mb.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); memcpy(verts.p, mb.v.data(), mb.v.size() * sizeof(Vtx));
        LOG("primitives: %u vertices, %d samples", (u32)mb.v.size(), (int)samples);
        // shadow map, font atlas, placeholder backdrop
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, VK_SAMPLE_COUNT_1_BIT);
        writeImageDesc(3, shadow.v, sShadow);
        atlas.build(); font = makeImg(atlas.W, atlas.H, VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT);
        { VkBufferImageCopy r = {}; r.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; r.imageSubresource.layerCount = 1; r.imageExtent.width = atlas.W; r.imageExtent.height = atlas.H; r.imageExtent.depth = 1; std::vector<VkBufferImageCopy> rr(1, r); upload(font, atlas.pix.data(), atlas.pix.size(), rr); }
        writeImageDesc(4, font.v, sLin);
        { std::vector<u16> blank((size_t)6 * 4 * 4 * 4, floatToHalf(0.0f)); for (size_t i = 3; i < blank.size(); i += 4) blank[i] = floatToHalf(1); uploadSky(blank, blank, 4); }
        makeSwap();
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        if (!vsync) { for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i]; for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; }
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(3u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0);
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height;
        freeImg(msC); freeImg(msD); freeImg(hdr); freeImg(res); freeBuf(readback);
        if (samples != VK_SAMPLE_COUNT_1_BIT) msC = makeImg(W, H, HF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, samples);
        hdr = makeImg(W, H, HF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT);
        res = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT);
        msD = makeImg(W, H, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, samples);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        writeImageDesc(5, hdr.v, sLin);
        dirty = false; LOG("swapchain %ux%u, present mode %d", e.width, e.height, (int)pm); return true;
    }

    void draw(FrameDesc& f) {
        if (dirty) if (!makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        VKC(vkResetFences(dev, 1, &fence[fr]));
        f.G.misc[1] = 1.0f / SHADOW; f.G.misc2[3] = (float)(skyMips - 1);
        memcpy(ubo[fr].p, &f.G, sizeof(Globals));
        // instances: opaque lists, then ghosts, then glows
        Inst* ip = (Inst*)instb[fr].p; u32 at = 0;
        u32 oFirst[PR_COUNT], oCnt[PR_COUNT], gFirst[PR_COUNT], gCnt[PR_COUNT], wFirst, wCnt;
        auto put = [&](const std::vector<Inst>& a, u32& first, u32& cnt) { first = at; cnt = tmin((u32)a.size(), MAX_INST - at); if (cnt) memcpy(ip + at, a.data(), cnt * sizeof(Inst)); at += cnt; };
        for (int p = 0; p < PR_COUNT; p++) put(f.opaque[p], oFirst[p], oCnt[p]);
        for (int p = 0; p < PR_COUNT; p++) put(f.ghost[p], gFirst[p], gCnt[p]);
        put(f.glow, wFirst, wCnt);

        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        const VkPipelineStageFlags2 COL = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT; const VkAccessFlags2 CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        const VkShaderStageFlags PS = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds[fr], 0, 0);
        VkBuffer vb[2] = { verts.b, instb[fr].b }; VkDeviceSize vo[2] = { 0, 0 }; VkDeviceSize zero = 0;
        float mode[4] = { 0, 0, 0, 0 };
        auto setMode = [&](float m) { mode[0] = m; vkCmdPushConstants(c, pl, PS, 0, 16, mode); };

        // 1. sun shadow map
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FS, VK_ACCESS_2_SHADER_READ_BIT, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        { VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shadow.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1;
          VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = SHADOW; ri.renderArea.extent.height = SHADOW; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
          VkViewport vp = { 0, 0, (float)SHADOW, (float)SHADOW, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)SHADOW, (u32)SHADOW} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow); vkCmdBindVertexBuffers(c, 0, 2, vb, vo); setMode(1);
          for (int p = 0; p < PR_COUNT; p++) if (oCnt[p]) vkCmdDraw(c, range[p].count, oCnt[p], range[p].first, oFirst[p]);
          vkCmdEndRendering(c); }
        bar(c, shadow.i, DA, RO, DS, DW, FS, VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);

        // 2. HDR scene
        bool ms = samples != VK_SAMPLE_COUNT_1_BIT;
        if (ms) bar(c, msC.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, COL, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, COL, CW);
        bar(c, hdr.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS, VK_ACCESS_2_SHADER_READ_BIT, COL, CW);
        bar(c, msD.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        { VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca;
          ca.imageView = ms ? msC.v : hdr.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = ms ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
          if (ms) { ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = hdr.v; ca.resolveImageLayout = CA; }
          da.imageView = msD.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
          VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
          VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMesh); vkCmdBindVertexBuffers(c, 0, 2, vb, vo); setMode(0);
          for (int p = 0; p < PR_COUNT; p++) if (oCnt[p]) vkCmdDraw(c, range[p].count, oCnt[p], range[p].first, oFirst[p]);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGhost); vkCmdBindVertexBuffers(c, 0, 2, vb, vo); setMode(2);
          for (int p = 0; p < PR_COUNT; p++) if (gCnt[p]) vkCmdDraw(c, range[p].count, gCnt[p], range[p].first, gFirst[p]);
          if (wCnt) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGlow); setMode(3); vkCmdDraw(c, range[PR_PLANE].count, wCnt, range[PR_PLANE].first, wFirst); }
          vkCmdEndRendering(c); }
        bar(c, hdr.i, CA, RO, COL, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_READ_BIT);

        // 3. post + UI
        bar(c, res.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, COL | VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, COL, CW);
        { VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = res.v; ca.imageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
          VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri);
          VkViewport vp = { 0, 0, (float)W, (float)H, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)W, (u32)H} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
          vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pPost); setMode(0); vkCmdDraw(c, 3, 1, 0, 0);
          u32 nu = tmin((u32)f.ui.size(), MAX_UI); nu -= nu % 3;
          if (nu) { memcpy(uib[fr].p, f.ui.data(), nu * sizeof(UiV)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindVertexBuffers(c, 0, 1, &uib[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); }
          vkCmdEndRendering(c); }

        bar(c, res.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, COL, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0;
        if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, res.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1;
        b.srcOffsets[1].x = W; b.srcOffsets[1].y = H; b.srcOffsets[1].z = 1; b.dstOffsets[1].x = scExt.width; b.dstOffsets[1].y = scExt.height; b.dstOffsets[1].z = 1;
        vkCmdBlitImage(c, res.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks), no zlib needed
        int w = W, h = H; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h); for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((size_t)y * W + x) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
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
        vkDeviceWaitIdle(dev); freeImg(msC); freeImg(msD); freeImg(hdr); freeImg(res); freeImg(shadow); freeImg(skyD); freeImg(skyN); freeImg(font); freeBuf(readback); freeBuf(verts);
        for (int i = 0; i < FIF; i++) { freeBuf(instb[i]); freeBuf(uib[i]); freeBuf(ubo[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        vkDestroyCommandPool(dev, upPool, 0);
        VkPipeline p[] = { pMesh, pShadow, pGhost, pGlow, pSky, pPost, pUi }; for (int i = 0; i < 7; i++) vkDestroyPipeline(dev, p[i], 0); vkDestroyPipelineLayout(dev, pl, 0);
        vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dsl, 0); vkDestroySampler(dev, sLin, 0); vkDestroySampler(dev, sShadow, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0);
        if (dbg) { PFN_vkDestroyDebugUtilsMessengerEXT d = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr_(inst, "vkDestroyDebugUtilsMessengerEXT"); if (d) d(inst, dbg, 0); } vkDestroyInstance(inst, 0);
    }
};
