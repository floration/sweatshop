// Render graph. Every frame the renderer declares its passes and the textures they read and write, the graph
// compiles that, then runs it:
//   - culling: a pass whose outputs nobody reads (and that isn't marked as a side effect, like drawing to the
//     screen) is dropped, and so are the passes that only fed it.
//   - lifetimes and aliasing: each virtual texture lives from its first to its last use; physical images are
//     pooled by (format, samples, size) and a texture reuses any pooled image that is free by then. Images stay
//     in the pool across frames, so after the first frame nothing is allocated.
//   - render passes: built and cached from each pass's attachments. Load ops come from the pass (clear / load /
//     don't care), store ops from whether anyone reads the texture later (an MSAA buffer that's only resolved is
//     never stored). Between passes every texture rests in SHADER_READ_ONLY_OPTIMAL; the backbuffer ends in
//     PRESENT_SRC.
//   - synchronisation: every render pass waits for earlier attachment writes and shader reads, and makes its own
//     writes visible to later fragment shaders (same queue, so that covers frames in flight too).
//   - framebuffers: cached by render pass + image views.
//   - GPU timing: a timestamp after every pass.
// Pipelines are created against rgCompatPass(), a render pass with the same attachment shape (formats, sample
// counts, resolves), which Vulkan treats as compatible with whatever ops the graph picks.
#pragma once
#include <map>
#include <functional>

enum RGLoad { RG_DONTCARE, RG_CLEAR, RG_LOAD };
struct RGAtt { int tex = -1; RGLoad load = RG_DONTCARE; VkClearValue clear = {}; };
struct RGTex {
  std::string name; VkFormat fmt; VkSampleCountFlagBits samples; u32 w, h;
  bool imported = false; VkImageView importView = 0; VkImageLayout importFinal = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  int phys = -1, first = 1 << 30, last = -1;
  bool needed = false;
};
struct RGPass {
  std::string name; int stage = 0;               // stage = pipeline stage number (1-12) for timing, 0 = none
  std::vector<RGAtt> colors; std::vector<int> resolves; RGAtt depth;
  std::vector<int> reads;                         // textures sampled by this pass's shaders
  bool sideEffect = false, live = false;
  VkBuffer readback = 0;                          // copy colours[0] here after the pass (host-visible, read frames later)
  std::function<void(VkCommandBuffer, const RGPass&)> exec;
  VkRenderPass rp = 0; VkFramebuffer fb = 0; u32 w = 0, h = 0;
};
struct RGPhys { VkFormat fmt; VkSampleCountFlagBits samples; u32 w, h; VkImage img; VkDeviceMemory mem; VkImageView view; VkDeviceSize bytes; int busyUntil; int idle; };
struct RGFb { VkFramebuffer fb; std::vector<VkImageView> views; };
static const int RG_IDLE_FRAMES = 8;   // a pooled image nobody used for this many frames is freed (frames in flight < this)

struct RGShape {   // the part of a render pass that decides pipeline compatibility
  std::vector<VkFormat> colors; VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT; bool resolve = false; VkFormat depth = VK_FORMAT_UNDEFINED;
};

struct RenderGraph {
  u32 W = 0, H = 0;
  std::vector<RGTex> tex;
  std::vector<RGPass> passes;
  std::vector<RGPhys> pool;
  std::map<std::string, VkRenderPass> rpCache;
  std::map<std::string, RGFb> fbCache;
};
static RenderGraph RG;

static const char* fmtName(VkFormat f) {
  switch (f) {
  case VK_FORMAT_R16G16B16A16_SFLOAT: return "RGBA16F";
  case VK_FORMAT_R32G32B32A32_SFLOAT: return "RGBA32F";
  case VK_FORMAT_B10G11R11_UFLOAT_PACK32: return "R11G11B10F";
  case VK_FORMAT_R16G16_SFLOAT: return "RG16F";
  case VK_FORMAT_R32_SFLOAT: return "R32F";
  case VK_FORMAT_R16_SFLOAT: return "R16F";
  case VK_FORMAT_D32_SFLOAT: return "D32F";
  case VK_FORMAT_B8G8R8A8_SRGB: return "BGRA8_SRGB";
  case VK_FORMAT_R8G8B8A8_SRGB: return "RGBA8_SRGB";
  case VK_FORMAT_R8G8B8A8_UNORM: return "RGBA8";
  default: return "?";
  }
}
static u32 fmtBytes(VkFormat f) {
  switch (f) {
  case VK_FORMAT_R32G32B32A32_SFLOAT: return 16;
  case VK_FORMAT_R16G16B16A16_SFLOAT: return 8;
  case VK_FORMAT_R16_SFLOAT: return 2;
  default: return 4;
  }
}

// ---- declaring a frame ---------------------------------------------------------------------------------------------
static void rgBegin(u32 W, u32 H) {
  if (W != RG.W || H != RG.H) {   // new size: drop everything sized to the old one
    vkDeviceWaitIdle(V.dev);
    for (auto& kv : RG.fbCache) vkDestroyFramebuffer(V.dev, kv.second.fb, 0);
    RG.fbCache.clear();
    for (auto& p : RG.pool) { vkDestroyImageView(V.dev, p.view, 0); vkDestroyImage(V.dev, p.img, 0); vkFreeMemory(V.dev, p.mem, 0); }
    RG.pool.clear();
    RG.W = W; RG.H = H;
  }
  // free images that have sat unused (a texture changed size or a pass went away), with their framebuffers
  for (int k = (int)RG.pool.size() - 1; k >= 0; k--) {
    RGPhys& p = RG.pool[k];
    if (p.idle <= RG_IDLE_FRAMES) continue;
    for (auto it = RG.fbCache.begin(); it != RG.fbCache.end();) {
      bool uses = std::find(it->second.views.begin(), it->second.views.end(), p.view) != it->second.views.end();
      if (uses) { vkDestroyFramebuffer(V.dev, it->second.fb, 0); it = RG.fbCache.erase(it); } else ++it;
    }
    vkDestroyImageView(V.dev, p.view, 0); vkDestroyImage(V.dev, p.img, 0); vkFreeMemory(V.dev, p.mem, 0);
    RG.pool.erase(RG.pool.begin() + k);
  }
  RG.tex.clear(); RG.passes.clear();
}
static void rgForgetFramebuffers() {   // swapchain views died: framebuffers that used them must go
  for (auto& kv : RG.fbCache) vkDestroyFramebuffer(V.dev, kv.second.fb, 0);
  RG.fbCache.clear();
}
static int rgCreate(const char* name, VkFormat fmt, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, float scale = 1.f) {
  RGTex t; t.name = name; t.fmt = fmt; t.samples = samples;
  t.w = tmax(1u, (u32)(RG.W * scale)); t.h = tmax(1u, (u32)(RG.H * scale));
  RG.tex.push_back(t);
  return (int)RG.tex.size() - 1;
}
static int rgCreateSized(const char* name, VkFormat fmt, u32 w, u32 h) {   // a fixed size, e.g. a statistics grid
  int t = rgCreate(name, fmt);
  RG.tex[t].w = tmax(1u, w); RG.tex[t].h = tmax(1u, h);
  return t;
}
static int rgImport(const char* name, VkImageView view, VkFormat fmt, VkImageLayout finalLayout) {
  int t = rgCreate(name, fmt);
  RG.tex[t].imported = true; RG.tex[t].importView = view; RG.tex[t].importFinal = finalLayout; RG.tex[t].needed = true;
  return t;
}
static RGPass& rgAddPass(const char* name, int stage) {
  RG.passes.push_back(RGPass());
  RGPass& p = RG.passes.back();
  p.name = name; p.stage = stage;
  return p;
}
static RGAtt rgAtt(int tex, RGLoad load, float r = 0, float g = 0, float b = 0, float a = 0) {
  RGAtt at; at.tex = tex; at.load = load;
  at.clear.color.float32[0] = r; at.clear.color.float32[1] = g; at.clear.color.float32[2] = b; at.clear.color.float32[3] = a;
  return at;
}
static RGAtt rgDepth(int tex, RGLoad load, float d) { RGAtt at; at.tex = tex; at.load = load; at.clear.depthStencil.depth = d; return at; }
static VkImageView rgView(int t) { return t < 0 ? 0 : RG.tex[t].imported ? RG.tex[t].importView : RG.pool[RG.tex[t].phys].view; }

// ---- render passes -------------------------------------------------------------------------------------------------
static VkRenderPass rgMakeRP(const std::vector<VkAttachmentDescription>& ad, int ncol, bool resolve, bool depth) {
  std::vector<VkAttachmentReference> cr, rr;
  for (int i = 0; i < ncol; i++) cr.push_back({(u32)i, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL});
  if (resolve) for (int i = 0; i < ncol; i++) rr.push_back({(u32)(ncol + i), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL});
  VkAttachmentReference dr = {(u32)(ad.size() - 1), VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sp = {};
  sp.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  sp.colorAttachmentCount = (u32)ncol; sp.pColorAttachments = cr.data();
  if (resolve) sp.pResolveAttachments = rr.data();
  if (depth) sp.pDepthStencilAttachment = &dr;
  VkSubpassDependency dep[2] = {};
  VkPipelineStageFlags gfx = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT |
                             VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  VkAccessFlags att = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  dep[0].srcSubpass = VK_SUBPASS_EXTERNAL; dep[0].dstSubpass = 0;
  dep[0].srcStageMask = gfx; dep[0].dstStageMask = gfx;
  dep[0].srcAccessMask = att;
  dep[0].dstAccessMask = att | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_SHADER_READ_BIT;
  dep[1].srcSubpass = 0; dep[1].dstSubpass = VK_SUBPASS_EXTERNAL;
  dep[1].srcStageMask = gfx; dep[1].dstStageMask = gfx;
  dep[1].srcAccessMask = att; dep[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT | att;
  VkRenderPassCreateInfo rpi = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
  rpi.attachmentCount = (u32)ad.size(); rpi.pAttachments = ad.data(); rpi.subpassCount = 1; rpi.pSubpasses = &sp;
  rpi.dependencyCount = 2; rpi.pDependencies = dep;
  VkRenderPass rp; VKC(vkCreateRenderPass(V.dev, &rpi, 0, &rp));
  return rp;
}
static std::string rgKey(const std::vector<VkAttachmentDescription>& ad, int ncol, bool resolve, bool depth) {
  std::string k;
  char b[96];
  for (auto& a : ad) { snprintf(b, sizeof b, "%d.%d.%d.%d.%d.%d|", a.format, a.samples, a.loadOp, a.storeOp, a.initialLayout, a.finalLayout); k += b; }
  snprintf(b, sizeof b, "%d%d%d", ncol, resolve, depth); k += b;
  return k;
}
static VkRenderPass rgCachedRP(const std::vector<VkAttachmentDescription>& ad, int ncol, bool resolve, bool depth) {
  std::string k = rgKey(ad, ncol, resolve, depth);
  auto it = RG.rpCache.find(k);
  if (it != RG.rpCache.end()) return it->second;
  VkRenderPass rp = rgMakeRP(ad, ncol, resolve, depth);
  RG.rpCache[k] = rp;
  return rp;
}
static VkAttachmentDescription rgDesc(VkFormat f, VkSampleCountFlagBits s, VkAttachmentLoadOp lo, VkAttachmentStoreOp so, VkImageLayout il, VkImageLayout fl) {
  VkAttachmentDescription a = {};
  a.format = f; a.samples = s; a.loadOp = lo; a.storeOp = so; a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; a.initialLayout = il; a.finalLayout = fl;
  return a;
}
// A render pass with this attachment shape, for creating pipelines up front.
static VkRenderPass rgCompatPass(const RGShape& s) {
  std::vector<VkAttachmentDescription> ad;
  VkImageLayout ro = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  for (VkFormat f : s.colors) ad.push_back(rgDesc(f, s.samples, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_IMAGE_LAYOUT_UNDEFINED, ro));
  if (s.resolve) for (VkFormat f : s.colors) ad.push_back(rgDesc(f, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE, VK_IMAGE_LAYOUT_UNDEFINED, ro));
  if (s.depth != VK_FORMAT_UNDEFINED) ad.push_back(rgDesc(s.depth, s.samples, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE, VK_IMAGE_LAYOUT_UNDEFINED, ro));
  return rgCachedRP(ad, (int)s.colors.size(), s.resolve, s.depth != VK_FORMAT_UNDEFINED);
}

// ---- compile -------------------------------------------------------------------------------------------------------
static void rgCompile() {
  int np = (int)RG.passes.size();
  // 1. cull, back to front: a pass lives if it has a side effect or writes something a living pass needs
  for (int i = np - 1; i >= 0; i--) {
    RGPass& p = RG.passes[i];
    bool live = p.sideEffect;
    for (auto& c : p.colors) if (RG.tex[c.tex].needed) live = true;
    for (int r : p.resolves) if (RG.tex[r].needed) live = true;
    if (p.depth.tex >= 0 && RG.tex[p.depth.tex].needed) live = true;
    p.live = live;
    if (!live) continue;
    for (int r : p.reads) RG.tex[r].needed = true;
    for (auto& c : p.colors) if (c.load == RG_LOAD) RG.tex[c.tex].needed = true;
    if (p.depth.tex >= 0 && p.depth.load == RG_LOAD) RG.tex[p.depth.tex].needed = true;
  }
  // 2. lifetimes
  auto touch = [](int t, int i) { if (t < 0) return; RGTex& x = RG.tex[t]; x.first = tmin(x.first, i); x.last = tmax(x.last, i); };
  for (int i = 0; i < np; i++) {
    RGPass& p = RG.passes[i];
    if (!p.live) continue;
    for (auto& c : p.colors) touch(c.tex, i);
    for (int r : p.resolves) touch(r, i);
    touch(p.depth.tex, i);
    for (int r : p.reads) touch(r, i);
  }
  // 3. physical images: reuse a pooled image of the same kind that is free by this texture's first use
  for (auto& ph : RG.pool) ph.busyUntil = -1;
  for (int i = 0; i < np; i++) {
    RGPass& p = RG.passes[i];
    if (!p.live) continue;
    auto place = [&](int t) {
      if (t < 0) return;
      RGTex& x = RG.tex[t];
      if (x.imported || x.phys >= 0 || x.last < 0) return;
      for (int k = 0; k < (int)RG.pool.size(); k++) {
        RGPhys& ph = RG.pool[k];
        if (ph.fmt == x.fmt && ph.samples == x.samples && ph.w == x.w && ph.h == x.h && ph.busyUntil < x.first) {
          x.phys = k; ph.busyUntil = x.last; return;
        }
      }
      RGPhys ph = {};
      ph.fmt = x.fmt; ph.samples = x.samples; ph.w = x.w; ph.h = x.h;
      VkImageUsageFlags use = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
        (isDepthFormat(x.fmt) ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
      ph.bytes = makeImage(x.fmt, x.w, x.h, 1, 1, x.samples, use, &ph.img, &ph.mem);
      ph.view = makeView(ph.img, x.fmt, VK_IMAGE_VIEW_TYPE_2D, 1, 1);
      ph.busyUntil = x.last;
      RG.pool.push_back(ph);
      x.phys = (int)RG.pool.size() - 1;
    };
    for (auto& c : p.colors) place(c.tex);
    for (int r : p.resolves) place(r);
    place(p.depth.tex);
    for (int r : p.reads) place(r);
  }
  for (auto& ph : RG.pool) ph.idle = ph.busyUntil < 0 ? ph.idle + 1 : 0;
  // 4. render passes + framebuffers
  VkImageLayout ro = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  for (int i = 0; i < np; i++) {
    RGPass& p = RG.passes[i];
    if (!p.live) continue;
    std::vector<VkAttachmentDescription> ad;
    std::vector<VkImageView> views;
    auto storeOp = [&](int t) { const RGTex& x = RG.tex[t]; return (x.imported || x.last > i || (p.readback && t == p.colors[0].tex)) ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE; };
    auto loadOp = [](RGLoad l) { return l == RG_CLEAR ? VK_ATTACHMENT_LOAD_OP_CLEAR : l == RG_LOAD ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE; };
    for (auto& c : p.colors) {
      const RGTex& x = RG.tex[c.tex];
      VkImageLayout il = c.load == RG_LOAD ? (x.imported ? x.importFinal : ro) : VK_IMAGE_LAYOUT_UNDEFINED;
      ad.push_back(rgDesc(x.fmt, x.samples, loadOp(c.load), storeOp(c.tex), il, x.imported ? x.importFinal : ro));
      views.push_back(rgView(c.tex));
    }
    for (int r : p.resolves) {
      const RGTex& x = RG.tex[r];
      ad.push_back(rgDesc(x.fmt, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE, storeOp(r), VK_IMAGE_LAYOUT_UNDEFINED, x.imported ? x.importFinal : ro));
      views.push_back(rgView(r));
    }
    if (p.depth.tex >= 0) {
      const RGTex& x = RG.tex[p.depth.tex];
      ad.push_back(rgDesc(x.fmt, x.samples, loadOp(p.depth.load), storeOp(p.depth.tex), p.depth.load == RG_LOAD ? ro : VK_IMAGE_LAYOUT_UNDEFINED, ro));
      views.push_back(rgView(p.depth.tex));
    }
    p.rp = rgCachedRP(ad, (int)p.colors.size(), !p.resolves.empty(), p.depth.tex >= 0);
    int t0 = !p.colors.empty() ? p.colors[0].tex : p.depth.tex;
    p.w = RG.tex[t0].w; p.h = RG.tex[t0].h;
    char kb[64]; snprintf(kb, sizeof kb, "%p:%u:%u", (void*)p.rp, p.w, p.h);
    std::string key = kb;
    for (VkImageView v : views) { snprintf(kb, sizeof kb, ":%p", (void*)v); key += kb; }
    auto it = RG.fbCache.find(key);
    if (it != RG.fbCache.end()) p.fb = it->second.fb;
    else {
      VkFramebufferCreateInfo fc = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
      fc.renderPass = p.rp; fc.attachmentCount = (u32)views.size(); fc.pAttachments = views.data();
      fc.width = p.w; fc.height = p.h; fc.layers = 1;
      VKC(vkCreateFramebuffer(V.dev, &fc, 0, &p.fb));
      RG.fbCache[key] = {p.fb, views};
    }
  }
}

// ---- run -----------------------------------------------------------------------------------------------------------
// Writes a timestamp before the first pass and after every pass; stageOf[i] gets the stage of interval i.
static int rgExecute(VkCommandBuffer cb, VkQueryPool qp, int maxStamps, int* stageOf, std::string* nameOf) {
  int n = 0;
  if (qp) vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, qp, 0);
  for (auto& p : RG.passes) {
    if (!p.live) continue;
    std::vector<VkClearValue> cv;
    for (auto& c : p.colors) cv.push_back(c.clear);
    for (size_t r = 0; r < p.resolves.size(); r++) cv.push_back(VkClearValue());
    if (p.depth.tex >= 0) cv.push_back(p.depth.clear);
    VkRenderPassBeginInfo rbi = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    rbi.renderPass = p.rp; rbi.framebuffer = p.fb; rbi.renderArea = {{0, 0}, {p.w, p.h}};
    rbi.clearValueCount = (u32)cv.size(); rbi.pClearValues = cv.data();
    vkCmdBeginRenderPass(cb, &rbi, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport vp = {0, 0, (float)p.w, (float)p.h, 0, 1};
    VkRect2D sc = {{0, 0}, {p.w, p.h}};
    vkCmdSetViewport(cb, 0, 1, &vp);
    vkCmdSetScissor(cb, 0, 1, &sc);
    if (p.exec) p.exec(cb, p);
    vkCmdEndRenderPass(cb);
    if (p.readback && !p.colors.empty() && !RG.tex[p.colors[0].tex].imported) {
      // GPU -> CPU: the small result image into a host buffer; the CPU reads it once this frame's fence signals
      const RGTex& t = RG.tex[p.colors[0].tex];
      VkImageMemoryBarrier b = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
      b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      b.image = RG.pool[t.phys].img; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
      b.oldLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
      b.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT; b.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
      vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b);
      VkBufferImageCopy c = {};
      c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
      c.imageExtent = {t.w, t.h, 1};
      vkCmdCopyImageToBuffer(cb, b.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, p.readback, 1, &c);
      b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
      b.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
      vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                           0, 0, 0, 0, 0, 1, &b);
      VkMemoryBarrier hb = {VK_STRUCTURE_TYPE_MEMORY_BARRIER};
      hb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; hb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
      vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &hb, 0, 0, 0, 0);
    }
    if (qp && n + 1 < maxStamps) {
      stageOf[n] = p.stage; nameOf[n] = p.name; n++;
      vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, qp, n);
    }
  }
  return n;
}

// A printable summary for the console's "graph" command.
static void rgDescribe(void (*out)(const char*, ...)) {
  out("render graph: %d passes, %d textures, %d pooled images", (int)RG.passes.size(), (int)RG.tex.size(), (int)RG.pool.size());
  for (auto& p : RG.passes) {
    std::string s = p.live ? "  PASS " : "  CULLED ";
    s += p.name;
    if (p.stage) { char b[16]; snprintf(b, sizeof b, " [stage %d]", p.stage); s += b; }
    s += "  writes:";
    for (auto& c : p.colors) { s += " "; s += RG.tex[c.tex].name; s += c.load == RG_CLEAR ? "(clear)" : c.load == RG_LOAD ? "(load)" : ""; }
    for (int r : p.resolves) { s += " ->"; s += RG.tex[r].name; }
    if (p.depth.tex >= 0) { s += " depth:"; s += RG.tex[p.depth.tex].name; }
    if (!p.reads.empty()) { s += "  reads:"; for (int r : p.reads) { s += " "; s += RG.tex[r].name; } }
    out("%s", s.c_str());
  }
  double mb = 0;
  for (auto& ph : RG.pool) mb += ph.bytes / (1024.0 * 1024.0);
  for (auto& t : RG.tex) {
    if (t.imported) { out("  TEX %-14s %-11s imported", t.name.c_str(), fmtName(t.fmt)); continue; }
    out("  TEX %-14s %-11s %ux%u x%d  %s", t.name.c_str(), fmtName(t.fmt), t.w, t.h, (int)t.samples,
        t.phys >= 0 ? ("image #" + std::to_string(t.phys)).c_str() : "(unused)");
  }
  out("  pooled image memory: %.1f MB", mb);
}
