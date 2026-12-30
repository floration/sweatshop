# one-time: turns raceway's renderer into diggy's (indexed ground, instanced things, smoke). Run by build.bat while src\render.h lacks "TDraw"
$f = 'src\render.h'; $t = [IO.File]::ReadAllText($f)
function Swap-Text($a, $b) { if (-not $script:t.Contains($a)) { Write-Output "BUILD FAILED: render.h patch: $a"; exit 1 }; $script:t = $script:t.Replace($a, $b) }
Swap-Text 'struct FrameDesc {' "struct Inst { float p[3], s, q[4]; };            // where a thing stands, how large, how turned`r`nstruct IDraw { u32 first, count, ifirst, icount; }; struct TDraw { u32 first, count; int base; };`r`nstruct FrameDesc { std::vector<Inst> inst; std::vector<IDraw> idraw; std::vector<TDraw> tdraw; std::vector<Vtx> smoke;"
Swap-Text 'X(vkCmdDraw) ' 'X(vkCmdDraw) X(vkCmdDrawIndexed) X(vkCmdBindIndexBuffer) '
Swap-Text 'UIB = 8 * 1024 * 1024;' 'UIB = 8 * 1024 * 1024, INB = 2 * 1024 * 1024, SMB = 6 * 1024 * 1024;'
Swap-Text 'dyn[FIF], uib[FIF], world = {}, readback = {}; u32 worldCount = 0;' 'dyn[FIF], uib[FIF], inb[FIF], smb[FIF], land = {}, landIx = {}, models = {}, readback = {};'
Swap-Text 'pWorld = 0, pUi = 0;' 'pWorld = 0, pUi = 0, pInst = 0, pSmoke = 0;'
Swap-Text 'Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use) {' 'Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool card = false) {      // card: on the card itself if it lets us write there'
Swap-Text 'VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0));' 'VkResult got = VK_ERROR_OUT_OF_DEVICE_MEMORY; if (card) for (u32 i = 0; i < mp.memoryTypeCount && got; i++) if ((r.memoryTypeBits >> i & 1) && (mp.memoryTypes[i].propertyFlags & 7) == 7) { VkMemoryAllocateInfo a2 = ai; a2.memoryTypeIndex = i; got = vkAllocateMemory(dev, &a2, 0, &b.m); } if (got) VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0));'
Swap-Text 'const u32* fs, size_t fn, bool ui) {' 'const u32* fs, size_t fn, int kind) { const bool ui = kind == 1, inst = kind == 2, smoke = kind == 3;'
Swap-Text 'VkVertexInputBindingDescription bd = { 0, (u32)(ui ? sizeof(UiV) : sizeof(Vtx)), VK_VERTEX_INPUT_RATE_VERTEX };' 'VkVertexInputBindingDescription bd[2] = { { 0, (u32)(ui ? sizeof(UiV) : sizeof(Vtx)), VK_VERTEX_INPUT_RATE_VERTEX }, { 1, sizeof(Inst), VK_VERTEX_INPUT_RATE_INSTANCE } };'
Swap-Text 'aw[4] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_SNORM,24} }' 'aw[6] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,20},{3,0,VK_FORMAT_R8G8B8A8_SNORM,24},{4,1,VK_FORMAT_R32G32B32A32_SFLOAT,0},{5,1,VK_FORMAT_R32G32B32A32_SFLOAT,16} }'
Swap-Text 'vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = ui ? 2 : 4;' 'vi.vertexBindingDescriptionCount = inst ? 2 : 1; vi.pVertexBindingDescriptions = bd; vi.vertexAttributeDescriptionCount = ui ? 2 : inst ? 6 : 4;'
Swap-Text 'ds.depthTestEnable = ds.depthWriteEnable = !ui;' 'ds.depthTestEnable = !ui; ds.depthWriteEnable = !ui && !smoke;'
Swap-Text 'ba.colorWriteMask = 15; if (ui) {' 'ba.colorWriteMask = 15; if (ui || smoke) {'
Swap-Text '"raceway"' '"diggy"'
Swap-Text 'uib[i] = makeBuf(UIB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);' 'uib[i] = makeBuf(UIB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); inb[i] = makeBuf(INB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); smb[i] = makeBuf(SMB, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);'
Swap-Text 'spv_world_frag, sizeof spv_world_frag, false);' 'spv_world_frag, sizeof spv_world_frag, 0); pInst = makePipe(spv_inst_vert, sizeof spv_inst_vert, spv_world_frag, sizeof spv_world_frag, 2); pSmoke = makePipe(spv_world_vert, sizeof spv_world_vert, spv_smoke_frag, sizeof spv_smoke_frag, 3);'
Swap-Text 'spv_ui_frag, sizeof spv_ui_frag, true);' 'spv_ui_frag, sizeof spv_ui_frag, 1);'
$i = $t.IndexOf('    void setWorld('); $j = $t.IndexOf("`n", $i); $t = $t.Remove($i, $j - $i + 1).Insert($i, @'
    void setWorld(const std::vector<Vtx>& ground, const std::vector<u32>& ix, const std::vector<Vtx>& things) {
        land = makeBuf(ground.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(land.p, ground.data(), ground.size() * sizeof(Vtx)); landIx = makeBuf(ix.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, true); memcpy(landIx.p, ix.data(), ix.size() * 4);
        models = makeBuf(things.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true); memcpy(models.p, things.data(), things.size() * sizeof(Vtx));
    }

'@)
Swap-Text 'if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }' @'
if (land.b) { vkCmdBindVertexBuffers(c, 0, 1, &land.b, &zero); vkCmdBindIndexBuffer(c, landIx.b, 0, VK_INDEX_TYPE_UINT32); for (const TDraw& t : f.tdraw) vkCmdDrawIndexed(c, t.count, 1, t.first, t.base, 0); }
        if (!f.inst.empty() && f.inst.size() * sizeof(Inst) <= INB) { memcpy(inb[fr].p, f.inst.data(), f.inst.size() * sizeof(Inst)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pInst); VkBuffer two[2] = { models.b, inb[fr].b }; VkDeviceSize zz[2] = { 0, 0 }; vkCmdBindVertexBuffers(c, 0, 2, two, zz); for (const IDraw& t : f.idraw) vkCmdDraw(c, t.count, t.icount, t.first, t.ifirst); }
        { u32 ns = (u32)tmin(f.smoke.size(), (size_t)(SMB / sizeof(Vtx)) / 3 * 3); if (ns) { memcpy(smb[fr].p, f.smoke.data(), ns * sizeof(Vtx)); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSmoke); vkCmdBindVertexBuffers(c, 0, 1, &smb[fr].b, &zero); vkCmdDraw(c, ns, 1, 0, 0); } }
'@
Swap-Text 'freeBuf(world); for (int i = 0; i < FIF; i++) {' 'freeBuf(land); freeBuf(landIx); freeBuf(models); vkDestroyPipeline(dev, pInst, 0); vkDestroyPipeline(dev, pSmoke, 0); for (int i = 0; i < FIF; i++) { freeBuf(inb[i]); freeBuf(smb[i]);'
[IO.File]::WriteAllText($f, $t)
