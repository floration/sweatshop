// Small raw-Vulkan helpers shared by the Win32 viewer and the headless GPU baker.
// Header-only, no dependencies beyond the Vulkan loader.
#pragma once
#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "ubx/core/params.h"
#include "ubx/host/image.h"

#define VK_CHECK(expr)                                                                          \
    do {                                                                                        \
        VkResult r_ = (expr);                                                                   \
        if (r_ != VK_SUCCESS) {                                                                 \
            std::fprintf(stderr, "Vulkan error %d at %s:%d: %s\n", int(r_), __FILE__, __LINE__, #expr); \
            std::abort();                                                                       \
        }                                                                                       \
    } while (0)

namespace ubxvk {

// Push constants of viewer/shaders/sky.comp (80 bytes).
struct SkyPush {
    float right[4];
    float up[4];
    float fwd[4];
    float proj[4];      // tan(fovX/2), tan(fovY/2), EV100, mode (0 view, 1 equirect bake)
    uint32_t info[4];   // width, height, layer mask, row offset (for tiled dispatch)
};
static_assert(sizeof(SkyPush) == 80, "push constant layout");
static_assert(sizeof(ubx::UbxParams) % 16 == 0, "UbxParams must stay a whole number of vec4s");

struct Context {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice phys = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    uint32_t queueFamily = 0;
    VkQueue queue = VK_NULL_HANDLE;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkPhysicalDeviceProperties props{};
    VkPhysicalDeviceMemoryProperties memProps{};
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
};

inline VKAPI_ATTR VkBool32 VKAPI_CALL debug_cb(VkDebugUtilsMessageSeverityFlagBitsEXT sev,
                                               VkDebugUtilsMessageTypeFlagsEXT,
                                               const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (sev >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) std::fprintf(stderr, "[vulkan] %s\n", data->pMessage);
    return VK_FALSE;
}

inline bool has_layer(const char* name) {
    uint32_t n = 0;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (auto& l : layers)
        if (std::strcmp(l.layerName, name) == 0) return true;
    return false;
}

// Creates instance + device with one queue family that supports compute and,
// if `presentOk` is given, can present to the caller's surface.
// Validation is enabled when UBX_VALIDATION=1 and the layer is installed.
inline void create_context(Context& ctx, const std::vector<const char*>& instanceExts,
                           const std::vector<const char*>& deviceExts,
                           const std::function<VkSurfaceKHR(VkInstance)>& makeSurface,
                           VkSurfaceKHR* outSurface) {
    const char* env = std::getenv("UBX_VALIDATION");
    bool validation = env && env[0] == '1' && has_layer("VK_LAYER_KHRONOS_validation");
    std::vector<const char*> exts = instanceExts;
    if (validation) exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    const char* layer = "VK_LAYER_KHRONOS_validation";

    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "UniverseBox";
    app.apiVersion = VK_API_VERSION_1_2;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = uint32_t(exts.size());
    ici.ppEnabledExtensionNames = exts.data();
    ici.enabledLayerCount = validation ? 1u : 0u;
    ici.ppEnabledLayerNames = validation ? &layer : nullptr;
    VK_CHECK(vkCreateInstance(&ici, nullptr, &ctx.instance));

    if (validation) {
        auto fn = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(ctx.instance, "vkCreateDebugUtilsMessengerEXT");
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = debug_cb;
        if (fn) fn(ctx.instance, &mi, nullptr, &ctx.messenger);
    }

    VkSurfaceKHR surface = makeSurface ? makeSurface(ctx.instance) : VK_NULL_HANDLE;
    if (outSurface) *outSurface = surface;

    uint32_t n = 0;
    vkEnumeratePhysicalDevices(ctx.instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devs(n);
    vkEnumeratePhysicalDevices(ctx.instance, &n, devs.data());
    int bestScore = -1;
    for (VkPhysicalDevice d : devs) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(d, &p);
        uint32_t qn = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &qn, nullptr);
        std::vector<VkQueueFamilyProperties> qf(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &qn, qf.data());
        for (uint32_t i = 0; i < qn; ++i) {
            if (!(qf[i].queueFlags & VK_QUEUE_COMPUTE_BIT)) continue;
            if (surface) {
                VkBool32 ok = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(d, i, surface, &ok);
                if (!ok) continue;
            }
            int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU     ? 3
                        : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2
                                                                                 : 1;
            if (score > bestScore) {
                bestScore = score;
                ctx.phys = d;
                ctx.queueFamily = i;
            }
            break;
        }
    }
    if (!ctx.phys) {
        std::fprintf(stderr, "No Vulkan device with a suitable compute queue found\n");
        std::abort();
    }
    vkGetPhysicalDeviceProperties(ctx.phys, &ctx.props);
    vkGetPhysicalDeviceMemoryProperties(ctx.phys, &ctx.memProps);

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = ctx.queueFamily;
    qci.queueCount = 1;
    qci.pQueuePriorities = &prio;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = uint32_t(deviceExts.size());
    dci.ppEnabledExtensionNames = deviceExts.data();
    VK_CHECK(vkCreateDevice(ctx.phys, &dci, nullptr, &ctx.device));
    vkGetDeviceQueue(ctx.device, ctx.queueFamily, 0, &ctx.queue);

    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pci.queueFamilyIndex = ctx.queueFamily;
    VK_CHECK(vkCreateCommandPool(ctx.device, &pci, nullptr, &ctx.pool));
}

inline void destroy_context(Context& ctx) {
    if (ctx.pool) vkDestroyCommandPool(ctx.device, ctx.pool, nullptr);
    if (ctx.device) vkDestroyDevice(ctx.device, nullptr);
    if (ctx.messenger) {
        auto fn = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(ctx.instance, "vkDestroyDebugUtilsMessengerEXT");
        if (fn) fn(ctx.instance, ctx.messenger, nullptr);
    }
    if (ctx.instance) vkDestroyInstance(ctx.instance, nullptr);
    ctx = Context{};
}

inline uint32_t find_memory(const Context& ctx, uint32_t bits, VkMemoryPropertyFlags flags) {
    for (uint32_t i = 0; i < ctx.memProps.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (ctx.memProps.memoryTypes[i].propertyFlags & flags) == flags) return i;
    std::fprintf(stderr, "No suitable Vulkan memory type\n");
    std::abort();
}

struct Buffer {
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    void* mapped = nullptr;
    VkDeviceSize size = 0;
};

inline Buffer create_host_buffer(const Context& ctx, VkDeviceSize size, VkBufferUsageFlags usage) {
    Buffer b;
    b.size = size;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = size;
    bi.usage = usage;
    VK_CHECK(vkCreateBuffer(ctx.device, &bi, nullptr, &b.buffer));
    VkMemoryRequirements mr;
    vkGetBufferMemoryRequirements(ctx.device, b.buffer, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = find_memory(ctx, mr.memoryTypeBits,
                                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VK_CHECK(vkAllocateMemory(ctx.device, &ai, nullptr, &b.memory));
    VK_CHECK(vkBindBufferMemory(ctx.device, b.buffer, b.memory, 0));
    VK_CHECK(vkMapMemory(ctx.device, b.memory, 0, VK_WHOLE_SIZE, 0, &b.mapped));
    return b;
}

inline void destroy_buffer(const Context& ctx, Buffer& b) {
    if (b.buffer) vkDestroyBuffer(ctx.device, b.buffer, nullptr);
    if (b.memory) vkFreeMemory(ctx.device, b.memory, nullptr);
    b = Buffer{};
}

struct Image {
    VkImage image = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    uint32_t width = 0, height = 0;
    VkFormat format = VK_FORMAT_UNDEFINED;
};

inline Image create_image(const Context& ctx, uint32_t w, uint32_t h, VkFormat format, VkImageUsageFlags usage) {
    Image im;
    im.width = w;
    im.height = h;
    im.format = format;
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = format;
    ii.extent = {w, h, 1};
    ii.mipLevels = 1;
    ii.arrayLayers = 1;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = usage;
    ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VK_CHECK(vkCreateImage(ctx.device, &ii, nullptr, &im.image));
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(ctx.device, im.image, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = find_memory(ctx, mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK_CHECK(vkAllocateMemory(ctx.device, &ai, nullptr, &im.memory));
    VK_CHECK(vkBindImageMemory(ctx.device, im.image, im.memory, 0));
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = im.image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    VK_CHECK(vkCreateImageView(ctx.device, &vi, nullptr, &im.view));
    return im;
}

inline void destroy_image(const Context& ctx, Image& im) {
    if (im.view) vkDestroyImageView(ctx.device, im.view, nullptr);
    if (im.image) vkDestroyImage(ctx.device, im.image, nullptr);
    if (im.memory) vkFreeMemory(ctx.device, im.memory, nullptr);
    im = Image{};
}

inline void image_barrier(VkCommandBuffer cb, VkImage img, VkImageLayout from, VkImageLayout to,
                          VkAccessFlags srcAccess, VkAccessFlags dstAccess, VkPipelineStageFlags srcStage,
                          VkPipelineStageFlags dstStage) {
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.oldLayout = from;
    b.newLayout = to;
    b.srcAccessMask = srcAccess;
    b.dstAccessMask = dstAccess;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = img;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cb, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &b);
}

// Records with `fn`, submits, and waits. For setup and bakes, not per-frame work.
inline void run_once(const Context& ctx, const std::function<void(VkCommandBuffer)>& fn) {
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = ctx.pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1;
    VkCommandBuffer cb;
    VK_CHECK(vkAllocateCommandBuffers(ctx.device, &ai, &cb));
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_CHECK(vkBeginCommandBuffer(cb, &bi));
    fn(cb);
    VK_CHECK(vkEndCommandBuffer(cb));
    VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence;
    VK_CHECK(vkCreateFence(ctx.device, &fi, nullptr, &fence));
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    VK_CHECK(vkQueueSubmit(ctx.queue, 1, &si, fence));
    VK_CHECK(vkWaitForFences(ctx.device, 1, &fence, VK_TRUE, UINT64_MAX));
    vkDestroyFence(ctx.device, fence, nullptr);
    vkFreeCommandBuffers(ctx.device, ctx.pool, 1, &cb);
}

inline bool load_spirv(const std::string& path, std::vector<uint32_t>& code) {
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return false;
    size_t size = size_t(f.tellg());
    if (size == 0 || size % 4) return false;
    code.resize(size / 4);
    f.seekg(0);
    f.read(reinterpret_cast<char*>(code.data()), std::streamsize(size));
    return bool(f);
}

// The sky compute pipeline: binding 0 = params UBO, 1 = display rgba8, 2 = bake rgba32f.
struct SkyPipeline {
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkDescriptorPool descPool = VK_NULL_HANDLE;
    VkDescriptorSet set = VK_NULL_HANDLE;
};

inline SkyPipeline create_sky_pipeline(const Context& ctx, const std::vector<uint32_t>& spirv) {
    SkyPipeline sp;
    VkDescriptorSetLayoutBinding b[3]{};
    b[0] = {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    b[1] = {1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    b[2] = {2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo dli{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dli.bindingCount = 3;
    dli.pBindings = b;
    VK_CHECK(vkCreateDescriptorSetLayout(ctx.device, &dli, nullptr, &sp.setLayout));

    VkPushConstantRange pcr{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(SkyPush)};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1;
    pli.pSetLayouts = &sp.setLayout;
    pli.pushConstantRangeCount = 1;
    pli.pPushConstantRanges = &pcr;
    VK_CHECK(vkCreatePipelineLayout(ctx.device, &pli, nullptr, &sp.layout));

    VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    smi.codeSize = spirv.size() * 4;
    smi.pCode = spirv.data();
    VkShaderModule mod;
    VK_CHECK(vkCreateShaderModule(ctx.device, &smi, nullptr, &mod));
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    cpi.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    cpi.stage.module = mod;
    cpi.stage.pName = "main";
    cpi.layout = sp.layout;
    VK_CHECK(vkCreateComputePipelines(ctx.device, VK_NULL_HANDLE, 1, &cpi, nullptr, &sp.pipeline));
    vkDestroyShaderModule(ctx.device, mod, nullptr);

    VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1;
    dpi.poolSizeCount = 2;
    dpi.pPoolSizes = sizes;
    VK_CHECK(vkCreateDescriptorPool(ctx.device, &dpi, nullptr, &sp.descPool));
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = sp.descPool;
    dai.descriptorSetCount = 1;
    dai.pSetLayouts = &sp.setLayout;
    VK_CHECK(vkAllocateDescriptorSets(ctx.device, &dai, &sp.set));
    return sp;
}

inline void write_sky_descriptors(const Context& ctx, const SkyPipeline& sp, const Buffer& ubo, VkImageView display,
                                  VkImageView bake) {
    VkDescriptorBufferInfo bi{ubo.buffer, 0, sizeof(ubx::UbxParams)};
    VkDescriptorImageInfo ii[2] = {{VK_NULL_HANDLE, display, VK_IMAGE_LAYOUT_GENERAL},
                                   {VK_NULL_HANDLE, bake, VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet w[3]{};
    for (int i = 0; i < 3; ++i) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].dstSet = sp.set;
        w[i].dstBinding = uint32_t(i);
        w[i].descriptorCount = 1;
    }
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    w[0].pBufferInfo = &bi;
    w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    w[1].pImageInfo = &ii[0];
    w[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    w[2].pImageInfo = &ii[1];
    vkUpdateDescriptorSets(ctx.device, 3, w, 0, nullptr);
}

inline void destroy_sky_pipeline(const Context& ctx, SkyPipeline& sp) {
    if (sp.descPool) vkDestroyDescriptorPool(ctx.device, sp.descPool, nullptr);
    if (sp.pipeline) vkDestroyPipeline(ctx.device, sp.pipeline, nullptr);
    if (sp.layout) vkDestroyPipelineLayout(ctx.device, sp.layout, nullptr);
    if (sp.setLayout) vkDestroyDescriptorSetLayout(ctx.device, sp.setLayout, nullptr);
    sp = SkyPipeline{};
}

// Rows per dispatch for long-running bakes, so no single submission trips the
// OS GPU watchdog (TDR, ~2 s on Windows) on slower GPUs.
constexpr uint32_t kBakeTileRows = 64;

// Bakes an equirect map on the GPU into an rgba32f image (already bound at
// binding 2, in GENERAL layout) and reads it back. Params must already be in the UBO.
inline ubx::ImageF gpu_bake_equirect(const Context& ctx, const SkyPipeline& sp, const Image& bakeImage,
                                     uint32_t layers) {
    const uint32_t W = bakeImage.width, H = bakeImage.height;
    for (uint32_t y0 = 0; y0 < H; y0 += kBakeTileRows) {
        run_once(ctx, [&](VkCommandBuffer cb) {
            if (y0 == 0)
                image_barrier(cb, bakeImage.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, 0,
                              VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                              VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
            SkyPush pc{};
            pc.proj[3] = 1.0f;
            pc.info[0] = W;
            pc.info[1] = H;
            pc.info[2] = layers;
            pc.info[3] = y0;
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, sp.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, sp.layout, 0, 1, &sp.set, 0, nullptr);
            vkCmdPushConstants(cb, sp.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc), &pc);
            vkCmdDispatch(cb, (W + 7) / 8, (kBakeTileRows + 7) / 8, 1);
        });
    }
    Buffer staging = create_host_buffer(ctx, VkDeviceSize(W) * H * 16, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    run_once(ctx, [&](VkCommandBuffer cb) {
        image_barrier(cb, bakeImage.image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                      VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, bakeImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging.buffer, 1, &region);
        image_barrier(cb, bakeImage.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                      VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_WRITE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
                      VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    });
    ubx::ImageF img;
    img.width = int(W);
    img.height = int(H);
    img.rgb.resize(size_t(W) * H * 3);
    const float* src = static_cast<const float*>(staging.mapped);
    for (size_t i = 0; i < size_t(W) * H; ++i) {
        img.rgb[i * 3 + 0] = src[i * 4 + 0];
        img.rgb[i * 3 + 1] = src[i * 4 + 1];
        img.rgb[i * 3 + 2] = src[i * 4 + 2];
    }
    destroy_buffer(ctx, staging);
    return img;
}

}  // namespace ubxvk
