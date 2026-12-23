// photo.h - included inside struct Renderer: the pictures and passes of the scene view and of the capture screen.
// room: the 3D view. litI, lensI: a window of the picture, before and after the lens. dotI, glowI: a tiny copy of all of it. shotI: the preview.
Img roomI = {}, litI = {}, lensI = {}, dotI = {}, glowI = {}, shotI = {}; Buf photoB[FIF] = {}; VkPipeline pRoom, pLens, pOptics, pGlow, pDevelop;
void bindTex(int binding, const Img& m) { for (int i = 0; i < FIF; i++) { VkDescriptorImageInfo ii = { sLin, m.all ? m.all : m.v, GEN }; VkWriteDescriptorSet e = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; e.dstSet = ds[i]; e.dstBinding = binding; e.descriptorCount = 1; e.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; e.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &e, 0, 0); } }
// Gives a picture this size. Not to be called while a frame is being recorded. False when the card has no room; it is tiny then.
bool target(Img& m, int binding, int w, int h, VkFormat f, int mips = 1) {
    if (m.i && m.w == w && m.h == h && m.mips == mips) return true; VKC(vkDeviceWaitIdle(dev)); freeImg(m); const VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; bool ok = tryImg(m, w, h, 1, f, use, true, mips); if (!ok && !tryImg(m, 8, 8, 1, f, use)) fatal("Not enough graphics memory");
    now([&](VkCommandBuffer c) { layout(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, GEN); clear(c, m); }); bindTex(binding, m); return ok;
}
static const int LITMIPS = 7;
bool window(int w, int h) { return target(litI, 22, w, h, HF, LITMIPS) && target(lensI, 26, w, h, HF, LITMIPS); }
bool tiny(int w, int h) { return target(dotI, 27, w, h, HF) && target(glowI, 23, w, h, HF); }
void photoStart() {
    pRoom = raster(SPV(full_vert), SPV(room_frag), false); pLens = raster(SPV(full_vert), SPV(lens_frag), false, HF); pOptics = raster(SPV(full_vert), SPV(optics_frag), false, HF); pGlow = raster(SPV(full_vert), SPV(glow_frag), false, HF); pDevelop = raster(SPV(full_vert), SPV(develop_frag), false);
    target(roomI, 21, 8, 8, CF); target(shotI, 25, 8, 8, CF); target(litI, 22, 8, 8, HF); target(lensI, 26, 8, 8, HF); tiny(8, 8);
    for (int i = 0; i < FIF; i++) { photoB[i] = makeBuf(PHOTO_BYTES, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); memset(photoB[i].p, 0, PHOTO_BYTES); VkDescriptorBufferInfo bi = { photoB[i].b, 0, VK_WHOLE_SIZE }; VkWriteDescriptorSet e = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; e.dstSet = ds[i]; e.dstBinding = 24; e.descriptorCount = 1; e.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; e.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &e, 0, 0); }
}
// which chunks have their full size picture in memory, for the shaders
void tellHere() { u32* tb = (u32*)tableB[fr].p; for (size_t i = 0; i < ck.size(); i++) tb[i] = ck[i].look; }
// Fills one picture with one full-screen pass
void pass(VkCommandBuffer c, VkPipeline p, const Img& to, const Push& u) {
    VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = to.v; ca.imageLayout = GEN; ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent = { (u32)to.w, (u32)to.h }; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
    vkCmdBeginRendering(c, &ri); VkViewport vp = { 0, 0, (float)to.w, (float)to.h, 0, 1 }; VkRect2D sr = { { 0, 0 }, ri.renderArea.extent }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); bind(c, p, true); push(c, u); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); sync(c);
}
void copies(VkCommandBuffer c, const Img& m) { for (int l = 1; l < m.mips; l++) { VkImageBlit b = {}; b.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l - 1, 0, 1 }; b.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, (u32)l, 0, 1 }; b.srcOffsets[1] = { tmax(1, m.w >> (l - 1)), tmax(1, m.h >> (l - 1)), 1 }; b.dstOffsets[1] = { tmax(1, m.w >> l), tmax(1, m.h >> l), 1 }; vkCmdBlitImage(c, m.i, GEN, m.i, GEN, 1, &b, VK_FILTER_LINEAR); sync(c); } }
// One window of a picture of pw x ph pixels, from pixel x0, y0 on, into "to". margin: how much more all around the steps need to see.
void develop(VkCommandBuffer c, const Img& to, float x0, float y0, float pw, float ph, int margin) {
    Push u = {}; u.a[0] = x0 - margin; u.a[1] = y0 - margin; u.a[2] = pw; u.a[3] = ph; u.b[0] = (float)margin; pass(c, pLens, litI, u); copies(c, litI); pass(c, pOptics, lensI, u); copies(c, lensI); pass(c, pDevelop, to, u);
}
void glowOf(VkCommandBuffer c) { Push u = {}; u.a[2] = (float)dotI.w; u.a[3] = (float)dotI.h; pass(c, pLens, dotI, u); pass(c, pGlow, glowI, u); }
