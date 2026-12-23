// ggfx.h - runs effects that were exported from ggshaders. One file, nothing to link, no other libraries.
//
// What it needs: Vulkan 1.3 with dynamicRendering and synchronization2 switched on, and vulkan.h (or vulkan_core.h) included before it.
//
//     #include "campfire.h"                                  // the exported effect, which includes this file
//     ggfx::Setup s;
//     s.gpu = physicalDevice; s.device = device;
//     s.instanceProc = vkGetInstanceProcAddr; s.instance = instance;
//     s.color = VK_FORMAT_R16G16B16A16_SFLOAT; s.depth = VK_FORMAT_D32_SFLOAT; s.width = w; s.height = h;
//     ggfx::Effect fx;
//     fx.create(s, fx_campfire::EFFECT);
//
//     every frame:
//     ggfx::Frame f = ggfx::frame(w, h, seconds);            // for effects in 3D also fill in the camera: ggfx::look(f, eye, target, fovy)
//     fx_campfire::Knobs k;                                  // starts with the values from the editor; change what you like
//     fx.before(cmd, f, &k);                                 // outside of rendering: buffers for the sky, surfaces and particles
//     vkCmdBeginRendering(...);
//     fx.sky(cmd);  fx.surface(cmd, model); yourDraw();  fx.particles(cmd, model);
//     vkCmdEndRendering(cmd);
//     fx.after(cmd);                                         // outside of rendering: buffers of the screen effect
//     vkCmdBeginRendering(...);  fx.screen(cmd);  vkCmdEndRendering(cmd);
//
// Each call does nothing if the effect has no such part, so the whole sequence works for all of them.
// surface() draws what you have bound: call bindSurface(cmd, model), then draw your own mesh. Its vertices are position (3 floats),
// normal (3 floats), uv (2 floats), 32 bytes apart.
// Effects that look at the picture behind them read it from setScene(), and some also want distances from setDistance(): a float
// image with the distance from the eye in meters. Do not draw onto the same image that is being read; both have to be in
// VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL. Pictures from files are handed over with setImage().
// Colors are display colors (not linear), multiplied by alpha; everything is blended with ONE, ONE_MINUS_SRC_ALPHA.
#ifndef GGFX_H // not "#pragma once": every exported effect brings its own copy of this file
#define GGFX_H
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <vector>

namespace ggfx {
enum Source { SCENE, DISTANCE, NOW, LAST, IMAGE }; // where a texture comes from: outside, or a buffer (of this frame, or of the one before)
enum Kind { BUFFER, SKY, SURFACE, PARTICLES, SCREEN };
enum { MAX_TEX = 12 };
struct Tex {
    int source, pass; // pass: whose buffer
    const char* file;
};
struct Pass {
    int kind;
    const char* name;
    const uint32_t* vert;
    size_t vertBytes;
    const uint32_t* frag;
    size_t fragBytes;
    bool tile, twice; // tile: a square buffer that repeats. twice: also keeps the last frame
    int steps, count; // how often it runs in a frame, how many particles
    int texN;
    Tex tex[MAX_TEX];
};
struct KnobInfo {
    const char *name, *label;
    int offset, floats;
    float lo, hi;
};
struct Desc {
    const char* name;
    const Pass* pass;
    int passN;
    const int* order; // buffers, in the order they are drawn
    int orderN;
    const KnobInfo* knob;
    int knobN, knobBytes;
};
struct Frame { // the uniform block of that name in the shaders
    float res[2], time, frame;
    float camPos[3], aspect;
    float camRight[3], pxSize;
    float camUp[3], tanHalf;
    float camFwd[3], zA; // clip z = distance along the view * zA + zB, w = that distance
    float sunDir[3], zB;
};
static_assert(sizeof(Frame) == 96, "Frame block");

inline Frame frame(int w, int h, float seconds) {
    Frame f;
    memset(&f, 0, sizeof f);
    f.res[0] = (float)w;
    f.res[1] = (float)h;
    f.time = seconds;
    f.aspect = w / (float)h;
    f.pxSize = 1.0f / h;
    f.camPos[2] = 3;
    f.camRight[0] = f.camUp[1] = 1;
    f.camFwd[2] = -1;
    f.tanHalf = 0.35f;
    f.sunDir[0] = -0.59f;
    f.sunDir[1] = 0.68f;
    f.sunDir[2] = -0.43f;
    f.zB = 0.02f; // endless view with reversed depth: 1 at the eye, 0 far away
    return f;
}
inline void look(Frame& f, const float eye[3], const float at[3], float fovy) { // y is up, right-handed; fovy in radians
    float d[3] = { at[0] - eye[0], at[1] - eye[1], at[2] - eye[2] }, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    for (float& x : d) x /= l;
    float r[3] = { -d[2], 0, d[0] }, m = sqrtf(r[0] * r[0] + r[2] * r[2]);
    if (m < 1e-6f) r[0] = m = 1;
    for (float& x : r) x /= m;
    float u[3] = { r[1] * d[2] - r[2] * d[1], r[2] * d[0] - r[0] * d[2], r[0] * d[1] - r[1] * d[0] };
    memcpy(f.camPos, eye, 12);
    memcpy(f.camFwd, d, 12);
    memcpy(f.camRight, r, 12);
    memcpy(f.camUp, u, 12);
    f.tanHalf = tanf(fovy * 0.5f);
}
inline void ordinaryDepth(Frame& f, float zNear, float zFar) { // 0 near, 1 far. Create the effect with depthCompare = LESS_OR_EQUAL then
    f.zA = zFar / (zFar - zNear);
    f.zB = -zNear * f.zA;
}

struct Setup {
    VkInstance instance = 0;
    VkPhysicalDevice gpu = 0;
    VkDevice device = 0;
    PFN_vkGetInstanceProcAddr instanceProc = 0;
    VkFormat color = VK_FORMAT_R16G16B16A16_SFLOAT; // of what sky, surface and particles are drawn into
    VkFormat screenColor = VK_FORMAT_UNDEFINED;     // of what the screen effect is drawn into, if it is a different one
    VkFormat depth = VK_FORMAT_UNDEFINED;           // of the depth buffer at sky, surface and particles
    VkCompareOp depthCompare = VK_COMPARE_OP_GREATER_OR_EQUAL;
    int width = 1280, height = 720;
    int tile = 512;          // size of the square buffers
    int framesInFlight = 2;  // how many frames may be on their way at once
};

#define GGFX_FUNCTIONS(X)                                                                                                                                    \
    X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(BindBufferMemory) X(AllocateMemory) X(FreeMemory) X(MapMemory) X(CreateImage)          \
    X(DestroyImage) X(GetImageMemoryRequirements) X(BindImageMemory) X(CreateImageView) X(DestroyImageView) X(CreateSampler) X(DestroySampler)               \
    X(CreateShaderModule) X(DestroyShaderModule) X(CreatePipelineLayout) X(DestroyPipelineLayout) X(CreateGraphicsPipelines) X(DestroyPipeline)              \
    X(CreateDescriptorSetLayout) X(DestroyDescriptorSetLayout) X(CreateDescriptorPool) X(DestroyDescriptorPool) X(ResetDescriptorPool)                       \
    X(AllocateDescriptorSets) X(UpdateDescriptorSets) X(CmdBindPipeline) X(CmdBindDescriptorSets) X(CmdDraw) X(CmdPushConstants) X(CmdSetViewport)           \
    X(CmdSetScissor) X(CmdBeginRendering) X(CmdEndRendering) X(CmdPipelineBarrier2) X(CmdClearColorImage)

class Effect {
  public:
    // False if something could not be made; error() then says what.
    bool create(const Setup& setup, const Desc& desc) {
        s = setup;
        d = &desc;
        err = 0;
        PFN_vkGetDeviceProcAddr get = (PFN_vkGetDeviceProcAddr)s.instanceProc(s.instance, "vkGetDeviceProcAddr");
        PFN_vkGetPhysicalDeviceMemoryProperties gm = (PFN_vkGetPhysicalDeviceMemoryProperties)s.instanceProc(s.instance, "vkGetPhysicalDeviceMemoryProperties");
        if (!get || !gm) return fail("no Vulkan functions");
        gm(s.gpu, &mem);
#define X(n)                                                                                                                                                 \
    n = (PFN_vk##n)get(s.device, "vk" #n);                                                                                                                   \
    if (!n) return fail("missing vk" #n);
        GGFX_FUNCTIONS(X)
#undef X
        if (s.screenColor == VK_FORMAT_UNDEFINED) s.screenColor = s.color;
        VkDescriptorSetLayoutBinding b[2 + MAX_TEX];
        for (uint32_t i = 0; i < 2 + MAX_TEX; i++) {
            b[i].binding = i;
            b[i].descriptorType = i < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            b[i].descriptorCount = 1;
            b[i].stageFlags = STAGES;
            b[i].pImmutableSamplers = 0;
        }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
        dl.bindingCount = 2 + MAX_TEX;
        dl.pBindings = b;
        if (CreateDescriptorSetLayout(s.device, &dl, 0, &setLayout)) return fail("descriptor set layout");
        VkPushConstantRange pr = { STAGES, 0, 64 };
        VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
        pl.setLayoutCount = 1;
        pl.pSetLayouts = &setLayout;
        pl.pushConstantRangeCount = 1;
        pl.pPushConstantRanges = &pr;
        if (CreatePipelineLayout(s.device, &pl, 0, &layout)) return fail("pipeline layout");
        VkSamplerCreateInfo sm = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
        sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        if (CreateSampler(s.device, &sm, 0, &nearest)) return fail("sampler");
        sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
        if (CreateSampler(s.device, &sm, 0, &linear)) return fail("sampler");
        sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
        if (CreateSampler(s.device, &sm, 0, &repeat)) return fail("sampler");

        uint32_t sets = 2;
        for (int i = 0; i < d->passN; i++) {
            VkPipeline p = pipeline(d->pass[i]);
            if (!p) return fail(d->pass[i].name);
            pipe.push_back(p);
            sets += d->pass[i].steps;
        }
        slot.resize(s.framesInFlight);
        for (Slot& f : slot) {
            VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sets * 2 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sets * MAX_TEX } };
            VkDescriptorPoolCreateInfo pi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
            pi.maxSets = sets;
            pi.poolSizeCount = 2;
            pi.pPoolSizes = ps;
            if (CreateDescriptorPool(s.device, &pi, 0, &f.pool)) return fail("descriptor pool");
            VkBufferCreateInfo bi = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
            bi.size = KNOBS_AT + (VkDeviceSize)d->knobBytes;
            bi.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
            if (CreateBuffer(s.device, &bi, 0, &f.buf)) return fail("uniform buffer");
            VkMemoryRequirements r;
            GetBufferMemoryRequirements(s.device, f.buf, &r);
            if (!allocate(r, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, f.mem)) return fail("uniform memory");
            if (BindBufferMemory(s.device, f.buf, f.mem, 0) || MapMemory(s.device, f.mem, 0, VK_WHOLE_SIZE, 0, (void**)&f.at)) return fail("uniform memory");
        }
        if (!image(gray, 4, 4)) return fail("image");
        ext.assign((size_t)d->passN * MAX_TEX, VK_NULL_HANDLE);
        return buffers();
    }
    // The device must not be using it any more.
    void destroy() {
        if (!s.device || !CreateBuffer) return;
        dropBuffers();
        drop(gray);
        for (Slot& f : slot) {
            if (f.pool) DestroyDescriptorPool(s.device, f.pool, 0);
            if (f.buf) DestroyBuffer(s.device, f.buf, 0);
            if (f.mem) FreeMemory(s.device, f.mem, 0);
        }
        for (VkPipeline p : pipe) DestroyPipeline(s.device, p, 0);
        if (layout) DestroyPipelineLayout(s.device, layout, 0);
        if (setLayout) DestroyDescriptorSetLayout(s.device, setLayout, 0);
        for (VkSampler x : { nearest, linear, repeat })
            if (x) DestroySampler(s.device, x, 0);
        *this = Effect();
    }
    // The device must be idle. What had built up over time starts again.
    bool resize(int w, int h) {
        s.width = w;
        s.height = h;
        dropBuffers();
        return buffers();
    }
    void restart() { wiped = false; } // simulations and trails begin again
    void setScene(VkImageView v) { scene = v; }
    void setDistance(VkImageView v) { distance = v; }
    void setImage(const char* file, VkImageView v) { // file: the name in the Desc
        for (int i = 0; i < d->passN; i++)
            for (int t = 0; t < d->pass[i].texN; t++)
                if (d->pass[i].tex[t].source == IMAGE && !strcmp(d->pass[i].tex[t].file, file)) ext[(size_t)i * MAX_TEX + t] = v;
    }
    bool has(Kind k) const { return find(k) >= 0; }
    const char* error() const { return err; }

    void before(VkCommandBuffer c, const Frame& f, const void* knobs) {
        now = (now + 1) % (int)slot.size();
        Slot& q = slot[now];
        ResetDescriptorPool(s.device, q.pool, 0);
        Frame a = f, b = f;
        a.frame = b.frame = (float)++frames;
        b.res[0] = b.res[1] = (float)s.tile; // square buffers have a frame of their own
        b.aspect = 1;
        b.pxSize = 1.0f / s.tile;
        memcpy(q.at, &a, sizeof a);
        memcpy(q.at + TILE_AT, &b, sizeof b);
        memcpy(q.at + KNOBS_AT, knobs, d->knobBytes);
        if (!wiped) {
            wipe(c, gray, 0.5f, 1);
            for (Store& o : store)
                for (Img& i : o.img)
                    if (i.image) wipe(c, i, 0, 0);
            wiped = true;
        }
        for (Store& o : store) o.ran = 0;
        run(c, true);
    }
    void after(VkCommandBuffer c) { run(c, false); }
    void sky(VkCommandBuffer c) { full(c, SKY); }
    void screen(VkCommandBuffer c) { full(c, SCREEN); }
    bool bindSurface(VkCommandBuffer c, const float model[16]) { // then draw your mesh
        int i = find(SURFACE);
        if (i < 0) return false;
        bind(c, i, false);
        view(c, s.width, s.height);
        CmdPushConstants(c, layout, STAGES, 0, 64, model);
        return true;
    }
    void surface(VkCommandBuffer c, const float model[16], uint32_t vertices) { // with a plain, already bound list of triangles
        if (bindSurface(c, model)) CmdDraw(c, vertices, 1, 0, 0);
    }
    void particles(VkCommandBuffer c, const float model[16]) { // needs no vertex buffer
        for (int i = find(PARTICLES); i >= 0; i = find(PARTICLES, i + 1)) {
            bind(c, i, false);
            view(c, s.width, s.height);
            CmdPushConstants(c, layout, STAGES, 0, 64, model);
            CmdDraw(c, 6, d->pass[i].count, 0, 0);
        }
    }

  private:
    static const VkShaderStageFlags STAGES = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    static const VkDeviceSize TILE_AT = 256, KNOBS_AT = 512;
    struct Img {
        VkImage image = 0;
        VkDeviceMemory mem = 0;
        VkImageView view = 0;
    };
    struct Store { // the pictures of one buffer
        Img img[2];
        int cur = 0, ran = 0, w = 0, h = 0;
    };
    struct Slot {
        VkDescriptorPool pool = 0;
        VkBuffer buf = 0;
        VkDeviceMemory mem = 0;
        uint8_t* at = 0;
    };
#define X(n) PFN_vk##n n = 0;
    GGFX_FUNCTIONS(X)
#undef X
    Setup s;
    const Desc* d = 0;
    const char* err = 0;
    VkPhysicalDeviceMemoryProperties mem;
    VkDescriptorSetLayout setLayout = 0;
    VkPipelineLayout layout = 0;
    VkSampler nearest = 0, linear = 0, repeat = 0;
    std::vector<VkPipeline> pipe;
    std::vector<Store> store;
    std::vector<Slot> slot;
    std::vector<VkImageView> ext;
    Img gray;
    VkImageView scene = 0, distance = 0;
    int now = 0, frames = 0;
    bool wiped = false;

    bool fail(const char* what) {
        err = what;
        return false;
    }
    int find(int kind, int from = 0) const {
        for (int i = from; i < d->passN; i++)
            if (d->pass[i].kind == kind) return i;
        return -1;
    }
    bool allocate(const VkMemoryRequirements& r, VkMemoryPropertyFlags want, VkDeviceMemory& m) {
        for (uint32_t i = 0; i < mem.memoryTypeCount; i++)
            if ((r.memoryTypeBits >> i & 1) && (mem.memoryTypes[i].propertyFlags & want) == want) {
                VkMemoryAllocateInfo a = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
                a.allocationSize = r.size;
                a.memoryTypeIndex = i;
                return AllocateMemory(s.device, &a, 0, &m) == VK_SUCCESS;
            }
        return false;
    }
    bool image(Img& m, int w, int h) {
        VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = VK_FORMAT_R16G16B16A16_SFLOAT;
        ci.extent.width = w;
        ci.extent.height = h;
        ci.extent.depth = ci.mipLevels = ci.arrayLayers = 1;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        if (CreateImage(s.device, &ci, 0, &m.image)) return false;
        VkMemoryRequirements r;
        GetImageMemoryRequirements(s.device, m.image, &r);
        if (!allocate(r, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m.mem) || BindImageMemory(s.device, m.image, m.mem, 0)) return false;
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
        vi.image = m.image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ci.format;
        vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        return CreateImageView(s.device, &vi, 0, &m.view) == VK_SUCCESS;
    }
    void drop(Img& m) {
        if (m.view) DestroyImageView(s.device, m.view, 0);
        if (m.image) DestroyImage(s.device, m.image, 0);
        if (m.mem) FreeMemory(s.device, m.mem, 0);
        m = Img();
    }
    void dropBuffers() {
        for (Store& o : store)
            for (Img& i : o.img) drop(i);
        store.clear();
    }
    bool buffers() {
        store.assign(d->passN, Store());
        wiped = false;
        for (int i = 0; i < d->passN; i++) {
            if (d->pass[i].kind != BUFFER) continue;
            Store& o = store[i];
            o.w = d->pass[i].tile ? s.tile : s.width;
            o.h = d->pass[i].tile ? s.tile : s.height;
            for (int k = 0; k < (d->pass[i].twice ? 2 : 1); k++)
                if (!image(o.img[k], o.w, o.h)) return fail("buffer image");
        }
        return true;
    }
    VkPipeline pipeline(const Pass& p) {
        VkShaderModule m[2] = {};
        VkPipelineShaderStageCreateInfo st[2] = {};
        for (int i = 0; i < 2; i++) {
            VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
            mi.codeSize = i ? p.fragBytes : p.vertBytes;
            mi.pCode = i ? p.frag : p.vert;
            if (CreateShaderModule(s.device, &mi, 0, &m[i])) return VK_NULL_HANDLE;
            st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
            st[i].module = m[i];
            st[i].pName = "main";
        }
        const bool world = p.kind == SKY || p.kind == SURFACE || p.kind == PARTICLES;
        VkVertexInputBindingDescription bd = { 0, 32, VK_VERTEX_INPUT_RATE_VERTEX };
        VkVertexInputAttributeDescription at[3] = { { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0 }, { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, 12 }, { 2, 0, VK_FORMAT_R32G32_SFLOAT, 24 } };
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
        if (p.kind == SURFACE) {
            vi.vertexBindingDescriptionCount = 1;
            vi.pVertexBindingDescriptions = &bd;
            vi.vertexAttributeDescriptionCount = 3;
            vi.pVertexAttributeDescriptions = at;
        }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
        vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
        rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
        ds.depthTestEnable = s.depth != VK_FORMAT_UNDEFINED && (p.kind == SURFACE || p.kind == PARTICLES);
        ds.depthWriteEnable = s.depth != VK_FORMAT_UNDEFINED && p.kind == SURFACE;
        ds.depthCompareOp = s.depthCompare;
        VkPipelineColorBlendAttachmentState ba = {};
        ba.colorWriteMask = 15;
        ba.blendEnable = p.kind == SURFACE || p.kind == PARTICLES || p.kind == SCREEN;
        ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
        bs.attachmentCount = 1;
        bs.pAttachments = &ba;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
        VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
        dn.dynamicStateCount = 2;
        dn.pDynamicStates = dy;
        VkFormat cf = p.kind == BUFFER ? VK_FORMAT_R16G16B16A16_SFLOAT : p.kind == SCREEN ? s.screenColor : s.color;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO };
        ri.colorAttachmentCount = 1;
        ri.pColorAttachmentFormats = &cf;
        ri.depthAttachmentFormat = world ? s.depth : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
        ci.pNext = &ri;
        ci.stageCount = 2;
        ci.pStages = st;
        ci.pVertexInputState = &vi;
        ci.pInputAssemblyState = &ia;
        ci.pViewportState = &vp;
        ci.pRasterizationState = &rs;
        ci.pMultisampleState = &ms;
        ci.pDepthStencilState = &ds;
        ci.pColorBlendState = &bs;
        ci.pDynamicState = &dn;
        ci.layout = layout;
        VkPipeline r = 0;
        if (CreateGraphicsPipelines(s.device, VK_NULL_HANDLE, 1, &ci, 0, &r)) r = 0;
        DestroyShaderModule(s.device, m[0], 0);
        DestroyShaderModule(s.device, m[1], 0);
        return r;
    }
    void barrier(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 };
        m.srcStageMask = m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        m.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
        m.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
        m.oldLayout = a;
        m.newLayout = b;
        m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        m.image = i;
        m.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        VkDependencyInfo di = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
        di.imageMemoryBarrierCount = 1;
        di.pImageMemoryBarriers = &m;
        CmdPipelineBarrier2(c, &di);
    }
    void wipe(VkCommandBuffer c, Img& i, float v, float a) {
        VkClearColorValue k = { { v, v, v, a } };
        VkImageSubresourceRange r = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        barrier(c, i.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        CmdClearColorImage(c, i.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &k, 1, &r);
        barrier(c, i.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    void view(VkCommandBuffer c, int w, int h) {
        VkViewport v = { 0, 0, (float)w, (float)h, 0, 1 };
        VkRect2D r = { { 0, 0 }, { (uint32_t)w, (uint32_t)h } };
        CmdSetViewport(c, 0, 1, &v);
        CmdSetScissor(c, 0, 1, &r);
    }
    void bind(VkCommandBuffer c, int i, bool tile) {
        const Pass& p = d->pass[i];
        Slot& q = slot[now];
        VkDescriptorSetAllocateInfo a = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        a.descriptorPool = q.pool;
        a.descriptorSetCount = 1;
        a.pSetLayouts = &setLayout;
        VkDescriptorSet set = 0;
        if (AllocateDescriptorSets(s.device, &a, &set)) return;
        VkDescriptorBufferInfo u[2] = { { q.buf, tile ? TILE_AT : 0, sizeof(Frame) }, { q.buf, KNOBS_AT, (VkDeviceSize)d->knobBytes } };
        VkDescriptorImageInfo im[MAX_TEX];
        for (int t = 0; t < MAX_TEX; t++) {
            VkImageView v = 0;
            VkSampler smp = p.tile ? repeat : linear;
            if (t < p.texN) {
                const Tex& x = p.tex[t];
                if (x.source == SCENE) v = scene;
                if (x.source == DISTANCE) {
                    v = distance;
                    smp = nearest;
                }
                if (x.source == IMAGE) v = ext[(size_t)i * MAX_TEX + t];
                if (x.source == NOW || x.source == LAST) {
                    Store& o = store[x.pass];
                    int k = o.cur;
                    if (x.source == LAST && x.pass != i && o.ran && o.img[1].image) k = 1 - k;
                    v = o.img[k].view;
                }
            }
            im[t].sampler = smp;
            im[t].imageView = v ? v : gray.view;
            im[t].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        }
        VkWriteDescriptorSet w[3] = {};
        for (int k = 0; k < 3; k++) {
            w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            w[k].dstSet = set;
            w[k].dstBinding = k;
            w[k].descriptorCount = k < 2 ? 1 : (uint32_t)MAX_TEX;
            w[k].descriptorType = k < 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        }
        w[0].pBufferInfo = &u[0];
        w[1].pBufferInfo = &u[1];
        w[2].pImageInfo = im;
        UpdateDescriptorSets(s.device, 3, w, 0, 0);
        CmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe[i]);
        CmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, 0);
    }
    void full(VkCommandBuffer c, int kind) {
        int i = find(kind);
        if (i < 0) return;
        bind(c, i, false);
        view(c, s.width, s.height);
        CmdDraw(c, 3, 1, 0, 0);
    }
    void run(VkCommandBuffer c, bool tile) {
        for (int n = 0; n < d->orderN; n++) {
            const int i = d->order[n];
            if (d->pass[i].tile != tile) continue;
            Store& o = store[i];
            for (int k = 0; k < d->pass[i].steps; k++) {
                int to = o.img[1].image ? 1 - o.cur : 0;
                barrier(c, o.img[to].image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
                VkRenderingAttachmentInfo at = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO };
                at.imageView = o.img[to].view;
                at.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                at.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
                at.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO };
                ri.renderArea.extent.width = o.w;
                ri.renderArea.extent.height = o.h;
                ri.layerCount = 1;
                ri.colorAttachmentCount = 1;
                ri.pColorAttachments = &at;
                CmdBeginRendering(c, &ri);
                bind(c, i, tile);
                view(c, o.w, o.h);
                CmdDraw(c, 3, 1, 0, 0);
                CmdEndRendering(c);
                barrier(c, o.img[to].image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
                o.cur = to;
                o.ran++;
            }
        }
    }
};
} // namespace ggfx
#endif
