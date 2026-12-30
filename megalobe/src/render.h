// render.h - raw Vulkan 1.3, vulkan-1.dll opened at runtime (nothing linked, no SDK needed).
// A frame: four shadow maps; the picture (boxes from near to far, models, sky); clouds at half size; both put together and smoothed
// with the frame before; bloom; film curve; HUD. Shaders reach their buffers by address, all pictures sit in one descriptor set.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#define NOMINMAX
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
#include "models.h"
#include "shaders_spv.h"
#include <mutex>

struct UiV { float x, y, r, g, b, a; };
struct Inst { float p[4], r[4], t[4]; };
struct Draw { int mesh; Inst i; };
struct BldU { float a[4], b[4]; };
struct FrameU {
    float vp[16], pvp[16], cam[4], dcam[4], R[4], U[4], F[4], sun[4], sunC[4], zen[4], hor[4], amb[4], bounce[4], glow[4], res[4], sm[4][16], smr[4], headP[2][4], headD[2][4], cloud[4], windv[4], disc[4], gate[4], room0[4], room1[4], grid[4], hall[4];
};
struct FrameDesc {
    vec3 cam, r, u, f;
    float fov = 1.2f; // up and down, in radians
    FrameU u_;        // the scene fills in light and air
    std::vector<Draw> draw;
    std::vector<BldU> bld;
    std::vector<UiV> ui;
    bool cut = false; // nothing to smooth with
    bool smooth = true, shadows = true;
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkGetBufferDeviceAddress) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindDescriptorSets) X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkGetQueryPoolResults) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) \
 X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBufferToImage) X(vkCmdCopyBuffer)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2, SM = 2048, NBLOOM = 6, MAXI = 60000;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; uint64_t at; };
    struct Img { VkImage i = 0; VkDeviceMemory m = 0; VkImageView v = 0; std::vector<VkImageView> lv; VkFormat f; int w, h, d, layers, mips; VkImageLayout lay; VkImageAspectFlags asp; };
    struct Push { uint64_t frame, boxes, looks, blds, idx, inst, cells; float m[4]; };
    struct Pipe { const u32* vs; size_t vn; const u32* fs; size_t fn; int vtx; VkFormat color; bool depth, write; VkCompareOp cmp; VkCullModeFlags cull; int blend; };

    HWND hwnd = 0; VkInstance inst = 0; VkPhysicalDevice pd = 0; VkDevice dev = 0; VkQueue q = 0; u32 qf = 0; VkSurfaceKHR surf = 0; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc = 0; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool dirty = false;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr = 0; VkQueryPool qp = 0; float tick = 1; u64 frames = 0;
    Buf uf[FIF], ub[FIF], ui_[FIF], uinst[FIF], uidx[FIF], ubld[FIF], boxes = {}, looks = {}, cells = {}, verts = {}, readback = {};
    Img tiles, far_[3], ground, sky, noise, top, shadow, scene, depth, cloud, hist[2], bloom[NBLOOM], final_;
    VkSampler sNear = 0, sLin = 0, sRep = 0, sFar = 0, sGround = 0, sShadow = 0;
    VkDescriptorSetLayout dl = 0; VkDescriptorPool dp = 0; VkDescriptorSet ds = 0; VkPipelineLayout pl = 0;
    VkPipeline pBox, pBoxIn, pMesh, pSky, pShBox, pShMesh, pCloud, pTaa, pDown, pUp, pPost, pUi;
    int W = 0, H = 0, RW = 0, RH = 0; float scale = 1; std::string shotPath; bool fresh = true; float pvp[16]; vec3 pcam; float gpu[6] = {}; int drawn = 0; std::string card;
    struct Ball { vec3 c; float r, lean, amp; vec3 h; }; // lean: how far it can be from where it was built, in the wind there is now
    struct Bunch { vec3 c; float r, amp, big; u32 a, b; }; // boxes a to b, which stand together. big: the radius of the largest
    std::vector<Ball> ball; std::vector<Bunch> bunch; float fine = .35f; const City* city = 0; const Models* models = 0; // fine: how many pixels across a box must be. More where a giant city would choke the card

    // ---- memory
    int memFind(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return (int)i; return -1; }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool cached = false) { // written by the CPU, in the card's own memory where that can be reached
        Buf b = {}; b.size = size;
        VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        const VkMemoryPropertyFlags HV = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateFlagsInfo fl = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO }; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.pNext = &fl; ai.allocationSize = r.size;
        int fast = memFind(r.memoryTypeBits, HV | (cached ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)), slow = memFind(r.memoryTypeBits, HV);
        if (slow < 0) fatal("No suitable GPU memory type");
        VkResult ok = VK_ERROR_OUT_OF_DEVICE_MEMORY;
        if (fast >= 0) { ai.memoryTypeIndex = fast; ok = vkAllocateMemory(dev, &ai, 0, &b.m); }
        for (int n = 0; ok < 0; n++) { ai.memoryTypeIndex = slow; ok = vkAllocateMemory(dev, &ai, 0, &b.m); if (ok >= 0) break; if (n == 60) VKC(ok); if (!n) LOG("no memory for %.1f MB, trying again", size / 1048576.0); Sleep(50); if (fast >= 0) { ai.memoryTypeIndex = fast; ok = vkAllocateMemory(dev, &ai, 0, &b.m); } } // another program may give some back
        VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p));
        VkBufferDeviceAddressInfo a = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; a.buffer = b.b; b.at = vkGetBufferDeviceAddress(dev, &a);
        return b;
    }
    Buf makeStill(const void* data, VkDeviceSize size, VkBufferUsageFlags use) { // written once and only read by the card: always in its own memory, unless there is none left
        VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT; Buf b = {}; b.size = size; VKC(vkCreateBuffer(dev, &ci, 0, &b.b)); VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r);
        VkMemoryAllocateFlagsInfo fl = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO }; fl.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT; VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.pNext = &fl; ai.allocationSize = r.size; const int t = memFind(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (t >= 0) ai.memoryTypeIndex = t;
        if (t < 0 || vkAllocateMemory(dev, &ai, 0, &b.m) < 0) { vkDestroyBuffer(dev, b.b, 0); b = makeBuf(size, use); memcpy(b.p, data, size); return b; }
        VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); VkBufferDeviceAddressInfo a = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO }; a.buffer = b.b; b.at = vkGetBufferDeviceAddress(dev, &a);
        const VkDeviceSize part = tmin(size, (VkDeviceSize)32 << 20); Buf s = makeBuf(part, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); for (VkDeviceSize o = 0; o < size; o += part) { VkBufferCopy bc = { 0, o, tmin(part, size - o) }; memcpy(s.p, (const u8*)data + o, bc.size); once([&](VkCommandBuffer c) { vkCmdCopyBuffer(c, s.b, b.b, 1, &bc); }); } freeBuf(s); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } b = Buf(); }
    Img makeImg(VkFormat f, int w, int h, VkImageUsageFlags use, int d = 1, int layers = 1, int mips = 1, bool array = false, bool each = false) {
        Img m; m.f = f; m.w = w; m.h = h; m.d = d; m.layers = layers; m.mips = mips; m.lay = VK_IMAGE_LAYOUT_UNDEFINED; m.asp = f == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = d > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = { (u32)w, (u32)h, (u32)d }; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = use; VKC(vkCreateImage(dev, &ci, 0, &m.i));
        VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; int t = memFind(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (t < 0) fatal("No GPU memory for images"); ai.memoryTypeIndex = t; VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = d > 1 ? VK_IMAGE_VIEW_TYPE_3D : array ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = { m.asp, 0, (u32)mips, 0, (u32)layers }; VKC(vkCreateImageView(dev, &vi, 0, &m.v));
        if (each) for (int l = 0; l < layers; l++) { vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.subresourceRange = { m.asp, 0, 1, (u32)l, 1 }; VkImageView v; VKC(vkCreateImageView(dev, &vi, 0, &v)); m.lv.push_back(v); }
        return m;
    }
    void freeImg(Img& m) { if (m.i) { for (VkImageView v : m.lv) vkDestroyImageView(dev, v, 0); vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } m = Img(); }
    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkImageAspectFlags asp, u32 mip = 0, u32 mips = VK_REMAINING_MIP_LEVELS) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT; m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange = { asp, mip, mips, 0, VK_REMAINING_ARRAY_LAYERS };
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    static void to(VkCommandBuffer c, Img& m, VkImageLayout l, bool keep = true) { bar(c, m.i, keep ? m.lay : VK_IMAGE_LAYOUT_UNDEFINED, l, m.asp); m.lay = l; }
    template <class F> void once(F f) {
        VkCommandBuffer c = cb[0]; VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0));
        VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi)); f(c); VKC(vkEndCommandBuffer(c));
        VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkQueueWaitIdle(q));
    }
    void fill(Img& m, const void* data, size_t bytes) { // and its smaller copies
        Buf s = makeBuf(bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT); memcpy(s.p, data, bytes);
        once([&](VkCommandBuffer c) {
            to(c, m, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, false);
            VkBufferImageCopy bc = {}; bc.imageSubresource = { m.asp, 0, 0, (u32)m.layers }; bc.imageExtent = { (u32)m.w, (u32)m.h, (u32)m.d }; vkCmdCopyBufferToImage(c, s.b, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc);
            for (int l = 1; l < m.mips; l++) {
                bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m.asp, l - 1, 1);
                VkImageBlit b = {}; b.srcSubresource = { m.asp, (u32)l - 1, 0, (u32)m.layers }; b.dstSubresource = { m.asp, (u32)l, 0, (u32)m.layers }; b.srcOffsets[1] = { tmax(1, m.w >> (l - 1)), tmax(1, m.h >> (l - 1)), 1 }; b.dstOffsets[1] = { tmax(1, m.w >> l), tmax(1, m.h >> l), 1 };
                vkCmdBlitImage(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
            }
            if (m.mips > 1) { bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, m.asp, 0, m.mips - 1); bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, m.asp, m.mips - 1, 1); m.lay = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; }
            else to(c, m, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        freeBuf(s);
    }
    VkSampler sampler(VkFilter mag, VkFilter min, VkSamplerAddressMode a, float aniso, bool cmp = false) {
        VkSamplerCreateInfo si = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; si.magFilter = mag; si.minFilter = min; si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; si.addressModeU = si.addressModeV = si.addressModeW = a; si.maxLod = 16; si.anisotropyEnable = aniso > 1; si.maxAnisotropy = aniso; si.compareEnable = cmp; si.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; si.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
        VkSampler s; VKC(vkCreateSampler(dev, &si, 0, &s)); return s;
    }
    VkPipeline makePipe(const Pipe& d) {
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2] = {}; mi.codeSize = d.vn; mi.pCode = d.vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); if (d.fs) { mi.codeSize = d.fn; mi.pCode = d.fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1])); }
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; }
        VkVertexInputBindingDescription bd = { 0, (u32)(d.vtx == 2 ? sizeof(UiV) : sizeof(Vtx)), VK_VERTEX_INPUT_RATE_VERTEX };
        VkVertexInputAttributeDescription aw[3] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R8G8B8A8_UNORM, 12 }, { 2, 0, VK_FORMAT_R8G8B8A8_SNORM, 16 } }, au[2] = { { 0, 0, VK_FORMAT_R32G32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 8 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (d.vtx) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = d.vtx == 2 ? 2 : 3; vi.pVertexAttributeDescriptions = d.vtx == 2 ? au : aw; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.lineWidth = 1; rs.cullMode = d.cull; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo dsi = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dsi.depthTestEnable = d.depth; dsi.depthWriteEnable = d.write; dsi.depthCompareOp = d.cmp;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (d.blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = d.blend == 1 ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_ONE; ba.dstColorBlendFactor = d.blend == 1 ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; bs.attachmentCount = d.color ? 1 : 0; bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = d.color ? 1 : 0; ri.pColorAttachmentFormats = &d.color; ri.depthAttachmentFormat = d.depth ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = d.fs ? 2 : 1; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dsi; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); if (m[1]) vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    // ---- start
    void init(HWND w, HINSTANCE hi) {
        hwnd = w; HMODULE dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        PFN_vkGetInstanceProcAddr gipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr"); if (!gipa) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)gipa(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed.\nUpdate the graphics driver.");
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "megalobe"; ai.apiVersion = VK_API_VERSION_1_3; const char* ex[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ex; VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)gipa(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan12Features f12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES }; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.pNext = &f12; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2);
            if (!f13.dynamicRendering || !f13.synchronization2 || !f12.bufferDeviceAddress || !f12.scalarBlockLayout || !f2.features.samplerAnisotropy || !f2.features.shaderSampledImageArrayDynamicIndexing) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue; int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; card = p.deviceName; tick = p.limits.timestampPeriod; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver."); LOG("gpu: %s", card.c_str()); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan12Features f12 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES }; f12.bufferDeviceAddress = f12.scalarBlockLayout = VK_TRUE; VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.pNext = &f12; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkPhysicalDeviceFeatures f1 = {}; f1.samplerAnisotropy = f1.shaderSampledImageArrayDynamicIndexing = VK_TRUE; VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; di.pEnabledFeatures = &f1; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        const VkBufferUsageFlags SB = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VB = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i])); VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
            uf[i] = makeBuf(sizeof(FrameU), SB); ui_[i] = makeBuf(12 << 20, VB); uinst[i] = makeBuf(MAXI * sizeof(Inst) * 4, SB); uidx[i] = ubld[i] = Buf(); // those two in setCity
        }
        VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = FIF * 8; VKC(vkCreateQueryPool(dev, &qc, 0, &qp));
        const VkSamplerAddressMode CL = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, RP = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        sNear = sampler(VK_FILTER_NEAREST, VK_FILTER_NEAREST, CL, 1); sLin = sampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, CL, 1); sRep = sampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, RP, 1); sFar = sampler(VK_FILTER_NEAREST, VK_FILTER_LINEAR, CL, 8); sGround = sampler(VK_FILTER_NEAREST, VK_FILTER_LINEAR, RP, 16); sShadow = sampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, CL, 1, true);
        static const int CNT[12] = { 1, 3, 1, 1, 1, 1, 1, 1, 1, 1, 2, NBLOOM }; VkDescriptorSetLayoutBinding b[12] = {}; for (int i = 0; i < 12; i++) { b[i].binding = i; b[i].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[i].descriptorCount = CNT[i]; b[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT; }
        VkDescriptorSetLayoutCreateInfo li = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; li.bindingCount = 12; li.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &li, 0, &dl));
        VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 40 }; VkDescriptorPoolCreateInfo pci = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; pci.maxSets = 1; pci.poolSizeCount = 1; pci.pPoolSizes = &ps; VKC(vkCreateDescriptorPool(dev, &pci, 0, &dp));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dp; da.descriptorSetCount = 1; da.pSetLayouts = &dl; VKC(vkAllocateDescriptorSets(dev, &da, &ds));
        VkPushConstantRange pc = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push) }; VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &dl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pc; VKC(vkCreatePipelineLayout(dev, &pli, 0, &pl));
        const VkFormat HF = VK_FORMAT_R16G16B16A16_SFLOAT, UF = VK_FORMAT_R8G8B8A8_UNORM; const VkCompareOp GE = VK_COMPARE_OP_GREATER_OR_EQUAL, LE = VK_COMPARE_OP_LESS_OR_EQUAL; const VkCullModeFlags CB = VK_CULL_MODE_BACK_BIT, CF_ = VK_CULL_MODE_FRONT_BIT;
#define S(x) spv_##x, sizeof spv_##x
        LARGE_INTEGER f0, a0, a1; QueryPerformanceFrequency(&f0); QueryPerformanceCounter(&a0);
        pBox = makePipe({ S(box_vert), S(box_frag), 0, HF, true, true, GE, CB, 0 }); pBoxIn = makePipe({ S(box_vert), S(boxin_frag), 0, HF, true, true, GE, CF_, 0 }); pMesh = makePipe({ S(mesh_vert), S(mesh_frag), 1, HF, true, true, GE, 0, 0 }); pSky = makePipe({ S(full_vert), S(sky_frag), 0, HF, true, false, GE, 0, 0 });
        pShBox = makePipe({ S(boxshadow_vert), 0, 0, 0, VK_FORMAT_UNDEFINED, true, true, LE, CB, 0 }); pShMesh = makePipe({ S(mesh_vert), 0, 0, 1, VK_FORMAT_UNDEFINED, true, true, LE, 0, 0 });
        pCloud = makePipe({ S(full_vert), S(clouds_frag), 0, HF, false, false, GE, 0, 0 }); pTaa = makePipe({ S(full_vert), S(taa_frag), 0, HF, false, false, GE, 0, 0 }); pDown = makePipe({ S(full_vert), S(bloom_frag), 0, HF, false, false, GE, 0, 0 }); pUp = makePipe({ S(full_vert), S(bloom_frag), 0, HF, false, false, GE, 0, 2 });
        pPost = makePipe({ S(full_vert), S(post_frag), 0, UF, false, false, GE, 0, 0 }); pUi = makePipe({ S(ui_vert), S(ui_frag), 2, UF, false, false, GE, 0, 1 });
#undef S
        QueryPerformanceCounter(&a1); LOG("pipelines: %.0f ms", (a1.QuadPart - a0.QuadPart) * 1000.0 / f0.QuadPart);
        const VkImageUsageFlags TD_ = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        { // tiles, near and far
            Baked bk = bakeTiles(); const int rows = (TILES + 15) / 16; std::vector<u8> t((size_t)256 * rows * 16 * TD, 0);
            for (int i = 0; i < TILES; i++) for (int d = 0; d < TD; d++) for (int v = 0; v < 16; v++) memcpy(&t[((size_t)d * rows * 16 + (i >> 4) * 16 + v) * 256 + (i & 15) * 16], g_tile[i].c[d][v], 16);
            tiles = makeImg(VK_FORMAT_R8_UINT, 256, rows * 16, TD_, TD); fill(tiles, t.data(), t.size());
            const std::vector<u8>* L[3] = { &bk.a, &bk.b, &bk.c }; for (int k = 0; k < 3; k++) { far_[k] = makeImg(UF, 16, 16, TD_, 1, bk.layers, 5, true); fill(far_[k], L[k]->data(), L[k]->size()); }
        }
        { Paint p; p.build(); { Art a; a.build(); for (int l = 0; l < 3; l++) for (size_t k = 0; k < a.pg[l].c.size(); k++) p.px[(size_t)(G_ART + l) * Paint::N * Paint::N * 4 + k] = (u8)(clampf(a.pg[l].c[k], 0, 1) * 255 + .5f); } ground = makeImg(VK_FORMAT_R8G8B8A8_SRGB, Paint::N, Paint::N, TD_, 1, G_LAYERS, 8, true); fill(ground, p.px.data(), p.px.size()); }
        { // noise that repeats after 64
            const int N = 64; std::vector<u8> t(N * N * N);
            spread(N, [&](int z) { for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float s = 0, a = .55f; for (int o = 0; o < 4; o++) { int c = 4 << o; float f[3] = { x * c / (float)N, y * c / (float)N, z * c / (float)N }; int i[3]; for (int k = 0; k < 3; k++) i[k] = (int)f[k], f[k] -= i[k], f[k] = f[k] * f[k] * (3 - 2 * f[k]); float v = 0; for (int k = 0; k < 8; k++) { float w = (k & 1 ? f[0] : 1 - f[0]) * (k & 2 ? f[1] : 1 - f[1]) * (k & 4 ? f[2] : 1 - f[2]); v += w * hf((i[0] + (k & 1)) % c + c * 100, (i[1] + (k >> 1 & 1)) % c, (i[2] + (k >> 2)) % c); } s += a * v; a *= .5f; } t[((size_t)z * N + y) * N + x] = (u8)(clampf((s - .22f) * 1.65f, 0, 1) * 255); } });
            noise = makeImg(VK_FORMAT_R8_UNORM, N, N, TD_, N); fill(noise, t.data(), t.size());
        }
        shadow = makeImg(VK_FORMAT_D32_SFLOAT, SM, SM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, 1, 4, 1, true, true);
        sky = makeImg(VK_FORMAT_R8_UNORM, City::SX, City::SY, TD_, City::SZ); top = makeImg(VK_FORMAT_R16_SFLOAT, City::HX, City::HZ, TD_);
        makeSwap();
    }
    static u16 half(float f) { u32 x; memcpy(&x, &f, 4); int e = (int)(x >> 23 & 255) - 112; return e <= 0 ? 0 : (u16)(e << 10 | (x >> 13 & 1023)); }
    void setModels(const Models& m) { models = &m; verts = makeBuf(m.v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); memcpy(verts.p, m.v.data(), m.v.size() * sizeof(Vtx)); LOG("models: %d triangles", (int)m.v.size() / 3); }
    void setCity(const City& c) {
        c.lap = Laps(); VKC(vkDeviceWaitIdle(dev)); city = &c; freeBuf(boxes); freeBuf(looks); freeBuf(cells); const VkBufferUsageFlags SB = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        boxes = makeStill(c.box.data(), c.box.size() * sizeof(Box), SB); looks = makeStill(c.looks.data(), c.looks.size() * sizeof(Look), SB); cells = makeStill(c.cells.data(), c.cells.size() * 4, SB);
        for (int i = 0; i < FIF; i++) { freeBuf(uidx[i]); freeBuf(ubld[i]); uidx[i] = makeBuf(tmin(c.box.size() * 5 + 64, (size_t)8000000) * 4, SB); ubld[i] = makeBuf((c.bld.size() + 16) * sizeof(BldU), SB); } fine = .35f;
        if (sky.w != City::SX || sky.d != City::SZ) { const VkImageUsageFlags TD_ = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT; freeImg(sky); freeImg(top); sky = makeImg(VK_FORMAT_R8_UNORM, City::SX, City::SY, TD_, City::SZ); top = makeImg(VK_FORMAT_R16_SFLOAT, City::HX, City::HZ, TD_); } // a city of another size
        fill(sky, c.sky.data(), c.sky.size()); std::vector<u16> t(c.top.size()); for (size_t i = 0; i < t.size(); i++) t[i] = half(c.top[i]); fill(top, t.data(), t.size() * 2);
        freeBuf(pending[0]); freeBuf(pending[1]); c.lap("card"); balls(c, ball, bunch);
        c.lap("bunches"); LOG("      ms: %s", c.lap.s.c_str()); LOG("      card: %d boxes in %d bunches, %.0f MB", (int)ball.size(), (int)bunch.size(), (boxes.size + looks.size + 2 * (uidx[0].size + ubld[0].size)) / 1048576.0); fresh = true; writeSet();
    }
    // ---- the endless downtown: the next piece is copied to the card by another thread while this one is still being drawn
    struct Ready { Buf boxes = {}, looks = {}, cells = {}, skyS = {}, topS = {}, uidx[FIF] = {}, ubld[FIF] = {}; std::vector<Ball> ball; std::vector<Bunch> bunch; };
    std::vector<std::pair<u64, Buf>> trash; Buf pending[2] = {}; // trash: from which frame on nobody reads it any more
    void toss(Buf& b) { if (b.b) trash.push_back({ frames + FIF + 1, b }); b = Buf(); }
    void drop(Ready& r) { freeBuf(r.boxes); freeBuf(r.looks); freeBuf(r.cells); freeBuf(r.skyS); freeBuf(r.topS); for (int i = 0; i < FIF; i++) freeBuf(r.uidx[i]), freeBuf(r.ubld[i]); }
    // asking the card for memory holds up the picture for some 40 ms, so the buffers of earlier pieces are used again
    std::mutex sparing; std::vector<Buf> spare; static const VkBufferUsageFlags ANY_ = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    Buf getBuf(size_t n) { { std::lock_guard<std::mutex> l(sparing); int best = -1; for (int i = 0; i < (int)spare.size(); i++) if (spare[i].size >= n && spare[i].size < 3 * n + 65536 && (best < 0 || spare[i].size < spare[best].size)) best = i; if (best >= 0) { Buf b = spare[best]; spare.erase(spare.begin() + best); return b; } } return makeBuf(n + n / 4 + 256, ANY_); }
    void keepBuf(Buf& b) { if (b.b) { std::lock_guard<std::mutex> l(sparing); if (b.p && spare.size() < 40) spare.push_back(b), b = Buf(); } freeBuf(b); }
    void warm(const City& c) { Ready r[2]; for (Ready& q : r) prepare(c, q); for (Ready& q : r) { for (Buf* b : { &q.boxes, &q.looks, &q.cells, &q.skyS, &q.topS }) keepBuf(*b); for (int i = 0; i < FIF; i++) keepBuf(q.uidx[i]), keepBuf(q.ubld[i]); } }
    void cool(Ready& r) { VKC(vkDeviceWaitIdle(dev)); drop(r); for (auto& t : trash) freeBuf(t.second); trash.clear(); for (Buf& b : spare) freeBuf(b); spare.clear(); }
    void prepare(const City& c, Ready& r) {
        drop(r); auto put_ = [&](const void* p, size_t n, VkBufferUsageFlags) { Buf b = getBuf(n); memcpy(b.p, p, n); return b; }; const VkBufferUsageFlags SB = 0, TS = 0;
        r.boxes = put_(c.box.data(), c.box.size() * sizeof(Box), SB); r.looks = put_(c.looks.data(), c.looks.size() * sizeof(Look), SB); r.cells = put_(c.cells.data(), c.cells.size() * 4, SB); r.skyS = put_(c.sky.data(), c.sky.size(), TS);
        std::vector<u16> t(c.top.size()); for (size_t i = 0; i < t.size(); i++) t[i] = half(c.top[i]); r.topS = put_(t.data(), t.size() * 2, TS);
        for (int i = 0; i < FIF; i++) r.uidx[i] = getBuf(tmin(c.box.size() * 5 + 64, (size_t)8000000) * 4), r.ubld[i] = getBuf((c.bld.size() + 16) * sizeof(BldU));
        balls(c, r.ball, r.bunch);
    }
    void adopt(Ready& r, vec3 d) { // between two frames
        auto take = [&](Buf& a, Buf& b) { toss(a); a = b; b = Buf(); };
        take(boxes, r.boxes); take(looks, r.looks); take(cells, r.cells); take(pending[0], r.skyS); take(pending[1], r.topS); for (int i = 0; i < FIF; i++) take(uidx[i], r.uidx[i]), take(ubld[i], r.ubld[i]);
        ball.swap(r.ball); bunch.swap(r.bunch); pcam -= d;
    }
    void sendPending(VkCommandBuffer c) {
        for (int k = 0; k < 2; k++) if (pending[k].b) {
            Img& m = k ? top : sky; to(c, m, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL); VkBufferImageCopy bc = {}; bc.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bc.imageExtent = { (u32)m.w, (u32)m.h, (u32)m.d };
            vkCmdCopyBufferToImage(c, pending[k].b, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc); to(c, m, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL); toss(pending[k]);
        }
    }
    static void balls(const City& c, std::vector<Ball>& ball, std::vector<Bunch>& bunch) {
        ball.resize(c.box.size()); City::chunks(ball.size(), [&](size_t i) { const Box& b = c.box[i]; Ball& o = ball[i]; o.h = V(b.sx * VX / 2, b.sy * VX / 2, b.sz * VX / 2); o.c = V(b.x0 * VX, b.y0 * VX, b.z0 * VX) + o.h; o.r = len(o.h); o.amp = c.bld[b.bld].amp * 1.75f; o.lean = 0; });
        bunch.clear(); for (size_t i = 0; i < ball.size();) { // up to 64 that follow each other, as long as they are close: whatever was built together is
            Bunch g; g.a = (u32)i; vec3 lo = ball[i].c - ball[i].h, hi = ball[i].c + ball[i].h; g.amp = ball[i].amp; g.big = ball[i].r; size_t k = i + 1;
            for (; k < ball.size() && k < i + 64 && g.big < 2000; k++) { const Ball& o = ball[k]; if (o.r > 2000) break; const vec3 a = o.c - o.h, b = o.c + o.h, l = V(tmin(lo.x, a.x), tmin(lo.y, a.y), tmin(lo.z, a.z)), h = V(tmax(hi.x, b.x), tmax(hi.y, b.y), tmax(hi.z, b.z)); if (len(h - l) > 600 && len(h - l) > 3 * g.big) break; lo = l; hi = h; g.amp = tmax(g.amp, o.amp); g.big = tmax(g.big, o.r); }
            g.b = (u32)k; g.c = (lo + hi) * .5f; g.r = len(hi - lo) * .5f; bunch.push_back(g); i = k;
        }
    }
    void writeSet() {
        if (!scene.i || !boxes.b) return;
        VkDescriptorImageInfo ii[32]; VkWriteDescriptorSet w[12] = {}; int n = 0, k = 0; const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        auto one = [&](std::initializer_list<const Img*> l, VkSampler s) { w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[k].dstSet = ds; w[k].dstBinding = k; w[k].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w[k].pImageInfo = &ii[n]; w[k].descriptorCount = (u32)l.size(); for (const Img* m : l) ii[n++] = { s, m->v, RO }; k++; };
        one({ &tiles }, sNear); one({ &far_[0], &far_[1], &far_[2] }, sFar); one({ &ground }, sGround); one({ &sky }, sLin); one({ &noise }, sRep); one({ &top }, sNear); one({ &shadow }, sShadow); one({ &scene }, sNear); one({ &depth }, sNear); one({ &cloud }, sLin); one({ &hist[0], &hist[1] }, sLin); one({ &bloom[0], &bloom[1], &bloom[2], &bloom[3], &bloom[4], &bloom[5] }, sLin);
        vkUpdateDescriptorSets(dev, k, w, 0, 0);
    }
    bool makeSwap() { // false while minimized
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; } if (!e.width || !e.height) { dirty = true; return false; }
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0]; for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data()); for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i];
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns;
        for (VkSemaphore s : semDone) semOld.push_back(s); semDone.clear(); vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        W = e.width; H = e.height; RW = tmax(64, (int)(W * scale) & ~1); RH = tmax(64, (int)(H * scale) & ~1);
        for (Img* x : { &scene, &depth, &cloud, &hist[0], &hist[1], &final_ }) freeImg(*x); for (Img& x : bloom) freeImg(x); freeBuf(readback);
        const VkFormat HF = VK_FORMAT_R16G16B16A16_SFLOAT; const VkImageUsageFlags CS = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        scene = makeImg(HF, RW, RH, CS); depth = makeImg(VK_FORMAT_D32_SFLOAT, RW, RH, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT); cloud = makeImg(HF, RW / 2, RH / 2, CS); hist[0] = makeImg(HF, RW, RH, CS); hist[1] = makeImg(HF, RW, RH, CS); for (int i = 0; i < NBLOOM; i++) bloom[i] = makeImg(HF, tmax(1, RW >> (i + 1)), tmax(1, RH >> (i + 1)), CS); final_ = makeImg(VK_FORMAT_R8G8B8A8_UNORM, W, H, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true); dirty = false; fresh = true; writeSet(); LOG("picture %dx%d, drawn at %dx%d", W, H, RW, RH); return true;
    }
    void setScale(float s) { if (s != scale) { scale = s; dirty = true; } }

    // ---- a frame
    static void setv(float* o, vec3 a, float w) { o[0] = a.x; o[1] = a.y; o[2] = a.z; o[3] = w; }
    void beginPass(VkCommandBuffer c, VkImageView col, VkImageView dep, int w, int h, bool clearC, bool clearD, float clear) {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = col; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = clearC ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.imageView = dep; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = clearD ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = clear;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)w, (u32)h }; ri.layerCount = 1; ri.colorAttachmentCount = col ? 1 : 0; ri.pColorAttachments = &ca; ri.pDepthAttachment = dep ? &da : 0; vkCmdBeginRendering(c, &ri);
        VkRect2D sr = { { 0, 0 }, { (u32)w, (u32)h } }; vkCmdSetScissor(c, 0, 1, &sr); VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp);
    }
    void draw(FrameDesc& f) {
        if (dirty && !makeSwap()) { Sleep(20); return; }
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull));
        for (size_t i = 0; i < trash.size();) if (frames >= trash[i].first) keepBuf(trash[i].second), trash.erase(trash.begin() + i); else i++;
        if (frames >= FIF) { u64 t[7]; if (vkGetQueryPoolResults(dev, qp, fr * 8, 7, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) for (int i = 0; i < 6; i++) gpu[i] = (t[i + 1] - t[i]) * tick * 1e-6f; }
        u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        FrameU& u = f.u_; const float aspect = RW / (float)RH, ty = tanf(f.fov / 2), tx = ty * aspect;
        { // camera
            auto proj = [&](float* m, float jx, float jy) { const float *rr = &f.r.x, *uu = &f.u.x, *ff = &f.f.x; for (int k = 0; k < 3; k++) { m[k * 4] = rr[k] / tx + ff[k] * jx; m[k * 4 + 1] = -uu[k] / ty + ff[k] * jy; m[k * 4 + 2] = 0; m[k * 4 + 3] = ff[k]; } m[12] = m[13] = m[15] = 0; m[14] = .1f; };
            float plain[16]; proj(plain, 0, 0); const bool cut = fresh || f.cut || !f.smooth; auto halton = [](int i, int b) { float f_ = 1, r_ = 0; for (; i > 0; i /= b) f_ /= b, r_ += f_ * (i % b); return r_; }; const int h = (int)(frames % 8) + 1;
            proj(u.vp, f.smooth ? (halton(h, 2) - .5f) * 2 / RW : 0, f.smooth ? (halton(h, 3) - .5f) * 2 / RH : 0); memcpy(u.pvp, cut ? plain : pvp, 64); setv(u.dcam, cut ? V(0, 0, 0) : f.cam - pcam, (float)(frames % 4096)); memcpy(pvp, plain, 64); pcam = f.cam;
            u.cam[0] = f.cam.x; u.cam[1] = f.cam.y; u.cam[2] = f.cam.z; setv(u.R, f.r, tx); setv(u.U, f.u, ty); setv(u.F, f.f, 2 * ty / RH); u.res[0] = (float)RW; u.res[1] = (float)RH;
        }
        const vec3 L = V(u.sun[0], u.sun[1], u.sun[2]), lr = norm(cross(fabsf(L.y) > .99f ? V(1, 0, 0) : UP, L)), lu = cross(L, lr); static const float RAD[4] = { 45, 240, 1200, 6500 }; vec3 sc_[4];
        for (int k = 0; k < 4; k++) { // shadow maps, moving in steps of whole dots
            const float R = RAD[k], tex = 2 * R / SM; const vec3 c = f.cam + f.f * (k == 3 ? 1500.f : R * .72f); const double px = (double)lr.x * c.x + (double)lr.y * c.y + (double)lr.z * c.z, py = (double)lu.x * c.x + (double)lu.y * c.y + (double)lu.z * c.z; const float ax = (float)(floor(px / tex) * tex - dot(lr, f.cam)), ay = (float)(floor(py / tex) * tex - dot(lu, f.cam)), az = dot(L, f.cam);
            float* m = u.sm[k]; const float Z = tmax(tmax(22000.f, 2.2f * TOP_H), 3.3f * tmax(CITY_X, CITY_Z)); u.hall[2] = 2.0e-5f * 22000 / Z; for (int i = 0; i < 3; i++) { m[i * 4] = (&lr.x)[i] / R; m[i * 4 + 1] = (&lu.x)[i] / R; m[i * 4 + 2] = -(&L.x)[i] / Z; m[i * 4 + 3] = 0; } m[12] = -ax / R; m[13] = -ay / R; m[14] = .5f; m[15] = 1; u.smr[k] = R; sc_[k] = V(ax, ay, az);
        }
        memcpy(uf[fr].p, &u, sizeof u); memcpy(ubld[fr].p, f.bld.data(), tmin(f.bld.size() * sizeof(BldU), (size_t)ubld[fr].size));
        // ---- which boxes, near ones first
        static std::vector<u64> key; key.clear(); static std::vector<u32> inside; inside.clear(); u32* ix = (u32*)uidx[fr].p; u32 ni = 0; const float kx = sqrtf(1 + tx * tx), ky = sqrtf(1 + ty * ty), pix = 2 * ty / RH;
        const u32 most = (u32)(uidx[fr].size / 4); const float wd = city->wind;
        for (const Bunch& g : bunch) {
          { const vec3 d = g.c - f.cam; const float R = g.r + g.amp * wd, z = dot(d, f.f); if (z < -R || fabsf(dot(d, f.r)) - tmax(z, 0.f) * tx > R * kx || fabsf(dot(d, f.u)) - tmax(z, 0.f) * ty > R * ky || g.big < (z - g.r) * pix * fine) continue; if (u.hall[3] > 0 && g.big < 2000 && d.x * d.x + d.z * d.z > (u.hall[3] + R) * (u.hall[3] + R)) continue; }
          for (u32 i = g.a; i < g.b; i++) {
            Ball& b = ball[i]; b.lean = b.amp * wd; const vec3 d = b.c - f.cam; const float R = b.r + b.lean, z = dot(d, f.f); if (z < -R) continue; if (fabsf(dot(d, f.r)) - tmax(z, 0.f) * tx > R * kx || fabsf(dot(d, f.u)) - tmax(z, 0.f) * ty > R * ky) continue; if (b.r < z * pix * fine) continue;
            vec3 e = V(tmax(0.f, fabsf(d.x) - b.h.x), tmax(0.f, fabsf(d.y) - b.h.y), tmax(0.f, fabsf(d.z) - b.h.z)); float dist = len(e);
            if (dist < 1 + b.lean) { const vec3 o = city->off(city->box[i].bld, f.cam.y); e = V(fabsf(d.x + o.x) - b.h.x, fabsf(d.y) - b.h.y, fabsf(d.z + o.z) - b.h.z); if (e.x < .5f && e.y < .5f && e.z < .5f) { if (city->box[i].kind != K_EARTH || f.cam.y < .3f) { inside.push_back((u32)i); continue; } } }
            if (city->box[i].kind == K_EARTH) dist = 1e6f; u32 q32; memcpy(&q32, &dist, 4); key.push_back((u64)q32 << 32 | i);
          }
        }
        if (key.size() > most - 16) key.resize(most - 16);
        if (key.size() < 60000) { std::sort(key.begin(), key.end()); for (u64 k : key) ix[ni++] = (u32)k; }
        else { // near enough in order: by the first bits of how far it is
            static std::vector<u32> cnt; cnt.assign(1 << 17, 0); auto slot = [](u64 k) { return tmin((u32)(k >> 46), (1u << 17) - 2) + 1; }; for (u64 k : key) cnt[slot(k)]++; for (size_t i = 1; i < cnt.size(); i++) cnt[i] += cnt[i - 1]; for (u64 k : key) ix[cnt[slot(k) - 1]++] = (u32)k; ni = (u32)key.size();
        }
        if (key.size() > 700000) fine = tmin(2.f, fine * 1.06f); else if (key.size() < 450000) fine = tmax(.35f, fine / 1.03f);
        const u32 nMain = ni; for (u32 k : inside) ix[ni++] = k; const u32 nIn = ni - nMain; u32 shFirst[4], shCount[4]; drawn = (int)nMain;
        for (int k = 0; k < 4; k++) { shFirst[k] = ni; const float R = RAD[k], tex = 2 * R / SM; if (f.shadows && L.y > .01f) for (const Bunch& g : bunch) { if (g.big < tex * .8f) continue; { const vec3 d = g.c - f.cam; const float q_ = R + g.r + g.amp * wd; if (fabsf(dot(d, lr) - sc_[k].x) > q_ || fabsf(dot(d, lu) - sc_[k].y) > q_) continue; } for (u32 i = g.a; i < g.b && ni < most; i++) { Ball& b = ball[i]; if (b.r < tex * .8f) continue; b.lean = b.amp * wd; const u32 kd = city->box[i].kind; if (kd == K_EARTH || kd == K_SLAB) continue; const vec3 d = b.c - f.cam; if (fabsf(dot(d, lr) - sc_[k].x) > R + b.r + b.lean || fabsf(dot(d, lu) - sc_[k].y) > R + b.r + b.lean) continue; ix[ni++] = i; } } shCount[k] = ni - shFirst[k]; }
        // ---- which models, sorted by kind and size. Five lists: the picture and the shadows
        struct Grp { u32 first, n; }; static Grp grp[5][MESHES][LODS]; memset(grp, 0, sizeof grp); static std::vector<u32> where[5]; Inst* io = (Inst*)uinst[fr].p; u32 no = 0;
        int held = 0; for (int p = 0; p < 4; p++) { // the furthest shadow map does without
            where[p].assign(f.draw.size(), ~0u); if (p && !(f.shadows && L.y > .01f)) continue;
            for (size_t i = 0; i < f.draw.size(); i++) {
                const Draw& d = f.draw[i]; const vec3 c = V(d.i.p[0], d.i.p[1], d.i.p[2]); const float R = models->reach[d.mesh] * d.i.r[2] + 1, dist = len(c); int lod;
                if (!p) { const float z = dot(c, f.f); if (z < -R || fabsf(dot(c, f.r)) - tmax(z, 0.f) * tx > R * kx || fabsf(dot(c, f.u)) - tmax(z, 0.f) * ty > R * ky) continue; const float s = R / tmax(dist, .1f) / pix; if (s < .6f) continue; lod = s > 110 ? 0 : s > 38 ? 1 : 2; }
                else { const float Q = RAD[p - 1]; if (d.mesh == M_PINPOST || d.mesh == M_RING ||d.i.r[2] <= 0 || fabsf(dot(c, lr) - sc_[p - 1].x) > Q + R || fabsf(dot(c, lu) - sc_[p - 1].y) > Q + R || (p == 3 && R < 2)) continue; lod = p == 1 ? 1 : 2; }
                if (held >= MAXI * 4) break; // a giant city has more than fit: shadows go first
                held++; where[p][i] = d.mesh * LODS + lod; grp[p][d.mesh][lod].n++;
            }
            for (int m = 0; m < MESHES; m++) for (int l = 0; l < LODS; l++) grp[p][m][l].first = no, no += grp[p][m][l].n;
            if (no > MAXI * 4) fatal("too many models: %u", no); static u32 at[MESHES * LODS]; for (int m = 0; m < MESHES * LODS; m++) at[m] = grp[p][m / LODS][m % LODS].first; for (size_t i = 0; i < f.draw.size(); i++) if (where[p][i] != ~0u) io[at[where[p][i]]++] = f.draw[i].i;
        }
        u32 nu = (u32)tmin(f.ui.size(), (size_t)(ui_[fr].size / sizeof(UiV)) / 3 * 3); if (nu) memcpy(ui_[fr].p, f.ui.data(), nu * sizeof(UiV));

        VKC(vkResetFences(dev, 1, &fence[fr])); VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi)); vkCmdResetQueryPool(c, qp, fr * 8, 8); int nq = 0; auto stamp = [&] { vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, fr * 8 + nq++); }; stamp(); sendPending(c);
        Push P = { uf[fr].at, boxes.at, looks.at, ubld[fr].at, uidx[fr].at, uinst[fr].at, cells.at, { -1, 0, 0, 0 } }; const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; auto push = [&](float a, float b = 0, float d = 0, float e = 0) { P.m[0] = a; P.m[1] = b; P.m[2] = d; P.m[3] = e; vkCmdPushConstants(c, pl, VF, 0, sizeof P, &P); }; auto pipe = [&](VkPipeline p) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); };
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &ds, 0, 0); VkDeviceSize zero = 0; vkCmdBindVertexBuffers(c, 0, 1, &verts.b, &zero); const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        auto meshes = [&](int p) { for (int m = 0; m < MESHES; m++) for (int l = 0; l < LODS; l++) if (grp[p][m][l].n) vkCmdDraw(c, models->at[m][l].count, grp[p][m][l].n, models->at[m][l].first, grp[p][m][l].first); };
        to(c, shadow, DA, false); for (int k = 0; k < 4; k++) { beginPass(c, 0, shadow.lv[k], SM, SM, false, true, 1); push((float)k); if (shCount[k]) { pipe(pShBox); vkCmdDraw(c, 36, shCount[k], 0, shFirst[k]); } if (k < 3) { pipe(pShMesh); meshes(k + 1); } vkCmdEndRendering(c); } to(c, shadow, RO); stamp();
        to(c, scene, CA, false); to(c, depth, DA, false); beginPass(c, scene.v, depth.v, RW, RH, false, true, 0); push(-1);
        if (nIn) { pipe(pBoxIn); vkCmdDraw(c, 36, nIn, 0, nMain); } pipe(pMesh); meshes(0); pipe(pBox); vkCmdDraw(c, 36, nMain, 0, 0); pipe(pSky); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); to(c, scene, RO); to(c, depth, RO); stamp();
        to(c, cloud, CA, false); beginPass(c, cloud.v, 0, RW / 2, RH / 2, false, false, 0); pipe(pCloud); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); to(c, cloud, RO); stamp();
        const int hw = (int)(frames & 1); if (hist[1 - hw].lay != RO) to(c, hist[1 - hw], RO, false); to(c, hist[hw], CA, false); beginPass(c, hist[hw].v, 0, RW, RH, false, false, 0); pipe(pTaa); push((float)(1 - hw), fresh || f.cut || !f.smooth ? 0.f : 1.f); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); to(c, hist[hw], RO); stamp(); fresh = false;
        for (int i = 0; i < NBLOOM; i++) { to(c, bloom[i], CA, false); beginPass(c, bloom[i].v, 0, bloom[i].w, bloom[i].h, false, false, 0); pipe(pDown); push((float)(i - 1), 0, (float)hw); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); to(c, bloom[i], RO); }
        for (int i = NBLOOM - 2; i >= 0; i--) { to(c, bloom[i], CA); beginPass(c, bloom[i].v, 0, bloom[i].w, bloom[i].h, false, false, 0); pipe(pUp); push((float)(i + 1), 1, (float)hw); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); to(c, bloom[i], RO); } stamp();
        to(c, final_, CA, false); beginPass(c, final_.v, 0, W, H, false, false, 0); pipe(pPost); push((float)hw); vkCmdDraw(c, 3, 1, 0, 0); if (nu) { pipe(pUi); push((float)W, (float)H); vkCmdBindVertexBuffers(c, 0, 1, &ui_[fr].b, &zero); vkCmdDraw(c, nu, 1, 0, 0); } vkCmdEndRendering(c); to(c, final_, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL); stamp();
        const bool shot = !shotPath.empty(); if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bc.imageExtent = { (u32)W, (u32)H, 1 }; vkCmdCopyImageToBuffer(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_ASPECT_COLOR_BIT); VkImageBlit bl = {}; bl.srcSubresource = bl.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 }; bl.srcOffsets[1] = bl.dstOffsets[1] = { W, H, 1 }; vkCmdBlitImage(c, final_.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_NEAREST); bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_ASPECT_COLOR_BIT); VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); writePng(shotPath.c_str()); shotPath.clear(); }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r); fr = (fr + 1) % FIF; frames++;
    }
    void writePng(const char* path) { // PNG with stored (uncompressed) blocks
        std::vector<u8> raw; raw.reserve((size_t)(W * 3 + 1) * H); for (int y = 0; y < H; y++) { raw.push_back(0); for (int x = 0; x < W; x++) { const u8* s = readback.p + (y * W + x) * 4; raw.insert(raw.end(), s, s + 3); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        std::vector<u8> z = { 0x78, 1 }; size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); u8 h[5] = { (u8)(at + n == raw.size()), (u8)n, (u8)(n >> 8), (u8)~n, (u8)(~n >> 8) }; z.insert(z.end(), h, h + 5); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8))); FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); u32 c = ~0u; for (int i = 0; i < 4; i++) c = tab[(c ^ (u8)t[i]) & 255] ^ (c >> 8); for (u8 x : d) c = tab[(c ^ x) & 255] ^ (c >> 8); fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); be(~c); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { 0, 0, (u8)(W >> 8), (u8)W, 0, 0, (u8)(H >> 8), (u8)H, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f);
    }
    void shutdown() { if (dev) vkDeviceWaitIdle(dev); } // Windows takes the rest back
};
