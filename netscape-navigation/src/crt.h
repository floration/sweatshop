// crt.h - the television. Included by vk.h, which has the device, the uploaded desktop (V.pic) and the window's pictures.
//
//   once for each window size:  bake (cabinet, room, desk, mug, duck: 3 pictures), bakeglass (half size)
//   every frame:
//     desktop -> signal -> phosphor -> down x5, up x3 -> halo                      at the size of the desktop and smaller
//                             '--------> screen <--------'                         what the phosphor shows, with beam and mask
//     screen -> light (48 x 36) -> lamps (2 x 2), spill (96 x 72)                  what the screen does to its surroundings, at most 80 times a second
//     screen -> glass -> frame                                                     into the "scene": first behind the glass, then the glass, then the cabinet
//     scene -> down x5, up x4 = bloom;  scene + bloom -> output                    exposure, then SDR or HDR numbers
//
// Screen, glass and frame can each be left out (g_crtParts). All looks are numbers in CrtMat; crtMaterial() is the place to change
// them. Everything between is linear light, 16 bit float, 1 = the white of the desktop, and nothing is cut off before "output".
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
struct CrtMat { float win[4], pic[4], tube[4], arc[4], beam[4], mask[4], glow[4], conv[4], sync[4], sig[4], keep[4], power[4], cab[4], seed[4], lamp[4], show[4], qual[4]; };   // same order as in crt_common.glsl
struct StepPC { float size[2], texel[2], k; };
enum { CT_SIGNAL, CT_PHOS0, CT_PHOS1, CT_P0, CT_P1, CT_P2, CT_P3, CT_P4, CT_HALO, CT_LIGHT0, CT_LIGHT1, CT_LAMPS0, CT_LAMPS1, CT_SPILL, CT_SIZED,   // render textures; those from CT_SIZED on follow the window
       CT_SCREEN = CT_SIZED, CT_SCENE, CT_B0, CT_B1, CT_B2, CT_B3, CT_B4, CT_LIT, CT_COLOR, CT_REACH, CT_GLASS, CT_N };
enum { CP_SIGNAL, CP_PHOSPHOR, CP_PD0, CP_PD1, CP_PD2, CP_PD3, CP_PD4, CP_PU3, CP_PU2, CP_PU1, CP_HALO, CP_SCREEN, CP_LIGHT, CP_LAMPS, CP_SPILL, CP_GLASS, CP_FRAME,       // passes
       CP_BD0, CP_BD1, CP_BD2, CP_BD3, CP_BD4, CP_BU3, CP_BU2, CP_BU1, CP_BU0, CP_OUTPUT, CP_BAKE, CP_BAKEGLASS, CP_N };
enum { CRT_SCREEN = 1, CRT_GLASS = 2, CRT_FRAME = 4, CRT_ALL = 7 };
enum { CM_BAKE, CM_SIGNAL, CM_HALO, CM_SCREEN, CM_LIGHT, CM_GLASS, CM_BLOOM, CM_OUTPUT, CM_N };      // what is timed
static const char* const CM_NAME[CM_N] = { "bake", "signal", "halation", "screen", "light", "glass and frame", "bloom", "output" };
static struct Crt {
    VkImage img[CT_N]; VkImageView view[CT_N]; VkDeviceMemory mem[CT_N]; VkExtent2D size[CT_N] = { { SW, SH }, { SW, SH }, { SW, SH }, { 256, 192 }, { 128, 96 }, { 64, 48 }, { 32, 24 }, { 16, 12 }, { 256, 192 }, { 48, 36 }, { 48, 36 }, { 2, 2 }, { 2, 2 }, { 96, 72 } };
    VkDescriptorSetLayout dsl; VkPipelineLayout pl; VkPipeline pipe[CP_N]; VkDescriptorSet set[4][CP_N]; VkBuffer ubo; CrtMat* mat; VkSampler sm; VkQueryPool qp = 0;
    int cur = 0, lit = 0; bool blank = true, held = false; double last = 0;   // cur, lit: which phosphor and which light picture is the newest. blank: layouts are still undefined. held: the older ones can be used
    int baked = 0; double sizedAt = 0, litAt = 0; bool asked = false; float ms[CM_N] = {}, all = 0; int q = 3, seen = 0; double slow = 0; long long lights = 0, bakes = 0;   // baked: samples across a dot, 0 = not yet
} C;
static int g_crtParts = CRT_ALL, g_crtMask = 1, g_crtQual = 0; static bool g_crtCable = true; static double g_crtNow = -1;   // g_crtQual: 0 finds out, 1 low, 2 medium, 3 high. g_crtNow: the self test's own clock, in seconds

static const float TUBE_ASP = (float)SW / SH, TUBE_PAST = .012f;
// From a place in the window (half screen heights from the middle) to a place on the picture, -1..1. The same as tubeAt() in crt_common.glsl
static const float TUBE_R = 5.8f, TUBE_EYE = 7.f, TUBE_YOKE = .005f;   // in half screen heights. A smaller R is a rounder tube
static void onGlass(float px, float py, float n[3]) { const float R = TUBE_R, D = TUBE_EYE, a = px * px + py * py + D * D, b = (D + R) * D, c = D * (D + 2 * R), t = (b - sqrtf(std::max(b * b - a * c, 0.f))) / a; n[0] = px * t / R; n[1] = py * t / R; n[2] = (D + R - D * t) / R; }
static void tubeArc(float& ax, float& ay) { float n[3]; onGlass(TUBE_ASP, 0, n); ax = atan2f(n[0], n[2]); onGlass(0, 1, n); ay = atan2f(n[1], n[2]); }   // so that the picture is exactly as wide and high as fitPicture() says
static void tubeAt(float px, float py, float& u, float& v) { static float ax = 0, ay = 0; if (ax == 0) tubeArc(ax, ay); float n[3]; onGlass(px, py, n); const float a = atan2f(n[0], n[2]) / ax, b = atan2f(n[1], n[2]) / ay; u = a * (1 + TUBE_YOKE * b * b); v = b * (1 + TUBE_YOKE * a * a); }

static void crtMaterial(CrtMat& m, VkExtent2D e, float dt, float dtLight, int bake) {
    auto S = [](float* p, float a, float b, float c, float d) { p[0] = a; p[1] = b; p[2] = c; p[3] = d; }; m = CrtMat();
    float ox, oy, sw, sh; fitPicture((float)e.width, (float)e.height, ox, oy, sw, sh); const float dots = sh / SH;
    // A scan line needs 2.4 window dots to be seen. The desktop has 768 rows, so on a small window the beam paints two or three rows
    // at once; from about 1840 picture dots in height (a 4K monitor) every row has a line of its own. That costs three times the samples, so not in low quality.
    const float rows = clampv(ceilf(2.4f / std::max(dots, .1f)), C.q > 1 ? 1.f : 2.f, 8.f), pitch = std::max(3.f, floorf(sh / 420 + .5f));
    S(m.win, (float)e.width, (float)e.height, ox, oy); S(m.pic, sw, sh, rows, dt);
    float ax, ay; tubeArc(ax, ay); S(m.tube, TUBE_R, TUBE_EYE, TUBE_YOKE, .040f); S(m.arc, ax, ay, TUBE_PAST, 3.4e-4f);
    S(m.beam, .30f, .47f, 1.f, 2.25f); S(m.mask, (float)g_crtMask, g_crtMask == 0 ? std::max(4.f, pitch) : pitch, .31f, g_crtMask == 1 ? 1.f : 0.f);
    S(m.glow, .060f, .30f, .0024f, .32f);
    // the faults of the tube: the guns, the phosphor (time constants in seconds) and the power supply
    static Rng r(9797); const double t = C.last; auto wave = [&](double hz) { return (float)sin(fmod(t * hz, 1.) * 6.283185307); };
    S(m.conv, .30f, -.10f, -.27f, .12f); S(m.keep, expf(-dt / .0092f), expf(-dt / .0098f), expf(-dt / .0084f), C.held ? expf(-dt / .055f) : 0);
    S(m.power, 1 + .0022f * wave(9.7) + .0030f * wave(.41) + .0025f * (r.f() - .5f), .008f, (float)fmod(t * .11, 1.), g_on * g_on);
    // the faults of the cable, which can be replaced by a good one in Display, Monitor
    if (g_crtCable) { S(m.sync, .11f, .16f, .9f, (float)fmod(t * 1.3, 6.283185307)); S(m.sig, .016f, .030f, 11.f, .055f); }
    const float hw = e.width / sh, hh = e.height / sh, cw = std::min(hw, TUBE_ASP + .46f); S(m.cab, cw, std::min(hh, 1.155f), .035f, cw > TUBE_ASP + .34f ? 1.f : 0.f);
    S(m.seed, r.f(), r.f(), r.f(), r.f());
    // light on the surroundings: the bezel follows the screen within 55 ms, the room within a tenth of a second
    const bool known = C.held; S(m.lamp, known ? 1 - expf(-dtLight / .055f) : 1, known ? 1 - expf(-dtLight / .100f) : 1, known ? 1.f : 0.f, 1);
    S(m.show, 1, C.q > 1 ? .045f : 0, V.hdr.on ? V.hdr.white / 80 : 0, V.hdr.peak / 80); S(m.qual, (float)C.q, (float)bake, hw, g_crtParts & CRT_GLASS ? 0.f : 1.f);
}
static VkFormat crtFormat(int t) { return t == CT_COLOR || t == CT_REACH ? VK_FORMAT_R8G8B8A8_UNORM : VK_FORMAT_R16G16B16A16_SFLOAT; }
static void crtTarget(int t, uint32_t w, uint32_t h) { C.size[t] = { std::max(1u, w), std::max(1u, h) }; makeImage(C.size[t].width, C.size[t].height, crtFormat(t), VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, C.img[t], C.view[t], &C.mem[t]); }
// what each pass reads, in the order texA, texB...; k: bit 0 the newest phosphor picture, bit 1 the newest light picture. -1 is the desktop
static std::vector<int> crtReads(int p, int k) {
    const int ph = CT_PHOS0 + (k & 1), light = CT_LIGHT0 + (k >> 1), lamps = CT_LAMPS0 + (k >> 1);
    if (p == CP_PD0) return { ph }; if (p > CP_PD0 && p <= CP_PD4) return { CT_P0 + p - CP_PD1 }; if (p >= CP_PU3 && p <= CP_PU1) return { CT_P4 - (p - CP_PU3) }; if (p == CP_BD0) return { CT_SCENE }; if (p > CP_BD0 && p <= CP_BD4) return { CT_B0 + p - CP_BD1 }; if (p >= CP_BU3 && p <= CP_BU0) return { CT_B4 - (p - CP_BU3) };
    switch (p) { case CP_SIGNAL: return { -1 }; case CP_PHOSPHOR: return { CT_SIGNAL, CT_PHOS1 - (k & 1) }; case CP_HALO: return { CT_P0, CT_P1 }; case CP_SCREEN: return { ph, CT_HALO, lamps }; case CP_LIGHT: return { CT_SCREEN, CT_LIGHT1 - (k >> 1) }; case CP_LAMPS: return { light, CT_LAMPS1 - (k >> 1) }; case CP_SPILL: return { light };
        case CP_GLASS: return { CT_SCREEN, CT_GLASS }; case CP_FRAME: return { CT_LIT, CT_COLOR, CT_REACH, CT_SPILL, light, lamps }; case CP_OUTPUT: return { CT_SCENE, CT_B0 }; } return {};
}
static void crtBindAll() {
    std::vector<VkDescriptorImageInfo> ii; ii.reserve(4 * CP_N * 6); std::vector<VkWriteDescriptorSet> ws;
    for (int k = 0; k < 4; k++) for (int p = 0; p < CP_N; p++) { auto r = crtReads(p, k); for (int s = 0; s < 6; s++) { const int t = s < (int)r.size() ? r[s] : CT_SIGNAL; ii.push_back({ C.sm, t < 0 ? V.picView : C.view[t], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }); VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = C.set[k][p]; w.dstBinding = s + 1; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; w.pImageInfo = &ii.back(); ws.push_back(w); } }
    vkUpdateDescriptorSets(V.dev, (uint32_t)ws.size(), ws.data(), 0, 0);
}
// Nothing is on the graphics card when this is called: vkrReady() and vkrShot() have waited.
static void crtResize(VkExtent2D e, double now) {
    if (C.size[CT_SCENE].width == e.width && C.size[CT_SCENE].height == e.height) return;
    if (C.size[CT_SCENE].width) for (int t = CT_SIZED; t < CT_N; t++) { vkDestroyImageView(V.dev, C.view[t], 0); vkDestroyImage(V.dev, C.img[t], 0); vkFreeMemory(V.dev, C.mem[t], 0); }
    for (int t : { CT_SCREEN, CT_SCENE, CT_LIT, CT_COLOR, CT_REACH }) crtTarget(t, e.width, e.height); crtTarget(CT_GLASS, (e.width + 1) / 2, (e.height + 1) / 2); for (int i = 0; i < 5; i++) crtTarget(CT_B0 + i, e.width >> (2 + i), e.height >> (2 + i));
    crtBindAll(); C.baked = 0; C.sizedAt = now; C.slow = 0; C.seen = 0; if (!g_crtQual) C.q = 3;
}
static void crtOutputPipe() { if (C.pipe[CP_OUTPUT]) vkDestroyPipeline(V.dev, C.pipe[CP_OUTPUT], 0); C.pipe[CP_OUTPUT] = makePipe(SPV_CRT_OUTPUT, sizeof SPV_CRT_OUTPUT, { V.fmt }, C.pl); }   // again when the monitor changes between SDR and HDR
static void crtInit(VkSampler sm) {
    C.sm = sm; void* map; makeBuffer(sizeof(CrtMat), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, C.ubo, &map); C.mat = (CrtMat*)map; for (int t = 0; t < CT_SIZED; t++) crtTarget(t, C.size[t].width, C.size[t].height);
    const int NB = 7; VkDescriptorSetLayoutBinding lb[NB] = {}; for (int i = 0; i < NB; i++) lb[i] = { (uint32_t)i, i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
    VkDescriptorSetLayoutCreateInfo dli = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dli.bindingCount = NB; dli.pBindings = lb; VKC(vkCreateDescriptorSetLayout(V.dev, &dli, 0, &C.dsl));
    const uint32_t N = 4 * CP_N; VkDescriptorPoolSize ps[2] = { { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, N * 6 }, { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, N } }; VkDescriptorPoolCreateInfo dpi = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dpi.maxSets = N; dpi.poolSizeCount = 2; dpi.pPoolSizes = ps; VkDescriptorPool dp; VKC(vkCreateDescriptorPool(V.dev, &dpi, 0, &dp));
    VkPushConstantRange pcr = { VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(StepPC) }; VkPipelineLayoutCreateInfo pli = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; pli.setLayoutCount = 1; pli.pSetLayouts = &C.dsl; pli.pushConstantRangeCount = 1; pli.pPushConstantRanges = &pcr; VKC(vkCreatePipelineLayout(V.dev, &pli, 0, &C.pl));
    for (auto& s : C.set) for (auto& d : s) { VkDescriptorSetAllocateInfo dai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; dai.descriptorPool = dp; dai.descriptorSetCount = 1; dai.pSetLayouts = &C.dsl; VKC(vkAllocateDescriptorSets(V.dev, &dai, &d)); VkDescriptorBufferInfo bi = { C.ubo, 0, sizeof(CrtMat) }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = d; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w.pBufferInfo = &bi; vkUpdateDescriptorSets(V.dev, 1, &w, 0, 0); }
    const VkFormat F = VK_FORMAT_R16G16B16A16_SFLOAT;
#define CRTPIPE(p, n, blend) C.pipe[p] = makePipe(SPV_CRT_##n, sizeof SPV_CRT_##n, { F }, C.pl, blend)
    CRTPIPE(CP_SIGNAL, SIGNAL, 0); CRTPIPE(CP_PHOSPHOR, PHOSPHOR, 0); CRTPIPE(CP_PD0, DOWN, 0); CRTPIPE(CP_PU3, UP, 2); CRTPIPE(CP_HALO, HALO, 0); CRTPIPE(CP_SCREEN, SCREEN, 0); CRTPIPE(CP_LIGHT, LIGHT, 0); CRTPIPE(CP_LAMPS, LAMPS, 0); CRTPIPE(CP_SPILL, SPILL, 0); CRTPIPE(CP_GLASS, GLASS, 0); CRTPIPE(CP_FRAME, FRAME, 2); CRTPIPE(CP_BAKEGLASS, BAKEGLASS, 0);
    for (int p : { CP_PD1, CP_PD2, CP_PD3, CP_PD4, CP_BD0, CP_BD1, CP_BD2, CP_BD3, CP_BD4 }) C.pipe[p] = C.pipe[CP_PD0]; for (int p : { CP_PU2, CP_PU1, CP_BU3, CP_BU2, CP_BU1, CP_BU0 }) C.pipe[p] = C.pipe[CP_PU3];
    C.pipe[CP_BAKE] = makePipe(SPV_CRT_BAKE, sizeof SPV_CRT_BAKE, { crtFormat(CT_LIT), crtFormat(CT_COLOR), crtFormat(CT_REACH) }, C.pl); crtOutputPipe();
    if (V.tick > 0) { VkQueryPoolCreateInfo qi = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qi.queryType = VK_QUERY_TYPE_TIMESTAMP; qi.queryCount = CM_N + 1; VKC(vkCreateQueryPool(V.dev, &qi, 0, &C.qp)); }
}
static void crtUse(VkCommandBuffer cb, int p) { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pipe[p]); vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pl, 0, 1, &C.set[C.cur | C.lit << 1][p], 0, 0); vkCmdDraw(cb, 3, 1, 0, 0); }
static void crtInto(VkCommandBuffer cb, std::initializer_list<int> ts, bool keep = false) {   // keep: draw over what is there
    std::vector<VkImageView> v; for (int t : ts) { v.push_back(C.view[t]); imgBarrier(cb, C.img[t], keep ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | (keep ? VK_ACCESS_COLOR_ATTACHMENT_READ_BIT : 0), VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT); }
    beginDraw(cb, v.data(), (uint32_t)v.size(), C.size[*ts.begin()], keep);
}
static void crtDone(VkCommandBuffer cb, std::initializer_list<int> ts) { vkCmdEndRendering(cb); for (int t : ts) imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT); }
static void crtPass(VkCommandBuffer cb, int p, int t) { crtInto(cb, { t }); crtUse(cb, p); crtDone(cb, { t }); }
static void crtStep(VkCommandBuffer cb, int p, int from, int to, bool up, float k) { const VkExtent2D a = C.size[from], b = C.size[to]; StepPC pc = { { (float)b.width, (float)b.height }, { 1.f / a.width, 1.f / a.height }, k }; crtInto(cb, { to }, up); vkCmdPushConstants(cb, C.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc); crtUse(cb, p); crtDone(cb, { to }); }
static void crtMark(VkCommandBuffer cb, int i) { if (C.qp) vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, C.qp, i); }
// How long did the last frame take on the graphics card? When nobody has chosen a quality, one that is too slow is lowered.
static void crtTiming(VkCommandBuffer cb) {
    if (!C.qp) { if (!g_crtQual) C.q = 2; } else if (C.asked) { uint64_t t[CM_N + 1]; if (vkGetQueryPoolResults(V.dev, C.qp, 0, CM_N + 1, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) { C.all = 0; for (int i = 0; i < CM_N; i++) { C.ms[i] = (float)((t[i + 1] - t[i]) & V.tickMask) * V.tick * 1e-6f; if (i != CM_BAKE) C.all += C.ms[i]; } C.seen++; if (C.seen > 30) C.slow = C.slow ? C.slow * .97 + C.all * .03 : C.all; if (!g_crtQual && C.seen > 120 && C.slow > 6 && C.q > 1) { C.q--; C.seen = 0; C.slow = 0; } } }
    if (g_crtQual) C.q = g_crtQual; if (C.qp) { vkCmdResetQueryPool(cb, C.qp, 0, CM_N + 1); C.asked = true; }
}
// V.pic holds the desktop and can be read; dst is ready to be drawn into
static void crtRecord(VkCommandBuffer cb, VkImageView dst, VkExtent2D e) {
    const double now = g_crtNow >= 0 ? g_crtNow : nowMs() / 1000; crtTiming(cb); crtResize(e, now);
    // while somebody drags the edge of the window, one quick sample is enough; the good picture follows when the window has settled
    const int good = std::max(2, C.q), bake = C.baked >= good ? 0 : g_crtNow >= 0 || now - C.sizedAt > .25 ? good : C.baked ? 0 : 1; const bool light = !C.held || now - C.litAt > (C.q > 1 ? .0125 : .030) || now < C.litAt;
    const float dt = C.held ? (float)clampv(now - C.last, 0., 1.) : 1.f, dtLight = (float)clampv(now - C.litAt, 0., 1.); C.last = now; if (light) C.litAt = now; crtMaterial(*C.mat, e, dt, dtLight, std::max(1, bake)); C.cur ^= 1; const int ph = CT_PHOS0 + C.cur; crtMark(cb, 0);
    if (C.blank) { C.blank = false; for (int t = 0; t < CT_SIZED; t++) imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT); }
    if (bake) { C.baked = bake; C.bakes++; crtInto(cb, { CT_LIT, CT_COLOR, CT_REACH }); crtUse(cb, CP_BAKE); crtDone(cb, { CT_LIT, CT_COLOR, CT_REACH }); crtPass(cb, CP_BAKEGLASS, CT_GLASS); } crtMark(cb, 1);
    crtPass(cb, CP_SIGNAL, CT_SIGNAL); crtPass(cb, CP_PHOSPHOR, ph); crtMark(cb, 2);
    crtStep(cb, CP_PD0, ph, CT_P0, false, 0); for (int i = 0; i < 4; i++) crtStep(cb, CP_PD1 + i, CT_P0 + i, CT_P1 + i, false, 4); for (int i = 0; i < 3; i++) crtStep(cb, CP_PU3 + i, CT_P4 - i, CT_P3 - i, true, .5f); crtPass(cb, CP_HALO, CT_HALO); crtMark(cb, 3);
    { float ox, oy, sw, sh; fitPicture((float)e.width, (float)e.height, ox, oy, sw, sh); const int m = (int)(sh * .02f) + 2, x = std::max(0, (int)ox - m), y = std::max(0, (int)oy - m); VkRect2D glass = { { x, y }, { std::min(e.width - x, (uint32_t)sw + 2 * m), std::min(e.height - y, (uint32_t)sh + 2 * m) } };   // nothing to do outside the glass
      crtInto(cb, { CT_SCREEN }); vkCmdSetScissor(cb, 0, 1, &glass); if (g_crtParts & CRT_SCREEN) crtUse(cb, CP_SCREEN); crtDone(cb, { CT_SCREEN }); crtMark(cb, 4);
      if (light) { C.lights++; C.lit ^= 1; crtPass(cb, CP_LIGHT, CT_LIGHT0 + C.lit); crtPass(cb, CP_LAMPS, CT_LAMPS0 + C.lit); crtPass(cb, CP_SPILL, CT_SPILL); } crtMark(cb, 5);
      crtInto(cb, { CT_SCENE }); vkCmdSetScissor(cb, 0, 1, &glass); crtUse(cb, CP_GLASS); const VkRect2D all = { { 0, 0 }, e }; vkCmdSetScissor(cb, 0, 1, &all); if (g_crtParts & CRT_FRAME) crtUse(cb, CP_FRAME); crtDone(cb, { CT_SCENE }); crtMark(cb, 6); }
    if (C.q > 1) { crtStep(cb, CP_BD0, CT_SCENE, CT_B0, false, 0); for (int i = 0; i < 4; i++) crtStep(cb, CP_BD1 + i, CT_B0 + i, CT_B1 + i, false, 4); for (int i = 0; i < 4; i++) crtStep(cb, CP_BU3 + i, CT_B4 - i, CT_B3 - i, true, i == 3 ? .70f : .55f); }
    else imgBarrier(cb, C.img[CT_B0], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT); crtMark(cb, 7);
    beginDraw(cb, &dst, 1, e); crtUse(cb, CP_OUTPUT); vkCmdEndRendering(cb); crtMark(cb, 8); C.held = true;
}
