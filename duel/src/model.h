// The player model: a Mixamo character converted by tools/export_model.py and baked into the exe as two RCDATA
// resources (the .mdl and its JPEG texture, decoded with Windows' own WIC codec). Skinned on the CPU each frame:
// every bone has a 3x4 skin matrix per animation frame, blended between frames and weighted onto up to 4 bones
// per vertex.
#pragma once
#include <wincodec.h>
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

static bool gMatcap = true;  // F1 debug menu: matcap shading on players (else diffuse + rim glow)

static void modelInit() {
  const uint8_t* d; size_t n;
  if (!loadResource(101, d, n) || n < 28 || memcmp(d, "DMDL", 4)) return;
  Model& m = gModel;
  uint32_t hdr[5]; memcpy(hdr, d + 4, 20);
  if (hdr[0] != 2) return;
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
    mcF = mcE;
    for (size_t i = 0; i < mcF.size(); i += 4) {
      int r = mcE[i], g = mcE[i + 1];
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
  auto le = mipChain(mcE, w0, h0), lf = mipChain(mcF, w0, h0);
  for (size_t i = 0; i < levels.size(); i++) {
    levels[i].insert(levels[i].end(), le[i].begin(), le[i].end());
    levels[i].insert(levels[i].end(), lf[i].begin(), lf[i].end());
  }
  rendererSkinTexture(w0, h0, 3, levels);
  m.ok = true;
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
static V3 drawModel(V3 feet, float yaw, const Pose& ps, const float* tint, float rim, float squash, int matcap = 0) {
  Model& m = gModel;
  static std::vector<float> M;
  M.assign(m.nb * 12, 0.0f);
  float H[12] = {};
  float tw = 0;
  for (int a = 0; a < AN_N; a++) if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) tw += ps.w[a];
  if (tw <= 0) accumClip(gClipOf[AN_IDLE], ps.t[AN_IDLE], 1, M.data(), H);
  else
    for (int a = 0; a < AN_N; a++)
      if (gClipOf[a] >= 0 && ps.w[a] > 0.001f) accumClip(gClipOf[a], ps.t[a], ps.w[a] / tw, M.data(), H);
  float cy = cosf(yaw), sy = sinf(yaw);
  // F1 debug CHARACTER knobs: width (both horizontal axes, 125% by default) and height scale, then an offset in the
  // model's frame (forward, right, up). Visual only. Normals get the inverse scale.
  const float WIDE = gMdlW, TALL = gMdlH;
  auto place = [&](float x, float y, float z) {
    x = x * WIDE + gMdlOff.x; y = y * WIDE - gMdlOff.y; z = z * TALL + gMdlOff.z;
    return V3{feet.x + cy * x - sy * y, feet.y + sy * x + cy * y, feet.z + z * squash};
  };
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
    nx /= WIDE; ny /= WIDE; nz /= TALL;
    m.sn[i] = norm(V3{cy * nx - sy * ny, sy * nx + cy * ny, nz});
  }
  float c[4] = {tint[0], tint[1], tint[2], matcap ? -(float)matcap : rim};  // negative alpha = matcap layer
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
