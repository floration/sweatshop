// The player model: a Mixamo character converted by tools/export_model.py and baked into the exe as two RCDATA
// resources (the .mdl and its JPEG texture, decoded with Windows' own WIC codec). Skinned on the CPU each frame:
// every bone has a 3x4 skin matrix per animation frame, blended between frames and weighted onto up to 4 bones
// per vertex. On death the body becomes a ragdoll (ragdoll.h), built from the skeleton the .mdl carries.
#pragma once
#include <wincodec.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#undef small

struct Clip {
  char name[16];
  uint32_t nf; float fps; bool loop;
  std::vector<float> mats;   // nf * nb * 12
  std::vector<float> hands;  // nf * 12: right hand pose in model space
};
struct Model {
  bool ok = false;
  uint32_t nv = 0, ni = 0, nb = 0;
  std::vector<float> pos, nrm, uv, w;  // 3, 3, 2, 4 per vertex
  std::vector<uint8_t> bi;             // 4 per vertex
  std::vector<uint32_t> idx;
  std::vector<Clip> clips;
  std::vector<V3> sp, sn;    // skinned scratch
};
static Model gModel;
enum { AN_IDLE, AN_RUNF, AN_RUNB, AN_RUNL, AN_RUNR, AN_JUMP, AN_DEATH, AN_N };
static const char* AN_NAME[AN_N] = {"idle", "run_f", "run_b", "run_l", "run_r", "jump", "death"};
static int gClipOf[AN_N];  // -1 when the file lacks that clip

static bool loadResource(int id, const uint8_t*& data, size_t& size) {
  HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(id), MAKEINTRESOURCEA(10));
  if (!r) return false;
  HGLOBAL g = LoadResource(0, r);
  if (!g) return false;
  data = (const uint8_t*)LockResource(g);
  size = SizeofResource(0, r);
  return data && size;
}

static bool decodeImage(const uint8_t* data, size_t size, uint32_t& w, uint32_t& h, std::vector<uint8_t>& rgba) {
  CoInitializeEx(0, COINIT_MULTITHREADED);
  IWICImagingFactory* f = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, 0, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f)))) return false;
  bool ok = false;
  IWICStream* st = 0; IWICBitmapDecoder* dec = 0; IWICBitmapFrameDecode* fr = 0; IWICFormatConverter* cv = 0;
  if (SUCCEEDED(f->CreateStream(&st)) && SUCCEEDED(st->InitializeFromMemory((BYTE*)data, (DWORD)size)) &&
      SUCCEEDED(f->CreateDecoderFromStream(st, 0, WICDecodeMetadataCacheOnLoad, &dec)) && SUCCEEDED(dec->GetFrame(0, &fr)) &&
      SUCCEEDED(f->CreateFormatConverter(&cv)) &&
      SUCCEEDED(cv->Initialize(fr, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, 0, 0, WICBitmapPaletteTypeCustom))) {
    UINT ww, hh;
    cv->GetSize(&ww, &hh);
    w = ww; h = hh;
    rgba.resize((size_t)w * h * 4);
    ok = SUCCEEDED(cv->CopyPixels(0, w * 4, (UINT)rgba.size(), rgba.data()));
  }
  if (cv) cv->Release();
  if (fr) fr->Release();
  if (dec) dec->Release();
  if (st) st->Release();
  f->Release();
  return ok;
}

// bilinear resample of an RGBA8 image to tw x th
static std::vector<uint8_t> resampleRGBA(const std::vector<uint8_t>& s, uint32_t w, uint32_t h, uint32_t tw, uint32_t th) {
  if (w == tw && h == th) return s;
  std::vector<uint8_t> o((size_t)tw * th * 4);
  for (uint32_t y = 0; y < th; y++)
    for (uint32_t x = 0; x < tw; x++) {
      float fx = (x + 0.5f) * w / tw - 0.5f, fy = (y + 0.5f) * h / th - 0.5f;
      fx = fx < 0 ? 0 : fx; fy = fy < 0 ? 0 : fy;
      uint32_t x0 = (uint32_t)fx, y0 = (uint32_t)fy;
      if (x0 > w - 1) x0 = w - 1;
      if (y0 > h - 1) y0 = h - 1;
      uint32_t x1 = x0 + 1 < w ? x0 + 1 : w - 1, y1 = y0 + 1 < h ? y0 + 1 : h - 1;
      float ax = fx - x0, ay = fy - y0;
      for (int c = 0; c < 4; c++) {
        float a = s[(y0 * w + x0) * 4 + c] * (1 - ax) + s[(y0 * w + x1) * 4 + c] * ax;
        float b = s[(y1 * w + x0) * 4 + c] * (1 - ax) + s[(y1 * w + x1) * 4 + c] * ax;
        o[((size_t)y * tw + x) * 4 + c] = (uint8_t)(a * (1 - ay) + b * ay + 0.5f);
      }
    }
  return o;
}

// ---- blood splats: goochie's red ink stain sheet (uploads\red-ink-stains_1017-9219.png, resource 109) is cut at
// startup into its separate blobs (connected red regions on the white paper), each un-mixed from the white and
// packed into an atlas that rides along as layer 3 of the skin texture array. The blood particles (game.h) pick
// blobs at random and draw them as rotated billboards.
struct BloodSpr { float u0, v0, u1, v1; float aspect; float area; };  // aspect = w / h, area in source pixels
static std::vector<BloodSpr> gBloodSpr;
static std::vector<int> gBloodSmall, gBloodBig;  // indices of droplets and of splats
static std::vector<uint8_t> buildBloodAtlas(uint32_t AW, uint32_t AH) {
  std::vector<uint8_t> at((size_t)AW * AH * 4, 0);
  for (size_t i = 0; i < at.size(); i += 4) { at[i] = 200; at[i + 1] = 14; at[i + 2] = 22; }
  gBloodSpr.clear(); gBloodSmall.clear(); gBloodBig.clear();
  const uint8_t* d; size_t n; uint32_t w, h; std::vector<uint8_t> px;
  if (!loadResource(109, d, n) || !decodeImage(d, n, w, h, px)) return at;
  // how red a pixel is (0..1): the paper is grey-white, the ink red
  std::vector<float> a((size_t)w * h);
  for (size_t i = 0; i < a.size(); i++) {
    int r = px[i * 4], g = px[i * 4 + 1], b = px[i * 4 + 2];
    float k = (r - (g > b ? g : b)) / 170.0f;
    a[i] = k < 0 ? 0 : k > 1 ? 1 : k;
  }
  // connected components (8-way) of the ink
  std::vector<int> lab((size_t)w * h, -1);
  struct Box { int x0, y0, x1, y1, area; };
  std::vector<Box> boxes;
  std::vector<int> stack;
  for (uint32_t y = 0; y < h; y++)
    for (uint32_t x = 0; x < w; x++) {
      size_t i = (size_t)y * w + x;
      if (a[i] < 0.3f || lab[i] >= 0) continue;
      int id = (int)boxes.size();
      Box bx = {(int)x, (int)y, (int)x, (int)y, 0};
      stack.clear(); stack.push_back((int)i); lab[i] = id;
      while (!stack.empty()) {
        int j = stack.back(); stack.pop_back();
        int jx = j % (int)w, jy = j / (int)w;
        bx.area++;
        if (jx < bx.x0) bx.x0 = jx;
        if (jx > bx.x1) bx.x1 = jx;
        if (jy < bx.y0) bx.y0 = jy;
        if (jy > bx.y1) bx.y1 = jy;
        for (int oy = -1; oy <= 1; oy++)
          for (int ox = -1; ox <= 1; ox++) {
            int nx = jx + ox, ny = jy + oy;
            if (nx < 0 || ny < 0 || nx >= (int)w || ny >= (int)h) continue;
            size_t k = (size_t)ny * w + nx;
            if (lab[k] < 0 && a[k] >= 0.3f) { lab[k] = id; stack.push_back((int)k); }
          }
      }
      boxes.push_back(bx);
    }
  // biggest first, shelf-packed with a border so mips don't bleed
  std::vector<int> ord;
  for (size_t i = 0; i < boxes.size(); i++) if (boxes[i].area >= 10) ord.push_back((int)i);
  std::sort(ord.begin(), ord.end(), [&](int p, int q) { return boxes[p].y1 - boxes[p].y0 > boxes[q].y1 - boxes[q].y0; });
  const int PAD = 4, M = 2;  // M: soft-edge margin copied around each blob
  int cx = PAD, cy = PAD, shelf = 0;
  for (int id : ord) {
    const Box& b = boxes[id];
    int bw = b.x1 - b.x0 + 1 + 2 * M, bh = b.y1 - b.y0 + 1 + 2 * M;
    if (cx + bw + PAD > (int)AW) { cx = PAD; cy += shelf + PAD; shelf = 0; }
    if (cy + bh + PAD > (int)AH) break;
    for (int y = 0; y < bh; y++)
      for (int x = 0; x < bw; x++) {
        int sx = b.x0 - M + x, sy = b.y0 - M + y;
        if (sx < 0 || sy < 0 || sx >= (int)w || sy >= (int)h) continue;
        size_t si = (size_t)sy * w + sx;
        // only this blob's own pixels (plus its soft fringe that belongs to nobody)
        if (lab[si] >= 0 && lab[si] != id) continue;
        if (lab[si] < 0) {
          bool touch = false;
          for (int oy = -M; oy <= M && !touch; oy++)
            for (int ox = -M; ox <= M && !touch; ox++) {
              int nx = sx + ox, ny = sy + oy;
              if (nx >= 0 && ny >= 0 && nx < (int)w && ny < (int)h && lab[(size_t)ny * w + nx] == id) touch = true;
            }
          if (!touch) continue;
        }
        float al = a[si];
        if (al <= 0) continue;
        // un-mix from the white paper: pix = ink * al + paper * (1 - al)
        size_t di = ((size_t)(cy + y) * AW + (cx + x)) * 4;
        float rgb[3];
        for (int c = 0; c < 3; c++) {
          float v = (px[si * 4 + c] - 235.0f * (1 - al)) / al;
          rgb[c] = v < 0 ? 0 : v > 255 ? 255 : v;
        }
        // the sheet's round droplets are shaded dark in the middle, which the game's high-contrast grade crushes
        // to black: keep the sheet's light/dark variation but squeeze it into a bright blood-red range
        float r2 = 165 + rgb[0] * 0.35f, g2 = 8 + rgb[1] * 0.25f, b2 = 16 + rgb[2] * 0.25f;
        at[di] = (uint8_t)(r2 > 255 ? 255 : r2);
        at[di + 1] = (uint8_t)(g2 > 255 ? 255 : g2);
        at[di + 2] = (uint8_t)(b2 > 255 ? 255 : b2);
        at[di + 3] = (uint8_t)(al * 255 + 0.5f);
      }
    BloodSpr s = {(cx) / (float)AW, (cy) / (float)AH, (cx + bw) / (float)AW, (cy + bh) / (float)AH, bw / (float)bh,
                  (float)b.area};
    (b.area < 120 ? gBloodSmall : gBloodBig).push_back((int)gBloodSpr.size());
    gBloodSpr.push_back(s);
    cx += bw + PAD;
    if (bh > shelf) shelf = bh;
  }
  return at;
}

static bool gMatcap = true;  // F1 debug menu: matcap shading on players (else diffuse + rim glow)
static int gEnemyHue = 0;    // F1 debug menu ENEMY HUE: degrees the enemy's matcap and colour are hue-rotated
// you / friendlies wear the enemy's shiny matcap too, turned to bright orange (green 0.66,1,0 -> about 1,0.55,0.05)
static const int FRIEND_HUE = 310;
// rotate a colour's hue by deg degrees (around the grey axis, same as shaders/skin.frag)
static void hueRotate(const float* in, float deg, float* out) {
  float th = deg * 3.14159265f / 180.0f, cs = cosf(th), sn = sinf(th), k = 0.57735027f;
  float d = k * (in[0] + in[1] + in[2]);
  float cr[3] = {k * (in[2] - in[1]), k * (in[0] - in[2]), k * (in[1] - in[0])};  // k x in
  for (int i = 0; i < 3; i++) out[i] = clampf(in[i] * cs + cr[i] * sn + k * d * (1 - cs), 0, 1);
}

// world collision for ragdoll particles (set by game.h, which has the map): segment a->b, returns the stop point
static bool (*gRagCollide)(V3 a, V3 b, float r, V3& hit, V3& n) = nullptr;
#include "ragdoll.h"

// the heels, for the foot trails: per foot, the bind-pose vertices of the back quarter of the sole region. Their
// skinned average (drawModel -> gHeel) sits inside the heel. Read off the mesh: the sideways axis is the one the
// T-pose arms span widest, each foot is the low vertices on one side, and the heel is the end of the foot nearer
// the ankle (the toes stick out away from it).
static std::vector<uint32_t> gHeelV[2];
static V3 gHeel[2];
static bool gHeelOK = false;
// more trail points (goochie): [0] / [1] the hands (the far ends of the T-pose arms), [2] the head (the top of the
// mesh, near the middle) and [3] the centre of the torso (a slice of the body at ~60% height, near the middle).
// Each is the skinned average of its bind-pose vertices, like the heels.
static const int BODYPT_N = 4;
static std::vector<uint32_t> gBodyV[BODYPT_N];
static V3 gBody[BODYPT_N];
static bool gBodyOK[BODYPT_N];
static void bodyFind() {
  Model& m = gModel;
  for (int k = 0; k < BODYPT_N; k++) { gBodyV[k].clear(); gBodyOK[k] = false; }
  if (!m.nv) return;
  auto P = [&](uint32_t i) { return V3{m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]}; };
  V3 lo = P(0), hi = P(0);
  for (uint32_t i = 1; i < m.nv; i++) { V3 p = P(i); lo = {minf(lo.x, p.x), minf(lo.y, p.y), minf(lo.z, p.z)}; hi = {maxf(hi.x, p.x), maxf(hi.y, p.y), maxf(hi.z, p.z)}; }
  float H = hi.z - lo.z;
  if (H <= 0) return;
  int side = (hi.x - lo.x) > (hi.y - lo.y) ? 0 : 1, fwd = 1 - side;
  auto C = [](V3 p, int a) { return a == 0 ? p.x : p.y; };
  float s0 = C(lo, side), s1 = C(hi, side), mid = 0.5f * (s0 + s1), half = 0.5f * (s1 - s0);
  float fmid = 0.5f * (C(lo, fwd) + C(hi, fwd));
  for (uint32_t i = 0; i < m.nv; i++) {
    V3 p = P(i);
    float so = C(p, side) - mid, z = p.z - lo.z;
    if (so < -0.9f * half) gBodyV[0].push_back(i);
    else if (so > 0.9f * half) gBodyV[1].push_back(i);
    if (z > 0.9f * H && fabsf(so) < 0.12f * H) gBodyV[2].push_back(i);
    if (z > 0.57f * H && z < 0.63f * H && fabsf(so) < 0.1f * H && fabsf(C(p, fwd) - fmid) < 0.15f * H) gBodyV[3].push_back(i);
  }
  for (int k = 0; k < BODYPT_N; k++) gBodyOK[k] = !gBodyV[k].empty();
}
static void heelFind() {
  bodyFind();
  Model& m = gModel;
  gHeelV[0].clear(); gHeelV[1].clear(); gHeelOK = false;
  if (!m.nv) return;
  auto P = [&](uint32_t i) { return V3{m.pos[i * 3], m.pos[i * 3 + 1], m.pos[i * 3 + 2]}; };
  V3 lo = P(0), hi = P(0);
  for (uint32_t i = 1; i < m.nv; i++) { V3 p = P(i); lo = {minf(lo.x, p.x), minf(lo.y, p.y), minf(lo.z, p.z)}; hi = {maxf(hi.x, p.x), maxf(hi.y, p.y), maxf(hi.z, p.z)}; }
  float H = hi.z - lo.z;
  if (H <= 0) return;
  int side = (hi.x - lo.x) > (hi.y - lo.y) ? 0 : 1, fwd = 1 - side;
  auto C = [](V3 p, int a) { return a == 0 ? p.x : p.y; };
  float mid = 0.5f * (C(lo, side) + C(hi, side));
  for (int f = 0; f < 2; f++) {
    std::vector<uint32_t> foot;
    V3 ank = {0, 0, 0}; int na = 0;
    for (uint32_t i = 0; i < m.nv; i++) {
      V3 p = P(i);
      if ((C(p, side) > mid) != (f == 1)) continue;
      float z = p.z - lo.z;
      if (z < 0.06f * H) foot.push_back(i);
      else if (z < 0.11f * H) { ank = ank + p; na++; }
    }
    if (foot.empty() || !na) return;
    ank = ank * (1.0f / na);
    float f0 = 1e9f, f1 = -1e9f;
    for (uint32_t i : foot) { float c = C(P(i), fwd); f0 = minf(f0, c); f1 = maxf(f1, c); }
    // the heel end: whichever end of the foot the ankle is closer to
    bool heelLow = fabsf(C(ank, fwd) - f0) < fabsf(C(ank, fwd) - f1);
    float L = f1 - f0;
    for (uint32_t i : foot) {
      V3 p = P(i);
      float c = C(p, fwd);
      bool back = heelLow ? c < f0 + 0.3f * L : c > f1 - 0.3f * L;
      if (back && p.z - lo.z < 0.045f * H) gHeelV[f].push_back(i);
    }
    if (gHeelV[f].empty()) return;
  }
  gHeelOK = true;
}
static void modelInit() {
  const uint8_t* d; size_t n;
  if (!loadResource(101, d, n) || n < 28 || memcmp(d, "DMDL", 4)) return;
  Model& m = gModel;
  uint32_t hdr[5]; memcpy(hdr, d + 4, 20);
  if (hdr[0] < 2 || hdr[0] > 4) return;
  m.nv = hdr[1]; m.ni = hdr[2]; m.nb = hdr[3];
  uint32_t nclips = hdr[4];
  size_t need = 28 + (size_t)m.nv * 52 + (size_t)m.ni * 4;
  if (n < need || !nclips || !m.nb) return;
  const uint8_t* p = d + 28;
  const uint8_t* end = d + n;
  m.pos.resize(m.nv * 3); m.nrm.resize(m.nv * 3); m.uv.resize(m.nv * 2); m.w.resize(m.nv * 4); m.bi.resize(m.nv * 4);
  for (uint32_t i = 0; i < m.nv; i++) {
    float f[8]; memcpy(f, p, 32); p += 32;
    memcpy(&m.pos[i * 3], f, 12); memcpy(&m.nrm[i * 3], f + 3, 12); memcpy(&m.uv[i * 2], f + 6, 8);
    memcpy(&m.bi[i * 4], p, 4); p += 4;
    memcpy(&m.w[i * 4], p, 16); p += 16;
    for (int k = 0; k < 4; k++) if (m.bi[i * 4 + k] >= m.nb) { m.bi[i * 4 + k] = 0; m.w[i * 4 + k] = 0; }
  }
  m.idx.resize(m.ni); memcpy(m.idx.data(), p, m.ni * 4); p += m.ni * 4;
  for (auto& x : m.idx) if (x >= m.nv) x = 0;
  for (uint32_t c = 0; c < nclips; c++) {
    if (end - p < 28) return;
    Clip cl;
    memcpy(cl.name, p, 16); cl.name[15] = 0; p += 16;
    uint32_t lp; memcpy(&cl.nf, p, 4); memcpy(&cl.fps, p + 4, 4); memcpy(&lp, p + 8, 4); p += 12;
    cl.loop = lp != 0;
    size_t bytes = (size_t)cl.nf * m.nb * 48 + (size_t)cl.nf * 48;
    if (!cl.nf || (size_t)(end - p) < bytes) return;
    cl.mats.resize((size_t)cl.nf * m.nb * 12); memcpy(cl.mats.data(), p, cl.mats.size() * 4); p += cl.mats.size() * 4;
    cl.hands.resize((size_t)cl.nf * 12); memcpy(cl.hands.data(), p, cl.hands.size() * 4); p += cl.hands.size() * 4;
    m.clips.push_back(std::move(cl));
  }
  // v4: the skeleton (each bone: name[32], parent, skin index, bind head xyz, tail xyz)
  gSkel.clear();
  if (hdr[0] == 4 && end - p >= 8 && !memcmp(p, "SKEL", 4)) {
    uint32_t ns; memcpy(&ns, p + 4, 4); p += 8;
    if ((size_t)(end - p) >= (size_t)ns * 64) {
      for (uint32_t i = 0; i < ns; i++) {
        SkelBone b;
        memcpy(b.name, p, 32); b.name[31] = 0;
        int32_t ps[2]; float f[6];
        memcpy(ps, p + 32, 8); memcpy(f, p + 40, 24); p += 64;
        b.parent = ps[0] < (int)ns ? ps[0] : -1; b.skin = ps[1] < (int)m.nb ? ps[1] : -1;
        b.head = {f[0], f[1], f[2]}; b.tail = {f[3], f[4], f[5]};
        gSkel.push_back(b);
      }
    }
  }
  for (int a = 0; a < AN_N; a++) {
    gClipOf[a] = -1;
    for (size_t c = 0; c < m.clips.size(); c++) if (!strcmp(m.clips[c].name, AN_NAME[a])) gClipOf[a] = (int)c;
  }
  if (gClipOf[AN_IDLE] < 0) gClipOf[AN_IDLE] = 0;
  m.sp.resize(m.nv); m.sn.resize(m.nv);
  // texture with a box-filtered mip chain
  uint32_t w, h; std::vector<uint8_t> px;
  if (!loadResource(102, d, n) || !decodeImage(d, n, w, h, px)) return;
  std::vector<std::vector<uint8_t>> levels;
  levels.push_back(px);
  uint32_t w0 = w, h0 = h;
  while (w > 1 || h > 1) {
    uint32_t nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
    const std::vector<uint8_t>& s = levels.back();
    std::vector<uint8_t> o((size_t)nw * nh * 4);
    for (uint32_t y = 0; y < nh; y++)
      for (uint32_t x = 0; x < nw; x++)
        for (int c = 0; c < 4; c++) {
          uint32_t x0 = x * 2 < w ? x * 2 : w - 1, x1 = x * 2 + 1 < w ? x * 2 + 1 : w - 1;
          uint32_t y0 = y * 2 < h ? y * 2 : h - 1, y1 = y * 2 + 1 < h ? y * 2 + 1 : h - 1;
          int sum = s[(y0 * w + x0) * 4 + c] + s[(y0 * w + x1) * 4 + c] + s[(y1 * w + x0) * 4 + c] + s[(y1 * w + x1) * 4 + c];
          o[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
        }
    levels.push_back(o);
    w = nw; h = nh;
  }
  // matcaps ride along as layers 1 (enemy, red) and 2 (friendly, orange) of the skin texture array, resampled to
  // the diffuse map's size. Without an orange matcap of its own the red one is recoloured: green pulled halfway
  // up toward red turns its reds into oranges.
  std::vector<uint8_t> mcF, mcE;
  uint32_t mw = 0, mh = 0, ew = 0, eh = 0;
  std::vector<uint8_t> raw;
  if (loadResource(105, d, n) && decodeImage(d, n, mw, mh, raw)) mcF = resampleRGBA(raw, mw, mh, w0, h0);
  if (loadResource(106, d, n) && decodeImage(d, n, ew, eh, raw)) mcE = resampleRGBA(raw, ew, eh, w0, h0);
  if (mcE.empty()) mcE.assign((size_t)w0 * h0 * 4, 128);
  if (mcF.empty()) {
    std::vector<uint8_t> red;
    if (loadResource(108, d, n) && decodeImage(d, n, ew, eh, raw)) red = resampleRGBA(raw, ew, eh, w0, h0);
    if (red.empty()) red = mcE;
    mcF = red;
    for (size_t i = 0; i < mcF.size(); i += 4) {
      int r = red[i], g = red[i + 1];
      if (r > g) mcF[i + 1] = (uint8_t)(g + (r - g) * 50 / 100);
    }
  }
  // mips for the two matcap layers, then interleave per level: diffuse, enemy, friendly
  auto mipChain = [](std::vector<uint8_t> px, uint32_t w, uint32_t h) {
    std::vector<std::vector<uint8_t>> out; out.push_back(px);
    while (w > 1 || h > 1) {
      uint32_t nw = w > 1 ? w / 2 : 1, nh = h > 1 ? h / 2 : 1;
      const std::vector<uint8_t>& s = out.back();
      std::vector<uint8_t> o((size_t)nw * nh * 4);
      for (uint32_t y = 0; y < nh; y++)
        for (uint32_t x = 0; x < nw; x++)
          for (int c = 0; c < 4; c++) {
            uint32_t x0 = x * 2 < w ? x * 2 : w - 1, x1 = x * 2 + 1 < w ? x * 2 + 1 : w - 1;
            uint32_t y0 = y * 2 < h ? y * 2 : h - 1, y1 = y * 2 + 1 < h ? y * 2 + 1 : h - 1;
            int sum = s[(y0 * w + x0) * 4 + c] + s[(y0 * w + x1) * 4 + c] + s[(y1 * w + x0) * 4 + c] + s[(y1 * w + x1) * 4 + c];
            o[(y * nw + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
          }
      out.push_back(o);
      w = nw; h = nh;
    }
    return out;
  };
  auto le = mipChain(mcE, w0, h0), lf = mipChain(mcF, w0, h0), lb = mipChain(buildBloodAtlas(w0, h0), w0, h0);
  for (size_t i = 0; i < levels.size(); i++) {
    levels[i].insert(levels[i].end(), le[i].begin(), le[i].end());
    levels[i].insert(levels[i].end(), lf[i].begin(), lf[i].end());
    levels[i].insert(levels[i].end(), lb[i].begin(), lb[i].end());
  }
  rendererSkinTexture(w0, h0, 4, levels);
  m.ok = true;
  ragBuild();
  heelFind();
}

// A pose: per-clip time (seconds) and blend weight. Looping clips wrap (their last frame repeats the first),
// one-shot clips hold their last frame.
struct Pose { float t[AN_N]; float w[AN_N]; };

// add weight * (clip c's bone matrices at time t) into M (nb*12) and H (hand, 12)
static void accumClip(int c, float t, float wt, float* M, float* H) {
  const Model& m = gModel;
  const Clip& cl = m.clips[c];
  float fr = t * cl.fps, k;
  uint32_t f0, f1;
  if (cl.nf < 2) { f0 = f1 = 0; k = 0; }
  else if (cl.loop) {
    float len = (float)(cl.nf - 1);
    fr = fmodf(fr, len);
    if (fr < 0) fr += len;
    f0 = (uint32_t)fr; if (f0 >= cl.nf - 1) f0 = cl.nf - 2;
    f1 = f0 + 1; k = fr - f0;
  } else {
    fr = fr < 0 ? 0 : (fr > cl.nf - 1 ? (float)(cl.nf - 1) : fr);
    f0 = (uint32_t)fr; if (f0 >= cl.nf - 1) f0 = cl.nf - 2;
    f1 = f0 + 1; k = fr - f0;
  }
  float wa = wt * (1 - k), wb = wt * k;
  const float* a = &cl.mats[(size_t)f0 * m.nb * 12];
  const float* b = &cl.mats[(size_t)f1 * m.nb * 12];
  for (uint32_t i = 0; i < m.nb * 12; i++) M[i] += wa * a[i] + wb * b[i];
  for (int i = 0; i < 12; i++) H[i] += wa * cl.hands[f0 * 12 + i] + wb * cl.hands[f1 * 12 + i];
}

// skin the model for one player and append it to gSk. feet = floor point under the player, yaw = facing.
// tint/rim: rim glow colour and strength. squash scales height (crouching). Returns the right hand position.
// matcap = 0: diffuse + rim; 1 = enemy matcap (red), 2 = friendly matcap (orange).
static V3 gMdlOff = {-2, -4, 0};
static float gMdlW = 1.25f, gMdlH = 1.0f;
// the last drawModel call's bone matrices and placement (the laser's x-ray skeleton rides on them, skel.h)
static std::vector<float> gLastM;
static V3 gLastFeet;
static float gLastYaw = 0, gLastSquash = 1;
static V3 drawModel(V3 feet, float yaw, const Pose& ps, const float* tint, float rim, float squash, int matcap = 0, Ragdoll* rd = nullptr) {
  Model& m = gModel;
  static std::vector<float> M;
  M.assign(m.nb * 12, 0.0f);
  float H[12] = {};
  float tw = 0;
  for (int a = 0; a < AN_N; a++) if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) tw += ps.w[a];
  if (rd && !rd->fresh && rd->M0.size() == M.size()) {
    // a ragdoll: the pose is frozen the instant it died; no clip touches it after that (hands, fingers, feet and
    // toes keep exactly this pose, riding on their forearm / shin)
    M = rd->M0;
  } else {
    if (tw <= 0) accumClip(gClipOf[AN_IDLE], ps.t[AN_IDLE], 1, M.data(), H);
    else
      for (int a = 0; a < AN_N; a++)
        if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) accumClip(gClipOf[a], ps.t[a], ps.w[a] / tw, M.data(), H);
    if (rd) rd->M0 = M;
  }
  float cy = cosf(yaw), sy = sinf(yaw);
  gLastM = M; gLastFeet = feet; gLastYaw = yaw; gLastSquash = squash;
  // F1 debug CHARACTER knobs: width (both horizontal axes, 125% by default) and height scale, then an offset in the
  // model's frame (forward, right, up). Visual only. Normals get the inverse scale.
  const float WIDE = gMdlW, TALL = gMdlH;
  auto place = [&](float x, float y, float z) {
    x = x * WIDE + gMdlOff.x; y = y * WIDE - gMdlOff.y; z = z * TALL + gMdlOff.z;
    return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z * squash};
  };
  // the ragdoll runs in the DRAWN shape's space (the model scaled by WIDE / WIDE / TALL, before the yaw and the
  // offset), so a body keeps its real proportions whichever way it lies
  static std::vector<float> NM;  // per bone: normal matrix while a ragdoll
  const float SC[3] = {WIDE, WIDE, TALL};
  auto toS = [&](V3 p) { return V3{p.x * WIDE, p.y * WIDE, p.z * TALL}; };
  auto placeS = [&](V3 p) {  // (a ragdoll is never squashed)
    float x = p.x + gMdlOff.x, y = p.y - gMdlOff.y, z = p.z + gMdlOff.z;
    return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z};
  };
  auto unplaceS = [&](V3 w) {
    float dx = w.x - feet.x, dy = w.y - feet.y;
    return V3{cy * dx + sy * dy - gMdlOff.x, -sy * dx + cy * dy + gMdlOff.y, w.z - feet.z - gMdlOff.z};
  };
  bool ragOn = ragApply(rd, M, NM, SC, cy, sy, toS, placeS, unplaceS);
  for (uint32_t i = 0; i < m.nv; i++) {
    const float* p = &m.pos[i * 3]; const float* nn = &m.nrm[i * 3];
    float px = 0, py = 0, pz = 0, nx = 0, ny = 0, nz = 0;
    for (int k = 0; k < 4; k++) {
      float wt = m.w[i * 4 + k];
      if (wt <= 0) continue;
      const float* a = &M[m.bi[i * 4 + k] * 12];
      px += wt * (a[0] * p[0] + a[1] * p[1] + a[2] * p[2] + a[3]);
      py += wt * (a[4] * p[0] + a[5] * p[1] + a[6] * p[2] + a[7]);
      pz += wt * (a[8] * p[0] + a[9] * p[1] + a[10] * p[2] + a[11]);
      if (ragOn) {
        const float* q = &NM[(size_t)m.bi[i * 4 + k] * 9];
        nx += wt * (q[0] * nn[0] + q[1] * nn[1] + q[2] * nn[2]);
        ny += wt * (q[3] * nn[0] + q[4] * nn[1] + q[5] * nn[2]);
        nz += wt * (q[6] * nn[0] + q[7] * nn[1] + q[8] * nn[2]);
      } else {
        nx += wt * (a[0] * nn[0] + a[1] * nn[1] + a[2] * nn[2]);
        ny += wt * (a[4] * nn[0] + a[5] * nn[1] + a[6] * nn[2]);
        nz += wt * (a[8] * nn[0] + a[9] * nn[1] + a[10] * nn[2]);
      }
    }
    m.sp[i] = place(px, py, pz);
    if (!ragOn) { nx /= WIDE; ny /= WIDE; nz /= TALL; }
    m.sn[i] = norm(V3{cy * nx - sy * ny, sy * nx + cy * ny, nz});
  }
  for (int f = 0; f < 2 && gHeelOK; f++) {
    V3 s = {0, 0, 0};
    for (uint32_t v : gHeelV[f]) s = s + m.sp[v];
    gHeel[f] = s * (1.0f / gHeelV[f].size());
  }
  for (int k = 0; k < BODYPT_N; k++) {
    if (!gBodyOK[k]) continue;
    V3 s = {0, 0, 0};
    for (uint32_t v : gBodyV[k]) s = s + m.sp[v];
    gBody[k] = s * (1.0f / gBodyV[k].size());
  }
  // negative alpha = matcap layer: both sides use the shiny one (layer 1), the enemy turned by ENEMY HUE, the
  // friendly side (matcap 2) turned to bright orange
  float c[4] = {tint[0], tint[1], tint[2], matcap ? -1.0f : rim};
  if (matcap) { c[0] = (matcap == 1 ? gEnemyHue : FRIEND_HUE) / 360.0f; c[1] = c[2] = 0; }  // matcap: r = hue turn
  size_t base = gSk.size();
  gSk.resize(base + m.ni);
  for (uint32_t j = 0; j < m.ni; j++) {
    uint32_t v = m.idx[j];
    Vtx& o = gSk[base + j];
    o.p[0] = m.sp[v].x; o.p[1] = m.sp[v].y; o.p[2] = m.sp[v].z;
    o.n[0] = m.sn[v].x; o.n[1] = m.sn[v].y; o.n[2] = m.sn[v].z;
    memcpy(o.c, c, 16);
    o.uv[0] = m.uv[v * 2]; o.uv[1] = m.uv[v * 2 + 1];
  }
  return place(H[3], H[7], H[11]);
}

// ---- gibs: on death the body (its triangles exactly as they were drawn that frame) breaks into chunks that fly
// off with the body's velocity (the hit's knockback included) and burn away in a SCREEN-SPACE dissolve: the skin
// shader drops whole blocks of screen pixels (gGibCellPx wide) by a hash of the block and the chunk, so the pattern
// crawls as a chunk moves across the screen, with a hot edge on the blocks about to go. The dissolve sweeps the
// body along the knockback: the side the hit came from goes first.
static int gGibFadeMs = 600;       // F1 CHARACTER: GIB FADE (how long until the last chunk is gone)
static float gGibCellPx = 3;       // dissolve block size in screen pixels (main.cpp sets it from the window height)
struct Gib {
  bool on = false;
  float t = 0, floorZ = 0;
  std::vector<Vtx> v;                 // the body's triangles at death (world space, 3 vertices each)
  std::vector<uint16_t> pieceOf;      // per triangle: its chunk
  struct Piece { V3 c, vel, axis; float spin, delay, dur, seed; };
  std::vector<Piece> pc;
};
static float gibRand(uint32_t& s) { s = s * 1664525u + 1013904223u; return (s >> 8) * (1.0f / 16777216.0f); }
// take the vertices drawModel just appended to gSk (from index `from`) as the body to gib
static void gibStart(Gib& g, size_t from, V3 vel, float floorZ) {
  g = Gib();
  if (from >= gSk.size()) return;
  g.v.assign(gSk.begin() + from, gSk.end());
  gSk.resize(from);
  size_t nt = g.v.size() / 3;
  if (!nt) return;
  g.on = true; g.floorZ = floorZ;
  // chunks: the triangles grouped by which ~9-unit cube of the body their middle falls in
  const float CELL = 9;
  V3 mn = {1e9f, 1e9f, 1e9f}, B = {0, 0, 0};
  std::vector<V3> mid(nt);
  for (size_t t = 0; t < nt; t++) {
    V3 a = {g.v[t * 3].p[0], g.v[t * 3].p[1], g.v[t * 3].p[2]};
    V3 b = {g.v[t * 3 + 1].p[0], g.v[t * 3 + 1].p[1], g.v[t * 3 + 1].p[2]};
    V3 c = {g.v[t * 3 + 2].p[0], g.v[t * 3 + 2].p[1], g.v[t * 3 + 2].p[2]};
    mid[t] = (a + b + c) * (1.0f / 3);
    mn = V3{minf(mn.x, mid[t].x), minf(mn.y, mid[t].y), minf(mn.z, mid[t].z)};
    B = B + mid[t];
  }
  B = B * (1.0f / nt);
  std::unordered_map<int, int> cellOf;
  std::vector<int> cnt;
  g.pieceOf.resize(nt);
  for (size_t t = 0; t < nt; t++) {
    int ix = (int)((mid[t].x - mn.x) / CELL), iy = (int)((mid[t].y - mn.y) / CELL), iz = (int)((mid[t].z - mn.z) / CELL);
    int key = (ix * 64 + iy) * 256 + iz;
    auto it = cellOf.find(key);
    int pi;
    if (it == cellOf.end()) { pi = (int)g.pc.size(); cellOf[key] = pi; g.pc.push_back({}); g.pc.back().c = {0, 0, 0}; cnt.push_back(0); }
    else pi = it->second;
    g.pieceOf[t] = (uint16_t)pi;
    g.pc[pi].c = g.pc[pi].c + mid[t]; cnt[pi]++;
  }
  // how the chunks fly: the body's own velocity (knockback included), a burst outward from the middle of the body
  // and a little up; and when they go: the side facing the hit first, the far side last
  float sp = len(vel);
  V3 kd = sp > 1 ? vel * (1 / sp) : V3{0, 0, 0};
  float lo = 1e9f, hi = -1e9f;
  for (size_t i = 0; i < g.pc.size(); i++) {
    g.pc[i].c = g.pc[i].c * (1.0f / cnt[i]);
    float s = dot(g.pc[i].c - B, kd);
    lo = minf(lo, s); hi = maxf(hi, s);
  }
  uint32_t rs = (uint32_t)(from * 2654435761u) ^ (uint32_t)(sp * 977);
  float fade = gGibFadeMs / 1000.0f;
  for (size_t i = 0; i < g.pc.size(); i++) {
    auto& p = g.pc[i];
    V3 out = p.c - B; out.z *= 0.35f;
    float ol = len(out);
    out = ol > 0.01f ? out * (1 / ol) : V3{1, 0, 0};
    p.vel = vel * (0.8f + 0.5f * gibRand(rs)) + out * (60 + 110 * gibRand(rs)) + V3{0, 0, 40 + 90 * gibRand(rs)};
    p.axis = norm(V3{gibRand(rs) - 0.5f, gibRand(rs) - 0.5f, gibRand(rs) - 0.5f} + V3{1e-3f, 0, 0});
    p.spin = (2 + 8 * gibRand(rs)) * (gibRand(rs) < 0.5f ? -1 : 1);
    float sweep = hi > lo + 0.01f ? (dot(p.c - B, kd) - lo) / (hi - lo) : gibRand(rs);  // 0 = hit side
    p.delay = fade * (0.35f * sweep + 0.1f * gibRand(rs));
    p.dur = maxf(fade - p.delay, 0.05f) * (0.6f + 0.4f * gibRand(rs));
    p.seed = gibRand(rs) * 0.99f;
  }
}
// advance and draw the chunks (appends to gSk). Returns false once they're all gone.
static bool gibDraw(Gib& g, float dt) {
  if (!g.on) return false;
  g.t += dt;
  float t = g.t;
  struct Now { V3 off; float cs, sn; float d; };
  std::vector<Now> now(g.pc.size());
  bool any = false;
  for (size_t i = 0; i < g.pc.size(); i++) {
    const auto& p = g.pc[i];
    V3 c = p.c + p.vel * t + V3{0, 0, -400 * t * t};
    if (c.z < g.floorZ + 2) c.z = g.floorZ + 2;  // they don't fall through the floor (they're gone in a moment anyway)
    float d = clampf((t - p.delay) / p.dur, 0, 1);
    float a = p.spin * t;
    now[i] = {c, cosf(a), sinf(a), d};
    if (d < 1) any = true;
  }
  if (!any) { g.on = false; return false; }
  float cellPx = maxf(1, floorf(gGibCellPx));
  size_t base = gSk.size();
  gSk.resize(base + g.v.size());
  size_t o = base;
  auto rot = [](V3 v, V3 k, float cs, float sn) { return v * cs + cross(k, v) * sn + k * (dot(k, v) * (1 - cs)); };
  for (size_t tri = 0; tri < g.pieceOf.size(); tri++) {
    const auto& p = g.pc[g.pieceOf[tri]];
    const Now& n = now[g.pieceOf[tri]];
    if (n.d >= 1) continue;
    for (int k = 0; k < 3; k++) {
      Vtx v = g.v[tri * 3 + k];
      V3 q = rot(V3{v.p[0], v.p[1], v.p[2]} - p.c, p.axis, n.cs, n.sn) + n.off;
      V3 nn = rot(V3{v.n[0], v.n[1], v.n[2]}, p.axis, n.cs, n.sn);
      v.p[0] = q.x; v.p[1] = q.y; v.p[2] = q.z;
      v.n[0] = nn.x; v.n[1] = nn.y; v.n[2] = nn.z;
      // skin.frag: c.g = how far this chunk has dissolved, c.b = block size + the chunk's seed; c.a < 0 (matcap)
      // stays, a diffuse body gets c.a = 2 (no rim)
      v.c[1] = maxf(n.d, 0.001f); v.c[2] = cellPx + p.seed;
      if (v.c[3] >= 0) v.c[3] = 2;
      gSk[o++] = v;
    }
  }
  gSk.resize(o);
  return true;
}
