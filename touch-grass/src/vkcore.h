// Vulkan core: function loading (vulkan-1.dll at run time), the device, and small helpers for buffers, images,
// textures and pipelines. Everything frame-related lives in rgraph.h (the render graph) and main.cpp.
#pragma once

#define VK_INST(X) \
  X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceQueueFamilyProperties) \
  X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
  X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR) \
  X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) \
  X(vkGetPhysicalDeviceFormatProperties) X(vkCreateWin32SurfaceKHR) X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define VK_DEV(X) \
  X(vkGetDeviceQueue) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) \
  X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) \
  X(vkBindImageMemory) X(vkFreeMemory) X(vkCreateRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) \
  X(vkCreateCommandPool) X(vkAllocateCommandBuffers) X(vkFreeCommandBuffers) X(vkCreateSemaphore) X(vkDestroySemaphore) \
  X(vkCreateFence) X(vkWaitForFences) X(vkResetFences) X(vkAcquireNextImageKHR) X(vkBeginCommandBuffer) \
  X(vkEndCommandBuffer) X(vkResetCommandBuffer) X(vkCmdBeginRenderPass) X(vkCmdEndRenderPass) X(vkCmdBindPipeline) \
  X(vkCmdBindVertexBuffers) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdPushConstants) X(vkCmdDraw) \
  X(vkQueueSubmit) X(vkQueuePresentKHR) X(vkQueueWaitIdle) X(vkDeviceWaitIdle) X(vkCreateBuffer) X(vkDestroyBuffer) \
  X(vkGetBufferMemoryRequirements) X(vkAllocateMemory) X(vkBindBufferMemory) X(vkMapMemory) \
  X(vkCreateDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) \
  X(vkResetDescriptorPool) X(vkCmdBindDescriptorSets) X(vkCreateSampler) X(vkCmdPipelineBarrier) X(vkCmdCopyBufferToImage) \
  X(vkCreateQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults) X(vkCmdCopyImageToBuffer)

static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr;
static PFN_vkCreateInstance vkCreateInstance;
#define VKDECL(f) static PFN_##f f;
VK_INST(VKDECL)
VK_DEV(VKDECL)

static void fatal(const char* m) { MessageBoxA(0, m, "touch grass", MB_ICONERROR); ExitProcess(1); }
#define VKC(x) do { if ((x) != VK_SUCCESS) fatal("Vulkan call failed: " #x); } while (0)

struct VkCore {
  VkInstance inst; VkSurfaceKHR surf; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf;
  VkPhysicalDeviceMemoryProperties mp; VkPhysicalDeviceProperties props;
  VkCommandPool pool;
  VkSampleCountFlagBits msaa = VK_SAMPLE_COUNT_1_BIT;
  VkSampleCountFlags msaaOk = 0;   // the counts the scene can use (msaa cvar picks among them, video.h)
  bool aniso = false; float maxAniso = 1;
  bool timestamps = false; float tsPeriod = 1;
};
static VkCore V;

struct Tex { VkImage img = 0; VkDeviceMemory mem = 0; VkImageView view = 0; };

static u32 memType(u32 bits, VkMemoryPropertyFlags want) {
  for (u32 i = 0; i < V.mp.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (V.mp.memoryTypes[i].propertyFlags & want) == want) return i;
  fatal("no suitable Vulkan memory type");
  return 0;
}
static bool formatHas(VkFormat f, VkFormatFeatureFlags want) {
  VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(V.pd, f, &fp);
  return (fp.optimalTilingFeatures & want) == want;
}
static VkShaderModule shaderModule(const u32* code, size_t bytes) {
  VkShaderModuleCreateInfo ci = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  ci.codeSize = bytes; ci.pCode = code;
  VkShaderModule m; VKC(vkCreateShaderModule(V.dev, &ci, 0, &m));
  return m;
}
static void makeBuffer(VkDeviceSize size, VkBufferUsageFlags use, VkMemoryPropertyFlags props, VkBuffer* b, VkDeviceMemory* m) {
  VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bi.size = size; bi.usage = use;
  VKC(vkCreateBuffer(V.dev, &bi, 0, b));
  VkMemoryRequirements mr; vkGetBufferMemoryRequirements(V.dev, *b, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, props);
  VKC(vkAllocateMemory(V.dev, &ai, 0, m));
  VKC(vkBindBufferMemory(V.dev, *b, *m, 0));
}
static VkDeviceSize makeImage(VkFormat fmt, u32 w, u32 h, u32 mips, u32 layers, VkSampleCountFlagBits samples, VkImageUsageFlags use,
                              VkImage* img, VkDeviceMemory* mem) {
  VkImageCreateInfo ii = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_2D; ii.format = fmt; ii.extent = {w, h, 1}; ii.mipLevels = mips; ii.arrayLayers = layers;
  ii.samples = samples; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = use; ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VKC(vkCreateImage(V.dev, &ii, 0, img));
  VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, *img, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(V.dev, &ai, 0, mem));
  VKC(vkBindImageMemory(V.dev, *img, *mem, 0));
  return mr.size;
}
static bool isDepthFormat(VkFormat f) { return f == VK_FORMAT_D32_SFLOAT || f == VK_FORMAT_D16_UNORM || f == VK_FORMAT_D24_UNORM_S8_UINT || f == VK_FORMAT_D32_SFLOAT_S8_UINT; }
static VkImageView makeView(VkImage img, VkFormat fmt, VkImageViewType vt, u32 mips, u32 layers) {
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = img; vi.viewType = vt; vi.format = fmt;
  vi.subresourceRange = {(VkImageAspectFlags)(isDepthFormat(fmt) ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, mips, 0, layers};
  VkImageView v; VKC(vkCreateImageView(V.dev, &vi, 0, &v));
  return v;
}

// Uploads a texture: levels[m] holds mip m of every layer, layer after layer.
static void uploadTex(Tex& t, VkFormat fmt, u32 w, u32 h, u32 layers, const std::vector<std::vector<u8>>& levels) {
  u32 mips = (u32)levels.size();
  makeImage(fmt, w, h, mips, layers, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, &t.img, &t.mem);
  size_t total = 0; for (auto& l : levels) total += l.size();
  VkBuffer sb; VkDeviceMemory sm;
  makeBuffer(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &sb, &sm);
  u8* map; VKC(vkMapMemory(V.dev, sm, 0, VK_WHOLE_SIZE, 0, (void**)&map));
  std::vector<VkBufferImageCopy> cp;
  size_t off = 0;
  for (u32 m = 0; m < mips; m++) {
    memcpy(map + off, levels[m].data(), levels[m].size());
    VkBufferImageCopy c = {};
    c.bufferOffset = off;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, m, 0, layers};
    c.imageExtent = {tmax(1u, w >> m), tmax(1u, h >> m), 1};
    cp.push_back(c);
    off += levels[m].size();
  }
  VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  cai.commandPool = V.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
  VkCommandBuffer cb; VKC(vkAllocateCommandBuffers(V.dev, &cai, &cb));
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VKC(vkBeginCommandBuffer(cb, &bi));
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = t.img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, 0, layers};
  b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
  vkCmdCopyBufferToImage(cb, sb, t.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, (u32)cp.size(), cp.data());
  b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b);
  VKC(vkEndCommandBuffer(cb));
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(V.q, 1, &si, 0));
  vkQueueWaitIdle(V.q);
  vkFreeCommandBuffers(V.dev, V.pool, 1, &cb);
  vkDestroyBuffer(V.dev, sb, 0); vkFreeMemory(V.dev, sm, 0);
  t.view = makeView(t.img, fmt, layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, mips, layers);
}
// A 3D texture (one mip), uploaded once.
static void uploadTex3D(Tex& t, VkFormat fmt, u32 w, u32 h, u32 d, const std::vector<u8>& data) {
  VkImageCreateInfo ii = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_3D; ii.format = fmt; ii.extent = {w, h, d}; ii.mipLevels = 1; ii.arrayLayers = 1;
  ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL;
  ii.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VKC(vkCreateImage(V.dev, &ii, 0, &t.img));
  VkMemoryRequirements mr; vkGetImageMemoryRequirements(V.dev, t.img, &mr);
  VkMemoryAllocateInfo ai = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
  ai.allocationSize = mr.size; ai.memoryTypeIndex = memType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
  VKC(vkAllocateMemory(V.dev, &ai, 0, &t.mem));
  VKC(vkBindImageMemory(V.dev, t.img, t.mem, 0));
  VkBuffer sb; VkDeviceMemory sm;
  makeBuffer(data.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, &sb, &sm);
  u8* map; VKC(vkMapMemory(V.dev, sm, 0, VK_WHOLE_SIZE, 0, (void**)&map));
  memcpy(map, data.data(), data.size());
  VkCommandBufferAllocateInfo cai = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
  cai.commandPool = V.pool; cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cai.commandBufferCount = 1;
  VkCommandBuffer cb; VKC(vkAllocateCommandBuffers(V.dev, &cai, &cb));
  VkCommandBufferBeginInfo bi = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
  bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  VKC(vkBeginCommandBuffer(cb, &bi));
  VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = t.img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
  VkBufferImageCopy c = {};
  c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
  c.imageExtent = {w, h, d};
  vkCmdCopyBufferToImage(cb, sb, t.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
  b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
  vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b);
  VKC(vkEndCommandBuffer(cb));
  VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO};
  si.commandBufferCount = 1; si.pCommandBuffers = &cb;
  VKC(vkQueueSubmit(V.q, 1, &si, 0));
  vkQueueWaitIdle(V.q);
  vkFreeCommandBuffers(V.dev, V.pool, 1, &cb);
  vkDestroyBuffer(V.dev, sb, 0); vkFreeMemory(V.dev, sm, 0);
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = t.img; vi.viewType = VK_IMAGE_VIEW_TYPE_3D; vi.format = fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VKC(vkCreateImageView(V.dev, &vi, 0, &t.view));
}
// A view of one layer (or all) of a 2D array image.
static VkImageView makeLayerView(VkImage img, VkFormat fmt, u32 base, u32 count, bool array) {
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = img; vi.viewType = array ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = fmt;
  vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, base, count};
  VkImageView v; VKC(vkCreateImageView(V.dev, &vi, 0, &v));
  return v;
}

// Graphics pipeline for a render pass "shape" (see rgCompatPass in rgraph.h). Vertex input is only used by the UI
// (UIV, from console.h).
struct PipeOpt {
  bool uiVerts = false, depthTest = false, depthWrite = false, blend = false, a2c = false, strip = false;
  VkCullModeFlags cull = VK_CULL_MODE_NONE;
  VkRenderPass rp = 0; VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT; VkPipelineLayout layout = 0; int colors = 1;
};
static VkPipeline makePipeline(const u32* vs, size_t vsz, const u32* fs, size_t fsz, const PipeOpt& o) {
  VkShaderModule vm = shaderModule(vs, vsz), fm = shaderModule(fs, fsz);
  VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
  st[0].stage = VK_SHADER_STAGE_VERTEX_BIT; st[0].module = vm; st[0].pName = "main";
  st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fm; st[1].pName = "main";
  VkVertexInputBindingDescription vb = {0, sizeof(UIV), VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription va[2] = {{0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0}, {1, 0, VK_FORMAT_R8G8B8A8_UNORM, 16}};
  VkPipelineVertexInputStateCreateInfo vii = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  if (o.uiVerts) { vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &vb; vii.vertexAttributeDescriptionCount = 2; vii.pVertexAttributeDescriptions = va; }
  VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = o.strip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vp.viewportCount = 1; vp.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = o.cull; rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rs.lineWidth = 1;
  VkPipelineMultisampleStateCreateInfo msi = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  msi.rasterizationSamples = o.samples; msi.alphaToCoverageEnable = o.a2c ? VK_TRUE : VK_FALSE;
  VkPipelineDepthStencilStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  ds.depthTestEnable = o.depthTest; ds.depthWriteEnable = o.depthWrite; ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;   // reverse Z
  VkPipelineColorBlendAttachmentState ba[4] = {};
  for (int i = 0; i < 4; i++) ba[i].colorWriteMask = 0xF;
  if (o.blend) {
    ba[0].blendEnable = VK_TRUE;
    ba[0].srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA; ba[0].dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba[0].colorBlendOp = VK_BLEND_OP_ADD;
    ba[0].srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba[0].dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba[0].alphaBlendOp = VK_BLEND_OP_ADD;
  }
  VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cb.attachmentCount = (u32)o.colors; cb.pAttachments = ba;
  VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dy = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dy.dynamicStateCount = 2; dy.pDynamicStates = dyn;
  VkGraphicsPipelineCreateInfo gp = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount = 2; gp.pStages = st; gp.pVertexInputState = &vii; gp.pInputAssemblyState = &ia; gp.pViewportState = &vp;
  gp.pRasterizationState = &rs; gp.pMultisampleState = &msi; gp.pDepthStencilState = &ds; gp.pColorBlendState = &cb;
  gp.pDynamicState = &dy; gp.layout = o.layout; gp.renderPass = o.rp;
  VkPipeline p; VKC(vkCreateGraphicsPipelines(V.dev, 0, 1, &gp, 0, &p));
  vkDestroyShaderModule(V.dev, vm, 0); vkDestroyShaderModule(V.dev, fm, 0);
  return p;
}
