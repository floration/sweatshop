// The player model: a Mixamo character converted by tools/export_model.py and baked into the exe as two RCDATA
// resources (the .mdl and its JPEG texture, decoded with Windows' own WIC codec). Skinned on the CPU each frame:
// every bone has a 3x4 skin matrix per animation frame, blended between frames and weighted onto up to 4 bones
// per vertex.
#pragma once
#include <wincodec.h>
#undef small

struct Model {
  bool ok = false;
  uint32_t nv = 0, ni = 0, nb = 0, nf = 0;
  float fps = 30;
  std::vector<float> pos, nrm, uv, w;  // 3, 3, 2, 4 per vertex
  std::vector<uint8_t> bi;             // 4 per vertex
  std::vector<uint32_t> idx;
  std::vector<float> mats;   // nf * nb * 12
  std::vector<float> hands;  // nf * 12: right hand pose in model space
  std::vector<V3> sp, sn;    // skinned scratch
};
static Model gModel;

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

static void modelInit() {
  const uint8_t* d; size_t n;
  if (!loadResource(101, d, n) || n < 28 || memcmp(d, "DMDL", 4)) return;
  Model& m = gModel;
  uint32_t hdr[5]; memcpy(hdr, d + 4, 20);
  m.nv = hdr[1]; m.ni = hdr[2]; m.nb = hdr[3]; m.nf = hdr[4];
  memcpy(&m.fps, d + 24, 4);
  size_t need = 28 + (size_t)m.nv * 52 + (size_t)m.ni * 4 + (size_t)m.nf * m.nb * 48 + (size_t)m.nf * 48;
  if (n < need || !m.nf || !m.nb) return;
  const uint8_t* p = d + 28;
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
  m.mats.resize((size_t)m.nf * m.nb * 12); memcpy(m.mats.data(), p, m.mats.size() * 4); p += m.mats.size() * 4;
  m.hands.resize((size_t)m.nf * 12); memcpy(m.hands.data(), p, m.hands.size() * 4);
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
  rendererSkinTexture(w0, h0, levels);
  m.ok = true;
}

// the blended 3x4 matrix of bone b at animation time t (seconds, looping)
static void boneAt(const std::vector<float>& src, uint32_t stride, uint32_t b, float t, float out[12]) {
  const Model& m = gModel;
  float fr = fmodf(t * m.fps, (float)(m.nf - 1));
  if (fr < 0) fr += m.nf - 1;
  uint32_t f0 = (uint32_t)fr, f1 = f0 + 1 < m.nf ? f0 + 1 : 0;
  float k = fr - f0;
  const float* a = &src[((size_t)f0 * stride + b) * 12];
  const float* c = &src[((size_t)f1 * stride + b) * 12];
  for (int i = 0; i < 12; i++) out[i] = a[i] + (c[i] - a[i]) * k;
}

// skin the model for one player and append it to gSk. feet = floor point under the player, yaw = facing.
// tint/rim: rim glow colour and strength. squash scales height (crouching). Returns the right hand position.
static V3 drawModel(V3 feet, float yaw, float t, const float* tint, float rim, float squash) {
  Model& m = gModel;
  static std::vector<float> M;
  M.resize(m.nb * 12);
  for (uint32_t b = 0; b < m.nb; b++) boneAt(m.mats, m.nb, b, t, &M[b * 12]);
  float cy = cosf(yaw), sy = sinf(yaw);
  auto place = [&](float x, float y, float z) { return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z * squash}; };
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
      nx += wt * (a[0] * nn[0] + a[1] * nn[1] + a[2] * nn[2]);
      ny += wt * (a[4] * nn[0] + a[5] * nn[1] + a[6] * nn[2]);
      nz += wt * (a[8] * nn[0] + a[9] * nn[1] + a[10] * nn[2]);
    }
    m.sp[i] = place(px, py, pz);
    m.sn[i] = norm(V3{cy * nx - sy * ny, sy * nx + cy * ny, nz});
  }
  float c[4] = {tint[0], tint[1], tint[2], rim};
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
  float H[12];
  boneAt(m.hands, 1, 0, t, H);
  return place(H[3], H[7], H[11]);
}
