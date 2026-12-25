// probe.dll: sits between a game and Vulkan, under the name vulkan-1.dll in the game's own folder.
//
// Nearly everything goes straight through. When the launcher asks (an event named after the process), the next frame's
// draws are noted down and, right after the game submits them, drawn once more into a hidden picture where each pixel
// says which draw, triangle and copy it came from. That picture, the draws' settings and the vertex data they used are
// written to a file for the launcher, and the game is held until the launcher has frozen it.
//
// If anything about a game is unusual the probe steps aside: it never changes what the game itself draws.
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#define VK_USE_PLATFORM_WIN32_KHR
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>
typedef uint32_t u32; typedef uint64_t u64; typedef std::vector<u32> Words;

static const u32 ID_FRAG[] =
#include "id.frag.inc"
;

static PFN_vkGetInstanceProcAddr realGipa; static PFN_vkGetDeviceProcAddr realGdpa;
static VkInstance g_inst; static VkPhysicalDevice g_phys; static VkDevice g_dev; static VkPhysicalDeviceMemoryProperties g_mem; static u32 g_maxPush = 128, g_maxLoc = 16; static bool g_can;
static std::recursive_mutex g_m; typedef std::lock_guard<std::recursive_mutex> Lk;
static bool g_rec;                       // this frame is being noted down
static HANDLE g_ask, g_done, g_go; static bool g_hold;

#define DEV_FNS(X) X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkGetImageMemoryRequirements) X(vkAllocateMemory) X(vkFreeMemory) X(vkBindBufferMemory) X(vkBindImageMemory) X(vkMapMemory) \
  X(vkCreateImage) X(vkDestroyImage) X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateRenderPass) X(vkCreateRenderPass2) X(vkDestroyRenderPass) X(vkCreateFramebuffer) X(vkDestroyFramebuffer) \
  X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkCreateGraphicsPipelines) X(vkDestroyPipeline) X(vkUpdateDescriptorSets) \
  X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkGetDeviceQueue) X(vkGetDeviceQueue2) \
  X(vkQueueSubmit) X(vkQueueSubmit2) X(vkQueuePresentKHR) X(vkCreateSwapchainKHR) X(vkGetSwapchainImagesKHR) \
  X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) X(vkCmdBindIndexBuffer) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdSetDepthBias) X(vkCmdSetLineWidth) X(vkCmdSetStencilReference) \
  X(vkCmdSetCullMode) X(vkCmdSetFrontFace) X(vkCmdSetPrimitiveTopology) X(vkCmdSetDepthTestEnable) X(vkCmdSetDepthWriteEnable) X(vkCmdSetDepthCompareOp) \
  X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdBeginRenderPass) X(vkCmdNextSubpass) X(vkCmdEndRenderPass) X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdDrawIndirect) X(vkCmdDrawIndexedIndirect) \
  X(vkCmdBlitImage) X(vkCmdPipelineBarrier) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer)
static struct Fns {
#define X(n) PFN_##n n;
  DEV_FNS(X)
#undef X
} d;

struct Shader { Words code; u64 hash; };
struct Attr { u32 loc, bind, fmt, off; }; struct Bind { u32 bind, stride, rate; };
struct Pipe { VkPipeline twin = 0; std::shared_ptr<struct Layout> lay; u64 vs = 0, fs = 0; u32 topo = 0; bool depth = false, soft = false; std::vector<Bind> binds; std::vector<Attr> attrs; std::map<u32, u32> strides; };
struct Layout { VkPipelineLayout twin = 0; u32 idOff = 0; VkShaderStageFlags pushStages = 0; u32 pushSize = 0; };
struct Buf { VkDeviceSize size; };
struct SetBuf { u32 type; VkBuffer b; VkDeviceSize off, range; };
struct Target { u32 w, h; bool swap, color, depth, clear; float clearZ; };
struct Draw {
  std::shared_ptr<Pipe> p; int kind; u32 a[5]; VkBuffer ind = 0; VkDeviceSize indOff = 0; uint8_t push[256]; VkDescriptorSet sets[8]; std::vector<u32> dyn[8]; VkBuffer vb[8]; VkDeviceSize vo[8]; VkBuffer ib; VkDeviceSize io; VkIndexType it; size_t dynEnd; int pass; bool full; VkViewport vp;
};
struct Rec {        // one command buffer's worth
  std::vector<Target> passes; std::vector<Draw> draws; std::vector<std::function<void(VkCommandBuffer)>> state; bool inPass = false; float blit[4] = {0, 0, 0, 0}; bool hasBlit = false;
  std::shared_ptr<Pipe> pipe; uint8_t push[256] = {}; VkDescriptorSet sets[8] = {}; std::vector<u32> dyn[8]; VkBuffer vb[8] = {}; VkDeviceSize vo[8] = {}; VkBuffer ib = 0; VkDeviceSize io = 0; VkIndexType it = VK_INDEX_TYPE_UINT16; VkViewport vp = {};
};
static std::unordered_map<VkShaderModule, std::shared_ptr<Shader>> g_sh; static std::unordered_map<VkPipelineLayout, std::shared_ptr<Layout>> g_lay; static std::unordered_map<VkPipeline, std::shared_ptr<Pipe>> g_pipe;
static std::unordered_map<VkBuffer, Buf> g_buf; static std::unordered_map<VkDescriptorSet, std::map<u32, SetBuf>> g_set; static std::unordered_map<VkCommandBuffer, Rec> g_cb; static std::unordered_map<VkQueue, u32> g_queue;
static std::unordered_map<VkImageView, VkImage> g_view; static std::unordered_map<VkImage, int> g_swap; static VkExtent2D g_swapExt;
struct RpInfo { bool color, depth, clear; u32 depthAt; }; static std::unordered_map<VkRenderPass, RpInfo> g_rp; struct FbInfo { u32 w, h; bool swap; }; static std::unordered_map<VkFramebuffer, FbInfo> g_fb;
static VkRenderPass g_idPass;            // two attachments: who drew it, and depth

static u64 fnv(const Words& w) { u64 h = 14695981039346656037ull; for (u32 x : w) h = (h ^ x) * 1099511628211ull; return h; }
static void logf(const char* f, ...) { static bool on = GetEnvironmentVariableA("SWEATSHOP_PROBE_LOG", 0, 0) != 0; if (!on) return; char b[512]; va_list a; va_start(a, f); vsnprintf(b, 512, f, a); va_end(a); FILE* o = fopen("probe.log", "a"); if (o) { fputs(b, o); fputc('\n', o); fclose(o); } }

// ---- shaders ----
// Adds a flat output to a vertex shader that carries gl_InstanceIndex. Returns false when the shader has a shape this doesn't know.
static bool addInstance(const Words& in, Words& out, u32& loc) {
  if (in.size() < 5 || in[0] != 0x07230203) return false;
  u32 bound = in[3], entry = 0, i32 = 0, instVar = 0, instType = 0, maxLoc = 0; size_t firstFn = 0, lastDeco = 0; std::map<u32, u32> ptrIn; bool any = false;
  std::map<u32, std::pair<u32, u32>> ptrs; std::map<u32, u32> vars;
  for (size_t i = 5; i < in.size();) {
    u32 op = in[i] & 0xFFFF, n = in[i] >> 16; if (!n || i + n > in.size()) return false; const u32* w = &in[i];
    if (op == 15) { if (w[1] != 0 || entry) return false; entry = w[2]; }
    if (op == 71) { lastDeco = i + n; if (w[2] == 11 && w[3] == 43) instVar = w[1]; if (w[2] == 30) { any = true; maxLoc = std::max(maxLoc, w[3]); } }
    if (op == 72) lastDeco = i + n;
    if (op == 21 && w[2] == 32 && w[3] == 1) i32 = w[1];
    if (op == 32) ptrs[w[1]] = {w[2], w[3]};
    if (op == 59) vars[w[2]] = w[1];
    if (op == 54 && !firstFn) firstFn = i;
    i += n;
  }
  if (!entry || !firstFn || !lastDeco) return false;
  loc = any ? maxLoc + 1 : 0; if (loc >= g_maxLoc) return false;
  Words types, deco; auto id = [&] { return bound++; };
  if (!i32) { i32 = id(); types.insert(types.end(), {4u << 16 | 21, i32, 32, 1}); }
  bool made = !instVar; if (made) { u32 p = 0; for (auto& k : ptrs) if (k.second.first == 1 && k.second.second == i32) p = k.first; if (!p) { p = id(); types.insert(types.end(), {4u << 16 | 32, p, 1, i32}); }
    instVar = id(); types.insert(types.end(), {4u << 16 | 59, p, instVar, 1}); deco.insert(deco.end(), {4u << 16 | 71, instVar, 11, 43}); instType = i32; }
  else instType = ptrs[vars[instVar]].second;
  u32 po = 0; for (auto& k : ptrs) if (k.second.first == 3 && k.second.second == i32) po = k.first;
  if (!po) { po = id(); types.insert(types.end(), {4u << 16 | 32, po, 3, i32}); }
  u32 ov = id(); types.insert(types.end(), {4u << 16 | 59, po, ov, 3}); deco.insert(deco.end(), {4u << 16 | 71, ov, 30, loc}); deco.insert(deco.end(), {3u << 16 | 71, ov, 14});
  u32 v = id(), c = id(); Words body = {4u << 16 | 61, instType, v, instVar}; if (instType != i32) body.insert(body.end(), {4u << 16 | 124, i32, c, v}); body.insert(body.end(), {3u << 16 | 62, ov, instType != i32 ? c : v});
  out.assign(in.begin(), in.begin() + 5); bool inEntry = false, label = false, done = false;
  for (size_t i = 5; i < in.size();) {
    u32 op = in[i] & 0xFFFF, n = in[i] >> 16;
    if (i == firstFn) out.insert(out.end(), types.begin(), types.end());
    if (op == 54) inEntry = in[i + 2] == entry;
    if (inEntry && label && !done && op != 59 && op != 8 && op != 317) { out.insert(out.end(), body.begin(), body.end()); done = true; }
    size_t at = out.size(); out.insert(out.end(), in.begin() + i, in.begin() + i + n);
    if (op == 15) { out.push_back(ov); u32 add = 1; if (made) { out.push_back(instVar); add++; } out[at] = (n + add) << 16 | op; }
    if (op == 248 && inEntry) label = true;
    i += n; if (i == lastDeco) out.insert(out.end(), deco.begin(), deco.end());
  }
  out[3] = bound; return done;
}
static Words idFrag(u32 loc, u32 off) {
  Words w(ID_FRAG, ID_FRAG + sizeof ID_FRAG / 4);
  for (size_t i = 5; i < w.size(); i += w[i] >> 16) { u32 op = w[i] & 0xFFFF; if (op == 71 && w[i + 2] == 30 && w[i + 3] == 15) w[i + 3] = loc; if (op == 72 && w[i + 3] == 35 && w[i + 4] == 240) w[i + 4] = off; if (!(w[i] >> 16)) break; }
  return w;
}
// set << 16 | binding -> bytes per element of the array at the end of a storage buffer
static std::map<u32, u32> arrayStrides(const Words& w) {
  std::map<u32, u32> set, bind, stride, ptr, var, last, out;
  for (size_t i = 5; i < w.size();) { u32 op = w[i] & 0xFFFF, n = w[i] >> 16; if (!n) break;
    if (op == 71 && n > 3) { if (w[i + 2] == 34) set[w[i + 1]] = w[i + 3]; if (w[i + 2] == 33) bind[w[i + 1]] = w[i + 3]; if (w[i + 2] == 6) stride[w[i + 1]] = w[i + 3]; }
    if (op == 32) ptr[w[i + 1]] = w[i + 3];
    if (op == 59) var[w[i + 2]] = w[i + 1];
    if (op == 30 && n > 2) last[w[i + 1]] = w[i + n - 1];
    i += n; }
  for (auto& v : var) if (bind.count(v.first)) { u32 s = stride[last[ptr[v.second]]]; if (s) out[set[v.first] << 16 | bind[v.first]] = s; }
  return out;
}

// ---- things the game creates ----
static VKAPI_ATTR VkResult VKAPI_CALL hCreateBuffer(VkDevice v, const VkBufferCreateInfo* ci, const VkAllocationCallbacks* a, VkBuffer* o) {
  VkBufferCreateInfo c = *ci; c.usage |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT; VkResult r = d.vkCreateBuffer(v, &c, a, o); if (r == VK_SUCCESS) { Lk l(g_m); g_buf[*o] = {c.size}; } return r;
}
static VKAPI_ATTR void VKAPI_CALL hDestroyBuffer(VkDevice v, VkBuffer b, const VkAllocationCallbacks* a) { { Lk l(g_m); g_buf.erase(b); } d.vkDestroyBuffer(v, b, a); }
static VKAPI_ATTR VkResult VKAPI_CALL hCreateShaderModule(VkDevice v, const VkShaderModuleCreateInfo* ci, const VkAllocationCallbacks* a, VkShaderModule* o) {
  VkResult r = d.vkCreateShaderModule(v, ci, a, o); if (r == VK_SUCCESS) { auto s = std::make_shared<Shader>(); s->code.assign(ci->pCode, ci->pCode + ci->codeSize / 4); s->hash = fnv(s->code); Lk l(g_m); g_sh[*o] = s; } return r;
}
static VKAPI_ATTR void VKAPI_CALL hDestroyShaderModule(VkDevice v, VkShaderModule s, const VkAllocationCallbacks* a) { { Lk l(g_m); g_sh.erase(s); } d.vkDestroyShaderModule(v, s, a); }
static VKAPI_ATTR VkResult VKAPI_CALL hCreatePipelineLayout(VkDevice v, const VkPipelineLayoutCreateInfo* ci, const VkAllocationCallbacks* a, VkPipelineLayout* o) {
  VkResult r = d.vkCreatePipelineLayout(v, ci, a, o); if (r != VK_SUCCESS || !g_can) return r;
  auto L = std::make_shared<Layout>(); for (u32 i = 0; i < ci->pushConstantRangeCount; i++) { auto& p = ci->pPushConstantRanges[i]; L->pushSize = std::max(L->pushSize, p.offset + p.size); L->pushStages |= p.stageFlags; }
  L->pushStages &= ~VK_SHADER_STAGE_FRAGMENT_BIT; L->idOff = (L->pushSize + 3) & ~3u; if (L->idOff + 4 > g_maxPush) return r;
  L->pushStages &= VK_SHADER_STAGE_ALL_GRAPHICS; VkPushConstantRange pr[2] = {{VK_SHADER_STAGE_FRAGMENT_BIT, L->idOff, 4}, {L->pushStages, 0, L->pushSize}};
  VkPipelineLayoutCreateInfo c = *ci; c.pPushConstantRanges = pr; c.pushConstantRangeCount = L->pushStages && L->pushSize ? 2 : 1; if (c.pushConstantRangeCount == 1) L->pushSize = 0;
  if (d.vkCreatePipelineLayout(v, &c, 0, &L->twin) == VK_SUCCESS) { Lk l(g_m); g_lay[*o] = L; } return r;
}
static VKAPI_ATTR VkResult VKAPI_CALL hCreateRenderPass(VkDevice v, const VkRenderPassCreateInfo* ci, const VkAllocationCallbacks* a, VkRenderPass* o) {
  VkResult r = d.vkCreateRenderPass(v, ci, a, o); if (r == VK_SUCCESS && ci->subpassCount) { auto& s = ci->pSubpasses[0]; RpInfo i = {s.colorAttachmentCount > 0, false, true, 0}; if (s.pDepthStencilAttachment && s.pDepthStencilAttachment->attachment != VK_ATTACHMENT_UNUSED) { i.depth = true; i.depthAt = s.pDepthStencilAttachment->attachment; i.clear = ci->pAttachments[i.depthAt].loadOp != VK_ATTACHMENT_LOAD_OP_LOAD; } Lk l(g_m); g_rp[*o] = i; } return r;
}
static VKAPI_ATTR VkResult VKAPI_CALL hCreateRenderPass2(VkDevice v, const VkRenderPassCreateInfo2* ci, const VkAllocationCallbacks* a, VkRenderPass* o) {
  VkResult r = d.vkCreateRenderPass2(v, ci, a, o); if (r == VK_SUCCESS && ci->subpassCount) { auto& s = ci->pSubpasses[0]; RpInfo i = {s.colorAttachmentCount > 0, false, true, 0}; if (s.pDepthStencilAttachment && s.pDepthStencilAttachment->attachment != VK_ATTACHMENT_UNUSED) { i.depth = true; i.depthAt = s.pDepthStencilAttachment->attachment; i.clear = ci->pAttachments[i.depthAt].loadOp != VK_ATTACHMENT_LOAD_OP_LOAD; } Lk l(g_m); g_rp[*o] = i; } return r;
}
static VKAPI_ATTR VkResult VKAPI_CALL hCreateImageView(VkDevice v, const VkImageViewCreateInfo* ci, const VkAllocationCallbacks* a, VkImageView* o) { VkResult r = d.vkCreateImageView(v, ci, a, o); if (r == VK_SUCCESS) { Lk l(g_m); g_view[*o] = ci->image; } return r; }
static VKAPI_ATTR VkResult VKAPI_CALL hCreateFramebuffer(VkDevice v, const VkFramebufferCreateInfo* ci, const VkAllocationCallbacks* a, VkFramebuffer* o) {
  VkResult r = d.vkCreateFramebuffer(v, ci, a, o); if (r == VK_SUCCESS) { Lk l(g_m); FbInfo f = {ci->width, ci->height, false}; if (!(ci->flags & VK_FRAMEBUFFER_CREATE_IMAGELESS_BIT)) for (u32 i = 0; i < ci->attachmentCount; i++) f.swap |= g_swap.count(g_view[ci->pAttachments[i]]) != 0; g_fb[*o] = f; } return r;
}
static VKAPI_ATTR VkResult VKAPI_CALL hCreateSwapchain(VkDevice v, const VkSwapchainCreateInfoKHR* ci, const VkAllocationCallbacks* a, VkSwapchainKHR* o) { VkResult r = d.vkCreateSwapchainKHR(v, ci, a, o); if (r == VK_SUCCESS) { Lk l(g_m); g_swapExt = ci->imageExtent; } return r; }
static VKAPI_ATTR VkResult VKAPI_CALL hGetSwapchainImages(VkDevice v, VkSwapchainKHR s, uint32_t* n, VkImage* o) { VkResult r = d.vkGetSwapchainImagesKHR(v, s, n, o); if (o && r >= 0) { Lk l(g_m); for (u32 i = 0; i < *n; i++) g_swap[o[i]] = 1; } return r; }
static VKAPI_ATTR void VKAPI_CALL hUpdateDescriptorSets(VkDevice v, uint32_t n, const VkWriteDescriptorSet* w, uint32_t cn, const VkCopyDescriptorSet* c) {
  d.vkUpdateDescriptorSets(v, n, w, cn, c); Lk l(g_m);
  for (u32 i = 0; i < n; i++) if (w[i].descriptorType >= 6 && w[i].descriptorType <= 9 && w[i].pBufferInfo) g_set[w[i].dstSet][w[i].dstBinding] = {(u32)w[i].descriptorType, w[i].pBufferInfo[0].buffer, w[i].pBufferInfo[0].offset, w[i].pBufferInfo[0].range};
}

static void twin(const VkGraphicsPipelineCreateInfo& ci, VkPipeline made) {
  auto P = std::make_shared<Pipe>(); const VkPipelineShaderStageCreateInfo *vs = 0, *fs = 0; bool odd = false;
  for (u32 i = 0; i < ci.stageCount; i++) { auto& s = ci.pStages[i]; if (s.stage == VK_SHADER_STAGE_VERTEX_BIT) vs = &s; else if (s.stage == VK_SHADER_STAGE_FRAGMENT_BIT) fs = &s; else odd = true; }
  Lk l(g_m); if (fs && g_sh.count(fs->module)) P->fs = g_sh[fs->module]->hash;
  if (!vs || !g_sh.count(vs->module)) return;
  auto S = g_sh[vs->module]; P->vs = S->hash; P->strides = arrayStrides(S->code); if (ci.pInputAssemblyState) P->topo = ci.pInputAssemblyState->topology;
  if (auto* vi = ci.pVertexInputState) { for (u32 i = 0; i < vi->vertexBindingDescriptionCount; i++) { auto& b = vi->pVertexBindingDescriptions[i]; P->binds.push_back({b.binding, b.stride, (u32)b.inputRate}); } for (u32 i = 0; i < vi->vertexAttributeDescriptionCount; i++) { auto& b = vi->pVertexAttributeDescriptions[i]; P->attrs.push_back({b.location, b.binding, (u32)b.format, b.offset}); } }
  bool hasDepth = true; if (ci.renderPass) { if (g_rp.count(ci.renderPass)) hasDepth = g_rp[ci.renderPass].depth; }
  else { hasDepth = false; for (auto* p = (const VkBaseInStructure*)ci.pNext; p; p = p->pNext) if (p->sType == VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO) hasDepth = ((const VkPipelineRenderingCreateInfo*)p)->depthAttachmentFormat != VK_FORMAT_UNDEFINED; }
  P->depth = hasDepth && ci.pDepthStencilState && ci.pDepthStencilState->depthTestEnable;
  if (ci.pColorBlendState && ci.pColorBlendState->attachmentCount) { auto& b = ci.pColorBlendState->pAttachments[0]; P->soft = b.blendEnable && b.dstColorBlendFactor == VK_BLEND_FACTOR_ONE; }
  g_pipe[made] = P; auto L = g_lay.find(ci.layout); if (odd || !g_can || L == g_lay.end() || !L->second->twin) { logf("no twin: odd %d can %d layout %d", odd, g_can, L != g_lay.end()); return; }
  Words vw; u32 loc; if (!addInstance(S->code, vw, loc)) { logf("no twin: vertex shader %016llx", (unsigned long long)S->hash); return; }
  P->lay = L->second; Words fw = idFrag(loc, P->lay->idOff); VkShaderModule vm = 0, fm = 0; VkShaderModuleCreateInfo si = {VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; si.codeSize = vw.size() * 4; si.pCode = vw.data(); VkResult r = d.vkCreateShaderModule(g_dev, &si, 0, &vm); si.codeSize = fw.size() * 4; si.pCode = fw.data(); if (r == VK_SUCCESS) r = d.vkCreateShaderModule(g_dev, &si, 0, &fm);
  if (r == VK_SUCCESS) {
    VkPipelineShaderStageCreateInfo st[2] = {*vs, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}}; st[0].module = vm; st[0].pNext = 0; st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; st[1].module = fm; st[1].pName = "main";
    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb.attachmentCount = 1; cb.pAttachments = &ba;
    VkPipelineDepthStencilStateCreateInfo ds = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; if (P->depth) { ds.depthTestEnable = 1; ds.depthWriteEnable = ci.pDepthStencilState->depthWriteEnable; ds.depthCompareOp = ci.pDepthStencilState->depthCompareOp; }
    VkPipelineRasterizationStateCreateInfo rs = *ci.pRasterizationState; rs.rasterizerDiscardEnable = 0; rs.pNext = 0;
    std::vector<VkDynamicState> dy; if (ci.pDynamicState) for (u32 i = 0; i < ci.pDynamicState->dynamicStateCount; i++) { auto s = ci.pDynamicState->pDynamicStates[i]; if (s != VK_DYNAMIC_STATE_BLEND_CONSTANTS && s != VK_DYNAMIC_STATE_STENCIL_REFERENCE && s != VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK && s != VK_DYNAMIC_STATE_STENCIL_WRITE_MASK) dy.push_back(s); }
    VkPipelineDynamicStateCreateInfo di = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO}; di.dynamicStateCount = (u32)dy.size(); di.pDynamicStates = dy.data();
    VkGraphicsPipelineCreateInfo c = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO}; c.stageCount = 2; c.pStages = st; c.pVertexInputState = ci.pVertexInputState; c.pInputAssemblyState = ci.pInputAssemblyState; c.pViewportState = ci.pViewportState; c.pRasterizationState = &rs; c.pMultisampleState = &ms; c.pDepthStencilState = &ds; c.pColorBlendState = &cb; c.pDynamicState = &di; c.layout = P->lay->twin; c.renderPass = g_idPass;
    r = d.vkCreateGraphicsPipelines(g_dev, 0, 1, &c, 0, &P->twin); if (r != VK_SUCCESS) P->twin = 0;
  }
  if (r != VK_SUCCESS) logf("twin failed %d", r);
  if (vm) d.vkDestroyShaderModule(g_dev, vm, 0); if (fm) d.vkDestroyShaderModule(g_dev, fm, 0);
}
static VKAPI_ATTR VkResult VKAPI_CALL hCreateGraphicsPipelines(VkDevice v, VkPipelineCache pc, uint32_t n, const VkGraphicsPipelineCreateInfo* ci, const VkAllocationCallbacks* a, VkPipeline* o) {
  VkResult r = d.vkCreateGraphicsPipelines(v, pc, n, ci, a, o); if (r == VK_SUCCESS) for (u32 i = 0; i < n; i++) twin(ci[i], o[i]); return r;
}
static VKAPI_ATTR void VKAPI_CALL hDestroyPipeline(VkDevice v, VkPipeline p, const VkAllocationCallbacks* a) { { Lk l(g_m); auto i = g_pipe.find(p); if (i != g_pipe.end()) { if (i->second->twin) d.vkDestroyPipeline(v, i->second->twin, 0); g_pipe.erase(i); } } d.vkDestroyPipeline(v, p, a); }

// ---- noting a frame down ----
static Rec* rec(VkCommandBuffer c) { if (!g_rec) return 0; auto i = g_cb.find(c); return i == g_cb.end() ? 0 : &i->second; }
#define CB VkCommandBuffer c
#define V static VKAPI_ATTR void VKAPI_CALL
static VKAPI_ATTR VkResult VKAPI_CALL hBegin(CB, const VkCommandBufferBeginInfo* b) { { Lk l(g_m); if (g_rec) g_cb[c] = Rec(); } return d.vkBeginCommandBuffer(c, b); }
V hBindPipeline(CB, VkPipelineBindPoint bp, VkPipeline p) { d.vkCmdBindPipeline(c, bp, p); Lk l(g_m); if (auto* r = rec(c)) if (bp == VK_PIPELINE_BIND_POINT_GRAPHICS) { auto i = g_pipe.find(p); r->pipe = i == g_pipe.end() ? nullptr : i->second; } }
V hBindSets(CB, VkPipelineBindPoint bp, VkPipelineLayout y, uint32_t first, uint32_t n, const VkDescriptorSet* s, uint32_t dn, const uint32_t* dy) {
  d.vkCmdBindDescriptorSets(c, bp, y, first, n, s, dn, dy); Lk l(g_m); auto* r = rec(c); if (!r || bp != VK_PIPELINE_BIND_POINT_GRAPHICS) return; u32 at = 0;
  for (u32 i = 0; i < n && first + i < 8; i++) { r->sets[first + i] = s[i]; u32 k = 0; for (auto& b : g_set[s[i]]) k += b.second.type >= 8; k = std::min(k, dn - at); r->dyn[first + i].assign(dy + at, dy + at + k); at += k; }
}
V hBindVb(CB, uint32_t first, uint32_t n, const VkBuffer* b, const VkDeviceSize* o) { d.vkCmdBindVertexBuffers(c, first, n, b, o); Lk l(g_m); if (auto* r = rec(c)) for (u32 i = 0; i < n && first + i < 8; i++) { r->vb[first + i] = b[i]; r->vo[first + i] = o[i]; } }
V hBindIb(CB, VkBuffer b, VkDeviceSize o, VkIndexType t) { d.vkCmdBindIndexBuffer(c, b, o, t); Lk l(g_m); if (auto* r = rec(c)) { r->ib = b; r->io = o; r->it = t; } }
V hPush(CB, VkPipelineLayout y, VkShaderStageFlags s, uint32_t o, uint32_t n, const void* p) { d.vkCmdPushConstants(c, y, s, o, n, p); Lk l(g_m); if (auto* r = rec(c)) if (o + n <= 256) memcpy(r->push + o, p, n); }
#define STATE(call) { Lk l(g_m); if (auto* r = rec(c)) r->state.push_back([=](VkCommandBuffer c) { call; }); }
V hViewport(CB, uint32_t f, uint32_t n, const VkViewport* p) { d.vkCmdSetViewport(c, f, n, p); VkViewport q = *p; { Lk l(g_m); if (auto* r = rec(c)) r->vp = q; } if (f == 0) STATE(d.vkCmdSetViewport(c, 0, 1, &q)) }
V hScissor(CB, uint32_t f, uint32_t n, const VkRect2D* p) { d.vkCmdSetScissor(c, f, n, p); VkRect2D q = *p; if (f == 0) STATE(d.vkCmdSetScissor(c, 0, 1, &q)) }
V hBias(CB, float a, float b, float e) { d.vkCmdSetDepthBias(c, a, b, e); STATE(d.vkCmdSetDepthBias(c, a, b, e)) }
V hLine(CB, float a) { d.vkCmdSetLineWidth(c, a); STATE(d.vkCmdSetLineWidth(c, a)) }
V hCull(CB, VkCullModeFlags a) { d.vkCmdSetCullMode(c, a); STATE(d.vkCmdSetCullMode(c, a)) }
V hFront(CB, VkFrontFace a) { d.vkCmdSetFrontFace(c, a); STATE(d.vkCmdSetFrontFace(c, a)) }
V hTopo(CB, VkPrimitiveTopology a) { d.vkCmdSetPrimitiveTopology(c, a); STATE(d.vkCmdSetPrimitiveTopology(c, a)) }
V hDTest(CB, VkBool32 a) { d.vkCmdSetDepthTestEnable(c, a); STATE(d.vkCmdSetDepthTestEnable(c, a)) }
V hDWrite(CB, VkBool32 a) { d.vkCmdSetDepthWriteEnable(c, a); STATE(d.vkCmdSetDepthWriteEnable(c, a)) }
V hDCmp(CB, VkCompareOp a) { d.vkCmdSetDepthCompareOp(c, a); STATE(d.vkCmdSetDepthCompareOp(c, a)) }
V hBeginRendering(CB, const VkRenderingInfo* i) {
  d.vkCmdBeginRendering(c, i); Lk l(g_m); auto* r = rec(c); if (!r) return; Target t = {i->renderArea.offset.x + i->renderArea.extent.width, i->renderArea.offset.y + i->renderArea.extent.height, false, i->colorAttachmentCount > 0, i->pDepthAttachment && i->pDepthAttachment->imageView, true, 1};
  if (t.color && i->pColorAttachments[0].imageView) t.swap = g_swap.count(g_view[i->pColorAttachments[0].imageView]) || (i->pColorAttachments[0].resolveImageView && g_swap.count(g_view[i->pColorAttachments[0].resolveImageView])); else t.color = false;
  if (t.depth) { t.clear = i->pDepthAttachment->loadOp != VK_ATTACHMENT_LOAD_OP_LOAD; t.clearZ = i->pDepthAttachment->clearValue.depthStencil.depth; } r->passes.push_back(t); r->inPass = true;
}
V hEndRendering(CB) { d.vkCmdEndRendering(c); Lk l(g_m); if (auto* r = rec(c)) r->inPass = false; }
V hBeginRenderPass(CB, const VkRenderPassBeginInfo* i, VkSubpassContents s) {
  d.vkCmdBeginRenderPass(c, i, s); Lk l(g_m); auto* r = rec(c); if (!r) return; RpInfo p = g_rp[i->renderPass]; FbInfo f = g_fb[i->framebuffer]; Target t = {f.w, f.h, f.swap, p.color, p.depth, p.clear, 1}; if (p.depth && p.clear && p.depthAt < i->clearValueCount) t.clearZ = i->pClearValues[p.depthAt].depthStencil.depth; r->passes.push_back(t); r->inPass = true;
}
V hEndRenderPass(CB) { d.vkCmdEndRenderPass(c); Lk l(g_m); if (auto* r = rec(c)) r->inPass = false; }
V hBlit(CB, VkImage s, VkImageLayout sl, VkImage t, VkImageLayout tl, uint32_t n, const VkImageBlit* b, VkFilter f) {
  d.vkCmdBlitImage(c, s, sl, t, tl, n, b, f); Lk l(g_m); if (auto* r = rec(c)) if (g_swap.count(t) && n) { auto* o = b[0].dstOffsets; r->blit[0] = (float)o[0].x; r->blit[1] = (float)o[0].y; r->blit[2] = (float)(o[1].x - o[0].x); r->blit[3] = (float)(o[1].y - o[0].y); r->hasBlit = true; }
}
static void note(CB, int kind, u32 a, u32 b, u32 e, u32 f, u32 g, VkBuffer ind = 0, VkDeviceSize io = 0) {
  Lk l(g_m); auto* r = rec(c); if (!r || !r->inPass || !r->pipe || r->draws.size() > 20000) return; if (kind < 2 && (!a || !b)) return;
  Draw q; q.p = r->pipe; q.kind = kind; u32 v[5] = {a, b, e, f, g}; memcpy(q.a, v, sizeof v); q.ind = ind; q.indOff = io; memcpy(q.push, r->push, 256); memcpy(q.sets, r->sets, sizeof q.sets); for (int i = 0; i < 8; i++) q.dyn[i] = r->dyn[i]; memcpy(q.vb, r->vb, sizeof q.vb); memcpy(q.vo, r->vo, sizeof q.vo);
  q.ib = r->ib; q.io = r->io; q.it = r->it; q.dynEnd = r->state.size(); q.pass = (int)r->passes.size() - 1; q.full = kind == 0 && r->pipe->binds.empty() && a <= 6 && b == 1; q.vp = r->vp; r->draws.push_back(q);
}
V hDraw(CB, uint32_t a, uint32_t b, uint32_t e, uint32_t f) { d.vkCmdDraw(c, a, b, e, f); if (g_rec) note(c, 0, a, b, e, f, 0); }
V hDrawIndexed(CB, uint32_t a, uint32_t b, uint32_t e, int32_t f, uint32_t g) { d.vkCmdDrawIndexed(c, a, b, e, f, g); if (g_rec) note(c, 1, a, b, e, (u32)f, g); }
V hDrawIndirect(CB, VkBuffer b, VkDeviceSize o, uint32_t n, uint32_t s) { d.vkCmdDrawIndirect(c, b, o, n, s); if (g_rec) note(c, 2, n, s, 0, 0, 0, b, o); }
V hDrawIndexedIndirect(CB, VkBuffer b, VkDeviceSize o, uint32_t n, uint32_t s) { d.vkCmdDrawIndexedIndirect(c, b, o, n, s); if (g_rec) note(c, 3, n, s, 0, 0, 0, b, o); }

// ---- the second drawing ----
static u32 memType(u32 bits, VkMemoryPropertyFlags f) { for (u32 i = 0; i < g_mem.memoryTypeCount; i++) if (bits >> i & 1 && (g_mem.memoryTypes[i].propertyFlags & f) == f) return i; return ~0u; }
struct Img { VkImage i = 0; VkDeviceMemory m = 0; VkImageView v = 0; };
static bool mkImg(Img& o, u32 w, u32 h, VkFormat f, VkImageUsageFlags u, VkImageAspectFlags as) {
  VkImageCreateInfo ci = {VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO}; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = f; ci.extent = {w, h, 1}; ci.mipLevels = ci.arrayLayers = 1; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = u; if (d.vkCreateImage(g_dev, &ci, 0, &o.i) != VK_SUCCESS) return false;
  VkMemoryRequirements q; d.vkGetImageMemoryRequirements(g_dev, o.i, &q); VkMemoryAllocateInfo a = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; a.allocationSize = q.size; a.memoryTypeIndex = memType(q.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT); if (a.memoryTypeIndex == ~0u || d.vkAllocateMemory(g_dev, &a, 0, &o.m) != VK_SUCCESS) return false; d.vkBindImageMemory(g_dev, o.i, o.m, 0);
  VkImageViewCreateInfo vi = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO}; vi.image = o.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = f; vi.subresourceRange = {as, 0, 1, 0, 1}; return d.vkCreateImageView(g_dev, &vi, 0, &o.v) == VK_SUCCESS;
}
static void rmImg(Img& o) { if (o.v) d.vkDestroyImageView(g_dev, o.v, 0); if (o.i) d.vkDestroyImage(g_dev, o.i, 0); if (o.m) d.vkFreeMemory(g_dev, o.m, 0); }
struct Canvas { u32 w, h; Img id, z; VkFramebuffer fb = 0; bool world; VkDeviceSize at = 0; bool used = false; };

static bool capture(VkQueue q, const std::vector<VkCommandBuffer>& cbs) {
  std::vector<Rec*> rs; size_t nd = 0; for (auto c : cbs) { auto i = g_cb.find(c); if (i != g_cb.end()) { rs.push_back(&i->second); nd += i->second.draws.size(); } }
  if (!nd || !g_queue.count(q)) return false;
  // which draws can be told apart, and what sizes they're drawn at
  std::vector<Canvas> cv; auto canvas = [&](const Target& t, bool world) -> int { for (size_t i = 0; i < cv.size(); i++) if (cv[i].w == t.w && cv[i].h == t.h && cv[i].world == world) return (int)i; if (cv.size() >= 8 || t.w > 8192 || t.h > 8192) return -1; Canvas c; c.w = t.w; c.h = t.h; c.world = world; cv.push_back(c); return (int)cv.size() - 1; };
  auto usable = [](const Rec& r, const Draw& x) { return x.p->twin && !x.full && !x.p->soft && r.passes[x.pass].color; };
  for (auto* r : rs) for (auto& x : r->draws) if (usable(*r, x)) { canvas(r->passes[x.pass], false); if (x.p->depth) canvas(r->passes[x.pass], true); }
  VkDeviceSize total = 0; std::map<VkBuffer, std::pair<VkDeviceSize, VkDeviceSize>> bufs;
  for (auto& c : cv) { c.at = total; total += (VkDeviceSize)c.w * c.h * 16; }
  auto want = [&](VkBuffer b) { if (!b || bufs.count(b) || !g_buf.count(b)) return; VkDeviceSize n = g_buf[b].size & ~3ull; if (!n || n > (96u << 20) || total + n > (400u << 20)) return; bufs[b] = {total, n}; total += (n + 15) & ~15ull; };
  for (auto* r : rs) for (auto& x : r->draws) if (usable(*r, x)) { for (auto& b : x.p->binds) if (b.bind < 8) want(x.vb[b.bind]); if (x.kind & 1) want(x.ib); want(x.ind); for (auto s : x.sets) if (s) for (auto& b : g_set[s]) if (b.second.type != 7 || x.p->strides.size()) want(b.second.b); }
  if (!total) total = 16;
  VkBuffer hb = 0; VkDeviceMemory hm = 0; uint8_t* map = 0; VkCommandPool pool = 0; VkCommandBuffer c = 0; VkFence fence = 0; bool ok = true;
  { VkBufferCreateInfo bi = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO}; bi.size = total; bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT; ok = d.vkCreateBuffer(g_dev, &bi, 0, &hb) == VK_SUCCESS; }
  if (ok) { VkMemoryRequirements m; d.vkGetBufferMemoryRequirements(g_dev, hb, &m); VkMemoryAllocateInfo a = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO}; a.allocationSize = m.size; const VkMemoryPropertyFlags hv = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT; a.memoryTypeIndex = memType(m.memoryTypeBits, hv | VK_MEMORY_PROPERTY_HOST_CACHED_BIT); if (a.memoryTypeIndex == ~0u) a.memoryTypeIndex = memType(m.memoryTypeBits, hv);
    ok = a.memoryTypeIndex != ~0u && d.vkAllocateMemory(g_dev, &a, 0, &hm) == VK_SUCCESS && d.vkBindBufferMemory(g_dev, hb, hm, 0) == VK_SUCCESS && d.vkMapMemory(g_dev, hm, 0, VK_WHOLE_SIZE, 0, (void**)&map) == VK_SUCCESS; }
  for (auto& k : cv) if (ok) { ok = mkImg(k.id, k.w, k.h, VK_FORMAT_R32G32B32A32_UINT, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT) && mkImg(k.z, k.w, k.h, VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    if (ok) { VkImageView vs[2] = {k.id.v, k.z.v}; VkFramebufferCreateInfo f = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO}; f.renderPass = g_idPass; f.attachmentCount = 2; f.pAttachments = vs; f.width = k.w; f.height = k.h; f.layers = 1; ok = d.vkCreateFramebuffer(g_dev, &f, 0, &k.fb) == VK_SUCCESS; } }
  if (ok) { VkCommandPoolCreateInfo p = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO}; p.queueFamilyIndex = g_queue[q]; ok = d.vkCreateCommandPool(g_dev, &p, 0, &pool) == VK_SUCCESS; }
  if (ok) { VkCommandBufferAllocateInfo a = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO}; a.commandPool = pool; a.commandBufferCount = 1; ok = d.vkAllocateCommandBuffers(g_dev, &a, &c) == VK_SUCCESS; }
  if (ok) {
    VkCommandBufferBeginInfo b = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO}; d.vkBeginCommandBuffer(c, &b);
    VkMemoryBarrier mb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER, 0, VK_ACCESS_MEMORY_WRITE_BIT, VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT}; d.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, 0, 0, 0);
    // first pictures start out empty, and their layout is set by a pass with nothing in it
    for (int world = 0; world < 2; world++) {
      u32 id = 0; for (auto* r : rs) {
        size_t st = 0; int open = -1; 
        for (auto& x : r->draws) {
          id++; if (!usable(*r, x) || (world && !x.p->depth)) continue; const Target& t = r->passes[x.pass]; int k = canvas(t, world); if (k < 0) continue;
          if (open != x.pass) {
            if (open >= 0) d.vkCmdEndRenderPass(c);
            Canvas& cn = cv[k]; VkImageMemoryBarrier ib[2] = {{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}, {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER}}; for (auto& e : ib) { e.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT; e.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT; e.srcQueueFamilyIndex = e.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; }
            ib[0].image = cn.id.i; ib[0].oldLayout = cn.used ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED; ib[0].newLayout = VK_IMAGE_LAYOUT_GENERAL; ib[0].subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1}; ib[1] = ib[0]; ib[1].image = cn.z.i; ib[1].subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
            d.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, 0, 0, 0, 2, ib);
            VkRenderPassBeginInfo rb = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO}; rb.renderPass = g_idPass; rb.framebuffer = cn.fb; rb.renderArea.extent = {cn.w, cn.h}; d.vkCmdBeginRenderPass(c, &rb, VK_SUBPASS_CONTENTS_INLINE);
            if (!cn.used || (t.depth && t.clear)) { VkClearAttachment ca[2] = {}; u32 n = 0; if (!cn.used) { ca[n].aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; n++; } ca[n].aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT; ca[n].clearValue.depthStencil.depth = t.clearZ; n++; VkClearRect cr = {{{0, 0}, {cn.w, cn.h}}, 0, 1}; auto clr = (PFN_vkCmdClearAttachments)realGdpa(g_dev, "vkCmdClearAttachments"); clr(c, n, ca, 1, &cr); }
            cn.used = true; open = x.pass;
          }
          for (; st < x.dynEnd; st++) r->state[st](c);
          auto& L = *x.p->lay; d.vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, x.p->twin); for (int i = 0; i < 8; i++) if (x.sets[i]) d.vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, L.twin, i, 1, &x.sets[i], (u32)x.dyn[i].size(), x.dyn[i].data());
          for (auto& bd : x.p->binds) if (bd.bind < 8 && x.vb[bd.bind]) d.vkCmdBindVertexBuffers(c, bd.bind, 1, &x.vb[bd.bind], &x.vo[bd.bind]);
          if (L.pushSize) d.vkCmdPushConstants(c, L.twin, L.pushStages, 0, (L.pushSize + 3) & ~3u, x.push); d.vkCmdPushConstants(c, L.twin, VK_SHADER_STAGE_FRAGMENT_BIT, L.idOff, 4, &id);
          if (x.kind & 1) d.vkCmdBindIndexBuffer(c, x.ib, x.io, x.it);
          if (x.kind == 0) d.vkCmdDraw(c, x.a[0], x.a[1], x.a[2], x.a[3]); else if (x.kind == 1) d.vkCmdDrawIndexed(c, x.a[0], x.a[1], x.a[2], (int)x.a[3], x.a[4]); else if (x.kind == 2) d.vkCmdDrawIndirect(c, x.ind, x.indOff, x.a[0], x.a[1]); else d.vkCmdDrawIndexedIndirect(c, x.ind, x.indOff, x.a[0], x.a[1]);
        }
        if (open >= 0) d.vkCmdEndRenderPass(c);
      }
    }
    d.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb, 0, 0, 0, 0);
    for (auto& k : cv) if (k.used) { VkBufferImageCopy bc = {}; bc.bufferOffset = k.at; bc.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; bc.imageExtent = {k.w, k.h, 1}; d.vkCmdCopyImageToBuffer(c, k.id.i, VK_IMAGE_LAYOUT_GENERAL, hb, 1, &bc); }
    for (auto& k : bufs) { VkBufferCopy bc = {0, k.second.first, k.second.second}; d.vkCmdCopyBuffer(c, k.first, hb, 1, &bc); }
    mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT; d.vkCmdPipelineBarrier(c, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, 0, 0, 0); d.vkEndCommandBuffer(c);
    VkFenceCreateInfo fi = {VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; d.vkCreateFence(g_dev, &fi, 0, &fence); VkSubmitInfo si = {VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &c; ok = d.vkQueueSubmit(q, 1, &si, fence) == VK_SUCCESS; if (ok) ok = d.vkWaitForFences(g_dev, 1, &fence, 1, 20000000000ull) == VK_SUCCESS; if (!ok) { logf("too slow"); return false; }      // still being drawn, so nothing of it can be thrown away
  }
  if (ok) {
    std::string j; char t[256]; auto out = [&](const char* f, auto... a) { snprintf(t, sizeof t, f, a...); j += t; }; std::map<VkBuffer, int> bi; float r4[4] = {0, 0, (float)g_swapExt.width, (float)g_swapExt.height};
    for (auto* r : rs) { for (auto& x : r->draws) if (x.full && r->passes[x.pass].swap && x.vp.width) { r4[0] = x.vp.x; r4[1] = x.vp.height < 0 ? x.vp.y + x.vp.height : x.vp.y; r4[2] = x.vp.width; r4[3] = x.vp.height < 0 ? -x.vp.height : x.vp.height; } if (r->hasBlit) memcpy(r4, r->blit, sizeof r4); }
    out("{\"swap\":[%u,%u],\"out\":[%g,%g,%g,%g],\"images\":[", g_swapExt.width, g_swapExt.height, r4[0], r4[1], r4[2], r4[3]);
    bool first = true; for (auto& k : cv) if (k.used) { out("%s{\"w\":%u,\"h\":%u,\"world\":%s,\"at\":%llu}", first ? "" : ",", k.w, k.h, k.world ? "true" : "false", (unsigned long long)k.at); first = false; }
    j += "],\"buffers\":["; for (auto& k : bufs) { out("%s[%llu,%llu]", bi.empty() ? "" : ",", (unsigned long long)k.second.first, (unsigned long long)k.second.second); int n = (int)bi.size(); bi[k.first] = n; }
    auto bidx = [&](VkBuffer b) { auto i = bi.find(b); return i == bi.end() ? -1 : i->second; }; std::map<Pipe*, int> pi; std::string pj; j += "],\"draws\":[";
    bool fd = true; int passBase = 0; for (auto* r : rs) { for (auto& x : r->draws) {
      if (!pi.count(x.p.get())) { int n = (int)pi.size(); pi[x.p.get()] = n; auto& P = *x.p; std::string s = std::string(n ? "," : "") + "{\"vs\":\""; snprintf(t, sizeof t, "%016llx\",\"fs\":\"%016llx\",\"topo\":%u,\"depth\":%d,\"soft\":%d,\"ok\":%d,\"binds\":[", (unsigned long long)P.vs, (unsigned long long)P.fs, P.topo, P.depth, P.soft, P.twin != 0); s += t; for (size_t i = 0; i < P.binds.size(); i++) { snprintf(t, sizeof t, "%s[%u,%u,%u]", i ? "," : "", P.binds[i].bind, P.binds[i].stride, P.binds[i].rate); s += t; }
        s += "],\"attrs\":["; for (size_t i = 0; i < P.attrs.size(); i++) { snprintf(t, sizeof t, "%s[%u,%u,%u,%u]", i ? "," : "", P.attrs[i].loc, P.attrs[i].bind, P.attrs[i].fmt, P.attrs[i].off); s += t; } s += "],\"strides\":["; bool f1 = true; for (auto& k : P.strides) { snprintf(t, sizeof t, "%s[%u,%u,%u]", f1 ? "" : ",", k.first >> 16, k.first & 65535, k.second); s += t; f1 = false; } pj += s + "]}"; }
      const Target& T = r->passes[x.pass]; out("%s{\"pass\":%d,\"w\":%u,\"h\":%u,\"swap\":%d,\"color\":%d,\"pipe\":%d,\"kind\":%d,\"full\":%d,\"a\":[%u,%u,%u,%u,%u],\"ib\":[%d,%llu,%d],\"ind\":[%d,%llu],\"vb\":[", fd ? "" : ",", passBase + x.pass, T.w, T.h, T.swap, T.color, pi[x.p.get()], x.kind, x.full, x.a[0], x.a[1], x.a[2], x.a[3], x.a[4], bidx(x.ib), (unsigned long long)x.io, (int)x.it, bidx(x.ind), (unsigned long long)x.indOff); fd = false;
      for (int i = 0; i < 8; i++) out("%s[%d,%llu]", i ? "," : "", bidx(x.vb[i]), (unsigned long long)x.vo[i]);
      j += "],\"push\":\""; u32 pn = x.p->lay ? x.p->lay->idOff : 128; for (u32 i = 0; i < pn; i++) out("%02x", x.push[i]); j += "\",\"bufs\":["; bool f2 = true; for (int s = 0; s < 8; s++) if (x.sets[s]) { u32 dk = 0; for (auto& b : g_set[x.sets[s]]) { VkDeviceSize o = b.second.off; if (b.second.type >= 8 && dk < x.dyn[s].size()) o += x.dyn[s][dk++]; out("%s[%d,%u,%d,%llu,%u]", f2 ? "" : ",", s, b.first, bidx(b.second.b), (unsigned long long)o, b.second.type); f2 = false; } } j += "]}";
    } passBase += (int)r->passes.size(); }
    j += "],\"pipes\":[" + pj + "]}";
    char path[MAX_PATH] = ""; GetEnvironmentVariableA("SWEATSHOP_CAPTURE", path, MAX_PATH); wchar_t wp[MAX_PATH] = L""; GetEnvironmentVariableW(L"SWEATSHOP_CAPTURE", wp, MAX_PATH); HANDLE f = CreateFileW(wp, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, 0);
    if (f != INVALID_HANDLE_VALUE) { u64 n = j.size(); DWORD w; WriteFile(f, "SWCAP001", 8, &w, 0); WriteFile(f, &n, 8, &w, 0); WriteFile(f, j.data(), (DWORD)n, &w, 0); for (VkDeviceSize at = 0; at < total;) { DWORD k = (DWORD)std::min<VkDeviceSize>(total - at, 16 << 20); if (!WriteFile(f, map + at, k, &w, 0) || w != k) { ok = false; break; } at += k; } CloseHandle(f); } else ok = false;
    logf("captured %zu draws, %zu pictures, %zu buffers, %llu bytes", nd, cv.size(), bufs.size(), (unsigned long long)total);
  }
  if (fence) d.vkDestroyFence(g_dev, fence, 0); if (pool) d.vkDestroyCommandPool(g_dev, pool, 0); for (auto& k : cv) { if (k.fb) d.vkDestroyFramebuffer(g_dev, k.fb, 0); rmImg(k.id); rmImg(k.z); } if (hb) d.vkDestroyBuffer(g_dev, hb, 0); if (hm) d.vkFreeMemory(g_dev, hm, 0);
  return ok;
}

// ---- frame edges ----
static void afterSubmit(VkQueue q, const std::vector<VkCommandBuffer>& cbs) {
  Lk l(g_m); if (!g_rec) return; bool any = false; for (auto c : cbs) if (g_cb.count(c)) for (auto& p : g_cb[c].passes) any |= p.swap; for (auto c : cbs) if (g_cb.count(c)) any |= g_cb[c].hasBlit;
  static std::vector<VkCommandBuffer> all; all.insert(all.end(), cbs.begin(), cbs.end()); if (!any) return;       // wait for the submit that reaches the window
  bool ok = capture(q, all); all.clear(); g_rec = false; g_cb.clear(); logf("capture %s", ok ? "ok" : "failed"); if (ok) g_hold = true; else SetEvent(g_done);
}
static VKAPI_ATTR VkResult VKAPI_CALL hSubmit(VkQueue q, uint32_t n, const VkSubmitInfo* s, VkFence f) { VkResult r = d.vkQueueSubmit(q, n, s, f); if (g_rec && r == VK_SUCCESS) { std::vector<VkCommandBuffer> v; for (u32 i = 0; i < n; i++) v.insert(v.end(), s[i].pCommandBuffers, s[i].pCommandBuffers + s[i].commandBufferCount); afterSubmit(q, v); } return r; }
static VKAPI_ATTR VkResult VKAPI_CALL hSubmit2(VkQueue q, uint32_t n, const VkSubmitInfo2* s, VkFence f) { VkResult r = d.vkQueueSubmit2(q, n, s, f); if (g_rec && r == VK_SUCCESS) { std::vector<VkCommandBuffer> v; for (u32 i = 0; i < n; i++) for (u32 k = 0; k < s[i].commandBufferInfoCount; k++) v.push_back(s[i].pCommandBufferInfos[k].commandBuffer); afterSubmit(q, v); } return r; }
static VKAPI_ATTR VkResult VKAPI_CALL hPresent(VkQueue q, const VkPresentInfoKHR* p) {
  VkResult r = d.vkQueuePresentKHR(q, p);
  if (g_hold) { g_hold = false; SetEvent(g_done); WaitForSingleObject(g_go, 4000); }      // this very frame is on the screen: stay here until the launcher has frozen us
  else if (g_ask && WaitForSingleObject(g_ask, 0) == WAIT_OBJECT_0) { Lk l(g_m); g_cb.clear(); g_rec = g_can; if (!g_can) SetEvent(g_done); }
  return r;
}
static VKAPI_ATTR void VKAPI_CALL hGetQueue(VkDevice v, uint32_t f, uint32_t i, VkQueue* q) { d.vkGetDeviceQueue(v, f, i, q); Lk l(g_m); g_queue[*q] = f; }
static VKAPI_ATTR void VKAPI_CALL hGetQueue2(VkDevice v, const VkDeviceQueueInfo2* i, VkQueue* q) { d.vkGetDeviceQueue2(v, i, q); Lk l(g_m); g_queue[*q] = i->queueFamilyIndex; }

static VKAPI_ATTR VkResult VKAPI_CALL hCreateInstance(const VkInstanceCreateInfo* ci, const VkAllocationCallbacks* a, VkInstance* o) { VkResult r = ((PFN_vkCreateInstance)realGipa(0, "vkCreateInstance"))(ci, a, o); if (r == VK_SUCCESS) g_inst = *o; return r; }
static VKAPI_ATTR VkResult VKAPI_CALL hCreateDevice(VkPhysicalDevice p, const VkDeviceCreateInfo* ci, const VkAllocationCallbacks* a, VkDevice* o) {
  auto make = (PFN_vkCreateDevice)realGipa(g_inst, "vkCreateDevice"); VkPhysicalDeviceFeatures have = {}; ((PFN_vkGetPhysicalDeviceFeatures)realGipa(g_inst, "vkGetPhysicalDeviceFeatures"))(p, &have);
  // gl_PrimitiveID in a fragment shader needs the geometry shader feature
  VkDeviceCreateInfo c = *ci; VkPhysicalDeviceFeatures f = {}; VkBool32* chained = 0; VkBool32 old = 0; bool want = have.geometryShader != 0;
  if (want) { if (ci->pEnabledFeatures) { f = *ci->pEnabledFeatures; f.geometryShader = 1; c.pEnabledFeatures = &f; } else { for (auto* n = (VkBaseOutStructure*)ci->pNext; n; n = n->pNext) if (n->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) chained = &((VkPhysicalDeviceFeatures2*)n)->features.geometryShader; if (chained) { old = *chained; *chained = 1; } else { f.geometryShader = 1; c.pEnabledFeatures = &f; } } }
  VkResult r = make(p, &c, a, o); if (chained) *chained = old; if (r != VK_SUCCESS && want) { want = false; r = make(p, ci, a, o); } if (r != VK_SUCCESS) return r;
  Lk l(g_m); g_dev = *o; g_phys = p; realGdpa = (PFN_vkGetDeviceProcAddr)realGipa(g_inst, "vkGetDeviceProcAddr"); g_sh.clear(); g_lay.clear(); g_pipe.clear(); g_buf.clear(); g_set.clear(); g_cb.clear(); g_queue.clear(); g_view.clear(); g_swap.clear(); g_rp.clear(); g_fb.clear(); g_idPass = 0;
#define X(n) d.n = (PFN_##n)realGdpa(g_dev, #n);
  DEV_FNS(X)
#undef X
  if (!d.vkQueueSubmit2) d.vkQueueSubmit2 = (PFN_vkQueueSubmit2)realGdpa(g_dev, "vkQueueSubmit2KHR"); if (!d.vkCmdBeginRendering) { d.vkCmdBeginRendering = (PFN_vkCmdBeginRendering)realGdpa(g_dev, "vkCmdBeginRenderingKHR"); d.vkCmdEndRendering = (PFN_vkCmdEndRendering)realGdpa(g_dev, "vkCmdEndRenderingKHR"); }
  ((PFN_vkGetPhysicalDeviceMemoryProperties)realGipa(g_inst, "vkGetPhysicalDeviceMemoryProperties"))(p, &g_mem); VkPhysicalDeviceProperties pr; ((PFN_vkGetPhysicalDeviceProperties)realGipa(g_inst, "vkGetPhysicalDeviceProperties"))(p, &pr); g_maxPush = pr.limits.maxPushConstantsSize; g_maxLoc = std::min(pr.limits.maxVertexOutputComponents, pr.limits.maxFragmentInputComponents) / 4;
  VkAttachmentDescription at[2] = {}; at[0].format = VK_FORMAT_R32G32B32A32_UINT; at[1].format = VK_FORMAT_D32_SFLOAT; for (auto& x : at) { x.samples = VK_SAMPLE_COUNT_1_BIT; x.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; x.storeOp = VK_ATTACHMENT_STORE_OP_STORE; x.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; x.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; x.initialLayout = x.finalLayout = VK_IMAGE_LAYOUT_GENERAL; }
  VkAttachmentReference cr = {0, VK_IMAGE_LAYOUT_GENERAL}, zr = {1, VK_IMAGE_LAYOUT_GENERAL}; VkSubpassDescription sp = {}; sp.colorAttachmentCount = 1; sp.pColorAttachments = &cr; sp.pDepthStencilAttachment = &zr; VkRenderPassCreateInfo rp = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO}; rp.attachmentCount = 2; rp.pAttachments = at; rp.subpassCount = 1; rp.pSubpasses = &sp;
  g_can = want && g_ask && d.vkCreateRenderPass(g_dev, &rp, 0, &g_idPass) == VK_SUCCESS; logf("device: can %d push %u", g_can, g_maxPush); return r;
}

// ---- handing out functions ----
static PFN_vkVoidFunction hook(const char* n) {
  static const std::map<std::string, PFN_vkVoidFunction> h = {
#define H(a, b) {#a, (PFN_vkVoidFunction)b}, {#a "KHR", (PFN_vkVoidFunction)b}, {#a "EXT", (PFN_vkVoidFunction)b},
    H(vkCreateBuffer, hCreateBuffer) H(vkDestroyBuffer, hDestroyBuffer) H(vkCreateShaderModule, hCreateShaderModule) H(vkDestroyShaderModule, hDestroyShaderModule) H(vkCreatePipelineLayout, hCreatePipelineLayout) H(vkCreateRenderPass, hCreateRenderPass) H(vkCreateRenderPass2, hCreateRenderPass2)
    H(vkCreateImageView, hCreateImageView) H(vkCreateFramebuffer, hCreateFramebuffer) {"vkCreateSwapchainKHR", (PFN_vkVoidFunction)hCreateSwapchain}, {"vkGetSwapchainImagesKHR", (PFN_vkVoidFunction)hGetSwapchainImages}, H(vkUpdateDescriptorSets, hUpdateDescriptorSets) H(vkCreateGraphicsPipelines, hCreateGraphicsPipelines) H(vkDestroyPipeline, hDestroyPipeline)
    H(vkBeginCommandBuffer, hBegin) H(vkCmdBindPipeline, hBindPipeline) H(vkCmdBindDescriptorSets, hBindSets) H(vkCmdBindVertexBuffers, hBindVb) H(vkCmdBindIndexBuffer, hBindIb) H(vkCmdPushConstants, hPush) H(vkCmdSetViewport, hViewport) H(vkCmdSetScissor, hScissor) H(vkCmdSetDepthBias, hBias) H(vkCmdSetLineWidth, hLine)
    H(vkCmdSetCullMode, hCull) H(vkCmdSetFrontFace, hFront) H(vkCmdSetPrimitiveTopology, hTopo) H(vkCmdSetDepthTestEnable, hDTest) H(vkCmdSetDepthWriteEnable, hDWrite) H(vkCmdSetDepthCompareOp, hDCmp) H(vkCmdBeginRendering, hBeginRendering) H(vkCmdEndRendering, hEndRendering) H(vkCmdBeginRenderPass, hBeginRenderPass) H(vkCmdEndRenderPass, hEndRenderPass)
    H(vkCmdBlitImage, hBlit) H(vkCmdDraw, hDraw) H(vkCmdDrawIndexed, hDrawIndexed) H(vkCmdDrawIndirect, hDrawIndirect) H(vkCmdDrawIndexedIndirect, hDrawIndexedIndirect) H(vkQueueSubmit, hSubmit) H(vkQueueSubmit2, hSubmit2) {"vkQueuePresentKHR", (PFN_vkVoidFunction)hPresent}, H(vkGetDeviceQueue, hGetQueue) H(vkGetDeviceQueue2, hGetQueue2)
    {"vkCreateInstance", (PFN_vkVoidFunction)hCreateInstance}, {"vkCreateDevice", (PFN_vkVoidFunction)hCreateDevice}};
  auto i = h.find(n); return i == h.end() ? 0 : i->second;
}
static bool ready() {
  static bool ok = [] {
    wchar_t p[MAX_PATH]; GetSystemDirectoryW(p, MAX_PATH); wcscat(p, L"\\vulkan-1.dll"); HMODULE m = LoadLibraryW(p); if (!m) return false; realGipa = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(m, "vkGetInstanceProcAddr"); if (!realGipa) return false;
    char n[64]; auto ev = [&](const char* k) { snprintf(n, 64, "sweatshop_%s_%lu", k, GetCurrentProcessId()); return CreateEventA(0, FALSE, FALSE, n); }; if (GetEnvironmentVariableA("SWEATSHOP_CAPTURE", 0, 0)) { g_ask = ev("ask"); g_done = ev("done"); g_go = ev("go"); } return true;
  }(); return ok;
}
extern "C" __declspec(dllexport) VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(VkDevice v, const char* n) {
  if (!ready() || !n) return 0; if (!strcmp(n, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)vkGetDeviceProcAddr; if (!realGdpa) realGdpa = (PFN_vkGetDeviceProcAddr)realGipa(g_inst, "vkGetDeviceProcAddr");
  PFN_vkVoidFunction r = realGdpa(v, n), h = g_ask ? hook(n) : 0; return r && h ? h : r;
}
extern "C" __declspec(dllexport) VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance i, const char* n) {
  if (!ready() || !n) return 0; if (!strcmp(n, "vkGetInstanceProcAddr")) return (PFN_vkVoidFunction)vkGetInstanceProcAddr; if (!strcmp(n, "vkGetDeviceProcAddr")) return (PFN_vkVoidFunction)vkGetDeviceProcAddr;
  PFN_vkVoidFunction r = realGipa(i, n), h = g_ask ? hook(n) : 0; return r && h ? h : r;
}
BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
