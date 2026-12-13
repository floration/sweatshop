// Crazy Bones - figure test menu. 100 procedural Crazy Bones / Dracco Heads style figures on a turntable in the
// Sean Goochie's Pro Grappler 2 PSX look. Left/right: next figure, up/down: plastic (opaque colours, translucent
// colours, then bronze, silver and gold).
// Raw C++17 + Vulkan 1.3 (vulkan-1.dll loaded at runtime), Win32 window/input. No external libraries.
#include "figures.h"

// ---------------------------------------------------------------- materials
enum { K_OPAQUE, K_CLEAR, K_METAL };
struct Mat { std::string name; V3 c; int kind; };
static std::vector<Mat> g_mats;
static void initMats() {
    struct B { const char* n; V3 c; V3 clear; const char* cn; };
    const B base[] = {
        { "RED", { 0.86f, 0.13f, 0.11f }, { 0.95f, 0.12f, 0.12f }, "CLEAR RED" },
        { "ORANGE", { 0.96f, 0.46f, 0.08f }, { 1.0f, 0.5f, 0.1f }, "CLEAR ORANGE" },
        { "YELLOW", { 0.97f, 0.84f, 0.16f }, { 1.0f, 0.9f, 0.2f }, "CLEAR YELLOW" },
        { "LIME", { 0.55f, 0.86f, 0.16f }, { 0.6f, 0.95f, 0.2f }, "CLEAR LIME" },
        { "GREEN", { 0.12f, 0.6f, 0.22f }, { 0.15f, 0.75f, 0.3f }, "CLEAR GREEN" },
        { "TEAL", { 0.1f, 0.64f, 0.62f }, { 0.12f, 0.8f, 0.78f }, "CLEAR TEAL" },
        { "BLUE", { 0.16f, 0.36f, 0.88f }, { 0.2f, 0.45f, 1.0f }, "CLEAR BLUE" },
        { "PURPLE", { 0.5f, 0.22f, 0.78f }, { 0.62f, 0.28f, 0.95f }, "CLEAR PURPLE" },
        { "PINK", { 0.98f, 0.48f, 0.7f }, { 1.0f, 0.5f, 0.75f }, "CLEAR PINK" },
        { "WHITE", { 0.93f, 0.92f, 0.88f }, { 0.88f, 0.92f, 0.96f }, "CLEAR" },
        { "BLACK", { 0.18f, 0.18f, 0.2f }, { 0.3f, 0.3f, 0.34f }, "SMOKE" },
    };
    for (auto& b : base) g_mats.push_back({ b.n, b.c, K_OPAQUE });
    for (auto& b : base) g_mats.push_back({ b.cn, b.clear, K_CLEAR });
    g_mats.push_back({ "BRONZE", { 0.82f, 0.5f, 0.26f }, K_METAL });
    g_mats.push_back({ "SILVER", { 0.86f, 0.88f, 0.92f }, K_METAL });
    g_mats.push_back({ "GOLD", { 1.0f, 0.78f, 0.3f }, K_METAL });
}

// ---------------------------------------------------------------- state
enum { L_FLAT, L_PEDTOP, L_PEDSIDE, L_WALL, FIG0 };
static int g_cur = 0, g_mat = 0; static bool g_lineup = false, g_spin = true, g_shotMode = false;
static float g_yaw = 0.45f, g_popT = 9, g_arrowT[2] = { 9, 9 };
static char g_exeDir[MAX_PATH]; static char g_msg[128]; static float g_msgT = 0;
static const V3 LKEY = norm(v3(-0.5f, 0.85f, 0.75f)), LRIM = norm(v3(0.85f, 0.35f, -0.6f));

// per-vertex lighting of the plastic (PSX style: everything is worked out per vertex, the texture adds the detail)
static void litVertex(const Mat& m, V3 p, V3 n, V3 eye, V3& col, float& spec, float& op, float& glow) {
    V3 V = norm(eye - p); float nl = std::max(0.0f, dot(n, LKEY)), nr = std::max(0.0f, dot(n, LRIM)), hemi = 0.5f + 0.5f * n.y;
    // abs: the inside of a clear figure's far wall is just as see-through
    float nv = fabsf(dot(n, V)), fres = 1 - nv; V3 H = norm(LKEY + V); float sp = powf(std::max(0.0f, dot(n, H)), 22);
    if (m.kind == K_OPAQUE) {
        float d = 0.26f + 0.2f * hemi + 0.62f * nl + 0.28f * nr; col = m.c * (d * 0.5f); spec = 0.5f * sp + 0.1f * fres * fres; op = 1; glow = 0;
    } else if (m.kind == K_CLEAR) {
        float d = 0.3f + 0.2f * hemi + 0.45f * nl + 0.35f * nr; col = m.c * (d * 0.5f); spec = 0.75f * sp + 0.18f * fres * fres;
        op = 0.3f + 0.5f * fres * fres * fres; glow = 0.55f + 0.5f * nv;
    } else {   // metal: a stepped chrome environment by the reflected ray's height (sky / dark horizon / warm floor)
        V3 R = n * (2 * nv) - V; float y = R.y;
        float env = y > 0.12f ? 0.95f + 0.45f * y : y > -0.08f ? 0.1f : 0.3f + 0.35f * std::min(1.0f, -y * 2);
        if (y > 0.05f && y < 0.12f) env = 1.4f;   // bright horizon line just above the dark band
        float d = 0.12f + 0.3f * nl + 0.8f * env; col = m.c * (d * 0.5f); spec = 0.9f * powf(std::max(0.0f, dot(n, H)), 40); op = 1; glow = 0;
    }
}

struct TT { float d; WV v[3]; };
static std::vector<TT> g_trans;
static void drawFigure(int fi, const Mat& m, V3 pos, float yaw, float scale, V3 eye) {
    const Figure& F = g_figs[fi]; float cy = cosf(yaw), sy = sinf(yaw);
    auto xf = [&](V3 p) { return v3(p.x * cy + p.z * sy, p.y, -p.x * sy + p.z * cy); };
    size_t n = F.tris.size();
    for (size_t i = 0; i < n; i += 3) {
        WV w[3];
        for (int k = 0; k < 3; k++) {
            const FV& v = F.tris[i + k]; V3 p = xf(v.p) * scale + pos, nn = xf(v.n);
            V3 col; float spec, op, glow; litVertex(m, p, nn, eye, col, spec, op, glow);
            w[k] = { p.x, p.y, p.z, v.u, v.v, (float)(FIG0 + fi), cb8(col.x), cb8(col.y), cb8(col.z), 255, cb8(spec), cb8(op), cb8(glow), 0 };
        }
        if (m.kind == K_CLEAR) {
            V3 c = v3((w[0].x + w[1].x + w[2].x) / 3, (w[0].y + w[1].y + w[2].y) / 3, (w[0].z + w[1].z + w[2].z) / 3);
            TT t; t.d = len(c - eye); memcpy(t.v, w, sizeof w); g_trans.push_back(t);
        } else g_wv.insert(g_wv.end(), w, w + 3);
    }
}
static void flushTrans() {
    std::sort(g_trans.begin(), g_trans.end(), [](const TT& a, const TT& b) { return a.d > b.d; });
    for (auto& t : g_trans) g_wv.insert(g_wv.end(), t.v, t.v + 3);
    g_trans.clear();
}
static void litEnv(V3 p, V3 n, V3 base, int layer, float u, float v) {
    float d = 0.3f + 0.7f * std::max(0.0f, dot(n, LKEY)) + 0.2f * std::max(0.0f, dot(n, LRIM)); wvtx(p, u, v, layer, base * (d * 0.5f));
}
static void quadEnv(V3 a, V3 b, V3 c, V3 d, V3 n, V3 base, int layer, float u0, float v0, float u1, float v1) {
    litEnv(a, n, base, layer, u0, v0); litEnv(b, n, base, layer, u1, v0); litEnv(c, n, base, layer, u1, v1);
    litEnv(a, n, base, layer, u0, v0); litEnv(c, n, base, layer, u1, v1); litEnv(d, n, base, layer, u0, v1);
}
static void pedestal(V3 c, float r, float h, float rot) {
    const int N = 20; const V3 col = { 0.42f, 0.38f, 0.5f };
    for (int i = 0; i < N; i++) {
        float a0 = rot + i * 2 * PI / N, a1 = rot + (i + 1) * 2 * PI / N;
        V3 p0 = c + v3(sinf(a0) * r, 0, cosf(a0) * r), p1 = c + v3(sinf(a1) * r, 0, cosf(a1) * r);
        litEnv(c, v3(0, 1, 0), col, L_PEDTOP, 0.5f, 0.5f); litEnv(p0, v3(0, 1, 0), col, L_PEDTOP, 0.5f + sinf(a0) * 0.5f, 0.5f + cosf(a0) * 0.5f); litEnv(p1, v3(0, 1, 0), col, L_PEDTOP, 0.5f + sinf(a1) * 0.5f, 0.5f + cosf(a1) * 0.5f);
        V3 n = norm(v3(sinf((a0 + a1) * 0.5f), 0, cosf((a0 + a1) * 0.5f)));
        quadEnv(p0, p1, p1 - v3(0, h, 0), p0 - v3(0, h, 0), n, col * 0.8f, L_PEDSIDE, i * 0.5f, 0, (i + 1) * 0.5f, 0.6f);
    }
}
static void blob(V3 c, float r) {   // soft contact shadow (vertex opacity fades out)
    const int N = 16;
    for (int i = 0; i < N; i++) {
        float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
        wvtx(c, 0, 0, L_FLAT, v3(0, 0, 0), 0, 0.6f); wvtx(c + v3(sinf(a0) * r, 0, cosf(a0) * r * 0.8f), 0, 0, L_FLAT, v3(0, 0, 0), 0, 0);
        wvtx(c + v3(sinf(a1) * r, 0, cosf(a1) * r * 0.8f), 0, 0, L_FLAT, v3(0, 0, 0), 0, 0);
    }
}
static void backdrop(V3 eye, V3 at) {   // gradient wall + a soft spot behind the figure (drawn flat, no depth)
    V3 f = norm(at - eye), r = norm(cross(v3(0, 1, 0), f)), u = cross(f, r); V3 c = eye + f * 30;
    V3 top = { 0.1f, 0.1f, 0.16f }, bot = { 0.3f, 0.27f, 0.38f };
    V3 a = c - r * 30 + u * 18, b = c + r * 30 + u * 18, cc = c + r * 30 - u * 18, d = c - r * 30 - u * 18;
    auto vt = [&](V3 p, V3 col, float tu, float tv) { wvtx(p, tu, tv, L_WALL, col * 0.5f, 0, 1); };
    vt(a, top, 0, 0); vt(b, top, 14, 0); vt(cc, bot, 14, 8.4f); vt(a, top, 0, 0); vt(cc, bot, 14, 8.4f); vt(d, bot, 0, 8.4f);
    V3 sc = eye + norm(at - eye + v3(0, 0.6f, 0)) * 29.5f; const int N = 20;
    for (int i = 0; i < N; i++) {
        float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N;
        wvtx(sc, 0, 0, L_FLAT, v3(0.32f, 0.28f, 0.4f) * 0.5f, 0, 0.55f);
        wvtx(sc + (r * cosf(a0) + u * sinf(a0)) * 9, 0, 0, L_FLAT, v3(0.32f, 0.28f, 0.4f) * 0.5f, 0, 0);
        wvtx(sc + (r * cosf(a1) + u * sinf(a1)) * 9, 0, 0, L_FLAT, v3(0.32f, 0.28f, 0.4f) * 0.5f, 0, 0);
    }
}

// ---------------------------------------------------------------- scene + UI
static const V3 EYE1 = { 0.55f, 1.45f, 5.1f }, AT1 = { 0.55f, 0.95f, 0 };
static void buildScene(float time) {
    g_wv.clear(); g_segs.clear(); g_trans.clear();
    const Mat& m = g_mats[g_mat];
    if (!g_lineup) {
        WorldPC pc = camLookAt(EYE1, AT1, 36, (float)SW / SH);
        beginSeg(pc, 0, 0, SW, SH, true, { 0.03f, 0.03f, 0.05f }, 1); backdrop(EYE1, AT1);
        switchPipe(0);
        pedestal(v3(0, 0, 0), 1.45f, 0.4f, g_yaw);
        float pt = g_popT, sc = 1 + 0.13f * sinf(pt * 18) * expf(-pt * 6.5f); float hop = std::max(0.0f, sinf(std::min(pt, 0.35f) / 0.35f * PI)) * 0.25f * (pt < 0.35f);
        drawFigure(g_cur, m, v3(0, 0.005f + hop, 0), g_yaw, sc, EYE1);
        switchPipe(2); blob(v3(0, 0.004f, 0), 1.05f - hop); flushTrans(); endSeg();
    } else {
        int page = g_cur / 10;
        for (int row = 0; row < 2; row++) {
            V3 eye = { 0, 1.5f, 10.5f }, at = { 0, 0.95f, 0 };
            WorldPC pc = camLookAt(eye, at, 24, (float)SW / (SH / 2));
            beginSeg(pc, 0, row * SH / 2, SW, SH / 2, true, { 0.03f, 0.03f, 0.05f }, 1); backdrop(eye, at);
            switchPipe(0);
            quadEnv(v3(-7, 0, -1.4f), v3(7, 0, -1.4f), v3(7, 0, 1.4f), v3(-7, 0, 1.4f), v3(0, 1, 0), v3(0.42f, 0.38f, 0.5f), L_PEDTOP, 0, 0, 7, 1.4f);
            quadEnv(v3(-7, 0, 1.4f), v3(7, 0, 1.4f), v3(7, -0.5f, 1.4f), v3(-7, -0.5f, 1.4f), v3(0, 0, 1), v3(0.34f, 0.3f, 0.4f), L_PEDSIDE, 0, 0, 14, 0.5f);
            for (int k = 0; k < 5; k++) {
                int fi = page * 10 + row * 5 + k; V3 pos = { (k - 2) * 2.65f, 0.005f, 0 };
                float sc = 1; if (fi == g_cur) sc = 1 + 0.13f * sinf(g_popT * 18) * expf(-g_popT * 6.5f);
                drawFigure(fi, m, pos, g_yaw, sc, eye);
            }
            switchPipe(2);
            for (int k = 0; k < 5; k++) {
                int fi = page * 10 + row * 5 + k; V3 pos = { (k - 2) * 2.65f, 0.004f, 0 }; blob(pos, 1.0f);
                if (fi == g_cur) {   // selection ring
                    const int N = 24; float r0 = 1.25f, r1 = 1.38f;
                    for (int i = 0; i < N; i++) {
                        float a0 = i * 2 * PI / N, a1 = (i + 1) * 2 * PI / N; V3 c = v3(1.0f, 0.82f, 0.2f) * 0.5f;
                        V3 p00 = pos + v3(sinf(a0) * r0, 0.01f, cosf(a0) * r0), p01 = pos + v3(sinf(a0) * r1, 0.01f, cosf(a0) * r1), p10 = pos + v3(sinf(a1) * r0, 0.01f, cosf(a1) * r0), p11 = pos + v3(sinf(a1) * r1, 0.01f, cosf(a1) * r1);
                        wvtx(p00, 0, 0, L_FLAT, c, 0, 1, 1); wvtx(p01, 0, 0, L_FLAT, c, 0, 1, 1); wvtx(p11, 0, 0, L_FLAT, c, 0, 1, 1);
                        wvtx(p00, 0, 0, L_FLAT, c, 0, 1, 1); wvtx(p11, 0, 0, L_FLAT, c, 0, 1, 1); wvtx(p10, 0, 0, L_FLAT, c, 0, 1, 1);
                    }
                }
            }
            flushTrans(); endSeg();
        }
    }
}

static u32 rgbaOf(V3 c, u8 a = 255) { return ((u32)cb8(c.x) << 24) | ((u32)cb8(c.y) << 16) | ((u32)cb8(c.z) << 8) | a; }
static void buildUI(float time) {
    g_uv.clear();
    const u32 YEL = 0xffd23cff, GRY = 0x9a98a8ff, WHT = 0xf0f0f0ff;
    uiText(12, 8, "CRAZY BONES", YEL, 2); uiText(14, 34, g_lineup ? "TEST MENU - LINEUP" : "TEST MENU", GRY);
    const Mat& m = g_mats[g_mat];
    // plastics list (just the current one in the lineup)
    float lx = 512, ly = 22;
    if (g_lineup) { char b[64]; snprintf(b, sizeof b, "PLASTIC: %s", m.name.c_str()); uiText(UIW - 14 - textW(b), 14, b, YEL); }
    else { uiFrame(lx - 6, ly - 6, 132, 25 * 12 + 26, 0x0a0a12c0, 0x5a5870ff); uiText(lx, ly - 2, "PLASTIC", GRY); }
    for (int i = 0; i < (int)g_mats.size() && !g_lineup; i++) {
        float y = ly + 12 + i * 12; const Mat& mi = g_mats[i]; bool sel = i == g_mat;
        if (sel) uiRect(lx - 4, y - 1, 128, 12, 0x5a4a10e0);
        V3 sw = mi.c;
        if (mi.kind == K_METAL) { uiRect(lx, y + 1, 9, 4, rgbaOf(sw * 1.15f)); uiRect(lx, y + 5, 9, 4, rgbaOf(sw * 0.55f)); }
        else if (mi.kind == K_CLEAR) { uiRect(lx, y + 1, 9, 8, rgbaOf(sw, 120)); uiRect(lx + 1, y + 2, 3, 2, 0xffffffa0); }
        else uiRect(lx, y + 1, 9, 8, rgbaOf(sw));
        uiText(lx + 14, y, mi.name.c_str(), sel ? YEL : (mi.kind == K_METAL ? 0xd8c898ff : WHT), 1, true);
    }
    if (!g_lineup) {
        char b[64]; snprintf(b, sizeof b, "#%02d/%d", g_cur + 1, NFIG); uiText(14, 268, b, GRY);
        uiText(14, 282, g_figs[g_cur].name, WHT, 2);
        uiText(14, 310, g_figs[g_cur].blurb, 0xb8b4c8ff);
        snprintf(b, sizeof b, "IN %s", m.name.c_str()); uiText(14, 324, b, YEL);
        float pulse0 = std::max(0.0f, 1 - g_arrowT[0] * 4), pulse1 = std::max(0.0f, 1 - g_arrowT[1] * 4);
        uiText(84 - pulse0 * 6, 140, "<", pulse0 > 0 ? YEL : 0x6a6880ff, 3); uiText(418 + pulse1 * 6, 140, ">", pulse1 > 0 ? YEL : 0x6a6880ff, 3);
    } else {
        int page = g_cur / 10; char b[64]; snprintf(b, sizeof b, "PAGE %d/%d", page + 1, (NFIG + 9) / 10); uiText(14, 48, b, GRY);
        for (int row = 0; row < 2; row++) {
            V3 eye = { 0, 1.5f, 10.5f }, at = { 0, 0.95f, 0 }; WorldPC pc = camLookAt(eye, at, 24, (float)SW / (SH / 2));
            for (int k = 0; k < 5; k++) {
                int fi = page * 10 + row * 5 + k; float x, y;
                if (projectUI(pc, v3((k - 2) * 2.65f, -0.1f, 1.4f), 0, (float)(row * SH / 2), (float)SW, (float)(SH / 2), x, y)) {
                    snprintf(b, sizeof b, "%02d %s", fi + 1, g_figs[fi].name); uiTextCx(x, y - 4, b, fi == g_cur ? YEL : WHT);
                }
            }
        }
    }
    uiText(14, 346, "</> FIGURE  UP/DN PLASTIC  TAB LINEUP  SPACE SPIN  Q/E TURN  F1 PSX  F12 SHOT", 0x8a8898ff, 1, true);
    if (g_msgT > 0) uiTextCx(UIW / 2, 60, g_msg, YEL);
}

// ---------------------------------------------------------------- frame
static void renderFrame() {
    if (g_resized) { g_resized = false; createSwapchain(); }
    if (!swapOk) { createSwapchain(); if (!swapOk) { Sleep(16); return; } }
    VKC(vkWaitForFences(dev, 1, &fence[fi], VK_TRUE, UINT64_MAX));
    u32 img; VkResult ar = vkAcquireNextImageKHR(dev, sc, UINT64_MAX, semAcq[fi], VK_NULL_HANDLE, &img);
    if (ar == VK_ERROR_OUT_OF_DATE_KHR) { createSwapchain(); return; }
    if (ar < 0) fatal("vkAcquireNextImageKHR failed (%d)", (int)ar);
    VKC(vkResetFences(dev, 1, &fence[fi]));

    size_t maxW = (VBYTES - 1024 * 1024) / sizeof(WV); if (g_wv.size() > maxW) g_wv.resize(maxW / 3 * 3);
    for (auto& s : g_segs) { if (s.first > g_wv.size()) s.first = (u32)g_wv.size(); if (s.first + s.count > g_wv.size()) s.count = (u32)g_wv.size() - s.first; }
    size_t uiOff = (g_wv.size() * sizeof(WV) + 255) & ~(size_t)255; size_t maxU = (VBYTES - uiOff) / sizeof(UV); if (g_uv.size() > maxU) g_uv.resize(maxU / 6 * 6);
    memcpy(vmap[fi], g_wv.data(), g_wv.size() * sizeof(WV)); memcpy(vmap[fi] + uiOff, g_uv.data(), g_uv.size() * sizeof(UV));

    VkCommandBuffer c = cb[fi]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
    const VkPipelineStageFlags2 FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, DT = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
    barrier(c, depthImg.i, VK_IMAGE_ASPECT_DEPTH_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, DT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DT,
            VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    VkDeviceSize zero = 0, uoff = uiOff;
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = sceneImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = depthImg.v; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)SW, (u32)SH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da;
        vkCmdBeginRendering(c, &ri);
        vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &zero);
        for (auto& s : g_segs) {
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, s.pipe == 1 ? pFlat : s.pipe == 2 ? pBlend : pWorld);
            VkViewport vp = { (float)s.x, (float)s.y, (float)s.w, (float)s.h, 0, 1 }; VkRect2D sr = { { s.x, s.y }, { (u32)s.w, (u32)s.h } };
            vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
            if (s.clear) {
                VkClearAttachment cl[2] = {}; cl[0].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; cl[0].colorAttachment = 0; cl[0].clearValue.color.float32[0] = s.cr; cl[0].clearValue.color.float32[1] = s.cg; cl[0].clearValue.color.float32[2] = s.cb; cl[0].clearValue.color.float32[3] = 1;
                cl[1].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; cl[1].clearValue.depthStencil.depth = 1;
                VkClearRect rc = { sr, 0, 1 }; vkCmdClearAttachments(c, 2, cl, 1, &rc);
            }
            vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(WorldPC), &s.pc);
            if (s.count) vkCmdDraw(c, s.count, 1, s.first, 0);
        }
        vkCmdEndRendering(c);
    }
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = uiImg.v; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)UIW, (u32)UIH }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        VkViewport vp = { 0, 0, (float)UIW, (float)UIH, 0, 1 }; VkRect2D sr = { { 0, 0 }, { (u32)UIW, (u32)UIH } }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsWorld, 0, 0);
        float sz[4] = { (float)UIW, (float)UIH, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof sz, sz);
        vkCmdBindVertexBuffers(c, 0, 1, &vbuf[fi], &uoff); if (!g_uv.empty()) vkCmdDraw(c, (u32)g_uv.size(), 1, 0, 0);
        vkCmdEndRendering(c);
    }
    barrier(c, sceneImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    barrier(c, uiImg.i, VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FS, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, CO, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    {
        VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = scView[img]; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = scExt; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        vkCmdBeginRendering(c, &ri);
        float W = (float)scExt.width, H = (float)scExt.height, vw = W, vh = H;
        if (W / H > 16.0f / 9.0f) vw = floorf(H * 16.0f / 9.0f); else vh = floorf(W * 9.0f / 16.0f);
        VkViewport vp = { floorf((W - vw) / 2), floorf((H - vh) / 2), vw, vh, 0, 1 }; VkRect2D sr = { { 0, 0 }, scExt };
        vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr);
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pComp); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pl, 0, 1, &dsComp, 0, 0);
        float cp[4] = { g_fx[3], 0, 0, 0 }; vkCmdPushConstants(c, pl, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof cp, cp);
        vkCmdDraw(c, 3, 1, 0, 0);
        vkCmdEndRendering(c);
    }
    barrier(c, scImg[img], VK_IMAGE_ASPECT_COLOR_BIT, 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE, 0);
    VKC(vkEndCommandBuffer(c));
    VkPipelineStageFlags ws = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO }; si.waitSemaphoreCount = 1; si.pWaitSemaphores = &semAcq[fi]; si.pWaitDstStageMask = &ws; si.commandBufferCount = 1; si.pCommandBuffers = &c;
    si.signalSemaphoreCount = 1; si.pSignalSemaphores = &semDone[img]; VKC(vkQueueSubmit(q, 1, &si, fence[fi]));
    VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[img]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &img;
    VkResult pr = vkQueuePresentKHR(q, &pi);
    if (pr == VK_ERROR_OUT_OF_DATE_KHR || pr == VK_SUBOPTIMAL_KHR) g_resized = true; else if (pr < 0) fatal("vkQueuePresentKHR failed (%d)", (int)pr);
    fi = (fi + 1) % FIF;
}

// ---------------------------------------------------------------- textures for the set
static void genEnvTextures(std::vector<u8>& tex) {
    for (int L = 0; L < FIG0; L++) for (int y = 0; y < TEXN; y++) for (int x = 0; x < TEXN; x++) {
        float t = 0.5f;
        if (L == L_PEDTOP) t = 0.5f + (hashf(x, y, 31) - 0.5f) * 0.16f + (vnoise3(v3(x / 9.0f, y / 9.0f, 0.5f)) - 0.5f) * 0.18f;
        if (L == L_PEDSIDE) t = ((x / 6) & 1 ? 0.56f : 0.44f) + (hashf(x, y, 32) - 0.5f) * 0.12f - (y < 4 ? 0.12f : 0);
        if (L == L_WALL) {   // studio wall: bevelled tiles, so you can see through the clear plastics
            int tx = x & 63, ty = y & 63; float e = (float)std::min(std::min(tx, 63 - tx), std::min(ty, 63 - ty));
            t = e < 2 ? 0.18f : e < 5 ? (tx < 5 || ty < 5 ? 0.72f : 0.32f) : 0.5f + (((x >> 6) + (y >> 6)) & 1 ? 0.06f : -0.06f);
            t += (hashf(x, y, 33) - 0.5f) * 0.06f;
        }
        int idx = L == L_FLAT ? 8 : (int)floorf(clampf(t, 0, 1) * 15 + BAYER4[(y & 3) * 4 + (x & 3)] / 16.0f); idx = std::max(0, std::min(15, idx));
        u8 g = L == L_FLAT ? 128 : (u8)(idx * 17); u8* p = &tex[((size_t)(L * TEXN + y) * TEXN + x) * 4]; p[0] = p[1] = p[2] = g; p[3] = 255;
    }
}

static void flashMsg(const char* s) { snprintf(g_msg, sizeof g_msg, "%s", s); g_msgT = 2.0f; }
static void takeShot(const char* name) {
    char dir[MAX_PATH], path[MAX_PATH]; snprintf(dir, sizeof dir, "%sshots", g_exeDir); CreateDirectoryA(dir, 0);
    if (name) snprintf(path, sizeof path, "%s\\%s.png", dir, name);
    else { SYSTEMTIME t; GetLocalTime(&t); snprintf(path, sizeof path, "%s\\shot_%04d%02d%02d_%02d%02d%02d.png", dir, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); }
    saveScreenshot(path, g_fx[3] > 0.5f); if (!name) flashMsg("SCREENSHOT SAVED TO shots\\");
}
static int matIndex(const char* n) { for (int i = 0; i < (int)g_mats.size(); i++) if (g_mats[i].name == n) return i; return 0; }

// --shots: renders a fixed tour into shots\*.png and quits
struct Shot { const char* name; int fig; const char* mat; bool lineup; float yaw; };
static const Shot g_shots[] = {
    { "01_snaggle_white", 1, "WHITE", false, 0.45f },
    { "02_hornet_clear_blue", 2, "CLEAR BLUE", false, 0.5f },
    { "03_skully_white", 10, "WHITE", false, 0.35f },
    { "04_gulp_gold", 11, "GOLD", false, 0.4f },
    { "05_wizzle_purple", 13, "PURPLE", false, 0.5f },
    { "06_fango_purple", 16, "PURPLE", false, 0.3f },
    { "07_helmo_white", 21, "WHITE", false, 0.35f },
    { "08_trumpo_yellow", 24, "YELLOW", false, 0.6f },
    { "09_chompa_green", 25, "GREEN", false, 0.7f },
    { "10_onion_white", 27, "WHITE", false, 0.3f },
    { "11_chomple_red", 29, "RED", false, 0.5f },
    { "12_razz_pink", 33, "PINK", false, 0.4f },
    { "13_booly_clear", 50, "CLEAR", false, 0.3f },
    { "14_dunko_orange", 59, "ORANGE", false, 0.3f },
    { "15_chum_blue", 53, "BLUE", false, 0.6f },
    { "20_lineup_01", 0, "WHITE", true, 0.3f },
    { "21_lineup_02", 10, "WHITE", true, 0.3f },
    { "22_lineup_03", 20, "WHITE", true, 0.3f },
    { "23_lineup_04", 30, "WHITE", true, 0.3f },
    { "24_lineup_05", 40, "WHITE", true, 0.3f },
    { "25_lineup_06", 50, "WHITE", true, 0.3f },
    { "26_lineup_07", 60, "WHITE", true, 0.3f },
    { "27_lineup_08", 70, "WHITE", true, 0.3f },
    { "28_lineup_09", 80, "WHITE", true, 0.3f },
    { "29_lineup_10", 90, "WHITE", true, 0.3f },
    { "30_lineup_gold", 60, "GOLD", true, 0.3f },
};

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR cmdLine, int) {
    GetModuleFileNameA(0, g_exeDir, MAX_PATH); { char* s = strrchr(g_exeDir, '\\'); if (s) s[1] = 0; }
    g_shotMode = cmdLine && strstr(cmdLine, "--shots");
    initMats();
    WNDCLASSA wc = {}; wc.lpfnWndProc = wndProc; wc.hInstance = hi; wc.hCursor = LoadCursor(0, IDC_ARROW); wc.lpszClassName = "CrazyBones"; wc.hIcon = LoadIcon(0, IDI_APPLICATION);
    RegisterClassA(&wc);
    RECT r = { 0, 0, 1280, 720 }; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    g_hwnd = CreateWindowA("CrazyBones", "Crazy Bones - baking figures...", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, hi, 0);
    { MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); } }

    LARGE_INTEGER freq, t0, t1; QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&t0);
    std::vector<u8> tex((size_t)TEXN * TEXN * 4 * (FIG0 + NFIG), 255);
    genEnvTextures(tex); buildFigures(tex, FIG0);
    QueryPerformanceCounter(&t1);
    if (g_shotMode) {
        char p[MAX_PATH]; snprintf(p, sizeof p, "%scrazybones.log", g_exeDir); FILE* f = fopen(p, "w");
        if (f) { fprintf(f, "baked %d figures in %.0f ms\n", NFIG, (t1.QuadPart - t0.QuadPart) * 1000.0 / freq.QuadPart);
                 for (int i = 0; i < NFIG; i++) fprintf(f, "%2d %-16s %5d tris %3d ops\n", i + 1, g_figs[i].name, (int)g_figs[i].tris.size() / 3, (int)g_figs[i].ops.size()); fclose(f); }
    }
    SetWindowTextA(g_hwnd, "Crazy Bones - test menu");
    initVulkan(hi, tex, FIG0 + NFIG);

    float time = 0; LARGE_INTEGER last, now; QueryPerformanceCounter(&last);
    while (!g_quit) {
        MSG msg; while (PeekMessageA(&msg, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }
        if (g_quit) break;
        QueryPerformanceCounter(&now); float dt = (float)(now.QuadPart - last.QuadPart) / freq.QuadPart; last = now; dt = clampf(dt, 0.0f, 1.0f / 20.0f);
        static int shotIdx = -1; static float shotT = 0; bool shotNow = false;
        if (g_shotMode) {
            dt = 1.0f / 60.0f; g_ev.clear();
            if (shotIdx < 0 || shotT >= 0.1f) {
                shotIdx++; shotT = 0;
                if (shotIdx >= (int)(sizeof g_shots / sizeof g_shots[0])) break;
                const Shot& s = g_shots[shotIdx]; g_cur = s.fig; g_mat = matIndex(s.mat); g_lineup = s.lineup; g_yaw = s.yaw; g_spin = false; g_popT = 9;
            }
            shotT += dt; shotNow = shotT >= 0.1f;
        }
        time += dt; g_popT += dt; g_arrowT[0] += dt; g_arrowT[1] += dt; if (g_msgT > 0) g_msgT -= dt;
        bool shotKey = false;
        for (auto& e : g_ev) {
            int k = e.vk;
            if (k == VK_LEFT || k == 'A') { g_cur = (g_cur + NFIG - 1) % NFIG; g_popT = 0; g_arrowT[0] = 0; }
            if (k == VK_RIGHT || k == 'D') { g_cur = (g_cur + 1) % NFIG; g_popT = 0; g_arrowT[1] = 0; }
            if (k == VK_UP || k == 'W') g_mat = (g_mat + (int)g_mats.size() - 1) % (int)g_mats.size();
            if (k == VK_DOWN || k == 'S') g_mat = (g_mat + 1) % (int)g_mats.size();
            if (e.repeat) continue;
            if (k == VK_TAB) g_lineup = !g_lineup;
            if (k == VK_SPACE) g_spin = !g_spin;
            if (k == VK_F1) { bool on = g_fx[1] < 0.5f; g_fx[1] = g_fx[2] = g_fx[3] = on ? 1.0f : 0.0f; flashMsg(on ? "PSX EFFECTS ON" : "PSX EFFECTS OFF"); }
            if (k == VK_F11) toggleFullscreen();
            if (k == VK_F12) shotKey = true;
            if (k == VK_ESCAPE) { if (g_lineup) g_lineup = false; else g_quit = true; }
        }
        g_ev.clear();
        if (g_spin) g_yaw += dt * 0.7f;
        if (g_down['Q']) g_yaw -= dt * 2.5f; if (g_down['E']) g_yaw += dt * 2.5f;
        buildScene(time); buildUI(time);
        renderFrame();
        if (shotNow) takeShot(g_shots[shotIdx].name);
        if (shotKey) takeShot(0);
    }
    if (dev) vkDeviceWaitIdle(dev);
    return 0;
}
