// crt.h - the television. Included by vk.h, which has the device, the uploaded desktop (V.pic) and the window's pictures.
//
//   crt_params.h     every look that can be adjusted, in one table, and tv.txt
//   crt_tube.h       the shape of the glass, for the mouse
//   crt_power.h      the power button: the picture falls together, and comes back
//   crt_daylight.h   the time of day -> the light in the room
//   crt_material.h   settings -> the numbers the shaders read
//   crt_targets.h    pictures, passes, pipelines
//   crt.h            one frame, in order
//   crt_window.h     the window with the sliders
//
//   once for each window size, and when a baked setting changes:
//     bake (cabinet, wall, desk: 3 pictures), bakeglass (half size)
//   every frame:
//     desktop -> signal -> phosphor -> down x5, up x3 -> halo                      at the size of the desktop and smaller
//                             '--------> screen <--------'                         what the phosphor shows, with beam and mask
//     screen -> light (48 x 36) -> lamps (2 x 2), spill (96 x 72)                  what the screen does to its surroundings, at most 80 times a second
//     screen -> glass -> frame                                                     into the "scene": first behind the glass, then the glass, then the cabinet
//     scene -> down x5, up x4 = bloom;  scene + bloom -> output                    exposure, then SDR or HDR numbers
//
// Everything between is linear light, 16 bit float, 1 = the white of the desktop, and nothing is cut off before "output".
#pragma once

enum { CRT_SCREEN = 1, CRT_GLASS = 2, CRT_FRAME = 4, CRT_ALL = 7 };
static int g_crtParts = CRT_ALL;                           // the self test takes parts away; everybody else uses TV.show_glass and TV.show_cabinet
static int g_crtMask = 1;                                  // 0 dots, 1 stripes, 2 slots
static bool g_crtCable = true;                             // the signal has the faults of the cable
static int g_crtQual = 0;                                  // 0 finds out, 1 low, 2 medium, 3 high
static double g_crtNow = -1;                               // the self test's own clock, in seconds

#include "crt_params.h"
#include "crt_tube.h"
#include "crt_power.h"
#include "crt_daylight.h"
#include "crt_material.h"
#include "crt_targets.h"

// ------------------------------------------------------------------ drawing one pass
static void crtUse(VkCommandBuffer cb, int p) {
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pipe[p]);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, C.pl, 0, 1, &C.set[C.cur | C.lit << 1][p], 0, 0);
    vkCmdDraw(cb, 3, 1, 0, 0);
}
static void crtInto(VkCommandBuffer cb, std::initializer_list<int> targets, bool keep = false) {   // keep: draw over what is there
    const VkImageLayout from = keep ? VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED;
    const VkAccessFlags will = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | (keep ? VK_ACCESS_COLOR_ATTACHMENT_READ_BIT : 0);
    std::vector<VkImageView> views;
    for (int t : targets) {
        views.push_back(C.view[t]);
        imgBarrier(cb, C.img[t], from, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_SHADER_READ_BIT, will,
                   VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);
    }
    beginDraw(cb, views.data(), (uint32_t)views.size(), C.size[*targets.begin()], keep);
}
static void crtDone(VkCommandBuffer cb, std::initializer_list<int> targets) {
    vkCmdEndRendering(cb);
    for (int t : targets)
        imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
                   VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
}
static void crtUnused(VkCommandBuffer cb, int t) {         // its content does not matter, but a pass may point at it
    imgBarrier(cb, C.img[t], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, VK_ACCESS_SHADER_READ_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
}
static void crtPass(VkCommandBuffer cb, int p, int target) { crtInto(cb, { target }); crtUse(cb, p); crtDone(cb, { target }); }
static void crtStep(VkCommandBuffer cb, int p, int from, int to, bool up, float k) {   // one step to a smaller picture, or up to a larger one
    const VkExtent2D a = C.size[from], b = C.size[to];
    const StepPC pc = { { (float)b.width, (float)b.height }, { 1.f / a.width, 1.f / a.height }, k };
    crtInto(cb, { to }, up);
    vkCmdPushConstants(cb, C.pl, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof pc, &pc);
    crtUse(cb, p);
    crtDone(cb, { to });
}

// ------------------------------------------------------------------ what it costs
static void crtMark(VkCommandBuffer cb, int i) { if (C.qp) vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, C.qp, i); }
static void crtReadTimes() {
    uint64_t t[CM_N + 1];
    if (vkGetQueryPoolResults(V.dev, C.qp, 0, CM_N + 1, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) != VK_SUCCESS) return;
    C.all = 0;
    for (int i = 0; i < CM_N; i++) {
        C.ms[i] = (float)((t[i + 1] - t[i]) & V.tickMask) * V.tick * 1e-6f;
        if (i != CM_BAKE) C.all += C.ms[i];
    }
    if (++C.seen > 30) C.slow = C.slow ? C.slow * .97 + C.all * .03 : C.all;
}
// How long did the last frame take on the graphics card? When nobody has chosen a quality, one that is too slow is lowered.
static void crtTiming(VkCommandBuffer cb) {
    if (C.qp && C.asked) {
        crtReadTimes();
        if (!g_crtQual && C.seen > 120 && C.slow > 6 && C.q > 1) { C.q--; C.seen = 0; C.slow = 0; }
    }
    if (g_crtQual) C.q = g_crtQual; else if (!C.qp) C.q = 2;
    if (C.qp) { vkCmdResetQueryPool(cb, C.qp, 0, CM_N + 1); C.asked = true; }
}

// ------------------------------------------------------------------ one frame, part by part
// How many samples the baked pictures need now, 0 = they are fine. While somebody drags the edge of the window or a slider,
// one quick sample is enough; the good picture follows when it has settled. A change after a quiet time gets the good one at once,
// so nobody sees the light of the day move on.
static int crtBakeNow(double now) {
    const u64 key = crtBakeKey();
    static bool led = true;                                // the power light alone never needs the quick sample
    const bool ledChanged = led != powerLed(now);
    led = powerLed(now);
    if (key != C.bakedFor) { C.calm = ledChanged || now - C.changedAt > 2; C.bakedFor = key; C.baked = 0; C.changedAt = now; }
    const int good = std::max(2, C.q);
    if (C.baked >= good) return 0;
    const bool settled = g_crtNow >= 0 || C.calm || now - C.changedAt > .25;
    return settled ? good : C.baked ? 0 : 1;
}
static void crtDrawBake(VkCommandBuffer cb, int samples) {
    C.baked = samples; C.bakes++;
    crtInto(cb, { CT_LIT, CT_COLOR, CT_REACH }); crtUse(cb, CP_BAKE); crtDone(cb, { CT_LIT, CT_COLOR, CT_REACH });
    crtPass(cb, CP_BAKEGLASS, CT_GLASS);
}
static void crtDrawHalo(VkCommandBuffer cb, int phosphor) {
    crtStep(cb, CP_PD0, phosphor, CT_P0, false, 0);
    for (int i = 0; i < 4; i++) crtStep(cb, CP_PD1 + i, CT_P0 + i, CT_P1 + i, false, 4);
    for (int i = 0; i < 3; i++) crtStep(cb, CP_PU3 + i, CT_P4 - i, CT_P3 - i, true, .5f);
    crtPass(cb, CP_HALO, CT_HALO);
}
static void crtDrawLight(VkCommandBuffer cb) {
    C.lights++; C.lit ^= 1;
    crtPass(cb, CP_LIGHT, CT_LIGHT0 + C.lit);
    crtPass(cb, CP_LAMPS, CT_LAMPS0 + C.lit);
    crtPass(cb, CP_SPILL, CT_SPILL);
}
static void crtDrawBloom(VkCommandBuffer cb) {
    if (C.q < 2) { crtUnused(cb, CT_B0); return; }
    crtStep(cb, CP_BD0, CT_SCENE, CT_B0, false, 0);
    for (int i = 0; i < 4; i++) crtStep(cb, CP_BD1 + i, CT_B0 + i, CT_B1 + i, false, 4);
    for (int i = 0; i < 4; i++) crtStep(cb, CP_BU3 + i, CT_B4 - i, CT_B3 - i, true, i == 3 ? .70f : .55f);
}
static VkRect2D crtGlassRect(VkExtent2D e) {               // nothing to do for the screen outside of this
    float ox, oy, sw, sh;
    fitPicture((float)e.width, (float)e.height, ox, oy, sw, sh);
    const int m = (int)(sh * .02f) + 2, x = std::max(0, (int)ox - m), y = std::max(0, (int)oy - m);
    return { { x, y }, { std::min(e.width - x, (uint32_t)sw + 2 * m), std::min(e.height - y, (uint32_t)sh + 2 * m) } };
}
// V.pic holds the desktop and can be read; dst is ready to be drawn into
static void crtRecord(VkCommandBuffer cb, VkImageView dst, VkExtent2D e) {
    const double now = crtClock();
    crtTiming(cb);
    crtResize(e, now);
    int parts = g_crtParts;
    if (TV.show_glass < .5f) parts &= ~CRT_GLASS;
    if (TV.show_cabinet < .5f) parts &= ~CRT_FRAME;

    // what is due in this frame
    const int bake = crtBakeNow(now);
    const bool light = !C.held || now < C.litAt || now - C.litAt > (C.q > 1 ? .0125 : .030);
    CrtMoment f = {};
    f.w = (float)e.width; f.h = (float)e.height;
    f.now = now; f.held = C.held;
    f.dt = C.held ? (float)clampv(now - C.last, 0., 1.) : 1.f;
    f.dtLight = (float)clampv(now - C.litAt, 0., 1.);
    f.quality = C.q; f.bake = std::max(1, bake);
    f.mask = g_crtMask; f.cable = g_crtCable; f.glass = (parts & CRT_GLASS) != 0;
    f.warm = g_on;
    f.hdrWhite = V.hdr.on ? V.hdr.white / 80 : 0; f.hdrPeak = V.hdr.peak / 80;
    *C.mat = crtMaterial(f, C.rng);
    C.last = now; if (light) C.litAt = now;
    C.cur ^= 1;
    const int phosphor = CT_PHOS0 + C.cur;
    if (C.blank) { C.blank = false; for (int t = 0; t < CT_SIZED; t++) crtUnused(cb, t); }

    crtMark(cb, CM_BAKE);
    if (bake) crtDrawBake(cb, bake);
    crtMark(cb, CM_SIGNAL);
    crtPass(cb, CP_SIGNAL, CT_SIGNAL);
    crtPass(cb, CP_PHOSPHOR, phosphor);
    crtMark(cb, CM_HALO);
    crtDrawHalo(cb, phosphor);

    crtMark(cb, CM_SCREEN);
    const VkRect2D glass = crtGlassRect(e), all = { { 0, 0 }, e };
    crtInto(cb, { CT_SCREEN });
    vkCmdSetScissor(cb, 0, 1, &glass);
    if (parts & CRT_SCREEN) crtUse(cb, CP_SCREEN);
    crtDone(cb, { CT_SCREEN });
    crtMark(cb, CM_LIGHT);
    if (light) crtDrawLight(cb);

    crtMark(cb, CM_GLASS);
    crtInto(cb, { CT_SCENE });
    vkCmdSetScissor(cb, 0, 1, &glass);
    crtUse(cb, CP_GLASS);
    vkCmdSetScissor(cb, 0, 1, &all);
    if (parts & CRT_FRAME) crtUse(cb, CP_FRAME);
    crtDone(cb, { CT_SCENE });
    crtMark(cb, CM_BLOOM);
    crtDrawBloom(cb);

    crtMark(cb, CM_OUTPUT);
    beginDraw(cb, &dst, 1, e);
    crtUse(cb, CP_OUTPUT);
    vkCmdEndRendering(cb);
    crtMark(cb, CM_N);
    C.held = true;
}
