// crt_targets.h - the pictures the television is made of, the passes that draw them, and what each pass reads.
// To add a pass: its shader here, a name in CrtPass, what it reads in crtReads(), its pipeline in crtPipes(), and a call in crt.h.
#pragma once

#define CRTSPV(n) static const uint32_t SPV_CRT_##n[] =
CRTSPV(SIGNAL)
#include "spv/crt_signal.frag.inc"
;
CRTSPV(PHOSPHOR)
#include "spv/crt_phosphor.frag.inc"
;
CRTSPV(DOWN)
#include "spv/crt_down.frag.inc"
;
CRTSPV(UP)
#include "spv/crt_up.frag.inc"
;
CRTSPV(HALO)
#include "spv/crt_halo.frag.inc"
;
CRTSPV(SCREEN)
#include "spv/crt_screen.frag.inc"
;
CRTSPV(LIGHT)
#include "spv/crt_light.frag.inc"
;
CRTSPV(LAMPS)
#include "spv/crt_lamps.frag.inc"
;
CRTSPV(SPILL)
#include "spv/crt_spill.frag.inc"
;
CRTSPV(GLASS)
#include "spv/crt_glass.frag.inc"
;
CRTSPV(FRAME)
#include "spv/crt_frame.frag.inc"
;
CRTSPV(OUTPUT)
#include "spv/crt_output.frag.inc"
;
CRTSPV(BAKE)
#include "spv/crt_bake.frag.inc"
;
CRTSPV(BAKEGLASS)
#include "spv/crt_bakeglass.frag.inc"
;

enum CrtTarget {
    CT_SIGNAL, CT_PHOS0, CT_PHOS1,                         // what comes out of the cable; the phosphor, now and one frame ago
    CT_P0, CT_P1, CT_P2, CT_P3, CT_P4, CT_HALO,            // smaller and smaller pictures of it, and the halation made from them
    CT_LIGHT0, CT_LIGHT1, CT_LAMPS0, CT_LAMPS1, CT_SPILL,  // the light of the screen on its surroundings
    CT_SIZED,                                              // from here on they are as large as the window, or a part of it
    CT_SCREEN = CT_SIZED, CT_SCENE,
    CT_B0, CT_B1, CT_B2, CT_B3, CT_B4,                     // bloom
    CT_LIT, CT_COLOR, CT_REACH, CT_GLASS,                  // baked: light of the room, color, reach of the four lamps; the glass
    CT_N
};
enum CrtPass {
    CP_SIGNAL, CP_PHOSPHOR,
    CP_PD0, CP_PD1, CP_PD2, CP_PD3, CP_PD4, CP_PU3, CP_PU2, CP_PU1, CP_HALO,
    CP_SCREEN, CP_LIGHT, CP_LAMPS, CP_SPILL, CP_GLASS, CP_FRAME,
    CP_BD0, CP_BD1, CP_BD2, CP_BD3, CP_BD4, CP_BU3, CP_BU2, CP_BU1, CP_BU0,
    CP_OUTPUT, CP_BAKE, CP_BAKEGLASS,
    CP_N
};
enum { CM_BAKE, CM_SIGNAL, CM_HALO, CM_SCREEN, CM_LIGHT, CM_GLASS, CM_BLOOM, CM_OUTPUT, CM_N };      // what is timed
static const char* const CM_NAME[CM_N] = { "bake", "signal", "halation", "screen", "light", "glass and frame", "bloom", "output" };

struct StepPC { float size[2], texel[2], k; };             // for the passes that make a picture smaller or larger

static struct Crt {
    // on the graphics card
    VkImage img[CT_N]; VkImageView view[CT_N]; VkDeviceMemory mem[CT_N];
    VkExtent2D size[CT_N] = { { 1024, 768 }, { 1024, 768 }, { 1024, 768 }, { 256, 192 },   // the first three follow the desktop, see crtDesktop()
 { 128, 96 }, { 64, 48 }, { 32, 24 }, { 16, 12 }, { 256, 192 },
                              { 48, 36 }, { 48, 36 }, { 2, 2 }, { 2, 2 }, { 96, 72 } };
    VkDescriptorSetLayout dsl; VkPipelineLayout pl; VkPipeline pipe[CP_N]; VkDescriptorSet set[4][CP_N];
    VkBuffer ubo; CrtMat* mat; VkSampler sm; VkQueryPool qp = 0;

    // from frame to frame
    int cur = 0, lit = 0;                                  // which phosphor and which light picture is the newest
    bool blank = true;                                     // nothing has been drawn yet, the layouts are undefined
    bool held = false;                                     // the pictures of the last frame can be used
    double last = 0, litAt = 0;                            // seconds: the last frame, the last look at the light
    Rng rng{ 9797 };

    // the baked pictures
    int baked = 0;                                         // samples across a dot, 0 = not there yet
    u64 bakedFor = 0;                                      // the settings they were made with
    double changedAt = 0;                                  // when the window or a baked setting changed
    bool calm = false;                                     // and nothing had changed for a while before that

    // what it costs, in milliseconds
    float ms[CM_N] = {}, all = 0;
    double slow = 0; int seen = 0; bool asked = false;     // smoothed; frames measured; whether there is something to read
    int q = 3;                                             // the quality in use, 1..3
    long long lights = 0, bakes = 0;                       // for the self test
} C;

static VkFormat crtFormat(int t) { return t == CT_COLOR || t == CT_REACH ? VK_FORMAT_R8G8B8A8_UNORM : VK_FORMAT_R16G16B16A16_SFLOAT; }
static void crtTarget(int t, uint32_t w, uint32_t h) {
    C.size[t] = { std::max(1u, w), std::max(1u, h) };
    const VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    makeImage(C.size[t].width, C.size[t].height, crtFormat(t), use, C.img[t], C.view[t], &C.mem[t]);
}

// What each pass reads, in the order texA, texB...  -1 is the desktop.
// k: bit 0 says which phosphor picture is the newest, bit 1 which light picture
static std::vector<int> crtReads(int p, int k) {
    const int phosphor = CT_PHOS0 + (k & 1), phosphorOld = CT_PHOS1 - (k & 1);
    const int light = CT_LIGHT0 + (k >> 1), lightOld = CT_LIGHT1 - (k >> 1);
    const int lamps = CT_LAMPS0 + (k >> 1), lampsOld = CT_LAMPS1 - (k >> 1);
    if (p > CP_PD0 && p <= CP_PD4) return { CT_P0 + p - CP_PD1 };
    if (p >= CP_PU3 && p <= CP_PU1) return { CT_P4 - (p - CP_PU3) };
    if (p > CP_BD0 && p <= CP_BD4) return { CT_B0 + p - CP_BD1 };
    if (p >= CP_BU3 && p <= CP_BU0) return { CT_B4 - (p - CP_BU3) };
    switch (p) {
    case CP_SIGNAL:   return { -1 };
    case CP_PHOSPHOR: return { CT_SIGNAL, phosphorOld };
    case CP_PD0:      return { phosphor };
    case CP_HALO:     return { CT_P0, CT_P1 };
    case CP_SCREEN:   return { phosphor, CT_HALO, lamps };
    case CP_LIGHT:    return { CT_SCREEN, lightOld };
    case CP_LAMPS:    return { light, lampsOld };
    case CP_SPILL:    return { light };
    case CP_GLASS:    return { CT_SCREEN, CT_GLASS };
    case CP_FRAME:    return { CT_LIT, CT_COLOR, CT_REACH, CT_SPILL, light, lamps };
    case CP_BD0:      return { CT_SCENE };
    case CP_OUTPUT:   return { CT_SCENE, CT_B0 };
    }
    return {};
}
static const int CRT_READS = 6;                            // the most that any pass reads; the shaders have texA to texF
static void crtBindAll() {
    std::vector<VkDescriptorImageInfo> infos;
    std::vector<VkWriteDescriptorSet> writes;
    infos.reserve(4 * CP_N * CRT_READS);
    for (int k = 0; k < 4; k++) for (int p = 0; p < CP_N; p++) {
        const auto reads = crtReads(p, k);
        for (int s = 0; s < CRT_READS; s++) {
            const int t = s < (int)reads.size() ? reads[s] : CT_SIGNAL;
            infos.push_back({ C.sm, t < 0 ? V.picView : C.view[t], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL });
            VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            w.dstSet = C.set[k][p]; w.dstBinding = s + 1; w.descriptorCount = 1;
            w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &infos.back();
            writes.push_back(w);
        }
    }
    vkUpdateDescriptorSets(V.dev, (uint32_t)writes.size(), writes.data(), 0, 0);
}
static void crtDrop(int t) { vkDestroyImageView(V.dev, C.view[t], 0); vkDestroyImage(V.dev, C.img[t], 0); vkFreeMemory(V.dev, C.mem[t], 0); }
// Nothing is on the graphics card when these are called: vkrReady() and vkrShot() have waited.
static void crtDesktop() {                                 // the desktop has another size
    for (int t : { CT_SIGNAL, CT_PHOS0, CT_PHOS1 }) { crtDrop(t); crtTarget(t, SW, SH); }
    C.blank = true; C.held = false;
    if (C.size[CT_SCENE].width) crtBindAll();              // otherwise crtResize() is about to do it
}
static void crtResize(VkExtent2D e, double now) {
    if (C.size[CT_SCENE].width == e.width && C.size[CT_SCENE].height == e.height) return;
    if (C.size[CT_SCENE].width) for (int t = CT_SIZED; t < CT_N; t++) crtDrop(t);
    for (int t : { CT_SCREEN, CT_SCENE, CT_LIT, CT_COLOR, CT_REACH }) crtTarget(t, e.width, e.height);
    crtTarget(CT_GLASS, (e.width + 1) / 2, (e.height + 1) / 2);
    for (int i = 0; i < 5; i++) crtTarget(CT_B0 + i, e.width >> (2 + i), e.height >> (2 + i));
    crtBindAll();
    C.baked = 0; C.changedAt = now; C.calm = false;
    C.slow = 0; C.seen = 0; if (!g_crtQual) C.q = 3;       // a new size, a new try
}

// ------------------------------------------------------------------ pipelines
static void crtOutputPipe() {                              // again when the monitor changes between SDR and HDR
    if (C.pipe[CP_OUTPUT]) vkDestroyPipeline(V.dev, C.pipe[CP_OUTPUT], 0);
    C.pipe[CP_OUTPUT] = makePipe(SPV_CRT_OUTPUT, sizeof SPV_CRT_OUTPUT, { V.fmt }, C.pl);
}
static void crtPipes() {
    const VkFormat F = VK_FORMAT_R16G16B16A16_SFLOAT;
    const int OVER = 2;                                    // drawn over what is there, with alpha as its cover
#define CRTPIPE(p, n, blend) C.pipe[p] = makePipe(SPV_CRT_##n, sizeof SPV_CRT_##n, { F }, C.pl, blend)
    CRTPIPE(CP_SIGNAL, SIGNAL, 0);   CRTPIPE(CP_PHOSPHOR, PHOSPHOR, 0);
    CRTPIPE(CP_PD0, DOWN, 0);        CRTPIPE(CP_PU3, UP, OVER);        CRTPIPE(CP_HALO, HALO, 0);
    CRTPIPE(CP_SCREEN, SCREEN, 0);   CRTPIPE(CP_LIGHT, LIGHT, 0);      CRTPIPE(CP_LAMPS, LAMPS, 0);  CRTPIPE(CP_SPILL, SPILL, 0);
    CRTPIPE(CP_GLASS, GLASS, 0);     CRTPIPE(CP_FRAME, FRAME, OVER);   CRTPIPE(CP_BAKEGLASS, BAKEGLASS, 0);
#undef CRTPIPE
    for (int p : { CP_PD1, CP_PD2, CP_PD3, CP_PD4, CP_BD0, CP_BD1, CP_BD2, CP_BD3, CP_BD4 }) C.pipe[p] = C.pipe[CP_PD0];
    for (int p : { CP_PU2, CP_PU1, CP_BU3, CP_BU2, CP_BU1, CP_BU0 }) C.pipe[p] = C.pipe[CP_PU3];
    C.pipe[CP_BAKE] = makePipe(SPV_CRT_BAKE, sizeof SPV_CRT_BAKE, { crtFormat(CT_LIT), crtFormat(CT_COLOR), crtFormat(CT_REACH) }, C.pl);
    crtOutputPipe();
}
// Every pass has a set of its own for each of the four states of cur and lit: the materials, then texA to texF
static void crtSets() {
    const uint32_t bindings = CRT_READS + 1, sets = 4 * CP_N;
    VkDescriptorSetLayoutBinding lb[bindings] = {};
    for (uint32_t i = 0; i < bindings; i++) {
        const VkDescriptorType type = i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        lb[i] = { i, type, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
    }
    VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    dli.bindingCount = bindings; dli.pBindings = lb;
    VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &C.dsl));

    VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, sets * CRT_READS }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sets } };
    VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    dpi.maxSets = sets; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps;
    VkDescriptorPool pool;
    VKC(vkCreateDescriptorPool(V.dev, &dpi, 0, &pool));

    for (auto& state : C.set) for (auto& set : state) {
        VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        dai.descriptorPool = pool; dai.descriptorSetCount = 1; dai.pSetLayouts = &C.dsl;
        VKC(vkAllocateDescriptorSets(V.dev, &dai, &set));
        VkDescriptorBufferInfo bi = { C.ubo, 0, sizeof(CrtMat) };
        VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
        w.dstSet = set; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w.pBufferInfo = &bi;
        vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0);
    }
}
static void crtInit(VkSampler sm) {
    C.sm = sm;
    void* map;
    makeBuffer(sizeof(CrtMat), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, C.ubo, &map);
    C.mat = (CrtMat*)map;
    for (int t = 0; t < CT_SIZED; t++) if (t <= CT_PHOS1) crtTarget(t, SW, SH); else crtTarget(t, C.size[t].width, C.size[t].height);
    crtSets();

    VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(StepPC) };
    VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pli.setLayoutCount = 1; pli.pSetLayouts = &C.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr;
    VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &C.pl));
    crtPipes();

    if (V.tick > 0) {
        VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO };
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = CM_N + 1;
        VKC(vkCreateQueryPool(V.dev, &qi, 0, &C.qp));
    }
}
