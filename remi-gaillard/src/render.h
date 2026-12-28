// render.h - raw Vulkan 1.3, vulkan-1.dll opened at runtime (nothing linked, no SDK needed).
// One pass per frame with 4x multisampling: grass blades, balls, world, sky. Every shader ends in the picture's own colors. The wide picture is then
// bent into the Panini projection (struct Lens), or drawn straight onto the screen if that is off, and the HUD goes on top of it, pixel for pixel.
// The shadow map and the ball's materials are drawn once.
#pragma once
#define VK_NO_PROTOTYPES
#define VK_USE_PLATFORM_WIN32_KHR
#include <windows.h>
#undef near
#undef far
#undef NEAR
#undef FAR
#define NEAR
#define FAR
#include "vulkan/vk_platform.h"
#include "vulkan/vulkan_core.h"
#include "vulkan/vulkan_win32.h"
#include "base.h"
#include "shaders_spv.h"
#include "grass_tex.inc"

// material byte: low 7 bits pick a pattern in world.frag, bit 7 = unlit (glows, ignores the sun)
enum Mat { M_FLAT, M_PITCH, M_CHECK, M_SPECK, M_PLANKS, M_NET, M_BALL, M_BRICK, M_FENCE, M_LEAF, M_PARK, M_LAWN, M_WET, M_METAL, M_ICE, M_SHADE, M_COURT, M_CHAIN, M_BLOCKS, M_PLASTER, M_ZINC, M_GLASS, M_PAINT, M_MURAL, M_CLAY, M_TILES, M_GAUZE, M_CLOTH, M_WALL, M_CAR, M_POUR, M_SLAB, M_CAST, M_BARK, M_ROAD, M_PANE, M_UNLIT = 128 };      // from M_COURT on for the favela, the big pitch and the underpass

struct Vtx { float x, y, z, u, v, w; u8 r, g, b, m; i8 nx, ny, nz, pad; };
// something that moves and throws a shadow, see light.glsl. sphere: a = middle, radius. capsule: a = one end, radius, c = the other end. b.w: 0 or 2, which of the two. d.x: 1 for something hollow, which leaves some light inside
struct Caster { float a[4], b[4], c[4], d[4]; };
struct BallDraw { float pos[4], q[4], sq[4], col[4]; };      // see ball.vert
struct TurfPatch { float x0, z0, x1, z1, y, slope; int kind; };      // where blades grow. kind: 0 the big pitch, 1 the park pitch, 2 lawn
struct UiV { float x, y; float r, g, b, a; };

// How the view is laid out on the screen. A plain perspective picture stretches everything towards its edges, the more the wider it is. The Panini
// projection looks at a cylinder around you instead: upright lines stay upright, the middle stays as it is, and the edges are squeezed together.
// bend: 0 is plain perspective, 1 the full Panini. rise does the same up and down, so that more of the ground at your feet is in the picture.
// Hor+: the angle is meant for a 16:9 screen, a wider one shows more at the sides and the same up and down
struct Lens {
    bool on = false; float bend = 0, rise = 0, X = 1, Y = 1, tx = 1, ty = 1;      // X, Y: half the screen. tx, ty: half of the plain wide picture that is needed for it
    static float fold(float a, float k) { return (1 + k) * sinf(a) / (k + cosf(a)); }      // from an angle to a place
    static float unfold(float s, float k) { return atan2f(s, 1 + k) + asinf(clampf(s * k / sqrtf((1 + k) * (1 + k) + s * s), -1, 1)); }
    static Lens make(float deg, float bend, float rise, float aspect) {
        Lens l; l.on = true; l.bend = bend; l.rise = rise; l.Y = fold(deg * PI / 360, bend) * 9 / 16; l.X = l.Y * aspect; float a = unfold(l.X, bend); if (a > 1.25f) { a = 1.25f; l.X = fold(a, bend); l.Y = l.X / aspect; }
        l.tx = tanf(a) * 1.002f; l.ty = 0; for (int i = 0; i <= 32; i++) { float u, v; l.at(i / 32.0f, 1, u, v); l.ty = tmax(l.ty, v * 1.002f); } return l;
    }
    bool plain() const { return bend < 0.005f && rise < 0.005f; }
    void at(float x, float y, float& u, float& v) const { const float a = unfold(x * X, bend), c = cosf(a); u = tanf(a); v = tanf(unfold(y * Y * (bend + c) / (1 + bend), rise)) / c; }      // a place on the screen, -1 to 1, to the tangents of the way it looks
    void place(float r, float u, float f, float& x, float& y) const { const float a = atan2f(r, f); x = fold(a, bend) / X; y = (1 + bend) / (bend + cosf(a)) * fold(atan2f(u, sqrtf(r * r + f * f)), rise) / Y; }      // and back: something r to the right, u up, f in front
    float down() const { return unfold(Y, rise); }      // how far down and up the middle of the picture reaches
};
struct FrameDesc {
    Lens lens; float sharp = 1;      // without a lens ty alone counts. sharp: pixels of the wide picture for one in the middle of the screen
    float time; vec3 cam, r, u, f; float tx, ty;
    float fogStart, fogEnd; vec3 skyTop, skyHor; vec3 sun; float amb; vec3 sunCol;
    float boot[2][16];      // left, right: the axes of each, w = where it is, see boot.vert
    int level; bool wet = false; float plain = 0;     // plain: 1 = turf without its stripes, for the self-test
    float grass; float press[8][4]; float knock[4][4] = {}; float bone[192][4] = {}; int nGuy = 0, nBins = 0; vec3 guyAt = { 0, 0, 0 }; bool props = false;      // props: cans of his kind stand elsewhere too, so draw him even if he is out of view. The man with the book (guy.h): his bones, how many of the shapes in cast are his (the last ones), and where he is
    std::vector<TurfPatch> turf; std::vector<BallDraw> balls; std::vector<Caster> cast; std::vector<Vtx> dyn, glow; std::vector<UiV> ui;      // glow: neon, see glow.vert
};

#define VK_GLOBAL(X) X(vkCreateInstance) X(vkEnumerateInstanceVersion)
#define VK_INST(X) X(vkDestroyInstance) X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceProperties) X(vkGetPhysicalDeviceFeatures) X(vkGetPhysicalDeviceFeatures2) X(vkGetPhysicalDeviceQueueFamilyProperties) X(vkGetPhysicalDeviceMemoryProperties) \
 X(vkCreateDevice) X(vkGetDeviceProcAddr) X(vkCreateWin32SurfaceKHR) X(vkDestroySurfaceKHR) X(vkGetPhysicalDeviceSurfaceSupportKHR) X(vkGetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(vkGetPhysicalDeviceSurfaceFormatsKHR) X(vkGetPhysicalDeviceSurfacePresentModesKHR)
#define VK_DEV(X) X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkCreateSwapchainKHR) X(vkDestroySwapchainKHR) X(vkGetSwapchainImagesKHR) X(vkAcquireNextImageKHR) X(vkQueuePresentKHR) X(vkQueueSubmit2) \
 X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) X(vkResetCommandPool) X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkCreateFence) X(vkDestroyFence) X(vkWaitForFences) X(vkResetFences) X(vkCreateSemaphore) X(vkDestroySemaphore) \
 X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkBindBufferMemory) X(vkAllocateMemory) X(vkFreeMemory) X(vkMapMemory) X(vkCreateImage) X(vkDestroyImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) \
 X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) X(vkCreateGraphicsPipelines) X(vkCreateComputePipelines) X(vkCmdDispatch) X(vkDestroyPipeline) \
 X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindDescriptorSets) X(vkCmdBindVertexBuffers) \
 X(vkCmdDraw) X(vkCmdPushConstants) X(vkCmdSetViewport) X(vkCmdSetScissor) X(vkCmdBeginRendering) X(vkCmdEndRendering) X(vkCmdPipelineBarrier2) X(vkCmdBlitImage) X(vkCmdClearAttachments) X(vkCmdCopyImageToBuffer) X(vkCmdCopyBuffer) \
 X(vkCreateSampler) X(vkDestroySampler) X(vkCmdCopyBufferToImage) X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp2) X(vkGetQueryPoolResults)
#define X(n) static PFN_##n n;
VK_GLOBAL(X) VK_INST(X) VK_DEV(X)
#undef X
static PFN_vkGetInstanceProcAddr vkGetInstanceProcAddr_;
#define VKC(e) do { VkResult r_ = (e); if (r_ < 0) fatal("Vulkan call failed (%d)\n%s\n%s:%d", (int)r_, #e, __FILE__, __LINE__); } while (0)

struct Renderer {
    static const int FIF = 2;
    struct Buf { VkBuffer b; VkDeviceMemory m; u8* p; VkDeviceSize size; };
    struct Img { VkImage i; VkDeviceMemory m; VkImageView v; };
    struct ViewUbo { float vp[16], svp[16], cam[4], camR[4], camU[4], camF[4], fog[4], skyTop[4], skyHor[4], sun[4], sunCol[4], sh[4], grass[4], press[8][4], knock[4][4], bone[192][4], volA[4], volB[4]; };

    HMODULE dll; VkInstance inst; VkPhysicalDevice pd; VkDevice dev; VkQueue q; u32 qf; VkSurfaceKHR surf; VkPhysicalDeviceProperties props; VkPhysicalDeviceMemoryProperties mp;
    VkSwapchainKHR sc; VkFormat scFmt; VkExtent2D scExt; std::vector<VkImage> scImg; std::vector<VkSemaphore> semDone, semOld; bool vsync, dirty, curVsync; HWND hwnd;
    VkCommandPool pool[FIF]; VkCommandBuffer cb[FIF]; VkFence fence[FIF]; VkSemaphore semAcq[FIF]; int fr;
    static const int MAXCAST = 255;
    Buf ubo[FIF], cast[FIF], dyn[FIF], world, boot, man[2], readback; u32 worldCount, bootCount, manCount[2]; bool manDrawn = false;
    Img color, colorMs, depth, wide; int roomW = 0, roomH = 0, wideW = 0, wideH = 0, W, H, scale, uiW, uiH, targetLines;      // scale: how many pixels one of the HUD's is
    Img shadow, blade, bladeN, print, ballC, ballN, ballH; VkSampler sShadow, sLin; float svp[16], shTexel; VkQueryPool qp; bool timed[FIF]; double gpuMs = 0; int gpuN = 0, blades = 0, tilesDrawn = 0;
    Buf uboM[FIF]; Img vol, grain, halfDepth, aoRaw, aoImg, mirror, mirrorDepth; VkImageView mirror0 = 0; int mirrorMips = 0; VkSampler sFine; float volA[4], volB[4]; bool corners = true, haveVol = false; double openMs = 0;      // the open sky all over the level, the skin of concrete and asphalt, the shade in corners, and the picture in a wet floor
    static const int VOLX = 176, VOLY = 48, SKY = 2048, SKYDIRS = 72, GRAIN = 1024; static const VkFormat MF = VK_FORMAT_R16G16B16A16_SFLOAT, AF = VK_FORMAT_R16G16_SFLOAT;
    VkDescriptorSetLayout dsl; VkDescriptorPool dpool; VkDescriptorSet ds[FIF * 2]; VkPipelineLayout plScene, plUi;      // ds: the second half is for drawing the mirror
    VkPipeline pMirror, pMirrorSky, pMirrorBall, pDepth, pAo, pSmooth, pGlow, pLens, pWorld, pSky, pUi, pShadow, pOpen, pGrass, pBall, pBallFar, pBoot, pGuy; char shotPath[512];
    static const VkFormat CF = VK_FORMAT_R8G8B8A8_UNORM, DF = VK_FORMAT_D32_SFLOAT; static const VkSampleCountFlagBits MS = VK_SAMPLE_COUNT_4_BIT; static const int SHADOW = 4096, BAKE = 1024, BALL_N = 48, FAR_N = 14;      // squares along the edge of a ball's six sides, near and far
    static const VkDeviceSize DYN_BYTES = 12 * 1024 * 1024;

    u32 memType(u32 bits, VkMemoryPropertyFlags f) {
        for (u32 i = 0; i < mp.memoryTypeCount; i++) if ((bits >> i & 1) && (mp.memoryTypes[i].propertyFlags & f) == f) return i;
        fatal("No suitable GPU memory type"); return 0;
    }
    Buf makeBuf(VkDeviceSize size, VkBufferUsageFlags use, bool host) {
        Buf b = {}; b.size = size; VkBufferCreateInfo ci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO }; ci.size = size; ci.usage = use; VKC(vkCreateBuffer(dev, &ci, 0, &b.b));
        VkMemoryRequirements r; vkGetBufferMemoryRequirements(dev, b.b, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size;
        ai.memoryTypeIndex = memType(r.memoryTypeBits, host ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &b.m)); VKC(vkBindBufferMemory(dev, b.b, b.m, 0)); if (host) VKC(vkMapMemory(dev, b.m, 0, VK_WHOLE_SIZE, 0, (void**)&b.p)); return b;
    }
    void freeBuf(Buf& b) { if (b.b) { vkDestroyBuffer(dev, b.b, 0); vkFreeMemory(dev, b.m, 0); } memset(&b, 0, sizeof b); }
    Img makeImg(int w, int h, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags asp, VkSampleCountFlagBits smp = VK_SAMPLE_COUNT_1_BIT, int mips = 1, int layers = 1, VkImageViewType vt = VK_IMAGE_VIEW_TYPE_2D, int deep = 1) {
        Img m = {}; VkImageCreateInfo ci = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO }; ci.imageType = deep > 1 ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D; ci.format = f; ci.extent.width = w; ci.extent.height = h; ci.extent.depth = deep; ci.mipLevels = mips; ci.arrayLayers = layers; ci.samples = smp; ci.usage = use; if (vt == VK_IMAGE_VIEW_TYPE_CUBE) ci.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        VKC(vkCreateImage(dev, &ci, 0, &m.i)); VkMemoryRequirements r; vkGetImageMemoryRequirements(dev, m.i, &r); VkMemoryAllocateInfo ai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO }; ai.allocationSize = r.size; ai.memoryTypeIndex = memType(r.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VKC(vkAllocateMemory(dev, &ai, 0, &m.m)); VKC(vkBindImageMemory(dev, m.i, m.m, 0));
        VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = m.i; vi.viewType = vt; vi.format = f; vi.subresourceRange.aspectMask = asp; vi.subresourceRange.levelCount = mips; vi.subresourceRange.layerCount = layers; VKC(vkCreateImageView(dev, &vi, 0, &m.v)); return m;
    }
    void freeImg(Img& m) { if (m.i) { vkDestroyImageView(dev, m.v, 0); vkDestroyImage(dev, m.i, 0); vkFreeMemory(dev, m.m, 0); } memset(&m, 0, sizeof m); }

    // layout: 0 none, 1 Vtx, 3 UiV
    struct Pipe { bool test = true, write = true, blend = false, glow = false, cover = false, strip = false, bias = false; int layout = 0, nCol = 1; VkFormat col[3] = { CF, CF, CF }; VkFormat dep = DF; VkSampleCountFlagBits ms = MS; int n = 0; };
    VkPipeline makePipe(const u32* vs, size_t vn, const u32* fs, size_t fn, VkPipelineLayout pl, const Pipe& o) {
        const int layout = o.layout;
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; VkShaderModule m[2]; mi.codeSize = vn; mi.pCode = vs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[0])); mi.codeSize = fn; mi.pCode = fs; VKC(vkCreateShaderModule(dev, &mi, 0, &m[1]));
        VkPipelineShaderStageCreateInfo st[2] = {}; for (int i = 0; i < 2; i++) { st[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT; st[i].module = m[i]; st[i].pName = "main"; } VkSpecializationMapEntry se = { 0, 0, 4 }; VkSpecializationInfo sp = { 1, &se, 4, &o.n }; if (o.n) st[0].pSpecializationInfo = &sp;
        VkVertexInputBindingDescription bd = { 0, 0, VK_VERTEX_INPUT_RATE_VERTEX }; VkVertexInputAttributeDescription at[4] = {}; int na = 0;
        if (layout == 1) { bd.stride = sizeof(Vtx); VkVertexInputAttributeDescription a[4] = { {0,0,VK_FORMAT_R32G32B32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32_SFLOAT,12},{2,0,VK_FORMAT_R8G8B8A8_UNORM,24},{3,0,VK_FORMAT_R8G8B8A8_SNORM,28} }; memcpy(at, a, sizeof a); na = 4; }
        if (layout == 3) { bd.stride = sizeof(UiV); VkVertexInputAttributeDescription a[2] = { {0,0,VK_FORMAT_R32G32_SFLOAT,0},{1,0,VK_FORMAT_R32G32B32A32_SFLOAT,8} }; memcpy(at, a, sizeof a); na = 2; }
        VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO }; if (na) { vi.vertexBindingDescriptionCount = 1; vi.pVertexBindingDescriptions = &bd; vi.vertexAttributeDescriptionCount = na; vi.pVertexAttributeDescriptions = at; }
        VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO }; ia.topology = o.strip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO }; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO }; rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1; if (o.bias) { rs.depthBiasEnable = VK_TRUE; rs.depthBiasSlopeFactor = 1.6f; }
        VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO }; ms.rasterizationSamples = o.ms; ms.alphaToCoverageEnable = o.cover;
        VkPipelineDepthStencilStateCreateInfo dss = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO }; dss.depthTestEnable = o.test; dss.depthWriteEnable = o.write; dss.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba = {}; ba.colorWriteMask = 15; if (o.blend) { ba.blendEnable = VK_TRUE; ba.srcColorBlendFactor = o.glow ? VK_BLEND_FACTOR_ONE : VK_BLEND_FACTOR_SRC_ALPHA; ba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; }
        VkPipelineColorBlendStateCreateInfo bs = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO }; VkPipelineColorBlendAttachmentState bas[3] = { ba, ba, ba }; bs.attachmentCount = o.nCol; bs.pAttachments = bas;
        VkDynamicState dy[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO }; dn.dynamicStateCount = 2; dn.pDynamicStates = dy;
        VkPipelineRenderingCreateInfo ri = { VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO }; ri.colorAttachmentCount = o.nCol; ri.pColorAttachmentFormats = o.col; ri.depthAttachmentFormat = o.dep;
        VkGraphicsPipelineCreateInfo ci = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO }; ci.pNext = &ri; ci.stageCount = 2; ci.pStages = st; ci.pVertexInputState = &vi; ci.pInputAssemblyState = &ia; ci.pViewportState = &vp; ci.pRasterizationState = &rs; ci.pMultisampleState = &ms; ci.pDepthStencilState = &dss; ci.pColorBlendState = &bs; ci.pDynamicState = &dn; ci.layout = pl;
        VkPipeline p; VKC(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &p)); vkDestroyShaderModule(dev, m[0], 0); vkDestroyShaderModule(dev, m[1], 0); return p;
    }

    void init(HWND w, HINSTANCE hi, bool vs, int lines, const std::vector<u8>& printed) {      // lines: how many of its own pixels the HUD is high. printed: the ball's lettering, 512 x 1024
        hwnd = w; vsync = vs; targetLines = lines; shotPath[0] = 0; fr = 0; sc = 0; dirty = false; memset(&color, 0, sizeof(Img)); depth = colorMs = wide = halfDepth = aoRaw = aoImg = mirror = mirrorDepth = color; memset(volA, 0, sizeof volA); memset(volB, 0, sizeof volB); memset(timed, 0, sizeof timed); memset(svp, 0, sizeof svp); shTexel = 1; memset(&readback, 0, sizeof readback); memset(&world, 0, sizeof world); boot = man[0] = man[1] = world; worldCount = bootCount = manCount[0] = manCount[1] = 0;
        dll = LoadLibraryA("vulkan-1.dll"); if (!dll) fatal("vulkan-1.dll not found.\nInstall a current graphics driver.");
        vkGetInstanceProcAddr_ = (PFN_vkGetInstanceProcAddr)(void*)GetProcAddress(dll, "vkGetInstanceProcAddr");
        if (!vkGetInstanceProcAddr_) fatal("vulkan-1.dll is broken: no vkGetInstanceProcAddr");
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(0, #n);
        VK_GLOBAL(X)
#undef X
        u32 ver = VK_API_VERSION_1_0; if (vkEnumerateInstanceVersion) vkEnumerateInstanceVersion(&ver); if (ver < VK_API_VERSION_1_3) fatal("Vulkan 1.3 is needed, the installed runtime is %u.%u.\nUpdate the graphics driver.", VK_API_VERSION_MAJOR(ver), VK_API_VERSION_MINOR(ver));
        VkApplicationInfo ai = { VK_STRUCTURE_TYPE_APPLICATION_INFO }; ai.pApplicationName = "remi-gaillard"; ai.apiVersion = VK_API_VERSION_1_3;
        const char* ext[2] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME };
        VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO }; ici.pApplicationInfo = &ai; ici.enabledExtensionCount = 2; ici.ppEnabledExtensionNames = ext;
        VKC(vkCreateInstance(&ici, 0, &inst));
#define X(n) n = (PFN_##n)vkGetInstanceProcAddr_(inst, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_INST(X)
#undef X
        VkWin32SurfaceCreateInfoKHR si = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR }; si.hinstance = hi; si.hwnd = w; VKC(vkCreateWin32SurfaceKHR(inst, &si, 0, &surf));
        u32 n = 0; vkEnumeratePhysicalDevices(inst, &n, 0); std::vector<VkPhysicalDevice> pds(n + 1); vkEnumeratePhysicalDevices(inst, &n, pds.data()); int best = -1; pd = 0;
        for (u32 i = 0; i < n; i++) {
            VkPhysicalDeviceProperties p; vkGetPhysicalDeviceProperties(pds[i], &p); if (p.apiVersion < VK_API_VERSION_1_3) continue;
            VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; VkPhysicalDeviceFeatures2 f2 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 }; f2.pNext = &f13; vkGetPhysicalDeviceFeatures2(pds[i], &f2); if (!f13.dynamicRendering || !f13.synchronization2) continue;
            u32 k = 0; vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, 0); std::vector<VkQueueFamilyProperties> fp(k + 1); vkGetPhysicalDeviceQueueFamilyProperties(pds[i], &k, fp.data());
            for (u32 j = 0; j < k; j++) { VkBool32 ok = 0; vkGetPhysicalDeviceSurfaceSupportKHR(pds[i], j, surf, &ok); if (!ok || !(fp[j].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
                int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1; if (score > best) { best = score; pd = pds[i]; qf = j; props = p; } break; }
        }
        if (!pd) fatal("No graphics card with Vulkan 1.3 found.\nUpdate the graphics driver.");
        LOG("gpu: %s", props.deviceName); vkGetPhysicalDeviceMemoryProperties(pd, &mp);
        float pr = 1; VkDeviceQueueCreateInfo qi = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO }; qi.queueFamilyIndex = qf; qi.queueCount = 1; qi.pQueuePriorities = &pr;
        VkPhysicalDeviceVulkan13Features f13 = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES }; f13.dynamicRendering = f13.synchronization2 = VK_TRUE; const char* dx = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo di = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO }; di.pNext = &f13; di.queueCreateInfoCount = 1; di.pQueueCreateInfos = &qi; di.enabledExtensionCount = 1; di.ppEnabledExtensionNames = &dx; VkPhysicalDeviceFeatures have, want; vkGetPhysicalDeviceFeatures(pd, &have); memset(&want, 0, sizeof want); want.samplerAnisotropy = have.samplerAnisotropy; di.pEnabledFeatures = &want; VKC(vkCreateDevice(pd, &di, 0, &dev));
#define X(n) n = (PFN_##n)vkGetDeviceProcAddr(dev, #n); if (!n) fatal("Missing Vulkan function " #n);
        VK_DEV(X)
#undef X
        vkGetDeviceQueue(dev, qf, 0, &q);
        for (int i = 0; i < FIF; i++) {
            VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO }; pi.queueFamilyIndex = qf; VKC(vkCreateCommandPool(dev, &pi, 0, &pool[i]));
            VkCommandBufferAllocateInfo ca = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO }; ca.commandPool = pool[i]; ca.commandBufferCount = 1; VKC(vkAllocateCommandBuffers(dev, &ca, &cb[i]));
            VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO }; fi.flags = VK_FENCE_CREATE_SIGNALED_BIT; VKC(vkCreateFence(dev, &fi, 0, &fence[i])); VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semAcq[i]));
        }
        // 0 the view, 1 what moves, 2 shadow map, 3 4 the blades' color and normal, 5 the ball's lettering, 6 7 8 the ball's color, normal, height, 9 the wide picture,
        // 10 open sky, 11 shade in corners, 12 the mirror, 13 grain, 14 15 what 11 is made from
        static const int NB = 16; VkDescriptorSetLayoutBinding b[NB] = {}; for (int i = 0; i < NB; i++) { b[i].binding = i; b[i].descriptorType = i == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : i == 1 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; }
        VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = NB; dl.pBindings = b; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &dsl));
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, FIF * 2 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, FIF * 2 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, FIF * 2 * (NB - 2) } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = FIF * 2; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VKC(vkCreateDescriptorPool(dev, &dp, 0, &dpool));
        VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = dpool; da.descriptorSetCount = 1; da.pSetLayouts = &dsl; for (int i = 0; i < FIF * 2; i++) { VKC(vkAllocateDescriptorSets(dev, &da, &ds[i])); }
        VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; VkPushConstantRange pr1 = { VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 64 }; li.setLayoutCount = 1; li.pSetLayouts = &dsl; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr1; VKC(vkCreatePipelineLayout(dev, &li, 0, &plScene));
        VkPushConstantRange pr2 = { VK_SHADER_STAGE_VERTEX_BIT, 0, 16 }; li.setLayoutCount = 0; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr2; VKC(vkCreatePipelineLayout(dev, &li, 0, &plUi));
#define SPV(n) spv_##n, sizeof spv_##n
        { Pipe o; o.layout = 1; o.cover = true; pWorld = makePipe(SPV(world_vert), SPV(world_frag), plScene, o); } { Pipe o; o.write = false; pSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, o); } { Pipe o; o.test = o.write = false; o.dep = VK_FORMAT_UNDEFINED; o.ms = VK_SAMPLE_COUNT_1_BIT; pLens = makePipe(SPV(lens_vert), SPV(lens_frag), plScene, o); o.blend = true; o.layout = 3; pUi = makePipe(SPV(ui_vert), SPV(ui_frag), plUi, o); }
        { Pipe o; o.layout = 1; o.write = false; o.blend = o.glow = true; pGlow = makePipe(SPV(glow_vert), SPV(glow_frag), plScene, o); }
        { Pipe o; o.layout = 1; pBoot = makePipe(SPV(boot_vert), SPV(boot_frag), plScene, o); pGuy = makePipe(SPV(guy_vert), SPV(guy_frag), plScene, o); }
        { Pipe o; o.layout = 1; o.nCol = 0; o.ms = VK_SAMPLE_COUNT_1_BIT; o.bias = true; pShadow = makePipe(SPV(world_vert), SPV(shadow_frag), plScene, o); o.bias = false; pOpen = makePipe(SPV(world_vert), SPV(shadow_frag), plScene, o); } { Pipe o; o.cover = o.strip = true; pGrass = makePipe(SPV(grass_vert), SPV(grass_frag), plScene, o); } { Pipe o; o.n = BALL_N; pBall = makePipe(SPV(ball_vert), SPV(ball_frag), plScene, o); o.n = FAR_N; pBallFar = makePipe(SPV(ball_vert), SPV(ball_frag), plScene, o); }
        { Pipe o; o.layout = 1; o.ms = VK_SAMPLE_COUNT_1_BIT; o.col[0] = MF; pMirror = makePipe(SPV(world_vert), SPV(world_frag), plScene, o); o.layout = 0; o.n = FAR_N; pMirrorBall = makePipe(SPV(ball_vert), SPV(ball_frag), plScene, o); o.n = 0; o.write = false; pMirrorSky = makePipe(SPV(sky_vert), SPV(sky_frag), plScene, o); }
        { Pipe o; o.layout = 1; o.nCol = 0; o.ms = VK_SAMPLE_COUNT_1_BIT; pDepth = makePipe(SPV(world_vert), SPV(shadow_frag), plScene, o); } { Pipe o; o.test = o.write = false; o.dep = VK_FORMAT_UNDEFINED; o.ms = VK_SAMPLE_COUNT_1_BIT; o.col[0] = AF; pAo = makePipe(SPV(bake_vert), SPV(ao_frag), plScene, o); pSmooth = makePipe(SPV(bake_vert), SPV(smooth_frag), plScene, o); }
        { VkSamplerCreateInfo s = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO }; s.magFilter = s.minFilter = VK_FILTER_LINEAR; s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR; s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE; s.maxLod = 16; VKC(vkCreateSampler(dev, &s, 0, &sLin)); { VkSamplerCreateInfo r = s; r.addressModeU = r.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT; r.anisotropyEnable = want.samplerAnisotropy; r.maxAnisotropy = tmin(8.0f, props.limits.maxSamplerAnisotropy); VKC(vkCreateSampler(dev, &r, 0, &sFine)); } s.compareEnable = VK_TRUE; s.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL; s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST; VKC(vkCreateSampler(dev, &s, 0, &sShadow)); }
        { VkQueryPoolCreateInfo qc = { VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO }; qc.queryType = VK_QUERY_TYPE_TIMESTAMP; qc.queryCount = FIF * 2; VKC(vkCreateQueryPool(dev, &qc, 0, &qp)); }
        for (int i = 0; i < FIF; i++) { ubo[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); cast[i] = makeBuf(48 + MAXCAST * sizeof(Caster), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); memset(cast[i].p, 0, 48); dyn[i] = makeBuf(DYN_BYTES, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, true);
            VkDescriptorBufferInfo bi = { ubo[i].b, 0, sizeof(ViewUbo) }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            wd.dstSet = ds[i]; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0);
            VkDescriptorBufferInfo si2 = { cast[i].b, 0, VK_WHOLE_SIZE }; wd.dstBinding = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; wd.pBufferInfo = &si2; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); wd.dstSet = ds[FIF + i]; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); uboM[i] = makeBuf(sizeof(ViewUbo), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true); bi.buffer = uboM[i].b; wd.dstBinding = 0; wd.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; wd.pBufferInfo = &bi; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); }
        // pictures: the blades from touch-grass, the lettering, the shadow map, then the ball
        { std::vector<std::vector<u8>> a, n; grassMips(a, n); blade = makeTex(GRASS_W, GRASS_H, GRASS_LAYERS, VK_FORMAT_R8G8B8A8_SRGB, 4, a, VK_IMAGE_VIEW_TYPE_2D_ARRAY); bladeN = makeTex(GRASS_W, GRASS_H, GRASS_LAYERS, VK_FORMAT_R8G8B8A8_UNORM, 4, n, VK_IMAGE_VIEW_TYPE_2D_ARRAY); print = makeTex(512, 1024, 1, VK_FORMAT_R8_UNORM, 1, { printed }, VK_IMAGE_VIEW_TYPE_2D); }
        shadow = makeImg(SHADOW, SHADOW, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); bind(3, blade, sLin); bind(4, bladeN, sLin); bind(5, print, sLin); bind(2, shadow, sShadow); bakeBall(); bind(6, ballC, sLin); bind(7, ballN, sLin); bind(8, ballH, sLin); bakeGrain(); bind(13, grain, sFine); vol = makeImg(VOLX, VOLY, MF, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, 1, 1, VK_IMAGE_VIEW_TYPE_3D, VOLX); { VkCommandBuffer c = begin1(); bar(c, vol.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT); end1(); } bind(10, vol, sLin); bind(11, print, sLin, 1); bind(12, print, sLin, 1);
        makeSwap();
    }
    // which: 0 for the picture, 1 for the mirror, 2 both
    void bind(int slot, const Img& m, VkSampler s, int which = 2) { for (int i = 0; i < FIF * 2; i++) { if (which < 2 && (i >= FIF) != (which == 1)) continue; VkDescriptorImageInfo ii = { s, m.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL }; VkWriteDescriptorSet wd = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; wd.dstSet = ds[i]; wd.dstBinding = slot; wd.descriptorCount = 1; wd.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wd.pImageInfo = &ii; vkUpdateDescriptorSets(dev, 1, &wd, 0, 0); } }
    // work done now and waited for
    VkCommandBuffer begin1() { VKC(vkDeviceWaitIdle(dev)); VKC(vkResetCommandPool(dev, pool[0], 0)); VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(cb[0], &bi)); return cb[0]; }
    void end1() { VKC(vkEndCommandBuffer(cb[0])); VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = cb[0]; VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; VKC(vkQueueSubmit2(q, 1, &si, VK_NULL_HANDLE)); VKC(vkDeviceWaitIdle(dev)); }
    void setBoot(const std::vector<Vtx>& v) { VKC(vkDeviceWaitIdle(dev)); freeBuf(boot); bootCount = (u32)v.size(); if (bootCount) upload(boot, v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); }
    void setMan(int far_, const std::vector<Vtx>& v) { VKC(vkDeviceWaitIdle(dev)); freeBuf(man[far_]); manCount[far_] = (u32)v.size(); if (!v.empty()) upload(man[far_], v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT); }
    // the level: its triangles, and the sun's shadows of everything in it that stands still. The map covers `half` meters each way from `mid`.
    // seen: so many of the vertices are drawn, the rest only throws shadows
    void setWorld(const std::vector<Vtx>& v, u32 seen, vec3 sun, vec3 mid, float half) {
        VKC(vkDeviceWaitIdle(dev)); freeBuf(world); worldCount = seen; if (worldCount) upload(world, v.data(), v.size() * sizeof(Vtx), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        const vec3 L = norm(sun), a = norm(cross(L, V(0, 1, 0))), b = cross(L, a); const float R = 120, *pa = &a.x, *pb = &b.x, *pl = &L.x; for (int c = 0; c < 3; c++) { svp[c * 4] = pa[c] / half; svp[c * 4 + 1] = pb[c] / half; svp[c * 4 + 2] = -pl[c] / (2 * R); svp[c * 4 + 3] = 0; } svp[12] = -dot(mid, a) / half; svp[13] = -dot(mid, b) / half; svp[14] = 0.5f + dot(mid, L) / (2 * R); svp[15] = 1; shTexel = 2 * half / SHADOW;
        ViewUbo* u = (ViewUbo*)ubo[0].p; memcpy(u->svp, svp, sizeof svp); VkCommandBuffer c = begin1(); const VkImageLayout DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        bar(c, shadow.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, VK_PIPELINE_STAGE_2_NONE, 0, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo da = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; da.imageView = shadow.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil.depth = 1; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = ri.renderArea.extent.height = SHADOW; ri.layerCount = 1; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri); area(c, SHADOW, SHADOW);
        const float k[4] = { 1, 0, 0, 0 }; VkDeviceSize zero = 0; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pShadow); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[0], 0, 0); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, k); if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, (u32)v.size(), 1, 0, 0); } vkCmdEndRendering(c);
        bar(c, shadow.i, DA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); end1(); openSky(v, mid, half);
    }
    // from everywhere in the level: how much of the sky is up there. The level is drawn from SKYDIRS directions all over the sky, open.comp adds them up
    // which cells of that box lie inside of something, one bit each: straight up from the cell, more tops of things are passed than undersides
    static std::vector<u32> insides(const std::vector<Vtx>& v, float x0, float z0, float cell, float high) {
        std::vector<short> d((size_t)VOLX * VOLX * (VOLY + 1), 0); for (size_t i = 0; i + 2 < v.size(); i += 3) {
            const Vtx &a = v[i], &b = v[i + 1], &c = v[i + 2]; const int m = a.m; if (m == 5 || m == 8 || m == 9 || m == 15 || m == 17 || m == 23 || m == 26 || m >= 128) continue;      // the same that throw no shadow (world.vert), and leaves
            const float ux = b.x - a.x, uz = b.z - a.z, wx = c.x - a.x, wz = c.z - a.z, D_ = ux * wz - uz * wx; if (fabsf(D_) < 1e-7f) continue; const float ny = -D_, nx = (b.y - a.y) * wz - uz * (c.y - a.y), nz = ux * (c.y - a.y) - (b.y - a.y) * wx, s = nx * a.nx + ny * a.ny + nz * a.nz; const int up = (s >= 0) == (ny > 0) ? 1 : -1;
            const float ox = x0 + cell * 0.5137f, oz = z0 + cell * 0.4871f; const int i0 = tmax(0, (int)ceilf((tmin(a.x, tmin(b.x, c.x)) - ox) / cell)), i1 = tmin(VOLX - 1, (int)floorf((tmax(a.x, tmax(b.x, c.x)) - ox) / cell)), j0 = tmax(0, (int)ceilf((tmin(a.z, tmin(b.z, c.z)) - oz) / cell)), j1 = tmin(VOLX - 1, (int)floorf((tmax(a.z, tmax(b.z, c.z)) - oz) / cell));
            for (int j = j0; j <= j1; j++) for (int k = i0; k <= i1; k++) { const float px = ox + k * cell - a.x, pz = oz + j * cell - a.z, p = (px * wz - pz * wx) / D_, q = (ux * pz - uz * px) / D_; if (p < 0 || q < 0 || p + q > 1) continue; const float y = a.y + p * (b.y - a.y) + q * (c.y - a.y); const int h = tmin((int)VOLY, tmax(0, (int)ceilf(y / high - 0.5f))); d[((size_t)j * VOLX + k) * (VOLY + 1) + h] += (short)up; } }
        std::vector<u32> o(((size_t)VOLX * VOLX * VOLY + 31) / 32, 0); for (int j = 0; j < VOLX; j++) for (int k = 0; k < VOLX; k++) { int n = 0; const short* e = &d[((size_t)j * VOLX + k) * (VOLY + 1)]; for (int h = VOLY - 1; h >= 0; h--) { n += e[h + 1]; if (n > 0) { const size_t at = k + (size_t)VOLX * (h + (size_t)VOLY * j); o[at >> 5] |= 1u << (at & 31); } } } return o;
    }
    static constexpr float volHigh = 13; void openSky(const std::vector<Vtx>& v, vec3 mid, float half) {
        haveVol = !v.empty(); if (!haveVol) return; LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0); const float R = 120, wide_ = half * 1.15f, side = half * 0.72f, cell = 2 * side / VOLX, high = volHigh / VOLY; Img map = makeImg(SKY, SKY, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        const std::vector<u32> bits = insides(v, mid.x - side, mid.z - side, cell, high); Buf solid = makeBuf(bits.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true); memcpy(solid.p, bits.data(), bits.size() * 4);
        VkDescriptorSetLayoutBinding b[3] = {}; for (int i = 0; i < 3; i++) { b[i].binding = i; b[i].descriptorType = i == 2 ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : i ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; b[i].descriptorCount = 1; b[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT; } VkDescriptorSetLayoutCreateInfo dl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO }; dl.bindingCount = 3; dl.pBindings = b; VkDescriptorSetLayout L; VKC(vkCreateDescriptorSetLayout(dev, &dl, 0, &L));
        VkDescriptorPoolSize ps[3] = { { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1 }, { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 }, { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1 } }; VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO }; dp.maxSets = 1; dp.poolSizeCount = 3; dp.pPoolSizes = ps; VkDescriptorPool D_; VKC(vkCreateDescriptorPool(dev, &dp, 0, &D_)); VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO }; da.descriptorPool = D_; da.descriptorSetCount = 1; da.pSetLayouts = &L; VkDescriptorSet S; VKC(vkAllocateDescriptorSets(dev, &da, &S));
        VkDescriptorImageInfo ii[2] = { { VK_NULL_HANDLE, vol.v, VK_IMAGE_LAYOUT_GENERAL }, { sShadow, map.v, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL } }; for (int i = 0; i < 2; i++) { VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = S; w.dstBinding = i; w.descriptorCount = 1; w.descriptorType = b[i].descriptorType; w.pImageInfo = &ii[i]; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
        { VkDescriptorBufferInfo si = { solid.b, 0, VK_WHOLE_SIZE }; VkWriteDescriptorSet w = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET }; w.dstSet = S; w.dstBinding = 2; w.descriptorCount = 1; w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w.pBufferInfo = &si; vkUpdateDescriptorSets(dev, 1, &w, 0, 0); }
        VkPushConstantRange pr = { VK_SHADER_STAGE_COMPUTE_BIT, 0, 96 }; VkPipelineLayoutCreateInfo li = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO }; li.setLayoutCount = 1; li.pSetLayouts = &L; li.pushConstantRangeCount = 1; li.pPushConstantRanges = &pr; VkPipelineLayout pl; VKC(vkCreatePipelineLayout(dev, &li, 0, &pl));
        VkShaderModuleCreateInfo mi = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO }; mi.codeSize = sizeof spv_open_comp; mi.pCode = spv_open_comp; VkShaderModule sm; VKC(vkCreateShaderModule(dev, &mi, 0, &sm)); VkComputePipelineCreateInfo ci = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO }; ci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; ci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT; ci.stage.module = sm; ci.stage.pName = "main"; ci.layout = pl; VkPipeline pipe; VKC(vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &ci, 0, &pipe)); vkDestroyShaderModule(dev, sm, 0);
        const VkImageLayout RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, GE = VK_IMAGE_LAYOUT_GENERAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 CS = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT; const VkAccessFlags2 RW = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT, DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        float k[24] = { mid.x - side, 0, mid.z - side, 0, cell, high, cell, 1.0f / SKYDIRS }; ViewUbo* u = (ViewUbo*)ubo[0].p; for (int n = 0; n < SKYDIRS + 5; n++) {
            VkCommandBuffer c = begin1(); if (n < SKYDIRS) {
                const float y = (n + 0.5f) / SKYDIRS, t = n * 2.39996323f, s = sqrtf(1 - y * y); const vec3 d = V(cosf(t) * s, y, sinf(t) * s), a = norm(cross(d, fabsf(d.y) > 0.98f ? V(1, 0, 0) : V(0, 1, 0))), e = cross(d, a); const float ax[3][4] = { { a.x / wide_, a.y / wide_, a.z / wide_, -dot(mid, a) / wide_ }, { e.x / wide_, e.y / wide_, e.z / wide_, -dot(mid, e) / wide_ }, { -d.x / (2 * R), -d.y / (2 * R), -d.z / (2 * R), 0.5f + dot(mid, d) / (2 * R) } };
                float m[16] = {}; for (int j = 0; j < 4; j++) { m[j * 4] = ax[0][j]; m[j * 4 + 1] = ax[1][j]; m[j * 4 + 2] = ax[2][j]; } m[15] = 1; memcpy(u->svp, m, sizeof m); memcpy(k + 12, ax, sizeof ax); k[3] = n ? 1.0f : 0.0f; k[8] = d.x; k[9] = d.y; k[10] = d.z; k[11] = 0.14f;
                bar(c, map.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, VK_PIPELINE_STAGE_2_NONE, 0, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT); VkRenderingAttachmentInfo at = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; at.imageView = map.v; at.imageLayout = DA; at.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; at.storeOp = VK_ATTACHMENT_STORE_OP_STORE; at.clearValue.depthStencil.depth = 1; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = ri.renderArea.extent.height = SKY; ri.layerCount = 1; ri.pDepthAttachment = &at; vkCmdBeginRendering(c, &ri); area(c, SKY, SKY);
                const float one[4] = { 1, 0, 0, 0 }; VkDeviceSize zero = 0; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pOpen); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[0], 0, 0); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, one); vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, (u32)v.size(), 1, 0, 0); vkCmdEndRendering(c); bar(c, map.i, DA, RO, DS, DW, CS, VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
            } else k[3] = n == SKYDIRS ? 2.0f : n < SKYDIRS + 4 ? 3.0f : 4.0f;
            bar(c, vol.i, n ? GE : VK_IMAGE_LAYOUT_UNDEFINED, GE, CS, RW, CS, RW); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipe); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pl, 0, 1, &S, 0, 0); vkCmdPushConstants(c, pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, 96, k); vkCmdDispatch(c, VOLX / 4, VOLY / 4, VOLX / 4); if (n == SKYDIRS + 4) bar(c, vol.i, GE, RO, CS, RW, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT); end1(); }
        vkDestroyPipeline(dev, pipe, 0); vkDestroyPipelineLayout(dev, pl, 0); vkDestroyDescriptorPool(dev, D_, 0); vkDestroyDescriptorSetLayout(dev, L, 0); freeImg(map); freeBuf(solid); const float A[4] = { mid.x - side, 0, mid.z - side, tmin(cell * 0.8f, 0.45f) }, B[4] = { 1 / (2 * side), 1 / volHigh, 1 / (2 * side), 1 }; memcpy(volA, A, sizeof A); memcpy(volB, B, sizeof B); QueryPerformanceCounter(&t1); openMs = (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart; LOG("open sky: %d directions, cells of %.2f m, made in %.0f ms", (int)SKYDIRS, cell, openMs);
    }
    // the skin of concrete, asphalt and plaster (grain.frag), and its smaller sizes
    void bakeGrain() {
        int mips = 1; while (GRAIN >> mips) mips++; const VkFormat F_ = VK_FORMAT_R8G8B8A8_UNORM; grain = makeImg(GRAIN, GRAIN, F_, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, mips, 3, VK_IMAGE_VIEW_TYPE_2D_ARRAY);
        Pipe o; o.test = o.write = false; o.dep = VK_FORMAT_UNDEFINED; o.ms = VK_SAMPLE_COUNT_1_BIT; o.col[0] = F_; VkPipeline p = makePipe(SPV(bake_vert), SPV(grain_frag), plScene, o); VkImageView v[3]; const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; for (int i = 0; i < 3; i++) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = grain.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = F_; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; vi.subresourceRange.baseArrayLayer = i; VKC(vkCreateImageView(dev, &vi, 0, &v[i])); }
        VkCommandBuffer c = begin1(); bar(c, grain.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_NONE, 0, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT); for (int i = 0; i < 3; i++) { VkRenderingAttachmentInfo a = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; a.imageView = v[i]; a.imageLayout = CA; a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = ri.renderArea.extent.height = GRAIN; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &a; vkCmdBeginRendering(c, &ri); area(c, GRAIN, GRAIN); const float k[4] = { (float)i, (float)GRAIN, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, k); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); }
        smaller(c, grain.i, GRAIN, GRAIN, mips, 3); end1(); for (VkImageView x : v) vkDestroyImageView(dev, x, 0); vkDestroyPipeline(dev, p, 0);
    }
    // the smaller sizes of a picture that was just drawn. After this it can be read
    static void smaller(VkCommandBuffer c, VkImage im, int w, int h, int mips, int layers) {
        const VkImageLayout TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT; const VkAccessFlags2 R = VK_ACCESS_2_TRANSFER_READ_BIT, Wr = VK_ACCESS_2_TRANSFER_WRITE_BIT; bar(c, im, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, TS, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, T, R, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1);
        for (int i = 1; i < mips; i++) { bar(c, im, VK_IMAGE_LAYOUT_UNDEFINED, TD, T, 0, T, Wr, VK_IMAGE_ASPECT_COLOR_BIT, i, 1); VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = layers; b.srcSubresource.mipLevel = i - 1; b.dstSubresource.mipLevel = i; b.srcOffsets[1].x = tmax(1, w >> (i - 1)); b.srcOffsets[1].y = tmax(1, h >> (i - 1)); b.dstOffsets[1].x = tmax(1, w >> i); b.dstOffsets[1].y = tmax(1, h >> i); b.srcOffsets[1].z = b.dstOffsets[1].z = 1; vkCmdBlitImage(c, im, TS, im, TD, 1, &b, VK_FILTER_LINEAR); bar(c, im, TD, TS, T, Wr, T, R, VK_IMAGE_ASPECT_COLOR_BIT, i, 1); }
        bar(c, im, TS, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, T, R, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT);
    }
    static void area(VkCommandBuffer c, int w, int h) { VkViewport vp = { 0, 0, (float)w, (float)h, 0, 1 }; VkRect2D sr = { {0, 0}, {(u32)w, (u32)h} }; vkCmdSetViewport(c, 0, 1, &vp); vkCmdSetScissor(c, 0, 1, &sr); }
    void upload(Buf& dst, const void* data, VkDeviceSize n, VkBufferUsageFlags use) {
        Buf s = makeBuf(n, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); memcpy(s.p, data, (size_t)n); dst = makeBuf(n, use | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false); VkCommandBuffer c = begin1(); VkBufferCopy r = { 0, 0, n }; vkCmdCopyBuffer(c, s.b, dst.b, 1, &r); end1(); freeBuf(s);
    }
    // a picture that never changes. mips: every size, biggest first, all layers of one size together
    Img makeTex(int w, int h, int layers, VkFormat f, int bytes, const std::vector<std::vector<u8>>& mips, VkImageViewType vt) {
        const int n = (int)mips.size(); Img m = makeImg(w, h, f, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, n, layers, vt); size_t total = 0; for (auto& k : mips) total += (k.size() + 15) & ~(size_t)15; Buf s = makeBuf(total, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true); (void)bytes;
        VkCommandBuffer c = begin1(); bar(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT); size_t at = 0;
        for (int i = 0; i < n; i++) { memcpy(s.p + at, mips[i].data(), mips[i].size()); VkBufferImageCopy bc = {}; bc.bufferOffset = at; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.mipLevel = i; bc.imageSubresource.layerCount = layers; bc.imageExtent.width = tmax(1, w >> i); bc.imageExtent.height = tmax(1, h >> i); bc.imageExtent.depth = 1; vkCmdCopyBufferToImage(c, s.b, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bc); at += (mips[i].size() + 15) & ~(size_t)15; }
        bar(c, m.i, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT); end1(); freeBuf(s); return m;
    }
    // smaller sizes of the blades (from touch-grass): color weighted by coverage, and coverage scaled so that small ones do not thin out
    static void grassMips(std::vector<std::vector<u8>>& alb, std::vector<std::vector<u8>>& nrm) {
        const int NL = GRASS_LAYERS; alb.push_back(std::vector<u8>(GRASS_ALBEDO, GRASS_ALBEDO + sizeof GRASS_ALBEDO)); nrm.push_back(std::vector<u8>(GRASS_NRM, GRASS_NRM + sizeof GRASS_NRM)); int w = GRASS_W, h = GRASS_H; std::vector<float> cov(NL);
        for (int l = 0; l < NL; l++) { int c = 0; for (int i = 0; i < w * h; i++) if (GRASS_ALBEDO[(l * w * h + i) * 4 + 3] > 127) c++; cov[l] = c / (float)(w * h); }
        while (w > 1 || h > 1) {
            int nw = tmax(1, w / 2), nh = tmax(1, h / 2); std::vector<u8> pa = alb.back(), pn = nrm.back(), na(nw * nh * NL * 4), nn(nw * nh * NL * 4); std::vector<float> fa(nw * nh);
            for (int l = 0; l < NL; l++) {
                for (int y = 0; y < nh; y++) for (int x = 0; x < nw; x++) {
                    float c[3] = { 0, 0, 0 }, a = 0, sum = 0, n[4] = { 0, 0, 0, 0 }; for (int k = 0; k < 4; k++) { int at = ((l * h + tmin(y * 2 + (k >> 1), h - 1)) * w + tmin(x * 2 + (k & 1), w - 1)) * 4; float wa = pa[at + 3] / 255.0f + 0.004f; for (int j = 0; j < 3; j++) c[j] += pa[at + j] * wa; sum += wa; a += pa[at + 3] / 255.0f; for (int j = 0; j < 4; j++) n[j] += pn[at + j]; }
                    int to = ((l * nh + y) * nw + x) * 4; for (int j = 0; j < 3; j++) na[to + j] = (u8)(c[j] / sum + 0.5f); fa[y * nw + x] = a / 4; for (int j = 0; j < 4; j++) nn[to + j] = (u8)(n[j] / 4 + 0.5f); }
                float lo = 0.5f, hi = 8; for (int it = 0; it < 16; it++) { float s = (lo + hi) / 2; int c = 0; for (float v : fa) if (v * s > 0.5f) c++; if (c / (float)fa.size() < cov[l]) lo = s; else hi = s; }
                for (int i = 0; i < nw * nh; i++) na[(l * nh * nw + i) * 4 + 3] = (u8)(clampf(fa[i] * (lo + hi) / 2, 0, 1) * 255 + 0.5f); }
            alb.push_back(na); nrm.push_back(nn); w = nw; h = nh;
        }
    }
    // the ball's materials: bake.frag on each side of a cube, then the smaller sizes
    void bakeBall() {
        int mips = 1; while (BAKE >> mips) mips++; const VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT; const VkFormat F3[3] = { VK_FORMAT_R8G8B8A8_SRGB, VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8_UNORM }; Img* I[3] = { &ballC, &ballN, &ballH }; for (int i = 0; i < 3; i++) *I[i] = makeImg(BAKE, BAKE, F3[i], use, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, mips, 6, VK_IMAGE_VIEW_TYPE_CUBE);
        Pipe o; o.test = o.write = false; o.nCol = 3; for (int i = 0; i < 3; i++) o.col[i] = F3[i]; o.dep = VK_FORMAT_UNDEFINED; o.ms = VK_SAMPLE_COUNT_1_BIT; VkPipeline p = makePipe(SPV(bake_vert), SPV(bake_frag), plScene, o); VkImageView v[18]; const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, TS = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, TD = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        for (int i = 0; i < 18; i++) { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = I[i / 6]->i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = F3[i / 6]; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; vi.subresourceRange.baseArrayLayer = i % 6; VKC(vkCreateImageView(dev, &vi, 0, &v[i])); }
        LARGE_INTEGER fq, t0, t1; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&t0);
        for (int f = 0; f < 6; f++) { VkCommandBuffer c = begin1(); if (!f) for (Img* m : I) bar(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
            VkRenderingAttachmentInfo ca[3] = {}; for (int i = 0; i < 3; i++) { ca[i].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca[i].imageView = v[i * 6 + f]; ca[i].imageLayout = CA; ca[i].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; ca[i].storeOp = VK_ATTACHMENT_STORE_OP_STORE; } VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = ri.renderArea.extent.height = BAKE; ri.layerCount = 1; ri.colorAttachmentCount = 3; ri.pColorAttachments = ca;
            vkCmdBeginRendering(c, &ri); area(c, BAKE, BAKE); const float k[4] = { (float)f, (float)BAKE, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, p); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[0], 0, 0); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 16, k); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); end1(); }
        VkCommandBuffer c = begin1(); const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_TRANSFER_BIT; const VkAccessFlags2 R = VK_ACCESS_2_TRANSFER_READ_BIT, Wr = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        for (Img* m : I) { bar(c, m->i, CA, TS, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, T, R, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1);
            for (int i = 1; i < mips; i++) { bar(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, TD, T, 0, T, Wr, VK_IMAGE_ASPECT_COLOR_BIT, i, 1); VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 6; b.srcSubresource.mipLevel = i - 1; b.dstSubresource.mipLevel = i; b.srcOffsets[1].x = b.srcOffsets[1].y = BAKE >> (i - 1); b.dstOffsets[1].x = b.dstOffsets[1].y = BAKE >> i; b.srcOffsets[1].z = b.dstOffsets[1].z = 1; vkCmdBlitImage(c, m->i, TS, m->i, TD, 1, &b, VK_FILTER_LINEAR); bar(c, m->i, TD, TS, T, Wr, T, R, VK_IMAGE_ASPECT_COLOR_BIT, i, 1); }
            bar(c, m->i, TS, RO, T, R, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT); }
        end1(); QueryPerformanceCounter(&t1); for (VkImageView x : v) vkDestroyImageView(dev, x, 0); vkDestroyPipeline(dev, p, 0); LOG("ball: color, normal, roughness, occlusion and height, 6 x %d x %d, made in %.0f ms", BAKE, BAKE, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
    }

    bool makeSwap() {   // false while minimised
        VKC(vkDeviceWaitIdle(dev)); VkSurfaceCapabilitiesKHR c; VKC(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(pd, surf, &c)); VkExtent2D e = c.currentExtent; if (e.width == 0xffffffff) { RECT r; GetClientRect(hwnd, &r); e.width = r.right; e.height = r.bottom; }
        if (!e.width || !e.height) { dirty = true; return false; }
        if (!(c.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)) fatal("This display surface cannot be copied to");
        u32 n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, 0); std::vector<VkSurfaceFormatKHR> f(n + 1); vkGetPhysicalDeviceSurfaceFormatsKHR(pd, surf, &n, f.data()); VkSurfaceFormatKHR sf = f[0];
        for (u32 i = 0; i < n; i++) if ((f[i].format == VK_FORMAT_B8G8R8A8_UNORM || f[i].format == VK_FORMAT_R8G8B8A8_UNORM) && f[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { sf = f[i]; break; }
        VkPresentModeKHR pm = VK_PRESENT_MODE_FIFO_KHR; vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, 0); std::vector<VkPresentModeKHR> m(n + 1); vkGetPhysicalDeviceSurfacePresentModesKHR(pd, surf, &n, m.data());
        // lowest latency first: mailbox (no tearing, no queue), else FIFO with as few images as allowed
        if (!vsync) for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) pm = m[i];
        for (u32 i = 0; i < n; i++) if (m[i] == VK_PRESENT_MODE_MAILBOX_KHR) pm = m[i]; curVsync = vsync;
        VkSwapchainCreateInfoKHR ci = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR }; ci.surface = surf; ci.minImageCount = tmax(pm == VK_PRESENT_MODE_MAILBOX_KHR ? 3u : 2u, c.minImageCount); if (c.maxImageCount) ci.minImageCount = tmin(ci.minImageCount, c.maxImageCount); ci.imageFormat = sf.format; ci.imageColorSpace = sf.colorSpace; ci.imageExtent = e; ci.imageArrayLayers = 1; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform = c.currentTransform; ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = pm; ci.clipped = VK_TRUE; ci.oldSwapchain = sc; VkSwapchainKHR ns; VKC(vkCreateSwapchainKHR(dev, &ci, 0, &ns)); if (sc) vkDestroySwapchainKHR(dev, sc, 0); sc = ns; scFmt = sf.format; scExt = e;
        for (size_t i = 0; i < semDone.size(); i++) semOld.push_back(semDone[i]); semDone.clear();
        vkGetSwapchainImagesKHR(dev, sc, &n, 0); scImg.resize(n); vkGetSwapchainImagesKHR(dev, sc, &n, scImg.data()); semDone.resize(n); for (u32 i = 0; i < n; i++) { VkSemaphoreCreateInfo s = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO }; VKC(vkCreateSemaphore(dev, &s, 0, &semDone[i])); }
        scale = tmax(1, (int)(e.height / (float)targetLines + 0.5f)); W = e.width; H = e.height; uiW = (W + scale - 1) / scale; uiH = (H + scale - 1) / scale;
        freeImg(color); freeImg(colorMs); freeImg(depth); freeImg(wide); freeBuf(readback); roomW = roomH = 0;
        color = makeImg(W, H, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
        readback = makeBuf((VkDeviceSize)W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true);
        dirty = false; LOG("swapchain %ux%u, HUD %dx%d x%d", e.width, e.height, uiW, uiH, scale); return true;
    }
    // what the level is drawn into. It only ever grows, so changing the view does not make new pictures all the time
    void room(int w, int h) {
        if (w <= roomW && h <= roomH) return; VKC(vkDeviceWaitIdle(dev)); roomW = tmax(roomW, w); roomH = tmax(roomH, h); freeImg(colorMs); freeImg(depth); freeImg(wide);
        colorMs = makeImg(roomW, roomH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, MS); depth = makeImg(roomW, roomH, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, MS);
        wide = makeImg(roomW, roomH, CF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); bind(9, wide, sLin); const int a = roomW / 2 + 1, b = roomH / 2 + 1; for (Img* m : { &halfDepth, &aoRaw, &aoImg, &mirror, &mirrorDepth }) freeImg(*m); if (mirror0) vkDestroyImageView(dev, mirror0, 0);
        halfDepth = makeImg(a, b, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_DEPTH_BIT); aoRaw = makeImg(a, b, AF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); aoImg = makeImg(a, b, AF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_ASPECT_COLOR_BIT); mirrorMips = 5; mirror = makeImg(a, b, MF, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT, VK_SAMPLE_COUNT_1_BIT, mirrorMips); mirrorDepth = makeImg(a, b, DF, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        { VkImageViewCreateInfo vi = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO }; vi.image = mirror.i; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = MF; vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; vi.subresourceRange.levelCount = vi.subresourceRange.layerCount = 1; VKC(vkCreateImageView(dev, &vi, 0, &mirror0)); }
        { VkCommandBuffer c = begin1(); for (Img* m : { &aoRaw, &aoImg, &mirror }) bar(c, m->i, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_SHADER_READ_BIT); end1(); } bind(11, aoImg, sLin, 0); bind(12, mirror, sLin, 0); bind(14, halfDepth, sLin, 0); bind(15, aoRaw, sLin, 0); LOG("room for a picture of %d x %d", roomW, roomH);
    }

    static void bar(VkCommandBuffer c, VkImage i, VkImageLayout a, VkImageLayout b, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds_, VkAccessFlags2 da, VkImageAspectFlags asp = VK_IMAGE_ASPECT_COLOR_BIT, u32 mip = 0, u32 mips = VK_REMAINING_MIP_LEVELS) {
        VkImageMemoryBarrier2 m = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2 }; m.srcStageMask = ss; m.srcAccessMask = sa; m.dstStageMask = ds_; m.dstAccessMask = da; m.oldLayout = a; m.newLayout = b; m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; m.image = i; m.subresourceRange.aspectMask = asp; m.subresourceRange.baseMipLevel = mip; m.subresourceRange.levelCount = mips; m.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        VkDependencyInfo d = { VK_STRUCTURE_TYPE_DEPENDENCY_INFO }; d.imageMemoryBarrierCount = 1; d.pImageMemoryBarriers = &m; vkCmdPipelineBarrier2(c, &d);
    }
    float zn = 0.05f, zf = 600.0f;
    struct Eye { vec3 cam, r, u, f; float tx, ty; int w, h; };
    void fillUbo(u8* dst, const FrameDesc& f0, const Eye& f, bool below = false) {      // below: the picture in the wet floor
        ViewUbo u; memset(&u, 0, sizeof u); float ix = 1 / f.tx, iy = -1 / f.ty, A = zf / (zf - zn), B = -zn * zf / (zf - zn); const float* r = &f.r.x; const float* up = &f.u.x; const float* fw = &f.f.x;
        for (int c = 0; c < 3; c++) { u.vp[c * 4 + 0] = r[c] * ix; u.vp[c * 4 + 1] = up[c] * iy; u.vp[c * 4 + 2] = fw[c] * A; u.vp[c * 4 + 3] = fw[c]; }
        u.vp[12] = -dot(f.r, f.cam) * ix; u.vp[13] = -dot(f.u, f.cam) * iy; u.vp[14] = -dot(f.f, f.cam) * A + B; u.vp[15] = -dot(f.f, f.cam);
        memcpy(u.cam, &f.cam, 12); u.cam[3] = f0.time; memcpy(u.camR, &f.r, 12); u.camR[3] = f.tx; memcpy(u.camU, &f.u, 12); u.camU[3] = f.ty; memcpy(u.camF, &f.f, 12);
        u.camF[3] = (float)f0.level; u.fog[0] = f0.fogStart; u.fog[1] = f0.fogEnd; u.fog[2] = (float)f.w; u.fog[3] = (float)f.h; memcpy(u.svp, svp, sizeof svp); u.sh[0] = 1.0f / SHADOW; u.sh[1] = shTexel; u.sh[2] = f0.plain; u.grass[0] = LOD; u.grass[1] = FAR_BLADE; u.grass[2] = f0.grass; u.grass[3] = 1; memcpy(u.press, f0.press, sizeof u.press); memcpy(u.knock, f0.knock, sizeof u.knock); memcpy(u.bone, f0.bone, sizeof u.bone);
        memcpy(u.skyTop, &f0.skyTop, 12); memcpy(u.skyHor, &f0.skyHor, 12); vec3 sn = norm(f0.sun); memcpy(u.sun, &sn, 12); u.sun[3] = f0.amb; memcpy(u.sunCol, &f0.sunCol, 12);
        memcpy(u.volA, volA, sizeof volA); memcpy(u.volB, volB, sizeof volB); if (!haveVol) u.volB[3] = 0; u.sh[3] = below ? -1.0f : corners && worldCount ? 1.0f : 0.0f; memcpy(dst, &u, sizeof u);
    }
    // before the picture itself: how far everything is, half as big, and the shade in corners from that. Then what a wet floor mirrors: the level once more, seen from below it
    void before(VkCommandBuffer c, const FrameDesc& f, const Eye& e) {
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, RO = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, FS = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; const VkAccessFlags2 DW = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, CW = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, SR = VK_ACCESS_2_SHADER_READ_BIT;
        const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT; VkDeviceSize zero = 0; const u32 w = (e.w + 1) / 2, h = (e.h + 1) / 2; if (!worldCount) return;
        auto start = [&](VkImageView col, VkImageView dep, bool keep) { VkRenderingAttachmentInfo a = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, d = a; a.imageView = col; a.imageLayout = CA; a.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a.storeOp = VK_ATTACHMENT_STORE_OP_STORE; d.imageView = dep; d.imageLayout = DA; d.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; d.storeOp = keep ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE; d.clearValue.depthStencil.depth = 1; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = col ? 1 : 0; ri.pColorAttachments = &a; if (dep) ri.pDepthAttachment = &d; vkCmdBeginRendering(c, &ri); area(c, w, h); VkViewport vp = { 0, 0, e.w * 0.5f, e.h * 0.5f, 0, 1 }; vkCmdSetViewport(c, 0, 1, &vp); };
        if (corners) {
            bar(c, halfDepth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, FS, 0, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT); start(0, halfDepth.v, true); const float k[4] = { 2, 0, 0, 0 }; vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[fr], 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pDepth); vkCmdPushConstants(c, plScene, VF, 0, 16, k); vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); vkCmdEndRendering(c); bar(c, halfDepth.i, DA, RO, DS, DW, FS, SR, VK_IMAGE_ASPECT_DEPTH_BIT);
            for (int i = 0; i < 2; i++) { const Img& m = i ? aoImg : aoRaw; bar(c, m.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS, 0, CO, CW); start(m.v, 0, false); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, i ? pSmooth : pAo); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); bar(c, m.i, CA, RO, CO, CW, FS, SR); }
        }
        if (!f.wet) return; Eye m = e; m.cam.y = -m.cam.y; m.r.y = -m.r.y; m.u.y = -m.u.y; m.f.y = -m.f.y; m.w = e.w / 2; m.h = e.h / 2; fillUbo(uboM[fr].p, f, m, true); bar(c, mirror.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, FS, 0, CO, CW, VK_IMAGE_ASPECT_COLOR_BIT, 0, 1); bar(c, mirrorDepth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, DW, DS, DW, VK_IMAGE_ASPECT_DEPTH_BIT);
        start(mirror0, mirrorDepth.v, false); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[FIF + fr], 0, 0); const float k[4] = { 0, 0, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMirrorBall); for (const BallDraw& b : f.balls) if (len(V(b.pos[0], b.pos[1], b.pos[2]) - f.cam) < 14) { vkCmdPushConstants(c, plScene, VF, 0, 64, &b); vkCmdDraw(c, 36 * FAR_N * FAR_N, 1, 0, 0); }
        vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMirror); vkCmdPushConstants(c, plScene, VF, 0, 16, k); vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pMirrorSky); vkCmdDraw(c, 3, 1, 0, 0); vkCmdEndRendering(c); smaller(c, mirror.i, roomW / 2 + 1, roomH / 2 + 1, mirrorMips, 1);
    }
    // the blades: tiles of 2 m that are in view, near ones first, each with as many blades as its nearest point needs (the shader drops the rest)
    static constexpr float LOD = 3.2f, FAR_BLADE = 34.0f;
    void drawGrass(VkCommandBuffer c, const FrameDesc& f, float tx, float ty) {
        struct T { float d, x, z; int id, patch; }; static std::vector<T> t; t.clear(); blades = tilesDrawn = 0; if (f.grass <= 0.01f) return;
        for (int k = 0; k < (int)f.turf.size(); k++) { const TurfPatch& p = f.turf[k]; int ix0 = (int)floorf(tmax(p.x0, f.cam.x - FAR_BLADE) / 2), ix1 = (int)ceilf(tmin(p.x1, f.cam.x + FAR_BLADE) / 2), iz0 = (int)floorf(tmax(p.z0, f.cam.z - FAR_BLADE) / 2), iz1 = (int)ceilf(tmin(p.z1, f.cam.z + FAR_BLADE) / 2);
            for (int z = iz0; z < iz1; z++) for (int x = ix0; x < ix1; x++) { float X = x * 2.0f, Z = z * 2.0f, y = p.y + p.slope * (X + 1 - p.x0); vec3 v = V(X + 1, y, Z + 1) - f.cam; const float R = 1.65f, w = dot(v, f.f), a = dot(v, f.r), b = dot(v, f.u); if (w < -R || fabsf(a) > w * tx + R * sqrtf(1 + tx * tx) || fabsf(b) > w * ty + R * sqrtf(1 + ty * ty)) continue;
                float dx = tmax(fabsf(v.x) - 1, 0.0f), dz = tmax(fabsf(v.z) - 1, 0.0f), dy = tmax(fabsf(v.y) - 0.3f, 0.0f), d = sqrtf(dx * dx + dy * dy + dz * dz); if (d < FAR_BLADE) t.push_back({ d, X, Z, (x + 64) + (z + 64) * 128 + k * 16384, k }); } }
        std::sort(t.begin(), t.end(), [](const T& a, const T& b) { return a.d < b.d; }); vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGrass);
        for (const T& e : t) { const TurfPatch& p = f.turf[e.patch]; float full = tmin(4 * (p.kind == 2 ? 2600.0f : 10800.0f) * f.grass, 65000.0f), n = ceilf(full * tmin(1.0f, 1.25f / (1 + e.d * e.d / (LOD * LOD)))); int s = e.d < 2 ? 3 : e.d < 6 ? 2 : 1; const float k[12] = { e.x, e.z, (float)e.id, full, p.x0, p.z0, p.x1, p.z1, p.y, p.slope, (float)p.kind, (float)s };
            vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48, k); vkCmdDraw(c, 2 * s + 2, (u32)n, 0, 0); blades += (int)n; tilesDrawn++; }
    }

    void draw(const FrameDesc& f) {
        if (dirty || vsync != curVsync) if (!makeSwap()) { Sleep(20); return; }
        // how big the wide picture has to be: in the middle as sharp as without it, and never more than twice the screen
        const bool bent = f.lens.on && !f.lens.plain(); const float ty = f.lens.on ? bent ? f.lens.ty : f.lens.Y : f.ty, tx = f.lens.on ? bent ? f.lens.tx : f.lens.X : f.ty * W / H; int w = W, h = H;
        if (bent) { const float k = tmin(W * 0.5f / f.lens.X * f.sharp, tmin(tmin(W, 4096) / tx, tmin(H, 4096) / ty)); w = tmax(16, (int)ceilf(2 * tx * k)); h = tmax(16, (int)ceilf(2 * ty * k)); } wideW = w; wideH = h; room(w, h);
        VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); u32 im = 0; VkResult r = vkAcquireNextImageKHR(dev, sc, ~0ull, semAcq[fr], VK_NULL_HANDLE, &im); if (r == VK_ERROR_OUT_OF_DATE_KHR) { dirty = true; return; } if (r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        if (timed[fr]) { u64 t[2]; if (vkGetQueryPoolResults(dev, qp, fr * 2, 2, 16, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) { gpuMs += (t[1] - t[0]) * props.limits.timestampPeriod * 1e-6; gpuN++; } timed[fr] = false; }
        VKC(vkResetFences(dev, 1, &fence[fr]));
        VKC(vkResetCommandPool(dev, pool[fr], 0)); VkCommandBuffer c = cb[fr]; VkCommandBufferBeginInfo bi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO }; bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; VKC(vkBeginCommandBuffer(c, &bi));
        vkCmdResetQueryPool(c, qp, fr * 2, 2); vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, qp, fr * 2); Eye e0 = { f.cam, f.r, f.u, f.f, tx, ty, w, h }; fillUbo(ubo[fr].p, f, e0);
        VkDeviceSize dynAt = 0, uiAt = DYN_BYTES / 2; size_t nb = f.dyn.size() * sizeof(Vtx), nu = f.ui.size() * sizeof(UiV); const size_t ng = f.glow.size() * sizeof(Vtx); const VkDeviceSize glowAt = nb; bool haveDyn = nb && nb + ng <= DYN_BYTES / 2, haveGlow = ng && nb + ng <= DYN_BYTES / 2, haveUi = nu && nu <= DYN_BYTES / 2;
        {   // the balls and trash cans first, then the player's own shapes, then the reading man's, with one sphere round all of each so that most of the picture can skip them
            const u32 all = (u32)tmin((int)f.cast.size(), (int)MAXCAST), balls = tmin((u32)f.balls.size() + (u32)f.nBins, all), n[4] = { all, balls, tmax(balls, all - tmin((u32)f.nGuy, all)), 0 }; memcpy(cast[fr].p, n, 16);
            for (int g = 0; g < 2; g++) { vec3 lo = V(1e9f, 1e9f, 1e9f), hi = V(-1e9f, -1e9f, -1e9f); float s[4] = { 0, 0, 0, 0 }; const u32 i0 = n[g ? 2 : 1], i1 = n[g ? 0 : 2];
                for (u32 i = i0; i < i1; i++) { const Caster& k = f.cast[i]; for (int e = 0; e < (k.b[3] > 0.5f ? 2 : 1); e++) { const float* p = e ? k.c : k.a; lo = V(tmin(lo.x, p[0] - k.a[3]), tmin(lo.y, p[1] - k.a[3]), tmin(lo.z, p[2] - k.a[3])); hi = V(tmax(hi.x, p[0] + k.a[3]), tmax(hi.y, p[1] + k.a[3]), tmax(hi.z, p[2] + k.a[3])); } }
                if (i1 > i0) { vec3 m = (lo + hi) * 0.5f; s[0] = m.x; s[1] = m.y; s[2] = m.z; s[3] = len(hi - lo) * 0.5f; } memcpy(cast[fr].p + 16 + g * 16, s, 16); }
            if (n[0]) memcpy(cast[fr].p + 48, f.cast.data(), n[0] * sizeof(Caster)); }
        if (haveDyn) memcpy(dyn[fr].p, f.dyn.data(), nb); if (haveGlow) memcpy(dyn[fr].p + glowAt, f.glow.data(), ng); if (haveUi) memcpy(dyn[fr].p + uiAt, f.ui.data(), nu);
        const VkImageLayout CA = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, DA = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; const VkPipelineStageFlags2 DS = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        VkDeviceSize zero = 0; before(c, f, e0);
        bar(c, color.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, colorMs.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        bar(c, depth.i, VK_IMAGE_LAYOUT_UNDEFINED, DA, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, DS, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        if (bent) bar(c, wide.i, VK_IMAGE_LAYOUT_UNDEFINED, CA, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
        {
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }, da = ca; ca.imageView = colorMs.v; ca.imageLayout = CA; ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT; ca.resolveImageView = bent ? wide.v : color.v; ca.resolveImageLayout = CA; ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
            da.imageView = depth.v; da.imageLayout = DA; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; da.clearValue.depthStencil.depth = 1;
            VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = w; ri.renderArea.extent.height = h; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; ri.pDepthAttachment = &da; vkCmdBeginRendering(c, &ri);
            area(c, w, h); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[fr], 0, 0); const VkShaderStageFlags VF = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
            drawGrass(c, f, tx, ty);
            for (int far_ = 0; far_ < 2; far_++) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, far_ ? pBallFar : pBall); const u32 N_ = far_ ? FAR_N : BALL_N; for (const BallDraw& b : f.balls) { const vec3 v = V(b.pos[0], b.pos[1], b.pos[2]) - f.cam; const float z = dot(v, f.f), S = 0.3f; if ((len(v) * ty > 9) != (far_ == 1) || z < -S || fabsf(dot(v, f.r)) > z * tx + S * sqrtf(1 + tx * tx) || fabsf(dot(v, f.u)) > z * ty + S * sqrtf(1 + ty * ty)) continue; vkCmdPushConstants(c, plScene, VF, 0, 64, &b); vkCmdDraw(c, 36 * N_ * N_, 1, 0, 0); } }
            if (bootCount) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pBoot); vkCmdBindVertexBuffers(c, 0, 1, &boot.b, &zero); for (int i = 0; i < 2; i++) { vkCmdPushConstants(c, plScene, VF, 0, 64, f.boot[i]); vkCmdDraw(c, bootCount, 1, 0, 0); } }
            { const vec3 v = f.guyAt - f.cam; const float z = dot(v, f.f), S = 5.0f; manDrawn = manCount[0] && (f.props || (z > -S && fabsf(dot(v, f.r)) < z * tx + S * sqrtf(1 + tx * tx) && fabsf(dot(v, f.u)) < z * ty + S * sqrtf(1 + ty * ty)));     // S: his things may lie some way off
                if (manDrawn) { const int k = len(v) * ty > 9; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGuy); vkCmdBindVertexBuffers(c, 0, 1, &man[k].b, &zero); vkCmdDraw(c, manCount[k], 1, 0, 0); } }
            const float k0[4] = { 0, 0, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pWorld); vkCmdPushConstants(c, plScene, VF, 0, 16, k0);
            if (worldCount) { vkCmdBindVertexBuffers(c, 0, 1, &world.b, &zero); vkCmdDraw(c, worldCount, 1, 0, 0); }
            if (haveDyn) { vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &dynAt); vkCmdDraw(c, (u32)f.dyn.size(), 1, 0, 0); }
            vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pSky); vkCmdDraw(c, 3, 1, 0, 0);
            if (haveGlow) { vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pGlow); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &glowAt); vkCmdDraw(c, (u32)f.glow.size(), 1, 0, 0); } vkCmdEndRendering(c);
        }
        {   // onto the screen: the bent picture, then the HUD, which knows nothing about any of this
            const VkPipelineStageFlags2 CO = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT; if (bent) bar(c, wide.i, CA, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT); else bar(c, color.i, CA, CA, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, CO, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);
            VkRenderingAttachmentInfo ca = { VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO }; ca.imageView = color.v; ca.imageLayout = CA; ca.loadOp = bent ? VK_ATTACHMENT_LOAD_OP_DONT_CARE : VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; VkRenderingInfo ri = { VK_STRUCTURE_TYPE_RENDERING_INFO }; ri.renderArea.extent.width = W; ri.renderArea.extent.height = H; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca; vkCmdBeginRendering(c, &ri); area(c, W, H);
            if (bent) { const float a = w / (float)roomW, b = h / (float)roomH, k[12] = { f.lens.bend, f.lens.rise, f.lens.X, f.lens.Y, tx, ty, a, b, a - 0.5f / roomW, b - 0.5f / roomH, 0.5f / roomW, 0.5f / roomH }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pLens); vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_GRAPHICS, plScene, 0, 1, &ds[fr], 0, 0); vkCmdPushConstants(c, plScene, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, 48, k); vkCmdDraw(c, 128 * 72 * 6, 1, 0, 0); }
            if (haveUi) { float res[4] = { W / (float)scale, H / (float)scale, 0, 0 }; vkCmdBindPipeline(c, VK_PIPELINE_BIND_POINT_GRAPHICS, pUi); vkCmdPushConstants(c, plUi, VK_SHADER_STAGE_VERTEX_BIT, 0, 16, res); vkCmdBindVertexBuffers(c, 0, 1, &dyn[fr].b, &uiAt); vkCmdDraw(c, (u32)f.ui.size(), 1, 0, 0); }
            vkCmdEndRendering(c); vkCmdWriteTimestamp2(c, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, qp, fr * 2 + 1); timed[fr] = true;
        }
        bar(c, color.i, CA, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        bool shot = shotPath[0] != 0; if (shot) { VkBufferImageCopy bc = {}; bc.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; bc.imageSubresource.layerCount = 1; bc.imageExtent.width = W; bc.imageExtent.height = H; bc.imageExtent.depth = 1; vkCmdCopyImageToBuffer(c, color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.b, 1, &bc); }
        bar(c, scImg[im], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, 0, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        VkImageBlit b = {}; b.srcSubresource.aspectMask = b.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; b.srcSubresource.layerCount = b.dstSubresource.layerCount = 1; b.srcOffsets[1].x = b.dstOffsets[1].x = W; b.srcOffsets[1].y = b.dstOffsets[1].y = H; b.srcOffsets[1].z = b.dstOffsets[1].z = 1;      // same size, a blit only because the screen may want its colors in another order
        vkCmdBlitImage(c, color.i, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);
        bar(c, scImg[im], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0);
        VKC(vkEndCommandBuffer(c));
        VkSemaphoreSubmitInfo ws = { VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO }, ss = ws; ws.semaphore = semAcq[fr]; ws.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; ss.semaphore = semDone[im]; ss.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; VkCommandBufferSubmitInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO }; ci.commandBuffer = c;
        VkSubmitInfo2 si = { VK_STRUCTURE_TYPE_SUBMIT_INFO_2 }; si.waitSemaphoreInfoCount = 1; si.pWaitSemaphoreInfos = &ws; si.commandBufferInfoCount = 1; si.pCommandBufferInfos = &ci; si.signalSemaphoreInfoCount = 1; si.pSignalSemaphoreInfos = &ss; VKC(vkQueueSubmit2(q, 1, &si, fence[fr]));
        if (shot) { VKC(vkWaitForFences(dev, 1, &fence[fr], VK_TRUE, ~0ull)); if (shotPath[0] != '*') writePng(shotPath); shotPath[0] = 0; }
        VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR }; pi.waitSemaphoreCount = 1; pi.pWaitSemaphores = &semDone[im]; pi.swapchainCount = 1; pi.pSwapchains = &sc; pi.pImageIndices = &im; r = vkQueuePresentKHR(q, &pi); if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) dirty = true; else VKC(r);
        fr = (fr + 1) % FIF;
    }
    void writePng(const char* path) {   // uncompressed PNG (stored deflate blocks)
        const int K = 1; int w = W * K, h = H * K; std::vector<u8> raw; raw.reserve((size_t)(w * 3 + 1) * h);
        for (int y = 0; y < h; y++) { raw.push_back(0); for (int x = 0; x < w; x++) { const u8* s = readback.p + ((y / K) * W + x / K) * 4; raw.push_back(s[0]); raw.push_back(s[1]); raw.push_back(s[2]); } }
        static u32 tab[256]; if (!tab[1]) for (u32 n = 0; n < 256; n++) { u32 c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; tab[n] = c; }
        auto crc = [&](const u8* p, size_t n, u32 c) { c ^= 0xffffffffu; for (size_t i = 0; i < n; i++) c = tab[(c ^ p[i]) & 255] ^ (c >> 8); return c ^ 0xffffffffu; };
        std::vector<u8> z; z.push_back(0x78); z.push_back(1); size_t at = 0; u32 a = 1, b = 0; for (u8 x : raw) { a = (a + x) % 65521; b = (b + a) % 65521; }
        while (at < raw.size()) { size_t n = tmin((size_t)65535, raw.size() - at); z.push_back(at + n == raw.size() ? 1 : 0); z.push_back((u8)n); z.push_back((u8)(n >> 8)); z.push_back((u8)~n); z.push_back((u8)(~n >> 8)); z.insert(z.end(), raw.begin() + at, raw.begin() + at + n); at += n; }
        u32 ad = b << 16 | a; for (int k = 3; k >= 0; k--) z.push_back((u8)(ad >> (k * 8)));
        FILE* f = fopen(path, "wb"); if (!f) return; auto be = [&](u32 v) { u8 q4[4] = { (u8)(v >> 24), (u8)(v >> 16), (u8)(v >> 8), (u8)v }; fwrite(q4, 1, 4, f); };
        auto chunk = [&](const char* t, const std::vector<u8>& d) { be((u32)d.size()); std::vector<u8> cc(t, t + 4); cc.insert(cc.end(), d.begin(), d.end()); fwrite(cc.data(), 1, cc.size(), f); be(crc(cc.data(), cc.size(), 0)); };
        const u8 sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 }; fwrite(sig, 1, 8, f); std::vector<u8> hd = { (u8)(w >> 24), (u8)(w >> 16), (u8)(w >> 8), (u8)w, (u8)(h >> 24), (u8)(h >> 16), (u8)(h >> 8), (u8)h, 8, 2, 0, 0, 0 }; chunk("IHDR", hd); chunk("IDAT", z); chunk("IEND", std::vector<u8>()); fclose(f); LOG("screenshot %s", path);
    }
    void shutdown() {
        vkDeviceWaitIdle(dev); for (Img* m : { &shadow, &blade, &bladeN, &print, &ballC, &ballN, &ballH, &colorMs, &vol, &grain, &halfDepth, &aoRaw, &aoImg, &mirror, &mirrorDepth }) freeImg(*m); if (mirror0) vkDestroyImageView(dev, mirror0, 0); for (Buf& b : uboM) freeBuf(b); vkDestroySampler(dev, sFine, 0); vkDestroySampler(dev, sLin, 0); vkDestroySampler(dev, sShadow, 0); vkDestroyQueryPool(dev, qp, 0); freeImg(color); freeImg(depth); freeImg(wide); freeBuf(readback); freeBuf(world); freeBuf(boot); freeBuf(man[0]); freeBuf(man[1]);
        for (int i = 0; i < FIF; i++) { freeBuf(ubo[i]); freeBuf(cast[i]); freeBuf(dyn[i]); vkDestroyCommandPool(dev, pool[i], 0); vkDestroyFence(dev, fence[i], 0); vkDestroySemaphore(dev, semAcq[i], 0); }
        for (VkPipeline p : { pMirror, pMirrorSky, pMirrorBall, pDepth, pAo, pSmooth, pGlow, pLens, pWorld, pSky, pUi, pShadow, pOpen, pGrass, pBall, pBallFar, pBoot, pGuy }) vkDestroyPipeline(dev, p, 0); vkDestroyPipelineLayout(dev, plScene, 0); vkDestroyPipelineLayout(dev, plUi, 0);
        vkDestroyDescriptorPool(dev, dpool, 0); vkDestroyDescriptorSetLayout(dev, dsl, 0);
        for (size_t i = 0; i < semDone.size(); i++) vkDestroySemaphore(dev, semDone[i], 0); for (size_t i = 0; i < semOld.size(); i++) vkDestroySemaphore(dev, semOld[i], 0); vkDestroySwapchainKHR(dev, sc, 0); vkDestroyDevice(dev, 0); vkDestroySurfaceKHR(inst, surf, 0); vkDestroyInstance(inst, 0);
    }
};
