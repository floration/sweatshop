// crt.h - the television. Included by vk.h, which has the device, the uploaded desktop (V.pic) and the window's pictures.
//
//   desktop -> signal -> phosphor -> glow (4 blurs)          at the size of the desktop and smaller
//                           |          |
//                         screen + glass + frame  -> output  at the size of the window
//
// Screen, glass and frame are three separate shaders that only meet in the "scene" picture: each can be left out (g_crtParts).
// All looks are numbers in CrtMat; crtMaterial() is the place to change them. Everything between is linear light, 16 bit float.
#pragma once
#define CRTSPV(n) static const uint32_t SPV_CRT_##n[] =
CRTSPV(SIGNAL)
#include "spv/crt_signal.frag.inc"
;
CRTSPV(PHOSPHOR)
#include "spv/crt_phosphor.frag.inc"
;
CRTSPV(GLOW)
#include "spv/crt_glow.frag.inc"
;
CRTSPV(SCREEN)
#include "spv/crt_screen.frag.inc"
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
struct CrtMat { float win[4], pic[4], tube[4], arc[4], beam[4], mask[4], glow[4], conv[4], sync[4], sig[4], keep[4], power[4], cab[4], seed[4]; };   // same order as in crt_common.glsl
struct GlowPC { float size[2], along[2], across[2], sharp; };
enum { CT_SIGNAL, CT_PHOS0, CT_PHOS1, CT_NEAR0, CT_NEAR, CT_FAR0, CT_FAR, CT_SCENE, CT_N };          // render textures
enum { CP_SIGNAL, CP_PHOSPHOR, CP_NEAR0, CP_NEAR, CP_FAR0, CP_FAR, CP_SCREEN, CP_GLASS, CP_FRAME, CP_OUTPUT, CP_N };   // passes
enum { CRT_SCREEN = 1, CRT_GLASS = 2, CRT_FRAME = 4, CRT_ALL = 7 };
static struct Crt {
    VkImage img[CT_N]; VkImageView view[CT_N]; VkDeviceMemory mem[CT_N]; VkExtent2D size[CT_N] = { { SW, SH }, { SW, SH }, { SW, SH }, { 256, 192 }, { 256, 192 }, { 64, 48 }, { 64, 48 }, { 0, 0 } };
    VkDescriptorSetLayout dsl; VkPipelineLayout pl; VkPipeline pipe[CP_N]; VkDescriptorSet set[2][CP_N]; VkBuffer ubo; CrtMat* mat; VkSampler sm;
    int cur = 0; bool blank = true, held = false; double last = 0;   // cur: which phosphor picture is the newest. blank: layouts are still undefined. held: the other one can be used
} C;
static int g_crtParts = CRT_ALL, g_crtMask = 1; static bool g_crtCable = true; static double g_crtNow = -1;   // g_crtNow: the self test's own clock, in seconds

static const float TUBE_ASP = (float)SW / SH, TUBE_PAST = .012f;
// From a place in the window (half screen heights from the middle) to a place on the picture, -1..1. The same as tubeAt() in crt_common.glsl
static const float TUBE_R = 5.8f, TUBE_EYE = 7.f, TUBE_YOKE = .005f;   // in half screen heights. A smaller R is a rounder tube
static void onGlass(float px, float py, float n[3]) { const float R = TUBE_R, D = TUBE_EYE, a = px * px + py * py + D * D, b = (D + R) * D, c = D * (D + 2 * R), t = (b - sqrtf(std::max(b * b - a * c, 0.f))) / a; n[0] = px * t / R; n[1] = py * t / R; n[2] = (D + R - D * t) / R; }
static void tubeArc(float& ax, float& ay) { float n[3]; onGlass(TUBE_ASP, 0, n); ax = atan2f(n[0], n[2]); onGlass(0, 1, n); ay = atan2f(n[1], n[2]); }   // so that the picture is exactly as wide and high as fitPicture() says
static void tubeAt(float px, float py, float& u, float& v) { static float ax = 0, ay = 0; if (ax == 0) tubeArc(ax, ay); float n[3]; onGlass(px, py, n); const float a = atan2f(n[0], n[2]) / ax, b = atan2f(n[1], n[2]) / ay; u = a * (1 + TUBE_YOKE * b * b); v = b * (1 + TUBE_YOKE * a * a); }

static void crtMaterial(CrtMat& m, VkExtent2D e, float dt) {
    auto S = [](float* p, float a, float b, float c, float d) { p[0] = a; p[1] = b; p[2] = c; p[3] = d; }; m = CrtMat();
    float ox, oy, sw, sh; fitPicture((float)e.width, (float)e.height, ox, oy, sw, sh); const float dots = sh / SH;
    // A scan line needs 2.4 window dots to be seen. The desktop has 768 rows, so on a small window the beam paints two or three rows
    // at once; from about 1840 picture dots in height (a 4K monitor) every row has a line of its own.
    const float rows = clampv(ceilf(2.4f / std::max(dots, .1f)), 1.f, 8.f), pitch = std::max(3.f, floorf(sh / 420 + .5f));
    S(m.win, (float)e.width, (float)e.height, ox, oy); S(m.pic, sw, sh, rows, dt);
    float ax, ay; tubeArc(ax, ay); S(m.tube, TUBE_R, TUBE_EYE, TUBE_YOKE, .040f); S(m.arc, ax, ay, TUBE_PAST, 3.4e-4f);
    S(m.beam, .30f, .47f, .97f, 2.25f); S(m.mask, (float)g_crtMask, g_crtMask == 0 ? std::max(4.f, pitch) : pitch, .31f, g_crtMask == 1 ? 1.f : 0.f);
    S(m.glow, .055f, .016f, .0020f, .32f);
    // the faults of the tube: the guns, the phosphor (time constants in seconds) and the power supply
    static Rng r(9797); const double t = C.last; auto wave = [&](double hz) { return (float)sin(fmod(t * hz, 1.) * 6.283185307); };
    S(m.conv, .30f, -.10f, -.27f, .12f); S(m.keep, expf(-dt / .0085f), expf(-dt / .0100f), expf(-dt / .0065f), C.held ? expf(-dt / .055f) : 0);
    S(m.power, 1 + .0022f * wave(9.7) + .0030f * wave(.41) + .0025f * (r.f() - .5f), .008f, (float)fmod(t * .11, 1.), g_on * g_on);
    // the faults of the cable, which can be replaced by a good one in Display, Monitor
    if (g_crtCable) { S(m.sync, .11f, .16f, .9f, (float)fmod(t * 1.3, 6.283185307)); S(m.sig, .016f, .030f, 11.f, .055f); }
    const float hw = e.width / sh, hh = e.height / sh, cw = std::min(hw, TUBE_ASP + .78f); S(m.cab, cw, hh, .035f, cw > TUBE_ASP + .34f ? 1.f : 0.f);
    S(m.seed, r.f(), r.f(), r.f(), r.f());
}
static void crtTarget(int t, uint32_t w, uint32_t h) { C.size[t] = { w, h }; makeImage(w, h, VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, C.img[t], C.view[t], &C.mem[t]); }
static void crtBind(VkDescriptorSet s, int slot, VkImageView v) { VkDescriptorImageInfo ii = { C.sm, v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = s; w.dstBinding = slot; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii; vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0); }
// The scene is as large as the window. Nothing is on the graphics card when this is called: vkrReady() and vkrShot() have waited.
static void crtResize(VkExtent2D e) {
    if (C.size[CT_SCENE].width == e.width && C.size[CT_SCENE].height == e.height) return;
    if (C.size[CT_SCENE].width) { vkDestroyImageView(V.dev, C.view[CT_SCENE], 0); vkDestroyImage(V.dev, C.img[CT_SCENE], 0); vkFreeMemory(V.dev, C.mem[CT_SCENE], 0); }
    crtTarget(CT_SCENE, e.width, e.height); for (auto& s : C.set) crtBind(s[CP_OUTPUT], 1, C.view[CT_SCENE]);
}
static void crtInit(VkSampler sm) {
    C.sm = sm; void* map; makeBuffer(sizeof(CrtMat), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, C.ubo, &map); C.mat = (CrtMat*)map; for (int t = 0; t < CT_SCENE; t++) crtTarget(t, C.size[t].width, C.size[t].height);
    VkDescriptorSetLayoutBinding lb[4] = {}; for (int i = 0; i < 4; i++) lb[i] = { (uint32_t)i, i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
    VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = 4; dli.pBindings = lb; VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &C.dsl));
    const uint32_t N = 2 * CP_N; VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, N * 3 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, N } }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = N; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps; VkDescriptorPool dp; VKC(vkCreateDescriptorPool(V.dev, &dpi, 0, &dp));
    VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(GlowPC) }; VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &C.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &C.pl));
    // one set of pictures for each pass, twice, because the two phosphor pictures take turns
    for (int k = 0; k < 2; k++) for (int p = 0; p < CP_N; p++) {
        VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &C.dsl; VKC(vkAllocateDescriptorSets(V.dev, &dai, &C.set[k][p]));
        VkDescriptorBufferInfo bi = { C.ubo, 0, sizeof(CrtMat) }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = C.set[k][p]; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w.pBufferInfo = &bi; vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0);
        const int now = CT_PHOS0 + k, old = CT_PHOS1 - k, a = p == CP_PHOSPHOR ? CT_SIGNAL : p == CP_NEAR ? CT_NEAR0 : p == CP_FAR0 ? CT_NEAR : p == CP_FAR ? CT_FAR0 : now;
        crtBind(C.set[k][p], 1, p == CP_SIGNAL ? V.picView : C.view[a]); crtBind(C.set[k][p], 2, C.view[p == CP_PHOSPHOR ? old : CT_NEAR]); crtBind(C.set[k][p], 3, C.view[CT_FAR]);
    }
    const VkFormat F = VK_FORMAT_R16G16B16A16_SFLOAT; auto P = [&](int p, const uint32_t* s, size_t n, VkFormat f, int blend = 0) { C.pipe[p] = makePipe(s, n, f, C.pl, blend); };
    P(CP_SIGNAL, SPV_CRT_SIGNAL, sizeof SPV_CRT_SIGNAL, F); P(CP_PHOSPHOR, SPV_CRT_PHOSPHOR, sizeof SPV_CRT_PHOSPHOR, F); P(CP_NEAR0, SPV_CRT_GLOW, sizeof SPV_CRT_GLOW, F); for (int p : { CP_NEAR, CP_FAR0, CP_FAR }) C.pipe[p] = C.pipe[CP_NEAR0];
    P(CP_SCREEN, SPV_CRT_SCREEN, sizeof SPV_CRT_SCREEN, F); P(CP_GLASS, SPV_CRT_GLASS, sizeof SPV_CRT_GLASS, F, 1); P(CP_FRAME, SPV_CRT_FRAME, sizeof SPV_CRT_FRAME, F, 2); P(CP_OUTPUT, SPV_CRT_OUTPUT, sizeof SPV_CRT_OUTPUT, V.fmt);
}
static void crtUse(VkCommandBuffer cb, int p) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pipe[p]); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pl, 0, 1, &C.set[C.cur][p], 0, 0); vkCmdDraw(cb, 3, 1, 0, 0); }
static void crtInto(VkCommandBuffer cb, int t) { imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT); beginDraw(cb, C.view[t], C.size[t]); }
static void crtDone(VkCommandBuffer cb, int t) { vkCmdEndRendering(cb); imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT); }
static void crtGlow(VkCommandBuffer cb, int p, int from, int to, bool down) {   // steps of one dot of the target
    const VkExtent2D a = C.size[from], b = C.size[to]; GlowPC pc = { { (float)b.width, (float)b.height } }; pc.along[down] = 1.f / (down ? b.height : b.width); if (a.height != b.height) pc.across[1] = 1.f / a.height; pc.sharp = to == CT_NEAR || to == CT_NEAR0 ? .22f : .05f;
    crtInto(cb, to); vkCmdPushConstants(cb, C.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc); crtUse(cb, p); crtDone(cb, to);
}
// V.pic holds the desktop and can be read; dst is ready to be drawn into
static void crtRecord(VkCommandBuffer cb, VkImageView dst, VkExtent2D e) {
    crtResize(e); const double now = g_crtNow >= 0 ? g_crtNow : nowMs() / 1000; const float dt = C.held ? (float)clampv(now - C.last, 0., 1.) : 1.f; C.last = now; crtMaterial(*C.mat, e, dt);
    if (C.blank) { C.blank = false; for (int t = 0; t < CT_SCENE; t++) imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT); }
    C.held = true; C.cur ^= 1; const int ph = CT_PHOS0 + C.cur;
    crtInto(cb, CT_SIGNAL); crtUse(cb, CP_SIGNAL); crtDone(cb, CT_SIGNAL); crtInto(cb, ph); crtUse(cb, CP_PHOSPHOR); crtDone(cb, ph);
    crtGlow(cb, CP_NEAR0, ph, CT_NEAR0, false); crtGlow(cb, CP_NEAR, CT_NEAR0, CT_NEAR, true); crtGlow(cb, CP_FAR0, CT_NEAR, CT_FAR0, false); crtGlow(cb, CP_FAR, CT_FAR0, CT_FAR, true);
    crtInto(cb, CT_SCENE); if (g_crtParts & CRT_SCREEN) crtUse(cb, CP_SCREEN); if (g_crtParts & CRT_GLASS) crtUse(cb, CP_GLASS); if (g_crtParts & CRT_FRAME) crtUse(cb, CP_FRAME); crtDone(cb, CT_SCENE);
    beginDraw(cb, dst, e); crtUse(cb, CP_OUTPUT); vkCmdEndRendering(cb);
}
