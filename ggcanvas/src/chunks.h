// chunks.h - included inside struct Renderer: graphics memory for the painting, in chunks of 128 x 128 cells.
// The images of the painting are "sparse": as large as the whole sheet, but with memory behind them only where there is paint. Bare
// canvas costs nothing. When the card is full, chunks nobody is working on wait in the computer's own memory and come back when
// they are needed. On cards that cannot do this (sparse is false) the images are ordinary ones and everything is always there.

static const int CH = 128, NIMG = 7; static const u32 P_BASE = 1, P_X8 = 2, P_X12 = 4, P_TECH = 8, P_SCR = 16, P_LOOK = 32, P_UND = 64, P_UNDX = 128; static const VkDeviceSize UNIT = CH * CH * 8; // one layer of one chunk
// A chunk outside the graphics card: which layers hold anything, and those layers. since: when it was sent away, on the studio clock.
// Back on the card it keeps that time until the app has made up for the drying it missed; then it is -1.
struct Held { u64 mask = 0; std::vector<u8> z; double since = -1; const u8* layer(int l) const { if (!(mask >> l & 1)) return 0; size_t n = 0; for (u64 m = mask & ((1ull << l) - 1); m; m &= m - 1) n++; return &z[n * UNIT]; } };
// g, gn: on sheets of many cells, chunks get their memory in groups of up to grp side by side, all or none. g is the first of the
// group and gn, kept there, how many it has. Drivers get slower with every separate piece of memory behind an image.
// deep: stiff paint gets heaped on here, so wet paint may end up under wet paint. Only such chunks have the layers for that.
struct Chunk { int g = 0, gn = 0; u32 pick = 0; u32 have = 0; bool look = false, parked = false, hot = false, deep = false; int region = -1; u32 seen = 0, lseen = 0; u32 unit[NUNIT]; Held held; };
bool sparse = false, noSparse = false, logBinds = false; std::vector<Chunk> ck; int grp = 1; u32 stamp = 0; int CX = 0, CY = 0, xLayers = 0; u32 tick = 1; double clock = 0; std::vector<int> gone; int trips = 0; double tripSec = 0, bindSec = 0; size_t binds = 0; // gone: chunks sent away since the app last looked
// memory comes from the driver in blocks of 64 MB, cut into units
static const u32 PER = 512; std::vector<VkDeviceMemory> blk; std::vector<u32> freeU; size_t capU = 0; int capMB = 0; u32 poolType = 0, poolBits = ~0u; VkFence bindF = 0; std::vector<VkSparseImageMemoryBind> bq[NIMG];
int nBlk() const { int n = 0; for (VkDeviceMemory m : blk) n += m != 0; return n; }
double usedMB() const { return (nBlk() * (double)PER - (double)freeU.size() * grp) / 8; } // freeU: the first unit of every free row of grp

static int partOf(int l) { return l < NLAYER ? P_BASE : l < NLAYER + 8 ? P_X8 : l < FTECH ? P_X12 : l < FUND ? P_TECH : l < FUND + 10 ? P_UND : l < NALL ? P_UNDX : l == NALL ? P_SCR : P_LOOK; }
// layer l counted through all the images: the painting, then the copying room, the picture and its heights
Img& imgOf(int l, int& layer) { layer = l < NLAYER ? l : l < FTECH ? l - NLAYER : l < FUND ? l - FTECH : l < NALL ? l - FUND : 0; return l < NLAYER ? canvas : l < FTECH ? extra : l < FUND ? tech : l < NALL ? under : l == NALL ? scratch : l == NALL + 1 ? surfI : hgt; }
static int slotOf(int l) { return l < NLAYER ? 0 : l < FTECH ? 1 : l < FUND ? 2 : l < NALL ? 3 : l - NALL + 4; }
u32 wanted() const { return P_BASE | (xLayers >= 8 ? P_X8 : 0) | (xLayers >= 12 ? P_X12 : 0) | (techOn ? P_TECH : 0) | (techOn > 1 ? P_SCR : 0) | (underOn ? P_UND | (xLayers ? P_UNDX : 0) : 0); }
u32 haveOf(const Chunk& c) const { return sparse ? c.have : wanted(); }
static int unitsIn(u32 parts) { int n = 0; for (int l = 0; l < NUNIT; l++) n += (parts & partOf(l)) != 0; return n; }
int chunkUnits() const { return unitsIn(wanted()) + 2; }
// how many chunks can be on the card at once
size_t roomFor() const { if (!sparse) return ck.size(); const size_t fixed = surfM.mips < 2 ? ck.size() * 2 : 0; return capU > fixed ? (capU - fixed) / (fixed ? unitsIn(wanted()) : chunkUnits()) : 0; }
// Megabytes other programs leave free on the card, as far as the driver tells
bool budgetKnown = false; double freeCardMB() const {
    if (!budgetKnown) return 1e9; VkPhysicalDeviceMemoryBudgetPropertiesEXT b = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT }; VkPhysicalDeviceMemoryProperties2 p = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2 }; p.pNext = &b; vkGetPhysicalDeviceMemoryProperties2(pd, &p); const u32 h = mp.memoryTypes[poolType].heapIndex; return ((double)b.heapBudget[h] - (double)b.heapUsage[h]) / 1048576;
}

bool grow() {
    if ((nBlk() + 1) * (size_t)PER > capU) return false; if (capMB <= 0 && freeCardMB() < 400) { capU = nBlk() * (size_t)PER; return false; } VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = PER * UNIT; ai.memoryTypeIndex = poolType; VkDeviceMemory m; if (vkAllocateMemory(dev, &ai, 0, &m) < 0) { capU = nBlk() * (size_t)PER; return false; }
    size_t i = 0; while (i < blk.size() && blk[i]) i++; if (i == blk.size()) blk.push_back(m); else blk[i] = m; for (int k = PER - grp; k >= 0; k -= grp) freeU.push_back((u32)i * PER + k); return true;
}
// Gives blocks nobody uses back to the driver
void trim() {
    const u32 full = PER / grp; std::vector<u32> n(blk.size(), 0); for (u32 u : freeU) n[u / PER]++; std::vector<u32> keep; for (u32 u : freeU) if (n[u / PER] < full) keep.push_back(u); for (size_t i = 0; i < blk.size(); i++) if (blk[i] && n[i] == full) { vkFreeMemory(dev, blk[i], 0); blk[i] = 0; } freeU.swap(keep);
}
// w x h chunks of layer l, starting at chunk k; no memory: whatever is behind them is taken away
void bindBox(int k, int w, int h, int l, VkDeviceMemory m = 0, VkDeviceSize at = 0) { VkSparseImageMemoryBind b = {}; int y; imgOf(l, y); b.subresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)y }; b.offset = { k % CX * CH, k / CX * CH, 0 }; b.extent = { (u32)(w * CH), (u32)(h * CH), 1 }; b.memory = m; b.memoryOffset = at; bq[slotOf(l)].push_back(b); }
// The groups that hold these chunks, each once
std::vector<int> groups(const std::vector<int>& ks) { stamp++; std::vector<int> o; for (int k : ks) { Chunk& c = ck[ck[k].g]; if (c.pick != stamp) { c.pick = stamp; o.push_back(ck[k].g); } } return o; }
void bindGroup(int g, u32 parts) { for (int l = 0; l < NUNIT; l++) if (parts & partOf(l)) { const u32 u = freeU.back(); freeU.pop_back(); ck[g].unit[l] = u; bindBox(g, ck[g].gn, 1, l, blk[u / PER], u % PER * UNIT); } for (int k = g; k < g + ck[g].gn; k++) { if (parts & P_LOOK) ck[k].look = true; ck[k].have |= parts & ~P_LOOK; } }
void release(int g, u32 parts) { for (int l = 0; l < NUNIT; l++) if (parts & partOf(l)) freeU.push_back(ck[g].unit[l]); for (int k = g; k < g + ck[g].gn; k++) { if (parts & P_LOOK) ck[k].look = false; ck[k].have &= ~parts; } }
// All the memory of these groups goes back to the pool. Neighbours in a row go together, which is much faster.
void unbindGroups(std::vector<int>& gs) {
    auto partsOf = [&](int g) { return ck[g].have | (ck[g].look && surfM.mips > 1 ? P_LOOK : 0); }; std::sort(gs.begin(), gs.end());
    for (size_t i = 0; i < gs.size();) { const int a = gs[i]; const u32 p = partsOf(a); int e = a; size_t j = i; while (j < gs.size() && gs[j] == e && e / CX == a / CX && partsOf(e) == p) { e += ck[gs[j]].gn; j++; } for (int l = 0; l < NUNIT; l++) if (p & partOf(l)) bindBox(a, e - a, 1, l); for (; i < j; i++) release(gs[i], p); }
}
void flushBinds() {
    VkImage im[NIMG] = { canvas.i, extra.i, tech.i, under.i, scratch.i, surfI.i, hgt.i }; VkSparseImageMemoryBindInfo bi[NIMG]; u32 n = 0; for (int i = 0; i < NIMG; i++) if (!bq[i].empty()) bi[n++] = { im[i], (u32)bq[i].size(), bq[i].data() }; if (!n) return;
    const double t0 = nowSec(); for (auto& v : bq) binds += v.size(); struct Clock { double t; double& s; ~Clock() { s += nowSec() - t; } } clock_{ t0, bindSec }; if (!bindF) { VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; VKC(vkCreateFence(dev, &fi, 0, &bindF)); } VkBindSparseInfo si = { VK_STRUCTURE_TYPE_BIND_SPARSE_INFO }; si.imageBindCount = n; si.pImageBinds = bi; VKC(vkQueueBindSparse(q, 1, &si, bindF)); VKC(vkWaitForFences(dev, 1, &bindF, VK_TRUE, UINT64_MAX)); VKC(vkResetFences(dev, 1, &bindF)); if (logBinds && nowSec() - t0 > .1) { size_t m = 0, off = 0; for (auto& v : bq) for (auto& b : v) m++, off += !b.memory; LOG("       slow binding: %d on, %d off in %.0f ms, with %.0f MB in use, %.0f MB free on the card", (int)(m - off), (int)off, (nowSec() - t0) * 1000, usedMB(), freeCardMB()); } for (auto& v : bq) v.clear();
}
void staging(VkDeviceSize n) { if (stage.size >= n) return; VKC(vkDeviceWaitIdle(dev)); freeBuf(stage); stage = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, true, true); }
VkBufferImageCopy patch(int k, int l, VkDeviceSize at) { VkBufferImageCopy r = {}; int y; imgOf(l, y); r.bufferOffset = at; r.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, (u32)y, 1 }; r.imageOffset = { k % CX * CH, k / CX * CH, 0 }; r.imageExtent = { (u32)CH, (u32)CH, 1 }; return r; }
static bool zero(const u8* p) { const u64* q_ = (const u64*)p; for (size_t i = 0; i < UNIT / 8; i++) if (q_[i]) return false; return true; }

// Copies chunks off the card. out[i] belongs to ks[i]; layers that hold nothing are left out.
void pull(const std::vector<int>& ks, std::vector<Held>& out) {
    out.assign(ks.size(), {}); const u32 parts = wanted() & ~P_SCR; const size_t batch = 64;
    for (size_t a = 0; a < ks.size(); a += batch) {
        const size_t n = tmin(batch, ks.size() - a); struct Part { int i, l; }; std::vector<Part> ps; for (size_t i = 0; i < n; i++) for (int l = 0; l < NALL; l++) if (haveOf(ck[ks[a + i]]) & parts & partOf(l)) ps.push_back({ (int)i, l }); if (ps.empty()) continue; staging(ps.size() * UNIT);
        now([&](VkCommandBuffer c) { for (size_t j = 0; j < ps.size(); j++) { int y; VkBufferImageCopy r = patch(ks[a + ps[j].i], ps[j].l, j * UNIT); vkCmdCopyImageToBuffer(c, imgOf(ps[j].l, y).i, GEN, stage.b, 1, &r); } });
        std::vector<size_t> first(n + 1, ps.size()); for (size_t j = ps.size(); j-- > 0;) first[ps[j].i] = j; for (size_t i = n; i-- > 0;) first[i] = tmin(first[i], first[i + 1]);
        parFor((int)n, [&](int i) { Held& h = out[a + i]; std::vector<size_t> js; for (size_t j = first[i]; j < first[i + 1]; j++) if (!zero(stage.p + j * UNIT)) { h.mask |= 1ull << ps[j].l; js.push_back(j); } h.z.resize(js.size() * UNIT); for (size_t m = 0; m < js.size(); m++) memcpy(&h.z[m * UNIT], stage.p + js[m] * UNIT, UNIT); const double s = ck[ks[a + i]].held.since; h.since = s >= 0 ? s : clock; });
    }
}
// One layer of everything there is, wherever it is kept: tab gets a pointer for every chunk, 0 where there is nothing. For the tests.
void readLayer(int l, std::vector<u8>& px, std::vector<const u8*>& tab) {
    tab.assign(ck.size(), 0); std::vector<int> ks; for (int k = 0; k < (int)ck.size(); k++) if (ck[k].parked) tab[k] = l < NALL ? ck[k].held.layer(l) : 0; else if (l > NALL ? ck[k].look : (haveOf(ck[k]) & partOf(l)) != 0) ks.push_back(k);
    px.resize(ks.size() * UNIT); const size_t batch = 1024; for (size_t a = 0; a < ks.size(); a += batch) { const size_t n = tmin(batch, ks.size() - a); staging(n * UNIT); now([&](VkCommandBuffer c) { for (size_t j = 0; j < n; j++) { int y; VkBufferImageCopy r = patch(ks[a + j], l, j * UNIT); vkCmdCopyImageToBuffer(c, imgOf(l, y).i, GEN, stage.b, 1, &r); } }); memcpy(&px[a * UNIT], stage.p, n * UNIT); }
    for (size_t j = 0; j < ks.size(); j++) tab[ks[j]] = &px[j * UNIT];
}
static double freeRamMB() { MEMORYSTATUSEX ms = { sizeof ms }; GlobalMemoryStatusEx(&ms); return (double)tmin(ms.ullAvailPhys, ms.ullAvailPageFile) / 1048576; }
// Sends the chunks that were not looked at for longest to the computer's memory. n: units wanted. False if it cannot be done.
bool evict(size_t n) {
    std::vector<int> c; for (int g = 0; g < (int)ck.size(); g += ck[g].gn) { Chunk& q_ = ck[g]; if (!q_.have && !(q_.look && surfM.mips > 1)) continue; for (int k = g + 1; k < g + q_.gn; k++) { q_.seen = tmax(q_.seen, ck[k].seen); q_.lseen = tmax(q_.lseen, ck[k].lseen); q_.hot |= ck[k].hot; } if (q_.seen < tick && q_.lseen < tick) c.push_back(g); }
    std::sort(c.begin(), c.end(), [&](int p, int q_) { const Chunk &x = ck[p], &y = ck[q_]; if (!x.have != !y.have) return !x.have; if (x.hot != y.hot) return y.hot; const u32 s = tmax(x.seen, x.lseen), t = tmax(y.seen, y.lseen); return s != t ? s < t : p < q_; });
    const size_t goal = tmax(n, capU / 32); size_t got = 0; std::vector<int> go, full; for (int g : c) { if (got >= goal) break; got += (size_t)(unitsIn(ck[g].have) + (ck[g].look && surfM.mips > 1 ? 2 : 0)) * grp; go.push_back(g); if (ck[g].have) for (int k = g; k < g + ck[g].gn; k++) full.push_back(k); } if (got < n || (!full.empty() && freeRamMB() < full.size() * (double)chunkUnits() / 8 + 1500)) return false;
    const double t0 = nowSec(); std::vector<Held> h; if (!full.empty()) pull(full, h); else VKC(vkDeviceWaitIdle(dev)); for (size_t i = 0; i < full.size(); i++) { ck[full[i]].held = std::move(h[i]); ck[full[i]].parked = true; ck[full[i]].deep = false; gone.push_back(full[i]); }
    unbindGroups(go); flushBinds(); trips++; tripSec += nowSec() - t0; return true;
}
bool take(size_t n) { auto free_ = [&]() { return freeU.size() * grp; }; while (free_() < n && grow()) {} return free_() >= n || (evict(n - free_()) && free_() >= n); }
// Makes sure these chunks are on the card with all their layers. back: those that returned, or are new, and must be drawn again.
// False when there is no room; nothing has changed then.
bool need(const std::vector<int>& ks, std::vector<int>& back) {
    const u32 W = wanted(); size_t n = 0; struct Job { int k; u32 parts; }; std::vector<Job> js, bs; for (int g : groups(ks)) { const Chunk& f = ck[g]; bool deep = false; for (int k = g; k < g + f.gn; k++) deep |= ck[k].deep || ck[k].held.mask >> FUND; const u32 own = deep ? W : W & ~(P_UND | P_UNDX), miss = sparse ? (own & ~f.have) | (f.look ? 0 : P_LOOK) : 0; if (miss) { bs.push_back({ g, miss }); n += (size_t)unitsIn(miss) * grp; } for (int k = g; k < g + f.gn; k++) { ck[k].seen = tick; if (miss || ck[k].parked) js.push_back({ k, miss }); } } if (js.empty()) return true;
    // the frame still being worked on must not see new memory before it has been blanked
    if (sparse && !take(n)) return false; if (sparse) { VKC(vkDeviceWaitIdle(dev)); for (Job& j : bs) bindGroup(j.k, j.parts); flushBinds(); }
    const size_t batch = 64; for (size_t a = 0; a < js.size(); a += batch) {
        const size_t e = tmin(js.size(), a + batch); struct Part { int k, l; const u8* p; }; std::vector<Part> ps; for (size_t i = a; i < e; i++) { const int k = js[i].k; Chunk& c = ck[k]; if (!c.parked) continue; size_t m = 0; for (int l = 0; l < NALL; l++) if (c.held.mask >> l & 1) { if (W & partOf(l)) ps.push_back({ k, l, &c.held.z[m * UNIT] }); m++; } }
        if (!ps.empty()) { staging(ps.size() * UNIT); parFor((int)ps.size(), [&](int j) { memcpy(stage.p + j * UNIT, ps[j].p, UNIT); }); }
        now([&](VkCommandBuffer c) { bind(c, pInit); auto fill = [&](int k, int mode, u32 parts) { Push u = {}; u.i[0] = mode; u.i[1] = (int)parts; u.i[2] = ck[k].region; u.j[0] = k % CX * CH; u.j[1] = k / CX * CH; push(c, u); vkCmdDispatch(c, CH / 8, CH / 8, 1); };
            for (size_t i = a; i < e; i++) fill(js[i].k, 0, ck[js[i].k].parked ? W | js[i].parts : js[i].parts); sync(c); if (ps.empty()) return; for (size_t j = 0; j < ps.size(); j++) { int y; VkBufferImageCopy r = patch(ps[j].k, ps[j].l, j * UNIT); vkCmdCopyBufferToImage(c, stage.b, imgOf(ps[j].l, y).i, GEN, 1, &r); } sync(c); bind(c, pInit); for (size_t i = a; i < e; i++) if (ck[js[i].k].parked) fill(js[i].k, 2, 0); });
        for (size_t i = a; i < e; i++) { Chunk& c = ck[js[i].k]; if (c.parked) { c.parked = false; std::vector<u8>().swap(c.held.z); c.held.mask = 0; } back.push_back(js[i].k); }
    }
    return true;
}
// Room for the full size picture of chunks that are looked at from close by
bool needLook(const std::vector<int>& ks, std::vector<int>& back) {
    if (!sparse) return true; std::vector<int> js; for (int g : groups(ks)) { bool away = false; for (int k = g; k < g + ck[g].gn; k++) { ck[k].lseen = tick; away |= ck[k].parked; } if (!ck[g].look && !away) js.push_back(g); } if (js.empty()) return true;
    if (!take(js.size() * 2 * grp)) return false; for (int g : js) { bindGroup(g, P_LOOK); for (int k = g; k < g + ck[g].gn; k++) back.push_back(k); } flushBinds(); return true;
}
// Back to bare canvas, or a scraped palette
void wipe(int region) {
    std::vector<int> ks; for (int k = 0; k < (int)ck.size(); k++) { Chunk& c = ck[k]; if (c.region != region) continue; c.parked = c.deep = false; c.held = {}; if (haveOf(c)) ks.push_back(k); } if (ks.empty()) return;
    if (sparse) {
        // the whole region at once, one call for each layer
        VKC(vkDeviceWaitIdle(dev)); int x0 = CX, y0 = CY, x1 = 0, y1 = 0; u32 any = 0; for (int k = 0; k < (int)ck.size(); k++) if (ck[k].region == region) { x0 = tmin(x0, k % CX); y0 = tmin(y0, k / CX); x1 = tmax(x1, k % CX + 1); y1 = tmax(y1, k / CX + 1); any |= ck[k].have; }
        for (int l = 0; l < NUNIT; l++) if (any & partOf(l)) bindBox(y0 * CX + x0, x1 - x0, y1 - y0, l); for (int g : groups(ks)) release(g, ck[g].have); flushBinds(); trim(); return;
    }
    now([&](VkCommandBuffer c) { bind(c, pInit); for (int k : ks) { Push u = {}; u.i[1] = (int)wanted(); u.i[2] = region; u.j[0] = k % CX * CH; u.j[1] = k / CX * CH; push(c, u); vkCmdDispatch(c, CH / 8, CH / 8, 1); } });
}
bool painted(int k) const { return ck[k].parked || haveOf(ck[k]) != 0; }

// An image with no memory behind it yet. False if the card cannot make it.
bool trySparse(Img& m, int w, int h, int layers) {
    m = {}; m.w = w; m.h = h; m.layers = layers; m.mips = 1; const VkImageCreateFlags fl = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT; VkImageFormatProperties fp; if (vkGetPhysicalDeviceImageFormatProperties(pd, HF, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL, IU, fl, &fp) < 0 || (u32)w > fp.maxExtent.width || (u32)h > fp.maxExtent.height || (u32)layers > fp.maxArrayLayers || (VkDeviceSize)w * h * 8 * layers > fp.maxResourceSize) return false;
    VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.flags = fl; ci.imageType = VK_IMAGE_TYPE_2D; ci.format = HF; ci.extent = { (u32)w, (u32)h, 1 }; ci.mipLevels = 1; ci.arrayLayers = layers; ci.samples = VK_SAMPLE_COUNT_1_BIT; ci.usage = IU; if (vkCreateImage(dev, &ci, 0, &m.i) < 0) { m = {}; return false; }
    VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); u32 n = 0; vkGetImageSparseMemoryRequirements(dev, m.i, &n, 0); std::vector<VkSparseImageMemoryRequirements> s(n + 1); vkGetImageSparseMemoryRequirements(dev, m.i, &n, s.data()); bool ok = n == 1 && UNIT % r.alignment == 0;
    if (ok) { const VkExtent3D g = s[0].formatProperties.imageGranularity; ok = s[0].formatProperties.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && g.width && g.height && CH % g.width == 0 && CH % g.height == 0 && (VkDeviceSize)g.width * g.height * 8 == r.alignment && s[0].imageMipTailFirstLod > 0; }
    poolBits &= r.memoryTypeBits; const int t = ok ? findMem(poolBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) : -1; if (t < 0) { vkDestroyImage(dev, m.i, 0); m = {}; return false; } poolType = (u32)t;
    VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = layers > 1 ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D; vi.format = HF; vi.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, (u32)layers }; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return true;
}
void freeChunks() { freeU.clear(); for (VkDeviceMemory m : blk) if (m) vkFreeMemory(dev, m, 0); blk.clear(); ck.clear(); gone.clear(); }
void makeChunks() {
    CX = g_L.w / CH; CY = g_L.h / CH; ck.clear(); ck.resize((size_t)CX * CY); for (int k = 0; k < CX * CY; k++) { const int x = k % CX * CH, y = k / CX * CH; Chunk& c = ck[k]; c.region = x < 24 * g_B && y < 18 * g_B ? 0 : x >= g_L.px && y >= g_L.py && x < g_L.px + 8 * g_L.P && y < g_L.py + 10 * g_L.P ? 1 : -1; c.look = !sparse; }
    grp = sparse && ck.size() > 3000 ? 4 : 1; for (int k = 0; k < (int)ck.size(); k++) { ck[k].g = k % CX % grp && ck[k].region == ck[k - 1].region ? ck[k - 1].g : k; ck[ck[k].g].gn++; }
    capU = (capMB > 0 ? (size_t)capMB * 8 : (size_t)tmax(0.0, tmin((double)(vram >> 20) * .85 - 500 - looksMB(g_L), freeCardMB() - 400) * 8)) / PER * PER;
}
